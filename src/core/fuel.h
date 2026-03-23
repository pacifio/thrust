#pragma once

namespace fuel {

enum class FuelType {
    GASOLINE = 0,
    DIESEL   = 1
};

/// Combustion impulse shape parameters.
struct CombustionCharacter {
    float attack_ms;     // rise time of combustion pressure
    float sustain_ms;    // duration of peak pressure
    float decay_ms;      // falloff time
    float sharpness;     // 0..1, higher = more percussive (diesel clatter)
    float rumble_factor; // low-frequency content multiplier
};

/// Get the combustion impulse character for a fuel type.
CombustionCharacter getCombustionCharacter(FuelType type);

/// Get rev-limiter behavior: returns a fuel-cut factor [0, 1].
/// At 1.0 = normal fueling, 0.0 = fuel cut.
/// Near the redline, oscillates to simulate limiter bounce.
float getRevLimitBehavior(float rpm, float redline);

} // namespace fuel
