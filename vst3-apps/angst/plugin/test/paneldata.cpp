/*  anpanel - what the panel's test page is fed, from the engine itself: the parameter table with the engine's own
    texts, the factory sounds, and meter frames of real notes made by the same code the plug-in uses.

      anpanel > panel-data.json                                                                                 */
#include "Engine.h"
#include "NerveScope.h"
#include "StillShape.h"
#include <cstdio>
#include <string>
#include <vector>
#include <memory>
using namespace an;

static void str (const char* s) { std::putchar ('"'); for (; *s; ++s) { if (*s == '"' || *s == '\\') std::putchar ('\\'); std::putchar (*s); } std::putchar ('"'); }

struct Scene { const char* name; int sound; int note; bool attack; double from; };

int main ()
{
    std::printf ("{\"params\":[");
    for (int i = 0; i < NUM_PARAMS; ++i)
    {
        const Spec& s = SPECS[i];
        std::printf ("%s\n{\"id\":", i ? "," : ""); str (s.id);
        std::printf (",\"name\":"); str (s.name); std::printf (",\"group\":"); str (s.group); std::printf (",\"hint\":"); str (s.hint);
        if (s.choices) { std::printf (",\"choices\":"); str (s.choices); }
        std::printf (",\"kind\":%d,\"lo\":%.9g,\"hi\":%.9g,\"def\":%.9g,\"flags\":%d,\"fmt\":[", s.kind, s.lo, s.hi, s.def, s.flags);
        for (int k = 0; k <= 8; ++k)
        {
            char b[48]; const float n = k / 8.f, v = normToValue (i, n);
            formatValue (i, v, b, 48);
            std::printf ("%s[%.9g,%.9g,", k ? "," : "", n, v); str (b); std::printf ("]");
        }
        std::printf ("]}");
    }
    std::printf ("],\n\"stages\":[");
    for (int r = 0; r <= (int) SPECS[p_lfo1_range].hi; ++r) std::printf ("%s[%.6g,%.6g]", r ? "," : "", lfoHz (r, SPECS[p_lfo1_rate].lo), lfoHz (r, SPECS[p_lfo1_rate].hi));
    std::printf ("],\n\"factory\":[");
    for (int i = 0; i < numPresets (); ++i)
    {
        const Preset& p = preset (i);
        std::printf ("%s\n{\"name\":", i ? "," : ""); str (p.name); std::printf (",\"group\":"); str (p.group); std::printf (",\"about\":"); str (p.about);
        std::printf (",\"trim\":%.4f,\"v\":{", p.trimDb);
        for (int k = 0; k < p.count; ++k) std::printf ("%s\"%s\":%.6g", k ? "," : "", SPECS[p.values[k].param].id, p.values[k].value);
        std::printf ("}}");
    }
    std::printf ("],\n\"scenes\":{");
    const Scene scenes[] = { { "clean", 27, 33, false, 0.35 }, { "default", 0, 33, false, 0.12 }, { "torn", 18, 33, false, 0.5 },
                             { "reese", 20, 31, false, 0.6 }, { "attack", 0, 33, true, 0.7 }, { "low", 31, 24, false, 0.4 } };
    bool first = true;
    for (const auto& sc : scenes)
    {
        auto e = std::make_unique<Engine> ();
        auto ns = std::make_unique<NerveScope> ();
        e->loadPreset (sc.sound);
        e->prepare (48000.0, 256);
        ns->prepare (48000.0);
        e->noteOn (sc.note, 0.9f);
        if (sc.attack) e->setParamValue (p_attack, 1.f);
        float L[160], R[160]; float pk = 0, clip = 0, live[NUM_PANIC] = {};
        std::printf ("%s\n\"%s\":[", first ? "" : ",", sc.name); first = false;
        int sent = 0;
        for (int tick = 0; sent < 16; ++tick)
        {
            e->process (L, R, 160); ns->push (L, R, 160);
            const Meter& m = e->meter ();
            for (int i = 0; i < 160; ++i) pk = std::max (pk, std::max (std::fabs (L[i]), std::fabs (R[i])));
            clip = std::max (clip, m.clip);
            for (int k = 0; k < NUM_PANIC; ++k) live[k] = std::max (live[k], m.panicLive[k]);
            if (tick % 10 != 9) continue;                       // 30 times a second
            if ((tick + 1) * 160 / 48000.0 >= sc.from)
            {
                NerveScope::Frame f;
                const double st = m.note + 12.0 * e->getParamValue (p_octave) - 12.0 * e->getParamValue (p_core_oct);
                ns->analyse (440.0 * std::pow (2.0, (st - 69.0) / 12.0), e->getParamValue (p_glide) > 0.0011f ? 12.0 : 1.0, f);
                std::printf ("%s\n{\"pk\":%.4f,\"core\":%.4f,\"up\":%.4f,\"drv\":%.3f,\"env\":%.3f,\"fe\":%.3f,\"cut\":%.1f,\"glue\":%.2f,\"clip\":%.3f,\"att\":%.3f,\"note\":%d,\"bend\":0,\"wheel\":0",
                             sent ? "," : "", pk, m.core, m.upper, m.drive, m.env, m.filterEnv, m.cutoffHz, m.glueDb, clip, m.attack, m.note);
                std::printf (",\"panic\":["); for (int k = 0; k < NUM_PANIC; ++k) std::printf ("%s%.3f", k ? "," : "", m.panic[k]);
                std::printf ("],\"live\":["); for (int k = 0; k < NUM_PANIC; ++k) std::printf ("%s%.3f", k ? "," : "", live[k]);
                std::printf ("],\"hz\":%.3f,\"amp\":%.4f,\"upper\":[", f.hz, f.amp);
                for (int k = 0; k < NerveScope::POINTS; ++k) std::printf ("%s%d", k ? "," : "", (int) std::lround (f.upper[k] * 1000.f));
                std::printf ("]}");
                ++sent;
            }
            pk = clip = 0; for (float& l : live) l = 0;
        }
        std::printf ("]");
    }
    std::printf ("},\n\"still\":[");
    StillShape st; NerveScope::Frame f;
    for (int s : { 0, 20 })
    {
        Engine e; e.loadPreset (s); std::vector<float> v; for (int i = 0; i < NUM_PARAMS; ++i) v.push_back (e.getParamValue (i));
        st.make (v, 33, f);
        std::printf ("%s{\"note\":33,\"hz\":%.3f,\"amp\":%.4f,\"upper\":[", s ? "," : "", st.hz, f.amp);
        for (int k = 0; k < NerveScope::POINTS; ++k) std::printf ("%s%d", k ? "," : "", (int) std::lround (f.upper[k] * 1000.f));
        std::printf ("]}");
    }
    std::printf ("]}\n");
    return 0;
}
