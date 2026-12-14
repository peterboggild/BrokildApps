// engine probe (not the bench): renders each organ playing a chord, prints levels and cost, writes WAVs to listen to
#include "../Source/Engine.h"
#include <cstdio>
#include <chrono>
#include <vector>
#include <string>
using namespace od;

static void writeWav (const std::string& path, const std::vector<float>& L, const std::vector<float>& R, int fs)
{
    FILE* f = fopen (path.c_str(), "wb"); if (! f) return;
    const int n = (int) L.size(); const int data = n * 2 * 3;
    auto w32 = [&] (int v) { fwrite (&v, 4, 1, f); }; auto w16 = [&] (short v) { fwrite (&v, 2, 1, f); };
    fwrite ("RIFF", 1, 4, f); w32 (36 + data); fwrite ("WAVEfmt ", 1, 8, f); w32 (16); w16 (1); w16 (2); w32 (fs);
    w32 (fs * 6); w16 (6); w16 (24); fwrite ("data", 1, 4, f); w32 (data);
    for (int i = 0; i < n; ++i) for (float v : { L[i], R[i] })
    { int s = (int) std::lround (clampf (v, -1, 1) * 8388607.0f); unsigned char b[3] = { (unsigned char) s, (unsigned char) (s >> 8), (unsigned char) (s >> 16) }; fwrite (b, 1, 3, f); }
    fclose (f);
}

struct Ev { double t; int type, ch, a, b; };   // type 0 on, 1 off, 2 cc, 3 param(a=idx, b=value*1000)

static void run (const char* name, std::vector<std::pair<int,float>> params, std::vector<Ev> ev, double sec, const char* dir)
{
    const int fs = 48000, B = 256;
    Engine e; e.prepare (fs, B);
    for (auto& p : params) e.setParam (p.first, p.second);
    const int N = (int) (sec * fs);
    std::vector<float> L (N), R (N);
    size_t k = 0;
    auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < N; i += B)
    {
        while (k < ev.size() && ev[k].t * fs <= i)
        {
            auto& v = ev[k++];
            if (v.type == 0) e.noteOn (v.ch, v.a, v.b / 127.0f);
            else if (v.type == 1) e.noteOff (v.ch, v.a);
            else if (v.type == 2) e.controller (v.ch, v.a, v.b);
            else e.setParam (v.a, v.b / 1000.0f);
        }
        e.render (&L[i], &R[i], std::min (B, N - i));
    }
    const double cpu = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / sec;
    double ss = 0, pk = 0; int cnt = 0;
    for (int i = fs / 2; i < N - fs; ++i) { ss += 0.5 * (L[i] * L[i] + R[i] * R[i]); ++cnt; pk = std::max (pk, (double) std::max (std::fabs (L[i]), std::fabs (R[i]))); }
    printf ("%-26s rms %6.1f dBFS  peak %6.1f dBFS  cost %5.2f %%\n", name, 10 * std::log10 (ss / cnt + 1e-20), 20 * std::log10 (pk + 1e-20), 100 * cpu);
    writeWav (std::string (dir) + "/" + name + ".wav", L, R, fs);
}

int main (int argc, char** argv)
{
    const char* dir = argc > 1 ? argv[1] : ".";
    auto chord = [] (double t0, double t1, std::vector<int> notes, int ch = 0) {
        std::vector<Ev> v; for (int n : notes) v.push_back ({ t0, 0, ch, n, 100 }); for (int n : notes) v.push_back ({ t1, 1, ch, n, 0 }); return v; };
    auto cat = [] (std::vector<Ev> a, const std::vector<Ev>& b) { a.insert (a.end(), b.begin(), b.end());
        std::stable_sort (a.begin(), a.end(), [] (const Ev& x, const Ev& y) { return x.t < y.t; }); return a; };

    // Hammond: 888 + 3rd perc, a chord, a riff, Leslie slow -> fast (mod wheel) -> slow
    auto ham = cat (chord (0.2, 2.6, { 48, 52, 55, 60 }), chord (0.2, 7.5, { 36 }, 2));
    for (int i = 0; i < 8; ++i) ham = cat (ham, chord (2.8 + 0.3 * i, 2.8 + 0.3 * i + 0.22, { 72 + (i % 4) * 3 }));
    ham = cat (ham, chord (5.3, 7.6, { 60, 63, 67, 70 }));
    ham = cat (ham, { { 3.0, 2, 0, 1, 127 }, { 6.5, 2, 0, 1, 0 } });
    run ("hammond_888_perc", { { P_perc, 1 }, { P_drive, 0.25f } }, ham, 8.5, dir);
    run ("hammond_full_nolesl", { { P_u4, 8 }, { P_u5, 8 }, { P_u6, 8 }, { P_u7, 8 }, { P_u8, 8 }, { P_u9, 8 }, { P_leslie, 0 }, { P_vib_up, 0 } },
         chord (0.2, 3.0, { 48, 52, 55, 60, 64, 67, 72 }), 3.5, dir);
    run ("hammond_ballad", { { P_u1, 0 }, { P_u2, 0 }, { P_u3, 8 }, { P_u4, 3 }, { P_leak, 0.5f } },
         cat (chord (0.2, 3.5, { 55, 59, 62, 66 }), chord (0.2, 3.5, { 43 }, 2)), 4.5, dir);
    if (argc > 2)   // tab balance: each Farfisa tab alone, the Vox square and sine, on one chord
    {
        for (int t = 0; t < 9; ++t)
        {
            std::vector<std::pair<int,float>> pr = { { P_organ, FARFISA }, { P_leslie, 0 }, { P_drive, 0 } };
            for (int u = 0; u < 9; ++u) pr.push_back ({ P_ff_t0 + u, u == t ? 1.0f : 0.0f });
            char nm[32]; snprintf (nm, 32, "tab_ff%d", t);
            run (nm, pr, chord (0.2, 2.0, { 60, 64, 67 }), 2.2, dir);
        }
        run ("tab_vx_square", { { P_organ, VOX }, { P_leslie, 0 }, { P_drive, 0 }, { P_vx_4, 0 } }, chord (0.2, 2.0, { 60, 64, 67 }), 2.2, dir);
        run ("tab_vx_sine", { { P_organ, VOX }, { P_leslie, 0 }, { P_drive, 0 }, { P_vx_4, 0 }, { P_vx_square, 0 }, { P_vx_sine, 8 } }, chord (0.2, 2.0, { 60, 64, 67 }), 2.2, dir);
        run ("tab_hammond_8", { { P_leslie, 0 }, { P_drive, 0 }, { P_vib_up, 0 }, { P_u1, 0 }, { P_u2, 0 } }, chord (0.2, 2.0, { 60, 64, 67 }), 2.2, dir);
        return 0;
    }
    // the Leslie's level: same registration with and without it, slow and fast
    run ("lev_888_noleslie", { { P_leslie, 0 }, { P_vib_up, 0 }, { P_drive, 0 } }, chord (0.2, 4.0, { 48, 52, 55, 60 }), 4.5, dir);
    run ("lev_888_slow", { { P_vib_up, 0 }, { P_drive, 0 } }, chord (0.2, 4.0, { 48, 52, 55, 60 }), 4.5, dir);
    run ("lev_888_fast", { { P_vib_up, 0 }, { P_drive, 0 }, { P_leslie_speed, 1 } }, chord (0.2, 4.0, { 48, 52, 55, 60 }), 4.5, dir);
    run ("lev_888_drive", { { P_leslie, 0 }, { P_vib_up, 0 }, { P_drive, 0.6f } }, chord (0.2, 4.0, { 48, 52, 55, 60 }), 4.5, dir);
    run ("lev_888_scanC3", { { P_leslie, 0 }, { P_drive, 0 } }, chord (0.2, 4.0, { 48, 52, 55, 60 }), 4.5, dir);
    // Farfisa: flute 8' + 4' then strings + oboe, vibrato heavy
    run ("farfisa_flute", { { P_organ, FARFISA }, { P_leslie, 0 } }, cat (chord (0.2, 2.5, { 60, 64, 67 }), chord (0.2, 2.5, { 36 }, 2)), 3.0, dir);
    run ("farfisa_strings_oboe", { { P_organ, FARFISA }, { P_leslie, 0 }, { P_ff_t2, 0 }, { P_ff_t6, 0 }, { P_ff_t3, 1 }, { P_ff_t5, 1 }, { P_ff_vib, 2 }, { P_ff_bright, 0.8f } },
         chord (0.2, 2.5, { 60, 64, 67, 72 }), 3.0, dir);
    // aliasing: the top C on strings 4' + the 2 2/3'+2' mixture (fundamentals up to 8 kHz), no vibrato
    run ("farfisa_top_strings", { { P_organ, FARFISA }, { P_leslie, 0 }, { P_ff_t2, 0 }, { P_ff_t6, 0 }, { P_ff_t7, 1 }, { P_drive, 0 } },
         chord (0.2, 2.5, { 96 }), 3.0, dir);
    run ("vox_top_iv", { { P_organ, VOX }, { P_leslie, 0 }, { P_vx_iv, 8 }, { P_drive, 0 } }, chord (0.2, 2.5, { 96 }), 3.0, dir);
    // Vox: square drawbar (hollow, reedy), then sine
    run ("vox_square", { { P_organ, VOX }, { P_leslie, 0 } }, chord (0.2, 2.5, { 57, 60, 64, 69 }), 3.0, dir);
    run ("vox_sine", { { P_organ, VOX }, { P_leslie, 0 }, { P_vx_square, 0 }, { P_vx_sine, 8 }, { P_vx_vib, 1 } }, chord (0.2, 2.5, { 57, 60, 64, 69 }), 3.0, dir);
}
