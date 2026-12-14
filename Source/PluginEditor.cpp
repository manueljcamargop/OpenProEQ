#include "PluginEditor.h"

namespace openproeq
{

OpenProEQAudioProcessorEditor::OpenProEQAudioProcessorEditor(OpenProEQAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor(p),
      topToolbar(p),
      spectrumCanvas(p),
      bandControlsBar(p),
      pedagogicalPanel(p)
{
    setLookAndFeel(&lookAndFeel);

    addAndMakeVisible(topToolbar);
    addAndMakeVisible(spectrumCanvas);
    addAndMakeVisible(bandControlsBar);
    addAndMakeVisible(pedagogicalPanel);

    spectrumCanvas.onBandSelected = [this](int bandIdx)
    {
        bandControlsBar.setSelectedBand(bandIdx);
        pedagogicalPanel.repaint();
    };

    spectrumCanvas.onHoverFrequencyChanged = [this](double freqHz)
    {
        pedagogicalPanel.setFocusFrequency(freqHz);
    };

    bandControlsBar.onBandModified = [this]()
    {
        spectrumCanvas.repaint();
        pedagogicalPanel.repaint();
    };

    pedagogicalPanel.onApplyGuideRequested = [this]()
    {
        bandControlsBar.setSelectedBand(audioProcessor.getSelectedBand());
        spectrumCanvas.repaint();
    };

    topToolbar.onLayoutChanged = [this]()
    {
        topToolbar.updateLanguageTexts();
        bandControlsBar.updateLanguageTexts();
        pedagogicalPanel.updateLanguageTexts();
        resized();
        repaint();
    };

    setResizable(true, true);
    setResizeLimits(920, 560, 1920, 1200);
    setSize(1240, 720);
}

OpenProEQAudioProcessorEditor::~OpenProEQAudioProcessorEditor()
{
    setLookAndFeel(nullptr);
}

void OpenProEQAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(ui::Palette::bgDark);
}

void OpenProEQAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();
    topToolbar.setBounds(area.removeFromTop(44));
    bandControlsBar.setBounds(area.removeFromBottom(82));

    const bool pedagogyOn = audioProcessor.getAPVTS().getRawParameterValue("pedagogy_enabled")->load() > 0.5f;
    pedagogicalPanel.setVisible(pedagogyOn);
    if (pedagogyOn)
        pedagogicalPanel.setBounds(area.removeFromRight(300));

    spectrumCanvas.setBounds(area);
}

} // namespace openproeq
