#include "crackle_library.h"
#include <algorithm>
#include <cmath>
#include <random>

// We rely on wav_loader for actual file I/O; for now this provides the
// infrastructure to load, trigger, and mix crackle samples.
// Actual WAV loading is done via the companion wav_loader module.

#include "wav_loader.h"

// Platform-portable directory iteration (C++17 <filesystem>).
#include <filesystem>

namespace fs = std::filesystem;

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

static CrackleType typeFromFilename(const std::string& name) {
    // Simple heuristic: match substrings in the filename.
    std::string lower = name;
    std::transform(lower.begin(), lower.end(), lower.begin(),
                   [](unsigned char c){ return std::tolower(c); });

    if (lower.find("backfire") != std::string::npos) return CrackleType::BACKFIRE;
    if (lower.find("hard_pop") != std::string::npos) return CrackleType::HARD_POP;
    if (lower.find("soft_pop") != std::string::npos) return CrackleType::SOFT_POP;
    if (lower.find("burst")   != std::string::npos) return CrackleType::CRACKLE_BURST;
    if (lower.find("gurgle")  != std::string::npos) return CrackleType::GURGLE;
    // Default to soft pop for unrecognised files.
    return CrackleType::SOFT_POP;
}

// ---------------------------------------------------------------------------
// CrackleLibrary
// ---------------------------------------------------------------------------

bool CrackleLibrary::loadSamples(const std::string& directory) {
    sample_bank_.clear();

    if (!fs::exists(directory) || !fs::is_directory(directory)) {
        return false;
    }

    for (const auto& entry : fs::recursive_directory_iterator(directory)) {
        if (!entry.is_regular_file()) continue;
        auto ext = entry.path().extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(),
                       [](unsigned char c){ return std::tolower(c); });
        if (ext != ".wav") continue;

        Sample s;
        int sr = 0;
        if (loadWav(entry.path().string(), s.data, sr)) {
            s.source_sample_rate = sr;
            s.type = typeFromFilename(entry.path().stem().string());
            sample_bank_.push_back(std::move(s));
        }
    }

    return !sample_bank_.empty();
}

void CrackleLibrary::triggerCrackle(CrackleType type, float intensity, float pitch_shift) {
    int idx = pickSample(type);
    if (idx < 0) return;

    int voice = allocateVoice();

    // Randomise pitch +/-10%.
    thread_local std::mt19937 rng{std::random_device{}()};
    std::uniform_real_distribution<float> pitch_rand(0.9f, 1.1f);

    voices_[voice].active = true;
    voices_[voice].sample_index = idx;
    voices_[voice].position = 0.0f;
    voices_[voice].pitch = pitch_shift * pitch_rand(rng);
    voices_[voice].amplitude = std::clamp(intensity, 0.0f, 1.0f);
}

void CrackleLibrary::mixInto(float* output, int samples) {
    for (int v = 0; v < kMaxVoices; ++v) {
        auto& voice = voices_[v];
        if (!voice.active) continue;

        const auto& smp = sample_bank_[voice.sample_index];
        float rate = voice.pitch
                     * (static_cast<float>(smp.source_sample_rate) / static_cast<float>(sample_rate_));

        for (int i = 0; i < samples; ++i) {
            if (voice.position >= static_cast<float>(smp.data.size()) - 1.0f) {
                voice.active = false;
                break;
            }

            // Linear interpolation.
            int idx0 = static_cast<int>(voice.position);
            int idx1 = idx0 + 1;
            float frac = voice.position - static_cast<float>(idx0);

            float val = smp.data[idx0] * (1.0f - frac);
            if (idx1 < static_cast<int>(smp.data.size())) {
                val += smp.data[idx1] * frac;
            }

            output[i] += val * voice.amplitude;
            voice.position += rate;
        }
    }
}

int CrackleLibrary::allocateVoice() {
    // Find a free voice.
    for (int i = 0; i < kMaxVoices; ++i) {
        if (!voices_[i].active) return i;
    }
    // Steal the voice with the highest playback position (most progressed).
    int oldest = 0;
    float max_pos = 0.0f;
    for (int i = 0; i < kMaxVoices; ++i) {
        if (voices_[i].position > max_pos) {
            max_pos = voices_[i].position;
            oldest = i;
        }
    }
    return oldest;
}

int CrackleLibrary::pickSample(CrackleType type) const {
    // Collect indices matching the requested type.
    std::vector<int> candidates;
    for (int i = 0; i < static_cast<int>(sample_bank_.size()); ++i) {
        if (sample_bank_[i].type == type) {
            candidates.push_back(i);
        }
    }
    if (candidates.empty()) {
        // Fall back to any sample.
        if (sample_bank_.empty()) return -1;
        candidates.resize(sample_bank_.size());
        for (int i = 0; i < static_cast<int>(candidates.size()); ++i) candidates[i] = i;
    }

    thread_local std::mt19937 rng{std::random_device{}()};
    std::uniform_int_distribution<int> dist(0, static_cast<int>(candidates.size()) - 1);
    return candidates[dist(rng)];
}
