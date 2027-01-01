/*  anranges [break n] - what the check of 261231.4 found in the engine, kept as a test: three faults (F3, F5, F6) and the
    ranges set after it (R1 to R6).  Every line fails on 261231.4: build this file against that version's Engine.cpp.
    The measures are the audit's own (test/audit/au.h).                                                              */
#include "audit/au.h"
#include <cstdarg>
typedef std::vector<std::pair<int, float>> Set;
static int total = 0, bad = 0, fault = -1;
static void check (bool ok, const char* f, ...) { ++total; if (! ok) ++bad; std::printf (ok ? "  ok    " : "  FAIL  "); va_list a; va_start (a, f); std::vprintf (f, a); va_end (a); std::printf ("\n"); std::fflush (stdout); }
static std::unique_ptr<Engine> mk (const Set& s, int pre = -1) { auto e = std::make_unique<Engine> (); if (pre >= 0) e->loadPreset (pre); else plain (*e); for (auto [p, v] : s) e->setParamValue (p, v); e->prepare (48000, 256); return e; }
static float atNorm (int p, float n) { return normToValue (p, fault == 1 ? std::min (1.f, n + .3f) : n); }
//  the pitch by the rising zero crossings of the clean core
static double pitch (const std::vector<float>& m, double a, double b) { double first = -1, last = -1; int n = 0; for (size_t i = (size_t) (a * 48000) + 1; i < (size_t) (b * 48000); ++i) if (m[i - 1] < 0 && m[i] >= 0) { const double z = i - 1 + m[i - 1] / (m[i - 1] - m[i]); if (first < 0) first = z; else ++n; last = z; } return n ? n * 48000. / (last - first) : 0; }
static std::string shown (int p, float v) { char b[48]; formatValue (p, v, b, 48); return b; }
//  how much each tenth of a knob changes the sound
static std::vector<double> tenths (int p, const Set& s, const std::vector<h::Ev>& ev, double secs, int pre = -1, h::Transport tr = { true, 120 })
{
    std::vector<Grid> g; for (int i = 0; i <= 10; ++i) { auto e = mk (s, pre); e->setParamValue (p, atNorm (p, i * .1f)); g.push_back (grid (h::render (*e, 48000, secs, ev, 256, tr))); }
    std::vector<double> d; for (int i = 0; i < 10; ++i) d.push_back (dist (g[i], g[i + 1])); return d;
}
static std::string row (const std::vector<double>& d) { std::string s; char b[16]; for (double x : d) { std::snprintf (b, 16, " %.2f", x); s += b; } return s; }

int main (int argc, char** argv)
{
    h::flushDenormals (); if (argc > 2) fault = std::atoi (argv[2]);
    std::printf ("F3. GLIDE and the first note\n");
    for (float gl : { .1f, 2.f }) {
        auto e = mk ({ { p_glide, gl }, { p_weight, .5f }, { p_a_level, 0.f } }); auto x = h::render (*e, 48000, 4, { h::on (.02, 45), h::off (1, 45), h::on (1.5, 57) }); auto m = x.mono ();
        const double f = pitch (m, .03, .09), then = pitch (m, 1.51, 1.53 + gl * .05); check (std::fabs (h::cents (f, 110)) < 15, "GLIDE %s: the first A2 starts at %.1f Hz (110)", shown (p_glide, gl).c_str (), f); check (then < 200, "and the second note still slides, from %.0f Hz to 220", then);
    }
    std::printf ("F5. a fast LFO on a knob that stands at 0\n");
    for (auto [t, p, n] : std::vector<std::tuple<float, int, const char*>> { { 4.f, p_drive_fb, "FEEDBACK" }, { 12.f, p_bite, "BITE" } }) { Grid g[2]; for (int i = 0; i < 2; ++i) { auto e = mk ({ { p, 0.f }, { p_cutoff, 3000.f }, { p_dirt, .6f }, { p_lfo1_target, t }, { p_lfo1_range, 1.f }, { p_lfo1_rate, 1.f }, { p_lfo1_amt, i ? .8f : 0.f } }); g[i] = grid (h::render (*e, 48000, 1.2, held (33, 1.2))); } const double d = dist (g[0], g[1]); check (d > .25, "%s: %.2f dB apart with and without", n, d); }
    std::printf ("F6. B BEAT switched in a held note, B LEVEL 0\n");
    {
        auto e = mk ({ { p_a_level, 0.f }, { p_weight, .5f } }); auto ev = held (33, 4); ev.push_back (h::par (1.013, p_b_beat, 4)); ev.push_back (h::par (2.51, p_b_beat, 0)); auto m = h::render (*e, 48000, 3.5, ev, 256, { true, 120 }).mono ();
        auto corner = [&] (double a, double z) { double t = 0; for (size_t i = (size_t) (a * 48000); i < (size_t) (z * 48000); ++i) t = std::max<double> (t, std::fabs (m[i + 1] - 2 * m[i] + m[i - 1])); return h::db (t); };
        const double rest = corner (.5, .99), in = corner (1, 1.06), out = corner (2.49, 2.56); check (in < -55 && out < -55, "sharpest corner: %.0f dB steady, %.0f switched on, %.0f switched off", rest, in, out);
    }
    std::printf ("R1. RESONANCE on THROAT, each tenth\n");
    { std::vector<double> s (10); int n = 0; for (int k = 0; k < numPresets (); ++k) { auto e = mk ({}, k); if (std::lround (e->getParamValue (p_filt_type)) != 3) continue; auto d = tenths (p_res, {}, { h::on (.02, 33, .8f), h::off (.6, 33), h::on (.75, 38, .8f), h::off (1.35, 38) }, 1.6, k); for (int i = 0; i < 10; ++i) s[i] += d[i]; ++n; } for (auto& x : s) x /= n; double lo = 99, hi = 0; for (double x : s) { lo = std::min (lo, x); hi = std::max (hi, x); } check (n == 5 && hi < lo * 2, "the %d THROAT sounds:%s dB; the largest tenth is %.1f x the smallest", n, row (s).c_str (), hi / lo); }
    std::printf ("R2. CHOKE over notes of a beat or two\n");
    { std::vector<h::Ev> ev = { h::on (.02, 33), h::off (.9, 33), h::on (1, 36), h::off (1.9, 36), h::on (2, 33), h::off (3.9, 33) }; auto d = tenths (p_pa_choke, { { p_hit, .4f } }, ev, 4); double a = 0, all = 0; for (int i = 0; i < 10; ++i) { all += d[i]; if (i < 5) a += d[i]; } check (a > .2 * all && d[3] > 1.2, "each tenth:%s dB; the lower half does %.0f %% of it", row (d).c_str (), 100 * a / all); }
    std::printf ("R3. TUNNEL, one long note: half closed after\n");
    for (auto [k, want] : Set { { 2, 3.1f }, { 5, .5f }, { 10, .13f } }) { auto e = mk ({ { p_pa_tunnel, atNorm (p_pa_tunnel, k * .1f) } }); float a[48], b[48]; double t = -1; e->noteOn (33, .9f); for (int i = 0; i < 12000 && t < 0; ++i) { e->process (a, b, 48); if (e->meter ().panicLive[6] > .5f) t = i * .001; } check (std::fabs (t - want) < .05 + want * .12, "%3d %%: %.2f s (%.2f)", k * 10, t, want); }
    std::printf ("the panel's arc stands where the knob stands, and at the red mark with ATTACK held\n");
    { auto e = mk ({ { p_pa_choke, .3f }, { p_pa_tunnel, .4f }, { p_pd_choke, .8f }, { p_pd_tunnel, .9f } }); float a[48], b[48]; for (int i = 0; i < 300; ++i) e->process (a, b, 48); const float c = e->meter ().panic[1], t = e->meter ().panic[6]; e->setParamValue (p_attack, 1); for (int i = 0; i < 600; ++i) e->process (a, b, 48); const float c1 = e->meter ().panic[1], t1 = e->meter ().panic[6]; check (std::fabs (c - .3f) < .004f && std::fabs (t - .4f) < .004f && std::fabs (c1 - .8f) < .004f && std::fabs (t1 - .9f) < .004f, "CHOKE %.3f to %.3f, TUNNEL %.3f to %.3f", c, c1, t, t1); }
    std::printf ("R4. DIRT, the first tenths of the three hard drives\n");
    for (auto [k, most] : Set { { 3, 5.f }, { 4, 2.8f }, { 5, 1.5f } }) { auto d = tenths (p_dirt, { { p_drive_kind, k }, { p_cutoff, 2500.f } }, held (33, 1), 1.2); check (d[0] < most, "%s:%s dB", shown (p_drive_kind, k).c_str (), row (d).c_str ()); }
    std::printf ("R5. GLIDE, R6. VOLUME at their lowest place\n");
    { const float at = atNorm (p_glide, .18f); check (at > .0135f && at < .0165f, "15 ms stands at 18 %% of GLIDE's travel (%s there)", shown (p_glide, at).c_str ()); check (shown (p_glide, atNorm (p_glide, 0)) == "OFF" && shown (p_glide, normToValue (p_glide, .01f)) != "OFF", "the lowest place is %s, the next %s", shown (p_glide, atNorm (p_glide, 0)).c_str (), shown (p_glide, normToValue (p_glide, .01f)).c_str ()); }
    { auto lv = [&] (float n) { auto e = mk ({ { p_volume, atNorm (p_volume, n) } }); auto m = h::render (*e, 48000, 2, held (33, 2)).mono (); return h::db (h::rms (m, 48000, 90000)); }; const double off = lv (0), one = lv (.01f), top = lv (1); check (off < -180 && std::fabs (top - one - 35.64) < .3, "VOLUME %s: %.0f dB; one step up %.1f dB under the top", shown (p_volume, atNorm (p_volume, 0)).c_str (), off, top - one); }
    std::printf ("\n%d checks, %d failed - %s\n", total, bad, bad ? "FAILURES" : "ALL CLEAR"); return bad ? 1 : 0;
}
