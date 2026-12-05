#pragma once

#include <cstddef>
#include <span>

namespace stools::dsp
{

/// Non-owning view of one block of audio, processed in place. Plain C++ so the DSP needs no JUCE;
/// the plugin glue builds it from a juce::AudioBuffer without copying.
struct AudioBlock
{
    float* const* channels = nullptr;
    int numChannels = 0;
    int numSamples = 0;

    [[nodiscard]] std::span<float> channel(int index) const noexcept
    {
        return {channels[index], static_cast<std::size_t>(numSamples)};
    }
};

} // namespace stools::dsp
