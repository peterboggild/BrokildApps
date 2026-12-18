#include "mm_mastering.h"
#include "../../../bus-strip/plugin/engine/bs_listen.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace mm
{
    namespace
    {
        using P = MParams;
        const char* kMode = "STEREO|MID|SIDE";
        const MSpec kSpecs[] =
        {
            { "in",    "Input",            MK_FLOAT, -24, 24, 0, 0, "dB", "", &P::in },
            { "e1",    "EQ 1 in",          MK_BOOL, 0, 1, 0, 0, "", "", &P::e1 },
            { "hpf",   "Low cut",          MK_FLOAT, 10, 300, 25, 60, "Hz", "", &P::hpf },
            { "hpfs",  "Low cut slope",    MK_CHOICE, 0, 2, 0, 0, "", "OFF|12 dB|24 dB", &P::hpfs },
            { "b1f",   "EQ 1 low freq",    MK_FLOAT, 20, 500, 80, 100, "Hz", "", &P::b1f },
            { "b1g",   "EQ 1 low gain",    MK_FLOAT, -12, 12, 0, 0, "dB", "", &P::b1g },
            { "b1q",   "EQ 1 low Q",       MK_FLOAT, 0.3f, 2, 0.7f, 0.8f, "Q", "", &P::b1q },
            { "b1m",   "EQ 1 low mode",    MK_CHOICE, 0, 2, 0, 0, "", kMode, &P::b1m },
            { "b2f",   "EQ 1 low-mid freq",MK_FLOAT, 50, 1000, 250, 250, "Hz", "", &P::b2f },
            { "b2g",   "EQ 1 low-mid gain",MK_FLOAT, -12, 12, 0, 0, "dB", "", &P::b2g },
            { "b2q",   "EQ 1 low-mid Q",   MK_FLOAT, 0.3f, 8, 1.0f, 1.2f, "Q", "", &P::b2q },
            { "b2m",   "EQ 1 low-mid mode",MK_CHOICE, 0, 2, 0, 0, "", kMode, &P::b2m },
            { "b3f",   "EQ 1 mid freq",    MK_FLOAT, 200, 5000, 1000, 1000, "Hz", "", &P::b3f },
            { "b3g",   "EQ 1 mid gain",    MK_FLOAT, -12, 12, 0, 0, "dB", "", &P::b3g },
            { "b3q",   "EQ 1 mid Q",       MK_FLOAT, 0.3f, 8, 1.0f, 1.2f, "Q", "", &P::b3q },
            { "b3m",   "EQ 1 mid mode",    MK_CHOICE, 0, 2, 0, 0, "", kMode, &P::b3m },
            { "b4f",   "EQ 1 high-mid freq",MK_FLOAT, 1000, 12000, 4000, 4000, "Hz", "", &P::b4f },
            { "b4g",   "EQ 1 high-mid gain",MK_FLOAT, -12, 12, 0, 0, "dB", "", &P::b4g },
            { "b4q",   "EQ 1 high-mid Q",  MK_FLOAT, 0.3f, 8, 1.0f, 1.2f, "Q", "", &P::b4q },
            { "b4m",   "EQ 1 high-mid mode",MK_CHOICE, 0, 2, 0, 0, "", kMode, &P::b4m },
            { "b5f",   "EQ 1 high freq",   MK_FLOAT, 2000, 20000, 12000, 8000, "Hz", "", &P::b5f },
            { "b5g",   "EQ 1 high gain",   MK_FLOAT, -12, 12, 0, 0, "dB", "", &P::b5g },
            { "b5q",   "EQ 1 high Q",      MK_FLOAT, 0.3f, 2, 0.7f, 0.8f, "Q", "", &P::b5q },
            { "b5m",   "EQ 1 high mode",   MK_CHOICE, 0, 2, 0, 0, "", kMode, &P::b5m },
            { "cmp",   "Compressor",       MK_BOOL, 0, 1, 0, 0, "", "", &P::cmp },
            { "cthr",  "Comp threshold",   MK_FLOAT, -40, 0, -12, 0, "dB", "", &P::cthr },
            { "crat",  "Comp ratio",       MK_FLOAT, 1, 10, 2, 3, "x", "", &P::crat },
            { "catk",  "Comp attack",      MK_FLOAT, 0.1f, 100, 30, 10, "ms", "", &P::catk },
            { "crel",  "Comp release",     MK_FLOAT, 20, 2000, 200, 200, "ms", "", &P::crel },
            { "cknee", "Comp knee",        MK_FLOAT, 0, 24, 6, 0, "dB", "", &P::cknee },
            { "cmake", "Comp makeup",      MK_FLOAT, -6, 18, 0, 0, "dB", "", &P::cmake },
            { "cmix",  "Comp mix",         MK_FLOAT, 0, 1, 1, 0, "%", "", &P::cmix },
            { "csc",   "Comp key HPF",     MK_FLOAT, 20, 500, 80, 100, "Hz", "", &P::csc },
            { "cauto", "Comp auto release",MK_BOOL, 0, 1, 1, 0, "", "", &P::cauto },
            { "cgr",   "Listen target GR", MK_FLOAT, 0, 6, 1.5f, 0, "dB", "", &P::cgr },
            { "e2",    "EQ 2 in",          MK_BOOL, 0, 1, 0, 0, "", "", &P::e2 },
            { "lsf",   "EQ 2 low freq",    MK_FLOAT, 20, 400, 100, 100, "Hz", "", &P::lsf },
            { "lsg",   "EQ 2 low gain",    MK_FLOAT, -6, 6, 0, 0, "dB", "", &P::lsg },
            { "bf",    "EQ 2 mid freq",    MK_FLOAT, 200, 8000, 1500, 1500, "Hz", "", &P::bf },
            { "bg",    "EQ 2 mid gain",    MK_FLOAT, -6, 6, 0, 0, "dB", "", &P::bg },
            { "bq",    "EQ 2 mid Q",       MK_FLOAT, 0.3f, 4, 0.7f, 1.0f, "Q", "", &P::bq },
            { "hsf",   "EQ 2 high freq",   MK_FLOAT, 1500, 16000, 6000, 6000, "Hz", "", &P::hsf },
            { "hsg",   "EQ 2 high gain",   MK_FLOAT, -6, 6, 0, 0, "dB", "", &P::hsg },
            { "air",   "EQ 2 air",         MK_FLOAT, 0, 6, 0, 0, "dB", "", &P::air },
            { "tilt",  "EQ 2 tilt",        MK_FLOAT, -3, 3, 0, 0, "dB", "", &P::tilt },
            { "mx",    "Maximiser",        MK_BOOL, 0, 1, 0, 0, "", "", &P::mx },
            { "mgain", "Maximiser gain",   MK_FLOAT, 0, 18, 0, 0, "dB", "", &P::mgain },
            { "ceil",  "Ceiling",          MK_FLOAT, -6, 0, -1, 0, "dBTP", "", &P::ceil },
            { "mrel",  "Maximiser release",MK_FLOAT, 20, 1000, 100, 150, "ms", "", &P::mrel },
            { "tgt",   "Listen target loudness", MK_FLOAT, -23, -6, -14, 0, "LUFS", "", &P::tgt },
            { "out",   "Output",           MK_FLOAT, -24, 12, 0, 0, "dB", "", &P::out },
            { "dith",  "Dither",           MK_CHOICE, 0, 2, 0, 0, "", "OFF|16 BIT|24 BIT", &P::dith },
            { "ab",    "Compare",          MK_BOOL, 0, 1, 0, 0, "", "", &P::ab },
            { "cmode", "Comp mode",        MK_CHOICE, 0, 1, 0, 0, "", "SINGLE|3-BAND", &P::cmode },
            { "xlo",   "Low crossover",    MK_FLOAT, 60, 500, 160, 160, "Hz", "", &P::xlo },
            { "xhi",   "High crossover",   MK_FLOAT, 1000, 10000, 3000, 3000, "Hz", "", &P::xhi },
            { "t1",    "Low threshold",    MK_FLOAT, -60, 0, -20, 0, "dB", "", &P::t1 },
            { "m1",    "Low makeup",       MK_FLOAT, -6, 12, 0, 0, "dB", "", &P::m1 },
            { "t2",    "Mid threshold",    MK_FLOAT, -60, 0, -20, 0, "dB", "", &P::t2 },
            { "m2",    "Mid makeup",       MK_FLOAT, -6, 12, 0, 0, "dB", "", &P::m2 },
            { "t3",    "High threshold",   MK_FLOAT, -60, 0, -30, 0, "dB", "", &P::t3 },
            { "m3",    "High makeup",      MK_FLOAT, -6, 12, 0, 0, "dB", "", &P::m3 },
        };
        static_assert (sizeof (kSpecs) / sizeof (kSpecs[0]) == kNumMParams, "kNumMParams must match the table");

        constexpr double kButterA = 0.54119610014619698, kButterB = 1.30656296487637652, kRoot2 = 0.70710678118654752;
        constexpr double kAirHz = 14000.0, kAirQ = 0.5, kTiltHz = 1000.0, kTiltQ = 0.5;
        inline double db2 (double d) { return std::pow (10.0, d / 20.0); }

        //  BS.1770 K-weighting, any rate (the same two stages the rest of the suite uses)
        void kweight (double fs, de::Coefs& a, de::Coefs& b)
        {
            double K = std::tan (3.14159265358979323846 * 1681.974450955533 / fs), Vh = std::pow (10.0, 3.999843853973347 / 20.0);
            double Vb = std::pow (Vh, 0.4996667741545416), Q = 0.7071752369554196, a0 = 1 + K / Q + K * K;
            a.b0 = (Vh + Vb * K / Q + K * K) / a0; a.b1 = 2 * (K * K - Vh) / a0; a.b2 = (Vh - Vb * K / Q + K * K) / a0;
            a.a1 = 2 * (K * K - 1) / a0; a.a2 = (1 - K / Q + K * K) / a0;
            K = std::tan (3.14159265358979323846 * 38.13547087602444 / fs); Q = 0.5003270373238773; a0 = 1 + K / Q + K * K;
            b.b0 = 1 / a0; b.b1 = -2 / a0; b.b2 = 1 / a0; b.a1 = 2 * (K * K - 1) / a0; b.a2 = (1 - K / Q + K * K) / a0;
        }
        inline double lufsOf (double power) { return power > 1e-20 ? -0.691 + 10.0 * std::log10 (power) : -200.0; }

        //  the EQ 1 band types: a low shelf, three bells, a high shelf
        const de::FType kBandType[5] = { de::F_LSHELF, de::F_PEAK, de::F_PEAK, de::F_PEAK, de::F_HSHELF };
    }

    const MSpec* mspecs() { return kSpecs; }
    int mindexOf (const char* id)
    {
        for (int i = 0; i < kNumMParams; ++i) if (std::strcmp (kSpecs[i].id, id) == 0) return i;
        return -1;
    }

    // ---- loudness ----------------------------------------------------------------------------------------------
    void Mastering::Loud::prepare (double fs)
    {
        kweight (fs, k1, k2);
        step = std::max (1, (int) std::lround (fs * 0.1));
        blocks.assign (30, 0.0);
        reset();
    }
    void Mastering::Loud::reset()
    {
        for (auto& f : f1) f.reset(); for (auto& f : f2) f.reset();
        acc = 0; cnt = 0; pos = 0; filled = 0; std::fill (blocks.begin(), blocks.end(), 0.0);
    }
    bool Mastering::Loud::push (double l, double r)
    {
        const double a = f2[0].tick (k2, f1[0].tick (k1, l)), b = f2[1].tick (k2, f1[1].tick (k1, r));
        acc += a * a + b * b;
        if (++cnt < step) return false;
        blocks[(size_t) pos] = acc / step; pos = (pos + 1) % 30; filled = std::min (30, filled + 1);
        acc = 0; cnt = 0;
        return true;
    }
    double Mastering::Loud::last (int nb) const
    {
        nb = std::min (nb, filled); if (nb <= 0) return 0.0;
        double s = 0; for (int i = 1; i <= nb; ++i) s += blocks[(size_t) ((pos - i + 30) % 30)];
        return s / nb;
    }

    // ---- 3-BAND ------------------------------------------------------------------------------------------------
    //  plain bilinear Butterworth sections: LP^2 + HP^2 is EXACTLY a second-order allpass, so the bands sum flat
    void Split3::set (double lo, double hi, double fs)
    {
        if (lo == fLo && hi == fHi) return;
        fLo = lo; fHi = hi;
        auto sec = [fs] (double f, de::Coefs& lp, de::Coefs& hp, de::Coefs* ap)
        {
            const double K = std::tan (3.14159265358979323846 * std::min (f, 0.45 * fs) / fs), n = 1.0 / (1.0 + 1.4142135623730951 * K + K * K);
            const double a1 = 2.0 * (K * K - 1.0) * n, a2 = (1.0 - 1.4142135623730951 * K + K * K) * n;
            lp.b0 = K * K * n; lp.b1 = 2.0 * lp.b0; lp.b2 = lp.b0; lp.a1 = a1; lp.a2 = a2;
            hp.b0 = n; hp.b1 = -2.0 * n; hp.b2 = n; hp.a1 = a1; hp.a2 = a2;
            if (ap) { ap->b0 = a2; ap->b1 = a1; ap->b2 = 1.0; ap->a1 = a1; ap->a2 = a2; }
        };
        sec (lo, lp1, hp1, nullptr); sec (hi, lp2, hp2, &ap2);
    }
    void Split3::reset()
    {
        for (int k = 0; k < 2; ++k) { c[k].reset(); for (int s = 0; s < 2; ++s) { a[k][s].reset(); b[k][s].reset(); d[k][s].reset(); e[k][s].reset(); } }
    }
    bs::Params bandParams (const MParams& p, int b)
    {
        //  the low band is slower (a bass period must not be followed), the high band faster
        static const float kAtk[3] = { 1.5f, 1.0f, 0.5f }, kRel[3] = { 1.5f, 1.0f, 0.6f };
        const float thr[3] = { p.t1, p.t2, p.t3 }, mk[3] = { p.m1, p.m2, p.m3 };
        bs::Params q;
        q.bus = (float) (b == 0 ? bs::B_BASS : bs::B_SYNTH); q.eq = 0; q.hpfs = 0; q.lpfs = 0; q.trans = 0; q.sat = 0; q.ds = 0; q.in = 0; q.out = 0; q.eqamt = 1;
        q.comp = 1; q.cthr = thr[b]; q.crat = p.crat; q.catk = p.catk * kAtk[b]; q.crel = p.crel * kRel[b]; q.cknee = p.cknee;
        q.cmake = mk[b]; q.cmix = p.cmix; q.csc = 20; q.cauto = p.cauto; q.cgr = p.cgr;
        return q;
    }

    // ---- the engine --------------------------------------------------------------------------------------------
    void Mastering::prepare (double sampleRate, int maxBlock)
    {
        fs = sampleRate > 1000.0 ? sampleRate : 48000.0;
        comp.prepare (fs, std::max (64, maxBlock));
        for (auto& m : mb) m.prepare (fs, std::max (64, maxBlock));
        lim.prepare (fs);
        for (auto& d : dry) d.assign ((size_t) lim.latency(), 0.0f);
        aGain = std::exp (-1.0 / (0.005 * fs));
        fadeStep = 1.0 / (0.010 * fs);
        kOut.prepare (fs); kIn.prepare (fs);
        reset();
    }

    void Mastering::reset()
    {
        for (auto& b : hpL) b.reset(); for (auto& b : hpR) b.reset();
        for (auto& b : bL) b.reset(); for (auto& b : bR) b.reset();
        for (auto& b : e2L) b.reset(); for (auto& b : e2R) b.reset();
        comp.reset(); lim.reset(); for (auto& m : mb) m.reset(); split.reset(); wMb = 0;
        for (auto& d : dry) std::fill (d.begin(), d.end(), 0.0f);
        dpos = 0; abGain = 1.0; fresh = true; eqInit = false;
        for (int& m : bandMode) m = -1;
        kIn.reset();
        resetLoudness();
    }

    void Mastering::resetLoudness()
    {
        kOut.reset(); gateBlocks.clear(); stVals.clear();
        tpMax = -120; lM = lS = lI = lInS = -70; lraV = 0; corr = 0; cLL = cRR = cLR = 0; cN = 0;
    }

    //  the EQ designs follow their knobs through a per-block smoother (no zipper at block rate worth hearing:
    //  a block is 128 samples, the smoother ~15 ms)
    void Mastering::design (const MParams& p, bool force)
    {
        const float tgt[24] = { p.hpf, p.b1f, p.b1g, p.b1q, p.b2f, p.b2g, p.b2q, p.b3f, p.b3g, p.b3q, p.b4f, p.b4g, p.b4q,
                                p.b5f, p.b5g, p.b5q, p.lsf, p.lsg, p.bf, p.bg, p.bq, p.hsf, p.hsg, p.air };
        bool moved = force || ! eqInit;
        for (int i = 0; i < 24; ++i)
        {
            if (! eqInit || force) { eqNow[i] = tgt[i]; continue; }
            const double t = tgt[i];
            if (eqNow[i] != t)
            {
                //  frequencies glide in the log domain, gains and Q linearly
                const bool isF = (i == 0 || i == 1 || i == 4 || i == 7 || i == 10 || i == 13 || i == 16 || i == 18 || i == 21);
                if (isF) { const double l = std::log (eqNow[i]) + (std::log (t) - std::log (eqNow[i])) * 0.35; eqNow[i] = std::exp (l); }
                else eqNow[i] += (t - eqNow[i]) * 0.35;
                if (std::fabs (eqNow[i] - t) < 1e-4 * (1.0 + std::fabs (t))) eqNow[i] = t;
                moved = true;
            }
        }
        eqInit = true;
        if (! moved) return;
        const double* e = eqNow;
        hp12 = de::design (de::F_HP, e[0], fs, 0, kRoot2);
        hp24a = de::design (de::F_HP, e[0], fs, 0, kButterA);
        hp24b = de::design (de::F_HP, e[0], fs, 0, kButterB);
        for (int b = 0; b < 5; ++b) band[b] = de::design (kBandType[b], e[1 + 3 * b], fs, e[2 + 3 * b], e[3 + 3 * b]);
        ls = de::design (de::F_LSHELF, e[16], fs, e[17], kRoot2);
        bell = de::design (de::F_PEAK, e[18], fs, e[19], e[20]);
        hs = de::design (de::F_HSHELF, e[21], fs, e[22], kRoot2);
        airC = de::design (de::F_HSHELF, kAirHz, fs, e[23], kAirQ);
    }

    void Mastering::process (const MParams& p, float* const* ch, int numCh, int n)
    {
        numCh = std::max (1, std::min (2, numCh));
        float* L = ch[0]; float* R = numCh > 1 ? ch[1] : nullptr;
        if ((int) inL.size() < n) { inL.resize ((size_t) n); inR.resize ((size_t) n); }

        //  per-band modes: a band that changes between STEREO / MID / SIDE starts from rest
        const float modes[5] = { p.b1m, p.b2m, p.b3m, p.b4m, p.b5m };
        int mode[5]; bool anyMs = false;
        for (int b = 0; b < 5; ++b)
        {
            mode[b] = R ? std::max (0, std::min (2, (int) std::lround (modes[b]))) : 0;
            if (mode[b] != bandMode[b]) { bL[b].reset(); bR[b].reset(); bandMode[b] = mode[b]; }
            if (mode[b] != 0 && ! band[b].identity()) anyMs = true;
        }
        design (p, fresh);
        tiltC = de::design (de::F_LSHELF, kTiltHz, fs, -p.tilt, kTiltQ);
        const double tIn = db2 (p.in), tOut = db2 (p.out), tTilt = db2 (p.tilt * 0.5);
        const double t1 = p.e1 > 0.5f ? 1.0 : 0.0, t2 = p.e2 > 0.5f ? 1.0 : 0.0, tAb = p.ab > 0.5f ? 1.0 : 0.0;
        const bool wasFresh = fresh;
        if (fresh) { gIn = tIn; gOut = tOut; gTilt = tTilt; w1 = t1; w2 = t2; wAb = tAb; fresh = false; }
        const int hps = (int) std::lround (p.hpfs);

        //  ---- 1. INPUT and EQ 1, and the dry copy for COMPARE --------------------------------------------------
        float inPk = 0.0f;
        for (int i = 0; i < n; ++i)
        {
            double l = L[i], r = R ? R[i] : l;
            //  what arrived, for COMPARE (the limiter's latency later) and its loudness
            const float dl = L[i], dr = R ? R[i] : L[i];
            inPk = std::max (inPk, std::max (std::fabs (dl), std::fabs (dr)));
            if (kIn.push (dl, dr) && kIn.filled >= 4) lInS = (float) lufsOf (kIn.last (30));
            inL[(size_t) i] = dl; inR[(size_t) i] = dr;                // (delayed by the limiter's latency in step 4)

            if (gIn != tIn) { gIn = tIn + (gIn - tIn) * aGain; if (std::fabs (gIn - tIn) < 1e-9) gIn = tIn; }
            if (gIn != 1.0) { l *= gIn; r *= gIn; }

            if (w1 != t1) w1 = w1 < t1 ? std::min (t1, w1 + fadeStep) : std::max (t1, w1 - fadeStep);
            if (w1 > 0.0)
            {
                double a = l, c = r;
                if (hps == 1) { a = hpL[0].tick (hp12, a); c = hpR[0].tick (hp12, c); }
                else if (hps == 2) { a = hpL[1].tick (hp24b, hpL[0].tick (hp24a, a)); c = hpR[1].tick (hp24b, hpR[0].tick (hp24a, c)); }
                for (int b = 0; b < 5; ++b) if (mode[b] == 0 && ! band[b].identity()) { a = bL[b].tick (band[b], a); c = bR[b].tick (band[b], c); }
                if (anyMs)
                {
                    double m = 0.5 * (a + c), s = 0.5 * (a - c);
                    for (int b = 0; b < 5; ++b)
                    {
                        if (band[b].identity()) continue;
                        if (mode[b] == 1) m = bL[b].tick (band[b], m);
                        else if (mode[b] == 2) s = bR[b].tick (band[b], s);
                    }
                    a = m + s; c = m - s;
                }
                if (w1 >= 1.0) { l = a; r = c; }
                else { const double ws = w1 * w1 * (3.0 - 2.0 * w1); l += (a - l) * ws; r += (c - r) * ws; }
            }
            else if (t1 == 0.0)
            {
                //  fully out: its filters forget, so switching back in does not replay old sound
                if (hpL[0].z1 != 0.0 || bL[0].z1 != 0.0 || bL[2].z1 != 0.0) { for (auto& f : hpL) f.reset(); for (auto& f : hpR) f.reset(); for (auto& f : bL) f.reset(); for (auto& f : bR) f.reset(); }
            }
            L[i] = (float) l; if (R) R[i] = (float) r;
        }
        mInPk = inPk;
        const int D = (int) dry[0].size();

        //  ---- 2. COMPRESSOR: the Bus Strip engine, glue only (SYNTH's detector hold, as Mixalot: Master does) --
        //  3-BAND (only while the compressor is on): its own path, crossfaded with the single one over 10 ms
        const double tMb = p.cmode > 0.5f && p.cmp > 0.5f ? 1.0 : 0.0;
        if (wasFresh) { wMb = tMb; xLo = p.xlo; xHi = std::max (p.xhi, p.xlo * 1.5f); }
        const bool runMb = wMb > 0.0 || tMb > 0.0, runSingle = wMb < 1.0 || tMb < 1.0;
        if (runMb)
        {
            if (wMb == 0.0) { split.reset(); for (auto& m : mb) m.reset(); xLo = p.xlo; xHi = std::max (p.xhi, p.xlo * 1.5f); }   // from rest
            const double aX = 1.0 - std::exp (-8.0 / (0.060 * fs));      // 60 ms, in steps of 8 samples
            auto glide = [aX] (double& v, double t) { if (v != t) { v = std::exp (std::log (v) + (std::log (t) - std::log (v)) * aX); if (std::fabs (v - t) < 1e-4 * t) v = t; } };
            for (int b = 0; b < 3; ++b) if ((int) mbL[b].size() < n) { mbL[b].resize ((size_t) n); mbR[b].resize ((size_t) n); }
            double o[3];
            for (int i = 0; i < n; ++i)
            {
                if ((i & 7) == 0) { glide (xLo, p.xlo); glide (xHi, std::max (p.xhi, p.xlo * 1.5f)); split.set (xLo, xHi, fs); }
                split.tick (0, L[i], o); for (int b = 0; b < 3; ++b) mbL[b][(size_t) i] = (float) o[b];
                if (R) { split.tick (1, R[i], o); for (int b = 0; b < 3; ++b) mbR[b][(size_t) i] = (float) o[b]; }
            }
            for (int b = 0; b < 3; ++b)
            {
                float* cc[2] = { mbL[b].data(), R ? mbR[b].data() : nullptr };
                mb[b].process (bandParams (p, b), cc, R ? 2 : 1, n);
            }
        }
        if (runSingle)
        {
            singleCold = false;
            bs::Params q;
            q.bus = (float) bs::B_SYNTH; q.eq = 0; q.hpfs = 0; q.lpfs = 0; q.trans = 0; q.sat = 0; q.ds = 0; q.in = 0; q.out = 0; q.eqamt = 1;
            q.comp = p.cmp; q.cthr = p.cthr; q.crat = p.crat; q.catk = p.catk; q.crel = p.crel; q.cknee = p.cknee;
            q.cmake = p.cmake; q.cmix = p.cmix; q.csc = p.csc; q.cauto = p.cauto; q.cgr = p.cgr;
            float* cc[2] = { L, R ? R : nullptr };
            comp.process (q, cc, R ? 2 : 1, n);
        }
        if (runMb)
        {
            for (int i = 0; i < n; ++i)
            {
                if (wMb != tMb) wMb = wMb < tMb ? std::min (tMb, wMb + fadeStep) : std::max (tMb, wMb - fadeStep);
                const double ml = (double) mbL[0][(size_t) i] + mbL[1][(size_t) i] + mbL[2][(size_t) i];
                const double mr = R ? (double) mbR[0][(size_t) i] + mbR[1][(size_t) i] + mbR[2][(size_t) i] : ml;
                if (wMb >= 1.0) { L[i] = (float) ml; if (R) R[i] = (float) mr; }
                else if (wMb > 0.0)
                {
                    const double ws = wMb * wMb * (3.0 - 2.0 * wMb);
                    L[i] = (float) (L[i] + (ml - L[i]) * ws); if (R) R[i] = (float) (R[i] + (mr - R[i]) * ws);
                }
            }
            if (wMb >= 1.0 && tMb >= 1.0 && ! singleCold) { comp.reset(); singleCold = true; }   // it starts from rest next time
        }

        //  ---- 3. EQ 2 and OUT ---------------------------------------------------------------------------------------
        const bool e2Moves = ! (ls.identity() && bell.identity() && hs.identity() && airC.identity() && tiltC.identity());
        for (int i = 0; i < n; ++i)
        {
            double l = L[i], r = R ? R[i] : l;
            if (w2 != t2) w2 = w2 < t2 ? std::min (t2, w2 + fadeStep) : std::max (t2, w2 - fadeStep);
            if (gTilt != tTilt) { gTilt = tTilt + (gTilt - tTilt) * aGain; if (std::fabs (gTilt - tTilt) < 1e-9) gTilt = tTilt; }
            if (w2 > 0.0 && (e2Moves || gTilt != 1.0))
            {
                double a = l, c = r;
                const de::Coefs* cs[5] = { &ls, &bell, &hs, &airC, &tiltC };
                for (int k = 0; k < 5; ++k) if (! cs[k]->identity()) { a = e2L[k].tick (*cs[k], a); c = e2R[k].tick (*cs[k], c); }
                if (gTilt != 1.0) { a *= gTilt; c *= gTilt; }
                if (w2 >= 1.0) { l = a; r = c; }
                else { const double ws = w2 * w2 * (3.0 - 2.0 * w2); l += (a - l) * ws; r += (c - r) * ws; }
            }
            else if (t2 == 0.0 && w2 == 0.0 && (e2L[0].z1 != 0.0 || e2L[2].z1 != 0.0 || e2L[4].z1 != 0.0)) { for (auto& f : e2L) f.reset(); for (auto& f : e2R) f.reset(); }
            if (gOut != tOut) { gOut = tOut + (gOut - tOut) * aGain; if (std::fabs (gOut - tOut) < 1e-9) gOut = tOut; }
            if (gOut != 1.0) { l *= gOut; r *= gOut; }
            L[i] = (float) l; if (R) R[i] = (float) r;
        }

        //  ---- 4. MAXIMISER (always run: its latency is constant), then COMPARE and DITHER ---------------------------
        {
            float* cc[2] = { L, R };
            lim.process (cc, R ? 2 : 1, n, p.mx > 0.5f, p.ceil, p.mgain, p.mrel);
        }
        if (lim.truePeakOut() > 0.0) tpMax = std::max (tpMax, (float) (20.0 * std::log10 (lim.truePeakOut())));

        //  COMPARE's gain: the output's short-term loudness over the input's (both measured, 3 s), slowly
        double abT = 1.0;
        if (lS > -69.0f && lInS > -69.0f) abT = db2 (std::max (-24.0, std::min (24.0, (double) (lS - lInS))));
        const double aAb = std::exp (-(double) n / (0.3 * fs));
        float outPk = 0.0f;
        const int dith = (int) std::lround (p.dith);
        const double lsb = dith == 1 ? 1.0 / 32768.0 : dith == 2 ? 1.0 / 8388608.0 : 0.0;
        for (int i = 0; i < n; ++i)
        {
            //  the meters read the mastered sound, whatever COMPARE plays
            const double ml = L[i], mr = R ? R[i] : ml;
            if (kOut.push (ml, mr))
            {
                if (kOut.filled >= 4) { lM = (float) lufsOf (kOut.last (4)); gateBlocks.push_back (kOut.last (4)); }
                if (kOut.filled >= 30) { lS = (float) lufsOf (kOut.last (30)); if (lS > -70.0f) stVals.push_back (lS); }
            }
            cLL += ml * ml; cRR += mr * mr; cLR += ml * mr;
            if (++cN >= (int) (0.3 * fs)) { corr = (float) (cLL > 1e-12 && cRR > 1e-12 ? cLR / std::sqrt (cLL * cRR) : 0.0); cLL = cRR = cLR = 0; cN = 0; }

            if (wAb != tAb) wAb = wAb < tAb ? std::min (tAb, wAb + fadeStep) : std::max (tAb, wAb - fadeStep);
            abGain = abT + (abGain - abT) * aAb;
            double l = ml, r = mr;
            //  the input, D samples late (a delay line exactly like the limiter's own)
            const float dl0 = dry[0][(size_t) dpos], dr0 = dry[1][(size_t) dpos];
            dry[0][(size_t) dpos] = inL[(size_t) i]; dry[1][(size_t) dpos] = inR[(size_t) i]; dpos = (dpos + 1) % D;
            if (wAb > 0.0)
            {
                const double dl = dl0 * abGain, dr = dr0 * abGain;
                const double ws = wAb * wAb * (3.0 - 2.0 * wAb);
                l += (dl - l) * ws; r += (dr - r) * ws;
            }
            if (lsb > 0.0)
            {
                auto u = [this] { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (double) rng / 4294967296.0; };
                l += (u() - u()) * lsb; r += (u() - u()) * lsb;
            }
            L[i] = (float) l; if (R) R[i] = (float) r;
            outPk = std::max (outPk, (float) std::max (std::fabs (l), std::fabs (r)));
        }
        mOutPk = outPk;

        //  integrated and LRA, every block (cheap: one pass over gated powers when a block completed)
        if (! gateBlocks.empty())
        {
            double s = 0; int c = 0;
            for (double b : gateBlocks) if (lufsOf (b) > -70.0) { s += b; ++c; }
            if (c > 0)
            {
                const double rel = lufsOf (s / c) - 10.0;
                double s2 = 0; int c2 = 0;
                for (double b : gateBlocks) if (lufsOf (b) > rel) { s2 += b; ++c2; }
                lI = c2 > 0 ? (float) lufsOf (s2 / c2) : -70.0f;
            }
            if (gateBlocks.size() > 36000) gateBlocks.erase (gateBlocks.begin(), gateBlocks.begin() + 6000);
        }
        if (stVals.size() >= 20)
        {
            std::vector<float> v; v.reserve (stVals.size());
            for (float x : stVals) if (x > lI - 20.0f) v.push_back (x);
            if (v.size() >= 10)
            {
                std::sort (v.begin(), v.end());
                lraV = v[(size_t) (0.95 * (v.size() - 1))] - v[(size_t) (0.10 * (v.size() - 1))];
            }
            if (stVals.size() > 36000) stVals.erase (stVals.begin(), stVals.begin() + 6000);
        }
    }

    double Mastering::curveDb (const MParams& p, double f, double fs, int which)
    {
        double d = 0;
        auto mag = [&] (const de::Coefs& c) { return c.identity() ? 0.0 : de::magDb (c, f, fs); };
        if (which <= 2)
        {
            if (which == 0)
            {
                const int hps = (int) std::lround (p.hpfs);
                if (hps == 1) d += mag (de::design (de::F_HP, p.hpf, fs, 0, kRoot2));
                else if (hps == 2) d += mag (de::design (de::F_HP, p.hpf, fs, 0, kButterA)) + mag (de::design (de::F_HP, p.hpf, fs, 0, kButterB));
            }
            const float fr[5] = { p.b1f, p.b2f, p.b3f, p.b4f, p.b5f }, gn[5] = { p.b1g, p.b2g, p.b3g, p.b4g, p.b5g },
                        q[5] = { p.b1q, p.b2q, p.b3q, p.b4q, p.b5q }, m[5] = { p.b1m, p.b2m, p.b3m, p.b4m, p.b5m };
            for (int b = 0; b < 5; ++b) if ((int) std::lround (m[b]) == which) d += mag (de::design (kBandType[b], fr[b], fs, gn[b], q[b]));
            return d;
        }
        d += mag (de::design (de::F_LSHELF, p.lsf, fs, p.lsg, kRoot2));
        d += mag (de::design (de::F_PEAK, p.bf, fs, p.bg, p.bq));
        d += mag (de::design (de::F_HSHELF, p.hsf, fs, p.hsg, kRoot2));
        d += mag (de::design (de::F_HSHELF, kAirHz, fs, p.air, kAirQ));
        d += mag (de::design (de::F_LSHELF, kTiltHz, fs, -p.tilt, kTiltQ)) + p.tilt * 0.5;
        return d;
    }

    // ---- loudness of a capture ---------------------------------------------------------------------------------
    double integratedLufs (const float* L, const float* R, int n, double fs)
    {
        de::Coefs a, b; kweight (fs, a, b);
        de::Biquad fa[2], fb[2];
        const int step = std::max (1, (int) std::lround (fs * 0.1));
        std::vector<double> blk; double acc = 0; int cnt = 0;
        for (int i = 0; i < n; ++i)
        {
            const double x = fb[0].tick (b, fa[0].tick (a, L[i])), y = fb[1].tick (b, fa[1].tick (a, R ? R[i] : L[i]));
            acc += x * x + y * y;
            if (++cnt == step) { blk.push_back (acc / step); acc = 0; cnt = 0; }
        }
        std::vector<double> w;
        for (size_t i = 3; i < blk.size(); ++i) w.push_back ((blk[i] + blk[i - 1] + blk[i - 2] + blk[i - 3]) * 0.25);
        double s = 0; int c = 0;
        for (double v : w) if (lufsOf (v) > -70.0) { s += v; ++c; }
        if (c == 0) return -200.0;
        const double rel = lufsOf (s / c) - 10.0;
        double s2 = 0; int c2 = 0;
        for (double v : w) if (lufsOf (v) > rel) { s2 += v; ++c2; }
        return c2 ? lufsOf (s2 / c2) : -200.0;
    }

    // ---- LISTEN ------------------------------------------------------------------------------------------------
    namespace
    {
        //  the chain over a capture, offline; returns the output and the deepest maximiser gain reduction
        void render (const MParams& p, const float* L, const float* R, int n, double fs, std::vector<float>& oL, std::vector<float>& oR,
                     double* limGrMax = nullptr, double* tpMaxDb = nullptr)
        {
            Mastering m; m.prepare (fs, 512);
            const int D = m.latency();
            oL.assign ((size_t) n, 0.0f); oR.assign ((size_t) n, 0.0f);
            std::vector<float> bl (512), br (512);
            double gr = 0, tp = -200;
            for (int o = 0; o < n + D; o += 512)
            {
                const int k = std::min (512, n + D - o);
                for (int i = 0; i < k; ++i) { const int s = o + i; bl[(size_t) i] = s < n ? L[s] : 0.0f; br[(size_t) i] = s < n ? R[s] : 0.0f; }
                float* cc[2] = { bl.data(), br.data() };
                m.process (p, cc, 2, k);
                gr = std::min (gr, (double) m.meterLimGr());
                for (int i = 0; i < k; ++i) { const int s = o + i - D; if (s >= 0 && s < n) { oL[(size_t) s] = bl[(size_t) i]; oR[(size_t) s] = br[(size_t) i]; } }
            }
            if (tpMaxDb) *tpMaxDb = m.meterTpMax();
            if (limGrMax) *limGrMax = gr;
        }
        //  the capture after INPUT and EQ 1: what the compressor hears
        void preComp (const MParams& p, const float* L, const float* R, int n, double fs, std::vector<float>& oL, std::vector<float>& oR)
        {
            MParams q = p; q.cmp = 0; q.e2 = 0; q.mx = 0; q.out = 0; q.ab = 0; q.dith = 0; q.tilt = 0;
            render (q, L, R, n, fs, oL, oR);
        }
        bs::Params busParams (const MParams& p)
        {
            bs::Params q;
            q.bus = (float) bs::B_SYNTH; q.eq = 0; q.hpfs = 0; q.lpfs = 0; q.trans = 0; q.sat = 0; q.ds = 0; q.in = 0; q.out = 0; q.eqamt = 1;
            q.comp = 1; q.cthr = p.cthr; q.crat = p.crat; q.catk = p.catk; q.crel = p.crel; q.cknee = p.cknee;
            q.cmake = p.cmake; q.cmix = p.cmix; q.csc = p.csc; q.cauto = p.cauto; q.cgr = p.cgr;
            return q;
        }
    }

    MListenResult masterListen (const MParams& start, const float* L, const float* R, int n, double fs, unsigned locks)
    {
        MListenResult r; r.p = start; r.seconds = n / fs;
        if (n < (int) (1.5 * fs)) return r;
        r.lufsIn = integratedLufs (L, R, n, fs);
        if (r.lufsIn < -60.0) return r;
        r.ok = true;
        MParams& p = r.p;
        p.ab = 0;

        //  1. the compressor: THRESHOLD for TARGET GR on the loud parts (the Bus Strip's own statistic, the
        //     engine run over what it really hears), then MAKEUP so switching it in does not change loudness
        if (p.cmp > 0.5f && p.cmode > 0.5f && ! (locks & kMLockComp))
        {
            //  3-BAND: each band's THRESHOLD for TARGET GR on ITS loud parts, then ITS makeup so its own loudness stays
            //  what it was - the bands keep their balance, so the tone does not move. A silent band is left out.
            std::vector<float> xL, xR; preComp (p, L, R, n, fs, xL, xR);
            std::vector<float> bL[3], bR[3];
            for (int b = 0; b < 3; ++b) { bL[b].resize ((size_t) n); bR[b].resize ((size_t) n); }
            Split3 sp; sp.set (p.xlo, std::max (p.xhi, p.xlo * 1.5f), fs);
            double o[3];
            for (int i = 0; i < n; ++i)
            {
                sp.tick (0, xL[(size_t) i], o); for (int b = 0; b < 3; ++b) bL[b][(size_t) i] = (float) o[b];
                sp.tick (1, xR[(size_t) i], o); for (int b = 0; b < 3; ++b) bR[b][(size_t) i] = (float) o[b];
            }
            float P::* thr[3] = { &P::t1, &P::t2, &P::t3 }; float P::* mk[3] = { &P::m1, &P::m2, &P::m3 };
            for (int b = 0; b < 3; ++b)
            {
                p.*(mk[b]) = 0;
                bs::Params off = bandParams (p, b); off.comp = 0;
                const double lOff = bs::renderLoudness (off, bL[b].data(), bR[b].data(), n, fs);
                if (lOff < -65.0) { p.*(thr[b]) = 0; r.bandThr[b] = 0; continue; }
                double lo = -60, hi = 0;
                for (int it = 0; it < 12; ++it)
                {
                    const double mid = 0.5 * (lo + hi);
                    bs::Params q = bandParams (p, b); q.cthr = (float) mid;
                    if (bs::grStatistic (q, bL[b].data(), bR[b].data(), n, fs) > p.cgr) lo = mid; else hi = mid;
                }
                p.*(thr[b]) = (float) (0.5 * (lo + hi));
                bs::Params q = bandParams (p, b);
                r.bandGr[b] = bs::grStatistic (q, bL[b].data(), bR[b].data(), n, fs);
                double m = 0;
                for (int it = 0; it < 5; ++it)
                {
                    q.cmake = (float) m;
                    const double err = lOff - bs::renderLoudness (q, bL[b].data(), bR[b].data(), n, fs);
                    if (std::fabs (err) < 0.03) break;
                    m = std::max (-6.0, std::min (12.0, m + err));
                }
                p.*(mk[b]) = (float) m;
                r.bandThr[b] = p.*(thr[b]); r.bandMake[b] = m;
            }
            r.bands = true; r.compSet = true; r.threshold = r.bandThr[1]; r.makeup = r.bandMake[1];
            r.grAchieved = std::max (r.bandGr[0], std::max (r.bandGr[1], r.bandGr[2]));
        }
        else if (p.cmp > 0.5f && ! (locks & kMLockComp))
        {
            std::vector<float> xL, xR; preComp (p, L, R, n, fs, xL, xR);
            double lo = -40, hi = 0;
            for (int it = 0; it < 18; ++it)
            {
                const double mid = 0.5 * (lo + hi);
                bs::Params q = busParams (p); q.cthr = (float) mid;
                const double gr = bs::grStatistic (q, xL.data(), xR.data(), n, fs);
                if (gr > p.cgr) lo = mid; else hi = mid;
            }
            p.cthr = (float) (0.5 * (lo + hi));
            bs::Params q = busParams (p); q.cmake = 0;
            r.grAchieved = bs::grStatistic (q, xL.data(), xR.data(), n, fs);
            bs::Params off = q; off.comp = 0;
            const double lOn = bs::renderLoudness (q, xL.data(), xR.data(), n, fs), lOff = bs::renderLoudness (off, xL.data(), xR.data(), n, fs);
            if (lOn > -100 && lOff > -100) p.cmake = (float) std::max (-6.0, std::min (18.0, lOff - lOn));
            r.compSet = true; r.threshold = p.cthr; r.makeup = p.cmake;
        }

        //  2. the maximiser: the gain that lands TARGET, found by measuring the whole chain (the limiting itself
        //     takes some loudness away, so it is iterated, not computed once)
        std::vector<float> oL, oR;
        if (p.mx > 0.5f && ! (locks & kMLockMax))
        {
            p.mgain = 0;
            for (int it = 0; it < 8; ++it)
            {
                render (p, L, R, n, fs, oL, oR);
                const double now = integratedLufs (oL.data(), oR.data(), n, fs), need = p.tgt - now;
                if (std::fabs (need) < 0.05) break;
                double g = p.mgain + need;
                if (g < 0.0)
                {
                    //  already louder than the target: the maximiser cannot turn down; OUT does it
                    p.out = (float) std::max (-24.0, std::min (12.0, p.out + g)); g = 0.0;
                }
                p.mgain = (float) std::min (18.0, g);
                if (p.mgain >= 18.0f && need > 0) break;
            }
            r.maxSet = true; r.gain = p.mgain; r.outTrim = p.out - start.out;
        }
        render (p, L, R, n, fs, oL, oR, &r.limGrMax, &r.tpOut);
        r.lufsOut = integratedLufs (oL.data(), oR.data(), n, fs);
        return r;
    }
}
