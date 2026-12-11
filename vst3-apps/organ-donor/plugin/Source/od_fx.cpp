// ORGAN DONOR - scanner vibrato, drive, Leslie. See od_fx.h.
#include "od_fx.h"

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
    reset();
    setDrive (amt);
}

void Drive::reset() { up1.clear(); up2.clear(); dn1.clear(); dn2.clear(); dcx = dcy = 0; }

void Drive::setDrive (float d)
{
    amt = clampf (d, 0, 1);
    g = 1.0f + 24.0f * amt * amt;
    bias = 0.22f * amt;
    tb = std::tanh (bias);
    const float ref = 0.25f;                       // level matched at this amplitude
    makeup = ref / (std::tanh (g * ref + bias) - tb);
}

void Drive::process (float* x, int n)
{
    const bool clean = amt < 1e-4f;
    for (int i = 0; i < n; ++i)
    {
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
        x[i] = (float) o;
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
            out[m] = 0.9f * (hg * h + dg * dr);
        }
        L[i] = onMix * out[0] + (1 - onMix) * x;
        R[i] = onMix * out[1] + (1 - onMix) * x;
    }
    for (auto& r : pathLp) for (auto& v : r) v = undenorm (v);
    drumLp[0] = undenorm (drumLp[0]); drumLp[1] = undenorm (drumLp[1]);
}

} // namespace od
