#pragma once
/*  ORGAN DONOR / PIPES - what the bench and the demo renderer share: an organ with its parameters by name,
    a spectrum, a WAV writer.  Plain C++17.                                                                           */

#include "../../Source/od_pipes.h"
#include <vector>
#include <complex>
#include <string>
#include <cstdio>
#include <cstring>
#include <cmath>

namespace pk {

enum
{
   #define X(id, label, def, lo, hi, kind, choices) id,
    OD_PIPE_PARAMS (X)
   #undef X
    N_PARAMS
};

struct Info { const char* name; const char* label; float def, lo, hi; int kind; const char* choices; };
inline const Info& info (int i)
{
    static const Info t[N_PARAMS] =
    {
       #define X(id, label, def, lo, hi, kind, choices) { #id, label, (float) (def), (float) (lo), (float) (hi), kind, choices },
        OD_PIPE_PARAMS (X)
       #undef X
    };
    return t[i];
}

constexpr int FIRST_STOP = pp_gt_bourdon16, LAST_STOP = pp_pd_trumpet8;
inline int manualOfStop (int id) { return id <= pp_gt_trumpet8 ? 0 : (id <= pp_sw_trompette8 ? 1 : 2); }

struct Organ
{
    od::Pipes p;
    float v[N_PARAMS];
    double fs = 48000.0;
    int block = 256;
    std::vector<float> L, R;

    explicit Organ (double fsr = 48000.0, int blk = 256) { init (fsr, blk); }

    void init (double fsr, int blk)
    {
        fs = fsr; block = blk;
        for (int i = 0; i < N_PARAMS; ++i) v[i] = info (i).def;
        p.prepare (fs, block);
        p.setParams (v);
        L.clear(); R.clear();
    }
    void set (int id, float x) { v[id] = x; p.setParams (v); }
    void stopsOff() { for (int i = FIRST_STOP; i <= LAST_STOP; ++i) v[i] = 0; p.setParams (v); }
    void allStops() { for (int i = FIRST_STOP; i <= LAST_STOP; ++i) v[i] = 1; v[pp_sw_celeste8] = 0; p.setParams (v); }
    /** The bench's "laboratory" setting: nothing random, no room: what is measured is the pipe. */
    void lab()
    {
        v[pp_detune] = 0; v[pp_wind] = 0; v[pp_air] = 0; v[pp_chiff] = 0; v[pp_room] = 0; v[pp_temper] = 0;
        p.setParams (v);
    }
    void on (int m, int n, float vel = 0.8f) { p.noteOn (m, n, vel); }
    void off (int m, int n) { p.noteOff (m, n); }

    void run (double seconds)
    {
        long long n = (long long) std::llround (seconds * fs);
        std::vector<float> l ((size_t) block), r ((size_t) block);
        while (n > 0)
        {
            const int k = (int) std::min<long long> (n, block);
            std::fill (l.begin(), l.end(), 0.0f); std::fill (r.begin(), r.end(), 0.0f);
            p.render (l.data(), r.data(), k);
            L.insert (L.end(), l.begin(), l.begin() + k);
            R.insert (R.end(), r.begin(), r.begin() + k);
            n -= k;
        }
    }
    size_t pos() const { return L.size(); }
};

// ---------------------------------------------------------------------------------------------------------------------
inline void fft (std::vector<std::complex<double>>& a)
{
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i)
    {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap (a[i], a[j]);
    }
    const double pi = 3.14159265358979323846;
    for (size_t len = 2; len <= n; len <<= 1)
    {
        const double ang = -2.0 * pi / (double) len;
        const std::complex<double> wl (std::cos (ang), std::sin (ang));
        for (size_t i = 0; i < n; i += len)
        {
            std::complex<double> w (1.0, 0.0);
            for (size_t k = 0; k < len / 2; ++k)
            {
                const auto u = a[i + k], t = a[i + k + len / 2] * w;
                a[i + k] = u + t; a[i + k + len / 2] = u - t; w *= wl;
            }
        }
    }
}

/** A Hann-windowed magnitude spectrum of N (a power of two) samples from x[start]; a full-scale sine reads 1.0. */
inline std::vector<double> spectrum (const std::vector<float>& x, size_t start, size_t N, bool blackmanHarris = false)
{
    std::vector<std::complex<double>> a (N);
    const double pi = 3.14159265358979323846;
    for (size_t i = 0; i < N; ++i)
    {
        const double t = 2.0 * pi * (double) i / (double) N;
        const double w = blackmanHarris ? (0.35875 - 0.48829 * std::cos (t) + 0.14128 * std::cos (2 * t) - 0.01168 * std::cos (3 * t)) / 0.7175
                                        : 0.5 - 0.5 * std::cos (t);
        a[i] = (start + i < x.size() ? x[start + i] : 0.0f) * w;
    }
    fft (a);
    std::vector<double> m (N / 2);
    for (size_t i = 0; i < N / 2; ++i) m[i] = std::abs (a[i]) * 4.0 / (double) N;
    return m;
}

/** The strongest peak between fLo and fHi: its frequency (parabolic on the log magnitude) and its level. */
inline double peakFreq (const std::vector<double>& m, double fs, double fLo, double fHi, double* level = nullptr)
{
    const size_t N = m.size() * 2;
    size_t a = (size_t) std::max (2.0, fLo * N / fs), b = (size_t) std::min ((double) m.size() - 2, fHi * N / fs);
    size_t k = a;
    for (size_t i = a; i <= b; ++i) if (m[i] > m[k]) k = i;
    const double y0 = std::log (m[k - 1] + 1e-300), y1 = std::log (m[k] + 1e-300), y2 = std::log (m[k + 1] + 1e-300);
    const double den = y0 - 2.0 * y1 + y2;
    const double dlt = std::fabs (den) > 1e-12 ? 0.5 * (y0 - y2) / den : 0.0;
    if (level) *level = m[k];
    return ((double) k + dlt) * fs / (double) N;
}

inline double cents (double f, double ref) { return 1200.0 * std::log2 (f / ref); }
inline double db (double x) { return 20.0 * std::log10 (std::max (1e-30, x)); }
inline double rms (const std::vector<float>& x, size_t a, size_t b)
{
    double s = 0.0; b = std::min (b, x.size());
    for (size_t i = a; i < b; ++i) s += (double) x[i] * x[i];
    return b > a ? std::sqrt (s / (double) (b - a)) : 0.0;
}

inline bool writeWav (const std::string& path, const std::vector<float>& L, const std::vector<float>& R, double fs)
{
    FILE* f = std::fopen (path.c_str(), "wb");
    if (! f) return false;
    const uint32_t n = (uint32_t) L.size(), bytes = n * 2 * 3, rate = (uint32_t) fs;
    auto u32 = [f] (uint32_t x) { std::fwrite (&x, 4, 1, f); };
    auto u16 = [f] (uint16_t x) { std::fwrite (&x, 2, 1, f); };
    std::fwrite ("RIFF", 1, 4, f); u32 (36 + bytes); std::fwrite ("WAVEfmt ", 1, 8, f);
    u32 (16); u16 (1); u16 (2); u32 (rate); u32 (rate * 6); u16 (6); u16 (24);
    std::fwrite ("data", 1, 4, f); u32 (bytes);
    std::vector<unsigned char> buf ((size_t) n * 6);
    for (uint32_t i = 0; i < n; ++i)
        for (int c = 0; c < 2; ++c)
        {
            double s = (c ? R[i] : L[i]);
            s = s < -1.0 ? -1.0 : (s > 1.0 ? 1.0 : s);
            const int32_t q = (int32_t) std::lround (s * 8388607.0);
            unsigned char* o = buf.data() + (size_t) i * 6 + (size_t) c * 3;
            o[0] = (unsigned char) (q & 255); o[1] = (unsigned char) ((q >> 8) & 255); o[2] = (unsigned char) ((q >> 16) & 255);
        }
    std::fwrite (buf.data(), 1, buf.size(), f);
    std::fclose (f);
    return true;
}

} // namespace pk
