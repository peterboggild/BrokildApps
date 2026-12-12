// ORGAN DONOR - tonewheel clicks at key down and key up: one key (C4, 888 000 000, as the 888 TRIO has it), held 1 s.
// Energy above 5 kHz in 15 ms around the key going down and coming up, against the held note between, for KEY CLICK
// and AGE settings. A sine organ on these drawbars has nothing above 5 kHz of its own: what is there is the click.
// usage: clickprobe
#include "../Source/Engine.h"
#include "../Source/od_dsp.h"
#include <cstdio>
#include <cmath>
#include <vector>
using namespace od;
int main()
{
    const int FS = 48000, B = 256, N = (int) (2.5 * FS), on = FS / 2, off = (int) (1.5 * FS);
    struct Cfg { const char* name; float click, age, leslie, drive, leak; };
    const Cfg cfgs[] = {
        { "click 0    age 0    leak 0   dry",   0.0f, 0.0f,  0, 0,    0 },
        { "click 0    age 0.25 leak 0   dry",   0.0f, 0.25f, 0, 0,    0 },
        { "click 0    age 0    leak .35 dry",   0.0f, 0.0f,  0, 0,    0.35f },
        { "click 0.5  age 0    leak 0   dry",   0.5f, 0.0f,  0, 0,    0 },
        { "defaults (click .5 age .25 leak .35) dry", 0.5f, 0.25f, 0, 0, 0.35f },
        { "click 0    age 0    leak 0   Leslie+drive", 0.0f, 0.0f, 1, 0.15f, 0 },
        { "defaults, Leslie + drive (as a patch)", 0.5f, 0.25f, 1, 0.15f, 0.35f },
    };
    for (const auto& c : cfgs)
    {
        Engine e; e.prepare (FS, B);
        e.setParam (P_organ, 0); e.setParam (P_click, c.click); e.setParam (P_age, c.age); e.setParam (P_leak, c.leak);
        e.setParam (P_leslie, c.leslie); e.setParam (P_drive, c.drive); e.setParam (P_vib_up, 0); e.setParam (P_perc, 0);
        std::vector<float> L (N), R (N);
        for (int i = 0; i < N; i += B)
        {
            const int m = std::min (B, N - i);
            if (on >= i && on < i + m) { e.render (&L[i], &R[i], on - i); e.noteOn (0, 60, 0.8f); e.render (&L[on], &R[on], i + m - on); continue; }
            if (off >= i && off < i + m) { e.render (&L[i], &R[i], off - i); e.noteOff (0, 60); e.render (&L[off], &R[off], i + m - off); continue; }
            e.render (&L[i], &R[i], m);
        }
        Biquad h1, h2; h1.set (Biquad::HP, 5000, 0.7071, 0, FS); h2.set (Biquad::HP, 5000, 0.7071, 0, FS);
        std::vector<double> hp (N); double full = 0;
        for (int i = 0; i < N; ++i) { hp[i] = h2.tick (h1.tick (0.5f * (L[i] + R[i]))); }
        auto db = [&] (const std::vector<double>& x, int a, int b) { double s = 0; for (int i = a; i < b; ++i) s += x[i] * x[i]; return 10 * std::log10 (s / (b - a) + 1e-30); };
        std::vector<double> all (N); for (int i = 0; i < N; ++i) all[i] = 0.5 * (L[i] + R[i]);
        const int w = (int) (0.015 * FS);
        std::printf ("  %-44s note %6.1f dB   >5k: held %6.1f   down %6.1f   up %6.1f\n", c.name, db (all, on + FS / 4, on + FS / 2),
                     db (hp, on + FS / 4, on + FS / 2), db (hp, on - 2 * w / 3, on + w), db (hp, off - 2 * w / 3, off + w));
    }
}
