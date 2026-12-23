#include "bs_engine.h"
#include "bs_buses.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <mutex>

namespace bs
{
    namespace
    {
        constexpr int kSub = 16;                       // control sub-block
        inline double dbToLin (double db) { return std::pow (10.0, db / 20.0); }
        inline double clamp01 (double v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }
        inline double scurve (double x) { return x * x * (3.0 - 2.0 * x); }
        constexpr double kButterA = 0.54119610014619698;
        constexpr double kButterB = 1.30656296487637652;
        constexpr double kRoot2   = 0.70710678118654752;
        constexpr double kHoldMaxMs = 40.0;            // one period of a 25 Hz note
        constexpr double kSplitHz = 200.0;             // BASS: saturation above this, clean below
        constexpr double kMaxBias = 1.0;               // CHARACTER 1 = this much bias
        //  The asymmetric curve leaves a mean that FOLLOWS THE HITS (2-8 Hz on
        //  a drum bus): a 1 Hz blocker passed it, and at CHARACTER 1 a tenth of
        //  the output energy sat below 15 Hz, unheard but eating headroom. A
        //  2nd-order high-pass at 10 Hz takes it, as a stage's coupling
        //  capacitor would; it costs 0.02 dB at 45 Hz.
        constexpr double kDcHz    = 10.0;
        inline double onePole (double tauS, double fs) { return 1.0 - std::exp (-1.0 / std::max (1e-9, tauS * fs)); }

        //  the references the level-match table is measured on: four kits that
        //  differ in tempo, balance and crest (a static trim cannot fit every
        //  kit; averaged over these it fits none badly), each at the drum
        //  bus's working level, -18 LUFS
        struct Kit { double bpm, kick, snare, hats, hatDiv; unsigned seed; };
        constexpr Kit kKits[] = {
            { 100.0, 0.60, 0.30, 0.10, 2.0, 12345u },     // rock, eighth hats
            { 140.0, 0.45, 0.40, 0.22, 4.0, 777u },       // busy, sixteenths
            {  80.0, 0.70, 0.25, 0.05, 2.0, 4242u },      // sparse, kick-heavy
            { 170.0, 0.50, 0.35, 0.18, 2.0, 99u },        // fast, bright
        };
        constexpr int kNumKits = (int) (sizeof (kKits) / sizeof (kKits[0]));

        std::vector<double> trimReference (double fs, const Kit& kit)
        {
            const int beat = (int) (60.0 / kit.bpm * fs);
            const int n = 8 * beat;
            std::vector<double> x ((size_t) n, 0.0);
            unsigned s = kit.seed;
            auto rnd = [&s] { s = s * 1664525u + 1013904223u; return ((s >> 8) & 0xFFFF) / 32768.0 - 1.0; };
            for (int b = 0; b < 8; ++b)
            {
                const int t0 = b * beat;
                double ph = 0.0, hp = 0.0, prev = 0.0;
                const int hatLen = (int) (beat / kit.hatDiv);
                for (int i = 0; t0 + i < n && i < beat; ++i)
                {
                    const double t = i / fs;
                    double v = 0.0;
                    if (b % 2 == 0)
                    {
                        ph += 2.0 * kPi * (45.0 + 80.0 * std::exp (-t / 0.04)) / fs;
                        v += kit.kick * std::exp (-t / 0.22) * std::sin (ph);
                    }
                    else
                    {
                        ph += 2.0 * kPi * 210.0 / fs;
                        v += 0.8 * kit.snare * std::exp (-t / 0.05) * std::sin (ph) + kit.snare * std::exp (-t / 0.11) * rnd();
                    }
                    const int th = i % hatLen;
                    const double w = rnd();
                    hp = 0.7 * (hp + w - prev); prev = w;
                    v += kit.hats * std::exp (-(th / fs) / 0.03) * hp;
                    x[(size_t) (t0 + i)] = v;
                }
            }
            Sos a, b; kWeighting (fs, a, b);
            double e = 0.0;
            for (double v : x) { const double k = b.tick (a.tick (v)); e += k * k; }
            const double g = std::pow (10.0, (-18.0 - lufsOf (e / n)) / 20.0);
            for (double& v : x) v *= g;
            return x;
        }

        //  the level-match table for one sample rate: for each DRIVE and
        //  CHARACTER the gain that gives the reference the same K-weighted
        //  energy (i.e. the same loudness) out as in. Measured once per rate.
        //  the BASS bus's references: four bass lines that differ in register,
        //  attack and brightness (fingers, a pick, a synth bass, a low 5-string
        //  line), at the bus's working level, -18 LUFS
        struct Line { double brightness, decayS, pluck; int lowest; unsigned seed; };
        constexpr Line kLines[] = {
            { 0.25, 0.9, 0.3, 28, 5u },      // fingers, E1 and up
            { 0.60, 0.6, 1.0, 28, 17u },     // a pick
            { 0.80, 2.0, 0.1, 24, 23u },     // a synth bass, sawtooth, C1 and up
            { 0.35, 1.2, 0.5, 23, 41u },     // a 5-string line down to B0
        };
        constexpr int kNumLines = (int) (sizeof (kLines) / sizeof (kLines[0]));

        std::vector<double> bassReference (double fs, const Line& ln)
        {
            const int beat = (int) (0.4 * fs);
            const int steps[8] = { 0, 0, 7, 5, 0, 3, 5, 10 };
            const int n = 8 * beat;
            std::vector<double> x ((size_t) n, 0.0);
            unsigned s = ln.seed;
            auto rnd = [&s] { s = s * 1664525u + 1013904223u; return ((s >> 8) & 0xFFFF) / 32768.0 - 1.0; };
            for (int b = 0; b < 8; ++b)
            {
                const double f0 = 440.0 * std::pow (2.0, (ln.lowest + steps[b] - 69) / 12.0);
                double ph = 0.0;
                for (int i = 0; i < beat; ++i)
                {
                    const double t = i / fs;
                    ph += f0 / fs; if (ph >= 1.0) ph -= 1.0;
                    //  harmonics up to 4 kHz, rolling off by BRIGHTNESS; the
                    //  pluck adds a short bright click
                    double v = 0.0;
                    for (int k = 1; k * f0 < 4000.0; ++k)
                        v += std::sin (2.0 * kPi * k * ph) * std::pow ((double) k, -2.0 + 1.2 * ln.brightness);
                    const double env = std::exp (-t / ln.decayS) * std::min (1.0, t / 0.002);
                    x[(size_t) (b * beat + i)] = env * v + ln.pluck * 0.15 * std::exp (-t / 0.004) * rnd();
                }
            }
            Sos a, bq; kWeighting (fs, a, bq);
            double e = 0.0;
            for (double v : x) { const double k = bq.tick (a.tick (v)); e += k * k; }
            const double g = std::pow (10.0, (-18.0 - lufsOf (e / n)) / 20.0);
            for (double& v : x) v *= g;
            return x;
        }

        //  a held chord, the opposite of a kit (dense, no hits): with the kits it gives
        //  the NEUTRAL bus's table, which may be anything and so sits in the middle.
        //  0.6 s is enough of a sound that does not change
        std::vector<double> chordReference (double fs)
        {
            std::vector<double> c ((size_t) (0.6 * fs), 0.0);
            for (double f0 : { 82.41, 164.81, 207.65, 246.94 })
                for (int k = 1; k <= 24; ++k)
                    for (size_t i = 0; i < c.size(); ++i) c[i] += std::sin (2.0 * kPi * k * f0 * (double) i / fs + 1.7 * k * k) / std::pow ((double) k, 0.8);
            Sos a, b; kWeighting (fs, a, b);
            double e = 0.0;
            for (double v : c) { const double k = b.tick (a.tick (v)); e += k * k; }
            const double g = std::pow (10.0, (-18.0 - lufsOf (e / (double) c.size())) / 20.0);
            for (double& v : c) v *= g;
            return c;
        }

        //  family 0: drum kits; 1: bass lines; 2: a held chord
        struct TrimTable { double fs; int family; double t[17][5]; };
        const TrimTable& trimFor (double fs, int family)
        {
            static std::mutex m;
            static std::vector<std::unique_ptr<TrimTable>> cache;
            std::lock_guard<std::mutex> lock (m);
            for (auto& c : cache) if (c->fs == fs && c->family == family) return *c;
            auto T = std::make_unique<TrimTable>();
            T->fs = fs;
            T->family = family;
            for (int di = 0; di < 17; ++di) for (int ci = 0; ci < 5; ++ci) T->t[di][ci] = 0.0;
            const int nRefs = family == 1 ? kNumLines : family == 2 ? 1 : kNumKits;
            if (family == 1)
            {
                const auto lpC = de::design (de::F_LP, kSplitHz, fs, 0, kRoot2), hpC = de::design (de::F_HP, kSplitHz, fs, 0, kRoot2);
                for (int ki = 0; ki < nRefs; ++ki)
                {
                    const auto ref = bassReference (fs, kLines[ki]);
                    const size_t n = ref.size();
                    std::vector<double> lo (n), kIn (n);
                    {
                        de::Biquad a, b; Sos s1, s2; kWeighting (fs, s1, s2);
                        for (size_t i = 0; i < n; ++i) lo[i] = b.tick (lpC, a.tick (lpC, ref[i]));
                        for (size_t i = 0; i < n; ++i) kIn[i] = s2.tick (s1.tick (ref[i]));
                    }
                    double eIn = 0.0; for (double v : kIn) eIn += v * v;
                    std::vector<double> kLo (n);
                    { Sos s1, s2; kWeighting (fs, s1, s2); for (size_t i = 0; i < n; ++i) kLo[i] = s2.tick (s1.tick (lo[i])); }
                    for (int di = 0; di < 17; ++di)
                        for (int ci = 0; ci < 5; ++ci)
                        {
                            const double d = std::pow (10.0, (di * 24.0 / 16.0) / 20.0);
                            const double bb = kMaxBias * ci / 4.0, tb = std::tanh (bb);
                            const double norm = 1.0 / (d * (1.0 - tb * tb));
                            de::Biquad a, b; Sos s1, s2; kWeighting (fs, s1, s2);
                            double A = 0.0, B = 0.0, C = 0.0;
                            for (size_t i = 0; i < n; ++i)
                            {
                                const double hs = s2.tick (s1.tick (b.tick (hpC, a.tick (hpC, shaper::f (d * ref[i], bb, tb) * norm))));
                                A += hs * hs; B += 2.0 * kLo[i] * hs; C += kLo[i] * kLo[i];
                            }
                            //  A t^2 + B t + (C - eIn) = 0, the positive root
                            const double disc = B * B - 4.0 * A * (C - eIn);
                            const double t = (A > 1e-30 && disc >= 0.0) ? std::max (0.05, (-B + std::sqrt (disc)) / (2.0 * A)) : 1.0;
                            T->t[di][ci] += std::log (t) / nRefs;
                        }
                }
            }
            else
            for (int ki = 0; ki < nRefs; ++ki)
            {
                const auto ref = family == 2 ? chordReference (fs) : trimReference (fs, kKits[ki]);
                auto kEnergy = [&] (auto&& sample)
                {
                    Sos a, b; kWeighting (fs, a, b);
                    double e = 0.0;
                    for (size_t i = 0; i < ref.size(); ++i) { const double k = b.tick (a.tick (sample (ref[i]))); e += k * k; }
                    return e;
                };
                const double eIn = kEnergy ([] (double v) { return v; });
                for (int di = 0; di < 17; ++di)
                    for (int ci = 0; ci < 5; ++ci)
                    {
                        const double d = std::pow (10.0, (di * 24.0 / 16.0) / 20.0);
                        const double bb = kMaxBias * ci / 4.0, tb = std::tanh (bb);
                        const double norm = 1.0 / (d * (1.0 - tb * tb));
                        const double eOut = kEnergy ([&] (double v) { return shaper::f (d * v, bb, tb) * norm; });
                        T->t[di][ci] += 0.5 * std::log (eIn / std::max (1e-30, eOut)) / nRefs;   // mean in log
                    }
            }
            for (int di = 0; di < 17; ++di) for (int ci = 0; ci < 5; ++ci) T->t[di][ci] = std::exp (T->t[di][ci]);
            cache.push_back (std::move (T));
            return *cache.back();
        }
    }

    // ---------------------------------------------------------------------------
    void Engine::prepare (double sampleRate, int)
    {
        fs = sampleRate > 1000.0 ? sampleRate : 48000.0;
        aSmooth = std::exp (-(double) kSub / (0.020 * fs));
        fadeStep = 1.0 / (0.010 * fs);
        pre.assign ((size_t) kRing, 0.0f);
        post.assign ((size_t) kRing, 0.0f);
        ringW.store (0);
        capL.assign ((size_t) (10.0 * fs), 0.0f);
        capR.assign ((size_t) (10.0 * fs), 0.0f);
        capLen.store (0);
        capOn.store (false);

        //  the detector holds one period of the bus's lowest note (bus.holdMs),
        //  so the gain does not follow a bass waveform; room for the longest
        const int holdMax = (int) std::lround (kHoldMaxMs * 0.001 * fs);
        cHold.prepare (holdMax + 4); tHold.prepare (holdMax + 4);
        holdNow = -1.0;

        satN.setFactor (8);
        satH.setFactor (16);
        warmLen = (int) std::lround (0.020 * fs);
        dcHp = de::design (de::F_HP, kDcHz, fs, 0, kRoot2);
        xLp = de::design (de::F_LP, kSplitHz, fs, 0, kRoot2);
        xHp = de::design (de::F_HP, kSplitHz, fs, 0, kRoot2);

        for (int f = 0; f < 3; ++f)
        {
            const auto& T = trimFor (fs, f);
            for (int di = 0; di < kTrimDrives; ++di)
                for (int ci = 0; ci < kTrimChars; ++ci) trimTab[f][di][ci] = T.t[di][ci];
        }
        //  NEUTRAL: between the kits and the chord, nearer the chord (what is on such a bus is rarely a kit)
        for (int di = 0; di < kTrimDrives; ++di)
            for (int ci = 0; ci < kTrimChars; ++ci) trimTab[2][di][ci] = std::pow (trimTab[0][di][ci], 0.3) * std::pow (trimTab[2][di][ci], 0.7);

        for (int c = 0; c < kMaxCh; ++c) kWeighting (fs, kwS[c], kwH[c]);
        lStep = (int) std::lround (0.1 * fs);
        reset();
    }

    void Engine::reset()
    {
        for (auto& c : chs) c = Ch {};
        cHold.reset(); tHold.reset();
        cY = 0.0; cSlow = 0.0;
        tFastA = tSlowA = tFastR = tSlowR = -120.0; tGain = 0.0;
        satN.reset(); satH.reset(); satWarm = 0;
        for (int c = 0; c < kMaxCh; ++c) { kwS[c].reset(); kwH[c].reset(); }
        lAcc = 0.0; lCount = 0; lPos = 0; lFilled = 0;
        for (double& b : lBlocks) b = 0.0;
        fresh = true;
    }

    void Engine::armListen (bool on)
    {
        if (on) capLen.store (0, std::memory_order_release);
        capOn.store (on);
    }

    int Engine::satFactor() const { return qFade.target == 1 ? 16 : 8; }

    double Engine::satTrim (double driveDb, double ch) const
    {
        const double fd = std::fmin (std::fmax (driveDb / 24.0, 0.0), 1.0) * (kTrimDrives - 1);
        const double fc = std::fmin (std::fmax (ch, 0.0), 1.0) * (kTrimChars - 1);
        const int d0 = std::min ((int) fd, kTrimDrives - 2), c0 = std::min ((int) fc, kTrimChars - 2);
        const double td = fd - d0, tc = fc - c0;
        const auto& tt = trimTab[trimFam];
        const double a = tt[d0][c0] + (tt[d0 + 1][c0] - tt[d0][c0]) * td;
        const double b = tt[d0][c0 + 1] + (tt[d0 + 1][c0 + 1] - tt[d0][c0 + 1]) * td;
        return a + (b - a) * tc;
    }

    //  one channel's sample through one saturation path
    double Engine::satSample (SatPath& P, int c, double x, double d, double b, double tb, double norm)
    {
        double buf[Oversampler::kMaxFactor];
        auto& os = P.os[c];
        os.upsample (x, buf);
        const int F = os.factor();
        double up = P.uPrev[c];
        for (int k = 0; k < F; ++k)
        {
            const double u = d * buf[k];
            const double du = u - up;
            double y;
            //  first-order anti-derivative anti-aliasing: the mean of f over
            //  the step, not f at a point
            if (std::fabs (du) > 1e-6) y = (shaper::F (u, b, tb) - shaper::F (up, b, tb)) / du;
            else                       y = shaper::f (0.5 * (u + up), b, tb);
            up = u;
            buf[k] = y * norm;
        }
        P.uPrev[c] = up;
        const double v = os.downsample (buf);
        P.last[c] = v;
        return P.dc[c].tick (dcHp, v);
    }

    void Engine::updateCoefs (bool force)
    {
        using namespace de;
        auto changed = [&] (int slot, double v)
        {
            if (! force && lastDesigned[slot] == v) return false;
            lastDesigned[slot] = v; return true;
        };
        const double hpf = std::exp2 (sHpf.cur), lpf = std::exp2 (sLpf.cur);
        if (changed (0, hpf) | force)
        {
            hp12 = design (F_HP, hpf, fs, 0, kRoot2);
            hp24a = design (F_HP, hpf, fs, 0, kButterA);
            hp24b = design (F_HP, hpf, fs, 0, kButterB);
        }
        if (changed (1, lpf) | force)
        {
            lp12 = design (F_LP, lpf, fs, 0, kRoot2);
            lp24a = design (F_LP, lpf, fs, 0, kButterA);
            lp24b = design (F_LP, lpf, fs, 0, kButterB);
        }
        for (int b = 0; b < 4; ++b)
        {
            const double f = std::exp2 (sF[b].cur), g = sG[b].cur * sAmt.cur, q = std::exp2 (sQ[b].cur);     // EQ AMOUNT
            const double sig = f * 1.0e6 + g * 1.0e3 + q;
            if (! changed (2 + b, sig)) continue;
            if (b == 0)      { band[0] = design (F_LSHELF, f, fs, g, q); bandAlt[0] = design (F_PEAK, f, fs, g, q); }
            else if (b == 3) { band[3] = design (F_HSHELF, f, fs, g, q); bandAlt[3] = design (F_PEAK, f, fs, g, q); }
            else               band[b] = design (F_PEAK, f, fs, g, q);
        }
        const double sc = std::exp2 (sSc.cur);
        if (changed (8, sc) | force) scHp = design (F_HP, sc, fs, 0, kRoot2);
        const double dsf = std::exp2 (sDsF.cur);
        if (changed (9, dsf) | force)
        {
            //  the detector listens above the frequency (24 dB/oct); the shelf
            //  turns over at 0.45 of it, so 70 % of the cut (in dB) is reached AT the frequency
            dsHpA = design (F_HP, dsf, fs, 0, kButterA);
            dsHpB = design (F_HP, dsf, fs, 0, kButterB);
            const double tg = std::tan (kPi * std::min (0.45 * dsf, 0.45 * fs) / fs);
            dsA = tg / (1.0 + tg);
        }
    }

    // ---------------------------------------------------------------------------
    void Engine::process (const Params& p, float* const* ch, int numCh, int n)
    {
        numCh = std::max (1, std::min (kMaxCh, numCh));

        //  ---- targets --------------------------------------------------------
        sIn.tgt = p.in; sOut.tgt = p.out; sMix.tgt = p.cmix; sMake.tgt = p.cmake;
        sTA.tgt = p.tatk; sTS.tgt = p.tsus; sDrive.tgt = p.sdrive; sChar.tgt = p.schar;
        sHpf.tgt = std::log2 (std::max (1.0f, p.hpf)); sLpf.tgt = std::log2 (std::max (1.0f, p.lpf));
        const float bf[4] = { p.b1f, p.b2f, p.b3f, p.b4f }, bg[4] = { p.b1g, p.b2g, p.b3g, p.b4g },
                    bq[4] = { p.b1q, p.b2q, p.b3q, p.b4q };
        for (int b = 0; b < 4; ++b)
        {
            sF[b].tgt = std::log2 (std::max (1.0f, bf[b]));
            sG[b].tgt = bg[b];
            sQ[b].tgt = std::log2 (std::max (0.05f, bq[b]));
        }
        sSc.tgt = std::log2 (std::max (1.0f, p.csc));
        sAmt.tgt = std::max (0.0f, p.eqamt);
        sDsF.tgt = std::log2 (std::max (100.0f, p.dsf));
        hpFade.target = std::max (0, std::min (2, (int) std::lround (p.hpfs)));
        lpFade.target = std::max (0, std::min (2, (int) std::lround (p.lpfs)));
        t1Fade.target = p.b1t > 0.5f ? 1 : 0;
        t4Fade.target = p.b4t > 0.5f ? 1 : 0;
        qFade.target = p.quality > 0.5f ? 1 : 0;
        eqT = p.eq > 0.5f ? 1.0 : 0.0;
        compT = p.comp > 0.5f ? 1.0 : 0.0;
        //  a bus has only the blocks its type names: a TRANSIENT switch left on
        //  (or automated on) a bass bus does nothing there
        const BusDef& bd = bus ((int) std::lround (p.bus));
        transT = p.trans > 0.5f && bd.hasTransient ? 1.0 : 0.0;
        satT = p.sat > 0.5f && bd.hasSaturation ? 1.0 : 0.0;
        trimFam = (int) std::lround (p.bus) == B_BASS ? 1 : (int) std::lround (p.bus) == B_NEUTRAL ? 2 : 0;
        satSplit = trimFam == 1;
        dsT = p.ds > 0.5f && bd.hasDeesser ? 1.0 : 0.0;
        if (bd.holdMs != holdNow)
        {
            holdNow = bd.holdMs;
            const int hold = std::max (1, (int) std::lround (std::min (kHoldMaxMs, holdNow) * 0.001 * fs));
            cHold.setWindow (hold); tHold.setWindow (hold);
        }

        if (fresh)
        {
            for (Smooth* s : { &sIn, &sOut, &sMix, &sMake, &sTA, &sTS, &sDrive, &sChar, &sHpf, &sLpf, &sSc, &sAmt, &sDsF }) s->snap (s->tgt);
            for (int b = 0; b < 4; ++b) { sF[b].snap (sF[b].tgt); sG[b].snap (sG[b].tgt); sQ[b].snap (sQ[b].tgt); }
            hpFade.snap (hpFade.target); lpFade.snap (lpFade.target);
            t1Fade.snap (t1Fade.target); t4Fade.snap (t4Fade.target); qFade.snap (qFade.target);
            eqW = eqT; compW = compT; transW = transT; satW = satT; dsW = dsT;
            updateCoefs (true);
            fresh = false;
        }

        //  ---- the compressor's constants for this block -------------------------
        const double T = p.cthr, R = std::max (1.0f, p.crat), Wk = std::max (0.0f, p.cknee);
        const double aA = std::exp (-1.0 / (std::max (0.05f, p.catk) * 0.001 * fs));
        const double aS = std::exp (-1.0 / (0.5 * fs));
        const bool keyHpOn = p.csc > 20.5f;

        //  ---- the de-esser's constants ------------------------------------------------
        //  detector: the whole voice 0.1 ms up, the sibilant band 1 ms up, both 3 ms
        //  down. The asymmetry matters: the first samples of ANY sound starting
        //  out of silence are broadband, and with equal attacks the ratio read
        //  "s" for an instant (0.4 dB cut on every vowel onset, found by the
        //  bench). The voice leads; a real "s" catches up in 2 ms. And
        //  ride over single noise peaks); gain: 0.3 ms down, 10 ms back (Senior: longer
        //  releases lurch)
        const double kDsEaB = std::exp (-1.0 / (0.001 * fs)), kDsEaF = std::exp (-1.0 / (0.0001 * fs)), kDsEr = std::exp (-1.0 / (0.003 * fs));
        const double kDsGa = std::exp (-1.0 / (0.0003 * fs)), kDsGr = std::exp (-1.0 / (0.010 * fs));
        const double kDsSlope = 2.0;        // dB of cut per dB over the threshold, up to RANGE
        const double dsThr = p.dsthr, dsRng = std::max (0.0f, p.dsrng);
        double dsMin = 0.0;

        //  ---- the transient shaper's envelopes ------------------------------------
        const double kFA = onePole (0.001, fs), kSA = onePole (0.025, fs), kAR = onePole (0.060, fs);
        const double kFR = onePole (0.040, fs), kSR = onePole (0.400, fs), kTG = onePole (0.0003, fs);

        float pkIn = 0, pkOut = 0;
        double grMin = 0.0, trLast = 0.0;
        int rw = ringW.load (std::memory_order_relaxed);
        const bool capture = capOn.load();
        int cl = capLen.load (std::memory_order_relaxed);
        const int clStart = cl;
        const int ccap = (int) capL.size();

        for (int s0 = 0; s0 < n; s0 += kSub)
        {
            const int m = std::min (kSub, n - s0);

            const double inA = dbToLin (sIn.cur), outA = dbToLin (sOut.cur);
            const double mixA = sMix.cur, makeA = sMake.cur;
            bool moved = false;
            sIn.step (aSmooth); sOut.step (aSmooth); sMix.step (aSmooth); sMake.step (aSmooth);
            sTA.step (aSmooth); sTS.step (aSmooth); sDrive.step (aSmooth); sChar.step (aSmooth);
            moved |= sHpf.step (aSmooth); moved |= sLpf.step (aSmooth);
            for (int b = 0; b < 4; ++b) { moved |= sF[b].step (aSmooth); moved |= sG[b].step (aSmooth); moved |= sQ[b].step (aSmooth); }
            moved |= sSc.step (aSmooth);
            moved |= sAmt.step (aSmooth); moved |= sDsF.step (aSmooth);
            if (moved) updateCoefs (false);
            const double inB = dbToLin (sIn.cur), outB = dbToLin (sOut.cur);
            const double mixB = sMix.cur, makeB = sMake.cur;

            double relMs = std::max (1.0f, p.crel);
            if (p.cauto > 0.5f) relMs *= 0.35 + 1.65 * clamp01 (-cSlow / 10.0);
            const double aR = std::exp (-1.0 / (relMs * 0.001 * fs));

            //  the saturation's curve for this sub-block
            const double drv = dbToLin (sDrive.cur);
            const double bias = kMaxBias * clamp01 (sChar.cur), tb = std::tanh (bias);
            const double norm = satTrim (sDrive.cur, sChar.cur) / (drv * (1.0 - tb * tb));

            const bool hpIdle = hpFade.settled() && hpFade.target == 0;
            const bool lpIdle = lpFade.settled() && lpFade.target == 0;

            for (int i = 0; i < m; ++i)
            {
                const int idx = s0 + i;
                const double t = (double) (i + 1) / (double) m;
                const double inG = inA + (inB - inA) * t;
                const double outG = outA + (outB - outA) * t;

                if (! hpFade.settled()) hpFade.tick (fadeStep);
                if (! lpFade.settled()) lpFade.tick (fadeStep);
                if (! t1Fade.settled()) t1Fade.tick (fadeStep);
                if (! t4Fade.settled()) t4Fade.tick (fadeStep);
                const bool warming = satWarm > 0;
                if (! qFade.settled() && ! warming) qFade.tick (fadeStep);
                if (eqW != eqT)       eqW    = eqW < eqT ? std::min (eqT, eqW + fadeStep) : std::max (eqT, eqW - fadeStep);
                if (compW != compT)   compW  = compW < compT ? std::min (compT, compW + fadeStep) : std::max (compT, compW - fadeStep);
                if (transW != transT) transW = transW < transT ? std::min (transT, transW + fadeStep) : std::max (transT, transW - fadeStep);
                if (dsW != dsT)       dsW    = dsW < dsT ? std::min (dsT, dsW + fadeStep) : std::max (dsT, dsW - fadeStep);
                if (satW > satT)      satW   = std::max (satT, satW - fadeStep);
                else if (satW < satT && ! warming) satW = std::min (satT, satW + fadeStep);

                double x[kMaxCh] = { 0, 0 };
                double inPk = 0;
                for (int c = 0; c < numCh; ++c)
                {
                    const double v = (double) ch[c][idx];
                    inPk = std::max (inPk, std::fabs (v));
                    x[c] = v;
                }
                if (capture && cl < ccap)
                {
                    capL[(size_t) cl] = (float) x[0];
                    capR[(size_t) cl] = (float) (numCh > 1 ? x[1] : x[0]);
                    ++cl;
                }
                pkIn = std::max (pkIn, (float) inPk);
                for (int c = 0; c < numCh; ++c) x[c] *= inG;
                const double monoPre = numCh == 2 ? 0.5 * (x[0] + x[1]) : x[0];

                //  ---- FILTERS + EQ ------------------------------------------------
                for (int c = 0; c < numCh; ++c)
                {
                    auto& S = chs[c];
                    double y = x[c];
                    if (! hpIdle)
                    {
                        double w[3]; hpFade.shaped (w);
                        double o = w[0] * y;
                        if (w[1] > 0.0) o += w[1] * S.hp12.tick (hp12, y); else S.hp12.reset();
                        if (w[2] > 0.0) o += w[2] * S.hp24b.tick (hp24b, S.hp24a.tick (hp24a, y)); else { S.hp24a.reset(); S.hp24b.reset(); }
                        y = o;
                    }
                    if (! lpIdle)
                    {
                        double w[3]; lpFade.shaped (w);
                        double o = w[0] * y;
                        if (w[1] > 0.0) o += w[1] * S.lp12.tick (lp12, y); else S.lp12.reset();
                        if (w[2] > 0.0) o += w[2] * S.lp24b.tick (lp24b, S.lp24a.tick (lp24a, y)); else { S.lp24a.reset(); S.lp24b.reset(); }
                        y = o;
                    }
                    if (eqW > 0.0)
                    {
                        double e = y;
                        auto twoShape = [&] (int b, const Fade<2>& f)
                        {
                            double o = 0.0, w[2];
                            f.shaped (w);
                            if (w[0] > 0.0) o += w[0] * (band[b].identity() ? (S.band[b].reset(), e) : S.band[b].tick (band[b], e));
                            else S.band[b].reset();
                            if (w[1] > 0.0) o += w[1] * (bandAlt[b].identity() ? (S.bandAlt[b].reset(), e) : S.bandAlt[b].tick (bandAlt[b], e));
                            else S.bandAlt[b].reset();
                            e = o;
                        };
                        twoShape (0, t1Fade);
                        for (int b = 1; b <= 2; ++b)
                        {
                            if (band[b].identity()) S.band[b].reset();
                            else e = S.band[b].tick (band[b], e);
                        }
                        twoShape (3, t4Fade);
                        y = eqW == 1.0 ? e : y + (e - y) * scurve (eqW);
                    }
                    x[c] = y;
                }

                //  ---- COMPRESSOR (stereo-linked, held detector) ----------------------
                if (compW > 0.0)
                {
                    double sc = 0.0;
                    for (int c = 0; c < numCh; ++c)
                        sc = std::max (sc, std::fabs (keyHpOn ? chs[c].scHp.tick (scHp, x[c]) : x[c]));
                    const double held = cHold.push (sc);
                    const double L = 20.0 * std::log10 (std::max (1.0e-9, held));
                    const double over = L - T;
                    double G;
                    if (2.0 * over < -Wk)                         G = 0.0;
                    else if (Wk > 1e-6 && 2.0 * std::fabs (over) <= Wk)
                                                                  G = (1.0 / R - 1.0) * (over + 0.5 * Wk) * (over + 0.5 * Wk) / (2.0 * Wk);
                    else                                          G = (1.0 / R - 1.0) * over;
                    cY = G < cY ? G + (cY - G) * aA : G + (cY - G) * aR;
                    cSlow = cY + (cSlow - cY) * aS;
                    grMin = std::min (grMin, cY * compW);
                    if (grTrace != nullptr) grTrace[idx] = (float) cY;
                    const double mix = mixA + (mixB - mixA) * t;
                    const double mk = makeA + (makeB - makeA) * t;
                    const double g = dbToLin (cY + mk);
                    const double wet = (1.0 - mix) + g * mix;
                    const double k = 1.0 + (wet - 1.0) * scurve (compW);
                    for (int c = 0; c < numCh; ++c) x[c] *= k;
                }
                else if (compT == 0.0)
                {
                    if (cY != 0.0 || cSlow != 0.0) { cY = 0.0; cSlow = 0.0; cHold.reset(); }
                    for (int c = 0; c < numCh; ++c) chs[c].scHp.reset();
                    if (grTrace != nullptr) grTrace[idx] = 0.0f;
                }

                //  ---- DE-ESSER (VOCAL; after the compressor, so it hears the final tone) ----
                if (dsW > 0.0)
                {
                    double bandPk = 0.0, fullPk = 0.0;
                    for (int c = 0; c < numCh; ++c)
                    {
                        bandPk = std::max (bandPk, std::fabs (chs[c].dsHp[1].tick (dsHpB, chs[c].dsHp[0].tick (dsHpA, x[c]))));
                        fullPk = std::max (fullPk, std::fabs (x[c]));
                    }
                    //  peak followers with the same release, so their RATIO is steady
                    dsEnvB = bandPk > dsEnvB ? bandPk + (dsEnvB - bandPk) * kDsEaB : bandPk + (dsEnvB - bandPk) * kDsEr;
                    dsEnvF = fullPk > dsEnvF ? fullPk + (dsEnvF - fullPk) * kDsEaF : fullPk + (dsEnvF - fullPk) * kDsEr;
                    double tgt = 0.0;
                    if (dsEnvF > 1.0e-5)                       // below -100 dBFS there is no voice to judge
                    {
                        const double over = 20.0 * std::log10 (std::max (1.0e-9, dsEnvB) / dsEnvF) - dsThr;
                        if (over > 0.0) tgt = -std::min (dsRng, over * kDsSlope);
                    }
                    dsG = tgt < dsG ? tgt + (dsG - tgt) * kDsGa : tgt + (dsG - tgt) * kDsGr;
                    if (tgt == 0.0 && dsG > -1.0e-4) dsG = 0.0;          // fully released: exactly out
                    dsMin = std::min (dsMin, dsG * dsW);
                    if (dsTrace != nullptr) dsTrace[idx] = (float) dsG;
                    const double g = dsG == 0.0 ? 1.0 : dbToLin (dsG * scurve (dsW));
                    for (int c = 0; c < numCh; ++c)
                    {
                        //  a trapezoidal one-pole: the exact bilinear image of 1/(1+s)
                        auto& st = chs[c].dsLp;
                        const double v = (x[c] - st) * dsA, lp = v + st;
                        st = lp + v;
                        if (g != 1.0) x[c] = g * x[c] + (1.0 - g) * lp;
                    }
                }
                else if (dsT == 0.0)
                {
                    if (dsG != 0.0 || dsEnvF != 0.0) { dsG = 0.0; dsEnvB = dsEnvF = 0.0; for (int c = 0; c < kMaxCh; ++c) { chs[c].dsHp[0].reset(); chs[c].dsHp[1].reset(); chs[c].dsLp = 0.0; } }
                    if (dsTrace != nullptr) dsTrace[idx] = 0.0f;
                }

                //  ---- TRANSIENT --------------------------------------------------------
                if (transW > 0.0)
                {
                    double mm = 0.0;
                    for (int c = 0; c < numCh; ++c) mm = std::max (mm, std::fabs (x[c]));
                    const double P = std::max (-120.0, 20.0 * std::log10 (std::max (1.0e-9, tHold.push (mm))));
                    tFastA += (P - tFastA) * (P > tFastA ? kFA : kAR);
                    tSlowA += (P - tSlowA) * (P > tSlowA ? kSA : kAR);
                    if (P > tFastR) tFastR = P; else tFastR += (P - tFastR) * kFR;
                    if (P > tSlowR) tSlowR = P; else tSlowR += (P - tSlowR) * kSR;
                    const double att = std::max (0.0, tFastA - tSlowA), sus = std::max (0.0, tSlowR - tFastR);
                    const double tgt = sTA.cur * std::min (1.0, att / 10.0) + sTS.cur * std::min (1.0, sus / 15.0);
                    tGain += (tgt - tGain) * kTG;
                    const double gdb = tGain * scurve (transW);
                    if (gdb != 0.0)
                    {
                        const double g = dbToLin (gdb);
                        for (int c = 0; c < numCh; ++c) x[c] *= g;
                    }
                    trLast = gdb;
                }
                else if (transT == 0.0 && tGain != 0.0)
                {
                    tHold.reset();
                    tFastA = tSlowA = tFastR = tSlowR = -120.0; tGain = 0.0;
                }

                //  ---- SATURATION -------------------------------------------------------
                //  A path whose filters were reset is COLD: faded in at once, its
                //  start-up transient would be heard. It runs silently for 5 ms
                //  first, and the fades above wait for it.
                if (satW > 0.0 || satT > 0.0)
                {
                    SatPath& tgtPath = qFade.target == 0 ? satN : satH;
                    if (tgtPath.cold)
                    {
                        tgtPath.cold = false;
                        satWarm = warmLen;
                        SatPath& o = qFade.target == 0 ? satH : satN;
                        warmCopy = ! o.cold && satW > 0.0;
                        for (double& v : warmSum) v = 0.0;
                    }
                    double w[2]; qFade.shaped (w);
                    const double sw = scurve (satW);
                    const bool run0 = w[0] > 0.0 || qFade.target == 0, run1 = w[1] > 0.0 || qFade.target == 1;
                    for (int c = 0; c < numCh; ++c)
                    {
                        double y = 0.0;
                        if (run0) y += w[0] * satSample (satN, c, x[c], drv, bias, tb, norm);
                        if (run1) y += w[1] * satSample (satH, c, x[c], drv, bias, tb, norm);
                        if (satWarm > 0) warmSum[c] += tgtPath.last[c];
                        if (satSplit)
                        {
                            //  LR4 split: clean lows + the driven signal's highs
                            const double lo = splitLp[c][1].tick (xLp, splitLp[c][0].tick (xLp, x[c]));
                            y = lo + splitHp[c][1].tick (xHp, splitHp[c][0].tick (xHp, y));
                        }
                        if (satW > 0.0) x[c] = sw == 1.0 ? y : x[c] + (y - x[c]) * sw;
                    }
                    if (satWarm > 0 && --satWarm == 0)
                    {
                        //  prime the warmed path's blocker so it does not fade in a
                        //  decaying offset: the running path's state if there is one (both
                        //  see the same signal), else the steady state for the mean of
                        //  what it produced while warming
                        const SatPath& o = qFade.target == 0 ? satH : satN;
                        for (int c = 0; c < numCh; ++c)
                        {
                            if (warmCopy) { tgtPath.dc[c] = o.dc[c]; continue; }
                            const double D = warmSum[c] / warmLen;
                            tgtPath.dc[c].z1 = (dcHp.b1 + dcHp.b2) * D;
                            tgtPath.dc[c].z2 = dcHp.b2 * D;
                        }
                    }
                    if (qFade.settled() && satWarm == 0)
                    {
                        SatPath& other = qFade.target == 0 ? satH : satN;
                        if (! other.cold) other.reset();
                    }
                }
                else
                {
                    for (int c = 0; c < kMaxCh; ++c) for (int k = 0; k < 2; ++k) { splitLp[c][k].reset(); splitHp[c][k].reset(); }
                    if (! satN.cold) satN.reset();
                    if (! satH.cold) satH.reset();
                    satWarm = 0;
                }

                //  ---- OUTPUT -------------------------------------------------------------
                double outPk = 0, ksum = 0;
                for (int c = 0; c < numCh; ++c)
                {
                    const double v = x[c] * outG;
                    ch[c][idx] = (float) v;
                    outPk = std::max (outPk, std::fabs (v));
                    const double k = kwH[c].tick (kwS[c].tick (v));
                    ksum += k * k;
                }
                pkOut = std::max (pkOut, (float) outPk);
                lAcc += ksum;
                if (++lCount >= lStep)
                {
                    lBlocks[lPos] = lAcc / lCount;
                    lPos = (lPos + 1) % 30; lFilled = std::min (30, lFilled + 1);
                    lAcc = 0.0; lCount = 0;
                    double m4 = 0.0, m30 = 0.0;
                    const int n4 = std::min (4, lFilled);
                    for (int k = 0; k < n4; ++k) m4 += lBlocks[(lPos - 1 - k + 30) % 30];
                    for (int k = 0; k < lFilled; ++k) m30 += lBlocks[k];
                    mLufsM.store ((float) std::max (-70.0, lufsOf (m4 / std::max (1, n4))));
                    mLufsS.store ((float) std::max (-70.0, lufsOf (m30 / std::max (1, lFilled))));
                }

                const double monoPost = numCh == 2 ? 0.5 * ((double) ch[0][idx] + (double) ch[1][idx]) : (double) ch[0][idx];
                pre[(size_t) rw] = (float) monoPre;
                post[(size_t) rw] = (float) monoPost;
                rw = (rw + 1) & (kRing - 1);
            }
        }

        ringW.store (rw, std::memory_order_release);
        if (capture)
        {
            //  only if nobody re-armed meanwhile (armListen resets the length to
            //  0; a block in flight must not put its old count back)
            int expect = clStart;
            if (capLen.compare_exchange_strong (expect, cl, std::memory_order_acq_rel) && cl >= ccap) capOn.store (false);
        }
        mIn.store (pkIn);
        mOut.store (pkOut);
        mGr.store ((float) grMin);
        mTr.store ((float) trLast);
        mDs.store ((float) dsMin);
    }
}
