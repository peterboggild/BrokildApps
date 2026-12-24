# Video editor (working title), test 1

A beat-synced video editor in the browser, for iPhone (iOS 26 or newer) and PC (Chrome or Edge). This is **step 1 of
`PLAN.md`: a test**, not the editor. It exists to show how fast and how far a real phone can go.

It does: clips, a song with automatic tempo, beats and bars, cuts that snap to them, crossfades that land on the beat,
a VHS effect with an Age slider that kicks with the music, four canvas shapes, a low-resolution preview, and a render to
MP4. It does not yet: save a project, undo, or play the clips' own sound (only the song is heard).

Files stay on the device. Nothing is saved between visits, so do not reload in the middle of something.

After a render, **Copy report** gives the speed and formats; that is the result the test is for.

    To run it: any static server, e.g.  npx serve .
    npm run check           tempo, snapping and timeline logic (Node only)
    npm run check:browser   the whole path in Chromium; needs playwright and ffmpeg

Reading and writing video files: [Mediabunny](https://mediabunny.dev) 1.66.8, MPL-2.0, unmodified, in `vendor/`.
