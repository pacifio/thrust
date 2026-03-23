#pragma once
#include <vector>

/// Feedback comb filter for exhaust pipe harmonic resonance.
/// Models standing waves in exhaust pipes where the delay corresponds to
/// pipe_length / speed_of_sound.
class CombFilter {
public:
    /// Construct with a given maximum delay in seconds and sample rate.
    explicit CombFilter(float max_delay_seconds = 0.05f, int sample_rate = 44100);

    /// Set the delay time in seconds (pipe length / speed of sound).
    void setDelay(float seconds);

    /// Set the feedback coefficient (typically 0.3 to 0.6).
    void setFeedback(float coeff);

    /// Process a single sample through the comb filter.
    float process(float input);

    /// Reset internal state.
    void reset();

private:
    std::vector<float> buffer_;
    int write_pos_ = 0;
    int delay_samples_ = 1;
    float feedback_ = 0.4f;
    int sample_rate_;
};
