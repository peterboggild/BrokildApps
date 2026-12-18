#pragma once

// BUS STRIP - the building blocks that DrumEQ does not have.
//
//   HalfBand    a 2x polyphase IIR half-band (two chains of first-order
//               all-passes), used up and down; the coefficients are DESIGNED
//               here for a stated stopband and transition (the elliptic
//               half-band method of L. de Soras, HIIR), not typed in.
//   Oversampler a cascade of half-bands: 1x, 2x, 4x or 8x, per channel.
//   SlidingMax  the largest |x| over the last N samples (monotone deque).
//               Held over one period of the lowest bass note, a detector's
//               value stops following the waveform, so a gain derived from
//               it does not ripple on a sustained bass (the Legion lesson).
//   Loudness    ITU-R BS.1770-4: the K-weighting pre-filter designed for any
//               sample rate, and the gated integrated measure.
//   shaper      the saturation curve and its antiderivative (for ADAA).
//
// Plain C++17, double precision throughout.

#include <cmath>
#include <vector>
#include <algorithm>

namespace bs
{
    constexpr double kPi = 3.14159265358979323846;

    // ===========================================================================
    //  the half-band design (elliptic, power-complementary all-pass pair)
    // ===========================================================================
    namespace hb
    {
        inline double ipow (double x, int n) { double r = 1.0; while (n-- > 0) r *= x; return r; }

        inline void transitionParam (double transition, double& k, double& q)
        {
            k = std::tan ((1.0 - transition * 2.0) * kPi / 4.0);
            k *= k;
            const double kksqrt = std::pow (1.0 - k * k, 0.25);
            const double e = 0.5 * (1.0 - kksqrt) / (1.0 + kksqrt);
            const double e2 = e * e, e4 = e2 * e2;
            q = e * (1.0 + e4 * (2.0 + e4 * (15.0 + 150.0 * e4)));
        }

        inline double accNum (double q, int order, int c)
        {
            int i = 0, j = 1;
            double acc = 0.0, t = 0.0;
            do
            {
                t = ipow (q, i * (i + 1)) * std::sin ((i * 2 + 1) * c * kPi / order) * j;
                acc += t; j = -j; ++i;
            }
            while (std::fabs (t) > 1e-100 && i < 200);
            return acc;
        }

        inline double accDen (double q, int order, int c)
        {
            int i = 1, j = -1;
            double acc = 0.0, t = 0.0;
            do
            {
                t = ipow (q, i * i) * std::cos (i * 2 * c * kPi / order) * j;
                acc += t; j = -j; ++i;
            }
            while (std::fabs (t) > 1e-100 && i < 200);
            return acc;
        }

        //  number of all-pass coefficients for a stopband `attenuationDb` and a
        //  normalised transition width (fraction of the HIGH sample rate)
        inline int coefCount (double attenuationDb, double transition)
        {
            double k, q;
            transitionParam (transition, k, q);
            const double attnP2 = std::pow (10.0, -attenuationDb / 10.0);
            const double a = attnP2 / (1.0 - attnP2);
            int order = (int) std::ceil (std::log (a * a / 16.0) / std::log (q));
            if ((order & 1) == 0) ++order;
            if (order < 3) order = 3;
            return (order - 1) / 2;
        }

        inline std::vector<double> design (int nbrCoefs, double transition)
        {
            double k, q;
            transitionParam (transition, k, q);
            const int order = nbrCoefs * 2 + 1;
            std::vector<double> c ((size_t) nbrCoefs);
            for (int index = 0; index < nbrCoefs; ++index)
            {
                const int cc = index + 1;
                const double num = accNum (q, order, cc) * std::pow (q, 0.25);
                const double den = accDen (q, order, cc) + 0.5;
                const double ww = num / den, wwsq = ww * ww;
                const double x = std::sqrt ((1.0 - wwsq * k) * (1.0 - wwsq / k)) / (1.0 + wwsq);
                c[(size_t) index] = (1.0 - x) / (1.0 + x);
            }
            return c;
        }
    }

    //  one 2x stage. Path A takes the even coefficients, path B the odd ones;
    //  every stage is the first-order all-pass y = c (x - y1) + x1.
    class HalfBand
    {
    public:
        void setCoefs (const std::vector<double>& c)
        {
            ca.clear(); cb.clear();
            for (size_t i = 0; i < c.size(); ++i) (i % 2 == 0 ? ca : cb).push_back (c[i]);
            xa.assign (ca.size(), 0.0); ya.assign (ca.size(), 0.0);
            xb.assign (cb.size(), 0.0); yb.assign (cb.size(), 0.0);
        }
        void reset()
        {
            std::fill (xa.begin(), xa.end(), 0.0); std::fill (ya.begin(), ya.end(), 0.0);
            std::fill (xb.begin(), xb.end(), 0.0); std::fill (yb.begin(), yb.end(), 0.0);
        }

        //  one low-rate sample in, two high-rate samples out (o0 first)
        inline void up (double in, double& o0, double& o1)
        {
            o0 = pathA (in);
            o1 = pathB (in);
        }
        //  two high-rate samples in (in0 first), one low-rate sample out
        inline double down (double in0, double in1)
        {
            return 0.5 * (pathA (in1) + pathB (in0));
        }

    private:
        inline double pathA (double x)
        {
            for (size_t k = 0; k < ca.size(); ++k)
            {
                const double y = ca[k] * (x - ya[k]) + xa[k];
                xa[k] = x; ya[k] = y; x = y;
            }
            return x;
        }
        inline double pathB (double x)
        {
            for (size_t k = 0; k < cb.size(); ++k)
            {
                const double y = cb[k] * (x - yb[k]) + xb[k];
                xb[k] = x; yb[k] = y; x = y;
            }
            return x;
        }

        std::vector<double> ca, cb, xa, ya, xb, yb;
    };

    //  the coefficient sets, designed once per process. Stage 1 is the steep
    //  one (passband to 20 kHz at a 44.1 kHz base); each later stage sees a
    //  far wider transition and needs far fewer coefficients.
    struct HalfBandSet
    {
        static constexpr int kStages = 4;          // up to 16x
        std::vector<double> s[kStages];
        static constexpr double kStopDb = 130.0;
        HalfBandSet()
        {
            //  transition as a fraction of the stage's HIGH rate, for the base
            //  band's 20 kHz edge at 44.1 kHz (the worst case)
            for (int i = 0; i < kStages; ++i)
            {
                const double t = 0.25 - 20000.0 / ((double) (2 << i) * 44100.0);
                s[i] = hb::design (hb::coefCount (kStopDb, t), t);
            }
        }
        static const HalfBandSet& get() { static const HalfBandSet h; return h; }
    };

    //  1x, 2x, 4x, 8x or 16x
    class Oversampler
    {
    public:
        static constexpr int kMaxFactor = 1 << HalfBandSet::kStages;

        void setFactor (int f)
        {
            stages = 0;
            while (stages < HalfBandSet::kStages && (2 << stages) <= f) ++stages;
            const auto& H = HalfBandSet::get();
            for (int i = 0; i < HalfBandSet::kStages; ++i) { up[i].setCoefs (H.s[i]); dn[i].setCoefs (H.s[i]); }
        }
        int factor() const { return 1 << stages; }
        void reset() { for (int i = 0; i < HalfBandSet::kStages; ++i) { up[i].reset(); dn[i].reset(); } }

        //  one base sample -> buf[0 .. factor-1], in time order
        inline void upsample (double x, double* buf)
        {
            double tmp[kMaxFactor];
            buf[0] = x;
            int n = 1;
            for (int s = 0; s < stages; ++s)
            {
                for (int i = 0; i < n; ++i) tmp[i] = buf[i];
                for (int i = 0; i < n; ++i) up[s].up (tmp[i], buf[2 * i], buf[2 * i + 1]);
                n *= 2;
            }
        }
        //  buf[0 .. factor-1] -> one base sample (buf is used as scratch)
        inline double downsample (double* buf)
        {
            int n = 1 << stages;
            for (int s = stages - 1; s >= 0; --s)
            {
                n /= 2;
                for (int i = 0; i < n; ++i) buf[i] = dn[s].down (buf[2 * i], buf[2 * i + 1]);
            }
            return buf[0];
        }

    private:
        HalfBand up[HalfBandSet::kStages], dn[HalfBandSet::kStages];
        int stages = 0;
    };

    // ===========================================================================
    //  the largest value over the last `window` samples
    // ===========================================================================
    class SlidingMax
    {
    public:
        void prepare (int maxWindow)
        {
            cap = std::max (2, maxWindow + 2);
            val.assign ((size_t) cap, 0.0);
            pos.assign ((size_t) cap, 0);
            reset();
        }
        void setWindow (int w) { window = std::max (1, std::min (w, cap - 2)); }
        void reset() { head = tail = 0; t = 0; }

        inline double push (double v)
        {
            while (tail != head)
            {
                const int b = (tail - 1 + cap) % cap;
                if (val[(size_t) b] <= v) tail = b; else break;
            }
            val[(size_t) tail] = v; pos[(size_t) tail] = t;
            tail = (tail + 1) % cap;
            while (pos[(size_t) head] <= t - window) head = (head + 1) % cap;
            ++t;
            return val[(size_t) head];
        }

    private:
        std::vector<double> val;
        std::vector<long long> pos;
        int cap = 2, head = 0, tail = 0, window = 1;
        long long t = 0;
    };

    // ===========================================================================
    //  BS.1770 loudness
    // ===========================================================================
    struct Sos
    {
        double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
        inline double tick (double x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
        void reset() { z1 = z2 = 0; }
    };

    //  the two K-weighting stages for any sample rate (the BS.1770 analogue
    //  prototypes; at 48 kHz this reproduces the standard's table)
    inline void kWeighting (double fs, Sos& shelf, Sos& hp)
    {
        {
            const double f0 = 1681.974450955533, G = 3.999843853973347, Q = 0.7071752369554196;
            const double K = std::tan (kPi * f0 / fs);
            const double Vh = std::pow (10.0, G / 20.0), Vb = std::pow (Vh, 0.4996667741545416);
            const double a0 = 1.0 + K / Q + K * K;
            shelf.b0 = (Vh + Vb * K / Q + K * K) / a0;
            shelf.b1 = 2.0 * (K * K - Vh) / a0;
            shelf.b2 = (Vh - Vb * K / Q + K * K) / a0;
            shelf.a1 = 2.0 * (K * K - 1.0) / a0;
            shelf.a2 = (1.0 - K / Q + K * K) / a0;
        }
        {
            const double f0 = 38.13547087602444, Q = 0.5003270373238773;
            const double K = std::tan (kPi * f0 / fs);
            const double a0 = 1.0 + K / Q + K * K;
            hp.b0 = 1.0; hp.b1 = -2.0; hp.b2 = 1.0;
            hp.a1 = 2.0 * (K * K - 1.0) / a0;
            hp.a2 = (1.0 - K / Q + K * K) / a0;
        }
    }

    inline double lufsOf (double meanSquareSum) { return meanSquareSum <= 1e-30 ? -200.0 : -0.691 + 10.0 * std::log10 (meanSquareSum); }

    //  the gated integrated loudness of a stereo (R may be null) buffer
    //  heardSeconds, if given: how long the material was above the absolute
    //  gate (-70 LUFS) - a bus that plays two bars of a ten-second passage is
    //  measured over its two bars (the gates see to that) and that is the
    //  right loudness to balance on; but under ~1.5 s the statistic rests on
    //  too little, and the master should say so rather than trust it.
    inline double integratedLoudness (const float* L, const float* R, int n, double fs, double* heardSeconds = nullptr)
    {
        Sos s1L, s2L, s1R, s2R;
        kWeighting (fs, s1L, s2L); kWeighting (fs, s1R, s2R);
        const int step = (int) std::lround (0.1 * fs);
        const int nSteps = n / std::max (1, step);
        std::vector<double> stepPow ((size_t) std::max (0, nSteps), 0.0);
        for (int k = 0; k < nSteps; ++k)
        {
            double acc = 0.0;
            for (int i = k * step; i < (k + 1) * step; ++i)
            {
                const double l = s2L.tick (s1L.tick (L[i]));
                acc += l * l;
                if (R != nullptr) { const double r = s2R.tick (s1R.tick (R[i])); acc += r * r; }
            }
            stepPow[(size_t) k] = acc / step;
        }
        std::vector<double> blocks;
        for (int k = 0; k + 4 <= nSteps; ++k)
            blocks.push_back (0.25 * (stepPow[(size_t) k] + stepPow[(size_t) k + 1] + stepPow[(size_t) k + 2] + stepPow[(size_t) k + 3]));
        double sum = 0.0; int cnt = 0;
        for (double b : blocks) if (lufsOf (b) > -70.0) { sum += b; ++cnt; }
        //  blocks overlap by 3/4: each block past the first adds one 100 ms step
        if (heardSeconds != nullptr) *heardSeconds = cnt == 0 ? 0.0 : 0.1 * (cnt + 3);
        if (cnt == 0) return -200.0;
        const double rel = lufsOf (sum / cnt) - 10.0;
        sum = 0.0; cnt = 0;
        for (double b : blocks) if (lufsOf (b) > -70.0 && lufsOf (b) > rel) { sum += b; ++cnt; }
        return cnt == 0 ? -200.0 : lufsOf (sum / cnt);
    }

    // ===========================================================================
    //  the saturation curve: f(x) = tanh(x + b) - tanh(b), zero at zero; b
    //  biases it from odd (b = 0) towards even harmonics. F is its
    //  antiderivative, for first-order anti-derivative anti-aliasing.
    // ===========================================================================
    namespace shaper
    {
        inline double logcosh (double x)
        {
            const double a = std::fabs (x);
            return a + std::log1p (std::exp (-2.0 * a)) - 0.69314718055994530942;
        }
        inline double f (double x, double b, double tb) { return std::tanh (x + b) - tb; }
        inline double F (double x, double b, double tb) { return logcosh (x + b) - x * tb; }
    }
}
