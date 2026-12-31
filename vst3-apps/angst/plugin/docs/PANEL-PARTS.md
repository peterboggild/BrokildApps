# Angst: parts of the panel

Written by `node tools/make-parts.js` from `Source/ui/ui.html`; change the table there (`GEO`, `PIC`), not here.

The panel measures **1400 x 980 units**. The window keeps that shape from 0.6 to 2 times, so deliver pictures at **3 times** the size below (PNG, transparent where the part is not).

## 1. Pictures

Each part is drawn by the panel unless `Source/ui/decals/<name>.png` exists; then the picture is stretched to the size given. Any number of them may be replaced, in any order. After adding one: run `cmake -S . -B <build folder>` again, then build.

Fixed by the panel and not part of any picture: all text, the scale marks round the knobs, the red markers, the signal, the lines between the sections (they bend while ATTACK is held), the name (drawn once, for the panel, the icon and the opening picture: `tools/make-marks.js`), the recesses of the choice lists.

| part | w | h | what it is |
|---|---:|---:|---|
| `panel-ground` | 1400 | 980 | The whole panel behind everything: black lacquer under one cold tube. No text, no lines. |
| `display-bezel` | 656 | 368 | Frame and black glass of the central display. The glass starts 5 in from each edge; the signal is drawn on it. |
| `display-gloss` | 656 | 368 | Reflection laid OVER the signal. Mostly transparent. |
| `dial-large-body` | 84 | 84 | Body of the eight main knobs. Does not turn, so the light on it stays put. Round, transparent outside, its own shadow included. |
| `dial-large-pointer` | 84 | 84 | The mark that turns, drawn pointing straight up, same canvas and same centre as the body, all else transparent. |
| `dial-panic-body` | 64 | 64 | As above, for the nine PANIC knobs and the medium knobs in the drawer. |
| `dial-panic-pointer` | 64 | 64 | Its mark. |
| `dial-small-body` | 41 | 41 | As above, for the small knobs. |
| `dial-small-pointer` | 41 | 41 | Its mark. |
| `key-up` | 98 | 28 | A flat key, not pressed. Stretched to every button on the panel (30 to 220 wide), so keep the ends plain. No text. |
| `key-down` | 98 | 28 | The same key chosen or on, lit from behind. Must register exactly with key-up. |
| `attack-up` | 274 | 158 | The ATTACK button at rest, frame included. No text: ATTACK and HOLD are printed over it. |
| `attack-down` | 274 | 158 | The same, pressed. Red light grows over it, inside a border of 17, as the attack rises. |
| `wheel-well` | 30 | 214 | Slot of the two wheels. |
| `wheel-cap` | 24 | 54 | The part of the wheel that moves in it. |
| `key-white` | 32 | 232 | One white piano key. |
| `key-white-down` | 32 | 232 | The same, pressed. |
| `key-black` | 20 | 144 | One black key. |
| `key-black-down` | 20 | 144 | The same, pressed. |

## 2. Places

x and y are the upper left corner. A knob's box holds its scale; its body fills 0.81 of it (large), 0.77 (PANIC, medium) or 0.74 (small), centred; name and value stand below it.

### Always in sight

| part | prints | x | y | w | h |
|---|---|---:|---:|---:|---:|
| `panel-ground` |  | 0 | 0 | 1400 | 980 |
| `wordmark` |  | 36 | 14 | 230 | 48 |
| `sound-prev` |  | 372 | 18 | 30 | 32 |
| `sound-name` |  | 408 | 14 | 512 | 50 |
| `sound-next` |  | 926 | 18 | 30 | 32 |
| `sound-save` |  | 960 | 20 | 60 | 28 |
| `gear` |  | 1024 | 20 | 28 | 28 |
| `bwfx` |  | 1056 | 20 | 64 | 28 |
| `all-off` |  | 1124 | 20 | 68 | 28 |
| `volume` | VOLUME | 1201 | 14 | 42 | 42 |
| `meter` |  | 1253 | 36 | 103 | 26 |
| `display` |  | 372 | 86 | 656 | 368 |
| `hit` | HIT | 70 | 84 | 104 | 104 |
| `weight` | WEIGHT | 214 | 84 | 104 | 104 |
| `bite` | BITE | 70 | 239 | 104 | 104 |
| `dirt` | DIRT | 214 | 239 | 104 | 104 |
| `cutoff` | CUTOFF | 1082 | 84 | 104 | 104 |
| `res` | RESONANCE | 1226 | 84 | 104 | 104 |
| `length` | LENGTH | 1082 | 239 | 104 | 104 |
| `menace` | MENACE | 1226 | 239 | 104 | 104 |
| `drive_kind` | DRIVE KIND | 44 | 396 | 300 | 58 |
| `filt_type` | FILTER | 1056 | 396 | 300 | 58 |
| `panic` |  | 44 | 474 | 1312 | 178 |
| `attack` | ATTACK | 1082 | 482 | 274 | 158 |
| `tabs` |  | 44 | 664 | 700 | 26 |
| `notice` |  | 700 | 670 | 340 | 16 |
| `undo` |  | 1124 | 663 | 62 | 26 |
| `redo` |  | 1192 | 663 | 62 | 26 |
| `build` |  | 1276 | 670 | 80 | 14 |
| `pa_flinch` | FLINCH | 59 | 509 | 84 | 84 |
| `pd_flinch` | FLINCH ATTACK | 103 | 612 | 48 | 19 |
| `pa_choke` | CHOKE | 172 | 509 | 84 | 84 |
| `pd_choke` | CHOKE ATTACK | 216 | 612 | 48 | 19 |
| `pa_throat` | THROAT | 285 | 509 | 84 | 84 |
| `pd_throat` | THROAT ATTACK | 329 | 612 | 48 | 19 |
| `pa_dissociate` | DISSOCIATE | 398 | 509 | 84 | 84 |
| `pd_dissociate` | DISSOCIATE ATTACK | 442 | 612 | 48 | 19 |
| `pa_tremor` | TREMOR | 511 | 509 | 84 | 84 |
| `pd_tremor` | TREMOR ATTACK | 555 | 612 | 48 | 19 |
| `pa_intrusive` | INTRUSIVE THOUGHT | 624 | 509 | 84 | 84 |
| `pd_intrusive` | INTRUSIVE THOUGHT ATTACK | 668 | 612 | 48 | 19 |
| `pa_tunnel` | TUNNEL | 737 | 509 | 84 | 84 |
| `pd_tunnel` | TUNNEL ATTACK | 781 | 612 | 48 | 19 |
| `pa_seizure` | SEIZURE | 850 | 509 | 84 | 84 |
| `pd_seizure` | SEIZURE ATTACK | 894 | 612 | 48 | 19 |
| `pa_blackout` | BLACKOUT | 963 | 509 | 84 | 84 |
| `pd_blackout` | BLACKOUT ATTACK | 1007 | 612 | 48 | 19 |

### KEYBOARD

| part | prints | x | y | w | h |
|---|---|---:|---:|---:|---:|
| `glide` | GLIDE | 145 | 710 | 56 | 56 |
| `octave` | OCTAVE | 227 | 710 | 56 | 56 |
| `velocity` | VELOCITY | 145 | 834 | 56 | 56 |
| `bend_range` | BEND RANGE | 227 | 834 | 56 | 56 |
| `mode` | MODE | 310 | 709 | 102 | 106 |
| `wheel` | WHEEL | 310 | 833 | 102 | 106 |
| `wheel-pitch` |  | 46 | 710 | 30 | 214 |
| `wheel-mod` |  | 88 | 710 | 30 | 214 |
| `keys` |  | 430 | 710 | 926 | 232 |
| `stage` |  | 44 | 704 | 1312 | 262 |

### OSCILLATORS

| part | prints | x | y | w | h |
|---|---|---:|---:|---:|---:|
| `core_shape` | CORE SHAPE | 55.3 | 734 | 56 | 56 |
| `core_oct` | CORE OCTAVE | 122.6 | 733 | 116 | 106 |
| `a_wave` | A WAVE | 282.6 | 733 | 86 | 106 |
| `a_shape` | A SHAPE | 393.9 | 734 | 56 | 56 |
| `a_pitch` | A PITCH | 472.5 | 734 | 56 | 56 |
| `a_level` | A LEVEL | 551.1 | 734 | 56 | 56 |
| `b_wave` | B WAVE | 648.4 | 733 | 86 | 106 |
| `b_beat` | B BEAT | 748.4 | 733 | 92 | 106 |
| `b_shape` | B SHAPE | 865.7 | 734 | 56 | 56 |
| `b_pitch` | B PITCH | 944.3 | 734 | 56 | 56 |
| `b_fine` | B FINE | 1022.9 | 734 | 56 | 56 |
| `b_level` | B LEVEL | 1101.5 | 734 | 56 | 56 |
| `uni_voices` | UNISON | 1210.1 | 734 | 56 | 56 |
| `uni_detune` | UNISON DETUNE | 1288.7 | 734 | 56 | 56 |
| `aux1_wave` | AUX 1 WAVE | 44 | 861 | 94 | 106 |
| `aux1_int` | AUX 1 INTERVAL | 182.8 | 862 | 56 | 56 |
| `aux1_level` | AUX 1 LEVEL | 300.5 | 862 | 56 | 56 |
| `aux1_role` | AUX 1 ROLE | 387.3 | 861 | 60 | 106 |
| `aux2_wave` | AUX 2 WAVE | 491.3 | 861 | 94 | 106 |
| `aux2_int` | AUX 2 INTERVAL | 630.2 | 862 | 56 | 56 |
| `aux2_level` | AUX 2 LEVEL | 747.8 | 862 | 56 | 56 |
| `aux2_role` | AUX 2 ROLE | 834.7 | 861 | 60 | 106 |
| `aux3_wave` | AUX 3 WAVE | 938.7 | 861 | 94 | 106 |
| `aux3_int` | AUX 3 INTERVAL | 1077.5 | 862 | 56 | 56 |
| `aux3_level` | AUX 3 LEVEL | 1195.2 | 862 | 56 | 56 |
| `aux3_role` | AUX 3 ROLE | 1282 | 861 | 60 | 106 |

### SHAPE

| part | prints | x | y | w | h |
|---|---|---:|---:|---:|---:|
| `curve-amp` |  | 44 | 734 | 276 | 86 |
| `amp_attack` | ATTACK TIME | 366.6 | 734 | 56 | 56 |
| `amp_sustain` | SUSTAIN | 467.9 | 734 | 56 | 56 |
| `amp_release` | RELEASE | 569.1 | 734 | 56 | 56 |
| `snap` | SNAP | 704.4 | 734 | 56 | 56 |
| `snap_time` | SNAP TIME | 805.6 | 734 | 56 | 56 |
| `crack` | CRACK | 906.9 | 734 | 56 | 56 |
| `drive_pos` | DRIVE PLACE | 1019.5 | 733 | 120 | 106 |
| `drive_fb` | FEEDBACK | 1176.1 | 734 | 56 | 56 |
| `fb_tone` | FB TONE | 1277.4 | 734 | 56 | 56 |
| `curve-env` |  | 44 | 862 | 276 | 86 |
| `fenv_attack` | ENV ATTACK | 370.1 | 862 | 56 | 56 |
| `fenv_decay` | ENV DECAY | 478.4 | 862 | 56 | 56 |
| `fenv_sustain` | ENV SUSTAIN | 586.7 | 862 | 56 | 56 |
| `fenv_curve` | ENV CURVE | 695 | 862 | 56 | 56 |
| `fenv_amt` | FILTER ENV | 837.3 | 862 | 56 | 56 |
| `keyfollow` | KEY FOLLOW | 945.6 | 862 | 56 | 56 |
| `menv_target` | ENV TARGET | 1061.7 | 861 | 172 | 106 |
| `menv_amt` | ENV AMOUNT | 1273.9 | 862 | 56 | 56 |

### MOTION

| part | prints | x | y | w | h |
|---|---|---:|---:|---:|---:|
| `curve-lfo1` |  | 44 | 735 | 176 | 218 |
| `lfo1_shape` | LFO 1 SHAPE | 244 | 734 | 120 | 124 |
| `lfo1_rate` | LFO 1 RATE | 386 | 738 | 70 | 70 |
| `lfo1_amt` | LFO 1 AMOUNT | 613 | 738 | 70 | 70 |
| `lfo1_sync` | LFO 1 SYNC | 244 | 893 | 120 | 46 |
| `lfo1_target` | LFO 1 TARGET | 390 | 893 | 293 | 46 |
| `lfo1_range` | LFO 1 RANGE | 474 | 734 | 122 | 100 |
| `curve-lfo2` |  | 717 | 735 | 176 | 218 |
| `lfo2_shape` | LFO 2 SHAPE | 917 | 734 | 120 | 124 |
| `lfo2_rate` | LFO 2 RATE | 1059 | 738 | 70 | 70 |
| `lfo2_amt` | LFO 2 AMOUNT | 1286 | 738 | 70 | 70 |
| `lfo2_sync` | LFO 2 SYNC | 917 | 893 | 120 | 46 |
| `lfo2_target` | LFO 2 TARGET | 1063 | 893 | 293 | 46 |
| `lfo2_range` | LFO 2 RANGE | 1147 | 734 | 122 | 100 |

### END

| part | prints | x | y | w | h |
|---|---|---:|---:|---:|---:|
| `width` | WIDTH | 70 | 776 | 70 | 70 |
| `glue` | GLUE | 192 | 776 | 70 | 70 |
| `trim` | LEVEL | 314 | 776 | 70 | 70 |
| `rise` | RISE | 1092 | 776 | 70 | 70 |
| `calm` | CALM | 1186 | 776 | 70 | 70 |
| `curve-end` |  | 448 | 764 | 330 | 140 |
| `curve-attack` |  | 836 | 748 | 226 | 168 |
| `core_too` | CORE TOO | 1282 | 782 | 74 | 60 |
