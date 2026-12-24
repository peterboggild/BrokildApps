# Music Video Maker, test 3

A beat-synced video editor in the browser, for iPhone (iOS 26 or newer) and PC (Chrome or Edge). This is **the
first three parts of step 2 in `PLAN.md`**: still a test, now with the real editor's workflow.

It does: clips, a song with automatic tempo, beats and bars, cuts that snap to them, time signatures, tap to cut, splitting, undo, sliding the footage under
a clip, ripple; six transitions, each cut with its own kind and length; a filter, colour and a stack of FX, on the whole
video or on one clip, kicking with the music; saved looks; four canvas shapes, a low-resolution preview, and a render to MP4. Up to four lanes of layers lie over the clips: videos, photos and
texts, moved, sized and turned on the picture, with blend modes, opacity, fades and a look of their own. It does not yet: save a project or play the clips' own sound (only the song is heard).

Files stay on the device. Only looks and favourites are kept between visits, so do not reload in the middle of something.

After a render, **Copy report** gives the speed and formats; that is the result the test is for.

    To run it: any static server, e.g.  npx serve .
    To add a filter, an FX or a transition: one entry in js/effects.js (its head explains how).
    npm run check           tempo, snapping and timeline logic (Node only)
    npm run check:browser   the whole path in Chromium; needs playwright and ffmpeg

Reading and writing video files: [Mediabunny](https://mediabunny.dev) 1.66.8, MPL-2.0, unmodified, in `vendor/`.
