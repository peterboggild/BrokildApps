/*  pdtest - measures the engine, prints the numbers, and says ALL CLEAR or how
    many checks failed. pdbreak <n> is the same bench on an engine with fault n
    put in on purpose: it has to fail.                                         */
#include "Engine.h"
#include "loudness.h"
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <complex>
#include <memory>
#include <functional>
#include <cstdarg>
#ifdef PD_BREAKABLE
namespace pd { extern int pdBreak; }
#endif
namespace pd { extern bool benchNoAvx; }
using namespace pd;
typedef std::complex<double> Cx;
static const double SR = 48000; static int fails = 0, checks = 0; static std::string only;
static void ok (bool good, const char* fmt, ...)
{
    char b[400]; va_list a; va_start (a, fmt); std::vsnprintf (b, sizeof b, fmt, a); va_end (a);
    ++checks; if (! good) ++fails; std::printf ("  %s %s\n", good ? "ok  " : "FAIL", b); std::fflush (stdout);
}
static double dB (double x) { return 20 * std::log10 (std::max (x, 1e-12)); }
static void fft (std::vector<Cx>& a)
{
    const size_t n = a.size(); for (size_t i = 1, j = 0; i < n; ++i) { size_t b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap (a[i], a[j]); }
    for (size_t l = 2; l <= n; l <<= 1) { const double w = -6.283185307179586 / l; std::vector<Cx> t (l / 2); for (size_t k = 0; k < l / 2; ++k) t[k] = std::polar (1.0, w * k);
        for (size_t i = 0; i < n; i += l) for (size_t k = 0; k < l / 2; ++k) { const Cx u = a[i + k], v = a[i + k + l / 2] * t[k]; a[i + k] = u + v; a[i + k + l / 2] = u - v; } }
}
static std::vector<double> power (const float* x, size_t n)      // Blackman-Harris
{
    std::vector<Cx> a (n); for (size_t i = 0; i < n; ++i) { const double p = 6.283185307179586 * i / n; a[i] = x[i] * (0.35875 - 0.48829 * std::cos (p) + 0.14128 * std::cos (2 * p) - 0.01168 * std::cos (3 * p)); }
    fft (a); std::vector<double> o (n / 2); for (size_t i = 0; i < n / 2; ++i) o[i] = std::norm (a[i]); return o;
}
struct Out { std::vector<float> L, R; std::vector<float> mono() const { std::vector<float> m (L.size()); for (size_t i = 0; i < m.size(); ++i) m[i] = 0.5f * (L[i] + R[i]); return m; } };
struct Rig {
    std::unique_ptr<Engine> e { new Engine }; Transport t; bool host = false; Out o; int block = 256; double sr;
    explicit Rig (const char* values = "", double rate = SR) : sr (rate) { e->prepare (rate, 512); if (! e->loadValues (values)) { ok (false, "values do not parse: %s", values); } }
    void run (double s) { runN (std::lround (s * sr)); }
    void runN (long n) { size_t at = o.L.size(); o.L.resize (at + n); o.R.resize (at + n); while (n > 0) { const int m = (int) std::min<long> (n, block); if (host) e->setTransport (t); e->process (&o.L[at], &o.R[at], m); t.ppq += m / sr * t.bpm / 60; at += m; n -= m; } }
};
static double rms (const std::vector<float>& x, size_t a, size_t b) { double s = 0; b = std::min (b, x.size()); for (size_t i = a; i < b; ++i) s += (double) x[i] * x[i]; return b > a ? std::sqrt (s / (b - a)) : 0; }
static double peak (const std::vector<float>& x, size_t a = 0, size_t b = (size_t) -1) { double p = 0; for (size_t i = a; i < std::min (b, x.size()); ++i) p = std::max (p, (double) std::fabs (x[i])); return p; }
static double diffDb (const Out& a, const Out& b) { double d = 0, s = 1e-20; for (size_t i = 0; i < a.L.size(); ++i) { d += std::pow (a.L[i] - b.L[i], 2) + std::pow (a.R[i] - b.R[i], 2); s += std::pow (a.L[i], 2) + std::pow (a.R[i], 2); } return 10 * std::log10 (d / s + 1e-20); }
static bool same (const Out& a, const Out& b) { return a.L.size() == b.L.size() && ! std::memcmp (a.L.data(), b.L.data(), a.L.size() * 4) && ! std::memcmp (a.R.data(), b.R.data(), a.R.size() * 4); }

//  a bare voice: one steady sine, nothing thrown, nothing moving
#define BARE "keys=PITCH len=8 contour=0 end=0.01 edge=0 front=0.0003 pamt=0 camt=0 famt=0 lamt=0 loose=0 faraway=0 width=0 vlev=0 vcol=0 shape1=0 copies1=1 lev1=80 shape2=0 copies2=1 lev2=0 pm12=0 fcut=18000 fres=0 fkey=0 heat=0 life=0 techo=0 tspace=0 lowcut=20 gbody=0 "

static void tTable()
{
    std::printf ("THE TABLE\n"); bool uniq = true, sane = true, back = true;
    for (int i = 0; i < NUM_PARAMS; ++i) { const Spec& s = specs()[i]; for (int j = 0; j < i; ++j) if (! std::strcmp (s.id, specs()[j].id) || ! std::strcmp (s.name, specs()[j].name)) { uniq = false; std::printf ("    twice: %s\n", s.name); }
        if (s.def < s.lo || s.def > s.hi || std::strlen (s.hint) < 20) { sane = false; std::printf ("    %s\n", s.id); }
        for (float n : { 0.f, .13f, .5f, .87f, 1.f }) { const float v = fromNorm (i, n); if (std::fabs (fromNorm (i, toNorm (i, v)) - v) > 2e-4f * (s.hi - s.lo)) back = false; } }
    ok (uniq, "%d parameters, ids and names all different", (int) NUM_PARAMS); ok (sane, "defaults inside the ranges, a hint on every one"); ok (back, "0..1 and back");
    ok (numStage() <= MAX_STAGE, "%d offered to the host (56 at most, with macros and Bypass 62; Live shows none above 64)", numStage());
    { bool f = true; for (const char* q : { "travel", "strange", "density", "throwall", "zip", "kinship", "rift", "cling", "stretch", "len", "land" }) f = f && findParam (q) >= 0 && specs()[findParam (q)].stage; ok (f, "the front controls are among them"); }
    ok (sounds().size() == 100, "%d sounds", (int) sounds().size()); Engine e; e.prepare (SR, 512); { bool two = false; int per[10] = {}; static const char* G[10] = { "SHORT", "FALLING", "RISING", "TURNING", "DENSE", "SPARSE", "LANDING", "SUSPENDED", "SLOW", "PULSED" }; for (size_t i = 0; i < sounds().size(); ++i) { for (size_t j = 0; j < i; ++j) two = two || ! std::strcmp (sounds()[i].name, sounds()[j].name); for (int g = 0; g < 10; ++g) per[g] += ! std::strcmp (sounds()[i].group, G[g]); } bool ten = true; for (int q : per) ten = ten && q == 10; ok (! two && ten, "ten groups of ten, no name twice"); }
    for (int i = 0; i < (int) sounds().size(); ++i) if (! e.loadSound (i)) ok (false, "%s has a value that does not parse or is out of range", sounds()[i].name);
}
static void tAlias()
{
    std::printf ("FOLD-BACK: steady harmonic tones at points of an eight-octave path; everything off the harmonics, 40 Hz - 18 kHz, against the whole (12 dB below the guard at full scale)\n");
    struct Cs { const char* n; const char* v; double lim; } cs[] = {
        { "one full source",            "shape1=50 ", -80 }, { "1 bends 2 at 100", "lev1=0 lev2=80 pm12=100 shape1=50 shape2=50 ratio2=12 ", -60 }, { "2 bends 1, 1 bends 2", "lev2=80 pm12=60 pm21=25 shape1=50 shape2=40 ratio2=12 ", -60 },
        { "self at 100", "selfm=100 shape1=50 ", -60 }, { "ring at 100", "ring=100 lev2=80 shape1=50 shape2=50 ratio2=12 ", -70 }, { "sync at 100", "sync=100 lev1=0 lev2=80 shape2=50 ratio2=17.3 ", -70 },
        { "fold at 100", "fold=100 shape1=30 ", -78 }, { "heat at 100", "heat=100 shape1=50 ", -60 }, { "all of it", "lev2=70 pm12=50 pm21=15 selfm=20 sync=100 fold=50 heat=60 ring=20 shape1=55 shape2=55 ratio2=12 ", -45 } };
    for (auto& c : cs) {
        double worst = -200; std::string line;
        for (float t : { 0.f, .11f, .3f, .55f, .8f, 1.f }) {
            Rig r ((std::string (BARE) + c.v + "pshp=FALL pamt=96 pbend=0 tune=0.37 volume=-12").c_str()); r.e->benchFreeze = true; r.e->benchT = t; const int note = 24;
            r.e->noteOn (note, .8f); r.run (3.2); const auto m = r.o.mono(); const size_t N = 131072; const auto P = power (&m[(size_t) (0.3 * SR)], N);
            const double f0 = 440 * std::pow (2, (note + 0.37 - 69 + 96 * r.e->curveAt (C_PITCH, t)) / 12);
            double off = 0, all = 0; for (size_t k = (size_t) (40 * N / SR); k < 18000 * N / SR; ++k) { const double f = k * SR / N, h = f / f0; all += P[k]; if (std::fabs (h - std::round (h)) * f0 > 5.0 + f * 2e-5 || h < 0.5) off += P[k]; }
            const double d = 10 * std::log10 (off / all + 1e-20); worst = std::max (worst, d); char b[40]; std::snprintf (b, sizeof b, " %.0fHz:%.0f", f0, d); line += b;
        }
        ok (worst < c.lim, "%-22s worst %6.1f dB (limit %.0f) %s", c.n, worst, c.lim, line.c_str());
    }
}
static void tLand()
{
    std::printf ("LAND: the end against the line\n"); double worst = 0, worstPk = 0; int n = 0; bool gone = true;
    for (double bpm : { 73.0, 145.0, 188.3 }) for (int blk : { 16, 61, 512 }) for (double st : { 0.03, 1.37, 2.9, 3.6 }) for (int ld : { 1, 2 }) {
        Rig r (BARE "tune=36 contour=-70 end=0.002 len=1.2"); r.e->setParam (P_land, (float) ld); r.host = true; r.t.bpm = bpm; r.t.playing = true; r.block = blk; r.t.ppq = 0; r.run (st * 60 / bpm); const double at = r.t.ppq;
        r.e->noteOn (60, .8f); const double g = ld == 1 ? 1 : 4, lenB = 1.2 * bpm / 60; double e = std::ceil (at / g + 1e-6) * g; while (e - at < 0.25 * lenB) e += g;
        const size_t line = (size_t) std::lround (e * 60 / bpm * SR) + r.e->latency(); r.run ((e - at) * 60 / bpm + 0.3); const auto& x = r.o.L;
        size_t last = 0; for (size_t i = 0; i < x.size(); ++i) if (std::fabs (x[i]) > 2e-3) last = i;
        size_t pk = 0; double pv = 0; for (size_t i = 0; i + 92 < x.size(); i += 4) { const double p = rms (x, i, i + 92); if (p > pv) { pv = p; pk = i + 92; } }
        worst = std::max (worst, std::fabs (((double) last - line) / 48 - 2.0)); worstPk = std::max (worstPk, std::fabs ((double) pk - line) / 48); gone = gone && peak (x, line + 200) < 2e-3; ++n; }
    ok (worstPk < 1.0, "peak within %.2f ms of the line in the worst of %d cases (tempo, start, block size)", worstPk, n); ok (worst < 1.0 && gone, "gone at the line + END, within %.2f ms", worst);
    {   Rig r (BARE "tune=36 contour=-70 end=0.002 land=2_BARS len=2"); r.host = true; r.t.bpm = 120; r.t.playing = true; r.block = 128; r.run (.4); r.e->noteOn (60, .8f); r.run (0.8); r.t.bpm = 171; r.run (.5); r.t.bpm = 97;
        const size_t line = r.o.L.size() + (size_t) std::lround ((8 - r.t.ppq) * 60 / 97 * SR) + 15; r.run ((8 - r.t.ppq) * 60 / 97 + .2); size_t last = 0; for (size_t i = 0; i < r.o.L.size(); ++i) if (std::fabs (r.o.L[i]) > 2e-3) last = i;
        ok (std::fabs (((double) last - line) / 48 - 2) < 1, "two tempo changes under way: %.2f ms off", ((double) last - line) / 48 - 2); }
    {   Rig r (BARE "tune=24 land=BAR len=0.5"); r.e->noteOn (60, .8f); r.run (.7); ok (r.e->activeVoices() == 0 && peak (r.o.L, 0, 20000) > .05, "transport stopped: runs by its own length"); }
    {   Rig r (BARE "tune=24 hold=STAY len=0.4 staya=30 stayb=60"); r.e->noteOn (60, .8f); r.run (3); const bool a = r.e->activeVoices() == 1; r.e->noteOff (60); r.run (.5); ok (a && r.e->activeVoices() == 0, "STAY holds while the key is down and then travels on to its end"); }
    {   Rig r ("len=1 pshp=FALL pamt=12 lshp=FALL lamt=100 techo=50"); r.e->noteOn (60, .8f); r.run (.25); Meter m; r.e->meter (m); const EventView a = m.ev[0]; const int n1 = m.numEvents; r.run (.5); r.e->meter (m); const EventView b = m.ev[0]; r.run (1); r.e->meter (m);
        ok (n1 == 1 && std::fabs (a.t - .25) < .01 && std::fabs (b.t - .75) < .01 && a.pitch > b.pitch && b.pitch > 60 && a.place > b.place && a.thrown > .4 && a.level > 0 && m.numEvents == 0 && m.echo > 0, "the panel is told where each event is: way %.2f then %.2f, pitch %.1f then %.1f", a.t, b.t, a.pitch, b.pitch); }
    {   Rig r (BARE "tune=24 hold=GATE len=8 end=0.05"); r.e->noteOn (60, .8f); r.run (.5); r.e->noteOff (60); r.run (.08); ok (r.e->activeVoices() == 0, "GATE stops with the key"); }
}
static void tThrow()
{
    std::printf ("THROW belongs to the note\n"); const char* B = BARE "shape1=60 len=0.3 pamt=12 elev=100 slev=100 efb=60 volume=-12 ";
    auto go = [&] (bool a, bool b, const char* tb) { Rig r (B); r.e->loadValues ("techo=100 tspace=100"); if (a) r.e->noteOn (50, .9f); r.run (.4); r.e->loadValues (tb); if (b) r.e->noteOn (67, .9f); r.run (2); return r.o; };
    const Out a = go (true, false, "techo=0 tspace=0"), ab = go (true, true, "techo=0 tspace=0"), b = go (false, true, "techo=0 tspace=0"), ab2 = go (true, true, "techo=5 tspace=5"), b2 = go (false, true, "techo=5 tspace=5");
    auto left = [&] (const Out& ab_, const Out& b_, size_t from) { double d = 0, s = 0; for (size_t i = from; i < a.L.size(); ++i) { d += std::pow ((double) ab_.L[i] - a.L[i] - (from ? 0 : b_.L[i]), 2); s += std::pow (a.L[i], 2); } return 10 * std::log10 (d / s + 1e-20); };
    ok (left (ab, b, 0) < -90, "a dry note played into a tail adds nothing but itself: %.1f dB", left (ab, b, 0));
    ok (left (ab2, b2, 40000) > -45, "(5 %% of throw would show: %.1f dB after the note)", left (ab2, b2, 40000));
    auto when = [&] (const char* w) { Rig r (BARE "shape1=60 len=1 tspace=100 slev=100 lev1=80 sdecay=0.25 ssize=5 spre=0 contour=0"); r.e->loadValues (w); r.e->noteOn (50, .9f); r.run (1.2); Rig q (BARE "shape1=60 len=1 contour=0"); q.e->noteOn (50, .9f); q.run (1.2); std::vector<float> d (r.o.L); for (size_t i = 0; i < d.size(); ++i) d[i] -= q.o.L[i]; return dB (rms (d, 4000, 12000)) - dB (rms (d, 40000, 48000)); };
    const double s = when ("twhen=START"), e = when ("twhen=END"); ok (s > 25 && e < -25, "START throws the start (%.0f dB more there than at the end), END the end (%.0f)", s, e);
}
static void tTails()
{
    std::printf ("TAILS: stop, and watch them die\n");
    static const char* ST[6] = { "NONE", "OCTAVE_UP", "OCTAVE_DOWN", "FIFTH_UP", "FIFTH_DOWN", "DRIFT" };
    for (int st = 0; st < 6; ++st) { double w = -200, end = -200; for (const char* tm : { "1/32", "3/16", "1/2" }) {
        Rig r ((std::string (BARE "shape1=70 pm12=60 glev=60 gdens=3000 len=1.5 techo=100 tspace=100 volume=-14 efb=100 espace=100 elow=30 ehigh=16000 elev=100 slev=100 sdecay=1 estep=") + ST[st] + " etime=" + tm).c_str());
        r.e->noteOn (45, 1); r.e->noteOn (52, 1); r.run (4); double prev = 1e9, up = -200; for (int k = 0; k < 8; ++k) { const size_t a = r.o.L.size(); r.run (5); const double l = dB (rms (r.o.L, a, a + 240000)); if (k && prev > -110) up = std::max (up, l - prev); prev = l; } w = std::max (w, up); end = std::max (end, prev); }
        ok (w < -0.3, "echo %-11s repeats at 100: every 5 s quieter, slowest %.1f dB, %.0f dB after 44 s", ST[st], w, end); }
    {   Rig r (BARE "shape1=70 glev=60 gdens=3000 len=1 tspace=100 slev=100 volume=-14 ssize=100 sdecay=20 stone=100 sshim=100"); r.e->noteOn (45, 1); r.run (3); double p = 1e9, up = -200; for (int k = 0; k < 6; ++k) { const size_t a = r.o.L.size(); r.run (4); const double l = dB (rms (r.o.L, a, a + 192000)); if (k) up = std::max (up, l - p); p = l; } ok (up < -6, "largest room, 20 s, octave at 100: %.1f dB per 4 s at the slowest (-12 by design)", up); }
    {   Rig r ("techo=60 tspace=60 efb=30 sdecay=1"); r.e->noteOn (60, 1); r.run (25); ok (r.e->silent() && peak (r.o.L, r.o.L.size() - 4800) < 1e-6, "an ordinary event is silent again: %.0f dB", dB (peak (r.o.L, r.o.L.size() - 4800))); }
}
static void tSpace()
{
    std::printf ("THE ROOM AND THE ECHO\n");
    for (float sz : { .1f, .55f, 1.f }) for (float dc : { 1.2f, 4.f }) {
        Space s; s.prepare (SR); s.set (sz, dc, .5f, 0); const size_t N = (size_t) (SR * dc * 1.3); std::vector<float> y (N); float r; for (size_t i = 0; i < N; ++i) { FlushDenormals f; s.set (sz, dc, .5f, 0); s.process (i == 0, 0, 0, y[i], r); }
        //  decay in the octave round 500 Hz, by backward integration
        std::vector<float> z (y); Biquad2 h, l; h.hp (354, .7, SR); l.lp (707, .7, SR); for (auto& v : z) v = l.tick (0, h.tick (0, v)); std::vector<double> e (N); double a = 0; for (size_t i = N; i-- > 0; ) { a += (double) z[i] * z[i]; e[i] = a; }
        size_t t5 = 0, t35 = 0; for (size_t i = 0; i < N; ++i) { const double d = 10 * std::log10 (e[i] / e[0]); if (d > -5) t5 = i; if (d > -30) t35 = i; } const double rt = (t35 - t5) / SR * 60 / 25;
        //  the ripple of a perfectly diffuse field is 5.57 dB; resolved modes stand above it
        const size_t W = 32768, st = (size_t) (0.12 * SR); std::vector<float> u (W); for (size_t i = 0; i < W && st + i < N; ++i) u[i] = (float) (y[st + i] * std::exp (6.9078 * i / (SR * dc))); const auto P = power (u.data(), W); double m = 0, v = 0; int n = 0; for (size_t k = 300; k < 1700; ++k) { const double d = 10 * std::log10 (P[k] + 1e-30); m += d; v += d * d; ++n; } m /= n; const double rip = std::sqrt (v / n - m * m);
        //  echo density 60 ms in (1 = the echoes have merged; Abel and Huang)
        const size_t c = (size_t) (0.06 * SR); const double sd = rms (y, c, c + 960); int over = 0; for (size_t i = c; i < c + 960; ++i) over += std::fabs (y[i]) > sd; const double dens = over / 960.0 / 0.3173;
        ok (std::fabs (rt / dc - 1) < .15 && rip < 6.7 && dens > .65, "size %3.0f decay %.1f s: measured %.2f s, ripple %.2f dB (5.57 = diffuse), density %.2f after 60 ms", sz * 100, dc, rt, rip, dens); }
    static const char* ST[4] = { "OCTAVE_UP", "OCTAVE_DOWN", "FIFTH_UP", "FIFTH_DOWN" }; static const double RT[4] = { 2, .5, 1.49831, .66742 };
    for (int k = 0; k < 4; ++k) { Rig r ((std::string (BARE "tune=12 len=0.3 techo=100 etime=1/2 efb=100 elev=100 elow=30 ehigh=16000 ecross=0 espace=0 estep=") + ST[k]).c_str()); r.e->noteOn (69, 1); r.run (4.2);     // 120 bpm: repeats at 1, 2, 3 s
        const size_t N = 8192, a = (size_t) (2.05 * SR); const auto P = power (&r.o.L[a], N); const double f = 880 * RT[k]; double in = 0, all = 0, best = 0; size_t bi = 0; for (size_t i = 5; i < N / 2; ++i) { all += P[i]; for (int h = 1; h < 4; ++h) if (std::fabs (i * SR / N - f * h) < 26) in += P[i];     // the pure corner has a trace of 2 and 3
             if (P[i] > best) { best = P[i]; bi = i; } }
        const double d = 0.5 * std::log (P[bi + 1] / P[bi - 1]) / std::log (P[bi] * P[bi] / (P[bi - 1] * P[bi + 1])), c = 1200 * std::log2 ((bi + d) * SR / N / f), side = 10 * std::log10 ((all - in) / all + 1e-12);
        ok (std::fabs (c) < 4 && side < -30, "echo step %-11s second repeat %.1f cents off, everything beside the tone %.0f dB", ST[k], c, side); }
}
static void tClicks()
{
    std::printf ("CLICKS: low sines only, so anything above 5 kHz is a step\n");
    auto high = [] (const Out& o) { std::vector<float> y (o.L); Biquad2 a, b; a.hp (5000, .54, SR); b.hp (5000, 1.31, SR); for (auto& v : y) v = b.tick (0, a.tick (0, v)); double w = 0; for (size_t i = 0; i + 48 < y.size(); i += 24) w = std::max (w, rms (y, i, i + 48)); return dB (w) - dB (rms (o.L, 0, o.L.size())); };
    const char* S = BARE "tune=-12 front=0.004 end=0.02 volume=-8 ";
    {   Rig r (S); r.e->loadValues ("voices=1 len=2"); for (int i = 0; i < 14; ++i) { r.e->noteOn (48 + (i * 5) % 12, .8f); r.runN (3001 + 517 * i); } ok (high (r.o) < -55, "one voice, each event replacing the last: %.1f dB", high (r.o)); }
    {   Rig r (S); r.e->loadValues ("len=8 volume=-26"); for (int i = 0; i < 48; ++i) { r.e->noteOn (40 + (i * 7) % 24, .8f); r.runN (701); } ok (high (r.o) < -55, "48 events through 16 voices, 32 replaced: %.1f dB", high (r.o)); }
    {   Rig r (S); r.e->loadValues ("len=8 volume=-30"); for (int i = 0; i < 16; ++i) r.e->noteOn (40 + i, .8f); r.runN (9000); for (int i = 0; i < 16; ++i) r.e->noteOn (60 + i, .8f); r.runN (9000); int n = r.e->activeVoices(); ok (high (r.o) < -55 && n == 16, "16 replaced in one instant: %.1f dB, %d sounding", high (r.o), n); }
    {   Rig r (S); for (int i = 0; i < 8; ++i) { r.e->noteOn (48, .8f); r.runN (4001); } ok (high (r.o) < -55, "the same key again and again: %.1f dB", high (r.o)); }
    {   Rig r (S); r.e->noteOn (48, .8f); r.run (.3); r.e->allNotesOff(); r.run (.2); ok (high (r.o) < -55 && r.e->activeVoices() == 0, "all notes off: %.1f dB", high (r.o)); }
    {   Rig r (S); r.e->noteOn (48, .8f); r.run (.2); r.e->setParam (P_volume, -30); r.run (.1); r.e->setParam (P_volume, -6); r.e->bend (12); r.run (.2); r.e->bend (-12); r.e->wheel (1); r.run (.2); ok (high (r.o) < -55, "volume, bend and wheel thrown about: %.1f dB", high (r.o)); }
    {   Rig r (BARE "tune=-12 front=0.01 len=8 techo=100 etime=1/8 efb=70 elev=100 volume=-12"); r.e->noteOn (48, .8f); r.run (1); r.host = true; r.t.bpm = 171; r.run (.5); r.t.bpm = 90; r.run (1); ok (high (r.o) < -55, "tempo changes while the echo sounds: %.1f dB", high (r.o)); }
}
//  difference of two sounds as one hears it: third-octave spectra over time, in dB
static double heard (const Out& a, const Out& b)
{
    const size_t N = 4096; double d = 0, w = 0; auto prof = [&] (const std::vector<float>& x, size_t at) { std::vector<double> o; const auto P = power (&x[at], N); for (double f = 60; f < 16000; f *= 1.26) { double s = 1e-7; for (size_t k = (size_t) (f * N / SR); k < std::max (f * 1.26 * N / SR, f * N / SR + 1); ++k) s += P[std::min (k, N / 2 - 1)]; o.push_back (10 * std::log10 (s)); } return o; };
    double top = -200; std::vector<std::vector<double>> A, B; for (size_t at = 0; at + N < a.L.size(); at += N / 2) for (int ch = 0; ch < 2; ++ch) { A.push_back (prof (ch ? a.R : a.L, at)); B.push_back (prof (ch ? b.R : b.L, at)); for (double v : A.back()) top = std::max (top, v); for (double v : B.back()) top = std::max (top, v); }
    for (size_t i = 0; i < A.size(); ++i) for (size_t k = 0; k < A[i].size(); ++k) { const double x = std::max (A[i][k], top - 50), y = std::max (B[i][k], top - 50); if (std::max (x, y) > top - 45) { d += std::fabs (x - y); w += 1; } } return d / std::max (1.0, w);
}
static double evLen (int);
static void tRepeat()
{
    std::printf ("REPEATING\n"); bool a = true, b = true, c = true; double least = 1e9;
    for (int i = 0; i < (int) sounds().size(); ++i) {
        auto go = [&] (int blk, const char* m, int times) { Rig r; r.e->loadSound (i); r.e->loadValues (m); r.block = blk; Out l; for (int k = 0; k < times; ++k) { l.L.clear(); l.R.clear(); r.o = Out(); r.e->noteOn (60, .8f); r.runN (24000); l = r.o; if (k + 1 < times) { r.e->allNotesOff(); r.run (9); } } return l; };
        const Out x = go (256, "", 1); a = a && same (x, go (256, "", 1)); b = b && same (x, go (37, "", 1));
        const Out p = go (256, "vary=0 techo=0 tspace=0", 1), q = go (256, "vary=0 techo=0 tspace=0", 2); if (diffDb (p, q) > -90) { c = false; std::printf ("    %s: %.1f dB\n", sounds()[i].name, diffDb (p, q)); }
        least = std::min (least, diffDb (go (256, "vary=40 techo=0 tspace=0", 1), go (256, "vary=40 techo=0 tspace=0", 2))); }
    {   bool sm = true; double worst = 0; for (int i = 0; i < (int) sounds().size(); ++i) { Out o[2]; for (int k = 0; k < 2; ++k) { benchNoAvx = k; Rig r; r.e->loadSound (i); r.e->noteOn (50, .8f); r.run (.8); o[k] = r.o; } const double h = heard (o[0], o[1]); worst = std::max (worst, h); sm = sm && h < 2.5; } benchNoAvx = false; ok (sm, "the fast code for newer processors against the plain one: %.2f dB in the worst sound (they round differently, and some sounds are chaotic)", worst); }
    ok (a, "every sound renders the same twice, to the bit"); ok (b, "and in blocks of 37 as in blocks of 256"); ok (c, "VARY 0: the second strike of a key equals the first"); ok (least > -20, "VARY 40: it differs, by %.1f dB at the least", least);
    {   Rig r (BARE "hold=GATE len=8 end=0.01"); r.e->sustain (true); r.e->noteOn (60, .8f); r.run (.1); r.e->noteOff (60); r.run (.2); const bool held = r.e->activeVoices() == 1; r.e->allNotesOff(); r.run (.1); r.e->noteOn (62, .8f); r.run (.1); r.e->noteOff (62); r.run (.1); ok (held && r.e->activeVoices() == 0, "the pedal holds; all notes off lets go of the pedal too"); }
}
static void tFilter()
{
    std::printf ("THE FILTER SINGS IN TUNE\n"); for (float f : { 200.f, 1000.f, 5000.f }) { Rig r (BARE "lev1=2 tune=-24 fres=100 fmode=LOW"); r.e->setParam (P_fcut, f); r.e->noteOn (36, .8f); r.run (2.5); const size_t N = 65536; const auto P = power (&r.o.L[24000], N); size_t b = 10; for (size_t i = (size_t) (150 * N / SR); i < N / 2 - 1; ++i) if (P[i] > P[b]) b = i; const double c = 1200 * std::log2 (b * SR / N / f), l = dB (rms (r.o.L, 60000, 110000)); ok (std::fabs (c) < 12 && l > -30 && l < -3, "%5.0f Hz: %.1f cents, %.1f dB", f, c, l); }
}
static void tControls()
{
    std::printf ("EVERY CONTROL, where it should matter: mean difference between its two settings (third octaves over time)\n");
    static const char* BASE = "keys=PITCH len=0.7 pm12=35 shape1=55 shape2=50 lev2=70 spread1=20 copies1=3 copies2=2 glev=25 bmix=40 fcut=2500 fres=40 heat=25 rcol=30 rpit=2 techo=40 tspace=40 life=40 ";
    struct Cx2 { int id; const char* ctx; float a, b; }; auto R = [] (int id) { const Spec& s = specs()[id]; return std::pair<float, float> (s.lo, s.hi); };
    std::string weak; double least = 1e9; int leastId = 0, n = 0;
    for (int i = 0; i < NUM_PARAMS; ++i) {
        std::string c = BASE; auto p = R (i); float a = p.first, b = p.second; const std::string id = specs()[i].id; int notes = 1; bool host = false; float vel = .8f;
        if (id == "volume" || id == "trim") { a = -12; b = -3; } if (id == "tune") { a = -12; b = 12; } if (id == "len") { a = .2f; b = 1; } if (id == "lensync") { a = 2; b = 5; } if (id == "land") { a = 0; b = 2; host = true; }
        if (id == "hold") c += "len=1.5 contour=0 "; if (id == "staya") { c += "hold=STAY len=0.4 stayb=90 "; b = 80; } if (id == "stayb") { c += "hold=STAY len=0.4 staya=5 "; a = 10; } if (id == "voices") notes = 4; if (id == "vary") { notes = 2; a = 0; b = 100; } if (id == "vlev" || id == "vcol") { vel = .3f; c += "tspace=100 techo=100 "; }
        if (id == "fkey") { notes = 3; c += "fcut=600 famt=0 "; } if (id == "bkey") { notes = 3; c += "bmix=100 bcomb=60 "; } if (id == "edgelen") c += "edge=100 "; if (id == "kinship") { notes = 3; c += "keys=FAMILY "; } if (id == "keys") { notes = 4; c += "scale=ROOT_AND_FIFTH "; } if (id == "root" || id == "scale") { notes = 4; c += "keys=PITCH_IN_SCALE "; if (id == "root") c += "scale=ROOT_AND_FIFTH "; } if (id == "rift") c += "techo=0 tspace=0 len=0.2 "; if (id == "stretch") b = 8; if (id == "front") b = .4f; if (id == "end") { c += "len=0.2 contour=0 "; }
        if (id == "pbend" || id == "pshp" || id == "loose") c += "pamt=40 "; if (id == "cbend" || id == "cshp") c += "camt=100 cspread=60 "; if (id == "fbend" || id == "fshp") c += "famt=48 fcut=300 fres=50 "; if (id == "lshp" || id == "lamt" || id == "width" || id == "pan") c += "lamt=100 lshp=FALL techo=0 tspace=0 bmix=0 glev=0 pm12=0 fcut=9000 len=1 "; if (id == "width") c += "lamt=0 "; if (id == "faramt") c += "faraway=50 lshp=FALL ";
        if (id[0] == 'r' && id != "ratio2" && id != "ring") c += "rcol=80 rpit=7 rfil=24 rlev=60 rrate=6 "; if (id == "rsync") { a = 1; b = 6; } if (id == "det1") c += "copies1=5 lev2=0 "; if (id == "det2") c += "copies2=5 lev1=0 pm12=0 "; if (id == "follow2") c += "pamt=36 ";
        if (id[0] == 'g') c += "glev=60 gbody=60 gosc=30 lev1=20 lev2=20 gdens=80 "; if (id == "gbody") c += "glev=0 bmix=100 "; if (id == "gosc") c += "glev=0 lev1=80 gdens=4000 pm12=0 "; if (id[0] == 'b' && id != "bmix") c += "bmix=100 bcomb=40 "; if (id == "fsep") c += "fmode=NOTCH_PAIR fres=0 "; if (id == "hpos") c += "heat=80 fcut=700 famt=36 "; if (id == "fcut") a = 200; if (id == "cgrain") c += "glev=90 lev1=10 lev2=10 camt=100 "; if (id == "cbody") c += "bmix=100 camt=100 "; if (id == "lrate") c += "life=100 lrate=1 ";
        if (id[0] == 'c' && id.size() > 4 && id != "cshape" && id != "contour") c += "camt=100 "; if (id == "copies1") c += "det1=60 "; if (id == "copies2") c += "det2=60 lev1=0 pm12=0 ";
        if (id == "twhen") { b = 2; c += "tspace=100 techo=0 slev=100 "; } if (id[0] == 'e' && id != "edge" && id != "edgelen" && id != "end") c += "techo=100 tspace=0 elev=100 efb=70 etime=1/8 len=0.25 "; if (id == "efb") c += "etime=1/16 "; if (id == "espace") c += "slev=100 "; if (id == "elow") { c += "ehigh=16000 "; }
        if (id[0] == 's' && id != "selfm" && id != "sync" && id.substr (0, 5) != "shape" && id.substr (0, 6) != "spread" && id != "staya" && id != "stayb") c += "tspace=100 techo=0 slev=100 len=0.25 "; if (id == "spre") b = 200; if (id[0] == 'd' && id != "det1" && id != "det2") { host = true; c += "ddry=80 dtail=80 tspace=80 len=2 contour=0 "; } if (id == "lowcut") c += "tune=-12 "; if (id == "techo") c += "tspace=0 elev=100 etime=1/8 len=0.2 "; if (id == "tspace") c += "techo=0 slev=100 len=0.2 "; if (id == "elev") c += "len=0.2 ";
        auto go = [&] (float v) { Rig r (c.c_str()); r.e->setParam (i, v); r.host = host; r.t.playing = host; r.t.bpm = 120; r.t.ppq = .3; if (host) r.e->setTransport (r.t); for (int k = 0; k < notes; ++k) { r.e->noteOn (id == "vary" ? 53 : 53 + 9 * (k ? k : 0) - (notes > 1 && id != "vary" ? 12 : 0), vel); if (k + 1 < notes) r.run (.25); } r.run (1.0); r.e->noteOff (53); r.run (.8); return r.o; };
        double h = heard (go (a), go (b)); if (specs()[i].kind == Kind::Choice) for (int k = 0; k < (int) specs()[i].hi; ++k) h = std::min (h, (id == "scale" || id == "root" || id == "rsync" || id == "land" || id == "lensync") ? h : heard (go ((float) k), go ((float) k + 1)));
        if (h < least) { least = h; leastId = i; } if (h < 1.5) { char t[60]; std::snprintf (t, sizeof t, " %s %.2f", specs()[i].id, h); weak += t; } if (h >= 0.7) ++n; if (h < 0.7) std::printf ("    below 0.7 dB: %s %.2f\n", specs()[i].id, h); }
    ok (n == NUM_PARAMS, "%d of %d controls change the sound by 0.7 dB or more; the least is %s with %.2f dB", n, (int) NUM_PARAMS, specs()[leastId].id, least); if (! weak.empty()) std::printf ("    under 1.5 dB:%s\n", weak.c_str());
}
static void tFamily()
{
    std::printf ("FAMILY\n"); const int nS = (int) sounds().size(); const std::string Q = "vary=0 techo=0 tspace=0 elev=0 slev=0 keys=FAMILY ";
    auto go = [&] (int i, int note, const std::string& m, double sec = 1.2, std::function<void (Engine&)> f = {}, int times = 1) { Rig r; r.e->loadSound (i); r.e->loadValues ((Q + m).c_str()); if (f) f (*r.e); for (int k = 0; k < times; ++k) { r.o = Out(); r.e->noteOn (note, .8f); r.run (sec); if (k + 1 < times) { r.e->allNotesOff(); r.run (.2); } } return r.o; };
    const int st = std::max (1, nS / 12); bool same1 = true, zero = true, self = true; double d[5] = {}; int n = 0; const char* K[5] = { "kinship=0", "kinship=12", "kinship=35", "kinship=65", "kinship=100" };
    for (int i = 0; i < nS; i += st) for (int note : { 47, 55, 64, 71 }) {
        const Out me = go (i, 60, "kinship=35"); if (note == 47) self = self && same (me, go (i, 60, "kinship=100")); ++n;
        for (int k = 0; k < 5; ++k) { const Out o = go (i, note, K[k]); if (k == 0) zero = zero && same (o, me); if (k == 2) same1 = same1 && same (o, go (i, note, K[k])) && diffDb (o, go (i, note, K[k], 1.2, {}, 2)) < -80; d[k] += heard (me, o); } }
    ok (same1, "a key is the same relative every time: to the bit in a new instance, and struck again"); ok (self, "C3 is the sound itself at any KINSHIP"); ok (zero, "KINSHIP 0: every key is the sound");
    ok (d[1] > 0.8 * n && d[1] < d[2] && d[2] < d[3] && d[3] < d[4], "further apart with KINSHIP: %.1f, %.1f, %.1f, %.1f dB from the sound at 12, 35, 65, 100", d[1] / n, d[2] / n, d[3] / n, d[4] / n);
    int quiet = 0, loud = 0, all = 0; double lo = 99, hi = -99, pk = 0; std::string who; for (int i = 0; i < nS; ++i) for (int k = 0; k < 6; ++k) { const int note = 36 + (i * 7 + k * 11) % 49; if (note == 60) continue; Rig r; r.e->loadSound (i); r.e->loadValues ("keys=FAMILY kinship=100"); r.host = true; r.t.bpm = 145; r.t.playing = true; r.e->setTransport (r.t); r.e->noteOn (note, .8f); for (int q = 0; q < 18 && (q == 0 || r.e->activeVoices()); ++q) r.run (1); const double l = pdl::loudness (r.o.L, r.o.R, SR); ++all; lo = std::min (lo, l); hi = std::max (hi, l); pk = std::max (pk, peak (r.o.L)); if (l < -27) ++quiet; if (l > -8) ++loud; if (l < -33) loud += 1000; if (l < -27 || l > -8) { char b[60]; std::snprintf (b, sizeof b, " %s/%d:%.0f", sounds()[i].name, note, l); who += b; } }
    ok (quiet <= all / 25 && loud == 0 && pk < 1, "KINSHIP 100, %d relatives: %.1f to %.1f LUFS (the sounds are at -17), %d under -27, %d painful or silent%s", all, lo, hi, quiet, loud, who.c_str());
    {   const auto k = [] (Engine& e) { e.keep (64, true); e.newBlood(); e.setParam (P_kinship, 80); }; const Out a = go (3, 64, "kinship=35"), b = go (3, 64, "kinship=35", 1.2, k), c = go (3, 65, "kinship=80"), e = go (3, 65, "kinship=35", 1.2, k), f = go (3, 64, "kinship=80", 1.2, [] (Engine& q) { q.keep (64, true); q.newBlood(); q.keep (64, false); });
        ok (same (a, b) && ! same (c, e) && ! same (a, f), "KEEP: a kept key survives NEW BLOOD and a turn of KINSHIP, the others are drawn again, and letting go of it frees it"); }
    {   Engine a; a.prepare (SR, 512); a.loadSound (2); a.loadValues ("cling=33 kinship=71 scale=PHRYGIAN root=F pcurve=0:1,0.3:-0.2,1:0 pshp=DRAWN stretch=2.5"); a.keep (50, true); a.newBlood(); a.keep (52, true); const std::string s = a.saveState(); Rig x, y; const bool l = x.e->loadState (s) && y.e->loadState (a.saveState()); const bool eq = x.e->saveState() == s; for (Rig* r : { &x, &y }) for (int q : { 50, 52, 60, 63 }) { r->e->noteOn (q, .8f); r->run (.4); }
        Rig z; z.e->loadState (s); for (int q : { 50, 52, 60, 63 }) { z.e->noteOn (q, .8f); z.run (.4); } Engine b; const bool bad = b.loadState ("nonsense"), odd = b.loadState (s + " somethingnew=3"); ok (l && eq && same (x.o, y.o) && same (x.o, z.o) && ! bad && ! odd && b.kept (50) && b.saveState() == s, "saved and loaded: the same text and the same sound, kept keys, blood, curves; nonsense is refused, unknown values are skipped"); }
    {   static const int PHR[7] = { 0, 1, 3, 5, 7, 8, 10 }; bool in = true, free1 = true; for (const char* m : { "keys=PITCH_IN_SCALE ", "keys=FAMILY kinship=100 " }) for (int note = 40; note < 80; ++note) { Rig r (BARE "tune=0 "); r.e->loadValues ((std::string (m) + "scale=PHRYGIAN root=D").c_str()); r.e->noteOn (note, .8f); r.run (.05); Meter q; r.e->meter (q); const double p = q.ev[0].pitch; const int pc = ((int) std::lround (p) + 120 - 2) % 12; bool h = false; for (int v : PHR) h = h || v == pc; in = in && h && std::fabs (p - std::round (p)) < .01; }
        for (int note = 40; note < 80; ++note) { Rig r (BARE); r.e->noteOn (note, .8f); r.run (.02); Meter q; r.e->meter (q); free1 = free1 && std::fabs (q.ev[0].pitch - note) < .01; } ok (in, "D phrygian: 40 keys, both ways of using the keys, all in the scale"); ok (free1, "PITCH: every key is its own pitch"); }
}
static void tRift()
{
    std::printf ("RIFT: the swell against the line\n"); const char* B = BARE "shape1=60 len=0.25 contour=40 volume=-6 ";
    struct Cs { const char* n; double bpm, at, tempo; const char* more; bool play; double line; } cs[] = { { "pressed at the bar", 145, 0.02, 0, "", true, 4 }, { "pressed late in the bar", 145, 2.7, 0, "", true, 4 }, { "just before the line: takes the next", 145, 3.9, 0, "", true, 8 }, { "tempo change under way", 120, 0.4, 174, "", true, 4 }, { "with LAND 2 BARS", 145, 1, 0, "land=2_BARS lensync=2_BARS ", true, 8 }, { "a very short event", 100, 1, 0, "len=0.05 end=0.005 ", true, 4 }, { "the song stopped", 120, 0, 0, "len=1.5 ", false, 3 } };
    for (auto& c : cs) { Out o[2]; size_t line = 0; for (int k = 0; k < 2; ++k) { Rig r ((std::string (B) + c.more).c_str()); r.e->setParam (P_rift, k ? 100.f : 0.f); r.host = true; r.block = 64; r.t.playing = c.play; r.t.bpm = c.bpm; r.run (c.at * 60 / c.bpm); if (! c.play) r.t.ppq = 0; const size_t on = r.o.L.size(); r.e->noteOn (60, .8f); if (c.tempo > 0) { r.run (.4); r.t.bpm = c.tempo; } const double pos = c.play ? r.t.ppq : 0; line = r.o.L.size() + (size_t) ((c.line - pos) * 60 / r.t.bpm * SR); (void) on; r.run ((c.line - pos) * 60 / r.t.bpm + .4); o[k] = r.o; }
        std::vector<float> d (o[0].L.size()); for (size_t i = 0; i < d.size(); ++i) d[i] = o[1].L[i] - o[0].L[i]; size_t pi = 0; double pv = 0; for (size_t i = 0; i + 480 < d.size(); i += 48) { const double p = rms (d, i, i + 480); if (p > pv) { pv = p; pi = i + 480; } }
        const size_t len = line - (size_t) (c.at * 60 / c.bpm * SR); const double q1 = dB (rms (d, line - len / 2, line - len / 4)), q2 = dB (rms (d, line - len / 4, line - len / 8)), q3 = dB (rms (d, line - len / 8, line)), after = dB (rms (d, line + 480, line + 4800));
        ok (std::fabs (((double) pi - line) / 48) < 25 && q1 < q2 && q2 < q3 && after < q3 - 26, "%-38s peak %+5.1f ms from the line, growing %.0f %.0f %.0f dB, %.0f dB just after", c.n, ((double) pi - line) / 48, q1, q2, q3, after); }
}
static void tStretch()
{
    std::printf ("STRETCH, STAY, CLING, MAKE ROOM\n");
    {   double worst = 0; for (float s : { 1.f, 4.f, 64.f }) { Rig r (BARE "tune=9"); r.e->setParam (P_stretch, s); r.e->noteOn (60, .8f); r.run (3.2); const size_t N = 131072; const auto P = power (&r.o.L[20000], N); size_t b = 100; for (size_t i = 100; i < N / 4; ++i) if (P[i] > P[b]) b = i; double a = 0, w = 0; for (size_t i = b - 40; i < b + 41; ++i) { a += P[i] * i; w += P[i]; } worst = std::max (worst, std::fabs (1200 * std::log2 (a / w * SR / N / 440))); } ok (worst < 36, "the pitch stays: within %.1f cents at x1, x4 and x64 (it wanders by up to 35 by design)", worst); }
    {   Rig r (BARE "tune=12 len=0.5 stretch=4"); r.e->noteOn (60, .8f); r.run (1.9); const bool on = r.e->activeVoices() == 1; r.run (.3); ok (on && r.e->activeVoices() == 0, "0.5 s at x4 lasts 2 s"); }
    int dead = 0, loops = 0, held = 0; double worstLoop = -1, least = 99; std::string w1, w2; const int st = std::max (1, (int) sounds().size() / 12);
    for (int i = 0; i < (int) sounds().size(); i += st) { Rig r; r.e->loadSound (i); r.e->loadValues ("hold=STAY stretch=6 land=OFF techo=0 tspace=0 life=60"); r.e->setParam (P_staya, 10); r.e->setParam (P_stayb, 90); r.e->noteOn (60, .8f); r.run (66); held += r.e->activeVoices() == 1; const auto m = r.o.mono(); const size_t H = 4800, N = 4096; std::vector<std::vector<double>> F; for (size_t at = 6 * 48000; at + H <= m.size(); at += H) { const auto P = power (&m[at], N); std::vector<double> q; double s = 1e-12; for (double f = 100; f < 12000; f *= 1.4) { double v = 1e-14; for (size_t k = (size_t) (f * N / SR); k <= (size_t) (f * 1.4 * N / SR); ++k) v += P[k]; q.push_back (v); s += v; } for (double& v : q) v = 10 * std::log10 (v / s + 1e-4); F.push_back (q); }
        const double lv = dB (rms (m, 6 * 48000, m.size())); double low = 99; for (size_t a = 6 * 48000; a + 96000 <= m.size(); a += 48000) low = std::min (low, dB (rms (m, a, a + 96000)) - lv); if (low < -24) { ++dead; w1 += std::string (" ") + sounds()[i].name; } least = std::min (least, low);
        const size_t nb = F[0].size(), T = F.size(); std::vector<double> mu (nb, 0); for (auto& q : F) for (size_t k = 0; k < nb; ++k) mu[k] += q[k] / T; double best = -1; int bl = 0; for (size_t lag = 20; lag < T * 3 / 4; ++lag) { double xy = 0, xx = 1e-9, yy = 1e-9; for (size_t t = 0; t + lag < T; ++t) for (size_t k = 0; k < nb; ++k) { const double a = F[t][k] - mu[k], b = F[t + lag][k] - mu[k]; xy += a * b; xx += a * a; yy += b * b; } const double c = xy / std::sqrt (xx * yy); if (c > best) { best = c; bl = (int) lag; } } if (best > .8) { ++loops; char b[60]; std::snprintf (b, sizeof b, " %s(%.1f s)", sounds()[i].name, bl * .1); w2 += b; } worstLoop = std::max (worstLoop, best); }
    ok (held == ((int) sounds().size() + st - 1) / st && dead == 0, "held for a minute at x6: all still there, the weakest 2 s %.0f dB under the rest%s", least, w1.c_str()); ok (loops == 0, "and none repeats itself: most alike at any distance of 2 to 45 s %.2f (1 = a loop)%s", worstLoop, w2.c_str());
    {   const char* S = "len=2 contour=0 techo=0 tspace=0 cling="; auto go = [&] (const char* c) { Rig r; r.e->loadValues ((std::string (S) + c).c_str()); r.e->noteOn (60, .8f); r.run (2.6); return r.o; }; const Out a = go ("0"), b = go ("30"), c = go ("100"); auto mono = [] (const Out& o) { const auto m = o.mono(); return dB (rms (m, 0, m.size())) - 0.5 * (dB (rms (o.L, 0, m.size())) + dB (rms (o.R, 0, m.size()))); };
        ok (heard (a, b) > 1 && heard (a, c) > 2.5 && heard (b, c) > 1.5 && mono (c) > -4 && mono (b) > -4 && peak (c.L, c.L.size() - 9600) < 1e-3, "CLING: 30 is %.1f and 100 is %.1f dB from none, %.1f from each other; in mono %.1f and %.1f dB; it ends with the event", heard (a, b), heard (a, c), heard (b, c), mono (b), mono (c)); }
    {   auto dip = [] (const char* v, const char* src) { Rig r ((std::string (BARE "tune=12 lev1=60 techo=0 slev=100 sdecay=8 ssize=60 volume=-10 dlen=60 ") + src + v).c_str()); r.host = true; r.t.bpm = 120; r.t.playing = true; r.e->noteOn (60, .8f); r.run (6); const size_t b = (size_t) (4 * SR); return dB (rms (r.o.L, b + 400, b + 1400)) - dB (rms (r.o.L, b + 18000, b + 23000)); };
        const double a = dip ("ddry=90 dtail=0", "tspace=0 "), b = dip ("ddry=0 dtail=90", "tspace=0 "), c = dip ("ddry=0 dtail=90", "tspace=100 faraway=0 lev1=60 "), d = dip ("ddry=0 dtail=0", "tspace=0 "); (void) c;
        Rig r (BARE "tune=12 len=1 tspace=100 slev=100 sdecay=10 volume=-10 ddry=0 dtail=90"); r.host = true; r.t.bpm = 120; r.t.playing = true; r.e->noteOn (60, .8f); r.run (4); const size_t q = (size_t) (3 * SR); double beat = 0, off = 0; for (int k = 0; k < 2; ++k) { beat += std::pow (rms (r.o.L, q + k * 24000 + 500, q + k * 24000 + 1700), 2); off += std::pow (rms (r.o.L, q + k * 24000 + 17000, q + k * 24000 + 23000), 2); } const double tail = 10 * std::log10 (beat / off);
        ok (a < -13 && std::fabs (b) < .5 && std::fabs (d) < .5 && tail < -10, "on the beat the dry sound steps back %.0f dB with DUCK DRY and %.1f with DUCK TAILS; the tails %.0f dB with DUCK TAILS", -a, -b, -tail); }
}
static double evLen (int i) { const std::string g = sounds()[i].group; return g == "SLOW" ? 11 : g == "SUSPENDED" ? 8 : g == "SHORT" ? 1.2 : g == "SPARSE" ? 4.3 : 3.6; }
static void tSounds()
{
    std::printf ("THE SOUNDS: level, room, mono, and the signs of a toy (dry; signs are warnings, the ear decides)\n"); double lo = 99, hi = -99, pk = 0, monoWorst = 0, below = -200; int warn = 0;
    std::vector<std::vector<double>> prof;
    for (int i = 0; i < (int) sounds().size(); ++i) {
        auto go = [&] (const char* m) { Rig r; r.e->loadSound (i); r.e->loadValues (m); r.host = true; r.t.bpm = 145; r.t.playing = true; r.e->setTransport (r.t); r.e->noteOn (60, .8f); r.run (std::min (6.0, evLen (i))); r.e->noteOff (60); if (evLen (i) > 6) r.run (evLen (i) - 6); r.run (1); return r.o; };
        const Out o = go (""), d = go ("techo=0 tspace=0"); const double l = pdl::loudness (o.L, o.R, SR); lo = std::min (lo, l); hi = std::max (hi, l); pk = std::max (pk, std::max (peak (o.L), peak (o.R)));
        const auto m = o.mono(); double es = 0, em = 0; for (size_t k = 0; k < m.size(); ++k) { es += 0.5 * ((double) o.L[k] * o.L[k] + (double) o.R[k] * o.R[k]); em += (double) m[k] * m[k]; } const double mo = 10 * std::log10 (em / es); monoWorst = std::min (monoWorst, mo);
        Engine e; e.loadSound (i); const double lc = e.getParam (P_lowcut); { std::vector<float> y (o.L); Biquad2 a, b; a.lp (lc * .45, .54, SR); b.lp (lc * .45, 1.31, SR); for (auto& v : y) v = b.tick (0, a.tick (0, v)); { const double z = dB (rms (y, 0, y.size())) - dB (rms (o.L, 0, o.L.size())); if (z > -30) std::printf ("      %s: %.0f dB under %.0f Hz\n", sounds()[i].name, z, lc * .45); below = std::max (below, z); } }
        //  third-octave picture of the dry event in steps of 100 ms (25 for the short ones)
        const auto dm = d.mono(); const double tot = peak (dm); size_t a = 0, z = dm.size(); while (a < z && std::fabs (dm[a]) < tot * .02) ++a; while (z > a && std::fabs (dm[z - 1]) < tot * .02) --z; const size_t st = z - a < 24000 ? 1200 : 4800, N = 4096; std::vector<std::vector<double>> F;
        for (size_t at = a; at + st < z; at += st) { std::vector<float> w (N, 0.f); for (size_t k = 0; k < N && at + k < dm.size(); ++k) w[k] = dm[at + k]; const auto P = power (w.data(), N); std::vector<double> q; double s = 1e-12; for (double f = 100; f < 14000; f *= 1.26) { double v = 0; for (size_t k = (size_t) (f * N / SR); k <= (size_t) (f * 1.26 * N / SR); ++k) v += P[k]; q.push_back (v); s += v; } for (auto& v : q) v = 10 * std::log10 (v / s + 1e-4); F.push_back (q); }
        double least = 99, mean = 0; int moving = 0; for (size_t k = 1; k < F.size(); ++k) { double c = 0; int n = 0; for (size_t j = 0; j < F[k].size(); ++j) if (std::max (F[k][j], F[k - 1][j]) > -30) { c += std::fabs (F[k][j] - F[k - 1][j]); ++n; } c /= std::max (1, n); least = std::min (least, c); mean += c; } mean /= std::max<size_t> (1, F.size() - 1);
        std::vector<double> avg (F.empty() ? 0 : F[0].size(), 0); for (size_t j = 0; j < avg.size(); ++j) { double x = 0, y = 0; for (auto& q : F) { x += q[j]; y += q[j] * q[j]; } x /= F.size(); avg[j] = x; if (x > -30 && std::sqrt (std::max (0.0, y / F.size() - x * x)) > 2.5) ++moving; } prof.push_back (avg);
        //  a steady movement between 4 and 8 Hz: how much of the movement of the spectral centre sits in one narrow line there
        double vib = 0; if (z - a > 48000) { std::vector<double> c; std::vector<float> w (2048); for (size_t at = a; at + 2048 < z; at += 480) { for (int k = 0; k < 2048; ++k) w[k] = dm[at + k]; const auto P = power (w.data(), 2048); double x = 0, y = 1e-20; for (int k = 5; k < 700; ++k) { const double g = std::pow (P[k], .3); x += g * std::log2 ((double) k); y += g; } c.push_back (x / y); } const int M = (int) c.size(); double mean2 = 0; for (double v : c) mean2 += v / M; double allE = 1e-20, best = 0; for (double f = 1; f < 20; f += 0.25) { Cx s = 0; for (int k = 0; k < M; ++k) s += (c[k] - mean2) * (0.5 - 0.5 * std::cos (6.2831853 * k / M)) * std::polar (1.0, -6.2831853 * f * k * 0.01); const double p = std::norm (s); allE += p; if (f >= 4 && f <= 8) best = std::max (best, p); } vib = best / allE; }
        const bool w = mean < 1.5 || moving < 4 || vib > .25; warn += w; std::printf ("    %-20s %6.1f LUFS  mono %5.1f dB  step to step %4.1f dB (least %.1f)  bands moving %2d  4-8 Hz line %.2f %s\n", sounds()[i].name, l, mo, mean, least, moving, vib, w ? "  <- WARNING" : "");
    }
    ok (hi - lo < 2.0 && pk < .85, "equally loud: %.1f to %.1f LUFS, highest peak %.2f", lo, hi, pk); ok (monoWorst > -3.0, "in mono the worst loses %.1f dB", -monoWorst); ok (below < -22, "an octave under the low cut: %.0f dB at the most", below); ok (warn == 0, "%d with a sign of a toy", warn);
    double nearest = 1e9; int x = 0, y = 0; for (size_t i = 0; i < prof.size(); ++i) for (size_t j = 0; j < i; ++j) { double s = 0; for (size_t k = 0; k < prof[i].size(); ++k) s += std::fabs (prof[i][k] - prof[j][k]); s /= prof[i].size(); if (s < nearest) { nearest = s; x = (int) i; y = (int) j; } } std::printf ("    the two most alike in mean spectrum: %s and %s, %.1f dB apart\n", sounds()[x].name, sounds()[y].name, nearest);
}
static void tFuzz()
{
    std::printf ("ANYTHING AT ALL\n"); Rng g; g.seed (77); int bad = 0, loudTail = 0; double top = 0;
    for (int k = 0; k < 220; ++k) { Rig r; for (int i = 0; i < NUM_PARAMS; ++i) r.e->setParam (i, fromNorm (i, g.u())); r.e->setParam (P_volume, 0); r.e->setParam (P_trim, 0); r.e->setParam (P_efb, 60 * g.u()); r.e->setParam (P_sdecay, .2f + g.u()); r.e->setParam (P_end, .05f); r.e->setParam (P_voices, 8); r.host = true; r.t.playing = true; r.t.bpm = 80 + 100 * g.u(); r.block = 200;
        for (int n = 0; n < 5; ++n) { r.e->noteOn (24 + (int) (80 * g.u()), .2f + .8f * g.u()); r.run (.15); } r.e->allNotesOff(); r.run (.3); for (float x : r.o.L) if (! std::isfinite (x) || std::fabs (x) > 1.0f) { ++bad; break; } top = std::max (top, peak (r.o.L)); r.run (14); if (peak (r.o.L, r.o.L.size() - 24000) > 3e-3) ++loudTail; }
    ok (bad == 0, "220 random settings: finite and inside full scale (highest %.2f)", top); ok (loudTail == 0, "all of them quiet 14 s later (%d not)", loudTail);
    for (double rate : { 44100.0, 88200.0, 96000.0, 192000.0 }) { Rig r ("", rate); r.e->loadSound (0); r.e->noteOn (57, .8f); r.run (.6); const double l = dB (rms (r.o.L, 0, (size_t) (.2 * rate))); Rig q; q.e->loadSound (0); q.e->noteOn (57, .8f); q.run (.6); const double l0 = dB (rms (q.o.L, 0, (size_t) (.2 * SR))); ok (std::fabs (l - l0) < 2.5, "at %.0f Hz as loud as at 48000: %+.1f dB, latency %d", rate, l - l0, r.e->latency()); }
}
extern "C" __declspec (dllimport) void* __stdcall GetCurrentThread(); extern "C" __declspec (dllimport) int __stdcall SetThreadPriority (void*, int);
extern "C" __declspec (dllimport) unsigned long long __stdcall SetThreadAffinityMask (void*, unsigned long long);
static void tCost()
{
    SetThreadPriority (GetCurrentThread(), 2);          // as an audio thread has it
    std::printf ("COST at 48 kHz, one core, the lowest of 24 on 8 cores\n");
    auto cost = [] (std::function<void (Rig&)> set, int notes) { Rig r; set (r); for (int i = 0; i < notes; ++i) r.e->noteOn (36 + 3 * i, .8f); std::vector<float> a (9600), b (9600); double best = 1e9; for (int k = 0; k < 24; ++k) { SetThreadAffinityMask (GetCurrentThread(), 1ull << (k / 3)); const auto t = std::chrono::steady_clock::now(); for (int j = 0; j < 9600; j += 256) r.e->process (&a[j], &b[j], std::min (256, 9600 - j)); best = std::min (best, std::chrono::duration<double> (std::chrono::steady_clock::now() - t).count() / .2); } SetThreadAffinityMask (GetCurrentThread(), ~0ull >> 44); return best * 100; };
    const char* ALL = "len=8 contour=0 copies1=5 copies2=5 det1=30 det2=30 lev2=80 shape1=60 shape2=60 pm12=50 pm21=50 selfm=30 ring=30 sync=50 fold=50 glev=50 gosc=50 gdens=8000 gbody=50 bmix=60 bmodes=24 bcomb=50 heat=50 rcol=30 rpit=3 life=80 techo=50 tspace=50 estep=OCTAVE_UP sshim=50 fmode=NOTCH_PAIR";
    const double all = cost ([&] (Rig& r) { r.e->loadValues (ALL); }, 16), one = cost ([&] (Rig& r) { r.e->loadValues (ALL); }, 1); double w = 0, sum = 0; int wi = 0;
    for (int i = 0; i < (int) sounds().size(); ++i) { const double c = cost ([&] (Rig& r) { r.e->loadSound (i); r.e->loadValues ("len=8 lensync=FREE land=OFF"); }, 4); sum += c; if (c > w) { w = c; wi = i; } }
    ok (all < 20, "16 voices with everything on: %.1f %%  (one such voice with the effects %.1f %%)", all, one); if (all >= 15) std::printf ("    THE DESIGN'S TARGET OF 15 %% IS NOT MET (the check above only guards against getting worse)\n"); std::printf ("    the sounds with 4 events at once: %.1f %% on average, %s most with %.1f %%\n", sum / sounds().size(), sounds()[wi].name, w); ok (cost ([] (Rig&) {}, 0) < .3, "nothing sounding: %.2f %%", cost ([] (Rig&) {}, 0));
    if (only == "cost") { for (const char* q : { "", "shape1=50", "shape1=50 shape2=50 lev2=80", "shape1=50 shape2=50 lev2=80 copies1=5 copies2=5", "bmix=100 bmodes=24", "bmix=100 bmodes=8", "bmix=100 bcomb=0", "fold=50", "gdens=8000", "fmode=COMB", "life=50 loose=50 camt=100 pamt=3" }) std::printf ("    bare + %-60s %.2f %%\n", q, cost ([&] (Rig& r) { r.e->loadValues (BARE "gdens=1"); r.e->loadValues (q); }, 16)); }
}
//  ------------------------------------------------ what the check of 270101.1 found, so that it cannot come back
static void tChecked()
{
    std::printf ("WHAT THE CHECK OF 270101.1 FOUND: crackles, old sound, lines and keys\n");
    auto high = [] (const Out& o, double from) { std::vector<float> y (o.L); Biquad2 a, b; a.hp (4000, .54, SR); b.hp (4000, 1.31, SR); for (auto& v : y) v = b.tick (0, a.tick (0, v)); double w = 0; for (size_t i = (size_t) (from * SR); i + 48 < y.size(); i += 24) w = std::max (w, rms (y, i, i + 48)); return dB (w); };
    const char* C = BARE "tune=-12 volume=-12 front=0.02 end=0.05 ";
    struct Turn { const char* id; float a, b; const char* with; double lim; } turns[] = { { "ssize", 30, 70, "tspace=80", -78 }, { "spre", 10, 60, "tspace=80", -105 }, { "spre", 200, 0, "tspace=80", -95 }, { "zip", 0, 100, "tspace=40 techo=0", -66 }, { "zip", 0, -100, "tspace=40 techo=0", -80 }, { "heat", 0, 30, "", -88 }, { "sdecay", 1, 8, "tspace=80", -95 } };
    for (auto& t : turns) {
        const int i = findParam (t.id); Rig r ((std::string (C) + t.with).c_str()); r.e->setParam (i, t.a); r.e->noteOn (60, .8f); r.run (1.2); const float lo = toNorm (i, t.a), hi = toNorm (i, t.b);
        for (int k = 0; k < 90; ++k) { r.e->setParam (i, fromNorm (i, lo + (hi - lo) * (k + 1) / 90)); r.run (1 / 60.); } r.run (.6);
        const double h = high (r.o, 1); ok (h < t.lim, "%s %g to %g by hand under a low tone: %.0f dB over 4 kHz (limit %.0f)", t.id, t.a, t.b, h, t.lim); }
    {   Rig r (BARE "tune=24 len=0.3 techo=100 elev=100 efb=60 etime=1/8 estep=OCTAVE_UP"); r.e->noteOn (60, .8f); r.run (.33); r.e->loadValues ("estep=NONE efb=0"); r.run (3); r.e->loadValues ("estep=OCTAVE_UP efb=90"); const size_t at = r.o.L.size(); r.run (1.5);
        ok (dB (peak (r.o.L, at)) < -60, "ECHO STEP off, 3 s, on again without a key: %.0f dB of old sound", dB (peak (r.o.L, at))); }
    {   auto run = [] (int pre) { Rig r (BARE "tune=24 len=.3 tspace=100 slev=100 sdecay=.3 ssize=0"); r.e->setParam (P_sshim, (float) pre); r.e->noteOn (60, .8f); r.run (.32); r.e->setParam (P_sshim, 0); r.run (4); r.e->loadValues ("sshim=100 lev1=0.2"); r.e->noteOn (60, .8f); const size_t at = r.o.L.size(); r.run (1); return std::vector<float> (r.o.L.begin() + at, r.o.L.end()); };
        auto a = run (100), b = run (0); double d = 0; for (size_t i = 0; i < a.size(); ++i) d = std::max (d, (double) std::fabs (a[i] - b[i])); ok (dB (d) < -90, "SPACE OCTAVE off and on again: %.0f dB of old sound", dB (d)); }
    //  where an event ends, in beats; `to`: the song is thrown there at beat `cut`
    auto lands = [] (const char* more, double bar, double at, double cut = -1, double to = 0, double barAt = 0, double bar2 = 0, int blk = 64) {
        Rig r ((std::string (BARE "tune=24 contour=-70 end=0.002 ") + more).c_str()); r.host = true; r.block = blk; r.t.playing = true; r.t.bpm = 120; r.t.beatsPerBar = bar; r.t.barAt = barAt; r.t.ppq = at; r.e->setTransport (r.t); r.e->noteOn (60, .8f); double off = 0;
        if (cut > 0) { r.run ((cut - at) / 2); off = to - r.t.ppq; r.t.ppq = to; if (bar2 > 0) { r.t.beatsPerBar = bar2; r.t.barAt = to; } }
        double end = 0; for (int k = 0; k < 40000 && r.e->activeVoices(); ++k) { r.runN (16); end = r.t.ppq; } (void) off; return end - 0.004 - 16 / SR * 2; };
    {   double w = 0; for (double b : { 3.5, 2.5, 4.5, 4.0, 3.0 }) for (double at : { .4, b * .3 }) for (int n : { 1, 2 }) { char q[60]; std::snprintf (q, sizeof q, "len=0.2 land=%s", n == 1 ? "BAR" : "2_BARS"); w = std::max (w, std::fabs (lands (q, b, at) - n * b)); } ok (w < .01, "LAND in 7/8, 5/8, 9/8, 4/4 and 3/4: %.4f beats off at most", w); }
    {   const double e = lands ("len=0.2 land=BAR", 3.5, 9.3, -1, 0, 8); ok (std::fabs (e - 11.5) < .01, "7/8 that begins at beat 8: pressed at 9.3 it lands at %.3f", e); }
    {   double w = 0; for (double to : { 16.0, 16.5, 17.3, 2.2 }) { const double e = lands ("len=2 land=2_BARS", 4, 1, 3, to); w = std::max (w, std::fabs (e / 8 - std::floor (e / 8 + .5)) * 8); } ok (w < .01, "the song thrown to 16, 16.5, 17.3 and 2.2 under way: still on a line, %.4f beats off at most", w);
        const double e = lands ("len=2 land=2_BARS", 4, 1, 3, 11); ok (std::fabs (e - 16) < .01, "thrown by whole lines it keeps its time left: %.3f", e); }
    {   //  the same bar again and again, each time a hair off, as hosts give it
        double w = 0; for (const char* v : { "len=2 land=BAR", "len=0.5 land=BEAT", "len=8 land=4_BARS" }) { double first = 0; for (int k = 0; k < 9; ++k) { const double j = (k - 4) * 2e-5, e = lands (v, 4, 3 + j + (k & 1 ? 16 : 0)) - (k & 1 ? 16 : 0); if (! k) first = e; w = std::max (w, std::fabs (e - first)); } } ok (w < .01, "LAND in a loop, its note up to 0.04 ms early or late: the same line each round, %.4f beats apart", w); }
    {   std::vector<Out> a; for (int k = 0; k < 3; ++k) { static Rig r ("len=1 lensync=1/2 land=BAR rift=60 tune=12 pamt=12 tspace=30 sdecay=0.3 techo=0"); r.host = true; r.t.playing = true; r.t.ppq = 0; r.o = Out(); r.e->setTransport (r.t); r.e->noteOn (60, .8f); r.run (2); r.t.ppq = 0; a.push_back (r.o); r.run (0); }
        auto lv = [] (const Out& o) { std::vector<double> q; for (size_t i = 0; i + 4800 <= o.L.size(); i += 4800) q.push_back (dB (rms (o.L, i, i + 4800) + 1e-4)); return q; }; const auto p = lv (a[1]), q = lv (a[2]); double d = 0; for (size_t i = 0; i < p.size(); ++i) d = std::max (d, std::fabs (p[i] - q[i])); ok (d < 1, "a looped bar with LAND, RIFT and LENGTH SYNC: each round the same within %.2f dB in every tenth of a second", d); }
    //  keys
    auto after = [] (const char* more, int key, bool gate) { Rig r ((std::string ("keys=FAMILY contour=0 edge=0 end=0.5 front=0.001 tspace=0 techo=0 vlev=0 ") + more).c_str()); r.e->setParam (P_hold, gate ? 2.f : 0.f); r.e->setParam (P_len, gate ? 8.f : .2f); r.e->noteOn (key, .8f); r.run (.1); if (gate) r.e->noteOff (key);
        else { Meter m; for (int i = 0; i < 9000; ++i) { r.runN (48); r.e->meter (m); if (! m.numEvents || m.ev[0].t >= 1) break; } } double s = 0; while (r.e->activeVoices() && s < 20) { r.runN (48); s += .001; } return s; };
    {   double w = 0; for (int key : { 60, 64, 67, 50 }) for (const char* m : { "stretch=1", "stretch=8" }) { const double g = after (m, key, true), e = after (m, key, false); w = std::max (w, std::fabs (g / e - 1)); } ok (w < .03, "GATE: the end after the key is the end of the way, for relatives and under STRETCH: %.1f %% apart at most", w * 100); }
    {   bool all = true; for (const char* h : { "hold=STAY len=.3", "hold=GATE len=8", "hold=ONE_SHOT len=.3" }) for (int n : { 16, 25, 32, 40 }) { Rig r ((std::string (BARE) + h).c_str()); for (int i = 0; i < n; ++i) r.e->noteOn (40 + i, .8f); r.runN (64); for (int i = 0; i < n; ++i) r.e->noteOff (40 + i); r.run (4); all = all && r.e->activeVoices() == 0; } ok (all, "up to 40 keys struck and let go within 1.3 ms: none is left sounding"); }
    {   Rig r (BARE "tune=0"); r.e->setParam (P_volume, specs()[P_volume].lo); r.e->noteOn (60, .8f); r.run (.5); const double p = peak (r.o.L, 4800); r.e->setParam (P_volume, -59); r.run (.5); ok (p == 0 && peak (r.o.L, 30000) > 1e-5 && formatParam (P_volume, -60) == "OFF" && formatParam (P_volume, -59) != "OFF", "VOLUME at its lowest is silence (%.1e) and says OFF; just above it there is sound", p); }
    //  the table: middles, curves and reading
    {   bool mid = true; int two = 0; for (int i = 0; i < NUM_PARAMS; ++i) { const Spec& s = specs()[i]; if (s.kind == Kind::Choice || s.kind == Kind::Int) continue; if (s.lo == -s.hi) { ++two; if (fromNorm (i, fromCc (i, 64)) != 0) { mid = false; std::printf ("    %s\n", s.id); } } if (fromCc (i, 0) != 0 || fromCc (i, 127) != 1) mid = false; for (int v = 1; v < 128; ++v) if (fromCc (i, v) <= fromCc (i, v - 1)) mid = false; } ok (mid && two >= 20, "a controller at 64 is exactly nothing on all %d two-sided controls, the ends are the ends, and it always rises", two);
        ok (fromNorm (P_travel, fromCc (P_travel, 64)) == 100 && std::fabs (fromNorm (P_bsize, fromCc (P_bsize, 64))) < 1e-5, "64 is TRAVEL 100 %% and BODY PITCH 0"); }
    {   ok (std::fabs (fromNorm (P_pamt, .5f)) < 1e-6 && fromNorm (P_pamt, 0) == -96 && fromNorm (P_famt, 1) == 96 && std::fabs (fromNorm (P_pamt, .75f) - 24) < 1e-4 && std::fabs (fromNorm (P_pamt, .25f) + 24) < 1e-4 && std::fabs (fromNorm (P_rpit, .1f) - .48f) < 1e-4, "PITCH and FILTER AMOUNT and RIPPLE PITCH are fine near nothing and keep their ends"); }
    {   int bad = 0, n = 0; for (int i = 0; i < NUM_PARAMS; ++i) if (specs()[i].kind != Kind::Choice) for (float a : { 0.f, .04f, .2f, .37f, .5f, .71f, .93f, 1.f }) for (float cur : { 0.f, 1.f }) { const float v = fromNorm (i, a); const std::string t = formatParam (i, v); float w = -1; ++n; if (! readParam (i, t.c_str(), fromNorm (i, cur), w) || formatParam (i, w) != t) { if (++bad < 4) std::printf ("    %s '%s' is read as %g\n", specs()[i].id, t.c_str(), w); } } ok (! bad, "every one of %d texts is read back as what it says, whatever the control shows", n);
        struct R { int i; const char* t; float now, want; } rs[] = { { P_len, "2", 8, 2 }, { P_len, "400", .8f, .4f }, { P_sdecay, "3", 2.8f, 3 }, { P_fcut, "2", 4000, 2000 }, { P_fcut, "300", 200, 300 }, { P_fcut, "300 Hz", 4000, 300 }, { P_front, "1.5", .0012f, .0015f }, { P_end, "1,5 s", .03f, 1.5f }, { P_bloss, "90ms", 2, .09f }, { P_gcol, "1.2k", 100, 1200 }, { P_elow, "1", 1200, 1000 }, { P_spre, "0.1 s", 12, 100 }, { P_stretch, "x4", 1, 4 }, { P_trim, "-3,5 dB", 0, -3.5f }, { P_volume, "-inf", 0, -60 }, { P_volume, "OFF", 0, -60 }, { P_pamt, "-7", 12, -7 }, { P_travel, "50 %", 100, 50 } };
        int wrong = 0; for (auto& r : rs) { float w = -1; if (! readParam (r.i, r.t, r.now, w) || std::fabs (w - r.want) > 1e-4f * std::max (1.f, std::fabs (r.want))) { ++wrong; std::printf ("    %s '%s' at %g is read as %g\n", specs()[r.i].id, r.t, r.now, w); } } float w; ok (! wrong && ! readParam (P_len, "long", 1, w) && ! readParam (P_len, "", 1, w), "a number without a unit is in the unit shown, a written unit wins, a word is refused"); }
}
int main (int c, char** v)
{
#ifdef PD_BREAKABLE
    pdBreak = c > 1 ? std::atoi (v[1]) : 0; if (c > 2) only = v[2];
#else
    if (c > 1) only = v[1];
#endif
    struct T { const char* n; void (*f)(); } t[] = { { "table", tTable }, { "alias", tAlias }, { "land", tLand }, { "throw", tThrow }, { "tails", tTails }, { "space", tSpace }, { "clicks", tClicks }, { "repeat", tRepeat }, { "filter", tFilter }, { "controls", tControls }, { "family", tFamily }, { "rift", tRift }, { "stretch", tStretch }, { "sounds", tSounds }, { "fuzz", tFuzz }, { "checked", tChecked }, { "cost", tCost } };
    for (auto& x : t) if (only.empty() || only == x.n) x.f();
    std::printf ("\n%d checks, %s\n", checks, fails ? (std::to_string (fails) + " FAILED").c_str() : "ALL CLEAR"); return fails ? 1 : 0;
}
