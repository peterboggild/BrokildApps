#pragma once
//  Shared by the bench and the renderer: events, block-split rendering, measuring, WAV.
#include "../Source/Engine.h"
#include <vector>
#include <cstdio>
#include <cmath>
#include <algorithm>
#include <complex>
#include <functional>

namespace th {
static const double PI = 3.14159265358979323846;

struct Ev { long at; int type; int a; float b; };       // type 0 on(note, vel) 1 off(note) 2 param(index, value) 3 bend(b) 4 allOff 5 pedal(a)
inline bool evLess (const Ev& x, const Ev& y) { return x.at < y.at; }

//  Renders mono.  Events are applied at their exact sample; blocks are cut there.  tap(i) is called once per block start.
inline std::vector<float> render (sy::Engine& e, std::vector<Ev> ev, long n, int block = 64, double bpm = 120,
                                  const std::function<void (long, sy::Engine&)>& tap = nullptr, std::vector<float>* right = nullptr)
{
    std::stable_sort (ev.begin(), ev.end(), evLess);
    std::vector<float> out ((size_t) n), r ((size_t) n);
    size_t k = 0; long pos = 0;
    while (pos < n) {
        e.setTransport (bpm, pos * bpm / 60.0 / 48000.0, true);      // as a host does: the position first, then the events at it
        while (k < ev.size() && ev[k].at <= pos) {
            const Ev& x = ev[k++];
            if (x.type == 0) e.noteOn (x.a, x.b); else if (x.type == 1) e.noteOff (x.a); else if (x.type == 2) e.setParamValue (x.a, x.b);
            else if (x.type == 3) e.pitchBend (x.b); else if (x.type == 4) e.allNotesOff(); else if (x.type == 5) e.sustain (x.a != 0);
        }
        long len = std::min<long> (block, n - pos);
        if (k < ev.size()) len = std::min (len, ev[k].at - pos);
        if (tap) tap (pos, e);
        e.process (out.data() + pos, r.data() + pos, (int) len);
        pos += len;
    }
    if (right) *right = r;
    return out;
}

inline double rms (const std::vector<float>& v, long a = 0, long b = -1)
{ if (b < 0) b = (long) v.size(); double s = 0; for (long i = a; i < b; ++i) s += (double) v[(size_t) i] * v[(size_t) i]; return std::sqrt (s / std::max (1L, b - a)); }
inline double db (double x) { return 20 * std::log10 (std::max (x, 1e-12)); }

//  Amplitude of one frequency in a Hann-windowed stretch.
inline double tone (const float* x, long n, double f, double sr)
{
    std::complex<double> s = 0;
    for (long i = 0; i < n; ++i) { const double w = 0.5 - 0.5 * std::cos (2 * PI * i / (n - 1)); s += (double) x[i] * w * std::polar (1.0, -2 * PI * f * i / sr); }
    return 4.0 * std::abs (s) / n;
}
//  The strongest frequency near f0 (within +-cents), to a hundredth of a cent or so.
inline double peakNear (const float* x, long n, double f0, double sr, double cents = 80)
{
    double best = f0, bv = -1, span = cents;
    for (int pass = 0; pass < 4; ++pass) {
        const double c0 = 1200 * std::log2 (best / f0);
        for (int i = -20; i <= 20; ++i) { const double f = f0 * std::pow (2.0, (c0 + span * i / 20.0) / 1200); const double a = tone (x, n, f, sr); if (a > bv) { bv = a; best = f; } }
        span /= 8;
    }
    return best;
}

inline void fft (std::vector<std::complex<double>>& a)
{
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i) { size_t bit = n >> 1; for (; j & bit; bit >>= 1) j ^= bit; j ^= bit; if (i < j) std::swap (a[i], a[j]); }
    for (size_t len = 2; len <= n; len <<= 1) {
        const std::complex<double> wl = std::polar (1.0, -2 * PI / (double) len);
        for (size_t i = 0; i < n; i += len) { std::complex<double> w = 1; for (size_t j = 0; j < len / 2; ++j) { auto u = a[i + j], t = a[i + j + len / 2] * w; a[i + j] = u + t; a[i + j + len / 2] = u - t; w *= wl; } }
    }
}

inline void writeWav (const char* path, const std::vector<float>& L, const std::vector<float>& R, int sr)
{
    FILE* f = std::fopen (path, "wb"); if (! f) { std::printf ("cannot write %s\n", path); return; }
    const uint32_t n = (uint32_t) L.size(), bytes = n * 4;
    auto u32 = [&] (uint32_t x) { std::fwrite (&x, 4, 1, f); }; auto u16 = [&] (uint16_t x) { std::fwrite (&x, 2, 1, f); };
    std::fwrite ("RIFF", 1, 4, f); u32 (36 + bytes); std::fwrite ("WAVEfmt ", 1, 8, f); u32 (16); u16 (1); u16 (2); u32 ((uint32_t) sr); u32 ((uint32_t) sr * 4); u16 (4); u16 (16);
    std::fwrite ("data", 1, 4, f); u32 (bytes);
    for (uint32_t i = 0; i < n; ++i) for (int c = 0; c < 2; ++c) { const float x = std::min (1.f, std::max (-1.f, c ? R[i] : L[i])); const int16_t s = (int16_t) std::lrint (x * 32767.0); std::fwrite (&s, 2, 1, f); }
    std::fclose (f);
}
} // namespace th
