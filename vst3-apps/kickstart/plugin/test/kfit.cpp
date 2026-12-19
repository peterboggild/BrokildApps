// KICKSTART — fit the engine to a recorded kick (after Snare Tactics' stfit and ATom's atfit).
//
// The recording is one file with single hits from soft to hard at a fixed
// spacing. For every hit the fitter renders Kickstart's own engine and
// compares, after lining up the onsets:
//   - a band spectrogram (fine bands under 250 Hz, third octaves above, 10 ms frames, 0.8 s),
//   - the ring at fine resolution (100-600 ms, 20-400 Hz) and the hit (0-80 ms, 20-2000 Hz),
//   - where the low end sits (its log-frequency centroid, 25-250 Hz) in five windows: the pitch fall,
//   - the first 40 ms in 1 ms steps, four bands (<150 Hz, 150-1000 Hz, 1-5 kHz, >5 kHz),
//   - the beater against the body (2-10 kHz against 30-200 Hz) at 0-10, 10-40, 40-150 ms,
//   - the transient: the peak of the first 10 ms and its crest over 3-50 ms.
// One level offset for the whole file is taken out (LEVEL sets it). The hits'
// velocities are not known, so they are fitted too (kept in rising order).
//
//   kfit <kick.wav> <first onset s> <spacing s> <hits> <out dir> [gens] [seed] [id=v ...]
//
// Env: KFIT_START=<params.txt>, KFIT_DIMS=id:lo:hi:log,..., KFIT_SIGMA, KFIT_SIGMIN, KFIT_POLISH=n,
// KFIT_VELS, KFIT_HITFLOOR, KFIT_FRAMES, KFIT_W_<term>. The recording is measured, never shipped.

#include "../engine/ks_engine.h"
#include "../engine/ks_presets.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <complex>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <random>
#include <string>
#include <thread>
#include <vector>

using namespace ks;

namespace
{
double kSr = 44100.0;
constexpr double PI = 3.14159265358979323846;

std::vector<float> readWav (const char* path, int& sr)
{
    std::ifstream f (path, std::ios::binary);
    std::vector<char> b ((std::istreambuf_iterator<char> (f)), {});
    auto u32 = [&] (size_t o) { uint32_t v; std::memcpy (&v, &b[o], 4); return v; };
    auto u16 = [&] (size_t o) { uint16_t v; std::memcpy (&v, &b[o], 2); return v; };
    size_t o = 12; int ch = 1, tag = 3, bits = 32; std::vector<float> x;
    while (o + 8 <= b.size())
    {
        const std::string id (&b[o], 4); const uint32_t sz = u32 (o + 4);
        if (id == "fmt ") { tag = u16 (o + 8); ch = u16 (o + 10); sr = (int) u32 (o + 12); bits = u16 (o + 22); }
        if (id == "data")
        {
            const size_t n = sz / (size_t) (bits / 8) / (size_t) ch; x.resize (n);
            for (size_t i = 0; i < n; ++i)
            {
                double acc = 0;
                for (int c = 0; c < ch; ++c)       // mono: the mean of the channels
                {
                    const size_t p = o + 8 + (i * (size_t) ch + (size_t) c) * (size_t) (bits / 8);
                    if (tag == 3 && bits == 32) { float v; std::memcpy (&v, &b[p], 4); acc += v; }
                    else if (bits == 24) { int v = (int) ((uint8_t) b[p] | ((uint8_t) b[p + 1] << 8) | ((int8_t) b[p + 2] << 16)); acc += v / 8388608.0; }
                    else { int16_t v; std::memcpy (&v, &b[p], 2); acc += v / 32768.0; }
                }
                x[i] = (float) (acc / ch);
            }
        }
        o += 8 + sz + (sz & 1);
    }
    return x;
}

void writeWav (const std::string& path, const std::vector<float>& x)
{
    std::ofstream f (path, std::ios::binary);
    auto w32 = [&] (uint32_t v) { f.write ((const char*) &v, 4); };
    auto w16 = [&] (uint16_t v) { f.write ((const char*) &v, 2); };
    f.write ("RIFF", 4); w32 (36 + (uint32_t) x.size() * 4); f.write ("WAVEfmt ", 8);
    w32 (16); w16 (3); w16 (1); w32 ((uint32_t) kSr); w32 ((uint32_t) kSr * 4); w16 (4); w16 (32);
    f.write ("data", 4); w32 ((uint32_t) x.size() * 4); f.write ((const char*) x.data(), (std::streamsize) x.size() * 4);
}

void fft (std::vector<std::complex<double>>& a)
{
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i) { size_t bit = n >> 1; for (; j & bit; bit >>= 1) j ^= bit; j ^= bit; if (i < j) std::swap (a[i], a[j]); }
    for (size_t len = 2; len <= n; len <<= 1)
    {
        const double ang = -2 * PI / (double) len; const std::complex<double> wl (std::cos (ang), std::sin (ang));
        for (size_t i = 0; i < n; i += len)
        {
            std::complex<double> w (1);
            for (size_t j = 0; j < len / 2; ++j) { auto u = a[i + j], v = a[i + j + len / 2] * w; a[i + j] = u + v; a[i + j + len / 2] = u - v; w *= wl; }
        }
    }
}

std::vector<double> specDb (const std::vector<float>& x, size_t s, size_t N, size_t NF)
{
    std::vector<std::complex<double>> a (NF);
    for (size_t i = 0; i < N; ++i)
    {
        const double w = 0.5 - 0.5 * std::cos (2 * PI * (double) i / (double) (N - 1));
        a[i] = (s + i < x.size() ? x[s + i] : 0.0f) * w;
    }
    fft (a);
    std::vector<double> m (NF / 2);
    for (size_t i = 0; i < NF / 2; ++i) m[i] = 10 * std::log10 (std::norm (a[i]) + 1e-24);
    return m;
}

size_t onsetOf (const std::vector<float>& x, size_t from, size_t to)
{
    float pk = 0; for (size_t i = from; i < std::min (to, x.size()); ++i) pk = std::max (pk, std::abs (x[i]));
    for (size_t i = from; i < std::min (to, x.size()); ++i) if (std::abs (x[i]) > 0.02f * pk) return i;
    return from;
}

struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    static Biquad make (double fc, int type)     // 0 low-pass, 1 high-pass
    {
        Biquad q; const double w = 2 * PI * fc / kSr, c = std::cos (w), al = std::sin (w) / (2 * 0.7071), a0 = 1 + al;
        if (type == 1) { q.b0 = (1 + c) / 2 / a0; q.b1 = -(1 + c) / a0; q.b2 = q.b0; }
        else           { q.b0 = (1 - c) / 2 / a0; q.b1 = (1 - c) / a0; q.b2 = q.b0; }
        q.a1 = -2 * c / a0; q.a2 = (1 - al) / a0; return q;
    }
    double tick (double x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
};

constexpr int kFineBins = 40;             // 1 ms each
int kFrames = 80;                         // 10 ms each: 0.8 s (KFIT_FRAMES)
int kHop = 441;

//  the bands: fine at the bottom, where a kick lives, third octaves above
const std::vector<double>& bandEdges()
{
    static const std::vector<double> e = { 25, 40, 50, 63, 80, 100, 125, 160, 200, 250, 315, 400, 500, 630, 800, 1000,
                                           1250, 1600, 2000, 2500, 3150, 4000, 5000, 6300, 8000, 10000, 12500, 16000 };
    return e;
}
size_t NF() { return 1 << 16; }
double binHz() { return kSr / (double) NF(); }

struct Feat
{
    std::vector<double> bands, late, early;
    double cent[5] {};                    // where the low end sits (log-frequency centroid, 25-250 Hz), five windows
    std::vector<double> fine[4];
    double tilt[3] {};                    // the beater (2-10 kHz) against the body (30-200 Hz)
    double peak = 0, crest = 0;
    std::vector<double> low;              // the low end's shape: 1/6 octaves 25-200 Hz, 0-50, 50-200, 200-600 ms, dB re its own top
    //  the hit itself (261220, round 15): what a loud hit's first 200 ms does, for the loudest hits
    std::vector<double> hfEnv, midEnv;    // >1 kHz and 300-1000 Hz, dB, in kLoudEdges windows
    std::vector<double> shape;            // third octaves 250 Hz-12.5 kHz over 0-200 ms, dB
    double rms50 = 0, rms300 = 0;         // each hit's loudness, 0-50 and 0-300 ms (dB)
    double tonal = 0;                     // 99th percentile of the 300-6000 Hz spectrum over its local mean: lines, a comb
};
const double kLoudEdges[] = { 0, 2, 4, 6, 8, 12, 16, 24, 32, 48, 64, 96, 128, 200 };   // ms
constexpr int kLoudBins = 13;

Feat features (const std::vector<float>& x, size_t on)
{
    const auto& edges = bandEdges();
    const int nb = (int) edges.size() - 1;
    Feat F; F.bands.assign ((size_t) (kFrames * nb), -240.0);
    for (int fr = 0; fr < kFrames; ++fr)
    {
        //  under 250 Hz a long window (93 ms) to resolve the bands, above it a short one (23 ms)
        const size_t at = on + (size_t) fr * (size_t) kHop;
        const auto mL = specDb (x, at, 4096, 4096), mS = specDb (x, at, 1024, 1024);
        for (int b = 0; b < nb; ++b)
        {
            const bool lo = edges[(size_t) b + 1] <= 250.0;
            const auto& m = lo ? mL : mS; const double W = lo ? 4096.0 : 1024.0;
            //  the long window spreads its energy over 4x the bins of the short; scale to match
            double e = 0; const int a0 = (int) std::ceil (edges[(size_t) b] * W / kSr), a1 = std::max (a0 + 1, (int) (edges[(size_t) b + 1] * W / kSr));
            for (int i = a0; i < a1 && i < (int) W / 2; ++i) e += std::pow (10.0, m[(size_t) i] / 10);
            F.bands[(size_t) (fr * nb + b)] = 10 * std::log10 (e * (lo ? 0.25 : 1.0) + 1e-24);
        }
    }
    const size_t nf = NF();
    {
        const auto m = specDb (x, on + (size_t) (0.1 * kSr), (size_t) (0.5 * kSr), nf);
        for (size_t i = (size_t) (20.0 / binHz()); i < (size_t) (400.0 / binHz()); ++i) F.late.push_back (m[i]);
    }
    {
        const auto m = specDb (x, on, (size_t) (0.08 * kSr), nf);
        for (size_t i = (size_t) (20.0 / binHz()); i < (size_t) (2000.0 / binHz()); ++i) F.early.push_back (m[i]);
    }
    {
        const double wa[5] = { 0.0, 0.02, 0.05, 0.1, 0.2 }, wb[5] = { 0.02, 0.05, 0.1, 0.2, 0.4 };
        for (int k = 0; k < 5; ++k)
        {
            const auto m = specDb (x, on + (size_t) (wa[k] * kSr), (size_t) ((wb[k] - wa[k]) * kSr), nf);
            double sw = 0, sl = 0;
            for (size_t i = (size_t) (25.0 / binHz()); i < (size_t) (250.0 / binHz()); ++i)
            {
                const double e = std::pow (10.0, m[i] / 10); sw += e; sl += e * std::log2 ((double) i * binHz());
            }
            F.cent[k] = std::exp2 (sl / (sw + 1e-30));
        }
    }
    {
        //  the first 40 ms in 1 ms steps, four bands
        Biquad l1 = Biquad::make (150, 0), l2 = l1;
        Biquad m1 = Biquad::make (150, 1), m2 = m1, m3 = Biquad::make (1000, 0), m4 = m3;
        Biquad h1 = Biquad::make (1000, 1), h2 = h1, h3 = Biquad::make (5000, 0), h4 = h3;
        Biquad t1 = Biquad::make (5000, 1), t2 = t1;
        const size_t pre = std::min<size_t> (on, 96);
        auto run = [&] (double v, double* o)
        {
            o[0] = l2.tick (l1.tick (v));
            o[1] = m4.tick (m3.tick (m2.tick (m1.tick (v))));
            o[2] = h4.tick (h3.tick (h2.tick (h1.tick (v))));
            o[3] = t2.tick (t1.tick (v));
        };
        double o[4];
        for (size_t i = on - pre; i < on; ++i) run (x[i], o);
        const int N = (int) std::lround (0.001 * kSr);
        for (int k = 0; k < kFineBins; ++k)
        {
            double e[4] {};
            for (int i = 0; i < N; ++i)
            {
                const size_t s = on + (size_t) (k * N + i);
                run (s < x.size() ? x[s] : 0.0, o);
                for (int q = 0; q < 4; ++q) e[q] += o[q] * o[q];
            }
            for (int q = 0; q < 4; ++q) F.fine[q].push_back (10 * std::log10 (e[q] / N + 1e-24));
        }
    }
    {
        const double ta[3] = { 0.0, 0.01, 0.04 }, tb[3] = { 0.01, 0.04, 0.15 };
        for (int w = 0; w < 3; ++w)
        {
            const auto m = specDb (x, on + (size_t) (ta[w] * kSr), (size_t) ((tb[w] - ta[w]) * kSr), 16384);
            double hi = 0, lo = 0;
            for (size_t i = 0; i < m.size(); ++i)
            {
                const double fq = (double) i * kSr / 16384.0, e = std::pow (10.0, m[i] / 10);
                if (fq >= 2000 && fq < 10000) hi += e; else if (fq >= 30 && fq < 200) lo += e;
            }
            F.tilt[w] = 10 * std::log10 ((hi + 1e-24) / (lo + 1e-24));
        }
    }
    {
        const double la[3] = { 0.0, 0.05, 0.2 }, lb[3] = { 0.05, 0.2, 0.6 };
        for (int w = 0; w < 3; ++w)
        {
            const auto m = specDb (x, on + (size_t) (la[w] * kSr), (size_t) ((lb[w] - la[w]) * kSr), nf);
            std::vector<double> v;
            for (int b = 0; b < 18; ++b)
            {
                const double f0 = 25.0 * std::exp2 (b / 6.0), f1 = 25.0 * std::exp2 ((b + 1) / 6.0);
                double e = 0; for (size_t i = (size_t) std::ceil (f0 / binHz()); i < (size_t) (f1 / binHz()); ++i) e += std::pow (10.0, m[i] / 10);
                v.push_back (10 * std::log10 (e + 1e-24));
            }
            const double t = *std::max_element (v.begin(), v.end());
            for (double d : v) F.low.push_back (std::max (-40.0, d - t));
        }
    }
    {
        //  the hit itself: the top's and the middle's level over time, the spectrum's shape, and whether it combs
        Biquad a1 = Biquad::make (1000, 1), a2 = a1, b1 = Biquad::make (300, 1), b2 = b1, b3 = Biquad::make (1000, 0), b4 = b3;
        const size_t pre = std::min<size_t> (on, 96);
        for (size_t i = on - pre; i < on; ++i) { a2.tick (a1.tick (x[i])); b4.tick (b3.tick (b2.tick (b1.tick (x[i])))); }
        for (int w = 0; w < kLoudBins; ++w)
        {
            const size_t i0 = on + (size_t) (kLoudEdges[w] * 0.001 * kSr), i1 = on + (size_t) (kLoudEdges[w + 1] * 0.001 * kSr);
            double eh = 0, em = 0;
            for (size_t i = i0; i < i1; ++i)
            {
                const double v = i < x.size() ? x[i] : 0.0;
                const double h = a2.tick (a1.tick (v)), m = b4.tick (b3.tick (b2.tick (b1.tick (v))));
                eh += h * h; em += m * m;
            }
            const double n = (double) std::max<size_t> (1, i1 - i0);
            F.hfEnv.push_back (10 * std::log10 (eh / n + 1e-24)); F.midEnv.push_back (10 * std::log10 (em / n + 1e-24));
        }
        const size_t N = (size_t) (0.2 * kSr), NF2 = 16384;
        const auto m = specDb (x, on, N, NF2);
        const double bh = kSr / (double) NF2;
        for (int b = 0; b < 18; ++b)
        {
            const double c = 250.0 * std::exp2 (b / 3.0), f0 = c * std::exp2 (-1.0 / 6), f1 = c * std::exp2 (1.0 / 6);
            double e = 0; for (size_t i = (size_t) std::ceil (f0 / bh); i < (size_t) (f1 / bh) && i < m.size(); ++i) e += std::pow (10.0, m[i] / 10);
            F.shape.push_back (10 * std::log10 (e + 1e-24));
        }
        //  lines over the local mean (1/6 octave, in dB): noise sits ~9 dB up at the 99th percentile, a comb far more
        std::vector<double> pre2 (m.size() + 1, 0.0);
        for (size_t i = 0; i < m.size(); ++i) pre2[i + 1] = pre2[i] + m[i];
        std::vector<double> dev;
        for (size_t i = (size_t) (300 / bh); i < (size_t) (6000 / bh) && i < m.size(); ++i)
        {
            const size_t lo = (size_t) (i * std::exp2 (-1.0 / 12)), hi = std::min (m.size(), (size_t) (i * std::exp2 (1.0 / 12)) + 1);
            dev.push_back (m[i] - (pre2[hi] - pre2[lo]) / (double) (hi - lo));
        }
        const size_t k99 = dev.size() * 99 / 100;
        std::nth_element (dev.begin(), dev.begin() + (long) k99, dev.end());
        F.tonal = dev.empty() ? 0.0 : dev[k99];
    }
    {
        double pk = 0, e = 0; int n = 0;
        for (size_t i = on; i < on + (size_t) (0.01 * kSr) && i < x.size(); ++i) pk = std::max (pk, (double) std::abs (x[i]));
        for (size_t i = on + (size_t) (0.003 * kSr); i < on + (size_t) (0.05 * kSr) && i < x.size(); ++i) { e += (double) x[i] * x[i]; ++n; }
        F.peak = 20 * std::log10 (pk + 1e-12);
        double e50 = 0, e300 = 0;
        for (size_t i = on; i < on + (size_t) (0.3 * kSr) && i < x.size(); ++i)
        {
            const double v = (double) x[i] * x[i]; e300 += v; if (i < on + (size_t) (0.05 * kSr)) e50 += v;
        }
        F.rms50 = 10 * std::log10 (e50 / (0.05 * kSr) + 1e-24); F.rms300 = 10 * std::log10 (e300 / (0.3 * kSr) + 1e-24);
        F.crest = F.peak - 10 * std::log10 (e / std::max (1, n) + 1e-24);
    }
    return F;
}

struct Score { double total = 0, band = 0, late = 0, early = 0, cents = 0, fine = 0, tilt = 0, trans = 0, low = 0, loud = 0, level = 0; };

//  weights; KFIT_W_<name>=v overrides
double gHitFloor = 65.0;
double wLate = 0.5, wEarly = 0.5, wCents = 0.02, wFine = 0.3, wTilt = 0.5, wTrans = 0.3, wLow = 1.0, wLoud = 0.0;
double wShape = 1.0, wTonal = 0.5;
double wLevel = 0.0;                      // LEVEL: every hit as loud as its recording (0-50, 0-300 ms, peak; KFIT_W_LEVEL)       // wTonal: lines over the recording's, per dB (KFIT_W_TONAL)                      // inside LOUD: the spectrum's shape against the envelopes (KFIT_W_SHAPE)
int gLoudHits = 3;                        // the loudest hits the LOUD term looks at (KFIT_LOUDHITS)

Score compare (const std::vector<Feat>& rec, const std::vector<Feat>& ren, double& offsetOut)
{
    double top = -1e9; for (const auto& f : rec) for (double v : f.bands) top = std::max (top, v);
    std::vector<double> hitTop;
    for (const auto& fz : rec) hitTop.push_back (*std::max_element (fz.bands.begin(), fz.bands.end()));
    std::vector<double> d;
    for (size_t h = 0; h < rec.size(); ++h)
        for (size_t i = 0; i < rec[h].bands.size(); ++i)
            if (rec[h].bands[i] > top - 40.0) d.push_back (rec[h].bands[i] - ren[h].bands[i]);
    std::nth_element (d.begin(), d.begin() + (long) d.size() / 2, d.end());
    const double off = d.empty() ? 0.0 : d[d.size() / 2];
    offsetOut = off;

    Score S; double nB = 0, nL = 0, nE = 0, nC = 0;
    for (size_t h = 0; h < rec.size(); ++h)
    {
        const double fl = std::max (hitTop[h] - gHitFloor, top - 95.0);
        for (size_t i = 0; i < rec[h].bands.size(); ++i)
        {
            const double a = std::max (fl, rec[h].bands[i]), b = std::max (fl, ren[h].bands[i] + off);
            S.band += std::abs (a - b); nB += 1;
        }
        auto cmp = [&] (const std::vector<double>& A, const std::vector<double>& B, double& acc, double& n)
        {
            const double ta = *std::max_element (A.begin(), A.end());
            for (size_t i = 0; i < A.size(); ++i)
            {
                const double a = std::max (ta - 45.0, A[i]), b = std::max (ta - 45.0, B[i] + off);
                acc += std::abs (a - b); n += 1;
            }
        };
        cmp (rec[h].late, ren[h].late, S.late, nL);
        cmp (rec[h].early, ren[h].early, S.early, nE);
        for (int k = 0; k < 5; ++k) { S.cents += std::abs (1200 * std::log2 (ren[h].cent[k] / rec[h].cent[k])); nC += 1; }
        {
            double acc = 0;
            for (int q = 0; q < 4; ++q)
            {
                const double tp = *std::max_element (rec[h].fine[q].begin(), rec[h].fine[q].end());
                for (int b = 0; b < kFineBins; ++b)
                    acc += std::abs (std::max (tp - 45, rec[h].fine[q][(size_t) b]) - std::max (tp - 45, ren[h].fine[q][(size_t) b] + off));
            }
            S.fine += acc / (4 * kFineBins);
        }
        { double a = 0; for (int w = 0; w < 3; ++w) a += std::abs (rec[h].tilt[w] - ren[h].tilt[w]); S.tilt += a / 3; }
        { double a = 0; for (size_t i = 0; i < rec[h].low.size(); ++i) a += std::abs (rec[h].low[i] - ren[h].low[i]); S.low += a / (double) rec[h].low.size(); }
        S.trans += 0.5 * (std::abs (rec[h].peak - (ren[h].peak + off)) + std::abs (rec[h].crest - ren[h].crest));
        S.level += (std::abs (rec[h].rms50 - (ren[h].rms50 + off)) + std::abs (rec[h].rms300 - (ren[h].rms300 + off))
                    + std::abs (rec[h].peak - (ren[h].peak + off))) / 3.0;
    }
    {
        //  LOUD (261220): the loudest hits' first 200 ms - the top and the middle over time, the spectrum's shape
        //  (re each hit's own top, so the level offset stays the band term's), and no comb where the recording has none
        std::vector<size_t> ord (rec.size());
        for (size_t h = 0; h < ord.size(); ++h) ord[h] = h;
        std::sort (ord.begin(), ord.end(), [&] (size_t a, size_t b) { return rec[a].peak > rec[b].peak; });
        const size_t nh = std::min (ord.size(), (size_t) std::max (1, gLoudHits));
        for (size_t q = 0; q < nh; ++q)
        {
            const auto& A = rec[ord[q]]; const auto& B = ren[ord[q]];
            double acc = 0, n = 0;
            const double th = *std::max_element (A.hfEnv.begin(), A.hfEnv.end()), tm = *std::max_element (A.midEnv.begin(), A.midEnv.end());
            for (int w = 0; w < kLoudBins; ++w)
            {
                acc += std::abs (std::max (th - 45, A.hfEnv[(size_t) w]) - std::max (th - 45, B.hfEnv[(size_t) w] + off));
                acc += std::abs (std::max (tm - 45, A.midEnv[(size_t) w]) - std::max (tm - 45, B.midEnv[(size_t) w] + off));
                n += 2;
            }
            //  the shape: each band against the hit's own mean over 300 Hz-6 kHz, so a bump or a dip counts, not the level
            double ma = 0, mb = 0; int nm = 0;
            for (size_t i = 1; i < 15 && i < A.shape.size(); ++i) { ma += A.shape[i]; mb += B.shape[i]; ++nm; }
            ma /= nm; mb /= nm;
            double sh = 0;
            for (size_t i = 0; i < A.shape.size(); ++i) sh += std::abs (std::max (-50.0, A.shape[i] - ma) - std::max (-50.0, B.shape[i] - mb));
            S.loud += acc / n + wShape * sh / (double) A.shape.size() + wTonal * std::max (0.0, B.tonal - A.tonal);
        }
        S.loud /= (double) nh;
    }
    const double H = (double) rec.size();
    S.band /= nB; S.late /= nL; S.early /= nE; S.cents /= nC; S.fine /= H; S.tilt /= H; S.trans /= H; S.low /= H; S.level /= H;
    S.total = S.band + wLate * S.late + wEarly * S.early + wCents * std::min (S.cents, 1200.0)
            + wFine * S.fine + wTilt * S.tilt + wTrans * S.trans + wLow * S.low + wLoud * S.loud + wLevel * S.level;
    return S;
}

struct Dim { std::string id; float lo, hi; bool log; };
std::vector<Dim> gDims =
{
    { "pitch", 30.f, 120.f, true }, { "sweep", 0.f, 36.f, false }, { "bend", 2.f, 200.f, true },
    { "decay", 80.f, 2000.f, true }, { "curve", 0.f, 1.f, false }, { "wave", 0.f, 1.f, false },
    { "skin", 0.f, 1.f, false }, { "click", 0.f, 1.f, false }, { "tone", 0.f, 1.f, false },
    { "room", 0.f, 1.f, false }, { "attack", -1.f, 1.f, false }, { "sustain", -1.f, 1.f, false },
    { "comp", 0.f, 0.8f, false }, { "speed", 0.f, 1.f, false }, { "velo", 0.2f, 1.f, false },
};
int kD = 0;            // engine dimensions
int gHits = 0;         // + one velocity per hit

float denormDim (int d, double u)
{
    u = std::clamp (u, 0.0, 1.0); const Dim& D = gDims[(size_t) d];
    return D.log ? (float) (D.lo * std::pow (D.hi / D.lo, u)) : (float) (D.lo + (D.hi - D.lo) * u);
}
double normDim (int d, float v)
{
    const Dim& D = gDims[(size_t) d];
    return D.log ? std::log (v / D.lo) / std::log (D.hi / D.lo) : (v - D.lo) / (D.hi - D.lo);
}

int presetByName (const char* name)
{
    for (int i = 0; i < numPresets(); ++i) if (std::strcmp (preset (i).name, name) == 0) return i;
    return 0;
}

struct Job
{
    std::vector<Feat> rec;
    std::map<std::string, float> fixed;
    std::vector<float> fixedVels;      // KFIT_VELS: velocities given, not fitted
};

Params paramsFor (const Job& J, const std::vector<double>& u)
{
    Params p = presetParams (0);
    p.key = 0.0f; p.level = -12.0f; p.drive = 0.0f; p.grit = 0.0f;
    for (int d = 0; d < kD; ++d) setById (p, gDims[(size_t) d].id.c_str(), denormDim (d, u[(size_t) d]));
    for (auto& kv : J.fixed) setById (p, kv.first.c_str(), kv.second);
    return p;
}

//  velocities: the hit's own dimension, sorted so the order stays soft .. hard
std::vector<float> velsFor (const Job& J, const std::vector<double>& u)
{
    if (! J.fixedVels.empty()) return J.fixedVels;
    std::vector<float> v;
    for (int h = 0; h < gHits; ++h) v.push_back ((float) (0.03 + 0.97 * std::clamp (u[(size_t) (kD + h)], 0.0, 1.0)));
    std::sort (v.begin(), v.end());
    if (std::getenv ("KFIT_TOPVEL1") && ! v.empty()) v.back() = 1.0f;     // the hardest hit is full velocity (MIDI 127)
    return v;
}

Score evalU (const Job& J, const std::vector<double>& u, double& off, std::vector<std::vector<float>>* keep = nullptr)
{
    const Params p = paramsFor (J, u);
    const auto vels = velsFor (J, u);
    std::vector<Feat> ren;
    const int n = (int) ((0.01 * kFrames + 0.2) * kSr);
    for (int h = 0; h < gHits; ++h)
    {
        std::vector<float> x;
        Engine::renderHit (p, kSr, 36, vels[(size_t) h], x, n);
        const size_t on = onsetOf (x, 0, (size_t) (0.05 * kSr));
        ren.push_back (features (x, on));
        if (keep) keep->push_back (std::vector<float> (x.begin() + (long) on, x.end()));
    }
    return compare (J.rec, ren, off);
}
} // namespace

int main (int argc, char** argv)
{
    if (argc < 6) { std::printf ("kfit <wav> <first s> <spacing s> <hits> <outdir> [gens] [seed] [id=v ...]\n"); return 2; }
    auto envW = [] (const char* n, double& w) { if (const char* s = std::getenv (n)) w = std::atof (s); };
    envW ("KFIT_W_LATE", wLate); envW ("KFIT_W_EARLY", wEarly); envW ("KFIT_W_CENTS", wCents);
    envW ("KFIT_W_FINE", wFine); envW ("KFIT_W_TILT", wTilt); envW ("KFIT_W_TRANS", wTrans); envW ("KFIT_W_LOW", wLow); envW ("KFIT_W_LOUD", wLoud); envW ("KFIT_W_SHAPE", wShape); envW ("KFIT_W_TONAL", wTonal); envW ("KFIT_W_LEVEL", wLevel);
    if (const char* lh = std::getenv ("KFIT_LOUDHITS")) gLoudHits = std::max (1, std::atoi (lh));
    if (const char* fr = std::getenv ("KFIT_FRAMES")) kFrames = std::max (40, std::atoi (fr));
    if (const char* sa = std::getenv ("KFIT_SNATT")) Engine::snAttMs = std::atof (sa);
    if (const char* ex = std::getenv ("KFIT_DIMS"))      // extra dimensions: id:lo:hi:log,...
    {
        std::string s = ex; size_t a = 0;
        while (a < s.size())
        {
            size_t b = s.find (',', a); if (b == std::string::npos) b = s.size();
            const std::string t = s.substr (a, b - a); a = b + 1;
            char id[64]; float lo, hi; int lg = 0;
            if (std::sscanf (t.c_str(), "%63[^:]:%f:%f:%d", id, &lo, &hi, &lg) >= 3)
            {
                bool had = false;      //  an id already in the list gets the new range
                for (auto& D : gDims) if (D.id == id) { D.lo = lo; D.hi = hi; D.log = lg != 0; had = true; }
                if (! had) gDims.push_back ({ id, lo, hi, lg != 0 });
            }
        }
    }
    kD = (int) gDims.size();

    if (const char* dump = std::getenv ("KFIT_DUMP"))      // KFIT_DUMP="id=v,id=v": print one hit's envelope and stop
    {
        Params p = presetParams (0); p.key = 0.0f;
        std::string s2 = dump; size_t a2 = 0;
        while (a2 < s2.size()) { size_t b2 = s2.find (',', a2); if (b2 == std::string::npos) b2 = s2.size(); const std::string t = s2.substr (a2, b2 - a2); a2 = b2 + 1;
            const auto eq = t.find ('='); if (eq != std::string::npos) setById (p, t.substr (0, eq).c_str(), (float) std::atof (t.c_str() + eq + 1)); }
        const float dv = std::getenv ("KFIT_DUMPVEL") ? (float) std::atof (std::getenv ("KFIT_DUMPVEL")) : 1.0f;
        std::vector<float> y; Engine::renderHit (p, 44100.0, 36, dv, y, 44100);
        for (int w = 0; w < 50; ++w) { double e = 0; for (int i = 0; i < 882; ++i) e += (double) y[(size_t) (w * 882 + i)] * y[(size_t) (w * 882 + i)];
            std::printf ("%4.0f", 10 * std::log10 (e / 882 + 1e-24)); }
        std::printf ("  (dB, 20 ms steps)\n");
        if (const char* w = std::getenv ("KFIT_DUMPWAV")) { kSr = 44100.0; writeWav (w, y); }
        return 0;
    }
    int sr = 0; const auto x = readWav (argv[1], sr);
    kSr = sr; kHop = (int) std::lround (0.01 * kSr);
    const double first = std::atof (argv[2]), spacing = std::atof (argv[3]);
    if (const char* e = std::getenv ("KFIT_HITFLOOR")) gHitFloor = std::atof (e);
    gHits = std::atoi (argv[4]);
    const std::string outDir = argv[5];
    const int gens = argc > 6 ? std::atoi (argv[6]) : 200;
    const unsigned seed = argc > 7 ? (unsigned) std::atoi (argv[7]) : 1u;
    Job J;
    for (int a = 8; a < argc; ++a)
    {
        const char* eq = std::strchr (argv[a], '='); if (! eq) continue;
        J.fixed[std::string (argv[a], (size_t) (eq - argv[a]))] = (float) std::atof (eq + 1);
    }
    if (const char* vs = std::getenv ("KFIT_VELS"))
    {
        std::string s = vs; size_t a = 0;
        while (a < s.size()) { size_t b = s.find (',', a); if (b == std::string::npos) b = s.size(); J.fixedVels.push_back ((float) std::atof (s.substr (a, b - a).c_str())); a = b + 1; }
    }

    //  the note: the strongest line between 120 and 300 Hz, 20-120 ms into the middle hit
    std::vector<std::vector<float>> recHits;
    std::vector<size_t> ons;
    for (int h = 0; h < gHits; ++h)
    {
        const size_t t = (size_t) std::max (0.0, (first + spacing * h - 0.05) * kSr);
        ons.push_back (onsetOf (x, t, t + (size_t) (0.25 * kSr)));
    }
    std::printf ("sample rate %d\n", sr);
    for (int h = 0; h < gHits; ++h)
    {
        const size_t on = ons[(size_t) h];
        J.rec.push_back (features (x, on));
        recHits.emplace_back (x.begin() + (long) on, x.begin() + (long) std::min (x.size(), on + (size_t) ((0.01 * kFrames + 0.2) * kSr)));
        const auto& F = J.rec.back();
        std::printf ("hit %d  onset %.4f s  peak %.1f dBFS  low end %.0f %.0f %.0f %.0f %.0f Hz  beater/body %.0f %.0f %.0f dB\n", h, on / kSr,
                     F.peak, F.cent[0], F.cent[1], F.cent[2], F.cent[3], F.cent[4], F.tilt[0], F.tilt[1], F.tilt[2]);
    }

    const int nDim = kD + (J.fixedVels.empty() ? gHits : 0);
    std::vector<double> mean ((size_t) nDim, 0.5);
    {
        Params s = presetParams (presetByName ("Studio Kick"));
        for (int d = 0; d < kD; ++d) mean[(size_t) d] = std::clamp (normDim (d, getById (s, gDims[(size_t) d].id.c_str())), 0.0, 1.0);
        for (int h = 0; h < gHits && kD + h < nDim; ++h) mean[(size_t) (kD + h)] = (double) (h + 1) / gHits;
    }
    if (const char* st = std::getenv ("KFIT_START"))
    {
        std::ifstream sf (st); std::string line;
        while (std::getline (sf, line))
        {
            const auto eq = line.find ('='); if (eq == std::string::npos) continue;
            const std::string id = line.substr (0, eq); const float v = std::stof (line.substr (eq + 1));
            for (int d = 0; d < kD; ++d) if (id == gDims[(size_t) d].id) mean[(size_t) d] = std::clamp (normDim (d, v), 0.0, 1.0);
            if (id.rfind ("vel", 0) == 0 && kD < nDim)
            {
                const int h = std::atoi (id.c_str() + 3);
                if (h >= 0 && h < gHits) mean[(size_t) (kD + h)] = std::clamp ((v - 0.03) / 0.97, 0.0, 1.0);
            }
        }
        std::printf ("started from %s\n", st);
    }
    for (auto& kv : J.fixed) for (int d = 0; d < kD; ++d) if (kv.first == gDims[(size_t) d].id) mean[(size_t) d] = normDim (d, kv.second);

    std::mt19937 rng (seed);
    std::normal_distribution<double> N01;
    const int lambda = 32, mu = 8;
    double sigma = 0.15, sigMin = 0.004;
    if (const char* e = std::getenv ("KFIT_SIGMA")) sigma = std::atof (e);
    if (const char* e = std::getenv ("KFIT_SIGMIN")) sigMin = std::atof (e);
    std::vector<double> best = mean; double bestScore = 1e18;
    const unsigned nth = std::max (1u, std::thread::hardware_concurrency() - 2);

    for (int g = 0; g < gens; ++g)
    {
        std::vector<std::vector<double>> pop ((size_t) lambda);
        for (int i = 0; i < lambda; ++i)
        {
            pop[(size_t) i] = mean;
            if (i > 0) for (int d = 0; d < nDim; ++d) pop[(size_t) i][(size_t) d] = std::clamp (mean[(size_t) d] + sigma * N01 (rng), 0.0, 1.0);
            for (auto& kv : J.fixed) for (int d = 0; d < kD; ++d) if (kv.first == gDims[(size_t) d].id) pop[(size_t) i][(size_t) d] = normDim (d, kv.second);
        }
        std::vector<double> sc ((size_t) lambda);
        std::atomic<int> next { 0 };
        std::vector<std::thread> th;
        for (unsigned t = 0; t < std::min<unsigned> (nth, (unsigned) lambda); ++t)
            th.emplace_back ([&] { for (int i; (i = next++) < lambda; ) { double off; sc[(size_t) i] = evalU (J, pop[(size_t) i], off).total; } });
        for (auto& t : th) t.join();
        std::vector<int> idx ((size_t) lambda); for (int i = 0; i < lambda; ++i) idx[(size_t) i] = i;
        std::sort (idx.begin(), idx.end(), [&] (int a, int b) { return sc[(size_t) a] < sc[(size_t) b]; });
        if (sc[(size_t) idx[0]] < bestScore) { bestScore = sc[(size_t) idx[0]]; best = pop[(size_t) idx[0]]; }
        std::vector<double> nm ((size_t) nDim, 0.0);
        for (int k = 0; k < mu; ++k) for (int d = 0; d < nDim; ++d) nm[(size_t) d] += pop[(size_t) idx[(size_t) k]][(size_t) d] / mu;
        const bool improved = idx[0] != 0;
        sigma *= improved ? 1.05 : 0.85;
        sigma = std::clamp (sigma, sigMin, 0.3);
        mean = nm;
        if (g % 10 == 0 || g == gens - 1) { std::printf ("gen %3d  best %.3f  sigma %.3f\n", g, bestScore, sigma); std::fflush (stdout); }
    }

    //  KFIT_POLISH=n: n sweeps of a coordinate search from the best found. Each sweep tries every control a step up
    //  and a step down (all at once, in parallel), takes the improving moves together if that is better still, else
    //  the best one; a control that helped in neither direction halves its step. The evolution strategy stalls near a
    //  good point (rounds 4 and 6 never left their start); this does not.
    if (const char* pe = std::getenv ("KFIT_POLISH"))
    {
        const int sweeps = std::atoi (pe);
        std::vector<double> step ((size_t) nDim, 0.06);
        std::vector<bool> fixedDim ((size_t) nDim, false);
        for (auto& kv : J.fixed) for (int d = 0; d < kD; ++d) if (kv.first == gDims[(size_t) d].id) fixedDim[(size_t) d] = true;
        double cur; { double o; cur = evalU (J, best, o).total; }
        for (int sw = 0; sw < sweeps; ++sw)
        {
            std::vector<std::vector<double>> cand; std::vector<int> cdim, csgn;
            for (int d = 0; d < nDim; ++d)
            {
                if (fixedDim[(size_t) d] || step[(size_t) d] < 0.003) continue;
                for (int sgn : { -1, 1 })
                {
                    auto c = best; c[(size_t) d] = std::clamp (c[(size_t) d] + sgn * step[(size_t) d], 0.0, 1.0);
                    if (c[(size_t) d] == best[(size_t) d]) continue;
                    cand.push_back (c); cdim.push_back (d); csgn.push_back (sgn);
                }
            }
            if (cand.empty()) break;
            std::vector<double> sc (cand.size());
            std::atomic<int> next { 0 };
            std::vector<std::thread> th;
            for (unsigned t = 0; t < std::min<unsigned> (nth, (unsigned) cand.size()); ++t)
                th.emplace_back ([&] { for (int i; (i = next++) < (int) cand.size(); ) { double o; sc[(size_t) i] = evalU (J, cand[(size_t) i], o).total; } });
            for (auto& t : th) t.join();
            //  per control, its better direction if it improves
            std::vector<int> bestOf ((size_t) nDim, -1);
            for (size_t i = 0; i < cand.size(); ++i)
                if (sc[i] < cur && (bestOf[(size_t) cdim[i]] < 0 || sc[i] < sc[(size_t) bestOf[(size_t) cdim[i]]])) bestOf[(size_t) cdim[i]] = (int) i;
            int bi = -1; for (size_t i = 0; i < cand.size(); ++i) if (sc[i] < cur && (bi < 0 || sc[i] < sc[(size_t) bi])) bi = (int) i;
            if (bi < 0) { for (auto& s : step) s *= 0.5; std::printf ("polish %2d  %.3f  (no move; steps halved)\n", sw, cur); continue; }
            auto comb = best;
            for (int d = 0; d < nDim; ++d) if (bestOf[(size_t) d] >= 0) comb[(size_t) d] = cand[(size_t) bestOf[(size_t) d]][(size_t) d];
            double cs; { double o; cs = evalU (J, comb, o).total; }
            if (cs < sc[(size_t) bi]) { best = comb; cur = cs; } else { best = cand[(size_t) bi]; cur = sc[(size_t) bi]; }
            for (int d = 0; d < nDim; ++d) if (bestOf[(size_t) d] < 0) step[(size_t) d] *= 0.5;
            std::printf ("polish %2d  %.3f\n", sw, cur); std::fflush (stdout);
        }
    }

    double off = 0; std::vector<std::vector<float>> ren;
    const Score S = evalU (J, best, off, &ren);
    std::printf ("\nBEST total %.3f  band %.2f dB  late %.2f dB  early %.2f dB  low end %.0f cents  fine %.2f dB  tilt %.2f dB  trans %.2f dB  low %.2f dB  loud %.2f dB  hit levels %.2f dB  level offset %+.1f dB\n",
                 S.total, S.band, S.late, S.early, S.cents, S.fine, S.tilt, S.trans, S.low, S.loud, S.level, off);
    const Params P = paramsFor (J, best);
    const auto vels = velsFor (J, best);
    std::printf ("params:");
    for (int d = 0; d < kD; ++d) std::printf (" %s=%.4g", gDims[(size_t) d].id.c_str(), getById (P, gDims[(size_t) d].id.c_str()));
    std::printf (" level=%.2f\nvels:", P.level + off);
    for (float v : vels) std::printf (" %d", (int) std::lround (v * 127));
    std::printf ("\n");
    for (size_t h = 0; h < ren.size(); ++h)
    {
        const auto R = features (ren[h], 0);
        std::printf ("hit %zu  low end rec %.0f %.0f %.0f %.0f %.0f st %.0f %.0f %.0f %.0f %.0f Hz  beater/body rec %.0f %.0f %.0f st %.0f %.0f %.0f  peak rec %+.1f st %+.1f  crest rec %.1f st %.1f  rms50 rec %+.1f st %+.1f\n", h,
                     J.rec[h].cent[0], J.rec[h].cent[1], J.rec[h].cent[2], J.rec[h].cent[3], J.rec[h].cent[4], R.cent[0], R.cent[1], R.cent[2], R.cent[3], R.cent[4],
                     J.rec[h].tilt[0], J.rec[h].tilt[1], J.rec[h].tilt[2], R.tilt[0], R.tilt[1], R.tilt[2], J.rec[h].peak, R.peak + off, J.rec[h].crest, R.crest, J.rec[h].rms50, R.rms50 + off);
    }
    {
        //  the loudest hits, the hit itself: top (>1 kHz) and middle (300-1000 Hz) over time, re each hit's own top; tonal lines
        std::vector<size_t> ord (ren.size());
        for (size_t h = 0; h < ord.size(); ++h) ord[h] = h;
        std::sort (ord.begin(), ord.end(), [&] (size_t a, size_t b) { return J.rec[a].peak > J.rec[b].peak; });
        std::printf ("\nloudest hits, ms:       ");
        for (int w = 0; w < kLoudBins; ++w) std::printf ("%5.0f", kLoudEdges[w]);
        std::printf ("\n");
        for (size_t q = 0; q < std::min<size_t> (3, ord.size()); ++q)
        {
            const auto R = features (ren[ord[q]], 0); const auto& A = J.rec[ord[q]];
            const double top = *std::max_element (A.hfEnv.begin(), A.hfEnv.end());
            std::printf ("hit %zu >1k   rec       ", ord[q]); for (int w = 0; w < kLoudBins; ++w) std::printf ("%5.0f", A.hfEnv[(size_t) w] - top); std::printf ("\n");
            std::printf ("        >1k   ks        "); for (int w = 0; w < kLoudBins; ++w) std::printf ("%5.0f", R.hfEnv[(size_t) w] + off - top); std::printf ("\n");
            std::printf ("     300-1k   rec       "); for (int w = 0; w < kLoudBins; ++w) std::printf ("%5.0f", A.midEnv[(size_t) w] - top); std::printf ("\n");
            std::printf ("     300-1k   ks        "); for (int w = 0; w < kLoudBins; ++w) std::printf ("%5.0f", R.midEnv[(size_t) w] + off - top); std::printf ("\n");
            std::printf ("        tonal lines rec %.1f dB  ks %.1f dB\n", A.tonal, R.tonal);
        }
    }
    {
        //  where the band spectrogram misses: recorded minus Snare Tactics (after the offset), per third
        //  octave, mean over all hits, in three time windows; cells under the floor are left out
        std::vector<Feat> RF; for (auto& r : ren) RF.push_back (features (r, 0));
        const auto edges = bandEdges(); const int nb = (int) edges.size() - 1;
        double top = -1e9; for (const auto& fz : J.rec) for (double v : fz.bands) top = std::max (top, v);
        const int win[5] = { 0, 3, 15, 60, kFrames };
        std::printf ("\nband residual, rec - ks (dB):      0-30 ms  30-150 ms  150-600 ms  600 ms-end\n");
        for (int b = 0; b < nb; b += 1)
        {
            std::printf ("  %6.0f Hz", edges[(size_t) b]);
            for (int w = 0; w < 4; ++w)
            {
                double acc = 0; int n = 0;
                for (size_t h = 0; h < J.rec.size(); ++h)
                    for (int fr = win[w]; fr < win[w + 1]; ++fr)
                    {
                        const double a = J.rec[h].bands[(size_t) (fr * nb + b)], c = RF[h].bands[(size_t) (fr * nb + b)] + off;
                        if (a < top - 70 && c < top - 70) continue;
                        acc += std::max (top - 70, a) - std::max (top - 70, c); ++n;
                    }
                std::printf ("   %+6.1f", n ? acc / n : 0.0);
            }
            std::printf ("\n");
        }
    }
    std::vector<float> ab;
    const float g = (float) std::pow (10.0, off / 20.0);
    for (size_t h = 0; h < ren.size(); ++h)
    {
        std::vector<float> a ((size_t) (1.0 * kSr), 0.0f), b ((size_t) (1.0 * kSr), 0.0f);
        for (size_t i = 0; i < recHits[h].size() && i < a.size(); ++i) a[i] = recHits[h][i];
        for (size_t i = 0; i < ren[h].size() && i < b.size(); ++i) b[i] = ren[h][i] * g;
        ab.insert (ab.end(), a.begin(), a.end()); ab.insert (ab.end(), b.begin(), b.end());
    }
    writeWav (outDir + "/ab.wav", ab);
    std::ofstream pf (outDir + "/params.txt");
    for (int d = 0; d < kD; ++d) pf << gDims[(size_t) d].id << "=" << getById (P, gDims[(size_t) d].id.c_str()) << "\n";
    for (size_t h = 0; h < vels.size(); ++h) pf << "vel" << h << "=" << vels[h] << "\n";
    pf << "level=" << P.level + off << "\nscore=" << S.total << "\n";
    return 0;
}
