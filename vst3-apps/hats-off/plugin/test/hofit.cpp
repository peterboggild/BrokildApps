// HATS OFF - fit the engine to a recorded hat or cymbal (after Kickstart's kfit and Snare Tactics' stfit).
//
// The recording is one file with single hits from soft to hard at a fixed spacing (DRUMS-BUGLIST 14: One Kit Wonder's
// hats and cymbals, eight hits each). For every hit the fitter renders Hats Off's own engine and compares, after lining
// up the onsets:
//   - a third-octave spectrogram, 160 Hz-16 kHz, on time windows that double (0-10, 10-20, 20-40 ms ... up to LEN):
//     the colour of the metal and how each band dies away, the long ring of a ride as much as a hat's chick,
//   - the first 40 ms in 1 ms steps, three bands (<2 kHz, 2-6 kHz, >6 kHz): the stick and the bloom,
//   - each hit's loudness (peak, 0-50 ms, 0-300 ms): the hits rise as the recording's do, not in pairs,
//   - tonal lines (the spectrum over its local mean, 300 Hz-12 kHz): no ringing comb the recording does not have.
// One level offset for the whole file is taken out (LEVEL sets it). The velocities are fitted too, in rising order
// (HOFIT_TOPVEL1: the hardest is MIDI 127).
//
//   hofit <wav> <first s> <spacing s> <hits> <out dir> [gens] [seed] [id=v ...]
//
// Env: HOFIT_ARTIC (0 dialled .. 5 edge), HOFIT_LEN (seconds analysed per hit), HOFIT_PRESET (start), HOFIT_START
// (params.txt), HOFIT_DIMS=id:lo:hi:log,..., HOFIT_SIGMA, HOFIT_SIGMIN, HOFIT_POLISH=n, HOFIT_TOPVEL1, HOFIT_W_<term>.
// The recording is measured, never shipped.

#include "../engine/ho_engine.h"
#include "../engine/ho_presets.h"

#include <immintrin.h>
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

using namespace ho;

namespace
{
double kSr = 48000.0;
double kLen = 4.0;                       // seconds analysed per hit
int    kArtic = ART_DIALLED;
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

//  power spectrum (linear) of x[s, s+N) with a Hann window, zero-padded to NF
std::vector<double> power (const std::vector<float>& x, size_t s, size_t N, size_t NF)
{
    std::vector<std::complex<double>> a (NF);
    for (size_t i = 0; i < N && i < NF; ++i)
    {
        const double w = 0.5 - 0.5 * std::cos (2 * PI * (double) i / (double) (N - 1));
        a[i] = (s + i < x.size() ? x[s + i] : 0.0f) * w;
    }
    fft (a);
    std::vector<double> m (NF / 2);
    for (size_t i = 0; i < NF / 2; ++i) m[i] = std::norm (a[i]);
    return m;
}

size_t onsetOf (const std::vector<float>& x, size_t from, size_t to)
{
    float pk = 0; for (size_t i = from; i < std::min (to, x.size()); ++i) pk = std::max (pk, std::abs (x[i]));
    //  what is already ringing (a previous open hat's tail) is not this hit: the level must clear 3x the
    //  loudest of the first 40 ms of the window too, which lies before the hit
    float bg = 0;   //  (a render starts on its hit: no window before it)
    if (from > 0) for (size_t i = from; i < std::min (from + (size_t) (0.04 * kSr), x.size()); ++i) bg = std::max (bg, std::abs (x[i]));
    const float th = std::max (0.02f * pk, std::min (3.0f * bg, 0.5f * pk));
    for (size_t i = from; i < std::min (to, x.size()); ++i) if (std::abs (x[i]) > th) return i;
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

constexpr int kBands = 21;                 // third octaves 160 Hz .. 16 kHz
double bandLo (int b) { return 160.0 * std::exp2 ((b - 0.5) / 3.0); }
double bandHi (int b) { return 160.0 * std::exp2 ((b + 0.5) / 3.0); }
std::vector<double> windows()              // ms: 0, 10, 20, 40, 80 ... up to kLen
{
    std::vector<double> w { 0.0, 10.0 };
    while (w.back() * 2 < kLen * 1000.0) w.push_back (w.back() * 2);
    w.push_back (kLen * 1000.0);
    return w;
}
constexpr int kFine = 40;
constexpr int kRing = 9;
constexpr double kRingF[kRing] = { 250, 400, 630, 1000, 1600, 2500, 4000, 6300, 10000 };

struct Feat
{
    std::vector<double> spec;             // windows x bands, dB (energy per second)
    std::vector<double> fine[3];
    double peak = 0, rms50 = 0, rms300 = 0;
    double tonalEarly = 0, tonalLate = 0;
    double tonalLow = 0;                  // the same, 300-1000 Hz, 0-800 ms
    double ring[kRing] = {};              // seconds for a band to fall 30 dB from its peak (20 ms frames), capped at the hit's length
    double grain[8] = {};                 // envelope flicker, dB rms: slow (2 ms vs 30 ms) at 1.3, 2, 3.2, 5 kHz,
                                          // fast (0.3 ms vs 5 ms: modulation of a few hundred Hz) at 2, 3.2, 5, 8 kHz
};

double tonal (const std::vector<double>& m, double bh, double lo = 300, double hi = 12000)
{
    std::vector<double> L (m.size());
    for (size_t i = 0; i < m.size(); ++i) L[i] = 10 * std::log10 (m[i] + 1e-24);
    std::vector<double> pre (L.size() + 1, 0.0);
    for (size_t i = 0; i < L.size(); ++i) pre[i + 1] = pre[i] + L[i];
    std::vector<double> dev;
    for (size_t i = (size_t) (lo / bh); i < (size_t) (hi / bh) && i < L.size(); ++i)
    {
        const size_t lo = (size_t) (i * std::exp2 (-1.0 / 12)), hi = std::min (L.size(), (size_t) (i * std::exp2 (1.0 / 12)) + 1);
        dev.push_back (L[i] - (pre[hi] - pre[lo]) / (double) (hi - lo));
    }
    if (dev.empty()) return 0;
    const size_t k = dev.size() * 99 / 100;
    std::nth_element (dev.begin(), dev.begin() + (long) k, dev.end());
    return dev[k];
}

Feat features (const std::vector<float>& x, size_t on)
{
    Feat F;
    const auto W = windows();
    for (size_t w = 0; w + 1 < W.size(); ++w)
    {
        const size_t s = on + (size_t) (W[w] * 0.001 * kSr), N = std::max<size_t> (64, (size_t) ((W[w + 1] - W[w]) * 0.001 * kSr));
        size_t NF = 1024; while (NF < N) NF <<= 1;
        const auto m = power (x, s, N, NF);
        const double bh = kSr / (double) NF;
        for (int b = 0; b < kBands; ++b)
        {
            double e = 0;
            for (size_t i = (size_t) std::ceil (bandLo (b) / bh); i < (size_t) (bandHi (b) / bh) && i < m.size(); ++i) e += m[i];
            F.spec.push_back (10 * std::log10 (e / (double) N + 1e-24));
        }
    }
    {
        Biquad l1 = Biquad::make (2000, 0), l2 = l1, m1 = Biquad::make (2000, 1), m2 = m1, m3 = Biquad::make (6000, 0), m4 = m3,
               h1 = Biquad::make (6000, 1), h2 = h1;
        const size_t pre = std::min<size_t> (on, 96);
        double o[3];
        auto run = [&] (double v) { o[0] = l2.tick (l1.tick (v)); o[1] = m4.tick (m3.tick (m2.tick (m1.tick (v)))); o[2] = h2.tick (h1.tick (v)); };
        for (size_t i = on - pre; i < on; ++i) run (x[i]);
        const int N = (int) std::lround (0.001 * kSr);
        for (int k = 0; k < kFine; ++k)
        {
            double e[3] {};
            for (int i = 0; i < N; ++i) { const size_t s = on + (size_t) (k * N + i); run (s < x.size() ? x[s] : 0.0); for (int q = 0; q < 3; ++q) e[q] += o[q] * o[q]; }
            for (int q = 0; q < 3; ++q) F.fine[q].push_back (10 * std::log10 (e[q] / N + 1e-24));
        }
    }
    {
        double pk = 0, e50 = 0, e300 = 0;
        for (size_t i = on; i < on + (size_t) (0.3 * kSr) && i < x.size(); ++i)
        {
            if (i < on + (size_t) (0.01 * kSr)) pk = std::max (pk, (double) std::abs (x[i]));
            const double v = (double) x[i] * x[i]; e300 += v; if (i < on + (size_t) (0.05 * kSr)) e50 += v;
        }
        F.peak = 20 * std::log10 (pk + 1e-12);
        F.rms50 = 10 * std::log10 (e50 / (0.05 * kSr) + 1e-24); F.rms300 = 10 * std::log10 (e300 / (0.3 * kSr) + 1e-24);
    }
    {
        const size_t NF = 16384; const double bh = kSr / (double) NF;
        F.tonalEarly = tonal (power (x, on, (size_t) (0.2 * kSr), NF), bh);
        F.tonalLate = tonal (power (x, on + (size_t) (0.2 * kSr), (size_t) (0.8 * kSr), NF), bh);
        F.tonalLow = tonal (power (x, on, (size_t) (0.8 * kSr), NF), bh, 300, 1000);
    }
    {
        //  graininess: a 2 ms envelope against a 30 ms one in a band, 80-600 ms; noise that is rough (a china's
        //  modulation, rattle) flickers more than a smooth wash. The fast scale hears modulation of a few hundred Hz
        //  (a china ringing against its own low modes), which the ear calls grainy and the slow scale smooths away.
        const double fc[8] = { 1300, 2000, 3200, 5000, 2000, 3200, 5000, 8000 };
        const size_t end = std::min (x.size(), on + (size_t) (0.6 * kSr));
        for (int q = 0; q < 8; ++q)
        {
            const double tf = q < 4 ? 0.002 : 0.0003, ts = q < 4 ? 0.030 : 0.005;
            const double kf = std::exp (-1.0 / (tf * kSr)), ks = std::exp (-1.0 / (ts * kSr));
            const double w = 2 * PI * fc[q] / kSr, al = std::sin (w) / 4, a0 = 1 + al, c = std::cos (w);
            const double b0 = al / a0, b2 = -al / a0, a1 = -2 * c / a0, a2 = (1 - al) / a0;
            double x1 = 0, x2 = 0, y1 = 0, y2 = 0, ef = 0, es = 0, acc = 0; size_t cnt = 0;
            for (size_t i = on; i < end; ++i)
            {
                const double v = b0 * x[i] + b2 * x2 - a1 * y1 - a2 * y2; x2 = x1; x1 = x[i]; y2 = y1; y1 = v;
                ef = kf * ef + (1 - kf) * v * v; es = ks * es + (1 - ks) * v * v;
                if (i > on + (size_t) (0.08 * kSr) && es > 1e-14) { const double d = 10 * std::log10 ((ef + 1e-20) / es); acc += d * d; ++cnt; }
            }
            F.grain[q] = cnt ? std::sqrt (acc / (double) cnt) : 0.0;
        }
    }
    {
        //  ring time per band: the spectrogram's late windows are few and long, so how long a band rings barely
        //  moves it; this asks directly (as ringtime.js does): 20 ms frames of a ~1/3-octave band, peak to -30 dB
        const size_t end = std::min (x.size(), on + (size_t) (kLen * kSr)), fr = (size_t) (0.02 * kSr);
        for (int q = 0; q < kRing; ++q)
        {
            const double w = 2 * PI * kRingF[q] / kSr, al = std::sin (w) / (2 * 4.3), a0 = 1 + al, c = std::cos (w);
            const double b0 = al / a0, b2 = -al / a0, a1 = -2 * c / a0, a2 = (1 - al) / a0;
            double x1 = 0, x2 = 0, y1 = 0, y2 = 0, acc = 0; size_t k = 0;
            std::vector<double> env;
            for (size_t i = on; i < end; ++i)
            {
                const double v = b0 * x[i] + b2 * x2 - a1 * y1 - a2 * y2; x2 = x1; x1 = x[i]; y2 = y1; y1 = v;
                acc += v * v; if (++k == fr) { env.push_back (10 * std::log10 (acc / (double) fr + 1e-24)); acc = 0; k = 0; }
            }
            if (env.empty()) continue;
            size_t pi = 0; for (size_t i = 1; i < env.size(); ++i) if (env[i] > env[pi]) pi = i;
            double t = (double) (env.size() - pi) * 0.02;
            for (size_t i = pi + 1; i < env.size(); ++i)
                if (env[i] < env[pi] - 30) { const double f = (env[i - 1] - (env[pi] - 30)) / std::max (1e-9, env[i - 1] - env[i]);
                                              t = ((double) (i - 1 - pi) + f) * 0.02; break; }
            F.ring[q] = std::max (0.02, t);
        }
    }
    return F;
}

struct Score { double total = 0, spec = 0, fine = 0, level = 0, tonal = 0, band = 0, grain = 0, tonalLow = 0, ring = 0, bal = 0; int bandAt = 0; };
double wFine = 0.4, wLevel = 2.0, wTonal = 1.0, wBand = 1.0, wGrain = 3.0, wTonalLow = 1.5, wRing = 2.0, wBal = 0.0, gFloor = 60.0;
bool gTonal2 = false;      // HOFIT_TONAL2: tonality scored both ways (a cleaner, more tonal cymbal than the synth's is a fault too)

Score compare (const std::vector<Feat>& rec, const std::vector<Feat>& ren, double& offsetOut)
{
    double top = -1e9; for (const auto& f : rec) for (double v : f.spec) top = std::max (top, v);
    std::vector<double> d;
    for (size_t h = 0; h < rec.size(); ++h)
        for (size_t i = 0; i < rec[h].spec.size(); ++i)
            if (rec[h].spec[i] > top - 40.0) d.push_back (rec[h].spec[i] - ren[h].spec[i]);
    std::nth_element (d.begin(), d.begin() + (long) d.size() / 2, d.end());
    const double off = d.empty() ? 0.0 : d[d.size() / 2];
    offsetOut = off;
    Score S; double nS = 0;
    double bandSum[2][kBands] = {}, bandN[2][kBands] = {};
    for (size_t h = 0; h < rec.size(); ++h)
    {
        const double ht = *std::max_element (rec[h].spec.begin(), rec[h].spec.end());
        const double fl = std::max (ht - gFloor, top - 90.0);
        for (size_t i = 0; i < rec[h].spec.size(); ++i)
        {
            const double r = std::max (fl, rec[h].spec[i]), m = std::max (fl, ren[h].spec[i] + off);
            S.spec += std::abs (r - m); nS += 1;
            const int part = (int) (i / kBands) <= 7 ? 0 : 1;      //  the first 640 ms, and after
            bandSum[part][i % kBands] += m - r; bandN[part][i % kBands] += 1;
        }
        double acc = 0;
        for (int q = 0; q < 3; ++q)
        {
            const double tp = *std::max_element (rec[h].fine[q].begin(), rec[h].fine[q].end());
            for (int b = 0; b < kFine; ++b)
                acc += std::abs (std::max (tp - 45, rec[h].fine[q][(size_t) b]) - std::max (tp - 45, ren[h].fine[q][(size_t) b] + off));
        }
        S.fine += acc / (3 * kFine);
        S.level += (std::abs (rec[h].peak - (ren[h].peak + off)) + std::abs (rec[h].rms50 - (ren[h].rms50 + off))
                    + std::abs (rec[h].rms300 - (ren[h].rms300 + off))) / 3.0;
        S.tonal += gTonal2 ? std::abs (ren[h].tonalEarly - rec[h].tonalEarly) + std::abs (ren[h].tonalLate - rec[h].tonalLate)
                           : std::max (0.0, ren[h].tonalEarly - rec[h].tonalEarly) + std::max (0.0, ren[h].tonalLate - rec[h].tonalLate);
        for (int q = 0; q < 8; ++q) S.grain += std::abs (ren[h].grain[q] - rec[h].grain[q]) / 8.0;
        S.tonalLow += std::max (0.0, ren[h].tonalLow - rec[h].tonalLow);
        if (h >= rec.size() / 2)
        {
            //  BALANCE: the spectral shape of the first ~1.3 s, band by band (each band's energy over the windows that
            //  end by 1.3 s), its own level offset removed: a synth tilted dark across many bands scored only its worst
            //  band before, so closing AIR to cut a long-ringing top cost almost nothing (Peter, 2026-12-20)
            const auto W = windows(); double dd[kBands]; int nb = 0;
            for (int b = 0; b < kBands; ++b)
            {
                double er = 0, es = 0;
                for (size_t w = 0; w + 1 < W.size() && W[w + 1] <= 1300.0; ++w)
                {
                    const double dur = W[w + 1] - W[w];
                    er += std::pow (10.0, rec[h].spec[w * kBands + (size_t) b] / 10) * dur;
                    es += std::pow (10.0, ren[h].spec[w * kBands + (size_t) b] / 10) * dur;
                }
                dd[nb++] = 10 * std::log10 (es + 1e-30) - 10 * std::log10 (er + 1e-30);
            }
            double srt[kBands]; std::copy (dd, dd + nb, srt); std::sort (srt, srt + nb);
            const double md = srt[nb / 2]; double a = 0;
            for (int b = 0; b < nb; ++b) a += std::abs (dd[b] - md) / nb;
            S.bal += a;
        }
        if (h >= rec.size() / 2)          //  the loud half: the soft hits sink into the recording's noise before -30 dB
            for (int q = 0; q < kRing; ++q) S.ring += 10 * std::abs (std::log10 (ren[h].ring[q] / rec[h].ring[q])) / kRing;
    }
    S.ring /= std::max<double> (1, (double) (rec.size() - rec.size() / 2));
    S.bal /= std::max<double> (1, (double) (rec.size() - rec.size() / 2));
    const double H = (double) rec.size();
    S.spec /= nS; S.fine /= H; S.level /= H; S.tonal /= H; S.grain /= H; S.tonalLow /= H;
    for (int b = 0; b < kBands; ++b)
        for (int q = 0; q < 2; ++q)
            if (bandN[q][b] > 0 && std::abs (bandSum[q][b] / bandN[q][b]) > S.band) { S.band = std::abs (bandSum[q][b] / bandN[q][b]); S.bandAt = b; }
    S.total = S.spec + wFine * S.fine + wLevel * S.level + wTonal * S.tonal + wBand * S.band + wGrain * S.grain + wTonalLow * S.tonalLow + wRing * S.ring + wBal * S.bal;
    return S;
}

struct Dim { std::string id; float lo, hi; bool log; };
std::vector<Dim> gDims =
{
    { "pitch", -12.f, 12.f, false }, { "size", 8.f, 24.f, false }, { "bronze", 0.f, 1.f, false },
    { "density", 0.f, 1.f, false }, { "bloom", 0.f, 1.f, false }, { "trash", 0.f, 1.f, false },
    { "decay", 30.f, 20000.f, true }, { "noise", 0.f, 1.f, false }, { "open", 0.f, 1.f, false },
    { "sizzle", 0.f, 1.f, false }, { "chick", 0.f, 1.f, false }, { "strike", 0.f, 1.f, false },
    { "stick", 0.f, 1.f, false }, { "cut", 20.f, 4000.f, true }, { "air", 0.f, 1.f, false },
    { "attack", -1.f, 1.f, false }, { "sustain", -1.f, 1.f, false }, { "velo", 0.2f, 1.f, false }, { "damp", 0.f, 1.f, false }, { "ringat", 300.f, 12000.f, true }, { "washlo", 0.f, 4000.f, false }, { "mid", 150.f, 8000.f, true }, { "midgain", -18.f, 18.f, false }, { "high", 1500.f, 12000.f, true }, { "highgain", -18.f, 18.f, false }, { "krschh", 0.f, 24.f, false }, { "krschhat", 500.f, 12000.f, true }, { "krschhvel", 0.f, 1.f, false }, { "krschhtime", 0.25f, 4.f, true }, { "krschhwide", 0.3f, 2.f, true }, { "wash", -36.f, 6.f, false },
};
int kD = 0, gHits = 0;
bool gTopVel1 = false;

float denormDim (int d, double u)
{
    u = std::clamp (u, 0.0, 1.0); const Dim& D = gDims[(size_t) d];
    return D.log ? (float) (D.lo * std::pow (D.hi / D.lo, u)) : (float) (D.lo + (D.hi - D.lo) * u);
}
double normDim (int d, float v)
{
    const Dim& D = gDims[(size_t) d];
    return D.log ? std::log (std::max (v, D.lo) / D.lo) / std::log (D.hi / D.lo) : (v - D.lo) / (D.hi - D.lo);
}

struct Job { std::vector<Feat> rec; std::map<std::string, float> fixed; Params base; };

Params paramsFor (const Job& J, const std::vector<double>& u)
{
    Params p = J.base;
    p.level = -12.0f; p.drive = 0.0f; p.grit = 0.0f; p.room = 0.0f; p.echo = 0.0f; p.width = 0.0f; p.comp = 0.0f;
    for (int d = 0; d < kD; ++d) setById (p, gDims[(size_t) d].id.c_str(), denormDim (d, u[(size_t) d]));
    for (auto& kv : J.fixed) setById (p, kv.first.c_str(), kv.second);
    return p;
}

std::vector<float> velsFor (const std::vector<double>& u)
{
    std::vector<float> v;
    for (int h = 0; h < gHits; ++h) v.push_back ((float) (0.03 + 0.97 * std::clamp (u[(size_t) (kD + h)], 0.0, 1.0)));
    std::sort (v.begin(), v.end());
    if (gTopVel1 && ! v.empty()) v.back() = 1.0f;
    return v;
}

std::vector<float> renderMono (const Params& p, float vel)
{
    std::vector<float> L, R;
    Engine::renderHit (p, kSr, kArtic, vel, L, R, (int) ((kLen + 0.1) * kSr));
    for (size_t i = 0; i < L.size(); ++i) L[i] = 0.5f * (L[i] + (i < R.size() ? R[i] : L[i]));
    return L;
}

Score evalU (const Job& J, const std::vector<double>& u, double& off, std::vector<std::vector<float>>* keep = nullptr)
{
    const Params p = paramsFor (J, u);
    const auto vels = velsFor (u);
    std::vector<Feat> ren;
    for (int h = 0; h < gHits; ++h)
    {
        const auto x = renderMono (p, vels[(size_t) h]);
        const size_t on = onsetOf (x, 0, (size_t) (0.05 * kSr));
        ren.push_back (features (x, on));
        if (keep) keep->push_back (std::vector<float> (x.begin() + (long) on, x.end()));
    }
    return compare (J.rec, ren, off);
}
} // namespace

//  as the plug-in runs (ScopedNoDenormals): a cymbal that is over in half a second otherwise spends the rest of its eight
//  on denormals, six times slower (the china took an hour, 261220)
inline void noDenormals() { _MM_SET_FLUSH_ZERO_MODE (_MM_FLUSH_ZERO_ON); _MM_SET_DENORMALS_ZERO_MODE (_MM_DENORMALS_ZERO_ON); }

int main (int argc, char** argv)
{
    noDenormals();
    if (argc < 6) { std::printf ("hofit <wav> <first s> <spacing s> <hits> <outdir> [gens] [seed] [id=v ...]\n"); return 2; }
    auto envW = [] (const char* n, double& w) { if (const char* s = std::getenv (n)) w = std::atof (s); };
    envW ("HOFIT_W_FINE", wFine); envW ("HOFIT_W_LEVEL", wLevel); envW ("HOFIT_W_TONAL", wTonal); envW ("HOFIT_W_BAND", wBand); envW ("HOFIT_W_GRAIN", wGrain); envW ("HOFIT_W_TONALLOW", wTonalLow); envW ("HOFIT_W_RING", wRing); envW ("HOFIT_W_BAL", wBal); gTonal2 = std::getenv ("HOFIT_TONAL2") != nullptr; envW ("HOFIT_FLOOR", gFloor);
    if (const char* a = std::getenv ("HOFIT_ARTIC")) kArtic = std::atoi (a);
    gTopVel1 = std::getenv ("HOFIT_TOPVEL1") != nullptr;
    if (const char* ex = std::getenv ("HOFIT_DIMS"))
    {
        std::string s = ex; size_t a = 0;
        while (a < s.size())
        {
            size_t b = s.find (',', a); if (b == std::string::npos) b = s.size();
            const std::string t = s.substr (a, b - a); a = b + 1;
            char id[64]; float lo, hi; int lg = 0;
            if (std::sscanf (t.c_str(), "%63[^:]:%f:%f:%d", id, &lo, &hi, &lg) >= 3)
            {
                bool had = false;
                for (auto& D : gDims) if (D.id == id) { D.lo = lo; D.hi = hi; D.log = lg != 0; had = true; }
                if (! had) gDims.push_back ({ id, lo, hi, lg != 0 });
            }
        }
    }
    kD = (int) gDims.size();
    int sr = 0; const auto x = readWav (argv[1], sr);
    kSr = sr;
    const double first = std::atof (argv[2]), spacing = std::atof (argv[3]);
    kLen = std::min (spacing - 0.3, 5.12);
    if (const char* e = std::getenv ("HOFIT_LEN")) kLen = std::atof (e);
    gHits = std::atoi (argv[4]);
    const std::string outDir = argv[5];
    const int gens = argc > 6 ? std::atoi (argv[6]) : 40;
    const unsigned seed = argc > 7 ? (unsigned) std::atoi (argv[7]) : 1u;
    Job J;
    J.base = presetParams (presetByName (std::getenv ("HOFIT_PRESET") ? std::getenv ("HOFIT_PRESET") : "Init"));
    for (int a = 8; a < argc; ++a)
    {
        const char* eq = std::strchr (argv[a], '='); if (! eq) continue;
        J.fixed[std::string (argv[a], (size_t) (eq - argv[a]))] = (float) std::atof (eq + 1);
    }
    std::vector<std::vector<float>> recHits;
    std::printf ("sample rate %d, %.2f s per hit, articulation %d\n", sr, kLen, kArtic);
    for (int h = 0; h < gHits; ++h)
    {
        const size_t t = (size_t) std::max (0.0, (first + spacing * h - 0.1) * kSr);
        const size_t on = onsetOf (x, t, t + (size_t) (0.4 * kSr));
        J.rec.push_back (features (x, on));
        recHits.emplace_back (x.begin() + (long) on, x.begin() + (long) std::min (x.size(), on + (size_t) (kLen * kSr)));
        std::printf ("hit %d  onset %.3f s  peak %.1f dBFS  0-50 ms %.1f  0-300 ms %.1f dB\n", h, on / kSr, J.rec.back().peak, J.rec.back().rms50, J.rec.back().rms300);
    }

    const int nDim = kD + gHits;
    std::vector<double> mean ((size_t) nDim, 0.5);
    for (int d = 0; d < kD; ++d) mean[(size_t) d] = std::clamp (normDim (d, getById (J.base, gDims[(size_t) d].id.c_str())), 0.0, 1.0);
    for (int h = 0; h < gHits; ++h) mean[(size_t) (kD + h)] = (double) (h + 1) / gHits;
    if (const char* st = std::getenv ("HOFIT_START"))
    {
        std::ifstream sf (st); std::string line;
        while (std::getline (sf, line))
        {
            const auto eq = line.find ('='); if (eq == std::string::npos) continue;
            const std::string id = line.substr (0, eq); const float v = std::stof (line.substr (eq + 1));
            for (int d = 0; d < kD; ++d) if (id == gDims[(size_t) d].id) mean[(size_t) d] = std::clamp (normDim (d, v), 0.0, 1.0);
            if (id.rfind ("vel", 0) == 0) { const int h = std::atoi (id.c_str() + 3); if (h >= 0 && h < gHits) mean[(size_t) (kD + h)] = std::clamp ((v - 0.03) / 0.97, 0.0, 1.0); }
        }
        std::printf ("started from %s\n", st);
    }
    for (auto& kv : J.fixed) for (int d = 0; d < kD; ++d) if (kv.first == gDims[(size_t) d].id) mean[(size_t) d] = normDim (d, kv.second);

    std::mt19937 rng (seed);
    std::normal_distribution<double> N01;
    const int lambda = 32, mu = 8;
    double sigma = 0.15, sigMin = 0.004;
    if (const char* e = std::getenv ("HOFIT_SIGMA")) sigma = std::atof (e);
    if (const char* e = std::getenv ("HOFIT_SIGMIN")) sigMin = std::atof (e);
    std::vector<double> best = mean; double bestScore = 1e18;
    const unsigned nth = std::max (1u, std::thread::hardware_concurrency() - 2);
    auto evalAll = [&] (std::vector<std::vector<double>>& pop, std::vector<double>& sc)
    {
        std::atomic<int> next { 0 };
        std::vector<std::thread> th;
        for (unsigned t = 0; t < std::min<unsigned> (nth, (unsigned) pop.size()); ++t)
            th.emplace_back ([&] { noDenormals(); for (int i; (i = next++) < (int) pop.size(); ) { double off; sc[(size_t) i] = evalU (J, pop[(size_t) i], off).total; } });
        for (auto& t : th) t.join();
    };
    for (int g = 0; g < gens; ++g)
    {
        std::vector<std::vector<double>> pop ((size_t) lambda);
        for (int i = 0; i < lambda; ++i)
        {
            pop[(size_t) i] = i == 0 ? best : mean;
            if (i > 0) for (int d = 0; d < nDim; ++d) pop[(size_t) i][(size_t) d] = std::clamp (mean[(size_t) d] + sigma * N01 (rng), 0.0, 1.0);
            for (auto& kv : J.fixed) for (int d = 0; d < kD; ++d) if (kv.first == gDims[(size_t) d].id) pop[(size_t) i][(size_t) d] = normDim (d, kv.second);
        }
        std::vector<double> sc ((size_t) lambda);
        evalAll (pop, sc);
        std::vector<int> idx ((size_t) lambda); for (int i = 0; i < lambda; ++i) idx[(size_t) i] = i;
        std::sort (idx.begin(), idx.end(), [&] (int a, int b) { return sc[(size_t) a] < sc[(size_t) b]; });
        if (sc[(size_t) idx[0]] < bestScore) { bestScore = sc[(size_t) idx[0]]; best = pop[(size_t) idx[0]]; }
        std::vector<double> nm ((size_t) nDim, 0.0);
        double wsum = 0;
        for (int k = 0; k < mu; ++k) { const double w = std::log (mu + 0.5) - std::log (k + 1.0); wsum += w; for (int d = 0; d < nDim; ++d) nm[(size_t) d] += w * pop[(size_t) idx[(size_t) k]][(size_t) d]; }
        for (auto& v : nm) v /= wsum;
        mean = nm;
        const bool improved = sc[(size_t) idx[0]] <= bestScore + 1e-9;
        sigma = std::max (sigMin, sigma * (improved ? 0.97 : 0.9));
        if (g % 5 == 0 || g == gens - 1) { std::printf ("gen %3d  best %.3f  sigma %.3f\n", g, bestScore, sigma); std::fflush (stdout); }
    }
    //  polish: a coordinate search from the best, each dimension a step up and down; no move halves the steps
    int polish = 0; if (const char* pe = std::getenv ("HOFIT_POLISH")) polish = std::atoi (pe);
    double step = 0.04;
    for (int it = 0; it < polish && step > 0.002; ++it)
    {
        std::vector<std::vector<double>> pop;
        for (int d = 0; d < nDim; ++d)
            for (int s = -1; s <= 1; s += 2)
            {
                auto c = best; c[(size_t) d] = std::clamp (c[(size_t) d] + s * step, 0.0, 1.0);
                bool fixedDim = false; for (auto& kv : J.fixed) if (d < kD && kv.first == gDims[(size_t) d].id) fixedDim = true;
                if (! fixedDim) pop.push_back (c);
            }
        std::vector<double> sc (pop.size());
        evalAll (pop, sc);
        const auto mi = std::min_element (sc.begin(), sc.end());
        if (mi != sc.end() && *mi < bestScore - 1e-6) { bestScore = *mi; best = pop[(size_t) (mi - sc.begin())]; std::printf ("polish %2d  %.3f\n", it, bestScore); }
        else { step *= 0.5; std::printf ("polish %2d  %.3f  (no move; steps halved)\n", it, bestScore); }
        std::fflush (stdout);
    }

    double off = 0;
    std::vector<std::vector<float>> ren;
    const Score S = evalU (J, best, off, &ren);
    std::printf ("\nBEST total %.3f  spectrogram %.2f dB  fine %.2f dB  hit levels %.2f dB  tonal %.2f dB  worst band %.2f dB at %.0f Hz  grain %.2f dB  tone 300-1000 Hz %.2f dB  ring %.2f dB  balance %.2f dB  level offset %+.1f dB\n",
                 S.total, S.spec, S.fine, S.level, S.tonal, S.band, 160.0 * std::exp2 (S.bandAt / 3.0), S.grain, S.tonalLow, S.ring, S.bal, off);
    const Params P = paramsFor (J, best);
    const auto vels = velsFor (best);
    std::printf ("params:");
    for (int d = 0; d < kD; ++d) std::printf (" %s=%.4g", gDims[(size_t) d].id.c_str(), getById (P, gDims[(size_t) d].id.c_str()));
    std::printf (" level=%.2f\nvels:", P.level + off);
    for (float v : vels) std::printf (" %d", (int) std::lround (v * 127));
    std::printf ("\n");
    {
        //  per hit, and the spectrogram's miss per band and time window (recording minus Hats Off)
        std::vector<Feat> RF; for (auto& r : ren) RF.push_back (features (r, 0));
        for (size_t h = 0; h < ren.size(); ++h)
            std::printf ("hit %zu  peak rec %+.1f hf %+.1f  0-50 ms rec %+.1f hf %+.1f  0-300 ms rec %+.1f hf %+.1f  tonal rec %.1f/%.1f hf %.1f/%.1f\n", h,
                         J.rec[h].peak, RF[h].peak + off, J.rec[h].rms50, RF[h].rms50 + off, J.rec[h].rms300, RF[h].rms300 + off,
                         J.rec[h].tonalEarly, J.rec[h].tonalLate, RF[h].tonalEarly, RF[h].tonalLate);
        const auto W = windows(); const int nw = (int) W.size() - 1;
        std::printf ("\nspectrogram residual, rec - hf (dB), mean over the hits:\n          ");
        for (int w = 0; w < nw; ++w) std::printf ("%7.0f", W[(size_t) w]);
        std::printf ("  ms\n");
        for (int b = 0; b < kBands; ++b)
        {
            std::printf ("%7.0f Hz", 160.0 * std::exp2 (b / 3.0));
            for (int w = 0; w < nw; ++w)
            {
                double acc = 0;
                for (size_t h = 0; h < ren.size(); ++h) acc += J.rec[h].spec[(size_t) (w * kBands + b)] - (RF[h].spec[(size_t) (w * kBands + b)] + off);
                std::printf ("%+7.1f", acc / (double) ren.size());
            }
            std::printf ("\n");
        }
    }
    std::vector<float> ab;
    const float gg = (float) std::pow (10.0, off / 20.0);
    const size_t seg = (size_t) ((kLen + 0.3) * kSr);
    for (size_t h = 0; h < ren.size(); ++h)
    {
        std::vector<float> a (seg, 0.0f), b (seg, 0.0f);
        for (size_t i = 0; i < recHits[h].size() && i < seg; ++i) a[i] = recHits[h][i];
        for (size_t i = 0; i < ren[h].size() && i < seg; ++i) b[i] = ren[h][i] * gg;
        ab.insert (ab.end(), a.begin(), a.end()); ab.insert (ab.end(), b.begin(), b.end());
    }
    writeWav (outDir + "/ab.wav", ab);
    std::ofstream pf (outDir + "/params.txt");
    for (int d = 0; d < kD; ++d) pf << gDims[(size_t) d].id << "=" << getById (P, gDims[(size_t) d].id.c_str()) << "\n";
    for (size_t h = 0; h < vels.size(); ++h) pf << "vel" << h << "=" << vels[h] << "\n";
    pf << "level=" << P.level + off << "\nscore=" << S.total << "\n";
    return 0;
}
