#include "tuner/PitchDetector.h"

#include <algorithm>
#include <cmath>

namespace stools::tuner
{
namespace
{

constexpr double kPeriodsPerWindow = 4.0;
/// A maximum counts if it reaches this share of the highest one (McLeod & Wyvill suggest 0.8 to 1.0).
constexpr double kPeakThreshold = 0.9;

std::size_t nextPowerOfTwo(std::size_t value)
{
    std::size_t power = 1;
    while (power < value)
        power *= 2;
    return power;
}

} // namespace

PitchDetector::PitchDetector(double sampleRate, double lowestHz, double highestHz)
    : sampleRate_(sampleRate),
      windowSize_(static_cast<int>(std::ceil(kPeriodsPerWindow * sampleRate / lowestHz))),
      minLag_(std::max(2, static_cast<int>(std::floor(sampleRate / highestHz)))),
      maxLag_(static_cast<int>(std::ceil(sampleRate / lowestHz)) + 1),
      fft_(nextPowerOfTwo(2 * static_cast<std::size_t>(windowSize_))), spectrum_(fft_.size()),
      nsdf_(static_cast<std::size_t>(maxLag_) + 2)
{
}

std::optional<PitchEstimate> PitchDetector::detect(std::span<const float> window) noexcept
{
    computeNsdf(window);
    const auto lag = choosePeak();
    if (!lag)
        return std::nullopt;
    return interpolate(*lag);
}

void PitchDetector::computeNsdf(std::span<const float> window) noexcept
{
    // Autocorrelation r(tau) as the inverse FFT of the power spectrum of the zero-padded window.
    std::fill(spectrum_.begin(), spectrum_.end(), std::complex<double>{});
    std::copy(window.begin(), window.end(), spectrum_.begin());
    fft_.forward(spectrum_);
    for (auto& bin : spectrum_)
        bin = std::norm(bin);
    fft_.inverse(spectrum_);

    // m(tau) = sum of x[j]^2 + x[j + tau]^2 over the overlap, updated incrementally.
    double energy = 2.0 * spectrum_[0].real();
    for (std::size_t lag = 0; lag < nsdf_.size(); ++lag)
    {
        if (lag > 0)
        {
            const double leaving = window[lag - 1];
            const double leavingEnd = window[window.size() - lag];
            energy -= leaving * leaving + leavingEnd * leavingEnd;
        }
        nsdf_[lag] = energy > 1e-12 ? 2.0 * spectrum_[lag].real() / energy : 0.0;
    }
}

std::optional<int> PitchDetector::choosePeak() const noexcept
{
    double highest = 0.0;
    forEachKeyMaximum([&](int lag) { highest = std::max(highest, nsdf_[static_cast<std::size_t>(lag)]); });
    std::optional<int> chosen;
    forEachKeyMaximum(
        [&](int lag)
        {
            if (!chosen && nsdf_[static_cast<std::size_t>(lag)] >= kPeakThreshold * highest)
                chosen = lag;
        });
    return chosen;
}

template <typename Visitor> void PitchDetector::forEachKeyMaximum(const Visitor& visit) const noexcept
{
    // Key maxima: the highest point of each positive region after the zero-lag lobe.
    int lag = 1;
    while (lag <= maxLag_ && nsdf_[static_cast<std::size_t>(lag)] > 0.0)
        ++lag;
    int best = -1;
    for (; lag <= maxLag_; ++lag)
    {
        const double value = nsdf_[static_cast<std::size_t>(lag)];
        if (value > 0.0 && (best < 0 || value > nsdf_[static_cast<std::size_t>(best)]))
            best = lag;
        const bool regionEnds = value <= 0.0 || lag == maxLag_;
        if (regionEnds && best >= 0)
        {
            if (best >= minLag_ && best < maxLag_)
                visit(best);
            best = -1;
        }
    }
}

PitchEstimate PitchDetector::interpolate(int lag) const noexcept
{
    const auto index = static_cast<std::size_t>(lag);
    const double before = nsdf_[index - 1];
    const double peak = nsdf_[index];
    const double after = nsdf_[index + 1];
    const double curvature = before - 2.0 * peak + after;
    // At a maximum the curvature is negative; the clamp only guards a perfectly flat top.
    const double shift = 0.5 * (before - after) / std::min(curvature, -1e-12);
    return {.frequencyHz = sampleRate_ / (lag + shift), .clarity = peak - 0.25 * (before - after) * shift};
}

} // namespace stools::tuner
