# ATom — the toms of the Beetmachine collection

Peter, 2026-12-15: *"one important addition to the beetmachine collection: a
tom. Call it "ATom". Think about how to make as precise gorgeous and complete
synthesis of a tom sound reaching across three toms down to floor tom, at same
level as the other drums. The eight slots in beetmachine is enough, it does not
need to be changed just by incorporating one more type."*

ATom is the fourth drum of the family (Kickstart, Snare Tactics, Hats Off) and
the fourth slot type in Beetmachine. Source `vst3-apps/atom/plugin`, built to
`C:\Users\peter\b\_build\ATom\{plugin,bench}`. Plugin code `ATom`, PRODUCT_NAME
"ATom", build id `AT_BUILD_ID` (261215.1), VST3 + Standalone, Instrument/Drum,
patches in `Documents\Brokild patches\ATom`, install group "Beetmachine
collection". Synthesised, no samples.

## 1. The idea: two heads and the air between them

A tom is not a membrane. It is two membranes on one shell, and the air sealed
between them is a spring that couples them. Hit the batter and its fundamental
does not ring alone: it shares its energy with the resonant head, and the pair
rings as two **normal modes**:

- **in phase** — both heads moving the same way through space, the air hardly
  squeezed. The lower note. Seen from outside it is a dipole: it radiates
  poorly and rings long.
- **breathing** — both heads moving in, then out, together. The air is
  squeezed, so it is the higher note. A monopole: it radiates well and dies
  fast.

ATom solves that two-mass system at every hit (`solvePair` in `at_engine.cpp`):
stiffness `K = [[1 + A, A], [A, r + A]]` in units of the batter's, `r` the
resonant head's (its tuning, RESO), `A` the air spring (`0.18 x BLOOM`). The
eigenvalues give the two frequencies; the batter is struck, so each mode starts
in proportion to its batter component `e1`, and a microphone over the batter
hears `e1 (e1 + mu e2)` (the resonant head reaches it through the shell, `mu =
0.55 x BLOOM`); radiation damps each mode by its net volume flow `(e1 + e2)^2`.
Nothing else is made up. What drummers describe falls out of it:

- **heads tuned alike**: the pair splits by 2.66 semitones (measured, exactly
  the solved `sqrt(1 + 2 x 0.18)`), energy sits equally in both, the
  breathing mode dies first and the note **falls** as the drum rings (measured
  −2.4 semitones from the hit to a second later, with the head's own tension
  glide switched off) and it **sustains longest** (−50 dB at 0.79 s against
  0.71 and 0.53 s with the resonant head 5 semitones up or down);
- **heads far apart**: one head carries the note and it stays put (RESO +6:
  0.00 st of movement);
- **BLOOM 0**: one head, the single-headed concert tom of the 70s.

On top of the pair:

- the batter's **overtones**: Bessel modes (0,1)…(5,1), drawn 8 % closer
  together by air loading, weighted by where the stick lands (a centre hit
  cannot excite the non-axisymmetric modes: −85 dB; an edge hit: −11 dB);
- **tension glide**: a hard hit stretches the head and raises its pitch while it
  is loud (measured +1.3 semitones at the hit, settling), plus DROP/BEND for
  the electronic sweeps;
- the **shell** (three modes of a 12" wooden shell from a knock test, scaled to
  the drum), loudest on a rim shot;
- the **stick** click, softer than the snare's (a tom head is slacker);
- **NOISE**, the drum machines' tuned burst; **BUZZ**, the snare wires across
  the kit slapped once per cycle of the tom (chopped at the tom's pitch, −4 dB);
- **SKIN** blends all of that with a single oscillator (sine → triangle →
  square, WAVE) for the 808, 909 and Simmons toms.

Then Snare Tactics' whole chain, unchanged: GRIT, TRANSIENT, ROOM, GATE, DRIVE
(four Battlestar engines), COLOUR, 4× oversampling and its decimator, COMP, the
dub ECHO, LEVEL and the soft ceiling. Latency 95 samples at 48 kHz, constant —
the same as Kickstart and Snare Tactics, so Beetmachine aligns them for free.

## 2. Three toms down to the floor tom

One instance is a whole set: **six drums**, 10", 12", 13", 14" and the 16" and
18" floor toms (`kDrumInches`). TUNE is the 10"; each drum down is SPREAD
semitones lower (3.5 by default: 175 Hz down to 63 Hz). Size also sets how long
a drum rings (`(inches/12)^1.1`: the 18" rings 1.9× the 10") and where its shell
sings. A quarter of a dB per inch evens the kit's level without flattening it:
in the factory sets the six drums sit within 2.6 dB of each other.

- **KEYS GM KIT** (default): notes 50 48 47 45 43 41 are the six drums, high to
  low, as General MIDI places toms. Any other note plays **TOM**.
- **FIXED**: every note plays TOM. **CHROMATIC**: TOM, with A1 (45) at its own
  pitch.
- **TOM** (six lit buttons on the panel; pressing one selects and plays it) is
  what the plain note and the pad play — and what a Beetmachine slot plays.

## 3. In Beetmachine

`beet::TOM` is appended to `SlotType` (a saved slot is its type's NUMBER, so a
new drum goes last; every existing project and kit keeps its meaning). The
slot's dialled note is 60 under GM KIT (which plays TOM) and 45 otherwise. One
slot is one tom; three slots set to three TOM values make a kit's toms. Three
kits are appended (old kit numbers unchanged): **ROCK TOMS**, **808 TOMS**,
**SIMMONS** — kick, snare, both hats and the crash where every kit has them
(slots 1, 3, 5, 6, 8), and the high, mid and floor toms in slots 2, 4 and 7
(the second kick, second snare and ride of the other kits), panned from the
drummer's seat. Their output trims were measured by beettest's headroom groove
like every other kit's (−2.9, −3.8, −2.9 dB). Beetmachine is otherwise unchanged:
still eight slots. The family's shared pad gained `Pad::Tom` (a lacquered shell
edge, a chrome hoop that is the rim-shot zone, six lugs).

## 4. Levels

The factory presets are levelled by measurement (`tools/level-presets.js` from
`attest --levels`): −15 dB RMS over the first 200 ms, never a clean peak above
−1 dBFS (Snare Tactics' rule: −15 dB over 150 ms). Short, peaky sets
(Rototoms, Jazz Toms, Studio Toms) are held lower by the peak rule, as in the
snare's bank.

## 5. Gates (all clear, 2026-12-15)

- `attest` (bench, `test/bench.cpp`): **75 checks**. Tuning 0.000 cents on six
  drums at three rates; the pair where it was solved; DECAY on time (2.8 %);
  bigger drums ring longer; latency 95.00 samples; the heads' physics above;
  STRIKE, RING, SKIN, WAVE, BODY; SPREAD exact; the kit's levels; STICK, rim
  shot, SHELL, NOISE, BUZZ; rolls and a fill round the kit without clicks; the
  shared chain's checks; 26 presets × 2 drums + 300 random toms bounded; cost
  12.3 % of one core with everything on and long decays.
- `athost` (`test/hosttest.cpp`, the real wrapper): **60 checks** — GM notes
  play the six drums (0.0 cents), note 60 plays TOM, the host tempo reaches the
  echo, all 26 programs load exactly, state and user patches round-trip.
- `atshot` (`test/shoteditor.cpp`, the real panel): **12 checks**, no overlaps,
  nothing cut off, the display draws both layers.
- Beetmachine `beettest` **46 checks** (TOM onset lands exactly where alignment
  puts it; 27 kits; every kit peaks at −1 dBFS within 0.3 dB) and `beetshot`
  (an ATom slot's panel opens, twice, and after emptying and refilling).

`atrender` writes demos of the whole family playing with ATom's toms
(`b\_build\ATom\demos`, mp3s copied to `Downloads\ATom demos`).

## 6. Measured lessons

- **A coupled-mode model does not move the note by itself.** I first wrote that
  a resonant head tuned above the batter makes the note fall. Measured with the
  tension glide off, it does not (the strongest line stays put); what falls is
  the note of heads tuned *alike*, because then both modes carry it and the
  breathing one dies first. The hint and the bench now say what the physics
  does.
- **A spectral check on an inharmonic instrument is not an aliasing check.**
  The snare's aliasing and GRIT probes measure "energy off the harmonics" of a
  steady head; a tom's head is inharmonic by nature, so with the decays frozen
  they read −10 dB of "aliasing" that is the drum. They run on the oscillator
  (SKIN 0) here: −89.9 dB.
- **The shell has to be heard where nothing else is.** At 410 Hz the 12" tom's
  own overtones sit on top of its shell mode, and SHELL 0 → 100 read as 0.7 dB.
  Measured on the oscillator body, it is 56 dB.

## 7. Not done

No landing page, manual, zip or collection re-cut — Peter's call. Not yet heard
by Peter. A per-drum pan inside one instance (one instance is mono until the
echo; in Beetmachine each slot has its own pan).
