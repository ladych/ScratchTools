#include "tuner/PhaseTracker.h"

#include "tuner/NoteScale.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace stools::tuner
{
namespace
{

constexpr double kTwoPi = 2.0 * std::numbers::pi;
/// Room for the history: with a hop of one period of the lowest note (E2 at most), half a second holds
/// about 41 points; reserved generously so update() does not allocate.
constexpr std::size_t kReservedPoints = 256;

std::vector<double> blackmanWindow(int size)
{
    std::vector<double> weights(static_cast<std::size_t>(size));
    for (std::size_t index = 0; index < weights.size(); ++index)
    {
        const double position = kTwoPi * static_cast<double>(index) / static_cast<double>(size - 1);
        weights[index] = 0.42 - 0.5 * std::cos(position) + 0.08 * std::cos(2.0 * position);
    }
    return weights;
}

double wrapToPlusMinusPi(double phase) noexcept
{
    return std::remainder(phase, kTwoPi);
}

} // namespace

PhaseTracker::PhaseTracker(double sampleRate, int windowSize)
    : sampleRate_(sampleRate), weights_(blackmanWindow(windowSize))
{
    history_.reserve(kReservedPoints);
}

double PhaseTracker::update(std::span<const float> window, std::int64_t startSample, double coarseHz) noexcept
{
    if (history_.empty() || std::abs(centsBetween(referenceHz_, coarseHz)) > kNewNoteCents)
    {
        reset();
        referenceHz_ = coarseHz;
    }
    const double centreSeconds =
        (static_cast<double>(startSample) + 0.5 * static_cast<double>(window.size() - 1)) / sampleRate_;
    addPoint(centreSeconds, std::arg(demodulate(window, startSample)));
    if (history_.size() < 2)
        return coarseHz;
    return referenceHz_ + fitLine().slope / kTwoPi;
}

void PhaseTracker::reset() noexcept
{
    history_.clear();
}

double PhaseTracker::phaseRelativeTo(double targetHz, std::int64_t atSample) const noexcept
{
    if (history_.empty())
        return 0.0;
    const Line line = fitLine();
    const double seconds = static_cast<double>(atSample) / sampleRate_;
    // Against the reference oscillator, then the turn of the reference against the target oscillator.
    const double againstReference = line.phaseAtMean + line.slope * (seconds - line.meanSeconds);
    const double referenceCycles = (referenceHz_ - targetHz) * seconds;
    const double phase =
        std::fmod(againstReference + kTwoPi * (referenceCycles - std::floor(referenceCycles)), kTwoPi);
    return phase < 0.0 ? phase + kTwoPi : phase;
}

std::complex<double> PhaseTracker::demodulate(std::span<const float> window,
                                              std::int64_t startSample) const noexcept
{
    // The oscillator's phase at the window start from the absolute sample index, so successive windows share
    // one time axis; only the fractional cycles matter.
    const double startCycles = referenceHz_ * static_cast<double>(startSample) / sampleRate_;
    auto oscillator = std::polar(1.0, -kTwoPi * (startCycles - std::floor(startCycles)));
    const auto step = std::polar(1.0, -kTwoPi * referenceHz_ / sampleRate_);
    std::complex<double> sum;
    for (std::size_t index = 0; index < window.size(); ++index)
    {
        sum += weights_[index] * static_cast<double>(window[index]) * oscillator;
        oscillator *= step;
    }
    return sum;
}

void PhaseTracker::addPoint(double seconds, double wrappedPhase) noexcept
{
    double phase = wrappedPhase;
    if (!history_.empty())
    {
        const double previous = history_.back().phase;
        phase = previous + wrapToPlusMinusPi(wrappedPhase - previous);
    }
    const double oldest = seconds - kHistorySeconds;
    const auto keepFrom = std::find_if(
        history_.begin(), history_.end(), [&](const Point& point) { return point.seconds >= oldest; });
    history_.erase(history_.begin(), keepFrom);
    history_.push_back({.seconds = seconds, .phase = phase});
}

PhaseTracker::Line PhaseTracker::fitLine() const noexcept
{
    double meanSeconds = 0.0;
    double meanPhase = 0.0;
    for (const auto& point : history_)
    {
        meanSeconds += point.seconds;
        meanPhase += point.phase;
    }
    const auto count = static_cast<double>(history_.size());
    meanSeconds /= count;
    meanPhase /= count;
    double covariance = 0.0;
    double variance = 0.0;
    for (const auto& point : history_)
    {
        covariance += (point.seconds - meanSeconds) * (point.phase - meanPhase);
        variance += (point.seconds - meanSeconds) * (point.seconds - meanSeconds);
    }
    const double slope = variance > 0.0 ? covariance / variance : 0.0;
    return {.slope = slope, .phaseAtMean = meanPhase, .meanSeconds = meanSeconds};
}

} // namespace stools::tuner
