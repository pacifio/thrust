#pragma once

#include "audio_buffer.h"
#include "impulse_generator.h"
#include "convolution_filter.h"
#include "comb_filter.h"
#include "low_pass_filter.h"
#include "high_pass_filter.h"
#include "jitter_filter.h"
#include "delay_line.h"
#include "turbo_audio.h"
#include "supercharger_audio.h"
#include "gear_whine.h"
#include "crackle_library.h"
#include "spatial_mixer.h"
#include "wav_writer.h"
#include "wav_loader.h"
#include "core/engine.h"

#include <string>
#include <vector>
#include <random>

struct SimState;

class Synthesizer {
public:
    Synthesizer();
    ~Synthesizer();
    Synthesizer(const Synthesizer&) = delete;
    Synthesizer& operator=(const Synthesizer&) = delete;

    void init(SimState& state, int sample_rate = 44100);
    void loadEngineConfig(const EngineConfig& config);
    void generateSamples(float* output, int frames);

    void setMasterVolume(float vol) { master_volume_ = vol; }
    float getMasterVolume() const { return master_volume_; }

    bool startRecording(const std::string& filepath);
    void stopRecording();
    bool isRecording() const { return wav_writer_.isRecording(); }
    float getRecordingSeconds() const { return wav_writer_.getElapsedSeconds(); }
    bool loadCrackleSamples(const std::string& directory);
    AudioBuffer& getOutputBuffer() { return output_buffer_; }

private:
    SimState* state_ = nullptr;
    EngineConfig config_{};
    int sample_rate_ = 44100;
    float master_volume_ = 0.85f;

    // Crank-angle tracking
    double crank_angle_ = 0.0;
    std::vector<float> firing_angles_;
    int num_firing_events_ = 0;
    int next_firing_index_ = 0;
    struct ActiveImpulse { std::vector<float> samples; int read_pos = 0; };
    std::vector<ActiveImpulse> active_impulses_;

    // Engine-sim audio parameters
    float dF_F_mix_ = 0.01f;
    float air_noise_ = 0.3f;
    float air_noise_cutoff_ = 2000.0f;
    float conv_amount_ = 1.0f;

    // Leveling filter
    float level_peak_ = 0.001f;
    float level_attenuation_ = 1.0f;
    float level_target_ = 0.7f;
    float level_max_gain_ = 1.5f;
    float level_min_gain_ = 0.0001f;

    // Per-engine character
    float warmth_dry_ = 0.6f;
    float warmth_wet_ = 0.5f;
    float exhaust_gain_ = 1.0f;
    float intake_gain_ = 0.5f;
    float mech_gain_ = 0.3f;

    // Per-engine waveform harmonics (shape the pressure wave per engine type)
    float harmonic_2nd_ = 0.0f;  // 2nd harmonic content
    float harmonic_3rd_ = 0.0f;  // 3rd harmonic content
    float waveform_asymmetry_ = 0.0f; // asymmetric pressure wave (V8 burble)

    // DSP components
    ImpulseGenerator impulse_gen_;
    ConvolutionFilter exhaust_convolver_;
    CombFilter exhaust_comb_;
    CombFilter exhaust_comb2_;         // second comb for richer resonance
    LowPassFilter exhaust_lowpass_;
    LowPassFilter exhaust_warmth_;
    HighPassFilter intake_highpass_;
    LowPassFilter intake_resonance_;
    LowPassFilter air_noise_filter_;
    HighPassFilter dc_blocker_;
    LowPassFilter antialiasing_;

    // Reverb: 4 parallel allpass filters (Schroeder reverb)
    DelayLine reverb_ap1_, reverb_ap2_, reverb_ap3_, reverb_ap4_;
    DelayLine reverb_delay_;           // pre-delay
    float reverb_mix_ = 0.0f;         // wet/dry (0 = no reverb, 0.3 = subtle)
    float reverb_decay_ = 0.0f;

    TurboAudio turbo_;
    SuperchargerAudio supercharger_;
    GearWhine gear_whine_;
    CrackleLibrary crackle_lib_;
    SpatialMixer spatial_mixer_;
    WavWriter wav_writer_;
    AudioBuffer output_buffer_;

    // Scratch buffers
    std::vector<float> impulse_buf_;
    std::vector<float> exhaust_buf_;
    std::vector<float> intake_buf_;
    std::vector<float> mechanical_buf_;
    std::vector<float> turbo_buf_;
    std::vector<float> sc_buf_;
    std::vector<float> gw_buf_;
    std::vector<float> crackle_buf_;
    std::vector<float> mix_buf_;
    std::vector<float> surround_buf_;
    std::vector<float> ir_data_;

    float prev_sample_ = 0.0f;
    std::mt19937 rng_{42};
    std::uniform_real_distribution<float> noise_dist_{-1.0f, 1.0f};

    // Allpass state for reverb
    float ap1_state_ = 0.0f, ap2_state_ = 0.0f;
    float ap3_state_ = 0.0f, ap4_state_ = 0.0f;

    void processExhaustPath(int frames);
    void processIntakePath(int frames);
    void processMechanicalPath(int frames);
    float processReverb(float in);
    float levelingSample(float x);
};
