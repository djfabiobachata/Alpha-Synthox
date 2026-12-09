#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <map>

namespace alpha::gui
{

namespace Colours
{
    const juce::Colour background   { 0xff09070d };
    const juce::Colour panel        { 0xff17121f };
    const juce::Colour panelDark    { 0xff100c16 };
    const juce::Colour border       { 0xff7b3fe4 };
    const juce::Colour borderDark   { 0xff33205a };
    const juce::Colour header       { 0xff2b1848 };
    const juce::Colour orange       { 0xffff7a18 };
    const juce::Colour orangeDim    { 0xff7a3a10 };
    const juce::Colour amber        { 0xffffa347 };
    const juce::Colour purple       { 0xffa874ff };
    const juce::Colour purpleDim    { 0xff4a2c80 };
    const juce::Colour text         { 0xffe9e1f5 };
    const juce::Colour textDim      { 0xff8e84a6 };
    const juce::Colour lcd          { 0xff0b0609 };
    const juce::Colour metalLight   { 0xff5d5670 };
    const juce::Colour metalDark    { 0xff17141e };
}

struct Fonts
{
    juce::Typeface::Ptr display, label, labelBold;

    static const Fonts& get();
    static juce::Font displayFont (float height);
    static juce::Font labelFont (float height, bool bold = true);
};

// Shared image cache helper: renders static artwork once per size / scale.
class StaticImageCache
{
public:
    template <typename PaintFn>
    void draw (juce::Graphics& g, juce::Component& c, PaintFn&& paintStatic)
    {
        const float scale = juce::jmax (1.0f, juce::Component::getApproximateScaleFactorForComponent (&c));
        const int w = juce::jmax (1, juce::roundToInt ((float) c.getWidth() * scale));
        const int h = juce::jmax (1, juce::roundToInt ((float) c.getHeight() * scale));

        if (! image.isValid() || image.getWidth() != w || image.getHeight() != h || dirty)
        {
            image = juce::Image (juce::Image::ARGB, w, h, true);
            juce::Graphics ig (image);
            ig.addTransform (juce::AffineTransform::scale ((float) w / (float) c.getWidth(),
                                                           (float) h / (float) c.getHeight()));
            paintStatic (ig);
            dirty = false;
        }
        // the cached image already matches the physical pixel size, so no costly resampling is needed
        juce::Graphics::ScopedSaveState save (g);
        g.setImageResamplingQuality (juce::Graphics::lowResamplingQuality);
        g.drawImage (image, c.getLocalBounds().toFloat());
    }

    void invalidate() noexcept { dirty = true; }

private:
    juce::Image image;
    bool dirty = true;
};

class AlphaLookAndFeel : public juce::LookAndFeel_V4
{
public:
    AlphaLookAndFeel();

    juce::Typeface::Ptr getTypefaceForFont (const juce::Font& f) override;

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;

    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool highlighted, bool down) override;

    void drawPopupMenuBackground (juce::Graphics&, int width, int height) override;
    void drawPopupMenuItem (juce::Graphics&, const juce::Rectangle<int>& area, bool isSeparator, bool isActive,
                            bool isHighlighted, bool isTicked, bool hasSubMenu, const juce::String& text,
                            const juce::String& shortcutKeyText, const juce::Drawable* icon,
                            const juce::Colour* textColour) override;
    juce::Font getPopupMenuFont() override;

    static void drawScrew (juce::Graphics& g, juce::Point<float> c, float r);
    static void drawPanelFrame (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title, bool hasTitle = true);
    static void drawLcd (juce::Graphics& g, juce::Rectangle<float> r);

private:
    const juce::Image& getKnobBody (int pixelSize);
    std::map<int, juce::Image> knobCache;
};

} // namespace alpha::gui
