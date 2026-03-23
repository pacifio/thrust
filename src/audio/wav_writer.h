#pragma once
#include <string>

// Forward-declare via the actual libsndfile tag.
struct sf_private_tag;
typedef struct sf_private_tag SNDFILE;

/// Records audio to a WAV file via libsndfile.
class WavWriter {
public:
    WavWriter() = default;
    ~WavWriter();

    // Non-copyable.
    WavWriter(const WavWriter&) = delete;
    WavWriter& operator=(const WavWriter&) = delete;

    /// Start recording to the given file path.
    /// @param filepath     Output WAV file path.
    /// @param channels     Number of channels (1, 2, or 6).
    /// @param sample_rate  Sample rate in Hz.
    /// @return true on success.
    bool startRecording(const std::string& filepath, int channels, int sample_rate);

    /// Write interleaved float frames.
    /// @param data         Pointer to interleaved float samples.
    /// @param frame_count  Number of frames (not samples).
    void writeSamples(const float* data, int frame_count);

    /// Stop recording and close the file.
    void stopRecording();

    /// Whether we are currently recording.
    bool isRecording() const { return sndfile_ != nullptr; }

    /// Elapsed recording time in seconds.
    float getElapsedSeconds() const;

private:
    SNDFILE* sndfile_ = nullptr;
    int channels_ = 0;
    int sample_rate_ = 0;
    long long total_frames_ = 0;
};
