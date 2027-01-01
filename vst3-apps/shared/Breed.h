#pragma once
/*  MUTATE in the Brokild synths, the part that makes a kid of a sound.  Plain C++17, no JUCE: a bench can measure it.

    A synth hands over a Breeder: how one of its sounds is varied, how it is rendered, and which value is its own level.
    breed() varies the parent, listens, and tries again until the kid is heard to differ from its parent (and from the
    other kid) without leaving the family, is not silent, and is as loud as the parent.                                 */
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace mutate {

struct Rng
{
    std::uint64_t s;
    explicit Rng (std::uint32_t seed) : s (seed * 0x9E3779B97F4A7C15ull + 0x1234567ull) { next(); next(); }
    std::uint32_t next() { s ^= s >> 12; s ^= s << 25; s ^= s >> 27; return (std::uint32_t) ((s * 2685821657736338717ull) >> 32); }
    float uni() { return (float) (next() >> 8) / 16777216.f; }                     // 0 up to 1
    float gauss() { float a = 0; for (int i = 0; i < 6; ++i) a += uni(); return (a - 3.f) * 1.41421356f; }
    int   below (int n) { return n > 0 ? (int) (next() % (std::uint32_t) n) : 0; }
};

struct Sound { std::vector<float> v; std::string more; };       // the values in their own units; whatever else belongs to a sound
struct Heard { std::vector<float> l, r; double sr = 48000; };

struct Breeder
{
    virtual ~Breeder() = default;
    virtual Sound vary (const Sound&, Rng&, float amount) const = 0;
    virtual Heard render (const Sound&) const = 0;              // one note, at the level the sound has
    virtual int   level() const = 0;                            // the value that is the sound's own level, in dB
    virtual float levelLo() const = 0;
    virtual float levelHi() const = 0;
};

//  ---- one value, on a knob of 0 to 1.  What is fully off mostly stays off: a parent that does not use a part has kids that seldom do
inline float knob (float x, Rng& g, float amount, bool zeroIsOff = true)
{
    if (zeroIsOff && x < .0005f) return g.uni() < .10f * amount ? .08f + .35f * g.uni() : x;
    if (g.uni() > .42f) return x;
    x += g.gauss() * .15f * amount;
    if (x < 0) x = -x; if (x > 1) x = 2.f - x;                   // back from the end, not stuck at it
    return std::min (1.f, std::max (zeroIsOff ? .01f : 0.f, x));
}
inline int choice (int x, int n, Rng& g, float amount, float often = .10f)
{
    if (n < 2 || g.uni() > often * amount) return x;
    const int y = g.below (n - 1); return y >= x ? y + 1 : y;
}
//  an interval stays one that sounds: octaves, fifths and fourths away from where it is
inline float interval (float x, float lo, float hi, Rng& g, float amount, float often = .12f)
{
    if (g.uni() > often * amount) return x;
    static const int step[] = { -12, 12, 7, -5, 5, -7, 12, -12 };
    const float y = x + (float) step[g.below (8)]; return y < lo || y > hi ? x : y;
}

//  ---- what is heard: how loud, and where its energy lies in time and height
struct Ear
{
    static constexpr int T = 10, F = 18, S = 40;
    float loud = -120, grid[T][F] = {};                         // dB; the grid is without the level
    float shape[S] = {};                                        // the outline for the picture, 0 to 1
};
inline Ear listen (const Heard& h)
{
    Ear e; const int n = (int) h.l.size(); if (n < 256) return e;
    const double sr = h.sr;
    //  loudness: the two filters of BS.1770 in short form, the loudest 300 ms
    {
        const double w = 2 * 3.14159265358979 * 38.0 / sr, a = 1.0 / (1.0 + w), hs = 1 - std::exp (-2 * 3.14159265358979 * 1700.0 / sr);
        std::vector<double> sum ((size_t) n + 1, 0.0);
        double x1[2] = {}, y1[2] = {}, x2[2] = {}, y2[2] = {}, lp[2] = {};
        for (int i = 0; i < n; ++i) { double p = 0; for (int c = 0; c < 2; ++c) { const double x = c ? h.r[(size_t) i] : h.l[(size_t) i];
            const double y = a * (y1[c] + x - x1[c]); x1[c] = x; y1[c] = y; const double z = a * (y2[c] + y - x2[c]); x2[c] = y; y2[c] = z;
            lp[c] += hs * (z - lp[c]); const double k = z + .58 * (z - lp[c]); p += k * k; } sum[(size_t) i + 1] = sum[(size_t) i] + p; }
        const int win = std::min (n, (int) (.3 * sr)); double best = 0; for (int i = 0; i + win <= n; i += win / 8) best = std::max (best, (sum[(size_t) (i + win)] - sum[(size_t) i]) / win);
        e.loud = (float) (10 * std::log10 (best * .5 + 1e-12));
    }
    if (! std::isfinite (e.loud)) { e.loud = -120; return e; }
    //  eighteen bands of half an octave from 45 Hz, in ten steps of time
    for (int f = 0; f < Ear::F; ++f)
    {
        const double hz = 45.0 * std::pow (2.0, f * .5); if (hz > sr * .45) break;
        const double g = std::tan (3.14159265358979 * hz / sr), k = .35, d = 1 / (1 + g * (g + k)); double s1 = 0, s2 = 0;
        for (int t = 0; t < Ear::T; ++t) { const int a = (int) ((long long) n * t / Ear::T), b = (int) ((long long) n * (t + 1) / Ear::T); double p = 0;
            for (int i = a; i < b; ++i) { const double x = .5 * (h.l[(size_t) i] + h.r[(size_t) i]), v3 = x - s2, v1 = d * (s1 + g * v3), v2 = s2 + g * v1; s1 = 2 * v1 - s1; s2 = 2 * v2 - s2; p += v1 * v1 * k * k; }
            e.grid[t][f] = (float) (10 * std::log10 (p / std::max (1, b - a) + 1e-12)) - e.loud; }
    }
    float top = 1e-9f; for (int s = 0; s < Ear::S; ++s) { const int a = (int) ((long long) n * s / Ear::S), b = (int) ((long long) n * (s + 1) / Ear::S); float m = 0; for (int i = a; i < b; ++i) m = std::max (m, std::max (std::fabs (h.l[(size_t) i]), std::fabs (h.r[(size_t) i]))); e.shape[s] = m; top = std::max (top, m); }
    for (float& s : e.shape) s = std::sqrt (s / top);
    return e;
}
//  how far apart two sounds are, in dB: the mean over the places where either of them has something to hear
inline float apart (const Ear& a, const Ear& b)
{
    double d = 0; int n = 0;
    for (int t = 0; t < Ear::T; ++t) for (int f = 0; f < Ear::F; ++f) { const float x = std::max (-45.f, a.grid[t][f]), y = std::max (-45.f, b.grid[t][f]); if (std::max (x, y) <= -44.9f) continue; d += std::fabs (x - y); ++n; }
    return n ? (float) (d / n) : 0.f;
}

struct Kid { Sound sound; Ear ear; float from = 0, sibling = 99; int tries = 0; bool good = false; };
constexpr float NEAR_DB = 2.5f, FAR_DB = 11.f, SAME_DB = .8f;    // at least this different, at most this, and this alike in loudness

inline Kid breed (const Breeder& b, const Sound& parent, const Ear& p, std::uint32_t seed, const Ear* sibling = nullptr, int most = 9)
{
    Rng g (seed); Kid best; float bestOff = 1e9f, amount = 1.f; const int lv = b.level();
    for (int t = 0; t < most; ++t)
    {
        Kid k; k.tries = t + 1; k.sound = b.vary (parent, g, amount); k.sound.v[(size_t) lv] = parent.v[(size_t) lv]; k.ear = listen (b.render (k.sound));
        if (k.ear.loud < -70.f) { amount *= .8f; continue; }
        //  the level: what comes after it (a soft ceiling) may take some of it back, so it is listened to again
        for (int q = 0; q < 3 && std::fabs (p.loud - k.ear.loud) > SAME_DB; ++q) { float& x = k.sound.v[(size_t) lv]; const float was = x; x = std::min (b.levelHi(), std::max (b.levelLo(), x + p.loud - k.ear.loud)); if (x == was) break; k.ear = listen (b.render (k.sound)); }
        k.from = apart (k.ear, p); if (sibling) k.sibling = apart (k.ear, *sibling);
        const float near = std::min (k.from, k.sibling), loud = std::fabs (p.loud - k.ear.loud);
        const float off = std::max (0.f, NEAR_DB - near) * 2 + std::max (0.f, k.from - FAR_DB) + std::max (0.f, loud - SAME_DB) * 4;
        if (off < bestOff) { bestOff = off; best = k; }
        if (off <= 0) { best.good = true; return best; }
        amount = std::min (2.5f, std::max (.3f, amount * (near < NEAR_DB ? 1.35f : k.from > FAR_DB ? .7f : 1.f)));
    }
    if (bestOff > 1e8f) { best.sound = parent; best.ear = p; }   // nothing could be heard: the parent itself
    return best;
}

} // namespace mutate
