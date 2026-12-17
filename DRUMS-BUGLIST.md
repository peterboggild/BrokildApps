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

## 9. Beetmachine: SAVE KIT / LOAD KIT (Peter, 2026-12-12) - AWAITING GO

"i can save Beetmachine patches, but there is no folder for it?" Beetmachine has no save of its own: the SAVE in a
slot is the drum's (Kickstart, Snare Tactics, Hats Off) and writes that one drum to its own folder
(Documents\Brokild patches\Kickstart etc., made at the first save). A whole kit, eight slots, lives only in the DAW
project. Proposed: SAVE KIT / LOAD KIT on Beetmachine's panel, a kit file (each slot's drum and its state, the
levels, outputs and chokes, the BWFX rack) in Documents\Brokild patches\Beetmachine, listed beside the 24 factory
kits. In Tidespor the proposed "user instrument" (Beetmachine with its effects) would cover the chain as well.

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