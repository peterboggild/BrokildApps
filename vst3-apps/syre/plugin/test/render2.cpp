//  syrender2 <folder> - the demo clips of stages 2 and 3: lanes, placing, the five extras, three small arrangements.
#include "harness.h"
#include <string>
#include <sstream>
#include <functional>
using namespace th; using namespace sy;

struct Clip { const char* name; double bpm; const char* pat; int bars; bool kick; std::function<void (Engine&)> setup; std::function<void (double, Engine&)> move; };
static const char* LINE = "A1 A1 A2 A1 C2 A1 G1 A1 A1 E2 A1 A1 D2 A1 G2 A1";
static const char* SPARSE = "A1 . . A2 . . C2 . A1 . . . G1 . E2 .";

static int parseNote (const std::string& t, bool& acc, bool& slide)
{
    static const int base[7] = { 9, 11, 0, 2, 4, 5, 7 };
    acc = slide = false; if (t == ".") return -1;
    size_t i = 0; int pc = base[t[i++] - 'A']; if (i < t.size() && t[i] == '#') { ++pc; ++i; }
    const int oct = t[i++] - '0'; for (; i < t.size(); ++i) { if (t[i] == 'a') acc = true; if (t[i] == 's') slide = true; }
    return 12 * (oct + 1) + pc;
}
/*  The clips were written before 270101.1, when DECAY was 0..1, DIRT was not squared and ROOM was the larger of itself and what
    DISTANCE brings.  Their numbers are kept as written and turned into today's here, so that the clips come out as they were.  */
static float oldRoom = 0;
static void setOld (Engine& e, int p, float x)
{
    if (p == p_decay || p == p_accdecay) x = 200.f * std::pow (10.f, x);
    else if (p == p_drive || p == p_ld_amt) x = std::sqrt (std::max (0.f, x));
    else if (p == p_room) { oldRoom = x; const float r = 0.6f * e.paramValue (p_lx_amt); x = std::max (0.f, (x - r) / (2.f - r)); }
    e.setParamValue (p, x);
}
static void placeLane (Engine& e, std::initializer_list<float> xs, std::initializer_list<float> ys)
{ LaneData& l = e.lane (L_PLACE); l.len = (int) xs.size(); int i = 0; for (float x : xs) l.a[i++] = x; i = 0; for (float y : ys) l.b[i++] = y; setOld (e, p_lp_amt, 1); }
static void base (Engine& e) { setOld (e, p_cutoff, 0.45f); setOld (e, p_reso, 0.8f); setOld (e, p_envmod, 0.55f); setOld (e, p_decay, 0.25f); setOld (e, p_accvel, 128); }

int main (int argc, char** argv)
{
    const std::string dir = argc > 1 ? argv[1] : "."; const double SR = 48000;
    auto all = [] (Engine& e, float a) { for (int q : { p_la_amt, p_ls_amt, p_lo_amt, p_lp_amt, p_ld_amt, p_lf_amt, p_lx_amt }) setOld (e, q, a); };
    const std::vector<Clip> clips = {
     { "2-01 the line with nothing on it", 130, LINE, 4, false, [] (Engine& e) { base (e); }, nullptr },
     { "2-02 ACCENT lane", 130, LINE, 4, false, [] (Engine& e) { base (e); setOld (e, p_la_amt, 1); }, nullptr },
     { "2-03 OCTAVE lane, 5 steps against the 16 of the line", 130, LINE, 4, false, [] (Engine& e) { base (e); setOld (e, p_lo_amt, 1); }, nullptr },
     { "2-04 SLIDE lane, 7 steps", 130, LINE, 4, false, [] (Engine& e) { base (e); setOld (e, p_ls_amt, 1); }, nullptr },
     { "2-05 PLACE lane - left and right (headphones)", 130, LINE, 4, false, [] (Engine& e) { base (e); placeLane (e, { -1, -0.5f, 0, 0.5f, 1, 0.5f, 0, -0.5f }, { 0.3f, 0.3f, 0.3f, 0.3f, 0.3f, 0.3f, 0.3f, 0.3f }); }, nullptr },
     { "2-06 DISTANCE lane - close, dry and clear to far, muffled and in the room, 5 steps", 130, LINE, 4, false, [] (Engine& e) { base (e); setOld (e, p_lx_amt, 1); }, nullptr },
     { "2-13 DISTANCE lane - close on the beat, far between", 130, LINE, 4, false, [] (Engine& e) { base (e); LaneData& l = e.lane (L_DIST); l.len = 4; const float a[4] = { 0, 1, 0.6f, 1 }; for (int i = 0; i < 4; ++i) l.a[i] = a[i]; setOld (e, p_lx_amt, 1); }, nullptr },
     { "2-14 PLACE (8 steps around the head) with DISTANCE (5 steps) (headphones)", 130, LINE, 8, false, [] (Engine& e) { base (e); placeLane (e, { 0, 0.7f, 1, 0.7f, 0, -0.7f, -1, -0.7f }, { 0.9f, 0.6f, 0, -0.6f, -0.9f, -0.6f, 0, 0.6f }); setOld (e, p_lx_amt, 1); }, nullptr },
     { "2-07 PLACE lane - around the head, behind included, with ROOM (headphones)", 130, LINE, 4, false, [] (Engine& e) { base (e); placeLane (e, { 0, 0.7f, 1, 0.7f, 0, -0.7f, -1, -0.7f }, { 0.9f, 0.6f, 0, -0.6f, -0.9f, -0.6f, 0, 0.6f }); setOld (e, p_room, 0.4f); }, nullptr },
     { "2-08 the same on loudspeakers", 130, LINE, 4, false, [] (Engine& e) { base (e); placeLane (e, { 0, 0.7f, 1, 0.7f, 0, -0.7f, -1, -0.7f }, { 0.9f, 0.6f, 0, -0.6f, -0.9f, -0.6f, 0, 0.6f }); setOld (e, p_room, 0.4f); setOld (e, p_phones, 1); }, nullptr },
     { "2-09 DIRT lane - a drive for each note", 130, LINE, 4, false, [] (Engine& e) { base (e); LaneData& l = e.lane (L_DIRT); l.len = 5; const float en[5] = { 0, 5, 2, 6, 8 }, am[5] = { 0, 0.7f, 0.6f, 0.6f, 0.8f }; for (int i = 0; i < 5; ++i) { l.a[i] = en[i]; l.b[i] = std::sqrt (am[i]); } setOld (e, p_ld_amt, 1); }, nullptr },
     { "2-10 FILTER lane - a filter for each note", 130, LINE, 4, false, [] (Engine& e) { base (e); setOld (e, p_lf_amt, 1); }, nullptr },
     { "2-11 all seven lanes, each with its own length", 130, LINE, 8, false, [all] (Engine& e) { base (e); all (e, 1); setOld (e, p_room, 0.3f); }, nullptr },
     { "2-12 all seven lanes, WILD from none to full", 130, LINE, 8, false, [all] (Engine& e) { base (e); all (e, 1); setOld (e, p_room, 0.3f); },
       [] (double t, Engine& e) { for (int q : { p_la_wild, p_ls_wild, p_lo_wild, p_lp_wild, p_ld_wild, p_lf_wild }) setOld (e, q, (float) t); } },
     { "3-01 CARRY - slides without it, then with it", 126, "A1s A2s A1s E2 A1s C2s G2s A1 A1s A2s D2s A1 A1s E2s C2s A1", 8, false,
       [] (Engine& e) { base (e); setOld (e, p_slidet, 120); placeLane (e, { -1, 1, 0, -1, 1 }, { 0.3f, 0.3f, 0.9f, 0.3f, -0.5f }); setOld (e, p_ld_amt, 1); setOld (e, p_lf_amt, 1); },
       [] (double t, Engine& e) { setOld (e, p_carry, t < 0.5 ? 0.f : 1.f); } },
     { "3-02 GRUDGE - the note you lean on gets angry", 132, "A1a A1a A1a C2 A1a A1a G1 A1a A1a A1a E2 A1a A1a A1a D2 A1a", 6, false, [] (Engine& e) { base (e); setOld (e, p_grudge, 1); setOld (e, p_accvel, 110); }, nullptr },
     { "3-03 REPLY - a second voice answers in the gaps", 124, SPARSE, 8, false, [] (Engine& e) { base (e); setOld (e, p_reply, 0.9f); setOld (e, p_replytime, 2); setOld (e, p_replies, 2); setOld (e, p_room, 0.4f); setOld (e, p_lp_amt, 0.6f); setOld (e, p_la_amt, 1); }, nullptr },
     { "3-04 BATTERY DRAIN from full to empty", 130, LINE, 8, false, [all] (Engine& e) { base (e); setOld (e, p_la_amt, 1); setOld (e, p_lo_amt, 1); setOld (e, p_lf_amt, 1); }, [] (double t, Engine& e) { setOld (e, p_drain, (float) t); } },
     { "3-05 AFTERIMAGE - without it, then with it", 122, "A1 E2 A2 C3 G2 E2 D2 A1 C2 G2 E3 D3 A2 G2 E2 C2", 8, false, [] (Engine& e) { base (e); setOld (e, p_cutoff, 0.6f); }, [] (double t, Engine& e) { setOld (e, p_after, t < 0.5 ? 0.f : 1.f); } },
     { "3-06 a small arrangement with a kick", 132, ". A1 A1a A1 . A1s C2 A1a . G1 A1a A1 . A1s E2a D2", 16, true,
       [all] (Engine& e) { base (e); setOld (e, p_accvel, 110); setOld (e, p_lp_amt, 0.7f); setOld (e, p_ld_amt, 0.8f); setOld (e, p_lo_amt, 0.5f); setOld (e, p_room, 0.25f); setOld (e, p_reply, 0.5f); setOld (e, p_grudge, 0.5f); },
       [] (double t, Engine& e) { const double a = 0.5 - 0.5 * std::cos (2 * PI * t); setOld (e, p_cutoff, (float) (0.25 + 0.5 * a)); } },
     { "3-07 hard and dirty, with a kick", 140, ". D1 D2a D1 . D1a D1s F1 . D1 C2a D2s . D1a A1a D1", 16, true,
       [all] (Engine& e) { base (e); setOld (e, p_accvel, 110); setOld (e, p_wave, 1); setOld (e, p_engine, 5); setOld (e, p_drive, 0.7f); setOld (e, p_filter, 1); setOld (e, p_reso, 0.7f); setOld (e, p_ld_amt, 1); setOld (e, p_ld_wild, 0.4f); setOld (e, p_grudge, 0.6f); setOld (e, p_sub, 0.5f); setOld (e, p_accent, 1); },
       [] (double t, Engine& e) { const double a = 0.5 - 0.5 * std::cos (2 * PI * t); setOld (e, p_cutoff, (float) (0.15 + 0.4 * a)); } },
     { "3-08 spacious (headphones)", 118, "A1 . E2 . A2s C3 . G2 . E2 . D2s A1 . C2 .", 12, false,
       [all] (Engine& e) { base (e); setOld (e, p_reso, 0.6f); setOld (e, p_lp_amt, 0.9f); setOld (e, p_ls_amt, 0.6f); setOld (e, p_la_amt, 0.5f); setOld (e, p_room, 0.7f); setOld (e, p_reply, 0.7f); setOld (e, p_replies, 2); setOld (e, p_replytime, 2); setOld (e, p_after, 0.4f); setOld (e, p_carry, 1); setOld (e, p_decay, 0.6f); setOld (e, p_cutoff, 0.3f); setOld (e, p_sub, 0.3f); }, nullptr },
    };
    for (const Clip& c : clips) {
        std::vector<std::string> steps; { std::istringstream is (c.pat); std::string t; while (is >> t) steps.push_back (t); }
        const double st = 15.0 / c.bpm; const int nSteps = c.bars * 16; const long n = (long) ((nSteps * st + 2.5) * SR);
        std::vector<Ev> ev;
        for (int s = 0; s < nSteps; ++s) { bool a, sl; const int note = parseNote (steps[(size_t) s % steps.size()], a, sl); if (note < 0) continue;
            ev.push_back ({ (long) (s * st * SR), 0, note, a ? 1.0f : 0.6f }); ev.push_back ({ (long) ((s + (sl ? 1.12 : 0.5)) * st * SR), 1, note, 0 }); }
        Engine e; e.prepare (SR); oldRoom = 0; c.setup (e); if (oldRoom > 0) setOld (e, p_room, oldRoom);      // ROOM again, now that DISTANCE is known
        std::vector<float> R; auto L = render (e, ev, n, 64, c.bpm, [&] (long pos, Engine& en) { if (c.move) c.move (std::min (1.0, pos / (nSteps * st * SR)), en); }, &R);
        for (size_t i = 0; i < L.size(); ++i) { L[i] *= 1.6f; R[i] *= 1.6f; }
        if (c.kick) for (int s = 0; s < nSteps; s += 4) { const long at = (long) (s * st * SR); double ph = 0;
            for (long i = 0; i < (long) (0.32 * SR) && at + i < (long) L.size(); ++i) { const double t = i / SR; ph += (45 + 150 * std::exp (-t / 0.022)) / SR;
                const float k = (float) (0.62 * std::sin (2 * PI * ph) * std::exp (-t / 0.11) + 0.12 * std::exp (-t / 0.002) * ((i * 7919) % 13 - 6) / 6.0); L[(size_t) (at + i)] += k; R[(size_t) (at + i)] += k; } }
        double pk = 0; for (size_t i = 0; i < L.size(); ++i) pk = std::max (pk, (double) std::max (std::fabs (L[i]), std::fabs (R[i])));
        if (pk > 0.97) for (size_t i = 0; i < L.size(); ++i) { L[i] = (float) (L[i] * 0.97 / pk); R[i] = (float) (R[i] * 0.97 / pk); }
        char path[700]; std::snprintf (path, sizeof path, "%s/%s - %.0f.wav", dir.c_str(), c.name, c.bpm);
        writeWav (path, L, R, (int) SR); std::printf ("%s  peak %.2f  L %.1f dB  R %.1f dB\n", c.name, pk, db (rms (L)), db (rms (R)));
    }
    return 0;
}
