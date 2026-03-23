#include "core/cylinder.h"
#include "util/math_util.h"

Cylinder::Cylinder(float firing_angle_deg)
    : firing_angle_deg_(firing_angle_deg) {}

void Cylinder::setFiringAngle(float angle_deg) {
    firing_angle_deg_ = angle_deg;
}

bool Cylinder::checkFiring(float crank_angle, float prev_crank_angle) const {
    // Handle wrap-around: if prev > crank, the angle wrapped past 720.
    if (prev_crank_angle <= crank_angle) {
        // Normal case: no wrap
        return (firing_angle_deg_ > prev_crank_angle &&
                firing_angle_deg_ <= crank_angle);
    } else {
        // Wrapped past 720 degrees
        return (firing_angle_deg_ > prev_crank_angle ||
                firing_angle_deg_ <= crank_angle);
    }
}

float Cylinder::getFireIntensity(float throttle, float rpm, float boost) const {
    // Base intensity from throttle position (idle still has some combustion)
    float base = 0.15f + 0.85f * throttle;

    // Boost adds energy (boost in PSI, roughly 6-7% per PSI)
    float boost_factor = 1.0f + boost * 0.065f;

    // RPM affects volumetric efficiency (bell curve peaking around mid-range)
    float rpm_factor = 0.7f + 0.3f * math_util::bell_curve(rpm, 5000.0f, 3000.0f);

    // Small random variation for realism
    float variation = 1.0f + math_util::random_float(-0.03f, 0.03f);

    return base * boost_factor * rpm_factor * variation;
}
