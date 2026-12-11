#pragma once
/*  ORGAN DONOR - the PIPES engine (a pipe organ in a church, synthesised: no samples).
    Design and measured numbers: BrokildApps/ORGAN-DONOR-DESIGN.md, section 5.  Contract: section 6.
    Plain C++17, no JUCE.  The bench is plugin/test/pipes (bench_pipes.cpp, render_pipes.cpp).

    Three divisions: GREAT (manual 0), SWELL (manual 1, in a swell box), PEDAL (manual 2).
    Every stop is a rank of pipes; every pipe has its own spectrum, tuning, speech, wind noise and place in the case.

    X(id, label, default, lo, hi, kind, choices) - values in their own units, lo..hi.                                  */

#include "od_common.h"
#include <memory>

#define OD_PIPE_ONOFF "OFF|ON"

#define OD_PIPE_PARAMS(X) \
    /* GREAT */ \
    X(pp_gt_bourdon16,   "GT BOURDON 16",      0, 0, 1, OD_KIND_CHOICE, OD_PIPE_ONOFF) \
    X(pp_gt_princ8,      "GT PRINCIPAL 8",     1, 0, 1, OD_KIND_CHOICE, OD_PIPE_ONOFF) \
    X(pp_gt_flute8,      "GT ROHRFLUTE 8",     0, 0, 1, OD_KIND_CHOICE, OD_PIPE_ONOFF) \
    X(pp_gt_gamba8,      "GT GAMBA 8",         0, 0, 1, OD_KIND_CHOICE, OD_PIPE_ONOFF) \
    X(pp_gt_octave4,     "GT OCTAVE 4",        1, 0, 1, OD_KIND_CHOICE, OD_PIPE_ONOFF) \
    X(pp_gt_flute4,      "GT FLUTE 4",         0, 0, 1, OD_KIND_CHOICE, OD_PIPE_ONOFF) \
    X(pp_gt_twelfth,     "GT TWELFTH 2 2/3",   0, 0, 1, OD_KIND_CHOICE, OD_PIPE_ONOFF) \
    X(pp_gt_fifteenth,   "GT FIFTEENTH 2",     0, 0, 1, OD_KIND_CHOICE, OD_PIPE_ONOFF) \
    X(pp_gt_mixture,     "GT MIXTURE IV",      0, 0, 1, OD_KIND_CHOICE, OD_PIPE_ONOFF) \
    X(pp_gt_trumpet8,    "GT TRUMPET 8",       0, 0, 1, OD_KIND_CHOICE, OD_PIPE_ONOFF) \
    /* SWELL */ \
    X(pp_sw_gedackt8,    "SW GEDACKT 8",       1, 0, 1, OD_KIND_CHOICE, OD_PIPE_ONOFF) \
    X(pp_sw_salicional8, "SW SALICIONAL 8",    1, 0, 1, OD_KIND_CHOICE, OD_PIPE_ONOFF) \
    X(pp_sw_celeste8,    "SW VOIX CELESTE 8",  0, 0, 1, OD_KIND_CHOICE, OD_PIPE_ONOFF) \
    X(pp_sw_princ4,      "SW PRINCIPAL 4",     0, 0, 1, OD_KIND_CHOICE, OD_PIPE_ONOFF) \
    X(pp_sw_nazard,      "SW NAZARD 2 2/3",    0, 0, 1, OD_KIND_CHOICE, OD_PIPE_ONOFF) \
    X(pp_sw_flautino2,   "SW FLAUTINO 2",      0, 0, 1, OD_KIND_CHOICE, OD_PIPE_ONOFF) \
    X(pp_sw_tierce,      "SW TIERCE 1 3/5",    0, 0, 1, OD_KIND_CHOICE, OD_PIPE_ONOFF) \
    X(pp_sw_scharf,      "SW SCHARF III",      0, 0, 1, OD_KIND_CHOICE, OD_PIPE_ONOFF) \
    X(pp_sw_oboe8,       "SW OBOE 8",          0, 0, 1, OD_KIND_CHOICE, OD_PIPE_ONOFF) \
    X(pp_sw_trompette8,  "SW TROMPETTE 8",     0, 0, 1, OD_KIND_CHOICE, OD_PIPE_ONOFF) \
    /* PEDAL */ \
    X(pp_pd_untersatz32, "PED UNTERSATZ 32",   0, 0, 1, OD_KIND_CHOICE, OD_PIPE_ONOFF) \
    X(pp_pd_princ16,     "PED PRINCIPAL 16",   0, 0, 1, OD_KIND_CHOICE, OD_PIPE_ONOFF) \
    X(pp_pd_subbass16,   "PED SUBBASS 16",     1, 0, 1, OD_KIND_CHOICE, OD_PIPE_ONOFF) \
    X(pp_pd_octave8,     "PED OCTAVE 8",       1, 0, 1, OD_KIND_CHOICE, OD_PIPE_ONOFF) \
    X(pp_pd_choral4,     "PED CHORALBASS 4",   0, 0, 1, OD_KIND_CHOICE, OD_PIPE_ONOFF) \
    X(pp_pd_posaune16,   "PED POSAUNE 16",     0, 0, 1, OD_KIND_CHOICE, OD_PIPE_ONOFF) \
    X(pp_pd_trumpet8,    "PED TRUMPET 8",      0, 0, 1, OD_KIND_CHOICE, OD_PIPE_ONOFF) \
    /* couplers */ \
    X(pp_cp_sw_gt,       "SWELL TO GREAT",     0, 0, 1, OD_KIND_CHOICE, OD_PIPE_ONOFF) \
    X(pp_cp_gt_pd,       "GREAT TO PEDAL",     0, 0, 1, OD_KIND_CHOICE, OD_PIPE_ONOFF) \
    X(pp_cp_sw_pd,       "SWELL TO PEDAL",     0, 0, 1, OD_KIND_CHOICE, OD_PIPE_ONOFF) \
    /* tremulants, swell box */ \
    X(pp_sw_trem,        "SWELL TREMULANT",    0, 0, 1, OD_KIND_CHOICE, OD_PIPE_ONOFF) \
    X(pp_gt_trem,        "GREAT TREMULANT",    0, 0, 1, OD_KIND_CHOICE, OD_PIPE_ONOFF) \
    X(pp_trem_rate,      "TREMULANT RATE",     5.6f, 3.0f, 8.0f, OD_KIND_HZ, nullptr) \
    X(pp_trem_depth,     "TREMULANT DEPTH",    0.5f, 0, 1, OD_KIND_PCT, nullptr) \
    X(pp_swellbox,       "SWELL BOX",          1, 0, 1, OD_KIND_PCT, nullptr) \
    /* the wind, the speech of the pipes, the tuning */ \
    X(pp_wind,           "WIND SAG",           0.25f, 0, 1, OD_KIND_PCT, nullptr) \
    X(pp_chiff,          "SPEECH",             0.5f, 0, 1, OD_KIND_PCT, nullptr) \
    X(pp_air,            "WIND NOISE",         0.4f, 0, 1, OD_KIND_PCT, nullptr) \
    X(pp_detune,         "TUNING AGE",         0.3f, 0, 1, OD_KIND_PCT, nullptr) \
    X(pp_temper,         "TEMPERAMENT",        0, 0, 4, OD_KIND_CHOICE, "EQUAL|WERCKMEISTER|KIRNBERGER|VALLOTTI|MEANTONE") \
    /* the case and the building */ \
    X(pp_width,          "CASE WIDTH",         0.8f, 0, 1, OD_KIND_PCT, nullptr) \
    X(pp_room_size,      "BUILDING",           2, 0, 3, OD_KIND_CHOICE, "CHAMBER|CHAPEL|CHURCH|CATHEDRAL") \
    X(pp_room,           "DISTANCE",           0.5f, 0, 1, OD_KIND_PCT, nullptr)

namespace od {

/** The number of OD_PIPE_PARAMS entries. */
#define OD_PIPE_COUNT_(id, label, def, lo, hi, kind, choices) + 1
enum { kNumPipeParams = 0 OD_PIPE_PARAMS (OD_PIPE_COUNT_) };
#undef OD_PIPE_COUNT_

class Pipes
{
public:
    Pipes();
    ~Pipes();

    void prepare (double fs, int maxBlock);          // message thread; allocates and builds every pipe (about 0.3 s)
    void reset();                                    // audio thread, no allocation: silence, keys up
    void noteOn  (int manual, int note, float vel);  // manual 0 great, 1 swell, 2 pedal; note 0-127
    void noteOff (int manual, int note);
    void allNotesOff();                              // panic: keys up, a 60 ms fade, then everything cleared
    void setParams (const float* v);                 // v[i] = the i-th OD_PIPE_PARAMS value in its own units
    void render (float* L, float* R, int n);         // ADDS its stereo output, the building included
    bool idle() const;                               // true when nothing sounds and the building has died away

    // for the bench
    int    activePipes() const;                      // pipes sounding (or dying away) now
    double windPressure (int division) const;        // the division's wind pressure, 1 = nominal
    double roomRt60() const;                         // the design decay time of the building chosen, seconds
    size_t tableBytes() const;                       // memory of the pipe waveforms
    void   roomImpulse (float* L, float* R, int n);  // the building alone: its answer to a click from the whole case

private:
    struct Impl;
    std::unique_ptr<Impl> d;
};

} // namespace od
