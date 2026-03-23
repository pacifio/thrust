#pragma once
#include <atomic>
#include <cstddef>
#include <cstring>

/// Lock-free single-producer / single-consumer ring buffer for float audio
/// samples, designed for use between the synthesis thread and the SDL2 audio
/// callback.  `Capacity` must be a power of two.
class AudioBuffer {
public:
    /// Construct with the given capacity (must be power of two, default 16384).
    explicit AudioBuffer(std::size_t capacity = 16384);
    ~AudioBuffer();

    // Non-copyable, non-movable.
    AudioBuffer(const AudioBuffer&) = delete;
    AudioBuffer& operator=(const AudioBuffer&) = delete;

    /// Producer: write up to `count` samples.  Returns the number actually
    /// written (may be less if the buffer is nearly full).
    int writeSamples(const float* data, int count);

    /// Consumer: read up to `count` samples into `data`.  Returns the number
    /// actually read (may be less if the buffer is nearly empty).
    int readSamples(float* data, int count);

    /// Number of samples available for reading.
    int available() const;

    /// Total capacity in samples.
    int capacity() const { return static_cast<int>(capacity_); }

    /// Reset the buffer to empty (NOT thread-safe -- call only when idle).
    void reset();

private:
    float* buf_ = nullptr;
    std::size_t capacity_;
    std::size_t mask_;

    alignas(64) std::atomic<std::size_t> write_idx_{0};
    alignas(64) std::atomic<std::size_t> read_idx_{0};
};
