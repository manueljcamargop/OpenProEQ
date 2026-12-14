#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <array>

namespace openproeq::ui
{

struct Palette
{
    static inline const juce::Colour bgDark        { 0xFF0D1017 };
    static inline const juce::Colour bgPanel       { 0xFF151A24 };
    static inline const juce::Colour bgWidget      { 0xFF1D2432 };
    static inline const juce::Colour border        { 0xFF2B3548 };
    static inline const juce::Colour textPrimary   { 0xFFF1F5F9 };
    static inline const juce::Colour textSecondary { 0xFF94A3B8 };
    static inline const juce::Colour accentCyan    { 0xFF38BDF8 };
    static inline const juce::Colour accentAmber   { 0xFFFBBF24 };
    static inline const juce::Colour accentEmerald { 0xFF34D399 };
    static inline const juce::Colour accentRose    { 0xFFFB7185 };
    static inline const juce::Colour gridLine      { 0xFF1F2737 };
    static inline const juce::Colour zeroDbLine    { 0xFF374357 };

    static juce::Colour getBandColour(int bandIndex) noexcept
    {
        static constexpr std::array<juce::uint32, 8> colours = {
            0xFF38BDF8, // Cyan
            0xFFFBBF24, // Amber
            0xFF34D399, // Emerald
            0xFFF472B6, // Pink
            0xFFA78BFA, // Violet
            0xFFFB923C, // Orange
            0xFF2DD4BF, // Teal
            0xFF60A5FA  // Blue
        };
        return juce::Colour(colours[static_cast<size_t>(bandIndex % 8)]);
    }
};

class OpenProEQLookAndFeel : public juce::LookAndFeel_V4
{
public:
    OpenProEQLookAndFeel();

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider& slider) override;

    void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override;

    void drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH,
                      juce::ComboBox& box) override;
};

} // namespace openproeq::ui
