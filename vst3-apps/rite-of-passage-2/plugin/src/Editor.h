#pragma once

#include <JuceHeader.h>

#include "Processor.h"

// RITE OF PASSAGE 2 — the panel. Three parts, top to bottom:
//   the header     the transition (bars, from the host's loop), FOLLOW LOOP, FADE IN / FADE OUT and the fade length
//   the timeline   the transition's bars across, one row per effect: its lamp (on/off) and its range, drawn and dragged
//   the editor     the selected effect's controls, with START / END: which end of its range the controls set
class Rite2Editor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Rite2Editor (Rite2Processor&);
    ~Rite2Editor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

    // for the snapshot test
    int selected() const { return sel; }
    void select (int i);
    void setEditingEnd (bool end);
    juce::Rectangle<int> rowArea (int i) const;           // the row's range area (to the right of its name)
    juce::Rectangle<int> lampArea (int i) const;
    double xToRel (int x) const;
    int relToX (double rel) const;

private:
    void timerCallback() override;
    void refreshKnobs();
    void knobChanged (int p);
    double snap (double rel, bool bars) const;
    void showRowMenu (int i);

    Rite2Processor& proc;
    rite2::Engine& eng;

    int sel = 0;
    bool editEnd = false;

    juce::TextButton followBtn { "FOLLOW LOOP" }, fadeInBtn { "FADE IN" }, fadeOutBtn { "FADE OUT" };
    juce::ComboBox fadeLenBox;
    juce::TextButton startBtn { "START" }, endBtn { "END" };
    juce::TextButton copyBtn, wholeBtn { "WHOLE TRANSITION" }, resetBtn { "RESET" };
    juce::OwnedArray<juce::Slider> knobs;
    juce::OwnedArray<juce::Label> knobLabels;

    // a drag on the timeline
    enum class Drag { None, Draw, Move, From, To } drag = Drag::None;
    int dragRow = -1;
    double dragAnchor = 0.0, dragFrom0 = 0.0, dragTo0 = 0.0;
    int hoverRow = -1;

    juce::Rectangle<int> header, timeline, ruler, editor;
    static constexpr int nameW = 178, rowH = 21, rulerH = 30;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Rite2Editor)
};
