#pragma once

// 64 factory rhythm patterns, 16 steps each.
//   X = accent (100%)   x = normal (70%)   o = ghost (40%)   . = rest
// Pattern 65 ("USER") is editable; the GENERATE button writes there.

namespace dubzy
{
struct PatternDef { const char* name; const char* steps; };

inline constexpr int kNumSteps = 16;
inline constexpr int kNumFactoryPatterns = 64;
inline constexpr int kUserPatternIndex = kNumFactoryPatterns; // índice 64

inline constexpr PatternDef kPatterns[kNumFactoryPatterns] =
{
    { "OFFBEAT",          "..X...X...X...X." },
    { "DOTTED",           "X..X..X..X..X..." },
    { "DOTTED OFF",       "..X..X..X..X..X." },
    { "LONE HIT",         "..X............." },
    { "TWO AND FOUR",     "....X.......X..." },
    { "BASEMENT",         "..X..x....X..x.." },
    { "FOG",              "...X......X....." },
    { "CHAIN",            "..X...X..x.X..X." },
    { "GHOST",            "..X.o.X.o.X.o.X." },
    { "DRIPS",            "X.....x...X.o..." },
    { "TAPE",             "..X....X..X....x" },
    { "CELLAR",           "......X.......X." },
    { "ROLLER",           "..XoX.Xo..XoX.Xo" },
    { "PULSE 8",          "X.x.X.x.X.x.X.x." },
    { "OFFBEAT 16",       ".x.X.x.X.x.X.x.X" },
    { "TRESILLO",         "X..X..X.X..X..X." },
    { "TRESILLO OFF",     "..X..X..X.X..X.." },
    { "SON CLAVE",        "X..X..X...X.X..." },
    { "RUMBA CLAVE",      "X..X...X..X.X..." },
    { "LONG ECHO",        "X..............." },
    { "BREATH",           "..X.......X..x.." },
    { "SMOKE",            "...X...X...X...X" },
    { "PLATFORM",         "..X..X....X..X.." },
    { "ASPHALT",          "X.....X.....X..." },
    { "STEAM",            "..X.X.....X.X..." },
    { "STORM",            "..X.XoX...X.XoX." },
    { "CRACK",            "...X..X...X..X.." },
    { "CONCRETE",         "..X...Xo..X...Xo" },
    { "ACID RAIN",        "oX.oX.oX.oX.oX.o" },
    { "SHUTTER",          "..XX..X...XX..X." },
    { "DISTANCE",         "..X...........X." },
    { "LIGHTHOUSE",       "X.......X......." },
    { "RITUAL",           "X..X..X...X..X.." },
    { "TIDE",             "..X...X.X...X..." },
    { "TUNNEL",           "....X..X....X..X" },
    { "NEON",             "..x.X.x...x.X.x." },
    { "SIREN",            "X..x..X..x..X.x." },
    { "CORNER",           "...X.....X.....X" },
    { "ICE",              "..X......X......" },
    { "LEAD",             "X.X...X.X...X..." },
    { "PARALLEL",         ".X...X...X...X.." },
    { "OFFSET",           "..X...X...X..X.." },
    { "BRICK",            "X..X.X..X..X.X.." },
    { "MURMUR",           "..o.X.o...o.X.o." },
    { "ROUTE 9",          "X........X......" },
    { "SUBWAY",           "..X.X.X...X.X.X." },
    { "HAZE",             "..X..X..X.....X." },
    { "VIGIL",            ".....X.....X...X" },
    { "DIAGONAL",         "X...X..X..X..X.." },
    { "GLASS",            "..X.......X.X..." },
    { "FACTORY",          "X.XX..X.X.XX..X." },
    { "RUST",             "..X.X..X..X.X..X" },
    { "PENDULUM",         "X.....X.X.....X." },
    { "HEARTBEAT",        "X..X....X..X...." },
    { "STAIRS",           "..X..X...X..X..." },
    { "4 AM",             "......X.....X..X" },
    { "DUST",             "..o.o.X...o.o.X." },
    { "SATELLITE",        "X.......X..X..X." },
    { "INTERFERENCE",     "..XoX.X..XoX..X." },
    { "SPIRAL",           "X..X..X..X..X..X" },
    { "CURRENT",          ".X..X..X..X..X.." },
    { "ASH",              "..X...X.....X..." },
    { "VERTIGO",          "XoX.XoX.XoX.XoX." },
    { "BROKEN SILENCE",   "..............X." },
};

inline float stepCharToVelocity (char c) noexcept
{
    switch (c)
    {
        case 'X': return 1.0f;
        case 'x': return 0.7f;
        case 'o': return 0.4f;
        default:  return 0.0f;
    }
}
} // namespace dubzy
