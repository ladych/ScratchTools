#include "tuner/TunerDisplay.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace stools::tuner
{
namespace
{
constexpr double kBarRangeCents = 50.0;
constexpr double kInTuneCents = 1.0;
constexpr const char* kDash = "–";
} // namespace

void TunerDisplay::show(const AnalysisResult& result) noexcept
{
    stale_ = !result.hasTone;
    if (result.hasTone)
    {
        lastTone_ = result;
        hasMeasurement_ = true;
    }
}

DisplayState TunerDisplay::state(double secondsSinceResult) const
{
    if (!hasMeasurement_)
        return {.note = kDash};
    const double cents = lastTone_.reading.cents;
    const double strobeHz = stale_ ? 0.0 : lastTone_.strobeHz;
    const double turns = lastTone_.strobePhase / (2.0 * std::numbers::pi) + strobeHz * secondsSinceResult;
    return {.note = noteName(lastTone_.reading.midiNote),
            .cents = formatCents(cents),
            .frequency = texts_->formatDecimal(lastTone_.frequencyHz, 2) + " Hz",
            .pointer = std::clamp(cents / kBarRangeCents, -1.0, 1.0),
            .inTune = !stale_ && std::abs(cents) <= kInTuneCents,
            .stale = stale_,
            .strobeOffset = turns - std::floor(turns)};
}

std::string TunerDisplay::formatCents(double cents) const
{
    const double rounded = std::round(cents * 10.0) / 10.0;
    const std::string sign = rounded > 0.0 ? "+" : "";
    // "-0.0" would look odd: zero has no sign.
    return sign + texts_->formatDecimal(rounded == 0.0 ? 0.0 : rounded, 1) + " ct";
}

} // namespace stools::tuner
