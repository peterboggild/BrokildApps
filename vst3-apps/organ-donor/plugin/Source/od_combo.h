#pragma once
/*  ORGAN DONOR - COMBO: the transistor divide-down organs, Farfisa (Compact) and Vox Continental.
    Design: BrokildApps/ORGAN-DONOR-DESIGN.md section 4.

    Twelve masters at the top octave (C8..B8) run all the time; every lower octave is a flip-flop dividing by two, so
    every C on the organ is phase-locked to one C master (an octave apart is exactly 2:1, always in the same phase).
    Each key keys its generators onto the footage busbars (16', 8', 4', 2 2/3', 2', 1 3/5', 1'); the busbars are
    voiced by FIXED filters, as the organs did, so a tab sounds different up and down the keyboard the way it did.
    The organ's vibrato moves the masters, so the whole organ wobbles together. Squares have band-limited edges
    (polyBLEP). KEY POP: the keying transistor's little thump, on the 8' busbar so it is voiced like the note.        */

#include "od_dsp.h"
#include "../../../../BrokildWorldFX/src/bwfx_dsp.h"
#include <array>
#include <vector>

namespace od {

struct ComboParams
{
    int   organ = 0;              // 0 FARFISA, 1 VOX
    bool  tabs[9] = { false, false, true, false, false, false, true, false, false };
    float bright = 0.5f;          // Farfisa balance lever: 0 mellow .. 1 bright
    int   ffVib = 0;              // 0 off, 1 light, 2 heavy
    float ffVibRate = 6.2f;       // Hz
    float vxBars[6] = { 0, 8, 6, 0, 0, 8 };   // Vox 16' 8' 4' IV, SINE, SQUARE (0..8)
    bool  vxVib = false;
    float keyPop = 0.4f;
    float lowerLevel = 0.7f, pedalLevel = 0.8f;
};

class Combo
{
public:
    static constexpr int NKEYS = 128;
    void prepare (double fs, int maxBlock);
    void reset();
    void setParams (const ComboParams& p);
    void noteOn (int manual, int note, float vel);
    void noteOff (int manual, int note);
    void allNotesOff();
    /** writes (not adds) the three manual busses */
    void render (float* upper, float* lower, float* pedal, int n);
    bool idle() const;
    void setPitch (double ratio) { pitch = ratio; }
    /** the master frequency of pitch class k (top octave, C8..B8); for the bench */
    double masterHz (int k) const { return topHz[k]; }

private:
    enum { F16, F8, F4, F223, F2, F135, F1, NFOOT };
    static constexpr int kFootSemi[NFOOT] = { -12, 0, 12, 19, 24, 28, 36 };
    // squares at 2x: an 8 kHz top-octave square still has its folded partials far above the band, where the
    // half-band decimator removes them; polyBLEP alone leaves them in the band at 1x.
    struct Key { bool down = false, listed = false; float env = 0; };

    inline float square (int k, int j) const;   // pitch class k, divided j octaves below the top

    double fs = 96000, baseFs = 48000;           // the generators and voicing run at twice the host rate
    ComboParams P;
    std::array<double, 12> topHz {}, cyc {}, dtTop {};
    double vibPhase = 0, pitch = 1.0;
    Key keys[NUM_MANUALS][NKEYS];
    std::vector<int> active[NUM_MANUALS];
    bool footUsed[NUM_MANUALS][NFOOT] = {};
    float atk = 0, rel = 0;
    float pop[NUM_MANUALS] = {}, popDecay = 0.99f;
    // voicing
    Biquad ffF[9][3];                            // per Farfisa tab, up to three stages
    Biquad vxSine[2], vxSq[4], tiltLp, tiltHs;
    Biquad lowF[2], pedF[2];
    bwfx::HalfBand dec[NUM_MANUALS];             // back to the host rate
    Biquad outLp[NUM_MANUALS];                   // the organ's output stage
    float barLvl[6] = {}, tabNow[9] = {}, vxNow[6] = {}, brightNow = 0.5f;
};

} // namespace od
