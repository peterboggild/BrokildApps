#pragma once

// RITE OF PASSAGE 2 — the simple one (owner, Tidespor input log entry 525, 2026-12-10).
//
//   1. the host's loop is the transition (in Tidespor: select a range, press L)
//   2. the plugin shows the same bars
//   3. each effect is on or off, with its own range of beats inside the transition
//   4. each effect has a START state and an END state (one set of controls, a START/END switch);
//      across its range the effect travels from the one to the other
//   5. FADE IN (dry -> wet over the first beat) and FADE OUT (wet -> dry over the last beat)
//
// Outside the transition the plugin is bit-transparent: what comes in goes out, untouched.
//
// The effects are the eighteen of Rite of Passage, used as they are (../../rite-of-passage/plugin/engine):
// one engine, two ways to drive it. Plain C++17, JUCE-free, so the bench builds anywhere.

#include <array>
#include <atomic>
#include <memory>
#include <vector>

#include "rop_effect.h"

namespace rite2
{

using rop::kMaxParams;
constexpr int kSub = rop::kSubBlock;          // control rate: parameters are resolved every 32 samples

// The order of the rows, and of the chain: tone first, then time, then space, the riser last (it adds, it does not process).
constexpr int kNumFx = 18;
extern const char* const kFxIds[kNumFx];

/*  One effect's part in the transition. Written by the panel (message thread), read by the audio thread between
    sub-blocks: plain values, the same practice as Rite of Passage's slots (a torn float is one sub-block of a value
    half-way between two of the user's own settings, never anything else). */
struct Fx
{
    bool  on = false;
    double from = 0.0, to = 0.0;              // beats (quarter notes) from the transition's start; to <= from = all of it
    float A[kMaxParams] {};                   // the START state
    float B[kMaxParams] {};                   // the END state
};

/*  The transition: the host's loop when it was taken. Bars are numbered from the song's start in the time signature
    the host gave at that moment (VST3 carries no bar number, only where the last bar began). */
struct Interval
{
    double start = 0.0, end = 0.0;            // quarter notes
    int num = 4, den = 4;
    double barPhase = 0.0;                    // where bar lines fall: barPhase + k * barLen
    bool valid() const { return end > start + 1.0e-6; }
    double unit() const { return 4.0 / den; }            // one beat, in quarter notes
    double barLen() const { return num * unit(); }
    double barAt (double q) const;                       // 1-based bar number (fractional) at q
};

enum class FadeLen : int { Beat = 0, Bar, Half, All };

class Engine
{
public:
    Engine();
    ~Engine();

    void prepare (double sampleRate, int maxBlock);      // message thread; makes the eighteen once
    void reset();                                        // audio thread safe

    // ---- the host (audio thread, once per block, before process) ------------------------------
    void setTransport (bool haveClock, double ppq, double bpm, bool playing);
    /*  The host's loop (and the time signature and last bar start at the playhead). While FOLLOW is on, a loop that
        differs from the transition becomes the transition. Returns true when it did. */
    bool offerLoop (double start, double end, int num, int den, double lastBarStart, bool haveBar);

    void process (float* L, float* R, int n);

    // ---- the model ------------------------------------------------------------------------------
    std::atomic<bool> follow { true }, fadeIn { true }, fadeOut { true };
    std::atomic<int>  fadeLen { (int) FadeLen::Beat };
    std::array<Fx, kNumFx> fx;

    Interval interval() const;
    void setInterval (const Interval& iv);               // any thread

    const rop::EffectDesc& desc (int i) const;           // the effect in row i
    void setDefaults (int i);                            // both states to the effect's own defaults
    double fxFrom (int i) const;                         // the range, clamped to the transition (beats from its start)
    double fxTo (int i) const;

    // what the bench and the panel read
    void resolve (int i, double rel, float* out) const;  // row i's parameters at `rel` beats into the transition
    float wetTarget (double q) const;                    // the dry/wet at song position q (0 outside the transition)
    double playhead() const { return lastPpq.load (std::memory_order_relaxed); }
    bool clock() const { return haveClockSeen.load (std::memory_order_relaxed); }
    bool active (int i) const { return gates[(size_t) i].v > 1.0e-4f; }

private:
    void runSub (float* L, float* R, int n, double q0);

    double sr = 48000.0;
    int maxBlock = 512;
    bool prepared = false;
    std::array<std::unique_ptr<rop::Effect>, kNumFx> fxs;
    std::array<int, kNumFx> types {};

    // the transition, written from either thread
    std::atomic<double> ivStart { 0.0 }, ivEnd { 0.0 }, ivPhase { 0.0 };
    std::atomic<int> ivNum { 4 }, ivDen { 4 };

    // transport
    bool haveClock = false, playing = false;
    double ppq = 0.0, pps = 0.0, bpm = 120.0;
    std::atomic<double> lastPpq { -1.0 };
    std::atomic<bool> haveClockSeen { false };

    // per effect: the gate into the chain (smoothed), whether it is armed, the stepped values it holds
    std::array<rop::Smooth, kNumFx> gates;
    std::array<bool, kNumFx> armed {};
    std::array<std::array<float, kMaxParams>, kNumFx> held {};
    std::array<bool, kNumFx> heldValid {};
    std::array<double, kNumFx> heldBeat {};

    rop::Smooth wet;                                     // the global dry/wet, smoothed (3 ms)
    std::vector<float> dryL, dryR, tL, tR;
};

} // namespace rite2
