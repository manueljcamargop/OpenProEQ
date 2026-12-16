#include "BandControlsBar.h"
#include "OpenProEQLookAndFeel.h"

namespace openproeq::ui
{

BandControlsBar::BandControlsBar(OpenProEQAudioProcessor& proc)
    : processor(proc)
{
    bandTitleLabel.setFont(Fonts::montserratBold(13.5f));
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
        lbl->setFont(Fonts::interSemiBold(9.5f, 0.08f));
        lbl->setColour(juce::Label::textColourId, Palette::textPrimary);
        lbl->setJustificationType(juce::Justification::centred);
        addAndMakeVisible(lbl);
    }

    soloBtn.setClickingTogglesState(true);
    soloBtn.setColour(juce::TextButton::textColourOnId, Palette::vuBgLight);
    bypassBtn.setClickingTogglesState(true);
    bypassBtn.setColour(juce::TextButton::textColourOnId, Palette::ledPowerOn);
    deleteBtn.setColour(juce::TextButton::textColourOffId, Palette::vuDanger);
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
    startTimerHz(30);
}

BandControlsBar::~BandControlsBar()
{
    stopTimer();
}

void BandControlsBar::timerCallback()
{
    auto updateChannel = [](float rms, float& smoothedDb, float& peakDb, int& holdFrames)
    {
        const float targetDb = (rms > 1e-6f) ? juce::Decibels::gainToDecibels(rms, -36.0f) + 6.0f : -36.0f;
        const float coeff = (targetDb > smoothedDb) ? 0.45f : 0.18f;
        smoothedDb += coeff * (targetDb - smoothedDb);

        if (smoothedDb >= peakDb)
        {
            peakDb = smoothedDb;
            holdFrames = 24; // ~0.8 s peak hold at 30 Hz
        }
        else if (holdFrames > 0)
        {
            --holdFrames;
        }
        else
        {
            peakDb = juce::jmax(-36.0f, peakDb - 0.65f);
        }
    };

    updateChannel(processor.getOutputRmsLeft(), smoothedVuLeftDb, peakHoldLeftDb, peakHoldTimerLeft);
    updateChannel(processor.getOutputRmsRight(), smoothedVuRightDb, peakHoldRightDb, peakHoldTimerRight);

    if (!vuMeterBounds.isEmpty())
        repaint(vuMeterBounds.toNearestInt().expanded(2));
}

void BandControlsBar::updateLanguageTexts()
{
    const bool es = (processor.getLanguage() == pedagogy::Language::ES);
    addBandBtn.setButtonText(juce::String::fromUTF8(es ? "+ Añadir Banda" : "+ Add Band"));
    freqLabel.setText(es ? "FRECUENCIA" : "FREQ", juce::dontSendNotification);
    gainLabel.setText(es ? "GANANCIA" : "GAIN", juce::dontSendNotification);
    qLabel.setText("Q", juce::dontSendNotification);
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
    // Transparent over brushed Pultec-blue rack chassis; 1 px divider at top
    g.setColour(Palette::borderDivider);
    g.drawHorizontalLine(0, 2.0f, static_cast<float>(getWidth() - 2));

    if (!vuMeterBounds.isEmpty())
        HardwareArt::drawLedVuMeter(g, vuMeterBounds,
                                    smoothedVuLeftDb, smoothedVuRightDb,
                                    peakHoldLeftDb, peakHoldRightDb, "VU");
}

void BandControlsBar::resized()
{
    // Leave 22px left/right clearance for bottom corner rack screws
    auto area = getLocalBounds().reduced(22, 6);

    if (currentBand < 0)
    {
        addBandBtn.setBounds(area.removeFromRight(120).reduced(0, 12));
        area.removeFromRight(10);
        vuMeterBounds = area.removeFromRight(146).reduced(0, 6).toFloat();
        area.removeFromRight(10);
        bandTitleLabel.setBounds(area);
        return;
    }

    auto leftCol = area.removeFromLeft(124);
    bandTitleLabel.setBounds(leftCol.removeFromTop(24));
    addBandBtn.setBounds(leftCol.reduced(0, 4));
    area.removeFromLeft(8);

    auto combosCol = area.removeFromLeft(126);
    typeBox.setBounds(combosCol.removeFromTop(24));
    combosCol.removeFromTop(4);
    slopeBox.setBounds(combosCol.removeFromTop(24));
    area.removeFromLeft(6);

    auto stereoCol = area.removeFromLeft(90);
    stereoBox.setBounds(stereoCol.removeFromTop(24));
    area.removeFromLeft(10);

    auto placeKnob = [&](juce::Slider& s, juce::Label& l)
    {
        auto col = area.removeFromLeft(82);
        l.setBounds(col.removeFromTop(14));
        s.setBounds(col);
        area.removeFromLeft(6);
    };

    placeKnob(freqSlider, freqLabel);
    placeKnob(gainSlider, gainLabel);
    placeKnob(qSlider, qLabel);

    auto rightCol = area.removeFromRight(174);
    soloBtn.setBounds(rightCol.removeFromLeft(54).reduced(2, 14));
    bypassBtn.setBounds(rightCol.removeFromLeft(58).reduced(2, 14));
    deleteBtn.setBounds(rightCol.reduced(2, 14));

    // Place stereo LED VU meter in remaining center-right bay if wide enough
    if (area.getWidth() >= 110)
        vuMeterBounds = area.withSizeKeepingCentre(juce::jmin(148, area.getWidth() - 8), 58).toFloat();
    else
        vuMeterBounds = {};
}

} // namespace openproeq::ui
