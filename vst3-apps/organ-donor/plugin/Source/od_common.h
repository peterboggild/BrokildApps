#pragma once
/*  ORGAN DONOR - what every engine shares.  Plain C++17, no JUCE: the offline bench compiles the same code.
    Design: BrokildApps/ORGAN-DONOR-DESIGN.md (read it first).

    The parameter kinds of the ONE parameter table (Engine.h OD_PARAMS, with od_pipes.h's OD_PIPE_PARAMS spliced in):
    X(id, label, default, lo, hi, kind, choices)  -  every value in its own units, lo..hi.                              */

#include <cmath>
#include <cstdint>
#include <algorithm>

#define OD_KIND_LIN    0   // a plain number
#define OD_KIND_CHOICE 1   // an index 0..n-1 into choices "A|B|C"
#define OD_KIND_HZ     2   // a frequency in Hz (the host's slider is logarithmic)
#define OD_KIND_DB     3   // decibels
#define OD_KIND_PCT    4   // 0..1 shown as a percentage
#define OD_KIND_SEC    5   // seconds (the host's slider is logarithmic)
#define OD_KIND_INT    6   // a whole number
#define OD_KIND_BIPOL  7   // -1..1 (or symmetric), centred
#define OD_KIND_BAR    8   // a drawbar: 0..8 in whole steps

namespace od {

constexpr double kPi = 3.14159265358979323846, kTwoPi = 2.0 * kPi;

enum Manual { UPPER = 0, LOWER = 1, PEDAL = 2, NUM_MANUALS = 3 };

inline float  clampf (float x, float a, float b)    { return x < a ? a : (x > b ? b : x); }
inline double clampd (double x, double a, double b) { return x < a ? a : (x > b ? b : x); }
inline double dbToGain (double db) { return std::pow (10.0, db / 20.0); }
inline double mtof (double m) { return 440.0 * std::pow (2.0, (m - 69.0) / 12.0); }

/** A small, fast, deterministic random number generator (xorshift32): the same seed is the same organ. */
struct Rng
{
    uint32_t s = 0x9E3779B9u;
    explicit Rng (uint32_t seed = 0x9E3779B9u) : s (seed ? seed : 1u) {}
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    double uni() { return (next() >> 8) * (1.0 / 16777216.0); }            // [0,1)
    double bip() { return 2.0 * uni() - 1.0; }                              // [-1,1)
};

/** Flushes tiny values to zero (denormal guard for filters left ringing into silence). */
inline float undenorm (float x) { return std::fabs (x) < 1.0e-20f ? 0.0f : x; }

} // namespace od
