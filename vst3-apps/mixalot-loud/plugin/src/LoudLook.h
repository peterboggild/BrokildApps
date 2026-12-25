#pragma once

// MIXALOT: LOUD - the look: the machine-art parts as Mix Master uses them, so the suite reads as one machine.

#include <JuceHeader.h>
#include "MachineArt.h"

namespace loud
{
    const juce::Colour kBack   { 0xff0d0e10 }, kPanel2 { 0xff1f2227 }, kInk { 0xffece8df }, kDim { 0xff858c98 }, kFaint { 0xff2c3037 };
    const juce::Colour kHot    { 0xffff5f4a };      // LOUD's own colour: the limiter's red in the other panels
    const juce::Colour kRef    { 0xffffa21f }, kSrc { 0xff4aa8ff }, kGood { 0xff3fd6a6 };
    inline juce::Font mono (float h)    { return machineart::mono (h); }
    inline juce::Font stencil (float h) { return machineart::stencil (h); }
}

class LoudLook  : public juce::LookAndFeel_V4
{
public:
    LoudLook();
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


