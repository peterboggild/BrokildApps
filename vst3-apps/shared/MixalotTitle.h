#pragma once

// MIXALOT - the panel title on the Mixalot builds: "MIXALOT:" small and quiet,
// then the plug-in's word (DRUM / BUS / MASTER) big in the panel's colour, on
// one baseline. Sized by MEASURING: the word starts at the house title size
// (32) and steps down until prefix + gap + word fit the space the panel gives
// the title (up to the next thing in the header). One function lays it out,
// so the panel draws and the snapshot harness checks the same numbers.
//
// The first-name builds (MIXALOT_BRAND 0) do not use this: they draw their
// title exactly as they always did.

#include <JuceHeader.h>
#include "MachineArt.h"

namespace mixalot
{
    struct TitleLayout
    {
        float bigSize = 32.0f, smallSize = 16.0f;
        float prefixW = 0.0f, gap = 0.0f, wordW = 0.0f;
        float total() const { return prefixW + gap + wordW; }
    };

    inline TitleLayout titleLayout (const juce::String& prefix, const juce::String& word, float width)
    {
        TitleLayout t;
        for (float big = 32.0f; big >= 18.0f; big -= 1.0f)
        {
            t.bigSize = big;
            t.smallSize = std::round (big * 0.5f);
            t.prefixW = prefix.isEmpty() ? 0.0f : juce::GlyphArrangement::getStringWidth (machineart::stencil (t.smallSize), prefix);
            t.gap = prefix.isEmpty() ? 0.0f : std::round (big * 0.22f);
            t.wordW = juce::GlyphArrangement::getStringWidth (machineart::stencil (big), word);
            if (t.total() <= width) break;
        }
        return t;
    }

    //  area: the title's box (its left edge, its height for the baseline, its
    //  width as the limit). Returns the layout it drew.
    inline TitleLayout drawTitle (juce::Graphics& g, juce::Rectangle<int> area, const juce::String& prefix,
                                  const juce::String& word, juce::Colour wordColour, juce::Colour prefixColour)
    {
        const auto t = titleLayout (prefix, word, (float) area.getWidth());
        const auto big = machineart::stencil (t.bigSize), small = machineart::stencil (t.smallSize);
        //  the baseline a 32-point title centred in the box has, so the word sits
        //  where the first-name title sits
        const auto ref = machineart::stencil (32.0f);
        const float baseline = (float) area.getY() + ((float) area.getHeight() - ref.getHeight()) * 0.5f + ref.getAscent();
        float x = (float) area.getX();
        if (prefix.isNotEmpty())
        {
            g.setFont (small);
            g.setColour (prefixColour);
            g.drawSingleLineText (prefix, juce::roundToInt (x), juce::roundToInt (baseline));
            x += t.prefixW + t.gap;
        }
        g.setFont (big);
        g.setColour (wordColour);
        g.drawSingleLineText (word, juce::roundToInt (x), juce::roundToInt (baseline));
        return t;
    }
}
