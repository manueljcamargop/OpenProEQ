#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../PluginProcessor.h"
#include <functional>

namespace openproeq::ui
{

class BandControlsBar : public juce::Component
{
public:
    explicit BandControlsBar(OpenProEQAudioProcessor& processor);
    ~BandControlsBar() override = default;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void setSelectedBand(int bandIndex);
    void updateLanguageTexts();

    std::function<void()> onBandModified;

private:
    void rebuildAttachments();

    OpenProEQAudioProcessor& processor;
    int currentBand = -1;

    juce::Label bandTitleLabel;
    juce::TextButton addBandBtn { "+ Add Band" };

    juce::ComboBox typeBox;
    juce::ComboBox slopeBox;
    juce::ComboBox stereoBox;

    juce::Slider freqSlider;
    juce::Slider gainSlider;
    juce::Slider qSlider;

    juce::Label freqLabel { {}, "Freq" };
    juce::Label gainLabel { {}, "Gain" };
    juce::Label qLabel    { {}, "Q" };

    juce::TextButton soloBtn   { "Solo" };
    juce::TextButton bypassBtn { "Bypass" };
    juce::TextButton deleteBtn { "Delete" };

    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> typeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> slopeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> stereoAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> freqAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> gainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> qAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> soloAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;
};

} // namespace openproeq::ui
