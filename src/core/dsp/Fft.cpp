#include "dsp/Fft.h"

#include <cmath>
#include <numbers>
#include <utility>

namespace stools::dsp
{

Fft::Fft(std::size_t size) : size_(size), reversed_(size), twiddles_(size / 2)
{
    std::size_t bits = 0;
    while ((std::size_t{1} << bits) < size)
        ++bits;
    for (std::size_t index = 0; index < size; ++index)
    {
        std::size_t reversed = 0;
        for (std::size_t bit = 0; bit < bits; ++bit)
            reversed |= ((index >> bit) & 1U) << (bits - 1 - bit);
        reversed_[index] = reversed;
    }
    for (std::size_t index = 0; index < size / 2; ++index)
        twiddles_[index] =
            std::polar(1.0, -2.0 * std::numbers::pi * static_cast<double>(index) / static_cast<double>(size));
}

void Fft::forward(std::span<std::complex<double>> data) const noexcept
{
    transform(data, false);
}

void Fft::inverse(std::span<std::complex<double>> data) const noexcept
{
    transform(data, true);
    const double scale = 1.0 / static_cast<double>(size_);
    for (auto& value : data)
        value *= scale;
}

void Fft::transform(std::span<std::complex<double>> data, bool inverse) const noexcept
{
    for (std::size_t index = 0; index < size_; ++index)
        if (index < reversed_[index])
            std::swap(data[index], data[reversed_[index]]);
    for (std::size_t length = 2; length <= size_; length *= 2)
    {
        const std::size_t half = length / 2;
        const std::size_t stride = size_ / length;
        for (std::size_t start = 0; start < size_; start += length)
            for (std::size_t offset = 0; offset < half; ++offset)
            {
                const auto twiddle = twiddles_[offset * stride];
                const auto odd = data[start + offset + half] * (inverse ? std::conj(twiddle) : twiddle);
                data[start + offset + half] = data[start + offset] - odd;
                data[start + offset] += odd;
            }
    }
}

} // namespace stools::dsp
