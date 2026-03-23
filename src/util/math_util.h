#pragma once
#include <cmath>
#include <cstdint>
#include <random>

namespace math_util {

// --- Interpolation & clamping ---

inline constexpr float lerp(float a, float b, float t) {
    return a + t * (b - a);
}

inline constexpr float clamp(float v, float lo, float hi) {
    return (v < lo) ? lo : (v > hi) ? hi : v;
}

/// Map `v` from [in_lo, in_hi] to [out_lo, out_hi], unclamped.
inline constexpr float map_range(float v,
                                  float in_lo, float in_hi,
                                  float out_lo, float out_hi) {
    return out_lo + (v - in_lo) * (out_hi - out_lo) / (in_hi - in_lo);
}

// --- Fast trigonometry (4th-order polynomial, Bhaskara-style) ---
// Max error ~0.001 over full range.  Good enough for audio/physics ticks
// running at high frequency where exact precision is not critical.

namespace detail {

// Attempt to keep everything branchless.  Input must be in [-pi, pi].
inline float fast_sin_kernel(float x) {
    // Payne-Hanek style reduction is overkill here; callers wrap first.
    // Coefficients from a minimax fit on [-pi, pi].
    constexpr float B = 4.0f / static_cast<float>(M_PI);
    constexpr float C = -4.0f / (static_cast<float>(M_PI) * static_cast<float>(M_PI));
    constexpr float P = 0.225f;
    float y = B * x + C * x * std::abs(x);
    y = P * (y * std::abs(y) - y) + y;   // extra precision step
    return y;
}

inline float wrap_neg_pi_pi(float x) {
    constexpr float TWO_PI = 2.0f * static_cast<float>(M_PI);
    x = std::fmod(x, TWO_PI);
    if (x > static_cast<float>(M_PI))  x -= TWO_PI;
    if (x < -static_cast<float>(M_PI)) x += TWO_PI;
    return x;
}

} // namespace detail

inline float fast_sin(float x) {
    return detail::fast_sin_kernel(detail::wrap_neg_pi_pi(x));
}

inline float fast_cos(float x) {
    return fast_sin(x + static_cast<float>(M_PI) * 0.5f);
}

// --- Random number generation ---

/// Return a uniformly distributed float in [lo, hi].
/// Uses a thread-local engine so it is safe to call from any thread.
inline float random_float(float lo, float hi) {
    thread_local std::mt19937 gen{std::random_device{}()};
    std::uniform_real_distribution<float> dist(lo, hi);
    return dist(gen);
}

// --- Bell / Gaussian curve ---

/// Unnormalised Gaussian: peaks at 1.0 when x == center, falls off with `width`.
/// Useful for shaping torque curves, resonance filters, etc.
inline float bell_curve(float x, float center, float width) {
    float d = (x - center) / width;
    return std::exp(-0.5f * d * d);
}

} // namespace math_util
