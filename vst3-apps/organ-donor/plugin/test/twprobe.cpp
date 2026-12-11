// quick probe of the tonewheel engine (not the bench): pitch, level, percussion, cost
#include "../Source/od_tonewheel.h"
#include <cstdio>
#include <chrono>
#include <vector>
using namespace od;
static double goertzel (const float* x, int n, double f, double fs)
{
    double w = kTwoPi * f / fs, c = 2 * std::cos (w), s1 = 0, s2 = 0;
    for (int i = 0; i < n; ++i) { double hn = 0.5 - 0.5 * std::cos (kTwoPi * i / n); double s0 = x[i] * hn + c * s1 - s2; s2 = s1; s1 = s0; }
    return std::sqrt (s1 * s1 + s2 * s2 - c * s1 * s2) / (n * 0.25);
}
int main()
{
    const double fs = 48000; const int B = 256;
    Tonewheel tw; tw.prepare (fs, B);
    ToneParams p; p.bars[UPPER][2] = 8; p.click = 0.5f; p.leak = 0; p.age = 0;
    tw.setParams (p);
    std::vector<float> u (fs * 2), l (fs * 2), pd (fs * 2);
    tw.noteOn (UPPER, 69, 0.8f);
    for (int i = 0; i < (int) u.size(); i += B) tw.render (&u[i], &l[i], &pd[i], B);
    const int w = Tonewheel::wheelFor (UPPER, 69, 2);
    const double f = Tonewheel::wheelHz (w);
    printf ("A4 8' -> wheel %d at %.3f Hz (12-TET 440, %+.2f c)\n", w, f, 1200 * std::log2 (f / 440));
    double best = 0, bf = 0;
    for (double t = 430; t < 450; t += 0.01) { double a = goertzel (&u[48000], 48000, t, fs); if (a > best) { best = a; bf = t; } }
    printf ("measured peak %.2f Hz amp %.4f; 2nd %.1f dB 3rd %.1f dB\n", bf, best,
            20 * std::log10 (goertzel (&u[48000], 48000, 2 * f, fs) / best), 20 * std::log10 (goertzel (&u[48000], 48000, 3 * f, fs) / best));
    // full registration chord cost
    for (int b = 0; b < 9; ++b) p.bars[UPPER][b] = 8;
    p.percOn = true; p.leak = 0.5f; p.age = 0.3f; tw.setParams (p);
    int chord[] = { 60, 64, 67, 72, 76, 79, 84, 48, 55, 36 };
    for (int nn : chord) tw.noteOn (UPPER, nn, 0.7f);
    for (int nn : { 41, 45, 48, 52 }) tw.noteOn (LOWER, nn, 0.7f);
    tw.noteOn (PEDAL, 29, 0.7f);
    auto t0 = std::chrono::steady_clock::now();
    float pk = 0;
    for (int i = 0; i < (int) u.size(); i += B) { tw.render (&u[i], &l[i], &pd[i], B); }
    double sec = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
    for (float v : u) pk = std::max (pk, std::fabs (v));
    printf ("15 keys, everything on: %.2f %% of a core, upper peak %.3f\n", 100 * sec / 2.0, pk);
    for (int ww : { 1, 10, 13, 46, 84, 85, 91 }) printf ("wheel %d %.2f Hz\n", ww, Tonewheel::wheelHz (ww));
}
