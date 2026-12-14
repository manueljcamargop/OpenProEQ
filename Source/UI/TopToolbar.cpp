#include "TopToolbar.h"
#include "OpenProEQLookAndFeel.h"

namespace openproeq::ui
{

TopToolbar::TopToolbar(OpenProEQAudioProcessor& proc)
    : processor(proc)
{
    titleLabel.setText("OpenProEQ", juce::dontSendNotification);
    titleLabel.setFont(juce::FontOptions(17.0f, juce::Font::bold));
    titleLabel.setColour(juce::Label::textColourId, Palette::accentCyan);
    addAndMakeVisible(titleLabel);

    addAndMakeVisible(undoBtn);
    undoBtn.onClick = [this] { processor.getUndoManager().undo(); };

    addAndMakeVisible(redoBtn);
    redoBtn.onClick = [this] { processor.getUndoManager().redo(); };

    addAndMakeVisible(abBtn);
    abBtn.onClick = [this]
    {
        processor.toggleABState();
        abBtn.setButtonText(processor.isUsingStateB() ? "State B" : "State A");
    };

    addAndMakeVisible(copyAbBtn);
    copyAbBtn.onClick = [this] { processor.copyActiveToOtherAB(); };

    addAndMakeVisible(resetBtn);
    resetBtn.onClick = [this] { processor.resetAllBands(); };

    aaLabel.setFont(juce::FontOptions(11.5f, juce::Font::bold));
    aaLabel.setColour(juce::Label::textColourId, Palette::accentEmerald);
    addAndMakeVisible(aaLabel);

    oversamplingBox.addItemList({ "1x (Off)", "2x AA", "4x AA", "8x AA" }, 1);
    addAndMakeVisible(oversamplingBox);
    osAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor.getAPVTS(), "oversampling", oversamplingBox);

    analyzerBox.addItemList({ "FFT Off", "Pre", "Post", "Pre+Post" }, 1);
    addAndMakeVisible(analyzerBox);
    analyzerAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor.getAPVTS(), "analyzer_mode", analyzerBox);

    freezeBtn.setClickingTogglesState(true);
    addAndMakeVisible(freezeBtn);
    freezeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.getAPVTS(), "analyzer_freeze", freezeBtn);

    autoGainBtn.setClickingTogglesState(true);
    addAndMakeVisible(autoGainBtn);
    autoGainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.getAPVTS(), "auto_gain", autoGainBtn);

    phaseBtn.setClickingTogglesState(true);
    addAndMakeVisible(phaseBtn);
    phaseAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.getAPVTS(), "phase_invert", phaseBtn);

    bypassBtn.setClickingTogglesState(true);
    addAndMakeVisible(bypassBtn);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.getAPVTS(), "global_bypass", bypassBtn);

    outputGainSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    outputGainSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 48, 18);
    outputGainSlider.setTextValueSuffix(" dB");
    addAndMakeVisible(outputGainSlider);
    outGainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.getAPVTS(), "output_gain", outputGainSlider);

    outputGainLabel.setFont(juce::FontOptions(11.0f));
    outputGainLabel.setColour(juce::Label::textColourId, Palette::textSecondary);
    addAndMakeVisible(outputGainLabel);

    pedagogyBtn.setClickingTogglesState(true);
    addAndMakeVisible(pedagogyBtn);
    pedagogyAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.getAPVTS(), "pedagogy_enabled", pedagogyBtn);
    pedagogyBtn.onClick = [this]
    {
        if (onLayoutChanged)
            onLayoutChanged();
    };

    languageBox.addItemList({ "ES", "EN" }, 1);
    addAndMakeVisible(languageBox);
    languageAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor.getAPVTS(), "language", languageBox);
    languageBox.onChange = [this]
    {
        updateLanguageTexts();
        if (onLayoutChanged)
            onLayoutChanged();
    };

    updateLanguageTexts();
}

void TopToolbar::updateLanguageTexts()
{
    const bool es = (processor.getLanguage() == pedagogy::Language::ES);
    pedagogyBtn.setButtonText(es ? "Pedagógico" : "Learn");
    undoBtn.setButtonText(es ? "Deshacer" : "Undo");
    redoBtn.setButtonText(es ? "Rehacer" : "Redo");
    freezeBtn.setButtonText(es ? "Congelar" : "Freeze");
    outputGainLabel.setText(es ? "Salida" : "Out", juce::dontSendNotification);
}

void TopToolbar::paint(juce::Graphics& g)
{
    g.fillAll(Palette::bgPanel);
    g.setColour(Palette::border);
    g.drawHorizontalLine(getHeight() - 1, 0.0f, static_cast<float>(getWidth()));
}

void TopToolbar::resized()
{
    auto area = getLocalBounds().reduced(8, 6);
    const int h = area.getHeight();

    titleLabel.setBounds(area.removeFromLeft(110));
    area.removeFromLeft(6);

    undoBtn.setBounds(area.removeFromLeft(62).reduced(2, 2));
    redoBtn.setBounds(area.removeFromLeft(62).reduced(2, 2));
    area.removeFromLeft(6);

    abBtn.setBounds(area.removeFromLeft(58).reduced(2, 2));
    copyAbBtn.setBounds(area.removeFromLeft(40).reduced(2, 2));
    resetBtn.setBounds(area.removeFromLeft(50).reduced(2, 2));
    area.removeFromLeft(8);

    aaLabel.setBounds(area.removeFromLeft(24));
    oversamplingBox.setBounds(area.removeFromLeft(86).reduced(2, 2));
    area.removeFromLeft(6);

    analyzerBox.setBounds(area.removeFromLeft(90).reduced(2, 2));
    freezeBtn.setBounds(area.removeFromLeft(64).reduced(2, 2));
    area.removeFromLeft(8);

    // Right side controls
    languageBox.setBounds(area.removeFromRight(56).reduced(2, 2));
    area.removeFromRight(4);
    pedagogyBtn.setBounds(area.removeFromRight(92).reduced(2, 2));
    area.removeFromRight(8);

    outputGainSlider.setBounds(area.removeFromRight(96));
    outputGainLabel.setBounds(area.removeFromRight(40));
    area.removeFromRight(6);

    bypassBtn.setBounds(area.removeFromRight(58).reduced(2, 2));
    phaseBtn.setBounds(area.removeFromRight(32).reduced(2, 2));
    autoGainBtn.setBounds(area.removeFromRight(48).reduced(2, 2));

    juce::ignoreUnused(h);
}

} // namespace openproeq::ui
