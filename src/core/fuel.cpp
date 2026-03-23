#include "core/fuel.h"
#include "util/math_util.h"
#include <cmath>

namespace fuel {

CombustionCharacter getCombustionCharacter(FuelType type) {
    switch (type) {
    case FuelType::DIESEL:
        return CombustionCharacter{
            0.3f,   // attack_ms: fast pressure rise (diesel knock)
            1.5f,   // sustain_ms
            3.0f,   // decay_ms
            0.85f,  // sharpness: very percussive
            1.4f    // rumble_factor: heavy low-end
        };

    case FuelType::GASOLINE:
    default:
        return CombustionCharacter{
            0.8f,   // attack_ms: smoother ignition
            1.0f,   // sustain_ms
            2.0f,   // decay_ms
            0.4f,   // sharpness: moderate
            1.0f    // rumble_factor: balanced
        };
    }
}

float getRevLimitBehavior(float rpm, float redline) {
    if (rpm < redline) {
        return 1.0f;
    }

    // Above redline: oscillating fuel cut for limiter bounce effect.
    // The deeper past redline, the more aggressive the cut.
    float overshoot = (rpm - redline) / redline;  // fraction above redline

    // High-frequency oscillation simulating ECU fuel cut cycling
    // Use a pseudo-random pattern based on RPM for natural feel
    float phase = rpm * 0.1f;
    float osc = math_util::fast_sin(phase * 50.0f);

    // Duty cycle of fuel cut increases with overshoot
    float cut_threshold = 1.0f - math_util::clamp(overshoot * 10.0f, 0.0f, 0.9f);

    return (osc > cut_threshold) ? 0.0f : 1.0f;
}

} // namespace fuel
