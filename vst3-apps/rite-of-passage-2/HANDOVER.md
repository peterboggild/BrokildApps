# Rite of Passage 2: handover (2026-12-10)

Started in the Tidespor session (Tidespor's `INPUT-LOG.md`, entries 525-526). The owner asked for this to go on in a
thread of its own, so that thread does not clutter Tidespor's. Read this first; the owner's brief is entry 525, verbatim.

## What it is

A **Brokild VST3**, separate from Tidespor (not a built-in effect). It is a simpler Rite of Passage:

1. In Tidespor, select a range of bars and press **L**: the loop is the transition. Another DAW: set the loop.
2. The plugin shows the same bars (it follows the host's loop while **FOLLOW LOOP** is on).
3. One row per effect: a lamp (on/off) and its range, drawn and dragged on the row, snapped to beats (Shift: bars).
4. One set of controls per effect, with a **START / END** switch: which end of its range the controls set. Across
   its range the effect travels from START to END (frequencies and times in octaves; stepped settings change on a beat line).
5. **FADE IN** (dry to wet) and **FADE OUT** (wet to dry), over a beat, a bar, half or all of the transition.

Outside the transition the plugin is bit-transparent. The eighteen effects are Rite of Passage's own, compiled from
`../rite-of-passage/plugin/engine`: one engine, never a copy. No BWFX rack (Tidespor has its own effects).
Plugin code `Rop2`, product name "Rite of Passage 2" (a working name; the owner may rename it), build id in CMakeLists.

## Where things are

- Source: `plugin/engine/rite2.{h,cpp}` (the scheduler, JUCE-free), `plugin/src/Processor.*`, `plugin/src/Editor.*`
  (native panel, drawn in code).
- Builds (outside Dropbox): `C:\Users\peter\b\_build\RiteOfPassage2\{bench,plugin}`.
  - Bench: `cmake -S plugin/test -B <bench> -G "Visual Studio 18 2026" -A x64`, build Release, run `rite2test.exe`
    through `C:\Users\peter\b\_build\runsac.sh` (Smart App Control). 43 checks, ALL CLEAR.
  - Plugin: `cmake -S plugin -B <plugin> -G "Visual Studio 18 2026" -A x64 -DR2_JUCE_DIR=C:/Users/peter/AudioDev/Projects/BrokildVSTTemplate/external/JUCE`.
  - Panel and processor test: `rite2shot.exe <out dir>` (run it from PowerShell; from bash it exited 107 with no output).
    29 checks, ALL CLEAR, and three PNGs: empty, transition, drawn. **Look at them.**
- **Published 2026-12-10, build 261210.2** (the owner: "upload and publish"): the page `index.html` (built by
  `plugin/tools/make-page.js` from Rite of Passage's page), `app.json` and the manifest entry, the zip
  `Rite-of-Passage-2-VST3-win64.zip` on the `downloads` release (made by `plugin/tools/make-dist.ps1`, which also
  makes the pictures from rite2shot's PNGs). A new build: bump the id, rebuild, run the three tests, make-dist,
  upload the zip, put its bytes and SHA-256 in app.json, make-page.

## Tidespor's side: done (Tidespor entry 529, 0.2.36)

Tidespor's play head now gives plugins the loop points and whether it loops, the time signature where the song is and
where the bar began (`barPosition` in `app/src/Engine.h`, with a self-test check). Built, not yet installed on the
music PC: the owner tries it from the build folder.

Installed: `C:\Program Files\Common Files\VST3\Brokild\Brokild collection\Rite of Passage 2.vst3` (and the AudioDev
mirror). `rite2vst3.exe "<that bundle>"` loads the INSTALLED file in a real VST3 host with a looping play head in 3/4
and reads the transition back from its saved state (8 checks; a hosted VST3's state is wrapped: a "VC2!" header, a
VST3PluginState envelope in base64, then the plugin's XML).

## Still to do

- Try it in Tidespor and in Ableton (the owner). An `install-fleet.ps1` entry (it is installed by hand for now).
- Open choices to put to the owner: the name; whether an effect's tail (echo, reverb) should ring past its range
  (now it is cut with a 5 ms crossfade); a curve per effect (now straight); bar numbers assume one time signature
  from the song's start (VST3 carries no bar number).
