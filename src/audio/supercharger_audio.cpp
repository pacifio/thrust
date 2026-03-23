#include "supercharger_audio.h"
#include <algorithm>
#include <cmath>

static constexpr float PI = 3.14159265358979323846f;
static constexpr float TWO_PI = 2.0f * PI;

SuperchargerAudio::SuperchargerAudio(int sample_rate)
    : sample_rate_(sample_rate)
{}

void SuperchargerAudio::tick(float sc_rpm, float throttle, float boost, float max_boost) {
    sc_rpm_ = std::max(0.0f, sc_rpm);
    throttle_ = std::clamp(throttle, 0.0f, 1.0f);
    boost_norm_ = (max_boost > 0.0f) ? std::clamp(boost / max_boost, 0.0f, 1.0f) : 0.0f;
}

void SuperchargerAudio::generateSamples(float* output, int count) {
    if (sc_rpm_ < 10.0f) return;  // not spinning

    float dt = 1.0f / static_cast<float>(sample_rate_);
    float fundamental = (sc_rpm_ / 60.0f) * static_cast<float>(kLobeCount);

    // Overall amplitude: driven by boost and throttle.
    float amp = boost_norm_ * 0.12f + throttle_ * 0.03f;

    for (int i = 0; i < count; ++i) {
        phase_ += TWO_PI * fundamental * dt;
        if (phase_ > TWO_PI) phase_ -= TWO_PI;

        // Sawtooth via additive harmonics (band-limited to avoid aliasing).
        // fundamental + 2x + 3x + 4x with decreasing amplitude.
        float saw = 0.0f;
        float nyquist = static_cast<float>(sample_rate_) * 0.5f;

        for (int h = 1; h <= 4; ++h) {
            float harm_freq = fundamental * static_cast<float>(h);
            if (harm_freq >= nyquist) break;
            float harm_amp = 1.0f / static_cast<float>(h);
            saw += std::sin(phase_ * static_cast<float>(h)) * harm_amp;
        }

        // HF meshing noise modulated at the fundamental frequency.
        float mod = 0.5f + 0.5f * std::sin(phase_);  // 0..1 at fundamental rate
        float noise = noise_dist_(rng_);
        // Simple one-pole highpass for meshing character.
        float hp_noise = noise - mesh_noise_state_;
        mesh_noise_state_ = noise * 0.3f + mesh_noise_state_ * 0.7f;

        float mesh = hp_noise * mod * 0.3f;

        output[i] += (saw + mesh) * amp;
    }
}

void SuperchargerAudio::reset() {
    sc_rpm_ = 0.0f;
    throttle_ = 0.0f;
    boost_norm_ = 0.0f;
    phase_ = 0.0f;
    mesh_noise_state_ = 0.0f;
}
