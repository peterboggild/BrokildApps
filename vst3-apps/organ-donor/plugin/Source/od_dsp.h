#pragma once
/*  ORGAN DONOR - small DSP bricks shared by the engines: a biquad (RBJ), a one-pole, and a modulated delay line read
    through a windowed-sinc interpolator, so a doppler sweep (the Leslie, the scanner) does not dull or alias the top.  */

#include "od_common.h"
#include <vector>

namespace od {

struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    enum Type { LP, HP, BP, PEAK, LOSHELF, HISHELF };
    void reset() { z1 = z2 = 0; }
    void set (Type t, double f, double Q, double gainDb, double fs)
    {
        f = clampd (f, 5.0, 0.49 * fs);
        const double w = kTwoPi * f / fs, cw = std::cos (w), sw = std::sin (w), al = sw / (2 * Q);
        const double A = std::pow (10.0, gainDb / 40.0);
        double B0, B1, B2, A0, A1, A2;
        switch (t)
        {
            case LP:   B0 = (1 - cw) / 2; B1 = 1 - cw; B2 = B0; A0 = 1 + al; A1 = -2 * cw; A2 = 1 - al; break;
            case HP:   B0 = (1 + cw) / 2; B1 = -(1 + cw); B2 = B0; A0 = 1 + al; A1 = -2 * cw; A2 = 1 - al; break;
            case BP:   B0 = al; B1 = 0; B2 = -al; A0 = 1 + al; A1 = -2 * cw; A2 = 1 - al; break;
            case PEAK: B0 = 1 + al * A; B1 = -2 * cw; B2 = 1 - al * A; A0 = 1 + al / A; A1 = -2 * cw; A2 = 1 - al / A; break;
            case LOSHELF:
            {
                const double s = 2 * std::sqrt (A) * al;
                B0 = A * ((A + 1) - (A - 1) * cw + s); B1 = 2 * A * ((A - 1) - (A + 1) * cw); B2 = A * ((A + 1) - (A - 1) * cw - s);
                A0 = (A + 1) + (A - 1) * cw + s; A1 = -2 * ((A - 1) + (A + 1) * cw); A2 = (A + 1) + (A - 1) * cw - s; break;
            }
            default:
            {
                const double s = 2 * std::sqrt (A) * al;
                B0 = A * ((A + 1) + (A - 1) * cw + s); B1 = -2 * A * ((A - 1) + (A + 1) * cw); B2 = A * ((A + 1) + (A - 1) * cw - s);
                A0 = (A + 1) - (A - 1) * cw + s; A1 = 2 * ((A - 1) - (A + 1) * cw); A2 = (A + 1) - (A - 1) * cw - s; break;
            }
        }
        b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0;
    }
    inline float tick (float x)
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return (float) y;
    }
};

/** A delay line read at a fractional, moving position through a 16-tap Kaiser-windowed sinc (512 phases, linearly
    interpolated between phases): flat to 18 kHz at 44.1 kHz and no zipper as the position glides.                  */
class SincDelay
{
public:
    static constexpr int TAPS = 16, HALF = TAPS / 2, PHASES = 512;
    void prepare (int maxDelaySamples)
    {
        int sz = 1; while (sz < maxDelaySamples + TAPS + 4) sz <<= 1;
        buf.assign ((size_t) sz, 0.0f); mask = sz - 1; w = 0;
        if (table.empty()) build();
    }
    void reset() { std::fill (buf.begin(), buf.end(), 0.0f); }
    inline void push (float x) { buf[(size_t) w] = x; w = (w + 1) & mask; }
    /** the sample written `d` samples ago (d >= HALF); call after push() of the current sample */
    inline float read (double d) const
    {
        d = std::max (d, (double) HALF);
        const double pos = (double) (w - 1) - d;           // fractional read position
        const double fl = std::floor (pos);
        const double frac = pos - fl;                       // 0..1
        const int i0 = (int) fl;
        const double ph = frac * PHASES;
        const int p = (int) ph; const float pf = (float) (ph - p);
        const float* t0 = &table[(size_t) p * TAPS];
        const float* t1 = &table[(size_t) (p + 1) * TAPS];
        float s = 0;
        for (int k = 0; k < TAPS; ++k)
        {
            const float c = t0[k] + pf * (t1[k] - t0[k]);
            s += c * buf[(size_t) ((i0 - HALF + 1 + k) & mask)];
        }
        return s;
    }
private:
    static double bessel0 (double x) { double s = 1, t = 1; for (int k = 1; k < 30; ++k) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; } return s; }
    static void build()
    {
        table.assign ((size_t) (PHASES + 1) * TAPS, 0.0f);
        const double beta = 7.5, cut = 0.92;             // passband to 0.92 of Nyquist
        for (int p = 0; p <= PHASES; ++p)
        {
            const double frac = (double) p / PHASES;
            double sum = 0; double c[TAPS];
            for (int k = 0; k < TAPS; ++k)
            {
                const double x = (k - HALF + 1) - frac;      // tap position relative to the read point
                const double s = std::fabs (x) < 1e-12 ? cut : std::sin (kPi * cut * x) / (kPi * x);
                const double r = x / (HALF + 0.0);
                const double win = std::fabs (r) >= 1 ? 0 : bessel0 (beta * std::sqrt (1 - r * r)) / bessel0 (beta);
                c[k] = s * win; sum += c[k];
            }
            for (int k = 0; k < TAPS; ++k) table[(size_t) p * TAPS + k] = (float) (c[k] / sum);
        }
    }
    std::vector<float> buf; int mask = 0, w = 0;
    static inline std::vector<float> table;
};

} // namespace od
