#include "tuner/TunerAnalysis.h"

#include "dsp/Decibels.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace stools::tuner
{
namespace
{

/// Half a semitone below the lowest note still belongs to it.
double lowestFrequency(const TunerSettings& settings)
{
    return NoteScale{settings.referenceHz}.frequencyOf(settings.lowestMidiNote) * std::exp2(-0.5 / 12.0);
}

} // namespace

TunerAnalysis::TunerAnalysis(double sampleRate, const TunerSettings& settings)
    : sampleRate_(sampleRate), settings_(settings), detector_(sampleRate, lowestFrequency(settings)),
      tracker_(sampleRate, detector_.windowSize()), ring_(static_cast<std::size_t>(detector_.windowSize())),
      window_(ring_.size())
{
}

void TunerAnalysis::setSettings(const TunerSettings& settings)
{
    const bool newWindow =
        settings.lowestMidiNote != settings_.lowestMidiNote || settings.referenceHz != settings_.referenceHz;
    settings_ = settings;
    if (!newWindow)
        return;
    detector_ = PitchDetector(sampleRate_, lowestFrequency(settings));
    tracker_ = PhaseTracker(sampleRate_, detector_.windowSize());
    ring_.assign(static_cast<std::size_t>(detector_.windowSize()), 0.0F);
    window_.assign(ring_.size(), 0.0F);
    restart();
}

std::optional<AnalysisResult> TunerAnalysis::push(std::span<const float> samples)
{
    const auto windowLength = static_cast<std::int64_t>(ring_.size());
    const std::int64_t hop = windowLength / 4;
    std::optional<AnalysisResult> last;
    for (const float sample : samples)
    {
        ring_[writePosition_] = sample;
        writePosition_ = (writePosition_ + 1) % ring_.size();
        ++totalSamples_;
        ++samplesSinceStart_;
        if (samplesSinceStart_ >= windowLength && (samplesSinceStart_ - windowLength) % hop == 0)
            last = analyse();
    }
    return last;
}

void TunerAnalysis::restart() noexcept
{
    samplesSinceStart_ = 0;
    tracker_.reset();
}

AnalysisResult TunerAnalysis::analyse() noexcept
{
    copyWindow();
    const auto coarse = isAboveThreshold() ? coarseFrequency() : std::nullopt;
    if (!coarse)
    {
        tracker_.reset();
        return {.atSample = totalSamples_};
    }
    const std::int64_t windowStart = totalSamples_ - static_cast<std::int64_t>(window_.size());
    const double frequency = tracker_.update(window_, windowStart, *coarse);
    const NoteReading reading = NoteScale{settings_.referenceHz}.nearest(frequency);
    return {.hasTone = true,
            .frequencyHz = frequency,
            .reading = reading,
            .strobePhase = tracker_.phaseRelativeTo(reading.targetHz, totalSamples_),
            .strobeHz = frequency - reading.targetHz,
            .atSample = totalSamples_};
}

bool TunerAnalysis::isAboveThreshold() const noexcept
{
    double sumOfSquares = 0.0;
    for (const float sample : window_)
        sumOfSquares += static_cast<double>(sample) * sample;
    const double rms = std::sqrt(sumOfSquares / static_cast<double>(window_.size()));
    return dsp::gainToDecibels(static_cast<float>(rms)) >= settings_.thresholdDecibels;
}

std::optional<double> TunerAnalysis::coarseFrequency() noexcept
{
    const auto estimate = detector_.detect(window_);
    if (!estimate || estimate->clarity < kMinimumClarity)
        return std::nullopt;
    return estimate->frequencyHz;
}

void TunerAnalysis::copyWindow() noexcept
{
    // The oldest sample is the one about to be overwritten next.
    const auto oldest = static_cast<std::ptrdiff_t>(writePosition_);
    std::copy(ring_.begin() + oldest, ring_.end(), window_.begin());
    std::copy(ring_.begin(), ring_.begin() + oldest, window_.end() - oldest);
}

} // namespace stools::tuner
