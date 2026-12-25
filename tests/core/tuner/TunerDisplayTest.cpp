#include "tuner/TunerDisplay.h"

#include <gtest/gtest.h>

#include <numbers>

namespace stools::tuner
{
namespace
{

AnalysisResult tone(int midiNote, double cents, double frequencyHz)
{
    return {.hasTone = true,
            .frequencyHz = frequencyHz,
            .reading = {.midiNote = midiNote, .cents = cents, .targetHz = frequencyHz},
            .strobePhase = 0.0,
            .strobeHz = 0.0,
            .atSample = 0};
}

TEST(TunerDisplay, FTU08_BeforeTheFirstMeasurementShowsADash)
{
    const i18n::Texts texts{i18n::Language::English};
    const TunerDisplay display(texts);

    const auto state = display.state(0.0);

    EXPECT_EQ(state.note, "–");
    EXPECT_EQ(state.cents, "");
    EXPECT_EQ(state.frequency, "");
    EXPECT_TRUE(state.stale);
    EXPECT_DOUBLE_EQ(state.pointer, 0.0);
}

TEST(TunerDisplay, FTU01_ShowsNoteCentsAndFrequency)
{
    const i18n::Texts texts{i18n::Language::English};
    TunerDisplay display(texts);

    display.show(tone(40, 3.44, 82.5711));
    const auto state = display.state(0.0);

    EXPECT_EQ(state.note, "E2");
    EXPECT_EQ(state.cents, "+3.4 ct");
    EXPECT_EQ(state.frequency, "82.57 Hz");
    EXPECT_FALSE(state.stale);
    EXPECT_NEAR(state.pointer, 3.44 / 50.0, 1e-12);
}

TEST(TunerDisplay, FTU10_UsesTheDecimalSeparatorOfTheLanguage)
{
    const i18n::Texts texts{i18n::Language::German};
    TunerDisplay display(texts);

    display.show(tone(40, -12.06, 81.83));
    const auto state = display.state(0.0);

    EXPECT_EQ(state.cents, "-12,1 ct");
    EXPECT_EQ(state.frequency, "81,83 Hz");
}

TEST(TunerDisplay, FTU10_FollowsALanguageSwitch)
{
    const i18n::Texts english{i18n::Language::English};
    const i18n::Texts german{i18n::Language::German};
    TunerDisplay display(english);
    display.show(tone(40, 1.25, 82.5));

    display.setTexts(german);

    EXPECT_EQ(display.state(0.0).frequency, "82,50 Hz");
}

TEST(TunerDisplay, ZeroHasNoSign)
{
    const i18n::Texts texts{i18n::Language::English};
    TunerDisplay display(texts);

    display.show(tone(40, -0.04, 82.4));

    EXPECT_EQ(display.state(0.0).cents, "0.0 ct");
}

TEST(TunerDisplay, InTuneWithinOneCent)
{
    const i18n::Texts texts{i18n::Language::English};
    TunerDisplay display(texts);

    display.show(tone(40, 0.99, 82.4));
    EXPECT_TRUE(display.state(0.0).inTune);
    display.show(tone(40, -1.0, 82.4));
    EXPECT_TRUE(display.state(0.0).inTune);
    display.show(tone(40, 1.01, 82.4));
    EXPECT_FALSE(display.state(0.0).inTune);
}

TEST(TunerDisplay, PointerCoversPlusMinusFiftyCents)
{
    const i18n::Texts texts{i18n::Language::English};
    TunerDisplay display(texts);

    display.show(tone(40, 50.0, 82.4));
    EXPECT_DOUBLE_EQ(display.state(0.0).pointer, 1.0);
    display.show(tone(40, -50.0, 82.4));
    EXPECT_DOUBLE_EQ(display.state(0.0).pointer, -1.0);
}

TEST(TunerDisplay, FTU08_WithoutAToneTheLastMeasurementStaysGreyedOut)
{
    const i18n::Texts texts{i18n::Language::English};
    TunerDisplay display(texts);
    display.show(tone(40, 3.44, 82.5711));

    display.show(AnalysisResult{});
    const auto state = display.state(0.0);

    EXPECT_EQ(state.note, "E2");
    EXPECT_EQ(state.cents, "+3.4 ct");
    EXPECT_TRUE(state.stale);
    EXPECT_FALSE(state.inTune);
}

TEST(TunerDisplay, StrobeOffsetIsThePhaseAsAFractionOfATurn)
{
    const i18n::Texts texts{i18n::Language::English};
    TunerDisplay display(texts);
    auto result = tone(40, 0.0, 82.4);
    result.strobePhase = 0.5 * std::numbers::pi;

    display.show(result);

    EXPECT_NEAR(display.state(0.0).strobeOffset, 0.25, 1e-12);
}

TEST(TunerDisplay, StrobeMovesOnBetweenMeasurements)
{
    const i18n::Texts texts{i18n::Language::English};
    TunerDisplay display(texts);
    auto sharp = tone(40, 2.0, 82.5);
    sharp.strobeHz = 0.5;
    display.show(sharp);

    EXPECT_NEAR(display.state(0.1).strobeOffset, 0.05, 1e-12);
    EXPECT_NEAR(display.state(2.5).strobeOffset, 0.25, 1e-12);

    auto flat = sharp;
    flat.strobeHz = -0.5;
    display.show(flat);
    EXPECT_NEAR(display.state(0.1).strobeOffset, 0.95, 1e-12);
}

TEST(TunerDisplay, StrobeStandsStillWithoutATone)
{
    const i18n::Texts texts{i18n::Language::English};
    TunerDisplay display(texts);
    auto sharp = tone(40, 2.0, 82.5);
    sharp.strobeHz = 0.5;
    display.show(sharp);

    display.show(AnalysisResult{});

    EXPECT_DOUBLE_EQ(display.state(0.3).strobeOffset, display.state(0.0).strobeOffset);
}

} // namespace
} // namespace stools::tuner
