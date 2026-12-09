#include "Panels.h"
#include "../PluginProcessor.h"

namespace alpha::gui
{

//==============================================================================
Panel& Page::addPanel (const juce::String& title, juce::Rectangle<int> bounds)
{
    auto* p = panels.add (new Panel (title));
    p->setBounds (bounds);
    addAndMakeVisible (p);
    return *p;
}

Knob& Page::addKnob (Panel& panel, P param, const juce::String& label)
{
    auto* k = new Knob (state, param, label, onStatus);
    controls.add (k);
    panel.addAndMakeVisible (k);
    return *k;
}

LedToggle& Page::addToggle (Panel& panel, P param, const juce::String& label)
{
    auto* t = new LedToggle (state, param, label);
    controls.add (t);
    panel.addAndMakeVisible (t);
    return *t;
}

ChoiceDisplay& Page::addChoice (Panel& panel, P param, const juce::String& caption, float textHeight)
{
    auto* c = new ChoiceDisplay (state, param, caption, textHeight);
    controls.add (c);
    panel.addAndMakeVisible (c);
    return *c;
}

void Page::row (juce::Rectangle<int> area, std::initializer_list<juce::Component*> items, int gap)
{
    const int n = (int) items.size();
    if (n == 0) return;
    const int w = (area.getWidth() - gap * (n - 1)) / n;
    int x = area.getX();
    for (auto* c : items)
    {
        c->setBounds (x, area.getY(), w, area.getHeight());
        x += w + gap;
    }
}

void Page::rowWidths (juce::Rectangle<int> area, std::initializer_list<std::pair<juce::Component*, int>> items, int gap)
{
    int x = area.getX();
    for (auto& [c, w] : items)
    {
        c->setBounds (x, area.getY(), w, area.getHeight());
        x += w + gap;
    }
}

//==============================================================================
PerformPage::PerformPage (AlphaSynthoxProcessor& p, StatusCallback status)
    : Page (p.apvts, std::move (status)), processor (p)
{
    // ---- Generator
    auto& gen = addPanel ("GENERATOR", { 12, 8, 330, 440 });
    {
        auto c = gen.getContentArea();
        auto& genre = addChoice (gen, P::Gen_Genre, "GENRE", 22.0f);
        genre.setBounds (c.removeFromTop (66));
        c.removeFromTop (8);
        auto& type = addChoice (gen, P::Gen_Type, "SOUND", 22.0f);
        type.setBounds (c.removeFromTop (66));
        c.removeFromTop (16);

        gen.addAndMakeVisible (generateButton);
        generateButton.setBounds (c.removeFromTop (138));
        generateButton.setTooltip ("Create a new sound for the selected genre and sound type");
        generateButton.onClick = [this] { processor.generate(); };
        c.removeFromTop (16);

        auto buttons = c.removeFromTop (40);
        for (auto* b : { &backButton, &varyButton, &nextButton })
        {
            gen.addAndMakeVisible (*b);
            b->setWantsKeyboardFocus (false);
        }
        rowWidths (buttons, { { &backButton, 60 }, { &varyButton, buttons.getWidth() - 132 }, { &nextButton, 60 } });
        backButton.setTooltip ("Previous sound");
        nextButton.setTooltip ("Next sound");
        varyButton.setTooltip ("Create a variation of the current sound");
        backButton.onClick = [this] { processor.goBack(); };
        nextButton.onClick = [this] { processor.goForward(); };
        varyButton.onClick = [this] { processor.vary (0.5f); };
    }

    // ---- Macros
    auto& mac = addPanel ("MACROS", { 352, 8, 430, 440 });
    {
        auto c = mac.getContentArea().reduced (6, 4);
        auto top = c.removeFromTop (c.getHeight() / 2);
        auto& m1 = addKnob (mac, P::Macro1, "MACRO 1");
        auto& m2 = addKnob (mac, P::Macro2, "MACRO 2");
        auto& m3 = addKnob (mac, P::Macro3, "MACRO 3");
        auto& m4 = addKnob (mac, P::Macro4, "MACRO 4");
        row (top.reduced (0, 4), { &m1, &m2 }, 16);
        row (c.reduced (0, 4), { &m3, &m4 }, 16);
        macros[0] = &m1; macros[1] = &m2; macros[2] = &m3; macros[3] = &m4;
        for (auto* m : macros) m->setMaxDiameter (1000);
    }

    // ---- XY + scope
    auto& xyPanel = addPanel ("XY PERFORM", { 792, 8, 296, 290 });
    xy = new XYPad (state, onStatus);
    controls.add (xy);
    xyPanel.addAndMakeVisible (xy);
    xy->setBounds (xyPanel.getContentArea());

    auto& scopePanel = addPanel ("SCOPE", { 792, 306, 296, 142 });
    scope = new ScopeView (p);
    controls.add (scope);
    scopePanel.addAndMakeVisible (scope);
    scope->setBounds (scopePanel.getContentArea());

    // ---- Play
    auto& play = addPanel ("PLAY", { 12, 456, 1076, 186 });
    {
        auto c = play.getContentArea();
        auto left = c.removeFromLeft (230);
        auto& mode = addChoice (play, P::Voice_Mode, "VOICE MODE", 16.0f);
        mode.setBounds (left.removeFromTop (52));
        left.removeFromTop (4);
        auto& glide = addKnob (play, P::Glide, "GLIDE");
        auto& bend = addKnob (play, P::Bend_Range, "BEND");
        auto& master = addKnob (play, P::Master, "MASTER");
        row (left, { &glide, &bend, &master }, 4);
        c.removeFromLeft (12);
        keyboard = std::make_unique<StyledKeyboard> (p.keyboardState);
        play.addAndMakeVisible (*keyboard);
        keyboard->setBounds (c);
        keyboard->setKeyWidth ((float) c.getWidth() / 29.5f);
    }

    refresh();
}

void PerformPage::refresh()
{
    for (int i = 0; i < numMacros; ++i)
        macros[i]->setLabel (processor.getMacroName (i));
    xy->setAxisNames (processor.getMacroName (0), processor.getMacroName (1));
    backButton.setEnabled (processor.canGoBack());
    nextButton.setEnabled (processor.canGoForward());
}

//==============================================================================
EnginePage::EnginePage (juce::AudioProcessorValueTreeState& s, StatusCallback status) : Page (s, std::move (status))
{
    auto oscPanel = [this] (const juce::String& title, juce::Rectangle<int> bounds, int o)
    {
        auto op = [o] (P a) { return o == 0 ? a : (P) ((int) a + ((int) P::OscB_On - (int) P::OscA_On)); };
        auto& panel = addPanel (title, bounds);
        auto c = panel.getContentArea();
        auto strip = c.removeFromTop (28);
        auto& on = addToggle (panel, op (P::OscA_On), "ON");
        auto& mode = addChoice (panel, op (P::OscA_Mode), {}, 15.0f);
        rowWidths (strip, { { &on, 70 }, { &mode, 170 } }, 10);
        c.removeFromTop (4);
        auto r1 = c.removeFromTop (c.getHeight() / 2);
        row (r1, { &addKnob (panel, op (P::OscA_Level), "LEVEL"), &addKnob (panel, op (P::OscA_Shape), "SHAPE"),
                   &addKnob (panel, op (P::OscA_Tone), "TONE"), &addKnob (panel, op (P::OscA_Oct), "OCTAVE"),
                   &addKnob (panel, op (P::OscA_Semi), "SEMI") });
        row (c, { &addKnob (panel, op (P::OscA_Fine), "FINE"), &addKnob (panel, op (P::OscA_Voices), "UNISON"),
                  &addKnob (panel, op (P::OscA_Detune), "DETUNE"), &addKnob (panel, op (P::OscA_Spread), "SPREAD"),
                  &addKnob (panel, op (P::OscA_Pan), "PAN") });
        auto* shapeKnob = dynamic_cast<Knob*> (controls[controls.size() - 9]);
        auto* toneKnob = dynamic_cast<Knob*> (controls[controls.size() - 8]);
        auto* att = new ModeLabeller (state, op (P::OscA_Mode), shapeKnob, toneKnob);
        labellers.add (att);
    };
    oscPanel ("OSCILLATOR A", { 12, 8, 533, 224 }, 0);
    oscPanel ("OSCILLATOR B", { 555, 8, 533, 224 }, 1);

    // Sub + noise
    {
        auto& panel = addPanel ("SUB / NOISE", { 12, 240, 236, 198 });
        auto c = panel.getContentArea();
        auto strip = c.removeFromTop (26);
        auto& subOct = addChoice (panel, P::Sub_Oct, {}, 14.0f);
        rowWidths (strip, { { &subOct, 110 } });
        c.removeFromTop (4);
        auto r1 = c.removeFromTop (c.getHeight() / 2);
        row (r1, { &addKnob (panel, P::Sub_Level, "SUB"), &addKnob (panel, P::Sub_Shape, "SUB SHAPE") });
        row (c, { &addKnob (panel, P::Noise_Level, "NOISE"), &addKnob (panel, P::Noise_Color, "COLOR") });
    }
    // Filter
    {
        auto& panel = addPanel ("FILTER", { 258, 240, 416, 198 });
        auto c = panel.getContentArea();
        auto strip = c.removeFromTop (26);
        auto& type = addChoice (panel, P::Flt_Type, {}, 14.0f);
        rowWidths (strip, { { &type, 140 } });
        c.removeFromTop (6);
        row (c, { &addKnob (panel, P::Flt_Cutoff, "CUTOFF"), &addKnob (panel, P::Flt_Res, "RES"),
                  &addKnob (panel, P::Flt_Drive, "DRIVE"), &addKnob (panel, P::Flt_Env, "ENV"),
                  &addKnob (panel, P::Flt_Key, "KEY"), &addKnob (panel, P::Flt_Vel, "VEL") }, 2);
    }
    // Pitch env
    {
        auto& panel = addPanel ("PITCH ENV", { 684, 240, 176, 198 });
        auto c = panel.getContentArea().reduced (0, 18);
        row (c, { &addKnob (panel, P::PEnv_Amt, "AMOUNT"), &addKnob (panel, P::PEnv_Time, "TIME") });
    }
    // Voice
    {
        auto& panel = addPanel ("VOICE", { 870, 240, 218, 198 });
        auto c = panel.getContentArea();
        auto& mode = addChoice (panel, P::Voice_Mode, {}, 14.0f);
        mode.setBounds (c.removeFromTop (26));
        c.removeFromTop (6);
        row (c, { &addKnob (panel, P::Glide, "GLIDE"), &addKnob (panel, P::Bend_Range, "BEND") });
    }
    // Envelopes
    {
        auto& panel = addPanel ("FILTER ENVELOPE", { 12, 446, 330, 196 });
        auto c = panel.getContentArea().reduced (0, 10);
        row (c, { &addKnob (panel, P::FEnv_A, "ATTACK"), &addKnob (panel, P::FEnv_D, "DECAY"),
                  &addKnob (panel, P::FEnv_S, "SUSTAIN"), &addKnob (panel, P::FEnv_R, "RELEASE") });
    }
    {
        auto& panel = addPanel ("AMP ENVELOPE", { 352, 446, 380, 196 });
        auto c = panel.getContentArea().reduced (0, 10);
        row (c, { &addKnob (panel, P::AEnv_A, "ATTACK"), &addKnob (panel, P::AEnv_D, "DECAY"),
                  &addKnob (panel, P::AEnv_S, "SUSTAIN"), &addKnob (panel, P::AEnv_R, "RELEASE"),
                  &addKnob (panel, P::Amp_Vel, "VELOCITY") });
    }
    // LFO
    {
        auto& panel = addPanel ("LFO", { 742, 446, 346, 196 });
        auto c = panel.getContentArea();
        auto strip = c.removeFromTop (26);
        auto& shape = addChoice (panel, P::Lfo_Shape, {}, 13.0f);
        auto& div = addChoice (panel, P::Lfo_Div, {}, 13.0f);
        auto& sync = addToggle (panel, P::Lfo_Sync, "SYNC");
        auto& retrig = addToggle (panel, P::Lfo_Retrig, "RTRG");
        rowWidths (strip, { { &shape, 100 }, { &div, 76 }, { &sync, 68 }, { &retrig, 70 } }, 4);
        c.removeFromTop (6);
        row (c, { &addKnob (panel, P::Lfo_Rate, "RATE"), &addKnob (panel, P::Lfo_Pitch, "PITCH"),
                  &addKnob (panel, P::Lfo_Cutoff, "CUTOFF"), &addKnob (panel, P::Lfo_Amp, "AMP"),
                  &addKnob (panel, P::Lfo_ShapeMod, "SHAPE") }, 2);
    }
}

//==============================================================================
FxPage::FxPage (AlphaSynthoxProcessor& p, StatusCallback status) : Page (p.apvts, std::move (status)), processor (p)
{
    {
        auto& panel = addPanel ("DRIVE", { 12, 8, 420, 224 });
        auto c = panel.getContentArea();
        auto strip = c.removeFromTop (28);
        auto& on = addToggle (panel, P::Drive_On, "ON");
        auto& type = addChoice (panel, P::Drive_Type, {}, 15.0f);
        rowWidths (strip, { { &on, 70 }, { &type, 140 } }, 10);
        c.removeFromTop (8);
        row (c.reduced (30, 0), { &addKnob (panel, P::Drive_Amt, "AMOUNT"), &addKnob (panel, P::Drive_Mix, "MIX") }, 20);
    }
    {
        auto& panel = addPanel ("EQ", { 442, 8, 220, 224 });
        auto c = panel.getContentArea().reduced (0, 18);
        row (c, { &addKnob (panel, P::Eq_Low, "LOW"), &addKnob (panel, P::Eq_High, "HIGH") });
    }
    {
        auto& panel = addPanel ("CHORUS", { 672, 8, 416, 224 });
        auto c = panel.getContentArea();
        auto strip = c.removeFromTop (28);
        auto& on = addToggle (panel, P::Chorus_On, "ON");
        rowWidths (strip, { { &on, 70 } });
        c.removeFromTop (8);
        row (c, { &addKnob (panel, P::Chorus_Rate, "RATE"), &addKnob (panel, P::Chorus_Depth, "DEPTH"),
                  &addKnob (panel, P::Chorus_Mix, "MIX") }, 10);
    }
    {
        auto& panel = addPanel ("DELAY", { 12, 240, 540, 198 });
        auto c = panel.getContentArea();
        auto strip = c.removeFromTop (26);
        auto& on = addToggle (panel, P::Delay_On, "ON");
        auto& pp = addToggle (panel, P::Delay_PP, "PING-PONG");
        auto& div = addChoice (panel, P::Delay_Div, {}, 14.0f);
        rowWidths (strip, { { &on, 70 }, { &pp, 120 }, { &div, 110 } }, 10);
        c.removeFromTop (6);
        row (c, { &addKnob (panel, P::Delay_Fb, "FEEDBACK"), &addKnob (panel, P::Delay_Mix, "MIX"),
                  &addKnob (panel, P::Delay_Tone, "TONE") }, 10);
    }
    {
        auto& panel = addPanel ("REVERB", { 562, 240, 526, 198 });
        auto c = panel.getContentArea();
        auto strip = c.removeFromTop (26);
        auto& on = addToggle (panel, P::Reverb_On, "ON");
        rowWidths (strip, { { &on, 70 } });
        c.removeFromTop (6);
        row (c, { &addKnob (panel, P::Reverb_Size, "SIZE"), &addKnob (panel, P::Reverb_Damp, "DAMPING"),
                  &addKnob (panel, P::Reverb_Width, "WIDTH"), &addKnob (panel, P::Reverb_Mix, "MIX") }, 6);
    }
    {
        auto& panel = addPanel ("MASTER", { 12, 446, 420, 196 });
        auto c = panel.getContentArea().reduced (0, 10);
        row (c, { &addKnob (panel, P::Comp_Amt, "GLUE"), &addKnob (panel, P::Width, "WIDTH"),
                  &addKnob (panel, P::Master, "VOLUME") }, 10);
    }
    {
        auto& panel = addPanel ("MACRO MAP", { 442, 446, 646, 196 });
        mapPanel = &panel;
        panel.paintExtras = [this, &panel] (juce::Graphics& g)
        {
            const auto map = processor.getMacroMap();
            auto c = panel.getContentArea();
            const int colW = c.getWidth() / 2;
            for (int m = 0; m < numMacros; ++m)
            {
                auto cell = juce::Rectangle<int> (c.getX() + (m % 2) * colW, c.getY() + (m / 2) * (c.getHeight() / 2),
                                                  colW - 8, c.getHeight() / 2);
                g.setColour (Colours::orange);
                g.setFont (Fonts::labelFont (16.0f));
                g.drawText (juce::String (m + 1) + "  " + processor.getMacroName (m), cell.removeFromTop (20),
                            juce::Justification::centredLeft, false);
                g.setFont (Fonts::labelFont (14.0f, false));
                const auto& slot = map.slots[m];
                for (int t = 0; t < slot.numTargets; ++t)
                {
                    const int idx = slot.target[t];
                    if (idx < 0 || idx >= numParams) continue;
                    const float d = slot.depth[t];
                    g.setColour (Colours::text.withAlpha (0.8f));
                    g.drawText (juce::String (spec (idx).name), cell.removeFromTop (17).withTrimmedLeft (18),
                                juce::Justification::centredLeft, false);
                    g.setColour (d >= 0 ? Colours::purple : Colours::amber);
                    g.drawText ((d >= 0 ? "+" : "") + juce::String (juce::roundToInt (d * 100.0f)) + "%",
                                cell.withY (cell.getY() - 17).withHeight (17), juce::Justification::centredRight, false);
                }
            }
        };
    }
}

void FxPage::refresh()
{
    if (mapPanel != nullptr)
        mapPanel->invalidateCache();
}

} // namespace alpha::gui
