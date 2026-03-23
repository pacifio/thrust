#pragma once
#include <random>

/// Generates turbo spool whistle and blow-off valve (BOV) audio.
/// The spool whistle is a sine oscillator sweeping 800 Hz -> 4 kHz.
/// The BOV is a filtered noise burst with exponential decay (~200 ms).
class TurboAudio {
public:
    explicit TurboAudio(int sample_rate = 44100);

    /// Update turbo state each simulation tick.
    /// @param spool_fraction  0.0 (idle) to 1.0 (full spool).
    /// @param throttle        Throttle position 0..1.
    /// @param bov_triggered   True on the frame the BOV opens.
    void tick(float spool_fraction, float throttle, bool bov_triggered);

    /// Fill `output` with `count` samples of turbo audio (additive).
    void generateSamples(float* output, int count);

    /// Reset all internal state.
    void reset();

private:
    int sample_rate_;

    // Spool whistle state.
    float spool_ = 0.0f;
    float throttle_ = 0.0f;
    float whistle_phase_ = 0.0f;
    float flutter_phase_ = 0.0f;

    // BOV state.
    bool bov_active_ = false;
    float bov_amplitude_ = 0.0f;
    float bov_phase_ = 0.0f;
    float bov_time_ = 0.0f;
    static constexpr float kBOVDecayTime = 0.2f;  // 200 ms

    std::mt19937 rng_{std::random_device{}()};
    std::uniform_real_distribution<float> noise_dist_{-1.0f, 1.0f};
};
