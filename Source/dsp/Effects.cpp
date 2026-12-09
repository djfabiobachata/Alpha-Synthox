#include "Effects.h"

namespace alpha::dsp
{

namespace
{
    inline float pv (const ParamValues& p, P id) noexcept { return p[(size_t) id]; }
    inline bool pb (const ParamValues& p, P id) noexcept { return p[(size_t) id] > 0.5f; }
}

void EffectsChain::prepare (double newSampleRate, int maxBlockSize)
{
    sampleRate = newSampleRate;
    sr = (float) newSampleRate;
    maxBlock = std::max (1, maxBlockSize);

    oversampling = std::make_unique<juce::dsp::Oversampling<float>> (
        2, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false);
    oversampling->initProcessing ((size_t) maxBlock);

    const juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) maxBlock, 2 };
    chorus.prepare (spec);
    chorus.setCentreDelay (8.0f);
    chorus.setFeedback (0.0f);
    reverb.prepare (spec);
    comp.prepare (spec);
    comp.setAttack (15.0f);
    comp.setRelease (150.0f);

    const size_t delaySize = (size_t) (sampleRate * 4.0) + (size_t) maxBlock + 8;
    delayL.assign (delaySize, 0.0f);
    delayR.assign (delaySize, 0.0f);

    dryScratch.setSize (2, maxBlock, false, false, true);

    masterGain.reset (sampleRate, 0.03);
    width.reset (sampleRate, 0.05);
    compMakeup.reset (sampleRate, 0.05);
    reset();
}

void EffectsChain::reset()
{
    if (oversampling) oversampling->reset();
    chorus.reset();
    reverb.reset();
    comp.reset();
    lowShelf.reset();
    highShelf.reset();
    std::fill (delayL.begin(), delayL.end(), 0.0f);
    std::fill (delayR.begin(), delayR.end(), 0.0f);
    delayWrite = 0;
    delaySmoothed = 0.0f;
    delayLpL = delayLpR = 0.0f;
    driveFade = {};
    delayFade = {};
    chorusTail = reverbTail = 0;
}

void EffectsChain::processDrive (float* L, float* R, int n, const ParamValues& p)
{
    driveFade.setTarget (pb (p, P::Drive_On), n);
    if (! driveFade.active())
        return;

    dryScratch.copyFrom (0, 0, L, n);
    dryScratch.copyFrom (1, 0, R, n);

    float* chans[2] { L, R };
    juce::dsp::AudioBlock<float> block (chans, 2, (size_t) n);
    auto up = oversampling->processSamplesUp (block);

    const float amt = pv (p, P::Drive_Amt);
    const int type = (int) std::lround (pv (p, P::Drive_Type));
    const float g = 1.0f + amt * amt * 24.0f;
    const float makeup = 1.0f - 0.4f * amt;
    const auto& sine = SineTable::get();
    const float bits = std::exp2 (14.0f - amt * 11.0f);
    const float holdLen = 1.0f + amt * amt * 24.0f;

    for (size_t ch = 0; ch < up.getNumChannels(); ++ch)
    {
        float* d = up.getChannelPointer (ch);
        float counter = crushCounter;
        for (size_t i = 0; i < up.getNumSamples(); ++i)
        {
            const float x = d[i];
            switch (type)
            {
                case 0: d[i] = fastTanh (x * g) * makeup; break;
                case 1: d[i] = std::clamp (x * g, -0.8f, 0.8f) * makeup; break;
                case 2: d[i] = sine (x * (0.25f + amt * 1.5f)) * 0.8f; break;
                default:
                {
                    counter += 1.0f;
                    if (counter >= holdLen)
                    {
                        counter -= holdLen;
                        crushHold[ch] = std::round (x * bits) / bits;
                    }
                    d[i] = crushHold[ch];
                    break;
                }
            }
        }
        if (ch == up.getNumChannels() - 1)
            crushCounter = counter;
    }

    oversampling->processSamplesDown (block);

    const float mix = pv (p, P::Drive_Mix);
    const float* dL = dryScratch.getReadPointer (0);
    const float* dR = dryScratch.getReadPointer (1);
    for (int i = 0; i < n; ++i)
    {
        const float w = mix * std::clamp (driveFade.value, 0.0f, 1.0f);
        L[i] = dL[i] + (L[i] - dL[i]) * w;
        R[i] = dR[i] + (R[i] - dR[i]) * w;
        driveFade.value = std::clamp (driveFade.value + driveFade.step, 0.0f, 1.0f);
    }
    driveFade.step = 0.0f;
}

void EffectsChain::processDelay (float* L, float* R, int n, const ParamValues& p, double bpm)
{
    const bool on = pb (p, P::Delay_On);
    delayFade.setTarget (on, n);
    if (! delayFade.active())
        return;

    const int size = (int) delayL.size();
    const double beats = delayDivisionBeats ((int) std::lround (pv (p, P::Delay_Div)));
    const float target = juce::jlimit (16.0f, (float) size - (float) maxBlock - 4.0f,
                                       (float) (beats * 60.0 / std::max (20.0, bpm) * sampleRate));
    if (delaySmoothed <= 0.0f)
        delaySmoothed = target;

    const float fb = pv (p, P::Delay_Fb);
    const float mix = pv (p, P::Delay_Mix);
    const bool pp = pb (p, P::Delay_PP);
    const float lpc = 0.05f + 0.9f * pv (p, P::Delay_Tone);

    for (int i = 0; i < n; ++i)
    {
        delaySmoothed += (target - delaySmoothed) * 0.0008f;
        float pos = (float) delayWrite - delaySmoothed;
        if (pos < 0) pos += (float) size;
        const int i0 = (int) pos;
        const float fr = pos - (float) i0;
        const int i1 = i0 + 1 >= size ? 0 : i0 + 1;
        const float rl = delayL[(size_t) i0] + (delayL[(size_t) i1] - delayL[(size_t) i0]) * fr;
        const float rr = delayR[(size_t) i0] + (delayR[(size_t) i1] - delayR[(size_t) i0]) * fr;

        delayLpL += lpc * (rl - delayLpL);
        delayLpR += lpc * (rr - delayLpR);

        const float f = std::clamp (delayFade.value, 0.0f, 1.0f);
        const float inL = L[i] * f, inR = R[i] * f;
        float wL, wR;
        if (pp)
        {
            wL = (inL + inR) * 0.5f + fb * delayLpR;
            wR = fb * delayLpL;
        }
        else
        {
            wL = inL + fb * delayLpL;
            wR = inR + fb * delayLpR;
        }
        delayL[(size_t) delayWrite] = fastTanh (wL);
        delayR[(size_t) delayWrite] = fastTanh (wR);
        delayWrite = delayWrite + 1 >= size ? 0 : delayWrite + 1;

        L[i] += rl * mix * f;
        R[i] += rr * mix * f;
        delayFade.value = std::clamp (delayFade.value + delayFade.step, 0.0f, 1.0f);
    }
    delayFade.step = 0.0f;

    if (! on && delayFade.value <= 0.0f)
    {
        std::fill (delayL.begin(), delayL.end(), 0.0f);
        std::fill (delayR.begin(), delayR.end(), 0.0f);
        delayLpL = delayLpR = 0.0f;
        delaySmoothed = 0.0f;
    }
}

void EffectsChain::process (juce::AudioBuffer<float>& buffer, const ParamValues& p, double bpm)
{
    const int n = buffer.getNumSamples();
    if (n <= 0) return;
    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (1);

    // ---- Drive
    processDrive (L, R, n, p);

    // ---- EQ (always available, bypassed at 0 dB)
    const float lowDb = pv (p, P::Eq_Low), highDb = pv (p, P::Eq_High);
    if (std::abs (lowDb - lastLow) > 0.01f) { lowShelf.setShelf (false, 120.0f, lowDb, sr); lastLow = lowDb; }
    if (std::abs (highDb - lastHigh) > 0.01f) { highShelf.setShelf (true, 6000.0f, highDb, sr); lastHigh = highDb; }
    if (std::abs (lowDb) > 0.05f)
        for (int i = 0; i < n; ++i) { L[i] = lowShelf.process (L[i], 0); R[i] = lowShelf.process (R[i], 1); }
    if (std::abs (highDb) > 0.05f)
        for (int i = 0; i < n; ++i) { L[i] = highShelf.process (L[i], 0); R[i] = highShelf.process (R[i], 1); }

    float* chans[2] { L, R };
    juce::dsp::AudioBlock<float> block (chans, 2, (size_t) n);
    juce::dsp::ProcessContextReplacing<float> ctx (block);

    // ---- Chorus
    const bool chorusOn = pb (p, P::Chorus_On);
    if (chorusOn) chorusTail = (int) (sr * 0.1f);
    if (chorusOn || chorusTail > 0)
    {
        chorus.setRate (pv (p, P::Chorus_Rate));
        chorus.setDepth (pv (p, P::Chorus_Depth));
        chorus.setMix (chorusOn ? pv (p, P::Chorus_Mix) : 0.0f);
        chorus.process (ctx);
        if (! chorusOn)
        {
            chorusTail -= n;
            if (chorusTail <= 0) chorus.reset();
        }
    }

    // ---- Delay
    processDelay (L, R, n, p, bpm);

    // ---- Reverb
    const bool revOn = pb (p, P::Reverb_On);
    if (revOn) reverbTail = (int) (sr * 0.05f);
    if (revOn || reverbTail > 0)
    {
        juce::dsp::Reverb::Parameters rp;
        rp.roomSize = 0.3f + 0.69f * pv (p, P::Reverb_Size);
        rp.damping = pv (p, P::Reverb_Damp);
        rp.width = pv (p, P::Reverb_Width);
        rp.wetLevel = revOn ? pv (p, P::Reverb_Mix) * 0.6f : 0.0f;
        rp.dryLevel = 1.0f;
        rp.freezeMode = 0.0f;
        reverb.setParameters (rp);
        reverb.process (ctx);
        if (! revOn)
        {
            reverbTail -= n;
            if (reverbTail <= 0) reverb.reset();
        }
    }

    // ---- Glue compressor
    const float glue = pv (p, P::Comp_Amt);
    compMakeup.setTargetValue (juce::Decibels::decibelsToGain (glue * 7.0f));
    if (glue > 0.001f)
    {
        comp.setThreshold (-4.0f - glue * 22.0f);
        comp.setRatio (1.5f + glue * 4.0f);
        comp.process (ctx);
    }

    // ---- Width, master, safety clip
    width.setTargetValue (pv (p, P::Width));
    masterGain.setTargetValue (juce::Decibels::decibelsToGain (pv (p, P::Master), -60.0f));
    bool bad = false;
    for (int i = 0; i < n; ++i)
    {
        const float w = width.getNextValue();
        const float g = masterGain.getNextValue() * compMakeup.getNextValue();
        const float m = (L[i] + R[i]) * 0.5f;
        const float s = (L[i] - R[i]) * 0.5f * w;
        float l = (m + s) * g, r = (m - s) * g;
        auto clip = [] (float x)
        {
            const float a = std::abs (x);
            if (a <= 0.9f) return x;
            const float y = 0.9f + 0.1f * fastTanh ((a - 0.9f) * 10.0f) ;
            return x < 0 ? -std::min (y, 1.0f) : std::min (y, 1.0f);
        };
        l = clip (l);
        r = clip (r);
        bad |= ! (std::isfinite (l) && std::isfinite (r));
        L[i] = l;
        R[i] = r;
    }

    if (bad)
    {
        buffer.clear();
        reset();
    }
}

} // namespace alpha::dsp
