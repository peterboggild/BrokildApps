#pragma once
/*  SYRE - the sound engine.  Plain C++17, no JUCE, no allocation in process().

    Stage 1: the plain instrument (SYRE-DESIGN.md section 2).  One voice:
    oscillator -> coupled four-stage diode ladder -> amplifier, all at 8x the
    sample rate, then a windowed-sinc decimator.  Everything the lanes and the
    extras need later hangs off NoteMarks and the per-note "step" hooks.      */
#include <cstdint>
#include <cmath>
#include <vector>
#include <string>

namespace sylegacy {

// ------------------------------------------------------------ the one table
enum Kind { K_PCT, K_HZ, K_MS, K_ST, K_DB, K_CHOICE, K_INT };
enum Flag { F_STAGE = 1 /* offered to the host */, F_NOSTORE = 2 /* the player's, kept across sounds */ };

//  X(id, name, group, kind, lo, hi, default, choices, flags, hint)
#define SY_PARAMS(X) \
  X(wave,     "WAVE",        "PLAIN", K_PCT,  0.f, 1.f, 0.f, nullptr, F_STAGE, "From the saw at 0 % to the square at 100 %; the square is made from the saw and changes shape with pitch.") \
  X(tune,     "TUNE",        "PLAIN", K_ST, -12.f, 12.f, 0.f, nullptr, F_STAGE, "Tuning of the whole instrument in semitones.") \
  X(cutoff,   "CUTOFF",      "PLAIN", K_PCT,  0.f, 1.f, 0.35f, nullptr, F_STAGE, "Where the filter rests, from dark to open.") \
  X(reso,     "RESONANCE",   "PLAIN", K_PCT,  0.f, 1.f, 0.6f, nullptr, F_STAGE, "How much the filter rings at its cutoff: the squelch.") \
  X(envmod,   "ENV MOD",     "PLAIN", K_PCT,  0.f, 1.f, 0.5f, nullptr, F_STAGE, "How far each note sweeps the filter open.") \
  X(decay,    "DECAY",       "PLAIN", K_PCT,  0.f, 1.f, 0.35f, nullptr, F_STAGE, "How long the sweep of a normal note takes to fall; accented notes always fall fast.") \
  X(accent,   "ACCENT",      "PLAIN", K_PCT,  0.f, 1.f, 0.7f, nullptr, F_STAGE, "How much harder accented notes hit: louder, and with an extra push of the filter that builds up over accents in a row.") \
  X(sub,      "SUB",         "MORE",  K_PCT,  0.f, 1.f, 0.f, nullptr, F_STAGE, "A clean tone one octave below, under everything.") \
  X(beyond,   "BEYOND",      "MORE",  K_PCT,  0.f, 1.f, 0.f, nullptr, F_STAGE, "Takes the resonance past where the original stops, until the filter sings by itself.") \
  X(accdecay, "ACCENT DECAY","MORE",  K_PCT,  0.f, 1.f, 0.f, nullptr, 0,       "How long the sweep of an accented note takes; 0 % is the original's short one.") \
  X(slidet,   "SLIDE TIME",  "MORE",  K_MS,  10.f, 400.f, 60.f, nullptr, 0,    "How long a slide takes to arrive, whatever the interval.") \
  X(soft,     "SOFT START",  "MORE",  K_PCT,  0.f, 1.f, 0.3f, nullptr, 0,      "How soft the start of each note is, from a hard click to a rounded start.") \
  X(notelen,  "NOTE LENGTH", "PLAY",  K_CHOICE, 0.f, 3.f, 0.f, "AS PLAYED|25 %|50 %|75 %", 0, "AS PLAYED follows the keys; the others cut every note to that part of a sixteenth at the song's tempo.") \
  X(accvel,   "ACCENT FROM", "PLAY",  K_INT,  1.f, 128.f, 110.f, nullptr, 0,   "Notes played at least this hard are accented; 128 switches accents by velocity off.") \
  X(legato,   "SLIDE BY OVERLAP","PLAY", K_CHOICE, 0.f, 1.f, 1.f, "OFF|ON", 0, "ON: a note that starts while another is held slides to it.") \
  X(bendrange,"BEND RANGE",  "PLAY",  K_ST,   0.f, 24.f, 2.f, nullptr, F_NOSTORE, "How far the pitch wheel bends, in semitones.") \
  X(volume,   "VOLUME",      "PLAY",  K_DB, -36.f, 6.f, 0.f, nullptr, F_NOSTORE, "The level of the whole instrument.")

enum Param {
#define X(id, name, group, kind, lo, hi, def, choices, flags, hint) p_##id,
  SY_PARAMS(X)
#undef X
  NUM_PARAMS
};

struct Spec { const char* id; const char* name; const char* group; Kind kind; float lo, hi, def; const char* choices; int flags; const char* hint; };
const Spec& spec (int i);
int   findParam (const char* id);
float normToValue (int i, float n);
float valueToNorm (int i, float v);
std::string formatValue (int i, float v);

//  Reserved keys (MIDI notes 0-11).  Held while a note starts, they mark it.
enum Marker { M_ACCENT = 0, M_SLIDE = 1, NUM_MARKERS = 12 };

// ------------------------------------------------------------------ pieces
/*  The filter on its own, so that the bench measures exactly what plays.
    State equations (four capacitors on a string of diodes; the first is half
    the size of the others, and no stage is buffered from its neighbours):
        y1' = 2w (y0 - y1 + y2)      y2' = w (y1 - 2 y2 + y3)
        y3' =  w (y2 - 2 y3 + y4)    y4' = w (y3 - 2 y4)
        y0  = sat (in - k * highpass (y4))
    Solved with the trapezoidal rule and Newton on the one nonlinear unknown. */
struct DiodeLadder {
    void   prepare (double sampleRate);          // the rate it is ticked at
    void   reset();
    void   set (double peakHz, double k, double singTune = 0);   // where it rings, how much (kCrit = sings); singTune 1 = tuned so that it SINGS there
    double tick (double in);
    static double kCrit();                       // feedback at which the linear filter oscillates
    static double peakRatio();                   // ring frequency / stage frequency
    static double kSing (double peakHz, double* ratio = nullptr);   // feedback at which it oscillates AT peakHz (the high-pass in its loop counted), and the tuning for it
    double sr = 384000, g = 0.01, k = 0, s1 = 0, s2 = 0, s3 = 0, s4 = 0, sh = 0, gh = 0, y4 = 0;
};

struct Meter {
    float outPeak = 0, env = 0, amp = 0, accentCharge = 0, cutoffHz = 0, pitch = 0;
    int   note = -1; bool gate = false, accent = false, sliding = false;
    float scope[256] = {}; int scopePos = 0;
};

class Engine {
public:
    void  prepare (double sampleRate);
    void  reset();
    int   latency() const { return latencySamples; }
    void  setParam (int i, float norm);                    // 0..1
    void  setParamValue (int i, float value);              // real units
    float paramValue (int i) const { return v[i]; }
    void  noteOn (int note, float velocity01);              // call between process() calls for sample-exact notes
    void  noteOff (int note);
    void  pitchBend (float minusOneToOne) { bend = minusOneToOne; }
    void  sustain (bool down);
    void  allNotesOff();                                    // also lets go of the pedal and centres the wheel
    void  setTransport (double bpm, double ppq, bool playing) { tempo = bpm > 20 ? bpm : 120; (void) ppq; (void) playing; }
    void  process (float* L, float* R, int n);
    const Meter& meter() const { return m; }
    static int benchBreak;   // benches only: 1 = the accent charge forgets between notes, 2 = no soft start (clicks), 4 = envelopes held (steady tones for measuring)

private:
    void  startNote (int note, bool accent, bool slideIn);
    void  gateOff();
    double sr = 48000; int os = 8, latencySamples = 0;
    float v[NUM_PARAMS];
    // keys
    int   held[16]; int nHeld = 0; bool marker[NUM_MARKERS] = {}; bool pedal = false, pedalHolds = false;
    int   sinceNoteOn = 1 << 20; bool slideOut = false;
    double tempo = 120, bend = 0;
    // voice
    bool  gate = false, accentOn = false; int curNote = -1;
    double pitchNow = 36, pitchTarget = 36, phase = 0, subPhase = 0;
    double meg = 0, megS = 0, megTau = 0.5, cap = 0, veg = 0, ampS = 0;
    double gateTimer = -1, hp1 = 0, hp2 = 0, lastSaw = 0;
    DiodeLadder filt;
    long  idle = 0;
    // decimator
    std::vector<float> fir, ring; int ringPos = 0, firLen = 0;
    double outHpL = 0;
    Meter m;
};

} // namespace sylegacy
