#pragma once

#include <juce_dsp/juce_dsp.h>
#include "DspUtil.h"
#include "SynthEngine.h"

namespace alpha::dsp
{

// Post-synth effect chain: Drive -> EQ -> Chorus -> Delay -> Reverb -> Glue -> Width -> Master -> Safety clip
class EffectsChain
{
public:
    void prepare (double sampleRate, int maxBlockSize);
    void reset();
    void process (juce::AudioBuffer<float>& buffer, const ParamValues& p, double bpm);

private:
    struct Fade
    {
        float value = 0.0f, step = 0.0f;
        void setTarget (bool on, int numSamples) noexcept
        {
            const float target = on ? 1.0f : 0.0f;
            step = (target - value) / (float) std::max (1, numSamples);
        }
        bool active() const noexcept { return value > 0.0f || step > 0.0f; }
    };

    void processDrive (float* L, float* R, int n, const ParamValues& p);
    void processDelay (float* L, float* R, int n, const ParamValues& p, double bpm);

    double sampleRate = 44100.0;
    float sr = 44100.0f;
    int maxBlock = 512;

    // Drive with 2x oversampling
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;
    Fade driveFade;
    float crushHold[2] { 0, 0 };
    float crushCounter = 0;

    // EQ
    Biquad lowShelf, highShelf;
    float lastLow = 1000.0f, lastHigh = 1000.0f;

    // Chorus / Reverb
    juce::dsp::Chorus<float> chorus;
    bool chorusWasOn = false;
    int chorusTail = 0;
    juce::dsp::Reverb reverb;
    int reverbTail = 0;

    // Delay
    std::vector<float> delayL, delayR;
    int delayWrite = 0;
    float delaySmoothed = 0.0f;
    float delayLpL = 0.0f, delayLpR = 0.0f;
    Fade delayFade;

    // Glue compressor
    juce::dsp::Compressor<float> comp;
    juce::SmoothedValue<float> compMakeup { 1.0f };

    juce::SmoothedValue<float> masterGain { 0.5f };
    juce::SmoothedValue<float> width { 1.0f };

    juce::AudioBuffer<float> dryScratch;
};

} // namespace alpha::dsp
