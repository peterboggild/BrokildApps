#pragma once

// MIXALOT: LOUD - the panel, in the suite's machine-art look. Left: MATCH EQ (the reference's colour). Middle: the
// MAXIMISER. Right: what goes in and what comes out.

#include "PluginProcessor.h"
#include "LoudLook.h"

class LoudEditor  : public juce::AudioProcessorEditor, private juce::Timer, public juce::FileDragAndDropTarget
{
public:
    explicit LoudEditor (LoudProcessor&);
    ~LoudEditor() override;

    static constexpr int kW = 1040, kH = 560;
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;
    bool isInterestedInFileDrag (const juce::StringArray&) override;
    void fileDragEnter (const juce::StringArray&, int, int) override { dropping = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { dropping = false; repaint(); }
    void filesDropped (const juce::StringArray&, int, int) override;

    void tick() { timerCallback(); }                             // (the snapshot test)
    juce::StringArray misfits;                                   // painted text that did not fit its box (the test reads it)

private:
    using APVTS = juce::AudioProcessorValueTreeState;
    struct Knob
    {
        juce::Slider slider; juce::Label label;
        std::unique_ptr<APVTS::SliderAttachment> att;
    };
    struct Toggle { juce::TextButton button; std::unique_ptr<APVTS::ButtonAttachment> att; };

    void timerCallback() override;
    void addKnob (Knob&, const char* id, const char* name, juce::Colour, const char* tip);
    void addToggle (Toggle&, const char* id, const char* name, juce::Colour, const char* tip);
    void addButton (juce::TextButton&, const char* name, const char* tip, std::function<void()>);
    void text (juce::Graphics&, const juce::String&, juce::Rectangle<int>, juce::Justification, bool check = true);
    void drawGraph (juce::Graphics&);
    void drawMeter (juce::Graphics&, juce::Rectangle<int>, float db, juce::Colour);
    void refresh();
    void say (const juce::String&);
    static bool readable (const juce::String& path);

    LoudProcessor& proc;
    LoudLook look;
    juce::TooltipWindow tips { this, 600 };
    juce::Rectangle<int> eqR, maxR, outR, graphR, refR, srcR;

    Toggle eqOn, linear, maxOn, bypass;
    Knob amount, smooth, boost, cut, gain, ceiling, speed;
    juce::TextButton learnSide, openFile, clearRef, learnSrc, clearSrc, asLoud, again, presets, chars[3];

    std::vector<float> curve, refDraw, srcDraw;
    LoudProcessor::Meters m;
    float grHeld = 0, inHeld = -100, outHeld = -100;
    int seenRev = -1, sayFor = 0, frames = 0;
    double seenSmooth = -1;
    juce::String said;
    bool dropping = false, wasReading = false;
    std::unique_ptr<juce::FileChooser> chooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LoudEditor)
};
