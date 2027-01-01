#pragma once
/*  SYRE - the parts a voice is made of besides its own filter: the three filters taken over from Black Rider, the eight
    drive engines taken over from Battlestar Overdrive (copied and adapted here; nothing is shared between plug-ins),
    and the placing of a note around the listener.                                                                    */
#include <cmath>
#include <algorithm>
#include <cstring>

namespace sy3 {

inline float clampf (float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
inline float lerpf (float a, float b, float t) { return a + (b - a) * t; }
inline float ftanh (float x)
{
    x = clampf (x, -4.97f, 4.97f); const float x2 = x * x;
    return x * (135135.0f + x2 * (17325.0f + x2 * (378.0f + x2))) / (135135.0f + x2 * (62370.0f + x2 * (3150.0f + x2 * 28.0f)));
}

// ------------------------------------------------- GROWL and SCREAM (two poles, a clipper in the feedback)
struct Korg35 {
    float G = 0.1f, s1 = 0, s2 = 0, s3 = 0;
    void reset() { s1 = s2 = s3 = 0; }
    void setG (float g) { G = g / (1.0f + g); }
    static float clip (float x) { const float t = x > 0 ? x : x * 1.12f; const float y = ftanh (t); return x > 0 ? y : y / 1.12f; }
    float lowpass (float x, float K)
    {
        const float v1 = (x - s1) * G, a = v1 + s1; s1 = a + v1;
        const float oneG = 1.0f - G, den = 1.0f / (1.0f - G * K * oneG);
        float y = (G * a + oneG * s2 - G * K * oneG * s3) * den, u = a;
        for (int it = 0; it < 2; ++it) { const float hp = oneG * (y - s3); u = a + clip (K * hp); y = G * u + oneG * s2; }
        const float v2 = (u - s2) * G; s2 = y + v2;
        const float vh = (y - s3) * G, lp = vh + s3; s3 = lp + vh;
        return y;
    }
};
inline float k35K (float v)       { return 2.25f * std::pow (clampf (v, 0, 1), 0.9f); }
inline float k35Kscream (float v) { v = clampf (v, 0, 1); return v < 0.62f ? 2.0f * std::pow (v / 0.62f, 0.7f) : 2.0f + 0.9f * ((v - 0.62f) / 0.38f); }
//  The clipper takes a share of the loop and pulls a singing filter flat: the measured lift, in cents (Black Rider).
inline float k35Lift (float K) { const float c = K > 2.45f ? 17.0f + 78.0f * (K - 2.45f) : (K > 2.25f ? 6.0f + 55.0f * (K - 2.25f) : (K > 2.0f ? 24.0f * (K - 2.0f) : 0.0f)); return std::pow (2.0f, c / 1200.0f); }

// ------------------------------------------------- LADDER (four poles, transistor style, passband held)
struct MoogLadder {
    float s1 = 0, s2 = 0, s3 = 0, s4 = 0, G = 0.1f;
    void reset() { s1 = s2 = s3 = s4 = 0; }
    void setG (float g) { G = g / (1.0f + g); }
    float tick (float x, float k)
    {
        const float G2 = G * G, G4 = G2 * G2, oneG = 1.0f - G;
        const float S = G2 * G * oneG * s1 + G2 * oneG * s2 + G * oneG * s3 + oneG * s4;
        float u = x - k * (G4 * x + S) / (1.0f + k * G4);
        u = 1.3f * ftanh (u * (1.0f / 1.3f));
        auto stage = [this] (float in, float& s) { const float v = G * (in - s), y = v + s; s = y + v; return y; };
        auto soft = [] (float y) { return y * (1.0f - std::min (0.3f, y * y * 0.025f)); };
        const float y1 = soft (stage (u, s1)), y2 = soft (stage (y1, s2)), y3 = soft (stage (y2, s3));
        return stage (y3, s4) * (1.0f + k);
    }
};
inline float ladderR (float v) { return 1.12f * std::pow (clampf (v, 0, 1), 0.85f); }

// ------------------------------------------------- the eight drive engines
enum { E_IDLE, E_ION, E_PLASMA, E_AFTERBURNER, E_RAZOR, E_WARPFOLD, E_HYPERDRIVE, E_SUPERNOVA, NUM_ENGINES };
struct ShapeCo { float k = 1, a = 0, b = 0; };
inline float wavefold (float x) { x = 0.25f * x + 0.25f; return 4.0f * std::fabs (x - std::floor (x + 0.5f)) - 1.0f; }
inline ShapeCo engineCoeffs (int e, float drive)
{
    static const float driveMax[NUM_ENGINES] = { 10, 20, 14, 26, 24, 11, 8, 14 }, chr[NUM_ENGINES] = { 0.55f, 0.35f, 0.45f, 0.60f, 0.70f, 0.40f, 0.45f, 0.50f };
    ShapeCo c; e = std::min (NUM_ENGINES - 1, std::max (0, e)); c.k = 1.0f + clampf (drive, 0, 1) * driveMax[e]; c.a = chr[e];
    if (e == E_PLASMA) { c.a = 0.10f + (1.0f - chr[e]) * 0.85f; c.b = chr[e] * 0.6f; }
    if (e == E_AFTERBURNER) { c.a = 0.20f + chr[e] * 0.55f; c.b = 0.90f; }
    if (e == E_WARPFOLD) c.a = chr[e] * 0.9f;
    return c;
}
inline float shapeSample (int engine, float x, const ShapeCo& co, float& mem)
{
    const float u = x * co.k;
    switch (engine) {
        case E_IDLE: { const float t = u >= 0 ? std::tanh (u) : std::tanh (u * co.a) * (0.6f + 0.4f * co.a); const float c = clampf (u, -1, 1); return lerpf (1.5f * (c - c * c * c / 3.0f), t, 0.7f); }
        case E_ION: { const float soft = u / (1.0f + std::fabs (u)); return lerpf (soft * 1.6f, clampf (u, -1, 1), co.a); }
        case E_PLASMA: { const float t = std::tanh (u); mem += (t - mem) * co.a; return lerpf (t, mem, co.b); }
        case E_AFTERBURNER: return clampf (u, -co.b, co.a) / co.a;
        case E_RAZOR: return lerpf (std::tanh (u), clampf (u, -1, 1), co.a);
        case E_WARPFOLD: return wavefold (u + co.a) - wavefold (co.a);
        case E_HYPERDRIVE: {
            const float c = clampf (u, -1, 1), c2 = c * c, t2 = 2 * c2, t3 = c * (4 * c2 - 3), t4 = 8 * c2 * c2 - 8 * c2, t5 = c * (16 * c2 * c2 - 20 * c2 + 5);
            const float s = co.a * 3, w2 = std::max (0.0f, 1 - std::fabs (s)), w3 = std::max (0.0f, 1 - std::fabs (s - 1)), w4 = std::max (0.0f, 1 - std::fabs (s - 2)), w5 = std::max (0.0f, 1 - std::fabs (s - 3));
            return c * 0.35f + 0.9f * (w2 * t2 + w3 * t3 + w4 * t4 + w5 * t5) / (w2 + w3 + w4 + w5 + 1.0e-6f); }
        //  SUPERNOVA: the crush is a rounded staircase here (the same steps, without the edges that alias)
        case E_SUPERNOVA: { float y = wavefold (u); { const float q = y * 8.0f; y = (q - 0.92f * std::sin (6.2831853f * q) * 0.15915494f) * 0.125f; } y = clampf (y * 1.6f, -1, 1); return y * (1.0f - co.a * 0.5f) + co.a * 0.5f * std::sin (11.0f * y); }
        default: return x;
    }
}

// ------------------------------------------------- where a note is
/*  One mono signal (the part of a voice above the centred bass) to two ears or two loudspeakers.
    x: left -1 .. right +1;  y: behind -1 .. in front +1;  the listener is at 0,0 and looks towards +y.
    HEADPHONES: a round head (arrival time by Woodworth's formula, the shadow of the head as a first-order shelf per ear
    after Brown and Duda), with a duller, lower far ear and a darker sound from behind.
    SPEAKERS: level panning; behind is only duller and a little lower, since two loudspeakers cannot do more.
    Distance: level, air, one early reflection, and how much goes to the room.                                           */
struct Placer {
    enum { N = 4096 };
    float buf[N]; int w = 0;
    float lpL = 0, lpR = 0, airS = 0, air2 = 0, backL = 0, backR = 0, erS = 0;
    void reset() { std::memset (buf, 0, sizeof buf); w = 0; lpL = lpR = airS = air2 = backL = backR = erS = 0; }
    float tap (float delaySamples) const
    {
        const float rp = (float) w - 1.0f - delaySamples; const int i0 = (int) std::floor (rp); const float fr = rp - (float) i0;
        return buf[(i0 + 2 * N) & (N - 1)] * (1 - fr) + buf[(i0 + 1 + 2 * N) & (N - 1)] * fr;
    }
    //  Returns what goes to the room through *room.
    void tick (float in, float x, float y, bool headphones, float sr, float& L, float& R, float& room)
    {
        const float PIf = 3.14159265f, d = std::max (0.12f, std::sqrt (x * x + y * y)), az = std::atan2 (x, y), behind = std::max (0.0f, -std::cos (az));
        const float far = clampf ((d - 0.35f) / 1.05f, 0, 1);
        const float gDir = std::min (1.4f, std::pow (0.35f / d, 0.9f));
        const float aAir = 1 - std::exp (-2 * PIf * (18000.0f / (1 + 3.5f * std::max (0.0f, d - 0.35f))) / sr);
        airS += (in - airS) * aAir; const float s = airS * gDir;
        buf[w] = s; w = (w + 1) & (N - 1);
        const float a3k = 1 - std::exp (-2 * PIf * 3000.0f / sr);
        float l, r;
        if (headphones) {
            const float lat = std::asin (clampf (std::sin (az), -1, 1)), itd = 0.0875f / 343.0f * (lat + std::sin (lat)) * sr;   // + = the right ear first
            const float dl = tap (std::max (0.0f, itd)), dr = tap (std::max (0.0f, -itd));
            auto alpha = [] (float deg) { return 1.05f + 0.95f * std::cos (std::min (180.0f, deg) / 150.0f * 3.14159265f); };
            const float degR = std::fabs (az * 180 / PIf - 90), degL = std::fabs (az * 180 / PIf + 90);
            const float aSh = 1 - std::exp (-2 * PIf * 1250.0f / sr);
            lpL += (dl - lpL) * aSh; lpR += (dr - lpR) * aSh;
            const float aL = alpha (degL > 180 ? 360 - degL : degL), aR = alpha (degR > 180 ? 360 - degR : degR);
            l = aL * dl + (1 - aL) * lpL; r = aR * dr + (1 - aR) * lpR;
        } else {
            const float p = std::sin (az), th = (p + 1) * PIf / 4, dry = tap (0);
            l = 1.41421356f * std::cos (th) * dry; r = 1.41421356f * std::sin (th) * dry;
        }
        backL += (l - backL) * a3k; backR += (r - backR) * a3k;                     // from behind: darker and a little lower
        const float bb = behind * 0.7f;
        l = (l * (1 - bb) + backL * bb) * (1 - 0.2f * behind); r = (r * (1 - bb) + backR * bb) * (1 - 0.2f * behind);
        const float er = tap ((0.004f + 0.014f * d) * sr); erS += (er - erS) * a3k;   // one early reflection, from the other side
        const float eg = 0.18f * far, ep = clampf (-std::sin (az), -1, 1) * 0.5f + 0.5f;
        L = l + eg * (1 - ep) * erS; R = r + eg * ep * erS;
        air2 += (airS - air2) * aAir; room = air2 * 0.55f * (0.03f + 0.97f * far);     // close is dry; far goes to the room, darker still
    }
};

// ------------------------------------------------- a small room (four lines)
struct Room {
    enum { N = 8192 };
    float b[4][N]; int w = 0, len[4] = { 1117, 1423, 1783, 2011 }; float lp[4] = { 0, 0, 0, 0 }, g = 0.8f, damp = 0.4f;
    void prepare (float sr) { static const float ms[4] = { 23.3f, 29.7f, 37.1f, 41.9f }; for (int i = 0; i < 4; ++i) len[i] = std::min ((int) N - 1, (int) (ms[i] * 0.001f * sr));
        g = std::pow (10.0f, -3.0f * 0.033f / 0.7f); damp = 1 - std::exp (-2 * 3.14159265f * 3200.0f / sr); reset(); }
    void reset() { std::memset (b, 0, sizeof b); w = 0; lp[0] = lp[1] = lp[2] = lp[3] = 0; }
    void tick (float in, float& L, float& R)
    {
        float o[4], sum = 0;
        for (int i = 0; i < 4; ++i) { o[i] = b[i][(w - len[i] + N) & (N - 1)]; lp[i] += (o[i] - lp[i]) * damp; o[i] = lp[i]; sum += o[i]; }
        for (int i = 0; i < 4; ++i) b[i][w] = in + g * (o[i] - 0.5f * sum);
        w = (w + 1) & (N - 1);
        L = 0.8f * (o[0] - o[2]); R = 0.8f * (o[1] - o[3]);
    }
};

} // namespace sy3
