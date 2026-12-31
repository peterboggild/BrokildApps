#pragma once
/*  Small building blocks. SSE2 only (every 64-bit PC has it); no JUCE. */
#include <emmintrin.h>
#include <xmmintrin.h>
#ifdef __AVX2__
#include <immintrin.h>
#endif
#include <cstdint>
#include <cmath>
#include <vector>
#include <algorithm>
#include <cstring>

namespace pd {

typedef __m128 V4;
static inline V4 v1 (float x) { return _mm_set1_ps (x); }
static inline V4 operator+ (V4 a, V4 b) = delete;   // the intrinsics below are used by name

static inline V4 add (V4 a, V4 b) { return _mm_add_ps (a, b); }
static inline V4 sub (V4 a, V4 b) { return _mm_sub_ps (a, b); }
static inline V4 mul (V4 a, V4 b) { return _mm_mul_ps (a, b); }
static inline V4 divi (V4 a, V4 b) { return _mm_div_ps (a, b); }
static inline V4 vmin (V4 a, V4 b) { return _mm_min_ps (a, b); }
static inline V4 vmax (V4 a, V4 b) { return _mm_max_ps (a, b); }
#ifdef __AVX2__
static inline V4 mad (V4 a, V4 b, V4 c) { return _mm_fmadd_ps (a, b, c); }
#else
static inline V4 mad (V4 a, V4 b, V4 c) { return add (mul (a, b), c); }
#endif
static inline V4 vround (V4 x) { return _mm_cvtepi32_ps (_mm_cvtps_epi32 (x)); }

//  sin (2 pi x), x in turns, any size. Error 1e-7.
static inline V4 vsin1 (V4 x)
{
    x = sub (x, vround (x));
    const V4 x2 = mul (x, x);
    V4 q = mad (v1 (-12.2338377f), x2, v1 (38.12343f));
    q = mad (q, x2, v1 (-67.0439307f));
    q = mad (q, x2, v1 (64.8346827f));
    q = mad (q, x2, v1 (-25.1327304f));
    return mul (mul (x, sub (x2, v1 (0.25f))), q);
}
static inline V4 vexp2 (V4 x)
{
    x = vmin (vmax (x, v1 (-60.0f)), v1 (60.0f));
    const __m128i n = _mm_cvtps_epi32 (x);
    const V4 f = sub (x, _mm_cvtepi32_ps (n));
    V4 p = mad (v1 (0.00132609207f), f, v1 (0.00967017652f));
    p = mad (p, f, v1 (0.0555071219f));
    p = mad (p, f, v1 (0.240222243f));
    p = mad (p, f, v1 (0.693147003f));
    p = mad (p, f, v1 (1.00000005f));
    return _mm_castsi128_ps (_mm_add_epi32 (_mm_castps_si128 (p), _mm_slli_epi32 (n, 23)));
}
//  log2 for positive x, error 2e-6
static inline V4 vlog2 (V4 x)
{
    const __m128i i = _mm_castps_si128 (x), e = _mm_srai_epi32 (_mm_sub_epi32 (i, _mm_set1_epi32 (0x3F3504F3)), 23);
    const V4 m = sub (_mm_castsi128_ps (_mm_sub_epi32 (i, _mm_slli_epi32 (e, 23))), v1 (1.f)), z = divi (m, add (m, v1 (2.f))), z2 = mul (z, z);
    V4 p = mad (v1 (0.41219859f), z2, v1 (0.57707802f));
    p = mad (p, z2, v1 (0.96179669f)); p = mad (p, z2, v1 (2.88539008f));
    return mad (p, z, _mm_cvtepi32_ps (e));
}
static inline float fexp2 (float x) { return _mm_cvtss_f32 (vexp2 (_mm_set_ss (x))); }
static inline float hsum (V4 v)
{
    V4 s = add (v, _mm_movehl_ps (v, v));
    return _mm_cvtss_f32 (_mm_add_ss (s, _mm_shuffle_ps (s, s, 1)));
}
static inline float flog2 (float x) { return _mm_cvtss_f32 (vlog2 (_mm_set_ss (x))); }
static inline float fpow (float x, float y) { return x <= 0.f ? 0.f : fexp2 (y * flog2 (x)); }
static inline float fsin1 (float x) { return _mm_cvtss_f32 (vsin1 (_mm_set_ss (x))); }

static inline float clampf (float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static inline float lerp (float a, float b, float t) { return a + (b - a) * t; }
static inline float smooth01 (float t) { t = clampf (t, 0.f, 1.f); return t * t * (3.f - 2.f * t); }

//  Seeded numbers: a pure function of its arguments, so a render repeats.
static inline uint32_t hash32 (uint32_t a, uint32_t b = 0, uint32_t c = 0)
{
    uint32_t h = a * 0x9E3779B1u ^ (b + 0x7F4A7C15u) * 0x85EBCA77u ^ (c + 0x165667B1u) * 0xC2B2AE3Du;
    h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; h *= 0x297A2D39u; h ^= h >> 15;
    return h;
}
static inline float hashU (uint32_t a, uint32_t b = 0, uint32_t c = 0) { return (float) (hash32 (a, b, c) >> 8) * (1.0f / 16777216.0f); }
static inline float hashB (uint32_t a, uint32_t b = 0, uint32_t c = 0) { return 2.0f * hashU (a, b, c) - 1.0f; }

struct Rng {
    uint32_t s = 1;
    void seed (uint32_t x) { s = x ? x : 0x1234567u; }
    __forceinline uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    __forceinline float u() { return (float) (next() >> 8) * (1.0f / 16777216.0f); }
    __forceinline float b() { return 2.0f * u() - 1.0f; }
};

struct FlushDenormals {
    unsigned old;
    FlushDenormals()  { old = _mm_getcsr(); _mm_setcsr (old | 0x8040); }
    ~FlushDenormals() { _mm_setcsr (old); }
};

//  Biquad, stereo (transposed direct form II), double state: the low cut sits
//  far below the rate and single precision would add noise there.
struct Biquad2 {
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z[2][2] = {};
    void reset() { std::memset (z, 0, sizeof z); }
    void hp (double f, double q, double sr)
    {
        const double w = 6.283185307179586 * std::min (f, 0.49 * sr) / sr, c = std::cos (w), al = std::sin (w) / (2 * q), a0 = 1 + al;
        b0 = (1 + c) * 0.5 / a0; b1 = -(1 + c) / a0; b2 = b0; a1 = -2 * c / a0; a2 = (1 - al) / a0;
    }
    void lp (double f, double q, double sr)
    {
        const double w = 6.283185307179586 * std::min (f, 0.49 * sr) / sr, c = std::cos (w), al = std::sin (w) / (2 * q), a0 = 1 + al;
        b0 = (1 - c) * 0.5 / a0; b1 = (1 - c) / a0; b2 = b0; a1 = -2 * c / a0; a2 = (1 - al) / a0;
    }
    inline float tick (int ch, float x)
    {
        const double y = b0 * x + z[ch][0];
        z[ch][0] = b1 * x - a1 * y + z[ch][1];
        z[ch][1] = b2 * x - a2 * y;
        return (float) y;
    }
};

//  Three stereo buses (dry, echo, space) from twice the rate to the rate.
//  63-tap half-band, linear phase: 15 samples of delay at the output rate.
struct Decimator6 {
    static constexpr int N = 63, H = 16;
    float h[H];                       // the non-zero side coefficients
    alignas (16) float buf[128][8];
    int w = 0;
    Decimator6()
    {
        auto i0 = [] (double x) { double s = 1, t = 1; for (int k = 1; k < 40; ++k) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; } return s; };
        double sum = 0; double c[H];
        for (int k = 0; k < H; ++k) {
            const double m = 2 * k + 1, x = m / 32.0;
            c[k] = std::sin (1.5707963267948966 * m) / (3.141592653589793 * m) * i0 (7.6 * std::sqrt (std::max (0.0, 1 - x * x))) / i0 (7.6);
            sum += 2 * c[k];
        }
        for (int k = 0; k < H; ++k) h[k] = (float) (c[k] * 0.5 / sum);
        reset();
    }
    void reset() { std::memset (buf, 0, sizeof buf); w = 0; }
    inline void push (const float* six) { float* d = buf[w & 127]; for (int i = 0; i < 6; ++i) d[i] = six[i]; ++w; }
    inline void out (float* six) const
    {
        const int c = w - 1 - 31;
        V4 a = mul (_mm_load_ps (buf[c & 127]), v1 (0.5f)), b = mul (_mm_load_ps (buf[c & 127] + 4), v1 (0.5f));
        for (int k = 0; k < H; ++k) {
            const float* p = buf[(c + 2 * k + 1) & 127]; const float* q = buf[(c - 2 * k - 1) & 127];
            const V4 g = v1 (h[k]);
            a = mad (add (_mm_load_ps (p), _mm_load_ps (q)), g, a);
            b = mad (add (_mm_load_ps (p + 4), _mm_load_ps (q + 4)), g, b);
        }
        alignas (16) float t[8]; _mm_store_ps (t, a); _mm_store_ps (t + 4, b);
        for (int i = 0; i < 6; ++i) six[i] = t[i];
    }
};

} // namespace pd
