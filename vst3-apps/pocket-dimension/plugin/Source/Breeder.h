#pragma once
/*  MUTATE, Pocket Dimension's part: what a kid may differ in, and how it is listened to.  The player's own stays (VOLUME, the
    keys and their scale, TUNE, LAND, HOLD, the song's ties and ducking), and so do FAMILY and the kept keys.            */
#include "Engine.h"
#include "../../../shared/Breed.h"
#include <cstdio>

namespace pd {

struct Breeder : mutate::Breeder
{
    int   level() const override { return P_trim; }
    float levelLo() const override { return specs()[P_trim].lo; }
    float levelHi() const override { return specs()[P_trim].hi; }

    static bool stays (int i)
    {
        switch (i) { case P_volume: case P_trim: case P_keys: case P_root: case P_scale: case P_voices: case P_vlev: case P_vcol: case P_tune: case P_land: case P_hold: case P_staya: case P_stayb: case P_lensync:
                     case P_kinship: case P_lowcut: case P_ddry: case P_dtail: case P_dlen: case P_etime: case P_vary: return true; default: return false; }
    }
    //  `more`: the words of the state that are no values: the seed, the blood, the curves and the kept keys
    mutate::Sound vary (const mutate::Sound& p, mutate::Rng& g, float amount) const override
    {
        mutate::Sound k = p;
        for (int i = 0; i < NUM_PARAMS; ++i)
        {
            if (stays (i)) continue;
            const Spec& s = specs()[i]; float& x = k.v[(size_t) i];
            if (i == P_copies1 || i == P_copies2) { if (g.uni() < .12f * amount) x = clampParam (i, x + (g.below (2) ? 1.f : -1.f)); continue; }
            if (i == P_ratio2) { if (g.uni() < .2f * amount) x = clampParam (i, x + (g.below (3) ? g.gauss() * 2.f : g.below (2) ? 12.f : -12.f)); continue; }
            if (s.kind == Kind::Choice) { int n = 1; for (const char* c = s.choices; *c; ++c) n += *c == '|'; x = (float) mutate::choice ((int) x, n, g, amount, i == P_rsync ? .04f : .10f); continue; }
            if (s.kind == Kind::Lin && s.lo < 0 && x == 0.f) { if (g.uni() > .10f * amount) continue; x = clampParam (i, (g.below (2) ? 1.f : -1.f) * .25f * s.hi); continue; }
            const float was = toNorm (i, x), now = mutate::knob (was, g, amount, s.lo == 0.f); if (now != was) x = fromNorm (i, now);
        }
        //  a curve drawn by hand bends a little; now and then the insides are drawn again
        std::string out; size_t a = 0; const bool seed = g.uni() < .25f * amount;
        while (a < p.more.size())
        {
            size_t z = p.more.find (' ', a); if (z == std::string::npos) z = p.more.size(); std::string w = p.more.substr (a, z - a); a = z + 1; if (w.empty()) continue;
            static const struct { const char* name; int shape; } C[4] = { { "pcurve=", P_pshp }, { "ccurve=", P_cshp }, { "fcurve=", P_fshp }, { "lcurve=", P_lshp } };
            if (seed && w.compare (0, 5, "seed=") == 0) { char b[32]; std::snprintf (b, sizeof b, "seed=%u", g.next() % 100000u); w = b; }
            for (const auto& c : C) if (w.compare (0, 7, c.name) == 0 && (int) k.v[(size_t) c.shape] == 7 && g.uni() < .6f)
            {
                std::string n = c.name; const char* q = w.c_str() + 7; float t, v; int used = 0; bool first = true;
                while (std::sscanf (q, "%f:%f%n", &t, &v, &used) == 2) { char b[48]; if (std::fabs (v) > 1e-4f || ! first) v = std::min (1.f, std::max (-1.f, v + .12f * g.gauss() * amount)); std::snprintf (b, sizeof b, "%s%.9g:%.9g", first ? "" : ",", t, v); n += b; first = false; q += used; if (*q != ',') break; ++q; }
                w = n;
            }
            out += (out.empty() ? "" : " ") + w;
        }
        k.more = out; return k;
    }
    static std::string state (const mutate::Sound& q) { std::string s = "PkDm1 " + q.more; char b[64]; for (int i = 0; i < NUM_PARAMS; ++i) { std::snprintf (b, sizeof b, " %s=%.9g", specs()[i].id, q.v[(size_t) i]); s += b; } return s; }
    static mutate::Sound sound (const Engine& e)
    {
        mutate::Sound q; for (int i = 0; i < NUM_PARAMS; ++i) q.v.push_back (e.getParam (i));
        const std::string s = e.saveState(); size_t a = 5;
        while (a < s.size()) { size_t z = s.find (' ', a); if (z == std::string::npos) z = s.size(); const std::string w = s.substr (a, z - a); a = z + 1; const size_t eq = w.find ('='); if (w.empty() || eq == std::string::npos || findParam (w.substr (0, eq).c_str()) >= 0) continue; q.more += (q.more.empty() ? "" : " ") + w; }
        return q;
    }
    mutate::Heard render (const mutate::Sound& q) const override
    {
        const double sr = 48000; const int B = 256; auto made = std::make_unique<Engine>(); Engine& e = *made; e.prepare (sr, B); e.loadState (state (q)); e.setParam (P_volume, 0.f); e.reset();
        //  as long as the event needs, up to four seconds
        const float len = std::max (.3f, q.v[P_len] * q.v[P_stretch]); const int n = (int) (sr * std::min (4.0, std::max (1.2, len * 1.2 + .6))) / B * B;
        mutate::Heard h; h.sr = sr; h.l.assign ((size_t) n, 0.f); h.r.assign ((size_t) n, 0.f); Transport t; t.bpm = 126; e.setTransport (t); e.noteOn (60, .8f);
        for (int a = 0; a < n; a += B) { if (a + B >= n * 3 / 4 && a < n * 3 / 4) e.noteOff (60); e.process (h.l.data() + a, h.r.data() + a, B); }
        return h;
    }
};

} // namespace pd
