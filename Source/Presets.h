#pragma once

#include <initializer_list>
#include <utility>
#include "Params.h"

// Presets de fábrica. Valores en unidades reales (Hz, ms, 0..1).
// Para parámetros de lista se usa el índice. Lo que no se nombra vuelve a su valor por defecto.
//
// Chords: 0 m7, 1 m9, 2 m11, 3 m add9, 4 DUB STACK, 5 FOURTHS, 6 7sus4, 7 sus2, 8 m6/9, 9 MINOR,
//         10 maj7, 11 maj9, 12 FIFTHS, 13 THRU
// Velocidad: 0 1/4, 1 1/8, 2 1/8T, 3 1/16, 4 1/16T, 5 1/32
// Delay: 0 1/16, 1 1/8T, 2 1/8, 3 3/16, 4 1/4T, 5 1/4, 6 3/8, 7 1/2
// Octava: 0 = -2, 1 = -1, 2 = 0, 3 = +1

namespace dubzy
{
struct PresetValue { const char* id; float value; };
struct FactoryPreset { const char* name; std::initializer_list<PresetValue> values; };

#if DUBZY_SYNTH
inline const FactoryPreset kFactoryPresets[] =
{
    { "INIT DUBZY SYNTH", {} },

    { "BERLIN BASEMENT", {
        { ids::chordType, 0 }, { ids::octave, 1 }, { ids::oscMix, 0.1f }, { ids::detune, 9 }, { ids::sub, 0.25f },
        { ids::attack, 2 }, { ids::decay, 260 }, { ids::pattern, 0 }, { ids::rate, 3 }, { ids::gate, 0.2f },
        { ids::cutoff, 650 }, { ids::reso, 0.45f }, { ids::fenv, 0.4f }, { ids::dDrive, 0.3f }, { ids::dMix, 0.6f },
        { ids::lfoRate, 0.08f }, { ids::lfoDepth, 0.35f }, { ids::phMix, 0.15f },
        { ids::dlTime, 3 }, { ids::dlFb, 0.68f }, { ids::dlTone, 1900 }, { ids::dlWow, 0.25f }, { ids::dlMix, 0.34f },
        { ids::rvSize, 0.88f }, { ids::rvMix, 0.3f }, { ids::noise, 0.12f } } },

    { "HARBOUR FOG", {
        { ids::chordType, 1 }, { ids::octave, 1 }, { ids::openVoice, 1 }, { ids::oscMix, 0.05f }, { ids::detune, 16 },
        { ids::attack, 6 }, { ids::decay, 520 }, { ids::pattern, 6 }, { ids::swing, 0.15f }, { ids::gate, 0.3f },
        { ids::cutoff, 520 }, { ids::reso, 0.3f }, { ids::fenv, 0.3f }, { ids::lfoRate, 0.05f }, { ids::lfoDepth, 0.45f },
        { ids::phRate, 0.06f }, { ids::phDepth, 0.8f }, { ids::phFb, 0.55f }, { ids::phMix, 0.45f },
        { ids::dlTime, 6 }, { ids::dlFb, 0.78f }, { ids::dlTone, 1400 }, { ids::dlWow, 0.4f }, { ids::dlPing, 0.85f }, { ids::dlMix, 0.42f },
        { ids::rvSize, 0.94f }, { ids::rvDamp, 0.7f }, { ids::rvMix, 0.42f }, { ids::noise, 0.22f } } },

    { "WORN TAPE", {
        { ids::oscA, 5 }, { ids::oscB, 3 }, { ids::dType, 1 },
        { ids::chordType, 3 }, { ids::octave, 2 }, { ids::oscMix, 0.3f }, { ids::detune, 24 }, { ids::sub, 0.1f },
        { ids::decay, 220 }, { ids::pattern, 10 }, { ids::gate, 0.15f },
        { ids::cutoff, 1200 }, { ids::reso, 0.25f }, { ids::fenv, 0.5f }, { ids::dDrive, 0.45f }, { ids::dMix, 0.6f },
        { ids::dlTime, 3 }, { ids::dlFb, 0.82f }, { ids::dlTone, 1600 }, { ids::dlWow, 0.85f }, { ids::dlPing, 0.4f }, { ids::dlMix, 0.4f },
        { ids::rvMix, 0.18f }, { ids::noise, 0.38f } } },

    { "WET CONCRETE", {
        { ids::chordType, 4 }, { ids::octave, 1 }, { ids::oscMix, 0.0f }, { ids::detune, 7 }, { ids::sub, 0.35f },
        { ids::decay, 180 }, { ids::pattern, 27 }, { ids::gate, 0.12f }, { ids::accent, 0.8f },
        { ids::cutoff, 480 }, { ids::reso, 0.55f }, { ids::fenv, 0.55f }, { ids::dDrive, 0.35f }, { ids::dMix, 0.6f },
        { ids::lfoRate, 0.11f }, { ids::lfoDepth, 0.2f },
        { ids::dlTime, 3 }, { ids::dlFb, 0.6f }, { ids::dlTone, 2200 }, { ids::dlMix, 0.3f },
        { ids::rvSize, 0.7f }, { ids::rvMix, 0.22f } } },

    { "DISTANT LIGHTHOUSE", {
        { ids::oscA, 6 }, { ids::oscB, 0 },
        { ids::chordType, 2 }, { ids::octave, 2 }, { ids::openVoice, 1 }, { ids::oscMix, 0.2f }, { ids::detune, 14 },
        { ids::attack, 12 }, { ids::decay, 900 }, { ids::pattern, 31 }, { ids::rate, 3 }, { ids::gate, 0.6f },
        { ids::cutoff, 1500 }, { ids::reso, 0.2f }, { ids::fenv, 0.2f },
        { ids::phMix, 0.35f }, { ids::phDepth, 0.9f },
        { ids::dlTime, 7 }, { ids::dlFb, 0.72f }, { ids::dlTone, 3200 }, { ids::dlPing, 1.0f }, { ids::dlMix, 0.38f },
        { ids::rvSize, 0.97f }, { ids::rvDamp, 0.4f }, { ids::rvMix, 0.5f } } },

    { "STEAM 3/16", {
        { ids::chordType, 0 }, { ids::octave, 1 }, { ids::oscMix, 0.12f }, { ids::detune, 10 },
        { ids::decay, 300 }, { ids::pattern, 1 }, { ids::gate, 0.22f }, { ids::accent, 0.5f },
        { ids::cutoff, 780 }, { ids::reso, 0.4f }, { ids::fenv, 0.45f }, { ids::lfoRate, 0.2f }, { ids::lfoDepth, 0.3f },
        { ids::dlTime, 3 }, { ids::dlFb, 0.55f }, { ids::dlMix, 0.28f },
        { ids::rvMix, 0.24f } } },

    { "4 AM LOOP", {
        { ids::chordType, 1 }, { ids::octave, 1 }, { ids::inversion, 1 }, { ids::oscMix, 0.08f }, { ids::detune, 18 },
        { ids::attack, 4 }, { ids::decay, 420 }, { ids::pattern, 55 }, { ids::swing, 0.25f }, { ids::gate, 0.3f },
        { ids::cutoff, 700 }, { ids::reso, 0.35f }, { ids::fenv, 0.3f }, { ids::lfoRate, 0.04f }, { ids::lfoDepth, 0.55f },
        { ids::phRate, 0.1f }, { ids::phMix, 0.3f },
        { ids::dlTime, 6 }, { ids::dlFb, 0.8f }, { ids::dlTone, 1700 }, { ids::dlWow, 0.35f }, { ids::dlMix, 0.4f },
        { ids::rvSize, 0.9f }, { ids::rvMix, 0.36f }, { ids::noise, 0.18f } } },

    { "SODIUM LIGHT", {
        { ids::oscA, 2 }, { ids::pw, 0.6f }, { ids::oscB, 0 }, { ids::dType, 2 }, { ids::dDrive, 0.35f }, { ids::dMix, 0.4f },
        { ids::chordType, 5 }, { ids::octave, 2 }, { ids::oscMix, 0.55f }, { ids::detune, 6 },
        { ids::decay, 160 }, { ids::pattern, 12 }, { ids::gate, 0.1f }, { ids::accent, 0.9f },
        { ids::cutoff, 1100 }, { ids::reso, 0.6f }, { ids::fenv, 0.5f }, { ids::dDrive, 0.4f }, { ids::dMix, 0.6f },
        { ids::phRate, 0.3f }, { ids::phMix, 0.4f },
        { ids::dlTime, 1 }, { ids::dlFb, 0.5f }, { ids::dlTone, 3500 }, { ids::dlMix, 0.25f },
        { ids::rvMix, 0.2f } } },

    { "RIVER ECHOES", {
        { ids::chordType, 8 }, { ids::octave, 1 }, { ids::openVoice, 1 }, { ids::oscMix, 0.18f }, { ids::detune, 20 },
        { ids::decay, 360 }, { ids::pattern, 15 }, { ids::gate, 0.2f },
        { ids::cutoff, 850 }, { ids::reso, 0.3f }, { ids::fenv, 0.35f },
        { ids::dlTime, 4 }, { ids::dlFb, 0.86f }, { ids::dlTone, 1500 }, { ids::dlWow, 0.5f }, { ids::dlPing, 0.9f }, { ids::dlMix, 0.45f },
        { ids::rvSize, 0.85f }, { ids::rvMix, 0.3f }, { ids::noise, 0.15f } } },

    { "GHOST FM", {
        { ids::oscA, 4 }, { ids::oscB, 4 }, { ids::oscBTune, 12 }, { ids::fm, 0.45f },
        { ids::chordType, 1 }, { ids::octave, 1 }, { ids::oscMix, 0.25f }, { ids::detune, 11 },
        { ids::decay, 240 }, { ids::pattern, 8 }, { ids::gate, 0.18f }, { ids::accent, 1.0f },
        { ids::cutoff, 950 }, { ids::reso, 0.45f }, { ids::fenv, 0.6f },
        { ids::phRate, 0.5f }, { ids::phDepth, 0.5f }, { ids::phFb, 0.7f }, { ids::phMix, 0.55f },
        { ids::dlTime, 3 }, { ids::dlFb, 0.6f }, { ids::dlMix, 0.3f }, { ids::rvMix, 0.25f } } },

    { "SLOW STORM", {
        { ids::oscA, 5 }, { ids::oscB, 2 }, { ids::pw, 0.7f }, { ids::dType, 1 },
        { ids::chordType, 2 }, { ids::octave, 1 }, { ids::oscMix, 0.4f }, { ids::detune, 22 }, { ids::sub, 0.3f },
        { ids::decay, 280 }, { ids::pattern, 25 }, { ids::gate, 0.2f },
        { ids::cutoff, 400 }, { ids::reso, 0.7f }, { ids::fenv, 0.65f }, { ids::dDrive, 0.6f }, { ids::dMix, 0.6f },
        { ids::lfoRate, 0.03f }, { ids::lfoDepth, 0.7f },
        { ids::dlTime, 6 }, { ids::dlFb, 0.92f }, { ids::dlTone, 1200 }, { ids::dlWow, 0.3f }, { ids::dlMix, 0.38f },
        { ids::rvSize, 0.95f }, { ids::rvMix, 0.35f } } },

    { "BROKEN GLASS", {
        { ids::oscA, 4 }, { ids::oscB, 4 }, { ids::oscBTune, 19 }, { ids::fm, 0.55f },
        { ids::chordType, 11 }, { ids::octave, 3 }, { ids::oscMix, 0.7f }, { ids::detune, 8 },
        { ids::decay, 140 }, { ids::pattern, 49 }, { ids::rate, 4 }, { ids::gate, 0.15f },
        { ids::cutoff, 2600 }, { ids::reso, 0.3f }, { ids::fenv, 0.3f },
        { ids::phMix, 0.2f },
        { ids::dlTime, 1 }, { ids::dlFb, 0.65f }, { ids::dlTone, 5200 }, { ids::dlPing, 1.0f }, { ids::dlMix, 0.35f },
        { ids::rvSize, 0.92f }, { ids::rvDamp, 0.25f }, { ids::rvMix, 0.4f } } },

    { "CLASSIC OFFBEAT", {
        { ids::chordType, 0 }, { ids::octave, 1 }, { ids::oscMix, 0.15f }, { ids::detune, 12 },
        { ids::decay, 300 }, { ids::pattern, 0 }, { ids::gate, 0.25f },
        { ids::cutoff, 1000 }, { ids::reso, 0.3f }, { ids::fenv, 0.35f },
        { ids::dlTime, 3 }, { ids::dlFb, 0.62f }, { ids::dlMix, 0.3f }, { ids::rvMix, 0.25f } } },

    { "UNDERGROUND", {
        { ids::oscB, 3 }, { ids::oscBTune, -12 }, { ids::dType, 1 },
        { ids::chordType, 9 }, { ids::octave, 0 }, { ids::oscMix, 0.05f }, { ids::detune, 5 }, { ids::sub, 0.6f },
        { ids::decay, 200 }, { ids::pattern, 11 }, { ids::gate, 0.25f },
        { ids::cutoff, 300 }, { ids::reso, 0.5f }, { ids::fenv, 0.6f }, { ids::dDrive, 0.5f }, { ids::dMix, 0.6f },
        { ids::dlTime, 5 }, { ids::dlFb, 0.55f }, { ids::dlTone, 900 }, { ids::dlMix, 0.3f },
        { ids::rvSize, 0.6f }, { ids::rvMix, 0.15f } } },

    { "SHUTTERS", {
        { ids::chordType, 6 }, { ids::octave, 1 }, { ids::oscMix, 0.35f }, { ids::detune, 13 },
        { ids::decay, 180 }, { ids::pattern, 29 }, { ids::gate, 0.12f }, { ids::swing, 0.2f },
        { ids::cutoff, 1300 }, { ids::reso, 0.35f }, { ids::fenv, 0.45f },
        { ids::phRate, 0.8f }, { ids::phMix, 0.3f },
        { ids::dlTime, 2 }, { ids::dlFb, 0.45f }, { ids::dlMix, 0.25f }, { ids::rvMix, 0.2f } } },

    { "FIFTHS AT SEA", {
        { ids::oscA, 6 }, { ids::oscB, 5 },
        { ids::chordType, 12 }, { ids::octave, 1 }, { ids::oscMix, 0.2f }, { ids::detune, 15 },
        { ids::attack, 15 }, { ids::decay, 700 }, { ids::pattern, 19 }, { ids::gate, 0.5f },
        { ids::cutoff, 700 }, { ids::reso, 0.25f }, { ids::fenv, 0.3f }, { ids::lfoRate, 0.06f }, { ids::lfoDepth, 0.5f },
        { ids::phRate, 0.05f }, { ids::phDepth, 1.0f }, { ids::phFb, 0.6f }, { ids::phMix, 0.6f },
        { ids::dlTime, 7 }, { ids::dlFb, 0.75f }, { ids::dlMix, 0.4f },
        { ids::rvSize, 0.96f }, { ids::rvMix, 0.45f }, { ids::noise, 0.2f } } },

    { "ROLLER", {
        { ids::chordType, 1 }, { ids::octave, 1 }, { ids::oscMix, 0.1f }, { ids::detune, 10 },
        { ids::decay, 150 }, { ids::pattern, 12 }, { ids::gate, 0.1f }, { ids::accent, 0.85f }, { ids::prob, 0.85f },
        { ids::cutoff, 850 }, { ids::reso, 0.4f }, { ids::fenv, 0.55f },
        { ids::dlTime, 3 }, { ids::dlFb, 0.5f }, { ids::dlMix, 0.28f }, { ids::rvMix, 0.22f } } },

    { "TRESILLO SPIRAL", {
        { ids::oscA, 0 }, { ids::oscB, 4 }, { ids::oscBTune, 7 }, { ids::fm, 0.2f },
        { ids::chordType, 3 }, { ids::octave, 1 }, { ids::oscMix, 0.2f }, { ids::detune, 14 },
        { ids::decay, 260 }, { ids::pattern, 59 }, { ids::rate, 4 }, { ids::gate, 0.2f },
        { ids::cutoff, 900 }, { ids::reso, 0.35f }, { ids::fenv, 0.4f },
        { ids::dlTime, 1 }, { ids::dlFb, 0.7f }, { ids::dlPing, 0.8f }, { ids::dlMix, 0.33f }, { ids::rvMix, 0.28f } } },

    { "EMPTY WAREHOUSE", {
        { ids::oscA, 5 }, { ids::oscB, 3 }, { ids::oscBTune, -12 },
        { ids::chordType, 7 }, { ids::octave, 1 }, { ids::openVoice, 1 }, { ids::oscMix, 0.45f }, { ids::detune, 19 },
        { ids::decay, 400 }, { ids::pattern, 46 }, { ids::gate, 0.25f },
        { ids::cutoff, 1100 }, { ids::reso, 0.2f }, { ids::fenv, 0.25f },
        { ids::phMix, 0.25f },
        { ids::dlTime, 5 }, { ids::dlFb, 0.65f }, { ids::dlTone, 2000 }, { ids::dlMix, 0.3f },
        { ids::rvSize, 1.0f }, { ids::rvDamp, 0.6f }, { ids::rvMix, 0.55f } } },

    { "THRU (YOUR CHORDS)", {
        { ids::chordType, 13 }, { ids::octave, 2 }, { ids::pattern, 0 } } },
};

#else
inline const FactoryPreset kFactoryPresets[] =
{
    { "INIT DUBZY FX", {} },

    { "CLASSIC STAB", {
        { ids::attack, 1.5f }, { ids::decay, 220 }, { ids::pattern, 0 }, { ids::gate, 0.25f },
        { ids::cutoff, 1500 }, { ids::reso, 0.3f }, { ids::fenv, 0.4f },
        { ids::dType, 0 }, { ids::dDrive, 0.2f }, { ids::dMix, 0.4f },
        { ids::dlTime, 3 }, { ids::dlFb, 0.62f }, { ids::dlMix, 0.35f }, { ids::rvMix, 0.25f } } },

    { "BERLIN BASEMENT", {
        { ids::attack, 1 }, { ids::decay, 260 }, { ids::pattern, 0 }, { ids::gate, 0.2f },
        { ids::cutoff, 750 }, { ids::reso, 0.45f }, { ids::fenv, 0.45f }, { ids::lfoRate, 0.08f }, { ids::lfoDepth, 0.35f },
        { ids::dType, 1 }, { ids::dDrive, 0.35f }, { ids::dMix, 0.5f }, { ids::phMix, 0.15f },
        { ids::dlTime, 3 }, { ids::dlFb, 0.7f }, { ids::dlTone, 1900 }, { ids::dlWow, 0.25f }, { ids::dlMix, 0.38f },
        { ids::rvSize, 0.88f }, { ids::rvMix, 0.3f }, { ids::noise, 0.1f } } },

    { "HARBOUR FOG", {
        { ids::attack, 5 }, { ids::decay, 520 }, { ids::pattern, 6 }, { ids::swing, 0.15f }, { ids::gate, 0.3f },
        { ids::cutoff, 650 }, { ids::reso, 0.3f }, { ids::fenv, 0.3f }, { ids::lfoRate, 0.05f }, { ids::lfoDepth, 0.45f },
        { ids::phRate, 0.06f }, { ids::phDepth, 0.8f }, { ids::phFb, 0.55f }, { ids::phMix, 0.45f },
        { ids::dlTime, 6 }, { ids::dlFb, 0.8f }, { ids::dlTone, 1400 }, { ids::dlWow, 0.4f }, { ids::dlPing, 0.85f }, { ids::dlMix, 0.45f },
        { ids::rvSize, 0.94f }, { ids::rvDamp, 0.7f }, { ids::rvMix, 0.42f }, { ids::noise, 0.18f } } },

    { "WORN TAPE", {
        { ids::decay, 200 }, { ids::pattern, 10 }, { ids::gate, 0.15f },
        { ids::cutoff, 1400 }, { ids::reso, 0.25f }, { ids::fenv, 0.5f },
        { ids::dType, 0 }, { ids::dDrive, 0.55f }, { ids::dTone, 3500 }, { ids::dMix, 0.7f },
        { ids::dlTime, 3 }, { ids::dlFb, 0.82f }, { ids::dlTone, 1600 }, { ids::dlWow, 0.85f }, { ids::dlPing, 0.4f }, { ids::dlMix, 0.42f },
        { ids::rvMix, 0.18f }, { ids::noise, 0.32f } } },

    { "WET CONCRETE", {
        { ids::decay, 170 }, { ids::pattern, 27 }, { ids::gate, 0.12f }, { ids::accent, 0.8f },
        { ids::cutoff, 520 }, { ids::reso, 0.55f }, { ids::fenv, 0.55f },
        { ids::dType, 1 }, { ids::dDrive, 0.45f }, { ids::dMix, 0.6f },
        { ids::dlTime, 3 }, { ids::dlFb, 0.6f }, { ids::dlTone, 2200 }, { ids::dlMix, 0.32f },
        { ids::rvSize, 0.7f }, { ids::rvMix, 0.22f } } },

    { "DOTTED STEAM", {
        { ids::decay, 300 }, { ids::pattern, 1 }, { ids::gate, 0.22f }, { ids::accent, 0.5f },
        { ids::cutoff, 900 }, { ids::reso, 0.4f }, { ids::fenv, 0.45f }, { ids::lfoRate, 0.2f }, { ids::lfoDepth, 0.3f },
        { ids::dlTime, 3 }, { ids::dlFb, 0.55f }, { ids::dlMix, 0.3f }, { ids::rvMix, 0.24f } } },

    { "4 AM LOOP", {
        { ids::attack, 4 }, { ids::decay, 420 }, { ids::pattern, 55 }, { ids::swing, 0.25f }, { ids::gate, 0.3f },
        { ids::cutoff, 800 }, { ids::reso, 0.35f }, { ids::fenv, 0.3f }, { ids::lfoRate, 0.04f }, { ids::lfoDepth, 0.55f },
        { ids::phRate, 0.1f }, { ids::phMix, 0.3f },
        { ids::dlTime, 6 }, { ids::dlFb, 0.8f }, { ids::dlTone, 1700 }, { ids::dlWow, 0.35f }, { ids::dlMix, 0.42f },
        { ids::rvSize, 0.9f }, { ids::rvMix, 0.36f }, { ids::noise, 0.15f } } },

    { "FUZZ CHOPPER", {
        { ids::attack, 0.5f }, { ids::decay, 120 }, { ids::pattern, 12 }, { ids::gate, 0.1f }, { ids::accent, 0.9f },
        { ids::cutoff, 1800 }, { ids::reso, 0.5f }, { ids::fenv, 0.5f },
        { ids::dType, 2 }, { ids::dDrive, 0.5f }, { ids::dTone, 4500 }, { ids::dMix, 0.55f },
        { ids::dlTime, 1 }, { ids::dlFb, 0.5f }, { ids::dlTone, 3500 }, { ids::dlMix, 0.25f }, { ids::rvMix, 0.15f } } },

    { "BITCRUSH RAIN", {
        { ids::decay, 180 }, { ids::pattern, 28 }, { ids::rate, 3 }, { ids::gate, 0.15f },
        { ids::fMode, 1 }, { ids::cutoff, 1300 }, { ids::reso, 0.45f }, { ids::fenv, 0.4f },
        { ids::dType, 3 }, { ids::dDrive, 0.55f }, { ids::dMix, 0.6f },
        { ids::dlTime, 4 }, { ids::dlFb, 0.65f }, { ids::dlPing, 1.0f }, { ids::dlMix, 0.35f }, { ids::rvMix, 0.3f } } },

    { "RIVER ECHOES", {
        { ids::decay, 360 }, { ids::pattern, 15 }, { ids::gate, 0.2f },
        { ids::cutoff, 950 }, { ids::reso, 0.3f }, { ids::fenv, 0.35f },
        { ids::dlTime, 4 }, { ids::dlFb, 0.86f }, { ids::dlTone, 1500 }, { ids::dlWow, 0.5f }, { ids::dlPing, 0.9f }, { ids::dlMix, 0.45f },
        { ids::rvSize, 0.85f }, { ids::rvMix, 0.3f }, { ids::noise, 0.12f } } },

    { "BANDPASS RADIO", {
        { ids::decay, 240 }, { ids::pattern, 8 }, { ids::gate, 0.18f }, { ids::accent, 1.0f },
        { ids::fMode, 1 }, { ids::cutoff, 1100 }, { ids::reso, 0.5f }, { ids::fenv, 0.35f }, { ids::lfoRate, 0.15f }, { ids::lfoDepth, 0.4f },
        { ids::dType, 1 }, { ids::dDrive, 0.4f }, { ids::dMix, 0.5f },
        { ids::phRate, 0.5f }, { ids::phMix, 0.35f },
        { ids::dlTime, 3 }, { ids::dlFb, 0.6f }, { ids::dlMix, 0.32f }, { ids::rvMix, 0.25f }, { ids::noise, 0.2f } } },

    { "HIGHPASS SHIMMER", {
        { ids::attack, 3 }, { ids::decay, 300 }, { ids::pattern, 49 }, { ids::rate, 4 }, { ids::gate, 0.2f },
        { ids::fMode, 2 }, { ids::cutoff, 900 }, { ids::reso, 0.3f }, { ids::fenv, 0.3f },
        { ids::phMix, 0.25f },
        { ids::dlTime, 1 }, { ids::dlFb, 0.65f }, { ids::dlTone, 5200 }, { ids::dlPing, 1.0f }, { ids::dlMix, 0.38f },
        { ids::rvSize, 0.92f }, { ids::rvDamp, 0.25f }, { ids::rvMix, 0.42f } } },

    { "SLOW STORM", {
        { ids::decay, 280 }, { ids::pattern, 25 }, { ids::gate, 0.2f },
        { ids::cutoff, 480 }, { ids::reso, 0.7f }, { ids::fenv, 0.65f },
        { ids::lfoRate, 0.03f }, { ids::lfoDepth, 0.7f },
        { ids::dType, 1 }, { ids::dDrive, 0.6f }, { ids::dMix, 0.5f },
        { ids::dlTime, 6 }, { ids::dlFb, 0.92f }, { ids::dlTone, 1200 }, { ids::dlWow, 0.3f }, { ids::dlMix, 0.4f },
        { ids::rvSize, 0.95f }, { ids::rvMix, 0.35f } } },

    { "SOFT TREMOLO", {
        { ids::attack, 40 }, { ids::decay, 400 }, { ids::depth, 0.6f }, { ids::pattern, 13 }, { ids::rate, 1 }, { ids::gate, 0.5f },
        { ids::cutoff, 6000 }, { ids::fenv, 0.1f },
        { ids::dMix, 0.0f }, { ids::phMix, 0.3f }, { ids::dlMix, 0.15f }, { ids::rvMix, 0.15f }, { ids::noise, 0.0f } } },

    { "EMPTY WAREHOUSE", {
        { ids::decay, 400 }, { ids::pattern, 46 }, { ids::gate, 0.25f },
        { ids::cutoff, 1200 }, { ids::reso, 0.2f }, { ids::fenv, 0.25f },
        { ids::phMix, 0.25f },
        { ids::dlTime, 5 }, { ids::dlFb, 0.65f }, { ids::dlTone, 2000 }, { ids::dlMix, 0.32f },
        { ids::rvSize, 1.0f }, { ids::rvDamp, 0.6f }, { ids::rvMix, 0.55f } } },

    { "PARALLEL DUB", {
        { ids::decay, 260 }, { ids::pattern, 2 }, { ids::gate, 0.22f },
        { ids::cutoff, 1000 }, { ids::reso, 0.35f }, { ids::fenv, 0.4f },
        { ids::dType, 0 }, { ids::dDrive, 0.3f },
        { ids::dlTime, 3 }, { ids::dlFb, 0.7f }, { ids::dlMix, 0.4f }, { ids::rvMix, 0.3f }, { ids::mix, 0.6f } } },
};

#endif

inline constexpr int kNumFactoryPresets = (int) (sizeof (kFactoryPresets) / sizeof (kFactoryPresets[0]));
} // namespace dubzy
