#pragma once

#include <JuceHeader.h>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>

/*  SOUND: the choice of the factory sound as a parameter of the host's, for its automation (Angst, Syre; Pocket
    Dimension has the same idea in its own code, where two engines take turns anyway).

    The audio thread changes over by itself, in the block where the host moves SOUND, so a file is the same every time it
    is made and no message thread is needed: the engine is swapped for a second one that starts clean with the new
    sound's values, and the sound before rings out in the other.  The first new note ends the keys still held there, as
    these instruments play one note at a time.  The new values count until something else moves that parameter; the
    message thread then writes them into the parameters (`sync` in the processor).  Whatever belongs to the player
    (volume, MORPH, ...) is not touched, and neither is the rack.

    Engine needs: reset(), process (L, R, n), letGo() - every key and the pedal up, and nothing else.                    */
template <class Engine, int N>
struct SoundChoice
{
    std::vector<std::array<float, N>> ready;        // the sounds, as the parameters can hold them; written once, before anything plays
    std::array<bool, N> players {};                 // the player's own: no sound changes these

    std::atomic<float>* param = nullptr;            // 0 no factory sound, then 1 ... n
    std::atomic<int> want { 0 };                    // message thread: what SOUND is once the change it is writing is taken over
    std::atomic<int> count { 0 }, index { 0 };      // the audio thread's changes: how many, and to which
    int done = 0;                                   // message thread: how many of them it has followed
    int seen = 0;                                   // audio thread: the value it acted on last
    std::atomic<float> at[N], given[N];             // where the parameter stood at the change, and what the sound gives it
    juce::SpinLock lock;                            // while the one changes and the other follows

    Engine* other = nullptr;                        // the sound before, ringing out
    bool on = false, clean = true, newNote = false, ceiling = false;             // ceiling: the soft one Syre puts behind a level above 0 dB
    float level = 1.f; int quiet = 0;
    juce::AudioBuffer<float> under, ghost; int ghostAt = 0, ghostLen = 0;       // the last 8 ms of one that had to go at once

    SoundChoice() { forget(); }

    int  now() const { return param != nullptr ? (int) std::lround (param->load()) : 0; }
    void forget() { for (auto& q : at) q.store (NAN); }

    void prepare (double rate, int maxBlock, Engine* second)
    {
        other = second;
        under.setSize (2, maxBlock); ghost.setSize (2, (int) (rate * 0.008) + 1);
        ghostAt = ghostLen = 0; on = false; clean = true; seen = want.load(); forget();
    }

    //  a change of sound from the message thread was just taken over, in silence
    void taken() { seen = want.load(); forget(); stop(); ghostAt = ghostLen = 0; }
    void stop()  { if (on) { other->reset(); clean = true; on = false; } }

    //  the value that counts: the sound's, until somebody moves that parameter
    float value (int i, float r)
    {
        const float a = at[i].load (std::memory_order_relaxed);
        if (std::isnan (a)) return r;
        if (juce::exactlyEqual (a, r)) return given[i].load (std::memory_order_relaxed);
        at[i].store (NAN, std::memory_order_relaxed);
        return r;
    }

    //  audio thread: to another sound.  The engine that plays afterwards is a clean one; the caller gives it its values
    Engine* change (Engine* playing, int to, const std::vector<std::atomic<float>*>& raw, float levelNow)
    {
        if (on)                                     // one still rings from the change before: its last 8 ms are worked out now
        {
            const int len = ghost.getNumSamples();
            ghost.clear(); other->process (ghost.getWritePointer (0), ghost.getWritePointer (1), len);
            for (int c = 0; c < 2; ++c) for (int i = 0; i < len; ++i) { const float x = 1.f - (float) i / (float) len; ghost.setSample (c, i, loud (ghost.getSample (c, i)) * x * x * (3.f - 2.f * x)); }
            ghostAt = 0; ghostLen = len; clean = false;
        }
        if (! clean) other->reset();
        std::swap (playing, other);
        on = true; clean = false; newNote = true; level = levelNow; quiet = 0;
        for (int i = 0; i < N; ++i) { given[i].store (ready[(size_t) to][(size_t) i]); at[i].store (players[(size_t) i] ? NAN : raw[(size_t) i]->load()); }
        index = to; ++count;
        return playing;
    }

    //  audio thread, while the block is worked out: the old sound from sample `from` to `until` (into `under`, added by `add`)
    void begin (int n) { if (on) { if (under.getNumSamples() < n) under.setSize (2, n); under.clear (0, n); } }
    void render (int from, int until) { if (on && until > from) other->process (under.getWritePointer (0) + from, under.getWritePointer (1) + from, until - from); }
    void noteOn()
    {
        if (! on || ! newNote) return;
        newNote = false; other->letGo();
    }
    float loud (float x) const
    {
        x *= level; const float a = std::abs (x);
        return ceiling && level > 1.f && a > 0.85f ? (x < 0 ? -1.f : 1.f) * (0.85f + 0.15f * std::tanh ((a - 0.85f) / 0.15f)) : x;
    }
    void add (float* L, float* R, int n, double rate, double quietSeconds)
    {
        for (int i = 0; ghostAt < ghostLen && i < n; ++i, ++ghostAt) { L[i] += ghost.getSample (0, ghostAt); R[i] += ghost.getSample (1, ghostAt); }
        if (! on) return;
        float pk = 0; const float *a = under.getReadPointer (0), *b = under.getReadPointer (1);
        for (int i = 0; i < n; ++i) { const float l = loud (a[i]), r = loud (b[i]); L[i] += l; R[i] += r; pk = juce::jmax (pk, std::abs (l), std::abs (r)); }
        quiet = pk < 1.0e-5f ? quiet + n : 0;
        if ((double) quiet > quietSeconds * rate || ! std::isfinite (pk)) stop();
    }
};
