// level probe (not the bench): K-weighted loudness of every factory patch playing the same chord, and the Leslie's
// effect on level per organ. Loudness = K-weighted rms of the loudest 1 s window in the first 4 s.
#include "../Source/Engine.h"
#include "../Source/Presets.h"
#include "../Source/od_dsp.h"
#include <cstdio>
#include <vector>
#include <cmath>
#include <string>
using namespace od;

static double loudness (Engine& e, int fs)
{
    const int B = 256, N = 4 * fs;
    // a chord on the upper manual (the Great on the pipes), a bass note on the pedal
    for (int n : { 48, 55, 60, 64, 67 }) e.noteOn (0, n, 0.8f);
    e.noteOn (2, 36, 0.8f);
    std::vector<float> L (N), R (N);
    for (int i = 0; i < N; i += B) e.render (&L[i], &R[i], std::min (B, N - i));
    Biquad hs[2], hp[2];
    for (int c = 0; c < 2; ++c) { hs[c].set (Biquad::HISHELF, 1681, 0.7071, 4.0, fs); hp[c].set (Biquad::HP, 38, 0.5, 0, fs); }
    std::vector<double> k (N);
    for (int i = 0; i < N; ++i) { const double a = hp[0].tick (hs[0].tick (L[i])), b = hp[1].tick (hs[1].tick (R[i])); k[i] = 0.5 * (a * a + b * b); }
    double best = 0; const int W = fs;
    for (int s = 0; s + W <= N; s += fs / 10) { double ss = 0; for (int i = s; i < s + W; ++i) ss += k[i]; best = std::max (best, ss / W); }
    return 10 * std::log10 (best + 1e-30);
}

int main()
{
    const int fs = 48000;
    printf ("factory patches (LKFS-like, same chord + pedal C):\n");
    std::vector<double> lv;
    for (int i = 0; i < numFactory(); ++i)
    {
        float v[NUM_PARAMS]; applyFactory (i, v);
        Engine e; e.prepare (fs, 256);
        for (int p = 0; p < NUM_PARAMS; ++p) e.setParam (p, v[p]);
        const double l = loudness (e, fs); lv.push_back (l);
        printf ("  %02d  %-9s %-28s %6.1f   volume %+5.1f\n", i, factoryGroup (i), factoryName (i), l, v[P_volume]);
    }
    printf ("\nLeslie on vs off, factory patch 0 of each organ type, and the defaults:\n");
    for (int organ = 0; organ < 3; ++organ)
    {
        double lon = 0, loff = 0;
        for (int on = 0; on < 2; ++on)
        {
            Engine e; e.prepare (fs, 256);
            e.setParam (P_organ, (float) organ); e.setParam (P_leslie, (float) on);
            const double l = loudness (e, fs); (on ? lon : loff) = l;
        }
        printf ("  organ %d   off %6.1f   on %6.1f   on-off %+5.1f dB\n", organ, loff, lon, lon - loff);
        double part[2];
        for (int h = 0; h < 2; ++h) { Engine e; e.prepare (fs, 256); e.setParam (P_organ, (float) organ); e.setParam (P_leslie, 1);
            e.setParam (P_leslie_bal, h ? 1.0f : -1.0f); part[h] = loudness (e, fs); }
        printf ("      drum only %6.1f  horn only %6.1f   (linear power: off %.4g drum %.4g horn %.4g)\n", part[0], part[1],
                std::pow (10, loff / 10), std::pow (10, part[0] / 10), std::pow (10, part[1] / 10));
    }
}
