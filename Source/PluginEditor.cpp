#include "PluginEditor.h"
#include "Presets.h"

namespace dubzy::ui
{
using namespace juce;

static String u8 (const char* s) { return String (CharPointer_UTF8 (s)); }

static DubzyLookAndFeel* lafOf (Component& c) { return dynamic_cast<DubzyLookAndFeel*> (&c.getLookAndFeel()); }

//==============================================================================
// Knob
Knob::Knob (DubzyProcessor& p, const char* paramId, const String& text) : label (text)
{
    slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    slider.setMouseDragSensitivity (220);
    slider.setScrollWheelEnabled (true);
    addAndMakeVisible (slider);
    attachment = std::make_unique<SliderAttachment> (p.apvts, paramId, slider);
    if (auto* param = p.apvts.getParameter (paramId))
        slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
    slider.addListener (this);
}

Knob::~Knob() { slider.removeListener (this); }

void Knob::resized()
{
    const int side = jmin (getWidth() - 4, getHeight() - 34, 60);
    const int top = (getHeight() - (side + 34)) / 2;
    slider.setBounds ((getWidth() - side) / 2, top + 16, side, side);
}

void Knob::paint (Graphics& g)
{
    auto* l = lafOf (*this);
    if (l == nullptr) return;
    const auto sb = slider.getBounds();
    g.setFont (DubzyLookAndFeel::spaced (l->semi (10.0f), 0.04f));
    g.setColour (colours::dim);
    g.drawText (label, 0, sb.getY() - 16, getWidth(), 14, Justification::centred, false);

    const bool active = slider.isMouseOverOrDragging();
    g.setFont (l->cond (12.0f));
    g.setColour (active ? colours::accent : colours::text.withAlpha (0.85f));
    g.drawText (slider.getTextFromValue (slider.getValue()), 0, sb.getBottom() + 1, getWidth(), 15, Justification::centred, false);
}

//==============================================================================
// Botones con ícono dibujado
IconButton::IconButton (Icon i, const String& tip, bool f) : Button (tip), icon (i), framed (f)
{
    setTooltip (tip);
    setMouseCursor (MouseCursor::PointingHandCursor);
}

void IconButton::paintButton (Graphics& g, bool over, bool down)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    if (framed || icon != Icon::shuffle)
    {
        g.setColour (down ? colours::accent.withAlpha (0.14f) : over ? Colour (0xff1e232b) : colours::control);
        g.fillRect (r);
        g.setColour (over ? colours::faint : colours::edge);
        g.drawRect (r, 1.0f);
    }
    else if (over)
    {
        g.setColour (colours::accent.withAlpha (0.1f));
        g.fillRect (r);
    }

    const Colour ink = down || (over && icon == Icon::shuffle) ? colours::accent : over ? colours::text : (framed ? colours::accent : colours::dim);
    g.setColour (ink);
    const float s = jmin (r.getWidth(), r.getHeight()) * (framed ? 0.42f : 0.5f);
    const auto c = r.getCentre();
    const PathStrokeType stroke (framed ? 2.0f : 1.5f, PathStrokeType::mitered, PathStrokeType::square);

    if (icon == Icon::left || icon == Icon::right)
    {
        const float d = icon == Icon::left ? 1.0f : -1.0f;
        Path p;
        p.startNewSubPath (c.x + d * s * 0.22f, c.y - s * 0.42f);
        p.lineTo (c.x - d * s * 0.22f, c.y);
        p.lineTo (c.x + d * s * 0.22f, c.y + s * 0.42f);
        g.strokePath (p, stroke);
        return;
    }

    // shuffle angular: dos trazos rectos que se cruzan
    const float x0 = c.x - s * 0.5f, x1 = c.x + s * 0.5f, yT = c.y - s * 0.32f, yB = c.y + s * 0.32f;
    const float k0 = x0 + s * 0.22f, k1 = x1 - s * 0.22f;
    Path p;
    p.startNewSubPath (x0, yT); p.lineTo (k0, yT); p.lineTo (k1, yB); p.lineTo (x1, yB);
    p.startNewSubPath (x0, yB); p.lineTo (k0, yB); p.lineTo (k1, yT); p.lineTo (x1, yT);
    const float ah = s * 0.2f;
    p.startNewSubPath (x1 - ah, yT - ah); p.lineTo (x1, yT); p.lineTo (x1 - ah, yT + ah);
    p.startNewSubPath (x1 - ah, yB - ah); p.lineTo (x1, yB); p.lineTo (x1 - ah, yB + ah);
    g.strokePath (p, stroke);
}

//==============================================================================
// Panel
Panel::Panel (const String& n, const String& t) : number (n), title (t)
{
    addAndMakeVisible (dice);
}

void Panel::resized()
{
    dice.setBounds (getWidth() - 34, 6, 26, 24);
    if (headerExtra != nullptr)
        headerExtra->setBounds (getWidth() - 40 - headerExtraWidth, 7, headerExtraWidth, 22);

    auto area = knobArea.isEmpty() ? getContentArea() : knobArea;
    if (knobs.isEmpty()) return;
    const int rows = (knobs.size() + columns - 1) / columns;
    const int cw = area.getWidth() / columns, rh = area.getHeight() / rows;
    for (int i = 0; i < knobs.size(); ++i)
        knobs[i]->setBounds (area.getX() + (i % columns) * cw, area.getY() + (i / columns) * rh, cw, rh);
}

void Panel::paint (Graphics& g)
{
    auto* l = lafOf (*this);
    if (l == nullptr) return;
    auto r = getLocalBounds().toFloat().reduced (0.5f);

    g.setGradientFill (ColourGradient (colours::panelTop, 0.0f, 0.0f, colours::panelBot, 0.0f, r.getBottom(), false));
    g.fillRect (r);
    g.setColour (colours::edge);
    g.drawRect (r, 1.0f);
    g.setColour (Colours::white.withAlpha (0.035f));
    g.fillRect (r.getX() + 6.0f, r.getY() + 1.0f, r.getWidth() - 12.0f, 1.0f);

    g.setColour (colours::accent);
    g.fillRect (r.getX(), r.getY(), 18.0f, 2.0f);
    g.fillRect (r.getX(), r.getY(), 2.0f, 12.0f);

    // cabecera: número tenue + título espaciado + línea divisoria
    g.setFont (l->cond (12.0f));
    g.setColour (colours::faint);
    g.drawText (number, 12, 8, 20, 20, Justification::centredLeft, false);
    g.setFont (DubzyLookAndFeel::spaced (l->semi (12.0f), 0.04f));
    g.setColour (colours::text);
    g.drawFittedText (title, 32, 8, getWidth() - 66 - (headerExtra != nullptr ? headerExtraWidth + 6 : 0), 20, Justification::centredLeft, 1, 0.7f);

    g.setColour (colours::well.withAlpha (0.9f));
    g.fillRect (1.0f, 35.0f, r.getWidth(), 1.0f);
    g.setColour (Colours::white.withAlpha (0.025f));
    g.fillRect (1.0f, 36.0f, r.getWidth(), 1.0f);
}

//==============================================================================
// Grilla de pasos
Rectangle<float> StepGrid::padBounds (int i) const
{
    const float gap = 4.0f, groupGap = 10.0f;
    const float padW = ((float) getWidth() - 15.0f * gap - 3.0f * groupGap) / 16.0f;
    const float x = (float) i * (padW + gap) + (float) (i / 4) * groupGap;
    return { x, 4.0f, padW, (float) getHeight() - 26.0f };
}

int StepGrid::stepAt (Point<float> pt) const
{
    for (int i = 0; i < kNumSteps; ++i)
        if (padBounds (i).expanded (2.0f, 4.0f).contains (pt)) return i;
    return -1;
}

void StepGrid::mouseDown (const MouseEvent& e)
{
    if ((int) proc.apvts.getRawParameterValue (ids::trigMode)->load() != 0) return;
    const int i = stepAt (e.position);
    if (i >= 0) { proc.editStep (i); repaint(); }
}

void StepGrid::mouseMove (const MouseEvent& e)
{
    const int i = stepAt (e.position);
    if (i != hover) { hover = i; repaint(); }
    setMouseCursor (i >= 0 ? MouseCursor::PointingHandCursor : MouseCursor::NormalCursor);
}

void StepGrid::paint (Graphics& g)
{
    auto* l = lafOf (*this);
    if (l == nullptr) return;
    const int pattern = proc.getPatternIndex();
    const int current = proc.uiCurrentStep.load();

    for (int grp = 0; grp < 4; ++grp)
    {
        auto block = padBounds (grp * 4).getUnion (padBounds (grp * 4 + 3)).expanded (3.0f, 3.0f);
        g.setColour (Colours::white.withAlpha (grp % 2 == 0 ? 0.03f : 0.012f));
        g.fillRect (block);
    }

    for (int i = 0; i < kNumSteps; ++i)
    {
        auto r = padBounds (i);
        const float v = proc.getStepVelocity (pattern, i);
        const bool isCurrent = i == current;

        g.setColour (colours::well);
        g.fillRect (r);

        if (v > 0.0f)
        {
            auto fill = r.reduced (2.0f);
            fill = fill.withTrimmedTop (fill.getHeight() * (1.0f - v));
            g.setGradientFill (ColourGradient (colours::accent.withAlpha (isCurrent ? 1.0f : 0.85f), fill.getX(), fill.getY(),
                                               colours::accent2.withAlpha (isCurrent ? 0.9f : 0.55f), fill.getX(), r.getBottom(), false));
            g.fillRect (fill);
            g.setColour (Colours::white.withAlpha (v >= 1.0f ? 0.85f : 0.35f));
            g.fillRect (fill.getX() + 1.0f, fill.getY(), fill.getWidth() - 2.0f, 1.5f);
        }

        if (isCurrent)
        {
            g.setColour (colours::accent.withAlpha (0.12f));
            g.fillRect (r.expanded (2.5f));
            g.setColour (colours::accent);
            g.drawRect (r.reduced (0.5f), 1.4f);
        }
        else
        {
            g.setColour (i == hover ? colours::accent.withAlpha (0.6f) : colours::edge);
            g.drawRect (r.reduced (0.5f), 1.0f);
        }

        g.setFont (l->cond (11.0f));
        g.setColour (isCurrent ? colours::accent : i % 4 == 0 ? colours::dim : colours::faint);
        g.drawText (String (i + 1), Rectangle<float> (r.getX(), r.getBottom() + 4.0f, r.getWidth(), 14.0f), Justification::centred, false);
    }

    // patrón desactivado: velo sobre la grilla con la explicación
    const int raw = (int) proc.apvts.getRawParameterValue (ids::trigMode)->load();
    const int trig = kIsSynth ? raw : (raw == 1 ? 2 : 0);
    if (trig != 0)
    {
        g.setColour (colours::bg.withAlpha (0.82f));
        g.fillRect (getLocalBounds());
        g.setColour (colours::accent);
        g.setFont (l->semi (15.0f));
        const String title = trig == 1 ? "MIDI MODE" : "GATE OFF";
        const String sub = trig == 1 ? "Each note in your piano roll triggers a hit and lasts as long as the note."
                                     : "No rhythmic gate: the signal goes straight into the effects.";
        g.drawText (title, getLocalBounds().withTrimmedBottom (getHeight() / 2 - 4), Justification::centredBottom, false);
        g.setColour (colours::dim);
        g.setFont (l->medium (12.0f));
        g.drawText (sub, getLocalBounds().withTrimmedTop (getHeight() / 2 + 6), Justification::centredTop, true);
    }
}

//==============================================================================
// Pantalla de patrón
void PatternLcd::paint (Graphics& g)
{
    auto* l = lafOf (*this);
    if (l == nullptr) return;
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (colours::well);
    g.fillRect (r);
    g.setColour (colours::edge);
    g.drawRect (r, 1.0f);

    const int idx = proc.getPatternIndex();
    const bool user = idx >= kUserPatternIndex;
    const String name = user ? String ("USER") : String (kPatterns[idx].name);

    g.setFont (DubzyLookAndFeel::spaced (l->semi (9.5f), 0.04f));
    g.setColour (colours::dim);
    g.drawText ("PATTERN", 12, 7, 80, 14, Justification::centredLeft, false);
    g.drawText (user ? String ("EDITABLE") : String (idx + 1) + " / 64", 0, 7, getWidth() - 12, 14, Justification::centredRight, false);

    g.setFont (l->light (34.0f));
    g.setColour (colours::accent);
    g.drawText (user ? String ("U") : String (idx + 1).paddedLeft ('0', 2), 10, 18, 70, 40, Justification::centredLeft, false);

    g.setFont (DubzyLookAndFeel::spaced (l->semi (12.5f), 0.04f));
    g.setColour (colours::text);
    g.drawText (name, 66, 24, getWidth() - 74, 16, Justification::centredLeft, true);

    g.setFont (l->cond (11.5f));
    const bool playing = proc.uiHostPlaying.load();
    g.setColour (playing ? colours::accent.withAlpha (0.9f) : colours::dim);
    g.fillEllipse (67.0f, 46.0f, 5.0f, 5.0f);
    g.setColour (colours::dim);
    g.drawText ((playing ? "SYNC  " : "FREE  ") + String (proc.uiBpm.load(), 1) + " BPM", 77, 41, getWidth() - 84, 14, Justification::centredLeft, false);
}

//==============================================================================
// Niebla + lámpara de sodio que late con los acordes
void FogView::advance (float dt)
{
    t += dt;
    levelSm += (proc.uiLevel.load() - levelSm) * 0.15f;
    const float e = proc.uiEnvelope.load();
    envSm = e > envSm ? envSm + (e - envSm) * 0.6f : envSm * 0.9f;
}

void FogView::paint (Graphics& g)
{
    auto* l = lafOf (*this);
    if (l == nullptr) return;
    const auto r = getLocalBounds().toFloat();
    const float w = r.getWidth(), h = r.getHeight();

    Path clip; clip.addRectangle (r.reduced (0.5f));
    g.saveState();
    g.reduceClipRegion (clip);
    g.fillAll (colours::well);

    // grilla tenue de pantalla de medición
    g.setColour (Colours::white.withAlpha (0.035f));
    for (int i = 1; i < 4; ++i) g.fillRect (0.0f, h * (float) i / 4.0f, w, 1.0f);
    for (int i = 1; i < 12; ++i) g.fillRect (w * (float) i / 12.0f, 0.0f, 1.0f, h);

    // analizador de barras: 48 columnas con tapa de pico, late con nivel y envolvente
    const int bars = 48;
    const float gap = 2.0f, bw = (w - gap * (float) (bars + 1)) / (float) bars;
    const float energy = jmin (1.0f, std::sqrt (levelSm) * 1.5f);
    for (int i = 0; i < bars; ++i)
    {
        const float fi = (float) i;
        const float shape = 0.5f + 0.5f * (0.55f * std::sin (fi * 0.37f + t * 1.3f)
                                         + 0.30f * std::sin (fi * 0.91f - t * 2.1f)
                                         + 0.15f * std::sin (fi * 2.3f + t * 3.7f));
        const float tilt = 1.0f - 0.55f * fi / (float) bars;  // más energía en graves
        float bh = h * (0.04f + 0.86f * energy * tilt * (0.35f + 0.65f * shape));
        bh = std::floor (bh / 4.0f) * 4.0f;                    // escalonado en bloques de 4 px
        const float x = gap + fi * (bw + gap);
        const auto col = Rectangle<float> (x, h - bh, bw, bh);
        g.setGradientFill (ColourGradient (colours::accent.withAlpha (0.55f + 0.45f * envSm), 0.0f, h - bh,
                                           colours::accent2.withAlpha (0.35f), 0.0f, h, false));
        g.fillRect (col);
        g.setColour (Colours::white.withAlpha (0.25f + 0.6f * envSm));
        g.fillRect (x, h - bh - 3.0f, bw, 1.5f);
    }
    // franjas horizontales tipo LED
    g.setColour (colours::well.withAlpha (0.55f));
    for (float y = h - 4.0f; y > 0.0f; y -= 4.0f) g.fillRect (0.0f, y, w, 1.0f);

    if (levelSm < 0.002f && ! proc.uiHostPlaying.load())
    {
        g.setFont (DubzyLookAndFeel::spaced (l->semi (10.0f), 0.04f));
        g.setColour (colours::dim);
        g.drawText ("WAITING FOR MIDI", r.reduced (12.0f, 8.0f), Justification::topLeft, false);
    }

    g.restoreState();
    g.setColour (colours::edge);
    g.drawRect (r.reduced (0.5f), 1.0f);
}

//==============================================================================
// Vista principal
Knob* MainView::knob (const char* id, const String& label) { return new Knob (proc, id, label); }

MainView::MainView (DubzyProcessor& p) : proc (p)
{

#if DUBZY_SYNTH
    // CHORD
    chord.setColumns (5);
    chord.addKnob (knob (ids::chordType, "TYPE"));
    chord.addKnob (knob (ids::inversion, "INVERSION"));
    chord.addKnob (knob (ids::octave,    "OCTAVE"));
    chord.addKnob (knob (ids::attack,    "ATTACK"));
    chord.addKnob (knob (ids::decay,     "DECAY"));
    chord.addAndMakeVisible (openToggle);
    chord.headerExtra = &openToggle;
    openAttachment = std::make_unique<ButtonAttachment> (proc.apvts, ids::openVoice, openToggle);
    chord.dice.onClick = [this] { proc.randomizeSection (Section::chord); };

    // OSCILLATORS
    osc.setColumns (8);
    osc.addKnob (knob (ids::oscA,     "A WAVE"));
    osc.addKnob (knob (ids::oscB,     "B WAVE"));
    osc.addKnob (knob (ids::oscBTune, "B TUNE"));
    osc.addKnob (knob (ids::oscMix,   "A/B MIX"));
    osc.addKnob (knob (ids::fm,       "FM B>A"));
    osc.addKnob (knob (ids::pw,       "PULSE W"));
    osc.addKnob (knob (ids::detune,   "DETUNE"));
    osc.addKnob (knob (ids::sub,      "SUB"));
    osc.dice.onClick = [this] { proc.randomizeSection (Section::osc); };
#else
    // SHAPE
    shape.setColumns (2);
    shape.addKnob (knob (ids::attack, "ATTACK"));
    shape.addKnob (knob (ids::decay,  "DECAY"));
    shape.addKnob (knob (ids::depth,  "DEPTH"));
    shape.addKnob (knob (ids::inGain, "INPUT"));
    shape.dice.onClick = [this] { proc.randomizeSection (Section::shape); };
#endif

    // 02 RITMO
    rhythm.setColumns (5);
    rhythm.addKnob (knob (ids::rate,   "RATE"));
    rhythm.addKnob (knob (ids::swing,  "SWING"));
    rhythm.addKnob (knob (ids::gate,   "GATE"));
    rhythm.addKnob (knob (ids::accent, "ACCENT"));
    rhythm.addKnob (knob (ids::prob,   "PROB."));
    for (auto* c : std::initializer_list<Component*> { &grid, &lcd, &prevPattern, &nextPattern, &pickPattern, &genPattern })
        rhythm.addAndMakeVisible (c);
    if (auto* tp = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (ids::trigMode)))
        for (int k = 0; k < tp->choices.size(); ++k) trigBox.addItem ("TRIGGER: " + tp->choices[k], k + 1);
    trigAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, ids::trigMode, trigBox);
    trigBox.setTooltip (kIsSynth ? "PATTERN: internal rhythm  |  MIDI: notes from your piano roll trigger each hit"
                                 : "PATTERN: internal rhythm  |  OFF: no gate, effects only");
    rhythm.addAndMakeVisible (trigBox);
    rhythm.headerExtra = &trigBox;
    rhythm.headerExtraWidth = 210;
    prevPattern.onClick = [this] { proc.stepPattern (-1); };
    nextPattern.onClick = [this] { proc.stepPattern (1); };
    pickPattern.onClick = [this] { proc.randomPickPattern(); };
    genPattern.onClick  = [this] { proc.generateRandomPattern(); };
    rhythm.dice.onClick = [this]
    {
        proc.randomizeSection (Section::rhythm);
        if (Random::getSystemRandom().nextFloat() < 0.7f) proc.randomPickPattern();
        else proc.generateRandomPattern();
    };

    // 03 FILTRO
    filter.setColumns (3);
    filter.addKnob (knob (ids::fMode,    "MODE"));
    filter.addKnob (knob (ids::cutoff,   "CUTOFF"));
    filter.addKnob (knob (ids::reso,     "RESO"));
    filter.addKnob (knob (ids::fenv,     "ENV"));
    filter.addKnob (knob (ids::lfoRate,  "LFO RATE"));
    filter.addKnob (knob (ids::lfoDepth, "LFO DEPTH"));
    filter.dice.onClick = [this] { proc.randomizeSection (Section::filter); };

    // DISTORTION
    dist.setColumns (2);
    dist.addKnob (knob (ids::dType,  "TYPE"));
    dist.addKnob (knob (ids::dDrive, "DRIVE"));
    dist.addKnob (knob (ids::dTone,  "TONE"));
    dist.addKnob (knob (ids::dMix,   "MIX"));
    dist.dice.onClick = [this] { proc.randomizeSection (Section::distortion); };

    // PHASER
    phaser.setColumns (2);
    phaser.addKnob (knob (ids::phRate,  "RATE"));
    phaser.addKnob (knob (ids::phDepth, "DEPTH"));
    phaser.addKnob (knob (ids::phFb,    "FEEDBACK"));
    phaser.addKnob (knob (ids::phMix,   "MIX"));
    phaser.dice.onClick = [this] { proc.randomizeSection (Section::phaser); };

    // 05 DELAY
    delay.setColumns (3);
    delay.addKnob (knob (ids::dlTime, "TIME"));
    delay.addKnob (knob (ids::dlFb,   "FEEDBACK"));
    delay.addKnob (knob (ids::dlTone, "TONE"));
    delay.addKnob (knob (ids::dlWow,  "WOW"));
    delay.addKnob (knob (ids::dlPing, "PINGPONG"));
    delay.addKnob (knob (ids::dlMix,  "MIX"));
    delay.dice.onClick = [this] { proc.randomizeSection (Section::delay); };

    // 06 REVERB
    reverb.setColumns (2);
    reverb.addKnob (knob (ids::rvSize,  "SIZE"));
    reverb.addKnob (knob (ids::rvDamp,  "DAMP"));
    reverb.addKnob (knob (ids::rvWidth, "WIDTH"));
    reverb.addKnob (knob (ids::rvMix,   "MIX"));
    reverb.dice.onClick = [this] { proc.randomizeSection (Section::reverb); };

    // 07 SALIDA
    output.setColumns (kIsSynth ? 1 : 2);
    output.addKnob (knob (ids::noise,   "DUST"));
   #if ! DUBZY_SYNTH
    output.addKnob (knob (ids::mix,     "DRY/WET"));
   #endif
    output.addKnob (knob (ids::outGain, "VOLUME"));
    output.dice.onClick = [this] { proc.randomizeSection (Section::output); };

    for (auto* c : std::initializer_list<Component*> { &rhythm, &filter, &dist, &phaser, &delay, &reverb, &output,
                                                       &fog, &presetBox, &prevPreset, &nextPreset, &saveButton, &loadButton, &diceAll })
        addAndMakeVisible (c);
    if (kIsSynth) { addAndMakeVisible (chord); addAndMakeVisible (osc); }
    else addAndMakeVisible (shape);

    // Presets
    rebuildPresetMenu();
    presetBox.onChange = [this] { presetChosen(); };
    prevPreset.onClick = [this] { proc.applyFactoryPreset ((proc.getCurrentProgram() + kNumFactoryPresets - 1) % kNumFactoryPresets); };
    nextPreset.onClick = [this] { proc.applyFactoryPreset ((proc.getCurrentProgram() + 1) % kNumFactoryPresets); };
    saveButton.onClick = [this] { savePreset(); };
    loadButton.onClick = [this] { loadPreset(); };
    diceAll.onClick    = [this] { proc.randomizeAll(); };

    setSize (kWidth, kHeight); // al final: así resized() ya ve todas las perillas
    startTimerHz (30);
}

MainView::~MainView() { stopTimer(); }

void MainView::rebuildPresetMenu()
{
    presetBox.clear (dontSendNotification);
    presetBox.addSectionHeading ("FACTORY");
    for (int i = 0; i < kNumFactoryPresets; ++i)
        presetBox.addItem (kFactoryPresets[i].name, i + 1);

    presetBox.addSeparator();
    presetBox.addSectionHeading ("USER PRESETS");
    userPresetFiles = DubzyProcessor::getUserPresetFolder().findChildFiles (File::findFiles, false, "*.dubzy");
    userPresetFiles.sort();
    for (int i = 0; i < userPresetFiles.size(); ++i)
        presetBox.addItem (userPresetFiles[i].getFileNameWithoutExtension().toUpperCase(), 1000 + i);
    if (userPresetFiles.isEmpty())
    {
        presetBox.addItem ("(EMPTY - USE SAVE)", 999);
        presetBox.setItemEnabled (999, false);
    }
    presetBox.setText (proc.getCurrentPresetName(), dontSendNotification);
}

void MainView::presetChosen()
{
    const int id = presetBox.getSelectedId();
    if (id >= 1 && id <= kNumFactoryPresets) proc.applyFactoryPreset (id - 1);
    else if (id >= 1000 && id - 1000 < userPresetFiles.size()) proc.loadUserPreset (userPresetFiles[id - 1000]);
}

void MainView::savePreset()
{
    auto folder = DubzyProcessor::getUserPresetFolder();
    folder.createDirectory();
    chooser = std::make_unique<FileChooser> ("Save DUBZY preset", folder.getChildFile ("MY PRESET.dubzy"), "*.dubzy");
    chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles
                              | FileBrowserComponent::warnAboutOverwriting,
                          [this] (const FileChooser& fc)
                          {
                              const auto f = fc.getResult();
                              if (f != File()) { proc.saveUserPreset (f.withFileExtension ("dubzy")); rebuildPresetMenu(); }
                          });
}

void MainView::loadPreset()
{
    auto folder = DubzyProcessor::getUserPresetFolder();
    folder.createDirectory();
    chooser = std::make_unique<FileChooser> ("Load DUBZY preset", folder, "*.dubzy");
    chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
                          [this] (const FileChooser& fc)
                          {
                              const auto f = fc.getResult();
                              if (f.existsAsFile()) { proc.loadUserPreset (f); rebuildPresetMenu(); }
                          });
}

void MainView::timerCallback()
{
    fog.advance (1.0f / 30.0f);
    fog.repaint();
    grid.repaint();
    lcd.repaint();

    const int pc = proc.uiPresetChangeCount.load();
    if (pc != lastPresetCount)
    {
        lastPresetCount = pc;
        presetBox.setText (proc.getCurrentPresetName(), dontSendNotification);
    }

    const float lvl = proc.uiLevel.load();
    meterSm = lvl > meterSm ? lvl : meterSm * 0.9f;
    repaint (getLocalBounds().removeFromBottom (80));
}

void MainView::resized()
{
    // Cabecera
    fog.setBounds (300, 12, 420, 76);
    presetBox.setBounds (744, 18, 260, 32);
    prevPreset.setBounds (1008, 18, 30, 32);
    nextPreset.setBounds (1042, 18, 30, 32);
    saveButton.setBounds (744, 58, 128, 24);
    loadButton.setBounds (876, 58, 128, 24);
    diceAll.setBounds (1106, 12, 56, 56);

    // Ritmo
    rhythm.setBounds (20, 102, 1160, 164);
    lcd.setBounds (14, 40, 196, 76);
    prevPattern.setBounds (14, 124, 30, 26);
    nextPattern.setBounds (48, 124, 30, 26);
    pickPattern.setBounds (82, 124, 54, 26);
    genPattern.setBounds (140, 124, 70, 26);
    grid.setBounds (230, 40, 650, 112);
    rhythm.knobArea = { 894, 38, 256, 118 };
    rhythm.resized();

    // Módulos: el ancho de cada columna se reparte según cuántas perillas hay
    auto layoutRow = [] (int y, int h, std::initializer_list<std::pair<Panel*, int>> panels)
    {
        const int gap = 4, pad = 20, total = 1160;
        int cols = 0; for (auto& pc : panels) cols += pc.second;
        const int n = (int) panels.size();
        const int cell = (total - n * pad - (n - 1) * gap) / cols;
        int x = 20, i = 0;
        for (auto& pc : panels)
        {
            const bool last = ++i == n;
            const int w = last ? 20 + total - x : pc.second * cell + pad;
            pc.first->setBounds (x, y, w, h);
            x += w + gap;
        }
    };

   #if DUBZY_SYNTH
    layoutRow (276, 150, { { &chord, 5 }, { &osc, 8 } });
    layoutRow (436, 280, { { &filter, 3 }, { &dist, 2 }, { &phaser, 2 }, { &delay, 3 }, { &reverb, 2 }, { &output, 1 } });
   #else
    layoutRow (276, 280, { { &shape, 2 }, { &filter, 3 }, { &dist, 2 }, { &phaser, 2 }, { &delay, 3 }, { &reverb, 2 }, { &output, 2 } });
   #endif
}

void MainView::paint (Graphics& g)
{
    auto* l = lafOf (*this);
    g.setGradientFill (ColourGradient (colours::bgTop, 0.0f, 0.0f, colours::bg, 0.0f, (float) getHeight(), false));
    g.fillAll();
    if (l == nullptr) return;

    // barra superior
    g.setColour (Colours::black.withAlpha (0.35f));
    g.fillRect (0, 0, getWidth(), 96);
    g.setColour (colours::edge);
    g.fillRect (0, 96, getWidth(), 1);

    // logo: bloque de barras + wordmark
    for (int i = 0; i < 4; ++i)
    {
        const float bh = 10.0f + (float) ((i * 7) % 4) * 6.0f + (i == 1 ? 8.0f : 0.0f);
        g.setColour (i == 1 ? colours::accent : colours::accent2.interpolatedWith (colours::accent, (float) i / 3.0f).withAlpha (0.8f));
        g.fillRect (26.0f + (float) i * 7.0f, 54.0f - bh, 5.0f, bh);
    }
    g.setFont (DubzyLookAndFeel::spaced (l->semi (38.0f), 0.06f));
    g.setColour (colours::text);
    g.drawText ("DUBZY", 64, 12, 240, 48, Justification::centredLeft, false);
    g.setFont (l->medium (10.0f));
    g.setColour (colours::dim);
    g.drawText (kIsSynth ? "synth  dub chord engine" : "fx  rhythmic dub gate", 66, 60, 200, 14, Justification::centredLeft, false);
    g.setColour (colours::accent);
    g.drawText ("v1.1", 248, 60, 40, 14, Justification::centredLeft, false);

    g.setFont (DubzyLookAndFeel::spaced (l->semi (9.5f), 0.04f));
    g.setColour (colours::dim);
    g.drawText ("PRESET", 744, 2, 100, 14, Justification::centredLeft, false);
    g.drawText ("RANDOMIZE ALL", 1084, 72, 100, 14, Justification::centred, false);

    // pie: ayudas + medidor de salida
    auto foot = Rectangle<int> (20, kHeight - 74, 1160, 56);
    g.setFont (l->medium (11.5f));
    g.setColour (colours::dim);
    g.drawText ("Double-click: reset   |   Click steps: edit pattern   |   Shuffle icon: randomize module",
                foot.getX(), foot.getY() + 10, 760, 16, Justification::centredLeft, false);
    g.setColour (colours::faint);
    g.drawText (kIsSynth ? "The lowest note in the MIDI clip is the chord root. In THRU mode your own notes play as-is."
                         : "Put DUBZY FX after any instrument (e.g. Operator) or on an audio track: it chops the signal to the pattern.",
                foot.getX(), foot.getY() + 28, 760, 16, Justification::centredLeft, false);

    const float db = Decibels::gainToDecibels (meterSm, -60.0f);
    const float pos = jlimit (0.0f, 1.0f, jmap (db, -48.0f, 0.0f, 0.0f, 1.0f));
    const auto bar = Rectangle<float> (930.0f, (float) foot.getY() + 22.0f, 250.0f, 6.0f);
    g.setFont (DubzyLookAndFeel::spaced (l->semi (9.5f), 0.04f));
    g.setColour (colours::dim);
    g.drawText ("OUT", (int) bar.getX(), foot.getY() + 4, 60, 14, Justification::centredLeft, false);
    g.setFont (l->cond (11.0f));
    g.setColour (meterSm > 0.89f ? colours::hot : colours::text);
    g.drawText (meterSm > 0.0001f ? String (db, 1) + " dB" : String ("-inf"), (int) bar.getRight() - 80, foot.getY() + 4, 80, 14, Justification::centredRight, false);
    g.setColour (colours::well);
    g.fillRect (bar);
    ColourGradient mg (colours::accent2, bar.getX(), 0.0f, colours::hot, bar.getRight(), 0.0f, false);
    mg.addColour (0.6, colours::accent);
    mg.addColour (0.85, colours::amber);
    {
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (bar.withWidth (bar.getWidth() * pos).toNearestInt());
        g.setGradientFill (mg);
        g.fillRect (bar);
    }
    g.setFont (l->cond (9.5f));
    g.setColour (colours::faint);
    for (float tick : { -48.0f, -24.0f, -12.0f, -6.0f, 0.0f })
    {
        const float x = bar.getX() + bar.getWidth() * jmap (tick, -48.0f, 0.0f, 0.0f, 1.0f);
        g.drawText (String ((int) tick), (int) x - 15, (int) bar.getBottom() + 3, 30, 12, Justification::centred, false);
    }
}

} // namespace dubzy::ui

//==============================================================================
DubzyEditor::DubzyEditor (DubzyProcessor& p) : AudioProcessorEditor (p)
{
    setLookAndFeel (&lnf);
    view = std::make_unique<dubzy::ui::MainView> (p);
    addAndMakeVisible (*view);

    using MV = dubzy::ui::MainView;
    setResizable (true, true);
    setResizeLimits (MV::kWidth * 3 / 4, MV::kHeight * 3 / 4, MV::kWidth * 2, MV::kHeight * 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) MV::kWidth / (double) MV::kHeight);
    setSize (MV::kWidth, MV::kHeight);
}

DubzyEditor::~DubzyEditor()
{
    view.reset();
    setLookAndFeel (nullptr);
}

void DubzyEditor::resized()
{
    using MV = dubzy::ui::MainView;
    const float scale = (float) getWidth() / (float) MV::kWidth;
    view->setBounds (0, 0, MV::kWidth, MV::kHeight);
    view->setTransform (juce::AffineTransform::scale (scale));
}
