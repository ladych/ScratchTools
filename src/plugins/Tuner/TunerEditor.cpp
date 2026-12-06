#include "TunerEditor.h"

#include <cmath>

namespace stools::plugins
{
namespace
{

constexpr int kWidth = 480;
constexpr int kHeight = 300;
constexpr int kFramesPerSecond = 60;
constexpr int kStripeWidth = 24;
constexpr int kBarTickCents = 10;

const juce::Colour kBackground{0xff1e1f22};
const juce::Colour kForeground{0xffe6e6e6};
const juce::Colour kGrey{0xff6b6d72};
const juce::Colour kGreen{0xff4cc26a};
const juce::Colour kMuteRed{0xffd9534f};

juce::String toJuce(std::string_view text)
{
    return juce::String::fromUTF8(text.data(), static_cast<int>(text.size()));
}

i18n::Language systemLanguage()
{
    return i18n::languageFromLocale(juce::SystemStats::getUserLanguage().toStdString());
}

} // namespace

TunerEditor::TunerEditor(TunerProcessor& tunerProcessor)
    : AudioProcessorEditor(tunerProcessor), processor_(tunerProcessor),
      languageSetting_(settingsStore_, systemLanguage()), texts_(languageSetting_.current()), display_(texts_)
{
    setUpControls();
    setUpAttachments(tunerProcessor.parameters());
    applyLanguage();
    setSize(kWidth, kHeight);
    startAnalysis();
    startTimerHz(kFramesPerSecond);
}

TunerEditor::~TunerEditor()
{
    stopTimer();
    processor_.core().setAnalysisActive(false);
    analysis_.reset();
}

void TunerEditor::setUpControls()
{
    for (auto* slider : {&reference_, &threshold_})
    {
        slider->setSliderStyle(juce::Slider::LinearHorizontal);
        slider->setTextBoxStyle(juce::Slider::TextBoxRight, false, 56, 20);
        addAndMakeVisible(*slider);
    }
    for (int index = 0; index < TunerProcessor::kLastLowestNote - TunerProcessor::kFirstLowestNote + 1;
         ++index)
        lowestNote_.addItem(toJuce(tuner::noteName(TunerProcessor::kFirstLowestNote + index)), index + 1);
    fillChannelItems();
    language_.addItem(toJuce(texts_.get(i18n::TextId::English)), 1);
    language_.addItem(toJuce(texts_.get(i18n::TextId::German)), 2);
    language_.setSelectedId(texts_.language() == i18n::Language::German ? 2 : 1, juce::dontSendNotification);
    language_.onChange = [this]
    {
        languageSetting_.set(language_.getSelectedId() == 2 ? i18n::Language::German
                                                            : i18n::Language::English);
        applyLanguage();
    };
    for (auto* component : std::initializer_list<juce::Component*>{&lowestNote_,
                                                                   &channel_,
                                                                   &language_,
                                                                   &mute_,
                                                                   &referenceLabel_,
                                                                   &lowestNoteLabel_,
                                                                   &channelLabel_,
                                                                   &thresholdLabel_,
                                                                   &languageLabel_})
        addAndMakeVisible(component);
}

void TunerEditor::setUpAttachments(juce::AudioProcessorValueTreeState& parameters)
{
    referenceAttachment_ = std::make_unique<SliderAttachment>(parameters, "reference", reference_);
    thresholdAttachment_ = std::make_unique<SliderAttachment>(parameters, "threshold", threshold_);
    lowestNoteAttachment_ = std::make_unique<ComboBoxAttachment>(parameters, "lowestNote", lowestNote_);
    channelAttachment_ = std::make_unique<ComboBoxAttachment>(parameters, "channel", channel_);
    muteAttachment_ = std::make_unique<ButtonAttachment>(parameters, "mute", mute_);
}

void TunerEditor::startAnalysis()
{
    processor_.core().setAnalysisActive(false);
    analysis_.reset();
    analysis_ = std::make_unique<AnalysisThread>(processor_.analysisBuffer(),
                                                 processor_.currentSampleRate(),
                                                 [this] { return processor_.analysisSettings(); });
    processor_.core().setAnalysisActive(true);
}

void TunerEditor::applyLanguage()
{
    texts_ = i18n::Texts(languageSetting_.current());
    display_.setTexts(texts_);
    referenceLabel_.setText(toJuce(texts_.get(i18n::TextId::ReferencePitch)), juce::dontSendNotification);
    lowestNoteLabel_.setText(toJuce(texts_.get(i18n::TextId::LowestNote)), juce::dontSendNotification);
    channelLabel_.setText(toJuce(texts_.get(i18n::TextId::Channel)), juce::dontSendNotification);
    thresholdLabel_.setText(toJuce(texts_.get(i18n::TextId::Threshold)), juce::dontSendNotification);
    languageLabel_.setText(toJuce(texts_.get(i18n::TextId::Language)), juce::dontSendNotification);
    mute_.setButtonText(toJuce(texts_.get(i18n::TextId::Mute)));
    fillChannelItems();
    repaint();
}

void TunerEditor::fillChannelItems()
{
    // Item texts change with the language; the attachment works on the selected index, which stays.
    const int selected = channel_.getSelectedId();
    channel_.clear(juce::dontSendNotification);
    channel_.addItem(toJuce(texts_.get(i18n::TextId::Sum)), 1);
    channel_.addItem(toJuce(texts_.get(i18n::TextId::Left)), 2);
    channel_.addItem(toJuce(texts_.get(i18n::TextId::Right)), 3);
    channel_.setSelectedId(selected > 0 ? selected : 1, juce::dontSendNotification);
}

void TunerEditor::timerCallback()
{
    if (analysis_->sampleRate() != processor_.currentSampleRate())
        startAnalysis();
    const double now = juce::Time::getMillisecondCounterHiRes();
    if (const auto result = analysis_->takeLatest())
    {
        display_.show(*result);
        lastResultMilliseconds_ = now;
    }
    state_ = display_.state((now - lastResultMilliseconds_) / 1000.0);
    const bool stereo = processor_.isStereo();
    channel_.setVisible(stereo);
    channelLabel_.setVisible(stereo);
    repaint(getLocalBounds().withHeight(185));
}

juce::Colour TunerEditor::toneColour() const
{
    if (state_.stale)
        return kGrey;
    return state_.inTune ? kGreen : kForeground;
}

void TunerEditor::paint(juce::Graphics& graphics)
{
    graphics.fillAll(kBackground);
    auto area = getLocalBounds().reduced(12);
    paintStrobe(graphics, area.removeFromTop(44));
    area.removeFromTop(6);
    graphics.setColour(toneColour());
    graphics.setFont(juce::FontOptions(44.0F, juce::Font::bold));
    graphics.drawText(toJuce(state_.note), area.removeFromTop(52), juce::Justification::centred);
    paintBar(graphics, area.removeFromTop(28));
    graphics.setFont(juce::FontOptions(16.0F));
    auto numbers = area.removeFromTop(24);
    graphics.drawText(
        toJuce(state_.cents), numbers.removeFromLeft(numbers.getWidth() / 2), juce::Justification::centred);
    graphics.drawText(toJuce(state_.frequency), numbers, juce::Justification::centred);
    if (mute_.getToggleState())
    {
        graphics.setColour(kMuteRed);
        graphics.drawRect(getLocalBounds(), 3);
    }
}

void TunerEditor::paintStrobe(juce::Graphics& graphics, juce::Rectangle<int> area) const
{
    graphics.setColour(kBackground.brighter(0.08F));
    graphics.fillRect(area);
    graphics.saveState();
    graphics.reduceClipRegion(area);
    graphics.setColour(toneColour());
    // The pattern moves right when sharp, left when flat, and stands still in tune (section 1.3).
    const auto shift = static_cast<float>(state_.strobeOffset * kStripeWidth);
    const int stripes = area.getWidth() / kStripeWidth + 2;
    for (int stripe = 0; stripe < stripes; ++stripe)
    {
        const float x = static_cast<float>(area.getX() + (stripe - 1) * kStripeWidth) + shift;
        graphics.fillRect(juce::Rectangle<float>(
            x, static_cast<float>(area.getY()), kStripeWidth / 2.0F, static_cast<float>(area.getHeight())));
    }
    graphics.restoreState();
}

void TunerEditor::paintBar(juce::Graphics& graphics, juce::Rectangle<int> area) const
{
    const auto bar = area.reduced(0, 6).toFloat();
    const float centre = bar.getCentreX();
    const float halfWidth = bar.getWidth() / 2.0F;
    graphics.setColour(kGrey);
    for (int cents = -50; cents <= 50; cents += kBarTickCents)
    {
        const auto x = centre + static_cast<float>(cents) / 50.0F * halfWidth;
        const float inset = cents == 0 ? 0.0F : bar.getHeight() / 3.0F;
        graphics.drawLine(x, bar.getY() + inset, x, bar.getBottom() - inset, cents == 0 ? 2.0F : 1.0F);
    }
    graphics.setColour(toneColour());
    const auto pointer = centre + static_cast<float>(state_.pointer) * halfWidth;
    graphics.fillRect(
        juce::Rectangle<float>(pointer - 2.0F, bar.getY() - 4.0F, 4.0F, bar.getHeight() + 8.0F));
}

void TunerEditor::resized()
{
    auto controls = getLocalBounds().reduced(12).removeFromBottom(100);
    const auto row = [](juce::Rectangle<int>& area) { return area.removeFromTop(50); };
    auto top = row(controls);
    auto bottom = controls;
    const auto place =
        [](juce::Rectangle<int>& rowArea, int width, juce::Label& label, juce::Component& control)
    {
        auto cell = rowArea.removeFromLeft(width).reduced(4, 0);
        label.setBounds(cell.removeFromTop(18));
        control.setBounds(cell.removeFromTop(26));
    };
    const int third = top.getWidth() / 3;
    place(top, third, referenceLabel_, reference_);
    place(top, third, lowestNoteLabel_, lowestNote_);
    place(top, third, channelLabel_, channel_);
    place(bottom, third, thresholdLabel_, threshold_);
    auto muteCell = bottom.removeFromLeft(third).reduced(4, 0);
    mute_.setBounds(muteCell.withTrimmedTop(18).removeFromTop(26));
    place(bottom, third, languageLabel_, language_);
}

} // namespace stools::plugins
