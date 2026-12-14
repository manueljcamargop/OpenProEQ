#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../PluginProcessor.h"
#include <functional>

namespace openproeq::ui
{

class SpectrumEQCanvas : public juce::Component,
                         private juce::Timer
{
public:
    explicit SpectrumEQCanvas(OpenProEQAudioProcessor& processor);
    ~SpectrumEQCanvas() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseDoubleClick(const juce::MouseEvent& e) override;
    void mouseMove(const juce::MouseEvent& e) override;
    void mouseExit(const juce::MouseEvent& e) override;
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;

    std::function<void(int)> onBandSelected;
    std::function<void(double)> onHoverFrequencyChanged;

    void createBandAt(double freqHz, double gainDb,
                      dsp::FilterType type = dsp::FilterType::Bell,
                      double q = 1.0);

private:
    void timerCallback() override;

    float freqToX(double freqHz) const noexcept;
    double xToFreq(float x) const noexcept;
    float gainDbToY(double db) const noexcept;
    double yToGainDb(float y) const noexcept;
    float spectrumDbToY(float db) const noexcept;

    int hitTestBandNode(juce::Point<float> pos) const noexcept;
    void showBandContextMenu(int bandIndex, juce::Point<int> screenPos);

    void drawGrid(juce::Graphics& g);
    void drawPedagogicalZones(juce::Graphics& g);
    void drawInstrumentGuideMarkers(juce::Graphics& g);
    void drawSpectrum(juce::Graphics& g, dsp::SpectrumAnalyzer& analyzer,
                      juce::Colour strokeColour, juce::Colour fillColour, bool drawPeakHold);
    void drawEQCurves(juce::Graphics& g);
    void drawBandNodes(juce::Graphics& g);
    void drawHoverReadout(juce::Graphics& g);

    OpenProEQAudioProcessor& processor;

    int draggingBandIndex = -1;
    int hoveredBandIndex = -1;
    bool isHoveringCanvas = false;
    juce::Point<float> hoverPos;
    double hoveredFreqHz = 0.0;

    static constexpr double kMinFreq = 20.0;
    static constexpr double kMaxFreq = 20000.0;
    static constexpr double kMinDb = -30.0;
    static constexpr double kMaxDb = 30.0;
};

} // namespace openproeq::ui
