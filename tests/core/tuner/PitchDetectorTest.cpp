#include "tuner/PitchDetector.h"

#include "tuner/NoteScale.h"
#include "tuner/TestSignals.h"

#include <gtest/gtest.h>

namespace stools::tuner
{
namespace
{

using test::withCents;

constexpr double kE1 = 41.2034;

double centsError(const std::optional<PitchEstimate>& estimate, double expectedHz)
{
    return estimate ? std::abs(centsBetween(expectedHz, estimate->frequencyHz)) : 1e9;
}

TEST(PitchDetector, FTU04_TheWindowCoversFourPeriodsOfTheLowestFrequency)
{
    EXPECT_EQ(PitchDetector(48000.0, kE1).windowSize(), 4660);
    EXPECT_EQ(PitchDetector(48000.0, 20.0).windowSize(), 9600);
}

TEST(PitchDetector, FTU01_FindsTheFrequencyOfASine)
{
    PitchDetector detector(48000.0, kE1);
    const auto window = test::sine(82.4069, 48000.0, static_cast<std::size_t>(detector.windowSize()));

    const auto estimate = detector.detect(window);

    ASSERT_TRUE(estimate);
    EXPECT_LT(centsError(estimate, 82.4069), 0.5);
    EXPECT_GT(estimate->clarity, 0.95);
}

class PitchDetectorAcrossTheRange : public testing::TestWithParam<std::tuple<double, int, double>>
{
};

TEST_P(PitchDetectorAcrossTheRange, ATU01_FindsStringTonesWithinThreeCents)
{
    const auto [sampleRate, midiNote, cents] = GetParam();
    const double frequency = withCents(NoteScale{440.0}.frequencyOf(midiNote), cents);
    PitchDetector detector(sampleRate, kE1 * 0.97);
    const auto window =
        test::stringTone(frequency, sampleRate, static_cast<std::size_t>(detector.windowSize()));

    EXPECT_LT(centsError(detector.detect(window), frequency),
              3.0); // coarse only, PhaseTracker refines it (F-TU-02)
}

INSTANTIATE_TEST_SUITE_P(Notes,
                         PitchDetectorAcrossTheRange,
                         testing::Combine(testing::Values(44100.0, 48000.0),
                                          testing::Values(28, 33, 40, 45, 52, 59, 64, 76, 88),
                                          testing::Values(-49.0, -7.3, 0.0, 12.5, 49.0)));

TEST(PitchDetector, FTU04_FindsTheLowestNoteItself)
{
    PitchDetector detector(48000.0, 20.0);
    const auto window = test::stringTone(20.6017, 48000.0, static_cast<std::size_t>(detector.windowSize()));

    EXPECT_LT(centsError(detector.detect(window), 20.6017), 1.0);
}

TEST(PitchDetector, ATU03_NoOctaveErrorWhenTheSecondHarmonicIsStronger)
{
    PitchDetector detector(48000.0, kE1);
    const auto window = test::harmonicTone(
        110.0, 48000.0, static_cast<std::size_t>(detector.windowSize()), {0.15, 0.5, 0.2, 0.1});

    EXPECT_LT(centsError(detector.detect(window), 110.0), 1.0);
}

TEST(PitchDetector, ATU04_SilenceHasNoPitch)
{
    PitchDetector detector(48000.0, kE1);
    const std::vector<float> window(static_cast<std::size_t>(detector.windowSize()), 0.0F);

    EXPECT_FALSE(detector.detect(window));
}

TEST(PitchDetector, ATU04_ADcOffsetAloneHasNoPitch)
{
    PitchDetector detector(48000.0, kE1);
    const std::vector<float> window(static_cast<std::size_t>(detector.windowSize()), 0.25F);

    EXPECT_FALSE(detector.detect(window));
}

TEST(PitchDetector, ATU04_NoiseHasALowClarity)
{
    PitchDetector detector(48000.0, kE1);
    std::vector<float> window(static_cast<std::size_t>(detector.windowSize()), 0.0F);
    test::addNoise(window, 0.1);

    const auto estimate = detector.detect(window);

    if (estimate)
    {
        EXPECT_LT(estimate->clarity, 0.6);
    }
}

} // namespace
} // namespace stools::tuner
