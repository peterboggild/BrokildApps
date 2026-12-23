#pragma once

// BUS STRIP - the parameter table. ONE table drives the host parameters, the
// engine, the presets and the panel (the Hairfryer / DrumEQ pattern), so a
// parameter cannot be read under one name and written under another.
//
// Values are in REAL UNITS everywhere (Hz, dB, ms). BUS re-labels and re-ranges
// the panel; it never re-interprets a stored number.
//
// The BUS list has all five buses from the start (DRUMS, BASS, GUITAR, SYNTH,
// VOCAL) even while only DRUMS is built: a choice parameter's stored value is
// a fraction of its list, so growing the list later would move every saved
// project (the Brain Scan lesson). (NEUTRAL was added 2026-12-23 all the same:
// BUS is not automatable, and the project state and the preset files keep its
// own number, 0 to 5, not a fraction; a new bus only ever goes at the end.)

namespace bs
{
    enum Kind { K_FLOAT, K_CHOICE, K_BOOL };

    enum BusType { B_DRUMS = 0, B_BASS, B_GUITAR, B_SYNTH, B_VOCAL, B_NEUTRAL, kNumBuses };

    struct Params
    {
        float bus = 0;                           // BusType
        float quality = 0;                       // 0 NORMAL (8x), 1 HIGH (16x) - the saturation's oversampling

        float in = 0;                            // input trim dB

        float hpf = 30, hpfs = 0, lpf = 18000, lpfs = 0;    // slopes: 0 off, 1 12 dB, 2 24 dB

        float eq = 1;
        float b1t = 0, b1f = 80,   b1g = 0, b1q = 0.7f;     // band type: 0 shelf, 1 bell
        float          b2f = 400,  b2g = 0, b2q = 1.0f;
        float          b3f = 3500, b3g = 0, b3q = 1.0f;
        float b4t = 0, b4f = 12000, b4g = 0, b4q = 0.7f;

        float comp = 0, cthr = -18, crat = 4, catk = 10, crel = 150, cknee = 6,
              cmake = 0, cmix = 1, csc = 60, cauto = 1, cgr = 3;

        float trans = 0, tatk = 0, tsus = 0;     // transient shaper, dB

        float sat = 0, sdrive = 6, schar = 0;    // saturation: drive dB, character 0 odd .. 1 even

        float out = 0;

        //  appended later; the table only ever grows at its end
        float eqamt = 1;                         // EQ AMOUNT: every bell and shelf gain times this
        float ds = 0, dsf = 6500, dsthr = -12, dsrng = 6, dsgr = 4;   // de-esser (VOCAL)
    };

    struct PSpec
    {
        const char* id;
        const char* name;
        Kind kind;
        float lo, hi, def;
        float centre;              // skew centre for a log-ish knob, 0 = linear
        const char* unit;
        const char* choices;
        float Params::* member;
        bool automatable;
    };

    constexpr int kNumParams = 46;
    const PSpec* specs();
    int  indexOf (const char* id);
    bool setById (Params&, const char* id, float v);
    float getById (const Params&, const char* id);
}
