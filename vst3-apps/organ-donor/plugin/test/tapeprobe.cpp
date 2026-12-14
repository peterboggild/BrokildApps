// ECHO feedback vs tail: half a second of noise into the ECHO alone, then silence; level 8-9 s and 11-12 s after.
// Finds where a CLEAN and a TAPE echo stop dying away. usage: tapeprobe
#include "bwfx.h"
#include <cstdio>
#include <cmath>
#include <vector>
#include <string>
int main()
{
    const int FS = 48000, B = 256, N = 13 * FS;
    for (int ch = 0; ch < 2; ++ch)
        for (int fb : { 30, 45, 55, 62, 70, 80, 90, 96 })
        {
            bwfx::Rack r; r.prepare (FS, B);
            char js[256]; std::snprintf (js, sizeof (js), "{\"modules\":{\"delay\":{\"on\":1,\"p\":{\"mix\":30,\"time\":300,\"feedback\":%d,\"character\":%d}}}}", fb, ch);
            r.fromJson (js); r.setBpm (120.0); for (int k = 0; k < 4; ++k) r.service();
            std::vector<float> L (N), R (N); unsigned s = 1;
            for (int i = 0; i < FS / 2; ++i) { s = s * 1664525u + 1013904223u; L[i] = R[i] = 0.3f * ((float) (s >> 8) / 8388608.0f - 1.0f); }
            for (int i = 0; i < N; i += B) r.process (&L[i], &R[i], std::min (B, N - i));
            auto db = [&] (int a, int b) { double e = 0; for (int i = a; i < b; ++i) e += 0.5 * ((double) L[i] * L[i] + (double) R[i] * R[i]); return 10 * std::log10 (e / (b - a) + 1e-30); };
            std::printf ("  %s fb %3d   0.5-1 s %6.1f   8-9 s %7.1f   11-12 s %7.1f\n", ch ? "TAPE " : "CLEAN", fb, db (FS / 2, FS), db (8 * FS, 9 * FS), db (11 * FS, 12 * FS));
        }
}
