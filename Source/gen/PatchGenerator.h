#pragma once

#include "../Parameters.h"
#include <array>

namespace alpha
{

struct MacroSlot
{
    juce::String name;
    int numTargets = 0;
    int target[maxMacroTargets] { -1, -1, -1, -1 };
    float depth[maxMacroTargets] {};   // in normalised parameter units, applied as (macro - 0.5) * 2 * depth
};

struct MacroMap
{
    MacroSlot slots[numMacros];
};

struct GeneratedPatch
{
    std::array<float, (size_t) numParams> values {};   // real (denormalised) values
    MacroMap macros;
    juce::String name;
};

class PatchGenerator
{
public:
    static GeneratedPatch generate (int genre, int type, juce::int64 seed);

    // Small random variation around the given values (real units). amount: 0..1
    static void mutate (std::array<float, (size_t) numParams>& values, float amount, juce::int64 seed);

    static MacroMap defaultMacros();
};

} // namespace alpha
