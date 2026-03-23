#include "audio_buffer.h"
#include <algorithm>
#include <cassert>

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

static std::size_t next_power_of_two(std::size_t v) {
    v--;
    v |= v >> 1;
    v |= v >> 2;
    v |= v >> 4;
    v |= v >> 8;
    v |= v >> 16;
    v |= v >> 32;
    return v + 1;
}

// ---------------------------------------------------------------------------
// AudioBuffer
// ---------------------------------------------------------------------------

AudioBuffer::AudioBuffer(std::size_t capacity)
    : capacity_(next_power_of_two(capacity))
    , mask_(capacity_ - 1)
{
    buf_ = new float[capacity_]();
}

AudioBuffer::~AudioBuffer() {
    delete[] buf_;
}

int AudioBuffer::writeSamples(const float* data, int count) {
    if (count <= 0) return 0;

    const std::size_t w = write_idx_.load(std::memory_order_relaxed);
    const std::size_t r = read_idx_.load(std::memory_order_acquire);
    const std::size_t free = capacity_ - (w - r);
    const std::size_t to_write = std::min(static_cast<std::size_t>(count), free);

    // Copy in up to two segments (wrap-around).
    const std::size_t start = w & mask_;
    const std::size_t first_chunk = std::min(to_write, capacity_ - start);
    std::memcpy(buf_ + start, data, first_chunk * sizeof(float));

    if (to_write > first_chunk) {
        std::memcpy(buf_, data + first_chunk, (to_write - first_chunk) * sizeof(float));
    }

    write_idx_.store(w + to_write, std::memory_order_release);
    return static_cast<int>(to_write);
}

int AudioBuffer::readSamples(float* data, int count) {
    if (count <= 0) return 0;

    const std::size_t r = read_idx_.load(std::memory_order_relaxed);
    const std::size_t w = write_idx_.load(std::memory_order_acquire);
    const std::size_t avail = w - r;
    const std::size_t to_read = std::min(static_cast<std::size_t>(count), avail);

    const std::size_t start = r & mask_;
    const std::size_t first_chunk = std::min(to_read, capacity_ - start);
    std::memcpy(data, buf_ + start, first_chunk * sizeof(float));

    if (to_read > first_chunk) {
        std::memcpy(data + first_chunk, buf_, (to_read - first_chunk) * sizeof(float));
    }

    read_idx_.store(r + to_read, std::memory_order_release);
    return static_cast<int>(to_read);
}

int AudioBuffer::available() const {
    const std::size_t w = write_idx_.load(std::memory_order_acquire);
    const std::size_t r = read_idx_.load(std::memory_order_acquire);
    return static_cast<int>(w - r);
}

void AudioBuffer::reset() {
    write_idx_.store(0, std::memory_order_relaxed);
    read_idx_.store(0, std::memory_order_relaxed);
}
