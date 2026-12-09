#include "PatchGenerator.h"

namespace alpha
{

namespace
{
    enum Genre
    {
        Trap, Drill, HipHop, BoomBap, RnB, Pop, FutureBass, Dubstep, Riddim, DnB, LiquidDnB, House,
        DeepHouse, TechHouse, Techno, MelodicTechno, Trance, Psytrance, Hardstyle, Synthwave, LoFi,
        Afrobeats, Amapiano, Reggaeton, Dancehall, Moombahton, Phonk, UKGarage, Funk, Disco, Ambient,
        Cinematic, Bachata, Salsa, NumGenres
    };

    enum Type { TBass, TSub, T808, TReese, TPluck, TLead, TPad, TKeys, TBrass, TBell, NumTypes };

    struct Traits { float bright, grit, width, space, motion, punch, glide, detune, warmth; };

    const Traits traits[NumGenres] = {
        { .55f, .50f, .50f, .35f, .20f, .80f, .70f, .30f, .40f }, // Trap
        { .50f, .50f, .50f, .30f, .20f, .80f, .90f, .30f, .40f }, // Drill
        { .45f, .35f, .40f, .35f, .15f, .70f, .30f, .25f, .70f }, // Hip Hop
        { .35f, .40f, .30f, .30f, .10f, .60f, .20f, .20f, .90f }, // Boom Bap
        { .50f, .15f, .60f, .50f, .25f, .50f, .40f, .30f, .80f }, // R&B
        { .65f, .20f, .70f, .50f, .30f, .60f, .20f, .35f, .50f }, // Pop
        { .75f, .35f, .90f, .60f, .60f, .60f, .30f, .70f, .30f }, // Future Bass
        { .60f, .90f, .50f, .30f, .95f, .70f, .20f, .60f, .10f }, // Dubstep
        { .55f, .95f, .30f, .20f, .95f, .80f, .10f, .40f, .10f }, // Riddim
        { .60f, .70f, .60f, .40f, .60f, .70f, .30f, .80f, .30f }, // Drum & Bass
        { .55f, .30f, .70f, .60f, .45f, .50f, .30f, .50f, .60f }, // Liquid DnB
        { .60f, .30f, .50f, .40f, .35f, .70f, .10f, .40f, .60f }, // House
        { .45f, .20f, .50f, .50f, .30f, .50f, .15f, .30f, .80f }, // Deep House
        { .50f, .45f, .40f, .35f, .45f, .80f, .05f, .30f, .50f }, // Tech House
        { .45f, .60f, .50f, .45f, .60f, .80f, .05f, .35f, .30f }, // Techno
        { .55f, .30f, .80f, .70f, .55f, .60f, .10f, .50f, .40f }, // Melodic Techno
        { .75f, .30f, .90f, .70f, .50f, .60f, .10f, .80f, .30f }, // Trance
        { .70f, .50f, .50f, .40f, .70f, .90f, .00f, .20f, .20f }, // Psytrance
        { .70f, .90f, .70f, .50f, .30f, .95f, .00f, .60f, .10f }, // Hardstyle
        { .55f, .25f, .70f, .60f, .35f, .60f, .20f, .50f, .90f }, // Synthwave
        { .30f, .35f, .40f, .45f, .40f, .40f, .30f, .30f, 1.0f }, // Lo-Fi
        { .55f, .20f, .50f, .45f, .35f, .60f, .25f, .30f, .70f }, // Afrobeats
        { .50f, .30f, .50f, .50f, .30f, .80f, .20f, .30f, .60f }, // Amapiano
        { .50f, .35f, .50f, .35f, .30f, .80f, .30f, .30f, .50f }, // Reggaeton
        { .50f, .35f, .50f, .40f, .30f, .75f, .30f, .30f, .60f }, // Dancehall
        { .60f, .55f, .50f, .40f, .50f, .80f, .30f, .50f, .40f }, // Moombahton
        { .45f, .75f, .40f, .40f, .35f, .85f, .60f, .30f, .50f }, // Phonk
        { .55f, .40f, .50f, .45f, .55f, .70f, .30f, .40f, .50f }, // UK Garage
        { .60f, .35f, .40f, .35f, .45f, .80f, .30f, .20f, .90f }, // Funk
        { .65f, .20f, .60f, .50f, .35f, .70f, .15f, .35f, .80f }, // Disco
        { .45f, .10f, 1.0f, .95f, .60f, .20f, .20f, .60f, .70f }, // Ambient
        { .50f, .40f, .90f, .85f, .50f, .50f, .20f, .60f, .60f }, // Cinematic
        { .55f, .10f, .60f, .45f, .30f, .60f, .50f, .25f, .95f }, // Bachata
        { .60f, .10f, .50f, .35f, .25f, .80f, .20f, .20f, 1.0f }, // Salsa
    };

    const char* adjectives[] = { "Velvet", "Midnight", "Golden", "Neon", "Dusty", "Liquid", "Crimson", "Hollow",
                                 "Electric", "Silk", "Rusty", "Cosmic", "Tropical", "Smoky", "Glass", "Warm",
                                 "Wild", "Lunar", "Solar", "Deep", "Sweet", "Dark", "Shiny", "Rolling" };
    const char* nouns[] = { "Groove", "Pulse", "Heart", "Storm", "Night", "Wave", "Echo", "Ember", "Drift",
                            "Shadow", "Bloom", "Motion", "Engine", "Spark", "Tide", "Fever", "Dream",
                            "Rhythm", "Dance", "Kiss", "Street", "Fire", "Moon", "Soul" };

    struct Builder
    {
        GeneratedPatch& patch;
        juce::Random& rng;

        void set (P p, float v)
        {
            const auto& s = spec (p);
            patch.values[(size_t) p] = juce::jlimit (s.minV, s.maxV, v);
        }
        void setOn (P p, bool on) { set (p, on ? 1.0f : 0.0f); }
        float get (P p) const { return patch.values[(size_t) p]; }

        float r (float lo, float hi) { return lo + (hi - lo) * rng.nextFloat(); }
        int ri (int lo, int hi) { return lo + rng.nextInt (hi - lo + 1); }
        bool chance (float probability) { return rng.nextFloat() < probability; }
        template <typename T> T pick (std::initializer_list<T> items)
        {
            return *(items.begin() + rng.nextInt ((int) items.size()));
        }

        // Oscillator helpers: osc 0 = A, osc 1 = B
        static P oscParam (int osc, P aParam)
        {
            return osc == 0 ? aParam : (P) ((int) aParam + ((int) P::OscB_On - (int) P::OscA_On));
        }
        void osc (int o, int mode, float level, float shape, float tone, int voices = 1,
                  float detune = 0.0f, float spread = 0.5f, int oct = 0, int semi = 0, float fine = 0.0f)
        {
            setOn (oscParam (o, P::OscA_On), true);
            set (oscParam (o, P::OscA_Mode), (float) mode);
            set (oscParam (o, P::OscA_Level), level);
            set (oscParam (o, P::OscA_Shape), shape);
            set (oscParam (o, P::OscA_Tone), tone);
            set (oscParam (o, P::OscA_Voices), (float) voices);
            set (oscParam (o, P::OscA_Detune), detune);
            set (oscParam (o, P::OscA_Spread), spread);
            set (oscParam (o, P::OscA_Oct), (float) oct);
            set (oscParam (o, P::OscA_Semi), (float) semi);
            set (oscParam (o, P::OscA_Fine), fine);
            set (oscParam (o, P::OscA_Pan), 0.0f);
        }
        void oscOff (int o) { setOn (oscParam (o, P::OscA_On), false); }

        void filter (int type, float cutoff, float res, float envAmt, float key = 0.3f, float vel = 0.2f)
        {
            set (P::Flt_Type, (float) type);
            set (P::Flt_Cutoff, cutoff);
            set (P::Flt_Res, res);
            set (P::Flt_Env, envAmt);
            set (P::Flt_Key, key);
            set (P::Flt_Vel, vel);
        }
        void fenv (float a, float d, float s, float rel)
        {
            set (P::FEnv_A, a); set (P::FEnv_D, d); set (P::FEnv_S, s); set (P::FEnv_R, rel);
        }
        void aenv (float a, float d, float s, float rel)
        {
            set (P::AEnv_A, a); set (P::AEnv_D, d); set (P::AEnv_S, s); set (P::AEnv_R, rel);
        }
        void mono (bool legato, float glideTime)
        {
            set (P::Voice_Mode, legato ? 2.0f : 1.0f);
            set (P::Glide, glideTime);
        }
        void poly() { set (P::Voice_Mode, 0.0f); set (P::Glide, 0.0f); }
        void lfo (int shape, bool sync, float rate, int div, float pitch, float cut, float amp, float shapeMod, bool retrig)
        {
            set (P::Lfo_Shape, (float) shape); setOn (P::Lfo_Sync, sync); set (P::Lfo_Rate, rate);
            set (P::Lfo_Div, (float) div); set (P::Lfo_Pitch, pitch); set (P::Lfo_Cutoff, cut);
            set (P::Lfo_Amp, amp); set (P::Lfo_ShapeMod, shapeMod); setOn (P::Lfo_Retrig, retrig);
        }
        void drive (int type, float amt, float mix = 1.0f)
        {
            setOn (P::Drive_On, true); set (P::Drive_Type, (float) type); set (P::Drive_Amt, amt); set (P::Drive_Mix, mix);
        }
        void chorus (float rate, float depth, float mix)
        {
            setOn (P::Chorus_On, true); set (P::Chorus_Rate, rate); set (P::Chorus_Depth, depth); set (P::Chorus_Mix, mix);
        }
        void delay (int div, float fb, float mix, bool pp = true, float tone = 0.55f)
        {
            setOn (P::Delay_On, true); set (P::Delay_Div, (float) div); set (P::Delay_Fb, fb);
            set (P::Delay_Mix, mix); setOn (P::Delay_PP, pp); set (P::Delay_Tone, tone);
        }
        void reverb (float size, float damp, float mix, float width = 1.0f)
        {
            setOn (P::Reverb_On, true); set (P::Reverb_Size, size); set (P::Reverb_Damp, damp);
            set (P::Reverb_Mix, mix); set (P::Reverb_Width, width);
        }

        // Macros ---------------------------------------------------------------
        int macroIndex = 0;
        struct T { P param; float lo, hi; };
        void macro (const char* name, std::initializer_list<T> targets)
        {
            if (macroIndex >= numMacros) return;
            auto& slot = patch.macros.slots[macroIndex++];
            slot.name = name;
            slot.numTargets = 0;
            for (auto& t : targets)
            {
                if (slot.numTargets >= maxMacroTargets) break;
                slot.target[slot.numTargets] = (int) t.param;
                slot.depth[slot.numTargets] = r (t.lo, t.hi);
                ++slot.numTargets;
            }
        }
    };

    // Indices into the LFO / delay division lists
    constexpr int lfo1_1 = 2, lfo1_2 = 3, lfo1_4 = 4, lfo1_8 = 5, lfo1_16 = 6, lfo1_8T = 9, lfo1_16T = 10, lfo1_4T = 8;
    constexpr int dl1_16 = 1, dl1_8 = 4, dl1_8T = 5, dl1_8D = 6, dl1_4 = 7, dl1_4D = 9;

    void applySpace (Builder& b, const Traits& t, float amount)
    {
        const float s = t.space * amount;
        if (s > 0.25f && b.chance (0.4f + s * 0.5f))
            b.reverb (b.r (0.3f, 0.5f) + s * 0.45f, b.r (0.3f, 0.7f), b.r (0.08f, 0.18f) + s * 0.3f);
        if (s > 0.3f && b.chance (s * 0.8f))
            b.delay (b.pick ({ dl1_8, dl1_8D, dl1_4, dl1_8T, dl1_4D }), b.r (0.2f, 0.45f), b.r (0.08f, 0.15f) + s * 0.15f);
    }

    //==========================================================================
    void bass (Builder& b, int g, const Traits& t)
    {
        if (g == Bachata)
        {
            // Fingered electric bass with soft slides
            b.mono (true, b.r (0.03f, 0.07f));
            b.osc (0, 1, 0.9f, b.r (0.35f, 0.55f), b.r (0.45f, 0.65f));
            b.osc (1, 0, b.r (0.25f, 0.4f), b.r (0.05f, 0.25f), 0.0f);
            b.set (P::Sub_Level, b.r (0.15f, 0.3f));
            b.filter (1, b.r (900, 1800), b.r (0.05f, 0.18f), b.r (0.15f, 0.3f), 0.4f, 0.4f);
            b.fenv (0.001f, b.r (0.15f, 0.3f), 0.2f, 0.15f);
            b.aenv (0.002f, b.r (1.2f, 1.8f), b.r (0.25f, 0.45f), b.r (0.08f, 0.14f));
            b.set (P::Eq_Low, b.r (1.5f, 3.0f)); b.set (P::Eq_High, b.r (-3.0f, -1.0f));
            b.set (P::Comp_Amt, b.r (0.3f, 0.45f));
            if (b.chance (0.4f)) b.drive (0, b.r (0.08f, 0.18f), 0.6f);
            b.macro ("TONE",   { { P::Flt_Cutoff, 0.12f, 0.2f }, { P::OscA_Shape, 0.15f, 0.25f } });
            b.macro ("THUMB",  { { P::Flt_Env, 0.2f, 0.3f }, { P::Sub_Level, 0.1f, 0.2f }, { P::OscA_Shape, -0.15f, -0.1f } });
            b.macro ("SUSTAIN",{ { P::OscA_Tone, 0.2f, 0.3f }, { P::AEnv_S, 0.2f, 0.3f } });
            b.macro ("SLIDE",  { { P::Glide, 0.15f, 0.25f } });
            return;
        }
        if (g == Salsa)
        {
            // Baby bass / tumbao: round, woody, thumpy
            b.mono (true, b.chance (0.5f) ? b.r (0.015f, 0.03f) : 0.0f);
            b.osc (0, 1, 0.85f, b.r (0.18f, 0.32f), b.r (0.35f, 0.5f));
            b.osc (1, 0, b.r (0.4f, 0.55f), 0.0f, 0.0f);
            b.set (P::Sub_Level, b.r (0.2f, 0.35f));
            b.set (P::PEnv_Amt, b.r (2.0f, 4.0f)); b.set (P::PEnv_Time, b.r (0.015f, 0.03f));
            b.filter (0, b.r (500, 1000), b.r (0.1f, 0.2f), b.r (0.25f, 0.4f), 0.35f, 0.5f);
            b.fenv (0.001f, b.r (0.08f, 0.15f), 0.1f, 0.12f);
            b.aenv (0.001f, b.r (0.8f, 1.1f), b.r (0.2f, 0.3f), b.r (0.14f, 0.22f));
            b.reverb (b.r (0.15f, 0.3f), 0.6f, b.r (0.05f, 0.1f), 0.5f);
            b.set (P::Eq_Low, b.r (2.0f, 4.0f));
            b.set (P::Comp_Amt, b.r (0.3f, 0.5f));
            b.macro ("WOOD",   { { P::OscA_Shape, 0.15f, 0.25f }, { P::Flt_Cutoff, 0.1f, 0.15f } });
            b.macro ("THUMP",  { { P::PEnv_Amt, 0.08f, 0.12f }, { P::Flt_Env, 0.2f, 0.3f }, { P::Eq_Low, 0.15f, 0.25f } });
            b.macro ("LENGTH", { { P::OscA_Tone, 0.2f, 0.3f }, { P::AEnv_D, 0.1f, 0.2f }, { P::AEnv_S, 0.15f, 0.25f } });
            b.macro ("ROOM",   { { P::Reverb_Mix, 0.15f, 0.25f }, { P::Reverb_Size, 0.2f, 0.3f } });
            return;
        }
        if (g == Amapiano && b.chance (0.6f))
        {
            // Log drum style bass
            b.mono (false, 0.0f);
            b.osc (0, 0, 0.9f, b.r (0.0f, 0.2f), 0.0f);
            b.osc (1, 0, 0.35f, b.r (0.3f, 0.4f), 0.0f, 1, 0.0f, 0.5f, 1);
            b.set (P::PEnv_Amt, b.r (7.0f, 12.0f)); b.set (P::PEnv_Time, b.r (0.03f, 0.06f));
            b.filter (1, b.r (1200, 2200), b.r (0.25f, 0.4f), 0.2f, 0.5f, 0.3f);
            b.fenv (0.001f, 0.15f, 0.0f, 0.1f);
            b.aenv (0.001f, b.r (0.3f, 0.5f), 0.0f, 0.12f);
            b.drive (0, b.r (0.2f, 0.4f));
            b.set (P::Comp_Amt, 0.4f);
            b.macro ("KNOCK", { { P::PEnv_Amt, 0.08f, 0.12f }, { P::Drive_Amt, 0.2f, 0.3f } });
            b.macro ("DECAY", { { P::AEnv_D, 0.15f, 0.25f } });
            b.macro ("TONE",  { { P::Flt_Cutoff, 0.15f, 0.25f }, { P::Flt_Res, 0.1f, 0.2f } });
            b.macro ("SPACE", { { P::Reverb_Mix, 0.1f, 0.2f } });
            return;
        }

        const bool wobble = t.motion > 0.8f;
        b.mono (b.chance (0.6f), b.chance (t.glide) ? b.r (0.02f, 0.06f) + t.glide * 0.08f : 0.0f);
        const float shapeA = t.warmth > 0.7f ? b.pick ({ 0.5f, 0.66f, 1.0f, 0.4f }) : b.pick ({ 0.66f, 1.0f, 0.75f });
        const int voicesA = t.grit > 0.6f ? b.ri (2, 4) : 1;
        b.osc (0, 0, 0.8f, shapeA, b.r (0.0f, 0.3f), voicesA, b.r (0.05f, 0.2f) * t.detune, 0.3f);
        if (b.chance (0.6f))
            b.osc (1, b.chance (0.15f) ? 2 : 0, b.r (0.35f, 0.6f), b.pick ({ 0.66f, 1.0f, 0.3f }), b.r (0.0f, 0.4f),
                   1, 0.0f, 0.5f, b.pick ({ -1, 0, 1 }), 0, b.r (-8.0f, 8.0f));
        else
            b.oscOff (1);

        b.set (P::Sub_Level, b.r (0.35f, 0.65f));
        const float cutoff = wobble ? b.r (150, 400) : b.r (250, 1400) * (0.5f + t.bright);
        b.filter (b.chance (0.75f) ? 0 : 1, cutoff, b.r (0.1f, 0.35f) + t.grit * 0.25f,
                  b.r (0.15f, 0.45f) * (0.4f + t.punch), 0.35f, 0.3f);
        b.fenv (0.001f, b.r (0.08f, 0.4f), b.r (0.0f, 0.3f), 0.1f);
        b.aenv (0.001f, b.r (0.3f, 1.0f), b.r (0.6f, 1.0f), b.r (0.05f, 0.15f));
        if (t.grit > 0.35f && b.chance (0.4f + t.grit * 0.5f))
            b.drive (t.grit > 0.85f ? b.pick ({ 0, 2, 1 }) : 0, b.r (0.15f, 0.4f) + t.grit * 0.4f);
        if (wobble)
            b.lfo (b.pick ({ 0, 1, 3 }), true, 2.0f, b.pick ({ lfo1_8, lfo1_4T, lfo1_16, lfo1_8T }),
                   0.0f, b.r (0.6f, 0.9f), 0.0f, b.r (0.0f, 0.4f), true);
        else if (t.motion > 0.45f && b.chance (0.4f))
            b.lfo (0, true, 1.0f, b.pick ({ lfo1_4, lfo1_2, lfo1_1 }), 0.0f, b.r (0.2f, 0.4f), 0.0f, 0.0f, false);
        b.set (P::Comp_Amt, b.r (0.2f, 0.45f));

        b.macro ("TONE",  { { P::Flt_Cutoff, 0.12f, 0.22f }, { P::Flt_Res, 0.05f, 0.15f } });
        b.macro ("PUNCH", { { P::Flt_Env, 0.2f, 0.35f }, { P::FEnv_D, -0.15f, -0.05f }, { P::Comp_Amt, 0.15f, 0.3f } });
        b.macro ("WEIGHT",{ { P::Sub_Level, 0.2f, 0.35f }, { P::Eq_Low, 0.1f, 0.25f } });
        if (wobble)
            b.macro ("WOBBLE", { { P::Lfo_Cutoff, 0.15f, 0.3f }, { P::Lfo_ShapeMod, 0.2f, 0.4f }, { P::Drive_Amt, 0.15f, 0.3f } });
        else
            b.macro ("GRIT",   { { P::Drive_Amt, 0.2f, 0.35f }, { P::Flt_Drive, 0.2f, 0.4f }, { P::OscA_Detune, 0.1f, 0.25f } });
    }

    void subBass (Builder& b, int g, const Traits& t)
    {
        b.mono (true, b.chance (t.glide) ? b.r (0.03f, 0.1f) : 0.0f);
        b.osc (0, 0, 0.9f, b.r (0.0f, 0.18f), 0.0f);
        if (g == Bachata || g == Salsa)
            b.osc (1, 1, 0.3f, b.r (0.3f, 0.5f), b.r (0.05f, 0.15f));   // short string pluck on the attack
        else if (b.chance (0.3f))
            b.osc (1, 0, 0.15f, 0.33f, 0.0f, 1, 0.0f, 0.5f, 1);
        else
            b.oscOff (1);
        b.filter (0, b.r (250, 600), 0.05f, b.r (0.05f, 0.2f), 0.5f, 0.1f);
        b.fenv (0.001f, 0.2f, 0.0f, 0.1f);
        b.aenv (b.r (0.001f, 0.006f), 0.8f, 1.0f, b.r (0.05f, 0.12f));
        if (b.chance (0.3f + t.grit * 0.4f)) b.drive (0, b.r (0.05f, 0.25f), 0.6f);
        b.set (P::Comp_Amt, 0.3f);
        b.macro ("HARMONICS", { { P::Drive_Amt, 0.2f, 0.35f }, { P::OscA_Shape, 0.15f, 0.25f } });
        b.macro ("CLICK",     { { P::Flt_Env, 0.2f, 0.3f }, { P::OscB_Level, 0.2f, 0.3f } });
        b.macro ("TONE",      { { P::Flt_Cutoff, 0.1f, 0.2f } });
        b.macro ("SLIDE",     { { P::Glide, 0.15f, 0.25f } });
    }

    void bass808 (Builder& b, int g, const Traits& t)
    {
        const float glide = g == Drill ? b.r (0.08f, 0.15f) : b.r (0.04f, 0.1f) * (0.4f + t.glide);
        b.mono (true, glide);
        b.osc (0, 0, 0.9f, b.r (0.0f, 0.12f), 0.0f);
        b.oscOff (1);
        b.set (P::PEnv_Amt, b.r (8.0f, 20.0f)); b.set (P::PEnv_Time, b.r (0.03f, 0.07f));
        b.filter (0, b.r (1500, 5000), 0.05f, 0.0f, 0.5f, 0.0f);
        b.aenv (0.001f, b.r (1.2f, 3.5f), 0.0f, b.r (0.1f, 0.3f));
        b.drive (0, b.r (0.15f, 0.35f) + t.grit * 0.35f);
        if (g == Phonk || t.grit > 0.7f) b.set (P::Drive_Type, (float) b.pick ({ 0, 1 }));
        b.set (P::Comp_Amt, b.r (0.25f, 0.45f));
        b.macro ("DIST",  { { P::Drive_Amt, 0.2f, 0.35f }, { P::Flt_Cutoff, 0.1f, 0.15f } });
        b.macro ("KNOCK", { { P::PEnv_Amt, 0.1f, 0.18f }, { P::PEnv_Time, 0.05f, 0.1f } });
        b.macro ("DECAY", { { P::AEnv_D, 0.15f, 0.25f }, { P::AEnv_S, 0.0f, 0.2f } });
        b.macro ("SLIDE", { { P::Glide, 0.15f, 0.3f } });
    }

    void reese (Builder& b, int g, const Traits& t)
    {
        const float det = (g == Bachata || g == Salsa) ? 0.25f : 0.35f + t.detune * 0.3f;
        b.mono (true, b.chance (t.glide) ? b.r (0.03f, 0.08f) : 0.0f);
        b.osc (0, 0, 0.8f, 0.66f, 0.0f, b.ri (3, 7), b.r (det - 0.1f, det + 0.1f), b.r (0.4f, 0.8f));
        b.osc (1, 0, 0.6f, b.pick ({ 0.66f, 0.9f }), 0.3f, b.ri (2, 5), b.r (det, det + 0.15f), 0.6f, 0, 0, b.r (-15.0f, -5.0f));
        b.set (P::Sub_Level, b.r (0.4f, 0.6f));
        b.filter (0, b.r (400, 1600) * (0.5f + t.bright), b.r (0.15f, 0.35f), b.r (0.0f, 0.2f), 0.3f, 0.1f);
        b.fenv (0.01f, 0.5f, 0.3f, 0.2f);
        b.aenv (0.003f, 0.5f, 1.0f, 0.12f);
        b.lfo (b.pick ({ 0, 1 }), false, b.r (0.08f, 0.5f), lfo1_1, 0.0f, b.r (0.15f, 0.35f), 0.0f, b.r (0.0f, 0.3f), false);
        if (t.grit > 0.3f) b.drive (b.pick ({ 0, 2 }), b.r (0.2f, 0.4f) + t.grit * 0.3f, b.r (0.6f, 1.0f));
        b.set (P::Comp_Amt, 0.35f);
        b.set (P::Width, b.r (0.9f, 1.3f));
        b.macro ("CUTOFF", { { P::Flt_Cutoff, 0.15f, 0.25f } });
        b.macro ("MOVE",   { { P::Lfo_Cutoff, 0.15f, 0.25f }, { P::Lfo_ShapeMod, 0.15f, 0.3f } });
        b.macro ("DETUNE", { { P::OscA_Detune, 0.15f, 0.3f }, { P::OscB_Detune, 0.15f, 0.3f }, { P::Width, 0.1f, 0.2f } });
        b.macro ("DIRT",   { { P::Drive_Amt, 0.2f, 0.35f }, { P::Flt_Drive, 0.2f, 0.35f } });
    }

    void pluck (Builder& b, int g, const Traits& t)
    {
        b.poly();
        if (g == Bachata)
        {
            // Requinto-style guitar: bright steel strings, chorus and short echo
            b.osc (0, 1, 0.85f, b.r (0.7f, 0.88f), b.r (0.5f, 0.68f), 1, 0.0f, 0.5f, 0, 0, 0.0f);
            b.osc (1, 1, b.r (0.3f, 0.45f), b.r (0.75f, 0.9f), b.r (0.45f, 0.6f), 1, 0.0f, 0.5f, 0, 0, b.r (4.0f, 8.0f));
            b.set (P::OscA_Pan, -0.25f); b.set (P::OscB_Pan, 0.25f);
            b.filter (1, b.r (5000, 9000), 0.1f, 0.1f, 0.2f, 0.4f);
            b.fenv (0.001f, 0.3f, 0.3f, 0.3f);
            b.aenv (0.001f, b.r (1.6f, 2.4f), b.r (0.15f, 0.25f), b.r (0.25f, 0.4f));
            b.chorus (b.r (0.5f, 0.9f), b.r (0.3f, 0.45f), b.r (0.3f, 0.45f));
            b.delay (dl1_8D, b.r (0.2f, 0.3f), b.r (0.1f, 0.18f));
            b.reverb (b.r (0.35f, 0.55f), 0.5f, b.r (0.12f, 0.2f));
            b.set (P::Amp_Vel, 0.7f);
            b.macro ("BRIGHT", { { P::OscA_Shape, 0.1f, 0.15f }, { P::OscB_Shape, 0.1f, 0.15f }, { P::Flt_Cutoff, 0.1f, 0.15f } });
            b.macro ("CHORUS", { { P::Chorus_Mix, 0.2f, 0.3f }, { P::Chorus_Depth, 0.15f, 0.25f } });
            b.macro ("RING",   { { P::OscA_Tone, 0.15f, 0.25f }, { P::OscB_Tone, 0.15f, 0.25f }, { P::AEnv_S, 0.1f, 0.2f } });
            b.macro ("ECHO",   { { P::Delay_Mix, 0.12f, 0.2f }, { P::Reverb_Mix, 0.1f, 0.2f } });
            return;
        }
        if (g == Salsa)
        {
            // Tres-style pluck: doubled courses in octaves
            b.osc (0, 1, 0.8f, b.r (0.6f, 0.78f), b.r (0.38f, 0.5f));
            b.osc (1, 1, b.r (0.4f, 0.55f), b.r (0.7f, 0.85f), b.r (0.3f, 0.45f), 1, 0.0f, 0.5f, 1, 0, b.r (2.0f, 6.0f));
            b.filter (1, b.r (4000, 8000), 0.12f, 0.15f, 0.2f, 0.5f);
            b.fenv (0.001f, 0.2f, 0.2f, 0.2f);
            b.aenv (0.001f, b.r (1.0f, 1.5f), b.r (0.1f, 0.2f), b.r (0.15f, 0.25f));
            b.reverb (b.r (0.25f, 0.4f), 0.5f, b.r (0.08f, 0.14f));
            b.set (P::Amp_Vel, 0.75f);
            b.macro ("BRIGHT", { { P::OscA_Shape, 0.12f, 0.18f }, { P::Flt_Cutoff, 0.1f, 0.15f } });
            b.macro ("OCTAVE", { { P::OscB_Level, 0.25f, 0.35f } });
            b.macro ("RING",   { { P::OscA_Tone, 0.15f, 0.25f }, { P::OscB_Tone, 0.15f, 0.25f } });
            b.macro ("ROOM",   { { P::Reverb_Mix, 0.15f, 0.25f } });
            return;
        }

        if (b.chance (0.3f))
            b.osc (0, 1, 0.85f, b.r (0.5f, 0.9f), b.r (0.2f, 0.5f));
        else
            b.osc (0, 0, 0.8f, b.pick ({ 0.66f, 1.0f, 0.5f }), b.r (0.0f, 0.4f), b.ri (1, 4), b.r (0.1f, 0.3f) * t.detune, 0.7f);
        if (b.chance (0.5f))
            b.osc (1, b.chance (0.3f) ? 2 : 0, b.r (0.3f, 0.5f), b.r (0.3f, 1.0f), b.r (0.0f, 0.6f), 1, 0.0f, 0.5f,
                   b.pick ({ 0, 1 }), b.pick ({ 0, 7, 12 }), b.r (-6.0f, 6.0f));
        else
            b.oscOff (1);
        b.filter (0, b.r (300, 1200) * (0.6f + t.bright), b.r (0.1f, 0.35f), b.r (0.45f, 0.75f), 0.4f, 0.4f);
        b.fenv (0.001f, b.r (0.1f, 0.35f), 0.0f, 0.2f);
        b.aenv (0.001f, b.r (0.3f, 0.8f), 0.0f, b.r (0.2f, 0.4f));
        if (b.chance (0.5f)) b.delay (b.pick ({ dl1_8, dl1_8D, dl1_16, dl1_8T }), b.r (0.25f, 0.45f), b.r (0.12f, 0.25f));
        applySpace (b, t, 1.0f);
        b.macro ("CUTOFF", { { P::Flt_Cutoff, 0.15f, 0.22f } });
        b.macro ("DECAY",  { { P::FEnv_D, 0.1f, 0.2f }, { P::AEnv_D, 0.1f, 0.2f } });
        b.macro ("WIDTH",  { { P::OscA_Detune, 0.1f, 0.2f }, { P::OscA_Spread, 0.2f, 0.3f }, { P::Width, 0.15f, 0.25f } });
        b.macro ("SPACE",  { { P::Delay_Mix, 0.1f, 0.2f }, { P::Reverb_Mix, 0.1f, 0.2f } });
    }

    void lead (Builder& b, int g, const Traits& t)
    {
        b.mono (true, b.r (0.02f, 0.08f));
        if (g == Bachata)
        {
            b.osc (0, 1, 0.85f, b.r (0.75f, 0.9f), b.r (0.6f, 0.75f));
            b.osc (1, 0, 0.25f, 0.4f, 0.0f, 1, 0.0f, 0.5f, 1);
            b.filter (1, 7000, 0.1f, 0.1f, 0.2f, 0.4f);
            b.aenv (0.001f, 2.0f, 0.4f, 0.3f);
            b.lfo (0, false, 5.5f, lfo1_8, b.r (0.12f, 0.18f), 0.0f, 0.0f, 0.0f, true);
            b.chorus (0.7f, 0.35f, 0.35f);
            b.delay (dl1_8D, 0.25f, 0.15f);
            b.reverb (0.45f, 0.5f, 0.18f);
        }
        else if (g == Salsa)
        {
            // Flute / trumpet-ish lead
            b.osc (0, 0, 0.8f, b.r (0.15f, 0.3f), 0.0f);
            b.osc (1, 0, 0.35f, 0.62f, 0.0f, 1, 0.0f, 0.5f, 0, 0, 3.0f);
            b.set (P::Noise_Level, 0.06f); b.set (P::Noise_Color, 0.7f);
            b.filter (1, b.r (1800, 3200), 0.1f, 0.3f, 0.5f, 0.6f);
            b.fenv (0.04f, 0.3f, 0.6f, 0.2f);
            b.aenv (b.r (0.02f, 0.05f), 0.4f, 0.85f, 0.15f);
            b.lfo (0, false, 5.2f, lfo1_8, 0.13f, 0.0f, 0.05f, 0.0f, true);
            b.reverb (0.35f, 0.4f, 0.14f);
        }
        else
        {
            const int v = t.detune > 0.5f ? b.ri (3, 7) : b.ri (1, 3);
            b.osc (0, 0, 0.8f, b.pick ({ 0.66f, 1.0f, 0.8f }), b.r (0.0f, 0.5f), v, b.r (0.1f, 0.35f) * (0.5f + t.detune), 0.7f);
            if (b.chance (0.6f))
                b.osc (1, 0, b.r (0.3f, 0.5f), b.pick ({ 0.66f, 1.0f }), b.r (0.0f, 0.5f), 1, 0.0f, 0.5f, b.pick ({ 0, 1, -1 }), 0, b.r (-10.0f, 10.0f));
            else
                b.oscOff (1);
            b.filter (b.pick ({ 0, 1 }), b.r (1500, 6000) * (0.5f + t.bright), b.r (0.1f, 0.4f), b.r (0.05f, 0.3f), 0.4f, 0.3f);
            b.fenv (0.005f, 0.4f, 0.5f, 0.2f);
            b.aenv (0.003f, 0.5f, 0.85f, b.r (0.1f, 0.3f));
            b.lfo (0, false, b.r (4.5f, 6.0f), lfo1_8, b.r (0.05f, 0.12f), 0.0f, 0.0f, 0.0f, true);
            if (t.grit > 0.4f) b.drive (0, b.r (0.15f, 0.35f) + t.grit * 0.2f);
            b.delay (b.pick ({ dl1_8D, dl1_4, dl1_8 }), b.r (0.25f, 0.4f), b.r (0.12f, 0.25f));
            applySpace (b, t, 1.0f);
        }
        b.macro ("BRIGHT",  { { P::Flt_Cutoff, 0.15f, 0.22f }, { P::Flt_Res, 0.05f, 0.1f } });
        b.macro ("VIBRATO", { { P::Lfo_Pitch, 0.1f, 0.18f } });
        b.macro ("GLIDE",   { { P::Glide, 0.12f, 0.2f } });
        b.macro ("SPACE",   { { P::Delay_Mix, 0.1f, 0.2f }, { P::Reverb_Mix, 0.1f, 0.2f } });
    }

    void pad (Builder& b, int g, const Traits& t)
    {
        b.poly();
        const float det = 0.2f + t.detune * 0.25f;
        b.osc (0, 0, 0.75f, b.pick ({ 0.66f, 0.5f, 0.75f }), b.r (0.0f, 0.4f), b.ri (4, 7), b.r (det - 0.08f, det + 0.08f), b.r (0.7f, 1.0f));
        if (g == Bachata || g == Salsa || t.warmth > 0.8f)
            b.osc (1, 0, b.r (0.35f, 0.5f), b.r (0.1f, 0.3f), 0.0f, 3, 0.15f, 0.8f, 0);
        else
            b.osc (1, b.chance (0.3f) ? 2 : 0, b.r (0.3f, 0.5f), b.r (0.3f, 0.8f), b.r (0.0f, 0.5f), b.ri (2, 5), det, 0.9f,
                   b.pick ({ 0, 1 }), b.pick ({ 0, 7 }));
        b.filter (b.pick ({ 0, 1 }), b.r (900, 3500) * (0.5f + t.bright), b.r (0.1f, 0.3f), b.r (0.05f, 0.25f), 0.3f, 0.2f);
        b.fenv (b.r (0.3f, 1.5f), b.r (1.0f, 3.0f), b.r (0.3f, 0.7f), b.r (1.0f, 2.5f));
        b.aenv (b.r (0.3f, 1.4f) * (0.5f + t.space), b.r (1.0f, 2.0f), b.r (0.7f, 1.0f), b.r (1.0f, 3.0f));
        b.lfo (b.pick ({ 0, 1 }), false, b.r (0.05f, 0.4f), lfo1_1, 0.0f, b.r (0.1f, 0.3f) * (0.5f + t.motion), 0.0f, b.r (0.0f, 0.3f), false);
        b.chorus (b.r (0.2f, 0.6f), b.r (0.3f, 0.6f), b.r (0.25f, 0.45f));
        b.reverb (b.r (0.6f, 0.95f), b.r (0.3f, 0.6f), b.r (0.25f, 0.4f) + t.space * 0.15f);
        if (b.chance (t.space)) b.delay (b.pick ({ dl1_4, dl1_4D, dl1_8D }), b.r (0.3f, 0.5f), b.r (0.1f, 0.2f));
        b.set (P::Width, b.r (1.0f, 1.4f));
        b.macro ("BRIGHT", { { P::Flt_Cutoff, 0.15f, 0.25f } });
        b.macro ("MOTION", { { P::Lfo_Cutoff, 0.15f, 0.25f }, { P::Lfo_ShapeMod, 0.15f, 0.3f }, { P::Chorus_Depth, 0.15f, 0.25f } });
        b.macro ("SWELL",  { { P::AEnv_A, 0.15f, 0.25f }, { P::AEnv_R, 0.1f, 0.2f } });
        b.macro ("SPACE",  { { P::Reverb_Mix, 0.15f, 0.25f }, { P::Reverb_Size, 0.1f, 0.2f } });
    }

    void keys (Builder& b, int g, const Traits& t)
    {
        b.poly();
        if (g == Salsa)
        {
            // Montuno piano: bright hammer + string body
            b.osc (0, 2, 0.75f, b.r (0.5f, 0.62f), 1.0f / 12.0f);
            b.osc (1, 1, b.r (0.4f, 0.5f), b.r (0.75f, 0.88f), b.r (0.5f, 0.62f));
            b.filter (1, b.r (7000, 11000), 0.05f, 0.15f, 0.2f, 0.6f);
            b.fenv (0.001f, b.r (0.5f, 0.8f), 0.15f, 0.4f);
            b.aenv (0.001f, b.r (1.8f, 2.4f), b.r (0.15f, 0.25f), b.r (0.25f, 0.4f));
            b.set (P::Amp_Vel, 0.8f);
            b.reverb (b.r (0.3f, 0.45f), 0.5f, b.r (0.1f, 0.16f));
            b.set (P::Eq_High, b.r (1.0f, 2.5f));
            b.macro ("HAMMER", { { P::OscA_Shape, 0.12f, 0.2f }, { P::OscB_Shape, 0.08f, 0.12f } });
            b.macro ("BODY",   { { P::OscB_Level, 0.2f, 0.3f }, { P::OscB_Tone, 0.15f, 0.2f } });
            b.macro ("DECAY",  { { P::AEnv_D, 0.1f, 0.2f }, { P::FEnv_D, 0.1f, 0.2f } });
            b.macro ("ROOM",   { { P::Reverb_Mix, 0.15f, 0.25f } });
            return;
        }

        // FM electric piano (bachata gets extra chorus shimmer)
        b.osc (0, 2, 0.8f, b.r (0.35f, 0.55f), 1.0f / 12.0f);
        b.osc (1, 2, b.r (0.12f, 0.25f), b.r (0.25f, 0.4f), 1.0f, 1, 0.0f, 0.5f, 0);
        b.filter (1, b.r (3000, 8000) * (0.6f + t.bright * 0.6f), 0.05f, 0.2f, 0.2f, 0.5f);
        b.fenv (0.001f, b.r (0.6f, 1.2f), 0.1f, 0.4f);
        b.aenv (0.002f, b.r (2.0f, 3.0f), b.r (0.25f, 0.4f), b.r (0.3f, 0.5f));
        b.set (P::Amp_Vel, 0.75f);
        if (g == Bachata || t.warmth > 0.6f || b.chance (0.5f))
            b.chorus (b.r (0.4f, 0.9f), b.r (0.3f, 0.5f), g == Bachata ? 0.45f : b.r (0.2f, 0.4f));
        if (t.motion > 0.4f && b.chance (0.4f))
            b.lfo (1, true, 2.0f, lfo1_8, 0.0f, 0.0f, b.r (0.2f, 0.4f), 0.0f, false);   // tremolo
        applySpace (b, t, 0.9f);
        b.macro ("TINE",   { { P::OscA_Shape, 0.12f, 0.2f }, { P::OscB_Level, 0.15f, 0.25f } });
        b.macro ("TONE",   { { P::Flt_Cutoff, 0.15f, 0.22f } });
        b.macro ("CHORUS", { { P::Chorus_Mix, 0.2f, 0.3f }, { P::Lfo_Amp, 0.1f, 0.2f } });
        b.macro ("SPACE",  { { P::Reverb_Mix, 0.12f, 0.2f }, { P::Delay_Mix, 0.05f, 0.12f } });
    }

    void brass (Builder& b, int g, const Traits& t)
    {
        b.poly();
        if (g == Salsa)
        {
            // Trumpet + trombone section stab
            b.osc (0, 0, 0.75f, 0.66f, 0.0f, 3, b.r (0.12f, 0.18f), 0.6f);
            b.osc (1, 0, b.r (0.4f, 0.55f), 0.66f, 0.0f, 2, 0.12f, 0.5f, -1);
            b.filter (1, b.r (900, 1400), 0.12f, b.r (0.5f, 0.6f), 0.5f, 0.65f);
            b.fenv (b.r (0.03f, 0.06f), b.r (0.25f, 0.4f), 0.45f, 0.15f);
            b.aenv (b.r (0.015f, 0.03f), 0.4f, 0.85f, b.r (0.08f, 0.15f));
            b.lfo (0, false, 5.5f, lfo1_8, 0.08f, 0.0f, 0.0f, 0.0f, true);
            b.set (P::Amp_Vel, 0.7f);
            b.reverb (0.4f, 0.4f, b.r (0.12f, 0.2f));
            b.macro ("BLAST", { { P::Flt_Env, 0.15f, 0.25f }, { P::Flt_Vel, 0.15f, 0.25f } });
            b.macro ("BRASS", { { P::Flt_Cutoff, 0.12f, 0.2f } });
            b.macro ("SECTION",{ { P::OscA_Detune, 0.15f, 0.25f }, { P::OscB_Level, 0.15f, 0.25f } });
            b.macro ("HALL",  { { P::Reverb_Mix, 0.15f, 0.25f } });
            return;
        }
        b.osc (0, 0, 0.75f, 0.66f, 0.0f, b.ri (2, 4), b.r (0.1f, 0.2f) * (0.5f + t.detune), 0.6f);
        b.osc (1, 0, b.r (0.3f, 0.5f), b.pick ({ 0.66f, 0.9f }), 0.3f, 1, 0.0f, 0.5f, b.pick ({ 0, -1 }), 0, 5.0f);
        b.filter (1, b.r (600, 1400), b.r (0.1f, 0.25f), b.r (0.4f, 0.6f), 0.5f, 0.5f);
        b.fenv (b.r (0.02f, 0.08f), b.r (0.3f, 0.6f), b.r (0.3f, 0.6f), 0.2f);
        b.aenv (b.r (0.01f, 0.05f), 0.5f, 0.9f, 0.15f);
        if (t.grit > 0.5f) b.drive (0, b.r (0.2f, 0.4f));
        applySpace (b, t, 1.0f);
        b.macro ("BLAST", { { P::Flt_Env, 0.15f, 0.25f } });
        b.macro ("TONE",  { { P::Flt_Cutoff, 0.12f, 0.2f } });
        b.macro ("WIDTH", { { P::OscA_Detune, 0.15f, 0.25f }, { P::Width, 0.15f, 0.25f } });
        b.macro ("SPACE", { { P::Reverb_Mix, 0.12f, 0.2f }, { P::Delay_Mix, 0.05f, 0.12f } });
    }

    void bell (Builder& b, int g, const Traits& t)
    {
        juce::ignoreUnused (g);
        b.poly();
        b.osc (0, 2, 0.8f, b.r (0.45f, 0.7f), b.pick ({ 4.0f, 5.0f, 6.0f, 8.0f }) / 12.0f);
        b.osc (1, 2, b.r (0.2f, 0.35f), b.r (0.2f, 0.4f), b.pick ({ 3.0f, 7.0f, 10.0f }) / 12.0f, 1, 0.0f, 0.5f, 1);
        b.set (P::OscB_Pan, b.r (-0.3f, 0.3f));
        b.filter (1, b.r (4000, 12000), 0.05f, 0.1f, 0.2f, 0.4f);
        b.fenv (0.001f, b.r (1.0f, 2.0f), 0.0f, 1.0f);
        b.aenv (0.001f, b.r (2.0f, 4.0f), 0.0f, b.r (1.0f, 2.0f));
        b.set (P::Amp_Vel, 0.6f);
        b.delay (b.pick ({ dl1_8D, dl1_4 }), b.r (0.3f, 0.45f), b.r (0.15f, 0.25f));
        b.reverb (b.r (0.6f, 0.9f), 0.4f, b.r (0.2f, 0.35f) + t.space * 0.1f);
        b.macro ("METAL", { { P::OscA_Shape, 0.12f, 0.2f }, { P::OscB_Level, 0.15f, 0.25f } });
        b.macro ("TONE",  { { P::Flt_Cutoff, 0.12f, 0.2f } });
        b.macro ("RING",  { { P::AEnv_D, 0.1f, 0.2f }, { P::FEnv_D, 0.1f, 0.2f } });
        b.macro ("SPACE", { { P::Reverb_Mix, 0.12f, 0.2f }, { P::Delay_Mix, 0.1f, 0.15f } });
    }

    void setDefaults (GeneratedPatch& patch)
    {
        for (int i = 0; i < numParams; ++i)
            patch.values[(size_t) i] = spec (i).defV;
        patch.macros = PatchGenerator::defaultMacros();
    }
}

//==============================================================================
MacroMap PatchGenerator::defaultMacros()
{
    MacroMap m;
    const char* names[] = { "TONE", "PUNCH", "WIDTH", "SPACE" };
    for (int i = 0; i < numMacros; ++i)
        m.slots[i].name = names[i];
    auto add = [&m] (int slot, P p, float d)
    {
        auto& s = m.slots[slot];
        s.target[s.numTargets] = (int) p;
        s.depth[s.numTargets] = d;
        ++s.numTargets;
    };
    add (0, P::Flt_Cutoff, 0.2f);
    add (1, P::Flt_Env, 0.3f);
    add (2, P::OscA_Detune, 0.25f);
    add (2, P::Width, 0.2f);
    add (3, P::Reverb_Mix, 0.2f);
    return m;
}

GeneratedPatch PatchGenerator::generate (int genre, int type, juce::int64 seed)
{
    genre = juce::jlimit (0, NumGenres - 1, genre);
    type = juce::jlimit (0, NumTypes - 1, type);

    GeneratedPatch patch;
    setDefaults (patch);
    for (auto& s : patch.macros.slots)
        s = {};

    juce::Random rng (seed);
    Builder b { patch, rng };
    const Traits& t = traits[genre];

    // neutral starting point
    b.oscOff (1);
    for (auto p : { P::Drive_On, P::Chorus_On, P::Delay_On, P::Reverb_On })
        b.setOn (p, false);
    b.set (P::Lfo_Pitch, 0); b.set (P::Lfo_Cutoff, 0); b.set (P::Lfo_Amp, 0); b.set (P::Lfo_ShapeMod, 0);

    switch (type)
    {
        case TBass:  bass (b, genre, t); break;
        case TSub:   subBass (b, genre, t); break;
        case T808:   bass808 (b, genre, t); break;
        case TReese: reese (b, genre, t); break;
        case TPluck: pluck (b, genre, t); break;
        case TLead:  lead (b, genre, t); break;
        case TPad:   pad (b, genre, t); break;
        case TKeys:  keys (b, genre, t); break;
        case TBrass: brass (b, genre, t); break;
        default:     bell (b, genre, t); break;
    }

    // stereo width from genre (bass stays focused)
    if (type == TBass || type == TSub || type == T808)
        b.set (P::Width, juce::jmin (b.get (P::Width), 1.0f));
    else
        b.set (P::Width, juce::jlimit (0.6f, 1.5f, b.get (P::Width) * (0.85f + t.width * 0.3f)));

    // loudness normalisation: more simultaneous oscillators -> a little lower master
    const float oscCount = (b.get (P::OscA_On) > 0.5f ? b.get (P::OscA_Level) : 0.0f)
                         + (b.get (P::OscB_On) > 0.5f ? b.get (P::OscB_Level) : 0.0f)
                         + b.get (P::Sub_Level);
    b.set (P::Master, -6.0f - juce::jmax (0.0f, oscCount - 1.0f) * 3.0f);

    for (int m = 0; m < numMacros; ++m)
        b.set ((P) ((int) P::Macro1 + m), 0.5f);
    b.set (P::Gen_Genre, (float) genre);
    b.set (P::Gen_Type, (float) type);

    patch.name = genreNames()[genre] + " " + typeNames()[type] + " - "
               + adjectives[rng.nextInt ((int) std::size (adjectives))] + " "
               + nouns[rng.nextInt ((int) std::size (nouns))];
    return patch;
}

void PatchGenerator::mutate (std::array<float, (size_t) numParams>& values, float amount, juce::int64 seed)
{
    juce::Random rng (seed);
    for (int i = 0; i < numParams; ++i)
    {
        const auto p = (P) i;
        if (! isMacroTarget (p) || p == P::Width)
            continue;
        const auto& s = spec (p);
        juce::NormalisableRange<float> range (s.minV, s.maxV);
        if (s.skewCentre > 0.0f) range.setSkewForCentre (s.skewCentre);
        const float n = range.convertTo0to1 (values[(size_t) i]);
        const float delta = (rng.nextFloat() * 2.0f - 1.0f) * amount * 0.12f;
        values[(size_t) i] = range.convertFrom0to1 (juce::jlimit (0.0f, 1.0f, n + delta));
    }
}

} // namespace alpha
