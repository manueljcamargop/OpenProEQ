#include "OpenProEQLookAndFeel.h"
#include "BinaryData.h"
#include <cmath>

namespace openproeq::ui
{

namespace
{
juce::Typeface::Ptr getMontserratBoldTypeface()
{
    static auto tf = juce::Typeface::createSystemTypefaceFor(
        BinaryData::MontserratBold_ttf, BinaryData::MontserratBold_ttfSize);
    return tf;
}

juce::Typeface::Ptr getInterRegularTypeface()
{
    static auto tf = juce::Typeface::createSystemTypefaceFor(
        BinaryData::InterRegular_ttf, BinaryData::InterRegular_ttfSize);
    return tf;
}

juce::Typeface::Ptr getInterSemiBoldTypeface()
{
    static auto tf = juce::Typeface::createSystemTypefaceFor(
        BinaryData::InterSemiBold_ttf, BinaryData::InterSemiBold_ttfSize);
    return tf;
}
} // namespace

juce::Font Fonts::montserratBold(float height, float extraKerning)
{
    return juce::Font(juce::FontOptions(getMontserratBoldTypeface()).withHeight(height))
        .withExtraKerningFactor(extraKerning);
}

juce::Font Fonts::interRegular(float height, float extraKerning)
{
    return juce::Font(juce::FontOptions(getInterRegularTypeface()).withHeight(height))
        .withExtraKerningFactor(extraKerning);
}

juce::Font Fonts::interSemiBold(float height, float extraKerning)
{
    return juce::Font(juce::FontOptions(getInterSemiBoldTypeface()).withHeight(height))
        .withExtraKerningFactor(extraKerning);
}

namespace HardwareArt
{

void drawRackScrew(juce::Graphics& g, float cx, float cy, float radius, float slotAngleRadians)
{
    // Recessed socket shadow
    g.setColour(Palette::bgCanvas.withAlpha(0.75f));
    g.fillEllipse(cx - radius - 1.2f, cy - radius - 0.8f, (radius + 1.2f) * 2.0f, (radius + 1.2f) * 2.0f);

    // Brushed metallic screw head
    juce::ColourGradient headGrad(Palette::textSecondary, cx - radius * 0.5f, cy - radius * 0.5f,
                                  Palette::chassisDarkEdge, cx + radius * 0.6f, cy + radius * 0.6f, true);
    headGrad.addColour(0.55, juce::Colour(0xFF5D6F80));
    g.setGradientFill(headGrad);
    g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

    g.setColour(Palette::textPrimary.withAlpha(0.30f));
    g.drawEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 0.8f);

    // Engraved Phillips / slotted cross
    const float halfLen = radius * 0.56f;
    const float dx1 = std::cos(slotAngleRadians) * halfLen;
    const float dy1 = std::sin(slotAngleRadians) * halfLen;
    const float dx2 = std::cos(slotAngleRadians + juce::MathConstants<float>::halfPi) * halfLen * 0.72f;
    const float dy2 = std::sin(slotAngleRadians + juce::MathConstants<float>::halfPi) * halfLen * 0.72f;

    g.setColour(Palette::bgCanvas.withAlpha(0.85f));
    g.drawLine(cx - dx1, cy - dy1, cx + dx1, cy + dy1, 1.5f);
    g.drawLine(cx - dx2, cy - dy2, cx + dx2, cy + dy2, 1.2f);
}

void drawRackChassis(juce::Graphics& g, juce::Rectangle<int> bounds)
{
    g.fillAll(Palette::bgCanvas);

    auto inner = bounds.reduced(1).toFloat();

    // Classic Pultec blue vertical metal gradient: #4D7496 -> #3B5D7A -> #1E3244
    juce::ColourGradient metalGrad(Palette::chassisHighlight, 0.0f, inner.getY(),
                                   Palette::chassisDarkEdge, 0.0f, inner.getBottom(), false);
    metalGrad.addColour(0.24, Palette::chassisPrimary);
    metalGrad.addColour(0.76, Palette::chassisPrimary.darker(0.16f));
    g.setGradientFill(metalGrad);
    g.fillRect(inner);

    // Subtle horizontal brushed-metal grain (white at ~3%)
    g.setColour(juce::Colours::white.withAlpha(0.03f));
    for (int y = static_cast<int>(inner.getY()) + 2; y < static_cast<int>(inner.getBottom()); y += 3)
        g.drawHorizontalLine(y, inner.getX(), inner.getRight());

    // Top illuminated bevel highlight & bottom dark edge vignette
    g.setColour(Palette::textPrimary.withAlpha(0.22f));
    g.drawHorizontalLine(static_cast<int>(inner.getY()), inner.getX(), inner.getRight());
    g.setColour(Palette::chassisDarkEdge.withAlpha(0.85f));
    g.fillRect(inner.getX(), inner.getBottom() - 3.0f, inner.getWidth(), 3.0f);

    // Fine perimeter frame
    g.setColour(Palette::borderDivider);
    g.drawRect(inner, 1.0f);

    // 4 corner rack screws
    const float r = 5.5f;
    const float pad = 11.0f;
    drawRackScrew(g, inner.getX() + pad, inner.getY() + pad, r, 0.45f);
    drawRackScrew(g, inner.getRight() - pad, inner.getY() + pad, r, 1.15f);
    drawRackScrew(g, inner.getX() + pad, inner.getBottom() - pad, r, 2.05f);
    drawRackScrew(g, inner.getRight() - pad, inner.getBottom() - pad, r, 0.80f);
}

void drawDonKeyLogoWings(juce::Graphics& g, juce::Rectangle<float> bounds)
{
    // 19 stylized vertical equalizer bars forming the Don - Key V-wings
    // Colors: #E07A3F (left) -> #F2C572 (center) -> #E8ECF0 (right)
    static constexpr int numBars = 19;
    static constexpr std::array<float, numBars> topNorm = {
        0.06f, 0.00f, 0.03f, 0.09f, 0.16f, 0.24f, 0.34f, 0.46f, 0.59f, 0.68f,
        0.59f, 0.46f, 0.34f, 0.24f, 0.16f, 0.09f, 0.03f, 0.00f, 0.06f
    };
    static constexpr std::array<float, numBars> botNorm = {
        0.34f, 0.46f, 0.56f, 0.66f, 0.78f, 0.90f, 0.96f, 0.98f, 0.98f, 0.98f,
        0.98f, 0.98f, 0.96f, 0.90f, 0.78f, 0.66f, 0.56f, 0.46f, 0.34f
    };

    const float sidePad = bounds.getWidth() * 0.04f;
    const float availW = bounds.getWidth() - sidePad * 2.0f;
    const float step = availW / static_cast<float>(numBars);
    const float barW = juce::jmax(1.2f, step * 0.56f);

    for (int i = 0; i < numBars; ++i)
    {
        const float t = static_cast<float>(i) / static_cast<float>(numBars - 1);
        juce::Colour barCol;
        if (t < 0.5f)
            barCol = Palette::knobIndicatorAccent.interpolatedWith(Palette::vuBgLight, t * 2.0f);
        else
            barCol = Palette::vuBgLight.interpolatedWith(Palette::textPrimary, (t - 0.5f) * 2.0f);

        const float bx = bounds.getX() + sidePad + static_cast<float>(i) * step + (step - barW) * 0.5f;
        const float by1 = bounds.getY() + topNorm[static_cast<size_t>(i)] * bounds.getHeight();
        const float by2 = bounds.getY() + botNorm[static_cast<size_t>(i)] * bounds.getHeight();
        const float bh = juce::jmax(2.0f, by2 - by1);

        g.setColour(barCol);
        g.fillRoundedRectangle(bx, by1, barW, bh, barW * 0.45f);
    }
}

void drawPilotLed(juce::Graphics& g, float cx, float cy, float radius, bool isOn)
{
    // Dark recessed bezel
    g.setColour(Palette::panelInset);
    g.fillEllipse(cx - radius - 2.0f, cy - radius - 2.0f, (radius + 2.0f) * 2.0f, (radius + 2.0f) * 2.0f);
    g.setColour(Palette::borderDivider);
    g.drawEllipse(cx - radius - 2.0f, cy - radius - 2.0f, (radius + 2.0f) * 2.0f, (radius + 2.0f) * 2.0f, 1.0f);

    if (isOn)
    {
        // Subtle radial glow
        const float glowR = radius * 2.5f;
        juce::ColourGradient glow(Palette::ledPowerOn.withAlpha(0.50f), cx, cy,
                                  Palette::ledPowerOn.withAlpha(0.0f), cx + glowR, cy, true);
        g.setGradientFill(glow);
        g.fillEllipse(cx - glowR, cy - glowR, glowR * 2.0f, glowR * 2.0f);

        g.setColour(Palette::ledPowerOn);
        g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

        // Specular jewel glint
        g.setColour(juce::Colour(0xFFFFEDE9).withAlpha(0.85f));
        g.fillEllipse(cx - radius * 0.45f, cy - radius * 0.50f, radius * 0.55f, radius * 0.45f);
    }
    else
    {
        g.setColour(juce::Colour(0xFF3A1A16));
        g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);
    }
}

void drawLedVuMeter(juce::Graphics& g, juce::Rectangle<float> bounds,
                    float leftDb, float rightDb,
                    float peakLeftDb, float peakRightDb,
                    const juce::String& label)
{
    // Recessed bezel #16202A with borderDivider
    g.setColour(Palette::panelInset);
    g.fillRoundedRectangle(bounds, 4.0f);
    g.setColour(Palette::borderDivider);
    g.drawRoundedRectangle(bounds, 4.0f, 1.0f);

    // Dark recessed LED bay (#11161D)
    auto bay = bounds.reduced(3.0f);
    g.setColour(Palette::readoutBg);
    g.fillRoundedRectangle(bay, 2.5f);

    auto inner = bay.reduced(4.0f, 3.0f);

    // Top row: engraved label + dB scale
    auto headerRow = inner.removeFromTop(11.0f);
    g.setColour(Palette::textSecondary);
    g.setFont(Fonts::interSemiBold(8.0f, 0.08f));
    g.drawText(label, headerRow.removeFromLeft(22.0f), juce::Justification::left);
    g.drawText("-24   -12   -6    0   +3", headerRow, juce::Justification::right);

    inner.removeFromTop(2.0f);

    // 14 segmented LEDs per channel (L / R)
    static constexpr int numSegs = 14;
    static constexpr std::array<float, numSegs> segThresholds = {
        -30.0f, -24.0f, -20.0f, -16.0f, -12.0f, -9.0f, -6.0f, -4.0f, -2.0f, -1.0f, 0.0f, 1.0f, 2.0f, 3.0f
    };

    auto drawChannelRow = [&](juce::Rectangle<float> row, const juce::String& chName, float db, float peakDb)
    {
        g.setColour(Palette::textSecondary.withAlpha(0.85f));
        g.setFont(Fonts::interSemiBold(8.0f));
        g.drawText(chName, row.removeFromLeft(11.0f), juce::Justification::centredLeft);
        row.removeFromLeft(2.0f);

        const float gap = 2.0f;
        const float segW = (row.getWidth() - gap * static_cast<float>(numSegs - 1)) / static_cast<float>(numSegs);
        const float segH = juce::jmin(9.0f, row.getHeight() - 2.0f);
        const float segY = row.getCentreY() - segH * 0.5f;

        int peakSeg = -1;
        for (int i = 0; i < numSegs; ++i)
        {
            if (peakDb >= segThresholds[static_cast<size_t>(i)])
                peakSeg = i;
        }

        for (int i = 0; i < numSegs; ++i)
        {
            const float thresh = segThresholds[static_cast<size_t>(i)];
            const bool isLit = (db >= thresh);
            const bool isPeakHold = (i == peakSeg && peakDb > -29.0f);

            juce::Colour activeCol = Palette::vuBgLight; // warm amber/gold (-30 .. -6 dB)
            if (i >= 10)
                activeCol = Palette::ledPowerOn;       // red danger peak (0 .. +3 dB)
            else if (i >= 7)
                activeCol = Palette::knobIndicatorAccent; // copper orange (-4 .. -1 dB)

            const float sx = row.getX() + static_cast<float>(i) * (segW + gap);
            const auto segRect = juce::Rectangle<float>(sx, segY, segW, segH);

            if (isLit || isPeakHold)
            {
                g.setColour(activeCol.withAlpha(0.26f));
                g.fillRoundedRectangle(segRect.expanded(1.0f, 1.0f), 1.5f);
                g.setColour(activeCol);
                g.fillRoundedRectangle(segRect, 1.2f);
            }
            else
            {
                g.setColour(activeCol.withAlpha(0.12f));
                g.fillRoundedRectangle(segRect, 1.2f);
            }
        }
    };

    const float rowH = inner.getHeight() * 0.5f;
    drawChannelRow(inner.removeFromTop(rowH), "L", leftDb, peakLeftDb);
    drawChannelRow(inner, "R", rightDb, peakRightDb);

    // Subtle top-half glass sheen
    auto glassRect = bay.withHeight(bay.getHeight() * 0.45f);
    juce::ColourGradient glassGrad(juce::Colours::white.withAlpha(0.08f), glassRect.getCentreX(), glassRect.getY(),
                                   juce::Colours::white.withAlpha(0.0f), glassRect.getCentreX(), glassRect.getBottom(), false);
    g.setGradientFill(glassGrad);
    g.fillRoundedRectangle(glassRect, 2.0f);

    g.setColour(Palette::borderDivider.withAlpha(0.6f));
    g.drawRoundedRectangle(bay, 2.5f, 0.8f);
}

} // namespace HardwareArt

OpenProEQLookAndFeel::OpenProEQLookAndFeel()
    : montserratBoldTypeface(getMontserratBoldTypeface()),
      interRegularTypeface(getInterRegularTypeface()),
      interSemiBoldTypeface(getInterSemiBoldTypeface())
{
    setDefaultSansSerifTypeface(interRegularTypeface);

    setColour(juce::ResizableWindow::backgroundColourId, Palette::chassisPrimary);
    setColour(juce::Label::textColourId, Palette::textPrimary);
    setColour(juce::TextButton::buttonColourId, Palette::buttonSurface);
    setColour(juce::TextButton::buttonOnColourId, Palette::buttonSurface);
    setColour(juce::TextButton::textColourOffId, Palette::textPrimary);
    setColour(juce::TextButton::textColourOnId, Palette::knobIndicatorAccent);
    setColour(juce::ComboBox::backgroundColourId, Palette::buttonSurface);
    setColour(juce::ComboBox::textColourId, Palette::textPrimary);
    setColour(juce::ComboBox::outlineColourId, Palette::borderDivider);
    setColour(juce::PopupMenu::backgroundColourId, Palette::panelInset);
    setColour(juce::PopupMenu::textColourId, Palette::textPrimary);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, Palette::chassisPrimary);
    setColour(juce::PopupMenu::highlightedTextColourId, Palette::textPrimary);
    setColour(juce::Slider::textBoxTextColourId, Palette::textPrimary);
    setColour(juce::Slider::textBoxBackgroundColourId, Palette::readoutBg);
    setColour(juce::Slider::textBoxOutlineColourId, Palette::borderDivider);
}

juce::Typeface::Ptr OpenProEQLookAndFeel::getTypefaceForFont(const juce::Font& font)
{
    if (font.getTypefaceName().containsIgnoreCase("Montserrat"))
        return montserratBoldTypeface;
    if (font.isBold())
        return interSemiBoldTypeface;
    return interRegularTypeface;
}

juce::Font OpenProEQLookAndFeel::getTextButtonFont(juce::TextButton&, int buttonHeight)
{
    return Fonts::interSemiBold(juce::jmin(11.5f, static_cast<float>(buttonHeight) * 0.50f));
}

juce::Font OpenProEQLookAndFeel::getComboBoxFont(juce::ComboBox& box)
{
    return Fonts::interSemiBold(juce::jmin(11.5f, static_cast<float>(box.getHeight()) * 0.52f));
}

juce::Font OpenProEQLookAndFeel::getPopupMenuFont()
{
    return Fonts::interRegular(13.0f);
}

juce::Font OpenProEQLookAndFeel::getLabelFont(juce::Label& label)
{
    return label.getFont();
}

void OpenProEQLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                            float sliderPos, float rotaryStartAngle,
                                            float rotaryEndAngle, juce::Slider& slider)
{
    const float minDim = static_cast<float>(juce::jmin(width, height));
    const float radius = minDim * 0.38f;
    const float centreX = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
    const float centreY = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    const bool isLarge = (radius >= 17.5f);

    // Scale tick marks: extremes #E07A3F, center 12 o'clock #F2C572, rest #E8ECF0
    const int numTicks = isLarge ? 11 : 7;
    const float tickInner = radius + 2.5f;
    const float tickOuter = radius + (isLarge ? 5.8f : 4.4f);
    for (int i = 0; i < numTicks; ++i)
    {
        const float t = static_cast<float>(i) / static_cast<float>(numTicks - 1);
        const float ta = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
        const float sinA = std::sin(ta);
        const float cosA = std::cos(ta);

        juce::Colour tickCol = Palette::knobIndicatorMain.withAlpha(0.75f);
        float thick = 1.1f;
        if (i == 0 || i == numTicks - 1)
        {
            tickCol = Palette::knobIndicatorAccent;
            thick = 1.5f;
        }
        else if (i == numTicks / 2)
        {
            tickCol = Palette::vuBgLight;
            thick = 1.6f;
        }

        g.setColour(tickCol);
        g.drawLine(centreX + sinA * tickInner, centreY - cosA * tickInner,
                   centreX + sinA * tickOuter, centreY - cosA * tickOuter, thick);
    }

    // Soft drop shadow on Pultec-blue chassis
    g.setColour(Palette::bgCanvas.withAlpha(0.55f));
    g.fillEllipse(centreX - radius + 1.5f, centreY - radius + 2.4f, radius * 2.0f, radius * 2.0f);

    // Fluted/ribbed black skirt (#1A1A1A)
    g.setColour(Palette::knobBody);
    g.fillEllipse(centreX - radius, centreY - radius, radius * 2.0f, radius * 2.0f);

    // Subtle radial flutes around skirt
    const int numFlutes = isLarge ? 18 : 12;
    const float capR = radius * 0.78f;
    for (int i = 0; i < numFlutes; ++i)
    {
        const float fa = angle + (static_cast<float>(i) / static_cast<float>(numFlutes)) * juce::MathConstants<float>::twoPi;
        const float sinF = std::sin(fa);
        const float cosF = std::cos(fa);
        g.setColour(juce::Colours::white.withAlpha(0.06f));
        g.drawLine(centreX + sinF * capR, centreY - cosF * capR,
                   centreX + sinF * (radius - 0.6f), centreY - cosF * (radius - 0.6f), 1.0f);
    }

    // Optional subtle band color bezel ring if slider specifies a band fill color
    const auto bandAccent = slider.findColour(juce::Slider::rotarySliderFillColourId);
    if (!bandAccent.isTransparent())
    {
        g.setColour(bandAccent.withAlpha(slider.isEnabled() ? 0.55f : 0.20f));
        g.drawEllipse(centreX - radius + 0.5f, centreY - radius + 0.5f, (radius - 0.5f) * 2.0f, (radius - 0.5f) * 2.0f, 1.2f);
    }

    // Satin dome cap (#262626) with subtle metallic top highlight
    juce::ColourGradient capGrad(Palette::knobCap.brighter(0.14f), centreX - capR * 0.4f, centreY - capR * 0.5f,
                                 Palette::knobBody, centreX + capR * 0.5f, centreY + capR * 0.6f, true);
    g.setGradientFill(capGrad);
    g.fillEllipse(centreX - capR, centreY - capR, capR * 2.0f, capR * 2.0f);

    g.setColour(juce::Colours::white.withAlpha(0.12f));
    g.drawEllipse(centreX - capR, centreY - capR, capR * 2.0f, capR * 2.0f, 0.9f);

    // Dark machined center insert on large knobs
    if (isLarge)
    {
        const float insertR = capR * 0.52f;
        g.setColour(juce::Colour(0xFF17191D));
        g.fillEllipse(centreX - insertR, centreY - insertR, insertR * 2.0f, insertR * 2.0f);
        g.setColour(Palette::borderDivider.withAlpha(0.45f));
        g.drawEllipse(centreX - insertR, centreY - insertR, insertR * 2.0f, insertR * 2.0f, 0.8f);
    }

    // Engraved pointer shadow + main pointer (#E8ECF0) + accent tip (#E07A3F)
    const float sinP = std::sin(angle);
    const float cosP = std::cos(angle);
    const float pStart = isLarge ? (capR * 0.24f) : (capR * 0.15f);
    const float pMid = capR * 0.72f;
    const float pEnd = capR * 0.96f;

    // Engraved shadow
    g.setColour(Palette::bgCanvas.withAlpha(0.85f));
    g.drawLine(centreX + sinP * pStart + 0.8f, centreY - cosP * pStart + 0.8f,
               centreX + sinP * pEnd + 0.8f, centreY - cosP * pEnd + 0.8f, 2.4f);

    // Main pointer body (#E8ECF0)
    g.setColour(slider.isEnabled() ? Palette::knobIndicatorMain : Palette::textSecondary.withAlpha(0.4f));
    g.drawLine(centreX + sinP * pStart, centreY - cosP * pStart,
               centreX + sinP * pMid, centreY - cosP * pMid, 2.1f);

    // Accent tip (#E07A3F)
    g.setColour(slider.isEnabled() ? Palette::knobIndicatorAccent : Palette::textSecondary.withAlpha(0.4f));
    g.drawLine(centreX + sinP * pMid, centreY - cosP * pMid,
               centreX + sinP * pEnd, centreY - cosP * pEnd, 2.2f);
}

void OpenProEQLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                                const juce::Colour& backgroundColour,
                                                bool shouldDrawButtonAsHighlighted,
                                                bool shouldDrawButtonAsDown)
{
    auto outer = button.getLocalBounds().toFloat().reduced(0.5f);

    // Recessed housing (#16202A)
    g.setColour(Palette::panelInset);
    g.fillRoundedRectangle(outer, 4.0f);

    auto body = outer.reduced(1.5f);
    auto baseColour = backgroundColour.isTransparent() ? Palette::buttonSurface : backgroundColour;
    if (button.getToggleState())
        baseColour = Palette::buttonSurface.darker(0.16f);

    if (shouldDrawButtonAsDown)
        baseColour = baseColour.darker(0.12f);
    else if (shouldDrawButtonAsHighlighted)
        baseColour = baseColour.brighter(0.08f);

    g.setColour(baseColour);
    g.fillRoundedRectangle(body, 3.0f);

    // Subtle top metallic bevel highlight
    g.setColour(juce::Colours::white.withAlpha(button.getToggleState() ? 0.04f : 0.09f));
    g.drawHorizontalLine(static_cast<int>(body.getY() + 1.0f), body.getX() + 2.0f, body.getRight() - 2.0f);

    g.setColour(Palette::borderDivider);
    g.drawRoundedRectangle(outer, 4.0f, 1.0f);

    // Integrated active LED bar on top/left keeping realistic dark hardware button
    if (button.getToggleState())
    {
        auto ledCol = button.findColour(juce::TextButton::textColourOnId);
        if (ledCol == Palette::textPrimary || ledCol.isTransparent())
            ledCol = Palette::knobIndicatorAccent;

        const float ledW = juce::jmin(16.0f, body.getWidth() * 0.42f);
        auto ledRect = juce::Rectangle<float>(body.getCentreX() - ledW * 0.5f, body.getY() + 1.5f, ledW, 2.5f);

        g.setColour(ledCol.withAlpha(0.32f));
        g.fillRoundedRectangle(ledRect.expanded(2.0f, 1.5f), 2.0f);

        g.setColour(ledCol);
        g.fillRoundedRectangle(ledRect, 1.2f);
    }
}

void OpenProEQLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool,
                                        int, int, int, int, juce::ComboBox& box)
{
    auto outer = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)).reduced(0.5f);

    // Recessed housing (#16202A)
    g.setColour(Palette::panelInset);
    g.fillRoundedRectangle(outer, 4.0f);

    auto body = outer.reduced(1.5f);
    g.setColour(box.findColour(juce::ComboBox::backgroundColourId));
    g.fillRoundedRectangle(body, 3.0f);

    g.setColour(juce::Colours::white.withAlpha(0.08f));
    g.drawHorizontalLine(static_cast<int>(body.getY() + 1.0f), body.getX() + 2.0f, body.getRight() - 2.0f);

    g.setColour(Palette::borderDivider);
    g.drawRoundedRectangle(outer, 4.0f, 1.0f);

    // Dropdown arrow
    juce::Path arrow;
    const float ax = static_cast<float>(width) - 13.0f;
    const float ay = static_cast<float>(height) * 0.5f - 2.0f;
    arrow.addTriangle(ax, ay, ax + 6.5f, ay, ax + 3.25f, ay + 4.0f);
    g.setColour(Palette::textSecondary);
    g.fillPath(arrow);
}

} // namespace openproeq::ui
