#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <array>

namespace openproeq::ui
{

struct Palette
{
    // Don - Key Audio — Classic Rack Hardware Palette
    static inline const juce::Colour bgCanvas            { 0xFF121212 }; // --bg-canvas
    static inline const juce::Colour chassisPrimary      { 0xFF3B5D7A }; // --chassis-primary (Azul Pultec Clásico)
    static inline const juce::Colour chassisHighlight    { 0xFF4D7496 }; // --chassis-highlight
    static inline const juce::Colour chassisDarkEdge     { 0xFF1E3244 }; // --chassis-dark-edge
    static inline const juce::Colour panelInset          { 0xFF16202A }; // --panel-inset

    static inline const juce::Colour knobBody            { 0xFF1A1A1A }; // --knob-body
    static inline const juce::Colour knobCap             { 0xFF262626 }; // --knob-cap
    static inline const juce::Colour knobIndicatorMain   { 0xFFE8ECF0 }; // --knob-indicator-main
    static inline const juce::Colour knobIndicatorAccent { 0xFFE07A3F }; // --knob-indicator-accent
    static inline const juce::Colour buttonSurface       { 0xFF23272E }; // --button-surface
    static inline const juce::Colour readoutBg           { 0xFF11161D }; // --readout-bg

    static inline const juce::Colour vuBgLight           { 0xFFF2C572 }; // --vu-bg-light
    static inline const juce::Colour vuBgShadow          { 0xFFC9963E }; // --vu-bg-shadow
    static inline const juce::Colour vuNeedle            { 0xFF1C1C1C }; // --vu-needle
    static inline const juce::Colour vuDanger            { 0xFFD93829 }; // --vu-danger
    static inline const juce::Colour ledPowerOn          { 0xFFFF4D36 }; // --led-power-on

    static inline const juce::Colour textPrimary         { 0xFFE8ECF0 }; // --text-primary
    static inline const juce::Colour textSecondary       { 0xFFB0BECA }; // --text-secondary
    static inline const juce::Colour borderDivider       { 0x735C7D99 }; // rgba(92, 125, 153, 0.45)

    // Semantic aliases & display curves
    static inline const juce::Colour bgDark              { 0xFF11161D };
    static inline const juce::Colour bgPanel             { 0xFF16202A };
    static inline const juce::Colour bgWidget            { 0xFF23272E };
    static inline const juce::Colour border              { 0x735C7D99 };
    static inline const juce::Colour gridLine            { 0xFF1F2A36 };
    static inline const juce::Colour zeroDbLine          { 0xFF3E566B };
    static inline const juce::Colour accentOrange        { 0xFFE07A3F };
    static inline const juce::Colour accentAmber         { 0xFFF2C572 };
    static inline const juce::Colour accentCyan          { 0xFFE8ECF0 };
    static inline const juce::Colour accentEmerald       { 0xFFF2C572 };
    static inline const juce::Colour accentRose          { 0xFFFF4D36 };

    static juce::Colour getBandColour(int bandIndex) noexcept
    {
        static constexpr std::array<juce::uint32, 8> colours = {
            0xFFE07A3F, // Copper Orange
            0xFFF2C572, // Warm VU Gold
            0xFF7CC4FA, // Steel Sky Blue
            0xFFE8ECF0, // Brushed Silver
            0xFF6EE7B7, // Mint
            0xFFFB7185, // Coral
            0xFFC4B5FD, // Lavender
            0xFFFBBF24  // Amber
        };
        return juce::Colour(colours[static_cast<size_t>(bandIndex % 8)]);
    }
};

struct Fonts
{
    static juce::Font montserratBold(float height, float extraKerning = 0.0f);
    static juce::Font interRegular(float height, float extraKerning = 0.0f);
    static juce::Font interSemiBold(float height, float extraKerning = 0.0f);
};

namespace HardwareArt
{
    void drawRackChassis(juce::Graphics& g, juce::Rectangle<int> bounds);
    void drawRackScrew(juce::Graphics& g, float cx, float cy, float radius, float slotAngleRadians);
    void drawDonKeyLogoWings(juce::Graphics& g, juce::Rectangle<float> bounds);
    void drawPilotLed(juce::Graphics& g, float cx, float cy, float radius, bool isOn);
    void drawLedVuMeter(juce::Graphics& g, juce::Rectangle<float> bounds,
                        float leftDb, float rightDb,
                        float peakLeftDb, float peakRightDb,
                        const juce::String& label);
} // namespace HardwareArt

class OpenProEQLookAndFeel : public juce::LookAndFeel_V4
{
public:
    OpenProEQLookAndFeel();

    juce::Typeface::Ptr getTypefaceForFont(const juce::Font& font) override;
    juce::Font getTextButtonFont(juce::TextButton&, int buttonHeight) override;
    juce::Font getComboBoxFont(juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    juce::Font getLabelFont(juce::Label&) override;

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

private:
    juce::Typeface::Ptr montserratBoldTypeface;
    juce::Typeface::Ptr interRegularTypeface;
    juce::Typeface::Ptr interSemiBoldTypeface;
};

} // namespace openproeq::ui
