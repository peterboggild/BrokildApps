/*  A film of the pocket with its sound:  node test/film.js <folder> <SOUND> [way ...]     (way: book, live, lines; +film behind it: with Super 8)
    The engine plays a phrase (pdpanel film) and gives the sound and what the meter shows, 30 times a second; the panel is
    drawn from that picture by picture with its clock turned by hand, so every picture is one the panel would show, but the
    film is NOT a recording of a running window.  With two ways also both above each other.  Needs ffmpeg.             */
const { open, wait } = require('./panelpage.js'), fs = require('fs'), path = require('path'), { spawnSync, spawn } = require('child_process');
const [, , dir, sound, ...w] = process.argv, ways = w.length ? w : ['live+film'], EXE = process.env.PDPANEL || 'C:/Users/peter/b/_build/PocketDimension/plugin/Release/pdpanel.exe';
const run = a => { const r = spawnSync('ffmpeg', ['-y', '-v', 'error', ...a], { encoding: 'utf8' }); if (r.status) throw new Error(r.stderr); };
(async () => {
  fs.mkdirSync(dir, { recursive: true }); const wav = path.join(dir, 'phrase.wav'), g = spawnSync(EXE, ['film', sound, wav], { encoding: 'utf8', maxBuffer: 1 << 28 }); if (g.status !== 0) throw new Error('pdpanel: ' + g.status); const F = JSON.parse(g.stdout), files = [];
  for (const way of ways) {
    const o = await open({ dpr: 1 }), pg = o.pg; await pg.evaluate((F, way) => { __PD.S.picture = way.replace('+film', ''); __PD.S.film = way.endsWith('+film'); __N.load(F.sound); __N.fire('hostParam', { zip: F.zip }); document.activeElement && document.activeElement.blur(); }, F, way); await pg.mouse.move(1390, 955);
    await pg.waitForFunction("(() => { const g = __PD.S.sound.look; return ! Fractal.WAYS[g] || __PD.S.picture === 'lines' || (__PD.S.picture === 'live' ? __PD.Light.live(g) : __PD.Light.book() === g); })()", { timeout: 9000 }).catch(() => {}); await wait(1500); await pg.evaluate(() => { window.__T = performance.now(); performance.now = () => __T; window.requestAnimationFrame = () => 0; });
    const f = path.join(dir, way + '.mp4'), ff = spawn('ffmpeg', ['-y', '-v', 'error', '-f', 'image2pipe', '-framerate', '30', '-c:v', 'png', '-i', '-', '-i', wav, '-c:v', 'libx264', '-crf', '17', '-preset', 'slow', '-pix_fmt', 'yuv420p', '-c:a', 'aac', '-b:a', '192k', '-movflags', '+faststart', '-shortest', f], { stdio: ['pipe', 'inherit', 'inherit'] });
    for (let i = 0; i < F.frames.length; ++i) { await pg.evaluate(m => { __N.fire('meter', m); __T += 33.334; __PD.frame(__T); }, F.frames[i]); const b = await pg.screenshot({ clip: { x: 20, y: 4, width: 1360, height: 436 }, optimizeForSpeed: true }); if (! ff.stdin.write(b)) await new Promise(r => ff.stdin.once('drain', r)); if ([48, 270, 465].includes(i)) fs.writeFileSync(path.join(dir, `${way}-${(i / 30).toFixed(1)}s.png`), b); }
    ff.stdin.end(); await new Promise(r => ff.on('close', r)); console.log(f, (await pg.evaluate(() => __errors)).length, 'errors'); files.push(f); await o.close();
  }
  if (files.length === 2) run(['-i', files[0], '-i', files[1], '-filter_complex', '[0:v][1:v]vstack=inputs=2,scale=1280:-2[v]', '-map', '[v]', '-map', '0:a', '-c:v', 'libx264', '-crf', '18', '-preset', 'slow', '-pix_fmt', 'yuv420p', '-c:a', 'copy', '-movflags', '+faststart', path.join(dir, ways.join('-above-') + '.mp4')]);
})().catch(e => { console.error(e); process.exit(1); });
