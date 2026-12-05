#include "dsp/AudioBlock.h"

#include <gtest/gtest.h>

#include <array>

namespace stools::dsp
{
namespace
{

TEST(AudioBlock, GivesAccessToEachChannel)
{
    std::array left{1.0F, 2.0F, 3.0F};
    std::array right{4.0F, 5.0F, 6.0F};
    std::array channels{left.data(), right.data()};
    const AudioBlock block{channels.data(), 2, 3};

    EXPECT_EQ(block.channel(0).size(), 3U);
    EXPECT_FLOAT_EQ(block.channel(1)[2], 6.0F);

    block.channel(0)[1] = 7.0F;
    EXPECT_FLOAT_EQ(left[1], 7.0F);
}

TEST(AudioBlock, CanBeEmpty)
{
    const AudioBlock block{nullptr, 0, 0};

    EXPECT_EQ(block.numChannels, 0);
    EXPECT_EQ(block.numSamples, 0);
}

} // namespace
} // namespace stools::dsp
