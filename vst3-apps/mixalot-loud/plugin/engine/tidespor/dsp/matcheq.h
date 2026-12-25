// COPIED from Spor by its tools/sync-loud.mjs: change it there, not here.
#pragma once

// Spor stock effect: Match EQ (owner, input log entries 787 and 792; like Ozone's Match EQ).
//
// Three parts:
//  - `SpectrumLearner` listens to a stretch of sound and averages its spectrum. Used twice: on the reference (what
//    the sound should be like) and on the source (what comes into the effect). Quiet frames are left out, so a quiet
//    intro, a pause or a fade does not pull the average towards its own colour: first everything under -70 dBFS,
//    then everything more than 15 dB under the average of what is left (the two gates of loudness metering,
//    ITU-R BS.1770, with a wider relative gate because music has quiet passages that still belong to it).
//    The result (`MatchSpectrum`) is power per hertz on a fixed grid of 24 points per octave from 20 Hz to 20 kHz,
//    the same whatever the sample rate, so it can be saved with the song and used at another rate. It is
//    loudness-matched: shifted so that its K-weighted loudness (BS.1770) is 0 dB, so a reference and a source of
//    different loudness compare on their colour only.
//  - `matchCurve` turns two spectra into an EQ curve on the same grid: both are smoothed (`smoothing`, in octaves:
//    how finely the curve may follow), the difference is taken, shifted so that the source keeps its loudness,
//    limited to the boost and the cut allowed (with a soft 2 dB knee that never goes past the limit) and scaled by
//    the amount, in dB: amount 0.5 is exactly half the curve.
//  - `makeMatchKernel` makes a filter of the curve, and `MatchEq` plays the sound through it with the zero-latency
//    convolver (convolver.h). Minimum phase (no latency, for tracks; 0.34 s long) or linear phase (for the master:
//    no phase change at all, late by half its length, 4096 samples = 85 ms at 48 kHz; 0.17 s long). A new curve fades
//    in over 4096 samples (the convolver's crossfade). Amount 0, a flat curve or the effect switched off pass the
//    sound through untouched, bit for bit (in linear phase: delayed by the latency, bit for bit).
//
// The curve is drawn and designed between 20 Hz and 20 kHz. Below 20 Hz it fades to 0 dB at 10 Hz, above 20.5 kHz
// to 0 dB at 24 kHz: nothing is boosted that no one hears.
//
// Threads: learning (`add`) and processing take no memory and may run on the audio thread; `result`, `matchCurve`
// and `makeMatchKernel` take memory and do not. A learner's frame is a transform of 8192 points (at 48 kHz) every
// 4096 samples, about 0.1 ms of work at once: the engine may prefer to feed it from another thread.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <memory>
#include <vector>
#include "common.h"
#include "convolver.h"
#include "fft.h"

namespace tidespor::dsp
{
    constexpr int kMatchPerOctave = 24;
    constexpr int kMatchPoints = 241;                     // 20 Hz .. 20480 Hz
    inline double matchHz (int i) { return 20.0 * std::pow (2.0, double (i) / kMatchPerOctave); }

    /** A learned spectrum: power per hertz in dB at the grid's points (`matchHz`), loudness-matched. */
    struct MatchSpectrum
    {
        std::vector<float> db;          // kMatchPoints values; empty: nothing learned
        double seconds = 0.0;           // how much sound the average is made of (after the gates)
        double heard = 0.0;             // how much sound was offered
        double loudness = -200.0;       // the K-weighted level of what was averaged, dB (for showing only)
        bool valid() const { return int (db.size()) == kMatchPoints && seconds > 0.0; }
    };

    struct MatchSettings
    {
        double amount = 1.0;            // 0 .. 1: how much of the curve, in dB
        double smoothing = 1.0 / 3.0;   // octaves: 1/24 follows finely .. 1 only the broad tilt
        double maxBoost = 12.0;         // dB, 0 .. 24
        double maxCut = 12.0;           // dB, 0 .. 24
    };

    namespace detail
    {
        //  BS.1770's K weighting (its two sections at 48 kHz), as a power gain at f
        inline double kWeightPower (double f)
        {
            auto mag2 = [] (const double* b, const double* a, double w)
            {
                const double c1 = std::cos (w), s1 = std::sin (w), c2 = std::cos (2 * w), s2 = std::sin (2 * w);
                const double nr = b[0] + b[1] * c1 + b[2] * c2, ni = -(b[1] * s1 + b[2] * s2);
                const double dr = a[0] + a[1] * c1 + a[2] * c2, di = -(a[1] * s1 + a[2] * s2);
                return (nr * nr + ni * ni) / (dr * dr + di * di);
            };
            static const double b1[3] = { 1.53512485958697, -2.69169618940638, 1.19839281085285 }, a1[3] = { 1.0, -1.69065929318241, 0.73248077421585 };
            static const double b2[3] = { 1.0, -2.0, 1.0 }, a2[3] = { 1.0, -1.99004745483398, 0.99007225036621 };
            const double w = 6.283185307179586 * std::min (f, 23999.0) / 48000.0;
            return mag2 (b1, a1, w) * mag2 (b2, a2, w);
        }
        //  the width in hertz each grid point stands for
        inline double matchBandHz (int i) { return matchHz (i) * (std::pow (2.0, 0.5 / kMatchPerOctave) - std::pow (2.0, -0.5 / kMatchPerOctave)); }
        //  K-weighted loudness of a power density on the grid (linear), in dB
        inline double gridLoudnessDb (const double* p)
        {
            double s = 0.0;
            for (int i = 0; i < kMatchPoints; ++i) s += p[i] * matchBandHz (i) * kWeightPower (matchHz (i));
            return 10.0 * std::log10 (std::max (1e-30, s));
        }
        //  Gaussian smoothing along the grid (log frequency); `octaves` is the full width at half height.
        //  The weights are renormalised at the ends of the grid.
        inline std::vector<double> smoothGrid (const std::vector<double>& v, double octaves)
        {
            const int n = int (v.size());
            const double sigma = std::max (1e-6, octaves) * kMatchPerOctave / 2.3548200450309493;
            if (sigma < 0.05) return v;
            const int reach = int (std::ceil (4.0 * sigma));
            std::vector<double> w (size_t (2 * reach + 1)), out (static_cast<size_t> (n));
            for (int k = -reach; k <= reach; ++k) w[size_t (k + reach)] = std::exp (-0.5 * (k / sigma) * (k / sigma));
            for (int i = 0; i < n; ++i)
            {
                double s = 0.0, ws = 0.0;
                for (int k = std::max (-reach, -i); k <= std::min (reach, n - 1 - i); ++k) { const double ww = w[size_t (k + reach)]; s += ww * v[size_t (i + k)]; ws += ww; }
                out[size_t (i)] = s / ws;
            }
            return out;
        }
        //  never past the limit, and no corner: straight up to 2 dB short of it, then a quadratic bend onto it
        inline double softLimit (double x, double limit)
        {
            if (limit <= 0.0) return 0.0;
            const double k = std::min (2.0, 0.5 * limit);
            if (x <= limit - k) return x;
            if (x >= limit + k) return limit;
            const double u = x - (limit - k);
            return x - u * u / (4.0 * k);
        }
    }

    /** Listens and averages. prepare() takes memory; add() takes none. */
    class SpectrumLearner
    {
    public:
        static constexpr double kAbsoluteGateDb = -70.0, kRelativeGateDb = -15.0;
        static constexpr int kBuckets = 80;             // frames sorted by level, 1 dB each, from -70 dBFS up

        void prepare (double sampleRate)
        {
            rate = sampleRate;
            size = rate <= 50000.0 ? 8192 : (rate <= 100000.0 ? 16384 : 32768);
            hop = size / 2;
            fft = std::make_unique<Fft> (size);
            win.resize (size_t (size));
            double w2 = 0.0;
            for (int i = 0; i < size; ++i) { win[size_t (i)] = float (0.5 - 0.5 * std::cos (6.283185307179586 * i / size)); w2 += double (win[size_t (i)]) * win[size_t (i)]; }
            scale = 2.0 / (rate * w2);                  // one-sided power per hertz
            for (auto& b : buf) b.assign (size_t (size), 0.0f);
            re.assign (size_t (size), 0.0f); im.assign (size_t (size), 0.0f);
            bins.assign (size_t (size / 2 + 1), 0.0);
            frame.assign (size_t (kMatchPoints), 0.0);
            //  which bins make each grid point: the mean of the bins within its band, or, where the band holds fewer
            //  than two, the bins on either side of its frequency, interpolated
            const double df = rate / size;
            map.resize (static_cast<size_t> (kMatchPoints));
            for (int i = 0; i < kMatchPoints; ++i)
            {
                Map& m = map[size_t (i)];
                const double f = matchHz (i), lo = f * std::pow (2.0, -0.5 / kMatchPerOctave), hi = f * std::pow (2.0, 0.5 / kMatchPerOctave);
                const int b0 = int (std::ceil (lo / df)), b1 = std::min (size / 2, int (std::ceil (hi / df)) - 1);
                if (b1 - b0 + 1 >= 2) { m.from = b0; m.to = b1; m.frac = -1.0; }
                else { const double x = std::min (f / df, double (size / 2 - 1)); m.from = int (x); m.to = m.from + 1; m.frac = x - m.from; }
            }
            acc.assign (size_t (kBuckets) * kMatchPoints, 0.0);
            reset();
        }

        /** Forgets everything learned. */
        void reset()
        {
            std::fill (acc.begin(), acc.end(), 0.0);
            count.fill (0); level.fill (0.0);
            fill = 0; offered = 0;
            for (auto& b : buf) std::fill (b.begin(), b.end(), 0.0f);
        }

        /** Listens to n more samples. `r` may be null (mono). */
        void add (const float* l, const float* r, int n)
        {
            if (! fft) return;
            offered += n;
            int done = 0;
            while (done < n)
            {
                const int m = std::min (n - done, size - fill);
                std::copy (l + done, l + done + m, buf[0].begin() + fill);
                if (r) std::copy (r + done, r + done + m, buf[1].begin() + fill);
                else std::copy (l + done, l + done + m, buf[1].begin() + fill);
                fill += m; done += m;
                if (fill == size)
                {
                    analyse (r != nullptr);
                    for (auto& b : buf) std::copy (b.begin() + hop, b.end(), b.begin());
                    fill = size - hop;
                }
            }
        }

        double secondsHeard() const { return rate > 0 ? double (offered) / rate : 0.0; }

        /** The average so far, gated and loudness-matched. Takes memory: not for the audio thread. */
        MatchSpectrum result() const
        {
            MatchSpectrum s;
            s.heard = secondsHeard();
            long frames = 0;
            double power = 0.0;
            for (int k = 0; k < kBuckets; ++k) { frames += count[size_t (k)]; power += level[size_t (k)]; }
            if (frames == 0) return s;
            const double gate = 10.0 * std::log10 (power / double (frames)) + kRelativeGateDb;
            std::vector<double> p (size_t (kMatchPoints), 0.0);
            long used = 0;
            for (int k = 0; k < kBuckets; ++k)
            {
                if (count[size_t (k)] == 0 || kAbsoluteGateDb + k + 0.5 < gate) continue;
                used += count[size_t (k)];
                for (int i = 0; i < kMatchPoints; ++i) p[size_t (i)] += acc[size_t (k) * kMatchPoints + size_t (i)];
            }
            if (used == 0) return s;
            for (auto& v : p) v = std::max (1e-30, v / double (used));
            s.loudness = detail::gridLoudnessDb (p.data());
            s.db.resize (static_cast<size_t> (kMatchPoints));
            for (int i = 0; i < kMatchPoints; ++i) s.db[size_t (i)] = float (10.0 * std::log10 (p[size_t (i)]) - s.loudness);
            s.seconds = double (used) * hop / rate;
            return s;
        }

    private:
        struct Map { int from = 0, to = 0; double frac = -1.0; };
        double rate = 0.0, scale = 1.0;
        int size = 0, hop = 0, fill = 0;
        long long offered = 0;
        std::unique_ptr<Fft> fft;
        std::vector<float> win, re, im;
        std::array<std::vector<float>, 2> buf;
        std::vector<double> bins, frame, acc;
        std::vector<Map> map;
        std::array<long, kBuckets> count {};
        std::array<double, kBuckets> level {};

        void analyse (bool stereo)
        {
            const int numCh = stereo ? 2 : 1;
            double ms = 0.0;
            for (int c = 0; c < numCh; ++c) for (float x : buf[size_t (c)]) ms += double (x) * x;
            ms /= double (size) * numCh;
            const double db = 10.0 * std::log10 (ms + 1e-30);
            if (db < kAbsoluteGateDb) return;
            const int k = std::min (kBuckets - 1, int (std::floor (db - kAbsoluteGateDb)));
            std::fill (bins.begin(), bins.end(), 0.0);
            for (int c = 0; c < numCh; ++c)
            {
                const std::vector<float>& b = buf[size_t (c)];
                for (int i = 0; i < size; ++i) { re[size_t (i)] = b[size_t (i)] * win[size_t (i)]; im[size_t (i)] = 0.0f; }
                fft->forward (re.data(), im.data());
                for (int i = 0; i <= size / 2; ++i) bins[size_t (i)] += (double (re[size_t (i)]) * re[size_t (i)] + double (im[size_t (i)]) * im[size_t (i)]) * scale / numCh;
            }
            double* a = acc.data() + size_t (k) * kMatchPoints;
            for (int i = 0; i < kMatchPoints; ++i)
            {
                const Map& m = map[size_t (i)];
                double v;
                if (m.frac < 0.0) { v = 0.0; for (int b = m.from; b <= m.to; ++b) v += bins[size_t (b)]; v /= double (m.to - m.from + 1); }
                else v = bins[size_t (m.from)] + (bins[size_t (m.to)] - bins[size_t (m.from)]) * m.frac;
                a[i] += v;
            }
            ++count[size_t (k)];
            level[size_t (k)] += ms;
        }
    };

    /** A learned spectrum smoothed for drawing (dB on the grid); empty if nothing was learned. */
    inline std::vector<float> smoothSpectrum (const MatchSpectrum& s, double octaves)
    {
        if (! s.valid()) return {};
        std::vector<double> p (static_cast<size_t> (kMatchPoints));
        for (int i = 0; i < kMatchPoints; ++i) p[size_t (i)] = std::pow (10.0, s.db[size_t (i)] / 10.0);
        p = detail::smoothGrid (p, octaves);
        std::vector<float> out (static_cast<size_t> (kMatchPoints));
        for (int i = 0; i < kMatchPoints; ++i) out[size_t (i)] = float (10.0 * std::log10 (std::max (1e-30, p[size_t (i)])));
        return out;
    }

    /** The EQ curve (dB at the grid's points) that makes the source sound like the reference. All zeros if either
        is missing. */
    inline std::vector<float> matchCurve (const MatchSpectrum& ref, const MatchSpectrum& src, const MatchSettings& set)
    {
        std::vector<float> out (size_t (kMatchPoints), 0.0f);
        if (! ref.valid() || ! src.valid()) return out;
        const double amount = clamp01 (set.amount);
        if (amount <= 0.0) return out;
        const auto r = smoothSpectrum (ref, set.smoothing), s = smoothSpectrum (src, set.smoothing);
        std::vector<double> d (static_cast<size_t> (kMatchPoints));
        for (int i = 0; i < kMatchPoints; ++i) d[size_t (i)] = double (r[size_t (i)]) - s[size_t (i)];
        //  The source keeps its loudness through the limited curve: the whole difference is moved up or down until
        //  it does (the loudness only grows as it moves up, so halving the step finds it). If the limits make it
        //  impossible, it goes as far as it can.
        const double boost = std::clamp (set.maxBoost, 0.0, 48.0), cut = std::clamp (set.maxCut, 0.0, 48.0);
        std::vector<double> w (static_cast<size_t> (kMatchPoints));
        double before = 0.0;
        for (int i = 0; i < kMatchPoints; ++i)
        {
            w[size_t (i)] = std::pow (10.0, src.db[size_t (i)] / 10.0) * detail::matchBandHz (i) * detail::kWeightPower (matchHz (i));
            before += w[size_t (i)];
        }
        auto limited = [&] (double v) { return v >= 0.0 ? detail::softLimit (v, boost) : -detail::softLimit (-v, cut); };
        auto louder = [&] (double shift)
        {
            double after = 0.0;
            for (int i = 0; i < kMatchPoints; ++i) after += w[size_t (i)] * std::pow (10.0, limited (d[size_t (i)] + shift) / 10.0);
            return after > before;
        };
        double lo = -100.0, hi = 100.0;
        for (int it = 0; it < 50; ++it) { const double mid = 0.5 * (lo + hi); (louder (mid) ? hi : lo) = mid; }
        const double shift = 0.5 * (lo + hi);
        for (int i = 0; i < kMatchPoints; ++i) out[size_t (i)] = float (limited (d[size_t (i)] + shift) * amount);
        return out;
    }

    /** The curve at any frequency: between the grid's points straight in log frequency, faded to 0 dB below 20 Hz
        (gone at 10 Hz) and above 20.5 kHz (gone at 24 kHz). */
    inline double matchCurveAt (const std::vector<float>& curve, double f)
    {
        if (int (curve.size()) != kMatchPoints || f <= 10.0 || f >= 24000.0) return 0.0;
        const double x = std::log2 (f / 20.0) * kMatchPerOctave;
        double v;
        if (x <= 0.0) v = curve[0] * scurve (std::log2 (f / 10.0));
        else if (x >= kMatchPoints - 1)
        {
            const double top = matchHz (kMatchPoints - 1);
            v = curve[size_t (kMatchPoints - 1)] * (1.0 - scurve (std::log2 (f / top) / std::log2 (24000.0 / top)));
        }
        else { const int i = int (x); const double t = x - i; v = curve[size_t (i)] + (curve[size_t (i + 1)] - curve[size_t (i)]) * t; }
        return v;
    }

    /** The filter's length in samples. */
    inline int matchKernelLength (double fs, bool linear)
    {
        const double want = fs * (linear ? 0.17 : 0.34);
        int n = 1;
        while (n < want) n <<= 1;
        return n;
    }
    /** How late the effect is: half the filter in linear phase, nothing in minimum phase. */
    inline int matchLatency (double fs, bool linear) { return linear ? matchKernelLength (fs, true) / 2 : 0; }

    /** The filter's taps for a curve. Takes memory and time (a few transforms of 4 times its length): not for the
        audio thread. */
    inline std::vector<float> matchTaps (const std::vector<float>& curveDb, double fs, bool linear)
    {
        const int L = matchKernelLength (fs, linear), M = 4 * L;
        const Fft f (M);
        std::vector<float> re (size_t (M), 0.0f), im (size_t (M), 0.0f), h (size_t (L), 0.0f);
        const double toLn = std::log (10.0) / 20.0;
        for (int k = 0; k <= M / 2; ++k)
        {
            const double db = matchCurveAt (curveDb, double (k) * fs / M);
            re[size_t (k)] = float (linear ? std::exp (db * toLn) : db * toLn);
            if (k > 0 && k < M / 2) re[size_t (M - k)] = re[size_t (k)];
        }
        //  a taper over the last quarter at each end the filter is cut at
        auto taper = [&] (int fromEdge, int span) { return 0.5 - 0.5 * std::cos (3.141592653589793 * std::clamp (double (fromEdge) / span, 0.0, 1.0)); };
        if (linear)
        {
            //  the curve as it is, no phase: the response is symmetric about 0; moved to the middle
            f.inverse (re.data(), im.data());
            for (int n = 0; n < L; ++n)
            {
                const int d = n - L / 2;
                const int edge = L / 2 - std::abs (d);
                h[size_t (n)] = float (re[size_t ((d + M) % M)] * taper (edge, L / 4));
            }
        }
        else
        {
            //  minimum phase from the cepstrum: the log of the curve back to the time axis, folded onto the positive
            //  side, forward again, out of the log
            f.inverse (re.data(), im.data());
            for (int n = 1; n < M / 2; ++n) re[size_t (n)] *= 2.0f;
            for (int n = M / 2 + 1; n < M; ++n) re[size_t (n)] = 0.0f;
            std::fill (im.begin(), im.end(), 0.0f);
            f.forward (re.data(), im.data());
            for (int k = 0; k < M; ++k)
            {
                const double m = std::exp (double (re[size_t (k)]));
                const double a = im[size_t (k)];
                re[size_t (k)] = float (m * std::cos (a));
                im[size_t (k)] = float (m * std::sin (a));
            }
            f.inverse (re.data(), im.data());
            for (int n = 0; n < L; ++n) h[size_t (n)] = float (re[size_t (n)] * taper (L - n, L / 4));
        }
        return h;
    }

    struct MatchKernel
    {
        std::shared_ptr<const ConvKernel> kernel;       // null: the curve is flat, the sound passes untouched
        bool linear = false;
    };

    /** The filter for a curve, ready for MatchEq::setKernel. Not for the audio thread. */
    inline MatchKernel makeMatchKernel (const std::vector<float>& curveDb, double fs, bool linear)
    {
        MatchKernel k;
        k.linear = linear;
        bool flat = true;
        for (float v : curveDb) flat = flat && std::fabs (v) < 1e-4f;
        if (flat) return k;
        const auto h = matchTaps (curveDb, fs, linear);
        k.kernel = makeKernel (h.data(), nullptr, int (h.size()));
        return k;
    }

    struct MatchParams
    {
        bool on = true;
    };

    /** Plays the sound through the curve. prepare() takes memory; nothing else does. */
    class MatchEq
    {
    public:
        static constexpr int kChunk = 256;
        using Kernel = std::shared_ptr<const ConvKernel>;

        void prepare (double sampleRate)
        {
            rate = sampleRate;
            lenMin = matchKernelLength (rate, false); lenLin = matchKernelLength (rate, true); latLin = lenLin / 2;
            conv.prepare (std::max (lenMin, lenLin));
            const float one = 1.0f;
            identMin = makeKernel (&one, nullptr, 1);
            std::vector<float> d (size_t (latLin + 1), 0.0f);
            d[size_t (latLin)] = 1.0f;
            identLin = makeKernel (d.data(), nullptr, latLin + 1);
            int r = 1;
            while (r < latLin + kChunk + 1) r <<= 1;
            for (auto& b : ring) b.assign (size_t (r), 0.0f);
            for (auto& b : in) b.fill (0.0f);
            want = identMin; linear = false;
            pendingMode.reset(); modeLinear = false; haveMode = false;
            for (auto& k : retired) k.reset();
            reset();
        }

        /** Forgets the sound inside (on a jump in the song). The curve stays. */
        void reset()
        {
            for (auto& b : ring) std::fill (b.begin(), b.end(), 0.0f);
            ringPos = 0;
            running = false; fed = 0; gain = 0.0; dip = 1.0; swapping = false;
            conv.reset();
        }

        /** Hands over a filter made by makeMatchKernel. Call from the audio thread: it takes no memory. A curve in the
            same phase fades in over 4096 samples; a change between minimum and linear phase (which changes the
            latency) dips the sound out for about a quarter of a second while it swaps. */
        void setKernel (const MatchKernel& k)
        {
            Kernel kk = k.kernel ? k.kernel : (k.linear ? identLin : identMin);
            if (k.linear != linear || swapping)
            {
                retire (pendingMode);
                pendingMode = std::move (kk); modeLinear = k.linear; haveMode = true;
                return;
            }
            if (haveMode) { retire (pendingMode); haveMode = false; }     // a swap asked for and taken back
            retire (want);
            want = kk;
            if (running) conv.setKernel (want);
        }

        /** How late the output is now (linear phase: half the filter; minimum phase: 0). */
        int latency() const { return linear ? latLin : 0; }
        bool linearPhase() const { return linear; }
        /** True while the sound passes untouched (off, or a flat curve, and nothing fading). */
        bool untouched() const { return gain == 0.0 || exact(); }

        /** A filter no longer used, or null: let it go somewhere other than the audio thread. */
        Kernel takeRetired()
        {
            for (auto& r : retired) if (r) return std::move (r);
            return conv.takeRetired();
        }

        void process (const MatchParams& p, float* const* io, int numCh, int n)
        {
            numCh = std::clamp (numCh, 1, 2);
            const double step = 1.0 / (0.02 * rate);
            int done = 0;
            while (done < n)
            {
                const int m = std::min (kChunk, n - done);
                //  a pending swap between minimum and linear phase: under a dip
                if (haveMode && dip == 0.0 && ! swapping)
                {
                    retire (want);
                    want = std::move (pendingMode); linear = modeLinear; haveMode = false;
                    if (running) { conv.setKernel (want); swapping = true; }
                }
                if (swapping && ! conv.changing()) swapping = false;
                //  start: from silence inside, with the filter in at once; it is heard once it has been filled
                if (p.on && ! running) { conv.reset(); conv.setKernel (want, true); running = true; fed = 0; need = int (want->frames); }
                for (int c = 0; c < numCh; ++c) std::copy (io[c] + done, io[c] + done + m, in[size_t (c)].begin());
                if (numCh == 1) std::copy (in[0].begin(), in[0].begin() + m, in[1].begin());
                //  the dry sound, as late as the filter makes the wet
                const int D = latency(), mask = int (ring[0].size()) - 1;
                for (int c = 0; c < 2; ++c)
                    for (int i = 0; i < m; ++i)
                    {
                        ring[size_t (c)][size_t ((ringPos + i) & mask)] = in[size_t (c)][size_t (i)];
                        dry[size_t (c)][size_t (i)] = ring[size_t (c)][size_t ((ringPos + i - D) & mask)];
                    }
                ringPos = (ringPos + m) & mask;
                if (running) { conv.process (in[0].data(), in[1].data(), wet[0].data(), wet[1].data(), m); fed = std::min (need, fed + m); }
                const bool same = ! running || exact();
                const double target = p.on && running && fed >= need ? 1.0 : 0.0;
                const double dipTarget = haveMode || swapping ? 0.0 : 1.0;
                for (int i = 0; i < m; ++i)
                {
                    walk (gain, target, step);
                    walk (dip, dipTarget, step);
                    const float g = float (scurve (gain)), dd = float (scurve (dip));
                    for (int c = 0; c < numCh; ++c)
                    {
                        const float x = dry[size_t (c)][size_t (i)];
                        float y = same || g == 0.0f ? x : x + (wet[size_t (c)][size_t (i)] - x) * g;
                        if (dd != 1.0f) y *= dd;
                        io[c][done + i] = y;
                    }
                }
                if (running && ! p.on && gain == 0.0) running = false;       // switched off and faded out: stop working
                done += m;
            }
        }

    private:
        double rate = 48000.0;
        int lenMin = 0, lenLin = 0, latLin = 0;
        Convolver conv;
        Kernel identMin, identLin, want, pendingMode;
        bool linear = false, modeLinear = false, haveMode = false, swapping = false, running = false;
        int fed = 0, need = 0, ringPos = 0;
        double gain = 0.0, dip = 1.0;
        std::array<std::vector<float>, 2> ring;
        std::array<std::array<float, kChunk>, 2> in {}, dry {}, wet {};
        std::array<Kernel, 8> retired;

        bool exact() const
        {
            const ConvKernel* k = conv.kernel();
            return ! conv.changing() && (k == identMin.get() || k == identLin.get());
        }
        void retire (Kernel& k)
        {
            if (! k) return;
            if (k == identMin || k == identLin) { k.reset(); return; }     // held here anyway
            for (auto& r : retired) if (! r) { r = std::move (k); return; }
            k.reset();
        }
    };
}
