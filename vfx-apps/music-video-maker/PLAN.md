# Syn: the plan

Called Music Video Maker while it was a test (test 1 to 17). It is Syn from 0.18.

State, open problems and how to go on: `HANDOVER.md`.

The owner named it on 24 December 2026, and may later rename the whole family (Spor and the rest): keep the name to
titles and texts, never in saved files or storage keys, and leave a redirect if the folder moves. Agreed with him on 24 December 2026.

**What it is:** a browser-based editor for short to medium-long music videos (and some ordinary videos), built around
two things: cuts and effects that land on the music, and bespoke VFX. One app for iPhone (iOS 27.1) and PC
(Chrome or Edge first). Nothing is uploaded; there is no server.

**How it is meant to be used:** sketch and short exports on the phone, full-length final renders on the PC. A project
file moves between them; the original clips must be on both.

## Order of work

| Step | What | Status |
|---|---|---|
| 1 | **Test**: clips, a song with beat detection, a snapped crossfade, VHS, MP4 export. Tells us the phone's real speed and limits | live 24 December 2026; works on the owner's iPhone, speed report not in yet |
| 2a | **Workflow**: tabs, a transition per cut, 6 transitions, 6 filters + colour, 6 FX, looks, split, slide, ripple | built 24 December 2026 |
| 2b | **Timeline round**: see "The timeline, as he wants it" below | built 24 December 2026 (test 3), not yet tried on his phone |
| 2c | **Layers**: clips, photos and text over clips; move, scale, turn, opacity, blend modes. At least two lanes above the main one | built 24 December 2026 (test 3): four lanes, see `js/layers.js` |
| 2d | **Safety**: autosave, several projects, project files (undo/redo came with 2b) | built 24 December 2026 (test 4) |
| 2f | The clips' own sound with level and mute; a photo as a clip in the bottom row; menus that follow what is chosen | built 24 December 2026 (test 5) |
| 2e | Fill up to 20+ of each effect, once he has judged the first six | |
| 3 | **Music and motion**: speed curves (built, test 8), automation, sound-reactive effects | |
| 4 | **Looks**: the full Age series, saved looks | Age series built 24 December 2026 (test 6), with 15 filters, 15 FX and 16 transitions in all. The Dark suite (test 13) brought it to 25, 27 and 22, past the goal of 20+ of each |
| 5 | **Fractal clips** from Fractal Video | built in test 17 |

The numbers from the phone decide preview size, layer count and export limits; ask for the report again.

### Phone first, then full scale

The phone comes first. But he wants a full-scale version whenever the screen allows it: one app, whose layout grows
with the space, not two apps. Build nothing in a way that only fits a phone. Proposed for a large screen: all lanes open
at once, a tall timeline across the full width, effects and settings side by side, footage list always visible, keyboard
and mouse for everything (hover, right-click, modifier keys). Built like that in test 12, from 1100 px wide: footage list to the
left (drag to reorder), tools to the right, the timeline across all of it with a bar that sets its height, a Keys list.

Test 16, after "focus on updating pc view", "balanced, practical, efficient (space, workflow) and able to take care of more GPU/CPU power":
the timeline stands still and the playhead moves (ruler, wheel, scroll bar, zoom about the mouse); clips are dragged without holding
first; effects and transitions are dragged from the panel to a clip, a lane or a cut; settings lie beside the pictures; the tools' width can be dragged.
The preview finds its own size, more is decoded ahead, and a render can be 1440p or 4K, at normal or high quality.

### The timeline, as he wants it (24 December 2026)

His wishes:

- Zooming in shows finer subdivisions of the beat, so a clip edge can be placed more precisely in the music.
- Choose the time signature in Song (it is fixed at 4/4 now). Built so that it can change along the way.
- Crossfade length also completely free, by a handle, not only in steps.
- Drag a clip up onto lanes above; at least two more lanes. The audio lane collapsible to make room.
- "Add clips" and the help text take too much space.
- "New clip every ..." is not needed: his cuts are dynamic and follow the music and the length of the clips.
- All three ways of trimming, "very useful, all of them":
  **slip** (same place and length, other part of the footage), **ripple** (longer or shorter, everything after moves),
  **roll** (the border between two clips moves, the rest stays).
- A setting that eases ripple pushing later cuts off the music; otherwise he will correct by hand.

Proposed to him, and built in test 3:

- A clip that is moved snaps by its *beginning* (his rule, 24 December 2026); its end only snaps when the end itself is dragged.
- Grid lines and snapping at 1/2, 1/4 and 1/8 beat as the zoom allows; everything free with Snap off.
- Dragging an edge is a roll from the start; a chain icon turns ripple on.
- Ripple in whole bars as the normal choice; a cut can be locked, and the last clip before the lock absorbs the change.
- Tapping a clip shows its handles and a small row of icons: split, slip, duplicate, delete.
- While slipping: first and last picture side by side, the whole clip as a strip with the chosen part marked, and a loop
  of that part with the music on letting go.
- Collapsed audio still shows the beats. *Tap to cut*: play the song and tap where cuts should come.

How it is built: a beat is always a quarter note, so a bar of 7/8 is 3.5 beats; bar 0 is the first whole bar of the song and
`song.meters` says from which bar each signature holds. Snap "Zoom" snaps to the finest lines drawn. Tapping the split icon
while the song plays is tap to cut. Undo compares the project after every touch, so new features get it for free.

Layers: they stay where they are in the music, whatever ripple does to the clips below. Dragging a clip up lifts it, dragging
it down puts it back; photos and texts cannot go down. One picture per lane at a time, so at most four extra videos are
decoded at once; the phone report decides if that is too many.

An edge belongs to the clip one has chosen (his rule, 24 December 2026), and trimming never loses anything: dragging back
brings it all back. With the chain off, the neighbour gives way or fills, and both keep their pictures where they are in the
music; with it on, only the chosen clip changes and the rest moves along whole.

### Menus that follow what is chosen

His idea, 24 December 2026, after Videoleap. One row of tools at the bottom (`tools()` in `js/app.js`): it shows what can be done to
the clip, layer, transition, gap or song one has tapped, or to the whole video when nothing is chosen. Filters, FX and looks work on
what is chosen. On a phone the panel is closed until a tool is opened, so the picture is large; on a PC it is always there.

### Sound

A clip's own sound is off until it is turned on; level (up to 200%) and mute are kept apart, for clips, layers and the song. In a
transition the sounds cross like the pictures. `js/sound.js` mixes for the finished video; the preview follows the same list.

### Clips that must be picked again

Photos on an iPhone gives a clip a new made-up name each time and cannot be linked to, so after a restart they are picked again (he
wants clips pointed to, not copied; *Keep copies* is the way out). They are known by size, length, shape and small picture, never by
name alone, and one pick serves every use of the same film. The file list must open directly in the click, with nothing awaited before.

### Clip edges

His rule, 24 December 2026: every clip has its own beginning and end. Moving the beginning of a clip leaves a gap; it never
stretches the clip before it. A gap is stored on the clip after it (`gap`, in seconds) and is black in the video. Hold and drag
moves the whole clip between its neighbours. With nothing chosen, the white handle moves the border between two clips.

### Effect blocks

Test 15, after "How do i select which parts of the video fx or filters apply to?". *Add > Effect on top*, or *For a part of the video only* in Filters and
FX, lays an effect on a lane at the playhead, two bars long. It is moved, trimmed, split, copied and snapped like any layer, and has
fades and a strength. It works on the clips and the lanes below its own, across cuts; a new one goes above what is there. A
look is still for a whole clip or the whole video. The order is: clip, lanes from the bottom up, whole video, and then what is set to stay clean.

### A clip's place in the frame

His request: two fingers on the picture move, size and turn a clip in one go. What is chosen and seen has the amber
frame: two fingers work on that, one moves it. With nothing chosen two fingers zoom the canvas (40% to 800%), one moves about in it, and
a double tap shows it whole (test 14, after "How do i zoom in and out on the canvas now that pinch picks up clips"). A tap on the picture
chooses the clip seen or lets go. The zoom is only a way of looking: it is not saved and never in the video. What it leaves free is black, or blurred with Blurred edges. *All like this* copies it.

### On the Home Screen

`manifest.webmanifest` and `sw.js` let the app be added to the Home Screen: full screen, and it opens without internet. On an
iPhone it has storage of its own, apart from Safari's. A new file in `js/` must be added to the list in `sw.js`; a check says so.

### Saving

His rule, 24 December 2026: standard saving points to the video clips; only an exported project holds them. A web page on an
iPhone cannot keep a link to a file, so there the clips are picked again on opening (matched by name and size, or by length and
shape), with a small still in their place until then. Copies in the browser are a choice, off by default on a computer.
Since test 9 they are the default on a phone: he found picking the clips again useless, and a web page cannot look in Photos. Dropbox needs nothing of
its own: on an iPhone it is reached through Files, on a PC it is a folder.

### How effects are organised (his wish: 20+ of each, so each kind has its own tab)

- Tabs: Clips, Song, Transitions, Filters, FX, Looks. Canvas and Render are buttons at the top.
- *Filter* = how the picture looks (one at a time, plus Colour). *FX* = what happens to it (several, in order).
- Both can sit on the whole video or on one clip; a clip's own come first, the whole video's on top.
- Live tiles made from his own clip, under group names (`group` in `js/effects.js`); favourites first; removed effects come back as they were set.
- Everything about an effect is one entry in `js/effects.js`. Tabs, sliders, tiles, render and the browser check follow from it.
- A transition belongs to the cut, not to the clip, so reordering clips leaves it in place.

## Features agreed

First version ("1" in the list he approved):

- **Project and canvas**: 9:16, 16:9, 1:1, 4:5, custom; fit / fill / blurred background; autosave, undo/redo.
- **Timeline**: trim, split, delete, duplicate, reorder; photos as clips; speed change, freeze frame; crossfade, dip to
  black and custom transitions.
- **Layers**: video, photo and text layers moved, scaled and rotated by hand; opacity and blend modes; keyframes on any setting.
- **Colour**: brightness, contrast, saturation, exposure, temperature, tint, highlights, shadows; vignette, grain, sharpen, blur.
- **VFX**: stackable, each with its own sliders. Starter set: glitch, RGB split, glow, feedback trails, kaleidoscope, VHS.
- **Text and sound**: titles; music track, volume, fades, mute clip.
- **Export**: 720p/1080p MP4 through the share sheet.
- **Beat sync** (moved up to the first version at his request): load a song, find tempo, beats and bars, correct them by
  tapping or dragging; cuts, transitions, VFX and automation points snap to beat, bar or hit.
- **PC browser** with a wider layout, mouse and keyboard.

Soon after ("2"): several projects; reverse; **speed ramps**; masks; green screen; curves and per-colour adjustment; LUTs;
sound-reactive settings; particles, liquid distortion, light leaks; pixel sorting, datamosh; effect presets; animated
text; voice-over; save a frame.

Only if he asks ("3"): templates, hand-drawn masks, people cut-out, motion tracking, automatic subtitles, 4K.

Left out: stock libraries, cloud sync, AI-generated video.

### Speed curve (his request: "like automation in Spor")

A lane under the clip. As Spor's manual describes its lanes: click adds a point, drag moves it, double-click
removes it, points land on the grid, Alt is free, Shift is fine. Height is speed, from freeze to about 8x. "Land on
beat" adjusts the curve so a chosen moment of the clip hits a chosen beat. The same lane automates every other setting.
Spor's code is not in this repo; only its manual (`spor/manual.html`).

Built in test 8 for clips and video layers, in the clip's Speed panel rather than as a lane under it (more room for a finger), with
ready-made curves. Not yet: running backwards, and the same lane for other settings.

### Looks (his request)

A look = colour settings + filters + VFX in their order + their music reactions. One strength slider. Saved in the app
and as a file, so it moves between phone and PC.

### The Age series (his request: filters that simulate age, wear, real video)

Each has one *Age* slider, fresh to ruined, plus separate wear controls.

- **Film**: silent 1910s, Super 8, 16mm, faded 70s print, burnt or damaged film
- **Tape and TV**: 50s black-and-white TV, VHS (in the test), worn VHS copy, 90s camcorder
- **Digital**: early webcam, old phone video, CCTV, corrupted file

### The Dark suite (his request: dystopian, sci-fi, apocalyptic and gritty, for doom and metal)

His measure: "Tasteful, quality is better than over the top and cartoonish." So each is built on what film, lenses, weather or broken
machines really do, starts restrained, and was judged on photographs of a face, a night scene, a garage and a figure outdoors.

- **Filters**: Ash and iron, Black metal, Tintype, Furnace, Wasteland, Fallout, Corroded, Cold future, Night vision, Machine eye
- **FX**: Smoke, Falling ash, Embers, Hard rain, Lens streaks, Searchlight, Scanner, Interference, Dark trails, Tremor, Closing dark, Cracked glass
- **Transitions**: To ash, Power failure, Through smoke, Shockwave, Fracture, Scan
- **Looks**: Funeral doom, Forest tape 1993, After the bomb, Dead colony, The forge, Last transmission

### Fractal clips (his idea)

"Add fractal" is a clip type, not a section of the app: trimmed, layered, blended and aged like any clip, on the same
beat grid. Fractal Video's evaluator works a frame out purely from the time in the song, which is what a clip needs.
Rough preview while editing, best quality in the render (Quicker or Finer; a phone begins with Quicker). Only
shape, colours, camera and what it reacts to are shown here; Fractal Video stays its own app and its scenes open here. No VR.

Built in test 17. Its answer to the music is three choices, not Fractal Video's table of routes: what it follows (bar, beat, hit, or how loud the song is),
a feel (Calm, Pulse, Punch, Wild) that sets the sliders below it, and how long a kick lasts; a loop button plays two bars over and over while it is set.
What moves by itself is counted in bars (one turn of the camera in 4 to 64 bars). He asked for a good balance between tunability and usability.
He also asked about a C++ program for Windows beside this: the advice is to keep one program, and to wrap this one as a Windows program first if a Pro version is wanted. Not decided by him yet.

How it stays within a phone's means: it is drawn by the same graphics context straight into one sheet of the preview's size,
so it takes a few megabytes and no decoder; 30 pictures a second; smaller while playing when the phone cannot keep up, before anything else is
made smaller; in strips of 180,000 points, so that no piece of work is long enough for the phone to take the graphics away; one shader per shape,
made in the background, at most eight kept; the pictures of the shapes are made beforehand (`fractals.jpg`). Freeze was left out: not needed as
far as can be seen here. Take it up if a real phone struggles. Not brought along: pictures behind the scene, the auto-flight. Key markers and bass, mids and highs came in 0.19, on every setting; in 0.20 also on filters, effects, colour and looks.

So the timeline must, from step 2, treat a clip as *something that gives a picture at time t*, not as a file.

## How it is built

- Plain JavaScript modules, no build step. `js/timeline.js` (pure: grid, snapping, what shows when) and `js/beat.js`
  (analysis) run in Node too: `npm run check`.
- `js/media.js` reads files with **Mediabunny** (`vendor/`, MPL-2.0, version 1.66.8), which uses the browser's own hardware
  decoders. Files are read in pieces, never whole.
- `js/compositor.js` (WebGL2) draws a frame. Preview and export use the same code.
- `js/export.js` writes an MP4 frame by frame to the browser's private storage (memory only if that is refused).
- Beat analysis is adapted from `fractal-video/js/audio.js`. It assumes a steady tempo.
- A transition *lands* on the beat: it is finished when the beat hits, as in Fractal Video.

## Working with the owner

Judge for each piece of work whether Fable would do it better, and ask him to switch when needed. Merge only when he says so.
