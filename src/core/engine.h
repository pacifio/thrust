#pragma once

#include <string>
#include <vector>

#include "core/crankshaft.h"
#include "core/cylinder.h"
#include "core/throttle.h"
#include "core/flywheel.h"
#include "core/governor.h"
#include "core/transmission.h"
#include "core/forced_induction.h"
#include "core/fuel.h"

struct SimState;

/// Complete engine configuration loaded from a preset or file.
struct EngineConfig {
    std::string name;

    // Geometry
    int   cylinder_count       = 4;
    float displacement_cc      = 2000.0f;
    float bore_mm              = 86.0f;
    float stroke_mm            = 86.0f;
    float compression_ratio    = 10.0f;

    // Performance
    float redline_rpm          = 7000.0f;
    float idle_rpm             = 800.0f;
    float peak_torque_nm       = 350.0f;
    float peak_torque_rpm      = 4000.0f;
    float peak_hp              = 300.0f;
    float peak_hp_rpm          = 6000.0f;

    // Configuration
    float bank_angle_deg       = 0.0f;
    std::vector<float> firing_angles_deg;
    std::vector<int>   firing_order;

    // Audio character
    float exhaust_volume       = 1.0f;
    float intake_volume        = 0.3f;
    float mechanical_noise     = 0.2f;
    std::string impulse_response_file;

    // Fuel
    bool  is_diesel            = false;
    float combustion_noise     = 0.5f;

    // Forced induction
    ForcedInduction::Type forced_induction_type = ForcedInduction::NONE;
    float max_boost_psi        = 0.0f;
    float turbo_lag_seconds    = 0.5f;
    float sc_ratio             = 1.0f;

    // Transmission
    std::vector<float> gear_ratios;
    float final_drive_ratio    = 3.5f;
    float tire_radius_m        = 0.32f;
    bool  straight_cut_gears   = false;

    // Crackle / overrun
    float crackle_propensity        = 0.0f;   // 0..1
    float crackle_rpm_threshold     = 3000.0f;
    float overrun_fuel_cut_delay_ms = 50.0f;
    std::string crackle_sample_set;

    // Spatial positioning (meters)
    float exhaust_position_rear_m    = 2.0f;
    float exhaust_position_lateral_m = 0.3f;
    float intake_position_front_m    = 1.5f;
};

/// Main engine simulation class.
/// Owns all subsystems and runs the physics tick at 10 kHz.
class Engine {
public:
    Engine() = default;

    /// Load (or reload) configuration from a preset.
    void loadConfig(const EngineConfig& config);

    /// Run one simulation step.
    /// dt should be 1/10000 for the 10 kHz tick rate.
    void tick(float dt, SimState& state);

    /// Access subsystems (const).
    const Crankshaft&      getCrankshaft()      const { return crankshaft_; }
    const Throttle&        getThrottle()        const { return throttle_; }
    const Flywheel&        getFlywheel()        const { return flywheel_; }
    const Governor&        getGovernor()        const { return governor_; }
    const Transmission&    getTransmission()    const { return transmission_; }
    const ForcedInduction& getForcedInduction() const { return forced_induction_; }

    /// Access subsystems (mutable).
    Throttle&        getThrottle()        { return throttle_; }
    Transmission&    getTransmission()    { return transmission_; }

    /// Get the loaded config.
    const EngineConfig& getConfig() const { return config_; }

private:
    EngineConfig              config_;
    Crankshaft                crankshaft_;
    std::vector<Cylinder>     cylinders_;
    Throttle                  throttle_;
    Flywheel                  flywheel_;
    Governor                  governor_;
    Transmission              transmission_;
    ForcedInduction           forced_induction_;

    // Internal state
    float prev_crank_angle_ = 0.0f;
    float prev_throttle_    = 0.0f;
    float accumulated_torque_ = 0.0f;
    float fuel_cut_timer_   = 0.0f;
    bool  overrun_fuel_cut_ = false;
    float vehicle_speed_ms_ = 0.0f;  // vehicle speed in m/s (persistent)
    int   prev_gear_        = 1;

    /// Calculate instantaneous torque from a combustion event.
    float calcCombustionTorque(float intensity) const;

    /// Model friction and pumping losses.
    float calcFrictionTorque(float rpm) const;

    /// Calculate exhaust energy for turbo drive (0..1).
    float calcExhaustEnergy(float rpm, float throttle) const;
};
