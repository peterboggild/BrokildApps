// SNARE TACTICS — fit the engine to a recorded snare (after ATom's atfit).
//
// The recording is one file with single hits from soft to hard at a fixed
// spacing. For every hit the fitter renders Snare Tactics' own engine and
// compares, after lining up the onsets:
//   - a band spectrogram (third octaves, 40 Hz-16 kHz, 10 ms frames, 1 s),
//   - the head's ring at fine resolution (120-620 ms, 100-2000 Hz),
//   - the early ring (10-110 ms, 100-3000 Hz),
//   - the note's track (cents) at 10, 50, 100, 200 ms,
//   - the first 40 ms in 1 ms steps, three bands (<300 Hz, 1.5-5 kHz, >5 kHz):
//     on the recording the wires swell in late on soft hits and the stick
//     cracks at once on hard ones,
//   - the brightness of the first 10 ms (5-16 kHz against 1-5 kHz),
//   - the (1,1) mode against the note in three windows.
// One level offset for the whole file is taken out (LEVEL sets it). The hits'
// velocities are not known, so they are fitted too (kept in rising order).
//
//   stfit <snare.wav> <first onset s> <spacing s> <hits> <out dir> [gens] [seed] [id=v ...]
//
// Env: STFIT_START=<params.txt> starts from an earlier fit.
// The recording is measured, never shipped.

#include "../engine/st_engine.h"
#include "../engine/st_presets.h"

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

using namespace st;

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

double gNoteLo = 160, gNoteHi = 240;     // where the note is looked for (set from the recording)
constexpr int kFineBins = 40;             // 1 ms each
int kFrames = 150;                        // 10 ms each: 1.5 s (STFIT_FRAMES; 100 = rounds 1-7)
int kHop = 441;
constexpr int kWin = 1024;
std::vector<double> bandEdges()
{
    std::vector<double> e; for (double f = 40; f < 17000; f *= std::pow (2.0, 1.0 / 3.0)) e.push_back (f); return e;
}
size_t NF() { return 1 << 16; }
double binHz() { return kSr / (double) NF(); }

struct Feat
{
    std::vector<double> bands, late, early, tail;
    double peak = 0, crest = 0;
    double tilt[4] {};      // high end (2-10 kHz) against the body (100-700 Hz), dB, in four windows
    double f0[4] {};
    std::vector<double> fine[3];
    double bright = 0;
    double ot[3] {};
};

Feat features (const std::vector<float>& x, size_t on)
{
    static const auto edges = bandEdges();
    const int nb = (int) edges.size() - 1;
    Feat F; F.bands.assign ((size_t) (kFrames * nb), -240.0);
    for (int fr = 0; fr < kFrames; ++fr)
    {
        const auto m = specDb (x, on + (size_t) fr * (size_t) kHop, kWin, kWin);
        for (int b = 0; b < nb; ++b)
        {
            double e = 0; const int lo = (int) std::ceil (edges[(size_t) b] * kWin / kSr), hi = std::max (lo + 1, (int) (edges[(size_t) b + 1] * kWin / kSr));
            for (int i = lo; i < hi && i < kWin / 2; ++i) e += std::pow (10.0, m[(size_t) i] / 10);
            F.bands[(size_t) (fr * nb + b)] = 10 * std::log10 (e + 1e-24);
        }
    }
    const size_t nf = NF();
    {
        const auto m = specDb (x, on + (size_t) (0.12 * kSr), (size_t) (0.5 * kSr), nf);
        for (size_t i = (size_t) (100.0 / binHz()); i < (size_t) (2000.0 / binHz()); ++i) F.late.push_back (m[i]);
    }
    {
        const auto m = specDb (x, on + (size_t) (0.01 * kSr), (size_t) (0.1 * kSr), nf);
        for (size_t i = (size_t) (100.0 / binHz()); i < (size_t) (3000.0 / binHz()); ++i) F.early.push_back (m[i]);
    }
    {
        //  the long ring: third octaves 100-3150 Hz in five 0.2 s windows, 0.45-1.45 s
        //  (the tones that outlast the wires; narrow lines, so judged by band, not by FFT bin)
        static const auto te = bandEdges();
        for (int w = 0; w < 5; ++w)
        {
            const auto m = specDb (x, on + (size_t) ((0.45 + 0.2 * w) * kSr), (size_t) (0.2 * kSr), 16384);
            for (size_t b = 0; b + 1 < te.size(); ++b)
            {
                if (te[b] < 100.0 || te[b + 1] > 3300.0) continue;
                double e = 0;
                for (size_t i = (size_t) std::ceil (te[b] * 16384 / kSr); i < (size_t) (te[b + 1] * 16384 / kSr); ++i) e += std::pow (10.0, m[i] / 10);
                F.tail.push_back (10 * std::log10 (e + 1e-24));
            }
        }
    }
    {
        //  the balance Peter hears: the high end against the body, 0-30, 30-150, 150-400, 400-900 ms
        const double ta[4] = { 0.0, 0.03, 0.15, 0.4 }, tb[4] = { 0.03, 0.15, 0.4, 0.9 };
        for (int w = 0; w < 4; ++w)
        {
            const auto m = specDb (x, on + (size_t) (ta[w] * kSr), (size_t) ((tb[w] - ta[w]) * kSr), 32768);
            double hi = 0, lo = 0;
            for (size_t i = 0; i < m.size(); ++i)
            {
                const double fq = (double) i * kSr / 32768.0, e = std::pow (10.0, m[i] / 10);
                if (fq >= 2000 && fq < 10000) hi += e; else if (fq >= 100 && fq < 700) lo += e;
            }
            F.tilt[w] = 10 * std::log10 ((hi + 1e-24) / (lo + 1e-24));
        }
    }
    {
        //  the transient: the peak of the first 10 ms, and how far it stands over the body (rms 3-50 ms)
        double pk = 0, e = 0; int n = 0;
        for (size_t i = on; i < on + (size_t) (0.01 * kSr) && i < x.size(); ++i) pk = std::max (pk, (double) std::abs (x[i]));
        for (size_t i = on + (size_t) (0.003 * kSr); i < on + (size_t) (0.05 * kSr) && i < x.size(); ++i) { e += (double) x[i] * x[i]; ++n; }
        F.peak = 20 * std::log10 (pk + 1e-12);
        F.crest = F.peak - 10 * std::log10 (e / std::max (1, n) + 1e-24);
    }
    {
        //  the first 40 ms in 1 ms steps, three bands
        Biquad lo1 = Biquad::make (300, 0), lo2 = lo1;
        Biquad mh1 = Biquad::make (1500, 1), mh2 = mh1, ml1 = Biquad::make (5000, 0), ml2 = ml1;
        Biquad hh1 = Biquad::make (5000, 1), hh2 = hh1;
        const size_t pre = std::min<size_t> (on, 96);
        auto run = [&] (double v, double& a, double& b, double& c)
        {
            a = lo2.tick (lo1.tick (v));
            b = ml2.tick (ml1.tick (mh2.tick (mh1.tick (v))));
            c = hh2.tick (hh1.tick (v));
        };
        double a, b, c;
        for (size_t i = on - pre; i < on; ++i) run (x[i], a, b, c);
        const int N = (int) std::lround (0.001 * kSr);
        for (int k = 0; k < kFineBins; ++k)
        {
            double e[3] {};
            for (int i = 0; i < N; ++i)
            {
                const size_t s = on + (size_t) (k * N + i);
                run (s < x.size() ? x[s] : 0.0, a, b, c);
                e[0] += a * a; e[1] += b * b; e[2] += c * c;
            }
            for (int q = 0; q < 3; ++q) F.fine[q].push_back (10 * std::log10 (e[q] / N + 1e-24));
        }
    }
    {
        const auto m = specDb (x, on, (size_t) (0.01 * kSr), 4096);
        double hi = 0, mid = 0;
        for (size_t i = 0; i < m.size(); ++i)
        {
            const double f = (double) i * kSr / 4096.0, e = std::pow (10.0, m[i] / 10);
            if (f >= 5000 && f < 16000) hi += e; else if (f >= 1000 && f < 5000) mid += e;
        }
        F.bright = 10 * std::log10 ((hi + 1e-24) / (mid + 1e-24));
    }
    {
        const double wa[3] = { 0.03, 0.10, 0.25 }, wb[3] = { 0.10, 0.25, 0.55 };
        const size_t NO = 1 << 15;
        for (int k = 0; k < 3; ++k)
        {
            const auto q = specDb (x, on + (size_t) (wa[k] * kSr), (size_t) ((wb[k] - wa[k]) * kSr), NO);
            auto bin = [&] (double f) { return (size_t) (f * (double) NO / kSr); };
            size_t i0 = bin (gNoteLo); double v0 = -1e9;
            for (size_t i = bin (gNoteLo); i < bin (gNoteHi); ++i) if (q[i] > v0) { v0 = q[i]; i0 = i; }
            const double fn = (double) i0 * kSr / (double) NO;
            double v1 = -1e9;
            for (size_t i = bin (fn * 1.45); i < bin (fn * 1.75); ++i) v1 = std::max (v1, q[i]);
            F.ot[k] = std::clamp (v1 - v0, -45.0, 30.0);
        }
    }
    const double ts[4] = { 0.01, 0.05, 0.1, 0.2 };
    for (int k = 0; k < 4; ++k)
    {
        const auto m = specDb (x, on + (size_t) (ts[k] * kSr), (size_t) (0.08 * kSr), nf);
        size_t bi = 0; double bv = -1e9;
        for (size_t i = (size_t) (gNoteLo / binHz()); i < (size_t) (gNoteHi / binHz()); ++i) if (m[i] > bv) { bv = m[i]; bi = i; }
        const double a = m[bi - 1], b = m[bi], c = m[bi + 1], d = 0.5 * (a - c) / (a - 2 * b + c);
        F.f0[k] = ((double) bi + d) * binHz();
    }
    return F;
}

struct Score { double total = 0, band = 0, late = 0, early = 0, cents = 0, fine = 0, bright = 0, ottime = 0, tail = 0, trans = 0, tilt = 0; };

//  weights; STFIT_W_<name>=v overrides
//  STFIT_HITFLOOR=d: each hit's band cells floored d dB under that hit's own loudest cell (and 6 dB over the
//  recording's own hiss), so the soft hits' tails count; 0 = one floor 70 dB under the loudest hit (rounds 1-3)
double gHitFloor = 0.0;
std::vector<double> gNoiseBand;       // the recording's hiss per band (from a silent second)
double wLate = 0.5, wEarly = 0.5, wCents = 0.03, wFine = 0.3, wBright = 0.15, wOt = 0.15, wTail = 0.5, wTrans = 0.3, wTilt = 0.5;
std::vector<double> gNoiseTail;      // the recording's hiss in the long-ring window

Score compare (const std::vector<Feat>& rec, const std::vector<Feat>& ren, double& offsetOut)
{
    double top = -1e9; for (const auto& f : rec) for (double v : f.bands) top = std::max (top, v);
    const double floorB = top - 70.0;
    std::vector<double> hitTop;
    for (const auto& fz : rec) hitTop.push_back (*std::max_element (fz.bands.begin(), fz.bands.end()));
    std::vector<double> d;
    for (size_t h = 0; h < rec.size(); ++h)
        for (size_t i = 0; i < rec[h].bands.size(); ++i)
            if (rec[h].bands[i] > top - 40.0) d.push_back (rec[h].bands[i] - ren[h].bands[i]);
    std::nth_element (d.begin(), d.begin() + (long) d.size() / 2, d.end());
    const double off = d.empty() ? 0.0 : d[d.size() / 2];
    offsetOut = off;

    Score S; double nB = 0, nL = 0, nE = 0, nC = 0, nT = 0;
    for (size_t h = 0; h < rec.size(); ++h)
    {
        for (size_t i = 0; i < rec[h].bands.size(); ++i)
        {
            double fl = floorB;
            if (gHitFloor > 0.0)
            {
                const int nbands = (int) bandEdges().size() - 1;
                fl = std::max (hitTop[h] - gHitFloor, gNoiseBand.empty() ? -240.0 : gNoiseBand[i % (size_t) nbands] + 6.0);
            }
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
        {
            for (size_t i = 0; i < rec[h].tail.size(); ++i)
            {
                const double fl = std::max (hitTop[h] - 70.0, gNoiseTail.empty() ? -240.0 : gNoiseTail[i] + 3.0);
                S.tail += std::abs (std::max (fl, rec[h].tail[i]) - std::max (fl, ren[h].tail[i] + off)); nT += 1;
            }
        }
        { double a = 0; for (int w = 0; w < 4; ++w) a += std::abs (rec[h].tilt[w] - ren[h].tilt[w]); S.tilt += a / 4; }
        S.trans += 0.5 * (std::abs (rec[h].peak - (ren[h].peak + off)) + std::abs (rec[h].crest - ren[h].crest));
        for (int k = 0; k < 4; ++k) { S.cents += std::abs (1200 * std::log2 (ren[h].f0[k] / rec[h].f0[k])); nC += 1; }
        {
            double acc = 0;
            for (int q = 0; q < 3; ++q)
            {
                const double tp = *std::max_element (rec[h].fine[q].begin(), rec[h].fine[q].end());
                for (int b = 0; b < kFineBins; ++b)
                    acc += std::abs (std::max (tp - 45, rec[h].fine[q][(size_t) b]) - std::max (tp - 45, ren[h].fine[q][(size_t) b] + off));
            }
            S.fine += acc / (3 * kFineBins);
        }
        S.bright += std::abs (rec[h].bright - ren[h].bright);
        { double acc = 0; for (int k = 0; k < 3; ++k) acc += std::abs (rec[h].ot[k] - ren[h].ot[k]); S.ottime += acc / 3; }
    }
    const double H = (double) rec.size();
    S.band /= nB; S.late /= nL; S.early /= nE; S.cents /= nC; S.fine /= H; S.bright /= H; S.ottime /= H;
    S.tail /= std::max (1.0, nT); S.trans /= H; S.tilt /= H;
    S.total = S.band + wLate * S.late + wEarly * S.early + wCents * std::min (S.cents, 600.0)
            + wFine * S.fine + wBright * S.bright + wOt * S.ottime + wTail * S.tail + wTrans * S.trans + wTilt * S.tilt;
    return S;
}

struct Dim { std::string id; float lo, hi; bool log; };
std::vector<Dim> gDims =
{
    { "tune", 150.f, 260.f, true }, { "drop", 0.f, 12.f, false }, { "bend", 2.f, 100.f, true },
    { "decay", 80.f, 1500.f, true }, { "skin", 0.f, 1.f, false }, { "ring", 0.f, 1.f, false },
    { "body", 0.2f, 1.f, false }, { "wires", 0.f, 1.f, false }, { "sizzle", 60.f, 1500.f, true },
    { "tension", 0.f, 1.f, false }, { "air", 0.f, 1.f, false }, { "strike", 0.f, 0.69f, false },
    { "stick", 0.f, 1.f, false }, { "velo", 0.2f, 1.f, false }, { "attack", -1.f, 1.f, false },
    { "sustain", -1.f, 1.f, false }, { "room", 0.f, 0.5f, false }, { "comp", 0.f, 0.8f, false },
    { "speed", 0.f, 1.f, false },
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

struct Job
{
    std::vector<Feat> rec;
    std::map<std::string, float> fixed;
    std::vector<float> fixedVels;      // STFIT_VELS: velocities given, not fitted
};

Params paramsFor (const Job& J, const std::vector<double>& u)
{
    Params p = presetParams (0);
    p.keys = (float) KEYS_FIXED; p.level = -12.0f; p.wave = 0.0f; p.clap = 0.0f;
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
        Engine::renderHit (p, kSr, ART_SNARE, vels[(size_t) h], x, n);
        const size_t on = onsetOf (x, 0, (size_t) (0.05 * kSr));
        ren.push_back (features (x, on));
        if (keep) keep->push_back (std::vector<float> (x.begin() + (long) on, x.end()));
    }
    return compare (J.rec, ren, off);
}
} // namespace

int main (int argc, char** argv)
{
    if (argc < 6) { std::printf ("stfit <wav> <first s> <spacing s> <hits> <outdir> [gens] [seed] [id=v ...]\n"); return 2; }
    auto envW = [] (const char* n, double& w) { if (const char* s = std::getenv (n)) w = std::atof (s); };
    envW ("STFIT_W_LATE", wLate); envW ("STFIT_W_EARLY", wEarly); envW ("STFIT_W_CENTS", wCents);
    envW ("STFIT_W_FINE", wFine); envW ("STFIT_W_BRIGHT", wBright); envW ("STFIT_W_OT", wOt);
    envW ("STFIT_W_TAIL", wTail); envW ("STFIT_W_TRANS", wTrans); envW ("STFIT_W_TILT", wTilt);
    if (const char* fr = std::getenv ("STFIT_FRAMES")) kFrames = std::max (100, std::atoi (fr));
    if (const char* ex = std::getenv ("STFIT_DIMS"))      // extra dimensions: id:lo:hi:log,...
    {
        std::string s = ex; size_t a = 0;
        while (a < s.size())
        {
            size_t b = s.find (',', a); if (b == std::string::npos) b = s.size();
            const std::string t = s.substr (a, b - a); a = b + 1;
            char id[64]; float lo, hi; int lg = 0;
            if (std::sscanf (t.c_str(), "%63[^:]:%f:%f:%d", id, &lo, &hi, &lg) >= 3) gDims.push_back ({ id, lo, hi, lg != 0 });
        }
    }
    kD = (int) gDims.size();

    int sr = 0; const auto x = readWav (argv[1], sr);
    kSr = sr; kHop = (int) std::lround (0.01 * kSr);
    const double first = std::atof (argv[2]), spacing = std::atof (argv[3]);
    if (const char* e = std::getenv ("STFIT_HITFLOOR")) gHitFloor = std::atof (e);
    if (const char* e = std::getenv ("STFIT_CLICKLP")) Engine::contactLpK = std::atof (e);     // the contact click's low-pass constant (8000)
    {
        //  the hiss: a second of the recording before the first hit
        const auto nfz = features (x, (size_t) std::max (0.0, (first - 1.6) * sr));
        const int nb = (int) bandEdges().size() - 1;
        gNoiseBand.assign ((size_t) nb, 0.0);
        for (int b = 0; b < nb; ++b)
        {
            double e = 0; for (int fr = 0; fr < kFrames; ++fr) e += std::pow (10.0, nfz.bands[(size_t) (fr * nb + b)] / 10);
            gNoiseBand[(size_t) b] = 10 * std::log10 (e / kFrames + 1e-24);
        }
        gNoiseTail = nfz.tail;
    }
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
    if (const char* vs = std::getenv ("STFIT_VELS"))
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
    {
        const auto m = specDb (x, ons[(size_t) gHits / 2] + (size_t) (0.02 * kSr), (size_t) (0.1 * kSr), NF());
        size_t bi = 0; double bv = -1e9;
        for (size_t i = (size_t) (120.0 / binHz()); i < (size_t) (300.0 / binHz()); ++i) if (m[i] > bv) { bv = m[i]; bi = i; }
        const double fn = (double) bi * binHz();
        gNoteLo = fn * 0.82; gNoteHi = fn * 1.18;
        std::printf ("note %.1f Hz (searched %.0f-%.0f Hz), sample rate %d\n", fn, gNoteLo, gNoteHi, sr);
    }
    for (int h = 0; h < gHits; ++h)
    {
        const size_t on = ons[(size_t) h];
        J.rec.push_back (features (x, on));
        recHits.emplace_back (x.begin() + (long) on, x.begin() + (long) std::min (x.size(), on + (size_t) ((0.01 * kFrames + 0.2) * kSr)));
        const auto& F = J.rec.back();
        std::printf ("hit %d  onset %.4f s  f0 %.1f %.1f %.1f %.1f Hz  bright %+.1f  (1,1) %+.0f %+.0f %+.0f\n", h, on / kSr,
                     F.f0[0], F.f0[1], F.f0[2], F.f0[3], F.bright, F.ot[0], F.ot[1], F.ot[2]);
    }

    const int nDim = kD + (J.fixedVels.empty() ? gHits : 0);
    std::vector<double> mean ((size_t) nDim, 0.5);
    {
        Params s = presetParams (presetByName ("Studio Snare"));
        for (int d = 0; d < kD; ++d) mean[(size_t) d] = std::clamp (normDim (d, getById (s, gDims[(size_t) d].id.c_str())), 0.0, 1.0);
        mean[0] = std::clamp (normDim (0, (float) (0.5 * (gNoteLo + gNoteHi))), 0.0, 1.0);
        for (int h = 0; h < gHits && kD + h < nDim; ++h) mean[(size_t) (kD + h)] = (double) (h + 1) / gHits;
    }
    if (const char* st = std::getenv ("STFIT_START"))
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
    if (const char* e = std::getenv ("STFIT_SIGMA")) sigma = std::atof (e);
    if (const char* e = std::getenv ("STFIT_SIGMIN")) sigMin = std::atof (e);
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

    //  STFIT_POLISH=n: n sweeps of a coordinate search from the best found. Each sweep tries every control a step up
    //  and a step down (all at once, in parallel), takes the improving moves together if that is better still, else
    //  the best one; a control that helped in neither direction halves its step. The evolution strategy stalls near a
    //  good point (rounds 4 and 6 never left their start); this does not.
    if (const char* pe = std::getenv ("STFIT_POLISH"))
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
    std::printf ("\nBEST total %.3f  band %.2f dB  late %.2f dB  early %.2f dB  pitch %.0f cents  fine %.2f dB  bright %.2f dB  ottime %.2f dB  tail %.2f dB  trans %.2f dB  tilt %.2f dB  level offset %+.1f dB\n",
                 S.total, S.band, S.late, S.early, S.cents, S.fine, S.bright, S.ottime, S.tail, S.trans, S.tilt, off);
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
        std::printf ("hit %zu  bright rec %+.1f st %+.1f   (1,1) rec %+.0f %+.0f %+.0f  st %+.0f %+.0f %+.0f   f0 rec %.1f/%.1f st %.1f/%.1f\n", h,
                     J.rec[h].bright, R.bright, J.rec[h].ot[0], J.rec[h].ot[1], J.rec[h].ot[2], R.ot[0], R.ot[1], R.ot[2],
                     J.rec[h].f0[0], J.rec[h].f0[3], R.f0[0], R.f0[3]);
        std::printf ("        peak rec %+.1f st %+.1f dBFS  crest rec %.1f st %.1f dB  tilt rec %.0f %.0f %.0f %.0f st %.0f %.0f %.0f %.0f\n", J.rec[h].peak, R.peak + off, J.rec[h].crest, R.crest,
                     J.rec[h].tilt[0], J.rec[h].tilt[1], J.rec[h].tilt[2], J.rec[h].tilt[3], R.tilt[0], R.tilt[1], R.tilt[2], R.tilt[3]);
    }
    {
        //  where the band spectrogram misses: recorded minus Snare Tactics (after the offset), per third
        //  octave, mean over all hits, in three time windows; cells under the floor are left out
        std::vector<Feat> RF; for (auto& r : ren) RF.push_back (features (r, 0));
        const auto edges = bandEdges(); const int nb = (int) edges.size() - 1;
        double top = -1e9; for (const auto& fz : J.rec) for (double v : fz.bands) top = std::max (top, v);
        const int win[5] = { 0, 3, 15, 60, kFrames };
        std::printf ("\nband residual, rec - st (dB):      0-30 ms  30-150 ms  150-600 ms  600 ms-end\n");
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
        std::vector<float> a ((size_t) (1.7 * kSr), 0.0f), b ((size_t) (1.7 * kSr), 0.0f);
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
