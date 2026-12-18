#include "bs_listen.h"
#include "bs_engine.h"
#include "bs_buses.h"

#include <algorithm>
#include <memory>
#include <vector>

namespace bs
{
    namespace
    {
        constexpr int kBlock = 512;
        constexpr double kSkipS = 0.5;          // the compressor's own settling, left out of the statistic

        //  run the engine over the capture; out = the rendered audio, gr = the
        //  compressor's gain reduction per sample (dB, <= 0), ds = the de-esser's
        void render (const Params& p, const float* L, const float* R, int n, double fs,
                     std::vector<float>& outL, std::vector<float>& outR, std::vector<float>* gr,
                     std::vector<float>* ds = nullptr)
        {
            auto e = std::make_unique<Engine>();
            e->prepare (fs, kBlock);
            outL.assign (L, L + n);
            outR.assign (R, R + n);
            if (gr != nullptr) gr->assign ((size_t) n, 0.0f);
            if (ds != nullptr) ds->assign ((size_t) n, 0.0f);
            for (int s = 0; s < n; s += kBlock)
            {
                const int m = std::min (kBlock, n - s);
                float* ch[2] = { outL.data() + s, outR.data() + s };
                e->setGrTrace (gr != nullptr ? gr->data() + s : nullptr);
                e->setDsTrace (ds != nullptr ? ds->data() + s : nullptr);
                e->process (p, ch, 2, m);
            }
        }

        double percentileGr (const std::vector<float>& gr, int skip)
        {
            std::vector<float> v;
            v.reserve (gr.size());
            for (size_t i = (size_t) skip; i < gr.size(); ++i) v.push_back (-gr[i]);
            if (v.empty()) return 0.0;
            const size_t k = (size_t) (0.95 * (double) (v.size() - 1));
            std::nth_element (v.begin(), v.begin() + (long) k, v.end());
            return v[k];
        }

        //  an RBJ band-pass (0 dB at its centre) for the sibilance search
        Sos bandPass (double f, double q, double fs)
        {
            const double w = 2.0 * kPi * f / fs, al = std::sin (w) / (2.0 * q), a0 = 1.0 + al;
            Sos s;
            s.b0 = al / a0; s.b1 = 0.0; s.b2 = -al / a0;
            s.a1 = -2.0 * std::cos (w) / a0; s.a2 = (1.0 - al) / a0;
            return s;
        }
    }

    double grStatistic (const Params& p, const float* L, const float* R, int n, double fs)
    {
        std::vector<float> oL, oR, gr;
        Params q = p;
        q.comp = 1; q.cmake = 0; q.cmix = 1; q.trans = 0; q.sat = 0; q.out = 0; q.ds = 0;
        render (q, L, R, n, fs, oL, oR, &gr);
        return percentileGr (gr, (int) (kSkipS * fs));
    }

    double renderLoudness (const Params& p, const float* L, const float* R, int n, double fs, double* heardSeconds)
    {
        std::vector<float> oL, oR;
        render (p, L, R, n, fs, oL, oR, nullptr);
        const int skip = (int) (kSkipS * fs);
        if (n <= skip) { if (heardSeconds) *heardSeconds = 0.0; return -200.0; }
        return integratedLoudness (oL.data() + skip, oR.data() + skip, n - skip, fs, heardSeconds);
    }

    // ---- sibilance ---------------------------------------------------------------
    Sibilance findSibilance (const float* L, const float* R, int n, double fs)
    {
        Sibilance sb;
        sb.frame = (int) std::lround (0.010 * fs);
        if (n < 20 * sb.frame) return sb;

        //  10 ms frames: the energy above 4 kHz against the whole
        std::vector<double> mono ((size_t) n), hi ((size_t) n);
        {
            const auto c = de::design (de::F_HP, 4000.0, fs, 0, 0.70710678);
            de::Biquad a, b;
            for (int i = 0; i < n; ++i)
            {
                mono[(size_t) i] = 0.5 * ((double) L[i] + (double) R[i]);
                hi[(size_t) i] = b.tick (c, a.tick (c, mono[(size_t) i]));
            }
        }
        const int nf = n / sb.frame;
        std::vector<double> eT ((size_t) nf), eH ((size_t) nf);
        double eMax = 0.0;
        for (int f = 0; f < nf; ++f)
        {
            double t = 0.0, h = 0.0;
            for (int i = f * sb.frame; i < (f + 1) * sb.frame; ++i) { t += mono[(size_t) i] * mono[(size_t) i]; h += hi[(size_t) i] * hi[(size_t) i]; }
            eT[(size_t) f] = t; eH[(size_t) f] = h; eMax = std::max (eMax, t);
        }
        //  sibilant: at least half the frame's energy lies above 4 kHz (a vowel
        //  has a few percent there), and the frame is not near silence
        for (int f = (int) (kSkipS * fs) / sb.frame; f < nf; ++f)
            if (eT[(size_t) f] > 1.0e-3 * eMax && eH[(size_t) f] > 0.5 * eT[(size_t) f]) sb.frames.push_back (f);
        if ((int) sb.frames.size() < 3) { sb.frames.clear(); return sb; }

        //  where their energy sits: third-octave bands 3.15 - 12.5 kHz, the
        //  energy-weighted centre on a log axis
        static const double fc[] = { 3150, 4000, 5000, 6300, 8000, 10000, 12500 };
        double sw = 0.0, sl = 0.0;
        for (double f0 : fc)
        {
            if (f0 > 0.45 * fs) continue;
            Sos bp = bandPass (f0, 4.3, fs);
            double e = 0.0;
            size_t k = 0;
            for (int i = 0; i < n; ++i)
            {
                const double v = bp.tick (mono[(size_t) i]);
                const int f = i / sb.frame;
                while (k < sb.frames.size() && sb.frames[k] < f) ++k;
                if (k < sb.frames.size() && sb.frames[k] == f) e += v * v;
            }
            sw += e; sl += e * std::log (f0);
        }
        if (sw <= 0.0) { sb.frames.clear(); return sb; }
        sb.hz = std::exp (sl / sw);
        return sb;
    }

    double dsStatistic (const Params& p, const Sibilance& sb, const float* L, const float* R, int n, double fs)
    {
        if (sb.frames.empty()) return 0.0;
        std::vector<float> oL, oR, ds;
        Params q = p; q.ds = 1; q.trans = 0; q.sat = 0;
        render (q, L, R, n, fs, oL, oR, nullptr, &ds);
        //  the median, over the sibilant frames, of each frame's mean cut
        std::vector<double> v;
        for (int f : sb.frames)
        {
            double a = 0.0;
            for (int i = f * sb.frame; i < (f + 1) * sb.frame && i < n; ++i) a -= ds[(size_t) i];
            v.push_back (a / sb.frame);
        }
        std::nth_element (v.begin(), v.begin() + (long) (v.size() / 2), v.end());
        return v[v.size() / 2];
    }

    ListenResult listen (const Params& start, const float* L, const float* R, int n, double fs, bool keepLevel, unsigned locks)
    {
        ListenResult r;
        r.p = start;
        r.seconds = n / fs;
        if (n < (int) (1.5 * fs)) return r;

        r.lufsRaw = integratedLoudness (L, R, n, fs);
        if (r.lufsRaw < -60.0) return r;            // nothing to measure
        r.ok = true;

        //  ---- 1. INPUT -----------------------------------------------------------
        const auto& sIn = specs()[indexOf ("in")];
        const double want = bus ((int) start.bus).listenLufs - r.lufsRaw;
        const double newIn = (locks & kLockInput) != 0 ? (double) start.in
                                                        : std::min ((double) sIn.hi, std::max ((double) sIn.lo, want));
        r.clamped = (locks & kLockInput) == 0 && std::fabs (newIn - want) > 0.05;
        r.inDelta = newIn - start.in;
        r.p.in = (float) newIn;

        //  ---- 2. THRESHOLD --------------------------------------------------------
        if (start.comp > 0.5f && (locks & kLockComp) == 0)
        {
            Params q = r.p;
            const double target = std::max (0.0f, start.cgr);
            if (target <= 0.01)
            {
                q.cthr = 0.0f;
            }
            else
            {
                //  the statistic falls as the threshold rises: bisect
                double lo = -60.0, hi = 0.0;
                for (int it = 0; it < 18; ++it)
                {
                    const double mid = 0.5 * (lo + hi);
                    q.cthr = (float) mid;
                    const double s = grStatistic (q, L, R, n, fs);
                    if (s > target) lo = mid; else hi = mid;
                }
                q.cthr = (float) (0.5 * (lo + hi));
            }
            r.threshold = q.cthr;
            r.grAchieved = grStatistic (q, L, R, n, fs);

            //  ---- 3. MAKEUP: compressor in = compressor out, in loudness --------------
            //  With a parallel MIX the makeup lifts only the compressed share, so
            //  one dB of makeup is less than one LU of loudness: iterate. Each
            //  step moves the loudness monotonically towards the target, so this
            //  converges in a few steps.
            Params a = q; a.cmake = 0; a.trans = 0; a.sat = 0; a.out = 0; a.ds = 0;
            Params b = a; b.comp = 0;
            const double lb = renderLoudness (b, L, R, n, fs);
            const auto& sMk = specs()[indexOf ("cmake")];
            double mk = 0.0;
            for (int it = 0; it < 8; ++it)
            {
                a.cmake = (float) mk;
                const double err = lb - renderLoudness (a, L, R, n, fs);
                if (std::fabs (err) < 0.05) break;
                mk = std::min ((double) sMk.hi, std::max ((double) sMk.lo, mk + err));
            }
            q.cmake = (float) mk;
            r.makeup = q.cmake;
            r.compSet = true;
            r.p.cthr = q.cthr;
            r.p.cmake = q.cmake;
        }

        //  ---- 4. DE-ESSER (a bus that has one, switched on) ---------------------------
        //  Find where this voice's esses sit, then the threshold at which the
        //  typical "s" is cut by the preset's target - against the engine
        //  itself, after the compressor it follows. No sibilance heard: nothing moves.
        if (start.ds > 0.5f && bus ((int) start.bus).hasDeesser && (locks & kLockDs) == 0)
        {
            const auto sb = findSibilance (L, R, n, fs);
            if (! sb.frames.empty())
            {
                const auto& sF = specs()[indexOf ("dsf")];
                Params q = r.p;
                //  the search reports the CENTRE of the esses; the detector opens a
                //  little under the FREQUENCY knob, so the knob goes under the centre
                q.dsf = (float) std::min ((double) sF.hi, std::max ((double) sF.lo, sb.hz / 1.3));
                const double target = std::min (std::max (0.0f, start.dsgr), std::max (0.0f, start.dsrng));
                if (target > 0.01)
                {
                    double lo = -40.0, hi = 0.0;
                    for (int it = 0; it < 14; ++it)
                    {
                        const double mid = 0.5 * (lo + hi);
                        q.dsthr = (float) mid;
                        if (dsStatistic (q, sb, L, R, n, fs) > target) lo = mid; else hi = mid;
                    }
                    q.dsthr = (float) (0.5 * (lo + hi));
                }
                r.dsSet = true;
                r.dsHz = sb.hz;
                r.dsThreshold = q.dsthr;
                r.dsAchieved = dsStatistic (q, sb, L, R, n, fs);
                r.p.dsf = q.dsf;
                r.p.dsthr = q.dsthr;
            }
        }

        //  ---- 5. KEEP BUS LEVEL ------------------------------------------------------
        if (keepLevel && (locks & kLockOut) == 0 && std::fabs (r.inDelta) >= 0.05)
        {
            const auto& so = specs()[indexOf ("out")];
            const double newOut = std::min ((double) so.hi, std::max ((double) so.lo, (double) start.out - r.inDelta));
            r.outDelta = newOut - start.out;
            r.p.out = (float) newOut;
        }
        return r;
    }
}
