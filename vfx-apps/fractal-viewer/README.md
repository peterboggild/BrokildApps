# FractalViewer

The fractals of Syn on their own, made for iPhone: look at them, change them, colour them, put filters and effects on them. No video, no key markers, nothing follows a beat.

One finger turns, two fingers zoom, move and roll, double tap puts the view back. The ⛶ button hides the tools. On iPhone, add it to the Home Screen (Share, Add to Home Screen) to have it without browser bars.

The ⤓ button makes a finished picture: up to 4K on a phone (8K on a computer), a quality scale from Fast to Fabulous (4 to 120 looks at every point, longer ray marching, finer surface), lens blur with tap to focus, and soft shadows. It is worked out on the graphics chip a small tile at a time (`render` in `js/engine.js`).

No build step. `syn/` holds copies of Syn's code; `js/engine.js` draws, `js/app.js` is the screen.
