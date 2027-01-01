#pragma once
/*  The shared effects: the tempo-synced echo with a pitch step per repeat, and
    the room. Every note decides for itself how much it sends here. */
#include "Dsp.h"

namespace pd {

/*  Pitch step without a change of speed. Two readers, one heard; when the heard
    one has run out of its range the other starts a jump away, at the place that
    looks most like where the first one is (normalised correlation), and a 10 ms
    crossfade hands over. So the splices are joined in phase, which a fixed
    two-grain shifter does not do: that one trembles at the grain rate.          */
struct Shifter {
    static constexpr int TAPS = 16, PH = 512;
    std::vector<float> l, r, tab;
    int mask = 0, w = 0, fade = 0, fadeLen = 480, step = 1;
    double dA = 0, dB = 0, nominal = 0, lo = 0, hi = 0, jump = 0;
    float env = 0, sr = 48000; double since = 0;
    void prepare (double rate)
    {
        sr = (float) rate; int n = 1024; while (n < rate * 0.12) n *= 2;
        l.assign (n, 0); r.assign (n, 0); mask = n - 1;
        nominal = std::floor (rate * 0.024); lo = rate * 0.013; hi = rate * 0.037; jump = hi - lo; fadeLen = (int) (rate * 0.010);
        step = std::max (1, (int) (rate / 6000));
        tab.assign ((PH + 1) * TAPS, 0);
        auto i0 = [] (double x) { double s = 1, t = 1; for (int k = 1; k < 30; ++k) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; } return s; };
        for (int p = 0; p <= PH; ++p) {
            double sum = 0; const double fr = (double) p / PH;
            for (int k = 0; k < TAPS; ++k) {
                const double x = k - (TAPS / 2 - 1) - fr, u = x / (TAPS / 2);
                double v = std::fabs (x) < 1e-9 ? 1.0 : std::sin (3.141592653589793 * x) / (3.141592653589793 * x);
                v *= std::fabs (u) >= 1 ? 0 : i0 (7.0 * std::sqrt (1 - u * u)) / i0 (7.0);
                tab[p * TAPS + k] = (float) v; sum += v;
            }
            for (int k = 0; k < TAPS; ++k) tab[p * TAPS + k] = (float) (tab[p * TAPS + k] / sum);
        }
        reset();
    }
    void reset() { std::fill (l.begin(), l.end(), 0.f); std::fill (r.begin(), r.end(), 0.f); w = 0; fade = 0; dA = dB = nominal; env = 0; since = 0; }
    inline void read (double d, float& a, float& b) const
    {
        const double pos = (double) w - d; const double fl = std::floor (pos);
        const int i = (int) fl; const float* t = &tab[(int) ((pos - fl) * PH + 0.5) * TAPS];
        float sa = 0, sb = 0;
        for (int k = 0; k < TAPS; ++k) { const int j = (i + k - (TAPS / 2 - 1)) & mask; sa += l[j] * t[k]; sb += r[j] * t[k]; }
        a = sa; b = sb;
    }
    double match (double from, double to) const
    {
        const int half = (int) (sr * 0.005), range = (int) (sr * 0.006);
        auto corr = [&] (int d1) {
            const int p0 = w - (int) from, p1 = w - d1; double xy = 0, yy = 1e-12;
            for (int j = -half; j < half; j += step) {
                const float x = l[(p0 + j) & mask] + r[(p0 + j) & mask], y = l[(p1 + j) & mask] + r[(p1 + j) & mask];
                xy += (double) x * y; yy += (double) y * y;
            }
            return xy / std::sqrt (yy);
        };
        int best = (int) to; double bc = corr (best);
        for (int o = -range; o <= range; o += step) { const double c = corr ((int) to + o); if (c > bc) { bc = c; best = (int) to + o; } }
        const int mid = best;
        for (int o = -step + 1; o < step; ++o) { const double c = corr (mid + o); if (c > bc) { bc = c; best = mid + o; } }
        //  between the samples: a parabola through the top three
        const double a = corr (best - 1), c = corr (best + 1), q = a - 2 * bc + c;
        return best + (std::fabs (q) > 1e-12 && bc > a && bc > c ? 0.5 * (a - c) / q : 0.0) + (from - std::floor (from));
    }
    inline void process (float xl, float xr, double ratio, float& yl, float& yr)
    {
        l[w & mask] = xl; r[w & mask] = xr; ++w;
        const float mag = std::fabs (xl) + std::fabs (xr);
        //  a new sound out of silence starts at the nominal delay, so its first moment is on time
        if (mag > 1e-3f && env < 2e-4f && fade == 0) { dA = nominal * ratio; since = 0; }
        ++since;
        env = std::max (mag, env * 0.9995f);
        dA += 1.0 - ratio;
        read (dA, yl, yr);
        if (fade > 0) {
            dB += 1.0 - ratio;
            float bl, br; read (dB, bl, br);
            const float g = (float) fade / (float) fadeLen;
            yl = bl + (yl - bl) * g; yr = br + (yr - br) * g;
            if (--fade == 0) dA = dB;
        }
        else if ((ratio > 1.0 && dA < lo) || (ratio < 1.0 && dA > hi)) {
            //  never back to before the sound began: that would cut a hole into its first moments
            const double room = since - sr * 0.0115, to = ratio > 1.0 ? (room > dA + 0.15 * jump ? std::min (dA + jump, room) : dA + jump) : dA - jump;
            dB = match (dA, to);
            fade = fadeLen;
        }
    }
};

struct Echo {
    std::vector<float> l, r; int mask = 0, w = 0, tA = 1, tB = 1, fade = 0, fadeLen = 1;
    Shifter sh; Biquad2 hp, lp, lp2; double sr = 48000, driftPh = 0;
    float outL = 0, outR = 0; int kind = 0; float stepMix = 0; bool fresh = true;
    void prepare (double rate)
    {
        sr = rate; int n = 1024; while (n < rate * 4.2) n *= 2;
        l.assign (n, 0); r.assign (n, 0); mask = n - 1; fadeLen = (int) (rate * 0.06); sh.prepare (rate); reset();
    }
    void reset() { std::fill (l.begin(), l.end(), 0.f); std::fill (r.begin(), r.end(), 0.f); w = 0; fade = 0; tA = tB = 1; fresh = true; stepMix = 0; kind = 0; sh.reset(); hp.reset(); lp.reset(); lp2.reset(); driftPh = 0; }
    void setTime (double seconds, bool snap)
    {
        const int t = std::min (mask - 64, std::max ((int) (sr * 0.03), (int) (seconds * sr + 0.5)));
        if (snap) { tA = tB = t; fade = 0; }
        else if (fade == 0 && t != tA) { tB = t; fade = fadeLen; }
    }
    void setFilters (float low, float high, int stepKind)
    {
        hp.hp (low, 0.62, sr); lp.lp (high, 0.62, sr);
        lp2.lp ((stepKind == 1 || stepKind == 3) ? std::min (0.21 * sr, 10000.0) : 0.45 * sr, 0.62, sr);
    }
    inline void rd (int back, float& a, float& b) const
    {
        const float g = fade ? smooth01 ((float) fade / (float) fadeLen) : 1.f;
        a = l[(w - tA + back) & mask]; b = r[(w - tA + back) & mask];
        if (fade) { a = a * g + (1 - g) * l[(w - tB + back) & mask]; b = b * g + (1 - g) * r[(w - tB + back) & mask]; }
    }
    //  stepKind as ECHO STEP. fb below 1 and every element of the loop at or below unity: it always dies.
    inline void process (float inL, float inR, float fb, float cross, int stepKind, float& yl, float& yr)
    {
        rd (0, yl, yr);
        float fl = yl, fr = yr;
        if (fresh) { fresh = false; kind = stepKind; stepMix = kind ? 1.f : 0.f; }
        if (kind != stepKind) { stepMix -= 1.f / (0.02f * (float) sr); if (stepMix <= 0 || kind == 0) { stepMix = 0; kind = stepKind; sh.reset(); } } else if (kind && stepMix < 1) stepMix = std::min (1.f, stepMix + 1.f / (0.02f * (float) sr));
        if (kind) {
            static const double RT[6] = { 1.0, 2.0, 0.5, 1.4983070768766815, 0.6674199270850172, 1.0 };
            double ratio = RT[kind];
            if (kind == 5) { driftPh += 0.37 / sr; if (driftPh > 1) driftPh -= 1; ratio = 1.0 + 0.0055 * (double) fsin1 ((float) driftPh) + 0.0021; }
            float a, b; rd ((int) sh.nominal, a, b); sh.process (a, b, ratio, fl, fr); if (stepMix < 1) { fl = yl + (fl - yl) * stepMix; fr = yr + (fr - yr) * stepMix; }
        }
        const float cl = fl + (fr - fl) * cross, cr = fr + (fl - fr) * cross;
        const float mid = 0.7071f * (inL + inR);
        float wl = inL + (mid - inL) * cross + fb * cl, wr = inR * (1 - cross) + fb * cr;
        wl = lp2.tick (0, lp.tick (0, hp.tick (0, wl))); wr = lp2.tick (1, lp.tick (1, hp.tick (1, wr)));
        wl = wl / std::sqrt (1.f + 0.12f * wl * wl); wr = wr / std::sqrt (1.f + 0.12f * wr * wr);
        l[w & mask] = wl; r[w & mask] = wr; ++w;
        if (fade && --fade == 0) tA = tB;
    }
};

/*  The room: 16 delay lines through a Hadamard matrix, an allpass inside every
    line, two chains of allpasses in front. Lengths are whole samples, so no pass
    loses treble to interpolation. The modes are kept moving by slowly turning
    pairs of lines into each other (an orthogonal, lossless change of the matrix)
    instead of by modulating delays.                                            */
struct Space {
    static constexpr int N = 16;
    std::vector<float> line, ap; std::vector<float> dif[2], pre[2];
    int lm = 0, am = 0, dm = 0, pm = 0, w = 0, preLen = 0, preB = 0, preFade = 0;
    int LA[N], LB[N], AL[N], AB[N], DA_[12], DB_[12]; float normNow = -1; int fade = 0, fadeLen = 1; float sizeNow = -1, sizeB = -1;
    alignas (16) float z[N], gLo[N], hHi[N]; float apg = 0.55f, dampA = 0.3f, norm = 1;
    alignas (16) float c[8], s[8], dc[8], ds[8]; double ang[8]; int tick = 0;
    double sr = 48000, difK = 1; Shifter oct; bool octOn = false; Biquad2 inHp, octLp;
    void prepare (double rate)
    {
        sr = rate;
        auto p2 = [] (double n) { int k = 256; while (k < n) k *= 2; return k; };
        const int a = p2 (rate * 0.27), b = p2 (rate * 0.026), d = p2 (rate * 0.036), e = p2 (rate * 0.21);
        line.assign ((size_t) a * N, 0); lm = a - 1; ap.assign ((size_t) b * N, 0); am = b - 1;
        for (int i = 0; i < 2; ++i) { dif[i].assign ((size_t) d * 6, 0); pre[i].assign (e, 0); }
        dm = d - 1; pm = e - 1; fadeLen = (int) (rate * 0.08); oct.prepare (rate);
        inHp.hp (90, 0.7, rate); octLp.lp (std::min (0.2 * rate, 9000.0), 0.6, rate);
        dampA = 1.f - (float) std::exp (-6.2831853 * 3200.0 / rate);
        reset();
    }
    void reset()
    {
        std::fill (line.begin(), line.end(), 0.f); std::fill (ap.begin(), ap.end(), 0.f);
        for (int i = 0; i < 2; ++i) { std::fill (dif[i].begin(), dif[i].end(), 0.f); std::fill (pre[i].begin(), pre[i].end(), 0.f); }
        std::memset (z, 0, sizeof z); w = 0; tick = 0; fade = 0; sizeNow = -1; oct.reset(); inHp.reset(); octLp.reset();
        for (int i = 0; i < 8; ++i) { ang[i] = 0.8 * i; c[i] = 1; s[i] = 0; dc[i] = ds[i] = 0; }
    }
    static int len (int i, float size, double sr)
    {
        static const double ms[N] = { 31.3, 34.9, 38.3, 41.9, 46.7, 50.9, 55.1, 60.7, 66.1, 71.9, 78.7, 85.3, 93.1, 101.9, 111.7, 122.9 };
        const double k = 0.42 * std::pow (4.5, size);                 // 0.42 .. 1.9
        return (int) (ms[i] * k * 0.001 * sr) | 1;
    }
    void set (float size, float decay, float tone, float preMs)
    {
        const int want = (int) (preMs * 0.001 * sr); if (sizeNow < 0) { preLen = preB = want; preFade = 0; } else if (preFade == 0 && want != preLen) { preB = want; preFade = fadeLen / 4; }
        static const int DL[12] = { 67, 109, 191, 283, 419, 587, 73, 113, 179, 307, 397, 557 };
        const bool first = sizeNow < 0; const auto dl = [&] (int i, float z) { return (int) (DL[i] * (sr / 48000.0 * (0.60 + 1.0 * z))); };
        const auto al = [&] (int i, float z) { return std::min (am - 1, (int) (sr * 0.001 * (3.1 + 1.13 * ((i * 7) % 16)) * (0.35 + 0.75 * z)) | 1); };
        if (first) { for (int i = 0; i < N; ++i) AL[i] = AB[i] = al (i, size); for (int i = 0; i < 12; ++i) DA_[i] = DB_[i] = dl (i, size); }
        if (sizeNow < 0) { sizeNow = size; for (int i = 0; i < N; ++i) LA[i] = LB[i] = len (i, size, sr); }
        else if (fade == 0 && std::fabs (size - sizeNow) > 0.004f) { sizeB = size; for (int i = 0; i < N; ++i) { LB[i] = len (i, size, sr); AB[i] = al (i, size); } for (int i = 0; i < 12; ++i) DB_[i] = dl (i, size); fade = fadeLen; }
        apg = 0.62f * std::min (1.f, 0.35f + decay * 0.9f);
        const double hiT = decay * (0.10 + 0.85 * tone); double e = 0;
        for (int i = 0; i < N; ++i) {
            const double t = fade ? LB[i] + AB[i] : LA[i] + AL[i];
            const double lo = std::pow (10.0, -3.0 * t / (decay * sr)), hi = std::pow (10.0, -3.0 * t / (hiT * sr));
            gLo[i] = (float) lo; hHi[i] = (float) (hi / lo); e += lo * lo;
        }
        //  a long room keeps more of what it is given; half of that is taken back
        norm = (float) (1.15 * std::pow (std::max (1e-6, 1.0 - e / N), 0.42)); if (first) normNow = norm;
    }
    inline float apf (std::vector<float>& b, int k, int L, int L2, float fg, float g, float x)
    {
        float* p = b.data() + (size_t) k * (dm + 1);
        float d = p[(w - L) & dm]; if (fade) d = d * fg + (1 - fg) * p[(w - L2) & dm]; const float v = x - g * d; p[w & dm] = v; return d + g * v;
    }
    inline void process (float inL, float inR, float shim, float& yl, float& yr)
    {
        inL = inHp.tick (0, inL); inR = inHp.tick (1, inR);
        if (shim <= 0.0005f) octOn = false;
        else {
            if (! octOn) { octOn = true; oct.reset(); octLp.reset(); }          // what it still holds is from the last time it was on
            //  the octave is made from what goes in, not inside the loop: nothing to run away
            float a, b; oct.process (octLp.tick (0, inL), octLp.tick (1, inR), 2.0, a, b);
            inL = inL * (1 - 0.6f * shim) + shim * 1.1f * a; inR = inR * (1 - 0.6f * shim) + shim * 1.1f * b;
        }
        pre[0][w & pm] = inL; pre[1][w & pm] = inR;
        float a = pre[0][(w - preLen) & pm], b = pre[1][(w - preLen) & pm]; normNow += (norm - normNow) * 0.002f; if (std::fabs (norm - normNow) < 1e-6f) normNow = norm;
        if (preFade) { const float h = (float) preFade / (float) (fadeLen / 4); a = a * h + (1 - h) * pre[0][(w - preB) & pm]; b = b * h + (1 - h) * pre[1][(w - preB) & pm]; if (--preFade == 0) preLen = preB; }
        const float fg = fade ? (float) fade / (float) fadeLen : 1.f;
        for (int i = 0; i < 6; ++i) { a = apf (dif[0], i, DA_[i], DB_[i], fg, 0.68f, a); b = apf (dif[1], i, DA_[i + 6], DB_[i + 6], fg, 0.68f, b); }

        if ((tick++ & 31) == 0)
            for (int i = 0; i < 8; ++i) {
                static const double RATE[8] = { 0.113, 0.171, 0.229, 0.307, 0.139, 0.257, 0.193, 0.351 };
                ang[i] += 32.0 * RATE[i] / sr; if (ang[i] > 1) ang[i] -= 1;
                const float th = 0.13f * fsin1 ((float) ang[i]);       // turns
                const float nc = fsin1 (th + 0.25f), ns = fsin1 (th);
                dc[i] = (nc - c[i]) / 32.f; ds[i] = (ns - s[i]) / 32.f;
            }

        alignas (16) float x[N];
        for (int i = 0; i < N; ++i) {
            float v = line[(size_t) ((w - LA[i]) & lm) * N + i];
            if (fade) v = v * fg + (1 - fg) * line[(size_t) ((w - LB[i]) & lm) * N + i];
            x[i] = v;
        }
        alignas (16) float dd[N];
        for (int i = 0; i < N; ++i) { dd[i] = ap[(size_t) ((w - AL[i]) & am) * N + i]; if (fade) dd[i] = dd[i] * fg + (1 - fg) * ap[(size_t) ((w - AB[i]) & am) * N + i]; }
        float* apw = &ap[(size_t) (w & am) * N];
        const V4 G = v1 (apg), DA = v1 (dampA);
        V4 q[4];
        for (int i = 0; i < 4; ++i) {
            const V4 d = _mm_load_ps (dd + 4 * i), v = sub (_mm_load_ps (x + 4 * i), mul (G, d));
            _mm_storeu_ps (apw + 4 * i, v);
            const V4 y = mad (G, v, d);
            V4 zz = _mm_load_ps (z + 4 * i); zz = mad (DA, sub (y, zz), zz); _mm_store_ps (z + 4 * i, zz);
            const V4 h = _mm_load_ps (hHi + 4 * i);
            q[i] = mul (_mm_load_ps (gLo + 4 * i), mad (h, sub (y, zz), zz));
        }
        for (int i = 0; i < 2; ++i) {
            V4 cc = add (_mm_load_ps (c + 4 * i), _mm_load_ps (dc + 4 * i)), ss = add (_mm_load_ps (s + 4 * i), _mm_load_ps (ds + 4 * i));
            _mm_store_ps (c + 4 * i, cc); _mm_store_ps (s + 4 * i, ss);
            const V4 u = q[i], v = q[i + 2];
            q[i] = sub (mul (cc, u), mul (ss, v)); q[i + 2] = mad (ss, u, mul (cc, v));
        }
        //  out, before the matrix: two orthogonal sign patterns
        const V4 m0 = _mm_setr_ps (1, -1, 1, -1), m1 = _mm_setr_ps (1, 1, -1, -1);
        //  and the front chains directly, so that a vast room answers at once
        yl = 0.22f * a + normNow * hsum (add (mul (m0, add (q[0], q[2])), mul (m1, sub (q[1], q[3]))));
        yr = 0.22f * b + normNow * hsum (add (mul (m1, add (q[0], q[2])), mul (m0, sub (q[3], q[1]))));

        V4 a0 = add (q[0], q[1]), a1 = sub (q[0], q[1]), a2 = add (q[2], q[3]), a3 = sub (q[2], q[3]);
        q[0] = add (a0, a2); q[1] = add (a1, a3); q[2] = sub (a0, a2); q[3] = sub (a1, a3);
        _MM_TRANSPOSE4_PS (q[0], q[1], q[2], q[3]);
        a0 = add (q[0], q[1]); a1 = sub (q[0], q[1]); a2 = add (q[2], q[3]); a3 = sub (q[2], q[3]);
        const V4 qt = v1 (0.25f), in = _mm_setr_ps (a * 0.5f, b * 0.5f, -a * 0.5f, b * 0.5f);
        float* lw = &line[(size_t) (w & lm) * N];
        _mm_storeu_ps (lw,      mad (add (a0, a2), qt, in));
        _mm_storeu_ps (lw + 4,  mad (add (a1, a3), qt, in));
        _mm_storeu_ps (lw + 8,  sub (mul (sub (a0, a2), qt), in));
        _mm_storeu_ps (lw + 12, mad (sub (a1, a3), qt, in));
        ++w;
        if (fade && --fade == 0) { for (int i = 0; i < N; ++i) { LA[i] = LB[i]; AL[i] = AB[i]; } for (int i = 0; i < 12; ++i) DA_[i] = DB_[i]; sizeNow = sizeB; }
    }
};

/*  RIFT, the reversed room, live.

    A reversed room is diffuse noise that grows until the moment of the hit. So the
    first B samples of an event (43 ms at 48 kHz) are taken, convolved block by block
    with such noise, and the growing is done on the way out, by the time that is left
    until the line. Nothing is rendered ahead, the length can be anything, and a
    change of tempo only changes how fast the rest grows. It does not matter how long
    the event itself lasts: only its first moment is used, and the swell goes on
    alone when the event is over.                                                 */
struct Rift {
    static constexpr int RUNS = 8, PARTS = 24;
    struct Run {
        int state = 0;                        // 0 free, 1 taking, 2 sounding
        int owner = 0, got = 0, tries = 0, pos = 0, k = 0; uint32_t seed = 1; double line = 0, total = 1; float level = 0, kill = 1, killStep = 0, even = 0;
        std::vector<float> in, xr, xi, tail, out; float z[2][2] = {}; double grid = 1;
    };
    Run run[RUNS]; int B = 2048, N = 4096; std::vector<float> hr, hi, cs, sn, wr, wi; std::vector<int> rev; double sr = 48000;
    void fft (float* re, float* im, bool inv) const
    {
        for (int i = 0; i < N; ++i) if (i < rev[i]) { std::swap (re[i], re[rev[i]]); std::swap (im[i], im[rev[i]]); }
        for (int l = 2; l <= N; l <<= 1) { const int h = l / 2, st = N / l; for (int i = 0; i < N; i += l) for (int k = 0; k < h; ++k) {
            const float c = cs[k * st], s = inv ? sn[k * st] : -sn[k * st], a = re[i + k + h] * c - im[i + k + h] * s, b = re[i + k + h] * s + im[i + k + h] * c;
            re[i + k + h] = re[i + k] - a; im[i + k + h] = im[i + k] - b; re[i + k] += a; im[i + k] += b; } }
    }
    void prepare (double rate)
    {
        sr = rate; B = 1024; while (B < rate * 0.034) B *= 2; N = 2 * B;
        cs.resize (N / 2); sn.resize (N / 2); for (int i = 0; i < N / 2; ++i) { cs[i] = (float) std::cos (6.283185307179586 * i / N); sn[i] = (float) std::sin (6.283185307179586 * i / N); }
        rev.assign (N, 0); for (int i = 1, j = 0; i < N; ++i) { int b = N >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; rev[i] = j; }
        wr.assign (N, 0); wi.assign (N, 0); hr.assign ((size_t) N * PARTS, 0); hi = hr; Rng g; g.seed (0x51F7u);
        for (int p = 0; p < PARTS; ++p) {
            float* a = &hr[(size_t) p * N]; float* b = &hi[(size_t) p * N];
            for (int i = 0; i < B; ++i) { const float m = g.b(); a[i] = (0.35f * m + g.b()) / std::sqrt ((float) B); b[i] = (0.35f * m + g.b()) / std::sqrt ((float) B); }
            fft (a, b, false);
        }
        for (Run& r : run) { r.in.assign (B, 0); r.xr.assign (N, 0); r.xi.assign (N, 0); r.tail.assign ((size_t) B * 2, 0); r.out.assign ((size_t) B * 2, 0); }
        reset();
    }
    void reset() { for (Run& r : run) r.state = 0; }
    int begin (int owner, double lineBeat, double samplesLeft, float level, uint32_t seed)
    {
        int j = -1; double most = -1; for (int i = 0; i < RUNS; ++i) { if (run[i].state == 0) { j = i; break; } if (run[i].state == 1) continue; if (run[i].total > most) { most = run[i].total; j = i; } }
        if (j < 0) return -1;
        Run& r = run[j]; r.state = 1; r.owner = owner; r.got = r.tries = r.pos = r.k = 0; r.line = lineBeat; r.total = std::max (1.0, samplesLeft); r.level = level; r.seed = seed; r.kill = 1; r.killStep = r.even = 0; std::memset (r.z, 0, sizeof r.z);
        std::fill (r.tail.begin(), r.tail.end(), 0.f); return j;
    }
    void take (int j, int owner, float x)
    {
        Run& r = run[j]; if (r.state != 1 || r.owner != owner) return;
        r.in[r.got++] = x; if (r.got < B) return;
        double e = 0; for (float v : r.in) e += (double) v * v;
        if (e < 1e-6 * B && r.tries < 12) { ++r.tries; r.got = 0; return; }      // nothing yet: a slow front, or a gap
        const float g = (float) (1.0 / std::sqrt (e + 1e-9)), f = 1.f / (float) (B / 16);
        for (int i = 0; i < B; ++i) { const float w = std::min (1.f, std::min ((float) (i + 1) * f * 4, (float) (B - i) * f)); r.xr[i] = g * w * r.in[i]; r.xi[i] = 0; }
        std::fill (r.xr.begin() + B, r.xr.end(), 0.f); std::fill (r.xi.begin() + B, r.xi.end(), 0.f);
        fft (r.xr.data(), r.xi.data(), false); r.state = 2; r.pos = B;
    }
    //  the event was over before B samples: the rest is silence
    void finish (int j, int owner) { if (run[j].state == 1 && run[j].owner == owner) { if (run[j].got == 0 && run[j].tries == 0) run[j].state = 0; else { run[j].tries = 99; while (run[j].state == 1) take (j, owner, 0.f); } } }
    void block (Run& r)
    {
        const int p = (int) (hash32 (r.seed, 5, (uint32_t) r.k++) % PARTS); const float* a = &hr[(size_t) p * N]; const float* b = &hi[(size_t) p * N];
        const float nn = std::sqrt ((float) B) / (float) N;
        for (int i = 0; i < N; ++i) { wr[i] = (r.xr[i] * a[i] - r.xi[i] * b[i]) * nn; wi[i] = (r.xr[i] * b[i] + r.xi[i] * a[i]) * nn; }
        fft (wr.data(), wi.data(), true);
        for (int i = 0; i < B; ++i) { r.out[2 * i] = wr[i] + r.tail[2 * i]; r.out[2 * i + 1] = wi[i] + r.tail[2 * i + 1]; r.tail[2 * i] = wr[B + i]; r.tail[2 * i + 1] = wi[B + i]; }
        r.pos = 0;
    }
    bool busy() const { for (const Run& r : run) if (r.state) return true; return false; }
    void stop (float seconds) { for (Run& r : run) if (r.state == 1) r.state = 0; else if (r.state == 2) r.killStep = (float) (1.0 / (seconds * sr)); }
    //  beat and beats per sample at the first of n samples (at most one control step)
    void process (float* l, float* rr, int n, double beat, double bps)
    {
        for (Run& r : run) if (r.state == 2) {
            const double left0 = (r.line - beat) / bps;
            const auto env = [&] (double left) { const float q = clampf ((float) (left / r.total), 0, 1); return fexp2 (-7.3f * fpow (q, 0.72f) - 1.6f * (1.f - fexp2 (-(float) (std::max (0.0, left) / (0.040 * sr))))); };     // 44 dB, steepest at the end, and the last tenth of a second 10 dB more
            const float e0 = env (left0), e1 = env (left0 - n), q = clampf ((float) (left0 / r.total), 0, 1), a = 1.f - fexp2 (-9.0647f * std::min (14500.f, 14500.f * fexp2 (-4.6f * q)) / (float) sr);
            const float ek = 1.f - fexp2 (-1.4427f / (float) (0.012 * sr));       // a narrow burst makes noise that heaves; most of that is evened out, or the top could lie anywhere
            for (int i = 0; i < n; ++i) {
                if (r.pos >= B) block (r);
                const double left = left0 - i; float g = r.level * (e0 + (e1 - e0) * (float) i / (float) n);
                if (left < 0) g *= std::max (0.f, 1.f + (float) (left / (0.004 * sr)));
                r.kill -= r.killStep; if (r.kill <= 0 || left < -0.004 * sr) { r.state = 0; break; }
                for (int c = 0; c < 2; ++c) { r.z[c][0] += a * (r.out[2 * r.pos + c] - r.z[c][0]); r.z[c][1] += std::min (1.f, 1.6f * a) * (r.z[c][0] - r.z[c][1]); }
                const float pw = r.z[0][1] * r.z[0][1] + r.z[1][1] * r.z[1][1]; if (r.even == 0) r.even = std::max (pw, 1e-4f); r.even += ek * (pw - r.even);
                g *= r.kill * std::min (4.f, 1.f / std::sqrt (r.even + 0.03f));
                l[i] += g * r.z[0][1]; rr[i] += g * r.z[1][1]; ++r.pos;
            }
        }
    }
};

} // namespace pd
