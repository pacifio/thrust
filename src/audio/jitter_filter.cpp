#include "jitter_filter.h"
#include <algorithm>
#include <random>
#include <cmath>

float JitterFilter::process(float input, float rpm, float max_rpm) {
    if (max_rpm <= 0.0f) return input;

    thread_local std::mt19937 rng{std::random_device{}()};
    std::uniform_real_distribution<float> dist(-1.0f, 1.0f);

    // Noise amplitude scales with normalised RPM.
    float rpm_norm = std::clamp(rpm / max_rpm, 0.0f, 1.0f);
    float noise = dist(rng) * intensity_ * rpm_norm;

    // Only add noise proportional to the signal — no noise when signal is silent.
    // This prevents constant white noise floor.
    return input + noise * std::fabs(input);
}
