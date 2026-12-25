#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

using namespace dubzy;

//==============================================================================
DubzyProcessor::DubzyProcessor()
    : AudioProcessor (kIsSynth ? BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                               : BusesProperties().withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                                                  .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "DUBZY", createParameterLayout())
{
    auto get = [this] (const char* id) { return apvts.getRawParameterValue (id); }; // nullptr si esta variante no lo tiene
    p.chordType = get (ids::chordType); p.inversion = get (ids::inversion); p.octave = get (ids::octave); p.openVoice = get (ids::openVoice);
    p.oscA = get (ids::oscA); p.oscB = get (ids::oscB); p.oscBTune = get (ids::oscBTune); p.oscMix = get (ids::oscMix);
    p.fm = get (ids::fm); p.pw = get (ids::pw); p.detune = get (ids::detune); p.sub = get (ids::sub);
    p.attack = get (ids::attack); p.decay = get (ids::decay); p.depth = get (ids::depth); p.inGain = get (ids::inGain);
    p.trigMode = get (ids::trigMode); p.pattern = get (ids::pattern); p.rate = get (ids::rate); p.swing = get (ids::swing);
    p.gate = get (ids::gate); p.accent = get (ids::accent); p.prob = get (ids::prob);
    p.fMode = get (ids::fMode); p.cutoff = get (ids::cutoff); p.reso = get (ids::reso); p.fenv = get (ids::fenv);
    p.lfoRate = get (ids::lfoRate); p.lfoDepth = get (ids::lfoDepth);
    p.dType = get (ids::dType); p.dDrive = get (ids::dDrive); p.dTone = get (ids::dTone); p.dMix = get (ids::dMix);
    p.phRate = get (ids::phRate); p.phDepth = get (ids::phDepth); p.phFb = get (ids::phFb); p.phMix = get (ids::phMix);
    p.dlTime = get (ids::dlTime); p.dlFb = get (ids::dlFb); p.dlTone = get (ids::dlTone);
    p.dlWow = get (ids::dlWow); p.dlPing = get (ids::dlPing); p.dlMix = get (ids::dlMix);
    p.rvSize = get (ids::rvSize); p.rvDamp = get (ids::rvDamp); p.rvWidth = get (ids::rvWidth); p.rvMix = get (ids::rvMix);
    p.noise = get (ids::noise); p.mix = get (ids::mix); p.outGain = get (ids::outGain);

    for (int i = 0; i < kNumSteps; ++i)
        userPattern[(size_t) i].store (stepCharToVelocity ("..X..X....X..X.."[i]));
    presetName = kFactoryPresets[0].name;
}

//==============================================================================
bool DubzyProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono()) return false;
    if (kIsSynth) return layouts.inputBuses.isEmpty() || layouts.getMainInputChannelSet().isDisabled();
    const auto in  = layouts.getMainInputChannelSet();
    if (in  != juce::AudioChannelSet::stereo() && in  != juce::AudioChannelSet::mono()) return false;
    return ! (in == juce::AudioChannelSet::stereo() && out == juce::AudioChannelSet::mono());
}

void DubzyProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    delay.prepare (sr);
    phaser.reset();
    filter.reset();
    dist.reset();
    reverb.reset();
    reverb.setSampleRate (sr);
    env = {};
    stepAmp = stepAmpSm = 1.0f;
    lastStep = std::numeric_limits<juce::int64>::min();
    cutoffSm = p.cutoff->load();
    dryBuffer.setSize (2, juce::jmax (1, samplesPerBlock), false, true, false);
    numTones = 0;
}

//==============================================================================
void DubzyProcessor::buildChord()
{
    int notes[128]; int count = 0; float maxVel = 0.0f;
    for (int nn = 0; nn < 128; ++nn)
        if (held[nn]) { notes[count++] = nn; maxVel = std::max (maxVel, heldVel[nn]); }
    if (count == 0 || p.chordType == nullptr) return;

    std::array<int, kMaxTones> out {}; int m = 0;
    const int chordIdx = juce::jlimit (0, kNumChords - 1, (int) p.chordType->load());
    if (chordIdx == kChordThru)
        for (int i = 0; i < count && m < kMaxTones; ++i) out[(size_t) m++] = notes[i];
    else
        for (int i = 0; i < kChords[chordIdx].numTones && m < kMaxTones; ++i) out[(size_t) m++] = notes[0] + kChords[chordIdx].intervals[i];

    auto sortTones = [&] { std::sort (out.begin(), out.begin() + m); };
    sortTones();
    const int inv = juce::jlimit (0, 3, (int) p.inversion->load());
    for (int k = 0; k < inv && m > 1; ++k) { out[0] += 12; sortTones(); }
    if (p.openVoice->load() > 0.5f && m >= 3) { out[1] += 12; sortTones(); }
    const int octShift = (juce::jlimit (0, 3, (int) p.octave->load()) - 2) * 12;
    for (int i = 0; i < m; ++i) out[(size_t) i] = juce::jlimit (12, 120, out[(size_t) i] + octShift);

    for (int i = 0; i < m; ++i)
    {
        auto& t = tones[(size_t) i];
        t.note = (float) out[(size_t) i];
        t.panA = 0.22f + 0.1f * (float) (i % 2);
        t.panB = 0.78f - 0.1f * (float) (i % 2);
    }
    numTones = m;
    chordGain = 0.5f / std::sqrt ((float) std::max (1, m));
    subInc = dsp::midiToHz ((float) out[0] - 12.0f) / sr;
    chordVelocity = maxVel;
}

//==============================================================================
static float safetyLimit (float x) noexcept
{
    // transparente hasta 0.8, después satura suave hasta 1.0
    const float a = std::abs (x);
    if (a <= 0.8f) return x;
    const float y = 0.8f + 0.2f * std::tanh ((a - 0.8f) / 0.2f);
    return x < 0.0f ? -y : y;
}

void DubzyProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int numIn  = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    if (numOut == 0 || n == 0) return;

    if (kIsSynth)
        buffer.clear();
    else
    {
        for (int ch = numIn; ch < numOut; ++ch)       // mono -> estéreo
            if (numIn > 0) buffer.copyFrom (ch, 0, buffer, 0, 0, n); else buffer.clear (ch, 0, n);
        // copia seca para el Dry/Wet
        dryBuffer.setSize (2, n, false, false, true);
        for (int ch = 0; ch < 2; ++ch)
            dryBuffer.copyFrom (ch, 0, buffer, juce::jmin (ch, numOut - 1), 0, n);
    }

    // --- parámetros del bloque
    const float inGain  = p.inGain != nullptr ? juce::Decibels::decibelsToGain (p.inGain->load()) : 1.0f;
    const float depth   = p.depth != nullptr ? p.depth->load() : 1.0f;
    const float attackS = p.attack->load() * 0.001f;
    const float decayS  = p.decay->load() * 0.001f;
    const float acc     = p.accent->load();
    const int   fMode   = juce::jlimit (0, 2, (int) p.fMode->load());
    const float cutoff  = p.cutoff->load(), reso = p.reso->load(), fenv = p.fenv->load();
    const float lfoRate = p.lfoRate->load(), lfoDepth = p.lfoDepth->load();
    const int   dType   = juce::jlimit (0, 3, (int) p.dType->load());
    const float dDrive  = p.dDrive->load(), dTone = p.dTone->load(), dMix = p.dMix->load();
    const float phRate  = p.phRate->load(), phDepth = p.phDepth->load(), phFb = p.phFb->load(), phMix = p.phMix->load();
    const float dlFb = p.dlFb->load(), dlTone = p.dlTone->load(), dlWow = p.dlWow->load(), dlPing = p.dlPing->load(), dlMix = p.dlMix->load();

    int waveA = 0, waveB = 0;
    float oscMix = 0.0f, fmAmt = 0.0f, pwAmt = 0.0f, subAmt = 0.0f;
    if constexpr (kIsSynth)
    {
        waveA = (int) p.oscA->load(); waveB = (int) p.oscB->load();
        oscMix = p.oscMix->load(); fmAmt = p.fm->load(); pwAmt = p.pw->load(); subAmt = p.sub->load();
        const float det = p.detune->load(), bTune = p.oscBTune->load();
        for (int i = 0; i < numTones; ++i)
        {
            auto& t = tones[(size_t) i];
            const float spread = det * (0.5f + 0.06f * (float) i) * 0.01f;
            t.a.inc = dsp::midiToHz (t.note - spread) / sr;
            t.b.inc = dsp::midiToHz (t.note + bTune + spread) / sr;
        }
    }

    // --- transporte
    double bpm = 120.0, ppqStart = 0.0;
    bool playing = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            if (auto q = pos->getPpqPosition()) { ppqStart = *q; playing = pos->getIsPlaying(); }
        }
    bpm = juce::jlimit (20.0, 400.0, bpm);
    uiBpm.store ((float) bpm);
    uiHostPlaying.store (playing);
    if (playing != wasHostPlaying) lastStep = std::numeric_limits<juce::int64>::min();
    wasHostPlaying = playing;

    const double ppqPerSample = bpm / 60.0 / sr;
    const double stepLen  = kRatePpq[juce::jlimit (0, 5, (int) p.rate->load())];
    const double swingOff = p.swing->load() * 0.5 * stepLen;
    const int holdSamples = (int) (p.gate->load() * stepLen / ppqPerSample);
    const int patternIdx  = juce::jlimit (0, kUserPatternIndex, (int) p.pattern->load());
    const float prob = p.prob->load();
    // 0 = patrón interno, 1 = notas MIDI del piano roll, 2 = sin gate (sólo FX)
    //    SYNTH: PATTERN(0) / MIDI(1)      FX: PATTERN(0) / OFF(1 -> 2)
    const int rawTrig = p.trigMode != nullptr ? juce::jlimit (0, 1, (int) p.trigMode->load()) : 0;
    const int trig = kIsSynth ? rawTrig : (rawTrig == 1 ? 2 : 0);
    const bool usePattern = trig == 0, midiMode = trig == 1, gateOff = trig == 2;
    const float dlSamples = (float) (kDelayPpq[juce::jlimit (0, 7, (int) p.dlTime->load())] * 60.0 / bpm * sr);

    float* L = buffer.getWritePointer (0);
    float* R = numOut > 1 ? buffer.getWritePointer (1) : nullptr;

    auto triggerStep = [&] (float v)
    {
        if constexpr (kIsSynth) { buildChord(); if (numTones == 0) return; }
        stepAmp = ((1.0f - acc) + acc * v) * (kIsSynth ? 0.6f + 0.4f * chordVelocity : 1.0f);
        env.trigger (attackS, decayS, holdSamples, sr);
        uiTriggerCount.fetch_add (1);
    };
    // modo MIDI: cada nota del piano roll es un golpe que dura lo que dura la nota
    auto triggerNote = [&] (float vel)
    {
        if constexpr (kIsSynth) { buildChord(); if (numTones == 0) return; }
        stepAmp = (1.0f - acc) + acc * vel;
        env.trigger (attackS, decayS, (int) (sr * 600.0), sr);
        uiTriggerCount.fetch_add (1);
    };

    int i = 0;
    auto renderTo = [&] (int end)
    {
    for (; i < end; ++i)
    {
        // --- reloj: el del host si está en play; si no, uno interno al mismo tempo
        //     (en el sinte, el reloj interno sólo corre mientras hay notas apretadas)
        const bool clockRuns = usePattern && (playing || ! kIsSynth || numHeld > 0);
        if (clockRuns)
        {
        double ppq;
        if (playing) ppq = ppqStart + (double) i * ppqPerSample;
        else { ppq = internalPpq; internalPpq += ppqPerSample; }

        auto s = (juce::int64) std::floor (ppq / stepLen);
        const double frac = ppq - (double) s * stepLen;
        if ((s & 1) != 0 && frac < swingOff) s -= 1;

        if (s != lastStep)
        {
            lastStep = s;
            const int st = (int) (((s % kNumSteps) + kNumSteps) % kNumSteps);
            uiCurrentStep.store (st);
            const float v = getStepVelocity (patternIdx, st);
            const bool canPlay = ! kIsSynth || numHeld > 0;
            if (v > 0.0f && canPlay && audioRng.next01() < prob + 1.0e-4f)
                triggerStep (v);
        }
        }

        // --- gate: la señal sólo pasa con la envolvente del paso
        stepAmpSm += (stepAmp - stepAmpSm) * 0.004f;
        const float e = env.process();
        const float gateGain = gateOff ? 1.0f : (1.0f - depth) + depth * e * stepAmpSm;

        float l = 0.0f, r = 0.0f;
        if constexpr (kIsSynth)
        {
            if (env.isActive())
            {
                for (int k = 0; k < numTones; ++k)
                {
                    auto& t = tones[(size_t) k];
                    const float bOut = t.b.process (waveB, pwAmt, 0.0f, audioRng);
                    const float aOut = t.a.process (waveA, pwAmt, fmAmt * fmAmt * 1.5f * bOut, audioRng);
                    const float aa = aOut * (1.0f - oscMix), bb = bOut * oscMix;
                    l += aa * (1.0f - t.panA) + bb * (1.0f - t.panB);
                    r += aa * t.panA + bb * t.panB;
                }
                l *= chordGain; r *= chordGain;
                const float sv = std::sin ((float) (subPhase * juce::MathConstants<double>::twoPi)) * subAmt * 0.45f;
                subPhase += subInc; if (subPhase >= 1.0) subPhase -= 1.0;
                l = (l + sv) * gateGain;
                r = (r + sv) * gateGain;
            }
        }
        else
        {
            l = L[i] * inGain * gateGain;
            r = (R != nullptr ? R[i] : L[i]) * inGain * gateGain;
        }

        // --- filtro con envolvente + LFO
        cutoffSm += (cutoff - cutoffSm) * 0.0015f;
        lfoPhase += dsp::kTwoPi * lfoRate / (float) sr;
        if (lfoPhase > dsp::kTwoPi) lfoPhase -= dsp::kTwoPi;
        const float sign = fMode == 2 ? -1.0f : 1.0f;   // en HP la envolvente "abre" bajando el corte
        const float octaves = sign * fenv * e * stepAmpSm * 5.0f + lfoDepth * std::sin (lfoPhase) * 2.0f;
        filter.setParams (cutoffSm * std::exp2 (octaves), reso, fMode, sr);
        l = filter.process (0, l);
        r = filter.process (1, r);

        // --- distorsión
        dist.process (l, r, dType, dDrive, dTone, dMix, sr);

        // --- phaser
        if (phMix > 0.001f)
            phaser.process (l, r, phRate, phDepth, phFb, phMix, sr);

        // --- delay de cinta (recibe la señal ya recortada: las colas siguen sonando)
        float wl = 0.0f, wr = 0.0f;
        delay.process (l, r, wl, wr, dlSamples, dlFb, dlTone, dlWow, dlPing, sr);
        L[i] = l * (1.0f - 0.25f * dlMix) + wl * dlMix;
        if (R != nullptr) R[i] = r * (1.0f - 0.25f * dlMix) + wr * dlMix;
    }
    };

    for (const auto meta : midi)
    {
        renderTo (juce::jlimit (0, n, meta.samplePosition));
        const auto m = meta.getMessage();
        if (m.isNoteOn())
        {
            const bool wasEmpty = numHeld == 0;
            const int note = m.getNoteNumber();
            if (! held[note]) { held[note] = true; ++numHeld; }
            heldVel[note] = m.getFloatVelocity();
            if (midiMode) triggerNote (m.getFloatVelocity());
            else if (! kIsSynth) {}
            else if (wasEmpty && ! playing)
            {
                internalPpq = 0.0;   // reloj interno: arranca en el paso 1
                lastStep = std::numeric_limits<juce::int64>::min();
            }
            else if (wasEmpty && playing && lastStep != std::numeric_limits<juce::int64>::min())
            {
                // la nota llegó justo después del inicio del paso: no perder el primer golpe
                const double ppqNow = ppqStart + (double) i * ppqPerSample;
                const double stepStart = (double) lastStep * stepLen + ((lastStep & 1) != 0 ? swingOff : 0.0);
                if ((ppqNow - stepStart) / ppqPerSample < sr * 0.012)
                {
                    const int st = (int) (((lastStep % kNumSteps) + kNumSteps) % kNumSteps);
                    const float v = getStepVelocity (patternIdx, st);
                    if (v > 0.0f) triggerStep (v);
                }
            }
        }
        else if (m.isNoteOff())
        {
            const int note = m.getNoteNumber();
            if (held[note]) { held[note] = false; --numHeld; }
            if (midiMode && numHeld == 0) env.release();
        }
        else if (m.isAllNotesOff() || m.isAllSoundOff())
        {
            std::fill (std::begin (held), std::end (held), false);
            numHeld = 0;
            if (midiMode) env.release();
        }
    }
    renderTo (n);
    midi.clear();
    if (! usePattern || (kIsSynth && ! playing && numHeld == 0)) uiCurrentStep.store (-1);

    // --- reverb
    {
        juce::Reverb::Parameters rp;
        rp.roomSize   = 0.45f + 0.54f * p.rvSize->load();
        rp.damping    = p.rvDamp->load();
        rp.width      = p.rvWidth->load();
        rp.wetLevel   = p.rvMix->load() * 0.45f;
        rp.dryLevel   = 0.5f;   // juce::Reverb duplica la señal seca internamente
        rp.freezeMode = 0.0f;
        const auto cur = reverb.getParameters();
        if (! juce::exactlyEqual (cur.roomSize, rp.roomSize) || ! juce::exactlyEqual (cur.damping, rp.damping)
            || ! juce::exactlyEqual (cur.width, rp.width) || ! juce::exactlyEqual (cur.wetLevel, rp.wetLevel))
            reverb.setParameters (rp);
        if (R != nullptr) reverb.processStereo (L, R, n);
        else              reverb.processMono (L, n);
    }

    // --- polvo, dry/wet y salida
    const float gain = juce::Decibels::decibelsToGain (p.outGain->load());
    const float wet  = p.mix != nullptr ? p.mix->load() : 1.0f;
    const float noiseAmt = (! kIsSynth || playing || numHeld > 0 || env.isActive()) ? p.noise->load() : 0.0f;
    const float* dL = dryBuffer.getReadPointer (0);
    const float* dR = dryBuffer.getReadPointer (1);
    float peak = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        float l = L[i], r = R != nullptr ? R[i] : L[i];
        dust.process (l, r, noiseAmt, sr);
        if (! kIsSynth) { l = dL[i] + wet * (l - dL[i]); r = dR[i] + wet * (r - dR[i]); }
        l = safetyLimit (l * gain);
        r = safetyLimit (r * gain);
        if (! std::isfinite (l) || ! std::isfinite (r)) { l = r = 0.0f; delay.reset(); phaser.reset(); filter.reset(); dist.reset(); }
        if (R != nullptr) { L[i] = l; R[i] = r; }
        else L[i] = 0.5f * (l + r);
        peak = std::max (peak, std::max (std::abs (l), std::abs (r)));
    }

    uiLevel.store (std::max (peak, uiLevel.load() * 0.85f));
    uiEnvelope.store (env.value * stepAmp);
}

//==============================================================================
float DubzyProcessor::getStepVelocity (int patternIndex, int step) const
{
    step = juce::jlimit (0, kNumSteps - 1, step);
    if (patternIndex >= kUserPatternIndex) return userPattern[(size_t) step].load();
    return stepCharToVelocity (kPatterns[juce::jlimit (0, kNumFactoryPatterns - 1, patternIndex)].steps[step]);
}

int DubzyProcessor::getPatternIndex() const { return juce::jlimit (0, kUserPatternIndex, (int) p.pattern->load()); }

void DubzyProcessor::setParamNormalised (const char* id, float normalised)
{
    if (auto* param = apvts.getParameter (id))
    {
        param->beginChangeGesture();
        param->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, normalised));
        param->endChangeGesture();
    }
}

void DubzyProcessor::setParam (const char* id, float realValue)
{
    if (auto* param = apvts.getParameter (id))
        setParamNormalised (id, param->convertTo0to1 (realValue));
}

void DubzyProcessor::resetAllToDefault()
{
    for (auto* param : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (param))
        {
            if (rp->getParameterID() == ids::trigMode) continue;   // el modo de disparo no lo pisa un preset
            rp->beginChangeGesture();
            rp->setValueNotifyingHost (rp->getDefaultValue());
            rp->endChangeGesture();
        }
}

//==============================================================================
// Presets
int DubzyProcessor::getNumPrograms() { return kNumFactoryPresets; }

const juce::String DubzyProcessor::getProgramName (int index)
{
    return juce::isPositiveAndBelow (index, kNumFactoryPresets) ? juce::String (kFactoryPresets[index].name) : juce::String();
}

void DubzyProcessor::setCurrentProgram (int index)
{
    if (juce::isPositiveAndBelow (index, kNumFactoryPresets))
        applyFactoryPreset (index);
}

void DubzyProcessor::applyFactoryPreset (int index)
{
    if (! juce::isPositiveAndBelow (index, kNumFactoryPresets)) return;
    resetAllToDefault();
    for (const auto& v : kFactoryPresets[index].values)
        setParam (v.id, v.value);
    currentProgram = index;
    presetName = kFactoryPresets[index].name;
    uiPresetChangeCount.fetch_add (1);
}

static juce::String patternToString (const std::array<std::atomic<float>, kNumSteps>& pat)
{
    juce::String s;
    for (auto& v : pat)
    {
        const float x = v.load();
        s << (x > 0.85f ? "X" : x > 0.55f ? "x" : x > 0.05f ? "o" : ".");
    }
    return s;
}

static void stringToPattern (const juce::String& s, std::array<std::atomic<float>, kNumSteps>& pat)
{
    if (s.length() != kNumSteps) return;
    for (int i = 0; i < kNumSteps; ++i)
        pat[(size_t) i].store (stepCharToVelocity ((char) s[i]));
}

void DubzyProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("userPattern", patternToString (userPattern), nullptr);
    state.setProperty ("presetName", presetName, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void DubzyProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            stringToPattern (tree.getProperty ("userPattern").toString(), userPattern);
            presetName = tree.getProperty ("presetName", "INIT DUBZY").toString();
            apvts.replaceState (tree);
            uiPresetChangeCount.fetch_add (1);
        }
}

juce::File DubzyProcessor::getUserPresetFolder()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
               .getChildFile ("DUBZY Presets").getChildFile (kIsSynth ? "SYNTH" : "FX");
}

bool DubzyProcessor::saveUserPreset (const juce::File& file)
{
    auto state = apvts.copyState();
    state.setProperty ("userPattern", patternToString (userPattern), nullptr);
    state.setProperty ("presetName", file.getFileNameWithoutExtension().toUpperCase(), nullptr);
    auto xml = state.createXml();
    if (xml == nullptr) return false;
    file.getParentDirectory().createDirectory();
    if (! xml->writeTo (file)) return false;
    presetName = file.getFileNameWithoutExtension().toUpperCase();
    uiPresetChangeCount.fetch_add (1);
    return true;
}

bool DubzyProcessor::loadUserPreset (const juce::File& file)
{
    auto xml = juce::XmlDocument::parse (file);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return false;
    auto tree = juce::ValueTree::fromXml (*xml);
    stringToPattern (tree.getProperty ("userPattern").toString(), userPattern);
    // Se aplican parámetro por parámetro para que el host registre los cambios
    for (auto* param : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (param))
            for (auto child : tree)
                if (child.getProperty ("id").toString() == rp->getParameterID())
                    setParam (rp->getParameterID().toRawUTF8(), (float) child.getProperty ("value"));
    presetName = file.getFileNameWithoutExtension().toUpperCase();
    uiPresetChangeCount.fetch_add (1);
    return true;
}

//==============================================================================
// Azar
void DubzyProcessor::randomizeSection (Section section)
{
    auto uni  = [this] (float lo, float hi) { return lo + (hi - lo) * rnd.nextFloat(); };
    auto logr = [this] (float lo, float hi) { return lo * std::pow (hi / lo, rnd.nextFloat()); };
    auto pick = [this] (std::initializer_list<std::pair<int, float>> opts)
    {
        float total = 0.0f; for (auto& o : opts) total += o.second;
        float x = rnd.nextFloat() * total;
        for (auto& o : opts) { if ((x -= o.second) <= 0.0f) return o.first; }
        return opts.begin()->first;
    };

    switch (section)
    {
        case Section::chord:
            setParam (ids::chordType, (float) pick ({ {0,3}, {1,3}, {2,2}, {3,2}, {4,2}, {5,1.5f}, {6,1.5f}, {7,1}, {8,1}, {9,0.6f}, {10,0.5f}, {11,0.5f}, {12,0.8f} }));
            setParam (ids::inversion, (float) rnd.nextInt (4));
            setParam (ids::octave, (float) pick ({ {1,3}, {2,4}, {3,1} }));
            setParam (ids::openVoice, rnd.nextFloat() < 0.4f ? 1.0f : 0.0f);
            setParam (ids::attack, logr (0.5f, 25.0f));
            setParam (ids::decay, logr (90.0f, 900.0f));
            break;

        case Section::osc:
        {
            setParam (ids::oscA, (float) pick ({ {0,4}, {5,2}, {2,1.5f}, {1,1}, {3,1}, {6,1}, {4,0.5f} }));
            setParam (ids::oscB, (float) pick ({ {0,2}, {1,2}, {2,1.5f}, {3,1.5f}, {4,1.5f}, {5,1}, {6,1}, {7,0.3f} }));
            setParam (ids::oscBTune, (float) pick ({ {0,5}, {12,2}, {-12,2}, {7,1}, {19,0.5f}, {5,0.5f} }));
            setParam (ids::oscMix, uni (0.0f, 0.7f));
            setParam (ids::fm, rnd.nextFloat() < 0.6f ? 0.0f : uni (0.1f, 0.6f));
            setParam (ids::pw, uni (0.0f, 0.8f));
            setParam (ids::detune, uni (3.0f, 26.0f));
            setParam (ids::sub, uni (0.0f, 0.5f));
            break;
        }

        case Section::shape:
            setParam (ids::attack, logr (0.5f, 25.0f));
            setParam (ids::decay, logr (80.0f, 900.0f));
            setParam (ids::depth, rnd.nextFloat() < 0.7f ? 1.0f : uni (0.6f, 1.0f));
            break;

        case Section::rhythm:
            setParam (ids::rate, (float) pick ({ {3,6}, {1,1.5f}, {4,1.5f}, {2,1} }));
            setParam (ids::swing, uni (0.0f, 0.45f));
            setParam (ids::gate, uni (0.08f, 0.6f));
            setParam (ids::accent, uni (0.3f, 1.0f));
            setParam (ids::prob, rnd.nextFloat() < 0.5f ? 1.0f : uni (0.7f, 1.0f));
            break;

        case Section::filter:
            setParam (ids::fMode, (float) pick ({ {0,6}, {1,2}, {2,1} }));
            setParam (ids::cutoff, logr (300.0f, 4000.0f));
            setParam (ids::reso, uni (0.1f, 0.75f));
            setParam (ids::fenv, uni (0.1f, 0.7f));
            setParam (ids::lfoRate, logr (0.03f, 0.6f));
            setParam (ids::lfoDepth, uni (0.0f, 0.6f));
            break;

        case Section::distortion:
            setParam (ids::dType, (float) pick ({ {0,4}, {1,3}, {2,1.5f}, {3,1.5f} }));
            setParam (ids::dDrive, uni (0.1f, 0.7f));
            setParam (ids::dTone, logr (1500.0f, 12000.0f));
            setParam (ids::dMix, rnd.nextFloat() < 0.2f ? 0.0f : uni (0.2f, 0.8f));
            break;

        case Section::phaser:
            setParam (ids::phRate, logr (0.03f, 1.2f));
            setParam (ids::phDepth, uni (0.2f, 1.0f));
            setParam (ids::phFb, uni (0.0f, 0.75f));
            setParam (ids::phMix, rnd.nextFloat() < 0.25f ? 0.0f : uni (0.1f, 0.7f));
            break;

        case Section::delay:
            setParam (ids::dlTime, (float) pick ({ {3,4}, {6,3}, {2,1.5f}, {5,1.5f}, {1,1}, {4,1}, {7,0.7f} }));
            setParam (ids::dlFb, uni (0.35f, 0.88f));
            setParam (ids::dlTone, logr (800.0f, 6000.0f));
            setParam (ids::dlWow, uni (0.0f, 0.55f));
            setParam (ids::dlPing, uni (0.0f, 1.0f));
            setParam (ids::dlMix, uni (0.15f, 0.55f));
            break;

        case Section::reverb:
            setParam (ids::rvSize, uni (0.5f, 0.97f));
            setParam (ids::rvDamp, uni (0.2f, 0.8f));
            setParam (ids::rvWidth, uni (0.6f, 1.0f));
            setParam (ids::rvMix, uni (0.1f, 0.45f));
            break;

        case Section::output:
            // DUST queda fuera del azar: es opt-in
            break;
    }
    presetName = "* " + presetName.trimCharactersAtStart ("* ");
    juce::ignoreUnused (logr);
    uiPresetChangeCount.fetch_add (1);
}

void DubzyProcessor::randomizeAll()
{
    for (auto s : { Section::chord, Section::osc, Section::shape, Section::rhythm, Section::filter, Section::distortion, Section::phaser, Section::delay, Section::reverb, Section::output })
        randomizeSection (s);
    if (rnd.nextFloat() < 0.3f) generateRandomPattern();
    else randomPickPattern();
    presetName = "RANDOM ALL";
    uiPresetChangeCount.fetch_add (1);
}

void DubzyProcessor::randomPickPattern()
{
    const int current = getPatternIndex();
    int next = current;
    while (next == current) next = rnd.nextInt (kNumFactoryPatterns);
    setParam (ids::pattern, (float) next);
}

void DubzyProcessor::generateRandomPattern()
{
    // Pesos por posición: contratiempos de corchea y la grilla de puntillo (3/16) mandan
    float w[kNumSteps];
    for (int i = 0; i < kNumSteps; ++i)
    {
        float x = 0.12f;
        if (i % 4 == 2)  x = std::max (x, 0.6f);   // contratiempo
        if (i % 3 == 0)  x = std::max (x, 0.38f);  // puntillo
        if (i % 4 == 0)  x = std::max (x, 0.22f);  // tiempo fuerte
        w[i] = x;
    }

    std::array<float, kNumSteps> pat {};
    const int hits = 3 + rnd.nextInt (5);
    for (int h = 0; h < hits; ++h)
    {
        float total = 0.0f;
        for (int i = 0; i < kNumSteps; ++i) if (pat[(size_t) i] == 0.0f) total += w[i];
        float x = rnd.nextFloat() * total;
        for (int i = 0; i < kNumSteps; ++i)
        {
            if (pat[(size_t) i] != 0.0f) continue;
            if ((x -= w[i]) <= 0.0f)
            {
                const float r = rnd.nextFloat();
                pat[(size_t) i] = r < 0.55f ? 1.0f : r < 0.85f ? 0.7f : 0.4f;
                break;
            }
        }
    }
    // fantasmas sueltos
    for (int i = 0; i < kNumSteps; ++i)
        if (pat[(size_t) i] == 0.0f && rnd.nextFloat() < 0.07f) pat[(size_t) i] = 0.4f;
    // al menos un acento
    if (std::none_of (pat.begin(), pat.end(), [] (float v) { return v >= 1.0f; }))
        for (auto& v : pat) if (v > 0.0f) { v = 1.0f; break; }

    for (int i = 0; i < kNumSteps; ++i) userPattern[(size_t) i].store (pat[(size_t) i]);
    setParam (ids::pattern, (float) kUserPatternIndex);
}

void DubzyProcessor::stepPattern (int delta)
{
    const int count = kUserPatternIndex + 1;
    setParam (ids::pattern, (float) (((getPatternIndex() + delta) % count + count) % count));
}

void DubzyProcessor::editStep (int step)
{
    if (! juce::isPositiveAndBelow (step, kNumSteps)) return;
    const int current = getPatternIndex();
    if (current != kUserPatternIndex)
    {
        for (int i = 0; i < kNumSteps; ++i) userPattern[(size_t) i].store (getStepVelocity (current, i));
        setParam (ids::pattern, (float) kUserPatternIndex);
    }
    auto& s = userPattern[(size_t) step];
    const float v = s.load();
    s.store (v <= 0.05f ? 1.0f : v > 0.85f ? 0.7f : v > 0.55f ? 0.4f : 0.0f);
}

//==============================================================================
juce::AudioProcessorEditor* DubzyProcessor::createEditor() { return new DubzyEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DubzyProcessor(); }
