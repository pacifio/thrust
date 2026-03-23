#pragma once

/// Biquad IIR low-pass filter (second-order).
/// Compute coefficients via the standard cookbook formulae.
class LowPassFilter {
public:
    LowPassFilter() = default;

    /// Set the cutoff frequency and sample rate.  Recomputes coefficients.
    void setCutoff(float freq_hz, float sample_rate);

    /// Set the Q factor (resonance).  Must call setCutoff() afterwards or
    /// provide the sample rate again.
    void setQ(float q) { q_ = q; }

    /// Process a single input sample and return the filtered output.
    float process(float input);

    /// Reset filter state (delay elements).
    void reset();

private:
    void computeCoefficients(float freq_hz, float sample_rate);

    float q_ = 0.707f;  // Butterworth default

    // Biquad coefficients (normalised by a0).
    float b0_ = 1.0f, b1_ = 0.0f, b2_ = 0.0f;
    float a1_ = 0.0f, a2_ = 0.0f;

    // State (Direct Form II Transposed).
    float z1_ = 0.0f, z2_ = 0.0f;
};
