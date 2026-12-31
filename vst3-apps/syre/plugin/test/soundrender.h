#pragma once
//  A factory sound on the standard riff: shared by the leveller (sylevel), the bench (sytest sounds) and the panel's data (sypanel).
#include "harness.h"
#include "../Source/Sounds.h"
#include "../Source/DemoRiff.h"
#include <memory>
#include <string>

namespace sr {
using namespace th; using namespace sy;
static const double SR = 48000;

inline void applySound (Engine& e, int i)
{
    for (int k = 0; k < NUM_PARAMS; ++k) e.setParamValue (k, spec (k).def);
    const FactorySound& s = factorySound (i);
    for (const auto& sv : s.values) { const int k = findParam (sv.id); if (k >= 0) e.setParamValue (k, sv.value); }
    e.setState (s.lanes);
}
inline void applyLaneSet (Engine& e, int i)
{
    const FactoryLaneSet& s = factoryLaneSet (i);
    for (int k = 0; k < NUM_PARAMS; ++k) if (isLaneParam (spec (k).id)) e.setParamValue (k, spec (k).def);
    for (const auto& sv : s.values) { const int k = findParam (sv.id); if (k >= 0) e.setParamValue (k, sv.value); }
    e.setState (s.lanes);
}
inline std::vector<Ev> riff (int bars, double bpm = DEMO_BPM)
{
    std::vector<Ev> ev; const double st = 15.0 / bpm * SR;
    for (int i = 0; i < bars * 16; ++i) { const RiffStep& r = DEMO_RIFF[i % 16]; if (r.note < 0) continue;
        ev.push_back ({ (long) (i * st), 0, r.note, r.vel }); ev.push_back ({ (long) ((i + (r.slide ? DEMO_SLIDE_GATE : DEMO_GATE)) * st), 1, r.note, 0 }); }
    return ev;
}
//  the loudest 200 ms, rms of both sides together
inline double loudest (const std::vector<float>& L, const std::vector<float>& R)
{
    const long win = (long) (SR * 0.2), n = (long) L.size(); if (n < win) return 0;
    auto p = [&] (long i) { return 0.5 * ((double) L[(size_t) i] * L[(size_t) i] + (double) R[(size_t) i] * R[(size_t) i]); };
    double s = 0, best = 0; for (long i = 0; i < win; ++i) s += p (i); best = s;
    for (long i = win; i < n; ++i) { s += p (i) - p (i - win); best = std::max (best, s); }
    return std::sqrt (std::max (0.0, best) / win);
}
//  the sound's own level, as the plug-in applies it behind the engine: a trim above 0 dB brings the engine's ceiling with it
inline float trimmed (float x, float g) { x *= g; const float a = std::fabs (x); return g > 1.f && a > 0.85f ? (x < 0 ? -1.f : 1.f) * (0.85f + 0.15f * std::tanh ((a - 0.85f) / 0.15f)) : x; }
struct Take { std::vector<float> L, R; double loudDb = -120, peak = 0, hfDb = -120, hfWorst = -120, monoDb = 0; };
/*  Four bars of the riff.  hfDb: what is above 5 kHz against everything, in dB.  hfWorst: the 50 ms in which the part
    above 5 kHz stands highest against the rest of that moment: an isolated bright whistle shows up there.           */
inline int soundNamed (const char* name) { for (int i = 0; i < numSounds(); ++i) if (std::string (factorySound (i).name) == name) return i; return -1; }
//  speakers: 0 or 1 sets LISTENING ON; -1 leaves it (headphones)
inline Take take (int sound, int laneSet = -1, int speakers = -1)
{
    auto e = std::make_unique<Engine>(); e->prepare (SR); applySound (*e, sound); if (laneSet >= 0) applyLaneSet (*e, laneSet); if (speakers >= 0) e->setParamValue (p_phones, (float) speakers);
    Take t; const long n = (long) ((4 * 16 * 15.0 / DEMO_BPM + 1.5) * SR);
    t.L = render (*e, riff (4), n, 64, DEMO_BPM, nullptr, &t.R);
    const double g = std::pow (10.0, factorySound (sound).trimDb / 20.0);
    for (size_t i = 0; i < t.L.size(); ++i) { t.L[i] = trimmed (t.L[i], (float) g); t.R[i] = trimmed (t.R[i], (float) g); t.peak = std::max (t.peak, (double) std::max (std::fabs (t.L[i]), std::fabs (t.R[i]))); }
    t.loudDb = db (loudest (t.L, t.R));
    { double m = 0, st = 0; for (size_t i = 0; i < t.L.size(); ++i) { const double a = t.L[i], b = t.R[i]; m += 0.25 * (a + b) * (a + b); st += 0.5 * (a * a + b * b); } t.monoDb = 10 * std::log10 (std::max (m, 1e-20) / std::max (st, 1e-20)); }   // what the mono sum keeps
    //  a fourth-order high-pass at 5 kHz on the sum
    const double w = 2 * PI * 5000 / SR, al = std::sin (w) / (2 * 0.7071), c = std::cos (w), a0 = 1 + al;
    const double b0 = (1 + c) / 2 / a0, b1 = -(1 + c) / a0, a1 = -2 * c / a0, a2 = (1 - al) / a0; double z[2][2] = { { 0, 0 }, { 0, 0 } };
    double eh = 0, ea = 0, fh = 0, fa = 0, worst = 0; const long fr = (long) (SR * 0.05);
    for (long i = 0; i < n; ++i) {
        double x = 0.5 * ((double) t.L[(size_t) i] + t.R[(size_t) i]), y = x;
        for (auto& s : z) { const double o = b0 * y + s[0]; s[0] = b1 * y - a1 * o + s[1]; s[1] = b0 * y - a2 * o; y = o; }
        eh += y * y; ea += x * x; fh += y * y; fa += x * x;
        if (i % fr == fr - 1) { if (fa / fr > 1e-5) worst = std::max (worst, fh / fa); fh = fa = 0; }
    }
    t.hfDb = 10 * std::log10 (std::max (eh / std::max (ea, 1e-12), 1e-12)); t.hfWorst = 10 * std::log10 (std::max (worst, 1e-12));
    return t;
}
/*  What a sound is like on the riff, for telling sounds apart: for each of the 64 sixteenths the level in 27 bands
    (thirds of an octave; dB under the take's own loudest sixteenth, so loudness does not count), the level of its first and second half (how
    notes start and end), and how much is at the sides.  The distance of two sounds is the mean difference in dB.      */
struct Print { std::vector<float> band, env, side; };
inline Print print (const Take& t)
{
    Print p; const double st = 15.0 / DEMO_BPM * SR; const int N = 4096; std::vector<std::complex<double>> a ((size_t) N);
    enum { NB = 27 }; double edge[NB + 1]; for (int b = 0; b <= NB; ++b) edge[b] = 40.0 * std::pow (2.0, b / 3.0);        // thirds of an octave, 40 Hz to 20 kHz
    std::vector<double> raw, er, sr2; double top = 1e-12;
    for (int k = 0; k < 64; ++k) {
        const long at = (long) (k * st); double e1 = 0, e2 = 0, sd = 0, md = 0; const long half = (long) (st / 2);
        for (long i = 0; i < 2 * half; ++i) { const double m = 0.5 * ((double) t.L[(size_t) (at + i)] + t.R[(size_t) (at + i)]), s = 0.5 * ((double) t.L[(size_t) (at + i)] - t.R[(size_t) (at + i)]); (i < half ? e1 : e2) += m * m + s * s; sd += s * s; md += m * m; }
        er.push_back (e1 / half); er.push_back (e2 / half); sr2.push_back (sd / std::max (md + sd, 1e-12)); top = std::max (top, (e1 + e2) / (2 * half));
        for (int i = 0; i < N; ++i) { const double w = 0.5 - 0.5 * std::cos (2 * PI * i / (N - 1)); a[(size_t) i] = w * 0.5 * ((double) t.L[(size_t) (at + i)] + t.R[(size_t) (at + i)]); }
        fft (a);
        for (int b = 0; b < NB; ++b) { double s = 0; const int i0 = (int) (edge[b] * N / SR), i1 = std::max (i0 + 1, (int) (edge[b + 1] * N / SR)); for (int i = std::max (1, i0); i < i1 && i < N / 2; ++i) s += std::norm (a[(size_t) i]); raw.push_back (s * 2.67 / ((double) N * N) * 2); }
    }
    for (double x : raw) p.band.push_back ((float) std::max (-50.0, 10 * std::log10 (std::max (x, 1e-20) / top)));
    for (double x : er)  p.env.push_back ((float) std::max (-50.0, 10 * std::log10 (std::max (x, 1e-20) / top)));
    for (double x : sr2) p.side.push_back ((float) (20 * x));          // 0 (all in the middle) .. 20 (all at the sides)
    return p;
}
inline double distance (const Print& a, const Print& b)
{
    //  only where one of the two has something: silence that both share says nothing
    auto part = [] (const std::vector<float>& x, const std::vector<float>& y, double least) { double s = 0, n = 0; for (size_t i = 0; i < x.size(); ++i) if (x[i] > least || y[i] > least) { s += std::fabs ((double) x[i] - y[i]); n += 1; } return n > 0 ? s / n : 0.0; };
    return 0.5 * part (a.band, b.band, -44.0) + 0.3 * part (a.env, b.env, -44.0) + 0.2 * part (a.side, b.side, -1.0);
}
//  Two sounds are too alike when they are closer than the closest two of the first twelve are (a pair of the first twelve itself excepted).
static const double TOO_ALIKE_OF_FIRST = 1.0;
} // namespace sr
