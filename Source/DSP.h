#pragma once

#include <cmath>
#include <vector>
#include <algorithm>
#include <cstdint>

// Bloques de DSP propios de DUBZY. Todo es por-muestra y sin asignaciones en el hilo de audio.

namespace dubzy::dsp
{
constexpr float kPi    = 3.14159265358979f;
constexpr float kTwoPi = 6.28318530717959f;

inline float softClip (float x) noexcept
{
    // tanh racional rápida, suave y sin aliasing grosero
    if (x >  3.0f) return  1.0f;
    if (x < -3.0f) return -1.0f;
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

inline float midiToHz (float note) noexcept { return 440.0f * std::pow (2.0f, (note - 69.0f) / 12.0f); }

// Generador de ruido simple (xorshift), determinista y barato
struct Rng
{
    uint32_t s = 0x9E3779B9u;
    float next() noexcept // -1..1
    {
        s ^= s << 13; s ^= s >> 17; s ^= s << 5;
        return (float) (int32_t) s * (1.0f / 2147483648.0f);
    }
    float next01() noexcept { return 0.5f * (next() + 1.0f); }
};

//==============================================================================
// Oscilador multi-onda con polyBLEP y entrada de modulación de fase (FM)
//   0 SAW  1 SQUARE  2 PULSE  3 TRIANGLE  4 SINE  5 SUPERSAW  6 ORGAN  7 NOISE
struct MultiOsc
{
    double phase = 0.0, inc = 0.0;
    double sPhase[6] { 0.11, 0.37, 0.59, 0.73, 0.21, 0.89 };
    static constexpr double kSuperRatio[6] { 0.9823, 0.9897, 0.9960, 1.0040, 1.0104, 1.0179 };

    static float blep (double t, double dt) noexcept
    {
        if (t < dt)       { t /= dt;            return (float) (t + t - t * t - 1.0); }
        if (t > 1.0 - dt) { t = (t - 1.0) / dt; return (float) (t * t + t + t + 1.0); }
        return 0.0f;
    }
    static double wrap (double t) noexcept { t -= std::floor (t); return t; }
    static float saw (double t, double dt) noexcept { return (float) (2.0 * t - 1.0) - blep (t, dt); }
    static float pulse (double t, double dt, double w) noexcept
    {
        float v = t < w ? 1.0f : -1.0f;
        v += blep (t, dt);
        v -= blep (wrap (t + 1.0 - w), dt);
        return v - (float) (2.0 * w - 1.0);   // sin DC
    }

    float process (int wave, float pulseWidth, float pm, Rng& rng) noexcept
    {
        const double t  = wrap (phase + (double) pm);
        const double dt = inc;
        float out = 0.0f;
        switch (wave)
        {
            case 0: out = saw (t, dt); break;
            case 1: out = pulse (t, dt, 0.5) * 0.8f; break;
            case 2: out = pulse (t, dt, 0.5 - 0.45 * (double) pulseWidth) * 0.8f; break;
            case 3: out = (float) (4.0 * std::abs (t - 0.5) - 1.0); break;
            case 4: out = std::sin ((float) t * kTwoPi); break;
            case 5:
            {
                out = saw (t, dt) * 0.5f;
                for (int k = 0; k < 6; ++k)
                {
                    const double sdt = dt * kSuperRatio[k];
                    out += saw (wrap (sPhase[k] + (double) pm), sdt) * 0.32f;
                    sPhase[k] += sdt; if (sPhase[k] >= 1.0) sPhase[k] -= 1.0;
                }
                out *= 0.55f;
                break;
            }
            case 6:
            {
                const float x = (float) t * kTwoPi;
                out = 0.55f * (std::sin (x) + 0.55f * std::sin (2.0f * x) + 0.3f * std::sin (4.0f * x) + 0.15f * std::sin (6.0f * x));
                break;
            }
            default: out = rng.next() * 0.6f; break;
        }
        phase += inc; if (phase >= 1.0) phase -= 1.0;
        return out;
    }
};

//==============================================================================
// Envolvente Ataque / Sostén / Caída, re-disparable sin clicks
struct AHREnvelope
{
    enum class Stage { idle, attack, hold, release };
    Stage stage = Stage::idle;
    float value = 0.0f, attackInc = 0.01f, releaseCoef = 0.999f;
    int holdLeft = 0;

    void trigger (float attackSec, float decaySec, int holdSamples, double sr) noexcept
    {
        attackInc   = (float) (1.0 / std::max (1.0, attackSec * sr));
        releaseCoef = (float) std::exp (std::log (0.001) / std::max (1.0, decaySec * sr));
        holdLeft    = std::max (0, holdSamples);
        stage       = Stage::attack;
    }

    float process() noexcept
    {
        switch (stage)
        {
            case Stage::attack:
                value += attackInc;
                if (value >= 1.0f) { value = 1.0f; stage = Stage::hold; }
                break;
            case Stage::hold:
                if (--holdLeft <= 0) stage = Stage::release;
                break;
            case Stage::release:
                value *= releaseCoef;
                if (value < 1.0e-5f) { value = 0.0f; stage = Stage::idle; }
                break;
            case Stage::idle: break;
        }
        return value;
    }

    // suelta la nota (modo MIDI): pasa directo a la caída
    void release() noexcept { if (stage == Stage::attack || stage == Stage::hold) stage = Stage::release; }

    bool isActive() const noexcept { return stage != Stage::idle; }
};

//==============================================================================
// Filtro multimodo 24 dB/oct (LP / BP / HP): dos SVF TPT en cascada
struct SVF
{
    float ic1 = 0.0f, ic2 = 0.0f;
    float process (float x, float g, float k, int mode) noexcept
    {
        const float a1 = 1.0f / (1.0f + g * (g + k));
        const float a2 = g * a1;
        const float a3 = g * a2;
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        if (mode == 1) return v1 * k;                 // pasa-banda (ganancia unitaria en el pico)
        if (mode == 2) return x - k * v1 - v2;        // pasa-altos
        return v2;                                    // pasa-bajos
    }
    void reset() noexcept { ic1 = ic2 = 0.0f; }
};

struct DubFilter
{
    SVF a[2], b[2];
    float g = 0.1f, k1 = 1.414f, k2 = 1.0f;
    int mode = 0;

    void setParams (float cutoffHz, float resonance, int filterMode, double sr) noexcept
    {
        const float fc = std::clamp (cutoffHz, 20.0f, (float) (sr * 0.45));
        g    = std::tan (kPi * fc / (float) sr);
        k1   = 1.414f;
        k2   = 2.0f - 1.9f * std::clamp (resonance, 0.0f, 1.0f);
        mode = filterMode;
    }

    float process (int ch, float x) noexcept
    {
        const float y = a[ch].process (x, g, k1, mode);
        const float z = b[ch].process (y, g, k2, mode);
        return mode == 1 ? z * 2.0f : z;   // +6 dB de compensación en pasa-banda
    }

    void reset() noexcept { for (int c = 0; c < 2; ++c) { a[c].reset(); b[c].reset(); } }
};

//==============================================================================
// Distorsión: TAPE (suave), TUBE (asimétrica, cálida), FUZZ (recorte duro), CRUSH (bits + sample rate)
struct Distortion
{
    float tone[2] {}, dc[2] {}, dcIn[2] {}, held[2] {};
    int holdCount = 0;

    void reset() noexcept { for (int c = 0; c < 2; ++c) tone[c] = dc[c] = dcIn[c] = held[c] = 0.0f; holdCount = 0; }

    void process (float& l, float& r, int type, float drive, float toneHz, float mix, double sr) noexcept
    {
        if (mix <= 0.0001f) return;
        const float gain = std::pow (10.0f, drive * 1.6f);          // hasta ~+32 dB
        const float lpA  = 1.0f - std::exp (-kTwoPi * toneHz / (float) sr);
        const float dcA  = 1.0f - std::exp (-kTwoPi * 12.0f / (float) sr);

        bool takeNew = true;
        if (type == 3)
        {
            const int hold = 1 + (int) (drive * drive * 24.0f);       // reducción de sample rate
            takeNew = (holdCount++ % hold) == 0;
        }

        float* io[2] { &l, &r };
        for (int c = 0; c < 2; ++c)
        {
            const float x = *io[c];
            float y;
            switch (type)
            {
                case 1: // TUBE
                {
                    const float bias = 0.25f * drive;
                    y = softClip (x * gain + bias) - softClip (bias);
                    y *= 1.0f / std::sqrt (gain);
                    break;
                }
                case 2: // FUZZ
                    y = std::clamp (x * gain * 2.0f, -0.7f, 0.7f);
                    break;
                case 3: // CRUSH
                {
                    const float bits = 16.0f - drive * 13.0f;
                    const float q = std::pow (2.0f, bits - 1.0f);
                    if (takeNew) held[c] = std::round (std::clamp (x, -1.0f, 1.0f) * q) / q;
                    y = held[c];
                    break;
                }
                default: // TAPE
                    y = softClip (x * gain) / std::pow (gain, 0.6f);
                    break;
            }
            // bloqueo de DC (la válvula asimétrica genera offset)
            dc[c] += dcA * (y - dc[c]);
            y -= dc[c];
            // tono
            tone[c] += lpA * (y - tone[c]);
            *io[c] = x + mix * (tone[c] - x);
        }
    }
};

//==============================================================================
// Phaser de 6 etapas pasa-todo, LFO estéreo en cuadratura
struct Phaser
{
    static constexpr int kStages = 6;
    float x1[2][kStages] {}, y1[2][kStages] {};
    float coef[2] { 0.0f, 0.0f };
    float last[2] { 0.0f, 0.0f };
    float lfoPhase = 0.0f;
    int counter = 0;

    void reset() noexcept
    {
        for (int c = 0; c < 2; ++c) { last[c] = 0.0f; for (int s = 0; s < kStages; ++s) x1[c][s] = y1[c][s] = 0.0f; }
    }

    void process (float& l, float& r, float rateHz, float depth, float feedback, float mix, double sr) noexcept
    {
        if (counter-- <= 0)
        {
            counter = 8;
            lfoPhase += kTwoPi * rateHz * 9.0f / (float) sr;
            if (lfoPhase > kTwoPi) lfoPhase -= kTwoPi;
            for (int c = 0; c < 2; ++c)
            {
                const float lfo = 0.5f + 0.5f * std::sin (lfoPhase + (c == 0 ? 0.0f : kPi * 0.5f));
                const float fMin = 180.0f;
                const float f = fMin * std::pow (2.0f, lfo * (1.0f + depth * 5.0f));
                const float t = std::tan (kPi * std::min (f, (float) sr * 0.45f) / (float) sr);
                coef[c] = (t - 1.0f) / (t + 1.0f);
            }
        }

        float* io[2] { &l, &r };
        for (int c = 0; c < 2; ++c)
        {
            const float in = *io[c];
            float s = in + feedback * last[c];
            for (int st = 0; st < kStages; ++st)
            {
                const float y = coef[c] * s + x1[c][st] - coef[c] * y1[c][st];
                x1[c][st] = s; y1[c][st] = y;
                s = y;
            }
            last[c] = softClip (s);
            *io[c] = in * (1.0f - 0.5f * mix) + s * 0.5f * mix;
        }
    }
};

//==============================================================================
// Delay de cinta estéreo: tiempo con deslizamiento (pitch de cinta), wow/flutter,
// filtros en la realimentación, saturación y ping-pong variable.
struct TapeDelay
{
    std::vector<float> buf[2];
    int size = 1, writePos = 0;
    float timeSm = 0.0f;
    float lp[2] {}, hp[2] {}, hpIn[2] {};
    float wowPhase = 0.0f, flutterPhase = 0.0f;

    void prepare (double sr)
    {
        size = (int) (sr * 4.5) + 8;
        for (auto& b : buf) b.assign ((size_t) size, 0.0f);
        writePos = 0; timeSm = 0.0f;
        reset();
    }

    void reset() noexcept
    {
        for (auto& b : buf) std::fill (b.begin(), b.end(), 0.0f);
        for (int c = 0; c < 2; ++c) lp[c] = hp[c] = hpIn[c] = 0.0f;
    }

    float read (int ch, float delaySamples) const noexcept
    {
        float rp = (float) writePos - delaySamples;
        while (rp < 0.0f) rp += (float) size;
        const int i1 = (int) rp;
        const float f = rp - (float) i1;
        const int i0 = (i1 - 1 + size) % size, i2 = (i1 + 1) % size, i3 = (i1 + 2) % size;
        const auto& b = buf[ch];
        const float y0 = b[(size_t) i0], y1 = b[(size_t) (i1 % size)], y2 = b[(size_t) i2], y3 = b[(size_t) i3];
        // Hermite cúbica
        const float c0 = y1, c1 = 0.5f * (y2 - y0);
        const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
        const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * f + c2) * f + c1) * f + c0;
    }

    // Devuelve la señal húmeda (wet) en wl/wr
    void process (float inL, float inR, float& wl, float& wr,
                  float targetSamples, float feedback, float toneHz, float wow, float ping, double sr) noexcept
    {
        targetSamples = std::clamp (targetSamples, 16.0f, (float) size - 8.0f);
        if (timeSm <= 0.0f) timeSm = targetSamples;
        timeSm += (targetSamples - timeSm) * (float) (1.0 / (0.25 * sr)); // glide de cinta

        wowPhase     += kTwoPi * 0.45f / (float) sr; if (wowPhase > kTwoPi) wowPhase -= kTwoPi;
        flutterPhase += kTwoPi * 6.3f / (float) sr;  if (flutterPhase > kTwoPi) flutterPhase -= kTwoPi;
        const float mod = wow * ((float) sr * 0.0035f * (0.5f + 0.5f * std::sin (wowPhase))
                                 + (float) sr * 0.00025f * std::sin (flutterPhase));

        const float rl = read (0, timeSm + mod);
        const float rr = read (1, timeSm + mod * 0.93f + 3.0f);

        const float lpA = 1.0f - std::exp (-kTwoPi * toneHz / (float) sr);
        const float hpA = 1.0f - std::exp (-kTwoPi * 140.0f / (float) sr);
        float proc[2] { rl, rr };
        for (int c = 0; c < 2; ++c)
        {
            lp[c] += lpA * (proc[c] - lp[c]);
            hp[c] += hpA * (lp[c] - hp[c]);
            proc[c] = softClip ((lp[c] - hp[c]) * 1.15f) / 1.15f;
        }

        const float fb = feedback;
        const float monoIn = 0.5f * (inL + inR);
        const float wL = inL * (1.0f - ping) + monoIn * ping + fb * ((1.0f - ping) * proc[0] + ping * proc[1]);
        const float wR = inR * (1.0f - ping)                 + fb * ((1.0f - ping) * proc[1] + ping * proc[0]);

        buf[0][(size_t) writePos] = wL;
        buf[1][(size_t) writePos] = wR;
        if (++writePos >= size) writePos = 0;

        wl = rl; wr = rr;
    }
};

//==============================================================================
// "Polvo": siseo de cinta + crujidos de vinilo
struct Dust
{
    Rng rng;
    float pinkL = 0.0f, pinkR = 0.0f, click = 0.0f, clickDecay = 0.0f;

    void process (float& l, float& r, float amount, double sr) noexcept
    {
        if (amount <= 0.0001f) return;
        pinkL += 0.08f * (rng.next() - pinkL);
        pinkR += 0.08f * (rng.next() - pinkR);
        const float hiss = 0.008f * amount;

        if (rng.next01() < amount * 5.0f / (float) sr)
        {
            click = rng.next() * 0.12f * amount;
            clickDecay = std::exp (-1.0f / (0.0007f * (float) sr));
        }
        const float c = click;
        click *= clickDecay;

        l += pinkL * hiss + c;
        r += pinkR * hiss + c * 0.8f;
    }
};
} // namespace dubzy::dsp
