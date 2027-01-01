# Pocket Dimension: handover

Design and engine: `POCKET-DIMENSION-DESIGN.md` at the root of the repository (section 14 for the engine's calls, 15 for the
plug-in and panel, 16 for the ten dimensions). Panel parts and places: `plugin/docs/PANEL-PARTS.md`. Pictures: `plugin/docs/shots/` (on the PC, branch pocket-page; not in the published tree).

**Version 270101.2**: 270101.1 with the faults of an independent check mended (branch `pocket-audit`, `plugin/test/audit/REPORT.md`) and
some ranges set anew; what and why is in section 17 of the design. Look, movement, names and the hundred sounds at rest are the same:
500 renderings (every sound on nine keys, at its own KINSHIP and at 100, at 44.1, 48 and 96 kHz, and with a song and LAND) are equal to
270101.1's to the last bit. In the plug-in five sounds differ by rounding, 96 dB down (There and Back, Blunt Matter, Meeting Point,
Gradual, Other Order), because BODY PITCH and SOUND LEVEL have other ends; `pdhost opened` therefore names them. The number stands in `CMakeLists.txt` (`PD_BUILD_ID`) and nowhere else in the
sources; the panel shows it at the right, above the knobs.

## The zipper stays
Peter, 2026-12-31: "I love the zipper - please keep that". The zip, its teeth, its pull and the way it opens the pocket stay
exactly as in 261231.1, in look and in behaviour, in every later version. New pictures live inside the opening only. The gate
`node test/uiprobe.js zipper` compares the panel outside the opening with a frozen copy of 261231.1
(`plugin/test/zipper-261231.1/`) at five zips and with notes sounding; do not renew that copy.

## Build
```
cmake -S vst3-apps/pocket-dimension/plugin -B C:/Users/peter/b/_build/PocketDimension/plugin -G "Visual Studio 18 2026" -A x64 -DJUCE_DIR=C:/Users/peter/AudioDev/Projects/BrokildVSTTemplate/external/JUCE
cmake --build C:/Users/peter/b/_build/PocketDimension/plugin --config Release
```
Targets: `PocketDimension_VST3`, `PocketDimension_Standalone`, `pdhost`, `pdpanel`. The engine's bench has its own build
(`plugin/test`, folder `_build/PocketDimension/bench`). New build id: `PD_BUILD_ID` in `CMakeLists.txt`, then configure again.
Run what was built directly; if Windows refuses a program, build it again.

## Gates
| command | what it proves |
|---|---|
| `pdtest` | the engine (118 checks); `pdbreak <n>` puts a fault in (26; 17 to 26 are found by its part `checked`) |
| `pdhost` | the real wrapper (4353 checks; built against the sources of 270101.1 85 of them fail); `pdhost break <n>`, 0, 1, 2 and 9 to 16, must fail |
| `pdvst3` (`plugin/test/vst3host`) | the built .vst3 in a VST3 host: all 129 controllers' targets on MIDI channels 1 and 16 (143 checks); `pdvst3 break` must fail |
| `pdpanel > .../panel-data.json` | makes the panel test's data (for 270101.2 in `_build/PocketDimension/r2`; the tests find it through `PDPANEL_DATA` and `PDGROUPS_DATA`); run it after any change of table or bank |
| `node test/uiprobe.js` | the panel in headless Chrome (2422 checks); `--break` 53 faults, each must be found; `--coming` a changed table |
| `powershell -File tools\live.ps1` | the real standalone on a desktop of its own, muted: page, bridge, bank, a played note, typing with a real mouse, UNDO (32) |
| `... live.ps1 -Editor` | the plug-in's window opened twelve times over one processor, then three at once |
| `... live.ps1 -Load` / `-Memory` | what the panel costs in processor and card / in memory |
| `node test/dance.js check <folder>` | each dance against a real phrase: push, light, stop; one strip of pictures for each |
| `pdhost keep <folder>` / `opened <folder>` | projects between versions: build `pdhost` from an older version's sources with today's `hosttest.cpp`, let it write 120 projects, open them here |
| `pdhost noweb <file.png>` | a machine without WebView2: the window must say what is missing |

`node test/release.js docs/shots/release` makes the plates for page and manual (below). `node test/shots.js <folder>` makes the pictures, `pdpanel groups > .../groups-data.json` and `node test/groups.js <folder>` those of the ten groups, `node tools/make-marks.js` the icon and the name, `node tools/make-parts.js`
PANEL-PARTS.md. `POCKET_USER_DIR` moves sounds, settings and browser data to another folder; all tests use a temporary one.

## How it hangs together
- `Params.h` is the only parameter table. The host sees its 51 `stage` rows, SOUND (the processor's own, not in the table), then the rack's 5 macros; with Bypass 58 (62 is the
  limit).
- **MIDI learn** (`vst3-apps/shared/MidiLearn.h`): `learnIds`, all 124 parameters and the five macros, whether the host sees them or not. One
  controller for each control, any channel, kept in the project, never in a sound. Bank select (0, 32), mod wheel (1), data entry (6,
  38), pedal (64), 98-101, 120-127, pitch wheel and pressure have work of their own: the page gets `learnNo`, says so and goes on waiting.
  Escape or the menu calls it off. Events to the page: `ccmap`, `learnNo`, `macros`.
- **Two engines take turns** (`PluginProcessor.cpp`, `beginChange` / `endChange`): a new sound is written into the one that is
  not heard; the audio thread fades out in 8 ms, changes over in silence, fades in. `engine()` is the one with the present sound.
- A sound is the engine's own line of text without VOLUME, plus the rack. A project holds the parameters, the engine's curves,
  seeds and kept keys, the rack, the MIDI map, the range of the pitch wheel and the name.
- What was heard is a list in the processor (`leave`, `arrive`, `goTo`): each sound is written down again as it is left.
- **Values and places.** `toNorm` / `fromNorm` in `Params.h` and the same two in `ui.html` are the only laws; `Square` is fine near
  nothing. What is typed is read by one rule, `readParam` (host) and `parse` (page): a written unit wins, a bare number is in the unit
  shown. `fromCc` puts a controller at 64 on the middle of a control with two sides.
- **Lines** (`Engine::lineAfter`): bars are counted from where the host says a bar begins, in quarter notes that need not be whole (7/8).
  Being off a line by less than a thousandth of a beat counts as on it, or a loop would land one bar later every other round.
- UNDO of NEW BLOOD and KEEP puts the engine's words for the family back (message `family`). Every `goTo` is answered by `heard`.
- The meter gives no landing line, so the wrapper works it out from two looks at an event (`emitMeter`).
- The page (`Source/ui/ui.html`) is a view: `GEO` places, `PIC` pictures, `skins.js` colours and materials. A parameter no tab
  claims appears under MORE. No frame is drawn when nothing sounds.
- The light in the pocket is drawn by the card (`Source/ui/light.js`): each event's last seconds are a row of numbers, each group
  (`sound.look`, kept with a saved sound) has a form and a light in `skins.js` (`FORMS`, `LIGHTS`, `FAINT`). Without WebGL2 the
  plain ribbon is drawn. The depth is two pictures that cross over in about a second when the group changes.
- BEND of a drawn way: points are kept unbent, as the engine has them, and shown where they act (`out`, `into`).

- **The dimensions** (`fractal.js`, `light.js`, `dance.js`; design section 16). `Fractal.WAYS[group]`: shape, five states between which
  the picture moves, look. `Dance`: `hear (meter)`, `step (now, dt)` gives q, light and play; one small dance for each group.
  `Light.live (group)` is false until its program is there; `Light.open (group)` fetches a book, `""` lets it go. Names:
  `DIMENSIONS` in `skins.js`; the group's own word stays the key everywhere (sounds, saved files).
- Books are made by `node tools/books/make.js` from the same formulas; make them again after any change to `WAYS`.

## What the user sees of it
- Sound window: dimension, its word, the sound's name (ASIMOV Dense PRESSED). In the list the ten columns are the ten dimensions,
  and a last one, YOURS, holds saved sounds.
- Settings (the button with two sliders): HINTS ON/OFF; SIZE 75-200; PITCH WHEEL 2, 7, 12, 24 semitones; PICTURE LIVE/BOOK; SUPER 8
  ON/OFF. HINTS, PICTURE and SUPER 8 are kept for all projects, SIZE too; the pitch wheel's range belongs to the project.
  On a slow card the settings say "LIVE is too slow on this graphics card: BOOK is shown".
- Sounds of one's own: `Documents\Brokild patches\Pocket Dimension`, one .json each. Settings and browser data:
  `%APPDATA%\Brokild\Pocket Dimension`.
- Needs Windows 10 or 11, 64 bit, a host for VST3 (or the standalone), and Microsoft's WebView2 runtime, which Windows 11 has.

## Plates and films
`plugin/docs/shots/release/`, 2800 x 1920: `panel`, `panel-2` (a phrase sounding), `ways`, `engine`, `space`, `keys`, `sounds`, `settings`,
`rack`; `dimension-<name>`, 2720 x 872, the ten. `release/film/<name>.mp4`: the ten dances, six to seven seconds each with their
sound (1360 x 436). The sounds in the films: Near Miss, Giving Way, Brief Ascent, Oblique, Packed, Remainder, Meeting Point, Held
Apart, What Passes, Regular Doubt.

## Measured on Peter's PC (RTX 5070, normal size)
Milliseconds of the card for one picture (30 a second, with SUPER 8 18 a second). BOOK is the same for all: 0.05, with SUPER 8 0.07.

| | LIVE | LIVE + SUPER 8 | at double size |
|---|---|---|---|
| Pullman | 0.18 | 0.20 | 0.53 |
| Liu | 0.21 | 0.23 | 0.61 |
| Abbott | 0.15 | 0.17 | 0.47 |
| Heinlein | 0.21 | 0.23 | 0.54 |
| Asimov | 0.18 | 0.19 | 0.50 |
| Pratchett | 0.14 | 0.16 | 0.39 |
| Carroll | 0.23 | 0.24 | 0.65 |
| Dick | 0.19 | 0.20 | 0.52 |
| Lewis | 0.21 | 0.23 | 0.64 |
| Wells | 0.14 | 0.16 | 0.42 |

The real window with a phrase on Carroll, the costliest; processor in % of ONE core for the whole browser, then the card:

| | processor | card |
|---|---|---|
| at rest | 0.2 | 0, no picture drawn |
| LIVE | 7.7 | 1.0 |
| LIVE + SUPER 8 (the standard) | 6.2 | 0.7 |
| BOOK | 7.6 | 0.7 |
| BOOK + SUPER 8 | 6.2 | 0.5 |

Memory, all of the browser's processes (private MB) and the card (MB): LIVE, one window 290 and 110; after all ten dimensions 330 and 136, the
same after the second and third time through. BOOK 370-440 and 110-165; stepping quickly through all ten for minutes up to 580 and 230,
no more after twelve times through. Three windows: LIVE 660 and 273, BOOK 835 and 325. When the last window closes it is all gone.
WebView2 keeps everything it has served, so `light.js` fetches each sheet of a book once and keeps it packed (20 MB for all ten).

## Not done
Not installed, not in `install-fleet.ps1` or `check-names.js`. Not tried in a DAW. Not tried on a weak graphics card: the change to BOOK
is tested with this card's times made longer, and with no card at all.
