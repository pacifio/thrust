#pragma once

class Governor {
public:
    Governor() = default;

    /// Set the target idle RPM.
    void setTargetRpm(float rpm);

    /// Get the target idle RPM.
    float getTargetRpm() const { return target_rpm_; }

    /// Calculate torque to add when RPM drops below idle.
    /// Uses a PID-like controller to maintain idle speed.
    float getIdleTorque(float current_rpm);

    /// Reset the integrator state (e.g., on engine start).
    void reset();

private:
    float target_rpm_ = 800.0f;

    // PID gains (tuned for heavier flywheel + higher friction)
    float kp_ = 0.5f;
    float ki_ = 0.08f;
    float kd_ = 0.01f;

    // PID state
    float integral_ = 0.0f;
    float prev_error_ = 0.0f;
};
