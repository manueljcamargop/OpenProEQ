#include "OpenProEQLookAndFeel.h"

namespace openproeq::ui
{

OpenProEQLookAndFeel::OpenProEQLookAndFeel()
{
    setColour(juce::ResizableWindow::backgroundColourId, Palette::bgDark);
    setColour(juce::Label::textColourId, Palette::textPrimary);
    setColour(juce::TextButton::buttonColourId, Palette::bgWidget);
    setColour(juce::TextButton::buttonOnColourId, Palette::accentCyan.withAlpha(0.28f));
    setColour(juce::TextButton::textColourOffId, Palette::textPrimary);
    setColour(juce::TextButton::textColourOnId, Palette::accentCyan);
    setColour(juce::ComboBox::backgroundColourId, Palette::bgWidget);
    setColour(juce::ComboBox::textColourId, Palette::textPrimary);
    setColour(juce::ComboBox::outlineColourId, Palette::border);
    setColour(juce::PopupMenu::backgroundColourId, Palette::bgPanel);
    setColour(juce::PopupMenu::textColourId, Palette::textPrimary);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, Palette::accentCyan.withAlpha(0.25f));
}

void OpenProEQLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                            float sliderPos, float rotaryStartAngle,
                                            float rotaryEndAngle, juce::Slider& slider)
{
    const float radius = static_cast<float>(juce::jmin(width, height)) * 0.42f;
    const float centreX = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
    const float centreY = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // Track arc
    juce::Path bgArc;
    bgArc.addCentredArc(centreX, centreY, radius, radius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(Palette::border);
    g.strokePath(bgArc, juce::PathStrokeType(2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Active value arc
    const auto accent = slider.findColour(juce::Slider::rotarySliderFillColourId);
    const auto fillColour = accent.isTransparent() ? Palette::accentCyan : accent;

    juce::Path valueArc;
    valueArc.addCentredArc(centreX, centreY, radius, radius, 0.0f, rotaryStartAngle, angle, true);
    g.setColour(slider.isEnabled() ? fillColour : Palette::textSecondary.withAlpha(0.4f));
    g.strokePath(valueArc, juce::PathStrokeType(2.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Inner knob body
    const float innerR = radius * 0.72f;
    g.setColour(Palette::bgWidget);
    g.fillEllipse(centreX - innerR, centreY - innerR, innerR * 2.0f, innerR * 2.0f);
    g.setColour(Palette::border);
    g.drawEllipse(centreX - innerR, centreY - innerR, innerR * 2.0f, innerR * 2.0f, 1.0f);

    // Pointer dot/line
    juce::Path pointer;
    const float pointerLength = innerR * 0.75f;
    pointer.addRoundedRectangle(-1.2f, -innerR + 2.0f, 2.4f, pointerLength * 0.55f, 1.0f);
    pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(centreX, centreY));
    g.setColour(Palette::textPrimary);
    g.fillPath(pointer);
}

void OpenProEQLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                                const juce::Colour& backgroundColour,
                                                bool shouldDrawButtonAsHighlighted,
                                                bool shouldDrawButtonAsDown)
{
    auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
    auto baseColour = backgroundColour;

    if (button.getToggleState())
        baseColour = button.findColour(juce::TextButton::buttonOnColourId);

    if (shouldDrawButtonAsDown)
        baseColour = baseColour.brighter(0.15f);
    else if (shouldDrawButtonAsHighlighted)
        baseColour = baseColour.brighter(0.08f);

    g.setColour(baseColour);
    g.fillRoundedRectangle(bounds, 5.0f);

    g.setColour(button.getToggleState() ? Palette::accentCyan.withAlpha(0.75f) : Palette::border);
    g.drawRoundedRectangle(bounds, 5.0f, 1.0f);
}

void OpenProEQLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool,
                                        int, int, int, int, juce::ComboBox& box)
{
    auto bounds = juce::Rectangle<float>(0, 0, static_cast<float>(width), static_cast<float>(height)).reduced(0.5f);
    g.setColour(box.findColour(juce::ComboBox::backgroundColourId));
    g.fillRoundedRectangle(bounds, 5.0f);
    g.setColour(Palette::border);
    g.drawRoundedRectangle(bounds, 5.0f, 1.0f);

    // Small dropdown arrow
    juce::Path arrow;
    const float ax = static_cast<float>(width) - 14.0f;
    const float ay = static_cast<float>(height) * 0.5f - 2.0f;
    arrow.addTriangle(ax, ay, ax + 7.0f, ay, ax + 3.5f, ay + 4.5f);
    g.setColour(Palette::textSecondary);
    g.fillPath(arrow);
}

} // namespace openproeq::ui
