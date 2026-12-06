#pragma once

#include <atomic>
#include <cstddef>
#include <span>
#include <vector>

namespace stools::dsp
{

/// Lock-free ring buffer for one producer thread (the audio thread) and one consumer thread (Q-01). Allocates
/// only in the constructor.
class SpscRingBuffer
{
public:
    /// The capacity is rounded up to a power of two.
    explicit SpscRingBuffer(std::size_t minimumCapacity);

    [[nodiscard]] std::size_t capacity() const noexcept { return samples_.size(); }

    /// Producer: appends what fits and drops the rest; returns the number written.
    std::size_t write(std::span<const float> samples) noexcept;

    /// Consumer: takes up to destination.size() samples; returns the number read.
    std::size_t read(std::span<float> destination) noexcept;
    /// Consumer: number of samples ready to read.
    [[nodiscard]] std::size_t available() const noexcept;
    /// Consumer: discards everything written so far.
    void clear() noexcept;
    /// Consumer: whether write() dropped samples since the last call.
    [[nodiscard]] bool takeOverflow() noexcept;

private:
    std::vector<float> samples_;
    std::size_t mask_;
    std::atomic<std::size_t> writeCount_{0};
    std::atomic<std::size_t> readCount_{0};
    std::atomic<bool> overflow_{false};
};

} // namespace stools::dsp
