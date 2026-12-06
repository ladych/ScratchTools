#include "dsp/Fft.h"

#include <gtest/gtest.h>

#include <cmath>
#include <numbers>
#include <vector>

namespace stools::dsp
{
namespace
{

using Complex = std::complex<double>;

TEST(Fft, AnImpulseHasAFlatSpectrum)
{
    Fft fft(8);
    std::vector<Complex> data(8);
    data[0] = 1.0;

    fft.forward(data);

    for (const auto& bin : data)
        EXPECT_NEAR(std::abs(bin - Complex{1.0, 0.0}), 0.0, 1e-12);
}

TEST(Fft, ACosineLandsInItsBin)
{
    constexpr std::size_t size = 64;
    Fft fft(size);
    std::vector<Complex> data(size);
    for (std::size_t index = 0; index < size; ++index)
        data[index] = std::cos(2.0 * std::numbers::pi * 5.0 * static_cast<double>(index) / size);

    fft.forward(data);

    EXPECT_NEAR(std::abs(data[5]), size / 2.0, 1e-9);
    EXPECT_NEAR(std::abs(data[size - 5]), size / 2.0, 1e-9);
    EXPECT_NEAR(std::abs(data[4]), 0.0, 1e-9);
}

TEST(Fft, InverseUndoesForward)
{
    constexpr std::size_t size = 32;
    Fft fft(size);
    std::vector<Complex> original(size);
    for (std::size_t index = 0; index < size; ++index)
        original[index] =
            Complex{std::sin(0.3 * static_cast<double>(index)), 0.1 * static_cast<double>(index)};
    auto data = original;

    fft.forward(data);
    fft.inverse(data);

    for (std::size_t index = 0; index < size; ++index)
        EXPECT_NEAR(std::abs(data[index] - original[index]), 0.0, 1e-12);
    EXPECT_EQ(fft.size(), size);
}

} // namespace
} // namespace stools::dsp
