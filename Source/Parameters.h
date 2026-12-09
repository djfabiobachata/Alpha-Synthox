#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>

namespace alpha
{

// Parameter table (X-macro). Columns:
// enum name, id, display name, kind, min, max, default, skew centre (0 = linear), unit
// Kinds: F = float, I = int, B = bool, C = choice (choices come from getChoices())
#define ALPHA_PARAM_LIST(X) \
    X(OscA_On,      "oscA_on",      "Osc A On",        B, 0, 1, 1, 0, None) \
    X(OscA_Mode,    "oscA_mode",    "Osc A Mode",      C, 0, 2, 0, 0, None) \
    X(OscA_Level,   "oscA_level",   "Osc A Level",     F, 0, 1, 0.8f, 0, Percent) \
    X(OscA_Oct,     "oscA_oct",     "Osc A Octave",    I, -3, 3, 0, 0, Oct) \
    X(OscA_Semi,    "oscA_semi",    "Osc A Semi",      I, -12, 12, 0, 0, Semis) \
    X(OscA_Fine,    "oscA_fine",    "Osc A Fine",      F, -100, 100, 0, 0, Cents) \
    X(OscA_Shape,   "oscA_shape",   "Osc A Shape",     F, 0, 1, 0.5f, 0, Percent) \
    X(OscA_Tone,    "oscA_tone",    "Osc A Tone",      F, 0, 1, 0, 0, Percent) \
    X(OscA_Voices,  "oscA_voices",  "Osc A Unison",    I, 1, 7, 1, 0, None) \
    X(OscA_Detune,  "oscA_detune",  "Osc A Detune",    F, 0, 1, 0.2f, 0, Percent) \
    X(OscA_Spread,  "oscA_spread",  "Osc A Spread",    F, 0, 1, 0.5f, 0, Percent) \
    X(OscA_Pan,     "oscA_pan",     "Osc A Pan",       F, -1, 1, 0, 0, Pan) \
    X(OscB_On,      "oscB_on",      "Osc B On",        B, 0, 1, 0, 0, None) \
    X(OscB_Mode,    "oscB_mode",    "Osc B Mode",      C, 0, 2, 0, 0, None) \
    X(OscB_Level,   "oscB_level",   "Osc B Level",     F, 0, 1, 0.6f, 0, Percent) \
    X(OscB_Oct,     "oscB_oct",     "Osc B Octave",    I, -3, 3, 0, 0, Oct) \
    X(OscB_Semi,    "oscB_semi",    "Osc B Semi",      I, -12, 12, 0, 0, Semis) \
    X(OscB_Fine,    "oscB_fine",    "Osc B Fine",      F, -100, 100, 0, 0, Cents) \
    X(OscB_Shape,   "oscB_shape",   "Osc B Shape",     F, 0, 1, 0.5f, 0, Percent) \
    X(OscB_Tone,    "oscB_tone",    "Osc B Tone",      F, 0, 1, 0, 0, Percent) \
    X(OscB_Voices,  "oscB_voices",  "Osc B Unison",    I, 1, 7, 1, 0, None) \
    X(OscB_Detune,  "oscB_detune",  "Osc B Detune",    F, 0, 1, 0.2f, 0, Percent) \
    X(OscB_Spread,  "oscB_spread",  "Osc B Spread",    F, 0, 1, 0.5f, 0, Percent) \
    X(OscB_Pan,     "oscB_pan",     "Osc B Pan",       F, -1, 1, 0, 0, Pan) \
    X(Sub_Level,    "sub_level",    "Sub Level",       F, 0, 1, 0, 0, Percent) \
    X(Sub_Oct,      "sub_oct",      "Sub Octave",      C, 0, 1, 0, 0, None) \
    X(Sub_Shape,    "sub_shape",    "Sub Shape",       F, 0, 1, 0, 0, Percent) \
    X(Noise_Level,  "noise_level",  "Noise Level",     F, 0, 1, 0, 0, Percent) \
    X(Noise_Color,  "noise_color",  "Noise Color",     F, 0, 1, 0.5f, 0, Percent) \
    X(PEnv_Amt,     "penv_amt",     "Pitch Env Amount",F, -24, 24, 0, 0, Semis) \
    X(PEnv_Time,    "penv_time",    "Pitch Env Time",  F, 0.005f, 2, 0.08f, 0.15f, Seconds) \
    X(Flt_Type,     "flt_type",     "Filter Type",     C, 0, 4, 0, 0, None) \
    X(Flt_Cutoff,   "flt_cutoff",   "Cutoff",          F, 20, 20000, 8000, 1000, Hz) \
    X(Flt_Res,      "flt_res",      "Resonance",       F, 0, 1, 0.1f, 0, Percent) \
    X(Flt_Drive,    "flt_drive",    "Filter Drive",    F, 0, 1, 0, 0, Percent) \
    X(Flt_Key,      "flt_key",      "Key Track",       F, 0, 1, 0.3f, 0, Percent) \
    X(Flt_Env,      "flt_env",      "Filter Env Amt",  F, -1, 1, 0, 0, Bipolar) \
    X(Flt_Vel,      "flt_vel",      "Filter Velocity", F, 0, 1, 0.2f, 0, Percent) \
    X(FEnv_A,       "fenv_a",       "Filter Attack",   F, 0.0005f, 10, 0.001f, 0.5f, Seconds) \
    X(FEnv_D,       "fenv_d",       "Filter Decay",    F, 0.0005f, 10, 0.3f, 0.5f, Seconds) \
    X(FEnv_S,       "fenv_s",       "Filter Sustain",  F, 0, 1, 0, 0, Percent) \
    X(FEnv_R,       "fenv_r",       "Filter Release",  F, 0.001f, 10, 0.2f, 0.5f, Seconds) \
    X(AEnv_A,       "aenv_a",       "Amp Attack",      F, 0.0005f, 10, 0.002f, 0.5f, Seconds) \
    X(AEnv_D,       "aenv_d",       "Amp Decay",       F, 0.0005f, 10, 0.5f, 0.5f, Seconds) \
    X(AEnv_S,       "aenv_s",       "Amp Sustain",     F, 0, 1, 0.8f, 0, Percent) \
    X(AEnv_R,       "aenv_r",       "Amp Release",     F, 0.001f, 10, 0.15f, 0.5f, Seconds) \
    X(Amp_Vel,      "amp_vel",      "Amp Velocity",    F, 0, 1, 0.5f, 0, Percent) \
    X(Lfo_Shape,    "lfo_shape",    "LFO Shape",       C, 0, 4, 0, 0, None) \
    X(Lfo_Sync,     "lfo_sync",     "LFO Sync",        B, 0, 1, 0, 0, None) \
    X(Lfo_Rate,     "lfo_rate",     "LFO Rate",        F, 0.02f, 30, 2, 3, Hz) \
    X(Lfo_Div,      "lfo_div",      "LFO Division",    C, 0, 12, 4, 0, None) \
    X(Lfo_Retrig,   "lfo_retrig",   "LFO Retrigger",   B, 0, 1, 0, 0, None) \
    X(Lfo_Pitch,    "lfo_pitch",    "LFO > Pitch",     F, 0, 1, 0, 0, Percent) \
    X(Lfo_Cutoff,   "lfo_cutoff",   "LFO > Cutoff",    F, 0, 1, 0, 0, Percent) \
    X(Lfo_Amp,      "lfo_amp",      "LFO > Amp",       F, 0, 1, 0, 0, Percent) \
    X(Lfo_ShapeMod, "lfo_shapemod", "LFO > Shape",     F, 0, 1, 0, 0, Percent) \
    X(Voice_Mode,   "voice_mode",   "Voice Mode",      C, 0, 2, 0, 0, None) \
    X(Glide,        "glide",        "Glide",           F, 0, 2, 0, 0.2f, Seconds) \
    X(Bend_Range,   "bend_range",   "Bend Range",      I, 0, 24, 2, 0, Semis) \
    X(Drive_On,     "drive_on",     "Drive On",        B, 0, 1, 0, 0, None) \
    X(Drive_Type,   "drive_type",   "Drive Type",      C, 0, 3, 0, 0, None) \
    X(Drive_Amt,    "drive_amt",    "Drive Amount",    F, 0, 1, 0.3f, 0, Percent) \
    X(Drive_Mix,    "drive_mix",    "Drive Mix",       F, 0, 1, 1, 0, Percent) \
    X(Eq_Low,       "eq_low",       "EQ Low",          F, -12, 12, 0, 0, Decibels) \
    X(Eq_High,      "eq_high",      "EQ High",         F, -12, 12, 0, 0, Decibels) \
    X(Chorus_On,    "chorus_on",    "Chorus On",       B, 0, 1, 0, 0, None) \
    X(Chorus_Rate,  "chorus_rate",  "Chorus Rate",     F, 0.05f, 5, 0.6f, 1, Hz) \
    X(Chorus_Depth, "chorus_depth", "Chorus Depth",    F, 0, 1, 0.4f, 0, Percent) \
    X(Chorus_Mix,   "chorus_mix",   "Chorus Mix",      F, 0, 1, 0.35f, 0, Percent) \
    X(Delay_On,     "delay_on",     "Delay On",        B, 0, 1, 0, 0, None) \
    X(Delay_Div,    "delay_div",    "Delay Time",      C, 0, 11, 6, 0, None) \
    X(Delay_Fb,     "delay_fb",     "Delay Feedback",  F, 0, 0.95f, 0.35f, 0, Percent) \
    X(Delay_Mix,    "delay_mix",    "Delay Mix",       F, 0, 1, 0.25f, 0, Percent) \
    X(Delay_PP,     "delay_pp",     "Delay Ping-Pong", B, 0, 1, 1, 0, None) \
    X(Delay_Tone,   "delay_tone",   "Delay Tone",      F, 0, 1, 0.6f, 0, Percent) \
    X(Reverb_On,    "reverb_on",    "Reverb On",       B, 0, 1, 0, 0, None) \
    X(Reverb_Size,  "reverb_size",  "Reverb Size",     F, 0, 1, 0.5f, 0, Percent) \
    X(Reverb_Damp,  "reverb_damp",  "Reverb Damping",  F, 0, 1, 0.5f, 0, Percent) \
    X(Reverb_Width, "reverb_width", "Reverb Width",    F, 0, 1, 1, 0, Percent) \
    X(Reverb_Mix,   "reverb_mix",   "Reverb Mix",      F, 0, 1, 0.2f, 0, Percent) \
    X(Comp_Amt,     "comp_amt",     "Glue",            F, 0, 1, 0, 0, Percent) \
    X(Width,        "width",        "Stereo Width",    F, 0, 2, 1, 0, Percent) \
    X(Master,       "master",       "Master",          F, -36, 6, -6, 0, Decibels) \
    X(Macro1,       "macro1",       "Macro 1",         F, 0, 1, 0.5f, 0, Percent) \
    X(Macro2,       "macro2",       "Macro 2",         F, 0, 1, 0.5f, 0, Percent) \
    X(Macro3,       "macro3",       "Macro 3",         F, 0, 1, 0.5f, 0, Percent) \
    X(Macro4,       "macro4",       "Macro 4",         F, 0, 1, 0.5f, 0, Percent) \
    X(Gen_Genre,    "gen_genre",    "Genre",           C, 0, 33, 32, 0, None) \
    X(Gen_Type,     "gen_type",     "Sound Type",      C, 0, 9, 0, 0, None)

#define ALPHA_ENUM_ENTRY(e, id, name, kind, mn, mx, def, skew, unit) e,
enum class P : int
{
    ALPHA_PARAM_LIST(ALPHA_ENUM_ENTRY)
    Count
};
#undef ALPHA_ENUM_ENTRY

constexpr int numParams = (int) P::Count;
constexpr int numMacros = 4;
constexpr int maxMacroTargets = 4;

enum class Kind { F, I, B, C };
enum class Unit { None, Percent, Oct, Semis, Cents, Pan, Hz, Seconds, Bipolar, Decibels };

struct ParamSpec
{
    P param;
    const char* id;
    const char* name;
    Kind kind;
    float minV, maxV, defV, skewCentre;
    Unit unit;
};

const ParamSpec& spec (P p) noexcept;
inline const ParamSpec& spec (int i) noexcept { return spec ((P) i); }
int indexOfId (const juce::String& paramId) noexcept; // -1 when unknown

juce::StringArray getChoices (P p);
juce::String formatValue (P p, float value);

juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

// Lists used by the generator / UI
const juce::StringArray& genreNames();
const juce::StringArray& typeNames();
const juce::StringArray& lfoDivisionNames();
const juce::StringArray& delayDivisionNames();
double lfoDivisionBeats (int index) noexcept;
double delayDivisionBeats (int index) noexcept;

// True for continuous parameters that macros may modulate
bool isMacroTarget (P p) noexcept;

} // namespace alpha
