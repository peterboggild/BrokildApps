/*  SYRE - the factory sounds and lane sets.  Few on purpose (Peter: "hold back on making a lot of presets for syre").
    Two per group.  Levelled on the standard riff (DemoRiff.h) by `sylevel`, which writes SoundTrims.inc; sytest's
    section "sounds" holds them to it.

    What they keep to, after the first clips were judged ("too much like birds chirping"): RESONANCE moderate wherever a
    lane changes the filter, no octave lane that goes up twice, AFTERIMAGE and WILD used sparingly.
    PLACE gives the direction and DISTANCE the radius, each with its own length: that pair is used wherever notes move. */
#include "Sounds.h"
#include <cstring>

namespace sy {

#define LN "syre-lanes 1\n"
//  eight directions round the head, starting in front and going right
#define CIRCLE8 "PLACE 8 14 | 0 0.7 1 0.7 0 -0.7 -1 -0.7 | 1 0.7 0 -0.7 -1 -0.7 0 0.7 |\n"

static const float TRIMS[] = {
#include "SoundTrims.inc"
};

static const FactorySound SOUNDS[] = {
  // ------------------------------------------------------------------ PLAIN
  { "FIRST PRESSING", "PLAIN", "The plain instrument: the saw, a medium squelch, nothing else switched on.",
    { { "wave", 0.f }, { "cutoff", 0.38f }, { "reso", 0.68f }, { "envmod", 0.55f }, { "decay", 417.9f }, { "accent", 0.7f } },
    LN, 0 },
  { "HOLLOW CROWN", "PLAIN", "The square, darker and rounder, with a longer sweep. Still nothing but the seven knobs.",
    { { "wave", 1.f }, { "cutoff", 0.27f }, { "reso", 0.6f }, { "envmod", 0.62f }, { "decay", 632.5f }, { "accent", 0.6f }, { "soft", 0.4f } },
    LN, 0 },
  { "COPPER WIRE", "PLAIN", "Tight and plucked: the saw, a quick sweep, every note cut to a quarter of a sixteenth.",
    { { "wave", 0.f }, { "cutoff", 0.5f }, { "reso", 0.45f }, { "envmod", 0.35f }, { "decay", 224.4f }, { "accent", 0.5f }, { "notelen", 1.f }, { "soft", 0.15f } },
    LN, 0 },
  { "SOFT SOLDER", "PLAIN", "Mellow and gliding: the square, nearly closed, soft starts and slow slides.",
    { { "wave", 0.9f }, { "cutoff", 0.2f }, { "reso", 0.3f }, { "envmod", 0.3f }, { "decay", 1002.f }, { "accent", 0.35f }, { "soft", 0.8f }, { "slidet", 150.f } },
    LN, 0 },
  { "SEAL RING", "PLAIN", "The full squelch: high resonance, a deep sweep, accents that bite and build.",
    { { "wave", 0.f }, { "cutoff", 0.26f }, { "reso", 0.86f }, { "envmod", 0.78f }, { "decay", 317.f }, { "accent", 1.f } },
    LN, 0 },
  { "LONG REIGN", "PLAIN", "Long notes that run into each other, slow slides, and sweeps that take a second or two to fall, accents included.",
    { { "wave", 0.5f }, { "cutoff", 0.14f }, { "reso", 0.55f }, { "envmod", 0.85f }, { "decay", 1783.f }, { "accent", 0.6f }, { "accdecay", 1002.f }, { "notelen", 3.f }, { "slidet", 200.f }, { "soft", 0.35f } },
    LN, 0 },
  { "SUB REGENT", "PLAIN", "A rubber bass: the square kept dark over a strong clean sub, little squelch.",
    { { "wave", 1.f }, { "cutoff", 0.1f }, { "reso", 0.2f }, { "envmod", 0.45f }, { "decay", 381.1f }, { "accent", 0.45f }, { "sub", 0.750433f } },
    LN, 0 },
  { "HIGH COURT", "PLAIN", "An octave up: a nasal lead line in short notes.",
    { { "wave", 0.75f }, { "tune", 12.f }, { "cutoff", 0.32f }, { "reso", 0.5f }, { "envmod", 0.4f }, { "decay", 302.7f }, { "accent", 0.5f }, { "notelen", 2.f } },
    LN, 0 },
  { "LOW CHURCH", "PLAIN", "An octave down: slow, round and heavy, with soft starts.",
    { { "wave", 0.65f }, { "tune", -12.f }, { "cutoff", 0.42f }, { "reso", 0.4f }, { "envmod", 0.5f }, { "decay", 563.7f }, { "accent", 0.6f }, { "soft", 0.5f } },
    LN, 0 },
  { "SINGING STEEL", "PLAIN", "BEYOND: the filter sings by itself, low, under each note. Nothing else but the plain instrument.",
    { { "wave", 0.3f }, { "cutoff", 0.12f }, { "reso", 0.7f }, { "envmod", 0.22f }, { "decay", 796.2f }, { "accent", 0.4f }, { "beyond", 0.3f } },
    LN, 0 },
  { "FLAT IRON", "PLAIN", "No sweep at all: a bare, buzzing saw held open, long notes, no accents.",
    { { "wave", 0.f }, { "cutoff", 0.62f }, { "reso", 0.1f }, { "envmod", 0.f }, { "decay", 399.1f }, { "accent", 0.f }, { "accvel", 128.f }, { "notelen", 3.f } },
    LN, 0 },
  // ------------------------------------------------------------------ DIRTY
  { "ETCHED", "DIRTY", "The saw through ION DRIVE, and every third note bitten harder by the DIRT lane.",
    { { "wave", 0.f }, { "cutoff", 0.4f }, { "reso", 0.6f }, { "envmod", 0.5f }, { "decay", 399.1f }, { "accent", 0.75f },
      { "engine", 2.f }, { "drive", 0.7071f }, { "ld_amt", 0.8944f } },
    LN "DIRT 3 15 | 0 0 5 | 0 0 0.866 |\n", 0 },
  { "AQUA REGIA", "DIRTY", "The square, GROWL filter, AFTERBURNER and a sub. The note you lean on gets angrier (GRUDGE).",
    { { "wave", 1.f }, { "cutoff", 0.3f }, { "reso", 0.5f }, { "envmod", 0.5f }, { "decay", 381.1f }, { "accent", 0.9f },
      { "filter", 1.f }, { "engine", 4.f }, { "drive", 0.8062f }, { "sub", 0.4f }, { "grudge", 0.5f } },
    LN, 0 },
  { "VITRIOL", "DIRTY", "Held and thick: a hollow wave pushed hard into IDLE BURN, long notes, hardly any sweep.",
    { { "wave", 0.7f }, { "cutoff", 0.5f }, { "reso", 0.3f }, { "envmod", 0.25f }, { "decay", 200.f }, { "accent", 0.5f }, { "engine", 1.f }, { "drive", 0.9487f }, { "notelen", 3.f }, { "soft", 0.1f } },
    LN, 0 },
  { "PICKLE BATH", "DIRTY", "Slurred: the LADDER filter into PLASMA COIL, soft starts, and every other note slides into the next.",
    { { "wave", 0.5f }, { "cutoff", 0.44f }, { "reso", 0.45f }, { "envmod", 0.3f }, { "decay", 796.2f }, { "accent", 0.4f }, { "filter", 3.f }, { "engine", 3.f }, { "drive", 0.7746f }, { "soft", 0.5f }, { "slidet", 120.f }, { "ls_amt", 1.f } },
    LN "SLIDE 2 12 | 0 1 | |\n", 0 },
  { "RAZOR EDICT", "DIRTY", "Short and cutting: the SCREAM filter into RAZOR WING, hard accents, every note a quarter of a sixteenth.",
    { { "wave", 0.15f }, { "cutoff", 0.36f }, { "reso", 0.35f }, { "envmod", 0.5f }, { "decay", 251.8f }, { "accent", 1.f }, { "filter", 2.f }, { "engine", 5.f }, { "drive", 0.8367f }, { "notelen", 1.f } },
    LN, 0 },
  { "FOLDED CROWN", "DIRTY", "WARP FOLD on long sweeps: the tone folds over itself as the filter opens and closes.",
    { { "wave", 0.5f }, { "cutoff", 0.26f }, { "reso", 0.4f }, { "envmod", 0.7f }, { "decay", 1125.f }, { "accent", 0.5f }, { "accdecay", 632.5f }, { "engine", 6.f }, { "drive", 0.7416f } },
    LN, 0 },
  { "HYPER SALT", "DIRTY", "The GROWL filter into HYPERDRIVE with a sub beneath: bright teeth on a heavy body.",
    { { "wave", 0.f }, { "cutoff", 0.28f }, { "reso", 0.45f }, { "envmod", 0.5f }, { "decay", 399.1f }, { "accent", 0.8f }, { "filter", 1.f }, { "engine", 7.f }, { "drive", 0.7746f }, { "sub", 0.5f } },
    LN, 0 },
  { "BLACK POWDER", "DIRTY", "SUPERNOVA: the square crushed into steps, dark and short, with a sub.",
    { { "wave", 1.f }, { "cutoff", 0.24f }, { "reso", 0.3f }, { "envmod", 0.6f }, { "decay", 282.5f }, { "accent", 0.7f }, { "engine", 8.f }, { "drive", 0.7071f }, { "sub", 0.4f }, { "notelen", 2.f } },
    LN, 0 },
  { "EIGHT ACIDS", "DIRTY", "No drive of its own: the DIRT lane gives each note the next of the eight, soft to destroyed, and round again.",
    { { "wave", 0.2f }, { "cutoff", 0.4f }, { "reso", 0.5f }, { "envmod", 0.5f }, { "decay", 381.1f }, { "accent", 0.6f }, { "ld_amt", 1.f }, { "restart", 3.f } },
    LN "DIRT 8 15 | 1 2 3 4 5 6 7 8 | 0.7746 0.7746 0.7746 0.7746 0.7746 0.7416 0.7071 0.7071 |\n", 0 },
  { "BURNT SEAL", "DIRTY", "ION DRIVE, with the DIRT lane half gone WILD and a GRUDGE: the notes you repeat get dirtier and angrier.",
    { { "wave", 0.35f }, { "cutoff", 0.32f }, { "reso", 0.5f }, { "envmod", 0.55f }, { "decay", 331.9f }, { "accent", 0.85f }, { "accvel", 128.f }, { "engine", 2.f }, { "drive", 0.7071f },
      { "ld_amt", 0.8944f }, { "ld_wild", 0.5f }, { "la_amt", 1.f }, { "grudge", 0.7f } },
    LN "DIRT 5 41 | 0 4 0 0 6 | 0 0.8367 0 0 0.7071 |\n" "ACCENT 3 11 | 1 0 0 | |\n", 0 },
  { "SLOW CORROSION", "DIRTY", "Slurred and smeared: ION DRIVE nearly full on long sweeps, with a slow slide into every fourth note.",
    { { "wave", 0.f }, { "cutoff", 0.18f }, { "reso", 0.55f }, { "envmod", 0.6f }, { "decay", 1416.f }, { "accent", 0.5f }, { "engine", 2.f }, { "drive", 0.9487f }, { "slidet", 220.f }, { "ls_amt", 1.f }, { "soft", 0.5f } },
    LN "SLIDE 4 12 | 0 0 1 0 | |\n", 0 },
  // ------------------------------------------------------------------- DEEP
  { "UNDERCROFT", "DEEP", "Low and round: the LADDER filter nearly closed over a clean sub, soft starts.",
    { { "wave", 0.3f }, { "cutoff", 0.2f }, { "reso", 0.42f }, { "envmod", 0.4f }, { "decay", 632.5f }, { "accent", 0.55f },
      { "filter", 3.f }, { "sub", 0.7f }, { "soft", 0.55f } },
    LN, 0 },
  { "LEAD ROOF", "DEEP", "Short heavy notes: the square with IDLE BURN and a sub, every note cut to half a sixteenth.",
    { { "wave", 1.f }, { "cutoff", 0.18f }, { "reso", 0.5f }, { "envmod", 0.66f }, { "decay", 331.9f }, { "accent", 0.8f },
      { "engine", 1.f }, { "drive", 0.7071f }, { "sub", 0.5f }, { "notelen", 2.f } },
    LN, 0 },
  { "CRYPT", "DEEP", "An octave down through the GROWL filter over a full sub, soft and long.",
    { { "wave", 0.f }, { "tune", -12.f }, { "cutoff", 0.3f }, { "reso", 0.35f }, { "envmod", 0.45f }, { "decay", 796.2f }, { "accent", 0.5f }, { "filter", 1.f }, { "sub", 0.9f }, { "soft", 0.6f } },
    LN, 0 },
  { "KEEL", "DEEP", "A short thud: the square shut almost completely over a sub, notes a quarter of a sixteenth long.",
    { { "wave", 1.f }, { "cutoff", 0.08f }, { "reso", 0.15f }, { "envmod", 0.3f }, { "decay", 200.f }, { "accent", 0.6f }, { "sub", 0.519579f }, { "notelen", 1.f }, { "soft", 0.2f } },
    LN, 0 },
  { "DEEP WELL", "DEEP", "Long deep sweeps of the LADDER filter, with slow slides from the SLIDE lane.",
    { { "wave", 0.4f }, { "cutoff", 0.12f }, { "reso", 0.6f }, { "envmod", 0.75f }, { "decay", 1589.f }, { "accent", 0.55f }, { "accdecay", 796.2f }, { "filter", 3.f }, { "sub", 0.5f }, { "slidet", 260.f }, { "ls_amt", 0.8f } },
    LN "SLIDE 5 12 | 0 1 0 0 1 | |\n", 0 },
  { "ANVIL", "DEEP", "Heavy blows: the square, the SCREAM filter kept low, PLASMA COIL and a sub; accents hit hard and ring a little longer.",
    { { "wave", 1.f }, { "cutoff", 0.14f }, { "reso", 0.3f }, { "envmod", 0.6f }, { "decay", 355.7f }, { "accent", 1.f }, { "accdecay", 399.1f }, { "filter", 2.f }, { "engine", 3.f }, { "drive", 0.6325f }, { "sub", 0.7f },
      { "la_amt", 1.f }, { "accvel", 128.f } },
    LN "ACCENT 4 11 | 1 0 0 0 | |\n", 0 },
  { "FOUNDATION", "DEEP", "Nearly a pure sub: the filter closed over the saw, the clean octave below at full.",
    { { "wave", 0.2f }, { "cutoff", 0.04f }, { "reso", 0.f }, { "envmod", 0.18f }, { "decay", 632.5f }, { "accent", 0.3f }, { "sub", 0.562341f }, { "soft", 0.45f }, { "notelen", 3.f } },
    LN, 0 },
  { "UNDERTOW", "DEEP", "Every third note drops an octave (the OCTAVE lane against the riff), with a sub under all of it.",
    { { "wave", 0.1f }, { "cutoff", 0.3f }, { "reso", 0.45f }, { "envmod", 0.5f }, { "decay", 447.7f }, { "accent", 0.6f }, { "sub", 0.5f }, { "lo_amt", 1.f }, { "restart", 5.f } },
    LN "OCTAVE 3 13 | 0 0 -1 | |\n", 0 },
  { "DUNGEON DUB", "DEEP", "Dub: a dark square with a sub, short notes, answered twice from further off in a room.",
    { { "wave", 0.8f }, { "cutoff", 0.16f }, { "reso", 0.25f }, { "envmod", 0.4f }, { "decay", 399.1f }, { "accent", 0.5f }, { "sub", 0.590482f }, { "notelen", 2.f },
      { "reply", 0.55f }, { "replytime", 2.f }, { "replies", 2.f }, { "room", 0.1176f }, { "lx_amt", 0.5f } },
    LN "DISTANCE 2 17 | 0 0.3 | |\n", 0 },
  { "IRON LUNG", "DEEP", "A low hum under long notes: the filter singing by itself at the bottom (BEYOND), a sub beneath.",
    { { "wave", 0.6f }, { "cutoff", 0.05f }, { "reso", 0.6f }, { "envmod", 0.18f }, { "decay", 1262.f }, { "accent", 0.35f }, { "beyond", 0.25f }, { "sub", 0.4f }, { "soft", 0.6f }, { "notelen", 3.f } },
    LN, 0 },
  { "MOAT", "DEEP", "A fourth lower: the square through GROWL and a little WARP FOLD, over a sub.",
    { { "wave", 1.f }, { "tune", -5.f }, { "cutoff", 0.2f }, { "reso", 0.4f }, { "envmod", 0.45f }, { "decay", 447.7f }, { "accent", 0.65f }, { "filter", 1.f }, { "engine", 6.f }, { "drive", 0.5477f }, { "sub", 0.6f } },
    LN, 0 },
  // -------------------------------------------------------------- WANDERING
  { "PROCESSION", "WANDERING", "The notes walk round the head in eight directions while they come closer and go away in five steps: forty notes before a place repeats. Best on headphones.",
    { { "wave", 0.f }, { "cutoff", 0.36f }, { "reso", 0.58f }, { "envmod", 0.5f }, { "decay", 502.4f }, { "accent", 0.65f },
      { "lp_amt", 1.f }, { "lx_amt", 0.9f }, { "room", 0.f }, { "ls_amt", 0.6f }, { "carry", 0.7f }, { "slidet", 90.f } },
    LN CIRCLE8
       "DISTANCE 5 17 | 0 0.3 0.65 1 0.5 | |\n"
       "SLIDE 7 12 | 0 0 1 0 0 0 1 | |\n", 0 },
  { "SEVEN AGAINST FIVE", "WANDERING", "Accents every seven notes, a filter change every five, a drive every three, and every fourth note far away: the riff never comes round the same.",
    { { "wave", 0.25f }, { "cutoff", 0.36f }, { "reso", 0.5f }, { "envmod", 0.5f }, { "decay", 399.1f }, { "accent", 0.7f }, { "accvel", 128.f },
      { "la_amt", 1.f }, { "lf_amt", 0.6f }, { "ld_amt", 0.7071f }, { "lo_amt", 0.5f }, { "lx_amt", 0.7f }, { "restart", 6.f } },
    LN "ACCENT 7 11 | 1 0 0 1 0 1 0 | |\n"
       "FILTER 5 16 | 0 2 0 4 0 | 0 0.25 0 -0.3 0.15 | 0 0 0 0.2 0\n"
       "DIRT 3 15 | 0 0 2 | 0 0 0.7746 |\n"
       "OCTAVE 5 13 | 0 0 -1 0 0 | |\n"
       "DISTANCE 4 17 | 0.1 0.1 0.1 0.9 | |\n", 0 },
  { "CAROUSEL", "WANDERING", "All the way round in twelve steps, behind included, at one distance; slides carry the place along. Best on headphones.",
    { { "wave", 0.f }, { "cutoff", 0.4f }, { "reso", 0.5f }, { "envmod", 0.45f }, { "decay", 399.1f }, { "accent", 0.6f }, { "lp_amt", 0.8f }, { "room", 0.1f }, { "ls_amt", 0.7f }, { "carry", 1.f }, { "slidet", 100.f } },
    LN "PLACE 12 14 | 0 0.5 0.87 1 0.87 0.5 0 -0.5 -0.87 -1 -0.87 -0.5 | 1 0.87 0.5 0 -0.5 -0.87 -1 -0.87 -0.5 0 0.5 0.87 |\n" "SLIDE 5 12 | 0 0 0 1 1 | |\n", 0 },
  { "DEPARTURE", "WANDERING", "Straight ahead, walking away: sixteen steps from close, dry and clear to far, muffled and in the room, then back at once.",
    { { "wave", 0.f }, { "cutoff", 0.44f }, { "reso", 0.65f }, { "envmod", 0.45f }, { "decay", 282.5f }, { "accent", 0.7f }, { "accvel", 128.f }, { "la_amt", 1.f }, { "lx_amt", 1.f }, { "room", 0.f } },
    LN "DISTANCE 16 17 | 0 0.07 0.13 0.2 0.27 0.33 0.4 0.47 0.53 0.6 0.67 0.73 0.8 0.87 0.93 1 | |\n" "ACCENT 4 11 | 1 0 0 0 | |\n", 0 },
  { "ORBIT AND TIDE", "WANDERING", "Seven directions round the head against nine distances, in and out: sixty-three notes before a place comes again. Dark, with a sub.",
    { { "wave", 1.f }, { "cutoff", 0.22f }, { "reso", 0.45f }, { "envmod", 0.55f }, { "decay", 632.5f }, { "accent", 0.6f }, { "filter", 3.f }, { "sub", 0.3f }, { "lp_amt", 1.f }, { "lx_amt", 1.f }, { "room", 0.f }, { "restart", 0.f } },
    LN "PLACE 7 14 | 0 0.78 0.97 0.43 -0.43 -0.97 -0.78 | 1 0.62 -0.22 -0.9 -0.9 -0.22 0.62 |\n" "DISTANCE 9 17 | 0 0.25 0.5 0.75 1 0.75 0.5 0.25 0.1 | |\n", 0 },
  { "BEHIND THE THRONE", "WANDERING", "Two short notes in front, left and right, and every third one from behind, darker and further off; a little IDLE BURN.",
    { { "wave", 0.8f }, { "cutoff", 0.32f }, { "reso", 0.45f }, { "envmod", 0.5f }, { "decay", 317.f }, { "accent", 0.7f }, { "notelen", 2.f }, { "engine", 1.f }, { "drive", 0.6708f }, { "lp_amt", 0.9f }, { "lx_amt", 0.8f }, { "room", 0.f } },
    LN "PLACE 3 14 | -0.7 0.7 0 | 0.7 0.7 -1 |\n" "DISTANCE 3 17 | 0.2 0.2 0.55 | |\n", 0 },
  { "SENTRIES", "WANDERING", "Hard left, hard right, in short notes, while three distances pass underneath: near, middle, far.",
    { { "wave", 0.f }, { "cutoff", 0.46f }, { "reso", 0.4f }, { "envmod", 0.4f }, { "decay", 251.8f }, { "accent", 0.7f }, { "notelen", 1.f }, { "lp_amt", 1.f }, { "lx_amt", 0.9f }, { "room", 0.f } },
    LN "PLACE 2 14 | -1 1 | 0.3 0.3 |\n" "DISTANCE 3 17 | 0.25 0.5 0.8 | |\n", 0 },
  { "FIVE DOORS", "WANDERING", "Five directions spread round the head against the four filters in turn: twenty notes before a door sounds the same.",
    { { "wave", 0.4f }, { "cutoff", 0.34f }, { "reso", 0.45f }, { "envmod", 0.5f }, { "decay", 447.7f }, { "accent", 0.45f }, { "lp_amt", 0.75f }, { "lf_amt", 0.6f }, { "room", 0.1f }, { "restart", 5.f } },
    LN "PLACE 5 14 | 0 0.68 -1 0.79 -0.17 | 1 -0.74 0.09 0.61 -0.98 |\n" "FILTER 4 16 | 1 2 3 4 | 0 0.2 -0.2 0.15 | 0 0 0 0\n", 0 },
  { "PILGRIM", "WANDERING", "A wandering line: octaves, slow slides that carry everything along, and a distance that walks at random, eleven steps long.",
    { { "wave", 0.15f }, { "cutoff", 0.32f }, { "reso", 0.5f }, { "envmod", 0.5f }, { "decay", 709.6f }, { "accent", 0.5f }, { "lo_amt", 0.7f }, { "ls_amt", 0.8f }, { "slidet", 130.f }, { "carry", 1.f },
      { "lx_amt", 0.9f }, { "lp_amt", 0.5f }, { "room", 0.f }, { "restart", 0.f } },
    LN "OCTAVE 7 13 | 0 0 -1 0 1 0 -1 | |\n" "SLIDE 3 12 | 0 1 0 | |\n" "DISTANCE 11 17 | 0.3 0.45 0.2 0.1 0.35 0.6 0.8 0.55 0.7 0.4 0.15 | |\n" "PLACE 4 14 | -0.5 0.3 0.6 -0.2 | 0.8 0.9 0.7 1 |\n", 0 },
  { "LANTERNS", "WANDERING", "A half circle in front, left to right in seven steps, with accents every five notes and a drive every three.",
    { { "wave", 0.45f }, { "cutoff", 0.36f }, { "reso", 0.5f }, { "envmod", 0.5f }, { "decay", 355.7f }, { "accent", 0.75f }, { "accvel", 128.f }, { "lp_amt", 0.85f }, { "la_amt", 1.f }, { "ld_amt", 0.8367f }, { "room", 0.075f }, { "restart", 6.f } },
    LN "PLACE 7 14 | -1 -0.87 -0.5 0 0.5 0.87 1 | 0 0.5 0.87 1 0.87 0.5 0 |\n" "ACCENT 5 11 | 1 0 0 1 0 | |\n" "DIRT 3 15 | 0 0 1 | 0 0 0.8367 |\n", 0 },
  // -------------------------------------------------------------- ANSWERING
  { "COURT ECHO", "ANSWERING", "A second voice answers each note twice, three sixteenths later, softer and further away, in the gaps only. The played notes stay close and dry.",
    { { "wave", 0.f }, { "cutoff", 0.36f }, { "reso", 0.56f }, { "envmod", 0.5f }, { "decay", 447.7f }, { "accent", 0.65f },
      { "reply", 0.7f }, { "replytime", 2.f }, { "replies", 2.f }, { "replygap", 0.f }, { "room", 0.02439f }, { "lp_amt", 0.6f }, { "lx_amt", 0.6f }, { "notelen", 2.f } },
    LN "PLACE 4 14 | -0.7 0.7 0 0 | 0.7 0.7 1 1 |\n"
       "DISTANCE 3 17 | 0.1 0.35 0.2 | |\n", 0 },
  { "HERALD", "ANSWERING", "The square, called from the left and the right in turn and answered a quarter later whether there is room or not, with a short AFTERIMAGE under each new note.",
    { { "wave", 0.85f }, { "cutoff", 0.3f }, { "reso", 0.5f }, { "envmod", 0.55f }, { "decay", 563.7f }, { "accent", 0.6f },
      { "reply", 0.55f }, { "replytime", 3.f }, { "replies", 1.f }, { "replygap", 1.f }, { "after", 0.25f }, { "room", 0.f }, { "lp_amt", 0.7f }, { "lx_amt", 0.5f } },
    LN "PLACE 2 14 | -0.7 0.7 | 0.7 0.7 |\n"
       "DISTANCE 6 17 | 0.2 0.2 0.5 0.2 0.2 0.8 | |\n", 0 },
  { "ECHO CHAMBER", "ANSWERING", "Short stabs, each answered three times an eighth apart from further and further into a room.",
    { { "wave", 0.f }, { "cutoff", 0.42f }, { "reso", 0.5f }, { "envmod", 0.45f }, { "decay", 263.7f }, { "accent", 0.6f }, { "notelen", 1.f }, { "reply", 0.8f }, { "replytime", 1.f }, { "replies", 3.f }, { "room", 0.1761f }, { "lx_amt", 0.4f } },
    LN "DISTANCE 1 17 | 0.15 | |\n", 0 },
  { "SECOND OPINION", "ANSWERING", "Every note said twice, a sixteenth apart, whether there is room or not: a tight double.",
    { { "wave", 0.2f }, { "cutoff", 0.38f }, { "reso", 0.55f }, { "envmod", 0.5f }, { "decay", 282.5f }, { "accent", 0.7f }, { "notelen", 2.f }, { "reply", 0.9f }, { "replytime", 0.f }, { "replies", 1.f }, { "replygap", 1.f } },
    LN, 0 },
  { "CALL TO ARMS", "ANSWERING", "Answered half a bar later, and the OCTAVE lane often puts the answer an octave below the call.",
    { { "wave", 0.9f }, { "cutoff", 0.3f }, { "reso", 0.5f }, { "envmod", 0.55f }, { "decay", 399.1f }, { "accent", 0.7f }, { "reply", 0.75f }, { "replytime", 4.f }, { "replies", 1.f }, { "replygap", 1.f }, { "lo_amt", 1.f }, { "restart", 0.f } },
    LN "OCTAVE 2 13 | 0 -1 | |\n", 0 },
  { "WHISPERING GALLERY", "ANSWERING", "Dark and soft, far off in a large room, each note answered four times from behind and around.",
    { { "wave", 1.f }, { "cutoff", 0.22f }, { "reso", 0.35f }, { "envmod", 0.4f }, { "decay", 632.5f }, { "accent", 0.4f }, { "soft", 0.7f }, { "reply", 0.6f }, { "replytime", 2.f }, { "replies", 4.f }, { "room", 0.1447f },
      { "lp_amt", 0.8f }, { "lx_amt", 0.8f } },
    LN "PLACE 5 14 | 0.6 -0.8 0 0.9 -0.5 | -0.6 0.2 -1 -0.3 0.8 |\n" "DISTANCE 4 17 | 0.5 0.7 0.9 0.6 | |\n", 0 },
  { "THE JURY", "ANSWERING", "Two answers a quarter apart, in the gaps, and each answer gets another drive than the call (the DIRT lane, five long).",
    { { "wave", 0.f }, { "cutoff", 0.36f }, { "reso", 0.5f }, { "envmod", 0.5f }, { "decay", 355.7f }, { "accent", 0.65f }, { "notelen", 2.f }, { "reply", 0.75f }, { "replytime", 3.f }, { "replies", 2.f }, { "ld_amt", 0.9487f }, { "room", 0.1f } },
    LN "DIRT 5 15 | 0 2 4 0 6 | 0 0.7746 0.7746 0 0.7071 |\n", 0 },
  { "CANON", "ANSWERING", "The whole line again a bar later, under the played one, through another filter now and then.",
    { { "wave", 0.5f }, { "cutoff", 0.34f }, { "reso", 0.45f }, { "envmod", 0.5f }, { "decay", 502.4f }, { "accent", 0.6f }, { "reply", 0.8f }, { "replytime", 5.f }, { "replies", 1.f }, { "replygap", 1.f }, { "lf_amt", 0.6f }, { "lp_amt", 0.5f } },
    LN "FILTER 3 16 | 0 4 2 | 0 -0.2 0.15 | 0 0 0\n" "PLACE 2 14 | -0.5 0.5 | 0.8 0.8 |\n", 0 },
  { "ROLL CALL", "ANSWERING", "Short notes through GROWL and IDLE BURN, an accent every third, each answered twice an eighth apart in the gaps.",
    { { "wave", 0.7f }, { "cutoff", 0.3f }, { "reso", 0.4f }, { "envmod", 0.55f }, { "decay", 251.8f }, { "accent", 0.9f }, { "accvel", 128.f }, { "notelen", 1.f }, { "filter", 1.f }, { "engine", 1.f }, { "drive", 0.7746f },
      { "la_amt", 1.f }, { "reply", 0.7f }, { "replytime", 1.f }, { "replies", 2.f } },
    LN "ACCENT 3 11 | 1 0 0 | |\n", 0 },
  // ---------------------------------------------------------- FALLING APART
  { "TARNISH", "FALLING APART", "The battery half gone: accents and octaves are misremembered now and then, the same way each time round.",
    { { "wave", 0.f }, { "cutoff", 0.36f }, { "reso", 0.58f }, { "envmod", 0.52f }, { "decay", 417.9f }, { "accent", 0.7f }, { "accvel", 128.f },
      { "la_amt", 1.f }, { "lo_amt", 0.5f }, { "drain", 0.45f }, { "grudge", 0.4f }, { "engine", 2.f }, { "drive", 0.5916f } },
    LN "OCTAVE 5 13 | 0 0 0 0 -1 | |\n", 0 },
  { "LAST CHARGE", "FALLING APART", "Nearly empty: steps are swapped and lost, drives and filters come as they please, and the notes drift off into the room. Still the same every time.",
    { { "wave", 0.6f }, { "cutoff", 0.32f }, { "reso", 0.48f }, { "envmod", 0.5f }, { "decay", 399.1f }, { "accent", 0.75f }, { "accvel", 128.f },
      { "la_amt", 0.9f }, { "lf_amt", 0.5f }, { "ld_amt", 0.7746f }, { "ld_wild", 0.25f }, { "lx_amt", 0.8f }, { "lp_amt", 0.6f }, { "drain", 0.8f }, { "sub", 0.3f } },
    LN "FILTER 3 16 | 0 2 4 | 0 0.2 -0.25 | 0 0 0\n"
       "DIRT 4 15 | 0 5 0 3 | 0 0.7746 0 0.7071 |\n"
       "PLACE 3 14 | -0.5 0.5 0 | 0.8 0.8 1 |\n"
       "DISTANCE 7 17 | 0 0.15 0.3 0.45 0.6 0.8 1 | |\n", 0 },
  { "LOW BATTERY", "FALLING APART", "Only just going: a clean saw whose accents and octaves are misremembered once in a while.",
    { { "wave", 0.f }, { "cutoff", 0.4f }, { "reso", 0.55f }, { "envmod", 0.5f }, { "decay", 355.7f }, { "accent", 0.7f }, { "accvel", 128.f }, { "la_amt", 1.f }, { "lo_amt", 0.4f }, { "drain", 0.25f } },
    LN "ACCENT 4 11 | 1 0 0 0 | |\n" "OCTAVE 6 13 | 0 0 0 -1 0 0 | |\n", 0 },
  { "BROWNOUT", "FALLING APART", "The LADDER filter over a sub, the battery more than half gone, and a DIRT lane that chaos has got into.",
    { { "wave", 0.8f }, { "cutoff", 0.24f }, { "reso", 0.45f }, { "envmod", 0.55f }, { "decay", 502.4f }, { "accent", 0.6f }, { "filter", 3.f }, { "sub", 0.5f }, { "drain", 0.6f }, { "ld_amt", 0.8367f }, { "ld_wild", 0.4f }, { "la_amt", 0.8f } },
    LN "DIRT 6 61 | 0 1 0 0 3 0 | 0 0.7746 0 0 0.7071 0 |\n" "ACCENT 5 11 | 0 1 0 0 1 | |\n", 0 },
  { "FLAT CELL", "FALLING APART", "Empty: accents, octaves, lane steps and now the filter itself are misremembered. The same wreck every time.",
    { { "wave", 0.3f }, { "cutoff", 0.3f }, { "reso", 0.35f }, { "envmod", 0.5f }, { "decay", 399.1f }, { "accent", 0.6f }, { "accvel", 128.f }, { "drain", 1.f }, { "la_amt", 1.f }, { "lf_amt", 0.5f }, { "lo_amt", 0.5f } },
    LN "FILTER 4 16 | 0 1 0 3 | 0 0.2 -0.2 0 | 0 0 0 0\n" "ACCENT 3 11 | 0 1 0 | |\n" "OCTAVE 4 13 | 0 0 -1 0 | |\n", 0 },
  { "MISRULE", "FALLING APART", "A full battery, but every lane half WILD: accents, octaves, places, drives and filters as the seeds will have it.",
    { { "wave", 0.5f }, { "cutoff", 0.32f }, { "reso", 0.42f }, { "envmod", 0.5f }, { "decay", 399.1f }, { "accent", 0.7f }, { "accvel", 128.f },
      { "la_amt", 1.f }, { "la_wild", 0.5f }, { "lo_amt", 0.5f }, { "lo_wild", 0.5f }, { "lp_amt", 0.7f }, { "lp_wild", 0.5f }, { "ld_amt", 0.7746f }, { "ld_wild", 0.5f }, { "lf_amt", 0.4f }, { "lf_wild", 0.5f }, { "lx_amt", 0.6f }, { "lx_wild", 0.5f }, { "room", 0.f } },
    LN "ACCENT 8 71 | 1 0 0 1 0 0 1 0 | |\n" "OCTAVE 5 72 | 0 0 -1 0 0 | |\n" "PLACE 6 73 | -0.6 0.6 0 -0.3 0.3 0 | 0.6 0.6 1 0.9 0.9 0.5 |\n" "DIRT 4 74 | 0 2 0 0 | 0 0.7071 0 0 |\n" "FILTER 3 75 | 0 0 4 | 0 0 -0.2 | 0 0 0\n" "DISTANCE 5 76 | 0.1 0.2 0.4 0.2 0.6 | |\n", 0 },
  { "GRUDGE MATCH", "FALLING APART", "GRUDGE at full on a line of accents: the note that is hit most turns dirty and screams, the others stay clean.",
    { { "wave", 0.1f }, { "cutoff", 0.3f }, { "reso", 0.45f }, { "envmod", 0.5f }, { "decay", 317.f }, { "accent", 0.8f }, { "accvel", 128.f }, { "la_amt", 1.f }, { "grudge", 1.f } },
    LN "ACCENT 2 11 | 1 0 | |\n", 0 },
  { "PALACE REVOLT", "FALLING APART", "Half a battery, answers a quarter later, and places that chaos moves about: nobody is where they should be.",
    { { "wave", 0.7f }, { "cutoff", 0.3f }, { "reso", 0.45f }, { "envmod", 0.5f }, { "decay", 399.1f }, { "accent", 0.65f }, { "notelen", 2.f }, { "drain", 0.5f }, { "reply", 0.6f }, { "replytime", 3.f }, { "replies", 2.f }, { "replygap", 1.f },
      { "lp_amt", 0.9f }, { "lp_wild", 0.6f }, { "lx_amt", 0.7f }, { "lx_wild", 0.4f }, { "room", 0.f } },
    LN "PLACE 4 81 | -0.8 0.8 0 0 | 0.5 0.5 1 -0.8 |\n" "DISTANCE 3 82 | 0.2 0.5 0.8 | |\n", 0 },
  { "RUST NEVER", "FALLING APART", "Long sweeps with the last note's filter still ringing under each new one (AFTERIMAGE), and a battery a third gone.",
    { { "wave", 0.25f }, { "cutoff", 0.26f }, { "reso", 0.5f }, { "envmod", 0.6f }, { "decay", 1002.f }, { "accent", 0.5f }, { "after", 0.4f }, { "drain", 0.35f }, { "la_amt", 0.8f }, { "soft", 0.4f } },
    LN "ACCENT 7 11 | 0 0 1 0 0 0 1 | |\n", 0 },
  { "LAST WORDS", "FALLING APART", "An octave down, short, nearly dead: SUPERNOVA breaks in on every fifth note, and the battery drops most of the marks.",
    { { "wave", 0.9f }, { "tune", -12.f }, { "cutoff", 0.34f }, { "reso", 0.4f }, { "envmod", 0.55f }, { "decay", 282.5f }, { "accent", 0.8f }, { "accvel", 128.f }, { "notelen", 1.f }, { "sub", 0.5f }, { "drain", 0.9f },
      { "ld_amt", 0.9487f }, { "la_amt", 1.f }, { "lo_amt", 0.6f } },
    LN "DIRT 5 15 | 0 0 0 0 8 | 0 0 0 0 0.7746 |\n" "ACCENT 3 11 | 1 0 1 | |\n" "OCTAVE 4 13 | 0 0 0 1 | |\n", 0 },
};

#define OFF6(a,b,c,d,e,f) { "la_amt", a }, { "ls_amt", b }, { "lo_amt", c }, { "lp_amt", d }, { "ld_amt", e }, { "lf_amt", f }

static const FactoryLaneSet LANESETS[] = {
  { "AS IT COMES", "The lanes as a new instance has them, all seven on: 16 accents, 7 slides, 5 octaves, 6 directions, 5 distances, 4 drives, 3 filters.",
    { OFF6 (1.f, 0.7f, 0.5f, 0.8f, 0.7746f, 0.5f), { "lx_amt", 0.7f }, { "restart", 4.f } },
    LN "ACCENT 16 11 | 0 0 1 0 0 1 0 0 0 0 1 0 1 0 0 1 | |\n"
       "SLIDE 7 12 | 0 0 1 0 0 0 1 | |\n"
       "OCTAVE 5 13 | 0 1 0 0 -1 | |\n"
       "PLACE 6 14 | -0.8 0.8 0 -0.9 0.9 0 | 0.5 0.5 1 -0.3 -0.3 -0.9 |\n"
       "DIRT 4 15 | 0 5 0 6 | 0 0.7746 0 0.7071 |\n"
       "FILTER 3 16 | 0 3 4 | 0 0.3 -0.3 | 0 0 0.2\n"
       "DISTANCE 5 17 | 0 0.25 0.5 0.75 1 | |\n" },
  { "THREE AGAINST FOUR", "An accent every third note and a slide into every fourth. Nothing is moved.",
    { OFF6 (1.f, 1.f, 0.f, 0.f, 0.f, 0.f), { "lx_amt", 0.f }, { "restart", 4.f } },
    LN "ACCENT 3 11 | 1 0 0 | |\n" "SLIDE 4 12 | 0 0 1 0 | |\n" },
  { "ROUND THE HEAD", "Eight directions in a circle, front, right, behind, left, against three distances: twenty-four places. Headphones show it best.",
    { OFF6 (0.f, 0.f, 0.f, 1.f, 0.f, 0.f), { "lx_amt", 0.9f }, { "restart", 6.f } },
    LN CIRCLE8 "DISTANCE 3 17 | 0.15 0.5 0.9 | |\n" },
  { "PING PONG", "Left, right, left, right, close; every fifth note from far in front.",
    { OFF6 (0.f, 0.f, 0.f, 0.9f, 0.f, 0.f), { "lx_amt", 0.9f }, { "restart", 4.f } },
    LN "PLACE 5 14 | -1 1 -1 1 0 | 0.3 0.3 0.3 0.3 1 |\n" "DISTANCE 5 17 | 0.2 0.2 0.2 0.2 1 | |\n" },
  { "WALKING AWAY", "Straight ahead: seven steps from close, dry and clear to far, muffled and in the room, then back at once. An accent on the nearest.",
    { OFF6 (1.f, 0.f, 0.f, 0.f, 0.f, 0.f), { "lx_amt", 1.f }, { "restart", 4.f } },
    LN "DISTANCE 7 17 | 0 0.17 0.33 0.5 0.67 0.83 1 | |\n" "ACCENT 7 11 | 1 0 0 0 0 0 0 | |\n" },
  { "CLOSE ON THE BEAT", "The first of every four notes close and dry, the three between them far, from the left, behind and the right in turn.",
    { OFF6 (0.f, 0.f, 0.f, 1.f, 0.f, 0.f), { "lx_amt", 1.f }, { "restart", 3.f } },
    LN "DISTANCE 4 17 | 0 0.8 0.65 0.8 | |\n" "PLACE 3 14 | -0.9 0 0.9 | 0.4 -1 0.4 |\n" },
  { "DRIVES AND FILTERS", "Six of the eight drives in turn with a clean note after each two, against the four filters, each a little differently open.",
    { OFF6 (0.f, 0.f, 0.f, 0.f, 0.8944f, 0.6f), { "lx_amt", 0.f }, { "restart", 6.f } },
    LN "DIRT 9 15 | 1 2 0 3 4 0 5 6 0 | 0.7746 0.7746 0 0.7746 0.7746 0 0.7746 0.7416 0 |\n"
       "FILTER 4 16 | 1 2 3 4 | 0 0.2 -0.2 0.1 | 0 0 0 0\n" },
  { "DRIFT", "All seven lanes with lengths that share little (11, 7, 9, 5, 3, 4, 13) and never restarting: thousands of notes before it all comes round.",
    { OFF6 (0.9f, 0.6f, 0.4f, 0.8f, 0.7071f, 0.4f), { "lx_amt", 0.7f }, { "lp_wild", 0.15f }, { "restart", 0.f } },
    LN "ACCENT 11 21 | 1 0 0 1 0 0 0 1 0 1 0 | |\n"
       "SLIDE 7 22 | 0 0 0 1 0 0 1 | |\n"
       "OCTAVE 9 23 | 0 0 0 -1 0 0 1 0 0 | |\n"
       "PLACE 5 24 | -0.6 0.5 0 0.8 -0.4 | 0.5 0.3 0.9 -0.4 0.6 |\n"
       "DIRT 3 25 | 0 2 0 | 0 0.7071 0 |\n"
       "FILTER 4 26 | 0 0 2 0 | 0 0.15 0.2 -0.2 | 0 0 0 0\n"
       "DISTANCE 13 27 | 0.1 0.2 0.1 0.5 0.3 0.1 0.8 0.6 0.3 0.1 0.4 1 0.2 | |\n" },
};

int numSounds() { return (int) (sizeof SOUNDS / sizeof SOUNDS[0]); }
const FactorySound& factorySound (int i)
{
    static std::vector<FactorySound> trimmed;
    if (trimmed.empty()) { trimmed.assign (SOUNDS, SOUNDS + numSounds()); for (int k = 0; k < numSounds(); ++k) trimmed[(size_t) k].trimDb = k < (int) (sizeof TRIMS / sizeof TRIMS[0]) ? TRIMS[k] : 0.f; }
    return trimmed[(size_t) (i < 0 ? 0 : (i >= numSounds() ? numSounds() - 1 : i))];
}
int numLaneSets() { return (int) (sizeof LANESETS / sizeof LANESETS[0]); }
const FactoryLaneSet& factoryLaneSet (int i) { return LANESETS[i < 0 ? 0 : (i >= numLaneSets() ? numLaneSets() - 1 : i)]; }
bool isLaneParam (const char* id)
{
    if (std::strcmp (id, "restart") == 0) return true;
    return id[0] == 'l' && id[1] != 0 && id[2] == '_' && (std::strcmp (id + 3, "amt") == 0 || std::strcmp (id + 3, "wild") == 0);
}

} // namespace sy
