#pragma once

// LEGION — how the panel looks. The inside of a dark machine: plates, pipes and
// hoses with sick green light in the gaps, and four alcoves, one per voice.
//
// Every part is drawn here in code and can be replaced by a picture: a file
// named as in assets/legion-decals/BRIEF.md, put in plugin/assets/decals, takes
// the drawn part's place. The panel is complete with none of them.

#include <JuceHeader.h>

namespace hull
{
    const juce::Colour kBlack  { 0xff0a0d0c };
    const juce::Colour kPlate  { 0xff1a1f1d };
    const juce::Colour kGun    { 0xff252b29 };
    const juce::Colour kSteel  { 0xff59625e };
    const juce::Colour kGreen  { 0xff58ff7a };
    const juce::Colour kDeep   { 0xff0f5a2a };
    const juce::Colour kLaser  { 0xffff2b2b };
    const juce::Colour kInk    { 0xffdfe9e3 };
    const juce::Colour kDim    { 0xff96a49c };

    juce::Font font (float size, bool bold = false);

    //  a delivered picture part, or an invalid image when there is none
    juce::Image decal (const juce::String& name);

    //  the machine wall, built once for a size and then only copied
    juce::Image wall (int w, int h);

    //  a recessed cover plate with cut-off corners, bolts and a rim
    void plate (juce::Graphics&, juce::Rectangle<float>, bool lit = false);
    //  an alcove: hoses round a recessed panel; the gaps glow when lit
    void alcove (juce::Graphics&, juce::Rectangle<float>, bool lit, int seed);
    //  a round lamp or button lens
    void lens (juce::Graphics&, juce::Rectangle<float>, juce::Colour, bool lit, bool over = false);
    void led (juce::Graphics&, juce::Rectangle<float>, juce::Colour, bool lit);
    //  the name, cut out of plate with the light behind it
    void wordmark (juce::Graphics&, juce::Rectangle<float>);

    juce::Image icon (int size);

    juce::Path cutCorners (juce::Rectangle<float>, float cut);

    class Look : public juce::LookAndFeel_V4
    {
    public:
        Look();
        void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
        juce::Slider::SliderLayout getSliderLayout (juce::Slider&) override;
        juce::Label* createSliderTextBox (juce::Slider&) override;
        void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
        void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
        void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool, bool) override;
        void drawTooltip (juce::Graphics&, const juce::String&, int, int) override;
        juce::Rectangle<int> getTooltipBounds (const juce::String&, juce::Point<int>, juce::Rectangle<int>) override;
    };
}
