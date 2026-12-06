#include "tuner/PhaseTracker.h"

#include "tuner/NoteScale.h"
#include "tuner/TestSignals.h"

#include <gtest/gtest.h>

#include <cmath>
#include <functional>
#include <numbers>
#include <span>

namespace stools::tuner
{
namespace
{

using test::withCents;

constexpr double kE1 = 41.2034;
constexpr double kCoarseErrorCents = 2.5;

struct TrackerRun
{
    double sampleRate = 48000.0;
    double lowestHz = kE1 * 0.97;
    double seconds = 1.0;
};

int windowSizeFor(const TrackerRun& run)
{
    return static_cast<int>(std::ceil(4.0 * run.sampleRate / run.lowestHz));
}

/// Feeds overlapping windows (75 % overlap) of `signal` to the tracker, as the analysis does, and returns the
/// last refined frequency.
double track(PhaseTracker& tracker, const std::vector<float>& signal, int windowSize, double coarseHz)
{
    const auto hop = static_cast<std::size_t>(windowSize / 4);
    double refined = 0.0;
    for (std::size_t start = 0; start + static_cast<std::size_t>(windowSize) <= signal.size(); start += hop)
        refined = tracker.update(std::span(signal).subspan(start, static_cast<std::size_t>(windowSize)),
                                 static_cast<std::int64_t>(start),
                                 coarseHz);
    return refined;
}

class PhaseTrackerAcrossTheRange : public testing::TestWithParam<std::tuple<double, int, double>>
{
};

TEST_P(PhaseTrackerAcrossTheRange, FTU02_RefinesStringTonesToATenthOfACent)
{
    const auto [sampleRate, midiNote, cents] = GetParam();
    const TrackerRun run{.sampleRate = sampleRate};
    const double frequency = withCents(NoteScale{440.0}.frequencyOf(midiNote), cents);
    const auto signal =
        test::stringTone(frequency, sampleRate, static_cast<std::size_t>(run.seconds * sampleRate));
    PhaseTracker tracker(sampleRate, windowSizeFor(run));

    const double refined =
        track(tracker, signal, windowSizeFor(run), withCents(frequency, kCoarseErrorCents));

    EXPECT_LT(std::abs(centsBetween(frequency, refined)), 0.1);
}

INSTANTIATE_TEST_SUITE_P(Notes,
                         PhaseTrackerAcrossTheRange,
                         testing::Combine(testing::Values(44100.0, 48000.0),
                                          testing::Values(28, 33, 40, 45, 52, 59, 64, 76, 88),
                                          testing::Values(-49.0, -7.3, 0.0, 12.5, 49.0)));

TEST(PhaseTracker, FTU02_RefinesTheLowestNoteWithTheLowestSetting)
{
    const TrackerRun run{.lowestHz = withCents(20.6017, -50.0), .seconds = 2.0};
    const auto signal =
        test::stringTone(20.6017, run.sampleRate, static_cast<std::size_t>(2.0 * run.sampleRate));
    PhaseTracker tracker(run.sampleRate, windowSizeFor(run));

    const double refined = track(tracker, signal, windowSizeFor(run), withCents(20.6017, kCoarseErrorCents));

    EXPECT_LT(std::abs(centsBetween(20.6017, refined)), 0.1);
}

TEST(PhaseTracker, ATU02_RefinesThroughNoiseAndDecay)
{
    const TrackerRun run{};
    const double frequency = withCents(110.0, 4.2);
    auto signal = test::stringTone(frequency, run.sampleRate, static_cast<std::size_t>(run.sampleRate));
    test::applyDecay(signal, 0.1);
    test::addNoise(signal, 0.005); // about 40 dB below the tone
    PhaseTracker tracker(run.sampleRate, windowSizeFor(run));

    const double refined =
        track(tracker, signal, windowSizeFor(run), withCents(frequency, -kCoarseErrorCents));

    EXPECT_LT(std::abs(centsBetween(frequency, refined)), 0.1);
}

TEST(PhaseTracker, TheFirstWindowGivesTheCoarseFrequency)
{
    const TrackerRun run{};
    const int windowSize = windowSizeFor(run);
    const auto signal = test::sine(110.0, run.sampleRate, static_cast<std::size_t>(windowSize));
    PhaseTracker tracker(run.sampleRate, windowSize);

    EXPECT_DOUBLE_EQ(tracker.update(signal, 0, 110.2), 110.2);
}

TEST(PhaseTracker, ANewNoteStartsAFreshMeasurement)
{
    const TrackerRun run{};
    const int windowSize = windowSizeFor(run);
    PhaseTracker tracker(run.sampleRate, windowSize);
    track(tracker, test::stringTone(110.0, run.sampleRate, 48000), windowSize, 110.1);

    // A semitone higher, continuing in time: the first window gives the coarse value again.
    const auto next = test::stringTone(116.54, run.sampleRate, static_cast<std::size_t>(windowSize), 48000);
    EXPECT_DOUBLE_EQ(tracker.update(next, 48000, 116.6), 116.6);
}

TEST(PhaseTracker, TheSameWindowTwiceGivesTheReference)
{
    const TrackerRun run{};
    const int windowSize = windowSizeFor(run);
    const auto signal = test::sine(110.0, run.sampleRate, static_cast<std::size_t>(windowSize));
    PhaseTracker tracker(run.sampleRate, windowSize);

    tracker.update(signal, 0, 110.2);

    EXPECT_DOUBLE_EQ(tracker.update(signal, 0, 110.2), 110.2);
}

TEST(PhaseTracker, ResetForgetsTheHistory)
{
    const TrackerRun run{};
    const int windowSize = windowSizeFor(run);
    PhaseTracker tracker(run.sampleRate, windowSize);
    track(tracker, test::stringTone(110.0, run.sampleRate, 48000), windowSize, 110.1);

    tracker.reset();

    const auto next = test::stringTone(110.0, run.sampleRate, static_cast<std::size_t>(windowSize), 48000);
    EXPECT_DOUBLE_EQ(tracker.update(next, 48000, 110.1), 110.1);
}

TEST(PhaseTracker, TheHistoryCoversHalfASecond)
{
    const TrackerRun run{.seconds = 3.0};
    const double frequency = 110.0;
    // Out of tune by 30 cents for two seconds, then in tune: after one more second only the in-tune part
    // counts.
    const auto twoSeconds = static_cast<std::size_t>(2.0 * run.sampleRate);
    auto signal = test::stringTone(withCents(frequency, 30.0), run.sampleRate, twoSeconds);
    const auto inTune = test::stringTone(frequency, run.sampleRate, twoSeconds / 2, twoSeconds);
    signal.insert(signal.end(), inTune.begin(), inTune.end());
    PhaseTracker tracker(run.sampleRate, windowSizeFor(run));

    const double refined = track(tracker, signal, windowSizeFor(run), frequency);

    EXPECT_LT(std::abs(centsBetween(frequency, refined)), 0.1);
    EXPECT_DOUBLE_EQ(PhaseTracker::kHistorySeconds, 0.5);
}

/// Strobe (section 1.4): the phase relative to the note stands still when the tone is in tune and turns at
/// the deviation in Hz otherwise.
double phaseDrift(double toneHz, double targetHz, double seconds)
{
    const TrackerRun run{};
    const int windowSize = windowSizeFor(run);
    const auto signal = test::stringTone(toneHz, run.sampleRate, static_cast<std::size_t>(run.sampleRate));
    PhaseTracker tracker(run.sampleRate, windowSize);
    track(tracker, signal, windowSize, withCents(toneHz, 1.0));
    const auto end = static_cast<std::int64_t>(run.sampleRate);
    const auto later = end + static_cast<std::int64_t>(seconds * run.sampleRate);
    double drift = tracker.phaseRelativeTo(targetHz, later) - tracker.phaseRelativeTo(targetHz, end);
    drift = std::remainder(drift, 2.0 * std::numbers::pi);
    return drift;
}

TEST(PhaseTracker, StrobePhaseStandsStillWhenInTune)
{
    EXPECT_NEAR(phaseDrift(110.0, 110.0, 0.1), 0.0, 1e-3);
}

TEST(PhaseTracker, StrobePhaseTurnsForwardWhenSharpAndBackwardWhenFlat)
{
    // 110.5 Hz against 110 Hz: half a turn per second, so a tenth of a second is 0.1 * pi.
    EXPECT_NEAR(phaseDrift(110.5, 110.0, 0.1), 0.1 * std::numbers::pi, 2e-3);
    EXPECT_NEAR(phaseDrift(109.5, 110.0, 0.1), -0.1 * std::numbers::pi, 2e-3);
}

TEST(PhaseTracker, StrobePhaseIsWithinOneTurn)
{
    const TrackerRun run{};
    const int windowSize = windowSizeFor(run);
    PhaseTracker tracker(run.sampleRate, windowSize);
    track(tracker, test::stringTone(110.3, run.sampleRate, 48000), windowSize, 110.3);

    for (const std::int64_t sample : {0LL, 48000LL, 4800000LL})
    {
        const double phase = tracker.phaseRelativeTo(110.0, sample);
        EXPECT_GE(phase, 0.0);
        EXPECT_LT(phase, 2.0 * std::numbers::pi);
    }
}

TEST(PhaseTracker, WithoutHistoryTheStrobePhaseIsZero)
{
    const PhaseTracker tracker(48000.0, 4096);

    EXPECT_DOUBLE_EQ(tracker.phaseRelativeTo(110.0, 1000), 0.0);
}

} // namespace
} // namespace stools::tuner
