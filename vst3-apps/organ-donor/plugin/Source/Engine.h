#pragma once
/*  ORGAN DONOR - the engine: the one parameter table, the keyboards, the four organs and the chain after them.
    Design: BrokildApps/ORGAN-DONOR-DESIGN.md.  Plain C++17, no JUCE (the bench compiles the same code).

    TONEWHEEL / FARFISA / VOX:  generators -> (scanner vibrato, tonewheel only) -> swell -> DRIVE -> LESLIE -> TONE
    PIPES:                      Fable's engine, its building included; only VOLUME after it (no preamp, no Leslie).
    Every value is in its own units (lo..hi); the host's 0..1 mapping is the processor's business.                   */

#include "od_common.h"
#include <atomic>
#include "od_tonewheel.h"
#include "od_combo.h"
#include "od_fx.h"
#ifndef OD_NO_PIPES
 #include "od_pipes.h"
#else
 #define OD_PIPE_PARAMS(X)
 namespace od { struct Pipes { void prepare (double, int) {} void reset() {} void noteOn (int, int, float) {}
     void noteOff (int, int) {} void allNotesOff() {} void setParams (const float*) {} void render (float*, float*, int) {}
     bool idle() const { return true; } }; }
#endif

#define OD_ONOFF "OFF|ON"
#define OD_ENGINE_PARAMS(X) \
    X(organ,        "ORGAN",            0, 0, 3,   OD_KIND_CHOICE, "TONEWHEEL|FARFISA|VOX|PIPES") \
    X(volume,       "VOLUME",          -6, -48, 6, OD_KIND_DB,     nullptr) \
    X(swell,        "EXPRESSION",       1, 0, 1,   OD_KIND_PCT,    nullptr) \
    X(split,        "SPLIT",            0, 0, 2,   OD_KIND_CHOICE, "OFF|LOWER|PEDAL") \
    X(split_key,    "SPLIT KEY",       60, 24, 96, OD_KIND_INT,    nullptr) \
    X(bend_range,   "BEND RANGE",       0, 0, 12,  OD_KIND_INT,    nullptr) \
    X(transpose,    "TRANSPOSE",        0, -12, 12, OD_KIND_INT,   nullptr) \
    X(u1, "UPPER 16'",     8, 0, 8, OD_KIND_BAR, nullptr) \
    X(u2, "UPPER 5 1/3'",  8, 0, 8, OD_KIND_BAR, nullptr) \
    X(u3, "UPPER 8'",      8, 0, 8, OD_KIND_BAR, nullptr) \
    X(u4, "UPPER 4'",      0, 0, 8, OD_KIND_BAR, nullptr) \
    X(u5, "UPPER 2 2/3'",  0, 0, 8, OD_KIND_BAR, nullptr) \
    X(u6, "UPPER 2'",      0, 0, 8, OD_KIND_BAR, nullptr) \
    X(u7, "UPPER 1 3/5'",  0, 0, 8, OD_KIND_BAR, nullptr) \
    X(u8, "UPPER 1 1/3'",  0, 0, 8, OD_KIND_BAR, nullptr) \
    X(u9, "UPPER 1'",      0, 0, 8, OD_KIND_BAR, nullptr) \
    X(l1, "LOWER 16'",     0, 0, 8, OD_KIND_BAR, nullptr) \
    X(l2, "LOWER 5 1/3'",  0, 0, 8, OD_KIND_BAR, nullptr) \
    X(l3, "LOWER 8'",      8, 0, 8, OD_KIND_BAR, nullptr) \
    X(l4, "LOWER 4'",      4, 0, 8, OD_KIND_BAR, nullptr) \
    X(l5, "LOWER 2 2/3'",  0, 0, 8, OD_KIND_BAR, nullptr) \
    X(l6, "LOWER 2'",      0, 0, 8, OD_KIND_BAR, nullptr) \
    X(l7, "LOWER 1 3/5'",  0, 0, 8, OD_KIND_BAR, nullptr) \
    X(l8, "LOWER 1 1/3'",  0, 0, 8, OD_KIND_BAR, nullptr) \
    X(l9, "LOWER 1'",      0, 0, 8, OD_KIND_BAR, nullptr) \
    X(p16, "PEDAL 16'",    6, 0, 8, OD_KIND_BAR, nullptr) \
    X(p8,  "PEDAL 8'",     3, 0, 8, OD_KIND_BAR, nullptr) \
    X(perc,      "PERCUSSION",      0, 0, 1, OD_KIND_CHOICE, OD_ONOFF) \
    X(perc_vol,  "PERC VOLUME",     0, 0, 1, OD_KIND_CHOICE, "NORM|SOFT") \
    X(perc_dec,  "PERC DECAY",      0, 0, 1, OD_KIND_CHOICE, "FAST|SLOW") \
    X(perc_harm, "PERC HARMONIC",   1, 0, 1, OD_KIND_CHOICE, "SECOND|THIRD") \
    X(vib_mode,  "VIBRATO",         5, 0, 5, OD_KIND_CHOICE, "V1|V2|V3|C1|C2|C3") \
    X(vib_up,    "VIBRATO UPPER",   1, 0, 1, OD_KIND_CHOICE, OD_ONOFF) \
    X(vib_lo,    "VIBRATO LOWER",   0, 0, 1, OD_KIND_CHOICE, OD_ONOFF) \
    X(click,     "KEY CLICK",    0.5f, 0, 1, OD_KIND_PCT, nullptr) \
    X(leak,      "LEAKAGE",     0.35f, 0, 1, OD_KIND_PCT, nullptr) \
    X(age,       "AGE",         0.25f, 0, 1, OD_KIND_PCT, nullptr) \
    X(ff_t0, "BASS 16'",       0, 0, 1, OD_KIND_CHOICE, OD_ONOFF) \
    X(ff_t1, "STRINGS 16'",    0, 0, 1, OD_KIND_CHOICE, OD_ONOFF) \
    X(ff_t2, "FLUTE 8'",       1, 0, 1, OD_KIND_CHOICE, OD_ONOFF) \
    X(ff_t3, "OBOE 8'",        0, 0, 1, OD_KIND_CHOICE, OD_ONOFF) \
    X(ff_t4, "TRUMPET 8'",     0, 0, 1, OD_KIND_CHOICE, OD_ONOFF) \
    X(ff_t5, "STRINGS 8'",     0, 0, 1, OD_KIND_CHOICE, OD_ONOFF) \
    X(ff_t6, "FLUTE 4'",       1, 0, 1, OD_KIND_CHOICE, OD_ONOFF) \
    X(ff_t7, "STRINGS 4'",     0, 0, 1, OD_KIND_CHOICE, OD_ONOFF) \
    X(ff_t8, "2 2/3' + 2'",    0, 0, 1, OD_KIND_CHOICE, OD_ONOFF) \
    X(ff_bright,   "BALANCE",       0.5f, 0, 1, OD_KIND_PCT,    nullptr) \
    X(ff_vib,      "FARFISA VIBRATO", 0, 0, 2,  OD_KIND_CHOICE, "OFF|LIGHT|HEAVY") \
    X(ff_vib_rate, "VIBRATO SPEED", 6.2f, 3, 9,  OD_KIND_HZ,     nullptr) \
    X(vx_16,  "VOX 16'",    0, 0, 8, OD_KIND_BAR, nullptr) \
    X(vx_8,   "VOX 8'",     8, 0, 8, OD_KIND_BAR, nullptr) \
    X(vx_4,   "VOX 4'",     6, 0, 8, OD_KIND_BAR, nullptr) \
    X(vx_iv,  "VOX IV",     0, 0, 8, OD_KIND_BAR, nullptr) \
    X(vx_sine,   "VOX SINE",   0, 0, 8, OD_KIND_BAR, nullptr) \
    X(vx_square, "VOX SQUARE", 8, 0, 8, OD_KIND_BAR, nullptr) \
    X(vx_vib, "VOX VIBRATO", 0, 0, 1, OD_KIND_CHOICE, OD_ONOFF) \
    X(keypop,  "KEY POP",      0.4f, 0, 1, OD_KIND_PCT, nullptr) \
    X(c_lower, "LOWER LEVEL",  0.7f, 0, 1, OD_KIND_PCT, nullptr) \
    X(c_pedal, "PEDAL LEVEL",  0.8f, 0, 1, OD_KIND_PCT, nullptr) \
    X(drive,         "DRIVE",          0.15f, 0, 1, OD_KIND_PCT,    nullptr) \
    X(leslie,        "LESLIE",             1, 0, 1, OD_KIND_CHOICE, OD_ONOFF) \
    X(leslie_speed,  "LESLIE SPEED",       0, 0, 2, OD_KIND_CHOICE, "SLOW|FAST|STOP") \
    X(leslie_wheel,  "MOD WHEEL = SPEED",  1, 0, 1, OD_KIND_CHOICE, OD_ONOFF) \
    X(leslie_bal,    "HORN / DRUM",        0, -1, 1, OD_KIND_BIPOL, nullptr) \
    X(leslie_mics,   "MIC SPREAD",      0.8f, 0, 1, OD_KIND_PCT,    nullptr) \
    X(tone,          "TONE",            0.7f, 0, 1, OD_KIND_PCT,    nullptr) \
    X(spring,        "SPRING REVERB",      0, 0, 1, OD_KIND_PCT,    nullptr) \
    X(spring_dwell,  "SPRING DWELL",    0.5f, 0, 1, OD_KIND_PCT,    nullptr) \
    X(spring_tone,   "SPRING TONE",     0.5f, 0, 1, OD_KIND_PCT,    nullptr) \
    X(trim,          "PATCH LEVEL",        0, -24, 18, OD_KIND_DB,  nullptr)

#define OD_PARAMS(X) OD_ENGINE_PARAMS(X) OD_PIPE_PARAMS(X)

namespace od {

enum ParamId
{
#define OD_X(id, label, def, lo, hi, kind, choices) P_##id,
    OD_PARAMS(OD_X)
#undef OD_X
    NUM_PARAMS
};

struct ParamSpec { const char* id; const char* label; float def, lo, hi; int kind; const char* choices; };
const ParamSpec* paramSpecs();            // NUM_PARAMS entries, in table order
int firstPipeParam();                     // index of the first pp_ parameter (NUM_PARAMS if none)

enum Organ { TONEWHEEL = 0, FARFISA = 1, VOX = 2, PIPES = 3 };

class Engine
{
public:
    Engine();
    void prepare (double fs, int maxBlock);
    void reset();
    void setParam (int idx, float value);           // in the parameter's own units
    float getParam (int idx) const { return vals[idx]; }

    // MIDI: channel 0-15 (0 = upper, 1 = lower, 2 = pedal, others = upper)
    void noteOn (int ch, int note, float vel);
    void noteOff (int ch, int note);
    void controller (int ch, int cc, int value);    // CC1 Leslie speed (if MOD WHEEL = SPEED), CC11 swell, 120/123 panic
    void pitchBend (int ch, float v);               // -1..1
    void allNotesOff();

    /** writes n samples of stereo output */
    void render (float* L, float* R, int n);
    bool idle() const;

    // for the panel and the bench
    const Leslie& leslieState() const { return leslie; }
    const Scanner& scannerState() const { return scanner; }
    float outputPeak() const { return peak; }
    /** which manuals have been played since the plug-in started: bit 0 upper, 1 lower, 2 pedal (the panel greys what no
        note reaches) */
    int manualsReached() const { return reached.load (std::memory_order_relaxed); }
    double sampleRate() const { return fs; }

private:
    void applyParams();
    int  route (int ch, int note, int& manual) const;   // -> sounding note, manual by channel + split

    double fs = 48000;
    int maxBlock = 512;
    float vals[NUM_PARAMS] = {};
    bool dirty = true;
    Tonewheel tw;
    Combo combo;
    Pipes pipes;
    Scanner scanner;
    Drive drive;
    Leslie leslie;
    SpringReverb spring;
    int organ = 0;
    // where each held key went: (manual << 8 | sounding note) + 1, and to which organ; 0 = not held
    int  held[16][128] = {};
    int  heldOrgan[16][128] = {};
    float heldVel[16][128] = {};          // how hard each held key was struck (TRANSPOSE re-strikes held keys)
    void retuneHeld();
    std::vector<float> up, lo, pd, mono, tmpL, tmpR;
    float expr = 1.0f, bend = 0.0f;
    int   wheelSpeed = -1;                 // -1 not moved since the speed parameter last changed
    int   lastSpeedParam = 0;
    float gainNow = 0, exprNow = 1;
    Biquad exprLo, exprHi;                 // the B-3's expression: the pedal backs off the middle more than the ends
    float exprSet = -1;
    float toneZ[2] = {}, toneA = 0;
    float peak = 0;
    std::atomic<int> reached { 0 };
};

} // namespace od
