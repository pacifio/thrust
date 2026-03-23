#include "turbo_audio.h"
#include <algorithm>
#include <cmath>

static constexpr float PI = 3.14159265358979323846f;
static constexpr float TWO_PI = 2.0f * PI;

TurboAudio::TurboAudio(int sample_rate)
    : sample_rate_(sample_rate)
{}

void TurboAudio::tick(float spool_fraction, float throttle, bool bov_triggered) {
    spool_ = std::clamp(spool_fraction, 0.0f, 1.0f);
    throttle_ = std::clamp(throttle, 0.0f, 1.0f);

    if (bov_triggered && !bov_active_) {
        bov_active_ = true;
        bov_amplitude_ = 0.6f + spool_ * 0.4f;  // louder at higher spool
        bov_time_ = 0.0f;
    }
}

void TurboAudio::generateSamples(float* output, int count) {
    float dt = 1.0f / static_cast<float>(sample_rate_);

    for (int i = 0; i < count; ++i) {
        float sample = 0.0f;

        // --- Spool whistle ---
        if (spool_ > 0.01f) {
            // Frequency sweeps from 800 Hz to 4000 Hz with spool.
            float base_freq = 800.0f + spool_ * 3200.0f;

            // Flutter: slight frequency modulation during spool transitions.
            float flutter_rate = 6.0f + spool_ * 12.0f;  // 6-18 Hz
            float flutter_depth = 30.0f * (1.0f - spool_) * spool_;  // peaks mid-spool
            flutter_phase_ += TWO_PI * flutter_rate * dt;
            if (flutter_phase_ > TWO_PI) flutter_phase_ -= TWO_PI;
            float freq = base_freq + flutter_depth * std::sin(flutter_phase_);

            whistle_phase_ += TWO_PI * freq * dt;
            if (whistle_phase_ > TWO_PI) whistle_phase_ -= TWO_PI;

            float whistle = std::sin(whistle_phase_);
            // Amplitude proportional to spool and throttle.
            float amp = spool_ * spool_ * throttle_ * 0.15f;
            sample += whistle * amp;
        }

        // --- BOV ---
        if (bov_active_) {
            // Filtered noise burst with exponential decay.
            float noise = noise_dist_(rng_);
            float decay = std::exp(-bov_time_ / (kBOVDecayTime * 0.33f));

            // Simple one-pole lowpass on noise for "whoosh" character.
            bov_phase_ = bov_phase_ * 0.7f + noise * 0.3f;

            sample += bov_phase_ * decay * bov_amplitude_ * 0.5f;

            bov_time_ += dt;
            if (bov_time_ > kBOVDecayTime) {
                bov_active_ = false;
            }
        }

        output[i] += sample;
    }
}

void TurboAudio::reset() {
    spool_ = 0.0f;
    throttle_ = 0.0f;
    whistle_phase_ = 0.0f;
    flutter_phase_ = 0.0f;
    bov_active_ = false;
    bov_amplitude_ = 0.0f;
    bov_time_ = 0.0f;
}
