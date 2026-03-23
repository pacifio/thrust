#include "core/engine.h"
#include "util/state.h"
#include "util/math_util.h"
#include "util/units.h"
#include <cmath>

void Engine::loadConfig(const EngineConfig& config) {
    config_ = config;

    cylinders_.clear();
    cylinders_.reserve(static_cast<size_t>(config_.cylinder_count));
    for (int i = 0; i < config_.cylinder_count; ++i) {
        float angle = 0.0f;
        if (i < static_cast<int>(config_.firing_angles_deg.size())) {
            angle = config_.firing_angles_deg[static_cast<size_t>(i)];
        }
        cylinders_.emplace_back(angle);
    }

    // Flywheel inertia: small 4cyl ~0.3, big V8 ~0.8, V12 ~1.0
    float inertia = 0.15f + config_.displacement_cc * 0.0001f;
    flywheel_.setInertia(inertia);

    governor_.setTargetRpm(config_.idle_rpm);
    governor_.reset();

    transmission_.setGearRatios(config_.gear_ratios,
                                 config_.final_drive_ratio,
                                 config_.tire_radius_m);
    transmission_.straight_cut_gears = config_.straight_cut_gears;

    forced_induction_.configure(config_.forced_induction_type,
                                 config_.max_boost_psi,
                                 config_.turbo_lag_seconds,
                                 config_.sc_ratio);

    crankshaft_.reset(0.0f);

    prev_crank_angle_ = 0.0f;
    prev_throttle_ = 0.0f;
    accumulated_torque_ = 0.0f;
    fuel_cut_timer_ = 0.0f;
    overrun_fuel_cut_ = false;
    vehicle_speed_ms_ = 0.0f;
    prev_gear_ = 1;
}

// Parametric bell-curve torque model
static float torqueCurve(float rpm, float throttle, const EngineConfig& cfg) {
    if (rpm < 1.0f) return 0.0f;

    // Bell curve centered at peak_torque_rpm
    float bandwidth = cfg.peak_torque_rpm * 0.8f;
    float t = math_util::bell_curve(rpm, cfg.peak_torque_rpm, bandwidth);

    float base_torque = cfg.peak_torque_nm * t;

    // Throttle modulates torque (governor handles idle separately)
    float throttle_factor = 0.02f + 0.98f * throttle;

    // Roll off below idle and above redline
    float rpm_factor = 1.0f;
    if (rpm < cfg.idle_rpm * 0.7f) {
        rpm_factor = math_util::clamp(rpm / (cfg.idle_rpm * 0.7f), 0.0f, 1.0f);
    } else if (rpm > cfg.redline_rpm) {
        rpm_factor = math_util::clamp(1.0f - (rpm - cfg.redline_rpm) / 500.0f, 0.0f, 1.0f);
    }

    return base_torque * throttle_factor * rpm_factor;
}

// Vehicle mass approximation based on engine size
static float estimateVehicleMass(const EngineConfig& cfg) {
    // Rough: 1200kg for 2L, 1800kg for 6L+
    return 1000.0f + cfg.displacement_cc * 0.12f;
}

void Engine::tick(float dt, SimState& state) {
    if (!state.engine_running.load(std::memory_order_relaxed)) {
        return;
    }

    float rpm = state.rpm.load(std::memory_order_relaxed);
    float throttle_pos = state.throttle_position.load(std::memory_order_relaxed);
    float brake_pos = state.brake_position.load(std::memory_order_relaxed);
    int gear = state.current_gear.load(std::memory_order_relaxed);

    throttle_.setPosition(throttle_pos);
    float airflow = throttle_.getAirflow();

    // Advance crankshaft
    prev_crank_angle_ = crankshaft_.getCrankAngleDeg();
    crankshaft_.advance(rpm, dt);
    float crank_angle = crankshaft_.getCrankAngleDeg();
    state.crank_angle.store(crank_angle, std::memory_order_relaxed);

    // Rev limiter
    float fuel_factor = fuel::getRevLimitBehavior(rpm, config_.redline_rpm);

    // Overrun fuel cut / crackle
    if (throttle_pos < 0.05f && rpm > config_.crackle_rpm_threshold) {
        fuel_cut_timer_ += dt * 1000.0f;
        if (fuel_cut_timer_ > config_.overrun_fuel_cut_delay_ms) {
            overrun_fuel_cut_ = true;
        }
    } else {
        fuel_cut_timer_ = 0.0f;
        overrun_fuel_cut_ = false;
    }

    bool crackle_active = overrun_fuel_cut_ && rpm > config_.crackle_rpm_threshold &&
                          config_.crackle_propensity > 0.0f;
    state.decel_crackle_active.store(crackle_active, std::memory_order_relaxed);
    state.crackle_intensity.store(
        crackle_active
            ? config_.crackle_propensity * math_util::clamp((rpm - config_.crackle_rpm_threshold) / 2000.0f, 0.0f, 1.0f)
            : 0.0f,
        std::memory_order_relaxed);

    // Cylinder firing events (for audio only)
    float boost = forced_induction_.getBoostPsi();
    for (int i = 0; i < static_cast<int>(cylinders_.size()); ++i) {
        if (cylinders_[static_cast<size_t>(i)].checkFiring(crank_angle, prev_crank_angle_)) {
            float intensity = cylinders_[static_cast<size_t>(i)].getFireIntensity(
                airflow, rpm, boost);
            if (overrun_fuel_cut_) {
                intensity = (math_util::random_float(0.0f, 1.0f) < config_.crackle_propensity * 0.3f)
                    ? intensity * 0.2f : 0.0f;
            }
            intensity *= fuel_factor;
            state.last_fired_cylinder.store(i, std::memory_order_relaxed);
            state.last_fire_intensity.store(intensity, std::memory_order_relaxed);
        }
    }

    // ── Engine torque ──
    float engine_torque = torqueCurve(rpm, airflow, config_);
    float boost_factor = 1.0f + boost * 0.065f;
    engine_torque *= boost_factor * fuel_factor;
    if (overrun_fuel_cut_) engine_torque = 0.0f;

    // Friction
    float friction = calcFrictionTorque(rpm);

    // Governor
    float idle_torque = governor_.getIdleTorque(rpm);

    // ── Vehicle dynamics ──
    bool in_gear = (gear >= 1 && gear <= transmission_.getGearCount());
    float vehicle_mass = estimateVehicleMass(config_);

    if (in_gear) {
        // When in gear, engine RPM is coupled to vehicle speed.
        // Effective inertia = flywheel + vehicle mass reflected through drivetrain.
        float total_ratio = config_.gear_ratios[gear - 1] * config_.final_drive_ratio;
        float tire_r = config_.tire_radius_m;

        // Wheel torque = engine torque * gear ratio * final drive
        float wheel_torque = (engine_torque - friction + idle_torque) * total_ratio;

        // Braking force
        float brake_torque = brake_pos * 3000.0f; // 3000 Nm max brake torque at wheels
        wheel_torque -= brake_torque;

        // Aero drag: F = 0.5 * Cd * A * rho * v^2
        float cd_a = 0.35f * 2.2f; // Cd=0.35, frontal area ~2.2 m^2
        float aero_drag = 0.5f * cd_a * 1.225f * vehicle_speed_ms_ * vehicle_speed_ms_;

        // Rolling resistance: ~1% of weight
        float rolling = vehicle_mass * 9.81f * 0.01f;

        // Force at wheel = torque / tire_radius
        float wheel_force = wheel_torque / tire_r;
        float net_force = wheel_force - aero_drag - rolling;

        // Accelerate vehicle
        // Effective mass includes rotational inertia: m_eff = m + I * ratio^2 / r^2
        float effective_mass = vehicle_mass +
            flywheel_.getInertia() * total_ratio * total_ratio / (tire_r * tire_r);
        float accel = net_force / effective_mass;
        vehicle_speed_ms_ += accel * dt;
        if (vehicle_speed_ms_ < 0.0f) vehicle_speed_ms_ = 0.0f;

        // RPM follows vehicle speed through gear ratio
        float new_rpm = vehicle_speed_ms_ / tire_r * 60.0f / (2.0f * 3.14159265f) * total_ratio;

        // Clamp to idle (engine doesn't stall)
        if (new_rpm < config_.idle_rpm * 0.5f) {
            new_rpm = config_.idle_rpm * 0.5f;
            // Also clamp vehicle speed to match
            vehicle_speed_ms_ = new_rpm / total_ratio * tire_r * 2.0f * 3.14159265f / 60.0f;
        }

        rpm = new_rpm;
    } else {
        // Neutral: engine spins freely, no vehicle coupling
        float net_torque = engine_torque - friction + idle_torque;
        float rpm_delta = flywheel_.applyTorque(net_torque, dt);
        rpm += rpm_delta;

        // Vehicle coasts (decelerates from drag only)
        float aero_drag = 0.5f * 0.35f * 2.2f * 1.225f * vehicle_speed_ms_ * vehicle_speed_ms_;
        float rolling = vehicle_mass * 9.81f * 0.01f;
        float brake_force = brake_pos * 3000.0f / config_.tire_radius_m;
        float decel = (aero_drag + rolling + brake_force) / vehicle_mass;
        vehicle_speed_ms_ -= decel * dt;
        if (vehicle_speed_ms_ < 0.0f) vehicle_speed_ms_ = 0.0f;
    }

    // Clamp RPM
    if (rpm < 0.0f) rpm = 0.0f;
    if (rpm > config_.redline_rpm * 1.05f) rpm = config_.redline_rpm * 1.05f;

    // Forced induction
    float exhaust_energy = calcExhaustEnergy(rpm, airflow);
    forced_induction_.tick(dt, rpm, airflow, exhaust_energy);

    bool bov = forced_induction_.detectBOV(throttle_pos, prev_throttle_, boost);
    state.bov_triggered.store(bov, std::memory_order_relaxed);
    state.turbo_psi.store(forced_induction_.getBoostPsi(), std::memory_order_relaxed);
    state.turbo_spool.store(forced_induction_.getSpoolLevel(), std::memory_order_relaxed);
    state.sc_rpm.store(forced_induction_.getSuperchargerRpm(), std::memory_order_relaxed);

    // Output
    float hp_out = engine_torque * rpm / 5252.0f;
    state.torque_nm.store(engine_torque, std::memory_order_relaxed);
    state.horsepower.store(hp_out, std::memory_order_relaxed);
    state.vehicle_speed_kmh.store(vehicle_speed_ms_ * 3.6f, std::memory_order_relaxed);
    state.rpm.store(rpm, std::memory_order_relaxed);

    GearWhineResult whine = transmission_.calcGearWhine(engine_torque, config_.peak_torque_nm, gear);
    state.gear_whine_intensity.store(whine.intensity, std::memory_order_relaxed);
    state.gear_whine_freq_hz.store(whine.freq_hz, std::memory_order_relaxed);

    state.cylinder_count.store(config_.cylinder_count, std::memory_order_relaxed);
    state.forced_induction_type.store(static_cast<int>(config_.forced_induction_type),
                                       std::memory_order_relaxed);

    // Dyno
    if (state.dyno_active.load(std::memory_order_relaxed)) {
        state.dyno_measured_torque.store(engine_torque, std::memory_order_relaxed);
        state.dyno_measured_hp.store(hp_out, std::memory_order_relaxed);
    }

    prev_throttle_ = throttle_pos;
    prev_gear_ = gear;
}

float Engine::calcCombustionTorque(float intensity) const {
    float per_cylinder = config_.peak_torque_nm / static_cast<float>(config_.cylinder_count);
    return intensity * per_cylinder;
}

float Engine::calcFrictionTorque(float rpm) const {
    float disp_factor = config_.displacement_cc / 2000.0f;
    float accessories = 10.0f * disp_factor;
    float bearing     = 0.008f * disp_factor * rpm;
    float pumping     = 0.0000005f * disp_factor * rpm * rpm;
    return accessories + bearing + pumping;
}

float Engine::calcExhaustEnergy(float rpm, float throttle) const {
    float rpm_factor = math_util::clamp(rpm / config_.redline_rpm, 0.0f, 1.0f);
    float load_factor = math_util::clamp(throttle, 0.05f, 1.0f);
    return rpm_factor * load_factor;
}
