// ORGAN DONOR - scanner vibrato, drive, Leslie. See od_fx.h.
#include "od_fx.h"

//  the drive's loudness match (measured with test/driveprobe.cpp, 2026-12-11): a 20 ms window and a 5 ms one, the
//  short one used when it asks for at least 2 dB less gain (a released chord); the match glides in 4 ms
#define ENVT 0.020
#define SHORTT 0.005
#define QMARGIN 1.6
#define COMPT 0.004
#define CLAMPHI 32.0
#define MAKEUP_REF 0
#define BIASK 0.22f
namespace od {

// ---------------------------------------------------------------------------------------------------- the scanner
namespace { constexpr double kLineSec = 1.2e-3, kLineMin = 0.08e-3, kScanHz = 6.87; }

void Scanner::prepare (double sampleRate)
{
    fs = sampleRate;
    inc = kScanHz / fs;
    line.prepare ((int) ((kLineSec + kLineMin) * fs) + 32);
    reset();
}

void Scanner::reset() { line.reset(); phase = 0; lp = 0; pos = 0; primed = false; }

void Scanner::process (float* x, int n)
{
    static constexpr float depthOf[6] = { 0.33f, 0.62f, 1.0f, 0.33f, 0.62f, 1.0f };
    const int m = mode < 0 ? 0 : (mode > 5 ? 5 : mode);
    const float depthT = depthOf[m], mixT = m >= 3 ? 0.5f : 0.0f;
    const float sm = (float) std::exp (-1.0 / (0.02 * fs));
    const double base = SincDelay::HALF + kLineMin * fs, span = kLineSec * fs;
    if (! primed) { depthNow = depthT; mixNow = mixT; primed = true; }
    for (int i = 0; i < n; ++i)
    {
        depthNow = depthT + sm * (depthNow - depthT);
        mixNow = mixT + sm * (mixNow - mixT);
        phase += inc; if (phase >= 1) phase -= 1;
        // the scanner's rotor reads out along the line and back: a rounded triangle
        const double ph = kTwoPi * phase;
        const double tri = 0.8106 * (std::sin (ph) - std::sin (3 * ph) / 9 + std::sin (5 * ph) / 25) / 0.98;
        const float u = (float) (0.5 + 0.5 * tri);
        pos = u * depthNow;
        line.push (x[i]);
        // the rotor's plate passes over nine stator plates (the line's taps); between two it picks up both,
        // so the output is a crossfade of two fixed taps (the scanner's slight stepping and comb), not a glide
        const float tp = u * 8.0f;                           // the nine taps span the part of the line V1/V2/V3 selects
        const int t0 = std::min (7, (int) tp);
        float fr = tp - (float) t0;
        fr = fr * fr * (3 - 2 * fr);                         // the plates' overlap
        const double d0 = base + (t0 / 8.0) * depthNow * span, d1 = base + ((t0 + 1) / 8.0) * depthNow * span;
        float v = (1 - fr) * line.read (d0) + fr * line.read (d1);
        // further down the ladder is darker, and the pickup a touch weaker
        const double fc = 13000.0 - 7000.0 * pos;
        const float a = (float) std::exp (-kTwoPi * fc / fs);
        lp = v + a * (lp - v);
        v = lp * (1.0f - 0.04f * pos);
        x[i] = (1 - mixNow) * v + mixNow * x[i];
    }
    lp = undenorm (lp);
}

// ---------------------------------------------------------------------------------------------------- the drive
void Drive::prepare (double fs)
{
    up1.design(); up2.design(); dn1.design(); dn2.design();
    dcR = std::exp (-kTwoPi * 10.0 / fs);
    win = std::max (16, (int) (ENVT * fs));       // loudness window
    sqIn.assign ((size_t) win, 0.0); sqOut.assign ((size_t) win, 0.0);
    qwin = std::max (8, (int) (SHORTT * fs));
    qIn.assign ((size_t) qwin, 0.0); qOut.assign ((size_t) qwin, 0.0);
    compA = std::exp (-1.0 / (COMPT * fs));        // and how fast the match follows it
    // the oversampling chain's latency, measured: an impulse through it with the curve switched off
    reset();
    int best = 0; double pk = 0;
    for (int i = 0; i < 64; ++i)
    {
        float a, b, s[4];
        up1.up (i == 0 ? 1.0f : 0.0f, a, b);
        up2.up (a, s[0], s[1]); up2.up (b, s[2], s[3]);
        const float c = dn2.down (s[0], s[1]), d = dn2.down (s[2], s[3]);
        const double y = std::fabs (dn1.down (c, d));
        if (y > pk) { pk = y; best = i; }
    }
    lat = best;
    reset();
    setDrive (amt);
}

void Drive::reset()
{
    up1.clear(); up2.clear(); dn1.clear(); dn2.clear(); dcx = dcy = 0;
    sumIn = sumOut = 0; wPos = wCount = 0; comp = 1; dlyW = 0;
    std::fill (sqIn.begin(), sqIn.end(), 0.0); std::fill (sqOut.begin(), sqOut.end(), 0.0);
    qsIn = qsOut = 0; qPos = qCount = 0; std::fill (qIn.begin(), qIn.end(), 0.0); std::fill (qOut.begin(), qOut.end(), 0.0);
    for (float& v : dly) v = 0;
}

void Drive::setDrive (float d)
{
    amt = clampf (d, 0, 1);
    g = 1.0f + 24.0f * amt * amt;
    bias = BIASK * amt;
    tb = std::tanh (bias);
#if MAKEUP_REF
    const float ref = 0.25f;
    makeup = ref / (std::tanh (g * ref + bias) - tb);
#else
    makeup = 1.0f / (g * (1.0f - tb * tb));        // unity small-signal gain; the loudness match does the rest
#endif
}

void Drive::process (float* x, int n)
{
    const bool clean = amt < 1e-4f;
    for (int i = 0; i < n; ++i)
    {
        dly[dlyW] = x[i];
        const float in = dly[(dlyW - lat) & 63];
        dlyW = (dlyW + 1) & 63;

        float a, b, s[4];
        up1.up (x[i], a, b);
        up2.up (a, s[0], s[1]);
        up2.up (b, s[2], s[3]);
        if (! clean) for (float& v : s) v = shape (v);
        const float c = dn2.down (s[0], s[1]);
        const float d = dn2.down (s[2], s[3]);
        const double y = dn1.down (c, d);
        // the valve curve is asymmetric: block the DC it makes
        const double o = y - dcx + dcR * dcy;
        dcx = y; dcy = o;

        // gain neutral: as loud out as in, whatever the level. The curve still squashes peaks and adds harmonics;
        // only the overall loudness is put back. Held in silence so a note starting from nothing does not jump.
        {
            const double pi = (double) in * in, po = o * o;
            sumIn += pi - sqIn[(size_t) wPos]; sumOut += po - sqOut[(size_t) wPos];
            sqIn[(size_t) wPos] = pi; sqOut[(size_t) wPos] = po;
            if (++wPos == win)
            {
                wPos = 0;
                if (++wCount >= 64) { wCount = 0; sumIn = sumOut = 0; for (int j = 0; j < win; ++j) { sumIn += sqIn[(size_t) j]; sumOut += sqOut[(size_t) j]; } }
            }
            qsIn += pi - qIn[(size_t) qPos]; qsOut += po - qOut[(size_t) qPos];
            qIn[(size_t) qPos] = pi; qOut[(size_t) qPos] = po;
            if (++qPos == qwin)
            {
                qPos = 0;
                if (++qCount >= 256) { qCount = 0; qsIn = qsOut = 0; for (int j = 0; j < qwin; ++j) { qsIn += qIn[(size_t) j]; qsOut += qOut[(size_t) j]; } }
            }
        }
        if (! clean && sumIn > 1e-10 * win && sumOut > 1e-12 * win)
        {
            double r = sumIn / sumOut;
            if (qsIn > 1e-10 * qwin && qsOut > 1e-12 * qwin) r = std::min (r, QMARGIN * qsIn / qsOut);
            const double t = std::min (CLAMPHI, std::max (1.0 / CLAMPHI, std::sqrt (r)));
            comp = t + compA * (comp - t);
        }
        else if (clean) comp = 1 + compA * (comp - 1);
        x[i] = (float) (o * comp);
    }
}

// ---------------------------------------------------------------------------------------------------- the Leslie
namespace {
constexpr double kC = 343.0, kMicD = 0.9, kHornR = 0.15, kDrumR = 0.08;
// the horn heard directly and in two cabinet / room reflections: angle offset, extra path (m), gain
constexpr double kPathOff[3] = { 0.0, kPi, 2.2 }, kPathExtra[3] = { 0.0, 0.42, 0.85 };
constexpr float kPathGain[3] = { 1.0f, 0.38f, 0.22f };
}

void Leslie::prepare (double sampleRate)
{
    fs = sampleRate;
    lp1.set (Biquad::LP, 800, 0.7071, 0, fs); lp2 = lp1;
    hp1.set (Biquad::HP, 800, 0.7071, 0, fs); hp2 = hp1;
    hornPeak.set (Biquad::PEAK, 2000, 1.0, 3.0, fs);   // the compression driver's presence
    hornTop.set (Biquad::LP, 8000, 0.7071, 0, fs);     // and its horn's cut-off
    drumBody.set (Biquad::PEAK, 110, 1.2, 2.5, fs);    // the 15" in its cabinet
    const int maxD = (int) ((kMicD + kHornR + 1.0) / kC * fs) + 64;
    hornLine.prepare (maxD); drumLine.prepare (maxD);
    reset();
}

void Leslie::reset()
{
    lp1.reset(); lp2.reset(); hp1.reset(); hp2.reset(); hornPeak.reset(); hornTop.reset(); drumBody.reset();
    hornLine.reset(); drumLine.reset();
    for (auto& r : pathLp) for (auto& v : r) v = 0;
    drumLp[0] = drumLp[1] = 0;
    primed = false;
}

void Leslie::process (const float* in, float* L, float* R, int n)
{
    // target speeds (Hz of rotation) and the inertia of each rotor
    const double hT = P.speed == 1 ? 6.75 : (P.speed == 0 ? 0.83 : 0.0);
    const double dT = P.speed == 1 ? 5.80 : (P.speed == 0 ? 0.67 : 0.0);
    // the 122's rotors reach speed in about 1 s (horn) and 4.5 s (drum), and run down a little slower: a time
    // constant of a third of that, the motor pulling against the rotor's inertia
    const double hTau = hT > hornSpeed ? 0.35 : (P.speed == 2 ? 0.5 : 0.45);
    const double dTau = dT > drumSpeed ? 1.5 : 1.8;
    const double hk = 1 - std::exp (-1.0 / (hTau * fs)), dk = 1 - std::exp (-1.0 / (dTau * fs));
    const float sm = (float) std::exp (-1.0 / (0.03 * fs));
    const float onT = P.on ? 1.0f : 0.0f;
    const float sprT = clampf (P.spread, 0, 1), balT = clampf (P.balance, -1, 1);
    const double drumFcA = std::exp (-kTwoPi * 700.0 / fs);
    if (! primed)
    {
        // a fresh instance (or a patch loaded in silence) starts with the cabinet as set, rotors at speed
        onMix = onT; spreadNow = sprT; balNow = balT; hornSpeed = hT; drumSpeed = dT; primed = true;
    }

    for (int i = 0; i < n; ++i)
    {
        hornSpeed += (hT - hornSpeed) * hk;
        drumSpeed += (dT - drumSpeed) * dk;
        hornTh += kTwoPi * hornSpeed / fs; if (hornTh > kTwoPi) hornTh -= kTwoPi;
        drumTh += kTwoPi * drumSpeed / fs; if (drumTh > kTwoPi) drumTh -= kTwoPi;
        onMix = onT + sm * (onMix - onT);
        spreadNow = sprT + sm * (spreadNow - sprT);
        balNow = balT + sm * (balNow - balT);

        const float x = in[i];
        const float lo = drumBody.tick (lp2.tick (lp1.tick (x)));
        const float hi = hornTop.tick (hornPeak.tick (hp2.tick (hp1.tick (x))));
        hornLine.push (hi);
        drumLine.push (lo);

        float out[2];
        for (int m = 0; m < 2; ++m)
        {
            const double phi = (m == 0 ? -1.0 : 1.0) * spreadNow * kPi * 0.5;
            float h = 0;
            for (int k = 0; k < 3; ++k)
            {
                const double rel = hornTh - phi + kPathOff[k];
                const double cr = std::cos (rel);
                const double d = std::sqrt (kMicD * kMicD + kHornR * kHornR - 2 * kMicD * kHornR * cr) + kPathExtra[k];
                const float facing = (float) std::pow (0.5 + 0.5 * cr, 1.4);
                const float s = hornLine.read (d / kC * fs);
                const float a = (float) std::exp (-kTwoPi * (1800.0 + 10000.0 * facing) / fs);
                float& z = pathLp[m][k];
                z = s + a * (z - s);
                h += kPathGain[k] * (0.3f + 0.7f * facing) * z;
            }
            const double rel = drumTh - phi, cr = std::cos (rel);
            const double d = std::sqrt (kMicD * kMicD + kDrumR * kDrumR - 2 * kMicD * kDrumR * cr);
            const float s = drumLine.read (d / kC * fs);
            float& z = drumLp[m];
            z = s + (float) drumFcA * (z - s);
            const float facing = (float) (0.5 + 0.5 * cr);
            const float dr = (0.55f + 0.45f * facing) * (0.6f * s + 0.4f * z);
            const float hg = balNow < 0 ? 1 + balNow : 1.0f, dg = balNow > 0 ? 1 - balNow : 1.0f;
            //  make-up, measured (test/levelprobe.cpp, 2026-12-11): the horn beams away from the microphones half the
            //  time and the drum's baffle loses a little, so switching the Leslie on cost 2-3 dB (the owner heard it on the
            //  Vox). With these, LESLIE on keeps the organ's loudness within about a decibel.
            out[m] = 1.8f * hg * h + 1.12f * dg * dr;
        }
        L[i] = onMix * out[0] + (1 - onMix) * x;
        R[i] = onMix * out[1] + (1 - onMix) * x;
    }
    for (auto& r : pathLp) for (auto& v : r) v = undenorm (v);
    drumLp[0] = undenorm (drumLp[0]); drumLp[1] = undenorm (drumLp[1]);
}

// ---------------------------------------------------------------------------------------------------- the spring
namespace { inline float softClip2 (float x) { const float a = std::fabs (x); if (a <= 1.0f) return x;
    const float y = 1.0f + std::tanh (a - 1.0f); return x < 0 ? -y : y; } }

void SpringReverb::Spring::prepare (double fs, float ms, int stagesAt48k, float coef)
{
    delay = std::max (4, (int) (ms * 0.001 * fs));
    line.prepare (delay + 16);
    nAp = std::min (MAX_AP, std::max (12, (int) std::lround (stagesAt48k * fs / 48000.0)));
    apA = coef;
    hpA = 1.0f - (float) std::exp (-kTwoPi * 70.0 / fs);
    reset();
}

void SpringReverb::Spring::reset() { line.reset(); for (float& z : apz) z = 0; lpZ = hpZ = last = 0; }

float SpringReverb::Spring::tick (float x, float fb)
{
    line.push (softClip2 (x + fb * last));
    float y = line.read (delay);
    for (int i = 0; i < nAp; ++i)
    {
        const float out = -apA * y + apz[i];
        apz[i] = y + apA * out;
        y = out;
    }
    lpZ += (y - lpZ) * lpA; y = lpZ;          // the transducers' band
    hpZ += (y - hpZ) * hpA; y -= hpZ;
    last = y;
    return y;
}

void SpringReverb::prepare (double sampleRate)
{
    fs = sampleRate;
    sp[0].prepare (fs, 41.0f, 60, 0.74f);
    sp[1].prepare (fs, 47.5f, 52, 0.70f);
    sp[2].prepare (fs, 56.0f, 68, 0.77f);
    d1 = (int) (0.0037 * fs); d2 = (int) (0.0059 * fs);
    dif1.prepare (d1 + 4); dif2.prepare (d2 + 4);
    setParams (dwell, (toneHz - 1500.0f) / 5500.0f, mixT);
    reset();
}

void SpringReverb::reset() { for (auto& s : sp) s.reset(); dif1.reset(); dif2.reset(); tail = 0; mixNow = mixT; }

void SpringReverb::setParams (float dw, float tone, float mix)
{
    dwell = clampf (dw, 0, 1);
    toneHz = 1500.0f + 5500.0f * clampf (tone, 0, 1);
    mixT = clampf (mix, 0, 1);
    const float a = 1.0f - (float) std::exp (-kTwoPi * toneHz / fs);
    for (auto& s : sp) s.lpA = a;
}

void SpringReverb::process (float* L, float* R, int n)
{
    if (mixT < 1e-4f && mixNow < 1e-4f && std::fabs (tail) < 1e-6f) { mixNow = mixT; return; }
    const float fb = 0.5f + 0.47f * dwell;
    const float sm = (float) std::exp (-1.0 / (0.02 * fs));
    float t = 0;
    for (int i = 0; i < n; ++i)
    {
        mixNow = mixT + sm * (mixNow - mixT);
        float x = 0.5f * (L[i] + R[i]);
        // two short allpasses: the splash of the transducer hitting the springs
        { const float d = dif1.read (d1); const float u = x - 0.5f * d; dif1.push (u); x = d + 0.5f * u; }
        { const float d = dif2.read (d2); const float u = x - 0.5f * d; dif2.push (u); x = d + 0.5f * u; }
        const float s0 = sp[0].tick (x, fb), s1 = sp[1].tick (x, fb), s2 = sp[2].tick (x, fb);
        const float wl = (0.7f * s0 + 0.5f * s1 + 0.25f * s2) * 0.9f;
        const float wr = (0.25f * s0 + 0.5f * s1 + 0.7f * s2) * 0.9f;
        L[i] = L[i] * (1.0f - 0.3f * mixNow) + wl * mixNow;
        R[i] = R[i] * (1.0f - 0.3f * mixNow) + wr * mixNow;
        t = std::max (t, std::fabs (s0));
    }
    tail = t;
    for (auto& s : sp) { s.last = undenorm (s.last); s.lpZ = undenorm (s.lpZ); s.hpZ = undenorm (s.hpZ); }
}

} // namespace od
