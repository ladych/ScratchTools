#pragma once

#include "dsp/Fft.h"

#include <complex>
#include <optional>
#include <span>
#include <vector>

namespace stools::tuner
{

struct PitchEstimate
{
    double frequencyHz = 0.0;
    /// Height of the chosen NSDF maximum: 1 for a perfectly periodic signal, near 0 for noise.
    double clarity = 0.0;
};

/// Coarse fundamental frequency of one window with the McLeod Pitch Method (section 1.4): normalised square
/// difference function (NSDF) from an FFT autocorrelation, the first maximum close to the highest one, and
/// parabolic interpolation. Allocates only in the constructor; detect() runs on the analysis thread.
class PitchDetector
{
public:
    /// Highest frequency the tuner shows: E6 plus a semitone, with room to spare.
    static constexpr double kDefaultHighestHz = 1500.0;

    PitchDetector(double sampleRate, double lowestHz, double highestHz = kDefaultHighestHz);

    /// Four periods of the lowest frequency (F-TU-04).
    [[nodiscard]] int windowSize() const noexcept { return windowSize_; }
    /// window.size() == windowSize(). Nothing for silence or if the window has no maximum in range.
    [[nodiscard]] std::optional<PitchEstimate> detect(std::span<const float> window) noexcept;

private:
    void computeNsdf(std::span<const float> window) noexcept;
    [[nodiscard]] std::optional<int> choosePeak() const noexcept;
    template <typename Visitor> void forEachKeyMaximum(const Visitor& visit) const noexcept;
    [[nodiscard]] PitchEstimate interpolate(int lag) const noexcept;

    double sampleRate_;
    int windowSize_;
    int minLag_;
    int maxLag_;
    dsp::Fft fft_;
    std::vector<std::complex<double>> spectrum_;
    std::vector<double> nsdf_;
};

} // namespace stools::tuner
