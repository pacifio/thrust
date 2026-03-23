#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <new>          // std::hardware_destructive_interference_size
#include <type_traits>

/// Lock-free single-producer / single-consumer ring buffer.
///
/// `Capacity` MUST be a power of two so that index masking works correctly.
/// The producer calls push(); the consumer calls pop().  No mutex required.
template <typename T, std::size_t Capacity>
class RingBuffer {
    static_assert(Capacity > 0 && (Capacity & (Capacity - 1)) == 0,
                  "RingBuffer capacity must be a power of two");
    static_assert(std::is_trivially_copyable_v<T>,
                  "RingBuffer element must be trivially copyable");

public:
    RingBuffer() = default;

    // ---- Producer (single thread) ----

    /// Try to push one element.  Returns true on success, false if full.
    bool push(const T& item) {
        const std::size_t w = write_idx_.load(std::memory_order_relaxed);
        const std::size_t next = w + 1;
        // If the buffer is full the next write would collide with the reader.
        if (next - read_idx_.load(std::memory_order_acquire) > Capacity) {
            return false;
        }
        buf_[w & kMask] = item;
        write_idx_.store(next, std::memory_order_release);
        return true;
    }

    // ---- Consumer (single thread) ----

    /// Try to pop one element into `out`.  Returns true on success.
    bool pop(T& out) {
        const std::size_t r = read_idx_.load(std::memory_order_relaxed);
        if (r == write_idx_.load(std::memory_order_acquire)) {
            return false;   // empty
        }
        out = buf_[r & kMask];
        read_idx_.store(r + 1, std::memory_order_release);
        return true;
    }

    // ---- Shared queries ----

    /// Number of elements available for reading.
    std::size_t available() const {
        // write is always >= read; both only increase.
        return write_idx_.load(std::memory_order_acquire)
             - read_idx_.load(std::memory_order_acquire);
    }

    /// Number of free slots available for writing.
    std::size_t free_slots() const {
        return Capacity - available();
    }

    bool empty() const { return available() == 0; }
    bool full()  const { return available() == Capacity; }

    static constexpr std::size_t capacity() { return Capacity; }

private:
    static constexpr std::size_t kMask = Capacity - 1;

    // Keep the two indices on separate cache lines to avoid false sharing
    // between the producer and consumer threads.
    alignas(64) std::atomic<std::size_t> write_idx_{0};
    alignas(64) std::atomic<std::size_t> read_idx_{0};

    T buf_[Capacity]{};
};
