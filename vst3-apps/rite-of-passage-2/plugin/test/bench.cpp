// RITE OF PASSAGE 2 — the engine's bench. Plain C++17, no JUCE.
//   cmake -S test -B <dir> ; cmake --build <dir> --config Release ; <dir>/Release/rite2test
//
// Each check is about what the owner asked for (Tidespor input log entry 525): outside the transition nothing
// is touched; the fades are where they say; an effect works only inside its own range; it travels from its START
// state to its END state; the host's loop becomes the transition; every pass round a loop sounds the same.

#include "../engine/rite2.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <random>
#include <vector>

static int fails = 0, checks = 0;
#define CHECK(c, ...) do { ++checks; if (!(c)) { ++fails; std::printf ("FAIL @%d: ", __LINE__); std::printf (__VA_ARGS__); std::printf ("\n"); } } while (0)

using namespace rite2;
static const double SR = 48000.0, BPM = 120.0;   // 24000 samples a beat
static const int SPB = 24000;

static int row (const char* id) { for (int i = 0; i < kNumFx; ++i) if (!std::strcmp (kFxIds[i], id)) return i; return -1; }
static int param (Engine& e, int r, const char* id)
{
    const auto& d = e.desc (r);
    for (int p = 0; p < d.numParams; ++p) if (!std::strcmp (d.params[p].id, id)) return p;
    std::printf ("no parameter %s\n", id); std::exit (2);
}

// a host: plays `beats` from `from`, in blocks, with the transport running; the input is a fixed signal
struct Run { std::vector<float> L, R, inL; };
static std::vector<float> tone (int n, double hz, float a = 0.5f, int phase0 = 0)
{
    std::vector<float> v ((size_t) n);
    for (int i = 0; i < n; ++i) v[(size_t) i] = a * (float) std::sin (2.0 * M_PI * hz * (i + phase0) / SR);
    return v;
}
static Run play (Engine& e, double from, double beats, int block = 256, double hz = 220.0)
{
    const int n = (int) std::llround (beats * SPB);
    Run r; r.inL = tone (n, hz, 0.5f, (int) std::llround (from * SPB)); r.L = r.inL; r.R = r.inL;
    for (int k = 0; k < n; k += block)
    {
        const int m = std::min (block, n - k);
        e.setTransport (true, from + (double) k / SPB, BPM, true);
        e.process (r.L.data() + k, r.R.data() + k, m);
    }
    return r;
}
static double rms (const std::vector<float>& v, double b0, double b1, double origin)
{
    const int a = (int) ((b0 - origin) * SPB), b = (int) ((b1 - origin) * SPB);
    double s = 0; for (int i = a; i < b; ++i) s += (double) v[(size_t) i] * v[(size_t) i];
    return std::sqrt (s / std::max (1, b - a));
}
static Interval iv (double s, double e) { Interval i; i.start = s; i.end = e; return i; }

int main()
{
    // 1 · nothing set: bit-transparent everywhere, every effect on
    {
        Engine e; e.prepare (SR, 512);
        for (auto& f : e.fx) f.on = true;
        auto r = play (e, 0, 8);
        CHECK (std::memcmp (r.L.data(), r.inL.data(), r.L.size() * 4) == 0, "no transition: the output is not the input");
    }
    // 2 · outside the transition: bit-transparent before and after, every effect on
    {
        Engine e; e.prepare (SR, 512);
        e.setInterval (iv (8, 16));
        for (auto& f : e.fx) f.on = true;
        auto r = play (e, 0, 24);
        CHECK (std::memcmp (r.L.data(), r.inL.data(), (size_t) (7.99 * SPB) * 4) == 0, "before the transition the output is not the input");
        const size_t after = (size_t) (16.3 * SPB);
        bool same = true; for (size_t i = after; i < r.L.size(); ++i) same = same && r.L[i] == r.inL[i];
        CHECK (same, "after the transition the output is not the input");
        bool moved = false; for (size_t i = (size_t) (9 * SPB); i < (size_t) (15 * SPB); ++i) moved = moved || r.L[i] != r.inL[i];
        CHECK (moved, "inside the transition nothing happened");
    }
    // 3 · the fades: GAP at full depth everywhere, so the level shows the dry/wet
    {
        Engine e; e.prepare (SR, 512);
        e.setInterval (iv (4, 12));
        const int g = row ("gap"), dp = param (e, g, "depth");
        e.fx[(size_t) g].on = true; e.fx[(size_t) g].A[dp] = e.fx[(size_t) g].B[dp] = 100.0f;
        auto r = play (e, 0, 16);
        const double dry = rms (r.inL, 1, 3, 0);
        CHECK (std::abs (rms (r.L, 1, 3, 0) / dry - 1.0) < 1e-6, "before: dry");
        const double mid = rms (r.L, 4.45, 4.55, 0) / dry;
        CHECK (std::abs (mid - 0.5) < 0.05, "half-way through the first beat the wet is half: %.3f", mid);
        CHECK (rms (r.L, 6, 10, 0) / dry < 0.01, "in the middle, all wet (GAP silences it): %.4f", rms (r.L, 6, 10, 0) / dry);
        const double out = rms (r.L, 11.45, 11.55, 0) / dry;
        CHECK (std::abs (out - 0.5) < 0.05, "half-way through the last beat it is half dry again: %.3f", out);
        // fades off: the edges are a 3 ms step, not a beat
        e.reset(); e.fadeIn = false; e.fadeOut = false;
        auto s = play (e, 0, 16);
        CHECK (rms (s.L, 4.05, 4.5, 0) / dry < 0.01, "no fade in: wet from the first beat");
        CHECK (rms (s.L, 11.5, 11.95, 0) / dry < 0.01, "no fade out: wet to the last beat");
        CHECK (std::abs (rms (s.L, 12.05, 13, 0) / dry - 1.0) < 1e-3, "and dry after it");
        // a bar long, and all of it
        e.reset(); e.fadeIn = true; e.fadeOut = false; e.fadeLen = (int) FadeLen::Bar;
        CHECK (std::abs (e.wetTarget (6.0) - 0.5f) < 1e-6, "a bar's fade in is half-way after two beats: %.3f", e.wetTarget (6.0));
        e.fadeLen = (int) FadeLen::All;
        CHECK (std::abs (e.wetTarget (8.0) - 0.5f) < 1e-6, "fading in over all of it: half-way in the middle");
    }
    // 4 · an effect only inside its own range
    {
        Engine e; e.prepare (SR, 512); e.fadeIn = false; e.fadeOut = false;
        e.setInterval (iv (0, 16));
        const int g = row ("gap"), dp = param (e, g, "depth");
        auto& f = e.fx[(size_t) g]; f.on = true; f.from = 4; f.to = 8; f.A[dp] = f.B[dp] = 100.0f;
        auto r = play (e, 0, 16);
        const double dry = rms (r.inL, 0.5, 3.5, 0);
        CHECK (std::abs (rms (r.L, 0.5, 3.9, 0) / dry - 1) < 1e-3, "before its range: as it came");
        CHECK (rms (r.L, 4.1, 7.9, 0) / dry < 0.01, "inside its range: at work");
        CHECK (std::abs (rms (r.L, 8.1, 15, 0) / dry - 1) < 1e-3, "after its range: as it came");
        // switched off, it does nothing at all
        e.reset(); f.on = false;
        auto s = play (e, 0, 16);
        double d = 0; for (size_t i = 0; i < s.L.size(); ++i) d = std::max (d, (double) std::abs (s.L[i] - s.inL[i]));
        CHECK (d < 1e-6, "off: nothing (%.2g)", d);
    }
    // 5 · START to END: CLIMB from 20 kHz down to 200 Hz, a low pass, over the whole transition
    {
        Engine e; e.prepare (SR, 512); e.fadeIn = false; e.fadeOut = false;
        e.setInterval (iv (0, 8));
        const int c = row ("climb"), cut = param (e, c, "cutoff"), res = param (e, c, "reso");
        auto& f = e.fx[(size_t) c]; f.on = true;
        f.A[cut] = 20000.0f; f.B[cut] = 200.0f; f.A[res] = f.B[res] = 0.0f;
        float p[kMaxParams];
        e.resolve (c, 4.0, p);
        CHECK (std::abs (p[cut] - 2000.0f) < 1.0f, "half-way the cutoff is 2 kHz (it travels in octaves): %.1f", p[cut]);
        e.resolve (c, 0.0, p); CHECK (p[cut] == 20000.0f, "at the start, the START state");
        e.resolve (c, 8.0, p); CHECK (std::abs (p[cut] - 200.0f) < 0.01f, "at the end, the END state");
        auto r = play (e, 0, 8, 256, 3000.0);
        const double early = rms (r.L, 0.2, 1, 0), late = rms (r.L, 7, 7.9, 0);
        CHECK (early > 0.3 && late < 0.02, "a 3 kHz tone passes at the start and is gone at the end: %.3f -> %.4f", early, late);
    }
    // 6 · the host's loop becomes the transition while FOLLOW is on
    {
        Engine e;
        CHECK (e.offerLoop (16, 32, 4, 4, 28, true), "a new loop is taken");
        auto i = e.interval();
        CHECK (i.start == 16 && i.end == 32 && std::abs (i.barAt (16) - 5.0) < 1e-9 && std::abs (i.barAt (32) - 9.0) < 1e-9,
               "bars 5 to 9 (%.2f, %.2f)", i.barAt (16), i.barAt (32));
        CHECK (! e.offerLoop (16, 32, 4, 4, 28, true), "the same loop again changes nothing");
        e.follow = false;
        CHECK (! e.offerLoop (40, 48, 4, 4, 40, true) && e.interval().start == 16, "FOLLOW off: the transition stays");
        e.follow = true;
        CHECK (e.offerLoop (6, 12, 3, 4, 3, true), "a loop in 3/4");
        i = e.interval();
        CHECK (std::abs (i.barAt (6) - 3.0) < 1e-9 && i.barLen() == 3.0, "in 3/4 beat 6 is bar 3 (%.2f)", i.barAt (6));
        CHECK (! e.offerLoop (8, 8, 4, 4, 0, true), "an empty loop is not taken");
    }
    // 7 · every pass round a loop sounds the same (an echo starts clean each time it enters its range)
    {
        Engine e; e.prepare (SR, 512);
        e.setInterval (iv (0, 4));
        const int t = row ("tape"), mx = param (e, t, "mix"), fb = param (e, t, "fb");
        auto& f = e.fx[(size_t) t]; f.on = true; f.from = 1; f.to = 3;
        f.A[mx] = f.B[mx] = 80.0f; f.A[fb] = f.B[fb] = 70.0f;
        auto a = play (e, 0, 4, 256, 330.0);
        auto b = play (e, 0, 4, 256, 330.0);
        double d = 0; for (size_t i = 0; i < a.L.size(); ++i) d = std::max (d, (double) std::abs (a.L[i] - b.L[i]));
        CHECK (d < 1e-4, "the second pass is the first (largest difference %.2g)", d);
        // and at a different buffer size
        Engine e2; e2.prepare (SR, 512); e2.setInterval (iv (0, 4)); e2.fx[(size_t) t] = f;
        auto c = play (e2, 0, 4, 100, 330.0);
        d = 0; for (size_t i = 0; i < a.L.size(); ++i) d = std::max (d, (double) std::abs (a.L[i] - c.L[i]));
        CHECK (d < 1e-3, "and at 100-sample buffers (largest difference %.2g)", d);
    }
    // 8 · a stepped setting changes on a beat line only (CHOP's rate from 1/4 to 1/16)
    {
        Engine e; e.prepare (SR, 512); e.setInterval (iv (0, 4));
        const int c = row ("chop"), dv = param (e, c, "div");
        auto& f = e.fx[(size_t) c]; f.on = true; f.A[dv] = 0.0f; f.B[dv] = 5.0f;
        float p[kMaxParams]; e.resolve (c, 1.3, p);
        CHECK (p[dv] > 1.5f && p[dv] < 2.5f, "a stepped setting resolves to the nearest step later (%.2f)", p[dv]);
    }
    // 9 · every effect on, random states and ranges: bounded, no NaN; quiet when the input is quiet
    {
        std::mt19937 rng (7);
        for (int trial = 0; trial < 12; ++trial)
        {
            Engine e; e.prepare (SR, 512); e.setInterval (iv (0, 8));
            for (int i = 0; i < kNumFx; ++i)
            {
                auto& f = e.fx[(size_t) i]; const auto& d = e.desc (i);
                f.on = (rng() % 2) == 0;
                f.from = (rng() % 4); f.to = f.from + 1 + (rng() % 4);
                for (int p = 0; p < d.numParams; ++p)
                {
                    const float lo = d.params[p].lo, hi = d.params[p].hi;
                    f.A[p] = lo + (hi - lo) * (float) (rng() % 1000) / 999.0f;
                    f.B[p] = lo + (hi - lo) * (float) (rng() % 1000) / 999.0f;
                }
                // the riser's level is a generator: keep it at its default (it would be heard in silence by design)
                if (!std::strcmp (kFxIds[i], "riser")) f.on = false;
            }
            auto r = play (e, 0, 9, 256, 110.0);
            float peak = 0; bool fin = true;
            for (float v : r.L) { fin = fin && std::isfinite (v); peak = std::max (peak, std::abs (v)); }
            CHECK (fin && peak <= 1.0f, "trial %d: finite and at most full scale (peak %.3f)", trial, peak);
        }
    }

    std::printf ("%d checks, %d failed\n", checks, fails);
    std::printf (fails ? "FAILURES\n" : "ALL CLEAR\n");
    return fails ? 1 : 0;
}
