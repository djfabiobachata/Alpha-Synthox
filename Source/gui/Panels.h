#pragma once

#include "Widgets.h"

namespace alpha::gui
{

// Base for pages: owns panels and their controls
class Page : public juce::Component
{
public:
    Page (juce::AudioProcessorValueTreeState& s, StatusCallback status) : state (s), onStatus (std::move (status))
    {
        setInterceptsMouseClicks (false, true);
    }

protected:
    Panel& addPanel (const juce::String& title, juce::Rectangle<int> bounds);
    Knob& addKnob (Panel& panel, P param, const juce::String& label);
    LedToggle& addToggle (Panel& panel, P param, const juce::String& label);
    ChoiceDisplay& addChoice (Panel& panel, P param, const juce::String& caption = {}, float textHeight = 16.0f);

    // lays out components evenly in a row
    static void row (juce::Rectangle<int> area, std::initializer_list<juce::Component*> items, int gap = 6);
    static void rowWidths (juce::Rectangle<int> area, std::initializer_list<std::pair<juce::Component*, int>> items, int gap = 6);

    juce::AudioProcessorValueTreeState& state;
    StatusCallback onStatus;
    juce::OwnedArray<Panel> panels;
    juce::OwnedArray<juce::Component> controls;
};

//==============================================================================
class PerformPage : public Page
{
public:
    PerformPage (AlphaSynthoxProcessor& p, StatusCallback status);
    void refresh();
    ScopeView& getScope() { return *scope; }

private:
    AlphaSynthoxProcessor& processor;
    Knob* macros[numMacros] {};
    XYPad* xy = nullptr;
    ScopeView* scope = nullptr;
    GenerateButton generateButton;
    juce::TextButton varyButton { "VARY" }, backButton { "<" }, nextButton { ">" };
    std::unique_ptr<StyledKeyboard> keyboard;
};

//==============================================================================
class EnginePage : public Page
{
public:
    EnginePage (juce::AudioProcessorValueTreeState& s, StatusCallback status);

private:
    // Renames the SHAPE / TONE knobs to match the oscillator mode
    struct ModeLabeller
    {
        ModeLabeller (juce::AudioProcessorValueTreeState& state, P modeParam, Knob* shape, Knob* tone)
        {
            attachment = std::make_unique<juce::ParameterAttachment> (*state.getParameter (spec (modeParam).id),
                [shape, tone] (float v)
                {
                    const int m = juce::roundToInt (v);
                    if (shape != nullptr) shape->setLabel (m == 0 ? "WAVE" : (m == 1 ? "BRIGHT" : "INDEX"));
                    if (tone != nullptr) tone->setLabel (m == 0 ? "PW" : (m == 1 ? "DECAY" : "RATIO"));
                }, nullptr);
            attachment->sendInitialUpdate();
        }
        std::unique_ptr<juce::ParameterAttachment> attachment;
    };
    juce::OwnedArray<ModeLabeller> labellers;
};

//==============================================================================
class FxPage : public Page
{
public:
    FxPage (AlphaSynthoxProcessor& p, StatusCallback status);
    void refresh();

private:
    AlphaSynthoxProcessor& processor;
    Panel* mapPanel = nullptr;
};

} // namespace alpha::gui
