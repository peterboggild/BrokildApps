// BUS STRIP - the offline bench. Every claim the engine makes is measured
// here, on real audio rendered through the real engine (no JUCE).
//
//   bstest            run every check
//   bstest --levels   print each preset's loudness change (for levelling them)
//   bstest --cpu      the cost only

#include "../engine/bs_engine.h"
#include "../engine/bs_buses.h"
#include "../engine/bs_listen.h"
#include "materials.h"

#include <chrono>
#include <complex>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
#if defined(_M_X64) || defined(__x86_64__)
 #include <xmmintrin.h>
 #include <pmmintrin.h>
#endif

using namespace bs;

static int checks = 0, failures = 0;
#define CHECK(cond, ...) do { ++checks; if (!(cond)) { ++failures; std::printf ("  FAIL: "); std::printf (__VA_ARGS__); std::printf ("\n"); } } while (0)

namespace
{
    constexpr double PI = 3.14159265358979323846;
    inline double db (double x) { return 20.0 * std::log10 (std::max (1e-30, x)); }

    struct Rng { unsigned s; explicit Rng (unsigned v) : s (v) {} double next() { s = s * 1664525u + 1013904223u; return ((s >> 8) & 0xFFFFFF) / 8388608.0 - 1.0; } };

    struct Stereo { std::vector<float> L, R; int n() const { return (int) L.size(); } };

    //  a rock drum loop at 120 BPM: kick, snare, hats, a little room - stereo
    Stereo drumLoop (double fs, double seconds, double gain)
    {
        const int n = (int) (seconds * fs);
        Stereo s; s.L.assign ((size_t) n, 0.0f); s.R.assign ((size_t) n, 0.0f);
        Rng r (777);
        const double beat = 0.5;                         // 120 BPM
        std::vector<double> roomL ((size_t) n, 0.0), roomR ((size_t) n, 0.0);
        auto add = [&] (int at, double l, double rr) { if (at >= 0 && at < n) { s.L[(size_t) at] += (float) l; s.R[(size_t) at] += (float) rr; } };
        for (int b = 0; b < (int) (seconds / beat); ++b)
        {
            const int t0 = (int) (b * beat * fs);
            const bool kick = (b % 4 == 0) || (b % 4 == 2) || (b % 8 == 3);
            const bool snare = (b % 4 == 1) || (b % 4 == 3);
            if (kick)
            {
                double ph = 0.0;
                for (int i = 0; i < (int) (0.45 * fs); ++i)
                {
                    const double t = i / fs;
                    const double f = 50.0 + 100.0 * std::exp (-t / 0.03);
                    ph += 2 * PI * f / fs;
                    const double v = 0.55 * std::exp (-t / 0.18) * std::sin (ph) + 0.15 * std::exp (-t / 0.003) * r.next();
                    add (t0 + i, v, v);
                }
            }
            if (snare)
            {
                double ph = 0.0;
                for (int i = 0; i < (int) (0.35 * fs); ++i)
                {
                    const double t = i / fs;
                    ph += 2 * PI * 190.0 / fs;
                    const double v = 0.30 * std::exp (-t / 0.06) * std::sin (ph) + 0.28 * std::exp (-t / 0.09) * r.next();
                    add (t0 + i, v * 1.05, v * 0.95);
                }
            }
            for (int h = 0; h < 2; ++h)                    // eighths
            {
                const int th = t0 + (int) (h * 0.5 * beat * fs);
                double hp = 0.0, prev = 0.0;
                for (int i = 0; i < (int) (0.08 * fs); ++i)
                {
                    const double t = i / fs;
                    const double w = r.next();
                    hp = 0.6 * (hp + w - prev); prev = w;  // crude high-pass
                    const double v = 0.12 * std::exp (-t / 0.025) * hp;
                    add (th + i, v * 0.6, v * 1.3);
                }
            }
        }
        //  a short room: two decorrelated decaying noise tails driven by the dry
        double eL = 0.0, eR = 0.0;
        const double dec = std::exp (-1.0 / (0.25 * fs));
        for (int i = 0; i < n; ++i)
        {
            const double d = 0.5 * (std::fabs (s.L[(size_t) i]) + std::fabs (s.R[(size_t) i]));
            eL = std::max (d, eL * dec); eR = std::max (d, eR * dec);
            roomL[(size_t) i] = 0.05 * eL * r.next(); roomR[(size_t) i] = 0.05 * eR * r.next();
        }
        for (int i = 0; i < n; ++i)
        {
            s.L[(size_t) i] = (float) ((s.L[(size_t) i] + roomL[(size_t) i]) * gain);
            s.R[(size_t) i] = (float) ((s.R[(size_t) i] + roomR[(size_t) i]) * gain);
        }
        return s;
    }

    //  a second judge, unlike the first: half-time at 90 BPM, a ride on the
    //  eighths, ghost notes on the snare, a longer room
    Stereo halfTime (double fs, double seconds)
    {
        const int n = (int) (seconds * fs);
        Stereo s; s.L.assign ((size_t) n, 0.0f); s.R.assign ((size_t) n, 0.0f);
        Rng r (31337);
        const double beat = 60.0 / 90.0;
        for (int b = 0; b < (int) (seconds / beat); ++b)
        {
            const int t0 = (int) (b * beat * fs);
            const bool kick = b % 4 == 0 || b % 8 == 5, snare = b % 4 == 2, ghost = b % 4 == 3;
            double kp = 0.0, sp = 0.0, rp = 0.0;
            for (int i = 0; i < (int) (beat * fs) && t0 + i < n; ++i)
            {
                const double t = i / fs;
                double l = 0.0, rr = 0.0;
                if (kick) { kp += 2 * PI * (42.0 + 70.0 * std::exp (-t / 0.05)) / fs; const double v = 0.7 * std::exp (-t / 0.3) * std::sin (kp); l += v; rr += v; }
                if (snare || ghost)
                {
                    sp += 2 * PI * 175.0 / fs;
                    const double a = snare ? 1.0 : 0.18;
                    const double v = a * (0.25 * std::exp (-t / 0.08) * std::sin (sp) + 0.35 * std::exp (-t / 0.14) * r.next());
                    l += v; rr += v;
                }
                const double tr = std::fmod (t, 0.5 * beat);
                rp += 2 * PI * 5100.0 / fs;
                const double ride = 0.06 * std::exp (-tr / 0.25) * (0.6 * std::sin (rp) + 0.4 * r.next());
                l += 0.7 * ride; rr += 1.3 * ride;
                s.L[(size_t) (t0 + i)] += (float) l; s.R[(size_t) (t0 + i)] += (float) rr;
            }
        }
        double eL = 0.0, eR = 0.0;
        const double dec = std::exp (-1.0 / (0.6 * fs));
        for (int i = 0; i < n; ++i)
        {
            const double d = 0.5 * (std::fabs (s.L[(size_t) i]) + std::fabs (s.R[(size_t) i]));
            eL = std::max (d, eL * dec); eR = std::max (d, eR * dec);
            s.L[(size_t) i] += (float) (0.06 * eL * r.next()); s.R[(size_t) i] += (float) (0.06 * eR * r.next());
        }
        return s;
    }

    Stereo sine (double fs, double seconds, double f, double amp, double phase = 0.0)
    {
        const int n = (int) (seconds * fs);
        Stereo s; s.L.resize ((size_t) n); s.R.resize ((size_t) n);
        for (int i = 0; i < n; ++i)
        {
            const float v = (float) (amp * std::sin (2 * PI * f * i / fs + phase));
            s.L[(size_t) i] = v; s.R[(size_t) i] = v;
        }
        return s;
    }

    //  render through a fresh engine in blocks
    Stereo run (const Params& p, const Stereo& in, double fs, int block = 256, std::vector<float>* gr = nullptr)
    {
        auto e = std::make_unique<Engine>();
        e->prepare (fs, block);
        Stereo o = in;
        if (gr) gr->assign ((size_t) in.n(), 0.0f);
        for (int s = 0; s < in.n(); s += block)
        {
            const int m = std::min (block, in.n() - s);
            float* ch[2] = { o.L.data() + s, o.R.data() + s };
            e->setGrTrace (gr ? gr->data() + s : nullptr);
            e->process (p, ch, 2, m);
        }
        return o;
    }

    double rms (const std::vector<float>& v, int a, int b)
    {
        double s = 0.0;
        for (int i = a; i < b; ++i) s += (double) v[(size_t) i] * v[(size_t) i];
        return std::sqrt (s / std::max (1, b - a));
    }

    //  amplitude of frequency f in x[a, a+len) (Goertzel-free: direct correlation)
    double ampAt (const std::vector<float>& x, int a, int len, double f, double fs)
    {
        double re = 0.0, im = 0.0;
        for (int i = 0; i < len; ++i)
        {
            const double w = 2 * PI * f * (a + i) / fs;
            re += x[(size_t) (a + i)] * std::cos (w); im += x[(size_t) (a + i)] * std::sin (w);
        }
        return 2.0 * std::sqrt (re * re + im * im) / len;
    }

    //  in-place radix-2 FFT
    void fft (std::vector<std::complex<double>>& a)
    {
        const size_t n = a.size();
        for (size_t i = 1, j = 0; i < n; ++i)
        {
            size_t bit = n >> 1;
            for (; j & bit; bit >>= 1) j ^= bit;
            j ^= bit;
            if (i < j) std::swap (a[i], a[j]);
        }
        for (size_t len = 2; len <= n; len <<= 1)
        {
            const double ang = -2 * PI / (double) len;
            const std::complex<double> wl (std::cos (ang), std::sin (ang));
            for (size_t i = 0; i < n; i += len)
            {
                std::complex<double> w (1.0, 0.0);
                for (size_t j = 0; j < len / 2; ++j)
                {
                    const auto u = a[i + j], v = a[i + j + len / 2] * w;
                    a[i + j] = u + v; a[i + j + len / 2] = u - v;
                    w *= wl;
                }
            }
        }
    }

    //  alias energy below 20 kHz relative to the fundamental, for a
    //  bin-centred sine (rectangular window, exact for a periodic steady state)
    double aliasDb (const std::vector<float>& y, int start, int N, int k, double fs)
    {
        std::vector<std::complex<double>> a ((size_t) N);
        for (int i = 0; i < N; ++i) a[(size_t) i] = y[(size_t) (start + i)];
        fft (a);
        const double fund = std::norm (a[(size_t) k]);
        double alias = 0.0;
        const int top = (int) (20000.0 / fs * N);
        for (int b = 1; b < std::min (top, N / 2); ++b)
        {
            if (b % k == 0) continue;            // a harmonic
            alias += std::norm (a[(size_t) b]);
        }
        return 10.0 * std::log10 (std::max (1e-300, alias / std::max (1e-300, fund)));
    }

    double hfEnergy (const std::vector<float>& x, int a, int b)
    {
        //  energy of the second difference: a click is broadband, a 200 Hz tone barely registers
        double e = 0.0;
        for (int i = std::max (2, a); i < b; ++i)
        {
            const double d = (double) x[(size_t) i] - 2.0 * x[(size_t) i - 1] + x[(size_t) i - 2];
            e += d * d;
        }
        return e;
    }

    Params neutral() { Params p; return p; }
}

// =============================================================================
static void testOversampler()
{
    std::printf ("oversampling half-bands\n");
    const auto& H = HalfBandSet::get();
    std::printf ("  coefficients per stage: %d / %d / %d / %d (designed for %.0f dB)\n",
                 (int) H.s[0].size(), (int) H.s[1].size(), (int) H.s[2].size(), (int) H.s[3].size(), HalfBandSet::kStopDb);

    for (double fs : { 44100.0, 48000.0 })
        for (int F : { 2, 4, 8, 16 })
        {
            //  passband: up then down, a sine's amplitude must survive
            double worst = 0.0;
            for (double f : { 50.0, 1000.0, 5000.0, 10000.0, 15000.0, 18000.0, 20000.0 })
            {
                Oversampler o; o.setFactor (F);
                const int n = (int) (0.2 * fs);
                std::vector<float> y ((size_t) n);
                double buf[Oversampler::kMaxFactor];
                for (int i = 0; i < n; ++i)
                {
                    o.upsample (std::sin (2 * PI * f * i / fs), buf);
                    y[(size_t) i] = (float) o.downsample (buf);
                }
                const int a = n / 2, len = n / 2;
                worst = std::max (worst, std::fabs (db (ampAt (y, a, len, f, fs))));
            }
            CHECK (worst < 0.01, "%dx at %.0f: passband up to 20 kHz off by %.4f dB", F, fs, worst);
            std::printf ("  %dx at %.1f kHz: passband to 20 kHz within %.4f dB\n", F, fs / 1000.0, worst);
        }

    //  the downsampler's rejection: a high-rate tone that would fold into the
    //  audible band, measured where it folds to
    {
        const double fs = 44100.0, fh = 2 * fs;
        double worst = -400.0;
        for (double g : { 24100.0, 26000.0, 30000.0, 40000.0 })
        {
            HalfBand h; h.setCoefs (HalfBandSet::get().s[0]);
            const int n = 44100;
            std::vector<float> y ((size_t) n);
            for (int i = 0; i < n; ++i)
                y[(size_t) i] = (float) h.down (std::sin (2 * PI * g * (2 * i) / fh), std::sin (2 * PI * g * (2 * i + 1) / fh));
            const double folded = fs - g;
            worst = std::max (worst, db (ampAt (y, n / 2, n / 2, folded, fs)));
        }
        //  24.1 kHz sits 20 kHz -> 24.1 kHz: inside the stopband (>= 24.1 kHz), folds to 20 kHz
        CHECK (worst < -120.0, "stage-1 rejection only %.1f dB", worst);
        std::printf ("  stage 1 rejects a tone that would fold into 0-20 kHz by %.1f dB or more\n", -worst);
    }
}

// =============================================================================
static void testNeutral()
{
    std::printf ("neutral is bit-exact\n");
    const double fs = 48000.0;
    const auto in = drumLoop (fs, 2.0, 0.7);
    {
        const auto o = run (neutral(), in, fs);
        CHECK (std::memcmp (o.L.data(), in.L.data(), in.L.size() * 4) == 0 && std::memcmp (o.R.data(), in.R.data(), in.R.size() * 4) == 0,
               "the default settings change the audio");
    }
    {
        //  every block switched off, whatever its knobs say
        Params p = presetParams (B_DRUMS, 4);
        p.eq = 0; p.comp = 0; p.trans = 0; p.sat = 0; p.hpfs = 0; p.lpfs = 0; p.in = 0; p.out = 0;
        const auto o = run (p, in, fs);
        CHECK (std::memcmp (o.L.data(), in.L.data(), in.L.size() * 4) == 0, "every block off, the audio still changes");
    }
    {
        //  transient on at 0 / 0
        Params p; p.trans = 1;
        const auto o = run (p, in, fs);
        CHECK (std::memcmp (o.L.data(), in.L.data(), in.L.size() * 4) == 0, "the transient shaper at 0/0 changes the audio");
    }
    std::printf ("  defaults, everything off, and the transient shaper at 0/0: identical to the input\n");
}

// =============================================================================
static void testCompressor()
{
    std::printf ("compressor\n");
    const double fs = 48000.0;

    //  the static curve: a steady 1 kHz sine, peak level L
    {
        Params p; p.comp = 1; p.cthr = -20; p.crat = 4; p.cknee = 0; p.catk = 1; p.crel = 50; p.cauto = 0; p.csc = 20;
        double worst = 0.0;
        for (double L : { -30.0, -20.0, -15.0, -10.0, -5.0, -1.0 })
        {
            const auto in = sine (fs, 1.0, 1000.0, std::pow (10.0, L / 20.0));
            const auto o = run (p, in, fs);
            const double gain = db (ampAt (o.L, 24000, 24000, 1000.0, fs) / ampAt (in.L, 24000, 24000, 1000.0, fs));
            const double want = L > -20.0 ? (1.0 / 4.0 - 1.0) * (L + 20.0) : 0.0;
            worst = std::max (worst, std::fabs (gain - want));
        }
        CHECK (worst < 0.1, "static curve off by %.3f dB", worst);
        std::printf ("  static curve (threshold -20, 4:1, hard knee) within %.4f dB of the formula\n", worst);
    }

    //  a sustained bass under heavy compression: the gain must not ripple
    for (double f : { 40.0, 55.0, 80.0 })
    {
        Params p; p.comp = 1; p.cthr = -30; p.crat = 6; p.catk = 2; p.crel = 40; p.cauto = 0; p.csc = 20;
        const auto in = sine (fs, 2.0, f, 0.5);
        std::vector<float> gr;
        const auto o = run (p, in, fs, 256, &gr);
        float lo = 0, hi = -100;
        for (int i = (int) (1.0 * fs); i < in.n(); ++i) { lo = std::min (lo, gr[(size_t) i]); hi = std::max (hi, gr[(size_t) i]); }
        const double ripple = hi - lo;
        //  and its third harmonic
        const int a = (int) (1.0 * fs), len = (int) (1.0 * fs);
        const double h3 = db (ampAt (o.L, a, len, 3 * f, fs) / ampAt (o.L, a, len, f, fs));
        CHECK (ripple < 0.001, "%.0f Hz: gain ripples %.4f dB", f, ripple);
        CHECK (h3 < -100.0, "%.0f Hz: third harmonic %.1f dB", f, h3);
        std::printf ("  %2.0f Hz at 16 dB of compression, 2 ms attack, 40 ms release: gain ripple %.5f dB, 3rd harmonic %.1f dB\n", f, ripple, h3);
    }

    //  attack and release times: a 1 kHz tone stepping 20 dB up, then down
    {
        Params p; p.comp = 1; p.cthr = -30; p.crat = 4; p.cknee = 0; p.catk = 10; p.crel = 100; p.cauto = 0; p.csc = 20;
        Stereo in = sine (fs, 3.0, 1000.0, 0.03);              // -30 dBFS
        for (int i = (int) fs; i < (int) (2 * fs); ++i) { in.L[(size_t) i] *= 10.0f; in.R[(size_t) i] *= 10.0f; }
        std::vector<float> gr;
        run (p, in, fs, 256, &gr);
        const double full = gr[(size_t) (2 * fs - 10)];        // the settled GR (dB)
        int tA = -1, tR = -1;
        for (int i = (int) fs; i < (int) (2 * fs); ++i) if (gr[(size_t) i] <= full * (1.0 - std::exp (-1.0))) { tA = i - (int) fs; break; }
        //  release: from the end of the 20 ms hold
        const int r0 = (int) (2 * fs) + (int) (0.020 * fs);
        for (int i = r0; i < (int) (3 * fs); ++i) if (gr[(size_t) i] >= full * std::exp (-1.0)) { tR = i - r0; break; }
        const double aMs = 1000.0 * tA / fs, rMs = 1000.0 * tR / fs;
        CHECK (tA > 0 && std::fabs (aMs - 10.0) < 1.0, "attack measured %.2f ms for 10", aMs);
        CHECK (tR > 0 && std::fabs (rMs - 100.0) < 10.0, "release measured %.1f ms for 100", rMs);
        std::printf ("  attack %.2f ms (set 10), release %.1f ms after the 20 ms hold (set 100)\n", aMs, rMs);
    }

    //  the key high-pass: a 40 Hz bass under the threshold of a mid-range tone
    //  must not pump it once the key filter is up
    {
        Params p; p.comp = 1; p.cthr = -24; p.crat = 4; p.catk = 5; p.crel = 80; p.cauto = 0;
        Stereo in = sine (fs, 2.0, 40.0, 0.5);
        const auto mid = sine (fs, 2.0, 2000.0, 0.02);
        for (int i = 0; i < in.n(); ++i) { in.L[(size_t) i] += mid.L[(size_t) i]; in.R[(size_t) i] += mid.R[(size_t) i]; }
        p.csc = 20; std::vector<float> g1; run (p, in, fs, 256, &g1);
        p.csc = 250; std::vector<float> g2; run (p, in, fs, 256, &g2);
        const double grOff = g1[(size_t) (1.5 * fs)], grOn = g2[(size_t) (1.5 * fs)];
        CHECK (grOff < -6.0 && grOn > -0.5, "key HPF: GR %.2f dB without, %.2f dB with", grOff, grOn);
        std::printf ("  a loud 40 Hz bass: %.1f dB of GR with the key filter off, %.2f dB with it at 250 Hz\n", grOff, grOn);
    }

    //  parallel MIX at 0 is the dry signal
    {
        Params p; p.comp = 1; p.cthr = -40; p.crat = 10; p.cmix = 0; p.cmake = 6;
        const auto in = drumLoop (fs, 1.0, 0.7);
        const auto o = run (p, in, fs);
        double d = 0.0;
        for (int i = 0; i < in.n(); ++i) d = std::max (d, (double) std::fabs (o.L[(size_t) i] - in.L[(size_t) i]));
        CHECK (d < 1e-6, "MIX 0 differs from dry by %.2e", d);
        std::printf ("  MIX 0: the dry signal (largest difference %.1e)\n", d);
    }
}

// =============================================================================
static void testTransient()
{
    std::printf ("transient shaper\n");
    const double fs = 48000.0;

    //  steady material: no change at all, at full attack and sustain
    for (double f : { 45.0, 100.0, 1000.0 })
    {
        Params p; p.trans = 1; p.tatk = 12; p.tsus = 12;
        const auto in = sine (fs, 3.0, f, 0.4);
        const auto o = run (p, in, fs);
        const double g = db (rms (o.L, (int) (2 * fs), (int) (3 * fs)) / rms (in.L, (int) (2 * fs), (int) (3 * fs)));
        const int a = (int) (2 * fs), len = (int) fs;
        const double h3 = db (ampAt (o.L, a, len, 3 * f, fs) / ampAt (o.L, a, len, f, fs));
        CHECK (std::fabs (g) < 0.01 && h3 < -100.0, "%.0f Hz steady: gain %.4f dB, 3rd %.1f dB", f, g, h3);
        std::printf ("  a steady %.0f Hz sine at +12/+12: level %.4f dB, 3rd harmonic %.1f dB\n", f, g, h3);
    }

    //  a drum hit: ATTACK lifts the front, SUSTAIN lifts the tail
    {
        const auto in = drumLoop (fs, 4.0, 0.5);
        Params off; off.trans = 1;
        Params at = off; at.tatk = 6;
        Params su = off; su.tsus = 6;
        const auto o0 = run (off, in, fs), oa = run (at, in, fs), os = run (su, in, fs);
        //  the snare on beat 2 at 0.5 s: front 0-10 ms, tail 150-300 ms
        const int t0 = (int) (0.5 * fs);
        auto win = [&] (const Stereo& s, double a, double b) { return rms (s.L, t0 + (int) (a * fs), t0 + (int) (b * fs)); };
        const double frontA = db (win (oa, 0.0, 0.010) / win (o0, 0.0, 0.010));
        const double tailA  = db (win (oa, 0.15, 0.30) / win (o0, 0.15, 0.30));
        const double frontS = db (win (os, 0.0, 0.010) / win (o0, 0.0, 0.010));
        const double tailS  = db (win (os, 0.15, 0.30) / win (o0, 0.15, 0.30));
        CHECK (frontA > 3.0 && std::fabs (tailA) < 1.0, "ATTACK +6: front %+.2f dB, tail %+.2f dB", frontA, tailA);
        CHECK (tailS > 2.0 && std::fabs (frontS) < 1.0, "SUSTAIN +6: front %+.2f dB, tail %+.2f dB", frontS, tailS);
        std::printf ("  ATTACK +6 on a snare: front %+.2f dB, tail %+.2f dB;  SUSTAIN +6: front %+.2f dB, tail %+.2f dB\n",
                     frontA, tailA, frontS, tailS);
    }
}

// =============================================================================
static void testSaturation()
{
    std::printf ("saturation\n");
    //  a -6 dBFS sine at up to 24 dB of drive is a hard test: it clips
    //  almost square. Two bands are checked: tones up to 10 kHz, where a
    //  drum bus's energy lives, and up to 17 kHz.
    for (double fs : { 44100.0, 48000.0 })
    {
        const int N = 65536, start = (int) (3.0 * fs);
        for (int q = 0; q < 2; ++q)
        {
            double wLo = -400.0, wHi = -400.0;
            for (int k : { 1486, 4458, 7430, 10402, 14860, 20804, 25280 })
            {
                const double f = (double) k * fs / N;
                if (f > 17500.0) continue;
                for (double ch : { 0.0, 0.5, 1.0 })
                    for (double d : { 12.0, 24.0 })
                    {
                        Params p; p.sat = 1; p.sdrive = (float) d; p.schar = (float) ch; p.quality = (float) q;
                        const auto in = sine (fs, (N + start) / fs + 0.01, f, 0.5);
                        const auto o = run (p, in, fs);
                        const double a = aliasDb (o.L, start, N, k, fs);
                        (f < 10500.0 ? wLo : wHi) = std::max (f < 10500.0 ? wLo : wHi, a);
                    }
            }
            const double lim1 = q == 1 ? -100.0 : -90.0, lim2 = q == 1 ? -85.0 : -70.0;
            CHECK (wLo < lim1, "%s at %.0f: aliasing %.1f dB, tones to 10 kHz", q ? "HIGH" : "NORMAL", fs, wLo);
            CHECK (wHi < lim2, "%s at %.0f: aliasing %.1f dB, tones to 17 kHz", q ? "HIGH" : "NORMAL", fs, wHi);
            std::printf ("  %-6s at %.1f kHz, -6 dBFS tones at 12-24 dB of drive: aliases %.1f dB (to 10 kHz), %.1f dB (to 17 kHz)\n",
                         q ? "HIGH" : "NORMAL", fs / 1000.0, wLo, wHi);
        }
    }

    //  level match: the drum loop's loudness across DRIVE and CHARACTER
    {
        const double fs = 48000.0;
        for (int kit = 0; kit < 2; ++kit)
        for (double lufs : { -18.0, -12.0, -24.0 })
        {
            auto in = kit == 0 ? drumLoop (fs, 6.0, 0.5) : halfTime (fs, 8.0);
            const double g = std::pow (10.0, (lufs - integratedLoudness (in.L.data(), in.R.data(), in.n(), fs)) / 20.0);
            for (auto* v : { &in.L, &in.R }) for (float& x : *v) x = (float) (x * g);
            Params off; const double l0 = renderLoudness (off, in.L.data(), in.R.data(), in.n(), fs);
            double worst = 0.0;
            for (double d : { 0.0, 6.0, 12.0, 18.0, 24.0 })
                for (double ch : { 0.0, 0.5, 1.0 })
                {
                    Params p; p.sat = 1; p.sdrive = (float) d; p.schar = (float) ch;
                    const double l = renderLoudness (p, in.L.data(), in.R.data(), in.n(), fs);
                    worst = std::max (worst, std::fabs (l - l0));
                }
            //  1.25 LU: a trim that depends only on DRIVE and CHARACTER cannot be exact
            //  for every kit (each crest compresses differently); one that followed
            //  the signal would breathe. Calibrated on four kits, judged on two
            //  others: 0.93 and 1.02 LU worst case, at 24 dB of drive.
            if (lufs == -18.0) CHECK (worst < 1.25, "kit %d at -18 LUFS: saturation moves the loudness by up to %.2f LU", kit, worst);
            std::printf ("  %s at %.0f LUFS, DRIVE 0-24 dB x CHARACTER 0-1: loudness within %.2f LU of saturation off%s\n",
                         kit == 0 ? "rock loop" : "half-time", lufs, worst, lufs == -18.0 ? " (the bus's working level)" : "");
        }
    }

    //  no DC left, and silence stays silence
    {
        const double fs = 48000.0;
        Params p; p.sat = 1; p.sdrive = 18; p.schar = 1;
        const auto in = drumLoop (fs, 6.0, 0.5);
        const auto o = run (p, in, fs);
        double mean = 0.0;
        for (int i = (int) (2 * fs); i < o.n(); ++i) mean += o.L[(size_t) i];
        mean /= (o.n() - 2 * fs);
        Stereo z; z.L.assign (48000, 0.0f); z.R.assign (48000, 0.0f);
        const auto oz = run (p, z, fs);
        float zmax = 0; for (float v : oz.L) zmax = std::max (zmax, std::fabs (v));
        CHECK (std::fabs (mean) < 1e-4 && zmax == 0.0f, "DC %.2e, silence out %.2e", mean, (double) zmax);
        std::printf ("  CHARACTER 1 at 18 dB: mean %.1e; silence in, %.1e out\n", mean, (double) zmax);
    }

    //  the group delay the oversampling filters add (reported, not hidden)
    {
        const double fs = 48000.0;
        for (int q = 0; q < 2; ++q)
        {
            Params p; p.sat = 1; p.sdrive = 0; p.quality = (float) q;
            const auto in = sine (fs, 1.0, 1000.0, 0.01);
            const auto o = run (p, in, fs);
            double re0 = 0, im0 = 0, re1 = 0, im1 = 0;
            for (int i = 24000; i < 48000; ++i)
            {
                const double w = 2 * PI * 1000.0 * i / fs;
                re0 += in.L[(size_t) i] * std::cos (w); im0 += in.L[(size_t) i] * std::sin (w);
                re1 += o.L[(size_t) i] * std::cos (w);  im1 += o.L[(size_t) i] * std::sin (w);
            }
            //  sin(wt + phi): the cosine sum goes as sin(phi), the sine sum as cos(phi)
            double dph = std::atan2 (re0, im0) - std::atan2 (re1, im1);
            while (dph < 0) dph += 2 * PI;
            while (dph > 2 * PI) dph -= 2 * PI;
            const double samples = dph / (2 * PI * 1000.0 / fs);
            std::printf ("  %s: delay at 1 kHz %.2f samples (%.3f ms)\n", q ? "HIGH  " : "NORMAL", samples, 1000.0 * samples / fs);
            CHECK (samples >= 0.0 && samples < 10.0, "the saturation path delays 1 kHz by %.2f samples", samples);
        }
    }
}

// =============================================================================
static void testLoudness()
{
    std::printf ("loudness (EBU Tech 3341)\n");
    const double fs = 48000.0;
    auto tone = [&] (std::vector<float>& L, double seconds, double dbfs)
    {
        const int n = (int) (seconds * fs);
        const double a = std::pow (10.0, dbfs / 20.0);
        const size_t s0 = L.size();
        for (int i = 0; i < n; ++i) L.push_back ((float) (a * std::sin (2 * PI * 1000.0 * (s0 + (size_t) i) / fs)));
    };
    struct Case { const char* name; std::vector<std::pair<double, double>> seg; double want; };
    const Case cases[] = {
        { "1: -23 dBFS",             { { 20.0, -23.0 } }, -23.0 },
        { "2: -33 dBFS",             { { 20.0, -33.0 } }, -33.0 },
        { "3: -36 / -23 / -36",      { { 10.0, -36.0 }, { 60.0, -23.0 }, { 10.0, -36.0 } }, -23.0 },
        { "4: -72/-36/-23/-36/-72",  { { 10.0, -72.0 }, { 10.0, -36.0 }, { 60.0, -23.0 }, { 10.0, -36.0 }, { 10.0, -72.0 } }, -23.0 },
        { "5: -26 / -20 / -26",      { { 20.0, -26.0 }, { 20.1, -20.0 }, { 20.0, -26.0 } }, -23.0 },
    };
    for (const auto& c : cases)
    {
        std::vector<float> L;
        for (auto s : c.seg) tone (L, s.first, s.second);
        const double l = integratedLoudness (L.data(), L.data(), (int) L.size(), fs);
        CHECK (std::fabs (l - c.want) <= 0.1, "case %s: %.2f LUFS for %.1f", c.name, l, c.want);
        std::printf ("  case %-24s %.2f LUFS (want %.1f)\n", c.name, l, c.want);
    }
    //  the engine's own meter
    {
        const auto in = sine (fs, 4.0, 1000.0, std::pow (10.0, -23.0 / 20.0));
        auto e = std::make_unique<Engine>(); e->prepare (fs, 256);
        Stereo o = in; Params p;
        for (int s = 0; s < o.n(); s += 256) { float* ch[2] = { o.L.data() + s, o.R.data() + s }; e->process (p, ch, 2, std::min (256, o.n() - s)); }
        CHECK (std::fabs (e->meterLufsM() + 23.0) < 0.1 && std::fabs (e->meterLufsS() + 23.0) < 0.1,
               "meter: momentary %.2f, short-term %.2f", e->meterLufsM(), e->meterLufsS());
        std::printf ("  the engine's meter on case 1: momentary %.2f, short-term %.2f LUFS\n", e->meterLufsM(), e->meterLufsS());
    }
}

// =============================================================================
static void testListen()
{
    std::printf ("LISTEN\n");
    const double fs = 48000.0;
    for (int pr = 0; pr < numPresets (B_DRUMS); ++pr)
    {
        const Params start = presetParams (B_DRUMS, pr);
        double outL[2] = {}, grs[2] = {}, ins[2] = {};
        bool ok = true;
        int k = 0;
        for (double g : { 0.03, 0.95 })                     // ~30 dB apart
        {
            const auto in = drumLoop (fs, 8.0, g);
            const auto r = listen (start, in.L.data(), in.R.data(), in.n(), fs, false);
            ok &= r.ok && ! r.clamped;
            outL[k] = renderLoudness (r.p, in.L.data(), in.R.data(), in.n(), fs);
            grs[k] = r.grAchieved; ins[k] = r.p.in;
            //  makeup: compressor in vs out
            if (k == 1)
            {
                Params a = r.p; a.trans = 0; a.sat = 0; a.out = 0;
                Params b = a; b.comp = 0;
                const double d = renderLoudness (a, in.L.data(), in.R.data(), in.n(), fs) - renderLoudness (b, in.L.data(), in.R.data(), in.n(), fs);
                CHECK (std::fabs (d) < 0.3, "%s: compressor in/out differs %.2f LU", preset (B_DRUMS, pr).name, d);
            }
            ++k;
        }
        CHECK (ok, "%s: LISTEN did not hear / clamped", preset (B_DRUMS, pr).name);
        CHECK (std::fabs (outL[0] - outL[1]) < 0.3, "%s: 30 dB apart in, %.2f vs %.2f LUFS out", preset (B_DRUMS, pr).name, outL[0], outL[1]);
        CHECK (std::fabs (grs[1] - start.cgr) < 0.25, "%s: GR %.2f for target %.2f", preset (B_DRUMS, pr).name, grs[1], start.cgr);
        std::printf ("  %-15s in %+.1f / %+.1f dB -> out %.2f / %.2f LUFS, GR %.2f (target %.1f)\n",
                     preset (B_DRUMS, pr).name, ins[0], ins[1], outL[0], outL[1], grs[1], start.cgr);
    }
}

// =============================================================================
static void testPresetsAndRates()
{
    std::printf ("presets, sample rates, switching\n");
    for (int pr = 0; pr < numPresets (B_DRUMS); ++pr)
    {
        std::string err;
        Params p = presetParams (B_DRUMS, 0);
        CHECK (applyText (p, preset (B_DRUMS, pr).values, &err), "preset %s: %s", preset (B_DRUMS, pr).name, err.c_str());
    }
    for (double fs : { 44100.0, 48000.0, 96000.0 })
        for (int pr = 0; pr < numPresets (B_DRUMS); ++pr)
        {
            Params p = presetParams (B_DRUMS, pr); p.quality = 1;
            const auto in = drumLoop (fs, 2.0, 0.6);
            const auto o = run (p, in, fs);
            float mx = 0; bool fin = true;
            for (float v : o.L) { fin &= std::isfinite (v); mx = std::max (mx, std::fabs (v)); }
            CHECK (fin && mx < 4.0f, "%s at %.0f: peak %.2f finite %d", preset (B_DRUMS, pr).name, fs, (double) mx, (int) fin);
        }
    std::printf ("  every preset at 44.1 / 48 / 96 kHz: finite and bounded\n");

    //  switching clicks: on a 200 Hz tone, every switch flipped mid-note; the
    //  broadband energy around the switch against the same window unswitched
    {
        const double fs = 48000.0;
        const auto in = sine (fs, 1.0, 200.0, 0.4);
        const char* names[] = { "EQ", "COMP", "TRANS", "SAT", "QUALITY", "HPF" };
        for (int w = 0; w < 6; ++w)
        {
            Params a = presetParams (B_DRUMS, 1); a.quality = 0;
            Params b = a;
            if (w == 0) b.eq = 0;
            if (w == 1) b.comp = 0;
            if (w == 2) b.trans = 0;
            if (w == 3) b.sat = 0;
            if (w == 4) b.quality = 1;
            if (w == 5) b.hpfs = 2;
            //  a fade from one steady state to another must not carry more
            //  broadband energy than the louder of the two steady states does
            auto e = std::make_unique<Engine>(); e->prepare (fs, 256);
            auto e2 = std::make_unique<Engine>(); e2->prepare (fs, 256);
            auto e3 = std::make_unique<Engine>(); e3->prepare (fs, 256);
            Stereo o = in, o2 = in, o3 = in;
            for (int s = 0; s < in.n(); s += 256)
            {
                const int m = std::min (256, in.n() - s);
                float* c1[2] = { o.L.data() + s, o.R.data() + s };
                float* c2[2] = { o2.L.data() + s, o2.R.data() + s };
                float* c3[2] = { o3.L.data() + s, o3.R.data() + s };
                e->process (s < (int) (0.5 * fs) ? a : b, c1, 2, m);
                e2->process (a, c2, 2, m);
                e3->process (b, c3, 2, m);
            }
            const int s0 = (int) (0.5 * fs);
            const double eSw = hfEnergy (o.L, s0 - 256, s0 + 2048);
            const double eRef = std::max (hfEnergy (o2.L, s0 - 256, s0 + 2048), hfEnergy (o3.L, s0 - 256, s0 + 2048));
            const double ratio = eSw / std::max (1e-30, eRef);
            CHECK (ratio < 1.5, "switching %s: %.2fx the broadband energy", names[w], ratio);
            std::printf ("  switch %-7s mid-note: %.2fx the broadband energy of the louder steady state\n", names[w], ratio);
        }
    }
}

// =============================================================================
static void cpu()
{
    std::printf ("cost\n");
    const double fs = 48000.0;
    const auto in = drumLoop (fs, 10.0, 0.6);
    {
        //  the same preset without saturation: what the rest of the strip costs
        Params p = presetParams (B_DRUMS, 2); p.sat = 0;
        auto e = std::make_unique<Engine>(); e->prepare (fs, 256);
        Stereo o = in;
        const auto t0 = std::chrono::high_resolution_clock::now();
        for (int s = 0; s < o.n(); s += 256) { float* ch[2] = { o.L.data() + s, o.R.data() + s }; e->process (p, ch, 2, std::min (256, o.n() - s)); }
        std::printf ("  the same without saturation: %.2f %% of one core\n",
                     100.0 * std::chrono::duration<double> (std::chrono::high_resolution_clock::now() - t0).count() / 10.0);
    }
    for (int q = 0; q < 2; ++q)
    {
        Params p = presetParams (B_DRUMS, 2); p.quality = (float) q;
        auto e = std::make_unique<Engine>(); e->prepare (fs, 256);
        Stereo o = in;
        const auto t0 = std::chrono::high_resolution_clock::now();
        for (int s = 0; s < o.n(); s += 256) { float* ch[2] = { o.L.data() + s, o.R.data() + s }; e->process (p, ch, 2, std::min (256, o.n() - s)); }
        const double sec = std::chrono::duration<double> (std::chrono::high_resolution_clock::now() - t0).count();
        const double pct = 100.0 * sec / 10.0;
        std::printf ("  everything on, stereo, %s (%dx): %.2f %% of one core\n", q ? "HIGH" : "NORMAL", q ? 16 : 8, pct);
        CHECK (pct < (q ? 10.0 : 5.0), "%s costs %.2f %% of a core", q ? "HIGH" : "NORMAL", pct);
    }
}

static void levels()
{
    //  each preset after LISTEN against the bare bus, on both judge kits;
    //  a preset's OUT should take back the mean
    const double fs = 48000.0;
    const Stereo kits[2] = { drumLoop (fs, 8.0, 0.3), halfTime (fs, 8.0) };
    for (int pr = 0; pr < numPresets (B_DRUMS); ++pr)
    {
        double d[2];
        for (int k = 0; k < 2; ++k)
        {
            const auto& in = kits[k];
            const auto r = listen (presetParams (B_DRUMS, pr), in.L.data(), in.R.data(), in.n(), fs, false);
            Params ref = r.p; ref.eq = 0; ref.comp = 0; ref.trans = 0; ref.sat = 0; ref.hpfs = 0; ref.lpfs = 0; ref.out = 0;
            d[k] = renderLoudness (r.p, in.L.data(), in.R.data(), in.n(), fs) - renderLoudness (ref, in.L.data(), in.R.data(), in.n(), fs);
            CHECK (std::fabs (d[k]) < 0.6, "%s after LISTEN on kit %d: %+.2f LU against the bare bus", preset (B_DRUMS, pr).name, k, d[k]);
        }
        std::printf ("%-15s after LISTEN: %+.2f / %+.2f LU against the bare bus (out now %+.2f, suggest %+.2f)\n",
                     preset (B_DRUMS, pr).name, d[0], d[1], presetParams (B_DRUMS, pr).out,
                     presetParams (B_DRUMS, pr).out - 0.5 * (d[0] + d[1]));
    }
}

// =============================================================================
//  LOCKS: LISTEN leaves a locked part exactly as it was
static void testLocks()
{
    std::printf ("locks\n");
    const double fs = 48000.0;
    auto in = drumLoop (fs, 8.0, 0.05);
    Params start = presetParams (B_DRUMS, 1); start.in = 4.0f; start.cthr = -20.0f; start.cmake = 1.5f; start.out = -2.0f;
    {
        const auto r = listen (start, in.L.data(), in.R.data(), in.n(), fs, true, kLockInput);
        CHECK (r.ok && r.p.in == start.in && r.inDelta == 0.0, "INPUT locked: IN moved %.2f -> %.2f", start.in, r.p.in);
        //  the compressor is still set - at the level the bus really has
        CHECK (r.compSet && std::fabs (r.grAchieved - start.cgr) < 0.3, "INPUT locked: GR %.2f for %.2f", r.grAchieved, start.cgr);
        CHECK (r.p.out == start.out, "INPUT locked: KEEP moved OUT although IN did not move");
    }
    {
        const auto r = listen (start, in.L.data(), in.R.data(), in.n(), fs, true, kLockComp);
        CHECK (r.ok && ! r.compSet && r.p.cthr == start.cthr && r.p.cmake == start.cmake, "COMP locked: threshold/makeup moved");
        CHECK (r.p.in != start.in, "COMP locked must not lock INPUT");
    }
    {
        const auto r = listen (start, in.L.data(), in.R.data(), in.n(), fs, true, kLockOut);
        CHECK (r.ok && r.p.out == start.out && r.p.in != start.in, "OUT locked: OUT %.2f -> %.2f", start.out, r.p.out);
    }
    {
        auto v = bsmat::vocal (0, fs, 8.0);
        Params s = presetParams (B_VOCAL, 0); s.dsf = 9000.0f; s.dsthr = -30.0f;
        const auto r = listen (s, v.L.data(), v.R.data(), v.n(), fs, false, kLockDs);
        CHECK (r.ok && ! r.dsSet && r.p.dsf == s.dsf && r.p.dsthr == s.dsthr, "DE-ESSER locked: it moved");
    }
    {
        //  everything locked: LISTEN measures and changes nothing
        const auto r = listen (start, in.L.data(), in.R.data(), in.n(), fs, true, 0x7Fu);
        bool same = true;
        for (int i = 0; i < kNumParams; ++i) same &= start.*(specs()[i].member) == r.p.*(specs()[i].member);
        CHECK (r.ok && same, "everything locked, LISTEN still changed a parameter");
    }
    std::printf ("  INPUT, COMPRESSOR, DE-ESSER, OUT locked: each left exactly as it was; a locked INPUT still gets its compressor set at the real level\n");
}

// =============================================================================
//  EQ AMOUNT: every bell and shelf gain times one number
static void testAmount()
{
    std::printf ("EQ amount\n");
    const double fs = 48000.0;
    const auto in = drumLoop (fs, 2.0, 0.5);
    {
        //  0 % is the EQ switched out, bit for bit (filters untouched)
        Params a = presetParams (B_DRUMS, 2); a.comp = 0; a.trans = 0; a.sat = 0;
        Params z = a; z.eqamt = 0;
        Params off = a; off.eq = 0;
        const auto oz = run (z, in, fs), oo = run (off, in, fs);
        CHECK (std::memcmp (oz.L.data(), oo.L.data(), in.L.size() * 4) == 0, "AMOUNT 0 is not the EQ switched out");
    }
    double g[3]; int k = 0;
    for (double amt : { 0.5, 1.0, 1.5 })
    {
        Params p; p.b2f = 1000; p.b2g = 6; p.b2q = 1; p.eqamt = (float) amt;
        const auto s = sine (fs, 1.0, 1000.0, 0.1);
        const auto o = run (p, s, fs);
        g[k++] = db (ampAt (o.L, 24000, 24000, 1000.0, fs) / ampAt (s.L, 24000, 24000, 1000.0, fs));
    }
    CHECK (std::fabs (g[0] - 3.0) < 0.05 && std::fabs (g[1] - 6.0) < 0.05 && std::fabs (g[2] - 9.0) < 0.05,
           "a +6 dB bell at 50/100/150 %%: %.2f / %.2f / %.2f dB", g[0], g[1], g[2]);
    std::printf ("  0 %% = the EQ out, bit for bit; a +6 dB bell at 50 / 100 / 150 %%: %+.2f / %+.2f / %+.2f dB\n", g[0], g[1], g[2]);
}

// =============================================================================
//  THE DE-ESSER (VOCAL)
namespace
{
    Stereo voice (int variant, double fs, double seconds, double sibDb = 0.0)
    {
        auto m = bsmat::vocal (variant, fs, seconds, sibDb);
        Stereo s; s.L = std::move (m.L); s.R = std::move (m.R);
        return s;
    }

    Stereo runDs (const Params& p, const Stereo& in, double fs, std::vector<float>* ds)
    {
        auto e = std::make_unique<Engine>();
        e->prepare (fs, 256);
        Stereo o = in;
        if (ds) ds->assign ((size_t) in.n(), 0.0f);
        for (int s = 0; s < in.n(); s += 256)
        {
            float* ch[2] = { o.L.data() + s, o.R.data() + s };
            e->setDsTrace (ds ? ds->data() + s : nullptr);
            e->process (p, ch, 2, std::min (256, in.n() - s));
        }
        return o;
    }

    //  energy above f (4th-order high-pass) in [a, b)
    double hiEnergy (const std::vector<float>& x, double f, double fs, int a, int b)
    {
        const auto c = de::design (de::F_HP, f, fs, 0, 0.70710678);
        de::Biquad s1, s2; double e = 0.0;
        for (int i = std::max (0, a - 2000); i < b; ++i)
        {
            const double v = s2.tick (c, s1.tick (c, x[(size_t) i]));
            if (i >= a) e += v * v;
        }
        return e;
    }

    //  bsmat::vocal: 0.42 s syllables, an "s" for the first 0.11 s of every even one
    constexpr double kSyl = 0.42, kS = 0.11;
}

static void testDeesser()
{
    std::printf ("de-esser\n");
    const double fs = 48000.0;
    Params base; base.bus = (float) B_VOCAL; base.ds = 1; base.dsf = 5500; base.dsthr = -12; base.dsrng = 6;

    //  a voice with no esses: untouched, bit for bit
    for (int v = 0; v < 2; ++v)
    {
        const auto in = voice (v, fs, 4.0, -200.0);
        const auto o = runDs (base, in, fs, nullptr);
        //  by value: the take holds a few -0 samples, which come out +0
        bool eq = true;
        for (int i = 0; i < in.n(); ++i) eq &= o.L[(size_t) i] == in.L[(size_t) i] && o.R[(size_t) i] == in.R[(size_t) i];
        CHECK (eq, "voice %d without esses is changed", v);
    }
    std::printf ("  a male and a female voice with no esses: every sample untouched\n");

    //  on another bus the switch does nothing
    {
        const auto in = voice (0, fs, 2.0);
        Params p = base; p.bus = (float) B_GUITAR;
        const auto o = runDs (p, in, fs, nullptr);
        CHECK (std::memcmp (o.L.data(), in.L.data(), in.L.size() * 4) == 0, "the de-esser acts on a bus without one");
    }

    //  the esses: cut by most of RANGE above the frequency; the vowel after them left alone
    for (int v = 0; v < 2; ++v)
    {
        double red[3]; int k = 0;
        double vowel = 0.0, floorGr = 0.0;
        for (double lvl : { -12.0, 0.0, 12.0 })
        {
            auto in = voice (v, fs, 5.0);
            const double g = std::pow (10.0, (lvl - 12.0) / 20.0);       // -24 / -12 / 0 dB
            for (auto* ch : { &in.L, &in.R }) for (float& x : *ch) x = (float) (x * g);
            std::vector<float> ds;
            const auto o = runDs (base, in, fs, &ds);
            double eI = 0.0, eO = 0.0, vI = 0.0, vO = 0.0;
            for (int s = 2; s < 10; s += 2)
            {
                const int a = (int) ((s * kSyl + 0.03) * fs), b = (int) ((s * kSyl + 0.09) * fs);
                eI += hiEnergy (in.L, base.dsf, fs, a, b); eO += hiEnergy (o.L, base.dsf, fs, a, b);
                const int va = (int) ((s * kSyl + kS + 0.03) * fs), vb = (int) ((s * kSyl + kS + 0.15) * fs);
                for (int i = va; i < vb; ++i) { vI += (double) in.L[(size_t) i] * in.L[(size_t) i]; vO += (double) o.L[(size_t) i] * o.L[(size_t) i]; }
                for (int i = (int) ((s * kSyl + kS + 0.08) * fs); i < vb; ++i) floorGr = std::min (floorGr, (double) ds[(size_t) i]);
            }
            red[k++] = -10.0 * std::log10 (eO / eI);
            if (lvl == 0.0) vowel = 10.0 * std::log10 (vO / vI);
        }
        CHECK (red[1] > 0.65 * base.dsrng && red[1] <= base.dsrng + 0.2, "voice %d: esses above %.1f kHz cut %.2f dB of RANGE %.0f", v, base.dsf / 1000.0, red[1], base.dsrng);
        CHECK (std::fabs (red[0] - red[1]) < 0.5 && std::fabs (red[2] - red[1]) < 0.5, "voice %d: cut %.2f / %.2f / %.2f dB at -12 / 0 / +12 dB", v, red[0], red[1], red[2]);
        CHECK (std::fabs (vowel) < 0.3, "voice %d: the vowel after an s moves %.2f dB", v, vowel);
        CHECK (floorGr > -0.05, "voice %d: still cutting %.2f dB 80 ms into the vowel", v, floorGr);
        std::printf ("  %s voice, RANGE 6: the esses' energy above %.1f kHz down %.2f dB (%.2f / %.2f at -12 / +12 dB in); the vowel after them %+.2f dB\n",
                     v ? "female" : "male  ", base.dsf / 1000.0, red[1], red[0], red[2], vowel);
    }

    //  a steady sibilant (a 7 kHz tone): the cut is RANGE, and it does not ripple
    {
        const auto in = sine (fs, 1.0, 7000.0, 0.2);
        std::vector<float> ds;
        const auto o = runDs (base, in, fs, &ds);
        float lo = 0, hi = -100;
        for (int i = 24000; i < 48000; ++i) { lo = std::min (lo, ds[(size_t) i]); hi = std::max (hi, ds[(size_t) i]); }
        //  the shelf at 7 kHz for g = -6 dB, corner 0.45 x 5.5 kHz
        //  (bilinear: the frequency axis is tan-warped)
        const double w = std::tan (PI * 7000.0 / fs) / std::tan (PI * 0.45 * base.dsf / fs), gl = std::pow (10.0, -6.0 / 20.0);
        const double want = 10.0 * std::log10 ((1.0 + gl * gl * w * w) / (1.0 + w * w));
        const double got = db (ampAt (o.L, 24000, 24000, 7000.0, fs) / ampAt (in.L, 24000, 24000, 7000.0, fs));
        CHECK (std::fabs (lo + 6.0) < 0.01 && hi - lo < 0.01, "steady sibilant: cut %.3f .. %.3f dB", lo, hi);
        CHECK (std::fabs (got - want) < 0.25, "the shelf at 7 kHz: %.2f dB, the formula says %.2f", got, want);
        std::printf ("  a steady 7 kHz tone: cut %.3f dB, ripple %.4f dB; the shelf there %.2f dB (formula %.2f)\n", lo, hi - lo, got, want);
    }

    //  switched mid-"s": no more broadband energy than the louder steady state
    {
        const auto in = voice (0, fs, 3.0, 6.0);
        Params off = base; off.ds = 0;
        const int s0 = (int) ((2 * kSyl + 0.05) * fs) / 256 * 256;
        for (int dir = 0; dir < 2; ++dir)
        {
            auto e = std::make_unique<Engine>(); e->prepare (fs, 256);
            Stereo o = in;
            for (int s = 0; s < in.n(); s += 256)
            {
                float* ch[2] = { o.L.data() + s, o.R.data() + s };
                e->process ((s < s0) == (dir == 0) ? off : base, ch, 2, std::min (256, in.n() - s));
            }
            const auto a = runDs (off, in, fs, nullptr), b = runDs (base, in, fs, nullptr);
            const double ratio = hfEnergy (o.L, s0 - 256, s0 + 2048) / std::max (hfEnergy (a.L, s0 - 256, s0 + 2048), hfEnergy (b.L, s0 - 256, s0 + 2048));
            CHECK (ratio < 1.5, "de-esser switched %s mid-s: %.2fx", dir ? "off" : "on", ratio);
            std::printf ("  switched %s in the middle of an s: %.2fx the broadband energy of the louder steady state\n", dir ? "off" : "on ", ratio);
        }
    }

    //  LISTEN: finds where each voice's esses are and sets the threshold for the target
    for (int v = 0; v < 2; ++v)
    {
        auto in = voice (v, fs, 8.0);
        Params start = presetParams (B_VOCAL, 0); start.ds = 1; start.dsgr = 4; start.dsrng = 8;
        const auto r = listen (start, in.L.data(), in.R.data(), in.n(), fs, false);
        //  the material's esses: resonances at 6.2 + 8.5 kHz (male), 7.4 + 9.8 kHz (female)
        const double lo = v ? 7000.0 : 5800.0, hi = v ? 10000.0 : 8800.0;
        CHECK (r.ok && r.dsSet, "voice %d: LISTEN heard no sibilance", v);
        CHECK (r.dsHz > lo && r.dsHz < hi, "voice %d: esses found at %.0f Hz (they are %.0f - %.0f)", v, r.dsHz, lo, hi);
        CHECK (std::fabs (r.dsAchieved - 4.0) < 0.4, "voice %d: the typical s cut %.2f dB for a target of 4", v, r.dsAchieved);
        std::printf ("  LISTEN, %s voice: esses at %.1f kHz, FREQUENCY %.1f kHz, threshold %.1f dB, the typical s cut %.2f dB (target 4)\n",
                     v ? "female" : "male  ", r.dsHz / 1000.0, r.p.dsf / 1000.0, r.p.dsthr, r.dsAchieved);
    }
    {
        //  no esses in the take: the de-esser is left exactly as it was
        const auto in = voice (0, fs, 6.0, -200.0);
        Params start = presetParams (B_VOCAL, 0); start.ds = 1; start.dsf = 7100; start.dsthr = -9;
        const auto r = listen (start, in.L.data(), in.R.data(), in.n(), fs, false);
        CHECK (r.ok && ! r.dsSet && r.p.dsf == 7100.0f && r.p.dsthr == -9.0f, "no esses, but the de-esser moved");
        std::printf ("  LISTEN on a take with no esses: the de-esser is left as it was\n");
    }
}

// =============================================================================
//  THE OTHER BUSES. Each bus with presets written is checked here: its two
//  judge pieces (test/materials.h) are unlike the material it is calibrated on.
static Stereo judgeOf (int b, int v, double fs, double seconds)
{
    bsmat::Stereo m;
    switch (b)
    {
        case B_BASS:   m = bsmat::bass (v, fs, seconds); break;
        case B_GUITAR: m = bsmat::guitar (v, fs, seconds); break;
        case B_SYNTH:  m = bsmat::synth (v, fs, seconds); break;
        case B_VOCAL:  m = bsmat::vocal (v, fs, seconds); break;
        case B_NEUTRAL:
        {
            //  whatever is none of the others: a small mix of everything (two of them)
            Stereo d = v == 0 ? drumLoop (fs, seconds, 0.5) : halfTime (fs, seconds);
            const auto g = bsmat::guitar (v, fs, seconds), y = bsmat::synth (1 - v, fs, seconds), o = bsmat::vocal (v, fs, seconds);
            const auto rms = [] (const std::vector<float>& x) { double e = 1e-12; for (float q : x) e += (double) q * q; return std::sqrt (e / x.size()); };
            const double a[4] = { (v == 0 ? 1.0 : 0.5) / rms (d.L), 0.7 / rms (g.L), (v == 0 ? 0.6 : 1.0) / rms (y.L), 0.8 / rms (o.L) };
            for (int i = 0; i < d.n(); ++i)
            {
                d.L[(size_t) i] = (float) (0.05 * (a[0] * d.L[(size_t) i] + a[1] * g.L[(size_t) i] + a[2] * y.L[(size_t) i] + a[3] * o.L[(size_t) i]));
                d.R[(size_t) i] = (float) (0.05 * (a[0] * d.R[(size_t) i] + a[1] * g.R[(size_t) i] + a[2] * y.R[(size_t) i] + a[3] * o.R[(size_t) i]));
            }
            return d;
        }
        default:       return v == 0 ? drumLoop (fs, seconds, 0.5) : halfTime (fs, seconds);
    }
    Stereo s; s.L = std::move (m.L); s.R = std::move (m.R);
    return s;
}

static void scaleTo (Stereo& s, double lufs, double fs)
{
    const double g = std::pow (10.0, (lufs - integratedLoudness (s.L.data(), s.R.data(), s.n(), fs)) / 20.0);
    for (auto* v : { &s.L, &s.R }) for (float& x : *v) x = (float) (x * g);
}

//  --clean: what EXPORT CLEAN takes away, per bus and preset - the processed bus
//  (after a LISTEN, as on a session) against the clean one at the same loudness
//  (what the clean trim does). The residual is what is left when the two are
//  subtracted; the crest factor says how much the dynamics changed.
static void cleanTable()
{
    const double fs = 48000.0;
    std::printf ("EXPORT CLEAN: processed against clean, the same loudness\n");
    for (int b = 0; b < kNumBuses; ++b)
    {
        if (! bus (b).ready) continue;
        Stereo m = judgeOf (b, 0, fs, 8.0);
        scaleTo (m, -24.0, fs);
        for (int pr = 0; pr < numPresets (b); ++pr)
        {
            const auto lr = listen (presetParams (b, pr), m.L.data(), m.R.data(), m.n(), fs, false);
            Params p = lr.ok ? lr.p : presetParams (b, pr);
            Params c = p;
            c.hpfs = 0; c.lpfs = 0; c.eq = 0; c.comp = 0; c.trans = 0; c.sat = 0; c.ds = 0;
            auto render = [&] (const Params& q)
            {
                Stereo y = m;
                Engine e; e.prepare (fs, 256);
                for (int o = 0; o < y.n(); o += 256)
                {
                    float* ch[2] = { y.L.data() + o, y.R.data() + o };
                    e.process (q, ch, 2, std::min (256, y.n() - o));
                }
                return y;
            };
            const Stereo yp = render (p);
            Stereo yc = render (c);
            const int sk = (int) (1.0 * fs);
            const double lp = integratedLoudness (yp.L.data() + sk, yp.R.data() + sk, yp.n() - sk, fs);
            const double lc = integratedLoudness (yc.L.data() + sk, yc.R.data() + sk, yc.n() - sk, fs);
            const double g = std::pow (10.0, (lp - lc) / 20.0);
            for (auto* v : { &yc.L, &yc.R }) for (float& x : *v) x = (float) (x * g);
            //  the processed path may be a few samples late (saturation): align by the best lag
            int bestLag = 0; double bestE = 1e300;
            for (int lag = 0; lag <= 16; ++lag)
            {
                double ee = 0;
                for (int i = sk; i < yp.n() - 16; i += 3) { const double d = yp.L[(size_t) i + lag] - yc.L[(size_t) i]; ee += d * d; }
                if (ee < bestE) { bestE = ee; bestLag = lag; }
            }
            double er = 0, ec = 0, pkP = 0, pkC = 0, sP = 0, sC = 0;
            for (int i = sk; i < yp.n() - 16; ++i)
                for (int ch = 0; ch < 2; ++ch)
                {
                    const double a = (ch ? yp.R : yp.L)[(size_t) i + bestLag], c2 = (ch ? yc.R : yc.L)[(size_t) i];
                    er += (a - c2) * (a - c2); ec += c2 * c2;
                    pkP = std::max (pkP, std::abs (a)); pkC = std::max (pkC, std::abs (c2)); sP += a * a; sC += c2 * c2;
                }
            const int nn = 2 * (yp.n() - 16 - sk);
            const double crestP = 20.0 * std::log10 (pkP / std::sqrt (sP / nn)), crestC = 20.0 * std::log10 (pkC / std::sqrt (sC / nn));
            std::printf ("  %-7s %-14s difference %6.1f dB under the bus; crest %5.1f dB processed, %5.1f clean; trim %+5.1f dB%s\n",
                         bus (b).name, preset (b, pr).name, 10.0 * std::log10 (std::max (1e-30, er / ec)), crestP, crestC, lp - lc,
                         lr.ok ? "" : " (LISTEN heard nothing)");
        }
    }
}

static void testBuses (int from = 1)
{
    const double fs = 48000.0;
    for (int b = from; b < kNumBuses; ++b)
    {
        const auto& bd = bus (b);
        if (numPresets (b) < 2) { std::printf ("%s bus: no presets yet, skipped\n", bd.name); continue; }
        std::printf ("%s bus\n", bd.name);

        //  every value written for this bus names a real parameter
        {
            std::string err; Params p;
            CHECK (applyText (p, bd.standard, &err), "%s STANDARD: %s", bd.name, err.c_str());
            for (int pr = 0; pr < numPresets (b); ++pr)
                CHECK (applyText (p, preset (b, pr).values, &err), "%s %s: %s", bd.name, preset (b, pr).name, err.c_str());
        }

        //  the detector's hold covers the bus's lowest note: no ripple, no distortion
        {
            //  a whole number of cycles in the 1 s window, or the fundamental
            //  leaks into the 3rd harmonic's measurement
            const double f = std::ceil (1000.0 / bd.holdMs * 1.02);
            Params p = presetParams (b, 0); p.eq = 0; p.hpfs = 0; p.lpfs = 0; p.sat = 0; p.trans = 0;
            p.comp = 1; p.cthr = -30; p.crat = 6; p.catk = 2; p.crel = 40; p.cauto = 0; p.csc = 20; p.cmix = 1;
            const auto in = sine (fs, 2.0, f, 0.5);
            std::vector<float> gr;
            const auto o = run (p, in, fs, 256, &gr);
            float lo = 0, hi = -100;
            for (int i = (int) (1.0 * fs); i < in.n(); ++i) { lo = std::min (lo, gr[(size_t) i]); hi = std::max (hi, gr[(size_t) i]); }
            const double h3 = db (ampAt (o.L, (int) fs, (int) fs, 3 * f, fs) / ampAt (o.L, (int) fs, (int) fs, f, fs));
            CHECK (hi - lo < 0.001 && h3 < -100.0, "%s: %.1f Hz ripples %.4f dB, 3rd %.1f dB", bd.name, f, hi - lo, h3);
            std::printf ("  its lowest note (%.0f Hz, hold %.0f ms) under 16 dB of compression: ripple %.5f dB, 3rd harmonic %.1f dB\n", f, bd.holdMs, hi - lo, h3);
        }

        //  a block this bus does not have does nothing, even switched on
        {
            const auto in = judgeOf (b, 0, fs, 2.0);
            Params a = presetParams (b, 0); a.trans = 0; a.sat = 0;
            Params t = a; t.trans = bd.hasTransient ? 0.0f : 1.0f; t.tatk = 12; t.tsus = 12;
            Params s = a; s.sat = bd.hasSaturation ? 0.0f : 1.0f; s.sdrive = 24; s.schar = 1;
            const auto oa = run (a, in, fs), ot = run (t, in, fs), os = run (s, in, fs);
            CHECK (std::memcmp (oa.L.data(), ot.L.data(), in.L.size() * 4) == 0, "%s: TRANSIENT changes a bus without one", bd.name);
            CHECK (std::memcmp (oa.L.data(), os.L.data(), in.L.size() * 4) == 0, "%s: SATURATION changes a bus without one", bd.name);
            std::printf ("  blocks it does not have (%s%s) change nothing when switched on\n",
                         bd.hasTransient ? "" : "TRANSIENT ", bd.hasSaturation ? "" : "SATURATION");
        }

        //  LISTEN: 30 dB apart in, the same loudness out, the preset's target GR
        for (int pr = 0; pr < numPresets (b); ++pr)
        {
            const Params start = presetParams (b, pr);
            double outL[2] = {}, grA = 0.0;
            bool ok = true;
            for (int k = 0; k < 2; ++k)
            {
                auto in = judgeOf (b, 0, fs, 8.0);
                scaleTo (in, k == 0 ? -48.0 : -18.0, fs);
                const auto r = listen (start, in.L.data(), in.R.data(), in.n(), fs, false);
                ok &= r.ok && ! r.clamped;
                outL[k] = renderLoudness (r.p, in.L.data(), in.R.data(), in.n(), fs);
                grA = r.grAchieved;
            }
            CHECK (ok, "%s %s: LISTEN did not hear / clamped", bd.name, preset (b, pr).name);
            CHECK (std::fabs (outL[0] - outL[1]) < 0.3, "%s %s: 30 dB apart in, %.2f vs %.2f LUFS out", bd.name, preset (b, pr).name, outL[0], outL[1]);
            if (start.comp > 0.5f)
                CHECK (std::fabs (grA - start.cgr) < 0.3, "%s %s: GR %.2f for target %.2f", bd.name, preset (b, pr).name, grA, start.cgr);
        }
        std::printf ("  LISTEN: every preset lands at the same loudness from material 30 dB apart, and hits its target GR\n");

        //  the presets are level-matched after LISTEN, on both judges
        {
            const double fsl = 48000.0;
            Stereo kits[2] = { judgeOf (b, 0, fsl, 8.0), judgeOf (b, 1, fsl, 8.0) };
            scaleTo (kits[0], -30.0, fsl); scaleTo (kits[1], -24.0, fsl);
            for (int pr = 0; pr < numPresets (b); ++pr)
            {
                double d[2];
                for (int k = 0; k < 2; ++k)
                {
                    const auto& in = kits[k];
                    const auto r = listen (presetParams (b, pr), in.L.data(), in.R.data(), in.n(), fsl, false);
                    Params ref = r.p; ref.eq = 0; ref.comp = 0; ref.trans = 0; ref.sat = 0; ref.hpfs = 0; ref.lpfs = 0; ref.out = 0;
                    d[k] = renderLoudness (r.p, in.L.data(), in.R.data(), in.n(), fsl) - renderLoudness (ref, in.L.data(), in.R.data(), in.n(), fsl);
                    //  1.0 LU here (drums: 0.6): a preset that high-passes steeply
                    //  takes more from a low pad than from an arp (PAD BED, HPF 250
                    //  Hz: 3.6 vs 2.0 LU), so one fixed OUT is +-0.8 LU off on one
                    //  of them. A property of the preset, not a fault in it.
                    //  NEUTRAL 1.3: its judges are whole mixes with and without a kick, and
                    //  BASS OUT takes 2.4 from one and 0.5 from the other
                    CHECK (std::fabs (d[k]) < (b == B_NEUTRAL ? 1.3 : 1.0), "%s %s after LISTEN on judge %d: %+.2f LU against the bare bus", bd.name, preset (b, pr).name, k, d[k]);
                }
                std::printf ("  %-15s after LISTEN: %+.2f / %+.2f LU against the bare bus (out %+.2f, suggest %+.2f)\n",
                             preset (b, pr).name, d[0], d[1], presetParams (b, pr).out, presetParams (b, pr).out - 0.5 * (d[0] + d[1]));
            }
        }

        //  saturation's level match on this bus's material, at its working level
        if (bd.hasSaturation)
            for (int k = 0; k < 2; ++k)
            {
                auto in = judgeOf (b, k, fs, 6.0);
                scaleTo (in, bd.listenLufs, fs);
                Params off; off.bus = (float) b;
                const double l0 = renderLoudness (off, in.L.data(), in.R.data(), in.n(), fs);
                double worst = 0.0;
                for (double d : { 0.0, 6.0, 12.0, 18.0, 24.0 })
                    for (double ch : { 0.0, 0.5, 1.0 })
                    {
                        Params p = off; p.sat = 1; p.sdrive = (float) d; p.schar = (float) ch;
                        worst = std::max (worst, std::fabs (renderLoudness (p, in.L.data(), in.R.data(), in.n(), fs) - l0));
                    }
                //  NEUTRAL: one table for anything, so it is right for nothing in particular
                CHECK (worst < (b == B_NEUTRAL ? 2.5 : 1.25), "%s judge %d: saturation moves the loudness by up to %.2f LU", bd.name, k, worst);
                std::printf ("  judge %d at %.0f LUFS, DRIVE 0-24 x CHARACTER 0-1: loudness within %.2f LU of saturation off\n", k, bd.listenLufs, worst);
            }

        //  every preset, three rates, HIGH: finite and bounded
        for (double r : { 44100.0, 96000.0 })
            for (int pr = 0; pr < numPresets (b); ++pr)
            {
                Params p = presetParams (b, pr); p.quality = 1;
                const auto in = judgeOf (b, pr % 2, r, 2.0);
                const auto o = run (p, in, r);
                float mx = 0; bool fin = true;
                for (float v : o.L) { fin &= std::isfinite (v); mx = std::max (mx, std::fabs (v)); }
                CHECK (fin && mx < 4.0f, "%s %s at %.0f: peak %.2f", bd.name, preset (b, pr).name, r, (double) mx);
            }
        std::printf ("  every preset at 44.1 and 96 kHz: finite and bounded\n");
    }
}

//  the asymmetric curve's mean follows the hits; the blocker must take it
static void testSubsonic()
{
    std::printf ("sub-bass left by the asymmetric curve\n");
    const double fs = 48000.0;
    auto in = drumLoop (fs, 8.0, 0.5);
    const double g = std::pow (10.0, (-18.0 - integratedLoudness (in.L.data(), in.R.data(), in.n(), fs)) / 20.0);
    for (auto* v : { &in.L, &in.R }) for (float& x : *v) x = (float) (x * g);
    auto sub = [&] (const std::vector<float>& y)
    {
        auto c = de::design (de::F_LP, 15.0, fs, 0, 0.7071);
        de::Biquad a, b; double e = 0, t = 0;
        for (int i = 0; i < (int) y.size(); ++i)
        {
            const double v = b.tick (c, a.tick (c, y[(size_t) i]));
            if (i > 2 * fs) { e += v * v; t += (double) y[(size_t) i] * y[(size_t) i]; }
        }
        return 10.0 * std::log10 (std::max (1e-30, e / t));
    };
    Params off; const double s0 = sub (run (off, in, fs).L);
    double worst = -400.0;
    for (double d : { 6.0, 12.0, 18.0, 24.0 })
    {
        Params p; p.sat = 1; p.sdrive = (float) d; p.schar = 1.0f;
        worst = std::max (worst, sub (run (p, in, fs).L));
    }
    CHECK (worst < -18.0, "CHARACTER 1 leaves %.1f dB of the output below 15 Hz", worst);
    std::printf ("  below 15 Hz: %.1f dB of the output dry, %.1f dB at CHARACTER 1 (-9.6 with the old 1 Hz one-pole)\n", s0, worst);
}

static void aliasTable()
{
    const double fs = 44100.0;
    const int N = 65536;
    std::printf ("aliasing below 20 kHz (dB re fundamental), -6 dBFS sine, CHARACTER 0 / 0.5, fs 44.1 kHz\n");
    std::printf ("  tone     drive | NORMAL ch0  ch.5 | HIGH ch0  ch.5\n");
    for (int k : { 1486, 4458, 7430, 10402, 14860, 20804, 25000 })
        for (double d : { 6.0, 12.0, 24.0 })
        {
            const double f = (double) k * fs / N;
            double v[2][2];
            for (int q = 0; q < 2; ++q)
                for (int c = 0; c < 2; ++c)
                {
                    Params p; p.sat = 1; p.sdrive = (float) d; p.schar = c ? 0.5f : 0.0f; p.quality = (float) q;
                    const auto in = sine (fs, (N + 3 * fs) / fs + 0.01, f, 0.5);
                    const auto o = run (p, in, fs);
                    v[q][c] = aliasDb (o.L, (int) (3 * fs), N, k, fs);
                }
            std::printf ("  %6.0f %5.0f  | %7.1f %6.1f | %7.1f %6.1f\n", f, d, v[0][0], v[0][1], v[1][0], v[1][1]);
        }
}

static void trimTable()
{
    const double fs = 48000.0;
    auto in = drumLoop (fs, 6.0, 0.5);
    const double g0 = std::pow (10.0, (-18.0 - integratedLoudness (in.L.data(), in.R.data(), in.n(), fs)) / 20.0);
    for (auto* v : { &in.L, &in.R }) for (float& x : *v) x = (float) (x * g0);
    Params off; const double l0 = renderLoudness (off, in.L.data(), in.R.data(), in.n(), fs);
    std::printf ("at -18 LUFS: loudness change (LU) of the drum loop, saturation on vs off\n  drive | ch 0   0.25  0.5   0.75  1\n");
    for (double d : { 0.0, 3.0, 6.0, 9.0, 12.0, 15.0, 18.0, 21.0, 24.0 })
    {
        std::printf ("  %5.0f |", d);
        for (double ch : { 0.0, 0.25, 0.5, 0.75, 1.0 })
        {
            Params p; p.sat = 1; p.sdrive = (float) d; p.schar = (float) ch;
            std::printf (" %+5.2f", renderLoudness (p, in.L.data(), in.R.data(), in.n(), fs) - l0);
        }
        std::printf ("\n");
    }
}

int main (int argc, char** argv)
{
#if defined(_M_X64) || defined(__x86_64__)
    _MM_SET_FLUSH_ZERO_MODE (_MM_FLUSH_ZERO_ON);
    _MM_SET_DENORMALS_ZERO_MODE (_MM_DENORMALS_ZERO_ON);
#endif
    if (argc > 1 && std::strcmp (argv[1], "--levels") == 0) { levels(); return 0; }
    if (argc > 1 && std::strcmp (argv[1], "--alias") == 0) { aliasTable(); return 0; }
    if (argc > 1 && std::strcmp (argv[1], "--trim") == 0) { trimTable(); return 0; }
    if (argc > 1 && std::strcmp (argv[1], "--clean") == 0) { cleanTable(); return 0; }
    if (argc > 1 && std::strcmp (argv[1], "--buses") == 0) { testBuses (argc > 2 ? std::atoi (argv[2]) : 1); return 0; }
    if (argc > 1 && std::strcmp (argv[1], "--dsprobe") == 0)
    {
        //  where a voice with no esses gets cut, and by how much
        const double fs = 48000.0;
        Params base; base.bus = (float) B_VOCAL; base.ds = 1; base.dsf = 5500; base.dsthr = -12; base.dsrng = 6;
        for (int v = 0; v < 2; ++v)
        {
            const auto in = voice (v, fs, 4.0, -200.0);
            std::vector<float> ds;
            runDs (base, in, fs, &ds);
            int shown = 0; float worst = 0;
            for (int i = 0; i < in.n(); ++i)
            {
                worst = std::min (worst, ds[(size_t) i]);
                if (ds[(size_t) i] < 0 && (i == 0 || ds[(size_t) i - 1] == 0) && shown++ < 12)
                    std::printf ("voice %d: cut starts at %.4f s (in syllable %.3f s), input %.2e\n", v, i / fs, std::fmod (i / fs, kSyl), (double) in.L[(size_t) i]);
            }
            std::printf ("voice %d: deepest cut %.3f dB\n", v, (double) worst);
            {
                const auto o = runDs (base, in, fs, nullptr);
                int nd = 0, first = -1;
                for (int i = 0; i < in.n(); ++i) if (std::memcmp (&o.L[(size_t) i], &in.L[(size_t) i], 4) != 0) { if (first < 0) first = i; ++nd; }
                std::printf ("voice %d: %d samples differ, first at %d (%.4f s): in %.9g out %.9g\n", v, nd, first, first / fs,
                             first >= 0 ? (double) in.L[(size_t) first] : 0.0, first >= 0 ? (double) o.L[(size_t) first] : 0.0);
            }
        }
        return 0;
    }
    if (argc > 1 && std::strcmp (argv[1], "--sub") == 0)
    {
        //  energy below 15 Hz (two cascaded 2nd-order low-passes) against the
        //  whole output, the rock loop at -18 LUFS
        const double fs = 48000.0;
        auto in = drumLoop (fs, 8.0, 0.5);
        const double g = std::pow (10.0, (-18.0 - integratedLoudness (in.L.data(), in.R.data(), in.n(), fs)) / 20.0);
        for (auto* v : { &in.L, &in.R }) for (float& x : *v) x = (float) (x * g);
        auto sub = [&] (const std::vector<float>& y)
        {
            auto c = de::design (de::F_LP, 15.0, fs, 0, 0.7071);
            de::Biquad a, b; double e = 0, t = 0;
            for (int i = 0; i < (int) y.size(); ++i)
            {
                const double v = b.tick (c, a.tick (c, y[(size_t) i]));
                if (i > 2 * fs) { e += v * v; t += (double) y[(size_t) i] * y[(size_t) i]; }
            }
            return 10.0 * std::log10 (std::max (1e-30, e / t));
        };
        Params off; std::printf ("sat off: %.1f dB below 15 Hz\n", sub (run (off, in, fs).L));
        for (double ch : { 0.5, 1.0 })
            for (double d : { 6.0, 12.0, 18.0, 24.0 })
            {
                Params p; p.sat = 1; p.sdrive = (float) d; p.schar = (float) ch;
                std::printf ("CHARACTER %.1f DRIVE %2.0f: %.1f dB below 15 Hz\n", ch, d, sub (run (p, in, fs).L));
            }
        return 0;
    }
    if (argc > 1 && std::strcmp (argv[1], "--cpu") == 0) { cpu(); return 0; }
    testOversampler();
    testNeutral();
    testCompressor();
    testTransient();
    testSaturation();
    testSubsonic();
    testLoudness();
    testListen();
    std::printf ("preset levels after LISTEN (both judge kits)\n");
    levels();
    testPresetsAndRates();
    testLocks();
    testAmount();
    testDeesser();
    testBuses();
    cpu();
    std::printf ("\n%d checks - %s\n", checks, failures == 0 ? "ALL CLEAR" : "FAILURES");
    return failures == 0 ? 0 : 1;
}
