#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "UI/OpenProEQLookAndFeel.h"
#include "UI/TopToolbar.h"
#include "UI/SpectrumEQCanvas.h"
#include "UI/BandControlsBar.h"
#include "UI/PedagogicalPanel.h"
#include "UI/CreditsOverlay.h"

namespace openproeq
{

class OpenProEQAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit OpenProEQAudioProcessorEditor(OpenProEQAudioProcessor&);
    ~OpenProEQAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    OpenProEQAudioProcessor& audioProcessor;
    ui::OpenProEQLookAndFeel lookAndFeel;

    ui::TopToolbar topToolbar;
    ui::SpectrumEQCanvas spectrumCanvas;
    ui::BandControlsBar bandControlsBar;
    ui::PedagogicalPanel pedagogicalPanel;
    ui::CreditsOverlay creditsOverlay;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OpenProEQAudioProcessorEditor)
};

} // namespace openproeq
