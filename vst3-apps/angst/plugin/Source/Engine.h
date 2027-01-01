#pragma once
#include <cstdint>
#include <cstddef>

/*  ANGST - the aggressive bass synth.  Sound engine.

    Plain C++17: no JUCE in this file or in Engine.cpp / Presets.cpp, so the
    offline bench compiles the very code the plug-in runs.

    THE ONE IDEA: the sub never breaks.  The sound is split at the source.
    A clean mono CORE carries the fundamental and is never driven, filtered,
    detuned or widened.  Everything violent happens to the UPPER path, which
    is high-passed just above the core's pitch (a key-tracked 24 dB/oct
    crossover), so it can be destroyed without the bass leaving.

    Path (see ANGST-DESIGN.md):
      CORE  ---------------------------------------------.
      A, B (unison), AUX 1-3, tension pair                 \
        -> BITE shelf -> drive -> FILTER -> drive -> amp -> crossover HP -> + -> glue -> clipper
    The voice runs oversampled (4x at 44.1/48 k, 2x above); the clipper has
    its own 2x stage.  Latency is constant for a sample rate (latency()).
*/

namespace an {

// ------------------------------------------------------------------ kinds
enum Kind {
    K_PCT = 0,   // 0..1 shown as 0..100 %
    K_BIPOL,     // -1..1 shown as -100..+100 %
    K_CHOICE,    // integer index into '|'-separated names
    K_INT,       // integer in real units (semitones, voices, octaves)
    K_HZ,        // lo..hi Hz, logarithmic
    K_SEC,       // lo..hi seconds, logarithmic
    K_DB,        // lo..hi dB, linear
    K_ST,        // semitones, continuous
    K_CENT,      // cents, continuous
    K_ONOFF      // 0 or 1
};

// ------------------------------------------------------------------ flags
enum Flag {
    F_MAIN    = 1,   // one of the eight big controls
    F_STAGE   = 2,   // offered to the host (automatable). 55 at most: with the wrapper's 5 rack macros and Bypass that is 61, and Live shows nothing above 64
    F_MOMENT  = 4,   // momentary (the ATTACK button)
    F_NOSTORE = 8,   // not part of a factory sound (the player's own: volume, bend range, the button)
    F_PANIC   = 16,  // a PANIC ATTACK knob (amount)
    F_DEPTH   = 32   // a PANIC knob's ATTACK depth
};

/*  ONE table.  Enum, specs, host parameters, presets, panel and bench all
    walk it, so nothing can be read in a different order from its declaration.

    X(id, name, group, kind, lo, hi, default, choices, flags, hint)            */

#define AN_AUX_WAVES   "SINE|SAW|SQUARE|NOISE|METAL"
#define AN_AUX_ROLES   "MIX|FM|RING|SYNC"
#define AN_OSC_WAVES   "SAW|PULSE|FOLD|VOX"
#define AN_LFO_SHAPES  "SINE|TRIANGLE|RAMP DOWN|RAMP UP|SQUARE|RANDOM"
#define AN_LFO_SYNC    "FREE|4 BARS|2 BARS|1 BAR|1/2|1/4|1/8|1/16|1/32|1/4 T|1/8 T|1/16 T|1/4 D|1/8 D|1/16 D|NOTE /2|NOTE|NOTE x2|NOTE x3|NOTE x5|NOTE x7"
#define AN_LFO_RANGES  "SLOW|20-200 HZ|200 HZ-2 KHZ|2-10 KHZ"
#define AN_BEATS       "KEY|1/1|1/2|1/4|1/8|1/16|1/32|1/64|1/2 T|1/4 T|1/8 T|1/16 T|1/32 T"
#define AN_MOD_TARGETS "OFF|CUTOFF|RESONANCE|DIRT|FEEDBACK|FB TONE|A SHAPE|B SHAPE|PITCH|AUX 1 LEVEL|AUX 2 LEVEL|AUX 3 LEVEL|BITE|UPPER LEVEL|MENACE"

#define AN_AUX(X, n, N, wdef, idef, rdef)                                                                                   \
  X(aux##n##_wave,  "AUX " N " WAVE",     "AUX " N, K_CHOICE, 0.f, 4.f, wdef, AN_AUX_WAVES, 0,                              \
    "What auxiliary oscillator " N " plays: a sine, saw, square, pitched noise or a metallic cluster. With ROLE on SYNC it is not heard: only its pitch counts.")                    \
  X(aux##n##_int,   "AUX " N " INTERVAL", "AUX " N, K_INT, -24.f, 36.f, idef, nullptr, 0,                                   \
    "How many semitones above or below the played note auxiliary " N " sits.")                                             \
  X(aux##n##_level, "AUX " N " LEVEL",    "AUX " N, K_PCT, 0.f, 1.f, 0.f, nullptr, F_STAGE,                                 \
    "How much auxiliary " N " does in its role: loudness, FM depth, ring depth, or how far the sync tone is swept.")       \
  X(aux##n##_role,  "AUX " N " ROLE",     "AUX " N, K_CHOICE, 0.f, 3.f, rdef, AN_AUX_ROLES, 0,                              \
    "MIX is heard as it is; FM bends the phase of A and B; RING multiplies them; SYNC restarts A at its pitch.")

#define AN_LFO(X, n, N, tdef)                                                                                               \
  X(lfo##n##_rate,   "LFO " N " RATE",   "LFO " N, K_HZ, 0.02f, 40.f, (n == 1 ? 2.f : 0.3f), nullptr, F_STAGE,              \
    "Speed of LFO " N " when SYNC is FREE: 0.02 to 40 Hz on SLOW, or across the chosen fast RANGE.")                       \
  X(lfo##n##_sync,   "LFO " N " SYNC",   "LFO " N, K_CHOICE, 0.f, 20.f, 0.f, AN_LFO_SYNC, 0,                                \
    "FREE uses the RATE knob; a note value locks LFO " N " to the host's bars; NOTE runs it at a multiple of the played pitch, so what it adds stays in tune.") \
  X(lfo##n##_shape,  "LFO " N " SHAPE",  "LFO " N, K_CHOICE, 0.f, 5.f, 0.f, AN_LFO_SHAPES, 0,                               \
    "The curve LFO " N " draws.")                                                                                          \
  X(lfo##n##_target, "LFO " N " TARGET", "LFO " N, K_CHOICE, 0.f, 14.f, tdef, AN_MOD_TARGETS, 0,                            \
    "What LFO " N " moves.")                                                                                               \
  X(lfo##n##_amt,    "LFO " N " AMOUNT", "LFO " N, K_BIPOL, -1.f, 1.f, 0.f, nullptr, F_STAGE,                               \
    "How far LFO " N " moves its target, up or down.")                                                                     \
  X(lfo##n##_range,  "LFO " N " RANGE",  "LFO " N, K_CHOICE, 0.f, 3.f, 0.f, AN_LFO_RANGES, 0,                               \
    "SLOW is an ordinary LFO; the three fast stages run it at audio rate, restarted on each note: the target is torn, not swept. On PITCH a fast LFO leaves the core alone; MENACE cannot follow one.")

#define AN_PANIC(X, id, NAME, hintA)                                                                                        \
  X(pa_##id,  NAME,           "PANIC", K_PCT, 0.f, 1.f, 0.f, nullptr, F_STAGE | F_PANIC, hintA)                             \
  X(pd_##id,  NAME " ATTACK", "PANIC", K_PCT, 0.f, 1.f, 0.f, nullptr, F_DEPTH,                                              \
    "Where " NAME " goes while the ATTACK button is held.")

#define AN_PARAMS(X)                                                                                                        \
  /* ---- the eight big controls ---- */                                                                                    \
  X(hit,      "HIT",       "MAIN", K_PCT, 0.f, 1.f, 0.5f, nullptr, F_MAIN | F_STAGE,                                        \
    "The front of the note: pitch snap, a push of level and a short crack of noise, with every note starting the same way.")\
  X(weight,   "WEIGHT",    "MAIN", K_PCT, 0.f, 1.f, 0.6f, nullptr, F_MAIN | F_STAGE,                                        \
    "Level of the clean core under the sound; past the middle it also adds harmonics so small speakers hear the bass.")    \
  X(bite,     "BITE",      "MAIN", K_PCT, 0.f, 1.f, 0.3f, nullptr, F_MAIN | F_STAGE,                                        \
    "Upper mids: pushes the highs into the drive and lifts the 3 kHz range so the bass cuts through.")                     \
  X(dirt,     "DIRT",      "MAIN", K_PCT, 0.f, 1.f, 0.45f, nullptr, F_MAIN | F_STAGE,                                       \
    "How hard the upper path is driven; the loudness stays the same and the core stays clean.")                            \
  X(menace,   "MENACE",    "MAIN", K_PCT, 0.f, 1.f, 0.f, nullptr, F_MAIN | F_STAGE,                                         \
    "Unease: slow beating, a dark formant, then a minor second and a tritone grinding under the note.")                    \
  X(cutoff,   "CUTOFF",    "MAIN", K_HZ, 30.f, 18000.f, 900.f, nullptr, F_MAIN | F_STAGE,                                   \
    "Where the filter sits; on COMB it is the pitch of the metal, on THROAT the vowel.")                                   \
  X(res,      "RESONANCE", "MAIN", K_PCT, 0.f, 1.f, 0.25f, nullptr, F_MAIN | F_STAGE,                                       \
    "Emphasis at the cutoff; the low mids are kept. At the top LADDER and SCREAM sing by themselves, and COMB rings on.")                           \
  X(length,   "LENGTH",    "MAIN", K_SEC, 0.03f, 12.f, 0.6f, nullptr, F_MAIN | F_STAGE,                                     \
    "How long a note takes to fall to its SUSTAIN level; it also stretches RELEASE and ENV DECAY. With SUSTAIN at 100 % there is nothing to fall to, and only that stretch is left.")          \
  /* ---- core ---- */                                                                                                      \
  X(core_shape, "CORE SHAPE",  "CORE", K_PCT, 0.f, 1.f, 0.f, nullptr, F_STAGE,                                              \
    "The core's wave, from a sine through a triangle to a rounded square.")                                                \
  X(core_oct,   "CORE OCTAVE", "CORE", K_CHOICE, 0.f, 1.f, 0.f, "NOTE|OCTAVE BELOW", 0,                                     \
    "Whether the core plays the note itself or the octave under it.")                                                      \
  /* ---- oscillator A ---- */                                                                                              \
  X(a_wave,  "A WAVE",  "OSC A", K_CHOICE, 0.f, 3.f, 0.f, AN_OSC_WAVES, 0,                                                  \
    "Oscillator A: saw, pulse, a folded sine or a vowel-like sync tone.")                                                  \
  X(a_shape, "A SHAPE", "OSC A", K_PCT, 0.f, 1.f, 0.f, nullptr, F_STAGE,                                                    \
    "Reshapes A: adds the octave to the saw, narrows the pulse, folds the sine further, raises the vowel.")                \
  X(a_pitch, "A PITCH", "OSC A", K_INT, -24.f, 24.f, 0.f, nullptr, 0,                                                       \
    "Oscillator A in semitones against the played note.")                                                                  \
  X(a_level, "A LEVEL", "OSC A", K_PCT, 0.f, 1.f, 1.f, nullptr, F_STAGE,                                                    \
    "Loudness of oscillator A going into the drive and the filter.")                                                       \
  /* ---- oscillator B ---- */                                                                                              \
  X(b_wave,  "B WAVE",  "OSC B", K_CHOICE, 0.f, 3.f, 1.f, AN_OSC_WAVES, 0,                                                  \
    "Oscillator B: saw, pulse, a folded sine or a vowel-like sync tone.")                                                  \
  X(b_shape, "B SHAPE", "OSC B", K_PCT, 0.f, 1.f, 0.f, nullptr, F_STAGE,                                                    \
    "Reshapes B in the same way as A SHAPE.")                                                                              \
  X(b_pitch, "B PITCH", "OSC B", K_INT, -24.f, 24.f, 0.f, nullptr, F_STAGE,                                                 \
    "Oscillator B in semitones against the played note.")                                                                  \
  X(b_fine,  "B FINE",  "OSC B", K_CENT, -50.f, 50.f, 0.f, nullptr, 0,                                                      \
    "Fine tuning of B in cents; small values make A and B beat.")                                                          \
  X(b_level, "B LEVEL", "OSC B", K_PCT, 0.f, 1.f, 0.f, nullptr, F_STAGE,                                                    \
    "Loudness of oscillator B going into the drive and the filter.")                                                       \
  X(b_beat,  "B BEAT",  "OSC B", K_CHOICE, 0.f, 12.f, 0.f, AN_BEATS, F_STAGE,                                               \
    "KEY plays B as a pitch. A note value locks B's cycle to the host's bars instead: each edge is a click that strikes the filter and the drive on the grid. B PITCH then multiplies (+1..+7 = x2..x8) or divides the speed, B FINE shifts the click off the grid, B SHAPE goes from sharp to round; PULSE and VOX click twice a cycle.") \
  /* ---- unison (above the split only) ---- */                                                                             \
  X(uni_voices, "UNISON",        "UNISON", K_INT, 1.f, 7.f, 1.f, nullptr, 0,                                                \
    "How many detuned copies of A and B play; the core is never doubled.")                                                 \
  X(uni_detune, "UNISON DETUNE", "UNISON", K_PCT, 0.f, 1.f, 0.3f, nullptr, F_STAGE,                                         \
    "How far the unison copies are spread in pitch.")                                                                      \
  X(width,      "WIDTH",         "UNISON", K_PCT, 0.f, 1.f, 0.5f, nullptr, F_STAGE,                                         \
    "Stereo spread of the unison copies; the bass below the split stays in the middle and the mono sum stays whole.")      \
  /* ---- auxiliaries ---- */                                                                                               \
  AN_AUX(X, 1, "1", 0.f, 12.f, 1.f)                                                                                         \
  AN_AUX(X, 2, "2", 2.f, 0.f, 2.f)                                                                                          \
  AN_AUX(X, 3, "3", 3.f, 24.f, 0.f)                                                                                         \
  /* ---- filter ---- */                                                                                                    \
  X(filt_type, "FILTER",       "FILTER", K_CHOICE, 0.f, 3.f, 0.f, "LADDER|SCREAM|COMB|THROAT", 0,                           \
    "LADDER is thick, SCREAM howls into its own distortion, COMB rings like metal, THROAT speaks vowels.")                 \
  X(fenv_amt,  "FILTER ENV",   "FILTER", K_BIPOL, -1.f, 1.f, 0.45f, nullptr, F_STAGE,                                       \
    "How far the envelope opens the filter on each note, or closes it when turned left.")                                  \
  X(keyfollow, "KEY FOLLOW",   "FILTER", K_PCT, 0.f, 1.f, 0.3f, nullptr, 0,                                                 \
    "How much the filter moves up the keyboard with the notes.")                                                           \
  /* ---- drive ---- */                                                                                                     \
  X(drive_kind, "DRIVE KIND",  "DRIVE", K_CHOICE, 0.f, 5.f, 0.f, "TUBE|CLIP|FOLD|RECTIFY|CRUSH|AMP", 0,                     \
    "TUBE is warm and uneven, CLIP is square and buzzy, FOLD is metallic, RECTIFY adds the octave, CRUSH is digital, AMP is a high-gain stack.") \
  X(drive_pos,  "DRIVE PLACE", "DRIVE", K_CHOICE, 0.f, 2.f, 1.f, "BEFORE FILTER|AFTER FILTER|BOTH", 0,                      \
    "Driving before the filter is tamed by it; after the filter the resonance is torn up too.")                            \
  X(drive_fb,   "FEEDBACK",    "DRIVE", K_PCT, 0.f, 1.f, 0.f, nullptr, F_STAGE,                                             \
    "Feeds the drive's output back into itself: first a tuned ring, then a howl that the note has to fight.")              \
  X(fb_tone,    "FB TONE",     "DRIVE", K_PCT, 0.f, 1.f, 0.25f, nullptr, F_STAGE,                                           \
    "Tunes the feedback from the note itself up to four octaves above; sweeping it makes the drive talk.")                 \
  /* ---- hit ---- */                                                                                                       \
  X(snap,      "SNAP",       "HIT", K_ST, 0.f, 48.f, 12.f, nullptr, 0,                                                      \
    "How far above the note the pitch starts when HIT is up.")                                                             \
  X(snap_time, "SNAP TIME",  "HIT", K_SEC, 0.004f, 0.25f, 0.03f, nullptr, 0,                                                \
    "How quickly the pitch falls onto the note.")                                                                          \
  X(crack,     "CRACK",      "HIT", K_PCT, 0.f, 1.f, 0.4f, nullptr, 0,                                                      \
    "Loudness of the short burst of noise at the very front, scaled by HIT.")                                              \
  /* ---- amp envelope ---- */                                                                                              \
  X(amp_attack,  "ATTACK TIME", "AMP", K_SEC, 0.0005f, 2.f, 0.001f, nullptr, 0,                                             \
    "How fast a note reaches full level.")                                                                                 \
  X(amp_sustain, "SUSTAIN",     "AMP", K_PCT, 0.f, 1.f, 0.7f, nullptr, F_STAGE,                                             \
    "The level a held note settles at after LENGTH.")                                                                      \
  X(amp_release, "RELEASE",     "AMP", K_SEC, 0.005f, 6.f, 0.08f, nullptr, 0,                                               \
    "How long the note takes to die away after the key is let go. LENGTH stretches it: about a third of this at short LENGTHs, up to three times at long ones.")                                                        \
  /* ---- filter / mod envelope ---- */                                                                                     \
  X(fenv_attack,  "ENV ATTACK",  "ENV", K_SEC, 0.0005f, 2.f, 0.001f, nullptr, 0,                                            \
    "How fast the filter envelope rises.")                                                                                 \
  X(fenv_decay,   "ENV DECAY",   "ENV", K_SEC, 0.01f, 8.f, 0.25f, nullptr, F_STAGE,                                         \
    "How fast the filter envelope falls back. LENGTH stretches it: about a third of this at short LENGTHs, up to three times at long ones.")                                                                            \
  X(fenv_sustain, "ENV SUSTAIN", "ENV", K_PCT, 0.f, 1.f, 0.f, nullptr, 0,                                                   \
    "Where the filter envelope rests while the key is held.")                                                              \
  X(fenv_curve,   "ENV CURVE",   "ENV", K_PCT, 0.f, 1.f, 0.5f, nullptr, 0,                                                  \
    "Shape of the fall: left is a straight line, right drops at once and creeps the rest.")                                \
  X(menv_target,  "ENV TARGET",  "ENV", K_CHOICE, 0.f, 14.f, 0.f, AN_MOD_TARGETS, 0,                                        \
    "A second thing the same envelope moves, besides the filter.")                                                         \
  X(menv_amt,     "ENV AMOUNT",  "ENV", K_BIPOL, -1.f, 1.f, 0.f, nullptr, 0,                                                \
    "How far the envelope moves its second target.")                                                                       \
  /* ---- LFOs ---- */                                                                                                      \
  AN_LFO(X, 1, "1", 1.f)                                                                                                    \
  AN_LFO(X, 2, "2", 0.f)                                                                                                    \
  /* ---- playing ---- */                                                                                                   \
  X(mode,       "MODE",        "PLAY", K_CHOICE, 0.f, 1.f, 0.f, "RETRIGGER|LEGATO", 0,                                      \
    "RETRIGGER hits every note afresh; LEGATO glides between overlapping notes without a new front.")                      \
  X(glide,      "GLIDE",       "PLAY", K_SEC, 0.005f, 2.f, 0.005f, nullptr, 0,                                              \
    "Time to slide from one note to the next; fully left is off.")                                                         \
  X(octave,     "OCTAVE",      "PLAY", K_INT, -3.f, 3.f, 0.f, nullptr, 0,                                                   \
    "Moves the whole instrument in octaves.")                                                                              \
  X(bend_range, "BEND RANGE",  "PLAY", K_INT, 1.f, 24.f, 2.f, nullptr, F_NOSTORE,                                           \
    "How many semitones the pitch wheel reaches.")                                                                         \
  X(velocity,   "VELOCITY",    "PLAY", K_PCT, 0.f, 1.f, 0.3f, nullptr, 0,                                                   \
    "How much harder playing makes the note louder, brighter and its front sharper.")                                      \
  X(wheel,      "WHEEL",       "PLAY", K_CHOICE, 0.f, 4.f, 4.f, "VIBRATO|CUTOFF|DIRT|MENACE|ATTACK", 0,                     \
    "What the modulation wheel does; on ATTACK it works like holding the ATTACK button part of the way.")                  \
  /* ---- end of the chain ---- */                                                                                          \
  X(glue,   "GLUE",   "OUT", K_PCT, 0.f, 1.f, 0.3f, nullptr, 0,                                                             \
    "A compressor over core and upper together, so they move as one sound.")                                               \
  X(trim,   "LEVEL",  "OUT", K_DB, -24.f, 12.f, 0.f, nullptr, 0,                                                            \
    "The sound's own level into the compressor and clipper; factory sounds are matched with it.")                          \
  X(volume, "VOLUME", "OUT", K_DB, -36.f, 0.f, 0.f, nullptr, F_NOSTORE,                                                     \
    "Your output level, after the clipper; sounds never change it. All the way down is OFF.")                                                       \
  /* ---- PANIC ATTACK: five in the engine, four after it ---- */                                                           \
  AN_PANIC(X, flinch,     "FLINCH",     "Every note jerks: its pitch, filter and start jump by an amount that is the same each time the song plays.") \
  AN_PANIC(X, choke,      "CHOKE",      "A starved supply: the louder the sound, the more it gasps, sags and cuts out.")    \
  AN_PANIC(X, throat,     "THROAT",     "A vocal filter that clenches shut as the note dies.")                             \
  AN_PANIC(X, dissociate, "DISSOCIATE", "The upper sound drifts away from its own bass, in pitch and in time.")            \
  AN_PANIC(X, tremor,     "TREMOR",     "A heartbeat that speeds up into a shudder the longer the note is held.")          \
  AN_PANIC(X, intrusive,  "INTRUSIVE THOUGHT", "Pieces of earlier notes break in, locked to the tempo.")                   \
  AN_PANIC(X, tunnel,     "TUNNEL",     "The sound narrows and closes the longer you hold; the next note opens it again.") \
  AN_PANIC(X, seizure,    "SEIZURE",    "Tiny slices freeze and stutter, locked to the tempo.")                            \
  AN_PANIC(X, blackout,   "BLACKOUT",   "Sudden dropouts and tape-stop falls, locked to the tempo.")                       \
  X(attack,   "ATTACK",   "ATTACK", K_ONOFF, 0.f, 1.f, 0.f, nullptr, F_STAGE | F_MOMENT | F_NOSTORE,                        \
    "Hold it: every PANIC knob moves towards its own ATTACK setting; let go and they calm down again.")                    \
  X(rise,     "RISE",     "ATTACK", K_SEC, 0.005f, 8.f, 0.15f, nullptr, F_STAGE,                                                  \
    "How long the attack takes to come on.")                                                                               \
  X(calm,     "CALM",     "ATTACK", K_SEC, 0.005f, 12.f, 0.8f, nullptr, F_STAGE,                                                  \
    "How long it takes to pass after the button is let go.")                                                               \
  X(core_too, "CORE TOO", "ATTACK", K_ONOFF, 0.f, 1.f, 0.f, nullptr, 0,                                                     \
    "Lets the PANIC knobs reach the core as well; off, the bass stays solid whatever happens above it.")    \
  /* ---- the way to a second sound: the plug-in does it, the engine is only handed the values ---- */ \
  X(morph, "MORPH", "PLAY", K_PCT, 0.f, 1.f, 0.f, nullptr, F_STAGE | F_NOSTORE, \
    "How far the sound has gone towards the one beside it: every knob glides there, choices change over on the way one by one. At 0 % the loaded sound plays as it is.")

enum P {
#define X(id, name, group, kind, lo, hi, def, choices, flags, hint) p_##id,
    AN_PARAMS(X)
#undef X
    NUM_PARAMS
};

enum { NUM_PANIC = 9 };

struct Spec {
    const char* id;       // stable identifier: host parameter id, preset key
    const char* name;     // what the panel prints
    const char* group;    // panel group
    int         kind;
    float       lo, hi, def;   // real units
    const char* choices;  // '|'-separated, for K_CHOICE
    int         flags;
    const char* hint;     // one plain sentence
};
extern const Spec SPECS[NUM_PARAMS];

float normToValue (int index, float norm);          // 0..1 -> real units (logarithmic for K_HZ and K_SEC, stepped for choices and integers)
float valueToNorm (int index, float value);
void  formatValue (int index, float value, char* out, int outSize);   // "440 Hz", "12 ms", "+7 st", "LADDER"
bool  textToValue (int index, const char* text, float& value);        // the way back: "440 Hz", "3,6 k", "600 ms", "50", "ladder", "off"; false if it is no value
int   findParam   (const char* id);                 // -1 when unknown
int   numChoices  (int index);

//  An LFO's real speed in Hz for a RANGE entry and its RATE value (the RATE knob keeps its 0.02..40 Hz units; on a fast
//  RANGE its position sweeps that stage instead).  For the panel's readout.
float lfoHz (int range, float rateValue);

// ------------------------------------------------------------------ factory sounds
struct PresetValue { int param; float value; };     // real units
struct Preset {
    const char* name;
    const char* group;
    const char* about;          // one line
    const PresetValue* values;  // sparse: everything else is the default
    int   count;
    float trimDb;               // set by the leveller (tools/level: anprobe --level)
};
int           numPresets ();
const Preset& preset (int index);
enum { DEFAULT_PRESET = 0 };

// ------------------------------------------------------------------ meters for a panel
struct Meter {
    float outPeak   = 0;     // output, after VOLUME, peak with a fall-back
    float outRms    = 0;
    float core      = 0;     // level of the clean core
    float upper     = 0;     // level of the upper path
    float drive     = 0;     // 0..1: how much of the drive is working (DIRT after modulation)
    float env       = 0;     // amp envelope of the sounding note
    float filterEnv = 0;
    float cutoffHz  = 0;     // where the filter is now
    float glueDb    = 0;     // gain reduction of the compressor, dB (0 or negative)
    float clip      = 0;     // 0..1: how far into the clipper the peaks went
    float attack    = 0;     // 0..1: the ATTACK ramp
    float panic[NUM_PANIC] = {};     // each knob's amount right now (base moved by ATTACK), in table order
    float panicLive[NUM_PANIC] = {}; // 0..1: what each is doing at this moment (a jerk, a gasp, a slice playing)
    int   note      = -1;
    enum { SCOPE = 512 };
    float scope[SCOPE] = {}; // the output (mono), every other sample; newest at scopePos-1
    int   scopePos  = 0;
};

// ------------------------------------------------------------------ the engine
struct EngineImpl;

class Engine {
public:
    Engine ();
    ~Engine ();
    Engine (const Engine&) = delete;
    Engine& operator= (const Engine&) = delete;

    void prepare (double sampleRate, int maxBlock);   // allocates; call before anything else
    void prepareLike (const Engine&);                  // the same without measuring again: a second engine beside a prepared one
    void snap ();                                      // the values as set now are where it starts: nothing glides in (a clean engine, a new sound)
    void reset ();                                     // silence, all state back to the start (not the parameters)
    int  latency () const;                             // samples, constant for a sample rate

    //  Parameters.  Values are real units; the host layer converts with normToValue.
    void  setParam (int index, float normalised);
    void  setParamValue (int index, float value);
    float getParamValue (int index) const;
    void  loadPreset (int index);                      // every storable parameter; the player's own (F_NOSTORE) are kept
    void  setDefaults ();

    //  Playing.  Call between process() calls; the wrapper splits blocks at events.
    void noteOn (int note, float velocity01);
    void noteOff (int note);
    void pitchBend (float minus1to1);
    void modWheel (float zeroTo1);
    void sustain (bool down);
    void letGo ();                                     // every key and the pedal up; the wheels stay
    void allNotesOff ();                               // also lets go of the pedal and the wheels (fleet rule)

    void setTransport (double bpm, double ppq, bool playing);   // once per block, before process

    void process (float* left, float* right, int numSamples);

    const Meter& meter () const;

    //  For benches only.
    enum BenchFlag { B_NO_PANIC = 1, B_HARD_STEAL = 2, B_NO_CROSSOVER = 4, B_NO_BLEP = 8, B_NO_GUARD = 16 };
    void   setBenchFlags (int flags);
    void   setBenchTune (double semitones);            // offsets every note, to put a test tone on an FFT bin
    double benchDriveMakeup (int kind, float dirt) const;

private:
    EngineImpl* d;
};

} // namespace an
