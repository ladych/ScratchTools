#pragma once

#include <complex>
#include <cstddef>
#include <span>
#include <vector>

namespace stools::dsp
{

/// In-place iterative radix-2 FFT of complex data. Taken over from Scratch Notes (rhythm::PowerSpectrum)
/// and extended to complex input and the inverse transform. Allocates only in the constructor.
class Fft
{
public:
    /// size must be a power of two.
    explicit Fft(std::size_t size);

    [[nodiscard]] std::size_t size() const noexcept { return size_; }
    /// data.size() == size().
    void forward(std::span<std::complex<double>> data) const noexcept;
    /// Inverse transform including the 1 / size scaling, so inverse(forward(x)) == x.
    void inverse(std::span<std::complex<double>> data) const noexcept;

private:
    void transform(std::span<std::complex<double>> data, bool inverse) const noexcept;

    std::size_t size_;
    std::vector<std::size_t> reversed_;
    std::vector<std::complex<double>> twiddles_;
};

} // namespace stools::dsp
