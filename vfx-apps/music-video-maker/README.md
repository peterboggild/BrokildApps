# Syn 0.53

Syn (until test 17: Music Video Maker) is a beat-synced music video editor in the browser, beside Spor, Sigt and Snit, for iPhone (iOS 26 or newer) and PC (Chrome or Edge). What was planned, and what is built of it,
stands in `PLAN.md`.

It does: clips, a song with automatic tempo, beats and bars, cuts that snap to them, time signatures, tap to cut, splitting, undo, sliding the footage under
a clip, ripple; twenty-two transitions, each cut with its own kind and length; a filter, colour and a stack of FX, on the whole
video or on one clip, kicking with the music; saved looks; four canvas shapes, a low-resolution preview, and a render to MP4. Up to eight lanes of layers lie over the clips: videos, photos and
texts, moved, sized and turned on the picture as the clips can be (two fingers with nothing chosen zoom the canvas instead), with blend modes, opacity, fades and a look of their own. Projects are saved by themselves. Clips can be heard beside the song, each with a level and a mute.
An effect can also lie on a lane, with a beginning, an end and fades of its own; it works on everything below it.
Two effects work on a part of the picture that is painted on it (`js/area.js`, `js/effects-blow.js`): Blow away turns it to dust that a wind carries off, Into the wall lets the dust land elsewhere as a shadow of the same shape. They are mathematics only.
A clip can also be a fractal: no file, 41 shapes (Fractal Skyline: Skyline's towers with fractal windows), or two of them put together, with 14 pairs ready made, drawn from the time in the song and moving with the beat, as a picture of its own or see-through on top of the
clips (`js/fractal.js`; the shapes, colours and light are plain copies from `../fractal-video/js`, in `vendor/fractal/`).
Every setting of a fractal, a filter, an effect, the colour and a whole look can change over time with key markers and follow the bar, beat, hits, level, bass, mids or highs of the song (`js/key-view.js`).
The keys and the mouse zoom, focus and move the view as in Spor and Snit (Ctrl + wheel, the middle button, + − and Z, in the part that was clicked last), listed under Keys.
On a large screen the timeline stands still and the playhead moves, effects are dragged from the panel onto a clip, a lane or a cut, and a render can be up to 4K.
On Windows a small program, Syn++ (`native/`, C++), does for Syn what the PC does better than the browser: it makes the finished video (H.264, HEVC, AV1, ProRes and DNxHR, up to 4K) and it makes slow motion smoother (the pictures in between, with RIFE).
A clip or video layer can have a speed curve, drawn on the beat grid from standing still to 8 times as fast; its sound follows like a tape (`js/speed.js`).

Files stay on the device. A saved project holds the edit, the song and the photos, and points to the video clips. Chrome and
Edge on a PC find the clips again by themselves; on a phone, or in another browser, the app keeps copies, since it cannot find them there. Either can be
chosen under Projects, and "Save as a file" puts everything in one `.videoproject` file (see `js/storage.js`).

After a render, or under Projects at any time, **Copy report** gives the speed and formats, for finding out why something is slow or stuck.

    To run it: any static server, e.g.  npx serve .
    To add a filter, an FX or a transition: one entry in js/effects.js, js/effects-dark.js for the dark ones, js/effects-drawn.js for the drawn ones, or js/effects-cinema.js for Neon noir and Metropolis (the head of the first explains how).
    npm run check           tempo, snapping and timeline logic (Node only)
    npm run check:browser   the whole path in Chromium; needs playwright and ffmpeg

Reading and writing video files: [Mediabunny](https://mediabunny.dev) 1.66.8, MPL-2.0, unmodified, in `vendor/`.
