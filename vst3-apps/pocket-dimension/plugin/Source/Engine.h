#pragma once
/*  POCKET DIMENSION - the sound engine. Plain C++17, no JUCE.

    A note is a journey: noteOn starts an EVENT that travels a path from 0 to 1.
    Four curves on that path (pitch, colour, filter, place) move one general
    voice: two banks of partials that bend each other, grain, a network of
    resonances, a filter, drive. What it throws goes into one shared echo and
    one shared room.

    Threads: setParam, setCurve and the getters may be called from any thread;
    everything else belongs to the audio thread. process() neither allocates
    nor locks.                                                               */
#include <atomic>
#include <memory>
#include <vector>
#include <string>
#include "Params.h"
#include "Dsp.h"
#include "Fx.h"

namespace pd {

constexpr int MAX_VOICES = 16;            // events that may sound
constexpr int SLOTS      = 24;            // plus those fading out after being replaced
constexpr int CURVE_N    = 256;
constexpr int MAX_POINTS = 24;
constexpr int TICK       = 16;            // control steps, in output samples (0.33 ms)
constexpr int MAX_PART   = 80;
constexpr int NLIFE      = 12;
constexpr int MAX_MODES  = 24;

enum CurveId { C_PITCH, C_COLOUR, C_FILTER, C_PLACE, NUM_CURVES };
struct CurvePoint { float t, v; };        // t 0..1, v -1..1; 0 = where the event arrives

struct Transport { double bpm = 120; double ppq = 0; bool playing = false; double beatsPerBar = 4, barAt = 0; };        // quarter notes; barAt: where a bar of this song begins

//  What a panel needs to draw what is sounding.
struct EventView { int id = 0, note = 0; bool held = false; float t = 0, pitch = 0, colour = 0, place = 0, away = 0, level = 0, thrown = 0; };
struct Meter {
    int numEvents = 0; EventView ev[SLOTS];
    float dry = 0, echo = 0, space = 0, outL = 0, outR = 0;
    float scope[256] = {};                // the last output, one value per 8 samples
};

struct Sound { const char* name; const char* group; const char* text; int seed; const char* values; };     // seed: which of its possible insides it has
const std::vector<Sound>& sounds();

struct ShapeTables { float t[6][CURVE_N + 2]; ShapeTables(); };
const ShapeTables& shapes();

struct Bank {
    int n = 0, copies = 1, harm = 48;
    alignas (32) float ph[MAX_PART], inc[MAX_PART], dinc[MAX_PART], aL[MAX_PART], aR[MAX_PART], dL[MAX_PART], dR[MAX_PART], w[MAX_PART];
    alignas (16) float log2h[MAX_PART], h[MAX_PART], jit[MAX_PART], det[MAX_PART], scat[MAX_PART], lw1[MAX_PART], lw2[MAX_PART], pan[MAX_PART], corner[5][MAX_PART];
    int active = 0;
};

struct Voice {
    bool on = false, held = false, sustained = false, ending = false, stolen = false, fresh = true;
    int id = 0, note = 60; float vel = 1; uint32_t seedKey = 1, seedHit = 1; Rng rng;
    long long age = 0;
    // the way
    double t = 0, dtFree = 0; bool landing = false; double beatStart = 0, beatEnd = 0, tBase = 0, grid = 1; int stayDir = 1; bool stayDone = false;
    double lenBeats = 0; double stayTo = 1; float staySpeed = 1; int stayN = 0;
    float time = 0, fade = 1, fadeStep = 0;
    int tickLeft = 0, tickNo = 0;
    // moving values
    float life[NLIFE] = {}; double lifePh[NLIFE] = {}; int lifeK[NLIFE] = {}; float lifeA[2][NLIFE] = {}, lifeB[2][NLIFE] = {};
    double ripPh = 0; int ripN = 0; float ripV = 0, ripD = 1, ripT = 1;
    Bank b[2];
    float m1 = 0, m2 = 0, h1[3] = {}, h2[3] = {}, lpk1 = 1, lpk2 = 1;
    // ramped per tick: value and step
    enum { R_L1, R_L2, R_RING, R_FOLD, R_FOLDN, R_PRE, R_POST, R_GLEV, R_GBODY, R_GOSC, R_BDRY, R_BWET, R_BCOMB, R_HEAT, R_HEATN, R_G1, R_G2,
           R_K, R_FFB, R_FDEL, R_CDEL, R_CFB, R_PLL, R_PLR, R_PRL, R_PRR, R_FARLP, R_TE, R_TS, R_PM12, R_PM21, R_SELF, R_CLL, R_CLR, R_CLW, R_CLF, NR };
    alignas (32) float r[(NR + 7) & ~7], dr[(NR + 7) & ~7];
    // grain: four resonant filters used in turn, one per speck
    alignas (16) float gz1[4], gz2[4], gg[4], gk[4], ga[4], gpL[4], gpR[4], gNorm[4]; int gNext = 0; float gProb = 0, gAmp = 0, gWait = 0, gcol = 2000, gOscLp = 0;
    // body
    alignas (32) float mzr[MAX_MODES], mzi[MAX_MODES], mc[MAX_MODES], ms[MAX_MODES], mg[MAX_MODES], mL[MAX_MODES], mR[MAX_MODES], mrat[3][MAX_MODES], mrnd[MAX_MODES], mlife[MAX_MODES];
    int modes = 16;
    std::vector<float> comb, fcomb; int cw = 0; float combLp[2] = {}, bodyPrev[2] = {};
    // fold, filter, heat states (lanes 0,1 = left, right)
    alignas (16) float foldPrev[4], s1[4], s2[4], s3[4], s4[4], dcx[4], dcy[4], farZ[4];
    int fmode = 0, hpos = 1; bool hot = false; float hotMix = -1;         // -1 until the first sample
    alignas (16) float hx[4][4], hs[8][4]; int hw = 0;          // HEAT: driven input, and its stream at twice the inner rate
    std::vector<float> cl; bool clings = false; double clPh = 0;
    int riftRun = -1; float riftHalf = 0; int riftPhase = 0;
    double wanPh[4] = {}; float wan[4] = {};
    //  FAMILY: what this key's relative does to every value, and the values it ends up with
    bool related = false; float keySt = 0, even = 1, most = 0, held1 = 1; float mulBy[NUM_PARAMS + 8], addTo[NUM_PARAMS + 8], own[NUM_PARAMS + 8];
    EventView view;
};

class Engine {
public:
    Engine();
    void prepare (double sampleRate, int maxBlock);
    void reset();                                        // silence at once, all state back to the start
    int  latency() const { return os == 2 ? 15 : 0; }
    double sampleRate() const { return sr; }

    void  setParam (int id, float realValue);            // real units, see SPECS
    float getParam (int id) const { return p[id].load (std::memory_order_relaxed); }
    void  setCurve (int which, const CurvePoint* pts, int n);   // used when that curve's shape is DRAWN
    int   getCurve (int which, CurvePoint* out) const;          // returns the number of points
    float curveAt  (int which, float t) const;                  // what the panel draws, amount not included
    bool  loadSound (int index);                                // every value the sound does not name goes to its default; VOLUME stays
    bool  loadValues (const char* text);

    //  FAMILY. Kept keys and the blood are state, not parameters. Any thread.
    std::string family() const;                                 // the blood and the kept keys, in the words of the state
    void     setFamily (const std::string&);
    void     newBlood();                                        // draws every key again that is not kept
    void     keep (int note, bool yes);                         // a kept key stays this relative, at the KINSHIP it was kept with
    bool     kept (int note) const { return pinned[note & 127].load() != 0; }
    void     setSeed (uint32_t s) { soundSeed.store (s); }
    //  a sound made ready beforehand, so that the audio thread can change to it: take neither allocates nor waits
    struct Ready;
    void     give (Ready&) const;
    void     take (const Ready&);                               // VOLUME stays
    std::string saveState() const;                              // everything: values, curves, seed, blood, kept keys
    bool     loadState (const std::string&);

    void setTransport (const Transport&);
    void noteOn (int note, float velocity);
    void noteOff (int note);
    void bend (float semitones)   { bendTarget = semitones; }
    void wheel (float v)          { wheelTarget = clampf (v, 0, 1); }     // pushes COLOUR
    void sustain (bool down);
    void allNotesOff();                                         // lets go of everything, the pedal too
    void process (float* L, float* R, int n);

    int  activeVoices() const;
    bool silent() const;                                        // nothing sounding, tails under -100 dB
    void meter (Meter& out) const;
    double beatNow() const { return beat; }

    // for the bench only
    bool benchFreeze = false;                                   // holds every path at benchT
    float benchT = 1;

private:
    struct CurveData { int n = 0; CurvePoint pt[MAX_POINTS]; float tab[CURVE_N + 1]; };
    double sr = 48000, osr = 96000; int os = 2;
    std::atomic<float> p[NUM_PARAMS]; float knob[NUM_PARAMS], cur[NUM_PARAMS + 8] = {}; /* smoothed; after the front controls */ std::atomic<bool> snap { true };
    CurveData curves[NUM_CURVES][2]; std::atomic<int> curveIx[NUM_CURVES];
    std::unique_ptr<Voice[]> v;
    struct Pending { int note; float vel; bool up; } pend[32]; int nPend = 0;
    std::atomic<uint32_t> soundSeed { 57 }, blood { 1 }, pinSeed[128]; std::atomic<int> pinned[128]; std::atomic<float> pinKin[128];
    Rift rift; std::vector<float> riftL, riftR;
    int nextId = 1; uint32_t hits = 0; bool pedal = false;
    Transport tr; double beat = 0; float bendTarget = 0, bendNow = 0, wheelTarget = 0, wheelNow = 0;
    int tickLeft = 0, riftAt = 0; std::vector<float> bus;                   // six channels at the inner rate
    Decimator6 dec; Echo echo; Space space; Biquad2 lc1, lc2;
    float duckD = 1, duckT = 1, fxPeak = 0; int fxQuiet = 1 << 30; float outGain = 1, espaceNow = 0, elevNow = 0, slevNow = 0, fbNow = 0, crossNow = 0, shimNow = 0;
    float lastLow = 0, lastHigh = 0; int lastStep = -1; float lastLc = 0;
    float mDry = 0, mEcho = 0, mSpace = 0, mL = 0, mR = 0; float scope[256] = {}; int scopeW = 0, scopeC = 0;

    template <int A> float curveValT (int which, int shape, float bend, float t, uint32_t seed) const;
    void frontControls();
    void engineTick (bool first);
    bool start (int note, float vel, bool up = false);
    void release (Voice&);
    void relate (Voice&, uint32_t seed, float kin);
    float guess (const float* values, float keySt, uint32_t seed) const;
    void askRift (Voice&);
    float held (float pitch) const;
    void beginEnd (Voice&, float seconds);
    template <int A> void voiceTickT (Voice&);
    template <int A> void bankTickT (Voice&, int which, float shape, float spread, float detune, const float* groupPitch, float baseLog2, float indexBw, float width, float edge, float lifeAmt, float syncAmt, float f1, float sizeRatio);
    template <int A> void renderVoiceT (Voice&, float* out, int n);
    void setupBank (Voice&, int which, int copies);
    double linesBeats (int land) const;
    double lineAfter (double from, double grid, double room) const;      // the first line with at least that much room before it
};

struct Engine::Ready { float v[NUM_PARAMS]; CurveData c[NUM_CURVES]; uint32_t seed = 57, blood = 1; };
const std::vector<Engine::Ready>& readySounds();                // the factory sounds, each as a fresh engine has it

} // namespace pd
