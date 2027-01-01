#pragma once
//  Measures shared by the audit programs.
#include "harness.h"
#include <map>
#include <functional>
#include <memory>
using namespace an;
struct Ctx {                                     // one setting in which a parameter ought to matter
    std::vector<std::pair<int, float>> set; std::vector<h::Ev> ev; double secs = 1.2; h::Transport tr; double sr = 48000;
    double a = 0.2, b = 0.9;                     // the steady stretch the spectrum is taken from
};
inline std::vector<h::Ev> held (int n, double off, float vel = 0.9f) { return { h::on (0.02, n, vel), h::off (off, n) }; }
inline void plain (Engine& e)                    // the table's defaults with nothing moving: one saw, tube, ladder, a clean core
{
    e.setDefaults (); for (auto [p, v] : std::vector<std::pair<int, float>> { { p_glue, 0.f }, { p_hit, 0.f }, { p_fenv_amt, 0.f }, { p_amp_sustain, 1.f }, { p_velocity, 0.f }, { p_trim, -6.f } }) e.setParamValue (p, v);
}
inline h::Audio run (const Ctx& c, std::vector<std::pair<int, float>> more = {})
{
    auto e = std::make_unique<Engine> (); plain (*e); for (auto [p, v] : c.set) e->setParamValue (p, v); for (auto [p, v] : more) e->setParamValue (p, v);
    e->prepare (c.sr, 256); return h::render (*e, c.sr, c.secs, c.ev, 256, c.tr);
}
struct Meas { double loud, peak, cen, sub, low, mid, hi, air, side, crest, dc, t90, t20; };
inline double pw (const std::vector<double>& m, double sr, size_t N, double lo, double hi) { double s = 0; for (size_t i = (size_t) (lo / sr * N); i < m.size () && i < (size_t) (hi / sr * N); ++i) s += m[i] * m[i]; return s / 4; }
inline Meas measure (const h::Audio& x, double a, double b)
{
    Meas r {}; const auto m = x.mono (); const double sr = x.sr;
    r.loud = h::db (anl::loudness (m, sr)); r.peak = std::max (h::peak (x.L), h::peak (x.R));
    size_t N = 1; while (N * 2 <= (size_t) ((b - a) * sr)) N *= 2; auto s = h::spectrum (m, (size_t) (a * sr), N);
    double num = 0, den = 0; for (size_t i = 1; i < s.size (); ++i) { const double f = i * sr / N, p = s[i] * s[i]; if (f < 20) continue; num += std::log2 (f) * p; den += p; }
    r.cen = den > 1e-14 ? std::pow (2.0, num / den) : 0;
    auto B = [&] (double lo, double hi) { return 10 * std::log10 (std::max (pw (s, sr, N, lo, hi), 1e-12)); };
    r.sub = B (20, 90); r.low = B (90, 400); r.mid = B (400, 2000); r.hi = B (2000, 6000); r.air = B (6000, 20000);
    std::vector<float> sd (x.L.size ()); for (size_t i = 0; i < sd.size (); ++i) sd[i] = 0.5f * (x.L[i] - x.R[i]);
    r.side = h::db (h::rms (sd, (size_t) (a * sr), (size_t) (b * sr))) - h::db (h::rms (m, (size_t) (a * sr), (size_t) (b * sr)));
    r.crest = h::db (r.peak) - r.loud; double dc = 0; for (size_t i = (size_t) (a * sr); i < (size_t) (b * sr); ++i) dc += m[i]; r.dc = h::db (std::fabs (dc / ((b - a) * sr)));
    //  the envelope: 18 ms rms (one cycle of 55 Hz)
    const size_t w = (size_t) (sr * 0.0182), st = (size_t) (sr * 0.001); std::vector<double> env; for (size_t i = 0; i + w < m.size (); i += st) env.push_back (h::rms (m, i, i + w));
    size_t pk = 0; for (size_t i = 0; i < env.size (); ++i) if (env[i] > env[pk]) pk = i; r.t90 = r.t20 = -1;
    for (size_t i = 0; i < env.size (); ++i) if (env[i] > 0.9 * env[pk]) { r.t90 = i * 0.001; break; }
    for (size_t i = pk; i < env.size (); ++i) if (env[i] < 0.1 * env[pk]) { r.t20 = (i - pk) * 0.001; break; }
    return r;
}
/*  How different two renders are, in dB: third-octave levels in 24 moments, the cells that matter to the ear weighted by
    loudness (power 0.3), floor 60 dB under the loudest cell of the pair.  A level change of 1 dB reads 1.           */
struct Grid { std::vector<double> c; };
inline Grid grid (const h::Audio& x, size_t N = 4096)
{
    Grid g; const auto m = x.mono (); const int F = 24; const double hop = (double) m.size () / F;
    for (int k = 0; k < F; ++k) { auto s = h::spectrum (m, (size_t) (k * hop), N); for (double f = 25; f < 17000; f *= std::pow (2., 1. / 3)) g.c.push_back (10 * std::log10 (std::max (pw (s, x.sr, N, f * 0.891, f * 1.122 + x.sr / N), 1e-13))); }
    return g;
}
inline double dist (const Grid& a, const Grid& b)
{
    double top = -200; for (double v : a.c) top = std::max (top, v); for (double v : b.c) top = std::max (top, v); if (top < -110) return 0; const double fl = top - 60; double n = 0, d = 0;
    for (size_t i = 0; i < a.c.size (); ++i) { const double p = std::max (a.c[i], fl), q = std::max (b.c[i], fl), w = std::pow (10., 0.03 * (std::max (p, q) - top)); n += w * std::fabs (p - q); d += w; }
    return n / d;
}
