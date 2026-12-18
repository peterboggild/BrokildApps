#pragma once

// MIXALOT - THE MASTERING CHAIN (MIXALOT-DESIGN.md section 14). Plain C++17, no JUCE: the bench, Mix Audition
// (compiled to WebAssembly) and, on Peter's go, Mixalot: Master run this same code.
//
//   INPUT -> EQ 1 (corrective: low cut + 5 bands, each STEREO / MID / SIDE)
//         -> COMPRESSOR (the Bus Strip's glue engine, unchanged: held detector, soft knee, key HPF, auto release, MIX)
//            or, with MODE 3-BAND, three of them behind Linkwitz-Riley crossovers that sum flat (one per band)
//         -> EQ 2 (tone: low shelf, bell, high shelf, AIR, TILT - small ranges)
//         -> OUT -> MAXIMISER (mm_limiter.h, unchanged: true peak, look-ahead) -> COMPARE -> DITHER
//
// Rules kept from the rest of the suite:
//   * every block starts OFF, and with every block off the output is the input, bit for bit (latency aside);
//   * the latency is the maximiser's look-ahead and it is the SAME whether the maximiser is on or off, so
//     nothing moves in time when it is switched;
//   * every switch crossfades (10 ms) and every gain is smoothed; EQ coefficients follow their knobs per block;
//   * COMPARE plays the INPUT, delayed to line up, at the loudness of the OUTPUT (short-term LUFS, measured), so a
//     comparison is never won by loudness.
//   * LISTEN (offline, from a capture of what arrives) sets the compressor's threshold and makeup for TARGET GR
//     and the maximiser's gain for the TARGET loudness; locks keep a part as it is.

#include "mm_limiter.h"
#include "../../../bus-strip/plugin/engine/bs_engine.h"
#include "../../../drumeq/plugin/engine/de_filters.h"

#include <cstdint>
#include <string>
#include <vector>

namespace mm
{
    enum MKind { MK_FLOAT, MK_CHOICE, MK_BOOL };

    struct MParams
    {
        float in = 0;
        //  EQ 1: low cut, low shelf, three bells, high shelf; m = 0 STEREO, 1 MID, 2 SIDE
        float e1 = 0, hpf = 25, hpfs = 0;
        float b1f = 80,   b1g = 0, b1q = 0.7f, b1m = 0;
        float b2f = 250,  b2g = 0, b2q = 1.0f, b2m = 0;
        float b3f = 1000, b3g = 0, b3q = 1.0f, b3m = 0;
        float b4f = 4000, b4g = 0, b4q = 1.0f, b4m = 0;
        float b5f = 12000, b5g = 0, b5q = 0.7f, b5m = 0;
        //  COMPRESSOR (the Bus Strip glue); cgr = LISTEN's target gain reduction on the loud parts
        float cmp = 0, cthr = -12, crat = 2, catk = 30, crel = 200, cknee = 6, cmake = 0, cmix = 1, csc = 80, cauto = 1, cgr = 1.5f;
        //  EQ 2: colour after the compressor
        float e2 = 0, lsf = 100, lsg = 0, bf = 1500, bg = 0, bq = 0.7f, hsf = 6000, hsg = 0, air = 0, tilt = 0;
        //  MAXIMISER: drive (set by LISTEN), ceiling (dBTP), release; TARGET is what LISTEN aims for (LUFS integrated)
        float mx = 0, mgain = 0, ceil = -1, mrel = 100, tgt = -14;
        float out = 0;
        float dith = 0;            // 0 OFF, 1 16 BIT, 2 24 BIT
        float ab = 0;              // COMPARE: 1 = hear the input, loudness-matched
        //  COMPRESSOR in 3-BAND: crossovers, and a threshold and a makeup per band (low, mid, high). RATIO, KNEE, MIX,
        //  AUTO and TARGET GR are shared; ATTACK and RELEASE are the mid band's (low slower, high faster).
        //  (Appended: a song saved before has none of these and gets SINGLE.)
        float cmode = 0, xlo = 160, xhi = 3000, t1 = -20, m1 = 0, t2 = -20, m2 = 0, t3 = -30, m3 = 0;
    };

    struct MSpec
    {
        const char* id; const char* name; MKind kind;
        float lo, hi, def, centre; const char* unit; const char* choices;
        float MParams::* member;
    };
    constexpr int kNumMParams = 62;
    const MSpec* mspecs();
    int mindexOf (const char* id);

    //  locks: LISTEN leaves these parts as they are
    enum : unsigned { kMLockComp = 1u << 0, kMLockMax = 1u << 1 };

    //  three bands, LR4 crossovers, phase-aligned: low + mid + high is the input through an allpass (flat)
    struct Split3
    {
        de::Coefs lp1, hp1, lp2, hp2, ap2; double fLo = 0, fHi = 0;
        de::Biquad a[2][2], b[2][2], c[2], d[2][2], e[2][2];      // [channel][stage]
        void set (double lo, double hi, double fs);
        void reset();
        void tick (int ch, double x, double* out)                  // out: low, mid, high
        {
            const double low = c[ch].tick (ap2, a[ch][1].tick (lp1, a[ch][0].tick (lp1, x)));
            const double rest = b[ch][1].tick (hp1, b[ch][0].tick (hp1, x));
            out[0] = low; out[1] = d[ch][1].tick (lp2, d[ch][0].tick (lp2, rest)); out[2] = e[ch][1].tick (hp2, e[ch][0].tick (hp2, rest));
        }
    };
    //  one band's compressor, as the Bus Strip engine runs it
    bs::Params bandParams (const MParams&, int band);

    class Mastering
    {
    public:
        void prepare (double sampleRate, int maxBlock);
        void reset();
        void process (const MParams&, float* const* ch, int numCh, int n);
        int  latency() const { return lim.latency(); }
        double sampleRate() const { return fs; }

        //  ---- meters (read after a block) ----
        float meterInPeak() const { return mInPk; }            // linear, input
        float meterOutPeak() const { return mOutPk; }          // linear, output (after the maximiser)
        float meterCompGr() const { return wMb > 0.5 ? std::min (mb[0].meterGrDb(), std::min (mb[1].meterGrDb(), mb[2].meterGrDb())) : comp.meterGrDb(); } // dB <= 0
        float meterBandGr (int b) const { return wMb > 0.5 ? mb[b].meterGrDb() : 0.0f; }
        float meterLimGr() const { return (float) lim.gainReductionDb(); }
        float meterTpMax() const { return tpMax; }             // dBTP, held since the last resetLoudness()
        float lufsM() const { return lM; }                     // output momentary (0.4 s)
        float lufsS() const { return lS; }                     // output short-term (3 s)
        float lufsI() const { return lI; }                     // output integrated (gated) since resetLoudness()
        float lufsInS() const { return lInS; }                 // INPUT short-term: COMPARE's reference
        float lra() const { return lraV; }                     // loudness range (LU) since resetLoudness()
        float correlation() const { return corr; }             // -1..1, output, 0.3 s
        float compareGainDb() const { return (float) (20.0 * std::log10 (std::max (1e-9, abGain))); }
        void resetLoudness();

        //  the EQ display: magnitude (dB) of EQ 1 and EQ 2 at f, as the engine designs them; mode: 0 stereo
        //  bands only (+ low cut), 1 MID bands, 2 SIDE bands, 3 EQ 2
        static double curveDb (const MParams&, double f, double fs, int which);

    private:
        struct KW;   // K-weighting
        void design (const MParams&, bool force);

        double fs = 48000.0;
        //  smoothing
        double gIn = 1, gOut = 1, gTilt = 1, aGain = 0.999;
        double w1 = 0, w2 = 0, wAb = 0, fadeStep = 0.002;
        bool fresh = true;

        //  EQ 1
        de::Coefs hp12, hp24a, hp24b, band[5]; int bandMode[5] = { -1, -1, -1, -1, -1 };
        de::Biquad hpL[2], hpR[2], bL[5], bR[5];
        //  EQ 2
        de::Coefs ls, bell, hs, airC, tiltC;
        de::Biquad e2L[5], e2R[5];
        double lastE[48] = {}; double eqNow[48] = {}; bool eqInit = false;

        bs::Engine comp, mb[3]; Split3 split; double wMb = 0; bool singleCold = false; std::vector<float> mbL[3], mbR[3];
        double xLo = 160, xHi = 3000;
        Limiter lim;

        //  COMPARE: the input, delayed by the limiter's latency
        std::vector<float> dry[2], inL, inR; int dpos = 0;
        double abGain = 1.0;

        //  dither
        uint32_t rng = 0x12345678u;

        //  meters
        struct Loud
        {
            de::Coefs k1, k2; de::Biquad f1[2], f2[2];
            double acc = 0; int cnt = 0, step = 4800;
            std::vector<double> blocks; int pos = 0;     // 100 ms blocks, a ring of 30 (3 s)
            void prepare (double fs);
            void reset();
            //  returns true when a 100 ms block completed
            bool push (double l, double r);
            double last (int nBlocks) const;             // mean power of the last nBlocks blocks
            int filled = 0;
        } kOut, kIn;
        std::vector<double> gateBlocks;                  // 400 ms powers every 100 ms (integrated)
        std::vector<float> stVals;                       // short-term values every 100 ms (LRA)
        float mInPk = 0, mOutPk = 0, tpMax = -120, lM = -70, lS = -70, lI = -70, lInS = -70, lraV = 0, corr = 0;
        double cLL = 0, cRR = 0, cLR = 0; int cN = 0;
    };

    //  ---- LISTEN, offline --------------------------------------------------------------------------------------
    struct MListenResult
    {
        bool ok = false;
        double seconds = 0, lufsIn = -200, lufsOut = -200;
        bool compSet = false; double threshold = 0, makeup = 0, grAchieved = 0;
        bool maxSet = false; double gain = 0, outTrim = 0, limGrMax = 0, tpOut = -120;
        bool bands = false; double bandThr[3] = {}, bandMake[3] = {}, bandGr[3] = {};   // 3-BAND
        MParams p;
    };
    MListenResult masterListen (const MParams& start, const float* L, const float* R, int n, double fs, unsigned locks);

    //  BS.1770 integrated loudness (gated), LUFS; -200 for silence
    double integratedLufs (const float* L, const float* R, int n, double fs);
}
