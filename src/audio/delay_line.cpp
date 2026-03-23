#include "delay_line.h"
#include <algorithm>
#include <cmath>
#include <cstring>

DelayLine::DelayLine(int max_delay_samples) {
    buffer_.resize(std::max(2, max_delay_samples + 1), 0.0f);
}

void DelayLine::setDelay(float samples) {
    delay_ = std::clamp(samples, 0.0f, static_cast<float>(buffer_.size() - 1));
}

void DelayLine::write(float sample) {
    buffer_[write_pos_] = sample;
    write_pos_ = (write_pos_ + 1) % static_cast<int>(buffer_.size());
}

float DelayLine::read() const {
    int size = static_cast<int>(buffer_.size());

    // Fractional delay via linear interpolation.
    float read_pos_f = static_cast<float>(write_pos_) - delay_;
    if (read_pos_f < 0.0f) read_pos_f += static_cast<float>(size);

    int idx0 = static_cast<int>(read_pos_f);
    int idx1 = (idx0 + 1) % size;
    float frac = read_pos_f - std::floor(read_pos_f);

    return buffer_[idx0] * (1.0f - frac) + buffer_[idx1] * frac;
}

void DelayLine::reset() {
    std::fill(buffer_.begin(), buffer_.end(), 0.0f);
    write_pos_ = 0;
}
