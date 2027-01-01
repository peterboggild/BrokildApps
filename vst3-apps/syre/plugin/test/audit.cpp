/*  sytest, sections "audit" and "same".

    audit: every reproduction of the check of 261231.3 (test/auditbody.h), on the engine as it is - where each must come out
           right - and on the engine as it was published in 261231.3 (test/legacy3) - where each must come out WRONG, which
           shows that the check can fail.  And what one step of a MIDI controller does on DECAY, DIRT and CUTOFF, then and now.
    same:  the 62 factory sounds and the 8 lane sets on the standard riff, on both engines with their own values: the ranges
           were changed, the sounds were not.                                                                            */
#include "soundrender.h"
#include "legacy3/Engine.h"
#include "legacy3/Sounds.h"
#include <cstdarg>
#include <memory>

#define AUDIT_NS sy
#include "auditbody.h"
#undef AUDIT_NS
#define AUDIT_NS sy3
#include "auditbody.h"
#undef AUDIT_NS

void check (bool ok, const char* fmt, ...);

void auditChecks()
{
    std::printf ("\n== 15. the check of 261231.3: each fault is one there, and is none now\n");
    const auto now = sy::audit::all(); const auto then = sy3::audit::all(); int wrongThen = 0;
    for (size_t i = 0; i < now.size(); ++i) {
        check (now[i].right, "%s  %s (%s)", now[i].id, now[i].what, now[i].numbers.c_str());
        if (! then[i].right) ++wrongThen; check (! then[i].right, "%s  in 261231.3 it was a fault: %s", then[i].id, then[i].numbers.c_str());
    }
    std::printf ("        %d reproductions, %d of them faults in 261231.3\n", (int) now.size(), wrongThen);
    //  F2: what is typed, with its unit
    {   using namespace sy; struct T { int p; const char* text; float want; };
        int bad = 0; std::string which;
        for (const T& t : { T { p_cutoff, "50 %", .5f }, T { p_cutoff, "50", .5f }, T { p_decay, "250 ms", 250 }, T { p_decay, "1.2 s", 1200 }, T { p_decay, "0,5 s", 500 }, T { p_decay, "99999", 2000 }, T { p_la_amt, "10 %", .1f }, T { p_tune, "+7 st", 7 }, T { p_tune, "-0.5", -.5f },
                            T { p_volume, "-3 dB", -3 }, T { p_volume, "off", -36 }, T { p_accvel, "OFF", 128 }, T { p_accvel, "100", 100 }, T { p_engine, "ION DRIVE", 2 }, T { p_engine, "warp", 6 }, T { p_filter, "ladder", 3 }, T { p_notelen, "50 %", 2 }, T { p_restart, "4 BARS", 4 },
                            T { p_replytime, "1/8", 1 }, T { p_bendrange, "12 st", 12 }, T { p_bendrange, "2.4", 2 }, T { p_plain, "ON", 1 }, T { p_slidet, "60 ms", 60 } }) {
            float x = -999; if (! parseValue (t.p, t.text, x) || std::fabs (x - t.want) > 1e-4f) { ++bad; which += std::string (" ") + spec (t.p).name + " \"" + t.text + "\""; } }
        float x = 5; const bool refused = ! parseValue (p_cutoff, "abc", x) && ! parseValue (p_cutoff, "", x) && ! parseValue (p_engine, "NOTHING", x) && ! parseValue (p_cutoff, "50 ms", x) && x == 5;
        check (bad == 0 && refused, "F2  a typed value is read in its unit: per cent, ms and s, dB, st, OFF, choices by name; what is no value is refused (%d wrong:%s)", bad, which.c_str());
        //  and every printed value is read back as itself
        int round = 0; for (int i = 0; i < NUM_PARAMS; ++i) for (int k = 0; k <= 20; ++k) { const float v = normToValue (i, k / 20.f); float back = -999; const std::string s = formatValue (i, v); if (! parseValue (i, s.c_str(), back) || formatValue (i, back) != s) { if (++round < 4) which += " " + std::string (spec (i).name) + " " + s; } }
        check (round == 0, "F2  every value as it is printed is read back as the same (%d are not:%s)", round, which.c_str()); }
    //  F20: the tail told to the host
    {   auto e = std::make_unique<sy::Engine>(); e->prepare (48000); const double plain = e->tailSeconds(); e->setParamValue (sy::p_reply, 1); e->setParamValue (sy::p_replytime, 5); e->setParamValue (sy::p_replies, 4); e->setTransport (120, 0, true); const double rep = e->tailSeconds();
        e->setParamValue (sy::p_plain, 1); check (plain == 4.0 && rep >= 12.0 && e->tailSeconds() == 4.0, "F20  the tail: 4 s, and with four replies a bar apart at 120 as long as they take (%.0f s)", rep); }
    //  one step of a MIDI controller
    {   std::string a, b;
        const double dN = sy::audit::ccStep (sy::p_decay, {}, &a), dO = sy3::audit::ccStep (sy3::p_decay, {}, &b);
        const double rN = sy::audit::ccStep (sy::p_drive, { { sy::p_engine, 2 } }), rO = sy3::audit::ccStep (sy3::p_drive, { { sy3::p_engine, 2 } });
        const double cN = sy::audit::ccStep (sy::p_cutoff, {}), cO = sy3::audit::ccStep (sy3::p_cutoff, {});
        std::printf ("        one step of a controller at its worst place, in dB (overall or above 2 kHz): DECAY %.2f (was %.2f), DIRT %.2f (was %.2f), CUTOFF %.2f (was %.2f)\n", dN, dO, rN, rO, cN, cO);
        check (rN <= rO + 0.05 && cN <= cO + 0.05 && dN <= std::max (dO + 0.05, 0.5), "one step of a MIDI controller does no more than before on DIRT and CUTOFF, and under half a dB on DECAY (%.2f, %.2f, %.2f dB)", rN, cN, dN); }
}

//  one sound on the standard riff: the engine published in 261231.3 with its values and level
static sr::Take takeThen (int sound, int laneSet)
{
    using namespace sy3; auto e = std::make_unique<Engine>(); e->prepare (sr::SR);
    for (int k = 0; k < NUM_PARAMS; ++k) e->setParamValue (k, spec (k).def);
    const FactorySound& s = factorySound (sound); for (const auto& sv : s.values) { const int k = findParam (sv.id); if (k >= 0) e->setParamValue (k, sv.value); } e->setState (s.lanes);
    if (laneSet >= 0) { const FactoryLaneSet& l = factoryLaneSet (laneSet); for (int k = 0; k < NUM_PARAMS; ++k) if (isLaneParam (spec (k).id)) e->setParamValue (k, spec (k).def); for (const auto& sv : l.values) { const int k = findParam (sv.id); if (k >= 0) e->setParamValue (k, sv.value); } e->setState (l.lanes); }
    sr::Take t; const long n = (long) ((4 * 16 * 15.0 / sy::DEMO_BPM + 1.5) * sr::SR); t.L.assign ((size_t) n, 0.f); t.R.assign ((size_t) n, 0.f);
    //  played exactly as the harness plays the engine of today (harness.h, render)
    auto ev = sr::riff (4); std::stable_sort (ev.begin(), ev.end(), th::evLess); size_t k = 0; long pos = 0;
    while (pos < n) {
        e->setTransport (sy::DEMO_BPM, pos * sy::DEMO_BPM / 60.0 / 48000.0, true);
        while (k < ev.size() && ev[k].at <= pos) { const th::Ev& x = ev[k++]; if (x.type == 0) e->noteOn (x.a, x.b); else if (x.type == 1) e->noteOff (x.a); }
        long len = std::min<long> (64, n - pos); if (k < ev.size()) len = std::min (len, ev[k].at - pos);
        e->process (t.L.data() + pos, t.R.data() + pos, (int) len); pos += len;
    }
    const float g = (float) std::pow (10.0, s.trimDb / 20.0); for (size_t i = 0; i < t.L.size(); ++i) { t.L[i] = sr::trimmed (t.L[i], g); t.R[i] = sr::trimmed (t.R[i], g); }
    return t;
}
static double apart (const sr::Take& a, const sr::Take& b) { double d = 0, s = 0; for (size_t i = 0; i < a.L.size(); ++i) { d += std::pow ((double) a.L[i] - b.L[i], 2) + std::pow ((double) a.R[i] - b.R[i], 2); s += (double) b.L[i] * b.L[i] + (double) b.R[i] * b.R[i]; } return 10 * std::log10 (std::max (1e-20, d) / std::max (1e-20, s)); }

void sameChecks()
{
    std::printf ("\n== 16. the sounds are the sounds of 261231.3\n");
    check (sy::numSounds() == sy3::numSounds() && sy::numLaneSets() == sy3::numLaneSets(), "as many sounds and lane sets as then");
    double worst = -200, worstSet = -200; std::string at, atSet; int over = 0;
    for (int i = 0; i < sy::numSounds(); ++i) { const double d = apart (sr::take (i), takeThen (i, -1)); if (d > worst) { worst = d; at = sy::factorySound (i).name; } if (d > -60) { ++over; std::printf ("        %-20s %.1f dB\n", sy::factorySound (i).name, d); }
        check (std::string (sy::factorySound (i).name) == sy3::factorySound (i).name && std::string (sy::factorySound (i).about) == sy3::factorySound (i).about, "%s keeps its name and description", sy::factorySound (i).name); }
    check (over == 0, "all 62 sounds on the standard riff: the difference from 261231.3 is at most %.1f dB under the sound (%s)", worst, at.c_str());
    for (int l = 0; l < sy::numLaneSets(); ++l) for (int snd : { 0, sr::soundNamed ("AQUA REGIA") }) { const double d = apart (sr::take (snd, l), takeThen (snd, l)); if (d > worstSet) { worstSet = d; atSet = sy::factoryLaneSet (l).name; } }
    check (worstSet < -60, "the 8 lane sets on two sounds: at most %.1f dB (%s)", worstSet, atSet.c_str());
}
