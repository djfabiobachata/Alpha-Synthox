#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Parameters.h"
#include "dsp/SynthEngine.h"
#include "dsp/Effects.h"
#include "gen/PatchGenerator.h"

class AlphaSynthoxProcessor : public juce::AudioProcessor,
                              public juce::ChangeBroadcaster
{
public:
    AlphaSynthoxProcessor();
    ~AlphaSynthoxProcessor() override = default;

    // AudioProcessor ------------------------------------------------------------
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Alpha Synthox"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return getPatchName(); }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Generator / patch management (message thread) -----------------------------
    void generate();                 // uses the current genre / type selection
    void vary (float amount = 0.5f);
    bool canGoBack() const noexcept { return historyIndex > 0; }
    bool canGoForward() const noexcept { return historyIndex + 1 < (int) history.size(); }
    void goBack();
    void goForward();

    bool savePreset (const juce::File& file);
    bool loadPreset (const juce::File& file);
    static juce::File getPresetFolder();

    juce::String getPatchName() const;
    juce::String getMacroName (int index) const;
    alpha::MacroMap getMacroMap() const;

    float getUiScale() const noexcept { return uiScale.load(); }
    void setUiScale (float s) noexcept { uiScale.store (s); }

    // Visualisation data (lock free, written by the audio thread) -------------
    static constexpr int scopeSize = 2048;
    void copyScope (float* dest, int num) const noexcept;
    float getOutputLevel() const noexcept { return outputLevel.load (std::memory_order_relaxed); }
    int getScopeWritePosition() const noexcept { return scopeWrite.load (std::memory_order_acquire); }

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;

   #if ALPHA_TEST_BUILD
    void debugPoisonDspState (float value) noexcept { engine.debugPoison (value); }
    int getRecoveries() const noexcept { return recoveries; }
   #endif

private:
    struct Snapshot
    {
        std::array<float, (size_t) alpha::numParams> values {};
        alpha::MacroMap macros;
        juce::String name;
    };

    Snapshot captureSnapshot() const;
    void applySnapshot (const Snapshot& s);
    void pushHistory (const Snapshot& s);
    static void normaliseLoudness (Snapshot& s);
    void setMacroMap (const alpha::MacroMap& m);
    juce::ValueTree macrosToTree() const;
    void macrosFromTree (const juce::ValueTree& t);

    std::array<juce::RangedAudioParameter*, (size_t) alpha::numParams> params {};
    std::array<std::atomic<float>*, (size_t) alpha::numParams> raw {};

    alpha::dsp::SynthEngine engine;
    alpha::dsp::EffectsChain effects;
    int recoveries = 0;   // self-healing after a NaN / Inf (diagnostics, tests)
    alpha::dsp::ParamValues values {};
    juce::AudioBuffer<float> scratch;
    juce::MidiBuffer chunkMidi;
    int maxBlock = 512;

    // macro map shared with the audio thread
    mutable juce::SpinLock macroLock;
    alpha::MacroMap macroMap;
    alpha::MacroMap audioMacroMap;
    std::atomic<bool> macroMapDirty { true };

    mutable juce::SpinLock nameLock;
    juce::String patchName { "Init" };

    std::vector<Snapshot> history;
    int historyIndex = -1;
    juce::int64 seedCounter;

    std::atomic<float> uiScale { 1.0f };

    float scope[scopeSize] {};
    std::atomic<int> scopeWrite { 0 };
    std::atomic<float> outputLevel { 0.0f };
    int scopeDecimator = 0;

    JUCE_DECLARE_WEAK_REFERENCEABLE (AlphaSynthoxProcessor)
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AlphaSynthoxProcessor)
};
