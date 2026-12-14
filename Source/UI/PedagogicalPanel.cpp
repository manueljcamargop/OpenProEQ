#include "PedagogicalPanel.h"
#include "OpenProEQLookAndFeel.h"
#include "../Pedagogy/PedagogicalDatabase.h"

namespace openproeq::ui
{

PedagogicalPanel::PedagogicalPanel(OpenProEQAudioProcessor& proc)
    : processor(proc)
{
    headerLabel.setFont(juce::FontOptions(14.0f, juce::Font::bold));
    headerLabel.setColour(juce::Label::textColourId, Palette::accentAmber);
    addAndMakeVisible(headerLabel);

    guideLabel.setFont(juce::FontOptions(11.5f, juce::Font::bold));
    guideLabel.setColour(juce::Label::textColourId, Palette::textSecondary);
    addAndMakeVisible(guideLabel);

    for (const auto& g : pedagogy::PedagogicalDatabase::getInstrumentGuides())
        guideBox.addItem(g.nameES, guideBox.getNumItems() + 1);
    addAndMakeVisible(guideBox);

    guideAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor.getAPVTS(), "instrument_guide", guideBox);

    addAndMakeVisible(applyGuideBtn);
    applyGuideBtn.onClick = [this] { applySelectedInstrumentGuide(); };

    updateLanguageTexts();
    startTimerHz(10);
}

PedagogicalPanel::~PedagogicalPanel()
{
    stopTimer();
}

void PedagogicalPanel::timerCallback()
{
    repaint();
}

void PedagogicalPanel::setFocusFrequency(double freqHz)
{
    if (freqHz > 10.0)
        focusFreqHz = freqHz;
}

void PedagogicalPanel::updateLanguageTexts()
{
    const bool es = (processor.getLanguage() == pedagogy::Language::ES);
    headerLabel.setText(es ? "Modo Pedagógico" : "Pedagogical Coach", juce::dontSendNotification);
    guideLabel.setText(es ? "Guía por Instrumento:" : "Instrument Guide:", juce::dontSendNotification);
    applyGuideBtn.setButtonText(es ? "Aplicar Ejemplo" : "Apply Example");

    const int currentId = guideBox.getSelectedId();
    guideBox.clear(juce::dontSendNotification);
    int idx = 1;
    for (const auto& g : pedagogy::PedagogicalDatabase::getInstrumentGuides())
        guideBox.addItem(es ? g.nameES : g.nameEN, idx++);
    if (currentId > 0)
        guideBox.setSelectedId(currentId, juce::dontSendNotification);

    repaint();
}

void PedagogicalPanel::applySelectedInstrumentGuide()
{
    const int guideIdx = static_cast<int>(processor.getAPVTS().getRawParameterValue("instrument_guide")->load());
    const auto& guides = pedagogy::PedagogicalDatabase::getInstrumentGuides();
    if (guideIdx <= 0 || guideIdx >= static_cast<int>(guides.size()))
        return;

    processor.resetAllBands();
    const auto& guide = guides[static_cast<size_t>(guideIdx)];
    auto& apvts = processor.getAPVTS();

    for (size_t i = 0; i < guide.markers.size() && i < static_cast<size_t>(dsp::EQProcessor::kMaxBands); ++i)
    {
        const auto& m = guide.markers[i];
        const int b = static_cast<int>(i);
        auto setP = [&](const juce::String& suffix, float v)
        {
            if (auto* p = apvts.getParameter(OpenProEQAudioProcessor::bandParamId(b, suffix)))
                p->setValueNotifyingHost(p->convertTo0to1(v));
        };
        setP("enabled", 1.0f);
        setP("type", static_cast<float>(static_cast<int>(m.suggestedType)));
        setP("slope", 2.0f); // 18 dB/oct default for HPF examples
        setP("freq", static_cast<float>(m.freqHz));
        setP("gain", static_cast<float>(m.suggestedGainDb));
        setP("q", static_cast<float>(m.suggestedQ));
    }

    if (!guide.markers.empty())
        processor.setSelectedBand(0);

    if (onApplyGuideRequested)
        onApplyGuideRequested();
}

void PedagogicalPanel::resized()
{
    auto area = getLocalBounds().reduced(12, 10);
    headerLabel.setBounds(area.removeFromTop(24));
    area.removeFromTop(6);

    guideLabel.setBounds(area.removeFromTop(18));
    area.removeFromTop(4);
    guideBox.setBounds(area.removeFromTop(26));
    area.removeFromTop(6);
    applyGuideBtn.setBounds(area.removeFromTop(26));
}

void PedagogicalPanel::paint(juce::Graphics& g)
{
    g.fillAll(Palette::bgPanel);
    g.setColour(Palette::border);
    g.drawVerticalLine(0, 0.0f, static_cast<float>(getHeight()));

    const auto lang = processor.getLanguage();
    const bool es = (lang == pedagogy::Language::ES);

    int y = 122;
    const int x = 12;
    const int w = getWidth() - 24;

    auto drawCard = [&](const juce::String& title, const juce::String& body, juce::Colour accent)
    {
        g.setFont(juce::FontOptions(11.5f));
        juce::AttributedString as;
        as.append(title + "\n", juce::FontOptions(12.0f, juce::Font::bold), accent);
        as.append(body, juce::FontOptions(11.3f), Palette::textPrimary);
        as.setLineSpacing(2.0f);

        juce::TextLayout layout;
        layout.createLayout(as, static_cast<float>(w - 16));
        const int cardH = static_cast<int>(std::ceil(layout.getHeight())) + 16;

        g.setColour(Palette::bgWidget);
        g.fillRoundedRectangle(static_cast<float>(x), static_cast<float>(y), static_cast<float>(w), static_cast<float>(cardH), 6.0f);
        g.setColour(accent.withAlpha(0.45f));
        g.drawRoundedRectangle(static_cast<float>(x), static_cast<float>(y), static_cast<float>(w), static_cast<float>(cardH), 6.0f, 1.0f);

        layout.draw(g, juce::Rectangle<float>(static_cast<float>(x + 8), static_cast<float>(y + 8),
                                              static_cast<float>(w - 16), static_cast<float>(cardH - 16)));
        y += cardH + 8;
    };

    // 1. Frequency Zone Card
    const int selBand = processor.getSelectedBand();
    double activeFreq = focusFreqHz;
    if (selBand >= 0)
        activeFreq = processor.getEQProcessor().getBandParameters(selBand).freqHz;

    if (const auto* zone = pedagogy::PedagogicalDatabase::findZoneForFrequency(activeFreq))
    {
        const juce::String noteStr = pedagogy::PedagogicalDatabase::frequencyToNoteName(activeFreq);
        const juce::String freqStr = (activeFreq >= 1000.0)
            ? (juce::String(activeFreq / 1000.0, 2) + " kHz")
            : (juce::String(activeFreq, 1) + " Hz");

        const juce::String zTitle = juce::String(es ? zone->nameES : zone->nameEN)
            + " (" + freqStr + " · " + noteStr + ")";
        const juce::String zBody = juce::String(es ? zone->descriptionES : zone->descriptionEN)
            + "\nTip: " + juce::String(es ? zone->tipES : zone->tipEN);
        drawCard(zTitle, zBody, zone->colour.brighter(0.3f));
    }

    // 2. Selected Band Parameter Coach
    if (selBand >= 0)
    {
        const auto& bp = processor.getEQProcessor().getBandParameters(selBand);
        if (bp.enabled)
        {
            const juce::String bTitle = (es ? "Banda " : "Band ") + juce::String(selBand + 1)
                + (es ? " — Análisis" : " — Analysis");
            juce::String bBody = juce::String(pedagogy::PedagogicalDatabase::getFilterTypeExplanation(bp.type, lang)) + "\n";
            if (bp.type == dsp::FilterType::LowCut || bp.type == dsp::FilterType::HighCut)
                bBody += juce::String(pedagogy::PedagogicalDatabase::getSlopeExplanation(bp.slope, lang)) + "\n";
            else
                bBody += juce::String(pedagogy::PedagogicalDatabase::getQExplanation(bp.q, lang)) + "\n";
            bBody += juce::String(pedagogy::PedagogicalDatabase::getStereoExplanation(bp.stereo, lang));
            drawCard(bTitle, bBody, Palette::getBandColour(selBand));
        }
    }

    // 3. Anti-Aliasing Oversampling Card
    const auto osFactor = processor.getEQProcessor().getGlobalParameters().oversampling;
    drawCard(es ? "Motor Anti-Aliasing" : "Anti-Aliasing Engine",
             pedagogy::PedagogicalDatabase::getOversamplingExplanation(osFactor, lang),
             Palette::accentEmerald);
}

} // namespace openproeq::ui
