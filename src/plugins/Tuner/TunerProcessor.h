#pragma once

#include "dsp/SpscRingBuffer.h"
#include "tuner/TunerAnalysis.h"
#include "tuner/TunerCore.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <atomic>

namespace stools::plugins
{

/// JUCE glue of the tuner and its composition root (E-03, E-05): parameters, bus layouts and state; the audio
/// path is tuner::TunerCore, the analysis runs in the editor's AnalysisThread.
class TunerProcessor final : public juce::AudioProcessor
{
public:
    /// The lowest-note parameter offers E0 (MIDI 16) to E2 (MIDI 40), F-TU-04.
    static constexpr int kFirstLowestNote = 16;
    static constexpr int kLastLowestNote = 40;

    TunerProcessor();

    void prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "ScratchTools Tuner"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int /*index*/) override {}
    const juce::String getProgramName(int /*index*/) override { return {}; }
    void changeProgramName(int /*index*/, const juce::String& /*name*/) override {}

    void getStateInformation(juce::MemoryBlock& destination) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // For the editor.
    [[nodiscard]] juce::AudioProcessorValueTreeState& parameters() noexcept { return parameters_; }
    [[nodiscard]] dsp::SpscRingBuffer& analysisBuffer() noexcept { return toAnalysis_; }
    [[nodiscard]] tuner::TunerCore& core() noexcept { return core_; }
    [[nodiscard]] double currentSampleRate() const noexcept { return sampleRate_.load(); }
    /// Any thread: the analysis settings from the current parameter values.
    [[nodiscard]] tuner::TunerSettings analysisSettings() const noexcept;
    [[nodiscard]] bool isStereo() const;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameters();

    juce::AudioProcessorValueTreeState parameters_;
    std::atomic<float>& reference_;
    std::atomic<float>& lowestNote_;
    std::atomic<float>& channel_;
    std::atomic<float>& threshold_;
    std::atomic<float>& mute_;
    dsp::SpscRingBuffer toAnalysis_;
    tuner::TunerCore core_;
    std::atomic<double> sampleRate_{48000.0};
};

} // namespace stools::plugins
