#pragma once

// KLEM - the panel, in the machine-art look. Along the top how much it takes down (lamps, as on the hardware it follows);
// the knobs; the ratios, the colours and what the detector hears; to the right the curve with the sound's place on it.

#include "PluginProcessor.h"
#include "KlemLook.h"

class KlemEditor  : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit KlemEditor (KlemProcessor&);
    ~KlemEditor() override;

    static constexpr int kW = 900, kH = 482;
    void paint (juce::Graphics&) override;
    void resized() override;
    void tick() { timerCallback(); }                             // (the snapshot test)
    juce::StringArray misfits;                                   // painted text that did not fit its box (the test reads it)

private:
    using APVTS = juce::AudioProcessorValueTreeState;
    struct Knob { juce::Slider slider; juce::Label label; std::unique_ptr<APVTS::SliderAttachment> att; };
    struct Toggle { juce::TextButton button; std::unique_ptr<APVTS::ButtonAttachment> att; };

    void timerCallback() override;
    void addKnob (Knob&, const char* id, const char* name, juce::Colour, const char* tip);
    void addToggle (Toggle&, const char* id, const char* name, juce::Colour, const char* tip);
    void addButton (juce::TextButton&, const char* name, const char* tip, std::function<void()>);
    void text (juce::Graphics&, const juce::String&, juce::Rectangle<int>, juce::Justification, bool check = true);
    void drawLamps (juce::Graphics&);
    void drawCurve (juce::Graphics&);
    void drawLevel (juce::Graphics&, juce::Rectangle<int>, float db);
    void refresh();
    void say (const juce::String&);

    KlemProcessor& proc;
    KlemLook look;
    juce::TooltipWindow tips { this, 600 };
    juce::Rectangle<int> lampR, knobR, buttonR, sideR, graphR;

    Knob input, attack, release, output, mix;
    Toggle bypass, lowCut, lift, british, link;
    juce::TextButton ratios[8], colours[3], presets, match;

    float in = -100, out = -100, down = 0, downMost = 0;
    int mostFor = 0, sayFor = 0;
    juce::String said;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KlemEditor)
};
