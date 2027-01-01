# POCKET DIMENSION - design note

Started 2026-12-31 for Peter. **Go to build given by Peter the same day (stage 1 first, section 9).** Second in line: Angst, Pocket Dimension, Syre.

An instrument for abstract, moving electronic sound: short events and long textures for rave, psychedelic, sci-fi and
dystopian music. Peter's rules: the genre name he first used for it appears nowhere in
the program, its files or its texts. Sound quality and workflow come first; it must look great; the graphics must be
replaceable by decals. It is not based on Thirty Thousand Years and shares no engine with it.

VST3 + Standalone, instrument, MIDI in. PRODUCT_NAME "Pocket Dimension", code `PkDm` (free in the fleet), namespace `pd`.
Source `vst3-apps/pocket-dimension/plugin/`, build `b\_build\PocketDimension\{bench,plugin}`. BWFX rack + macros.

## 0. The rule above the others: abstract, never a toy
Peter, 2026-12-31: "i have a worry that the five sound sources will end up sounding too toyish. Alien voices sounds
worrying. Also, the sound generators should be more general and versatile. I am not after producing very distinct,
recognizable effects ... ("ah, an air siren") but more abstract sounds."

- **The naming test:** if a listener can say what it is (a siren, a laser, a robot, a voice, a bird), it is redone.
- What makes such sounds toyish: one thin oscillator, one naked pitch sweep, regular vibrato, a clean and static
  spectrum, everything moving in step, dry mono, exact repetition. What prevents it: a dense spectrum that changes
  inside; several things moving at related but different rates; pitch travel mostly through the spectrum and the
  resonances and less through the note itself; irregularity at small scale; a front with detail; depth and air.
- No source, sound, group or control is named after an object or an effect. No vowels, no speech, no imitation.

## 1. The one idea: a note is a journey
An ordinary synth plays a tone and modulates it. Here a key starts an EVENT with a beginning, a way and an end. One
drawn PATH carries the pitch, the colour, the filter and the place from start to finish, over a LENGTH from 50 ms to
8 bars. Nothing sounds unless it is going somewhere.

What that must do that existing Brokild synths do not: wide travel of pitch and spectrum (up to eight octaves), exact landing on the bar,
a separate throw into the effects for every note, and keys that give relatives of one sound instead of its scale.

## 2. The journey
- **PATH**: four curves on one time line: PITCH, COLOUR, FILTER, PLACE. Each has an amount (both ways) and is chosen from
  a shape list (fall, rise, dive and return, bounce, steps, wobble, scatter) or drawn. One is edited at a time, large;
  the others stay visible behind it.
- **RIPPLE**: a fast wobble riding on the path (rate free to 200 Hz or synced, 1/4 to 1/64, sine / square / random steps),
  with its own rise or slow-down along the way.
  IRREGULAR (default a little up) bends its timing and depth, so that it never becomes a plain vibrato or a siren.
- **LENGTH**: free (50 ms - 8 s) or synced (1/32 - 8 bars).
- **LAND**: the event ends exactly on the next beat, bar, 2, 4 or 8 bars, whenever the key was pressed. The path is fitted
  to the time that is left. If less than a quarter of the length is left, it aims for the line after. Free-running with
  the transport stopped.
- **HOLD**: ONE SHOT (plays through) / STAY (loops between two markers while held, then travels on to the end) /
  GATE (stops with the key).
- **STRETCH** x1 - x64: the same journey slowed down without lowering its pitch, with a slow wander added. This is the way
  from a zap to a texture; no second mode to learn.

## 3. The sound engine: one, general, deep
Not a list of effect generators. One engine whose parts are plain synthesis, each with a wide continuous range, so that
the sound is made by where you are in it and how you travel.

- **Two equal oscillators, 1 and 2.** SHAPE moves continuously through a spectrum space (pure - hollow - full - bright -
  broken), band-limited everywhere. SPREAD pulls the partials away from the harmonic series and back; FOLD adds density.
  Up to 5 detuned copies with their own slow, unequal drift.
- **BETWEEN them:** one control field for phase modulation 1>2, 2>1 and own feedback, ring, and sync, each a continuous
  amount. Ratios may be free or held to consonant ones. This is where most of the character lives.
- **GRAIN:** noise as a material, from single specks through crackle and rain to dense hiss, with its own colour. It can be
  heard, excite the BODY, or modulate the oscillators, which roughens them from the inside.
- **BODY:** a tuned network of resonances (8-24 modes and a comb), from tube-like to metallic to diffuse, struck or fed by
  the rest. SIZE, MATERIAL, LOSS; its tuning can travel along the path separately from the note.
- **FILTER** (low, band, notch pair, comb), nonlinear and in tune when it sings, and **HEAT** (drive) before or after it.
- **COLOUR** on the path is one direction through all of this at once, defined by each sound (up to 6 targets).
- **INNER LIFE:** small related random movements of partials, ratios, modes and timing; seeded, so a render repeats.
  Zero is exactly still.

## 4. The effects belong to the note
- **CLING** (inside each voice): chorus or flanger, 0 - 100 %. Part of the sound, not a mix effect.
- **THROW**: how much of this note is sent out, and when: a curve along the path (START, END, ALL). Velocity can drive it.
  A dry event straight after a huge one stays dry, while the huge one's tail goes on.
- **ECHO**: tempo-synced, ping-pong, with high-pass and low-pass in its loop and a pitch step per repeat (0, +-1 octave,
  a fifth, a small drift) for spirals.
- **SPACE**: a room from small to vast, optional octave shimmer.
- **RIFT**: the reversed room. A hit followed by a swell that peaks exactly on LAND. Made by convolution with a time-
  reversed room, so it runs live: a short hit through a rising response is a reversed tail. No rendering ahead.
- **MAKE ROOM**: a low cut (default 150 Hz) and a tempo-synced duck of dry and tails apart, so it sits over a kick and
  bass without a sidechain set-up.

The sends are per note; the echo and the rooms are shared by all notes. A reverb of its own per voice would cost far more
and is hardly audible beyond this. Stated here so that nobody promises more.

## 5. Keys: a family, not a scale
**KEYS**: FAMILY (default) / PITCH / PITCH IN SCALE.
In FAMILY every key is a relative: the same sound with its path, colour, ripple, length and throw varied by the key's own
fixed seed. **KINSHIP** sets how close: 0 = identical, low = twins, high = cousins. The same key gives the same relative
every time, in every render. **KEEP** pins a relative to its key, so NEW BLOOD (all other keys drawn again) leaves it alone.
Pitches can be held to a root and scale so that even wild ones fit the track.

## 6. Panel and workflow
**The look: a literal pocket.** Heavy dark cloth with real stitching, and in the middle a pocket that opens onto a deep,
luminous place. A ZIP is the main macro: closed = short, dry, close; open = far, strange, vast. Each event is drawn in the
opening from its real path (across = place, height = pitch, colour = brightness, tail = throw), so the picture is the sound
that is playing.
- Front: the pocket with the PATH editor, and eight controls: LENGTH, LAND, TRAVEL (all path amounts), STRANGE (away from
  harmonic: spread, between, irregular), DENSITY, THROW, KINSHIP, ZIP. A usable sound must be reachable with these alone.
- **What the host sees** (Peter, 2026-12-31: everything he plays must be MIDI-mappable in Ableton Live). Live shows no
  parameters at all when a plug-in offers more than 64. So the table marks which ones are offered (`stage`): 51 now, never
  more than 56, so that with the rack's five macros and Bypass it stays at 62 or less. They hold the front controls and the most
  performable of the rest. All others are saved, loaded and MIDI-learnable inside the plug-in, but not automatable. Path
  curves are state, not parameters. The bench counts.
- One drawer each for ENGINE, ECHO & SPACE, KEYS. Not more pages than that.
- Audition: SPACE bar plays the last key; NEW gives a new sound within the chosen group; back and forward step through
  what was heard, so nothing found by chance is lost.
- Later, if wanted: drag the last event out as a WAV into the DAW.
- Interim panel first. All graphics are named parts at positions in one geometry table, so decals can replace them.

## 7. Sounds
At least 64, level-matched, in groups by how they behave, not by what they resemble: SHORT, FALLING, RISING, TURNING,
DENSE, SPARSE, LANDING, SUSPENDED, SLOW. Names are abstract too. In FAMILY each is a keyboard full, so breadth between
sounds matters more than their number. Each must pass the naming test in section 0; Peter is the judge of that.

## 8. How it is judged
- LAND: peak or end within 1 ms of the line, at any start time, tempo and block size; tempo changes under way.
- RIFT: the swell peaks on the line and is gone 100 ms after.
- Against the toy sound, measured on every sound: the spectrum keeps changing within the event (no part of 100 ms repeats
  the one before), more than one band moves, no steady vibrato peak at 4-8 Hz, two runs of a key differ only if asked to.
  These are warnings, not proof; the ear decides.
- Aliasing with full FM, sync and eight-octave travel, on steady tones at several points of the path. The hardest one.
- THROW: a dry note played into another's tail adds nothing to the echo and rooms (compared with the tail alone).
- FAMILY: repeatable to the bit; distances between keys grow with KINSHIP; no silent or painful relative over all sounds.
- Nothing below the low cut; mono sum keeps the sound; tails die out; no clicks when 16 voices are stolen.
- Every control makes a difference one can hear, in a context where it should. Cost: 16 voices with everything under 15 %.
- Then demos over a kick and bass at 145, slow ones without, and Peter's ear.

## 9. Order of work
1. Engine core: the oscillators, BETWEEN, GRAIN, BODY, filter, path, LAND, THROW, echo and a first SPACE. Twelve sounds as
   unlike as the engine allows, and demos. **Peter listens before the rest; if it is toyish, the engine changes.**
2. RIFT, CLING, FAMILY and KEEP, STRETCH, all sounds.
3. Plug-in and interim panel. 4. Decals if wanted. 5. Manual, page, release.

## 10. Open questions for Peter
Proposed answers are used until he says otherwise: the cloth pocket with a zip; keys open as a FAMILY with PITCH one click
away; STRETCH to x64 for textures, minutes left to Thirty Thousand Years.

## 11. Background
Eight public guides on these sounds were read on 2026-12-31. Used as rough guidance: rises over 2-8 bars, falls of about
one bar and two octaves, filter decays of 150-300 ms with resonance near self-oscillation, echo at 1/4 or 3/16 with about a
third feedback and a filtered loop, low cut around 100-300 Hz, small effects every few bars, and silence as part of the
arrangement. The numbers in them are unsourced; the ear decides.

## 12. Built: stage 1 (2026-12-31)
Engine, twelve sounds, bench and renderer in `vst3-apps/pocket-dimension/plugin/`. No plug-in yet. **Nobody has listened to
it.** Everything below was measured or seen in spectrograms.

- `Source/Params.h` one table, 121 parameters in real units, 45 marked for the host. `Dsp.h` SSE2 maths, decimator.
  `Fx.h` echo and room. `Engine.*` the rest. `BankAvx.cpp` the partials with AVX2 when the processor has it, bit for bit the
  same as the plain code. `Sounds.cpp` the twelve, only what differs from the defaults.
- `pdtest [section]` the bench, `pdbreak <n> [section]` the same bench with fault n put in, `pdrender` the demos.
  `tools/level.py` levels the sounds, `tools/look.py` draws them and prints the toy signs.

### How the voice is made, and where that differs from section 3
- **The oscillators are banks of up to 80 partials each** (48 for one copy, 16 each for five), all computed as sines. That is
  what makes SPREAD, LOOSE and INNER LIFE possible: every partial has its own drift, place and clock, and nothing is ever
  above the band. The price is brightness of very low notes, which has to come from BETWEEN, FOLD and HEAT.
- **LOOSE (added):** groups of partials travel ahead of or behind each other and meet again at both ends. A pitch path
  becomes a movement of the spectrum instead of a naked sweep. TRAVEL 2 lets source 2 follow the path less, more or backwards.
- **EDGE (added):** the detailed front: partials start apart, the filter opens, grain thickens, all of it settles in 3-500 ms.
- **SYNC is made in the spectrum**: the partials of 2 move onto 1's series with the weights a restarted wave would have. No
  step in the wave, so no fold-back; it does not have the fixed phase of the classic circuit.
- **BETWEEN is limited per partial**: each gets only the modulation whose side bands stay below the folding point, so high
  notes are bent less than low ones. Modulators are rounded at 1.2 x their pitch. Each source hears the other one inner sample late.
- 1 BENDS 2 and 2 BENDS 1 both high make a true feedback loop. That is chaotic by nature, repeatable, and not fold-back.
- The colour targets are SHAPE, SPREAD, BETWEEN, FOLD, GRAIN and BODY, with fixed names instead of a free choice.
- SPACE OCTAVE shifts what goes into the room, not what circulates in it, so it cannot run away; it gives one octave, not a climb.
  For climbing there is ECHO STEP.
- The front controls TRAVEL, STRANGE, DENSITY, THROW and ZIP exist and do nothing in the middle. KINSHIP comes with FAMILY.
- Room left for stage 2: the key's seed and offsets go in at one marked place in `Engine::start`; STRETCH scales the event's
  clock and life in `voiceTick`; CLING sits before AWAY in `renderVoice`; RIFT beside echo and room.

### Measured (48 kHz)
| | target | measured |
|---|---|---|
| fold-back, eight-octave path held at five points | -60 dB (mine) | 1 bends 2: -72; both ways: -63 (at 60 / 25); self -81; sync -100; ring -78; fold -63; **heat at 100: -50, not met** at 8.5 kHz; all together -65 (middling amounts) |
| LAND, 72 cases of tempo, start and block size | 1 ms | peak 0.38 ms, end 0.54 ms; 0.27 ms through two tempo changes |
| dry note into a tail | nothing | -146 dB |
| tails at 100 repeats, every ECHO STEP | die | yes; slowest -2.5 dB per 5 s |
| echo step after one repeat | in tune | 0.0 cents, -72 dB beside the tone |
| room, decay against setting; ripple (diffuse = 5.57) | | within 6 %; 5.7-6.7 dB; echo density 0.69-0.96 after 60 ms |
| replacing 16 voices at once, low sines, energy over 5 kHz | no click | -56 dB |
| filter singing at 200 / 1000 / 5000 Hz | in tune | within 0.4 cents |
| same render twice, blocks of 37 or 256, AVX2 or not | same bits | yes |
| every control in a context where it matters | audible | 121 of 121 over 0.7 dB; weakest: PLACE SHAPE 0.8, WIDTH 1.0, HOLD 1.0 |
| the twelve sounds | | -17.0 LUFS all (loudest 200 ms), mono loses 1.7 dB at most, no toy warning |
| 220 random settings | | finite, inside full scale, all silent again |
| **16 voices with everything on** | **15 %** | **19.5 % of a core: NOT MET.** The sounds as they are: 4.5 % for four events |

Cost: half of it is the partials, a third the filter, body and drive. Ways down if it matters: fewer partials per copy, or two
threads. It was not cut now because it would thin the sound.

Ten faults were put in on purpose (no fade when replacing, line 3 ms late, a leak into the echo, loop gain over 1, no side-band
limit, no smoothing in FOLD, a seed that differs per strike, a pedal that stays, a dead control, no low cut). Each failed its check.

### The twelve
NEAR MISS, INWARD (short) - LONG SLANT, LOSS OF SCALE (falling) - UNDRAWN (rising) - OBLIQUE, BY STEPS (turning) -
PRESSED (dense) - REMAINDER (sparse) - MEETING POINT (landing) - HELD APART (suspended) - SLOW DEGREES (slow).

Seven were redone after looking at the spectrograms: LOSS OF SCALE (first a burst of falling noise, then an evenly slowing
pulse: both could be named), REMAINDER (first no gaps, then ringing like struck metal), LONG SLANT (a plain long fall of the note;
now the partials sink while the two notes cross), OBLIQUE and PRESSED (even noise without inner shape), HELD APART (a hum with
little on top), SLOW DEGREES (a noise wash).

### Weak points known now
- Seen, not heard: UNDRAWN is still the shape of an ordinary rise and INWARD that of a reversed sound; HELD APART has steady low lines.
- Dry sounds are fairly narrow (left-right correlation 0.7-0.9); echo and room are wide.
- A pitched body with long LOSS and few moving parts sounds like struck material by its nature. The sounds avoid it, a user can still go there.
- The toy signs are weak evidence: they would pass a dull sound.

## 13. Built: stage 2 (2026-12-31)
The engine is finished and the bank holds 100 sounds. Peter has heard the twelve of stage 1 and likes them; **nobody has
listened to anything in this section yet**. It was measured and seen in spectrograms.

### New in the engine
- **FAMILY** (default way of using the keys). C3 is the sound itself, always. Every other key draws its own numbers from the
  key, the sound's seed and the BLOOD: lengths, spectra, relations, body, path and place move, pitch by whole semitones.
  KINSHIP says how far; at 0 all keys are the same to the bit. Shapes of the pitch and colour path only change from the
  middle up; the filter's shape never does, because it decides whether anything is heard at all.
  A relative's loudness is estimated beforehand from its values (partials and grain behind the filter, as the ear weighs
  them) and evened out, and one that still stays far over the others is turned down while it sounds.
- **KEEP** pins a key with the KINSHIP it was kept at; **NEW BLOOD** draws all the others again.
- **PITCH** and **PITCH IN SCALE** (ROOT, ten scales; the scale also holds the pitches of FAMILY). Five of the sounds are set to PITCH.
- **RIFT**, live, nothing rendered ahead. The first 43 ms of the event are convolved with noise block by block, and the
  growing is done on the way out by the time left until the line. It aims at the line the event lands on, without LAND at the
  next bar, with the song stopped at the event's end. Nearer than a quarter of a second it takes the line after.
  **An event shorter than the swell is no problem:** only its first moment is used and the swell goes on alone.
  What happens later in the event is not in the swell.
- **CLING** per voice, from a slow double 11 ms away to a hollow turning one that feeds itself.
- **STRETCH** x1-x64: the clock of the event, of ripple and life, with a slow wander of place on the way, colour and pitch (up
  to 35 cents). **STAY** turns at another place and at another pace every time, so a held event never repeats itself.
- **MAKE ROOM**: low cut, and separate dips on every beat for the dry sound and for the tails.
- HEAT works at four times the output rate. FOLD folds less for tones over 5 kHz, where the folds would lie beyond hearing.
- Four parameters of stage 1 were dropped (CONSONANCE, KEY TRACK, PLACE BEND, VELOCITY THROW). An interval set to a simple
  ratio now stays one by itself.
- Everything per voice is compiled twice (`VoiceKernel.inl` through `KernelSse.cpp` and `KernelAvx.cpp`) and chosen when the
  engine starts. The two round differently; stage 1's "same bits on every processor" no longer holds. On one computer the
  same render is the same to the bit, whatever the block size.

### Measured (48 kHz)
| | target | measured |
|---|---|---|
| fold-back, six pitches 33 Hz - 8.5 kHz, worst | -60 dB | 1 bends 2: -70; both ways: -72; self -82; ring -78; sync -100; fold -82; **HEAT at 100: -64.5 (was -50)** |
| LAND, 72 cases | 1 ms | peak 0.48 ms, end 0.50 ms |
| RIFT, seven cases (late press, tempo change, very short event, song stopped) | on the line | peak within 3 ms; at least 28 dB down 10 ms after |
| KINSHIP 12 / 35 / 65 / 100, distance from the sound | grows | 5.8 / 10.2 / 12.3 / 14.2 dB in third octaves |
| 600 relatives at KINSHIP 100 | none silent, none painful | -29.8 to -8.9 LUFS, sounds at -17; six under -27 |
| held for a minute in STAY at x6 | alive, no loop | weakest 2 s 20 dB under the rest; most alike at any distance 0.60 (1 = a loop) |
| CLING 30 / 100 | | 1.7 / 4.1 dB from none; mono loses 0.7 / 1.3 dB |
| MAKE ROOM | apart | dry -18 dB at DUCK DRY 90 with the tails left alone; tails -12 dB at DUCK TAILS 90 with the dry left alone |
| the 100 sounds | equally loud | -17.2 to -16.6 LUFS; mono loses 1.9 dB at most; no toy warning |
| every control where it should matter | audible | 124 of 124 over 0.7 dB; weakest PLACE SHAPE 0.75 |
| **16 voices with everything on** | **15 %** | **18.1 % of a core: NOT MET** (was 19.5). Four events of a sound: 3.8 % |

95 checks. Sixteen faults put in on purpose, each caught (six new: RIFT late, relatives that differ per strike, KEEP ignored,
STRETCH moving the pitch, the wrong bus ducked, a STAY that loops).

A fault worth remembering, found by the bench: sounds with 12 or 20 resonances read four that were never set, so a render
depended on what the memory held before.

### The twelve are as Peter heard them
Values, seeds and trims untouched. His phrases rendered through the finished engine against the WAVs he heard: levels within
0.2 dB, mean difference in third octaves 0.04-0.5 dB for nine of them. NEAR MISS 1.8, OBLIQUE 1.3 and SLOW DEGREES 1.2 dB:
their two sources bend each other, which is chaotic, and rounding alone already moves them that much (1.6-1.9 dB measured).
On all twelve the top octave is up to about 1 dB brighter, from the cleaner HEAT. `tools/level.py` never touches them.
In a project with FAMILY on, keys other than C3 give relatives; the phrases he heard are KEYS = PITCH.

### The bank
Ten groups of ten: SHORT, FALLING, RISING, TURNING, DENSE, SPARSE, LANDING, SUSPENDED, SLOW, PULSED.
Twelve ways of building a sound were crossed with each group's own way of moving, register, room and dryness: 4,020
candidates. They were rendered and measured (spectrum over time, envelope, density, width, noisiness, dryness), those with a
toy sign, a naked tone, little inner movement or too much at 2-5 kHz were thrown out, and from the rest the ones furthest
from everything already chosen were taken. 128 spectrograms were looked at, 88 kept, then named and described by hand.
Dropped by eye: even glides, singing sweeps, struck-metal decays, planes that died while held. ALMOST NOTHING was replaced
after levelling: it needed 32 dB of gain and its relatives went out of control.
CLING is used by 18 sounds, RIFT by 10, STRETCH by 8, LAND by 19; KINSHIP is set per sound (15-70).

### Weak points known now
- Cost, see the table. The rest is spread thin; the next real step would be two threads.
- Those with the cleanest gliding lines, so the first to doubt by ear: GATHERED, CROSSED LINES, OTHER ORDER, BETWEEN PLACES.
- At KINSHIP 100 about one relative in a hundred is more than 10 dB softer than its sound, and some have single peaks
  that reach the guard at full scale.
- Names and descriptions say what was seen and what the values do. The ear may disagree.

## 14. For the wrapper and the panel
- **Build:** `Engine.cpp`, `KernelSse.cpp`, `KernelAvx.cpp` (this one alone with /arch:AVX2), `Sounds.cpp`. No JUCE in them, /fp:precise.
- **Calls:** `prepare(rate, maxBlock)`, `latency()` (15 samples below 70 kHz, else 0), `setTransport` **before** the notes of the
  block (a note asks where the line is when it starts), `noteOn/noteOff/bend/wheel/sustain/allNotesOff`, `process(L, R, n)`.
  Split the block at the notes. The audio thread neither allocates nor locks. `setParam`, `setCurve`, `newBlood`, `keep`,
  `setSeed` and the getters may be called from any thread; `loadSound` and `loadState` from the message thread.
- **State:** `saveState()` / `loadState()`: one line of text, `PkDm1 seed=.. blood=.. id=value .. pcurve=.. keep=note:seed:kinship`.
  Curves, seed, blood and kept keys are state, not parameters. Anything unknown is skipped, anything missing gets its default.
  `loadSound(i)` keeps VOLUME and lets go of the kept keys.
- **Parameters:** `specs()` is the only table (real units; `toNorm/fromNorm/formatParam`). Offer only rows with `stage`: 51, with the
  five rack macros and Bypass 57. **Never over 62**: Ableton Live shows none at all above 64.
- **`meter()`** gives for every event: id, key, held, place on the way 0-1, pitch, colour, place left-right, distance, level, how
  much is thrown; then dry, echo and room levels, output peaks and a scope of 256 values. `curveAt(which, t)` gives any
  path for drawing, SCATTER included.
- **On the front:** KINSHIP, TRAVEL, STRANGE, DENSITY, THROW, ZIP, then LENGTH and LAND, STRETCH, RIFT, CLING, VOLUME; the keyboard
  with KEEP per key, and NEW BLOOD. The six front macros do nothing in the middle, except KINSHIP, which is a plain value.

## 15. Built: the plug-in and the panel (2026-12-31)
The panel in section 6 was planned as an interim one; this one is meant to stay. 1400 x 960 units, 0.6 to 2 times.
- **The pocket** takes the upper part and is always in sight. The zip runs along its edge; pulling the slider moves it from 640
  (shut) to 1318 (open), and the mouth widens and hangs lower with it. Shut it is still a small opening, so that what sounds
  can always be seen.
- **What sounds** is drawn from the meter: across = place, height = pitch, colour = COLOUR, size = level, inwards = AWAY; a ribbon
  for the way it came, mist for what it throws, which stays as long as echo and room are heard. **The line it lands on is a ring
  that comes out of the depth and reaches the lips when the line is reached**; the same line stands at the right of the graph with
  the beats left.
- **Below it** the ways (one large, three behind; shapes, drawing by hand, points) and the front controls; or one drawer: ENGINE,
  ECHO & SPACE, KEYS. The keys are always there, with a pin over each to KEEP its relative.
- **NEW** takes another sound of the group, each once before any comes again. BACK and FORWARD go through what was heard, changes
  included. SPACE plays the last key again, also in the list of sounds, where the arrow keys step.
- Pitch wheel: 2, 7, 12 or 24 semitones, 12 to begin with, kept with the project. The engine has no parameter for it.
- Materials: dark twill, sand-coloured thread, dark nickel. The scale round a knob is an eyelet: its stitches light up.

## 16. Built: the ten dimensions (261231.3, 2026-12-31)
Peter, on the first pictures: the group's kind of sound should be seen, stylishly, never like a toy; then "one 3D fractal for each
pocket dimension", named after writers of other worlds, live or as a book of ready pages, under a Super 8 film; then "make them
dance", and of the film of the dances: "Love it ! Go publish!".

| name | group | what is seen | how it dances |
|---|---|---|---|
| PULLMAN | Short | pale steel folds | a new note cuts it open in one stroke, and it closes again |
| LIU | Falling | blue ribs and folds | sinks and folds with the pitch |
| ABBOTT | Rising | ochre spheres on spheres | is lifted as the sound comes up |
| HEINLEIN | Turning | magenta shells | turns through itself, a shove with every note |
| ASIMOV | Dense | red, crowded bodies | squeezed by a note, swells with the level |
| PRATCHETT | Sparse | violet rings far apart | drift; each speck lights and nudges the ring next to it |
| CARROLL | Landing | bone-coloured lace | plunges towards the line and lands exactly on it |
| DICK | Suspended | teal floating bodies | hangs and sways |
| LEWIS | Slow | green drapery | turns over very slowly; a note is a ripple |
| WELLS | Pulsed | olive rings | beats: each pulse is a ring running outwards |

- **Where it is.** Only inside the opening. The zipper is the one of 261231.1 and is held to it by a check.
- **LIVE** (the standard): the fractal is worked out as it is seen, a third of the size, under one shared formula per shape
  (`fractal.js`). **BOOK**: 256 or more finished pages per group (`Source/ui/books`, 19.9 MB for all ten), of which one group's
  book is held at a time and none while LIVE is on. Both take the same movement. A card that needs more than 11 ms for the live
  picture is found out within the first twelve pictures; BOOK is shown instead, and the settings say so.
- **SUPER 8** (on to begin with): grain, a slight weave, few scratches, warmth, 18 pictures a second, over what is inside only.
- **The dance** (`dance.js`) hears nothing but the meter the panel has anyway, 30 times a second: a rise of 5 dB is a push, which
  is seen in the next picture; between pushes everything moves on springs. The light follows the loudness, and a flash on
  a push comes at most three times a second. When the sound has stopped the picture stands, and then nothing is drawn at all.

## 17. Mended after an independent check (270101.2, 2027-01-01)
Peter: "check every function, check every GUI control ... also check ranges", then "Do range checks, fix, and publish. Make educated
guesses". 15 faults and 6 ranges; no sound at rest is changed.

| control | before | now | why |
|---|---|---|---|
| PITCH AMOUNT, FILTER AMOUNT | -96 to 96 st, even | the same ends, fine near 0 (value = 96 u², u from -1 to 1) | nearly all sounds use the middle tenth |
| RIPPLE PITCH | 0 to 48 st, even | the same ends, fine near 0 (48 n²) | a vibrato had 2 % of the travel |
| TUNE, INTERVAL 2, BODY PITCH | a notch of the wheel 1.9 st | wheel, arrows and hand go by semitones, Shift is free (wheel 0.1) | whole semitones could not be reached |
| BODY PITCH | -48 to 60 st | -40 to 60 st | dead below -41 |
| SOUND LEVEL | -36 to 36 dB | -24 to 24 dB | used from -13 to 12 |
| VOLUME | -60 to 6 dB | OFF, then up to 6 dB | its lowest position was not silence |

- INTERVAL 2 reached by steps or by hand stands on the pure fifth and fourth (7.01955, 4.98045), which wander less with INNER LIFE.
  A typed or stored 7.0 stays 7.0: eleven sounds hold it.
- The ZIP leaves a length that is tied to the song alone. That was so before; now the hint and the manual say it.
- Bends, old sound and clicks: lengths in the room are crossed over, the pitch shifters forget when they are switched off, HEAT comes in
  over 10 ms.
