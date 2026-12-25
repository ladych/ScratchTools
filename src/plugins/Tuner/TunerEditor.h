#pragma once

#include "AnalysisThread.h"
#include "JuceSettingsStore.h"
#include "TunerProcessor.h"
#include "i18n/LanguageSetting.h"
#include "i18n/Texts.h"
#include "tuner/TunerDisplay.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <memory>

namespace stools::plugins
{

/// The tuner's window (section 1.3). Draws tuner::TunerDisplay's state and holds the controls; while open it
/// runs the analysis (section 1.5). No logic of its own (E-03).
class TunerEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TunerEditor(TunerProcessor& tunerProcessor);
    ~TunerEditor() override;
    TunerEditor(const TunerEditor&) = delete;
    TunerEditor& operator=(const TunerEditor&) = delete;
    TunerEditor(TunerEditor&&) = delete;
    TunerEditor& operator=(TunerEditor&&) = delete;

    void paint(juce::Graphics& graphics) override;
    void resized() override;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    void timerCallback() override;
    void setUpControls();
    void setUpAttachments(juce::AudioProcessorValueTreeState& parameters);
    void startAnalysis();
    void applyLanguage();
    void fillChannelItems();
    void paintStrobe(juce::Graphics& graphics, juce::Rectangle<int> area) const;
    void paintBar(juce::Graphics& graphics, juce::Rectangle<int> area) const;
    [[nodiscard]] juce::Colour toneColour() const;

    TunerProcessor& processor_;
    JuceSettingsStore settingsStore_;
    i18n::LanguageSetting languageSetting_;
    i18n::Texts texts_;
    tuner::TunerDisplay display_;
    tuner::DisplayState state_;
    std::unique_ptr<AnalysisThread> analysis_;
    double lastResultMilliseconds_ = 0.0;

    juce::Label referenceLabel_, lowestNoteLabel_, channelLabel_, thresholdLabel_, languageLabel_;
    juce::Slider reference_, threshold_;
    juce::ComboBox lowestNote_, channel_, language_;
    juce::ToggleButton mute_;
    std::unique_ptr<SliderAttachment> referenceAttachment_, thresholdAttachment_;
    std::unique_ptr<ComboBoxAttachment> lowestNoteAttachment_, channelAttachment_;
    std::unique_ptr<ButtonAttachment> muteAttachment_;
};

} // namespace stools::plugins
