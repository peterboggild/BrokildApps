# Legion: handover for the redesign (2026-12-30)

**DONE the same day: the sound and the panel are built (261230.1).** See the top of LEGION-DESIGN.md and BUGLIST.md item 3.
Left: Peter's ears, the picture parts, a manual, publishing. Build folder now `C:\Users\peter\b\_build\Legion\plugin3`,
bench `...\bench3`. What follows is how it stood before.

For a new chat, with Fable for the sound. Peter wants a proper redesign of Legion: better sound first, then a new panel
in Borg style. Nothing is built yet.

## Read, in this order

1. This page.
2. `vst3-apps/legion/REVIEW-2026-12-30.md`: Fable's review of the engine. Findings with numbers, build order, controls.
3. `LEGION-DESIGN.md` (root): how the engine works. The review corrects sections 3 and 7.
4. `assets/legion-decals/BRIEF.md`: the panel parts for ChatGPT. Check whether any have been delivered.
5. `vst3-apps/legion/plugin/BUGLIST.md`.

## Rules

- **Collect, don't implement.** Peter decides what is built. Ask him the questions below first, and wait for his go.
- Reply in plain English, short.
- One source tree: `vst3-apps/legion/plugin/`. Work in a git worktree of `origin/main` outside Dropbox (this review used
  `C:\Users\peter\b\_worktrees\legion`), stage by named paths, never `git add -A`.
- PLUGIN_CODE `Lgn1` never changes. Existing parameter ids never change; new ones are added at the end.

## Peter's answers needed before building

1. Do any saved projects depend on Legion's present sound? Yes: an ENGINE switch, 2026 / CLASSIC. No: a plain break.
2. Screams: shift their noise as now, or leave part of it in place?
3. Is 85 ms of delay acceptable while recording, or is Legion only used on finished takes? (Decides DETAIL AUTO.)
4. HUMANISE at 100 %: clearly different singers (about +-15 cents) or tighter?
5. Dry vocal takes for tuning: clean, breathy, low, scream. Where are they?

And: do the AFTER files in `C:\Users\peter\Downloads\Legion review\` sound better to him? 1f and 3a/3b show most. All the
numbers come from a synthetic singer; no real voice has been through the new code.

## Build order (steps 1 to 4 have a working prototype in `plugin/test/review/proto/`)

1. Formant envelope from the harmonics themselves (error 7.4 -> 2.6 dB, grain -32 -> -61 dB, a third less CPU).
   Watch: breath 4 dB lower, isolated pulses (vocal fry) 9 dB down instead of 5.
2. Level correction by pitch ratio.
3. HUMANISE rebuilt: rates in seconds, real depth, each voice its own character. Today it does a tenth of what is documented.
4. Sibilants left in place, with a SIBILANTS control.
5. LOW lamp when the singer is too low for the DETAIL setting; AUTO later.
6. Then, each needing a prototype first: envelope memory under vibrato, onset timing per voice, vocal fry.

The bench's click check (`test/bench.cpp:588`) tests zero shift and proves nothing: replace it.

## The panel

- Now a plain JUCE panel, 1060 wide (`src/PluginEditor.cpp`), with the native BWFX rack (`src/BwfxPanel.*`).
- New: SIBILANTS knob, LOW lamp, perhaps the ENGINE switch. DETAIL positions renamed FAST 21 ms / NORMAL 43 ms / LOW VOICE
  85 ms. Nothing removed. The parts in the decal brief cover all of it.
- Measure every delivered picture (what is drawn against its canvas, on/off pairs on the same pixels) before using it.
- Render the panel with `legionshot` and look at it; a passing check does not see an ugly or hidden control.
- Legion has no standalone and no manual, the only one in The Plok Ind Collection without a manual. The redesign is the
  time for the manual, and to ask Peter about a standalone.

## Building and checking

- Plug-in build folder `C:\Users\peter\b\_build\Legion\plugin2`, bench `...\bench2`, review probes `...\review`.
- Gates: `legiontest` (engine), `legionhost` (the wrapper), `legionshot` (the panel). Run all three after any change.
- Install with `BrokildWorldFX/tools/install-fleet.ps1` from this repository, then look for the new build id in the installed
  file. It still puts Legion in the `Experimental` folder on the PC; that was left so on purpose (no DAW rescan).
- Release: `BrokildWorldFX/tools/RELEASE-CHECKLIST.md`. Legion is now in The Plok Ind Collection, so its download
  (`build-collection.ps1 -Collection brokild`) is made again too. When there is a manual, take Legion out of `noManual` in
  `vst3-apps/collection/contents.json`.
