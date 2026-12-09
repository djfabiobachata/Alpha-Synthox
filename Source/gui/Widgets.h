#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "LookAndFeel.h"
#include "../Parameters.h"

class AlphaSynthoxProcessor;

namespace alpha::gui
{

using StatusCallback = std::function<void (const juce::String&)>;

//==============================================================================
// A framed section. Frame + title + any static decoration are cached as an image.
class Panel : public juce::Component
{
public:
    explicit Panel (juce::String titleText, bool showTitle = true);
    void paint (juce::Graphics&) override;
    void invalidateCache() { cache.invalidate(); repaint(); }

    std::function<void (juce::Graphics&)> paintExtras;   // extra static artwork
    juce::Rectangle<int> getContentArea() const;

private:
    juce::String title;
    bool hasTitle;
    StaticImageCache cache;
};

//==============================================================================
class Knob : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState& state, P param, juce::String labelText, StatusCallback status);
    void resized() override;
    void paint (juce::Graphics&) override;
    void setLabel (const juce::String& newLabel);
    juce::Slider& getSlider() noexcept { return slider; }
    void setMaxDiameter (int d) { maxDiameter = d; resized(); }

private:
    void reportStatus();
    P param;
    juce::Slider slider;
    std::unique_ptr<juce::SliderParameterAttachment> attachment;
    juce::String label;
    StatusCallback onStatus;
    int maxDiameter = 84;
};

//==============================================================================
class LedToggle : public juce::ToggleButton
{
public:
    LedToggle (juce::AudioProcessorValueTreeState& state, P param, const juce::String& text);

private:
    std::unique_ptr<juce::ButtonParameterAttachment> attachment;
};

//==============================================================================
// LCD style selector for choice parameters: click for a menu, arrows step through values.
class ChoiceDisplay : public juce::Component
{
public:
    ChoiceDisplay (juce::AudioProcessorValueTreeState& state, P param, juce::String caption, float textHeight = 18.0f);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void resized() override { cache.invalidate(); }

private:
    void step (int delta);
    void showMenu();
    juce::Rectangle<float> lcdArea() const;

    P param;
    juce::StringArray choices;
    juce::String caption;
    float textHeight;
    int index = 0;
    std::unique_ptr<juce::ParameterAttachment> attachment;
    StaticImageCache cache;
};

//==============================================================================
class LcdText : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit LcdText (float textHeight = 20.0f) : height (textHeight) {}
    void setText (const juce::String& t, bool highlight = false);
    void paint (juce::Graphics&) override;
    void resized() override { cache.invalidate(); }
    std::function<void (const juce::MouseEvent&)> onClick;
    void mouseDown (const juce::MouseEvent& e) override { if (onClick) onClick (e); }

private:
    juce::String text;
    bool highlighted = false;
    float height;
    StaticImageCache cache;
};

//==============================================================================
class GenerateButton : public juce::Button
{
public:
    GenerateButton() : juce::Button ("GENERATE") {}
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;
};

//==============================================================================
class ScopeView : public juce::Component
{
public:
    explicit ScopeView (AlphaSynthoxProcessor& p) : processor (p) { setOpaque (false); }
    void update();
    void paint (juce::Graphics&) override;
    void resized() override { cache.invalidate(); }

private:
    static constexpr int points = 256;
    AlphaSynthoxProcessor& processor;
    float data[points] {};
    float raw[1024] {};
    bool hasSignal = false;
    int lastWrite = -1;
    StaticImageCache cache;
};

//==============================================================================
class VuMeter : public juce::Component
{
public:
    explicit VuMeter (AlphaSynthoxProcessor& p) : processor (p) {}
    void update();
    void paint (juce::Graphics&) override;
    void resized() override { cache.invalidate(); }

private:
    AlphaSynthoxProcessor& processor;
    float needle = 0.0f;     // 0..1
    float drawn = -1.0f;
    StaticImageCache cache;
};

//==============================================================================
class XYPad : public juce::Component
{
public:
    XYPad (juce::AudioProcessorValueTreeState& state, StatusCallback status);
    void setAxisNames (const juce::String& x, const juce::String& y);
    void paint (juce::Graphics&) override;
    void resized() override { cache.invalidate(); }
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

private:
    void setFromMouse (juce::Point<float> pos);
    juce::Rectangle<float> padArea() const;

    float xValue = 0.5f, yValue = 0.5f;
    juce::String xName { "MACRO 1" }, yName { "MACRO 2" };
    std::unique_ptr<juce::ParameterAttachment> xAttach, yAttach;
    StatusCallback onStatus;
    StaticImageCache cache;
};

//==============================================================================
class StyledKeyboard : public juce::MidiKeyboardComponent
{
public:
    explicit StyledKeyboard (juce::MidiKeyboardState& s);
};

} // namespace alpha::gui
