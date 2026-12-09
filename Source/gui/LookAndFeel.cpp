#include "LookAndFeel.h"
#include "BinaryData.h"

namespace alpha::gui
{

const Fonts& Fonts::get()
{
    static const Fonts fonts = []
    {
        Fonts f;
        f.display = juce::Typeface::createSystemTypefaceFor (BinaryData::Orbitron_ttf, BinaryData::Orbitron_ttfSize);
        f.label = juce::Typeface::createSystemTypefaceFor (BinaryData::BarlowSCSemiBold_ttf, BinaryData::BarlowSCSemiBold_ttfSize);
        f.labelBold = juce::Typeface::createSystemTypefaceFor (BinaryData::BarlowSCBold_ttf, BinaryData::BarlowSCBold_ttfSize);
        return f;
    }();
    return fonts;
}

juce::Font Fonts::displayFont (float height)
{
    return juce::Font (juce::FontOptions (get().display).withHeight (height));
}

juce::Font Fonts::labelFont (float height, bool bold)
{
    return juce::Font (juce::FontOptions (bold ? get().labelBold : get().label).withHeight (height));
}

//==============================================================================
AlphaLookAndFeel::AlphaLookAndFeel()
{
    setColour (juce::PopupMenu::backgroundColourId, Colours::panelDark);
    setColour (juce::PopupMenu::textColourId, Colours::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, Colours::purpleDim);
    setColour (juce::PopupMenu::highlightedTextColourId, Colours::orange);
    setColour (juce::TooltipWindow::backgroundColourId, Colours::panelDark);
    setColour (juce::TooltipWindow::textColourId, Colours::text);
    setColour (juce::TooltipWindow::outlineColourId, Colours::border);
    setColour (juce::TextButton::textColourOffId, Colours::text);
    setColour (juce::TextButton::textColourOnId, Colours::orange);
    setColour (juce::AlertWindow::backgroundColourId, Colours::panel);
    setColour (juce::AlertWindow::textColourId, Colours::text);
    setColour (juce::AlertWindow::outlineColourId, Colours::border);
    setColour (juce::TextEditor::backgroundColourId, Colours::lcd);
    setColour (juce::TextEditor::textColourId, Colours::orange);
    setColour (juce::TextEditor::outlineColourId, Colours::borderDark);
    setColour (juce::TextEditor::focusedOutlineColourId, Colours::border);
    setColour (juce::ResizableWindow::backgroundColourId, Colours::background);
}

juce::Typeface::Ptr AlphaLookAndFeel::getTypefaceForFont (const juce::Font& f)
{
    if (f.getTypefaceName() == juce::Font::getDefaultSansSerifFontName())
        return f.isBold() ? Fonts::get().labelBold : Fonts::get().label;
    return LookAndFeel_V4::getTypefaceForFont (f);
}

juce::Font AlphaLookAndFeel::getPopupMenuFont()
{
    return Fonts::labelFont (16.0f, false);
}

//==============================================================================
const juce::Image& AlphaLookAndFeel::getKnobBody (int px)
{
    px = juce::jlimit (8, 1024, px);
    if (auto it = knobCache.find (px); it != knobCache.end())
        return it->second;
    if (knobCache.size() > 48)
        knobCache.clear();   // many sizes after repeated resizing: start fresh

    juce::Image img (juce::Image::ARGB, px, px, true);
    juce::Graphics g (img);
    const float D = (float) px;
    const float R = D * 0.5f;
    const juce::Point<float> c (R, R);

    // soft drop shadow
    for (int i = 6; i > 0; --i)
    {
        const float rr = R * (0.80f + 0.02f * (float) i);
        g.setColour (juce::Colours::black.withAlpha (0.07f));
        g.fillEllipse (c.x - rr, c.y - rr + R * 0.05f, rr * 2, rr * 2);
    }

    // arc groove
    const float arcR = R * 0.92f;
    juce::Path groove;
    groove.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, -2.356f, 2.356f, true);
    g.setColour (juce::Colour (0xff221830));
    g.strokePath (groove, juce::PathStrokeType (R * 0.085f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // scale ticks
    g.setColour (Colours::textDim.withAlpha (0.55f));
    for (int i = 0; i <= 10; ++i)
    {
        const float a = -2.356f + 4.712f * (float) i / 10.0f;
        const auto p1 = c.getPointOnCircumference (R * 0.985f, a);
        const auto p2 = c.getPointOnCircumference (R * 1.0f, a);
        g.drawLine ({ p1, p2 }, juce::jmax (1.0f, R * 0.025f));
    }

    // knurled body
    const float rb = R * 0.76f;
    g.setGradientFill (juce::ColourGradient (Colours::metalLight, c.x - rb * 0.6f, c.y - rb * 0.8f,
                                             Colours::metalDark, c.x + rb * 0.6f, c.y + rb * 0.9f, false));
    g.fillEllipse (c.x - rb, c.y - rb, rb * 2, rb * 2);

    const int ridges = px < 48 ? 24 : 48;
    for (int i = 0; i < ridges; ++i)
    {
        const float a = juce::MathConstants<float>::twoPi * (float) i / (float) ridges;
        const auto p1 = c.getPointOnCircumference (rb * 0.84f, a);
        const auto p2 = c.getPointOnCircumference (rb * 0.99f, a);
        const float light = 0.5f + 0.5f * std::cos (a + 0.8f);
        g.setColour (juce::Colours::white.withAlpha (0.05f + 0.18f * light));
        g.drawLine ({ p1, p2 }, juce::jmax (0.8f, rb * 0.04f));
        const auto q1 = c.getPointOnCircumference (rb * 0.84f, a + 0.5f * juce::MathConstants<float>::twoPi / (float) ridges);
        const auto q2 = c.getPointOnCircumference (rb * 0.99f, a + 0.5f * juce::MathConstants<float>::twoPi / (float) ridges);
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.drawLine ({ q1, q2 }, juce::jmax (0.8f, rb * 0.035f));
    }
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.drawEllipse (c.x - rb, c.y - rb, rb * 2, rb * 2, juce::jmax (1.0f, R * 0.03f));

    // cap
    const float rc = rb * 0.72f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff4b4458), c.x - rc * 0.7f, c.y - rc * 0.7f,
                                             juce::Colour (0xff1b1822), c.x + rc * 0.7f, c.y + rc * 0.8f, false));
    g.fillEllipse (c.x - rc, c.y - rc, rc * 2, rc * 2);
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.drawEllipse (c.x - rc, c.y - rc, rc * 2, rc * 2, juce::jmax (0.8f, R * 0.02f));
    g.setColour (juce::Colours::white.withAlpha (0.06f));
    g.fillEllipse (c.x - rc * 0.6f, c.y - rc * 0.85f, rc * 1.2f, rc * 0.7f);

    return knobCache.emplace (px, std::move (img)).first->second;
}

void AlphaLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                         float startAngle, float endAngle, juce::Slider& slider)
{
    const float size = (float) juce::jmin (w, h);
    const auto area = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).withSizeKeepingCentre (size, size);
    const float scale = juce::jmax (1.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    const auto& body = getKnobBody (juce::roundToInt (size * scale));
    {
        juce::Graphics::ScopedSaveState save (g);
        g.setImageResamplingQuality (juce::Graphics::lowResamplingQuality);
        g.drawImage (body, area);
    }

    const float R = size * 0.5f;
    const auto c = area.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);
    const bool bipolar = (bool) slider.getProperties().getWithDefault ("bipolar", false);
    const float from = bipolar ? (startAngle + endAngle) * 0.5f : startAngle;
    const bool enabled = slider.isEnabled();
    const auto accent = enabled ? Colours::orange : Colours::textDim;

    if (std::abs (angle - from) > 0.01f)
    {
        juce::Path arc;
        arc.addCentredArc (c.x, c.y, R * 0.92f, R * 0.92f, 0.0f, juce::jmin (from, angle), juce::jmax (from, angle), true);
        g.setColour (accent);
        g.strokePath (arc, juce::PathStrokeType (R * 0.075f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    const auto p1 = c.getPointOnCircumference (R * 0.16f, angle);
    const auto p2 = c.getPointOnCircumference (R * 0.70f, angle);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawLine ({ p1, p2 }, R * 0.13f);
    g.setColour (enabled ? Colours::amber : Colours::textDim);
    g.drawLine ({ p1, p2 }, R * 0.07f);
}

//==============================================================================
void AlphaLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();

    g.setColour (down ? Colours::panelDark : juce::Colour (0xff221a2e));
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (highlighted ? Colours::border : Colours::borderDark);
    g.drawRoundedRectangle (r, 4.0f, 1.2f);

    const float led = juce::jmin (r.getHeight() * 0.42f, 10.0f);
    auto ledR = juce::Rectangle<float> (r.getX() + 7.0f, r.getCentreY() - led * 0.5f, led, led);
    if (on)
    {
        g.setColour (Colours::orange.withAlpha (0.35f));
        g.fillEllipse (ledR.expanded (3.0f));
    }
    g.setColour (on ? Colours::orange : juce::Colour (0xff3a2a20));
    g.fillEllipse (ledR);

    g.setColour (on ? Colours::text : Colours::textDim);
    g.setFont (Fonts::labelFont (juce::jmin (15.0f, r.getHeight() * 0.62f)));
    g.drawText (b.getButtonText(), r.withTrimmedLeft (led + 12.0f).withTrimmedRight (4.0f),
                juce::Justification::centredLeft, false);
}

void AlphaLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                                             bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    g.setGradientFill (juce::ColourGradient (down ? juce::Colour (0xff1a1322) : juce::Colour (0xff2e2340), 0, r.getY(),
                                             down ? juce::Colour (0xff241a30) : juce::Colour (0xff1a1322), 0, r.getBottom(), false));
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (highlighted || b.getToggleState() ? Colours::border : Colours::borderDark);
    g.drawRoundedRectangle (r, 4.0f, 1.2f);
}

void AlphaLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setColour (b.isEnabled() ? (b.getToggleState() ? Colours::orange : Colours::text) : Colours::textDim.withAlpha (0.5f));
    g.setFont (Fonts::labelFont (juce::jmin (16.0f, (float) b.getHeight() * 0.6f)));
    g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred, false);
}

void AlphaLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int width, int height)
{
    g.fillAll (Colours::panelDark);
    g.setColour (Colours::border);
    g.drawRect (0, 0, width, height, 1);
}

void AlphaLookAndFeel::drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& area, bool isSeparator,
                                          bool isActive, bool isHighlighted, bool isTicked, bool hasSubMenu,
                                          const juce::String& text, const juce::String& shortcutKeyText,
                                          const juce::Drawable* icon, const juce::Colour* textColour)
{
    if (isSeparator)
    {
        g.setColour (Colours::borderDark);
        g.fillRect (area.reduced (6, 0).withHeight (1).withY (area.getCentreY()));
        return;
    }
    auto r = area.reduced (2, 0);
    if (isHighlighted && isActive)
    {
        g.setColour (Colours::purpleDim);
        g.fillRoundedRectangle (r.toFloat(), 3.0f);
    }
    g.setColour (isTicked ? Colours::orange : (isHighlighted ? Colours::amber : Colours::text));
    if (! isActive) g.setColour (Colours::textDim);
    g.setFont (getPopupMenuFont());
    g.drawText ((isTicked ? juce::String::fromUTF8 ("\xe2\x97\x8f ") : juce::String ("   ")) + text,
                r.withTrimmedLeft (6), juce::Justification::centredLeft, true);
    if (hasSubMenu)
        g.drawText (">", r.withTrimmedRight (8), juce::Justification::centredRight, false);
    juce::ignoreUnused (shortcutKeyText, icon, textColour);
}

//==============================================================================
void AlphaLookAndFeel::drawScrew (juce::Graphics& g, juce::Point<float> c, float r)
{
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff6b6478), c.x - r, c.y - r,
                                             juce::Colour (0xff1c1924), c.x + r, c.y + r, false));
    g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2);
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.drawLine (c.x - r * 0.6f, c.y - r * 0.25f, c.x + r * 0.6f, c.y + r * 0.25f, juce::jmax (1.0f, r * 0.3f));
}

void AlphaLookAndFeel::drawPanelFrame (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title, bool hasTitle)
{
    r = r.reduced (1.5f);
    // shadow
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillRoundedRectangle (r.translated (0.0f, 3.0f), 9.0f);

    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1d1627), 0, r.getY(), juce::Colour (0xff120e18), 0, r.getBottom(), false));
    g.fillRoundedRectangle (r, 9.0f);

    // subtle brushed lines
    g.setColour (juce::Colours::white.withAlpha (0.012f));
    for (float yy = r.getY() + 3.0f; yy < r.getBottom() - 3.0f; yy += 3.0f)
        g.drawHorizontalLine ((int) yy, r.getX() + 4.0f, r.getRight() - 4.0f);

    g.setColour (Colours::border.withAlpha (0.9f));
    g.drawRoundedRectangle (r, 9.0f, 2.0f);
    g.setColour (Colours::borderDark);
    g.drawRoundedRectangle (r.reduced (3.0f), 7.0f, 1.0f);

    if (hasTitle)
    {
        auto bar = r.reduced (6.0f).removeFromTop (24.0f);
        g.setGradientFill (juce::ColourGradient (Colours::header.brighter (0.15f), 0, bar.getY(), Colours::header.darker (0.3f), 0, bar.getBottom(), false));
        g.fillRoundedRectangle (bar, 5.0f);
        g.setColour (Colours::border.withAlpha (0.5f));
        g.drawRoundedRectangle (bar, 5.0f, 1.0f);
        g.setColour (Colours::orange);
        g.setFont (Fonts::labelFont (17.0f).withExtraKerningFactor (0.12f));
        g.drawText (title, bar, juce::Justification::centred, false);

        drawScrew (g, { bar.getX() + 10.0f, bar.getCentreY() }, 4.0f);
        drawScrew (g, { bar.getRight() - 10.0f, bar.getCentreY() }, 4.0f);
    }
}

void AlphaLookAndFeel::drawLcd (juce::Graphics& g, juce::Rectangle<float> r)
{
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.fillRoundedRectangle (r.expanded (1.5f), 6.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff160a0c), 0, r.getY(), Colours::lcd, 0, r.getBottom(), false));
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (Colours::orangeDim.withAlpha (0.25f));
    for (float yy = r.getY() + 2.0f; yy < r.getBottom() - 1.0f; yy += 2.0f)
        g.drawHorizontalLine ((int) yy, r.getX() + 3.0f, r.getRight() - 3.0f);
    g.setColour (juce::Colours::white.withAlpha (0.05f));
    g.fillRoundedRectangle (r.withHeight (r.getHeight() * 0.42f).reduced (3.0f, 2.0f), 4.0f);
    g.setColour (Colours::borderDark.brighter (0.2f));
    g.drawRoundedRectangle (r, 5.0f, 1.2f);
}

} // namespace alpha::gui
