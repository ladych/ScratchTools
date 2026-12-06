#pragma once

#include "dsp/SpscRingBuffer.h"
#include "tuner/TunerAnalysis.h"

#include <juce_core/juce_core.h>

#include <functional>
#include <mutex>
#include <optional>

namespace stools::plugins
{

/// Runs tuner::TunerAnalysis on the samples the audio thread puts into the ring buffer, while the editor is
/// open (section 1.5). No logic of its own: reading, restarting after an overflow and handing over the
/// latest result.
class AnalysisThread final : public juce::Thread
{
public:
    AnalysisThread(dsp::SpscRingBuffer& fromAudio,
                   double sampleRate,
                   std::function<tuner::TunerSettings()> currentSettings);
    ~AnalysisThread() override;
    AnalysisThread(const AnalysisThread&) = delete;
    AnalysisThread& operator=(const AnalysisThread&) = delete;
    AnalysisThread(AnalysisThread&&) = delete;
    AnalysisThread& operator=(AnalysisThread&&) = delete;

    [[nodiscard]] double sampleRate() const noexcept { return sampleRate_; }
    /// GUI thread: the newest result since the last call, if any.
    [[nodiscard]] std::optional<tuner::AnalysisResult> takeLatest();

private:
    void run() override;
    void readAvailable();

    dsp::SpscRingBuffer& fromAudio_;
    double sampleRate_;
    std::function<tuner::TunerSettings()> currentSettings_;
    tuner::TunerAnalysis analysis_;
    std::vector<float> block_;
    std::mutex latestMutex_;
    std::optional<tuner::AnalysisResult> latest_;
};

} // namespace stools::plugins
