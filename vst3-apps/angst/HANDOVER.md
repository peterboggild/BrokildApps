# Angst: plug-in and panel, as built (build 270101.1)

The sound and its reasons: `ANGST-DESIGN.md` in the root. Peter's order: sound and workflow, then looks; the panel is
drawn by the page itself; any part can still be replaced by a picture (`plugin/docs/PANEL-PARTS.md`).

## What the user sees
A bass synthesiser for one hand and one button. Left: HIT, WEIGHT, BITE, DIRT and the six kinds of dirt. Right: CUTOFF, RESONANCE,
LENGTH, MENACE and the four filters. Between them the sound itself: the solid line is the fundamental, the threads are everything the
dirt adds. Below, nine PANIC knobs; each has a red mark, how far the ATTACK button takes it while it is held. The drawer has five
tabs: KEYBOARD, OSCILLATORS, SHAPE, MOTION, END.

| | |
|---|---|
| Parameters | 98, and the 5 macros of the effect rack |
| Offered to the host | 49: 42 parameters, SOUND (shared/SoundChoice.h), the 5 macros, Bypass. All 103 can be learnt by MIDI |
| Factory sounds | 63: HARD 10, GROWL 10, REESE 6, SUB 6, METAL 6, DREAD 8, PANIC 9, NERVE 8. YOURS holds what is saved. The first is KNUCKLE |
| Skins | BLACK, RED, GREEN, BONE, STEEL. With WANDER on (the way it comes) the panel changes slowly by itself; switching WANDER off goes back to BLACK, and any skin can then be chosen to stay. Loud playing cracks the paint; that too can be switched off |
| Settings | SKINS (skin, wander, how often, which take part, slow, cracks), WINDOW (hints, size 60 to 200 %). Kept for all projects |
| Effect rack | BWFX, twelve effects and three SPECTRA characters, five macros; saved with each sound and project |
| MORPH | One control from the loaded sound to a second one (`../shared/SoundMorph.h`); the second sound belongs to the project |
| Language | English or Danish, in the settings (`Source/ui/da.js`, `../shared/DANISH.md`) |
| Hands | drag; Shift for fine; double click for the default; click any number to type, the red ones too; wheel (in a list it goes the way of the arrow keys); right click for MIDI learn; UNDO and REDO |

**MIDI learn.** Right click any control, choose MIDI learn, move a knob on the controller: the control has a broken line round it and
says MOVE A KNOB until then, and afterwards wears the number, as CC 74. Right click again to forget it; Escape stops the waiting.
Knobs, red ATTACK depths, choices, the ATTACK button and the five macros of the rack all learn. One controller moves one control; learning it a
second time moves it, and the panel says from where. The numbers are kept in the project, not in the sounds, so changing sound keeps
them. Every MIDI channel is heard. Taken already, and the panel says so if one is tried: mod wheel (1), bank (0, 32), data entry (6, 38), pedal
(64), 98 to 101, 120 to 127, the pitch wheel and pressure.

**Needs** Windows 10 or 11, 64 bit; a VST3 host, or the standalone; Microsoft's WebView2 runtime, which Windows 11 has (without it the
window says so and gives the address).
**Folders:** sounds `Documents\Brokild patches\Angst`, one .json each, deleted ones in its `Deleted`; settings `%APPDATA%\Brokild\Angst.settings`; browser data `%APPDATA%\Brokild\Angst`.

## Plates
`plugin/docs/shots/release/`, 2800 x 1960 JPEG, made by `node test/release.js docs/shots/release [name ...]`: `panel` (at rest), `phrase` (sounding),
`attack` (ATTACK held), `skin-black`, `-red`, `-green`, `-bone`, `-steel`, `skin-change` (red running down over black), `cracks`, `oscillators`, `shape`,
`motion`, `end`, `settings`, `settings-window`, `sounds`, `rack`, `midi-learn`; `keyboard` is the lower part only, 2720 x 620.
The curves are the engine's own, for the sound whose name is shown.

## Build
    cmake -S vst3-apps/angst/plugin -B C:/Users/peter/b/_build/Angst/r2/plugin -G "Visual Studio 18 2026" -A x64 -DJUCE_DIR=C:/Users/peter/AudioDev/Projects/BrokildVSTTemplate/external/JUCE
    cmake --build C:/Users/peter/b/_build/Angst/r2/plugin --config Release
The build id is `AN_BUILD_ID` in CMakeLists.txt (configure again after changing it).
`_build/Angst/plugin` is 261231.4 as published; from 270101.1 on `_build/Angst/r2` is used. `ANPANEL_DATA` must name `r2/panel-data.json` for the panel's test,
the plates and the manual.

## Ranges and laws, since the check of 261231.4 (`plugin/test/audit/REPORT.md`)
- RESONANCE on THROAT: amount = (9^knob - 1) / 8; the other filters take the knob as it stands.
- CHOKE: amount = square root of the knob. TUNNEL closes at 4 x knob^2 a second (`panicAmount`; `panicKnob` is the way back for the panel's
  arc). The same laws hold for their ATTACK marks; the ramp of ATTACK moves the amount.
- DIRT: RECTIFY, CRUSH and AMP are fully in at 25 %, TUBE, CLIP and FOLD at 10 %.
- GLIDE 5 ms to 2 s, its lowest place OFF. VOLUME -36 to 0 dB, its lowest place OFF: silent.
- A controller on a knob with two equal sides (FILTER ENV, ENV AMOUNT, both LFO AMOUNTs, B FINE, A PITCH, B PITCH, OCTAVE): 64 is the middle.
- The 53 factory values under these laws were converted; the bank sounds as before, each sound within -60 dB of itself, ATTACK pushed too.
- No code converts files of 261231.4: there were none to keep.

## Wrapper
- A value typed in the host's list is read by `textToValue` (Engine.cpp), the same law as the panel's number field; what is no value gives the default.
- A name saved again replaces the sound of that name; a name that only gives the same FILE name gets a file of its own (`AB (2).json`).
  A sound whose file is gone (deleted, or a project from elsewhere) is kind `none`: it sounds on, marked as changed, DELETE dark.
- Undo keeps 130 whole sounds, the oldest goes first; the page keeps 60 steps each way.
- The host sees the parameters marked `F_STAGE`, the five rack macros and Bypass (49 with SOUND, 62 at most: Ableton Live shows none
  above 64). They come first in the list, in banks of eight chosen for playing. The rest are saved and learnable by MIDI.
- Without a rack the output is the engine's, bit for bit. A change of sound fades out in 8 ms, takes all values at once in
  silence, and fades in.
- The project keeps parameters, rack, MIDI map and the sound's name; never a held ATTACK. VOLUME and BEND RANGE are the
  player's: no sound changes them. Your own sounds: `Documents\Brokild patches\Angst\*.json`; deleting moves to `Deleted`.
- A sound or project from before a parameter existed gets its default; a parameter that is gone (AUX FINE) is passed over.
- `ANGST_USER_DIR` moves sounds, settings and browser data elsewhere (the tests use it).

## Panel (`Source/ui/ui.html`)
- `GEO` places everything, `PIC` names every picture; `docs/PANEL-PARTS.md` is written from them (`node tools/make-parts.js`).
- The drawer is laid out from the engine's table when the page starts. A parameter that is gone leaves no hole; an
  `LFO n ... RANGE` lands beside RATE, an `OSC B ... BEAT` beside B's wave; one that nobody claims appears under MORE.
- Printed values come from the plug-in (`textNow`, `texts` event). Two depend on a neighbour: RATE on a fast RANGE shows
  `lfoHz`, B PITCH with B BEAT on shows x2 or /3. Under SYNC, RATE and RANGE are dimmed and the hint says why. The host's
  own list still writes RATE and B PITCH in their plain units.
- `LIVE_PICS` names the pictures that turn, move or light up; all other pictures are the plate. The opening picture
  (PluginEditor.cpp) has its own two colours and stays black, as does the icon.
- The name, the icon and the opening picture are one drawing (`wordmark`; `node tools/make-marks.js` writes the files).
- PANIC: the red mark on a knob's scale is its ATTACK depth (pull it round, or drag the red number); the thick red arc is how
  far ATTACK has taken it; the red ring round the body says it is at work.
- The `small` class (window under 0.78) hides the values of small and medium knobs until the hand is on them.
- The display (`Source/NerveScope.h`): the solid line is the fundamental fitted to the last two cycles of the output before the
  rack, the threads are what is left, one per moment. Height is compressed a little; the outer lines are the ceiling. In
  silence `StillShape` plays the last note on an engine of its own, out of hearing, once for each change of the settings.

## Skins (`Source/ui/skins.js`, loaded before the page's own script)
- Five tables in `SKINS`: black (the first look, unchanged), red (enamel; danger is amber), green (patina), bone (matt, dark hardware), steel (brushed). Each other table lists only what differs from black. `SKIN_WAYS`: surface, way of arriving, the line in the settings. Nothing else names a colour: drawings ask `ink(name, opacity)`, the style sheet `rgb(var(--k-name) / opacity)`.
- A change: `bake()` draws everything that does not move into one picture per skin; `arrival()` makes one map of arrival times (280 x 196 cells) for the way of the incoming skin; the graphics card compares the map with how far the change has come (`SHADER`). The page takes the same times from `items()`: each name, value, pointer and live drawing puts on the new skin (class `sk-...`) as the front passes it. `settle()` lets a name and its number change in one piece. A fade turns the lettering over where both skins read equally well (`turnOf`).
- 15 pictures a second at 12 s and longer (fade 11), 30 or 60 for shorter ones; the drawing context is given back after it. At rest: no frame, no timer except the single one until the next wandering.
- No WebGL2 or a lost card: `plain()`, a fade by the page. A change can be crossed by another at any moment (layers).
- Cracks: `Skins.hear()` averages the meter over 30 s; above 0.30 they grow 3 % at a time, about 6 minutes at 0.9 until no more come. `crackNet()` finds ways through the free cells only. The next skin starts from them.
- Choices (`Skins.P`: skin, wander, every, part, slow, secs, cracks, hints) go to the plug-in as one text (`{k:"prefs"}`), kept in `Angst.settings` per user; never in a sound, a project or a host parameter. `slow` and `cracks` are null until touched: then Windows' wish for less movement decides. The wheel's job is part of a sound, so it stays on the panel.
- Looking at them: `node test/skinshots.js <folder> [rest|attack|tabs|ways|cracks|settings|sheets|all] [skin ...]`; pictures in `plugin/docs/shots/skins/`. `Skins.hold(0..1)` stops a change at a place.
- What it costs: `tools/live.ps1 -Load -Width 1400` (per cent of one core; needs an otherwise idle PC).

## Memory (Peter's PC, standalone, private MB)
Plug-in 155, the same after 600 sounds and 100 skins. The browser: 380 when opened, 540 to 590 after that, 730 with three windows. The page
itself grows about 0.1 MB for each skin when they are changed every second; at the ordinary length (40 s) it stays where it is.

## Gates
Built programs are run directly. If Windows refuses to start one, build it again and try once more; then note it and go on.

| | |
|---|---|
| `antest` (`quick`) | the engine |
| `anranges` (`break 1` must fail) | the faults and ranges of the check of 261231.4; 16 of its 19 lines fail on that version |
| `anhost` (`anhost break 0..19` must fail) | the wrapper, in a temporary folder; MIDI learn for all 102 |
| `anhost keep <folder>` / `opened <folder>` | projects and own sounds between versions: build `anhost` from the older sources with today's `hosttest.cpp`, let it write 120 of each, open them here |
| `anhost noweb <file.png>` | a PC without WebView2: the window must say what is missing |
| `anvst3` (`anvst3 break` must fail) | the built .vst3 in a real VST3 host: controllers on channels 1 and 16 (`plugin/test/vst3host`, a build of its own) |
| `anpanel > C:/Users/peter/b/_build/Angst/panel-data.json` | feeds the next two; run again after any change of the engine's table |
| `node test/uiprobe.js [section ...]` (`--coming`, `--break [section ...]`) | the panel and the skins; the whole takes about 8 minutes, `--break` about 12 |
| `powershell -File tools/live.ps1` (`-Editor`) | the real standalone, or the plug-in's window opened twelve times and then three at once; on a desktop of its own, muted |
| `powershell -File tools/live.ps1 -Memory` | what it holds in memory after many changes of skin and sound, and with three windows |
| `powershell -File tools/live.ps1 -Load -Width 1400` | what the panel costs at rest, with a note, and in each change |
| `node test/shots.js <folder>`, `node test/skinshots.js <folder>`, `node test/learnshot.js <folder> [skin]` | pictures to look at (the last: every control with its controller number) |

## Page, manual and download
`index.html`, `README.txt`, `app.json`, `img/`, `audio/` and the PDF beside this file. For a new build, in `plugin/`:
`node tools/shoot-plates.js <folder>`, `node tools/make-media.js plates <folder>`, `node tools/stamp-release.js`, `node tools/build-manual.js`,
`tools/make-zip.ps1` and `stamp-release.js` once more. The lists of controls and sounds in the manual come from `anpanel`'s data, the rest
from `docs/manual/manual.html`. In the root: `node tools/sync-site.js`, `node tools/check-links.js`.

The working pictures in `plugin/docs/shots` (`release/` too) are on the PC only, not in the repository: a copy is in
`C:\Users\peter\b\_build\Angst\shots`. The page uses its own, in `img/`.
