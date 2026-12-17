#include "DubzyLookAndFeel.h"
#include "BinaryData.h"

namespace dubzy::ui
{
using namespace juce;

DubzyLookAndFeel::DubzyLookAndFeel()
{
    lightFace  = Typeface::createSystemTypefaceFor (BinaryData::CascadiaCodeLight_ttf,    BinaryData::CascadiaCodeLight_ttfSize);
    mediumFace = Typeface::createSystemTypefaceFor (BinaryData::CascadiaCodeRegular_ttf,  BinaryData::CascadiaCodeRegular_ttfSize);
    semiFace   = Typeface::createSystemTypefaceFor (BinaryData::CascadiaCodeSemiBold_ttf, BinaryData::CascadiaCodeSemiBold_ttfSize);
    condFace   = Typeface::createSystemTypefaceFor (BinaryData::CascadiaCodeRegular_ttf,  BinaryData::CascadiaCodeRegular_ttfSize);

    setDefaultSansSerifTypeface (mediumFace);

    setColour (ResizableWindow::backgroundColourId, colours::bg);
    setColour (ComboBox::textColourId, colours::text);
    setColour (PopupMenu::backgroundColourId, colours::panelTop);
    setColour (PopupMenu::textColourId, colours::text);
    setColour (PopupMenu::highlightedBackgroundColourId, colours::accent.withAlpha (0.16f));
    setColour (PopupMenu::highlightedTextColourId, Colours::white);
    setColour (TextButton::textColourOffId, colours::dim);
    setColour (TextButton::textColourOnId, colours::accent);
    setColour (Label::textColourId, colours::text);
    setColour (TooltipWindow::backgroundColourId, colours::panelTop);
    setColour (TooltipWindow::textColourId, colours::text);
    setColour (TooltipWindow::outlineColourId, colours::edge);
}

Font DubzyLookAndFeel::light (float h) const  { return Font (FontOptions (lightFace).withHeight (h)); }
Font DubzyLookAndFeel::medium (float h) const { return Font (FontOptions (mediumFace).withHeight (h)); }
Font DubzyLookAndFeel::semi (float h) const   { return Font (FontOptions (semiFace).withHeight (h)); }
Font DubzyLookAndFeel::cond (float h) const   { return Font (FontOptions (condFace).withHeight (h)); }

//==============================================================================
// Perilla plana: anillo fino con arco luminoso y disco mate con punto indicador
void DubzyLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                         float startAngle, float endAngle, Slider& s)
{
    const auto bounds = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (3.0f);
    const float radius = jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);
    const bool active = s.isMouseOverOrDragging();

    const float ringR = radius * 0.9f;
    Path track; track.addCentredArc (c.x, c.y, ringR, ringR, 0.0f, startAngle, endAngle, true);
    g.setColour (colours::edge);
    g.strokePath (track, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));

    if (pos > 0.001f)
    {
        Path val; val.addCentredArc (c.x, c.y, ringR, ringR, 0.0f, startAngle, angle, true);
        g.setColour (colours::accent.withAlpha (active ? 0.28f : 0.12f));
        g.strokePath (val, PathStrokeType (active ? 9.0f : 7.0f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setGradientFill (ColourGradient (colours::accent2, c.x - radius, c.y + radius,
                                           colours::accent, c.x + radius, c.y - radius, false));
        g.strokePath (val, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));
    }

    // disco
    const float discR = radius * 0.64f;
    g.setColour (Colours::black.withAlpha (0.55f));
    g.fillEllipse (c.x - discR, c.y - discR + 2.0f, discR * 2.0f, discR * 2.0f);
    g.setGradientFill (ColourGradient (Colour (0xff2b313a), c.x, c.y - discR,
                                       Colour (0xff15191e), c.x, c.y + discR, false));
    g.fillEllipse (c.x - discR, c.y - discR, discR * 2.0f, discR * 2.0f);
    g.setColour (Colours::white.withAlpha (active ? 0.14f : 0.07f));
    g.drawEllipse (c.x - discR + 0.5f, c.y - discR + 0.5f, discR * 2.0f - 1.0f, discR * 2.0f - 1.0f, 1.0f);

    // punto indicador
    const float dotR = discR * 0.68f, dotSize = jmax (3.5f, discR * 0.2f);
    const float dx = c.x + dotR * std::sin (angle), dy = c.y - dotR * std::cos (angle);
    if (active)
    {
        g.setColour (colours::accent.withAlpha (0.35f));
        g.fillEllipse (dx - dotSize, dy - dotSize, dotSize * 2.0f, dotSize * 2.0f);
    }
    g.setColour (active ? colours::accent : colours::text);
    g.fillEllipse (dx - dotSize * 0.5f, dy - dotSize * 0.5f, dotSize, dotSize);
}

//==============================================================================
void DubzyLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (down ? colours::accent.withAlpha (0.14f) : over ? Colour (0xff1e232b) : colours::control);
    g.fillRect (r);
    g.setColour (over ? colours::faint : colours::edge);
    g.drawRect (r, 1.0f);
}

void DubzyLookAndFeel::drawButtonText (Graphics& g, TextButton& b, bool over, bool down)
{
    g.setFont (getTextButtonFont (b, b.getHeight()));
    g.setColour (down ? colours::accent : over ? colours::text : colours::dim);
    g.drawText (b.getButtonText(), b.getLocalBounds(), Justification::centred, false);
}

void DubzyLookAndFeel::drawToggleButton (Graphics& g, ToggleButton& b, bool over, bool)
{
    // interruptor deslizante: [texto]  (o==)
    auto r = b.getLocalBounds().toFloat();
    const bool on = b.getToggleState();
    auto trackR = r.removeFromRight (28.0f).withSizeKeepingCentre (28.0f, 14.0f);

    g.setColour (colours::well);
    g.fillRect (trackR);
    g.setColour (on ? colours::accent : colours::edge);
    g.drawRect (trackR, 1.0f);
    auto thumb = on ? trackR.withTrimmedLeft (14.0f).reduced (2.0f) : trackR.withTrimmedRight (14.0f).reduced (2.0f);
    g.setColour (on ? colours::accent : (over ? colours::text : colours::dim));
    g.fillRect (thumb);

    g.setFont (spaced (semi (10.5f), 0.03f));
    g.setColour (on ? colours::text : colours::dim);
    g.drawText (b.getButtonText(), r.withTrimmedRight (6.0f), Justification::centredRight, false);
}

//==============================================================================
void DubzyLookAndFeel::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& box)
{
    auto r = Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (colours::well);
    g.fillRect (r);
    g.setColour (box.isMouseOver (true) ? colours::accent.withAlpha (0.55f) : colours::edge);
    g.drawRect (r, 1.0f);

    const float ax = (float) w - 18.0f, ay = (float) h * 0.5f;
    Path chev;
    chev.startNewSubPath (ax - 4.5f, ay - 2.0f);
    chev.lineTo (ax, ay + 2.5f);
    chev.lineTo (ax + 4.5f, ay - 2.0f);
    g.setColour (box.isMouseOver (true) ? colours::accent : colours::dim);
    g.strokePath (chev, PathStrokeType (1.5f, PathStrokeType::curved, PathStrokeType::rounded));
}

void DubzyLookAndFeel::positionComboBoxText (ComboBox& box, Label& label)
{
    label.setBounds (12, 1, box.getWidth() - 36, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
}

void DubzyLookAndFeel::drawPopupMenuBackground (Graphics& g, int w, int h)
{
    g.fillAll (colours::panelTop);
    g.setColour (colours::edge);
    g.drawRect (0, 0, w, h, 1);
}

void DubzyLookAndFeel::drawPopupMenuItem (Graphics& g, const Rectangle<int>& area, bool isSeparator, bool isActive,
                                          bool isHighlighted, bool isTicked, bool, const String& text,
                                          const String&, const Drawable*, const Colour*)
{
    if (isSeparator)
    {
        g.setColour (colours::edge);
        g.fillRect (area.reduced (10, 0).withHeight (1).withY (area.getCentreY()));
        return;
    }
    auto r = area.reduced (3, 1);
    if (isHighlighted && isActive)
    {
        g.setColour (colours::accent.withAlpha (0.14f));
        g.fillRect (r.toFloat());
    }
    if (isTicked)
    {
        g.setColour (colours::accent);
        g.fillRect ((float) r.getX() + 4.0f, (float) r.getCentreY() - 6.0f, 2.0f, 12.0f);
    }
    g.setFont (getPopupMenuFont());
    g.setColour (! isActive ? colours::faint : isTicked ? colours::accent : isHighlighted ? Colours::white : colours::text);
    g.drawText (text, r.reduced (14, 0), Justification::centredLeft, true);
}

void DubzyLookAndFeel::drawPopupMenuSectionHeader (Graphics& g, const Rectangle<int>& area, const String& name)
{
    g.setFont (spaced (semi (10.0f), 0.04f));
    g.setColour (colours::dim);
    g.drawText (name.toUpperCase(), area.reduced (14, 0), Justification::bottomLeft, true);
}
} // namespace dubzy::ui
