#include "dyno_controller.h"
#include "util/state.h"

#include <algorithm>
#include <cmath>

void DynoController::engage(float hold_rpm) {
    mode_ = Mode::HOLD;
    hold_rpm_ = hold_rpm;
    pid_integral_ = 0.0f;
    pid_prev_err_ = 0.0f;
}

void DynoController::startSweep(float start_rpm, float end_rpm, float duration) {
    mode_ = Mode::SWEEP;
    sweep_start_ = start_rpm;
    sweep_end_ = end_rpm;
    sweep_duration_ = duration;
    sweep_elapsed_ = 0.0f;
    pid_integral_ = 0.0f;
    pid_prev_err_ = 0.0f;
    data_.clear();
    data_timer_ = 0.0f;
}

void DynoController::disengage() {
    mode_ = Mode::OFF;
    pid_integral_ = 0.0f;
    pid_prev_err_ = 0.0f;
}

float DynoController::getSweepProgress() const {
    if (mode_ != Mode::SWEEP || sweep_duration_ <= 0.0f) return 0.0f;
    return std::clamp(sweep_elapsed_ / sweep_duration_, 0.0f, 1.0f);
}

float DynoController::pidUpdate(float target_rpm, float current_rpm, float dt) {
    float err = target_rpm - current_rpm;
    pid_integral_ += err * dt;
    pid_integral_ = std::clamp(pid_integral_, -500.0f, 500.0f);
    float derivative = (dt > 0.0f) ? (err - pid_prev_err_) / dt : 0.0f;
    pid_prev_err_ = err;
    return kP * err + kI * pid_integral_ + kD * derivative;
}

void DynoController::tick(float dt, SimState& state) {
    if (mode_ == Mode::OFF) return;

    float current_rpm = state.rpm.load();
    float target_rpm = hold_rpm_;

    if (mode_ == Mode::SWEEP) {
        sweep_elapsed_ += dt;
        float t = std::clamp(sweep_elapsed_ / sweep_duration_, 0.0f, 1.0f);
        target_rpm = sweep_start_ + t * (sweep_end_ - sweep_start_);

        // End sweep when complete
        if (t >= 1.0f) {
            state.dyno_sweep_running.store(false);
            mode_ = Mode::HOLD;
            hold_rpm_ = sweep_end_;
        }
    }

    // PID output: positive = need more throttle, negative = need braking
    float correction = pidUpdate(target_rpm, current_rpm, dt);

    // Map correction to virtual throttle / brake load
    float throttle = std::clamp(correction / 1000.0f, 0.0f, 1.0f);
    float brake_load = std::clamp(-correction / 1000.0f, 0.0f, 1.0f);

    state.throttle_position.store(throttle);
    state.brake_position.store(brake_load);
    state.dyno_active.store(true);
    state.dyno_hold_rpm.store(target_rpm);

    // Update measured values
    float torque = state.torque_nm.load();
    float hp = torque * current_rpm / 5252.0f; // SAE HP approximation
    state.dyno_measured_hp.store(hp);
    state.dyno_measured_torque.store(torque);

    // Collect data during sweep (every ~20 ms)
    if (mode_ == Mode::SWEEP) {
        data_timer_ += dt;
        if (data_timer_ >= 0.02f) {
            data_timer_ -= 0.02f;
            DynoDataPoint pt;
            pt.rpm = current_rpm;
            pt.torque_nm = torque;
            pt.horsepower = hp;
            pt.boost_psi = state.turbo_psi.load();
            pt.timestamp_s = sweep_elapsed_;
            data_.push_back(pt);
        }
    }
}
