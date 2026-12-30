#pragma once

// LEGION review 2026-12-30 - shared pieces of the review probes.
//
// A synthetic singer whose formants, pitch and pulse shape are KNOWN, so that
// "what a perfect shifter would have produced" can be synthesised directly
// and compared with what the engine did:
//
//      source : band-limited harmonic sum, amplitude 1/k, all cosines in
//               phase (a pulse train with -6 dB/oct tilt), f0 given per
//               sample so vibrato, jitter and glides are exact
//      tract  : five two-pole resonators in cascade (minimum phase)
//      extras : breath noise (modulated by the glottal cycle), subharmonic
//               roughness, a noise "s", a burst "t"
//
// Plain C++17, no JUCE.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#if defined(_M_X64) || defined(__SSE2__)
 #include <xmmintrin.h>
 #include <pmmintrin.h>
#endif

namespace rv
{

constexpr double kPi = 3.14159265358979323846;

inline void flushDenormals()
{
#if defined(_M_X64) || defined(__SSE2__)
    _MM_SET_FLUSH_ZERO_MODE (_MM_FLUSH_ZERO_ON);
    _MM_SET_DENORMALS_ZERO_MODE (_MM_DENORMALS_ZERO_ON);
#endif
}

struct Rng
{
    uint32_t s = 0x2545F491u;
    explicit Rng (uint32_t seed = 1) : s (seed * 2654435761u + 12345u) {}
    double u01() { s = 1664525u * s + 1013904223u; return (double) (s >> 8) / 16777216.0; }
    double pm()  { return 2.0 * u01() - 1.0; }
    double gauss() { double a = 0; for (int i = 0; i < 12; ++i) a += u01(); return a - 6.0; }
};

struct Vowel { double F[5]; double B[5]; };

inline Vowel vowelA() { return { { 800, 1150, 2900, 3900, 4950 }, { 80, 90, 120, 130, 140 } }; }
inline Vowel vowelI() { return { { 270, 2140, 2950, 3900, 4950 }, { 60, 90, 100, 120, 120 } }; }
inline Vowel vowelU() { return { { 325,  700, 2700, 3800, 4950 }, { 50, 60, 170, 180, 200 } }; }
inline Vowel vowelE() { return { { 530, 1840, 2480, 3600, 4950 }, { 60, 90, 120, 150, 200 } }; }

struct Reson
{
    double a1 = 0, a2 = 0, g = 1, y1 = 0, y2 = 0;
    void set (double f, double bw, double fs)
    {
        const double r = std::exp (-kPi * bw / fs);
        a1 = 2.0 * r * std::cos (2.0 * kPi * f / fs);
        a2 = -r * r;
        g  = 1.0 - a1 - a2;          // unity gain at DC
    }
    double tick (double x)
    {
        const double y = g * x + a1 * y1 + a2 * y2;
        y2 = y1; y1 = y;
        return y;
    }
    //  |H| at frequency f
    double mag (double f, double fs) const
    {
        const double w = 2.0 * kPi * f / fs;
        const double re = 1.0 - a1 * std::cos (w) - a2 * std::cos (2 * w);
        const double im = a1 * std::sin (w) + a2 * std::sin (2 * w);
        return g / std::sqrt (re * re + im * im);
    }
};

//  the tract's exact magnitude at f, formants scaled by q
inline double tractMag (const Vowel& v, double q, double f, double fs)
{
    double m = 1.0;
    for (int i = 0; i < 5; ++i)
    {
        if (v.F[i] * q > 0.47 * fs) continue;
        Reson r; r.set (v.F[i] * q, v.B[i] * q, fs);
        m *= r.mag (f, fs);
    }
    return m;
}

struct SingOpts
{
    double amp       = 0.004;    // fixed gain (peak-normalised target if normalise)
    double breath    = 0.0;      // noise relative to the voiced part (linear)
    double subharm   = 0.0;      // 0..1 amplitude modulation at f0/2 (rough voice)
    double formantQ  = 1.0;      // scales every formant (body size)
    double tiltExp   = 1.0;      // harmonic k has amplitude k^-tiltExp
    uint32_t seed    = 7;
    bool   normalise = false;  // fixed gain, so levels of two renders compare
};

//  f0[i] in Hz per sample; 0 = unvoiced (source silent there, with a short
//  fade so the edges are not clicks)
inline void sing (std::vector<float>& out, const std::vector<double>& f0, double fs,
                  const Vowel& v, const SingOpts& o = SingOpts())
{
    const int n = (int) f0.size();
    std::vector<double> src ((size_t) n, 0.0);
    Rng rng (o.seed);

    double ph = 0.0;
    double gate = 0.0;
    const double aGate = 1.0 - std::exp (-1.0 / (0.004 * fs));
    for (int i = 0; i < n; ++i)
    {
        const double f = f0[(size_t) i];
        gate += aGate * ((f > 0 ? 1.0 : 0.0) - gate);
        if (f <= 0.0 && gate < 1e-4) { continue; }
        const double fUse = f > 0 ? f : 100.0;
        ph += 2.0 * kPi * fUse / fs;
        if (ph > 2.0 * kPi * 64.0) ph -= 2.0 * kPi * 64.0;     // keeps cos(k*ph/2) continuous too
        const int K = std::max (1, (int) (0.45 * fs / fUse));
        //  sum_{k=1..K} cos(k ph) / k^tilt  - recurrence on cos/sin
        const double c1 = std::cos (ph), s1 = std::sin (ph);
        double ck = 1.0, sk = 0.0, acc = 0.0;
        for (int k = 1; k <= K; ++k)
        {
            const double cn = ck * c1 - sk * s1;
            sk = sk * c1 + ck * s1;
            ck = cn;
            const double a = (o.tiltExp == 1.0) ? 1.0 / k : std::pow ((double) k, -o.tiltExp);
            //  gentle roll-off of the last 10 % so a gliding f0 does not pop harmonics in
            const double edge = std::min (1.0, (double) (K - k + 1) / (0.1 * K + 1.0));
            acc += a * edge * ck;
        }
        double x = acc;
        if (o.subharm > 0.0) x *= 1.0 + o.subharm * std::cos (0.5 * ph);
        if (o.breath > 0.0)
            x += o.breath * 3.0 * rng.gauss() * (0.6 + 0.4 * std::cos (ph));
        src[(size_t) i] = x * gate;
    }

    Reson r[5];
    bool use[5];
    for (int j = 0; j < 5; ++j)
    {
        use[j] = v.F[j] * o.formantQ < 0.47 * fs;
        r[j].set (v.F[j] * o.formantQ, v.B[j] * o.formantQ, fs);
    }
    out.assign ((size_t) n, 0.0f);
    double peak = 1e-12;
    for (int i = 0; i < n; ++i)
    {
        double y = src[(size_t) i];
        for (int j = 0; j < 5; ++j) if (use[j]) y = r[j].tick (y);
        src[(size_t) i] = y;
        peak = std::max (peak, std::abs (y));
    }
    const double g = o.normalise ? o.amp / peak : o.amp;
    for (int i = 0; i < n; ++i) out[(size_t) i] = (float) (src[(size_t) i] * g);
}

inline std::vector<double> constF0 (int n, double f) { return std::vector<double> ((size_t) n, f); }

//  vibrato rate Hz, depth in cents (peak), starting after delaySec
inline std::vector<double> vibF0 (int n, double fs, double f, double rate, double cents, double delaySec = 0.0)
{
    std::vector<double> o ((size_t) n);
    for (int i = 0; i < n; ++i)
    {
        const double t = i / fs;
        const double d = t > delaySec ? cents * std::sin (2.0 * kPi * rate * (t - delaySec)) : 0.0;
        o[(size_t) i] = f * std::pow (2.0, d / 1200.0);
    }
    return o;
}

//  noise shaped like an "s" (band 4.5 - 9 kHz), or any band
inline void bandNoise (std::vector<float>& out, int n, double fs, double fc, double bw, double amp, uint32_t seed = 3)
{
    Rng rng (seed);
    Reson a, b; a.set (fc, bw, fs); b.set (fc * 1.25, bw, fs);
    out.assign ((size_t) n, 0.0f);
    std::vector<double> t ((size_t) n);
    double pk = 1e-12;
    for (int i = 0; i < n; ++i)
    {
        const double x = rng.gauss();
        t[(size_t) i] = a.tick (x) - 0.0 * b.tick (x);
        pk = std::max (pk, std::abs (t[(size_t) i]));
    }
    for (int i = 0; i < n; ++i) out[(size_t) i] = (float) (t[(size_t) i] * amp / pk);
}

// ---------------------------------------------------------------------------
// measurement

inline double rmsOf (const float* x, int n)
{
    double a = 0; for (int i = 0; i < n; ++i) a += (double) x[i] * x[i];
    return std::sqrt (a / std::max (1, n));
}
inline double peakOf (const float* x, int n)
{
    double a = 0; for (int i = 0; i < n; ++i) a = std::max (a, (double) std::abs (x[i]));
    return a;
}
inline double dB (double x) { return 20.0 * std::log10 (std::max (x, 1e-15)); }

//  amplitude of the sinusoid at exactly f (Hz) in x[0..n), Hann windowed
inline double toneAmp (const float* x, int n, double f, double fs)
{
    double re = 0, im = 0, ws = 0;
    const double w = 2.0 * kPi * f / fs;
    const double c = std::cos (w), s = std::sin (w);
    double cr = 1.0, ci = 0.0;
    for (int i = 0; i < n; ++i)
    {
        const double h = 0.5 - 0.5 * std::cos (2.0 * kPi * (i + 0.5) / n);
        re += h * x[i] * cr; im += h * x[i] * ci; ws += h;
        const double t = cr * c - ci * s; ci = ci * c + cr * s; cr = t;
    }
    return 2.0 * std::sqrt (re * re + im * im) / ws;
}

//  f0 by normalised autocorrelation with parabolic refinement; McLeod-style
//  octave rule (lowest lag whose peak reaches 0.9 of the best)
inline double acfF0 (const float* x, int n, double fs, double lo, double hi, double* strength = nullptr)
{
    const int lmin = std::max (2, (int) (fs / hi)), lmax = std::min (n / 2, (int) (fs / lo));
    std::vector<double> r ((size_t) (lmax + 2), 0.0);
    double best = -1;
    for (int l = lmin - 1; l <= lmax + 1; ++l)
    {
        double a = 0, e1 = 0, e2 = 0;
        const int m = n - l;
        for (int i = 0; i < m; ++i) { a += (double) x[i] * x[i + l]; e1 += (double) x[i] * x[i]; e2 += (double) x[i + l] * x[i + l]; }
        r[(size_t) l] = a / (std::sqrt (e1 * e2) + 1e-20);
    }
    for (int l = lmin; l <= lmax; ++l) if (r[(size_t) l] > r[(size_t) (l - 1)] && r[(size_t) l] >= r[(size_t) (l + 1)]) best = std::max (best, r[(size_t) l]);
    if (best <= 0) { if (strength) *strength = 0; return 0.0; }
    for (int l = lmin; l <= lmax; ++l)
        if (r[(size_t) l] > r[(size_t) (l - 1)] && r[(size_t) l] >= r[(size_t) (l + 1)] && r[(size_t) l] >= 0.9 * best)
        {
            const double ym = r[(size_t) (l - 1)], y0 = r[(size_t) l], yp = r[(size_t) (l + 1)];
            const double den = ym - 2 * y0 + yp;
            const double d = std::abs (den) > 1e-12 ? 0.5 * (ym - yp) / den : 0.0;
            if (strength) *strength = y0;
            return fs / (l + d);
        }
    return 0.0;
}

// ---------------------------------------------------------------------------
inline bool writeWav (const std::string& path, const std::vector<float>& L, const std::vector<float>& R, int fs)
{
    FILE* f = std::fopen (path.c_str(), "wb");
    if (! f) { std::printf ("cannot write %s\n", path.c_str()); return false; }
    const uint32_t n = (uint32_t) L.size();
    const uint16_t ch = 2, bits = 24;
    const uint32_t dataBytes = n * ch * 3;
    auto w32 = [&] (uint32_t v) { std::fwrite (&v, 4, 1, f); };
    auto w16 = [&] (uint16_t v) { std::fwrite (&v, 2, 1, f); };
    std::fwrite ("RIFF", 1, 4, f); w32 (36 + dataBytes); std::fwrite ("WAVE", 1, 4, f);
    std::fwrite ("fmt ", 1, 4, f); w32 (16); w16 (1); w16 (ch); w32 ((uint32_t) fs);
    w32 ((uint32_t) fs * ch * 3); w16 ((uint16_t) (ch * 3)); w16 (bits);
    std::fwrite ("data", 1, 4, f); w32 (dataBytes);
    for (uint32_t i = 0; i < n; ++i)
        for (int c = 0; c < 2; ++c)
        {
            const float x = std::max (-1.0f, std::min (1.0f, c == 0 ? L[i] : R[std::min ((size_t) i, R.size() - 1)]));
            const int32_t v = (int32_t) std::lround ((double) x * 8388607.0);
            const unsigned char b[3] = { (unsigned char) (v & 255), (unsigned char) ((v >> 8) & 255), (unsigned char) ((v >> 16) & 255) };
            std::fwrite (b, 1, 3, f);
        }
    std::fclose (f);
    return true;
}

} // namespace rv
