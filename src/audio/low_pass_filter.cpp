#include "low_pass_filter.h"
#include <cmath>

static constexpr float PI = 3.14159265358979323846f;

void LowPassFilter::setCutoff(float freq_hz, float sample_rate) {
    computeCoefficients(freq_hz, sample_rate);
}

void LowPassFilter::computeCoefficients(float freq_hz, float sample_rate) {
    // Clamp frequency to Nyquist.
    float nyquist = sample_rate * 0.5f;
    if (freq_hz >= nyquist) freq_hz = nyquist * 0.99f;
    if (freq_hz < 1.0f) freq_hz = 1.0f;

    float w0 = 2.0f * PI * freq_hz / sample_rate;
    float alpha = std::sin(w0) / (2.0f * q_);

    float cos_w0 = std::cos(w0);
    float a0 = 1.0f + alpha;

    b0_ = ((1.0f - cos_w0) * 0.5f) / a0;
    b1_ = (1.0f - cos_w0) / a0;
    b2_ = b0_;
    a1_ = (-2.0f * cos_w0) / a0;
    a2_ = (1.0f - alpha) / a0;
}

float LowPassFilter::process(float input) {
    // Direct Form II Transposed.
    float output = b0_ * input + z1_;
    z1_ = b1_ * input - a1_ * output + z2_;
    z2_ = b2_ * input - a2_ * output;
    return output;
}

void LowPassFilter::reset() {
    z1_ = z2_ = 0.0f;
}
