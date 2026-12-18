// MIX MASTER - the limiter's bench. Every guarantee in mm_limiter.h is
// measured here; each check fails when the guarantee is broken (proven by
// the --break run, which detunes the design and must FAIL).
//
//   mmlimtest            run every check
//   mmlimtest --break    the same with the look-ahead cut to 1 sample and the
//                        hold to 1 ms: the ceiling and bass checks must fail

#include "../engine/mm_limiter.h"

#include <chrono>
#include <cstdio>
#include <cstring>
#include <vector>

using namespace mm;
static int checks = 0, failures = 0;
#define CHECK(cond, ...) do { ++checks; if (!(cond)) { ++failures; std::printf ("  FAIL: "); std::printf (__VA_ARGS__); std::printf ("\n"); } } while (0)

namespace
{
    constexpr double PI = 3.14159265358979323846, fs = 48000.0;
    inline double db (double x) { return 20.0 * std::log10 (std::max (1e-30, x)); }
    struct St { std::vector<float> L, R; int n() const { return (int) L.size(); } };
    St mono (const std::vector<float>& v) { return { v, v }; }

    double gLook = 3.0, gHold = 22.0;       // --break detunes these
    St run (const St& in, bool on, double ceil, double gain, double rel, bool tp = true, int block = 256, std::vector<double>* gr = nullptr)
    {
        Limiter lim; lim.prepare (fs, gLook, gHold);
        St o = in;
        for (int s = 0; s < in.n(); s += block)
        {
            const int m = std::min (block, in.n() - s);
            float* ch[2] = { o.L.data() + s, o.R.data() + s };
            lim.process (ch, 2, m, on, ceil, gain, rel, tp);
            if (gr) gr->push_back (lim.gainReductionDb());
        }
        return o;
    }

    //  the true peak of a vector by a 16x sinc reconstruction (an independent
    //  measure, finer than the detector's 4x)
    double truePeak16 (const std::vector<float>& x, int a, int b)
    {
        double best = 0.0;
        for (int i = a; i < b; ++i)
            for (int ph = 0; ph < 16; ++ph)
            {
                double y = 0.0;
                for (int j = -24; j <= 24; ++j)
                {
                    const int k = i + j; if (k < 0 || k >= (int) x.size()) continue;
                    const double t = j - ph / 16.0;
                    const double sinc = std::fabs (t) < 1e-12 ? 1.0 : std::sin (PI * t) / (PI * t);
                    const double r = t / 24.0;
                    y += x[(size_t) k] * sinc * (r * r < 1.0 ? 0.5 * (1 + std::cos (PI * r)) : 0.0);
                }
                best = std::max (best, std::fabs (y));
            }
        return best;
    }

    double amp (const std::vector<float>& x, int a, int len, double f)
    {
        double re = 0, im = 0;
        for (int i = 0; i < len; ++i) { const double w = 2 * PI * f * (a + i) / fs; re += x[(size_t) (a + i)] * std::cos (w); im += x[(size_t) (a + i)] * std::sin (w); }
        return 2.0 * std::sqrt (re * re + im * im) / len;
    }

    //  a sine whose samples never reach its peak: fs/4 at 45 degrees peaks at
    //  0.7071 of its true peak - the classic inter-sample case
    std::vector<float> isp (double seconds, double tpLin)
    {
        std::vector<float> v ((size_t) (seconds * fs));
        for (size_t i = 0; i < v.size(); ++i) v[i] = (float) (tpLin * std::sin (2 * PI * (fs / 4) * i / fs + PI / 4));
        return v;
    }
    std::vector<float> sine (double seconds, double f, double a) { std::vector<float> v ((size_t) (seconds * fs)); for (size_t i = 0; i < v.size(); ++i) v[i] = (float) (a * std::sin (2 * PI * f * i / fs)); return v; }
    std::vector<float> noise (double seconds, double a, unsigned seed) { std::vector<float> v ((size_t) (seconds * fs)); unsigned s = seed; for (auto& x : v) { s = s * 1664525u + 1013904223u; x = (float) (a * (((s >> 8) & 0xFFFFFF) / 8388608.0 - 1.0)); } return v; }
}

int main (int argc, char** argv)
{
    const bool brk = argc > 1 && std::strcmp (argv[1], "--break") == 0;
    std::printf ("MIX MASTER limiter bench%s\n", brk ? " (DELIBERATELY BROKEN: look-ahead 1 sample, hold 1 ms)" : "");
    if (brk) { gLook = 1000.0 / fs; gHold = 1.0; }
    Limiter probe; probe.prepare (fs, gLook, gHold);
    const int D = probe.latency();
    std::printf ("  latency %d samples (%.2f ms)\n", D, 1000.0 * D / fs);

    //  the detector: fs/4 at 45 degrees, sample peak 0.7071, true peak 1.0
    {
        TruePeak4x tp; double best = 0; const auto x = isp (0.1, 1.0);
        for (size_t i = 0; i < x.size(); ++i) best = std::max (best, tp.push (x[i]));
        //  a 4-phase detector can only under-read between its phases and over-read by
        //  its interpolator's ripple; BS.1770-4 allows +0.55 / -0.4 dB - this one is tighter
        CHECK (db (best) > -0.2 && db (best) < 0.15, "4x detector reads %.3f dBTP on a 0 dBTP signal", db (best));
        std::printf ("  the 4x detector on a 0 dBTP inter-sample peak: %+.3f dB (sample peak would read %.2f)\n", db (best), db (0.7071));
    }

    //  off: the input delayed by D, bit for bit
    {
        const auto in = mono (noise (1.0, 0.9, 3));
        const auto o = run (in, false, -1.0, 6.0, 100.0);
        bool exact = true;
        for (int i = D; i < in.n(); ++i) exact &= o.L[(size_t) i] == in.L[(size_t) (i - D)];
        CHECK (exact, "off is not the input delayed by D");
        //  on but never reached: also exact
        const auto in2 = mono (noise (1.0, 0.2, 4));
        const auto o2 = run (in2, true, -1.0, 0.0, 100.0);
        bool ex2 = true;
        for (int i = D; i < in2.n(); ++i) ex2 &= o2.L[(size_t) i] == in2.L[(size_t) (i - D)];
        CHECK (ex2, "below the ceiling is not bit-exact");
        std::printf ("  off, and on-but-untouched: the input delayed %d samples, bit for bit\n", D);
    }

    //  the ceiling, true-peak material, at several ceilings and drives
    {
        double worstOver = -99.0;
        for (double ceil : { -1.0, -0.3, -3.0 })
            for (double over : { 1.0, 6.0, 12.0 })
            {
                const auto in = mono (isp (1.0, std::pow (10.0, (ceil + over) / 20.0)));
                const auto o = run (in, true, ceil, 0.0, 100.0);
                const double tp = truePeak16 (o.L, 4800, in.n() - 100);
                worstOver = std::max (worstOver, db (tp) - ceil);
            }
        const double lim = 0.05;
        CHECK (worstOver < lim, "true peak over the ceiling by %.3f dB", worstOver);
        std::printf ("  inter-sample peaks 1-12 dB over ceilings of -0.3 / -1 / -3 dBTP: output true peak at most %+.3f dB against the ceiling\n", worstOver);
        //  and what sample-peak detection would do on the same material
        const auto in = mono (isp (1.0, std::pow (10.0, (-1.0 + 6.0) / 20.0)));
        const auto o = run (in, true, -1.0, 0.0, 100.0, false);
        std::printf ("  (the same with SAMPLE-peak detection: %+.2f dB over - the true-peak detector is for this)\n", db (truePeak16 (o.L, 4800, in.n() - 100)) + 1.0);
    }

    //  bursts: a transient 12 dB over, inside quiet material, must not pass
    {
        auto v = noise (2.5, 0.05, 9);
        for (int k = 0; k < 4; ++k) { const int t0 = (int) ((0.2 + 0.5 * k) * fs); for (int i = 0; i < 40; ++i) v[(size_t) (t0 + i)] = (float) (3.5 * std::sin (2 * PI * 3000.0 * i / fs)); }
        const auto in = mono (v);
        const auto o = run (in, true, -1.0, 0.0, 60.0);
        const double tp = truePeak16 (o.L, D, in.n() - 100);
        CHECK (db (tp) < -0.95, "a burst passed: %.3f dBTP", db (tp));
        //  and the quiet material between bursts is back within the release
        const int q = (int) (0.2 * fs) + 40 + D + (int) (0.25 * fs);
        double e = 0, e0 = 0; for (int i = q; i < q + 2000; ++i) { e += o.L[(size_t) i] * o.L[(size_t) i]; e0 += in.L[(size_t) (i - D)] * in.L[(size_t) (i - D)]; }
        CHECK (std::fabs (db (std::sqrt (e / e0))) < 0.2, "quiet material %.2f dB down 250 ms after a burst", db (std::sqrt (e / e0)));
        std::printf ("  3 kHz bursts 12 dB over inside quiet noise: output %.3f dBTP; the noise is back within %.2f dB 250 ms later\n", db (tp), db (std::sqrt (e / e0)));
    }

    //  BASS: a sustained 30 / 40 / 60 Hz note 10 dB over the ceiling - the gain
    //  must be CONSTANT (no distortion), and the output at the ceiling
    for (double f : { 30.0, 40.0, 60.0 })
    {
        const auto in = mono (sine (3.0, f, std::pow (10.0, 9.0 / 20.0)));
        const auto o = run (in, true, -1.0, 0.0, 200.0);
        const int a = (int) (1.5 * fs), len = (int) (1.0 * fs);
        const double h3 = db (amp (o.L, a, len, 3 * f) / amp (o.L, a, len, f)), h2 = db (amp (o.L, a, len, 2 * f) / amp (o.L, a, len, f));
        const double tp = db (truePeak16 (o.L, a, a + 4000));
        CHECK (h3 < -80.0 && h2 < -80.0, "%.0f Hz 10 dB over: 2nd %.1f, 3rd %.1f dB", f, h2, h3);
        CHECK (std::fabs (tp + 1.0) < 0.1, "%.0f Hz: output %.2f dBTP for a -1 ceiling", f, tp);
        std::printf ("  a %2.0f Hz note 10 dB over the ceiling: 2nd harmonic %.1f dB, 3rd %.1f dB, output %.2f dBTP\n", f, h2, h3, tp);
    }

    //  the GAIN knob: +6 dB drive, measured, and the fades click-free
    {
        const auto in = mono (sine (1.0, 1000.0, 0.1));
        const auto o = run (in, true, -1.0, 6.0, 100.0);
        const double g = db (amp (o.L, 24000, 24000, 1000.0) / amp (in.L, 24000, 24000, 1000.0));
        CHECK (std::fabs (g - 6.0) < 0.01, "GAIN +6 measured %.3f", g);
        //  switching on and off under a tone over the ceiling: the broadband
        //  energy around the switch against the louder steady state
        auto x = sine (2.0, 200.0, 1.5);
        St on = mono (x), sw = mono (x);
        Limiter l1, l2; l1.prepare (fs, gLook, gHold); l2.prepare (fs, gLook, gHold);
        for (int s = 0; s < on.n(); s += 256)
        {
            float* c1[2] = { on.L.data() + s, on.R.data() + s }; float* c2[2] = { sw.L.data() + s, sw.R.data() + s };
            l1.process (c1, 2, 256, true, -1.0, 0.0, 100.0);
            l2.process (c2, 2, 256, s >= (int) fs, -1.0, 0.0, 100.0);
        }
        auto hf = [] (const std::vector<float>& v, int a, int b) { double e = 0; for (int i = a; i < b; ++i) { const double d = v[(size_t) i] - 2.0 * v[(size_t) i - 1] + v[(size_t) i - 2]; e += d * d; } return e; };
        const int s0 = (int) fs;
        const double ratio = hf (sw.L, s0 - 256, s0 + 2400) / std::max (hf (on.L, s0 - 256, s0 + 2400), hf (sw.L, s0 + 48000 - 2656, s0 + 48000));
        CHECK (ratio < 1.5, "switching on under 3.5 dB over: %.2fx the broadband energy", ratio);
        std::printf ("  GAIN +6: %.3f dB; switched on under a loud tone: %.2fx the steady broadband energy\n", g, ratio);
    }

    //  block size independence: 1 / 64 / 1024 give the same output
    {
        const auto in = mono (noise (0.5, 1.2, 5));
        const auto a = run (in, true, -1.0, 0.0, 80.0, true, 1), b = run (in, true, -1.0, 0.0, 80.0, true, 1024);
        CHECK (std::memcmp (a.L.data(), b.L.data(), in.L.size() * 4) == 0, "block size changes the output");
        std::printf ("  block size 1 and 1024: identical output\n");
    }

    //  cost
    {
        auto v = noise (10.0, 0.8, 11); St in = mono (v);
        Limiter lim; lim.prepare (fs);
        const auto t0 = std::chrono::high_resolution_clock::now();
        for (int s = 0; s < in.n(); s += 256) { float* ch[2] = { in.L.data() + s, in.R.data() + s }; lim.process (ch, 2, 256, true, -1.0, 3.0, 100.0); }
        const double pct = 10.0 * std::chrono::duration<double> (std::chrono::high_resolution_clock::now() - t0).count();
        CHECK (pct < 3.0, "cost %.2f %%", pct);
        std::printf ("  cost: %.2f %% of one core (stereo, limiting)\n", pct);
    }

    std::printf ("\n%d checks - %s\n", checks, failures == 0 ? "ALL CLEAR" : "FAILURES");
    return failures == 0 ? 0 : 1;
}
