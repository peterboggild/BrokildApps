#include "ho_presets.h"

#include <cstring>

namespace ho
{

namespace
{
#define HO_VALUES(name, ...) const PresetValue name[] = { __VA_ARGS__ };
#define HO_N(name) (int) (sizeof (name) / sizeof (name[0]))

    // ---- ACOUSTIC: cast bronze, the kit as it is heard ---------------------
    HO_VALUES (vHat14,    {"level",-3.9f},{"size",14},{"density",0.75f},{"bloom",0.15f},{"open",0.12f},{"sizzle",0.35f},
               {"chick",0.6f},{"strike",0.55f},{"stick",0.4f},{"decay",2200},{"cut",300},{"width",0.4f},{"air",0.85f})
    HO_VALUES (vLooseHat, {"level",-9.5f},{"size",14},{"density",0.8f},{"bloom",0.2f},{"open",0.4f},{"sizzle",0.7f},
               {"chick",0.6f},{"strike",0.6f},{"stick",0.35f},{"decay",2200},{"cut",280},{"width",0.45f},{"air",0.85f})
    HO_VALUES (vJazzRide, {"level",-14.9f},{"size",20},{"density",0.9f},{"bloom",0.35f},{"open",1},{"sizzle",0},
               {"strike",0.45f},{"stick",0.55f},{"decay",5000},{"cut",150},{"width",0.6f},{"room",0.15f},{"choke",0})
    HO_VALUES (vSizzleRide,{"level",-15.3f},{"size",20},{"density",0.9f},{"bloom",0.35f},{"open",1},{"sizzle",0.6f},
               {"strike",0.5f},{"stick",0.5f},{"decay",6000},{"cut",150},{"width",0.6f},{"choke",0})
    HO_VALUES (vRideBell, {"level",-13.4f},{"size",21},{"density",0.7f},{"bloom",0.2f},{"open",1},{"sizzle",0},
               {"strike",0},{"stick",0.5f},{"decay",5000},{"cut",200},{"width",0.4f},{"choke",0})
    HO_VALUES (vDarkRide, {"level",-15.3f},{"size",22},{"density",1},{"bloom",0.4f},{"trash",0.12f},{"open",1},{"sizzle",0.15f},
               {"strike",0.5f},{"stick",0.45f},{"decay",6500},{"cut",120},{"air",0.6f},{"width",0.6f},{"choke",0})
    HO_VALUES (vCrash16,  {"level",-12.9f},{"size",16},{"density",0.9f},{"bloom",0.6f},{"open",1},{"sizzle",0},
               {"strike",0.9f},{"stick",0.2f},{"decay",3500},{"cut",180},{"width",0.6f},{"choke",0})
    HO_VALUES (vCrash18,  {"level",-12.9f},{"size",18},{"density",0.95f},{"bloom",0.7f},{"open",1},{"sizzle",0},
               {"strike",1},{"stick",0.2f},{"decay",4500},{"cut",150},{"width",0.65f},{"choke",0})
    HO_VALUES (vSplash,   {"level",-9.6f},{"size",10},{"density",0.7f},{"bloom",0.4f},{"open",1},{"sizzle",0},
               {"strike",0.9f},{"stick",0.3f},{"decay",1100},{"cut",300},{"width",0.5f},{"choke",0})
    HO_VALUES (vChina,    {"level",-15.8f},{"size",18},{"density",0.9f},{"bloom",0.5f},{"trash",0.75f},{"open",1},{"sizzle",0},
               {"strike",0.95f},{"stick",0.3f},{"decay",3000},{"cut",200},{"width",0.55f},{"choke",0})
    HO_VALUES (vRoomHats, {"level",-3.8f},{"size",14},{"density",0.75f},{"bloom",0.15f},{"open",0.15f},{"sizzle",0.4f},
               {"chick",0.6f},{"strike",0.55f},{"stick",0.35f},{"decay",2200},{"cut",250},{"width",0.5f},{"room",0.45f})

    // ---- VINTAGE: the circuits and the sample machines ----------------------
    HO_VALUES (v808C,     {"level",0.5f},{"bronze",0},{"density",0.5f},{"open",0},{"decay",2000},{"cut",3000},{"stick",0},
               {"sizzle",0},{"chick",0.4f},{"width",0})
    HO_VALUES (v808O,     {"level",0.5f},{"bronze",0},{"density",0.5f},{"open",0.85f},{"decay",650},{"cut",3000},{"stick",0},
               {"sizzle",0},{"chick",0.4f},{"width",0})
    HO_VALUES (v808Cym,   {"level",-2.3f},{"bronze",0},{"density",0.5f},{"size",20},{"open",1},{"decay",1800},{"cut",1500},
               {"stick",0},{"sizzle",0},{"width",0},{"choke",0})
    HO_VALUES (v909C,     {"level",-1.1f},{"bronze",0.5f},{"noise",0.35f},{"size",13},{"density",0.7f},{"open",0},{"decay",2400},
               {"grit",0.55f},{"cut",4000},{"air",0.95f},{"stick",0.1f},{"sizzle",0.1f},{"width",0})
    HO_VALUES (v909O,     {"level",-2.1f},{"bronze",0.5f},{"noise",0.35f},{"size",13},{"density",0.7f},{"open",0.8f},{"decay",900},
               {"grit",0.55f},{"cut",4000},{"air",0.95f},{"stick",0.1f},{"sizzle",0.2f},{"width",0})
    HO_VALUES (v909R,     {"level",-8.2f},{"bronze",0.8f},{"noise",0.15f},{"size",20},{"density",0.8f},{"open",1},{"decay",2500},
               {"grit",0.55f},{"strike",0.5f},{"cut",1500},{"sizzle",0},{"width",0},{"choke",0})
    HO_VALUES (v909Cr,    {"level",-11.1f},{"bronze",0.9f},{"noise",0.2f},{"size",17},{"density",0.9f},{"bloom",0.5f},{"open",1},
               {"decay",2800},{"grit",0.55f},{"strike",1},{"cut",800},{"sizzle",0},{"width",0},{"choke",0})
    HO_VALUES (v606,      {"level",1.2f},{"bronze",0},{"noise",0.5f},{"density",0.8f},{"open",0.1f},{"decay",1600},{"cut",5000},
               {"stick",0},{"sizzle",0},{"width",0})
    HO_VALUES (vCr78,     {"level",2.1f},{"bronze",0},{"noise",0.9f},{"density",0.3f},{"open",0},{"decay",2000},{"cut",6000},
               {"air",0.6f},{"stick",0},{"sizzle",0},{"width",0})
    HO_VALUES (vLinn,     {"level",-3.7f},{"bronze",0.95f},{"size",14},{"density",0.75f},{"open",0.05f},{"decay",1800},{"grit",0.45f},
               {"stick",0.3f},{"cut",2000},{"width",0})
    HO_VALUES (v707,      {"level",-5.1f},{"bronze",0.9f},{"size",14},{"density",0.7f},{"open",0.1f},{"decay",1500},{"grit",0.4f},
               {"air",0.7f},{"cut",2500},{"width",0})
    HO_VALUES (vSp1200,   {"level",1.2f},{"bronze",0.95f},{"size",14},{"density",0.8f},{"open",0.1f},{"decay",2000},{"grit",0.32f},
               {"colour",0.55f},{"comp",0.4f},{"cut",600},{"width",0})
    HO_VALUES (vKraft,    {"level",-10.7f},{"bronze",0},{"trash",0.6f},{"density",0.2f},{"size",18},{"open",1},{"decay",700},
               {"echo",0.3f},{"time",3},{"sizzle",0},{"width",0},{"choke",0})

    // ---- TECHNO -----------------------------------------------------------------
    HO_VALUES (vTechC,    {"level",5.1f},{"bronze",0.35f},{"noise",0.3f},{"open",0},{"decay",2400},{"cut",5000},{"grit",0.2f},
               {"drive",0.35f},{"engine",1},{"comp",0.3f},{"width",0.2f})
    HO_VALUES (vRollO,    {"level",3.3f},{"bronze",0.5f},{"noise",0.25f},{"open",0.75f},{"decay",900},{"cut",3500},
               {"comp",0.45f},{"speed",0.7f},{"width",0.3f})
    HO_VALUES (vTick,     {"level",-1.9f},{"bronze",0.6f},{"density",0.3f},{"open",0},{"decay",1200},{"cut",6000},{"stick",0.6f},
               {"width",0.7f})
    HO_VALUES (vDetRide,  {"level",-6.5f},{"bronze",0.6f},{"noise",0.15f},{"size",20},{"density",0.8f},{"open",1},{"decay",2200},
               {"grit",0.4f},{"cut",1500},{"width",0.3f},{"choke",0})
    HO_VALUES (vHardTech, {"level",0.2f},{"bronze",0.3f},{"noise",0.4f},{"open",0.2f},{"decay",1400},{"cut",3000},
               {"drive",0.75f},{"engine",2},{"comp",0.5f},{"width",0.2f})
    HO_VALUES (vWareRide, {"level",-10.9f},{"bronze",0.8f},{"size",21},{"density",0.85f},{"open",1},{"decay",3000},{"cut",800},
               {"room",0.55f},{"width",0.5f},{"choke",0})

    // ---- DUB ----------------------------------------------------------------------
    HO_VALUES (vDubHat,   {"level",-6.8f},{"bronze",0.9f},{"open",0.55f},{"sizzle",0.4f},{"decay",1500},{"echo",0.55f},{"time",3},
               {"room",0.2f},{"colour",0.7f},{"width",0.4f})
    HO_VALUES (vRootsHat, {"level",-3.5f},{"size",14},{"open",0.2f},{"sizzle",0.5f},{"decay",2000},{"room",0.3f},{"echo",0.25f},
               {"time",0},{"air",0.7f},{"width",0.4f})
    HO_VALUES (vDubTech,  {"level",1.1f},{"bronze",0.4f},{"noise",0.2f},{"open",0.5f},{"decay",900},{"cut",2500},{"echo",0.65f},
               {"time",3},{"room",0.5f},{"colour",0.5f},{"width",0.5f})
    HO_VALUES (vSkank,    {"level",-2.6f},{"bronze",0.9f},{"open",0},{"decay",1800},{"cut",1500},{"echo",0.4f},{"time",2},
               {"width",0.3f})
    HO_VALUES (vSpaceCym, {"level",-13},{"size",18},{"density",0.9f},{"bloom",0.8f},{"open",1},{"strike",0.9f},{"decay",4000},
               {"echo",0.5f},{"time",5},{"room",0.6f},{"width",0.7f},{"choke",0})

    // ---- DUBSTEP & BASS -----------------------------------------------------------------
    HO_VALUES (vDsHat,    {"level",3.7f},{"bronze",0.7f},{"open",0},{"decay",2000},{"cut",5500},{"stick",0.5f},{"comp",0.5f},
               {"speed",0.8f},{"attack",0.4f},{"width",0.3f})
    HO_VALUES (vHalfCrash,{"level",-5.8f},{"size",18},{"density",0.95f},{"bloom",0.7f},{"open",1},{"strike",1},{"decay",4500},
               {"room",0.5f},{"comp",0.35f},{"drive",0.2f},{"width",0.7f},{"choke",0})
    HO_VALUES (vTrapHat,  {"level",0.2f},{"bronze",0.3f},{"noise",0.15f},{"open",0},{"decay",1500},{"cut",6000},{"stick",0.3f},
               {"velo",0.8f},{"width",0.2f})
    HO_VALUES (vGrime,    {"level",3.9f},{"bronze",0},{"grit",0.5f},{"open",0.05f},{"decay",1600},{"drive",0.4f},{"engine",3},
               {"cut",4000},{"width",0})
    HO_VALUES (vUkg,      {"level",-3.1f},{"bronze",0.6f},{"noise",0.2f},{"open",0.3f},{"decay",1400},{"cut",3500},{"width",0.5f})

    // ---- MODERN -------------------------------------------------------------------------
    HO_VALUES (vHouseO,   {"level",-0.5f},{"bronze",0.55f},{"noise",0.25f},{"open",0.7f},{"decay",1000},{"cut",3000},{"comp",0.3f},
               {"width",0.35f})
    HO_VALUES (vLofi,     {"level",-0.3f},{"bronze",0.9f},{"open",0.1f},{"grit",0.5f},{"colour",0.45f},{"decay",1800},{"cut",500},
               {"velo",0.8f},{"width",0.2f})
    HO_VALUES (vPlate,    {"level",-2},{"size",24},{"density",0.5f},{"trash",0.5f},{"bloom",0.3f},{"open",1},{"strike",0.8f},
               {"decay",4000},{"drive",0.5f},{"engine",3},{"cut",120},{"width",0.5f},{"choke",0})
    HO_VALUES (vPsyHat,   {"level",0.7f},{"bronze",0.4f},{"noise",0.3f},{"open",0.35f},{"decay",700},{"cut",6500},{"width",0.6f},
               {"comp",0.3f})

    // ---- FREDEDRUMS: written by tools/fit-presets.js from test/fits (edit there) ----
    HO_VALUES (vMetalHatClosed, {"level",-10.6f},{"size",24},{"density",1},{"bloom",0.469f},{"open",1},
               {"sizzle",0.6965f},{"chick",0.05356f},{"strike",0.7597f},{"stick",0.3441f},{"decay",524},{"cut",605.3f},
               {"width",0.4f},{"air",0.9929f},{"pitch",6.381f},{"bronze",0.6313f},{"trash",0.6137f},{"noise",1},
               {"attack",0.3501f},{"sustain",0.1732f},{"velo",1},{"damp",0.2449f},{"ringat",300},{"washlo",100.2f},
               {"mid",1182},{"midgain",-9.067f},{"high",3585},{"highgain",-2.88f},{"krschh",6.92f},{"krschhat",5284},
               {"krschhvel",0},{"krschhtime",1},{"krschhwide",1},{"wash",-2},{"keys",0})
    HO_VALUES (vMetalHatHalfOpen, {"level",-9.5f},{"size",16.45f},{"density",0.9453f},{"bloom",0.05309f},
               {"open",0.8053f},{"sizzle",0.4866f},{"chick",0.1866f},{"strike",0.364f},{"stick",0.2436f},
               {"decay",3034},{"cut",925.8f},{"width",0.4f},{"air",0.8782f},{"pitch",8.122f},{"bronze",0.3602f},
               {"trash",0.6244f},{"noise",0.575f},{"attack",-0.8212f},{"sustain",0.3785f},{"velo",0.9523f},
               {"damp",0.4206f},{"ringat",326},{"washlo",308.3f},{"mid",1168},{"midgain",-10.2f},{"high",4253},
               {"highgain",-1.01f},{"krschh",9.543f},{"krschhat",4710},{"krschhvel",0.1635f},{"krschhtime",1.215f},
               {"krschhwide",0.9053f},{"wash",2.327f},{"keys",0})
    HO_VALUES (vMetalHatOpen, {"level",-12.5f},{"size",9.472f},{"density",0.971f},{"bloom",0.4309f},{"open",0.704f},
               {"sizzle",0.3132f},{"chick",0.6612f},{"strike",0.8005f},{"stick",0.03563f},{"decay",10780},{"cut",530},
               {"width",0.4f},{"air",0.9792f},{"pitch",0.4359f},{"bronze",0.6353f},{"trash",0.3635f},{"noise",0.4014f},
               {"attack",-0.05001f},{"sustain",-0.8846f},{"velo",0.9706f},{"damp",0.01f},{"ringat",736.3f},
               {"washlo",500.9f},{"mid",4227},{"midgain",4.202f},{"high",5000},{"highgain",0},{"krschh",6.72f},
               {"krschhat",6394},{"krschhvel",0.01f},{"krschhtime",1.945f},{"krschhwide",1.079f},{"wash",-2.06f},
               {"keys",0})
    HO_VALUES (vMetalRide, {"level",-20.7f},{"size",21.31f},{"density",0.7863f},{"bloom",0},{"open",0.7538f},
               {"sizzle",0.001803f},{"strike",0.9598f},{"stick",0.9141f},{"decay",3962},{"cut",622.8f},{"width",0.6f},
               {"room",0.15f},{"choke",0},{"pitch",11.49f},{"bronze",0.2234f},{"trash",0.06785f},{"noise",0.2283f},
               {"chick",0.25f},{"air",0.7853f},{"attack",0.7882f},{"sustain",0.1833f},{"velo",1},{"damp",0.879f},
               {"ringat",2.703f},{"washlo",233.4f},{"mid",464.4f},{"midgain",8.554f},{"high",4120},{"highgain",4.316f},
               {"krschh",4.146f},{"krschhat",2984},{"krschhvel",0.1236f},{"krschhtime",4},{"krschhwide",0.9385f},
               {"wash",-6.409f},{"keys",0})
    HO_VALUES (vMetalRideBell, {"level",-7},{"size",18.12f},{"density",0.9148f},{"bloom",0},{"open",0.8267f},
               {"sizzle",0.1416f},{"strike",0},{"stick",0.3573f},{"decay",3576},{"cut",3236},{"width",0.4f},
               {"choke",0},{"pitch",-2.867f},{"bronze",1},{"trash",0.1537f},{"noise",0},{"chick",0.3395f},
               {"air",0.3295f},{"attack",0.4184f},{"sustain",0.1111f},{"velo",1},{"damp",1},{"ringat",9.695f},
               {"washlo",3749},{"mid",250.8f},{"midgain",-4.935f},{"high",9239},{"highgain",10.54f},{"krschh",17.89f},
               {"krschhat",633.5f},{"krschhvel",0.3014f},{"krschhtime",0.8365f},{"krschhwide",0.9893f},
               {"wash",-12.07f},{"keys",0})
    HO_VALUES (vMetalCrash1, {"level",-9.6f},{"size",19.48f},{"density",0.9844f},{"bloom",0.7833f},{"open",0.9249f},
               {"sizzle",0.6462f},{"strike",0.7883f},{"stick",0.5788f},{"decay",5030},{"cut",410.3f},{"width",0.65f},
               {"choke",0},{"pitch",11.73f},{"bronze",0.4015f},{"trash",0.08564f},{"noise",0},{"chick",0.101f},
               {"air",0.1349f},{"attack",0.1265f},{"sustain",0.4054f},{"velo",1},{"damp",0.03872f},{"ringat",1037},
               {"washlo",540.5f},{"mid",402.1f},{"midgain",4.319f},{"high",6720},{"highgain",6.614f},{"krschh",16.52f},
               {"krschhat",3789},{"krschhvel",0.1549f},{"krschhtime",1.763f},{"keys",0})
    HO_VALUES (vMetalCrash2, {"level",-15.2f},{"size",23.28f},{"density",0.9781f},{"bloom",0.5431f},{"open",0.7683f},
               {"sizzle",0.04499f},{"strike",0.9239f},{"stick",0.2981f},{"decay",10720},{"cut",329},{"width",0.65f},
               {"choke",0},{"pitch",0.5388f},{"bronze",0.4734f},{"trash",0.1717f},{"noise",0},{"chick",0.09207f},
               {"air",0.2673f},{"attack",-0.9155f},{"sustain",0.553f},{"velo",1},{"damp",0.2053f},{"ringat",1000},
               {"washlo",453.3f},{"mid",370.4f},{"midgain",10.82f},{"high",12000},{"highgain",15.89f},{"krschh",18.3f},
               {"krschhat",3937},{"krschhvel",0.2536f},{"krschhtime",1.631f},{"krschhwide",1.067f},{"wash",-0.7163f},
               {"keys",0})
    HO_VALUES (vMetalCrash3, {"level",-18.9f},{"size",21.57f},{"density",0.903f},{"bloom",0.3961f},{"open",0.772f},
               {"sizzle",0.2953f},{"strike",0.8134f},{"stick",0.2109f},{"decay",9143},{"cut",388.8f},{"width",0.65f},
               {"choke",0},{"pitch",12},{"bronze",0.6502f},{"trash",0.181f},{"noise",0.5732f},{"chick",0.7506f},
               {"air",0.3737f},{"attack",-0.9516f},{"sustain",0.5966f},{"velo",0.9412f},{"damp",0},{"ringat",1605},
               {"washlo",491.9f},{"mid",375.6f},{"midgain",12.98f},{"high",5715},{"highgain",10.82f},{"krschh",19.82f},
               {"krschhat",4555},{"krschhvel",0.366f},{"krschhtime",1.367f},{"krschhwide",1.042f},{"wash",-2.64f},
               {"keys",0})
    HO_VALUES (vMetalSplash, {"level",-14.1f},{"size",21.04f},{"density",0.9667f},{"bloom",0.9535f},{"open",0.9815f},
               {"sizzle",0.00133f},{"strike",0.4058f},{"stick",0.6536f},{"decay",3916},{"cut",1261},{"width",0.5f},
               {"choke",0},{"pitch",-0.6522f},{"bronze",0.98f},{"trash",0.08697f},{"noise",0.01724f},{"chick",0.5888f},
               {"air",0.64f},{"attack",-1},{"sustain",0.1147f},{"velo",0.9548f},{"damp",0.06582f},{"ringat",363.9f},
               {"washlo",703.1f},{"mid",643.4f},{"midgain",-5.76f},{"high",7000},{"highgain",5.28f},{"krschh",10.96f},
               {"krschhat",4393},{"krschhvel",0.12f},{"krschhtime",1},{"keys",0})
    HO_VALUES (vMetalChina, {"level",-7.5f},{"size",16.85f},{"density",0.912f},{"bloom",0.4382f},{"trash",0.9366f},
               {"open",0.9003f},{"sizzle",0.05712f},{"strike",0.8698f},{"stick",0.3294f},{"decay",1585},{"cut",1402},
               {"width",0.55f},{"choke",0},{"pitch",5.002f},{"bronze",0.542f},{"noise",0.2514f},{"chick",0.5313f},
               {"air",0.6737f},{"attack",-0.459f},{"sustain",0.00133f},{"velo",0.9664f},{"damp",0.3467f},
               {"ringat",2625},{"washlo",1392},{"mid",151},{"midgain",13.63f},{"high",4098},{"highgain",-6.857f},
               {"krschh",2.144f},{"krschhat",1927},{"krschhvel",0.3472f},{"krschhtime",0.3741f},{"krschhwide",1.152f},
               {"wash",5.235f},{"keys",0})
    // ---- FREDEDRUMS end ----
    HO_VALUES (vInit,     {"level",-3.9f})

#undef HO_VALUES

    const Preset kPresets[] =
    {
        { "Init",               "INIT",     "A 14-inch hi-hat, nearly closed: the GM notes play it closed, pedal and open.", vInit, HO_N (vInit) },

        { "Studio Hi-Hat 14",   "ACOUSTIC", "A pair of 14-inch hats, mic'd close: closed, pedal and open on the GM notes.", vHat14, HO_N (vHat14) },
        { "Loose Hat",          "ACOUSTIC", "The pedal eased off: the plates touch and sizzle.", vLooseHat, HO_N (vLooseHat) },
        { "Jazz Ride 20",       "ACOUSTIC", "A 20-inch ride: a defined stick over a wash that builds.", vJazzRide, HO_N (vJazzRide) },
        { "Sizzle Ride",        "ACOUSTIC", "A ride with rivets in it.", vSizzleRide, HO_N (vSizzleRide) },
        { "Ride Bell",          "ACOUSTIC", "Played on the bell: the ping.", vRideBell, HO_N (vRideBell) },
        { "Dark Ride 22",       "ACOUSTIC", "A big, dark, dry 22-inch ride.", vDarkRide, HO_N (vDarkRide) },
        { "Crash 16",           "ACOUSTIC", "A thin 16-inch crash, fast to open.", vCrash16, HO_N (vCrash16) },
        { "Crash 18",           "ACOUSTIC", "An 18-inch crash: the explosion, then the bloom.", vCrash18, HO_N (vCrash18) },
        { "Splash 10",          "ACOUSTIC", "A 10-inch splash, short and bright.", vSplash, HO_N (vSplash) },
        { "China 18",           "ACOUSTIC", "An 18-inch china: trashy, upturned, rude.", vChina, HO_N (vChina) },
        { "Hats In A Room",     "ACOUSTIC", "The hi-hat heard from the overheads.", vRoomHats, HO_N (vRoomHats) },

        { "808 Closed Hat",     "VINTAGE",  "Roland TR-808: six squares, a band-pass, gone.", v808C, HO_N (v808C) },
        { "808 Open Hat",       "VINTAGE",  "The 808's open hat; the closed one chokes it.", v808O, HO_N (v808O) },
        { "808 Cymbal",         "VINTAGE",  "The 808's cymbal: the same squares, lower and longer.", v808Cym, HO_N (v808Cym) },
        { "909 Closed Hat",     "VINTAGE",  "Roland TR-909: a real hat through six bits.", v909C, HO_N (v909C) },
        { "909 Open Hat",       "VINTAGE",  "The 909's open hat, the one every house record uses.", v909O, HO_N (v909O) },
        { "909 Ride",           "VINTAGE",  "The 909's ride: 6-bit, bright, endless.", v909R, HO_N (v909R) },
        { "909 Crash",          "VINTAGE",  "The 909's crash.", v909Cr, HO_N (v909Cr) },
        { "606 Hats",           "VINTAGE",  "Roland TR-606: squares and noise, thin and ticking.", v606, HO_N (v606) },
        { "CR-78 Hat",          "VINTAGE",  "Roland CR-78: a burst of noise, politely filtered.", vCr78, HO_N (vCr78) },
        { "LinnDrum Hat",       "VINTAGE",  "Linn: a real hat, 8-bit.", vLinn, HO_N (vLinn) },
        { "707 / 727 Hat",      "VINTAGE",  "The mid-eighties Roland sample hat.", v707, HO_N (v707) },
        { "SP-1200 Hat",        "VINTAGE",  "E-mu SP-1200: 12-bit, filtered, pushed.", vSp1200, HO_N (vSp1200) },
        { "Kraftwerk Metal",    "VINTAGE",  "A ring-modulated circuit cymbal with an echo.", vKraft, HO_N (vKraft) },

        { "Techno Closed",      "TECHNO",   "Circuit, noise and bronze, pushed through HYPERDRIVE.", vTechC, HO_N (vTechC) },
        { "Rolling Open Hat",   "TECHNO",   "The off-beat open hat, compressed to roll.", vRollO, HO_N (vRollO) },
        { "Minimal Tick",       "TECHNO",   "A tiny, wide, dry tick.", vTick, HO_N (vTick) },
        { "Detroit Ride",       "TECHNO",   "A gritty machine ride.", vDetRide, HO_N (vDetRide) },
        { "Hard Techno Hat",    "TECHNO",   "RAZOR WING and a compressor.", vHardTech, HO_N (vHardTech) },
        { "Warehouse Ride",     "TECHNO",   "A ride in a big concrete room.", vWareRide, HO_N (vWareRide) },

        { "Dub Hat Echo",       "DUB",      "A half-open hat into a dotted-eighth tape echo.", vDubHat, HO_N (vDubHat) },
        { "Roots Hi-Hat",       "DUB",      "A loose real hat with a sixteenth-note echo.", vRootsHat, HO_N (vRootsHat) },
        { "Dub Techno Hat",     "DUB",      "Dark, open, and the echo does the rest.", vDubTech, HO_N (vDubTech) },
        { "Skank Hat",          "DUB",      "A closed hat with an eighth-note echo.", vSkank, HO_N (vSkank) },
        { "Space Cymbal",       "DUB",      "A crash thrown into the echo and the room.", vSpaceCym, HO_N (vSpaceCym) },

        { "Dubstep Hat",        "DUBSTEP",  "Tight, bright, compressed, all attack.", vDsHat, HO_N (vDsHat) },
        { "Halftime Crash",     "DUBSTEP",  "A big crash in a room for the drop.", vHalfCrash, HO_N (vHalfCrash) },
        { "Trap Hat",           "DUBSTEP",  "A short hat for rolls; velocity does the rest.", vTrapHat, HO_N (vTrapHat) },
        { "Grime Hat",          "DUBSTEP",  "A crushed circuit hat.", vGrime, HO_N (vGrime) },
        { "UKG Shuffle Hat",    "DUBSTEP",  "A half-open hat for the shuffle.", vUkg, HO_N (vUkg) },

        { "House Open Hat",     "MODERN",   "The open hat on the off-beat.", vHouseO, HO_N (vHouseO) },
        { "Lo-Fi Hat",          "MODERN",   "A hat left in a drawer since 1994.", vLofi, HO_N (vLofi) },
        { "Metal Plate",        "MODERN",   "A 24-inch sheet of trash through SUPERNOVA.", vPlate, HO_N (vPlate) },
        { "Psytrance Hat",      "MODERN",   "A bright, wide, half-open hat.", vPsyHat, HO_N (vPsyHat) },
        // FREDEDRUMS: written by tools/fit-presets.js
        { "Metal Hat Closed",     "FREDEDRUMS", "The band's hi-hat, closed, fitted to recordings.", vMetalHatClosed, HO_N (vMetalHatClosed) },
        { "Metal Hat Half-Open",  "FREDEDRUMS", "The same hi-hat half open: the plates sizzle.", vMetalHatHalfOpen, HO_N (vMetalHatHalfOpen) },
        { "Metal Hat Open",       "FREDEDRUMS", "The same hi-hat, open.", vMetalHatOpen, HO_N (vMetalHatOpen) },
        { "Metal Ride",           "FREDEDRUMS", "The band's ride on the bow, fitted to recordings.", vMetalRide, HO_N (vMetalRide) },
        { "Metal Ride Bell",      "FREDEDRUMS", "The same ride on its bell: the ping.", vMetalRideBell, HO_N (vMetalRideBell) },
        { "Metal Crash 1",        "FREDEDRUMS", "The first of the band's three crashes, fitted to recordings.", vMetalCrash1, HO_N (vMetalCrash1) },
        { "Metal Crash 2",        "FREDEDRUMS", "The second crash.", vMetalCrash2, HO_N (vMetalCrash2) },
        { "Metal Crash 3",        "FREDEDRUMS", "The third crash, the fullest.", vMetalCrash3, HO_N (vMetalCrash3) },
        { "Metal Splash",         "FREDEDRUMS", "The band's splash, fitted to recordings.", vMetalSplash, HO_N (vMetalSplash) },
        { "Metal China",          "FREDEDRUMS", "The band's china, fitted to recordings.", vMetalChina, HO_N (vMetalChina) },
        // FREDEDRUMS end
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

} // namespace ho
