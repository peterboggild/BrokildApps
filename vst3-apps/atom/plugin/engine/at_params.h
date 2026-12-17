#pragma once

// ATOM — the parameter table, in ONE place (the Hairfryer SPECS[] pattern, as
// in Kickstart, Snare Tactics and Hats Off). The host layout, the engine, the
// presets, the panel and the bench all walk this table.
//
// A tom is two heads on one shell with a pocket of air between them, and the
// controls are its physical axes:
//
//   HEAD   the batter head: TUNE, a pitch DROP and how fast it BENDs back,
//          DECAY, the electronic oscillator's WAVE, SKIN from the 808/909/
//          Simmons oscillator to a real membrane's modes, RING (how undamped)
//          and BODY (its level).
//   RESO   the resonant head under it: RESO is its tuning against the batter,
//          BLOOM how much it takes part (0 is a single-headed concert tom),
//          SHELL the wooden shell's own ring, BUZZ the snare wires across the
//          kit buzzing along.
//   KIT    six drums from a 10" rack tom to an 18" floor tom: TOM is the one
//          the plain note plays, SPREAD the interval between neighbours.
//   HIT    STRIKE position (centre -> edge -> rim shot), the STICK's click,
//          and NOISE (the electronic toms' noise burst).
//   ERA    GRIT, ROOM, and the 80s GATE that cuts it.
//   ECHO   a dub tape echo, ping-pong, TIME synced to the host tempo.
//   SHAPE  transient ATTACK / SUSTAIN, DRIVE through four Battlestar
//          Overdrive engines, COLOUR, COMP and its SPEED.
//   OUT    LEVEL, VELOCITY sensitivity, and KEYS (FIXED / GM KIT / CHROMATIC).

#include <cstddef>

namespace at
{

struct Params
{
    // HEAD
    float tune    = 175.0f;   // Hz, the batter head of the highest tom (TOM 1)
    float drop    = 2.5f;     // semitones the pitch starts above it
    float bend    = 45.0f;    // ms, time constant of the pitch fall
    float decay   = 700.0f;   // ms, the 12" tom to -60 dB (bigger drums ring longer)
    float wave    = 0.0f;     // electronic oscillator: 0 sine, .5 triangle, 1 square
    float skin    = 1.0f;     // 0 oscillator .. 1 membrane
    float ring    = 0.4f;     // 0 damped .. 1 wide open
    float body    = 0.8f;
    // RESO
    float reso    = 2.0f;     // semitones, resonant head against the batter
    float bloom   = 0.7f;     // 0 single-headed .. 1 both heads fully coupled
    float shell   = 0.3f;
    float buzz    = 0.0f;
    // KIT
    float tom     = 1.0f;     // 0..5: 10" 12" 13" 14" 16" 18"
    float spread  = 3.5f;     // semitones between neighbouring toms
    // HIT
    float strike  = 0.3f;     // 0 centre, .7 edge, 1 rim shot
    float stick   = 0.4f;
    float noise   = 0.0f;
    // ERA
    float grit    = 0.0f;
    float room    = 0.0f;
    float gate    = 0.0f;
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
    // HEAD, appended (261216): how far the head's own tension bends a hit up
    float tension = 0.0f;     // semitones at the hardest hit, ON TOP of the head's built-in 1.5; 0 = ATom before it was a control
    // appended (261217): fitted to recorded toms (DRUMS-BUGLIST 10a, 10b); 0 = ATom before them
    float overtone = 0.0f;    // the (1,1) mode in its own right: its level, and a ring as long as the note's
    float highs   = 0.0f;     // the head's dense upper modes, 1-5 kHz, ringing for a moment after the hit
    // appended (261217.2): the attack, fitted to recorded toms (DRUMS-BUGLIST 10d); 0 = ATom before them
    float contact = 0.0f;     // ms the stick stays on the head (at a medium hit; harder is shorter)
    float split   = 0.0f;     // cents between the two halves of the (1,1) mode: they beat
    float ottune  = 0.0f;     // cents the (1,1) mode sits above (or below) where a membrane puts it
    float otbend  = 0.0f;     // how much further than the note the overtones bend after a hard hit
};

enum Kind { K_FLOAT = 0, K_CHOICE };

struct PSpec
{
    const char* id;
    const char* name;
    const char* label;
    const char* unit;       // "Hz" "st" "ms" "%" "dB" "bi" "" ; "sst" = signed semitones; "ct" / "sct" = (signed) cents
    float lo, hi, def;
    float centre;
    int   kind;
    const char* choices;
    float Params::* member;
    const char* section;
    const char* hint;
};

inline const PSpec* specs()
{
    static const PSpec s[] =
    {
        { "tune",   "Tune",    "TUNE",   "Hz",  60.0f, 420.0f, 175.0f, 170.0f, K_FLOAT, nullptr, &Params::tune,   "HEAD",
          "The batter head of TOM 1, the smallest drum. The others are tuned down from it by SPREAD." },
        { "drop",   "Drop",    "DROP",   "st",  0.0f,  24.0f,   2.5f,   6.0f, K_FLOAT, nullptr, &Params::drop,   "HEAD",
          "How far above its note a hit starts. A little is a real head; a lot is a Simmons sweep." },
        { "bend",   "Bend",    "BEND",   "ms",  2.0f, 400.0f,  45.0f,  50.0f, K_FLOAT, nullptr, &Params::bend,   "HEAD",
          "How fast the pitch falls back to its note." },
        { "decay",  "Decay",   "DECAY",  "ms", 60.0f, 4000.0f, 700.0f, 700.0f, K_FLOAT, nullptr, &Params::decay, "HEAD",
          "How long the 12-inch tom rings, to -60 dB. Bigger drums ring longer, smaller ones shorter." },
        { "wave",   "Wave",    "WAVE",   "%",   0.0f,   1.0f,   0.0f,   0.0f, K_FLOAT, nullptr, &Params::wave,   "HEAD",
          "The electronic oscillator's wave: sine (808), triangle (909), square (Simmons)." },
        { "skin",   "Skin",    "SKIN",   "%",   0.0f,   1.0f,   1.0f,   0.0f, K_FLOAT, nullptr, &Params::skin,   "HEAD",
          "0: one oscillator, the drum machines' tom. 100: a real head, its modes set by where it is struck." },
        { "ring",   "Ring",    "RING",   "%",   0.0f,   1.0f,   0.4f,   0.0f, K_FLOAT, nullptr, &Params::ring,   "HEAD",
          "How undamped the head is. Low: gel, tape, a towel. High: every overtone left open." },
        { "body",   "Body",    "BODY",   "%",   0.0f,   1.0f,   0.8f,   0.0f, K_FLOAT, nullptr, &Params::body,   "HEAD",
          "How much of the drum you hear, against the stick and the noise." },
        { "reso",   "Reso",    "RESO",   "sst", -7.0f,  7.0f,   2.0f,   0.0f, K_FLOAT, nullptr, &Params::reso,   "RESO",
          "The resonant head's tuning against the batter. Close to it, the two heads share the note: it blooms, falls as it rings and sustains longest. Far apart: a steadier, shorter note." },
        { "bloom",  "Bloom",   "BLOOM",  "%",   0.0f,   1.0f,   0.7f,   0.0f, K_FLOAT, nullptr, &Params::bloom,  "RESO",
          "How much the resonant head takes part, through the air in the shell. 0 is a single-headed concert tom." },
        { "shell",  "Shell",   "SHELL",  "%",   0.0f,   1.0f,   0.3f,   0.0f, K_FLOAT, nullptr, &Params::shell,  "RESO",
          "The wooden shell's own ring, loudest on a rim shot." },
        { "buzz",   "Buzz",    "BUZZ",   "%",   0.0f,   1.0f,   0.0f,   0.0f, K_FLOAT, nullptr, &Params::buzz,   "RESO",
          "The snare wires across the kit, buzzing along with the tom, as on a real kit." },
        { "tom",    "Tom",     "TOM",    "",    0.0f,   5.0f,   1.0f,   0.0f, K_CHOICE,
          "10\"|12\"|13\"|14\"|16\" FLOOR|18\" FLOOR", &Params::tom, "KIT",
          "The drum the plain note plays (and the pad). In GM KIT the six tom notes play all six drums." },
        { "spread", "Spread",  "SPREAD", "st",  0.0f,   7.0f,   3.5f,   0.0f, K_FLOAT, nullptr, &Params::spread, "KIT",
          "The interval between neighbouring toms, from TOM 1 down to the 18-inch floor tom." },
        { "strike", "Strike",  "STRIKE", "%",   0.0f,   1.0f,   0.3f,   0.0f, K_FLOAT, nullptr, &Params::strike, "HIT",
          "Where the stick lands: the centre, out toward the edge (more overtones), then a rim shot." },
        { "stick",  "Stick",   "STICK",  "%",   0.0f,   1.0f,   0.4f,   0.0f, K_FLOAT, nullptr, &Params::stick,  "HIT",
          "The stick's own click. Down to 0 for a mallet." },
        { "noise",  "Noise",   "NOISE",  "%",   0.0f,   1.0f,   0.0f,   0.0f, K_FLOAT, nullptr, &Params::noise,  "HIT",
          "The electronic toms' burst of noise, tuned to the drum." },
        { "grit",   "Grit",    "GRIT",   "%",   0.0f,   1.0f,   0.0f,   0.0f, K_FLOAT, nullptr, &Params::grit,   "ERA",
          "Lower sample rate and bit depth: the sample machines around 30 %, 8-bit around 55 %." },
        { "room",   "Room",    "ROOM",   "%",   0.0f,   1.0f,   0.0f,   0.0f, K_FLOAT, nullptr, &Params::room,   "ERA",
          "A room: more is bigger as well as louder." },
        { "gate",   "Gate",    "GATE",   "ms",  0.0f, 800.0f,   0.0f, 250.0f, K_FLOAT, nullptr, &Params::gate,   "ERA",
          "The 80s gate: the room is cut this long after each hit. 0 is off." },
        { "echo",   "Echo",    "ECHO",   "%",   0.0f,   1.0f,   0.0f,   0.0f, K_FLOAT, nullptr, &Params::echo,   "ECHO",
          "A dub tape echo, ping-pong: more send and more feedback together." },
        { "time",   "Echo time","TIME",  "",    0.0f,   6.0f,   3.0f,   0.0f, K_CHOICE,
          "1/16|1/8T|1/8|1/8D|1/4|1/4D|1/2", &Params::time, "ECHO",
          "Echo time, locked to the host tempo (120 BPM on its own)." },
        { "attack", "Attack",  "ATTACK", "bi", -1.0f,   1.0f,   0.0f,   0.0f, K_FLOAT, nullptr, &Params::attack,  "SHAPE",
          "Transient: more or less of the first few milliseconds." },
        { "sustain","Sustain", "SUSTAIN","bi", -1.0f,   1.0f,   0.0f,   0.0f, K_FLOAT, nullptr, &Params::sustain, "SHAPE",
          "Transient: more or less of the tail." },
        { "drive",  "Drive",   "DRIVE",  "%",   0.0f,   1.0f,   0.0f,   0.0f, K_FLOAT, nullptr, &Params::drive,   "SHAPE",
          "Four engines from Battlestar Overdrive, level-matched by measurement." },
        { "engine", "Engine",  "ENGINE", "",    0.0f,   3.0f,   0.0f,   0.0f, K_CHOICE,
          "IDLE BURN|HYPERDRIVE|RAZOR WING|SUPERNOVA", &Params::engine, "SHAPE",
          "IDLE BURN warm tube, HYPERDRIVE harmonics, RAZOR WING hard clip, SUPERNOVA crushed." },
        { "colour", "Colour",  "COLOUR", "%",   0.0f,   1.0f,   1.0f,   0.0f, K_FLOAT, nullptr, &Params::colour,  "SHAPE",
          "The drive's low-pass. Fully open is no filter at all." },
        { "comp",   "Comp",    "COMP",   "%",   0.0f,   1.0f,   0.0f,   0.0f, K_FLOAT, nullptr, &Params::comp,    "SHAPE",
          "Threshold and ratio on one knob, with its own make-up gain." },
        { "speed",  "Speed",   "SPEED",  "%",   0.0f,   1.0f,   0.5f,   0.0f, K_FLOAT, nullptr, &Params::speed,   "SHAPE",
          "Slow lets the stick through; fast flattens it and brings the bloom up." },
        { "level",  "Level",   "LEVEL",  "dB", -24.0f,  6.0f,   0.0f,   0.0f, K_FLOAT, nullptr, &Params::level,   "OUT",
          "Output. A soft ceiling holds everything under 0 dBFS." },
        { "velo",   "Velocity","VELO",   "%",   0.0f,   1.0f,   0.5f,   0.0f, K_FLOAT, nullptr, &Params::velo,    "OUT",
          "How much harder hits are louder, brighter and bend further." },
        { "keys",   "Keys",    "KEYS",   "",    0.0f,   2.0f,   1.0f,   0.0f, K_CHOICE,
          "FIXED|GM KIT|CHROMATIC", &Params::keys, "OUT",
          "FIXED: every note is TOM. GM KIT: 50 48 47 45 43 41 are the six drums, high to low. CHROMATIC: TOM, A1 (45) at its own pitch." },
        //  appended: a saved state is read by ID, and the host's list only grows at the end
        { "tension","Tension", "TENSION","st",  0.0f,  12.0f,   0.0f,   0.0f, K_FLOAT, nullptr, &Params::tension, "HEAD",
          "How far a hard hit stretches the head and pulls its note up, on top of the small bend every head has. It glides back twice as fast as the drum dies away (tension follows the energy), and soft hits barely move. A loose floor tom bends a long way." },
        { "overtone","Overtone","OVERTONE","%",  0.0f,   1.0f,   0.0f,   0.0f, K_FLOAT, nullptr, &Params::overtone, "RESO",
          "The head's first overtone, the (1,1) mode, in its own right: louder, and ringing longer, past the note's own ring at the top of the knob (it moves no air, so it loses less). A real tom has it whether or not it is struck off-centre; it is the second note you hear in a tom, clearest as the drum rings out." },
        { "highs",  "Highs",   "HIGHS",  "%",   0.0f,   1.0f,   0.0f,   0.0f, K_FLOAT, nullptr, &Params::highs,   "HIT",
          "The head's dense upper modes, 1 to 5 kHz, ringing for a moment after the hit; harder hits bring more. The brightness of a real tom's attack, longer than the stick's click." },
        { "contact","Contact", "CONTACT","ms",  0.0f,   8.0f,   0.0f,   0.0f, K_FLOAT, nullptr, &Params::contact, "HIT",
          "How long the stick stays on the head. 0 is an instant tap. A few milliseconds: the hit swells in over that time, the click becomes a short burst of noise, and the head's upper modes are softened. A longer contact is a darker one, and harder hits are shorter, so they are brighter." },
        { "split",  "Split",   "SPLIT",  "ct",  0.0f, 100.0f,   0.0f,   0.0f, K_FLOAT, nullptr, &Params::split,   "RESO",
          "A real head is never quite even, so its (1,1) overtone is two notes a few cents apart, and they beat. 0 is one perfect overtone." },
        { "ottune", "Overtone tune","OT TUNE","sct", -100.0f, 150.0f, 0.0f, 0.0f, K_FLOAT, nullptr, &Params::ottune, "RESO",
          "Where the (1,1) overtone sits against the note, in cents from a membrane's 1.55. Recorded toms: higher on bigger drums." },
        { "otbend", "Overtone bend","OT BEND","%", 0.0f,   1.0f,   0.0f,   0.0f, K_FLOAT, nullptr, &Params::otbend,  "HEAD",
          "How much further than the note the overtones bend after a hard hit. The note is held back by the air in the shell, which does not stretch; the overtones are the batter head's alone. Recorded toms: about 35 %." },
    };
    return s;
}

constexpr int kNumParams = 39;

//  the SIMPLE view (261217.3): what a basic tom needs. It is a VIEW: the panel hides the rest, but every control
//  stays in the host and the preset, so switching views never changes the sound.
inline bool inSimpleView (const char* id)
{
    static const char* const kSimple[] = { "tune", "spread", "decay", "ring", "reso", "strike", "stick", "velo",
                                           "room", "echo", "time", "attack", "drive", "engine", "comp", "level", "keys", "tom" };
    for (const char* s : kSimple)
    {
        const char* a = s; const char* b = id;
        while (*a && *a == *b) { ++a; ++b; }
        if (*a == 0 && *b == 0) return true;
    }
    return false;
}

enum { ENG_IDLE = 0, ENG_HYPER, ENG_RAZOR, ENG_NOVA, NUM_DRIVE_ENGINES };
enum { KEYS_FIXED = 0, KEYS_GM, KEYS_CHROMATIC };
enum Artic { ART_TOM = 0, ART_RIM, NUM_ARTICS };

constexpr int kNumDrums = 6;
//  the drums, small to large: head diameter in inches, and the GM note of each
constexpr float kDrumInches[kNumDrums] = { 10.0f, 12.0f, 13.0f, 14.0f, 16.0f, 18.0f };
constexpr int   kDrumGm[kNumDrums]     = { 50, 48, 47, 45, 43, 41 };
constexpr const char* kDrumName[kNumDrums] = { "10\"", "12\"", "13\"", "14\"", "16\" FLOOR", "18\" FLOOR" };
//  CHROMATIC: this note plays the drum at its own pitch
constexpr int kChromaticRef = 45;

constexpr int kNumTimes = 7;
constexpr float kTimeBeats[kNumTimes] = { 0.25f, 1.0f / 3.0f, 0.5f, 0.75f, 1.0f, 1.5f, 2.0f };

} // namespace at
