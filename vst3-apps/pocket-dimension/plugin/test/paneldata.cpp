/*  pdpanel - what the panel's test page is fed, from the engine itself: the parameter table with the engine's own texts,
    the factory sounds, the ways, and meter frames of real notes.

      pdpanel > panel-data.json                                                                                    */
#include "Engine.h"
#include <cstdio>
#include <memory>
#include <vector>
#include <cmath>
using namespace pd;

static void str (const char* s) { std::putchar ('"'); for (; *s; ++s) { if (*s == '"' || *s == '\\') std::putchar ('\\'); std::putchar (*s); } std::putchar ('"'); }
struct Hit { double at; int note; float vel; double len; };
struct Scene { const char* name; const char* sound; double bpm; bool roll; int zip; int land; double from; int frames; std::vector<Hit> hits; };

//  pdpanel groups: three sounds of every group, a short phrase each, shut half and open: the frames of test/groups.js
static void frame (const Meter& m, double beat, double bpm, bool roll, float pk, double grid, std::vector<std::pair<int, float>>& was, double wasBeat, bool first)
{
    std::printf ("%s{\"pk\":%.3f,\"dry\":%.4f,\"echo\":%.4f,\"space\":%.4f,\"bend\":0,\"wheel\":0,\"roll\":%s,\"bpm\":%g,\"beat\":%.3f,\"bar\":4,\"ev\":[", first ? "" : ",\n", pk, m.dry, m.echo, m.space, roll ? "true" : "false", bpm, beat);
    std::vector<std::pair<int, float>> w2;
    for (int i = 0; i < m.numEvents; ++i)
    {
        const EventView& v = m.ev[i]; double left = -1;
        if (grid > 0) for (auto& z : was) if (z.first == v.id && v.t > z.second + 1e-5f) left = std::max (0.0, std::round ((beat + (1.0 - v.t) * (beat - wasBeat) / (v.t - z.second)) / grid) * grid - beat);
        std::printf ("%s[%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.4f,%.3f,%.3f]", i ? "," : "", v.id, v.note, v.held ? 1 : 0, v.t, v.pitch, v.colour, v.place, v.away, v.level, v.thrown, left); w2.push_back ({ v.id, v.t });
    }
    std::printf ("]}"); was.swap (w2);
}
static int groups ()
{
    const auto& all = sounds (); static const double BARS[] = { 0, 1, 4, 8, 16, 32 }; bool firstS = true; std::printf ("[");
    for (int g = 0; g < 10; ++g) for (int pick : { 0, 4, 7 }) for (int zip : { 0, 100 })
    {
        const int ix = g * 10 + pick; auto q = std::make_unique<Engine> (); q->prepare (48000, 256); q->loadSound (ix); q->setParam (P_zip, (float) zip);
        std::printf ("%s\n{\"group\":\"%s\",\"sound\":%d,\"zip\":%d,\"frames\":[", firstS ? "" : ",", all[ix].group, ix, zip); firstS = false;
        const double bpm = 126, gap = g == 0 || g == 4 || g == 9 ? .30 : .52, hold = g == 0 ? .25 : g == 7 || g == 8 ? 3 : 1.2; const int notes[6] = { 60, 67, 55, 72, 63, 48 }; const double grid = BARS[(int) q->getParam (P_land)];
        double beat = 0, wb = 0; float L[160], R[160], pk = 0; std::vector<std::pair<int, float>> was; bool first = true;
        for (int tick = 0; tick < 5 * 300; ++tick)
        {
            const double now = tick * 160 / 48000.0; q->setTransport ({ bpm, beat, true, 4 });
            for (int i = 0; i < 6; ++i) { const double a = .05 + i * gap; if (a >= now && a < now + 160 / 48000.0) q->noteOn (notes[i], .85f - .06f * i); if (a + hold >= now && a + hold < now + 160 / 48000.0) q->noteOff (notes[i]); }
            q->process (L, R, 160); beat += 160 / 48000.0 * bpm / 60; for (int i = 0; i < 160; ++i) pk = std::max (pk, std::max (std::fabs (L[i]), std::fabs (R[i])));
            if (tick % 10 != 9) continue; Meter m; q->meter (m); frame (m, beat, bpm, true, pk, grid, was, wb, first); wb = beat; first = false; pk = 0;
        }
        std::printf ("]}");
    }
    std::printf ("]\n"); return 0;
}

//  pdpanel film <sound> <file.wav> [bpm seconds "at,note,velocity,length;..."]: a phrase (of 20 s, if none is given) on one sound: the sound as a file, the frames on the way out (test/film.js)
static int film (const char* name, const char* file, double bpm, double secs, const char* phrase)
{
    const auto& all = sounds (); int ix = -1; for (size_t i = 0; i < all.size (); ++i) if (! std::strcmp (all[i].name, name)) ix = (int) i;
    if (ix < 0) return 1;
    auto q = std::make_unique<Engine> (); q->prepare (48000, 256); q->loadSound (ix); q->setParam (P_zip, 20);
    static const double BARS[] = { 0, 1, 4, 8, 16, 32 }; const double grid = BARS[(int) q->getParam (P_land)]; std::vector<Hit> H = { { .3, 60, .8f, 1.6 }, { 2.4, 67, .7f, 1.4 }, { 4.3, 55, .85f, 1.6 }, { 6.0, 72, .6f, 1 }, { 7.0, 63, .7f, 1 }, { 8.0, 65, .75f, 2 }, { 8.02, 58, .7f, 2 }, { 10.6, 48, .9f, 2 }, { 12.6, 70, .6f, .8 }, { 13.4, 67, .7f, .8 }, { 14.2, 60, .8f, 2.4 }, { 14.22, 51, .7f, 2.4 } };
    if (phrase) { H.clear (); for (const char* p = phrase; p && *p; p = std::strchr (p, ';') ? std::strchr (p, ';') + 1 : nullptr) { double a, l; float v; int n; if (std::sscanf (p, "%lf,%d,%f,%lf", &a, &n, &v, &l) == 4) H.push_back ({ a, n, v, l }); } }
    std::vector<short> out; double beat = 0, wb = 0; float L[160], R[160], pk = 0; std::vector<std::pair<int, float>> was; bool first = true; std::printf ("{\"sound\":%d,\"zip\":20,\"frames\":[", ix);
    for (int tick = 0; tick < (int) (secs * 300); ++tick)
    {
        const double now = tick * 160 / 48000.0, end = now + 160 / 48000.0; q->setTransport ({ bpm, beat, true, 4 });
        for (const auto& h : H) { if (h.at >= now && h.at < end) q->noteOn (h.note, h.vel); if (h.at + h.len >= now && h.at + h.len < end) q->noteOff (h.note); }
        q->process (L, R, 160); beat += 160 / 48000.0 * bpm / 60; const float f = (float) std::min (1.0, (secs - now) / (phrase ? .12 : 1.5));
        for (int i = 0; i < 160; ++i) { pk = std::max (pk, std::max (std::fabs (L[i]), std::fabs (R[i]))); for (float v : { L[i], R[i] }) out.push_back ((short) std::lrint (std::max (-1.f, std::min (1.f, v * f)) * 32767)); }
        if (tick % 10 != 9) continue; Meter m; q->meter (m); frame (m, beat, bpm, true, pk, grid, was, wb, first); wb = beat; first = false; pk = 0;
    }
    std::printf ("]}\n");
    FILE* w = std::fopen (file, "wb"); if (! w) return 2; const unsigned n = (unsigned) out.size () * 2; const unsigned h[] = { 0x46464952, 36 + n, 0x45564157, 0x20746d66, 16, 0x00020001, 48000, 192000, 0x00100004, 0x61746164, n };
    std::fwrite (h, 1, sizeof h, w); std::fwrite (out.data (), 1, n, w); std::fclose (w); return 0;
}

int main (int argc, char** argv)
{
    if (argc > 3) return film (argv[2], argv[3], argc > 4 ? std::atof (argv[4]) : 112, argc > 5 ? std::atof (argv[5]) : 20, argc > 6 ? argv[6] : nullptr);
    if (argc > 1) return groups ();
    const Spec* sp = specs ();
    std::printf ("{\"params\":[");
    for (int i = 0; i < NUM_PARAMS; ++i)
    {
        const Spec& s = sp[i];
        std::printf ("%s\n{\"id\":", i ? "," : ""); str (s.id);
        std::printf (",\"name\":"); str (s.name); std::printf (",\"group\":"); str (s.group); std::printf (",\"unit\":"); str (s.unit); std::printf (",\"hint\":"); str (s.hint);
        if (s.choices[0]) { std::printf (",\"choices\":"); str (s.choices); }
        std::printf (",\"kind\":%d,\"lo\":%.9g,\"hi\":%.9g,\"def\":%.9g,\"stage\":%d,\"fmt\":[", (int) s.kind, s.lo, s.hi, s.def, s.stage ? 1 : 0);
        for (int k = 0; k <= 8; ++k) { const float n = k / 8.f, v = fromNorm (i, n); std::printf ("%s[%.9g,%.9g,", k ? "," : "", n, v); str (formatParam (i, v).c_str ()); std::printf ("]"); }
        std::printf ("]}");
    }
    std::printf ("],\n\"factory\":[");
    Engine e; const auto& all = sounds ();
    for (size_t i = 0; i < all.size (); ++i)
    {
        std::printf ("%s\n{\"name\":", i ? "," : ""); str (all[i].name); std::printf (",\"group\":"); str (all[i].group); std::printf (",\"about\":"); str (all[i].text);
        e.loadSound ((int) i); std::printf (",\"v\":{"); bool first = true;
        for (int p = 0; p < NUM_PARAMS; ++p) if (e.getParam (p) != sp[p].def && p != P_volume) { std::printf ("%s\"%s\":%.6g", first ? "" : ",", sp[p].id, e.getParam (p)); first = false; }
        std::printf ("},\"ways\":[");
        for (int c = 0; c < NUM_CURVES; ++c)
        {
            CurvePoint pt[MAX_POINTS]; const int n = e.getCurve (c, pt); std::printf ("%s{\"pts\":[", c ? "," : "");
            for (int k = 0; k < n; ++k) std::printf ("%s[%.4g,%.4g]", k ? "," : "", pt[k].t, pt[k].v);
            std::printf ("],\"tab\":["); for (int k = 0; k <= 128; ++k) std::printf ("%s%.3f", k ? "," : "", e.curveAt (c, k / 128.f)); std::printf ("]}");
        }
        std::printf ("]}");
    }
    //  each shape as it is, for a stand-in that has to answer a change of shape
    std::printf ("],\n\"shapes\":[");
    e.loadSound (0); e.setParam (P_pbend, 0);
    for (int s = 0; s < 8; ++s) { e.setParam (P_pshp, (float) s); std::printf ("%s[", s ? "," : ""); for (int k = 0; k <= 128; ++k) std::printf ("%s%.3f", k ? "," : "", e.curveAt (C_PITCH, k / 128.f)); std::printf ("]"); }

    std::printf ("],\n\"scenes\":{");
    const std::vector<Scene> scenes = {
        { "one",    "",           128, true,  0,    2, 0.35, 24, { { 0.02, 60, .9f, 2 } } },
        { "crowd",  "OPEN SEAM",  132, true,  0,    1, 0.8,  40, { { 0, 60, .9f, .3 }, { .23, 67, .7f, .3 }, { .45, 55, .8f, .3 }, { .68, 72, .6f, .3 }, { .8, 63, .9f, .3 }, { 1.0, 48, .9f, .3 }, { 1.2, 76, .7f, .3 }, { 1.45, 58, .8f, .3 }, { 1.7, 65, .8f, .3 } } },
        { "open",   "",           120, true,  100,  3, 1.6,  40, { { 0, 60, .9f, 3 }, { .5, 67, .8f, 3 }, { 1.0, 53, .8f, 3 }, { 1.5, 71, .7f, 3 }, { 2.0, 64, .8f, 2 }, { 2.3, 50, .7f, 2 } } },
        { "shut",   "",           120, true,  -100, 1, 0.12, 24, { { 0, 60, .9f, .2 }, { .12, 64, .8f, .2 }, { .25, 55, .9f, .2 }, { .4, 62, .9f, .2 }, { .55, 59, .9f, .2 } } },
    };
    bool firstScene = true;
    for (const auto& sc : scenes)
    {
        auto q = std::make_unique<Engine> (); int ix = 0; for (size_t i = 0; i < all.size (); ++i) if (! std::strcmp (all[i].name, sc.sound)) ix = (int) i;
        if (! ix) { const char* want = ! std::strcmp (sc.name, "one") ? "FALLING" : ! std::strcmp (sc.name, "open") ? "TURNING" : ! std::strcmp (sc.name, "shut") ? "SHORT" : "DENSE"; for (size_t i = 0; i < all.size (); ++i) if (! std::strcmp (all[i].group, want)) { ix = (int) i; break; } }
        q->prepare (48000, 256); q->loadSound (ix); q->setParam (P_zip, (float) sc.zip); q->setParam (P_land, (float) sc.land);
        std::printf ("%s\n\"%s\":{\"sound\":%d,\"zip\":%d,\"land\":%d,\"frames\":[", firstScene ? "" : ",", sc.name, ix, sc.zip, sc.land); firstScene = false;
        double beat = 0; float L[160], R[160], pk = 0; int sent = 0; const double grid = sc.land == 1 ? 1 : sc.land == 2 ? 4 : 8;
        struct Was { int id; float t; double beat; }; std::vector<Was> was;
        for (int tick = 0; sent < sc.frames; ++tick)
        {
            const double now = tick * 160 / 48000.0;
            q->setTransport ({ sc.bpm, beat, sc.roll, 4 });
            for (const auto& h : sc.hits) { if (h.at >= now && h.at < now + 160 / 48000.0) q->noteOn (h.note, h.vel); if (h.at + h.len >= now && h.at + h.len < now + 160 / 48000.0) q->noteOff (h.note); }
            q->process (L, R, 160); beat += 160 / 48000.0 * sc.bpm / 60;
            for (int i = 0; i < 160; ++i) pk = std::max (pk, std::max (std::fabs (L[i]), std::fabs (R[i])));
            if (tick % 10 != 9) continue;                       // 30 times a second
            Meter m; q->meter (m); std::vector<Was> w2;
            if (now >= sc.from)
            {
                std::printf ("%s\n{\"pk\":%.4f,\"dry\":%.5f,\"echo\":%.5f,\"space\":%.5f,\"bend\":0,\"wheel\":0,\"roll\":%s,\"bpm\":%g,\"beat\":%.4f,\"bar\":4,\"ev\":[", sent ? "," : "", pk, m.dry, m.echo, m.space, sc.roll ? "true" : "false", sc.bpm, beat);
                for (int i = 0; i < m.numEvents; ++i)
                {
                    const EventView& v = m.ev[i]; double left = -1;
                    for (const auto& z : was) if (z.id == v.id && v.t > z.t + 1e-5f) { const double end = beat + (1.0 - v.t) * (beat - z.beat) / (v.t - z.t); left = std::max (0.0, std::round (end / grid) * grid - beat); }
                    std::printf ("%s[%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.5f,%.3f,%.3f]", i ? "," : "", v.id, v.note, v.held ? 1 : 0, v.t, v.pitch, v.colour, v.place, v.away, v.level, v.thrown, left);
                }
                std::printf ("]}"); ++sent;
            }
            for (int i = 0; i < m.numEvents; ++i) w2.push_back ({ m.ev[i].id, m.ev[i].t, beat }); was.swap (w2); pk = 0;
        }
        std::printf ("]}");
    }
    std::printf ("}}\n");
    return 0;
}
