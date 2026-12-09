#pragma once

#include "PluginProcessor.h"
#include "gui/Panels.h"

class AlphaSynthoxEditor : public juce::AudioProcessorEditor,
                           private juce::Timer,
                           private juce::ChangeListener
{
public:
    static constexpr int baseWidth = 1100;
    static constexpr int baseHeight = 720;
    static constexpr int topBarHeight = 70;

    explicit AlphaSynthoxEditor (AlphaSynthoxProcessor&);
    ~AlphaSynthoxEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    void setUiScale (float scale);
    void showPage (int index);

private:
    // All UI lives inside a fixed-size content component that is scaled with a transform
    class Content : public juce::Component
    {
    public:
        void paint (juce::Graphics&) override;
        alpha::gui::StaticImageCache cache;
    };

    void timerCallback() override;
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void showPresetMenu();
    void setStatus (const juce::String& text);
    void refreshAll();

    AlphaSynthoxProcessor& processor;
    alpha::gui::AlphaLookAndFeel laf;
    juce::TooltipWindow tooltips { this, 600 };

    Content content;
    alpha::gui::LcdText lcd { 19.0f };
    juce::TextButton presetButton { "PRESETS" };
    juce::TextButton tabs[3] { juce::TextButton ("PERFORM"), juce::TextButton ("ENGINE"), juce::TextButton ("FX") };
    std::unique_ptr<alpha::gui::VuMeter> vu;

    std::unique_ptr<alpha::gui::PerformPage> performPage;
    std::unique_ptr<alpha::gui::EnginePage> enginePage;
    std::unique_ptr<alpha::gui::FxPage> fxPage;
    int currentPage = 0;

    int statusTicks = 0;
    std::unique_ptr<juce::FileChooser> chooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AlphaSynthoxEditor)
};
