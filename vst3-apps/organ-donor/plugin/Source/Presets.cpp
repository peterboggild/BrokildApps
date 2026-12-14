// ORGAN DONOR - the factory patches. See Presets.h.
#include "Presets.h"
#include <cstring>
#include <cstdlib>
#include <string>

namespace od {

namespace {
//  rack: the patch's own BWFX rack, written with ' for " so it reads like the rack's file format (sparse: what is not
//  named keeps its default). nullptr = the rack is cleared, as every patch before the WILD / GRITTY / ATMOSPHERIC ones.
struct Factory { const char* name; const char* group; const char* set; const char* rack; };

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
      "organ=0 u1=0 u2=0 u3=8 perc=1 perc_harm=1 vib_up=0 click=0.6 drive=0.12 trim=4.9" },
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
      "organ=1 ff_t1=1 ff_t5=1 ff_t7=1 ff_t2=0 ff_t6=0 ff_bright=0.9 ff_vib=2 leslie=0 drive=0.1 trim=-3.3" },
    { "REED SOLO", "FARFISA",
      "organ=1 ff_t2=0 ff_t6=0 ff_t3=1 ff_t4=1 ff_vib=1 leslie=0 drive=0.12 trim=0.2" },
    { "FULL COMPACT", "FARFISA",
      "organ=1 ff_t0=1 ff_t1=1 ff_t2=1 ff_t3=1 ff_t4=1 ff_t5=1 ff_t6=1 ff_t7=1 ff_t8=1 ff_bright=0.6 leslie=0 drive=0.2 trim=-6.1" },
    { "FARFISA ON A LESLIE", "FARFISA",
      "organ=1 ff_t2=1 ff_t5=1 ff_t6=1 leslie=1 leslie_speed=0 drive=0.25 trim=-3" },
    // ---------------------------------------------------------------------------------------------- VOX
    { "CONTINENTAL", "VOX",
      "organ=2 leslie=0 drive=0.05 trim=2.4" },
    { "VOX IV", "VOX",
      "organ=2 vx_16=0 vx_8=8 vx_4=8 vx_iv=6 vx_square=8 vx_sine=2 leslie=0 drive=0.12 trim=-1.3" },
    { "VOX FLUTE", "VOX",
      "organ=2 vx_8=8 vx_4=4 vx_sine=8 vx_square=0 vx_vib=1 leslie=0 trim=0.8" },
    { "VOX HOLLOW", "VOX",
      "organ=2 vx_16=8 vx_8=8 vx_iv=4 vx_square=6 vx_sine=4 vx_vib=1 leslie=0 drive=0.18 trim=4.1" },
    // dirty: the Continental through a cranked amp with its spring tank (the owner, 2026-12-11)
    { "FUZZ CONTINENTAL", "VOX",
      "organ=2 vx_8=8 vx_4=6 vx_square=8 vx_sine=0 leslie=0 drive=0.7 spring=0.35 spring_dwell=0.5 spring_tone=0.6 tone=0.65 trim=4" },
    { "BASEMENT SPRING", "VOX",
      "organ=2 vx_16=6 vx_8=8 vx_4=4 vx_square=8 vx_sine=2 leslie=0 drive=0.45 spring=0.6 spring_dwell=0.75 spring_tone=0.4 tone=0.6 trim=2.6" },
    { "GARAGE SCREAM", "VOX",
      "organ=2 vx_8=8 vx_4=8 vx_iv=8 vx_square=8 vx_sine=0 leslie=0 drive=0.9 spring=0.25 spring_dwell=0.45 spring_tone=0.55 tone=0.6 keypop=0.6 trim=-3.1" },
    { "SURF DRIP", "VOX",
      "organ=2 vx_8=8 vx_4=6 vx_square=6 vx_sine=4 vx_vib=1 leslie=0 drive=0.35 spring=0.8 spring_dwell=0.85 spring_tone=0.7 tone=0.7 trim=3.7" },
    { "BLOWN SPEAKER", "VOX",
      "organ=2 vx_16=8 vx_8=8 vx_iv=4 vx_square=8 vx_sine=0 leslie=0 drive=1 spring=0.45 spring_dwell=0.6 spring_tone=0.35 tone=0.45 keypop=0.8 trim=1.1" },
    // ---------------------------------------------------------------------------------------------- PIPES
    { "PRINCIPAL CHORUS", "PIPES",
      "organ=3 pp_gt_princ8=1 pp_gt_octave4=1 pp_gt_fifteenth=1 pp_gt_mixture=1 pp_pd_subbass16=1 pp_pd_princ16=1 pp_pd_octave8=1 pp_cp_gt_pd=1 trim=0.5" },
    { "FULL ORGAN", "PIPES",
      "organ=3 pp_gt_bourdon16=1 pp_gt_princ8=1 pp_gt_flute8=1 pp_gt_octave4=1 pp_gt_twelfth=1 pp_gt_fifteenth=1 pp_gt_mixture=1 pp_gt_trumpet8=1 "
      "pp_sw_princ4=1 pp_sw_scharf=1 pp_sw_trompette8=1 pp_cp_sw_gt=1 pp_cp_gt_pd=1 "
      "pp_pd_untersatz32=1 pp_pd_princ16=1 pp_pd_subbass16=1 pp_pd_octave8=1 pp_pd_choral4=1 pp_pd_posaune16=1 pp_pd_trumpet8=1 pp_room_size=3 trim=-2.7" },
    { "QUIET GEDACKT", "PIPES",
      "organ=3 pp_gt_princ8=0 pp_gt_octave4=0 pp_sw_gedackt8=1 pp_sw_salicional8=0 pp_cp_sw_gt=1 pp_swellbox=0.55 pp_room_size=1 trim=7.1" },
    { "VOIX CELESTE", "PIPES",
      "organ=3 pp_gt_princ8=0 pp_gt_octave4=0 pp_sw_gedackt8=0 pp_sw_salicional8=1 pp_sw_celeste8=1 pp_cp_sw_gt=1 pp_swellbox=0.7 pp_pd_octave8=0 trim=9" },
    { "CORNET", "PIPES",
      "organ=3 pp_gt_princ8=0 pp_gt_octave4=0 pp_sw_gedackt8=1 pp_sw_princ4=1 pp_cp_sw_gt=1 pp_sw_nazard=1 pp_sw_flautino2=1 pp_sw_tierce=1 trim=5.7" },
    { "TRUMPET TUNE", "PIPES",
      "organ=3 pp_gt_princ8=1 pp_gt_octave4=1 pp_gt_trumpet8=1 pp_sw_gedackt8=1 pp_pd_subbass16=1 pp_pd_octave8=1 trim=1" },
    { "32 FOOT", "PIPES",
      "organ=3 pp_gt_bourdon16=1 pp_gt_flute8=1 pp_pd_untersatz32=1 pp_pd_subbass16=1 pp_pd_princ16=1 pp_room_size=3 trim=-0.6" },

    //  The owner, 2026-12-12: "a greater selection of both more (1) wild, (2) gritty and (3) atmospheric presets where
    //  you use BWFX to build the soundstage". Each carries its rack; KIERANATOR patterns are 16 steps, one digit each:
    //  0 dry 1 retrig 2 tape stop 3 reverse 4 shuffle 5 pitch 6 crush 7 gate 8 random.
    // ---------------------------------------------------------------------------------------------- WILD
    { "ROTOR STORM", "WILD",            // 888 888 888 on a fast Leslie, a deep sweep and a dotted echo chasing it
      "organ=0 u4=8 u5=8 u6=8 u7=8 u8=8 u9=8 vib_mode=2 leslie_speed=1 drive=0.55 click=0.7 trim=-9.4",
      "{'order':['phaser','delay','reverb'],'modules':{'phaser':{'on':1,'p':{'mix':55,'rate':90,'depth':85}},"
      "'delay':{'on':1,'p':{'mix':30,'feedback':33,'character':1,'sync':4,'feel':2}},'reverb':{'on':1,'p':{'mix':18,'character':1,'length':260}}}}" },
    { "GREMLIN FAIR", "WILD",           // the bright Farfisa tabs, a seasick vibrato and an eighth-note echo
      "organ=1 ff_t1=1 ff_t5=1 ff_t7=1 ff_t8=1 ff_bright=0.9 ff_vib=2 ff_vib_rate=8 leslie=0 drive=0.25 trim=-6.9",
      "{'modules':{'trem':{'on':1,'p':{'mode':2,'rate':650,'depth':70}},'delay':{'on':1,'p':{'mix':32,'feedback':36,'sync':5,'character':1}},"
      "'shimmer':{'on':1,'p':{'mix':22,'size':60,'decay':55,'shimmer':70}}}}" },
    { "WARP CONTINENTAL", "WILD",       // the Vox chopped into sixteenths, thrown down a reverse hall
      "organ=2 vx_8=8 vx_4=8 vx_iv=6 vx_square=8 drive=0.45 leslie=0 trim=1.1",
      "{'order':['stutter','delay','reverb'],'modules':{'stutter':{'on':1,'p':{'amount':85,'sync':6}},"
      "'delay':{'on':1,'p':{'mix':28,'feedback':48,'sync':4,'feel':2}},'reverb':{'on':1,'p':{'mix':35,'character':4,'length':240}}}}" },
    { "BROKEN TRANSMISSION", "WILD",    // a tonewheel line cut up by the KIERANATOR and fed through a dying radio
      "organ=0 u1=8 u2=8 u3=8 u4=6 perc=1 drive=0.35 leslie_speed=0 trim=-3.6",
      "{'order':['kieranator','lofi','delay'],'modules':{'kieranator':{'on':1,'x':'1030200510304068','p':{'mix':100,'crush':55,'chaos':25}},"
      "'lofi':{'on':1,'p':{'crush':40,'dirt':45}},'delay':{'on':1,'p':{'mix':20,'feedback':40,'sync':5}}}}" },
    { "GLASS SHARDS", "WILD",           // only the top drawbars and the percussion, shattered by GLASS and a fast echo
      "organ=0 u1=0 u2=0 u3=0 u7=6 u8=8 u9=8 perc=1 perc_harm=1 perc_dec=0 vib_up=0 leslie=0 drive=0.1 trim=1.8",
      "{'modules':{'delay':{'on':1,'p':{'mix':35,'feedback':70,'sync':6,'feel':1}},'shimmer':{'on':1,'p':{'mix':30,'decay':70,'shimmer':80,'tone':70}}},"
      "'spectra':{'glass':{'on':1,'p':{'halo':80,'shine':90}}}}" },
    { "PINK ELEPHANT", "WILD",          // the Farfisa on psychedelic pink, swirling and smeared
      "organ=1 ff_t2=1 ff_t4=1 ff_t6=1 ff_vib=1 leslie=0 drive=0.15 trim=2.6",
      "{'modules':{'chorus':{'on':1,'p':{'mix':45,'rate':70,'depth':75}}},'spectra':{'pink':{'on':1,'p':{'swirl':85,'smear':70,'bloom':70}}}}" },
    { "TAPE MANIAC", "WILD",            // a worn tonewheel on a tape echo pushed as far as it will go and still die away
      "organ=0 u1=8 u2=6 u3=8 u4=4 age=0.6 drive=0.4 leslie_speed=0 trim=-0.8",
      "{'order':['trem','delay','reverb'],'modules':{'trem':{'on':1,'p':{'mode':2,'rate':120,'depth':45}},"
      "'delay':{'on':1,'p':{'mix':45,'time':140,'feedback':40,'character':1}},'reverb':{'on':1,'p':{'mix':15,'character':3,'length':200}}}}" },
    { "CATHEDRAL ACID", "WILD",         // the principal chorus through a sweeping phaser into a backwards cathedral
      "organ=3 pp_gt_fifteenth=1 pp_gt_mixture=1 pp_pd_princ16=1 pp_cp_gt_pd=1 pp_room_size=1 trim=1.3",
      "{'order':['phaser','reverb','shimmer'],'modules':{'phaser':{'on':1,'p':{'mix':50,'rate':25,'depth':90}},"
      "'reverb':{'on':1,'p':{'mix':38,'character':4,'length':420}},'shimmer':{'on':1,'p':{'mix':25,'size':80,'decay':75,'shimmer':65}}}}" },
    // ---------------------------------------------------------------------------------------------- GRITTY
    { "RUSTED GENERATOR", "GRITTY",     // a tired tonewheel, leaking and crackling, in a spring tank
      "organ=0 u1=8 u2=6 u3=8 u4=6 u6=4 leak=0.85 age=0.95 click=0.9 drive=0.65 tone=0.5 leslie_speed=0 spring=0.3 trim=-7.9",
      "{'order':['lofi','strip'],'modules':{'lofi':{'on':1,'p':{'crush':30,'dirt':60}},'strip':{'on':1,'p':{'amount':45,'low':3,'high':-4}}}}" },
    { "ASPHALT", "GRITTY",              // 888 000 000 with percussion into a cooked valve and a hard bus compressor
      "organ=0 perc=1 perc_harm=1 drive=0.85 click=0.8 tone=0.6 leslie_speed=0 trim=0.7",
      "{'order':['saturation','strip'],'modules':{'saturation':{'on':1,'p':{'drive':18,'tone':45,'mix':80}},"
      "'strip':{'on':1,'p':{'amount':60,'attack':8,'release':120,'lomid':2,'high':-3}}}}" },
    { "SCRAPYARD", "GRITTY",            // the full Farfisa ground through INDUSTRIAL BLACK
      "organ=1 ff_t0=1 ff_t1=1 ff_t3=1 ff_t5=1 ff_bright=0.7 leslie=0 drive=0.6 trim=-11.9",
      "{'modules':{'reverb':{'on':1,'p':{'mix':15,'character':0,'length':90}}},'spectra':{'black':{'on':1,'p':{'grind':75,'chop':25,'clang':40}}}}" },
    { "TRANSISTOR SNARL", "GRITTY",     // the Vox square into a cranked valve, dirt and a slapback
      "organ=2 vx_16=6 vx_8=8 vx_square=8 vx_sine=0 drive=1 tone=0.55 keypop=0.7 leslie=0 trim=-9.7",
      "{'order':['saturation','lofi','delay'],'modules':{'saturation':{'on':1,'p':{'drive':20,'tone':55,'mix':70}},"
      "'lofi':{'on':1,'p':{'crush':15,'dirt':55}},'delay':{'on':1,'p':{'mix':20,'time':110,'feedback':15}}}}" },
    { "BASEMENT DOOM", "GRITTY",        // 16' and 5 1/3' carrying it, slow rotor, a fat low end and a dark room
      "organ=0 u1=8 u2=8 u3=4 p16=8 p8=4 drive=0.75 tone=0.4 leslie_speed=0 trim=1.6",
      "{'order':['saturation','strip','reverb'],'modules':{'saturation':{'on':1,'p':{'drive':14,'tone':30,'mix':60}},"
      "'strip':{'on':1,'p':{'amount':50,'low':5,'himid':-3,'high':-8}},'reverb':{'on':1,'p':{'mix':22,'character':0,'length':160}}}}" },
    { "AM RADIO GOSPEL", "GRITTY",      // full gospel registration heard through a kitchen radio
      "organ=0 u4=8 u5=8 u6=8 u7=8 u8=8 u9=8 vib_mode=5 leslie_speed=1 drive=0.4 trim=-14.9",
      "{'order':['strip','lofi'],'modules':{'strip':{'on':1,'p':{'amount':40,'low':-12,'lomid':-4,'mid':6,'high':-12}},"
      "'lofi':{'on':1,'p':{'crush':65,'dirt':45}}}}" },
    { "IRON PIPES", "GRITTY",           // the reeds of the pipe organ ground through INDUSTRIAL BLACK
      "organ=3 pp_gt_princ8=0 pp_gt_octave4=0 pp_gt_trumpet8=1 pp_sw_gedackt8=0 pp_sw_salicional8=0 pp_sw_oboe8=1 pp_sw_trompette8=1 "
      "pp_cp_sw_gt=1 pp_pd_posaune16=1 pp_room_size=0 trim=-5.9",
      "{'modules':{'strip':{'on':1,'p':{'amount':40,'lomid':3}}},'spectra':{'black':{'on':1,'p':{'grind':65,'chop':10,'clang':55}}}}" },
    { "CHEAP AMP COMBO", "GRITTY",      // reed tabs through a small, chopping valve amp
      "organ=1 ff_t2=0 ff_t6=0 ff_t3=1 ff_t4=1 ff_t5=1 ff_vib=1 leslie=0 drive=0.7 tone=0.55 trim=3.1",
      "{'order':['saturation','trem','reverb'],'modules':{'saturation':{'on':1,'p':{'drive':16,'tone':50,'mix':75}},"
      "'trem':{'on':1,'p':{'mode':1,'depth':60,'sync':5}},'reverb':{'on':1,'p':{'mix':18,'character':3,'length':150}}}}" },
    // ---------------------------------------------------------------------------------------------- ATMOSPHERIC
    { "NIGHT SHIFT", "ATMOSPHERIC",     // 00 8040 000 on a slow rotor, a long hall and a slow dotted echo
      "organ=0 u1=0 u2=0 u3=8 u5=4 vib_mode=5 click=0.2 drive=0.05 leslie_speed=0 trim=6",
      "{'order':['delay','reverb'],'modules':{'delay':{'on':1,'p':{'mix':22,'feedback':35,'sync':4,'feel':2,'character':1}},"
      "'reverb':{'on':1,'p':{'mix':35,'character':1,'length':480}}}}" },
    { "ICE FIELD", "ATMOSPHERIC",       // the Vox's sine flute on an ensemble into a slow shimmer
      "organ=2 vx_8=8 vx_4=4 vx_sine=8 vx_square=0 vx_vib=1 leslie=0 trim=-2.1",
      "{'modules':{'chorus':{'on':1,'p':{'mix':45,'rate':25,'depth':60}},'shimmer':{'on':1,'p':{'mix':45,'size':85,'decay':85,'shimmer':60,'tone':45}}}}" },
    { "DISTANT CHAPEL", "ATMOSPHERIC",   // salicional and celeste heard from far down the nave
      "organ=3 pp_gt_princ8=0 pp_gt_octave4=0 pp_sw_celeste8=1 pp_cp_sw_gt=1 pp_swellbox=0.5 pp_room_size=3 pp_room=0.8 trim=9.8",
      "{'order':['strip','reverb'],'modules':{'strip':{'on':1,'p':{'amount':10,'himid':-3,'high':-7}},'reverb':{'on':1,'p':{'mix':45,'character':1,'length':600}}}}" },
    { "FOG BANK", "ATMOSPHERIC",        // Farfisa flutes smeared by PINK and lost in a hall
      "organ=1 ff_vib=1 ff_vib_rate=4.5 ff_bright=0.3 leslie=0 drive=0.05 trim=3.9",
      "{'modules':{'reverb':{'on':1,'p':{'mix':40,'character':1,'length':520}}},'spectra':{'pink':{'on':1,'p':{'swirl':25,'smear':85,'bloom':60}}}}" },
    { "UNDER THE ICE", "ATMOSPHERIC",   // 32' and bourdon through a slow sweep, muffled, in a cathedral
      "organ=3 pp_gt_princ8=0 pp_gt_octave4=0 pp_gt_bourdon16=1 pp_gt_flute8=1 pp_pd_untersatz32=1 pp_room_size=3 trim=5.9",
      "{'order':['phaser','strip','reverb'],'modules':{'phaser':{'on':1,'p':{'mix':40,'rate':8,'depth':80}},"
      "'strip':{'on':1,'p':{'amount':10,'mid':-3,'himid':-6,'high':-10}},'reverb':{'on':1,'p':{'mix':40,'character':1,'length':560}}}}" },
    { "SLOW MOTION GOSPEL", "ATMOSPHERIC", // a gospel chord on a slow rotor, a long tape echo and GLASS
      "organ=0 u4=6 u5=4 vib_mode=5 leslie_speed=0 drive=0.15 trim=-0.6",
      "{'modules':{'delay':{'on':1,'p':{'mix':25,'time':620,'feedback':36,'character':1}},'reverb':{'on':1,'p':{'mix':30,'character':2,'length':380}}},"
      "'spectra':{'glass':{'on':1,'pr':0.6,'p':{'halo':60,'shine':40}}}}" },
    { "AFTER THE STORM", "ATMOSPHERIC", // the hollow Vox in its spring tank, a plate and a long echo
      "organ=2 vx_16=8 vx_8=8 vx_iv=4 vx_square=4 vx_sine=6 vx_vib=1 leslie=0 spring=0.4 spring_dwell=0.6 trim=2.5",
      "{'order':['delay','reverb'],'modules':{'delay':{'on':1,'p':{'mix':22,'time':460,'feedback':35,'offset':40,'character':1}},"
      "'reverb':{'on':1,'p':{'mix':32,'character':2,'length':420}}}}" },
    { "STARLIGHT MOTEL", "ATMOSPHERIC", // Farfisa reeds on a brownface swirl into a shimmering plate
      "organ=1 ff_t3=1 ff_t6=1 ff_t2=0 ff_bright=0.45 leslie=0 drive=0.1 trim=3.3",
      "{'order':['trem','shimmer','reverb'],'modules':{'trem':{'on':1,'p':{'mode':0,'rate':180,'depth':55}},"
      "'shimmer':{'on':1,'p':{'mix':30,'size':70,'decay':70,'shimmer':40}},'reverb':{'on':1,'p':{'mix':22,'character':2,'length':300}}}}" },
};
constexpr int kN = (int) (sizeof (kFactory) / sizeof (kFactory[0]));
}

int numFactory() { return kN; }
const char* factoryName (int i)     { return (i >= 0 && i < kN) ? kFactory[i].name : ""; }
const char* factoryGroup (int i)    { return (i >= 0 && i < kN) ? kFactory[i].group : ""; }
const char* factorySettings (int i) { return (i >= 0 && i < kN) ? kFactory[i].set : ""; }
std::string factoryRack (int i)
{
    std::string s = (i >= 0 && i < kN && kFactory[i].rack != nullptr) ? kFactory[i].rack : "";
    for (auto& c : s) if (c == '\'') c = '"';
    return s;
}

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
