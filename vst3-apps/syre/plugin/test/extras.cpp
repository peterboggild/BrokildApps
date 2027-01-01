//  sytest, part two: the lanes, the drives and filters per note, the placing, and the five extras.
#include "harness.h"
#include "legacy/Engine1.h"
#include <cstring>
#include <chrono>
using namespace th; using namespace sy;

void check (bool ok, const char* fmt, ...);
static const double SR = 48000;
static long S (double sec) { return (long) std::lrint (sec * SR); }
static Engine* fresh() { Engine* e = new Engine; e->prepare (SR); return e; }
static double noteHz (int n) { return 440.0 * std::pow (2.0, (n - 69) / 12.0); }

//  n sixteenths at 130: notes[i % count], velocity soft unless acc; each key up after half a step
static std::vector<Ev> line (int n, std::initializer_list<int> notes, double bpm = 130, bool allAccent = false)
{
    std::vector<Ev> ev; const double st = 15.0 / bpm; std::vector<int> nn (notes);
    for (int i = 0; i < n; ++i) { ev.push_back ({ S (i * st), 0, nn[(size_t) i % nn.size()], allAccent ? 1.f : 0.6f }); ev.push_back ({ S ((i + 0.5) * st), 1, nn[(size_t) i % nn.size()], 0 }); }
    return ev;
}
static void wild (Engine& e)
{
    for (int q : { p_la_amt, p_ls_amt, p_lo_amt, p_lp_amt, p_ld_amt, p_lf_amt }) e.setParamValue (q, 0.9f);
    for (int q : { p_la_wild, p_lp_wild, p_ld_wild }) e.setParamValue (q, 0.5f);
    e.setParamValue (p_engine, 7); e.setParamValue (p_filter, 2); e.setParamValue (p_room, 0.5f); e.setParamValue (p_reply, 0.7f); e.setParamValue (p_grudge, 0.8f);
    e.setParamValue (p_after, 0.7f); e.setParamValue (p_carry, 0.8f); e.setParamValue (p_drain, 0.4f);
}
static double corner (const std::vector<float>& y) { double hf = 0; for (size_t i = 2; i < y.size(); ++i) hf = std::max (hf, (double) std::fabs (y[i] - 2 * y[i - 1] + y[i - 2])); return hf; }
static double band (const std::vector<float>& y, double f0, double f1)      // rms between two frequencies, by a coarse sum of tones
{ double s = 0; int k = 0; for (double f = f0; f <= f1; f *= 1.06) { const double a = tone (y.data() + S (0.05), (long) y.size() - S (0.05), f, SR); s += a * a; ++k; } return std::sqrt (s / std::max (1, k)); }

void extrasChecks()
{
    std::printf ("\n== 8. the plain instrument is untouched\n");
    {   std::vector<Ev> ev; for (int k = 0; k < 2; ++k) for (auto x : line (16, { 33, 33, 45, 36, 31 })) { x.at += S (k * 16 * 15.0 / 130); ev.push_back (x); }
        ev.push_back ({ S (0.5), 0, 40, 1.f }); ev.push_back ({ S (0.9), 1, 40, 0 });
        //  DECAY is given in ms since 270101 (the stage-1 engine had 35 %, which is 447.74 ms), so the two are no longer equal bit for bit: the time constant differs in its last digit
        Engine* a = fresh(); a->setParamValue (p_decay, 447.744f); auto y = render (*a, ev, S (4.2), 64, 130); delete a;
        sylegacy::Engine* b = new sylegacy::Engine; b->prepare (SR); std::vector<float> z ((size_t) S (4.2)), r (64);
        { std::stable_sort (ev.begin(), ev.end(), evLess); size_t k = 0; long pos = 0; while (pos < S (4.2)) { while (k < ev.size() && ev[k].at <= pos) { if (ev[k].type == 0) b->noteOn (ev[k].a, ev[k].b); else b->noteOff (ev[k].a); ++k; }
            long len = std::min<long> (64, S (4.2) - pos); if (k < ev.size()) len = std::min (len, ev[k].at - pos); b->setTransport (130, 0, true); b->process (z.data() + pos, r.data(), (int) len); pos += len; } }
        delete b; std::vector<float> dz (y.size()); for (size_t i = 0; i < y.size(); ++i) dz[i] = y[i] - z[i];
        check (db (rms (dz) / rms (y)) < -90, "with lanes and extras at zero it is the engine of stage 1 (the difference is %.0f dB under the sound)", db (rms (dz) / rms (y)));
        Engine* c = fresh(); wild (*c); c->setParamValue (p_decay, 447.744f); c->setParamValue (p_plain, 1); std::vector<float> yr; auto w = render (*c, ev, S (4.2), 64, 130, nullptr, &yr); delete c;
        check (std::memcmp (w.data(), y.data(), y.size() * 4) == 0 && std::memcmp (yr.data(), y.data(), y.size() * 4) == 0, "PLAIN on, with everything else set wildly: the same samples again, on both sides");
        Engine* d = fresh(); wild (*d); auto q = render (*d, ev, S (4.2), 64, 130); delete d; std::vector<float> df (y.size()); for (size_t i = 0; i < y.size(); ++i) df[i] = q[i] - y[i];
        check (db (rms (df) / rms (y)) > -6, "(and PLAIN off, the same settings are far from it: %.1f dB)", db (rms (df) / rms (y))); }

    std::printf ("\n== 9. lanes\n");
    {   Engine* e = fresh(); e->setParamValue (p_la_amt, 1); e->setParamValue (p_lo_amt, 1); e->setParamValue (p_accvel, 128); e->setParamValue (p_restart, 0);
        const LaneData A = e->lane (L_ACCENT), O = e->lane (L_OCTAVE); int okA = 0, okO = 0, n = 0; const double st = 15.0 / 130;
        render (*e, line (40, { 36 }), S (40 * st), 16, 130, [&] (long pos, Engine& en) { const long k = pos / S (st); if (k < 40 && k >= n && pos - k * S (st) >= 480) { n = (int) k + 1;
            okA += en.meter().accent == (A.a[k % A.len] > 0.5f); okO += std::lrint (en.meter().pitch) == 36 + 12 * (int) O.a[k % O.len]; } });
        check (n == 40 && okA == 40 && okO == 40, "40 notes: accent and octave follow their lanes step by step, 16 and 5 long (%d and %d of %d right)", okA, okO, n);
        check (e->meter().noteCount == 40, "the lanes moved once per note: %ld steps for 40 notes", e->meter().noteCount); delete e; }
    {   Engine* e = fresh(); e->setParamValue (p_restart, 0); auto ev = line (6, { 36 });
        ev.push_back ({ S (0.02), 0, M_ACCENT, 1.f }); ev.push_back ({ S (0.2), 1, M_ACCENT, 0 }); ev.push_back ({ S (0.25), 0, M_HOLD, 1.f });
        render (*e, ev, S (0.8), 64, 130); check (e->meter().noteCount == 3, "marker keys do not move the lanes, and HOLD keeps them where they are (%ld steps: 3 notes before HOLD, 3 under it)", e->meter().noteCount); delete e; }
    {   Engine* e = fresh(); e->setParamValue (p_restart, 2); long atBar = -1, before = -1; const double st = 15.0 / 120;
        render (*e, line (20, { 36 }, 120), S (20 * st), 16, 120, [&] (long pos, Engine& en) { if (pos == S (15.5 * st)) before = en.meter().noteCount; if (pos == S (16.5 * st)) atBar = en.meter().noteCount; });
        check (before == 16 && atBar == 1, "RESTART every bar: 16 steps in the first bar, then from the first step again (%ld, then %ld)", before, atBar); delete e; }
    {   auto run = [&] () { Engine* e = fresh(); wild (*e); std::vector<float> r; auto y = render (*e, line (48, { 33, 36, 45, 31, 40 }), S (6.0), 64, 130, nullptr, &r); const std::string st = e->getState(); delete e; y.insert (y.end(), r.begin(), r.end()); return std::make_pair (y, st); };
        auto a = run(), b = run(); check (std::memcmp (a.first.data(), b.first.data(), a.first.size() * 4) == 0, "everything on, chaos and a drained battery included: two renders are the same samples");
        Engine* e = fresh(); e->lane (L_PLACE).len = 3; e->lane (L_DIRT).a[0] = 8; const std::string s1 = e->getState(); Engine* f = fresh(); const bool ok = f->setState (s1);
        check (ok && f->getState() == s1 && f->lane (L_PLACE).len == 3 && f->lane (L_DIRT).a[0] == 8, "the lanes go out as text and come back the same"); delete e; delete f; }

    std::printf ("\n== 10. a drive and a filter for each note\n");
    {   double base = 0, lo = 1e9, hi = -1e9; std::string sLo, sHi, all;
        for (int en = 0; en <= 8; ++en) { Engine* e = fresh(); e->setParamValue (p_engine, (float) en); e->setParamValue (p_drive, 0.7746f); e->setParamValue (p_cutoff, 0.6f);
            auto y = render (*e, line (16, { 33, 45, 36, 33 }), S (2.0)); delete e; const double l = db (rms (y)); if (en > 0) { char t[32]; std::snprintf (t, sizeof t, " %+.1f", l - base); all += t; } if (en == 0) base = l; else { if (l - base < lo) { lo = l - base; sLo = formatValue (p_engine, (float) en); } if (l - base > hi) { hi = l - base; sHi = formatValue (p_engine, (float) en); } } }
        check (lo > -3.0 && hi < 3.0, "the eight drives at DIRT 60 %% against no drive: from %+.1f dB (%s) to %+.1f dB (%s);%s", lo, sLo.c_str(), hi, sHi.c_str(), all.c_str());
        Engine* e = fresh(); e->setParamValue (p_engine, 8); e->setParamValue (p_drive, 1);
        auto y = render (*e, { { 0, 0, 33, 0.6f } }, S (1.0)); auto z = [&] { Engine* c = fresh(); auto q = render (*c, { { 0, 0, 33, 0.6f } }, S (1.0)); delete c; return q; } ();
        const double f1 = db (tone (y.data() + S (0.2), S (0.6), 55, SR)), f0 = db (tone (z.data() + S (0.2), S (0.6), 55, SR));
        check (std::fabs (f1 - f0) < 1.5, "SUPERNOVA at full: the 55 Hz fundamental moves %.2f dB (the bass does not go through the drive)", f1 - f0); delete e; }
    {   double lv[4]; for (int f = 0; f < 4; ++f) { Engine* e = fresh(); e->setParamValue (p_filter, (float) f); auto y = render (*e, line (16, { 33, 45, 36, 33 }), S (2.0)); delete e; lv[f] = db (rms (y)); }
        check (std::fabs (lv[1] - lv[0]) < 3 && std::fabs (lv[2] - lv[0]) < 3 && std::fabs (lv[3] - lv[0]) < 3, "the four filters on one line: SYRE %.1f, GROWL %.1f, SCREAM %.1f, LADDER %.1f dB", lv[0], lv[1], lv[2], lv[3]); }
    {   auto run = [&] (float amt) { Engine* e = fresh(); e->setParamValue (p_ld_amt, amt); e->setParamValue (p_lf_amt, amt); e->setParamValue (p_cutoff, 0.1f); e->setParamValue (p_envmod, 0.1f); e->setParamValue (p_reso, 0.2f); e->setParamValue (p_soft, 0.5f);
            int kinds = 0, last = -1; auto y = render (*e, line (24, { 33, 36, 31 }), S (3.0), 16, 130, [&] (long, Engine& en) { const int k = en.meter().engine * 4 + en.meter().filter; if (k != last) { ++kinds; last = k; } }); delete e;
            //  a click is a corner AT a note change that the sound between the changes does not have
            double at = 0, between = 0; const long stS = S (15.0 / 130); for (size_t i = 2; i < y.size(); ++i) { const double c = std::fabs (y[i] - 2 * y[i - 1] + y[i - 2]); const long ph = (long) i % stS; if (ph < S (0.004)) at = std::max (at, c); else if (ph > S (0.012) && ph < S (0.05)) between = std::max (between, c); }
            return std::make_pair (at / std::max (between, 1e-9), kinds); };
        const auto a = run (0), b = run (1);
        check (b.second > 8 && b.first < 3.0, "drive and filter changing from note to note (%d changes in 24 notes): the sharpest corner at a change is %.2f x the sharpest between changes (%.2f x without lanes)", b.second, b.first, a.first); }

    std::printf ("\n== 11. placing\n");
    {   auto place = [&] (float x, float y, float phones, std::vector<float>& L, std::vector<float>& R) { Engine* e = fresh(); e->setParamValue (p_lp_amt, 1); e->setParamValue (p_phones, phones); e->setParamValue (p_cutoff, 0.8f); e->setParamValue (p_restart, 0);
            LaneData& l = e->lane (L_PLACE); l.len = 1; l.a[0] = x; l.b[0] = y; L = render (*e, { { 0, 0, 33, 0.6f } }, S (1.0), 64, 120, nullptr, &R); delete e; };
        std::vector<float> L, R, FL, FR, BL, BR, PL, PR; place (-0.5f, 0.05f, 0, L, R);
        const double lowD = db (tone (L.data() + S (0.2), S (0.6), 55, SR) / tone (R.data() + S (0.2), S (0.6), 55, SR)), hiD = db (band (L, 1500, 6000) / band (R, 1500, 6000));
        check (std::fabs (lowD) < 0.5 && hiD > 5, "left on headphones: the 55 Hz fundamental is the same in both ears (%+.2f dB), the part above 1.5 kHz is %.1f dB stronger on the left", lowD, hiD);
        long lag = 0; { double best = -1; for (long d = -60; d <= 60; ++d) { double s = 0; for (long i = S (0.2); i < S (0.5); ++i) s += (double) (L[(size_t) i] - 0) * R[(size_t) (i + d)]; if (s > best) { best = s; lag = d; } } }
        std::vector<float> m (L.size()); for (size_t i = 0; i < L.size(); ++i) m[i] = 0.5f * (L[i] + R[i]);
        place (0, 0.35f, 0, FL, FR); check (db (rms (m) / rms (FL)) > -6, "its mono sum keeps the line: %.1f dB against the centred note", db (rms (m) / rms (FL)));
        place (0, 0.5f, 0, FL, FR); place (0, -0.5f, 0, BL, BR);
        check (db (band (BL, 3000, 9000) / band (FL, 3000, 9000)) < -3, "behind is darker than in front at the same distance: %.1f dB above 3 kHz", db (band (BL, 3000, 9000) / band (FL, 3000, 9000)));
        place (0, 1.0f, 0, FL, FR); place (0, 0.2f, 0, PL, PR); { const double fn = db (band (FL, 500, 4000) / band (PL, 500, 4000)); check (fn < -3 && fn > -20, "far is lower than near, and still usable: %.1f dB above 500 Hz", fn); }
        place (-0.5f, 0.05f, 1, L, R); check (db (band (L, 1500, 6000) / band (R, 1500, 6000)) > 9 && std::fabs (db (tone (L.data() + S (0.2), S (0.6), 55, SR) / tone (R.data() + S (0.2), S (0.6), 55, SR))) < 0.5, "on loudspeakers: left is left by %.1f dB above 1.5 kHz, the bass stays in the middle", db (band (L, 1500, 6000) / band (R, 1500, 6000)));
        (void) lag; }
    {   auto dist = [&] (float far, std::vector<float>& L) { Engine* e = fresh(); e->setParamValue (p_lx_amt, 1); e->setParamValue (p_cutoff, 0.8f); e->setParamValue (p_restart, 0); LaneData& l = e->lane (L_DIST); l.len = 1; l.a[0] = far;
            L = render (*e, { { 0, 0, 33, 0.6f }, { S (0.25), 1, 33, 0 } }, S (1.2), 64, 120); delete e; };
        std::vector<float> N, F; dist (0, N); dist (1, F);
        const double hi = db (band (F, 3000, 9000) / band (N, 3000, 9000)), mid = db (band (F, 400, 1500) / band (N, 400, 1500)), tailN = rms (N, S (0.45), S (0.7)), tailF = rms (F, S (0.45), S (0.7));
        check (hi < mid - 4 && mid < -3 && tailF > tailN * 4 && tailF > 2e-4, "DISTANCE lane alone: far is %.1f dB lower in the middle and %.1f dB lower above 3 kHz (muffled), and leaves %.1f x the tail of close (close is dry)", mid, hi, tailF / std::max (tailN, 1e-9));
        Engine* e = fresh(); e->setParamValue (p_lx_amt, 1); e->setParamValue (p_lp_amt, 1); e->setParamValue (p_restart, 0); e->lane (L_PLACE).len = 4; e->lane (L_DIST).len = 3; int combos[12] = {}, n = 0; const double st = 15.0 / 130; float lastX = 9, lastY = 9;
        render (*e, line (12, { 36 }), S (12 * st), 16, 130, [&] (long pos, Engine& en) { const long k = pos / S (st); if (k < 12 && k >= n && pos - k * S (st) >= 2400) { n = (int) k + 1; combos[k] = (int) std::lrint (en.meter().placeX * 50) * 1000 + (int) std::lrint (en.meter().placeY * 50); } });
        int distinct = 0; for (int a = 0; a < 12; ++a) { bool seen = false; for (int b = 0; b < a; ++b) seen = seen || combos[b] == combos[a]; distinct += ! seen; } (void) lastX; (void) lastY;
        check (distinct == 12, "direction (4 steps) and distance (3 steps) run against each other: %d different places in 12 notes", distinct); delete e; }
    {   Engine* e = fresh(); e->setParamValue (p_room, 1); e->setParamValue (p_lp_amt, 1); std::vector<float> R; auto y = render (*e, line (4, { 45 }), S (5.0), 64, 130, nullptr, &R);
        const double tail = rms (y, S (0.7), S (1.0)), end = std::max (rms (y, S (4.5), S (5.0)), rms (R, S (4.5), S (5.0)));
        check (tail > 1e-4 && end == 0, "ROOM leaves a tail (%.4f after the notes) that ends in exact silence (%.2e at the end)", tail, end); delete e; }

    std::printf ("\n== 12. the five extras\n");
    {   auto run = [&] (float carry) { Engine* e = fresh(); e->setParamValue (p_carry, carry); e->setParamValue (p_lp_amt, 1); e->setParamValue (p_slidet, 200); e->setParamValue (p_restart, 0);
            LaneData& l = e->lane (L_PLACE); l.len = 2; l.a[0] = -1; l.a[1] = 1; l.b[0] = l.b[1] = 0.3f; double x = 0;
            render (*e, { { 0, 0, 36, 0.6f }, { S (0.3), 0, 43, 0.6f } }, S (0.5), 16, 120, [&] (long pos, Engine& en) { if (pos == S (0.36)) x = en.meter().placeX; }); delete e; return x; };
        const double x0 = run (0), x1 = run (1);
        check (x0 > 0.9 && x1 < 0.3 && x1 > -0.9, "CARRY: 60 ms into a slide from left to right the note is at %+.2f with CARRY (on its way), at %+.2f without (already there)", x1, x0); }
    {   Engine* e = fresh(); e->setParamValue (p_grudge, 1); double first = -1, last = 0, other = 0; const double st = 15.0 / 130; auto ev = line (12, { 33 }, 130, true); ev.push_back ({ S (12 * st), 0, 40, 1.f });
        render (*e, ev, S (13 * st), 16, 130, [&] (long pos, Engine& en) { if (pos == 480) first = en.meter().anger; if (pos == S (11 * st) + 480) last = en.meter().anger; if (pos == S (12 * st) + 480) other = en.meter().anger; });
        check (first == 0 && last > 0.6 && other < 0.05, "GRUDGE: the first hit of a note is innocent (%.2f), its twelfth accent in a row is angry (%.2f), another note is innocent again (%.2f)", first, last, other); delete e; }
    {   auto run = [&] (float reply, bool hold) { Engine* e = fresh(); e->setParamValue (p_reply, reply); e->setParamValue (p_replytime, 3);
            auto y = render (*e, { { 0, 0, 45, 0.6f }, { S (hold ? 0.9 : 0.1), 1, 45, 0 } }, S (1.2), 64, 120); delete e; return y; };
        auto a = run (0.8f, false), b = run (0, false), c = run (0.8f, true); std::vector<float> d (c.size()); auto h = [&] { Engine* e = fresh(); auto y = render (*e, { { 0, 0, 45, 0.6f }, { S (0.9), 1, 45, 0 } }, S (1.2), 64, 120); delete e; return y; } ();
        for (size_t i = 0; i < d.size(); ++i) d[i] = c[i] - h[i];
        check (rms (a, S (0.52), S (0.6)) > 0.005 && rms (b, S (0.52), S (0.6)) == 0, "REPLY: a quarter note after a short note the second voice answers (%.4f; nothing without REPLY)", rms (a, S (0.52), S (0.6)));
        check (rms (d) < 1e-6, "IN THE GAPS: no answer while the played note still sounds"); }
    {   auto run = [&] (float drain) { Engine* e = fresh(); e->setParamValue (p_drain, drain); e->setParamValue (p_la_amt, 1); int acc = 0, seen = 0; const double st = 15.0 / 130;
            auto y = render (*e, line (64, { 36 }), S (64 * st), 16, 130, [&] (long pos, Engine& en) { const long k = pos / S (st); if (k >= seen && pos - k * S (st) >= 480) { seen = (int) k + 1; acc += en.meter().accent; } }); delete e; return std::make_pair (y, acc); };
        auto a = run (0), b = run (0.8f), c = run (0.8f);
        check (a.second != b.second && std::memcmp (b.first.data(), c.first.data(), b.first.size() * 4) == 0, "BATTERY DRAIN 80 %%: it misremembers (%d accents in 64 notes instead of %d), the same way each time", b.second, a.second); }
    {   auto run = [&] (float after) { Engine* e = fresh(); e->setParamValue (p_after, after); e->setParamValue (p_cutoff, 0.7f); auto y = render (*e, line (12, { 33, 45, 38 }), S (2.2)); delete e; return y; };
        auto a = run (0), b = run (1); std::vector<float> d (a.size()); for (size_t i = 0; i < d.size(); ++i) d[i] = b[i] - a[i];
        check (db (rms (d) / rms (a)) > -30 && db (rms (d) / rms (a)) < -3 && rms (b, S (2.0), S (2.2)) == 0, "AFTERIMAGE adds the last note's ring under the next (%.1f dB of the line), and ends with it", db (rms (d) / rms (a))); }

    std::printf ("\n== 13. everything on\n");
    {   Engine* e = fresh(); wild (*e); std::vector<float> r; auto y = render (*e, line (64, { 33, 36, 45, 31, 40, 33, 48 }), S (11.0), 64, 130, nullptr, &r); double pk = 0; for (float x : y) pk = std::max (pk, (double) std::fabs (x)); for (float x : r) pk = std::max (pk, (double) std::fabs (x));
        check (pk <= 1.0 && pk > 0.1 && rms (y, S (10.5), S (11.0)) == 0 && rms (r, S (10.5), S (11.0)) == 0, "64 notes with everything on: peak %.2f, and exact silence 3 s after the last", pk); delete e;
        double best = 1e9; for (int k = 0; k < 3; ++k) { Engine* c = fresh(); wild (*c); const auto t0 = std::chrono::steady_clock::now(); render (*c, line (64, { 33, 36, 45, 31, 40 }), S (7.4), 256, 130); best = std::min (best, std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / 7.4); delete c; }
        check (best < 0.15, "everything on costs %.1f %% of one core", best * 100); }
    {   Engine::benchBreak = 4; Engine* e = fresh(); e->setParamValue (p_engine, 8); e->setParamValue (p_drive, 1); e->setParamValue (p_cutoff, 1); e->setParamValue (p_reso, 0.3f);
        const size_t N = 1 << 16; auto y = render (*e, { { 0, 0, 72, 1.f } }, S (0.2) + (long) N); delete e; Engine::benchBreak = 0; const double f0 = noteHz (72);
        std::vector<std::complex<double>> a (N); for (size_t i = 0; i < N; ++i) { const double w = 0.35875 - 0.48829 * std::cos (2 * PI * i / N) + 0.14128 * std::cos (4 * PI * i / N) - 0.01168 * std::cos (6 * PI * i / N); a[i] = y[(size_t) S (0.2) + i] * w; }
        fft (a); const double f = peakNear (y.data() + S (0.2), 16384, f0, SR, 30); double har = 0, other = 0;
        for (size_t b = 8; b < N / 2; ++b) { const double hz = b * SR / N; if (hz > 20000) break; const double mag = std::abs (a[b]), q = hz / f, d = std::fabs (q - std::round (q)) * f * N / SR; if (d <= 8) har = std::max (har, mag); else other = std::max (other, mag); }
        check (db (other / har) < -45, "aliasing with the wildest drive (SUPERNOVA at full, C5): %.1f dB", db (other / har)); }
}
