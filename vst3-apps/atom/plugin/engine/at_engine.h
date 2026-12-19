#pragma once

// ATOM — the engine. Plain C++17, no JUCE, so the bench can measure it.
//
// A tom is two heads on a shell, and the air in the shell couples them. Hit
// the batter and its fundamental does not ring on its own: it shares its
// energy with the resonant head through that air spring, and the pair rings
// as two NORMAL MODES. One is the two heads moving the same way (the air
// barely squeezed: the lower note, radiating like a dipole, long), the other
// the two breathing in and out together (the air squeezed: higher, radiating
// like a monopole, short). Their frequencies, how much of each the
// microphone hears, and how fast each dies all come from solving that
// two-mass system at the hit; RESO (the resonant head's tuning) and BLOOM
// (how much of it there is) are its two inputs. What a drummer hears as the
// tom's "bloom", the note bending down as it rings, and the long sustain
// when both heads are tuned alike, fall out of it.
//
// Signal path, all synthesised:
//
//   [ at 4x the host rate ]
//   VOICES (six)   HEAD   the coupled (0,1) pair and the batter's Bessel
//                         overtones, weighted by where it is struck; or the
//                         electronic oscillator (SKIN blends the two)
//                  SHELL  the wooden shell's modes, scaled to the drum
//                  STICK  the click; on a rim shot the shell speaks
//                  NOISE  the drum machines' tuned noise burst
//                  BUZZ   the snare wires across the kit, buzzing along
//   GRIT, TRANSIENT, ROOM, GATE, DRIVE, COLOUR     (Snare Tactics' chain)
//   2 x half-band decimation
//   [ at the host rate ]
//   COMP, ECHO, LEVEL, soft ceiling
//
// Six drums, 10" to 18": each a different size, so a different pitch (TUNE,
// then SPREAD semitones per step), decay and shell. Mono up to the echo.
//
// Real-time rules: prepare() allocates, process() never does.

#include <array>
#include <atomic>
#include <cstdint>
#include <vector>

#include "at_params.h"

namespace at
{

constexpr int kOS = 4;

//==============================================================================
struct HalfBand      // 63-tap windowed-sinc polyphase half-band (Battlestar's)
{
    static constexpr int TAPS = 63, PH = 32, MASK = PH - 1;
    std::array<float, PH> ge {}, go {}, dnE {}, dnO {};
    int dnW = 0;
    void design();
    void clear() { dnE.fill (0.0f); dnO.fill (0.0f); dnW = 0; }
    inline float down (float a, float b)
    {
        dnE[(size_t) dnW] = a;
        dnO[(size_t) dnW] = b;
        float s = 0.0f;
        for (int k = 0; k < PH; ++k)
            s += ge[(size_t) k] * dnE[(size_t) ((dnW - k) & MASK)]
               + go[(size_t) k] * dnO[(size_t) ((dnW - k - 1) & MASK)];
        dnW = (dnW + 1) & MASK;
        return s;
    }
};

struct Svf            // TPT state-variable filter
{
    float g = 0, k = 1.414f, a1 = 0, a2 = 0, a3 = 0, ic1 = 0, ic2 = 0;
    void set (float fc, float fs, float q);
    void clear() { ic1 = ic2 = 0.0f; }
    inline void tick (float x, float& lp, float& bp)
    {
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        lp = v2; bp = v1;
    }
    inline float hp (float x)
    {
        float lp, bp; tick (x, lp, bp);
        return x - k * bp - lp;
    }
    inline float lpOnly (float x) { float lp, bp; tick (x, lp, bp); return lp; }
};

constexpr int kModes = 10;     // batter overtones (index 0 unused: the pair is the fundamental)
constexpr int kShell = 3;

//  The coupled (0,1) pair, solved at the hit (also used by the panel and the
//  bench). Ratios are to the batter's own frequency.
struct Pair
{
    int   n = 1;                     // 1: the batter alone; 2: two normal modes
    float ratio[2] { 1.0f, 1.0f };   // frequency / batter frequency
    float amp[2]   { 1.0f, 0.0f };   // what a microphone over the batter hears
    float decayMul[2] { 1.0f, 1.0f };// x DECAY: radiation makes the breathing mode short
};
Pair solvePair (float resoSemis, float bloom);

struct Voice
{
    bool   on = false;
    int    artic = ART_TOM;
    int    drum = 1;
    double t = 0.0;
    float  f0 = 175.0f;        // the batter's settled frequency for this hit
    double pe = 1.0;           // pitch envelope (DROP)
    float  glide = 0.0f;       // semitones of tension glide at full amplitude
    float  tens = 0.0f;        // TENSION: more glide, following the energy (amplitude squared)
    // the pair, and the oscillator (shares phase 0)
    double phP[2] {};
    double eP[2] {}, kP[2] {};
    float  aP[2] {}, rP[2] {};
    int    nP = 1;
    float  aSum = 1.0f;
    double phO = 0.0, eOsc = 1.0, kOsc = 1.0;
    // batter overtones
    double phM[kModes] {};
    double me[kModes] {}, meK[kModes] {};
    float  mAmp[kModes] {}, mRatio[kModes] {};
    float  velGain = 1.0f, stickVel = 1.0f, dropVel = 1.0f;
    float  bodyAmt = 1.0f, sizeTrim = 1.0f;
    // stick and shell
    Svf    sHp;
    double stE = 1.0, stK = 1.0, shE[kShell] {}, shK[kShell] {}, shPh[kShell] {};
    float  shF[kShell] {}, shA[kShell] {}, stBlipF = 4000.0f, shellAmt = 0.0f, stickAmt = 0.0f, rimAmt = 0.0f;
    double stPh = 0.0;
    // noise
    Svf    nBp;
    double nE = 0.0, nK = 1.0;
    float  nAmp = 0.0f, nNorm = 1.0f;
    // buzz
    Svf    bHp, bLp;
    float  bAmp = 0.0f;
    // highs: the head's dense upper modes (HIGHS)
    Svf    hHp, hLp;
    double hE = 0.0, hK = 1.0;
    float  hAmp = 0.0f, hNorm = 1.0f;
    // the attack (261217.2): the stick's contact, the (1,1) halves, the overtones' own bend
    double tc = 0.0;           // contact length, oversampled samples (0: an instant tap)
    double stTp = 0.0;         // with a contact: when the click's burst peaks, samples
    Svf    sLp;                // with a contact: the burst's top, darker the longer the contact (261217.4)
    float  noiseTop = 0.0f;    // with a contact: the top of the click's burst and of HIGHS, Hz (0: as before)
    double phS = 0.0;          // phase of the (1,1) mode's upper half
    float  sLo = 1.0f, sHi = 1.0f;
    bool   split = false;
    float  otBend = 0.0f;
    uint32_t rng = 1;
    // steal
    float  choke = 1.0f, chokeStep = 0.0f;
};

//==============================================================================
class Engine
{
public:
    static constexpr int kAudible = 6, kSlots = 8;   // 6 heard; 2 spare so a steal can fade

    void prepare (double sampleRate, int maxBlock);
    void reset();

    //  a hit, applied at the start of the next sample rendered. The note is
    //  read through KEYS; noteOnDrum plays a given drum (the panel, Beetmachine
    //  does not need it), -1 = the TOM the panel has selected.
    void noteOn (int note, float velocity01);
    void noteOnDrum (int drum, int artic, float velocity01);

    void setTempo (double bpm);
    void process (const Params& p, float* left, float* right, int n);

    static constexpr int kDecimatorLatency = 23;
    int latencySamples() const { return kDecimatorLatency + laN; }
    double sampleRate() const { return fs; }

    float meterPeak() const  { return mPeak.load (std::memory_order_relaxed); }
    float meterGrDb() const  { return mGr.load (std::memory_order_relaxed); }
    int   hitCount() const   { return hits.load (std::memory_order_relaxed); }
    int   lastDrum() const   { return lastDrumHit.load (std::memory_order_relaxed); }

    static void renderHit (const Params& p, double sampleRate, int drum, int artic, float vel,
                           std::vector<float>& out, int n);

    //  the settled pitch of a drum under these settings (the panel, the bench)
    static float drumHz (const Params& p, int drum);
    //  how much longer than DECAY a drum rings (its size)
    static float drumDecayMul (int drum);

    // bench taps
    float lastPitchHz() const { return lastPitch; }
    //  voices sounding, and those heard (not fading out); drum -1: all drums
    int voicesOn() const { int n = 0; for (auto& v : voices) n += v.on ? 1 : 0; return n; }
    int voicesHeard (int drum = -1) const
    { int n = 0; for (auto& v : voices) n += (v.on && v.chokeStep == 0.0f && (drum < 0 || v.drum == drum)) ? 1 : 0; return n; }
    double echoSeconds() const { return echoT; }
    static float driveTrimFor (int engine, float drive);
    static inline bool benchSteady = false;
    //  bench only: no tension glide, so what RESO does to the note can be heard on its own
    static inline bool benchNoGlide = false;
    //  CONTACT's burst is low-passed at contactLpK / (contact in ms) Hz (261217.4): a longer, softer contact is darker
    static inline double contactLpK = 8000.0;

    //  what a note means under KEYS: the drum (-1 = TOM), and the pitch factor
    static int drumFor (int keys, int note);

private:
    void startVoice (int drum, int artic, float vel, float keyMul);
    void renderOS (const Params& p, float* os4);

    double fs = 48000.0, fo = 192000.0;

    Params P;
    std::array<Voice, kSlots> voices;
    uint32_t hitSeed = 0;

    double gritPh = 1.0;
    float  gritHeld = 0.0f;

    float tFA = 0, tSA = 0, tFR = 0, tSR = 0;
    float aFA = 0, aSA = 0, aRelA = 0, aFR = 0, aSR = 0;

    static constexpr int kLines = 8;
    std::array<std::vector<float>, kLines> line;
    std::array<int, kLines> len {}, pos {};
    std::array<float, kLines> dampZ {};
    std::array<std::vector<float>, 2> ap;
    std::array<int, 2> apLen {}, apPos {};
    bool roomLive = false;

    double sinceHit = 1.0e12;
    float  gateEnv = 0.0f;

    float driveSm = 0.0f, colourSm = 1.0f, roomSm = 0.0f;
    double adaaPrev = 0.0;
    Svf   colourLp;
    int   coefTick = 0;

    HalfBand hb1, hb2;

    std::vector<float> dqVal;
    std::vector<long long> dqIdx;
    int dqMask = 0, holdN = 1;
    std::vector<float> laBuf;
    int laN = 0, laPos = 0;
    long long dqHead = 0, dqTail = 0, cTick = 0;
    float compG = 0.0f;

    std::array<std::vector<float>, 2> eBuf;
    int eLen = 0, eW = 0;
    double bpm = 120.0, echoT = 0.375, echoTSm = 0.375, wowPh = 0.0;
    float eHpZ[2] {}, eLpZ[2] {}, echoSm = 0.0f;
    bool echoLive = false;

    bool  fresh = true;
    float levelSm = 1.0f;

    struct Pending { int drum; int artic; int note; float vel; };
    std::array<Pending, 16> pend {};
    int numPend = 0;

    float lastPitch = 0.0f;
    std::atomic<float> mPeak { 0.0f }, mGr { 0.0f };
    std::atomic<int>   hits { 0 }, lastDrumHit { -1 };
};

//==============================================================================
float driveShape (int engine, float x, float k);
float driveADAA  (int engine, float x, double xPrev, float k);
float driveMaxFor (int engine);
const char* driveEngineName (int engine);

const char* noteName (float hz, char* buf, int bufLen);

//  the batter's overtones: ratio to the fundamental, and whether a centre
//  strike excites it (axisymmetric, the (0,n) modes)
extern const float kModeRatio[kModes];
extern const bool  kModeAxis[kModes];

} // namespace at
