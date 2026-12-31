#pragma once
/*  Shared by the bench, the probe and the demo renderer: rendering with
    sample-exact events, a WAV writer, an FFT and a few measurements.        */
#include "Engine.h"
#include "loudness.h"
#include <vector>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <algorithm>
#include <complex>
#include <string>
#include <chrono>
#if defined(_M_X64) || defined(__SSE2__)
 #include <xmmintrin.h>
#endif

namespace h {

static const double PI = 3.14159265358979323846;

inline void flushDenormals ()
{
#if defined(_M_X64) || defined(__SSE2__)
    _mm_setcsr (_mm_getcsr () | 0x8040);
#endif
}

enum { ON, OFF, PARAM, BEND, WHEEL, SUS, ALLOFF, PRESET };
struct Ev { double t; int type; int a; float v; };

inline Ev on (double t, int note, float vel = 0.9f) { return { t, ON, note, vel }; }
inline Ev off (double t, int note)                 { return { t, OFF, note, 0.f }; }
inline Ev par (double t, int p, float v)           { return { t, PARAM, p, v }; }

struct Audio {
    std::vector<float> L, R;
    double sr = 48000.0;
    std::vector<float> mono () const { std::vector<float> m (L.size()); for (size_t i = 0; i < L.size(); ++i) m[i] = 0.5f * (L[i] + R[i]); return m; }
};

struct Transport { bool on = false; double bpm = 120.0; };

//  Events are applied at their exact sample, whatever the block size.
inline Audio render (an::Engine& e, double sr, double secs, std::vector<Ev> evs, int block = 256, Transport tr = Transport())
{
    std::stable_sort (evs.begin(), evs.end(), [] (const Ev& a, const Ev& b) { return a.t < b.t; });
    Audio out; out.sr = sr;
    const long long N = (long long) std::llround (secs * sr);
    out.L.assign ((size_t) N, 0.f); out.R.assign ((size_t) N, 0.f);
    size_t ei = 0;
    long long pos = 0;
    while (pos < N) {
        while (ei < evs.size() && (long long) std::llround (evs[ei].t * sr) <= pos) {
            const Ev& v = evs[ei++];
            switch (v.type) {
                case ON:     e.noteOn (v.a, v.v); break;
                case OFF:    e.noteOff (v.a); break;
                case PARAM:  e.setParamValue (v.a, v.v); break;
                case BEND:   e.pitchBend (v.v); break;
                case WHEEL:  e.modWheel (v.v); break;
                case SUS:    e.sustain (v.v > 0.5f); break;
                case ALLOFF: e.allNotesOff (); break;
                case PRESET: e.loadPreset (v.a); break;
            }
        }
        long long n = std::min<long long> (block, N - pos);
        if (ei < evs.size()) {
            const long long nxt = (long long) std::llround (evs[ei].t * sr);
            if (nxt > pos) n = std::min (n, nxt - pos);
        }
        if (tr.on) e.setTransport (tr.bpm, (double) pos / sr * tr.bpm / 60.0, true);
        else       e.setTransport (tr.bpm, 0.0, false);
        e.process (out.L.data() + pos, out.R.data() + pos, (int) n);
        pos += n;
    }
    return out;
}

inline bool writeWav (const char* path, const Audio& a)
{
    FILE* f = std::fopen (path, "wb");
    if (! f) return false;
    const uint32_t n = (uint32_t) a.L.size(), rate = (uint32_t) a.sr, bytes = n * 4;
    auto w32 = [&] (uint32_t v) { std::fwrite (&v, 4, 1, f); };
    auto w16 = [&] (uint16_t v) { std::fwrite (&v, 2, 1, f); };
    std::fwrite ("RIFF", 1, 4, f); w32 (36 + bytes); std::fwrite ("WAVEfmt ", 1, 8, f);
    w32 (16); w16 (1); w16 (2); w32 (rate); w32 (rate * 4); w16 (4); w16 (16);
    std::fwrite ("data", 1, 4, f); w32 (bytes);
    for (uint32_t i = 0; i < n; ++i) {
        const int16_t l = (int16_t) std::lround (std::max (-1.f, std::min (1.f, a.L[i])) * 32767.f);
        const int16_t r = (int16_t) std::lround (std::max (-1.f, std::min (1.f, a.R[i])) * 32767.f);
        std::fwrite (&l, 2, 1, f); std::fwrite (&r, 2, 1, f);
    }
    std::fclose (f);
    return true;
}

// ------------------------------------------------------------------ analysis
inline void fft (std::vector<std::complex<double>>& a)
{
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i) {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap (a[i], a[j]);
    }
    for (size_t len = 2; len <= n; len <<= 1) {
        const double ang = -2.0 * PI / (double) len;
        const std::complex<double> wl (std::cos (ang), std::sin (ang));
        for (size_t i = 0; i < n; i += len) {
            std::complex<double> w (1.0, 0.0);
            for (size_t k = 0; k < len / 2; ++k) {
                const auto u = a[i + k], v = a[i + k + len / 2] * w;
                a[i + k] = u + v; a[i + k + len / 2] = u - v;
                w *= wl;
            }
        }
    }
}

//  magnitude spectrum of N samples from 'start', Blackman-Harris window, scaled so a full-scale sine reads 1
inline std::vector<double> spectrum (const std::vector<float>& x, size_t start, size_t N)
{
    std::vector<std::complex<double>> a (N);
    double wsum = 0.0;
    for (size_t i = 0; i < N; ++i) {
        const double t = 2.0 * PI * (double) i / (double) N;
        const double w = 0.35875 - 0.48829 * std::cos (t) + 0.14128 * std::cos (2 * t) - 0.01168 * std::cos (3 * t);
        wsum += w;
        a[i] = (start + i < x.size() ? (double) x[start + i] : 0.0) * w;
    }
    fft (a);
    std::vector<double> m (N / 2);
    for (size_t i = 0; i < N / 2; ++i) m[i] = std::abs (a[i]) * 2.0 / wsum;
    return m;
}

inline double db (double x) { return 20.0 * std::log10 (std::max (x, 1e-12)); }

inline double rms (const std::vector<float>& x, size_t a, size_t b)
{
    b = std::min (b, x.size());
    if (b <= a) return 0.0;
    double s = 0.0;
    for (size_t i = a; i < b; ++i) s += (double) x[i] * x[i];
    return std::sqrt (s / (double) (b - a));
}
inline double peak (const std::vector<float>& x, size_t a = 0, size_t b = (size_t) -1)
{
    b = std::min (b, x.size());
    double p = 0.0;
    for (size_t i = a; i < b; ++i) p = std::max (p, (double) std::fabs (x[i]));
    return p;
}

//  amplitude of one frequency over a stretch (Hann-windowed correlation)
inline double toneAmp (const std::vector<float>& x, double sr, double f, size_t a, size_t b)
{
    b = std::min (b, x.size());
    double re = 0.0, im = 0.0, ws = 0.0;
    const double w = 2.0 * PI * f / sr;
    const size_t n = b - a;
    for (size_t i = 0; i < n; ++i) {
        const double hw = 0.5 - 0.5 * std::cos (2.0 * PI * (double) i / (double) n);
        re += hw * x[a + i] * std::cos (w * (double) i);
        im += hw * x[a + i] * std::sin (w * (double) i);
        ws += hw;
    }
    return 2.0 * std::sqrt (re * re + im * im) / ws;
}

//  energy (rms) in a band, from a long spectrum
inline double bandRms (const std::vector<double>& mag, double sr, size_t N, double lo, double hi)
{
    double s = 0.0;
    const size_t a = (size_t) (lo / sr * (double) N), b = std::min (mag.size(), (size_t) (hi / sr * (double) N));
    for (size_t i = a; i < b; ++i) s += mag[i] * mag[i];
    //  Blackman-Harris: equivalent noise bandwidth 2.0 bins; a sine of amplitude A reads A at its peak
    return std::sqrt (s / 2.0 / 2.0);
}

//  the frequency of the strongest peak near 'guess' (parabolic interpolation on a log spectrum)
inline double peakFreq (const std::vector<float>& x, double sr, double guess, size_t start, size_t N)
{
    const auto m = spectrum (x, start, N);
    const size_t c = (size_t) std::llround (guess / sr * (double) N);
    size_t best = c;
    for (size_t i = (size_t) (c * 0.94); i <= (size_t) (c * 1.06) + 1 && i + 1 < m.size(); ++i) if (m[i] > m[best]) best = i;
    const double a = std::log (std::max (m[best - 1], 1e-30)), b = std::log (std::max (m[best], 1e-30)), cc = std::log (std::max (m[best + 1], 1e-30));
    const double off = 0.5 * (a - cc) / (a - 2.0 * b + cc);
    return ((double) best + off) * sr / (double) N;
}

inline double cents (double f, double ref) { return 1200.0 * std::log2 (f / ref); }
inline double noteHz (double n) { return 440.0 * std::pow (2.0, (n - 69.0) / 12.0); }

struct Timer {
    std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now();
    double secs () const { return std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count(); }
};

} // namespace h
