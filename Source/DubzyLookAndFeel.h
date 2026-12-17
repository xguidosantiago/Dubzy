#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace dubzy::ui
{
// Paleta oscura: grafito casi negro, acento cian luminoso, ámbar para lo "caliente"
namespace colours
{
    inline const juce::Colour bg        { 0xff0a0c0f };
    inline const juce::Colour bgTop     { 0xff0e1115 };
    inline const juce::Colour panelTop  { 0xff161a20 };
    inline const juce::Colour panelBot  { 0xff101318 };
    inline const juce::Colour edge      { 0xff232931 };
    inline const juce::Colour well      { 0xff07090b };
    inline const juce::Colour control   { 0xff171b21 };
    inline const juce::Colour text      { 0xffd8dee6 };
    inline const juce::Colour dim       { 0xff6e7884 };
    inline const juce::Colour faint     { 0xff3a424c };
    inline const juce::Colour accent    { 0xff3ed8ea };
    inline const juce::Colour accent2   { 0xff4f6dff };
    inline const juce::Colour amber     { 0xffffb04a };
    inline const juce::Colour hot       { 0xffff5a5f };
}

class DubzyLookAndFeel : public juce::LookAndFeel_V4
{
public:
    DubzyLookAndFeel();

    juce::Font light (float h) const;
    juce::Font medium (float h) const;
    juce::Font semi (float h) const;
    juce::Font cond (float h) const;
    static juce::Font spaced (juce::Font f, float kerning) { return f.withExtraKerningFactor (kerning); }

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool over, bool down) override;
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return spaced (semi (11.0f), 0.03f); }

    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return spaced (semi (13.0f), 0.02f); }
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;

    juce::Font getPopupMenuFont() override { return medium (14.0f); }
    void drawPopupMenuBackground (juce::Graphics&, int w, int h) override;
    void drawPopupMenuItem (juce::Graphics&, const juce::Rectangle<int>& area, bool isSeparator, bool isActive,
                            bool isHighlighted, bool isTicked, bool hasSubMenu, const juce::String& text,
                            const juce::String& shortcutKeyText, const juce::Drawable* icon, const juce::Colour* textColour) override;
    void drawPopupMenuSectionHeader (juce::Graphics&, const juce::Rectangle<int>&, const juce::String&) override;

private:
    juce::Typeface::Ptr lightFace, mediumFace, semiFace, condFace;
};
} // namespace dubzy::ui
