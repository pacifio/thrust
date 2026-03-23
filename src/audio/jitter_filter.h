#pragma once

/// Adds high-frequency noise to simulate mechanical roughness and combustion
/// jitter.  The noise amplitude scales with RPM -- more roughness at higher
/// engine speeds.
class JitterFilter {
public:
    JitterFilter() = default;

    /// Process a single sample, adding RPM-scaled random noise.
    /// @param input    The clean audio sample.
    /// @param rpm      Current engine RPM.
    /// @param max_rpm  Engine redline RPM (used for normalisation).
    /// @return The sample with added jitter noise.
    float process(float input, float rpm, float max_rpm);

    /// Set the overall jitter intensity (0.0 = none, 1.0 = full).
    void setIntensity(float intensity) { intensity_ = intensity; }

private:
    float intensity_ = 0.15f;
};
