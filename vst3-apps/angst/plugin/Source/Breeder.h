#pragma once
/*  MUTATE, Angst's part: what a kid may differ in, and how it is listened to.  The player's own stays (VOLUME, OCTAVE, GLIDE,
    the wheel, how it is played), and so do the ATTACK depths, which nobody hears in a note.                            */
#include "Engine.h"
#include "../../../shared/Breed.h"
#include <cstring>
#include <memory>
#include <mutex>

namespace an {

struct Breeder : mutate::Breeder
{
public:
    int   level() const override { return p_trim; }
    float levelLo() const override { return SPECS[p_trim].lo; }
    float levelHi() const override { return SPECS[p_trim].hi; }

    static bool stays (int i)
    {
        const Spec& s = SPECS[i];
        if (s.flags & (F_NOSTORE | F_DEPTH | F_MOMENT)) return true;
        switch (i) { case p_trim: case p_octave: case p_mode: case p_glide: case p_velocity: case p_wheel: case p_core_oct: case p_core_too: case p_rise: case p_calm: case p_keyfollow: return true; default: return false; }
    }
    mutate::Sound vary (const mutate::Sound& p, mutate::Rng& g, float amount) const override
    {
        mutate::Sound k = p;
        for (int i = 0; i < NUM_PARAMS; ++i)
        {
            if (stays (i)) continue;
            const Spec& s = SPECS[i]; float& x = k.v[(size_t) i];
            if (i == p_uni_voices) { if (g.uni() < .12f * amount) x = (float) std::min (7, std::max (1, (int) std::lround (x) + (g.below (2) ? 1 : -1) * (1 + g.below (2)))); continue; }
            if (i == p_a_pitch || i == p_b_pitch || i == p_aux1_int || i == p_aux2_int || i == p_aux3_int) { x = mutate::interval (x, s.lo, s.hi, g, amount, i == p_a_pitch ? .05f : .15f); continue; }
            if (numChoices (i) > 0) { x = (float) mutate::choice ((int) std::lround (x), numChoices (i), g, amount, i == p_b_beat ? .03f : .10f); continue; }
            if (i == p_b_fine) { if (g.uni() < .3f) x = std::min (20.f, std::max (-20.f, x + 5.f * g.gauss() * amount)); continue; }
            if (s.lo < 0 && x == 0.f) { if (g.uni() > .08f * amount) continue; x = (g.below (2) ? 1.f : -1.f) * .3f * s.hi; continue; }       // off, in the middle
            const float was = valueToNorm (i, x), now = mutate::knob (was, g, amount, s.lo == 0.f); if (now != was) x = normToValue (i, now);
        }
        //  an LFO or the envelope that got a target but no amount, or the other way round, would do nothing: the pair goes together
        for (const auto& q : { std::pair<int, int> { p_lfo1_target, p_lfo1_amt }, { p_lfo2_target, p_lfo2_amt }, { p_menv_target, p_menv_amt } })
            if (k.v[(size_t) q.first] > .5f && std::fabs (k.v[(size_t) q.second]) < .02f && k.v[(size_t) q.first] != p.v[(size_t) q.first]) k.v[(size_t) q.second] = (g.below (2) ? 1.f : -1.f) * (.15f + .35f * g.uni());
        return k;
    }
    mutate::Heard render (const mutate::Sound& q) const override
    {
        const double sr = 48000; const int n = (int) (1.5 * sr), off = (int) (1.0 * sr), B = 256;
        //  preparing an engine takes ten times as long as playing the note: those that are done are kept for the next
        std::unique_ptr<Engine> mine; { const std::lock_guard<std::mutex> l (lock); if (! spare.empty()) { mine = std::move (spare.back()); spare.pop_back(); } } if (! mine) { mine = std::make_unique<Engine>(); mine->prepare (sr, B); }
        Engine& e = *mine; e.allNotesOff(); for (int i = 0; i < NUM_PARAMS; ++i) e.setParamValue (i, q.v[(size_t) i]);
        e.setParamValue (p_volume, 0.f); e.setParamValue (p_morph, 0.f); e.setParamValue (p_attack, 0.f); e.reset();
        mutate::Heard h; h.sr = sr; h.l.assign ((size_t) n, 0.f); h.r.assign ((size_t) n, 0.f); e.noteOn (33, .8f);
        for (int a = 0; a < n; a += B) { if (a >= off && a - B < off) e.noteOff (33); e.setTransport (126, a / sr * 2.1, false); e.process (h.l.data() + a, h.r.data() + a, std::min (B, n - a)); }
        { const std::lock_guard<std::mutex> l (lock); if (spare.size() < 2) spare.push_back (std::move (mine)); } return h;
    }
private:
    mutable std::mutex lock; mutable std::vector<std::unique_ptr<Engine>> spare;
};

} // namespace an
