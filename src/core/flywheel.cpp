#include "core/flywheel.h"
#include "util/units.h"

void Flywheel::setInertia(float kg_m2) {
    if (kg_m2 > 0.001f) {
        inertia_ = kg_m2;
    }
}

float Flywheel::applyTorque(float torque_nm, float dt) const {
    // Angular acceleration: alpha = T / I  (rad/s^2)
    float alpha = torque_nm / inertia_;

    // Delta angular velocity in rad/s
    float delta_omega = alpha * dt;

    // Convert to RPM delta
    return units::rad_per_sec_to_rpm(delta_omega);
}
