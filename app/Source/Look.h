// Generador LTC — estética (manual de marca V_2026)
#pragma once
#include <JuceHeader.h>
#include "BinaryData.h"

namespace ltcapp::colours
{
// Paleta osc[AV]lab V_2026 (manual de marca): ink / paper / turquesa.
// Se rellenan con setTheme(); por defecto, dark (la app es de directo).
inline juce::Colour bg, panel, panel2, field, line, text, dim, accentText, warn;
const juce::Colour ink     { 0xff0d0d0c };
const juce::Colour accent  { 0xff00b3a4 };   // turquesa: rellenos, siempre con texto ink encima
inline bool dark = true;

inline void setTheme (bool isDark)
{
    using C = juce::Colour;
    dark = isDark;
    bg         = isDark ? C (0xff0d0d0c) : C (0xffece8df);
    panel      = isDark ? C (0xff171614) : C (0xfff4f1ea);
    panel2     = isDark ? C (0xff26241f) : C (0xffe3ded2);
    field      = isDark ? C (0xff0d0d0c) : C (0xfffbfaf6);
    line       = isDark ? C (0xff35322b) : C (0xffcbc5b7);
    text       = isDark ? C (0xfff4f1ea) : C (0xff0d0d0c);
    dim        = isDark ? C (0xff989387) : C (0xff66625a);
    accentText = isDark ? C (0xff00b3a4) : C (0xff007a6f);   // turquesa como texto: la profunda sobre paper
    warn       = isDark ? C (0xffe8a566) : C (0xffa8561a);
}
}

namespace ltcapp
{
class Look : public juce::LookAndFeel_V4
{
public:
    Look()
    {
        sansFace   = juce::Typeface::createSystemTypefaceFor (BinaryData::Roboto_400Regular_ttf, BinaryData::Roboto_400Regular_ttfSize);
        mediumFace = juce::Typeface::createSystemTypefaceFor (BinaryData::Roboto_500Medium_ttf, BinaryData::Roboto_500Medium_ttfSize);
        monoFace   = juce::Typeface::createSystemTypefaceFor (BinaryData::RobotoMono_400Regular_ttf, BinaryData::RobotoMono_400Regular_ttfSize);
        applyTheme (true);
    }

    void applyTheme (bool isDark)
    {
        using namespace colours;
        setTheme (isDark);
        auto scheme = isDark ? getDarkColourScheme() : getLightColourScheme();
        scheme.setUIColour (ColourScheme::windowBackground, bg);
        scheme.setUIColour (ColourScheme::widgetBackground, panel2);
        scheme.setUIColour (ColourScheme::menuBackground, panel);
        scheme.setUIColour (ColourScheme::outline, line);
        scheme.setUIColour (ColourScheme::defaultText, text);
        scheme.setUIColour (ColourScheme::menuText, text);
        scheme.setUIColour (ColourScheme::highlightedFill, accent);
        scheme.setUIColour (ColourScheme::highlightedText, ink);
        setColourScheme (scheme);

        setColour (juce::TextButton::buttonColourId, panel2);
        setColour (juce::TextButton::buttonOnColourId, accent);
        setColour (juce::TextButton::textColourOffId, text);
        setColour (juce::TextButton::textColourOnId, ink);
        setColour (juce::ComboBox::backgroundColourId, panel2);
        setColour (juce::ComboBox::outlineColourId, line);
        setColour (juce::ComboBox::focusedOutlineColourId, line);
        setColour (juce::ComboBox::textColourId, text);
        setColour (juce::ComboBox::arrowColourId, dim);
        setColour (juce::PopupMenu::backgroundColourId, panel);
        setColour (juce::PopupMenu::textColourId, text);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, accent);
        setColour (juce::PopupMenu::highlightedTextColourId, ink);
        setColour (juce::Label::textColourId, text);
        setColour (juce::Slider::textBoxTextColourId, text);
        setColour (juce::Slider::textBoxBackgroundColourId, field);
        setColour (juce::Slider::textBoxOutlineColourId, line);
        setColour (juce::ToggleButton::textColourId, text);
        setColour (juce::ToggleButton::tickColourId, accentText);
        setColour (juce::ToggleButton::tickDisabledColourId, dim);
        setColour (juce::ListBox::backgroundColourId, field);
        setColour (juce::ListBox::textColourId, text);
        setColour (juce::TextEditor::backgroundColourId, field);
        setColour (juce::TextEditor::textColourId, text);
        setColour (juce::TextEditor::outlineColourId, line);
        setColour (juce::TextEditor::focusedOutlineColourId, accentText);
        setColour (juce::TextEditor::highlightColourId, accent.withAlpha (0.35f));
        setColour (juce::TextEditor::highlightedTextColourId, text);
        setColour (juce::CaretComponent::caretColourId, accentText);
        setColour (juce::ScrollBar::thumbColourId, dim.withAlpha (0.6f));
        setColour (juce::AlertWindow::backgroundColourId, panel);
        setColour (juce::AlertWindow::textColourId, text);
        setColour (juce::AlertWindow::outlineColourId, line);
        setColour (juce::TooltipWindow::backgroundColourId, panel2);
        setColour (juce::TooltipWindow::textColourId, text);
    }

    juce::Typeface::Ptr getTypefaceForFont (const juce::Font& f) override
    {
        const auto n = f.getTypefaceName();
        if (n == juce::Font::getDefaultMonospacedFontName()) return monoFace;
        if (n == juce::Font::getDefaultSansSerifFontName())  return f.isBold() ? mediumFace : sansFace;
        return LookAndFeel_V4::getTypefaceForFont (f);
    }

    juce::Font getTextButtonFont (juce::TextButton&, int h) override
    {
        return juce::Font (juce::FontOptions (juce::jmin (14.0f, (float) h * 0.62f)).withStyle ("Bold"));
    }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return juce::Font (juce::FontOptions (13.5f)); }
    juce::Font getPopupMenuFont() override               { return juce::Font (juce::FontOptions (14.0f)); }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& bgc, bool over, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced (0.5f);
        auto c = bgc;
        if (! b.isEnabled()) c = c.withMultipliedAlpha (0.45f);
        else if (down) c = c.contrasting (0.14f); else if (over) c = c.contrasting (0.06f);
        g.setColour (c);
        g.fillRoundedRectangle (r, 3.0f);
        g.setColour (colours::line);
        g.drawRoundedRectangle (r, 3.0f, 1.0f);
    }

private:
    juce::Typeface::Ptr sansFace, mediumFace, monoFace;
};
} // namespace ltcapp
