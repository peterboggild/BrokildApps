// ATOM offline bench. Plain C++17, no JUCE. Every claim the design makes is
// measured here against the real engine, and each control is checked for the
// thing it is FOR, not only that the output stays bounded (Martian Gain's
// lesson).
//
//   attest            run everything, print ALL CLEAR or the failures
//   attest --levels   print every preset's peak and loudness, and how even
//                     its six drums are

#include "../engine/at_engine.h"
#include "../engine/at_presets.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <complex>
#include <cstdio>
#include <cstring>
#include <set>
#include <string>
#include <vector>

#if defined(__SSE2__) || defined(_M_X64)
 #include <xmmintrin.h>
#endif

using namespace at;

static int failures = 0, checks = 0;
#define CHECK(cond, ...) do { ++checks; if (!(cond)) { ++failures; \
    std::printf ("FAIL @%d: ", __LINE__); std::printf (__VA_ARGS__); std::printf ("\n"); } } while (0)

namespace
{
constexpr double PI = 3.14159265358979323846;
constexpr double FS = 48000.0;
constexpr int LAT = 95;          // 23 + 72 at 48 kHz

//  a hit: a MIDI note (drum = -2), or a drum directly (drum >= -1, -1 = TOM)
struct Hit { double t; int note; float vel; int drum = -2; int artic = ART_TOM; };
struct St  { std::vector<float> L, R; };

St renderSt (const Params& p, double fs, double secs, const std::vector<Hit>& hits, int block = 256, double bpm = 120.0)
{
    Engine e; e.prepare (fs, block); e.setTempo (bpm);
    const int n = (int) (secs * fs);
    St o; o.L.assign ((size_t) n, 0.0f); o.R.assign ((size_t) n, 0.0f);
    size_t h = 0;
    for (int i = 0; i < n; )
    {
        int m = std::min (block, n - i);
        if (h < hits.size())
        {
            const int at = (int) std::lround (hits[h].t * fs);
            if (at <= i)
            {
                if (hits[h].drum >= -1) e.noteOnDrum (hits[h].drum, hits[h].artic, hits[h].vel);
                else                    e.noteOn (hits[h].note, hits[h].vel);
                ++h; continue;
            }
            m = std::min (m, at - i);
        }
        e.process (p, o.L.data() + i, o.R.data() + i, m);
        i += m;
    }
    return o;
}

std::vector<float> render (const Params& p, double fs, double secs, const std::vector<Hit>& hits, int block = 256)
{
    return renderSt (p, fs, secs, hits, block).L;
}

//  one hit on a drum (default: the 12")
std::vector<float> one (const Params& p, double fs = FS, double secs = 1.0, int drum = 1, float vel = 1.0f, int artic = ART_TOM)
{
    return render (p, fs, secs, { { 0.0, 0, vel, drum, artic } });
}
std::vector<float> note (const Params& p, int n, double secs = 1.0, float vel = 1.0f)
{
    return render (p, FS, secs, { { 0.0, n, vel } });
}

//  the head alone: no stick, no shell, no room, no drop
Params head (float hz, float decay)
{
    Params p = presetParams (0);
    p.tune = hz; p.drop = 0.0f; p.decay = decay;
    p.stick = 0.0f; p.shell = 0.0f; p.noise = 0.0f; p.strike = 0.0f; p.buzz = 0.0f;
    p.velo = 0.0f; p.keys = KEYS_FIXED; p.spread = 0.0f;
    return p;
}

double rmsDb (const std::vector<float>& x, int a, int b)
{
    double e = 0; a = std::max (0, a); b = std::min ((int) x.size(), b);
    for (int i = a; i < b; ++i) e += (double) x[(size_t) i] * x[(size_t) i];
    return 10.0 * std::log10 (e / std::max (1, b - a) + 1e-30);
}
float peakOf (const std::vector<float>& x, int a = 0, int b = -1)
{
    if (b < 0) b = (int) x.size();
    float m = 0; for (int i = a; i < b; ++i) m = std::max (m, std::abs (x[(size_t) i])); return m;
}
bool finite (const std::vector<float>& x) { for (float v : x) if (! std::isfinite (v)) return false; return true; }

std::complex<double> goertzel (const std::vector<float>& x, int a, int b, double f, double fs)
{
    std::complex<double> s (0, 0); double wsum = 0;
    for (int i = a; i < b; ++i)
    {
        const double w = 0.5 - 0.5 * std::cos (2 * PI * (i - a) / (b - a));
        s += w * (double) x[(size_t) i] * std::exp (std::complex<double> (0, -2 * PI * f * i / fs));
        wsum += w;
    }
    return s * (2.0 / wsum);
}
double ampDb (const std::vector<float>& x, int a, int b, double f, double fs = FS)
{ return 20.0 * std::log10 (std::abs (goertzel (x, a, b, f, fs)) + 1e-12); }

double peakFreq (const std::vector<float>& x, int a, int b, double f0, double fs = FS, int span = 60)
{
    double best = -1e9; int bi = 0; std::vector<double> m;
    for (int c = -span; c <= span; ++c)
    {
        const double v = std::abs (goertzel (x, a, b, f0 * std::pow (2.0, c / 1200.0), fs));
        m.push_back (v);
        if (v > best) { best = v; bi = c + span; }
    }
    double off = 0.0;
    if (bi > 0 && bi < (int) m.size() - 1)
    {
        const double y0 = m[(size_t) bi - 1], y1 = m[(size_t) bi], y2 = m[(size_t) bi + 1];
        const double den = y0 - 2 * y1 + y2;
        if (den != 0) off = 0.5 * (y0 - y2) / den;
    }
    return f0 * std::pow (2.0, (bi - span + off) / 1200.0);
}

double bandPeakDb (const std::vector<float>& x, int a, int b, double f, int cents = 300)
{
    double m = -300;
    for (int c = -cents; c <= cents; c += 5) m = std::max (m, ampDb (x, a, b, f * std::pow (2.0, c / 1200.0)));
    return m;
}

void fft (std::vector<std::complex<double>>& a)
{
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i) { size_t bit = n >> 1; for (; j & bit; bit >>= 1) j ^= bit; j ^= bit; if (i < j) std::swap (a[i], a[j]); }
    for (size_t len = 2; len <= n; len <<= 1)
    {
        const double ang = -2 * PI / (double) len;
        const std::complex<double> wl (std::cos (ang), std::sin (ang));
        for (size_t i = 0; i < n; i += len)
        {
            std::complex<double> w (1, 0);
            for (size_t j = 0; j < len / 2; ++j) { auto u = a[i + j], v = a[i + j + len / 2] * w; a[i + j] = u + v; a[i + j + len / 2] = u - v; w *= wl; }
        }
    }
}

double bandDb (const std::vector<float>& x, int a, int N, double f1, double f2)
{
    int n = 1; while (n < N) n <<= 1;
    std::vector<std::complex<double>> b ((size_t) n);
    for (int i = 0; i < N && a + i < (int) x.size(); ++i)
        b[(size_t) i] = (0.5 - 0.5 * std::cos (2 * PI * i / N)) * (double) x[(size_t) (a + i)];
    fft (b);
    double e = 0;
    for (int k = 1; k < n / 2; ++k) { const double f = k * FS / n; if (f >= f1 && f < f2) e += std::norm (b[(size_t) k]); }
    return 10 * std::log10 (e + 1e-30);
}

//  the frequency of the strongest line between f1 and f2 (zero-padded FFT,
//  parabolic peak): the note the ear hears at that moment
double domFreq (const std::vector<float>& x, int a, int N, double f1, double f2)
{
    const int n = 1 << 17;
    std::vector<std::complex<double>> b ((size_t) n);
    for (int i = 0; i < N; ++i) b[(size_t) i] = (0.5 - 0.5 * std::cos (2 * PI * i / N)) * (double) x[(size_t) (a + i)];
    fft (b);
    int best = 1; double bv = -1;
    for (int k = 1; k < n / 2; ++k)
    {
        const double f = k * FS / n;
        if (f < f1 || f >= f2) continue;
        const double v = std::abs (b[(size_t) k]);
        if (v > bv) { bv = v; best = k; }
    }
    const double y0 = std::abs (b[(size_t) best - 1]), y1 = bv, y2 = std::abs (b[(size_t) best + 1]);
    const double den = y0 - 2 * y1 + y2;
    const double off = den != 0 ? 0.5 * (y0 - y2) / den : 0.0;
    return (best + off) * FS / n;
}

double inharmonicDb (const std::vector<float>& x, int a, double f0, double fs)
{
    const int N = 16384;
    std::vector<std::complex<double>> b ((size_t) N);
    for (int i = 0; i < N; ++i)
    {
        const double t = (double) i / (N - 1);
        const double w = 0.35875 - 0.48829 * std::cos (2 * PI * t) + 0.14128 * std::cos (4 * PI * t) - 0.01168 * std::cos (6 * PI * t);
        b[(size_t) i] = w * (double) x[(size_t) (a + i)];
    }
    fft (b);
    const double binHz = fs / N;
    double harm = 0, other = 0;
    for (int k = 2; k < N / 2; ++k)
    {
        const double f = k * binHz;
        if (f > 20000.0) break;
        const double e = std::norm (b[(size_t) k]);
        const double h = f / f0, d = std::abs (h - std::round (h)) * f0;
        if (std::round (h) >= 1 && d < 5 * binHz) harm += e; else other += e;
    }
    return 10.0 * std::log10 ((other + 1e-30) / (harm + 1e-30));
}

double fallTime (const std::vector<float>& x, double fs, double db)
{
    const float pk = peakOf (x);
    const float thr = pk * (float) std::pow (10.0, -db / 20.0);
    const int w = (int) (0.005 * fs);
    int last = 0;
    for (int i = 0; i + w <= (int) x.size(); i += w / 4)
        if (peakOf (x, i, i + w) > thr) last = i + w;
    return last / fs;
}

double buzzDb (const std::vector<float>& x, int a, int b, double f)
{
    std::vector<float> r ((size_t) x.size(), 0.0f);
    double mean = 0;
    for (int i = a; i < b; ++i) { r[(size_t) i] = std::abs (x[(size_t) i]); mean += r[(size_t) i]; }
    mean /= (b - a);
    return 20 * std::log10 (std::abs (goertzel (r, a, b, f, FS)) / (mean + 1e-30) + 1e-12);
}

//  loudness of a tom: rms over the first 200 ms after the latency
double tomLoud (const std::vector<float>& x) { return rmsDb (x, LAT, LAT + (int) (0.2 * FS)); }
} // namespace

int main (int argc, char** argv)
{
   #if defined(__SSE2__) || defined(_M_X64)
    _mm_setcsr (_mm_getcsr() | 0x8040);
   #endif

    if (argc > 1 && std::strcmp (argv[1], "--levels") == 0)
    {
        for (int i = 0; i < numPresets(); ++i)
        {
            const Params p = presetParams (i);
            const auto x = one (p, FS, 2.5, -1);
            double lo = 1e9, hi = -1e9;
            for (int d = 0; d < kNumDrums; ++d)
            {
                const double l = tomLoud (one (p, FS, 0.4, d));
                lo = std::min (lo, l); hi = std::max (hi, l);
            }
            std::printf ("%-20s peak %6.2f dBFS  rms(0-200ms) %6.1f dB  -40dB at %.2f s  drums %5.1f..%5.1f\n",
                         preset (i).name, 20 * std::log10 (peakOf (x) + 1e-9), tomLoud (x), fallTime (x, FS, 40.0), lo, hi);
        }
        return 0;
    }

    std::printf ("ATOM bench\n\n");

    // ---- 0. the tables ------------------------------------------------------------
    {
        bool ok = true;
        std::set<std::string> names;
        for (int i = 0; i < numPresets(); ++i)
        {
            ok = ok && names.insert (preset (i).name).second;
            Params p;
            for (int k = 0; k < preset (i).numValues; ++k)
                if (! setById (p, preset (i).values[k].id, preset (i).values[k].v))
                { ok = false; std::printf ("  preset %s names unknown id %s\n", preset (i).name, preset (i).values[k].id); }
            const Params q = presetParams (i);
            for (int k = 0; k < kNumParams; ++k)
            {
                const auto& s = specs()[k];
                const float v = q.*(s.member);
                if (v < s.lo - 1e-4f || v > s.hi + 1e-4f)
                { ok = false; std::printf ("  preset %s: %s = %g outside %g..%g\n", preset (i).name, s.id, v, s.lo, s.hi); }
            }
        }
        std::set<std::string> ids;
        for (int k = 0; k < kNumParams; ++k) ok = ok && ids.insert (specs()[k].id).second;
        CHECK (ok, "a preset names an unknown parameter, leaves its range, or a name is used twice");
        std::printf ("  %d parameters, %d presets, every value known and in range, every name unique\n", kNumParams, numPresets());
    }

    // ---- 1. silence, determinism, a voice ends, mono without the echo ---------------
    {
        const auto z = render (presetParams (0), FS, 0.5, {});
        bool silent = true; for (float v : z) silent = silent && v == 0.0f;
        CHECK (silent, "no hit, and yet not silent");
        const auto a = one (presetParams (1)), b = one (presetParams (1));
        CHECK (std::memcmp (a.data(), b.data(), a.size() * sizeof (float)) == 0, "the same hit twice is not the same");
        Params p = presetParams (0); p.decay = 200;
        const auto t = one (p, FS, 4.0, 5);
        bool ends = true; for (int i = 144000; i < 192000; ++i) ends = ends && t[(size_t) i] == 0.0f;
        CHECK (ends, "a short 18-inch tom is still making sound at 3 s");
        bool mono = true;
        for (int i = 0; i < numPresets(); ++i)
        {
            if (presetParams (i).echo > 0.0f) continue;
            const auto s = renderSt (presetParams (i), FS, 0.8, { { 0.0, 48, 1.0f } });
            mono = mono && std::memcmp (s.L.data(), s.R.data(), s.L.size() * sizeof (float)) == 0;
        }
        CHECK (mono, "with ECHO at 0 the two channels differ");
        std::printf ("  silence exact, hits deterministic, a voice ends in exact zero, mono until the echo\n");
    }

    // ---- 2. tuning ------------------------------------------------------------------
    {
        //  the oscillator lands on its drum's note, every drum, three rates
        double worst = 0;
        for (double fs : { 44100.0, 48000.0, 96000.0 })
            for (int d = 0; d < kNumDrums; ++d)
            {
                Params p = head (210, 2000); p.skin = 0.0f; p.spread = 3.5f;
                const double want = Engine::drumHz (p, d);
                const auto x = one (p, fs, 0.6, d);
                const double f = peakFreq (x, (int) (0.1 * fs), (int) (0.55 * fs), want, fs);
                worst = std::max (worst, std::abs (1200.0 * std::log2 (f / want)));
            }
        std::printf ("  the oscillator settles on each drum's note, 6 drums x 3 rates: worst %.3f cents\n", worst);
        CHECK (worst < 1.0, "a drum settles %.2f cents off its note", worst);

        //  a single head (BLOOM 0), glide frozen: exactly TUNE
        Engine::benchSteady = true;
        Params m = head (160, 2000); m.bloom = 0.0f; m.ring = 0.0f;
        const auto xm = one (m, FS, 0.6, 0);
        const double fm = peakFreq (xm, 4800, 26400, 160.0);
        std::printf ("  a single head, glide frozen: %.3f Hz for 160\n", fm);
        CHECK (std::abs (1200 * std::log2 (fm / 160.0)) < 1.0, "the single head sits at %.2f Hz", fm);

        //  the coupled pair lands where solvePair says
        Params c = m; c.bloom = 1.0f; c.reso = 0.0f;
        const auto xc = one (c, FS, 1.2, 0);
        const Pair pr = solvePair (0.0f, 1.0f);
        const double fl = peakFreq (xc, 4800, 52800, 160.0 * pr.ratio[0]);
        const double fh = peakFreq (xc, 4800, 52800, 160.0 * pr.ratio[1]);
        Engine::benchSteady = false;
        std::printf ("  both heads at one pitch, BLOOM 100: modes at %.2f and %.2f Hz (%.2f and %.2f solved), split %.2f st\n",
                     fl, fh, 160.0 * pr.ratio[0], 160.0 * pr.ratio[1], 12.0 * std::log2 (fh / fl));
        CHECK (std::abs (1200 * std::log2 (fl / (160.0 * pr.ratio[0]))) < 2.0
               && std::abs (1200 * std::log2 (fh / (160.0 * pr.ratio[1]))) < 2.0, "the pair is not where it was solved");
        CHECK (std::abs (12.0 * std::log2 (fh / fl) - 12.0 * std::log2 (std::sqrt (1.36))) < 0.05,
               "the air spring splits the pair by %.2f st, not 2.66", 12.0 * std::log2 (fh / fl));

        //  DROP: a slow bend starts DROP above the note
        Params d = head (160, 2000); d.skin = 0.0f; d.drop = 12.0f; d.bend = 400.0f;
        const auto xd = one (d, FS, 0.2, 0);
        const double fd = peakFreq (xd, LAT, LAT + 1440, 160.0 * 1.95, FS, 120);
        std::printf ("  DROP 12 st, slow bend: starts at %.1f Hz (about %.0f wanted in the first 30 ms)\n", fd, 160.0 * 1.95);
        CHECK (fd > 160.0 * 1.85 && fd < 160.0 * 2.02, "the drop starts at %.1f Hz", fd);

        //  KEYS: GM plays the six drums on 50 48 47 45 43 41; CHROMATIC moves TOM
        Params k = head (200, 2000); k.skin = 0.0f; k.keys = KEYS_GM; k.spread = 3.5f;
        double wg = 0;
        for (int dd = 0; dd < kNumDrums; ++dd)
        {
            const double want = Engine::drumHz (k, dd);
            const auto x = note (k, kDrumGm[dd], 0.6);
            wg = std::max (wg, std::abs (1200.0 * std::log2 (peakFreq (x, 4800, 26400, want) / want)));
        }
        Params kc = k; kc.keys = KEYS_CHROMATIC; kc.tom = 2.0f;
        const double want = Engine::drumHz (kc, 2) * std::pow (2.0, 5.0 / 12.0);
        const double fk = peakFreq (note (kc, kChromaticRef + 5, 0.6), 4800, 26400, want);
        Params kf = k; kf.keys = KEYS_FIXED; kf.tom = 4.0f;
        const double ff = peakFreq (note (kf, 50, 0.6), 4800, 26400, Engine::drumHz (kf, 4));
        std::printf ("  GM KIT: 50 48 47 45 43 41 play the six drums, worst %.2f cents; CHROMATIC D2 on 13\": %.2f Hz (%.2f); FIXED plays TOM\n",
                     wg, fk, want);
        CHECK (wg < 1.0, "a GM tom note plays the wrong drum");
        CHECK (std::abs (1200.0 * std::log2 (fk / want)) < 1.0, "chromatic lands at %.2f Hz", fk);
        CHECK (std::abs (1200.0 * std::log2 (ff / Engine::drumHz (kf, 4))) < 1.0, "FIXED does not play TOM");
        CHECK (Engine::drumFor (KEYS_GM, 60) == -1 && Engine::drumFor (KEYS_FIXED, 50) == -1
               && Engine::drumFor (KEYS_GM, 41) == 5, "the GM map is wrong");
    }

    // ---- 3. DECAY on time, and the bigger drums ring longer ---------------------------
    {
        double worst = 0;
        for (float d : { 200.0f, 700.0f, 2000.0f })
        {
            Params p = head (150, d); p.skin = 0.0f;
            const auto x = one (p, FS, d / 1000.0 + 0.6, 1);           // the 12": DECAY is its time
            const double t = fallTime (x, FS, 60.0) * 1000.0 - LAT / 48.0;
            worst = std::max (worst, std::abs (t / d - 1.0));
        }
        std::printf ("  DECAY hits -60 dB on time on the 12-inch tom: worst %.1f %% over three lengths\n", 100 * worst);
        CHECK (worst < 0.12, "DECAY is %.0f %% off", 100 * worst);

        double prev = 0; bool longer = true; double t10 = 0, t18 = 0;
        for (int d = 0; d < kNumDrums; ++d)
        {
            Params p = presetParams (1);
            p.room = 0.0f;
            const double t = fallTime (one (p, FS, 4.0, d), FS, 40.0);
            longer = longer && t > prev; prev = t;
            if (d == 0) t10 = t;
            if (d == 5) t18 = t;
        }
        std::printf ("  the drums ring longer as they grow: -40 dB at %.2f s (10\") .. %.2f s (18\")\n", t10, t18);
        CHECK (longer && t18 > t10 * 1.5, "the bigger drums do not ring longer");
    }

    // ---- 4. latency, measured by phase ------------------------------------------------------
    {
        const double f = 150.0;
        Params p = head ((float) f, 2000); p.skin = 0.0f;
        const auto x = one (p, FS, 0.5, 0);
        const auto g = goertzel (x, 9600, 19200, f, FS);
        const double lag = std::remainder (-PI / 2.0 - std::arg (g), 2 * PI);
        Engine le; le.prepare (FS, 256);
        const int L = le.latencySamples();
        const double samples = lag / (2 * PI * f / FS);
        std::printf ("  latency %.2f samples (reported %d: decimator + 1.5 ms look-ahead)\n", samples, L);
        CHECK (std::abs (samples - L) < 0.6, "the latency is %.2f samples, not %d", samples, L);
        CHECK (L == LAT, "the latency at 48 kHz is %d, not %d", L, LAT);
    }

    // ---- 5. the two heads -----------------------------------------------------------------------
    {
        //  RESO close to the batter: the two heads share the note. The
        //  breathing mode (the higher, a monopole) radiates and dies first, so
        //  the note FALLS as it rings, from the breathing mode to the other.
        //  Tuned far apart, one head carries the note and it stays put. (The
        //  head's own tension glide is switched off to hear this alone.)
        auto noteAt = [&] (float reso, double t0)
        {
            Params p = head (150, 1400); p.reso = reso; p.bloom = 0.9f; p.ring = 0.0f;
            const auto x = one (p, FS, 2.0, 0);
            return domFreq (x, LAT + (int) (t0 * FS), (int) (0.25 * FS), 100.0, 240.0);
        };
        Engine::benchNoGlide = true;
        const double alE = noteAt (0.0f, 0.03), alL = noteAt (0.0f, 0.9);
        const double apE = noteAt (6.0f, 0.03), apL = noteAt (6.0f, 0.9);
        Engine::benchNoGlide = false;
        std::printf ("  heads alike: the note %.1f Hz at the hit, %.1f Hz a second later (%+.2f st); RESO +6: %.1f -> %.1f (%+.2f st)\n",
                     alE, alL, 12 * std::log2 (alL / alE), apE, apL, 12 * std::log2 (apL / apE));
        CHECK (12 * std::log2 (alE / alL) > 1.5, "heads alike do not make the note fall");
        CHECK (std::abs (12 * std::log2 (apL / apE)) < 0.3, "heads far apart do not hold the note");

        //  BLOOM 0 is one line; BLOOM up brings the second mode in
        Engine::benchSteady = true;
        Params s0 = head (150, 1400); s0.reso = 0.0f; s0.bloom = 0.0f; s0.ring = 0.0f;
        Params s1 = s0; s1.bloom = 1.0f;
        const double hi = 150.0 * solvePair (0.0f, 1.0f).ratio[1];
        const double b0 = ampDb (one (s0, FS, 1.0, 0), 4800, 33600, hi), b1 = ampDb (one (s1, FS, 1.0, 0), 4800, 33600, hi);
        Engine::benchSteady = false;
        std::printf ("  BLOOM 0 -> 100: the breathing mode at %.1f Hz %.1f -> %.1f dB\n", hi, b0, b1);
        CHECK (b1 - b0 > 30.0, "BLOOM does not bring in the resonant head");

        //  both heads tuned alike sustain longest (the drummer's rule)
        auto tail = [&] (float reso)
        {
            Params p = head (150, 900); p.reso = reso; p.bloom = 0.9f; p.ring = 0.0f;
            return fallTime (one (p, FS, 4.0, 0), FS, 50.0);
        };
        const double t0 = tail (0.0f), tu = tail (5.0f), td = tail (-5.0f);
        std::printf ("  -50 dB at: heads alike %.2f s, resonant 5 st up %.2f s, 5 st down %.2f s\n", t0, tu, td);
        CHECK (t0 > tu * 1.08 && t0 > td * 1.08, "equal heads do not sustain longest");

        //  the breathing mode radiates (monopole) and dies faster than the other
        const Pair pr = solvePair (0.0f, 1.0f);
        std::printf ("  heads alike: in-phase mode decays x%.2f, breathing mode x%.2f of DECAY\n", pr.decayMul[0], pr.decayMul[1]);
        CHECK (pr.decayMul[0] > 1.5f && pr.decayMul[1] < 0.8f, "radiation does not separate the two modes");
    }

    // ---- 6. the head: SKIN, STRIKE, RING, WAVE, BODY -------------------------------------------
    {
        Engine::benchSteady = true;
        const double r11 = 1.0 + (1.5933 - 1.0) * 0.92;
        Params c = head (150, 1500); c.bloom = 0.0f; c.ring = 0.6f; c.strike = 0.0f;
        Params e = c; e.strike = 0.7f;
        const double m11c = bandPeakDb (one (c, FS, 1.0, 0), 480, 9600, 150 * r11, 20);
        const double m11e = bandPeakDb (one (e, FS, 1.0, 0), 480, 9600, 150 * r11, 20);
        std::printf ("  STRIKE centre -> edge: the (1,1) mode %.1f -> %.1f dB\n", m11c, m11e);
        CHECK (m11e - m11c > 20.0, "STRIKE does not bring in the off-centre modes");

        Params o = e; o.skin = 0.0f;
        const double m11o = bandPeakDb (one (o, FS, 1.0, 0), 480, 9600, 150 * r11, 20);
        std::printf ("  SKIN 100 -> 0 (oscillator): the (1,1) mode %.1f -> %.1f dB\n", m11e, m11o);
        CHECK (m11e - m11o > 25.0, "SKIN 0 still has a membrane");
        Engine::benchSteady = false;

        Params r0 = e; r0.ring = 0.0f;
        Params r1 = e; r1.ring = 1.0f;
        const double o0 = bandPeakDb (one (r0, FS, 1.0, 0), 9600, 19200, 150 * r11, 60);
        const double o1 = bandPeakDb (one (r1, FS, 1.0, 0), 9600, 19200, 150 * r11, 60);
        std::printf ("  RING 0 -> 100: the (1,1) mode at 200-400 ms %.1f -> %.1f dB\n", o0, o1);
        CHECK (o1 - o0 > 15.0, "RING does not keep the overtone ringing");

        //  OVERTONE (261217): the (1,1) mode in its own right, from a centre strike, ringing on
        Params v0 = c; v0.ring = 0.2f;
        Params v1 = v0; v1.overtone = 0.5f;          // 261217.4: at 100 % it outlasts the note (checked below)
        const double ov0 = bandPeakDb (one (v0, FS, 1.0, 0), 9600, 19200, 150 * r11, 60);
        const double ov1 = bandPeakDb (one (v1, FS, 1.0, 0), 9600, 19200, 150 * r11, 60);
        const double fd1 = bandPeakDb (one (v1, FS, 1.0, 0), 9600, 19200, 150, 60);
        std::printf ("  OVERTONE 0 -> 50, centre strike: the (1,1) mode at 200-400 ms %.1f -> %.1f dB (fundamental %.1f dB)\n", ov0, ov1, fd1);
        CHECK (ov1 - ov0 > 20.0 && fd1 - ov1 > 3.0 && fd1 - ov1 < 20.0, "OVERTONE does not bring in a ringing (1,1) mode under the note");

        //  HIGHS (261217): the head's upper modes, 1-5 kHz, for some tens of ms, harder hits more
        Params hh = c; hh.highs = 1.0f; hh.velo = 1.0f;
        Params h0 = hh; h0.highs = 0.0f;
        const auto xh = one (hh, FS, 0.5, 0), x0 = one (h0, FS, 0.5, 0), xs = one (hh, FS, 0.5, 0, 0.3f);
        const double hiH = bandDb (xh, LAT, 2400, 1000, 4000), hi0 = bandDb (x0, LAT, 2400, 1000, 4000);
        const double hiL = bandDb (xh, LAT + 9600, 2400, 1000, 4000);
        const double rel = hiH - bandDb (xh, LAT, 2400, 40, 250), relS = bandDb (xs, LAT, 2400, 1000, 4000) - bandDb (xs, LAT, 2400, 40, 250);
        std::printf ("  HIGHS 0 -> 100: 1-4 kHz in the first 50 ms %.1f -> %.1f dB, at 200 ms %.1f; against the low band %.1f (hard) / %.1f (soft) dB\n",
                     hi0, hiH, hiL, rel, relS);
        CHECK (hiH - hi0 > 15.0 && hiH - hiL > 20.0 && rel - relS > 6.0, "HIGHS does not brighten the attack, fade, and grow with the hit");

        double prev = -300; bool mono = true; double h3[3]; int k = 0;
        for (float w : { 0.0f, 0.5f, 1.0f })
        {
            Params p = head (150, 2000); p.skin = 0.0f; p.wave = w;
            const auto x = one (p, FS, 0.5, 0);
            h3[k] = ampDb (x, 4800, 19200, 450) - ampDb (x, 4800, 19200, 150);
            mono = mono && h3[k] > prev; prev = h3[k]; ++k;
        }
        std::printf ("  WAVE 0/50/100: 3rd harmonic %.1f / %.1f / %.1f dB\n", h3[0], h3[1], h3[2]);
        CHECK (mono && h3[0] < -80.0 && h3[1] > -25.0, "WAVE does not add harmonics as it should");

        Params nb = presetParams (0); nb.body = 0.0f; nb.stick = 0.0f; nb.shell = 0.0f;
        CHECK (peakOf (one (nb)) == 0.0f, "BODY 0 still sounds");

        //  a hard hit stretches the head: it starts sharp and settles
        Params gl = head (150, 1500); gl.bloom = 0.0f; gl.velo = 1.0f;
        const auto xg = one (gl, FS, 1.5, 0);
        const double gE = domFreq (xg, LAT, 2400, 100, 240), gL = domFreq (xg, LAT + 48000, 9600, 100, 240);
        std::printf ("  a hard hit's tension glide: %.1f Hz in the first 50 ms, %.1f Hz at 1 s (%+.2f st)\n",
                     gE, gL, 12 * std::log2 (gE / gL));
        CHECK (12 * std::log2 (gE / gL) > 0.4 && 12 * std::log2 (gE / gL) < 2.0, "the tension glide is not a real head's");

        //  TENSION (261216): more glide on a hard hit, almost none on a soft one, and back
        //  faster than the amplitude (tension follows the energy). Fitted to recorded toms.
        Params tn = gl; tn.tension = 4.0f;
        const auto th = one (tn, FS, 1.5, 0, 1.0f), ts = one (tn, FS, 1.5, 0, 0.12f);
        const double hE = domFreq (th, LAT, 2400, 100, 260), hL = domFreq (th, LAT + 48000, 9600, 100, 260);
        const double sE = domFreq (ts, LAT, 2400, 100, 260), sL = domFreq (ts, LAT + 48000, 9600, 100, 260);
        const double t3 = domFreq (th, LAT + 14400, 2400, 100, 260), g3 = domFreq (xg, LAT + 14400, 2400, 100, 260);
        std::printf ("  TENSION 4 st: a hard hit starts %+.2f st up (%.2f without), a soft one %+.2f st; at 300 ms %+.2f st (%+.2f without)\n",
                     12 * std::log2 (hE / hL), 12 * std::log2 (gE / gL), 12 * std::log2 (sE / sL),
                     12 * std::log2 (t3 / hL), 12 * std::log2 (g3 / gL));
        CHECK (12 * std::log2 (hE / hL) > 12 * std::log2 (gE / gL) + 2.0, "TENSION does not bend a hard hit further");
        CHECK (12 * std::log2 (sE / sL) < 0.5, "TENSION bends a soft hit");
        CHECK (12 * std::log2 (t3 / hL) < 0.5 * 12 * std::log2 (hE / hL), "TENSION's glide does not settle with the energy");

        //  OT BEND (261217.2): the overtones bend further than the note (measured on recorded toms: ~1.35 x)
        Params ob = tn; ob.overtone = 1.0f; ob.ring = 0.6f;
        auto bends = [&] (const Params& p, double& fund, double& over)
        {
            const auto x = one (p, FS, 1.5, 0, 1.0f);
            fund = 12 * std::log2 (domFreq (x, LAT, 2400, 100, 300) / domFreq (x, LAT + 48000, 9600, 100, 200));
            over = 12 * std::log2 (domFreq (x, LAT, 2400, 300, 700) / domFreq (x, LAT + 48000, 9600, 200, 300));
        };
        double bf0, bo0, bf1, bo1;
        bends (ob, bf0, bo0);
        Params ob1 = ob; ob1.otbend = 1.0f;
        bends (ob1, bf1, bo1);
        std::printf ("  OT BEND 0 -> 100: the note bends %+.2f / %+.2f st, the (1,1) %+.2f / %+.2f st (x%.2f / x%.2f)\n",
                     bf0, bf1, bo0, bo1, bo0 / bf0, bo1 / bf1);
        CHECK (std::abs (bo0 / bf0 - 1.0) < 0.15 && bo1 / bf1 > 1.6 && bo1 / bf1 < 2.4, "OT BEND does not bend the overtones further than the note");
    }

    // ---- 6b. the attack (261217.2): CONTACT, SPLIT, OT TUNE -------------------------------------------
    {
        Engine::benchSteady = true;
        const double r11 = 1.0 + (1.5933 - 1.0) * 0.92;
        Params c = head (150, 1500); c.bloom = 0.0f; c.ring = 0.6f; c.strike = 0.7f;
        Params ct = c; ct.contact = 3.0f;                          // VELO 0: 3 ms exactly
        const auto xi = one (c, FS, 1.0, 0), xc = one (ct, FS, 1.0, 0);
        const int T = (int) (0.003 * FS);
        const double early = peakOf (xc, LAT, LAT + T / 4) / peakOf (xi, LAT, LAT + T / 4);
        const double later = peakOf (xc, LAT + 2 * T, LAT + 3 * T) / peakOf (xi, LAT + 2 * T, LAT + 3 * T);
        std::printf ("  CONTACT 3 ms: in the first 0.75 ms x%.2f of an instant tap, after 6 ms x%.2f\n", early, later);
        CHECK (early < 0.3 && later > 0.6, "CONTACT does not swell the hit in over the contact");
        const double d11 = bandPeakDb (xc, 9600, 19200, 150 * r11, 60) - bandPeakDb (xi, 9600, 19200, 150 * r11, 60);
        const double d9  = bandPeakDb (xc, 9600, 19200, 150 * (1.0 + (3.6475 - 1.0) * 0.92), 60)
                         - bandPeakDb (xi, 9600, 19200, 150 * (1.0 + (3.6475 - 1.0) * 0.92), 60);
        std::printf ("  CONTACT 3 ms: the (1,1) mode %+.1f dB, the (5,1) %+.1f dB\n", d11, d9);
        CHECK (d9 < d11 - 6.0 && d11 < -2.0, "CONTACT does not soften the upper modes more than the lower");
        Engine::benchSteady = false;

        //  the click becomes a burst that peaks halfway through the contact; a soft hit's contact is longer
        Params sk = head (150, 1500); sk.body = 0.0f; sk.stick = 1.0f; sk.contact = 3.0f;
        auto peakMs = [&] (const Params& p, float vel)
        {
            const auto x = one (p, FS, 0.1, 0, vel);
            //  the burst is noise, so its peak jitters; its energy's centre of time does not. For a
            //  burst t e^(-t/Tp) (peaking at Tp) the centre is at 1.5 Tp.
            double e = 0, et = 0;
            for (int i = 0; i < 960; ++i) { const double s = x[(size_t) (LAT + i)]; e += s * s; et += s * s * i; }
            return et / e / FS * 1000.0 / 1.5;
        };
        Params sk0 = sk; sk0.contact = 0.0f;
        Params sv = sk; sv.velo = 1.0f;
        const double pkC = peakMs (sk, 1.0f), pk0 = peakMs (sk0, 1.0f), pkH = peakMs (sv, 1.0f), pkS = peakMs (sv, 0.12f);
        std::printf ("  CONTACT 3 ms: the click peaks at %.2f ms (%.2f instant); hard / soft hit %.2f / %.2f ms\n", pkC, pk0, pkH, pkS);
        CHECK (pkC > 1.2 && pkC < 1.8 && pk0 < 0.3, "CONTACT's click does not peak halfway through the contact");
        CHECK (pkS > pkH + 0.7, "a soft hit's contact is not longer than a hard one's");

        //  SPLIT: the (1,1) mode is two that beat; OT TUNE moves it
        Engine::benchSteady = true;
        Params sp = head (150, 1500); sp.bloom = 0.0f; sp.ring = 0.6f; sp.overtone = 1.0f;
        auto swing = [&] (const Params& p)
        {
            const auto x = one (p, FS, 0.8, 0);
            double lo = 1e9, hi = -1e9;
            for (int w = 0; w < 20; ++w)
            {
                const int a = LAT + 4800 + w * 1200;
                const double l = ampDb (x, a, a + 2400, 150 * r11);
                lo = std::min (lo, l); hi = std::max (hi, l);
            }
            return hi - lo;
        };
        Params sp1 = sp; sp1.split = 40.0f;
        const double sw0 = swing (sp), sw1 = swing (sp1);
        std::printf ("  SPLIT 0 -> 40 ct: the (1,1) mode's level swings %.1f -> %.1f dB (it beats)\n", sw0, sw1);
        CHECK (sw0 < 2.0 && sw1 > 8.0, "SPLIT does not make the (1,1) mode beat");
        Params tu = sp; tu.ottune = 100.0f;
        const double fA = peakFreq (one (sp, FS, 0.6, 0), 4800, 26400, 150 * r11, FS, 150);
        const double fB = peakFreq (one (tu, FS, 0.6, 0), 4800, 26400, 150 * r11 * std::pow (2.0, 100 / 1200.0), FS, 150);
        std::printf ("  OT TUNE +100 ct: the (1,1) mode %.1f -> %.1f Hz (%+.0f ct)\n", fA, fB, 1200 * std::log2 (fB / fA));
        CHECK (std::abs (1200 * std::log2 (fB / fA) - 100.0) < 5.0, "OT TUNE does not move the (1,1) mode");
        Engine::benchSteady = false;

        //  261217.4 (DRUMS-BUGLIST 10e): with a contact the hit's noise brightens with the hit, as recorded
        Params br = head (150, 1500); br.stick = 0.8f; br.highs = 0.3f; br.contact = 2.0f; br.velo = 1.0f;
        auto bright = [&] (float vel) { const auto x = one (br, FS, 0.2, 0, vel);
                                        return bandDb (x, LAT, 480, 5000, 20000) - bandDb (x, LAT, 480, 1000, 5000); };
        const double bS = bright (0.25f), bH = bright (1.0f);
        Params br0 = br; br0.contact = 0.0f;
        const auto x0 = one (br0, FS, 0.2, 0, 0.25f), x1 = one (br0, FS, 0.2, 0, 1.0f);
        const double b0S = bandDb (x0, LAT, 480, 5000, 20000) - bandDb (x0, LAT, 480, 1000, 5000);
        const double b0H = bandDb (x1, LAT, 480, 5000, 20000) - bandDb (x1, LAT, 480, 1000, 5000);
        std::printf ("  CONTACT 2 ms: the hit's noise, 5-20 kHz against 1-5 kHz, soft / hard hit %+.1f / %+.1f dB (no contact %+.1f / %+.1f)\n", bS, bH, b0S, b0H);
        CHECK (bH - bS > 6.0 && std::abs (b0H - b0S) < 2.0, "the hit's noise does not brighten with the hit under CONTACT");

        //  261217.4 (10f): at OVERTONE 100 % the (1,1) mode outlasts the note, as on the recorded toms
        Params ow = head (150, 1500); ow.ring = 0.4f; ow.overtone = 1.0f;
        const auto xo = one (ow, FS, 1.6, 0);
        auto rel = [&] (double a, double b) { const int ia = LAT + (int) (a * FS), ib = LAT + (int) (b * FS);
                                              return bandPeakDb (xo, ia, ib, 150 * r11, 120) - bandPeakDb (xo, ia, ib, 150, 120); };
        const double oE = rel (0.10, 0.30), oL = rel (1.0, 1.4);
        std::printf ("  OVERTONE 100 %%: the (1,1) mode against the note %+.1f dB at 0.1-0.3 s, %+.1f dB at 1.0-1.4 s\n", oE, oL);
        CHECK (oL - oE > 6.0, "at OVERTONE 100 %% the (1,1) mode does not outlast the note");
    }

    // ---- 7. the kit: six drums, SPREAD, an even level ----------------------------------------
    {
        Params p = head (200, 800); p.skin = 0.0f;
        p.spread = 5.0f;
        const double f0 = peakFreq (one (p, FS, 0.6, 0), 4800, 26400, Engine::drumHz (p, 0));
        const double f5 = peakFreq (one (p, FS, 0.6, 5), 4800, 26400, Engine::drumHz (p, 5));
        std::printf ("  SPREAD 5 st: 10\" at %.1f Hz, 18\" floor at %.1f Hz (%.2f st down, 25 wanted)\n",
                     f0, f5, 12 * std::log2 (f0 / f5));
        CHECK (std::abs (12 * std::log2 (f0 / f5) - 25.0) < 0.05, "SPREAD is not the interval");

        double worstSpan = 0;
        for (const char* name : { "Studio Toms", "Rock Toms", "808 Toms", "Simmons SDS-V", "Seventies Dead" })
        {
            const Params q = presetParams (presetByName (name));
            double lo = 1e9, hi = -1e9;
            std::printf ("    %-15s", name);
            for (int d = 0; d < kNumDrums; ++d)
            {
                const double l = tomLoud (one (q, FS, 0.4, d));
                lo = std::min (lo, l); hi = std::max (hi, l);
                std::printf (" %6.1f", l);
            }
            worstSpan = std::max (worstSpan, hi - lo);
            std::printf ("  dB, 10\" .. 18\"\n");
        }
        std::printf ("  the six drums of a kit within %.1f dB of each other\n", worstSpan);
        CHECK (worstSpan < 3.5, "the drums of one kit differ by %.1f dB", worstSpan);
    }

    // ---- 8. STICK, rim shot, SHELL, NOISE, BUZZ -----------------------------------------------
    {
        Params a = presetParams (0); a.stick = 0.0f; a.strike = 0.0f; a.shell = 0.0f;
        Params b = a; b.stick = 1.0f;
        const double sa = bandDb (one (a), LAT, 96, 3000, 16000), sb = bandDb (one (b), LAT, 96, 3000, 16000);
        std::printf ("  STICK 0 -> 100: 3-16 kHz in the first 2 ms %+.1f dB\n", sb - sa);
        CHECK (sb - sa > 15.0, "STICK adds no click");

        Params s = presetParams (0); s.shell = 0.6f; s.skin = 0.0f;
        const double shellHz = 410.0;                                   // the 12" shell
        const auto centre = one (s, FS, 1.0, 1, 1.0f, ART_TOM), rim = one (s, FS, 1.0, 1, 1.0f, ART_RIM);
        const double shC = bandPeakDb (centre, LAT, LAT + 1600, shellHz, 30), shR = bandPeakDb (rim, LAT, LAT + 1600, shellHz, 30);
        std::printf ("  a rim shot: the shell's 410 Hz mode %.1f -> %.1f dB, peak %+.1f dB over a centre hit\n",
                     shC, shR, 20 * std::log10 (peakOf (rim) / peakOf (centre)));
        CHECK (shR - shC > 8.0 && peakOf (rim) > peakOf (centre), "a rim shot is not a rim shot");

        Params s0 = presetParams (0); s0.shell = 0.0f; s0.stick = 0.0f; s0.skin = 0.0f;
        Params s1 = s0; s1.shell = 1.0f;
        const double sh0 = bandPeakDb (one (s0), LAT, LAT + 2400, shellHz, 30), sh1 = bandPeakDb (one (s1), LAT, LAT + 2400, shellHz, 30);
        std::printf ("  SHELL 0 -> 100: the shell's mode %.1f -> %.1f dB\n", sh0, sh1);
        CHECK (sh1 - sh0 > 12.0, "SHELL adds no shell");

        Params n0 = head (180, 500); n0.skin = 0.0f;
        Params n1 = n0; n1.noise = 1.0f;
        const double nn0 = bandDb (one (n0, FS, 0.6, 0), LAT, 4800, 2000, 8000), nn1 = bandDb (one (n1, FS, 0.6, 0), LAT, 4800, 2000, 8000);
        std::printf ("  NOISE 0 -> 100: 2-8 kHz %+.1f dB\n", nn1 - nn0);
        CHECK (nn1 - nn0 > 20.0, "NOISE adds no noise");

        Params z0 = head (180, 1200); z0.bloom = 0.0f;
        Params z1 = z0; z1.buzz = 1.0f;
        const auto xz0 = one (z0, FS, 1.0, 0), xz1 = one (z1, FS, 1.0, 0);
        const double bz0 = bandDb (xz0, 2400, 9600, 3000, 9000), bz1 = bandDb (xz1, 2400, 9600, 3000, 9000);
        //  the wires are slapped once a cycle of the tom: their noise is chopped at its pitch
        std::vector<float> hpz (xz1.size());
        {
            float z = 0.0f;                                        // keep only the wires (above 2 kHz)
            for (size_t i = 1; i < xz1.size(); ++i) { z = 0.75f * (z + xz1[i] - xz1[i - 1]); hpz[i] = z; }
        }
        const double mod = buzzDb (hpz, 2400, 9600, 180.0);
        std::printf ("  BUZZ 0 -> 100: 3-9 kHz %+.1f dB, chopped at the tom's pitch %.1f dB\n", bz1 - bz0, mod);
        CHECK (bz1 - bz0 > 20.0 && mod > -12.0, "BUZZ does not buzz with the tom");
    }

    // ---- 9. rolls: overlapping hits sum, stealing fades, nothing clicks ----------------------
    {
        Params h = presetParams (1); h.stick = 0.0f; h.shell = 0.0f; h.room = 0.0f;
        auto maxStep = [] (const std::vector<float>& x, int a, int b) { float m = 0; for (int i = a + 1; i < b; ++i) m = std::max (m, std::abs (x[(size_t) i] - x[(size_t) i - 1])); return m; };
        const auto two  = render (h, FS, 0.6, { { 0.0, 0, 1.0f, 1 }, { 0.2, 0, 1.0f, 1 } });
        const auto solo = render (h, FS, 0.6, { { 0.2, 0, 1.0f, 1 } });
        const auto old  = render (h, FS, 0.6, { { 0.0, 0, 1.0f, 1 } });
        const int at = 9600;
        const float s2 = maxStep (two, at - 50, at + 480);
        const float bound = maxStep (solo, at - 50, at + 480) + maxStep (old, at - 50, at + 480);
        std::printf ("  a second hit mid-ring: largest step %.4f against %.4f for the two apart\n", s2, bound);
        CHECK (s2 <= bound * 1.05f, "a second hit clicks (%.4f > %.4f)", s2, bound);

        //  a fill: 16th notes at 140 BPM round all six drums twice, so the
        //  seventh steals. Bounded, and no step worse than a hit's own attack.
        Params p = presetParams (2);
        std::vector<Hit> fill;
        for (int i = 0; i < 12; ++i) fill.push_back ({ i * 60.0 / 140.0 / 4.0, 0, 0.9f, i % kNumDrums });
        const auto r = render (p, FS, 2.0, fill);
        const float stepFill = maxStep (r, 0, (int) r.size());
        const float stepOne  = maxStep (one (p, FS, 0.3, 0, 0.9f), 0, 14400);
        std::printf ("  a fill round all six drums twice: peak %.3f, largest step %.4f against %.4f for one hit\n",
                     peakOf (r), stepFill, stepOne);
        CHECK (finite (r) && peakOf (r) <= 1.0f, "a fill is not bounded");
        CHECK (stepFill <= stepOne * 3.0f, "a fill steps %.4f, one hit %.4f", stepFill, stepOne);

        //  A TOM CHOKES ITSELF (261219): 16th notes at 170 BPM on one tom of TAMA SCB, then round three toms: one hit
        //  heard per drum, never two; the drums beside it ring on
        {
            Engine e; e.prepare (FS, 256);
            const Params m = presetParams (presetByName ("TAMA SCB"));
            std::vector<float> L (256), R (256);
            int maxSame = 0, maxAll = 0, maxOn = 0;
            auto run = [&] (double sec, int drum)
            {
                for (int b = 0; b < (int) (sec * FS / 256); ++b)
                {
                    e.process (m, L.data(), R.data(), 256);
                    for (int d = 0; d < kNumDrums; ++d) maxSame = std::max (maxSame, e.voicesHeard (d));
                    maxAll = std::max (maxAll, e.voicesHeard()); maxOn = std::max (maxOn, e.voicesOn());
                }
                (void) drum;
            };
            for (int k = 0; k < 16; ++k) { e.noteOnDrum (2, ART_TOM, 0.9f); run (60.0 / 170.0 / 4.0, 2); }
            const int sameDrum = maxSame;
            for (int k = 0; k < 12; ++k) { e.noteOnDrum (1 + k % 3, ART_TOM, 0.9f); run (60.0 / 170.0 / 4.0, 1 + k % 3); }
            std::printf ("  a 16th roll on one tom: at most %d heard; round three toms: %d heard per tom, %d in all, %d sounding\n",
                         sameDrum, maxSame, maxAll, maxOn);
            CHECK (sameDrum == 1 && maxSame == 1, "a tom stacks on itself (%d, %d heard)", sameDrum, maxSame);
            CHECK (maxAll == 3, "the toms beside it do not ring on (%d heard)", maxAll);
        }
    }

    // ---- 10. TRANSIENT ---------------------------------------------------------------------------
    {
        auto ratio = [&] (float att, float sus, double& early, double& tail)
        {
            Params p = presetParams (1); p.attack = att; p.sustain = sus; p.room = 0.0f; p.comp = 0.0f;
            const auto x = one (p, FS, 1.0);
            early = rmsDb (x, LAT, LAT + 240); tail = rmsDb (x, 14400, 24000);
        };
        double e0, t0, eA, tA, eC, tC, eS, tS, eD, tD;
        ratio (0, 0, e0, t0); ratio (1, 0, eA, tA); ratio (-1, 0, eC, tC); ratio (0, 1, eS, tS); ratio (0, -1, eD, tD);
        std::printf ("  ATTACK +/-: first 5 ms %+.1f / %+.1f dB;  SUSTAIN +/-: 300-500 ms %+.1f / %+.1f dB\n",
                     eA - e0, eC - e0, tS - t0, tD - t0);
        CHECK (eA - e0 > 2.0 && eC - e0 < -2.0, "ATTACK does not move the attack");
        CHECK (tS - t0 > 2.0 && tD - t0 < -4.0, "SUSTAIN does not move the tail");
        CHECK (std::abs (tA - t0) < 1.5, "ATTACK leaks into the tail (%.1f dB)", tA - t0);
    }

    // ---- 11. ROOM and GATE -------------------------------------------------------------------------
    {
        Params a = presetParams (0); a.decay = 150;
        Params b = a; b.room = 0.7f;
        const auto xa = one (a, FS, 1.5, 0), xb = one (b, FS, 1.5, 0);
        const double ta = rmsDb (xa, 24000, 28800), tb = rmsDb (xb, 24000, 28800);
        std::printf ("  ROOM 0 -> 70: 500-600 ms %.1f -> %.1f dB\n", ta, tb);
        CHECK (tb - ta > 25.0, "ROOM adds no tail");
        CHECK (peakOf (xb) <= 1.0f && finite (xb), "ROOM is not bounded");

        Params g = b; g.gate = 200;
        const auto xg = one (g, FS, 1.5, 0);
        const double before = rmsDb (xg, LAT, LAT + (int) (0.18 * FS)) - rmsDb (xb, LAT, LAT + (int) (0.18 * FS));
        const double after  = rmsDb (xg, LAT + (int) (0.225 * FS), LAT + (int) (0.6 * FS));
        std::printf ("  GATE 200 ms: before it %+.2f dB against the open room; 225-600 ms %.1f dB\n", before, after);
        CHECK (std::abs (before) < 0.5, "the gate touches the hit before it closes (%.2f dB)", before);
        CHECK (after < -100.0, "the gate does not cut the room");
    }

    // ---- 12. ECHO ------------------------------------------------------------------------------------
    {
        Params p = presetParams (0); p.echo = 0.6f; p.time = 3.0f; p.decay = 120;
        const auto s = renderSt (p, FS, 2.0, { { 0.0, 0, 1.0f, 0 } }, 256, 120.0);
        auto energyAt = [&] (const std::vector<float>& x, double t) { return rmsDb (x, LAT + (int) (t * FS) - 480, LAT + (int) (t * FS) + 2400); };
        const double l1 = energyAt (s.L, 0.375), r1 = energyAt (s.R, 0.375), l2 = energyAt (s.L, 0.75), r2 = energyAt (s.R, 0.75);
        std::printf ("  ECHO 1/8D at 120 BPM: at 375 ms L %.1f R %.1f dB; at 750 ms L %.1f R %.1f dB\n", l1, r1, l2, r2);
        CHECK (l1 - r1 > 30.0 && r2 - l2 > 30.0, "the echo does not ping-pong");

        Params f = p; f.echo = 1.0f;
        const auto sf = renderSt (f, FS, 20.0, { { 0.0, 0, 1.0f, 0 } });
        const double early = rmsDb (sf.L, 48000, 4 * 48000), late = rmsDb (sf.L, 17 * 48000, 20 * 48000);
        std::printf ("  ECHO 100 %%: 1-4 s %.1f dB, 17-20 s %.1f dB\n", early, late);
        CHECK (late < early - 30.0 && finite (sf.L) && peakOf (sf.L) <= 1.0f, "full echo runs away");
    }

    // ---- 13. DRIVE -----------------------------------------------------------------------------------
    {
        Params c = head (200, 400); c.skin = 0.3f; c.bloom = 0.0f;
        const auto clean = one (c, FS, 1.0, 0);
        const double lc = rmsDb (clean, 0, 14400);
        double worst = 0;
        for (int e = 0; e < NUM_DRIVE_ENGINES; ++e)
            for (float d : { 0.4f, 1.0f })
            {
                Params p = c; p.drive = d; p.engine = (float) e;
                const auto x = one (p, FS, 1.0, 0);
                const double l = rmsDb (x, 0, 14400);
                const double h = ampDb (x, 1200, 4800, 540) - ampDb (clean, 1200, 4800, 540);
                worst = std::max (worst, std::abs (l - lc));
                std::printf ("    %-11s drive %3.0f%%: level %+5.1f dB, 3rd harmonic %+6.1f dB over clean\n",
                             driveEngineName (e), d * 100, l - lc, h);
                CHECK (h > 10.0 || e == ENG_HYPER, "%s at %.0f %% adds no harmonics", driveEngineName (e), d * 100);
                CHECK (finite (x) && peakOf (x) <= 1.0f, "%s is not bounded", driveEngineName (e));
            }
        std::printf ("  drive level match, worst %.1f dB across engines and settings\n", worst);
        //  the engines and their measured trim table are Snare Tactics', and so is the
        //  test tone; SUPERNOVA (a folder and a crusher) moves 4.6 dB on a tom's
        //  head where it moved 4.4 on the snare's
        CHECK (worst < 5.0, "a drive engine changes the level by %.1f dB", worst);

        Engine::benchSteady = true;
        Params a = head (200, 2000); a.skin = 0.0f; a.drive = 1.0f; a.engine = ENG_RAZOR;
        const double al = inharmonicDb (one (a, FS, 1.0, 0), (int) (0.35 * FS), 200, FS);
        Params a4 = a; a4.tune = 400;
        const double al4 = inharmonicDb (one (a4, FS, 1.0, 0), (int) (0.35 * FS), 400, FS);
        Engine::benchSteady = false;
        std::printf ("  aliasing, RAZOR WING at 100 %%: %.1f dB at 200 Hz, %.1f dB at 400 Hz\n", al, al4);
        CHECK (al < -70.0 && al4 < -60.0, "aliasing %.1f / %.1f dB", al, al4);
    }

    // ---- 14. GRIT, COLOUR, COMP, VELOCITY ---------------------------------------------------------
    {
        Engine::benchSteady = true;
        Params g0 = head (200, 2000); g0.skin = 0.0f;
        const double ia = inharmonicDb (one (g0, FS, 1.0, 0), (int) (0.35 * FS), 200, FS);
        Params gs = g0; gs.grit = 0.55f;
        const double ig = inharmonicDb (one (gs, FS, 1.0, 0), (int) (0.35 * FS), 200, FS);
        Engine::benchSteady = false;
        std::printf ("  GRIT 55 %%: off-harmonic energy %.1f dB (clean %.1f)\n", ig, ia);
        CHECK (ig > ia + 20.0, "GRIT does not degrade");

        Params a = presetParams (1); a.stick = 0.8f;
        Params col = a; col.colour = 0.3f;
        const double hfa = bandDb (one (a), LAT, 960, 5000, 12000), hfc = bandDb (one (col), LAT, 960, 5000, 12000);
        std::printf ("  COLOUR 30 %%: 5-12 kHz %+.1f dB\n", hfc - hfa);
        CHECK (hfc - hfa < -6.0, "COLOUR does not darken");

        Params cp = a; cp.comp = 0.7f; cp.speed = 0.8f; cp.room = 0.0f;
        Params cn = cp; cn.comp = 0.0f;
        const auto xn = one (cn), xp = one (cp);
        const double spanA = rmsDb (xn, LAT, LAT + 960) - rmsDb (xn, 19200, 28800);
        const double spanP = rmsDb (xp, LAT, LAT + 960) - rmsDb (xp, 19200, 28800);
        std::printf ("  COMP 70 %%: head-to-tail span %.1f -> %.1f dB\n", spanA, spanP);
        CHECK (spanA - spanP > 6.0, "COMP does not compress (%.1f -> %.1f)", spanA, spanP);

        Params v = a; v.velo = 1.0f;
        const double loud = rmsDb (one (v, FS, 1.0, 1, 1.0f), 0, 14400);
        const double soft = rmsDb (one (v, FS, 1.0, 1, 0.3f), 0, 14400);
        v.velo = 0.0f;
        const auto s0 = one (v, FS, 1.0, 1, 0.3f), s1 = one (v, FS, 1.0, 1, 1.0f);
        std::printf ("  VELOCITY 100 %%: soft hit %.1f dB under a hard one; at 0 %% identical\n", loud - soft);
        CHECK (loud - soft > 8.0, "VELOCITY does nothing");
        CHECK (std::memcmp (s0.data(), s1.data(), s0.size() * sizeof (float)) == 0, "VELOCITY 0 still responds to velocity");
    }

    // ---- 15. every preset, and 300 random toms, bounded and audible ----------------------------
    {
        float worstPk = 0; double quietest = 0; bool fin = true;
        for (int i = 0; i < numPresets(); ++i)
            for (int d : { 0, 5 })
            {
                const auto s = renderSt (presetParams (i), FS, 1.0, { { 0.0, 0, 1.0f, d } });
                worstPk = std::max ({ worstPk, peakOf (s.L), peakOf (s.R) });
                quietest = std::min (quietest, tomLoud (s.L));
                fin = fin && finite (s.L) && finite (s.R);
            }
        uint32_t r = 12345;
        auto rnd = [&] { r = r * 1664525u + 1013904223u; return (float) (r >> 8) / 16777216.0f; };
        for (int i = 0; i < 300; ++i)
        {
            Params p;
            for (int k = 0; k < kNumParams; ++k)
            {
                const auto& s = specs()[k];
                float v = s.lo + (s.hi - s.lo) * rnd();
                if (s.kind != K_FLOAT) v = std::round (v);
                p.*(s.member) = v;
            }
            const auto s = renderSt (p, FS, 0.6, { { 0.0, 36 + (int) (rnd() * 24), rnd() }, { 0.2, 48, 1.0f },
                                                   { 0.21, 0, 0.7f, 5, ART_RIM }, { 0.22, 41, 0.9f } });
            worstPk = std::max ({ worstPk, peakOf (s.L), peakOf (s.R) });
            fin = fin && finite (s.L) && finite (s.R);
        }
        std::printf ("  %d presets x 2 drums + 300 random toms: worst peak %.4f, quietest %.1f dB\n",
                     numPresets(), worstPk, quietest);
        CHECK (fin, "a non-finite sample");
        CHECK (worstPk <= 1.0f, "a tom left the ceiling (%.4f)", worstPk);
        CHECK (quietest > -30.0, "a preset is nearly silent (%.1f dB)", quietest);
    }

    // ---- 16. cost ----------------------------------------------------------------------------------
    {
        Params p = presetParams (presetByName ("Gated Eighties"));
        p.drive = 0.6f; p.grit = 0.2f; p.attack = 0.5f; p.echo = 0.5f; p.ring = 1.0f; p.buzz = 0.5f;
        p.shell = 0.8f; p.noise = 0.5f; p.skin = 0.6f; p.decay = 2500;
        std::vector<Hit> hits;
        for (int i = 0; i < 80; ++i) hits.push_back ({ i * 0.125, 0, 1.0f, i % kNumDrums });
        const auto t0 = std::chrono::steady_clock::now();
        const auto s = renderSt (p, FS, 10.0, hits);
        const double sec = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
        std::printf ("  cost, everything on, long decays, a hit every 125 ms: %.2f %% of one core\n", 100.0 * sec / 10.0);
        CHECK (finite (s.L), "cost run non-finite");
    }

    std::printf ("\n%d checks", checks);
    if (failures == 0) std::printf (" - ALL CLEAR\n");
    else               std::printf (" - %d FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
