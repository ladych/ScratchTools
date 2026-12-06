#include "AnalysisThread.h"

namespace stools::plugins
{
namespace
{
constexpr std::size_t kBlockSize = 1024;
constexpr int kWaitMilliseconds = 5;
constexpr int kStopTimeoutMilliseconds = 2000;
} // namespace

AnalysisThread::AnalysisThread(dsp::SpscRingBuffer& fromAudio,
                               double sampleRate,
                               std::function<tuner::TunerSettings()> currentSettings)
    : juce::Thread("ScratchTools Tuner analysis"), fromAudio_(fromAudio), sampleRate_(sampleRate),
      currentSettings_(std::move(currentSettings)), analysis_(sampleRate, currentSettings_()),
      block_(kBlockSize)
{
    fromAudio_.clear();
    startThread();
}

AnalysisThread::~AnalysisThread()
{
    stopThread(kStopTimeoutMilliseconds);
}

std::optional<tuner::AnalysisResult> AnalysisThread::takeLatest()
{
    const std::scoped_lock lock(latestMutex_);
    return std::exchange(latest_, std::nullopt);
}

void AnalysisThread::run()
{
    while (!threadShouldExit())
    {
        analysis_.setSettings(currentSettings_());
        if (fromAudio_.takeOverflow())
        {
            fromAudio_.clear();
            analysis_.restart();
        }
        readAvailable();
        wait(kWaitMilliseconds);
    }
}

void AnalysisThread::readAvailable()
{
    while (const auto count = fromAudio_.read(block_))
    {
        if (auto result = analysis_.push(std::span(block_).first(count)))
        {
            const std::scoped_lock lock(latestMutex_);
            latest_ = result;
        }
    }
}

} // namespace stools::plugins
