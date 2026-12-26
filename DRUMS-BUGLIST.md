# The drum family - list (Kickstart, Snare Tactics, Hats Off, Beetmachine)

House rule: things get **collected here** and built in batches when Peter says go.
One list for the four, because most items span them: Beetmachine shows each drum's
OWN panel, so anything done to a drum's panel shows up inside Beetmachine too.

---

## 1. Reskin the three daughter VST3s in the machine style - SHIPPED 2026-09-26 (see below)

Peter, 2026-09-26: "wouldn't it make sense if the three daughter VST3s were styled in the
same way, aesthetically?" Yes - the art for it is already delivered, in `assets/drum-decals/`
(brief: BRIEF.md, delivery note: DELIVERED.md, crop rectangles: manifest.json):

- **Kickstart** = the steam pile-driver: `kickstart-ground.png` (red-lead primer on cast iron),
  `kickstart-nameplate.png` (raised cast-iron letters).
- **Snare Tactics** = military field gear: `snare-tactics-ground.png` (olive drab),
  `snare-tactics-nameplate.png` (white stencil on olive).
- **Hats Off** = the lathe in a cymbal foundry: `hats-off-ground.png` (machine-tool grey-green),
  `hats-off-nameplate.png` (engraved brass).
- **Shared parts**, the same as Beetmachine uses: bakelite knobs (red for DRIVE), the palm HIT
  button, jewel lamps, label tape, the chicken-head selector for stepped choices (ENGINE, KEYS).

How: each drum's panel is native JUCE drawn by its own LookAndFeel (KsLook / StLook / HoLook), so
it is a reskin of an existing layout - the geometry does not move - not a redesign. Beetmachine's
`BeetLook` + `tools/ingest-decals.ps1` are the working pattern to copy (nine-slice for framed parts,
knobs rotated from a pointer-up decal with an amber mark on the scale so the setting stays readable).

Known limits of the delivery, to honour in every panel:
- The switch/button "pressed" drawings are NOT registered with the "up" ones (they jump) - use the
  UP drawing and press it in code. The lamp on/off pairs ARE registered.
- A steel knob skirt over the scale made settings unreadable in Beetmachine - left out there.

Coordinate with whoever owns the drums' trees at the time (another session built them).

## 2. A drive for the whole kit? (question, 2026-09-26)

Peter: "is there a global drive on some kits? I cannot see any such control."
**There isn't one.** Each drum has its own DRIVE section inside its own panel (the four Battlestar
engines IDLE BURN / HYPERDRIVE / RAZOR WING / SUPERNOVA, with DRIVE and COLOUR), and a kit only sets
what each drum's preset sets. Beetmachine itself adds level, pan, chokes and routing, no processing.
Possible addition: a BUS DRIVE on Beetmachine's main mix (one of the same four engines, one knob,
maybe a parallel blend), so a whole kit can be pushed together - the way drums are often crushed as a
bus. Would sit in the header beside MASTER. Awaiting Peter's call.

## 3. Beetmachine: a proper BEETMACHINE nameplate

The delivered plate reads BEET (ordered before the rename). Today the blank enamel plate is lettered
BEETMACHINE in code. Order one plate: "BEETMACHINE in white on a black enamel sign, chipped, four
rivets", same prompt style as BRIEF.md sheet 8.

## 4. Beetmachine: per-slot articulation (idea)

Send Hats Off's closed / pedal / open / bell / edge, or Snare Tactics' snare / rim / cross-stick / clap,
from one slot's choice - so one hi-hat preset can be closed in slot 5 and open in slot 6. Needs the
drum's KEYS on GM KIT; Beetmachine already reads KEYS live.

## 6. Beetmachine: the kits' mix runs hot (found 2026-09-26, rendering the demos) - SHIPPED 260926.9

Fixed 2026-09-27 with a per-kit OUTPUT TRIM on the main mix AFTER the BWFX rack (`beet::kitTrimDb`), so
the kits' bus compressors and saturators are driven exactly as designed and MASTER stays the player's.
Measured by beettest's headroom groove (all eight slots at full velocity): before, -0.5 to +6.7 dBFS;
after, every kit -0.95 to -1.04 dBFS, i.e. level-matched too. The trim is saved with the project; a
project from before it plays at 0 dB exactly as it did. The own outputs are untouched.


At MASTER 0 dB the raw main mix of a kit playing a normal groove peaks ABOVE full scale:
STUDIO 1.76 (+4.9 dBFS, kick + snare + crash together), 909 1.53, TECHNO 1.49, 808 1.41,
BOOM BAP 1.27. Inside a DAW's float mix that is harmless until the master bus, but a user
who bounces or monitors straight out clips. The demos are normalised to -1 dBFS, so they
hide it. Options, Peter's call: bring the kits' own slot levels down ~6 dB (a kit edit,
nothing else moves), or a MASTER default of -6 dB, or a soft ceiling on the mix bus.
Measure with `beetrender` (it prints the gain it had to apply per demo).

## 7. The daughters' type in Beetmachine's style (Peter, 2026-09-26) - SHIPPED 260926.4 (see below)

"remake the fonts in the daughter vst3 to match the very consistent and cool font style in the mother."
Beetmachine uses exactly two faces through `BeetLook::stencil()` = Arial Black and `BeetLook::mono()` =
Consolas bold. The three drums use the system default sans + default monospace, through two helpers
(`sans()` / `mono()`) at the top of each `PluginEditor.cpp`, plus a handful of direct `FontOptions`
calls (7 per drum; the nameplate title is one of them).

Size of the job: SMALL in code, about an hour per drum mostly in checking. Move the two faces into
`machine-art` (`machineart::stencil/mono`) so there is one definition for the family, point each drum's
helpers at them, and fix the direct calls. The real work is fit: Arial Black is much wider than the
default sans, so every label, combo box and value readout has to be re-measured - the snapshot tests
(`ksshot`/`stshot`/`hoshot`) already fail on cut-off text, which is the gate. Then the usual release
(three zips, the Beetmachine Collection re-cut, both houses). Since Beetmachine shows each drum's own
panel, the change shows up inside Beetmachine too - which is the point.

## 8. Recordable pad hits (Peter, 2026-09-26)

"when recording in ableton and clicking the pad to get the different nuances, the hits are not recorded".
Not a user error: a pad click plays the drum directly inside the plug-in (`onHit` -> `uiHit`), and all
three are built with `NEEDS_MIDI_OUTPUT FALSE` / `producesMidi() false`, so no MIDI leaves the plug-in and
Live has nothing to record. Live records what arrives at a track's INPUT, never what a plug-in plays itself.

What the pads do today, and the MIDI that reproduces it:
- Kickstart: distance from centre -> velocity 1.0 at the centre down to 0.3 at the rim. MIDI velocity
  reproduces it exactly.
- Snare Tactics: the head -> ART_SNARE with velocity by distance; the hoop (outer fifth) -> ART_RIM at
  full velocity. With KEYS on GM KIT, note 38 = snare, 40 = rim shot, 37 = cross-stick, 39 = clap.
- Hats Off: the pad picks a continuous STRIKE position (bell -> edge) at fixed velocity 0.9. MIDI only
  reaches the two ends (GM KIT 53 = bell, 49/52/55/57 = edge) plus 42/44/46 closed/pedal/open; anything
  between is the STRIKE knob, i.e. automation, not notes.

Possible build: the pads also SEND the equivalent MIDI note out (`NEEDS_MIDI_OUTPUT TRUE`, note + velocity
per the table above; for Hats Off either the nearest GM note or a STRIKE automation gesture). In Live a
second MIDI track with "MIDI From" set to the drum's track records it. Needs a live check in Live before it
is promised. Beetmachine would need the same for its slot pads. Awaiting Peter's go.

## 5. Beetmachine: the drum's own HIT pad does not choke other slots (known)

The pad inside a drum's panel plays that drum directly, so Beetmachine never sees the hit: no lamp,
no chokes. Beetmachine's own palm button on the slot does both.

---

## 9. Beetmachine: SAVE KIT / LOAD KIT (Peter, 2026-12-12) - BUILT AND INSTALLED 261220.1 (not published)

"i can save Beetmachine patches, but there is no folder for it?" Beetmachine has no save of its own: the SAVE in a
slot is the drum's (Kickstart, Snare Tactics, Hats Off) and writes that one drum to its own folder
(Documents\Brokild patches\Kickstart etc., made at the first save). A whole kit, eight slots, lives only in the DAW
project. Proposed: SAVE KIT / LOAD KIT on Beetmachine's panel, a kit file (each slot's drum and its state, the
levels, outputs and chokes, the BWFX rack) in Documents\Brokild patches\Beetmachine, listed beside the 24 factory
kits. In Tidespor the proposed "user instrument" (Beetmachine with its effects) would cover the chain as well.

**Built 2026-12-20 (GODAW 822, Beetmachine 261220.1, installed in both houses):** SAVE KIT on the panel (beside
BWFX) asks a name (and before replacing one) and writes the whole state - each slot's drum and its state, levels,
pans, outputs, chokes, the kit trim, the BWFX rack - as `Documents\Brokild patches\Beetmachine\<name>.beetkit` (XML,
`app="beetmachine-kit"`). The kit menu lists them under YOUR KITS below the factory kits; loading keeps the player's
notes, note map and master level; the project remembers the kit's name (`userKit`). beettest 52 (6 new: the round trip
is exact). Same build: the Hats Off panel's third row (RING, KRSCHH, TONE; 724 -> 908 px) and Beetmachine's drum
area 908 px (window 1640 x 1228); FREDEDRUMS V2.

## 10. ATom: match a recorded tom (Peter, 2026-12-15: "If i had recording of real toms, could you tune ATom to match?") - FIRST FIT SHIPPED 261216.1

Doable, by measurement and a fit, not by ear: Claude cannot listen, but it can
analyse audio numerically and run the fit.

1. **Recordings wanted:** each tom dry, close-mic'd (no room), 24-bit WAV, one
   hit per file, several velocities, centre and near the edge, a rim shot; the
   drum sizes and, if known, the reso tuning. An overhead take as a bonus.
2. **Measure each hit:** the modes (high-resolution, e.g. matrix pencil on the
   first second): the coupled (0,1) pair's two frequencies, levels and decay
   times; the overtones' ratios, levels and decays; the pitch glide against
   level; the stick's spectrum over the first ms; shell lines; any noise.
3. **Fit ATom's knobs** (TUNE, RESO, BLOOM, DECAY, RING, STRIKE, STICK, SHELL,
   DROP/BEND, SPREAD) by minimising a multi-resolution spectral and band-envelope
   distance to the recordings. This gets the character close with the model as
   it is.
4. **If that is not close enough, the model learns from the drum** rather than
   the knobs: a "measured" set where the overtone ratios, levels and decays come
   from the recording instead of the Bessel table (structurally a new preset
   type, the same modal engine). Limits: nonlinear head behaviour beyond the
   glide, and the mic and room in the recording.
5. Judge: bench numbers against the recording, then Peter's ear.

**A source of recordings already on the music PC (Peter, 2026-12-16):** One Kit
Wonder - Metal in Kontakt 8. Claude can render the toms itself: a small console
host (like athost) plays MIDI into the Kontakt VST3 and writes one WAV per hit
(exact velocities, centre/edge/rim, close tom mics only, overheads/rooms and all
effects off). Kontakt cannot be told to load the kit from outside, so Peter loads
it once and saves (the Tidespor song QUEUE 24 already waits for); Claude lifts
Kontakt's state from it. The same run tests whether Kontakt gives notes outside
Tidespor. Samples are only measured, never shipped. One kit = one drum's character.

**Done 2026-12-16 (ATom and Beetmachine 261216.1, published):** the drummer rendered
the three TAMA Starclassic Bubinga toms of One Kit Wonder - Metal (8 hits each,
ppp..fff) into `MUSIC TIDEJORD/Trommesamples`; `atom/plugin/test/fit.cpp` (atfit)
fits ATom by rendering its engine against each hit (band spectrogram, ring and
attack spectra, fundamental track; evolution strategy over 18 controls). ATom gained
TENSION (the bend follows the energy; default 0 = bit-identical). Results: pitch
track 9 / 13 / 18 cents, bands 2.7-3.2 dB. Preset TAMA SCB, Beetmachine kit
FREDEDRUMS (each tom its own fit). Report "Physics and synthesis of tom drums"
(DTU Science Writer) in `Trommesamples/ATom fit`, sources in `atom/fit-report`.

**Round 2 shipped 2026-12-17 (ATom and Beetmachine 261217.1, published; Peter: "go ahead with the overtone and
attack round"):** OVERTONE (the (1,1) mode in its own right) and HIGHS (the head's dense upper modes as
1-5 kHz band noise), default 0 = bit-identical (162 renders); the fit gained an overtone-peak term and an
attack-balance term. (1,1) now within 0.1 / 2 dB on the rack toms (was 41 / 30 dB too weak), attack 2-4 dB too
dark (was 12-22), pitch 10 / 14 / 20 cents. TAMA SCB and FREDEDRUMS on the round-2 fits. The report covers it.

**Next, awaiting go:**
- 10d. The attack (Peter: where ATom sounds most synthetic). Measured: recorded hits rise over 0.6-1.4 ms and are
  about twice as noisy in the first 20 ms; ATom rises at once. Model the stick as a force pulse whose length falls
  with velocity (filtering every mode), a click of a few ms of shaped noise, a cloud of inharmonic upper modes
  instead of band noise, a bend per mode and energy moving between modes (measure both on the recordings first),
  and the (1,1) ratio per drum (recorded 1.56 / 1.59 / 1.63, ATom 1.546; TOM 3's (1,1) is 12 dB too strong).
  GO 2026-12-17 (round 3, ATom 261217.2). Measured on the recordings first:
  - the high band (>1 kHz) peaks 1-1.75 ms after the onset on TOM 1/2, 1.75-3.5 ms on TOM 3 (later on soft hits),
    and is 20 dB down some 5 ms after its peak; ATom's click peaked at once and died in 0.35 ms. -> CONTACT (stick
    contact time, shorter on harder hits: swells every mode in, softens the upper modes, click = noise burst).
  - the early 1-4 kHz is noise: flatness 0.42-0.57 (white noise 0.55), and no line repeats between hits (detail
    correlation 0.05-0.26). A cloud of discrete upper modes is NOT what the drum does; HIGHS stays band noise.
  - the (1,1) is a doublet on TOM 1 (1.546/1.566) and TOM 3 (1.603/1.652), ~3 beats a second -> SPLIT; it sits at
    1.556 / 1.586 / 1.628 x the note -> OT TUNE.
  - the (1,1) bends about 1.35 x as far (in cents) as the note on TOM 1 and 2 -> OT BEND.
  - no sign of energy moving into the (1,1) on harder hits ((1,1)-(0,1) at 20 ms does not rise with velocity):
    mode coupling NOT modelled.
  SHIPPED as ATom / Beetmachine 261217.2: CONTACT, SPLIT, OT TUNE, OT BEND (default 0, the 26 other presets
  sample-identical); atfit gains a first-15-ms term (0.5 ms bins, >1 kHz and <300 Hz). Round 3 fits: distance
  6.78/7.38/8.62 -> 6.11/6.16/8.07, first 15 ms 9.8/9.5/12.2 -> 7.8/7.5/9.4 dB, pitch 9/14/20 cents. Contacts
  1.47/0.35/2.44 ms: a longer smooth contact matches the burst timing but softens the 2-3x overtones more than the
  recorded drum (TOM 2: 3 ms gives first-15-ms 6.4 dB but peaks 8.1 vs 5.7) -> the real contact rises more sharply
  or the stick bounces. Not yet: that sharper / bouncing contact, and placing the upper overtones per drum.
- 10e. The hit's noise is too bright (Peter, 2026-12-17, round 3: "Are the initial hit noise on round 3 slightly
  brighter than the recorded?"; and "Sound is very close though"). Measured, first 10 ms above 1 kHz, spectral
  centroid recorded / round 3 at velocity 31, 63, 95, 127: TOM 1 3.0/5.1, 3.5/4.1, 5.2/3.7, 4.7/3.5 kHz; TOM 2
  2.4/3.7, 3.4/3.9, 4.4/3.4, 4.6/3.8; TOM 3 2.7/7.8, 4.0/6.8, 4.7/6.5, 4.5/6.2. So: too bright on soft hits and on
  all of TOM 3, slightly dark on hard rack-tom hits. The recording brightens with the hit; ATom does not (on TOM 1
  it even darkens). Why: the contact burst is white noise above 1.2 kHz with no top roll-off, the same for every
  hit, and the fit's attack term looks only at 1-4 kHz, never above. Fix: low-pass the burst by its own contact
  (a longer, softer contact is a darker one, corner ~ 1/tau_c), and give the fit a 5-20 kHz-against-1-5 kHz term
  over the first 10 ms; refit. SHIPPED 261217.4 (round 3b): noise top = 8 kHz ms / contact x (hit/0.5)^0.8,
  on the click and HIGHS; the noise now brightens with the hit (TOM 2: -17 dB soft to 0 hard; recorded -17 to -4).
- 10f. The drum's two tones (Peter, 2026-12-17: "I hear the two tones of the skins slightly more clearly in the
  recordings"). Measured: not the two heads - neither the recordings nor ATom has a second head tone within 35 dB
  of the note (0.6-1.5 x). The second tone is the (1,1) overtone, and in the recordings it OUTLASTS the note: its
  level against the note rises as the drum rings (TOM 1 fff -31 dB at 50-150 ms to -16 dB at 0.7-1.3 s; TOM 1 mf
  -17 to -9.5; TOM 2 -27 to -19; TOM 3 -21 to -17), so late in the ring both are heard. In round 3 it falls (TOM 1
  fff -24 to -26, TOM 2 -24 to -25, TOM 3 -20 to -20, mf down to -24..-28) and is too strong at 150-350 ms on the
  rack toms (-13..-16 against -22..-26). Why: OVERTONE stretches the (1,1)'s decay at most to the head's own,
  while the note (the in-phase pair, a dipole) rings longer than that. Physics: the (1,1) moves no net air, so it
  radiates and loses less than the note and can ring longer. Fix: let the overtone's decay go past the note's (an
  OT RING control, or OVERTONE's range extended so 100 % rings ~2x the note), and give the fit the (1,1)-against-
  the-note level in four time windows (50-150, 150-350, 350-700, 700-1300 ms); refit. SHIPPED 261217.4: OVERTONE's
  top end rings up to 2.5 x the note; late in the ring -18/-23/-16 dB against the note (recorded -15/-22/-12).
- 10c. Kick and snare of the same kit (Kickstart, Snare Tactics), into FREDEDRUMS.

## 11. ATom: a SIMPLE and an ADVANCED view, and its CPU (Peter, 2026-12-17) - VIEW SHIPPED 261217.4; quality switch, voices and self-choke AWAITING GO

Peter: "the interface is very complex - would it make sense to have two modes: simple and advanced? ... a drum
sound that has been switched and edited in advanced mode has to stay here to keep its sound intact. If switched
back to simple a warning should state that it will loose some parameters, and should either be overwritten or saved
as a different sound ... im worried about cpu load".

Proposal (Claude): make it a VIEW, not a mode of the engine. SIMPLE shows about a dozen controls (TUNE, TOM/SPREAD,
DECAY, RING, RESO, STRIKE, STICK, ROOM, ATTACK, DRIVE, LEVEL, VELO); ADVANCED shows all 39. Every control keeps
existing in the host and the preset whichever view is showing, so switching never changes the sound and nothing
can be lost - no warning needed. Instead: a lamp in SIMPLE view ("ADVANCED EDITS") lit when any hidden control is
off its default, and a "reset hidden" button (with an undo) for who wants a truly simple sound. If Peter prefers his
version (simple = the hidden controls really reset), the warning dialog he describes is the one to build:
"this sound uses N advanced controls: keep it in advanced / reset them / save a copy first". The view is
remembered per instance and as a global default (Battlestar's settings file pattern). Could become the family's
pattern (Kickstart, Snare Tactics, Hats Off).

CPU, measured 2026-12-17 (a hit every 123 ms round four toms, 48 kHz, best of four): Init 6.7 %, Studio Toms 7.4 %,
808 Toms 2.8 %, Simmons 5.5 %, TAMA SCB 12.4 % of one core. TAMA SCB without the round-3 controls 13.0 % (no
measurable cost: CONTACT acts for ~2 ms, SPLIT is one extra oscillator, OT BEND one exp2 per sample); without
OVERTONE, HIGHS and TENSION too 9.9 % - the cost is how long voices ring, not how many knobs there are. A control
at 0 is skipped in the code. Where the CPU goes: up to six voices x (2 + 9 modes) sines, each a sin() per sample at
4x the host rate. If it matters: (a) the head's modes at 2x instead of 4x (they sit below ~2 kHz; the click and
highs need the 4x), (b) recursive oscillators instead of a sin() per sample, (c) drop a mode once it is below
-100 dB. Each must leave the sound unchanged to the bench's limits.

Fill test (Peter: "measure CPU spike load with an intense high tempo metal fill using all three toms ... look out for
clicks and artefacts. ... Maybe the normal/high resolution can decide whether the low CPU is used"). Harness
b/_build/ATom/ident/spike.cpp: 32nds at 200 BPM, flams at 220 BPM, 64ths at 240 BPM over the three toms; one ATom
(TAMA SCB) and the kit (three AToms, FREDEDRUMS' fits); per-block time at 32-512 samples, median of 7 runs.
- One ATom: mean 7-11 %, worst block 12-18 % of the block's own time. The kit: mean 21-31 %, worst block 31-46 %
  (32-sample blocks the worst). No spikes: worst block is ~1.5 x the mean (it tracks the number of ringing voices).
- No clicks: in no fill does any 0.25 ms bin away from the onsets stand out from its 10 ms surroundings by more than
  10.4 dB (plain noise: 5.4-8.0 dB by chance; an audible click stands out 20 dB+). No clipping in one ATom (peak
  -1.2 dBFS); the kit summed without Beetmachine's trim reached +1.3 dBFS, -5.3 with the FREDEDRUMS trim.
- The real artefact is VOICE STEALING: six voices, the oldest faded over 3 ms. Against every hit ringing out (same
  fill, linear chain), the fills lose 4-6 dB of their ring below 1 kHz: a fast fill sounds drier than the drums.
- From the engine (not yet measured): each hit is its own voice with its own tension glide, so a fast double on one
  tom sounds two pitches at once (the old ring settled, the new one bent up); on a real head the second hit pulls
  the whole head up. Fix: one shared tension per drum, from the energy of all that drum's voices.
- Proposal: a QUALITY switch (Peter's idea; Bus Strip's NORMAL/HIGH is the family precedent): NORMAL = head modes
  at 2x (lower CPU), HIGH = as now; offline renders always HIGH. Spend the saving on more voices (12) so fills ring.
  Listening file: Trommesamples/ATom fit/Fills - CPU and artefact test.mp3.

## 12. Snare Tactics: match a recorded snare, and a SIMPLE / ADVANCED view (Peter, 2026-12-18) - ROUND 9 SHIPPED 261219.4

Peter: "now there is am OKW snare file with 9 hits ... can you a similar optimisation program to adapt the synth to
these hits, and build more controls as necessary, again with advanced controls and basic controls separate like ATom";
the result also goes into the FREDEDRUMS kit with the fitted toms. Recording: `MUSIC TIDEJORD/Trommesamples/OKW snare
(9 hits).wav` (One Kit Wonder - Metal, 44.1 kHz 16-bit stereo, 9 hits 3.077 s apart from -43 to -12 dBFS; velocities not
known, so the fit finds them). Listening files per round in `Trommesamples/Snare fit`.

- Fitter `snare-tactics/plugin/test/fit.cpp` (stfit; built in b/_build/SnareTactics/bench): ATom's atfit for a snare.
  Bands (10 ms, 1 s), the ring 120-620 ms and the early ring at fine resolution, the note's track, the first 40 ms in
  1 ms steps in three bands, brightness of the first 10 ms, (1,1) against the note in three windows. Env: STFIT_START,
  STFIT_DIMS (extra controls), STFIT_SIGMA / STFIT_SIGMIN, STFIT_HITFLOOR (each hit's own floor: its tail counts),
  STFIT_VELS; prints where the band spectrogram misses (band x time).
- Measured on the recording: the note 195 Hz decaying ~190 dB/s; a beating cluster 194/203/214/222 Hz late (two
  heads); a short tone at ~160-175 Hz in the first 30-40 ms; the (1,1) at 306 Hz with a second at 324-336 (the
  snare-side head's); upper tones at 2.19, 2.37, 3.05, 3.84 x the note (a membrane: 2.14, 2.30, 2.92, 3.65), starting
  15-33 dB under the note and decaying 60-150 dB/s (slower than the note); soft hits' wires waking 9-10 ms late and
  peaking at 25-50 ms; the wires within ~5 dB of their peak for ~100 ms on a medium hit, then ~10 dB per 100 ms; the
  three loudest hits struck off-centre (the (1,1) up to +15 dB against the note late); wires ~20 dB under the head.
- New controls (appended, each 0 = the old sound; 540 renders of every preset identical to the published engine):
  RESO, BLOOM (the two heads, ATom's), SIDE (the snare-side head's own overtones, tuned by RESO), OVERTONE, OT TUNE,
  OT RING (the upper overtones' decay against the note), STRETCH (the overtones above the (1,1), a stiff head's), CONTACT
  (ATom's), LAG (soft hits' wires late), HOLD (the wires at full before they decay), REACH (harder hits further out).
- SIMPLE / ADVANCED view, as ATom's: SIMPLE 15 knobs, ADVANCED all 38; hidden-edit lamp, reset, undo; saved with the
  project. Panel 1400 -> 1440 (WAVE and SKIN moved to ERA, CLAP and SPREAD too); Beetmachine 1400 -> 1440 with it
  (it shows the drum's own panel). stshot 16 checks, beetshot all clear.
- Rounds (total distance): 16.8 old controls; 13.5 round 1; 13.4 round 2; 13.15 round 3 (STRETCH). Peter on round 2:
  "the recorded ones have a little more ringing and sizzle after the hit. The synthesized ones are a little muffled
  and honky, and dead (just a little)". Measured on round 3: its overtones 7-18 dB too loud early (the honk), its note
  ringing ~11 dB too long late, its overtones dying a little early. RING sets the overtones' level and their ring
  together, so the fit cannot have quiet early overtones that ring long; and the late energy at 500-800 Hz sits on tones
  the model lacks. The WIRES knob is coarse at the bottom (the fit's 3-4 % is about the recorded balance, 20 dB under
  the head): worth a taper.
- Rounds 4-6: each hit's own floor (STFIT_HITFLOOR=65, so the soft hits' tails count). The honk was the 808 second
  oscillator (1.83 x the note, 383 Hz, 7-9 dB under the note): the fit kept SKIN near half to prop up the note's level.
  SKIN locked at 100 % (pure membrane) from round 5. OT RING now acts on the overtones above the (1,1) only (the (1,1)
  has OVERTONE). MODES: MEMBRANE / MEASURED (a choice in the HEAD section's title bar, ADVANCED only): the measured
  set is nine tones of the recording's medium hits (1.565 (the (1,1)), 1.30, 1.47, 1.65, 1.71, 1.85, 2.39, 3.05,
  3.91 x the note; level at the hit and decay rate each; the note decays 190 dB/s). The evolution strategy stalls near a
  good point, so the fitter has a coordinate polish (STFIT_POLISH=n). Polished: MEMBRANE 12.75 (round 6, the best:
  band 2.7 dB, ring 7.5 dB, pitch 34 cents, brightness 1.0 dB), MEASURED 13.39. Still: the note rings ~10 dB too long
  at 200-260 ms, the (1,1) starts ~10 dB too strong.
- Installed 2026-12-19 (Snare Tactics and Beetmachine 261219.1, both houses; not committed, not published): preset
  Metal Snare (bank FREDEDRUMS, the round-6 fit, levelled to peak -1 dBFS by level-presets.js), the snare of Beetmachine's
  FREDEDRUMS kit (Peter: "these snares should be added to the same preset kit as the ATom toms"; kit trim -5.9 dB,
  re-measured). Gates: sttest 72, sthost 73, stshot 16, beettest 46, beetshot all clear; the 45 older presets render
  identical to the published engine. Not yet: the late pitch cluster (203-221 Hz) needs a richer two-head model (the
  fit keeps its note ringing ~10 dB too long to put energy there); the WIRES knob's taper; landing page, manual, zip.
- Round 8 (2026-12-19; Peter on round 6: "cant you measure the overtone ringing especially in the harder strokes ...
  dying out over 1.2 second or so? They are missing in the synth snares? Also the transients ... look louder in snip").
  Both right. Measured: hard hits fall fast for 0.2-0.3 s, then the note and tones at 217, 304, 328, 427, 489 Hz ring on
  at 25-30 dB/s out to 1.4 s (overall -36 dB at 1.2 s); round 6 was 30-70 dB short there (the head faded out at 1.5 x
  DECAY, ~0.43 s, so nothing could outlast it), and the fitter never looked past 1 s. Round 6's loud hits peaked
  ~13 dB over the recording's against the body (crest 17.5 against 5-11 dB; ATTACK at 100 %, CONTACT 1.5 ms).
  - New controls SETTLE and AT (row 2, a SETTLE section under WIRES; appended, SETTLE 0 = the old sound, the 45 older
    presets still identical): rattling wires damp the heads while the head moves enough to throw them (above AT dB);
    under AT every mode slides to one slow shared rate (the note's, slowed by SETTLE), and the overtones are no longer
    cut off with the note. Tried first and dropped: the damping following the wires' own decay (let go at ~100 ms);
    each mode keeping its own rate (the upper tones still died early).
  - Fitter: 1.5 s of bands; a ring measure (third octaves 100-3150 Hz, five 0.2 s windows 0.45-1.45 s, floored at the
    recording's hiss); a transient measure (the peak of the first 10 ms against the recording's, and its crest over
    3-50 ms). Panel: ADVANCED's KEYS menu moved to the header (SIMPLE keeps it in OUT); dB values of 10 or more
    without a decimal ("-30 dB").
  - Result (fitter dirs r9m0 = round 8, r9m1 = with MEASURED modes, worse): distance 18.6 -> 16.8 on the new measures;
    the ring gap 11.0 -> 6.5 dB, the transient 6.5 -> 2.2 dB (peaks within 1-4 dB); SETTLE 92 %, AT -56 dB, DECAY 379
    ms, ATTACK 32 %. Tones at 195, 304, 427 and 489 Hz now ring on within a few dB of the recording's to 1.4 s; 217 and
    328 Hz (the second head) still die early. Listening file "round 8, settle". Metal Snare now holds round 8
    (levelled: -0.2 dB).
- Round 9 (2026-12-19; Peter on round 8: "the hit itself sound muffled ... rings out too fast, and is a bit dark in the
  hit especially... like a "smack" (acoustic) and a "dock" (synth)"; "in the synth there is 40 db differnce from hit to high
  frequency content, for the recording its more like 25-30 db"). Measured, all right: high end (2-10 kHz) against body
  (100-700 Hz) on the hard hits, recording -17 -9 -4 -12 dB in 0-30 / 30-150 / 150-400 / 400-900 ms, round 8 -21 -19 -15
  -18; in the first 30 ms the recording has a low hump (~120 Hz) and a tone near 160 Hz under the note that round 8 lacked
  by 10-15 dB, while round 8 swept into the note from above (DROP 11.6 st: energy at 250-380 Hz, the "dock"); and no
  source at all at 1-2.5 kHz in the first 30 ms (the membrane modes stop near 800 Hz; the wires start above ~1.1 kHz),
  where the recording has its smack 14-16 dB under the body. A louder stick click (tried as CRACK) only raised the peak:
  dropped. A shorter CONTACT did nothing there either.
  - New controls (appended, 0 = the old sound, the 45 older presets still identical): SMACK and LENGTH (HIT): the stick
    excites the head's hundreds of small upper tones, a short rush of 0.7-4 kHz, more on a harder hit; THUMP, LOW (its
    pitch against the note) and LENGTH (a THUMP section in row 2): the air in the shell, a short low tone under the note.
  - Fitter: a balance measure (high end against body per hit in the four windows above, Peter's own measure), weighted
    2; ring weighted 2. DROP went to 0 by itself once SMACK gave the attack its top (the fit had used the sweep for
    brightness).
  - Panel 1440 -> 1640 (row 1 HIT gains SMACK and LENGTH; row 2 gains THUMP); Beetmachine 1440 -> 1640 with it.
  - Result (fitter dir r13h = round 9): the first 10 ms within 1-5 dB of the recording in every band; DROP 0; hard hits
    -51 dB at 1.3 s against -44 (round 8 -60); SMACK 68 %, 120 ms; THUMP small (3 %, ~80 Hz). Still: 400-1000 Hz 4-8 dB
    too strong from 10 to 250 ms (the head's mid tones), and the high end 2-5 dB short at 30-150 ms on the hardest hits.
    Listening file "round 9, smack". Metal Snare holds round 9 (levelled: -0.2 dB).
  - Peter on round 9 (2026-12-19): "sounds like a real snare, but a slightly different one. The original has a bit
    more whack to it, a slight more compression. But its very good work." Next round: whack and compression (the fit's
    COMP is 12 %; the 400-1000 Hz tones and the early body balance above).
  - 261219.4 (2026-12-19), fault Peter found: switching Beetmachine's kit away from FREDEDRUMS and back gave "a loud
    hooting sound ... and then Beetmachine crashed". SETTLE's slower decay was a correction applied every 32 samples apart
    from the head's own decay; under a preset with another head (SKIN 0) the head stopped decaying but the correction
    kept raising it, and the voice never ended. Now the decay is set every 32 samples and applied where the head decays
    (it cannot grow), a voice cannot outlive its head after a preset change, and a voice giving a non-number is switched
    off. sttest gained the check (it pinned at full scale before the fix); round 9 and the 45 older presets unchanged.

## 13. Kickstart: match a recorded kick (Peter, 2026-12-19) - ROUND 20 SHIPPED 261219.2

Peter: "please get started on the kick ... Now you know the drill. The kick should be easier, but still - its very
important to get it just right. Please also do as many rounds as you need." Recording: `MUSIC TIDEJORD/Trommesamples/OKW
kicks (10 hits).wav` (24-bit mono 44.1 kHz, 8 s: eight hits 1 s apart, -31 to -6 dBFS; the name says 10, the file holds
8). It goes into the FREDEDRUMS kit with the fitted toms and snare. Listening files in `Trommesamples/Kick fit`.

- Fitter `kickstart/plugin/test/kfit.cpp` (kfit; built in b/_build/Kickstart/bench, the old build folder pointed at the
  removed VS Community and was set aside): the snare fitter's search (evolution strategy + coordinate polish, velocities
  fitted), with a kick's measures: fine bands under 250 Hz and third octaves above (10 ms, 0.8 s), the ring 100-600 ms at
  20-400 Hz and the hit 0-80 ms at 20-2000 Hz, the low end's log-frequency centroid in five windows (the pitch fall), the
  first 40 ms in 1 ms steps in four bands, beater against body (2-10 kHz against 30-200 Hz) at 0-10, 10-40, 40-150 ms,
  and the transient. Identity check `b/_build/Kickstart/ident` (ksident): the 31 published presets x 3 velocities.
- Measured on the recording: the body starts at 67-78 Hz on hard hits and settles near 57 Hz, with head tones at ~98,
  108, 121, 135, 148 Hz; the beater 2-8 kHz much stronger on hard hits; a two-stage decay (the body and its tones fall
  ~150 dB/s, then ring on at ~25 dB/s out to 0.8 s); and THE SNARE BESIDE THE KICK: a 2-10 kHz rush falling 100-150
  dB/s from ~22 dB under the beater, and tones at 306, 337, 360, 404, 430, 478, 508, 622, 897-989, 1201 Hz (the snare's
  own: (1,1) 304, 427 ...) - its wires buzz and its heads ring when the kick hits.
- New controls (appended, 0 = the old sound; the 31 presets identical): KIT: SNARE, TUNE, DECAY, TONE (the sympathetic
  snare: wires 2-6 kHz and twelve head tones, a millisecond after the hit); BODY: RING and AT (the snare's SETTLE: under
  AT the body and the head's modes slide to one slow rate).
- Rounds: Studio Kick 30.2; round 1 (existing controls) 15.0 (ROOM 73 % carried the space; body cut short); round 2
  (+ snare) 13.5 but the snare's decay ran to its 50 ms minimum (used as more click); round 3 (snare 200-1500 ms) 14.2.
- Rounds 4-6 (RING, then RING with a steady late rate - CURVE had kept steepening the fall after the ring slowed it -
  and SECOND, INTERVAL, LENGTH: a second body tone above PITCH, for the two-headed drum's two modes): 13.9, 13.9, 13.8 -
  a plateau. The fit kept PITCH near 40-44 Hz with a 100 ms DECAY and ROOM ~72 %. Found why: the "low end" measure was a
  log-frequency centroid, and harmonics of a lower note fake the right average; the recording's strongest late tone is
  57 Hz inside a dense cluster 45-145 Hz, where the synth was 25-30 dB short at 57 Hz. Added a low-end shape measure
  (1/6 octaves 25-200 Hz in 0-50, 50-200, 200-600 ms, each against its own top), weight 1.
- Rounds 7-12: the fit still went back to ~40 Hz. Looking inside: with ROOM off the late window had no body at all -
  ROOM was making the whole tail, and its short delay lines comb the low end (the 45/71 Hz pair around a notch at the
  fundamental). The recording's late low end is a CLUSTER that recurs on every hit (~46-50, 57, 68-71, 93-100, 108,
  122, 133, 149, 171, 205, 220, 240, 262 Hz): the shell and the front head ringing on. New controls: SHELL and LENGTH
  (that measured cluster, relative to PITCH, ringing on), LOW CUT under ROOM (what the room hears: the air without the
  boom; 0 = as before), SNAP (HIT: the beater louder and brighter on a hard hit - recorded, the beater against the body
  in the first 10 ms runs from -25 dB on the softest hit to -8 dB on the hardest; the synth was -22 to -19).
  Round 12: distance 18.6 (from 30.2 for Studio Kick); PITCH 51.6 Hz, sweep 9 st over 17 ms, DECAY 100 ms with RING 82 %
  from -15 dB, SHELL 47 %, ROOM 61 % with LOW CUT 18 %, the snare 15 %, SNAP 38 %. Hard hits within ~3 dB of the
  recording in every band and time window; the beater balance within 2-3 dB on hits 4-8. Listening file "round 12".
- Panel: 1120 -> 1640 wide, SIMPLE / ADVANCED as ATom's and Snare Tactics' (SIMPLE: PITCH SWEEP BEND DECAY, CLICK TONE,
  ROOM SNARE, DRIVE, COMP, LEVEL VELO + KEY TRACK); ksshot checks both views, the hidden-edit lamp and the project.
- Round 13 (the shell cluster extended to 14 tones, 81-460 % of PITCH) 18.6; round 14 (its high tones halved)
  18.25, the best. Preset METAL KICK (bank FREDEDRUMS, appended after Clean Sub): the round-14 controls, DRIVE and
  GRIT off, levelled once to -1 dBFS peak (LEVEL -5.3). FREDEDRUMS's kick is now METAL KICK; the kit's trim was
  re-measured -6.6 -> -5.5 dB (beettest: every kit within 0.3 dB of -1 dBFS).
- Kickstart 261219.1 + Beetmachine 261219.5 installed in both houses (build ids in the installed files). Gates:
  kstest 53 (new: a ringing Metal Kick, 3 s under 808 Boom, then back: falls, never wakes up - the snare's 261219.4
  fault), kshost 48 (32 programs load exactly), ksshot 8, ksident 93 renders 0 differ, beettest 46, beetshot clear.
  Listening file "round 14". Not committed, not published.
- Peter on round 14 (2026-12-19, entry 749): on the loudest hits the recording's hit is "more complex in time, nearly
  splitting", falls off like noise with an even spectrum, where Kickstart combs and sounds dry and dead. Measured on
  hits 5-7 (`feat.py`, scratch): recorded, the top (>1 kHz) swells for 4-6 ms in two peaks 1-2 ms apart and falls
  ~1 dB/ms, flat 300 Hz-6 kHz (tonal lines 9.5 dB over the local mean, noise ~9; bumps 0.7-1.3 dB); Kickstart's was a
  spike at 0 ms (+19 dB in the first 2 ms), a 1.3 kHz click sine and the four-line ROOM ringing as a comb (lines 17.7 dB,
  bumps 3.4 dB, tail flatness 0.21 against 0.42-0.48).
- New controls, all 0 = the old sound (ksident 93 renders 0 differ): BURST (a flat noise that swells to PEAK ms and falls
  over LENGTH, low cut BRIGHT 100 Hz-2 kHz, its own noise, follows the beater's velocity and SNAP), DIFFUSE (three input
  allpasses on the room, and a dense eight-line room blended in by the knob; four lines have too few resonances), PUNCH
  (with velocity cubed: the body's first swing up to x3 fading over 8 ms, the burst longer; not seen by the transient
  shaper). Panel: HIT gets BURST PEAK LENGTH BRIGHT, ERA DIFFUSE, TRANSIENT PUNCH (rows re-split by knob count).
  kfit: a LOUD term (the 3 loudest hits' first 200 ms: >1 kHz and 300-1000 Hz over time, the third-octave shape, tonal
  lines; KFIT_W_LOUD, _SHAPE, _TONAL), a LEVEL term (each hit's 0-50 ms, 0-300 ms and peak against its recording;
  KFIT_W_LEVEL), KFIT_TOPVEL1 (the hardest hit is MIDI 127), KFIT_DUMPVEL.
- Rounds 15-18: the spike, the comb and the shape fixed (round 18: lines 9.9-10.4, bumps 1.3-1.8). Peter on round 18:
  "much better", the two last hits should be louder and a bit more aggressive (entries 751-752), and the last four
  came in pairs (753): the fit had put them at velocity 88, 91, 116, 117 (velocity moves level and brightness together,
  and it kept the brightness). Round 20 (LEVEL term, PUNCH, hardest hit at 127): velocities 88, 101, 117, 127; peaks
  -13.7 -11.6 -8.9 -7.1 against the recording's -14.5 -11.4 -7.9 -6.0; the hard hits' front 9.0/9.7 dB over the next
  50 ms (recorded 9.1/10.3). Peter: "i thinks its good", publish, no fine-tuning (754, 755).
- SHIPPED with Snare Tactics 261219.4 (round 9) and Beetmachine 261219.6 (FREDEDRUMS: Metal Kick round 20, Metal Snare
  round 9, kit trim -4.5 dB): manuals (Kickstart 16 pages, Snare Tactics 18: the view, two pages of new controls each,
  FREDEDRUMS), landing pages, READMEs, release assets, Beetmachine Collection re-cut (58.9 MB). Gates: kstest 53
  (the cost check now turns on every new part: 7.2 % of a core, was 4 %), kshost 48, ksshot 8, ksident 93/0;
  sttest 73 (cost with the new parts 11.8 %), sthost 73, stshot 16; beettest 46, beetshot clear. `kstest --cost` and
  `sttest --cost` print each preset's cost: 808 Short 1.4 %, Metal Kick 6.8 %; 808 Snare 2.1 %, Metal Snare 10.8 %.
  Every added part is skipped at 0, so a plain preset pays only for what it uses.
- ONE DRUM, ONE HIT (Peter, 2026-12-19: "snare using 10% is a bit wild. Make sure it chokes, so that it can never stack";
  "toms and kicks should also not stack"). Snare Tactics 261219.5: a snare, rim shot or cross-stick fades every drum hit
  still ringing over 6 ms under the new attack; a clap only its own (sttest: a Metal Snare roll every 44 ms, never more
  than 1 heard, the last gone 8 ms after; snare + clap 2 heard). Metal Snare 10.8 -> 4.4 % of a core, everything-on
  11.8 -> 5.4 %. ATom 261219.1: a tom chokes itself, 6 ms, the other toms ring on (attest 91: a 16th roll on one tom 1
  heard; round three toms 1 each, 3 in all); its fill cost (every tom ringing) 13.8 %, unchanged by the choke.
  Kickstart: already one kick (two voices, the last fades over 3 ms). Beetmachine 261219.7 carries both; its CHOKED BY
  buttons stay the choke between slots (closed hat cuts open hat). The single-hit identity checks: Snare Tactics 540
  renders 0 differ; ATom 162, 6 differ = TAMA SCB, whose 261217.4 refit postdates the identity copy (the 26 others
  identical). Published with manuals (polyphony and CPU lines), pages, release assets, the collection re-cut.

## 14. Hats Off: match recorded cymbals (Peter, 2026-12-19) - SHIPPED 2026-12-20 (Hats Off and Beetmachine 261220.2)
**Where it ended:** ten presets in the bank FREDEDRUMS (Metal Hat Closed / Half-Open / Open, Metal Ride, Metal Ride Bell,
Metal Crash 1-3, Metal Splash, Metal China), written by `hats-off/plugin/tools/fit-presets.js` from `test/fits/*.txt`;
Beetmachine's FREDEDRUMS V2 plays them (ride in the new slot 9). China 2 dropped, the pedal fitted but not a preset (a
pedal note is an articulation, which a one-sound preset cannot be). Splash is round 6 and Crash 1 round 8, Peter's picks.
- **WASH** (new knob): the wash's level had hung on DENSITY alone, so no fit could make a clean ride or a bell's ping.
  The ride bell went from 57 to 43 on the common scale.
- **Compare rounds only with `test/fit-tools/rescore.sh`** (one set of weights, the NEWEST fitter: an older one ignores
  knobs it does not know, and mis-scored the whole WASH round at first).
- **hofit ran on denormals**: a china is over in half a second and the other seven ran 15x slower. Fixed (FTZ/DAZ).
- Still weakest: Crash 3 (45) and the ride bell (43); open hat and crashes ring too long at the top.

- Peter: "could we also do cymbals? (hat, ride, china, crash) - what recordings would you need" (GODAW entry 755);
  "fit the different cymbals and hats with the same engine / parameters" (770); presets per cymbal, not a cymbal set
  inside one Hats Off (778); new knobs only when a request or problem needs one (776).
- What he listens for: the IMPACT (the first tens of ms, at every velocity; 773-774); no ringing tone standing out around
  400-600 Hz (786); smooth noise, not grainy (784-785, 796); not too much energy below 1 kHz.

### The recordings
`Dropbox/MUSIC TIDEJORD/Trommesamples/Cymbal fit/`: One Kit Wonder rendered from Tidespor (song "Hat and Cymbal
Recording", `ui/tests/app/cymbal-render.mjs`), 8 hits each soft to hard, the first at 2.0 s: Hat closed (2.5 s apart),
Hat pedal (2.5), Hat open (3), Hat half-open (3), Hat open pedal closes, Ride bow (10), Ride bell (10), Crash 1/2/3 (8),
Splash (6), China, China 2 (8). Peter's names for the sounds: GODAW entry 769. Listening files ("... - recorded, then
Hats Off (round N).mp3") are in the same folder.

### Engine changes so far (all appended parameters; 0 / the default = the old sound; NOT built as the plug-in, NOT
### published; source committed)
- One drum one hit: a new hit fades the same cymbal's ringing over 6 ms; CHOKE off, open then closed both sound
  (bench 14b).
- DAMP (0-1): without RING AT the top dies sooner from 4 kHz up (pow(4000/f, 1.2 d)).
- RING AT (Hz, 0 = off): with DAMP, the ring time peaks there: t60 x 2^(d (1.5 - L^2)), L = octaves from RING AT
  (2.8x at the peak at DAMP 1, unchanged 1.2 octaves away, a quarter at 2 octaves). `dampFactor` in ho_engine.cpp,
  used by the modes and the wash.
- WASH FROM (Hz, 0 = from max(1.5 kHz, 5 x lowest mode) as before): how low the noise wash reaches.
- MID / MID GAIN (Hz, dB; 0 dB = bypassed bit for bit): a bell in the EQ (SVF band-pass added, Q 1).
- DECAY's top raised 8 s -> 20 s (the recorded crash rings longer than 8 s allowed). Saved values keep their meaning
  (state stores real values); automation lanes' normalised mapping moves.
- Bench (`hotest`) 56 checks ALL CLEAR with all of it. NOT yet checked: the panel (`hoshot`; METAL now 11 knobs:
  ... decay, damp, ringat, washlo, noise; EQ 4: cut, air, mid, midgain), the host test, the manual, presets.

### The fitter: `test/hofit.cpp` (+ `test/fit-tools/`)
- Same search as kfit/stfit (evolution 32/8 then a coordinate polish; 18 threads). Env: HOFIT_ARTIC, LEN, PRESET, START
  (a params.txt), DIMS, SIGMA, SIGMIN, POLISH, TOPVEL1, W_FINE/LEVEL/TONAL/BAND/GRAIN/TONALLOW, FLOOR.
  Args: <wav> <first s> <spacing s> <hits> <outdir> <gens> <dims>. Run past SAC with `b/_build/runsac.sh`.
- Score = spectrogram (21 third-octaves x time windows) + 0.4 impact (0-40 ms, 3 bands) + 2 hit levels + tonal
  + 1 WORST BAND (one band's mean error, first 640 ms and after separately, so early-loud/late-quiet cannot cancel)
  + 3 GRAIN (envelope flicker: slow 2 ms/30 ms at 1.3-5 kHz AND fast 0.3 ms/5 ms at 2-8 kHz; the fast scale is what
  hears TRASH's few-hundred-Hz modulation, which Peter hears as grainy) + 1.5 TONE 300-1000 Hz (lines standing out
  there, only when more than the recording).
- Onsets: the recording's hit is found past what is already ringing (an open hat's tail fooled it before).
- Built in `b/_build/HatsOff/bench2` (bench/ is the older build). Fit folders in `b/_build/HatsOff/fit/`: c1..c1g =
  Crash 1 attempts, r1-<sound> = round 1 of the other eleven, r2-crash1/china/china2, r3-crash1 (stopped, incomplete).
- fit-tools: `ab2listen.js <ab.wav> <out.wav> 8` (recorded hits then the synth's, 16-bit stereo; then
  `vst3-apps/atom/plugin/tools/wav2mp3.js <indir> <outdir>`, file names must start "ATom-"), `ringtime.js <ab.wav> 8 4`
  (time to fall 30 dB per third-octave, recorded | synth), `grain.js` / `grainfast.js` (flicker per band),
  batch1-3.sh (the rounds as run).
- RING term (2026-12-19 night, commit dd5f46b, built in `b/_build/HatsOff/bench3`): seconds for each of 9 bands
  (250 Hz-10 kHz) to fall 30 dB from its peak, loud half of the hits, 10 |log10(synth/recorded)| averaged; weight
  HOFIT_W_RING (2; the ring round used 3). The spectrogram's late windows are few and long, so before it a cymbal
  ringing twice too long or half as long cost almost nothing.
- `fit/status.js` (the list, also `Cymbal fit/STATUS.md`; scores there leave the ring term out so rounds compare),
  `fit/make-listen.sh` (the listening mp3 of every finished fit), batch4.sh (round 2 of the nine), batch5.sh (the
  ring round), batch6.sh (the rides).

### Where each sound stands (2026-12-20 01:45; ring = time to fall 30 dB, recorded vs synth; grain = fast flicker)
Listening round N = fit round rN, except Crash 1 (its rounds 3-4 were trial fits): r3 = round 5, r4 = round 6.
- Crash 1: best round 5 (r3). Rings ~1.9 s everywhere vs the recording's 1.1-1.4 s below 1 kHz, 2.2 s at 2 kHz; the
  ring round (round 6, RING AT held to 1-4 kHz) did not get the shape; grain ~1 dB over at 800-1300 Hz.
- Crash 2: best round 3 (ring round): rings close (2.0-2.6 vs 1.6-3.0 s); grain ~1 dB over at 800-1300 Hz.
- Crash 3: best round 3: still long below 1 kHz (2.3-3.1 vs 1.4-2.1 s); grain +0.6 dB at 800-1300 Hz.
- Splash: best round 3: rings close below 1 kHz, 1-2 kHz 0.5 s short, top long; grain +0.4-0.7 dB at 0.8-2 kHz.
- China: best round 2 on score; round 3/4 ring right (0.5-0.6 s) with grain at or under the recording.
- China 2: round 2 best on score, round 4 rings right (0.8-0.9 s) - listen to both.
- Ride bow, Ride bell: round 3 rang far too short in the middle (the fitter ducked the whole tail with SUSTAIN -0.9 and
  put RING AT low). Round 4 (batch6: RING AT held off, SUSTAIN >= 0) is their best: the bow rings 5.2 s below 500 Hz
  like the recording, still short at 1-2 kHz (3.7/2.2 vs 4.9/4.8 s); the bell rings too LONG below 500 Hz (5.2 vs
  3.7 s), right at 1 kHz, short at 2 kHz. DAMP's plain shape ties the 1-2 kHz ring to the lows: a ride wants a flat ring
  to 2 kHz then a fall (a shelf, not DAMP's slope). Grain +0.4-0.7 dB at 0.8-2 kHz.
- Hats (round 2): closed and pedal ring right (pedal 0.07 s long), grain close; half-open and open ring right but are
  0.4-1 dB grainier above 1.3 kHz. Hat pedal's recorded levels are uneven (the library's round robin).
- Common faults left: the crashes' extra grain at 800-1300 Hz (few modes there beating; WASH FROM low did not cure
  it), and Crash 1/3 ringing too long below 1 kHz. A SMOOTH knob (TRASH leaving the wash unshaken) was tried and made no
  measurable difference on China 2; not added (patch kept as `b/_build/HatsOff/fit/smooth-knob.patch`).

### Next, in order
1. Listen (Peter) and pick per sound; the rides' batch6 result.
2. The crashes' 800-1300 Hz grain and Crash 1/3's low ring: look at the engine (mode density there, the ring law
   below 1 kHz) before more fitting.
3. The IMPACT round for every sound (first 40 ms weighted up, checked per velocity; existing STICK, STRIKE, CHICK,
   ATTACK, VELO; GODAW 774).
4. The hat as one preset (closed, pedal, open, half-open, choke; fit the "open, pedal closes" file), the ride bow +
   bell as one, crashes, splash, chinas: presets in a FREDEDRUMS bank (778); into Beetmachine's FREDEDRUMS kit.
5. Plug-in: panel check (hoshot), host test, manual (new knobs), presets level, then publish Hats Off with Beetmachine.

## 15. Fit to your own sample, inside each drum (Peter, 2026-12-19) - IDEA, AWAITING GO

Peter: drop or load a drum sample on a drum plug-in (Kickstart, Snare Tactics, ATom, Hats Off; Beetmachine per slot), and the
fitter already used for FREDEDRUMS (kfit, stfit, hofit: plain measurement + search, no AI) sets the drum's own knobs to match
it, for one velocity. "One more round", and a FOCUS menu (transient, tone, tail, level). The result is an ordinary patch:
every knob still turns, it plays at every velocity, it costs no sample memory.

What it would take (discussed, not built):
- one shared fitter core (from the three fitters) in the plug-ins, on a background thread at low priority, using fewer cores
  than the computer has, so a DAW that is playing does not drop out; a progress bar and STOP;
- loading a sample: wav/aiff, any rate, mono or stereo, the onset found and the tail trimmed;
- a MATCH readout (how close it got, in plain words) and A/B with the sample; undo to the patch before;
- FOCUS = the fitter's weights (transient = the first 40 ms, tone = the worst band, tail = the late windows);
- LOCK on knobs the user wants kept (the fitter already holds fixed knobs).

The limits to say out loud:
- one sample says nothing about velocity: the fit sets the sound at that velocity and keeps the preset's velocity behaviour;
  two or three hits at different strengths would fit that too;
- library samples are often processed (compressed, EQ'd, room, layered); the engine reaches what a drum does, not what a
  mix does, so some samples will only get close - the readout has to say so rather than pretend;
- the FREDEDRUMS fits got as close as they did partly because new knobs were added along the way (BURST, DIFFUSE, PUNCH, DAMP,
  RING AT) and an ear checked each round; a built-in fitter only has the knobs that exist;
- time: one hit is 8x less work than the eight-hit fits; a kick a minute or two on the music PC, a long cymbal several
  minutes, a few times longer on a 4-8 core laptop.
- rough cost: the shared core about a day, each plug-in's panel half a day, testing; 3-5 days in all.

## SHIPPED

- **Beetmachine 260926.2** (2026-09-26): a slot selected for the SECOND time showed "SLOT n IS EMPTY"
  (Peter, in the host). JUCE's editor destructor does not tell its processor it is gone - the host
  must call `editorBeingDeleted()` first, and inside Beetmachine, Beetmachine is the host. The drum
  kept a dangling "active editor" and refused to make another. Fixed, and `beetshot` now replays a
  DAW session (reopen, preset, kit, empty/refill, state load open and closed, every slot twice).
  Same build: the NOTES readout said CUSTOM over a plain C3 row - the layout is now computed from the
  notes instead of stored.

- **The daughters in the machine style** (2026-09-26, Kickstart 260926.1, Snare Tactics 260926.2, Hats Off
  260926.2, Beetmachine 260926.3). One shared parts set, st3-apps/machine-art/ (ingest.ps1 cuts the art,
  MachineArt.h/.cpp draws it, machine-art.cmake embeds it; refresh-shots.ps1 remakes each drum's page and manual
  images from its panel test). Layout untouched; knobs keep their coloured value arcs; DRIVE red, Hats Off's METAL
  bronze; Kickstart's pad became the palm button, while the snare's and the cymbal's pads kept their drawings
  because WHERE you hit them matters. Beetmachine's private art copy retired - one set for the family.

- **Beetmachine 260926.4** (2026-09-26): an EMPTY card drew "empty bay / costs nothing" on top of its
  greyed-out knobs and note buttons. An empty card now hides its preset row, pad, LEVEL/PAN and M/S and
  centres the text where the knobs were; `beetshot` asserts it (15 controls shown against a live card's 23).
  Released with the manual, the landing page, and the Beetmachine Collection re-cut as FOUR (49 MB).

- **Kickstart 260926.2 + Beetmachine 260926.5** (2026-09-26): Peter's new head-on push buttons
  (`assets/drum-decals/05-buttons.png`, cut by `machine-art/ingest-buttons.ps1`). Unlike the first
  delivery, up and pressed are REGISTERED (checked at ingest: plate masks best at zero shift), so a held
  button now shows the real pressed drawing instead of a sunk-and-darkened up one.
- **Beetmachine 260926.5: the BWFX rack** on the main mix (Peter: a BWFX button on Beetmachine, not
  on the daughters). One machine-style steel button with the teal globe; the STANDARD native panel
  (Rite of Passage's, a port of `BrokildWorldFX/ui/bwfx-rack.js`; Legion carries the same code); five
  macros as host parameters. A slot on its OWN output goes round the rack; a kit load leaves it alone;
  pre-BWFX projects load with the empty rack. beettest 33, beetshot checks the rack opens opaque and draws.
- **SUPERSEDED the same day - drawn pads for the whole family (Kickstart/Snare Tactics/Hats Off 260926.3,
  Beetmachine 260926.6).** Peter: the mushroom buttons were only on two of the four, "it has to be
  consistent", and he likes the zoned pads. One drawing, `machineart::drawPad`, for every pad: kick = cast-iron
  hoop with slotted lugs round a worn coated head; snare = chrome hoop that IS the rim-shot zone (kRimFrom);
  hats = bronze cymbal, lathe grooves, raised bell inside kBellFrom; STOP = glossy red head in a chipped
  yellow ring. Beetmachine's slot pads show the drum in the slot. Mouse zones untouched - only the drawing.
  The palm button and its four PNGs were retired from the kit (05-buttons.png + ingest-buttons.ps1 kept).
- **Beetmachine 260926.7 + Kickstart/Snare Tactics/Hats Off 260926.4** (2026-09-26): (a) 24 kits - fourteen
  new styles; a kit slot can adjust its drum's controls after the preset (`tweaks`, real units, by id) and a
  kit can carry a BWFX rack; loading a kit now SETS the rack (empty for kits without one). (b) The rack is the
  standard web rack (bwfx-rack.js in WebView2), Black Rider's. (c) The family's type: `machineart::stencil` /
  `machineart::mono` (Arial Black / Consolas bold) in all four panels - buttons, value boxes, menus and the
  toggle included. Kit lists in every doc are generated by `beetmachine/plugin/tools/write-kit-docs.js`.
- **Beetmachine demos**: six on the landing page (`test/beetrender.cpp` -> Kickstart's `wav2mp3.js`,
  now with a prefix argument). No hat pattern puts closed and open on the same step - the closed hat
  chokes the open one, so a shared step would silence it the instant it starts.
- **Beetmachine + Hats Off 261220.2, Kickstart / Snare Tactics / ATom 261220.1** (2026-12-20, published): SAVE KIT and
  YOUR KITS, a ninth slot (empty in projects from before it; its controls last in the host's list), FREDEDRUMS V2 (second
  recordings of kick, snare and toms, and the band's cymbals), Hats Off's third row (RING, WASH, KRSCHH, TONE).
- **Beetmachine 261226.1** (2026-12-26; branch `beet-names`, installed on the music PC, NOT published: waits for a go): it tells a host what
  each note plays (`getNameForMidiNoteNumber`: "Kick: Studio Kick", two slots on one note both named), so Spor's drum rows are named and
  coloured by the kit (GODAW entries 1193-1194; checked in the real Spor, ui/tests/app/drumrows.mjs). beettest 58 clear. To do the same when
  wanted: Kickstart, Snare Tactics, Hats Off and ATom on their own.
