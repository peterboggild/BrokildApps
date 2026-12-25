# Music Video Maker: handover

Written 24 December 2026, at test 17 (25 December). Read this first, then `PLAN.md` (what the owner wants, and why) and `README.md` (what it does).
Where they differ, this file is newer.

## Where things stand

- A beat-synced music video editor in the browser: iPhone first, PC too. No build step, no server; everything stays on the device.
- Live at `https://peterboggild.github.io/BrokildApps/vfx-apps/music-video-maker/`. The label at the top says which test it is.
- **Test 12 is live** (he asked for it to be published when done). Test 13, the Dark suite, is live too. So are 14, 15 and 16 (he asked for 16 to be published when done). Play and the 1080p render work on his iPhone since test 11.

| Test | Pull request | What came |
|---|---|---|
| 5 | 168 | menus that follow what is chosen, the clips' own sound, photos as clips |
| 6 | 169 | 28 new effects: now 15 filters, 15 FX, 16 transitions |
| 7 | 170 | a moved clip snaps by its left edge, missing clips can be picked, iPhone full screen |
| 8 | 171 | speed curves; playback no longer stands still when decoding is slow |
| 9 | 172 | a phone keeps copies of the clips; "Copy report" under Projects; the app offers a newer version |
| 10 | 173 | Play always gets going; less memory |
| 11 | 174 | pictures go straight from the decoder to the graphics chip; a render survives lost graphics |
| 12 | 175 | two fingers move, size and turn a clip in the frame; the full-size layout for the PC |
| 13 | 176 | the Dark suite: 10 filters, 12 FX, 6 transitions and 6 looks for doom and metal (`js/effects-dark.js`) |
| 14 | 177 | two fingers zoom the canvas when nothing is chosen; a tap on the picture chooses the clip or lets go |
| 15 | 178 | effect blocks: an effect on a lane, with its own beginning, end and fades |
| 16 | 179 | the PC view made anew: a timeline that stands still, effects dragged onto it, settings beside the pictures, automatic preview size, 1440p and 4K |
| 17 | 180 | fractal clips: a clip or a see-through layer drawn from the time in the song, moving with the beat |

## Start here: speed and the failed render

With test 10 on his iPhone a 1080p render of 1:27 stopped with "Canvas has no frame", and playback and render were slower than
Videoleap. Test 11 answers with:

- `films()` / `Compositor.film()`: decoded pictures go to the graphics chip as they are, not by way of a canvas. The colours of each clip are compared
  once with the canvas way (`judge`), HDR above all; if nothing matches, that clip goes by the canvas. The report says which way.
- 60 pictures a second in the preview instead of 30, and a clock that runs evenly between the uneven steps of the sound (`even`).
- In the render, decoder, graphics chip and encoder overlap: the next picture is asked for while this one is drawn.
- Lost graphics are waited for and the picture is drawn once more (`shoot` in `js/render.js`); the report counts them.
- The render asks for the hardware encoder first, software where there is none.
- A device that cannot keep up first gets 30 pictures a second (`pace` in `js/player.js`), and only then a smaller preview.
- Both reports say where the time goes: decoding, to the graphics chip, effects, encoding; and milliseconds per picture while playing.

Not known until he tries it: how much faster a real iPhone gets, and whether its HDR film goes the direct way (the HDR arithmetic in
`FILM` has never met a browser that needed it: here WebKit hands over HDR already turned down). Ask for the report of a "10 s speed
test" render and decide from its numbers. If decoding or the way to the graphics chip is what costs, the remedy is small working copies
of the clips (540p, a key picture twice a second, made in the background) for the preview, with the originals for the render. The
graphics chip already does all drawing; measured on a slowed computer, the app's own code takes about 1% of the time while playing.

### Before that: Play stuck

**After a few edits Play stopped working** (test 9). Test 10 fixed everything found that could cause it, and Play works for him now,
but **which one he met is not known**:

1. Editing while the still picture was loading made `showLoop` fail, and `play()` waited on it. Brought in by test 9.
2. A loop left over from Slip lay after the end of a shortened video, so Play began again without end.
3. The sound stopped (a call, another app). It is the clock, so all stood still.
4. Memory: copying a clip as one stream may hold all of it in Safari, and up to 11 decoders were open at once. Now copying goes in
   4 MB pieces, and about three clips are prepared at a time. A short peak of 9 decoders was still seen in the hectic random test.

Next steps:

- If it still sticks, ask for **Projects → Copy report, taken while it is stuck**. Its "Now:" line says what the player is doing;
  "played:" says how many pictures each clip showed; "fell silent" counts decoders that gave nothing.
- If memory is the cause after all: low-resolution working copies of the clips, made once, with the originals used only for the
  render. That is the strongest remedy left, and it is not started. Also look at the size of the preview and at `power` in `js/player.js`.

What he has reported from his iPhone (Home Screen app): it runs; six clips went missing after a restart; picking them again by hand
"does not make sense" to him; clips stood still; Play stuck. Not heard yet: whether test 9 keeps his clips after a restart, how the
speed curves feel, and any report text.

## What comes after

His order: speed curves (done), then his choice among the rest. Ask him.

- What he thinks of the PC view (test 16), and whether the automatic preview size and a 4K render work on his graphics chip: only tried in software here.
- He wants short answers, and perhaps a tooltip or tutorial mode in the app instead of explanations.
- He found the finished video a little softer than the original, "not bad though". Offered, not asked for yet: a High quality choice
  (about twice the data) and 4K. `bitrate` in `js/render.js` is 0.2 bit per pixel now.
- What he thinks of the Dark suite. Judge new effects on photographs, never on test patterns, and compare how heavy they are with Glow.
- The curve lane for other settings, and effects that react to the sound. Running backwards.
- Fractal clips (test 17): how smooth they are on his iPhone, and how long a render takes. Drawn in software, most shapes cost about what Glow does; Skyline, Terrain and the Nature shapes two to five times that. `EFFORT` in `js/fractal.js` and `ease` in `js/compositor.js` set how hard they work. If a phone struggles: a Freeze button.
- A real iPhone app was mentioned to him as the only way to find clips in Photos by itself (needs a Mac with Xcode and a developer
  account). Advised against for now; he has not answered.

## Working with him

- Plain language: what a thing does, not how. The root `CLAUDE.md` asks for Danish; in this project he writes English and has been
  answered in English. Follow the language he writes in.
- Branch, pull request, and **merge only when he says so**. After a merge, wait for the Pages deploy and tell him it is live.
- Always say what was tested only on a computer. A real iPhone can not be tested from a cloud session; he tests and reports.
- His rules for the editor: phone first, but the full version whenever the screen allows. A clip snaps by its left edge, unless the
  right edge is the one being moved. Moving an edge never destroys anything. A PC points to clips; since test 9 a phone copies them.
- Judge whether another model (Fable) would do better at a piece of work, and ask him to switch when it would. So far that was
  thought likely only for designing the PC layout.
- The name may change, with the whole family's. Keep it out of saved files and storage keys.

## How it is built

Plain ES modules, WebGL2 for the effects, WebCodecs through Mediabunny (in `vendor/`, unmodified) for reading and writing video.

| File | What it holds |
|---|---|
| `js/timeline.js` | the edit as pure functions: clips, cuts, gaps, ripple, layers, snapping. No browser needed |
| `js/speed.js`, `js/speed-view.js` | speed curves: the arithmetic, and the lane where they are drawn |
| `js/player.js` | the preview. `Stream` = one clip being decoded, `Player` = clock, sound, pictures |
| `js/media.js` | opening files; `pictures()` for single pictures and the render, `running()` for playing |
| `js/render.js`, `js/sound.js` | the finished MP4; mixing |
| `js/compositor.js`, `js/effects.js`, `js/layers.js` | drawing; every effect is one entry in `effects.js`; photos and text |
| `js/fractal.js`, `vendor/fractal/`, `fractals.jpg` | fractals: settings, shader; copies of four files of Fractal Video; small pictures of the shapes |
| `js/storage.js`, `js/project.js` | saving in the browser and as a file; cleaning what is read back |
| `js/app.js`, `js/timeline-view.js` | the screen: menus, panels, projects, undo; the timeline and its gestures |

What must stay true:

- **Footage is counted by `travel()`, `sourceTime()` and `overSource()`**, never as "in + time": a clip may have a speed curve.
- A curve's points are in beats from the clip's beginning, and are replaced, never changed in place.
- **Play never waits without an end** for anything: not a picture, a decoder or the sound.
- A slow decoder is not restarted unless decoding can begin further ahead; restarting made pictures stand still for seconds.
- A clip's place in the frame is `clip.place` = { x, y, scale, turn }, left out when ordinary, on top of Fill/Fit/Blur. On the picture
  An effect on a lane (`kind: 'fx'` in `p.over`) has no picture: `Compositor.draw` gives its look to all that is drawn so far, and its fades scale the look's `amount`.
  `body()` in `js/app.js` treats a clip and a layer alike. A larger clip gets a finer picture (`fitSize`).
- The large layout is one CSS block (`min-width:1100px`) and the part "a large screen" in `js/app.js`; the timeline's rows then follow
  its height (`tall`, `ch`, `lh`). Three layouts in all: under 900 px, 900 to 1100, and above.
- `TimelineView.tall` (large screen): `view` is the time at the left edge, `follow()` keeps the playhead in sight, `pull()` scrolls when something is held at the edge. On a phone the playhead stays in the middle.
- `power` in `js/player.js` is what a phone can bear; `strong` in `js/app.js` gives a good PC more. `sharper()` raises the preview after smooth playing, `onlag` lowers it.
- `player.loop` belongs to Slip and is cleared when Slip ends.
- On a phone the file picker must open directly in the tap, with nothing awaited before it.
- New files in `js/` go into the list in `sw.js`. The label in `index.html` and the title of `README.md` carry the test number;
  the "Get test …" button compares that label with the one on the server.

## Checking

```
npm run check             tempo, timeline, speed, sound, saving; Node only
npm run check:browser     the whole app in Chromium: phone, effects, edit, layers, saving, speed, pc; needs playwright and ffmpeg
npm run check:webkit      random edits and Play in WebKit; what to install stands at the top of the script
```

From the root of the repository also `node tools/check-links.js` and `node tools/sync-site.js --check`.

- One browser part alone: `node scripts/check-browser.cjs speed /tmp/pictures`. At most three at a time, or they disturb each other.
- **Run the WebKit check after any change to playing.** It showed a stuck Play that Chrome's checks had missed.
- Its random edits also press things in an order a person can hardly manage, so look at what happened before blaming the app.
- `window.__editor` in the page gives a test the project, the player and the timeline.

## Mistakes already made once

- Telling him a fault was fixed when only a likely cause was. Test 8's playback fix was real, but his clips stood still because the
  app had lost them. Look at the state on his phone first (that is what Copy report is for).
- Asking him to restart the app when a restart was what lost the clips.
- A new error handler that itself failed on an edited project (test 9).
- Trusting a faked slow decoder that was itself wrong. Check the fake first.
