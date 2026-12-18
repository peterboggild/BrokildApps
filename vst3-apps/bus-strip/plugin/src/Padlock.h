#pragma once

// MIXALOT - the padlock, drawn. One drawing for both panels (the Bus Strip's
// section locks, the Mix Master's bus list), so a lock looks the same wherever
// it is shown. Closed = locked (lit), open = unlocked (dim: the shackle lifted,
// one leg out of the body).

#include <JuceHeader.h>

namespace mixalot
{
    inline void drawPadlock (juce::Graphics& g, juce::Rectangle<float> area, bool locked,
                             juce::Colour lit, juce::Colour dim)
    {
        //  a lock is 4 wide to 5 high
        const float h = juce::jmin (area.getHeight(), area.getWidth() * 1.25f);
        const float w = h * 0.8f;
        const auto b = juce::Rectangle<float> (w, h).withCentre (area.getCentre());
        const auto body = b.withTrimmedTop (h * 0.52f);
        const float stroke = juce::jmax (1.4f, w * 0.15f);
        const float sx0 = body.getX() + w * 0.2f, sx1 = body.getRight() - w * 0.2f;
        const float rad = (sx1 - sx0) * 0.5f, cx = (sx0 + sx1) * 0.5f;
        //  the shackle: an arch whose legs go down into the body. Open, the arch
        //  is pulled up out of the body and the left leg stops short of it
        const float room = h * 0.17f;                                // headroom for the open arch
        const float lift = locked ? 0.0f : room;
        const float cy = b.getY() + stroke * 0.5f + rad + room;      // the arch's centre, closed
        const float arch = cy - lift;
        const float legR = body.getY() + 1.0f;                       // the right leg always enters the body
        const float legL = locked ? body.getY() + 1.0f : arch + rad * 0.15f;
        juce::Path sh;
        sh.startNewSubPath (sx0, legL);
        sh.lineTo (sx0, arch);
        sh.addCentredArc (cx, arch, rad, rad, 0.0f, -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi);
        sh.lineTo (sx1, legR);
        const auto c = locked ? lit : dim;
        g.setColour (c);
        g.strokePath (sh, juce::PathStrokeType (stroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        if (locked) g.fillRoundedRectangle (body, 1.8f);
        else
        {
            g.setColour (juce::Colour (0xff15171a));
            g.fillRoundedRectangle (body, 1.8f);
            g.setColour (dim);
            g.drawRoundedRectangle (body.reduced (0.6f), 1.8f, 1.2f);
        }
        //  the keyhole
        g.setColour (locked ? juce::Colour (0xff1a1205) : dim);
        const float kr = juce::jmax (1.0f, body.getHeight() * 0.14f);
        g.fillEllipse (juce::Rectangle<float> (kr * 2.0f, kr * 2.0f).withCentre ({ body.getCentreX(), body.getCentreY() - kr * 0.4f }));
        g.fillRect (juce::Rectangle<float> (kr * 0.9f, body.getHeight() * 0.26f).withCentre ({ body.getCentreX(), body.getCentreY() + kr * 0.9f }));
    }
}
