#pragma once

// HATS OFF — the parameter table, in ONE place (the Hairfryer SPECS[] pattern,
// as in Kickstart and Snare Tactics). The host layout, the engine, the
// presets, the panel and the bench all walk this table.
//
// A cymbal is a bronze plate with hundreds of inharmonic modes, energy that
// flows from its low modes into its high ones after the hit, and a sound that
// depends on where it is struck. A hi-hat is two of them and a pedal. The
// controls are those axes:
//
//   METAL  PITCH, SIZE, BRONZE (the 808's six squares <-> a cast plate),
//          DENSITY, BLOOM (the energy cascade), TRASH (the china), DECAY, NOISE
//   HAT    OPEN (closed hat <-> free cymbal), SIZZLE, CHICK, CHOKE
//   HIT    STRIKE (bell <-> bow <-> edge), STICK
//   EQ     CUT, AIR
//   ERA    GRIT, ROOM, WIDTH
//   ECHO   ECHO, TIME
//   SHAPE  ATTACK, SUSTAIN, DRIVE, ENGINE, COLOUR, COMP, SPEED
//   OUT    LEVEL, VELO, KEYS

#include <cstddef>

namespace ho
{

struct Params
{
    // METAL
    float pitch   = 0.0f;     // semitones
    float size    = 14.0f;    // inches
    float bronze  = 1.0f;     // 0 circuit (808) .. 1 cast bronze
    float density = 0.6f;     // how many modes: bell-like .. wash
    float bloom   = 0.2f;     // the energy cascade: 0 none .. 1 a crash's swell
    float trash   = 0.0f;     // china
    float decay   = 1500.0f;  // ms, the free cymbal to -60 dB (near 1 kHz)
    float noise   = 0.0f;     // a noise layer (CR-78, 606, the 909's air)
    // HAT
    float open    = 0.15f;    // 0 closed hat .. 1 a free cymbal
    float sizzle  = 0.3f;     // plates touching (half-open) or rivets (open)
    float chick   = 0.5f;     // the foot alone
    float choke   = 1.0f;     // OFF / ON: a closed hit chokes a ringing one
    // HIT
    float strike  = 0.5f;     // 0 bell, .5 bow, 1 edge
    float stick   = 0.35f;
    // EQ
    float cut     = 250.0f;   // Hz, high-pass
    float air     = 0.8f;     // 0 dark .. 1 open (exactly bypassed)
    // ERA
    float grit    = 0.0f;
    float room    = 0.0f;
    float width   = 0.3f;
    // ECHO
    float echo    = 0.0f;
    float time    = 3.0f;
    // SHAPE
    float attack  = 0.0f;
    float sustain = 0.0f;
    float drive   = 0.0f;
    float engine  = 0.0f;
    float colour  = 1.0f;
    float comp    = 0.0f;
    float speed   = 0.5f;
    // OUT
    float level   = 0.0f;
    float velo    = 0.5f;
    float keys    = 1.0f;     // 0 FIXED, 1 GM KIT, 2 CHROMATIC
    // DAMP (261219): the top dies faster than the middle (a recorded crash: its shimmer gone in a second, its body ringing on)
    float damp    = 0.0f;
    // RING AT (261219): with DAMP, the frequency that rings longest; the ring falls away on both sides of it (0: off)
    float ringat  = 0.0f;
    // WASH FROM (261219): how low the noise wash reaches (0: from 1.5 kHz, as before)
    float washlo  = 0.0f;
    // MID (261219): a bell in the EQ, for a cymbal's body and its boxy middle (0 dB: off)
    float mid     = 1000.0f;
    float midgain = 0.0f;
    // HIGH (261220): a second, wider bell, for a cymbal's bright body (a recorded crash carries most of its shimmer at
    // 3-10 kHz; MID is busy lower down). 0 dB: off
    float high     = 5000.0f;
    float highgain = 0.0f;
    // KRSCHH (261220, Peter: "we need a new knob ... lets call it KRSCHH, an onomatopoetikon"): the plate's own modes
    // louder around KRSCHH AT, so they stand out as separate resonances (a recorded crash: a row of strong inharmonic
    // peaks at 1.7-4.5 kHz). The plate's energy is the same, so the modes elsewhere step back. 0 dB: off.
    // KRSCHH VEL: how much more of it a harder hit brings; KRSCHH TIME: how long those modes ring against the rest
    float krschh     = 0.0f;
    float krschhat   = 3000.0f;
    float krschhvel  = 0.0f;
    float krschhtime = 1.0f;
    // KRSCHH WIDTH (261220, Peter: "add KRSCHH wherever it makes sense"): how wide a band KRSCHH lifts, in octaves
    // (the Gaussian's spread); 0.6 = as before. A recorded crash's resonances span 1.3-4.7 kHz, about two octaves
    float krschhwide = 0.6f;
    float wash = 0.0f;            // dB on the noise wash, against the modes (0: as DENSITY sets it)
};

enum Kind { K_FLOAT = 0, K_CHOICE };

struct PSpec
{
    const char* id;
    const char* name;
    const char* label;
    const char* unit;       // "st" "in" "ms" "Hz" "%" "dB" "bi" ""
    float lo, hi, def;
    float centre;
    int   kind;
    const char* choices;
    float Params::* member;
    const char* section;
    const char* hint;
};

constexpr int kNumParams = 44;

inline const PSpec* specs()
{
    static const PSpec s[] =
    {
        { "pitch",  "Pitch",   "PITCH",  "st", -24.0f, 24.0f,  0.0f,   0.0f, K_FLOAT, nullptr, &Params::pitch,   "METAL",
          "Tunes the whole cymbal up or down, in semitones." },
        { "size",   "Size",    "SIZE",   "in",  8.0f,  24.0f, 14.0f,  14.0f, K_FLOAT, nullptr, &Params::size,    "METAL",
          "The cymbal's diameter: an 8-inch splash to a 24-inch ride. Bigger is lower, longer and denser." },
        { "bronze", "Bronze",  "BRONZE", "%",   0.0f,   1.0f,  1.0f,   0.0f, K_FLOAT, nullptr, &Params::bronze,  "METAL",
          "0: the 808's six square waves through a band-pass. 100: a cast bronze plate, hundreds of modes." },
        { "density","Density", "DENSITY","%",   0.0f,   1.0f,  0.6f,   0.0f, K_FLOAT, nullptr, &Params::density, "METAL",
          "How many modes ring: few is bell-like and tonal, many is a wash. On the circuit, how far apart the squares sit." },
        { "bloom",  "Bloom",   "BLOOM",  "%",   0.0f,   1.0f,  0.2f,   0.0f, K_FLOAT, nullptr, &Params::bloom,   "METAL",
          "The energy cascade: after the hit, energy flows up into the high modes and the cymbal gets brighter. A crash's swell." },
        { "trash",  "Trash",   "TRASH",  "%",   0.0f,   1.0f,  0.0f,   0.0f, K_FLOAT, nullptr, &Params::trash,   "METAL",
          "The china: a rough, trashy, upturned edge." },
        { "decay",  "Decay",   "DECAY",  "ms", 30.0f, 20000.0f, 1500.0f, 800.0f, K_FLOAT, nullptr, &Params::decay, "METAL",
          "How long the free cymbal rings to -60 dB. A closed hat is much shorter: that is OPEN's job." },
        { "noise",  "Noise",   "NOISE",  "%",   0.0f,   1.0f,  0.0f,   0.0f, K_FLOAT, nullptr, &Params::noise,   "METAL",
          "A noise layer: the CR-78's and 606's hats, and the air of a 909." },
        { "open",   "Open",    "OPEN",   "%",   0.0f,   1.0f,  0.15f,  0.0f, K_FLOAT, nullptr, &Params::open,    "HAT",
          "The pedal: 0 a closed hi-hat, a little open is loose, 100 a free cymbal (ride, crash, china)." },
        { "sizzle", "Sizzle",  "SIZZLE", "%",   0.0f,   1.0f,  0.3f,   0.0f, K_FLOAT, nullptr, &Params::sizzle,  "HAT",
          "Rattle: hat plates touching when half-open, or rivets in a free cymbal." },
        { "chick",  "Chick",   "CHICK",  "%",   0.0f,   1.0f,  0.5f,   0.0f, K_FLOAT, nullptr, &Params::chick,   "HAT",
          "The foot alone: the plates clapped shut (the pedal note, 44)." },
        { "choke",  "Choke",   "CHOKE",  "",    0.0f,   1.0f,  1.0f,   0.0f, K_CHOICE, "OFF|ON", &Params::choke, "HAT",
          "On: a closed or pedal hit chokes whatever is still ringing, as closing a real hi-hat does." },
        { "strike", "Strike",  "STRIKE", "%",   0.0f,   1.0f,  0.5f,   0.0f, K_FLOAT, nullptr, &Params::strike,  "HIT",
          "Where the stick lands: the bell (a ping), the bow (a ride), the edge (a crash)." },
        { "stick",  "Stick",   "STICK",  "%",   0.0f,   1.0f,  0.35f,  0.0f, K_FLOAT, nullptr, &Params::stick,   "HIT",
          "The stick's own tick: the definition of a ride." },
        { "cut",    "Cut",     "CUT",    "Hz", 20.0f, 8000.0f, 250.0f, 600.0f, K_FLOAT, nullptr, &Params::cut,    "EQ",
          "High-pass. Up to thin a cymbal to a tick." },
        { "air",    "Air",     "AIR",    "%",   0.0f,   1.0f,  0.8f,   0.0f, K_FLOAT, nullptr, &Params::air,     "EQ",
          "The top end. Fully open is no filter at all." },
        { "grit",   "Grit",    "GRIT",   "%",   0.0f,   1.0f,  0.0f,   0.0f, K_FLOAT, nullptr, &Params::grit,    "ERA",
          "Lower sample rate and bit depth: the 909's 6-bit cymbals near 60 %, the SP-1200 near 30 %." },
        { "room",   "Room",    "ROOM",   "%",   0.0f,   1.0f,  0.0f,   0.0f, K_FLOAT, nullptr, &Params::room,    "ERA",
          "A room: more is bigger as well as louder." },
        { "width",  "Width",   "WIDTH",  "%",   0.0f,   1.0f,  0.3f,   0.0f, K_FLOAT, nullptr, &Params::width,   "ERA",
          "Spreads the cymbal's modes across the stereo field, as overheads hear it. 0 is mono." },
        { "echo",   "Echo",    "ECHO",   "%",   0.0f,   1.0f,  0.0f,   0.0f, K_FLOAT, nullptr, &Params::echo,    "ECHO",
          "A dub tape echo, ping-pong: more send and more feedback together." },
        { "time",   "Echo time","TIME",  "",    0.0f,   6.0f,  3.0f,   0.0f, K_CHOICE,
          "1/16|1/8T|1/8|1/8D|1/4|1/4D|1/2", &Params::time, "ECHO",
          "Echo time, locked to the host tempo (120 BPM on its own)." },
        { "attack", "Attack",  "ATTACK", "bi", -1.0f,   1.0f,  0.0f,   0.0f, K_FLOAT, nullptr, &Params::attack,  "SHAPE",
          "Transient: more or less of the first few milliseconds." },
        { "sustain","Sustain", "SUSTAIN","bi", -1.0f,   1.0f,  0.0f,   0.0f, K_FLOAT, nullptr, &Params::sustain, "SHAPE",
          "Transient: more or less of the wash." },
        { "drive",  "Drive",   "DRIVE",  "%",   0.0f,   1.0f,  0.0f,   0.0f, K_FLOAT, nullptr, &Params::drive,   "SHAPE",
          "Four engines from Battlestar Overdrive, level-matched by measurement." },
        { "engine", "Engine",  "ENGINE", "",    0.0f,   3.0f,  0.0f,   0.0f, K_CHOICE,
          "IDLE BURN|HYPERDRIVE|RAZOR WING|SUPERNOVA", &Params::engine, "SHAPE",
          "IDLE BURN warm tube, HYPERDRIVE harmonics, RAZOR WING hard clip, SUPERNOVA crushed." },
        { "colour", "Colour",  "COLOUR", "%",   0.0f,   1.0f,  1.0f,   0.0f, K_FLOAT, nullptr, &Params::colour,  "SHAPE",
          "The drive's low-pass. Fully open is no filter at all." },
        { "comp",   "Comp",    "COMP",   "%",   0.0f,   1.0f,  0.0f,   0.0f, K_FLOAT, nullptr, &Params::comp,    "SHAPE",
          "Threshold and ratio on one knob, with its own make-up gain." },
        { "speed",  "Speed",   "SPEED",  "%",   0.0f,   1.0f,  0.5f,   0.0f, K_FLOAT, nullptr, &Params::speed,   "SHAPE",
          "Slow lets the stick through; fast brings the wash up to meet it." },
        { "level",  "Level",   "LEVEL",  "dB", -24.0f,  6.0f,  0.0f,   0.0f, K_FLOAT, nullptr, &Params::level,   "OUT",
          "Output. A soft ceiling holds everything under 0 dBFS." },
        { "velo",   "Velocity","VELO",   "%",   0.0f,   1.0f,  0.5f,   0.0f, K_FLOAT, nullptr, &Params::velo,    "OUT",
          "How much harder hits are louder and brighter." },
        { "keys",   "Keys",    "KEYS",   "",    0.0f,   2.0f,  1.0f,   0.0f, K_CHOICE,
          "FIXED|GM KIT|CHROMATIC", &Params::keys, "OUT",
          "FIXED: every note as dialled. GM KIT: 42 closed, 44 pedal, 46 open, 53 bell, 49 52 55 57 crash. CHROMATIC: F#1 = PITCH." },
        { "damp",   "Damp",    "DAMP",   "%",   0.0f,   1.0f,  0.0f,   0.0f, K_FLOAT, nullptr, &Params::damp,    "METAL",
          "How much faster the top dies than the middle: above 4 kHz the shimmer goes sooner, below it the body rings on, as a real crash does. With RING AT set, how quickly the ring falls away on both sides of that frequency. 0: as DECAY and OPEN set it." },
        { "ringat", "Ring at",  "RING AT", "Hz",  0.0f, 12000.0f, 0.0f, 2000.0f, K_FLOAT, nullptr, &Params::ringat, "METAL",
          "The pitch that rings longest: a real crash sings on in its middle while its lows and its shimmer die sooner. DAMP sets how much longer it rings there and how steeply the rest falls away. 0: off, DAMP works from 4 kHz." },
        { "washlo", "Wash from", "WASH FROM", "Hz", 0.0f, 4000.0f, 0.0f, 1000.0f, K_FLOAT, nullptr, &Params::washlo, "METAL",
          "How low the cymbal's noise wash reaches. Lower: the body is a dense rush, not a few ringing tones. 0: from 1.5 kHz, as before." },
        { "mid",    "Mid",     "MID",    "Hz", 150.0f, 8000.0f, 1000.0f, 1000.0f, K_FLOAT, nullptr, &Params::mid,     "EQ",
          "Where MID GAIN lifts or cuts: a cymbal's body sits around 300-600 Hz, its boxy brass tone above it." },
        { "midgain", "Mid gain", "MID GAIN", "dB", -18.0f, 18.0f, 0.0f, 0.0f, K_FLOAT, nullptr, &Params::midgain, "EQ",
          "Lift or cut around MID, an octave or so wide. 0: off." },
        { "high",   "High",    "HIGH",   "Hz", 1500.0f, 12000.0f, 5000.0f, 5000.0f, K_FLOAT, nullptr, &Params::high,  "EQ",
          "Where HIGH GAIN lifts or cuts: a crash's shimmer sits around 3-10 kHz." },
        { "highgain", "High gain", "HIGH GAIN", "dB", -18.0f, 18.0f, 0.0f, 0.0f, K_FLOAT, nullptr, &Params::highgain, "EQ",
          "Lift or cut around HIGH, two octaves or so wide: brighter or darker without touching the very top. 0: off." },
        { "krschh", "Krschh",  "KRSCHH", "dB",  0.0f,  24.0f,  0.0f,   0.0f, K_FLOAT, nullptr, &Params::krschh,  "METAL",
          "How much the cymbal's own resonances around KRSCHH AT stand out: a row of separate ringing tones over the wash, where a crash sings. The plate gives the same energy, so its other modes step back. 0: off." },
        { "krschhat", "Krschh at", "KRSCHH AT", "Hz", 500.0f, 12000.0f, 3000.0f, 3000.0f, K_FLOAT, nullptr, &Params::krschhat, "METAL",
          "Where KRSCHH lifts the resonances, about an octave and a half wide." },
        { "krschhvel", "Krschh vel", "KRSCHH VEL", "%", 0.0f, 1.0f, 0.0f, 0.0f, K_FLOAT, nullptr, &Params::krschhvel, "METAL",
          "How much more KRSCHH a harder hit brings: up, a soft hit is a smooth wash and a hard one sings. 0: the same at every velocity." },
        { "krschhtime", "Krschh time", "KRSCHH TIME", "x", 0.25f, 4.0f, 1.0f, 1.0f, K_FLOAT, nullptr, &Params::krschhtime, "METAL",
          "How long the KRSCHH resonances ring against the rest of the cymbal: below 1 they flash and fall away, above 1 they sing on. 1: as DECAY sets it." },
        { "krschhwide", "Krschh width", "KRSCHH WIDTH", "oct", 0.3f, 2.0f, 0.6f, 0.6f, K_FLOAT, nullptr, &Params::krschhwide, "METAL",
          "How wide a band of resonances KRSCHH lifts: narrow, a few tones around KRSCHH AT sing; wide, a whole region of the cymbal does." },
        { "wash", "Wash", "WASH", "dB", -36.0f, 6.0f, 0.0f, 0.0f, K_FLOAT, nullptr, &Params::wash, "METAL",
          "How loud the noise wash is against the cymbal's own tones. Down, the tones stand clear: a clean ride, the ping of a bell. Up, a whiter crash. 0: as DENSITY sets it." },
    };
    static_assert (sizeof (s) / sizeof (s[0]) == kNumParams, "kNumParams is not the table's length: a control would be missing from the host");
    return s;
}

enum { ENG_IDLE = 0, ENG_HYPER, ENG_RAZOR, ENG_NOVA, NUM_DRIVE_ENGINES };
enum { KEYS_FIXED = 0, KEYS_GM, KEYS_CHROMATIC };
enum Artic { ART_DIALLED = 0, ART_CLOSED, ART_PEDAL, ART_OPEN, ART_BELL, ART_EDGE, NUM_ARTICS };

constexpr int kNumTimes = 7;
constexpr float kTimeBeats[kNumTimes] = { 0.25f, 1.0f / 3.0f, 0.5f, 0.75f, 1.0f, 1.5f, 2.0f };

} // namespace ho
