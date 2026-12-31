/*  sypanel - what the panel's test page is fed, from the engine itself: the parameter table with the engine's own texts,
    the factory sounds and lane sets, meter frames of the standard riff played by the same code the plug-in uses, and
    what WILD makes of some lanes (the panel shows the steps that chaos has taken; the probe holds it to the engine).

      sypanel > panel-data.json                                                                                    */
#include "soundrender.h"
#include <string>
using namespace sr;

static void str (const char* s) { std::putchar ('"'); for (; *s; ++s) { if (*s == '\n') { std::printf ("\\n"); continue; } if (*s == '"' || *s == '\\') std::putchar ('\\'); std::putchar (*s); } std::putchar ('"'); }

static void frame (const Engine& e, float pk, int demoStep, bool first)
{
    const Meter& m = e.meter();
    std::printf ("%s\n{\"pk\":%.4f,\"env\":%.3f,\"amp\":%.3f,\"cap\":%.3f,\"cut\":%.1f,\"pitch\":%.2f,\"note\":%d,\"acc\":%s,\"sl\":%s,\"count\":%ld,\"px\":%.3f,\"py\":%.3f,\"anger\":%.3f,\"rep\":%.3f,\"eng\":%d,\"filt\":%d,\"idle\":false,\"demo\":%d,\"steps\":[",
                 first ? "" : ",", pk, m.env, m.amp, m.accentCharge, m.cutoffHz, m.pitch, m.gate ? m.note : -1, m.accent ? "true" : "false", m.sliding ? "true" : "false", m.noteCount, m.placeX, m.placeY, m.anger, m.replyAmp, m.engine, m.filter, demoStep);
    for (int l = 0; l < NUM_LANES; ++l) std::printf ("%s%d", l ? "," : "", m.laneStep[l]);
    std::printf ("],\"grudge\":["); for (int k = 0; k < 12; ++k) std::printf ("%s%.2f", k ? "," : "", m.grudge[k]); std::printf ("]}");
}

//  n notes a sixteenth apart; after each has settled, what() is asked
template <class F> static void notes (Engine& e, int n, F what)
{
    const long st = (long) (15.0 / 120 * SR); std::vector<float> L ((size_t) st), R ((size_t) st);
    e.setParamValue (p_restart, 0); e.setParamValue (p_accvel, 128);
    for (int i = 0; i < n; ++i) { e.setTransport (120, 0, false); e.noteOn (36, 0.6f); e.process (L.data(), R.data(), (int) (st * 3 / 4)); what (i); e.noteOff (36); e.process (L.data(), R.data(), (int) (st / 4)); }
}

int main()
{
    std::printf ("{\"params\":[");
    for (int i = 0; i < NUM_PARAMS; ++i) {
        const Spec& s = spec (i);
        std::printf ("%s\n{\"id\":", i ? "," : ""); str (s.id);
        std::printf (",\"name\":"); str (s.name); std::printf (",\"group\":"); str (s.group); std::printf (",\"hint\":"); str (s.hint);
        if (s.choices) { std::printf (",\"choices\":"); str (s.choices); }
        std::printf (",\"kind\":%d,\"lo\":%.9g,\"hi\":%.9g,\"def\":%.9g,\"flags\":%d,\"fmt\":[", (int) s.kind, s.lo, s.hi, s.def, s.flags);
        for (int k = 0; k <= 8; ++k) { const float n = k / 8.f, v = normToValue (i, n); std::printf ("%s[%.9g,%.9g,", k ? "," : "", n, v); str (formatValue (i, v).c_str()); std::printf ("]"); }
        std::printf ("]}");
    }
    auto e0 = std::make_unique<Engine>(); e0->prepare (SR);
    std::printf ("],\n\"defaultLanes\":"); str (e0->getState().c_str());
    std::printf (",\n\"laneNames\":["); for (int l = 0; l < NUM_LANES; ++l) { std::printf (l ? "," : ""); str (laneName (l)); }
    std::printf ("],\n\"factory\":[");
    for (int i = 0; i < numSounds(); ++i) {
        const FactorySound& s = factorySound (i); auto e = std::make_unique<Engine>(); e->prepare (SR); applySound (*e, i);
        std::printf ("%s\n{\"name\":", i ? "," : ""); str (s.name); std::printf (",\"group\":"); str (s.group); std::printf (",\"about\":"); str (s.about);
        std::printf (",\"trim\":%.2f,\"lanes\":", s.trimDb); str (e->getState().c_str()); std::printf (",\"v\":{");
        for (size_t k = 0; k < s.values.size(); ++k) std::printf ("%s\"%s\":%.6g", k ? "," : "", s.values[k].id, s.values[k].value);
        std::printf ("}}");
    }
    std::printf ("],\n\"laneSets\":[");
    for (int i = 0; i < numLaneSets(); ++i) {
        const FactoryLaneSet& s = factoryLaneSet (i); auto e = std::make_unique<Engine>(); e->prepare (SR); applyLaneSet (*e, i);
        std::printf ("%s\n{\"name\":", i ? "," : ""); str (s.name); std::printf (",\"about\":"); str (s.about); std::printf (",\"lanes\":"); str (e->getState().c_str()); std::printf (",\"v\":{");
        for (size_t k = 0; k < s.values.size(); ++k) std::printf ("%s\"%s\":%.6g", k ? "," : "", s.values[k].id, s.values[k].value);
        std::printf ("}}");
    }
    //  the riff on four sounds, 30 frames a second, two bars
    std::printf ("],\n\"scenes\":{");
    struct Scene { const char* name; int sound; float grudge, drain; } scenes[] = { { "plain", soundNamed ("FIRST PRESSING"), 0, 0 }, { "wander", soundNamed ("PROCESSION"), 0, 0 }, { "angry", soundNamed ("AQUA REGIA"), 1, 0 }, { "drain", soundNamed ("LAST CHARGE"), 0.6f, 0.8f }, { "reply", soundNamed ("COURT ECHO"), 0, 0 } };
    bool firstScene = true;
    for (const auto& sc : scenes) {
        auto e = std::make_unique<Engine>(); e->prepare (SR); applySound (*e, sc.sound); if (sc.grudge > 0) e->setParamValue (p_grudge, sc.grudge); if (sc.drain > 0) e->setParamValue (p_drain, sc.drain);
        auto ev = riff (2); const double st = 15.0 / DEMO_BPM * SR; const long n = (long) (32 * st); size_t k = 0; long pos = 0; float pk = 0; int sent = 0; std::vector<float> L (1600), R (1600);
        std::printf ("%s\n\"%s\":[", firstScene ? "" : ",", sc.name); firstScene = false;
        while (pos < n) {
            e->setTransport (DEMO_BPM, pos * DEMO_BPM / 60.0 / SR, true);
            while (k < ev.size() && ev[k].at <= pos) { if (ev[k].type == 0) e->noteOn (ev[k].a, ev[k].b); else e->noteOff (ev[k].a); ++k; }
            long len = std::min<long> (64, n - pos); if (k < ev.size()) len = std::min (len, std::max (1L, ev[k].at - pos));
            e->process (L.data(), R.data(), (int) len); for (long i = 0; i < len; ++i) pk = std::max (pk, std::max (std::fabs (L[(size_t) i]), std::fabs (R[(size_t) i])));
            const long was = pos / 1600; pos += len;
            if (pos / 1600 != was) { frame (*e, pk, (int) (pos / st) % 16, sent == 0); ++sent; pk = 0; }
        }
        std::printf ("]");
    }
    //  what WILD does, as the engine does it
    std::printf ("},\n\"wild\":{");
    {   auto e = std::make_unique<Engine>(); e->prepare (SR); e->setState ("syre-lanes 1\nACCENT 16 4711 | 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 | |\n"); e->setParamValue (p_la_amt, 1); e->setParamValue (p_la_wild, 0.5f);
        std::printf ("\"accent\":{\"seed\":4711,\"len\":16,\"wild\":0.5,\"on\":["); notes (*e, 16, [&] (int i) { std::printf ("%s%d", i ? "," : "", e->meter().accent ? 1 : 0); }); std::printf ("]}"); }
    {   auto e = std::make_unique<Engine>(); e->prepare (SR); e->setState ("syre-lanes 1\nOCTAVE 12 99 | 0 0 0 0 0 0 0 0 0 0 0 0 | |\n"); e->setParamValue (p_lo_amt, 1); e->setParamValue (p_lo_wild, 1);
        std::printf (",\n\"octave\":{\"seed\":99,\"len\":12,\"wild\":1,\"oct\":["); notes (*e, 12, [&] (int i) { std::printf ("%s%d", i ? "," : "", (int) std::lrint ((e->meter().pitch - 36) / 12)); }); std::printf ("]}"); }
    {   auto e = std::make_unique<Engine>(); e->prepare (SR); e->setState ("syre-lanes 1\nPLACE 8 321 | 0 0 0 0 0 0 0 0 | 0 0 0 0 0 0 0 0 |\n"); e->setParamValue (p_lp_amt, 1); e->setParamValue (p_lp_wild, 1);
        std::printf (",\n\"place\":{\"seed\":321,\"len\":8,\"wild\":1,\"xy\":["); notes (*e, 8, [&] (int i) { std::printf ("%s[%.3f,%.3f]", i ? "," : "", e->meter().placeX, e->meter().placeY); }); std::printf ("]}"); }
    {   auto e = std::make_unique<Engine>(); e->prepare (SR); e->setState ("syre-lanes 1\nDISTANCE 8 55 | 0 0 0 0 0 0 0 0 | |\n"); e->setParamValue (p_lx_amt, 1); e->setParamValue (p_lx_wild, 1);
        std::printf (",\n\"dist\":{\"seed\":55,\"len\":8,\"wild\":1,\"r\":["); notes (*e, 8, [&] (int i) { std::printf ("%s%.3f", i ? "," : "", std::hypot (e->meter().placeX, e->meter().placeY)); }); std::printf ("]}"); }
    {   auto e = std::make_unique<Engine>(); e->prepare (SR); e->setState ("syre-lanes 1\nDIRT 8 7 | 0 0 0 0 0 0 0 0 | 0 0 0 0 0 0 0 0 |\nFILTER 8 8 | 0 0 0 0 0 0 0 0 | 0 0 0 0 0 0 0 0 | 0 0 0 0 0 0 0 0\n"); e->setParamValue (p_ld_amt, 1); e->setParamValue (p_ld_wild, 1); e->setParamValue (p_lf_amt, 1); e->setParamValue (p_lf_wild, 1);
        std::string a, b; notes (*e, 8, [&] (int i) { a += (i ? "," : "") + std::to_string (e->meter().engine); b += (i ? "," : "") + std::to_string (e->meter().filter); });
        std::printf (",\n\"dirt\":{\"seed\":7,\"len\":8,\"wild\":1,\"eng\":[%s]},\n\"filter\":{\"seed\":8,\"len\":8,\"wild\":1,\"filt\":[%s]}", a.c_str(), b.c_str()); }
    //  the DISTANCE lane's radius for a = 0, 0.5, 1 in front, and with PLACE to the right: what the floor plan draws
    {   auto e = std::make_unique<Engine>(); e->prepare (SR); e->setState ("syre-lanes 1\nPLACE 1 1 | 1 | 0 |\nDISTANCE 3 1 | 0 0.5 1 | |\n"); e->setParamValue (p_lp_amt, 1); e->setParamValue (p_lx_amt, 1);
        std::printf ("},\n\"plan\":{\"right\":["); notes (*e, 3, [&] (int i) { std::printf ("%s[%.3f,%.3f]", i ? "," : "", e->meter().placeX, e->meter().placeY); }); std::printf ("]"); }
    std::printf ("}}\n");
    return 0;
}
