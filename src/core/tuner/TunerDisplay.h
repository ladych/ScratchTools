#pragma once

#include "i18n/Texts.h"
#include "tuner/TunerAnalysis.h"

#include <string>

namespace stools::tuner
{

/// What the tuner's GUI draws (section 1.3).
struct DisplayState
{
    std::string note;
    std::string cents;
    std::string frequency;
    /// Bar pointer: -1 at -50 cents, +1 at +50 cents.
    double pointer = 0.0;
    /// Within ±1 cent: drawn green.
    bool inTune = false;
    /// No current tone: drawn greyed out (F-TU-08).
    bool stale = true;
    /// Shift of the strobe pattern as a fraction of one stripe period, in [0, 1).
    double strobeOffset = 0.0;
};

/// Presenter of the tuner GUI: turns analysis results into texts and positions, so the JUCE editor only draws
/// (E-03). GUI thread.
class TunerDisplay
{
public:
    explicit TunerDisplay(const i18n::Texts& texts) noexcept : texts_(&texts) {}

    /// The texts must live as long as the display or until the next call.
    void setTexts(const i18n::Texts& texts) noexcept { texts_ = &texts; }
    /// The latest analysis result. Without a tone the last measurement stays, greyed out.
    void show(const AnalysisResult& result) noexcept;
    /// The state `secondsSinceResult` after the last result; the strobe moves on in between.
    [[nodiscard]] DisplayState state(double secondsSinceResult) const;

private:
    [[nodiscard]] std::string formatCents(double cents) const;

    const i18n::Texts* texts_;
    AnalysisResult lastTone_;
    bool hasMeasurement_ = false;
    bool stale_ = true;
};

} // namespace stools::tuner
