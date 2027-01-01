# Syre: plug-in and panel, as built (build 270101.1)

The sound and its reasons: `SYRE-DESIGN.md` in the root (Status at the top). The engine is `plugin/Source/Engine.*` and `Parts.h`;
270101.1 changed it for the first time since the panel was built (section "270101.1" below). The panel is drawn by the page itself and is meant to be the final one;
any part can still be replaced by a picture (`plugin/docs/PANEL-PARTS.md`). Installing and pushing are done by the main session.

## For the page (facts, all read from the build)
- **What it is**: an acid bass instrument (one voice, saw or square, one resonant filter, accent and slide) with seven NOTE
  LANES that give each note its own accent, slide, octave, place round the head, distance, drive and filter, and five extras
  (CARRY, GRUDGE, REPLY, BATTERY DRAIN, AFTERIMAGE). VST3 and a standalone program, Windows 10/11, 64-bit.
- **Requirements**: a VST3 host or none (standalone); Microsoft WebView2 runtime (part of Windows 11 and of current
  Windows 10; without it the window says so and gives the link). No installer: the `Syre.vst3` folder goes in
  `C:\Program Files\Common Files\VST3` (Brokild's installer puts it in `...\VST3\Brokild\Brokild collection`).
- **Folders**: sounds and lane sets of your own in `Documents\Brokild patches\Syre` (`Lane sets` inside it; deleted ones
  move to `Deleted`); settings (window size, hints) in `%APPDATA%\Brokild\Syre.settings`; the browser's own data in
  `%APPDATA%\Brokild\Syre`. Nothing is written beside the plug-in.
- **Numbers**: 47 parameters; 31 of them offered to the host for automation, plus SOUND (shared/SoundChoice.h), the rack's five macros and Bypass = 38
  host parameters. 62 factory sounds in six groups: PLAIN 11, DIRTY 11, DEEP 11, WANDERING 10, ANSWERING 9, FALLING APART 10.
  8 factory lane sets. 8 drives (DIRT ENGINE), 4 filters. Lanes of 1 to 32 steps, each with its own length. The Brokild World
  FX rack (12 effects, 3 characters) behind the instrument.
- **MIDI**: notes; keys C-2 to G-2 are marker keys (ACCENT, SLIDE, OCTAVE DOWN, OCTAVE UP, RESTART LANES, HOLD LANES, CLEAN,
  REPLY NOW); pitch wheel; pedal (CC 64) holds. MIDI LEARN on every one of the 46 controls: right-click, MIDI LEARN, move a
  controller. The map is kept with the project and survives a change of sound. The mod wheel (CC 1) does nothing by itself
  and can be learnt; pedal, bank select, parameter-number and channel-mode controllers cannot (the panel says so).
- **What a user sees** (plates in `plugin/docs/shots/release/`, 2800 x 1800 JPEG): a dark copper plate with an etched crest.
  Top: the sound's name with arrows (click it for the list of all 62, a column for each group), DEMO RIFF, UNDO, REDO, HINTS,
  SETTINGS. THE PLAIN INSTRUMENT: WAVE, CUTOFF, RESONANCE, ENV MOD, DECAY, ACCENT, TUNE and the PLAIN lever, which sets
  everything else aside. NOTE LANES: seven strips with their steps, the step now playing, AMOUNT, WILD, a die and a lock for
  each; a strip opens large for drawing, PLACE and DISTANCE open a floor plan seen from above. THE FIVE EXTRAS. TONE AND
  PLAY: SUB, BEYOND, DIRT with its engine, FILTER, NOTE LENGTH, MORE (a drawer with the rest), VOLUME, ALL OFF, BWFX, KEYS.
  Bottom: the eight marker keys and a keyboard. The crest corrodes with what is going on (level, grudge, battery).
  The window can be sized from 60 % to 200 %.
- **Plates**: panel, phrase-running, plain, lanes-accent, lanes-drives, lanes-filters, floor-plan, floor-plan-speakers,
  reply-details, more-drawer, settings, keys-help, sound-list, rack, midi-learn-menu, falling-apart (`node test/shots.js
  docs/shots/release --release`).
- Listening set of the fifty later sounds: `Downloads\Syre demos\fifty` (index.json).

## Build
    (270101.1 was built in C:/Users/peter/b/_build/Syre/r2: set SYRE_BUILD to its plugin folder and SYPANEL_DATA to its panel-data.json for the tools)
    cmake -S vst3-apps/syre/plugin -B C:/Users/peter/b/_build/Syre/plugin -G "Visual Studio 18 2026" -A x64 -DJUCE_DIR=C:/Users/peter/AudioDev/Projects/BrokildVSTTemplate/external/JUCE
    cmake --build C:/Users/peter/b/_build/Syre/plugin --config Release
    cmake -S vst3-apps/syre/plugin/test -B C:/Users/peter/b/_build/Syre/bench -G "Visual Studio 18 2026" -A x64      (the engine's bench and tools)
The build id is `SY_BUILD_ID` in CMakeLists.txt (configure again after changing it). VST3 and Standalone, code `Syre`.

## Wrapper (`PluginProcessor.*`)
- The host sees the parameters marked `F_STAGE` (31), SOUND, the five rack macros and Bypass: 38, of 62 at most. They come first in
  the list, in banks of eight chosen for playing. The other 16 are saved and learnable by MIDI (right-click). In the host's
  list a lane's amount is called `ACCENT LANE`, `DIRT LANE` and so on, since ACCENT, DIRT and FILTER are also knobs.
- Per block: the host's tempo and position first, then the block is cut at every MIDI event; notes and marker keys (0-11)
  go to the engine on their own sample. Without a rack and with a sound's level at 0 dB the output is the engine's, bit for bit.
- The lanes are state, not parameters. The message thread holds them (`codec`, an engine that never plays, used for its
  lanes and their text); the audio thread takes a copy at the start of a block. The engine is told nothing that assumes a
  clip: no host position means "not playing", and lanes then restart after a pause.
- A SOUND is parameters and lanes (and rack, and its level). A LANE SET is the lanes only: steps, lengths, seeds, each
  lane's AMOUNT and WILD, and RESTART. A locked seed (the lock beside a lane's die) survives the die and a lane set.
- VOLUME, BEND RANGE and LISTENING ON are the player's: no sound changes them.
- Each factory sound has a level (`trim`, -12 to +7 dB, `Source/SoundTrims.inc`, written by `sylevel`) applied behind the
  engine; above 0 dB the engine's own ceiling is put behind it again. A sound of your own keeps the level it was made from.
- A change of sound fades out in 8 ms, takes values and lanes at once in silence, and fades in.
- Your own files: `Documents\Brokild patches\Syre\*.json`, lane sets in `...\Syre\Lane sets\`; deleting moves to `Deleted`.
  `SYRE_USER_DIR` moves sounds, settings and browser data elsewhere (the tests use it).
- The DEMO riff (`Source/DemoRiff.h`, sixteen notes) is made inside the plug-in and goes to the engine only: never to the host.
  With a stopped host it brings a tempo (126) and a position of its own.
- Factory content (261231.2): 62 sounds (PLAIN 11, DIRTY 11, DEEP 11, WANDERING 10, ANSWERING 9, FALLING APART 10; the first
  twelve stand first in their groups, unchanged) and 8 lane sets (`Source/Sounds.cpp`). The tests address the first twelve by
  NAME (`OLD (n)` in hosttest.cpp, `__OLD[n]` in the page's stand-in), so sounds can be added without renumbering.
- `sytest sounds` holds the rules for factory sounds: counts, names and descriptions (short, no maker or instrument), every
  drive and filter used, levels within 0.75 dB on the standard riff, nothing over full scale, above 5 kHz under -20 dB of a
  whole sound and under -12 dB of any 50 ms, the mono sum (headphones and speakers), how many place notes near/far and
  behind, BEYOND in at most three, and the DISTANCE BETWEEN SOUNDS: `print()`/`distance()` in `test/soundrender.h` (64
  sixteenths x 27 third-octave bands, how notes start and end, the share at the sides; mean difference in dB). No pair may be
  closer than the closest pair of the first twelve (1.34 dB); the ten closest are printed.
- The list of sounds (`chart()` in ui.html): one column for each group, names only, all 62 seen at once; what the sound under
  the pointer does is read in the strip below (the present sound when the pointer is elsewhere); YOURS, LANE SETS and KEEP below.
- Listening set: `syrender3 <folder>` (`test/render3.cpp`): eight riffs of its own (keys, tempos, text notation at the top of
  the file), each later sound on one that suits it, WAVs and index.json. Last written to Downloads\Syre demos\fifty.

## Panel (`Source/ui/ui.html`, one file)
- `GEO` places everything, `SKINS` holds every colour, `PIC` names every picture; `docs/PANEL-PARTS.md` is written from
  them (`node tools/make-parts.js`).
- Top: the plain instrument, six large knobs and TUNE, and PLAIN as a large lever with a lamp. With PLAIN on, lanes and
  extras are dimmed and the crest is clean.
- Middle: seven lane strips (ACCENT, SLIDE, OCTAVE, PLACE, DISTANCE, DIRT, FILTER). A strip shows its own length (the
  number, the brass bar, which can be dragged), its steps, and faintly the lane coming round again up to 32, so that the
  drift of the lanes against each other can be seen. The step now playing is lit from the engine's meter. Steps that WILD
  has taken are green and show what chaos gives them: the page has the engine's own rule (the probe holds it to the engine).
- Click a lane to open it large. ACCENT and SLIDE: steps to switch. OCTAVE: five rows. DIRT: a row for each of the eight
  drives by name, and how much. FILTER: the four filters by name, cutoff and resonance offsets. PLACE and DISTANCE open as
  ONE floor plan seen from above: the numbered dots are the PLACE steps (with DISTANCE on they sit on the rim and give the
  direction only; with it off a dot is direction and distance), the small dots are every combination that will occur, the
  ring is where the sounding note is. Beside it ROOM and LISTENING ON. Patterns for every lane.
- Below: the five extras (REPLY's three details behind the dots beside it), SUB, BEYOND, DIRT with DIRT ENGINE, FILTER,
  NOTE LENGTH, MORE (the six that are needed less often, laid out from the engine's table: a parameter no place has
  claimed turns up there by itself), VOLUME with the level, ALL OFF, BWFX, KEYS ? (how to mark notes from a clip).
- The keyboard: the eight marker keys by name and key (C-2 to G-2), click to hold; three octaves to play. Press low on a
  key for an accent, drag from key to key for a slide.
- The corrosion follows what is going on: the crest is eaten as far as lanes and extras are turned up; GRUDGE corrodes the
  keys that are leant on (the engine's own memory per pitch); BATTERY DRAIN dims every lamp and lets a readout falter on
  a note. There is no animation loop: the page draws when a message or a pointer arrives.
- Right-click a control: MIDI learn / forget, type a value, reset. Double-click resets, Shift is fine, the wheel steps,
  Ctrl+Z / Ctrl+Y undo and redo moves, lane edits and changes of sound. Hints beside the control (HINTS switches them).

## 270101.1: after the check of every control, function and range
The check: `C:\Users\peter\b\_build\Syre\audit\REPORT.md` (branch `syre-audit`). Built from it, on branch `syre-2`:
- **Ranges** (no conversion of older projects or sounds of one's own: there were none; a 261231 project opens with DECAY, DIRT
  and ROOM read as the new units and sounds different):
  DECAY and ACCENT DECAY 60 to 2000 ms, logarithmic, in ms (were 200 to 2000 ms shown as 0 to 100 %); DIRT, the DIRT lane's
  AMOUNT and a step's HOW MUCH squared inside, the first hundredth fading in from clean (default 63 %, which is the old 40 %);
  RESONANCE held back below 30 % (5 dB at 0); ROOM adds to what DISTANCE brings and reaches further; FILTER lane AMOUNT: up to
  40 % more and more steps take their own filter (by chance, seeded); TUNE moves in semitones by wheel, arrows and drag (Shift:
  tenths) and shows two decimals between; BEND RANGE whole semitones; VOLUME at the bottom is OFF; GRUDGE brings its drive in
  from the first steps of the knob.
- **The 62 sounds and 8 lane sets were converted** (`Sounds.cpp`: decay = 200 x 10^old, drive and ld_amt = square root, a DIRT
  step's second value = square root, room = (old - 0.6 DISTANCE) / (2 - 0.6 DISTANCE), sub scaled where RESONANCE is under 30 %)
  and levelled again. `sytest same` plays each on the engine of 261231.3 (`test/legacy3`, never edit) and on today's: the
  largest difference is 64 dB under the sound (trims are kept to a hundredth of a dB).
- **Faults**: RESTART in a loop and after a new start of the song (`setTransport`: a jump of the position makes the bars count
  afresh); typed values in the host (`sy::parseValue`, also used for every choice); 256 replies can wait; CLEAN skips GRUDGE;
  VOLUME, SUB, CUTOFF and RESONANCE glide in 5 ms (`Engine::snap()` at a change of sound: no glide then); the pedal gives a
  key still held back; REPLY NOW ignores IN THE GAPS; the tail told to the host counts the replies (`tailSeconds`);
  Shift-drag on counters; a name being typed keeps the keyboard; controller value 64 is the exact middle of TUNE; undo keeps
  its last 200 sounds instead of forgetting all at 60; "A/B" and "AB" get a file each; a deleted sound that is loaded is no
  longer called a file; a value field left as it was does not round the value; in a list arrow up is the entry above, like
  the wheel; levers take the wheel. Texts: SLIDE BY OVERLAP, SLIDE TIME, OCTAVE UP (C3), CLEAN, FILTER lane ± 1.2 OCT, ROOM, DIRT.
- **Not built**, with the reason: DIRT is not dimmed while no drive is chosen (its hint says what it needs: the look was to
  stay); PLAIN switched over placed notes still clicks (-40 dB above 4 kHz; it is a switch); drawing on a step that WILD has
  taken is unchanged; a reply still darkens the played note by 0.7 dB when nothing is placed; bars are four beats (said in the
  manual); there is no single click on a number to type it (Enter, or the menu).
- **Tests**: `test/auditbody.h` holds each reproduction as a yes or no and is compiled for both engines: `sytest audit` asks
  that each is right now and WRONG on 261231.3 (19 reproductions). The panel's and the wrapper's are in uiprobe (six new
  faults for --break) and syhost (break 14 to 16).
- **For the page**: the plates show DECAY in ms and the new values, so they were shot again (`sypanel > panel-data.json`, then
  `node tools/shoot-plates.js <folder>` and `node tools/make-media.js plates <folder>` with SYPANEL_DATA naming that file);
  the manual was built again (17 pages); of the eight clips only "A small arrangement" sounds different (GRUDGE at 50 % now
  brings its drive in; 27 dB under the clip) and was rendered again. `test/render.cpp` and `render2.cpp` keep the clips' old
  numbers and turn them into today's (`setOld`), so the other clips come out as they were.

## Gates
| | |
|---|---|
| `sytest [filter tuning behaviour clean alias controls cost extras sounds audit same]` | the engine and the factory content, 192 checks in 16 sections (`audit` and `same` are the last two and take a few minutes); run the sections side by side |
| `sylevel [folder]` | levels the sounds (writes `SoundTrims.inc`; build and run again), WAVs to look at with `tools/spectro.py` |
| `syhost` (`syhost break 0..16` must fail) | the wrapper, in a temporary folder, 6408 checks: MIDI learn for all 46, the map surviving, reserved controllers, a stranger's PC, memory |
| `syhost noweb <picture.png>` | a PC without WebView2: the window says what is missing, with the link |
| `syvst3 [Syre.vst3]` (`syvst3 break` must fail) | the built .vst3 in a real VST3 host (`test/vst3host`, its own build folder): controllers sent as MIDI on channels 1 and 16 reach the map, typed values, 55 checks |
| `sykeep keep <folder>` / `sykeep opened <folder>` | projects and sounds between versions (below) |
| `sypanel > C:/Users/peter/b/_build/Syre/panel-data.json` | feeds the next two; run again after any change of the engine's table or the sounds |
| `node test/uiprobe.js` (`--break`: 22 faults, each must be caught) | the panel in headless Chrome, 696 checks; every one of the 46 controls is right-clicked, learnt and forgotten |
| `powershell -File tools/live.ps1` (`-Width 840`, `-Editor`, `-Memory`) | the real standalone (first start, empty folders); at its smallest; the plug-in's window opened three times and three at once; memory over a thousand changes of sound. On a desktop of its own, muted |
| `node test/shots.js <folder>` (`--release`) | pictures to look at; the plates for the page |

## MIDI learn (261231.3)
- Shared code `vst3-apps/shared/MidiLearn.h`, changed additively: `freed[cc]` lets a plug-in release a reserved controller it
  has no use for, `tellRefused` reports a reserved controller that arrives while a learn waits (`"refused": cc` in the
  `ccmap` event, once; the learn stays armed). Both are off unless a plug-in sets them; syhost checks the old behaviour.
  (The `angst` branch changed the same header in its own way; the page's session merges the two.)
- Syre sets both: the mod wheel (CC 1) does nothing in Syre and can be learnt; pedal 64, bank 0/32, 6, 38, 98-101 and 120-127
  cannot, and the panel says "CC 64 (the pedal) cannot be learnt: it is taken. Move another control." and goes on waiting.
- Panel: right-click on any of the 46 controls (37 knobs, 5 choosers, 4 levers; wherever they are: front, MORE, REPLY
  details, floor plan). While it waits the control's name and value pulse and the notice line says "MIDI LEARN <NAME>:
  waiting" for as long as it waits; afterwards "CC n" stands at the control and in its hint, and the menu offers FORGET.
- Not learnable, on purpose: the steps of the lanes, dice and locks, buttons (they are not parameters), and the rack's own
  controls including its five macros: the rack's page is shared by every Brokild synth and has no such menu. The macros
  are host parameters, so a host can map them.
- One control per controller and one controller per control: learning a controller that is in use moves it to the new control.
- The map belongs to the project (saved state), not to a sound: changing sound, lane set, undo, closing the window keep it.

## Between versions
270101.1 changed the units of DECAY, ACCENT DECAY, DIRT and ROOM on purpose and converts nothing (Peter: there are no saved
projects or sounds). What follows is how 261231.1 to .3 were compared, and how to compare later versions.

`sykeep` (test/keeptest.cpp) uses only what every version of the wrapper has. To check an older version against this one:
`git archive <commit> vst3-apps/syre vst3-apps/shared BrokildWorldFX | tar -x -C <folder>`, copy `test/keeptest.cpp` there, add
the `sykeep` target (the last lines of CMakeLists.txt), build that target, run `sykeep keep <data>` with it and
`sykeep opened <data>` with the present build. Done for 261231.1 (ef8aa8cd) and 261231.2 (c2939471): every project and
every sound of one's own opens with the same values, lanes, rack and map and sounds the same to the sample.

## Not done, or not verified
- Nobody has heard it: every claim is a measurement or a picture. Not loaded in Ableton Live or another DAW: `syvst3` is a
  real VST3 host (JUCE's), which shows the format carries controllers to the map, not how a given DAW routes them.
- Not tried with a hardware controller, nor on a second PC (no WebView2 is imitated by pointing the loader at an empty folder).
- A control thrown from one end to the other by a controller gives exactly what the host's own move gives; with RESONANCE
  that is a ring-up 8 times the note's own largest step (the engine's answer, not changed here).
- The headphone placing is the engine's simple head model (see SYRE-DESIGN.md section 14).
- The opening picture (while the page loads) is the bare plate with the name: plain.
- Manual and page are made by another session. A live edition is not planned; nothing in engine or wrapper assumes a clip.

## Page, manual and download
`index.html`, `README.txt`, `app.json`, `img/`, `audio/` and the PDF beside this file. For a new build, in `plugin/`:
`node tools/shoot-plates.js <folder>`, `node tools/make-media.js plates <folder>`, `node tools/stamp-release.js`, `node tools/build-manual.js`,
`tools/make-zip.ps1` and `stamp-release.js` once more. The lists of controls and sounds in the manual come from `sypanel`'s data, the rest
from `docs/manual/manual.html`. In the root: `node tools/sync-site.js`, `node tools/check-links.js`.

The working pictures in `plugin/docs/shots` (`release/` too) are on the PC only, not in the repository: a copy is in
`C:\Users\peter\b\_build\Syre\shots`. The page uses its own, in `img/`.
