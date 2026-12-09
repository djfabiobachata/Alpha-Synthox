#include "SynthEngine.h"

namespace alpha::dsp
{

namespace
{
    constexpr int ksSize = 16384;
    constexpr int ksMask = ksSize - 1;
    constexpr float fmRatios[] = { 0.5f, 1.0f, 1.5f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f, 9.0f, 11.0f, 14.0f };
    constexpr float sqrt2 = 1.41421356f;

    inline float pv (const ParamValues& p, P id) noexcept { return p[(size_t) id]; }
    inline int pi (const ParamValues& p, P id) noexcept { return (int) std::lround (p[(size_t) id]); }
    inline bool pb (const ParamValues& p, P id) noexcept { return p[(size_t) id] > 0.5f; }

    inline float wrap01 (float x) noexcept { return x >= 1.0f ? x - 1.0f : x; }
}

SynthEngine::SynthEngine() : sine (SineTable::get())
{
    uint32_t seed = 0x9E3779B9u;
    for (auto& v : voices)
    {
        for (auto& o : v.osc)
            o.line.assign ((size_t) ksSize, 0.0f);
        v.rng = Random (seed);
        seed = seed * 1664525u + 1013904223u;
    }
}

void SynthEngine::prepare (double newSampleRate)
{
    sampleRate = newSampleRate > 0 ? newSampleRate : 44100.0;
    sr = (float) sampleRate;
    reset();
}

void SynthEngine::reset()
{
    for (auto& v : voices)
    {
        v.amp.reset();
        v.filt.reset();
        v.note = -1;
        v.gate = false;
        v.sustained = false;
        v.svfL1.reset(); v.svfL2.reset(); v.svfR1.reset(); v.svfR2.reset();
        for (auto& o : v.osc)
        {
            std::fill (o.line.begin(), o.line.end(), 0.0f);
            o.loopLp = o.excLp = o.dcX = o.dcY = 0.0f;
            o.exciteRemaining = 0;
        }
    }
    numHeld = 0;
    sustainPedal = false;
    pitchBend = 0.0f;
    lfoPhase = 0.0;
}

int SynthEngine::getNumActiveVoices() const noexcept
{
    int n = 0;
    for (auto& v : voices)
        n += v.isActive() ? 1 : 0;
    return n;
}

//==============================================================================
void SynthEngine::render (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi,
                          const ParamValues& p, const HostTiming& t)
{
    timing = t;
    const int numSamples = buffer.getNumSamples();
    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (buffer.getNumChannels() > 1 ? 1 : 0);

    ampCoefs.set (pv (p, P::AEnv_A), pv (p, P::AEnv_D), pv (p, P::AEnv_S), pv (p, P::AEnv_R), sr);
    filtCoefs.set (pv (p, P::FEnv_A), pv (p, P::FEnv_D), pv (p, P::FEnv_S), pv (p, P::FEnv_R), sr);

    if (pb (p, P::Lfo_Sync) && timing.playing && timing.hasPpq)
    {
        const double beats = lfoDivisionBeats (pi (p, P::Lfo_Div));
        lfoPhase = std::fmod (timing.ppq / beats, 1.0);
        if (lfoPhase < 0) lfoPhase += 1.0;
    }

    auto renderRange = [&] (int from, int to)
    {
        while (from < to)
        {
            const int n = std::min (subBlock, to - from);
            const float lfo = advanceLfo (n, p);
            renderVoices (L, R, from, n, p, lfo);
            from += n;
        }
    };

    int pos = 0;
    for (const auto meta : midi)
    {
        const int evPos = juce::jlimit (0, numSamples, meta.samplePosition);
        renderRange (pos, evPos);
        pos = evPos;
        handleMidi (meta.getMessage(), p);
    }
    renderRange (pos, numSamples);
}

float SynthEngine::advanceLfo (int numSamples, const ParamValues& p)
{
    double rateHz = pv (p, P::Lfo_Rate);
    if (pb (p, P::Lfo_Sync))
        rateHz = (timing.bpm / 60.0) / lfoDivisionBeats (pi (p, P::Lfo_Div));

    const float ph = (float) lfoPhase;
    float value = 0.0f;
    switch (pi (p, P::Lfo_Shape))
    {
        case 0: value = sine (ph); break;
        case 1: value = 1.0f - 4.0f * std::abs (ph - 0.5f); break;
        case 2: value = 1.0f - 2.0f * ph; break;
        case 3: value = ph < 0.5f ? 1.0f : -1.0f; break;
        default: value = lfoSH; break;
    }

    lfoPhase += rateHz * numSamples / sampleRate;
    if (lfoPhase >= 1.0)
    {
        lfoPhase -= std::floor (lfoPhase);
        lfoSH = lfoRng.nextBipolar();
    }
    return value;
}

//==============================================================================
void SynthEngine::handleMidi (const juce::MidiMessage& m, const ParamValues& p)
{
    if (m.isNoteOn())
        noteOn (m.getNoteNumber(), m.getFloatVelocity(), p);
    else if (m.isNoteOff())
        noteOff (m.getNoteNumber(), p);
    else if (m.isPitchWheel())
        pitchBend = (float) (m.getPitchWheelValue() - 8192) / 8192.0f;
    else if (m.isSustainPedalOn())
        sustainPedal = true;
    else if (m.isSustainPedalOff())
    {
        sustainPedal = false;
        for (auto& v : voices)
            if (v.sustained)
            {
                v.sustained = false;
                bool stillHeld = false;
                for (int i = 0; i < numHeld; ++i)
                    stillHeld |= heldNotes[i] == v.note;
                if (! stillHeld)
                {
                    v.gate = false;
                    v.amp.noteOff();
                    v.filt.noteOff();
                }
            }
    }
    else if (m.isController() && m.getControllerNumber() == 1)
        modWheel = (float) m.getControllerValue() / 127.0f;
    else if (m.isAllNotesOff())
        allNotesOff (false);
    else if (m.isAllSoundOff())
        allNotesOff (true);
}

void SynthEngine::allNotesOff (bool hard)
{
    numHeld = 0;
    for (auto& v : voices)
    {
        v.gate = false;
        v.sustained = false;
        if (hard) v.amp.reset();
        else { v.amp.noteOff(); v.filt.noteOff(); }
    }
}

void SynthEngine::exciteStrings (Voice& v, const ParamValues& p)
{
    for (int o = 0; o < 2; ++o)
    {
        const int base = o == 0 ? (int) P::OscA_On : (int) P::OscB_On;
        const auto off = [base] (P id) { return (size_t) (base + ((int) id - (int) P::OscA_On)); };
        if (std::lround (p[off (P::OscA_Mode)]) != 1)
            continue;
        const float note = (float) v.note + 12.0f * p[off (P::OscA_Oct)] + p[off (P::OscA_Semi)];
        const float period = sr / std::max (5.0f, midiToHz (note));
        v.osc[o].exciteRemaining = juce::jlimit (2, ksSize - 8, (int) period);
        v.osc[o].exciteLength = v.osc[o].exciteRemaining;
    }
}

void SynthEngine::startVoice (Voice& v, int note, float velocity, bool retrigger, bool glideFromLast,
                              const ParamValues& p)
{
    const bool wasActive = v.isActive();
    v.note = note;
    v.velocity = velocity;
    v.gate = true;
    v.sustained = false;
    v.age = ++voiceCounter;
    v.targetPitch = (float) note;

    if (glideFromLast)
        v.pitch = wasActive && pi (p, P::Voice_Mode) != 0 ? v.pitch : lastPitch;
    else
        v.pitch = (float) note;

    if (retrigger)
    {
        if (! wasActive)
        {
            v.svfL1.reset(); v.svfL2.reset(); v.svfR1.reset(); v.svfR2.reset();
            for (int o = 0; o < 2; ++o)
            {
                const int voicesOsc = (int) std::lround (p[(size_t) (o == 0 ? P::OscA_Voices : P::OscB_Voices)]);
                for (int u = 0; u < maxUnison; ++u)
                {
                    v.osc[o].phase[u] = voicesOsc <= 1 ? 0.0f : v.rng.nextUnipolar();
                    v.osc[o].modPhase[u] = 0.0f;
                }
            }
            v.subPhase = 0.0f;
        }
        v.amp.noteOn();
        v.filt.noteOn();
        v.pitchEnvLevel = 1.0f;
        exciteStrings (v, p);
    }
}

void SynthEngine::noteOn (int note, float velocity, const ParamValues& p)
{
    const int mode = pi (p, P::Voice_Mode);
    const bool glide = pv (p, P::Glide) > 0.0005f;

    if (pb (p, P::Lfo_Retrig) && numHeld == 0 && ! (pb (p, P::Lfo_Sync) && timing.playing))
        lfoPhase = 0.0;

    if (mode == 0)
    {
        Voice* target = nullptr;
        for (auto& v : voices)
            if (v.isActive() && v.note == note) { target = &v; break; }

        if (target == nullptr)
            for (auto& v : voices)
                if (! v.isActive()) { target = &v; break; }

        if (target == nullptr)
        {
            // steal: quietest released voice first, otherwise the oldest one
            float best = 10.0f;
            for (auto& v : voices)
                if (! v.gate && v.amp.level < best) { best = v.amp.level; target = &v; }
            if (target == nullptr)
            {
                uint64_t oldest = UINT64_MAX;
                for (auto& v : voices)
                    if (v.age < oldest) { oldest = v.age; target = &v; }
            }
        }

        if (numHeld < 32) { heldNotes[numHeld] = note; heldVel[numHeld] = velocity; ++numHeld; }
        startVoice (*target, note, velocity, true, glide, p);
        lastPitch = (float) note;
        return;
    }

    // Mono / Legato
    for (int i = 0; i < numHeld; ++i)
        if (heldNotes[i] == note)
        {
            for (int j = i; j < numHeld - 1; ++j) { heldNotes[j] = heldNotes[j + 1]; heldVel[j] = heldVel[j + 1]; }
            --numHeld;
            break;
        }
    const bool wasHeld = numHeld > 0;
    if (numHeld < 32) { heldNotes[numHeld] = note; heldVel[numHeld] = velocity; ++numHeld; }

    // release any stray poly voices when running monophonic
    for (int i = 1; i < maxVoices; ++i)
        if (voices[i].gate) { voices[i].gate = false; voices[i].amp.noteOff(); voices[i].filt.noteOff(); }

    Voice& v = voices[0];
    if (mode == 2 && wasHeld && v.isActive())
    {
        v.note = note;
        v.targetPitch = (float) note;
        v.gate = true;
        if (! glide) v.pitch = (float) note;
    }
    else
    {
        startVoice (v, note, velocity, true, glide && (mode == 1 || wasHeld), p);
    }
    lastPitch = (float) note;
}

void SynthEngine::noteOff (int note, const ParamValues& p)
{
    for (int i = 0; i < numHeld; ++i)
        if (heldNotes[i] == note)
        {
            for (int j = i; j < numHeld - 1; ++j) { heldNotes[j] = heldNotes[j + 1]; heldVel[j] = heldVel[j + 1]; }
            --numHeld;
            break;
        }

    const int mode = pi (p, P::Voice_Mode);
    if (mode == 0)
    {
        for (auto& v : voices)
            if (v.note == note && v.gate)
            {
                if (sustainPedal) v.sustained = true;
                else { v.gate = false; v.amp.noteOff(); v.filt.noteOff(); }
            }
        return;
    }

    Voice& v = voices[0];
    if (v.note != note || ! v.gate)
        return;

    if (numHeld > 0)
    {
        const int back = heldNotes[numHeld - 1];
        v.note = back;
        v.targetPitch = (float) back;
        if (pv (p, P::Glide) <= 0.0005f) v.pitch = (float) back;
        lastPitch = (float) back;
    }
    else if (sustainPedal)
        v.sustained = true;
    else
    {
        v.gate = false;
        v.amp.noteOff();
        v.filt.noteOff();
    }
}

//==============================================================================
void SynthEngine::renderVoices (float* L, float* R, int start, int num, const ParamValues& p, float lfo)
{
    for (auto& v : voices)
        if (v.isActive())
            renderVoice (v, L, R, start, num, p, lfo);
}

void SynthEngine::renderVoice (Voice& v, float* L, float* R, int start, int num, const ParamValues& p, float lfo)
{
    const float n = (float) num;

    // ---- pitch: glide, pitch envelope, LFO, bend
    const float glideTime = pv (p, P::Glide);
    if (glideTime > 0.0005f)
        v.pitch += (v.targetPitch - v.pitch) * (1.0f - std::exp (-n * 3.0f / (glideTime * sr)));
    else
        v.pitch = v.targetPitch;

    const float penv = pv (p, P::PEnv_Amt) * v.pitchEnvLevel;
    v.pitchEnvLevel *= std::exp (-n * 3.0f / (std::max (0.002f, pv (p, P::PEnv_Time)) * sr));

    const float lfoPitchAmt = pv (p, P::Lfo_Pitch);
    const float vibrato = (lfoPitchAmt * lfoPitchAmt * 12.0f + modWheel * 0.5f) * lfo;
    const float basePitch = v.pitch + penv + vibrato + pitchBend * pv (p, P::Bend_Range);

    // ---- oscillator block setup
    struct Osc
    {
        bool on; int mode; int voices; float level;
        float inc[maxUnison]; float gL[maxUnison]; float gR[maxUnison];
        int seg; float segFrac; float pw;
        float fmRatio, fmIndex;
        float ksDelay, ksFb, ksLoop, ksExc, ksExcAmp;
    } osc[2];

    const float fenvAtStart = v.filt.level;

    for (int o = 0; o < 2; ++o)
    {
        const int base = o == 0 ? (int) P::OscA_On : (int) P::OscB_On;
        auto get = [&] (P id) { return p[(size_t) (base + ((int) id - (int) P::OscA_On))]; };
        auto& s = osc[o];
        s.level = get (P::OscA_Level);
        s.on = get (P::OscA_On) > 0.5f && s.level > 0.0001f;
        if (! s.on) continue;

        s.mode = (int) std::lround (get (P::OscA_Mode));
        const float oscPitch = basePitch + 12.0f * get (P::OscA_Oct) + get (P::OscA_Semi) + get (P::OscA_Fine) * 0.01f;
        const float f = juce::jlimit (1.0f, sr * 0.45f, midiToHz (oscPitch));
        const float shape = juce::jlimit (0.0f, 1.0f, get (P::OscA_Shape) + lfo * pv (p, P::Lfo_ShapeMod) * 0.5f);
        const float tone = get (P::OscA_Tone);
        const float pan = get (P::OscA_Pan);

        if (s.mode == 1)
        {
            s.voices = 1;
            const float a = 0.06f + 0.92f * std::pow (shape, 1.3f);
            s.ksLoop = a;
            s.ksDelay = juce::jlimit (2.0f, (float) ksSize - 8.0f, sr / f - (1.0f - a) / a);
            const float t60 = 0.08f + tone * tone * 10.0f;
            s.ksFb = std::pow (0.001f, 1.0f / (t60 * f));
            s.ksExc = juce::jlimit (0.02f, 1.0f, 0.05f + 0.95f * shape * (0.6f + 0.4f * v.velocity));
            s.ksExcAmp = 0.7f / std::sqrt (s.ksExc / (2.0f - s.ksExc));
            const float ang = (pan + 1.0f) * 0.25f * juce::MathConstants<float>::pi;
            s.gL[0] = std::cos (ang) * sqrt2 * s.level;
            s.gR[0] = std::sin (ang) * sqrt2 * s.level;
            continue;
        }

        s.voices = juce::jlimit (1, maxUnison, (int) std::lround (get (P::OscA_Voices)));
        const float detuneCents = std::pow (get (P::OscA_Detune), 1.6f) * 60.0f;
        const float spread = get (P::OscA_Spread);
        const float norm = s.level / std::sqrt ((float) s.voices);
        for (int u = 0; u < s.voices; ++u)
        {
            const float off = s.voices == 1 ? 0.0f : 2.0f * (float) u / (float) (s.voices - 1) - 1.0f;
            s.inc[u] = f * std::exp2 (off * detuneCents / 1200.0f) / sr;
            const float pos = juce::jlimit (-1.0f, 1.0f, pan + off * spread);
            const float ang = (pos + 1.0f) * 0.25f * juce::MathConstants<float>::pi;
            s.gL[u] = std::cos (ang) * sqrt2 * norm;
            s.gR[u] = std::sin (ang) * sqrt2 * norm;
        }

        if (s.mode == 0)
        {
            const float seg = shape * 3.0f;
            s.seg = std::min (2, (int) seg);
            s.segFrac = seg - (float) s.seg;
            s.pw = 0.5f - tone * 0.45f;
        }
        else
        {
            s.fmRatio = fmRatios[juce::jlimit (0, 12, (int) std::lround (tone * 12.0f))];
            s.fmIndex = shape * shape * 1.3f * (0.3f + 0.7f * fenvAtStart);
        }
    }

    // ---- sub & noise
    const float subLevel = pv (p, P::Sub_Level);
    const float subInc = midiToHz (basePitch - 12.0f * (1 + pi (p, P::Sub_Oct))) / sr;
    const float subShape = pv (p, P::Sub_Shape);
    const float noiseLevel = pv (p, P::Noise_Level);
    const float noiseColor = pv (p, P::Noise_Color);
    const float noiseCoef = 0.02f + 0.96f * noiseColor;

    // ---- filter
    const int fType = pi (p, P::Flt_Type);
    const float lfoCut = pv (p, P::Lfo_Cutoff);
    const float octaves = pv (p, P::Flt_Env) * fenvAtStart * 7.0f
                        + pv (p, P::Flt_Key) * (v.pitch - 60.0f) / 12.0f
                        + lfo * lfoCut * lfoCut * 4.0f
                        + pv (p, P::Flt_Vel) * (v.velocity - 0.7f) * 3.0f;
    const float cutoff = juce::jlimit (16.0f, sr * 0.47f, pv (p, P::Flt_Cutoff) * std::exp2 (octaves));
    const float g = std::tan (juce::MathConstants<float>::pi * cutoff / sr);
    const float res = pv (p, P::Flt_Res);
    const float k1 = 1.414f - 1.38f * res;
    const float k2 = 1.414f - 0.6f * res;
    v.svfL1.setCoefs (g, k1); v.svfR1.setCoefs (g, k1);
    v.svfL2.setCoefs (g, k2); v.svfR2.setCoefs (g, k2);

    const float drive = pv (p, P::Flt_Drive);
    const float preGain = 1.0f + drive * 8.0f;
    const float postGain = 1.0f / (1.0f + drive * 2.0f);
    const bool useDrive = drive > 0.001f;

    // ---- amplitude
    const float velGain = 1.0f - pv (p, P::Amp_Vel) * (1.0f - v.velocity);
    const float trem = 1.0f - pv (p, P::Lfo_Amp) * 0.9f * (0.5f + 0.5f * lfo);
    const float outGain = velGain * trem * 0.5f;

    for (int i = 0; i < num; ++i)
    {
        float sL = 0.0f, sR = 0.0f;

        for (int o = 0; o < 2; ++o)
        {
            auto& s = osc[o];
            if (! s.on) continue;
            auto& st = v.osc[o];

            if (s.mode == 0)
            {
                for (int u = 0; u < s.voices; ++u)
                {
                    const float ph = st.phase[u];
                    const float dt = s.inc[u];
                    auto wave = [&] (int w) -> float
                    {
                        switch (w)
                        {
                            case 0: return sine (ph);
                            case 1: return 4.0f * std::abs (ph - 0.5f) - 1.0f;
                            case 2: return 2.0f * ph - 1.0f - polyBlep (ph, dt);
                            default:
                            {
                                float sq = ph < s.pw ? 1.0f : -1.0f;
                                sq += polyBlep (ph, dt);
                                float p2 = ph + 1.0f - s.pw;
                                p2 -= std::floor (p2);
                                return sq - polyBlep (p2, dt);
                            }
                        }
                    };
                    const float a = wave (s.seg);
                    const float smp = s.segFrac > 0.0001f ? a + (wave (s.seg + 1) - a) * s.segFrac : a;
                    st.phase[u] = wrap01 (ph + dt);
                    sL += smp * s.gL[u];
                    sR += smp * s.gR[u];
                }
            }
            else if (s.mode == 2)
            {
                for (int u = 0; u < s.voices; ++u)
                {
                    const float mod = sine (st.modPhase[u]);
                    const float smp = sine (st.phase[u] + s.fmIndex * mod);
                    st.phase[u] = wrap01 (st.phase[u] + s.inc[u]);
                    float mp = st.modPhase[u] + s.inc[u] * s.fmRatio;
                    st.modPhase[u] = mp - std::floor (mp);
                    sL += smp * s.gL[u];
                    sR += smp * s.gR[u];
                }
            }
            else
            {
                const float pos = (float) st.writePos - s.ksDelay;
                const float fl = std::floor (pos);
                const int i0 = (int) fl;
                const float fr = pos - fl;
                const float y = st.line[(size_t) (i0 & ksMask)] * (1.0f - fr) + st.line[(size_t) ((i0 + 1) & ksMask)] * fr;
                st.loopLp += s.ksLoop * (y - st.loopLp);
                float in = 0.0f;
                if (st.exciteRemaining > 0)
                {
                    st.excLp += s.ksExc * (v.rng.nextBipolar() - st.excLp);
                    const float w = sine (0.5f * (float) st.exciteRemaining / (float) st.exciteLength);
                    in = st.excLp * s.ksExcAmp * w;
                    --st.exciteRemaining;
                }
                const float nv = in + st.loopLp * s.ksFb;
                st.line[(size_t) st.writePos] = nv;
                st.writePos = (st.writePos + 1) & ksMask;
                const float outv = nv - st.dcX + 0.995f * st.dcY;
                st.dcX = nv;
                st.dcY = outv;
                sL += outv * s.gL[0];
                sR += outv * s.gR[0];
            }
        }

        if (subLevel > 0.0001f)
        {
            const float sp = v.subPhase;
            float sq = sp < 0.5f ? 1.0f : -1.0f;
            sq += polyBlep (sp, subInc);
            float p2 = sp + 0.5f;
            p2 -= std::floor (p2);
            sq -= polyBlep (p2, subInc);
            const float sub = (sine (sp) + (sq * 0.7f - sine (sp)) * subShape) * subLevel;
            v.subPhase = wrap01 (sp + subInc);
            sL += sub;
            sR += sub;
        }

        if (noiseLevel > 0.0001f)
        {
            const float w = v.rng.nextBipolar();
            v.noiseLp += noiseCoef * (w - v.noiseLp);
            const float nz = (noiseColor < 0.5f ? v.noiseLp : w + (w - v.noiseLp) * (noiseColor - 0.5f)) * noiseLevel * 0.6f;
            sL += nz;
            sR += nz;
        }

        if (useDrive)
        {
            sL = fastTanh (sL * preGain) * postGain;
            sR = fastTanh (sR * preGain) * postGain;
        }

        float lpL, bpL, hpL, lpR, bpR, hpR;
        v.svfL1.tick (sL, lpL, bpL, hpL);
        v.svfR1.tick (sR, lpR, bpR, hpR);
        float oL, oR;
        switch (fType)
        {
            case 0:
            {
                float b2, h2;
                v.svfL2.tick (lpL, oL, b2, h2);
                v.svfR2.tick (lpR, oR, b2, h2);
                break;
            }
            case 1: oL = lpL; oR = lpR; break;
            case 2: oL = bpL * (0.6f + k1); oR = bpR * (0.6f + k1); break;
            case 3: oL = hpL; oR = hpR; break;
            default: oL = lpL + hpL; oR = lpR + hpR; break;
        }

        const float env = v.amp.next (ampCoefs) * outGain;
        v.filt.next (filtCoefs);

        L[start + i] += oL * env;
        R[start + i] += oR * env;
    }

    if (! v.amp.isActive())
    {
        v.gate = false;
        v.sustained = false;
        v.note = -1;
    }
}

} // namespace alpha::dsp
