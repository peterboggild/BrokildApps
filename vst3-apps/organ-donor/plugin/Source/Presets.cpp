// ORGAN DONOR - the factory patches. See Presets.h.
#include "Presets.h"
#include <cstring>
#include <cstdlib>
#include <string>

namespace od {

namespace {
struct Factory { const char* name; const char* group; const char* set; };

// trim = each patch's own level, set so every patch plays the same chord at about -19 LKFS (test/levelprobe.cpp)
// Drawbar registrations are written the organist's way in the comment: 16' 5 1/3' 8' | 4' 2 2/3' 2' | 1 3/5' 1 1/3' 1'
const Factory kFactory[] = {
    // ---------------------------------------------------------------------------------------------- TONEWHEEL
    { "888 TRIO", "TONEWHEEL",          // 888 000 000, 3rd percussion: the jazz trio sound
      "organ=0 u1=8 u2=8 u3=8 perc=1 perc_harm=1 perc_dec=0 vib_mode=5 vib_up=1 leslie_speed=0 drive=0.2 trim=2.5" },
    { "FULL GOSPEL", "TONEWHEEL",       // 888 888 888, Leslie fast
      "organ=0 u1=8 u2=8 u3=8 u4=8 u5=8 u6=8 u7=8 u8=8 u9=8 l3=8 l4=8 l5=6 vib_mode=5 leslie_speed=1 drive=0.35 p16=8 p8=5 trim=-6.4" },
    { "QUIET BALLAD", "TONEWHEEL",      // 00 8400 000, chorus, gentle
      "organ=0 u1=0 u2=0 u3=8 u4=4 vib_mode=5 click=0.3 drive=0.05 leak=0.45 p16=5 p8=2 trim=6.3" },
    { "HARD ROCK", "TONEWHEEL",         // 888 000 000 through a preamp pushed hard
      "organ=0 u1=8 u2=8 u3=8 vib_up=0 drive=0.78 click=0.65 leslie_speed=0 tone=0.8 trim=-2.4" },
    { "CHAPEL OF '68", "TONEWHEEL",     // 68 8600 000, C3, slow
      "organ=0 u1=6 u2=8 u3=8 u4=6 vib_mode=5 leak=0.5 drive=0.1 leslie_speed=0 trim=0.9" },
    { "BLUES SHUFFLE", "TONEWHEEL",     // 88 8800 000, soft 2nd percussion
      "organ=0 u1=8 u2=8 u3=8 u4=8 perc=1 perc_vol=1 perc_harm=0 vib_mode=5 drive=0.3 trim=-1.3" },
    { "SOLO 8 PERC", "TONEWHEEL",       // 00 8000 000 + 3rd percussion, no vibrato: the clean bebop line
      "organ=0 u1=0 u2=0 u3=8 perc=1 perc_harm=1 vib_up=0 click=0.6 drive=0.12 trim=4.8" },
    { "SPEED UP", "TONEWHEEL",          // 83 8000 004, V3, Leslie fast
      "organ=0 u1=8 u2=3 u3=8 u9=4 vib_mode=2 leslie_speed=1 drive=0.25 trim=0.2" },
    { "COMPING LOWER", "TONEWHEEL",     // upper 00 6802 000 over a lower 00 8800 000
      "organ=0 u1=0 u2=0 u3=6 u4=8 u6=2 l3=8 l4=8 vib_lo=1 vib_mode=4 drive=0.1 trim=5.6" },
    { "STOPPED ROTOR", "TONEWHEEL",     // 888 000 000 with the Leslie braked
      "organ=0 u1=8 u2=8 u3=8 leslie_speed=2 vib_up=0 drive=0.2 trim=-1.8" },
    { "WORN OUT", "TONEWHEEL",          // a tired organ: leakage, age, dirty contacts
      "organ=0 u1=8 u2=6 u3=8 u4=4 leak=0.9 age=0.9 click=0.9 drive=0.3 tone=0.55 trim=0.9" },
    // ---------------------------------------------------------------------------------------------- FARFISA
    { "FLUTE 8+4", "FARFISA",
      "organ=1 ff_t2=1 ff_t6=1 leslie=0 drive=0.05 trim=-2.4" },
    { "GARAGE 66", "FARFISA",
      "organ=1 ff_t2=1 ff_t5=1 ff_t6=1 ff_vib=1 ff_bright=0.7 leslie=0 drive=0.15 trim=-3.1" },
    { "SURF STRINGS", "FARFISA",
      "organ=1 ff_t1=1 ff_t5=1 ff_t7=1 ff_t2=0 ff_t6=0 ff_bright=0.9 ff_vib=2 leslie=0 drive=0.1 trim=-3.4" },
    { "REED SOLO", "FARFISA",
      "organ=1 ff_t2=0 ff_t6=0 ff_t3=1 ff_t4=1 ff_vib=1 leslie=0 drive=0.12 trim=0.2" },
    { "FULL COMPACT", "FARFISA",
      "organ=1 ff_t0=1 ff_t1=1 ff_t2=1 ff_t3=1 ff_t4=1 ff_t5=1 ff_t6=1 ff_t7=1 ff_t8=1 ff_bright=0.6 leslie=0 drive=0.2 trim=-6.1" },
    { "FARFISA ON A LESLIE", "FARFISA",
      "organ=1 ff_t2=1 ff_t5=1 ff_t6=1 leslie=1 leslie_speed=0 drive=0.25 trim=-3.1" },
    // ---------------------------------------------------------------------------------------------- VOX
    { "CONTINENTAL", "VOX",
      "organ=2 leslie=0 drive=0.05 trim=2.4" },
    { "VOX IV", "VOX",
      "organ=2 vx_16=0 vx_8=8 vx_4=8 vx_iv=6 vx_square=8 vx_sine=2 leslie=0 drive=0.12 trim=-1.3" },
    { "VOX FLUTE", "VOX",
      "organ=2 vx_8=8 vx_4=4 vx_sine=8 vx_square=0 vx_vib=1 leslie=0 trim=0.7" },
    { "VOX HOLLOW", "VOX",
      "organ=2 vx_16=8 vx_8=8 vx_iv=4 vx_square=6 vx_sine=4 vx_vib=1 leslie=0 drive=0.18 trim=4.1" },
    // dirty: the Continental through a cranked amp with its spring tank (the owner, 2026-12-11)
    { "FUZZ CONTINENTAL", "VOX",
      "organ=2 vx_8=8 vx_4=6 vx_square=8 vx_sine=0 leslie=0 drive=0.7 spring=0.35 spring_dwell=0.5 spring_tone=0.6 tone=0.65 trim=3.9" },
    { "BASEMENT SPRING", "VOX",
      "organ=2 vx_16=6 vx_8=8 vx_4=4 vx_square=8 vx_sine=2 leslie=0 drive=0.45 spring=0.6 spring_dwell=0.75 spring_tone=0.4 tone=0.6 trim=2.6" },
    { "GARAGE SCREAM", "VOX",
      "organ=2 vx_8=8 vx_4=8 vx_iv=8 vx_square=8 vx_sine=0 leslie=0 drive=0.9 spring=0.25 spring_dwell=0.45 spring_tone=0.55 tone=0.6 keypop=0.6 trim=-3.2" },
    { "SURF DRIP", "VOX",
      "organ=2 vx_8=8 vx_4=6 vx_square=6 vx_sine=4 vx_vib=1 leslie=0 drive=0.35 spring=0.8 spring_dwell=0.85 spring_tone=0.7 tone=0.7 trim=3.7" },
    { "BLOWN SPEAKER", "VOX",
      "organ=2 vx_16=8 vx_8=8 vx_iv=4 vx_square=8 vx_sine=0 leslie=0 drive=1 spring=0.45 spring_dwell=0.6 spring_tone=0.35 tone=0.45 keypop=0.8 trim=1.1" },
    // ---------------------------------------------------------------------------------------------- PIPES
    { "PRINCIPAL CHORUS", "PIPES",
      "organ=3 pp_gt_princ8=1 pp_gt_octave4=1 pp_gt_fifteenth=1 pp_gt_mixture=1 pp_pd_subbass16=1 pp_pd_princ16=1 pp_pd_octave8=1 pp_cp_gt_pd=1 trim=0.4" },
    { "FULL ORGAN", "PIPES",
      "organ=3 pp_gt_bourdon16=1 pp_gt_princ8=1 pp_gt_flute8=1 pp_gt_octave4=1 pp_gt_twelfth=1 pp_gt_fifteenth=1 pp_gt_mixture=1 pp_gt_trumpet8=1 "
      "pp_sw_princ4=1 pp_sw_scharf=1 pp_sw_trompette8=1 pp_cp_sw_gt=1 pp_cp_gt_pd=1 "
      "pp_pd_untersatz32=1 pp_pd_princ16=1 pp_pd_subbass16=1 pp_pd_octave8=1 pp_pd_choral4=1 pp_pd_posaune16=1 pp_pd_trumpet8=1 pp_room_size=3 trim=-2.8" },
    { "QUIET GEDACKT", "PIPES",
      "organ=3 pp_gt_princ8=0 pp_gt_octave4=0 pp_sw_gedackt8=1 pp_sw_salicional8=0 pp_swellbox=0.55 pp_room_size=1 trim=9" },
    { "VOIX CELESTE", "PIPES",
      "organ=3 pp_gt_princ8=0 pp_gt_octave4=0 pp_sw_gedackt8=0 pp_sw_salicional8=1 pp_sw_celeste8=1 pp_swellbox=0.7 pp_pd_octave8=0 trim=13.8" },
    { "CORNET", "PIPES",
      "organ=3 pp_gt_princ8=0 pp_gt_octave4=0 pp_sw_gedackt8=1 pp_sw_princ4=1 pp_sw_nazard=1 pp_sw_flautino2=1 pp_sw_tierce=1 trim=10.7" },
    { "TRUMPET TUNE", "PIPES",
      "organ=3 pp_gt_princ8=1 pp_gt_octave4=1 pp_gt_trumpet8=1 pp_sw_gedackt8=1 pp_pd_subbass16=1 pp_pd_octave8=1 trim=1" },
    { "32 FOOT", "PIPES",
      "organ=3 pp_gt_bourdon16=1 pp_gt_flute8=1 pp_pd_untersatz32=1 pp_pd_subbass16=1 pp_pd_princ16=1 pp_room_size=3 trim=-0.7" },
};
constexpr int kN = (int) (sizeof (kFactory) / sizeof (kFactory[0]));
}

int numFactory() { return kN; }
const char* factoryName (int i)     { return (i >= 0 && i < kN) ? kFactory[i].name : ""; }
const char* factoryGroup (int i)    { return (i >= 0 && i < kN) ? kFactory[i].group : ""; }
const char* factorySettings (int i) { return (i >= 0 && i < kN) ? kFactory[i].set : ""; }

int paramIndex (const char* id)
{
    const ParamSpec* s = paramSpecs();
    for (int k = 0; k < NUM_PARAMS; ++k) if (std::strcmp (s[k].id, id) == 0) return k;
    return -1;
}

int applyFactory (int i, float* v)
{
    const ParamSpec* s = paramSpecs();
    for (int k = 0; k < NUM_PARAMS; ++k) v[k] = s[k].def;
    if (i < 0 || i >= kN) return 0;
    int unknown = 0;
    const std::string set = kFactory[i].set;
    size_t p = 0;
    while (p < set.size())
    {
        while (p < set.size() && set[p] == ' ') ++p;
        const size_t e = set.find (' ', p);
        const std::string tok = set.substr (p, e == std::string::npos ? std::string::npos : e - p);
        p = e == std::string::npos ? set.size() : e;
        const size_t eq = tok.find ('=');
        if (eq == std::string::npos) continue;
        const int k = paramIndex (tok.substr (0, eq).c_str());
        if (k < 0) { ++unknown; continue; }
        v[k] = clampf ((float) std::atof (tok.c_str() + eq + 1), s[k].lo, s[k].hi);
    }
    return unknown;
}

} // namespace od
