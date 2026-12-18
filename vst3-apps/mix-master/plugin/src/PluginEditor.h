#pragma once

// MIX MASTER - the panel. Native JUCE in the drum family's machine-art parts,
// the same look as the Bus Strip, so the suite reads as one machine.
//
//   the header      the name, the build, whether this is THE MASTER
//   the bar         MIX PRESET (and its note), PASSAGE, BALANCE, LISTEN ALL
//   the bus list    every Bus Strip in the session: its track, its bus type,
//                   its locks, its live loudness, its OUT, its LISTEN state;
//                   after a LISTEN ALL, what each bus did and why
//   the right       MASTER OUT and the output meters
//   the CHAIN page  (MIX | CHAIN in the header) in the bus list's place: the
//                   master's HIGH-PASS, EQ, GLUE and LIMITER, their meters,
//                   the true peak and the signal flow
//   EXPORT CLEAN    a toggle with its own lamp in the header; while it is on
//                   the summary line says what it does, the chain is dimmed
//                   and LISTEN ALL is off

#include <JuceHeader.h>

#include <map>

#include "PluginProcessor.h"
#include "../../../bus-strip/plugin/src/Padlock.h"
#include "../../../bus-strip/plugin/src/PluginEditor.h"      // MASTER mode shows the real Bus Strip panel

//==============================================================================
class MmLook  : public juce::LookAndFeel_V4
{
public:
    MmLook();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float start, float end, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int) override;
    juce::Font getPopupMenuFont() override;
    juce::Font getLabelFont (juce::Label&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    void drawTooltip (juce::Graphics&, const juce::String&, int w, int h) override;
    juce::Rectangle<int> getTooltipBounds (const juce::String&, juce::Point<int>, juce::Rectangle<int>) override;
};

//==============================================================================
//  the rows: one per Bus Strip, painted (so a 32-bus session costs no components)
class MmBusRows  : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit MmBusRows (MixMasterProcessor& p);
    void paint (juce::Graphics&) override;
    void refresh();                           // the editor's timer: size to the bus count, repaint
    //  MASTER mode: every row has an EDIT button; the editor opens that bus's panel
    std::function<void (int slot)> onEdit;
    juce::TextButton* editButtonFor (int slot);
    static constexpr int kRowH = 40;
    //  the columns, left edge and width (the header above the list uses them too)
    struct Col { const char* title; int x, w; };
    static const Col* cols();
    static constexpr int kNumCols = 7;
    //  the text a row shows after a LISTEN ALL, matched to the bus by name
    static juce::String lockCodes (uint32_t locks);

private:
    MixMasterProcessor& proc;
    juce::TextButton edit[mixlink::kBuses];
    int editSlot[mixlink::kBuses];
};

//==============================================================================
class MmMeters  : public juce::Component, public juce::SettableTooltipClient
{
public:
    void paint (juce::Graphics&) override;
    float in = 0, out = 0, lufsM = -70, lufsS = -70;
};

//==============================================================================
class MmLamp  : public juce::Component, public juce::SettableTooltipClient
{
public:
    juce::String label;
    bool lit = false, warn = false;
    void paint (juce::Graphics&) override;
};

//==============================================================================
//  a horizontal gain-reduction meter (the glue, the limiter): 0 dB at the left,
//  the reduction lit to the right, a dB scale under it
class MmGrBar  : public juce::Component, public juce::SettableTooltipClient
{
public:
    juce::String title;
    juce::Colour colour { 0xffffa21f };
    float db = 0.0f, range = 12.0f;     // db <= 0
    bool on = false;
    juce::String valueText() const;
    void paint (juce::Graphics&) override;
};

//  a readout: its name, a big number, a line under it
class MmReadout  : public juce::Component, public juce::SettableTooltipClient
{
public:
    juce::String title, value, sub;
    juce::Colour colour { 0xffece8df };
    void paint (juce::Graphics&) override;
};

//  EXPORT CLEAN: a toggle with its own lamp, in its own colour
class MmCleanButton  : public juce::Button
{
public:
    MmCleanButton() : juce::Button ("EXPORT CLEAN") {}
    void paintButton (juce::Graphics&, bool over, bool down) override;
};

//==============================================================================
class MixMasterEditor  : public juce::AudioProcessorEditor,
                         private juce::Timer
{
public:
    explicit MixMasterEditor (MixMasterProcessor&);
    ~MixMasterEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    //  ---- for the snapshot harness ------------------------------------------------
    void refreshNow() { timerCallback(); repaint(); }
    juce::TextButton& listenAllButton() { return listenBtn; }
    juce::Label& noteLabel() { return note; }
    juce::Label& summaryLabel() { return summary; }
    juce::ComboBox& presetCombo() { return presetBox; }
    const MmLamp& roleLamp() const { return role; }
    juce::Viewport& listView() { return view; }
    MmBusRows& rows() { return busRows; }
    juce::Rectangle<int> listArea() const { return listR; }
    //  the title's space at the top left: from x 18 up to 8 px short of the role lamp (x 300)
    static constexpr int kTitleW = 274;
    juce::TextButton& loadButton() { return loadBtn; }
    juce::TextButton& saveButton() { return saveBtn; }
    juce::TextButton& undoButton() { return undoBtn; }
    //  MASTER mode: the Bus Strip panel shown for the bus being edited, or nullptr
    BusStripEditor* editingPanel() { return editPanel.get(); }
    //  what SAVE MIX / LOAD MIX do once the dialogs are answered (the harness calls
    //  them directly). doSave: false + the summary says why for an empty name, or
    //  for an existing file when overwrite is not confirmed.
    bool doSave (const juce::String& name, bool overwriteConfirmed);
    bool doLoad (const juce::File&);
    //  a report on the summary line (until the next LISTEN ALL); the full text
    void showReport (const juce::String& text, bool ok);
    juce::String summaryFull() const { return summaryText; }
    //  the summary line's own rule: up to two lines, ending in "..." if longer
    static juce::String fitTwoLines (const juce::Font&, const juce::String&, int width);
    //  painted text that did not fit its box, counted while painting; and all of it
    static int paintedTextMisfits();
    static void resetPaintedTextMisfits();
    static juce::StringArray paintedTextMisfitList();
    static juce::StringArray paintedTexts();

    //  ---- the pages: MIX (the buses, LISTEN ALL) and CHAIN (the master's own
    //  high-pass, EQ, glue and limiter) ------------------------------------------
    void showPage (bool chain);
    bool chainShown() const { return chainPage; }
    juce::TextButton& mixPageButton() { return pageMix; }
    juce::TextButton& chainPageButton() { return pageChain; }
    juce::Button& cleanButton() { return cleanBtn; }
    //  the control for a host parameter on the CHAIN page ("m_cthr", "lim", "ceil", ...)
    juce::Component* chainControl (const juce::String& paramId) const;
    //  a CHAIN section's rectangle: "HIGH-PASS", "EQ", "GLUE", "LIMITER"
    juce::Rectangle<int> chainSection (const juce::String& title) const;
    const MmGrBar& glueMeter() const { return glueBar; }
    const MmGrBar& limiterMeter() const { return limBar; }
    const MmReadout& truePeakReadout() const { return tpRead; }
    //  MASTER OUT's meters (OUT peak and loudness: what leaves the master)
    const MmMeters& outMeters() const { return meters; }
    //  what EXPORT CLEAN says on the summary line, and why LISTEN ALL is off
    static juce::String cleanBanner();
    static juce::String cleanListenReason();

private:
    void timerCallback() override;
    void updatePreset();
    void openEdit();                 // proc.editing() is set: show the Bus Strip panel
    void closeEdit();                // and back to the list
    void showLoadMenu();
    void askSave();

    MixMasterProcessor& proc;
    MmLook look;
    //  rebuilt when the Bus Strip panel closes: while it is shown, its own tooltip
    //  window shows its tips, and a second one here would show them twice
    std::unique_ptr<juce::TooltipWindow> tips;
    std::unique_ptr<BusStripEditor> editPanel;
    juce::TextButton loadBtn { "LOAD MIX" }, saveBtn { "SAVE MIX" }, undoBtn { "UNDO LISTEN ALL" };
    std::unique_ptr<juce::FileChooser> chooser;
    juce::String summaryText;
    juce::String fileReport;         // the last SAVE/LOAD/UNDO report, shown until the next LISTEN ALL
    juce::Colour fileReportColour;
    juce::uint32 fileReportAt = 0;   // when it was made (EXPORT CLEAN shows a fresh one for a while)
    juce::uint32 cleanOnAt = 0;      // when EXPORT CLEAN went on (an older report is not shown under it)
    bool wasClean = false;
    int reportPhase = -1;

    MmLamp role;
    juce::ComboBox presetBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> presetAttach;
    juce::Label note, passageLabel, summary;
    juce::Slider passage, outKnob;
    juce::Label outLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> passageAttach, outAttach;
    juce::TextButton balanceBtn { "BALANCE" }, listenBtn { "LISTEN ALL" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> balanceAttach;

    MmBusRows busRows;
    juce::Viewport view;
    MmMeters meters;
    juce::Rectangle<int> listR, rightR;
    int shownPreset = -1;

    //  ---- the CHAIN page and EXPORT CLEAN ------------------------------------------------
    struct ChainKnob
    {
        juce::Slider slider;
        juce::Label  label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
        juce::String id;
    };
    struct ChainSection { juce::String title; juce::Colour colour; juce::Rectangle<int> r; };
    ChainKnob& addChainKnob (const juce::String& paramId, const char* label, juce::Colour, const juce::String& tip);
    void addChainToggle (juce::TextButton&, const juce::String& paramId, juce::Colour, const juce::String& tip);
    ChainKnob* chainKnob (const juce::String& paramId) const;
    void placeKnob (const juce::String& paramId, int x, int y);
    void stepChoice (const juce::String& paramId, int count);
    float pv (const juce::String& paramId) const;
    bool chainBlockOn (const juce::String& title) const;
    void updateChain();
    void paintChain (juce::Graphics&);

    bool chainPage = false;
    juce::TextButton pageMix { "MIX" }, pageChain { "CHAIN" };
    MmCleanButton cleanBtn;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> cleanAttach;
    std::vector<std::unique_ptr<ChainKnob>> chainKnobs;
    std::map<juce::String, juce::Component*> chainCtl;
    std::vector<juce::Component*> chainComps;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> chainBtnAttach;
    juce::TextButton hpSlope, b1Type, b4Type;
    juce::TextButton eqIn { "IN" }, glueOn { "ON" }, glueAuto { "AUTO REL" }, limOn { "ON" };
    MmGrBar glueBar, limBar;
    MmReadout tpRead;
    std::vector<ChainSection> chainSecs;
    juce::Rectangle<int> flowR;
    float glueHold = 0.0f, limHold = 0.0f, tpHold = -200.0f;
    juce::String chainState;              // what was last drawn: repaint when it changes

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MixMasterEditor)
};
