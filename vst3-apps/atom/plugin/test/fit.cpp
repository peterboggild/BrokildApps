// ATOM — fit the engine to recorded toms (DRUMS-BUGLIST item 10, "Frededrums").
//
// The recordings are one stem per tom with single hits from soft to hard at
// known times. For each tom the fitter renders ATom's own engine for every
// hit and compares, after lining up the onsets:
//   - a band spectrogram (third octaves, 40 Hz-16 kHz, 10 ms frames, 1.5 s),
//   - the settled ring at fine resolution (150-1150 ms, 40-1200 Hz): pitch,
//     overtone ratios, the two heads' pair,
//   - the early ring (10-110 ms, 40-2400 Hz),
//   - the fundamental's track (cents) at 10, 50, 100, 200, 400 ms.
// One level offset per tom is taken out before comparing (LEVEL sets it).
// The search is a simple evolution strategy over the panel's own parameters.
//
//   atfit <tom.wav> <first onset s> <spacing s> <hits> <drum 0..5> <out dir> [gens] [seed] [fix id=v ...]
//
// The recordings are measured, never shipped.

#include "../engine/at_engine.h"
#include "../engine/at_presets.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <complex>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <random>
#include <string>
#include <thread>
#include <vector>

using namespace at;

namespace
{
constexpr double kSr = 48000.0;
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
                const size_t p = o + 8 + i * (size_t) ch * (size_t) (bits / 8);
                if (tag == 3 && bits == 32) { float v; std::memcpy (&v, &b[p], 4); x[i] = v; }
                else if (bits == 24) { int v = (int) ((uint8_t) b[p] | ((uint8_t) b[p + 1] << 8) | ((int8_t) b[p + 2] << 16)); x[i] = v / 8388608.0f; }
                else { int16_t v; std::memcpy (&v, &b[p], 2); x[i] = v / 32768.0f; }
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

//  magnitude spectrum in dB of x[s .. s+N) (Hann), zero-padded to NF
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

struct Feat
{
    std::vector<double> bands;   // frames x bands, dB
    std::vector<double> late, early;
    double f0[5] {};
    std::vector<double> fineHi, fineLo;   // round 3: above 1 kHz and below 300 Hz, 0.5 ms bins, first 15 ms (dB)
    double bright = 0;                    // round 3b: 5-20 kHz against 1-5 kHz, first 10 ms (dB)
    double ot[4] {};                      // round 3b: the (1,1) mode against the note, 50-150, 150-350, 350-700, 700-1300 ms (dB)
};

//  round 3 (DRUMS-BUGLIST 10d): the first 15 ms in fine time steps. Recorded hits swell in over
//  1-3.5 ms and their high band dies some 5 ms later; a 10 ms frame cannot see that.
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    static Biquad make (double fc, bool high)
    {
        Biquad q; const double w = 2 * PI * fc / kSr, c = std::cos (w), al = std::sin (w) / (2 * 0.7071), a0 = 1 + al;
        if (high) { q.b0 = (1 + c) / 2 / a0; q.b1 = -(1 + c) / a0; q.b2 = q.b0; }
        else      { q.b0 = (1 - c) / 2 / a0; q.b1 = (1 - c) / a0; q.b2 = q.b0; }
        q.a1 = -2 * c / a0; q.a2 = (1 - al) / a0; return q;
    }
    double tick (double x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
};
constexpr int kFineBins = 30, kFineN = 24;

constexpr int kFrames = 150, kHop = 480, kWin = 1024;
std::vector<double> bandEdges()
{
    std::vector<double> e; for (double f = 40; f < 17000; f *= std::pow (2.0, 1.0 / 3.0)) e.push_back (f); return e;
}

Feat features (const std::vector<float>& x, size_t on)
{
    static const auto edges = bandEdges();
    const int nb = (int) edges.size() - 1;
    Feat F; F.bands.assign ((size_t) (kFrames * nb), -240.0);
    for (int fr = 0; fr < kFrames; ++fr)
    {
        const auto m = specDb (x, on + (size_t) fr * kHop, kWin, kWin);
        for (int b = 0; b < nb; ++b)
        {
            double e = 0; const int lo = (int) std::ceil (edges[(size_t) b] * kWin / kSr), hi = std::max (lo + 1, (int) (edges[(size_t) b + 1] * kWin / kSr));
            for (int i = lo; i < hi && i < kWin / 2; ++i) e += std::pow (10.0, m[(size_t) i] / 10);
            F.bands[(size_t) (fr * nb + b)] = 10 * std::log10 (e + 1e-24);
        }
    }
    const size_t NF = 1 << 16;
    {
        const auto m = specDb (x, on + (size_t) (0.15 * kSr), (size_t) kSr, NF);
        for (size_t i = (size_t) (40.0 * NF / kSr); i < (size_t) (1200.0 * NF / kSr); ++i) F.late.push_back (m[i]);
    }
    {
        const auto m = specDb (x, on + (size_t) (0.01 * kSr), (size_t) (0.1 * kSr), NF);
        for (size_t i = (size_t) (40.0 * NF / kSr); i < (size_t) (2400.0 * NF / kSr); ++i) F.early.push_back (m[i]);
    }
    {
        Biquad h1 = Biquad::make (1000, true), h2 = h1, l1 = Biquad::make (300, false), l2 = l1;
        const size_t pre = std::min<size_t> (on, 96);
        for (size_t i = on - pre; i < on; ++i) { h2.tick (h1.tick (x[i])); l2.tick (l1.tick (x[i])); }
        for (int b = 0; b < kFineBins; ++b)
        {
            double eh = 0, el = 0;
            for (int i = 0; i < kFineN; ++i)
            {
                const size_t k = on + (size_t) (b * kFineN + i);
                const double v = k < x.size() ? x[k] : 0.0;
                const double hv = h2.tick (h1.tick (v)), lv = l2.tick (l1.tick (v));
                eh += hv * hv; el += lv * lv;
            }
            F.fineHi.push_back (10 * std::log10 (eh / kFineN + 1e-24));
            F.fineLo.push_back (10 * std::log10 (el / kFineN + 1e-24));
        }
    }
    {
        //  round 3b (DRUMS-BUGLIST 10e): the hit noise's brightness, recorded hits brighten with the hit
        const auto m = specDb (x, on, 480, 4096);
        double hi = 0, mid = 0;
        for (size_t i = 0; i < m.size(); ++i)
        {
            const double f = (double) i * kSr / 4096.0, e = std::pow (10.0, m[i] / 10);
            if (f >= 5000 && f < 20000) hi += e; else if (f >= 1000 && f < 5000) mid += e;
        }
        F.bright = 10 * std::log10 ((hi + 1e-24) / (mid + 1e-24));
        //  round 3b (10f): the (1,1) mode against the note over time; on the recorded toms it outlasts the note
        const double wa[4] = { 0.05, 0.15, 0.35, 0.7 }, wb[4] = { 0.15, 0.35, 0.7, 1.3 };
        const size_t NO = 1 << 15;
        for (int k = 0; k < 4; ++k)
        {
            const auto q = specDb (x, on + (size_t) (wa[k] * kSr), (size_t) ((wb[k] - wa[k]) * kSr), NO);
            auto bin = [&] (double f) { return (size_t) (f * (double) NO / kSr); };
            size_t i0 = bin (40); double v0 = -1e9;
            for (size_t i = bin (40); i < bin (420); ++i) if (q[i] > v0) { v0 = q[i]; i0 = i; }
            const double fn = (double) i0 * kSr / (double) NO;
            double v1 = -1e9;
            for (size_t i = bin (fn * 1.45); i < bin (fn * 1.85); ++i) v1 = std::max (v1, q[i]);
            F.ot[k] = std::max (-45.0, v1 - v0);
        }
    }
    const double ts[5] = { 0.01, 0.05, 0.1, 0.2, 0.4 };
    for (int k = 0; k < 5; ++k)
    {
        const auto m = specDb (x, on + (size_t) (ts[k] * kSr), (size_t) (0.1 * kSr), NF);
        size_t bi = 0; double bv = -1e9;
        for (size_t i = (size_t) (40.0 * NF / kSr); i < (size_t) (420.0 * NF / kSr); ++i) if (m[i] > bv) { bv = m[i]; bi = i; }
        //  parabolic peak interpolation
        const double a = m[bi - 1], b = m[bi], c = m[bi + 1], d = 0.5 * (a - c) / (a - 2 * b + c);
        F.f0[k] = ((double) bi + d) * kSr / (double) NF;
    }
    return F;
}

double kPeakW = 0.15, kAttackW = 0.15;     // ATFIT_ROUND1=1 sets both to 0: the first round's distance
double kFineW = 0.2;                        // ATFIT_ROUND2=1 sets it to 0: the second round's distance
double kBrightW = 0.15, kOtW = 0.15;        // ATFIT_ROUND3=1 sets both to 0: round 3's first distance

struct Score { double total = 0, band = 0, late = 0, early = 0, cents = 0, peaks = 0, attack = 0, fine = 0, bright = 0, ottime = 0; };

//  round 2 (DRUMS-BUGLIST 10a/10b): the average over thousands of cells hid two things, so they get
//  terms of their own. PEAKS: the four strongest overtone peaks of the recorded ring (above 1.2 x the
//  fundamental, within 45 dB), each against the fundamental, recorded vs ATom at the same frequency.
//  ATTACK: the energy between 1 and 4 kHz against 40-250 Hz in the first 0, 10, 20 and 50 ms.
constexpr size_t kNF = 1 << 16;
double lateHz (size_t i) { return (double) (i + (size_t) (40.0 * kNF / kSr)) * kSr / (double) kNF; }
double lateMax (const std::vector<double>& L, double f0, double f1)
{
    double m = -1e9;
    for (size_t i = 0; i < L.size(); ++i) { const double f = lateHz (i); if (f >= f0 && f <= f1) m = std::max (m, L[i]); }
    return m;
}
double bandSum (const std::vector<double>& B, int frame, double lo, double hi)
{
    static const auto edges = bandEdges();
    const int nb = (int) edges.size() - 1;
    double e = 0;
    for (int b = 0; b < nb; ++b) if (edges[(size_t) b] >= lo * 0.99 && edges[(size_t) b + 1] <= hi * 1.27) e += std::pow (10.0, B[(size_t) (frame * nb + b)] / 10);
    return 10 * std::log10 (e + 1e-24);
}

//  compare: the render gets one level offset per tom (computed over all hits)
Score compare (const std::vector<Feat>& rec, const std::vector<Feat>& ren, double& offsetOut)
{
    //  the floor: 70 dB under the loudest band of the loudest hit (the recordings hiss there)
    double top = -1e9; for (const auto& f : rec) for (double v : f.bands) top = std::max (top, v);
    const double floorB = top - 70.0;
    //  level offset: median of (rec - ren) over loud cells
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
        for (size_t i = 0; i < rec[h].bands.size(); ++i)
        {
            const double a = std::max (floorB, rec[h].bands[i]), b = std::max (floorB, ren[h].bands[i] + off);
            S.band += std::abs (a - b); nB += 1;
        }
        //  fine spectra: relative to each hit's own top, floor 45 dB down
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
        for (int k = 0; k < 5; ++k) { S.cents += std::abs (1200 * std::log2 (ren[h].f0[k] / rec[h].f0[k])); nC += 1; }
        {
            const auto& A = rec[h].late; const auto& Bq = ren[h].late;
            const double f0 = rec[h].f0[4];
            const double fa = lateMax (A, f0 * 0.97, f0 * 1.03), fb = lateMax (Bq, f0 * 0.97, f0 * 1.03);
            std::vector<std::pair<double, size_t>> pk;
            for (size_t i = 2; i + 2 < A.size(); ++i)
                if (lateHz (i) > 1.2 * f0 && A[i] > fa - 45.0 && A[i] >= A[i - 1] && A[i] >= A[i + 1] && A[i] >= A[i - 2] && A[i] >= A[i + 2])
                    pk.push_back ({ A[i], i });
            std::sort (pk.begin(), pk.end(), [] (auto& x, auto& y) { return x.first > y.first; });
            double acc = 0; int n = 0;
            for (size_t q = 0; q < pk.size() && q < 4; ++q)
            {
                const double f = lateHz (pk[q].second);
                //  +-6 %: the LEVEL of the overtone is judged here, not its exact place. ATom puts the (1,1)
                //  at 1.546 x the note; recorded toms at 1.56-1.63. A narrow window made the fit retune
                //  the whole drum to line the peaks up (TOM 2 went 30 cents sharp).
                const double ra = pk[q].first - fa, rb = std::max (lateMax (Bq, f * 0.94, f * 1.06), fb - 60.0) - fb;
                acc += std::abs (ra - rb); ++n;
            }
            if (n) { S.peaks += acc / n; }
            double aa = 0;
            for (int fr : { 0, 1, 2, 5 })
                aa += std::abs ((bandSum (rec[h].bands, fr, 1000, 4000) - bandSum (rec[h].bands, fr, 40, 250))
                              - (bandSum (ren[h].bands, fr, 1000, 4000) - bandSum (ren[h].bands, fr, 40, 250)));
            S.attack += aa / 4;
        }
        {
            //  FINE: the first 15 ms, the high band and the low band each against the recording, in
            //  dB after the tom's level offset, floored 50 dB under the recording's loudest bin
            double topH = -1e9, topL = -1e9, acc = 0;
            for (int b = 0; b < kFineBins; ++b) { topH = std::max (topH, rec[h].fineHi[(size_t) b]); topL = std::max (topL, rec[h].fineLo[(size_t) b]); }
            for (int b = 0; b < kFineBins; ++b)
            {
                acc += std::abs (std::max (topH - 50, rec[h].fineHi[(size_t) b]) - std::max (topH - 50, ren[h].fineHi[(size_t) b] + off));
                acc += std::abs (std::max (topL - 50, rec[h].fineLo[(size_t) b]) - std::max (topL - 50, ren[h].fineLo[(size_t) b] + off));
            }
            S.fine += acc / (2 * kFineBins);
        }
        S.bright += std::abs (rec[h].bright - (ren[h].bright));
        {
            double acc = 0; for (int k = 0; k < 4; ++k) acc += std::abs (rec[h].ot[k] - ren[h].ot[k]);
            S.ottime += acc / 4;
        }
    }
    S.band /= nB; S.late /= nL; S.early /= nE; S.cents /= nC;
    S.peaks /= (double) rec.size(); S.attack /= (double) rec.size(); S.fine /= (double) rec.size(); S.bright /= (double) rec.size(); S.ottime /= (double) rec.size();
    S.total = S.band + 0.5 * S.late + 0.5 * S.early + 0.04 * std::min (S.cents, 600.0) + kPeakW * S.peaks + kAttackW * S.attack + kFineW * S.fine + kBrightW * S.bright + kOtW * S.ottime;
    return S;
}

struct Dim { const char* id; float lo, hi; bool log; };
const Dim kDims[] =
{
    { "tune", 40.f, 420.f, true }, { "drop", 0.f, 12.f, false }, { "bend", 5.f, 400.f, true },
    { "decay", 150.f, 4000.f, true }, { "ring", 0.f, 1.f, false }, { "reso", -7.f, 7.f, false },
    { "bloom", 0.f, 1.f, false }, { "shell", 0.f, 1.f, false }, { "strike", 0.f, 0.69f, false },
    { "stick", 0.f, 1.f, false }, { "velo", 0.3f, 1.f, false }, { "attack", -1.f, 1.f, false },
    { "sustain", -1.f, 1.f, false }, { "room", 0.f, 0.6f, false }, { "comp", 0.f, 0.8f, false },
    { "speed", 0.f, 1.f, false }, { "body", 0.3f, 1.f, false }, { "tension", 0.f, 12.f, false },
    { "overtone", 0.f, 1.f, false }, { "highs", 0.f, 1.f, false },
    { "contact", 0.f, 8.f, false }, { "split", 0.f, 100.f, false }, { "ottune", -100.f, 150.f, false }, { "otbend", 0.f, 1.f, false },
};
constexpr int kD = (int) (sizeof (kDims) / sizeof (kDims[0]));

float denorm (int d, double u)
{
    u = std::clamp (u, 0.0, 1.0); const Dim& D = kDims[d];
    return D.log ? (float) (D.lo * std::pow (D.hi / D.lo, u)) : (float) (D.lo + (D.hi - D.lo) * u);
}
double normOf (int d, float v)
{
    const Dim& D = kDims[d];
    return D.log ? std::log (v / D.lo) / std::log (D.hi / D.lo) : (v - D.lo) / (D.hi - D.lo);
}

struct Job
{
    std::vector<float> vels;
    int drum = 0;
    std::vector<Feat> rec;
    std::map<std::string, float> fixed;
    std::vector<bool> free;
};

Params paramsFor (const Job& J, const std::vector<double>& u)
{
    Params p = presetParams (0);
    p.keys = (float) KEYS_FIXED; p.tom = (float) J.drum; p.level = -10.0f;   // away from the soft ceiling; LEVEL is fitted as an offset
    for (int d = 0; d < kD; ++d) setById (p, kDims[d].id, denorm (d, u[(size_t) d]));
    for (auto& kv : J.fixed) setById (p, kv.first.c_str(), kv.second);
    return p;
}

std::vector<float> renderOne (const Params& p, int drum, float vel, int n)
{
    std::vector<float> out;
    Engine::renderHit (p, kSr, drum, ART_TOM, vel, out, n);
    return out;
}

Score evalU (const Job& J, const std::vector<double>& u, double& off, std::vector<std::vector<float>>* keep = nullptr)
{
    const Params p = paramsFor (J, u);
    std::vector<Feat> ren;
    const int n = (int) (1.75 * kSr);
    for (size_t h = 0; h < J.vels.size(); ++h)
    {
        auto x = renderOne (p, J.drum, J.vels[h], n);
        const size_t on = onsetOf (x, 0, (size_t) (0.05 * kSr));
        ren.push_back (features (x, on));
        if (keep) keep->push_back (std::vector<float> (x.begin() + (long) on, x.end()));
    }
    return compare (J.rec, ren, off);
}
} // namespace

int main (int argc, char** argv)
{
    if (argc < 7) { std::printf ("atfit <wav> <first s> <spacing s> <hits> <drum> <outdir> [gens] [seed] [id=v ...]\n"); return 2; }
    if (std::getenv ("ATFIT_ROUND1")) kPeakW = kAttackW = kFineW = kBrightW = kOtW = 0.0;
    if (std::getenv ("ATFIT_ROUND2")) kFineW = kBrightW = kOtW = 0.0;
    if (std::getenv ("ATFIT_ROUND3")) kBrightW = kOtW = 0.0;
    if (const char* k = std::getenv ("ATFIT_LPK")) Engine::contactLpK = std::atof (k);
    int sr = 0; const auto x = readWav (argv[1], sr);
    if (sr != 48000) { std::printf ("expects 48 kHz (got %d)\n", sr); return 2; }
    const double first = std::atof (argv[2]), spacing = std::atof (argv[3]);
    const int hits = std::atoi (argv[4]);
    Job J; J.drum = std::atoi (argv[5]);
    const std::string outDir = argv[6];
    const int gens = argc > 7 ? std::atoi (argv[7]) : 200;
    const unsigned seed = argc > 8 ? (unsigned) std::atoi (argv[8]) : 1u;
    for (int a = 9; a < argc; ++a)
    {
        const char* eq = std::strchr (argv[a], '='); if (! eq) continue;
        J.fixed[std::string (argv[a], (size_t) (eq - argv[a]))] = (float) std::atof (eq + 1);
    }
    //  Guitar Pro's dynamics, ppp .. fff
    for (int h = 0; h < hits; ++h) J.vels.push_back ((15.0f + 16.0f * (float) (h * 7) / (float) std::max (1, hits - 1)) / 127.0f);

    std::vector<std::vector<float>> recHits;
    for (int h = 0; h < hits; ++h)
    {
        const size_t t = (size_t) ((first + spacing * h - 0.05) * kSr);
        const size_t on = onsetOf (x, t, t + (size_t) (0.2 * kSr));
        J.rec.push_back (features (x, on));
        recHits.emplace_back (x.begin() + (long) on, x.begin() + (long) std::min (x.size(), on + (size_t) (1.75 * kSr)));
        std::printf ("hit %d  vel %3d  onset %.4f s  f0 track %.1f %.1f %.1f %.1f %.1f Hz\n", h, (int) std::lround (J.vels[(size_t) h] * 127),
                     on / kSr, J.rec.back().f0[0], J.rec.back().f0[1], J.rec.back().f0[2], J.rec.back().f0[3], J.rec.back().f0[4]);
        std::printf ("        bright %+.1f dB  (1,1) vs note %+.1f %+.1f %+.1f %+.1f dB\n", J.rec.back().bright, J.rec.back().ot[0], J.rec.back().ot[1], J.rec.back().ot[2], J.rec.back().ot[3]);
    }

    //  start from Studio Toms, tuned to the measured settled pitch
    std::vector<double> mean ((size_t) kD);
    {
        Params s = presetParams (presetByName ("Studio Toms"));
        for (int d = 0; d < kD; ++d) mean[(size_t) d] = std::clamp (normOf (d, getById (s, kDims[d].id)), 0.0, 1.0);
        const double settled = J.rec.back().f0[4];
        mean[0] = std::clamp (normOf (0, (float) (settled * std::exp2 (s.spread * J.drum / 12.0))), 0.0, 1.0);
    }
    //  ATFIT_START=<params.txt of an earlier run>: start from that fit instead (round 2 refines round 1)
    if (const char* st = std::getenv ("ATFIT_START"))
    {
        std::ifstream sf (st); std::string line;
        while (std::getline (sf, line))
        {
            const auto eq = line.find ('='); if (eq == std::string::npos) continue;
            const std::string id = line.substr (0, eq); const float v = std::stof (line.substr (eq + 1));
            for (int d = 0; d < kD; ++d) if (id == kDims[d].id) mean[(size_t) d] = std::clamp (normOf (d, v), 0.0, 1.0);
        }
        std::printf ("started from %s\n", st);
    }
    for (auto& kv : J.fixed) for (int d = 0; d < kD; ++d) if (kv.first == kDims[d].id) mean[(size_t) d] = normOf (d, kv.second);

    std::mt19937 rng (seed);
    std::normal_distribution<double> N01;
    const int lambda = 24, mu = 6;
    double sigma = 0.15;
    //  ATFIT_SIGMA: the first step (a refinement from ATFIT_START wants a small one); ATFIT_ELITE: each generation
    //  searches around the best so far (otherwise the mean of the best six, which can wander off a good start:
    //  FREDEDRUMS v2, 2026-12-20, 40 generations from the v1 fit never beat it)
    if (const char* e = std::getenv ("ATFIT_SIGMA")) sigma = std::atof (e);
    const bool elite = std::getenv ("ATFIT_ELITE") != nullptr;
    std::vector<double> best = mean; double bestScore = 1e18;
    const unsigned nth = std::max (1u, std::thread::hardware_concurrency() - 2);

    for (int g = 0; g < gens; ++g)
    {
        std::vector<std::vector<double>> pop ((size_t) lambda);
        for (int i = 0; i < lambda; ++i)
        {
            pop[(size_t) i] = mean;
            if (i > 0) for (int d = 0; d < kD; ++d) pop[(size_t) i][(size_t) d] = std::clamp (mean[(size_t) d] + sigma * N01 (rng), 0.0, 1.0);
            for (auto& kv : J.fixed) for (int d = 0; d < kD; ++d) if (kv.first == kDims[d].id) pop[(size_t) i][(size_t) d] = normOf (d, kv.second);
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
        std::vector<double> nm ((size_t) kD, 0.0);
        for (int k = 0; k < mu; ++k) for (int d = 0; d < kD; ++d) nm[(size_t) d] += pop[(size_t) idx[(size_t) k]][(size_t) d] / mu;
        //  success rule: the step shrinks when the mean stops improving
        const bool improved = idx[0] != 0;
        sigma *= improved ? 1.05 : 0.85;
        sigma = std::clamp (sigma, 0.004, 0.3);
        mean = elite ? best : nm;
        if (g % 10 == 0 || g == gens - 1) { std::printf ("gen %3d  best %.3f  sigma %.3f\n", g, bestScore, sigma); std::fflush (stdout); }
    }

    double off = 0; std::vector<std::vector<float>> ren;
    const Score S = evalU (J, best, off, &ren);
    std::printf ("\nBEST total %.3f  band %.2f dB  late %.2f dB  early %.2f dB  pitch %.0f cents  peaks %.2f dB  attack %.2f dB  fine %.2f dB  bright %.2f dB  ottime %.2f dB  level offset %+.1f dB\n",
                 S.total, S.band, S.late, S.early, S.cents, S.peaks, S.attack, S.fine, S.bright, S.ottime, off);
    const Params P = paramsFor (J, best);
    std::printf ("params:");
    for (int d = 0; d < kD; ++d) std::printf (" %s=%.4g", kDims[d].id, getById (P, kDims[d].id));
    std::printf (" level=%.2f\n", P.level + off);
    for (size_t h = 0; h < ren.size(); ++h)
    {
        const auto R = features (ren[h], 0);
        std::printf ("hit %zu  bright rec %+.1f atom %+.1f   (1,1) rec %+.0f %+.0f %+.0f %+.0f  atom %+.0f %+.0f %+.0f %+.0f\n", h, J.rec[h].bright, R.bright,
                     J.rec[h].ot[0], J.rec[h].ot[1], J.rec[h].ot[2], J.rec[h].ot[3], R.ot[0], R.ot[1], R.ot[2], R.ot[3]);
        std::printf ("hit %zu  f0 rec %.1f/%.1f/%.1f  atom %.1f/%.1f/%.1f Hz (10/100/400 ms)\n", h,
                     J.rec[h].f0[0], J.rec[h].f0[2], J.rec[h].f0[4], R.f0[0], R.f0[2], R.f0[4]);
    }
    //  listening file: each recorded hit, then ATom's, 2 s apart
    std::vector<float> ab;
    const float g = (float) std::pow (10.0, off / 20.0);
    for (size_t h = 0; h < ren.size(); ++h)
    {
        std::vector<float> a ((size_t) (2 * kSr), 0.0f), b ((size_t) (2 * kSr), 0.0f);
        for (size_t i = 0; i < recHits[h].size() && i < a.size(); ++i) a[i] = recHits[h][i];
        for (size_t i = 0; i < ren[h].size() && i < b.size(); ++i) b[i] = ren[h][i] * g;
        ab.insert (ab.end(), a.begin(), a.end()); ab.insert (ab.end(), b.begin(), b.end());
    }
    writeWav (outDir + "/ab.wav", ab);
    std::ofstream pf (outDir + "/params.txt");
    for (int d = 0; d < kD; ++d) pf << kDims[d].id << "=" << getById (P, kDims[d].id) << "\n";
    pf << "level=" << P.level + off << "\nscore=" << S.total << "\n";
    return 0;
}
