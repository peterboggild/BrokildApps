#pragma once

// MIX MASTER - the balance between buses. Plain C++ (the bench and the
// plug-in run the same code).
//
// After LISTEN ALL every bus has measured, over the SAME passage, the loudness
// its own output now has (BS.1770 integrated, gated - `lufsAfter`). A MIX
// PRESET says how loud each bus type stands against the others, in LU. The
// master moves each bus's OUT so the relation holds:
//
//     target_k = anchor + offset[type_k]       newOut_k = out_k + (target_k - lufsAfter_k)
//
// The ANCHOR is free; it is chosen so the OUTs move as little as possible in
// total (the mean), or - if any bus has its OUT LOCKED - so the locked buses
// are exactly on target (a locked bus cannot move; the others arrange
// themselves around it). Several buses of one type (two guitar groups) get the
// same offset.
//
// PROVISIONAL - Fable is to review the method (MIXALOT-DESIGN.md section 11):
// what loudness measure suits a bus that plays only part of the passage, and
// whether the mix's total level belongs here or with the limiter. The genre
// offsets are Peter's taste to tune (open question Q3).

#include <string>
#include <vector>

namespace mm
{
    constexpr int kBusTypes = 6;          // DRUMS, BASS, GUITAR, SYNTH, VOCAL, NEUTRAL (bs::BusType)

    struct MixPreset
    {
        const char* name;
        float offset[kBusTypes];          // LU against the others; only differences matter
        const char* note;
    };

    int numPresets();
    const MixPreset& preset (int i);

    struct BusIn
    {
        int busType = 0;
        float out = 0.0f;                 // its OUT now (dB)
        double lufsAfter = -200.0;        // its output over the passage, as LISTEN left it
        double heardS = 1.0e9;            // how long it was heard for (s); under kMinHeardS it is skipped
        bool outLocked = false;
        bool valid = true;                // answered with a measurement
    };

    struct BusOut
    {
        bool moved = false;
        float newOut = 0.0f;
        float delta = 0.0f;
        bool clamped = false;             // the OUT range ran out
        double target = -200.0;
        std::string why;                  // "locked", "silent", "no answer" - when not moved
    };

    struct Balance
    {
        bool ok = false;
        double anchor = 0.0;
        std::vector<BusOut> bus;
        std::string note;
    };

    constexpr double kMinHeardS = 1.5;    // a loudness over less than this is not trusted

    //  outLo/outHi: the bus's OUT range (dB)
    Balance balance (const std::vector<BusIn>& in, const MixPreset& p, float outLo = -36.0f, float outHi = 24.0f);
}
