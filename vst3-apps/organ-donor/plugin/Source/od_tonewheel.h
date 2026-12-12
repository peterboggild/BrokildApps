#pragma once
/*  ORGAN DONOR - TONEWHEEL: the Hammond B-3 / C-3 tone generator, contacts, busbars, drawbars and percussion.
    Design: BrokildApps/ORGAN-DONOR-DESIGN.md section 3.

    What is modelled, each the way the instrument makes it:
      * 91 WHEELS on one shaft, always turning, frequencies from the real gearing (20 Hz motor x gear ratio x teeth),
        so the temperament is the Hammond's own, slightly off 12-TET. The lowest octave's wheels carry a 3rd harmonic
        (their tooth shape), every wheel a trace of 2nd; output taper by wheel (the resistor tapering).
      * Each KEY has nine CONTACTS, one per busbar (footage). A contact closing connects a wheel that is already
        turning, at whatever phase it happens to be: the click is that discontinuity. Contacts close a few ms apart
        (faster when the key is hit harder) and BOUNCE (make-break-make within a fraction of a millisecond) - CLICK
        sets how much. Releasing opens them the same way.
      * BUSBARS: nine per manual; a wheel reached twice on one busbar (foldback) is not counted twice (contacts in
        parallel). DRAWBARS scale the busbars, 0..8, about 3 dB a step. FOLDBACK at both ends of the wheel range.
      * CROSSTALK (LEAK): each wheel picks up its compartment partner (the wheel four octaves away on the same shaft),
        each keyed busbar a trace of its neighbouring wheels, and every wheel leaks faintly into the output.
      * PERCUSSION (upper): the 2nd or 3rd harmonic busbar, its own exponential decay, single-triggered (only a key
        pressed with no other upper key held starts it), the 1' drawbar silenced while it is on and the manual 3 dB
        lower in NORM, as on the B-3.
    Output: three mono busses (upper incl. percussion, lower, pedal), before the vibrato scanner and the preamp.      */

#include "od_common.h"
#include <array>
#include <vector>

namespace od {

struct ToneParams
{
    float bars[NUM_MANUALS][9] = {};    // drawbars 0..8; pedal uses [PEDAL][0] (16') and [PEDAL][1] (8')
    bool  percOn = false, percSoft = false, percFast = true, perc3rd = true;
    float click = 0.5f;                  // 0 smooth contacts .. 1 full bounce
    float leak = 0.4f;                   // crosstalk and leakage, 0 clean .. 1 a tired organ
    float age = 0.3f;                    // wheel level scatter, contact dirt
};

class Tonewheel
{
public:
    static constexpr int NWHEELS = 91;
    static constexpr int NKEYS = 128;

    void prepare (double fs, int maxBlock);
    void reset();
    void setParams (const ToneParams& p);
    void noteOn (int manual, int note, float vel);
    void noteOff (int manual, int note);
    void allNotesOff();
    /** writes (not adds) n samples of the three manual busses */
    void render (float* upper, float* lower, float* pedal, int n);
    bool idle() const;
    /** the motor's speed: pitch bend moves every wheel together */
    void setPitch (double ratio) { pitch = ratio; }

    /** the frequency of wheel w (1..91) from the gearing; for the bench */
    static double wheelHz (int w);
    /** the wheel that sounds key `note` on busbar b of a manual (foldback applied); for the bench */
    static int wheelFor (int manual, int note, int bar);

private:
    struct Contact
    {
        struct Ev { int t; float tgt; };
        Ev    ev[8] {};                  // the scheduled moves: make, bounce, make ... (in samples from the key event)
        int   n = 0, idx = 0, t = 0;
        float gate = 0, target = 0;      // current and wanted connection (0 open, 1 closed)
    };
    struct Key
    {
        bool down = false, listed = false;
        std::array<Contact, 9> c {};
        bool active() const
        {
            if (down) return true;
            for (auto& x : c) if (x.gate > 0.f || x.target > 0.f || x.idx < x.n) return true;
            return false;
        }
    };

    void schedule (Key& k, int manual, bool closing, float vel);

    static constexpr float kOutScale = 0.11f;
    double fs = 48000, pitch = 1.0;
    ToneParams P;
    std::array<double, NWHEELS + 1> phase {}, inc {};
    std::array<float, NWHEELS + 1> a2 {}, a3 {}, taper {}, scatter {}, leakGain {}, levelNow {};
    std::vector<float> sine;             // one cycle, SINE_N + 1 points
    static constexpr int SINE_N = 4096;
    Key keys[NUM_MANUALS][NKEYS];
    std::vector<int> active[NUM_MANUALS];
    int   wmap[NUM_MANUALS][NKEYS][9] = {};
    float gs[NUM_MANUALS][9][NWHEELS + 1] = {};   // per busbar per wheel: the strongest contact (parallel, not summed)
    float barGain[NUM_MANUALS][9] = {}, barNow[NUM_MANUALS][9] = {}, load[NUM_MANUALS] = { 1, 1, 1 };
    float percEnv = 0, percDecay = 1, percGain = 0, percGainNow = 0;
    int   upperDown = 0;
    float rampStep = 1.f, pedalRampStep = 1.f, ageNow = 0, crackle = 0;
    float xtPartner = 0, xtNeighbour = 0, bgLeak = 0, leakEnv = 0;
    Rng   rng { 0xB3B3B3u };
    float noiseLp = 0;
    float busLp[NUM_MANUALS] = {};       // the busbar / transformer roll-off state
    float busLpA = 0.5f;
};

} // namespace od
