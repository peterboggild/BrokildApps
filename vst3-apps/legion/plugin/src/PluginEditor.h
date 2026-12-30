#pragma once

// LEGION — the panel. One singer on the visor, four alcoves with a voice in
// each, and the controls they share underneath. How things look is in Hull.*;
// this file decides what is there and where. Everything is built from the same
// tables the parameters are declared in (Params.h).

#include <JuceHeader.h>

#include "BwfxPanel.h"
#include "Hull.h"
#include "PluginProcessor.h"
#include "TakeStrip.h"

class LegionEditor  : public juce::AudioProcessorEditor,
                      public juce::FileDragAndDropTarget,
                      private juce::Timer
{
public:
    explicit LegionEditor (LegionProcessor&);
    ~LegionEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    //  the standalone takes a take: dropped on the window, or played with the space bar
    bool isInterestedInFileDrag (const juce::StringArray& f) override { return strip != nullptr && f.size() == 1; }
    void filesDropped (const juce::StringArray& f, int, int) override { if (strip != nullptr) strip->open (juce::File (f[0])); }
    bool keyPressed (const juce::KeyPress&) override;

    //  what the timer does; public so the snapshot test can do it without one
    void refresh();

private:
    void timerCallback() override { refresh(); }

    using SliderAttach = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttach = juce::AudioProcessorValueTreeState::ButtonAttachment;

    struct Knob
    {
        juce::Slider slider;
        juce::Label  label;
        std::unique_ptr<SliderAttach> attach;
    };

    //  a choice parameter as a row of keys
    struct Keys : public juce::Component
    {
        Keys (juce::RangedAudioParameter&, const juce::StringArray& tips);
        void resized() override;
        std::vector<std::unique_ptr<juce::TextButton>> keys;
        std::unique_ptr<juce::ParameterAttachment> attach;
    };

    struct Visor : public juce::Component
    {
        explicit Visor (LegionProcessor& p) : proc (p) { setInterceptsMouseClicks (false, false); }
        void paint (juce::Graphics&) override;
        void push();
        LegionProcessor& proc;
        static constexpr int kPoints = 240;
        float f0[kPoints] {};
        int   at = 0;
    };

    Knob& addKnob (const juce::String& paramId, const juce::String& text, const juce::String& tip,
                   std::vector<std::unique_ptr<Knob>>& into);
    float value (const juce::String& id) const { return proc.apvts.getRawParameterValue (id)->load(); }
    //  the frequency a voice sings when the lead sings hz
    static float voiceHz (LegionProcessor&, int v, float hz);
    void layKnob (Knob&, juce::Rectangle<int>);

    LegionProcessor& proc;
    hull::Look look;
    juce::TooltipWindow tips { this, 600 };

    juce::Label latencyLabel, buildLabel;
    std::unique_ptr<Keys> detail, rackPos;
    Visor visor;

    std::vector<std::unique_ptr<Knob>> sharedKnobs, levKnobs;

    struct Voice
    {
        juce::ToggleButton on;
        juce::TextButton mute { "M" }, solo { "S" };
        std::unique_ptr<ButtonAttach> onAttach, muteAttach, soloAttach;
        std::vector<std::unique_ptr<Knob>> knobs;
        juce::Rectangle<int> frame, sings;
        bool lit = false, heard = false;    // switched on; and not muted or shut out by a solo
        juce::String note;
    };
    Voice voices[legion::kVoices];

    juce::ToggleButton levOn { "LEVELLER" };
    std::unique_ptr<ButtonAttach> levOnAttach;
    juce::Rectangle<int> sharedPlate, levPlate, levMeter, lowLamp;
    float levShown = 0.0f;
    bool  lowShown = false, levLit = false;

    /*  The rack is the STANDARD BWFX panel: the FX chain on the left in its
        own order with UP/DN, SPECTRA on the right, presets, rack mix and the
        five macros along the foot -- the same shape as BrokildWorldFX's
        ui/bwfx-rack.js, which is what every WebView synth in the fleet shows. */
    juce::TextButton rackButton { "BWFX" };
    std::unique_ptr<BwfxPanel> overlay;
    std::unique_ptr<TakeStrip> strip;       // the standalone only

    juce::Image back;       // wall, plates and alcoves, redrawn when a light changes

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LegionEditor)
};
