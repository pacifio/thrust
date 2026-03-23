#include "wav_writer.h"
#include <sndfile.h>

WavWriter::~WavWriter() {
    stopRecording();
}

bool WavWriter::startRecording(const std::string& filepath, int channels, int sample_rate) {
    stopRecording();  // close any existing file

    SF_INFO info{};
    info.samplerate = sample_rate;
    info.channels   = channels;
    info.format     = SF_FORMAT_WAV | SF_FORMAT_FLOAT;

    sndfile_ = sf_open(filepath.c_str(), SFM_WRITE, &info);
    if (!sndfile_) {
        return false;
    }

    channels_     = channels;
    sample_rate_  = sample_rate;
    total_frames_ = 0;

    return true;
}

void WavWriter::writeSamples(const float* data, int frame_count) {
    if (!sndfile_ || frame_count <= 0) return;

    sf_count_t written = sf_writef_float(sndfile_, data, frame_count);
    total_frames_ += written;
}

void WavWriter::stopRecording() {
    if (sndfile_) {
        sf_close(sndfile_);
        sndfile_ = nullptr;
    }
}

float WavWriter::getElapsedSeconds() const {
    if (sample_rate_ <= 0) return 0.0f;
    return static_cast<float>(total_frames_) / static_cast<float>(sample_rate_);
}
