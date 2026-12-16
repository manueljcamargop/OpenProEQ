#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../PluginProcessor.h"
#include <functional>

namespace openproeq::ui
{

class TopToolbar : public juce::Component
{
public:
    explicit TopToolbar(OpenProEQAudioProcessor& processor);
    ~TopToolbar() override = default;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseUp(const juce::MouseEvent& event) override;
    void updateLanguageTexts();

    std::function<void()> onLayoutChanged;
    std::function<void()> onCreditsRequested;

private:
    OpenProEQAudioProcessor& processor;

    juce::Rectangle<int> brandHitArea;
    juce::Rectangle<int> plaqueBounds;
    juce::Rectangle<int> logoBounds;
    juce::Point<float> pilotLedCentre;
    juce::Label titleLabel;
    juce::Label authorLabel;
    juce::TextButton undoBtn { "Undo" };
    juce::TextButton redoBtn { "Redo" };
    juce::TextButton abBtn { "A / B" };
    juce::TextButton copyAbBtn { "A>B" };
    juce::TextButton resetBtn { "Reset" };

    juce::Label aaLabel { {}, "AA:" };
    juce::ComboBox oversamplingBox;
    juce::ComboBox analyzerBox;
    juce::TextButton freezeBtn { "Freeze" };

    juce::TextButton autoGainBtn { "Auto" };
    juce::TextButton phaseBtn { juce::String::fromUTF8("Ø") };
    juce::TextButton bypassBtn { "Bypass" };

    juce::Slider outputGainSlider;
    juce::Label outputGainLabel { {}, "Out" };

    juce::TextButton pedagogyBtn { "Learn" };
    juce::TextButton creditsBtn { "Credits" };
    juce::ComboBox languageBox;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> osAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> analyzerAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> freezeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> autoGainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> phaseAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> outGainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> pedagogyAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> languageAttachment;
};

} // namespace openproeq::ui
