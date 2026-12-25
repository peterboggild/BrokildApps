// COPIED from Spor by its tools/sync-klem.mjs: change it there, not here.
#pragma once

// KLEM: a compressor with character, in the manner of the Empirical Labs Distressor (owner, entries 1080-1083): one input
// knob into a fixed threshold, ratios that each have a knee and a way of letting go of their own, and a colour stage whose
// harmonics grow with how hard it compresses. Written from its published behaviour, not from its circuit. 4 samples late.
//
// The way through: input gain -> the detector (its own low cut and 6 kHz lift; the loudest of both sides when linked) -> the
// gain computer in dB (threshold, knee, ratio, attack, release) -> 4 times oversampled: gain, colour, mix -> output gain.
// The oversampling, the antiderivative anti-aliasing and the filter that gives the average its top back are the Saturator's.

#include "saturator.h"

namespace tidespor::dsp
{
    enum KlemRatio : int { Klem1, Klem2, Klem3, Klem4, Klem6, KlemOpto, Klem20, KlemNuke, kNumKlemRatios };
    enum KlemColour : int { KlemClean, KlemSecond, KlemThird, kNumKlemColours };

    struct KlemParams
    {
        bool on = true;
        double input = 0;            // dB into the fixed threshold, -12 .. 36
        double output = 0;           // dB, -36 .. 24
        double attack = 5;           // ms, 0.05 .. 30: 63 % of the way
        double release = 0.3;        // seconds, 0.05 .. 3.5: 90 % of the way back
        KlemRatio ratio = Klem4;
        KlemColour colour = KlemClean;
        bool lowCut = true;          // the detector hears less under 100 Hz: a kick does not pull everything down
        bool lift = false;           // the detector hears more round 6 kHz: harshness and esses are held harder
        bool british = false;        // all the buttons in at once: later, over the mark, and dirtier
        bool link = true;            // both sides go down together
        double mix = 1;              // 0 dry (as it came in) .. 1
    };

    namespace klem
    {
        constexpr double kThreshold = -20;                  // dBFS, peaks
        struct Shape { double slope, knee, attackMin, release; };     // slope: dB down per dB over; knee: dB wide; ms; times the knob
        //  the low ratios bend over most of the range, the high ones over little
        constexpr Shape kShapes[kNumKlemRatios] = {
            { 0, 1, 0, 1 }, { 1.0 / 2, 30, 0, 1 }, { 2.0 / 3, 24, 0, 1 }, { 3.0 / 4, 15, 0, 1 }, { 5.0 / 6, 10, 0, 1 },
            { 9.0 / 10, 14, 3, 1.5 }, { 19.0 / 20, 5, 0, 1 }, { 1.0, 2, 0, 1 } };

        //  how many dB a level this many dB over the threshold is taken down
        inline double down (const Shape& s, double over)
        {
            const double h = s.knee * 0.5;
            if (over <= -h) return 0;
            if (over >= h) return s.slope * over;
            const double t = over + h;
            return s.slope * t * t / (2 * s.knee);
        }
        inline double down (KlemRatio r, bool british, double levelDb)
        {
            const double over = levelDb - kThreshold;
            double d = down (kShapes[r], over);
            //  the British mode: past the knee it goes over the mark (a louder note comes out quieter), then levels out
            if (british && r != Klem1) { const double x = std::max (0.0, over); d += 3.5 * x * x / (x * x + 60); }
            return d;
        }
    }

    class Klem
    {
    public:
        void prepare (double sampleRate)
        {
            fs = sampleRate;
            aSmooth = std::exp (-1.0 / (0.020 * fs)); onStep = 1.0 / (0.010 * fs);
            aDc = 1.0 - std::exp (-6.283185307179586 * 3.0 / (4.0 * fs));
            //  the detector's filters: a 2nd-order high-pass at 100 Hz, a bell of 9 dB at 6 kHz
            const double pi = 3.14159265358979;
            { const double w = 2 * pi * 100 / fs, c = std::cos (w), a = std::sin (w) / 1.41421356, n = 1 + a; hp = { (1 + c) / 2 / n, -(1 + c) / n, (1 + c) / 2 / n, -2 * c / n, (1 - a) / n }; }
            { const double w = 2 * pi * std::min (6000.0, fs * 0.4) / fs, c = std::cos (w), A = std::pow (10.0, 9.0 / 40), a = std::sin (w) / 1.4, n = 1 + a / A; bell = { (1 + a * A) / n, -2 * c / n, (1 - a * A) / n, -2 * c / n, (1 - a / A) / n }; }
            for (auto& c : ch) { c.h1.design (0.04); c.h2.design (0.25); }
            reset();
        }
        void reset()
        {
            for (auto& c : ch) { c.clear(); for (float& v : c.line) v = 0; c.at = 0; }
            for (auto& d : det) d = Detector{};
            fresh = true; cold = false; shown = 0;
        }

        //  in place; numCh 1 or 2
        void process (const KlemParams& p, float* const* io, int numCh, int n)
        {
            numCh = std::max (1, std::min (kMaxCh, numCh));
            const KlemRatio ratio = KlemRatio (std::max (0, std::min (int (kNumKlemRatios) - 1, int (p.ratio))));
            const KlemColour colour = KlemColour (std::max (0, std::min (int (kNumKlemColours) - 1, int (p.colour))));
            const double onT = p.on ? 1 : 0, secT = colour == KlemSecond ? 1 : 0, thiT = colour == KlemThird ? 1 : 0, cutT = p.lowCut ? 1 : 0, liftT = p.lift ? 1 : 0, britT = p.british ? 1 : 0, linkT = p.link ? 1 : 0;
            sIn.tgt = std::max (-12.0, std::min (36.0, p.input)); sOut.tgt = std::max (-36.0, std::min (24.0, p.output)); sMix.tgt = clamp01 (p.mix);
            if (fresh)
            {
                sIn.snap (sIn.tgt); sOut.snap (sOut.tgt); sMix.snap (sMix.tgt); inG = dbToLin (sIn.cur); outG = dbToLin (sOut.cur);
                onW = onT; secW = secT; thiW = thiT; cutW = cutT; liftW = liftT; britW = britT; linkW = linkT; fresh = false;
            }
            if (onW == 0 && onT == 0)
            {   // off: the input, as late as when on
                for (int c = 0; c < numCh; ++c) for (int i = 0; i < n; ++i) io[c][i] = ch[c].delayed (io[c][i]);
                if (! cold) { for (auto& c : ch) c.clear(); for (auto& d : det) d = Detector{}; cold = true; shown = 0; }
                return;
            }
            cold = false;
            const klem::Shape& sh = klem::kShapes[ratio];
            const double attackMs = std::max (sh.attackMin, std::max (0.05, std::min (30.0, p.attack)));
            const double rel = std::max (0.05, std::min (3.5, p.release)) * sh.release;
            const double kA = 1 - std::exp (-1 / (attackMs * 0.001 * fs)), kR = 1 - std::exp (-2.302585 / (rel * fs));
            //  Nuke lets go at a steady pace instead of slowing down: what gives a room its breath
            const double pace = 20 / (rel * fs);
            const double kMemUp = 1 - std::exp (-1 / (0.8 * fs)), kMemDown = 1 - std::exp (-2.302585 / (4 * rel * fs));
            const double kSlow = 1 - std::exp (-1 / (0.040 * fs)), kLag = 1 - std::exp (-1 / (0.0008 * fs));

            for (int i = 0; i < n; ++i)
            {
                if (sIn.step (aSmooth)) inG = dbToLin (sIn.cur);
                if (sOut.step (aSmooth)) outG = dbToLin (sOut.cur);
                sMix.step (aSmooth);
                walk (onW, onT, onStep); walk (secW, secT, onStep); walk (thiW, thiT, onStep); walk (cutW, cutT, onStep); walk (liftW, liftT, onStep); walk (britW, britT, onStep); walk (linkW, linkT, onStep);
                double lev[2] { 0, 0 };
                for (int c = 0; c < numCh; ++c)
                {
                    Detector& D = det[c];
                    double x = double (io[c][i]) * inG;
                    x += cutW * (D.cut.step (hp, x) - x);
                    x += liftW * (D.lift.step (bell, x) - x);
                    lev[c] = std::fabs (x);
                }
                if (numCh > 1) { const double m = std::max (lev[0], lev[1]); lev[0] += linkW * (m - lev[0]); lev[1] += linkW * (m - lev[1]); }
                double most = 0;
                for (int c = 0; c < numCh; ++c)
                {
                    Detector& D = det[c];
                    const double db = lev[c] > 1e-6 ? 20 * std::log10 (lev[c]) : -120;
                    double want = klem::down (ratio, false, db);
                    if (britW > 0) want += britW * (klem::down (ratio, true, db) - want);
                    if (ratio == KlemOpto)
                    {   // the longer it has been compressing, the slower the last of it goes away
                        D.memory += (D.now > D.memory ? kMemUp : kMemDown) * (D.now - D.memory);
                        want = std::max (want, std::min (0.5 * D.memory, D.held));
                    }
                    //  letting go first, then the attack on top: no dent in the attack from the letting go
                    if (want >= D.held) D.held = want; else D.held = ratio == KlemNuke ? std::max (want, D.held - pace) : D.held + kR * (want - D.held);
                    D.now += kA * (D.held - D.now);
                    double out = D.now;
                    if (britW > 0)
                    {   // a moment later, and past where it is going
                        D.lag += kLag * (D.now - D.lag); D.slow += kSlow * (D.now - D.slow);
                        out += britW * (D.lag + 0.35 * std::max (0.0, D.lag - D.slow) - out);
                    }
                    else D.lag = D.slow = D.now;
                    D.next = out; most = std::max (most, out);
                }
                shown = most;
                const double f = scurve (onW), m = sMix.cur, dirt = std::max (secW, thiW), S = scurve (secW), T = scurve (thiW);
                for (int c = 0; c < numCh; ++c)
                {
                    Channel& C = ch[c]; Detector& D = det[c];
                    const double x = io[c][i]; const float dry = C.delayed (io[c][i]);
                    double a0, a1, b[4];
                    C.h1.up (x, a0, a1); C.h2.up (a0, b[0], b[1]); C.h2.up (a1, b[2], b[3]);
                    const double g1 = dbToLin (-D.next) * inG, dg = (g1 - D.gain) * 0.25;
                    //  how hard the colour stage is driven: a little always, more the more it is taken down
                    const double k1 = 10 * (0.22 + 0.085 * std::min (24.0, D.next) * 0.5) * (1 + 0.6 * britW), dk = (k1 - D.drive) * 0.25;
                    if (C.first) { C.first = false; D.gain = g1; D.drive = k1; }
                    for (double& s : b)
                    {
                        D.gain += C.settled ? dg : 0; D.drive += C.settled ? dk : 0;
                        const double y = s * D.gain, avg = 0.5 * (y + C.lastWet);
                        double w = avg;
                        if (dirt > 0)
                        {
                            const double v = y * D.drive;
                            double q = avg;
                            double e2 = avg, e3 = avg;
                            if (S > 0) e2 = shape (C.sat[0], SatTube, v * kGentle) / (D.drive * kGentle); else C.sat[0].fresh = true;
                            if (T > 0) e3 = shape (C.sat[1], SatSoft, v) / D.drive; else C.sat[1].fresh = true;
                            q += 0.8 * (S * (e2 - avg) + T * (e3 - avg));      // a fifth goes past the curve: a hit is rounded, not cut off
                            C.dc += aDc * (q - avg - C.dc);           // the standing offset of the lopsided curve, taken from what the curve added only
                            w = q - C.dc;
                        }
                        else { C.sat[0].fresh = C.sat[1].fresh = true; C.dc = 0; }
                        C.lastWet = y;
                        const double clean = 0.5 * (s + C.last); C.last = s;
                        s = (1 + kEven1 + kEven2) * (clean * (1 - m) + w * outG * m) - kEven1 * C.even - kEven2 * C.even2;
                        C.even2 = C.even; C.even = s;
                    }
                    C.settled = true; D.gain = g1; D.drive = k1;
                    const double d0 = C.h2.down (b[0], b[1]), d1 = C.h2.down (b[2], b[3]), y = C.h1.down (d0, d1);
                    io[c][i] = f >= 1 ? float (y) : float (dry + f * (y - dry));
                }
            }
        }

        static constexpr int latencySamples() { return 4; }
        double reductionDb() const { return shown; }        // now, dB (0 or more)

    private:
        struct Coef { double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0; };
        struct Biquad { double z1 = 0, z2 = 0; double step (const Coef& c, double x) { const double y = c.b0 * x + z1; z1 = c.b1 * x - c.a1 * y + z2; z2 = c.b2 * x - c.a2 * y; return y; } };
        struct Detector { Biquad cut, lift; double held = 0, now = 0, memory = 0, lag = 0, slow = 0, next = 0, gain = 1, drive = 1; };
        struct Sat { double x = 0, sum = 0; bool fresh = true; };
        struct Channel
        {
            detail::HalfBand<8> h1; detail::HalfBand<3> h2;
            Sat sat[2]; double last = 0, lastWet = 0, dc = 0, even = 0, even2 = 0; bool first = true, settled = false;
            float line[4] {}; int at = 0;
            inline float delayed (float x) { const float y = line[at]; line[at] = x; at = (at + 1) & 3; return y; }
            void clear() { h1.clear(); h2.clear(); sat[0] = sat[1] = Sat{}; last = lastWet = dc = even = even2 = 0; first = true; settled = false; }
        };
        //  a curve's average between the last sample and this one (see the Saturator)
        static double shape (Sat& s, SatCharacter c, double v)
        {
            const double sum = satCurveSum (c, v);
            if (s.fresh) { s.fresh = false; s.x = v; s.sum = sum; }
            const double dx = v - s.x, w = std::fabs (dx) > 1e-4 ? (sum - s.sum) / dx : satCurve (c, 0.5 * (v + s.x));
            s.x = v; s.sum = sum; return w;
        }

        double fs = 48000, aSmooth = 0, onStep = 0, aDc = 0;
        Coef hp, bell;
        Channel ch[kMaxCh]; Detector det[kMaxCh];
        Smooth sIn, sOut, sMix;
        double inG = 1, outG = 1, onW = 1, secW = 0, thiW = 0, cutW = 1, liftW = 0, britW = 0, linkW = 1, shown = 0;
        static constexpr double kEven1 = 0.70879029, kEven2 = 0.0061532;       // the Saturator's
        static constexpr double kGentle = 0.4;         // the 2nd harmonic grows with the drive, the 3rd with its square: driven less, it stays the 2nd
        bool fresh = true, cold = false;
    };
}
