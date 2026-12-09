#include "Parameters.h"

namespace alpha
{

#define ALPHA_SPEC_ENTRY(e, id, name, kind, mn, mx, def, skew, unit) \
    ParamSpec { P::e, id, name, Kind::kind, (float) (mn), (float) (mx), (float) (def), (float) (skew), Unit::unit },

static const ParamSpec specs[] = { ALPHA_PARAM_LIST(ALPHA_SPEC_ENTRY) };
#undef ALPHA_SPEC_ENTRY

static_assert (sizeof (specs) / sizeof (specs[0]) == (size_t) numParams, "param table mismatch");

const ParamSpec& spec (P p) noexcept { return specs[(int) p]; }

int indexOfId (const juce::String& paramId) noexcept
{
    for (int i = 0; i < numParams; ++i)
        if (paramId == specs[i].id)
            return i;
    return -1;
}

const juce::StringArray& genreNames()
{
    static const juce::StringArray g {
        "Trap", "Drill", "Hip Hop", "Boom Bap", "R&B", "Pop", "Future Bass", "Dubstep",
        "Riddim", "Drum & Bass", "Liquid DnB", "House", "Deep House", "Tech House", "Techno",
        "Melodic Techno", "Trance", "Psytrance", "Hardstyle", "Synthwave", "Lo-Fi", "Afrobeats",
        "Amapiano", "Reggaeton", "Dancehall", "Moombahton", "Phonk", "UK Garage", "Funk",
        "Disco", "Ambient", "Cinematic", "Bachata", "Salsa" };
    return g;
}

const juce::StringArray& typeNames()
{
    static const juce::StringArray t { "Bass", "Sub Bass", "808", "Reese", "Pluck",
                                       "Lead", "Pad", "Keys", "Brass", "Bell" };
    return t;
}

const juce::StringArray& lfoDivisionNames()
{
    static const juce::StringArray d { "4/1", "2/1", "1/1", "1/2", "1/4", "1/8", "1/16", "1/32",
                                       "1/4T", "1/8T", "1/16T", "1/4D", "1/8D" };
    return d;
}

double lfoDivisionBeats (int i) noexcept
{
    static const double b[] = { 16, 8, 4, 2, 1, 0.5, 0.25, 0.125,
                                2.0 / 3.0, 1.0 / 3.0, 1.0 / 6.0, 1.5, 0.75 };
    return b[juce::jlimit (0, 12, i)];
}

const juce::StringArray& delayDivisionNames()
{
    static const juce::StringArray d { "1/32", "1/16", "1/16T", "1/16D", "1/8", "1/8T",
                                       "1/8D", "1/4", "1/4T", "1/4D", "1/2", "1/1" };
    return d;
}

double delayDivisionBeats (int i) noexcept
{
    static const double b[] = { 0.125, 0.25, 1.0 / 6.0, 0.375, 0.5, 1.0 / 3.0,
                                0.75, 1.0, 2.0 / 3.0, 1.5, 2.0, 4.0 };
    return b[juce::jlimit (0, 11, i)];
}

juce::StringArray getChoices (P p)
{
    switch (p)
    {
        case P::OscA_Mode:
        case P::OscB_Mode:   return { "Analog", "String", "FM" };
        case P::Sub_Oct:     return { "-1 Oct", "-2 Oct" };
        case P::Flt_Type:    return { "LP 24", "LP 12", "Band", "High", "Notch" };
        case P::Lfo_Shape:   return { "Sine", "Triangle", "Saw", "Square", "S&H" };
        case P::Lfo_Div:     return lfoDivisionNames();
        case P::Voice_Mode:  return { "Poly", "Mono", "Legato" };
        case P::Drive_Type:  return { "Soft", "Hard", "Fold", "Crush" };
        case P::Delay_Div:   return delayDivisionNames();
        case P::Gen_Genre:   return genreNames();
        case P::Gen_Type:    return typeNames();
        default: break;
    }
    return {};
}

juce::String formatValue (P p, float v)
{
    const auto& s = spec (p);

    if (s.kind == Kind::B)
        return v > 0.5f ? "On" : "Off";

    if (s.kind == Kind::C)
    {
        auto c = getChoices (p);
        return c[juce::jlimit (0, c.size() - 1, juce::roundToInt (v))];
    }

    switch (s.unit)
    {
        case Unit::Percent:  return juce::String (juce::roundToInt (v * 100.0f)) + "%";
        case Unit::Bipolar:  return (v >= 0 ? "+" : "") + juce::String (juce::roundToInt (v * 100.0f)) + "%";
        case Unit::Oct:      return (v > 0 ? "+" : "") + juce::String (juce::roundToInt (v)) + " oct";
        case Unit::Semis:    return (v > 0 ? "+" : "") + juce::String (v, s.kind == Kind::I ? 0 : 1) + " st";
        case Unit::Cents:    return (v > 0 ? "+" : "") + juce::String (juce::roundToInt (v)) + " ct";
        case Unit::Pan:
        {
            const int pc = juce::roundToInt (v * 100.0f);
            return pc == 0 ? juce::String ("C") : (pc < 0 ? "L" + juce::String (-pc) : "R" + juce::String (pc));
        }
        case Unit::Hz:       return v >= 1000.0f ? juce::String (v / 1000.0f, 2) + " kHz"
                                                 : juce::String (v, v < 10.0f ? 2 : 0) + " Hz";
        case Unit::Seconds:  return v < 1.0f ? juce::String (juce::roundToInt (v * 1000.0f)) + " ms"
                                             : juce::String (v, 2) + " s";
        case Unit::Decibels: return (v > 0 ? "+" : "") + juce::String (v, 1) + " dB";
        case Unit::None:     break;
    }
    return s.kind == Kind::I ? juce::String (juce::roundToInt (v)) : juce::String (v, 2);
}

bool isMacroTarget (P p) noexcept
{
    const auto& s = spec (p);
    if (s.kind != Kind::F)
        return false;
    switch (p)
    {
        case P::Master: case P::Macro1: case P::Macro2: case P::Macro3: case P::Macro4:
        case P::OscA_Fine: case P::OscB_Fine:
            return false;
        default:
            return true;
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    for (const auto& s : specs)
    {
        const juce::ParameterID pid { s.id, 1 };
        const auto p = s.param;

        switch (s.kind)
        {
            case Kind::F:
            {
                juce::NormalisableRange<float> range (s.minV, s.maxV);
                if (s.skewCentre > 0.0f)
                    range.setSkewForCentre (s.skewCentre);

                auto attrs = juce::AudioParameterFloatAttributes()
                                 .withStringFromValueFunction ([p] (float v, int) { return formatValue (p, v); });
                layout.add (std::make_unique<juce::AudioParameterFloat> (pid, s.name, range, s.defV, attrs));
                break;
            }
            case Kind::I:
            {
                auto attrs = juce::AudioParameterIntAttributes()
                                 .withStringFromValueFunction ([p] (int v, int) { return formatValue (p, (float) v); });
                layout.add (std::make_unique<juce::AudioParameterInt> (pid, s.name, (int) s.minV, (int) s.maxV,
                                                                       (int) s.defV, attrs));
                break;
            }
            case Kind::B:
                layout.add (std::make_unique<juce::AudioParameterBool> (pid, s.name, s.defV > 0.5f));
                break;
            case Kind::C:
            {
                auto attrs = juce::AudioParameterChoiceAttributes();
                if (p == P::Gen_Genre || p == P::Gen_Type)
                    attrs = attrs.withAutomatable (false);
                layout.add (std::make_unique<juce::AudioParameterChoice> (pid, s.name, getChoices (p),
                                                                          (int) s.defV, attrs));
                break;
            }
        }
    }
    return layout;
}

} // namespace alpha
