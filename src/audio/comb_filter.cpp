#include "comb_filter.h"
#include <algorithm>
#include <cmath>
#include <cstring>

CombFilter::CombFilter(float max_delay_seconds, int sample_rate)
    : sample_rate_(sample_rate)
{
    int max_samples = static_cast<int>(max_delay_seconds * sample_rate) + 1;
    buffer_.resize(max_samples, 0.0f);
}

void CombFilter::setDelay(float seconds) {
    delay_samples_ = std::max(1, static_cast<int>(seconds * sample_rate_));
    delay_samples_ = std::min(delay_samples_, static_cast<int>(buffer_.size()) - 1);
}

void CombFilter::setFeedback(float coeff) {
    feedback_ = std::clamp(coeff, -0.99f, 0.99f);
}

float CombFilter::process(float input) {
    int read_pos = write_pos_ - delay_samples_;
    if (read_pos < 0) {
        read_pos += static_cast<int>(buffer_.size());
    }

    float delayed = buffer_[read_pos];
    float output = input + delayed * feedback_;

    buffer_[write_pos_] = output;
    write_pos_ = (write_pos_ + 1) % static_cast<int>(buffer_.size());

    return output;
}

void CombFilter::reset() {
    std::fill(buffer_.begin(), buffer_.end(), 0.0f);
    write_pos_ = 0;
}
