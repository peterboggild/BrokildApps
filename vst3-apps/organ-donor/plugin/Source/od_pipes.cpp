/*  ORGAN DONOR - the PIPES engine.  See od_pipes.h and ORGAN-DONOR-DESIGN.md section 5.

    The model in one paragraph.  A pipe that has settled is a periodic, phase-locked oscillation (Fletcher & Rossing
    ch. 17): its harmonics are exact multiples of one frequency, so each pipe's steady tone is ONE CYCLE of its own
    waveform, built at prepare() from a voicing model of its family, its pitch and its own irregularities, band-limited
    to the sample rate and read by a 32-bit phase (no aliasing, exact tuning).  Everything that makes a pipe a pipe and
    not a waveform is modelled around that cycle: the fundamental and the upper harmonics build up at different rates
    (Keeler: 25-50 periods), the pitch moves while the pipe speaks and when the wind leaves it, a burst of jet noise
    rings the pipe's own (sharp, inharmonic) resonances before the tone locks ("chiff"), the same resonator colours the
    steady wind noise, each pipe wanders by a cent or so, each division's wind sags and bounces under load and shakes
    with the tremulant, each pipe stands at its own place on the chest, and the building (image-source early
    reflections + a 32-line feedback delay network) is fed from those places.                                         */

#include "od_pipes.h"
#include <vector>
#include <cstring>
#include <complex>

namespace od {
namespace {

// ---------------------------------------------------------------------------------------------------------------------
//  parameters, ranks
// ---------------------------------------------------------------------------------------------------------------------
enum
{
   #define X(id, label, def, lo, hi, kind, choices) id,
    OD_PIPE_PARAMS (X)
   #undef X
    PP_N
};

const float kDefaults[PP_N] =
{
   #define X(id, label, def, lo, hi, kind, choices) (float) (def),
    OD_PIPE_PARAMS (X)
   #undef X
};

enum Family { PRINC, OFLUTE, STOPPED, CHIMNEY, STRING, TRUMPET, OBOE, POSAUNE };
enum { GREAT = 0, SWELL = 1, PED = 2, NDIV = 3 };

struct RankDef
{
    int    param;       // the drawstop
    int    div;
    Family fam;
    float  harm;        // pitch as a multiple of the 8' pitch (0.5 = 16', 3 = 2 2/3' pure); 0 = a mixture rank
    int    mix, mixRank;
    float  levelDb;     // against PRINCIPAL 8 = 0
    float  bright;      // > 1 brighter
    float  celeste;     // cents sharp
};

constexpr int NRANK = 32;
const RankDef kRanks[NRANK] =
{
    { pp_gt_bourdon16,   GREAT, STOPPED, 0.5f, 0, 0,  -5, 0.9f, 0 },
    { pp_gt_princ8,      GREAT, PRINC,   1,    0, 0,   0, 1.0f, 0 },
    { pp_gt_flute8,      GREAT, CHIMNEY, 1,    0, 0,  -6, 1.0f, 0 },
    { pp_gt_gamba8,      GREAT, STRING,  1,    0, 0,  -7, 1.1f, 0 },
    { pp_gt_octave4,     GREAT, PRINC,   2,    0, 0,  -2, 1.0f, 0 },
    { pp_gt_flute4,      GREAT, OFLUTE,  2,    0, 0,  -8, 1.0f, 0 },
    { pp_gt_twelfth,     GREAT, PRINC,   3,    0, 0,  -7, 0.8f, 0 },
    { pp_gt_fifteenth,   GREAT, PRINC,   4,    0, 0,  -5, 1.0f, 0 },
    { pp_gt_mixture,     GREAT, PRINC,   0,    1, 0,  -8, 1.0f, 0 },
    { pp_gt_mixture,     GREAT, PRINC,   0,    1, 1,  -8, 1.0f, 0 },
    { pp_gt_mixture,     GREAT, PRINC,   0,    1, 2,  -8, 1.0f, 0 },
    { pp_gt_mixture,     GREAT, PRINC,   0,    1, 3,  -8, 1.0f, 0 },
    { pp_gt_trumpet8,    GREAT, TRUMPET, 1,    0, 0,   1, 1.0f, 0 },

    { pp_sw_gedackt8,    SWELL, STOPPED, 1,    0, 0,  -8, 1.0f, 0 },
    { pp_sw_salicional8, SWELL, STRING,  1,    0, 0, -10, 0.85f, 0 },
    { pp_sw_celeste8,    SWELL, STRING,  1,    0, 0, -10, 0.85f, 8 },
    { pp_sw_princ4,      SWELL, PRINC,   2,    0, 0,  -5, 0.95f, 0 },
    { pp_sw_nazard,      SWELL, OFLUTE,  3,    0, 0, -10, 1.0f, 0 },
    { pp_sw_flautino2,   SWELL, OFLUTE,  4,    0, 0,  -9, 1.1f, 0 },
    { pp_sw_tierce,      SWELL, OFLUTE,  5,    0, 0, -11, 1.0f, 0 },
    { pp_sw_scharf,      SWELL, PRINC,   0,    2, 0, -10, 1.0f, 0 },
    { pp_sw_scharf,      SWELL, PRINC,   0,    2, 1, -10, 1.0f, 0 },
    { pp_sw_scharf,      SWELL, PRINC,   0,    2, 2, -10, 1.0f, 0 },
    { pp_sw_oboe8,       SWELL, OBOE,    1,    0, 0,  -5, 1.0f, 0 },
    { pp_sw_trompette8,  SWELL, TRUMPET, 1,    0, 0,  -1, 1.2f, 0 },

    { pp_pd_untersatz32, PED,   STOPPED, 0.25f, 0, 0, -1, 0.9f, 0 },
    { pp_pd_princ16,     PED,   PRINC,   0.5f, 0, 0,   1, 0.9f, 0 },
    { pp_pd_subbass16,   PED,   STOPPED, 0.5f, 0, 0,  -1, 0.9f, 0 },
    { pp_pd_octave8,     PED,   PRINC,   1,    0, 0,  -1, 1.0f, 0 },
    { pp_pd_choral4,     PED,   PRINC,   2,    0, 0,  -3, 1.0f, 0 },
    { pp_pd_posaune16,   PED,   POSAUNE, 0.5f, 0, 0,   4, 1.0f, 0 },
    { pp_pd_trumpet8,    PED,   TRUMPET, 1,    0, 0,   2, 0.9f, 0 },
};

// A mixture's ranks break back as the keyboard rises, so its pipes stay in the same bright region.  Entries are
// harmonics of the 8' pitch: 2 = 4', 3 = 2 2/3', 4 = 2', 6 = 1 1/3', 8 = 1', 12 = 2/3', 16 = 1/2'.  One row an octave.
const float kMixIV[5][4]  = { { 6, 8, 12, 16 }, { 4, 6, 8, 12 }, { 3, 4, 6, 8 }, { 2, 3, 4, 6 }, { 2, 3, 4, 4 } };
const float kScharf[5][4] = { { 8, 12, 16, 0 }, { 6, 8, 12, 0 }, { 4, 6, 8, 0 }, { 3, 4, 6, 0 }, { 2, 3, 4, 0 } };

// Cents from equal temperament, C..B, shifted in use so that A stays at 440.
const float kTemper[5][12] =
{
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, -9.775f, -7.820f, -5.865f, -9.775f, -1.955f, -11.730f, -3.910f, -7.820f, -11.730f, -3.910f, -7.820f },   // Werckmeister III
    { 0, -9.775f, -6.843f, -5.865f, -13.686f, -1.955f, -9.776f, -3.422f, -7.820f, -10.265f, -3.910f, -11.731f },  // Kirnberger III
    { 0, -5.865f, -3.910f, -1.955f, -7.820f, 1.955f, -7.820f, -1.955f, -3.910f, -5.865f, 0, -9.775f },            // Vallotti
    { 0, -23.950f, -6.843f, 10.265f, -13.686f, 3.422f, -20.529f, -3.422f, -27.373f, -10.265f, 6.843f, -17.108f }, // 1/4-comma meantone
};

inline bool isReed (Family f)    { return f == TRUMPET || f == OBOE || f == POSAUNE; }
inline bool isStopped (Family f) { return f == STOPPED || f == CHIMNEY; }

// ---------------------------------------------------------------------------------------------------------------------
//  The voicing model: the level in dB of harmonic n of a pipe of the family sounding f Hz.
//  Flues: a power law (the jet's pulse) times an exponential roll-off whose rate rises with pitch (small pipes are
//  scaled wide against their length; Fletcher & Rossing 17.6-17.9).  Stopped pipes lose the even harmonics.  Reeds: a
//  pulse train (the tongue shuts once a cycle) through the resonator's formant and cut-off.
// ---------------------------------------------------------------------------------------------------------------------
double harmDb (Family fam, int n, double f, double bright)
{
    const double l2 = std::log2 ((double) n), fn = n * f, oct = std::log2 (f / 261.63);
    auto bump = [fn] (double fc, double sigmaOct, double gainDb)
    {
        const double x = std::log2 (fn / fc) / sigmaOct;
        return gainDb * std::exp (-0.5 * x * x);
    };
    auto lp4 = [fn] (double fc) { const double r = fn / fc; return -10.0 * std::log10 (1.0 + r * r * r * r); };

    switch (fam)
    {
        case PRINC:
        {
            const double B = clampd (1.6 * std::pow (2.0, 0.55 * oct) / bright, 0.35, 9.0);
            return -3.0 * l2 - B * (n - 1);
        }
        case OFLUTE:
        {
            const double B = clampd (3.2 * std::pow (2.0, 0.5 * oct) / bright, 0.9, 12.0);
            return -5.5 * l2 - B * (n - 1);
        }
        case STOPPED:
        {
            const double B = clampd (1.9 * std::pow (2.0, 0.5 * oct) / bright, 0.45, 9.0);
            return -4.0 * l2 - B * (n - 1) - ((n & 1) ? 0.0 : 27.0);
        }
        case CHIMNEY:
        {
            const double B = clampd (1.7 * std::pow (2.0, 0.5 * oct) / bright, 0.45, 9.0);
            return -4.5 * l2 - B * (n - 1) - ((n & 1) ? 0.0 : 15.0) + (n == 5 ? 4.0 : 0.0);
        }
        case STRING:
        {
            const double B = clampd (0.75 * std::pow (2.0, 0.6 * oct) / bright, 0.22, 7.0);
            return -1.2 * l2 - B * (n - 1) - (n == 1 ? 5.0 : 0.0);
        }
        case TRUMPET:
            return -1.5 * l2 - (n == 1 ? 2.0 : 0.0)
                   + bump (1100.0 * std::pow (2.0, 0.2 * oct), 0.9, 7.0)
                   + lp4 (2600.0 * bright * std::pow (2.0, 0.3 * oct));
        case OBOE:
            return -0.8 * l2 - (n == 1 ? 7.0 : 0.0)
                   + bump (1250.0, 0.6, 9.0) + bump (2900.0, 0.4, 3.0)
                   + lp4 (3400.0 * bright * std::pow (2.0, 0.2 * oct));
        case POSAUNE:
        {
            const double o2 = std::log2 (f / 65.4);
            return -2.0 * l2 + bump (420.0 * std::pow (2.0, 0.2 * o2), 1.0, 6.0)
                   + lp4 (1500.0 * bright * std::pow (2.0, 0.3 * o2));
        }
    }
    return -200.0;
}

struct FamilySpeech
{
    float nTau;      // periods to build the fundamental (one time constant)
    float hRatio;    // the upper harmonics build this much faster
    float capTau;    // seconds
    float nRel;      // periods of ring-down
    float chiff;     // how much of a burst
    float noise;     // steady wind noise
    float pitchAtk;  // cents the pipe starts off its note
    float pitchRel;  // cents it falls as the wind leaves it
    float kappa;     // d ln f / d ln p (pitch against wind pressure)
    float q;         // quality of the passive resonances (the chiff's ring)
    float lpMul;     // the resonator's damping corner, in multiples of the fundamental
};
const FamilySpeech kSpeech[8] =
{
    /* PRINC   */ { 8.0f, 0.35f, 0.11f, 7, 0.60f, 0.50f,  6, -30, 0.08f, 30, 12 },
    /* OFLUTE  */ { 5.5f, 0.40f, 0.10f, 7, 0.70f, 1.00f,  4, -30, 0.08f, 22,  8 },
    /* STOPPED */ { 4.5f, 0.35f, 0.10f, 7, 1.00f, 0.90f,  8, -30, 0.09f, 22,  9 },
    /* CHIMNEY */ { 5.0f, 0.35f, 0.10f, 7, 0.90f, 0.90f,  7, -30, 0.09f, 24, 10 },
    /* STRING  */ { 10.f, 0.50f, 0.12f, 8, 0.45f, 0.70f,  5, -25, 0.07f, 38, 20 },
    /* TRUMPET */ { 3.5f, 0.60f, 0.05f, 4, 0.00f, 0.00f, -6,  -5, 0.008f, 0, 0 },
    /* OBOE    */ { 3.5f, 0.60f, 0.05f, 4, 0.00f, 0.00f, -6,  -5, 0.008f, 0, 0 },
    /* POSAUNE */ { 3.0f, 0.60f, 0.06f, 4, 0.00f, 0.00f, -8,  -5, 0.008f, 0, 0 },
};

// ---------------------------------------------------------------------------------------------------------------------
//  small tools
// ---------------------------------------------------------------------------------------------------------------------
void fftInPlace (std::vector<std::complex<double>>& a)    // e^{+i}, unnormalised: the inverse transform
{
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i)
    {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap (a[i], a[j]);
    }
    for (size_t len = 2; len <= n; len <<= 1)
    {
        const double ang = kTwoPi / (double) len;
        const std::complex<double> wl (std::cos (ang), std::sin (ang));
        for (size_t i = 0; i < n; i += len)
        {
            std::complex<double> w (1.0, 0.0);
            for (size_t k = 0; k < len / 2; ++k)
            {
                const auto u = a[i + k], v = a[i + k + len / 2] * w;
                a[i + k] = u + v;
                a[i + k + len / 2] = u - v;
                w *= wl;
            }
        }
    }
}

inline int nextPow2 (int x) { int p = 1; while (p < x) p <<= 1; return p; }
inline int log2i (int x)    { int l = 0; while ((1 << l) < x) ++l; return l; }

int nextPrime (int n)
{
    if (n < 3) return 3;
    if ((n & 1) == 0) ++n;
    for (;; n += 2)
    {
        bool p = true;
        for (int d = 3; d * d <= n; d += 2) if (n % d == 0) { p = false; break; }
        if (p) return n;
    }
}

inline float hermite (const float* p, float t)
{
    const float ym1 = p[-1], y0 = p[0], y1 = p[1], y2 = p[2];
    const float c1 = 0.5f * (y1 - ym1);
    const float c2 = ym1 - 2.5f * y0 + 2.0f * y1 - 0.5f * y2;
    const float c3 = 0.5f * (y2 - ym1) + 1.5f * (y0 - y1);
    return ((c3 * t + c2) * t + c1) * t + y0;
}

constexpr int SINE_BITS = 12, SINE_N = 1 << SINE_BITS;

// ---------------------------------------------------------------------------------------------------------------------
//  The building: early reflections from the image sources of a stone nave, then a 32-line feedback delay network
//  (Jot) with a diffusing all-pass in every line.  Every delay in the loop is a whole number of samples (an
//  interpolated read in a recirculating line is a low-pass applied hundreds of times a second), the decay is set per
//  line from its own length, and the treble dies faster than the middle, as air and stone make it.
// ---------------------------------------------------------------------------------------------------------------------
struct Room
{
    static constexpr int NL = 32, NSZ = 4, MAXT = 26;

    struct Cfg
    {
        int   len[NL] {}, ap[NL] {};
        float g[NL] {}, b[NL] {};
        int   dif[2][3] {};
        int   pre = 1;
        int   nt[2] {};
        int   td[2][MAXT] {};
        float tl[2][MAXT] {}, tr[2][MAXT] {};
        float lateGain = 1.0f;
        double rt = 2.0;
    };

    Cfg cfg[NSZ];
    int cur = 2;
    double fs = 48000.0;
    uint32_t w = 0;
    std::vector<float> er[2];   uint32_t erMask = 0;
    std::vector<float> line[NL]; uint32_t lMask = 0;
    std::vector<float> apb[NL];  uint32_t aMask = 0;
    std::vector<float> dfb[2][3]; uint32_t dMask = 0;
    float lp[NL] {}, hL[NL] {}, hR[NL] {}, hIn[NL] {};
    float dn = 1.0e-18f;

    static constexpr float kApG = 0.5f, kDifG = 0.6f, kErGain = 0.5f;

    void prepare (double fsr)
    {
        fs = fsr;
        // line lengths (ms, for the CHURCH) spread evenly in the logarithm between 37 and 151 ms, nudged off any pattern
        double base[NL], apF[NL];
        static const double apPat[8] = { 0.21, 0.13, 0.19, 0.11, 0.23, 0.15, 0.17, 0.12 };
        for (int i = 0; i < NL; ++i)
        {
            base[i] = 37.0 * std::pow (151.0 / 37.0, (i + 0.37 * std::sin (1.7 * i + 0.4)) / (NL - 1.0));
            apF[i] = apPat[(i * 3) & 7] * (1.0 + 0.04 * std::cos (2.3 * i));
            auto par = [] (int x) { x ^= x >> 4; x ^= x >> 2; x ^= x >> 1; return (x & 1) ? -1.0f : 1.0f; };
            hL[i] = par (i & 5); hR[i] = par (i & 26); hIn[i] = par (i & 12) * 0.5f;
        }
        static const double sizeDelay[NSZ] = { 0.40, 0.65, 1.00, 1.55 };
        static const double sizeDim[NSZ]   = { 0.32, 0.60, 1.00, 1.65 };
        static const double sizeRt[NSZ]    = { 0.9, 2.1, 3.9, 7.0 };
        static const double difMs[3] = { 4.7, 7.9, 12.3 };

        int maxLine = 0, maxAp = 0, maxDif = 0, maxEr = 0;
        for (int s = 0; s < NSZ; ++s)
        {
            Cfg& c = cfg[s];
            c.rt = sizeRt[s];
            for (int i = 0; i < NL; ++i)
            {
                c.len[i] = nextPrime ((int) std::lround (base[i] * sizeDelay[s] * 0.001 * fs));
                c.ap[i]  = nextPrime ((int) std::lround (base[i] * sizeDelay[s] * apF[i] * 0.001 * fs));
                // an all-pass holds the signal for exactly its own length, so the loop is len + ap long
                const double T = (c.len[i] + c.ap[i]) / fs;
                const double gdc = std::pow (10.0, -3.0 * T / c.rt);
                const double gny = std::pow (10.0, -3.0 * T / (0.15 * c.rt));
                const double r = gny / gdc;
                c.g[i] = (float) gdc;
                c.b[i] = (float) ((1.0 - r) / (1.0 + r));
                maxLine = std::max (maxLine, c.len[i]);
                maxAp = std::max (maxAp, c.ap[i]);
            }
            for (int ch = 0; ch < 2; ++ch)
                for (int k = 0; k < 3; ++k)
                {
                    c.dif[ch][k] = nextPrime ((int) std::lround (difMs[k] * (ch ? 1.07 : 1.0) * std::sqrt (sizeDelay[s]) * 0.001 * fs));
                    maxDif = std::max (maxDif, c.dif[ch][k]);
                }

            // the image sources of a shoebox nave: organ on the west gallery, the listener a third of the way down
            const double W = 15.0 * sizeDim[s], H = 17.0 * sizeDim[s], Lz = 46.0 * sizeDim[s], cs = 343.0;
            const double lx = W * 0.54, ly = std::min (1.6, H * 0.3), lz = Lz * 0.38;
            for (int ch = 0; ch < 2; ++ch)
            {
                const double sx = W * (ch ? 0.63 : 0.37), sy = H * 0.42, sz = std::min (1.5, Lz * 0.05);
                const double d0 = std::sqrt ((sx - lx) * (sx - lx) + (sy - ly) * (sy - ly) + (sz - lz) * (sz - lz));
                int nt = 0;
                for (int kx = -2; kx <= 2; ++kx)
                    for (int ky = -2; ky <= 2; ++ky)
                        for (int kz = -2; kz <= 2; ++kz)
                        {
                            const int order = std::abs (kx) + std::abs (ky) + std::abs (kz);
                            if (order == 0 || order > 2 || nt >= MAXT) continue;
                            auto img = [] (int k, double D, double x) { return (k & 1) ? k * D + (D - x) : k * D + x; };
                            const double ix = img (kx, W, sx), iy = img (ky, H, sy), iz = img (kz, Lz, sz);
                            const double dx = ix - lx, dy = iy - ly, dz = iz - lz;
                            const double dd = std::sqrt (dx * dx + dy * dy + dz * dz);
                            double gain = (d0 / dd) * std::pow (0.86, order);
                            if (ky < 0) gain *= 0.6;                           // the floor: pews and people
                            const double pan = dx / std::max (1.0e-6, std::sqrt (dx * dx + dz * dz));
                            c.td[ch][nt] = std::max (1, (int) std::lround ((dd - d0) / cs * fs));
                            c.tl[ch][nt] = (float) (gain * std::sqrt (0.5 * (1.0 - 0.8 * pan)));
                            c.tr[ch][nt] = (float) (gain * std::sqrt (0.5 * (1.0 + 0.8 * pan)));
                            maxEr = std::max (maxEr, c.td[ch][nt]);
                            ++nt;
                        }
                c.nt[ch] = nt;
            }
            c.pre = std::max (1, (int) std::lround ((0.008 + 0.014 * sizeDim[s]) * fs));
            maxEr = std::max (maxEr, c.pre);
        }

        auto alloc = [] (std::vector<float>& v, int n, uint32_t& mask) { const int p = nextPow2 (n + 4); v.assign ((size_t) p, 0.0f); mask = (uint32_t) p - 1; };
        for (int ch = 0; ch < 2; ++ch) alloc (er[ch], maxEr, erMask);
        for (int i = 0; i < NL; ++i) { alloc (line[i], maxLine, lMask); alloc (apb[i], maxAp, aMask); }
        for (int ch = 0; ch < 2; ++ch) for (int k = 0; k < 3; ++k) alloc (dfb[ch][k], maxDif, dMask);

        // Measured, not modelled: the late field's level is set so that a steady sound fed to both inputs comes back
        // with the power of its direct sound (the reverberant level a listener at the critical distance hears).
        for (int s = 0; s < NSZ; ++s)
        {
            cur = s; clear();
            cfg[s].lateGain = 1.0f;
            double e = 0.0;
            const int N = (int) (cfg[s].rt * 1.7 * fs);
            for (int i = 0; i < N; ++i)
            {
                float eL, eR, lL, lR;
                const float x = (i == 0) ? 1.0f : 0.0f;
                tick (x, x, eL, eR, lL, lR);
                e += (double) lL * lL + (double) lR * lR;
            }
            cfg[s].lateGain = (float) std::sqrt (2.0 / std::max (1.0e-12, e));
        }
        cur = 2; clear();
    }

    void clear()
    {
        for (int ch = 0; ch < 2; ++ch) std::fill (er[ch].begin(), er[ch].end(), 0.0f);
        for (int i = 0; i < NL; ++i) { std::fill (line[i].begin(), line[i].end(), 0.0f); std::fill (apb[i].begin(), apb[i].end(), 0.0f); lp[i] = 0.0f; }
        for (int ch = 0; ch < 2; ++ch) for (int k = 0; k < 3; ++k) std::fill (dfb[ch][k].begin(), dfb[ch][k].end(), 0.0f);
        w = 0;
    }

    inline void tick (float xl, float xr, float& eL, float& eR, float& lL, float& lR)
    {
        const Cfg& c = cfg[cur];
        dn = -dn;
        er[0][w & erMask] = xl + dn;
        er[1][w & erMask] = xr - dn;

        float el = 0.0f, erv = 0.0f;
        for (int ch = 0; ch < 2; ++ch)
        {
            const float* buf = er[ch].data();
            const int nt = c.nt[ch];
            for (int t = 0; t < nt; ++t)
            {
                const float v = buf[(w - (uint32_t) c.td[ch][t]) & erMask];
                el += c.tl[ch][t] * v;
                erv += c.tr[ch][t] * v;
            }
        }
        eL = el * kErGain; eR = erv * kErGain;

        float in[2];
        for (int ch = 0; ch < 2; ++ch)
        {
            float x = er[ch][(w - (uint32_t) c.pre) & erMask];
            for (int k = 0; k < 3; ++k)
            {
                float* buf = dfb[ch][k].data();
                const float dl = buf[(w - (uint32_t) c.dif[ch][k]) & dMask];
                const float y = -kDifG * x + dl;
                buf[w & dMask] = x + kDifG * y;
                x = y;
            }
            in[ch] = x;
        }

        float v[NL];
        float sl = 0.0f, sr = 0.0f;
        for (int i = 0; i < NL; ++i)
        {
            const float dly = line[i][(w - (uint32_t) c.len[i]) & lMask];
            sl += hL[i] * dly; sr += hR[i] * dly;
            float* ab = apb[i].data();
            const float a = ab[(w - (uint32_t) c.ap[i]) & aMask];
            const float y = -kApG * dly + a;
            ab[w & aMask] = dly + kApG * y;
            lp[i] = (1.0f - c.b[i]) * y + c.b[i] * lp[i];
            v[i] = c.g[i] * lp[i];
        }
        // fast Walsh-Hadamard, orthonormal with the 1/sqrt(32)
        for (int h = 1; h < NL; h <<= 1)
            for (int i = 0; i < NL; i += h << 1)
                for (int j = i; j < i + h; ++j) { const float x = v[j], y = v[j + h]; v[j] = x + y; v[j + h] = x - y; }
        for (int i = 0; i < NL; ++i)
            line[i][w & lMask] = 0.176776695f * v[(i + 1) & (NL - 1)] + in[i & 1] * hIn[i];   // the rotation keeps the matrix from being its own inverse

        lL = sl * 0.25f * c.lateGain; lR = sr * 0.25f * c.lateGain;
        ++w;
    }
};

// ---------------------------------------------------------------------------------------------------------------------
struct Pipe
{
    const float* tab = nullptr;    // one cycle, with guard samples either side
    int   shift = 20;              // phase >> shift = the sample
    float fscale = 0.0f;           // (phase & mask) * fscale = the fraction
    float a1 = 0.0f;               // the fundamental in that cycle
    uint32_t ph1 = 0;              // and its phase
    double baseHz = 440.0;         // equal-tempered, footage and celeste in
    float amp = 0.0f;
    float windUse = 0.0f;
    float kF = 0, kH = 0, kO = 0, kB = 0, kRF = 0, kRH = 0;    // per control period
    float endAge = 0.2f;
    float ov = 0, pitchAtk = 0, pitchRel = 0, kappa = 0;
    float detune = 0;              // -1..1, this pipe's place in the tuning scatter
    float detuneMul = 1;
    float onset = 0;               // seconds before the pipe starts to speak
    float noiseK = 0, burstK = 0;
    int   combD = 0;
    float fb = 0, cE = 0, cL = 0, cN = 0;
    uint8_t bus = 0, pc = 0, div = 0;
    bool  noise = false, valid = false;
};

struct Voice
{
    uint32_t phase = 0, inc = 0;
    float gS = 0, gD = 0, gN = 0;
    uint32_t rng = 1;
    float* comb = nullptr;
    int combW = 0;
    float lpE = 0, lpL = 0, lpN = 0, lpN2 = 0, flut = 0;

    int pipe = -1;
    int state = 0;                 // 0 waiting, 1 speaking, 2 steady, 3 dying
    float wait = 0, eF = 1, eH = 1, eO = 1, eB = 1, gF = 0, gH = 0, relAge = 0, drift = 0, touch = 1;
    float kRelMul = 1;
};

constexpr int NVOICE = 512, NBUS = 8, NBUSES = NBUS * NDIV, MAXCTL = 128;

} // namespace

// =====================================================================================================================
struct Pipes::Impl
{
    double fs = 48000.0;
    int ctl = 32;
    bool prepared = false;

    float pv[PP_N];
    bool stopOn[NRANK] {};
    bool dirty = false;

    std::vector<float> arena;
    std::vector<Pipe> pipes;             // NRANK * 128
    std::vector<float> sine;
    std::vector<float> combMem;
    int combLen = 2048;

    Voice voices[NVOICE];
    int freeList[NVOICE]; int nFree = 0;
    int active[NVOICE];  int nActive = 0;
    std::vector<int16_t> voiceOf;        // NRANK * 128
    std::vector<uint32_t> want;          // NRANK * 128
    uint32_t gen = 1;
    bool keyDown[NDIV][128] {};
    float keyVel[NDIV][128] {};

    Rng rng { 0x0DD0A11u };

    // the wind
    double press[NDIV] { 1, 1, 1 }, pvel[NDIV] {}, turb[NDIV] {};
    float qRef[NDIV] { 1, 1, 1 }, pRef[NDIV] { 1, 1, 1 }, rankPow[NRANK] {};
    float tremDepth[NDIV] {};
    double tremPhase = 0.0;
    float tremNow[NDIV] {};

    // the case
    std::vector<float> ring[NBUSES]; uint32_t ringMask = 0, ringW = 0;
    int dlyL[NBUSES] {}, dlyR[NBUSES] {};
    float busX[NBUSES] {};
    float boxLp[NBUS] {};
    float sMakeup[NDIV] { 1, 1, 1 }, sBox = 1.0f, sRoom = 0.5f, sWidth = 0.8f;

    Room room;
    int roomSize = 2, pendingSize = -1;
    float roomDuck = 1.0f;

    long long quiet = 0;
    bool isIdle = true;
    int panicLeft = 0, panicLen = 1;

    static constexpr float kMaster = 0.0270f;

    // -----------------------------------------------------------------------------------------------------------------
    void prepare (double fsr, int)
    {
        fs = fsr;
        ctl = clampi (nextPow2 ((int) (fs / 1500.0 + 0.5)), 16, MAXCTL);
        if (ctl > (int) (fs / 1100.0)) ctl >>= 1;
        ctl = clampi (ctl, 16, MAXCTL);

        sine.assign (SINE_N + 2, 0.0f);
        for (int i = 0; i < SINE_N + 2; ++i) sine[(size_t) i] = (float) std::sin (kTwoPi * i / SINE_N);

        combLen = nextPow2 ((int) (fs / 24.0));
        combMem.assign ((size_t) NVOICE * (size_t) combLen, 0.0f);
        for (int i = 0; i < NVOICE; ++i) voices[i].comb = combMem.data() + (size_t) i * (size_t) combLen;

        buildPipes();

        const int rl = nextPow2 ((int) (0.02 * fs));
        for (int b = 0; b < NBUSES; ++b) ring[b].assign ((size_t) rl, 0.0f);
        ringMask = (uint32_t) rl - 1;
        for (int b = 0; b < NBUSES; ++b)
        {
            const int dv = b / NBUS, k = b % NBUS;
            const float x = -1.0f + 2.0f * (k + 0.5f) / NBUS;
            busX[b] = x;
            const double depth = (dv == SWELL ? 0.007 : (dv == PED ? 0.003 : 0.0005));     // the swell stands behind
            const double itd = 0.00045 * x;                                                  // a spaced pair of microphones
            dlyL[b] = 1 + (int) std::lround ((depth + std::max (0.0, itd)) * fs);
            dlyR[b] = 1 + (int) std::lround ((depth + std::max (0.0, -itd)) * fs);
        }

        room.prepare (fs);
        voiceOf.assign ((size_t) NRANK * 128, (int16_t) -1);
        want.assign ((size_t) NRANK * 128, 0u);
        prepared = true;
        reset();
        applyStops();
    }

    static int clampi (int x, int a, int b) { return x < a ? a : (x > b ? b : x); }
    static bool isReedPipe (const Pipe& p) { return p.kappa < 0.02f; }

    // -----------------------------------------------------------------------------------------------------------------
    void buildPipes()
    {
        pipes.assign ((size_t) NRANK * 128, Pipe());
        struct Tmp { size_t off; int M; };
        std::vector<Tmp> tmp ((size_t) NRANK * 128);
        std::vector<float> data;
        data.reserve (6u << 20);
        std::vector<std::complex<double>> spec;
        std::vector<double> db;
        const double fTop = std::min (20000.0, 0.45 * fs);
        const double dtc = ctl / fs;

        for (int r = 0; r < NRANK; ++r)
        {
            const RankDef& rd = kRanks[r];
            const FamilySpeech& sp = kSpeech[rd.fam];
            for (int note = 0; note < 128; ++note)
            {
                Pipe& p = pipes[(size_t) r * 128 + (size_t) note];
                double h = rd.harm;
                if (rd.mix != 0)
                {
                    const int o = clampi ((note - 36) / 12, 0, 4);
                    h = (rd.mix == 1 ? kMixIV : kScharf)[note < 36 ? 0 : o][rd.mixRank];
                }
                double f = mtof (note) * h * std::pow (2.0, rd.celeste / 1200.0);
                while (f > 9000.0) f *= 0.5;       // the smallest pipes repeat an octave lower, as they do
                while (f < 15.8)   f *= 2.0;
                p.baseHz = f;
                p.pc = (uint8_t) (note % 12);
                p.div = (uint8_t) rd.div;
                p.valid = true;

                Rng pr ((uint32_t) (0x51ED270Bu + (uint32_t) r * 7919u + (uint32_t) note * 104729u));
                for (int i = 0; i < 4; ++i) pr.next();

                // ---- the cycle ----
                const int nMax = clampi ((int) (fTop / (f * 1.03)), 1, 512);
                db.assign ((size_t) nMax + 1, -200.0);
                double top = -200.0;
                for (int n = 1; n <= nMax; ++n)
                {
                    // each pipe's own resonances lift and dip its harmonics a little (the voicer's ear evens it out, never fully)
                    const double irr = (n == 1 ? 0.5 : 1.6) * pr.bip();
                    db[(size_t) n] = harmDb (rd.fam, n, f, rd.bright) + irr;
                    top = std::max (top, db[(size_t) n]);
                }
                int N = 1;
                for (int n = 1; n <= nMax; ++n) if (db[(size_t) n] > top - 78.0) N = n;
                const int M = clampi (nextPow2 (N <= 128 ? 16 * N : 8 * N), 256, 4096);   // the cubic read's images of the strongest harmonics stay 100 dB down
                spec.assign ((size_t) M, std::complex<double> (0.0, 0.0));
                double pw = 0.0, a1 = 0.0, phi1 = 0.0;
                const bool reed = isReed (rd.fam);
                // reeds: a pulse a cycle (the tongue shuts), smeared over about a sixth of the period by the resonator's
                // dispersion; flues: the harmonics scatter, a rounder wave
                const double fcRef = rd.fam == POSAUNE ? 1200.0 : (rd.fam == OBOE ? 3000.0 : 2200.0);
                const double gamma = 0.5 * f / fcRef;
                for (int n = 1; n <= N; ++n)
                {
                    const double a = std::pow (10.0, db[(size_t) n] / 20.0);
                    const double phi = reed ? (kPi * 0.5 + 0.3 * pr.bip() + gamma * n * n)
                                            : (1.4 * pr.bip() + 0.02 * n * n);
                    spec[(size_t) n] = std::polar (a, phi);
                    pw += 0.5 * a * a;
                    if (n == 1) { a1 = a; phi1 = phi; }
                }
                fftInPlace (spec);
                const double norm = 1.0 / std::sqrt (std::max (1.0e-30, pw));
                tmp[(size_t) r * 128 + (size_t) note] = { data.size(), M };
                data.push_back ((float) (spec[(size_t) M - 1].imag() * norm));
                for (int i = 0; i < M; ++i) data.push_back ((float) (spec[(size_t) i].imag() * norm));
                data.push_back ((float) (spec[0].imag() * norm));
                data.push_back ((float) (spec[1].imag() * norm));
                p.shift = 32 - log2i (M);
                p.fscale = 1.0f / (float) (1u << p.shift);
                p.a1 = (float) (a1 * norm);
                double ph = phi1 / kTwoPi; ph -= std::floor (ph);
                p.ph1 = (uint32_t) (ph * 4294967296.0);

                // ---- level, place, wind ----
                const double oct = std::log2 (f / 261.63);
                const double keyDb = reed ? clampd (-0.8 * oct, -3.0, 4.0) : clampd (-1.2 * oct, -4.0, 5.0);
                p.amp = (float) dbToGain (rd.levelDb + keyDb + 0.7 * pr.bip());
                p.windUse = p.amp * p.amp * (float) clampd (std::pow (261.63 / f, 0.7), 0.2, 12.0);
                p.detune = (float) pr.bip();
                p.detuneMul = reed ? 1.8f : (h >= 3.0 ? 0.7f : 1.0f);

                {
                    const bool ped = rd.div == PED;
                    const int c = ped ? clampi (note - 36, 0, 31) : clampi (note - 36, 0, 60);
                    const float fr = 1.0f - (float) c / (ped ? 31.0f : 60.0f);
                    float mag = ped ? 0.6f + 0.4f * fr : 0.12f + 0.88f * std::pow (fr, 0.8f);
                    if (h >= 3.0 && ! ped) mag *= 0.6f;                 // the small ranks stand in the middle
                    const float spread = rd.div == SWELL ? 0.55f : 1.0f;
                    const float x = ((note & 1) ? 1.0f : -1.0f) * mag * spread;   // C side and C# side
                    p.bus = (uint8_t) (rd.div * NBUS + clampi ((int) ((x + 1.0f) * 0.5f * NBUS), 0, NBUS - 1));
                }

                // ---- speech ----
                const double per = 1.0 / f;
                const double tauF = clampd (sp.nTau * std::pow (f / 261.63, 0.3) * per, 0.004, sp.capTau) * (1.0 + 0.15 * pr.bip());
                const double tauH = tauF * sp.hRatio;
                const double tauR = clampd (sp.nRel * per, 0.006, 0.15);
                const double tauB = clampd (5.0 * per, 0.006, 0.06);
                p.kF = (float) std::exp (-dtc / tauF);
                p.kH = (float) std::exp (-dtc / tauH);
                p.kO = (float) std::exp (-dtc / (1.5 * tauF));
                p.kB = (float) std::exp (-dtc / tauB);
                p.kRF = (float) std::exp (-dtc / tauR);
                p.kRH = (float) std::exp (-dtc / (0.5 * tauR));
                p.ov = 0.8f * sp.chiff;
                p.pitchAtk = sp.pitchAtk;
                p.pitchRel = sp.pitchRel;
                p.kappa = sp.kappa;
                p.onset = (float) (0.001 + 0.005 * pr.uni() + std::min (0.012, 0.6 * per));

                // ---- the pipe as a passive resonator (the chiff's ring, the colour of the wind noise) ----
                p.noise = sp.noise > 0.0f && f < 3200.0;
                double ringT = 0.0;
                if (p.noise)
                {
                    const bool st = isStopped (rd.fam);
                    // the passive resonances lie sharp of the harmonics they will be pulled to (Pykett: 4-17 %)
                    double D = st ? fs / (2.0 * f * 1.03) : fs / (f * 1.05);
                    double q = sp.q;
                    while (D > combLen - 2) { D *= 0.5; q *= 0.5; }
                    p.combD = std::max (2, (int) std::lround (D));
                    const double g = std::exp (-kPi / q);
                    p.fb = (float) (st ? -std::sqrt (g) : g);
                    p.cE = (float) (1.0 - std::exp (-kTwoPi * std::min (1.5 * f, 0.2 * fs) / fs));
                    p.cL = (float) (1.0 - std::exp (-kTwoPi * clampd (sp.lpMul * f, 1500.0, 0.4 * fs) / fs));
                    // the jet's noise lies between about 1.5 and 16 times the pipe's pitch; the gains are for that band
                    const double fE = std::min (1.5 * f, 0.2 * fs), fN = clampd (16.0 * f, 2000.0, 9000.0);
                    p.cN = (float) (1.0 - std::exp (-kTwoPi * fN / fs));
                    const float bandNorm = (float) std::sqrt (0.5 * fs / std::max (500.0, 0.8 * fN - fE));
                    p.noiseK = 0.021f * sp.noise * bandNorm;
                    p.burstK = 0.5f * sp.chiff * bandNorm;
                    ringT = std::min (0.5, 6.9 * q / (kPi * f));
                }
                p.endAge = (float) std::max (11.0 * tauR, ringT);
            }
        }

        arena.swap (data);
        for (size_t i = 0; i < pipes.size(); ++i) pipes[i].tab = arena.data() + tmp[i].off + 1;

        // what "a full chord" means to each division's bellows, and each division's full power
        static const int chord[8] = { 36, 48, 52, 55, 60, 64, 67, 72 };
        for (int dv = 0; dv < NDIV; ++dv) { qRef[dv] = 0.0f; pRef[dv] = 0.0f; }
        for (int r = 0; r < NRANK; ++r)
        {
            const int dv = kRanks[r].div;
            rankPow[r] = (float) dbToGain (2.0 * kRanks[r].levelDb);
            pRef[dv] += rankPow[r];
            for (int k = 0; k < (dv == PED ? 2 : 8); ++k) qRef[dv] += pipes[(size_t) r * 128 + (size_t) chord[k]].windUse;
        }
    }

    // -----------------------------------------------------------------------------------------------------------------
    void clearAudio()
    {
        nActive = 0; nFree = 0;
        for (int i = NVOICE - 1; i >= 0; --i) { freeList[nFree++] = i; voices[i].pipe = -1; }
        if (! voiceOf.empty()) std::fill (voiceOf.begin(), voiceOf.end(), (int16_t) -1);
        for (int dv = 0; dv < NDIV; ++dv) { press[dv] = 1.0; pvel[dv] = 0.0; turb[dv] = 0.0; tremNow[dv] = 0.0f; }
        for (int b = 0; b < NBUSES; ++b) std::fill (ring[b].begin(), ring[b].end(), 0.0f);
        for (int k = 0; k < NBUS; ++k) boxLp[k] = 0.0f;
        ringW = 0;
        room.clear();
        roomDuck = 1.0f;
        quiet = 0; isIdle = true;
    }

    void reset()
    {
        if (! prepared) return;
        std::memset (keyDown, 0, sizeof (keyDown));
        clearAudio();
        rng = Rng (0x0DD0A11u);
        tremPhase = 0.0;
        for (int dv = 0; dv < NDIV; ++dv) tremDepth[dv] = 0.0f;
        panicLeft = 0;
        dirty = true;
        snapSmoothers();
    }

    void applyStops()
    {
        for (int r = 0; r < NRANK; ++r)
        {
            const bool on = pv[kRanks[r].param] >= 0.5f;
            if (on != stopOn[r]) { stopOn[r] = on; dirty = true; }
        }
    }

    float makeupTarget (int dv) const
    {
        float pw = 0.0f;
        for (int r = 0; r < NRANK; ++r) if (kRanks[r].div == dv && stopOn[r]) pw += rankPow[r];
        if (pw <= 0.0f) return 1.0f;
        // half (in dB) of the loudness a small registration loses against the full division is given back
        return std::min (2.8f, std::pow (pRef[dv] / pw, 0.25f));
    }

    void snapSmoothers()
    {
        for (int dv = 0; dv < NDIV; ++dv) sMakeup[dv] = makeupTarget (dv);
        sBox = clampf (pv[pp_swellbox], 0.0f, 1.0f);
        sRoom = clampf (pv[pp_room], 0.0f, 1.0f);
        sWidth = clampf (pv[pp_width], 0.0f, 1.0f);
        roomSize = clampi ((int) (pv[pp_room_size] + 0.5f), 0, 3);
        room.cur = roomSize; pendingSize = -1;
    }

    void setParams (const float* v)
    {
        for (int i = 0; i < PP_N; ++i) pv[i] = v[i];
        applyStops();
        static const int cp[3] = { pp_cp_sw_gt, pp_cp_gt_pd, pp_cp_sw_pd };
        bool c[3];
        for (int i = 0; i < 3; ++i) c[i] = pv[cp[i]] >= 0.5f;
        if (c[0] != coupler[0] || c[1] != coupler[1] || c[2] != coupler[2]) { coupler[0] = c[0]; coupler[1] = c[1]; coupler[2] = c[2]; dirty = true; }
        const int sz = clampi ((int) (pv[pp_room_size] + 0.5f), 0, 3);
        if (sz != roomSize && sz != pendingSize) pendingSize = sz;
        if (isIdle && nActive == 0) snapSmoothers();
    }
    bool coupler[3] {};

    // -----------------------------------------------------------------------------------------------------------------
    void startVoice (int r, int note, float vel)
    {
        const size_t pi = (size_t) r * 128 + (size_t) note;
        const Pipe& p = pipes[pi];
        int vi = voiceOf[pi];
        if (vi >= 0)
        {
            Voice& v = voices[vi];
            if (v.state == 3)       // the key came back before the pipe had died: it speaks again from where it is
            {
                v.state = 1;
                v.eF = 1.0f - std::sqrt (clampf (v.gF, 0.0f, 1.0f));
                v.eH = 1.0f - clampf (v.gH, 0.0f, 1.0f);
                v.eO = 0.0f; v.eB = 0.3f; v.relAge = 0.0f; v.kRelMul = 1.0f;
            }
            return;
        }
        if (nFree == 0)
        {
            // steal the pipe that has died away furthest
            int best = -1; float bg = 2.0f;
            for (int i = 0; i < nActive; ++i) { const Voice& o = voices[active[i]]; if (o.state == 3 && o.gF < bg) { bg = o.gF; best = i; } }
            if (best < 0) return;
            killAt (best);
        }
        vi = freeList[--nFree];
        Voice& v = voices[vi];
        v.pipe = (int) pi;
        v.phase = rng.next();
        v.inc = 0;
        v.gS = v.gD = v.gN = 0.0f;
        v.rng = rng.next() | 1u;
        v.combW = 0; v.lpE = v.lpL = v.lpN = v.lpN2 = 0.0f; v.flut = 0.0f;
        if (p.noise) std::memset (v.comb, 0, sizeof (float) * (size_t) combLen);
        v.state = 0;
        v.wait = p.onset * (0.6f + 0.8f * (float) rng.uni());
        v.eF = v.eH = v.eO = v.eB = 1.0f;
        v.gF = v.gH = 0.0f; v.relAge = 0.0f; v.drift = (float) rng.bip();
        v.touch = 0.7f + 0.6f * clampf (vel, 0.0f, 1.0f);
        v.kRelMul = 1.0f;
        voiceOf[pi] = (int16_t) vi;
        active[nActive++] = vi;
    }

    void killAt (int ai)
    {
        const int vi = active[ai];
        voiceOf[(size_t) voices[vi].pipe] = -1;
        voices[vi].pipe = -1;
        freeList[nFree++] = vi;
        active[ai] = active[--nActive];
    }

    /** Keys, stops and couplers decide which pipes should sound: start those that do not, let go those that should not. */
    void sync()
    {
        dirty = false;
        ++gen;
        for (int dv = 0; dv < NDIV; ++dv)
            for (int note = 0; note < 128; ++note)
            {
                float vel = -1.0f;
                if (keyDown[dv][note]) vel = keyVel[dv][note];
                if (dv == SWELL && coupler[0] && keyDown[GREAT][note]) vel = std::max (vel, keyVel[GREAT][note]);
                if (dv == GREAT && coupler[1] && keyDown[PED][note])   vel = std::max (vel, keyVel[PED][note]);
                if (dv == SWELL && coupler[2] && keyDown[PED][note])   vel = std::max (vel, keyVel[PED][note]);
                if (vel < 0.0f) continue;
                for (int r = 0; r < NRANK; ++r)
                {
                    if (kRanks[r].div != dv || ! stopOn[r]) continue;
                    want[(size_t) r * 128 + (size_t) note] = gen;
                    startVoice (r, note, vel);
                }
            }
        for (int i = 0; i < nActive; ++i)
        {
            Voice& v = voices[active[i]];
            if (v.state != 3 && want[(size_t) v.pipe] != gen)
            {
                if (v.state == 0) { killAt (i); --i; continue; }      // it never spoke
                v.state = 3; v.relAge = 0.0f;
            }
        }
    }

    // -----------------------------------------------------------------------------------------------------------------
    template <bool DUAL, bool NOISE>
    inline void run (Voice& v, const Pipe& p, float* out, int len, float gS1, float gD1, float gN1)
    {
        const float inv = 1.0f / (float) len;
        float gS = v.gS, gD = v.gD, gN = v.gN;
        const float dS = (gS1 - gS) * inv, dD = (gD1 - gD) * inv, dN = (gN1 - gN) * inv;
        uint32_t ph = v.phase;
        const uint32_t inc = v.inc, mask = (1u << p.shift) - 1u;
        const int shift = p.shift;
        const float fscale = p.fscale;
        const float* tab = p.tab;
        const float* sn = sine.data();
        uint32_t rs = v.rng;
        float lpE = v.lpE, lpL = v.lpL, lpN = v.lpN, lpN2 = v.lpN2;
        float* comb = v.comb;
        int cw = v.combW;
        const int cmask = combLen - 1, cD = p.combD;
        const float fb = p.fb, cE = p.cE, cL = p.cL, cN = p.cN;

        for (int i = 0; i < len; ++i)
        {
            float y = gS * hermite (tab + (ph >> shift), (float) (ph & mask) * fscale);
            if (DUAL)
            {
                const uint32_t q = ph + p.ph1;
                const uint32_t ix = q >> (32 - SINE_BITS);
                const float fr = (float) (q & ((1u << (32 - SINE_BITS)) - 1u)) * (1.0f / (float) (1u << (32 - SINE_BITS)));
                y += gD * (sn[ix] + fr * (sn[ix + 1] - sn[ix]));
            }
            if (NOISE)
            {
                rs = rs * 1664525u + 1013904223u;
                lpN += cN * ((float) (int32_t) rs * 4.6566129e-10f * gN - lpN);
                lpN2 += cN * (lpN - lpN2);
                const float wn = lpN2;
                lpE += cE * (wn - lpE);
                lpL += cL * (comb[(cw - cD) & cmask] - lpL);
                const float c = (wn - lpE) + fb * lpL;
                comb[cw & cmask] = c;
                ++cw;
                y += c;
            }
            out[i] += y;
            ph += inc;
            gS += dS; gD += dD; gN += dN;
        }
        v.phase = ph; v.gS = gS1; v.gD = gD1; v.gN = gN1;
        v.rng = rs; v.lpE = undenorm (lpE); v.lpL = undenorm (lpL); v.lpN = undenorm (lpN); v.lpN2 = undenorm (lpN2); v.combW = cw & cmask;
    }

    // -----------------------------------------------------------------------------------------------------------------
    void render (float* L, float* R, int n)
    {
        if (! prepared) return;
        int done = 0;
        while (done < n)
        {
            const int len = std::min (ctl, n - done);
            if (dirty) sync();
            if (isIdle && nActive == 0 && panicLeft == 0) { done += len; continue; }
            chunk (L + done, R + done, len);
            done += len;
        }
    }

    void chunk (float* L, float* R, int len)
    {
        const double dt = len / fs;
        const float rel = (float) len / (float) ctl;
        const bool full = len == ctl;
        const float chiff = clampf (pv[pp_chiff], 0.0f, 1.0f), air = clampf (pv[pp_air], 0.0f, 1.0f);
        const float age = clampf (pv[pp_detune], 0.0f, 1.0f), windAmt = clampf (pv[pp_wind], 0.0f, 1.0f);
        const float scatter = age > 0.0f ? 0.4f + 3.6f * age : 0.0f;
        const float wander  = age > 0.0f ? 0.3f + 1.3f * age : 0.0f;
        const float* temper = kTemper[clampi ((int) (pv[pp_temper] + 0.5f), 0, 4)];
        const float temperA = temper[9];

        // ---- the tremulants ----
        tremPhase += dt * clampd (pv[pp_trem_rate], 1.0, 12.0);
        tremPhase -= std::floor (tremPhase);
        const float tw = (float) (std::sin (kTwoPi * tremPhase) + 0.22 * std::sin (2.0 * kTwoPi * tremPhase + 0.6));
        const float tdep = 0.12f * clampf (pv[pp_trem_depth], 0.0f, 1.0f);
        const float tk = 1.0f - std::exp (-(float) dt / 0.25f);
        tremDepth[SWELL] += tk * ((pv[pp_sw_trem] >= 0.5f ? tdep : 0.0f) - tremDepth[SWELL]);
        tremDepth[GREAT] += tk * ((pv[pp_gt_trem] >= 0.5f ? tdep : 0.0f) - tremDepth[GREAT]);
        for (int dv = 0; dv < NDIV; ++dv) tremNow[dv] = tremDepth[dv] > 1.0e-5f ? tremDepth[dv] * tw : 0.0f;

        // ---- the pipes ----
        float bus[NBUSES][MAXCTL];
        std::memset (bus, 0, sizeof (bus));
        float flow[NDIV] = { 0, 0, 0 };
        float pd[NDIV], bright[NDIV];
        for (int dv = 0; dv < NDIV; ++dv)
        {
            pd[dv] = (float) press[dv] + tremNow[dv];
            bright[dv] = 1.0f + 1.5f * tremNow[dv];
        }

        for (int ai = 0; ai < nActive; ++ai)
        {
            Voice& v = voices[active[ai]];
            const Pipe& p = pipes[(size_t) v.pipe];
            if (v.state == 0)
            {
                v.wait -= (float) dt;
                if (v.wait > 0.0f) { flow[p.div] += p.windUse; continue; }
                v.state = 1;
            }
            bool dead = false;
            if (v.state == 1)
            {
                if (full) { v.eF *= p.kF; v.eH *= p.kH; v.eO *= p.kO; v.eB *= p.kB; }
                else { v.eF *= std::pow (p.kF, rel); v.eH *= std::pow (p.kH, rel); v.eO *= std::pow (p.kO, rel); v.eB *= std::pow (p.kB, rel); }
                v.gF = (1.0f - v.eF) * (1.0f - v.eF);
                v.gH = (1.0f - v.eH) * (1.0f + p.ov * chiff * v.touch * v.eO);
                if (v.eF < 1.0e-4f) { v.state = 2; v.gF = v.gH = 1.0f; v.eF = v.eB = 0.0f; }
            }
            else if (v.state == 3)
            {
                const float m = rel * v.kRelMul;
                if (full && v.kRelMul == 1.0f) { v.gF *= p.kRF; v.gH *= p.kRH; }
                else { v.gF *= std::pow (p.kRF, m); v.gH *= std::pow (p.kRH, m); }
                v.eB *= full ? p.kB : std::pow (p.kB, rel);
                v.relAge += (float) dt * v.kRelMul;
                if (v.relAge >= p.endAge) { dead = true; v.gF = v.gH = 0.0f; }
            }
            flow[p.div] += p.windUse * (v.state == 3 ? v.gF : 1.0f);

            // the pitch: this pipe's tuning, the temperament, its wandering, the wind, its speech
            v.rng = v.rng * 1664525u + 1013904223u;
            v.drift = v.drift * 0.996f + 0.0894f * ((float) (int32_t) v.rng * 4.6566129e-10f) * 1.732f;
            float cents = p.detune * p.detuneMul * scatter + (temper[p.pc] - temperA) + v.drift * wander * p.detuneMul
                        + p.kappa * 1731.0f * (pd[p.div] - 1.0f)
                        + p.pitchAtk * v.eF * (0.4f + 1.6f * chiff);
            if (v.state == 3) cents += p.pitchRel * (0.5f + chiff) * (1.0f - v.gF) * (1.0f - v.gF);
            const double x = cents * 5.77622650e-4;
            v.inc = (uint32_t) (p.baseHz * (1.0 + x + 0.5 * x * x) / fs * 4294967296.0);

            // the jet is turbulent: the harmonics flicker a little, the upper ones most (none at WIND NOISE 0)
            float gFe = v.gF, gH = v.gH * bright[p.div];
            if (air > 0.0f && ! isReedPipe (p))
            {
                v.rng = v.rng * 1664525u + 1013904223u;
                v.flut = v.flut * 0.98f + 0.199f * 1.732f * ((float) (int32_t) v.rng * 4.6566129e-10f);
                const float fl = 0.10f * air * v.flut;
                gH *= 1.0f + fl; gFe *= 1.0f + 0.25f * fl;
            }
            const float amp = p.amp * pd[p.div];
            const float gS1 = amp * gH, gD1 = amp * p.a1 * (gFe - gH);
            const bool dual = std::fabs (gD1) > 1.0e-7f || std::fabs (v.gD) > 1.0e-7f;
            float* out = bus[p.bus];
            if (p.noise)
            {
                const float gN1 = amp * (air * p.noiseK * v.gF + chiff * p.burstK * v.eB * v.touch * (v.state == 3 ? v.gF : 1.0f));
                if (dual) run<true, true> (v, p, out, len, gS1, gD1, gN1); else run<false, true> (v, p, out, len, gS1, gD1, gN1);
            }
            else
            {
                if (dual) run<true, false> (v, p, out, len, gS1, gD1, 0.0f); else run<false, false> (v, p, out, len, gS1, gD1, 0.0f);
            }
            if (dead) { killAt (ai); --ai; }
        }

        // ---- the wind: a bellows (a mass on a spring) behind each division, loaded by what is sounding ----
        for (int dv = 0; dv < NDIV; ++dv)
        {
            const double q = flow[dv] / qRef[dv];
            rng.next();
            turb[dv] += (1.0 - std::exp (-dt * 50.0)) * (rng.bip() - turb[dv]);
            const double target = 1.0 - 0.10 * windAmt * q / (1.0 + 0.5 * q) + 0.012 * windAmt * turb[dv] * std::min (1.0, q * 4.0);
            const double w0 = kTwoPi * (dv == PED ? 2.6 : 3.4), zeta = 0.38;
            pvel[dv] += dt * (w0 * w0 * (target - press[dv]) - 2.0 * zeta * w0 * pvel[dv]);
            press[dv] += dt * pvel[dv];
        }

        // ---- the case: the swell box, each place on the chests to the two microphones and to the building ----
        const float sk = 1.0f - std::exp (-(float) dt / 0.03f);
        for (int dv = 0; dv < NDIV; ++dv) sMakeup[dv] += sk * (makeupTarget (dv) - sMakeup[dv]);
        const float box0 = sBox;
        sBox += sk * (clampf (pv[pp_swellbox], 0.0f, 1.0f) - sBox);
        sRoom += sk * (clampf (pv[pp_room], 0.0f, 1.0f) - sRoom);
        sWidth += sk * (clampf (pv[pp_width], 0.0f, 1.0f) - sWidth);
        (void) box0;

        {
            // shutters: closed, the box lets the bass through and little else
            const float open = sBox;
            const float fc = 500.0f * std::pow (40.0f, open);                  // 500 Hz .. 20 kHz
            const float cB = open > 0.995f ? 1.0f : 1.0f - std::exp (-(float) kTwoPi * std::min (fc, 0.45f * (float) fs) / (float) fs);
            const float gB = (float) dbToGain (-13.0 * std::pow (1.0 - open, 1.4));
            for (int k = 0; k < NBUS; ++k)
            {
                float* b = bus[SWELL * NBUS + k];
                float z = boxLp[k];
                for (int i = 0; i < len; ++i) { z += cB * (b[i] - z); b[i] = z * gB; }
                boxLp[k] = undenorm (z);
            }
        }

        float dl[MAXCTL], dr[MAXCTL], rl[MAXCTL], rr[MAXCTL];
        std::memset (dl, 0, sizeof (float) * (size_t) len); std::memset (dr, 0, sizeof (float) * (size_t) len);
        std::memset (rl, 0, sizeof (float) * (size_t) len); std::memset (rr, 0, sizeof (float) * (size_t) len);
        for (int b = 0; b < NBUSES; ++b)
        {
            const int dv = b / NBUS;
            const float mk = sMakeup[dv];
            const float th = busX[b] * sWidth * 0.70686f;                         // up to 40.5 degrees either side
            const float direct = (dv == SWELL ? 0.8f : 1.0f) * mk;
            const float gL = direct * 1.41421356f * std::cos (0.78539816f + th), gR = direct * 1.41421356f * std::sin (0.78539816f + th);
            const float tr = busX[b] * (0.35f + 0.65f * sWidth) * 0.78539816f;
            const float send = (dv == SWELL ? 1.1f : 1.0f) * mk;
            const float sL = send * 1.41421356f * std::cos (0.78539816f + tr), sR = send * 1.41421356f * std::sin (0.78539816f + tr);
            float* rg = ring[b].data();
            const float* x = bus[b];
            const uint32_t w0 = ringW, dL = (uint32_t) dlyL[b], dR = (uint32_t) dlyR[b];
            for (int i = 0; i < len; ++i)
            {
                const uint32_t w = w0 + (uint32_t) i;
                rg[w & ringMask] = x[i];
                dl[i] += gL * rg[(w - dL) & ringMask];
                dr[i] += gR * rg[(w - dR) & ringMask];
                rl[i] += sL * x[i];
                rr[i] += sR * x[i];
            }
        }
        ringW += (uint32_t) len;

        // ---- the building ----
        const float a = sRoom;
        const float dry = 1.0f - 0.6f * a, wet = 1.5f * a;
        const float norm = kMaster / std::sqrt (dry * dry + 1.25f * wet * wet);
        const float gDry = dry * norm, gWet = wet * norm;
        const float duckStep = (float) (1.0 / (0.03 * fs));
        float peak = 0.0f;
        for (int i = 0; i < len; ++i)
        {
            if (pendingSize >= 0)
            {
                roomDuck -= duckStep;
                if (roomDuck <= 0.0f) { roomDuck = 0.0f; room.clear(); room.cur = roomSize = pendingSize; pendingSize = -1; }
            }
            else if (roomDuck < 1.0f) roomDuck = std::min (1.0f, roomDuck + duckStep);

            float eL, eR, lL, lR;
            room.tick (rl[i], rr[i], eL, eR, lL, lR);
            float oL = gDry * dl[i] + gWet * roomDuck * (eL + lL);
            float oR = gDry * dr[i] + gWet * roomDuck * (eR + lR);
            if (panicLeft > 0)
            {
                const float pg = (float) panicLeft / (float) panicLen;
                oL *= pg; oR *= pg;
                if (--panicLeft == 0)
                {
                    L[i] += oL; R[i] += oR;
                    clearAudio();
                    dirty = true;
                    return;                 // the rest of this chunk is silence; new keys speak from the next
                }
            }
            L[i] += oL; R[i] += oR;
            peak = std::max (peak, std::max (std::fabs (oL), std::fabs (oR)));
        }

        // ---- has it all died away? ----
        if (nActive > 0) { quiet = 0; isIdle = false; }
        else
        {
            quiet += len;
            const long long tail = (long long) ((room.cfg[room.cur].rt * 1.8 + 0.4) * fs);
            if (quiet > tail || (quiet > (long long) (0.3 * fs) && peak < 1.0e-9f && a <= 0.0f && sRoom < 1.0e-4f))
            {
                clearAudio();
                snapSmoothers();
            }
        }
    }

    void allNotesOff()
    {
        std::memset (keyDown, 0, sizeof (keyDown));
        dirty = true;
        if (nActive > 0 || ! isIdle)
        {
            for (int i = 0; i < nActive; ++i) { Voice& v = voices[active[i]]; if (v.state != 0) { v.state = 3; v.kRelMul = 6.0f; } }
            panicLen = std::max (8, (int) (0.06 * fs));
            panicLeft = panicLen;
        }
    }
};

// =====================================================================================================================
Pipes::Pipes() : d (new Impl()) { for (int i = 0; i < PP_N; ++i) d->pv[i] = kDefaults[i]; }
Pipes::~Pipes() = default;

void Pipes::prepare (double fs, int maxBlock) { d->prepare (fs, maxBlock); }
void Pipes::reset()                           { d->reset(); }

void Pipes::noteOn (int manual, int note, float vel)
{
    if (manual < 0 || manual >= NDIV || note < 0 || note > 127) return;
    d->keyDown[manual][note] = true;
    d->keyVel[manual][note] = vel;
    d->dirty = true;
}

void Pipes::noteOff (int manual, int note)
{
    if (manual < 0 || manual >= NDIV || note < 0 || note > 127) return;
    d->keyDown[manual][note] = false;
    d->dirty = true;
}

void Pipes::allNotesOff()                 { d->allNotesOff(); }
void Pipes::setParams (const float* v)    { d->setParams (v); }
void Pipes::render (float* L, float* R, int n) { d->render (L, R, n); }
bool Pipes::idle() const                  { return d->isIdle && d->nActive == 0 && ! d->dirty && d->panicLeft == 0; }
int  Pipes::activePipes() const           { return d->nActive; }
double Pipes::windPressure (int dv) const { return (dv >= 0 && dv < NDIV) ? d->press[dv] : 1.0; }
double Pipes::roomRt60() const            { return d->room.cfg[d->room.cur].rt; }
size_t Pipes::tableBytes() const          { return d->arena.size() * sizeof (float); }

void Pipes::roomImpulse (float* L, float* R, int n)
{
    d->reset();
    for (int i = 0; i < n; ++i)
    {
        float eL, eR, lL, lR;
        const float x = i == 0 ? 1.0f : 0.0f;
        d->room.tick (x, x, eL, eR, lL, lR);
        L[i] = eL + lL; R[i] = eR + lR;
    }
    d->reset();
}

} // namespace od
