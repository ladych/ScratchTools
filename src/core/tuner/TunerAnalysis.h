#pragma once

#include "tuner/NoteScale.h"
#include "tuner/PhaseTracker.h"
#include "tuner/PitchDetector.h"

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace stools::tuner
{

/// The settings the analysis depends on (F-TU-03, F-TU-04, F-TU-07).
struct TunerSettings
{
    double referenceHz = 440.0;
    int lowestMidiNote = 28; // E1
    double thresholdDecibels = -50.0;

    bool operator==(const TunerSettings&) const = default;
};

/// One measurement, made each time a quarter window of new samples has arrived.
struct AnalysisResult
{
    /// False below the threshold, for noise, and for tones below the lowest note; the rest is then unset.
    bool hasTone = false;
    double frequencyHz = 0.0;
    NoteReading reading;
    /// Strobe phase against the note at atSample, in [0, 2 pi).
    double strobePhase = 0.0;
    /// How fast the strobe turns: tone minus note in Hz.
    double strobeHz = 0.0;
    /// Absolute index of the sample after the analysed window.
    std::int64_t atSample = 0;
};

/// Gate, coarse detection and fine measurement over a sliding window with 75 % overlap (section 1.4).
/// Runs on the analysis thread, which feeds it the samples the audio thread put into the ring buffer.
class TunerAnalysis
{
public:
    /// A detected maximum must be at least this clear to count as a tone.
    static constexpr double kMinimumClarity = 0.8;

    TunerAnalysis(double sampleRate, const TunerSettings& settings);

    /// A new lowest note or reference rebuilds the window (and allocates); the threshold applies at once.
    void setSettings(const TunerSettings& settings);
    /// Appends samples and returns the result of the last hop they completed, if any.
    [[nodiscard]] std::optional<AnalysisResult> push(std::span<const float> samples);
    /// Starts over after a gap in the input, e.g. when the ring buffer overflowed.
    void restart() noexcept;
    [[nodiscard]] int windowSize() const noexcept { return detector_.windowSize(); }

private:
    [[nodiscard]] AnalysisResult analyse() noexcept;
    [[nodiscard]] bool isAboveThreshold() const noexcept;
    [[nodiscard]] std::optional<double> coarseFrequency() noexcept;
    void copyWindow() noexcept;

    double sampleRate_;
    TunerSettings settings_;
    PitchDetector detector_;
    PhaseTracker tracker_;
    std::vector<float> ring_;
    std::vector<float> window_;
    std::size_t writePosition_ = 0;
    std::int64_t totalSamples_ = 0;
    std::int64_t samplesSinceStart_ = 0;
};

} // namespace stools::tuner
