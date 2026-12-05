#include "dsp/Decibels.h"

#include <gtest/gtest.h>

#include <cmath>

namespace stools::dsp
{
namespace
{

TEST(Decibels, ZeroDecibelsIsUnityGain)
{
    EXPECT_FLOAT_EQ(decibelsToGain(0.0F), 1.0F);
}

TEST(Decibels, SixDecibelsRoughlyDoublesTheGain)
{
    EXPECT_NEAR(decibelsToGain(6.0F), 1.9953F, 1e-4F);
    EXPECT_NEAR(decibelsToGain(-6.0F), 0.5012F, 1e-4F);
}

TEST(Decibels, AtOrBelowTheFloorIsSilence)
{
    EXPECT_FLOAT_EQ(decibelsToGain(kMinusInfinityDecibels), 0.0F);
    EXPECT_FLOAT_EQ(decibelsToGain(-200.0F), 0.0F);
}

TEST(Decibels, UnityGainIsZeroDecibels)
{
    EXPECT_FLOAT_EQ(gainToDecibels(1.0F), 0.0F);
}

TEST(Decibels, GainToDecibelsInvertsDecibelsToGain)
{
    for (const float decibels : {-60.0F, -12.5F, -0.1F, 3.0F, 24.0F})
        EXPECT_NEAR(gainToDecibels(decibelsToGain(decibels)), decibels, 1e-4F);
}

TEST(Decibels, SilenceAndNegativeGainsAreTheFloor)
{
    EXPECT_FLOAT_EQ(gainToDecibels(0.0F), kMinusInfinityDecibels);
    EXPECT_FLOAT_EQ(gainToDecibels(-0.5F), kMinusInfinityDecibels);
    EXPECT_FLOAT_EQ(gainToDecibels(1e-9F), kMinusInfinityDecibels);
}

} // namespace
} // namespace stools::dsp
