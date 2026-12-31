# FractalViewer

The fractals of Syn on their own, made for iPhone: look at them, change them, colour them, put filters and effects on them. Movies are made from keyframes; nothing follows a beat.

Two sticks fly: the left one forwards, back and to the sides, the right one up, down and round, slower the nearer the shape is (on a computer W A S D, R F, Q E). One finger turns, two fingers zoom, move and roll, double tap puts the view back. The ⛶ button hides the tools. On iPhone, add it to the Home Screen (Share, Add to Home Screen) to have it without browser bars.

The ⤓ button makes a finished picture: up to 4K on a phone (8K on a computer), a quality scale from Fast to Fabulous (4 to 120 looks at every point, longer ray marching, finer surface), lens blur with tap to focus, and soft shadows. It is worked out on the graphics chip a small tile at a time (`render` in `js/engine.js`).

Movie: choose format, resolution, quality and the frames between keyframes, tap Start, and double tap the picture for each keyframe; Render makes an MP4. `js/movie.js` works out what is between two keyframes (two single shapes morph into each other; where that is impossible, as with pairs, the pictures dissolve), `js/film.js` writes the file with Mediabunny, as Syn does.

Background: None keeps the sky set under Light. Universe puts a sky worked out from numbers behind the fractal: stars (how many, size, colours, glints), the Milky Way with dark dust, glowing gas, and up to four each of suns, planets (six kinds, with or without rings) and galaxies, placed anywhere. The first sun takes the place of the scene's own light, shadows and all, and lights the planets; more suns add their own light. Picture puts one of your own there, flat or as a 360° picture all round; it is kept in the browser (one picture, shared by everything saved). All of it is infinitely far away, is drawn by small programs of its own (`js/sky.js`) with the fractal laid over it, never inside the fractal's shader: that is already as large as a phone can bear. On the screen the Milky Way and gas are looked up on a cube that is worked out once; finished pictures and movies work everything out afresh. If the phone gives up while a background is on, the background is turned off. Keyframes hold the sky too: what is in both moves and changes, what is in one only comes or goes.

Filters, FX and looks are Syn's, plus those in `js/effects-more.js`.

Shapes are Syn's, changed by `js/shapes-more.js`: it adds the Spaceships group (six ships and stations, each made of smaller copies of itself) and takes the three shapes with nothing fractal in them (Skyline, Turbine, Piston field) out of the menus; a saved picture that uses one still opens. The small pictures in the menu are `shapes.jpg`; after a change to the shapes make it again with `node scripts/shape-sheet.cjs` (needs Playwright).

No build step. `syn/` holds copies of Syn's code; `js/engine.js` draws, `js/app.js` is the screen.
