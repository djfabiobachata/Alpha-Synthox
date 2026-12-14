#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include "DspUtil.h"
#include "../Parameters.h"
#include <vector>

namespace alpha::dsp
{

using ParamValues = std::array<float, (size_t) numParams>;

struct HostTiming
{
    double bpm = 120.0;
    double ppq = 0.0;
    bool playing = false;
    bool hasPpq = false;
};

class SynthEngine
{
public:
    static constexpr int maxVoices = 12;
    static constexpr int maxUnison = 7;
    static constexpr int subBlock = 32;

    SynthEngine();

    void prepare (double sampleRate);
    void reset();

    // Renders (adds) audio into the buffer, handling the MIDI events sample-accurately
    void render (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi,
                 const ParamValues& params, const HostTiming& timing);

    int getNumActiveVoices() const noexcept;

   #if ALPHA_TEST_BUILD
    /** Tests only: leave every voice's filter in the state a numerical accident would. */
    void debugPoison (float value) noexcept
    {
        for (auto& v : voices)
        {
            v.svfL1.ic1 = v.svfR1.ic1 = value;
            for (auto& o : v.osc) o.dcY = value;
        }
    }
   #endif

private:
    struct OscState
    {
        float phase[maxUnison] {};
        float modPhase[maxUnison] {};
        // Karplus-Strong string
        std::vector<float> line;
        int writePos = 0;
        float loopLp = 0.0f, excLp = 0.0f, dcX = 0.0f, dcY = 0.0f;
        int exciteRemaining = 0;
        int exciteLength = 1;
    };

    struct Voice
    {
        int note = -1;
        float velocity = 0.0f;
        bool gate = false;
        bool sustained = false;
        uint64_t age = 0;
        float pitch = 60.0f, targetPitch = 60.0f;
        float pitchEnvLevel = 0.0f;
        Envelope amp, filt;
        OscState osc[2];
        float subPhase = 0.0f;
        float noiseLp = 0.0f;
        Random rng;
        Svf svfL1, svfL2, svfR1, svfR2;
        bool isActive() const noexcept { return amp.isActive(); }
    };

    struct OscBlock
    {
        bool on = false;
        int mode = 0;
        int voices = 1;
        float level = 0, shape = 0, tone = 0;
        float inc[maxUnison] {};
        float gainL[maxUnison] {}, gainR[maxUnison] {};
        float fmRatio = 1, fmIndex = 0;
        float ksDelay = 100, ksFeedback = 0.99f, ksLoopCoef = 0.5f, ksExcCoef = 0.5f;
    };

    void handleMidi (const juce::MidiMessage& m, const ParamValues& p);
    void noteOn (int note, float velocity, const ParamValues& p);
    void noteOff (int note, const ParamValues& p);
    void allNotesOff (bool hard);
    void startVoice (Voice& v, int note, float velocity, bool retrigger, bool glideFromLast, const ParamValues& p);
    void exciteStrings (Voice& v, const ParamValues& p);

    void renderVoices (float* L, float* R, int start, int num, const ParamValues& p, float lfoValue);
    void renderVoice (Voice& v, float* L, float* R, int start, int num, const ParamValues& p, float lfoValue);
    float advanceLfo (int numSamples, const ParamValues& p);

    double sampleRate = 44100.0;
    float sr = 44100.0f;
    Voice voices[maxVoices];
    uint64_t voiceCounter = 0;

    // mono / legato note stack
    int heldNotes[32] {};
    float heldVel[32] {};
    int numHeld = 0;
    float lastPitch = 60.0f;

    bool sustainPedal = false;
    float pitchBend = 0.0f;   // -1..1
    float modWheel = 0.0f;    // 0..1

    // global LFO
    double lfoPhase = 0.0;
    float lfoSH = 0.0f;
    Random lfoRng { 0xBADC0DEu };
    HostTiming timing;

    EnvCoefs ampCoefs, filtCoefs;
    const SineTable& sine;
};

} // namespace alpha::dsp
