#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../PluginProcessor.h"

namespace openproeq::ui
{

class CreditsOverlay : public juce::Component
{
public:
    explicit CreditsOverlay(OpenProEQAudioProcessor& processor);
    ~CreditsOverlay() override = default;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseUp(const juce::MouseEvent& event) override;
    bool keyPressed(const juce::KeyPress& key) override;

    void refreshLanguage();

private:
    juce::Rectangle<int> getCardBounds() const noexcept;

    OpenProEQAudioProcessor& processor;
    juce::Image logoImage;
    juce::TextButton closeBtn { "Cerrar" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CreditsOverlay)
};

} // namespace openproeq::ui
