#pragma once
#include <vector>

struct SimState;

struct DynoDataPoint {
    float rpm         = 0.0f;
    float torque_nm   = 0.0f;
    float horsepower  = 0.0f;
    float boost_psi   = 0.0f;
    float timestamp_s = 0.0f;
};

class DynoController {
public:
    enum class Mode { OFF, HOLD, SWEEP };

    DynoController() = default;

    /// Engage dyno in HOLD mode at the given RPM.
    void engage(float hold_rpm);

    /// Start a sweep from start_rpm to end_rpm over duration seconds.
    void startSweep(float start_rpm, float end_rpm, float duration = 15.0f);

    /// Disengage the dyno.
    void disengage();

    /// Advance one time-step; adjusts SimState via PID.
    void tick(float dt, SimState& state);

    Mode getMode() const { return mode_; }
    float getHoldRpm() const { return hold_rpm_; }
    float getSweepProgress() const;

    const std::vector<DynoDataPoint>& getData() const { return data_; }

private:
    Mode mode_ = Mode::OFF;

    // Hold
    float hold_rpm_ = 3000.0f;

    // Sweep
    float sweep_start_ = 1000.0f;
    float sweep_end_   = 7000.0f;
    float sweep_duration_ = 15.0f;
    float sweep_elapsed_  = 0.0f;

    // PID state
    float pid_integral_ = 0.0f;
    float pid_prev_err_ = 0.0f;
    static constexpr float kP = 0.5f;
    static constexpr float kI = 0.1f;
    static constexpr float kD = 0.05f;

    // Collected data
    std::vector<DynoDataPoint> data_;
    float data_timer_ = 0.0f;

    float pidUpdate(float target_rpm, float current_rpm, float dt);
};
