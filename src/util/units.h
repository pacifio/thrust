#pragma once
#include <cmath>

namespace units {

// --- Angular velocity ---

inline constexpr float rpm_to_rad_per_sec(float rpm) {
    // 1 RPM = 2*pi / 60 rad/s
    return rpm * (2.0f * static_cast<float>(M_PI) / 60.0f);
}

inline constexpr float rad_per_sec_to_rpm(float rad_s) {
    return rad_s * (60.0f / (2.0f * static_cast<float>(M_PI)));
}

// --- Pressure ---

inline constexpr float psi_to_bar(float psi) {
    return psi * 0.0689476f;
}

inline constexpr float bar_to_psi(float bar) {
    return bar * 14.5038f;
}

// --- Speed ---

inline constexpr float kmh_to_mph(float kmh) {
    return kmh * 0.621371f;
}

inline constexpr float mph_to_kmh(float mph) {
    return mph * 1.60934f;
}

// --- Temperature ---

inline constexpr float celsius_to_fahrenheit(float c) {
    return c * 1.8f + 32.0f;
}

// --- Angle ---

inline constexpr float deg_to_rad(float deg) {
    return deg * (static_cast<float>(M_PI) / 180.0f);
}

inline constexpr float rad_to_deg(float rad) {
    return rad * (180.0f / static_cast<float>(M_PI));
}

} // namespace units
