#pragma once

// LEGION review - runs any engine with the Harmonizer interface (the shipped
// one, or a prototype copy in another namespace) and returns voice 1 of the
// harmony bus, mono, with the reported latency removed so sample i of the
// output lines up with sample i of the input.

#include <cstdlib>
#include <functional>
#include <vector>

#include "voice.h"

namespace rv
{

struct Shift
{
    double semis = 0, formant = 0, follow = 0;
    //  LEGION_DETAIL=0|1|2 runs every section that does not choose for itself
    //  at that window
    int    detail = std::getenv ("LEGION_DETAIL") ? std::atoi (std::getenv ("LEGION_DETAIL")) : 1;
    double humanize = 0;
};

//  in -> out (same length, latency-compensated, voice gain 0 dB centre-panned
//  and the pan law undone, so unity shift returns the input)
using ShiftFn = std::function<void (const std::vector<float>& in, const Shift& s, double fs, std::vector<float>& out)>;

template <class Harm, class Par>
void runEngine (const std::vector<float>& in, const Shift& s, double fs, std::vector<float>& out,
                std::function<void (Harm&)> tweak = nullptr)
{
    Harm h;
    h.setDetail (s.detail);
    h.prepare (fs, 256);
    if (tweak) tweak (h);
    Par p;
    p.v[0].on = true;
    p.v[0].semitones = (float) s.semis;
    p.v[0].formant = (float) s.formant;
    p.v[0].follow = (float) s.follow;
    p.humanize = (float) s.humanize;

    const int lat = h.latencySamples();
    const int n = (int) in.size();
    const int total = n + lat + 256;
    std::vector<float> x ((size_t) total, 0.0f), hl ((size_t) total), hr ((size_t) total), dl ((size_t) total), dr ((size_t) total);
    std::copy (in.begin(), in.end(), x.begin());
    for (int i = 0; i < total; i += 256)
    {
        const int m = std::min (256, total - i);
        h.process (p, x.data() + i, x.data() + i, m, hl.data() + i, hr.data() + i, dl.data() + i, dr.data() + i);
    }
    out.resize ((size_t) n);
    for (int i = 0; i < n; ++i) out[(size_t) i] = hl[(size_t) (i + lat)] * 1.41421356f;
}

template <class Harm, class Par>
ShiftFn makeFn()
{
    return [] (const std::vector<float>& in, const Shift& s, double fs, std::vector<float>& out)
    { runEngine<Harm, Par> (in, s, fs, out); };
}

// ---------------------------------------------------------------------------
// steady-vowel metrics: the engine's output against the vowel a perfect
// shifter would have made (same tract, source at the new pitch)

struct Steady
{
    double envErr = 0;      // rms dB over harmonics < 5 kHz within 40 dB of the strongest
    double envMax = 0;      // worst single harmonic, dB
    double resid  = 0;      // non-harmonic energy re harmonic energy, dB (lower = cleaner)
    double crest = 0, crestRef = 0;   // dB
    double crestLo = 0, crestHi = 0;  // range of crest over 100 ms blocks
    double mod = 0, modRef = 0;       // std of short-time level, dB
    double levelDb = 0;     // output rms re the ideal render
};

inline double crestDb (const float* x, int n) { return dB (peakOf (x, n) / (rmsOf (x, n) + 1e-20)); }

inline double levelMod (const float* x, int n, double fs, double f0)
{
    const int w = std::max (16, (int) std::lround (4.0 * fs / f0));
    const int hop = std::max (4, w / 8);
    std::vector<double> v;
    for (int s = 0; s + w <= n; s += hop)
    {
        double a = 0, ws = 0;
        for (int i = 0; i < w; ++i)
        {
            const double h = 0.5 - 0.5 * std::cos (2.0 * kPi * (i + 0.5) / w);
            a += h * (double) x[s + i] * x[s + i]; ws += h;
        }
        v.push_back (10.0 * std::log10 (a / ws + 1e-20));
    }
    double m = 0; for (double d : v) m += d; m /= std::max<size_t> (1, v.size());
    double sd = 0; for (double d : v) sd += (d - m) * (d - m);
    return std::sqrt (sd / std::max<size_t> (1, v.size()));
}

//  out, ref: aligned signals; analysis over [a, b)
inline Steady steadyMetrics (const std::vector<float>& out, const std::vector<float>& ref,
                             const std::vector<float>& in, double f0out, double fs, int a, int b)
{
    Steady r;
    const int n = b - a;
    const float* o = out.data() + a;
    const float* t = ref.data() + a;

    const int K = (int) (std::min (0.45 * fs, 10000.0) / f0out);
    std::vector<double> ao ((size_t) K + 1), at ((size_t) K + 1);
    double mx = 0, pHarm = 0;
    for (int k = 1; k <= K; ++k)
    {
        ao[(size_t) k] = toneAmp (o, n, k * f0out, fs);
        at[(size_t) k] = toneAmp (t, n, k * f0out, fs);
        mx = std::max (mx, at[(size_t) k]);
        pHarm += 0.5 * ao[(size_t) k] * ao[(size_t) k];
    }
    //  Hann-weighted total power of the output
    double tot = 0, ws = 0;
    for (int i = 0; i < n; ++i)
    {
        const double h = 0.5 - 0.5 * std::cos (2.0 * kPi * (i + 0.5) / n);
        tot += h * (double) o[i] * o[i]; ws += h;
    }
    tot /= ws;
    r.resid = 10.0 * std::log10 (std::max (tot - pHarm, 1e-20) / std::max (pHarm, 1e-20));

    //  envelope error, gain-aligned
    double sum = 0; int cnt = 0;
    std::vector<double> d;
    for (int k = 1; k <= K && k * f0out < 5000.0; ++k)
        if (at[(size_t) k] > mx * 0.01)
        {
            d.push_back (dB (ao[(size_t) k]) - dB (at[(size_t) k]));
            sum += d.back(); ++cnt;
        }
    const double mean = cnt ? sum / cnt : 0.0;
    double e = 0, em = 0;
    for (double v : d) { e += (v - mean) * (v - mean); em = std::max (em, std::abs (v - mean)); }
    r.envErr = cnt ? std::sqrt (e / cnt) : 0.0;
    r.envMax = em;

    r.crest = crestDb (o, n);
    r.crestRef = crestDb (t, n);
    const int blk = (int) (0.1 * fs);
    r.crestLo = 1e9; r.crestHi = -1e9;
    for (int s = 0; s + blk <= n; s += blk)
    {
        const double c = crestDb (o + s, blk);
        r.crestLo = std::min (r.crestLo, c); r.crestHi = std::max (r.crestHi, c);
    }
    r.mod = levelMod (o, n, fs, f0out);
    r.modRef = levelMod (t, n, fs, f0out);
    r.levelDb = dB (rmsOf (o, n) / (rmsOf (t, n) + 1e-20));   // re the ideal
    (void) in;
    return r;
}

} // namespace rv
