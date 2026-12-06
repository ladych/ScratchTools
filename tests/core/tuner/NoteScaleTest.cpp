#include "tuner/NoteScale.h"

#include <gtest/gtest.h>

#include <cmath>

namespace stools::tuner
{
namespace
{

TEST(NoteScale, FTU01_NamesNotesInternationallyWithSharpsAndOctave)
{
    EXPECT_EQ(noteName(69), "A4");
    EXPECT_EQ(noteName(60), "C4");
    EXPECT_EQ(noteName(40), "E2");
    EXPECT_EQ(noteName(32), "G#1");
    EXPECT_EQ(noteName(20), "G#0");
    EXPECT_EQ(noteName(16), "E0");
    EXPECT_EQ(noteName(70), "A#4");
    EXPECT_EQ(noteName(71), "B4");
    EXPECT_EQ(noteName(11), "B-1");
    EXPECT_EQ(noteName(-1), "B-2");
}

TEST(NoteScale, FTU03_TheReferenceSetsTheFrequencyOfA4)
{
    EXPECT_DOUBLE_EQ(NoteScale{440.0}.frequencyOf(69), 440.0);
    EXPECT_DOUBLE_EQ(NoteScale{432.0}.frequencyOf(69), 432.0);
    EXPECT_DOUBLE_EQ(NoteScale{440.0}.referenceHz(), 440.0);
}

TEST(NoteScale, FTU01_EqualTemperamentAroundTheReference)
{
    const NoteScale scale{440.0};

    EXPECT_NEAR(scale.frequencyOf(40), 82.4069, 1e-4);
    EXPECT_NEAR(scale.frequencyOf(28), 41.2034, 1e-4);
    EXPECT_NEAR(scale.frequencyOf(16), 20.6017, 1e-4);
    EXPECT_DOUBLE_EQ(scale.frequencyOf(81), 880.0);
}

TEST(NoteScale, FTU01_FindsTheNearestNoteAndTheDeviationInCents)
{
    const NoteScale scale{440.0};

    const auto inTune = scale.nearest(440.0);
    EXPECT_EQ(inTune.midiNote, 69);
    EXPECT_NEAR(inTune.cents, 0.0, 1e-9);
    EXPECT_DOUBLE_EQ(inTune.targetHz, 440.0);

    const auto sharp = scale.nearest(82.4069 * 1.002125); // about +3.675 cents
    EXPECT_EQ(sharp.midiNote, 40);
    EXPECT_NEAR(sharp.cents, 3.675, 1e-2);
}

TEST(NoteScale, FTU01_DeviationStaysWithinHalfASemitone)
{
    const NoteScale scale{440.0};

    const auto justBelowHalfway = scale.nearest(440.0 * std::pow(2.0, 0.49 / 12.0));
    EXPECT_EQ(justBelowHalfway.midiNote, 69);
    EXPECT_NEAR(justBelowHalfway.cents, 49.0, 1e-9);

    const auto justAboveHalfway = scale.nearest(440.0 * std::pow(2.0, 0.51 / 12.0));
    EXPECT_EQ(justAboveHalfway.midiNote, 70);
    EXPECT_NEAR(justAboveHalfway.cents, -49.0, 1e-9);
}

TEST(NoteScale, FTU03_DeviationIsMeasuredAgainstTheChosenReference)
{
    const auto reading = NoteScale{442.0}.nearest(440.0);

    EXPECT_EQ(reading.midiNote, 69);
    EXPECT_NEAR(reading.cents, -7.85, 1e-2);
}

TEST(NoteScale, CentsBetweenTwoFrequencies)
{
    EXPECT_NEAR(centsBetween(440.0, 880.0), 1200.0, 1e-9);
    EXPECT_NEAR(centsBetween(440.0, 440.0 * std::pow(2.0, 0.1 / 1200.0)), 0.1, 1e-9);
}

} // namespace
} // namespace stools::tuner
