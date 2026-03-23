#include "impulse_generator.h"
#include <cmath>
#include <random>

static constexpr float PI = 3.14159265358979323846f;

ImpulseGenerator::ImpulseGenerator(int sample_rate)
    : sample_rate_(sample_rate)
{}

std::vector<float> ImpulseGenerator::generateImpulse(float intensity, bool is_diesel) {
    // The key insight from engine-sim: the impulse represents an exhaust
    // PRESSURE WAVE, not a click. It should be a smooth, broad pulse that
    // the convolution filter shapes into exhaust character.
    //
    // Long, soft impulses overlap at idle RPM, creating a smoother base tone.
    // Short, sharp impulses create isolated "thuds" that dominate at idle.
    //
    // Duration: 15-25ms (much longer than before) so that even at idle
    // (V8 @ 675 RPM = 22ms between fires) impulses overlap somewhat.

    const float duration_s = is_diesel ? 0.012f : 0.020f;
    const int total_samples = static_cast<int>(duration_s * sample_rate_);

    std::vector<float> out(total_samples, 0.0f);

    if (is_diesel) {
        // Diesel: sharp initial spike + longer rattle decay
        for (int i = 0; i < total_samples; ++i) {
            float t = static_cast<float>(i) / static_cast<float>(total_samples);
            // Quick attack, longer decay
            float env = std::exp(-8.0f * t) * std::sin(PI * std::min(t * 4.0f, 1.0f));
            out[i] = env * intensity;
        }
        // Add subtle rattle in the tail
        thread_local std::mt19937 rng{std::random_device{}()};
        std::uniform_real_distribution<float> dist(-1.0f, 1.0f);
        int tail_start = total_samples / 4;
        for (int i = tail_start; i < total_samples; ++i) {
            float t = static_cast<float>(i - tail_start) / static_cast<float>(total_samples - tail_start);
            out[i] += dist(rng) * std::exp(-4.0f * t) * intensity * 0.15f;
        }
    } else {
        // Gasoline: smooth pressure wave — raised cosine with slow decay.
        // This is shaped like a real exhaust pressure pulse:
        // quick rise, rounded peak, gradual tail.
        for (int i = 0; i < total_samples; ++i) {
            float t = static_cast<float>(i) / static_cast<float>(total_samples);
            // Asymmetric envelope: fast attack (~20% of duration), slow decay
            float attack = std::sin(PI * std::min(t * 3.0f, 1.0f));
            float decay = std::exp(-3.0f * t);
            out[i] = attack * decay * intensity;
        }
    }

    return out;
}
