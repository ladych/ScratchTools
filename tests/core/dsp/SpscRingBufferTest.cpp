#include "dsp/SpscRingBuffer.h"

#include <gtest/gtest.h>

#include <array>
#include <thread>
#include <vector>

namespace stools::dsp
{
namespace
{

TEST(SpscRingBuffer, CapacityIsAPowerOfTwo)
{
    EXPECT_EQ(SpscRingBuffer(1000).capacity(), 1024U);
    EXPECT_EQ(SpscRingBuffer(1024).capacity(), 1024U);
    EXPECT_EQ(SpscRingBuffer(1).capacity(), 1U);
}

TEST(SpscRingBuffer, ReadsWhatWasWrittenInOrder)
{
    SpscRingBuffer buffer(8);
    const std::array<float, 3> written{1.0F, 2.0F, 3.0F};
    std::array<float, 8> read{};

    EXPECT_EQ(buffer.write(written), 3U);
    EXPECT_EQ(buffer.available(), 3U);
    EXPECT_EQ(buffer.read(read), 3U);

    EXPECT_FLOAT_EQ(read[0], 1.0F);
    EXPECT_FLOAT_EQ(read[2], 3.0F);
    EXPECT_EQ(buffer.available(), 0U);
}

TEST(SpscRingBuffer, WrapsAround)
{
    SpscRingBuffer buffer(4);
    std::array<float, 3> read{};
    buffer.write(std::array{1.0F, 2.0F, 3.0F});
    buffer.read(std::span(read).first(2));

    EXPECT_EQ(buffer.write(std::array{4.0F, 5.0F, 6.0F}), 3U);
    EXPECT_EQ(buffer.read(read), 3U);

    EXPECT_FLOAT_EQ(read[0], 3.0F);
    EXPECT_FLOAT_EQ(read[1], 4.0F);
    EXPECT_FLOAT_EQ(read[2], 5.0F);
}

TEST(SpscRingBuffer, WhenFullTheRestIsDroppedAndReportedOnce)
{
    SpscRingBuffer buffer(4);

    EXPECT_FALSE(buffer.takeOverflow());
    EXPECT_EQ(buffer.write(std::array{1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F}), 4U);

    EXPECT_TRUE(buffer.takeOverflow());
    EXPECT_FALSE(buffer.takeOverflow());
}

TEST(SpscRingBuffer, ClearDiscardsEverything)
{
    SpscRingBuffer buffer(4);
    buffer.write(std::array{1.0F, 2.0F});

    buffer.clear();

    EXPECT_EQ(buffer.available(), 0U);
}

TEST(SpscRingBuffer, Q01_OneProducerAndOneConsumerOnTwoThreads)
{
    SpscRingBuffer buffer(256);
    constexpr int total = 100000;
    std::thread producer(
        [&]
        {
            int next = 0;
            while (next < total)
            {
                std::array<float, 32> block{};
                const int count = std::min<int>(32, total - next);
                for (int index = 0; index < count; ++index)
                    block[static_cast<std::size_t>(index)] = static_cast<float>(next + index);
                next +=
                    static_cast<int>(buffer.write(std::span(block).first(static_cast<std::size_t>(count))));
            }
        });
    std::vector<float> received;
    received.reserve(total);
    while (received.size() < static_cast<std::size_t>(total))
    {
        std::array<float, 64> block{};
        const auto count = buffer.read(block);
        received.insert(received.end(), block.begin(), block.begin() + static_cast<std::ptrdiff_t>(count));
    }
    producer.join();

    for (int index = 0; index < total; ++index)
        ASSERT_FLOAT_EQ(received[static_cast<std::size_t>(index)], static_cast<float>(index));
}

} // namespace
} // namespace stools::dsp
