#include "core/crankshaft.h"
#include <cmath>

void Crankshaft::advance(float rpm, float dt) {
    // Degrees per second = RPM * 360 / 60 = RPM * 6
    float degrees_per_sec = rpm * 6.0f;
    angle_deg_ += degrees_per_sec * dt;

    // Wrap at 720 degrees (4-stroke cycle)
    if (angle_deg_ >= 720.0f) {
        angle_deg_ = std::fmod(angle_deg_, 720.0f);
    }
}

void Crankshaft::reset(float angle_deg) {
    angle_deg_ = std::fmod(angle_deg, 720.0f);
    if (angle_deg_ < 0.0f) angle_deg_ += 720.0f;
}
