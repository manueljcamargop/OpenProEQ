#include "TopToolbar.h"
#include "OpenProEQLookAndFeel.h"

namespace openproeq::ui
{

TopToolbar::TopToolbar(OpenProEQAudioProcessor& proc)
    : processor(proc)
{
    titleLabel.setText("Don - Key EQ", juce::dontSendNotification);
    titleLabel.setFont(Fonts::montserratBold(14.5f));
    titleLabel.setColour(juce::Label::textColourId, Palette::textPrimary);
    titleLabel.setInterceptsMouseClicks(false, false);
    addAndMakeVisible(titleLabel);

    authorLabel.setText("By Manuel Camargo", juce::dontSendNotification);
    authorLabel.setFont(Fonts::interSemiBold(10.0f));
    authorLabel.setColour(juce::Label::textColourId, Palette::textSecondary);
    authorLabel.setInterceptsMouseClicks(false, false);
    addAndMakeVisible(authorLabel);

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

    aaLabel.setText("AA", juce::dontSendNotification);
    aaLabel.setFont(Fonts::interSemiBold(10.0f, 0.08f));
    aaLabel.setColour(juce::Label::textColourId, Palette::vuBgLight);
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
    freezeBtn.setColour(juce::TextButton::textColourOnId, Palette::vuBgLight);
    addAndMakeVisible(freezeBtn);
    freezeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.getAPVTS(), "analyzer_freeze", freezeBtn);

    autoGainBtn.setClickingTogglesState(true);
    autoGainBtn.setColour(juce::TextButton::textColourOnId, Palette::vuBgLight);
    addAndMakeVisible(autoGainBtn);
    autoGainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.getAPVTS(), "auto_gain", autoGainBtn);

    phaseBtn.setClickingTogglesState(true);
    phaseBtn.setColour(juce::TextButton::textColourOnId, Palette::knobIndicatorAccent);
    addAndMakeVisible(phaseBtn);
    phaseAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.getAPVTS(), "phase_invert", phaseBtn);

    bypassBtn.setClickingTogglesState(true);
    bypassBtn.setColour(juce::TextButton::textColourOnId, Palette::ledPowerOn);
    bypassBtn.onStateChange = [this] { repaint(); };
    addAndMakeVisible(bypassBtn);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.getAPVTS(), "global_bypass", bypassBtn);

    outputGainSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    outputGainSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 46, 18);
    outputGainSlider.setTextValueSuffix(" dB");
    addAndMakeVisible(outputGainSlider);
    outGainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.getAPVTS(), "output_gain", outputGainSlider);

    outputGainLabel.setFont(Fonts::interSemiBold(9.5f, 0.08f));
    outputGainLabel.setColour(juce::Label::textColourId, Palette::textPrimary);
    addAndMakeVisible(outputGainLabel);

    pedagogyBtn.setClickingTogglesState(true);
    pedagogyBtn.setColour(juce::TextButton::textColourOnId, Palette::knobIndicatorAccent);
    addAndMakeVisible(pedagogyBtn);
    pedagogyAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.getAPVTS(), "pedagogy_enabled", pedagogyBtn);
    pedagogyBtn.onClick = [this]
    {
        if (onLayoutChanged)
            onLayoutChanged();
    };

    creditsBtn.setColour(juce::TextButton::textColourOffId, Palette::vuBgLight);
    addAndMakeVisible(creditsBtn);
    creditsBtn.onClick = [this]
    {
        if (onCreditsRequested)
            onCreditsRequested();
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
    pedagogyBtn.setButtonText(juce::String::fromUTF8(es ? "Pedagógico" : "Learn"));
    creditsBtn.setButtonText(juce::String::fromUTF8(es ? "Créditos" : "Credits"));
    undoBtn.setButtonText(es ? "Deshacer" : "Undo");
    redoBtn.setButtonText(es ? "Rehacer" : "Redo");
    freezeBtn.setButtonText(es ? "Congelar" : "Freeze");
    outputGainLabel.setText(es ? "SALIDA" : "OUT", juce::dontSendNotification);
}

void TopToolbar::paint(juce::Graphics& g)
{
    // Transparent over brushed Pultec-blue rack chassis; 1 px divider at bottom
    g.setColour(Palette::borderDivider);
    g.drawHorizontalLine(getHeight() - 1, 2.0f, static_cast<float>(getWidth() - 2));

    // Small Don - Key AUDIO wing logo (#E07A3F, #F2C572, #E8ECF0)
    HardwareArt::drawDonKeyLogoWings(g, logoBounds.toFloat());

    // Recessed title plaque: #16202A -> #11161D with borderDivider & #E07A3F -> #F2C572 fillet
    const auto pRect = plaqueBounds.toFloat();
    juce::ColourGradient plaqueGrad(Palette::panelInset, pRect.getX(), pRect.getY(),
                                    Palette::readoutBg, pRect.getX(), pRect.getBottom(), false);
    g.setGradientFill(plaqueGrad);
    g.fillRoundedRectangle(pRect, 4.0f);

    juce::ColourGradient filletGrad(Palette::knobIndicatorAccent, pRect.getX(), pRect.getY(),
                                    Palette::vuBgLight, pRect.getRight(), pRect.getY(), false);
    g.setGradientFill(filletGrad);
    g.fillRect(pRect.getX() + 3.0f, pRect.getY() + 1.0f, pRect.getWidth() - 6.0f, 1.5f);

    g.setColour(Palette::borderDivider);
    g.drawRoundedRectangle(pRect, 4.0f, 1.0f);

    // Pilot LED (#FF4D36 when power active, i.e., not bypassed)
    const bool powerOn = processor.getAPVTS().getRawParameterValue("global_bypass")->load() < 0.5f;
    HardwareArt::drawPilotLed(g, pilotLedCentre.x, pilotLedCentre.y, 4.5f, powerOn);

    g.setColour(Palette::textSecondary);
    g.setFont(Fonts::interSemiBold(7.5f, 0.08f));
    g.drawText("PWR",
               static_cast<int>(pilotLedCentre.x - 12.0f),
               static_cast<int>(pilotLedCentre.y + 6.5f),
               24, 10, juce::Justification::centred);
}

void TopToolbar::mouseUp(const juce::MouseEvent& event)
{
    if (brandHitArea.contains(event.getPosition()) && onCreditsRequested)
        onCreditsRequested();
}

void TopToolbar::resized()
{
    // Leave 22px left/right clearance for corner rack screws
    auto area = getLocalBounds().reduced(22, 6);

    const int brandStart = area.getX();
    logoBounds = area.removeFromLeft(28).withSizeKeepingCentre(26, 24);
    area.removeFromLeft(5);

    plaqueBounds = area.removeFromLeft(126);
    auto plaqueInner = plaqueBounds.reduced(7, 3);
    titleLabel.setBounds(plaqueInner.removeFromTop(17));
    authorLabel.setBounds(plaqueInner);
    brandHitArea = juce::Rectangle<int>(brandStart, 4, 159, getHeight() - 8);

    area.removeFromLeft(4);
    auto ledSlot = area.removeFromLeft(20);
    pilotLedCentre = { static_cast<float>(ledSlot.getCentreX()), static_cast<float>(ledSlot.getCentreY() - 5) };
    area.removeFromLeft(4);

    undoBtn.setBounds(area.removeFromLeft(56).reduced(1, 4));
    redoBtn.setBounds(area.removeFromLeft(52).reduced(1, 4));
    area.removeFromLeft(3);

    abBtn.setBounds(area.removeFromLeft(46).reduced(1, 4));
    copyAbBtn.setBounds(area.removeFromLeft(32).reduced(1, 4));
    resetBtn.setBounds(area.removeFromLeft(42).reduced(1, 4));
    area.removeFromLeft(4);

    aaLabel.setBounds(area.removeFromLeft(18));
    oversamplingBox.setBounds(area.removeFromLeft(68).reduced(1, 4));
    area.removeFromLeft(3);

    analyzerBox.setBounds(area.removeFromLeft(74).reduced(1, 4));
    freezeBtn.setBounds(area.removeFromLeft(56).reduced(1, 4));
    area.removeFromLeft(4);

    // Right side controls
    languageBox.setBounds(area.removeFromRight(44).reduced(1, 4));
    area.removeFromRight(3);
    creditsBtn.setBounds(area.removeFromRight(58).reduced(1, 4));
    area.removeFromRight(3);
    pedagogyBtn.setBounds(area.removeFromRight(76).reduced(1, 4));
    area.removeFromRight(4);

    outputGainSlider.setBounds(area.removeFromRight(78));
    outputGainLabel.setBounds(area.removeFromRight(38));
    area.removeFromRight(3);

    bypassBtn.setBounds(area.removeFromRight(48).reduced(1, 4));
    phaseBtn.setBounds(area.removeFromRight(26).reduced(1, 4));
    autoGainBtn.setBounds(area.removeFromRight(40).reduced(1, 4));
}

} // namespace openproeq::ui
