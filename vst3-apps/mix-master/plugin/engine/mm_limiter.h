#pragma once

// MIX MASTER - the true-peak limiter. Plain C++, header only (the bench and
// the plug-in run the same code).
//
// WHAT IT GUARANTEES, and why:
//
//   1. TRUE PEAK. The detector reconstructs the signal between the samples
//      (4x, a 65-tap Kaiser-windowed sinc; its phase 0 is the sample itself,
//      delayed 8 samples exactly) and takes the largest value of the four
//      phases on either channel: tp[n] covers the stretch [n-8, n-7.25].
//   2. THE GAIN IS THERE BEFORE THE PEAK. The gain reduction a peak needs
//      (dB) goes through a sliding maximum over W = L + H + 1 samples, a
//      release, and a moving average of length L over the LINEAR gain; the
//      audio is delayed by D = 8 + L. Every value the average sees when the
//      peak's sample leaves the delay comes from a window that contains that
//      peak, so the gain there is never above what the peak needs - by
//      construction, not by tuning - and it arrives as a ramp L long.
//   3. BASS CANNOT MODULATE IT. H (22 ms) makes the window longer than half a
//      period of 25 Hz: on a sustained low note the maximum never lets go
//      between two peaks, the gain is constant, and a constant gain adds no
//      distortion (the Bus Strip compressor's held detector, here too).
//   4. THE LATENCY IS CONSTANT: D samples whether the limiter is on, off, or
//      not touching the signal - so a host never re-compensates, and EXPORT
//      CLEAN can switch it out without moving anything. Off, or below the
//      ceiling, the output is the input delayed, bit for bit.
//
// Stereo-linked (one gain for both channels: the image does not move).

#include <algorithm>
#include <cmath>
#include <vector>

namespace mm
{
    class TruePeak4x
    {
    public:
        static constexpr int kDelay = 8;              // phase 0 = the sample itself, this late
        TruePeak4x()
        {
            //  h[i] = sinc ((i - 32) / 4) * kaiser (beta 9), i = 0..64
            const double beta = 9.0;
            auto bessel = [] (double x) { double s = 1, t = 1; for (int k = 1; k < 40; ++k) { t *= (x / (2.0 * k)) * (x / (2.0 * k)); s += t; } return s; };
            const double i0b = bessel (beta);
            for (int i = 0; i < 65; ++i)
            {
                const double t = (i - 32) / 4.0, r = (i - 32) / 32.0;
                const double sinc = std::fabs (t) < 1e-12 ? 1.0 : std::sin (3.14159265358979323846 * t) / (3.14159265358979323846 * t);
                h[i] = sinc * bessel (beta * std::sqrt (std::max (0.0, 1.0 - r * r))) / i0b;
            }
            reset();
        }
        void reset() { for (auto& v : x) v = 0.0; pos = 0; }
        //  push one sample; the largest |value| over the four phases
        inline double push (double in)
        {
            pos = (pos + 1) & 31;
            x[pos] = in;
            double best = std::fabs (x[(pos - kDelay) & 31]);             // phase 0, exactly
            for (int ph = 1; ph < 4; ++ph)
            {
                double y = 0.0;
                for (int j = 0; j < 16; ++j) y += h[4 * j + ph] * x[(pos - j) & 31];
                best = std::max (best, std::fabs (y));
            }
            return best;
        }
    private:
        double h[65];
        double x[32];
        int pos = 0;
    };

    class Limiter
    {
    public:
        //  the look-ahead: 3 ms; the hold: 22 ms (half a period of 25 Hz is 20 ms)
        //  lookMs / holdMs: the design (3 / 22 ms); the bench detunes them to
        //  prove its checks can fail
        void prepare (double sampleRate, double lookMs = 3.0, double holdMs = 22.0)
        {
            fs = sampleRate > 1000.0 ? sampleRate : 48000.0;
            L = std::max (1, (int) std::lround (lookMs * 0.001 * fs));
            W = L + (int) std::lround (holdMs * 0.001 * fs) + 1;
            D = TruePeak4x::kDelay + L;
            for (auto& d : dl) d.assign ((size_t) D, 0.0f);
            ring.assign ((size_t) L, 1.0);
            mqVal.assign ((size_t) W + 2, 0.0); mqPos.assign ((size_t) W + 2, 0);
            fadeStep = 1.0 / (0.010 * fs);
            reset();
        }
        void reset()
        {
            for (auto& d : dl) std::fill (d.begin(), d.end(), 0.0f);
            std::fill (ring.begin(), ring.end(), 1.0);
            dpos = rpos = 0; sum = (double) L; nonUnity = 0;
            head = tail = 0; count = 0; t = 0;
            rel = 0.0; w = -1.0; ginSm = 1.0;
            tpIn[0].reset(); tpIn[1].reset(); tpOut[0].reset(); tpOut[1].reset();
            grNow = 0.0; tpOutMax = 0.0;
        }
        int latency() const { return D; }

        //  on: the limiter works. ceilDb: the true-peak ceiling (dBTP, <= 0).
        //  gainDb: drive into it (>= 0). releaseMs: how fast the gain comes back.
        //  truePeak false = sample-peak detection (for the bench, to show what
        //  the true-peak detector is for).
        void process (float* const* ch, int numCh, int n, bool on, double ceilDb, double gainDb, double releaseMs, bool truePeak = true)
        {
            numCh = std::max (1, std::min (2, numCh));
            const double ceil = std::pow (10.0, std::min (0.0, ceilDb) / 20.0);
            const double ginT = std::pow (10.0, std::max (0.0, gainDb) / 20.0);
            const double a = std::exp (-1.0 / (std::max (1.0, releaseMs) * 0.001 * fs));
            const double aG = std::exp (-1.0 / (0.020 * fs));
            const double wT = on ? 1.0 : 0.0;
            if (w < 0.0) { w = wT; ginSm = ginT; }                       // the first block: no fade-in
            double grBlock = 0.0, tpBlock = 0.0;
            for (int i = 0; i < n; ++i)
            {
                if (w != wT) w = w < wT ? std::min (wT, w + fadeStep) : std::max (wT, w - fadeStep);
                ginSm = ginT + (ginSm - ginT) * aG;
                if (std::fabs (ginSm - ginT) < 1e-9) ginSm = ginT;
                const double ws = w * w * (3.0 - 2.0 * w);
                const double pre = 1.0 + (ginSm - 1.0) * ws;             // exactly 1 when off

                //  ---- the detector: what this stretch of the signal needs --------
                double tp = 0.0;
                float xin[2];
                for (int c = 0; c < numCh; ++c)
                {
                    xin[c] = pre == 1.0 ? ch[c][i] : (float) (ch[c][i] * pre);
                    const double p = tpIn[c].push (xin[c]);
                    tp = std::max (tp, truePeak ? p : std::fabs ((double) xin[c]));
                }
                //  (with sample-peak detection the value belongs to "now", not 8 ago;
                //  the window is long enough either way)
                const double need = tp > ceil ? 20.0 * std::log10 (tp / ceil) : 0.0;

                //  ---- sliding maximum over W (a monotone queue) ------------------------
                while (count > 0 && mqVal[(size_t) ((tail + cap() - 1) % cap())] <= need) { tail = (tail + cap() - 1) % cap(); --count; }
                mqVal[(size_t) tail] = need; mqPos[(size_t) tail] = t; tail = (tail + 1) % cap(); ++count;
                while (mqPos[(size_t) head] <= t - W) { head = (head + 1) % cap(); --count; }
                const double held = mqVal[(size_t) head];
                ++t;

                //  ---- release (dB), then the moving average of the linear gain ---------
                rel = std::max (held, rel * a);
                if (rel < 1.0e-7) rel = 0.0;
                const double g = rel == 0.0 ? 1.0 : std::exp (-rel * 0.11512925464970229);     // 10^(-rel/20)
                const double old = ring[(size_t) rpos];
                ring[(size_t) rpos] = g; rpos = (rpos + 1) % L;
                nonUnity += (g != 1.0 ? 1 : 0) - (old != 1.0 ? 1 : 0);
                if (nonUnity == 0) sum = (double) L; else sum += g - old;
                const double s = nonUnity == 0 ? 1.0 : std::min (1.0, sum / (double) L);
                const double gApplied = 1.0 + (s - 1.0) * ws;            // exactly 1 when off or untouched
                if (s < 1.0) grBlock = std::min (grBlock, 20.0 * std::log10 (std::max (1e-9, s)) * ws);

                //  ---- the audio, D samples late ---------------------------------------
                for (int c = 0; c < numCh; ++c)
                {
                    const float delayed = dl[c][(size_t) dpos];
                    dl[c][(size_t) dpos] = xin[c];
                    const float y = gApplied == 1.0 ? delayed : (float) (delayed * gApplied);
                    ch[c][i] = y;
                    tpBlock = std::max (tpBlock, tpOut[c].push (y));
                }
                dpos = (dpos + 1) % D;
            }
            grNow = grBlock;
            tpOutMax = tpBlock;
        }

        double gainReductionDb() const { return grNow; }        // this block's deepest, <= 0
        double truePeakOut() const { return tpOutMax; }         // this block's output true peak, linear

    private:
        int cap() const { return W + 2; }
        double fs = 48000.0;
        int L = 144, W = 1201, D = 152;
        std::vector<float> dl[2];
        std::vector<double> ring;
        std::vector<double> mqVal; std::vector<long long> mqPos;
        int dpos = 0, rpos = 0, head = 0, tail = 0, count = 0, nonUnity = 0;
        long long t = 0;
        double sum = 144.0, rel = 0.0, w = -1.0, ginSm = 1.0, fadeStep = 0.002;
        TruePeak4x tpIn[2], tpOut[2];
        double grNow = 0.0, tpOutMax = 0.0;
    };
}
