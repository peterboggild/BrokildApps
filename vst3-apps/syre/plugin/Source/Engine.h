#pragma once
/*  SYRE - the sound engine.  Plain C++17, no JUCE, no allocation in process().

    Two voices of the same kind (the played one and the one that REPLIES), each: oscillator -> the filter of the note
    -> amplifier -> split at 150 Hz: the low part stays in the centre, the high part goes through the drive of the note
    and is then placed around the listener.  Everything up to the split runs at 8x the sample rate.
    Note lanes: rows of steps that move on once per played note and give each note its own accent, slide, octave,
    place, drive and filter.  The five extras: CARRY, GRUDGE, REPLY, BATTERY (DRAIN), AFTERIMAGE.
    With all of that at zero (or PLAIN on) it is the plain instrument of stage 1.                                      */
#include <cstdint>
#include <cmath>
#include <vector>
#include <string>
#include "Parts.h"

namespace sy {

enum Kind { K_PCT, K_HZ, K_MS, K_ST, K_DB, K_CHOICE, K_INT, K_SEMI /* whole semitones, no sign */ };
enum Flag { F_STAGE = 1 /* offered to the host */, F_NOSTORE = 2 /* the player's, kept across sounds */ };

#define SY_DRIVES  "NONE|IDLE BURN|ION DRIVE|PLASMA COIL|AFTERBURNER|RAZOR WING|WARP FOLD|HYPERDRIVE|SUPERNOVA"
#define SY_FILTERS "SYRE|GROWL|SCREAM|LADDER"
#define SY_LANE(X, id, NAME, what) \
  X(id##_amt,  NAME,          "LANES", K_PCT, 0.f, 1.f, 0.f, nullptr, F_STAGE, "How much the " NAME " lane does: " what " At 0 % the lane is absent.") \
  X(id##_wild, NAME " WILD",  "LANES", K_PCT, 0.f, 1.f, 0.f, nullptr, F_STAGE, "From the " NAME " lane as drawn at 0 % to fully chaotic at 100 %; the chaos is fixed by the lane's seed, so it repeats.")

//  X(id, name, group, kind, lo, hi, default, choices, flags, hint)
#define SY_PARAMS(X) \
  X(wave,     "WAVE",        "PLAIN", K_PCT,  0.f, 1.f, 0.f, nullptr, F_STAGE, "From the saw at 0 % to the square at 100 %; the square is made from the saw and changes shape with pitch.") \
  X(tune,     "TUNE",        "PLAIN", K_ST, -12.f, 12.f, 0.f, nullptr, F_STAGE, "Tuning of the whole instrument in semitones. Shift moves it in tenths.") \
  X(cutoff,   "CUTOFF",      "PLAIN", K_PCT,  0.f, 1.f, 0.35f, nullptr, F_STAGE, "Where the filter rests, from dark to open.") \
  X(reso,     "RESONANCE",   "PLAIN", K_PCT,  0.f, 1.f, 0.6f, nullptr, F_STAGE, "How much the filter rings at its cutoff: the squelch.") \
  X(envmod,   "ENV MOD",     "PLAIN", K_PCT,  0.f, 1.f, 0.5f, nullptr, F_STAGE, "How far each note sweeps the filter open; at 0 % a little is left.") \
  X(decay,    "DECAY",       "PLAIN", K_MS,  60.f, 2000.f, 450.f, nullptr, F_STAGE, "How long the sweep of a normal note takes to fall; accented notes fall as ACCENT DECAY says. Acts from the next note.") \
  X(accent,   "ACCENT",      "PLAIN", K_PCT,  0.f, 1.f, 0.7f, nullptr, F_STAGE, "How much harder accented notes hit: louder, and with an extra push of the filter that builds up over accents in a row.") \
  X(sub,      "SUB",         "MORE",  K_PCT,  0.f, 1.f, 0.f, nullptr, F_STAGE, "A clean tone one octave below, under everything.") \
  X(beyond,   "BEYOND",      "MORE",  K_PCT,  0.f, 1.f, 0.f, nullptr, F_STAGE, "Takes the resonance past where the original stops, until the filter sings by itself.") \
  X(accdecay, "ACCENT DECAY","MORE",  K_MS,  60.f, 2000.f, 200.f, nullptr, 0,   "How long the sweep of an accented note takes; 200 ms is the original's short one.") \
  X(slidet,   "SLIDE TIME",  "MORE",  K_MS,  10.f, 400.f, 60.f, nullptr, 0,    "How fast a slide moves: two thirds of the way after this time, whatever the interval.") \
  X(soft,     "SOFT START",  "MORE",  K_PCT,  0.f, 1.f, 0.3f, nullptr, 0,      "How soft the start of each note is, from a hard click to a rounded start.") \
  X(notelen,  "NOTE LENGTH", "PLAY",  K_CHOICE, 0.f, 3.f, 0.f, "AS PLAYED|25 %|50 %|75 %", 0, "AS PLAYED follows the keys; the others cut every note to that part of a sixteenth at the song's tempo.") \
  X(accvel,   "ACCENT FROM", "PLAY",  K_INT,  1.f, 128.f, 110.f, nullptr, 0,   "Notes played at least this hard are accented; 128 switches accents by velocity off.") \
  X(legato,   "SLIDE BY OVERLAP","PLAY", K_CHOICE, 0.f, 1.f, 1.f, "OFF|ON", 0, "ON: a note that starts while another is held slides to it. Needs NOTE LENGTH AS PLAYED; otherwise use the SLIDE key or lane.") \
  X(bendrange,"BEND RANGE",  "PLAY",  K_SEMI, 0.f, 24.f, 2.f, nullptr, F_NOSTORE, "How far the pitch wheel bends, in whole semitones.") \
  X(volume,   "VOLUME",      "PLAY",  K_DB, -36.f, 6.f, 0.f, nullptr, F_NOSTORE, "The level of the whole instrument. At the very bottom it is OFF.") \
  X(plain,    "PLAIN",       "PLAY",  K_CHOICE, 0.f, 1.f, 0.f, "OFF|ON", 0,    "ON: lanes, drive, the other filters, placing and the five extras are all set aside, without losing their settings.") \
  X(drive,    "DIRT",        "DIRT",  K_PCT,  0.f, 1.f, 0.6325f, nullptr, F_STAGE, "How hard the drive is pushed, from clean at 0 %. Needs a DIRT ENGINE, the DIRT lane or GRUDGE. The bass below 150 Hz never goes through it. Acts from the next note.") \
  X(engine,   "DIRT ENGINE", "DIRT",  K_CHOICE, 0.f, 8.f, 0.f, SY_DRIVES, 0,   "The drive every note gets unless the DIRT lane gives it another: eight kinds, from soft to destroyed.") \
  X(filter,   "FILTER",      "DIRT",  K_CHOICE, 0.f, 3.f, 0.f, SY_FILTERS, 0,  "The filter every note gets unless the FILTER lane gives it another. SYRE is the plain one.") \
  X(room,     "ROOM",        "PLACE", K_PCT,  0.f, 1.f, 0.f, nullptr, F_STAGE, "How much of a room there is around the placed notes; far notes take more of it. Needs the PLACE or DISTANCE lane.") \
  X(phones,   "LISTENING ON","PLACE", K_CHOICE, 0.f, 1.f, 0.f, "HEADPHONES|SPEAKERS", F_NOSTORE, "HEADPHONES places notes around the head, behind included; SPEAKERS pans them, and behind is only duller.") \
  SY_LANE(X, la, "ACCENT", "how often its marked steps accent their note.") \
  SY_LANE(X, ls, "SLIDE",  "how often its marked steps slide into the next note.") \
  SY_LANE(X, lo, "OCTAVE", "how often its steps move their note up or down by octaves; never above C3.") \
  SY_LANE(X, lp, "PLACE",  "how far its steps move each note from the centre: left, right, in front, behind.") \
  SY_LANE(X, ld, "DIRT",   "how much of its steps' own drive each note gets.") \
  SY_LANE(X, lf, "FILTER", "up to 40 % more and more steps take their own filter, from there all do; their cutoff and resonance offsets grow all the way.") \
  SY_LANE(X, lx, "DISTANCE", "how far its steps move each note between close, dry and clear, and far, muffled and in the room.") \
  X(restart,  "RESTART",     "LANES", K_CHOICE, 0.f, 6.f, 4.f, "NEVER|AFTER A PAUSE|1 BAR|2 BARS|4 BARS|8 BARS|16 BARS", 0, "When the lanes go back to their first step: never, after a pause of a bar, or every so many bars of the song.") \
  X(carry,    "CARRY",       "EXTRAS", K_PCT, 0.f, 1.f, 0.f, nullptr, F_STAGE, "Under a slide, the place, the drive and the filter glide to the next note too, not only the pitch.") \
  X(grudge,   "GRUDGE",      "EXTRAS", K_PCT, 0.f, 1.f, 0.f, nullptr, F_STAGE, "Each pitch remembers how often it was hit and accented; the one you lean on gets angrier.") \
  X(reply,    "REPLY",       "EXTRAS", K_PCT, 0.f, 1.f, 0.f, nullptr, F_STAGE, "An echo of notes, not of sound: a second voice plays them again later, softer and further away.") \
  X(replytime,"REPLY AFTER", "EXTRAS", K_CHOICE, 0.f, 5.f, 2.f, "1/16|1/8|3/16|1/4|1/2|1 BAR", 0, "How long after a note its reply comes.") \
  X(replies,  "REPLIES",     "EXTRAS", K_INT, 1.f, 4.f, 1.f, nullptr, 0,       "How many times each note is answered.") \
  X(replygap, "REPLY WHEN",  "EXTRAS", K_CHOICE, 0.f, 1.f, 0.f, "IN THE GAPS|ALWAYS", 0, "IN THE GAPS: a reply is left out when a played note is sounding.") \
  X(drain,    "BATTERY DRAIN","EXTRAS", K_PCT, 0.f, 1.f, 0.f, nullptr, F_STAGE, "As the battery runs down it misremembers accents, octaves and lane steps, the same way each time.") \
  X(after,    "AFTERIMAGE",  "EXTRAS", K_PCT, 0.f, 1.f, 0.f, nullptr, F_STAGE, "When a note begins, the last note's filter goes on ringing underneath for a moment.") \
  X(morph,    "MORPH",       "PLAY",  K_PCT, 0.f, 1.f, 0.f, nullptr, F_STAGE | F_NOSTORE, "How far the sound has gone towards the one beside it: every knob glides there, choices change over on the way one by one, the lanes half way. At 0 % the loaded sound plays as it is.")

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
bool  parseValue (int i, const char* text, float& value);

//  Reserved keys (MIDI notes 0-11).  Held while a note starts, they mark it.  (ACCENT and SLIDE also count when they
//  arrive just after the note at the same instant; the others must be down first.)
enum Marker { M_ACCENT = 0, M_SLIDE, M_OCTDOWN, M_OCTUP, M_RESTART, M_HOLD, M_CLEAN, M_REPLY, NUM_MARKERS = 12 };

// ---------------------------------------------------------------- the lanes
enum Lane { L_ACCENT, L_SLIDE, L_OCTAVE, L_PLACE, L_DIRT, L_FILTER, L_DIST, NUM_LANES };
enum { MAX_STEPS = 32 };
/*  What a step holds:  ACCENT, SLIDE: a = 0 or 1.   OCTAVE: a = -2..2.   PLACE: a = left -1 .. right +1, b = behind -1 ..
    in front +1.   DISTANCE: a = 0 close, dry and clear .. 1 far, muffled and in the room (the direction stays the PLACE lane's).   DIRT: a = engine 0 (none) .. 8, b = how much 0..1 (squared inside, like the DIRT knob).   FILTER: a = 0 (the FILTER setting) or 1..4 (SYRE, GROWL, SCREAM, LADDER), b = cutoff -1..1 (1.2
    octaves each way), c = resonance -1..1.                                                                           */
struct LaneData { int len = 16; uint32_t seed = 1; float a[MAX_STEPS] = {}, b[MAX_STEPS] = {}, c[MAX_STEPS] = {}; };
const char* laneName (int lane);

struct NoteFx { float px = 0, py = 0.35f; int eng = 0; float dirt = 0; int filt = 0; float fcut = 0, fres = 0; };

struct DiodeLadder {
    void   prepare (double sampleRate);
    void   reset();
    void   set (double peakHz, double k, double singTune = 0);   // where it rings, how much (kCrit = sings); singTune 1 = tuned so that it SINGS there
    double tick (double in);
    static double kCrit();
    static double peakRatio();
    static double kSing (double peakHz, double* ratio = nullptr);
    double sr = 384000, g = 0.01, k = 0, s1 = 0, s2 = 0, s3 = 0, s4 = 0, sh = 0, gh = 0, y4 = 0;
};

struct Meter {
    float outPeak = 0, env = 0, amp = 0, accentCharge = 0, cutoffHz = 0, pitch = 0;
    int   note = -1; bool gate = false, accent = false, sliding = false;
    int   laneStep[NUM_LANES] = {}; long noteCount = 0;
    float placeX = 0, placeY = 0.35f, anger = 0, replyAmp = 0; int engine = 0, filter = 0; float grudge[12] = {};
    float scope[256] = {}; int scopePos = 0;
};

struct FiltSlot { int type = 0; DiodeLadder d; Korg35 k; MoogLadder m; };
struct DirtSlot { int eng = 0; float mem = 0; };

struct Voice {
    bool  gate = false, accentOn = false; int note = -1; float level = 1;
    double pitchNow = 36, pitchTarget = 36, phase = 0, subPhase = 0;
    double meg = 0, megS = 0, megTau = 0.5, cap = 0, veg = 0, ampS = 0, gateTimer = -1, hp1 = 0, hp2 = 0, cut = 300;
    FiltSlot fs[2]; DirtSlot ds[2]; double xf = 1, xfStep = 1;             // slot 0 = this note's, slot 1 = the one before, while xf < 1
    NoteFx fx; double dirtS = 0, fcutS = 0, fresS = 0, pxS = 0, pyS = 0.35, glideA = 1, anger = 0;
    double sp1 = 0, sp2 = 0, sp3 = 0, sp4 = 0, sp5 = 0, sp6 = 0, pl1 = 0, pl2 = 0;
    double ghostHz = 0, ghostEnv = 0, gb1 = 0, gb2 = 0;                    // AFTERIMAGE: the last note's filter, still ringing
    std::vector<float> ring; Placer place; long idle = 1 << 20;
};

class Engine {
public:
    void  prepare (double sampleRate);
    void  reset();
    int   latency() const { return latencySamples; }
    void  setParam (int i, float norm);
    void  setParamValue (int i, float value);
    float paramValue (int i) const { return v[i]; }
    void  noteOn (int note, float velocity01);              // call between process() calls for sample-exact notes
    void  noteOff (int note);
    void  pitchBend (float minusOneToOne) { bend = minusOneToOne; }
    void  sustain (bool down);
    void  snap() { snapNext = true; }                        // the next block starts at the values as set: no glide (a new sound)
    double tailSeconds() const;                             // how long it can go on sounding after the last key, as set now
    void  letGo();                                          // every key and the pedal up; replies still to come come, the wheel stays
    void  takeHands (const Engine& o) { std::copy (o.marker, o.marker + NUM_MARKERS, marker); pedal = o.pedal; bend = o.bend; }     // what is held now, but no note
    void  allNotesOff();                                    // also lets go of the pedal and centres the wheel
    void  setTransport (double bpm, double ppq, bool playing);
    void  process (float* L, float* R, int n);
    const Meter& meter() const { return m; }
    //  The lanes are saved state, not parameters.
    LaneData& lane (int i) { return lanes[i < 0 ? 0 : (i >= NUM_LANES ? NUM_LANES - 1 : i)]; }
    std::string getState() const;                           // text; not for the audio thread
    bool  setState (const std::string&);
    void  restartLanes() { noteIdx = 0; }
    static int benchBreak;   // benches only: 1 = the accent charge forgets between notes, 2 = no soft start (clicks), 4 = envelopes held

private:
    void  startNote (Voice& vc, int note, bool accent, bool slideIn, const NoteFx& fx, double anger);
    void  gateOff();
    void  checkRestart();
    void  evalNote (long idx, int pitch, bool& acc, bool& slide, int& oct, NoteFx& fx) const;
    float tickVoice (Voice& vc, bool isReply, double& unused, double* low);   // one sample at the song rate: its high part returned, its centred part added to low[]
    float decimate (const std::vector<float>& ring, int pos) const;
    double sr = 48000; int os = 8, latencySamples = 0;
    float v[NUM_PARAMS];
    LaneData lanes[NUM_LANES];
    int   held[16]; int nHeld = 0; bool marker[NUM_MARKERS] = {}; bool pedal = false, pedalHolds = false;
    int   sinceNoteOn = 1 << 20; bool slideOut = false; int pedalNote = -1;
    //  what is thrown by hand, a controller or the host glides there in about 5 ms (VOLUME, SUB, CUTOFF, RESONANCE)
    double volS = 1, subS = 0, cutS = 0.35, resS = 0.6; bool snapNext = true;
    double tempo = 120, bend = 0, ppqNow = 0; bool playing = false; long lastBar = -1; double silentFor = 0;
    long  noteIdx = 0;
    Voice main, rep;
    struct Pending { double due; int note; bool accent; long idx; float level; bool used; bool asked; } pend[256]; int nPend = 0;
    double now = 0; float grudgeMem[128];
    float trim[NUM_ENGINES][9];
    std::vector<float> fir, ringC; int ringPos = 0, firLen = 0;
    Room room;
    Meter m;
    bool isPlain() const { return v[p_plain] > 0.5f; }
};

} // namespace sy
