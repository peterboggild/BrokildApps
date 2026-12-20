#include "at_presets.h"

#include <cstring>

namespace at
{

namespace
{
#define AT_VALUES(name, ...) const PresetValue name[] = { __VA_ARGS__ };
#define AT_N(name) (int) (sizeof (name) / sizeof (name[0]))

    // ---- ACOUSTIC: both heads, a wooden shell, a stick ----------------------------
    AT_VALUES (vStudio,  {"level",1.6f},{"tune",175},{"drop",2},{"bend",40},{"decay",700},{"ring",0.4f},
               {"reso",2},{"bloom",0.7f},{"shell",0.3f},{"strike",0.3f},{"stick",0.4f},
               {"room",0.15f},{"attack",0.15f},{"comp",0.3f},{"speed",0.55f})
    AT_VALUES (vRock,    {"level",1.3f},{"tune",155},{"spread",4},{"drop",3},{"bend",50},{"decay",1100},{"ring",0.55f},
               {"reso",2.5f},{"bloom",0.85f},{"shell",0.35f},{"strike",0.35f},{"stick",0.55f},
               {"room",0.3f},{"attack",0.25f},{"drive",0.12f},{"comp",0.45f},{"speed",0.65f})
    AT_VALUES (vJazz,    {"level",-2.8f},{"tune",235},{"spread",4.5f},{"drop",1.5f},{"decay",900},{"ring",0.75f},
               {"reso",0},{"bloom",0.9f},{"shell",0.35f},{"strike",0.4f},{"stick",0.3f},{"room",0.25f},{"velo",0.75f})
    AT_VALUES (vDead,    {"level",4.2f},{"tune",140},{"spread",3},{"drop",1},{"bend",30},{"decay",320},{"ring",0},
               {"reso",0},{"bloom",0},{"shell",0.2f},{"strike",0.2f},{"stick",0.35f},
               {"colour",0.75f},{"comp",0.35f},{"speed",0.6f})
    AT_VALUES (vConcert, {"level",0.1f},{"tune",205},{"spread",2},{"drop",1.5f},{"decay",600},{"ring",0.5f},
               {"bloom",0},{"shell",0.2f},{"strike",0.3f},{"stick",0.45f},{"room",0.3f})
    AT_VALUES (vFloor,   {"level",-0.9f},{"tune",130},{"spread",3},{"drop",3.5f},{"bend",70},{"decay",1600},{"ring",0.5f},
               {"reso",3},{"bloom",1},{"shell",0.3f},{"strike",0.3f},{"stick",0.45f},{"room",0.35f},{"sustain",0.2f})
    AT_VALUES (vMallet,  {"level",-0.4f},{"tune",165},{"drop",1},{"decay",1400},{"ring",0.6f},{"reso",0},{"bloom",0.8f},
               {"shell",0.15f},{"strike",0.05f},{"stick",0},{"room",0.4f},{"velo",0.7f})
    AT_VALUES (vRoto,    {"level",-1.1f},{"tune",265},{"spread",3},{"drop",2},{"bend",30},{"decay",350},{"ring",0.5f},
               {"bloom",0},{"shell",0},{"strike",0.35f},{"stick",0.5f},{"room",0.15f})
    AT_VALUES (vBuzz,    {"level",0},{"tune",170},{"drop",2},{"decay",800},{"ring",0.45f},{"reso",1},{"bloom",0.75f},
               {"shell",0.3f},{"buzz",0.55f},{"strike",0.3f},{"stick",0.4f},{"room",0.2f})

    // ---- EIGHTIES --------------------------------------------------------------------
    AT_VALUES (vGated,   {"level",2},{"tune",150},{"drop",4},{"bend",60},{"decay",1300},{"ring",0.5f},
               {"reso",2},{"bloom",0.8f},{"strike",0.4f},{"stick",0.5f},
               {"room",0.8f},{"gate",330},{"attack",0.3f},{"comp",0.55f},{"speed",0.7f})
    AT_VALUES (vBigRoom, {"level",0.9f},{"tune",145},{"drop",3},{"bend",55},{"decay",1500},{"ring",0.55f},
               {"reso",2.5f},{"bloom",0.9f},{"strike",0.35f},{"stick",0.5f},{"room",0.85f},{"comp",0.4f})
    AT_VALUES (vSimmons, {"level",-1.8f},{"skin",0},{"wave",0.7f},{"tune",220},{"spread",3.5f},{"drop",14},{"bend",120},
               {"decay",900},{"noise",0.3f},{"stick",0.1f},{"bloom",0},{"shell",0},{"room",0.4f},{"gate",450})
    AT_VALUES (vLinn,    {"level",1.4f},{"skin",0.85f},{"tune",170},{"drop",2},{"decay",650},{"ring",0.35f},{"bloom",0.6f},
               {"shell",0.25f},{"stick",0.4f},{"grit",0.45f},{"room",0.2f})
    AT_VALUES (vDmx,     {"level",2.5f},{"skin",0.8f},{"tune",160},{"drop",3},{"decay",800},{"ring",0.4f},{"bloom",0.7f},
               {"shell",0.25f},{"stick",0.4f},{"grit",0.55f},{"room",0.3f},{"comp",0.25f})

    // ---- MACHINES -----------------------------------------------------------------------
    AT_VALUES (v808,     {"level",1.9f},{"skin",0},{"wave",0},{"tune",190},{"spread",4},{"drop",3},{"bend",25},
               {"decay",420},{"noise",0.12f},{"stick",0},{"bloom",0},{"shell",0})
    AT_VALUES (v808Long, {"level",-2.9f},{"skin",0},{"wave",0},{"tune",170},{"spread",4},{"drop",6},{"bend",80},
               {"decay",1500},{"noise",0.05f},{"stick",0},{"bloom",0},{"shell",0})
    AT_VALUES (v909,     {"level",3.4f},{"skin",0},{"wave",0.5f},{"tune",200},{"spread",4},{"drop",7},{"bend",18},
               {"decay",450},{"noise",0.3f},{"stick",0.1f},{"bloom",0},{"shell",0})
    AT_VALUES (vSyndrum, {"level",-0.4f},{"skin",0},{"wave",0},{"tune",300},{"spread",3},{"drop",18},{"bend",200},
               {"decay",700},{"noise",0.1f},{"stick",0},{"bloom",0},{"shell",0},{"room",0.25f})
    AT_VALUES (vSp1200,  {"level",1.6f},{"skin",0.85f},{"tune",165},{"drop",2.5f},{"decay",700},{"ring",0.4f},{"bloom",0.7f},
               {"shell",0.25f},{"stick",0.45f},{"grit",0.32f},{"drive",0.25f},{"colour",0.5f},{"comp",0.5f})

    // ---- DUB ----------------------------------------------------------------------------
    AT_VALUES (vDub,     {"level",0.1f},{"tune",160},{"drop",2},{"decay",900},{"ring",0.45f},{"reso",1},{"bloom",0.7f},
               {"shell",0.25f},{"strike",0.3f},{"stick",0.35f},{"room",0.2f},{"echo",0.5f},{"time",3},{"colour",0.6f})
    AT_VALUES (vTribal,  {"level",-0.7f},{"tune",130},{"spread",2.5f},{"drop",2},{"decay",1200},{"ring",0.6f},{"reso",1.5f},
               {"bloom",0.8f},{"shell",0.3f},{"strike",0.25f},{"stick",0.2f},{"room",0.45f},{"sustain",0.25f})

    // ---- INDUSTRIAL and MODERN ------------------------------------------------------------
    AT_VALUES (vIndust,  {"level",-1.7f},{"tune",140},{"drop",3},{"decay",900},{"ring",0.7f},{"reso",2},{"bloom",0.8f},
               {"shell",0.6f},{"strike",0.6f},{"stick",0.6f},{"room",0.5f},{"gate",380},
               {"drive",0.6f},{"engine",2},{"colour",0.7f})
    AT_VALUES (vMetal,   {"level",-1.5f},{"tune",150},{"drop",4},{"decay",800},{"ring",0.6f},{"reso",2},{"bloom",0.8f},
               {"shell",0.5f},{"strike",0.5f},{"stick",0.55f},{"drive",0.8f},{"engine",3},{"comp",0.6f},{"speed",0.7f})
    AT_VALUES (vTechno,  {"level",-0.2f},{"skin",0.2f},{"wave",0.4f},{"tune",180},{"drop",6},{"bend",25},{"decay",350},
               {"noise",0.15f},{"bloom",0.3f},{"stick",0.2f},{"drive",0.3f},{"engine",2},{"room",0.2f},{"comp",0.4f})
    AT_VALUES (vLofi,    {"level",2.1f},{"tune",170},{"drop",2},{"decay",650},{"ring",0.4f},{"bloom",0.7f},{"shell",0.25f},
               {"stick",0.35f},{"grit",0.4f},{"colour",0.5f},{"room",0.2f},{"comp",0.3f},{"velo",0.8f})

    // ---- FREDEDRUMS: fitted to recordings (DRUMS-BUGLIST 10, 261216) -----------------------
    //  A TAMA Starclassic Bubinga kit (One Kit Wonder - Metal, the band drummer's render),
    //  fitted per tom by test/fit.cpp; this preset is the three fits as one kit: the 10" is
    //  the high tom, the 12" the mid tom and the 14" the floor tom (GM 50, 48, 45). The
    //  Beetmachine kit FREDEDRUMS carries each tom's own fit.
    //  261217.1: round 2 (OVERTONE and HIGHS fitted too); each control the median of the three fits,
    //  SPREAD the least-squares interval for the 10", 12" and 14" (19 and -6 cents from the fits).
    AT_VALUES (vTamaScb, {"level",0.9f},{"tune",137.5f},{"spread",5.28f},{"drop",0},{"decay",2151},{"ring",0.704f},
               {"reso",-1.4f},{"bloom",0.196f},{"shell",0.439f},{"strike",0.145f},{"stick",0.488f},{"velo",1},
               {"attack",-0.415f},{"sustain",0.189f},{"room",0.221f},{"comp",0.647f},{"speed",0.213f},
               {"body",0.683f},{"tension",3.12f},{"overtone",0.307f},{"highs",0.112f},
               {"contact",1.77f},{"split",13.8f},{"ottune",63.6f},{"otbend",0.154f})

    AT_VALUES (vFredeTom1, {"level",-0.3f},{"tom",0},{"tune",139.3f},{"drop",0.2064f},{"bend",47.98f},{"decay",1956},
               {"ring",0.5311f},{"reso",-1.358f},{"bloom",0.1961f},{"shell",0.4578f},{"strike",0.01372f},
               {"stick",0.6013f},{"velo",1},{"attack",0.05804f},{"sustain",0.2018f},{"room",0.2198f},{"comp",0.6439f},
               {"speed",0.2134f},{"body",0.5478f},{"tension",3.2f},{"overtone",0.4067f},{"highs",0.1116f},
               {"contact",1.664f},{"split",20.85f},{"ottune",52.06f},{"otbend",0.1185f})

    AT_VALUES (vFredeTom2, {"level",-1.9f},{"tom",1},{"tune",121},{"drop",0.4124f},{"bend",93.39f},{"decay",2744},
               {"ring",0.6976f},{"reso",-2.321f},{"bloom",0.5526f},{"shell",0.4567f},{"strike",0.1452f},
               {"stick",0.475f},{"velo",1},{"attack",-0.4463f},{"sustain",0.301f},{"room",0.1518f},{"comp",0.7438f},
               {"speed",0.0063f},{"body",0.7644f},{"tension",2.623f},{"overtone",0.1721f},{"highs",0.1015f},
               {"contact",2.506f},{"split",13.27f},{"ottune",63.84f},{"otbend",0.1501f})

    AT_VALUES (vFredeTom3, {"level",-0.1f},{"tom",4},{"tune",126.3f},{"drop",0.002303f},{"bend",162.5f},{"decay",2186},
               {"ring",0.7949f},{"reso",4.941f},{"bloom",0.06915f},{"shell",0.299f},{"strike",0.1985f},
               {"stick",0.3418f},{"velo",0.9885f},{"attack",-0.7402f},{"sustain",-0.6463f},{"room",0.4048f},
               {"comp",0.4457f},{"speed",0.3927f},{"body",0.6842f},{"tension",6.606f},{"overtone",0.3326f},
               {"highs",0.1698f},{"contact",1.719f},{"split",12.12f},{"ottune",63.65f},{"otbend",0.3663f})

    AT_VALUES (vInit,    {"level",0.4f})

#undef AT_VALUES

    const Preset kPresets[] =
    {
        { "Init",              "INIT",       "Both heads, a wooden shell, nothing else.", vInit, AT_N (vInit) },

        { "Studio Toms",       "ACOUSTIC",   "Maple toms, both heads, mic'd close, a little room.", vStudio, AT_N (vStudio) },
        { "Rock Toms",         "ACOUSTIC",   "Tuned low and wide, hit hard, a big room, pushed.", vRock, AT_N (vRock) },
        { "Jazz Toms",         "ACOUSTIC",   "Tuned high and open, both heads alike, ringing.", vJazz, AT_N (vJazz) },
        { "Seventies Dead",    "ACOUSTIC",   "Single-headed, taped down, dry: the 70s studio tom.", vDead, AT_N (vDead) },
        { "Concert Toms",      "ACOUSTIC",   "Single-headed and melodic, close steps, in a hall.", vConcert, AT_N (vConcert) },
        { "Floor Thunder",     "ACOUSTIC",   "Deep, both heads, the bottom one tuned up: a long falling growl.", vFloor, AT_N (vFloor) },
        { "Mallet Toms",       "ACOUSTIC",   "Soft mallets in the centre: no stick, all bloom.", vMallet, AT_N (vMallet) },
        { "Rototoms",          "ACOUSTIC",   "Shell-less, single heads, tuned high.", vRoto, AT_N (vRoto) },
        { "Buzzing Kit",       "ACOUSTIC",   "The snare across the kit buzzing along with every tom.", vBuzz, AT_N (vBuzz) },

        { "Gated Eighties",    "EIGHTIES",   "A huge room, compressed, then gated shut.", vGated, AT_N (vGated) },
        { "Big Room Fill",     "EIGHTIES",   "The room left open: every fill a landslide.", vBigRoom, AT_N (vBigRoom) },
        { "Simmons SDS-V",     "EIGHTIES",   "The hexagonal pads: a long sweep down into a gated room.", vSimmons, AT_N (vSimmons) },
        { "LinnDrum Toms",     "EIGHTIES",   "Linn: real toms, 8-bit.", vLinn, AT_N (vLinn) },
        { "DMX Toms",          "EIGHTIES",   "Oberheim DMX: bigger, roomier, 8-bit.", vDmx, AT_N (vDmx) },

        { "808 Toms",          "MACHINES",   "Roland TR-808: a sine with a little drop and a breath of noise.", v808, AT_N (v808) },
        { "808 Long Toms",     "MACHINES",   "The 808 tom with its decay turned right up.", v808Long, AT_N (v808Long) },
        { "909 Toms",          "MACHINES",   "Roland TR-909: a triangle, a fast drop, a burst of noise.", v909, AT_N (v909) },
        { "Syndrum",           "MACHINES",   "The disco drum synth: one sine falling a long way.", vSyndrum, AT_N (vSyndrum) },
        { "SP-1200 Toms",      "MACHINES",   "E-mu SP-1200: 12-bit, pushed, filtered.", vSp1200, AT_N (vSp1200) },

        { "Dub Toms",          "DUB",        "Warm toms into a dotted-eighth tape echo.", vDub, AT_N (vDub) },
        { "Tribal Floor",      "DUB",        "Low toms in close steps, a long room, the tail lifted.", vTribal, AT_N (vTribal) },

        { "Industrial Toms",   "INDUSTRIAL", "Rim shots through RAZOR WING into a gated hall.", vIndust, AT_N (vIndust) },
        { "Metal Shop Toms",   "INDUSTRIAL", "Crushed by SUPERNOVA and squashed flat.", vMetal, AT_N (vMetal) },
        { "Techno Tom",        "MODERN",     "Half machine, half head, clipped.", vTechno, AT_N (vTechno) },
        { "Lo-Fi Toms",        "MODERN",     "Dusty and dark; play them soft.", vLofi, AT_N (vLofi) },

        { "TAMA SCB",          "FREDEDRUMS", "TAMA Starclassic Bubinga, fitted to recordings: hard hits bend up and glide back.", vTamaScb, AT_N (vTamaScb) },
        { "Metal Tom 1 v2",     "FREDEDRUMS", "The band's TAMA tom 1, second recording, fitted on its own (TOM 1): FREDEDRUMS v2.", vFredeTom1, AT_N (vFredeTom1) },
        { "Metal Tom 2 v2",     "FREDEDRUMS", "The band's TAMA tom 2, second recording, fitted on its own (TOM 2): FREDEDRUMS v2.", vFredeTom2, AT_N (vFredeTom2) },
        { "Metal Tom 3 v2",     "FREDEDRUMS", "The band's TAMA tom 3, second recording, fitted on its own (TOM 5): FREDEDRUMS v2.", vFredeTom3, AT_N (vFredeTom3) },
    };
}

int numPresets() { return (int) (sizeof (kPresets) / sizeof (kPresets[0])); }

const Preset& preset (int i)
{
    if (i < 0 || i >= numPresets()) i = 0;
    return kPresets[i];
}

bool setById (Params& p, const char* id, float v)
{
    for (int i = 0; i < kNumParams; ++i)
        if (std::strcmp (specs()[i].id, id) == 0) { p.*(specs()[i].member) = v; return true; }
    return false;
}

float getById (const Params& p, const char* id)
{
    for (int i = 0; i < kNumParams; ++i)
        if (std::strcmp (specs()[i].id, id) == 0) return p.*(specs()[i].member);
    return 0.0f;
}

int presetByName (const char* n)
{
    for (int i = 0; i < numPresets(); ++i) if (std::strcmp (preset (i).name, n) == 0) return i;
    return -1;
}

Params presetParams (int i)
{
    Params p;
    for (int k = 0; k < kNumParams; ++k) p.*(specs()[k].member) = specs()[k].def;
    const Preset& pr = preset (i);
    for (int k = 0; k < pr.numValues; ++k) setById (p, pr.values[k].id, pr.values[k].v);
    return p;
}

} // namespace at
