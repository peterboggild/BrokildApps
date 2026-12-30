# FractalViewer

The fractals of Syn on their own, made for iPhone: look at them, change them, colour them, put filters and effects on them. Movies are made from keyframes; nothing follows a beat.

Two sticks fly: the left one forwards, back and to the sides, the right one up, down and round, slower the nearer the shape is (on a computer W A S D, R F, Q E). One finger turns, two fingers zoom, move and roll, double tap puts the view back. The ⛶ button hides the tools. On iPhone, add it to the Home Screen (Share, Add to Home Screen) to have it without browser bars.

The ⤓ button makes a finished picture: up to 4K on a phone (8K on a computer), a quality scale from Fast to Fabulous (4 to 120 looks at every point, longer ray marching, finer surface), lens blur with tap to focus, and soft shadows. It is worked out on the graphics chip a small tile at a time (`render` in `js/engine.js`).

Movie: choose format, resolution, quality and the frames between keyframes, tap Start, and double tap the picture for each keyframe; Render makes an MP4. `js/movie.js` works out what is between two keyframes (two single shapes morph into each other; where that is impossible, as with pairs, the pictures dissolve), `js/film.js` writes the file with Mediabunny, as Syn does.

Filters, FX and looks are Syn's, plus those in `js/effects-more.js`.

No build step. `syn/` holds copies of Syn's code; `js/engine.js` draws, `js/app.js` is the screen.
