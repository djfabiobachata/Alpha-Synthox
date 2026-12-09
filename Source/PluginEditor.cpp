#include "PluginEditor.h"

using namespace alpha;
using namespace alpha::gui;

//==============================================================================
void AlphaSynthoxEditor::Content::paint (juce::Graphics& g)
{
    cache.draw (g, *this, [this] (juce::Graphics& ig)
    {
        const auto r = getLocalBounds().toFloat();
        ig.setGradientFill (juce::ColourGradient (juce::Colour (0xff130d1c), r.getCentreX(), r.getY(),
                                                  Colours::background, r.getCentreX(), r.getBottom(), false));
        ig.fillRect (r);

        // fine dot texture
        juce::Random rng (42);
        ig.setColour (juce::Colours::white.withAlpha (0.018f));
        for (int i = 0; i < 2500; ++i)
            ig.fillRect (rng.nextFloat() * r.getWidth(), rng.nextFloat() * r.getHeight(), 1.0f, 1.0f);

        // top bar
        const auto bar = juce::Rectangle<float> (6.0f, 4.0f, r.getWidth() - 12.0f, (float) topBarHeight - 6.0f);
        AlphaLookAndFeel::drawPanelFrame (ig, bar, {}, false);
        AlphaLookAndFeel::drawScrew (ig, { bar.getX() + 12.0f, bar.getY() + 12.0f }, 4.0f);
        AlphaLookAndFeel::drawScrew (ig, { bar.getX() + 12.0f, bar.getBottom() - 12.0f }, 4.0f);
        AlphaLookAndFeel::drawScrew (ig, { bar.getRight() - 12.0f, bar.getY() + 12.0f }, 4.0f);
        AlphaLookAndFeel::drawScrew (ig, { bar.getRight() - 12.0f, bar.getBottom() - 12.0f }, 4.0f);

        // logo
        auto logo = juce::Rectangle<float> (30.0f, 10.0f, 290.0f, 36.0f);
        const auto font = Fonts::displayFont (30.0f).withExtraKerningFactor (0.06f);
        ig.setFont (font);
        juce::GlyphArrangement ga;
        ga.addLineOfText (font, "ALPHA", logo.getX(), logo.getBottom() - 6.0f);
        const float alphaW = ga.getBoundingBox (0, -1, true).getWidth();
        ig.setColour (Colours::orange.withAlpha (0.25f));
        ig.drawText ("ALPHA", logo.translated (0, 1.5f), juce::Justification::centredLeft, false);
        for (float dx : { 0.0f, 0.5f, 1.0f })
        {
            ig.setColour (Colours::orange);
            ig.drawText ("ALPHA", logo.translated (dx, 0.0f), juce::Justification::centredLeft, false);
            ig.setColour (Colours::purple);
            ig.drawText ("SYNTHOX", logo.withTrimmedLeft (alphaW + 12.0f).translated (dx, 0.0f), juce::Justification::centredLeft, false);
        }
        ig.setColour (Colours::textDim);
        ig.setFont (Fonts::labelFont (13.0f).withExtraKerningFactor (0.25f));
        ig.drawText ("GENERATIVE GENRE SYNTHESIZER", juce::Rectangle<float> (31.0f, 44.0f, 290.0f, 14.0f),
                     juce::Justification::centredLeft, false);
    });
}

//==============================================================================
AlphaSynthoxEditor::AlphaSynthoxEditor (AlphaSynthoxProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&laf);
    setOpaque (true);

    auto status = [this] (const juce::String& s) { setStatus (s); };

    addAndMakeVisible (content);
    content.setBounds (0, 0, baseWidth, baseHeight);
    content.setOpaque (true);

    content.addAndMakeVisible (lcd);
    lcd.setBounds (330, 15, 372, 42);
    lcd.setTooltip ("Current sound. Click for presets.");
    lcd.onClick = [this] (const juce::MouseEvent&) { showPresetMenu(); };

    content.addAndMakeVisible (presetButton);
    presetButton.setBounds (710, 18, 86, 36);
    presetButton.setWantsKeyboardFocus (false);
    presetButton.onClick = [this] { showPresetMenu(); };

    for (int i = 0; i < 3; ++i)
    {
        content.addAndMakeVisible (tabs[i]);
        tabs[i].setBounds (804 + i * 70, 18, 66, 36);
        tabs[i].setClickingTogglesState (false);
        tabs[i].setWantsKeyboardFocus (false);
        tabs[i].onClick = [this, i] { showPage (i); };
    }

    vu = std::make_unique<VuMeter> (p);
    content.addAndMakeVisible (*vu);
    vu->setBounds (1016, 11, 72, 50);

    const juce::Rectangle<int> pageArea (0, topBarHeight, baseWidth, baseHeight - topBarHeight);
    performPage = std::make_unique<PerformPage> (p, status);
    enginePage = std::make_unique<EnginePage> (p.apvts, status);
    fxPage = std::make_unique<FxPage> (p, status);
    for (juce::Component* page : { (juce::Component*) performPage.get(), (juce::Component*) enginePage.get(), (juce::Component*) fxPage.get() })
    {
        content.addChildComponent (page);
        page->setBounds (pageArea);
    }
    showPage (0);

    processor.addChangeListener (this);
    refreshAll();

    const float scale = juce::jlimit (0.6f, 2.2f, processor.getUiScale());
    setResizable (true, true);
    setResizeLimits (juce::roundToInt (baseWidth * 0.6f), juce::roundToInt (baseHeight * 0.6f),
                     juce::roundToInt (baseWidth * 2.2f), juce::roundToInt (baseHeight * 2.2f));
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio ((double) baseWidth / (double) baseHeight);
    setSize (juce::roundToInt (baseWidth * scale), juce::roundToInt (baseHeight * scale));

    startTimerHz (30);
}

AlphaSynthoxEditor::~AlphaSynthoxEditor()
{
    stopTimer();
    processor.removeChangeListener (this);
    setLookAndFeel (nullptr);
}

void AlphaSynthoxEditor::paint (juce::Graphics& g)
{
    g.fillAll (Colours::background);
}

void AlphaSynthoxEditor::resized()
{
    const float scale = (float) getWidth() / (float) baseWidth;
    content.setTransform (juce::AffineTransform::scale (scale));
    processor.setUiScale (scale);
}

void AlphaSynthoxEditor::setUiScale (float scale)
{
    setSize (juce::roundToInt (baseWidth * scale), juce::roundToInt (baseHeight * scale));
}

void AlphaSynthoxEditor::showPage (int index)
{
    currentPage = index;
    performPage->setVisible (index == 0);
    enginePage->setVisible (index == 1);
    fxPage->setVisible (index == 2);
    for (int i = 0; i < 3; ++i)
        tabs[i].setToggleState (i == index, juce::dontSendNotification);
}

void AlphaSynthoxEditor::timerCallback()
{
    vu->update();
    if (currentPage == 0)
        performPage->getScope().update();

    if (statusTicks > 0 && --statusTicks == 0)
        lcd.setText (processor.getPatchName());
}

void AlphaSynthoxEditor::setStatus (const juce::String& text)
{
    lcd.setText (text, true);
    statusTicks = 45;
}

void AlphaSynthoxEditor::changeListenerCallback (juce::ChangeBroadcaster*)
{
    refreshAll();
}

void AlphaSynthoxEditor::refreshAll()
{
    statusTicks = 0;
    lcd.setText (processor.getPatchName());
    performPage->refresh();
    fxPage->refresh();
}

void AlphaSynthoxEditor::showPresetMenu()
{
    juce::PopupMenu menu;
    menu.addSectionHeader ("PRESETS");
    menu.addItem (1, "Save preset...");
    menu.addItem (2, "Load preset file...");
    menu.addItem (3, "Open preset folder");

    const auto files = AlphaSynthoxProcessor::getPresetFolder().findChildFiles (juce::File::findFiles, false, "*.asxpreset");
    juce::Array<juce::File> sorted (files);
    sorted.sort();
    if (! sorted.isEmpty())
    {
        menu.addSeparator();
        for (int i = 0; i < juce::jmin (200, sorted.size()); ++i)
            menu.addItem (1000 + i, sorted[i].getFileNameWithoutExtension());
    }

    juce::PopupMenu sizes;
    const float current = (float) getWidth() / (float) baseWidth;
    const float options[] = { 0.75f, 0.9f, 1.0f, 1.25f, 1.5f, 1.75f, 2.0f };
    for (int i = 0; i < (int) std::size (options); ++i)
        sizes.addItem (100 + i, juce::String (juce::roundToInt (options[i] * 100)) + "%", true,
                       std::abs (current - options[i]) < 0.02f);
    menu.addSeparator();
    menu.addSubMenu ("Interface size", sizes);

    juce::Component::SafePointer<AlphaSynthoxEditor> safe (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&presetButton),
        [safe, sorted, options] (int r)
        {
            auto* self = safe.getComponent();
            if (self == nullptr || r == 0) return;
            auto& proc = self->processor;

            if (r == 1)
            {
                self->chooser = std::make_unique<juce::FileChooser> ("Save preset",
                    AlphaSynthoxProcessor::getPresetFolder().getChildFile (juce::File::createLegalFileName (proc.getPatchName()) + ".asxpreset"),
                    "*.asxpreset");
                self->chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                                                | juce::FileBrowserComponent::warnAboutOverwriting,
                    [safe] (const juce::FileChooser& fc)
                    {
                        if (auto* s = safe.getComponent())
                        {
                            auto f = fc.getResult();
                            if (f != juce::File())
                                s->processor.savePreset (f.withFileExtension ("asxpreset"));
                        }
                    });
            }
            else if (r == 2)
            {
                self->chooser = std::make_unique<juce::FileChooser> ("Load preset", AlphaSynthoxProcessor::getPresetFolder(), "*.asxpreset");
                self->chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                    [safe] (const juce::FileChooser& fc)
                    {
                        if (auto* s = safe.getComponent())
                            if (fc.getResult().existsAsFile())
                                s->processor.loadPreset (fc.getResult());
                    });
            }
            else if (r == 3)
                AlphaSynthoxProcessor::getPresetFolder().startAsProcess();
            else if (r >= 100 && r < 100 + (int) std::size (options))
                self->setUiScale (options[r - 100]);
            else if (r >= 1000 && r - 1000 < sorted.size())
                proc.loadPreset (sorted[r - 1000]);
        });
}
