# Syn: handover

Written 25 December 2026, at 0.27, for the move from cloud sessions to his music PC. Read this first, then `PLAN.md` (what the owner
wants, and why) and `README.md` (what it does). Where they differ, this file is newer.

## Where things stand

- Syn is a beat-synced music video editor in the browser: iPhone first, PC too. No build step, no server; everything stays on the device.
- It was called Music Video Maker, test 1 to 17. On 25 December he named it Syn, put it beside Spor, Sigt and Snit, and said it is no longer a test.
- Live at `https://peterboggild.github.io/BrokildApps/vfx-apps/music-video-maker/`, with `https://peterboggild.github.io/BrokildApps/syn/`
  sending people on to it. Its card is on `spor/index.html`. **The folder kept its old name on purpose**: his iPhone has the app on the Home
  Screen from that address, and an installed app sent to another address shows a browser bar.
- He has not yet said how the versions since test 17 (fractals, key markers) run. Play and the 1080p render work on his iPhone since test 11.
- Nothing is half done. Next is his choice, see "What comes after".

## Going on with it on the PC

All that is needed is in the repository. In PowerShell (Git, Node 20 or newer, and Chrome or Edge must be there):

```
git clone https://github.com/peterboggild/BrokildApps.git
cd BrokildApps\vfx-apps\music-video-maker
npx serve .          then open the address it says, in Chrome or Edge
npm run check        needs nothing but Node
```

If the folder is there already: `git checkout main` and `git pull`. Start Claude Code in the root of the repository, so that it reads
`CLAUDE.md`, and say "read the Syn handover".

- For the browser checks: `winget install Gyan.FFmpeg`, then in a folder outside the repository `npm i playwright` and
  `npx playwright install chromium`, and set `NODE_PATH` to that folder's `node_modules`. They were written and run on Linux only; **they have never
  been run on Windows**, so a first failure there may be the check and not the app. The WebKit check needs Linux (WSL, or a cloud session).
- `localhost` and the live page are two places to the browser: projects made in one are not seen in the other. "Save as a file" moves one.
- What the PC gives that the cloud never had: **a real graphics chip**. Worth doing first there: play and render the example with the
  fractals Mandelbulb and Skyline, take Copy report, and see whether the automatic preview size settles and whether a 4K render works.
- The work was done on the branch `claude/happy-maxwell-3kgpid`. Make a new branch from `main` on the PC, and do not work on both at once.
- What a cloud session remembered beside this file was one rule of his, and it stands under "Working with him" (when to suggest Fable).
- Spor's own page (`spor/index.html`) is also changed when Spor is published. If a copy of it lives with Spor on that PC, take Syn's card
  into it, or the next Spor release will undo it.

## What came when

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
| 0.18 | 181 | the name Syn, its logo, its card beside Spor, Sigt and Snit; no longer a test |
| 0.19 | 181 | every setting of a fractal can have key markers, and follow bar, beat, hit, level, bass, mids or highs |
| 0.20 | 182 | the same for every setting of filters, effects and colour, their strength, and the strength of a look; "Kick with" can be level, bass, mids or highs. The page no longer zooms or slides under the fingers |
| 0.21 | 183 | on the PC, zoom, focus and moving the view by the rules shared with Spor and Snit (below), also in the lanes of markers and speed; the part clicked last has the keys; a tap on the phone moves the playhead; two taps, not one, make a speed point |
| 0.22 | 185 | the render can be made by the PC itself with Syn Render, a C++ program for Windows; the choice is grey where it does not answer |
| 0.23 | 186 | the ? button: a tour done with one's own hands, "What is this?", and a word on whatever the mouse rests on |
| 0.24 | 187 | the tools no longer end below the edge of the screen in the Home Screen app; Copy report has the measures of the screen |
| 0.25 | 188 | the row of tools is lifted clear of the iPhone's white bar at the bottom |
| 0.26 | | a new shape, Fractal Skyline (in Fractal Video too): Skyline's towers with windows cut as a Sierpinski carpet, a Vicsek cross or a Sierpinski triangle, some lit; made on the PC. `scripts/fractal-sheet.cjs` now runs on Windows |
| 0.27 | 189 | Combine: any two fractals in one, put together in six ways, swapped, and moved by markers and music; 14 pairs ready made |
| 0.28 | | key markers on the timeline twice as large (20 px across on the PC, 16 on a phone), and moved by dragging them sideways: every setting with a key at that moment moves with it, on the grid (Alt free), never past its neighbours; the playhead follows; one undo step. Made on the PC |
| 0.29 | | cut, copy and paste of clips and layers (Ctrl+X, C, V and the right-click menu; a layer goes back in at the playhead on a free lane, a clip after the clip under the playhead; one undo step each); the tool that only duplicates is called Duplicate now. "Only for a part of the video" moves what the whole video wears onto a lane (it used to add an empty lane, and the effect stayed on the whole video: "Effect: choose one" and Embers from the start). Every look in Looks has a picture: the frame under the playhead wearing it. Made on the PC |
| 0.30 | | Finish (whole video): brightness, contrast, saturation, temperature, hue, shadows, highlights, vignette over everything, last of all, also over layers kept clear of effects; each with markers and music. It is `project.finish`, a colour effect; neutral = not drawn. Hue is new in every Colour too. Made on the PC |
| 0.31 | | Planets, a group of six shapes (in Fractal Video too): City, Mountain, Machine, Hollow and Broken World, Cratered Moon. A shape with `planet` in formulas.js has ground to land on: in `js/fractal.js` Closeness, In and Out then change the height above it, the camera raises its eyes to the horizon on the way down (`lookOut`), and Fly goes round it. City World is the slowest shape near the ground (about 50 ms at 1080p on an RTX 5070) and takes about 5 s to be ready the first time. Each app now has a manifest id of its own (`./` is the whole site); Snit has its own too since 2026-12-31 (FractalViewer had taken over the installed Snit through the shared one). Made on the PC |
| 0.32 | | a new fractal turns slowly (once in 64 bars, was 16) and follows no beat until asked to; those in saved projects are unchanged |
| 0.33 | | While a fractal's Camera tool is open, the picture is its camera: drag turns it, wheel or two fingers for closer, Shift + wheel flies in to a planet; settings with markers get one at the playhead, and with "Set markers" on all of them do (`eye` in app.js). Planets: Fly-in (`land`) is the descent with the horizon, Closeness a plain zoom; planets saved in 0.31 and 0.32 are carried over (`landing` in fractal.js). Every planet has Another one (its number), Lumpy and Flattened; Surprise me picks a new number. Shape says when a second shape is combined, with a button to take it out. Undo keeps what is chosen and its tool. Two fingers are not tried on a real phone |
| 0.34 | | two clicks on the picture of an effect, a filter or Colour that is in use take it off |
| 0.35 | | a camera under the picture, beside "Without the effects", there when the video has a fractal: lit, the mouse is the fractal's camera whatever tool is open (`S.eye`). Opening Camera lights it, Place puts it out |
| 0.36 | | the timeline shows what the whole video wears (filter, FX, Finish) as a row above the lanes, with its key markers; press it for the settings, drop an effect on it. Up to eight lanes: one free on top once four are in use, and a + beside the names |
| 0.37 | | Speed, Smoother (Windows): the used part of a slowed clip is sent to RIFE Slowmo on the PC (`js/slowmo.js`, 127.0.0.1:8097, the owner's own program in `00 VSCODE/RIFE Slowmo`, endpoints /api/hello, /api/slow, /api/job, /result), which makes 2, 4 or 8 times as many pictures; the clip then points to the new file with its speed curve times K, so the edit does not move |
| 0.38 | | the phone gone through after the PC work: Filters, FX and Looks stand together and Delete is last in every row of tools; the tool for a text is Words (its back button is Text); the row of tools fades at its right edge while there is more (`moreTabs`); Render the video stays in sight in its panel (`.go`); a phone on its side has the tools beside the picture; "No song yet" is clear of the fold button |
| 0.39 | | Syn++: the program on the PC, Syn Render until now, also makes slow motion smoother, so Smoother no longer needs RIFE Slowmo; one program, one installer (it takes Syn Render away), one question to the browser. Smoother says no to HDR clips (their colours would come out pale) |
| 0.40 | | Syn++ 0.3.0 reads clips where they lie on the disk instead of getting a copy from the page (render and Smoother); a clip it cannot find is copied as before |
| 0.41 | | FX group Rhythm: Freeze, Freeze echoes, Echo, Stutter, Ghost. They show the picture as it was a moment ago: an effect with `echo` in `effects.js` says which kept pictures it wants, and `Compositor.echoes/remember` keeps them (at most 40, about two million points each, emptied by a jump in time); only ordinary drawing steps, so Syn++ needs nothing new. Speed has "With the music": Ramp, Skip ahead and Hold make a speed curve from the beats, bars or hits in the clip (`ride` in `speed.js`). A slider can say how its value is written (third entry in `params`). Dark: Smoke, Searchlight and Cracked glass are gone (old projects drop them), Falling ash is much smaller, Hard rain is drawn anew |
| 0.42 | | A layer let go over a gap in the main row that is too short for it fills the gap, from the layer's own beginning (`lower` in `timeline.js`); before, it went in at the nearest cut and pushed the rest, or was refused. Slip then chooses another part. New clips (picked or dropped as files) go into a gap when one is chosen or they are let go over one (`fill`, `addClips` with `spot`): the first at the gap's beginning from its own beginning, the next after it while there is room, the rest at the end. A main-row clip dragged over a gap elsewhere moves into it (`moveInto`, `gapAt`; `drag.into` in `timeline-view.js`). A card dragged from the list of clips onto a gap or past the end moves that clip there (`listLanding` in `app.js`). |
| 0.43 | | Several clips chosen at once: with a mouse, a drag that begins on an empty place of the clips row draws a rectangle, and the clips it touches are chosen (`line.many`, indices; `band` in `timeline-view.js`; `pick` empties it). Dragging one of them moves them all (`moveMany` in `timeline.js`: the others are walls), dragging upwards or Lift lifts them all, Delete deletes them all. Only main-row clips; no moving past other clips as a group. |
| 0.44 | | A clip held close to a cut with no gap (not one of its own) pushes itself in there: `moveBetween` in `timeline.js`; what follows moves right, as far as a later gap does not take it up. On the timeline the insertion is real while the clip is held close (`drag.ins` with `keep(p)` to take it back; `joinNear` finds the cut), let go there it stays, moved away it is undone. A card from the list of clips does the same on drop, with a highlight only. |
| 0.45 | | Two effects under FX, group Dissolve (`js/effects-blow.js`): Blow away (a painted part of the picture turns to dust and is carried off by a wind) and Into the wall (the dust lands a distance away and stays as a shadow of the same shape). Mathematics only, on the owner's wish: nothing learned from pictures. An effect with `area: true` gets the area painted on the picture (`js/area.js`: a small black and white picture kept with the effect as `e.area = { png, box }`), marked with "Mark on the picture" in its settings: a brush, and an arrow whose round end sets Direction and How far. "From 0 to 100 %" puts two markers on Dissolved over the stretch. Behind what has left, the picture around the area is drawn in; a clip of the empty place is not used yet. Drawn in one pass per picture without memory of the pictures before, so Syn++ renders it as it is (checked: `check-pc-render.cjs every`, and a painted area at 1080p). Heavy: not tried on a phone |
| 0.46 | | Blow away and Into the wall have a slider "What lies below": when the clip with the effect lies on a lane, what is drawn under that lane shows where the clip has dissolved, so a picture of the empty place can lie under the people. The Compositor hands the effect the picture so far, seen from the layer's own place (`UNDER`, `this.below`). On a main clip or the whole video there is nothing below, and the slider does nothing |
| 0.47 | | "What lies below" starts at 100 %: the owner found the guessed background too artificial, so a clip on a lane shows the real one under it without being asked. The guess is left for a clip with nothing below |
| 0.48 | | "Dust to pixels" in Blow away and Into the wall reaches further both ways: from one point of the finished picture (dust) to upright squares a fourteenth of the short side across. The squares stand upright whatever the wind (they used to lie along it) |
| 0.49 | 209 | four filters under Drawn: Graphic novel, Comic print, Engraving, Dark oil (`js/effects-drawn.js`). An effect's `before` may be a list of passes |
| 0.50 | | two films as sets (`js/effects-cinema.js`): Neon noir (2 filters, 5 effects) and Metropolis (2 filters, 4 effects), and 8 looks made of them |
| 0.51 | | Several filters on one thing, one after the other: a look keeps the first in `filter` and the rest in `more` (absent when there is one; `filtersOf`, `setFilters` in effects.js, six at most). In Filters a tap still puts another filter in the place of the chosen one; ＋ and then a tap adds one; ◀ ▶ move it. A filter dropped on something is added. The quick window (`#qpop`, `quick` in app.js): Split, Duplicate, Delete, the row of colour, filters and effects in the order they are applied (press one to move it or take it off), Opacity, and the colour sliders. It opens from a button beside the transport (Split, Duplicate and Delete stand there too where there is room), from the star on a clip or layer on the timeline, and on a phone from a tool called Quick. A clip in the main row has an opacity now (`clip.opacity`, absent = 1; less is darker, as nothing lies under it). Alt + wheel over a clip or layer on the timeline changes its opacity (the wheel alone moves the timeline, as in Spor and Snit). Made on the PC; the phone layout only tried in Chrome at 390 points wide |
| 0.52 | | A card from the clip list dragged onto the timeline with Ctrl held puts a copy of that clip there (into a gap, past the end, or pushed in at a cut), and the clip itself stays: `moveInto` and `moveBetween` take the number of the new clip as a last argument. Without Ctrl it moves, as before. Not on a phone, where Duplicate does it |
| 0.53 | | Sixteen filters that grade the picture as films do (`js/effects-film.js`), first in Filters. Cinema: Blockbuster, Action, Sci-fi: the simulation, Sci-fi: deep space, Sci-fi: first contact, Technicolor, Seventies, Western, Thriller, Film noir, Pastel, Hong Kong night, Day for night. Film stock: Slide film, Colour negative, Night film. Four sliders each; they change colour, light, grain and what the lens does, and put nothing into the picture. Taken out, as the owner found them gimmicky: the effects Light through blinds, Searchlights, Rain on the window, Rings of light, Lightning arcs and Steam (0.50); the looks that used them keep the rest of what they had, and a project that used one simply loses it. Only looked at on one test picture, not on faces |
| 0.54 | | A seventh way to put two fractals together, Side by side: each shape stays as it is (the nearer of the two at every point, `uHow` 7), and in every way B can now be moved eight times as far (the three dials go to 8), so two shapes of limited size stand clear of each other. Nothing to set but where B is. Asked for in FractalViewer, which shares `js/fractal.js` |

## Speed, and the render that failed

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
- On 25 December he said the page often slid sideways and zoomed suddenly without a way back. `js/touch.js` (0.20) is the answer, tested with imitated fingers
  only: ask him whether it helped. A swipe from the edge that begins on a slider or a row of pictures in a Safari tab can still go a page back; the Home Screen app has no page to go back to.
- **Two fractals combined, A and B** (built 25 December 2026, 0.27; he also asked for ready-made pairs "like the windowed skyline"). All of it is in `js/fractal.js`: `f.b` is the second
  shape, its settings are named `b:...` so that markers and music work on them like on all others. `shaderOf('a+b')` is the text of both shapes with their names changed (`renamed`) and `BOTH`,
  which puts the two distances together. Two things to know: many shapes are 0 inside, not less, so carving inwards is only for those in `DEEP` (measured; a new shape that
  is below 0 inside belongs there); and where only a part of A can change, B is not worked out far from A, which saves much. Camera, light and colours are A's.
  Ready-made pairs: `COMBOS`; after a change there, make `combos.jpg` anew: `node scripts/fractal-sheet.cjs . combos.jpg 128 combos`. The other way, chaining the steps of two recipes as Hybrid does,
  is not built: it works only for the folding and escape-time shapes.
- **Zooming, moving the view and focus: his rules for Spor, Snit and Syn alike** (25 December 2026). All of it is in `js/time-view.js`; a new view with a time axis must use it, not copy it.
  - Wheel scrolls (up and down where there is something, else sideways); Shift + wheel or a sideways swipe scrolls sideways; Ctrl or Cmd + wheel or a trackpad pinch zooms round the **mouse**, `exp(-deltaY * 0.0022)` an event; the middle button drags the view; the wheel over a slider moves the slider.
  - `+` `-` zoom by 1.4 round the playhead. If it is not in view: round the middle of the view, in every view. The view never jumps to the playhead.
  - `Z` fills the view with what is chosen, or with everything; `Z` again goes back.
  - The part clicked last has the keys (a thin line); `+` `-` `Z` and Delete act there and nowhere else. Not while typing.
  - Touch: one finger swipes, two zoom round the point between them, a tap moves the playhead.
  - Never an undo step, never a change of the project. Always `preventDefault` on Ctrl + wheel.
- Other keys still differ from Spor: the arrow keys (Spor nudges the clip, Syn moves the playhead) and the grid on Ctrl+1 to 4, which a browser keeps for its tabs.
- He wants short answers. The explanations are in the app instead (0.23): all texts and the tour are in `js/help.js`. A new button, slider or panel needs its sentence there; `check-browser.cjs help` fails and names it when it has none.
- He found the finished video a little softer than the original, "not bad though". Offered, not asked for yet: a High quality choice
  (about twice the data) and 4K. `bitrate` in `js/render.js` is 0.2 bit per pixel now.
- **The Drawn filters** (0.49, 30 December 2026; he asked for "3-4 cartoon style filters, dark / graphic novel / art / sinister ... state of the art, detailed, realistic,
  useful more than gimmicky"). `js/effects-drawn.js`; its head tells how they are built: six small passes on a sheet of 540 lines find the flow of the picture,
  even out texture and measure light against its surroundings (flow-based XDoG), and the last pass cuts ink, dots, ruled lines or paint (a Kuwahara filter along the flow) from that
  at the size shown. Judged on photographs and film of faces, at the size of the render, and on four pictures in a row for flicker. Syn++ (Linux build) draws them as the browser does, and they
  compile in WebKit on Linux. Not seen on an iPhone. They are heavy: on the cloud machine 1.5 to 2.5 times Black metal at a preview of 360 lines; `most: 2` keeps the sheet from
  being more than twice as fine as the picture, which is what makes the small pictures in the panel cheap. Mind that an effect's name in the code is used once only: `ink` was the
  transition Ink, and a filter of that name silently took its place (there is a check for it now).
- **Neon noir and Metropolis** (0.50, 30 December 2026; he asked for "a cinematic blade runner inspired selection of both Fx, filters and colors" and "a fritz/lang metropolis
  selection"). `js/effects-cinema.js`. Neon noir: the filters Neon noir and Orange dust, the effects Light through blinds, Searchlights, Neon signs, Rain on the window, Enhance.
  Metropolis: the filters Silver 1927 and Poster 1927, the effects Rings of light, Lightning arcs, Steam, Many exposures. The eight looks are the "colours": each is a filter,
  effects and, in some, colour settings. Rain on the window is written from nothing (the well-known shader for it may not be copied). Judged on photographs of night streets and faces.
  Not seen on an iPhone.
- What he thinks of the Dark suite. Judge new effects on photographs, never on test patterns, and compare how heavy they are with Glow.
- Key markers and sound sources are on fractals (0.19) and on filters, effects, colour and looks (0.20). Not on the place of a clip in the frame, nor its level:
  `valueAt` and `followed` do not care what the setting is. Running backwards is not made either.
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
- The name has changed once and may again. Keep it out of saved files and storage keys (`mv-…`, `.videoproject`), so nothing he has saved is lost.
- One program or two: he asked whether to make a C++ program for Windows beside this one. The advice was to keep one, and to wrap this one
  as a Windows program first if he wants a Pro version for the PC. He has not decided.
- He wants a good balance between what can be tuned and what is easy to use: a few ready-made choices first, the sliders under them.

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
| `js/key-view.js` | the lane with the key markers of one setting, of a fractal or an effect |
| `js/touch.js` | keeps the page still on a phone: no page zoom, no sliding sideways, no swipe back from the timeline or picture |
| `js/storage.js`, `js/project.js` | saving in the browser and as a file; cleaning what is read back |
| `js/app.js`, `js/timeline-view.js` | the screen: menus, panels, projects, undo; the timeline and its gestures |

What must stay true:

- **Footage is counted by `travel()`, `sourceTime()` and `overSource()`**, never as "in + time": a clip may have a speed curve.
- A fractal must give the same picture for the same moment, always: the render, the preview and an undo depend on it. It has one shared
  material (`newShelf`), which is never counted among the clips' files.
- A fractal's markers are in its own seconds (as footage, from 500000), so cutting, trimming and moving leave them in place. A setting that is a speed
  (`pace`, `flow`) is added up over time (`gone` in `js/fractal.js`), or the picture would leap.
- An effect's markers are in seconds from the beginning of what it is on, plus that clip's or layer's `mark`, which `shiftCurve` moves when the beginning
  is trimmed or cut; so they stay where they are in the music, also when the footage is slid. The whole video's look uses the video's seconds.
- An effect never multiplies `time` by one of its settings in the shader: it says its pace in `go: { go: (p) => ... }` and uses `go`, which is added up.
- A saved look, and an effect taken off and put on again, loses its markers and keeps what it follows (`still`).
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
- New files in `js/` go into the list in `sw.js`. The label in `index.html` and the title of `README.md` carry the version (tests 1 to 17, then 0.18 and on);
  the "Get …" button compares that label with the one on the server.

## Checking

```
npm run check             tempo, timeline, speed, sound, saving; Node only
npm run check:browser     the whole app in Chromium: phone, effects, edit, layers, saving, speed, pc, fractal, keys; needs playwright and ffmpeg
npm run check:webkit      random edits and Play in WebKit; what to install stands at the top of the script
```

From the root of the repository also `node tools/check-links.js` and `node tools/sync-site.js --check`.

- One browser part alone: `node scripts/check-browser.cjs speed /tmp/pictures`. At most three at a time, or they disturb each other.
- **Run the WebKit check after any change to playing.** It showed a stuck Play that Chrome's checks had missed.
- Its random edits also press things in an order a person can hardly manage, so look at what happened before blaming the app.
- `fractals.jpg` is made by `node scripts/fractal-sheet.cjs . fractals.jpg`; run it again when a shape or its colours are changed.
- `window.__editor` in the page gives a test the project, the player and the timeline.

## Mistakes already made once

- Telling him a fault was fixed when only a likely cause was. Test 8's playback fix was real, but his clips stood still because the
  app had lost them. Look at the state on his phone first (that is what Copy report is for).
- Asking him to restart the app when a restart was what lost the clips.
- A new error handler that itself failed on an edited project (test 9).
- Trusting a faked slow decoder that was itself wrong. Check the fake first.

## Syn++: what the PC does itself (`native/`, C++; called Syn Render from 0.22 to 0.38)

- **What goes where.** The page works out what to draw and the program draws. `js/native.js` gives the ordinary `Compositor` a pretended graphics chip (`Tape`) that
  writes its steps down; the program plays them on the real chip through ANGLE (the browser's own translator to Direct3D), reads the clips itself with FFmpeg, and
  encodes with the graphics card's encoder (NVENC, AMF, QuickSync), or x264, x265 and SVT-AV1 where there is none. So **a new effect needs no new Syn++**. Only a new kind of
  graphics call does: then add it to `Tape` and `Draw::frame`, raise `SPEAKS` in both `js/native.js` and `src/main.cpp`, and raise `version.txt`.
- **How the page knows it is there.** It asks `http://127.0.0.1:47810/hello`, an address only the same computer has. No answer: "This PC" is grey. Chrome and Edge ask the person before
  a page may look on its own computer, so the first time waits for "Look for Syn++"; after that it looks every time Render is open.
- **Safety.** It listens on 127.0.0.1 only, answers only pages from peterboggild.github.io (Origin and Host are both checked), and writes only to `Videos\Syn` and its own folder of clip
  copies (`%LOCALAPPDATA%\Syn++\clips`, cleared after three days or over 60 GB; `...\work` holds the pictures of slow motion while it is made). `--origin http://localhost:8000` lets a local copy of the page in, for work on it.
- **Sound** is mixed in the page and sent finished, so it is the same in both.
- **Building and publishing.** `.github/workflows/syn-pp.yml` builds it on Windows, renders the same edits both ways and compares, makes slow motion smoother, installs it over the old Syn Render and removes it, and from `main` puts
  `SynPP-Setup.exe` on the release `syn-pp`. To try a change first, push to a branch `claude/...`: it is built and tried there, and not published. On Linux: `cmake -S native -B build && cmake --build build` (FFmpeg's dev packages), then
  `node scripts/check-pc-render.cjs build/Syn++ look|every|formats|smooth|big`.
- **Smoother slow motion (`src/slow.cpp`, `js/slowmo.js`, 0.39).** The page sends the clip as for a render (`PUT /clip/<mark>`, once), then `POST /slow` { clip, name, start, end, factor 2/4/8, short },
  follows `GET /slow/<id>` and fetches `GET /slow/<id>/file`; `DELETE` stops it. The program writes the wanted pictures upright as PNG (FFmpeg), finds pictures the camera repeated and makes them anew,
  runs `rife/rife-ncnn-vulkan.exe` (model RIFE 4.26; it comes along in the installer, taken out of TNTwise's package of 2025-01-12 by the workflow), and writes the row with x264 (crf 14) at the old
  rate of pictures to `Videos\Syn\Slow motion`. One thing at a time: no slow motion during a render, and no render during slow motion. `hello.smooth` says whether RIFE is there. Without a graphics chip
  RIFE can use, it is tried again with the processor (`-g -1`). This was the owner's own app RIFE Slowmo (Node, 127.0.0.1:8097) in 0.37 and 0.38; Syn no longer asks that.
- **Clips are read where they lie (Syn++ 0.3.0, Syn 0.40).** A browser never tells a page where a file is, so the page sends `POST /find` { mark, name, size, modified } and Syn++ looks for a file of that name
  and size whose fingerprint (`markOf`, the same in `js/native.js` and `main.cpp`) fits: first in folders where clips were found before, then Videos, Pictures, Desktop, Downloads, Documents, the rest of the
  user's folder and the drives, for at most 5 seconds. Found: remembered in `%LOCALAPPDATA%\Syn++\found.json` and read there while size and date are unchanged. Not found: the page sends a copy as before.
  The answer is only found or not, never the place. `--look <folder>` adds a folder to look in (the check uses it and demands that no copy was made).
- **Headset movies are marked in the file (Syn++ 0.3.1).** A job may carry `vr`: "360" (all round), "360tb" (all round, the left eye above the right) or "180lr" (the front half, the left eye beside the right). `Writer` then gives the picture stream FFmpeg's side data for the sphere and the two eyes, and allows the muxer to write it (`strict_std_compliance` unofficial): in MP4 the boxes `sv3d` and `st3d` that YouTube and headset players read, and Apple's `vexu`; in MOV only `vexu`. `hello.vr` says the program can. FractalViewer sends it (`../fractal-viewer/js/native.js`); Syn does not make such movies. Checked by reading the boxes back out of the files, byte by byte (ffprobe 7.1 calls the two-eye kind "unspecified" because it reads `vexu` last; `st3d` holds 1 for above and below, 2 for side by side). Not tried: YouTube or a headset.
- **To try it beside an installed one:** `PORT=47811 node scripts/check-pc-render.cjs <Syn++.exe> all` does it all on another port.
- **Not tried yet:** a real graphics card (speed, NVENC, AMF, QuickSync, decoding by the card), HDR clips from an iPhone, clips of many GB. The installer is not signed, so Windows warns the first time.

On GitHub's Windows machine (no graphics card) every check passes, but a fractal draws at about 2 pictures a second (640 × 360), against 1 s for the whole test on Linux. It is not the translation of the effects: each took under a second, and keeping them (`clips/effects`) changed nothing. Not known yet: the speed on a real graphics card. Ask Peter for the "made in" line after a render with a fractal.
