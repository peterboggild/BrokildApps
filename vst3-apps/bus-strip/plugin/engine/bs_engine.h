#pragma once

// BUS STRIP - the engine. A stereo bus in, the same out:
//
//   INPUT trim
//   HIGH-PASS / LOW-PASS   off, 12 or 24 dB/oct
//   EQ          four bands, each a magnitude-matched second-order section
//               (DrumEQ's filters, unchanged - see drumeq/plugin/engine)
//   COMPRESSOR  feed-forward, stereo-linked, soft knee, key high-pass. The
//               detector holds its peak over one bass period (SlidingMax), so
//               on a sustained bass the gain does not follow the waveform and
//               adds no distortion; program-dependent release, parallel MIX.
//   TRANSIENT   attack and sustain from the same held detector: the
//               difference of a fast and a slow envelope, so on steady
//               material it does exactly nothing.
//   SATURATION  oversampled 8x (NORMAL) or 16x (HIGH) through designed
//               half-bands, first-order anti-derivative anti-aliasing, the
//               level matched by a table measured at start.
//   OUTPUT trim
//
// Every switch crossfades, every knob is smoothed; with everything neutral the
// output is the input, bit for bit. No latency is added except the
// saturation's oversampling filters (a few samples of group delay, measured
// by the bench), and only while SATURATION is on.
//
// Plain C++17, no JUCE: the bench and the plug-in run this same code.

#include "bs_params.h"
#include "bs_dsp.h"
#include "../../../drumeq/plugin/engine/de_filters.h"

#include <atomic>
#include <vector>

namespace bs
{
    class Engine
    {
    public:
        static constexpr int kMaxCh = 2;

        void prepare (double sampleRate, int maxBlock);
        void reset();
        void process (const Params&, float* const* ch, int numCh, int n);

        //  ---- meters --------------------------------------------------------
        float meterIn() const        { return mIn.load(); }       // peak, linear
        float meterOut() const       { return mOut.load(); }
        float meterGrDb() const      { return mGr.load(); }       // <= 0
        float meterTransDb() const   { return mTr.load(); }       // the shaper's gain now
        float meterDsDb() const      { return mDs.load(); }       // the de-esser's cut now, <= 0
        float meterLufsM() const     { return mLufsM.load(); }    // output, momentary (400 ms)
        float meterLufsS() const     { return mLufsS.load(); }    // output, short-term (3 s)

        //  ---- the panel's spectrum taps: mono, before and after ---------------
        static constexpr int kRing = 8192;
        const float* ringPre() const  { return pre.data(); }
        const float* ringPost() const { return post.data(); }
        int ringPos() const { return ringW.load (std::memory_order_acquire); }

        //  ---- LISTEN: a stereo capture of the RAW input (before INPUT) ----------
        void armListen (bool on);
        bool listenArmed() const { return capOn.load(); }
        int  listenLength() const { return capLen.load (std::memory_order_acquire); }
        const float* listenL() const { return capL.data(); }
        const float* listenR() const { return capR.data(); }
        double sampleRate() const { return fs; }

        //  ---- offline use (LISTEN's simulation, the bench) -----------------------
        //  per-sample compressor gain in dB, written while set
        void setGrTrace (float* p) { grTrace = p; }
        void setDsTrace (float* p) { dsTrace = p; }      // the de-esser's gain in dB, per sample
        int  satFactor() const;            // the oversampling now (for the bench)

    private:
        struct Smooth
        {
            double cur = 0, tgt = 0;
            void snap (double v) { cur = tgt = v; }
            bool step (double a)
            {
                if (cur == tgt) return false;
                cur = tgt + (cur - tgt) * a;
                if (std::fabs (cur - tgt) < 1e-7 * (1.0 + std::fabs (tgt))) cur = tgt;
                return true;
            }
        };

        template <int N> struct Fade
        {
            double w[N] = {};
            int target = 0;
            void snap (int t) { target = t; for (int i = 0; i < N; ++i) w[i] = i == t ? 1.0 : 0.0; }
            void tick (double step)
            {
                for (int i = 0; i < N; ++i)
                {
                    const double t = i == target ? 1.0 : 0.0;
                    if (w[i] < t) w[i] = std::fmin (t, w[i] + step);
                    else if (w[i] > t) w[i] = std::fmax (t, w[i] - step);
                }
            }
            bool settled() const { for (int i = 0; i < N; ++i) if (w[i] != (i == target ? 1.0 : 0.0)) return false; return true; }
            void shaped (double* out) const
            {
                double s = 0.0;
                for (int i = 0; i < N; ++i) { out[i] = w[i] * w[i] * (3.0 - 2.0 * w[i]); s += out[i]; }
                if (s > 0.0 && s != 1.0) for (int i = 0; i < N; ++i) out[i] /= s;
            }
        };

        //  one saturation path (an oversampling factor) for both channels
        struct SatPath
        {
            Oversampler os[kMaxCh];
            double uPrev[kMaxCh] = {};       // the ADAA's previous input, high rate
            de::Biquad dc[kMaxCh];           // the blocker's state
            double last[kMaxCh] = {};        // what went into it last
            bool cold = true;                // its filters hold no history yet
            void setFactor (int f) { for (auto& o : os) o.setFactor (f); }
            void reset()
            {
                cold = true;
                for (auto& o : os) o.reset();
                for (int c = 0; c < kMaxCh; ++c) { uPrev[c] = 0; dc[c].reset(); last[c] = 0; }
            }
        };

        void updateCoefs (bool force);
        double satTrim (double driveDb, double ch) const;
        double satSample (SatPath&, int c, double x, double d, double b, double tb, double norm);

        double fs = 48000.0;
        bool fresh = true;

        Smooth sIn, sOut, sMix, sMake, sTA, sTS, sDrive, sChar;
        Smooth sHpf, sLpf;
        Smooth sF[4], sG[4], sQ[4];
        Smooth sSc;
        Smooth sAmt, sDsF;
        double aSmooth = 0.99, fadeStep = 0.001;

        Fade<3> hpFade, lpFade;
        Fade<2> t1Fade, t4Fade;
        Fade<2> qFade;                    // NORMAL, HIGH
        double eqW = 1.0, compW = 0.0, transW = 0.0, satW = 0.0;
        double eqT = 1.0, compT = 0.0, transT = 0.0, satT = 0.0;

        de::Coefs hp12, hp24a, hp24b, lp12, lp24a, lp24b;
        de::Coefs band[4], bandAlt[4];
        de::Coefs scHp;
        double lastDesigned[16] = {};

        struct Ch
        {
            de::Biquad hp12, hp24a, hp24b, lp12, lp24a, lp24b;
            de::Biquad band[4], bandAlt[4];
            de::Biquad scHp;
            de::Biquad dsHp[2];              // the de-esser's detector band (24 dB/oct)
            double dsLp = 0.0;               // its shelf's one-pole low-pass (trapezoidal state)
        } chs[kMaxCh];

        //  compressor
        SlidingMax cHold;
        double holdNow = -1.0;            // the hold now (ms), from the bus
        double cY = 0.0, cSlow = 0.0;

        //  transient shaper
        SlidingMax tHold;
        double tFastA = -120, tSlowA = -120, tFastR = -120, tSlowR = -120, tGain = 0.0;

        //  saturation: NORMAL (8x) and HIGH (16x)
        SatPath satN, satH;
        de::Coefs dcHp;                   // the saturation's DC / sub-bass blocker
        int satWarm = 0, warmLen = 960;   // a path runs this long before it is heard
        double warmSum[kMaxCh] = {};      // its pre-blocker mean over the warm-up
        bool warmCopy = false;            // ...or the running path's DC estimate
        static constexpr int kTrimDrives = 17, kTrimChars = 5;
        double trimTab[3][kTrimDrives][kTrimChars] = {};     // [drum kits | bass lines | anything]
        int trimFam = 0;
        //  BASS: the saturation acts above a Linkwitz-Riley split; the low end
        //  passes clean (Lockwood, SOS 2022: parallel distortion high-passed;
        //  Nail The Mix: clean lows, driven highs). The trim then matches only
        //  what the drive adds.
        bool satSplit = false;
        de::Coefs xLp, xHp;
        de::Biquad splitLp[kMaxCh][2], splitHp[kMaxCh][2];

        //  loudness meter (output)
        Sos kwS[kMaxCh], kwH[kMaxCh];
        double lAcc = 0.0; int lCount = 0, lStep = 4800;
        double lBlocks[30] = {}; int lPos = 0, lFilled = 0;

        std::atomic<float> mIn { 0 }, mOut { 0 }, mGr { 0 }, mTr { 0 }, mLufsM { -70 }, mLufsS { -70 };

        std::vector<float> pre, post;
        std::atomic<int> ringW { 0 };

        std::vector<float> capL, capR;
        std::atomic<bool> capOn { false };
        std::atomic<int> capLen { 0 };

        float* grTrace = nullptr;

        //  DE-ESSER (VOCAL). A first-order dynamic high shelf in parallel form:
        //      y = g x + (1 - g) LP1(x)   ==   (1 + g jw) / (1 + jw)
        //  an exact minimum-phase shelf whose only moving part is the gain g:
        //  no coefficient modulation (no zipper), never above unity anywhere,
        //  and g = 1 is the input itself. The detector is RELATIVE: the level
        //  above the sibilance frequency against the whole voice, so a whisper
        //  and a shout are judged alike. No look-ahead, no latency.
        de::Coefs dsHpA, dsHpB;            // 4th-order Butterworth: a bright vowel's third formant
                                           // (to ~3.5 kHz) must not read as an "s"
        double dsA = 0.0;                  // the shelf's one-pole: G = g/(1+g), g = tan(pi fc/fs)
        double dsEnvB = 0.0, dsEnvF = 0.0; // detector envelopes: band, full
        double dsG = 0.0;                  // the cut now, dB <= 0
        double dsW = 0.0, dsT = 0.0;
        float* dsTrace = nullptr;
        std::atomic<float> mDs { 0 };
    };
}
