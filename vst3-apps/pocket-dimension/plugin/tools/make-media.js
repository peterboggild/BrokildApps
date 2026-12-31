/*  The pictures, the film and the sound clips of the page and the manual, from their sources. Needs ffmpeg.

        node tools/make-media.js plates <png folder>      img/*.jpg and the card's picture   (after shoot-plates.js)
        node tools/make-media.js film <ten.mp4>           img/dimensions.mp4 under 8 MB, and its first picture
        node tools/make-media.js audio <demo folder>      audio/*.mp3                                                  */
'use strict';
const { execFileSync } = require('child_process'), fs = require('fs'), path = require('path'), os = require('os');
const SITE = path.resolve(__dirname, '../..'), IMG = path.join(SITE, 'img'), AUDIO = path.join(SITE, 'audio');
const CARD = path.resolve(SITE, '../../assets/app-previews/pocket-dimension.jpg');
const ff = a => execFileSync('ffmpeg', ['-y', '-v', 'error', ...a], { stdio: 'inherit' });
const kb = f => (fs.statSync(f).size / 1024).toFixed(0).padStart(6) + ' KB  ' + path.relative(SITE, f);
const [, , what, src] = process.argv;
if (! src || ! fs.existsSync(src)) { console.error('usage: node tools/make-media.js plates|film|audio <source>'); process.exit(1); }

if (what === 'plates') {
  fs.mkdirSync(IMG, { recursive: true });
  for (const f of fs.readdirSync(src).filter(f => f.endsWith('.png'))) {
    const n = path.basename(f, '.png'), w = /^dim-/.test(n) ? 1000 : /^(shut|half|wide)$/.test(n) ? 1100 : n === 'settings' ? 1000 : 1900, out = path.join(IMG, n + '.jpg');
    ff(['-i', path.join(src, f), '-vf', `scale=${w}:-2:flags=lanczos`, '-q:v', '3', '-frames:v', '1', out]); console.log(kb(out));
  }
  ff(['-i', path.join(src, 'panel.png'), '-vf', 'crop=2800:1575:0:0,scale=1280:720:flags=lanczos', '-q:v', '3', '-frames:v', '1', CARD]); console.log(kb(CARD));
}
if (what === 'film') {
  fs.mkdirSync(IMG, { recursive: true });
  const out = path.join(IMG, 'dimensions.mp4'), log = path.join(fs.mkdtempSync(path.join(os.tmpdir(), 'pocket-film-')), 'pass');
  const secs = +execFileSync('ffprobe', ['-v', 'error', '-show_entries', 'format=duration', '-of', 'csv=p=0', src], { encoding: 'utf8' });
  const v = Math.floor(7.2 * 8192 / secs - 128) + 'k', enc = ['-i', src, '-vf', 'scale=1120:-2:flags=lanczos', '-c:v', 'libx264', '-preset', 'veryslow', '-b:v', v, '-pix_fmt', 'yuv420p', '-passlogfile', log];
  ff([...enc, '-pass', '1', '-an', '-f', 'null', '-']); ff([...enc, '-pass', '2', '-c:a', 'aac', '-b:a', '128k', '-movflags', '+faststart', out]);
  ff(['-ss', '20.5', '-i', src, '-frames:v', '1', '-vf', 'scale=1120:-2:flags=lanczos', '-q:v', '3', path.join(IMG, 'dimensions.jpg')]);
  console.log(kb(out), secs.toFixed(1) + ' s, ' + v); if (fs.statSync(out).size > 8e6) { console.error('over 8 MB'); process.exit(1); }
}
if (what === 'audio') {
  fs.mkdirSync(AUDIO, { recursive: true });
  const C = { '21 ': 'arrangement-145', '22 ': 'arrangement-half-time', '23 ': 'arrangement-slow', '02 FALLING': 'liu-falling', '07 LANDING': 'carroll-landing', '08 SUSPENDED': 'dick-suspended', '11 FAMILY': 'family', '12 RIFT': 'rift' };
  const all = fs.readdirSync(src); let i = 0;
  for (const k in C) {
    const f = all.find(f => f.startsWith(k) && f.endsWith('.wav')); if (! f) { console.error('no file for ' + k); process.exit(1); }
    const out = path.join(AUDIO, `pocket-dimension-${String(++i).padStart(2, '0')}-${C[k]}.mp3`);
    ff(['-i', path.join(src, f), '-map_metadata', '-1', '-c:a', 'libmp3lame', '-b:a', '160k', out]); console.log(kb(out));
  }
}
