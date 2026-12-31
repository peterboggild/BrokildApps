//  sytest, part three: the factory sounds and lane sets.
#include "soundrender.h"
#include <set>
#include <string>
#include <cstring>
#include <vector>
#include <algorithm>
using namespace sr;

void check (bool ok, const char* fmt, ...);

void soundsChecks()
{
    std::printf ("\n== 14. the factory sounds and lane sets\n");
    double lo = 1e9, hi = -1e9, top = 0, hf = -200, hfW = -200; std::string loN, hiN, hfN; std::set<std::string> names; bool data = true, plainOk = true; int perGroup[6] = {};
    std::vector<Print> prints; std::vector<double> mono; std::set<int> engines, filters; int beyond = 0, withDistS = 0, round = 0; std::string badName;
    static const char* GROUPS[6] = { "PLAIN", "DIRTY", "DEEP", "WANDERING", "ANSWERING", "FALLING APART" };
    for (int i = 0; i < numSounds(); ++i) {
        const FactorySound& s = factorySound (i); const Take t = take (i);
        if (t.loudDb < lo) { lo = t.loudDb; loN = s.name; } if (t.loudDb > hi) { hi = t.loudDb; hiN = s.name; }
        top = std::max (top, t.peak); if (t.hfWorst > hfW) { hfW = t.hfWorst; hfN = s.name; } hf = std::max (hf, t.hfDb);
        data = data && names.insert (s.name).second && std::strlen (s.about) > 20 && s.trimDb <= TRIM_HI && s.trimDb >= TRIM_LO;
        for (const auto& sv : s.values) { const int k = findParam (sv.id); data = data && k >= 0 && sv.value >= spec (k).lo && sv.value <= spec (k).hi && ! (spec (k).flags & F_NOSTORE); }
        { Engine e; std::string st = s.lanes; data = data && e.setState (st); }
        for (int g = 0; g < 6; ++g) if (std::strcmp (s.group, GROUPS[g]) == 0) ++perGroup[g];
        prints.push_back (print (t)); mono.push_back (t.monoDb);
        for (const auto& sv : s.values) { const int k = findParam (sv.id); if (k < 0) continue; const std::string g = spec (k).group;
            if (std::strcmp (s.group, "PLAIN") == 0 && g != "PLAIN" && g != "MORE" && g != "PLAY") plainOk = false;
            if (k == p_engine) engines.insert ((int) sv.value); if (k == p_filter) filters.insert ((int) sv.value); if (k == p_beyond && sv.value > 0) ++beyond; if (k == p_lx_amt && sv.value > 0) ++withDistS; }
        { auto e = std::make_unique<Engine>(); e->setState (s.lanes); const LaneData& pl = e->lane (L_PLACE); bool on = false, behind = false; for (const auto& sv : s.values) if (! std::strcmp (sv.id, "lp_amt") && sv.value > 0) on = true;
          for (int k = 0; k < pl.len; ++k) if (pl.b[k] < -0.4f) behind = true; if (on && behind && std::string (s.lanes).find ("PLACE") != std::string::npos) ++round; }
        for (const char* bad : { "303", "TB", "ROLAND", "MOOG", "KORG" }) if (std::strstr (s.name, bad) || std::strstr (s.about, bad)) badName = s.name;
        if (std::strlen (s.name) > 18 || std::strlen (s.about) > 170) badName = s.name;
    }
    check (numSounds() == 62 && perGroup[0] == 11 && perGroup[1] == 11 && perGroup[2] == 11 && perGroup[3] == 10 && perGroup[4] == 9 && perGroup[5] == 10, "62 sounds: 11 PLAIN, 11 DIRTY, 11 DEEP, 10 WANDERING, 9 ANSWERING, 10 FALLING APART");
    static const char* FIRST[12] = { "FIRST PRESSING", "HOLLOW CROWN", "ETCHED", "AQUA REGIA", "UNDERCROFT", "LEAD ROOF", "PROCESSION", "SEVEN AGAINST FIVE", "COURT ECHO", "HERALD", "TARNISH", "LAST CHARGE" }; { bool first = true; int at = 0;
      for (int g = 0; g < 6; ++g) { first = first && std::strcmp (factorySound (at).name, FIRST[2 * g]) == 0 && std::strcmp (factorySound (at + 1).name, FIRST[2 * g + 1]) == 0; at += perGroup[g]; }
      check (first && std::fabs (factorySound (0).values[2].value - 0.68f) < 1e-6f, "the first twelve stand first in their groups, as they were"); }
    check (plainOk, "the PLAIN sounds use nothing but the plain instrument and how it is played");
    check (badName.empty(), "names short, descriptions of one line, no name of a maker or an instrument (%s)", badName.c_str());
    check (engines.size() >= 8 && filters.size() >= 3, "the sounds' own settings use %d of the eight drives (the DIRT lanes the rest) and %d of the four filters", (int) engines.size() - (engines.count (0) ? 1 : 0), (int) filters.size() + (filters.count (0) ? 0 : 1));
    //  told apart: no two sounds are one sound with a knob moved
    {   struct Pair { double d; int a, b; }; std::vector<Pair> pairs; for (int a = 0; a < numSounds(); ++a) for (int b = a + 1; b < numSounds(); ++b) pairs.push_back ({ distance (prints[(size_t) a], prints[(size_t) b]), a, b });
        std::sort (pairs.begin(), pairs.end(), [] (const Pair& x, const Pair& y) { return x.d < y.d; }); double mean = 0, first = 1e9; for (auto& q : pairs) { mean += q.d; bool old[2] = { false, false }; int k = 0; for (int id : { q.a, q.b }) { for (const char* n : FIRST) if (! std::strcmp (factorySound (id).name, n)) old[k] = true; ++k; } if (old[0] && old[1]) first = std::min (first, q.d); }
        mean /= pairs.size(); int alike = 0; std::string which; const double TOO_ALIKE = TOO_ALIKE_OF_FIRST * first;
        std::printf ("        the closest pairs (mean difference in dB over 64 sixteenths: 27 bands, how notes start and end, the sides):\n");
        for (size_t i = 0; i < 10; ++i) std::printf ("          %5.2f  %s / %s\n", pairs[i].d, factorySound (pairs[i].a).name, factorySound (pairs[i].b).name);
        for (auto& q : pairs) if (q.d < TOO_ALIKE - 1e-9) { ++alike; if (which.size() < 200) which += std::string (factorySound (q.a).name) + " / " + factorySound (q.b).name + "; "; }
        check (alike == 0, "no two sounds are too alike: the closest pair %.2f dB apart, the average pair %.1f dB; the closest two of the first twelve %.2f dB (under %.2f: %d pairs %s)", pairs[0].d, mean, first, TOO_ALIKE, alike, which.c_str()); }
    //  the mono sum, on headphones (as rendered above) and on loudspeakers
    {   int ok = 0, okS = 0; double worst = 0, worstS = 0; std::string wn, wns;
        for (int i = 0; i < numSounds(); ++i) { if (mono[(size_t) i] > -3.0) ++ok; if (mono[(size_t) i] < worst) { worst = mono[(size_t) i]; wn = factorySound (i).name; }
            bool placed = false; for (const auto& sv : factorySound (i).values) if ((! std::strcmp (sv.id, "lp_amt") || ! std::strcmp (sv.id, "lx_amt") || ! std::strcmp (sv.id, "room") || ! std::strcmp (sv.id, "reply")) && sv.value > 0) placed = true;
            double ms = mono[(size_t) i]; if (placed) { const Take t = take (i, -1, 1); ms = t.monoDb; top = std::max (top, t.peak); } if (ms > -3.0) ++okS; if (ms < worstS) { worstS = ms; wns = factorySound (i).name; } }
        check (ok >= 56 && worst > -6.0, "in mono, with LISTENING ON at HEADPHONES, %d of %d sounds keep all but 3 dB (the least: %s, %.1f dB)", ok, numSounds(), wn.c_str(), worst);
        check (okS == numSounds(), "in mono, with LISTENING ON at SPEAKERS, all %d do (the least: %s, %.1f dB)", okS, wns.c_str(), worstS); }
    check (withDistS >= 14 && round >= 6 && beyond <= 3, "%d sounds move notes near and far, %d go all the way round or behind; BEYOND in %d", withDistS, round, beyond);
    check (data, "every sound: its own name, a description, known parameters within their ranges, none of the player's own, lanes that read, a trim the ceiling allows");
    check (hi - lo <= 1.5 && std::fabs (0.5 * (hi + lo) - SOUND_TARGET_DB) <= 0.75, "on the standard riff their loudest 200 ms lie within %.2f dB (from %s at %.2f to %s at %.2f dB; aimed at %.1f)", hi - lo, loN.c_str(), lo, hiN.c_str(), hi, SOUND_TARGET_DB);
    check (top <= 1.0, "none goes over full scale (%.3f)", top);
    check (hf < -20 && hfW < -12, "nothing isolated and bright: above 5 kHz at most %.1f dB of a whole sound, and %.1f dB of any 50 ms (%s)", hf, hfW, hfN.c_str());
    bool sets = numLaneSets() == 8; double sTop = 0, sHf = -200; std::set<std::string> sn; int withDist = 0;
    for (int i = 0; i < numLaneSets(); ++i) {
        const FactoryLaneSet& s = factoryLaneSet (i); sets = sets && sn.insert (s.name).second && std::strlen (s.about) > 20; float on = 0;
        for (const auto& sv : s.values) { const int k = findParam (sv.id); sets = sets && k >= 0 && isLaneParam (sv.id) && sv.value >= spec (k).lo && sv.value <= spec (k).hi; if (k >= 0 && std::strstr (sv.id, "_amt")) on += sv.value; if (std::strcmp (sv.id, "lx_amt") == 0 && sv.value > 0) ++withDist; }
        sets = sets && on > 0.5f; const Take t = take (0, i); sTop = std::max (sTop, t.peak); sHf = std::max (sHf, t.hfWorst);
    }
    check (sets, "eight lane sets: names, descriptions, only lane settings, each switches a lane on");
    check (withDist >= 4, "%d of them move the notes near and far (DISTANCE)", withDist);
    check (sTop <= 1.0 && sHf < -6, "on the first sound none goes over full scale (%.3f) or whistles (%.1f dB above 5 kHz in its brightest 50 ms)", sTop, sHf);
}
