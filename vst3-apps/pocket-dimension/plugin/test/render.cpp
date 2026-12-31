/*  pdrender levels            loudness of every sound, for tools/level.py
    pdrender groups <dir>      one WAV per group with its ten sounds, and ORDER.txt
    pdrender features <dir>    FAMILY, RIFT and STRETCH, one file each
    pdrender arrange <dir>     three arrangements of the new sounds
    pdrender one <i> <file>    the single event with its own throw
    pdrender pieces <dir>      two arrangements at 145 and a slow one                */
#include "Engine.h"
#include "loudness.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <functional>
using namespace pd;
static const double SR = 48000;
struct Ev { double beat; int note; float vel; double dur; };
struct St { std::vector<float> L, R; void size (size_t n) { L.assign (n, 0); R.assign (n, 0); } };

static void wav (const std::string& file, const St& s)
{
    FILE* f = std::fopen (file.c_str(), "wb"); if (! f) { std::printf ("cannot write %s\n", file.c_str()); std::exit (1); }
    const uint32_t n = (uint32_t) s.L.size(), by = n * 6; auto u4 = [&] (uint32_t v) { std::fwrite (&v, 4, 1, f); }; auto u2 = [&] (uint16_t v) { std::fwrite (&v, 2, 1, f); };
    std::fwrite ("RIFF", 1, 4, f); u4 (36 + by); std::fwrite ("WAVEfmt ", 1, 8, f); u4 (16); u2 (1); u2 (2); u4 ((uint32_t) SR); u4 ((uint32_t) SR * 6); u2 (6); u2 (24); std::fwrite ("data", 1, 4, f); u4 (by);
    std::vector<unsigned char> o; o.reserve (by);
    for (uint32_t i = 0; i < n; ++i) for (float x : { s.L[i], s.R[i] }) { const int v = (int) std::lrint (clampf (x, -1, 1) * 8388607.0); o.push_back (v & 255); o.push_back ((v >> 8) & 255); o.push_back ((v >> 16) & 255); }
    std::fwrite (o.data(), 1, o.size(), f); std::fclose (f);
}
//  one engine, one sound, a list of events in beats
static St play (int sound, std::vector<Ev> ev, double seconds, double bpm, const char* more = "", double beat0 = 0)
{
    auto e = std::make_unique<Engine>(); e->prepare (SR, 512); e->loadSound (sound); if (! e->loadValues (more)) std::printf ("bad values: %s\n", more); if (const char* q = std::getenv ("PD_MORE")) e->loadValues (q);
    St s; s.size ((size_t) (seconds * SR)); struct Q { long at; int note; float vel; bool on; }; std::vector<Q> q;
    for (auto& v : ev) { q.push_back ({ std::lround (v.beat * 60 / bpm * SR), v.note, v.vel, true }); q.push_back ({ std::lround ((v.beat + v.dur) * 60 / bpm * SR), v.note, 0, false }); }
    std::stable_sort (q.begin(), q.end(), [] (const Q& a, const Q& b) { return a.at != b.at ? a.at < b.at : a.on < b.on; });
    size_t k = 0; const long N = (long) s.L.size(); long i = 0;
    while (i < N) {
        Transport t; t.bpm = bpm; t.playing = true; t.ppq = beat0 + i / SR * bpm / 60; e->setTransport (t);          // first: a note asks where the line is
        while (k < q.size() && q[k].at <= i) { if (q[k].on) e->noteOn (q[k].note, q[k].vel); else e->noteOff (q[k].note); ++k; }
        long to = std::min (N, (i / 256 + 1) * 256); if (k < q.size()) to = std::min (to, q[k].at);
        e->process (&s.L[i], &s.R[i], (int) (to - i)); i = to;
    }
    return s;
}
static void mix (St& a, const St& b, double at, float g) { const size_t o = (size_t) (at * SR); for (size_t i = 0; i < b.L.size() && i + o < a.L.size(); ++i) { a.L[i + o] += g * b.L[i]; a.R[i + o] += g * b.R[i]; } }
static double evSeconds (int i)
{
    static const struct { const char* n; double s; } D[] = { { "NEAR MISS", 1.2 }, { "LONG SLANT", 2.6 }, { "UNDRAWN", 4.2 }, { "OBLIQUE", 2.6 }, { "PRESSED", 1.8 }, { "REMAINDER", 4.0 }, { "MEETING POINT", 2.8 }, { "HELD APART", 7 }, { "SLOW DEGREES", 11 }, { "INWARD", 1.4 }, { "BY STEPS", 2.4 }, { "LOSS OF SCALE", 3.2 } };
    for (auto& d : D) if (! std::strcmp (d.n, sounds()[i].name)) return d.s; const std::string g = sounds()[i].group;
    return g == "SHORT" ? 1.4 : g == "SLOW" ? 11 : g == "SUSPENDED" ? 8 : g == "SPARSE" ? 4.6 : 4.2;
}
static int find (const char* n) { for (size_t i = 0; i < sounds().size(); ++i) if (std::string (sounds()[i].name) == n) return (int) i; std::printf ("no sound %s\n", n); std::exit (1); }

static St kickBass (double beats, double bpm, std::function<bool (int)> on, std::function<int (int)> bassNote)
{
    St s; s.size ((size_t) (beats * 60 / bpm * SR)); const double sb = 60 / bpm;
    for (int b = 0; b < (int) beats; ++b) if (on (b)) {
        size_t at = (size_t) (b * sb * SR); double ph = 0; float lp = 0;
        for (int i = 0; i < (int) (0.26 * SR) && at + i < s.L.size(); ++i) { const double t = i / SR, f = 47 + 210 * std::exp (-t * 55) + 1500 * std::exp (-t * 420); ph += f / SR;
            const float x = (float) (std::sin (6.283185307 * ph) * std::min (1.0, t * 4000) * (t < 0.1 ? 1 : std::exp (-(t - 0.1) * 30))) * 0.46f; s.L[at + i] += x; s.R[at + i] += x; }
        for (int k = 1; k < 4; ++k) { at = (size_t) ((b + k * 0.25) * sb * SR); const double f = 440 * std::pow (2, (bassNote (b) - 69) / 12.0); double p = 0; float z[3] = {}; (void) lp;
            for (int i = 0; i < (int) (sb * 0.23 * SR) && at + i < s.L.size(); ++i) { const double t = i / SR; p += f / SR; p -= std::floor (p); float saw = 0; for (int h = 1; h < 24; ++h) saw += (float) (std::sin (6.283185307 * h * p) / h);
                const float c = (float) (0.012 + 0.16 * std::exp (-t * 45)); float y = saw; for (float& q : z) { q += c * (y - q); y = q; }
                const float x = y * 0.20f * (float) (std::min (1.0, t * 900) * std::min (1.0, (sb * 0.23 - t) * 300)); s.L[at + i] += x; s.R[at + i] += x; } }
    }
    return s;
}
static void finish (St& s) { float p = 0; for (size_t i = 0; i < s.L.size(); ++i) p = std::max (p, std::max (std::fabs (s.L[i]), std::fabs (s.R[i]))); const float g = p > 0.95f ? 0.95f / p : 1; const size_t f = (size_t) (SR * 0.5), N = s.L.size();
    for (size_t i = 0; i < N; ++i) { const float e = g * (i + f > N ? (float) (N - i) / f : 1); s.L[i] *= e; s.R[i] *= e; } std::printf ("  peak %.2f\n", p); }

static void fadeEnd (St& s, double sec) { const size_t n = s.L.size(), f = (size_t) (sec * SR); for (size_t i = n - f; i < n; ++i) { const float e = smooth01 ((float) (n - i) / f); s.L[i] *= e; s.R[i] *= e; } }
//  one file per group: its ten sounds one after the other, C3 first; the order and the times go into a text file
static void groups (const std::string& dir)
{
    static const char* G[10] = { "SHORT", "FALLING", "RISING", "TURNING", "DENSE", "SPARSE", "LANDING", "SUSPENDED", "SLOW", "PULSED" }; FILE* f = std::fopen ((dir + "/ORDER.txt").c_str(), "wb");
    std::fprintf (f, "Pocket Dimension, stage 2: the order in each group file, with the time each sound starts.\r\nEach sound: first its own key C3, then one or more relatives on other keys.\r\n");
    for (int g = 0; g < 10; ++g) {
        std::vector<St> part; std::vector<int> ix; for (int i = 0; i < (int) sounds().size(); ++i) if (std::string (sounds()[i].group) == G[g]) {
            std::vector<Ev> e; double sec; const std::string q = G[g];
            if (q == "SHORT") { e = { { 0, 60, .9f, .2 }, { 2, 60, .7f, .2 }, { 3.5, 64, .85f, .2 }, { 5, 55, .9f, .2 }, { 5.75, 57, .7f, .2 }, { 7, 67, .8f, .2 } }; sec = 4.6; }
            else if (q == "RISING" || q == "LANDING") { e = { { 0.3, 60, .85f, 6 }, { 8.3, 55, .85f, 6 } }; sec = 8.4; }
            else if (q == "SPARSE") { e = { { 0, 60, .85f, 1 }, { 10, 66, .85f, 1 } }; sec = 8.8; }
            else if (q == "SUSPENDED") { e = { { 0, 60, .8f, 20 }, { 9, 67, .7f, 11 } }; sec = 11; }
            else if (q == "SLOW") { e = { { 0, 60, .85f, 20 } }; sec = 11; }
            else { e = { { 0, 60, .85f, 1 }, { 8, 57, .85f, 1 }, { 12, 65, .75f, 1 } }; sec = 8.4; }
            part.push_back (play (i, e, sec, 145)); fadeEnd (part.back(), 0.8); ix.push_back (i); }
        double all = 0; for (auto& p : part) all += p.L.size() / SR + 0.35; St o; o.size ((size_t) ((all + 0.2) * SR)); double at = 0; std::fprintf (f, "\r\n%02d %s\r\n", g + 1, G[g]);
        for (size_t k = 0; k < part.size(); ++k) { mix (o, part[k], at, 1); std::fprintf (f, "  %2d  %d:%02d  %-20s %s\r\n", (int) k + 1, (int) at / 60, (int) at % 60, sounds()[ix[k]].name, sounds()[ix[k]].text); at += part[k].L.size() / SR + 0.35; }
        char nm[300]; std::snprintf (nm, sizeof nm, "%s/%02d %s - ten sounds.wav", dir.c_str(), g + 1, G[g]); std::printf ("%s", nm); finish (o); wav (nm, o);
    }
    std::fclose (f);
}
//  what is new in stage 2, one at a time
static void features (const std::string& dir)
{
    const double bpm = 145, sb = 60 / bpm;
    {   St a; a.size ((size_t) (3 * 13.2 * SR)); int part = 0; for (const char* k : { "kinship=12", "kinship=40", "kinship=95" }) { std::vector<Ev> e; const int n[10] = { 60, 60, 61, 62, 63, 64, 65, 67, 69, 72 }; for (int i = 0; i < 10; ++i) e.push_back ({ i * 3.0, n[i], .85f, 1 }); St p = play (find ("LET DOWN"), e, 13, bpm, k); fadeEnd (p, .5); mix (a, p, 13.2 * part++, 1); } std::printf ("family"); finish (a); wav (dir + "/11 FAMILY - the same ten keys at KINSHIP 12, 40, 95.wav", a); }
    {   St a; a.size ((size_t) (33 * sb * SR)); mix (a, kickBass (32, bpm, [] (int b) { return b != 15 && b != 31; }, [] (int b) { return b / 8 == 3 ? 31 : 33; }), 0, 1);
        mix (a, play (find ("NEAR MISS"), { { 0.75, 60, .9f, .2 }, { 6.5, 64, .9f, .2 }, { 9, 57, .9f, .2 }, { 14, 60, .9f, .2 } }, 32 * sb, bpm, "rift=95 dtail=45 ddry=20 lowcut=180"), 0, 1); mix (a, play (find ("PRESSED"), { { 16.5, 60, .9f, .5 }, { 21.5, 55, .9f, .5 }, { 24.5, 62, .9f, .5 }, { 28.5, 60, 1, .5 } }, 32 * sb, bpm, "rift=95 dtail=45 ddry=20 lowcut=180"), 0, 1); std::printf ("rift"); finish (a); wav (dir + "/12 RIFT - each event swells back into the next bar, over kick and bass.wav", a); }
    {   St a; a.size ((size_t) (77 * SR)); double at = 0; struct { const char* v; double s; } q[] = { { "stretch=1", 4.5 }, { "stretch=4", 10 }, { "stretch=16", 24 }, { "stretch=64", 37 } }; for (auto& x : q) { St p = play (find ("LOSS OF SCALE"), { { 0, 60, .85f, 1 } }, x.s, bpm, x.v); fadeEnd (p, 1.2); mix (a, p, at, 1); at += x.s + .3; } std::printf ("stretch"); finish (a); wav (dir + "/13 STRETCH - one sound at x1, x4, x16, x64 (the last two cut off).wav", a); }
}
//  arrangements with the new sounds
static void arrange (const std::string& dir)
{
    auto S = [] (St& a, const char* n, std::vector<Ev> e, double sec, double bpm, const char* v, float g) { mix (a, play (find (n), e, sec, bpm, v), 0, g); };
    {   const double bpm = 145, sb = 60 / bpm, T = 68 * sb; St a; a.size ((size_t) (T * SR)); const char* dk = "ddry=35 dtail=70 lowcut=180";
        mix (a, kickBass (64, bpm, [] (int b) { return (b >= 4 && b < 28) || (b >= 36 && b < 63); }, [] (int b) { return (b / 8) % 4 == 3 ? 31 : 33; }), 0, 1);
        S (a, "DRAWN TIGHT", { { 0.2, 57, .9f, 4 }, { 32.2, 57, .95f, 4 } }, T, bpm, "dtail=50", 1.f); S (a, "HALF PRESENT", { { 8, 57, .8f, 1 }, { 12, 60, .75f, 1 }, { 40, 57, .8f, 1 }, { 44, 64, .8f, 1 }, { 56, 57, .8f, 1 } }, T, bpm, dk, .75f);
        S (a, "COMPACT", { { 6.75, 60, .9f, .2 }, { 7.25, 62, .7f, .2 }, { 14.5, 60, .9f, .2 }, { 14.75, 65, .7f, .2 }, { 15.25, 57, .9f, .2 }, { 22.75, 60, .9f, .2 }, { 38.5, 62, .8f, .2 }, { 38.75, 60, .9f, .2 }, { 46.5, 67, .9f, .2 }, { 47.25, 60, .9f, .2 }, { 54.75, 57, .9f, .2 } }, T, bpm, dk, .8f);
        S (a, "UNEVEN DESCENT", { { 16, 57, .85f, 1 }, { 48, 52, .9f, 1 } }, T, bpm, dk, .8f); S (a, "GATHERED", { { 24.5, 57, .9f, 8 }, { 56.5, 57, .9f, 8 } }, T, bpm, "dtail=30", .9f); S (a, "LEFT OVER", { { 10.5, 64, .7f, 1 }, { 19.5, 69, .7f, 1 }, { 42.5, 60, .7f, 1 }, { 51, 72, .7f, 1 } }, T, bpm, dk, .7f); S (a, "RESOLVED", { { 44.3, 57, .8f, 3 }, { 60.3, 57, .9f, 3 } }, T, bpm, "dtail=40", .8f); S (a, "REMAINDER", { { 28, 57, .8f, 1 }, { 64, 57, .8f, 1 } }, T, bpm, "", .8f);
        std::printf ("arrangement 1"); finish (a); wav (dir + "/21 arrangement 145 with kick and bass.wav", a); }
    {   const double bpm = 140, sb = 60 / bpm, T = 68 * sb; St a; a.size ((size_t) (T * SR));
        mix (a, kickBass (64, bpm, [] (int b) { return b >= 8 && (b % 8 == 0 || b % 8 == 5) && (b < 32 || b >= 40); }, [] (int) { return 28; }), 0, 1.05f);
        S (a, "DEPTH", { { 0, 55, .8f, 31 }, { 32, 52, .8f, 31 } }, T, bpm, "dtail=30", .55f); S (a, "HELD DOWN", { { 12, 60, .95f, 1 }, { 28, 55, .95f, 1 }, { 44, 60, .95f, 1 }, { 60, 52, .95f, 1 } }, T, bpm, "", .9f); S (a, "BLUNT MATTER", { { 20, 60, .9f, 1 }, { 52, 57, .9f, 1 } }, T, bpm, "", .85f); S (a, "THREE APPROACHES", { { 4.3, 55, .9f, 3 }, { 36.3, 55, .95f, 3 } }, T, bpm, "", .85f);
        S (a, "AT INTERVALS", { { 16, 60, .8f, 1 }, { 48, 64, .8f, 1 } }, T, bpm, "", .7f); S (a, "UNDER DIVISION", { { 26, 60, .8f, 1 }, { 42, 55, .8f, 1 }, { 58, 60, .8f, 1 } }, T, bpm, "", .7f); S (a, "SMALL REMAIN", { { 10.5, 60, .7f, .2 }, { 11.25, 63, .6f, .2 }, { 18.5, 57, .7f, .2 }, { 23.5, 65, .6f, .2 }, { 46.5, 60, .7f, .2 }, { 47.25, 68, .6f, .2 }, { 55.5, 62, .7f, .2 } }, T, bpm, "", .7f);
        std::printf ("arrangement 2"); finish (a); wav (dir + "/22 arrangement half-time, dark.wav", a); }
    {   const double T = 62; St a; a.size ((size_t) (T * SR)); S (a, "STILL OPEN", { { 0, 48, .7f, 26 }, { 24, 43, .7f, 30 } }, T, 60, "", .5f); S (a, "GRADUAL", { { 6, 60, .8f, 1 }, { 34, 57, .8f, 1 } }, T, 60, "", .75f); S (a, "THREE PHASES", { { 17, 55, .8f, 1 } }, T, 60, "", .6f); S (a, "NOT MANY", { { 4, 60, .6f, 1 }, { 14, 65, .6f, 1 }, { 29, 57, .6f, 1 }, { 45, 62, .6f, 1 } }, T, 60, "", .55f);
        S (a, "RETURN OF THE SAME", { { 26, 55, .7f, 1 }, { 46, 48, .75f, 1 } }, T, 60, "", .6f); S (a, "LOSS OF SCALE", { { 40, 60, .8f, 1 } }, T, 60, "stretch=3", .7f); S (a, "DISTANT PRESSURE", { { 48, 60, .8f, 1 } }, T, 60, "", .5f); fadeEnd (a, 5); std::printf ("arrangement 3"); finish (a); wav (dir + "/23 arrangement slow, without drums.wav", a); }
}
static void pieces (const std::string& dir)
{
    const double bpm = 145, sb = 60 / bpm;
    {   // one: space around a steady kick and bass, eight bars and a break
        St a; a.size ((size_t) (56 * sb * SR));
        mix (a, kickBass (52, bpm, [] (int b) { return b >= 4 && (b < 20 || b >= 28) && b != 51; }, [] (int b) { return (b / 8) % 4 == 3 ? 31 : 33; }), 0, 1);
        const char* dk = "ddry=35 dtail=70 lowcut=180";
        mix (a, play (find ("LOSS OF SCALE"), { { 0, 45, .9f, 1 }, { 28, 45, .9f, 1 } }, 54 * sb, bpm, dk), 0, 1.08f);
        mix (a, play (find ("NEAR MISS"), { { 6.75, 57, .8f, .2 }, { 9.5, 64, .6f, .2 }, { 14.75, 57, .9f, .2 }, { 15.25, 60, .7f, .2 }, { 17.5, 52, .8f, .2 }, { 30.75, 57, .9f, .2 }, { 33.5, 64, .7f, .2 }, { 38.75, 69, .8f, .2 }, { 39.25, 57, .7f, .2 }, { 46.75, 57, .9f, .2 }, { 47.5, 52, .8f, .2 } }, 54 * sb, bpm, dk), 0, 0.96f);
        mix (a, play (find ("BY STEPS"), { { 8, 45, .8f, 1 }, { 16, 48, .8f, 1 }, { 32, 45, .85f, 1 }, { 40, 40, .85f, 1 }, { 44, 52, .8f, 1 } }, 54 * sb, bpm, dk), 0, 0.79f);
        mix (a, play (find ("UNDRAWN"), { { 20, 57, .9f, 8 } }, 54 * sb, bpm, ""), 0, 1.31f);
        mix (a, play (find ("REMAINDER"), { { 18.5, 69, .8f, 1 }, { 22, 57, .8f, 1 }, { 25, 64, .7f, 1 }, { 36, 69, .7f, 1 }, { 42.5, 60, .7f, 1 } }, 54 * sb, bpm, dk), 0, 0.88f);
        mix (a, play (find ("INWARD"), { { 11, 57, .8f, .4 }, { 19, 60, .8f, .4 }, { 35, 57, .8f, .4 }, { 43, 64, .8f, .4 }, { 51, 57, .9f, .4 } }, 54 * sb, bpm, dk), 0, 0.88f);
        std::printf ("piece 1"); finish (a); wav (dir + "/A1 arrangement 145 - open.wav", a);
    }
    {   // two: denser, falling and turning, the landing carries the change
        St a; a.size ((size_t) (56 * sb * SR));
        mix (a, kickBass (52, bpm, [] (int b) { return b < 24 || (b >= 32 && b < 48); }, [] (int b) { return b % 8 == 7 ? 36 : 29; }), 0, 1);
        const char* dk = "ddry=45 dtail=75 lowcut=200";
        mix (a, play (find ("OBLIQUE"), { { 2.5, 53, .85f, 1 }, { 10.5, 56, .8f, 1 }, { 18.5, 48, .9f, 1 }, { 34.5, 53, .85f, 1 }, { 42.5, 60, .85f, 1 } }, 54 * sb, bpm, dk), 0, 0.91f);
        mix (a, play (find ("PRESSED"), { { 6, 41, .9f, .5 }, { 14, 44, .9f, .5 }, { 15.5, 41, .7f, .5 }, { 22, 41, .9f, .5 }, { 38, 41, .9f, .5 }, { 39.5, 48, .7f, .5 }, { 46, 36, 1, .5 } }, 54 * sb, bpm, dk), 0, 0.88f);
        mix (a, play (find ("LONG SLANT"), { { 12, 53, .8f, 2 }, { 24, 53, .9f, 2 }, { 36, 48, .8f, 2 }, { 48, 41, .9f, 2 } }, 56 * sb, bpm, "dtail=60"), 0, 0.96f);
        mix (a, play (find ("MEETING POINT"), { { 4.3, 53, .7f, 2 }, { 28, 53, .9f, 2 }, { 44, 48, .8f, 2 } }, 56 * sb, bpm, "dtail=60"), 0, 1.05f);
        mix (a, play (find ("REMAINDER"), { { 0, 65, .7f, 1 }, { 8.25, 72, .7f, 1 }, { 25, 60, .9f, 1 }, { 27, 77, .7f, 1 }, { 40.75, 65, .7f, 1 }, { 50, 53, .8f, 1 } }, 56 * sb, bpm, dk), 0, 0.88f);
        std::printf ("piece 2"); finish (a); wav (dir + "/A2 arrangement 145 - dense.wav", a);
    }
    {   // three: slow, dark, no drums (free of the beat)
        St a; a.size ((size_t) (44 * SR));
        mix (a, play (find ("SLOW DEGREES"), { { 0, 33, .9f, 1 }, { 14, 28, .9f, 1 }, { 26, 36, .8f, 1 } }, 44, 60, "len=8 volume=0"), 0, .8f);
        mix (a, play (find ("HELD APART"), { { 6, 50, .6f, 14 }, { 13, 57, .55f, 12 }, { 22, 45, .7f, 12 } }, 44, 60), 0, .55f);
        mix (a, play (find ("REMAINDER"), { { 9, 50, .5f, 1 }, { 16.5, 57, .5f, 1 }, { 21, 45, .6f, 1 }, { 29.3, 62, .5f, 1 }, { 35, 38, .6f, 1 } }, 44, 60, "len=3 faraway=45"), 0, .42f);
        mix (a, play (find ("LOSS OF SCALE"), { { 11, 33, .7f, 1 }, { 32, 28, .8f, 1 } }, 44, 60, "len=4.5 faraway=40"), 0, .55f);
        std::printf ("piece 3"); finish (a); wav (dir + "/A3 slow and dark.wav", a);
    }
}
namespace pd { extern bool benchNoAvx; }
int main (int c, char** a)
{
    pd::benchNoAvx = std::getenv ("PD_SSE") != nullptr;
    const std::string m = c > 1 ? a[1] : "";
    if (m == "levels") for (int i = 0; i < (int) sounds().size(); ++i) {
        const Sound& s = sounds()[i]; St r = play (i, { { 0, 60, .8f, std::string (s.group) == "SUSPENDED" ? 14.5 : 6. } }, evSeconds (i) + 1, 145); float p = 0; for (size_t k = 0; k < r.L.size(); ++k) p = std::max (p, std::max (std::fabs (r.L[k]), std::fabs (r.R[k])));
        std::printf ("%d;%s;%.2f;%.3f\n", i, s.name, pdl::loudness (r.L, r.R, SR), p);
    }
    else if (m == "groups" && c > 2) groups (a[2]);
    else if (m == "features" && c > 2) features (a[2]);
    else if (m == "arrange" && c > 2) arrange (a[2]);
    else if (m == "pieces" && c > 2) pieces (a[2]);
    else if (m == "one" && c > 3) { const int i = std::atoi (a[2]); wav (a[3], play (i, { { 0, 60, .8f, 6 } }, evSeconds (i) + 1, 145, c > 4 ? a[4] : "")); }
    else { std::printf ("levels | groups <dir> | features <dir> | arrange <dir> | one <i> <file> [values] | pieces <dir>\n"); return 1; }
    return 0;
}
