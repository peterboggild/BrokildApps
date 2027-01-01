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

- **R1** `Engine.cpp` line 951: `tg[C_RES] = ftype == 3 ? (std::pow (9.f, E.gRes) - 1.f) / 8.f : E.gRes;`. Sounds: %%THROAT%%. All THROAT sounds set RESONANCE themselves. (new = ln(1 + 8 old) / ln 9)
- **R2** line 1425: for CHOKE take the square root of `base` and of `dep` before they are blended, so ATTACK's ramp is the same ramp. Sounds (new = old squared): %%CHOKE%%.
- **R3** same place: `f(k) = (sqrt(0.0064 + 20 k^2) - 0.08) / 2.5` on `base` and `dep`, and let this one amount run to 2 instead of 1. Sounds (new = sqrt((1.25 old^2 + 0.08 old) / 4)): %%TUNNEL%%.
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
