#pragma once

namespace dubzy
{
struct ChordDef { const char* name; int numTones; int intervals[6]; };

// Intervals in semitones from the root (the lowest note in the MIDI clip).
// "THRU" plays the clip's notes as they are.
inline constexpr ChordDef kChords[] =
{
    { "m7",        4, { 0, 3, 7, 10 } },
    { "m9",        5, { 0, 3, 7, 10, 14 } },
    { "m11",       6, { 0, 3, 7, 10, 14, 17 } },
    { "m add9",    4, { 0, 3, 7, 14 } },
    { "DUB STACK", 5, { 0, 7, 10, 15, 19 } },
    { "FOURTHS",   4, { 0, 5, 10, 15 } },
    { "7sus4",     4, { 0, 5, 7, 10 } },
    { "sus2",      3, { 0, 2, 7 } },
    { "m6/9",      4, { 0, 3, 9, 14 } },
    { "MINOR",     3, { 0, 3, 7 } },
    { "maj7",      4, { 0, 4, 7, 11 } },
    { "maj9",      5, { 0, 4, 7, 11, 14 } },
    { "FIFTHS",    4, { 0, 7, 12, 19 } },
    { "THRU",      0, { } },
};

inline constexpr int kNumChords = (int) (sizeof (kChords) / sizeof (kChords[0]));
inline constexpr int kChordThru = kNumChords - 1;
} // namespace dubzy
