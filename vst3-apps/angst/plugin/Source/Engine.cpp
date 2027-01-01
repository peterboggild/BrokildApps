#include "Engine.h"
#include <cmath>
#include <cstring>
#include <cstdio>
#include <vector>
#include <algorithm>
#if defined(_M_X64) || defined(__SSE2__)
 #include <xmmintrin.h>
 #include <pmmintrin.h>
 #define AN_SSE 1
#endif

namespace an {

// =============================================================== the table
const Spec SPECS[NUM_PARAMS] = {
#define X(id, name, group, kind, lo, hi, def, choices, flags, hint) { #id, name, group, kind, lo, hi, def, choices, flags, hint },
    AN_PARAMS(X)
#undef X
};

static const double PI  = 3.14159265358979323846;
static const float  PIf = 3.14159265358979f;
static const float  TAU = 6.28318530717959f;

static inline float clampf (float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static inline double clampd (double x, double a, double b) { return x < a ? a : (x > b ? b : x); }
static inline float lerpf (float a, float b, float t) { return a + (b - a) * t; }

static bool isStepped (int kind) { return kind == K_CHOICE || kind == K_INT || kind == K_ONOFF; }

float normToValue (int i, float n)
{
    const Spec& s = SPECS[i];
    n = clampf (n, 0.f, 1.f);
    if (s.kind == K_HZ || s.kind == K_SEC) return s.lo * std::pow (s.hi / s.lo, n);
    if (isStepped (s.kind))                return std::floor (s.lo + n * (s.hi - s.lo) + 0.5f);
    return s.lo + n * (s.hi - s.lo);
}

float valueToNorm (int i, float v)
{
    const Spec& s = SPECS[i];
    v = clampf (v, s.lo, s.hi);
    if (s.kind == K_HZ || s.kind == K_SEC) return std::log (v / s.lo) / std::log (s.hi / s.lo);
    return (v - s.lo) / (s.hi - s.lo);
}

int numChoices (int i)
{
    const Spec& s = SPECS[i];
    if (s.kind != K_CHOICE || s.choices == nullptr) return 0;
    int n = 1;
    for (const char* c = s.choices; *c; ++c) if (*c == '|') ++n;
    return n;
}

float lfoHz (int range, float rateValue)
{
    static const float LO[4] = { 0.f, 20.f, 200.f, 2000.f }, HI[4] = { 0.f, 200.f, 2000.f, 10000.f };
    if (range <= 0 || range > 3) return rateValue;
    return LO[range] * std::pow (HI[range] / LO[range], valueToNorm (p_lfo1_rate, rateValue));
}

int findParam (const char* id)
{
    for (int i = 0; i < NUM_PARAMS; ++i) if (std::strcmp (SPECS[i].id, id) == 0) return i;
    return -1;
}

static const float VOLUME_OFF = -35.99f;       // the lowest place of VOLUME is silence, not -36 dB

void formatValue (int i, float v, char* out, int n)
{
    const Spec& s = SPECS[i];
    switch (s.kind) {
        case K_PCT:   std::snprintf (out, (size_t) n, "%d %%", (int) std::lround (v * 100.f)); break;
        case K_BIPOL: std::snprintf (out, (size_t) n, "%+d %%", (int) std::lround (v * 100.f)); break;
        case K_CHOICE: {
            int k = (int) std::lround (v), c = 0;
            const char* p = s.choices ? s.choices : "";
            while (c < k && *p) { if (*p == '|') ++c; ++p; }
            int len = 0;
            while (p[len] && p[len] != '|' && len < n - 1) { out[len] = p[len]; ++len; }
            out[len] = 0;
            break;
        }
        case K_INT:
            if (i == p_uni_voices) std::snprintf (out, (size_t) n, "%d", (int) std::lround (v));
            else if (i == p_octave) std::snprintf (out, (size_t) n, "%+d oct", (int) std::lround (v));
            else if (i == p_bend_range) std::snprintf (out, (size_t) n, "%d st", (int) std::lround (v));
            else std::snprintf (out, (size_t) n, "%+d st", (int) std::lround (v));
            break;
        case K_HZ:
            if (v >= 1000.f)     std::snprintf (out, (size_t) n, "%.2f kHz", v / 1000.f);
            else if (v >= 100.f) std::snprintf (out, (size_t) n, "%.0f Hz", v);
            else if (v >= 10.f)  std::snprintf (out, (size_t) n, "%.1f Hz", v);
            else                 std::snprintf (out, (size_t) n, "%.2f Hz", v);
            break;
        case K_SEC:
            if (i == p_glide && v <= 0.00501f) std::snprintf (out, (size_t) n, "OFF");
            else if (v >= 1.f)    std::snprintf (out, (size_t) n, "%.2f s", v);
            else if (v >= 0.00995f) std::snprintf (out, (size_t) n, "%.0f ms", v * 1000.f);
            else                  std::snprintf (out, (size_t) n, "%.1f ms", v * 1000.f);
            break;
        case K_DB:
            if (i == p_volume && v <= VOLUME_OFF) std::snprintf (out, (size_t) n, "OFF");
            else std::snprintf (out, (size_t) n, "%+.1f dB", v);
            break;
        case K_ST:   std::snprintf (out, (size_t) n, "%.1f st", v); break;
        case K_CENT: std::snprintf (out, (size_t) n, "%+d ct", (int) std::lround (v)); break;
        case K_ONOFF: std::snprintf (out, (size_t) n, "%s", v >= 0.5f ? "ON" : "OFF"); break;
        default: out[0] = 0;
    }
}

//  What a player types, by the same law as the panel's number field (parse() in ui.html).
bool textToValue (int i, const char* text, float& out)
{
    const Spec& s = SPECS[i];
    char t[64]; int n = 0;
    while (*text == ' ' || *text == '\t') ++text;
    for (; *text && n < 63; ++text) { const char c = *text; t[n++] = c == ',' ? '.' : (c >= 'A' && c <= 'Z') ? (char) (c + 32) : c; }
    while (n > 0 && t[n - 1] == ' ') --n;
    t[n] = 0;
    if (n == 0) return false;
    if (s.kind == K_CHOICE || s.kind == K_ONOFF) {
        const char* p = s.kind == K_ONOFF ? "OFF|ON" : s.choices;
        int found = -1;
        for (int k = 0; *p; ++k) {                      // the whole name first, else the first name that begins so
            int m = 0; bool same = true;
            while (p[m] && p[m] != '|') { const char c = (p[m] >= 'A' && p[m] <= 'Z') ? (char) (p[m] + 32) : p[m]; if (m < n && c != t[m]) same = false; ++m; }
            if (same && m == n) { found = k; break; }
            if (same && m > n && found < 0) found = k;
            p += m; if (*p == '|') ++p;
        }
        if (found < 0) return false;
        out = (float) found; return true;
    }
    if ((i == p_glide || i == p_volume) && (! std::strcmp (t, "off") || ! std::strncmp (t, "-inf", 4))) { out = s.lo; return true; }
    if (! ((t[0] >= '0' && t[0] <= '9') || t[0] == '+' || t[0] == '-' || t[0] == '.')) return false;
    //  by hand: a host may have set a locale in which strtod wants a comma
    const char* q = t; double v = 0, place = 1; bool point = false, digit = false;
    const bool minus = *q == '-'; if (*q == '-' || *q == '+') ++q;
    for (; (*q >= '0' && *q <= '9') || (*q == '.' && ! point); ++q) { if (*q == '.') { point = true; continue; } digit = true; v = v * 10 + (*q - '0'); if (point) place *= 10; }
    if (! digit) return false;
    v /= place; if (minus) v = -v;
    while (*q == ' ') ++q;
    if (s.kind == K_PCT || s.kind == K_BIPOL) v /= 100.0;
    if (s.kind == K_HZ && *q == 'k') v *= 1000.0;
    if (s.kind == K_SEC && std::strcmp (q, "s") && ! (*q == 0 && point && v < s.hi)) v /= 1000.0;       // a bare number is milliseconds, "1.5" is seconds
    if (s.kind == K_INT) v = std::floor (v + 0.5);
    out = (float) std::min ((double) s.hi, std::max ((double) s.lo, v));
    return true;
}

// =============================================================== small maths
static inline uint32_t hash32 (uint32_t x)
{
    x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16;
    return x;
}
static inline float rnd01 (uint32_t x)  { return (float) (hash32 (x) >> 8) * (1.f / 16777216.f); }
static inline float rndBi (uint32_t x)  { return rnd01 (x) * 2.f - 1.f; }

static inline float fastTanh (float x)
{
    x = clampf (x, -3.f, 3.f);
    const float x2 = x * x;
    return x * (27.f + x2) / (27.f + 9.f * x2);
}
static inline double lnCosh (double x)
{
    const double a = std::fabs (x);
    return a + std::log1p (std::exp (-2.0 * a)) - 0.6931471805599453;
}
static inline float fastSin (float ph)          // ph in cycles, any value
{
    ph -= std::floor (ph);
    //  a parabola pair, refined: error under 0.1 %; used where a table would do
    float x = ph * 4.f;
    float y;
    if (x < 2.f) { x -= 1.f; y = 1.f - x * x; }
    else         { x -= 3.f; y = x * x - 1.f; }
    return y * (0.775f + 0.225f * std::fabs (y));
}

//  Residual of a band-limited unit step (two samples wide).
//  post(t): t = time since the step, 0..1 samples.  pre(t): t = time until the step, 0..1.
static inline float blepPost (float t) { const float u = 1.f - t; return -0.5f * u * u; }
static inline float blepPre  (float t) { const float u = 1.f - t; return  0.5f * u * u; }

//  A rising saw, -1..1, band-limited for a phase step of d per sample (d may be negative under phase modulation).
static inline float sawBL (float th, float d, bool bl)
{
    float v = 2.f * th - 1.f;
    if (! bl) return v;
    float a = std::fabs (d);
    if (a < 1e-9f) return v;
    if (a > 0.5f) a = 0.5f;
    if (d > 0.f) {
        if (th < a)            { const float t = th / a;          v -= 2.f * blepPost (t); }
        else if (th > 1.f - a) { const float t = (1.f - th) / a;  v -= 2.f * blepPre (t); }
    } else {
        if (th > 1.f - a)      { const float t = (1.f - th) / a;  v += 2.f * blepPost (t); }
        else if (th < a)       { const float t = th / a;          v += 2.f * blepPre (t); }
    }
    return v;
}

static inline float frac1 (float x) { return x - std::floor (x); }

//  The four waves of A and B.  th = phase 0..1, d = phase step per sample.
static inline float oscWave (int type, float th, float d, float shape, bool bl)
{
    switch (type) {
        default:
        case 0: {   // SAW; SHAPE adds the saw an octave up (two saws half a cycle apart are one saw at twice the pitch)
            const float s1 = sawBL (th, d, bl);
            if (shape < 0.001f) return s1;
            const float s2 = sawBL (frac1 (th + 0.5f), d, bl);
            return (s1 + shape * s2) / (1.f + shape * (1.f - shape));
        }
        case 1: {   // PULSE; SHAPE narrows it from a square to a thin pulse
            const float w = 0.5f - 0.46f * shape;
            const float v = sawBL (th, d, bl) - sawBL (frac1 (th + w), d, bl);
            return v * (0.55f + 0.45f / (0.3f + 2.8f * w));     // a thin pulse has little rms: lift it
        }
        case 2: {   // FOLD: a sine folded back on itself by a sine
            const float s = fastSin (th);
            return fastSin ((1.f + 7.f * shape) * 0.25f * s);
        }
        case 3: {   // VOX: a windowed sine restarted every cycle - a formant at (1..8) x the pitch
            const float r = 1.f + 7.f * shape;
            const float w = (1.f - th);
            return fastSin (th * r) * w * w * 1.6f;
        }
    }
}

// =============================================================== half-band filters
struct Halfband {
    int K = 0;
    std::vector<float> h;       // tap 2q+1, q = 0..K-1
    std::vector<float> buf;
    int mask = 0, w = 0;

    static double bessI0 (double x)
    {
        double s = 1.0, t = 1.0;
        for (int k = 1; k < 40; ++k) { t *= (x / (2.0 * k)) * (x / (2.0 * k)); s += t; }
        return s;
    }
    void design (int K_, double beta)
    {
        K = K_;
        h.assign ((size_t) K, 0.f);
        double sum = 0.0;
        std::vector<double> t ((size_t) K);
        for (int q = 0; q < K; ++q) {
            const double n = 2.0 * q + 1.0;
            const double r = n / (2.0 * K);
            const double win = bessI0 (beta * std::sqrt (std::max (0.0, 1.0 - r * r))) / bessI0 (beta);
            t[(size_t) q] = std::sin (PI * n / 2.0) / (PI * n) * win;
            sum += 2.0 * t[(size_t) q];
        }
        for (int q = 0; q < K; ++q) h[(size_t) q] = (float) (t[(size_t) q] * 0.5 / sum);
        int n = 16;
        while (n < 4 * K + 4) n <<= 1;
        buf.assign ((size_t) n, 0.f);
        mask = n - 1;
        w = 0;
    }
    void reset () { std::fill (buf.begin(), buf.end(), 0.f); w = 0; }
    inline void push (float x) { buf[(size_t) (w & mask)] = x; ++w; }
    //  decimator output: centre is 2K-1 samples behind the newest
    inline float out () const
    {
        const int c = w - 1 - (2 * K - 1);
        float acc = 0.5f * buf[(size_t) (c & mask)];
        for (int q = 0; q < K; ++q)
            acc += h[(size_t) q] * (buf[(size_t) ((c - (2 * q + 1)) & mask)] + buf[(size_t) ((c + (2 * q + 1)) & mask)]);
        return acc;
    }
    //  interpolator: after push(x) at the low rate, the two high-rate samples
    inline float up0 () const { return buf[(size_t) ((w - 1 - K) & mask)]; }
    inline float up1 () const
    {
        const int m = w - 1;
        float acc = 0.f;
        for (int q = 0; q < K; ++q)
            acc += h[(size_t) q] * (buf[(size_t) ((m - K - q) & mask)] + buf[(size_t) ((m - K + 1 + q) & mask)]);
        return 2.f * acc;
    }
};

// =============================================================== per-channel state of the upper path
static const int FBN   = 16384;         // drive feedback and comb lines (power of two)
static const int FBMSK = FBN - 1;

struct Svf { float s1 = 0, s2 = 0; };

struct DriveCh {
    float  lpa = 0, lpb = 0;            // two one-poles in front: nothing above the audio band goes into a shaper
    double xp = 0, Fp = 0;              // ADAA memory, first shaper
    double xp2 = 0, Fp2 = 0;            // ADAA memory, second shaper (AMP)
    float  dc = 0;                      // DC blocker after the shaper
    float  fbLp = 0, fbDc = 0;          // tone and DC of the feedback path
    float  ampHp = 0, ampLp = 0;        // AMP: tight low cut, inter-stage roll-off
    Svf    cab;                         // AMP: the speaker
    float  crHold = 0, crPend = 0;             // CRUSH: held value, the sample waiting for its correction
    float* buf = nullptr;               // feedback line
    int    w = 0;
    void clear ()
    {
        float* b = buf;
        *this = DriveCh();
        buf = b;
        if (buf) std::memset (buf, 0, sizeof (float) * FBN);
    }
    //  another curve from here on: what was remembered of the old one's integral would come out as a spike
    void turned (int kind) { xp = xp2 = 0.0; Fp2 = 0.0; Fp = kind == 0 ? std::log (std::cosh (0.38)) : kind == 2 ? -1.0 : 0.0; }
};

struct ChanState {
    float   biteLp = 0;
    DriveCh pre, post;
    float   lad[4] = { 0, 0, 0, 0 };
    Svf     scr;
    Svf     frm[3];
    float   frmBody = 0;
    float   combDamp = 0;
    float*  comb = nullptr;
    int     combW = 0;
    Svf     bell, dark;
    Svf     pth[2];                     // PANIC THROAT
    float   pthBody = 0;

    void clear ()
    {
        float* c = comb; float* b1 = pre.buf; float* b2 = post.buf;
        *this = ChanState();
        comb = c; pre.buf = b1; post.buf = b2;
        pre.clear(); post.clear();
        if (comb) std::memset (comb, 0, sizeof (float) * FBN);
    }
    void copyFrom (const ChanState& o)
    {
        float* c = comb; float* b1 = pre.buf; float* b2 = post.buf;
        *this = o;
        comb = c; pre.buf = b1; post.buf = b2;
        std::memcpy (comb, o.comb, sizeof (float) * FBN);
        std::memcpy (pre.buf, o.pre.buf, sizeof (float) * FBN);
        std::memcpy (post.buf, o.post.buf, sizeof (float) * FBN);
    }
};

struct DrvP {               // what one drive stage needs for a sample
    int   kind;
    float gain, wet, makeup, fb, delay;
    float crN; bool crWrap; float crT;     // CRUSH: levels; did its clock tick in this sample, and how long ago
};

// first-order antiderivative anti-aliasing: the mean of f between the last input and this one
#define AN_ADAA(xp, Fp, x, Fexpr, fexprMid)                                    \
    do {                                                                       \
        const double F_ = (Fexpr);                                             \
        const double dx_ = (x) - (xp);                                         \
        if (std::fabs (dx_) > 1e-5) y = (F_ - (Fp)) / dx_;                     \
        else { const double m = 0.5 * ((x) + (xp)); y = (fexprMid); }          \
        (xp) = (x); (Fp) = F_;                                                 \
    } while (0)

static const double TUBE_BIAS = 0.38;
static const double TUBE_TB   = 0.36271;        // tanh(0.38)

struct DriveConst { float kIn, kFbLp, kDc, kAmpHp, kAmpLp, cabG, cabR, kRectHp; };

static inline float driveSample (DriveCh& s, float x, const DrvP& p, const DriveConst& c)
{
    s.lpa += c.kIn * (x - s.lpa);
    s.lpb += c.kIn * (s.lpa - s.lpb);
    const float xin = s.lpb;

    //  feedback: the shaper's own output, one tuned delay ago
    float fbv = 0.f;
    if (p.fb > 0.f) {
        float rd = (float) s.w - p.delay;
        if (rd < 0.f) rd += (float) FBN;
        const int   i0 = (int) rd;
        const float fr = rd - (float) i0;
        const float a = s.buf[i0 & FBMSK], b = s.buf[(i0 + 1) & FBMSK];
        s.fbLp += c.kFbLp * ((a + fr * (b - a)) - s.fbLp);
        s.fbDc += c.kDc * (s.fbLp - s.fbDc);
        fbv = s.fbLp - s.fbDc;
    }
    //  the feedback is NOT multiplied by the drive: a loud note saturates the shaper and so closes the loop on its own,
    //  and the ring and the howl live in the gaps - between the edges of the wave and in the tail of the note
    const double u = (double) p.gain * (double) xin + (double) p.fb * fbv;
    double y = 0.0;

    switch (p.kind) {
        default:
        case 0:     // TUBE: a biased tanh - even and odd harmonics, soft
            AN_ADAA (s.xp, s.Fp, u, lnCosh (u + TUBE_BIAS) - u * TUBE_TB, std::tanh (m + TUBE_BIAS) - TUBE_TB);
            break;
        case 1:     // CLIP: a hard, symmetric clipper - odd harmonics only, square and buzzy
            AN_ADAA (s.xp, s.Fp, u, (std::fabs (u) <= 1.0 ? 0.5 * u * u : std::fabs (u) - 0.5), clampd (m, -1.0, 1.0));
            break;
        case 2:     // FOLD: a sine folder - the harmonics move with the level
            AN_ADAA (s.xp, s.Fp, u, -std::cos (u), std::sin (m));
            break;
        case 3: {   // RECTIFY: mostly full-wave, its DC taken out, then a soft clipper - the octave above, torn
            //  (rectifying and clipping in one curve would flatten into DC at high gain: the two are kept apart)
            double w;
            {
                const double F = (u >= 0.0) ? 0.5 * u * u : -0.35 * u * u;      // integral of u (u >= 0) and of -0.7 u (u < 0)
                const double dx = u - s.xp;
                if (std::fabs (dx) > 1e-5) w = (F - s.Fp) / dx;
                else { const double m = 0.5 * (u + s.xp); w = (m >= 0.0 ? m : -0.7 * m); }
                s.xp = u; s.Fp = F;
            }
            s.ampHp += c.kRectHp * ((float) w - s.ampHp);
            const double v2 = 1.8 * (w - s.ampHp);
            AN_ADAA (s.xp2, s.Fp2, v2, lnCosh (v2), std::tanh (m));
            break;
        }
        case 4: {   // CRUSH: sample-and-hold on a clock that follows the note, and few levels; the steps are band-limited
            float cur = s.crHold;
            if (p.crWrap) {
                const float t = p.crT;
                float v = clampf ((float) u + ((float) s.xp - (float) u) * t, -1.f, 1.f);      // the input at the tick itself, not at this sample
                v = std::floor (v * p.crN + 0.5f) / p.crN;
                const float dl = v - s.crHold;
                s.crPend += dl * 0.5f * t * t;
                cur = v - dl * 0.5f * (1.f - t) * (1.f - t);
                s.crHold = v;
            }
            y = s.crPend;
            s.crPend = cur;
            s.xp = u;
            break;
        }
        case 5: {   // AMP: tight low cut, a biased stage, roll-off, a hard stage, a speaker
            s.ampHp += c.kAmpHp * ((float) u - s.ampHp);
            const double v = u - 0.9 * s.ampHp;
            AN_ADAA (s.xp, s.Fp, v, lnCosh (v + TUBE_BIAS) - v * TUBE_TB, std::tanh (m + TUBE_BIAS) - TUBE_TB);
            s.ampLp += c.kAmpLp * ((float) y - s.ampLp);
            const double v2 = 3.0 * s.ampLp;
            double y1 = y;
            AN_ADAA (s.xp2, s.Fp2, v2, (std::fabs (v2) <= 1.0 ? 0.5 * v2 * v2 : std::fabs (v2) - 0.5), clampd (m, -1.0, 1.0));
            (void) y1;
            //  the speaker: a resonant 12 dB low-pass
            const float g = c.cabG, R = c.cabR;
            const float hp = ((float) y - (2.f * R + g) * s.cab.s1 - s.cab.s2) / (1.f + 2.f * R * g + g * g);
            const float bp = g * hp + s.cab.s1;
            const float lp = g * bp + s.cab.s2;
            s.cab.s1 = bp + g * hp; s.cab.s2 = lp + g * bp;
            y = lp;
            break;
        }
    }
    s.buf[s.w] = (float) y;
    s.w = (s.w + 1) & FBMSK;

    float yo = (float) y - s.dc;
    s.dc += c.kDc * ((float) y - s.dc);
    yo *= p.makeup;
    return x + p.wet * (yo - x);
}

static inline float crushRatio (float d) { return std::max (2.f, std::floor (96.f * std::pow (2.f, -5.f * d) + 0.5f)); }

//  how hard each kind is driven for DIRT 0..1
static inline float driveGain (int kind, float d)
{
    switch (kind) {
        default:
        case 0: return std::pow (10.f, d * 1.70f);
        case 1: return 1.2f * std::pow (10.f, d * 1.55f);
        case 2: return 1.3f + d * d * 13.f;
        case 3: return std::pow (10.f, d * 1.50f);
        case 4: return 1.f + 2.5f * d;
        case 5: return 0.8f * std::pow (10.f, d * 1.80f);
    }
}

// =============================================================== the voice
enum {  // linearly interpolated controls, one step per oversampled sample
    C_G, C_RES, C_F2, C_F3, C_COMB,
    C_AMPUP, C_AMPCORE,
    C_ASH, C_BSH, C_ALV, C_BLV,
    C_X1, C_X2, C_X3,
    C_T1, C_T2,
    C_BITEPRE, C_BITEPOST, C_DARK,
    C_CRACK,
    C_G1, C_WET1, C_MK1, C_FB1, C_DL1,
    C_G2, C_WET2, C_MK2, C_FB2, C_DL2,
    C_PTMIX, C_PTG1, C_PTG2,
    C_COREH2, C_COREH3, C_CORESH,
    NC
};
enum { D_CORE, D_A, D_B, D_X1, D_X2, D_X3, D_T1, D_T2, ND };   // phase steps, in double

enum { ENV_OFF, ENV_DELAY, ENV_ATTACK, ENV_DECAY, ENV_RELEASE };

struct EngineImpl;


struct Voice {
    bool   active = false, gate = false, stealing = false, fresh = false, stereo = false;
    int    note = 60;
    float  vel = 1.f;
    double pitchCur = 60.0, pitchTarget = 60.0;
    float  t = 0.f, tHeld = 0.f, preDelay = 0.f;
    float  fade = 1.f;

    int    ampStage = ENV_OFF;
    float  ampLvl = 0.f;
    int    fStage = ENV_OFF;
    float  fLvl = 0.f, fT = 0.f, fRelFrom = 0.f;

    double phCore = 0, phA[7] = {}, phB[7] = {}, phM[7] = {}, phX[3] = {}, phXm[3][3] = {}, phT[2] = {};
    float  syncH[7] = {};
    float  pmPrev = 0.f;
    float  crPrev[2] = { 0.f, 0.f };
    double beatPh = 0.0; bool beatLocked = true; float beatHp = 0.f, beatLp = 0.f;    // oscillator B on the beat
    float  xOut[3] = {};
    uint32_t rng = 1, crackRng = 1;
    float  nzHold[3] = {};
    float  crackLp = 0.f, crackLp2 = 0.f;

    float  flP = 0, flC = 0, flD = 0, flPh = 0;         // FLINCH draws for this note
    float  chokeV = 1.f, chokeG = 1.f; bool chokeOn = true;
    int    kindNow = 0; float kindFade = 1.f;          // the drive kind in use; another one comes in through a short dip of the drive
    float  chokeLvl = 0.f;
    double tremPh = 0.0;
    float  dissA = 0.f, dissB = 0.f;                    // wander phases
    float  ptEnv = 0.f;
    float  upPeak = 0.f;                                // post-drive level, for CHOKE and the meter
    double coreHz = 55.0;                               // where the core is now: the split follows it

    float  cur[NC] = {}, inc[NC] = {};
    double dcur[ND] = {}, dinc[ND] = {};
    float  uniRatio[7] = {}, uniL[7] = {}, uniR[7] = {};
    int    nUni = 1;
    float  uniNorm = 1.f;

    ChanState ch[2];

    void tick (EngineImpl& E, float dt);
    void render (EngineImpl& E, int n, float* core, float* upL, float* upR);
    void start (EngineImpl& E, int note, float vel, double fromPitch, bool resetPhases);
    void retrigger (EngineImpl& E, int note, float vel);
    void drawFlinch (EngineImpl& E);
};

// =============================================================== engine internals
enum { T_OFF, T_CUT, T_RES, T_DIRT, T_FB, T_FBTONE, T_ASH, T_BSH, T_PITCH, T_X1, T_X2, T_X3, T_BITE, T_UPLVL, T_MENACE, T_COUNT };
enum { PN_FLINCH, PN_CHOKE, PN_THROAT, PN_DISS, PN_TREMOR, PN_INTR, PN_TUNNEL, PN_SEIZ, PN_BLACK };
/*  Two PANIC knobs reach their amount by a curve, so that every tenth of the knob does something: CHOKE by the square
    root, TUNNEL so that it closes at 4 k^2 a second (the amount t closes at 1.25 t^2 + .08 t, and runs to nearly 2).
    ATTACK's ramp moves the amount, not the knob.  panicKnob is the way back, for the panel's arc.                    */
static float panicAmount (int i, float k)
{
    if (k <= 0.f) return 0.f;
    return i == PN_CHOKE ? std::sqrt (k) : i == PN_TUNNEL ? (std::sqrt (0.0064f + 20.f * k * k) - 0.08f) / 2.5f : k;
}
static float panicKnob (int i, float a) { return i == PN_CHOKE ? a * a : i == PN_TUNNEL ? std::sqrt ((1.25f * a * a + 0.08f * a) / 4.f) : a; }
enum { EV_NONE, EV_INTR, EV_SEIZ, EV_DROP, EV_TAPE };

static const int   PANIC_BASE[NUM_PANIC]  = { p_pa_flinch, p_pa_choke, p_pa_throat, p_pa_dissociate, p_pa_tremor, p_pa_intrusive, p_pa_tunnel, p_pa_seizure, p_pa_blackout };
static const int   PANIC_DEPTH[NUM_PANIC] = { p_pd_flinch, p_pd_choke, p_pd_throat, p_pd_dissociate, p_pd_tremor, p_pd_intrusive, p_pd_tunnel, p_pd_seizure, p_pd_blackout };
static const float SYNC_BEATS[15] = { 0.f, 16.f, 8.f, 4.f, 2.f, 1.f, 0.5f, 0.25f, 0.125f, 2.f / 3.f, 1.f / 3.f, 1.f / 6.f, 1.5f, 0.75f, 0.375f };

//  vowel path for THROAT: u - o - a - e - i  (F1, F2, F3 in Hz)
static const float VOWELS[5][3] = {
    { 320.f,  800.f, 2300.f }, { 480.f,  950.f, 2500.f }, { 760.f, 1250.f, 2650.f }, { 520.f, 1850.f, 2600.f }, { 300.f, 2350.f, 3100.f }
};
static inline void vowelAt (float p, float shift, float& f1, float& f2, float& f3)
{
    p = clampf (p, 0.f, 1.f) * 4.f;
    int i = (int) p; if (i > 3) i = 3;
    const float t = p - (float) i;
    f1 = VOWELS[i][0] * std::pow (VOWELS[i + 1][0] / VOWELS[i][0], t) * shift;
    f2 = VOWELS[i][1] * std::pow (VOWELS[i + 1][1] / VOWELS[i][1], t) * shift;
    f3 = VOWELS[i][2] * std::pow (VOWELS[i + 1][2] / VOWELS[i][2], t) * shift;
}

struct EngineImpl {
    double sr = 48000.0, fsOS = 192000.0;
    int    OS = 4, TICK = 8, TOS = 32;
    int    lat = 0;
    bool   prepared = false;

    float val[NUM_PARAMS];
    float sm[NUM_PARAMS];
    bool  smFresh = true;

    //  playing
    int   heldNote[16]; bool heldSus[16]; int nHeld = 0;
    bool  pedal = false;
    float bend = 0.f, bendSm = 0.f, wheelV = 0.f, wheelSm = 0.f;
    Voice v[2];
    int   curV = 0;
    double lastPitch = 60.0; bool anyNote = false;
    uint32_t noteCounter = 0;
    int   tickLeft = 0, elapsed = 0;
    int   benchFlags = 0;
    double benchTune = 0.0;

    //  transport
    double bpm = 120.0, ppq = 0.0;
    bool   playing = false;
    long long lastGrid = -1;

    //  modulation
    //  the LFOs at audio rate (a fast RANGE, or SYNC on NOTE): one buffer per LFO for the samples being rendered
    bool   fastOn[2] = { false, false }, fastAny = false;
    int    fastTarget[2] = { 0, 0 }, fastShape[2] = { 0, 0 };
    float  fastAmt[2] = { 0, 0 };
    double fastPh[2] = { 0, 0 }, fastInc[2] = { 0, 0 }, fastIncT[2] = { 0, 0 };
    float  fastHold[2] = { 0, 0 }, fastPend[2] = { 0, 0 }; uint32_t fastSeed[2] = { 101, 211 };
    std::vector<float> lfoBuf[2];
    //  oscillator B on the beat: the exact position of the next sample, counted in samples from a base
    double bBase = 0.0; long long bN = 0;
    double segCycle0 = 0.0, beatStep = 0.0; float beatModSt = 0.f;
    double guard[2][6]; bool guardOn = false; float guardW = 0.f; double guardG = 0.0014;
    double lfoPh[2] = { 0, 0 };
    float  lfoRnd[2] = { 0, 0 };
    uint32_t lfoSeed[2] = { 11, 23 };
    float  mod[T_COUNT];
    float  vibPh = 0.f, menPh = 0.f;
    float  att = 0.f;
    float  eff[NUM_PANIC];
    float  live[NUM_PANIC];

    //  effective globals for this tick (after smoothing and modulation)
    float gDirt = 0, gRes = 0, gFb = 0, gFbTone = 0, gASh = 0, gBSh = 0, gBite = 0, gMen = 0, gUpLvl = 1, gCutOct = 0, gPitchSt = 0;
    float gXl[3] = { 0, 0, 0 };
    bool  coreToo = false;

    //  drive level table: [kind][dirt 0..8][fb 0..2]
    float mk[6][9][3];
    DriveConst dc;
    float kBite = 0, coreTriNorm = 1.f, coreSqNorm = 1.f;

    //  tick buffers (oversampled)
    std::vector<float> bCore, bL, bR;
    std::vector<float> fbMem;                  // all feedback and comb lines

    //  decimators: core, upper L, upper R
    Halfband d1[3], d2[3];
    //  the clipper's own 2x
    Halfband cu[2], cd[2];

    //  base-rate chain
    double xo[2][6];                           // crossover: three SVF high-passes per channel (36 dB/oct)
    double xoG = 0.01, xoGt = 0.01, xoH = 0.008, xoHt = 0.008; bool xoSnap = true;
    bool   idle = true; int quiet = 0;
    std::vector<float> dsL, dsR; int dsN = 0, dsW = 0; float dsCur = 0.f, dsTarget = 0.f; bool dsActive = false;
    std::vector<float> recL, recR; int recN = 0, recW = 0;
    int   evType = EV_NONE; double evRead = 0.0; int evStart = 0, evLen = 1, evPos = 0, evLeft = 0, evDur = 1;
    float altGain = 0.f, altTarget = 0.f, evDuck = 1.f;
    float tunC = 0.f; Svf tunHp[2], tunLp[2]; float tunSinceNote = 0.f; bool tunActive = false;
    float tunGh = 0, tunGl = 1, tunWid = 1, tunLvl = 1, tunMix = 0;
    float glueEnv = 0.f, glueGain = 1.f, glueThr = 1.f, glueMk = 1.f; bool glueOn = false;
    float trimG = 1.f, volG = 1.f, trimCur = 1.f, volCur = 1.f;
    float clipAmt = 0.f;

    Meter meter;
    float mOut = 0, mCore = 0, mUp = 0; double mSq = 0; int mCount = 0, scopeDiv = 0;

    // ------------------------------------------------------------ helpers
    float makeup (int kind, float d, float fb) const
    {
        d = clampf (d, 0.f, 1.f) * 8.f;
        fb = clampf (fb, 0.f, 1.f) * 2.f;
        int i = (int) d; if (i > 7) i = 7;
        int j = (int) fb; if (j > 1) j = 1;
        const float u = d - (float) i, w = fb - (float) j;
        const float a = lerpf (mk[kind][i][j], mk[kind][i + 1][j], u);
        const float b = lerpf (mk[kind][i][j + 1], mk[kind][i + 1][j + 1], u);
        return lerpf (a, b, w);
    }
    void calibrate ();
    void placeLines ()
    {
        float* m = fbMem.data();
        for (auto& vv : v)
            for (int c = 0; c < 2; ++c) { vv.ch[c].pre.buf = m; m += FBN; vv.ch[c].post.buf = m; m += FBN; vv.ch[c].comb = m; m += FBN; }
    }
    void controlTick (float dt);
    void renderTick (int n, float* L, float* R);
    void postSample (float c, float ul, float ur, float& oL, float& oR);
    void gridEvent (long long q);
    void goIdle ();
    void trigger (int note, float vel, bool wasHeld);
    void addMod (int target, float src, float amt)
    {
        if (target <= T_OFF || target >= T_COUNT) return;
        if (target == T_PITCH) mod[target] += src * amt * std::fabs (amt) * 24.f;
        else                   mod[target] += src * amt;
    }
};

// --------------------------------------------------------------- calibration of the drives
/*  Every kind is level-matched by a TABLE measured here, from the parameters
    alone: a measured follower would breathe.  The test signal is two saws a
    fifth apart at the level the oscillators deliver.                        */
void EngineImpl::calibrate ()
{
    std::vector<float> line ((size_t) FBN);
    const int N = 30000, WARM = 12000;
    const double f0 = 55.0;
    const double ia = f0 / fsOS, ib = f0 * 1.004 / fsOS;
    const float kLp = 1.f - std::exp (-TAU * 3000.f / (float) fsOS);
    const double gh = std::tan (PI * 1.3 * f0 / fsOS);
    for (int kind = 0; kind < 6; ++kind)
        for (int di = 0; di < 9; ++di)
            for (int fi = 0; fi < 3; ++fi) {
                //  two signals, their results averaged in dB: one saw (clipped, most of it is fundamental, which the split
                //  takes away) and a saw with a pulse a few cents off (clipped, it is rich above the split).  A real patch
                //  lies between them; the measured spread is about +-3 dB (bench, section 13).
                double logSum = 0.0;
                for (int sv = 0; sv < 2; ++sv) {
                    DriveCh s; s.buf = line.data(); s.clear();
                    DrvP p;
                    const float d = (float) di / 8.f;
                    p.kind = kind; p.gain = driveGain (kind, d); p.wet = 1.f; p.makeup = 1.f;
                    p.fb = (float) (fi * 0.5) * (float) (fi * 0.5) * 3.2f;
                    p.delay = (float) (fsOS / (f0 * 2.0));
                    p.crN = 2.f + 30.f * (1.f - d) * (1.f - d);
                    const double crR = crushRatio (d);
                    double pa = 0.0, pb = 0.37, si = 0.0, so = 0.0, lp = 0.0, crPrev = 0.0;
                    double hi[2][2] = { { 0, 0 }, { 0, 0 } };       // the same high-pass on what goes in and what comes out
                    for (int n = 0; n < N; ++n) {
                        pa += ia; if (pa >= 1.0) pa -= 1.0;
                        pb += ib; if (pb >= 1.0) pb -= 1.0;
                        float raw = 0.45f * sawBL ((float) pa, (float) ia, true);
                        if (sv == 1) raw += 0.27f * (sawBL ((float) pb, (float) ib, true) - sawBL (frac1 ((float) pb + 0.5f), (float) ib, true));
                        lp += kLp * (raw - lp);
                        const float x = 0.35f * raw + 0.65f * (float) lp;   // between what the drive sees before the filter and after it
                        const double c = pa * crR + 0.5 - std::floor (pa * crR + 0.5);
                        p.crWrap = c < crPrev; p.crT = clampf ((float) (c / (ia * crR)), 0.f, 1.f); crPrev = c;
                        const float y = driveSample (s, x, p, dc);
                        double v[2] = { x, y };
                        for (int k = 0; k < 2; ++k) {
                            const double R = 0.7071;
                            const double hp = (v[k] - (2.0 * R + gh) * hi[k][0] - hi[k][1]) / (1.0 + 2.0 * R * gh + gh * gh);
                            const double bp = gh * hp + hi[k][0];
                            const double lpp = gh * bp + hi[k][1];
                            hi[k][0] = bp + gh * hp; hi[k][1] = lpp + gh * bp;
                            v[k] = hp;
                        }
                        if (n >= WARM) { si += v[0] * v[0]; so += v[1] * v[1]; }
                    }
                    logSum += 0.5 * std::log (si / std::max (so, 1e-12));
                }
                mk[kind][di][fi] = (float) std::exp (0.5 * logSum);
            }
}

// --------------------------------------------------------------- voice start
void Voice::drawFlinch (EngineImpl& E)
{
    const uint32_t s = E.noteCounter * 2654435761U + (uint32_t) note * 97U;
    flP  = rndBi (s + 1);
    flC  = rndBi (s + 2);
    flD  = rnd01 (s + 3);
    flPh = rnd01 (s + 4);
}

void Voice::start (EngineImpl& E, int n, float vl, double fromPitch, bool resetPhases)
{
    active = true; gate = true; stealing = false; fresh = true;
    note = n; vel = vl;
    pitchTarget = (double) n; pitchCur = fromPitch;
    t = 0.f; tHeld = 0.f; fade = 1.f;
    drawFlinch (E);
    const float fl = E.eff[PN_FLINCH];
    preDelay = fl * flD * 0.014f;
    ampStage = preDelay > 0.f ? ENV_DELAY : ENV_ATTACK; ampLvl = 0.f;
    fStage = ENV_ATTACK; fLvl = 0.f; fT = 0.f;
    if (resetPhases) {
        //  the same start every note: the centre copy at zero, the others on a fixed golden-ratio spread
        const double off = (double) (fl * flPh);
        phCore = 0.0;
        for (int i = 0; i < 7; ++i) {
            const double g = (i == 0) ? 0.0 : std::fmod (0.6180339887 * i, 1.0);
            phA[i] = std::fmod (g + off, 1.0);
            phB[i] = std::fmod (g * 0.754877666 + 0.25 + off, 1.0);
            phM[i] = g; syncH[i] = 0.f;
        }
        for (int i = 0; i < 3; ++i) { phX[i] = 0.0; xOut[i] = 0.f; nzHold[i] = 0.f; phXm[i][0] = 0.1; phXm[i][1] = 0.37; phXm[i][2] = 0.71; }
        phT[0] = 0.33; phT[1] = 0.61;
        rng = 0x1234567u;
    }
    crackRng = 0xC0FFEEu; crackLp = 0.f; crackLp2 = 0.f;
    pmPrev = 0.f; crPrev[0] = crPrev[1] = 0.f;
    beatLocked = true; beatHp = 0.f; beatLp = 0.f;
    chokeV = 1.f; chokeG = 1.f; chokeOn = true; chokeLvl = 0.f;
    tremPh = 0.0; ptEnv = 0.f; upPeak = 0.f;
    dissA = rnd01 (E.noteCounter * 31u + 7u); dissB = rnd01 (E.noteCounter * 57u + 3u);
    ch[0].clear(); ch[1].clear();
    stereo = false;
}

void Voice::retrigger (EngineImpl& E, int n, float vl)
{
    //  same voice, nothing reset: the envelopes start again from where they are
    gate = true; stealing = false; fade = 1.f;
    note = n; vel = vl; pitchTarget = (double) n;
    t = 0.f; tHeld = 0.f;
    drawFlinch (E);
    preDelay = 0.f;
    ampStage = ENV_ATTACK;
    fStage = ENV_ATTACK; fT = 0.f;
    crackRng = 0xC0FFEEu;
    tremPh = 0.0;
}

// --------------------------------------------------------------- voice: once per tick
void Voice::tick (EngineImpl& E, float dt)
{
    const float* S = E.sm;
    const float fsOS = (float) E.fsOS;
    float tg[NC];
    double dtg[ND];
    if (fresh) dt = 0.f;            // it started this instant: nothing has passed yet

    t += dt;
    if (gate) tHeld += dt;

    // ---------------- envelopes
    const float lenScale = clampf (std::sqrt (S[p_length] / 0.6f), 0.35f, 3.f);
    const float relT = S[p_amp_release] * lenScale;
    switch (ampStage) {
        case ENV_DELAY:
            preDelay -= dt;
            if (preDelay <= 0.f) ampStage = ENV_ATTACK;
            break;
        case ENV_ATTACK:
            ampLvl += dt / std::max (S[p_amp_attack], 0.0003f);
            if (ampLvl >= 1.f) { ampLvl = 1.f; ampStage = ENV_DECAY; }
            break;
        case ENV_DECAY: {
            const float sus = S[p_amp_sustain];
            ampLvl = sus + (ampLvl - sus) * std::exp (-dt * 2.3f / S[p_length]);
            break;
        }
        case ENV_RELEASE:
            ampLvl *= std::exp (-dt * 4.6f / relT);
            ampLvl -= dt * 0.02f / relT;
            if (ampLvl <= 1e-4f) { ampLvl = 0.f; ampStage = ENV_OFF; }
            break;
        default: break;
    }
    if (! gate && ampStage != ENV_RELEASE && ampStage != ENV_OFF) ampStage = ENV_RELEASE;

    const float fDecay = S[p_fenv_decay] * lenScale;
    if (ampStage != ENV_DELAY) {
        if (! gate && fStage != ENV_RELEASE && fStage != ENV_OFF) { fStage = ENV_RELEASE; }
        switch (fStage) {
            case ENV_ATTACK:
                fLvl += dt / std::max (S[p_fenv_attack], 0.0003f);
                if (fLvl >= 1.f) { fLvl = 1.f; fStage = ENV_DECAY; fT = 0.f; }
                break;
            case ENV_DECAY: {
                fT += dt;
                const float u = clampf (fT / fDecay, 0.f, 1.f);
                const float sh = std::pow (1.f - u, 1.f + 5.f * S[p_fenv_curve]);
                fLvl = S[p_fenv_sustain] + (1.f - S[p_fenv_sustain]) * sh;
                break;
            }
            case ENV_RELEASE:
                fLvl *= std::exp (-dt * 4.6f / relT);
                if (fLvl < 1e-4f) { fLvl = 0.f; fStage = ENV_OFF; }
                break;
            default: break;
        }
    }

    if (stealing) {
        fade -= dt / 0.005f;
        if (fade <= 0.f) { fade = 0.f; active = false; }
    }
    if (ampStage == ENV_OFF && ! gate) active = false;

    // ---------------- pitch
    const float glide = S[p_glide];
    if (glide <= 0.00501f) pitchCur = pitchTarget;
    else pitchCur += (pitchTarget - pitchCur) * (1.0 - std::exp (-(double) dt * 3.0 / glide));

    const float velS = S[p_velocity];
    const float hitV = S[p_hit] * (1.f - 0.5f * velS * (1.f - vel));
    const float snapSt = hitV * S[p_snap] * std::exp (-t * 3.f / S[p_snap_time]);
    const float fl = E.eff[PN_FLINCH];
    const float flSt = fl * flP * 9.f * std::exp (-t / 0.045f);
    const float flOct = fl * flC * 2.6f * std::exp (-t / 0.12f);

    //  DISSOCIATE: the upper path wanders off in pitch (its delay is in the base-rate chain)
    const float di = E.eff[PN_DISS];
    float dissSt = 0.f;
    if (di > 0.f) {
        dissA += dt * 0.23f; dissB += dt * 0.071f;
        dissSt = di * di * 0.75f * (0.6f * fastSin (dissA) + 0.4f * fastSin (dissB + 0.3f));
        dissSt += di * 0.12f * (rndBi (E.noteCounter * 13u + 5u));
    }

    const double base = pitchCur + 12.0 * std::lround (S[p_octave]) + (double) (E.bendSm * S[p_bend_range]) + E.benchTune
                        + snapSt + E.gPitchSt;
    const double pCore = base + (E.coreToo ? (double) flSt : 0.0) - 12.0 * std::lround (S[p_core_oct]);
    const double pUp   = base + flSt + dissSt;
    auto hz = [] (double p) { return 440.0 * std::pow (2.0, (p - 69.0) / 12.0); };
    const double fCore = hz (pCore);
    const double fUp   = hz (pUp);
    dtg[D_CORE] = fCore / fsOS;
    coreHz = fCore;

    //  AUX roles
    const int role[3] = { (int) std::lround (S[p_aux1_role]), (int) std::lround (S[p_aux2_role]), (int) std::lround (S[p_aux3_role]) };
    const float xl[3] = { E.gXl[0], E.gXl[1], E.gXl[2] };
    float syncLift = 0.f;
    for (int i = 0; i < 3; ++i) if (role[i] == 3) syncLift = xl[i] * 36.f;

    const float men = E.gMen;
    dtg[D_A] = hz (pUp + std::lround (S[p_a_pitch]) + syncLift) / fsOS;
    const double beat = men * (0.35 + 2.4 * men);              // Hz: slow beating that does not speed up with the note
    dtg[D_B] = (hz (pUp + std::lround (S[p_b_pitch]) + S[p_b_fine] * 0.01) + beat) / fsOS;
    dtg[D_X1] = hz (pUp + std::lround (S[p_aux1_int])) / fsOS;
    dtg[D_X2] = hz (pUp + std::lround (S[p_aux2_int])) / fsOS;
    dtg[D_X3] = hz (pUp + std::lround (S[p_aux3_int])) / fsOS;
    dtg[D_T1] = hz (pUp + 1.0) / fsOS;                         // the minor second
    dtg[D_T2] = hz (pUp + 6.0) / fsOS;                         // the tritone
    tg[C_T1] = clampf (men * 2.f, 0.f, 1.f) * 0.42f * (men > 0.02f ? 1.f : men * 50.f);
    tg[C_T2] = clampf (men * 2.f - 1.f, 0.f, 1.f) * 0.42f;

    // ---------------- unison layout
    {
        const int n = (int) clampf (std::lround (S[p_uni_voices]) + 0.f, 1.f, 7.f);
        nUni = n;
        const float cents = S[p_uni_detune] * S[p_uni_detune] * 55.f + (n > 1 ? 2.f * S[p_uni_detune] : 0.f);
        const float wid = S[p_width];
        static const float IRR[7] = { 1.f, 0.93f, 1.06f, 0.97f, 1.04f, 0.91f, 1.08f };
        for (int i = 0; i < n; ++i) {
            //  index 0 is the centre copy; the rest go out in pairs
            float pos = 0.f;
            if (n > 1) {
                if (n % 2 == 1) { const int k = (i + 1) / 2; pos = (i == 0) ? 0.f : ((i % 2) ? 1.f : -1.f) * (float) k / (float) (n / 2); }
                else            { const int k = i / 2 + 1;   pos = ((i % 2) ? 1.f : -1.f) * ((float) k - 0.5f) / ((float) n * 0.5f - 0.5f); }
            }
            uniRatio[i] = std::pow (2.f, pos * cents * IRR[i] / 1200.f);
            const float pan = clampf (pos * wid, -1.f, 1.f);
            uniL[i] = std::sqrt (0.5f * (1.f - pan));
            uniR[i] = std::sqrt (0.5f * (1.f + pan));
        }
        uniNorm = 1.41421356f / std::sqrt ((float) n);
        const bool wantStereo = (n > 1 && wid > 0.001f);
        if (wantStereo && ! stereo) ch[1].copyFrom (ch[0]);
        stereo = wantStereo;
    }

    // ---------------- oscillator shapes and levels
    tg[C_ASH] = E.gASh; tg[C_BSH] = E.gBSh;
    tg[C_ALV] = S[p_a_level]; tg[C_BLV] = S[p_b_level];
    tg[C_X1] = xl[0]; tg[C_X2] = xl[1]; tg[C_X3] = xl[2];

    // ---------------- TREMOR: a heartbeat that accelerates into a shudder
    const float tr = E.eff[PN_TREMOR];
    float tremG = 1.f, tremOct = 0.f;
    if (tr > 0.f) {
        const float rate = std::min (1.15f * std::pow (2.f, tHeld * (0.5f + 3.6f * tr)), 30.f + 70.f * tr);
        tremPh += (double) rate * dt;
        tremPh -= std::floor (tremPh);
        const float ph = (float) tremPh;
        const float a1 = (ph - 0.10f) / 0.055f, a2 = (ph - 0.34f) / 0.07f;
        const float beatW = std::exp (-a1 * a1) + 0.7f * std::exp (-a2 * a2);
        const float sinW = 0.5f - 0.5f * std::cos (TAU * ph);
        const float mixW = clampf ((rate - 5.f) / 9.f, 0.f, 1.f);
        const float w = lerpf (beatW, sinW, mixW);
        const float depth = std::min (0.97f, tr * 1.15f);
        //  slow: silence with beats in it; fast: a shudder cut into the sound
        tremG = lerpf (1.f - depth * (1.f - beatW), 1.f - depth * w, mixW);
        tremOct = -0.7f * tr * (1.f - w);
        E.live[PN_TREMOR] = std::max (E.live[PN_TREMOR], 1.f - tremG);
    }

    // ---------------- CHOKE: a supply that is drained by loudness, cuts out when it is empty, and comes back with a jolt
    //  The louder the sound, the faster it drains: quiet notes only sag, loud ones gasp several times a second.
    const float ck = E.eff[PN_CHOKE];
    if (ck > 0.f) {
        chokeLvl += (upPeak - chokeLvl) * (upPeak > chokeLvl ? 0.5f : 0.05f);
        if (chokeOn) {
            chokeV -= dt * ck * ck * 28.f * std::min (chokeLvl, 1.2f);
            if (chokeV <= 0.f) { chokeV = 0.f; chokeOn = false; }
        } else {
            chokeV += dt / (0.02f + 0.05f * ck);
            if (chokeV >= 1.f) { chokeV = 1.f; chokeOn = true; }
        }
        const float want = chokeOn ? (1.f - 0.5f * ck) + 0.5f * ck * std::sqrt (chokeV) : 0.f;
        chokeG += (want - chokeG) * (want < chokeG ? 0.45f : 0.25f);
        E.live[PN_CHOKE] = std::max (E.live[PN_CHOKE], 1.f - chokeG);
    } else { chokeV = 1.f; chokeG = 1.f; chokeOn = true; }
    upPeak *= 0.6f;

    // ---------------- filter
    const float fenvOct = fLvl * S[p_fenv_amt] * 7.f;
    float oct = E.gCutOct + fenvOct + S[p_keyfollow] * (float) (pUp - 48.0) / 12.f + velS * (vel - 0.7f) * 2.5f + flOct + tremOct;
    float fc = S[p_cutoff] * std::pow (2.f, oct);
    fc = clampf (fc, 16.f, 19500.f);
    const int ftype = (int) std::lround (S[p_filt_type]);
    tg[C_G] = std::tan (PIf * std::min (fc, 0.45f * fsOS) / fsOS);
    tg[C_RES] = ftype == 3 ? (std::pow (9.f, E.gRes) - 1.f) / 8.f : E.gRes;
    tg[C_COMB] = clampf (fsOS / clampf (fc, 24.f, 9000.f), 2.f, (float) (FBN - 4));
    tg[C_F2] = tg[C_G]; tg[C_F3] = tg[C_G];
    if (ftype == 3) {
        float f1, f2, f3;
        const float pos = std::log (fc / 30.f) / std::log (18000.f / 30.f);
        vowelAt (pos, 1.f, f1, f2, f3);
        tg[C_G]  = std::tan (PIf * f1 / fsOS);
        tg[C_F2] = std::tan (PIf * f2 / fsOS);
        tg[C_F3] = std::tan (PIf * f3 / fsOS);
    }
    E.meter.cutoffHz = fc;

    // ---------------- drive
    //  The kinds have nothing in common to glide along, so the drive steps back for some milliseconds, changes, and returns
    const int   kindTo = (int) std::lround (S[p_drive_kind]);
    if (fresh) { kindNow = kindTo; kindFade = 1.f; }
    else if (kindNow != kindTo)
    {
        if (kindFade <= 0.f || (cur[C_WET1] <= 0.f && cur[C_WET2] <= 0.f)) { kindNow = kindTo; kindFade = 0.f; for (auto& c : ch) { c.pre.turned (kindNow); c.post.turned (kindNow); } }
        else kindFade = std::max (0.f, kindFade - dt / 0.003f);
    }
    else if (kindFade < 1.f) kindFade = std::min (1.f, kindFade + dt / 0.004f);
    const int   kind = kindNow;
    const int   pos  = (int) std::lround (S[p_drive_pos]);
    const float d    = E.gDirt;
    const float d1 = (pos == 0) ? d : (pos == 2 ? d * 0.65f : 0.f);
    const float d2 = (pos == 1) ? d : (pos == 2 ? d * 0.75f : 0.f);
    const float fbv = E.gFb;
    const float fbA = fbv * fbv * 3.2f;          // loop gain: a comb below about 55 %, a ring near it, a howl above
    const float dl = clampf ((float) (fsOS / (fUp * std::pow (2.0, (double) E.gFbTone * 4.0))), 2.f, (float) (FBN - 4));
    tg[C_G1] = driveGain (kind, d1); tg[C_WET1] = kindFade * ((pos == 1) ? 0.f : clampf (d1 * (kind >= 3 ? 4.f : 10.f), 0.f, 1.f));
    tg[C_MK1] = E.makeup (kind, d1, fbv); tg[C_FB1] = fbA; tg[C_DL1] = dl;
    tg[C_G2] = driveGain (kind, d2); tg[C_WET2] = kindFade * ((pos == 0) ? 0.f : clampf (d2 * (kind >= 3 ? 4.f : 10.f), 0.f, 1.f));
    tg[C_MK2] = E.makeup (kind, d2, fbv); tg[C_FB2] = fbA; tg[C_DL2] = dl;

    // ---------------- BITE, MENACE's dark formant, CRACK
    const float bite = E.gBite;
    tg[C_BITEPRE] = bite * 1.9f;
    tg[C_BITEPOST] = bite * 1.7f;
    tg[C_DARK] = men * 1.5f;
    tg[C_CRACK] = hitV * S[p_crack] * 1.2f * std::exp (-t / 0.006f) * (t < 0.08f ? 1.f : 0.f);

    // ---------------- PANIC THROAT: a vowel that clenches as the note dies
    const float pt = E.eff[PN_THROAT];
    tg[C_PTMIX] = pt;
    if (pt > 0.f) {
        ptEnv += (ampLvl - ptEnv) * (ampLvl > ptEnv ? 0.5f : 0.02f);
        const float open = clampf (ptEnv * (gate ? 1.f : 0.6f), 0.f, 1.f);
        float f1, f2, f3;
        vowelAt (0.02f + 0.52f * open, 1.f - 0.25f * pt * (1.f - open), f1, f2, f3);
        tg[C_PTG1] = std::tan (PIf * f1 / fsOS);
        tg[C_PTG2] = std::tan (PIf * f2 / fsOS);
        E.live[PN_THROAT] = std::max (E.live[PN_THROAT], pt * (1.f - open));
    } else { tg[C_PTG1] = 0.01f; tg[C_PTG2] = 0.03f; }

    // ---------------- levels
    const float velG = 1.f - velS * 0.7f * (1.f - vel);
    //  the push: a few dB over the first 20-30 ms - long enough to be a punch, not a tick
    const float push = hitV * 1.0f * std::exp (-t / 0.022f);
    const float pushCore = hitV * 0.35f * std::exp (-t / 0.03f);
    float up = ampLvl * velG * (1.f + push) * fade * tremG * chokeG * E.gUpLvl * 1.25f;
    const float w = S[p_weight];
    float cr = ampLvl * velG * (1.f + pushCore) * fade * 0.60f * std::pow (w, 1.3f);
    if (E.coreToo) cr *= tremG * chokeG;
    tg[C_AMPUP] = up;
    tg[C_AMPCORE] = cr;
    const float hh = clampf ((w - 0.5f) * 2.f, 0.f, 1.f);
    tg[C_COREH2] = 0.30f * hh;
    tg[C_COREH3] = 0.22f * hh;
    tg[C_CORESH] = S[p_core_shape];

    E.live[PN_FLINCH] = std::max (E.live[PN_FLINCH], fl * std::exp (-t / 0.06f));
    E.live[PN_DISS] = std::max (E.live[PN_DISS], std::fabs (dissSt) * 2.f);

    // ---------------- hand the targets to the interpolators
    const float k = 1.f / (float) E.TOS;
    if (fresh) {
        for (int i = 0; i < NC; ++i) { cur[i] = tg[i]; inc[i] = 0.f; }
        for (int i = 0; i < ND; ++i) { dcur[i] = dtg[i]; dinc[i] = 0.0; }
        cur[C_AMPUP] = 0.f; cur[C_AMPCORE] = 0.f;
        inc[C_AMPUP] = tg[C_AMPUP] * k; inc[C_AMPCORE] = tg[C_AMPCORE] * k;
        fresh = false;
    } else {
        for (int i = 0; i < NC; ++i) inc[i] = (tg[i] - cur[i]) * k;
        for (int i = 0; i < ND; ++i) dinc[i] = (dtg[i] - dcur[i]) * (double) k;
    }
}

// --------------------------------------------------------------- voice: the samples
static inline float auxWave (Voice& v, int i, int type, double ph, float d, bool bl)
{
    switch (type) {
        default:
        case 0: return fastSin ((float) ph);
        case 1: return sawBL ((float) ph, d, bl);
        case 2: return sawBL ((float) ph, d, bl) - sawBL (frac1 ((float) ph + 0.5f), d, bl);
        case 3: return v.nzHold[i];
        case 4: {
            static const float R[3] = { 1.4832f, 1.9324f, 2.5461f };
            float s = sawBL ((float) ph, d, bl) - sawBL (frac1 ((float) ph + 0.5f), d, bl);
            for (int k = 0; k < 3; ++k) {
                double& p = v.phXm[i][k];
                p += (double) d * R[k]; if (p >= 1.0) p -= 1.0;
                s += sawBL ((float) p, d * R[k], bl) - sawBL (frac1 ((float) p + 0.5f), d * R[k], bl);
            }
            return s * 0.42f;
        }
    }
}

void Voice::render (EngineImpl& E, int n, float* core, float* upL, float* upR)
{
    const float* S = E.sm;
    const bool  bl    = (E.benchFlags & Engine::B_NO_BLEP) == 0;
    const int   aType = (int) std::lround (S[p_a_wave]);
    const int   bType = (int) std::lround (S[p_b_wave]);
    const int   xType[3] = { (int) std::lround (S[p_aux1_wave]), (int) std::lround (S[p_aux2_wave]), (int) std::lround (S[p_aux3_wave]) };
    const int   xRole[3] = { (int) std::lround (S[p_aux1_role]), (int) std::lround (S[p_aux2_role]), (int) std::lround (S[p_aux3_role]) };
    const int   ftype = (int) std::lround (S[p_filt_type]);
    const int   kind  = kindNow;
    const int   dpos  = (int) std::lround (S[p_drive_pos]);
    const float dirt  = E.gDirt;
    const float fUpHz = (float) (dcur[D_A] * E.fsOS);
    (void) fUpHz;
    const float d1 = (dpos == 0) ? dirt : (dpos == 2 ? dirt * 0.65f : 0.f);
    const float d2 = (dpos == 1) ? dirt : (dpos == 2 ? dirt * 0.75f : 0.f);
    const bool  usePre = dpos != 1, usePost = dpos != 0;
    int syncSrc = -1;
    for (int i = 0; i < 3; ++i) if (xRole[i] == 3) syncSrc = i;
    const bool  hasA = true, hasB = (S[p_b_level] > 0.0005f || cur[C_BLV] > 0.0005f);
    const bool  fast = E.fastAny;
    const float* lf0 = E.lfoBuf[0].data(); const float* lf1 = E.lfoBuf[1].data();
    const int   ft0 = E.fastTarget[0], ft1 = E.fastTarget[1];
    const int   beat = (int) std::lround (S[p_b_beat]);
    const bool  beatB = beat > 0 && hasB;
    //  the click of B on the beat: SHAPE takes it from a sharp tick to a round thump
    const float bk = clampf (E.gBSh, 0.f, 1.f);
    const float kBeatHp = 1.f - std::exp (-TAU * 800.f * std::pow (30.f / 800.f, bk) / (float) E.fsOS);
    const float kBeatLp = 1.f - std::exp (-TAU * 14000.f * std::pow (400.f / 14000.f, bk) / (float) E.fsOS);
    float fm[T_COUNT];
    for (int i = 0; i < T_COUNT; ++i) fm[i] = 0.f;
    double pitchMul = 1.0;
    const bool  menOn = (cur[C_T1] > 0.f || inc[C_T1] != 0.f || cur[C_T2] > 0.f || inc[C_T2] != 0.f);
    const bool  darkOn = (cur[C_DARK] > 0.f || inc[C_DARK] != 0.f);
    const bool  biteOn = (cur[C_BITEPRE] > 0.f || inc[C_BITEPRE] != 0.f) || (fast && (ft0 == T_BITE || ft1 == T_BITE));
    const bool  ptOn = (E.eff[PN_THROAT] > 0.f) || cur[C_PTMIX] > 0.f;
    const bool  crackOn = (cur[C_CRACK] > 1e-5f || inc[C_CRACK] != 0.f);
    const DriveConst& dc = E.dc;
    const int nch = stereo ? 2 : 1;
    (void) hasA;

    //  the dark formant sits low and sways
    const float darkF = 430.f - 170.f * E.gMen + 40.f * fastSin (E.menPh);
    const float darkG = std::tan (PIf * darkF / (float) E.fsOS);
    const float bellG = std::tan (PIf * 2900.f / (float) E.fsOS);
    float peak = upPeak;

    DrvP p1, p2;
    p1.kind = p2.kind = kind;
    //  CRUSH: the sample-and-hold clock is a whole number of ticks per cycle of oscillator A, so what it adds stays in tune
    const float crR1 = crushRatio (d1), crR2 = crushRatio (d2);
    p1.crN = 2.f + 30.f * (1.f - d1) * (1.f - d1);
    p2.crN = 2.f + 30.f * (1.f - d2) * (1.f - d2);
    p1.crWrap = p2.crWrap = false; p1.crT = p2.crT = 0.f;

    for (int s = 0; s < n; ++s) {
        for (int i = 0; i < NC; ++i) cur[i] += inc[i];
        for (int i = 0; i < ND; ++i) dcur[i] += dinc[i];
        if (fast) {     //  the LFOs at audio rate: this sample's push on each target
            fm[ft0] = 0.f; fm[ft1] = 0.f;
            fm[ft0] += lf0[s]; fm[ft1] += lf1[s];
            fm[T_OFF] = 0.f;
            //  linear, and through zero: an exponential bend at audio rate would pull the average pitch sharp
            pitchMul = 1.0 + (double) fm[T_PITCH] * (0.6931471805599453 / 12.0);
        }

        // ---------------- the core: one clean oscillator, nothing else ever touches it
        phCore += dcur[D_CORE]; if (phCore >= 1.0) phCore -= 1.0;
        float cs;
        {
            const float ph = (float) phCore;
            const float sn = fastSin (ph);
            const float sh = cur[C_CORESH];
            float b = sn;
            if (sh > 0.001f) {
                const float tri = (ph < 0.25f ? 4.f * ph : (ph < 0.75f ? 2.f - 4.f * ph : 4.f * ph - 4.f)) * E.coreTriNorm;
                if (sh <= 0.5f) b = lerpf (sn, tri, sh * 2.f);
                else            b = lerpf (tri, fastTanh (3.2f * sn) * E.coreSqNorm, sh * 2.f - 1.f);
            }
            cs = b + cur[C_COREH2] * (2.f * b * b - 1.f) + cur[C_COREH3] * (3.f * b - 4.f * b * b * b) * 0.6f;
        }
        core[s] += cs * cur[C_AMPCORE];

        // ---------------- auxiliaries
        float pm = 0.f, ring = 1.f, xmix = 0.f;
        bool  syncWrap = false; float syncT = 0.f; bool syncSoon = false; float syncTau = 0.f;
        (void) syncWrap; (void) syncT; (void) syncSoon; (void) syncTau;
        for (int i = 0; i < 3; ++i) {
            float lv = cur[C_X1 + i];
            if (fast) lv = clampf (lv + fm[T_X1 + i] * 0.8f, 0.f, 1.f);
            if (lv <= 0.f && xRole[i] != 3) continue;
            const double dx = dcur[D_X1 + i];
            phX[i] += dx;
            if (xType[i] == 3) {            // noise: a new value 32 times per cycle of its pitch
                phXm[i][0] += dx * 32.0;
                if (phXm[i][0] >= 1.0) { phXm[i][0] -= std::floor (phXm[i][0]); rng = rng * 1664525u + 1013904223u; nzHold[i] = (float) (int32_t) rng * (1.f / 2147483648.f); }
            }
            if (phX[i] >= 1.0) phX[i] -= 1.0;
            if (xRole[i] == 3) continue;    // SYNC: only its clock is used (the copies of A keep their own, below)
            const float o = auxWave (*this, i, xType[i], phX[i], (float) dx, bl);
            if (xRole[i] == 0)      xmix += o * lv;
            else if (xRole[i] == 1) pm += o * lv * lv * 1.5f;
            else                    ring *= (1.f - lv) + lv * o * 1.4f;
        }
        const float dpm = pm - pmPrev;
        pmPrev = pm;

        // ---------------- A and B, in unison
        float sumL = 0.f, sumR = 0.f;
        float ash = clampf (cur[C_ASH], 0.f, 1.f), bsh = clampf (cur[C_BSH], 0.f, 1.f);
        if (fast) { ash = clampf (ash + fm[T_ASH] * 0.8f, 0.f, 1.f); bsh = clampf (bsh + fm[T_BSH] * 0.8f, 0.f, 1.f); }
        const float alv = cur[C_ALV], blv = cur[C_BLV];
        for (int i = 0; i < nUni; ++i) {
            const float r = uniRatio[i];
            double ia = dcur[D_A] * r;
            if (fast) { ia *= pitchMul; if (phA[i] + ia < 0.0) phA[i] += 1.0; }
            float a;
            if (syncSrc >= 0) {
                const double im = dcur[D_X1 + syncSrc] * r;
                phM[i] += im;
                if (phM[i] >= 1.0) {
                    phM[i] -= 1.0;
                    const float tt = clampf ((float) (phM[i] / im), 0.f, 1.f);       // time since the restart, in samples
                    phA[i] = tt * ia;
                    const float th = frac1 ((float) phA[i] + pm);
                    a = oscWave (aType, th, (float) ia + dpm, ash, bl);
                    if (bl) a += syncH[i] * blepPost (tt);
                } else {
                    phA[i] += ia; if (phA[i] >= 1.0) phA[i] -= 1.0;
                    const float th = frac1 ((float) phA[i] + pm);
                    a = oscWave (aType, th, (float) ia + dpm, ash, bl);
                    if (phM[i] + im >= 1.0) {                                         // it restarts before the next sample
                        const float tau = clampf ((float) ((1.0 - phM[i]) / im), 0.f, 1.f);
                        const float before = oscWave (aType, frac1 ((float) (phA[i] + ia * tau) + pm), (float) ia, ash, false);
                        const float after  = oscWave (aType, frac1 (pm), (float) ia, ash, false);
                        syncH[i] = after - before;
                        if (bl) a += syncH[i] * blepPre (tau);
                    }
                }
            } else {
                phA[i] += ia; if (phA[i] >= 1.0) phA[i] -= 1.0;
                const float th = (pm != 0.f) ? frac1 ((float) phA[i] + pm) : (float) phA[i];
                a = oscWave (aType, th, (float) ia + dpm, ash, bl);
            }
            float o = a * alv;
            if (hasB && ! beatB) {
                double ib = dcur[D_B] * r;
                if (fast) { ib *= pitchMul; if (phB[i] + ib < 0.0) phB[i] += 1.0; }
                phB[i] += ib; if (phB[i] >= 1.0) phB[i] -= 1.0;
                const float th = (pm != 0.f) ? frac1 ((float) phB[i] + pm) : (float) phB[i];
                o += oscWave (bType, th, (float) ib + dpm, bsh, bl) * blv;
            }
            sumL += o * uniL[i];
            sumR += o * uniR[i];
        }
        if (kind == 4) {
            const double ia0 = dcur[D_A] * uniRatio[0];
            const double q1 = phA[0] * crR1 + 0.5, q2 = phA[0] * crR2 + 0.5;
            const float c1 = (float) (q1 - std::floor (q1)), c2 = (float) (q2 - std::floor (q2));
            p1.crWrap = c1 < crPrev[0]; p1.crT = clampf (c1 / (float) (ia0 * crR1), 0.f, 1.f);
            p2.crWrap = c2 < crPrev[1]; p2.crT = clampf (c2 / (float) (ia0 * crR2), 0.f, 1.f);
            crPrev[0] = c1; crPrev[1] = c2;
        }
        float xin[2];
        xin[0] = sumL * uniNorm * ring;
        xin[1] = sumR * uniNorm * ring;
        if (beatB) {
            //  B locked to the bar: its phase IS the song position, so the edge falls on the grid whenever the key went
            //  down.  Bend or an LFO on pitch lets it run free and faster; back at rest it is drawn onto the grid again.
            double target = E.segCycle0 + (double) s * E.beatStep;
            target -= std::floor (target);
            float modSt = E.beatModSt + fm[T_PITCH];
            if (std::fabs (modSt) < 0.002f) modSt = 0.f;        // the wheel at rest
            double step = E.beatStep;
            if (modSt == 0.f && beatLocked) beatPh = target;
            else {
                step = E.beatStep * std::exp2 ((double) modSt / 12.0);
                beatPh += step; beatPh -= std::floor (beatPh);
                if (modSt == 0.f) {
                    double e = target - beatPh; e -= std::floor (e + 0.5);
                    beatPh += e * 0.004; beatPh -= std::floor (beatPh);
                    if (std::fabs (e) < 1e-5) beatLocked = true;
                } else beatLocked = false;
            }
            const float th = (float) beatPh, dth = (float) std::min (step, 0.45);
            float w = sawBL (th, dth, bl);
            if (bType == 1 || bType == 3) w -= sawBL (frac1 (th + 0.5f), dth, bl);      // two clicks a cycle, up and down
            else if (bType == 2) w = -w;
            //  only the edge goes on: a high-pass where it enters, so the slow ramp between clicks never reaches the
            //  drive as a bias, and a low-pass to round it
            beatHp += kBeatHp * (w - beatHp);
            beatLp += kBeatLp * ((w - beatHp) - beatLp);
            const float click = beatLp * 1.5f * blv;
            xin[0] += click; xin[1] += click;
        }

        //  MENACE: a minor second, then a tritone, ground in under the note
        if (menOn) {
            phT[0] += dcur[D_T1]; if (phT[0] >= 1.0) phT[0] -= 1.0;
            phT[1] += dcur[D_T2]; if (phT[1] >= 1.0) phT[1] -= 1.0;
            const float tn = sawBL ((float) phT[0], (float) dcur[D_T1], bl) * cur[C_T1] + sawBL ((float) phT[1], (float) dcur[D_T2], bl) * cur[C_T2];
            xin[0] += tn; xin[1] += tn;
        }
        xin[0] = (xin[0] + xmix) * 0.45f;
        xin[1] = (xin[1] + xmix) * 0.45f;

        //  the crack: the same few milliseconds of noise on every note
        float crk = 0.f;
        if (crackOn) {
            crackRng = crackRng * 1664525u + 1013904223u;
            const float nz = (float) (int32_t) crackRng * (1.f / 2147483648.f);
            crackLp += 0.30f * (nz - crackLp);          // ~ 12 kHz at 192 k
            crackLp2 += 0.035f * (crackLp - crackLp2);  // ~ 1.1 kHz
            crk = (crackLp - crackLp2) * cur[C_CRACK];
        }

        p1.gain = cur[C_G1]; p1.wet = cur[C_WET1]; p1.makeup = cur[C_MK1]; p1.fb = cur[C_FB1]; p1.delay = cur[C_DL1];
        p2.gain = cur[C_G2]; p2.wet = cur[C_WET2]; p2.makeup = cur[C_MK2]; p2.fb = cur[C_FB2]; p2.delay = cur[C_DL2];
        float g = cur[C_G], res = clampf (cur[C_RES], 0.f, 1.f);
        float f2E = cur[C_F2], f3E = cur[C_F3], combD = cur[C_COMB], bitePre = cur[C_BITEPRE], bitePost = cur[C_BITEPOST], ampUp = cur[C_AMPUP];
        if (fast) {
            if (fm[T_CUT] != 0.f) {
                const float cm = std::exp2 (fm[T_CUT] * 4.f);
                g = std::min (g * cm, 6.f); f2E = std::min (f2E * cm, 6.f); f3E = std::min (f3E * cm, 6.f);
                combD = clampf (combD / cm, 2.f, (float) (FBN - 4));
            }
            res = clampf (res + fm[T_RES] * 0.7f, 0.f, 1.f);
            if (fm[T_DIRT] != 0.f) { const float dm = std::exp2 (fm[T_DIRT] * 4.f); p1.gain *= dm; p2.gain *= dm; }
            if (fm[T_FB] != 0.f) { const float vv = clampf (std::sqrt (std::max (0.f, p1.fb) / 3.2f) + fm[T_FB] * 0.8f, 0.f, 1.f); p1.fb = p2.fb = vv * vv * 3.2f; }
            if (fm[T_FBTONE] != 0.f) { const float k = std::exp2 (-fm[T_FBTONE] * 2.8f); p1.delay = clampf (p1.delay * k, 2.f, (float) (FBN - 4)); p2.delay = clampf (p2.delay * k, 2.f, (float) (FBN - 4)); }
            if (fm[T_BITE] != 0.f) { const float vv = clampf (bitePre / 1.9f + fm[T_BITE] * 0.8f, 0.f, 1.f); bitePre = vv * 1.9f; bitePost = vv * 1.7f; }
            ampUp *= clampf (1.f + fm[T_UPLVL], 0.f, 2.f);
        }

        float out[2];
        for (int c = 0; c < nch; ++c) {
            ChanState& st = ch[c];
            float x = xin[c];

            //  BITE, first half: lift the highs before the drive so it has more to chew
            if (biteOn) {
                st.biteLp += E.kBite * (x - st.biteLp);
                x += bitePre * (x - st.biteLp);
            }
            if (usePre) x = driveSample (st.pre, x, p1, dc);

            switch (ftype) {
                default:
                case 0: {   // LADDER: four poles, one saturating summing point; the input is lifted with the resonance so the body stays
                    const float G = g / (1.f + g), G2 = G * G, om = 1.f - G;
                    const float Ssum = (G2 * G * st.lad[0] + G2 * st.lad[1] + G * st.lad[2] + st.lad[3]) * om;
                    const float k = res * 4.25f;
                    float u = (x * (1.f + 0.68f * k) - k * Ssum) / (1.f + k * G2 * G2);
                    u = fastTanh (u * 0.7f) * 1.4286f;
                    for (int j = 0; j < 4; ++j) { const float vv = (u - st.lad[j]) * G; const float y = vv + st.lad[j]; st.lad[j] = y + vv; u = y; }
                    x = u;
                    break;
                }
                case 1: {   // SCREAM: two poles driven into their own resonance; the band-pass state saturates, so the scream is a note
                    const float R = 1.f - res * 1.035f;
                    const float xi = x * (1.f + 2.4f * res);
                    const float hp = (xi - (2.f * R + g) * st.scr.s1 - st.scr.s2) / (1.f + 2.f * R * g + g * g);
                    const float bp = g * hp + st.scr.s1;
                    const float lp = g * bp + st.scr.s2;
                    st.scr.s1 = fastTanh ((bp + g * hp) * 0.45f) * 2.2222f;
                    st.scr.s2 = lp + g * bp;
                    x = (lp + bp * res * 0.55f) / (1.f + 1.3f * res);
                    break;
                }
                case 2: {   // COMB: a tuned, damped line with a limiter in the loop - struck metal
                    float rd = (float) st.combW - combD;
                    if (rd < 0.f) rd += (float) FBN;
                    const int i0 = (int) rd; const float fr = rd - (float) i0;
                    const float a = st.comb[i0 & FBMSK], b = st.comb[(i0 + 1) & FBMSK];
                    st.combDamp += 0.55f * ((a + fr * (b - a)) - st.combDamp);
                    const float y = x + res * 0.985f * fastTanh (st.combDamp);
                    st.comb[st.combW] = y; st.combW = (st.combW + 1) & FBMSK;
                    x = y * (1.f - 0.55f * res);
                    break;
                }
                case 3: {   // THROAT: three formants along a vowel path, with the low body kept under them
                    const float R = 0.5f / (2.5f + 20.f * res);
                    const float gg[3] = { g, f2E, f3E };
                    static const float lv[3] = { 1.f, 0.7f, 0.45f };
                    float acc = 0.f;
                    for (int j = 0; j < 3; ++j) {
                        const float gj = gg[j];
                        const float hp = (x - (2.f * R + gj) * st.frm[j].s1 - st.frm[j].s2) / (1.f + 2.f * R * gj + gj * gj);
                        const float bp = gj * hp + st.frm[j].s1;
                        const float lp = gj * bp + st.frm[j].s2;
                        st.frm[j].s1 = bp + gj * hp; st.frm[j].s2 = lp + gj * bp;
                        acc += bp * lv[j] * (2.f * R) * (2.0f + 3.f * res);
                    }
                    //  everything under the first formant passes as it is: a throat does not thin the low mids
                    st.frmBody += g / (1.f + g) * (x - st.frmBody);
                    x = acc + 0.85f * st.frmBody;
                    break;
                }
            }

            if (usePost) x = driveSample (st.post, x, p2, dc);
            x += crk;

            //  BITE, second half: a wide bell near 3 kHz
            if (biteOn) {
                const float R = 0.55f;
                const float hp = (x - (2.f * R + bellG) * st.bell.s1 - st.bell.s2) / (1.f + 2.f * R * bellG + bellG * bellG);
                const float bp = bellG * hp + st.bell.s1;
                const float lp = bellG * bp + st.bell.s2;
                st.bell.s1 = bp + bellG * hp; st.bell.s2 = lp + bellG * bp;
                x = (x + bitePost * bp * 1.1f) * (1.f / (1.f + 0.12f * bitePost));
            }
            //  MENACE's dark formant
            if (darkOn) {
                const float R = 0.28f;
                const float hp = (x - (2.f * R + darkG) * st.dark.s1 - st.dark.s2) / (1.f + 2.f * R * darkG + darkG * darkG);
                const float bp = darkG * hp + st.dark.s1;
                const float lp = darkG * bp + st.dark.s2;
                st.dark.s1 = bp + darkG * hp; st.dark.s2 = lp + darkG * bp;
                x = (x + cur[C_DARK] * bp * 0.56f - 0.25f * cur[C_DARK] * hp * 0.5f);
            }
            //  PANIC THROAT
            if (ptOn) {
                const float R = 0.07f;
                float acc = 0.f;
                const float gg[2] = { cur[C_PTG1], cur[C_PTG2] };
                for (int j = 0; j < 2; ++j) {
                    const float gj = gg[j];
                    const float hp = (x - (2.f * R + gj) * st.pth[j].s1 - st.pth[j].s2) / (1.f + 2.f * R * gj + gj * gj);
                    const float bp = gj * hp + st.pth[j].s1;
                    const float lp = gj * bp + st.pth[j].s2;
                    st.pth[j].s1 = bp + gj * hp; st.pth[j].s2 = lp + gj * bp;
                    acc += bp * (j == 0 ? 0.55f : 0.42f);
                }
                x += cur[C_PTMIX] * (acc - x * 0.85f);
            }
            out[c] = x;
        }
        if (nch == 1) out[1] = out[0];
        const float ax = std::fabs (out[0]);
        if (ax > peak) peak = ax;
        upL[s] += out[0] * ampUp;
        upR[s] += out[1] * ampUp;
    }
    upPeak = peak;
}

// =============================================================== engine: control rate
void EngineImpl::controlTick (float dt)
{
    // ---------------- smooth what the player moves
    const float ks = smFresh ? 1.f : (1.f - std::exp (-dt / 0.010f));
    for (int i = 0; i < NUM_PARAMS; ++i) {
        if (isStepped (SPECS[i].kind) || smFresh) sm[i] = val[i];
        else {
            sm[i] += (val[i] - sm[i]) * ks;
            if (std::fabs (val[i] - sm[i]) < 1e-6f * (std::fabs (val[i]) + 1e-3f)) sm[i] = val[i];
        }
    }
    smFresh = false;
    bendSm += (bend - bendSm) * (1.f - std::exp (-dt / 0.004f));
    wheelSm += (wheelV - wheelSm) * (1.f - std::exp (-dt / 0.012f));
    if (std::fabs (wheelSm - wheelV) < 1e-6f) wheelSm = wheelV;
    coreToo = sm[p_core_too] >= 0.5f;

    // ---------------- the ATTACK ramp and the nine amounts
    const int wheelTo = (int) std::lround (sm[p_wheel]);
    const float want = std::max (sm[p_attack] >= 0.5f ? 1.f : 0.f, wheelTo == 4 ? wheelSm : 0.f);
    if (att < want) att = std::min (want, att + dt / std::max (sm[p_rise], 0.002f));
    else if (att > want) att = std::max (want, att - dt / std::max (sm[p_calm], 0.002f));
    const bool noPanic = (benchFlags & Engine::B_NO_PANIC) != 0;
    for (int i = 0; i < NUM_PANIC; ++i) {
        const float base = panicAmount (i, sm[PANIC_BASE[i]]), dep = panicAmount (i, sm[PANIC_DEPTH[i]]);
        float e = base + att * (dep - base);
        if (e < 1e-5f || noPanic) e = 0.f;
        eff[i] = clampf (e, 0.f, i == PN_TUNNEL ? 2.f : 1.f);
        live[i] *= 0.9f;
    }

    // ---------------- transport
    const double beatsPerSec = bpm / 60.0;
    ppq += beatsPerSec * dt;

    // ---------------- LFOs, the mod envelope, the wheel
    for (int i = 0; i < T_COUNT; ++i) mod[i] = 0.f;
    fastOn[0] = fastOn[1] = false;
    for (int l = 0; l < 2; ++l) {
        const int base = (l == 0) ? p_lfo1_rate : p_lfo2_rate;
        const int sync = (int) std::lround (sm[base + 1]);
        const int shape = (int) std::lround (sm[base + 2]);
        const int target = (int) std::lround (sm[base + 3]);
        const float amt = sm[base + 4];
        {
            //  audio rate: a fast RANGE with SYNC on FREE, or SYNC on a multiple of the note
            const int range = (int) std::lround (sm[base + 5]);
            const bool key = sync >= 15;
            fastOn[l] = key || (sync == 0 && range > 0);
            if (fastOn[l]) {
                double f;
                if (key) {
                    static const double KR[6] = { 0.5, 1.0, 2.0, 3.0, 5.0, 7.0 };
                    f = v[curV].coreHz * (std::lround (sm[p_core_oct]) ? 2.0 : 1.0) * KR[std::min (sync - 15, 5)];
                } else f = (double) lfoHz (range, sm[base]);
                fastIncT[l] = clampd (f, 0.01, 12000.0) / fsOS;
                fastTarget[l] = (target > T_OFF && target < T_COUNT) ? target : T_OFF;
                fastShape[l] = shape;
                fastAmt[l] = (target == T_PITCH) ? amt * std::fabs (amt) * 24.f : amt;
                continue;
            }
            fastTarget[l] = T_OFF; fastAmt[l] = 0.f; fastInc[l] = 0.0;
        }
        double ph;
        if (sync > 0 && sync < 15) {
            const double q = ppq / (double) SYNC_BEATS[sync];
            const double fl = std::floor (q);
            ph = q - fl;
            lfoRnd[l] = rndBi ((uint32_t) (long long) fl * 2246822519u + (uint32_t) l * 977u);
        } else {
            lfoPh[l] += (double) sm[base] * dt;
            if (lfoPh[l] >= 1.0) { lfoPh[l] -= std::floor (lfoPh[l]); lfoSeed[l] += 1; lfoRnd[l] = rndBi (lfoSeed[l] * 3266489917u + (uint32_t) l); }
            ph = lfoPh[l];
        }
        float o = 0.f;
        const float p = (float) ph;
        switch (shape) {
            default:
            case 0: o = std::sin (TAU * p); break;
            case 1: o = p < 0.5f ? 4.f * p - 1.f : 3.f - 4.f * p; break;
            case 2: o = 1.f - 2.f * p; break;
            case 3: o = 2.f * p - 1.f; break;
            case 4: o = p < 0.5f ? 1.f : -1.f; break;
            case 5: o = lfoRnd[l]; break;
        }
        addMod (target, o, amt);
    }
    {
        const Voice& cv = v[curV];
        addMod ((int) std::lround (sm[p_menv_target]), cv.active ? cv.fLvl : 0.f, sm[p_menv_amt]);
        meter.env = cv.active ? cv.ampLvl : 0.f;
        meter.filterEnv = cv.active ? cv.fLvl : 0.f;
        meter.note = cv.active ? cv.note : -1;
    }
    vibPh += dt * 5.6f; vibPh -= std::floor (vibPh);
    menPh += dt * 0.13f; menPh -= std::floor (menPh);
    float wCut = 0.f, wDirt = 0.f, wMen = 0.f, wVib = 0.f;
    switch (wheelTo) {
        case 0: wVib = wheelSm * 0.6f * std::sin (TAU * vibPh); break;
        case 1: wCut = wheelSm * 4.f; break;
        case 2: wDirt = wheelSm; break;
        case 3: wMen = wheelSm; break;
        default: break;
    }
    gDirt    = clampf (sm[p_dirt] + mod[T_DIRT] * 0.7f + wDirt * (1.f - sm[p_dirt]), 0.f, 1.f);
    gRes     = clampf (sm[p_res] + mod[T_RES] * 0.7f, 0.f, 1.f);
    gFb      = clampf (sm[p_drive_fb] + mod[T_FB] * 0.8f, 0.f, 1.f);
    gFbTone  = clampf (sm[p_fb_tone] + mod[T_FBTONE] * 0.7f, 0.f, 1.f);
    gASh     = clampf (sm[p_a_shape] + mod[T_ASH] * 0.8f, 0.f, 1.f);
    gBSh     = clampf (sm[p_b_shape] + mod[T_BSH] * 0.8f, 0.f, 1.f);
    gBite    = clampf (sm[p_bite] + mod[T_BITE] * 0.8f, 0.f, 1.f);
    gMen     = clampf (sm[p_menace] + mod[T_MENACE] + wMen * (1.f - sm[p_menace]), 0.f, 1.f);
    gUpLvl   = clampf (1.f + mod[T_UPLVL], 0.f, 2.f);
    gCutOct  = mod[T_CUT] * 4.f + wCut;
    gPitchSt = mod[T_PITCH] + wVib;
    fastAny = fastOn[0] || fastOn[1];
    beatModSt = bendSm * sm[p_bend_range] + gPitchSt;
    guardOn = std::lround (sm[p_b_beat]) > 0 && (benchFlags & Engine::B_NO_GUARD) == 0;
    gXl[0]   = clampf (sm[p_aux1_level] + mod[T_X1] * 0.8f, 0.f, 1.f);
    gXl[1]   = clampf (sm[p_aux2_level] + mod[T_X2] * 0.8f, 0.f, 1.f);
    gXl[2]   = clampf (sm[p_aux3_level] + mod[T_X3] * 0.8f, 0.f, 1.f);
    meter.drive = gDirt;
    meter.attack = att;

    // ---------------- voices
    for (int i = 0; i < 2; ++i) if (v[i].active) v[i].tick (*this, dt);
    const Voice& cv = v[curV];
    lastPitch = cv.pitchCur;

    // ---------------- the split follows the core: a notch on its pitch (snap, bend and all), a high-pass at 0.8 of it
    {
        const double fc = clampd (cv.coreHz, 16.0, 0.3 * sr);
        xoGt = std::tan (PI * fc / sr);
        xoHt = std::tan (PI * clampd (0.8 * fc, 14.0, 400.0) / sr);
        if (xoSnap) { xoG = xoGt; xoH = xoHt; xoSnap = false; }      // the first note out of silence finds the split already in place
    }

    // ---------------- DISSOCIATE's delay, TUNNEL, glue, levels
    {
        const float di = eff[PN_DISS];
        if (di > 0.f) {
            const float wob = 0.5f + 0.5f * fastSin (cv.dissB * 0.9f + 0.17f);
            dsTarget = di * (0.002f + 0.024f * wob) * (float) sr;
            dsActive = true;
        } else dsTarget = 0.f;
    }
    {
        const float tn = eff[PN_TUNNEL];
        if (tn > 0.f) {
            tunActive = true;
            tunSinceNote += dt;
            const bool held = cv.active && cv.gate;
            if (tunSinceNote < 0.03f) tunC = std::max (0.f, tunC - dt / 0.02f);            // a new note opens it
            else if (held) tunC = std::min (1.f, tunC + dt * (tn * tn * 1.25f + tn * 0.08f));
            const float c = tunC;
            const float fh = 20.f * std::pow (38.f, c), flp = 19000.f * std::pow (1.f / 22.f, c);
            tunGh = std::tan (PIf * fh / (float) sr);
            tunGl = std::tan (PIf * std::min (flp, 0.45f * (float) sr) / (float) sr);
            tunWid = 1.f - c;
            tunLvl = 1.f - c * c * c;
            tunMix = clampf (c * 25.f, 0.f, 1.f);
            live[PN_TUNNEL] = c;
        } else if (tunActive) {
            tunActive = false; tunC = 0.f;
            tunHp[0] = tunHp[1] = tunLp[0] = tunLp[1] = Svf();
        }
    }
    {
        const float gl = sm[p_glue];
        glueOn = gl > 0.0005f;
        glueThr = std::pow (10.f, (-5.f - 15.f * gl) / 20.f);
        glueMk = std::pow (10.f, (gl * 5.5f) / 20.f);
    }
    trimG = std::pow (10.f, sm[p_trim] / 20.f) * 0.62f;
    volG  = sm[p_volume] <= VOLUME_OFF ? 0.f : std::pow (10.f, sm[p_volume] / 20.f);
    live[PN_INTR] = std::max (live[PN_INTR], evType == EV_INTR ? altGain : 0.f);
    live[PN_SEIZ] = std::max (live[PN_SEIZ], evType == EV_SEIZ ? altGain : 0.f);
    live[PN_BLACK] = std::max (live[PN_BLACK], (evType == EV_DROP || evType == EV_TAPE) ? altGain : 0.f);

    // ---------------- the tempo grid: sixteenths
    {
        const long long q = (long long) std::floor (ppq * 4.0);
        if (q != lastGrid) { lastGrid = q; gridEvent (q); }
    }

    // ---------------- meters
    for (int i = 0; i < NUM_PANIC; ++i) { meter.panic[i] = panicKnob (i, eff[i]); meter.panicLive[i] = clampf (live[i], 0.f, 1.f); }
    meter.outPeak = mOut; meter.core = mCore; meter.upper = mUp;
    mOut *= 0.97f; mCore *= 0.97f; mUp *= 0.97f;
    if (mCount > 0) { meter.outRms = (float) std::sqrt (mSq / mCount); mSq = 0.0; mCount = 0; }
    meter.glueDb = 20.f * std::log10 (std::max (glueGain, 1e-4f));
    meter.clip = clipAmt; clipAmt *= 0.9f;
}

//  one decision per sixteenth, from the bar position alone: the same song gives the same accidents
void EngineImpl::gridEvent (long long q)
{
    const float it = eff[PN_INTR], sz = eff[PN_SEIZ], bk = eff[PN_BLACK];
    if (it <= 0.f && sz <= 0.f && bk <= 0.f) return;
    if (evType != EV_NONE && (altTarget > 0.f || altGain > 0.02f)) return;      // one thing at a time
    const bool sounding = v[0].active || v[1].active;
    if (! sounding) return;
    const uint32_t k = (uint32_t) (q & 0xffffff) * 16u;
    const float r1 = rnd01 (k + 1), r2 = rnd01 (k + 2), r3 = rnd01 (k + 3), rl = rnd01 (k + 4), rm = rnd01 (k + 5);
    const int len16 = std::max (64, (int) (sr * 60.0 / bpm / 4.0));
    const int fadeN = (int) (sr * 0.003);
    const float pB = bk * bk * 0.45f + bk * 0.07f;
    const float pS = sz * 0.55f + sz * sz * 0.3f;
    const float pI = it * 0.5f + it * it * 0.3f;
    int type = EV_NONE;
    if (r1 < pB) type = (rl < 0.5f) ? EV_DROP : EV_TAPE;
    else if (r2 < pS) type = EV_SEIZ;
    else if (r3 < pI) type = EV_INTR;
    if (type == EV_NONE) return;
    evType = type; evPos = 0; evDuck = 1.f;
    int dur = len16;
    switch (type) {
        case EV_DROP: dur = (rm < 0.4f) ? len16 / 2 : len16; break;
        case EV_TAPE: dur = len16 * 2; evRead = (double) recW; break;
        case EV_SEIZ: {
            static const float DIV[6] = { 2.f, 3.f, 4.f, 6.f, 8.f, 12.f };
            evLen = std::max (48, (int) ((float) len16 / DIV[(int) (rl * 5.999f)]));
            evStart = recW;                     // the slice is what comes NOW: it is heard once as it is taken, then held
            dur = (rm < 0.3f) ? len16 * 2 : len16;
            break;
        }
        case EV_INTR: {
            //  a piece from 2..16 sixteenths ago; one that holds no sound is passed over
            static const int BACK[7] = { 2, 3, 4, 6, 8, 12, 16 };
            const int first = (int) (rl * 6.999f);
            bool found = false;
            for (int tr = 0; tr < 7 && ! found; ++tr) {
                int back = BACK[(first + tr) % 7] * len16;
                if (back > recN - len16 * 3) continue;
                const int st = (recW - back + recN * 4) & (recN - 1);
                float e = 0.f;
                for (int i = 0; i < 48; ++i) e = std::max (e, std::fabs (recL[(size_t) ((st + i * (len16 / 48)) & (recN - 1))]));
                if (e > 0.01f) { evRead = (double) st; found = true; }
            }
            if (! found) { evType = EV_NONE; return; }
            dur = (rm < 0.35f) ? len16 * 2 : len16;
            evDuck = 0.8f;
            break;
        }
        default: break;
    }
    evDur = std::max (fadeN * 3, dur);
    evLeft = evDur - fadeN - 8;
    altTarget = (type == EV_SEIZ) ? 0.f : 1.f;       // a seizure lets its first slice through
}

// =============================================================== engine: the base-rate chain
void EngineImpl::postSample (float c, float ul, float ur, float& oL, float& oR)
{
    // ---------------- DISSOCIATE: the upper path arrives late, by a wandering amount
    if (dsActive) {
        dsL[(size_t) dsW] = ul; dsR[(size_t) dsW] = ur;
        const float dd = dsTarget - dsCur;
        dsCur += clampf (dd, -0.02f, 0.02f);
        float rd = (float) dsW - dsCur;
        if (rd < 0.f) rd += (float) dsN;
        const int i0 = (int) rd; const float fr = rd - (float) i0;
        const int m = dsN - 1;
        ul = dsL[(size_t) (i0 & m)] + fr * (dsL[(size_t) ((i0 + 1) & m)] - dsL[(size_t) (i0 & m)]);
        ur = dsR[(size_t) (i0 & m)] + fr * (dsR[(size_t) ((i0 + 1) & m)] - dsR[(size_t) (i0 & m)]);
        dsW = (dsW + 1) & m;
        if (dsTarget <= 0.f && dsCur < 0.01f) { dsActive = false; dsCur = 0.f; std::fill (dsL.begin(), dsL.end(), 0.f); std::fill (dsR.begin(), dsR.end(), 0.f); }
    }

    // ---------------- the split: the upper path gives up the core's own pitch, and everything under it
    //  A notch ON the core's frequency and a high-pass a little below it.  (A steep high-pass above the core does the
    //  same job, but turns the phase of the second and third harmonics right round: every driven wave came out as thin
    //  spikes, 4-6 dB more peak for the same loudness.  This way the upper path keeps its shape and its low mids.)
    if ((benchFlags & Engine::B_NO_CROSSOVER) == 0) {
        xoG += (xoGt - xoG) * 0.03;
        xoH += (xoHt - xoH) * 0.03;
        const double gn = xoG, gh = xoH;
        static const double RR[2] = { 0.9238795325, 0.3826834324 };      // Butterworth, fourth order: 1/(2Q)
        const double Rn = 0.5 / 2.2;                                      // the notch: Q 2.2
        for (int chn = 0; chn < 2; ++chn) {
            double x = chn == 0 ? ul : ur;
            double* st = xo[chn];
            for (int j = 0; j < 2; ++j) {
                const double R = RR[j];
                const double hp = (x - (2.0 * R + gh) * st[j * 2] - st[j * 2 + 1]) / (1.0 + 2.0 * R * gh + gh * gh);
                const double bp = gh * hp + st[j * 2];
                const double lp = gh * bp + st[j * 2 + 1];
                st[j * 2] = bp + gh * hp; st[j * 2 + 1] = lp + gh * bp;
                x = hp;
            }
            {
                const double hp = (x - (2.0 * Rn + gn) * st[4] - st[5]) / (1.0 + 2.0 * Rn * gn + gn * gn);
                const double bp = gn * hp + st[4];
                const double lp = gn * bp + st[5];
                st[4] = bp + gn * hp; st[5] = lp + gn * bp;
                x = hp + lp;
            }
            if (chn == 0) ul = (float) x; else ur = (float) x;
        }
    }
    {
        const float a = std::max (std::fabs (ul), std::fabs (ur));
        if (a > mUp) mUp = a;
        if (std::fabs (c) > mCore) mCore = std::fabs (c);
    }

    if (coreToo) { ul += c; ur += c; c = 0.f; }

    // ---------------- the tempo-locked three: INTRUSIVE THOUGHT, SEIZURE, BLACKOUT
    const bool glitchOn = (eff[PN_INTR] > 0.f || eff[PN_SEIZ] > 0.f || eff[PN_BLACK] > 0.f || evType != EV_NONE);
    if (glitchOn) {
        const int m = recN - 1;
        recL[(size_t) recW] = ul; recR[(size_t) recW] = ur;
        if (evType != EV_NONE) {
            const float slew = 1.f / (float) (sr * 0.0025);
            altGain += clampf (altTarget - altGain, -slew, slew);
            float aL = 0.f, aR = 0.f;
            switch (evType) {
                case EV_INTR: {
                    const int i0 = ((int) evRead) & m;
                    aL = recL[(size_t) i0]; aR = recR[(size_t) i0];
                    evRead += 1.0;
                    break;
                }
                case EV_SEIZ: {
                    if (evPos == evLen) altTarget = 1.f;          // the slice is in the buffer: hold it
                    const int p = evPos % evLen;
                    const int i0 = (evStart + p) & m;
                    const float edge = clampf ((float) std::min (p, evLen - 1 - p) / (float) (sr * 0.0012), 0.f, 1.f);
                    aL = recL[(size_t) i0] * edge; aR = recR[(size_t) i0] * edge;
                    break;
                }
                case EV_TAPE: {
                    const float prog = clampf ((float) evPos / (float) (evDur * 0.62f), 0.f, 1.f);
                    const float sp = (1.f - prog) * (1.f - prog * 0.5f);
                    const int i0 = (int) evRead; const float fr = (float) (evRead - (double) i0);
                    const float g2 = std::sqrt (clampf (sp * 3.f, 0.f, 1.f));
                    aL = (recL[(size_t) (i0 & m)] + fr * (recL[(size_t) ((i0 + 1) & m)] - recL[(size_t) (i0 & m)])) * g2;
                    aR = (recR[(size_t) (i0 & m)] + fr * (recR[(size_t) ((i0 + 1) & m)] - recR[(size_t) (i0 & m)])) * g2;
                    evRead += (double) sp;
                    if (evRead >= (double) recN) evRead -= (double) recN;
                    break;
                }
                default: break;
            }
            ++evPos;
            const float live1 = 1.f - altGain * evDuck;
            ul = ul * live1 + aL * altGain;
            ur = ur * live1 + aR * altGain;
            if (--evLeft <= 0) { altTarget = 0.f; if (altGain <= 0.f) evType = EV_NONE; }
        }
        recW = (recW + 1) & m;
    }

    // ---------------- TUNNEL
    if (tunActive && tunMix > 0.f) {
        float w[2] = { ul, ur };
        for (int chn = 0; chn < 2; ++chn) {
            float x = w[chn];
            const float R = 0.7071f;
            {
                const float g = tunGh; Svf& s = tunHp[chn];
                const float hp = (x - (2.f * R + g) * s.s1 - s.s2) / (1.f + 2.f * R * g + g * g);
                const float bp = g * hp + s.s1; const float lp = g * bp + s.s2;
                s.s1 = bp + g * hp; s.s2 = lp + g * bp;
                x = hp;
            }
            {
                const float g = tunGl; Svf& s = tunLp[chn];
                const float hp = (x - (2.f * R + g) * s.s1 - s.s2) / (1.f + 2.f * R * g + g * g);
                const float bp = g * hp + s.s1; const float lp = g * bp + s.s2;
                s.s1 = bp + g * hp; s.s2 = lp + g * bp;
                x = lp;
            }
            w[chn] = x * tunLvl;
        }
        const float mid = 0.5f * (w[0] + w[1]), side = 0.5f * (w[0] - w[1]) * tunWid;
        ul += tunMix * (mid + side - ul);
        ur += tunMix * (mid - side - ur);
    }

    // ---------------- the sum, the sound's own level, the glue
    trimCur += (trimG - trimCur) * 0.002f;
    float L = (ul + c) * trimCur, R = (ur + c) * trimCur;
    if (glueOn) {
        const float a = std::max (std::fabs (L), std::fabs (R));
        glueEnv += (a - glueEnv) * (a > glueEnv ? 0.004f * (48000.f / (float) sr) : 0.00025f * (48000.f / (float) sr));
        float g = 1.f;
        if (glueEnv > glueThr) g = std::pow (glueEnv / glueThr, -0.6667f);     // 3 : 1
        glueGain += (g - glueGain) * 0.01f;
        L *= glueGain * glueMk; R *= glueGain * glueMk;
    } else glueGain = 1.f;

    // ---------------- the clipper, in its own 2x: a soft knee into a true ceiling
    const float CEIL = 0.97f;
    float o[2] = { L, R };
    for (int chn = 0; chn < 2; ++chn) {
        cu[chn].push (o[chn]);
        float a[2] = { cu[chn].up0(), cu[chn].up1() };
        for (int j = 0; j < 2; ++j) {
            const float x = a[j] / CEIL, ax = std::fabs (x);
            float y = x;
            if (ax > 0.6f) {
                y = 0.6f + 0.4f * fastTanh ((ax - 0.6f) * 2.5f);
                if (x < 0.f) y = -y;
                if (ax - 0.6f > clipAmt) clipAmt = std::min (1.f, ax - 0.6f);
            }
            cd[chn].push (y * CEIL);
        }
        o[chn] = clampf (cd[chn].out(), -0.985f, 0.985f);
        //  B on the beat makes slow, lopsided pulses, and a clipper turns those into movement under 20 Hz: with BEAT on,
        //  a 36 dB/oct high-pass at 25 Hz stands at the very end.  Nothing down there may reach a loudspeaker.
        if (chn == 0) guardW = clampf (guardW + (guardOn ? 1.f : -1.f) / (0.01f * (float) sr), 0.f, 1.f);
        {
            static const double RR[3] = { 0.9659258263, 0.7071067812, 0.2588190451 };
            double x = o[chn];
            for (int j = 0; j < 3; ++j) {
                const double R = RR[j], g = guardG;
                const double hp = (x - (2.0 * R + g) * guard[chn][j * 2] - guard[chn][j * 2 + 1]) / (1.0 + 2.0 * R * g + g * g);
                const double bp = g * hp + guard[chn][j * 2];
                const double lp = g * bp + guard[chn][j * 2 + 1];
                guard[chn][j * 2] = bp + g * hp; guard[chn][j * 2 + 1] = lp + g * bp;
                x = hp;
            }
            if (guardW > 0.f) o[chn] = clampf (guardW >= 1.f ? (float) x : o[chn] + guardW * ((float) x - o[chn]), -0.985f, 0.985f);
        }
    }
    volCur += (volG - volCur) * 0.002f;
    oL = o[0] * volCur; oR = o[1] * volCur;
    const float ao = std::max (std::fabs (oL), std::fabs (oR));
    if (ao > mOut) mOut = ao;
    mSq += (double) (0.5f * (oL * oL + oR * oR)); ++mCount;
    if (++scopeDiv >= 2) { scopeDiv = 0; meter.scope[meter.scopePos] = 0.5f * (oL + oR); meter.scopePos = (meter.scopePos + 1) & (Meter::SCOPE - 1); }
}

void EngineImpl::renderTick (int n, float* L, float* R)
{
    const int nOS = n * OS;
    std::memset (bCore.data(), 0, sizeof (float) * (size_t) nOS);
    std::memset (bL.data(), 0, sizeof (float) * (size_t) nOS);
    std::memset (bR.data(), 0, sizeof (float) * (size_t) nOS);
    if (fastAny) {
        const bool lbl = (benchFlags & Engine::B_NO_BLEP) == 0;
        for (int l = 0; l < 2; ++l) {
            float* b = lfoBuf[l].data();
            if (! fastOn[l]) { std::memset (b, 0, sizeof (float) * (size_t) nOS); continue; }
            if (fastInc[l] <= 0.0) fastInc[l] = fastIncT[l];
            const double step = (fastIncT[l] - fastInc[l]) / (double) TOS;
            for (int s = 0; s < nOS; ++s) {
                fastInc[l] += step;
                const double inc = fastInc[l];
                fastPh[l] += inc;
                bool wrap = false;
                if (fastPh[l] >= 1.0) { fastPh[l] -= 1.0; wrap = true; }
                const float p = (float) fastPh[l], d = (float) inc;
                float o;
                switch (fastShape[l]) {     // the same curves as the slow LFO, band-limited where they have edges
                    default:
                    case 0: o = (float) std::sin (2.0 * PI * fastPh[l]); break;
                    case 1: o = p < 0.5f ? 4.f * p - 1.f : 3.f - 4.f * p; break;
                    case 2: o = -sawBL (p, d, lbl); break;
                    case 3: o = sawBL (p, d, lbl); break;
                    case 4: o = sawBL (frac1 (p + 0.5f), d, lbl) - sawBL (p, d, lbl); break;
                    case 5: {
                        float cur = fastHold[l];
                        if (wrap) {
                            fastSeed[l] += 1;
                            const float nv = rndBi (fastSeed[l] * 3266489917u + (uint32_t) l);
                            const float t = clampf (p / d, 0.f, 1.f), dl = nv - fastHold[l];
                            fastPend[l] += dl * 0.5f * t * t;
                            cur = nv - dl * 0.5f * (1.f - t) * (1.f - t);
                            fastHold[l] = nv;
                        }
                        o = fastPend[l]; fastPend[l] = cur;
                        break;
                    }
                }
                b[s] = o * fastAmt[l];
            }
        }
    }
    {   //  where oscillator B's beat cycle stands at the first of these samples, and how far it moves per sample
        const int beat = (int) std::lround (sm[p_b_beat]);
        static const double BB[13] = { 1.0, 4.0, 2.0, 1.0, 0.5, 0.25, 0.125, 0.0625, 4.0 / 3.0, 2.0 / 3.0, 1.0 / 3.0, 1.0 / 6.0, 1.0 / 12.0 };
        const int nP = (int) std::lround (sm[p_b_pitch]);
        const double mult = nP >= 0 ? (double) std::min (1 + nP, 8) : 1.0 / (double) std::min (1 - nP, 8);
        const double cyclesPerBeat = mult / BB[std::max (0, std::min (beat, 12))];
        const double pos = bBase + (double) bN * (bpm / 60.0) / sr;
        segCycle0 = pos * cyclesPerBeat - (double) sm[p_b_fine] * 0.01;
        beatStep = (bpm / 60.0) / fsOS * cyclesPerBeat;
    }
    for (int i = 0; i < 2; ++i) if (v[i].active) v[i].render (*this, nOS, bCore.data(), bL.data(), bR.data());
    const float* src[3] = { bCore.data(), bL.data(), bR.data() };
    for (int s = 0; s < n; ++s) {
        float mid[3];
        for (int k = 0; k < 3; ++k) {
            const float* x = src[k] + s * OS;
            if (OS == 4) {
                d1[k].push (x[0]); d1[k].push (x[1]); const float m1 = d1[k].out();
                d1[k].push (x[2]); d1[k].push (x[3]); const float m2 = d1[k].out();
                d2[k].push (m1); mid[k] = d2[k].out(); d2[k].push (m2);
            } else {
                d1[k].push (x[0]); d1[k].push (x[1]); mid[k] = d1[k].out();
            }
        }
        postSample (mid[0], mid[1], mid[2], L[s], R[s]);
        //  nothing playing and nothing left in the chain: stop, and hand out true zeros
        //  (decided per sample, so that it does not depend on how the host cuts its blocks)
        if (std::fabs (L[s]) < 1e-7f && std::fabs (R[s]) < 1e-7f && ! v[0].active && ! v[1].active && evType == EV_NONE) ++quiet; else quiet = 0;
        if (quiet > (int) (sr * 0.05)) {
            goIdle ();
            for (int k = s + 1; k < n; ++k) { L[k] = 0.f; R[k] = 0.f; }
            return;
        }
    }
}

void EngineImpl::goIdle ()
{
    idle = true; quiet = 0;
    for (int k = 0; k < 3; ++k) { d1[k].reset(); d2[k].reset(); }
    for (int k = 0; k < 2; ++k) { cu[k].reset(); cd[k].reset(); }
    std::memset (xo, 0, sizeof (xo));
    std::memset (guard, 0, sizeof (guard));
    if (dsActive || dsCur != 0.f) { std::fill (dsL.begin(), dsL.end(), 0.f); std::fill (dsR.begin(), dsR.end(), 0.f); }
    dsCur = 0.f; dsActive = false; dsW = 0;
    tunHp[0] = tunHp[1] = tunLp[0] = tunLp[1] = Svf();
    tunC = 0.f;
    glueEnv = 0.f; glueGain = 1.f;
    altGain = 0.f; altTarget = 0.f; evType = EV_NONE;
    trimCur = trimG; volCur = volG;
}

void EngineImpl::trigger (int note, float vel, bool wasHeld)
{
    Voice& old = v[curV];
    if (! v[0].active && ! v[1].active) xoSnap = true;
    if (idle) guardW = std::lround (val[p_b_beat]) > 0 ? 1.f : 0.f;
    idle = false; quiet = 0;
    const bool resetPhases = val[p_hit] > 0.001f;
    const bool glideOn = val[p_glide] > 0.00501f && ((int) std::lround (val[p_mode]) == 0 || wasHeld);
    const double from = glideOn && anyNote ? lastPitch : (double) note; anyNote = true;
    Voice& other = v[curV ^ 1];
    const bool hard = (benchFlags & Engine::B_HARD_STEAL) != 0;
    if (old.active && (! resetPhases || other.active) && ! hard) {
        //  either the sound asks for no fixed front, or the other slot is still fading: carry on in the same voice
        old.retrigger (*this, note, vel);
        old.pitchCur = from;
        return;
    }
    if (old.active) {
        if (hard) old.active = false;
        else { old.stealing = true; old.gate = false; }
    }
    curV ^= 1;
    fastPh[0] = fastPh[1] = 0.0; fastHold[0] = fastHold[1] = fastPend[0] = fastPend[1] = 0.f; fastSeed[0] = 101; fastSeed[1] = 211;
    v[curV].start (*this, note, vel, from, true);
}

// =============================================================== the public face
Engine::Engine () : d (new EngineImpl())
{
    for (int i = 0; i < NUM_PARAMS; ++i) { d->val[i] = SPECS[i].def; d->sm[i] = SPECS[i].def; }
    for (int i = 0; i < NUM_PANIC; ++i) { d->eff[i] = 0.f; d->live[i] = 0.f; }
    for (int i = 0; i < T_COUNT; ++i) d->mod[i] = 0.f;
    std::memset (d->mk, 0, sizeof (d->mk));
}
Engine::~Engine () { delete d; }

void Engine::prepare (double sampleRate, int)
{
    EngineImpl& e = *d;
    e.sr = sampleRate;
    e.OS = sampleRate < 60000.0 ? 4 : 2;
    e.fsOS = sampleRate * e.OS;
    e.TICK = std::max (4, (int) std::lround (sampleRate / 6000.0));
    e.TOS = e.TICK * e.OS;
    e.bCore.assign ((size_t) e.TOS, 0.f); e.bL.assign ((size_t) e.TOS, 0.f); e.bR.assign ((size_t) e.TOS, 0.f);

    //  feedback and comb lines: 2 voices x 2 channels x (pre, post, comb)
    e.fbMem.assign ((size_t) FBN * 12, 0.f); e.placeLines();
    for (int k = 0; k < 3; ++k) { e.d1[k].design (6, 10.0); e.d2[k].design (20, 10.0); }
    for (int k = 0; k < 2; ++k) { e.cu[k].design (12, 7.5); e.cd[k].design (12, 7.5); }
    e.lat = (e.OS == 4 ? 22 : 5) + 23;

    const float fo = (float) e.fsOS;
    e.dc.kIn    = 1.f - std::exp (-TAU * 19000.f / fo);
    e.dc.kFbLp  = 1.f - std::exp (-TAU * 5200.f / fo);
    e.dc.kDc    = 1.f - std::exp (-TAU * 18.f / fo);
    e.dc.kAmpHp = 1.f - std::exp (-TAU * 160.f / fo);
    e.dc.kAmpLp = 1.f - std::exp (-TAU * 5500.f / fo);
    e.dc.cabG   = std::tan (PIf * 3600.f / fo);
    e.dc.cabR   = 0.42f;
    e.dc.kRectHp = 1.f - std::exp (-TAU * 55.f / fo);
    e.kBite     = 1.f - std::exp (-TAU * 1300.f / fo);
    e.guardG    = std::tan (PI * 25.0 / sampleRate);
    e.lfoBuf[0].assign ((size_t) e.TOS, 0.f); e.lfoBuf[1].assign ((size_t) e.TOS, 0.f);

    //  the core's three waves carry the same fundamental
    {
        double ft = 0.0, fq = 0.0;
        const int N = 4096;
        for (int i = 0; i < N; ++i) {
            const double ph = (i + 0.5) / N, s = std::sin (2.0 * PI * ph);
            const double tri = ph < 0.25 ? 4.0 * ph : (ph < 0.75 ? 2.0 - 4.0 * ph : 4.0 * ph - 4.0);
            ft += tri * s; fq += (double) fastTanh ((float) (3.2 * s)) * s;
        }
        e.coreTriNorm = (float) (0.5 * N / ft);
        e.coreSqNorm  = (float) (0.5 * N / fq);
    }

    int n = 1; while (n < (int) (sampleRate * 0.04)) n <<= 1;
    e.dsN = n; e.dsL.assign ((size_t) n, 0.f); e.dsR.assign ((size_t) n, 0.f);
    n = 1; while (n < (int) (sampleRate * 8.0)) n <<= 1;
    e.recN = n; e.recL.assign ((size_t) n, 0.f); e.recR.assign ((size_t) n, 0.f);

    e.calibrate ();
    e.prepared = true;
    reset ();
}

void Engine::prepareLike (const Engine& o)
{
    *d = *o.d;
    d->placeLines();
    reset ();
}

void Engine::snap ()
{
    EngineImpl& e = *d;
    e.smFresh = true; e.bendSm = e.bend; e.wheelSm = e.wheelV;
    e.trimG = e.trimCur = std::pow (10.f, e.val[p_trim] / 20.f) * 0.62f;
    e.volG = e.volCur = e.val[p_volume] <= VOLUME_OFF ? 0.f : std::pow (10.f, e.val[p_volume] / 20.f);
}

void Engine::reset ()
{
    EngineImpl& e = *d;
    for (int i = 0; i < 2; ++i) {
        Voice& vv = e.v[i];
        ChanState c0 = vv.ch[0], c1 = vv.ch[1];
        vv = Voice();
        vv.ch[0].comb = c0.comb; vv.ch[0].pre.buf = c0.pre.buf; vv.ch[0].post.buf = c0.post.buf;
        vv.ch[1].comb = c1.comb; vv.ch[1].pre.buf = c1.pre.buf; vv.ch[1].post.buf = c1.post.buf;
        if (e.prepared) { vv.ch[0].clear(); vv.ch[1].clear(); }
    }
    e.curV = 0; e.nHeld = 0; e.pedal = false;
    e.bend = e.bendSm = 0.f; e.wheelV = e.wheelSm = 0.f;
    e.lastPitch = 60.0; e.anyNote = false; e.noteCounter = 0; e.tickLeft = 0; e.elapsed = 0;
    e.ppq = 0.0; e.lastGrid = -1; e.playing = false;
    e.lfoPh[0] = e.lfoPh[1] = 0.0; e.lfoRnd[0] = e.lfoRnd[1] = 0.f; e.lfoSeed[0] = 11; e.lfoSeed[1] = 23;
    e.vibPh = e.menPh = 0.f; e.att = 0.f;
    for (int i = 0; i < NUM_PANIC; ++i) { e.eff[i] = 0.f; e.live[i] = 0.f; }
    e.smFresh = true;
    for (int k = 0; k < 3; ++k) { e.d1[k].reset(); e.d2[k].reset(); }
    for (int k = 0; k < 2; ++k) { e.cu[k].reset(); e.cd[k].reset(); }
    std::memset (e.xo, 0, sizeof (e.xo));
    std::memset (e.guard, 0, sizeof (e.guard));
    e.bBase = 0.0; e.bN = 0;
    for (int l = 0; l < 2; ++l) { e.fastOn[l] = false; e.fastPh[l] = 0.0; e.fastInc[l] = 0.0; e.fastHold[l] = e.fastPend[l] = 0.f; e.fastTarget[l] = 0; e.fastAmt[l] = 0.f; }
    e.fastSeed[0] = 101; e.fastSeed[1] = 211; e.fastAny = false; e.guardOn = false;
    e.xoG = e.xoGt = 0.01; e.xoH = e.xoHt = 0.008; e.xoSnap = true; e.idle = true; e.quiet = 0;
    std::fill (e.dsL.begin(), e.dsL.end(), 0.f); std::fill (e.dsR.begin(), e.dsR.end(), 0.f);
    e.dsW = 0; e.dsCur = e.dsTarget = 0.f; e.dsActive = false;
    std::fill (e.recL.begin(), e.recL.end(), 0.f); std::fill (e.recR.begin(), e.recR.end(), 0.f);
    e.recW = 0; e.evType = EV_NONE; e.altGain = e.altTarget = 0.f; e.evLeft = 0;
    e.tunC = 0.f; e.tunSinceNote = 0.f; e.tunActive = false; e.tunMix = 0.f;
    e.tunHp[0] = e.tunHp[1] = e.tunLp[0] = e.tunLp[1] = Svf();
    e.glueEnv = 0.f; e.glueGain = 1.f;
    e.trimCur = std::pow (10.f, e.val[p_trim] / 20.f) * 0.62f;
    e.volCur = std::pow (10.f, e.val[p_volume] / 20.f);
    e.trimG = e.trimCur; e.volG = e.volCur;
    e.clipAmt = 0.f;
    e.meter = Meter();
    e.mOut = e.mCore = e.mUp = 0.f; e.mSq = 0.0; e.mCount = 0; e.scopeDiv = 0;
}

int Engine::latency () const { return d->lat; }

void Engine::setParamValue (int i, float v)
{
    if (i < 0 || i >= NUM_PARAMS) return;
    const Spec& s = SPECS[i];
    v = clampf (v, s.lo, s.hi);
    if (isStepped (s.kind)) v = std::floor (v + 0.5f);
    d->val[i] = v;
}
void  Engine::setParam (int i, float n) { if (i >= 0 && i < NUM_PARAMS) setParamValue (i, normToValue (i, n)); }
float Engine::getParamValue (int i) const { return (i >= 0 && i < NUM_PARAMS) ? d->val[i] : 0.f; }

void Engine::setDefaults ()
{
    for (int i = 0; i < NUM_PARAMS; ++i) if ((SPECS[i].flags & F_NOSTORE) == 0) d->val[i] = SPECS[i].def;
}
void Engine::loadPreset (int index)
{
    if (index < 0 || index >= numPresets()) return;
    setDefaults ();
    const Preset& p = preset (index);
    for (int i = 0; i < p.count; ++i) setParamValue (p.values[i].param, p.values[i].value);
    setParamValue (p_trim, p.trimDb);
    d->smFresh = true;
}

void Engine::noteOn (int note, float vel)
{
    EngineImpl& e = *d;
    if (vel <= 0.f) { noteOff (note); return; }
    note = std::max (0, std::min (127, note));
    e.tickLeft = 0;                                  // an event starts a new control tick at once
    const bool wasHeld = e.nHeld > 0;
    int k = 0;
    for (int i = 0; i < e.nHeld; ++i) if (e.heldNote[i] != note) { e.heldNote[k] = e.heldNote[i]; e.heldSus[k] = e.heldSus[i]; ++k; }
    e.nHeld = k;
    if (e.nHeld == 16) { for (int i = 1; i < 16; ++i) { e.heldNote[i - 1] = e.heldNote[i]; e.heldSus[i - 1] = e.heldSus[i]; } e.nHeld = 15; }
    e.heldNote[e.nHeld] = note; e.heldSus[e.nHeld] = false; ++e.nHeld;
    ++e.noteCounter;
    e.tunSinceNote = 0.f;
    Voice& cur = e.v[e.curV];
    const bool legato = wasHeld && (int) std::lround (e.val[p_mode]) == 1 && cur.active && cur.gate;
    if (legato) { cur.note = note; cur.pitchTarget = (double) note; }
    else e.trigger (note, clampf (vel, 0.f, 1.f), wasHeld);
}

void Engine::noteOff (int note)
{
    EngineImpl& e = *d;
    bool found = false;
    for (int i = 0; i < e.nHeld; ++i) if (e.heldNote[i] == note && ! e.heldSus[i]) { found = true; if (e.pedal) e.heldSus[i] = true; }
    if (! found || e.pedal) return;
    e.tickLeft = 0;
    const int top = e.heldNote[e.nHeld - 1];
    int k = 0;
    for (int i = 0; i < e.nHeld; ++i) if (e.heldNote[i] != note) { e.heldNote[k] = e.heldNote[i]; e.heldSus[k] = e.heldSus[i]; ++k; }
    e.nHeld = k;
    Voice& cur = e.v[e.curV];
    if (e.nHeld == 0) { cur.gate = false; }
    else if (top == note && cur.active) { cur.note = e.heldNote[e.nHeld - 1]; cur.pitchTarget = (double) cur.note; }
}

void Engine::pitchBend (float b) { d->bend = clampf (b, -1.f, 1.f); }
void Engine::modWheel (float w)  { d->wheelV = clampf (w, 0.f, 1.f); }

void Engine::sustain (bool down)
{
    EngineImpl& e = *d;
    if (down) { e.pedal = true; return; }
    e.pedal = false;
    const int top = e.nHeld > 0 ? e.heldNote[e.nHeld - 1] : -1;
    int k = 0;
    for (int i = 0; i < e.nHeld; ++i) if (! e.heldSus[i]) { e.heldNote[k] = e.heldNote[i]; e.heldSus[k] = false; ++k; }
    if (k == e.nHeld) return;
    e.nHeld = k;
    e.tickLeft = 0;
    Voice& cur = e.v[e.curV];
    if (e.nHeld == 0) cur.gate = false;
    else if (e.heldNote[e.nHeld - 1] != top && cur.active) { cur.note = e.heldNote[e.nHeld - 1]; cur.pitchTarget = (double) cur.note; }
}

void Engine::allNotesOff ()
{
    d->bend = 0.f; d->wheelV = 0.f;
    letGo(); d->tickLeft = 0;                               // the pedal is a held control, not something to carry through a panic
}
void Engine::letGo ()
{
    EngineImpl& e = *d;
    if (e.nHeld > 0 || e.v[0].gate || e.v[1].gate) e.tickLeft = 0;      // nothing was held: what rings out is not touched
    e.nHeld = 0; e.pedal = false;
    for (int i = 0; i < 2; ++i) e.v[i].gate = false;
}

void Engine::setTransport (double bpm, double ppq, bool playing)
{
    EngineImpl& e = *d;
    if (bpm > 20.0 && bpm < 999.0 && bpm != e.bpm) {
        e.bBase += (double) e.bN * (e.bpm / 60.0) / e.sr; e.bN = 0;      // the tempo moves: carry the position over
        e.bpm = bpm;
    }
    if (playing) { e.bBase = ppq; e.bN = 0; }
    if (playing) {
        if (! e.playing) { e.noteCounter = 0; e.lastGrid = -1; }     // the song starts: the same accidents again
        e.ppq = ppq;
    }
    e.playing = playing;
}

void Engine::process (float* L, float* R, int n)
{
    EngineImpl& e = *d;
#ifdef AN_SSE
    const unsigned int csr = _mm_getcsr ();
    _mm_setcsr (csr | 0x8040);                   // flush-to-zero, denormals-are-zero
#endif
    int done = 0;
    while (done < n) {
        if (e.tickLeft <= 0) {
            //  the tick is told how much time really passed since the last one: an event cuts a tick short
            e.controlTick ((float) e.elapsed / (float) e.sr);
            e.elapsed = 0;
            e.tickLeft = e.TICK;
        }
        const int seg = std::min (n - done, e.tickLeft);
        if (e.idle) { std::memset (L + done, 0, sizeof (float) * (size_t) seg); std::memset (R + done, 0, sizeof (float) * (size_t) seg); }
        else e.renderTick (seg, L + done, R + done);
        e.tickLeft -= seg;
        e.elapsed += seg;
        e.bN += seg;
        done += seg;
    }
#ifdef AN_SSE
    _mm_setcsr (csr);
#endif
}

const Meter& Engine::meter () const { return d->meter; }
void   Engine::setBenchFlags (int f) { d->benchFlags = f; }
void   Engine::setBenchTune (double st) { d->benchTune = st; }
double Engine::benchDriveMakeup (int kind, float dirt) const { return d->makeup (kind, dirt, 0.f); }

} // namespace an
