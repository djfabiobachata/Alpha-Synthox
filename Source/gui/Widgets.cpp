#include "Widgets.h"
#include "../PluginProcessor.h"

namespace alpha::gui
{

//==============================================================================
Panel::Panel (juce::String titleText, bool showTitle) : title (std::move (titleText)), hasTitle (showTitle)
{
    setInterceptsMouseClicks (false, true);
}

void Panel::paint (juce::Graphics& g)
{
    cache.draw (g, *this, [this] (juce::Graphics& ig)
    {
        AlphaLookAndFeel::drawPanelFrame (ig, getLocalBounds().toFloat(), title, hasTitle);
        if (paintExtras)
            paintExtras (ig);
    });
}

juce::Rectangle<int> Panel::getContentArea() const
{
    auto r = getLocalBounds().reduced (10, 8);
    if (hasTitle)
        r.removeFromTop (28);
    return r;
}

//==============================================================================
Knob::Knob (juce::AudioProcessorValueTreeState& state, P p, juce::String labelText, StatusCallback status)
    : param (p), label (std::move (labelText)), onStatus (std::move (status))
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (juce::degreesToRadians (-135.0f), juce::degreesToRadians (135.0f), true);
    slider.setMouseDragSensitivity (220);
    slider.setScrollWheelEnabled (true);
    slider.setWantsKeyboardFocus (false);

    switch (p)
    {
        case P::OscA_Pan: case P::OscB_Pan: case P::Flt_Env: case P::Eq_Low: case P::Eq_High:
        case P::PEnv_Amt: case P::OscA_Fine: case P::OscB_Fine: case P::OscA_Semi: case P::OscB_Semi:
        case P::OscA_Oct: case P::OscB_Oct: case P::Macro1: case P::Macro2: case P::Macro3: case P::Macro4:
            slider.getProperties().set ("bipolar", true);
            break;
        default: break;
    }

    auto* rp = state.getParameter (spec (p).id);
    attachment = std::make_unique<juce::SliderParameterAttachment> (*rp, slider, nullptr);
    slider.setDoubleClickReturnValue (true, spec (p).defV);
    slider.onDragStart = [this] { reportStatus(); };
    slider.onValueChange = [this]
    {
        if (slider.isMouseButtonDown() || slider.isMouseOver())
            reportStatus();
    };
    addAndMakeVisible (slider);
}

void Knob::reportStatus()
{
    if (onStatus)
        onStatus (label + "  " + formatValue (param, (float) slider.getValue()));
}

void Knob::resized()
{
    auto r = getLocalBounds();
    r.removeFromBottom (17);
    const int s = juce::jmin (r.getWidth(), r.getHeight(), maxDiameter);
    slider.setBounds (r.withSizeKeepingCentre (s, s).withBottomY (r.getBottom()));
}

void Knob::paint (juce::Graphics& g)
{
    const auto labelArea = getLocalBounds().removeFromBottom (17);
    if (! g.clipRegionIntersects (labelArea))
        return;
    g.setColour (Colours::text.withAlpha (0.85f));
    g.setFont (Fonts::labelFont (14.5f).withExtraKerningFactor (0.05f));
    g.drawText (label, labelArea, juce::Justification::centred, false);
}

void Knob::setLabel (const juce::String& newLabel)
{
    if (label != newLabel)
    {
        label = newLabel;
        repaint (getLocalBounds().removeFromBottom (17));
    }
}

//==============================================================================
LedToggle::LedToggle (juce::AudioProcessorValueTreeState& state, P p, const juce::String& buttonText)
    : juce::ToggleButton (buttonText)
{
    setWantsKeyboardFocus (false);
    attachment = std::make_unique<juce::ButtonParameterAttachment> (*state.getParameter (spec (p).id), *this, nullptr);
}

//==============================================================================
ChoiceDisplay::ChoiceDisplay (juce::AudioProcessorValueTreeState& state, P p, juce::String cap, float th)
    : param (p), choices (getChoices (p)), caption (std::move (cap)), textHeight (th)
{
    attachment = std::make_unique<juce::ParameterAttachment> (*state.getParameter (spec (p).id),
        [this] (float v)
        {
            const int i = juce::jlimit (0, choices.size() - 1, juce::roundToInt (v));
            if (i != index) { index = i; repaint(); }
        }, nullptr);
    attachment->sendInitialUpdate();
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

juce::Rectangle<float> ChoiceDisplay::lcdArea() const
{
    auto r = getLocalBounds().toFloat();
    if (caption.isNotEmpty())
        r.removeFromTop (17.0f);
    return r.reduced (1.0f);
}

void ChoiceDisplay::paint (juce::Graphics& g)
{
    cache.draw (g, *this, [this] (juce::Graphics& ig)
    {
        if (caption.isNotEmpty())
        {
            ig.setColour (Colours::textDim);
            ig.setFont (Fonts::labelFont (14.0f));
            ig.drawText (caption, getLocalBounds().removeFromTop (16), juce::Justification::centredLeft, false);
        }
        const auto r = lcdArea();
        AlphaLookAndFeel::drawLcd (ig, r);
        const float aw = juce::jmin (16.0f, r.getHeight() * 0.5f);
        juce::Path left, right;
        const float cy = r.getCentreY(), ah = aw * 0.45f;
        left.addTriangle (r.getX() + 6.0f, cy, r.getX() + 6.0f + aw * 0.6f, cy - ah, r.getX() + 6.0f + aw * 0.6f, cy + ah);
        right.addTriangle (r.getRight() - 6.0f, cy, r.getRight() - 6.0f - aw * 0.6f, cy - ah, r.getRight() - 6.0f - aw * 0.6f, cy + ah);
        ig.setColour (Colours::purple.withAlpha (0.8f));
        ig.fillPath (left);
        ig.fillPath (right);
    });

    const auto r = lcdArea().reduced (22.0f, 0.0f);
    const auto txt = choices[index].toUpperCase();
    const auto font = Fonts::displayFont (juce::jmin (textHeight, r.getHeight() * 0.62f));
    g.setFont (font);
    g.setColour (Colours::orange.withAlpha (0.22f));
    g.drawFittedText (txt, r.translated (0.0f, 1.0f).toNearestInt(), juce::Justification::centred, 1, 0.7f);
    g.setColour (Colours::orange);
    g.drawFittedText (txt, r.toNearestInt(), juce::Justification::centred, 1, 0.7f);
}

void ChoiceDisplay::step (int delta)
{
    const int n = choices.size();
    if (n <= 0) return;
    const int next = (index + delta + n) % n;
    attachment->setValueAsCompleteGesture ((float) next);
}

void ChoiceDisplay::mouseDown (const juce::MouseEvent& e)
{
    const auto r = lcdArea();
    if (! r.contains (e.position)) return;
    if (e.position.x < r.getX() + 24.0f)       step (-1);
    else if (e.position.x > r.getRight() - 24.0f) step (1);
    else showMenu();
}

void ChoiceDisplay::showMenu()
{
    juce::PopupMenu m;
    for (int i = 0; i < choices.size(); ++i)
        m.addItem (i + 1, choices[i], true, i == index);

    const int columns = choices.size() > 24 ? 3 : (choices.size() > 12 ? 2 : 1);
    juce::Component::SafePointer<ChoiceDisplay> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this)
                                               .withMinimumNumColumns (columns)
                                               .withMaximumNumColumns (columns),
                     [safe] (int result)
                     {
                         if (safe != nullptr && result > 0)
                             safe->attachment->setValueAsCompleteGesture ((float) (result - 1));
                     });
}

//==============================================================================
void LcdText::setText (const juce::String& t, bool highlight)
{
    if (t != text || highlight != highlighted)
    {
        text = t;
        highlighted = highlight;
        repaint();
    }
}

void LcdText::paint (juce::Graphics& g)
{
    cache.draw (g, *this, [this] (juce::Graphics& ig) { AlphaLookAndFeel::drawLcd (ig, getLocalBounds().toFloat().reduced (1.0f)); });
    const auto r = getLocalBounds().reduced (12, 2);
    g.setFont (Fonts::displayFont (height));
    const auto col = highlighted ? Colours::purple : Colours::orange;
    g.setColour (col.withAlpha (0.22f));
    g.drawFittedText (text, r.translated (0, 1), juce::Justification::centred, 1, 0.6f);
    g.setColour (col);
    g.drawFittedText (text, r, juce::Justification::centred, 1, 0.6f);
}

//==============================================================================
void GenerateButton::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    auto r = getLocalBounds().toFloat().reduced (2.0f);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.fillRoundedRectangle (r.translated (0.0f, 3.0f), 12.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a3046), 0, r.getY(), juce::Colour (0xff15111b), 0, r.getBottom(), false));
    g.fillRoundedRectangle (r, 12.0f);

    auto pad = r.reduced (7.0f);
    if (down) pad = pad.translated (0.0f, 1.5f);
    const auto top = down ? Colours::orange.darker (0.35f) : (highlighted ? Colours::amber : Colours::orange);
    const auto bottom = down ? Colours::orangeDim.darker (0.2f) : Colours::orange.darker (0.45f);
    if (! down)
    {
        g.setColour (Colours::orange.withAlpha (highlighted ? 0.35f : 0.2f));
        g.fillRoundedRectangle (pad.expanded (4.0f), 12.0f);
    }
    g.setGradientFill (juce::ColourGradient (top, 0, pad.getY(), bottom, 0, pad.getBottom(), false));
    g.fillRoundedRectangle (pad, 9.0f);
    g.setColour (juce::Colours::white.withAlpha (0.18f));
    g.fillRoundedRectangle (pad.withHeight (pad.getHeight() * 0.38f).reduced (6.0f, 3.0f), 7.0f);
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.drawRoundedRectangle (pad, 9.0f, 1.5f);

    g.setColour (juce::Colour (0xff1a0d05));
    g.setFont (Fonts::displayFont (juce::jmin (30.0f, pad.getHeight() * 0.36f)).withExtraKerningFactor (0.1f));
    g.drawText (getButtonText(), pad, juce::Justification::centred, false);
}

//==============================================================================
void ScopeView::update()
{
    const int w = processor.getScopeWritePosition();
    if (w == lastWrite)
        return;
    lastWrite = w;

    processor.copyScope (raw, 1024);
    float peak = 0.0f;
    for (float v : raw) peak = juce::jmax (peak, std::abs (v));

    const bool signal = peak > 1.0e-4f;
    if (! signal && ! hasSignal)
        return;
    hasSignal = signal;

    int start = 0;
    for (int i = 1; i < 512; ++i)
        if (raw[i - 1] < 0.0f && raw[i] >= 0.0f) { start = i; break; }

    const float gain = peak > 0.0f ? juce::jmin (1.0f / peak, 4.0f) : 1.0f;
    for (int i = 0; i < points; ++i)
        data[i] = raw[start + i * 2] * gain;
    repaint();
}

void ScopeView::paint (juce::Graphics& g)
{
    cache.draw (g, *this, [this] (juce::Graphics& ig)
    {
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        AlphaLookAndFeel::drawLcd (ig, r);
        ig.setColour (Colours::purple.withAlpha (0.12f));
        for (int i = 1; i < 8; ++i)
            ig.drawVerticalLine (juce::roundToInt (r.getX() + r.getWidth() * (float) i / 8.0f), r.getY() + 3, r.getBottom() - 3);
        for (int i = 1; i < 4; ++i)
            ig.drawHorizontalLine (juce::roundToInt (r.getY() + r.getHeight() * (float) i / 4.0f), r.getX() + 3, r.getRight() - 3);
        ig.setColour (Colours::purple.withAlpha (0.3f));
        ig.drawHorizontalLine (juce::roundToInt (r.getCentreY()), r.getX() + 3, r.getRight() - 3);
    });

    const auto r = getLocalBounds().toFloat().reduced (8.0f, 10.0f);
    juce::Path path;
    for (int i = 0; i < points; ++i)
    {
        const float x = r.getX() + r.getWidth() * (float) i / (float) (points - 1);
        const float y = r.getCentreY() - juce::jlimit (-1.0f, 1.0f, data[i] * 0.9f) * r.getHeight() * 0.5f;
        if (i == 0) path.startNewSubPath (x, y); else path.lineTo (x, y);
    }
    g.setColour (Colours::orange.withAlpha (0.22f));
    g.strokePath (path, juce::PathStrokeType (4.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (Colours::amber);
    g.strokePath (path, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

//==============================================================================
void VuMeter::update()
{
    const float level = processor.getOutputLevel();
    const float db = juce::Decibels::gainToDecibels (level, -60.0f);
    const float target = juce::jlimit (0.0f, 1.0f, juce::jmap (db, -36.0f, 3.0f, 0.0f, 1.0f));
    needle += (target - needle) * (target > needle ? 0.45f : 0.12f);
    if (std::abs (needle - drawn) > 0.003f)
        repaint();
}

void VuMeter::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (2.0f);
    const juce::Point<float> pivot (r.getCentreX(), r.getBottom() - 4.0f);
    const float len = juce::jmin (r.getHeight() - 10.0f, r.getWidth() * 0.55f);
    auto angleFor = [] (float v) { return juce::jmap (v, 0.0f, 1.0f, -0.85f, 0.85f); };

    cache.draw (g, *this, [&] (juce::Graphics& ig)
    {
        AlphaLookAndFeel::drawLcd (ig, r);
        for (int i = 0; i <= 13; ++i)
        {
            const float v = (float) i / 13.0f;
            const float a = angleFor (v);
            const bool hot = v > 0.92f;
            ig.setColour (hot ? juce::Colour (0xffff3b2f) : Colours::orange.withAlpha (0.8f));
            ig.drawLine ({ pivot.getPointOnCircumference (len * 0.86f, a), pivot.getPointOnCircumference (len, a) },
                         i % 3 == 0 ? 1.6f : 1.0f);
        }
        ig.setColour (Colours::textDim);
        ig.setFont (Fonts::labelFont (12.0f));
        ig.drawText ("VU", juce::Rectangle<float> (pivot.x - 20.0f, pivot.y - len * 0.55f, 40.0f, 14.0f), juce::Justification::centred);
    });

    drawn = needle;
    const float a = angleFor (needle);
    g.setColour (Colours::purple);
    g.drawLine ({ pivot, pivot.getPointOnCircumference (len * 0.95f, a) }, 1.8f);
    g.setColour (Colours::metalLight);
    g.fillEllipse (pivot.x - 4.0f, pivot.y - 4.0f, 8.0f, 8.0f);
}

//==============================================================================
XYPad::XYPad (juce::AudioProcessorValueTreeState& state, StatusCallback status) : onStatus (std::move (status))
{
    xAttach = std::make_unique<juce::ParameterAttachment> (*state.getParameter (spec (P::Macro1).id),
        [this] (float v) { xValue = v; repaint(); }, nullptr);
    yAttach = std::make_unique<juce::ParameterAttachment> (*state.getParameter (spec (P::Macro2).id),
        [this] (float v) { yValue = v; repaint(); }, nullptr);
    xAttach->sendInitialUpdate();
    yAttach->sendInitialUpdate();
    setMouseCursor (juce::MouseCursor::CrosshairCursor);
}

void XYPad::setAxisNames (const juce::String& x, const juce::String& y)
{
    if (x != xName || y != yName)
    {
        xName = x;
        yName = y;
        cache.invalidate();
        repaint();
    }
}

juce::Rectangle<float> XYPad::padArea() const
{
    return getLocalBounds().toFloat().reduced (4.0f).withTrimmedLeft (16.0f).withTrimmedBottom (16.0f);
}

void XYPad::paint (juce::Graphics& g)
{
    const auto pad = padArea();
    cache.draw (g, *this, [&] (juce::Graphics& ig)
    {
        AlphaLookAndFeel::drawLcd (ig, pad);
        ig.setColour (Colours::purple.withAlpha (0.13f));
        for (int i = 1; i < 8; ++i)
        {
            ig.drawVerticalLine (juce::roundToInt (pad.getX() + pad.getWidth() * (float) i / 8.0f), pad.getY() + 3, pad.getBottom() - 3);
            ig.drawHorizontalLine (juce::roundToInt (pad.getY() + pad.getHeight() * (float) i / 8.0f), pad.getX() + 3, pad.getRight() - 3);
        }
        ig.setColour (Colours::textDim);
        ig.setFont (Fonts::labelFont (13.0f));
        ig.drawText (xName + "  >", juce::Rectangle<float> (pad.getX(), pad.getBottom() + 1.0f, pad.getWidth(), 15.0f),
                     juce::Justification::centred, false);
        juce::Graphics::ScopedSaveState s (ig);
        ig.addTransform (juce::AffineTransform::rotation (-juce::MathConstants<float>::halfPi, pad.getX() - 8.0f, pad.getCentreY()));
        ig.drawText (yName + "  >", juce::Rectangle<float> (pad.getX() - 8.0f - pad.getHeight() * 0.5f, pad.getCentreY() - 8.0f,
                                                             pad.getHeight(), 15.0f), juce::Justification::centred, false);
    });

    const float px = pad.getX() + 6.0f + (pad.getWidth() - 12.0f) * xValue;
    const float py = pad.getBottom() - 6.0f - (pad.getHeight() - 12.0f) * yValue;
    g.setColour (Colours::orange.withAlpha (0.25f));
    g.drawVerticalLine (juce::roundToInt (px), pad.getY() + 3.0f, pad.getBottom() - 3.0f);
    g.drawHorizontalLine (juce::roundToInt (py), pad.getX() + 3.0f, pad.getRight() - 3.0f);
    g.setColour (Colours::orange.withAlpha (0.3f));
    g.fillEllipse (px - 13.0f, py - 13.0f, 26.0f, 26.0f);
    g.setColour (Colours::orange);
    g.fillEllipse (px - 7.0f, py - 7.0f, 14.0f, 14.0f);
    g.setColour (juce::Colours::white.withAlpha (0.6f));
    g.fillEllipse (px - 3.0f, py - 4.0f, 5.0f, 4.0f);
}

void XYPad::setFromMouse (juce::Point<float> pos)
{
    const auto pad = padArea().reduced (6.0f);
    const float x = juce::jlimit (0.0f, 1.0f, (pos.x - pad.getX()) / pad.getWidth());
    const float y = juce::jlimit (0.0f, 1.0f, (pad.getBottom() - pos.y) / pad.getHeight());
    xAttach->setValueAsPartOfGesture (x);
    yAttach->setValueAsPartOfGesture (y);
    if (onStatus)
        onStatus (xName + " " + juce::String (juce::roundToInt (x * 100)) + "%  /  "
                  + yName + " " + juce::String (juce::roundToInt (y * 100)) + "%");
}

void XYPad::mouseDown (const juce::MouseEvent& e)
{
    xAttach->beginGesture();
    yAttach->beginGesture();
    setFromMouse (e.position);
}

void XYPad::mouseDrag (const juce::MouseEvent& e) { setFromMouse (e.position); }

void XYPad::mouseUp (const juce::MouseEvent&)
{
    xAttach->endGesture();
    yAttach->endGesture();
}

void XYPad::mouseDoubleClick (const juce::MouseEvent&)
{
    xAttach->setValueAsCompleteGesture (0.5f);
    yAttach->setValueAsCompleteGesture (0.5f);
}

//==============================================================================
StyledKeyboard::StyledKeyboard (juce::MidiKeyboardState& s)
    : juce::MidiKeyboardComponent (s, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setColour (whiteNoteColourId, juce::Colour (0xffd8d0e4));
    setColour (blackNoteColourId, juce::Colour (0xff17121e));
    setColour (keySeparatorLineColourId, juce::Colour (0xff3b2f4a));
    setColour (mouseOverKeyOverlayColourId, Colours::purple.withAlpha (0.35f));
    setColour (keyDownOverlayColourId, Colours::orange.withAlpha (0.85f));
    setColour (shadowColourId, juce::Colours::black.withAlpha (0.4f));
    setColour (upDownButtonBackgroundColourId, Colours::panelDark);
    setColour (upDownButtonArrowColourId, Colours::orange);
    setWantsKeyboardFocus (false);
    setAvailableRange (12, 108);
    setLowestVisibleKey (36);
    setScrollButtonsVisible (true);
    setOctaveForMiddleC (4);
}

} // namespace alpha::gui
