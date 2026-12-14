// Headless test & benchmark tool for Alpha Synthox.
//   AlphaSynthoxTests dsp            -> renders every genre x sound type, checks levels and CPU
//   AlphaSynthoxTests gui <outdir>   -> measures paint times and writes screenshots

#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <chrono>
#include <limits>

using namespace alpha;
using Clock = std::chrono::high_resolution_clock;

static double msSince (Clock::time_point t0)
{
    return std::chrono::duration<double, std::milli> (Clock::now() - t0).count();
}

static void setParam (AlphaSynthoxProcessor& p, P id, float value)
{
    auto* param = p.apvts.getParameter (spec (id).id);
    param->setValueNotifyingHost (param->convertTo0to1 (value));
}

struct RenderStats { double ms = 0; float peak = 0; float rms = 0; bool nan = false; int clipped = 0; };

static RenderStats renderPattern (AlphaSynthoxProcessor& proc, bool poly, double seconds, int block, double sr)
{
    RenderStats st;
    juce::AudioBuffer<float> buf (2, block);
    juce::MidiBuffer midi;
    const int total = (int) (seconds * sr);
    const int eighth = (int) (sr * 0.25);
    const int bassNotes[] = { 36, 36, 43, 41, 38, 36, 31, 34 };
    double sumSq = 0; long count = 0;

    for (int pos = 0; pos < total; pos += block)
    {
        midi.clear();
        const int n = juce::jmin (block, total - pos);
        buf.setSize (2, n, false, false, true);
        for (int i = 0; i < n; ++i)
        {
            const int s = pos + i;
            if (poly)
            {
                if (s == 0) for (int note : { 48, 52, 55, 59 }) midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 100), i);
                if (s == (int) (sr * 1.5)) for (int note : { 48, 52, 55, 59 }) midi.addEvent (juce::MidiMessage::noteOff (1, note), i);
            }
            else if (s % eighth == 0 && s < (int) (sr * 2.0))
            {
                const int k = s / eighth;
                if (k > 0) midi.addEvent (juce::MidiMessage::noteOff (1, bassNotes[(k - 1) % 8]), i);
                midi.addEvent (juce::MidiMessage::noteOn (1, bassNotes[k % 8], (juce::uint8) (90 + (k % 3) * 15)), i);
            }
            else if (s == (int) (sr * 2.0))
                midi.addEvent (juce::MidiMessage::noteOff (1, bassNotes[(s / eighth - 1) % 8]), i);
        }

        const auto t0 = Clock::now();
        proc.processBlock (buf, midi);
        st.ms += msSince (t0);

        for (int ch = 0; ch < 2; ++ch)
        {
            const float* d = buf.getReadPointer (ch);
            for (int i = 0; i < n; ++i)
            {
                if (! std::isfinite (d[i])) st.nan = true;
                const float a = std::abs (d[i]);
                st.peak = juce::jmax (st.peak, a);
                if (a > 0.98f) ++st.clipped;
                sumSq += (double) d[i] * d[i];
                ++count;
            }
        }
    }
    st.rms = (float) std::sqrt (sumSq / juce::jmax (1L, count));
    return st;
}

// ---- recovery from NaN / Inf ---------------------------------------------------------------
// A note every 250 ms for 4 s; at 2 s every voice is left with a NaN / Inf in its filter (what a
// numerical accident would leave). Returns the peak of the last second, -1 if a non-finite value
// came out. Before the fix the synth went silent (NaN) or stuck at full scale (Inf) for good.
static float recoveryRun (float poison, bool doPoison, int block)
{
    const double sr = 48000.0;
    AlphaSynthoxProcessor proc;
    proc.setPlayConfigDetails (0, 2, sr, 512);
    proc.prepareToPlay (sr, 512);
    juce::AudioBuffer<float> buf (2, block);
    juce::MidiBuffer midi;
    const int total = (int) (sr * 4.0), quarter = (int) (sr * 0.25), poisonAt = (int) (sr * 2.0);
    float peak = 0.0f;
    bool finite = true, poisoned = false;
    for (int pos = 0; pos < total; pos += block)
    {
        const int n = juce::jmin (block, total - pos);
        buf.setSize (2, n, false, false, true);
        midi.clear();
        for (int i = 0; i < n; ++i)
            if ((pos + i) % quarter == 0)
            {
                const int k = (pos + i) / quarter;
                if (k > 0) midi.addEvent (juce::MidiMessage::noteOff (1, 48 + ((k - 1) % 2) * 7), i);
                midi.addEvent (juce::MidiMessage::noteOn (1, 48 + (k % 2) * 7, (juce::uint8) 100), i);
            }
        if (doPoison && ! poisoned && pos + n > poisonAt)
        {
            proc.debugPoisonDspState (poison);
            poisoned = true;
        }
        proc.processBlock (buf, midi);
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < n; ++i)
            {
                const float v = buf.getSample (ch, i);
                if (! std::isfinite (v)) finite = false;
                else if (pos + i >= (int) (sr * 3.0)) peak = juce::jmax (peak, std::abs (v));
            }
    }
    return finite ? peak : -1.0f;
}

static int runRecovery()
{
    int failures = 0;
    std::printf ("== Recovery from NaN / Inf (the synth must not stay silent or stuck)\n");
    for (int block : { 64, 512 })
    {
        const float clean = recoveryRun (0.0f, false, block);
        for (float poison : { std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity() })
        {
            const float bad = recoveryRun (poison, true, block);
            const double diffDb = 20.0 * std::log10 (juce::jmax (1.0e-9f, bad) / juce::jmax (1.0e-9f, clean));
            const bool ok = bad > 0.0f && std::abs (diffDb) < 3.0;
            if (! ok) ++failures;
            std::printf ("  %s block %4d, %s in the voices: peak after %.3f (clean run %.3f)\n",
                         ok ? "ok:  " : "FAIL:", block, std::isnan (poison) ? "NaN" : "Inf", bad, clean);
        }
    }
    return failures;
}

static int runDsp()
{
    const double sr = 48000.0;
    AlphaSynthoxProcessor proc;
    proc.setPlayConfigDetails (0, 2, sr, 512);
    proc.prepareToPlay (sr, 512);

    const int numGenres = genreNames().size(), numTypes = typeNames().size();
    double worstRtf = 0, sumRtf = 0;
    juce::String worstName;
    int failures = 0, n = 0;

    for (int g = 0; g < numGenres; ++g)
        for (int t = 0; t < numTypes; ++t)
        {
            setParam (proc, P::Gen_Genre, (float) g);
            setParam (proc, P::Gen_Type, (float) t);
            proc.generate();
            proc.prepareToPlay (sr, 512);   // resets voices & fx between patches

            const bool poly = (int) std::lround (proc.apvts.getRawParameterValue ("voice_mode")->load()) == 0;
            const int block = (n % 3 == 0) ? 256 : (n % 3 == 1 ? 37 : 1024);   // includes a block larger than prepared
            const auto st = renderPattern (proc, poly, 3.0, block, sr);
            const double rtf = st.ms / 3000.0;
            sumRtf += rtf; ++n;
            if (rtf > worstRtf) { worstRtf = rtf; worstName = proc.getPatchName(); }

            const bool silent = st.peak < 0.02f;
            const bool hot = st.clipped > 2000;
            if (st.nan || silent || hot)
            {
                ++failures;
                std::printf ("PROBLEM %-45s peak %.3f rms %.4f clipped %d nan %d\n", proc.getPatchName().toRawUTF8(),
                             st.peak, st.rms, st.clipped, (int) st.nan);
            }
            if (g >= 32)
                std::printf ("  %-45s peak %.3f  rms %.4f  clip %5d  cpu %.2f%%\n", proc.getPatchName().toRawUTF8(), st.peak, st.rms, st.clipped, rtf * 100.0);
        }

    std::printf ("\nPatches rendered: %d, problems: %d\n", n, failures);
    std::printf ("Average CPU (one core, realtime %%): %.2f%%\n", sumRtf / n * 100.0);
    std::printf ("Worst patch: %s  %.2f%%\n", worstName.toRawUTF8(), worstRtf * 100.0);

    // Stress: 12 voices, 7+7 unison, every effect on
    setParam (proc, P::Gen_Type, 6.0f);
    proc.generate();
    for (auto id : { P::OscA_Voices, P::OscB_Voices }) setParam (proc, id, 7.0f);
    setParam (proc, P::OscB_On, 1.0f);
    for (auto id : { P::Drive_On, P::Chorus_On, P::Delay_On, P::Reverb_On }) setParam (proc, id, 1.0f);
    setParam (proc, P::Comp_Amt, 0.5f);
    proc.prepareToPlay (sr, 512);
    juce::AudioBuffer<float> buf (2, 256);
    juce::MidiBuffer midi;
    for (int k = 0; k < 12; ++k) midi.addEvent (juce::MidiMessage::noteOn (1, 40 + k * 3, (juce::uint8) 100), 0);
    proc.processBlock (buf, midi);
    midi.clear();
    const auto t0 = Clock::now();
    const int blocks = (int) (sr * 3.0 / 256);
    for (int i = 0; i < blocks; ++i) proc.processBlock (buf, midi);
    std::printf ("Stress (12 voices x 14 oscillators + all FX): %.2f%% CPU of one core\n", msSince (t0) / 3000.0 * 100.0);

    failures += runRecovery();

    return failures == 0 ? 0 : 1;
}

static int runGui (const juce::File& outDir)
{
    outDir.createDirectory();
    AlphaSynthoxProcessor proc;
    proc.setPlayConfigDetails (0, 2, 48000.0, 512);
    proc.prepareToPlay (48000.0, 512);
    std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditorAndMakeActive());
    auto* editor = dynamic_cast<AlphaSynthoxEditor*> (ed.get());

    // feed some audio for the scope / meter
    juce::AudioBuffer<float> buf (2, 512);
    juce::MidiBuffer midi;
    midi.addEvent (juce::MidiMessage::noteOn (1, 36, (juce::uint8) 110), 0);
    for (int i = 0; i < 20; ++i) { proc.processBlock (buf, midi); midi.clear(); }

    const char* pageNames[] = { "perform", "engine", "fx" };
    for (float scale : { 1.0f, 2.0f })
    {
        editor->setUiScale (scale);
        for (int page = 0; page < 3; ++page)
        {
            editor->showPage (page);
            auto t0 = Clock::now();
            auto img = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f);
            const double cold = msSince (t0);
            t0 = Clock::now();
            for (int i = 0; i < 10; ++i)
                img = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f);
            const double warm = msSince (t0) / 10.0;
            std::printf ("scale %.1f  page %-8s full repaint: first %.1f ms, cached %.2f ms\n", scale, pageNames[page], cold, warm);

            juce::PNGImageFormat png;
            auto f = outDir.getChildFile (juce::String ("page_") + pageNames[page] + "_" + juce::String ((int) (scale * 100)) + ".png");
            f.deleteFile();
            if (auto os = f.createOutputStream())
                png.writeImageToStream (img, *os);
        }
    }

    // Single knob drag repaint (what happens 60x per second while turning a knob)
    editor->setUiScale (1.0f);
    editor->showPage (1);
    juce::Slider* slider = nullptr;
    std::function<void (juce::Component&)> find = [&] (juce::Component& c)
    {
        for (auto* ch : c.getChildren())
        {
            if (slider == nullptr && ch->isVisible() && editor->getLocalArea (ch, ch->getLocalBounds()).getWidth() > 0)
                if (auto* s = dynamic_cast<juce::Slider*> (ch)) { slider = s; return; }
            find (*ch);
        }
    };
    find (*editor);
    if (slider != nullptr)
    {
        const auto area = editor->getLocalArea (slider, slider->getLocalBounds());
        auto t0 = Clock::now();
        for (int i = 0; i < 200; ++i)
        {
            slider->setValue (slider->getMinimum() + (slider->getMaximum() - slider->getMinimum()) * (i % 100) / 100.0);
            auto img = editor->createComponentSnapshot (area, true, 1.0f);
        }
        std::printf ("knob repaint (area %dx%d): %.3f ms\n", area.getWidth(), area.getHeight(), msSince (t0) / 200.0);
    }

    // Scope + meter refresh with live audio (30 fps in the plugin)
    editor->showPage (0);
    alpha::gui::ScopeView* scope = nullptr;
    std::function<void (juce::Component&)> findScope = [&] (juce::Component& c)
    {
        for (auto* ch : c.getChildren())
        {
            if (auto* s = dynamic_cast<alpha::gui::ScopeView*> (ch)) scope = s;
            findScope (*ch);
        }
    };
    findScope (*editor);
    if (scope != nullptr)
    {
        const auto area = editor->getLocalArea (scope, scope->getLocalBounds());
        midi.addEvent (juce::MidiMessage::noteOn (1, 48, (juce::uint8) 110), 0);
        double total = 0;
        for (int i = 0; i < 100; ++i)
        {
            proc.processBlock (buf, midi);
            midi.clear();
            auto t0 = Clock::now();
            scope->update();
            auto img = editor->createComponentSnapshot (area, true, 1.0f);
            total += msSince (t0);
        }
        std::printf ("scope frame (update + repaint %dx%d): %.3f ms\n", area.getWidth(), area.getHeight(), total / 100.0);
    }
    return 0;
}

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::String mode = argc > 1 ? argv[1] : "dsp";
    if (mode == "gui")
        return runGui (juce::File::getCurrentWorkingDirectory().getChildFile (argc > 2 ? argv[2] : "shots"));
    return runDsp();
}
