/*  The pictures and the sound clips of the page and the manual, from their sources. Needs ffmpeg.

        node tools/make-media.js plates <png folder>      img/*.jpg and the card's picture   (after shoot-plates.js)
        node tools/make-media.js audio <demo folder>      audio/*.mp3                                                  */
'use strict';
const { execFileSync } = require('child_process'), fs = require('fs'), path = require('path');
const SITE = path.resolve(__dirname, '../..'), IMG = path.join(SITE, 'img'), AUDIO = path.join(SITE, 'audio');
const CARD = path.resolve(SITE, '../../assets/app-previews/angst.jpg');
const ff = a => execFileSync('ffmpeg', ['-y', '-v', 'error', ...a], { stdio: 'inherit' });
const kb = f => (fs.statSync(f).size / 1024).toFixed(0).padStart(6) + ' KB  ' + path.relative(SITE, f);
const [, , what, src] = process.argv;
if (! src || ! fs.existsSync(src)) { console.error('usage: node tools/make-media.js plates|audio <source>'); process.exit(1); }

if (what === 'plates') {
  fs.mkdirSync(IMG, { recursive: true });
  const W = { '': 1900, 'skin-black': 1000, 'skin-red': 1000, 'skin-green': 1000, 'skin-bone': 1000, 'skin-steel': 1000, cracks: 1100, display: 1200, rack: 1400, settings: 1600 };
  for (const n of ['panel', 'display', 'attack', 'oscillators', 'shape', 'motion', 'end', 'learn', 'settings', 'cracks', 'rack', 'skin-black', 'skin-red', 'skin-green', 'skin-bone', 'skin-steel']) {
    const out = path.join(IMG, n + '.jpg');
    ff(['-i', path.join(src, n + '.png'), '-vf', `scale='min(iw,${W[n] || W['']})':-2:flags=lanczos`, '-q:v', '3', '-frames:v', '1', out]); console.log(kb(out));
  }
  ff(['-i', path.join(src, 'panel.png'), '-vf', 'crop=2800:1575:0:0,scale=1280:720:flags=lanczos', '-q:v', '3', '-frames:v', '1', CARD]); console.log(kb(CARD));
}
if (what === 'audio') {
  fs.mkdirSync(AUDIO, { recursive: true });
  const C = { '01 ': 'knuckle', '03 ': 'growls', '05 ': 'monolith-sludge', '08 ': 'soundtrack', '09 ': 'attack-button', '10 ': 'nine-panic-knobs', '11 ': 'six-drives', '14 ': 'beat' };
  const all = fs.readdirSync(src); let i = 0;
  for (const k in C) {
    const f = all.find(f => f.startsWith(k) && f.endsWith('.wav')); if (! f) { console.error('no file for ' + k); process.exit(1); }
    const out = path.join(AUDIO, `angst-${String(++i).padStart(2, '0')}-${C[k]}.mp3`);
    ff(['-i', path.join(src, f), '-map_metadata', '-1', '-c:a', 'libmp3lame', '-b:a', '160k', out]); console.log(kb(out));
  }
}
