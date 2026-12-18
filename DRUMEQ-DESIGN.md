# DrumEQ — the acoustic drum channel

Peter's brief (2026-11-20): EQ and compression for each mic of an **acoustic** rock/metal kit — Kick In, Kick Out,
Snare Top, Snare Bottom, Tom 1–3, Hi-hat, Ride, Room, Overheads — each with its own presets and controls, following
common mixing advice. Lightweight. "Quality has to be spectacular." His decisions: **one plug-in with a SOURCE switch**,
**kit linking**, **the kit can be saved** ("once I'm happy with the settings for our drummer's kit, I'd like to save
that"), **Brokild collection**.

Source `vst3-apps/drumeq/plugin/`, built to `C:\Users\peter\b\_build\DrumEQ\{plugin,bench}`. Plugin code `DrEq`,
build id `DE_BUILD_ID` in CMakeLists (bump + re-run `cmake -S . -B`). Native JUCE panel in the drum family's
machine-art parts. Patches `Documents\Brokild patches\DrumEQ\<DRUM>\*.json`, kits `...\DrumEQ\Kits\*.drumkit`.

## Why one plug-in, not eleven and not one-with-eleven-slots

Each mic is its own track. One plug-in processing eleven tracks would need eleven inputs; Ableton gives a plug-in one
stereo input and one stereo sidechain. Eleven plug-ins would be eleven installs for the same engine. So: one plug-in
per track, the SOURCE switch re-labels and re-ranges the bands (BEATER 1.5–9 kHz on a kick, CRACK 1.8–9 kHz on a
snare…) and swaps the presets — and **the kit is shared memory between the instances**, which is what makes them one
instrument.

## The chain (zero latency)

TRIM → POLARITY → GATE (keyed band-pass, hysteresis 4 dB, hold, no look-ahead) → HPF/LPF (off / 12 / 24 dB) →
4 bands (band 1 and 4 shelf or bell) → COMPRESSOR (feed-forward, soft knee, key HPF — fully left = OFF, auto release,
parallel MIX) → TRIM. Every switch crossfades along an S over 10 ms; every knob is smoothed 20 ms. **Neutral is
bit-exact** (bench memcmp, and again through the wrapper).

## The filters — what "spectacular" bought, and the measured traps

Bilinear (cookbook) EQs cramp near Nyquist: a +6 dB bell at 12 kHz at 44.1 kHz is 2.72 dB off its analog curve.
DrumEQ designs above fs/32 with **matched poles** (impulse invariance) and a numerator that matches |H| at DC, Nyquist
and the centre exactly (Vicanek), falling back to a weighted least-squares fit only where the exact match would ask for
a negative |H|²; zeros reflected to minimum phase. Same bell: **0.49 dB**. Measured (bench §1): typical bands ≤ 0.83 dB
at 44.1, 0.78 at 48, 0.25 at 96 kHz; ±18 dB extremes ≤ 1.56 dB; every section stable over 5 rates × the knob range.

Traps, each found by measurement:
* Matched design loses double precision for narrow bands at LOW frequencies (|N|² near DC) → below fs/32 the cookbook
  (exact there).
* A bell's CUT has overdamped poles that impulse invariance places badly near Nyquist (17 dB error) → a cut is the
  inverted BOOST. A high shelf's boost / low shelf's cut put poles above the corner → designed as the opposite and
  inverted.
* The positivity test of the three-point fit: `4·B2·x(1−x)` has x² coefficient −4·B2, so the quadratic is CONVEX when
  B2 < 0. I had the sign backwards and invalid fits went through.
* High-pass: always cookbook. Low-pass: matched up to 0.4 fs, cookbook above (its skirt is past 20 kHz anyway).

## The kit (`src/KitLink.h`)

`Local\BrokildDrumEQKit`, the Proxima-site mechanism cut down: an instance slot (id, drum, heartbeat, stale after
2.5 s) and a DRUM slot per source (seqlock with CAS — two OH tracks cannot tear it) holding the last-changed settings and
preset name, plus a kit GENERATION. Runs on a processor-side 10 Hz timer (works with editors closed).
* **SAVE KIT** (any track) writes every drum a track is on now, plus whatever the last-loaded kit brought.
* **LOAD KIT** writes each drum into its slot stamped with a new generation; every LINKED instance takes its own drum
  if the load carried it. The loading track always takes it.
* A track switched to a drum the kit already has joins the kit's settings; otherwise the drum's STANDARD.
* LINK off: the track ignores kit loads (still publishes, so it is saved).
* An instance that just applied a kit records those values as already published, or it would republish and wipe the
  slot's generation before the other tracks read it.

## Presets (`engine/de_sources.cpp`)

Text (`id=value …`) over each drum's STANDARD, five per drum (55): Kick In STANDARD / ROCK PUNCH / METAL CLICK /
EXTREME CLICK / VINTAGE THUD; snares, toms (shared, each tom keeps its own BODY/BOX), hats, ride, room, OH likewise.
Six factory kits: STANDARD, CLASSIC ROCK, MODERN METAL, EXTREME METAL, VINTAGE ROCK, NATURAL. The bench parses every
one, checks every band sits inside its knob and that no preset equals STANDARD.

## FIND DRUM (`engine/de_find.cpp`)

Captures up to 6 s of the input; energy onsets (5 ms frames, +9 dB over the recent floor, 60 ms apart); a Hann window
from 12 ms after each stroke; magnitude spectra averaged (each stroke normalised); strongest peak in the drum's range,
parabolic in log magnitude. Moves the BODY/THUMP/SUB band there. Bench: kick 52 → 52.1, floor tom 82 → 82.2, rack tom
147 → 147.3, snare 196 → 196.5 Hz (strokes start 4 % sharp and fall back).

## FIND sets the levels (261120.2, BUGLIST 2)

Peter: most drum tracks are recorded quiet, and not in proportion to each other. Chasing the THRESHOLDS down to a quiet
track leaves them at the bottom of their knobs and every preset meaningless, so FIND sets the **INPUT** instead: the
median own hit peaks at **-12 dBFS** (`kTargetPeakDb`) on every track, and the presets' thresholds then mean what they
say. `measureLevels()` (de_find) reads the capture the way the engine does — broadband peak for the trim, the gate's own
detector (key band-pass, 10 ms peak) for the gate — and tells the drum's hits from spill (own = within 12 dB of the
loudest key-band hit). The gate threshold goes between the loudest spill and the quietest hit, its 4 dB hysteresis clear
of the spill. IN widened to -24..+36 dB, OUT to -36..+24. **KEEP TRACK LEVEL**: OUT gives back what IN took, so a mix
already balanced on the faders does not move. Unpitched drums (hats, ride, room, OH) get it as **SET LEVEL**.
Measured: a snare at x0.01 and x0.5 (34 dB apart) trims +27.9 / -6.1 dB and comes out at -9.0 dBFS both times.

## MASTER (261120.2, BUGLIST 1)

Peter: one panel to tune the whole kit instead of eleven. Any LINKED track can be MASTER (one per session; claiming
takes the role). The panel turns blue; the source row picks the drum to EDIT, HOME marks the track's own drum, which it
keeps playing. Editing another drum works on a stand-in processor (`ProxyTag`: parameters and presets only, no kit, no
timer, no audio) that the editor binds its knobs to; the master's 30 Hz tick pushes its changes as EDIT writes and pulls
the slot back when a track or a kit load changed it. Every linked track on that drum takes the edit **into its own
parameters**, so its project state holds it and removing the master changes nothing. The target track shows the master
what it hears (192 log bins + meters; with two tracks on one drum the louder shows) and answers FIND remotely. A drum
with no track can be set up and is saved in the kit. The master's own drum's changes are EDIT writes too, so a second
track on it follows. Block is v2 under a new name (`Local\BrokildDrumEQKit2`). Caveats: host automation on a follower's
parameter overrides the master there; the changes reach the host as the plug-in's own (undo steps, automation if armed).

## Gates

`detest` (bench, 113 checks), `dehost` (wrapper, kit, FIND levels, MASTER across four instances, 51), `deshot` (renders
the panel normal and as MASTER: 97 components, none overlapping or cut, the master's display shows the other track's
sound). Cost: eleven instances, everything on, 3 % of one core.

## Not done (2026-11-20)

Published 2026-11-21 as 261120.2: landing page `vst3-apps/drumeq/`, 8-page manual (`plugin/docs/manual/manual.html`,
gate `plugin/tools/shoot-manual.js`, plates from `deshot`'s renders via `plugin/tools/tojpg.ps1`), zip cut and checked
by `plugin/tools/make-zip.ps1` (release asset), and the fourteenth member of the Brokild Collection. Kick In/Out phase
alignment (needs a delay; polarity only for now). Synthetic test drums only — the presets want a listen on real
multitracks. Ideas waiting for a go: `vst3-apps/drumeq/BUGLIST.md` (LISTEN ALL, an ALL target, auto EQ steps).

## TRANSIENT and the hard-compressed presets (261121.2, BUGLIST 5)

Peter: presets with harder compression, "the snap that modern snares make in metal, pop and other genres", and
transient control. Installed as DrumEQ / Mixalot: Drum 261121.2 (uncommitted, not published).

- **TRANSIENT** (`tran`, `tatk`, `tsus`, APPENDED after OUT so no host parameter or kit value moves), after the
  compressor: it shapes what the compressor left. Detector = a 20 ms sliding maximum of |x| (ripple-free down to 25 Hz,
  so a kick's fundamental does not modulate the gain), then ATTACK = fast rise (0.3 ms) over slow rise (15 ms), SUSTAIN =
  slow fall (300 ms) over fast fall (25 ms), both as dB ratios, so it follows the SHAPE of the hit and not its level.
  Gain = 0.5 x ATTACK x dA (cap 24) + 0.8 x SUSTAIN x dS (cap 30), clamped -30..+12 dB. The detector runs always (no logs),
  so switching on mid-song does not meet a "hit from silence". Measured: a steady tone 40 Hz - 3 kHz at +-100 % is
  changed -109 dB under it; ATTACK +100 % onset +10.0 dB / -100 % -7.4 dB with body and tail untouched; SUSTAIN -100 %
  tail -8.5 dB, +100 % +9.0 dB, onset untouched; the same hit 30 dB quieter shaped within 0.01 dB; on at 0 % is the
  input bit for bit. Panel: the window is 1300 wide (was 1240), OUT moved to the end of the top row, TRANSIENT sits
  beside the COMPRESSOR.
- **The presets, APPENDED** (a kit picks by number): KICK IN **PUNCH**, SNARE TOP **SNAP** and **SMASH** (parallel),
  TOMS **SNAP**, and a factory kit **MODERN PUNCH**. Level-matched by MAKEUP to their drum's STANDARD on hits at -12 dBFS
  peak (where FIND leaves a track): all within 0.5 dB. Measured hit-over-body (first 8 ms against 30-150 ms): PUNCH 8.4
  dB (STANDARD 3.0), SNAP 8.1 (3.1), toms 7.7-9.6 (2.5-3.7); SMASH brings the tail 4 dB up under the hit (-8.5 against
  -12.5). The point that decides the sound: snap comes from the ATTACK WINDOW (10-15 ms), not from threshold + makeup -
  a fast attack flattens the hit.
- **A real bug fixed on the way: a preset reset the track's INPUT and OUTPUT to 0 dB.** FIND sets the INPUT so hits peak
  at -12 dBFS, which is what every preset's thresholds are written for; choosing a preset afterwards threw that away, so
  on a quiet track the compressor and gate of the next preset never reached. Factory and user presets now keep IN and
  OUT (no preset sets either). Kits still carry them (unchanged).
- Kit link: same block (`BrokildDrumEQKit2`); 43 values in a slot that holds 48; a slot from an instance before
  TRANSIENT (40 values) is still read and leaves the transient alone (`kKitValuesV1`, `fromKitValues (p, v, n)`).
- Gates: detest 152 (new [4b] TRANSIENT, [8b] the hard-compressed presets), dehost 54, deshot 19, deshotmx 20.
  Synthetic drums only - the presets want a listen on real multitracks. Manual and landing page not updated yet.

## LISTEN ALL - every drum track at once, per TRACK (261121.3, BUGLIST 3)

Peter: "what do i do to have all the DrumEQ VST3 listen and setup at the same time" - then, mid-build: "when there are
several DrumEQ doing ROOM (kick room L, kick room R, room L and room R, because kicks were recorded separately) - how does
listen work?" That second question changed the design: the kit had ONE slot per drum, so a request for a drum was taken
by ONE track, and a MASTER edit of a drum copied the whole slot - INPUT included - onto every track on it. Four ROOM mics
recorded at four levels need four INPUTs.

- **Kit block v3** (`Local\BrokildDrumEQKit3`; the version is in the name, so an older build in a session keeps its
  own block). Listening is PER TRACK: a session-wide request counter with a drum filter (-1 = every drum); every LINKED
  track it matches listens on its own audio and answers in ITS OWN instance slot, with its DAW track name
  (`updateTrackProperties`). The single-drum FIND from the master uses the same mechanism, so two overhead tracks both
  listen; the drum's answer is the track that heard most.
- **MASTER edits carry a MASK** of the values the master changed (against what it last sent: `proxySent` for a drum it
  edits, `lastPublished` for its own) and the edit's values are kept apart from the slot (`ev[]`, `editMask`), which
  the tracks' own publishes overwrite. A track takes only the masked values and keeps the rest of its own - its INPUT,
  OUTPUT and gate stay its own unless the master moved them. A preset chosen on the master for another drum keeps
  that drum's tracks' trims for the same reason (presets keep IN/OUT since 261121.2).
- **LISTEN ALL** (master only; any other track's button says so): the master's own track listens locally, every other
  linked track by request; KEEP TRACK LEVEL from the master's switch. Each track does what FIND DRUM does. Rows per
  track: done (note, IN change, gate, hits), heard nothing (left as it was), no answer after 15 s (song not playing),
  not linked (left alone). Drums with no track are listed. The table sits on the display (a child of it), CLOSE / UNDO ALL.
- **UNDO ALL**: each track kept what it had before the request and puts back ONLY what a listen sets - INPUT, OUTPUT,
  gate threshold, the band FIND moves - so an edit made after the run stays. One undo per run.
- Measured in dehost (real processors, private block): master on the kick, a snare, an unlinked tom, four ROOM tracks
  recorded at x0.02 / 0.05 / 0.1 / 0.3: six set at once, the tom left alone; the rooms' INPUTs +22.6 / +14.7 / +8.7 /
  -0.9 dB (quietest to loudest 23.5 dB apart = the recording, exactly); the master turns ROOM's HARSH band down -> all
  four take it and each keeps its own INPUT; UNDO ALL -> every track's INPUT and gate back by itself, the later EQ edit
  kept. Gates: detest 152, dehost 70, deshot 21, deshotmx 22 (deshot renders the table with 15 tracks, no text cut).
- Panel: the meters 32 px shorter, LISTEN ALL under FIND DRUM. Not yet: steps 2-4 of BUGLIST 3 (ring, kit balance,
  polarity), the manual and landing page.

## MIXALOT: GUITAR (261121.4) and EXPORT CLEAN on the tracks (261121.5)

**One source, two families.** `engine/de_family.h`: DE_FAMILY 0 = drums (DrumEQ, Mixalot: Drum), 1 = guitars and basses
(Mixalot: Guitar, code `MxGt`, PRODUCT_NAME "Mixalot Guitar", patches `Documents\Brokild patches\Mixalot Guitar`,
shared block `Local\BrokildMixalotGuitar1`, files `.guitarrig` in `Rigs`). The engine, panel, presets machinery, kit
link, LISTEN ALL and tests are the same code; the family picks the SOURCE table (`de_sources.cpp` or
`de_sources_guitar.cpp`, each compiled to nothing in the other family), the words (`DE_PICK (drum, guitar)`), and
SHARE's rules. CMake: `drumeq_setup (TGT BRAND FAMILY)`, a third product from the same function.
- **Eight sounds** in Peter's order, never grown in the middle: CLEAN, CRUNCH, GAIN, FUZZ, ACOUSTIC, BASS CLEAN, BASS
  DRIVE, BASS DISTORTION; each with its own four band names and ranges (LOW/MUD/PRESENCE/SPARKLE, LOW/MUD/BITE/FIZZ,
  CHUG/MUD/PRESENCE/FIZZ, BLOOM/MUD/BITE/FIZZ, BOOM/BOX/STRING/AIR, SUB/MUD/GROWL/CLICK or FIZZ), a STANDARD and four
  presets (40), five factory RIGS. Every preset within 0.9 dB of its sound's STANDARD (MAKEUP), on synthetic parts of
  its own kind at -12 dBFS.
- **SET LEVEL for a part** (`measurePartLevels`): a guitar has no hits to find (a strum rings into the next, a chug is a
  wall - the drum onset finder heard nothing on 7 of 8 parts). 50 ms blocks; the playing = blocks within 30 dB of the
  loudest; its level = the 95th percentile of their peaks; the gate between the quiet playing and the floor between
  parts when there is an 8 dB gap. All eight kinds land within 1.6 dB of -12 dBFS. The panel says "x s played".
- **SHARE** (the drum LINK, off by default: the usual place is one instance on a group bus). Group = the sound (all
  GAIN tracks). A SHARE track's own change is an EDIT for every SHARE track on that sound, masked so INPUT, OUTPUT and
  whatever a listen just set (the gate) stay each track's own; joining takes the group's sound and says so ("took the
  GAIN sound from 2 tracks"). Every guitar track answers LISTEN ALL, SHARE on or off (a level is always the track's own).
  Named groups ("GAIN L/R") not built - the group is the sound.
- A FIND/LISTEN's measured level is never shared as an edit in either family (`listenSetLevel`), also on the master's
  own drum (a second kick-in track keeps its INPUT).
- Gates: ghost (guitar host harness, 84), gshot (22), plus the drum gates.

**EXPORT CLEAN on the tracks (Peter: "every MIXALOT VST3 can only do gain adjustment ... else the drum tracks keep the
EQ, and that won't do").** DrumEQ / Mixalot: Drum / Mixalot: Guitar read the master's switch through a read-only
`mixlink::TrackLink` (`Local\BrokildMixalot3`, no bus slot taken): gain only - INPUT, POLARITY (kept: it is a
correction, not processing) and OUTPUT, every block out by its own 10 ms crossfade. The level: the engine keeps a
running BS.1770 K-weighted comparison of what the track sends against its clean self (gated at -70 dB, ~20 s
average), held while clean and during an offline render; CLEAN adds that trim to OUT. Measured: a SNAP snare and a
MODERN METAL guitar become a plain gain to 3.6e-08 of the peak, applying exactly IN + OUT + trim (+1.34 / -1.76 dB),
0.33 dB RMS from the processed sound; back when the switch goes off or the master goes. The kit line turns violet:
"EXPORT CLEAN: gain only, +1.3 dB keeps its loudness" ("level not matched yet" if it never played processed).
The bus measurement that started it (`bstest --clean`): the buses DO change under CLEAN (guitar/synth/vocal residual as
loud as the bus, drums 2-6 dB under it) - with processed drum tracks feeding the drum bus the switch was hard to hear.
