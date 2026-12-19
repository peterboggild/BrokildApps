#pragma once

// KICKSTART — the parameter table, in ONE place (the Hairfryer SPECS[]
// pattern). The host layout, the engine, the factory presets, the panel and
// the bench all walk this table, so a knob cannot be wired to the wrong
// parameter: nothing names a parameter twice.
//
// The whole instrument is twenty-two controls in five sections. The idea is
// not one simulation per drum machine but a small set of PHYSICAL axes that
// every kick drum lives on:
//
//   BODY   a pitched resonator whose pitch falls (SWEEP / BEND), which dies
//          away (DECAY) with a shape running from a struck membrane's
//          exponential to a modern flat-then-gone sustain (CURVE), whose
//          wave runs sine -> triangle -> rounded square (WAVE), and which
//          grows the inharmonic modes and tension-glide of a real drum head
//          as SKIN comes up. 808, 909 and an acoustic kick are three points
//          in this one space.
//   HIT    the beater: CLICK level and its TONE, from a felt thud through a
//          wooden knock and the 909's noise click to a digital tick.
//   ERA    GRIT (the 8- and 12-bit sample machines: DMX, LinnDrum, SP-12,
//          MPC60) and ROOM (the air around a real kit, and the raw material
//          of a techno rumble once it hits the drive).
//   SHAPE  transient ATTACK / SUSTAIN, DRIVE through four of Battlestar
//          Overdrive's engines, COLOUR (the drive's own low-pass), COMP and
//          its SPEED.
//   OUT    LEVEL, VELOCITY sensitivity, KEY tracking.

#include <cstddef>

namespace ks
{

struct Params
{
    // BODY
    float pitch   = 52.0f;    // Hz, the settled fundamental
    float sweep   = 18.0f;    // semitones the pitch starts above it
    float bend    = 30.0f;    // ms, time constant of the pitch fall
    float decay   = 450.0f;   // ms to -60 dB
    float curve   = 0.15f;    // 0 exponential .. 1 held-then-gone
    float wave    = 0.0f;     // 0 sine, .5 triangle, 1 rounded square
    float skin    = 0.0f;     // 0 electronic .. 1 a real drum head
    // HIT
    float click   = 0.45f;
    float tone    = 0.55f;    // 0 felt thud .. 1 digital tick
    // ERA
    float grit    = 0.0f;     // sample-rate + bit-depth reduction
    float room    = 0.0f;
    // SHAPE
    float attack  = 0.0f;     // -1 .. +1 transient
    float sustain = 0.0f;     // -1 .. +1 transient
    float drive   = 0.0f;
    float engine  = 0.0f;     // 0 IDLE BURN, 1 HYPERDRIVE, 2 RAZOR WING, 3 SUPERNOVA
    float colour  = 1.0f;     // 0 dark .. 1 open (exactly bypassed)
    float comp    = 0.0f;
    float speed   = 0.5f;     // 0 slow (punch through) .. 1 fast (flatten)
    // OUT
    float level   = 0.0f;     // dB
    float velo    = 0.5f;     // velocity sensitivity
    float key     = 0.0f;     // key tracking on/off
    // KIT (261219): the snare beside the kick
    float snare   = 0.0f;     // its wires and heads, set going by the kick
    float sntune  = 310.0f;   // Hz, the snare's lowest ringing tone
    float sndecay = 500.0f;   // ms to -60 dB
    float snmix   = 0.3f;     // 0 the wires .. 1 the heads' tones
    // RING (261219): the heads ring on once the hit has settled
    float ring    = 0.0f;     // how much slower the late ring is than the hit's decay
    float ringat  = -30.0f;   // dB: the level under which it rings on
    // SECOND (261219): a two-headed kick has two body tones
    float second  = 0.0f;     // the second tone's level against the body
    float interval= 4.0f;     // semitones above PITCH
    float seclen  = 0.5f;     // its decay against DECAY
    // SHELL (261219): the shell and the resonant head ring on, a cluster of low tones
    float shell   = 0.0f;
    float shelllen= 600.0f;   // ms to -60 dB
    // ROOM LOW CUT (261219)
    float roomcut = 0.0f;     // 0 off .. 1 the room hears nothing under ~640 Hz
    // SNAP (261219): the beater speaks far more on a hard hit
    float snap    = 0.0f;
    // BURST (261220): the head and the air in the shell answer the beater: a flat noise that swells, then falls
    float burst   = 0.0f;
    float burstat = 4.0f;     // ms to its peak
    float burstlen= 60.0f;    // ms from the peak to -60 dB
    float burstbright = 0.2f; // its low cut, 100 Hz .. 2 kHz
    // DIFFUSE (261220): the room's echoes smeared, so the air does not comb
    float diffuse = 0.0f;
    // PUNCH (261219): a hard hit is more than a louder soft one
    float punch   = 0.0f;
};

enum Kind { K_FLOAT = 0, K_CHOICE, K_BOOL };

struct PSpec
{
    const char* id;
    const char* name;       // host name
    const char* label;      // panel label
    const char* unit;       // "Hz" "st" "ms" "%" "dB" "bi" (bipolar %) ""
    float lo, hi, def;
    float centre;           // skew so this value sits at mid-travel (0 = linear)
    int   kind;
    const char* choices;    // "A|B|C" for K_CHOICE
    float Params::* member;
    const char* section;
    const char* hint;
};

inline const PSpec* specs()
{
    static const PSpec s[] =
    {
        { "pitch",  "Pitch",   "PITCH",  "Hz", 25.0f, 160.0f,  52.0f,  55.0f, K_FLOAT, nullptr, &Params::pitch,   "BODY",
          "Where the kick settles. The note name is shown beside it." },
        { "sweep",  "Sweep",   "SWEEP",  "st",  0.0f,  48.0f,  18.0f,  12.0f, K_FLOAT, nullptr, &Params::sweep,   "BODY",
          "How far above PITCH the hit starts. 808 a little, 909 a lot, gabber a lot more." },
        { "bend",   "Bend",    "BEND",   "ms",  2.0f, 300.0f,  30.0f,  30.0f, K_FLOAT, nullptr, &Params::bend,    "BODY",
          "How fast the pitch falls. Short is a snap, long is a zap." },
        { "decay",  "Decay",   "DECAY",  "ms", 50.0f, 4000.0f, 450.0f, 450.0f, K_FLOAT, nullptr, &Params::decay,  "BODY",
          "Time until the body is 60 dB down." },
        { "curve",  "Curve",   "CURVE",  "%",   0.0f,   1.0f,  0.15f,  0.0f,  K_FLOAT, nullptr, &Params::curve,   "BODY",
          "0: a struck drum's exponential. 100: held full, then gone - the modern sub." },
        { "wave",   "Wave",    "WAVE",   "%",   0.0f,   1.0f,  0.0f,   0.0f,  K_FLOAT, nullptr, &Params::wave,    "BODY",
          "Sine, through triangle (the 909), to a rounded square." },
        { "skin",   "Skin",    "SKIN",   "%",   0.0f,   1.0f,  0.0f,   0.0f,  K_FLOAT, nullptr, &Params::skin,    "BODY",
          "From an electronic oscillator to a real drum head: membrane modes, and a pitch that rises the harder you hit." },
        { "click",  "Click",   "CLICK",  "%",   0.0f,   1.0f,  0.45f,  0.0f,  K_FLOAT, nullptr, &Params::click,   "HIT",
          "The beater." },
        { "tone",   "Tone",    "TONE",   "%",   0.0f,   1.0f,  0.55f,  0.0f,  K_FLOAT, nullptr, &Params::tone,    "HIT",
          "Felt thud, wooden knock, the 909's noise click, a digital tick." },
        { "grit",   "Grit",    "GRIT",   "%",   0.0f,   1.0f,  0.0f,   0.0f,  K_FLOAT, nullptr, &Params::grit,    "ERA",
          "Lower sample rate and bit depth: 12-bit SP-12 and Linn 9000 around 30 %, 8-bit DMX around 55 %." },
        { "room",   "Room",    "ROOM",   "%",   0.0f,   1.0f,  0.0f,   0.0f,  K_FLOAT, nullptr, &Params::room,    "ERA",
          "The air around a real kit. Into DRIVE it becomes a techno rumble." },
        { "attack", "Attack",  "ATTACK", "bi", -1.0f,   1.0f,  0.0f,   0.0f,  K_FLOAT, nullptr, &Params::attack,  "SHAPE",
          "Transient: more or less of the first few milliseconds." },
        { "sustain","Sustain", "SUSTAIN","bi", -1.0f,   1.0f,  0.0f,   0.0f,  K_FLOAT, nullptr, &Params::sustain, "SHAPE",
          "Transient: more or less of the tail." },
        { "drive",  "Drive",   "DRIVE",  "%",   0.0f,   1.0f,  0.0f,   0.0f,  K_FLOAT, nullptr, &Params::drive,   "SHAPE",
          "Four engines from Battlestar Overdrive, level-matched by measurement." },
        { "engine", "Engine",  "ENGINE", "",    0.0f,   3.0f,  0.0f,   0.0f,  K_CHOICE,
          "IDLE BURN|HYPERDRIVE|RAZOR WING|SUPERNOVA", &Params::engine, "SHAPE",
          "IDLE BURN warm tube, HYPERDRIVE harmonics, RAZOR WING hard clip, SUPERNOVA crushed." },
        { "colour", "Colour",  "COLOUR", "%",   0.0f,   1.0f,  1.0f,   0.0f,  K_FLOAT, nullptr, &Params::colour,  "SHAPE",
          "The drive's low-pass. Fully open is no filter at all." },
        { "comp",   "Comp",    "COMP",   "%",   0.0f,   1.0f,  0.0f,   0.0f,  K_FLOAT, nullptr, &Params::comp,    "SHAPE",
          "Threshold and ratio on one knob, with its own make-up gain." },
        { "speed",  "Speed",   "SPEED",  "%",   0.0f,   1.0f,  0.5f,   0.0f,  K_FLOAT, nullptr, &Params::speed,   "SHAPE",
          "Slow lets the hit punch through; fast flattens and pumps." },
        { "level",  "Level",   "LEVEL",  "dB", -24.0f,  6.0f,  0.0f,   0.0f,  K_FLOAT, nullptr, &Params::level,   "OUT",
          "Output. A soft ceiling holds everything under 0 dBFS." },
        { "velo",   "Velocity","VELO",   "%",   0.0f,   1.0f,  0.5f,   0.0f,  K_FLOAT, nullptr, &Params::velo,    "OUT",
          "How much a hard hit is louder, brighter and bends further." },
        { "key",    "Key track","KEY",   "",    0.0f,   1.0f,  0.0f,   0.0f,  K_BOOL,  nullptr, &Params::key,     "OUT",
          "On: the MIDI note sets the pitch, C1 = PITCH. Off: every note plays the same kick." },
        { "snare",  "Snare",   "SNARE",  "%",   0.0f,   1.0f,  0.0f,   0.0f,  K_FLOAT, nullptr, &Params::snare,   "KIT",
          "The snare beside the kick: the kick's air sets its wires buzzing and its heads ringing. Every recorded kit has it. 0: none." },
        { "sntune", "Snare tune","TUNE", "Hz", 150.0f, 500.0f, 310.0f, 0.0f,  K_FLOAT, nullptr, &Params::sntune,  "KIT",
          "The snare's lowest ringing tone; its others sit above it." },
        { "sndecay","Snare decay","DECAY","ms", 50.0f, 2000.0f, 500.0f, 300.0f, K_FLOAT, nullptr, &Params::sndecay, "KIT",
          "How long the snare keeps on after the kick (to 60 dB down)." },
        { "snmix",  "Snare tone","TONE",  "%",   0.0f,   1.0f,  0.3f,   0.0f,  K_FLOAT, nullptr, &Params::snmix,   "KIT",
          "0: only the wires' buzz. 100: only the heads' ring." },
        { "ring",   "Ring",    "RING",   "%",   0.0f,   1.0f,  0.0f,   0.0f,  K_FLOAT, nullptr, &Params::ring,    "BODY",
          "A real kick drops fast while the beater and the air in the shell take the energy, then its heads ring on quietly. Up: a longer quiet ring. 0: one decay all the way." },
        { "ringat", "Ring at", "AT",     "dB", -60.0f,  -6.0f, -30.0f,  0.0f,  K_FLOAT, nullptr, &Params::ringat,  "BODY",
          "How far the kick has fallen when the quiet ring takes over. A harder hit gets there later." },
        { "second", "Second",  "SECOND", "%",   0.0f,   1.0f,  0.0f,   0.0f,  K_FLOAT, nullptr, &Params::second,  "BODY",
          "A kick with two heads has two body tones: the heads moving together (PITCH, long) and against each other through the air (this one, above it, shorter). 0: one tone." },
        { "interval","Interval","INTERVAL","st", 0.5f, 12.0f,  4.0f,   0.0f,  K_FLOAT, nullptr, &Params::interval,"BODY",
          "How far the second tone sits above PITCH." },
        { "seclen", "Second length","LENGTH","x", 0.1f,  1.0f,  0.5f,   0.0f,  K_FLOAT, nullptr, &Params::seclen,  "BODY",
          "The second tone's decay against DECAY (at most as long)." },
        { "shell",  "Shell",   "SHELL",  "%",   0.0f,   1.0f,  0.0f,   0.0f,  K_FLOAT, nullptr, &Params::shell,   "BODY",
          "The shell and the front head ring on after the hit: a cluster of low tones around and above PITCH, measured on a recorded kick. 0: none." },
        { "shelllen","Shell length","LENGTH","ms",100.0f,2000.0f,600.0f, 600.0f, K_FLOAT, nullptr, &Params::shelllen,"BODY",
          "How long the shell rings (to 60 dB down)." },
        { "roomcut","Room low cut","LOW CUT","%", 0.0f,   1.0f,  0.0f,   0.0f,  K_FLOAT, nullptr, &Params::roomcut, "ERA",
          "What the ROOM hears: up, it takes only the beater and the snare, not the body, so the air comes without the boom. 0: everything." },
        { "snap",   "Snap",    "SNAP",   "%",   0.0f,   1.0f,  0.0f,   0.0f,  K_FLOAT, nullptr, &Params::snap,    "HIT",
          "How much louder and brighter the beater cracks on a hard hit than on a soft one. 0: as VELO and TONE set it." },
        { "burst",  "Burst",   "BURST",  "%",   0.0f,   1.0f,  0.0f,   0.0f,  K_FLOAT, nullptr, &Params::burst,   "HIT",
          "The head and the air in the shell answering the beater: a flat noise that swells for a few milliseconds and then falls. Follows the beater's velocity and SNAP. 0: none." },
        { "burstat","Burst peak","PEAK", "ms",  0.5f,  15.0f,  4.0f,   4.0f,  K_FLOAT, nullptr, &Params::burstat, "HIT",
          "How long the burst takes to swell to its peak after the beater lands." },
        { "burstlen","Burst length","LENGTH","ms",10.0f,300.0f, 60.0f,  60.0f, K_FLOAT, nullptr, &Params::burstlen,"HIT",
          "How long the burst takes to fall from its peak to 60 dB down." },
        { "burstbright","Burst bright","BRIGHT","%", 0.0f, 1.0f, 0.2f,  0.0f,  K_FLOAT, nullptr, &Params::burstbright, "HIT",
          "How bright the burst is: up, it loses its low middle and becomes a hiss; down, a fuller thump of air." },
        { "diffuse","Room diffusion","DIFFUSE","%", 0.0f, 1.0f, 0.0f,   0.0f,  K_FLOAT, nullptr, &Params::diffuse, "ERA",
          "Smears the ROOM's echoes into a wash, so the air sounds like air and not a comb. 0: the room as it was." },
        { "punch",  "Punch",   "PUNCH",  "%",   0.0f,   1.0f,  0.0f,   0.0f,  K_FLOAT, nullptr, &Params::punch,   "SHAPE",
          "How much harder a hard hit lands: its first swing jumps out and the beater's burst lasts longer, rising steeply with velocity, so soft hits stay as they are. 0: a hard hit is a louder soft one." },
    };
    return s;
}

constexpr int kNumParams = 40;

enum { ENG_IDLE = 0, ENG_HYPER, ENG_RAZOR, ENG_NOVA, NUM_DRIVE_ENGINES };

//  the SIMPLE view (261219, as ATom's and Snare Tactics'): what a basic kick needs. It is a VIEW: the panel hides the
//  rest, but every control stays in the host and the preset, so switching views never changes the sound.
inline bool inSimpleView (const char* id)
{
    static const char* const kSimple[] = { "pitch", "sweep", "bend", "decay", "click", "tone", "room", "snare",
                                           "drive", "engine", "comp", "level", "velo", "key" };
    for (const char* s : kSimple)
    {
        const char* a = s; const char* b = id;
        while (*a && *a == *b) { ++a; ++b; }
        if (*a == 0 && *b == 0) return true;
    }
    return false;
}

} // namespace ks
