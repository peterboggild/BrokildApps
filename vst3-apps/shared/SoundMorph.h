#pragma once
/*  MORPH in the Brokild synths: one control, 0 to 100 %, between the sound that is loaded and a second one.

    What is common to them: where a choice changes over on the way, and the shared effects rack's part of it.  Each synth
    does its own knobs (they glide on their own scale, so a frequency goes evenly in octaves) in processBlock.        */
#include <juce_audio_processors/juce_audio_processors.h>
#include "bwfx.h"

namespace soundmorph {

//  A choice cannot glide: it changes over at a place of its own between 15 and 85 %, always the same one
inline float turnAt (const char* id)
{
    juce::uint32 h = 2166136261u;
    for (; *id; ++id) h = (h ^ (juce::uint8) *id) * 16777619u;
    return 0.15f + 0.7f * (float) ((h >> 7) % 1000u) / 999.f;
}

//  The rack.  Its own settings are kept aside while it is on the way to another sound's, so that what is saved, shown and
//  edited is always the loaded sound's rack.  Message thread; while the host renders offline, the sound's thread.
class RackMorph
{
public:
    explicit RackMorph (bwfx::Rack& r) : rack (r) {}

    juce::String own() const               { const juce::ScopedLock l (lock); return on ? kept : juce::String (rack.toJson()); }
    void setOwn (const juce::String& json) { const juce::ScopedLock l (lock); on = false; at = -1.f; rack.fromJson (json.toStdString()); }
    void setTarget (const juce::String& json)
    {
        const juce::ScopedLock l (lock);
        target = json; targetWorks = works (json); at = -1.f;
    }
    //  how far the morph is, from time to time; nothing at all happens while neither sound uses the rack
    void tick (float t)
    {
        const juce::ScopedLock l (lock);
        if (std::abs (t - at) < 1.0e-4f) return;
        at = t;
        if (t <= 0.f) { back(); return; }
        if (! on)
        {
            kept = juce::String (rack.toJson());
            if (! targetWorks && ! works (kept)) return;
            on = true;
        }
        rack.applyMorph (kept.toStdString(), target.toStdString(), juce::jlimit (0.f, 1.f, t));
    }
    //  something is done to the rack by hand: to the loaded sound's own, then on to where the morph is
    template <typename F> void edit (F&& f)
    {
        const juce::ScopedLock l (lock);
        const float t = at;
        back(); f(); at = -1.f;
        if (t > 0.f) tick (t);
    }

private:
    void back() { if (on) { on = false; rack.fromJson (kept.toStdString()); } }
    static bool works (const juce::String& json)
    {
        if (json.isEmpty()) return false;
        bwfx::Rack r; r.fromJson (json.toStdString());
        for (int i = 0; i < bwfx::numModuleTypes(); ++i) if (r.getEnabled (i)) return true;
        for (int i = 0; i < bwfx::numCharacters(); ++i) if (r.getCharArmed (i)) return true;
        return false;
    }
    bwfx::Rack& rack;
    juce::CriticalSection lock;
    juce::String kept, target;
    bool on = false, targetWorks = false;
    float at = -1.f;
};

} // namespace soundmorph
