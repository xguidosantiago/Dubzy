#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"
#include "DubzyLookAndFeel.h"

namespace dubzy::ui
{
using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

//==============================================================================
class Knob : public juce::Component, private juce::Slider::Listener
{
public:
    Knob (DubzyProcessor&, const char* paramId, const juce::String& label);
    ~Knob() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void sliderValueChanged (juce::Slider*) override { repaint(); }
    juce::Slider slider;
    juce::String label;
    std::unique_ptr<SliderAttachment> attachment;
};

//==============================================================================
class IconButton : public juce::Button
{
public:
    enum class Icon { shuffle, left, right };
    IconButton (Icon i, const juce::String& tip, bool framed = false);
    void paintButton (juce::Graphics&, bool over, bool down) override;
private:
    Icon icon;
    bool framed;
};

//==============================================================================
class Panel : public juce::Component
{
public:
    Panel (const juce::String& number, const juce::String& title);
    void paint (juce::Graphics&) override;
    void resized() override;

    void addKnob (Knob* k) { knobs.add (k); addAndMakeVisible (k); }
    void setColumns (int c) { columns = c; }
    IconButton dice { IconButton::Icon::shuffle, "Randomize" };
    juce::Component* headerExtra = nullptr;
    int headerExtraWidth = 78;
    juce::Rectangle<int> knobArea;
    juce::Rectangle<int> getContentArea() const { return getLocalBounds().reduced (10, 0).withTrimmedTop (34).withTrimmedBottom (8); }

private:
    juce::String number, title;
    juce::OwnedArray<Knob> knobs;
    int columns = 2;
};

//==============================================================================
class StepGrid : public juce::Component
{
public:
    explicit StepGrid (DubzyProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }
private:
    juce::Rectangle<float> padBounds (int i) const;
    int stepAt (juce::Point<float>) const;
    DubzyProcessor& proc;
    int hover = -1;
};

//==============================================================================
class PatternLcd : public juce::Component
{
public:
    explicit PatternLcd (DubzyProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
private:
    DubzyProcessor& proc;
};

//==============================================================================
class FogView : public juce::Component
{
public:
    explicit FogView (DubzyProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void advance (float dt);
private:
    DubzyProcessor& proc;
    float t = 0.0f, levelSm = 0.0f, envSm = 0.0f;
};

//==============================================================================
class MainView : public juce::Component, private juce::Timer
{
public:
    explicit MainView (DubzyProcessor&);
    ~MainView() override;
    void paint (juce::Graphics&) override;
    void resized() override;

    static constexpr int kWidth = 1200, kHeight = dubzy::kIsSynth ? 800 : 640;

private:
    void timerCallback() override;
    void rebuildPresetMenu();
    void presetChosen();
    void savePreset();
    void loadPreset();
    Knob* knob (const char* id, const juce::String& label);

    DubzyProcessor& proc;

#if DUBZY_SYNTH
    Panel rhythm { "01", "RHYTHM" }, chord { "02", "CHORD" }, osc { "03", "OSCILLATORS" }, shape { "--", "SHAPE" },
          filter { "04", "FILTER" }, dist { "05", "DISTORTION" }, phaser { "06", "PHASER" },
          delay { "07", "DELAY" }, reverb { "08", "REVERB" }, output { "09", "OUTPUT" };
#else
    Panel rhythm { "01", "RHYTHM" }, chord { "--", "CHORD" }, osc { "--", "OSC" }, shape { "02", "SHAPE" },
          filter { "03", "FILTER" }, dist { "04", "DISTORTION" }, phaser { "05", "PHASER" },
          delay { "06", "DELAY" }, reverb { "07", "REVERB" }, output { "08", "OUTPUT" };
#endif

    juce::ToggleButton openToggle { "OPEN" };
    juce::ComboBox trigBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> trigAttachment;
    std::unique_ptr<ButtonAttachment> openAttachment;

    StepGrid grid { proc };
    PatternLcd lcd { proc };
    FogView fog { proc };
    IconButton prevPattern { IconButton::Icon::left, "Previous pattern" }, nextPattern { IconButton::Icon::right, "Next pattern" };
    juce::TextButton pickPattern { "RANDOM" }, genPattern { "GENERATE" };

    juce::ComboBox presetBox;
    IconButton prevPreset { IconButton::Icon::left, "Previous preset" }, nextPreset { IconButton::Icon::right, "Next preset" };
    juce::TextButton saveButton { "SAVE" }, loadButton { "LOAD" };
    IconButton diceAll { IconButton::Icon::shuffle, "Randomize all", true };
    juce::TooltipWindow tooltips { this, 600 };
    std::unique_ptr<juce::FileChooser> chooser;
    juce::Array<juce::File> userPresetFiles;

    int lastPresetCount = -1;
    float meterSm = 0.0f;
};
} // namespace dubzy::ui

//==============================================================================
class DubzyEditor : public juce::AudioProcessorEditor
{
public:
    explicit DubzyEditor (DubzyProcessor&);
    ~DubzyEditor() override;
    void paint (juce::Graphics& g) override { g.fillAll (dubzy::ui::colours::bg); }
    void resized() override;

private:
    dubzy::ui::DubzyLookAndFeel lnf;
    std::unique_ptr<dubzy::ui::MainView> view;
};
