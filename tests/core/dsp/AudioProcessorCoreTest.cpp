#include "dsp/AudioProcessorCore.h"

#include <gtest/gtest.h>

namespace stools::dsp
{
namespace
{

// The concept is checked at compile time; these types document what it accepts and rejects.

struct CompleteCore
{
    void prepare(const ProcessSpec& /*spec*/) {}
    void reset() noexcept {}
    void process(const AudioBlock& /*block*/) noexcept {}
    [[nodiscard]] int latencySamples() const noexcept { return 0; }
};

struct ThrowingProcess
{
    void prepare(const ProcessSpec& /*spec*/) {}
    void reset() noexcept {}
    void process(const AudioBlock& /*block*/) {}
    [[nodiscard]] int latencySamples() const noexcept { return 0; }
};

struct WithoutLatency
{
    void prepare(const ProcessSpec& /*spec*/) {}
    void reset() noexcept {}
    void process(const AudioBlock& /*block*/) noexcept {}
};

TEST(AudioProcessorCore, AcceptsACoreWithTheFullRealTimeContract)
{
    static_assert(AudioProcessorCore<CompleteCore>);
    SUCCEED();
}

TEST(AudioProcessorCore, RejectsAProcessThatMayThrow)
{
    static_assert(!AudioProcessorCore<ThrowingProcess>);
    SUCCEED();
}

TEST(AudioProcessorCore, RejectsACoreThatDoesNotReportItsLatency)
{
    static_assert(!AudioProcessorCore<WithoutLatency>);
    SUCCEED();
}

} // namespace
} // namespace stools::dsp
