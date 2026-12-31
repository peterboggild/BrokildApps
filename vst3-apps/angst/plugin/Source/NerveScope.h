#pragma once
#include <vector>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <algorithm>

/*  What the central display draws, taken from the sound itself.

    The audio thread pushes the engine's output (mono) into a ring.  On the message
    thread analyse() takes the last two cycles of the played note, fits the fundamental
    (a sine at the note's own frequency) and hands back that sine's size and what is
    left of the sound once it is taken away.  The solid line is the first, the nerves
    are the second: nothing is invented, and a clean sound shows a clean line.

    Plain C++ so the panel's test data comes from the same code as the plug-in.     */
namespace an {

class NerveScope
{
public:
    enum { POINTS = 320, CYCLES = 2, RING = 1 << 15 };

    struct Frame
    {
        bool  ok = false;
        float hz = 0.f;          // the fundamental that was found
        float amp = 0.f;         // its size, 0..1 of full scale
        float upper[POINTS] {};  // everything else, over CYCLES cycles from the sine's upward zero crossing
    };

    void prepare (double sampleRate)
    {
        div = sampleRate > 60000.0 ? (sampleRate > 120000.0 ? 4 : 2) : 1;
        sr = sampleRate / div;
        ring.assign (RING, 0.f);
        written = 0; divPos = 0; haveLast = false;
    }

    void push (const float* L, const float* R, int n)          // audio thread
    {
        int64_t w = written.load (std::memory_order_relaxed);
        for (int i = 0; i < n; ++i)
            if (++divPos >= div) { divPos = 0; ring[(size_t) (w & (RING - 1))] = 0.5f * (L[i] + R[i]); ++w; }
        written.store (w, std::memory_order_release);
    }

    void forget () { haveLast = false; }

    //  hz: where the fundamental should be; reach: how many semitones a glide may have it away from there
    void analyse (double hz, double reach, Frame& f)           // message thread
    {
        f.ok = false;
        if (ring.empty() || hz < 10.0) return;
        while (hz > 1500.0) hz *= 0.5;
        const int64_t w = written.load (std::memory_order_acquire);

        double best = 1e30, bHz = hz, bA = 0, bP = 0, power = 0;
        auto tryAt = [&] (double h, double favour)
        {
            const int m = (int) std::min<double> (RING / 2, CYCLES * sr / h);
            if (w < m) return;
            const int step = std::max (1, m / 500);
            double ss = 0, cc = 0, sc = 0, xs = 0, xc = 0, xx = 0; int cnt = 0;
            for (int i = 0; i < m; i += step)
            {
                const double ph = 6.283185307179586 * h * (i - m) / sr, s = std::sin (ph), c = std::cos (ph);
                const double x = at (w - m + i);
                ss += s * s; cc += c * c; sc += s * c; xs += x * s; xc += x * c; xx += x * x; ++cnt;
            }
            const double det = ss * cc - sc * sc;
            if (det <= 1e-9 || cnt == 0) return;
            const double a = (xs * cc - xc * sc) / det, b = (xc * ss - xs * sc) / det;
            const double left = (xx - a * xs - b * xc) / cnt * favour;
            if (left < best) { best = left; bHz = h; bA = std::sqrt (a * a + b * b); bP = std::atan2 (b, a); power = xx / cnt; }
        };
        tryAt (hz, 1.0);
        for (double st = 0.5; st <= reach; st += 0.5)
            for (int s = -1; s <= 1; s += 2) tryAt (hz * std::pow (2.0, s * st / 12.0), 1.12);
        if (best > 1e29) return;

        const double T = sr / bHz;
        //  where the sine last crossed upwards, counted in samples on the ring
        double zero = (double) w - bP / 6.283185307179586 * T;
        const bool weak = bA < 0.12 * std::sqrt (power * 2.0);
        if (weak && haveLast && std::fabs (lastT - T) < 0.02 * T)
            zero = lastZero + std::floor (((double) w - lastZero) / T) * T;     // too little fundamental to trust: keep the beat
        while (zero + CYCLES * T > (double) w - 1.0) zero -= T;
        lastZero = zero; lastT = T; haveLast = true;
        if (zero < 1.0 || (double) w - zero > RING - 8) return;

        const double per = CYCLES * T / POINTS;
        for (int k = 0; k < POINTS; ++k)
        {
            const double from = zero + k * per;
            if (per <= 1.0) { f.upper[k] = (float) (lerp (from) - bA * std::sin (6.283185307179586 * (from - zero) / T)); continue; }
            //  several samples fall on one point: the wildest one is the one worth seeing
            double keep = 0;
            for (int64_t i = (int64_t) std::ceil (from); i < (int64_t) std::ceil (from + per); ++i)
            {
                const double u = at (i) - bA * std::sin (6.283185307179586 * ((double) i - zero) / T);
                if (std::fabs (u) > std::fabs (keep)) keep = u;
            }
            f.upper[k] = (float) keep;
        }
        f.hz = (float) bHz; f.amp = (float) bA; f.ok = true;
    }

private:
    float at (int64_t i) const { return ring[(size_t) (i & (RING - 1))]; }
    double lerp (double p) const { const double fl = std::floor (p); const int64_t i = (int64_t) fl; return at (i) + (p - fl) * (at (i + 1) - at (i)); }

    std::vector<float> ring;
    std::atomic<int64_t> written { 0 };
    int    div = 1, divPos = 0;
    double sr = 48000.0;
    bool   haveLast = false;
    double lastZero = 0, lastT = 1;
};

} // namespace an
