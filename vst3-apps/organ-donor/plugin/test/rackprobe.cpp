// ORGAN DONOR - the factory patches through their own BWFX rack, as the plug-in plays them: the engine, then the rack.
// For every patch: loudness (the level probe's measure: K-weighted, loudest 1 s of the same held chord), the peak, a
// check that nothing is NaN, and that the tail dies after the keys are let go (a rack with 96 % echo feedback must
// still fall silent). Prints the trim each patch with a rack would need to sit at the factory median.
// With a folder as argument it also writes a demo WAV of every patch with a rack: four chords, then the tail.
// usage: rackprobe [demo folder]
#include "../Source/Engine.h"
#include "../Source/Presets.h"
#include "../Source/od_dsp.h"
#include "bwfx.h"
#include <cstdio>
#include <cstdint>
#include <vector>
#include <cmath>
#include <string>
#include <algorithm>
using namespace od;

static const int FS = 48000, B = 256;

struct Player
{
    Engine e; bwfx::Rack r; int sinceService = 0;
    explicit Player (int i)
    {
        float v[NUM_PARAMS]; applyFactory (i, v);
        e.prepare (FS, B);
        for (int p = 0; p < NUM_PARAMS; ++p) e.setParam (p, v[p]);
        r.prepare (FS, B);
        r.fromJson (factoryRack (i));
        r.setBpm (120.0);
        for (int k = 0; k < 6; ++k) r.service();      // the reverb builds its impulse here
    }
    void render (float* L, float* R, int n)
    {
        for (int i = 0; i < n; i += B)
        {
            const int m = std::min (B, n - i);
            e.render (L + i, R + i, m);
            r.process (L + i, R + i, m);
            if ((sinceService += m) >= FS / 15) { sinceService = 0; r.service(); }   // the plug-in's 15 Hz timer
        }
    }
};

static double kLoud (const std::vector<float>& L, const std::vector<float>& R, int from, int to)
{
    Biquad hs[2], hp[2];
    for (int c = 0; c < 2; ++c) { hs[c].set (Biquad::HISHELF, 1681, 0.7071, 4.0, FS); hp[c].set (Biquad::HP, 38, 0.5, 0, FS); }
    std::vector<double> k ((size_t) (to - from));
    for (int i = from; i < to; ++i) { const double a = hp[0].tick (hs[0].tick (L[i])), b = hp[1].tick (hs[1].tick (R[i])); k[(size_t) (i - from)] = 0.5 * (a * a + b * b); }
    double best = 0; const int W = FS;
    for (int s = 0; s + W <= (int) k.size(); s += FS / 10) { double ss = 0; for (int i = s; i < s + W; ++i) ss += k[(size_t) i]; best = std::max (best, ss / W); }
    return 10 * std::log10 (best + 1e-30);
}
static double rmsDb (const std::vector<float>& L, const std::vector<float>& R, int from, int to)
{
    double s = 0; for (int i = from; i < to; ++i) s += 0.5 * ((double) L[i] * L[i] + (double) R[i] * R[i]);
    return 10 * std::log10 (s / std::max (1, to - from) + 1e-30);
}

static void writeWav (const std::string& path, const std::vector<float>& L, const std::vector<float>& R)
{
    FILE* f = std::fopen (path.c_str(), "wb"); if (! f) { std::printf ("  could not write %s\n", path.c_str()); return; }
    const uint32_t n = (uint32_t) L.size(), data = n * 4;
    auto u32 = [&] (uint32_t x) { std::fwrite (&x, 4, 1, f); }; auto u16 = [&] (uint16_t x) { std::fwrite (&x, 2, 1, f); };
    std::fwrite ("RIFF", 1, 4, f); u32 (36 + data); std::fwrite ("WAVEfmt ", 1, 8, f); u32 (16); u16 (1); u16 (2); u32 (FS); u32 (FS * 4); u16 (4); u16 (16);
    std::fwrite ("data", 1, 4, f); u32 (data);
    for (uint32_t i = 0; i < n; ++i) for (float x : { L[i], R[i] }) { const int16_t s = (int16_t) std::lround (std::max (-1.0f, std::min (1.0f, x)) * 32767.0f); std::fwrite (&s, 2, 1, f); }
    std::fclose (f);
}

int main (int argc, char** argv)
{
    const std::string demo = argc > 1 ? argv[1] : "";
    int fails = 0, checks = 0;
    std::vector<double> plain;
    std::printf ("  ##  group        patch                   loud   peak   tail 8-9 s / 11-12 s after release   trim  -> needs\n");
    struct Row { int i; double loud, peak, t1, t2; bool nan; double upper; };
    std::vector<Row> rows;
    for (int i = 0; i < numFactory(); ++i)
    {
        Player p (i);
        const int held = 4 * FS, tail = 12 * FS, N = held + tail;
        std::vector<float> L ((size_t) N), R ((size_t) N);
        for (int n : { 48, 55, 60, 64, 67 }) p.e.noteOn (0, n, 0.8f);
        p.e.noteOn (2, 36, 0.8f);
        p.render (L.data(), R.data(), held);
        for (int n : { 48, 55, 60, 64, 67 }) p.e.noteOff (0, n);
        p.e.noteOff (2, 36);
        p.render (L.data() + held, R.data() + held, tail);
        Row r { i, kLoud (L, R, 0, held), 0, rmsDb (L, R, held + 8 * FS, held + 9 * FS), rmsDb (L, R, held + 11 * FS, held + 12 * FS), false, 0 };
        {   //  the panel plays on UPPER: the chord on the upper manual alone must speak (three pipe patches once did not)
            Player u (i); std::vector<float> uL ((size_t) held), uR ((size_t) held);
            for (int n : { 48, 55, 60, 64, 67 }) u.e.noteOn (0, n, 0.8f);
            u.render (uL.data(), uR.data(), held);
            r.upper = kLoud (uL, uR, 0, held);
        }
        for (int k = 0; k < N; ++k) { if (! std::isfinite (L[k]) || ! std::isfinite (R[k])) r.nan = true; r.peak = std::max (r.peak, (double) std::max (std::fabs (L[k]), std::fabs (R[k]))); }
        rows.push_back (r);
        if (factoryRack (i).empty()) plain.push_back (r.loud);
    }
    std::vector<double> s = plain; std::sort (s.begin(), s.end());
    const double target = s.empty() ? -19.0 : s[s.size() / 2];
    for (const auto& r : rows)
    {
        const bool rack = ! factoryRack (r.i).empty();
        float v[NUM_PARAMS]; applyFactory (r.i, v);
        const double trim = v[P_trim];
        std::printf ("  %02d  %-11s  %-22s %6.1f  %5.3f   %7.1f / %7.1f dB%s   %+5.1f%s\n", r.i, factoryGroup (r.i), factoryName (r.i),
                     r.loud, r.peak, r.t1, r.t2, r.nan ? "  NaN!" : "", trim,
                     ("  -> " + std::to_string (std::lround ((trim + target - r.loud) * 10) / 10.0).substr (0, 5)).c_str());
        ++checks; if (r.upper < target - 15) { ++fails; std::printf ("        FAIL  the upper manual alone is at %.1f: the patch is silent from UPPER\n", r.upper); }
        ++checks; if (std::fabs (r.loud - target) > 1.5) { ++fails; std::printf ("        FAIL  %.1f dB from the factory median %.1f\n", r.loud - target, target); }
        if (! rack) continue;
        ++checks; if (r.nan) { ++fails; std::printf ("        FAIL  NaN or infinity in the output\n"); }
        ++checks; if (r.peak > 1.0) { ++fails; std::printf ("        FAIL  peak %.3f over full scale\n", r.peak); }
        ++checks; if (! (r.t2 < r.loud - 45 && r.t2 <= r.t1 + 0.5)) { ++fails; std::printf ("        FAIL  the tail does not die: %.1f then %.1f dB\n", r.t1, r.t2); }
    }
    std::printf ("\nfactory median without a rack %.1f\n", target);

    if (! demo.empty())
        for (int i = 0; i < numFactory(); ++i)
        {
            if (factoryRack (i).empty()) continue;
            Player p (i);
            const int bar = (int) (1.8 * FS), N = 4 * bar + 5 * FS;
            std::vector<float> L ((size_t) N), R ((size_t) N);
            const int chords[4][5] = { { 48, 55, 60, 64, 67 }, { 45, 57, 60, 64, 69 }, { 41, 53, 60, 65, 69 }, { 43, 55, 59, 62, 67 } };
            const int bass[4] = { 36, 33, 29, 31 };
            int pos = 0;
            for (int c = 0; c < 4; ++c)
            {
                for (int k = 1; k < 5; ++k) p.e.noteOn (0, chords[c][k], 0.8f);
                p.e.noteOn (2, bass[c], 0.8f);
                p.render (L.data() + pos, R.data() + pos, bar - 2400); pos += bar - 2400;
                for (int k = 1; k < 5; ++k) p.e.noteOff (0, chords[c][k]);
                p.e.noteOff (2, bass[c]);
                p.render (L.data() + pos, R.data() + pos, 2400); pos += 2400;
            }
            p.render (L.data() + pos, R.data() + pos, N - pos);
            char nm[160]; std::snprintf (nm, sizeof (nm), "%s/%02d %s - %s.wav", demo.c_str(), i, factoryGroup (i), factoryName (i));
            writeWav (nm, L, R);
        }

    std::printf ("%d checks, %d failed%s\n", checks, fails, fails ? "" : " - ALL CLEAR");
    return fails ? 1 : 0;
}
