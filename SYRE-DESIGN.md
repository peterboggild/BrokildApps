# SYRE - design note

Started 2026-12-31 for Peter. **A design, nothing built.** Third in line, after Angst and Pocket Dimension.
"Danish for acid, and vaguely reminding of Sire." VST3 + Standalone, instrument, MIDI in. PRODUCT_NAME "Syre", code `Syre`
(free in the fleet), namespace `sy`. Source `vst3-apps/syre/plugin/`, build `b\_build\Syre\{bench,plugin}`. BWFX rack + macros.
No "303" and no other maker's name or look in the product, its panel or its texts.

## Status (newest first; the engine built by Claude in the main session, plug-in and panel by an agent)
- **2027-01-01, build 270101.1: the faults and ranges of the check of every control (branch syre-2; not installed, not pushed, NOT heard).**
  An independent check of 261231.3 found 20 faults and proposed 9 ranges. Built: RESTART works in a loop and after a new start; typed
  values are read in their units; DECAY and ACCENT DECAY are 60 to 2000 ms; DIRT is squared and clean at 0 %; RESONANCE no longer jumps
  up near 0; ROOM works from its first step; FILTER lane AMOUNT is no switch; GRUDGE works from its first steps; TUNE moves in semitones;
  thrown controls glide in 5 ms; the pedal, REPLY NOW, CLEAN and the tail are right. The 62 sounds and 8 lane sets were converted and
  sound as before (at most 64 dB under the sound, measured against the old engine kept in `test/legacy3`). Older projects are not
  converted (there were none). Every reproduction is a permanent check that is wrong on the old engine and right on this one.
  Details: `vst3-apps/syre/HANDOVER.md`, section "270101.1".
- **2026-12-31, build 261231.3 for release: MIDI learn checked for every control, and a stranger's PC.** No new feature, no changed
  look or sound. All 46 controls learn by right-click (panel: 670 checks), follow a controller over their whole range with engine and
  panel (wrapper), and are reached by controllers sent as MIDI through a real VST3 host on channels 1 and 16. The map survives every
  change of sound, undo, the window, the project. A controller that cannot be learnt (pedal, bank, parameter numbers, channel mode) is
  named on the panel while the learn goes on waiting; the mod wheel, unused by Syre, can be learnt (shared MidiLearn.h, additive).
  Projects and sounds of 261231.1 and .2 open the same to the sample; first start with empty folders, no WebView2, smallest window,
  three windows at once, memory flat over 3000 and 1000 changes of sound. Plates for the page in `plugin/docs/shots/release`.
- **2026-12-31, fifty more factory sounds (build 261231.2; not installed, not pushed, NOT heard).** 62 sounds in the six groups
  (11 11 11 10 9 10), the first twelve unchanged and first. Each new one has its own wave, envelope, drive, filter and lanes; a check in
  `sytest sounds` measures how far apart any two are on the standard riff and names pairs closer than the closest two of the first twelve
  (none; closest new pair FIRST PRESSING / SEAL RING 1.62 dB, average pair 6.4 dB). Levels within 0.01 dB on the standard riff, highest
  sample 0.962, mono sum loses at most 0.1 dB, above 5 kHz at most -25.3 dB of a sound and -15.1 dB of any 50 ms; spectrograms of all
  fifty looked at. 15 sounds place notes near and far, 7 go round or behind, BEYOND in 2. The list shows all 62 at once, a column for
  each group, the description in a strip. Listening set of the fifty on eight riffs: Downloads\Syre demos\fifty (index.json).
  Not content with: levels are equal on the STANDARD riff, on their own riffs the fifty spread from -19.8 to -13.7 dB; names at the
  smallest window are small. Details: `vst3-apps/syre/HANDOVER.md`.
- **2026-12-31, the plug-in and the panel are built (build 261231.1; not installed, not pushed, NOT heard, not tried in a host).**
  How it is built, where everything is and how to run the gates: `vst3-apps/syre/HANDOVER.md`. The panel's parts: `plugin/docs/PANEL-PARTS.md`;
  pictures: `plugin/docs/shots/`. Wrapper: VST3 + Standalone, code `Syre`, 46 parameters of which 30 are offered to the host (36 with the
  rack's five macros and Bypass, of 62 at most); lanes, locks, rack, MIDI map and names are saved state; sounds (parameters AND lanes) and
  lane sets (lanes only) as files in Documents\Brokild patches\Syre; a demo riff the panel can play, never sent to the host.
  12 sounds (two per group) and 8 lane sets, levelled on the standard riff by a trim behind the engine (the plain ones were 9 dB below the
  deep ones; target -17.5 dB for the loudest 200 ms), spectrograms looked at: nothing isolated above 5 kHz. Five sounds and six lane sets
  use DISTANCE against PLACE. Panel: dark copper plate drawn by the page, etched crest, seven lane strips with their own lengths and the
  lane coming round again shown faintly, lane editor, ONE floor plan for PLACE and DISTANCE, marker keys by name. The corrosion follows
  what happens (crest: lanes and extras; keys: GRUDGE; light: BATTERY DRAIN); no animation loop. Gates: sytest 79 (69 + 10 on the sounds),
  syhost 1234 (9 planted faults fail), uiprobe 241 (11 planted faults caught), the live standalone 22, the window opened three times.
  Deviations: a lane's amount is called `... LANE` in the host's list (ACCENT, DIRT, FILTER are also knobs); a lane set also carries each
  lane's AMOUNT and WILD and RESTART; ROOM and LISTENING ON are beside the floor plan only; the level trim is the wrapper's, not a parameter.
- **2026-12-31 16:10, stages 2 and 3 done in the engine** (commit after 6cefa525): six note lanes (ACCENT, SLIDE, OCTAVE, PLACE, DIRT,
  FILTER; own lengths, WILD, RESTART), marker keys 0-7, a drive (eight engines) and a filter (SYRE, GROWL, SCREAM, LADDER) per
  note with cross-fades, placing (HEADPHONES / SPEAKERS, ROOM), CARRY, GRUDGE, REPLY (second voice), BATTERY DRAIN, AFTERIMAGE,
  PLAIN, SUB. Files: Source/Engine.{h,cpp}, Source/Parts.h; bench test/bench.cpp + test/extras.cpp + test/legacy (stage 1 kept
  for the identity check): sytest 67 checks ALL CLEAR (sections filter tuning behaviour clean alias controls cost extras).
  Clips: test/render2.cpp (syrender2) -> Downloads\Syre demos "2-.." and "3-..", on Peter's listening page. NOT heard yet.
  44 parameters, 23 offered to the host. NO factory sounds yet (Peter: hold back on presets): the lanes come with a sensible
  default content. NEXT: the plug-in and the copper panel (JUCE wrapper as Angst's), a dozen sounds, then his verdict.
- **2026-12-31 14:50, stage 1 done**: the plain instrument. `vst3-apps/syre/plugin/Source/Engine.{h,cpp}`, bench `test/bench.cpp`
  (sytest, 39 checks, all clear), renderer `test/render.cpp` (syrender, ten riffs). Build: `cmake -S vst3-apps/syre/plugin/test
  -B C:\Users\peter\b\_build\Syre\bench -G "Visual Studio 18 2026" -A x64`, `cmake --build ... --config Release`; run
  `sytest.exe [filter|tuning|behaviour|clean|alias|controls|cost]` (the sections side by side take 40 s) and
  `syrender.exe "C:/Users/peter/Downloads/Syre demos"`. Run the exes directly (the runsac.sh runner is refused by auto mode).
  Clips are on Peter's listening page (b\_build\listen: make.js, build.js). Peter has NOT heard them yet.
  NEXT: stage 2 (lanes, dirt and filter per note, place), then stage 3 (extras), then the plug-in and the copper panel.
  Few sounds for now (Peter: "hold back on making a lot of presets for syre").

## 1. The one idea: every note has its own fate
The classic acid box gives each note a few marks: accent, slide, octave. Syre goes on from there: each note also has its
own PLACE, DIRT and FILTER. They come from **note lanes**: short rows of steps that move on **each time a note is
played**, not with the clock. There is no sequencer; the notes come from the DAW or from the hands.

Two promises, and they pull against each other on purpose:
- **Everything extra is exactly absent at zero.** With the lanes and the five extras off, Syre is a plain, convincing
  acid bass with seven knobs. A PLAIN button shows that at any time without losing the settings.
- With them on, one riff of eight notes keeps changing without the notes being touched.

It is an emulation, not a circuit simulation (Peter's idea, 2026-12-31): it must behave and sound like the thing, and may
then go where the original could not.

## 2. The plain instrument
Mono, last-note priority. One oscillator; the character is in the filter, the envelopes and how notes follow each other.
| | to get right |
|---|---|
| WAVE | saw, and a square made from it by shaping, so that it is not a perfect square and changes with pitch; blend between |
| FILTER | the four-stage diode ladder whose stages load each other; resonance path with its own low cut, so the bass thins the right way when it squelches; stops just short of oscillating (a RESONANCE range beyond that is an extension) |
| ENV MOD, DECAY | fast rise, exponential fall; ENV MOD also shifts the resting cutoff, as on the original |
| ACCENT | shorter filter decay, more level, and an extra push of the cutoff through a slow charge that **adds up over successive accents**; the push depends on RESONANCE |
| SLIDE | constant time whatever the interval, no new attack; the note before is held into it |
| AMP | quick soft start, long own decay, short release when the key goes up; the little click belongs to it |
| after | the small coupling high-passes behind the filter, which make the sound lean |
Numbers are taken from published measurements and service documents when the engine is built, with the source of each
written here. Those not found are set by ear and marked so. Published accounts disagree and real units differ: the goal is
"one good unit", not an average.
Extensions of the plain part, few: SUB (clean, under everything), ACCENT DECAY, SLIDE TIME, SOFTNESS of the start,
RESONANCE beyond the limit.

**Length of notes.** Half of the feel is the gap between notes. NOTE LENGTH: AS PLAYED, or a fixed part of a 1/16 at the
host tempo (default 50 % when chosen), so that a carelessly drawn clip still sounds right.

## 3. Marking notes from the DAW
Three ways, all usable at once:
1. **Reserved keys** in the lowest octave (MIDI 0-11, C-2 to B-2 in Ableton), held while the marked note starts:
   ACCENT, SLIDE, OCTAVE DOWN, OCTAVE UP, RESTART LANES, HOLD LANES (stay on this step), CLEAN (this note plain), REPLY NOW, and four free.
   A marker at the same instant as a note counts for it, whatever order the host sends them in; a marker makes no sound
   and does not move the lanes.
2. **Playing**: velocity from a set threshold = accent; overlapping notes = slide. Each can be switched off.
3. **Lanes** (below).

## 4. Note lanes
Six lanes: ACCENT, OCTAVE, PLACE, DIRT, FILTER, and SLIDE. Each has **its own length, 1 to 32 steps**, so that they drift
against the riff and each other (16 notes, a lane of 5 and one of 7: 560 notes before all repeat).
- A lane's content: a **preset pattern** (stairs, ping-pong, every third, front-back, circle, spread, ...), a **drawn** one,
  or **CHAOS**: values from a fixed seed that repeat with the lane's length. One knob per lane, WILD, goes from the pattern
  as drawn to fully chaotic; the same seed gives the same result in every render. A die draws a new seed; a lock keeps it.
- AMOUNT per lane, 0 = absent. MUTE per lane.
- **RESTART**: every 1, 2, 4, 8 or 16 bars, after a pause, at a reserved key, or never. With a running host, bars are
  counted from the song's start, so playing from the middle and rendering from the start agree as far as possible;
  since lanes count notes, only a RESTART makes them agree fully. Default: every 4 bars.

**PLACE**: side, distance and behind, for the part above about 150 Hz; below, the bass stays in the centre.
- HEADPHONES: the head model of Thin Walls (`HrtfData.h`), so front, side and behind are real differences.
- SPEAKERS: pan, and distance; behind becomes duller, wider and softer, because loudspeakers can hardly do more. The panel
  says so.
- Distance is direct level, loss of treble, early reflections and room together, with the level kept usable.
- Patterns are drawn on a small floor plan seen from above, with the head in the middle and one dot per step.

**DIRT**: per step which engine and how much. The eight of Battlestar Overdrive: IDLE BURN, ION DRIVE, PLASMA COIL,
AFTERBURNER, RAZOR WING, WARP FOLD, HYPERDRIVE, SUPERNOVA, or none. Matched in level so that a change of engine is a change of
tone; the sub does not go through them.
**FILTER**: per step which filter and an offset to cutoff and resonance. SYRE (section 2), and GROWL, SCREAM and LADDER from Black
Rider. Changing engine or filter between notes crossfades within a few ms at the start of the note; under a slide it
crossfades over the slide.

## 5. The five extras (one knob each, zero = absent)
1. **CARRY** (slide carries everything): under a slide, place, dirt and filter glide too, not only the pitch. At zero they
   change at once.
2. **GRUDGE**: every pitch remembers how often and how recently it was accented or repeated, over some bars. The more, the
   angrier: accent push, resonance, dirt. The note you lean on turns on you; a new note is innocent.
3. **REPLY**: an echo of notes, not of sound. Syre plays them again after a chosen time (1/16 - 1 bar, 1 - 4 times) through its
   own second voice, with its own steps in the lanes, softer and further away; GAPS ONLY (default) or ALWAYS.
4. **BATTERY**: full = remembers everything. Running down, it misremembers: accents, octaves, lane steps are swapped or
   lost, in the same way each time for the same seed. Pitches of played notes are not changed until nearly empty.
5. **AFTERIMAGE**: when a new note begins, the last one's filter goes on ringing at its own pitch and place, underneath.
   Short by default and only above the centred bass, so that it gives a hint of a chord and not mud.

## 6. Order of the sound
    note -> marks (keys, playing, lanes, battery) -> [ oscillator -> filter of the step -> amp ] main voice
    reply notes ------------------------------------> the same, second voice
    each voice: split at ~150 Hz: low -> centre | high -> dirt of the step -> afterimage -> place of the step -> sum
    SUB -> centre.   Then level, soft ceiling, BWFX rack.
To be tried by ear at stage 1: dirt on the high part only, or on everything with the clean low added back. The first keeps
the bass; the second is more like the classic pedal behind the box. Possibly a switch.

## 7. Panel and workflow
**The look: a royal emblem eaten by acid.** A dark copper plate with a finely etched crest; where acid has been, verdigris
and bright bare metal. Colours: warm dark copper, verdigris green, a little pale brass. No silver box, no smiley, no neon.
- Top: the plain instrument, seven large knobs in a row: WAVE, CUTOFF, RESONANCE, ENV MOD, DECAY, ACCENT, and TUNE smaller.
- Middle: the lanes, one strip each, the step now playing lit. Click a lane to open it large: draw, pick a pattern, length,
  WILD, amount. PLACE opens as the floor plan.
- Below: the five extras, one knob each, with the least detail behind a click. Then SUB, note length, volume, PLAIN, ALL OFF.
- The corrosion on the plate follows what is really going on: GRUDGE per key (the keyboard corrodes where you lean),
  BATTERY dims the light. Nothing moves in silence.
- Interim panel first; every graphic a named part in one geometry table, for decals.
- Host list at most 62 including the rack's five and Bypass, because of Ableton's MIDI learn: all plain knobs, lane amounts,
  WILD, the extras. Steps, patterns and seeds are saved state, not parameters. The rest by right-click MIDI learn.

## 8. Sounds
Two separate choices, since a line is more than a sound: SOUNDS (at least 60: PLAIN, DIRTY, DEEP, WANDERING, ANSWERING, FALLING APART)
and, inside them or on their own, LANE SETS (at least 40). A demo riff can be played from the panel to hear them
without a clip; it is never sent to the host.

## 9. How it is judged
- Plain: each behaviour in section 2 against its published number; accents build up over successive notes and fall back;
  slide time independent of interval; resonance leaves the bass as the original does; the square's shape over pitch.
- PLAIN with everything set wildly = the same samples as all extras at zero.
- Lanes: step exactly once per note, never for markers or replies of the other voice; restart on the bar; two renders equal;
  any order of marker and note at one instant.
- Changing engine and filter at every note: no clicks, level within 1.5 dB on average material.
- PLACE: below 150 Hz the same in both ears; mono sum keeps the line; levels between places usable.
- Aliasing with full resonance, SUPERNOVA and high notes. Stable at resonance beyond the limit. Tails end.
- Every control makes a difference; cost under 8 % of a core with everything on.
- And by ear: a blind set for Peter, the plain part beside recordings of acid lines he trusts.

## 10. Order of work
1. The plain instrument only, with ten riffs as demos. **Peter listens: if this does not convince, nothing above it helps.**
2. Dirt and filter per note, lanes, PLACE. Demos.
3. The five extras, sounds and lane sets. 4. Plug-in and interim panel. 5. Decals if wanted; manual, page, release.

## 11. Answers and what is open
Peter, 2026-12-31:
1. The look: **yes** to dark copper, a royal crest, verdigris where acid has been. The panel is made by us to final quality;
   polished and restrained, no effects everywhere. A decal round is only the fallback.
2. **From clips**, "but i might make a live edition". So the clip comes first: reserved keys are the main way of marking, and
   are shown by name on the panel's keyboard; NOTE LENGTH and RESTART on bars are set up for clips; velocity as accent
   and overlap as slide stay on. For a possible Syre Live (a second product of the same source, as Black Rider Live is):
   the engine must not assume a clip or a running host, lanes also restart after a pause, and everything on the panel that
   belongs to one edition is kept apart from the engine and the wrapper. The live edition itself is not planned now.
3. One or two acid tracks as the measure for stage 1: **he will come back to it.** Needed before the plain instrument is judged.

## 12. What is known so far
From a first search on 2026-12-31 (secondary sources): the original's accent cuts the filter decay to its shortest, adds to
the amplifier, and sums a second, gentler curve into the cutoff; its attack is roughly 3 ms; the stages of the diode ladder
are not isolated from each other; there are several high-pass effects behind the filter. Exact decay and slide times were
not confirmed yet: to be found before stage 1.

## 13. Built: stage 1, the plain instrument (2026-12-31)
One voice, everything at 8x the sample rate (4x from 88.2 kHz), then one windowed-sinc decimator (257 taps, 16 samples of latency).
- **Filter** (`DiodeLadder`): the four coupled stages with the first capacitor halved, solved with the trapezoidal rule; the one
  nonlinear unknown (a tanh where input and feedback meet) by Newton, up to 4 steps. A 150 Hz high-pass in the feedback path.
  Measured from the equations, not typed: it rings at 1.4142 of the stage frequency and oscillates from k = 17.000 (the textbook values).
  The high-pass turns the loop, so at low cutoffs resonance is weaker, as on the original; RESONANCE stops at 0.92 of 17.
  BEYOND (ours) cross-fades to a loop that is tuned and fed so that the filter sings exactly at the cutoff (table solved at start).
- **Oscillator**: band-limited ramp; the square is the ramp against itself part of a cycle later, with a slanted top; its width
  follows the pitch (65 % low to 54 % high: set by reasoning, not measured from a unit). WAVE blends between them (ours).
- **Envelope to cutoff**: the reach and resting point follow the lines Open303 fitted to a real unit (cutoff knob 314-2394 Hz;
  ENV MOD moves the resting cutoff down as it opens the sweep). Recalled from Open303's source, not re-read: verify when online reading works.
- **Accent**: decay switches to 200 ms; level up; and a 1 uF-style charge fed from the envelope through 47 k + the resonance
  pot (time constant 47-147 ms), discharging more slowly, added to the cutoff (up to 3 octaves x ACCENT x charge). The build-up
  over accents in a row comes from that charge not having drained (Whittle's description). Time constants by reasoning.
- **Slide**: one RC on the pitch, 60 ms, the same for any interval; no new envelope. **Amplifier**: 1.23 s decay while held,
  soft start (SOFT START), 4 ms end. Coupling high-passes 44.5 Hz before and 24 Hz after the filter (Open303's values, recalled).
- **Marking**: velocity from ACCENT FROM = accent; overlap = slide; reserved keys 0 (ACCENT) and 1 (SLIDE: this note is held
  into the next, which glides and gets no new envelope), in either order at the same instant. NOTE LENGTH fixed parts of a sixteenth.

| measured (sytest) | |
|---|---|
| rings where set (weak noise, 0.93 of the limit) | -40 / -10 / -30 cents at 300 / 1000 / 3000 Hz |
| slope far above the cutoff | 23.5 dB per octave |
| sings past the limit (BEYOND) | at the cutoff within 2 cents, 150 Hz to 6 kHz; bounded |
| tuning C1-A4 | 0.30 cents worst; the same at 44.1 / 48 / 96 kHz |
| accents in a row, peak cutoff | 2415, 4260, 5162, 5230 Hz; back to the first value after a pause; none without accents |
| slide | 60.0 ms for 2 and for 12 semitones |
| 55 Hz fundamental, resonance none to full | falls 8.4 dB (thinner, not gone) |
| aliasing, steady notes | saw C6 -67.8 dB, square C6 -74.1 dB, square C4 full resonance -73.7 dB |
| corners at note changes | 0.0007 (0.09 with the soft start removed on purpose) |
| blocks of 1 / 7 / 64 / 333 / 1024 | bit-identical |
| cost | 3 % of one core |
Not done or weak: no reference recording to compare with (Peter will name tracks); several time constants are reasoned, not
measured; the square's shape is a sketch of the original's; 17 parameters, 9 offered to the host.

## 14. Built: stages 2 and 3 (2026-12-31)
- **Order of the sound** as section 6, with the split made by a two-pole high-pass at 150 Hz (what it leaves is the centre);
  after the drive two more such high-passes take out what the drive made below 150 Hz, and before the placing one more.
- **Lanes**: a step's meaning per lane is in Engine.h (LaneData). Lane amounts: for ACCENT, SLIDE and OCTAVE the chance that a
  marked step applies (fixed per note number, so it repeats); for PLACE, DIRT and FILTER how far towards the step's value.
  A step value 0 in DIRT or FILTER means "the DIRT ENGINE / FILTER setting". WILD replaces single steps by seeded chaos.
  The lanes count notes from the last RESTART (default every 4 bars of the song; the host position decides).
- **Marker keys**: 0 ACCENT, 1 SLIDE, 2 OCTAVE DOWN, 3 OCTAVE UP, 4 RESTART LANES, 5 HOLD LANES, 6 CLEAN, 7 REPLY NOW.
- **Drives**: Battlestar Overdrive's eight, copied into Parts.h. SUPERNOVA's crush is a rounded staircase here (the hard one
  aliased at -40 dB; now -45.6). Level table measured at start on a test tone, with one factor per engine set on a played line.
- **Filters**: GROWL, SCREAM, LADDER from Black Rider (Parts.h), with its tuning lift; levelled to SYRE on a played line.
- **Placing** (deviation from the plan): a round-head model (arrival time by Woodworth, head shadow after Brown and Duda,
  darker from behind), NOT Thin Walls' measured head data: that was too large a job for this pass. To be replaced if the
  headphone clips do not convince. SPEAKERS pans; behind is only darker and lower.
- **REPLY** is a second voice of the same kind, softer and further away, with its own lane steps (note number + 7 per reply).
- **GRUDGE** per pitch: +1 per accent, +0.4 per plain hit, fading over about 6 s; anger pushes the accent sweep, the
  resonance and the drive (a note with no drive gets ION DRIVE when angry).
- **AFTERIMAGE**: a ringing band at the last note's cutoff, fed by the new note's oscillator, fading in 50-550 ms.

| measured (sytest, sections 8-13) | |
|---|---|
| lanes and extras at zero | the stage 1 engine, sample for sample; PLAIN on with everything wild: the same again |
| 40 notes | accent and octave follow their lanes exactly; one step per note; markers do not move them |
| the eight drives at DIRT 60 % against none | +0.9 to +1.7 dB |
| 55 Hz fundamental under SUPERNOVA at full | moves 0.87 dB |
| four filters on one line | within 0.6 dB |
| drive and filter changing every note | corners at the changes no sharper than between them (x3 allowed) |
| far left on headphones | 55 Hz the same in both ears (0.02 dB); above 1.5 kHz 5.1 dB stronger on the left; behind 4.4 dB darker |
| loudspeakers, far left | 11.6 dB above 1.5 kHz |
| everything on | peak under the ceiling, exact silence 3 s after the last note, 7.9 % of one core |
Weak or open: the headphone placing is a simple model; ROOM is a small four-line room; the left/right difference above
1.5 kHz is modest (5 dB) because of the early reflection; no factory sounds; nothing heard by Peter.
