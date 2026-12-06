#include "tuner/TunerCore.h"

#include <algorithm>

namespace stools::tuner
{

void TunerCore::prepare(const dsp::ProcessSpec& spec)
{
    scratch_.assign(static_cast<std::size_t>(spec.maxBlockSize), 0.0F);
}

void TunerCore::process(const dsp::AudioBlock& block) noexcept
{
    if (analysisActive_.load(std::memory_order_relaxed))
        sendToAnalysis(block);
    if (muted_.load(std::memory_order_relaxed))
        for (int channel = 0; channel < block.numChannels; ++channel)
            std::ranges::fill(block.channel(channel), 0.0F);
}

void TunerCore::sendToAnalysis(const dsp::AudioBlock& block) noexcept
{
    // A mono track has nothing to choose from.
    const Channel channel = block.numChannels < 2 ? Channel::Left : channel_.load(std::memory_order_relaxed);
    const auto chunkSize = static_cast<int>(scratch_.size());
    for (int start = 0; start < block.numSamples; start += chunkSize)
    {
        const int count = std::min(chunkSize, block.numSamples - start);
        for (int index = 0; index < count; ++index)
            scratch_[static_cast<std::size_t>(index)] = measuredSample(block, channel, start + index);
        toAnalysis_.write(std::span(scratch_).first(static_cast<std::size_t>(count)));
    }
}

float TunerCore::measuredSample(const dsp::AudioBlock& block, Channel channel, int index) const noexcept
{
    const auto sample = static_cast<std::size_t>(index);
    if (channel == Channel::Left)
        return block.channel(0)[sample];
    if (channel == Channel::Right)
        return block.channel(1)[sample];
    return 0.5F * (block.channel(0)[sample] + block.channel(1)[sample]);
}

} // namespace stools::tuner
