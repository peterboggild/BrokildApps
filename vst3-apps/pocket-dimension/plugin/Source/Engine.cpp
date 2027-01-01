#include "Engine.h"
#include <cstdlib>

namespace pd {
#ifdef PD_BREAKABLE
int pdBreak = 0;                        // the bench puts faults in on purpose, to see its checks fail
#define PD_BRK(n) (pdBreak == (n))
#else
#define PD_BRK(n) false
#endif

static inline double beatsOfLength (int i) { static const double b[10] = { 0, .125, .25, .5, 1, 2, 4, 8, 16, 32 }; return b[i]; }
static inline double beatsOfEcho (int i)   { static const double b[9] = { .125, .25, 1. / 3, .5, .75, 2. / 3, 1, 1.5, 2 }; return b[i]; }

#include <intrin.h>
static bool hasAvx2()
{
    int r[4]; __cpuid (r, 0); if (r[0] < 7) return false;
    __cpuid (r, 1); if (! (r[2] & (1 << 27)) || ! (r[2] & (1 << 12)) || (_xgetbv (0) & 6) != 6) return false;
    __cpuidex (r, 7, 0); return (r[1] & (1 << 5)) != 0;
}
static const bool AVX2 = hasAvx2();
bool benchNoAvx = false;

// ------------------------------------------------------------------ curves
/*  Every shape ARRIVES at 0, the value the sound itself names. FALL comes from
    above, RISE from below, the others leave and return.                      */
static float shapeRaw (int s, float t)
{
    const float u = 1.f - t;
    switch (s) {
        case 0: return std::pow (u, 1.35f);
        case 1: return -std::pow (u, 1.35f);
        case 2: { const float q = std::pow (t, 0.8f); return std::sin (3.14159265f * q) * (1.f - 0.18f * std::sin (6.2831853f * q)); }
        case 3: {   // each bounce shorter and lower than the one before
            float a = 0, w = 0.34f, h = 1;
            while (a + w < t && w > 0.004f) { a += w; w *= 0.70f; h *= 0.66f; }
            const float x = clampf ((t - a) / w, 0, 1);
            return t > 0.985f ? 0.f : h * (a == 0.f ? 1.f - x * x : 4.f * x * (1.f - x));
        }
        case 4: {   // uneven treads, short slides between them
            static const float at[7] = { 0.f, .19f, .31f, .52f, .61f, .79f, .91f }, lv[8] = { 1.f, .71f, .83f, .46f, .55f, .22f, .09f, 0.f };
            int i = 6; while (i > 0 && t < at[i]) --i;
            const float to = i < 6 ? at[i + 1] : 1.f, x = (t - at[i]) / (to - at[i]);
            return lerp (lv[i], lv[i + 1], smooth01 ((x - 0.72f) / 0.28f));
        }
        case 5: return std::pow (u, 0.6f) * (0.62f * std::sin (6.2831853f * (1.13f * t + 0.09f)) + 0.38f * std::sin (6.2831853f * (2.89f * t * (0.7f + 0.3f * t) + 0.31f)));
        default: return 0;
    }
}
ShapeTables::ShapeTables() { for (int s = 0; s < 6; ++s) { for (int i = 0; i <= CURVE_N; ++i) t[s][i] = shapeRaw (s, (float) i / CURVE_N); t[s][CURVE_N + 1] = t[s][CURVE_N]; } }
const ShapeTables& shapes() { static const ShapeTables s; return s; }

void Engine::setCurve (int which, const CurvePoint* pts, int n)
{
    if (which < 0 || which >= NUM_CURVES || n < 1) return;
    const int to = 1 - curveIx[which].load (std::memory_order_acquire);
    CurveData& c = curves[which][to];
    c.n = std::min (n, MAX_POINTS);
    for (int i = 0; i < c.n; ++i) c.pt[i] = { clampf (pts[i].t, 0, 1), clampf (pts[i].v, -1, 1) };
    std::stable_sort (c.pt, c.pt + c.n, [] (const CurvePoint& a, const CurvePoint& b) { return a.t < b.t; });
    //  monotone cubic: smooth, and never beyond the points that were drawn
    float m[MAX_POINTS] = {};
    for (int i = 1; i + 1 < c.n; ++i) {
        const float d0 = (c.pt[i].v - c.pt[i - 1].v) / std::max (1e-4f, c.pt[i].t - c.pt[i - 1].t), d1 = (c.pt[i + 1].v - c.pt[i].v) / std::max (1e-4f, c.pt[i + 1].t - c.pt[i].t);
        m[i] = d0 * d1 <= 0 ? 0 : 2 * d0 * d1 / (d0 + d1);
    }
    for (int i = 0; i <= CURVE_N; ++i) {
        const float t = (float) i / CURVE_N; int k = 0;
        while (k + 1 < c.n && c.pt[k + 1].t < t) ++k;
        if (t <= c.pt[0].t) { c.tab[i] = c.pt[0].v; continue; }
        if (k + 1 >= c.n)   { c.tab[i] = c.pt[c.n - 1].v; continue; }
        const float h = std::max (1e-4f, c.pt[k + 1].t - c.pt[k].t), x = clampf ((t - c.pt[k].t) / h, 0, 1), x2 = x * x, x3 = x2 * x;
        c.tab[i] = (2 * x3 - 3 * x2 + 1) * c.pt[k].v + (x3 - 2 * x2 + x) * h * m[k] + (3 * x2 - 2 * x3) * c.pt[k + 1].v + (x3 - x2) * h * m[k + 1];
    }
    curveIx[which].store (to, std::memory_order_release);
}
int Engine::getCurve (int which, CurvePoint* out) const
{
    const CurveData& c = curves[which][curveIx[which].load (std::memory_order_acquire)];
    for (int i = 0; i < c.n; ++i) out[i] = c.pt[i];
    return c.n;
}
float Engine::curveAt (int which, float t) const
{
    static const int S[4] = { P_pshp, P_cshp, P_fshp, P_lshp }, B[3] = { P_pbend, P_cbend, P_fbend };
    return curveValT<0> (which, (int) getParam (S[which]), which < 3 ? getParam (B[which]) * 0.01f : 0.f, t, hash32 (0xD1Au, soundSeed.load()));
}

// ------------------------------------------------------------------ set-up
Engine::Engine()
{
    v.reset (new Voice[SLOTS]);
    for (int i = 0; i < NUM_PARAMS; ++i) { p[i].store (specs()[i].def); cur[i] = knob[i] = specs()[i].def; }
    const CurvePoint init[3] = { { 0, 1 }, { 0.4f, 0.25f }, { 1, 0 } };
    for (int c = 0; c < NUM_CURVES; ++c) { curveIx[c].store (0); setCurve (c, init, 3); }
    for (int i = 0; i < 128; ++i) { pinned[i].store (0); pinSeed[i].store (0); pinKin[i].store (0); }
    shapes();
}

void Engine::prepare (double rate, int)
{
    sr = rate; os = rate < 70000 ? 2 : 1; osr = rate * os;
    int n = 1024; while (n < osr / 22.0 + 16) n *= 2;
    for (int i = 0; i < SLOTS; ++i) { v[i].comb.assign ((size_t) n * 2, 0); v[i].fcomb.assign ((size_t) n * 2, 0); v[i].cl.assign ((size_t) n * 2, 0); }
    rift.prepare (rate); riftL.assign (TICK, 0); riftR.assign (TICK, 0);
    bus.assign ((size_t) TICK * 2 * 8, 0);
    echo.prepare (rate); space.prepare (rate);
    reset();
}

void Engine::reset()
{
    for (int i = 0; i < SLOTS; ++i) v[i].on = false;
    nPend = 0; hits = 0; nextId = 1; pedal = false; tickLeft = 0; beat = tr.ppq;
    dec.reset(); rift.reset(); echo.reset(); space.reset(); lc1.reset(); lc2.reset(); snap.store (true);
    duckD = duckT = 1; fxQuiet = 1 << 30; lastStep = -1; lastLc = 0; lastLow = lastHigh = 0;
    bendNow = bendTarget; wheelNow = wheelTarget; mDry = mEcho = mSpace = mL = mR = 0; std::memset (scope, 0, sizeof scope);
}

void Engine::setParam (int id, float x) { if (id >= 0 && id < NUM_PARAMS) p[id].store (clampParam (id, x), std::memory_order_relaxed); }

bool Engine::loadValues (const char* s)
{
    bool good = true;
    while (*s) {
        while (*s == ' ' || *s == '\n') ++s;
        if (! *s) break;
        const char* e = std::strchr (s, '='); if (! e) return false;
        const std::string id (s, e); s = e + 1;
        const char* q = s; while (*q && *q != ' ' && *q != '\n') ++q;
        const std::string val (s, q); s = q;
        static const char* CN[4] = { "pcurve", "ccurve", "fcurve", "lcurve" };
        int c = -1; for (int i = 0; i < 4; ++i) if (id == CN[i]) c = i;
        if (c >= 0) {
            CurvePoint pt[MAX_POINTS]; int n = 0; const char* a = val.c_str();
            while (*a && n < MAX_POINTS) { char* z; pt[n].t = std::strtof (a, &z); if (*z != ':') break; pt[n].v = std::strtof (z + 1, &z); ++n; a = *z == ',' ? z + 1 : z; }
            setCurve (c, pt, n); continue;
        }
        const int i = findParam (id.c_str());
        if (i < 0) { good = false; continue; }
        const Spec& sp = specs()[i];
        float x = 0; bool found = false;
        if (sp.kind == Kind::Choice) for (int k = 0; k <= (int) sp.hi; ++k) { std::string nm = choiceName (i, k); for (auto& ch : nm) if (ch == ' ') ch = '_'; if (nm == val) { x = (float) k; found = true; } }
        if (! found) { char* z; x = std::strtof (val.c_str(), &z); if (z == val.c_str() || *z) { good = false; continue; } }
        if (x < sp.lo - 1e-4f * std::fabs (sp.lo) || x > sp.hi * (1.0001f)) good = false;
        setParam (i, x);
    }
    return good;
}
bool Engine::loadSound (int ix)
{
    const auto& all = sounds(); if (ix < 0 || ix >= (int) all.size()) return false;
    for (int i = 0; i < NUM_PARAMS; ++i) if (i != P_volume) setParam (i, specs()[i].def);
    const bool good = loadValues (all[ix].values);
    soundSeed.store ((uint32_t) all[ix].seed); for (auto& q : pinned) q.store (0);
    snap.store (true);
    return good;
}

void Engine::give (Ready& r) const
{
    for (int i = 0; i < NUM_PARAMS; ++i) r.v[i] = getParam (i);
    for (int c = 0; c < NUM_CURVES; ++c) r.c[c] = curves[c][curveIx[c].load (std::memory_order_acquire)];
    r.seed = soundSeed.load(); r.blood = blood.load();
}
void Engine::take (const Ready& r)
{
    for (int i = 0; i < NUM_PARAMS; ++i) if (i != P_volume) setParam (i, r.v[i]);
    for (int c = 0; c < NUM_CURVES; ++c) { const int to = 1 - curveIx[c].load(); curves[c][to] = r.c[c]; curveIx[c].store (to, std::memory_order_release); }
    soundSeed.store (r.seed); blood.store (r.blood); for (auto& q : pinned) q.store (0);
    snap.store (true);
}
const std::vector<Engine::Ready>& readySounds()
{
    static const std::vector<Engine::Ready> all = [] {
        std::vector<Engine::Ready> a (sounds().size());
        for (size_t i = 0; i < a.size(); ++i) { Engine e; e.loadSound ((int) i); e.give (a[i]); }
        return a; }();
    return all;
}

// ------------------------------------------------------------------ playing
double Engine::linesBeats (int land) const { static const double bars[6] = { 0, 0, 1, 2, 4, 8 }; return land == 1 ? 1.0 : bars[land] * tr.beatsPerBar; }

/*  Lines are counted from where the bars of the song begin; beats from the song's own start. A hand or a host is never
    exact to the sample, so a note that is on a line, or just has room, by less than a thousandth of a beat counts as
    being so: the same bar played again gives the same line again.                                                     */
double Engine::lineAfter (double from, double g, double room) const
{
    double o = 0;
    if (g >= tr.beatsPerBar - 1e-9 && tr.playing && tr.beatsPerBar > 0) { o = tr.barAt - std::floor (tr.barAt / tr.beatsPerBar + 1e-4) * tr.beatsPerBar; if (o < 1e-3) o = 0; }
    double e = o + std::ceil ((from - o) / g + 1e-3 / g) * g;
    if (PD_BRK (25)) e = o + std::ceil ((from - o) / g + 1e-6) * g;
    while (e - from < room - (PD_BRK (25) ? 0 : 1e-3)) e += g;
    return e;
}

static inline double clampd (double x) { return std::min (1.0, std::max (0.0, x)); }

void Engine::setTransport (const Transport& t)
{
    const bool was = tr.playing; tr = t; tr.bpm = std::min (400.0, std::max (20.0, t.bpm)); if (PD_BRK (26)) tr.beatsPerBar = std::floor (tr.beatsPerBar + 0.5);
    if (! t.playing) return;
    const double diff = t.ppq - beat;
    //  a jump of the song moves the lines the running events aim for with it: they keep their time left
    //  and then to the nearest line of the same grid, if the jump was not by whole lines
    auto near = [&] (double end, double g) {
        const double left = end - t.ppq; if (left <= 0 || g <= 0) return end;
        const double l1 = lineAfter (end - 0.5 * g, g, 0), e = l1 - t.ppq < 0.25 * left - 1e-3 ? lineAfter (t.ppq, g, 0.25 * left) : l1;
        return std::fabs (e - end) < 1e-3 || PD_BRK (20) ? end : e; };
    if (std::fabs (diff) > 0.02 || ! was) for (auto& r : rift.run) if (r.state) { const double was_ = r.line + diff, e = near (was_, r.grid), a = was_ - t.ppq, b = e - t.ppq; r.line = e; if (a > 1e-6 && b != a) r.total = std::max (1.0, r.total * b / a); }
    if (std::fabs (diff) > 0.02 || ! was) for (int i = 0; i < SLOTS; ++i) if (v[i].on && v[i].landing) {
        Voice& x = v[i]; x.beatStart += diff; x.beatEnd += diff; const double e = near (x.beatEnd, x.grid);
        if (e != x.beatEnd) { x.tBase = x.tBase + (1.0 - x.tBase) * clampd ((t.ppq - x.beatStart) / std::max (1e-9, x.beatEnd - x.beatStart)); x.beatStart = t.ppq; x.beatEnd = e; }
    }
    beat = t.ppq;
}

void Engine::noteOn (int note, float vel)
{
    if (vel <= 0) { noteOff (note); return; }
    if (! start (note, vel) && nPend < 32) pend[nPend++] = { note, vel, false };
}

void Engine::beginEnd (Voice& x, float seconds)
{
    const float st = (float) (TICK / (std::max (0.0004, (double) seconds) * sr));
    x.fadeStep = x.ending ? std::max (x.fadeStep, st) : st; x.ending = true;
}

bool Engine::start (int note, float vel, bool up)
{
    const int cap = clampf (getParam (P_voices), 1, MAX_VOICES);
    int live = 0, slot = -1;
    for (int i = 0; i < SLOTS; ++i) { if (! v[i].on) { if (slot < 0) slot = i; } else if (! v[i].stolen) ++live; }
    while (live >= cap) {
        int pick = -1; double best = -1e18;
        for (int i = 0; i < SLOTS; ++i) if (v[i].on && ! v[i].stolen) {
            const double sc = (double) v[i].age + (v[i].ending ? 1e12 * (1.0 - v[i].fade) + 1e11 : 0) + (v[i].held ? 0 : 1e10);
            if (sc > best) { best = sc; pick = i; }
        }
        if (pick < 0) break;
        v[pick].stolen = true; beginEnd (v[pick], 0.005f); --live; if (PD_BRK (1)) v[pick].on = false;
    }
    if (slot < 0) return false;

    Voice& x = v[slot];
    x.on = x.held = x.fresh = true; x.sustained = x.ending = x.stolen = false;
    x.id = nextId++; x.note = note; x.vel = clampf (vel, 0, 1); x.age = 0; x.time = 0; x.fade = 1; x.fadeStep = 0; x.tickLeft = 0; x.tickNo = 0;
    x.seedKey = hash32 (0xD1Au, soundSeed.load()); x.seedHit = hash32 (0xB17u, soundSeed.load() + (uint32_t) (note - 60), ++hits);
    if (snap.load() || activeVoices() <= 1) { for (int i = 0; i < NUM_PARAMS; ++i) knob[i] = getParam (i); frontControls(); }

    //  what the key means: a relative of the sound, or a pitch
    x.related = false; x.keySt = 0; x.even = x.held1 = 1; x.most = 0;
    if ((int) getParam (P_keys) == 0) {
        const int k = note & 127; const bool pin = pinned[k].load() != 0;
        const float kin = pin ? pinKin[k].load() : getParam (P_kinship) * 0.01f;
        if (pin || (note != 60 && kin > 0.001f)) relate (x, (pin && ! PD_BRK (13) ? pinSeed[k].load() : hash32 (blood.load(), soundSeed.load(), (uint32_t) k)) + (PD_BRK (12) ? hits : 0), kin);
        else x.keySt = held (60.f + cur[P_tune]) - 60.f - cur[P_tune];
    }
    else {
        x.seedKey = hash32 (0xD1Au, soundSeed.load() + (uint32_t) (note - 60));
        x.keySt = ((int) getParam (P_keys) == 2 ? held ((float) note + cur[P_tune]) - cur[P_tune] : (float) note) - 60.f;
    }
    x.rng.seed (getParam (P_vary) > 0 || PD_BRK (7) ? hash32 (x.seedKey, (uint32_t) (getParam (P_vary) * 100), x.seedHit) : x.seedKey);
    const float* c = x.related ? x.own : cur;
    x.stayTo = 2; x.staySpeed = 1; x.stayN = 0; x.riftRun = -1; x.riftHalf = 0; x.riftPhase = 0; x.clings = false; x.clPh = hashU (x.seedKey, 33); x.hw = 0;
    for (int i = 0; i < 4; ++i) { x.wanPh[i] = hashU (x.seedKey, 34, i) * 0.999; x.wan[i] = 0; }
    for (auto& q : x.hs) for (int i = 0; i < 4; ++i) q[i] = i < 2 ? 0.17716f : 0.f;                    // the drive rests on its bias
    for (auto& q : x.hx) for (int i = 0; i < 4; ++i) q[i] = i < 2 ? 0.18f : 0.f;
    x.t = 0; x.stayDir = 1; x.stayDone = false; x.landing = false; x.tBase = 0;
    const int ls = (int) c[P_lensync], ld = (int) c[P_land];
    x.lenBeats = (ls ? beatsOfLength (ls) : c[P_len] * tr.bpm / 60.0) * c[P_stretch];
    if (ld && tr.playing && (int) getParam (P_hold) != 1) {
        x.grid = linesBeats (ld); const double e = lineAfter (beat, x.grid, 0.25 * x.lenBeats);
        x.landing = true; x.beatStart = beat; x.beatEnd = e + (PD_BRK (2) ? 0.003 * tr.bpm / 60 : 0);
    }
    if (c[P_rift] > 0.5f) askRift (x);
    for (int i = 0; i < NLIFE; ++i) { x.lifePh[i] = hashU (x.seedKey, 31, i) * 0.999; x.lifeK[i] = -1; }
    x.ripPh = 0; x.ripN = 0; x.ripV = 0; x.ripD = x.ripT = 1;
    x.m1 = x.m2 = 0; for (int i = 0; i < 3; ++i) x.h1[i] = x.h2[i] = 0;
    std::memset (x.r, 0, sizeof x.r); std::memset (x.dr, 0, sizeof x.dr);
    std::memset (x.gz1, 0, sizeof x.gz1); std::memset (x.gz2, 0, sizeof x.gz2);
    for (int i = 0; i < 4; ++i) { x.gg[i] = 0.1f; x.gk[i] = 1; x.ga[i] = 0.9f; x.gpL[i] = x.gpR[i] = 0.7f; x.gNorm[i] = 0; }
    x.gNext = 0; x.gWait = 0.02f; x.gOscLp = 0; x.gProb = 0;
    std::memset (x.mzr, 0, sizeof x.mzr); std::memset (x.mzi, 0, sizeof x.mzi);
    for (float* q : { x.mc, x.ms, x.mg }) std::fill (q, q + MAX_MODES, 0.f);              // eight at a time may reach past the last one
    std::fill (x.comb.begin(), x.comb.end(), 0.f); std::fill (x.fcomb.begin(), x.fcomb.end(), 0.f); std::fill (x.cl.begin(), x.cl.end(), 0.f);
    x.cw = 0; x.combLp[0] = x.combLp[1] = x.bodyPrev[0] = x.bodyPrev[1] = 0;
    for (float* a : { x.foldPrev, x.s1, x.s2, x.s3, x.s4, x.dcx, x.dcy, x.farZ }) for (int i = 0; i < 4; ++i) a[i] = 0;
    x.hot = false; x.hotMix = -1;       // the drive rests on its bias
    x.fmode = (int) c[P_fmode]; x.hpos = (int) c[P_hpos];
    x.modes = (int) c[P_bmodes];
    setupBank (x, 0, (int) c[P_copies1]); setupBank (x, 1, (int) c[P_copies2]);
    //  three orders of resonances: a tube's, a stiff bar's, and none
    for (int k = 0; k < MAX_MODES; ++k) {
        const float n = (float) k;
        x.mrat[0][k] = std::log2 (n + 1.f);
        x.mrat[1][k] = 2.f * std::log2 ((n + 1.5f) / 1.5f) * 0.80f + 0.02f * hashB (x.seedKey, 41, k);
        x.mrat[2][k] = (n == 0 ? 0.f : 5.0f * (n + 0.85f * hashU (x.seedKey, 42, k)) / (float) x.modes);
        x.mrnd[k] = hashB (x.seedKey, 43, k);
        const float pn = 0.85f * hashB (x.seedKey, 44, k), a = (0.55f + 0.45f * hashU (x.seedKey, 45, k)) * (hashU (x.seedKey, 46, k) < 0.5f ? -1.f : 1.f);
        x.mL[k] = a * std::sqrt (0.5f * (1 - pn)); x.mR[k] = a * std::sqrt (0.5f * (1 + pn));
    }
    x.view = EventView(); x.view.id = x.id; x.view.note = note;
    if (up) release (x);                // its key was let go before there was room for it
    return true;
}

/*  A relative: every value of the sound moved by this key's own numbers. The table
    says how far at KINSHIP 100; pitch steps are whole semitones, shapes only change
    from the middle up, and what decides how loud and how sharp it is moves least.  */
void Engine::relate (Voice& x, uint32_t s, float K)
{
    x.related = true;
    for (int i = 0; i < NUM_PARAMS + 8; ++i) { x.mulBy[i] = 1; x.addTo[i] = 0; }
    auto r = [&] (int id) { return 0.5f * (hashB (s, 901, id) + hashB (s, 902, id)) * 1.35f; };          // mostly near the middle
    auto u = [&] (int id) { return hashU (s, 903, id); };
    static const struct { int id; float oct; } M[] = { { P_len, 1.3f }, { P_front, 1.5f }, { P_end, 1.0f }, { P_edgelen, 1.f }, { P_fcut, 1.1f }, { P_rrate, 1.8f }, { P_gdens, 2.2f }, { P_gcol, 1.5f }, { P_bloss, 1.2f }, { P_lrate, 1.5f }, { P_det1, 1.f }, { P_det2, 1.f } };
    static const struct { int id; float by; } A[] = { { P_pbend, 60 }, { P_cbend, 60 }, { P_fbend, 60 }, { P_loose, 45 }, { P_contour, 24 }, { P_edge, 30 }, { P_shape1, 42 }, { P_shape2, 42 }, { P_spread1, 55 }, { P_spread2, 55 }, { P_ratio2, 13 },
        { P_pm12, 24 }, { P_pm21, 14 }, { P_selfm, 10 }, { P_ring, 24 }, { P_fold, 20 }, { P_fres, 16 }, { P_heat, 14 }, { P_bsize, 12 }, { P_bmat, 45 }, { P_bmix, 22 }, { P_rrush, 1.8f }, { P_rgrow, 50 }, { P_pan, 40 }, { P_faraway, 14 }, { P_techo, 18 }, { P_tspace, 18 }, { P_life, 20 }, { P_famt, 12 }, { P_follow2, 90 }, { P_cbody, 12 }, { P_cspread, 40 }, { P_cbetw, 20 }, { P_cling, 20 } };
    static const int S[] = { P_pamt, P_camt, P_lamt, P_rcol, P_rfil, P_rpit, P_rlev, P_glev, P_gbody, P_cshape, P_cgrain };
    for (auto& m : M) x.mulBy[m.id] = fexp2 (m.oct * K * r (m.id));
    for (auto& a : A) if (cur[a.id] != 0 || K > 0.3f) x.addTo[a.id] = a.by * K * r (a.id);
    if (x.mulBy[P_fcut] < 1) x.mulBy[P_fcut] = std::sqrt (x.mulBy[P_fcut]);         // darker is also softer: less far that way
    for (int id : S) x.mulBy[id] = 1 + 0.75f * K * r (id);
    if (u (1) < 0.55f * K) x.mulBy[P_lamt] *= -1;
    if (u (2) < 0.7f * (K - 0.45f)) x.mulBy[P_pamt] *= -1;
    if (cur[P_fres] > 70) x.addTo[P_fres] = std::min (0.f, x.addTo[P_fres]);
    static const int SH[] = { P_pshp, P_cshp, P_rshape };      // not the filter's: that one decides whether anything is heard at all
    for (int id : SH) if (u (id) < 0.9f * (K - 0.35f)) { const int n = id == P_rshape ? 4 : 7; x.addTo[id] = (float) ((int) (hashU (s, 904, id) * n * 0.9999f)) - cur[id]; }
    if ((int) cur[P_lensync]) { const float n = std::floor (1.7f * K * r (3) + 0.5f); if (cur[P_lensync] + n >= 1) x.addTo[P_lensync] = n; }
    if ((int) cur[P_rsync]) { const float n = std::floor (2.2f * K * r (4) + 0.5f); if (cur[P_rsync] + n >= 1 && cur[P_rsync] + n <= 8) x.addTo[P_rsync] = n; }
    if (cur[P_lev1] + cur[P_lev2] < 1) { x.mulBy[P_gdens] = std::max (1.f, x.mulBy[P_gdens]); x.mulBy[P_gbody] = 1; x.mulBy[P_glev] = 1; }          // grain is all there is
    x.keySt = std::floor (15.f * K * r (5) + 0.5f);
    x.keySt = held (60.f + cur[P_tune] + x.keySt) - 60.f - cur[P_tune];
    if (u (6) < 2.f * K) x.seedKey = hash32 (0xD1Au, soundSeed.load(), s);       // its own insides, too
    for (int i = 0; i < NUM_PARAMS; ++i) x.own[i] = clampf (cur[i] * x.mulBy[i] + x.addTo[i], specs()[i].lo, specs()[i].hi);
    x.own[P_fcut] = std::max (x.own[P_fcut], std::min (cur[P_fcut], 2.f * cur[P_lowcut]));
    //  a relative whose filter and level miss each other would be far softer than its family: told beforehand, and made up for
    x.even = fexp2 (clampf (0.75f * (guess (cur, 0, hash32 (0xD1Au, soundSeed.load())) - guess (x.own, x.keySt, x.seedKey)), -8.f, 18.f) / 6.0206f);
}

/*  Roughly how loud an event will be, in dB, from its values alone: the energy of
    both sources' partials and of the grain behind the filter, as the ear weighs it,
    at ten points of the way; the loudest counts.                                  */
float Engine::guess (const float* c, float keySt, uint32_t seed) const
{
    float top = 0; const float ct = c[P_contour] * 0.01f, act = std::fabs (ct), k = 0.8f + 7.2f * act, em = fexp2 (-1.4427f * k), res = c[P_fres] * 0.01f; const int mode = (int) c[P_fmode];
    const float q = std::max (0.06f, 1.8f * fpow (1.001f - res, 1.4f)), dur = (int) c[P_lensync] ? (float) (beatsOfLength ((int) c[P_lensync]) * 60 / tr.bpm) : c[P_len];
    for (int j = 0; j < 10; ++j) {
        const float t = 0.02f + 0.106f * j, cc = curveValT<0> (C_COLOUR, (int) c[P_cshp], c[P_cbend] * 0.01f, t, seed) * c[P_camt] * 0.01f, pc = curveValT<0> (C_PITCH, (int) c[P_pshp], c[P_pbend] * 0.01f, t, seed) * c[P_pamt] / 12.f;
        const float fc = std::min (20000.f, c[P_fcut] * fexp2 ((c[P_fkey] * 0.01f * keySt + c[P_famt] * curveValT<0> (C_FILTER, (int) c[P_fshp], c[P_fbend] * 0.01f, t, seed)) / 12.f)), b1 = 8.78136f + (keySt - 9.f + c[P_tune]) / 12.f;
        auto heardAt = [&] (float f) {
            const float x = f / fc, x2 = x * x, d = (1 - x2) * (1 - x2), y = f / c[P_lowcut], y4 = y * y * y * y, z = f / 1700.f;
            const float h = mode == 0 ? 1.f / ((d + q * q * x2) * (d + 2.1f * x2)) : mode == 1 ? (q * q * x2 / (d + q * q * x2)) * (q * q * x2 / (d + q * q * x2)) * 4.f : 0.6f;
            return h * y4 / (1 + y4) * (1.f + 1.5f * z * z / (1 + z * z)) * (f < 17000.f ? 1.f : 0.f); };
        float e = 0;
        for (int w = 0; w < 2; ++w) {
            const float sp = clampf (c[w ? P_shape2 : P_shape1] * 0.01f + cc * c[P_cshape] * 0.01f, 0, 1) * 4.f, sd = clampf (c[w ? P_spread2 : P_spread1] * 0.01f + cc * c[P_cspread] * 0.01f, -1, 1), ex = 1.f + (sd >= 0 ? 0.42f : 0.55f) * sd, lv = c[w ? P_lev2 : P_lev1] * 0.01f;
            if (lv <= 0) continue; const int s = std::min (3, (int) sp); const float sf = sp - s, b = b1 + (w ? c[P_ratio2] / 12.f + pc * c[P_follow2] * 0.01f : pc); float all = 0, in = 0;
            for (int h = 1; h < 25; ++h) { const float lh = flog2 ((float) h), co[5] = { h == 1 ? 1.f : 0.f, (h & 1) ? fexp2 (-1.25f * lh) : 0.f, 1.f / h, fexp2 (-0.42f * lh), 0.55f }, a = lerp (co[s], co[s + 1], sf); all += a * a; in += a * a * heardAt (fexp2 (b + ex * lh)); }
            e += lv * lv * in / all;
        }
        const float gl = c[P_glev] * 0.013f; if (gl > 0) for (float o : { -1.6f, -0.8f, 0.f, 0.8f, 1.6f }) e += 0.08f * gl * gl * heardAt (c[P_gcol] * fexp2 (o));
        const float bm = c[P_bmix] * 0.01f; if (bm > 0) {
            float r = 0; const float bf = 261.6f * fexp2 ((c[P_bsize] + c[P_bkey] * 0.01f * keySt + cc * c[P_cbody]) / 12.f); for (int m = 0; m < 6; ++m) r += heardAt (std::min (16000.f, bf * fexp2 (0.65f * m)));
            e = (1 - bm) * e + bm * 0.03f * r; }
        const float lev = act < 0.005f ? 1.f : lerp (1.f, ct > 0 ? (fexp2 (-1.4427f * k * t) - em) / (1 - em) : (fexp2 (1.4427f * k * (t - 1)) - em) / (1 - em), std::min (1.f, act * 2.5f)), fr = std::min (1.f, t * dur * c[P_stretch] / c[P_front]);
        top = std::max (top, e * lev * fr * fr);
    }
    return 4.3429f * std::log (top + 1e-6f);
}

//  the nearest note of the scale; exactly between two the lower one
float Engine::held (float pitch) const
{
    static const uint16_t SC[10] = { 0, 0x5AD, 0x5AB, 0x5B3, 0x9AD, 0x6AD, 0xAB5, 0x4A9, 0x555, 0x081 };       // bit n: n semitones over the root
    const int sc = (int) getParam (P_scale), root = (int) getParam (P_root); if (sc == 0) return pitch;
    float best = pitch, d = 99; const int at = (int) std::floor (pitch);
    for (int k = at - 7; k <= at + 8; ++k) if (SC[sc] >> (((k - root) % 12 + 12) % 12) & 1) { const float q = std::fabs ((float) k - pitch); if (q < d - 1e-4f) { d = q; best = (float) k; } }
    return best;
}

void Engine::newBlood() { blood.store (hash32 (blood.load(), 0xB100Du) | 1u); }
void Engine::keep (int note, bool yes)
{
    const int k = note & 127; if (! yes) { pinned[k].store (0); return; }
    if (pinned[k].load()) return;
    pinSeed[k].store (hash32 (blood.load(), soundSeed.load(), (uint32_t) k)); pinKin[k].store (k == 60 ? 0.f : getParam (P_kinship) * 0.01f); pinned[k].store (1);
}
std::string Engine::family() const
{
    char b[64]; std::snprintf (b, sizeof b, "blood=%u", blood.load()); std::string s = b;
    for (int k = 0; k < 128; ++k) if (kept (k)) { std::snprintf (b, sizeof b, " keep=%d:%u:%.9g", k, pinSeed[k].load(), pinKin[k].load()); s += b; }
    return s;
}
void Engine::setFamily (const std::string& s)
{
    unsigned u = 0; int k = 0; float f = 0; bool now[128] = {};
    for (size_t a = 0; a < s.size();) {
        size_t z = s.find (' ', a); if (z == std::string::npos) z = s.size(); const std::string w = s.substr (a, z - a); a = z + 1;
        if (std::sscanf (w.c_str(), "blood=%u", &u) == 1) blood.store (u);
        else if (std::sscanf (w.c_str(), "keep=%d:%u:%f", &k, &u, &f) == 3 && k >= 0 && k < 128) { pinSeed[k].store (u); pinKin[k].store (f); pinned[k].store (1); now[k] = true; }
    }
    for (int i = 0; i < 128; ++i) if (! now[i]) pinned[i].store (0);
}
std::string Engine::saveState() const
{
    std::string s = "PkDm1"; char b[64];
    std::snprintf (b, sizeof b, " seed=%u blood=%u", soundSeed.load(), blood.load()); s += b;
    for (int i = 0; i < NUM_PARAMS; ++i) { std::snprintf (b, sizeof b, " %s=%.9g", specs()[i].id, getParam (i)); s += b; }
    static const char* CN[4] = { "pcurve", "ccurve", "fcurve", "lcurve" };
    for (int c = 0; c < NUM_CURVES; ++c) { CurvePoint pt[MAX_POINTS]; const int n = getCurve (c, pt); s += std::string (" ") + CN[c] + "="; for (int i = 0; i < n; ++i) { std::snprintf (b, sizeof b, "%s%.9g:%.9g", i ? "," : "", pt[i].t, pt[i].v); s += b; } }
    for (int k = 0; k < 128; ++k) if (kept (k)) { std::snprintf (b, sizeof b, " keep=%d:%u:%.9g", k, pinSeed[k].load(), pinKin[k].load()); s += b; }
    return s;
}
bool Engine::loadState (const std::string& s)
{
    if (s.compare (0, 5, "PkDm1") != 0) return false;
    for (int i = 0; i < NUM_PARAMS; ++i) setParam (i, specs()[i].def);          // what an older state does not name
    for (auto& q : pinned) q.store (0);
    size_t a = 5; bool good = true;
    while (a < s.size()) {
        while (a < s.size() && s[a] == ' ') ++a; size_t z = s.find (' ', a); if (z == std::string::npos) z = s.size();
        const std::string w = s.substr (a, z - a); a = z; unsigned u = 0; int k = 0; float f = 0;
        if (std::sscanf (w.c_str(), "seed=%u", &u) == 1) soundSeed.store (u);
        else if (std::sscanf (w.c_str(), "blood=%u", &u) == 1) blood.store (u);
        else if (std::sscanf (w.c_str(), "keep=%d:%u:%f", &k, &u, &f) == 3) { pinSeed[k & 127].store (u); pinKin[k & 127].store (f); pinned[k & 127].store (1); }
        else if (! w.empty() && ! loadValues (w.c_str())) good = false;          // a value from a newer version is skipped
    }
    snap.store (true); return good;
}

/*  The swell aims for the line the event itself lands on; without LAND for the next
    bar; with the song stopped for the end of the event. Nearer than a quarter of a
    second there is no room to swell: then it takes the line after.                 */
void Engine::askRift (Voice& x)
{
    const float* c = x.related ? x.own : cur; const double bs = tr.bpm / 60.0; double line, g = linesBeats (std::max (2, (int) c[P_land]));
    if (x.landing) { line = x.beatEnd; g = x.grid; while (line - beat < 0.25 * bs - 1e-3) line += g; }
    else if (tr.playing) line = lineAfter (beat, g, 0.25 * bs);
    else { line = beat + std::max (0.3 * bs, x.lenBeats); g = 0; }
    const float vl = lerp (1.f, x.vel * x.vel * 1.6f + 0.1f, c[P_vlev] * 0.01f);
    if (PD_BRK (11)) line += 0.06;
    x.riftRun = rift.begin (x.id, line, (line - beat) / bs * sr, 0.9f * c[P_rift] * 0.01f * vl, x.seedKey);
    if (x.riftRun >= 0) rift.run[x.riftRun].grid = g;
}

void Engine::setupBank (Voice& x, int which, int copies)
{
    static const int HARM[6] = { 0, 48, 32, 24, 20, 16 };
    Bank& b = x.b[which]; copies = std::min (5, std::max (1, copies));
    b.copies = copies; b.harm = HARM[copies]; b.n = copies * b.harm; b.active = b.n;
    const uint32_t s = hash32 (x.seedKey, 100 + which);
    for (int i = 0; i < MAX_PART; ++i) {
        const int hh = i / copies, c = i % copies;
        const float d = copies == 1 ? 0.f : ((float) c / (float) (copies - 1) * 2.f - 1.f) + 0.22f * hashB (s, 5, c);
        b.h[i] = (float) (hh + 1); b.log2h[i] = std::log2 (b.h[i]);
        b.jit[i] = hh == 0 ? 0.f : hashB (s, 1, hh); b.det[i] = d; b.scat[i] = hashB (s, 2, i);
        b.lw1[i] = hashB (s, 3, i); b.lw2[i] = hashB (s, 4, i);
        b.pan[i] = clampf (0.45f * d * (which ? -1.f : 1.f) + (((hh + c + which) & 1) ? 1.f : -1.f) * (0.45f + 0.55f * hashU (s, 6, i)), -1, 1) * std::min (1.f, 0.6f + 0.2f * (float) hh);
        //  the five corners of SHAPE: pure, hollow, full, bright, broken
        const float n = (float) (hh + 1);
        b.corner[0][i] = hh == 0 ? 1.f : (hh < 3 ? 0.06f / n : 0.f); b.corner[1][i] = (hh & 1) ? 0.015f / n : std::pow (n, -1.25f);
        b.corner[2][i] = 1.f / n; b.corner[3][i] = std::pow (n, -0.42f); b.corner[4][i] = hashU (s, 7, hh) < 0.42f ? (0.5f + 1.1f * hashU (s, 8, hh)) : 0.02f;
        b.ph[i] = c == 0 ? 0.10f * hashB (s, 9, i) : hashB (s, 9, i) * 0.5f;
        b.inc[i] = b.dinc[i] = b.aL[i] = b.aR[i] = b.dL[i] = b.dR[i] = b.w[i] = 0;
    }
}

void Engine::noteOff (int note)
{
    for (int i = 0; i < nPend; ++i) if (pend[i].note == note && ! PD_BRK (19)) pend[i].up = true;        // a waiting event still plays: it was struck
    for (int i = 0; i < SLOTS; ++i) if (v[i].on && v[i].held && ! v[i].sustained && v[i].note == note) release (v[i]);
}
//  the key is up: with GATE the same end as at the end of the way, the event's own, as long as STRETCH makes it
void Engine::release (Voice& x)
{
    if (pedal && ! x.sustained) { x.sustained = true; return; }
    x.sustained = x.held = false;
    if ((int) getParam (P_hold) == 2) { const float* c = x.related ? x.own : cur; beginEnd (x, PD_BRK (18) ? cur[P_end] : c[P_end] * fexp2 (0.35f * flog2 (c[P_stretch]))); }
}
void Engine::sustain (bool down)
{
    pedal = down; if (down) return;
    for (int i = 0; i < SLOTS; ++i) if (v[i].on && v[i].sustained) release (v[i]);
}
void Engine::allNotesOff()
{
    if (! PD_BRK (8)) pedal = false;
    nPend = 0;
    for (int i = 0; i < SLOTS; ++i) if (v[i].on) { v[i].held = v[i].sustained = false; beginEnd (v[i], 0.02f); }
    rift.stop (0.02f);
}
int Engine::activeVoices() const { int n = 0; for (int i = 0; i < SLOTS; ++i) n += v[i].on; return n; }
bool Engine::silent() const { return activeVoices() == 0 && nPend == 0 && ! rift.busy() && fxPeak < 1e-5f; }

// ------------------------------------------------------------------ the whole
/*  The front controls act on many others at once. In the middle they do nothing,
    so a sound is what its own values say.                                     */
void Engine::frontControls()
{
    std::memcpy (cur, knob, sizeof knob);
    auto put = [&] (int id, float x) { cur[id] = std::min (specs()[id].hi, std::max (specs()[id].lo, x)); };
    const float tv = knob[P_travel] * 0.01f, st = knob[P_strange] * 0.01f, dn = knob[P_density] * 0.01f, th = knob[P_throwall] * 0.01f, z = knob[P_zip] * 0.01f, zo = std::max (0.f, z), zc = std::max (0.f, -z);
    if (tv != 1.f) for (int id : { P_pamt, P_camt, P_famt, P_lamt, P_faramt }) put (id, knob[id] * tv);
    const float s = clampf (st + 0.35f * zo, -1, 1);
    if (s != 0) {
        for (int id : { P_spread1, P_spread2 }) put (id, s > 0 ? knob[id] + (knob[id] < 0 ? -55.f : 55.f) * s : knob[id] * (1 + s));
        for (int id : { P_pm12, P_pm21, P_selfm }) put (id, s > 0 ? knob[id] + 32.f * s : knob[id] * (1 + 0.8f * s));
        put (P_rirr, knob[P_rirr] + 60.f * s); put (P_life, knob[P_life] + 40.f * s);
    }
    if (dn != 0) {
        put (P_gdens, knob[P_gdens] * fexp2 (4.f * dn)); put (P_glev, knob[P_glev] + (dn > 0 ? 22.f * dn : knob[P_glev] * 0.6f * dn)); put (P_fold, knob[P_fold] + (dn > 0 ? 34.f * dn : knob[P_fold] * dn));
        put (P_heat, knob[P_heat] + (dn > 0 ? 28.f * dn : knob[P_heat] * dn)); put (P_det1, knob[P_det1] * (1 + 0.9f * dn)); put (P_det2, knob[P_det2] * (1 + 0.9f * dn));
    }
    const float fth = th * (1.f + 0.9f * zo) * (1.f - 0.95f * zc);
    if (fth != 1.f) { put (P_rift, knob[P_rift] * std::min (fth, 1.6f)); put (P_techo, knob[P_techo] * fth); put (P_tspace, (knob[P_tspace] + 30.f * zo * std::min (1.f, th)) * fth); }
    if (z != 0) {
        put (P_len, knob[P_len] * fexp2 (1.3f * z)); put (P_end, knob[P_end] * fexp2 (2.f * z)); put (P_sdecay, knob[P_sdecay] * fexp2 (1.6f * z)); put (P_ssize, knob[P_ssize] + 40.f * z);
        put (P_faraway, knob[P_faraway] + (z > 0 ? 32.f * z : knob[P_faraway] * z)); put (P_width, knob[P_width] + 40.f * z);
    }
}

//  VOLUME at its lowest is OFF; the last half dB before it leads there
static inline float gainOf (const float* c)
{
    const float g = std::pow (10.f, 0.05f * (c[P_trim] + c[P_volume])), o = (c[P_volume] - specs()[P_volume].lo) * 2.f;
    return o >= 1.f || PD_BRK (21) ? g : g * std::max (0.f, o);
}

void Engine::engineTick (bool)
{
    const bool sn = snap.exchange (false);
    const float k = 1.f - (float) std::exp (-TICK / (0.010 * sr));
    const Spec* sp = specs();
    for (int i = 0; i < NUM_PARAMS; ++i) {
        const float a = getParam (i);
        if (sn || sp[i].kind == Kind::Int || sp[i].kind == Kind::Choice || std::fabs (a - knob[i]) < 1e-6f * (sp[i].hi - sp[i].lo)) knob[i] = a; else knob[i] += k * (a - knob[i]);
    }
    frontControls();
    bendNow += k * 1.6f * (bendTarget - bendNow); wheelNow += k * (wheelTarget - wheelNow);
    const int st = (int) cur[P_estep], et = (int) cur[P_etime];
    if (sn || cur[P_elow] != lastLow || cur[P_ehigh] != lastHigh || st != lastStep) { lastLow = cur[P_elow]; lastHigh = cur[P_ehigh]; lastStep = st; echo.setFilters (lastLow, lastHigh, st); }
    echo.setTime (beatsOfEcho (et) * 60.0 / tr.bpm, sn);
    if (sn) {   // a new sound starts with its own levels
        outGain = gainOf (cur); elevNow = cur[P_elev] * 0.01f; slevNow = cur[P_slev] * 0.01f; fbNow = 0.94f * std::pow (cur[P_efb] * 0.01f, 0.8f);
        crossNow = cur[P_ecross] * 0.01f; espaceNow = cur[P_espace] * 0.01f; shimNow = cur[P_sshim] * 0.01f;
    }
    space.set (cur[P_ssize] * 0.01f, cur[P_sdecay], cur[P_stone] * 0.01f, cur[P_spre]);
    if (PD_BRK (22)) space.fade = std::min (space.fade, 1);
    if (PD_BRK (23)) { echo.kind = st; echo.stepMix = 1; space.octOn = true; }
    if (PD_BRK (24)) space.preFade = std::min (space.preFade, 1);
    if (cur[P_lowcut] != lastLc) { lastLc = cur[P_lowcut]; lc1.hp (PD_BRK (10) ? 20 : lastLc, 0.5412, sr); lc2.hp (PD_BRK (10) ? 20 : lastLc, 1.3066, sr); }
}

void Engine::process (float* L, float* R, int n)
{
    const FlushDenormals fd;
    const double bps = tr.bpm / 60.0 / sr;
    while (n > 0) {
        if (tickLeft == 0) {
            engineTick (false); tickLeft = TICK; riftAt = 0;        // RIFT works in whole control steps: the same whatever the host's block size
            std::fill (riftL.begin(), riftL.end(), 0.f); std::fill (riftR.begin(), riftR.end(), 0.f); rift.process (riftL.data(), riftR.data(), TICK, beat, bps);
        }
        const int m = std::min (n, tickLeft);
        for (int i = 0; i < nPend; ) if (start (pend[i].note, pend[i].vel, pend[i].up)) { for (int j = i + 1; j < nPend; ++j) pend[j - 1] = pend[j]; --nPend; } else break;
        std::memset (bus.data(), 0, sizeof (float) * 8 * (size_t) (m * os));
        bool any = false;
        for (int i = 0; i < SLOTS; ++i) if (v[i].on) { any = true; if (AVX2 && ! benchNoAvx) renderVoiceT<1> (v[i], bus.data(), m); else renderVoiceT<0> (v[i], bus.data(), m); }

        const float kk = 1.f - (float) std::exp (-1.0 / (0.004 * sr));
        const float elev = cur[P_elev] * 0.01f, slev = cur[P_slev] * 0.01f, fbk = (PD_BRK (4) ? 1.08f : 0.94f) * std::pow (cur[P_efb] * 0.01f, 0.8f), crs = cur[P_ecross] * 0.01f, esp = cur[P_espace] * 0.01f, shm = cur[P_sshim] * 0.01f;
        const float gain = gainOf (cur); const int st = (int) cur[P_estep];
        const float im = 1.f / (float) m, dG = (gain - outGain) * im, dE = (elev - elevNow) * im, dS = (slev - slevNow) * im, dF = (fbk - fbNow) * im, dX = (crs - crossNow) * im, dP = (esp - espaceNow) * im, dO = (shm - shimNow) * im;
        for (int i = 0; i < m; ++i) {
            outGain += dG; elevNow += dE; slevNow += dS; fbNow += dF; crossNow += dX; espaceNow += dP; shimNow += dO;
            alignas (16) float q[8];
            if (os == 2) { dec.push (&bus[(size_t) i * 16]); dec.push (&bus[(size_t) i * 16 + 8]); dec.out (q); }
            else for (int j = 0; j < 6; ++j) q[j] = bus[(size_t) i * 8 + j];
            //  make room: the dip on every beat while the song plays
            float td = 1, tt = 1;
            if (tr.playing) {
                const double b = beat + i * bps; const float ph = (float) (b - std::floor (b)), rec = smooth01 (ph / (cur[P_dlen] * 0.01f));
                td = 1.f - cur[P_ddry] * 0.01f * (1 - rec); tt = 1.f - cur[P_dtail] * 0.01f * (1 - rec);
            }
            duckD += kk * (td - duckD); duckT += kk * (tt - duckT);
            float el = 0, er = 0, sl = 0, srr = 0;
            const float inMag = std::fabs (q[2]) + std::fabs (q[3]) + std::fabs (q[4]) + std::fabs (q[5]);
            if (inMag > 1e-7f) fxQuiet = 0;
            if (fxQuiet < (int) (sr * 5.0)) {
                echo.process (q[2], q[3], fbNow, crossNow, st, el, er);
                space.process (q[4] + espaceNow * el, q[5] + espaceNow * er, shimNow, sl, srr);
                const float mg = std::fabs (el) + std::fabs (er) + std::fabs (sl) + std::fabs (srr);
                if (mg > 1e-7f) fxQuiet = 0; else ++fxQuiet;
                fxPeak = std::max (mg, fxPeak * 0.9999f);
            } else fxPeak *= 0.999f;
            el *= elevNow; er *= elevNow; sl *= slevNow; srr *= slevNow;
            if (PD_BRK (15)) duckD = duckT;
            float a = q[0] * duckD + (el + sl + riftL[(size_t) (riftAt + i)]) * duckT, b = q[1] * duckD + (er + srr + riftR[(size_t) (riftAt + i)]) * duckT;
            a = lc2.tick (0, lc1.tick (0, a)) * outGain; b = lc2.tick (1, lc1.tick (1, b)) * outGain;
            //  the last word: nothing happens below -1.4 dB, nothing passes full scale
            auto top = [] (float s) { const float m0 = std::fabs (s); if (m0 <= 0.85f) return s; const float y = 0.85f + 0.15f * std::tanh ((m0 - 0.85f) / 0.15f); return s < 0 ? -y : y; };
            L[i] = top (a); R[i] = top (b);
            const float dk = 0.9998f; mDry = std::max (mDry * dk, std::fabs (q[0]) + std::fabs (q[1])); mEcho = std::max (mEcho * dk, std::fabs (el) + std::fabs (er)); mSpace = std::max (mSpace * dk, std::fabs (sl) + std::fabs (srr));
            mL = std::max (mL * dk, std::fabs (L[i])); mR = std::max (mR * dk, std::fabs (R[i]));
            if ((scopeC++ & 7) == 0) { scope[scopeW & 255] = 0.5f * (L[i] + R[i]); ++scopeW; }
        }
        (void) any;
        beat += m * bps; riftAt += m; L += m; R += m; n -= m; tickLeft -= m;
    }
}

void Engine::meter (Meter& o) const
{
    o.numEvents = 0;
    for (int i = 0; i < SLOTS; ++i) if (v[i].on) o.ev[o.numEvents++] = v[i].view;
    o.dry = mDry; o.echo = mEcho; o.space = mSpace; o.outL = mL; o.outR = mR;
    for (int i = 0; i < 256; ++i) o.scope[i] = scope[(scopeW + i) & 255];
}

} // namespace pd
