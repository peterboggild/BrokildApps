#pragma once

// LEGION review - the measurements, written against rv::ShiftFn so the same
// code measures the shipped engine and any prototype.

#include "adapt.h"

namespace rv
{

//  called before each steady case with the vowel being sung (lets a prototype
//  be handed the true tract - the "oracle" that proves the probe can pass)
inline std::function<void (const Vowel&)>& caseHook() { static std::function<void (const Vowel&)> h; return h; }

inline const char* detailName (int d) { return d == 0 ? "TIGHT" : (d == 1 ? "NATURAL" : "SMOOTH"); }

// ---------------------------------------------------------------------------
// 1. steady vowels: envelope error, purity, crest, level modulation
inline void secSteady (const ShiftFn& fn, const char* label, double fs, bool brief = false)
{
    std::printf ("\n== STEADY VOWELS [%s] fs=%.0f ==\n", label, fs);
    std::printf ("vowel  f0   shift detail | envErr envMax | resid  | crest  ref   lo..hi    | mod   ref  | level\n");
    const double f0s[] = { 90, 130, 180, 260, 370, 520, 740 };
    const double shifts[] = { 7, 12, -5, -12 };
    const int n = (int) (2.6 * fs);
    double worstEnv = 0, sumEnv = 0, sumCrestLoss = 0, sumResid = 0; int cnt = 0;
    for (int vi = 0; vi < 2; ++vi)
    {
        const Vowel v = vi == 0 ? vowelA() : vowelI();
        for (double f0 : f0s)
        {
            if (brief && (f0 == 130 || f0 == 370 || f0 == 740)) continue;
            std::vector<float> in;
            sing (in, constF0 (n, f0), fs, v);
            for (double st : shifts)
            {
                if (brief && (st == -5)) continue;
                const double p = std::pow (2.0, st / 12.0);
                if (f0 * p > 1500 || f0 * p < 40) continue;
                std::vector<float> ref, out;
                sing (ref, constF0 (n, f0 * p), fs, v);
                Shift s; s.semis = st; s.detail = 1;
                if (caseHook()) caseHook() (v);
                fn (in, s, fs, out);
                const Steady m = steadyMetrics (out, ref, in, f0 * p, fs, (int) (1.4 * fs), (int) (2.4 * fs));
                std::printf ("  %c   %4.0f  %+4.0f  %-7s | %5.2f  %5.2f  | %6.1f | %5.1f %5.1f %5.1f..%-5.1f | %4.2f %4.2f | %+5.1f\n",
                             vi == 0 ? 'a' : 'i', f0, st, detailName (s.detail), m.envErr, m.envMax, m.resid,
                             m.crest, m.crestRef, m.crestLo, m.crestHi, m.mod, m.modRef, m.levelDb);
                worstEnv = std::max (worstEnv, m.envErr); sumEnv += m.envErr;
                sumCrestLoss += m.crestRef - m.crest; sumResid += m.resid; ++cnt;
            }
        }
    }
    std::printf ("SUMMARY steady [%s]: mean envErr %.2f dB, worst %.2f dB, mean crest loss %.2f dB, mean resid %.1f dB (%d cases)\n",
                 label, sumEnv / cnt, worstEnv, sumCrestLoss / cnt, sumResid / cnt, cnt);
}

// 1b. the DETAIL switch against pitch: which window is right where
inline void secDetail (const ShiftFn& fn, const char* label, double fs)
{
    std::printf ("\n== DETAIL vs F0, vowel a, +7 st [%s] ==\n", label);
    std::printf ("  f0   detail  | envErr | resid  | crest  ref  | mod\n");
    const double f0s[] = { 80, 100, 130, 180, 260, 520, 800 };
    const int n = (int) (2.6 * fs);
    for (double f0 : f0s)
    {
        std::vector<float> in, ref;
        sing (in, constF0 (n, f0), fs, vowelA());
        const double p = std::pow (2.0, 7.0 / 12.0);
        sing (ref, constF0 (n, f0 * p), fs, vowelA());
        for (int d = 0; d < 3; ++d)
        {
            std::vector<float> out;
            Shift s; s.semis = 7; s.detail = d;
            if (caseHook()) caseHook() (vowelA());
            fn (in, s, fs, out);
            const Steady m = steadyMetrics (out, ref, in, f0 * p, fs, (int) (1.4 * fs), (int) (2.4 * fs));
            std::printf (" %4.0f  %-7s | %5.2f  | %6.1f | %5.1f %5.1f | %4.2f\n", f0, detailName (d), m.envErr, m.resid, m.crest, m.crestRef, m.mod);
        }
    }
}

// 1c. FORMANT knob and level against shift
inline void secFormant (const ShiftFn& fn, const char* label, double fs)
{
    std::printf ("\n== FORMANT KNOB (pitch 0) and LEVEL vs SHIFT [%s] ==\n", label);
    const int n = (int) (2.6 * fs);
    for (double f0 : { 130.0, 260.0 })
    {
        std::vector<float> in;
        sing (in, constF0 (n, f0), fs, vowelA());
        for (double fs_ : { -6.0, -3.0, 3.0, 6.0 })
        {
            std::vector<float> ref, out;
            SingOpts o; o.formantQ = std::pow (2.0, fs_ / 12.0);
            sing (ref, constF0 (n, f0), fs, vowelA(), o);
            Shift s; s.formant = fs_;
            fn (in, s, fs, out);
            const Steady m = steadyMetrics (out, ref, in, f0, fs, (int) (1.4 * fs), (int) (2.4 * fs));
            std::printf ("  f0 %3.0f formant %+3.0f st: envErr %5.2f dB (max %5.2f) resid %6.1f crest %4.1f ref %4.1f level %+5.1f dB\n",
                         f0, fs_, m.envErr, m.envMax, m.resid, m.crest, m.crestRef, m.levelDb);
        }
    }
    std::vector<float> in;
    sing (in, constF0 (n, 180.0), fs, vowelA());
    std::printf ("  level of the shifted voice re the input (vowel a, 180 Hz):");
    for (double st : { -12.0, -7.0, -3.0, 0.0, 3.0, 7.0, 12.0 })
    {
        std::vector<float> out;
        Shift s; s.semis = st;
        fn (in, s, fs, out);
        std::printf ("  %+.0f st: %+.1f dB", st, dB (rmsOf (out.data() + (int) (1.4 * fs), (int) fs) / rmsOf (in.data() + (int) (1.4 * fs), (int) fs)));
    }
    std::printf ("\n");
    //  unity transparency
    {
        std::vector<float> out;
        Shift s;
        fn (in, s, fs, out);
        double e = 0, r = 0;
        for (int i = (int) (0.5 * fs); i < (int) (2.4 * fs); ++i) { const double d = out[(size_t) i] - in[(size_t) i]; e += d * d; r += (double) in[(size_t) i] * in[(size_t) i]; }
        std::printf ("  unity shift error: %.1f dB\n", 10.0 * std::log10 (e / r + 1e-30));
    }
}

// ---------------------------------------------------------------------------
// 2. vibrato, glide: does the pitch follow, and does the pulse survive it
inline std::vector<double> centsContour (const std::vector<float>& x, double fs, double lo, double hi, double ref, int a, int b)
{
    std::vector<double> c;
    const int w = (int) (0.040 * fs), hop = (int) (0.005 * fs);
    for (int s = a; s + w <= b; s += hop)
    {
        const double f = acfF0 (x.data() + s, w, fs, lo, hi);
        c.push_back (f > 0 ? 1200.0 * std::log2 (f / ref) : 0.0);
    }
    return c;
}

inline void fitSine (const std::vector<double>& c, double rate, double dt, double& depth, double& phase, double& resid)
{
    //  least squares c = m + A sin + B cos
    double sm = 0, ss = 0, sc = 0, s2 = 0, c2 = 0, scs = 0, ys = 0, yc = 0, y = 0;
    const int n = (int) c.size();
    for (int i = 0; i < n; ++i)
    {
        const double a = 2.0 * kPi * rate * i * dt, s = std::sin (a), co = std::cos (a);
        sm += 1; ss += s; sc += co; s2 += s * s; c2 += co * co; scs += s * co; y += c[(size_t) i]; ys += c[(size_t) i] * s; yc += c[(size_t) i] * co;
    }
    //  solve 3x3 by Cramer (well conditioned over whole cycles)
    const double M[3][3] = { { sm, ss, sc }, { ss, s2, scs }, { sc, scs, c2 } };
    const double Y[3] = { y, ys, yc };
    auto det = [] (const double m[3][3]) { return m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1]) - m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0]) + m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]); };
    const double D = det (M);
    double sol[3];
    for (int j = 0; j < 3; ++j)
    {
        double T[3][3];
        for (int r = 0; r < 3; ++r) for (int q = 0; q < 3; ++q) T[r][q] = q == j ? Y[r] : M[r][q];
        sol[j] = det (T) / D;
    }
    depth = std::sqrt (sol[1] * sol[1] + sol[2] * sol[2]);
    phase = std::atan2 (sol[2], sol[1]);
    double e = 0;
    for (int i = 0; i < n; ++i)
    {
        const double a = 2.0 * kPi * rate * i * dt;
        const double d = c[(size_t) i] - sol[0] - sol[1] * std::sin (a) - sol[2] * std::cos (a);
        e += d * d;
    }
    resid = std::sqrt (e / n);
}

inline void secVibrato (const ShiftFn& fn, const char* label, double fs)
{
    std::printf ("\n== VIBRATO and GLIDE [%s] ==\n", label);
    const int n = (int) (3.0 * fs);
    struct Case { double f0, rate, cents, st; int detail; };
    const Case cases[] = { { 220, 5.5, 50, 7, 1 }, { 220, 5.5, 50, -5, 1 }, { 440, 6.0, 100, 4, 1 }, { 130, 5.0, 40, 12, 1 },
                           { 660, 6.0, 80, -12, 1 }, { 660, 6.0, 80, -12, 0 }, { 660, 6.0, 80, 4, 1 }, { 660, 6.0, 80, 4, 0 }, { 880, 6.0, 100, -5, 1 }, { 880, 6.0, 100, -5, 0 } };
    for (const Case& c : cases)
    {
        const double p = std::pow (2.0, c.st / 12.0);
        std::vector<float> in, ref, out;
        sing (in, vibF0 (n, fs, c.f0, c.rate, c.cents), fs, vowelA());
        sing (ref, vibF0 (n, fs, c.f0 * p, c.rate, c.cents), fs, vowelA());
        Shift s; s.semis = c.st; s.detail = c.detail;
        fn (in, s, fs, out);
        const int a = (int) (1.0 * fs), b = (int) (2.8 * fs);
        const double fo = c.f0 * p;
        const auto ci = centsContour (ref, fs, fo * 0.8, fo * 1.25, fo, a, b);
        const auto co = centsContour (out, fs, fo * 0.8, fo * 1.25, fo, a, b);
        double d1, p1, r1, d2, p2, r2;
        fitSine (ci, c.rate, 0.005, d1, p1, r1);
        fitSine (co, c.rate, 0.005, d2, p2, r2);
        double lag = (p1 - p2) / (2.0 * kPi * c.rate) * 1000.0;
        const double per = 1000.0 / c.rate;
        while (lag > per / 2) lag -= per;
        while (lag < -per / 2) lag += per;
        double mean = 0; for (double v : co) mean += v; mean /= co.size();
        std::printf ("  f0 %3.0f vib %.1f Hz +-%3.0f ct, %+3.0f st %-7s: depth %5.1f ct (ideal %5.1f), lag %+5.1f ms, tuning %+5.1f ct, wobble %4.1f ct (ideal %4.1f) | crest %4.1f ref %4.1f | mod %4.2f ref %4.2f\n",
                     c.f0, c.rate, c.cents, c.st, detailName (c.detail), d2, d1, lag, mean, r2, r1,
                     crestDb (out.data() + a, b - a), crestDb (ref.data() + a, b - a),
                     levelMod (out.data() + a, b - a, fs, fo), levelMod (ref.data() + a, b - a, fs, fo));
    }
    //  glide: an octave in 0.4 s
    {
        std::vector<double> f ((size_t) n);
        for (int i = 0; i < n; ++i)
        {
            const double t = i / fs;
            const double u = std::min (1.0, std::max (0.0, (t - 1.2) / 0.4));
            f[(size_t) i] = 160.0 * std::pow (2.0, u);
        }
        std::vector<float> in, out, ref;
        sing (in, f, fs, vowelA());
        const double p = std::pow (2.0, 7.0 / 12.0);
        std::vector<double> f2 = f; for (double& v : f2) v *= p;
        sing (ref, f2, fs, vowelA());
        Shift s; s.semis = 7;
        fn (in, s, fs, out);
        const int a = (int) (1.1 * fs), b = (int) (1.75 * fs);
        const auto ci = centsContour (ref, fs, 120, 800, 160.0 * p, a, b);
        const auto co = centsContour (out, fs, 120, 800, 160.0 * p, a, b);
        double e = 0, mx = 0;
        for (size_t i = 0; i < ci.size(); ++i) { const double d = co[i] - ci[i]; e += d * d; mx = std::max (mx, std::abs (d)); }
        std::printf ("  octave glide in 0.4 s, +7 st: pitch error rms %.1f ct, worst %.1f ct | crest %4.1f ref %4.1f\n",
                     std::sqrt (e / ci.size()), mx, crestDb (out.data() + a, b - a), crestDb (ref.data() + a, b - a));
    }
}

// ---------------------------------------------------------------------------
// 3. transients
inline double energy (const std::vector<float>& x, int a, int b)
{
    double e = 0;
    a = std::max (0, a); b = std::min ((int) x.size(), b);
    for (int i = a; i < b; ++i) e += (double) x[(size_t) i] * x[(size_t) i];
    return e;
}

inline void highpass (std::vector<float>& x, double fc, double fs)
{
    //  two cascaded one-pole high-passes; enough to isolate a burst band
    for (int pass = 0; pass < 2; ++pass)
    {
        const double a = std::exp (-2.0 * kPi * fc / fs);
        double lp = 0;
        for (float& v : x) { lp = a * lp + (1 - a) * v; v = (float) (v - lp); }
    }
}

inline void spread (const std::vector<float>& x, int a, int b, double fs, double& centreMs, double& stdMs, double& w90Ms)
{
    double e = 0, m = 0;
    for (int i = a; i < b; ++i) { const double p = (double) x[(size_t) i] * x[(size_t) i]; e += p; m += p * i; }
    m /= e + 1e-30;
    double v = 0;
    for (int i = a; i < b; ++i) { const double p = (double) x[(size_t) i] * x[(size_t) i]; v += p * (i - m) * (i - m); }
    centreMs = m / fs * 1000.0;
    stdMs = std::sqrt (v / (e + 1e-30)) / fs * 1000.0;
    //  shortest-ish window holding 90 %: trim 5 % from each side
    double acc = 0; int lo = a, hi = b;
    for (int i = a; i < b; ++i) { acc += (double) x[(size_t) i] * x[(size_t) i]; if (acc >= 0.05 * e) { lo = i; break; } }
    acc = 0;
    for (int i = b - 1; i >= a; --i) { acc += (double) x[(size_t) i] * x[(size_t) i]; if (acc >= 0.05 * e) { hi = i; break; } }
    w90Ms = (hi - lo) / fs * 1000.0;
}

inline void secTransient (const ShiftFn& fn, const char* label, double fs)
{
    std::printf ("\n== TRANSIENTS [%s] ==\n", label);
    const int n = (int) (1.6 * fs);
    const int t0 = (int) (0.8 * fs);
    for (double st : { 0.0, 7.0, -12.0 })
    {
        //  a click
        //  ONE glottal pulse through the tract (a bare unit impulse has a
        //  flat spectrum with no peaks at all, which the engine passes
        //  through unshifted - a degenerate case that proves nothing)
        std::vector<float> in ((size_t) n, 0.0f), out;
        {
            Reson r[3]; const Vowel v = vowelA();
            for (int j = 0; j < 3; ++j) r[j].set (v.F[j], v.B[j] * 4.0, fs);
            for (int i = 0; i < (int) (0.03 * fs); ++i)
            {
                double y = i == 0 ? 20.0 : 0.0;
                for (int j = 0; j < 3; ++j) y = r[j].tick (y);
                in[(size_t) (t0 + i)] = (float) y;
            }
        }
        Shift s; s.semis = st;
        fn (in, s, fs, out);
        const double tot = energy (out, 0, n);
        const double near2 = energy (out, t0 - (int) (0.002 * fs), t0 + (int) (0.002 * fs) + 1);
        const double pre = energy (out, 0, t0 - (int) (0.002 * fs));
        double c, sd, w90;
        spread (out, t0 - (int) (0.2 * fs), t0 + (int) (0.2 * fs), fs, c, sd, w90);
        double ci, sdi, w90i;
        spread (in, t0 - (int) (0.2 * fs), t0 + (int) (0.2 * fs), fs, ci, sdi, w90i);
        (void) near2;
        std::printf ("  single pulse, %+3.0f st: energy before -2 ms %6.1f dB, 90 %% of energy within %5.2f ms (input %5.2f), level %+5.1f dB\n",
                     st, 10 * std::log10 (pre / (tot + 1e-30) + 1e-20), w90, w90i,
                     10 * std::log10 (tot / (energy (in, 0, n) + 1e-30) + 1e-30));
    }
    for (double st : { 7.0, -5.0 })
    {
        //  a "t": 6 ms noise burst, 3-9 kHz, then a vowel 70 ms later
        std::vector<float> in ((size_t) n, 0.0f), out, bn;
        bandNoise (bn, (int) (0.006 * fs), fs, 5500, 4000, 0.3, 11);
        for (size_t i = 0; i < bn.size(); ++i)
        {
            const double h = std::sin (kPi * (i + 0.5) / bn.size());
            in[(size_t) t0 + i] = (float) (bn[i] * h);
        }
        std::vector<double> f ((size_t) n, 0.0);
        for (int i = t0 + (int) (0.07 * fs); i < n - (int) (0.2 * fs); ++i) f[(size_t) i] = 170.0;
        std::vector<float> vw;
        SingOpts o;
        sing (vw, f, fs, vowelA(), o);
        for (int i = 0; i < n; ++i) in[(size_t) i] += vw[(size_t) i];
        Shift s; s.semis = st;
        fn (in, s, fs, out);
        std::vector<float> hi = in, ho = out;
        highpass (hi, 3000, fs); highpass (ho, 3000, fs);
        const int a = t0 - (int) (0.05 * fs), b = t0 + (int) (0.055 * fs);
        double c1, s1, w1, c2, s2, w2;
        spread (hi, a, b, fs, c1, s1, w1);
        spread (ho, a, b, fs, c2, s2, w2);
        const double pre = energy (ho, a, t0 - (int) (0.003 * fs)) / (energy (ho, a, b) + 1e-30);
        std::printf ("  't' burst (6 ms) before a vowel, %+3.0f st: 90 %% width %4.1f ms -> %4.1f ms, std %4.2f -> %4.2f ms, energy arriving early %5.1f dB, burst level %+5.1f dB\n",
                     st, w1, w2, s1, s2, 10 * std::log10 (pre + 1e-20), 10 * std::log10 (energy (ho, a, b) / energy (hi, a, b)));
        //  the vowel's own onset: how much sound before the singer starts
        const int on = t0 + (int) (0.07 * fs);
        const double steady = energy (out, on + (int) (0.15 * fs), on + (int) (0.25 * fs)) / (0.1 * fs);
        const double before = energy (out, on - (int) (0.030 * fs), on - (int) (0.005 * fs)) / (0.025 * fs);
        const double beforeIn = energy (in, on - (int) (0.030 * fs), on - (int) (0.005 * fs)) / (0.025 * fs);
        //  time to reach -3 dB of steady level (20 ms rms)
        int reach = -1;
        const int w = (int) (0.01 * fs);
        for (int i = on - (int) (0.04 * fs); i < on + (int) (0.2 * fs); ++i)
            if (energy (out, i, i + w) / w >= 0.5 * steady) { reach = i; break; }
        std::printf ("      vowel onset: level 30..5 ms before it %5.1f dB re steady (input %5.1f), reaches -3 dB %+5.1f ms from the true onset\n",
                     10 * std::log10 (before / steady + 1e-20), 10 * std::log10 (beforeIn / steady + 1e-20), (reach - on) / fs * 1000.0);
    }
}

// ---------------------------------------------------------------------------
// 4. sibilants and breath
inline double centroid (const std::vector<float>& x, int a, int n, double fs)
{
    //  first-difference estimate is poor for noise; do it by band energies with a DFT bank
    const int N = 4096;
    std::vector<double> acc ((size_t) (N / 2), 0.0);
    std::vector<double> re ((size_t) N), im ((size_t) N);
    for (int s = a; s + N <= a + n; s += N / 2)
    {
        //  plain O(N^2/..) is too slow; use a radix-2 here
        for (int i = 0; i < N; ++i) { re[(size_t) i] = x[(size_t) (s + i)] * (0.5 - 0.5 * std::cos (2 * kPi * i / N)); im[(size_t) i] = 0; }
        for (int i = 1, j = 0; i < N; ++i) { int bit = N >> 1; for (; j & bit; bit >>= 1) j ^= bit; j ^= bit; if (i < j) { std::swap (re[(size_t) i], re[(size_t) j]); std::swap (im[(size_t) i], im[(size_t) j]); } }
        for (int len = 2; len <= N; len <<= 1)
        {
            const double ang = -2 * kPi / len, wr = std::cos (ang), wi = std::sin (ang);
            for (int b = 0; b < N; b += len)
            {
                double cr = 1, ci = 0;
                for (int k = 0; k < len / 2; ++k)
                {
                    const double ur = re[(size_t) (b + k)], ui = im[(size_t) (b + k)];
                    const double vr = re[(size_t) (b + k + len / 2)] * cr - im[(size_t) (b + k + len / 2)] * ci;
                    const double vi = re[(size_t) (b + k + len / 2)] * ci + im[(size_t) (b + k + len / 2)] * cr;
                    re[(size_t) (b + k)] = ur + vr; im[(size_t) (b + k)] = ui + vi;
                    re[(size_t) (b + k + len / 2)] = ur - vr; im[(size_t) (b + k + len / 2)] = ui - vi;
                    const double t = cr * wr - ci * wi; ci = cr * wi + ci * wr; cr = t;
                }
            }
        }
        for (int k = 0; k < N / 2; ++k) acc[(size_t) k] += re[(size_t) k] * re[(size_t) k] + im[(size_t) k] * im[(size_t) k];
    }
    double e = 0, m = 0;
    for (int k = 1; k < N / 2; ++k) { e += acc[(size_t) k]; m += acc[(size_t) k] * k * fs / N; }
    return m / (e + 1e-30);
}

inline double fastMod (const std::vector<float>& x, int a, int n, double fs, double winMs)
{
    const int w = std::max (8, (int) (winMs * 0.001 * fs));
    std::vector<double> v;
    for (int s = a; s + w <= a + n; s += w / 2)
        v.push_back (10 * std::log10 (energy (x, s, s + w) / w + 1e-20));
    double m = 0; for (double d : v) m += d; m /= v.size();
    double sd = 0; for (double d : v) sd += (d - m) * (d - m);
    return std::sqrt (sd / v.size());
}

inline double kurt (const std::vector<float>& x, int a, int n)
{
    double m2 = 0, m4 = 0;
    for (int i = a; i < a + n; ++i) { const double v = x[(size_t) i]; m2 += v * v; m4 += v * v * v * v; }
    m2 /= n; m4 /= n;
    return m4 / (m2 * m2 + 1e-30);
}

inline void secSibilant (const ShiftFn& fn, const char* label, double fs)
{
    std::printf ("\n== SIBILANT 's' (noise, 6.5 kHz) and BREATH [%s] ==\n", label);
    const int n = (int) (2.0 * fs);
    std::vector<float> in;
    bandNoise (in, n, fs, 6500, 3000, 0.25, 5);
    const int a = (int) (0.7 * fs), len = (int) (1.0 * fs);
    std::printf ("  input: centroid %5.0f Hz, 5 ms level flutter %4.2f dB, 20 ms flutter %4.2f dB, kurtosis %4.2f\n",
                 centroid (in, a, len, fs), fastMod (in, a, len, fs, 5), fastMod (in, a, len, fs, 20), kurt (in, a, len));
    for (double st : { 0.0, 4.0, 7.0, 12.0, -5.0, -12.0 })
    {
        std::vector<float> out;
        Shift s; s.semis = st;
        fn (in, s, fs, out);
        std::printf ("  %+3.0f st: centroid %5.0f Hz, level %+5.1f dB, 5 ms flutter %4.2f dB, 20 ms flutter %4.2f dB, kurtosis %4.2f\n",
                     st, centroid (out, a, len, fs), dB (rmsOf (out.data() + a, len) / rmsOf (in.data() + a, len)),
                     fastMod (out, a, len, fs, 5), fastMod (out, a, len, fs, 20), kurt (out, a, len));
    }
    //  an 's' of 90 ms with sharp edges: how long is it afterwards
    {
        std::vector<float> x ((size_t) n, 0.0f), out;
        const int t0 = (int) (0.8 * fs), d = (int) (0.09 * fs);
        for (int i = 0; i < d; ++i)
        {
            const double e = std::min (1.0, std::min (i, d - 1 - i) / (0.003 * fs));
            x[(size_t) (t0 + i)] = (float) (in[(size_t) (t0 + i)] * e);
        }
        for (double st : { 7.0, -12.0 })
        {
            Shift s; s.semis = st;
            fn (x, s, fs, out);
            double c1, s1, w1, c2, s2, w2;
            spread (x, t0 - (int) (0.1 * fs), t0 + d + (int) (0.1 * fs), fs, c1, s1, w1);
            spread (out, t0 - (int) (0.1 * fs), t0 + d + (int) (0.1 * fs), fs, c2, s2, w2);
            const double pre = energy (out, t0 - (int) (0.1 * fs), t0 - (int) (0.003 * fs)) / (energy (out, t0 - (int) (0.1 * fs), t0 + d + (int) (0.1 * fs)) + 1e-30);
            std::printf ("  90 ms 's', %+3.0f st: 90 %% width %5.1f -> %5.1f ms, energy before the onset %5.1f dB\n", st, w1, w2, 10 * std::log10 (pre + 1e-20));
        }
    }
    //  breathy voice: is the breath still noise after the shift? Measure the
    //  noise between harmonics relative to the harmonics, input vs output
    {
        const int m = (int) (2.6 * fs);
        std::vector<float> v, ref;
        SingOpts o; o.breath = 0.05;
        sing (v, constF0 (m, 220), fs, vowelA(), o);
        const double p = std::pow (2.0, 7.0 / 12.0);
        sing (ref, constF0 (m, 220 * p), fs, vowelA(), o);
        std::vector<float> out;
        Shift s; s.semis = 7;
        fn (v, s, fs, out);
        const Steady mi = steadyMetrics (ref, ref, ref, 220 * p, fs, (int) (1.4 * fs), (int) (2.4 * fs));
        const Steady mo = steadyMetrics (out, ref, v, 220 * p, fs, (int) (1.4 * fs), (int) (2.4 * fs));
        std::printf ("  breathy vowel 220 Hz +7: noise-to-harmonic %5.1f dB (a breathy singer at that pitch: %5.1f dB)\n", mo.resid, mi.resid);
    }
}

// ---------------------------------------------------------------------------
// 5. rough voice: a period-doubled (subharmonic) source
inline void secRough (const ShiftFn& fn, const char* label, double fs)
{
    std::printf ("\n== ROUGH VOICE (period doubling, subharmonic at f0/2) [%s] ==\n", label);
    const int n = (int) (2.6 * fs);
    for (double f0 : { 140.0, 240.0, 400.0 })
        for (double st : { 7.0, -5.0 })
        {
            const double p = std::pow (2.0, st / 12.0);
            SingOpts o; o.subharm = 0.6;
            std::vector<float> in, ref, out;
            sing (in, constF0 (n, f0), fs, vowelA(), o);
            sing (ref, constF0 (n, f0 * p), fs, vowelA(), o);
            Shift s; s.semis = st;
            fn (in, s, fs, out);
            auto subRatio = [&] (const std::vector<float>& x, double f) -> double
            {
                double h = 0, sub = 0;
                const int a = (int) (1.4 * fs), len = (int) fs;
                for (int k = 1; k * f < 4000; ++k)
                {
                    const double ah = toneAmp (x.data() + a, len, k * f, fs);
                    const double as = toneAmp (x.data() + a, len, (k - 0.5) * f, fs);
                    h += ah * ah; sub += as * as;
                }
                return 10 * std::log10 (sub / (h + 1e-30) + 1e-20);
            };
            const Steady m = steadyMetrics (out, ref, in, f0 * p * 0.5, fs, (int) (1.4 * fs), (int) (2.4 * fs));
            std::printf ("  f0 %3.0f %+3.0f st: subharmonic re harmonics %5.1f dB (ideal %5.1f) | noise %6.1f dB | mod %4.2f ref %4.2f\n",
                         f0, st, subRatio (out, f0 * p), subRatio (ref, f0 * p), m.resid, m.mod, m.modRef);
        }
}

} // namespace rv
