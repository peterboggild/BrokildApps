#pragma once
/*  ONE rule for how loud a sound is, shared by the levelling tool and the bench:
    K-weighted rms of the loudest 200 ms, both channels. The bank holds 0.2 s
    strikes and 8 s events, so a fixed window would measure silence for some.   */
#include <vector>
#include <cmath>
#include <algorithm>
namespace pdl {
inline std::vector<double> kweight (const std::vector<float>& x, double sr)
{
    const double pi = 3.141592653589793; std::vector<double> y (x.begin(), x.end());
    auto run = [&] (double b0, double b1, double b2, double a1, double a2) { double z1 = 0, z2 = 0; for (double& v : y) { const double o = b0 * v + z1; z1 = b1 * v - a1 * o + z2; z2 = b2 * v - a2 * o; v = o; } };
    { const double f = 1681.974450955533, G = 3.999843853973347, Q = 0.7071752369554196, K = std::tan (pi * f / sr), Vh = std::pow (10, G / 20), Vb = std::pow (Vh, 0.4996667741545416), a0 = 1 + K / Q + K * K;
      run ((Vh + Vb * K / Q + K * K) / a0, 2 * (K * K - Vh) / a0, (Vh - Vb * K / Q + K * K) / a0, 2 * (K * K - 1) / a0, (1 - K / Q + K * K) / a0); }
    { const double f = 38.13547087602444, Q = 0.5003270373238773, K = std::tan (pi * f / sr), a0 = 1 + K / Q + K * K; run (1, -2, 1, 2 * (K * K - 1) / a0, (1 - K / Q + K * K) / a0); }
    return y;
}
inline double loudness (const std::vector<float>& L, const std::vector<float>& R, double sr)
{
    const auto a = kweight (L, sr), b = kweight (R, sr); const size_t w = (size_t) (sr * 0.2); double s = 0, best = 0;
    for (size_t i = 0; i < a.size(); ++i) { s += a[i] * a[i] + b[i] * b[i]; if (i >= w) s -= a[i - w] * a[i - w] + b[i - w] * b[i - w]; best = std::max (best, s); }
    return -0.691 + 10 * std::log10 (std::max (best / w, 1e-12));
}
}
