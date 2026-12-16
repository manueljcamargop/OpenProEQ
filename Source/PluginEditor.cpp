#include "PluginEditor.h"

namespace openproeq
{

OpenProEQAudioProcessorEditor::OpenProEQAudioProcessorEditor(OpenProEQAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor(p),
      topToolbar(p),
      spectrumCanvas(p),
      bandControlsBar(p),
      pedagogicalPanel(p),
      creditsOverlay(p)
{
    setLookAndFeel(&lookAndFeel);

    addAndMakeVisible(topToolbar);
    addAndMakeVisible(spectrumCanvas);
    addAndMakeVisible(bandControlsBar);
    addAndMakeVisible(pedagogicalPanel);
    addChildComponent(creditsOverlay);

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
        creditsOverlay.refreshLanguage();
        resized();
        repaint();
    };

    topToolbar.onCreditsRequested = [this]()
    {
        creditsOverlay.refreshLanguage();
        creditsOverlay.setBounds(getLocalBounds());
        creditsOverlay.setVisible(true);
        creditsOverlay.toFront(true);
        creditsOverlay.grabKeyboardFocus();
    };

    setResizable(true, true);
    setResizeLimits(1108, 540, 1920, 1200);
    setSize(1120, 624);
}

OpenProEQAudioProcessorEditor::~OpenProEQAudioProcessorEditor()
{
    setLookAndFeel(nullptr);
}

void OpenProEQAudioProcessorEditor::paint(juce::Graphics& g)
{
    ui::HardwareArt::drawRackChassis(g, getLocalBounds());
}

void OpenProEQAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();
    topToolbar.setBounds(area.removeFromTop(52));
    bandControlsBar.setBounds(area.removeFromBottom(82));

    const bool pedagogyOn = audioProcessor.getAPVTS().getRawParameterValue("pedagogy_enabled")->load() > 0.5f;
    pedagogicalPanel.setVisible(pedagogyOn);
    if (pedagogyOn)
        pedagogicalPanel.setBounds(area.removeFromRight(276));

    spectrumCanvas.setBounds(area.reduced(8, 4));
    creditsOverlay.setBounds(getLocalBounds());
}

} // namespace openproeq
