#include "BandControlsBar.h"
#include "OpenProEQLookAndFeel.h"

namespace openproeq::ui
{

BandControlsBar::BandControlsBar(OpenProEQAudioProcessor& proc)
    : processor(proc)
{
    bandTitleLabel.setFont(juce::FontOptions(13.0f, juce::Font::bold));
    addAndMakeVisible(bandTitleLabel);

    addAndMakeVisible(addBandBtn);
    addBandBtn.onClick = [this]
    {
        const int freeIdx = processor.findFirstFreeBand();
        if (freeIdx >= 0)
        {
            auto& apvts = processor.getAPVTS();
            auto setP = [&](const juce::String& suffix, float v)
            {
                if (auto* p = apvts.getParameter(OpenProEQAudioProcessor::bandParamId(freeIdx, suffix)))
                    p->setValueNotifyingHost(p->convertTo0to1(v));
            };
            setP("enabled", 1.0f);
            setP("freq", 1000.0f);
            setP("gain", 0.0f);
            setP("q", 1.0f);
            processor.setSelectedBand(freeIdx);
            setSelectedBand(freeIdx);
            if (onBandModified) onBandModified();
        }
    };

    typeBox.addItemList({ "Bell", "Low Shelf", "High Shelf", "Low Cut", "High Cut", "Notch", "Band Pass", "Tilt Shelf", "Flat Tilt" }, 1);
    addAndMakeVisible(typeBox);

    slopeBox.addItemList({ "6 dB/oct", "12 dB/oct", "18 dB/oct", "24 dB/oct", "36 dB/oct", "48 dB/oct" }, 1);
    addAndMakeVisible(slopeBox);

    stereoBox.addItemList({ "Stereo", "Left", "Right", "Mid", "Side" }, 1);
    addAndMakeVisible(stereoBox);

    auto setupKnob = [&](juce::Slider& s, const juce::String& suffix)
    {
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 64, 16);
        s.setTextValueSuffix(suffix);
        addAndMakeVisible(s);
    };

    setupKnob(freqSlider, " Hz");
    setupKnob(gainSlider, " dB");
    setupKnob(qSlider, "");

    for (auto* lbl : { &freqLabel, &gainLabel, &qLabel })
    {
        lbl->setFont(juce::FontOptions(11.0f));
        lbl->setColour(juce::Label::textColourId, Palette::textSecondary);
        lbl->setJustificationType(juce::Justification::centred);
        addAndMakeVisible(lbl);
    }

    soloBtn.setClickingTogglesState(true);
    bypassBtn.setClickingTogglesState(true);
    addAndMakeVisible(soloBtn);
    addAndMakeVisible(bypassBtn);
    addAndMakeVisible(deleteBtn);

    deleteBtn.onClick = [this]
    {
        if (currentBand >= 0)
        {
            processor.resetBand(currentBand);
            setSelectedBand(-1);
            if (onBandModified) onBandModified();
        }
    };

    setSelectedBand(-1);
}

void BandControlsBar::updateLanguageTexts()
{
    const bool es = (processor.getLanguage() == pedagogy::Language::ES);
    addBandBtn.setButtonText(es ? "+ Añadir Banda" : "+ Add Band");
    freqLabel.setText(es ? "Frecuencia" : "Freq", juce::dontSendNotification);
    gainLabel.setText(es ? "Ganancia" : "Gain", juce::dontSendNotification);
    deleteBtn.setButtonText(es ? "Eliminar" : "Delete");
    setSelectedBand(currentBand);
}

void BandControlsBar::setSelectedBand(int bandIndex)
{
    currentBand = bandIndex;
    rebuildAttachments();

    const bool hasBand = (currentBand >= 0 && currentBand < dsp::EQProcessor::kMaxBands);
    const bool es = (processor.getLanguage() == pedagogy::Language::ES);

    if (hasBand)
    {
        bandTitleLabel.setText((es ? "Banda " : "Band ") + juce::String(currentBand + 1), juce::dontSendNotification);
        bandTitleLabel.setColour(juce::Label::textColourId, Palette::getBandColour(currentBand));
        const auto col = Palette::getBandColour(currentBand);
        freqSlider.setColour(juce::Slider::rotarySliderFillColourId, col);
        gainSlider.setColour(juce::Slider::rotarySliderFillColourId, col);
        qSlider.setColour(juce::Slider::rotarySliderFillColourId, col);
    }
    else
    {
        bandTitleLabel.setText(es ? "Doble clic en el espectro para crear banda" : "Double-click spectrum to add a band",
                               juce::dontSendNotification);
        bandTitleLabel.setColour(juce::Label::textColourId, Palette::textSecondary);
    }

    for (auto* c : std::initializer_list<juce::Component*>{
             &typeBox, &slopeBox, &stereoBox, &freqSlider, &gainSlider, &qSlider,
             &freqLabel, &gainLabel, &qLabel, &soloBtn, &bypassBtn, &deleteBtn })
    {
        c->setVisible(hasBand);
    }

    resized();
    repaint();
}

void BandControlsBar::rebuildAttachments()
{
    typeAttachment.reset();
    slopeAttachment.reset();
    stereoAttachment.reset();
    freqAttachment.reset();
    gainAttachment.reset();
    qAttachment.reset();
    soloAttachment.reset();
    bypassAttachment.reset();

    if (currentBand < 0 || currentBand >= dsp::EQProcessor::kMaxBands)
        return;

    auto& apvts = processor.getAPVTS();
    typeAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, OpenProEQAudioProcessor::bandParamId(currentBand, "type"), typeBox);
    slopeAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, OpenProEQAudioProcessor::bandParamId(currentBand, "slope"), slopeBox);
    stereoAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, OpenProEQAudioProcessor::bandParamId(currentBand, "stereo"), stereoBox);
    freqAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, OpenProEQAudioProcessor::bandParamId(currentBand, "freq"), freqSlider);
    gainAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, OpenProEQAudioProcessor::bandParamId(currentBand, "gain"), gainSlider);
    qAttachment      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, OpenProEQAudioProcessor::bandParamId(currentBand, "q"), qSlider);
    soloAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, OpenProEQAudioProcessor::bandParamId(currentBand, "solo"), soloBtn);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, OpenProEQAudioProcessor::bandParamId(currentBand, "bypass"), bypassBtn);
}

void BandControlsBar::paint(juce::Graphics& g)
{
    g.fillAll(Palette::bgPanel);
    g.setColour(Palette::border);
    g.drawHorizontalLine(0, 0.0f, static_cast<float>(getWidth()));
}

void BandControlsBar::resized()
{
    auto area = getLocalBounds().reduced(10, 6);

    if (currentBand < 0)
    {
        addBandBtn.setBounds(area.removeFromRight(120).reduced(0, 12));
        bandTitleLabel.setBounds(area);
        return;
    }

    auto leftCol = area.removeFromLeft(130);
    bandTitleLabel.setBounds(leftCol.removeFromTop(24));
    addBandBtn.setBounds(leftCol.reduced(0, 4));
    area.removeFromLeft(10);

    auto combosCol = area.removeFromLeft(130);
    typeBox.setBounds(combosCol.removeFromTop(24));
    combosCol.removeFromTop(4);
    slopeBox.setBounds(combosCol.removeFromTop(24));
    area.removeFromLeft(8);

    auto stereoCol = area.removeFromLeft(95);
    stereoBox.setBounds(stereoCol.removeFromTop(24));
    area.removeFromLeft(12);

    auto placeKnob = [&](juce::Slider& s, juce::Label& l)
    {
        auto col = area.removeFromLeft(84);
        l.setBounds(col.removeFromTop(14));
        s.setBounds(col);
        area.removeFromLeft(8);
    };

    placeKnob(freqSlider, freqLabel);
    placeKnob(gainSlider, gainLabel);
    placeKnob(qSlider, qLabel);

    auto rightCol = area.removeFromRight(180);
    soloBtn.setBounds(rightCol.removeFromLeft(56).reduced(2, 14));
    bypassBtn.setBounds(rightCol.removeFromLeft(60).reduced(2, 14));
    deleteBtn.setBounds(rightCol.reduced(2, 14));
}

} // namespace openproeq::ui
