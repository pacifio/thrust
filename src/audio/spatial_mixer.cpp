#include "spatial_mixer.h"
#include <algorithm>
#include <cstring>

// Channel indices for 5.1 surround.
enum Ch { FL = 0, FR = 1, C = 2, LFE = 3, RL = 4, RR = 5 };

// ---------------------------------------------------------------------------
// Pan coefficients per bus  (FL, FR, C, RL, RR)
// These place the exhaust behind, intake in front, etc.
// ---------------------------------------------------------------------------

struct PanCoeffs { float fl, fr, c, rl, rr; };

static constexpr PanCoeffs kExhaust      = { 0.15f, 0.15f, 0.0f, 0.50f, 0.50f };
static constexpr PanCoeffs kIntake       = { 0.40f, 0.40f, 0.30f, 0.0f,  0.0f  };
static constexpr PanCoeffs kMechanical   = { 0.30f, 0.30f, 0.20f, 0.10f, 0.10f };
static constexpr PanCoeffs kTurbo        = { 0.25f, 0.25f, 0.10f, 0.20f, 0.20f };
static constexpr PanCoeffs kSupercharger = { 0.35f, 0.35f, 0.15f, 0.10f, 0.10f };
static constexpr PanCoeffs kGearWhine    = { 0.20f, 0.20f, 0.10f, 0.25f, 0.25f };
static constexpr PanCoeffs kCrackle      = { 0.10f, 0.10f, 0.0f, 0.45f, 0.45f };

// ---------------------------------------------------------------------------
// Helper: pan a mono bus into a 6-ch interleaved buffer (additive).
// ---------------------------------------------------------------------------

static void panBus(const float* mono, int frames, float* out6,
                   const PanCoeffs& pan, LowPassFilter* lfe_filter) {
    if (!mono) return;
    for (int i = 0; i < frames; ++i) {
        float s = mono[i];
        int base = i * 6;
        out6[base + FL]  += s * pan.fl;
        out6[base + FR]  += s * pan.fr;
        out6[base + C]   += s * pan.c;
        out6[base + RL]  += s * pan.rl;
        out6[base + RR]  += s * pan.rr;

        // LFE extraction (only for buses that contribute).
        if (lfe_filter) {
            out6[base + LFE] += lfe_filter->process(s) * 0.5f;
        }
    }
}

// ---------------------------------------------------------------------------
// SpatialMixer
// ---------------------------------------------------------------------------

void SpatialMixer::init(int sample_rate) {
    sample_rate_ = sample_rate;

    // Configure LFE extraction lowpass at 120 Hz.
    lfe_exhaust_.setQ(0.707f);
    lfe_exhaust_.setCutoff(120.0f, static_cast<float>(sample_rate));
    lfe_intake_.setQ(0.707f);
    lfe_intake_.setCutoff(120.0f, static_cast<float>(sample_rate));
}

void SpatialMixer::mixToSurround(const AudioBuses& buses, float* output_6ch, int frames) {
    std::memset(output_6ch, 0, frames * 6 * sizeof(float));

    panBus(buses.exhaust,      frames, output_6ch, kExhaust,      &lfe_exhaust_);
    panBus(buses.intake,       frames, output_6ch, kIntake,       &lfe_intake_);
    panBus(buses.mechanical,   frames, output_6ch, kMechanical,   nullptr);
    panBus(buses.turbo,        frames, output_6ch, kTurbo,        nullptr);
    panBus(buses.supercharger, frames, output_6ch, kSupercharger, nullptr);
    panBus(buses.gear_whine,   frames, output_6ch, kGearWhine,    nullptr);
    panBus(buses.crackle,      frames, output_6ch, kCrackle,      nullptr);
}

void SpatialMixer::mixToStereo(const AudioBuses& buses, float* output_2ch, int frames) {
    std::memset(output_2ch, 0, frames * 2 * sizeof(float));

    // Simple stereo downmix: sum all buses with slight left/right spread.
    auto mixBusStereo = [&](const float* mono, float left_gain, float right_gain) {
        if (!mono) return;
        for (int i = 0; i < frames; ++i) {
            float s = mono[i];
            output_2ch[i * 2 + 0] += s * left_gain;
            output_2ch[i * 2 + 1] += s * right_gain;
        }
    };

    mixBusStereo(buses.exhaust,      0.45f, 0.45f);
    mixBusStereo(buses.intake,       0.40f, 0.40f);
    mixBusStereo(buses.mechanical,   0.30f, 0.30f);
    mixBusStereo(buses.turbo,        0.25f, 0.25f);
    mixBusStereo(buses.supercharger, 0.30f, 0.30f);
    mixBusStereo(buses.gear_whine,   0.20f, 0.20f);
    mixBusStereo(buses.crackle,      0.35f, 0.35f);
}
