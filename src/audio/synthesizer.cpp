#include "synthesizer.h"
#include "util/state.h"
#include "util/math_util.h"

#include <algorithm>
#include <cmath>
#include <cstring>

static constexpr float SPEED_OF_SOUND = 343.0f;
static constexpr float PI = 3.14159265358979f;

Synthesizer::Synthesizer() : output_buffer_(16384) {}
Synthesizer::~Synthesizer() { stopRecording(); }

void Synthesizer::init(SimState& state, int sample_rate) {
    state_ = &state;
    sample_rate_ = sample_rate;

    impulse_gen_.setSampleRate(sample_rate);
    turbo_ = TurboAudio(sample_rate);
    supercharger_ = SuperchargerAudio(sample_rate);
    gear_whine_ = GearWhine(sample_rate);
    crackle_lib_.setSampleRate(sample_rate);
    spatial_mixer_.init(sample_rate);

    constexpr int kMax = 2048;
    impulse_buf_.resize(kMax, 0.0f);
    exhaust_buf_.resize(kMax, 0.0f);
    intake_buf_.resize(kMax, 0.0f);
    mechanical_buf_.resize(kMax, 0.0f);
    turbo_buf_.resize(kMax, 0.0f);
    sc_buf_.resize(kMax, 0.0f);
    gw_buf_.resize(kMax, 0.0f);
    crackle_buf_.resize(kMax, 0.0f);
    mix_buf_.resize(kMax, 0.0f);
    surround_buf_.resize(kMax * 6, 0.0f);

    // Reverb delay lines (Schroeder-style allpass diffusers)
    reverb_ap1_ = DelayLine(sample_rate);
    reverb_ap2_ = DelayLine(sample_rate);
    reverb_ap3_ = DelayLine(sample_rate);
    reverb_ap4_ = DelayLine(sample_rate);
    reverb_delay_ = DelayLine(sample_rate);

    output_buffer_.reset();
    prev_sample_ = 0.0f;
    level_peak_ = 0.001f;
    level_attenuation_ = 1.0f;
}

// ═══════════════════════════════════════════════════════════════════════════
void Synthesizer::loadEngineConfig(const EngineConfig& config) {
    config_ = config;

    // Build firing angle table
    firing_angles_.clear();
    if (!config_.firing_order.empty() && !config_.firing_angles_deg.empty()) {
        for (int cyl : config_.firing_order) {
            if (cyl >= 0 && cyl < (int)config_.firing_angles_deg.size())
                firing_angles_.push_back(config_.firing_angles_deg[cyl]);
        }
    }
    if (firing_angles_.empty()) {
        int n = std::max(1, config_.cylinder_count);
        float interval = 720.0f / (float)n;
        for (int i = 0; i < n; ++i)
            firing_angles_.push_back(interval * (float)i);
    }
    std::sort(firing_angles_.begin(), firing_angles_.end());
    num_firing_events_ = (int)firing_angles_.size();
    next_firing_index_ = 0;
    crank_angle_ = 0.0;
    active_impulses_.clear();
    prev_sample_ = 0.0f;

    // ── Classify engine ──
    bool is_diesel = config_.is_diesel;
    int cyls = config_.cylinder_count;
    float bank = config_.bank_angle_deg;
    float redline = config_.redline_rpm;
    bool is_v8 = (cyls == 8 && bank >= 80.0f);
    bool is_v12 = (cyls == 12);
    bool is_v10 = (cyls == 10);
    bool is_high_rev = (redline >= 9000.0f);
    bool is_screamer = (redline >= 14000.0f);

    float ir_dur, ir_decay, refl_sign;
    float ex_cutoff, warm_freq, warm_q;
    float comb_del, comb_fb, comb2_del, comb2_fb;
    float in_hp, in_res;
    float rev_mix, rev_decay;

    // ════════════════════════════════════════════════════════════════
    // PER-ENGINE AUDIO CHARACTER
    // Each engine type gets unique:
    //   - IR shape (exhaust resonance)
    //   - Comb filter tuning (pipe harmonics)
    //   - Warmth filter (body/bassy character)
    //   - Harmonic content (waveform shape)
    //   - Reverb amount (environmental echo)
    // ════════════════════════════════════════════════════════════════

    if (is_diesel) {
        ir_dur=0.03f; ir_decay=30.0f; refl_sign=-0.3f;
        ex_cutoff=2000; warm_freq=300; warm_q=2.0f;
        comb_del=0.005f; comb_fb=0.2f; comb2_del=0.003f; comb2_fb=0.15f;
        in_hp=100; in_res=800;
        dF_F_mix_=0.03f; air_noise_=0.15f;
        warmth_dry_=0.5f; warmth_wet_=0.6f;
        exhaust_gain_=1.0f; intake_gain_=0.3f; mech_gain_=0.5f;
        harmonic_2nd_=0.1f; harmonic_3rd_=0.3f; waveform_asymmetry_=0.0f;
        rev_mix=0.08f; rev_decay=0.3f;  // minimal reverb — industrial

    } else if (is_v8) {
        ir_dur=0.045f; ir_decay=8.0f; refl_sign=-0.9f;
        ex_cutoff=2500; warm_freq=400; warm_q=3.0f;
        comb_del=0.015f; comb_fb=0.5f; comb2_del=0.009f; comb2_fb=0.35f;
        in_hp=150; in_res=1500;
        dF_F_mix_=0.01f; air_noise_=0.25f;
        warmth_dry_=0.3f; warmth_wet_=0.75f;
        exhaust_gain_=1.2f; intake_gain_=0.4f; mech_gain_=0.2f;
        // V8 cross-plane: strong 2nd harmonic creates the "burble"
        harmonic_2nd_=0.4f; harmonic_3rd_=0.15f; waveform_asymmetry_=0.3f;
        rev_mix=0.15f; rev_decay=0.4f;  // garage echo

    } else if (is_screamer) {  // F1
        ir_dur=0.02f; ir_decay=50.0f; refl_sign=-0.4f;
        ex_cutoff=10000; warm_freq=3000; warm_q=1.0f;
        comb_del=0.002f; comb_fb=0.1f; comb2_del=0.0015f; comb2_fb=0.08f;
        in_hp=800; in_res=6000;
        dF_F_mix_=0.06f; air_noise_=0.08f;
        warmth_dry_=0.95f; warmth_wet_=0.1f;
        exhaust_gain_=0.8f; intake_gain_=0.8f; mech_gain_=0.1f;
        // F1: very pure tone, strong fundamental, screaming induction
        harmonic_2nd_=0.15f; harmonic_3rd_=0.05f; waveform_asymmetry_=0.0f;
        rev_mix=0.2f; rev_decay=0.5f;  // track echo / open air

    } else if (is_v12 || (is_v10 && is_high_rev)) {  // Ferrari V12, LFA V10
        ir_dur=0.035f; ir_decay=15.0f; refl_sign=-0.5f;
        ex_cutoff=7000; warm_freq=1500; warm_q=1.5f;
        comb_del=0.007f; comb_fb=0.3f; comb2_del=0.005f; comb2_fb=0.2f;
        in_hp=400; in_res=5000;
        dF_F_mix_=0.04f; air_noise_=0.12f;
        warmth_dry_=0.8f; warmth_wet_=0.3f;
        exhaust_gain_=0.9f; intake_gain_=0.7f; mech_gain_=0.1f;
        // V12/V10: harmonically rich, singing character
        harmonic_2nd_=0.25f; harmonic_3rd_=0.2f; waveform_asymmetry_=0.1f;
        rev_mix=0.18f; rev_decay=0.45f;  // concert hall / tunnel echo

    } else if (cyls <= 4) {  // I4
        ir_dur=0.04f; ir_decay=12.0f; refl_sign=-0.6f;
        ex_cutoff=4500; warm_freq=900; warm_q=2.0f;
        comb_del=0.01f; comb_fb=0.35f; comb2_del=0.007f; comb2_fb=0.25f;
        in_hp=200; in_res=3000;
        dF_F_mix_=0.025f; air_noise_=0.2f;
        warmth_dry_=0.55f; warmth_wet_=0.5f;
        exhaust_gain_=1.0f; intake_gain_=0.5f; mech_gain_=0.25f;
        // I4 turbo: raspy, odd harmonics dominate
        harmonic_2nd_=0.15f; harmonic_3rd_=0.35f; waveform_asymmetry_=0.2f;
        rev_mix=0.12f; rev_decay=0.35f;

    } else {  // V6, I6
        ir_dur=0.04f; ir_decay=10.0f; refl_sign=-0.6f;
        ex_cutoff=4000; warm_freq=700; warm_q=2.0f;
        comb_del=0.011f; comb_fb=0.4f; comb2_del=0.007f; comb2_fb=0.25f;
        in_hp=200; in_res=2500;
        dF_F_mix_=0.02f; air_noise_=0.2f;
        warmth_dry_=0.6f; warmth_wet_=0.45f;
        exhaust_gain_=1.0f; intake_gain_=0.5f; mech_gain_=0.2f;
        harmonic_2nd_=0.2f; harmonic_3rd_=0.2f; waveform_asymmetry_=0.15f;
        rev_mix=0.12f; rev_decay=0.35f;
    }

    reverb_mix_ = rev_mix;
    reverb_decay_ = rev_decay;

    // ── Procedural IR ──
    if (!config_.impulse_response_file.empty()) {
        std::vector<float> ir_samples; int ir_sr = 0;
        if (loadWav(config_.impulse_response_file, ir_samples, ir_sr))
            exhaust_convolver_.loadImpulseResponse(ir_samples.data(), (int)ir_samples.size());
    }
    if (!exhaust_convolver_.isLoaded()) {
        int ir_len = static_cast<int>(ir_dur * sample_rate_);
        ir_data_.assign(ir_len, 0.0f);
        ir_data_[0] = 1.0f;
        if (ir_len > 1) ir_data_[1] = 0.5f;

        float pipe = config_.exhaust_position_rear_m;
        int del = std::max(2, (int)((pipe * 2.0f / SPEED_OF_SOUND) * sample_rate_));
        float d = 0.4f;
        for (int r = 1; r <= 6; ++r) {
            int pos = del * r;
            if (pos >= ir_len) break;
            ir_data_[pos] += ((r % 2) ? refl_sign : 1.0f) * d;
            d *= 0.5f;
        }
        for (int i = 0; i < ir_len; ++i)
            ir_data_[i] *= std::exp(-ir_decay * (float)i / ir_len);

        float peak = 0.0f;
        for (auto& s : ir_data_) peak = std::max(peak, std::fabs(s));
        if (peak > 0) for (auto& s : ir_data_) s /= peak;

        exhaust_convolver_.loadImpulseResponse(ir_data_.data(), ir_len);
    }

    // ── Configure filters ──
    exhaust_comb_.setDelay(comb_del);
    exhaust_comb_.setFeedback(comb_fb);
    exhaust_comb2_.setDelay(comb2_del);
    exhaust_comb2_.setFeedback(comb2_fb);
    exhaust_lowpass_.setQ(0.8f);
    exhaust_lowpass_.setCutoff(ex_cutoff, (float)sample_rate_);
    exhaust_warmth_.setQ(warm_q);
    exhaust_warmth_.setCutoff(warm_freq, (float)sample_rate_);
    intake_highpass_.setQ(0.707f);
    intake_highpass_.setCutoff(in_hp, (float)sample_rate_);
    intake_resonance_.setQ(2.0f);
    intake_resonance_.setCutoff(in_res, (float)sample_rate_);
    air_noise_filter_.setQ(0.707f);
    air_noise_filter_.setCutoff(2000.0f, (float)sample_rate_);
    dc_blocker_.setQ(0.707f);
    dc_blocker_.setCutoff(10.0f, (float)sample_rate_);
    antialiasing_.setQ(0.707f);
    antialiasing_.setCutoff(sample_rate_ * 0.45f, (float)sample_rate_);
    gear_whine_.setToothCount(25);

    // Reverb allpass delays (prime numbers in samples for diffusion)
    reverb_ap1_.setDelay(1051.0f);  // ~24ms
    reverb_ap2_.setDelay(337.0f);   // ~7.6ms
    reverb_ap3_.setDelay(113.0f);   // ~2.6ms
    reverb_ap4_.setDelay(1627.0f);  // ~37ms
    reverb_delay_.setDelay(241.0f); // ~5.5ms pre-delay

    level_peak_ = 0.001f;
    level_attenuation_ = 1.0f;
}

// ═══════════════════════════════════════════════════════════════════════════
void Synthesizer::generateSamples(float* output, int frames) {
    if (!state_ || frames <= 0) {
        std::memset(output, 0, frames * 2 * sizeof(float));
        return;
    }

    if ((int)impulse_buf_.size() < frames) {
        impulse_buf_.resize(frames); exhaust_buf_.resize(frames);
        intake_buf_.resize(frames); mechanical_buf_.resize(frames);
        turbo_buf_.resize(frames); sc_buf_.resize(frames);
        gw_buf_.resize(frames); crackle_buf_.resize(frames);
        mix_buf_.resize(frames); surround_buf_.resize(frames * 6);
    }
    std::memset(impulse_buf_.data(), 0, frames * sizeof(float));
    std::memset(turbo_buf_.data(), 0, frames * sizeof(float));
    std::memset(sc_buf_.data(), 0, frames * sizeof(float));
    std::memset(gw_buf_.data(), 0, frames * sizeof(float));
    std::memset(crackle_buf_.data(), 0, frames * sizeof(float));

    float rpm = state_->rpm.load(std::memory_order_relaxed);
    float throttle = state_->throttle_position.load(std::memory_order_relaxed);
    double deg_per_sample = (double)rpm * 6.0 / (double)sample_rate_;

    // Cubic RPM attenuation
    float rpm_rad = rpm * 0.10472f;
    float rpm_atten = std::min(rpm_rad, 40.0f) / 40.0f;
    rpm_atten = rpm_atten * rpm_atten * rpm_atten;

    float base_amp = (0.5f + 0.3f * throttle) * rpm_atten;

    // ══════════════════════════════════════════════════════════════════
    // STEP 1: Continuous pressure waveform with per-engine harmonics
    // ══════════════════════════════════════════════════════════════════
    for (int i = 0; i < frames; ++i) {
        crank_angle_ += deg_per_sample;
        if (crank_angle_ >= 720.0) crank_angle_ -= 720.0;

        float pressure = 0.0f;
        if (num_firing_events_ > 0) {
            float bump_width = 720.0f / num_firing_events_;
            float half_width = bump_width * 0.5f;

            for (int c = 0; c < num_firing_events_; ++c) {
                float fa = firing_angles_[c];
                float diff = (float)crank_angle_ - fa;
                if (diff > 360.0f) diff -= 720.0f;
                if (diff < -360.0f) diff += 720.0f;

                float abs_diff = std::fabs(diff);
                if (abs_diff < half_width) {
                    float t = abs_diff / half_width;

                    // Fundamental: raised cosine
                    float bump = 0.5f * (1.0f + std::cos(PI * t));

                    // Add harmonics for richer tone (per-engine tuned)
                    bump += harmonic_2nd_ * 0.5f * (1.0f + std::cos(2.0f * PI * t));
                    bump += harmonic_3rd_ * 0.5f * (1.0f + std::cos(3.0f * PI * t));

                    // Asymmetry: makes one side of the wave steeper (V8 burble)
                    if (waveform_asymmetry_ > 0.0f && diff > 0.0f) {
                        bump *= (1.0f + waveform_asymmetry_);
                    }

                    pressure += bump;
                }
            }
            // Normalize by number of events to prevent accumulation
            pressure /= (float)num_firing_events_ * (1.0f + harmonic_2nd_ + harmonic_3rd_);
        }

        impulse_buf_[i] = pressure * base_amp;
    }

    // ══════════════════════════════════════════════════════════════════
    // STEP 2: DC block → derivative → air noise → split paths
    // ══════════════════════════════════════════════════════════════════
    for (int i = 0; i < frames; ++i) {
        float ac = dc_blocker_.process(impulse_buf_[i]);
        float deriv = (ac - prev_sample_) * 0.5f;
        prev_sample_ = ac;
        float sig = deriv * dF_F_mix_ + ac * (1.0f - dF_F_mix_);

        float noise = air_noise_filter_.process(noise_dist_(rng_));
        float r_n = noise * 0.5f + 0.5f;
        float mixed = sig * (air_noise_ * r_n + (1.0f - air_noise_));

        exhaust_buf_[i]    = mixed * exhaust_gain_;
        intake_buf_[i]     = deriv * intake_gain_ * 0.2f;
        mechanical_buf_[i] = noise * mech_gain_ * 0.05f;
    }

    // Steps 3-6: Process paths
    processExhaustPath(frames);
    processIntakePath(frames);
    processMechanicalPath(frames);

    // Steps 7-9: Turbo, SC, gear whine
    float spool = state_->turbo_spool.load(std::memory_order_relaxed);
    bool bov = state_->bov_triggered.load(std::memory_order_relaxed);
    if (config_.forced_induction_type == ForcedInduction::TURBO ||
        config_.forced_induction_type == ForcedInduction::TWIN_TURBO) {
        turbo_.tick(spool, throttle, bov);
        turbo_.generateSamples(turbo_buf_.data(), frames);
        if (bov) state_->bov_triggered.store(false, std::memory_order_relaxed);
    }
    if (config_.forced_induction_type == ForcedInduction::SUPERCHARGED) {
        float sc = state_->sc_rpm.load(std::memory_order_relaxed);
        float bo = state_->turbo_psi.load(std::memory_order_relaxed);
        supercharger_.tick(sc, throttle, bo, config_.max_boost_psi);
        supercharger_.generateSamples(sc_buf_.data(), frames);
    }
    if (config_.straight_cut_gears) {
        float tq = state_->torque_nm.load(std::memory_order_relaxed);
        float gi = state_->gear_whine_intensity.load(std::memory_order_relaxed);
        gear_whine_.tick(rpm, tq, config_.redline_rpm * 2.0f, gi);
        gear_whine_.generateSamples(gw_buf_.data(), frames);
    }

    // Step 10: Mix
    for (int i = 0; i < frames; ++i) {
        mix_buf_[i] = exhaust_buf_[i]
                     + intake_buf_[i] * 0.15f
                     + mechanical_buf_[i] * 0.05f
                     + turbo_buf_[i]*0.25f + sc_buf_[i]*0.3f + gw_buf_[i]*0.2f;
    }
    if (state_->decel_crackle_active.load(std::memory_order_relaxed) && crackle_lib_.sampleCount() > 0) {
        crackle_lib_.mixInto(crackle_buf_.data(), frames);
        for (int i = 0; i < frames; ++i) mix_buf_[i] += crackle_buf_[i];
    }

    // Step 11: Reverb + RPM volume + leveling → output
    float idle = config_.idle_rpm > 0 ? config_.idle_rpm : 800.0f;
    float redline = config_.redline_rpm > 0 ? config_.redline_rpm : 7000.0f;
    float rpm_frac = (rpm - idle * 0.5f) / (redline - idle * 0.5f);
    rpm_frac = std::max(0.0f, std::min(1.0f, rpm_frac));
    float rpm_volume = 0.15f + 0.85f * std::sqrt(rpm_frac);

    for (int i = 0; i < frames; ++i) {
        float s = mix_buf_[i] * master_volume_ * rpm_volume;

        // Add reverb (echo/space)
        float reverbed = processReverb(s);
        s = s * (1.0f - reverb_mix_) + reverbed * reverb_mix_;

        s = levelingSample(s);
        s = antialiasing_.process(s);
        s = std::max(-1.0f, std::min(1.0f, s));

        output[i * 2]     = s;
        output[i * 2 + 1] = s * 0.98f;
    }
    if (wav_writer_.isRecording()) wav_writer_.writeSamples(output, frames);
}

// ═══════════════════════════════════════════════════════════════════════════
void Synthesizer::processExhaustPath(int frames) {
    if (exhaust_convolver_.isLoaded()) {
        std::memset(mix_buf_.data(), 0, frames * sizeof(float));
        exhaust_convolver_.process(exhaust_buf_.data(), mix_buf_.data(), frames);
        std::memcpy(exhaust_buf_.data(), mix_buf_.data(), frames * sizeof(float));
    }
    // Two comb filters in series for richer pipe resonance
    for (int i = 0; i < frames; ++i)
        exhaust_buf_[i] = exhaust_comb_.process(exhaust_buf_[i]);
    for (int i = 0; i < frames; ++i)
        exhaust_buf_[i] = exhaust_comb2_.process(exhaust_buf_[i]);
    // Warmth (per-engine resonant body)
    for (int i = 0; i < frames; ++i) {
        float w = exhaust_warmth_.process(exhaust_buf_[i]);
        exhaust_buf_[i] = exhaust_buf_[i] * warmth_dry_ + w * warmth_wet_;
    }
    for (int i = 0; i < frames; ++i)
        exhaust_buf_[i] = exhaust_lowpass_.process(exhaust_buf_[i]);
}

void Synthesizer::processIntakePath(int frames) {
    for (int i = 0; i < frames; ++i)
        intake_buf_[i] = intake_highpass_.process(intake_buf_[i]);
    for (int i = 0; i < frames; ++i)
        intake_buf_[i] = intake_resonance_.process(intake_buf_[i]);
}

void Synthesizer::processMechanicalPath(int frames) {
    float rpm = state_ ? state_->rpm.load(std::memory_order_relaxed) : 800.0f;
    float f = std::min(rpm / config_.redline_rpm, 1.0f) * 0.3f;
    for (int i = 0; i < frames; ++i)
        mechanical_buf_[i] *= f;
}

// ═══════════════════════════════════════════════════════════════════════════
// Schroeder allpass reverb — gives space and echo character
// ═══════════════════════════════════════════════════════════════════════════
float Synthesizer::processReverb(float in) {
    float g = reverb_decay_;

    // Pre-delay
    reverb_delay_.write(in);
    float delayed = reverb_delay_.read();

    // 4 cascaded allpass filters for diffuse reflections
    // Allpass: y = -g*x + x_delayed + g*y_delayed
    auto allpass = [](DelayLine& dl, float x, float g, float& state) -> float {
        dl.write(x);
        float delayed_val = dl.read();
        float y = -g * x + delayed_val + g * state;
        state = y;
        return y;
    };

    float s = allpass(reverb_ap1_, delayed, g, ap1_state_);
    s = allpass(reverb_ap2_, s, g * 0.9f, ap2_state_);
    s = allpass(reverb_ap3_, s, g * 0.8f, ap3_state_);
    s = allpass(reverb_ap4_, s, g * 0.7f, ap4_state_);

    return s;
}

// ═══════════════════════════════════════════════════════════════════════════
float Synthesizer::levelingSample(float x) {
    float ax = std::fabs(x);
    float release = 1.0f - 1.0f / (sample_rate_ * 0.1f);
    level_peak_ = release * level_peak_;
    if (ax > level_peak_) level_peak_ = ax;
    if (level_peak_ < 0.0001f) level_peak_ = 0.0001f;

    float desired = level_target_ / level_peak_;
    desired = std::max(0.01f, std::min(1.0f, desired));
    float smooth = 1.0f - 1.0f / (sample_rate_ * 0.02f);
    level_attenuation_ = smooth * level_attenuation_ + (1.0f - smooth) * desired;
    return x * level_attenuation_;
}

bool Synthesizer::startRecording(const std::string& fp) {
    int ch = state_ ? (state_->audio_channel_mode.load() == 1 ? 6 : 2) : 2;
    return wav_writer_.startRecording(fp, ch, sample_rate_);
}
void Synthesizer::stopRecording() { wav_writer_.stopRecording(); }
bool Synthesizer::loadCrackleSamples(const std::string& d) { return crackle_lib_.loadSamples(d); }
