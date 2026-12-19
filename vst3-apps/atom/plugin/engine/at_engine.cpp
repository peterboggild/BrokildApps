#include "at_engine.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>

namespace at
{

namespace
{
    constexpr double PI  = 3.14159265358979323846;
    constexpr float  LN60 = 6.9077553f;         // ln(1000): -60 dB

    inline float clampf (float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }
    inline float lerpf  (float a, float b, float t)   { return a + (b - a) * t; }
    inline float db2lin (float db) { return std::pow (10.0f, db * 0.05f); }
    inline float smooth01 (float x) { x = clampf (x, 0.0f, 1.0f); return x * x * (3.0f - 2.0f * x); }

    /*  sin(2 pi x), any x: folded to a quarter wave, summed to y^11, error
        under 4e-8 (Kickstart's). A tom at 4x runs a dozen of these per
        voice, and std::sin costs several times as much. */
    inline float sin2pi (double x)
    {
        double r = x - std::floor (x + 0.5);
        if (r > 0.25)       r = 0.5 - r;
        else if (r < -0.25) r = -0.5 - r;
        const double y = 2.0 * PI * r, y2 = y * y;
        return (float) (y * (1.0 + y2 * (-1.0 / 6.0 + y2 * (1.0 / 120.0 + y2 * (-1.0 / 5040.0
                         + y2 * (1.0 / 362880.0 + y2 * (-1.0 / 39916800.0)))))));
    }

    //  IEEE-exact identity below 0.9 of the limit, asymptotic above (the fleet's)
    inline float ceilSoft (float x, float lim = 1.0f, float knee = 0.90f)
    {
        const float t = knee * lim;
        const float a = std::abs (x);
        if (a <= t) return x;
        const float over = (a - t) / (lim - t);
        const float y = t + (lim - t) * std::tanh (over);
        return x < 0.0f ? -y : y;
    }

    inline float wavefold (float x)
    {
        float t = std::fmod (x + 1.0f, 4.0f);
        if (t < 0.0f) t += 4.0f;
        t -= 1.0f;
        return t > 1.0f ? 2.0f - t : t;
    }

    //  one oscillator of the electronic pair: sine -> triangle -> rounded square
    inline float waveOf (double ph, float s, float wave)
    {
        if (wave <= 0.0f) return s;
        const double q = ph - std::floor (ph);
        const float tri = (float) (q < 0.25 ? 4.0 * q : (q < 0.75 ? 2.0 - 4.0 * q : 4.0 * q - 4.0));
        if (wave <= 0.5f) return lerpf (s, tri, wave * 2.0f);
        const float sq = std::tanh (4.0f * s) * 1.0006711504f;   // 1/tanh(4)
        return lerpf (tri, sq, (wave - 0.5f) * 2.0f);
    }

    struct DriveDef { const char* name; float driveMax; float character; };
    constexpr DriveDef kDrive[NUM_DRIVE_ENGINES] =
    {
        { "IDLE BURN",  10.0f, 0.55f },
        { "HYPERDRIVE",  8.0f, 0.45f },
        { "RAZOR WING", 24.0f, 0.70f },
        { "SUPERNOVA",  14.0f, 0.50f },
    };

    inline double logcosh (double u) { u = std::abs (u); return u + std::log1p (std::exp (-2.0 * u)) - 0.6931471805599453; }

    constexpr int TRIM_PTS = 17;

    struct TrimTable
    {
        float t[NUM_DRIVE_ENGINES][TRIM_PTS];
        /*  Measured, never typed: each engine's own shaper over a tone at three
            levels, averaged in the log domain, so turning DRIVE up changes the
            character and not the loudness. A tom's energy sits between a kick's
            and a snare's; the reference tone is 200 Hz, as in Snare Tactics. */
        TrimTable()
        {
            const float REF[3] = { 0.15f, 0.35f, 0.70f };
            for (int e = 0; e < NUM_DRIVE_ENGINES; ++e)
                for (int d = 0; d < TRIM_PTS; ++d)
                {
                    const float drive = (float) d / (TRIM_PTS - 1);
                    const float k = 1.0f + drive * kDrive[e].driveMax;
                    double logSum = 0.0;
                    for (float a : REF)
                    {
                        double acc = 0.0;
                        const int N = 4800;
                        for (int n = 0; n < N; ++n)
                        {
                            const float x = a * sin2pi (200.0 * n / 48000.0);
                            const float y = driveShape (e, x, k);
                            acc += (double) y * y;
                        }
                        const double r = std::sqrt (acc / N);
                        logSum += std::log (std::max (1.0e-4, a * 0.70710678 / std::max (1.0e-6, r)));
                    }
                    t[e][d] = clampf ((float) std::exp (logSum / 3.0), 0.02f, 8.0f);
                }
        }
    };

    const TrimTable& trims()
    {
        static const TrimTable tt;
        return tt;
    }

    double antiderivative (int e, double u, double a)
    {
        switch (e)
        {
            case ENG_RAZOR:
                return (1.0 - a) * logcosh (u) + a * (std::abs (u) <= 1.0 ? 0.5 * u * u : std::abs (u) - 0.5);
            case ENG_IDLE:
            {
                const double s = 0.6 + 0.4 * a;
                const double ft = u >= 0.0 ? logcosh (u) : s / a * logcosh (a * u);
                const double fc = std::abs (u) <= 1.0 ? 1.5 * (0.5 * u * u - u * u * u * u / 12.0)
                                                      : 0.625 + std::abs (u) - 1.0;
                return 0.3 * fc + 0.7 * ft;
            }
            case ENG_HYPER:
            {
                const double s = a * 3.0;
                const double w2 = std::max (0.0, 1.0 - std::abs (s)), w3 = std::max (0.0, 1.0 - std::abs (s - 1.0));
                const double w4 = std::max (0.0, 1.0 - std::abs (s - 2.0)), w5 = std::max (0.0, 1.0 - std::abs (s - 3.0));
                const double g = 0.9 / (w2 + w3 + w4 + w5 + 1.0e-6);
                auto P = [&] (double c)
                {
                    const double c2 = c * c, c3 = c2 * c, c4 = c2 * c2;
                    return 0.175 * c2 + g * (w2 * (2.0 / 3.0) * c3 + w3 * (c4 - 1.5 * c2)
                                             + w4 * (1.6 * c4 * c - (8.0 / 3.0) * c3)
                                             + w5 * ((8.0 / 3.0) * c4 * c2 - 5.0 * c4 + 2.5 * c2));
                };
                auto p = [&] (double c)
                {
                    const double c2 = c * c;
                    return 0.35 * c + g * (w2 * 2.0 * c2 + w3 * c * (4.0 * c2 - 3.0) + w4 * (8.0 * c2 * c2 - 8.0 * c2)
                                           + w5 * c * (16.0 * c2 * c2 - 20.0 * c2 + 5.0));
                };
                if (u > 1.0)  return P (1.0) + p (1.0) * (u - 1.0);
                if (u < -1.0) return P (-1.0) + p (-1.0) * (u + 1.0);
                return P (u);
            }
            default: return 0.0;
        }
    }

    //  base weight of each batter overtone, before STRIKE and RING (index 0
    //  is the fundamental, which the coupled pair carries)
    constexpr float kModeBase[kModes] = { 0.0f, 0.55f, 0.42f, 0.40f, 0.33f, 0.30f, 0.26f, 0.24f, 0.22f, 0.20f };

    //  air loading: the air above and below a tom's head drags its low modes
    //  down, so they sit a little closer together than a bare membrane's
    constexpr float kAirLoad = 0.92f;

    //  the cavity's air spring against the batter's own stiffness, at full
    //  BLOOM: with both heads at one pitch it splits the pair by a ratio of
    //  sqrt(1 + 2 x 0.18) = 1.166, about 2.7 semitones, as measured on toms
    constexpr float kAirSpring = 0.18f;

    //  the shell's modes on a 12" wooden shell (a knock test), their decays
    //  and weights; they scale with the drum
    constexpr float kShellHz[kShell]  = { 410.0f, 960.0f, 1830.0f };
    constexpr float kShellMs[kShell]  = { 75.0f, 42.0f, 24.0f };
    constexpr float kShellAmp[kShell] = { 0.55f, 0.40f, 0.28f };

    inline float xorshift (uint32_t& r)
    {
        r ^= r << 13; r ^= r >> 17; r ^= r << 5;
        return (float) (int32_t) r * (1.0f / 2147483648.0f);
    }
}

//  circular membrane modes relative to the (0,1) mode: Bessel zeros over j(0,1)
const float kModeRatio[kModes] = { 1.0f, 1.5933f, 2.1355f, 2.2954f, 2.6531f, 2.9173f, 3.1555f, 3.5001f, 3.5985f, 3.6475f };
//  (0,1) (1,1) (2,1) (0,2) (3,1) (1,2) (4,1) (2,2) (0,3) (5,1): the (0,n) are axisymmetric
const bool  kModeAxis[kModes]  = { true, false, false, true, false, false, false, false, true, false };

//==============================================================================
//  The two heads and the air between them, as a two-mass system (unit masses,
//  stiffness in units of the batter's): K = [[1 + A, A], [A, r + A]], r the
//  resonant head's stiffness (its frequency squared), A the air spring. The
//  air is squeezed by (x1 + x2), both heads measured inward.
//
//  Its two normal modes: frequencies sqrt(eigenvalues); the batter is struck,
//  so each mode is excited in proportion to its batter component e1, and a
//  microphone over the batter hears e1 (the batter) plus a little of e2 (the
//  resonant head, through the shell), so e1 (e1 + mu e2). Radiation damps a
//  mode by its NET volume flow, (e1 + e2)^2: the breathing mode (both heads in
//  together) is a monopole and dies fast, the other a dipole and rings on.
Pair solvePair (float resoSemis, float bloom)
{
    Pair P;
    bloom = clampf (bloom, 0.0f, 1.0f);
    if (bloom < 1.0e-4f) return P;                       // a single head: the batter alone
    const double r = std::pow (2.0, (double) resoSemis / 6.0);     // (f_reso / f_batter)^2
    const double A = kAirSpring * bloom;
    const double m = 0.5 * (1.0 + r) + A, d = 0.5 * (1.0 - r), q = std::sqrt (d * d + A * A);
    const double mu = 0.55 * bloom;
    P.n = 2;
    for (int i = 0; i < 2; ++i)
    {
        const double lam = i == 0 ? m - q : m + q;
        double e1 = A, e2 = lam - 1.0 - A;
        const double nrm = std::sqrt (e1 * e1 + e2 * e2);
        e1 /= nrm; e2 /= nrm;
        if (e1 < 0.0) { e1 = -e1; e2 = -e2; }            // the batter moves inward first in both
        P.ratio[i] = (float) std::sqrt (lam);
        P.amp[i]   = (float) (e1 * (e1 + mu * e2));
        const double rad = (1.0 - bloom) + bloom * (0.55 + 0.45 * (e1 + e2) * (e1 + e2));
        P.decayMul[i] = (float) (1.0 / rad);
    }
    return P;
}

float Engine::drumHz (const Params& p, int drum)
{
    drum = std::clamp (drum, 0, kNumDrums - 1);
    return p.tune * std::exp2 (-p.spread * (float) drum / 12.0f);
}

float Engine::drumDecayMul (int drum)
{
    return std::pow (kDrumInches[std::clamp (drum, 0, kNumDrums - 1)] / 12.0f, 1.1f);
}

//==============================================================================
float driveADAA (int engine, float x, double xPrev, float k)
{
    if (engine == ENG_NOVA) return driveShape (engine, x, k);
    const double dx = (double) x - xPrev;
    if (std::abs (dx) < 1.0e-6)
        return driveShape (engine, (float) (0.5 * ((double) x + xPrev)), k);
    const double a = kDrive[engine].character;
    return (float) ((antiderivative (engine, (double) k * x, a) - antiderivative (engine, (double) k * xPrev, a)) / ((double) k * dx));
}

float driveMaxFor (int e) { return kDrive[std::clamp (e, 0, NUM_DRIVE_ENGINES - 1)].driveMax; }
const char* driveEngineName (int e) { return kDrive[std::clamp (e, 0, NUM_DRIVE_ENGINES - 1)].name; }

float Engine::driveTrimFor (int engine, float drive)
{
    const auto& T = trims();
    const int e = std::clamp (engine, 0, NUM_DRIVE_ENGINES - 1);
    const float x = clampf (drive, 0.0f, 1.0f) * (TRIM_PTS - 1);
    const int i = std::min ((int) x, TRIM_PTS - 2);
    return lerpf (T.t[e][i], T.t[e][i + 1], x - (float) i);
}

float driveShape (int engine, float x, float k)
{
    const float u = x * k;
    switch (engine)
    {
        case ENG_IDLE:
        {
            const float a = kDrive[ENG_IDLE].character;
            const float t = u >= 0.0f ? std::tanh (u) : std::tanh (u * a) * (0.6f + 0.4f * a);
            const float c = clampf (u, -1.0f, 1.0f);
            const float cub = 1.5f * (c - c * c * c / 3.0f);
            return lerpf (cub, t, 0.7f);
        }
        case ENG_HYPER:
        {
            const float a = kDrive[ENG_HYPER].character;
            const float c = clampf (u, -1.0f, 1.0f), c2 = c * c;
            const float t2 = 2.0f * c2;
            const float t3 = c * (4.0f * c2 - 3.0f);
            const float t4 = 8.0f * c2 * c2 - 8.0f * c2;
            const float t5 = c * (16.0f * c2 * c2 - 20.0f * c2 + 5.0f);
            const float s  = a * 3.0f;
            const float w2 = std::max (0.0f, 1.0f - std::abs (s));
            const float w3 = std::max (0.0f, 1.0f - std::abs (s - 1.0f));
            const float w4 = std::max (0.0f, 1.0f - std::abs (s - 2.0f));
            const float w5 = std::max (0.0f, 1.0f - std::abs (s - 3.0f));
            const float nn = w2 + w3 + w4 + w5 + 1.0e-6f;
            return c * 0.35f + 0.9f * (w2 * t2 + w3 * t3 + w4 * t4 + w5 * t5) / nn;
        }
        case ENG_RAZOR:
            return lerpf (std::tanh (u), clampf (u, -1.0f, 1.0f), kDrive[ENG_RAZOR].character);
        case ENG_NOVA:
        {
            const float a = kDrive[ENG_NOVA].character;
            float y = wavefold (u);
            y = std::floor (y * 8.0f + 0.5f) * 0.125f;
            y = clampf (y * 1.6f, -1.0f, 1.0f);
            return y * (1.0f - a * 0.5f) + a * 0.5f * std::sin (11.0f * y);
        }
        default: break;
    }
    return x;
}

const char* noteName (float hz, char* buf, int bufLen)
{
    static const char* N[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    const double m = 69.0 + 12.0 * std::log2 (std::max (1.0, (double) hz) / 440.0);
    const int r = (int) std::lround (m);
    const int c = (int) std::lround ((m - r) * 100.0);
    const int oct = r / 12 - 1;
    if (c == 0) std::snprintf (buf, (size_t) bufLen, "%s%d", N[((r % 12) + 12) % 12], oct);
    else        std::snprintf (buf, (size_t) bufLen, "%s%d %+dc", N[((r % 12) + 12) % 12], oct, c);
    return buf;
}

int Engine::drumFor (int keys, int note)
{
    if (keys != KEYS_GM) return -1;
    for (int d = 0; d < kNumDrums; ++d) if (kDrumGm[d] == note) return d;
    return -1;
}

//==============================================================================
void HalfBand::design()
{
    constexpr int C = TAPS / 2;
    std::array<double, TAPS> g {};
    double sum = 0.0;
    for (int n = 0; n < TAPS; ++n)
    {
        const double t = n - C;
        const double s = t == 0.0 ? 0.5 : std::sin (PI * 0.5 * t) / (PI * t);
        const double w = 0.42 - 0.5 * std::cos (2.0 * PI * n / (TAPS - 1))
                              + 0.08 * std::cos (4.0 * PI * n / (TAPS - 1));
        g[(size_t) n] = s * w;
        sum += g[(size_t) n];
    }
    for (auto& v : g) v /= sum;
    for (int k = 0; k < PH; ++k)
    {
        ge[(size_t) k] = 2 * k     < TAPS ? (float) g[(size_t) (2 * k)]     : 0.0f;
        go[(size_t) k] = 2 * k + 1 < TAPS ? (float) g[(size_t) (2 * k + 1)] : 0.0f;
    }
}

void Svf::set (float fc, float fsr, float q)
{
    fc = clampf (fc, 5.0f, 0.49f * fsr);
    g = (float) std::tan (PI * fc / fsr);
    k = 1.0f / q;
    a1 = 1.0f / (1.0f + g * (g + k));
    a2 = g * a1;
    a3 = g * a2;
}

//==============================================================================
void Engine::prepare (double sampleRate, int)
{
    fs = sampleRate > 1000.0 ? sampleRate : 48000.0;
    fo = fs * kOS;

    hb1.design(); hb2.design();
    (void) trims();

    const double ms = fo * 0.001;
    //  8 lines, mutually prime-ish, 13-42 ms: dense enough that a drum (which
    //  shows every flaw a reverb has) does not ring metallic
    const float roomMs[kLines] = { 13.1f, 17.3f, 19.7f, 23.9f, 29.3f, 31.7f, 37.1f, 41.9f };
    for (int i = 0; i < kLines; ++i)
    {
        len[(size_t) i] = std::max (8, (int) std::lround (roomMs[i] * ms));
        line[(size_t) i].assign ((size_t) len[(size_t) i], 0.0f);
    }
    const float apMs[2] = { 4.7f, 1.9f };
    for (int i = 0; i < 2; ++i)
    {
        apLen[(size_t) i] = std::max (4, (int) std::lround (apMs[i] * ms));
        ap[(size_t) i].assign ((size_t) apLen[(size_t) i], 0.0f);
    }

    auto co = [&] (double msT) { return (float) (1.0 - std::exp (-1.0 / (msT * ms))); };
    aFA = co (0.1); aSA = co (8.0); aRelA = co (15.0);
    aFR = co (6.0); aSR = co (120.0);

    laN = std::max (1, (int) std::lround (0.0015 * fs));
    laBuf.assign ((size_t) laN, 0.0f);
    holdN = laN + std::max (1, (int) std::lround (0.010 * fs));
    int dq = 1; while (dq < holdN + 4) dq <<= 1;
    dqVal.assign ((size_t) dq, 0.0f);
    dqIdx.assign ((size_t) dq, 0);
    dqMask = dq - 1;

    //  the echo holds two beats at 40 BPM
    eLen = (int) std::ceil (3.2 * fs) + 8;
    for (auto& b : eBuf) b.assign ((size_t) eLen, 0.0f);

    reset();
}

void Engine::reset()
{
    for (auto& v : voices) v = Voice();
    hitSeed = 0;
    gritPh = 1.0; gritHeld = 0.0f;
    tFA = tSA = tFR = tSR = 0.0f;
    for (auto& l : line) std::fill (l.begin(), l.end(), 0.0f);
    for (auto& a : ap) std::fill (a.begin(), a.end(), 0.0f);
    pos.fill (0); apPos.fill (0); dampZ.fill (0.0f);
    roomLive = false;
    sinceHit = 1.0e12; gateEnv = 0.0f;
    driveSm = 0.0f; colourSm = 1.0f; roomSm = 0.0f;
    adaaPrev = 0.0;
    std::fill (laBuf.begin(), laBuf.end(), 0.0f); laPos = 0;
    colourLp.clear(); coefTick = 0;
    hb1.clear(); hb2.clear();
    dqHead = dqTail = cTick = 0;
    compG = 0.0f;
    for (auto& b : eBuf) std::fill (b.begin(), b.end(), 0.0f);
    eW = 0; wowPh = 0.0; echoSm = 0.0f; echoLive = false;
    eHpZ[0] = eHpZ[1] = eLpZ[0] = eLpZ[1] = 0.0f;
    fresh = true; levelSm = 1.0f;
    numPend = 0;
    mPeak.store (0.0f); mGr.store (0.0f);
}

void Engine::noteOn (int note, float velocity01)
{
    if (numPend < (int) pend.size())
        pend[(size_t) numPend++] = { -1, ART_TOM, note, clampf (velocity01, 0.0f, 1.0f) };
}

void Engine::noteOnDrum (int drum, int artic, float velocity01)
{
    if (numPend < (int) pend.size())
        pend[(size_t) numPend++] = { std::clamp (drum, -1, kNumDrums - 1), std::clamp (artic, 0, NUM_ARTICS - 1), -1,
                                     clampf (velocity01, 0.0f, 1.0f) };
}

void Engine::setTempo (double b)
{
    if (b > 1.0) bpm = std::clamp (b, 40.0, 300.0);
}

//==============================================================================
void Engine::startVoice (int drum, int artic, float vel, float keyMul)
{
    //  A TOM CHOKES ITSELF (261219, Peter: "a tom will choke itself, not other toms"; "toms ... should also not
    //  stack"): a new hit on a drum takes over its heads, so that drum's hit still ringing fades out over 6 ms under
    //  the new one's attack. The other drums ring on. The room comes after the voices and keeps its tail.
    {
        const float step = (float) (1.0 / (0.006 * fo));
        for (auto& v : voices)
            if (v.on && v.chokeStep == 0.0f && v.drum == drum)
                v.chokeStep = step;
    }
    //  at most six are heard; the oldest of those is faded over 3 ms rather
    //  than cut (a cut clicks), and its slot is one of the two spares
    int audible = 0;
    Voice* oldest = nullptr;
    for (auto& v : voices)
        if (v.on && v.chokeStep == 0.0f)
        {
            ++audible;
            if (oldest == nullptr || v.t > oldest->t) oldest = &v;
        }
    if (audible >= kAudible && oldest != nullptr)
        oldest->chokeStep = (float) (1.0 / (0.003 * fo));

    Voice* slot = nullptr;
    for (auto& v : voices) if (! v.on) { slot = &v; break; }
    if (slot == nullptr)
    {
        slot = &voices[0];
        for (auto& v : voices) if (v.choke < slot->choke) slot = &v;
    }

    Voice& v = *slot;
    v = Voice();
    v.on = true;
    v.artic = artic;
    v.drum = drum;
    sinceHit = 0.0;
    lastDrumHit.store (drum, std::memory_order_relaxed);

    const float inches = kDrumInches[drum], size = inches / 12.0f;
    v.f0 = drumHz (P, drum) * keyMul;
    //  a bigger drum rings longer, so over the first 200 ms it carries more
    //  energy; a quarter of a dB per inch brings the kit level without
    //  flattening it (the floor tom stays a little fuller, as on a real kit)
    v.sizeTrim = std::pow (10.0f, -0.25f * (inches - 10.0f) / 20.0f);

    const float V = clampf (P.velo, 0.0f, 1.0f);
    v.velGain  = (1.0f - V) + V * std::pow (vel, 1.3f);
    v.stickVel = (1.0f - V) + V * vel * vel;
    v.dropVel  = 1.0f - 0.35f * V + 0.35f * V * vel;
    //  tension modulation: a hard hit stretches the head and raises its pitch
    //  while it is loud. It follows the amplitude down (a real head's glide).
    v.glide = 1.5f * v.velGain;
    v.tens  = P.tension * v.velGain;     // TENSION: tension follows the ENERGY, so it glides back twice as fast

    // ---- where it is struck -------------------------------------------------------
    const float strike = clampf (P.strike, 0.0f, 1.0f);
    float edge = smooth01 (strike / 0.7f);
    float rim  = smooth01 ((strike - 0.7f) / 0.3f);
    v.bodyAmt = 1.0f;
    v.stickAmt = clampf (P.stick, 0.0f, 1.0f);
    if (artic == ART_RIM)
    {
        edge = 1.0f; rim = 1.0f;
        v.bodyAmt = 1.15f;
        v.stickAmt = std::min (1.0f, 0.35f + 1.2f * v.stickAmt);
    }
    v.rimAmt = rim;

    // ---- the fundamental: the two heads, coupled by the air ---------------------
    const double tauBody = std::max (30.0f, P.decay * drumDecayMul (drum)) / 1000.0 / LN60;
    const Pair pr = solvePair (P.reso, P.bloom);
    v.nP = pr.n;
    v.aSum = 0.0f;
    for (int m = 0; m < pr.n; ++m)
    {
        v.rP[m] = pr.ratio[m];
        v.aP[m] = pr.amp[m] * (1.0f - 0.45f * edge);      // off-centre, the fundamental speaks less
        v.kP[m] = std::exp (-1.0 / (tauBody * pr.decayMul[m] * fo));
        v.eP[m] = 1.0;
        v.aSum += std::abs (v.aP[m]);
    }
    v.aSum = std::max (1.0e-6f, v.aSum);
    v.kOsc = std::exp (-1.0 / (tauBody * fo));

    // ---- the batter's overtones -----------------------------------------------------
    const float ring = clampf (P.ring, 0.0f, 1.0f);
    for (int k = 1; k < kModes; ++k)
    {
        float a = kModeBase[k];
        if (kModeAxis[k]) a *= (1.0f - 0.3f * edge) * (0.45f + 0.9f * ring);
        else              a *= 0.95f * edge * (0.45f + 0.9f * ring);
        v.mAmp[k] = a;
        v.mRatio[k] = 1.0f + (kModeRatio[k] - 1.0f) * kAirLoad;
        v.me[k] = 1.0;
        const double tau = tauBody * (0.14 + 0.9 * ring) / std::pow ((double) v.mRatio[k], 0.8);
        v.meK[k] = std::exp (-1.0 / (std::max (0.003, tau) * fo));
    }

    //  OT TUNE (261217.2): where the (1,1) mode sits. A membrane puts it at 1.59 x the note, the air
    //  in the shell a little lower (1.55); the recorded toms have it at 1.56 / 1.59 / 1.63, higher on
    //  the bigger drums.
    if (P.ottune != 0.0f) v.mRatio[1] *= std::exp2 (clampf (P.ottune, -100.0f, 150.0f) / 1200.0f);

    //  OVERTONE (261217): a real tom's (1,1) mode is strong and rings about as long as the
    //  note (measured on recorded toms: 16-25 dB under the fundamental, decaying with it),
    //  whether or not the stick lands off-centre. Only touched when it is above 0.
    const float ot = clampf (P.overtone, 0.0f, 1.0f);
    if (ot > 0.0f)
    {
        const double tau1 = tauBody * (0.14 + 0.9 * ring) / std::pow ((double) v.mRatio[1], 0.8);
        //  261217.4: up to 2.5 x the note's own ring. The (1,1) mode moves no net air, so it radiates, and
        //  loses, less than the note: on the recorded toms it outlasts the note (DRUMS-BUGLIST 10f).
        double tauNote = tauBody;
        if (pr.n == 2) tauNote = tauBody * pr.decayMul[std::abs (pr.amp[0]) >= std::abs (pr.amp[1]) ? 0 : 1];
        const double tau  = tau1 + ot * (2.5 * tauNote - tau1);
        v.meK[1] = std::exp (-1.0 / (std::max (0.003, tau) * fo));
        v.mAmp[1] += 0.4f * ot;
    }

    // ---- stick and shell ---------------------------------------------------------------
    v.sHp.set (2500.0f, (float) fo, 0.707f);
    v.stK = std::exp (-1.0 / (0.00035 * fo));
    v.stBlipF = 3200.0f * (1.0f + 0.4f * strike);
    v.shellAmt = clampf (P.shell, 0.0f, 1.0f) * (0.30f + 1.1f * rim);
    for (int k = 0; k < kShell; ++k)
    {
        v.shF[k] = kShellHz[k] / size;
        v.shA[k] = kShellAmp[k];
        const double tau = kShellMs[k] * std::sqrt (size) / 1000.0 / 2.3;
        v.shK[k] = std::exp (-1.0 / (tau * fo));
        v.shE[k] = 1.0;
    }

    // ---- the attack (261217.2) -----------------------------------------------------------------
    //  SPLIT: a real head is never quite even, so its (1,1) mode is two, a few cents apart, that beat
    //  (measured: 13 cents on TOM 1, 51 on TOM 3, about 3 beats a second on both).
    if (P.split > 0.0f)
    {
        const float h = clampf (P.split, 0.0f, 100.0f) / 2400.0f;
        v.split = true; v.sLo = std::exp2 (-h); v.sHi = std::exp2 (h);
    }
    v.otBend = clampf (P.otbend, 0.0f, 1.0f);
    //  CONTACT: the stick stays on the head for a few milliseconds, pushing it like a half-sine of
    //  force. Every mode is driven by that pulse, so it swells in over the contact and the modes high
    //  enough to see its shape are weakened: |F(f)| falls as 1/sqrt(1 + (2 f T)^4), the envelope of a
    //  half-sine's spectrum (flat to 1/2T, then -12 dB an octave). A harder hit is shorter (a stiffer
    //  contact, measured: 3.5 ms soft to 1.75 ms hard on the floor tom), so it is brighter. The click
    //  becomes the contact's noise: a burst peaking halfway through the contact, no tone in it
    //  (the recorded toms' 1-4 kHz has no repeatable lines).
    if (P.contact > 0.0f)
    {
        const float vv = std::max (0.05f, (1.0f - V) * 0.5f + V * vel);
        const double T = std::clamp ((double) P.contact * std::pow (0.5 / vv, 0.3), 0.05, 20.0) * 0.001;
        v.tc = T * fo;
        auto G = [T] (double f) { const double x = 2.0 * f * T; return (float) (1.0 / std::sqrt (1.0 + x * x * x * x)); };
        v.aSum = 0.0f;
        for (int m = 0; m < v.nP; ++m) { v.aP[m] *= G (v.f0 * v.rP[m]); v.aSum += std::abs (v.aP[m]); }
        v.aSum = std::max (1.0e-6f, v.aSum);
        for (int k = 1; k < kModes; ++k) v.mAmp[k] *= G (v.f0 * v.mRatio[k]);
        v.stTp = 0.5 * v.tc;
        v.stK = std::exp (-1.0 / v.stTp);
        v.sHp.set (1200.0f, (float) fo, 0.707f);
        //  261217.4: and a soft, long contact is a dark one. The recorded hits' noise brightens by some 12 dB
        //  (5-20 kHz against 1-5 kHz) from the softest hit to the hardest, more than the contact time alone
        //  gives: a harder impact is also a stiffer one. The top of the burst and of HIGHS (the head's upper
        //  modes, excited by the same contact) follows both.
        v.noiseTop = (float) std::clamp (contactLpK / (T * 1000.0) * std::pow ((double) vv / 0.5, 0.8), 1500.0, 0.45 * fo);
        v.sLp.set (v.noiseTop, (float) fo, 0.707f);
    }

    // ---- the drum machines' noise ------------------------------------------------------------
    v.nAmp = clampf (P.noise, 0.0f, 1.0f) * 0.7f * v.velGain;
    if (v.nAmp > 0.0f)
    {
        const float fc = clampf (v.f0 * 2.6f, 300.0f, 7000.0f);
        v.nBp.set (fc, (float) fo, 0.9f);
        v.nNorm = (float) std::min (60.0, 0.6 / (0.57735 * std::sqrt (PI * (fc / 0.9) / fo)));
        const double tauN = std::clamp (0.35 * P.decay * drumDecayMul (drum), 15.0, 450.0) / 1000.0 / LN60;
        v.nK = std::exp (-1.0 / (tauN * fo));
        v.nE = 1.0;
    }

    // ---- the snare across the kit ----------------------------------------------------------
    v.bAmp = clampf (P.buzz, 0.0f, 1.0f) * v.velGain;
    if (v.bAmp > 0.0f)
    {
        v.bHp.set (2400.0f, (float) fo, 0.707f);
        v.bLp.set (8000.0f, (float) fo, 0.707f);
        v.bAmp *= 0.32f / std::sqrt ((8000.0f - 2400.0f) / (float) (0.5 * fo) / 3.0f) * 0.55f;
    }

    // ---- HIGHS: the head's dense upper modes, as band noise (261217) ---------------------
    //  Above the ten modes ATom tracks, a membrane has hundreds, too dense to hear apart; on
    //  recorded toms their 1-4 kHz band dies over about 50 ms and grows with the hit.
    v.hAmp = clampf (P.highs, 0.0f, 1.0f) * 0.3f * v.stickVel * v.sizeTrim;
    if (v.hAmp > 0.0f)
    {
        v.hHp.set (1000.0f, (float) fo, 0.707f);
        const float top = v.noiseTop > 0.0f ? v.noiseTop : 5000.0f;     // CONTACT sets the top (261217.4)
        v.hLp.set (top, (float) fo, 0.707f);
        v.hNorm = 1.0f / std::sqrt ((top - 1000.0f) / (float) (0.5 * fo) / 3.0f);
        v.hK = std::exp (-1.0 / (0.05 * std::sqrt ((double) size) * fo));
        v.hE = 1.0;
    }

    v.rng = 0x9E3779B9u * (++hitSeed) ^ 0x2545F491u;
    if (v.rng == 0) v.rng = 1;
    hits.fetch_add (1, std::memory_order_relaxed);
}

//==============================================================================
void Engine::process (const Params& p, float* outL, float* outR, int n)
{
    P = p;
    if (fresh)
    {
        driveSm = p.drive; roomSm = p.room;
        colourSm = p.colour >= 0.999f ? 1.0f : p.colour;
        levelSm = p.level == 0.0f ? 1.0f : db2lin (p.level);
        echoSm = p.echo;
        echoT = echoTSm = kTimeBeats[std::clamp ((int) std::lround (p.time), 0, kNumTimes - 1)] * 60.0 / bpm;
        fresh = false;
    }

    for (int i = 0; i < numPend; ++i)
    {
        const auto& h = pend[(size_t) i];
        int drum = h.drum;
        float keyMul = 1.0f;
        if (h.note >= 0)
        {
            const int keys = (int) std::lround (P.keys);
            drum = drumFor (keys, h.note);
            if (keys == KEYS_CHROMATIC) keyMul = std::exp2 ((float) (h.note - kChromaticRef) / 12.0f);
        }
        if (drum < 0) drum = std::clamp ((int) std::lround (P.tom), 0, kNumDrums - 1);
        startVoice (drum, h.artic, h.vel, keyMul);
    }
    numPend = 0;

    float peak = 0.0f;
    const bool compOn = P.comp > 0.0f;
    const float amt = clampf (P.comp, 0.0f, 1.0f);
    const float Tc = -30.0f * amt, R = 1.0f + 7.0f * amt, W = 6.0f;
    auto gc = [&] (float L)
    {
        const float over = L - Tc, s = 1.0f - 1.0f / R;
        if (over <= -0.5f * W) return 0.0f;
        if (over >=  0.5f * W) return -s * over;
        const float x = over + 0.5f * W;
        return -s * x * x / (2.0f * W);
    };
    const float makeup = compOn ? -gc (-6.0f) * 0.7f : 0.0f;
    const float sp = clampf (P.speed, 0.0f, 1.0f);
    const double attMs = 20.0 * std::pow (0.2 / 20.0, sp);
    const double relMs = 300.0 * std::pow (30.0 / 300.0, sp);
    const float aA = (float) (1.0 - std::exp (-1.0 / (attMs * 0.001 * fs)));
    const float aR = (float) (1.0 - std::exp (-1.0 / (relMs * 0.001 * fs)));
    const float levelT = P.level == 0.0f ? 1.0f : db2lin (P.level);
    const float aLev = (float) (1.0 - std::exp (-1.0 / (0.01 * fs)));

    // ---- echo constants ---------------------------------------------------------
    const int ti = std::clamp ((int) std::lround (P.time), 0, kNumTimes - 1);
    echoT = kTimeBeats[ti] * 60.0 / bpm;
    const float aEcho = (float) (1.0 - std::exp (-1.0 / (0.02 * fs)));
    const double aTime = 1.0 - std::exp (-1.0 / (0.06 * fs));
    const float eHpA = (float) std::exp (-2.0 * PI * 160.0 / fs);
    const float eLpA = (float) (1.0 - std::exp (-2.0 * PI * 2600.0 / fs));
    if (! echoLive && P.echo > 0.0f) echoTSm = echoT;      // a fresh echo starts on time, not gliding in

    float os[kOS];
    for (int i = 0; i < n; ++i)
    {
        renderOS (P, os);
        const float a = hb1.down (os[0], os[1]);
        const float b = hb1.down (os[2], os[3]);
        float y = hb2.down (a, b);

        // ---- COMP -----------------------------------------------------------
        const float ynow = y;
        y = laBuf[(size_t) laPos];
        laBuf[(size_t) laPos] = ynow;
        if (++laPos >= laN) laPos = 0;
        if (compOn)
        {
            const float ax = std::abs (ynow);
            while (dqTail > dqHead && dqVal[(size_t) ((dqTail - 1) & dqMask)] <= ax) --dqTail;
            dqVal[(size_t) (dqTail & dqMask)] = ax;
            dqIdx[(size_t) (dqTail & dqMask)] = cTick;
            ++dqTail;
            while (dqIdx[(size_t) (dqHead & dqMask)] <= cTick - holdN) ++dqHead;
            ++cTick;
            const float L = 20.0f * std::log10 (dqVal[(size_t) (dqHead & dqMask)] + 1.0e-9f);
            const float target = gc (L);
            compG += (target < compG ? aA : aR) * (target - compG);
            y *= db2lin (compG + makeup);
        }
        else if (compG != 0.0f) { compG = 0.0f; dqHead = dqTail = 0; }

        // ---- ECHO -------------------------------------------------------------
        float l = y, r = y;
        echoSm += aEcho * (P.echo - echoSm);
        if (P.echo <= 0.0f && echoSm < 1.0e-5f) echoSm = 0.0f;
        if (echoSm > 0.0f)
        {
            echoLive = true;
            echoTSm += aTime * (echoT - echoTSm);
            wowPh += 0.43 / fs; if (wowPh >= 1.0) wowPh -= 1.0;
            const double D = std::min ((double) eLen - 4.0, echoTSm * fs * (1.0 + 0.0012 * sin2pi (wowPh)));
            auto readH = [&] (const std::vector<float>& buf)
            {
                double rp = (double) eW - D;
                while (rp < 0.0) rp += eLen;
                const int i1 = (int) rp;
                const float f = (float) (rp - i1);
                const int i0 = (i1 - 1 + eLen) % eLen, i2 = (i1 + 1) % eLen, i3 = (i1 + 2) % eLen;
                const float y0 = buf[(size_t) i0], y1 = buf[(size_t) i1], y2 = buf[(size_t) i2], y3 = buf[(size_t) i3];
                const float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
                return ((c3 * f + c2) * f + c1) * f + y1;
            };
            const float rL = readH (eBuf[0]), rR = readH (eBuf[1]);
            //  the loop: each pass through the tape comes back thinner and darker
            auto loop = [&] (float x, int c)
            {
                const float hp = x - eHpZ[c];
                eHpZ[c] = x - eHpA * hp;                      // one-pole high-pass, 160 Hz
                eLpZ[c] += eLpA * (hp - eLpZ[c]);             // one-pole low-pass, 2.6 kHz
                return std::tanh (1.3f * eLpZ[c]) * (1.0f / 1.3f);
            };
            const float fb = 0.28f + 0.47f * echoSm, send = 0.85f * echoSm;
            eBuf[0][(size_t) eW] = send * y + fb * loop (rR, 1);   // ping ...
            eBuf[1][(size_t) eW] = fb * loop (rL, 0);              // ... pong
            if (++eW >= eLen) eW = 0;
            l = y + rL; r = y + rR;
        }
        else if (echoLive)
        {
            for (auto& bb : eBuf) std::fill (bb.begin(), bb.end(), 0.0f);
            eHpZ[0] = eHpZ[1] = eLpZ[0] = eLpZ[1] = 0.0f;
            echoLive = false;
        }

        // ---- LEVEL + ceiling ---------------------------------------------------
        if (levelSm != levelT)
        {
            levelSm += aLev * (levelT - levelSm);
            if (std::abs (levelSm - levelT) < 1.0e-6f) levelSm = levelT;
        }
        l = ceilSoft (l * levelSm);
        r = ceilSoft (r * levelSm);
        outL[i] = l; outR[i] = r;
        peak = std::max (peak, std::max (std::abs (l), std::abs (r)));
    }

    mPeak.store (peak, std::memory_order_relaxed);
    mGr.store (compG, std::memory_order_relaxed);
}

//==============================================================================
void Engine::renderOS (const Params& p, float* o4)
{
    const double foMs = fo * 0.001;
    const double peK  = std::exp (-1.0 / (std::max (0.5f, p.bend) * foMs));
    const float  skin = clampf (p.skin, 0.0f, 1.0f), osc = 1.0f - skin;
    const float  wave = clampf (p.wave, 0.0f, 1.0f);
    const float  bodyLvl = 1.25f * clampf (p.body, 0.0f, 1.0f);
    const float  nyq = (float) (0.45 * fo);
    const float  riseN = (float) (1.0 / (0.004 * fo));

    const float g = clampf (p.grit, 0.0f, 1.0f);
    const double gritRate = 44100.0 * std::pow (2.0, -2.5 * g);
    const float  gritQ = std::pow (2.0f, (16.0f - 12.0f * g) - 1.0f);

    const float att = clampf (p.attack, -1.0f, 1.0f), sus = clampf (p.sustain, -1.0f, 1.0f);
    const int eng = std::clamp ((int) std::lround (p.engine), 0, NUM_DRIVE_ENGINES - 1);
    const float aSm = (float) (1.0 - std::exp (-1.0 / (0.02 * fo)));

    const float rm = clampf (p.room, 0.0f, 1.0f);
    float roomG[kLines];
    const float rtNow = 0.22f + 2.4f * std::pow (roomSm, 1.4f);
    for (int i = 0; i < kLines; ++i)
        roomG[i] = std::pow (10.0f, -3.0f * (float) len[(size_t) i] / (rtNow * (float) fo));
    const float dampA = 1.0f - std::exp (-2.0f * (float) PI * (8500.0f - 4500.0f * roomSm) / (float) fo);

    const bool gateOn = p.gate > 0.0f;
    const double gateHold = std::max (20.0f, p.gate) * foMs;
    const float gateRel = (float) (1.0 / (0.010 * fo)), gateAtt = (float) (1.0 - std::exp (-1.0 / (0.0003 * fo)));

    for (int j = 0; j < kOS; ++j)
    {
        // ================= VOICES ============================================
        float x = 0.0f, env = 0.0f;
        for (auto& v : voices)
        {
            if (! v.on) continue;

            // ---- the pitch: DROP, and the head's own tension glide ----------
            float aeN = 0.0f;                     // the fundamental's envelope, 1 at the hit
            for (int m = 0; m < v.nP; ++m) aeN += std::abs (v.aP[m]) * (float) v.eP[m];
            aeN = skin * (aeN / v.aSum) + osc * (float) v.eOsc;
            const float gl = benchSteady || benchNoGlide ? 0.0f : skin * v.glide * aeN + skin * v.tens * aeN * aeN;
            const float semis = P.drop * v.dropVel * (float) v.pe + gl;
            //  OT BEND: the overtones are the batter's alone, so they bend further than the note
            const float obMul = v.otBend > 0.0f ? std::exp2 (v.otBend * gl / 12.0f) : 1.0f;
            //  CONTACT: everything the stick drives swells in over the contact
            const float cRise = v.t < v.tc ? 0.5f - 0.5f * std::cos ((float) (PI * v.t / v.tc)) : 1.0f;
            const float f = std::min (v.f0 * std::exp2 (semis / 12.0f), nyq);
            lastPitch = f;

            // ---- HEAD -------------------------------------------------------------
            float body = 0.0f;
            if (skin > 0.0f)
            {
                float m = 0.0f;
                for (int k = 0; k < v.nP; ++k)
                {
                    v.phP[k] += f * v.rP[k] / fo;
                    if (v.phP[k] >= 1.0) v.phP[k] -= std::floor (v.phP[k]);
                    m += sin2pi (v.phP[k]) * v.aP[k] * (float) v.eP[k];
                }
                for (int k = 1; k < kModes; ++k)
                {
                    if (v.me[k] < 1.0e-6 || v.mAmp[k] <= 0.0f) continue;
                    float fk = f * v.mRatio[k];
                    if (v.otBend > 0.0f) fk *= obMul;
                    if (k == 1 && v.split)
                    {
                        if (fk * v.sHi < nyq)
                        {
                            v.phM[1] += fk * v.sLo / fo;
                            if (v.phM[1] >= 1.0) v.phM[1] -= std::floor (v.phM[1]);
                            v.phS += fk * v.sHi / fo;
                            if (v.phS >= 1.0) v.phS -= std::floor (v.phS);
                            m += 0.5f * (sin2pi (v.phM[1]) + sin2pi (v.phS)) * (float) v.me[1] * v.mAmp[1];
                        }
                        continue;
                    }
                    if (fk < nyq)
                    {
                        v.phM[k] += fk / fo;
                        if (v.phM[k] >= 1.0) v.phM[k] -= std::floor (v.phM[k]);
                        m += sin2pi (v.phM[k]) * (float) v.me[k] * v.mAmp[k];
                    }
                }
                body += skin * m;
            }
            if (osc > 0.0f)
            {
                v.phO += f / fo;
                if (v.phO >= 1.0) v.phO -= std::floor (v.phO);
                body += osc * waveOf (v.phO, sin2pi (v.phO), wave) * (float) v.eOsc;
            }
            const float bodyG = 0.55f * v.velGain * v.bodyAmt * bodyLvl * v.sizeTrim;
            body *= bodyG;
            if (v.tc > 0.0) body *= cRise;

            // ---- STICK and SHELL --------------------------------------------------------
            float stick = 0.0f, stEnv = 0.0f;
            if ((v.stickAmt > 0.0f || v.shellAmt > 0.0f) && (v.stE > 1.0e-7 || v.shE[0] > 1.0e-6))
            {
                if (v.stE > 1.0e-7)
                {
                    const float nzs = v.sHp.hp (xorshift (v.rng));
                    v.stPh += v.stBlipF / fo;
                    float click, se = (float) v.stE;
                    if (v.stTp > 0.0)
                    {
                        se *= (float) (v.t / v.stTp) * 2.7182818f;     // t e^(1 - t/Tp): 1 at the peak
                        click = 1.1f * v.sLp.lpOnly (nzs) * se;
                    }
                    else click = (0.6f * nzs + 0.7f * sin2pi (v.stPh)) * se;
                    stick = click * (0.5f * v.stickAmt + 0.4f * v.rimAmt) * v.stickVel;   // a tom is hit with less crack than a snare
                    stEnv = se * 0.8f * v.stickAmt * v.stickVel;
                    v.stE *= v.stK;
                }
                if (v.shellAmt > 0.0f)
                {
                    float sh = 0.0f;
                    for (int k = 0; k < kShell; ++k)
                    {
                        v.shPh[k] += v.shF[k] / fo;
                        if (v.shPh[k] >= 1.0) v.shPh[k] -= 1.0;
                        sh += sin2pi (v.shPh[k]) * (float) v.shE[k] * v.shA[k];
                        v.shE[k] *= v.shK[k];
                    }
                    stick += sh * v.shellAmt * 0.6f * v.stickVel;
                    stEnv += (float) v.shE[0] * v.shellAmt * 0.3f * v.stickVel;
                }
                else for (auto& e : v.shE) e = 0.0;
            }

            // ---- NOISE ------------------------------------------------------------------
            float noise = 0.0f;
            if (v.nAmp > 0.0f && v.nE > 1.0e-6)
            {
                float lp, bp;
                v.nBp.tick (xorshift (v.rng), lp, bp);
                noise = bp * v.nBp.k * v.nNorm * (float) v.nE * v.nAmp;
                v.nE *= v.nK;
            }

            // ---- BUZZ: the snare wires across the kit, slapped once a cycle --------------
            float buzz = 0.0f;
            if (v.bAmp > 0.0f && aeN > 1.0e-5f)
            {
                float nz = v.bHp.hp (xorshift (v.rng));
                nz = v.bLp.lpOnly (nz);
                const float rise = smooth01 ((float) v.t * riseN * 0.5f);
                const float slap = 3.14159265f * std::max (0.0f, sin2pi (v.nP > 0 ? v.phP[0] : v.phO));
                buzz = nz * v.bAmp * aeN * slap * rise;
            }

            float vo = body + stick + noise + buzz;
            float ve = (v.tc > 0.0 ? aeN * bodyG * cRise : aeN * bodyG) + stEnv + (float) v.nE * v.nAmp * 0.5f;
            if (v.hAmp > 0.0f && v.hE > 1.0e-6)
            {
                const float nz = v.hLp.lpOnly (v.hHp.hp (xorshift (v.rng)));
                const float hr = v.tc > 0.0 ? cRise : 1.0f;
                vo += nz * v.hNorm * v.hAmp * (float) v.hE * hr;
                ve += (float) v.hE * v.hAmp * 0.5f * hr;
                v.hE *= v.hK;
            }

            if (v.chokeStep > 0.0f)
            {
                v.choke -= v.chokeStep;
                if (v.choke <= 0.0f) { v.on = false; continue; }
                vo *= v.choke; ve *= v.choke;
            }
            x += vo; env += ve;

            v.pe *= peK;
            v.t += 1.0;
            if (! benchSteady)
            {
                for (int k = 0; k < v.nP; ++k) v.eP[k] *= v.kP[k];
                for (int k = 1; k < kModes; ++k) v.me[k] *= v.meK[k];
                v.eOsc *= v.kOsc;
            }
            bool bodyDone = v.bodyAmt <= 0.0f || bodyLvl <= 0.0f;
            if (! bodyDone)
            {
                double top = osc > 0.0f ? v.eOsc : 0.0;
                if (skin > 0.0f) for (int k = 0; k < v.nP; ++k) top = std::max (top, v.eP[k]);
                bodyDone = top < 1.0e-5 && (skin <= 0.0f || v.me[1] < 1.0e-5);
            }
            const bool stickDone = (v.stickAmt <= 0.0f && v.shellAmt <= 0.0f) || (v.stE <= 1.0e-7 && v.shE[0] <= 1.0e-6);
            const bool noiseDone = v.nAmp <= 0.0f || v.nE <= 1.0e-6;
            if (bodyDone && stickDone && noiseDone) v.on = false;
        }

        // ================= GRIT ==============================================
        if (g > 0.0f)
        {
            gritPh += gritRate / fo;
            if (gritPh >= 1.0)
            {
                gritPh -= std::floor (gritPh);
                gritHeld = std::round (x * gritQ) / gritQ;
            }
            x = gritHeld;
        }

        // ================= TRANSIENT =========================================
        tFA += (env > tFA ? aFA : aRelA) * (env - tFA);
        tSA += (env > tSA ? aSA : aRelA) * (env - tSA);
        tFR += (env > tFR ? 1.0f : aFR) * (env - tFR);
        tSR += (env > tSR ? 1.0f : aSR) * (env - tSR);
        if (att != 0.0f || sus != 0.0f)
        {
            const float dA = clampf (20.0f * std::log10 ((tFA + 1.0e-6f) / (tSA + 1.0e-6f)), 0.0f, 24.0f);
            const float dS = clampf (20.0f * std::log10 ((tSR + 1.0e-6f) / (tFR + 1.0e-6f)), 0.0f, 30.0f);
            const float gdb = clampf (att * 0.5f * dA + sus * (sus > 0.0f ? 0.4f : 0.8f) * dS, -30.0f, 12.0f);
            x *= db2lin (gdb);
        }

        // ================= ROOM ==============================================
        roomSm += aSm * (rm - roomSm);
        if (rm > 0.0f || roomSm > 1.0e-5f)
        {
            roomLive = true;
            //  two diffusers first: a stick's crack into bare delay lines is a
            //  flutter; smeared by a few ms it is a room
            float d = x * 0.5f;
            for (int k = 0; k < 2; ++k)
            {
                auto& buf = ap[(size_t) k];
                const float z = buf[(size_t) apPos[(size_t) k]];
                const float w = d + 0.62f * z;
                buf[(size_t) apPos[(size_t) k]] = w;
                if (++apPos[(size_t) k] >= apLen[(size_t) k]) apPos[(size_t) k] = 0;
                d = z - 0.62f * w;
            }
            float o[kLines];
            for (int i = 0; i < kLines; ++i)
            {
                const float r = line[(size_t) i][(size_t) pos[(size_t) i]];
                dampZ[(size_t) i] += dampA * (r - dampZ[(size_t) i]);
                o[i] = dampZ[(size_t) i];
            }
            //  an 8-point fast Walsh-Hadamard transform, normalised
            float h[kLines];
            for (int i = 0; i < kLines; ++i) h[i] = o[i];
            for (int span = 1; span < kLines; span <<= 1)
                for (int i = 0; i < kLines; i += 2 * span)
                    for (int k = i; k < i + span; ++k)
                    {
                        const float u = h[k], w = h[k + span];
                        h[k] = u + w; h[k + span] = u - w;
                    }
            constexpr float inv = 0.35355339f;       // 1/sqrt(8)
            const float sgn[kLines] = { 1, -1, 1, 1, -1, 1, -1, -1 };
            float wet = 0.0f;
            for (int i = 0; i < kLines; ++i)
            {
                line[(size_t) i][(size_t) pos[(size_t) i]] = d * sgn[i] + h[i] * inv * roomG[i];
                if (++pos[(size_t) i] >= len[(size_t) i]) pos[(size_t) i] = 0;
                wet += o[i] * ((i & 1) ? -1.0f : 1.0f);
            }
            x += wet * 0.42f * roomSm;
        }
        else if (roomLive)
        {
            for (auto& l : line) std::fill (l.begin(), l.end(), 0.0f);
            for (auto& a : ap) std::fill (a.begin(), a.end(), 0.0f);
            dampZ.fill (0.0f);
            roomLive = false;
        }

        // ================= GATE ==============================================
        //  keyed by the hit, so it opens exactly on the stick and closes
        //  exactly when asked, whatever the level: the 80s gated room, with
        //  no threshold to chatter
        if (gateOn)
        {
            if (sinceHit < gateHold) gateEnv += gateAtt * (1.0f - gateEnv);
            else                     gateEnv = std::max (0.0f, gateEnv - gateRel);
            x *= gateEnv;
        }
        else gateEnv = 1.0f;
        sinceHit += 1.0;

        // ================= DRIVE =============================================
        const float xIn = x;
        driveSm += aSm * (p.drive - driveSm);
        if (p.drive <= 0.0f && driveSm < 1.0e-6f) driveSm = 0.0f;
        if (driveSm > 0.0f)
        {
            const float wet = smooth01 (driveSm / 0.12f);
            const float k = 1.0f + driveSm * kDrive[eng].driveMax;
            const float yv = driveADAA (eng, x, adaaPrev, k) * driveTrimFor (eng, driveSm);
            x = x + (yv - x) * wet;
        }
        adaaPrev = xIn;

        // ================= COLOUR ============================================
        colourSm += aSm * (p.colour - colourSm);
        if (p.colour >= 0.999f && colourSm > 0.998f) colourSm = 1.0f;
        if (colourSm < 1.0f)
        {
            if (--coefTick <= 0)
            {
                coefTick = 16;
                colourLp.set (1200.0f * std::pow (2.0f, 4.0f * colourSm), (float) fo, 0.7071f);
            }
            float lp, bp;
            colourLp.tick (x, lp, bp);
            x = lp;
        }
        else { colourLp.clear(); coefTick = 0; }

        o4[j] = x;
    }
}

//==============================================================================
void Engine::renderHit (const Params& p, double sampleRate, int drum, int artic, float vel,
                        std::vector<float>& out, int n)
{
    auto e = std::make_unique<Engine>();
    e->prepare (sampleRate, 512);
    e->noteOnDrum (drum, artic, vel);
    out.assign ((size_t) n, 0.0f);
    std::vector<float> r ((size_t) n, 0.0f);
    for (int i = 0; i < n; i += 512)
        e->process (p, out.data() + i, r.data() + i, std::min (512, n - i));
}

} // namespace at
