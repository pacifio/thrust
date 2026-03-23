#include "core/governor.h"
#include "util/math_util.h"

void Governor::setTargetRpm(float rpm) {
    target_rpm_ = rpm;
}

float Governor::getIdleTorque(float current_rpm) {
    float error = target_rpm_ - current_rpm;

    // Only intervene when below or near idle
    // Above idle + margin, back off completely
    if (current_rpm > target_rpm_ * 1.15f) {
        // Above idle with margin -- reset integrator and provide no torque
        integral_ = 0.0f;
        prev_error_ = 0.0f;
        return 0.0f;
    }

    // Proportional
    float p = kp_ * error;

    // Integral (clamped to prevent windup)
    integral_ += error;
    integral_ = math_util::clamp(integral_, -500.0f, 500.0f);
    float i = ki_ * integral_;

    // Derivative
    float d = kd_ * (error - prev_error_);
    prev_error_ = error;

    // Total idle torque (always non-negative -- governor only adds torque)
    float torque = p + i + d;
    return math_util::clamp(torque, 0.0f, 200.0f);
}

void Governor::reset() {
    integral_ = 0.0f;
    prev_error_ = 0.0f;
}
