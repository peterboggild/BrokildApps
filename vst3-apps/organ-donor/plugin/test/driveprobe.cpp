// drive probe (not the bench): loudness against DRIVE for several organs, registrations and swell positions.
// Loudness = K-weighted rms (BS.1770 shelf + high-pass) over 1..3 s, relative to DRIVE 0 of the same case.
#include "../Source/Engine.h"
#include "../Source/od_dsp.h"
#include <cstdio>
#include <vector>
#include <cmath>
using namespace od;

struct Case { const char* name; int organ; std::vector<std::pair<int,float>> p; std::vector<int> notes; };

static double loud (const Case& c, float drv)
{
    const int fs = 48000, B = 256, N = 3 * fs;
    Engine e; e.prepare (fs, B);
    e.setParam (P_organ, (float) c.organ);
    e.setParam (P_leslie, 0); e.setParam (P_tone, 1); e.setParam (P_drive, drv);
    for (auto& q : c.p) e.setParam (q.first, q.second);
    for (int n : c.notes) e.noteOn (0, n, 0.8f);
    std::vector<float> L (N), R (N);
    for (int i = 0; i < N; i += B) e.render (&L[i], &R[i], std::min (B, N - i));
    Biquad hs, hp; hs.set (Biquad::HISHELF, 1681, 0.7071, 4.0, fs); hp.set (Biquad::HP, 38, 0.5, 0, fs);
    double ss = 0; int cnt = 0;
    for (int i = 0; i < N; ++i)
    {
        const double k = hp.tick (hs.tick (0.5f * (L[i] + R[i])));
        if (i >= fs) { ss += k * k; ++cnt; }
    }
    return 10 * std::log10 (ss / cnt + 1e-30);
}

int main()
{
    std::vector<Case> cs = {
        { "TW 888 one note",      0, {}, { 60 } },
        { "TW 888 chord",         0, {}, { 48, 52, 55, 60 } },
        { "TW full bars chord",   0, { {P_u4,8},{P_u5,8},{P_u6,8},{P_u7,8},{P_u8,8},{P_u9,8} }, { 48, 52, 55, 60, 64 } },
        { "TW 008 one note",      0, { {P_u1,0},{P_u2,0} }, { 72 } },
        { "TW 888 chord swell .4",0, { {P_swell,0.4f} }, { 48, 52, 55, 60 } },
        { "TW 888 chord vol -18", 0, { {P_volume,-18} }, { 48, 52, 55, 60 } },
        { "TW 16' only, low C",   0, { {P_u2,0},{P_u3,0} }, { 36 } },
        { "TW 888 bass + chord",  0, {}, { 36, 48, 52, 55, 60 } },
        { "FARFISA chord",        1, {}, { 48, 52, 55, 60 } },
        { "VOX chord",            2, {}, { 48, 52, 55, 60 } },
    };
    const float dv[] = { 0.0f, 0.1f, 0.2f, 0.3f, 0.4f, 0.5f, 0.6f, 0.7f, 0.8f, 0.9f, 1.0f };
    printf ("%-24s %7s |", "case", "d0 LKFS"); for (float d : dv) if (d > 0) printf (" %5.1f", d); printf ("   (dB vs drive 0)\n");
    double worst = 0;
    for (auto& c : cs)
    {
        const double ref = loud (c, 0);
        printf ("%-24s %7.1f |", c.name, ref);
        for (float d : dv) if (d > 0) { const double x = loud (c, d) - ref; worst = std::max (worst, std::fabs (x)); printf (" %+5.1f", x); }
        printf ("\n");
    }
    printf ("worst |deviation| %.2f dB\n", worst);

    // in time: a held note, a loud full-bars chord on top for 1.5 s, the chord released. K-weighted level per
    // window, drive 1 minus drive 0 (0 = neutral at every moment).
    auto timeline = [] (float drv, std::vector<double>& w) {
        const int fs = 48000, B = 64, N = 4 * fs;
        Engine e; e.prepare (fs, B);
        e.setParam (P_leslie, 0); e.setParam (P_tone, 1); e.setParam (P_drive, drv);
        for (int k : { P_u4, P_u5, P_u6, P_u7, P_u8, P_u9 }) e.setParam (k, 8);
        std::vector<float> L (N), R (N);
        for (int i = 0; i < N; i += B)
        {
            if (i == 0) e.noteOn (0, 72, 0.8f);
            if (i == fs) for (int n : { 48, 52, 55, 60, 64 }) e.noteOn (0, n, 0.8f);
            if (i == fs * 5 / 2) for (int n : { 48, 52, 55, 60, 64 }) e.noteOff (0, n);
            e.render (&L[i], &R[i], B);
        }
        Biquad hs, hp; hs.set (Biquad::HISHELF, 1681, 0.7071, 4.0, fs); hp.set (Biquad::HP, 38, 0.5, 0, fs);
        std::vector<double> k (N); for (int i = 0; i < N; ++i) k[i] = hp.tick (hs.tick (0.5f * (L[i] + R[i])));
        const double edges[][2] = { {0.02,0.1},{0.3,0.9},{1.0,1.05},{1.05,1.2},{1.5,2.4},{2.5,2.55},{2.55,2.7},{2.7,3.0},{3.0,3.9} };
        w.clear();
        for (auto& ed : edges) { double ss = 0; int a = (int) (ed[0] * fs), b = (int) (ed[1] * fs);
            for (int i = a; i < b; ++i) ss += k[i] * k[i]; w.push_back (10 * std::log10 (ss / (b - a) + 1e-30)); }
    };
    std::vector<double> w0, w1; timeline (0, w0); timeline (1, w1);
    const char* lab[] = { "note on", "note held", "chord +0-50ms", "chord +50-200", "chord held", "release +0-50", "release +50-200", "release +.2-.5", "note again" };
    for (size_t i = 0; i < w0.size(); ++i) printf ("  %-18s drive1 - drive0 %+5.1f dB\n", lab[i], w1[i] - w0[i]);
}
