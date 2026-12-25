#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <atomic>
#include "Params.h"
#include "DSP.h"

// Un mismo procesador, dos plugins:
//  DUBZY FX    (DUBZY_SYNTH=0): recibe audio (Operator, un canal...) y lo recorta con el patrón rítmico.
//  DUBZY SYNTH (DUBZY_SYNTH=1): genera acordes con 2 osciladores + FM a partir de notas MIDI.
// Después ambos pasan por filtro, distorsión, phaser, delay de cinta y reverb.
class DubzyProcessor : public juce::AudioProcessor
{
public:
    DubzyProcessor();
    ~DubzyProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return dubzy::kIsSynth ? "DUBZY SYNTH" : "DUBZY FX"; }
    bool acceptsMidi() const override  { return dubzy::kIsSynth; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==========================================================================
    juce::AudioProcessorValueTreeState apvts;

    void applyFactoryPreset (int index);
    bool saveUserPreset (const juce::File& file);
    bool loadUserPreset (const juce::File& file);
    static juce::File getUserPresetFolder();
    juce::String getCurrentPresetName() const { return presetName; }

    void randomizeSection (dubzy::Section section);
    void randomizeAll();
    void randomPickPattern();
    void generateRandomPattern();
    void stepPattern (int delta);
    void editStep (int step);
    float getStepVelocity (int patternIndex, int step) const;
    int getPatternIndex() const;

    // Telemetría para la UI
    std::atomic<int>   uiCurrentStep { -1 };
    std::atomic<float> uiEnvelope { 0.0f };
    std::atomic<float> uiLevel { 0.0f };
    std::atomic<float> uiBpm { 120.0f };
    std::atomic<bool>  uiHostPlaying { false };
    std::atomic<int>   uiTriggerCount { 0 };
    std::atomic<int>   uiPresetChangeCount { 0 };

private:
    void setParam (const char* id, float realValue);
    void setParamNormalised (const char* id, float normalised);
    void resetAllToDefault();
    void buildChord();

    struct ParamPtrs
    {
        std::atomic<float>* chordType {}; std::atomic<float>* inversion {}; std::atomic<float>* octave {}; std::atomic<float>* openVoice {};
        std::atomic<float>* oscA {}; std::atomic<float>* oscB {}; std::atomic<float>* oscBTune {}; std::atomic<float>* oscMix {};
        std::atomic<float>* fm {}; std::atomic<float>* pw {}; std::atomic<float>* detune {}; std::atomic<float>* sub {};
        std::atomic<float>* attack {}; std::atomic<float>* decay {}; std::atomic<float>* depth {}; std::atomic<float>* inGain {};
        std::atomic<float>* trigMode {}; std::atomic<float>* pattern {}; std::atomic<float>* rate {}; std::atomic<float>* swing {};
        std::atomic<float>* gate {}; std::atomic<float>* accent {}; std::atomic<float>* prob {};
        std::atomic<float>* fMode {}; std::atomic<float>* cutoff {}; std::atomic<float>* reso {}; std::atomic<float>* fenv {};
        std::atomic<float>* lfoRate {}; std::atomic<float>* lfoDepth {};
        std::atomic<float>* dType {}; std::atomic<float>* dDrive {}; std::atomic<float>* dTone {}; std::atomic<float>* dMix {};
        std::atomic<float>* phRate {}; std::atomic<float>* phDepth {}; std::atomic<float>* phFb {}; std::atomic<float>* phMix {};
        std::atomic<float>* dlTime {}; std::atomic<float>* dlFb {}; std::atomic<float>* dlTone {};
        std::atomic<float>* dlWow {}; std::atomic<float>* dlPing {}; std::atomic<float>* dlMix {};
        std::atomic<float>* rvSize {}; std::atomic<float>* rvDamp {}; std::atomic<float>* rvWidth {}; std::atomic<float>* rvMix {};
        std::atomic<float>* noise {}; std::atomic<float>* mix {}; std::atomic<float>* outGain {};
    } p;

    std::array<std::atomic<float>, dubzy::kNumSteps> userPattern;
    juce::String presetName { "INIT DUBZY" };
    int currentProgram = 0;
    juce::Random rnd;

    // --- Estado de audio
    double sr = 44100.0;
    bool wasHostPlaying = false;
    double internalPpq = 0.0;
    juce::int64 lastStep = std::numeric_limits<juce::int64>::min();

    dubzy::dsp::AHREnvelope env;
    float stepAmp = 1.0f, stepAmpSm = 1.0f;
    float cutoffSm = 1800.0f;
    float lfoPhase = 0.0f;
    dubzy::dsp::DubFilter filter;
    dubzy::dsp::Distortion dist;
    dubzy::dsp::Phaser phaser;
    dubzy::dsp::TapeDelay delay;
    dubzy::dsp::Dust dust;
    dubzy::dsp::Rng audioRng;
    juce::Reverb reverb;
    juce::AudioBuffer<float> dryBuffer;

    // --- sinte (sólo DUBZY SYNTH)
    bool held[128] {};
    float heldVel[128] {};
    int numHeld = 0;
    static constexpr int kMaxTones = 8;
    struct Tone { dubzy::dsp::MultiOsc a, b; float note = 60.0f, panA = 0.3f, panB = 0.7f; };
    std::array<Tone, kMaxTones> tones;
    int numTones = 0;
    double subPhase = 0.0, subInc = 0.0;
    float chordGain = 0.3f, chordVelocity = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DubzyProcessor)
};
