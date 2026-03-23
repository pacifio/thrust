#pragma once
#include <string>
#include <vector>

/// Load a WAV file into a float sample buffer via libsndfile.
/// Supports 16-bit PCM and 32-bit float WAV files.  Multi-channel files
/// are mixed down to mono.
///
/// @param filepath          Path to the .wav file.
/// @param out_samples       Output: mono float samples normalised to [-1, 1].
/// @param out_sample_rate   Output: sample rate of the loaded file.
/// @return true on success, false on any error.
bool loadWav(const std::string& filepath,
             std::vector<float>& out_samples,
             int& out_sample_rate);
