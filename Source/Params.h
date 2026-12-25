#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Patterns.h"
#include "Chords.h"

#ifndef DUBZY_SYNTH
 #define DUBZY_SYNTH 0
#endif

namespace dubzy::ids
{
// SYNTH: CHORD + OSC
inline constexpr const char* chordType = "chordType";
inline constexpr const char* inversion = "inversion";
inline constexpr const char* octave    = "octave";
inline constexpr const char* openVoice = "openVoice";
inline constexpr const char* oscA      = "oscA";
inline constexpr const char* oscB      = "oscB";
inline constexpr const char* oscBTune  = "oscBTune";
inline constexpr const char* oscMix    = "oscMix";
inline constexpr const char* fm        = "fm";
inline constexpr const char* pw        = "pw";
inline constexpr const char* detune    = "detune";
inline constexpr const char* sub       = "sub";
// SHAPE (gate envelope)
inline constexpr const char* attack    = "attack";
inline constexpr const char* decay     = "decay";
inline constexpr const char* depth     = "depth";
inline constexpr const char* inGain    = "inGain";
// RHYTHM
inline constexpr const char* trigMode  = "trigMode";
inline constexpr const char* pattern   = "pattern";
inline constexpr const char* rate      = "rate";
inline constexpr const char* swing     = "swing";
inline constexpr const char* gate      = "gate";
inline constexpr const char* accent    = "accent";
inline constexpr const char* prob      = "prob";
// FILTER
inline constexpr const char* fMode     = "fMode";
inline constexpr const char* cutoff    = "cutoff";
inline constexpr const char* reso      = "reso";
inline constexpr const char* fenv      = "fenv";
inline constexpr const char* lfoRate   = "lfoRate";
inline constexpr const char* lfoDepth  = "lfoDepth";
// DISTORTION
inline constexpr const char* dType     = "dType";
inline constexpr const char* dDrive    = "dDrive";
inline constexpr const char* dTone     = "dTone";
inline constexpr const char* dMix      = "dMix";
// PHASER
inline constexpr const char* phRate    = "phRate";
inline constexpr const char* phDepth   = "phDepth";
inline constexpr const char* phFb      = "phFb";
inline constexpr const char* phMix     = "phMix";
// DELAY
inline constexpr const char* dlTime    = "dlTime";
inline constexpr const char* dlFb      = "dlFb";
inline constexpr const char* dlTone    = "dlTone";
inline constexpr const char* dlWow     = "dlWow";
inline constexpr const char* dlPing    = "dlPing";
inline constexpr const char* dlMix     = "dlMix";
// REVERB
inline constexpr const char* rvSize    = "rvSize";
inline constexpr const char* rvDamp    = "rvDamp";
inline constexpr const char* rvWidth   = "rvWidth";
inline constexpr const char* rvMix     = "rvMix";
// OUTPUT
inline constexpr const char* noise     = "noise";
inline constexpr const char* mix       = "mix";
inline constexpr const char* outGain   = "outGain";
} // namespace dubzy::ids

namespace dubzy
{
inline const juce::StringArray kRateNames   { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" };
inline constexpr double        kRatePpq[]   { 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125 };
inline const juce::StringArray kDelayNames  { "1/16", "1/8T", "1/8", "3/16", "1/4T", "1/4", "3/8", "1/2" };
inline constexpr double        kDelayPpq[]  { 0.25, 1.0 / 3.0, 0.5, 0.75, 2.0 / 3.0, 1.0, 1.5, 2.0 };
inline const juce::StringArray kFilterModes { "LOWPASS", "BANDPASS", "HIGHPASS" };
inline const juce::StringArray kDistTypes   { "TAPE", "TUBE", "FUZZ", "CRUSH" };
inline const juce::StringArray kWaveNames   { "SAW", "SQUARE", "PULSE", "TRIANGLE", "SINE", "SUPERSAW", "ORGAN", "NOISE" };
inline constexpr bool kIsSynth = DUBZY_SYNTH != 0;

enum class Section { chord, osc, shape, rhythm, filter, distortion, phaser, delay, reverb, output };

inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto pct = [] (float v, int) { return String (roundToInt (v * 100.0f)) + "%"; };
    auto hz  = [] (float v, int) { return v >= 1000.0f ? String (v / 1000.0f, 1) + "k" : String (roundToInt (v)) + " Hz"; };
    auto lfoHz = [] (float v, int) { return v < 1.0f ? String (v, 2) + " Hz" : String (v, 1) + " Hz"; };
    auto ms  = [] (float v, int) { return v >= 1000.0f ? String (v / 1000.0f, 2) + " s" : v < 10.0f ? String (v, 1) + " ms" : String (roundToInt (v)) + " ms"; };
    auto db  = [] (float v, int) { return (v > 0.0f ? "+" : "") + String (v, 1) + " dB"; };
    ignoreUnused (db);

    auto addF = [&] (const char* id, const char* name, NormalisableRange<float> range, float def,
                     std::function<String (float, int)> fmt)
    {
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, range, def,
                        AudioParameterFloatAttributes().withStringFromValueFunction (std::move (fmt))));
    };
    auto addC = [&] (const char* id, const char* name, const StringArray& choices, int def)
    {
        layout.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, choices, def));
    };
    auto skewed = [] (float lo, float hi, float centre)
    {
        NormalisableRange<float> r (lo, hi);
        r.setSkewForCentre (centre);
        return r;
    };

#if DUBZY_SYNTH
    // --- CHORD
    StringArray chordNames;
    for (auto& c : kChords) chordNames.add (c.name);
    addC (ids::chordType, "Chord",     chordNames, 0);
    addC (ids::inversion, "Inversion", { "ROOT", "INV 1", "INV 2", "INV 3" }, 0);
    addC (ids::octave,    "Octave",    { "-2", "-1", "0", "+1" }, 2);
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { ids::openVoice, 1 }, "Open Voicing", false));

    // --- OSC
    addC (ids::oscA,     "Osc A Wave", kWaveNames, 0);
    addC (ids::oscB,     "Osc B Wave", kWaveNames, 1);
    addF (ids::oscBTune, "Osc B Tune", NormalisableRange<float> (-24.0f, 24.0f, 1.0f), 0.0f,
          [] (float v, int) { const int st = roundToInt (v); return (st > 0 ? "+" : "") + String (st) + " st"; });
    addF (ids::oscMix,   "Osc Mix",    { 0.0f, 1.0f }, 0.3f, [] (float v, int) { return "A" + String (roundToInt ((1.0f - v) * 100.0f)) + "/B" + String (roundToInt (v * 100.0f)); });
    addF (ids::fm,       "FM Amount",  { 0.0f, 1.0f }, 0.0f, pct);
    addF (ids::pw,       "Pulse Width", { 0.0f, 1.0f }, 0.3f, pct);
    addF (ids::detune,   "Detune",     { 0.0f, 50.0f }, 12.0f, [] (float v, int) { return String (v, 1) + " ct"; });
    addF (ids::sub,      "Sub",        { 0.0f, 1.0f }, 0.2f, pct);

    // --- AMP ENVELOPE
    addF (ids::attack, "Attack", skewed (0.5f, 200.0f, 15.0f), 3.0f, ms);
    addF (ids::decay,  "Decay",  skewed (20.0f, 3000.0f, 400.0f), 320.0f, ms);
#else
    // --- SHAPE
    addF (ids::attack, "Attack", skewed (0.5f, 200.0f, 15.0f), 2.0f, ms);
    addF (ids::decay,  "Decay",  skewed (20.0f, 3000.0f, 400.0f), 250.0f, ms);
    addF (ids::depth,  "Gate Depth", { 0.0f, 1.0f }, 1.0f, pct);
    addF (ids::inGain, "Input Gain", { -24.0f, 12.0f }, 0.0f, db);
#endif

    // --- RHYTHM
    StringArray patternNames;
    for (int i = 0; i < kNumFactoryPatterns; ++i) patternNames.add (kPatterns[i].name);
    patternNames.add ("USER");
    addC (ids::trigMode, "Trigger Mode", kIsSynth ? StringArray { "PATTERN", "MIDI" } : StringArray { "PATTERN", "MIDI", "OFF" }, 0);
    addC (ids::pattern, "Pattern", patternNames, 0);
    addC (ids::rate,    "Rate", kRateNames, 3);
    addF (ids::swing,  "Swing",  { 0.0f, 1.0f }, 0.1f, [] (float v, int) { return String (roundToInt (50.0f + 25.0f * v)) + "%"; });
    addF (ids::gate,   "Gate Length", { 0.05f, 1.0f }, 0.3f, pct);
    addF (ids::accent, "Accent", { 0.0f, 1.0f }, 0.6f, pct);
    addF (ids::prob,   "Probability", { 0.0f, 1.0f }, 1.0f, pct);

    // --- FILTER
    addC (ids::fMode,    "Filter Mode", kFilterModes, 0);
    addF (ids::cutoff,   "Cutoff",    skewed (40.0f, 18000.0f, 1200.0f), kIsSynth ? 900.0f : 1800.0f, hz);
    addF (ids::reso,     "Resonance", { 0.0f, 1.0f }, 0.3f, pct);
    addF (ids::fenv,     "Filter Env", { 0.0f, 1.0f }, 0.35f, pct);
    addF (ids::lfoRate,  "LFO Rate",  skewed (0.02f, 4.0f, 0.3f), 0.12f, lfoHz);
    addF (ids::lfoDepth, "LFO Depth", { 0.0f, 1.0f }, 0.2f, pct);

    // --- DISTORTION
    addC (ids::dType,  "Dist Type",  kDistTypes, 0);
    addF (ids::dDrive, "Dist Drive", { 0.0f, 1.0f }, 0.25f, pct);
    addF (ids::dTone,  "Dist Tone",  skewed (500.0f, 18000.0f, 4000.0f), 6000.0f, hz);
    addF (ids::dMix,   "Dist Mix",   { 0.0f, 1.0f }, kIsSynth ? 0.3f : 0.5f, pct);

    // --- PHASER
    addF (ids::phRate,  "Phaser Rate",  skewed (0.02f, 4.0f, 0.3f), 0.15f, lfoHz);
    addF (ids::phDepth, "Phaser Depth", { 0.0f, 1.0f }, 0.6f, pct);
    addF (ids::phFb,    "Phaser Feedback", { 0.0f, 0.9f }, 0.4f, pct);
    addF (ids::phMix,   "Phaser Mix", { 0.0f, 1.0f }, 0.2f, pct);

    // --- DELAY
    addC (ids::dlTime, "Delay Time", kDelayNames, 3);
    addF (ids::dlFb,   "Delay Feedback", { 0.0f, 1.05f }, 0.6f, pct);
    addF (ids::dlTone, "Delay Tone",     skewed (300.0f, 12000.0f, 2500.0f), 2500.0f, hz);
    addF (ids::dlWow,  "Delay Wow",      { 0.0f, 1.0f }, 0.2f, pct);
    addF (ids::dlPing, "Delay PingPong", { 0.0f, 1.0f }, 0.6f, pct);
    addF (ids::dlMix,  "Delay Mix",      { 0.0f, 1.0f }, 0.35f, pct);

    // --- REVERB
    addF (ids::rvSize,  "Reverb Size",    { 0.0f, 1.0f }, 0.82f, pct);
    addF (ids::rvDamp,  "Reverb Damping", { 0.0f, 1.0f }, 0.55f, pct);
    addF (ids::rvWidth, "Reverb Width",   { 0.0f, 1.0f }, 1.0f, pct);
    addF (ids::rvMix,   "Reverb Mix",     { 0.0f, 1.0f }, 0.25f, pct);

    // --- OUTPUT
    addF (ids::noise,   "Dust",    { 0.0f, 1.0f }, 0.0f, pct);
#if ! DUBZY_SYNTH
    addF (ids::mix,     "Dry/Wet", { 0.0f, 1.0f }, 1.0f, pct);
#endif
    addF (ids::outGain, "Output Volume", { -24.0f, 12.0f }, 0.0f, db);

    return layout;
}
} // namespace dubzy
