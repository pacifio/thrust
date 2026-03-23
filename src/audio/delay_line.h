#pragma once
#include <vector>

/// Variable-length delay line using a circular buffer.
/// Supports fractional-sample delays via linear interpolation.
class DelayLine {
public:
    /// Construct with the maximum delay in samples.
    explicit DelayLine(int max_delay_samples = 44100);

    /// Set the current delay length (fractional samples supported).
    void setDelay(float samples);

    /// Write one sample into the delay line.
    void write(float sample);

    /// Read the delayed sample (uses linear interpolation for fractional delay).
    float read() const;

    /// Reset to silence.
    void reset();

private:
    std::vector<float> buffer_;
    int write_pos_ = 0;
    float delay_ = 1.0f;
};
