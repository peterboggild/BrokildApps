// Every control on every organ (owner, 2026-12-12: "go through all knobs and check that they work on all keyboards"):
// for each organ, every parameter its tab and the shared chain show is set to its low and its high end (a choice: each
// value) and the output compared with the patch as it was. A control that moves nothing is DEAD.
// Two players: "all" plays the upper, lower and pedal manuals (MIDI channels 1-3, as a MIDI file does), "one" plays one
// keyboard on channel 1 only (the usual case) - a control dead only for "one" is one a keyboard player cannot reach.
//   knobaudit [organ 0-3]
#include "../Source/Engine.h"
#include "../Source/Presets.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <memory>
#include <cstdlib>
using namespace od;

static int idOf (const char* id) { for (int i = 0; i < NUM_PARAMS; ++i) if (! std::strcmp (paramSpecs()[i].id, id)) return i; return -1; }

static std::vector<float> render (int organ, const std::vector<std::pair<int,float>>& sets, bool one)
{
    auto ep = std::make_unique<Engine>(); Engine& e = *ep; e.prepare (48000, 256);   // a fresh engine: no state carried over
    for (int i = 0; i < NUM_PARAMS; ++i) e.setParam (i, paramSpecs()[i].def);
    e.setParam (idOf ("organ"), (float) organ);
    e.setParam (idOf ("spring"), 0.3f);
    for (auto& s : sets) e.setParam (s.first, s.second);
    const int n = 48000 * 3, bs = 256; std::vector<float> out ((size_t) n * 2), L (bs), R (bs);
    for (int a = 0; a < n; a += bs)
    {
        auto at = [&](double s) { return a <= (int) (s * 48000) && (int) (s * 48000) < a + bs; };
        if (at (0.0)) { for (int k : { 60, 64, 67, 72 }) e.noteOn (0, k, 0.8f); e.noteOn (0, 41, 0.8f); if (! one) { e.noteOn (1, 48, 0.8f); e.noteOn (2, 36, 0.8f); } }
        if (at (0.7)) e.controller (0, 1, 127);
        if (at (0.9)) e.pitchBend (0, 1.0f);
        if (at (1.1)) e.pitchBend (0, 0.0f);
        if (at (1.4)) { for (int k : { 60, 64, 67, 72, 41 }) e.noteOff (0, k); if (! one) { e.noteOff (1, 48); e.noteOff (2, 36); } }
        if (at (1.6)) { for (int k : { 62, 65, 69 }) e.noteOn (0, k, 0.5f); if (! one) e.noteOn (1, 50, 0.5f); }
        if (at (2.4)) { for (int k : { 62, 65, 69 }) e.noteOff (0, k); if (! one) e.noteOff (1, 50); }
        e.render (L.data(), R.data(), bs);
        for (int i = 0; i < bs; ++i) { out[(size_t) (2 * (a + i))] = L[(size_t) i]; out[(size_t) (2 * (a + i)) + 1] = R[(size_t) i]; }
    }
    return out;
}
static double apart (const std::vector<float>& a, const std::vector<float>& b)
{
    double d = 0, s = 0; for (size_t i = 0; i < a.size(); ++i) { d += (a[i] - b[i]) * (a[i] - b[i]); s += a[i] * a[i]; }
    return s > 0 ? std::sqrt (d / s) : (d > 0 ? 1 : 0);
}

int main (int argc, char** argv)
{
    const char* names[] = { "TONEWHEEL", "FARFISA", "VOX", "PIPES" };
    // what each organ's tab shows (ui.html) plus the shared chain (not on PIPES, which has only VOLUME)
    const char* chain[] = { "drive", "leslie", "leslie_speed", "leslie_wheel", "leslie_bal", "leslie_mics", "tone", "swell", "volume", "trim", "spring", "spring_dwell", "spring_tone" };
    const char* keys[] = { "split", "split_key", "transpose", "bend_range" };
    std::vector<std::vector<std::string>> tabs (4);
    for (int b = 1; b <= 9; ++b) { tabs[0].push_back ("u" + std::to_string (b)); tabs[0].push_back ("l" + std::to_string (b)); }
    for (const char* s : { "p16", "p8", "perc", "perc_vol", "perc_dec", "perc_harm", "vib_mode", "vib_up", "vib_lo", "click", "leak", "age" }) tabs[0].push_back (s);
    for (int t = 0; t <= 8; ++t) tabs[1].push_back ("ff_t" + std::to_string (t));
    for (const char* s : { "ff_bright", "ff_vib", "ff_vib_rate", "c_lower", "c_pedal", "keypop" }) tabs[1].push_back (s);
    for (const char* s : { "vx_16", "vx_8", "vx_4", "vx_iv", "vx_sine", "vx_square", "vx_vib", "keypop", "c_lower", "c_pedal" }) tabs[2].push_back (s);
    for (int i = firstPipeParam(); i < NUM_PARAMS; ++i) tabs[3].push_back (paramSpecs()[i].id);
    for (int o = 0; o < 3; ++o) { for (auto* s : keys) tabs[(size_t) o].push_back (s); for (auto* s : chain) tabs[(size_t) o].push_back (s); }
    for (auto* s : keys) if (std::strcmp (s, "bend_range")) tabs[3].push_back (s);   // a pipe organ does not bend (the panel greys BEND there)
    tabs[3].push_back ("volume");

    int dead = 0, deadOne = 0;
    for (int o = 0; o < 4; ++o)
    {
        if (argc > 1 && std::atoi (argv[1]) != o) continue;
        std::printf ("== %s\n", names[o]);
        for (bool one : { false, true })
        {
            const auto base = render (o, {}, one), again = render (o, {}, one);
            if (apart (base, again) > 1e-6) std::printf ("  (not deterministic: %.2e)\n", apart (base, again));
            for (auto& id : tabs[(size_t) o])
            {
                const int p = idOf (id.c_str()); if (p < 0) { std::printf ("  ?? %s not in the table\n", id.c_str()); continue; }
                const auto& s = paramSpecs()[p];
                std::vector<std::pair<int,float>> ctx;
                if (id == "split_key") ctx.push_back ({ idOf ("split"), 1.0f });
                if (id == "perc_vol" || id == "perc_dec" || id == "perc_harm") ctx.push_back ({ idOf ("perc"), 1.0f });
                if (id == "leslie_bal" || id == "leslie_mics" || id == "leslie_speed") { ctx.push_back ({ idOf ("leslie"), 1.0f }); ctx.push_back ({ idOf ("leslie_wheel"), 0.0f }); }
                if (id == "spring_dwell" || id == "spring_tone") ctx.push_back ({ idOf ("spring"), 0.6f });
                if (id == "ff_vib_rate") ctx.push_back ({ idOf ("ff_vib"), 2.0f });
                if (id == "pp_trem_rate" || id == "pp_trem_depth") { ctx.push_back ({ idOf ("pp_sw_trem"), 1.0f }); ctx.push_back ({ idOf ("pp_gt_trem"), 1.0f }); }
                const auto ref = ctx.empty() ? base : render (o, ctx, one);
                double best = 0;
                std::vector<float> vals;
                if (s.kind == OD_KIND_CHOICE || s.kind == OD_KIND_INT || s.kind == OD_KIND_BAR) { for (float v = s.lo; v <= s.hi; v += (s.kind == OD_KIND_INT && s.hi - s.lo > 8 ? (s.hi - s.lo) / 4 : 1)) vals.push_back (v); }
                else vals = { s.lo, s.hi };
                for (float v : vals) { auto c = ctx; c.push_back ({ p, v }); best = std::max (best, apart (ref, render (o, c, one))); }
                const bool isDead = best < 1e-3;
                if (isDead) { if (one) ++deadOne; else ++dead; }
                if (isDead || std::getenv ("ALL")) std::printf ("  %-4s %-18s %-20s moves the sound %.1e %s\n", one ? "one" : "all", id.c_str(), s.label, best, isDead ? "  DEAD" : "");
            }
        }
    }
    std::printf ("%d dead with all three manuals played, %d dead from one keyboard\n", dead, deadOne);
    return dead ? 1 : 0;
}
