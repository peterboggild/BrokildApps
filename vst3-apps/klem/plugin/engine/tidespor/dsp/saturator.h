// COPIED from Spor by its tools/sync-klem.mjs: change it there, not here.
#pragma once

// Spor stock effect: saturator / drive. 4 samples late (0.08 ms at 48 kHz): see latencySamples().
// Drive into one of three curves, 4 times oversampled so the new harmonics do not fold back as false tones;
// tone, output, mix, and level match (the loudness stays where it was as drive goes up, so the ear judges the
// tone and not the volume).
//
// Where it comes from: the idea and the level match follow TubeSat in Brokild World FX (BrokildApps,
// BrokildWorldFX/modules/bwfx_modules.cpp): its tube curve is the "tube" character here, and its slow measured
// gain is the level match. Written new around them:
//  - the oversampling filters are minimum-phase (polyphase all-pass half-bands) instead of World FX's 63-tap
//    linear-phase ones: the signal comes out 4 samples late instead of World FX's 47, with nothing held back in
//    a buffer, so the effect can stay on while recording;
//  - dry and driven signal are mixed INSIDE the oversampled stretch, so both pass the same filters and a half-way
//    mix does not comb;
//  - drive is in real dB and every curve has slope 1 at zero, so drive 0 dB on a quiet signal changes nothing.

#include <array>
#include "common.h"

namespace tidespor::dsp
{
    enum SatCharacter : int { SatSoft, SatTube, SatHard, kNumSatCharacters };

    struct SatParams
    {
        bool on = true;
        double drive = 12.0;         // dB into the curve, 0 .. 48
        SatCharacter character = SatSoft;
        double tone = 20000.0;       // Hz: low-pass on the driven signal, 500 .. 20000; at 20000 it is out of the path
        double output = 0.0;         // dB
        double mix = 1.0;            // 0 dry .. 1 driven
        bool levelMatch = true;      // hold the driven signal at the loudness of the dry one
    };

    //  The curves. Each has slope 1 at zero and flattens out:
    //  soft: even on both sides, odd harmonics only. tube: lopsided (the top flattens at 0.69, the bottom at -1.81),
    //  which adds even harmonics. hard: straight up to a third of full scale, flat from two thirds.
    inline double satCurve (SatCharacter c, double x)
    {
        switch (c)
        {
            case SatTube:
            {
                static const double tb = std::tanh (0.44), norm = 1.0 - tb * tb;     // World FX's bias (4 x 0.11)
                return (std::tanh (x + 0.44) - tb) / norm;
            }
            case SatHard:
            {
                const double a = std::fabs (x);
                if (a <= 1.0 / 3.0) return x;
                if (a >= 2.0 / 3.0) return x < 0 ? -2.0 / 3.0 : 2.0 / 3.0;
                const double y = (3.0 - (2.0 - 3.0 * a) * (2.0 - 3.0 * a)) / 4.5;
                return x < 0 ? -y : y;
            }
            default: return std::tanh (x);
        }
    }

    //  the same curves summed up from 0 (their antiderivatives)
    inline double satCurveSum (SatCharacter c, double x)
    {
        auto lncosh = [] (double v) { const double a = std::fabs (v); return a + std::log1p (std::exp (-2.0 * a)) - 0.69314718055994531; };
        switch (c)
        {
            case SatTube: { static const double tb = std::tanh (0.44), norm = 1.0 - tb * tb; return (lncosh (x + 0.44) - tb * x) / norm; }
            case SatHard:
            {
                const double a = std::fabs (x);
                if (a <= 1.0 / 3.0) return 0.5 * a * a;
                auto mid = [] (double v) { const double d = 2.0 - 3.0 * v; return (3.0 * v + d * d * d / 9.0) / 4.5; };
                static const double from = 1.0 / 18.0 - mid (1.0 / 3.0), top = from + mid (2.0 / 3.0);
                return a >= 2.0 / 3.0 ? top + 2.0 / 3.0 * (a - 2.0 / 3.0) : from + mid (a);
            }
            default: return lncosh (x);
        }
    }

    namespace detail
    {
        //  The all-pass coefficients of a half-band filter pair (the classic elliptic design, as in Laurent de
        //  Soras' HIIR): `n` coefficients, `transition` = width of the band between pass and stop as a share of
        //  the sample rate (0 .. 0.5).
        inline void halfBandCoefs (double* coef, int n, double transition)
        {
            const double kPi = 3.14159265358979323846;
            double k = std::tan ((1.0 - transition * 2.0) * kPi / 4.0);
            k *= k;
            const double kk = std::pow (1.0 - k * k, 0.25);
            const double e = 0.5 * (1.0 - kk) / (1.0 + kk), e4 = e * e * e * e;
            const double q = e * (1.0 + e4 * (2.0 + e4 * (15.0 + 150.0 * e4)));
            const int order = n * 2 + 1;
            for (int idx = 0; idx < n; ++idx)
            {
                const int c = idx + 1;
                double num = 0.0, den = 0.0, term;
                int i = 0, j = 1;
                do { term = std::pow (q, double (i * (i + 1))) * std::sin ((i * 2 + 1) * c * kPi / order) * j; num += term; j = -j; ++i; }
                while (std::fabs (term) > 1e-100);
                i = 1; j = -1;
                do { term = std::pow (q, double (i * i)) * std::cos (i * 2 * c * kPi / order) * j; den += term; j = -j; ++i; }
                while (std::fabs (term) > 1e-100);
                double ww = num * std::pow (q, 0.25) / (den + 0.5);
                ww *= ww;
                const double x = std::sqrt ((1.0 - ww * k) * (1.0 - ww / k)) / (1.0 + ww);
                coef[idx] = (1.0 - x) / (1.0 + x);
            }
        }

        //  One doubling of the sample rate and the halving back, sharing the same filter design.
        template <int N> struct HalfBand
        {
            double a[N] {};
            double ux[N] {}, uy[N] {}, dx[N] {}, dy[N] {};

            void design (double transition) { halfBandCoefs (a, N, transition); }
            void clear() { for (int i = 0; i < N; ++i) ux[i] = uy[i] = dx[i] = dy[i] = 0.0; }

            inline void up (double x, double& o0, double& o1)
            {
                double p0 = x, p1 = x;
                for (int i = 0; i < N; i += 2) { const double y = a[i] * (p0 - uy[i]) + ux[i]; ux[i] = p0; uy[i] = y; p0 = y; }
                for (int i = 1; i < N; i += 2) { const double y = a[i] * (p1 - uy[i]) + ux[i]; ux[i] = p1; uy[i] = y; p1 = y; }
                o0 = p0; o1 = p1;
            }
            inline double down (double i0, double i1)
            {
                double p0 = i1, p1 = i0;
                for (int i = 0; i < N; i += 2) { const double y = a[i] * (p0 - dy[i]) + dx[i]; dx[i] = p0; dy[i] = y; p0 = y; }
                for (int i = 1; i < N; i += 2) { const double y = a[i] * (p1 - dy[i]) + dx[i]; dx[i] = p1; dy[i] = y; p1 = y; }
                return 0.5 * (p0 + p1);
            }
        };

        //  where the level match starts from: what a moderate sine loses or gains in the curve at this drive
        inline double satStaticMatch (SatCharacter c, double pre)
        {
            double sIn = 0, sOut = 0;
            for (int i = 0; i < 128; ++i)
            {
                const double x = 0.3 * std::sin (6.283185307179586 * i / 128), y = satCurve (c, pre * x);
                sIn += x * x; sOut += y * y;
            }
            return sOut > 1e-12 ? std::sqrt (sIn / sOut) : 1.0;
        }
    }

    class Saturator
    {
    public:
        void prepare (double sampleRate)
        {
            fs = sampleRate;
            aSmooth = std::exp (-1.0 / (0.020 * fs));                 // knobs glide in 20 ms
            onStep = 1.0 / (0.010 * fs);                              // switches fade in 10 ms
            winLen = std::max (16, int (0.010 * fs + 0.5));           // the level match looks at the last 320 ms, in 32 pieces
            aMatch = 1.0 - std::exp (-double (winLen) / (0.100 * fs)); // and moves to what it sees over 100 ms
            aDc = 1.0 - std::exp (-6.283185307179586 * 1.0 / (4.0 * fs));          // 1 Hz
            for (auto& c : ch) { c.h1.design (0.04); c.h2.design (0.25); }
            reset();
        }

        void reset()
        {
            clearChannels();
            fresh = true; cold = false;
            accIn = accWet = sumIn = sumWet = 0.0; accN = winAt = 0;
            for (int k = 0; k < kWin; ++k) winIn[k] = winWet[k] = 0.0;
        }

        //  in place; numCh 1 or 2
        void process (const SatParams& p, float* const* io, int numCh, int n)
        {
            numCh = std::max (1, std::min (kMaxCh, numCh));
            const SatCharacter want = SatCharacter (std::max (0, std::min (int (kNumSatCharacters) - 1, int (p.character))));
            const double onT = p.on ? 1.0 : 0.0;
            sDrive.tgt = std::max (0.0, std::min (48.0, p.drive));
            sOut.tgt = std::max (-60.0, std::min (24.0, p.output));
            sMix.tgt = clamp01 (p.mix);
            const double toneHz = std::max (500.0, std::min (20000.0, p.tone));
            sTone.tgt = std::log2 (toneHz);
            const double toneT = toneHz < 19999.0 ? 1.0 : 0.0;
            if (fresh)
            {
                sDrive.snap (sDrive.tgt); sOut.snap (sOut.tgt); sMix.snap (sMix.tgt); sTone.snap (sTone.tgt);
                onW = onT; toneW = toneT; cur = old = want; charW = 1.0;
                pre = dbToLin (sDrive.cur); outG = dbToLin (sOut.cur); kTone = toneCoef();
                matchG = detail::satStaticMatch (cur, pre);
                sGain.snap (p.levelMatch ? matchG : 1.0);
                fresh = false;
            }
            if (onW == 0.0 && onT == 0.0)
            {
                //  off: the input, untouched, but as late as the effect is when on, so nothing shifts when it is switched
                for (int c = 0; c < numCh; ++c)
                    for (int i = 0; i < n; ++i) io[c][i] = ch[c].delayed (io[c][i]);
                if (! cold) { for (auto& c : ch) c.clearFilters(); cold = true; }
                return;
            }
            cold = false;
            //  a new character fades in over the old one (if a fade is already running, it finishes first)
            if (want != cur && charW >= 1.0)
            {
                matchG *= detail::satStaticMatch (want, pre) / detail::satStaticMatch (cur, pre);
                for (auto& c : ch) { c.alt[1] = c.alt[0]; c.alt[0] = Shaper{}; }
                old = cur; cur = want; charW = 0.0;
            }

            for (int i = 0; i < n; ++i)
            {
                if (sDrive.step (aSmooth)) pre = dbToLin (sDrive.cur);
                if (sOut.step (aSmooth)) outG = dbToLin (sOut.cur);
                if (sTone.step (aSmooth)) kTone = toneCoef();
                sMix.step (aSmooth);
                sGain.tgt = p.levelMatch ? matchG : 1.0;
                sGain.step (aSmooth);
                walk (onW, onT, onStep);
                walk (toneW, toneT, onStep);
                if (charW < 1.0) charW = std::min (1.0, charW + onStep);
                const double f = scurve (onW), tw = scurve (toneW), cw = scurve (charW);
                const double m = sMix.cur, g = sGain.cur;

                for (int c = 0; c < numCh; ++c)
                {
                    Channel& C = ch[c];
                    const double x = io[c][i];
                    const float dry = C.delayed (io[c][i]);
                    double a0, a1, b[4];
                    C.h1.up (x, a0, a1);
                    C.h2.up (a0, b[0], b[1]);
                    C.h2.up (a1, b[2], b[3]);
                    for (double& s : b)
                    {
                        double w = shape (C.alt[0], cur, pre * s, tw);
                        if (cw < 1.0) w = w * cw + shape (C.alt[1], old, pre * s, tw) * (1.0 - cw);
                        accIn += s * s; accWet += w * w;
                        const double clean = 0.5 * (s + C.last); C.last = s;                // (as late as the average)
                        s = (1.0 + kEven1 + kEven2) * (clean * (1.0 - m) + w * g * m) - kEven1 * C.even - kEven2 * C.even2;
                        C.even2 = C.even; C.even = s;
                    }
                    const double d0 = C.h2.down (b[0], b[1]);       // in this order: each call moves the filter on
                    const double d1 = C.h2.down (b[2], b[3]);
                    const double y = C.h1.down (d0, d1) * outG;
                    io[c][i] = f >= 1.0 ? float (y) : float (dry + f * (y - dry));
                }

                if (++accN >= winLen)
                {
                    //  The level match: the loudness of what went in over the last 320 ms against what the curve
                    //  gave back over the same time. A fixed stretch of time (not a fading memory), so that after a
                    //  loud passage it is right again within a third of a second. It stands still in silence and
                    //  is held within limits, so it can never scream.
                    sumIn += accIn - winIn[winAt]; sumWet += accWet - winWet[winAt];
                    winIn[winAt] = accIn; winWet[winAt] = accWet;
                    winAt = (winAt + 1) % kWin;
                    if (winAt == 0) { sumIn = sumWet = 0.0; for (int k = 0; k < kWin; ++k) { sumIn += winIn[k]; sumWet += winWet[k]; } }   // no drift
                    const double floorE = 1e-9 * double (winLen) * 4.0 * numCh * kWin;
                    if (sumIn > floorE && sumWet > floorE * 1e-3)
                    {
                        const double target = std::max (0.001, std::min (4.0, std::sqrt (sumIn / sumWet)));
                        matchG += (target - matchG) * aMatch;
                    }
                    accIn = accWet = 0.0; accN = 0;
                }
            }
        }

        //  The oversampling filters make the signal 3.9 samples late up to about 5 kHz (measured; the same at every
        //  sample rate), a little more or less above. Reported as 4, so that a parallel path can be lined up with it.
        static constexpr int latencySamples() { return 4; }
        //  what the level match is doing right now, in dB (for a small read-out)
        double levelMatchDb() const { return 20.0 * std::log10 (std::max (1e-9, matchG)); }

    private:
        struct Shaper { double lp = 0, dc = 0, x = 0, sum = 0; SatCharacter c = kNumSatCharacters; };
        struct Channel
        {
            detail::HalfBand<8> h1;      // 1x <-> 2x: steep, the audio band reaches almost to the top
            detail::HalfBand<3> h2;      // 2x <-> 4x: there is room, so a short one does
            Shaper alt[2];               // the character in use, and the one fading out
            double last = 0, even = 0, even2 = 0;   // the sample before, and the filter that gives the average its top back
            float line[4] {};            // the input, 4 samples back: what "off" gives, and what on/off fades between
            int at = 0;
            inline float delayed (float x) { const float y = line[at]; line[at] = x; at = (at + 1) & 3; return y; }
            void clearFilters() { h1.clear(); h2.clear(); alt[0] = alt[1] = Shaper{}; last = even = even2 = 0.0; }
        };

        //  one oversampled sample through a curve, its tone filter and the removal of a standing offset
        inline double shape (Shaper& s, SatCharacter c, double v, double toneAmount)
        {
            //  The curve's average between the last sample and this one, not its value at this one: a corner that falls between
            //  two samples is then where it is, so far less folds back (antiderivative anti-aliasing: Parker, Zavalishin and
            //  Le Bivic, 2016; owner, entry 1078). The average is half a sample late (of four to one) and a little dull; `level` undoes both.
            if (s.c != c) { s.c = c; s.x = v; s.sum = satCurveSum (c, v); }
            const double sum = satCurveSum (c, v), dx = v - s.x;
            double w = std::fabs (dx) > 1e-4 ? (sum - s.sum) / dx : satCurve (c, 0.5 * (v + s.x));
            s.x = v; s.sum = sum;
            s.lp += kTone * (w - s.lp);
            w += toneAmount * (s.lp - w);
            //  a lopsided curve leaves a standing offset: the slow average (1 Hz) of the driven signal is taken away.
            //  At 1 Hz it costs the bass nothing that can be measured (0.002 dB at 50 Hz).
            s.dc += aDc * (w - s.dc);
            return w - s.dc;
        }
        void clearChannels() { for (auto& c : ch) { c.clearFilters(); for (float& v : c.line) v = 0.0f; c.at = 0; } }
        double toneCoef() const { return 1.0 - std::exp (-6.283185307179586 * std::exp2 (sTone.cur) / (4.0 * fs)); }

        double fs = 48000, aSmooth = 0, onStep = 0, aMatch = 0, aDc = 0;
        Channel ch[kMaxCh];
        Smooth sDrive, sOut, sMix, sTone, sGain;
        double pre = 1, outG = 1, kTone = 1;
        double onW = 1, toneW = 0, charW = 1;
        SatCharacter cur = SatSoft, old = SatSoft;
        static constexpr int kWin = 32;
        static constexpr double kEven1 = 0.70879029, kEven2 = 0.0061532;       // flat within 0.0005 dB to 20 kHz with the average before it, at 44.1 and 48 kHz
        double accIn = 0, accWet = 0, sumIn = 0, sumWet = 0, matchG = 1;
        double winIn[kWin] {}, winWet[kWin] {};
        int accN = 0, winLen = 480, winAt = 0;
        bool fresh = true, cold = false;
    };
}
