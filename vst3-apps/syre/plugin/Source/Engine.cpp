#include "Engine.h"
#include <algorithm>
#include <complex>
#include <cstdio>
#include <cstring>
#include <cctype>
#include <cmath>
#if defined(_MSC_VER) || defined(__SSE2__)
 #include <xmmintrin.h>
 #include <pmmintrin.h>
#endif

namespace sy {

static const double PI = 3.14159265358979323846;

// ------------------------------------------------------------------- table
static const Spec SPECS[] = {
#define X(id, name, group, kind, lo, hi, def, choices, flags, hint) { #id, name, group, kind, lo, hi, def, choices, flags, hint },
  SY_PARAMS(X)
#undef X
};
const Spec& spec (int i) { return SPECS[i < 0 ? 0 : (i >= NUM_PARAMS ? NUM_PARAMS - 1 : i)]; }
int findParam (const char* id) { for (int i = 0; i < NUM_PARAMS; ++i) if (std::strcmp (SPECS[i].id, id) == 0) return i; return -1; }

float normToValue (int i, float n)
{
    const Spec& s = spec (i); n = std::min (1.f, std::max (0.f, n));
    if (s.kind == K_MS || s.kind == K_HZ) return s.lo * std::pow (s.hi / s.lo, n);
    float x = s.lo + (s.hi - s.lo) * n;
    if (s.kind == K_CHOICE || s.kind == K_INT || s.kind == K_SEMI) x = std::floor (x + 0.5f);
    return x;
}
float valueToNorm (int i, float x)
{
    const Spec& s = spec (i);
    float n = (s.kind == K_MS || s.kind == K_HZ) ? std::log (std::max (x, 1e-9f) / s.lo) / std::log (s.hi / s.lo) : (x - s.lo) / (s.hi - s.lo);
    return std::min (1.f, std::max (0.f, n));
}
std::string formatValue (int i, float x)
{
    const Spec& s = spec (i); char b[64];
    switch (s.kind) {
        case K_PCT: std::snprintf (b, sizeof b, "%.0f %%", x * 100.f); break;
        case K_HZ:  std::snprintf (b, sizeof b, x >= 1000.f ? "%.2f kHz" : "%.0f Hz", x >= 1000.f ? x / 1000.f : x); break;
        case K_MS:  std::snprintf (b, sizeof b, "%.0f ms", x); break;
        case K_ST:  std::snprintf (b, sizeof b, std::fabs (x - std::floor (x + 0.5f)) < 0.005f ? "%+.0f st" : "%+.2f st", x); break;      // whole semitones plainly, anything between with its cents
        case K_SEMI: std::snprintf (b, sizeof b, "%.0f st", x); break;
        case K_DB:  if (i == p_volume && x <= s.lo + 0.05f) return "OFF"; std::snprintf (b, sizeof b, "%+.1f dB", x); break;
        case K_INT: if (i == p_accvel && x > 127.5f) return "OFF"; std::snprintf (b, sizeof b, "%.0f", x); break;
        case K_CHOICE: {
            int want = (int) (x + 0.5f); const char* p = s.choices;
            for (int k = 0; p && k < want; ++k) { p = std::strchr (p, '|'); if (p) ++p; }
            if (! p) return "?";
            const char* e = std::strchr (p, '|'); return e ? std::string (p, e) : std::string (p);
        }
    }
    return b;
}

/*  A typed value: "50 %", "50", "120 ms", "1.2 s", "-3 dB", "OFF", "+7 st", a choice by its name.  The host's text
    field and the panel's both come here (the panel has the same rules in its own parse()).  False when it is not a value. */
bool parseValue (int i, const char* text, float& out)
{
    const Spec& s = spec (i); std::string t; for (const char* p = text; p && *p; ++p) t += (char) std::toupper ((unsigned char) *p);
    while (! t.empty() && (t.back() == ' ' || t.back() == '\t')) t.pop_back(); size_t a = 0; while (a < t.size() && t[a] == ' ') ++a; t = t.substr (a);
    if (t.empty()) return false;
    const float lo = s.lo, hi = s.hi; auto clamp = [lo, hi] (float x) { return std::min (hi, std::max (lo, x)); };
    if (s.kind == K_CHOICE) {
        int k = 0, starts = -1, nStarts = 0; const char* p = s.choices;
        while (p) { const char* e = std::strchr (p, '|'); const std::string name = e ? std::string (p, e) : std::string (p);
            if (name == t) { out = (float) k; return true; } if (name.compare (0, t.size(), t) == 0) { starts = k; ++nStarts; } p = e ? e + 1 : nullptr; ++k; }
        if (nStarts == 1) { out = (float) starts; return true; }
        char* e; const float x = std::strtof (t.c_str(), &e); if (e != t.c_str() && *e == 0) { out = clamp (std::floor (x + 0.5f)); return true; }     // a bare number is the place in the list
        return false;
    }
    if (t == "OFF") { if (i == p_accvel) { out = 128.f; return true; } if (i == p_volume) { out = s.lo; return true; } return false; }
    for (char& ch : t) if (ch == ',') ch = '.';
    char* e; float x = std::strtof (t.c_str(), &e); if (e == t.c_str() || ! std::isfinite (x)) return false;
    std::string unit (e); while (! unit.empty() && unit[0] == ' ') unit.erase (0, 1);
    switch (s.kind) {
        case K_PCT: if (! unit.empty() && unit != "%") return false; out = clamp (x / 100.f); return true;
        case K_MS:  if (unit == "S" || unit == "SEC") x *= 1000.f; else if (! unit.empty() && unit != "MS") return false; out = clamp (x); return true;
        case K_HZ:  if (unit == "KHZ" || unit == "K") x *= 1000.f; else if (! unit.empty() && unit != "HZ") return false; out = clamp (x); return true;
        case K_DB:  if (! unit.empty() && unit != "DB") return false; out = clamp (x); return true;
        case K_ST:  if (! unit.empty() && unit != "ST") return false; out = clamp (x); return true;
        case K_SEMI: if (! unit.empty() && unit != "ST") return false; out = clamp (std::floor (x + 0.5f)); return true;
        case K_INT: if (! unit.empty()) return false; out = clamp (std::floor (x + 0.5f)); return true;
        default: return false;
    }
}

// ------------------------------------------------------------------ filter
//  The linear ladder from y0 to y4 at angular frequency w (stage frequency 1).
static std::complex<double> ladderDenominator (double w)
{
    const std::complex<double> s (0.0, w), a = s + 2.0;
    const std::complex<double> y4 = 1.0, y3 = a * y4, y2 = a * y3 - y4, y1 = a * y2 - y3;
    return (s * 0.5 + 1.0) * y1 - y2;                 // = y0 / y4
}
static void ladderConstants (double& ratio, double& kc)
{
    static double R = 0, K = 0;
    if (R == 0) {
        double lo = 0.2, hi = 0.2;                    // first w where the loop turns by half a cycle
        for (double w = 0.2; w < 8.0; w += 0.01) { hi = w; auto d = ladderDenominator (w); if (d.imag() < 0 && d.real() < 0) break; lo = w; }
        for (int i = 0; i < 60; ++i) { const double mid = 0.5 * (lo + hi); (ladderDenominator (mid).imag() < 0 ? hi : lo) = mid; }
        R = 0.5 * (lo + hi); K = -ladderDenominator (R).real();
    }
    ratio = R; kc = K;
}
double DiodeLadder::kCrit()     { double r, k; ladderConstants (r, k); return k; }
double DiodeLadder::peakRatio() { double r, k; ladderConstants (r, k); return r; }
//  The 150 Hz high-pass in the feedback turns the loop a little, so the filter would sing higher than it rings and needs
//  more feedback to start, much more at low cutoffs.  For each cutoff: the tuning at which it sings exactly there, and
//  the feedback needed.  Solved once on a grid.
double DiodeLadder::kSing (double peakHz, double* ratio)
{
    static double tk[65], tr[65]; static bool made = false;
    if (! made) {
        for (int i = 0; i <= 64; ++i) {
            const double hz = 20.0 * std::pow (1000.0, i / 64.0), want = PI + std::atan (150.0 / hz); double w = 1.0;
            for (; w < 60.0; w += 0.001) { double a = std::arg (ladderDenominator (w)); if (a < 0) a += 2 * PI; if (a >= want) break; }
            tr[i] = w; tk[i] = std::abs (ladderDenominator (w)) * std::sqrt (1 + (150.0 / hz) * (150.0 / hz));
        }
        made = true;
    }
    const double x = 64.0 * std::log (std::min (20000.0, std::max (20.0, peakHz)) / 20.0) / std::log (1000.0);
    const int i = std::min (63, (int) x); const double fr = x - i;
    if (ratio) *ratio = tr[i] + (tr[i + 1] - tr[i]) * fr;
    return tk[i] + (tk[i + 1] - tk[i]) * fr;
}

void DiodeLadder::prepare (double sampleRate) { sr = sampleRate; gh = std::tan (PI * 150.0 / sr); reset(); }
void DiodeLadder::reset() { s1 = s2 = s3 = s4 = sh = y4 = 0; }
void DiodeLadder::set (double peakHz, double kk, double singTune)
{
    peakHz = std::min (peakHz, 0.2 * sr);
    double ratio = peakRatio();
    if (singTune > 0) { double rs; kSing (peakHz, &rs); ratio += (rs - ratio) * singTune; }
    g = std::tan (PI * peakHz / (ratio * sr)); k = kk;
}
double DiodeLadder::tick (double in)
{
    const double d4 = 1 + 2 * g,            a4 = g / d4,     b4 = s4 / d4;
    const double d3 = 1 + 2 * g - g * a4,   a3 = g / d3,     b3 = (s3 + g * b4) / d3;
    const double d2 = 1 + 2 * g - g * a3,   a2 = g / d2,     b2 = (s2 + g * b3) / d2;
    const double d1 = 1 + 2 * g - 2*g*a2,   a1 = 2 * g / d1, b1 = (s1 + 2 * g * b2) / d1;
    const double G = a4 * a3 * a2 * a1, S = a4 * (a3 * (a2 * b1 + b2) + b3) + b4;
    const double kc = k / (1 + gh);
    double y = y4;                                    // Newton on y4, from the last value
    for (int it = 0; it < 4; ++it) {
        const double t = std::tanh (in - kc * (y - sh));
        const double f = y - G * t - S, fp = 1 + G * kc * (1 - t * t);
        const double step = f / fp; y -= step;
        if (std::fabs (step) < 1e-9) break;
    }
    const double y0 = std::tanh (in - kc * (y - sh));
    const double y1 = a1 * y0 + b1, y2 = a2 * y1 + b2, y3 = a3 * y2 + b3; y4 = a4 * y3 + b4;
    s1 = 2 * y1 - s1; s2 = 2 * y2 - s2; s3 = 2 * y3 - s3; s4 = 2 * y4 - s4;
    const double vv = (y4 - sh) * gh / (1 + gh); sh += 2 * vv;
    return y4;
}

// ------------------------------------------------------------------ engine
int Engine::benchBreak = 0;
static double i0 (double x) { double s = 1, t = 1; for (int k = 1; k < 40; ++k) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; } return s; }
static inline float rnd (uint32_t seed, uint32_t i, uint32_t salt)
{
    uint32_t h = seed * 0x9E3779B1u ^ (i + 1u) * 0x85EBCA77u ^ (salt + 1u) * 0xC2B2AE3Du;
    h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; h *= 0x297A2D39u; h ^= h >> 15;
    return (float) (h >> 8) * (1.0f / 16777216.0f);
}
static const char* LANE_NAMES[NUM_LANES] = { "ACCENT", "SLIDE", "OCTAVE", "PLACE", "DIRT", "FILTER", "DISTANCE" };
const char* laneName (int l) { return LANE_NAMES[l < 0 ? 0 : (l >= NUM_LANES ? NUM_LANES - 1 : l)]; }
static const float PRE = 2.5f;                      // level into the drive engines

void Engine::prepare (double sampleRate)
{
    sr = sampleRate; os = sr < 60000 ? 8 : 4;
    firLen = 32 * os + 1; fir.assign ((size_t) firLen, 0.f);
    const double fc = 0.47 / os, beta = 10.0; double sum = 0;
    for (int n = 0; n < firLen; ++n) {
        const double x = n - (firLen - 1) * 0.5, r = 2.0 * n / (firLen - 1) - 1.0;
        const double sinc = x == 0 ? 2 * fc : std::sin (2 * PI * fc * x) / (PI * x);
        const double w = i0 (beta * std::sqrt (std::max (0.0, 1 - r * r))) / i0 (beta);
        fir[(size_t) n] = (float) (sinc * w); sum += sinc * w;
    }
    for (auto& c : fir) c = (float) (c / sum);
    latencySamples = (firLen - 1) / 2 / os;
    ringC.assign ((size_t) firLen, 0.f);
    for (Voice* vc : { &main, &rep }) { vc->ring.assign ((size_t) firLen, 0.f); for (auto& f : vc->fs) f.d.prepare (sr * os); }
    room.prepare ((float) sr);
    for (int i = 0; i < NUM_PARAMS; ++i) v[i] = spec (i).def;

    //  How loud each drive engine is at each setting, measured here on a bright test tone, so that a change of engine
    //  is a change of tone.  A table, not a follower: it cannot breathe.
    for (int e = 0; e < NUM_ENGINES; ++e) for (int j = 0; j < 9; ++j) {
        const ShapeCo co = engineCoeffs (e, j / 8.0f); float mem = 0; double si = 0, so = 0, mean = 0; const int N = 9600;
        std::vector<float> y ((size_t) N);
        for (int n = 0; n < N; ++n) { double x = 0; for (int h = 1; h <= 12; ++h) x += std::sin (2 * PI * 220.0 * h * n / 96000.0 + h) / h; x *= 0.085;
            y[(size_t) n] = shapeSample (e, (float) x * PRE, co, mem); si += x * x; mean += y[(size_t) n]; }
        mean /= N; for (float s : y) so += (s - mean) * (s - mean);
        //  ... and set right on the instrument itself: what the test tone misjudged, measured on a played line (sytest, section 10)
        static const float onLine[NUM_ENGINES] = { 1.04f, 1.05f, 1.02f, 1.02f, 1.06f, 0.94f, 0.63f, 0.97f };
        trim[e][j] = (float) std::sqrt (si / std::max (so, 1e-12)) * onLine[e];
    }
    //  The lanes as they come: something sensible in each, so that an amount alone already does something.
    auto fill = [] (LaneData& l, int len, std::initializer_list<float> a, std::initializer_list<float> b = {}, std::initializer_list<float> c = {}) {
        l = LaneData(); l.len = len; int i = 0; for (float x : a) l.a[i++] = x; i = 0; for (float x : b) l.b[i++] = x; i = 0; for (float x : c) l.c[i++] = x; };
    fill (lanes[L_ACCENT], 16, { 0,0,1,0, 0,1,0,0, 0,0,1,0, 1,0,0,1 }); lanes[L_ACCENT].seed = 11;
    fill (lanes[L_SLIDE],   7, { 0,0,1,0, 0,0,1 });                    lanes[L_SLIDE].seed = 12;
    fill (lanes[L_OCTAVE],  5, { 0,1,0,0,-1 });                        lanes[L_OCTAVE].seed = 13;
    fill (lanes[L_PLACE],   6, { -0.8f, 0.8f, 0.0f, -0.9f, 0.9f, 0.0f }, { 0.5f, 0.5f, 1.0f, -0.3f, -0.3f, -0.9f }); lanes[L_PLACE].seed = 14;
    fill (lanes[L_DIRT],    4, { 0, 5, 0, 6 }, { 0, 0.7746f, 0, 0.7071f });   lanes[L_DIRT].seed = 15;
    fill (lanes[L_FILTER],  3, { 0, 3, 4 }, { 0, 0.3f, -0.3f }, { 0, 0, 0.2f }); lanes[L_FILTER].seed = 16;
    fill (lanes[L_DIST],    5, { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f });       lanes[L_DIST].seed = 17;
    reset();
}

void Engine::reset()
{
    nHeld = 0; std::fill (marker, marker + NUM_MARKERS, false); pedal = pedalHolds = false; slideOut = false; sinceNoteOn = 1 << 20;
    bend = 0; ppqNow = 0; lastBar = -1; silentFor = 1e9; noteIdx = 0; now = 0; playing = false; pedalNote = -1; snapNext = true; nPend = 0;
    for (Voice* vc : { &main, &rep }) {
        std::vector<float> keep; keep.swap (vc->ring); *vc = Voice(); vc->ring.swap (keep); std::fill (vc->ring.begin(), vc->ring.end(), 0.f);
        for (auto& f : vc->fs) { f.d.prepare (sr * os); f.k.reset(); f.m.reset(); } vc->place.reset();
    }
    for (auto& p : pend) p.used = true; nPend = 0; std::fill (grudgeMem, grudgeMem + 128, 0.f);
    std::fill (ringC.begin(), ringC.end(), 0.f); ringPos = 0; room.reset(); m = Meter();
}

void Engine::setParamValue (int i, float x) { if (i >= 0 && i < NUM_PARAMS) { x = std::min (spec (i).hi, std::max (spec (i).lo, x)); v[i] = spec (i).kind == K_SEMI ? std::floor (x + 0.5f) : x; } }
void Engine::setParam (int i, float n) { setParamValue (i, normToValue (i, n)); }
void Engine::setTransport (double bpm, double ppq, bool play) { tempo = bpm > 20 ? bpm : 120;
    //  the song jumped (a loop came round, or it was started again): the bars count afresh, so the lanes restart on the next note
    if (play && (! playing || std::fabs (ppq - ppqNow) > 0.25)) lastBar = -1;
    playing = play; if (play) ppqNow = ppq; }
double Engine::tailSeconds() const
{
    static const double beats[6] = { 0.25, 0.5, 0.75, 1.0, 2.0, 4.0 };
    const bool replying = ! isPlain() && v[p_reply] > 0;
    return 4.0 + (replying ? (int) (v[p_replies] + 0.5f) * beats[(int) (v[p_replytime] + 0.5f)] * 60.0 / tempo : 0.0);      // the last reply, then as long as a note and its room
}

std::string Engine::getState() const
{
    std::string s = "syre-lanes 1\n"; char b[64];
    for (int l = 0; l < NUM_LANES; ++l) {
        std::snprintf (b, sizeof b, "%s %d %u", LANE_NAMES[l], lanes[l].len, lanes[l].seed); s += b;
        for (const float* arr : { lanes[l].a, lanes[l].b, lanes[l].c }) { s += " |"; for (int i = 0; i < lanes[l].len; ++i) { std::snprintf (b, sizeof b, " %.4g", arr[i]); s += b; } }
        s += "\n";
    }
    return s;
}
bool Engine::setState (const std::string& s)
{
    if (s.compare (0, 12, "syre-lanes 1") != 0) return false;
    size_t pos = s.find ('\n');
    while (pos != std::string::npos && pos + 1 < s.size()) {
        const size_t end = s.find ('\n', pos + 1); const std::string line = s.substr (pos + 1, end == std::string::npos ? std::string::npos : end - pos - 1); pos = end;
        char name[32]; int len = 0, used = 0; unsigned seed = 0;
        if (std::sscanf (line.c_str(), "%31s %d %u%n", name, &len, &seed, &used) < 3) continue;
        for (int l = 0; l < NUM_LANES; ++l) if (std::strcmp (name, LANE_NAMES[l]) == 0) {
            LaneData d; d.len = std::min ((int) MAX_STEPS, std::max (1, len)); d.seed = seed; const char* p = line.c_str() + used; int arr = -1, i = 0;
            while (*p) { if (*p == '|') { ++arr; i = 0; ++p; continue; } if (*p == ' ') { ++p; continue; }
                char* e; const float x = std::strtof (p, &e); if (e == p) break; if (arr >= 0 && arr < 3 && i < MAX_STEPS) (arr == 0 ? d.a : arr == 1 ? d.b : d.c)[i++] = x; p = e; }
            lanes[l] = d;
        }
    }
    return true;
}

//  What the lanes (and a running-down battery) make of note number idx.  The same idx gives the same answer every time.
void Engine::evalNote (long idx, int pitch, bool& acc, bool& slide, int& oct, NoteFx& fx) const
{
    fx = NoteFx(); fx.eng = (int) (v[p_engine] + 0.5f); fx.dirt = v[p_drive] * v[p_drive]; fx.filt = (int) (v[p_filter] + 0.5f);      // DIRT is squared: most of what a drive does happens low down
    if (isPlain()) { fx.eng = 0; fx.filt = 0; return; }
    const uint32_t n = (uint32_t) idx; const float drain = v[p_drain];
    long at = idx;
    if (drain > 0 && rnd (0xB477u, n, 1) < drain * 0.5f) at = idx + 1 + (long) (rnd (0xB477u, n, 2) * 3);      // it reads a wrong step
    auto step = [&] (int L, float& wildDraw, int& i) { const LaneData& d = lanes[L]; i = (int) (at % d.len); wildDraw = rnd (d.seed, (uint32_t) i, 1); return &d; };
    float w; int i;
    if (v[p_la_amt] > 0) { const LaneData* d = step (L_ACCENT, w, i); const bool on = w < v[p_la_wild] ? rnd (d->seed, (uint32_t) i, 2) < 0.4f : d->a[i] > 0.5f; if (on && rnd (d->seed, n, 3) < v[p_la_amt]) acc = true; }
    if (v[p_ls_amt] > 0) { const LaneData* d = step (L_SLIDE,  w, i); const bool on = w < v[p_ls_wild] ? rnd (d->seed, (uint32_t) i, 2) < 0.25f : d->a[i] > 0.5f; if (on && rnd (d->seed, n, 3) < v[p_ls_amt]) slide = true; }
    if (v[p_lo_amt] > 0) { const LaneData* d = step (L_OCTAVE, w, i); const int o = w < v[p_lo_wild] ? (int) std::floor (rnd (d->seed, (uint32_t) i, 2) * 3) - 1 : (int) std::lrint (d->a[i]); if (o != 0 && rnd (d->seed, n, 3) < v[p_lo_amt]) oct += o; }
    if (v[p_lp_amt] > 0) { const LaneData* d = step (L_PLACE,  w, i); const bool wd = w < v[p_lp_wild]; const float x = wd ? rnd (d->seed, (uint32_t) i, 2) * 2 - 1 : d->a[i], y = wd ? rnd (d->seed, (uint32_t) i, 4) * 2 - 1 : d->b[i];
        fx.px = x * v[p_lp_amt]; fx.py = 0.35f + (y - 0.35f) * v[p_lp_amt]; }
    if (v[p_lx_amt] > 0) { const LaneData* d = step (L_DIST, w, i); const float far = w < v[p_lx_wild] ? rnd (d->seed, (uint32_t) i, 2) : std::min (1.0f, std::max (0.0f, d->a[i]));
        const float r0 = std::sqrt (fx.px * fx.px + fx.py * fx.py), ux = r0 > 1e-3f ? fx.px / r0 : 0.0f, uy = r0 > 1e-3f ? fx.py / r0 : 1.0f, r = lerpf (r0, 0.18f + 1.12f * far, v[p_lx_amt]); fx.px = ux * r; fx.py = uy * r; }
    if (v[p_ld_amt] > 0) { const LaneData* d = step (L_DIRT,   w, i); const bool wd = w < v[p_ld_wild]; const int e = wd ? 1 + (int) (rnd (d->seed, (uint32_t) i, 2) * 7.99f) : (int) std::lrint (d->a[i]); const float am = wd ? 0.3f + 0.7f * rnd (d->seed, (uint32_t) i, 4) : d->b[i] * d->b[i], la = v[p_ld_amt] * v[p_ld_amt];
        if (e > 0) { fx.dirt = fx.eng > 0 ? lerpf (fx.dirt, am, la) : am * la; fx.eng = std::min ((int) NUM_ENGINES, e); } }
    if (v[p_lf_amt] > 0) { const LaneData* d = step (L_FILTER, w, i); const bool wd = w < v[p_lf_wild]; { const int f = wd ? 1 + (int) (rnd (d->seed, (uint32_t) i, 2) * 3.99f) : std::min (4, std::max (0, (int) std::lrint (d->a[i]))); if (f > 0 && rnd (d->seed, n, 3) < 2.5f * v[p_lf_amt]) fx.filt = f - 1; }
        fx.fcut = (wd ? rnd (d->seed, (uint32_t) i, 4) * 2 - 1 : d->b[i]) * v[p_lf_amt]; fx.fres = (wd ? 0.0f : d->c[i]) * v[p_lf_amt]; }
    if (drain > 0) {                                                                                             // and misremembers marks
        if (rnd (0xB477u, n, 5) < drain * 0.35f) acc = ! acc;
        if (rnd (0xB477u, n, 6) < drain * 0.25f) oct += rnd (0xB477u, n, 7) < 0.5f ? -1 : 1;
        if (drain > 0.9f && rnd (0xB477u, n, 8) < (drain - 0.9f) * 3) oct += 0, fx.fcut += rnd (0xB477u, n, 9) - 0.5f;
    }
    (void) pitch;
}

void Engine::checkRestart()
{
    const int mode = (int) (v[p_restart] + 0.5f);
    if (mode == 0) return;
    const double bar = 4.0 * 60.0 / tempo;
    if (mode == 1 || ! playing) { if (silentFor > bar && silentFor < 1e8) noteIdx = 0; return; }
    static const int bars[5] = { 1, 2, 4, 8, 16 };
    const long b = (long) std::floor ((ppqNow + 1e-4) / (4.0 * bars[mode - 2]));
    if (b != lastBar) { noteIdx = 0; lastBar = b; }
}

void Engine::startNote (Voice& vc, int note, bool accent, bool slideIn, const NoteFx& fx, double anger)
{
    const double carryT = slideIn && ! isPlain() ? v[p_carry] * v[p_slidet] * 0.001 : 0.0, T = std::max (0.004, carryT);
    if (! slideIn && v[p_after] > 0 && ! isPlain() && vc.note >= 0) { vc.ghostHz = std::min (2200.0, std::max (150.0, vc.cut)); vc.ghostEnv = 1.0; }
    if (fx.filt != vc.fs[0].type || fx.eng != vc.ds[0].eng) {          // another filter or drive: the old pair fades out under the new
        vc.fs[1] = vc.fs[0]; vc.ds[1] = vc.ds[0];
        if (fx.filt != vc.fs[0].type) { vc.fs[0].type = fx.filt; vc.fs[0].d.reset(); vc.fs[0].k.reset(); vc.fs[0].m.reset(); }
        if (fx.eng != vc.ds[0].eng) { vc.ds[0].eng = fx.eng; vc.ds[0].mem = 0; }
        vc.xf = 0; vc.xfStep = 1.0 / (T * sr * os);
    }
    vc.fx = fx; vc.anger = anger; vc.glideA = 1 - std::exp (-1.0 / (std::max (carryT, 0.006) * sr));
    vc.pitchTarget = note; vc.note = note; vc.accentOn = accent;
    vc.megTau = 0.001 * (accent ? v[p_accdecay] : v[p_decay]);
    if (! slideIn) { vc.pitchNow = note; vc.meg = 1.0; vc.veg = 1.0; if (benchBreak & 1) vc.cap = 0; }
    vc.gate = true; vc.idle = 0;
    const int nl = (int) (v[p_notelen] + 0.5f);
    vc.gateTimer = nl > 0 ? 0.25 * nl * 15.0 / tempo : -1;
}
void Engine::gateOff() { main.gate = false; slideOut = false; main.gateTimer = -1; }

void Engine::noteOn (int note, float vel)
{
    if (note < 0 || note > 127) return;
    if (note < NUM_MARKERS) {
        marker[note] = true;
        if (note == M_RESTART) noteIdx = 0;
        if (sinceNoteOn == 0 && main.gate) {
            if (note == M_ACCENT) { main.accentOn = true; main.megTau = 0.001 * v[p_accdecay]; }
            if (note == M_SLIDE)  slideOut = true;
        }
        return;
    }
    checkRestart();
    pedalHolds = false; pedalNote = -1;                                    // a new key: the pedal holds nothing older
    bool acc = marker[M_ACCENT] || vel * 127.f + 0.5f >= v[p_accvel], slide = marker[M_SLIDE];
    int oct = (marker[M_OCTUP] ? 1 : 0) - (marker[M_OCTDOWN] ? 1 : 0);
    NoteFx fx; const long idx = noteIdx;
    if (marker[M_CLEAN]) { fx.eng = (int) (v[p_engine] + 0.5f) * (isPlain() ? 0 : 1); fx.dirt = v[p_drive] * v[p_drive]; fx.filt = isPlain() ? 0 : (int) (v[p_filter] + 0.5f); }
    else evalNote (idx, note, acc, slide, oct, fx);
    if (! marker[M_HOLD]) ++noteIdx;
    int pitch = std::min (127, std::max (12, note + 12 * oct)); while (pitch > 60 && oct > 0) { pitch -= 12; --oct; }
    double anger = 0;
    if (v[p_grudge] > 0 && ! isPlain() && ! marker[M_CLEAN]) {                 // CLEAN: no grudge either
        anger = (1 - std::exp (-0.5 * grudgeMem[pitch])) * v[p_grudge];
        if (anger > 0.02) { fx.dirt = (float) std::min (1.0, fx.dirt + 0.5 * anger); if (fx.eng == 0 && anger > 0.15 * v[p_grudge]) { fx.eng = E_ION + 1; fx.dirt = (float) (0.8 * anger); } }
    }
    grudgeMem[pitch] += acc ? 1.0f : 0.4f;
    const bool slideIn = main.gate && (slideOut || (v[p_legato] > 0.5f && nHeld > 0));
    for (int i = 0; i < nHeld; ++i) if (held[i] == note) { std::copy (held + i + 1, held + nHeld, held + i); --nHeld; break; }
    if (nHeld == 16) { std::copy (held + 1, held + 16, held); --nHeld; }
    held[nHeld++] = note;
    main.level = 1;
    startNote (main, pitch, acc, slideIn, fx, anger);
    slideOut = slide; sinceNoteOn = 0; silentFor = 0;
    const float rp = isPlain() ? 0.f : (marker[M_REPLY] && v[p_reply] <= 0 ? 0.7f : v[p_reply]);
    if (rp > 0) {
        static const double beats[6] = { 0.25, 0.5, 0.75, 1.0, 2.0, 4.0 };
        const double D = beats[(int) (v[p_replytime] + 0.5f)] * 60.0 / tempo * sr; const int count = (int) (v[p_replies] + 0.5f);
        for (int k = 1; k <= count; ++k) for (auto& p : pend) if (p.used) { p = { now + k * D, pitch, acc, idx + 7 * k, rp * std::pow (0.75f, (float) (k - 1)), false, marker[M_REPLY] }; ++nPend; break; }
    }
}

void Engine::noteOff (int note)
{
    if (note < 0 || note > 127) return;
    if (note < NUM_MARKERS) { marker[note] = false; return; }
    int was = -1;
    for (int i = 0; i < nHeld; ++i) if (held[i] == note) { was = i; std::copy (held + i + 1, held + nHeld, held + i); --nHeld; break; }
    if (was != nHeld || ! main.gate) return;                              // not the sounding (last) key
    if (slideOut) { main.gateTimer = 1.25 * 15.0 / tempo; return; }
    if (pedal) { pedalHolds = true; pedalNote = note; return; }
    if (nHeld > 0) { NoteFx fx = main.fx; startNote (main, main.note - (note - held[nHeld - 1]), main.accentOn, v[p_legato] > 0.5f, fx, main.anger); return; }
    if ((int) (v[p_notelen] + 0.5f) == 0) gateOff();
}

void Engine::sustain (bool down)
{
    pedal = down; if (down || ! pedalHolds) return;
    pedalHolds = false;
    if (nHeld == 0) gateOff();
    else if (pedalNote >= 0 && main.gate) { NoteFx fx = main.fx; startNote (main, main.note - (pedalNote - held[nHeld - 1]), main.accentOn, v[p_legato] > 0.5f, fx, main.anger); }   // the key still down sounds again, as when the upper of two keys is let go
    pedalNote = -1;
}
void Engine::letGo() { nHeld = 0; std::fill (marker, marker + NUM_MARKERS, false); pedal = pedalHolds = false; pedalNote = -1; gateOff(); }
void Engine::allNotesOff() { nHeld = 0; std::fill (marker, marker + NUM_MARKERS, false); pedal = pedalHolds = false; bend = 0; gateOff(); rep.gate = false; for (auto& p : pend) p.used = true; nPend = 0; pedalNote = -1; }

float Engine::decimate (const std::vector<float>& ring, int pos) const
{
    double acc = 0; int rp = pos;
    for (int t = 0; t < firLen; ++t) { acc += (double) fir[(size_t) t] * ring[(size_t) rp]; if (++rp == firLen) rp = 0; }
    return (float) acc;
}

//  One sample at the song's rate for one voice.  Writes its high part into the voice's ring and ADDS its centred part
//  (the low part and the sub) to low[0..os).
float Engine::tickVoice (Voice& vc, bool isReply, double& /*unused*/, double* low)
{
    const double srOS = sr * os, dt = 1.0 / sr; const bool plain = isPlain();
    if (vc.gate && vc.gateTimer > 0) { vc.gateTimer -= dt; if (vc.gateTimer <= 0) { if (! isReply && slideOut && nHeld > 0) vc.gateTimer = -1; else if (isReply) { vc.gate = false; vc.gateTimer = -1; } else gateOff(); } }
    if (vc.idle > (long) sr) { vc.meg = vc.megS = vc.cap = 0; vc.ghostEnv = 0; return 0.f; }

    const double reso = std::min (1.0, std::max (0.0, resS + 0.6 * vc.fresS + 0.2 * vc.anger)), rS = (1 - std::exp (-3.0 * reso)) / (1 - std::exp (-3.0));
    const double under = reso < 0.3 ? 1 - reso / 0.3 : 0.0, comp = (1.0 + rS) * 1.9 * std::pow (10.0, -0.25 * under * under);    // under 30 % the level is held back, 5 dB at 0: it was 11 dB up and in the ceiling
    const double c01 = cutS, e = v[p_envmod], nominal = 313.8 * std::pow (2394.4 / 313.8, c01);
    const double envScaler = (1 - c01) * (3.774 * e + 0.737) + c01 * (4.195 * e + 0.864), envOffset = 0.0483 * c01 + 0.2944;
    const double aAtt = 1 - std::exp (-dt / 0.003), aGlide = 1 - std::exp (-dt / (v[p_slidet] * 0.001));
    const double tauC = 0.047 + 0.100 * reso, aCap = 1 - std::exp (-dt / tauC), dCap = std::exp (-dt / (tauC + 0.11));
    const double dVeg = std::exp (-dt / 1.23), tauSoft = 0.0003 * std::pow (100.0, (double) v[p_soft]);
    const double aUp = 1 - std::exp (-dt / tauSoft), aDown = 1 - std::exp (-dt / std::max (tauSoft, 0.004));
    const double aHp1 = 1 - std::exp (-2 * PI * 44.5 / srOS), aHp2 = 1 - std::exp (-2 * PI * 24.0 / srOS);
    const double wave = v[p_wave], sub = subS, beyond = v[p_beyond];

    vc.pitchNow += (vc.pitchTarget - vc.pitchNow) * aGlide;
    vc.dirtS += (vc.fx.dirt - vc.dirtS) * vc.glideA; vc.fcutS += (vc.fx.fcut - vc.fcutS) * vc.glideA; vc.fresS += (vc.fx.fres - vc.fresS) * vc.glideA;
    vc.pxS += (vc.fx.px - vc.pxS) * vc.glideA * 0.5; vc.pyS += (vc.fx.py - vc.pyS) * vc.glideA * 0.5;
    const double freq = 440.0 * std::pow (2.0, (vc.pitchNow + v[p_tune] + bend * v[p_bendrange] - 69.0) / 12.0);
    vc.megS += (vc.meg - vc.megS) * aAtt; if (! (benchBreak & 4)) vc.meg *= std::exp (-dt / vc.megTau);
    if (vc.accentOn && vc.megS > vc.cap) vc.cap += (vc.megS - vc.cap) * aCap; else vc.cap *= dCap;
    const double octaves = envScaler * (vc.megS - envOffset) + v[p_accent] * 3.0 * vc.cap * (1.0 + 0.5 * vc.anger) + vc.fcutS * 1.2;
    const bool extrasOn = vc.anger > 0 || vc.fcutS != 0 || vc.fs[0].type != 0 || isReply;
    const double cut = std::min (extrasOn ? 7000.0 : 18000.0, std::max (20.0, nominal * std::pow (2.0, octaves)));
    vc.cut = cut;
    float gain[2] = { 1, 1 }, Kq[2] = { 0, 0 };
    for (int s = 0; s < (vc.xf < 1 ? 2 : 1); ++s) {
        FiltSlot& f = vc.fs[s];
        if (f.type == 0) { f.d.set (cut, DiodeLadder::kCrit() * 0.92 * rS * (1 - beyond) + beyond * 1.25 * DiodeLadder::kSing (cut), beyond); }
        else if (f.type == 3) { f.m.setG ((float) std::tan (PI * std::min (cut, 0.2 * srOS) / srOS)); Kq[s] = (float) ((3.4 + 1.2 * beyond) * std::pow (reso, 0.85)); gain[s] = 0.41f; }
        else { Kq[s] = (float) ((f.type == 1 ? 1.75 * std::pow (reso, 0.9) : 1.93 * std::pow (reso, 0.7)) + beyond * (f.type == 1 ? 0.6 : 0.95) * reso); f.k.setG ((float) std::tan (PI * std::min (cut * k35Lift (Kq[s]), 0.2 * srOS) / srOS)); gain[s] = 0.41f; }
    }
    if (vc.gate && ! (benchBreak & 4)) vc.veg *= dVeg;
    const double level = 0.5 * (1.0 + (vc.accentOn ? v[p_accent] * (0.5 + 1.1 * vc.megS) : 0.0)) * vc.level;
    const double target = vc.gate ? vc.veg * level : 0.0, ampPrev = vc.ampS;
    vc.ampS += (target - vc.ampS) * (target > vc.ampS ? aUp : aDown); if (benchBreak & 2) vc.ampS = target;
    if (! vc.gate && vc.ampS < 1e-6) { vc.ampS = 0; ++vc.idle; } else vc.idle = 0;

    const bool dirtOn = ! plain && (vc.ds[0].eng > 0 || (vc.xf < 1 && vc.ds[1].eng > 0));
    const bool split = ! plain && (dirtOn || v[p_lp_amt] > 0 || v[p_lx_amt] > 0 || v[p_room] > 0 || isReply);
    const double gSp = std::tan (PI * 150.0 / srOS), dSp = 1.0 / (1 + gSp * (gSp + 1.41421356));
    ShapeCo co[2]; float tr[2] = { 1, 1 };
    for (int s = 0; s < 2; ++s) if (vc.ds[s].eng > 0) { const int en = vc.ds[s].eng - 1; const float d = (float) std::min (1.0, std::max (0.0, vc.dirtS)); co[s] = engineCoeffs (en, d);
        const float t = d * 8; const int i = std::min (7, (int) t); tr[s] = lerpf (trim[en][i], trim[en][i + 1], t - (float) i); }
    const bool ghost = vc.ghostEnv > 1e-4 && ! plain; const double gf = 2 * std::sin (PI * vc.ghostHz / srOS), gAmt = v[p_after] * 0.3;
    if (ghost) vc.ghostEnv *= std::exp (-dt / (0.05 + 0.5 * v[p_after])); else vc.ghostEnv = 0;

    const double inc = freq / srOS;
    const double off = 0.30 - 0.22 * std::min (1.0, std::max (0.0, (vc.pitchNow - 24.0) / 48.0));
    for (int j = 0; j < os; ++j) {
        vc.phase += inc; if (vc.phase >= 1) vc.phase -= 1;
        double saw = 2 * vc.phase - 1;
        if (vc.phase < inc) { const double t = vc.phase / inc; saw -= t + t - t * t - 1; }
        else if (vc.phase > 1 - inc) { const double t = (vc.phase - 1) / inc; saw -= t * t + t + t + 1; }
        double p2 = vc.phase + 0.5 * (1 + off); if (p2 >= 1) p2 -= 1;
        double saw2 = 2 * p2 - 1;
        if (p2 < inc) { const double t = p2 / inc; saw2 -= t + t - t * t - 1; }
        else if (p2 > 1 - inc) { const double t = (p2 - 1) / inc; saw2 -= t * t + t + t + 1; }
        const double sq = 0.62 * (0.87 * (saw - saw2) + 0.13 * saw);
        double x = (1 - wave) * saw + wave * sq;
        vc.hp1 += (x - vc.hp1) * aHp1; x -= vc.hp1;
        auto run = [&] (int s) -> double { FiltSlot& f = vc.fs[s];
            if (f.type == 0) return f.d.tick (0.7 * x) * comp;
            if (f.type == 3) return (double) f.m.tick ((float) (0.8 * x), Kq[s]) * gain[s];
            return (double) f.k.lowpass ((float) (0.8 * x), Kq[s]) * gain[s]; };
        double y = run (0);
        if (vc.xf < 1) { y = y * vc.xf + run (1) * (1 - vc.xf); }
        vc.hp2 += (y - vc.hp2) * aHp2; y -= vc.hp2;
        if (ghost) { const double hi = 0.7 * x - vc.gb2 - 0.12 * vc.gb1; vc.gb1 += gf * hi; vc.gb2 += gf * vc.gb1; y += vc.gb1 * vc.ghostEnv * gAmt; }
        vc.subPhase += 0.5 * inc; if (vc.subPhase >= 1) vc.subPhase -= 1;
        const double a = ampPrev + (vc.ampS - ampPrev) * (j + 1) / os;
        const double subv = sub * 0.9 * std::sin (2 * PI * vc.subPhase);
        double hi;
        if (! split) { hi = (y + subv) * a; }
        else {
            //  the split: a two-pole high-pass at 150 Hz takes the part that is driven and placed; what is left stays in the centre
            const double yv = y * a, hp = (yv - (1.41421356 + gSp) * vc.sp1 - vc.sp2) * dSp, bp = gSp * hp + vc.sp1, lp = gSp * bp + vc.sp2;
            vc.sp1 = gSp * hp + bp; vc.sp2 = gSp * bp + lp; hi = hp; low[j] += (yv - hp) + subv * a;
            if (dirtOn) {
                auto drv = [&] (int s) -> double { return vc.ds[s].eng > 0 ? (double) (tr[s] * shapeSample (vc.ds[s].eng - 1, (float) hi * PRE, co[s], vc.ds[s].mem)) : hi; };
                double d = drv (0); if (vc.xf < 1) d = d * vc.xf + drv (1) * (1 - vc.xf);
                //  what the drive makes below 150 Hz (and any DC) is taken out again: the bass belongs to the centre
                const double h2 = (d - (1.41421356 + gSp) * vc.sp3 - vc.sp4) * dSp, b2 = gSp * h2 + vc.sp3, l2 = gSp * b2 + vc.sp4; vc.sp3 = gSp * h2 + b2; vc.sp4 = gSp * b2 + l2;
                const double h3 = (h2 - (1.41421356 + gSp) * vc.sp5 - vc.sp6) * dSp, b3 = gSp * h3 + vc.sp5, l3 = gSp * b3 + vc.sp6; vc.sp5 = gSp * h3 + b3; vc.sp6 = gSp * b3 + l3;
                hi = vc.dirtS < 0.01 ? hi + (h3 - hi) * std::max (0.0, vc.dirtS * 100.0) : h3;      // the first hundredth of DIRT fades in from the clean sound: at 0 % a drive does nothing at all
            }
        }
        if (vc.xf < 1) vc.xf = std::min (1.0, vc.xf + vc.xfStep);
        int rp = ringPos + j; if (rp >= firLen) rp -= firLen;
        vc.ring[(size_t) rp] = (float) hi;
    }
    int np = ringPos + os; if (np >= firLen) np -= firLen;
    return decimate (vc.ring, np);
}

void Engine::process (float* L, float* R, int n)
{
   #if defined(_MSC_VER) || defined(__SSE2__)
    _MM_SET_FLUSH_ZERO_MODE (_MM_FLUSH_ZERO_ON); _MM_SET_DENORMALS_ZERO_MODE (_MM_DENORMALS_ZERO_ON);
   #endif
    const double volT = v[p_volume] <= spec (p_volume).lo + 0.05f ? 0.0 : std::pow (10.0, v[p_volume] / 20.0), dt = 1.0 / sr; const bool plain = isPlain();
    const double aG = 1 - std::exp (-dt / 0.005);
    if (snapNext) { volS = volT; subS = v[p_sub]; cutS = v[p_cutoff]; resS = v[p_reso]; snapNext = false; }
    const bool placing = ! plain && (v[p_lp_amt] > 0 || v[p_lx_amt] > 0 || v[p_room] > 0), phones = v[p_phones] < 0.5f;
    const float ra = 0.6f * v[p_lx_amt], roomAmt = ra + v[p_room] * (2.0f - ra);   // a far note needs a room to be far in; ROOM adds to that from its first step
    const float gdec = (float) std::exp (-n * dt / 6.0); for (float& g : grudgeMem) g *= gdec;

    for (int i = 0; i < n; ++i) {
        if (sinceNoteOn < (1 << 20)) ++sinceNoteOn;
        if (volS != volT) { volS += (volT - volS) * aG; if (std::fabs (volT - volS) < 1e-7) volS = volT; }
        if (subS != v[p_sub]) { subS += (v[p_sub] - subS) * aG; if (std::fabs (v[p_sub] - subS) < 1e-7) subS = v[p_sub]; }
        if (cutS != v[p_cutoff]) { cutS += (v[p_cutoff] - cutS) * aG; if (std::fabs (v[p_cutoff] - cutS) < 1e-7) cutS = v[p_cutoff]; }
        if (resS != v[p_reso]) { resS += (v[p_reso] - resS) * aG; if (std::fabs (v[p_reso] - resS) < 1e-7) resS = v[p_reso]; }
        now += 1; if (playing) ppqNow += tempo / 60.0 * dt; if (! main.gate) silentFor += dt;
        if (nPend > 0) for (auto& p : pend) if (! p.used && now >= p.due) {     // a reply is due
            p.used = true; --nPend;
            if (plain || (! p.asked && v[p_replygap] < 0.5f && main.gate)) continue;      // one asked for by the REPLY NOW key comes whatever is sounding
            bool a = p.accent, s = false; int o = 0; NoteFx fx; evalNote (p.idx, p.note, a, s, o, fx);
            fx.py = std::max (-1.2f, fx.py + (fx.py < 0 ? -0.5f : 0.5f)); rep.level = p.level;
            startNote (rep, p.note, a, false, fx, 0); rep.gateTimer = 0.5 * 15.0 / tempo;
        }
        double low[8] = { 0, 0, 0, 0, 0, 0, 0, 0 }, unused = 0;
        const bool mainOn = main.idle <= (long) sr, repOn = rep.idle <= (long) sr;
        if (! mainOn && ! repOn && ! (placing && false)) {
            main.meg = main.megS = main.cap = 0;
            if (! placing || m.outPeak < 1e-7f) { L[i] = R[i] = 0.f; m.outPeak *= 0.9995f; continue; }
        }
        const float hM = tickVoice (main, false, unused, low);
        const float hR = repOn || rep.gate ? tickVoice (rep, true, unused, low) : 0.f;
        float centre = 0;
        if (main.idle <= (long) sr || repOn) {
            for (int j = 0; j < os; ++j) { int rp = ringPos + j; if (rp >= firLen) rp -= firLen; ringC[(size_t) rp] = (float) low[j]; }
        }
        ringPos += os; if (ringPos >= firLen) ringPos -= firLen;
        centre = decimate (ringC, ringPos);
        double l, r;
        if (! placing && ! repOn && ! rep.gate) { l = r = (double) centre + hM; if (centre == 0.f) l = r = hM; }
        else {
            float ml = hM, mr = hM, rl = hR, rr = hR, s1 = 0, s2 = 0, mid = 0;
            if (! plain) {                                                   // only what is above 150 Hz is placed; the rest joins the centre
                const double gP = std::tan (PI * 150.0 / sr), dP = 1.0 / (1 + gP * (gP + 1.41421356)); float hp[2]; int q = 0;
                for (Voice* vc : { &main, &rep }) { const double in = q == 0 ? hM : hR, h = (in - (1.41421356 + gP) * vc->pl1 - vc->pl2) * dP, b = gP * h + vc->pl1, lw = gP * b + vc->pl2; vc->pl1 = gP * h + b; vc->pl2 = gP * b + lw; hp[q++] = (float) h; mid += (float) (in - h); }
                main.place.tick (hp[0], (float) main.pxS, (float) main.pyS, phones, (float) sr, ml, mr, s1); rep.place.tick (hp[1], (float) rep.pxS, (float) rep.pyS, phones, (float) sr, rl, rr, s2);
            }
            float ql = 0, qr = 0; if (roomAmt > 0) room.tick ((s1 + s2) * roomAmt, ql, qr);
            l = (double) centre + mid + ml + rl + ql; r = (double) centre + mid + mr + rr + qr;
        }
        l *= volS; r *= volS;
        for (double* x : { &l, &r }) { const double ax = std::fabs (*x); if (ax > 0.85) *x = (*x < 0 ? -1 : 1) * (0.85 + 0.15 * std::tanh ((ax - 0.85) / 0.15)); }
        L[i] = (float) l; R[i] = (float) r;
        m.outPeak = std::max ((float) std::max (std::fabs (l), std::fabs (r)), m.outPeak * 0.9995f);
        if ((i & 15) == 0) { m.scope[m.scopePos] = (float) (0.5 * (l + r)); m.scopePos = (m.scopePos + 1) & 255; }
        m.cutoffHz = (float) main.cut; m.pitch = (float) main.pitchNow;
    }
    m.env = (float) main.megS; m.amp = (float) main.ampS; m.accentCharge = (float) main.cap; m.note = main.note; m.gate = main.gate; m.accent = main.accentOn;
    m.sliding = std::fabs (main.pitchTarget - main.pitchNow) > 0.05; m.noteCount = noteIdx;
    for (int l = 0; l < NUM_LANES; ++l) m.laneStep[l] = (int) ((noteIdx > 0 ? noteIdx - 1 : 0) % lanes[l].len);
    m.placeX = (float) main.pxS; m.placeY = (float) main.pyS; m.anger = (float) main.anger; m.replyAmp = (float) rep.ampS; m.engine = main.ds[0].eng; m.filter = main.fs[0].type;
    for (int k = 0; k < 12; ++k) { float g = 0; for (int o = 0; o < 10; ++o) g = std::max (g, grudgeMem[k + 12 * o]); m.grudge[k] = g; }
}

} // namespace sy
