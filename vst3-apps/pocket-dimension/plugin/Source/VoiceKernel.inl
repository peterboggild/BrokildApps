/*  Everything that runs per voice. Compiled twice: plain (KernelSse.cpp) and for
    processors with AVX2 and FMA (KernelAvx.cpp); the engine picks one when it
    starts. The two differ in the last bits only.                              */
#include "Engine.h"
#include <type_traits>
namespace pd {
struct Limits { float lo[NUM_PARAMS + 8], hi[NUM_PARAMS + 8]; Limits() { for (int i = 0; i < NUM_PARAMS + 8; ++i) { lo[i] = i < NUM_PARAMS ? specs()[i].lo : 0; hi[i] = i < NUM_PARAMS ? specs()[i].hi : 0; } } };
static const Limits LIMITS;
#ifdef PD_BREAKABLE
extern int pdBreak;
#define PD_BRK(n) (pdBreak == (n))
#else
#define PD_BRK(n) false
#endif

static const float LOG2_440 = 8.78135971352466f;
static const float LIFE_MUL[NLIFE] = { 0.31f, 0.43f, 0.57f, 0.71f, 0.89f, 1.0f, 1.27f, 1.51f, 1.83f, 2.27f, 2.83f, 3.61f };
static inline double beatsOfLength (int i) { static const double b[10] = { 0, .125, .25, .5, 1, 2, 4, 8, 16, 32 }; return b[i]; }
static inline double beatsOfEcho (int i)   { static const double b[9] = { .125, .25, 1. / 3, .5, .75, 2. / 3, 1, 1.5, 2 }; return b[i]; }
static inline double beatsOfRipple (int i) { static const double b[9] = { 0, 1, .5, 1. / 3, .25, 1. / 6, .125, 1. / 12, .0625 }; return b[i]; }


static inline float look (const float* tab, float t)
{
    const float x = clampf (t, 0.f, 1.f) * CURVE_N; const int i = std::min ((int) x, CURVE_N - 1);
    return tab[i] + (tab[i + 1] - tab[i]) * (x - (float) i);
}

template <int A> float Engine::curveValT (int which, int shape, float bend, float t, uint32_t seed) const
{
    if (std::fabs (bend) > 0.001f && t > 0.f && t < 1.f) t = fpow (t, fexp2 (bend * 2.2f));
    if (shape < 6) return look (shapes().t[shape], t);
    if (shape == 7) return look (curves[which][curveIx[which].load (std::memory_order_acquire)].tab, t);
    //  SCATTER: levels and durations drawn from the key's own seed, the last level is home
    constexpr int S = 9; float a = 0; 
    float sum = 0, d[S]; for (int i = 0; i < S; ++i) { d[i] = 0.35f + hashU (seed, 700 + which, i) * 1.5f; sum += d[i]; }
    for (int i = 0; i < S; ++i) {
        const float w = d[i] / sum;
        if (t < a + w || i == S - 1) {
            const float now = i == S - 1 ? 0.f : hashB (seed, 800 + which, i), nx = i >= S - 2 ? 0.f : hashB (seed, 800 + which, i + 1);
            return lerp (now, nx, smooth01 (((t - a) / w - 0.6f) / 0.4f));
        }
        a += w;
    }
    return 0;
}

// ------------------------------------------------------------------ control: one voice
template <int A> void Engine::bankTickT (Voice& x, int which, float shape, float spread, float detune, const float* gp, float baseLog2, float indexBw,
                       float width, float edge, float lifeAmt, float syncAmt, float f1, float r21)
{
    Bank& b = x.b[which]; const float iN = 1.f / (float) (TICK * os * (x.fresh && which ? 1 : 2));     // each bank every second step, in turn
    if (! x.fresh) for (int i = 0; i < b.n; i += 4) {   // where the ramps were meant to end, without their rounding
        _mm_store_ps (b.ph + i, sub (_mm_load_ps (b.ph + i), vround (_mm_load_ps (b.ph + i))));
    }
    alignas (16) float tI[MAX_PART], tA[MAX_PART], sy[48 + 4];
    //  the spectrum between the five corners
    const float sp = clampf (shape, 0, 1) * 4.f; const int si = std::min (3, (int) sp); const float sf = sp - (float) si;
    const float* cA = b.corner[si]; const float* cB = b.corner[si + 1]; const V4 vsf = v1 (sf);
    const float ex = spread >= 0 ? 0.42f * spread : 0.55f * spread, js = spread * spread * 0.22f;
    const float drift = 0.35f * lifeAmt;
    const float fmax = (float) std::min (20000.0, 0.45 * sr), limit = (float) (0.46 * osr);
    if (syncAmt > 0.001f) {
        //  what a wave started afresh by source 1 has on source 1's series, from its first four partials
        V4 acc[12]; for (V4& q : acc) q = _mm_setzero_ps();
        for (int m = 1; m <= 4; ++m) {
            const float am = lerp (cA[(m - 1) * b.copies], cB[(m - 1) * b.copies], sf), ro = (float) m * r21, sn = fsin1 (ro * 0.5f), cs = fsin1 (ro * 0.5f + 0.25f);
            const V4 r2 = v1 (ro * ro), rs = v1 (ro * ro * sn * sn), c2 = v1 (cs * cs), k = v1 (0.405285f * sn * sn), a2 = v1 (am * am); V4 h = _mm_setr_ps (1, 2, 3, 4);
            for (int i = 0; i * 4 < b.harm; ++i, h = add (h, v1 (4))) {
                const V4 h2 = mul (h, h), d = sub (r2, h2), q = divi (mul (k, mad (h2, c2, rs)), add (mul (d, d), v1 (1e-6f)));
                acc[i] = mad (a2, vmin (q, v1 (1)), acc[i]);
            }
        }
        for (int i = 0; i * 4 < b.harm; ++i) _mm_storeu_ps (sy + 4 * i, _mm_sqrt_ps (acc[i]));
    }
    const V4 base = v1 (baseLog2), vex = v1 (1.f + ex), vjs = v1 (js), vdet = v1 (detune / 1200.f), ved = v1 (edge * 0.9f);
    const V4 gA = _mm_loadu_ps (gp), gB = _mm_loadu_ps (gp + 4), lf = v1 (0.010f * lifeAmt);
    const V4 LV[3] = { _mm_loadu_ps (x.life), _mm_loadu_ps (x.life + 4), _mm_loadu_ps (x.life + 8) };
    V4 pw = _mm_setzero_ps();
    for (int i = 0; i < b.n; i += 4) {
        const int q = i >> 2;
        const V4 n1 = LV[q % 3], n2 = LV[(q + 1 + (q / 3) % 2) % 3];
        const V4 w1 = _mm_load_ps (b.lw1 + i), w2 = _mm_load_ps (b.lw2 + i), dt = _mm_load_ps (b.det + i);
        V4 l = mad (_mm_load_ps (b.log2h + i), vex, base);
        l = mad (_mm_load_ps (b.jit + i), vjs, l);
        l = mad (dt, vdet, l);
        l = add (l, mul (mul (vdet, v1 (drift * 1.5f)), n2));
        l = mad (_mm_load_ps (b.scat + i), ved, l);
        l = mad (mul (w2, n1), lf, l);
        l = add (l, (q & 1) ? gB : gA);
        V4 f = vexp2 (l);
        V4 a = _mm_load_ps (cA + i); a = mad (sub (_mm_load_ps (cB + i), a), vsf, a);
        if (syncAmt > 0.001f) {
            alignas (16) float sa[4]; for (int k = 0; k < 4; ++k) sa[k] = sy[(i + k) / b.copies];
            const V4 t = v1 (syncAmt), fs = mul (_mm_load_ps (b.h + i), mul (v1 (f1), vexp2 (mul (dt, vdet))));
            f = mad (sub (fs, f), t, f); a = mad (sub (_mm_load_ps (sa), a), t, a);
        }
        const V4 mv = vmax (_mm_setzero_ps(), mad (v1 (1.9f * lifeAmt), add (mul (w1, n1), mul (w2, n2)), v1 (1.f)));
        a = mul (a, mv);
        pw = mad (a, a, pw);
        const V4 fade = vmin (v1 (1), vmax (_mm_setzero_ps(), mul (sub (v1 (fmax), f), v1 (1.f / (0.16f * fmax)))));
        _mm_store_ps (tA + i, mul (a, fade));
        //  as much phase modulation as keeps this partial's side bands clear of the folding point
        const V4 room = divi (vmax (_mm_setzero_ps(), sub (v1 (limit), f)), v1 (std::max (1.f, indexBw)));
        _mm_store_ps (b.w + i, PD_BRK (5) ? _mm_sqrt_ps (_mm_load_ps (b.h + i)) : vmin (_mm_sqrt_ps (_mm_load_ps (b.h + i)), room));
        _mm_store_ps (tI + i, mul (vmin (f, v1 (limit)), v1 ((float) (1.0 / osr))));
    }
    const float g = 0.36f / std::sqrt (hsum (pw) + 1e-9f);
    int last = 0;
    for (int i = 0; i < b.n; i += 4) {
        const V4 a = mul (_mm_load_ps (tA + i), v1 (g)), pn = mul (_mm_load_ps (b.pan + i), v1 (width));
        const V4 L = mul (a, _mm_sqrt_ps (sub (v1 (1), pn))), R = mul (a, _mm_sqrt_ps (add (v1 (1), pn))), I = _mm_load_ps (tI + i);
        if (x.fresh) { _mm_store_ps (b.aL + i, L); _mm_store_ps (b.aR + i, R); _mm_store_ps (b.inc + i, I); }
        const V4 oL = _mm_load_ps (b.aL + i), oR = _mm_load_ps (b.aR + i), oI = _mm_load_ps (b.inc + i), s = v1 (iN);
        _mm_store_ps (b.dL + i, mul (sub (L, oL), s)); _mm_store_ps (b.dR + i, mul (sub (R, oR), s)); _mm_store_ps (b.dinc + i, mul (sub (I, oI), s));
        const V4 big = _mm_cmpgt_ps (add (a, add (vmax (oL, sub (_mm_setzero_ps(), oL)), vmax (oR, sub (_mm_setzero_ps(), oR)))), v1 (2e-6f));
        if (_mm_movemask_ps (big)) last = i + 4;
    }
    b.active = std::max (8, (last + 7) & ~7);
}

static inline float fexpd (double x) { return fexp2 ((float) (x * 1.4426950408889634)); }

//  an interval set to a simple ratio stays one: it drifts far less
static inline bool simple (float st)
{
    static const float R[7] = { 0, 3.15641f, 3.86314f, 4.98045f, 7.01955f, 8.84359f, 9.68826f }; const float o = st - 12.f * std::floor (st / 12.f + 0.001f);
    for (float q : R) if (std::fabs (o - q) < 0.006f) return true;
    return false;
}

template <int A> void Engine::voiceTickT (Voice& x)
{
    typedef Voice V;
    const double dt = TICK / sr;
    if (x.related) for (int i = 0; i < NUM_PARAMS; i += 4)
        _mm_storeu_ps (x.own + i, vmin (_mm_loadu_ps (LIMITS.hi + i), vmax (_mm_loadu_ps (LIMITS.lo + i), mad (_mm_loadu_ps (cur + i), _mm_loadu_ps (x.mulBy + i), _mm_loadu_ps (x.addTo + i)))));
    const float* c = x.related ? x.own : cur; const float N = (float) (TICK * os);
    const double beatEndTick = beat + (double) x.dtFree + TICK / sr * tr.bpm / 60.0;     // dtFree: beats into this chunk

    // ---- how far along
    const int ls = (int) c[P_lensync];
    const double len0 = ls ? beatsOfLength (ls) * 60.0 / tr.bpm : (double) c[P_len], lenS = len0 * c[P_stretch];
    const float sl2 = flog2 (c[P_stretch]), wa = PD_BRK (16) ? 0.f : std::min (1.f, sl2 * 0.25f);      // STRETCH in octaves; how much wander
    if (benchFreeze) x.t = benchT;
    else if (x.landing) x.t = std::min (1.0, x.tBase + (1.0 - x.tBase) * (beatEndTick - x.beatStart) / std::max (1e-9, x.beatEnd - x.beatStart));
    else {
        const bool stay = (int) c[P_hold] == 1 && x.held;
        x.t += x.stayDir * dt / lenS * (stay ? x.staySpeed : 1.f);
        if (stay) {
            //  between the markers it never walks the same way twice: each turn is at another place, at another pace
            const double A = std::min (c[P_staya], c[P_stayb]) * 0.01, B = std::max (std::max (c[P_staya], c[P_stayb]) * 0.01, A + 0.01);
            if (x.stayTo > 1.5) x.stayTo = B;
            if (x.stayDir > 0 ? x.t >= x.stayTo : x.t <= x.stayTo) {
                x.stayDir = -x.stayDir; ++x.stayN; const double q = PD_BRK (16) ? 0 : 0.55 * hashU (x.seedKey, 71, x.stayN);
                x.stayTo = x.stayDir < 0 ? A + q * std::max (0.0, x.t - A) : B - q * std::max (0.0, B - x.t); x.staySpeed = PD_BRK (16) ? 1.f : 0.55f + 0.9f * hashU (x.seedKey, 72, x.stayN);
            }
        }
        else {
            x.stayDir = 1;
            const int ld = (int) c[P_land];
            if ((int) c[P_hold] == 1 && ld && tr.playing && ! x.stayDone && x.t < 1) {
                x.stayDone = true;       // let go: the rest of the way is fitted to the next line
                x.grid = linesBeats (ld); const double e = lineAfter (beatEndTick, x.grid, 0.25 * (1 - x.t) * x.lenBeats);
                x.landing = true; x.tBase = x.t; x.beatStart = beatEndTick; x.beatEnd = e;
            }
        }
        x.t = std::min (1.0, std::max (0.0, x.t));
    }
    x.time += (float) dt;
    //  STRETCH: a slow wander of its own, of the way and of what it moves
    float t = (float) x.t;
    if (wa > 0) {
        for (int i = 0; i < 4; ++i) {
            static const float RT[4] = { 0.061f, 0.097f, 0.143f, 0.079f }; x.wanPh[i] += dt * RT[i]; const int k = (int) x.wanPh[i];
            x.wan[i] = wa * lerp (hashB (x.seedKey, 80 + i, k), hashB (x.seedKey, 80 + i, k + 1), smooth01 ((float) (x.wanPh[i] - k)));
        }
        t = clampf (t + 0.44f * x.wan[0] * t * (1.f - t), 0, 1);
    }

    // ---- inner life
    const float vary = c[P_vary] * 0.01f, life = c[P_life] * 0.01f;
    const double lr = c[P_lrate] * (1.0 + 0.30 / std::max (0.05, len0)) * fexp2 (-0.35f * sl2);
    for (int i = 0; i < NLIFE; ++i) {
        x.lifePh[i] += dt * lr * LIFE_MUL[i];
        const int k = (int) x.lifePh[i]; const float f = smooth01 ((float) (x.lifePh[i] - k));
        if (k != x.lifeK[i]) { x.lifeK[i] = k; for (int j = 0; j < 2; ++j) { x.lifeA[j][i] = hashB (x.seedKey, 200 + i, k + j); x.lifeB[j][i] = hashB (x.seedHit, 200 + i, k + j); } }
        x.life[i] = PD_BRK (16) ? 0.f : lerp (lerp (x.lifeA[0][i], x.lifeA[1][i], f), lerp (x.lifeB[0][i], x.lifeB[1][i], f), vary);
    }
    const float* L = x.life;

    // ---- ripple
    float rip = 0;
    {
        const int rs = (int) c[P_rsync], sh = (int) c[P_rshape]; const float irr = c[P_rirr] * 0.01f;
        double rate = rs ? tr.bpm / 60.0 / beatsOfRipple (rs) : (double) c[P_rrate];
        rate *= fexp2 (c[P_rrush] * (t - 0.5f) - 0.75f * sl2) * (1.f + 0.65f * irr * L[9]);
        x.ripPh += dt * rate * x.ripT;
        while (x.ripPh >= 1) {
            x.ripPh -= 1; ++x.ripN;
            const uint32_t s = vary > 0 ? hash32 (x.seedKey, x.seedHit) : x.seedKey;
            x.ripT = fexp2 (irr * 0.9f * hashB (s, 61, x.ripN)); x.ripD = 1.f - irr * 0.75f * hashU (s, 62, x.ripN);
        }
        const float ph = (float) x.ripPh;
        const float w = sh == 0 ? fsin1 (ph) : sh == 1 ? 1.f - 4.f * std::fabs (ph - 0.5f) : sh == 2 ? (ph < 0.5f ? 1.f : -1.f) : x.ripN == 0 ? 0.7f : hashB (x.seedKey, 63, x.ripN);      // the first step is never a gap
        const float gr = c[P_rgrow] * 0.01f, grow = gr >= 0 ? lerp (1.f, t * t, gr) : lerp (1.f, (1 - t) * (1 - t), -gr);
        const float k = 1.f - fexpd (-dt * std::max (900.0, rate * 14));
        x.ripV = x.fresh ? w * x.ripD : x.ripV + k * (w * x.ripD - x.ripV);
        rip = x.ripV * grow;
    }
    const float e = c[P_edge] * 0.01f * fexpd (-x.time / (c[P_edgelen] * fexp2 (0.4f * sl2)));

    // ---- the four curves
    const float cc = curveValT<A> (C_COLOUR, (int) c[P_cshp], c[P_cbend] * 0.01f, t, x.seedKey);
    const float fc = curveValT<A> (C_FILTER, (int) c[P_fshp], c[P_fbend] * 0.01f, t, x.seedKey);
    const float lc = curveValT<A> (C_PLACE,  (int) c[P_lshp], 0, t, x.seedKey) + 0.5f * x.wan[3];
    const float pc = curveValT<A> (C_PITCH,  (int) c[P_pshp], c[P_pbend] * 0.01f, t, x.seedKey);
    const float C = clampf (cc * c[P_camt] * 0.01f + rip * c[P_rcol] * 0.01f + (x.vel - 0.75f) * c[P_vcol] * 0.013f + wheelNow * 0.6f + 0.35f * e + 0.32f * x.wan[1], -1.6f, 1.6f);

    const float keySt = x.keySt;
    const float base1 = LOG2_440 + (PD_BRK (14) ? -0.3f * sl2 : 0.f) + (keySt - 9.f + c[P_tune] + 0.35f * x.wan[2] + bendNow + rip * c[P_rpit]) / 12.f;
    float iv = c[P_ratio2];
    iv += (simple (iv) ? 0.042f : 0.35f) * life * L[4];
    const float base2 = base1 + iv / 12.f, follow = c[P_follow2] * 0.01f;
    float gp1[8], gp2[8]; const bool turn = x.tickNo & 1, one = x.fresh || ! turn, two = x.fresh || turn;
    for (int i = 0; i < 8; ++i) {
        //  LOOSE: each group has its own clock, all are together at both ends
        const float ls1 = c[P_loose] * 0.01f * 1.7f; const int ps = (int) c[P_pshp]; const float pb = c[P_pbend] * 0.01f, am = c[P_pamt] / 12.f;
        const float ta = ! one || t <= 0 || t >= 1 || ls1 < 0.002f ? t : fpow (t, fexp2 (ls1 * hashB (x.seedKey, 51, i)));
        const float tb = ! two || t <= 0 || t >= 1 || ls1 < 0.002f ? t : fpow (t, fexp2 (ls1 * hashB (x.seedKey, 52, i)));
        if (one) gp1[i] = am * curveValT<A> (C_PITCH, ps, pb, ta, x.seedKey);
        if (two) gp2[i] = am * follow * curveValT<A> (C_PITCH, ps, pb, tb, x.seedKey);
    }
    const float f1 = clampf (fexp2 (base1 + pc * c[P_pamt] / 12.f), 8, 20000), f2 = clampf (fexp2 (base2 + pc * follow * c[P_pamt] / 12.f), 8, 20000);

    // ---- between
    const float cb = C * c[P_cbetw] * 0.01f;
    auto amt = [&] (int id) { const float a = c[id] * 0.01f; return a <= 0.f ? 0.f : clampf (a + cb, 0, 1.4f); };
    const float i12 = 1.5f * amt (P_pm12) * amt (P_pm12) + 0.20f * e, i21 = 1.5f * amt (P_pm21) * amt (P_pm21), isf = 0.42f * amt (P_selfm) * amt (P_selfm);
    const float C2 = C * c[P_cgrain] * 0.01f;
    const float dens = clampf (c[P_gdens] * fexp2 (4.f * C2) * (1.f + 40.f * e), 0.3f, 24000.f);
    const float gosc = c[P_gosc] * 0.01f, igr = 0.75f * gosc * gosc;
    const float bw1 = 30.f * f1, bw2 = 30.f * f2;      // how fast a rounded saw swings the phase, in turns a second
    x.lpk1 = 1.f - fexpd (-6.2831853 * std::min (1.2f * f1, 9000.f) / osr);
    x.lpk2 = 1.f - fexpd (-6.2831853 * std::min (1.2f * f2, 9000.f) / osr);
    const float cs = C * c[P_cshape] * 0.01f, cp = C * c[P_cspread] * 0.01f, wd = c[P_width] * 0.0098f, sync = c[P_sync] * 0.01f;
    if (one) bankTickT<A> (x, 0, c[P_shape1] * 0.01f + cs + 0.10f * life * L[2], clampf (c[P_spread1] * 0.01f + cp + 0.06f * life * L[0], -1, 1), c[P_det1], gp1, base1,
              i21 * bw2 + isf * bw1 + igr * 9000.f, wd, e, life, 0, f1, 1);
    if (two) bankTickT<A> (x, 1, c[P_shape2] * 0.01f + cs + 0.10f * life * L[3], clampf (c[P_spread2] * 0.01f + cp + 0.06f * life * L[1], -1, 1), c[P_det2], gp2, base2,
              i12 * bw1 + isf * bw2 + igr * 9000.f, wd, e, life, sync, f1, f2 / f1);

    // ---- level along the way
    const float ct = c[P_contour] * 0.01f, act = std::fabs (ct);
    float lev = 1;
    if (act > 0.005f) {
        const float k = 0.8f + 7.2f * act, em = fexpd (-k), y = ct > 0 ? (fexpd (-k * t) - em) / (1 - em) : (fexpd (k * (t - 1)) - em) / (1 - em);
        lev = lerp (1.f, y, std::min (1.f, act * 2.5f));
    }
    lev *= 1.f + 0.28f * life * L[7];
    lev *= 1.f - c[P_rlev] * 0.01f * (0.5f - 0.5f * clampf (rip, -1, 1));
    const float fr = c[P_front] * fexp2 (0.5f * sl2), front = fr <= (float) dt ? 1.f : smooth01 (x.time / fr);
    if (! benchFreeze && t >= 1.f && ! x.ending) beginEnd (x, c[P_end] * fexp2 (0.35f * sl2));
    if (x.ending) { x.fade -= x.fadeStep; if (x.fade < 0) x.fade = 0; }
    const float rl = std::sqrt (std::max (0.f, lev)), vl = x.even * lerp (1.f, x.vel * x.vel * 1.6f + 0.1f, c[P_vlev] * 0.01f);

    // ---- grain
    const float gc = clampf (c[P_gcol] * fexp2 (1.5f * C2 + 0.5f * life * L[8]), 50.f, 15000.f);
    x.gProb = dens / (float) osr; x.gAmp = 1.f / std::sqrt (1.f + dens / 350.f);

    // ---- body
    const float bs = c[P_bsize] + c[P_bkey] * 0.01f * keySt + C * c[P_cbody] + 0.5f * life * L[5];
    const float bf = clampf (261.6256f * fexp2 (bs / 12.f), 24.f, 9000.f), mat = clampf (c[P_bmat] * 0.02f, 0, 2);
    const int mi = std::min (1, (int) mat); const float mf = mat - (float) mi;
    const float bmix = c[P_bmix] * 0.01f, loss = c[P_bloss] * fexp2 (0.25f * sl2);
    if (bmix > 0.0005f && two) for (int k = 0; k < x.modes; k += 4) {
        const V4 lv = _mm_loadu_ps (L + k % NLIFE), lw = _mm_loadu_ps (L + (k + 4) % NLIFE), r0 = _mm_load_ps (x.mrat[mi] + k);
        const V4 ro = mad (mul (_mm_load_ps (x.mrnd + k), v1 (0.012f * life)), lv, mad (sub (_mm_load_ps (x.mrat[mi + 1] + k), r0), v1 (mf), r0));
        const V4 f = mul (v1 (bf), vexp2 (ro)), tk = vmax (v1 (0.004f), mul (v1 (loss), vexp2 (mul (ro, v1 (0.12f * mat - 0.45f)))));
        const V4 de = divi (v1 ((float) (6.9078 / osr)), tk), rr = vexp2 (mul (de, v1 (-1.44269504f))), ph = vmin (v1 (0.49f), mul (f, v1 ((float) (1.0 / osr))));
        _mm_store_ps (x.mc + k, mul (rr, vsin1 (add (ph, v1 (0.25f))))); _mm_store_ps (x.ms + k, mul (rr, vsin1 (ph)));
        const V4 ok = vmin (v1 (1), vmax (_mm_setzero_ps(), mul (sub (v1 (0.42f * (float) std::min (osr, 48000.0)), f), v1 (1.f / 3000.f))));
        const V4 one = mul (de, sub (v1 (1), mul (v1 (0.5f), de)));         // 1 - rr
        _mm_store_ps (x.mg + k, mul (mul (ok, vexp2 (mul (v1 (0.62f), vlog2 (one)))), mul (v1 (5.2f / std::sqrt ((float) x.modes)), mad (v1 (0.5f * life), lw, v1 (1)))));
    }
    float to[(V::NR + 3) & ~3] = {};
    to[V::R_L1] = c[P_lev1] * 0.01f; to[V::R_L2] = c[P_lev2] * 0.01f; to[V::R_RING] = c[P_ring] * 0.01f;
    const float fo = clampf (c[P_fold] * 0.01f, 0, 1), fo2 = fo + C * c[P_cfold] * 0.01f, fg = std::max (0.f, fo2);
    //  over 5 kHz the folds of a tone would lie beyond hearing and only come back as fold-over: fewer of them
    const float gF = 1.f + 13.f * fg * fg * (f1 > 5000.f ? 5000.f / f1 : 1.f), sg = 0.25f * gF;
    to[V::R_FOLD] = gF; to[V::R_FOLDN] = 0.25f / std::sqrt (0.5f * (1.f - fexpd (-2.f * sg * sg)));
    to[V::R_PRE] = front * rl; to[V::R_POST] = rl * vl * x.fade * x.fade;
    const float gl = c[P_glev] * 0.01f + 0.30f * e; to[V::R_GLEV] = gl * 1.3f; to[V::R_GBODY] = c[P_gbody] * 0.01f + 0.8f * e; to[V::R_GOSC] = igr;
    to[V::R_BDRY] = std::sqrt (1.f - bmix); to[V::R_BWET] = std::sqrt (bmix); to[V::R_BCOMB] = c[P_bcomb] * 0.01f;
    const float D = clampf ((float) osr / bf, 4.f, (float) (x.comb.size() / 2 - 8));
    to[V::R_CDEL] = D; to[V::R_CFB] = fexpd (-6.9078 * D / (loss * osr));
    const float ht = clampf (c[P_heat] * 0.01f, 0, 1), hg = 1.f + 26.f * ht * ht, hs = 0.25f * hg;
    to[V::R_HEAT] = hg; to[V::R_HEATN] = 0.25f / hs * std::sqrt (1.f + 1.35f * hs * hs) / std::sqrt (1.f + 1.35f * 0.0625f);
    const float res = c[P_fres] * 0.01f;
    const float fl = flog2 (c[P_fcut]) + (c[P_fkey] * 0.01f * keySt + fc * c[P_famt] + rip * c[P_rfil] + 20.f * e + 2.5f * life * L[6] + 7.f * x.wan[1]) / 12.f;
    const float ff = clampf (fexp2 (fl), 25.f, (float) (0.43 * std::min (osr, 48000.0)));
    auto pre = [&] (float f) { f = std::min (f, (float) (0.45 * osr)) / (float) osr * 0.5f; return fsin1 (f) / fsin1 (f + 0.25f); };
    if (x.fmode == 2) { const float d = fexp2 (c[P_fsep] / 24.f); to[V::R_G1] = pre (std::min (ff * d, 20000.f)); to[V::R_G2] = pre (ff / d); }
    else to[V::R_G1] = to[V::R_G2] = pre (ff);
    to[V::R_K] = x.fmode == 0 ? 1.8f * fpow (1.f - res, 1.4f) - 0.03f * std::max (0.f, (res - 0.96f) * 25.f)
               : x.fmode == 1 ? 1.7f * fpow (1.f - res, 1.3f) + 0.05f : 1.8f * (1.f - 0.85f * res);
    to[V::R_FDEL] = clampf ((float) osr / ff, 4.f, (float) (x.fcomb.size() / 2 - 8)); to[V::R_FFB] = 0.95f * std::sqrt (res);

    // ---- place
    const float aw = clampf (c[P_faraway] * 0.01f + lc * c[P_faramt] * 0.01f, 0, 1);
    const float pl = clampf (c[P_pan] * 0.01f + lc * c[P_lamt] * 0.01f + 0.10f * life * L[10], -1, 1), dg = 1.f - 0.62f * aw;
    const float gL = std::sqrt (0.5f * (1 - pl)) * 1.4142f, gR = std::sqrt (0.5f * (1 + pl)) * 1.4142f, cx = 0.55f * std::fabs (pl);
    //  moving to a side also brings the other side's half along, so a wide sound is moved and not cut in two
    to[V::R_PLL] = dg * gL * (pl < 0 ? 1.f - 0.3f * cx : 1.f); to[V::R_PRL] = pl < 0 ? dg * cx * 0.8f : 0.f;
    to[V::R_PRR] = dg * gR * (pl > 0 ? 1.f - 0.3f * cx : 1.f); to[V::R_PLR] = pl > 0 ? dg * cx * 0.8f : 0.f;
    to[V::R_FARLP] = 1.f - fexpd (-6.2831853 * 20000.0 * fexp2 (-3.4f * aw) / osr);
    // ---- throw
    const int tw = (int) c[P_twhen];
    const float th = (tw == 0 ? 1.f : tw == 1 ? 1.f - smooth01 ((t - 0.12f) / 0.33f) : smooth01 ((t - 0.5f) / 0.35f));
    to[V::R_TE] = th * c[P_techo] * 0.01f + (PD_BRK (3) ? 0.01f : 0.f); to[V::R_TS] = th * c[P_tspace] * 0.01f * (1.f + aw);
    to[V::R_PM12] = i12 * 3.6f; to[V::R_PM21] = i21 * 3.6f; to[V::R_SELF] = isf * 3.6f;

    // ---- cling: from a slow double, 11 ms away, to a hollow turning one that feeds itself
    const float cg = c[P_cling] * 0.01f; x.clings = x.clings || cg > 0.002f;
    if (x.clings) {
        x.clPh += dt * (0.17 + 0.25 * cg + 0.22 / std::max (0.3, lenS)); x.clPh -= std::floor (x.clPh);
        const float q = 1.f - cg, D = (0.9f + 11.f * q * q) * 0.001f * (float) osr, ph = (float) x.clPh, dp = 0.24f + 0.42f * cg;
        to[V::R_CLL] = std::max (6.f, D * (1.f + dp * (0.65f * fsin1 (ph) + 0.35f * L[8]))); to[V::R_CLR] = std::max (6.f, D * (1.f + dp * (0.65f * fsin1 (ph + 0.29f) + 0.35f * L[11])));
        to[V::R_CLW] = std::min (1.f, 2.4f * cg); to[V::R_CLF] = 0.74f * smooth01 ((cg - 0.3f) / 0.7f);
    }
    if (x.fresh) { for (int i = 0; i < V::NR; ++i) x.r[i] = to[i]; x.r[V::R_PRE] = 0; }
    for (int i = 0; i < V::NR; ++i) x.dr[i] = (to[i] - x.r[i]) / N;
    x.fresh = false; ++x.tickNo;

    EventView& w = x.view;
    w.held = x.held; w.t = t; w.pitch = 60 + keySt + c[P_tune] + pc * c[P_pamt] + rip * c[P_rpit]; w.place = pl; w.away = aw; w.level = front * lev * vl * x.fade * x.fade; w.thrown = th * std::max (c[P_techo], c[P_tspace]) * 0.01f;

    w.colour = C;
    x.gcol = gc;
}

// ------------------------------------------------------------------ sound: one voice
/*  One bank of partials, P inner samples in one go (two when the inner rate is
    twice the outer): everything is loaded and stored once for both. With AVX2
    eight partials at a time.                                                  */
#ifdef __AVX2__
typedef __m256 VB; constexpr int VBN = 8;
static inline VB bl (const float* p) { return _mm256_load_ps (p); }
static inline void bs (float* p, VB v) { _mm256_store_ps (p, v); }
static inline VB b1 (float v) { return _mm256_set1_ps (v); }
static inline VB badd (VB a, VB b) { return _mm256_add_ps (a, b); }
static inline VB bmul (VB a, VB b) { return _mm256_mul_ps (a, b); }
static inline VB bmad (VB a, VB b, VB c) { return _mm256_fmadd_ps (a, b, c); }
static inline VB bsin (VB x)
{
    x = _mm256_sub_ps (x, _mm256_round_ps (x, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC));
    const VB x2 = _mm256_mul_ps (x, x);
    VB p = _mm256_fmadd_ps (b1 (32.609224f), x2, b1 (-66.238895f)); p = _mm256_fmadd_ps (p, x2, b1 (64.792740f)); p = _mm256_fmadd_ps (p, x2, b1 (-25.132169f));       // within -104 dB, its harmonics under -114
    return _mm256_mul_ps (_mm256_mul_ps (x, _mm256_sub_ps (x2, b1 (0.25f))), p);
}
static inline float bsum (VB v) { return hsum (_mm_add_ps (_mm256_castps256_ps128 (v), _mm256_extractf128_ps (v, 1))); }
#else
typedef V4 VB; constexpr int VBN = 4;
static inline VB bl (const float* p) { return _mm_load_ps (p); }
static inline void bs (float* p, VB v) { _mm_store_ps (p, v); }
static inline VB b1 (float v) { return v1 (v); }
static inline VB badd (VB a, VB b) { return add (a, b); }
static inline VB bmul (VB a, VB b) { return mul (a, b); }
static inline VB bmad (VB a, VB b, VB c) { return mad (a, b, c); }
static inline VB bsin (VB x)
{
    x = sub (x, vround (x)); const V4 x2 = mul (x, x); V4 p = mad (v1 (32.609224f), x2, v1 (-66.238895f)); p = mad (p, x2, v1 (64.792740f)); p = mad (p, x2, v1 (-25.132169f));
    return mul (mul (x, sub (x2, v1 (0.25f))), p);
}
static inline float bsum (VB v) { return hsum (v); }
#endif
template <int P> static inline void runBank (Bank& b, const float* m, float* L, float* R)
{
    VB sl[P], sr[P], vm[P]; for (int j = 0; j < P; ++j) { sl[j] = sr[j] = b1 (0); vm[j] = b1 (m[j]); }
    for (int i = 0; i < b.active; i += VBN) {
        VB inc = bl (b.inc + i), ph = bl (b.ph + i), a = bl (b.aL + i), d = bl (b.aR + i);
        const VB di = bl (b.dinc + i), da = bl (b.dL + i), dd = bl (b.dR + i), w = bl (b.w + i);
        for (int j = 0; j < P; ++j) {
            inc = badd (inc, di); ph = badd (ph, inc); a = badd (a, da); d = badd (d, dd);
            const VB s = bsin (bmad (w, vm[j], ph));
            sl[j] = bmad (s, a, sl[j]); sr[j] = bmad (s, d, sr[j]);
        }
        bs (b.inc + i, inc); bs (b.ph + i, ph); bs (b.aL + i, a); bs (b.aR + i, d);
    }
    for (int j = 0; j < P; ++j) { L[j] = bsum (sl[j]); R[j] = bsum (sr[j]); }
}
//  both channels of an interleaved stereo delay line at once: lanes 0, 1
static inline V4 pairAt (const float* b, int mask, int i) { return _mm_castpd_ps (_mm_load_sd (reinterpret_cast<const double*> (b + (size_t) (i & mask) * 2))); }
static inline V4 hermite2 (const float* b, int mask, int w, float d)
{
    const int i = (int) d; const V4 f = v1 (d - (float) i), h = v1 (0.5f);
    const V4 y0 = pairAt (b, mask, w - i + 1), y1 = pairAt (b, mask, w - i), y2 = pairAt (b, mask, w - i - 1), y3 = pairAt (b, mask, w - i - 2);
    const V4 c1 = mul (h, sub (y2, y0)), c3 = add (mul (h, sub (y3, y0)), mul (v1 (1.5f), sub (y1, y2))), c2 = sub (add (sub (y0, mul (v1 (2.5f), y1)), add (y2, y2)), mul (h, y3));
    return mad (mad (mad (c3, f, c2), f, c1), f, y1);
}
static inline void hermiteLR (const float* b, int mask, int w, float dl, float dr, float& l, float& r)
{
    alignas (16) float q[4]; _mm_store_ps (q, hermite2 (b, mask, w, dl)); l = q[0]; _mm_store_ps (q, hermite2 (b, mask, w, dr)); r = q[1];
}
struct Svf { V4 lp, bp; };
static inline Svf svf (float* z1p, float* z2p, V4 g, V4 k, V4 x)
{
    const V4 z1 = _mm_load_ps (z1p), z2 = _mm_load_ps (z2p), a1 = divi (v1 (1), mad (g, add (g, k), v1 (1))), a2 = mul (g, a1), a3 = mul (g, a2), v3 = sub (x, z2);
    const V4 bp = mad (a1, z1, mul (a2, v3)), lp = add (z2, mad (a2, z1, mul (a3, v3)));
    V4 n1 = sub (add (bp, bp), z1);
    n1 = mul (n1, vmax (v1 (0.4f), sub (v1 (1), mul (mul (n1, n1), v1 (0.045f)))));             // the state gives way when it rings hard: singing stays bounded and in tune
    _mm_store_ps (z1p, n1); _mm_store_ps (z2p, sub (add (lp, lp), z2));
    return { lp, bp };
}
/*  x / sqrt (1 + x^2), averaged between two samples in closed form (its integral is
    sqrt (1 + x^2), and the difference quotient of that divides out): no fold-back worth
    the name and no special case for equal samples.                                  */
static inline V4 satAA (V4 a, V4 b)
{
    return divi (add (a, b), add (_mm_sqrt_ps (mad (a, a, v1 (1))), _mm_sqrt_ps (mad (b, b, v1 (1)))));
}

template <int A> void Engine::renderVoiceT (Voice& x, float* out, int n)
{
    typedef Voice V; double into = 0; const double bps = tr.bpm / 60.0 / sr;
    const int cmask = (int) x.comb.size() / 2 - 1, fmask = (int) x.fcomb.size() / 2 - 1, clmask = (int) x.cl.size() / 2 - 1;
    const float relDn = (float) (80.0 / osr), roof = 0.05f * fexp2 (-cur[P_trim] / 3.0103f);
    const float dcR = 1.f - (float) (6.2831853 * 12.0 / osr);
    while (n > 0 && x.on) {
        if (x.tickLeft == 0) {
            if (x.ending && x.fade <= 0) { x.on = false; if (x.riftRun >= 0) rift.finish (x.riftRun, x.id); break; }
            x.dtFree = into * bps; voiceTickT<A> (x); x.tickLeft = TICK; 
        }
        const int m = std::min (n, x.tickLeft);
        const float* c = x.related ? x.own : cur;
        const bool body = c[P_bmix] > 0.05f || x.r[V::R_BWET] > 0.005f, bends = x.r[V::R_PM12] + x.r[V::R_PM21] + x.r[V::R_SELF] + x.r[V::R_GOSC] > 1e-6f || x.dr[V::R_PM12] + x.dr[V::R_PM21] + x.dr[V::R_SELF] + x.dr[V::R_GOSC] > 0,
            second = x.r[V::R_L2] > 1e-5f || x.dr[V::R_L2] > 0 || x.r[V::R_PM21] > 1e-6f || x.dr[V::R_PM21] > 0 || x.r[V::R_RING] > 1e-5f || x.dr[V::R_RING] > 0, hot = x.r[V::R_HEAT] > 1.0002f || x.dr[V::R_HEAT] > 0 || x.hot, folds = x.r[V::R_FOLD] > 1.0005f || x.dr[V::R_FOLD] != 0;
        auto on = [&] (int k) { return x.r[k] > 1e-6f || x.dr[k] > 1e-9f; };
        const bool grain = on (V::R_GLEV) || on (V::R_GOSC) || (body && on (V::R_GBODY));      // nobody hears it, so nobody makes it
        x.hot = hot;                                                    // once warm it stays in: leaving would step
        if (x.hotMix < 0) x.hotMix = hot || PD_BRK (17) ? 1.f : 0.f;      // from its first sample it is simply there; later it comes in over 10 ms
        const float hotStep = (float) (1.0 / (0.010 * osr));
        const float focus = c[P_gfocus] * 0.01f, wand = PD_BRK (9) ? 0.4f : c[P_gwand] * 0.01f;
        const float gkk = 1.9f * std::pow (1.f - focus, 1.5f) + 0.012f;
        auto inner = [&] (auto two) {
        constexpr int P = decltype (two)::value;
        for (int s = 0; s < m * os; s += P) {
            float gLs[P], gRs[P], mod1[P], mod2[P], q1l[P], q1r[P], q2l[P], q2r[P];
            for (int j = 0; j < P; ++j) {
            gLs[j] = gRs[j] = mod1[j] = mod2[j] = 0; float gm = 0;
            if (grain) {
            // grain: each speck takes the next of four filters, with a colour and a place of its own
            alignas (16) float gx[4] = { 0, 0, 0, 0 };
            x.gWait -= x.gProb;
            while (x.gWait <= 0) {
                const float u = x.rng.u(); x.gWait += -std::log (u + 1e-7f);
                const int j = x.gNext++ & 3;
                const float f = clampf (x.gcol * fexp2 (wand * 2.2f * x.rng.b()), 40.f, 17000.f) / (float) osr * 0.5f;
                const float g = fsin1 (f) / fsin1 (f + 0.25f), k = gkk, pn = 0.9f * wand * x.rng.b(), a = 0.3f + 1.4f * x.rng.u() * x.rng.u();
                x.gg[j] = g; x.gk[j] = k; x.ga[j] = 1 / (1 + g * (g + k)); x.gpL[j] = std::sqrt (0.5f * (1 - pn)); x.gpR[j] = std::sqrt (0.5f * (1 + pn));
                //  equal energy per speck whatever its colour, up to a peak that stays reasonable
                const float h0 = k * g / (1 + g * (g + k)), eg = 4.0f / std::sqrt (k * g + 1e-6f), pk = 0.75f / h0;
                gx[j] += a * (x.rng.next() & 1 ? 1.f : -1.f) * std::min (eg, pk) * x.gAmp;
                if (x.gWait < -3) x.gWait = 0;
            }
            const V4 gg = _mm_load_ps (x.gg), gk = _mm_load_ps (x.gk), z1 = _mm_load_ps (x.gz1), z2 = _mm_load_ps (x.gz2);
            const V4 a1 = _mm_load_ps (x.ga), a2 = mul (gg, a1), v3 = sub (_mm_load_ps (gx), z2);
            const V4 bp = mad (a1, z1, mul (a2, v3)), lp = add (z2, mad (a2, z1, mul (mul (gg, a2), v3)));
            _mm_store_ps (x.gz1, sub (add (bp, bp), z1)); _mm_store_ps (x.gz2, sub (add (lp, lp), z2));
            const V4 gs = mul (bp, gk); const float gL = hsum (mul (gs, _mm_load_ps (x.gpL))), gR = hsum (mul (gs, _mm_load_ps (x.gpR)));
            x.gOscLp += 0.18f * (0.7f * (gL + gR) - x.gOscLp);
            gm = x.gOscLp * x.r[V::R_GOSC] * 1.4f; gLs[j] = gL; gRs[j] = gR;
            }
            if (bends) { const float s1 = 0.5f * (x.h1[j + 1] + x.h1[j]), s2 = 0.5f * (x.h2[j + 1] + x.h2[j]); mod1[j] = x.h2[j + 1] * x.r[V::R_PM21] + s1 * x.r[V::R_SELF] + gm; mod2[j] = x.h1[j + 1] * x.r[V::R_PM12] + s2 * x.r[V::R_SELF] + gm; }
            }

            // the two sources and what is between them
            //  each source hears the other, and itself, one output sample late: so both banks and both inner
            //  samples can be worked on at once
            runBank<P> (x.b[0], mod1, q1l, q1r);
            if (second) runBank<P> (x.b[1], mod2, q2l, q2r); else for (int j = 0; j < P; ++j) q2l[j] = q2r[j] = 0;
            x.h1[0] = x.h1[P]; x.h2[0] = x.h2[P];
            for (int j = 0; j < P; ++j) { x.m1 += x.lpk1 * (0.7071f * (q1l[j] + q1r[j]) - x.m1); x.m2 += x.lpk2 * (0.7071f * (q2l[j] + q2r[j]) - x.m2); x.h1[j + 1] = x.m1; x.h2[j + 1] = x.m2; }

            for (int j = 0; j < P; ++j) {
            for (int i = 0; i < V::NR; i += 4) _mm_store_ps (x.r + i, add (_mm_load_ps (x.r + i), _mm_load_ps (x.dr + i)));
            const float* r = x.r; const float o1l = q1l[j], o1r = q1r[j], o2l = q2l[j], o2r = q2r[j], gL = gLs[j], gR = gRs[j];

            const float rg = r[V::R_RING], dryg = 1.f - rg;
            V4 y = _mm_setr_ps (dryg * (o1l * r[V::R_L1] + o2l * r[V::R_L2]) + 4.f * rg * o1l * o2l, dryg * (o1r * r[V::R_L1] + o2r * r[V::R_L2]) + 4.f * rg * o1r * o2r, 0, 0);

            // fold: sin (g x) averaged between samples = sin (mid) * sin (d) / d
            const V4 pv = _mm_load_ps (x.foldPrev); _mm_store_ps (x.foldPrev, y);
            if (folds) {
                const V4 tg = v1 (r[V::R_FOLD] * 0.159154943f), mid = mul (mul (add (y, pv), v1 (0.5f)), tg), d = PD_BRK (6) ? _mm_setzero_ps() : mul (mul (sub (y, pv), v1 (0.5f)), tg);
                const V4 ad = _mm_max_ps (d, sub (_mm_setzero_ps(), d)), dd = vmax (ad, v1 (1e-4f));
                y = mul (mul (vsin1 (mid), divi (vsin1 (dd), mul (dd, v1 (6.2831853f)))), v1 (r[V::R_FOLDN]));
            }
            y = mul (y, v1 (r[V::R_PRE]));
            const V4 gr = mul (_mm_setr_ps (gL, gR, 0, 0), v1 (r[V::R_PRE]));

            // body: resonances and a tuned delay, struck by grain, fed by the sources
            if (body) {
                alignas (16) float yy[4], gg4[4]; _mm_store_ps (yy, y); _mm_store_ps (gg4, gr);
                const float gb = r[V::R_GBODY] * 3.f, il = yy[0] + gb * gg4[0], ir = yy[1] + gb * gg4[1];
                const VB in = b1 (0.5f * (il + ir)), mn = b1 (-1.f); VB oL = b1 (0), oR = b1 (0);
                for (int k = 0; k < x.modes; k += VBN) {
                    const VB zr = bl (x.mzr + k), zi = bl (x.mzi + k), co = bl (x.mc + k), si = bl (x.ms + k);
                    const VB nr = bmad (co, zr, bmad (bmul (si, mn), zi, bmul (in, bl (x.mg + k)))), ni = bmad (si, zr, bmul (co, zi));
                    bs (x.mzr + k, nr); bs (x.mzi + k, ni);
                    oL = bmad (nr, bl (x.mL + k), oL); oR = bmad (nr, bl (x.mR + k), oR);
                }
                float bdl = bsum (oL), bdr = bsum (oR);
                const float bc = r[V::R_BCOMB];
                if (bc > 0.001f) {
                    float* cb = x.comb.data(); const float fb = r[V::R_CFB], ig = std::sqrt (1.f - fb) * 0.9f + 0.05f;
                    float a, b; hermiteLR (cb, cmask, x.cw, r[V::R_CDEL], r[V::R_CDEL] * 0.9931f, a, b);
                    x.combLp[0] += 0.55f * (a - x.combLp[0]); x.combLp[1] += 0.55f * (b - x.combLp[1]);
                    a = x.combLp[0]; b = x.combLp[1];
                    cb[((x.cw + 1) & cmask) * 2] = ig * il + fb * a; cb[((x.cw + 1) & cmask) * 2 + 1] = ig * ir + fb * b;
                    bdl = bdl * (1 - 0.5f * bc) + bc * a * 1.3f; bdr = bdr * (1 - 0.5f * bc) + bc * b * 1.3f;
                }
                const V4 bv = _mm_setr_ps (bdl * 0.9f, bdr * 0.9f, 0, 0), bpv = _mm_setr_ps (x.bodyPrev[0], x.bodyPrev[1], 0, 0);
                x.bodyPrev[0] = bdl * 0.9f; x.bodyPrev[1] = bdr * 0.9f;
                y = mad (satAA (bv, bpv), v1 (r[V::R_BWET]), mul (y, v1 (r[V::R_BDRY])));
            }
            ++x.cw;
            y = mad (gr, v1 (r[V::R_GLEV]), y);

            const V4 hg = v1 (r[V::R_HEAT]), hn = v1 (r[V::R_HEATN]);
            /*  The drive at four times the output rate: the driven wave gets a value between its samples (four-point),
                each half is averaged in closed form, and a short half-band brings the stream back.               */
            auto heat = [&] (V4 q) {
                const int w = x.hw; auto at = [&] (int back) { return _mm_load_ps (x.hx[(w - back) & 3]); };
                const V4 d = mad (q, hg, _mm_setr_ps (0.18f, 0.18f, 0, 0)), cc = at (1), bb = at (2), aa = at (3); _mm_store_ps (x.hx[w & 3], d);
                const V4 mid = sub (mul (v1 (0.5625f), add (bb, cc)), mul (v1 (0.0625f), add (aa, d)));
                const V4 n0 = satAA (bb, mid), n1 = satAA (mid, cc); _mm_store_ps (x.hs[(2 * w) & 7], n0); _mm_store_ps (x.hs[(2 * w + 1) & 7], n1); x.hw = w + 1;
                auto st = [&] (int back) { return _mm_load_ps (x.hs[(2 * w + 1 - back) & 7]); };
                const V4 y2 = add (st (2), st (4)), y0 = add (n1, st (6));
                return mul (sub (mad (st (3), v1 (0.5f), sub (mul (v1 (0.28125f), y2), mul (v1 (0.03125f), y0))), _mm_setr_ps (0.17716f, 0.17716f, 0, 0)), hn);
            };
            auto warm = [&] (V4 q) { const V4 h = heat (q); if (x.hotMix >= 1.f) return h; x.hotMix = std::min (1.f, x.hotMix + hotStep); return mad (sub (h, q), v1 (x.hotMix), q); };
            if (hot && x.hpos == 0) y = warm (y);
            const V4 g1 = v1 (r[V::R_G1]), g2 = v1 (r[V::R_G2]), k = v1 (r[V::R_K]);
            if (x.fmode == 0) {
                const Svf a = svf (x.s1, x.s2, g1, v1 (1.45f), y), b = svf (x.s3, x.s4, g1, k, a.lp); y = b.lp;
            }
            else if (x.fmode == 1) {
                const Svf a = svf (x.s1, x.s2, g1, k, y), b = svf (x.s3, x.s4, g1, k, mul (a.bp, k)); y = mul (mul (b.bp, k), v1 (2.6f - 0.9f * std::min (1.f, r[V::R_K])));
            }
            else if (x.fmode == 2) {
                const Svf a = svf (x.s1, x.s2, g1, k, y); y = sub (y, mul (k, a.bp));
                const Svf b = svf (x.s3, x.s4, g2, k, y); y = sub (y, mul (k, b.bp));
            }
            else {
                alignas (16) float yy[4]; _mm_store_ps (yy, y); float* cb = x.fcomb.data();
                const float d = r[V::R_FDEL], fb = r[V::R_FFB]; float a, b; hermiteLR (cb, fmask, x.cw, d, d * 1.0045f, a, b);
                x.s1[0] += 0.7f * (a - x.s1[0]); x.s1[1] += 0.7f * (b - x.s1[1]);
                const float wl = yy[0] + fb * x.s1[0], wr = yy[1] + fb * x.s1[1];
                cb[((x.cw + 1) & fmask) * 2] = wl / std::sqrt (1 + 0.1f * wl * wl); cb[((x.cw + 1) & fmask) * 2 + 1] = wr / std::sqrt (1 + 0.1f * wr * wr);
                const float ng = 0.95f - 0.45f * fb; y = _mm_setr_ps (ng * wl, ng * wr, 0, 0);
            }
            if (hot && x.hpos == 1) y = warm (y);

            // away, place, throw
            const V4 dx = _mm_load_ps (x.dcx), dy = mad (_mm_load_ps (x.dcy), v1 (dcR), sub (y, dx)); _mm_store_ps (x.dcx, y); _mm_store_ps (x.dcy, dy);
            V4 ds = dy;
            if (x.clings) {
                float* cb = x.cl.data(); const V4 a = hermite2 (cb, clmask, x.cw, r[V::R_CLL]), b = hermite2 (cb, clmask, x.cw, r[V::R_CLR]);
                const V4 tp = _mm_shuffle_ps (_mm_unpacklo_ps (a, a), _mm_unpacklo_ps (b, b), _MM_SHUFFLE (3, 2, 1, 0)), wt = _mm_shuffle_ps (tp, tp, _MM_SHUFFLE (3, 3, 3, 0));       // left of a, right of b
                const V4 in = mad (wt, v1 (r[V::R_CLF]), dy), dn = divi (in, _mm_sqrt_ps (mad (mul (in, in), v1 (0.08f), v1 (1))));
                _mm_store_sd (reinterpret_cast<double*> (cb + (size_t) ((x.cw + 1) & clmask) * 2), _mm_castps_pd (dn));
                ds = mul (mad (wt, v1 (0.85f * r[V::R_CLW]), dy), v1 (1.f - 0.27f * r[V::R_CLW] - 0.12f * r[V::R_CLF]));
            }
            V4 fz = _mm_load_ps (x.farZ); fz = mad (v1 (r[V::R_FARLP]), sub (ds, fz), fz); _mm_store_ps (x.farZ, fz);
            alignas (16) float q[4]; _mm_store_ps (q, mul (fz, v1 (r[V::R_POST])));
            if (x.related) {        // no relative may shout: what stays far over the level of the sounds is turned down
                x.most += relDn * (q[0] * q[0] + q[1] * q[1] - x.most); x.held1 += relDn * ((x.most > roof ? std::sqrt (roof / x.most) : 1.f) - x.held1); q[0] *= x.held1; q[1] *= x.held1;
            }
            const float ol = q[0] * r[V::R_PLL] + q[1] * r[V::R_PRL], orr = q[1] * r[V::R_PRR] + q[0] * r[V::R_PLR];
            out[0] += ol; out[1] += orr; out[2] += ol * r[V::R_TE]; out[3] += orr * r[V::R_TE]; out[4] += ol * r[V::R_TS]; out[5] += orr * r[V::R_TS];
            if (x.riftRun >= 0) { x.riftHalf += ol + orr; if (++x.riftPhase == os) { rift.take (x.riftRun, x.id, x.riftHalf); x.riftHalf = 0; x.riftPhase = 0; } }
            out += 8;
            }
        }
        };
        if (os == 2) inner (std::integral_constant<int, 2>()); else inner (std::integral_constant<int, 1>());
        n -= m; x.tickLeft -= m; into += m; x.age += m;
    }
}

template float Engine::curveValT<PD_ARCH> (int, int, float, float, uint32_t) const;
template void Engine::renderVoiceT<PD_ARCH> (Voice&, float*, int);
} // namespace pd
