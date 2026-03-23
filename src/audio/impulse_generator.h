#pragma once
#include <vector>

/// Generates short per-cylinder combustion impulse waveforms.
/// Diesel engines get a sharper attack with a high-frequency rattle tail;
/// gasoline engines get a smooth half-sine pulse.
class ImpulseGenerator {
public:
    explicit ImpulseGenerator(int sample_rate = 44100);

    /// Generate an impulse waveform.
    /// @param intensity  Combustion strength in [0, 1+].
    /// @param is_diesel  If true, sharper attack + HF rattle tail.
    /// @return A short buffer of float samples representing the impulse.
    std::vector<float> generateImpulse(float intensity, bool is_diesel);

    /// Set the sample rate (call before generating).
    void setSampleRate(int sample_rate) { sample_rate_ = sample_rate; }

private:
    int sample_rate_;
};
