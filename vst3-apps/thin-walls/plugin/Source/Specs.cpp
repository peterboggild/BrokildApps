//  See Specs.h. Moved here from PluginProcessor.cpp unchanged, so the presets and the probes share it.
#include "Specs.h"
#include <algorithm>
#include <cmath>

using namespace tw;

/*  The whole parameter surface. Eight rows per source, then the listener, the
    doors, the materials and the levels. Order matters: processBlock reads in
    table order, and the page keys by id. */
const std::vector<PSpec>& twSpecs()
{
    static std::vector<PSpec> specs = []
    {
        std::vector<PSpec> v;
        const float sx[4]   = { 3.0f / 18, 1.5f / 18, 4.5f / 18, 12.0f / 18 };
        const float sy[4]   = { 2.5f / 9,  1.0f / 9,  7.0f / 9,  4.5f / 9 };
        const float sz[4]   = { (1.2f - 0.2f) / 2.2f, (1.2f - 0.2f) / 2.2f, (1.2f - 0.2f) / 2.2f, (1.6f - 0.2f) / 2.2f };
        const float syaw[4] = { 0.0f, 45.0f / 360, 270.0f / 360, 180.0f / 360 };
        const float stype[4] = { 1, 1, 0, 0 };
        const float sdir[4]  = { 0, 0, 0.5f, 0 };
        const float sin_[4]  = { 3.0f / 6, 0, 0, 0 };
        for (int n = 0; n < MAX_SOURCES; ++n)
        {
            const std::string p = "s" + std::to_string (n + 1);
            const std::string N = "SOURCE " + std::to_string (n + 1) + " ";
            v.push_back ({ p + "x",    N + "X",           sx[n],   false, 0, "" });
            v.push_back ({ p + "y",    N + "Y",           sy[n],   false, 0, "" });
            v.push_back ({ p + "z",    N + "HEIGHT",      sz[n],   false, 0, "" });
            v.push_back ({ p + "yaw",  N + "FACING",      syaw[n], false, 0, "" });
            v.push_back ({ p + "type", N + "TYPE",        stype[n], true, 2, "PURE|LOUDSPEAKER" });
            v.push_back ({ p + "dir",  N + "DIRECTIVITY", sdir[n], false, 0, "" });
            v.push_back ({ p + "in",   N + "INPUT",       sin_[n], true,  7, "OFF|MAIN L|MAIN R|MAIN L+R|AUX L|AUX R|AUX L+R" });
            v.push_back ({ p + "lvl",  N + "LEVEL",       0.8f,    false, 0, "" });
        }
        v.push_back ({ "lisx",    "LISTENER X",        0.25f,        false, 0, "" });
        v.push_back ({ "lisy",    "LISTENER Y",        2.5f / 9,     false, 0, "" });
        v.push_back ({ "lisyaw",  "LISTENER FACING",   0.5f,         false, 0, "" });
        v.push_back ({ "door1",   "DOOR SMALL-LARGE",  1.0f,         false, 0, "" });
        v.push_back ({ "door2",   "DOOR LARGE-GIANT",  1.0f,         false, 0, "" });
        v.push_back ({ "door3",   "DOOR SMALL-GIANT",  0.0f,         false, 0, "" });
        const std::string mats = "ABSORBING|FURNISHED|PLASTER|TILED|STUDIO";
        const std::string surfMats = "AS WALLS|" + mats;             // the default is to follow the walls
        const float mn = (float) (NUM_MATERIALS - 1);
        const char* roomName[NUM_ROOMS] = { "LARGE", "SMALL", "GIANT" };
        const float wallDef[NUM_ROOMS] = { 1.0f / mn, 1.0f / mn, 2.0f / mn };
        for (int r = 0; r < NUM_ROOMS; ++r)
        {
            const std::string n = std::to_string (r + 1);
            const std::string R = std::string (roomName[r]) + " ";
            v.push_back ({ "mat" + n, R + "ROOM WALLS",   wallDef[r], true, NUM_MATERIALS,     mats });
            v.push_back ({ "flr" + n, R + "ROOM FLOOR",   0.0f,       true, NUM_MATERIALS + 1, surfMats });
            v.push_back ({ "cel" + n, R + "ROOM CEILING", 0.0f,       true, NUM_MATERIALS + 1, surfMats });
            // the two walls of this room that carry no doorway can be broken in two
            for (int k = 0; k < 2; ++k)
            {
                const std::string kk = k == 0 ? "A" : "B";
                v.push_back ({ "fold" + n + (k == 0 ? "a" : "b"),    R + "FOLD " + kk,          0.5f, false, 0, "" });
                v.push_back ({ "foldp" + n + (k == 0 ? "a" : "b"),   R + "FOLD " + kk + " POS", 0.5f, false, 0, "" });
            }
        }
        v.push_back ({ "direct",  "DIRECT",            0.8f,         false, 0, "" });
        v.push_back ({ "early",   "EARLY REFLECTIONS", 0.8f,         false, 0, "" });
        v.push_back ({ "reverb",  "REVERB",            0.8f,         false, 0, "" });
        v.push_back ({ "mix",     "MIX",               1.0f,         false, 0, "" });
        v.push_back ({ "output",  "OUTPUT",            0.8f,         false, 0, "" });
        v.push_back ({ "earspan", "EAR SPACING",       0.0294f,      false, 0, "" });
        return v;
    }();
    return specs;
}

void rawToParams (const float* raw, tw::Params& current)
{
    // in table order, real units
    size_t k = 0;
    auto next = [&] { return raw[k++]; };
    // a choice parameter's RAW value is its index, not a fraction of 0..1 (the
    // first live build read every room as TILED for exactly this reason)
    auto nextChoice = [&] (int steps) { return std::min (steps - 1, std::max (0, (int) std::lround (raw[k++]))); };
    for (int n = 0; n < MAX_SOURCES; ++n)
    {
        SourceParams& s = current.src[n];
        s.x = next() * APARTMENT_W;
        s.y = next() * APARTMENT_D;
        s.z = 0.2f + next() * 2.2f;
        s.yaw = next() * 360.0f;
        s.type = nextChoice (2);
        s.directivity = next();
        s.input = nextChoice (7);
        s.levelDb = twDbLaw (next());
    }
    current.lisX = next() * APARTMENT_W;
    current.lisY = next() * APARTMENT_D;
    current.lisYaw = next() * 360.0f;
    current.door[0] = next(); current.door[1] = next(); current.door[2] = next();
    for (int r = 0; r < NUM_ROOMS; ++r)
    {
        current.material[r] = nextChoice (NUM_MATERIALS);
        // 0 means "as walls", which the engine spells -1
        current.floorMat[r] = nextChoice (NUM_MATERIALS + 1) - 1;
        current.ceilMat[r]  = nextChoice (NUM_MATERIALS + 1) - 1;
        for (int k = 0; k < 2; ++k)
        {
            current.breakPush[r][k]  = (next() - 0.5f) * 1.2f;     // +-0.6 m
            current.breakAlong[r][k] = 0.15f + next() * 0.7f;      // 0.15 .. 0.85 along the wall
        }
    }
    current.directDb = twDbLaw (next());
    current.earlyDb  = twDbLaw (next());
    current.reverbDb = twDbLaw (next());
    current.mix      = next();
    current.outputDb = twDbLaw (next());
    current.earSpan  = 0.15f + next() * 0.85f;
}
