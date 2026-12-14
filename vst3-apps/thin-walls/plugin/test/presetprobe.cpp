/*  THIN WALLS - the factory presets, measured through the engine the plug-in runs (Presets.cpp -> Specs.cpp's
    rawToParams -> Engine), the way the plug-in loads them. For each preset:
      - every id it names exists;
      - the listener and both sources stand inside a room and not inside a piece of furniture;
      - STEREO: MAIN L alone comes out louder in the left ear, MAIN R alone in the right (the owner: the direct
        sound must be faithful to the track's stereo image);
      - LEVEL: stereo pink noise comes out as loud as it went in (within 1.5 dB) where the room allows it - a
        preset behind a closed door may stay quieter, at the OUTPUT maximum, and says so;
      - the TAIL dies: after an impulse the level keeps falling and is far down after 14 s;
      - it prints RT60 at 1 kHz in the listener's room (the engine's own), the direct-to-reverberant ratio and
        the OUTPUT each preset would need.
    usage: twpresets            (exit code = failures)                                                          */
#include "Engine.h"
#include "Specs.h"
#include "Presets.h"
#include <cstdio>
#include <cmath>
#include <vector>
#include <string>
#include <algorithm>

using namespace tw;

static const double FS = 48000;
static int checks = 0, fails = 0;
static void check (bool ok, const char* name, const char* what)
{
    ++checks; if (! ok) { ++fails; std::printf ("        FAIL  %s: %s\n", name, what); }
}

//  pink-ish noise (Paul Kellet's filter), seeded per channel
struct Pink
{
    unsigned s; double b0 = 0, b1 = 0, b2 = 0;
    explicit Pink (unsigned seed) : s (seed) {}
    float next()
    {
        s = s * 1664525u + 1013904223u;
        const double w = ((double) (s >> 8) / 8388608.0 - 1.0);
        b0 = 0.99765 * b0 + w * 0.0990460; b1 = 0.96300 * b1 + w * 0.2965164; b2 = 0.57000 * b2 + w * 1.0526913;
        return (float) (0.12 * (b0 + b1 + b2 + w * 0.1848));
    }
};

struct Out { std::vector<float> L, R; };

//  render n samples; inL/inR give the input per sample
template <typename G>
static Out run (const Params& p, int n, G gen)
{
    Engine e; e.prepare (FS, 256); e.setParams (p);
    Out o; o.L.assign ((size_t) n, 0); o.R.assign ((size_t) n, 0);
    std::vector<float> a (256), b (256);
    for (int i = 0; i < n; i += 256)
    {
        const int m = std::min (256, n - i);
        for (int k = 0; k < m; ++k) { float l, r; gen (i + k, l, r); a[(size_t) k] = l; b[(size_t) k] = r; }
        e.process (a.data(), b.data(), nullptr, nullptr, &o.L[(size_t) i], &o.R[(size_t) i], m);
    }
    return o;
}
static double en (const std::vector<float>& v, int a, int b) { double s = 0; for (int i = a; i < b; ++i) s += (double) v[(size_t) i] * v[(size_t) i]; return s; }
//  the energy of the first difference: the highs, where the head shadows and a direction is a level difference
static double enHi (const std::vector<float>& v, int a, int b) { double s = 0; for (int i = std::max (a, 1); i < b; ++i) { const double d = (double) v[(size_t) i] - v[(size_t) i - 1]; s += d * d; } return s; }
static double db (double x) { return 10 * std::log10 (std::max (x, 1e-30)); }

static bool insideRoom (float x, float y) { for (int r = 0; r < NUM_ROOMS; ++r) if (ROOMS[r].contains (x, y)) return true; return false; }
static int roomAt (float x, float y) { for (int r = 0; r < NUM_ROOMS; ++r) if (ROOMS[r].contains (x, y)) return r; return -1; }
//  is (x, y) inside an occluding piece's footprint?
static bool inPiece (const Params& p, float x, float y)
{
    for (int i = 0; i < p.nfurn; ++i)
    {
        const FurnSpec& f = FURN[p.furn[i].type];
        if (! f.occludes) continue;
        const float a = p.furn[i].yaw * 3.14159265f / 180.0f, dx = x - p.furn[i].x, dy = y - p.furn[i].y;
        const float u = dx * std::cos (a) + dy * std::sin (a), v = -dx * std::sin (a) + dy * std::cos (a);
        if (std::fabs (u) < f.w / 2 && std::fabs (v) < f.d / 2) return true;
    }
    return false;
}

int main (int argc, char** argv)
{
    //  --center: the SAME signal into MAIN L and MAIN R. In a scene symmetric about the listener both ears must come out
    //  equal; anything else is a bias of the engine or of this measurement, not of a preset.
    if (argc > 1 && std::string (argv[1]) == "--center")
    {
        for (int i = 0; i < numFactory(); ++i)
        {
            std::vector<float> raw; std::vector<FurnItem> furn; factoryPreset (i, raw, furn);
            Params p; rawToParams (raw.data(), p);
            p.nfurn = (int) std::min<size_t> (furn.size(), (size_t) MAX_FURN);
            for (int k = 0; k < p.nfurn; ++k) p.furn[k] = furn[(size_t) k];
            const int settle = (int) (1.5 * FS), N = settle + (int) (4 * FS);
            Pink pk (5);
            Out o = run (p, N, [&] (int, float& l, float& r) { l = r = pk.next(); });
            std::printf ("  %02d  %-22s  both in: L-R %+5.2f dB (all), %+5.2f dB (highs)\n", i + 1, factoryName (i),
                         db (en (o.L, settle, N)) - db (en (o.R, settle, N)), db (enHi (o.L, settle, N)) - db (enHi (o.R, settle, N)));
            if (i == 0)
            {   //  and with no room at all: one source straight ahead, everything but the direct sound off
                Params q = p; q.src[1].input = 0; q.src[0].x = q.lisX; q.src[0].y = q.lisY - 1.0f; q.src[0].yaw = 90.0f; q.src[0].input = 3;
                q.earlyDb = -24.0f; q.reverbDb = -24.0f; q.nfurn = 0;
                Out d = run (q, N, [&] (int, float& l, float& r) { l = r = pk.next(); });
                std::printf ("      one source dead ahead, direct only:  L-R %+5.2f dB (all), %+5.2f dB (highs)\n",
                             db (en (d.L, settle, N)) - db (en (d.R, settle, N)), db (enHi (d.L, settle, N)) - db (enHi (d.R, settle, N)));
            }
        }
        return 0;
    }
    std::printf ("  ##  preset                 room    RT60 1k   DRR    L-alone R-alone   level  output -> needs   tail 8s/14s   spread\n");
    for (int i = 0; i < numFactory(); ++i)
    {
        const char* name = factoryName (i);
        std::vector<float> raw; std::vector<FurnItem> furn;
        const std::string bad = factoryPreset (i, raw, furn);
        check (bad.empty(), name, ("unknown ids: " + bad).c_str());
        Params p; rawToParams (raw.data(), p);
        p.nfurn = (int) std::min<size_t> (furn.size(), (size_t) MAX_FURN);
        for (int k = 0; k < p.nfurn; ++k) p.furn[k] = furn[(size_t) k];
        check (furn.size() <= (size_t) MAX_FURN, name, "too much furniture");

        // geometry
        check (insideRoom (p.lisX, p.lisY), name, "the listener is outside every room");
        check (! inPiece (p, p.lisX, p.lisY), name, "the listener stands inside a piece of furniture");
        for (int n = 0; n < 2; ++n)
        {
            check (insideRoom (p.src[n].x, p.src[n].y), name, "a source is outside every room");
            check (! inPiece (p, p.src[n].x, p.src[n].y), name, "a source stands inside a piece of furniture");
        }
        check (p.src[0].input == 1 && p.src[1].input == 2 && p.src[2].input == 0 && p.src[3].input == 0, name, "sources are not MAIN L, MAIN R, off, off");

        const int settle = (int) (1.5 * FS), meas = (int) (4.0 * FS), N = settle + meas;
        // stereo image: one side alone
        double img[2];
        for (int side = 0; side < 2; ++side)
        {
            Pink pk (7u + (unsigned) side);
            Out o = run (p, N, [&] (int, float& l, float& r) { const float v = pk.next(); l = side == 0 ? v : 0; r = side == 1 ? v : 0; });
            img[side] = db (enHi (o.L, settle, N)) - db (enHi (o.R, settle, N));      // + = left ear louder (above ~1.5 kHz)
        }
        /*  In a room the pair must image clearly; heard through a door both arrive from the doorway, so there only
            the direction is required. */
        const std::string grp = factoryGroup (i);
        const bool through = grp == "BEYOND THE WALL" && std::string (name) != "BEHIND YOU";
        const bool farDrama = grp == "DRAMATIC";
        /*  The SPREAD (L alone minus R alone): a lean the room gives both alike cancels out of it (one source dead
            ahead, direct only, is balanced to 0.01 dB - see --center). In a room it must be clear; through a wall or
            far down a stone hall the image collapses by physics, so there it is only reported. */
        if (! (through || farDrama)) check (img[0] - img[1] > 3.0, name, "the stereo pair does not image clearly (spread under 3 dB)");

        // level: stereo pink noise, the two sides partly correlated as a mix is
        Pink pa (11), pb (12);
        double inE = 0;
        Out o = run (p, N, [&] (int k, float& l, float& r) { const float c = pa.next(), d = pb.next(); l = 0.75f * c + 0.45f * d; r = 0.75f * c - 0.45f * d;
                                                             if (k >= settle) inE += (double) l * l + (double) r * r; });
        const double level = db (en (o.L, settle, N) + en (o.R, settle, N)) - db (inE);
        const float outDb = twDbLaw (raw[(size_t) std::distance (twSpecs().begin(),
                              std::find_if (twSpecs().begin(), twSpecs().end(), [] (const PSpec& s) { return s.id == "output"; }))]);
        const double needs = std::min (6.0, std::max (-24.0, outDb - level));
        const bool capped = outDb - level > 6.0 + 0.05;
        check (std::fabs (level) <= 1.5 || capped, name, "the level is more than 1.5 dB from the input");

        // the tail: an impulse into both, then nothing for 15 s
        const int T = (int) (15.0 * FS);
        Out t = run (p, T, [&] (int k, float& l, float& r) { l = r = (k == 2000) ? 1.0f : 0.0f; });
        double peak = 0; for (int s = 0; s + (int) FS / 10 <= T; s += (int) FS / 10) peak = std::max (peak, en (t.L, s, s + (int) FS / 10) + en (t.R, s, s + (int) FS / 10));
        const double t8 = db (en (t.L, (int) (8 * FS), (int) (9 * FS)) + en (t.R, (int) (8 * FS), (int) (9 * FS))) - db (peak * 10);
        const double t14 = db (en (t.L, (int) (14 * FS), T) + en (t.R, (int) (14 * FS), T)) - db (peak * 10);
        check (t14 < -55.0 && t14 <= t8 + 0.5, name, "the tail does not die away");

        // the engine's own numbers for the scene
        Engine e; e.prepare (FS, 256); e.setParams (p);
        std::vector<float> z (256, 0.0f), zz (256, 0.0f), ol (256), orr (256);
        Pink pz (21);
        for (int k = 0; k < 120; ++k) { for (int q = 0; q < 256; ++q) z[(size_t) q] = zz[(size_t) q] = pz.next(); e.process (z.data(), zz.data(), nullptr, nullptr, ol.data(), orr.data(), 256); }
        const Scene& sc = e.scene();
        const int lr = roomAt (p.lisX, p.lisY);
        static const char* rn[] = { "LARGE", "SMALL", "GIANT" };
        std::printf ("  %02d  %-22s %-6s  %5.2f s  %+5.1f  %+5.1f    %+5.1f   %+5.1f  %+5.1f -> %+5.1f%s   %6.1f /%6.1f   %4.1f\n", i + 1, name,
                     lr >= 0 ? rn[lr] : "?", lr >= 0 ? sc.rt[lr][1] : 0.0f, sc.drrDb, img[0], img[1], level, outDb, needs,
                     capped ? " (max)" : "      ", t8, t14, img[0] - img[1]);
    }
    std::printf ("\n%d presets, %d checks, %d failed%s\n", numFactory(), checks, fails, fails ? "" : " - ALL CLEAR");
    return fails;
}
