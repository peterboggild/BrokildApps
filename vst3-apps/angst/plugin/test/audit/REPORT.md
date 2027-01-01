# Angst 261231.4: the check of every function, control and range

1 January 2027. Nothing in the product was changed. Measured on the shipped engine, the built standalone (real mouse and keyboard, three window sizes) and the built VST3 in a small host. I cannot hear; where an ear must decide, it says so and there is a pair in `listen`.

## (a) Summary

**The instrument is sound.** All 97 parameters change the sound, all 63 factory sounds play at four pitches without clipping, runaway or hanging notes, tuning is within 0.12 cent, and the panel shows what the engine has. I found **9 faults**, 4 of them worth fixing before anything else, and **7 range proposals**, 4 of them clearly better. With the converted values below, the proposals leave all 63 factory sounds as they are: tried in a copy of the engine, including with ATTACK pushed, the difference is more than 60 dB below each sound.

### Faults, heaviest first

**F1. Typing a value with the mouse does not work, and it throws the value away.** The manual says "click its number to type a value". One click on the number does nothing; a double click sets the knob to its default (CUTOFF 340 became 900, VOLUME jumped to 0 dB). All 62 knobs, at every window size. Typing works only with Enter on a focused knob or from the right-click menu.
Place: `Source/ui/ui.html`, `wire()`, lines 658-677. `setPointerCapture` on pointerdown sends click and dblclick to the dial, so `e.target === vl` is never true.
Fix (tried in the running page, works with one and with two clicks): at pointerdown keep `onVl = e.target === vl`; at pointerup, if `onVl && ! moved`, call `typeIn(id)`; in dblclick do nothing if `onVl`.

**F2. Undo forgets sounds.** After about 61 changes of sound (clicking through the bank once) only 5 of 12 undo steps worked; then "That step is no longer kept".
Place: `Source/PluginProcessor.cpp` line 715, `if (undoSounds.size() > 60) undoSounds.clear();`.
Fix: drop only the oldest entry, and keep 130 (the page keeps 60 steps each way).

**F3. The first note with GLIDE slides down from middle C.** With GLIDE 100 ms and MODE RETRIGGER, the first A2 (110 Hz) after loading starts at 189 Hz; with 2 s it starts at 257 Hz. No factory sound shows it (all with GLIDE are LEGATO).
Place: `Source/Engine.cpp`, `lastPitch = 60.0` (lines 549, 2042) used in `trigger()` (line 1940).
Fix (tried): a flag `anyNote`, false at reset; `from = glideOn && anyNote ? lastPitch : note`.

**F4. Saving "AB" silently replaces your sound "A/B".** Both become `AB.json`, and the button says SAVE, not REPLACE. The same happens with any two names that differ only in characters Windows does not allow.
Place: `PluginProcessor.cpp`, `saveUserSound()` (line 356); the page compares names only.
Fix: if the file exists and holds a different name, write to the next free name (`getNonexistentChildFile`).

**F5. A fast LFO does nothing on FEEDBACK and BITE when the knob stands at 0.** The slow LFO does (FEEDBACK: 2.0 dB apart slow, 0.00 fast). Fast multiplies, slow adds.
Place: `Engine.cpp`, `render()`, the lines with `fm[T_FB]` and `fm[T_BITE]` (about 1280), and `biteOn` (about 1088).
Fix (tried: 2.5 dB and 0.46 dB now): `v = clamp(sqrt(p1.fb/3.2) + fm*0.8, 0, 1); p1.fb = p2.fb = v*v*3.2`; `v = clamp(bitePre/1.9 + fm*0.8, 0, 1); bitePre = v*1.9; bitePost = v*1.7`; `biteOn` also true when a fast LFO has BITE as target. No factory sound uses either.

**F6. Switching B BEAT on or off clicks, even with B LEVEL 0.** The sharpest corner in a held note is -94 dB steady, -67 dB when switched on and -13 dB when switched off.
Place: `Engine.cpp`, `postSample()`, `if (guardOn)` (line 1813): the 25 Hz high-pass is cut in and out.
Fix (tried: -77 and -70 dB): let the filter always run and fade its output in and out over 10 ms (`guardW`), set at once when a note starts from silence.

**F7. Typing a value in the host's own parameter list goes wrong.** "50 %" becomes 100 %, "3.64 kHz" becomes 30 Hz, "600 ms" becomes 12 s. 41 of the 47 parameters the host sees do not read their own text back. Only hosts with a text field for parameters show this.
Place: `PluginProcessor.cpp`, `createParameterLayout()` (lines 47-58): no `withValueFromStringFunction`. The five rack macros: `BrokildWorldFX/adapter/bwfx_juce.h` line 196 (shared, so other plug-ins have it too).
Fix: add the function; the law already exists in the page (`parse()` in ui.html): a number, then k, ms, s, %.

**F8 (small). Opening the number field and leaving it changes the value** to the rounded one (341.27 to 341 Hz, 33.3 to 33 %), with an undo step. Place: `typeIn()`, ui.html line 737. Fix: apply only if the text was changed.

**F9 (small). After DELETE the panel still shows the deleted sound's name** and DELETE stays lit. Place: `deleteUserSound()`, line 383. Fix: if the deleted file is the loaded sound, set its kind and file to none, mark it as changed, and send it to the page.

### Range proposals, by worth

All tried in a copy (`test/audit/propose.js` puts them in). "Sure" is how sure I am that it is an improvement.

| | Now | Proposed | Why | Kind | Sure |
|---|---|---|---|---|---|
| **R2 CHOKE** (and its ATTACK mark) | 0-100 %, default 0, effect starts about 50-60 % | 0-100 %, default 0, **amount = square root of the knob** | In eighth notes the sound does not gasp before 60 %. Change per tenth now 0 .3 .4 .6 .9 2.3 3.0 3.2 5.0 6.4 dB; proposed .7 .9 1.2 2.5 2.4 2.4 3.3 4.5 5.4 5.5 | clearly better | 90 % |
| **R1 RESONANCE on THROAT** | 0-100 %, default 25 %, half the change in the first two tenths | same ends and default, **amount = (9^knob - 1) / 8**, THROAT only | Mean of the 5 THROAT sounds, per tenth, now .97 .59 .43 .31 .26 .22 .19 .18 .17 .16; proposed .46 .45 .42 .38 .38 .34 .31 .31 .31 .34 | clearly better | 90 % |
| **R5 GLIDE** | 1 ms to 2 s, equal ratios, default OFF | **5 ms to 2 s**, equal ratios, bottom = OFF, default OFF | Under 15 ms a glide is not heard: now 36 % of the travel, proposed 18 % | clearly better | 90 % |
| **R7 Controllers on two-sided knobs** | 0 falls between CC 63 and 64 (-1 / +1 %) | **CC 64 = exactly 0**: cc <= 64 ? cc/128 : 0.5 + (cc-64)/126 | FILTER ENV, ENV AMOUNT, both LFO AMOUNTs and B FINE can never be set to 0 by a controller | clearly better | 95 % |
| **R4 DIRT, bottom** | RECTIFY, CRUSH, AMP fully in at 10 % | fully in at **25 %** for those three; TUBE, CLIP, FOLD unchanged; ends and default (45 %) unchanged | The first tenth changes 7.6 (RECTIFY), 4.0 (CRUSH), 3.0 dB (AMP), the next ones about 1. Proposed 3.4 2.8 1.3 / 1.8 2.1 1.6 / 1.3 1.3 .9 | better for quiet dirt | 75 % |
| **R3 TUNNEL** (and its ATTACK mark) | half closed after 7.6 s (20 %), 1.4 s (50 %), 0.4 s (100 %) | 0-100 %, default 0, closing speed **4 x knob^2 per second**: 3.1 s (20 %), 0.5 s (50 %), 0.13 s (100 %) | Now it is silent work in any line of eighths even at 100 %. Proposed, the top half reaches eighth notes | taste | 65 % |
| **R6 VOLUME, bottom** | -36 to 0 dB, default 0 | same, but **the lowest place is OFF** (silent) | A volume fader pulled right down should be silent | taste | 65 % |

Everything else: **leave alone.** I had expected to propose a new curve for RESONANCE on SCREAM, because on a test signal its peak grows mostly in the last tenth. In the nine factory sounds that use it the knob works evenly (.2 to .45 dB a tenth, .67 in the last), and the new curve made it worse, so it is withdrawn.

**Where to build them, and the converted factory values**

- **R1** `Engine.cpp` line 951: `tg[C_RES] = ftype == 3 ? (std::pow (9.f, E.gRes) - 1.f) / 8.f : E.gRes;`. Sounds: THROAT SINGER 0.6 -> 0.8; YOI 0.7 -> 0.8588; SURVEILLANCE 0.5 -> 0.7325; HOLLOW CITY 0.7 -> 0.8588; FLATLINE 0.75 -> 0.8856. All THROAT sounds set RESONANCE themselves. (new = ln(1 + 8 old) / ln 9)
- **R2** line 1425: for CHOKE take the square root of `base` and of `dep` before they are blended, so ATTACK's ramp is the same ramp. Sounds (new = old squared): KNUCKLE (ATTACK) 0.6 -> 0.36; PISTON (ATTACK) 0.7 -> 0.49; GRINDHOUSE (ATTACK) 0.75 -> 0.5625; JACKBOOT (ATTACK) 0.5 -> 0.25; BULKHEAD (ATTACK) 0.5 -> 0.25; YOI (ATTACK) 0.5 -> 0.25; GNASH (ATTACK) 0.6 -> 0.36; LARYNX (ATTACK) 0.6 -> 0.36; FERAL (ATTACK) 0.6 -> 0.36; HORNET (ATTACK) 0.6 -> 0.36; RIPTIDE (ATTACK) 0.5 -> 0.25; DEAD WEIGHT (ATTACK) 0.4 -> 0.16; BLUNT (ATTACK) 0.5 -> 0.25; FLOOR (ATTACK) 0.6 -> 0.36; SEISMIC (ATTACK) 0.5 -> 0.25; MONOLITH (ATTACK) 0.6 -> 0.36; DOWNTUNED (ATTACK) 0.7 -> 0.49; SLUDGE (ATTACK) 0.8 -> 0.64; DEEP STATE (ATTACK) 0.5 -> 0.25; CURFEW (ATTACK) 0.6 -> 0.36; HEART RATE (ATTACK) 0.5 -> 0.25; SHORT OF BREATH 0.8 -> 0.64; SHORT OF BREATH (ATTACK) 1 -> 1; FULL ATTACK (ATTACK) 0.8 -> 0.64; RING OF TEETH (ATTACK) 0.6 -> 0.36; SHRAPNEL (ATTACK) 0.6 -> 0.36; DEATH RATTLE (ATTACK) 0.6 -> 0.36; FLATLINE (ATTACK) 0.5 -> 0.25.
- **R3** same place: `f(k) = (sqrt(0.0064 + 20 k^2) - 0.08) / 2.5` on `base` and `dep`, and let this one amount run to 2 instead of 1. Sounds (new = sqrt((1.25 old^2 + 0.08 old) / 4)): COLD STEEL (ATTACK) 0.6 -> 0.3528; OVERPRESSURE (ATTACK) 0.5 -> 0.2969; GNASH (ATTACK) 0.4 -> 0.2408; UNDERTOW (ATTACK) 0.5 -> 0.2969; TAR PIT (ATTACK) 0.7 -> 0.4088; BLUNT (ATTACK) 0.5 -> 0.2969; PRESSURE DROP (ATTACK) 0.6 -> 0.3528; SLUDGE (ATTACK) 0.5 -> 0.2969; VERDICT (ATTACK) 0.7 -> 0.4088; SURVEILLANCE (ATTACK) 0.4 -> 0.2408; HOLLOW CITY (ATTACK) 0.5 -> 0.2969; DEEP STATE (ATTACK) 0.6 -> 0.3528; AFTERMATH (ATTACK) 0.6 -> 0.3528; SHORT OF BREATH (ATTACK) 0.6 -> 0.3528; OUT OF BODY (ATTACK) 0.6 -> 0.3528; TUNNEL VISION 0.6 -> 0.3528; TUNNEL VISION (ATTACK) 1 -> 0.5766; LIGHTS OUT (ATTACK) 0.5 -> 0.2969; FULL ATTACK (ATTACK) 0.5 -> 0.2969; DEATH RATTLE (ATTACK) 0.4 -> 0.2408.
- **R4** lines 973 and 975: `d1 * 10.f` and `d2 * 10.f` become `* (kind >= 3 ? 4.f : 10.f)`. No sound touched. (For all six kinds it would have changed HORNET and AFTERMATH, whose LFO takes DIRT near 0.)
- **R5** table in `Engine.h`; the limit `0.0011f` becomes `0.00501f` in `Engine.cpp` lines 99, 829, 1939, `PluginProcessor.cpp` line 607, and `.0011` in ui.html line 498. No sound touched (they use 30 to 300 ms).
- **R6** `Engine.cpp` line 1575 (`volG = 0` at the bottom), and the text OFF in `formatValue` and ui.html. No sound touched (sounds do not hold VOLUME).
- **R7** `PluginProcessor.cpp` line 189, for parameters whose range is the same on both sides of 0. No sound touched.
- Converted values rounded to 4 places, as listed, still keep all 63 sounds (checked). Run `test/audit/same.js` after building.

### Inconsistencies

- **I1.** The mouse wheel over a list goes against the arrow keys: at A WAVE = PULSE, wheel down gives SAW (up the list), Arrow Down gives FOLD (down the list). Fix: for lists and choices turn the wheel's sign (ui.html line 678).
- **I2.** RELEASE and ENV DECAY show a time that LENGTH stretches by 0.35 to 3: RELEASE 80 ms measures 27, 69 or 208 ms at LENGTH 50 ms, 600 ms, 5 s. Only LENGTH's hint says so. Say it in theirs too.
- **I3.** LENGTH does next to nothing to the loudness when SUSTAIN is 100 %, and nothing says so. Add a line to its hint, as other idle controls have (`nowNote`).
- **I4.** RESONANCE's hint and the manual (page text beside THROAT) say "at the top the filter sings by itself". LADDER and SCREAM do, in tune from 110 Hz to 7 kHz; COMB rings out in about 2 s; THROAT does not. Write "LADDER and SCREAM sing by themselves at the top".
- **I5.** AUX WAVE does nothing with ROLE SYNC, by design, but the hint does not say so.
- **I6.** A double click on a PANIC knob's red number sets it to 0. When F1 is fixed, numbers type and this one resets: let it type as well.

### Taste

- At the smallest window (840 x 588) the small knobs show their numbers only under the mouse. Readable and tidy; but you cannot see values at a glance.
- At 840 wide, INTRUSIVE THOUGHT almost touches its neighbours' names.


## (b) Every parameter

All 97, in the engine's own order. "Used by": how many factory sounds set it, and from where to where.

| Control | Range | Default | Curve | Used by the 63 sounds | Does it work? | The range | Proposal |
|---|---|---|---|---|---|---|---|
| HIT | 0 % to 100 % | 50 % | even | 54: 10 % to 100 % | yes | good | leave |
| WEIGHT | 0 % to 100 % | 60 % | even | 62: 55 % to 100 % | yes | good | leave |
| BITE | 0 % to 100 % | 30 % | even | 59: 15 % to 70 % | yes, even; fast LFO does nothing from 0 (F5) | good | leave |
| DIRT | 0 % to 100 % | 45 % | even | 58: 35 % to 90 % | yes | RECTIFY, CRUSH, AMP: a jump in the first tenth | **R4** |
| MENACE | 0 % to 100 % | 0 % | even | 13: 0 % to 85 % | yes | good | leave |
| CUTOFF | 30 Hz to 18 kHz | 900 Hz | equal ratios | 55: 110 Hz to 5.2 kHz | yes | good; on COMB nothing changes above 9 kHz | leave: nobody tunes a bass comb there |
| RESONANCE | 0 % to 100 % | 25 % | even | 58: 10 % to 92 % | yes; LADDER and SCREAM sing in tune at the top, COMB rings out, THROAT never | THROAT: too much at the bottom | **R1** (THROAT only) |
| LENGTH | 30 ms to 12 s | 600 ms | equal ratios | 60: 160 ms to 5 s | yes; does next to nothing at SUSTAIN 100 % (I3) | good | leave |
| CORE SHAPE | 0 % to 100 % | 0 % | even | 10: 0 % to 100 % | yes | strongest above 60 %; fine | leave |
| CORE OCTAVE | 2 choices | choice 1 | choice | 1 | yes | - | leave |
| A WAVE | 4 choices | choice 1 | choice | 20 | yes | - | leave |
| A SHAPE | 0 % to 100 % | 0 % | even | 18: 0 % to 70 % | yes | good | leave |
| A PITCH | -24 to 24 | 0 | steps | none | yes, exact to 0.02 ct | good | leave |
| A LEVEL | 0 % to 100 % | 100 % | even | 7: 15 % to 100 % | yes | good | leave |
| B WAVE | 4 choices | choice 2 | choice | 35 | yes | - | leave |
| B SHAPE | 0 % to 100 % | 0 % | even | 22: 0 % to 60 % | yes | good | leave |
| B PITCH | -24 to 24 | 0 | steps | 17: -12 to 12 | yes | good | leave |
| B FINE | -50 ct to 50 ct | 0 ct | even | 24: -22 ct to 25 ct | yes | good | **R7** |
| B LEVEL | 0 % to 100 % | 0 % | even | 56: 0 % to 100 % | yes | good | leave |
| B BEAT | 13 choices | choice 1 | choice | 3 | yes; switching clicks (F6) | - | leave |
| UNISON | 1 to 7 | 1 | steps | 22: 1 to 7 | yes, level kept | good | leave |
| UNISON DETUNE | 0 % to 100 % | 30 % | even | 13: 15 % to 60 % | only with UNISON 2+ | good (top: +-57 ct) | leave |
| WIDTH | 0 % to 100 % | 50 % | even | 14: 50 % to 100 % | only with UNISON 2+ | good | leave |
| AUX 1 WAVE | 5 choices | choice 1 | choice | 1 | yes, except with ROLE SYNC (by design, not said) | - | leave |
| AUX 1 INTERVAL | -24 to 36 | 12 | steps | 3: 0 to 19 | yes | good | leave |
| AUX 1 LEVEL | 0 % to 100 % | 0 % | even | 3: 0 % to 45 % | yes | good | leave |
| AUX 1 ROLE | 4 choices | choice 2 | choice | 1 | yes | - | leave |
| AUX 2 WAVE | 5 choices | choice 3 | choice | 1 | yes, except with ROLE SYNC (by design, not said) | - | leave |
| AUX 2 INTERVAL | -24 to 36 | 0 | steps | 3: 0 to 12 | yes | good | leave |
| AUX 2 LEVEL | 0 % to 100 % | 0 % | even | 3: 0 % to 60 % | yes | good | leave |
| AUX 2 ROLE | 4 choices | choice 3 | choice | none | yes | - | leave |
| AUX 3 WAVE | 5 choices | choice 4 | choice | 2 | yes, except with ROLE SYNC (by design, not said) | - | leave |
| AUX 3 INTERVAL | -24 to 36 | 24 | steps | 3: 12 to 24 | yes | good | leave |
| AUX 3 LEVEL | 0 % to 100 % | 0 % | even | 3: 0 % to 30 % | yes | good | leave |
| AUX 3 ROLE | 4 choices | choice 1 | choice | none | yes | - | leave |
| FILTER | 4 choices | choice 1 | choice | 19 | yes | - | leave |
| FILTER ENV | -100 % to +100 % | +45 % | even, centre 0 | 62: -55 % to +75 % | yes | good | **R7** (controller centre) |
| KEY FOLLOW | 0 % to 100 % | 30 % | even | 14: 0 % to 100 % | yes | good | leave |
| DRIVE KIND | 6 choices | choice 1 | choice | 46 | yes | - | leave |
| DRIVE PLACE | 3 choices | choice 2 | choice | 14 | yes | - | leave |
| FEEDBACK | 0 % to 100 % | 0 % | even | 14: 0 % to 85 % | yes; fast LFO does nothing from 0 (F5) | gentle at the bottom, howls at the top: right | leave |
| FB TONE | 0 % to 100 % | 25 % | even | 11: 10 % to 55 % | yes | good | leave |
| SNAP | 0 st to 48 st | 12 st | even | 12: 3 st to 30 st | yes | good | leave |
| SNAP TIME | 4 ms to 250 ms | 30 ms | equal ratios | 13: 10 ms to 200 ms | yes | the short end is fine work, as it should be | leave |
| CRACK | 0 % to 100 % | 40 % | even | 13: 10 % to 90 % | yes: +3 to +60 dB above 2 kHz in the first 12 ms; masked (under 1 dB) in 14 sounds that are bright already | good | leave |
| ATTACK TIME | 0.5 ms to 2 s | 1 ms | equal ratios | 11: 1 ms to 300 ms | yes | first two fifths (under 14 ms) are about the click only: right for a bass | leave |
| SUSTAIN | 0 % to 100 % | 70 % | even | 61: 0 % to 100 % | yes | good | leave |
| RELEASE | 5 ms to 6 s | 80 ms | equal ratios | 53: 40 ms to 1.5 s | yes; stretched x0.35 to x3 by LENGTH (I2) | good | leave |
| ENV ATTACK | 0.5 ms to 2 s | 1 ms | equal ratios | 4: 1 ms to 500 ms | yes | as ATTACK TIME | leave |
| ENV DECAY | 10 ms to 8 s | 250 ms | equal ratios | 34: 80 ms to 3 s | yes; stretched by LENGTH (I2) | good | leave |
| ENV SUSTAIN | 0 % to 100 % | 0 % | even | 17: 0 % to 60 % | yes | good | leave |
| ENV CURVE | 0 % to 100 % | 50 % | even | 7: 20 % to 70 % | yes | good | leave |
| ENV TARGET | 15 choices | choice 1 | choice | 3 | yes | - | leave |
| ENV AMOUNT | -100 % to +100 % | 0 % | even, centre 0 | 3: 0 % to +60 % | yes | good | **R7** |
| LFO 1 RATE | 0.02 Hz to 40 Hz | 2 Hz | equal ratios | 5: 0.08 Hz to 2 Hz | yes, 0.02 Hz to 10 kHz with RANGE | good, as designed | leave |
| LFO 1 SYNC | 21 choices | choice 1 | choice | 16 | yes, 47 to 240 BPM within the measure's 4 ms | - | leave |
| LFO 1 SHAPE | 6 choices | choice 1 | choice | 15 | yes | - | leave |
| LFO 1 TARGET | 15 choices | choice 2 | choice | 53 | yes | - | leave |
| LFO 1 AMOUNT | -100 % to +100 % | 0 % | even, centre 0 | 21: 0 % to +85 % | yes | good | **R7** |
| LFO 1 RANGE | 4 choices | choice 1 | choice | 3 | yes | - | leave |
| LFO 2 RATE | 0.02 Hz to 40 Hz | 0.3 Hz | equal ratios | 11: 0.05 Hz to 6.5 Hz | yes, as LFO 1 | good | leave |
| LFO 2 SYNC | 21 choices | choice 1 | choice | 5 | yes | - | leave |
| LFO 2 SHAPE | 6 choices | choice 1 | choice | 7 | yes | - | leave |
| LFO 2 TARGET | 15 choices | choice 1 | choice | 16 | yes | - | leave |
| LFO 2 AMOUNT | -100 % to +100 % | 0 % | even, centre 0 | 16: 0 % to +50 % | yes | good | **R7** |
| LFO 2 RANGE | 4 choices | choice 1 | choice | 1 | yes | - | leave |
| MODE | 2 choices | choice 1 | choice | 6 | yes | - | leave |
| GLIDE | 1 ms to 2 s | OFF | equal ratios | 6: 1 ms to 300 ms | fault F3 on the first note | the first third is under 13 ms: not heard | **R5** |
| OCTAVE | -3 to 3 | 0 | steps | none | yes | good | leave |
| BEND RANGE | 1 to 24 | 2 | steps | none | yes, exact to 0.04 ct | good | leave |
| VELOCITY | 0 % to 100 % | 30 % | even | 1: 30 % to 60 % | yes: 2.2 dB at 30 %, 10.8 dB at 100 % | good | leave |
| WHEEL | 5 choices | choice 5 | choice | none | yes | - | leave |
| GLUE | 0 % to 100 % | 30 % | even | 5: 30 % to 50 % | yes | good | leave |
| LEVEL | -24 dB to 12 dB | 0 dB | even in dB | 63: -5.13 dB to 7.76 dB | yes | good | leave |
| VOLUME | -36 dB to 0 dB | 0 dB | even in dB | none | yes | bottom is -36 dB, not silent | **R6** |
| FLINCH | 0 % to 100 % | 0 % | even | 2: 0 % to 60 % | yes | good | leave |
| FLINCH ATTACK | 0 % to 100 % | 0 % | even | 24: 0 % to 100 % | yes | good | leave |
| CHOKE | 0 % to 100 % | 0 % | even | 1: 0 % to 80 % | yes | first half nearly empty | **R2** |
| CHOKE ATTACK | 0 % to 100 % | 0 % | even | 27: 0 % to 100 % | yes | as CHOKE | **R2** |
| THROAT | 0 % to 100 % | 0 % | even | 1: 0 % to 85 % | yes | good | leave |
| THROAT ATTACK | 0 % to 100 % | 0 % | even | 16: 0 % to 100 % | yes | good | leave |
| DISSOCIATE | 0 % to 100 % | 0 % | even | 1: 0 % to 70 % | yes | good (pitch grows with the square) | leave |
| DISSOCIATE ATTACK | 0 % to 100 % | 0 % | even | 20: 0 % to 100 % | yes | good | leave |
| TREMOR | 0 % to 100 % | 0 % | even | 2: 0 % to 50 % | yes | good | leave |
| TREMOR ATTACK | 0 % to 100 % | 0 % | even | 24: 0 % to 100 % | yes | good | leave |
| INTRUSIVE THOUGHT | 0 % to 100 % | 0 % | even | 1: 0 % to 60 % | yes | good | leave |
| INTRUSIVE THOUGHT ATTACK | 0 % to 100 % | 0 % | even | 14: 0 % to 100 % | yes | good | leave |
| TUNNEL | 0 % to 100 % | 0 % | even | 1: 0 % to 60 % | yes, on long notes | bottom empty, top too slow for a bass line | **R3** |
| TUNNEL ATTACK | 0 % to 100 % | 0 % | even | 19: 0 % to 100 % | yes | as TUNNEL | **R3** |
| SEIZURE | 0 % to 100 % | 0 % | even | 2: 0 % to 70 % | yes | good | leave |
| SEIZURE ATTACK | 0 % to 100 % | 0 % | even | 24: 0 % to 100 % | yes | good | leave |
| BLACKOUT | 0 % to 100 % | 0 % | even | 1: 0 % to 65 % | yes | good | leave |
| BLACKOUT ATTACK | 0 % to 100 % | 0 % | even | 22: 0 % to 100 % | yes | good | leave |
| ATTACK | OFF to ON | OFF | switch | none | yes | - | leave |
| RISE | 5 ms to 8 s | 150 ms | equal ratios | 1: 150 ms to 600 ms | yes, exact | good | leave |
| CALM | 5 ms to 12 s | 800 ms | equal ratios | 1: 800 ms to 2 s | yes, exact | good | leave |
| CORE TOO | OFF to ON | OFF | switch | none | yes | - | leave |

## (c) Controls and functions

**How I know nothing is missing:** the list was made from the engine's table (97 parameters), from every element in the running page that takes a pointer or a key, from every message the page can send, and from what the VST3 offers a host (47: 41 of Angst, 5 rack macros, Bypass). The four were compared; every parameter has exactly one control, except ATTACK (button and wheel) and the nine ATTACK depths (red mark and number).

| What | How many | Result |
|---|---|---|
| Knobs: drag, fine drag (Shift), wheel, double click = default, arrows, typed ends, units and nonsense | 62 | all pass; clicking the number: F1 |
| Red ATTACK marks: drag mark, drag number | 9 | pass; I6 |
| Lists, buttons and menus of choices, every choice clicked | 25 | pass; wheel direction: I1 |
| Value shown = value in the engine | 97 | pass |
| Hints | 97 | there for every control; I2-I5 |
| Right-click menu (type, this sound's value, default, MIDI learn) | all | pass |
| Values kept when the page is loaded again | 97 random values | pass |
| Window sizes 840 x 588, 1400 x 980, 2800 x 1960 | 3 | no words cut or overlapping, 90 checks each, one failure: F2 |
| List of sounds: all 63 load as named, arrows, past both ends | 63 | pass; VOLUME and BEND RANGE stay, as meant |
| Save, replace, delete (asks SURE?), odd names, long names, other alphabets | - | F4, F9; rest pass |
| Undo, redo, Ctrl+Z, Ctrl+Y | - | values pass; sounds F2 |
| Keys on screen and on the computer keyboard, Z and X | - | pass |
| Pitch and mod wheel, ATTACK, ALL OFF | - | pass; pitch wheel springs back |
| MIDI learn, number shown, Escape | - | pass; R7 |
| BWFX rack opens, Escape closes, saved with a sound | - | pass |
| Settings: 5 skins, TAKES PART, WANDER, SLOW CHANGE, CRACKS, CALM, HINTS, 6 sizes | all | pass |
| Tab from control to control | - | pass; order follows the panel |
| JavaScript errors | - | none |

| In the sound | Result |
|---|---|
| Tuning, notes 12 to 96 | core within 0.12 cent, upper within 0.06 |
| A PITCH, bend (2, 12, 24 st) | within 0.02 and 0.04 cent |
| UNISON, 2 to 7 copies, DETUNE 100 % | centre -0.7 to -1.6 cent, spread +-57: not out of tune |
| Legato, last-note return, pedal, notes off, 16 notes a second, notes 0 to 127 | pass, nothing hangs |
| GLIDE | time right; first note F3 |
| LFO sync at 47, 97, 120, 174.3, 240 BPM | within 4 ms, the measure's own step |
| LENGTH, RISE, CALM | as shown (20 dB down at 0.9 x LENGTH) |
| The bank at 4 pitches | -10.6 to -14.1 dB, peak 0.99 or less, DC -49 dB or less, every tail ends |
| ATTACK | clearly heard in all 63; weakest BLUNT, RIVET, INTRUSION, FIT |
| Knobs thrown and swept by controller in a held note | no zipper noise; switches: F6, DRIVE PLACE -55 dB, UNISON -67 dB |
| 44.1, 88.2, 96 kHz against 48 | harmonics on average 0.02 to 0.8 dB apart (44.1, 88.2), 0.02 (96) |
| 192 kHz | on average 0.1 to 0.8 dB, but SIREN BELOW (a singing filter) 1.9, at most 4.3 |
| CPU at 48 kHz | 1.3 to 3.5 % of one core, 6.5 % at 192 kHz, on a busy PC |
| Latency | 45 samples at 48 kHz, reported to the host |

**Manual and page:** parameter count, latency, window sizes and formats agree with the plug-in. Wrong as built: "click its number to type" (F1) and the singing filter (I4).

## (d) Not tested

- Nothing was judged by ear. The pairs in `listen` are for that, TUNNEL above all.
- No real DAW (Ableton, Reaper): only the standalone and a small JUCE VST3 host. Which hosts let you type a parameter value (F7) I did not check.
- No hardware keyboard or controller: MIDI was sent from programs.
- The rack's own effects were opened and saved, not checked one by one.
- B BEAT's slowest values were checked for working, not for timing over many bars.
- Screen scaling other than this PC's, and a window on two screens.
- F1's fix was tried laid over the running page, F3, F5 and F6 in the copy of the engine; F2, F4, F7, F8 and F9 are read from the code, not tried. R6 and R7 were not built.

Programs: `vst3-apps/angst/plugin/test/audit/` on branch `angst-audit`. Results: `C:\Users\peter\b\_build\Angst\audit`.
