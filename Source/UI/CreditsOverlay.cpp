#include "CreditsOverlay.h"
#include "OpenProEQLookAndFeel.h"

namespace openproeq::ui
{

CreditsOverlay::CreditsOverlay(OpenProEQAudioProcessor& proc)
    : processor(proc)
{
    closeBtn.setColour(juce::TextButton::textColourOffId, Palette::textPrimary);
    addAndMakeVisible(closeBtn);
    closeBtn.onClick = [this] { setVisible(false); };

    setWantsKeyboardFocus(true);
    refreshLanguage();
}

void CreditsOverlay::refreshLanguage()
{
    const bool es = (processor.getLanguage() == pedagogy::Language::ES);
    closeBtn.setButtonText(es ? "Cerrar" : "Close");
    repaint();
}

juce::Rectangle<int> CreditsOverlay::getCardBounds() const noexcept
{
    const int cardW = juce::jmin(460, getWidth() - 40);
    const int cardH = juce::jmin(430, getHeight() - 40);
    return getLocalBounds().withSizeKeepingCentre(cardW, cardH);
}

void CreditsOverlay::resized()
{
    auto card = getCardBounds().reduced(24, 20);
    closeBtn.setBounds(card.removeFromBottom(32).withSizeKeepingCentre(120, 30));
}

void CreditsOverlay::paint(juce::Graphics& g)
{
    g.fillAll(Palette::bgCanvas.withAlpha(0.82f));

    const auto card = getCardBounds();
    const auto cardF = card.toFloat();

    // Recessed hardware nameplate plaque: #16202A -> #11161D with borderDivider & #E07A3F -> #F2C572 fillet
    juce::ColourGradient plaqueGrad(Palette::panelInset, cardF.getX(), cardF.getY(),
                                    Palette::readoutBg, cardF.getX(), cardF.getBottom(), false);
    g.setGradientFill(plaqueGrad);
    g.fillRoundedRectangle(cardF, 6.0f);

    juce::ColourGradient filletGrad(Palette::knobIndicatorAccent, cardF.getX(), cardF.getY(),
                                    Palette::vuBgLight, cardF.getRight(), cardF.getY(), false);
    g.setGradientFill(filletGrad);
    g.fillRect(cardF.getX() + 8.0f, cardF.getY() + 2.0f, cardF.getWidth() - 16.0f, 2.0f);

    g.setColour(Palette::borderDivider);
    g.drawRoundedRectangle(cardF, 6.0f, 1.2f);

    // 4 mini corner screws on plaque
    const float sr = 4.0f;
    const float sp = 11.0f;
    HardwareArt::drawRackScrew(g, cardF.getX() + sp, cardF.getY() + sp, sr, 0.3f);
    HardwareArt::drawRackScrew(g, cardF.getRight() - sp, cardF.getY() + sp, sr, 1.2f);
    HardwareArt::drawRackScrew(g, cardF.getX() + sp, cardF.getBottom() - sp, sr, 2.1f);
    HardwareArt::drawRackScrew(g, cardF.getRight() - sp, cardF.getBottom() - sp, sr, 0.7f);

    auto area = card.reduced(28, 22);
    area.removeFromBottom(40); // reserve space for closeBtn

    // Don - Key AUDIO wing logo (#E07A3F, #F2C572, #E8ECF0)
    auto logoBounds = area.removeFromTop(92).withSizeKeepingCentre(104, 86);
    HardwareArt::drawDonKeyLogoWings(g, logoBounds.toFloat());

    g.setColour(Palette::vuBgLight);
    g.setFont(Fonts::interSemiBold(10.5f, 0.22f));
    g.drawText("DON - KEY AUDIO", area.removeFromTop(18), juce::Justification::centred);

    area.removeFromTop(8);

    // Title: Montserrat Bold (#E8ECF0)
    g.setColour(Palette::textPrimary);
    g.setFont(Fonts::montserratBold(22.0f));
    g.drawText("Don - Key EQ", area.removeFromTop(28), juce::Justification::centred);

    // Author: Inter SemiBold (#B0BECA)
    g.setColour(Palette::textSecondary);
    g.setFont(Fonts::interSemiBold(14.0f));
    g.drawText("By Manuel Camargo", area.removeFromTop(22), juce::Justification::centred);

    // Technical line
    g.setColour(Palette::knobIndicatorAccent);
    g.setFont(Fonts::interSemiBold(10.0f, 0.09f));
    g.drawText(juce::String::fromUTF8("CLASSIC RACK EDITION  ·  V1.0.0  ·  VST3 / STANDALONE"),
               area.removeFromTop(18), juce::Justification::centred);

    area.removeFromTop(10);

    // Description & license
    const bool es = (processor.getLanguage() == pedagogy::Language::ES);
    const juce::String desc = juce::String::fromUTF8(
        es ? "Ecualizador paramétrico de 24 bandas con analizador FFT en tiempo real, "
             "filtros Vicanek sin cramping, sobremuestreo anti-aliasing (2x / 4x / 8x) "
             "y modo pedagógico interactivo.\n\n"
             "Licencia GNU GPLv3  ·  Desarrollado con JUCE 8"
           : "24-band parametric equalizer with real-time FFT spectrum analyzer, "
             "Vicanek cramping-free filters, anti-aliasing oversampling (2x / 4x / 8x), "
             "and interactive pedagogical mode.\n\n"
             "GNU GPLv3 License  ·  Built with JUCE 8");

    juce::AttributedString as;
    as.append(desc, Fonts::interRegular(11.8f), Palette::textSecondary);
    as.setJustification(juce::Justification::centred);
    as.setLineSpacing(2.5f);

    juce::TextLayout layout;
    layout.createLayout(as, static_cast<float>(area.getWidth()));
    layout.draw(g, area.toFloat());
}

void CreditsOverlay::mouseUp(const juce::MouseEvent& event)
{
    if (!getCardBounds().contains(event.getPosition()))
        setVisible(false);
}

bool CreditsOverlay::keyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress::escapeKey)
    {
        setVisible(false);
        return true;
    }
    return false;
}

} // namespace openproeq::ui
