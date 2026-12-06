#include "dsp/SpscRingBuffer.h"

#include <algorithm>

namespace stools::dsp
{
namespace
{
std::size_t nextPowerOfTwo(std::size_t value)
{
    std::size_t power = 1;
    while (power < value)
        power *= 2;
    return power;
}
} // namespace

SpscRingBuffer::SpscRingBuffer(std::size_t minimumCapacity)
    : samples_(nextPowerOfTwo(minimumCapacity)), mask_(samples_.size() - 1)
{
}

std::size_t SpscRingBuffer::write(std::span<const float> samples) noexcept
{
    const std::size_t written = writeCount_.load(std::memory_order_relaxed);
    const std::size_t free = capacity() - (written - readCount_.load(std::memory_order_acquire));
    const std::size_t count = std::min(free, samples.size());
    for (std::size_t index = 0; index < count; ++index)
        samples_[(written + index) & mask_] = samples[index];
    writeCount_.store(written + count, std::memory_order_release);
    if (count < samples.size())
        overflow_.store(true, std::memory_order_relaxed);
    return count;
}

std::size_t SpscRingBuffer::read(std::span<float> destination) noexcept
{
    const std::size_t alreadyRead = readCount_.load(std::memory_order_relaxed);
    const std::size_t count = std::min(available(), destination.size());
    for (std::size_t index = 0; index < count; ++index)
        destination[index] = samples_[(alreadyRead + index) & mask_];
    readCount_.store(alreadyRead + count, std::memory_order_release);
    return count;
}

std::size_t SpscRingBuffer::available() const noexcept
{
    return writeCount_.load(std::memory_order_acquire) - readCount_.load(std::memory_order_relaxed);
}

void SpscRingBuffer::clear() noexcept
{
    readCount_.store(writeCount_.load(std::memory_order_acquire), std::memory_order_release);
}

bool SpscRingBuffer::takeOverflow() noexcept
{
    return overflow_.exchange(false, std::memory_order_relaxed);
}

} // namespace stools::dsp
