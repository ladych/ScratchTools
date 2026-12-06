#include "tuner/TunerCore.h"

#include "dsp/AudioProcessorCore.h"

#include <gtest/gtest.h>

#include <array>
#include <vector>

namespace stools::tuner
{
namespace
{

static_assert(dsp::AudioProcessorCore<TunerCore>);

struct StereoBlock
{
    std::vector<float> left;
    std::vector<float> right;
    std::array<float*, 2> channels{};

    explicit StereoBlock(std::vector<float> leftSamples, std::vector<float> rightSamples)
        : left(std::move(leftSamples)), right(std::move(rightSamples)), channels{left.data(), right.data()}
    {
    }
    [[nodiscard]] dsp::AudioBlock block() const
    {
        return {.channels = channels.data(), .numChannels = 2, .numSamples = static_cast<int>(left.size())};
    }
};

class TunerCoreTest : public testing::Test
{
protected:
    TunerCoreTest()
    {
        core.prepare({.sampleRate = 48000.0, .maxBlockSize = 4, .numChannels = 2});
        core.setAnalysisActive(true);
    }

    std::vector<float> readAll()
    {
        std::vector<float> samples(fifo.available());
        fifo.read(samples);
        return samples;
    }

    dsp::SpscRingBuffer fifo{64};
    TunerCore core{fifo};
};

TEST_F(TunerCoreTest, Q03_HasNoLatency)
{
    EXPECT_EQ(core.latencySamples(), 0);
}

TEST_F(TunerCoreTest, FTU05_MeasuresTheSumByDefault)
{
    StereoBlock stereo({1.0F, 0.5F}, {0.0F, 0.5F});

    core.process(stereo.block());

    EXPECT_EQ(readAll(), (std::vector<float>{0.5F, 0.5F}));
}

TEST_F(TunerCoreTest, FTU05_MeasuresTheChosenChannel)
{
    StereoBlock stereo({1.0F, 2.0F}, {3.0F, 4.0F});

    core.setChannel(Channel::Left);
    core.process(stereo.block());
    EXPECT_EQ(readAll(), (std::vector<float>{1.0F, 2.0F}));

    core.setChannel(Channel::Right);
    core.process(stereo.block());
    EXPECT_EQ(readAll(), (std::vector<float>{3.0F, 4.0F}));
}

TEST_F(TunerCoreTest, FTU05_AMonoTrackIsMeasuredAsIs)
{
    std::vector<float> mono{0.25F, -0.25F};
    std::array<float*, 1> channels{mono.data()};
    core.setChannel(Channel::Right);

    core.process({.channels = channels.data(), .numChannels = 1, .numSamples = 2});

    EXPECT_EQ(readAll(), mono);
}

TEST_F(TunerCoreTest, BlocksLongerThanPreparedAreMeasuredCompletely)
{
    StereoBlock stereo({1, 2, 3, 4, 5, 6, 7, 8, 9, 10}, {1, 2, 3, 4, 5, 6, 7, 8, 9, 10});

    core.process(stereo.block());

    EXPECT_EQ(readAll().size(), 10U);
}

TEST_F(TunerCoreTest, NothingIsMeasuredWhileTheAnalysisIsInactive)
{
    StereoBlock stereo({1.0F, 2.0F}, {3.0F, 4.0F});

    core.setAnalysisActive(false);
    core.process(stereo.block());

    EXPECT_EQ(fifo.available(), 0U);
}

TEST_F(TunerCoreTest, ATU05_NotMutedTheOutputIsTheInputBitForBit)
{
    StereoBlock stereo({0.1F, -0.7F}, {0.3F, 0.9F});

    core.process(stereo.block());

    EXPECT_EQ(stereo.left, (std::vector<float>{0.1F, -0.7F}));
    EXPECT_EQ(stereo.right, (std::vector<float>{0.3F, 0.9F}));
}

TEST_F(TunerCoreTest, ATU05_FTU06_MutedTheOutputIsSilentButStillMeasured)
{
    StereoBlock stereo({0.1F, -0.7F}, {0.3F, 0.9F});

    core.setMuted(true);
    core.process(stereo.block());

    EXPECT_EQ(stereo.left, (std::vector<float>{0.0F, 0.0F}));
    EXPECT_EQ(stereo.right, (std::vector<float>{0.0F, 0.0F}));
    EXPECT_EQ(readAll().size(), 2U);
}

TEST_F(TunerCoreTest, ResetChangesNothingAudible)
{
    StereoBlock stereo({0.1F}, {0.3F});

    core.reset();
    core.process(stereo.block());

    EXPECT_FLOAT_EQ(stereo.left[0], 0.1F);
}

} // namespace
} // namespace stools::tuner
