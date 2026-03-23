#pragma once
#include <string>
#include <vector>

/// Types of exhaust crackle/pop events.
enum class CrackleType {
    SOFT_POP,
    HARD_POP,
    CRACKLE_BURST,
    BACKFIRE,
    GURGLE
};

/// Manages a bank of exhaust crackle/pop samples with polyphonic playback.
/// Loads WAV files from a directory, triggers them with pitch randomisation,
/// and mixes active voices into an output buffer.
class CrackleLibrary {
public:
    CrackleLibrary() = default;

    /// Load all WAV samples from the given directory.
    /// Expects sub-directories or naming convention to categorise types.
    /// Returns true if at least one sample was loaded.
    bool loadSamples(const std::string& directory);

    /// Trigger a crackle event.
    /// @param type         The type of crackle sound.
    /// @param intensity    Volume scale 0..1.
    /// @param pitch_shift  Pitch multiplier (1.0 = normal, >1 = higher).
    void triggerCrackle(CrackleType type, float intensity, float pitch_shift);

    /// Mix all currently active voices into `output` (additive).
    void mixInto(float* output, int samples);

    /// Number of loaded samples.
    int sampleCount() const { return static_cast<int>(sample_bank_.size()); }

    /// Set the sample rate for pitch-shifted playback.
    void setSampleRate(int sr) { sample_rate_ = sr; }

private:
    static constexpr int kMaxVoices = 4;

    struct Sample {
        std::vector<float> data;
        CrackleType type;
        int source_sample_rate = 44100;
    };

    struct Voice {
        bool active = false;
        int sample_index = 0;
        float position = 0.0f;   // fractional playback position
        float pitch = 1.0f;      // playback rate multiplier
        float amplitude = 1.0f;
    };

    std::vector<Sample> sample_bank_;
    Voice voices_[kMaxVoices]{};
    int sample_rate_ = 44100;

    /// Find an inactive voice (or steal the oldest).
    int allocateVoice();

    /// Get a random sample of the given type.  Returns -1 if none available.
    int pickSample(CrackleType type) const;
};
