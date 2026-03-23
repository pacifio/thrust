#include "gear_whine.h"
#include <algorithm>
#include <cmath>

static constexpr float PI = 3.14159265358979323846f;
static constexpr float TWO_PI = 2.0f * PI;

GearWhine::GearWhine(int sample_rate)
    : sample_rate_(sample_rate)
{}

void GearWhine::tick(float output_rpm, float torque, float max_torque, float intensity) {
    output_rpm_ = std::max(0.0f, output_rpm);
    load_norm_ = (max_torque > 0.0f) ? std::clamp(std::abs(torque) / max_torque, 0.0f, 1.0f)
                                       : 0.0f;
    intensity_ = std::clamp(intensity, 0.0f, 1.0f);
}

void GearWhine::generateSamples(float* output, int count) {
    if (output_rpm_ < 1.0f || intensity_ < 0.001f) return;

    float dt = 1.0f / static_cast<float>(sample_rate_);
    float fundamental = (output_rpm_ / 60.0f) * static_cast<float>(tooth_count_);

    // Load-dependent amplitude: louder under torque.
    float amp = intensity_ * (0.02f + load_norm_ * 0.06f);

    float nyquist = static_cast<float>(sample_rate_) * 0.5f;

    for (int i = 0; i < count; ++i) {
        // Subtle frequency wobble: +/-2 Hz at ~3 Hz rate.
        wobble_phase_ += TWO_PI * 3.0f * dt;
        if (wobble_phase_ > TWO_PI) wobble_phase_ -= TWO_PI;
        float freq = fundamental + 2.0f * std::sin(wobble_phase_);

        phase_ += TWO_PI * freq * dt;
        if (phase_ > TWO_PI) phase_ -= TWO_PI;

        // Fundamental + harmonics at 2x, 3x.
        float sample = 0.0f;
        for (int h = 1; h <= 3; ++h) {
            float harm_freq = freq * static_cast<float>(h);
            if (harm_freq >= nyquist) break;
            float harm_amp = 1.0f / static_cast<float>(h * h);  // falls off as 1/h^2
            sample += std::sin(phase_ * static_cast<float>(h)) * harm_amp;
        }

        output[i] += sample * amp;
    }
}

void GearWhine::reset() {
    output_rpm_ = 0.0f;
    load_norm_ = 0.0f;
    intensity_ = 0.0f;
    phase_ = 0.0f;
    wobble_phase_ = 0.0f;
}
