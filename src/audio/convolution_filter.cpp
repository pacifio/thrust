#include "convolution_filter.h"
#include <algorithm>
#include <cstring>

void ConvolutionFilter::loadImpulseResponse(const float* ir, int length) {
    length = std::min(length, kMaxIR);
    ir_.assign(ir, ir + length);
    shift_register_.assign(length, 0.0f);
    shift_offset_ = 0;
}

void ConvolutionFilter::process(const float* input, float* output, int samples) {
    if (ir_.empty()) {
        std::memcpy(output, input, samples * sizeof(float));
        return;
    }

    const int ir_len = static_cast<int>(ir_.size());
    const float* ir_data = ir_.data();
    float* sr = shift_register_.data();

    for (int s = 0; s < samples; ++s) {
        // Write new sample into shift register
        sr[shift_offset_] = input[s];

        // Convolve: sum(ir[i] * shift_register[(offset + i) % ir_len])
        float result = 0.0f;
        int remaining = ir_len - shift_offset_;

        // First part: from shift_offset_ to end
        for (int i = 0; i < remaining; ++i) {
            result += ir_data[i] * sr[shift_offset_ + i];
        }
        // Second part: wrapped around from 0
        for (int i = remaining; i < ir_len; ++i) {
            result += ir_data[i] * sr[i - remaining];
        }

        output[s] = result;

        // Advance shift register (backwards)
        shift_offset_ = (shift_offset_ - 1 + ir_len) % ir_len;
    }
}

void ConvolutionFilter::reset() {
    std::fill(shift_register_.begin(), shift_register_.end(), 0.0f);
    shift_offset_ = 0;
}
