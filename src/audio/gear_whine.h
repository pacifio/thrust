#pragma once

/// Generates straight-cut transmission gear whine audio.
/// Fundamental frequency = (output_rpm / 60) * tooth_count.
/// Includes 2x and 3x harmonics, load-dependent amplitude, and a subtle
/// +/-2 Hz frequency wobble for realism.
class GearWhine {
public:
    explicit GearWhine(int sample_rate = 44100);

    /// Update gear whine state.
    /// @param output_rpm   Transmission output shaft RPM.
    /// @param torque       Current output torque (Nm).
    /// @param max_torque   Maximum output torque for normalisation.
    /// @param intensity    Overall whine intensity 0..1.
    void tick(float output_rpm, float torque, float max_torque, float intensity);

    /// Fill `output` with `count` samples of gear whine (additive).
    void generateSamples(float* output, int count);

    /// Reset internal state.
    void reset();

    /// Set the number of gear teeth (default 25).
    void setToothCount(int teeth) { tooth_count_ = teeth; }

private:
    int sample_rate_;
    int tooth_count_ = 25;

    float output_rpm_ = 0.0f;
    float load_norm_ = 0.0f;
    float intensity_ = 0.0f;

    float phase_ = 0.0f;
    float wobble_phase_ = 0.0f;
};
