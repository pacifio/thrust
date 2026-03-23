#include "wav_loader.h"
#include <sndfile.h>

bool loadWav(const std::string& filepath,
             std::vector<float>& out_samples,
             int& out_sample_rate) {
    SF_INFO info{};
    SNDFILE* file = sf_open(filepath.c_str(), SFM_READ, &info);
    if (!file) {
        return false;
    }

    if (info.frames <= 0 || info.channels <= 0) {
        sf_close(file);
        return false;
    }

    out_sample_rate = info.samplerate;

    // Read all frames as interleaved floats.
    std::vector<float> raw(static_cast<std::size_t>(info.frames * info.channels));
    sf_count_t read = sf_readf_float(file, raw.data(), info.frames);
    sf_close(file);

    if (read <= 0) {
        return false;
    }

    // Mix down to mono if multi-channel.
    out_samples.resize(static_cast<std::size_t>(read));
    if (info.channels == 1) {
        out_samples.assign(raw.begin(), raw.begin() + read);
    } else {
        float inv_ch = 1.0f / static_cast<float>(info.channels);
        for (sf_count_t i = 0; i < read; ++i) {
            float sum = 0.0f;
            for (int c = 0; c < info.channels; ++c) {
                sum += raw[static_cast<std::size_t>(i * info.channels + c)];
            }
            out_samples[static_cast<std::size_t>(i)] = sum * inv_ch;
        }
    }

    return true;
}
