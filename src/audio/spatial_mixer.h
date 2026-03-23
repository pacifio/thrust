#pragma once
#include "low_pass_filter.h"

/// Audio buses carrying the various engine sound components.
/// Each pointer references a buffer of `count` float samples.
struct AudioBuses {
    float* exhaust       = nullptr;
    float* intake        = nullptr;
    float* mechanical    = nullptr;
    float* turbo         = nullptr;
    float* supercharger  = nullptr;
    float* gear_whine    = nullptr;
    float* crackle       = nullptr;
    int    count         = 0;
};

/// 5.1 surround and stereo spatial mixer.
/// Pans each audio bus to appropriate channels and extracts LFE content
/// from the exhaust and intake buses via a 120 Hz lowpass.
///
/// Channel layout for 5.1 (6 channels, interleaved):
///   0=FL, 1=FR, 2=C, 3=LFE, 4=RL, 5=RR
class SpatialMixer {
public:
    SpatialMixer() = default;

    /// Initialise with the given sample rate.
    void init(int sample_rate);

    /// Mix all buses into a 6-channel interleaved surround buffer.
    /// `output_6ch` must have room for frames * 6 floats.
    void mixToSurround(const AudioBuses& buses, float* output_6ch, int frames);

    /// Mix all buses into a 2-channel interleaved stereo buffer.
    /// `output_2ch` must have room for frames * 2 floats.
    void mixToStereo(const AudioBuses& buses, float* output_2ch, int frames);

private:
    int sample_rate_ = 44100;

    // LFE extraction filters (120 Hz lowpass).
    LowPassFilter lfe_exhaust_;
    LowPassFilter lfe_intake_;
};
