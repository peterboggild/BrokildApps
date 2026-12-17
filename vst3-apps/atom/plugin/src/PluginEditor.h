#pragma once

// ATOM - the panel. Native JUCE, drawn entirely in code, the drum family's
// house style (Kickstart, Snare Tactics, Hats Off), so it cannot fail to load
// and the snapshot harness can render the real thing.
//
// The top half is the tom itself: the selected drum's hit is rendered offline
// by the SAME engine every time a control moves, drawn in two layers, the
// heads (warm) under the stick, shell and room (steel), with the pitch curve
// over it - so turning RESO or DECAY shows what it did before anything is
// hit. Beside it, the pad (the head is the tom, the hoop a rim shot) and six
// buttons, one per drum, 10" to the 18" floor tom: pressing one selects it and
// plays it. The bottom half is the controls.

#include <JuceHeader.h>

#include "PluginProcessor.h"

//==============================================================================
class AtLook  : public juce::LookAndFeel_V4
{
public:
    AtLook();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float start, float end, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int) override;
    juce::Font getPopupMenuFont() override;
    juce::Font getLabelFont (juce::Label&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool, bool) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    void drawTooltip (juce::Graphics&, const juce::String&, int w, int h) override;
    juce::Rectangle<int> getTooltipBounds (const juce::String&, juce::Point<int>, juce::Rectangle<int>) override;
};

//==============================================================================
class HitDisplay  : public juce::Component
{
public:
    void setHit (std::vector<float> full, std::vector<float> head, double seconds, const at::Params& p, double bpm, int drum);
    void paint (juce::Graphics&) override;
private:
    std::vector<float> full, head;
    double secs = 0.5, bpm = 120.0;
    int drum = 1;
    at::Params params;
};

class HitPad  : public juce::Component
{
public:
    //  velocity, articulation
    std::function<void (float, int)> onHit;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void flash() { glow = 1.0f; repaint(); }
    void decay() { if (glow > 0.0f) { glow = std::max (0.0f, glow - 0.12f); repaint(); } }
    float meterPeak = 0.0f, meterGr = 0.0f;
private:
    float glow = 0.0f;
};

//==============================================================================
class ATomEditor  : public juce::AudioProcessorEditor,
                            private juce::Timer,
                            private juce::AudioProcessorValueTreeState::Listener
{
public:
    explicit ATomEditor (ATomProcessor&);
    ~ATomEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

    //  for the snapshot harness: render the display now, not on the timer
    void refreshDisplayNow() { rebuildDisplay(); refreshPresetBox(); }
    int  numKnobs() const { return (int) knobs.size(); }
    juce::Rectangle<int> displayBounds() const { return display.getBounds(); }
    //  for the harness: switch the view as the buttons do, and count the knobs on show
    void setView (bool advanced) { proc.setAdvancedView (advanced); applyView(); }
    int  visibleKnobs() const { int n = 0; for (auto& k : knobs) if (k->slider.isVisible()) ++n; return n; }
    void refreshEditsNow() { refreshEdits(); }
    juce::String editsText() const { return editsBtn.getButtonText(); }
    void clickEdits() { if (editsBtn.onClick) editsBtn.onClick(); }

private:
    void timerCallback() override;
    void parameterChanged (const juce::String&, float) override;
    void rebuildDisplay();
    void refreshPresetBox();
    void stepPreset (int delta);
    void applyView();
    void refreshEdits();

    struct Knob
    {
        juce::Slider slider;
        juce::Label  label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
        int spec = -1;
    };

    struct Section { juce::String title; juce::Colour colour; juce::Rectangle<int> r; };

    Knob* knobFor (const char* id);
    void  layoutKnobs (juce::Rectangle<int> area, std::initializer_list<const char*> ids);

    ATomProcessor& proc;
    AtLook look;
    juce::TooltipWindow tips { this, 500 };

    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<Section> sections;

    //  ENGINE: four lit buttons, bound to the choice parameter
    juce::TextButton engineBtn[at::NUM_DRIVE_ENGINES];
    std::unique_ptr<juce::ParameterAttachment> engineAttach;
    juce::Label engineLabel;

    //  the two other choices: the echo's TIME and the KEYS map
    juce::ComboBox timeBox, keysBox;
    juce::Label timeLabel, keysLabel, bpmLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> timeAttach, keysAttach;

    juce::ComboBox presetBox;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" }, saveBtn { "SAVE" }, loadBtn { "LOAD" };
    //  the view (261217.3): SIMPLE or ADVANCED, and in SIMPLE the hidden controls changed since the sound was loaded
    juce::TextButton simpleBtn { "SIMPLE" }, advBtn { "ADVANCED" }, editsBtn;
    int shownEdits = -1; bool shownUndo = false;
    std::unique_ptr<juce::FileChooser> chooser;

    HitDisplay display;
    HitPad pad;
    //  the six drums: lit = the selected TOM; pressing one selects and plays it
    juce::TextButton drumBtn[at::kNumDrums];
    std::unique_ptr<juce::ParameterAttachment> tomAttach;
    juce::Label drumsLabel;
    int shownDrum = -1;

    std::atomic<bool> dirty { true };
    int lastHits = 0;
    int shownProgram = -1;
    juce::String shownName;
    double shownBpm = 0.0;
    int ticks = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ATomEditor)
};
