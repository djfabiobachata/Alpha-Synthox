#pragma once

#include <cmath>
#include <cstdint>
#include <array>
#include <algorithm>

namespace alpha::dsp
{

constexpr float twoPi = 6.283185307179586f;

// Sine lookup table (phase in cycles 0..1, linear interpolation)
struct SineTable
{
    static constexpr int size = 2048;
    std::array<float, size + 1> t {};

    SineTable()
    {
        for (int i = 0; i <= size; ++i)
            t[(size_t) i] = std::sin (twoPi * (float) i / (float) size);
    }

    inline float operator() (float phase) const noexcept
    {
        phase -= std::floor (phase);
        const float idx = phase * (float) size;
        const int i = (int) idx;
        const float f = idx - (float) i;
        return t[(size_t) i] + f * (t[(size_t) i + 1] - t[(size_t) i]);
    }

    static const SineTable& get() noexcept
    {
        static const SineTable table;
        return table;
    }
};

inline float fastTanh (float x) noexcept
{
    x = std::clamp (x, -3.0f, 3.0f);
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

inline float polyBlep (float t, float dt) noexcept
{
    if (t < dt)
    {
        t /= dt;
        return t + t - t * t - 1.0f;
    }
    if (t > 1.0f - dt)
    {
        t = (t - 1.0f) / dt;
        return t * t + t + t + 1.0f;
    }
    return 0.0f;
}

inline float midiToHz (float note) noexcept
{
    return 440.0f * std::exp2 ((note - 69.0f) * (1.0f / 12.0f));
}

struct Random
{
    uint32_t state = 0x12345678u;
    explicit Random (uint32_t seed = 0x12345678u) : state (seed ? seed : 1u) {}

    inline float nextBipolar() noexcept
    {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return (float) (int32_t) state * (1.0f / 2147483648.0f);
    }
    inline float nextUnipolar() noexcept { return 0.5f + 0.5f * nextBipolar(); }
};

// Zavalishin / Cytomic topology preserving state variable filter
struct Svf
{
    float ic1 = 0, ic2 = 0;
    float a1 = 0, a2 = 0, a3 = 0, k = 1.4f;

    void setCoefs (float g, float kk) noexcept
    {
        k = kk;
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }

    void reset() noexcept { ic1 = ic2 = 0; }

    // returns lp, writes bp/hp via refs
    inline void tick (float x, float& lp, float& bp, float& hp) noexcept
    {
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        lp = v2;
        bp = v1;
        hp = x - k * v1 - v2;
    }
};

// Analog-style exponential ADSR
struct EnvCoefs
{
    float attack = 0.01f, decay = 0.01f, release = 0.01f, sustain = 1.0f;

    static float coef (float seconds, float sampleRate, float shape) noexcept
    {
        const float tau = std::max (seconds, 0.0003f) * sampleRate / shape;
        return 1.0f - std::exp (-1.0f / tau);
    }

    void set (float a, float d, float s, float r, float sr) noexcept
    {
        attack = coef (a, sr, 1.6f);
        decay = coef (d, sr, 4.6f);
        release = coef (r, sr, 4.6f);
        sustain = s;
    }
};

struct Envelope
{
    enum Stage { Idle, Attack, Decay, Release };
    Stage stage = Idle;
    float level = 0.0f;

    void noteOn() noexcept { stage = Attack; }
    void noteOff() noexcept { if (stage != Idle) stage = Release; }
    void reset() noexcept { stage = Idle; level = 0.0f; }
    bool isActive() const noexcept { return stage != Idle; }

    inline float next (const EnvCoefs& c) noexcept
    {
        switch (stage)
        {
            case Attack:
                level += (1.25f - level) * c.attack;
                if (level >= 1.0f) { level = 1.0f; stage = Decay; }
                break;
            case Decay:
                level += (c.sustain - level) * c.decay;
                break;
            case Release:
                level += (0.0f - level) * c.release;
                if (level < 1.0e-4f) { level = 0.0f; stage = Idle; }
                break;
            case Idle:
                break;
        }
        return level;
    }
};

// Biquad (transposed direct form II) with RBJ shelves, no allocation
struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    float z1[2] { 0, 0 }, z2[2] { 0, 0 };

    void reset() noexcept { z1[0] = z1[1] = z2[0] = z2[1] = 0; }

    void setShelf (bool high, float freq, float gainDb, float sr) noexcept
    {
        const float A = std::pow (10.0f, gainDb / 40.0f);
        const float w0 = twoPi * freq / sr;
        const float cw = std::cos (w0), sw = std::sin (w0);
        const float alpha = sw / 2.0f * std::sqrt (2.0f);
        const float sA = 2.0f * std::sqrt (A) * alpha;
        float B0, B1, B2, A0, A1, A2;
        if (! high)
        {
            B0 = A * ((A + 1) - (A - 1) * cw + sA);
            B1 = 2 * A * ((A - 1) - (A + 1) * cw);
            B2 = A * ((A + 1) - (A - 1) * cw - sA);
            A0 = (A + 1) + (A - 1) * cw + sA;
            A1 = -2 * ((A - 1) + (A + 1) * cw);
            A2 = (A + 1) + (A - 1) * cw - sA;
        }
        else
        {
            B0 = A * ((A + 1) + (A - 1) * cw + sA);
            B1 = -2 * A * ((A - 1) + (A + 1) * cw);
            B2 = A * ((A + 1) + (A - 1) * cw - sA);
            A0 = (A + 1) - (A - 1) * cw + sA;
            A1 = 2 * ((A - 1) - (A + 1) * cw);
            A2 = (A + 1) - (A - 1) * cw - sA;
        }
        b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0;
    }

    inline float process (float x, int ch) noexcept
    {
        const float y = b0 * x + z1[ch];
        z1[ch] = b1 * x - a1 * y + z2[ch];
        z2[ch] = b2 * x - a2 * y;
        return y;
    }
};

} // namespace alpha::dsp
