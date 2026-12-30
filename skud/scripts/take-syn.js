/* Takes Syn's effect code as it is now into syn/js. Run it to get new filters from Syn; then look the photos over, as a look may have changed.
   syn/js/fractal.js is not Syn's: it is Skud's own stand-in and is left alone. */
const fs = require('fs'), path = require('path'), from = path.join(__dirname, '../../vfx-apps/music-video-maker/js'), to = path.join(__dirname, '../syn/js');
for (const f of ['effects.js', 'effects-dark.js', 'effects-drawn.js', 'effects-cinema.js', 'effects-film.js', 'effects-blow.js', 'area.js']) { fs.copyFileSync(path.join(from, f), path.join(to, f)); console.log(f); }
