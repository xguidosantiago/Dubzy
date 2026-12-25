// Programa de pruebas de DUBZY: render offline, chequeos de estabilidad y captura de la UI.
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "../Source/PluginProcessor.h"
#include "../Source/Presets.h"

using namespace juce;

struct FakePlayHead : AudioPlayHead
{
    double ppq = 0.0, bpm = 124.0;
    bool playing = true;
    Optional<PositionInfo> getPosition() const override
    {
        PositionInfo i;
        i.setBpm (bpm);
        i.setPpqPosition (ppq);
        i.setIsPlaying (playing);
        i.setTimeSignature (TimeSignature { 4, 4 });
        return i;
    }
};

struct Stats { float peak = 0; double sumSq = 0; long n = 0; int nonFinite = 0; double rms() const { return n ? std::sqrt (sumSq / (double) n) : 0.0; } };

static constexpr double kSr = 48000.0;
static constexpr int kBlock = 512;

static std::array<double, 128> phases {};

static Stats render (DubzyProcessor& proc, FakePlayHead& ph, double seconds, std::initializer_list<int> notes,
                     AudioBuffer<float>* capture = nullptr, int captureOffset = 0, std::function<void()> perBlock = {})
{
    Stats st;
    AudioBuffer<float> buf (2, kBlock);
    const int blocks = (int) (seconds * kSr / kBlock);
    for (int b = 0; b < blocks; ++b)
    {
        MidiBuffer midi;
        if (dubzy::kIsSynth)
        {
            if (b == 0) for (int nn : notes) midi.addEvent (MidiMessage::noteOn (1, nn, (uint8) 100), 0);
            if (b == blocks - 1) for (int nn : notes) midi.addEvent (MidiMessage::noteOff (1, nn), kBlock - 1);
        }
        else
        {
            // entrada: acorde sostenido (como si viniera de Operator), las notas se usan como frecuencias
            for (int i = 0; i < kBlock; ++i)
            {
                float x = 0.0f;
                for (int nn : notes)
                {
                    auto& ph = phases[(size_t) (nn & 127)];
                    ph += MidiMessage::getMidiNoteInHertz (nn) / kSr; if (ph >= 1.0) ph -= 1.0;
                    x += (float) (2.0 * ph - 1.0) * 0.15f;
                }
                buf.setSample (0, i, x); buf.setSample (1, i, x);
            }
        }
        proc.processBlock (buf, midi);
        if (ph.playing) ph.ppq += kBlock / kSr * ph.bpm / 60.0;
        for (int c = 0; c < 2; ++c)
        {
            auto* d = buf.getReadPointer (c);
            for (int i = 0; i < kBlock; ++i)
            {
                if (! std::isfinite (d[i])) { ++st.nonFinite; continue; }
                st.peak = jmax (st.peak, std::abs (d[i]));
                st.sumSq += d[i] * d[i]; ++st.n;
            }
        }
        if (capture != nullptr)
        {
            const int pos = captureOffset + b * kBlock;
            if (pos + kBlock <= capture->getNumSamples())
                for (int c = 0; c < 2; ++c) capture->copyFrom (c, pos, buf, c, 0, kBlock);
        }
        if (perBlock) perBlock();
    }
    return st;
}

static void writeWav (const AudioBuffer<float>& b, const File& f)
{
    f.deleteFile();
    WavAudioFormat wav;
    std::unique_ptr<OutputStream> os (f.createOutputStream());
    if (auto* w = wav.createWriterFor (os.get(), kSr, 2, 24, {}, 0))
    {
        os.release();
        std::unique_ptr<AudioFormatWriter> writer (w);
        writer->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
    }
}

static int failures = 0;
static void check (bool ok, const String& what)
{
    std::cout << (ok ? "  [OK]   " : "  [FALLA] ") << what << std::endl;
    if (! ok) ++failures;
}

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI gui;
    const File outDir = argc > 1 ? File (argv[1]) : File::getCurrentWorkingDirectory();
    outDir.createDirectory();

    DubzyProcessor proc;
    FakePlayHead ph;
    proc.setPlayHead (&ph);
    proc.setRateAndBufferSizeDetails (kSr, kBlock);
    proc.prepareToPlay (kSr, kBlock);

    std::cout << (dubzy::kIsSynth ? "DUBZY SYNTH" : "DUBZY FX") << " - pruebas" << std::endl;
    check (proc.getNumPrograms() >= 17, "presets de fabrica: " + String (proc.getNumPrograms()));
    check (dubzy::kNumFactoryPatterns >= 50, "patrones ritmicos: " + String (dubzy::kNumFactoryPatterns) + " + USUARIO");

    // 1) Cada preset suena, sin NaN y sin pasarse de 0 dBFS
    AudioBuffer<float> demo (2, (int) (kSr * 3.0 * 6));
    demo.clear();
    const int demoPresets[] = { 1, 2, 5, 7, 9, 11 };
    for (int i = 0; i < dubzy::kNumFactoryPresets; ++i)
    {
        proc.applyFactoryPreset (i);
        proc.prepareToPlay (kSr, kBlock);
        ph.ppq = 0.0;
        int demoSlot = -1;
        for (int k = 0; k < 6; ++k) if (demoPresets[k] == i) demoSlot = k;
        auto s = render (proc, ph, 3.0, { 50, 53, 57, 60 }, demoSlot >= 0 ? &demo : nullptr, demoSlot * (int) (kSr * 3.0));
        check (s.nonFinite == 0 && s.peak <= 1.0f && s.rms() > 0.003,
               String (dubzy::kFactoryPresets[i].name).paddedRight (' ', 20)
                   + " pico " + String (s.peak, 3) + "  rms " + String (s.rms(), 4));
    }
    // fundido en los cortes del demo
    for (int k = 1; k < 6; ++k)
        for (int c = 0; c < 2; ++c)
        {
            const int at = k * (int) (kSr * 3.0);
            demo.applyGainRamp (c, at - 2400, 2400, 1.0f, 0.0f);
            demo.applyGainRamp (c, at, 480, 0.0f, 1.0f);
        }
    writeWav (demo, outDir.getChildFile (dubzy::kIsSynth ? "dubzy_synth_demo.wav" : "dubzy_fx_demo.wav"));

    // 2) Azar total repetido: estabilidad
    {
        int bad = 0; float worst = 0.0f;
        for (int i = 0; i < 60; ++i)
        {
            proc.randomizeAll();
            ph.ppq = 0.0;
            auto s = render (proc, ph, 1.0, { 48, 55 });
            if (s.nonFinite > 0 || s.peak > 1.0f) ++bad;
            worst = jmax (worst, s.peak);
        }
        check (bad == 0, "60 x AZAR TOTAL estable (pico max " + String (worst, 3) + ")");
    }

    // 3) Feedback del delay al maximo: no explota
    {
        proc.applyFactoryPreset (0);
        auto* fb = proc.apvts.getParameter (dubzy::ids::dlFb);
        fb->setValueNotifyingHost (1.0f);
        proc.prepareToPlay (kSr, kBlock);
        ph.ppq = 0.0;
        auto s = render (proc, ph, 12.0, { 45, 52 });
        check (s.nonFinite == 0 && s.peak <= 1.0f, "delay autooscilando 12 s, pico " + String (s.peak, 3));
    }

    // 4) Reloj interno (transporte detenido)
    {
        proc.applyFactoryPreset (0);
        proc.prepareToPlay (kSr, kBlock);
        ph.playing = false;
        const int before = proc.uiTriggerCount.load();
        auto s = render (proc, ph, 2.0, { 50 });
        const int trig = proc.uiTriggerCount.load() - before;
        check (trig == 4 && s.rms() > 0.003, "reloj interno sin transporte: " + String (trig) + " golpes en 2 s (patron OFFBEAT = 4 por compas)");
        ph.playing = true;
    }

    // 4b) FX: el gate recorta de verdad (entre golpes casi silencio con delay/reverb apagados)
    if (! dubzy::kIsSynth)
    {
        proc.applyFactoryPreset (0);
        for (auto* id : { dubzy::ids::dlMix, dubzy::ids::rvMix, dubzy::ids::phMix, dubzy::ids::dMix, dubzy::ids::noise })
            proc.apvts.getParameter (id)->setValueNotifyingHost (0.0f);
        proc.prepareToPlay (kSr, kBlock);
        ph.ppq = 0.0;
        AudioBuffer<float> cap (2, (int) (kSr * 2.0));
        cap.clear();
        render (proc, ph, 2.0, { 45, 52, 57 }, &cap, 0);
        // patron OFFBEAT a 124 BPM: golpes en los pasos 3,7,11,15 -> paso 1 en silencio, paso 3 suena
        const double stepSec = 0.25 * 60.0 / 124.0;
        auto rmsAt = [&] (double t0) { return cap.getRMSLevel (0, (int) (t0 * kSr), (int) (0.04 * kSr)); };
        const float quiet = rmsAt (0.01), loud = rmsAt (2.0 * stepSec + 0.005);
        check (loud > 0.05f && quiet < loud * 0.05f, "gate recorta la entrada (silencio " + String (quiet, 4) + " / golpe " + String (loud, 3) + ")");
    }

    // 4c) Modo MIDI (sólo SYNTH): el golpe sigue a las notas del piano roll
    if (dubzy::kIsSynth)
    {
        proc.applyFactoryPreset (0);
        for (auto* id : { dubzy::ids::dlMix, dubzy::ids::rvMix, dubzy::ids::phMix, dubzy::ids::dMix })
            proc.apvts.getParameter (id)->setValueNotifyingHost (0.0f);
        auto* tm = proc.apvts.getParameter (dubzy::ids::trigMode);
        tm->setValueNotifyingHost (tm->convertTo0to1 (1.0f));
        proc.prepareToPlay (kSr, kBlock);
        ph.ppq = 0.0;
        const int onB = (int) (0.5 * kSr / kBlock), offB = (int) (1.0 * kSr / kBlock), total = (int) (2.0 * kSr / kBlock);
        AudioBuffer<float> cap (2, total * kBlock); cap.clear();
        AudioBuffer<float> buf (2, kBlock);
        const int before = proc.uiTriggerCount.load();
        double phs = 0.0;
        for (int b = 0; b < total; ++b)
        {
            MidiBuffer midi;
            if (b == onB)  midi.addEvent (MidiMessage::noteOn (1, 50, (uint8) 110), 0);
            if (b == offB) midi.addEvent (MidiMessage::noteOff (1, 50), 0);
            for (int k = 0; k < kBlock; ++k)
            {
                phs += 110.0 / kSr; if (phs >= 1.0) phs -= 1.0;
                const float x = dubzy::kIsSynth ? 0.0f : (float) (2.0 * phs - 1.0) * 0.3f;
                buf.setSample (0, k, x); buf.setSample (1, k, x);
            }
            proc.processBlock (buf, midi);
            ph.ppq += kBlock / kSr * ph.bpm / 60.0;
            for (int c = 0; c < 2; ++c) cap.copyFrom (c, b * kBlock, buf, c, 0, kBlock);
        }
        auto rms = [&] (double t0, double d) { return cap.getRMSLevel (0, (int) (t0 * kSr), (int) (d * kSr)); };
        const float pre = rms (0.05, 0.4), during = rms (0.6, 0.3), after = rms (1.8, 0.15);
        const int trig = proc.uiTriggerCount.load() - before;
        check (trig == 1 && during > 0.02f && pre < during * 0.02f && after < during * 0.05f,
               "modo MIDI: 1 golpe por nota (antes " + String (pre, 4) + " / nota " + String (during, 3) + " / despues " + String (after, 4) + ")");
        tm->setValueNotifyingHost (0.0f);
    }

    // 4d) FX en modo OFF: sin gate, la señal pasa entera
    if (! dubzy::kIsSynth)
    {
        proc.applyFactoryPreset (0);
        auto* tm = proc.apvts.getParameter (dubzy::ids::trigMode);
        tm->setValueNotifyingHost (tm->convertTo0to1 (1.0f));   // FX: 1 = OFF
        for (auto* id : { dubzy::ids::dlMix, dubzy::ids::rvMix, dubzy::ids::phMix, dubzy::ids::dMix })
            proc.apvts.getParameter (id)->setValueNotifyingHost (0.0f);
        proc.prepareToPlay (kSr, kBlock);
        ph.ppq = 0.0;
        AudioBuffer<float> cap (2, (int) (kSr * 1.0)); cap.clear();
        render (proc, ph, 1.0, { 45, 52, 57 }, &cap, 0);
        const float a1 = cap.getRMSLevel (0, (int) (0.05 * kSr), (int) (0.04 * kSr));
        const float a2 = cap.getRMSLevel (0, (int) (0.55 * kSr), (int) (0.04 * kSr));
        check (a1 > 0.05f && std::abs (a1 - a2) < a1 * 0.3f, "modo OFF: sin recorte (" + String (a1, 3) + " / " + String (a2, 3) + ")");
        tm->setValueNotifyingHost (0.0f);
    }

    // 4e) Ningún preset de fábrica trae DUST
    {
        bool clean = true;
        for (int k = 0; k < dubzy::kNumFactoryPresets; ++k)
        {
            proc.applyFactoryPreset (k);
            clean &= proc.apvts.getRawParameterValue (dubzy::ids::noise)->load() < 1.0e-6f;
        }
        check (clean, "DUST en 0 en todos los presets");
    }

    // 5) Guardar / restaurar estado (incluye patron de usuario)
    {
        proc.randomizeAll();
        proc.generateRandomPattern();
        MemoryBlock mb;
        proc.getStateInformation (mb);
        DubzyProcessor other;
        other.setStateInformation (mb.getData(), (int) mb.getSize());
        bool same = true;
        for (int i = 0; i < proc.getParameters().size(); ++i)
            same &= std::abs (proc.getParameters()[i]->getValue() - other.getParameters()[i]->getValue()) < 1.0e-5f;
        for (int s = 0; s < dubzy::kNumSteps; ++s)
            same &= std::abs (proc.getStepVelocity (dubzy::kUserPatternIndex, s) - other.getStepVelocity (dubzy::kUserPatternIndex, s)) < 1.0e-5f;
        check (same, "estado guardado = estado restaurado");
    }

    // 6) Edicion de pasos
    {
        proc.apvts.getParameter (dubzy::ids::pattern)->setValueNotifyingHost (0.0f);
        const float before = proc.getStepVelocity (0, 0);
        proc.editStep (0);
        check (proc.getPatternIndex() == dubzy::kUserPatternIndex && proc.getStepVelocity (dubzy::kUserPatternIndex, 0) != before,
               "clic en paso copia el patron a USUARIO y lo edita");
    }

    // 7) Captura de la interfaz con audio corriendo
    {
        proc.applyFactoryPreset (2);
        proc.apvts.getParameter (dubzy::ids::pattern)->setValueNotifyingHost (
            proc.apvts.getParameter (dubzy::ids::pattern)->convertTo0to1 (6.0f));
        proc.prepareToPlay (kSr, kBlock);
        ph.ppq = 0.0;
        std::unique_ptr<AudioProcessorEditor> ed (proc.createEditor());
        auto pump = [] { MessageManager::getInstance()->runDispatchLoopUntil (4); };
        render (proc, ph, 2.06, { 50, 53, 57 }, nullptr, 0, pump);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.5f);
        PNGImageFormat png;
        auto f = outDir.getChildFile (dubzy::kIsSynth ? "dubzy_synth_ui.png" : "dubzy_fx_ui.png");
        f.deleteFile();
        if (auto os = f.createOutputStream()) png.writeImageToStream (img, *os);
        check (f.existsAsFile(), "captura de la UI: " + f.getFullPathName());
    }

    std::cout << (failures == 0 ? "TODO OK" : String (failures) + " FALLAS") << std::endl;
    return failures == 0 ? 0 : 1;
}
