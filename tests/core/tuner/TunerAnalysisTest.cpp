#include "tuner/TunerAnalysis.h"

#include "tuner/TestSignals.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <numbers>
#include <span>

namespace stools::tuner
{
namespace
{

using test::withCents;

constexpr double kSampleRate = 48000.0;
constexpr int kE1 = 28;
constexpr double kE2Hz = 82.4069;

TunerSettings defaults()
{
    return {.referenceHz = 440.0, .lowestMidiNote = kE1, .thresholdDecibels = -50.0};
}

/// Pushes the signal in blocks of 512 samples, like the analysis thread reading the ring buffer, and returns
/// the last result.
std::optional<AnalysisResult> pushAll(TunerAnalysis& analysis, const std::vector<float>& signal)
{
    std::optional<AnalysisResult> last;
    for (std::size_t start = 0; start < signal.size(); start += 512)
    {
        const auto length = std::min<std::size_t>(512, signal.size() - start);
        if (auto result = analysis.push(std::span(signal).subspan(start, length)))
            last = result;
    }
    return last;
}

std::vector<float> oneSecond(double frequencyHz)
{
    return test::stringTone(frequencyHz, kSampleRate, static_cast<std::size_t>(kSampleRate));
}

TEST(TunerAnalysis, FTU01_ShowsTheNoteAndItsDeviation)
{
    TunerAnalysis analysis(kSampleRate, defaults());

    const auto result = pushAll(analysis, oneSecond(withCents(kE2Hz, 3.7)));

    ASSERT_TRUE(result);
    ASSERT_TRUE(result->hasTone);
    EXPECT_EQ(result->reading.midiNote, 40);
    EXPECT_NEAR(result->reading.cents, 3.7, 0.1);
    EXPECT_NEAR(result->frequencyHz, withCents(kE2Hz, 3.7), 0.01);
    // The end of the last complete hop.
    const int hop = analysis.windowSize() / 4;
    EXPECT_EQ((result->atSample - analysis.windowSize()) % hop, 0);
    EXPECT_GT(result->atSample, 48000 - hop);
}

TEST(TunerAnalysis, FTU03_DeviationAgainstTheChosenReference)
{
    TunerAnalysis analysis(kSampleRate,
                           {.referenceHz = 442.0, .lowestMidiNote = kE1, .thresholdDecibels = -50.0});

    const auto result = pushAll(analysis, oneSecond(440.0));

    ASSERT_TRUE(result && result->hasTone);
    EXPECT_EQ(result->reading.midiNote, 69);
    EXPECT_NEAR(result->reading.cents, -7.85, 0.1);
}

TEST(TunerAnalysis, FTU03_ANewReferenceAppliesToTheNextMeasurements)
{
    TunerAnalysis analysis(kSampleRate, defaults());
    pushAll(analysis, oneSecond(440.0));

    analysis.setSettings({.referenceHz = 442.0, .lowestMidiNote = kE1, .thresholdDecibels = -50.0});
    const auto result = pushAll(analysis, oneSecond(440.0));

    ASSERT_TRUE(result && result->hasTone);
    EXPECT_NEAR(result->reading.cents, -7.85, 0.1);
}

TEST(TunerAnalysis, NothingUntilTheFirstWindowIsFull)
{
    TunerAnalysis analysis(kSampleRate, defaults());
    const auto signal =
        test::stringTone(kE2Hz, kSampleRate, static_cast<std::size_t>(analysis.windowSize() - 1));

    EXPECT_FALSE(analysis.push(signal));
}

TEST(TunerAnalysis, OneResultPerQuarterWindow)
{
    TunerAnalysis analysis(kSampleRate, defaults());
    const auto window = static_cast<std::size_t>(analysis.windowSize());
    const auto signal = test::stringTone(kE2Hz, kSampleRate, window + window / 4);

    EXPECT_TRUE(analysis.push(std::span(signal).first(window)));
    EXPECT_FALSE(analysis.push(std::span(signal).subspan(window, window / 4 - 1)));
    EXPECT_TRUE(analysis.push(std::span(signal).subspan(window + window / 4 - 1, 1)));
}

TEST(TunerAnalysis, FTU07_BelowTheThresholdThereIsNoTone)
{
    TunerAnalysis analysis(kSampleRate, defaults());
    auto signal = oneSecond(kE2Hz);
    for (auto& sample : signal)
        sample *= 0.002F; // about -60 dBFS

    const auto result = pushAll(analysis, signal);

    ASSERT_TRUE(result);
    EXPECT_FALSE(result->hasTone);
}

TEST(TunerAnalysis, FTU07_ALowerThresholdLetsQuietTonesThrough)
{
    TunerAnalysis analysis(kSampleRate,
                           {.referenceHz = 440.0, .lowestMidiNote = kE1, .thresholdDecibels = -70.0});
    auto signal = oneSecond(kE2Hz);
    for (auto& sample : signal)
        sample *= 0.002F;

    const auto result = pushAll(analysis, signal);

    ASSERT_TRUE(result);
    EXPECT_TRUE(result->hasTone);
}

TEST(TunerAnalysis, ATU04_NoiseHasNoTone)
{
    TunerAnalysis analysis(kSampleRate, defaults());
    std::vector<float> signal(static_cast<std::size_t>(kSampleRate), 0.0F);
    test::addNoise(signal, 0.1);

    const auto result = pushAll(analysis, signal);

    ASSERT_TRUE(result);
    EXPECT_FALSE(result->hasTone);
}

TEST(TunerAnalysis, ATU04_SilenceHasNoTone)
{
    TunerAnalysis analysis(kSampleRate, defaults());

    const auto result = pushAll(analysis, std::vector<float>(static_cast<std::size_t>(kSampleRate), 0.0F));

    ASSERT_TRUE(result);
    EXPECT_FALSE(result->hasTone);
}

TEST(TunerAnalysis, FTU04_TonesBelowTheLowestNoteAreNotShown)
{
    TunerAnalysis analysis(kSampleRate, defaults());

    const auto result = pushAll(analysis, oneSecond(30.0));

    ASSERT_TRUE(result);
    EXPECT_FALSE(result->hasTone);
}

TEST(TunerAnalysis, FTU04_ALowerLowestNoteShowsThem)
{
    TunerAnalysis analysis(kSampleRate, defaults());
    analysis.setSettings({.referenceHz = 440.0, .lowestMidiNote = 20, .thresholdDecibels = -50.0});

    const auto result = pushAll(analysis, oneSecond(30.0));

    ASSERT_TRUE(result && result->hasTone);
    EXPECT_NEAR(result->frequencyHz, 30.0, 0.01);
}

TEST(TunerAnalysis, FTU04_TheWindowFollowsTheLowestNote)
{
    TunerAnalysis analysis(kSampleRate, defaults());
    const int windowForE1 = analysis.windowSize();

    analysis.setSettings({.referenceHz = 440.0, .lowestMidiNote = 16, .thresholdDecibels = -50.0});

    EXPECT_GT(analysis.windowSize(), 2 * windowForE1 - 10);
}

TEST(TunerAnalysis, ChangingOnlyTheThresholdKeepsTheMeasurementGoing)
{
    TunerAnalysis analysis(kSampleRate, defaults());
    const auto window = static_cast<std::size_t>(analysis.windowSize());
    const auto signal = test::stringTone(kE2Hz, kSampleRate, window);

    analysis.setSettings({.referenceHz = 440.0, .lowestMidiNote = kE1, .thresholdDecibels = -60.0});

    EXPECT_TRUE(analysis.push(signal));
}

TEST(TunerAnalysis, RestartWaitsForAFreshWindow)
{
    TunerAnalysis analysis(kSampleRate, defaults());
    pushAll(analysis, oneSecond(kE2Hz));

    analysis.restart();

    const auto signal =
        test::stringTone(kE2Hz, kSampleRate, static_cast<std::size_t>(analysis.windowSize() - 1));
    EXPECT_FALSE(analysis.push(signal));
}

TEST(TunerAnalysis, StrobeTurnsAtTheDeviationFromTheNote)
{
    TunerAnalysis analysis(kSampleRate, defaults());

    const auto result = pushAll(analysis, oneSecond(kE2Hz + 0.25));

    ASSERT_TRUE(result && result->hasTone);
    EXPECT_NEAR(result->strobeHz, 0.25, 0.001);
    EXPECT_GE(result->strobePhase, 0.0);
    EXPECT_LT(result->strobePhase, 2.0 * std::numbers::pi);
}

} // namespace
} // namespace stools::tuner
