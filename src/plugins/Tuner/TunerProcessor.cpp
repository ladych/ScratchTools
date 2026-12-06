#include "TunerProcessor.h"

#include "TunerEditor.h"
#include "tuner/NoteScale.h"

namespace stools::plugins
{
namespace
{

constexpr std::size_t kAnalysisBufferSamples = std::size_t{1} << 17; // about 2.7 s at 48 kHz

namespace ids
{
const juce::ParameterID reference{"reference", 1};
const juce::ParameterID lowestNote{"lowestNote", 1};
const juce::ParameterID channel{"channel", 1};
const juce::ParameterID threshold{"threshold", 1};
const juce::ParameterID mute{"mute", 1};
} // namespace ids

std::atomic<float>& parameterValue(juce::AudioProcessorValueTreeState& parameters,
                                   const juce::ParameterID& id)
{
    return *parameters.getRawParameterValue(id.getParamID());
}

juce::StringArray lowestNoteNames()
{
    juce::StringArray names;
    for (int note = TunerProcessor::kFirstLowestNote; note <= TunerProcessor::kLastLowestNote; ++note)
        names.add(tuner::noteName(note));
    return names;
}

} // namespace

TunerProcessor::TunerProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters_(*this, nullptr, "ScratchToolsTuner", createParameters()),
      reference_(parameterValue(parameters_, ids::reference)),
      lowestNote_(parameterValue(parameters_, ids::lowestNote)),
      channel_(parameterValue(parameters_, ids::channel)),
      threshold_(parameterValue(parameters_, ids::threshold)), mute_(parameterValue(parameters_, ids::mute)),
      toAnalysis_(kAnalysisBufferSamples), core_(toAnalysis_)
{
}

juce::AudioProcessorValueTreeState::ParameterLayout TunerProcessor::createParameters()
{
    using namespace juce;
    // Parameter names stay English for the host; the editor shows them in the chosen language.
    return {
        std::make_unique<AudioParameterFloat>(ids::reference,
                                              "Reference",
                                              NormalisableRange<float>(420.0F, 460.0F, 0.1F),
                                              440.0F,
                                              AudioParameterFloatAttributes().withLabel("Hz")),
        std::make_unique<AudioParameterChoice>(
            ids::lowestNote, "Lowest note", lowestNoteNames(), 28 - kFirstLowestNote),
        std::make_unique<AudioParameterChoice>(
            ids::channel, "Channel", StringArray{"Sum", "Left", "Right"}, 0),
        std::make_unique<AudioParameterFloat>(ids::threshold,
                                              "Threshold",
                                              NormalisableRange<float>(-80.0F, -20.0F, 0.5F),
                                              -50.0F,
                                              AudioParameterFloatAttributes().withLabel("dB")),
        std::make_unique<AudioParameterBool>(ids::mute, "Mute", false),
    };
}

void TunerProcessor::prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock)
{
    sampleRate_.store(sampleRate);
    core_.prepare({.sampleRate = sampleRate,
                   .maxBlockSize = maximumExpectedSamplesPerBlock,
                   .numChannels = getTotalNumInputChannels()});
}

bool TunerProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto input = layouts.getMainInputChannelSet();
    const bool monoOrStereo =
        input == juce::AudioChannelSet::mono() || input == juce::AudioChannelSet::stereo();
    return monoOrStereo && input == layouts.getMainOutputChannelSet();
}

void TunerProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& /*midi*/)
{
    const juce::ScopedNoDenormals noDenormals;
    core_.setMuted(mute_.load() > 0.5F);
    core_.setChannel(static_cast<tuner::Channel>(static_cast<int>(channel_.load())));
    core_.process({.channels = buffer.getArrayOfWritePointers(),
                   .numChannels = std::min(getTotalNumInputChannels(), buffer.getNumChannels()),
                   .numSamples = buffer.getNumSamples()});
}

juce::AudioProcessorEditor* TunerProcessor::createEditor()
{
    return new TunerEditor(*this);
}

void TunerProcessor::getStateInformation(juce::MemoryBlock& destination)
{
    if (const auto xml = parameters_.copyState().createXml())
        copyXmlToBinary(*xml, destination);
}

void TunerProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (const auto xml = getXmlFromBinary(data, sizeInBytes);
        xml && xml->hasTagName(parameters_.state.getType()))
        parameters_.replaceState(juce::ValueTree::fromXml(*xml));
}

tuner::TunerSettings TunerProcessor::analysisSettings() const noexcept
{
    return {.referenceHz = static_cast<double>(reference_.load()),
            .lowestMidiNote = kFirstLowestNote + static_cast<int>(lowestNote_.load()),
            .thresholdDecibels = static_cast<double>(threshold_.load())};
}

bool TunerProcessor::isStereo() const
{
    return getTotalNumInputChannels() > 1;
}

} // namespace stools::plugins

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new stools::plugins::TunerProcessor();
}
