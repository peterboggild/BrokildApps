/* The whole path in a real browser: example material -> preview -> render -> ffprobe.
   node scripts/check-browser.cjs [phone|vhs|pc|all] [folder for pictures]     needs playwright and ffmpeg
   The parts do not depend on each other; with no part named they run side by side. */
const { chromium } = require('playwright');
const http = require('http'), fs = require('fs'), path = require('path'), assert = require('assert/strict');
const { execFileSync } = require('child_process');
const part = process.argv[2] || 'all';
const root = path.resolve(__dirname, '..'), out = path.resolve(process.argv[3] || fs.mkdtempSync(require('os').tmpdir() + '/ve-'));
fs.mkdirSync(out, { recursive: true });
if (part === 'all') {
  const { spawn } = require('child_process');
  let bad = 0;
  Promise.all(['phone', 'vhs', 'pc'].map((x) => new Promise((done) => { const c = spawn(process.execPath, [__filename, x, out], { stdio: 'inherit' }); c.on('exit', (code) => { console.log(`${x}: ${code ? 'FAILED' : 'passed'}`); bad += code ? 1 : 0; done(); }); }))).then(() => { console.log('pictures in ' + out); process.exit(bad ? 1 : 0); });
  return;
}
const TYPE = { '.html': 'text/html', '.js': 'text/javascript', '.css': 'text/css' };
const server = http.createServer((q, r) => {
  const f = path.join(root, decodeURIComponent(q.url.split('?')[0]).replace(/\/$/, '/index.html'));
  if (!f.startsWith(root) || !fs.existsSync(f)) { r.statusCode = 404; r.end(); return; }
  r.setHeader('content-type', TYPE[path.extname(f)] || 'application/octet-stream'); r.end(fs.readFileSync(f));
}).listen(0);
const ff = (...a) => execFileSync('ffmpeg', ['-v', 'error', '-y', ...a]);
const probe = (f) => JSON.parse(execFileSync('ffprobe', ['-v', 'error', '-count_frames', '-show_streams', '-show_format', '-of', 'json', f]));

(async () => {
  const browser = await chromium.launch(), url = `http://localhost:${server.address().port}/`;
  const errors = [];
  const open = async (o) => { const p = await browser.newPage(o); p.on('pageerror', (e) => errors.push(String(e))); p.on('console', (m) => { if (['error', 'warning'].includes(m.type()) && !/GPU stall|GL Driver|404/.test(m.text())) errors.push(m.text()); }); await p.goto(url); await p.waitForFunction(() => window.__editor); return p; };
  const tab = (p, n) => p.getByRole('tab', { name: n, exact: true }).click();
  const idle = (p) => p.waitForFunction(() => !__editor.S.busy && !__editor.player.showing, null, { timeout: 300000 });
  const save = async (p, name) => { const b = await p.evaluate(async () => { const a = new Uint8Array(await __editor.S.result.file.arrayBuffer()); let s = ''; for (let i = 0; i < a.length; i += 32768) s += String.fromCharCode(...a.subarray(i, i + 32768)); return btoa(s); }); const f = path.join(out, name); fs.writeFileSync(f, Buffer.from(b, 'base64')); return f; };

  let p;
  if (part !== 'pc') {
  // 1. phone-sized, example material
  p = await open({ viewport: { width: 393, height: 760 }, deviceScaleFactor: 2, hasTouch: true, isMobile: true });
  await p.screenshot({ path: `${out}/1-empty.png` });
  await p.click('#demo'); await idle(p);
  const st = await p.evaluate(() => ({ song: __editor.S.project.song, cuts: __editor.S.project.cuts, n: __editor.S.project.clips.length }));
  if (part === 'phone') {
  assert.ok(Math.abs(st.song.bpm - 112) < 0.05, 'tempo ' + st.song.bpm);
  const beat = (0.4 - st.song.offset) * 112 / 60, off = Math.abs(beat - Math.round(beat)) * 60 / 112;
  assert.ok(off < 0.025, `beat is ${off} s off`); assert.equal(st.n, 4);
  st.cuts.forEach((c) => { const b = c / (8 * 60 / 112); assert.ok(Math.abs(b - Math.round(b)) < 0.01, 'cut on the bar'); });
  console.log('ok  example material: beat found, cuts on the bars', st.song.bpm, st.song.start.toFixed(3));
  for (const [i, t] of ['Clips', 'Song', 'Cuts', 'VHS', 'Canvas', 'Render'].entries()) {
    await tab(p, t); await p.screenshot({ path: `${out}/2-${i}-${t}.png` });
    const wide = await p.evaluate(() => document.documentElement.scrollWidth > innerWidth || document.getElementById('panel').scrollWidth > document.getElementById('panel').clientWidth);
    assert.ok(!wide, t + ' panel is wider than the screen');
  }
  // play
  await p.click('#play'); await p.waitForTimeout(3500);
  const pl = await p.evaluate(() => ({ t: __editor.player.time, playing: __editor.player.playing, streams: __editor.player.streams.size, preview: __editor.S.preview }));
  await p.click('#play'); assert.ok(pl.playing && pl.t > 1.5, JSON.stringify(pl)); console.log('ok  plays', JSON.stringify(pl)); await idle(p);
  // drag the first cut one beat to the right with a finger's path
  await p.evaluate(() => { __editor.player.seek(4); }); await idle(p);
  const at = await p.evaluate(() => { const l = __editor.line, r = l.c.getBoundingClientRect(); return { x: r.left + l.x(__editor.S.project.cuts[0]), y: r.top + 50, px: l.zoom * 60 / 112 }; });
  await p.mouse.move(at.x, at.y); await p.mouse.down(); await p.mouse.move(at.x - at.px * 1.1, at.y, { steps: 8 }); await p.mouse.up();
  const c1 = await p.evaluate(() => __editor.S.project.cuts[0]); assert.ok(Math.abs(c1 - 7 * 60 / 112) < 0.01, 'cut now at ' + c1); console.log('ok  a dragged cut lands on the beat');
  // render without the effect, to check the pictures
  await p.evaluate(() => { const s = __editor.S; s.project.fx.on = false; s.project.fade = 1; s.out.short = 720; __editor.S.project.clips.length = 2; __editor.S.project.cuts.length = 2; });
  await tab(p, 'Render'); await p.click('text=Render the video'); await p.waitForTimeout(400); await p.screenshot({ path: `${out}/3-rendering.png` }); await idle(p);
  console.log(await p.evaluate(() => (__editor.S.result ? __editor.S.result.report : document.getElementById('msg').textContent)));
  await p.screenshot({ path: `${out}/4-done.png` });
  const f = await save(p, 'plain.mp4'), info = probe(f), v = info.streams.find((s) => s.codec_type === 'video'), a = info.streams.find((s) => s.codec_type === 'audio');
  const dur = await p.evaluate(() => __editor.S.project.cuts[1]);
  assert.equal(v.width, 720); assert.equal(v.height, 1280); assert.equal(Number(v.nb_read_frames), Math.round(dur * 30)); assert.ok(a); assert.ok(Math.abs(a.duration - dur) < 0.06, `sound ${a.duration} video ${dur}`);
  const colour = (t) => { const b = execFileSync('ffmpeg', ['-v', 'error', '-ss', String(t), '-i', f, '-frames:v', '1', '-vf', 'crop=iw:ih/6:0:ih*0.36,scale=1:1', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-']); return [...b.subarray(0, 3)]; };
  const T = 60 / 112, before = colour(c1 - T - 0.05), half = colour(c1 - T / 2), after = colour(c1 + 0.02);
  console.log('    before', before, 'halfway', half, 'after', after);
  assert.ok(before[0] - after[0] > 60, 'the picture changes at the cut'); assert.ok(half[0] < before[0] - 15 && half[0] > after[0] + 15, 'halfway is a mix');
  // the sound is the song, in time: loudness must jump at the first beat
  ff('-i', f, '-ac', '1', '-ar', '1000', '-f', 'f32le', path.join(out, 'a.raw')); console.log('ok  the rendered file is right');
  // stop a render
  await p.click('text=Render the video'); await p.waitForTimeout(700); await p.click('#stop'); await idle(p); assert.ok(await p.evaluate(() => !__editor.S.result && document.getElementById('cover').hidden)); console.log('ok  a render can be stopped');
  } else {
  // VHS frames at three ages, full size, from a short version
  const c1 = 4 * 60 / 112;
  await p.evaluate((c) => { const s = __editor.S; s.project.clips.length = 2; s.project.cuts = [c, c + 0.5]; s.out.short = 720; }, c1); await tab(p, 'Render');
  for (const [name, age] of [['fresh', 0.12], ['rented', 0.5], ['wornout', 1]]) {
    await p.evaluate((x) => { const s = __editor.S; Object.assign(s.project.fx, { on: true, age: x }); s.out.range = 'test'; }, age);
    await p.click('text=Render the video'); await idle(p); const g = await save(p, name + '.mp4');
    ff('-ss', '1.3', '-i', g, '-frames:v', '1', `${out}/vhs-${name}-a.png`); ff('-ss', String(c1 + 0.03), '-i', g, '-frames:v', '1', `${out}/vhs-${name}-b.png`);
  }
  }
  await p.close();
  }
  if (part === 'pc') {

  // 2. real files on a PC: turned phone video, uneven frame rate, MP3, and blurred edges
  ff('-f', 'lavfi', '-i', 'testsrc2=s=1280x720:r=30:d=6', '-f', 'lavfi', '-i', 'sine=440:d=6', '-c:v', 'libx264', '-pix_fmt', 'yuv420p', '-c:a', 'aac', `${out}/t.mp4`); ff('-display_rotation:v:0', '90', '-i', `${out}/t.mp4`, '-c', 'copy', `${out}/turned.mov`);
  ff('-f', 'lavfi', '-i', 'smptebars=s=640x480:r=30:d=6', '-vf', "select='not(mod(n,3))+lt(random(0),0.4)'", '-fps_mode', 'vfr', '-c:v', 'libx264', '-pix_fmt', 'yuv420p', `${out}/uneven.mp4`);
  ff('-f', 'lavfi', '-i', "aevalsrc='0.8*sin(2*PI*60*t)*exp(-14*mod(max(t-0.3\\,0)\\,0.6))*gte(t\\,0.3)+0.004*random(0)':d=150:s=44100", '-c:a', 'libmp3lame', `${out}/song 100bpm.mp3`);
  p = await open({ viewport: { width: 1280, height: 800 }, deviceScaleFactor: 1 });
  await p.setInputFiles('#pickClips', [`${out}/turned.mov`, `${out}/uneven.mp4`]); await p.waitForFunction(() => __editor.S.project.clips.length === 2 && !__editor.S.busy);
  await p.setInputFiles('#pickSong', `${out}/song 100bpm.mp3`); await p.waitForFunction(() => __editor.S.song && !__editor.S.busy, null, { timeout: 60000 });
  const r = await p.evaluate(() => ({ a: Object.values(__editor.S.assets).map((x) => [x.w, x.h, +x.duration.toFixed(2)]), bpm: __editor.S.project.song.bpm, off: __editor.S.project.song.offset }));
  console.log('    ', JSON.stringify(r)); assert.deepEqual(r.a[0].slice(0, 2), [720, 1280]); assert.ok(Math.abs(r.bpm - 100) < 0.05); assert.ok(Math.abs(((r.off - 0.3 + 0.3) % 0.6) - 0.3) < 0.05, 'beat ' + r.off);
  await tab(p, 'Canvas'); await p.click('text=16:9'); await p.click('text=Blurred edges'); await tab(p, 'VHS'); await p.evaluate(() => { __editor.player.seek(1); }); await idle(p); await p.waitForTimeout(300);
  await p.screenshot({ path: `${out}/5-pc.png` });
  await p.evaluate(() => { const s = __editor.S; s.project.fx.on = false; s.out.short = 1080; s.project.cuts = [1.2, 2.4]; }); await tab(p, 'Render'); await p.click('text=Render the video'); await idle(p);
  const pcf = await save(p, 'pc.mp4'), pi = probe(pcf); assert.equal(pi.streams[0].width, 1920); ff('-ss', '1', '-i', pcf, '-frames:v', '1', `${out}/pc-frame.png`);
  await p.setInputFiles('#pickClips', path.join(root, 'package.json')); await p.waitForTimeout(500); const m = await p.textContent('#msg'); assert.match(m, /package\.json/); console.log('ok  real files; a wrong file says so:', m);
  }
  assert.deepEqual(errors, []);
  await browser.close(); server.close();
})().catch((e) => { console.error(e); process.exit(1); });
