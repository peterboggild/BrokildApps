#pragma once

// BUS STRIP - the panel. Native JUCE in the drum family's machine-art parts
// (DrumEQ's panel, re-cut for a bus), so it cannot fail to load and the
// snapshot harness renders the real thing.
//
//   the header         the name, the build id, the BUS row (only built buses
//                      can be picked), QUALITY
//   the bar            presets for this bus, LISTEN, KEEP BUS LEVEL, what
//                      LISTEN aims at
//   the EQ display     the curve the engine runs (from the same designs), the
//                      bus before (grey) and after (lit); drag a band's node,
//                      wheel for its width, double-click to flatten
//   the meters         in, compressor gain reduction, transient gain, out,
//                      and the output loudness (momentary, short-term)
//   the knobs          IN, FILTERS, EQ (named for THIS bus), COMPRESSOR,
//                      TRANSIENT, SATURATION, OUT; a block that is off is dimmed
//   the padlocks       one on each section LISTEN can touch, and LOCK ALL in
//                      the header: LISTEN (its own and the Mix Master's) leaves a
//                      locked part alone. A locked section still works and can
//                      be turned by hand, so it is NOT dimmed - the lock shows it.

#include <JuceHeader.h>

#include "PluginProcessor.h"
#include "Padlock.h"

#include <map>

//==============================================================================
//  a padlock you click: closed (amber) = locked; with an optional caption
class BsPadlock  : public juce::Button
{
public:
    BsPadlock() : juce::Button ("lock") {}
    juce::String caption;              // e.g. "LOCK ALL"; empty = the lock alone
    void paintButton (juce::Graphics&, bool over, bool down) override;
};

//  a small lamp with its name beside it (MIX MASTER)
class BsLamp  : public juce::Component, public juce::SettableTooltipClient
{
public:
    juce::String label;
    bool lit = false;
    juce::Colour litColour { 0xffffa21f };
    void paint (juce::Graphics&) override;
};

//==============================================================================
class BsLook  : public juce::LookAndFeel_V4
{
public:
    BsLook();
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
class BsEqDisplay  : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit BsEqDisplay (BusStripProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    void updateSpectra();           // from the engine's rings; the editor's timer calls it
    int  curvePixels() const { return lastCurvePixels; }
    juce::String note;                  // a line over the plot (the stand-in: no sound to show)
    bool out = false;                   // EXPORT CLEAN: the EQ and filters are out - dimmed, said so, not draggable
    //  the drawn curve, in dB, one value per point (for the harness)
    const std::vector<double>& curveDb() const { return lastCurveDb; }

private:
    juce::Rectangle<float> plot() const;
    float xOf (double hz) const;
    double hzOf (float x) const;
    float yOf (double db) const;
    double dbOf (float y) const;
    //  the nodes: 0..3 bands, 4 the high-pass, 5 the low-pass
    juce::Point<float> nodePos (int i, const bs::Params&) const;
    int hit (juce::Point<float>) const;
    void setParam (const char* id, float v);

    BusStripProcessor& proc;
    std::vector<float> preDb, postDb;
    int drag = -1, hover = -1;
    juce::String dragId[2];
    int lastCurvePixels = 0;
    std::vector<double> lastCurveDb;
};

//==============================================================================
class BsMeters  : public juce::Component, public juce::SettableTooltipClient
{
public:
    void paint (juce::Graphics&) override;
    float in = 0, out = 0;              // linear peaks (held)
    float gr = 0, trans = 0, ds = 0;    // dB
    float lufsM = -70, lufsS = -70;
    bool compOn = false, transOn = false, dsOn = false;
    bool noSignal = false;              // the Mix Master's stand-in: no audio, so dashes, no bars
    bool dsMode = false;                // a bus with a de-esser: its bar replaces TRANS
};

//==============================================================================
class BusStripEditor  : public juce::AudioProcessorEditor,
                        private juce::Timer,
                        private juce::AudioProcessorValueTreeState::Listener
{
public:
    explicit BusStripEditor (BusStripProcessor&);
    ~BusStripEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    //  ---- for the snapshot harness ------------------------------------------------
    void refreshNow() { timerCallback(); syncBus(); refreshPresetBox(); updateSwitches(); repaint(); }

    //  THE MIX MASTER'S STAND-IN (proc.isProxy()): set by the master, which shows
    //  this panel inside its own. When set, the LISTEN button becomes BACK TO THE
    //  MIX (the stand-in has no audio to listen to).
    std::function<void()> onBack;
    //  the title's space at the top left: from x 18 up to 8 px short of the BUS
    //  row's label (which starts at busButton (0).getX() - 40)
    static constexpr int kTitleW = 246;
    juce::TextButton& keepButton() { return keepBtn; }
    int  numKnobs() const { return (int) knobs.size(); }
    int  eqCurvePixels() const { return eq.curvePixels(); }
    const std::vector<double>& eqCurveDb() const { return eq.curveDb(); }
    //  the control that drives each parameter id (every parameter has one)
    juce::Component* controlFor (const juce::String& id) const;
    juce::Rectangle<int> sectionRect (const juce::String& title) const;
    juce::TextButton& busButton (int b) { return busBtn[b]; }
    juce::TextButton& listenButton() { return listenBtn; }
    juce::Label& status() { return statusLabel; }
    juce::ComboBox& presetCombo() { return presetBox; }
    //  a section the current bus has (false: TRANSIENT on a bus with no shaper, ...)
    bool sectionAvailable (const juce::String& title) const { return blockAvailable (title); }
    //  a section on the panel for this bus (DE-ESSER takes TRANSIENT + SATURATION's place on a bus with one)
    bool sectionShown (const juce::String& title) const { return blockShown (title); }
    //  the padlocks: one per lockable section (kLockTitles / kLockBits), and LOCK ALL
    static constexpr int kNumLocks = 7;
    static const char* lockTitle (int i);
    static uint32_t lockBit (int i);
    BsPadlock& lockButton (int i) { return lockBtn[i]; }
    BsPadlock& lockAllButton() { return lockAll; }
    const BsLamp& masterLamp() const { return mmLamp; }
    //  EXPORT CLEAN (the master's switch): the CLEAN lamp, and the status line's text for it
    const BsLamp& cleanLampView() const { return cleanLamp; }
    static juce::String cleanText (int cleanLevel, float trimDb);
    //  painted text that did not fit its box, counted while painting; and every
    //  string painted since the last reset (so the harness can read painted labels)
    static int paintedTextMisfits();
    static void resetPaintedTextMisfits();
    static juce::StringArray paintedTextMisfitList();
    static juce::StringArray paintedTexts();

private:
    void timerCallback() override;
    void parameterChanged (const juce::String&, float) override;

    struct Knob
    {
        juce::Slider slider;
        juce::Label  label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
        std::unique_ptr<juce::ParameterAttachment> rangeAttach;       // the band frequencies
        juce::String id;
    };
    struct Section { juce::String title; juce::Colour colour; juce::Rectangle<int> r; bool on; bool avail; bool shown; };

    Knob& addKnob (const char* id, const char* label, juce::Colour c, bool bipolar = false, bool slim = false);
    Knob* knobFor (const juce::String& id) const;
    juce::TextButton& addToggle (juce::TextButton& b, const char* id, juce::Colour c, const juce::String& tip);
    void tip (const char* id, const juce::String& text);

    void syncBus();                 // band names, ranges and presets follow the bus
    void updateSwitches();          // slope and shape captions, dimmed sections
    void updateListen();            // the LISTEN button and the status line
    void refreshPresetBox();
    void stepPreset (int delta);
    void savePreset();
    void cycleSlope (const char* id);
    void toggleType (const char* id);
    void setChoice (const char* id, int v);
    void setStatus (const juce::String& s, juce::Colour c);
    bool blockOn (const juce::String& sectionTitle) const;
    bool blockAvailable (const juce::String& sectionTitle) const;
    bool blockShown (const juce::String& sectionTitle) const;

    BusStripProcessor& proc;
    BsLook look;
    juce::TooltipWindow tips { this, 600 };

    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<Section> sections;
    std::map<juce::String, juce::Component*> ctl;

    juce::TextButton busBtn[bs::kNumBuses];
    juce::TextButton qNormal { "NORMAL" }, qHigh { "HIGH" };
    juce::TextButton eqBtn { "IN" }, compBtn { "ON" }, autoBtn { "AUTO REL" }, transBtn { "ON" }, satBtn { "ON" }, dsBtn { "ON" };
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> btnAttach;
    juce::TextButton hpSlope, lpSlope, b1Type, b4Type;

    juce::ComboBox presetBox;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" }, savePresetBtn { "SAVE" };
    juce::TextButton listenBtn { "LISTEN" }, keepBtn { "KEEP BUS LEVEL" };
    juce::Label aimLabel, statusLabel;
    std::unique_ptr<juce::FileChooser> chooser;

    BsPadlock lockBtn[kNumLocks], lockAll;
    BsLamp mmLamp, cleanLamp;
    int shownClean = -1;            // EXPORT CLEAN and its level, as last drawn
    uint32_t shownLocks = 0xFFFFFFFFu;
    void syncLocks();

    BsEqDisplay eq;
    BsMeters meters;

    int shownBus = -1;
    juce::String shownPreset;
    std::atomic<bool> paramsMoved { true };
    juce::uint32 statusUntil = 0;
    juce::String tempStatus;
    juce::Colour tempColour;
    //  a LISTEN report describes the bus it was made on: shown only there
    juce::String reportSeen;
    int reportBus = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BusStripEditor)
};
