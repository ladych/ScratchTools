#pragma once

#include "dsp/AudioBlock.h"
#include "dsp/ProcessSpec.h"
#include "dsp/SpscRingBuffer.h"

#include <atomic>
#include <cstdint>
#include <vector>

namespace stools::tuner
{

/// Which input the tuner measures on a stereo track (F-TU-05).
enum class Channel : std::uint8_t
{
    Sum,
    Left,
    Right,
};

/// The tuner's audio path (section 1.5, satisfies dsp::AudioProcessorCore): hands the measured channel to the
/// analysis through a lock-free ring buffer and mutes the output on request. The analysis itself runs on its
/// own thread. Setters may be called from any thread.
class TunerCore
{
public:
    explicit TunerCore(dsp::SpscRingBuffer& toAnalysis) noexcept : toAnalysis_(toAnalysis) {}

    void setMuted(bool muted) noexcept { muted_.store(muted, std::memory_order_relaxed); }
    void setChannel(Channel channel) noexcept { channel_.store(channel, std::memory_order_relaxed); }
    /// Only while the analysis runs (editor open) are samples copied (section 1.5).
    void setAnalysisActive(bool active) noexcept { analysisActive_.store(active, std::memory_order_relaxed); }

    void prepare(const dsp::ProcessSpec& spec);
    void reset() noexcept {}
    void process(const dsp::AudioBlock& block) noexcept;
    [[nodiscard]] static int latencySamples() noexcept { return 0; }

private:
    void sendToAnalysis(const dsp::AudioBlock& block) noexcept;
    [[nodiscard]] static float
    measuredSample(const dsp::AudioBlock& block, Channel channel, int index) noexcept;

    dsp::SpscRingBuffer& toAnalysis_;
    std::vector<float> scratch_;
    std::atomic<bool> muted_{false};
    std::atomic<Channel> channel_{Channel::Sum};
    std::atomic<bool> analysisActive_{false};
};

} // namespace stools::tuner
