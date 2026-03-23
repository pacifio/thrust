#pragma once
#include <vector>

/// Exhaust resonance via time-domain convolution (shift register).
/// Same approach as engine-sim: simple, artifact-free, no FFT.
/// IR limited to ~2048 samples (~46ms at 44.1kHz) for CPU efficiency.
class ConvolutionFilter {
public:
    ConvolutionFilter() = default;
    ~ConvolutionFilter() = default;

    void loadImpulseResponse(const float* ir, int length);
    void process(const float* input, float* output, int samples);
    void reset();
    bool isLoaded() const { return !ir_.empty(); }

private:
    static constexpr int kMaxIR = 2048;

    std::vector<float> ir_;                // impulse response
    std::vector<float> shift_register_;    // circular buffer
    int shift_offset_ = 0;
};
