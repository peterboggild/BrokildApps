// COPIED from Spor by its tools/sync-loud.mjs: change it there, not here.
#pragma once

// Spor stock effect: the maximiser, the second half of the Finaliser (owner, entries 1045-1047: "a great mastering
// maximiser like Elephant"). It makes a finished mix louder and lets nothing over a true-peak ceiling. The work is shared
// between three, so that none of them has to do so much that it is heard:
//
//  - The LEVEL rides slowly: what the music asks for all the time (a wall of guitars, a held bass) is taken by a gain that
//    hardly moves, so it neither pumps nor distorts. It listens to the highest peak of the last 25 ms (more than half a
//    cycle of 25 Hz): on a steady bass note it stands still.
//  - The PEAKS that stick up from that are taken by a fast gain, down before the peak comes (3 ms of look-ahead, in the
//    shape of an S) and back at the level's gain, not at none, within some hundredths of a second.
//  - The very shortest, the first moment of a drum hit, may go over by as much as the character allows (`room`). They are
//    not clipped: a gain so quick that it is back within a few thousandths of a second takes them, looking for the true
//    peak between the samples. Its smooth shape (1.5 ms) keeps what it adds close to the hit itself, under it, and out of
//    the treble: measured against Elephant, clipping put ten times as much there. Loud rounds the tips off first, softly,
//    at four times the sample rate, so nothing folds back.
//
// Sound nothing has to be done to passes untouched, late, bit for bit: the oversampled path only carries what is CHANGED,
// and is added to the delayed sound. The latency is the same whatever the settings, also switched off.
//
// Characters: 0 Clean (rides the most, touches the hits the least), 1 Punch (hits keep their snap), 2 Loud (quick, and rounds the tips).
// Both sides are turned down alike: the picture does not move.

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "common.h"

namespace tidespor::dsp
{
    /** What a character is made of. (Set by measuring against Elephant on the owner's songs: reports/finaliser.) */
    struct MaxiCharacter
    {
        double room, clip;                      // dB over the ceiling left to the quickest gain, and of it, how much is rounded off first
        double levelIn, levelOut, sustain;      // ms: the level's way down and back; how long something is asked for before the level takes it (a hit is over by then)
        double fastOut, snapOut;                // ms: the peaks' way back to the level, and the quickest gain's
    };
    inline MaxiCharacter maxiCharacter (int c)
    {
        static constexpr MaxiCharacter k[3] = { { 1.5, 0.0, 60.0, 450.0, 40.0, 60.0, 8.0 }, { 3.0, 0.0, 80.0, 400.0, 60.0, 40.0, 5.0 }, { 4.5, 0.5, 100.0, 250.0, 80.0, 25.0, 4.0 } };
        return k[std::clamp (c, 0, 2)];
    }

    struct MaximiserParams
    {
        bool on = true;
        double gain = 0.0;          // dB, into it
        double ceiling = -0.5;      // dB true peak (owner, entry 1071)
        int character = 1;          // 0 Clean, 1 Punch, 2 Loud
        double speed = 0.5;         // 0 slow .. 1 quick: how fast the gains come back
        const MaxiCharacter* own = nullptr;     // (for trying characters out)
    };

    namespace detail
    {
        inline double kaiserI0 (double x) { double s = 1, t = 1; for (int k = 1; k < 60; ++k) { t *= (x / (2.0 * k)) * (x / (2.0 * k)); s += t; } return s; }

        /** The highest of the last `len` values: a queue that only ever holds candidates for it */
        struct SlidingMax
        {
            std::vector<double> v; std::vector<long long> at;
            int cap = 0, head = 0, count = 0, len = 1; long long now = 0;
            void prepare (int length) { len = std::max (1, length); cap = len + 2; v.assign (size_t (cap), 0.0); at.assign (size_t (cap), 0); reset(); }
            /** A shorter stretch than it was made for (it starts empty: then the first `len` say nothing yet) */
            void length (int n) { len = std::clamp (n, 1, cap - 2); }
            void reset() { head = count = 0; now = 0; }
            double push (double x)
            {
                while (count > 0 && v[size_t ((head + count - 1) % cap)] <= x) --count;
                const int i = (head + count) % cap; v[size_t (i)] = x; at[size_t (i)] = now; ++count;
                while (at[size_t (head)] <= now - len) { head = (head + 1) % cap; --count; }
                ++now;
                return v[size_t (head)];
            }
        };

        /** An average over the last `len` values, exactly 1 while all of them are 1 */
        struct Average
        {
            std::vector<double> v; int pos = 0, others = 0; double sum = 0.0;
            void prepare (int len) { v.assign (size_t (std::max (1, len)), 1.0); reset(); }
            void reset() { std::fill (v.begin(), v.end(), 1.0); pos = 0; others = 0; sum = double (v.size()); }
            double push (double x)
            {
                double& old = v[size_t (pos)];
                others += (x != 1.0 ? 1 : 0) - (old != 1.0 ? 1 : 0);
                sum += x - old; old = x;
                if (++pos == int (v.size())) { pos = 0; sum = 0.0; for (double y : v) sum += y; }   // (afresh once a round: no drift)
                return others == 0 ? 1.0 : std::min (1.0, sum / double (v.size()));
            }
        };

        /** Late by a fixed number of samples */
        template <class T> struct Late
        {
            std::vector<T> v; int pos = 0;
            void prepare (int len) { v.assign (size_t (std::max (1, len)), T()); pos = 0; }
            void reset() { std::fill (v.begin(), v.end(), T()); pos = 0; }
            T push (T x) { T y = v[size_t (pos)]; v[size_t (pos)] = x; if (++pos == int (v.size())) pos = 0; return y; }
        };

        /** Four times the rate, and back: one filter (257 taps, 100 dB) both ways, 32 samples late each way */
        struct Four
        {
            static constexpr int kTaps = 257, kLate = 32, kPhase = 65;
            struct Table
            {
                float up[4][kPhase] {}; float down[kTaps] {};
                Table()
                {
                    //  the pass band ends at 0.4535 of the rate (20 kHz at 44.1), the stop band starts at 0.5465: aliases only
                    //  land above 20 kHz
                    const double beta = 9.6, i0 = kaiserI0 (beta);
                    double h[kTaps], s = 0.0;
                    for (int i = 0; i < kTaps; ++i)
                    {
                        const double t = (i - 128) / 4.0, r = (i - 128) / 128.0;
                        h[i] = (std::fabs (t) < 1e-12 ? 1.0 : std::sin (3.141592653589793 * t) / (3.141592653589793 * t)) * kaiserI0 (beta * std::sqrt (std::max (0.0, 1.0 - r * r))) / i0;
                        s += h[i];
                    }
                    for (int i = 0; i < kTaps; ++i) down[i] = float (h[i] / s);
                    for (int p = 0; p < 4; ++p)
                    {
                        double q = 0.0; for (int j = 0; j < kPhase; ++j) if (4 * j + p < kTaps) q += h[4 * j + p];
                        for (int j = 0; j < kPhase; ++j) up[p][j] = 4 * j + p < kTaps ? float (h[4 * j + p] / q) : 0.0f;
                    }
                }
            };
            static const Table& table() { static const Table t; return t; }
        };

        /** A history that can be read as one piece: written twice */
        template <int N> struct Line
        {
            std::array<float, size_t (2 * N)> v {}; int pos = 0;
            void reset() { v.fill (0.0f); pos = 0; }
            void push (float x) { pos = pos == 0 ? N - 1 : pos - 1; v[size_t (pos)] = v[size_t (pos + N)] = x; }
            const float* newestFirst() const { return v.data() + pos; }
        };
        inline float dot (const float* a, const float* b, int n)
        {
            float s0 = 0, s1 = 0, s2 = 0, s3 = 0; int i = 0;
            for (; i + 3 < n; i += 4) { s0 += a[i] * b[i]; s1 += a[i + 1] * b[i + 1]; s2 += a[i + 2] * b[i + 2]; s3 += a[i + 3] * b[i + 3]; }
            for (; i < n; ++i) s0 += a[i] * b[i];
            return (s0 + s1) + (s2 + s3);
        }
    }

    /** Loudness as ITU-R BS.1770 has it: the last 3 seconds, and the whole stretch since reset (gated). No memory taken. */
    class LoudnessMeter
    {
    public:
        void prepare (double sampleRate)
        {
            fs = sampleRate; hop = std::max (1, int (0.1 * fs + 0.5));
            //  the two filters worked out for this rate from their analogue shapes
            { const double f0 = 1681.974450955533, G = 3.999843853973347, Q = 0.7071752369554196, K = std::tan (3.141592653589793 * f0 / fs), Vh = std::pow (10.0, G / 20.0), Vb = std::pow (Vh, 0.4996667741545416), a0 = 1.0 + K / Q + K * K;
              b[0][0] = (Vh + Vb * K / Q + K * K) / a0; b[0][1] = 2.0 * (K * K - Vh) / a0; b[0][2] = (Vh - Vb * K / Q + K * K) / a0; a[0][0] = 2.0 * (K * K - 1.0) / a0; a[0][1] = (1.0 - K / Q + K * K) / a0; }
            { const double f0 = 38.13547087602444, Q = 0.5003270373238773, K = std::tan (3.141592653589793 * f0 / fs), a0 = 1.0 + K / Q + K * K;
              b[1][0] = 1.0; b[1][1] = -2.0; b[1][2] = 1.0; a[1][0] = 2.0 * (K * K - 1.0) / a0; a[1][1] = (1.0 - K / Q + K * K) / a0; }
            reset();
        }
        void reset() { for (auto& c : z) for (auto& s : c) s[0] = s[1] = 0.0; last.fill (0.0); at = 0; sum = 0.0; n = 0; blocks = 0; count.fill (0); power.fill (0.0); }
        void add (const float* l, const float* r, int m)
        {
            for (int i = 0; i < m; ++i)
            {
                const float* in[2] = { l, r };
                for (int c = 0; c < 2; ++c)
                {
                    double x = in[c][i];
                    for (int s = 0; s < 2; ++s) { const double y = b[s][0] * x + z[c][s][0]; z[c][s][0] = b[s][1] * x - a[s][0] * y + z[c][s][1]; z[c][s][1] = b[s][2] * x - a[s][1] * y; x = y; }
                    sum += x * x;
                }
                if (++n == hop)
                {
                    last[size_t (at)] = sum / hop; at = (at + 1) % 30; ++blocks; n = 0; sum = 0.0;
                    if (blocks >= 4) { double p = 0; for (int k = 1; k <= 4; ++k) p += last[size_t ((at - k + 30) % 30)]; p /= 4; const double L = db (p); if (L > -70.0) { const int bin = std::min (799, int ((L + 70.0) * 10.0)); ++count[size_t (bin)]; power[size_t (bin)] += p; } }
                }
            }
        }
        double shortTerm() const { const int k = int (std::min<long long> (30, blocks)); double p = 0; for (int i = 1; i <= k; ++i) p += last[size_t ((at - i + 30) % 30)]; return k ? db (p / k) : -100.0; }
        double integrated() const
        {
            double p = 0; long long m = 0; for (int i = 0; i < 800; ++i) { p += power[size_t (i)]; m += count[size_t (i)]; }
            if (! m) return -100.0;
            const double gate = db (p / double (m)) - 10.0; double q = 0; long long k = 0;
            for (int i = 0; i < 800; ++i) if (-70.0 + (i + 1) * 0.1 > gate) { q += power[size_t (i)]; k += count[size_t (i)]; }
            return k ? db (q / double (k)) : -100.0;
        }
    private:
        static double db (double p) { return -0.691 + 10.0 * std::log10 (std::max (1e-12, p)); }
        double fs = 48000.0, b[2][3] {}, a[2][2] {}, z[2][2][2] {}, sum = 0.0;
        std::array<double, 30> last {}; std::array<long long, 800> count {}; std::array<double, 800> power {};
        int hop = 4800, n = 0, at = 0; long long blocks = 0;
    };

    /** How late the maximiser is, whatever its settings */
    inline int maximiserLatency (double fs) { const int L = std::max (4, int (0.003 * fs + 0.5)), S = std::max (4, int (0.0015 * fs + 0.5)); return 2 * detail::Four::kLate + (2 * (L / 2) - 1) + detail::Four::kLate + (2 * (S / 2) - 1); }

    class Maximiser
    {
    public:
        void prepare (double sampleRate)
        {
            fs = sampleRate > 1000.0 ? sampleRate : 48000.0;
            half = std::max (4, int (0.003 * fs + 0.5)) / 2; look = 2 * half - 1;
            halfS = std::max (4, int (0.0015 * fs + 0.5)) / 2; lookS = 2 * halfS - 1;
            peakMax.prepare (look + 1); levelMax.prepare (int (0.025 * fs + 0.5)); heldMin.prepare (int (0.300 * fs + 0.5));
            lastMax.prepare (lookS + 1);
            for (auto& x : box) x.prepare (half);
            for (auto& x : boxR) x.prepare (half);
            for (auto& x : boxS) x.prepare (halfS);
            for (auto& x : wait) x.prepare (look);
            for (auto& x : dry) x.prepare (2 * detail::Four::kLate + look);
            for (auto& x : waitS) x.prepare (detail::Four::kLate + lookS);
            for (auto& x : off) x.prepare (maximiserLatency (fs));
            detail::Four::table();
            aKnob = std::exp (-1.0 / (0.020 * fs));
            reset();
        }
        /** Forgets the sound inside (a jump in the song) */
        void reset()
        {
            for (int c = 0; c < 2; ++c) { upIn[size_t (c)].reset(); downIn[size_t (c)].reset(); tpIn[size_t (c)].reset(); wait[size_t (c)].reset(); dry[size_t (c)].reset(); waitS[size_t (c)].reset(); off[size_t (c)].reset(); }
            peakMax.reset(); levelMax.reset(); heldMin.reset(); lastMax.reset();
            for (auto& x : box) x.reset();
            for (auto& x : boxR) x.reset();
            for (auto& x : boxS) x.reset();
            level = fast = lastEnv = 0.0; gPrev = 1.0; fresh = true; low = 0.0; clipped = 0.0;
        }
        int latency() const { return maximiserLatency (fs); }

        void process (const MaximiserParams& p, float* l, float* r, int n)
        {
            const MaxiCharacter k = p.own ? *p.own : maxiCharacter (p.character);
            const double wGain = dbToLin (std::clamp (p.gain, -24.0, 36.0)), wCeil = dbToLin (std::clamp (p.ceiling, -24.0, 0.0) - 0.03);   // (a true peak is looked for at four places a sample: the hair between them)
            if (fresh) { gain = wGain; ceil = wCeil; room = k.room; clip = k.clip; mixOn = p.on ? 1.0 : 0.0; fresh = false; }
            const double t = std::pow (6.0, 0.5 - clamp01 (p.speed));                        // 2.4 times slower .. 2.4 times quicker
            const double aIn = std::exp (-1.0 / (k.levelIn * 0.001 * fs)), aOut = std::exp (-1.0 / (k.levelOut * t * 0.001 * fs)), aFast = std::exp (-1.0 / (k.fastOut * t * 0.001 * fs)), aLast = std::exp (-1.0 / (k.snapOut * t * 0.001 * fs));
            const double step = 1.0 / (0.02 * fs), toLn = 0.11512925464970229;
            const auto& F = detail::Four::table();
            heldMin.length (int (k.sustain * 0.001 * fs + 0.5));
            low = 0.0; clipped = 0.0;
            float* io[2] = { l, r };
            for (int i = 0; i < n; ++i)
            {
                gain = knob (gain, wGain); ceil = knob (ceil, wCeil); room = knob (room, k.room); clip = knob (clip, k.clip);
                walk (mixOn, p.on ? 1.0 : 0.0, step);
                float x[2]; float late0[2];
                for (int c = 0; c < 2; ++c) { late0[c] = off[size_t (c)].push (io[c][i]); x[c] = float (io[c][i] * gain); }
                //  ---- up: four samples for each, and the highest of the eight ----
                Quad q[2]; double top = 0.0;
                for (int c = 0; c < 2; ++c)
                {
                    upIn[size_t (c)].push (x[c]);
                    const float* h = upIn[size_t (c)].newestFirst();
                    for (int ph = 0; ph < 4; ++ph) { q[c].v[ph] = detail::dot (h, F.up[ph], detail::Four::kPhase); top = std::max (top, double (std::fabs (q[c].v[ph]))); }
                }
                //  ---- how far it has to come down (dB) ----
                const double need = top > ceil ? 20.0 * std::log10 (top / ceil) : 0.0;
                const double stretch = peakMax.push (need), peak = std::max (0.0, stretch - room);   // (the hold: the look-ahead)
                //  what is asked for all the time: the least of the highest of every 25 ms (a held note asks once in each half
                //  cycle, down to 20 Hz, so this stands still under it), through `sustain` ms; a hit is over before that
                const double held = -heldMin.push (-levelMax.push (need));
                level = held + (level - held) * (held > level ? aIn : aOut);
                if (level < 1e-6) level = 0.0;
                fast = peak > fast ? peak : std::max (peak, level + (fast - level) * aFast);
                if (fast < level) fast = level;
                if (fast < 1e-6) fast = 0.0;
                const double g = box[1].push (box[0].push (fast == 0.0 ? 1.0 : std::exp (-fast * toLn)));
                //  the rounding, when there is any: of how far the peaks of this stretch still stick up, at most `clip`
                const double over = std::max (0.0, stretch - fast);
                const double end = boxR[1].push (boxR[0].push (over <= 1e-6 || clip <= 0.0 ? 1.0 : std::exp (-over * toLn)));
                const double topAt = end == 1.0 ? 0.0 : ceil / end, flat = end == 1.0 ? 0.0 : std::max (ceil, topAt * dbToLin (-clip));
                //  ---- the change it makes, at four times the rate, and down again ----
                const double knee = topAt > 0.0 ? flat * (2.5 - std::min (2.0, topAt / flat)) / 1.5 : 1e9;
                float y[2];
                for (int c = 0; c < 2; ++c)
                {
                    const Quad w = wait[size_t (c)].push (q[c]);
                    for (int ph = 0; ph < 4; ++ph)
                    {
                        const double gg = gPrev + (g - gPrev) * (ph + 1) * 0.25, in = w.v[ph], u = in * gg;
                        double out = u; const double m = std::fabs (u);
                        if (m > knee) { out = std::copysign (round (m, knee, topAt, flat), u); clipped = std::max (clipped, m / std::max (1e-9, std::fabs (out))); }
                        downIn[size_t (c)].push (gg == 1.0 && out == u ? 0.0f : float (out - in));
                        //  (the first of the four is the sample itself: read there, the change falls on it exactly)
                        if (ph == 0) y[c] = detail::dot (downIn[size_t (c)].newestFirst(), F.down, detail::Four::kTaps);
                    }
                    y[c] += dry[size_t (c)].push (x[c]);
                }
                gPrev = g;
                //  ---- the last true-peak stage ----
                double tp = 0.0;
                for (int c = 0; c < 2; ++c)
                {
                    tpIn[size_t (c)].push (y[c]);
                    const float* h = tpIn[size_t (c)].newestFirst();
                    for (int ph = 0; ph < 4; ++ph) tp = std::max (tp, double (std::fabs (detail::dot (h, F.up[ph], detail::Four::kPhase))));
                }
                const double left = lastMax.push (tp > ceil ? 20.0 * std::log10 (tp / ceil) : 0.0);
                lastEnv = std::max (left, lastEnv * aLast); if (lastEnv < 1e-6) lastEnv = 0.0;
                const double gS = boxS[1].push (boxS[0].push (lastEnv == 0.0 ? 1.0 : std::exp (-lastEnv * toLn)));
                low = std::min (low, 20.0 * std::log10 (g * gS));
                const float ws = float (scurve (mixOn));
                for (int c = 0; c < 2; ++c)
                {
                    const float d = waitS[size_t (c)].push (y[c]), o = gS == 1.0 ? d : float (d * gS);
                    io[c][i] = ws == 1.0f ? o : ws == 0.0f ? late0[c] : late0[c] + (o - late0[c]) * ws;
                }
            }
        }
        /** The most it was turned down in the last call, dB (0 or below); and by how much the clipper rounded a peak, dB */
        double gainReductionDb() const { return low * mixOn; }
        double clipDb() const { return clipped > 1.0 ? 20.0 * std::log10 (clipped) * mixOn : 0.0; }

    private:
        struct Quad { float v[4] { 0, 0, 0, 0 }; };
        double knob (double cur, double want) const { const double v = want + (cur - want) * aKnob; return std::fabs (v - want) < 1e-9 ? want : v; }
        //  straight up to `knee`, then a bend that is flat at `top` when what comes in is `end` (and stays there)
        static double round (double m, double knee, double end, double top)
        {
            if (m >= end) return top;
            const double span = end - knee; if (span <= 1e-12) return std::min (m, top);
            const double u = (m - knee) / span, s = span / (top - knee), a = u * u * u - 2.0 * u * u + u, b = 3.0 * u * u - 2.0 * u * u * u;
            return knee + (top - knee) * (s * a + b);
        }
        double fs = 48000.0, aKnob = 0.99, gain = 1.0, ceil = 1.0, room = 0.0, clip = 0.0, mixOn = 1.0;
        double level = 0.0, fast = 0.0, lastEnv = 0.0, gPrev = 1.0, low = 0.0, clipped = 0.0;
        int half = 72, look = 143, halfS = 36, lookS = 71;
        bool fresh = true;
        detail::SlidingMax peakMax, levelMax, heldMin, lastMax;
        std::array<detail::Average, 2> box, boxR, boxS;
        std::array<detail::Late<Quad>, 2> wait;
        std::array<detail::Late<float>, 2> dry, waitS, off;
        std::array<detail::Line<detail::Four::kPhase>, 2> upIn, tpIn;
        std::array<detail::Line<detail::Four::kTaps>, 2> downIn;
    };
}
