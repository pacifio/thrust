#pragma once
#include <random>

/// Generates Roots/centrifugal supercharger whine audio.
/// Sawtooth oscillator with fundamental = (sc_rpm/60) * lobe_count.
/// Includes harmonics at 2x, 3x, 4x and HF meshing noise modulated at the
/// fundamental frequency.
class SuperchargerAudio {
public:
    explicit SuperchargerAudio(int sample_rate = 44100);

    /// Update supercharger state.
    /// @param sc_rpm    Supercharger rotor RPM.
    /// @param throttle  Throttle position 0..1.
    /// @param boost     Current boost pressure (psi).
    /// @param max_boost Maximum boost pressure (psi).
    void tick(float sc_rpm, float throttle, float boost, float max_boost);

    /// Fill `output` with `count` samples of supercharger audio (additive).
    void generateSamples(float* output, int count);

    /// Reset internal state.
    void reset();

private:
    int sample_rate_;
    static constexpr int kLobeCount = 3;  // Roots-type 3-lobe

    float sc_rpm_ = 0.0f;
    float throttle_ = 0.0f;
    float boost_norm_ = 0.0f;

    float phase_ = 0.0f;             // fundamental oscillator phase
    float mesh_noise_state_ = 0.0f;  // one-pole filter state for meshing noise

    std::mt19937 rng_{std::random_device{}()};
    std::uniform_real_distribution<float> noise_dist_{-1.0f, 1.0f};
};
