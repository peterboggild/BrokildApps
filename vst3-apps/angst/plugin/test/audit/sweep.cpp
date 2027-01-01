/*  au_sweep            every parameter from bottom to top in a setting where it ought to matter (JSON)
    au_sweep use        how the 63 factory sounds use each parameter (JSON)                                       */
#include "au.h"
#include <thread>
#include <atomic>
struct Job { int p; std::string tag; Ctx c; };
static std::vector<Job> jobs;
static void J (int p, const char* tag, std::vector<std::pair<int, float>> set, std::vector<h::Ev> ev = held (33, 1.0), double secs = 1.2, double a = 0.2, double b = 0.9, h::Transport tr = {}) { Ctx c; c.set = set; c.ev = ev; c.secs = secs; c.a = a; c.b = b; c.tr = tr; jobs.push_back ({ p, tag, c }); }
int main (int argc, char** argv)
{
    h::flushDenormals ();
    if (argc > 1 && std::string (argv[1]) == "use") {
        std::printf ("{\"names\":["); for (int k = 0; k < numPresets (); ++k) std::printf ("%s\"%s\"", k ? "," : "", preset (k).name); std::printf ("]");
        for (int i = 0; i < NUM_PARAMS; ++i) { std::vector<double> v; int set = 0; for (int k = 0; k < numPresets (); ++k) { Engine e; e.loadPreset (k); double x = e.getParamValue (i); v.push_back (x); set += std::fabs (x - SPECS[i].def) > 1e-6; }
            std::printf (",\n\"%s\":{\"set\":%d,\"v\":[", SPECS[i].id, set); for (size_t k = 0; k < v.size (); ++k) std::printf ("%s%.6g", k ? "," : "", v[k]); std::printf ("]}"); }
        std::printf ("}\n"); return 0;
    }
    auto N = [] (int n, double t, float v = .9f) { return held (n, t, v); };
    std::vector<h::Ev> two = { h::on (0.02, 33), h::on (0.8, 45), h::off (0.81, 33), h::off (3.4, 45) };
    for (float v : { .2f, .8f }) J (p_hit, v < .5 ? "snap 12" : "snap 12, crack 80", { { p_crack, v } }, N (33, .25), .35, .02, .2);
    J (p_weight, "", {}); J (p_bite, "", {}); J (p_bite, "open filter", { { p_cutoff, 6000.f } });
    static const char* DK[] = { "tube", "clip", "fold", "rectify", "crush", "amp" }; for (int k = 0; k < 6; ++k) J (p_dirt, DK[k], { { p_drive_kind, (float) k }, { p_cutoff, 2500.f } });
    J (p_menace, "", {}, N (33, 2.2), 2.4, .3, 2.0);
    static const char* FK[] = { "ladder", "scream", "comb", "throat" }; for (int k = 0; k < 4; ++k) { J (p_cutoff, FK[k], { { p_filt_type, (float) k }, { p_res, k == 2 ? .7f : .4f } }); J (p_res, FK[k], { { p_filt_type, (float) k }, { p_cutoff, 700.f } }); }
    J (p_cutoff, "ladder no dirt", { { p_dirt, 0.f }, { p_res, .1f }, { p_weight, .3f } });
    J (p_length, "sustain 0", { { p_amp_sustain, 0.f } }, N (33, 28), 30, .02, .3); J (p_length, "sustain 70 %", { { p_amp_sustain, .7f } }, N (33, 4), 5, .2, .9); J (p_length, "sustain 100 %", {}, N (33, 1), 2);
    J (p_core_shape, "core alone", { { p_a_level, 0.f }, { p_weight, .8f } }); J (p_core_oct, "", {});
    static const char* WK[] = { "saw", "pulse", "fold", "vox" }; for (int k = 0; k < 4; ++k) { J (p_a_shape, WK[k], { { p_a_wave, (float) k }, { p_cutoff, 3000.f }, { p_dirt, .2f } }); J (p_b_shape, WK[k], { { p_b_wave, (float) k }, { p_cutoff, 3000.f }, { p_dirt, .2f }, { p_a_level, 0.f }, { p_b_level, 1.f } }); }
    J (p_b_shape, "on the beat", { { p_b_beat, 5.f }, { p_b_level, 1.f }, { p_a_level, 0.f }, { p_cutoff, 3000.f } }, N (33, 1.8), 2, .1, 1.7, { true, 120 });
    J (p_a_wave, "", { { p_a_shape, .4f }, { p_cutoff, 3000.f } }); J (p_b_wave, "", { { p_b_shape, .4f }, { p_cutoff, 3000.f }, { p_b_level, 1.f }, { p_a_level, 0.f } });
    J (p_a_pitch, "", { { p_cutoff, 2500.f } }); J (p_a_level, "dirt 45", {}); J (p_a_level, "dirt 0", { { p_dirt, 0.f } }); J (p_b_pitch, "", { { p_b_level, 1.f }, { p_a_level, 0.f }, { p_cutoff, 2500.f } });
    J (p_b_fine, "", { { p_b_level, 1.f }, { p_cutoff, 2500.f } }, N (33, 3), 3.2, .3, 2.8); J (p_b_level, "dirt 45", { { p_cutoff, 2500.f } }); J (p_b_beat, "", { { p_b_level, 1.f }, { p_a_level, 0.f } }, N (33, 3.9), 4, .1, 3.8, { true, 120 });
    J (p_uni_voices, "", { { p_cutoff, 2500.f }, { p_uni_detune, .4f } }, N (33, 2), 2.2, .2, 1.8); J (p_uni_detune, "5 voices", { { p_cutoff, 2500.f }, { p_uni_voices, 5.f } }, N (33, 2), 2.2, .2, 1.8); J (p_width, "5 voices", { { p_cutoff, 2500.f }, { p_uni_voices, 5.f } }, N (33, 2), 2.2, .2, 1.8);
    static const char* RK[] = { "mix", "fm", "ring", "sync" };
    for (int a = 0; a < 3; ++a) { const int w = p_aux1_wave + a * 4;
        J (w, "mix", { { w + 2, .8f }, { w + 3, 0.f }, { p_cutoff, 3000.f } }); J (w, "fm", { { w + 2, .6f }, { w + 3, 1.f }, { p_cutoff, 3000.f } }); J (w, "sync", { { w + 2, .6f }, { w + 3, 3.f }, { p_cutoff, 3000.f } }); for (int r = 0; r < 4; ++r) { J (w + 1, RK[r], { { w, 1.f }, { w + 2, .6f }, { w + 3, (float) r }, { p_cutoff, 3000.f } }); J (w + 2, RK[r], { { w, r == 1 ? 0.f : 1.f }, { w + 1, 7.f }, { w + 3, (float) r }, { p_cutoff, 3000.f } }); } J (w + 3, "", { { w, 0.f }, { w + 1, 7.f }, { w + 2, .7f }, { p_cutoff, 3000.f } }); }
    J (p_filt_type, "", { { p_res, .5f } }); J (p_fenv_amt, "cutoff 300", { { p_cutoff, 300.f }, { p_fenv_decay, .4f } }); J (p_fenv_amt, "cutoff 900", { { p_fenv_decay, .4f } }); J (p_keyfollow, "note 24", {}, N (24, 1)); J (p_keyfollow, "note 60", {}, N (60, 1));
    J (p_drive_kind, "", { { p_dirt, .7f }, { p_cutoff, 2500.f } }); J (p_drive_pos, "", { { p_dirt, .7f }, { p_res, .6f } }); J (p_drive_fb, "dirt 45", { { p_cutoff, 2500.f } }); J (p_drive_fb, "dirt 15", { { p_cutoff, 2500.f }, { p_dirt, .15f } }); J (p_fb_tone, "feedback 60", { { p_cutoff, 2500.f }, { p_drive_fb, .6f } });
    J (p_snap, "hit 100", { { p_hit, 1.f }, { p_snap_time, .03f } }, N (33, .25), .35, .02, .2); J (p_snap_time, "hit 100", { { p_hit, 1.f }, { p_snap, 24.f } }, N (33, .5), .6, .02, .4); J (p_crack, "hit 100", { { p_hit, 1.f } }, N (33, .15), .2, .02, .12);
    J (p_amp_attack, "", {}, N (33, 2.5), 2.8, .1, 2.2); J (p_amp_sustain, "length 200 ms", { { p_length, .2f } }, N (33, 2), 2.2, .9, 1.8); J (p_amp_release, "length 600 ms", {}, N (33, .5), 12, .1, .45); J (p_amp_release, "length 30 ms", { { p_length, .03f } }, N (33, .5), 6, .1, .45); J (p_amp_release, "length 12 s", { { p_length, 12.f } }, N (33, .5), 24, .1, .45);
    auto F = [&] (std::vector<std::pair<int, float>> m) { std::vector<std::pair<int, float>> f = { { p_cutoff, 200.f }, { p_fenv_amt, .6f } }; f.insert (f.end (), m.begin (), m.end ()); return f; };
    J (p_fenv_attack, "", F ({}), N (33, 2.5), 2.8, .1, 2.2); J (p_fenv_decay, "", F ({}), N (33, 9), 9.2, .1, 1); J (p_fenv_sustain, "", F ({})); J (p_fenv_curve, "decay 1 s", F ({ { p_fenv_decay, 1.f } }), N (33, 1.2), 1.4, .1, 1.1);
    J (p_menv_target, "", { { p_menv_amt, .7f }, { p_fenv_sustain, .6f }, { p_drive_fb, .4f }, { p_cutoff, 1200.f } }); J (p_menv_amt, "cutoff", { { p_menv_target, 1.f }, { p_fenv_sustain, .6f } });
    for (int l = 0; l < 2; ++l) { const int b = l ? p_lfo2_rate : p_lfo1_rate; J (b, "to cutoff", { { b + 3, 1.f }, { b + 4, .5f } }, N (33, 4), 4.2, .1, 3.9); J (b, "20-200", { { b + 3, 1.f }, { b + 4, .5f }, { b + 5, 1.f } }, N (33, 2), 2.2, .1, 1.9); J (b, "200-2k", { { b + 3, 1.f }, { b + 4, .5f }, { b + 5, 2.f } }, N (33, 2), 2.2, .1, 1.9); J (b, "2-10k", { { b + 3, 1.f }, { b + 4, .5f }, { b + 5, 3.f } }, N (33, 2), 2.2, .1, 1.9);
        J (b + 1, "to cutoff", { { b + 3, 1.f }, { b + 4, .5f }, { b, .3f } }, N (33, 3.9), 4, .1, 3.8, { true, 120 }); J (b + 2, "", { { b + 3, 1.f }, { b + 4, .6f }, { b, 3.f } }, N (33, 2), 2.2, .1, 1.9);
        const std::vector<std::pair<int, float>> all = { { b + 4, .7f }, { b, 3.f }, { p_drive_fb, .4f }, { p_cutoff, 1200.f }, { p_b_level, .6f }, { p_aux1_role, 0.f }, { p_aux2_role, 0.f }, { p_aux1_level, .3f }, { p_aux2_level, .3f }, { p_aux3_level, .3f } }, none = { { b + 4, .7f }, { b, 3.f }, { p_drive_fb, 0.f }, { p_bite, 0.f }, { p_res, 0.f }, { p_cutoff, 1200.f }, { p_b_level, .6f }, { p_aux1_role, 0.f }, { p_aux2_role, 0.f } };
        for (int fast = 0; fast < 2; ++fast) { auto x = all, y = none; x.push_back ({ b + 5, (float) fast }); y.push_back ({ b + 5, (float) fast }); J (b + 3, fast ? "fast" : "slow", x, N (33, 2), 2.2, .1, 1.9); J (b + 3, fast ? "fast, base 0" : "slow, base 0", y, N (33, 2), 2.2, .1, 1.9); }
        J (b + 4, "cutoff 3 Hz", { { b + 3, 1.f }, { b, 3.f } }, N (33, 2), 2.2, .1, 1.9); J (b + 4, "pitch 3 Hz", { { b + 3, 8.f }, { b, 3.f } }, N (33, 2), 2.2, .1, 1.9); J (b + 5, "", { { b + 3, 1.f }, { b + 4, .5f } }, N (33, 2), 2.2, .1, 1.9); }
    J (p_mode, "overlap", { { p_glide, .2f }, { p_hit, .6f } }, two, 3.6, .2, .7); J (p_glide, "", {}, two, 3.6, .2, .7); J (p_octave, "", { { p_cutoff, 2500.f } }); { auto v = N (33, 1); v.push_back ({ 0.01, h::BEND, 0, 1.f }); J (p_bend_range, "bend up", {}, v); }
    J (p_velocity, "vel 32", {}, N (33, 1, .25f)); J (p_velocity, "vel 127", {}, N (33, 1, 1.f)); { auto v = N (33, 1); v.push_back ({ 0.01, h::WHEEL, 0, 1.f }); J (p_wheel, "wheel up", { { p_pd_throat, .8f } }, v); }
    J (p_glue, "trim 0", { { p_trim, 0.f }, { p_hit, .6f } }); J (p_trim, "", {}); J (p_volume, "", {});
    for (int k = 0; k < 9; ++k) { const int b = p_pa_flinch + 2 * k; std::vector<h::Ev> v = { h::on (.02, 33), h::off (.9, 33), h::on (1.0, 36), h::off (1.9, 36), h::on (2.0, 33), h::off (3.9, 33) }; J (b, "", { { p_hit, .4f } }, v, 4, .1, 3.8, { true, 120 }); v.push_back (h::par (.01, p_attack, 1)); J (b + 1, "attack held", { { p_hit, .4f }, { p_rise, .005f } }, v, 4, .1, 3.8, { true, 120 }); }
    { std::vector<h::Ev> v = { h::on (.02, 33), h::par (1, p_attack, 1), h::par (5, p_attack, 0), h::off (9.5, 33) }; J (p_attack, "", { { p_pd_throat, .9f } }); J (p_rise, "", { { p_pd_throat, .9f }, { p_calm, .01f } }, v, 10, .2, .9); J (p_calm, "", { { p_pd_throat, .9f }, { p_rise, .01f } }, v, 10, .2, .9); J (p_core_too, "", { { p_pa_choke, .8f }, { p_pa_tremor, .6f }, { p_weight, .8f } }); }
    std::vector<std::string> out (jobs.size ()); std::atomic<size_t> nx { 0 }; std::vector<std::thread> th; const int T = argc > 1 ? atoi (argv[1]) : 10;
    for (int t = 0; t < T; ++t) th.emplace_back ([&] { h::flushDenormals (); for (size_t k; (k = nx++) < jobs.size ();) { const auto& j = jobs[k]; const Spec& s = SPECS[j.p]; const bool st = s.kind == K_CHOICE || s.kind == K_INT || s.kind == K_ONOFF; const int cnt = s.kind == K_INT && s.hi - s.lo > 14 ? 13 : st ? (int) (s.hi - s.lo) + 1 : 11;
        std::string o = std::string ("{\"id\":\"") + s.id + "\",\"ctx\":\"" + j.tag + "\",\"rows\":["; std::vector<Grid> g; char b[600];
        for (int i = 0; i < cnt; ++i) { float v = st ? std::round (s.lo + (s.hi - s.lo) * i / (float) (cnt - 1)) : normToValue (j.p, i / (float) (cnt - 1)); auto x = run (j.c, { { j.p, v } }); auto m = measure (x, j.c.a, j.c.b); g.push_back (grid (x, j.c.secs < .7 ? 1024 : 4096)); char tx[48]; formatValue (j.p, v, tx, 48);
            std::snprintf (b, 600, "%s{\"v\":%.6g,\"t\":\"%s\",\"loud\":%.2f,\"peak\":%.3f,\"cen\":%.1f,\"sub\":%.1f,\"low\":%.1f,\"mid\":%.1f,\"hi\":%.1f,\"air\":%.1f,\"side\":%.1f,\"crest\":%.1f,\"dc\":%.1f,\"t90\":%.3f,\"t20\":%.3f,\"d\":%.3f}", i ? "," : "", v, tx, m.loud, m.peak, m.cen, m.sub, m.low, m.mid, m.hi, m.air, m.side, m.crest, m.dc, m.t90, m.t20, i ? dist (g[i - 1], g[i]) : 0.); o += b; }
        std::snprintf (b, 600, "],\"ends\":%.3f", dist (g[0], g.back ())); o += b; if (st) { o += ",\"same\":["; bool f = true; for (size_t a = 0; a < g.size (); ++a) for (size_t c = a + 1; c < g.size (); ++c) if (dist (g[a], g[c]) < .05) { std::snprintf (b, 600, "%s[%d,%d]", f ? "" : ",", (int) a, (int) c); o += b; f = false; } o += "]"; }
        out[k] = o + "}"; } });
    for (auto& t : th) t.join (); std::printf ("["); for (size_t k = 0; k < out.size (); ++k) std::printf ("%s\n%s", k ? "," : "", out[k].c_str ()); std::printf ("]\n");
}
