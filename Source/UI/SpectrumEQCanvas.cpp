#include "SpectrumEQCanvas.h"
#include "OpenProEQLookAndFeel.h"
#include "../Pedagogy/PedagogicalDatabase.h"
#include <cmath>
#include <algorithm>
#include <array>

namespace openproeq::ui
{

SpectrumEQCanvas::SpectrumEQCanvas(OpenProEQAudioProcessor& proc)
    : processor(proc)
{
    startTimerHz(60);
}

SpectrumEQCanvas::~SpectrumEQCanvas()
{
    stopTimer();
}

void SpectrumEQCanvas::timerCallback()
{
    const bool preUpdated = processor.getPreAnalyzer().processNextFFTFrame();
    const bool postUpdated = processor.getPostAnalyzer().processNextFFTFrame();
    if (preUpdated || postUpdated || draggingBandIndex >= 0)
        repaint();
}

float SpectrumEQCanvas::freqToX(double freqHz) const noexcept
{
    const double clamped = std::clamp(freqHz, kMinFreq, kMaxFreq);
    const double norm = std::log(clamped / kMinFreq) / std::log(kMaxFreq / kMinFreq);
    return static_cast<float>(norm * static_cast<double>(getWidth()));
}

double SpectrumEQCanvas::xToFreq(float x) const noexcept
{
    const double norm = std::clamp(static_cast<double>(x) / std::max(1.0, static_cast<double>(getWidth())), 0.0, 1.0);
    return kMinFreq * std::pow(kMaxFreq / kMinFreq, norm);
}

float SpectrumEQCanvas::gainDbToY(double db) const noexcept
{
    const double clamped = std::clamp(db, kMinDb, kMaxDb);
    const double norm = (kMaxDb - clamped) / (kMaxDb - kMinDb);
    return static_cast<float>(norm * static_cast<double>(getHeight()));
}

double SpectrumEQCanvas::yToGainDb(float y) const noexcept
{
    const double norm = std::clamp(static_cast<double>(y) / std::max(1.0, static_cast<double>(getHeight())), 0.0, 1.0);
    return kMaxDb - norm * (kMaxDb - kMinDb);
}

float SpectrumEQCanvas::spectrumDbToY(float db) const noexcept
{
    constexpr float minSpecDb = -90.0f;
    constexpr float maxSpecDb = 6.0f;
    const float clamped = std::clamp(db, minSpecDb, maxSpecDb);
    const float norm = (maxSpecDb - clamped) / (maxSpecDb - minSpecDb);
    return norm * static_cast<float>(getHeight());
}

void SpectrumEQCanvas::resized()
{
    repaint();
}

void SpectrumEQCanvas::paint(juce::Graphics& g)
{
    // Recessed instrument display bezel (#16202A -> #11161D)
    g.fillAll(Palette::panelInset);
    auto screenBounds = getLocalBounds().reduced(3);
    g.setColour(Palette::readoutBg);
    g.fillRect(screenBounds);

    const bool pedagogyOn = processor.getAPVTS().getRawParameterValue("pedagogy_enabled")->load() > 0.5f;
    if (pedagogyOn)
        drawPedagogicalZones(g);

    drawGrid(g);

    const int analyzerMode = static_cast<int>(processor.getAPVTS().getRawParameterValue("analyzer_mode")->load());
    if (analyzerMode == 1 || analyzerMode == 3)
    {
        drawSpectrum(g, processor.getPreAnalyzer(),
                     Palette::textSecondary.withAlpha(0.55f),
                     Palette::textSecondary.withAlpha(0.10f), false);
    }
    if (analyzerMode == 2 || analyzerMode == 3)
    {
        drawSpectrum(g, processor.getPostAnalyzer(),
                     Palette::vuBgLight.withAlpha(0.82f),
                     Palette::vuBgShadow.withAlpha(0.16f), true);
    }

    if (pedagogyOn)
        drawInstrumentGuideMarkers(g);

    drawEQCurves(g);
    drawBandNodes(g);
    drawHoverReadout(g);

    // Subtle top-half display glass sheen
    auto glassArea = screenBounds.withHeight(screenBounds.getHeight() / 2).toFloat();
    juce::ColourGradient glassSheen(juce::Colours::white.withAlpha(0.055f), glassArea.getCentreX(), glassArea.getY(),
                                    juce::Colours::white.withAlpha(0.0f), glassArea.getCentreX(), glassArea.getBottom(), false);
    g.setGradientFill(glassSheen);
    g.fillRect(glassArea);

    // Recessed frame borders
    g.setColour(Palette::borderDivider);
    g.drawRect(screenBounds, 1);
    g.drawRect(getLocalBounds(), 1);
}

void SpectrumEQCanvas::drawPedagogicalZones(juce::Graphics& g)
{
    const auto lang = processor.getLanguage();
    const bool es = (lang == pedagogy::Language::ES);
    const float headerH = 22.0f;

    for (const auto& zone : pedagogy::PedagogicalDatabase::getFrequencyZones())
    {
        const float x1 = freqToX(zone.minHz);
        const float x2 = freqToX(zone.maxHz);
        const float w = x2 - x1;

        g.setColour(zone.colour.withAlpha(0.055f));
        g.fillRect(x1, 0.0f, w, static_cast<float>(getHeight()));

        g.setColour(zone.colour.withAlpha(0.24f));
        g.fillRect(x1, 0.0f, w, headerH);

        g.setColour(zone.colour.brighter(0.45f));
        g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
        const auto title = es ? zone.nameES : zone.nameEN;
        g.drawText(title, static_cast<int>(x1 + 4), 2, static_cast<int>(w - 8), static_cast<int>(headerH - 4),
                   juce::Justification::centred, true);
    }
}

void SpectrumEQCanvas::drawGrid(juce::Graphics& g)
{
    const float w = static_cast<float>(getWidth());
    const float h = static_cast<float>(getHeight());

    static constexpr std::array<double, 11> freqLines = {
        20, 30, 50, 100, 200, 500, 1000, 2000, 5000, 10000, 20000
    };

    g.setFont(juce::FontOptions(10.5f));
    for (double f : freqLines)
    {
        const float x = freqToX(f);
        g.setColour(Palette::gridLine);
        g.drawVerticalLine(static_cast<int>(x), 0.0f, h);

        juce::String label = (f >= 1000.0) ? (juce::String(f / 1000.0, 0) + "k") : juce::String(static_cast<int>(f));
        g.setColour(Palette::textSecondary.withAlpha(0.75f));
        g.drawText(label, static_cast<int>(x) + 3, static_cast<int>(h) - 18, 36, 14, juce::Justification::left);
    }

    static constexpr std::array<double, 7> dbLines = { -24, -18, -12, -6, 0, 6, 12, };
    for (double db : { -24.0, -18.0, -12.0, -6.0, 0.0, 6.0, 12.0, 18.0, 24.0 })
    {
        const float y = gainDbToY(db);
        g.setColour(db == 0.0 ? Palette::zeroDbLine : Palette::gridLine);
        g.drawHorizontalLine(static_cast<int>(y), 0.0f, w);

        if (db != 0.0)
        {
            g.setColour(Palette::textSecondary.withAlpha(0.65f));
            const juce::String dbStr = (db > 0 ? "+" : "") + juce::String(static_cast<int>(db)) + " dB";
            g.drawText(dbStr, 6, static_cast<int>(y) - 14, 48, 12, juce::Justification::left);
        }
    }
    juce::ignoreUnused(dbLines);
}

void SpectrumEQCanvas::drawInstrumentGuideMarkers(juce::Graphics& g)
{
    const int guideIdx = static_cast<int>(processor.getAPVTS().getRawParameterValue("instrument_guide")->load());
    const auto& guides = pedagogy::PedagogicalDatabase::getInstrumentGuides();
    if (guideIdx <= 0 || guideIdx >= static_cast<int>(guides.size()))
        return;

    const bool es = (processor.getLanguage() == pedagogy::Language::ES);
    const auto& guide = guides[static_cast<size_t>(guideIdx)];
    const float h = static_cast<float>(getHeight());

    for (const auto& m : guide.markers)
    {
        const float x = freqToX(m.freqHz);
        const float y = gainDbToY(m.suggestedGainDb);

        g.setColour(Palette::accentAmber.withAlpha(0.45f));
        const float dashLengths[2] = { 4.0f, 4.0f };
        g.drawDashedLine(juce::Line<float>(x, 24.0f, x, h - 20.0f), dashLengths, 2, 1.0f);

        g.setColour(Palette::accentAmber.withAlpha(0.85f));
        g.drawEllipse(x - 4.0f, y - 4.0f, 8.0f, 8.0f, 1.5f);

        const juce::String label = es ? m.labelES : m.labelEN;
        g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
        g.setColour(Palette::bgPanel.withAlpha(0.85f));
        g.fillRoundedRectangle(x + 6.0f, y - 10.0f, 118.0f, 18.0f, 3.0f);
        g.setColour(Palette::accentAmber);
        g.drawText(label, static_cast<int>(x + 9), static_cast<int>(y - 9), 112, 16, juce::Justification::left, true);
    }
}

void SpectrumEQCanvas::drawSpectrum(juce::Graphics& g, dsp::SpectrumAnalyzer& analyzer,
                                    juce::Colour strokeColour, juce::Colour fillColour, bool drawPeakHold)
{
    const int width = getWidth();
    const float height = static_cast<float>(getHeight());
    if (width <= 0)
        return;

    juce::Path specPath;
    juce::Path fillPath;
    juce::Path peakPath;

    const int step = 2;
    for (int px = 0; px <= width; px += step)
    {
        const double freq = xToFreq(static_cast<float>(px));
        const float db = analyzer.getMagnitudeDbAtFrequency(freq);
        const float y = spectrumDbToY(db);

        if (px == 0)
        {
            specPath.startNewSubPath(static_cast<float>(px), y);
            fillPath.startNewSubPath(static_cast<float>(px), height);
            fillPath.lineTo(static_cast<float>(px), y);
        }
        else
        {
            specPath.lineTo(static_cast<float>(px), y);
            fillPath.lineTo(static_cast<float>(px), y);
        }

        if (drawPeakHold)
        {
            const float peakDb = analyzer.getPeakHoldDbAtFrequency(freq);
            const float py = spectrumDbToY(peakDb);
            if (px == 0) peakPath.startNewSubPath(static_cast<float>(px), py);
            else         peakPath.lineTo(static_cast<float>(px), py);
        }
    }

    fillPath.lineTo(static_cast<float>(width), height);
    fillPath.closeSubPath();

    g.setColour(fillColour);
    g.fillPath(fillPath);

    g.setColour(strokeColour);
    g.strokePath(specPath, juce::PathStrokeType(1.4f));

    if (drawPeakHold)
    {
        g.setColour(strokeColour.withAlpha(0.35f));
        g.strokePath(peakPath, juce::PathStrokeType(1.0f));
    }
}

void SpectrumEQCanvas::drawEQCurves(juce::Graphics& g)
{
    const int width = getWidth();
    if (width <= 0)
        return;

    const float zeroY = gainDbToY(0.0);
    const auto& eq = processor.getEQProcessor();
    const int selectedBand = processor.getSelectedBand();

    // Draw individual band fills
    for (int b = 0; b < dsp::EQProcessor::kMaxBands; ++b)
    {
        const auto& bp = eq.getBandParameters(b);
        if (!bp.enabled || bp.bypassed)
            continue;

        const auto col = Palette::getBandColour(b);
        juce::Path bandFill;
        bandFill.startNewSubPath(0.0f, zeroY);

        for (int px = 0; px <= width; px += 3)
        {
            const double freq = xToFreq(static_cast<float>(px));
            const double magDb = eq.evaluateBandMagnitudeDb(b, freq);
            bandFill.lineTo(static_cast<float>(px), gainDbToY(magDb));
        }

        bandFill.lineTo(static_cast<float>(width), zeroY);
        bandFill.closeSubPath();

        const float alpha = (b == selectedBand) ? 0.22f : 0.08f;
        g.setColour(col.withAlpha(alpha));
        g.fillPath(bandFill);

        if (b == selectedBand)
        {
            juce::Path bandStroke;
            for (int px = 0; px <= width; px += 3)
            {
                const double freq = xToFreq(static_cast<float>(px));
                const float y = gainDbToY(eq.evaluateBandMagnitudeDb(b, freq));
                if (px == 0) bandStroke.startNewSubPath(0.0f, y);
                else         bandStroke.lineTo(static_cast<float>(px), y);
            }
            g.setColour(col.withAlpha(0.85f));
            g.strokePath(bandStroke, juce::PathStrokeType(1.5f));
        }
    }

    // Draw combined total EQ curve
    juce::Path totalPath;
    for (int px = 0; px <= width; px += 2)
    {
        const double freq = xToFreq(static_cast<float>(px));
        const double totalDb = eq.evaluateTotalMagnitudeDb(freq);
        const float y = gainDbToY(totalDb);
        if (px == 0) totalPath.startNewSubPath(static_cast<float>(px), y);
        else         totalPath.lineTo(static_cast<float>(px), y);
    }

    const bool globalBypass = processor.getAPVTS().getRawParameterValue("global_bypass")->load() > 0.5f;
    g.setColour(globalBypass ? Palette::textSecondary : Palette::accentOrange);
    g.strokePath(totalPath, juce::PathStrokeType(2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void SpectrumEQCanvas::drawBandNodes(juce::Graphics& g)
{
    const auto& eq = processor.getEQProcessor();
    const int selectedBand = processor.getSelectedBand();

    for (int b = 0; b < dsp::EQProcessor::kMaxBands; ++b)
    {
        const auto& bp = eq.getBandParameters(b);
        if (!bp.enabled)
            continue;

        const float x = freqToX(bp.freqHz);
        const double nodeDb = (bp.type == dsp::FilterType::LowCut || bp.type == dsp::FilterType::HighCut
                            || bp.type == dsp::FilterType::Notch || bp.type == dsp::FilterType::BandPass)
                            ? 0.0 : bp.gainDb;
        const float y = gainDbToY(nodeDb);

        const auto col = bp.bypassed ? Palette::textSecondary : Palette::getBandColour(b);
        const bool isSelected = (b == selectedBand);
        const bool isHovered = (b == hoveredBandIndex);
        const float r = isSelected ? 9.5f : (isHovered ? 8.5f : 7.0f);

        if (isSelected)
        {
            g.setColour(col.withAlpha(0.28f));
            g.fillEllipse(x - (r + 5.0f), y - (r + 5.0f), (r + 5.0f) * 2.0f, (r + 5.0f) * 2.0f);
        }

        g.setColour(Palette::bgDark);
        g.fillEllipse(x - r, y - r, r * 2.0f, r * 2.0f);

        g.setColour(col);
        g.drawEllipse(x - r, y - r, r * 2.0f, r * 2.0f, isSelected ? 2.5f : 2.0f);

        if (bp.solo)
        {
            g.setColour(Palette::accentEmerald);
            g.drawEllipse(x - (r + 3.0f), y - (r + 3.0f), (r + 3.0f) * 2.0f, (r + 3.0f) * 2.0f, 1.5f);
        }

        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.setColour(Palette::textPrimary);
        g.drawText(juce::String(b + 1), static_cast<int>(x - r), static_cast<int>(y - r),
                   static_cast<int>(r * 2.0f), static_cast<int>(r * 2.0f), juce::Justification::centred);
    }
}

void SpectrumEQCanvas::drawHoverReadout(juce::Graphics& g)
{
    if (!isHoveringCanvas || hoveredFreqHz <= 0.0)
        return;

    const double hoverDb = yToGainDb(hoverPos.y);
    const std::string note = pedagogy::PedagogicalDatabase::frequencyToNoteName(hoveredFreqHz);
    const juce::String freqStr = (hoveredFreqHz >= 1000.0)
        ? (juce::String(hoveredFreqHz / 1000.0, 2) + " kHz")
        : (juce::String(hoveredFreqHz, 1) + " Hz");

    const juce::String text = freqStr + juce::String::fromUTF8("  ·  ") + juce::String(note) + juce::String::fromUTF8("  ·  ")
        + (hoverDb >= 0 ? "+" : "") + juce::String(hoverDb, 1) + " dB";

    const int boxW = 215;
    const int boxH = 22;
    const int bx = getWidth() - boxW - 10;
    const int by = 28;

    g.setColour(Palette::bgPanel.withAlpha(0.92f));
    g.fillRoundedRectangle(static_cast<float>(bx), static_cast<float>(by), static_cast<float>(boxW), static_cast<float>(boxH), 4.0f);
    g.setColour(Palette::border);
    g.drawRoundedRectangle(static_cast<float>(bx), static_cast<float>(by), static_cast<float>(boxW), static_cast<float>(boxH), 4.0f, 1.0f);
    g.setColour(Palette::textPrimary);
    g.setFont(Fonts::interSemiBold(11.0f));
    g.drawText(text, bx + 6, by, boxW - 12, boxH, juce::Justification::centred);
}

int SpectrumEQCanvas::hitTestBandNode(juce::Point<float> pos) const noexcept
{
    const auto& eq = processor.getEQProcessor();
    int bestBand = -1;
    float bestDist = 16.0f;

    for (int b = 0; b < dsp::EQProcessor::kMaxBands; ++b)
    {
        const auto& bp = eq.getBandParameters(b);
        if (!bp.enabled)
            continue;

        const float nx = freqToX(bp.freqHz);
        const double nodeDb = (bp.type == dsp::FilterType::LowCut || bp.type == dsp::FilterType::HighCut
                            || bp.type == dsp::FilterType::Notch || bp.type == dsp::FilterType::BandPass)
                            ? 0.0 : bp.gainDb;
        const float ny = gainDbToY(nodeDb);
        const float dist = pos.getDistanceFrom(juce::Point<float>(nx, ny));
        if (dist < bestDist)
        {
            bestDist = dist;
            bestBand = b;
        }
    }
    return bestBand;
}

void SpectrumEQCanvas::createBandAt(double freqHz, double gainDb, dsp::FilterType type, double q)
{
    const int freeIdx = processor.findFirstFreeBand();
    if (freeIdx < 0)
        return;

    auto& apvts = processor.getAPVTS();
    processor.getUndoManager().beginNewTransaction("Create EQ Band");

    auto setParam = [&](const juce::String& suffix, float value)
    {
        if (auto* p = apvts.getParameter(OpenProEQAudioProcessor::bandParamId(freeIdx, suffix)))
            p->setValueNotifyingHost(p->convertTo0to1(value));
    };

    setParam("enabled", 1.0f);
    setParam("bypass", 0.0f);
    setParam("solo", 0.0f);
    setParam("type", static_cast<float>(static_cast<int>(type)));
    setParam("slope", 1.0f);
    setParam("stereo", 0.0f);
    setParam("freq", static_cast<float>(std::clamp(freqHz, 10.0, 25000.0)));
    setParam("gain", static_cast<float>(std::clamp(gainDb, -30.0, 30.0)));
    setParam("q", static_cast<float>(std::clamp(q, 0.025, 40.0)));

    processor.setSelectedBand(freeIdx);
    if (onBandSelected)
        onBandSelected(freeIdx);
    repaint();
}

void SpectrumEQCanvas::mouseDown(const juce::MouseEvent& e)
{
    const int hit = hitTestBandNode(e.position);
    if (hit >= 0)
    {
        processor.setSelectedBand(hit);
        if (onBandSelected)
            onBandSelected(hit);

        if (e.mods.isPopupMenu())
        {
            showBandContextMenu(hit, e.getScreenPosition());
            return;
        }

        processor.getUndoManager().beginNewTransaction("Move EQ Band");
        draggingBandIndex = hit;
        repaint();
    }
}

void SpectrumEQCanvas::mouseDrag(const juce::MouseEvent& e)
{
    if (draggingBandIndex < 0)
        return;

    const double newFreq = xToFreq(e.position.x);
    const double newGain = yToGainDb(e.position.y);

    auto& apvts = processor.getAPVTS();
    if (auto* pf = apvts.getParameter(OpenProEQAudioProcessor::bandParamId(draggingBandIndex, "freq")))
        pf->setValueNotifyingHost(pf->convertTo0to1(static_cast<float>(newFreq)));
    if (auto* pg = apvts.getParameter(OpenProEQAudioProcessor::bandParamId(draggingBandIndex, "gain")))
        pg->setValueNotifyingHost(pg->convertTo0to1(static_cast<float>(newGain)));

    if (onHoverFrequencyChanged)
        onHoverFrequencyChanged(newFreq);
    repaint();
}

void SpectrumEQCanvas::mouseUp(const juce::MouseEvent&)
{
    draggingBandIndex = -1;
}

void SpectrumEQCanvas::mouseDoubleClick(const juce::MouseEvent& e)
{
    const int hit = hitTestBandNode(e.position);
    if (hit >= 0)
    {
        processor.resetBand(hit);
        if (onBandSelected)
            onBandSelected(-1);
        repaint();
        return;
    }

    const double freq = xToFreq(e.position.x);
    const double gain = yToGainDb(e.position.y);
    dsp::FilterType defaultType = dsp::FilterType::Bell;
    double defaultGain = gain;
    if (freq < 45.0 && gain < -8.0)
    {
        defaultType = dsp::FilterType::LowCut;
        defaultGain = 0.0;
    }
    else if (freq > 14000.0 && gain < -8.0)
    {
        defaultType = dsp::FilterType::HighCut;
        defaultGain = 0.0;
    }
    createBandAt(freq, defaultGain, defaultType, 1.0);
}

void SpectrumEQCanvas::mouseMove(const juce::MouseEvent& e)
{
    isHoveringCanvas = true;
    hoverPos = e.position;
    hoveredFreqHz = xToFreq(e.position.x);
    hoveredBandIndex = hitTestBandNode(e.position);
    if (onHoverFrequencyChanged)
        onHoverFrequencyChanged(hoveredFreqHz);
    repaint();
}

void SpectrumEQCanvas::mouseExit(const juce::MouseEvent&)
{
    isHoveringCanvas = false;
    hoveredBandIndex = -1;
    repaint();
}

void SpectrumEQCanvas::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    int targetBand = hitTestBandNode(e.position);
    if (targetBand < 0)
        targetBand = processor.getSelectedBand();
    if (targetBand < 0)
        return;

    auto& apvts = processor.getAPVTS();
    if (auto* pq = apvts.getParameter(OpenProEQAudioProcessor::bandParamId(targetBand, "q")))
    {
        const float currentQ = apvts.getRawParameterValue(OpenProEQAudioProcessor::bandParamId(targetBand, "q"))->load();
        const float factor = (wheel.deltaY > 0) ? 1.15f : (1.0f / 1.15f);
        const float nextQ = std::clamp(currentQ * factor, 0.025f, 40.0f);
        pq->setValueNotifyingHost(pq->convertTo0to1(nextQ));
        repaint();
    }
}

void SpectrumEQCanvas::showBandContextMenu(int bandIndex, juce::Point<int> screenPos)
{
    const auto& bp = processor.getEQProcessor().getBandParameters(bandIndex);
    const bool es = (processor.getLanguage() == pedagogy::Language::ES);

    juce::PopupMenu menu;
    juce::PopupMenu typeMenu;
    const juce::StringArray types { "Bell", "Low Shelf", "High Shelf", "Low Cut", "High Cut", "Notch", "Band Pass", "Tilt Shelf", "Flat Tilt" };
    for (int i = 0; i < types.size(); ++i)
        typeMenu.addItem(100 + i, types[i], true, static_cast<int>(bp.type) == i);
    menu.addSubMenu(es ? "Tipo de Filtro" : "Filter Type", typeMenu);

    juce::PopupMenu slopeMenu;
    const juce::StringArray slopes { "6 dB/oct", "12 dB/oct", "18 dB/oct", "24 dB/oct", "36 dB/oct", "48 dB/oct" };
    for (int i = 0; i < slopes.size(); ++i)
        slopeMenu.addItem(200 + i, slopes[i], true, static_cast<int>(bp.slope) == i);
    menu.addSubMenu(es ? "Pendiente (Slope)" : "Slope", slopeMenu);

    juce::PopupMenu stereoMenu;
    const juce::StringArray stereos { "Stereo", "Left", "Right", "Mid", "Side" };
    for (int i = 0; i < stereos.size(); ++i)
        stereoMenu.addItem(300 + i, stereos[i], true, static_cast<int>(bp.stereo) == i);
    menu.addSubMenu(juce::String::fromUTF8(es ? "Posición Estéreo" : "Stereo Placement"), stereoMenu);

    menu.addSeparator();
    menu.addItem(401, es ? "Solo Banda" : "Solo Band", true, bp.solo);
    menu.addItem(402, es ? "Bypass Banda" : "Bypass Band", true, bp.bypassed);
    menu.addItem(403, es ? "Eliminar Banda" : "Delete Band");

    menu.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea({ screenPos.x, screenPos.y, 1, 1 }),
        [this, bandIndex, bp](int result)
        {
            if (result == 0) return;
            auto& apvts = processor.getAPVTS();
            auto setP = [&](const juce::String& suffix, float v)
            {
                if (auto* p = apvts.getParameter(OpenProEQAudioProcessor::bandParamId(bandIndex, suffix)))
                    p->setValueNotifyingHost(p->convertTo0to1(v));
            };

            if (result >= 100 && result < 120) setP("type", static_cast<float>(result - 100));
            else if (result >= 200 && result < 220) setP("slope", static_cast<float>(result - 200));
            else if (result >= 300 && result < 320) setP("stereo", static_cast<float>(result - 300));
            else if (result == 401) setP("solo", bp.solo ? 0.0f : 1.0f);
            else if (result == 402) setP("bypass", bp.bypassed ? 0.0f : 1.0f);
            else if (result == 403)
            {
                processor.resetBand(bandIndex);
                if (onBandSelected) onBandSelected(-1);
            }
            repaint();
        });
}

} // namespace openproeq::ui
