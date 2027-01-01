#pragma once
/*  POCKET DIMENSION - the one parameter table.

    Host parameters, sounds, panel and bench all derive from SPECS. Values are
    REAL units everywhere (seconds, semitones, Hz, per cent, a choice index);
    toNorm / fromNorm are the only place a 0..1 value exists.

    stage 1 = offered to the host. Ableton Live shows NO parameters at all when a
    plug-in offers more than 64, so at most 56 here (62 in all with the
    rack's five macros and Bypass). The others are saved,
    loaded and can be learnt inside the plug-in, but are not automatable.

    X (id, stage, "name", "GROUP", KIND, lo, hi, default, "unit", "choice|choice", "hint")
*/
#include <cstdio>
#include <cmath>
#include <cstring>
#include <cstdlib>
#include <cctype>
#include <string>
#include <algorithm>

namespace pd {

//  Square: fine near nothing, wide at the ends; on both sides of it where the bottom is minus the top
enum class Kind { Lin, Log, Int, Choice, Square };

#define PD_SHAPES "FALL|RISE|OUT AND BACK|BOUNCE|STEPS|WANDER|SCATTER|DRAWN"

#define PD_PARAMS(X) \
/* ---- the front: each moves many others; in the middle they do nothing. */ \
X(travel,   1,  "TRAVEL",        "FRONT", Lin,    0, 200, 100,        "%",  "", "Scales every path at once: pitch, colour, filter and place.") \
X(strange,  1, "STRANGE",       "FRONT", Lin,    -100, 100, 0,       "%",  "", "Away from the harmonic: more spread, more modulation between the sources, less regular; minus goes the other way.") \
X(density,  1, "DENSITY",       "FRONT", Lin,    -100, 100, 0,       "%",  "", "More or less of everything that fills the spectrum: grain, fold, heat and detune.") \
X(throwall, 1,"THROW",         "FRONT", Lin,    0, 200, 100,        "%",  "", "Scales what every event sends into the echo and the room.") \
X(zip,      1,     "ZIP",           "FRONT", Lin,    -100, 100, 0,       "%",  "", "Closed: short, dry, close. Open: long, far, strange, vast. With LENGTH SYNC on, the length stays on the grid and the rest moves.") \
X(kinship, 1, "KINSHIP",       "FRONT", Lin,    0, 100, 35,         "%",  "", "How different the keys are in FAMILY: at 0 all are the same sound, low they are twins, high they are cousins.") \
/* ---- what a key means */ \
X(keys,    0, "KEYS",          "KEYS",  Choice, 0, 2, 0,            "",   "FAMILY|PITCH|PITCH IN SCALE", "FAMILY: every key is a relative of the sound, C3 is the sound itself. PITCH: every key is its pitch.") \
X(root,    0, "ROOT",          "KEYS",  Choice, 0, 11, 0,           "",   "C|C#|D|D#|E|F|F#|G|G#|A|A#|B", "The key note of the track, for SCALE.") \
X(scale,   0, "SCALE",         "KEYS",  Choice, 0, 9, 0,            "",   "FREE|MINOR|PHRYGIAN|PHRYGIAN MAJOR|HARMONIC MINOR|DORIAN|MAJOR|MINOR PENTATONIC|WHOLE TONES|ROOT AND FIFTH", "Holds the pitches of FAMILY and of PITCH IN SCALE to these notes; FREE leaves them alone.") \
/* ---- the event */ \
X(len,      1,     "LENGTH",        "EVENT", Log,    0.05f, 8.0f, 0.8f,  "s",  "", "How long the way from start to end takes when it is not tied to the song.") \
X(lensync,  1, "LENGTH SYNC",   "EVENT", Choice, 0, 9, 0,            "",   "FREE|1/32|1/16|1/8|1/4|1/2|1 BAR|2 BARS|4 BARS|8 BARS", "Ties the length to the song tempo; FREE uses LENGTH in seconds.") \
X(land,     1,    "LAND",          "EVENT", Choice, 0, 5, 0,            "",   "OFF|BEAT|BAR|2 BARS|4 BARS|8 BARS", "Fits the event so that it ends exactly on the next line of the song, whenever the key was pressed.") \
X(hold,     1,    "HOLD",          "EVENT", Choice, 0, 2, 0,            "",   "ONE SHOT|STAY|GATE", "ONE SHOT plays through, STAY moves between two markers while the key is held, GATE stops with the key.") \
X(staya,    0,   "STAY FROM",     "EVENT", Lin,    0, 100, 35,         "%",  "", "First marker of STAY, as a part of the way.") \
X(stayb,    0,   "STAY TO",       "EVENT", Lin,    0, 100, 65,         "%",  "", "Second marker of STAY, as a part of the way.") \
X(voices,   0,  "VOICES",        "EVENT", Int,    1, 16, 16,          "",   "", "How many events may sound at once; at 1 a new event replaces the one before.") \
X(vary,     0,    "VARY",          "EVENT", Lin,    0, 100, 0,          "%",  "", "How much two strikes of the same key differ; at 0 they are exactly equal.") \
X(vlev,     0,    "VELOCITY LEVEL","EVENT", Lin,    0, 100, 50,         "%",  "", "How much harder playing makes the event louder.") \
X(vcol,     0,    "VELOCITY COLOUR","EVENT",Lin,    -100, 100, 15,      "%",  "", "How much harder playing pushes the COLOUR.") \
X(tune,     0,    "TUNE",          "EVENT", Lin,    -48, 48, 0,         "st", "", "Moves the pitch of everything in semitones.") \
X(stretch, 1, "STRETCH",       "EVENT", Log,    1, 64, 1,           "x",  "", "The same way, many times slower, at the same pitch, with a slow wander that keeps it alive.") \
/* ---- its level */ \
X(front,    1,   "FRONT",         "LEVEL", Log,    0.0003f, 4.0f, 0.0012f, "s", "", "Time from silence to full level at the start.") \
X(contour,  1, "CONTOUR",       "LEVEL", Lin,    -100, 100, 30,      "%",  "", "Level along the way: minus swells towards the end, plus falls away from the start.") \
X(end,      1,     "END",           "LEVEL", Log,    0.002f, 6.0f, 0.03f,"s",  "", "Time to silence after the end of the way or when the key lets go.") \
X(edge,     1,    "EDGE",          "LEVEL", Lin,    0, 100, 25,         "%",  "", "Detail in the first moment: partials start apart, the filter opens and GRAIN thickens, then all of it settles.") \
X(edgelen,  0, "EDGE LENGTH",   "LEVEL", Log,    0.003f, 0.5f, 0.025f,"s", "", "How quickly the first moment settles.") \
/* ---- the path */ \
X(pshp,     0,    "PITCH SHAPE",   "PATH",  Choice, 0, 7, 0,            "",   PD_SHAPES, "The way the pitch travels; ready-made shapes arrive at the pitch of the key.") \
X(pamt,     1,    "PITCH AMOUNT",  "PATH",  Square,    -96, 96, 12,        "st", "", "How far the pitch travels.") \
X(pbend,    0,   "PITCH BEND",    "PATH",  Lin,    -100, 100, 0,       "%",  "", "Moves the action of the pitch curve towards the start (minus) or the end (plus).") \
X(cshp,     0,    "COLOUR SHAPE",  "PATH",  Choice, 0, 7, 0,            "",   PD_SHAPES, "The way the COLOUR travels.") \
X(camt,     1,    "COLOUR AMOUNT", "PATH",  Lin,    -100, 100, 50,      "%",  "", "How far the COLOUR travels, for all its targets.") \
X(cbend,    0,   "COLOUR BEND",   "PATH",  Lin,    -100, 100, 0,       "%",  "", "Moves the action of the colour curve towards the start or the end.") \
X(fshp,     0,    "FILTER SHAPE",  "PATH",  Choice, 0, 7, 0,            "",   PD_SHAPES, "The way the filter frequency travels.") \
X(famt,     1,    "FILTER AMOUNT", "PATH",  Square,    -96, 96, 24,        "st", "", "How far the filter frequency travels.") \
X(fbend,    0,   "FILTER BEND",   "PATH",  Lin,    -100, 100, 0,       "%",  "", "Moves the action of the filter curve towards the start or the end.") \
X(lshp,     0,    "PLACE SHAPE",   "PATH",  Choice, 0, 7, 5,            "",   PD_SHAPES, "The way the place in the stereo picture travels.") \
X(lamt,     1,    "PLACE AMOUNT",  "PATH",  Lin,    -100, 100, 40,      "%",  "", "How far it moves across the stereo picture.") \
X(faramt,   0,  "AWAY AMOUNT",   "PATH",  Lin,    -100, 100, 0,       "%",  "", "How far the place curve also moves the event away from or towards the listener.") \
X(loose,    1,   "LOOSE",         "PATH",  Lin,    0, 100, 20,         "%",  "", "Lets groups of partials travel ahead of or behind each other; they start and arrive together.") \
/* ---- place */ \
X(pan,      1,     "PLACE",         "PLACE", Lin,    -100, 100, 0,       "%",  "", "Where the event ends up in the stereo picture.") \
X(faraway,  1, "AWAY",          "PLACE", Lin,    0, 100, 10,         "%",  "", "Distance: further away is softer, darker and more in the SPACE.") \
X(width,    1,   "WIDTH",         "PLACE", Lin,    0, 100, 60,         "%",  "", "How far the partials are spread between left and right.") \
/* ---- ripple */ \
X(rrate,    1,   "RIPPLE RATE",   "RIPPLE",Log,    0.1f, 200, 9,       "Hz", "", "Speed of the fast movement that rides on the path.") \
X(rsync,    0,   "RIPPLE SYNC",   "RIPPLE",Choice, 0, 8, 0,            "",   "FREE|1/4|1/8|1/8T|1/16|1/16T|1/32|1/32T|1/64", "Ties the ripple to the song tempo.") \
X(rshape,   0,  "RIPPLE SHAPE",  "RIPPLE",Choice, 0, 3, 0,            "",   "SINE|TRIANGLE|SQUARE|STEPS", "Shape of the ripple; STEPS is a new random level each time.") \
X(rrush,    0,   "RUSH",          "RIPPLE",Lin,    -4, 4, 0,           "oct","", "The ripple gets faster (plus) or slower (minus) along the way.") \
X(rirr,     0,    "IRREGULAR",     "RIPPLE",Lin,    0, 100, 35,         "%",  "", "Unevenness of the ripple in timing and depth.") \
X(rgrow,    0,   "RIPPLE GROW",   "RIPPLE",Lin,    -100, 100, 0,       "%",  "", "The ripple grows (plus) or shrinks (minus) along the way.") \
X(rpit,     1,    "RIPPLE PITCH",  "RIPPLE",Square,    0, 48, 0,           "st", "", "How much the ripple moves the pitch.") \
X(rcol,     1,    "RIPPLE COLOUR", "RIPPLE",Lin,    0, 100, 0,          "%",  "", "How much the ripple moves the COLOUR.") \
X(rfil,     1,    "RIPPLE FILTER", "RIPPLE",Lin,    0, 60, 0,           "st", "", "How much the ripple moves the filter frequency.") \
X(rlev,     0,    "RIPPLE LEVEL",  "RIPPLE",Lin,    0, 100, 0,          "%",  "", "How much the ripple cuts into the level.") \
/* ---- oscillators */ \
X(shape1,   1,  "SHAPE 1",       "SOURCE",Lin,    0, 100, 40,         "%",  "", "Spectrum of source 1, from pure over hollow, full and bright to broken.") \
X(spread1,  1, "SPREAD 1",      "SOURCE",Lin,    -100, 100, 0,       "%",  "", "Moves the partials of source 1 closer together (minus) or further apart (plus) than a harmonic tone has them.") \
X(copies1,  0, "COPIES 1",      "SOURCE",Int,    1, 5, 2,            "",   "", "Number of detuned copies of source 1.") \
X(det1,     0,    "DETUNE 1",      "SOURCE",Lin,    0, 100, 14,         "c",  "", "How far the copies of source 1 are apart, each drifting by itself.") \
X(lev1,     0,    "LEVEL 1",       "SOURCE",Lin,    0, 100, 80,         "%",  "", "How much of source 1 is heard; it still acts on source 2 at 0.") \
X(shape2,   1,  "SHAPE 2",       "SOURCE",Lin,    0, 100, 30,         "%",  "", "Spectrum of source 2.") \
X(spread2,  0, "SPREAD 2",      "SOURCE",Lin,    -100, 100, 0,       "%",  "", "Moves the partials of source 2 closer together or further apart.") \
X(copies2,  0, "COPIES 2",      "SOURCE",Int,    1, 5, 1,            "",   "", "Number of detuned copies of source 2.") \
X(det2,     0,    "DETUNE 2",      "SOURCE",Lin,    0, 100, 14,         "c",  "", "How far the copies of source 2 are apart.") \
X(lev2,     0,    "LEVEL 2",       "SOURCE",Lin,    0, 100, 60,         "%",  "", "How much of source 2 is heard.") \
X(ratio2,   1,  "INTERVAL 2",    "SOURCE",Lin,    -48, 48, 7,         "st", "", "Pitch of source 2 compared with source 1.") \
X(follow2,  0, "TRAVEL 2",      "SOURCE",Lin,    -100, 200, 100,     "%",  "", "How much of the pitch path source 2 follows; anything but 100 makes the two move apart.") \
/* ---- between */ \
X(pm12,     1,    "1 BENDS 2",     "BETWEEN",Lin,   0, 100, 20,         "%",  "", "Source 1 modulates the phase of source 2.") \
X(pm21,     0,    "2 BENDS 1",     "BETWEEN",Lin,   0, 100, 0,          "%",  "", "Source 2 modulates the phase of source 1.") \
X(selfm,    1,   "SELF",          "BETWEEN",Lin,   0, 100, 0,          "%",  "", "Each source modulates its own phase, from fuller to rough to noise.") \
X(ring,     0,    "RING",          "BETWEEN",Lin,   0, 100, 0,          "%",  "", "The product of the two sources replaces their sum.") \
X(sync,     0,    "SYNC",          "BETWEEN",Lin,   0, 100, 0,          "%",  "", "Ties the partials of source 2 to those of source 1, while INTERVAL 2 moves the emphasis among them.") \
X(fold,     1,    "FOLD",          "BETWEEN",Lin,   0, 100, 0,          "%",  "", "Folds the wave over itself, which makes the spectrum denser.") \
/* ---- grain */ \
X(gdens,    1,   "GRAIN DENSITY", "GRAIN", Log,    1, 20000, 200,     "/s", "", "From single specks over crackle to a dense hiss.") \
X(gcol,     0,    "GRAIN COLOUR",  "GRAIN", Log,    60, 14000, 2500,    "Hz", "", "Where in the spectrum the grain lies.") \
X(gfocus,   0,  "GRAIN FOCUS",   "GRAIN", Lin,    0, 100, 30,         "%",  "", "From broad noise to grains that ring at a pitch.") \
X(gwand,    0,   "GRAIN SPREAD",  "GRAIN", Lin,    0, 100, 40,         "%",  "", "How different the grains are from each other in colour and place.") \
X(glev,     1,    "GRAIN LEVEL",   "GRAIN", Lin,    0, 100, 0,          "%",  "", "How much of the grain is heard directly.") \
X(gbody,    0,   "GRAIN TO BODY", "GRAIN", Lin,    0, 100, 20,         "%",  "", "How much the grain excites the BODY.") \
X(gosc,     0,    "GRAIN BENDS",   "GRAIN", Lin,    0, 100, 0,          "%",  "", "How much the grain modulates both sources, which roughens them from the inside.") \
/* ---- body */ \
X(bmix,     1,    "BODY",          "BODY",  Lin,    0, 100, 0,          "%",  "", "How much of the sound goes through the BODY's resonances.") \
X(bsize,    1,   "BODY PITCH",    "BODY",  Lin,    -40, 60, 0,         "st", "", "Pitch of the BODY compared with the middle C, or with the note when it follows.") \
X(bkey,     0,    "BODY FOLLOWS",  "BODY",  Lin,    0, 100, 0,          "%",  "", "How much the BODY's pitch follows the key.") \
X(bmat,     0,    "MATERIAL",      "BODY",  Lin,    0, 100, 40,         "%",  "", "Order of the resonances: harmonic, then stretched, then diffuse.") \
X(bloss,    0,   "LOSS",          "BODY",  Log,    0.02f, 8, 0.4f,     "s",  "", "How long the resonances ring.") \
X(bmodes,   0,  "RESONANCES",    "BODY",  Int,    8, 24, 16,          "",   "", "Number of resonances.") \
X(bcomb,    0,   "BODY COMB",     "BODY",  Lin,    0, 100, 20,         "%",  "", "How much a tuned delay joins the resonances.") \
/* ---- filter, heat */ \
X(fmode,    0,   "FILTER",        "FILTER",Choice, 0, 3, 0,            "",   "LOW|BAND|NOTCH PAIR|COMB", "What the filter lets through.") \
X(fcut,     1,    "FREQUENCY",     "FILTER",Log,    30, 18000, 4000,    "Hz", "", "Where the filter arrives at the end of its path.") \
X(fres,     1,    "RESONANCE",     "FILTER",Lin,    0, 100, 20,         "%",  "", "Emphasis at the filter frequency; at the top it sings by itself.") \
X(fkey,     0,    "FILTER FOLLOWS","FILTER",Lin,    0, 100, 30,         "%",  "", "How much the filter frequency follows the key.") \
X(fsep,     0,    "NOTCH DISTANCE","FILTER",Lin,    2, 48, 14,          "st", "", "Distance between the two notches of NOTCH PAIR.") \
X(heat,     1,    "HEAT",          "FILTER",Lin,    0, 100, 10,         "%",  "", "Drive: from a little density to hard saturation.") \
X(hpos,     0,    "HEAT PLACE",    "FILTER",Choice, 0, 1, 1,            "",   "BEFORE FILTER|AFTER FILTER", "Whether the drive comes before or after the filter.") \
X(cling,   1, "CLING",         "PLACE", Lin,    0, 100, 0,          "%",  "", "A moving double of the event itself: low it widens, high it hollows and turns.") \
/* ---- what colour does */ \
X(cshape,   0,  "COLOUR > SHAPE",  "COLOUR",Lin, -100, 100, 40,       "%",  "", "COLOUR moves both SHAPE controls by this much.") \
X(cspread,  0, "COLOUR > SPREAD", "COLOUR",Lin, -100, 100, 0,        "%",  "", "COLOUR moves both SPREAD controls by this much.") \
X(cbetw,    0,   "COLOUR > BETWEEN","COLOUR",Lin, -100, 100, 30,       "%",  "", "COLOUR moves the modulation between the sources by this much.") \
X(cfold,    0,   "COLOUR > FOLD",   "COLOUR",Lin, -100, 100, 0,        "%",  "", "COLOUR moves FOLD by this much.") \
X(cgrain,   0,  "COLOUR > GRAIN",  "COLOUR",Lin, -100, 100, 0,        "%",  "", "COLOUR moves the density and the colour of the grain, by up to four octaves.") \
X(cbody,    0,   "COLOUR > BODY",   "COLOUR",Lin, -48, 48, 0,          "st", "", "COLOUR moves the pitch of the BODY by this much.") \
/* ---- inner life */ \
X(life,     1,    "INNER LIFE",    "LIFE",  Lin,    0, 100, 35,         "%",  "", "Small related movements of partials, ratios and resonances; 0 is exactly still.") \
X(lrate,    0,   "LIFE RATE",     "LIFE",  Log,    0.05f, 20, 1.5f,    "Hz", "", "Speed of the inner movements; short events get faster ones by themselves.") \
/* ---- throw */ \
X(techo,    0,   "THROW ECHO",    "THROW", Lin,    0, 100, 20,         "%",  "", "How much of this event goes into the ECHO.") \
X(tspace,   0,  "THROW SPACE",   "THROW", Lin,    0, 100, 25,         "%",  "", "How much of this event goes into the SPACE.") \
X(twhen,    0,   "THROW WHEN",    "THROW", Choice, 0, 2, 0,            "",   "ALL|START|END", "Which part of the event is thrown.") \
X(rift,    1, "RIFT",          "THROW", Lin,    0, 100, 0,          "%",  "", "The first moment of the event comes back as a swell that peaks exactly on the next line and is gone.") \
/* ---- echo */ \
X(etime,    0,   "ECHO TIME",     "ECHO",  Choice, 0, 8, 4,            "",   "1/32|1/16|1/8T|1/8|3/16|1/4T|1/4|3/8|1/2", "Time between two repeats, tied to the song tempo.") \
X(efb,      1,     "ECHO REPEATS",  "ECHO",  Lin,    0, 100, 40,         "%",  "", "How much of each repeat comes back.") \
X(estep,    0,   "ECHO STEP",     "ECHO",  Choice, 0, 5, 0,            "",   "NONE|OCTAVE UP|OCTAVE DOWN|FIFTH UP|FIFTH DOWN|DRIFT", "Pitch change from each repeat to the next.") \
X(elow,     0,    "ECHO LOW CUT",  "ECHO",  Log,    30, 2000, 250,      "Hz", "", "Takes away lows on every repeat.") \
X(ehigh,    0,   "ECHO HIGH CUT", "ECHO",  Log,    800, 16000, 6000,   "Hz", "", "Takes away highs on every repeat.") \
X(ecross,   0,  "ECHO CROSSING", "ECHO",  Lin,    0, 100, 80,         "%",  "", "How much the repeats change side.") \
X(elev,     1,    "ECHO LEVEL",    "ECHO",  Lin,    0, 100, 70,         "%",  "", "How loud the echo is for everything thrown into it.") \
X(espace,   0,  "ECHO TO SPACE", "ECHO",  Lin,    0, 100, 25,         "%",  "", "How much of the echo goes on into the SPACE.") \
/* ---- space */ \
X(ssize,    0,   "SPACE SIZE",    "SPACE", Lin,    0, 100, 55,         "%",  "", "From a small to a vast room.") \
X(sdecay,   1,  "SPACE DECAY",   "SPACE", Log,    0.2f, 20, 2.8f,     "s",  "", "Time until the room has died away.") \
X(stone,    0,   "SPACE TONE",    "SPACE", Lin,    0, 100, 50,         "%",  "", "How long the highs last in the room.") \
X(spre,     0,    "SPACE DELAY",   "SPACE", Lin,    0, 200, 12,         "ms", "", "Time before the room answers.") \
X(sshim,    0,   "SPACE OCTAVE",  "SPACE", Lin,    0, 100, 0,          "%",  "", "Adds the octave above to what goes into the room.") \
X(slev,     1,    "SPACE LEVEL",   "SPACE", Lin,    0, 100, 70,         "%",  "", "How loud the room is for everything thrown into it.") \
/* ---- make room, out */ \
X(lowcut,   1,  "LOW CUT",       "ROOM",  Log,    20, 600, 150,       "Hz", "", "Removes everything below, dry and tails, so that kick and bass have their place.") \
X(ddry,     0,    "DUCK DRY",      "ROOM",  Lin,    0, 100, 0,          "%",  "", "How far the dry sound steps back on each beat while the song plays.") \
X(dtail,    1,   "DUCK TAILS",    "ROOM",  Lin,    0, 100, 0,          "%",  "", "How far echo and room step back on each beat while the song plays.") \
X(dlen,     0,    "DUCK LENGTH",   "ROOM",  Lin,    5, 100, 60,         "%",  "", "How much of the beat it takes to come back.") \
X(trim,     0,    "SOUND LEVEL",   "OUT",   Lin,    -24, 24, 0,         "dB", "", "Level that belongs to the sound; set so that all sounds are equally loud.") \
X(volume,   1,  "VOLUME",        "OUT",   Lin,    -60, 6, 0,          "dB", "", "Your own level; no sound changes it. Lowest is off.")

enum ParamId {
#define X(id, ...) P_##id,
    PD_PARAMS (X)
#undef X
    NUM_PARAMS
};

struct Spec {
    const char* id; bool stage; const char* name; const char* group;
    Kind kind; float lo, hi, def;
    const char* unit; const char* choices; const char* hint;
};

inline const Spec* specs()
{
    static const Spec s[] = {
#define X(id, stage, name, group, kind, lo, hi, def, unit, choices, hint) \
        { #id, stage != 0, name, group, Kind::kind, (float) (lo), (float) (hi), (float) (def), unit, choices, hint },
        PD_PARAMS (X)
#undef X
    };
    return s;
}

constexpr int MAX_STAGE = 56;
inline int numStage() { int n = 0; for (int i = 0; i < NUM_PARAMS; ++i) n += specs()[i].stage; return n; }

inline int findParam (const char* id)
{
    for (int i = 0; i < NUM_PARAMS; ++i) if (std::strcmp (specs()[i].id, id) == 0) return i;
    return -1;
}

inline float clampParam (int i, float v)
{
    const Spec& s = specs()[i];
    if (! (v == v)) v = s.def;
    v = std::min (s.hi, std::max (s.lo, v));
    if (s.kind == Kind::Int || s.kind == Kind::Choice) v = std::floor (v + 0.5f);
    return v;
}
inline float toNorm (int i, float v)
{
    const Spec& s = specs()[i];
    v = clampParam (i, v);
    if (s.kind == Kind::Log) return std::log (v / s.lo) / std::log (s.hi / s.lo);
    if (s.kind == Kind::Square) { const float u = std::sqrt (std::fabs (v) / s.hi); return s.lo < 0 ? 0.5f + (v < 0 ? -0.5f : 0.5f) * u : u; }
    return (v - s.lo) / (s.hi - s.lo);
}
inline float fromNorm (int i, float n)
{
    const Spec& s = specs()[i];
    n = std::min (1.0f, std::max (0.0f, n));
    if (s.kind == Kind::Log) return clampParam (i, s.lo * std::pow (s.hi / s.lo, n));
    if (s.kind == Kind::Square) {
        //  a value of two decimals, as the sounds have, comes back from its place to the very bit that the even law gave before
        //  270101.2: some sounds (NEAR MISS) are so finely balanced that a millionth of a semitone makes another strike of them
        const float u = s.lo < 0 ? 2 * n - 1 : n, v = s.hi * u * std::fabs (u), h = std::floor (v * 100 + 0.5f) / 100;
        return clampParam (i, std::fabs (v - h) < 3e-5f ? s.lo + (h - s.lo) / (s.hi - s.lo) * (s.hi - s.lo) : v);
    }
    return clampParam (i, s.lo + n * (s.hi - s.lo));
}
//  a MIDI controller has 128 places, and the one in the middle, 64, is the middle of a control with two sides: nothing, or as it is
inline float fromCc (int i, int v)
{
    const Spec& s = specs()[i]; float mid = -1;
    if (s.kind == Kind::Lin || s.kind == Kind::Square) {
        if (s.lo == -s.hi || (s.lo == 0 && s.hi == 2 * s.def)) mid = 0.5f;
        else if (s.lo < 0 && s.def == 0 && std::strcmp (s.id, "volume") != 0) mid = toNorm (i, 0);
    }
    if (mid < 0) return (float) v / 127.f;
    return v <= 64 ? mid * (float) v / 64.f : mid + (1 - mid) * (float) (v - 64) / 63.f;
}
inline std::string choiceName (int i, int idx)
{
    std::string c = specs()[i].choices; size_t a = 0;
    while (idx-- > 0) { a = c.find ('|', a); if (a == std::string::npos) return "?"; ++a; }
    return c.substr (a, c.find ('|', a) - a);
}
inline std::string formatParam (int i, float v)
{
    const Spec& s = specs()[i]; char b[48];
    if (s.kind == Kind::Choice) return choiceName (i, (int) v);
    if (s.kind == Kind::Int) { std::snprintf (b, sizeof b, "%d", (int) v); return b; }
    const std::string u = s.unit;
    if (i == P_volume && v <= s.lo) return "OFF";
    if (u == "s")       { if (v < 1.0f) std::snprintf (b, sizeof b, v < 0.01f ? "%.1f ms" : "%.0f ms", v * 1000.0f); else std::snprintf (b, sizeof b, "%.2f s", v); }
    else if (u == "Hz") { if (v >= 1000.0f) std::snprintf (b, sizeof b, "%.2f kHz", v * 0.001f); else std::snprintf (b, sizeof b, v < 100.0f ? "%.1f Hz" : "%.0f Hz", v); }
    else if (u == "x") std::snprintf (b, sizeof b, v < 9.95f ? "x%.1f" : "x%.0f", v);
    else if (u == "%" || u == "ms") std::snprintf (b, sizeof b, "%.0f %s", v, s.unit);
    else                std::snprintf (b, sizeof b, "%.1f %s", v, s.unit);
    return b;
}

/*  A number as it is written, the same rule on the panel and in the host's own list: the unit that is written counts;
    without one it is the unit the control shows just now (at value `now`). False: that is not a value for it.       */
inline bool readParam (int i, const char* text, float now, float& out)
{
    const Spec& s = specs()[i]; std::string t;
    for (const char* q = text; *q; ++q) { const char c = *q; if (c != ' ' && c != '\t') t += c == ',' ? '.' : (char) std::tolower ((unsigned char) c); }
    if (i == P_volume && (t == "off" || t.compare (0, 4, "-inf") == 0)) { out = s.lo; return true; }
    size_t a = ! t.empty() && t[0] == 'x' ? 1 : 0, b = a; bool digit = false;
    if (b < t.size() && (t[b] == '-' || t[b] == '+')) ++b;
    for (; b < t.size() && (t[b] == '.' || (t[b] >= '0' && t[b] <= '9')); ++b) digit = digit || t[b] != '.';
    if (! digit) return false;
    double v = std::strtod (t.substr (a, b - a).c_str(), nullptr); const std::string w = t.substr (b), u = s.unit;
    if (u == "s")  { const std::string g = w.empty() ? (now < 1.f ? "ms" : "s") : w; if (g[0] == 'm') v *= 0.001; }
    if (u == "Hz") { if (w.empty() ? now >= 1000.f : w[0] == 'k') v *= 1000; }
    if (u == "ms" && w == "s") v *= 1000;
    out = clampParam (i, (float) v); return true;
}

} // namespace pd
