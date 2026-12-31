#include "Engine1.h"
#include <algorithm>
#include <complex>
#include <cstdio>
#include <cstring>
#if defined(_MSC_VER) || defined(__SSE2__)
 #include <xmmintrin.h>
 #include <pmmintrin.h>
#endif

namespace sylegacy {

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
    if (s.kind == K_CHOICE || s.kind == K_INT) x = std::floor (x + 0.5f);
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
        case K_ST:  std::snprintf (b, sizeof b, "%+.0f st", x); break;
        case K_DB:  std::snprintf (b, sizeof b, "%+.1f dB", x); break;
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

void Engine::prepare (double sampleRate)
{
    sr = sampleRate; os = sr < 60000 ? 8 : 4;
    firLen = 32 * os + 1; fir.assign ((size_t) firLen, 0.f); ring.assign ((size_t) firLen, 0.f);
    const double fc = 0.47 / os, beta = 10.0; double sum = 0;            // cutoff as a part of the fast rate
    for (int n = 0; n < firLen; ++n) {
        const double x = n - (firLen - 1) * 0.5, r = 2.0 * n / (firLen - 1) - 1.0;
        const double sinc = x == 0 ? 2 * fc : std::sin (2 * PI * fc * x) / (PI * x);
        const double w = i0 (beta * std::sqrt (std::max (0.0, 1 - r * r))) / i0 (beta);
        fir[(size_t) n] = (float) (sinc * w); sum += sinc * w;
    }
    for (auto& c : fir) c = (float) (c / sum);
    latencySamples = (firLen - 1) / 2 / os;
    filt.prepare (sr * os);
    for (int i = 0; i < NUM_PARAMS; ++i) v[i] = SPECS[i].def;
    reset();
}

void Engine::reset()
{
    nHeld = 0; std::fill (marker, marker + NUM_MARKERS, false); pedal = pedalHolds = false; slideOut = false; sinceNoteOn = 1 << 20;
    gate = accentOn = false; curNote = -1; pitchNow = pitchTarget = 36; phase = subPhase = 0;
    meg = megS = cap = veg = ampS = 0; gateTimer = -1; hp1 = hp2 = outHpL = 0; bend = 0; idle = 1 << 20;
    filt.reset(); std::fill (ring.begin(), ring.end(), 0.f); ringPos = 0; m = Meter();
}

void Engine::setParamValue (int i, float x) { if (i >= 0 && i < NUM_PARAMS) v[i] = std::min (SPECS[i].hi, std::max (SPECS[i].lo, x)); }
void Engine::setParam (int i, float n) { setParamValue (i, normToValue (i, n)); }

void Engine::startNote (int note, bool accent, bool slideIn)
{
    pitchTarget = note; curNote = note; accentOn = accent;
    megTau = accent ? 0.2 * std::pow (10.0, (double) v[p_accdecay]) : 0.2 * std::pow (10.0, (double) v[p_decay]);
    if (! slideIn) { pitchNow = note; meg = 1.0; veg = 1.0; if (benchBreak & 1) cap = 0; }
    gate = true; idle = 0;
    const int nl = (int) (v[p_notelen] + 0.5f);
    gateTimer = nl > 0 ? 0.25 * nl * 15.0 / tempo : -1;
}
void Engine::gateOff() { gate = false; slideOut = false; gateTimer = -1; }

void Engine::noteOn (int note, float vel)
{
    if (note < 0 || note > 127) return;
    if (note < NUM_MARKERS) {                          // a marker: no sound; it counts for a note started at this same instant
        marker[note] = true;
        if (sinceNoteOn == 0 && gate) {
            if (note == M_ACCENT) { accentOn = true; megTau = 0.2 * std::pow (10.0, (double) v[p_accdecay]); }
            if (note == M_SLIDE)  slideOut = true;
        }
        return;
    }
    const bool acc = marker[M_ACCENT] || vel * 127.f + 0.5f >= v[p_accvel];
    const bool slideIn = gate && (slideOut || (v[p_legato] > 0.5f && nHeld > 0));
    for (int i = 0; i < nHeld; ++i) if (held[i] == note) { std::copy (held + i + 1, held + nHeld, held + i); --nHeld; break; }
    if (nHeld == 16) { std::copy (held + 1, held + 16, held); --nHeld; }
    held[nHeld++] = note;
    startNote (note, acc, slideIn);
    slideOut = marker[M_SLIDE]; sinceNoteOn = 0;
}

void Engine::noteOff (int note)
{
    if (note < 0 || note > 127) return;
    if (note < NUM_MARKERS) { marker[note] = false; return; }
    for (int i = 0; i < nHeld; ++i) if (held[i] == note) { std::copy (held + i + 1, held + nHeld, held + i); --nHeld; break; }
    if (note != curNote || ! gate) return;
    if (slideOut) { gateTimer = 1.25 * 15.0 / tempo; return; }       // held for the note to come; let go by itself if none comes
    if (pedal) { pedalHolds = true; return; }
    if (nHeld > 0) { const bool a = accentOn; startNote (held[nHeld - 1], a, v[p_legato] > 0.5f); return; }
    if ((int) (v[p_notelen] + 0.5f) == 0) gateOff();                  // a fixed length ends by its own clock
}

void Engine::sustain (bool down)
{
    pedal = down;
    if (! down && pedalHolds) { pedalHolds = false; if (nHeld == 0) gateOff(); }
}
void Engine::allNotesOff() { nHeld = 0; std::fill (marker, marker + NUM_MARKERS, false); pedal = pedalHolds = false; bend = 0; gateOff(); }

void Engine::process (float* L, float* R, int n)
{
   #if defined(_MSC_VER) || defined(__SSE2__)
    _MM_SET_FLUSH_ZERO_MODE (_MM_FLUSH_ZERO_ON); _MM_SET_DENORMALS_ZERO_MODE (_MM_DENORMALS_ZERO_ON);
   #endif
    const double srOS = sr * os, dt = 1.0 / sr;
    const double reso = v[p_reso], rS = (1 - std::exp (-3.0 * reso)) / (1 - std::exp (-3.0));
    const double comp = (1.0 + rS) * 1.9;
    //  The envelope's reach and the resting cutoff, as fitted to a real unit by Open303 (see SYRE-DESIGN.md, Built).
    const double c01 = v[p_cutoff], e = v[p_envmod], nominal = 313.8 * std::pow (2394.4 / 313.8, c01);
    const double envScaler = (1 - c01) * (3.774 * e + 0.737) + c01 * (4.195 * e + 0.864), envOffset = 0.0483 * c01 + 0.2944;
    const double aAtt = 1 - std::exp (-dt / 0.003), aGlide = 1 - std::exp (-dt / (v[p_slidet] * 0.001));
    const double tauC = 0.047 + 0.100 * reso, aCap = 1 - std::exp (-dt / tauC), dCap = std::exp (-dt / (tauC + 0.11));
    const double dVeg = std::exp (-dt / 1.23), tauSoft = 0.0003 * std::pow (100.0, (double) v[p_soft]);
    const double aUp = 1 - std::exp (-dt / tauSoft), aDown = 1 - std::exp (-dt / std::max (tauSoft, 0.004));
    const double aHp1 = 1 - std::exp (-2 * PI * 44.5 / srOS), aHp2 = 1 - std::exp (-2 * PI * 24.0 / srOS);
    const double vol = std::pow (10.0, v[p_volume] / 20.0), wave = v[p_wave], sub = v[p_sub];

    for (int i = 0; i < n; ++i) {
        if (sinceNoteOn < (1 << 20)) ++sinceNoteOn;
        if (gate && gateTimer > 0) {
            gateTimer -= dt;
            if (gateTimer <= 0) { if (slideOut && nHeld > 0) gateTimer = -1; else gateOff(); }
        }
        if (idle > (long) sr) { meg = megS = cap = 0; L[i] = R[i] = 0.f; continue; }   // a second of nothing: at rest     // nothing sounding: exactly silent

        pitchNow += (pitchTarget - pitchNow) * aGlide;
        const double freq = 440.0 * std::pow (2.0, (pitchNow + v[p_tune] + bend * v[p_bendrange] - 69.0) / 12.0);
        megS += (meg - megS) * aAtt; if (! (benchBreak & 4)) meg *= std::exp (-dt / megTau);
        if (accentOn && megS > cap) cap += (megS - cap) * aCap; else cap *= dCap;
        const double octaves = envScaler * (megS - envOffset) + v[p_accent] * 3.0 * cap;
        const double cut = std::min (18000.0, std::max (20.0, nominal * std::pow (2.0, octaves)));
        filt.set (cut, DiodeLadder::kCrit() * 0.92 * rS * (1 - v[p_beyond]) + v[p_beyond] * 1.25 * DiodeLadder::kSing (cut), v[p_beyond]);
        if (gate && ! (benchBreak & 4)) veg *= dVeg;
        const double level = 0.5 * (1.0 + (accentOn ? v[p_accent] * (0.5 + 1.1 * megS) : 0.0));
        const double target = gate ? veg * level : 0.0, ampPrev = ampS;
        ampS += (target - ampS) * (target > ampS ? aUp : aDown); if (benchBreak & 2) ampS = target;
        if (! gate && ampS < 1e-6) { ampS = 0; ++idle; } else idle = 0;

        const double inc = freq / srOS;
        const double off = 0.30 - 0.22 * std::min (1.0, std::max (0.0, (pitchNow - 24.0) / 48.0));
        for (int j = 0; j < os; ++j) {
            phase += inc; if (phase >= 1) phase -= 1;
            double saw = 2 * phase - 1;                                   // a rising ramp, band-limited at its fall
            if (phase < inc) { const double t = phase / inc; saw -= t + t - t * t - 1; }
            else if (phase > 1 - inc) { const double t = (phase - 1) / inc; saw -= t * t + t + t + 1; }
            //  The square: the same ramp against itself a part of a cycle later (both edges band-limited), with the
            //  slanted top of the original's one-transistor shaper.  Its width follows the pitch.
            double p2 = phase + 0.5 * (1 + off); if (p2 >= 1) p2 -= 1;
            double saw2 = 2 * p2 - 1;
            if (p2 < inc) { const double t = p2 / inc; saw2 -= t + t - t * t - 1; }
            else if (p2 > 1 - inc) { const double t = (p2 - 1) / inc; saw2 -= t * t + t + t + 1; }
            const double sq = 0.62 * (0.87 * (saw - saw2) + 0.13 * saw);
            double x = (1 - wave) * saw + wave * sq;
            hp1 += (x - hp1) * aHp1; x -= hp1;                              // the coupling capacitor before the filter
            double y = filt.tick (0.7 * x) * comp;
            hp2 += (y - hp2) * aHp2; y -= hp2;                              // and the ones after it
            subPhase += 0.5 * inc; if (subPhase >= 1) subPhase -= 1;
            y += sub * 0.9 * std::sin (2 * PI * subPhase);
            const double a = ampPrev + (ampS - ampPrev) * (j + 1) / os;
            ring[(size_t) ringPos] = (float) (y * a); if (++ringPos == firLen) ringPos = 0;
        }
        double acc = 0; int rp = ringPos;
        for (int t = 0; t < firLen; ++t) { acc += (double) fir[(size_t) t] * ring[(size_t) rp]; if (++rp == firLen) rp = 0; }
        acc *= vol;
        const double ax = std::fabs (acc);                                  // untouched below 0.85; a soft ceiling above
        if (ax > 0.85) acc = (acc < 0 ? -1 : 1) * (0.85 + 0.15 * std::tanh ((ax - 0.85) / 0.15));
        L[i] = R[i] = (float) acc;

        m.outPeak = std::max ((float) std::fabs (acc), m.outPeak * 0.9995f);
        if ((i & 15) == 0) { m.scope[m.scopePos] = (float) acc; m.scopePos = (m.scopePos + 1) & 255; }
        m.cutoffHz = (float) cut; m.pitch = (float) pitchNow;
    }
    m.env = (float) megS; m.amp = (float) ampS; m.accentCharge = (float) cap; m.note = curNote; m.gate = gate; m.accent = accentOn;
    m.sliding = std::fabs (pitchTarget - pitchNow) > 0.05;
}

} // namespace sy
