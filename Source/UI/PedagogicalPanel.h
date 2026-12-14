#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../PluginProcessor.h"
#include <functional>

namespace openproeq::ui
{

class PedagogicalPanel : public juce::Component,
                         private juce::Timer
{
public:
    explicit PedagogicalPanel(OpenProEQAudioProcessor& processor);
    ~PedagogicalPanel() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void setFocusFrequency(double freqHz);
    void updateLanguageTexts();

    std::function<void()> onApplyGuideRequested;

private:
    void timerCallback() override;
    void applySelectedInstrumentGuide();

    OpenProEQAudioProcessor& processor;
    double focusFreqHz = 1000.0;

    juce::Label headerLabel;
    juce::Label guideLabel;
    juce::ComboBox guideBox;
    juce::TextButton applyGuideBtn;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> guideAttachment;
};

} // namespace openproeq::ui
