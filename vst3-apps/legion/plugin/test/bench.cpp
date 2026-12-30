// LEGION offline bench. Plain C++17, no JUCE, no audio device — the same
// house rule every Brokild engine is held to: every claim the design doc
// makes is something this file measures against the real engine.
//
// What it proves, in the order the design doc claims it:
//   * the transform round-trips, and the window is COLA at 75 % overlap;
//   * all voices off = the harmony bus is EXACTLY zero and the dry bus is
//     bit-identical to the input, delayed by the reported latency;
//   * a voice at unity (0 st, 0 formant) reproduces the input to better
//     than -40 dB — the transparency floor everything else is measured
//     against;
//   * PITCH moves f0 and leaves the formants where they were;
//   * FORMANT moves the formants and leaves f0 where it was;
//   * the two are INDEPENDENT: neither knob measurably disturbs the other;
//   * FOLLOW 1 collapses to plain resampling, on purpose;
//   * screams (noisy, inharmonic, clipped) stay bounded and finite;
//   * output is deterministic, and the latency is what it says it is.
//
// Prints ALL CLEAR, or lists what failed.

#include "../engine/legion_harmonizer.h"
#include "review/voice.h"
#include "../engine/legion_leveller.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

#if defined(__SSE2__) || defined(_M_X64) || defined(_M_IX86_FP)
 #include <xmmintrin.h>
#endif

using namespace legion;

static int failures = 0;
static int checks   = 0;

#define CHECK(cond, ...) do { ++checks; if (!(cond)) { ++failures; \
    std::printf ("FAIL @%d: ", __LINE__); std::printf (__VA_ARGS__); std::printf ("\n"); } } while (0)

namespace
{

constexpr double kFs = 48000.0;

// ---------------------------------------------------------------------------
// signals

uint32_t rngState = 0x1234567u;
float rnd01() { rngState = 1664525u * rngState + 1013904223u; return (float) (rngState / 4294967296.0); }
float rndPm() { return rnd01() * 2.0f - 1.0f; }

struct Reson
{
    double a1 = 0, a2 = 0, y1 = 0, y2 = 0;
    void set (double f, double bw, double fs)
    {
        const double r = std::exp (-M_PI * bw / fs);
        a1 = 2.0 * r * std::cos (2.0 * M_PI * f / fs);
        a2 = -r * r;
        y1 = y2 = 0;
    }
    double tick (double x)
    {
        const double y = x + a1 * y1 + a2 * y2;
        y2 = y1; y1 = y;
        return y;
    }
};

// A vowel: a glottal impulse train through three formants. Not a toy — it is
// the signal every claim about formants has to be measured on, because it is
// the only one whose formants are known exactly.
void makeVowel (std::vector<float>& out, int n, double fs, double f0,
                double F1, double F2, double F3, float amp = 0.5f)
{
    out.assign ((size_t) n, 0.0f);
    Reson r1, r2, r3;
    r1.set (F1, 90.0, fs); r2.set (F2, 110.0, fs); r3.set (F3, 170.0, fs);
    double phase = 0.0;
    double peak = 0.0;
    std::vector<double> tmp ((size_t) n);
    for (int i = 0; i < n; ++i)
    {
        phase += f0 / fs;
        double x = 0.0;
        if (phase >= 1.0) { phase -= 1.0; x = 1.0; }
        const double y = r3.tick (r2.tick (r1.tick (x)));
        tmp[(size_t) i] = y;
        peak = std::max (peak, std::abs (y));
    }
    const double g = peak > 0 ? (double) amp / peak : 0.0;
    for (int i = 0; i < n; ++i) out[(size_t) i] = (float) (tmp[(size_t) i] * g);
}

// A scream: a vowel gone rough — jittered period, subharmonic, broadband
// noise, and hard clipping. Nothing here is periodic enough for a pitch
// tracker to like, which is exactly why it is in the bench.
void makeScream (std::vector<float>& out, int n, double fs)
{
    std::vector<float> v;
    makeVowel (v, n, fs, 210.0, 800.0, 1400.0, 2900.0, 0.9f);
    out.assign ((size_t) n, 0.0f);
    double sub = 0.0;
    for (int i = 0; i < n; ++i)
    {
        sub += 2.0 * M_PI * 105.0 / fs;
        float x = v[(size_t) i] + 0.35f * (float) std::sin (sub) + 0.25f * rndPm();
        x = std::tanh (4.0f * x);
        out[(size_t) i] = x;
    }
}

// ---------------------------------------------------------------------------
// measurement

struct Stats { float peak = 0; float rms = 0; bool finite = true; };

Stats measure (const float* x, int n)
{
    Stats s;
    double acc = 0;
    for (int i = 0; i < n; ++i)
    {
        if (! std::isfinite (x[i])) s.finite = false;
        s.peak = std::max (s.peak, std::abs (x[i]));
        acc += (double) x[i] * x[i];
    }
    s.rms = (float) std::sqrt (acc / std::max (1, n));
    return s;
}

// f0 by normalised autocorrelation — independent of anything the engine
// does. The octave rule is the McLeod one: take the LOWEST lag whose peak
// reaches 90 % of the best, so a signal that correlates just as well an
// octave down is not reported an octave down.
double measureF0 (const float* x, int n, double fs, double lo = 50.0, double hi = 1200.0)
{
    const int minLag = (int) (fs / hi), maxLag = std::min (n / 2, (int) (fs / lo));
    if (maxLag <= minLag + 2) return 0.0;
    double e0 = 0.0;
    for (int i = 0; i < n / 2; ++i) e0 += (double) x[i] * x[i];
    if (e0 < 1e-12) return 0.0;

    std::vector<double> r ((size_t) (maxLag + 1), 0.0);
    for (int lag = minLag; lag <= maxLag; ++lag)
    {
        double num = 0.0, den = 0.0;
        for (int i = 0; i < n / 2; ++i)
        {
            num += (double) x[i] * x[i + lag];
            den += (double) x[i + lag] * x[i + lag];
        }
        r[(size_t) lag] = num / std::sqrt (e0 * den + 1e-20);
    }
    double best = 0.0;
    for (int lag = minLag; lag <= maxLag; ++lag) best = std::max (best, r[(size_t) lag]);
    if (best <= 0.0) return 0.0;

    int chosen = 0;
    for (int lag = minLag + 1; lag < maxLag; ++lag)
        if (r[(size_t) lag] >= 0.90 * best
            && r[(size_t) lag] > r[(size_t) (lag - 1)] && r[(size_t) lag] >= r[(size_t) (lag + 1)])
        { chosen = lag; break; }
    if (chosen == 0) return 0.0;

    const double ym = r[(size_t) (chosen - 1)], y0 = r[(size_t) chosen], yp = r[(size_t) (chosen + 1)];
    const double den = ym - 2 * y0 + yp;
    const double d = std::abs (den) > 1e-12 ? 0.5 * (ym - yp) / den : 0.0;
    return fs / ((double) chosen + std::max (-0.5, std::min (0.5, d)));
}

// The averaged log spectrum — the raw material for every formant claim,
// measured independently of anything the engine does.
struct Spectrum
{
    std::vector<float> db;      // one entry per bin, 0..nfft/2
    double binHz = 0.0;
    int half = 0;
};

Spectrum measureSpectrum (const float* x, int n, double fs)
{
    const int nfft = 8192;
    Spectrum e;
    e.half = nfft / 2;
    e.binHz = fs / nfft;
    e.db.assign ((size_t) (e.half + 1), -200.0f);
    if (n < nfft) return e;

    Fft fft; fft.prepare (nfft);

    //  average the log spectrum over several windows: one frame of a rough
    //  voice is not a measurement, it is an anecdote
    std::vector<double> acc ((size_t) (e.half + 1), 0.0);
    std::vector<float> buf ((size_t) (2 * nfft));
    int frames = 0;
    for (int start = 0; start + nfft <= n; start += nfft / 2)
    {
        for (int i = 0; i < nfft; ++i)
        {
            const double w = 0.5 - 0.5 * std::cos (2.0 * M_PI * i / nfft);
            buf[(size_t) (2 * i)] = (float) (x[start + i] * w);
            buf[(size_t) (2 * i + 1)] = 0.0f;
        }
        fft.forward (buf.data(), nfft);
        for (int k = 0; k <= e.half; ++k)
        {
            const double re = buf[(size_t) (2 * k)], im = buf[(size_t) (2 * k + 1)];
            acc[(size_t) k] += std::log (std::sqrt (re * re + im * im) + 1e-12);
        }
        ++frames;
    }
    if (frames == 0) return e;
    for (int k = 0; k <= e.half; ++k) e.db[(size_t) k] = (float) (8.685889638 * acc[(size_t) k] / frames);
    return e;
}

/*  HOW FAR DID THE FORMANTS MOVE?

    Not "where are the three peaks" — peak picking on a real envelope is a
    coin toss, and a formant that merges with its neighbour has no peak at
    all. Not a cepstral lifter either: on a 240 Hz voice the lifter has to
    be so short that two different voices smooth into the same two gentle
    humps, and the meter starts reading -9 st where the spectra differ by
    almost nothing (measured, while building this file — the meter was wrong,
    not the engine).

    What is left is the only thing actually known about the tract: its value
    AT EACH HARMONIC, which is where the voice sampled it. So: read the level
    at every harmonic of a pitch the caller already knows, lay those samples
    on a LOG-frequency grid where a formant shift is a pure translation, and
    find the translation that lines the two up. One number, in semitones, and
    it is exactly the claim the design doc makes. */
constexpr int kGridPts = 320;

struct Grid { std::vector<double> v; double lo = 0, hi = 0; };

double gridStepOctaves (const Grid& g) { return std::log2 (g.hi / g.lo) / (kGridPts - 1); }

Grid harmonicGrid (const Spectrum& s, double f0, double lo, double hi)
{
    //  level at each harmonic: the local max within +-2 bins, so window
    //  leakage and bin rounding cannot read a peak as a valley
    std::vector<std::pair<double,double>> pts;
    for (int h = 1; h * f0 < 0.9 * s.half * s.binHz; ++h)
    {
        const double f = h * f0;
        const int b = (int) (f / s.binHz + 0.5);
        if (b < 2 || b > s.half - 2) continue;
        float m = -200.0f;
        for (int j = b - 2; j <= b + 2; ++j) m = std::max (m, s.db[(size_t) j]);
        pts.push_back ({ std::log2 (f), (double) m });
    }

    Grid g; g.lo = lo; g.hi = hi;
    g.v.assign ((size_t) kGridPts, 0.0);
    if (pts.empty()) return g;

    const double step = std::log2 (hi / lo) / (kGridPts - 1);
    size_t j = 0;
    for (int i = 0; i < kGridPts; ++i)
    {
        const double lf = std::log2 (lo) + i * step;
        while (j + 2 < pts.size() && pts[j + 1].first < lf) ++j;
        if (lf <= pts.front().first)      g.v[(size_t) i] = pts.front().second;
        else if (lf >= pts.back().first)  g.v[(size_t) i] = pts.back().second;
        else
        {
            const double t = (lf - pts[j].first) / (pts[j + 1].first - pts[j].first);
            g.v[(size_t) i] = pts[j].second + t * (pts[j + 1].second - pts[j].second);
        }
    }
    return g;
}

// Positive = b's formants sit ABOVE a's, in semitones.
double gridShift (const Grid& a, const Grid& b)
{
    const double step = gridStepOctaves (a);
    const int D = (int) (1.3 / step);
    double best = -2.0; int bestD = 0;
    std::vector<double> score ((size_t) (2 * D + 1), -2.0);
    for (int d = -D; d <= D; ++d)
    {
        const int i0 = std::max (0, -d), i1 = std::min (kGridPts, kGridPts - d);
        if (i1 - i0 < kGridPts / 2) continue;
        double ma = 0, mb = 0;
        for (int i = i0; i < i1; ++i) { ma += a.v[(size_t) i]; mb += b.v[(size_t) (i + d)]; }
        ma /= (i1 - i0); mb /= (i1 - i0);
        double num = 0, da = 0, db = 0;
        for (int i = i0; i < i1; ++i)
        {
            const double u = a.v[(size_t) i] - ma, v = b.v[(size_t) (i + d)] - mb;
            num += u * v; da += u * u; db += v * v;
        }
        const double r = num / std::sqrt (da * db + 1e-30);
        score[(size_t) (d + D)] = r;
        if (r > best) { best = r; bestD = d; }
    }
    double refine = 0.0;
    if (bestD > -D && bestD < D)
    {
        const double ym = score[(size_t) (bestD + D - 1)], y0 = score[(size_t) (bestD + D)],
                     yp = score[(size_t) (bestD + D + 1)];
        const double den = ym - 2 * y0 + yp;
        if (ym > -1.9 && yp > -1.9 && std::abs (den) > 1e-12)
            refine = std::max (-0.5, std::min (0.5, 0.5 * (ym - yp) / den));
    }
    return 12.0 * (bestD + refine) * step;
}

double formantMove (const float* a, int na, double f0a,
                    const float* b, int nb, double f0b)
{
    //  the grid starts above BOTH fundamentals: below the first harmonic
    //  there is no measurement, only extrapolation
    const double lo = std::max (250.0, 1.05 * std::max (f0a, f0b));
    const double hi = 5000.0;
    return gridShift (harmonicGrid (measureSpectrum (a, na, kFs), f0a, lo, hi),
                      harmonicGrid (measureSpectrum (b, nb, kFs), f0b, lo, hi));
}

// ---------------------------------------------------------------------------
// running the engine

struct Run
{
    std::vector<float> harmL, harmR, dryL, dryR;
};

Run render (Harmonizer& h, const Params& p, const std::vector<float>& in, int block = 256)
{
    const int n = (int) in.size();
    Run r;
    r.harmL.assign ((size_t) n, 0.0f); r.harmR.assign ((size_t) n, 0.0f);
    r.dryL .assign ((size_t) n, 0.0f); r.dryR .assign ((size_t) n, 0.0f);
    for (int i = 0; i < n; i += block)
    {
        const int m = std::min (block, n - i);
        h.process (p, in.data() + i, in.data() + i,  m,
                   r.harmL.data() + i, r.harmR.data() + i,
                   r.dryL.data() + i,  r.dryR.data() + i);
    }
    return r;
}

Params oneVoice (float semis, float formant, float follow = 0.0f)
{
    Params p;
    p.humanize = 0.0f;
    p.v[0].on = true;
    p.v[0].semitones = semis;
    p.v[0].formant = formant;
    p.v[0].follow = follow;
    p.v[0].gainDb = 0.0f;
    p.v[0].pan = 0.0f;
    p.v[0].delayMs = 0.0f;
    return p;
}

double ratioSemis (double s) { return std::pow (2.0, s / 12.0); }

} // namespace

// ===========================================================================
int main()
{
   #if defined(__SSE2__) || defined(_M_X64) || defined(_M_IX86_FP)
    _mm_setcsr (_mm_getcsr() | 0x8040);    // FTZ + DAZ: denormals are not music
   #endif

    std::printf ("LEGION bench — fs %.0f\n\n", kFs);

    // -- 1. the transform ---------------------------------------------------
    {
        Fft fft; fft.prepare (4096);
        for (int n : { 256, 1024, 2048, 4096 })
        {
            std::vector<float> a ((size_t) (2 * n)), b;
            for (int i = 0; i < 2 * n; ++i) a[(size_t) i] = rndPm();
            b = a;
            fft.forward (b.data(), n);
            fft.inverse (b.data(), n);
            float worst = 0.0f;
            for (int i = 0; i < 2 * n; ++i) worst = std::max (worst, std::abs (a[(size_t) i] - b[(size_t) i]));
            CHECK (worst < 2.0e-5f, "FFT %d round trip off by %.2e", n, worst);
        }

        //  a pure tone must land on one bin and nowhere else
        const int n = 2048;
        std::vector<float> s ((size_t) (2 * n), 0.0f);
        for (int i = 0; i < n; ++i) s[(size_t) (2 * i)] = (float) std::cos (2.0 * M_PI * 64.0 * i / n);
        fft.forward (s.data(), n);
        const float m64 = std::hypot (s[128], s[129]);
        float other = 0.0f;
        for (int k = 0; k <= n / 2; ++k)
            if (std::abs (k - 64) > 1) other = std::max (other, std::hypot (s[(size_t) (2 * k)], s[(size_t) (2 * k + 1)]));
        CHECK (m64 > 1000.0f * other, "tone leaks across bins (%.3g vs %.3g)", m64, other);
    }

    // -- 2. the window is COLA at the hop the engine uses -------------------
    {
        const int N = 2048, hop = N / 8;
        std::vector<double> sum ((size_t) (4 * N), 0.0);
        for (int f = 0; f < 24; ++f)
            for (int i = 0; i < N; ++i)
            {
                const double w = 0.5 - 0.5 * std::cos (2.0 * M_PI * i / N);
                sum[(size_t) (f * hop + i)] += w * w * (1.0 / 3.0);
            }
        double lo = 1e9, hi = -1e9;
        for (int i = N; i < 2 * N; ++i) { lo = std::min (lo, sum[(size_t) i]); hi = std::max (hi, sum[(size_t) i]); }
        CHECK (std::abs (lo - 1.0) < 1e-9 && std::abs (hi - 1.0) < 1e-9,
               "Hann^2 overlap-add is not unity (%.9f .. %.9f)", lo, hi);
    }

    Harmonizer h;
    h.prepare (kFs, 256);
    const int lat = h.latencySamples();
    std::printf ("  NATURAL window %d, latency %d samples (%.1f ms)\n\n",
                 h.latencySamples() - kTapPad, lat, 1000.0 * lat / kFs);

    const int nLen = (int) (kFs * 2.0);
    const int skip = (int) (kFs * 0.4);     // startup: rings filling, gains gliding

    std::vector<float> vowel;
    makeVowel (vowel, nLen, kFs, 120.0, 700.0, 1220.0, 2600.0);

    // -- 3. THE CONTRACT: nothing on = nothing added ------------------------
    {
        h.reset();
        Params p;                                   // every voice off
        auto r = render (h, p, vowel);
        float worstH = 0.0f, worstD = 0.0f;
        for (int i = lat; i < nLen; ++i)
        {
            worstH = std::max (worstH, std::abs (r.harmL[(size_t) i]) + std::abs (r.harmR[(size_t) i]));
            worstD = std::max (worstD, std::abs (r.dryL[(size_t) i] - vowel[(size_t) (i - lat)]));
        }
        CHECK (worstH == 0.0f, "harmony bus is not silent with every voice off (%.3g)", worstH);
        CHECK (worstD == 0.0f, "dry bus is not bit-identical to the input (%.3g)", worstD);
    }

    // -- 4. silence in, silence out -----------------------------------------
    {
        h.reset();
        std::vector<float> zero ((size_t) nLen, 0.0f);
        auto r = render (h, oneVoice (7.0f, 0.0f), zero);
        auto s = measure (r.harmL.data(), nLen);
        CHECK (s.finite && s.peak == 0.0f, "silence in did not give silence out (%.3g)", s.peak);
    }

    // -- 5. UNITY TRANSPARENCY: the floor everything else is measured against
    {
        h.reset();
        auto r = render (h, oneVoice (0.0f, 0.0f), vowel);
        double num = 0.0, den = 0.0;
        for (int i = skip; i < nLen; ++i)
        {
            //  pan centre is equal power, so the voice arrives at -3 dB
            const double y = (double) r.harmL[(size_t) i] * M_SQRT2;
            const double x = (double) r.dryL[(size_t) i];
            num += (y - x) * (y - x);
            den += x * x;
        }
        const double errDb = 10.0 * std::log10 ((num + 1e-30) / (den + 1e-30));
        std::printf ("  unity error            %7.1f dB\n", errDb);
        CHECK (errDb < -40.0, "unity is not transparent (%.1f dB)", errDb);
    }

    // -- 6. reference measurement of the untouched vowel --------------------
    const double f0In = measureF0 (vowel.data() + skip, 16384, kFs);
    CHECK (std::abs (f0In - 120.0) < 1.0, "the test vowel is not at 120 Hz (%.1f)", f0In);
    std::printf ("  input  f0 %6.1f Hz  (formants 700 / 1220 / 2600 by construction)\n\n", f0In);

    //  the measurement itself, checked against a signal whose formants are
    //  known to have moved by exactly one known amount
    {
        std::vector<float> up;
        makeVowel (up, nLen, kFs, 120.0, 700.0 * 1.5, 1220.0 * 1.5, 2600.0 * 1.5);
        const double got = formantMove (vowel.data() + skip, nLen - skip, 120.0,
                                        up.data() + skip, nLen - skip, 120.0);
        const double want = 12.0 * std::log2 (1.5);
        CHECK (std::abs (got - want) < 0.5,
               "the formant-shift METER is wrong: read %.2f st on a known %.2f", got, want);
    }

    // -- 7. PITCH moves the pitch and leaves the body alone -----------------
    struct PitchCase { float semis; const char* label; };
    for (PitchCase c : { PitchCase { 7.0f, "+7 st" }, PitchCase { 12.0f, "+12 st" },
                         PitchCase { 4.0f, "+4 st" }, PitchCase { -5.0f, "-5 st" },
                         PitchCase { -12.0f, "-12 st" } })
    {
        h.reset();
        auto r = render (h, oneVoice (c.semis, 0.0f), vowel);
        const double want = 120.0 * ratioSemis (c.semis);
        const double got  = measureF0 (r.harmL.data() + skip, 16384, kFs);
        const double moved = formantMove (vowel.data() + skip, nLen - skip, 120.0,
                                          r.harmL.data() + skip, nLen - skip, want);
        auto st = measure (r.harmL.data() + skip, nLen - skip);

        std::printf ("  %-6s  f0 %6.1f Hz (want %6.1f)   formants moved %+5.2f st\n",
                     c.label, got, want, moved);

        CHECK (st.finite, "%s produced a non-finite sample", c.label);
        CHECK (std::abs (got - want) / want < 0.01, "%s landed on %.1f Hz, wanted %.1f", c.label, got, want);
        CHECK (std::abs (moved) < 0.8,
               "%s dragged the formants %+.2f st with it — they must NOT move",
               c.label, moved);
    }
    std::printf ("\n");

    // -- 8. FORMANT moves the body and leaves the pitch alone ---------------
    for (float fSemis : { 6.0f, -6.0f, 3.0f, -10.0f, 12.0f })
    {
        h.reset();
        auto r = render (h, oneVoice (0.0f, fSemis), vowel);
        const double got = measureF0 (r.harmL.data() + skip, 16384, kFs);
        const double moved = formantMove (vowel.data() + skip, nLen - skip, 120.0,
                                          r.harmL.data() + skip, nLen - skip, 120.0);

        std::printf ("  formant %+5.1f st   f0 %6.1f Hz   formants moved %+5.2f st\n",
                     fSemis, got, moved);

        CHECK (std::abs (got - 120.0) / 120.0 < 0.01, "formant %+.1f st moved f0 to %.1f Hz", fSemis, got);
        CHECK (std::abs (moved - fSemis) < 1.0,
               "formant %+.1f st moved the formants %+.2f st", fSemis, moved);
    }
    std::printf ("\n");

    // -- 9. both at once, and FOLLOW = plain resampling ---------------------
    {
        h.reset();
        auto r = render (h, oneVoice (12.0f, -4.0f), vowel);
        const double got = measureF0 (r.harmL.data() + skip, 16384, kFs);
        const double moved = formantMove (vowel.data() + skip, nLen - skip, 120.0,
                                          r.harmL.data() + skip, nLen - skip, 240.0);
        std::printf ("  +12 st / formant -4   f0 %6.1f Hz   formants moved %+5.2f st\n", got, moved);
        CHECK (std::abs (got - 240.0) / 240.0 < 0.01, "+12 st with a formant offset landed on %.1f Hz", got);
        CHECK (std::abs (moved + 4.0) < 1.0, "+12 st / -4 formant moved the formants %+.2f st", moved);
    }
    {
        h.reset();
        auto r = render (h, oneVoice (12.0f, 0.0f, 1.0f), vowel);   // FOLLOW 1
        const double got = measureF0 (r.harmL.data() + skip, 16384, kFs);
        const double moved = formantMove (vowel.data() + skip, nLen - skip, 120.0,
                                          r.harmL.data() + skip, nLen - skip, 240.0);
        std::printf ("  +12 st / follow 1     f0 %6.1f Hz   formants moved %+5.2f st (want +12)\n", got, moved);
        CHECK (std::abs (got - 240.0) / 240.0 < 0.01, "FOLLOW 1 landed on %.1f Hz", got);
        CHECK (std::abs (moved - 12.0) < 1.2, "FOLLOW 1 is not plain resampling (%+.2f st)", moved);
    }
    std::printf ("\n");

    // -- 10. level sanity ----------------------------------------------------
    {
        const auto in = measure (vowel.data() + skip, nLen - skip);
        for (float s : { -12.0f, -5.0f, 0.0f, 7.0f, 12.0f })
        {
            h.reset();
            auto r = render (h, oneVoice (s, 0.0f), vowel);
            auto st = measure (r.harmL.data() + skip, nLen - skip);
            const double d = 20.0 * std::log10 ((st.rms * M_SQRT2 + 1e-12) / (in.rms + 1e-12));
            CHECK (std::abs (d) < 6.0, "%+.0f st changed the level by %.1f dB", s, d);
        }
    }

    // -- 11. screams: bounded, finite, and still shifted ---------------------
    {
        std::vector<float> scream;
        makeScream (scream, nLen, kFs);
        for (float s : { -12.0f, -7.0f, 5.0f, 12.0f })
            for (float f : { -5.0f, 0.0f, 5.0f })
            {
                h.reset();
                auto r = render (h, oneVoice (s, f), scream);
                auto st = measure (r.harmL.data() + skip, nLen - skip);
                CHECK (st.finite, "scream %+.0f st / %+.0f formant produced a non-finite sample", s, f);
                CHECK (st.peak < 6.0f, "scream %+.0f st / %+.0f formant reached %.2f", s, f, st.peak);
            }
    }

    // -- 12. transients survive a real shift, and the latency is what it says -
    /*  This used to test the click at zero shift, where the engine hands the
        input through untouched, and so proved nothing (REVIEW-2026-12-30.md,
        finding 6). One glottal pulse through a vowel, moved a fifth up and an
        octave down: it must land where the latency says, and hardly anything
        may arrive early, since a pre-echo is what the ear forgives least. */
    for (float st : { 0.0f, 7.0f, -12.0f })
    {
        const int put = 12000;                                  // well clear of the start
        std::vector<float> click ((size_t) nLen, 0.0f), one;
        makeVowel (one, 4800, kFs, 11.0, 700.0, 1220.0, 2600.0);  // 11 Hz: one pulse in 0.1 s
        int at = 0;
        for (int i = 0; i < 4800; ++i) if (std::abs (one[(size_t) i]) > std::abs (one[(size_t) at])) at = i;
        for (int i = std::max (0, at - 200); i < std::min (4800, at + 2000); ++i) click[(size_t) (put + i - at)] = one[(size_t) i];
        h.reset();
        auto r = render (h, oneVoice (st, 0.0f), click);
        double early = 0.0, all = 0.0; int argmax = 0;
        for (int i = 0; i < nLen; ++i)
        {
            const double e = (double) r.harmL[(size_t) i] * r.harmL[(size_t) i];
            all += e; if (i < put + lat - (int) (0.004 * kFs)) early += e;
            if (std::abs (r.harmL[(size_t) i]) > std::abs (r.harmL[(size_t) argmax])) argmax = i;
        }
        const double db = 10.0 * std::log10 (early / (all + 1e-30) + 1e-30);
        std::printf ("  one pulse, %+3.0f st       %7.1f dB arrives more than 4 ms early\n", st, db);
        CHECK (all > 0.0 && db < -18.0, "a pulse moved %+.0f st pre-echoes at %.1f dB", st, db);
        CHECK (std::abs (argmax - (put + lat)) <= (int) (0.002 * kFs),
               "a pulse moved %+.0f st came out at %d, latency says %d", st, argmax, put + lat);
    }

    // -- 11b. THE PHASE-VOCODER ACCUSATION, measured -------------------------
    /*  The standard objection to a phase vocoder is that it smears noisy and
        transient material — that a scream comes out "phasy". The mechanism
        behind that word is specific and measurable: when the frames do not
        agree with each other, the overlap-add sums partially-cancelling
        copies and the result is AMPLITUDE MODULATION AT THE FRAME RATE
        (fs/hop, 187.5 Hz on NATURAL at 48 k). It is the warble you hear on
        a cheap shifter, and it is loudest on exactly the material the
        objection is about: broadband noise, which has no peaks to lock to.

        So: shift noise, square the output to get its envelope into the
        spectrum, and look for a line at the frame rate against the envelope's
        own broadband floor. A pure phase vocoder puts a fat line there. This
        one should not, because of the peak locking and the transient reset —
        and if it does, that is the evidence for a second algorithm. */
    {
        std::printf ("  frame-rate modulation (the \"phasiness\" line, %.1f Hz):\n",
                     kFs / (h.windowFor (1) / 8));

        struct AmCase { const char* what; int kind; float semis; };
        for (AmCase c : { AmCase { "white noise, unshifted", 0,  0.0f },
                          AmCase { "white noise, +7 st",     0,  7.0f },
                          AmCase { "white noise, -7 st",     0, -7.0f },
                          AmCase { "scream, unshifted",      1,  0.0f },
                          AmCase { "scream, +7 st",          1,  7.0f },
                          AmCase { "scream, -12 st",         1, -12.0f } })
        {
            std::vector<float> sig ((size_t) nLen);
            if (c.kind == 0) for (int i = 0; i < nLen; ++i) sig[(size_t) i] = 0.4f * rndPm();
            else             makeScream (sig, nLen, kFs);

            h.reset();
            auto r = render (h, oneVoice (c.semis, 0.0f), sig);

            //  the envelope lives in the spectrum of the squared signal
            std::vector<float> sq ((size_t) (nLen - skip));
            for (int i = skip; i < nLen; ++i)
                sq[(size_t) (i - skip)] = r.harmL[(size_t) i] * r.harmL[(size_t) i];
            Spectrum e = measureSpectrum (sq.data(), (int) sq.size(), kFs);

            const double frameHz = kFs / (h.windowFor (1) / 8);
            //  the line, and the envelope's own floor away from it
            double line = -200.0;
            std::vector<double> floorBins;
            for (int k = (int) (40.0 / e.binHz); k < (int) (700.0 / e.binHz); ++k)
            {
                const double f = k * e.binHz;
                bool onLine = false;
                for (int m = 1; m <= 3; ++m)
                    if (std::abs (f - m * frameHz) < 3.0 * e.binHz) onLine = true;
                if (onLine) line = std::max (line, (double) e.db[(size_t) k]);
                else        floorBins.push_back ((double) e.db[(size_t) k]);
            }
            std::sort (floorBins.begin(), floorBins.end());
            const double floorDb = floorBins[floorBins.size() / 2];   // median
            const double excess = line - floorDb;

            std::printf ("    %-24s  line %+6.1f dB over the envelope floor\n", c.what, excess);
            CHECK (excess < 12.0,
                   "%s modulates at the frame rate, %.1f dB over the floor — "
                   "this is the smear the phase vocoder is accused of", c.what, excess);
        }
        std::printf ("\n");
    }

    // -- 12b. TONE PURITY: what a shifted sine turns into -------------------
    /*  The sharpest artefact test there is. A sine has one line in it; after
        a shift it must still have one line, at the new frequency. Anything
        else the engine invented — a lobe placed at the wrong bin beating
        against its own phase accumulator, a stretched lobe re-synthesising
        as an amplitude-modulated partial, a phase reset firing where there
        is no transient — shows up here as sidebands, and nowhere else as
        clearly. */
    {
        std::printf ("  shifted-tone purity:\n");
        for (double f : { 220.0, 440.0, 1000.0 })
            for (float semis : { -7.0f, 3.0f, 7.0f })
            {
                std::vector<float> tone ((size_t) nLen);
                for (int i = 0; i < nLen; ++i)
                    tone[(size_t) i] = 0.5f * (float) std::sin (2.0 * M_PI * f * i / kFs);

                h.reset();
                auto r = render (h, oneVoice (semis, 0.0f), tone);
                const double want = f * ratioSemis (semis);

                //  energy at the wanted line (and its immediate neighbours)
                //  against everything else in the band
                Spectrum sp = measureSpectrum (r.harmL.data() + skip, nLen - skip, kFs);
                double sig = -200.0, spur = -200.0;
                const int kw = (int) (want / sp.binHz + 0.5);
                for (int k = 2; k <= sp.half; ++k)
                {
                    if (std::abs (k - kw) <= 4) sig = std::max (sig, (double) sp.db[(size_t) k]);
                    else                        spur = std::max (spur, (double) sp.db[(size_t) k]);
                }
                const double snr = sig - spur;
                std::printf ("    %6.0f Hz %+4.0f st -> %7.1f Hz   worst spur %6.1f dB\n",
                             f, semis, want, -snr);
                CHECK (snr > 30.0, "%.0f Hz shifted %+.0f st has a spur only %.1f dB down",
                       f, semis, snr);
            }
        std::printf ("\n");
    }

    // -- 13. determinism -----------------------------------------------------
    {
        h.reset(); auto a = render (h, oneVoice (7.0f, 2.0f), vowel, 256);
        h.reset(); auto b = render (h, oneVoice (7.0f, 2.0f), vowel, 64);
        float worst = 0.0f;
        for (int i = 0; i < nLen; ++i) worst = std::max (worst, std::abs (a.harmL[(size_t) i] - b.harmL[(size_t) i]));
        CHECK (worst == 0.0f, "the engine is block-size dependent (%.3g)", worst);
    }

    // -- 14. every window size ------------------------------------------------
    /*  A window can only separate harmonics that are further apart than its
        own main lobe: Hann is 4 bins wide, so the lowest f0 a window can
        shift cleanly is 4*fs/N. That is 187 Hz for TIGHT, 94 Hz for NATURAL
        and 47 Hz for SMOOTH at 48 k, and it is not a bug to be fixed — it is
        why the switch exists. All three are measured here on ONE voice that
        every window can resolve, so what is being tested is the window and
        nothing else, and they must agree with each other. */
    {
        std::vector<float> v240;
        makeVowel (v240, nLen, kFs, 240.0, 700.0, 1220.0, 2600.0);
        const double want = 240.0 * ratioSemis (7.0);
        double ref = 0.0;

        for (int d = 0; d < kDetails; ++d)
        {
            h.setDetail (d);
            h.reset();
            auto r = render (h, oneVoice (7.0f, 0.0f), v240);
            auto st = measure (r.harmL.data() + skip, nLen - skip);
            const double got = measureF0 (r.harmL.data() + skip, 16384, kFs);
            const double moved = formantMove (v240.data() + skip, nLen - skip, 240.0,
                                              r.harmL.data() + skip, nLen - skip, want);
            std::printf ("  detail %d (window %5d, floor %3.0f Hz)  f0 %6.1f -> %6.1f Hz"
                         "  formants moved %+5.2f st\n",
                         d, h.windowFor (d), 4.0 * kFs / h.windowFor (d), 240.0, got, moved);
            CHECK (st.finite, "detail %d produced a non-finite sample", d);
            CHECK (std::abs (got - want) / want < 0.01, "detail %d landed on %.1f Hz, wanted %.1f",
                   d, got, want);
            if (d == 1) ref = moved;
            else CHECK (std::abs (moved - ref) < 0.7,
                        "detail %d reads %+.2f st of formant move where NATURAL reads %+.2f — "
                        "the window size must not change the answer", d, moved, ref);
        }

        //  and the floor is where it says it is: TIGHT on a 120 Hz voice is
        //  below its own limit and must NOT be trusted
        h.setDetail (0);
        h.reset();
        auto r = render (h, oneVoice (7.0f, 0.0f), vowel);
        const double got = measureF0 (r.harmL.data() + skip, 16384, kFs);
        CHECK (measure (r.harmL.data() + skip, nLen - skip).finite,
               "TIGHT below its floor produced a non-finite sample");
        CHECK (std::abs (got - 120.0 * ratioSemis (7.0)) / (120.0 * ratioSemis (7.0)) > 0.05,
               "TIGHT now resolves a 120 Hz voice (%.1f Hz) — the documented floor moved", got);
        h.setDetail (1);
        std::printf ("\n");
    }

    // -- 14b. THE ENVELOPE LIMIT, measured rather than claimed ----------------
    /*  The tract can only be estimated where the voice put a harmonic, and a
        high voice puts them far apart. At 90 Hz there is a harmonic every
        90 Hz and the envelope is nearly exact; at 330 Hz the estimator is
        interpolating across a third of an octave and a narrow F1 gets
        rounded off, so a shifted copy carries a slightly flatter tract. The
        PITCH stays exact throughout — this is a colour error, not a tuning
        one — and the numbers below are what the design doc quotes. Every
        pitch shifter that separates source from filter has this limit; the
        point of measuring it is that a regression cannot hide in it. */
    {
        std::printf ("  envelope limit vs input pitch (+7 st, formant 0):\n");
        for (double f0 : { 90.0, 120.0, 165.0, 240.0, 330.0 })
        {
            std::vector<float> v;
            makeVowel (v, nLen, kFs, f0, 700.0, 1220.0, 2600.0);
            h.reset();
            auto r = render (h, oneVoice (7.0f, 0.0f), v);
            const double want = f0 * ratioSemis (7.0);
            //  against the same tract sung at the new pitch, harmonic by
            //  harmonic. (An autocorrelation and a spectrum slide were used
            //  here; with one harmonic every 500 Hz both lock on to the wrong
            //  one, and reported a perfect 494 Hz voice as 1097 Hz.)
            std::vector<float> ideal;
            makeVowel (ideal, nLen, kFs, want, 700.0, 1220.0, 2600.0);
            const auto a = measureSpectrum (r.harmL.data() + skip, nLen - skip, kFs);
            const auto b = measureSpectrum (ideal.data() + skip, nLen - skip, kFs);
            auto at = [&] (const Spectrum& s, double hz) { const int k = (int) (hz / s.binHz + 0.5); float m = -200.0f; for (int j = k - 2; j <= k + 2; ++j) m = std::max (m, s.db[(size_t) j]); return (double) m; };
            std::vector<double> d; double top = -200.0, between = -200.0;
            for (int k = 1; k * want < 5000.0; ++k) top = std::max (top, at (b, k * want));
            double outTop = -200.0;
            for (int k = 1; k * want < 5000.0; ++k)
            {
                outTop = std::max (outTop, at (a, k * want));
                if (want > 150.0) between = std::max (between, at (a, (k + 0.5) * want));
                if (at (b, k * want) > top - 40.0) d.push_back (at (a, k * want) - at (b, k * want));
            }
            double mean = 0.0, err = 0.0;
            for (double x : d) mean += x / (double) d.size();
            for (double x : d) err += (x - mean) * (x - mean) / (double) d.size();
            err = std::sqrt (err);
            std::printf ("    f0 %5.0f Hz -> %6.1f Hz   harmonics off by %4.1f dB rms, %6.1f dB between them\n", f0, want, err, between - outTop);
            CHECK (err < (f0 < 200.0 ? 3.0 : 6.5), "a %.0f Hz voice has its harmonics %.1f dB off", f0, err);
            CHECK (want < 150.0 || between - outTop < -30.0,
                   "a %.0f Hz voice is not at %.1f Hz: %.1f dB between the harmonics", f0, want, between - outTop);
        }
        std::printf ("\n");
    }

    // -- 15. four voices, humanised: a choir, bounded -------------------------
    {
        h.reset();
        Params p;
        p.humanize = 0.6f;
        const float semis[kVoices] = { -12.0f, 3.0f, 7.0f, 12.0f };
        const float pans [kVoices] = { -0.7f, -0.25f, 0.25f, 0.7f };
        for (int v = 0; v < kVoices; ++v)
        {
            p.v[v].on = true;
            p.v[v].semitones = semis[v];
            p.v[v].formant = (v % 2) ? 1.5f : -1.5f;
            p.v[v].gainDb = -6.0f;
            p.v[v].pan = pans[v];
            p.v[v].delayMs = (float) v * 9.0f;
        }
        auto r = render (h, p, vowel);
        auto sl = measure (r.harmL.data() + skip, nLen - skip);
        auto sr = measure (r.harmR.data() + skip, nLen - skip);
        CHECK (sl.finite && sr.finite, "the choir produced a non-finite sample");
        CHECK (sl.peak < 4.0f && sr.peak < 4.0f, "the choir reached %.2f / %.2f", sl.peak, sr.peak);
        CHECK (sl.rms > 0.01f && sr.rms > 0.01f, "the choir is inaudible (%.4f / %.4f)", sl.rms, sr.rms);
        //  humanise must actually decorrelate the two sides
        double num = 0.0, dl = 0.0, dr = 0.0;
        for (int i = skip; i < nLen; ++i)
        {
            num += (double) r.harmL[(size_t) i] * r.harmR[(size_t) i];
            dl  += (double) r.harmL[(size_t) i] * r.harmL[(size_t) i];
            dr  += (double) r.harmR[(size_t) i] * r.harmR[(size_t) i];
        }
        const double corr = num / std::sqrt (dl * dr + 1e-30);
        std::printf ("  choir L/R correlation  %7.2f\n", corr);
        CHECK (corr < 0.9, "the choir is mono (correlation %.2f)", corr);
    }

    // -- 16. cost --------------------------------------------------------------
    {
        h.reset();
        Params p; p.humanize = 0.5f;
        for (int v = 0; v < kVoices; ++v)
        {
            p.v[v].on = true;
            p.v[v].semitones = (float) (v * 4 - 6);
            p.v[v].gainDb = -6.0f;
        }
        const int n = (int) (kFs * 4.0);
        std::vector<float> in ((size_t) n);
        makeVowel (in, n, kFs, 130.0, 650.0, 1100.0, 2500.0);
        const auto t0 = std::chrono::steady_clock::now();
        auto r = render (h, p, in, 256);
        const auto t1 = std::chrono::steady_clock::now();
        const double secs = std::chrono::duration<double> (t1 - t0).count();
        std::printf ("  four voices            %7.1f x real time (%.1f %% of one core)\n",
                     4.0 / secs, 100.0 * secs / 4.0);
        CHECK (measure (r.harmL.data(), n).finite, "the cost run produced a non-finite sample");
    }

    // -- 16b. SIBILANTS: a consonant stays where it was sung, at the level asked
    {
        std::printf ("\n  an 's' in the harmony voice\n");
        std::vector<float> ess;
        rv::bandNoise (ess, nLen, kFs, 6500.0, 3000.0, 0.25, 5);
        const double in = rv::rmsOf (ess.data() + skip, nLen - skip - lat);
        for (float st : { -12.0f, 4.0f, 7.0f, 12.0f })
        {
            h.reset();
            auto r = render (h, oneVoice (st, 0.0f), ess);
            const double lv = rv::dB (rv::rmsOf (r.harmL.data() + skip, nLen - skip) * 1.41421356 / in);
            std::printf ("    %+3.0f st: level %+.1f dB\n", st, lv);
            CHECK (std::abs (lv) < 1.0, "an 's' at %+.0f st comes out %+.1f dB", st, lv);
        }
        h.reset();
        auto p = oneVoice (7.0f, 0.0f); p.sibilants = 0.0f;
        auto r = render (h, p, ess);
        const double lv = rv::dB (rv::rmsOf (r.harmL.data() + skip, nLen - skip) * 1.41421356 / in);
        std::printf ("    SIBILANTS 0: %+.1f dB\n", lv);
        CHECK (lv < -9.0, "SIBILANTS 0 only takes an 's' down to %+.1f dB", lv);

        //  and it must not touch a sung vowel
        h.reset(); auto a = render (h, oneVoice (7.0f, 0.0f), vowel);
        h.reset(); auto b = render (h, p, vowel);
        CHECK (a.harmL == b.harmL, "SIBILANTS changes a sung vowel");
    }

    // -- 16c. NOISE STAYS: the hiss of a scream holds still, the note does not --
    {
        std::vector<float> hiss;
        rv::bandNoise (hiss, nLen, kFs, 1500.0, 500.0, 0.25, 9);
        /*  The tract is put back after the move, so the COLOUR of moved noise is
            much the same as before; what tells the two apart is whether it is
            still the same noise. */
        double same[2];
        for (int i = 0; i < 2; ++i)
        {
            h.reset();
            auto p = oneVoice (7.0f, 0.0f); p.noiseStays = (float) i;
            const auto r = render (h, p, hiss);
            double xy = 0.0, xx = 0.0, yy = 0.0;
            for (int k = skip; k < nLen; ++k) { const double x = r.dryL[(size_t) k], y = r.harmL[(size_t) k]; xy += x * y; xx += x * x; yy += y * y; }
            same[i] = xy / std::sqrt (xx * yy + 1e-30);
        }
        std::printf ("\n  noise, +7 st: likeness to the lead's own noise, NOISE STAYS 0 -> %.2f, 100 -> %.2f\n", same[0], same[1]);
        CHECK (std::abs (same[0]) < 0.2, "with NOISE STAYS 0 the noise did not move (%.2f)", same[0]);
        CHECK (same[1] > 0.75, "with NOISE STAYS 100 the noise moved (%.2f)", same[1]);

        //  a clean sung note with vibrato is not noise: the knob leaves it alone
        std::vector<float> sung;
        rv::sing (sung, rv::vibF0 (nLen, kFs, 220.0, 5.5, 40.0), kFs, rv::vowelA());
        h.reset(); auto a = render (h, oneVoice (7.0f, 0.0f), sung);
        h.reset(); auto p = oneVoice (7.0f, 0.0f); p.noiseStays = 1.0f; auto b = render (h, p, sung);
        double d = 0.0, e = 0.0;
        for (int i = skip; i < nLen; ++i) { const double x = a.harmL[(size_t) i] - b.harmL[(size_t) i]; d += x * x; e += (double) a.harmL[(size_t) i] * a.harmL[(size_t) i]; }
        const double leak = 10.0 * std::log10 (d / e + 1e-30);
        std::printf ("  a clean note with vibrato: NOISE STAYS 100 changes it by %.1f dB\n", leak);
        CHECK (leak < -25.0, "NOISE STAYS leaves part of a clean note behind (%.1f dB)", leak);
    }

    // -- 16d. HUMANISE moves each voice, SINGERS sets them apart ---------------
    {
        const int n = (int) (12.0 * kFs);
        std::vector<float> note ((size_t) n);
        for (int i = 0; i < n; ++i) note[(size_t) i] = (float) (0.3 * std::sin (2.0 * M_PI * 440.0 * i / kFs));
        //  cents of a voice in 50 ms steps, from the phase of its 440 Hz
        auto track = [&] (const std::vector<float>& x)
        {
            const int w = (int) (0.05 * kFs); std::vector<double> ph, ct;
            for (int a = (int) kFs; a + w < n; a += w)
            {
                double re = 0.0, im = 0.0;
                for (int i = 0; i < w; ++i) { const double hn = 0.5 - 0.5 * std::cos (2.0 * M_PI * i / w), t = 2.0 * M_PI * 440.0 * (a + i) / kFs; re += hn * x[(size_t) (a + i)] * std::cos (t); im -= hn * x[(size_t) (a + i)] * std::sin (t); }
                ph.push_back (std::atan2 (im, re));
            }
            for (size_t i = 1; i < ph.size(); ++i) { double d = ph[i] - ph[i - 1]; while (d > M_PI) d -= 2.0 * M_PI; while (d < -M_PI) d += 2.0 * M_PI; ct.push_back (1200.0 * std::log2 (1.0 + d / (2.0 * M_PI * 0.05 * 440.0))); }
            return ct;
        };
        auto stats = [] (const std::vector<double>& c, double& mean, double& rms) { mean = 0.0; rms = 0.0; for (double x : c) mean += x / (double) c.size(); for (double x : c) rms += (x - mean) * (x - mean) / (double) c.size(); rms = std::sqrt (rms); };
        std::printf ("\n  who the voices are (440 Hz, unison)\n");
        double own[2];
        for (int d = 0; d < kDetails; ++d)
        {
            h.setDetail (d); h.reset();
            auto p = oneVoice (0.0f, 0.0f); p.humanize = 1.0f;
            double m, r; stats (track (render (h, p, note).harmL), m, r);
            std::printf ("    HUMANISE 100, DETAIL %d: wanders %.1f ct rms\n", d, r);
            CHECK (r > 3.5 && r < 9.0, "HUMANISE 100 %% wanders %.2f ct rms at DETAIL %d", r, d);
        }
        h.setDetail (1);
        for (int v = 0; v < 2; ++v)
        {
            h.reset();
            Params p; p.singers = 1.0f; p.v[v].on = true;
            double r; stats (track (render (h, p, note).harmL), own[v], r);
            CHECK (r < 0.5, "SINGERS alone moves voice %d by %.2f ct", v + 1, r);
        }
        std::printf ("    SINGERS 100: voice 1 sits at %+.1f ct, voice 2 at %+.1f ct\n", own[0], own[1]);
        CHECK (std::abs (own[0] - own[1]) > 15.0, "SINGERS 100 %% sets voices 1 and 2 only %.1f ct apart", std::abs (own[0] - own[1]));
    }

    // -- 16e. the lamp: too low for the window, and only then ------------------
    {
        struct { double f0; int d; bool lit; } c[] = { { 90, 0, true }, { 90, 1, true }, { 90, 2, false }, { 150, 0, true }, { 150, 1, false },
                                                       { 220, 1, false }, { 300, 0, false } };
        for (auto& k : c)
        {
            std::vector<float> x; rv::sing (x, rv::vibF0 (nLen, kFs, k.f0, 5.5, 30.0), kFs, rv::vowelA());
            h.setDetail (k.d); h.reset();
            render (h, oneVoice (7.0f, 0.0f), x);
            CHECK (h.tooLow() == k.lit, "%.0f Hz at DETAIL %d: the lamp is %s", k.f0, k.d, h.tooLow() ? "lit" : "dark");
        }
        std::vector<float> ess; rv::bandNoise (ess, nLen, kFs, 6500.0, 3000.0, 0.25, 5);
        h.setDetail (1); h.reset(); render (h, oneVoice (7.0f, 0.0f), ess);
        CHECK (! h.tooLow(), "an 's' lights the lamp");
    }

    // -- 17. the LEVELLER --------------------------------------------------------
    //  Measured on its own, the way the plugin uses it: the detector hears the
    //  input as it arrives, the gain lands on a bus delayed by the latency.
    {
        std::printf ("\n  LEVELLER\n");

        //  run: in (mono, both sides) -> the delayed bus, levelled
        auto runLev = [] (Leveller& lv, const LevellerParams& p, const std::vector<float>& in,
                          int latency, std::vector<float>& out, std::vector<float>* dly = nullptr)
        {
            const int n = (int) in.size();
            out.assign ((size_t) n, 0.0f);
            for (int i = latency; i < n; ++i) out[(size_t) i] = in[(size_t) (i - latency)];
            if (dly != nullptr) *dly = out;
            std::vector<float> r = out;
            for (int i = 0; i < n; i += 256)
            {
                const int m = std::min (256, n - i);
                float* bufs[2] = { out.data() + i, r.data() + i };
                lv.process (p, in.data() + i, in.data() + i, m, latency, bufs, 2);
            }
            for (int i = 0; i < n; ++i)
                if (out[(size_t) i] != r[(size_t) i]) { out[(size_t) i] = NAN; break; }   // the two buses must agree
        };
        auto sine = [] (std::vector<float>& s, int from, int to, double f, double rmsDb, double fs)
        {
            const double a = std::sqrt (2.0) * std::pow (10.0, rmsDb / 20.0);
            for (int i = from; i < to; ++i) s[(size_t) i] = (float) (a * std::sin (2.0 * M_PI * f * i / fs));
        };
        auto rmsDb = [] (const std::vector<float>& s, int a, int b)
        {
            double e = 0; for (int i = a; i < b; ++i) e += (double) s[(size_t) i] * s[(size_t) i];
            return 10.0 * std::log10 (e / std::max (1, b - a) + 1e-30);
        };

        LevellerParams P; P.on = true; P.topDb = -20; P.ratio = 3; P.liftDb = 6; P.floorDb = -50; P.speed = 0.5f;
        const int latN = 2048 + kTapPad;                // NATURAL at 48 k

        //  (a) the static curve, level by level
        {
            float worst = 0.0f;
            for (float L : { -70.0f, -55.0f, -45.0f, -35.0f, -26.0f, -20.0f, -14.0f, -6.0f })
            {
                const int n = (int) (kFs * 2.5);
                std::vector<float> in ((size_t) n), out;
                sine (in, 0, n, 1000.0, L, kFs);
                Leveller lv; lv.prepare (kFs, 16384);
                runLev (lv, P, in, latN, out);
                const int a = n - (int) (kFs * 0.5);
                const float got = (float) (rmsDb (out, a, n) - rmsDb (in, a - latN, n - latN));
                const float want = Leveller::curveDb (P, L);
                worst = std::max (worst, std::abs (got - want));
                std::printf ("    %6.1f dB in  -> gain %+6.2f dB (curve %+6.2f)\n", L, got, want);
            }
            CHECK (worst < 0.10f, "the leveller misses its own static curve by %.3f dB", worst);
        }

        //  (b) a steady note gets a CONSTANT gain: no distortion, low or high,
        //      compressing or lifting. Residual after the best constant gain.
        {
            float worstDb = -300.0f;
            for (double f : { 82.0, 110.0, 220.0, 1000.0, 6000.0 })
                for (float L : { -8.0f, -34.0f })
                {
                    const int n = (int) (kFs * 3.0);
                    std::vector<float> in ((size_t) n), out, d;
                    sine (in, 0, n, f, L, kFs);
                    Leveller lv; lv.prepare (kFs, 16384);
                    runLev (lv, P, in, latN, out, &d);
                    const int a = n - (int) (kFs * 1.0);
                    double num = 0, den = 0;
                    for (int i = a; i < n; ++i) { num += (double) out[(size_t) i] * d[(size_t) i]; den += (double) d[(size_t) i] * d[(size_t) i]; }
                    const double g = num / den;
                    double res = 0;
                    for (int i = a; i < n; ++i) { const double e = out[(size_t) i] - g * d[(size_t) i]; res += e * e; }
                    const float db = (float) (10.0 * std::log10 (res / (g * g * den) + 1e-30));
                    worstDb = std::max (worstDb, db);
                }
            std::printf ("    steady-note gain modulation, worst  %7.1f dB\n", worstDb);
            CHECK (worstDb < -100.0f, "a steady note is modulated by the gain (%.1f dB)", worstDb);
        }

        //  (c) OFF is not even a multiply: bit-identical to the delayed input
        {
            const int n = (int) (kFs * 1.0);
            std::vector<float> in ((size_t) n), out, d;
            makeVowel (in, n, kFs, 140.0, 700.0, 1200.0, 2600.0);
            LevellerParams off = P; off.on = false;
            Leveller lv; lv.prepare (kFs, 16384);
            runLev (lv, off, in, latN, out, &d);
            CHECK (std::memcmp (out.data(), d.data(), sizeof (float) * (size_t) n) == 0,
                   "the leveller switched OFF touched the audio");

            std::vector<float> z ((size_t) n, 0.0f), zo;
            Leveller lz; lz.prepare (kFs, 16384);
            runLev (lz, P, z, latN, zo);
            bool silent = true; for (float v : zo) silent = silent && v == 0.0f;
            CHECK (silent, "silence in did not give silence out");
        }

        //  (d) the FLOOR: noise between phrases is NOT lifted
        {
            const int n = (int) (kFs * 2.0);
            for (float L : { -75.0f, -62.0f })
            {
                std::vector<float> in ((size_t) n), out;
                const float a = std::pow (10.0f, L / 20.0f) * std::sqrt (3.0f);
                for (auto& v : in) v = a * rndPm();
                Leveller lv; lv.prepare (kFs, 16384);
                runLev (lv, P, in, latN, out);
                const float g = (float) (rmsDb (out, n / 2, n) - rmsDb (in, n / 2 - latN, n - latN));
                std::printf ("    noise at %5.1f dB rms, below FLOOR -50: lifted %+5.2f dB\n", L, g);
                CHECK (std::abs (g) < 0.3f, "noise below the floor was lifted %.2f dB", g);
            }
        }

        //  (e) LOOK-AHEAD: a +35 dB step is already being turned down when it
        //      arrives, so it does not overshoot — at every rate, at TIGHT
        for (double fs : { 44100.0, 48000.0, 96000.0 })
        {
            const int latT = (fs > 64000.0 ? 4096 : 2048) / 2 + kTapPad;
            const int n = (int) (fs * 2.0), s0 = (int) (fs * 1.0);
            std::vector<float> in ((size_t) n), out, d;
            sine (in, 0, s0, 1000.0, -40.0, fs);
            sine (in, s0, n, 1000.0, -5.0, fs);
            Leveller lv; lv.prepare (fs, 16384);
            CHECK (lv.lookaheadNeeded() <= latT, "TIGHT at %.0f Hz is shorter than the look-ahead", fs);
            runLev (lv, P, in, latT, out, &d);
            const int s = s0 + latT;                  // where the step leaves
            auto pk = [&] (int a, int b) { float m = 0; for (int i = a; i < b; ++i) m = std::max (m, std::abs (out[(size_t) i])); return m; };
            const int cyc = (int) (fs / 1000.0);
            const float settled = pk (n - 4 * cyc, n);
            float worst = 0.0f;
            for (int c = 0; c < 40; ++c) worst = std::max (worst, pk (s + c * cyc, s + (c + 1) * cyc));
            const float overDb = 20.0f * std::log10 (worst / settled);
            std::printf ("    step +35 dB at %5.0f Hz: overshoot %+5.2f dB over the settled level\n", fs, overDb);
            CHECK (overDb < 1.5f, "the step overshoots %.2f dB at %.0f Hz", overDb, fs);
        }

        //  (f) it LEVELS: a phrase alternating 23 dB apart comes out close
        {
            const int seg = (int) (kFs * 1.0), n = seg * 8;
            std::vector<float> in ((size_t) n), out, loud, quiet;
            std::vector<float> v ((size_t) seg);
            makeVowel (v, seg, kFs, 150.0, 700.0, 1200.0, 2600.0);
            const double vr = rmsDb (v, 0, seg);
            for (int k2 = 0; k2 < 8; ++k2)
            {
                const double want = (k2 % 2) ? -12.0 : -35.0;
                const float s = (float) std::pow (10.0, (want - vr) / 20.0);
                for (int i = 0; i < seg; ++i) in[(size_t) (k2 * seg + i)] = v[(size_t) i] * s;
            }
            Leveller lv; lv.prepare (kFs, 16384);
            runLev (lv, P, in, latN, out);
            const double q = rmsDb (out, 6 * seg + latN + seg / 2, 7 * seg + latN);
            const double l = rmsDb (out, 5 * seg + latN + seg / 2, 6 * seg + latN);
            std::printf ("    phrases 23.0 dB apart come out %.1f dB apart\n", l - q);
            CHECK (l - q < 12.0, "the leveller did not level (%.1f dB apart)", l - q);
        }

        //  (g) SPEED is the release: faster recovers sooner
        {
            double t[2] { -1.0, -1.0 };   // -1 = never recovered, not "instantly"
            for (int k2 = 0; k2 < 2; ++k2)
            {
                LevellerParams q = P; q.speed = k2 == 0 ? 0.0f : 1.0f;
                const int n = (int) (kFs * 6.0), s0 = (int) (kFs * 2.0);
                std::vector<float> in ((size_t) n), out, d;
                sine (in, 0, s0, 1000.0, -5.0, kFs);
                sine (in, s0, n, 1000.0, -26.0, kFs);
                Leveller lv; lv.prepare (kFs, 16384);
                runLev (lv, q, in, latN, out, &d);
                const float target = Leveller::curveDb (q, -26.0f);
                const int cyc = 48;
                for (int i = s0 + latN; i + cyc < n; i += cyc)
                {
                    const double g = rmsDb (out, i, i + cyc) - rmsDb (d, i, i + cyc);
                    if (std::abs (g - target) < 1.0) { t[k2] = (i - s0 - latN) / kFs; break; }
                }
            }
            std::printf ("    release to within 1 dB: SPEED 0 %.3f s, SPEED 100 %.3f s\n", t[0], t[1]);
            CHECK (t[1] > 0.0 && t[0] > t[1] && t[0] < 3.5, "SPEED does not set the release (%.3f / %.3f)", t[0], t[1]);
        }

        //  (h) cost, stereo, on
        {
            const int n = (int) (kFs * 10.0);
            std::vector<float> in ((size_t) n), out;
            makeVowel (in, n, kFs, 130.0, 650.0, 1100.0, 2500.0);
            Leveller lv; lv.prepare (kFs, 16384);
            const auto t0 = std::chrono::steady_clock::now();
            runLev (lv, P, in, latN, out);
            const double secs = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
            std::printf ("    cost %.2f %% of one core\n", 100.0 * secs / 10.0);
            CHECK (measure (out.data(), n).finite, "the leveller produced a non-finite sample (or the buses disagree)");
        }
    }

    std::printf ("\n%d checks", checks);
    if (failures == 0) std::printf (" — ALL CLEAR\n");
    else               std::printf (" — %d FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
