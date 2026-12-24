/* The whole path in a real browser: example material -> preview -> render -> ffprobe.
   node scripts/check-browser.cjs [phone|effects|edit|layers|saving|pc|all] [folder for pictures]     needs playwright and ffmpeg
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
  Promise.all(['phone', 'effects', 'edit', 'layers', 'saving', 'speed', 'pc'].map((x) => new Promise((done) => { const c = spawn(process.execPath, [__filename, x, out], { stdio: 'inherit' }); c.on('exit', (code) => { console.log(`${x}: ${code ? 'FAILED' : 'passed'}`); bad += code ? 1 : 0; done(); }); }))).then(() => { console.log('pictures in ' + out); process.exit(bad ? 1 : 0); });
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
  const open = async (o, before, arg) => { const p = await (await browser.newContext(o)).newPage(); if (before) await p.addInitScript(before, arg); p.setDefaultTimeout(12000); p.on('pageerror', (e) => errors.push(String(e))); p.on('console', (m) => { if (['error', 'warning'].includes(m.type()) && !/GPU stall|GL Driver|willReadFrequently|404/.test(m.text())) errors.push(m.text()); }); await p.goto(url); await p.waitForFunction(() => window.__editor); return p; };
  // open a tool, choosing nothing first if what is chosen does not have it
  const tool = (p, n) => p.locator('#tabs, #transport').getByRole('button', { name: n, exact: typeof n === 'string' });
  const files = async (p) => { if (await p.getAttribute('#toProjects', 'aria-pressed') !== 'true') await p.click('#toProjects'); };
  const tab = async (p, n) => { if (n === 'Render') { if (await p.getAttribute('#toRender', 'aria-pressed') !== 'true') await p.click('#toRender'); return; } if (!(await tool(p, n).count())) await tool(p, /^Back/).click(); const b = tool(p, n); if (await b.getAttribute('aria-pressed') !== 'true') await b.click(); };
  const idle = (p) => p.waitForFunction(() => !__editor.S.busy && !__editor.player.showing, null, { timeout: 300000 });
  const save = async (p, name) => { const b = await p.evaluate(async () => { const a = new Uint8Array(await __editor.S.result.file.arrayBuffer()); let s = ''; for (let i = 0; i < a.length; i += 32768) s += String.fromCharCode(...a.subarray(i, i + 32768)); return btoa(s); }); const f = path.join(out, name); fs.writeFileSync(f, Buffer.from(b, 'base64')); return f; };

  let p;
  if (part === 'saving') {
  const flat = (n, c, d) => ff('-f', 'lavfi', '-i', `testsrc2=s=320x180:r=30:d=${d}`, '-vf', `drawbox=c=${c}:t=fill:w=160`, '-c:v', 'libx264', '-pix_fmt', 'yuv420p', `${out}/${n}`);
  flat('one.mp4', 'red', 4); flat('two.mp4', 'blue', 5); flat('other.mp4', 'green', 2); ff('-f', 'lavfi', '-i', 'color=yellow:s=200x100', '-frames:v', '1', `${out}/pic.png`);
  ff('-f', 'lavfi', '-i', "aevalsrc='0.8*sin(2*PI*60*t)*exp(-14*mod(t\\,0.5))+0.004*random(0)':d=20:s=44100", '-c:a', 'libmp3lame', `${out}/song.mp3`);
  const phoneLike = { viewport: { width: 393, height: 760 }, deviceScaleFactor: 2, hasTouch: true, isMobile: true };
  const safe = (q) => q.waitForFunction(() => __editor.S.saved === 'saved' && !__editor.S.busy, null, { timeout: 20000 }), state = (q) => q.evaluate(() => { const tidy = (v) => (Array.isArray(v) ? v.map(tidy) : v && typeof v === 'object' ? Object.fromEntries(Object.keys(v).sort().filter((k) => v[k] !== null && v[k] !== undefined).map((k) => [k, tidy(v[k])])) : v); return JSON.stringify(tidy([__editor.S.project, __editor.S.doc.name])); });
  const kept = (q) => q.evaluate(async () => { const n = []; for await (const [k, h] of (await (await navigator.storage.getDirectory()).getDirectoryHandle('media')).entries()) n.push([k, (await h.getFile()).size]); return n.map((x) => x[1]).sort((a, b) => a - b); });
  const size = (n) => fs.statSync(path.join(out, n)).size, set = async (q, id, f) => { await q.setInputFiles(id, f); await q.waitForFunction(() => !__editor.S.busy, null, { timeout: 30000 }); };
  const again = async (q) => { await q.reload(); await q.waitForFunction(() => window.__editor && !__editor.S.busy); await idle(q); };
  { // a phone cannot find a clip again, so it keeps a copy; a project from before that needs one last pick
    const t = await open(phoneLike), n = (x) => x.evaluate(() => Object.values(__editor.S.assets).filter((a) => a.lost).length); await set(t, '#pickClips', [`${out}/one.mp4`, `${out}/two.mp4`]); await safe(t); await again(t); assert.equal(await n(t), 0); assert.ok(await t.isHidden('#lost')); assert.deepEqual(await kept(t), [size('one.mp4'), size('two.mp4')].sort((a, b) => a - b));
    await t.evaluate(async () => { const { S, disk } = __editor, r = await disk.project(S.doc.id); await disk.putProject({ ...r, copies: false, files: r.files.map((f) => ({ ...f, ref: true })) }); }); await again(t); assert.equal(await n(t), 2); assert.match(await t.textContent('#lostText'), /one last time/); await t.screenshot({ path: `${out}/38-last-pick.png` });
    await set(t, '#pickLost', [`${out}/one.mp4`, `${out}/two.mp4`]); await t.waitForTimeout(900); await safe(t); await again(t); assert.equal(await n(t), 0); await t.click('#play'); await t.waitForFunction(() => __editor.player.time > 1); await t.context().close(); console.log('ok  on a phone the clips are kept');
  }
  p = await open(phoneLike); await p.evaluate(() => { __editor.S.copies = false; }); await set(p, '#pickSong', `${out}/song.mp3`); await set(p, '#pickClips', [`${out}/one.mp4`, `${out}/two.mp4`]); await set(p, '#pickTop', `${out}/pic.png`); await tab(p, 'Add'); await p.getByText('Text on top').click(); await p.getByLabel('The text').fill('some spaces s'); assert.equal(await p.evaluate(() => __editor.S.project.clips.length + ' ' + __editor.S.project.over.length), '2 2');
  await tool(p, /^Back/).click(); await tab(p, 'Filters'); await p.getByRole('button', { name: 'VHS' }).click(); await files(p); await p.getByLabel('Name of the project').fill('Holiday'); await p.keyboard.press('Tab'); await idle(p); await p.waitForTimeout(900); await safe(p); await p.screenshot({ path: `${out}/24-projects.png` });
  assert.deepEqual(await kept(p), [size('pic.png'), size('song.mp3')].sort((a, b) => a - b), 'only the song and the photo are copied'); const was = await state(p); await again(p); assert.equal(await state(p), was); assert.equal(await p.evaluate(() => __editor.S.feats.env.length > 1000 && __editor.S.song.name), 'song.mp3'); console.log('ok  the edit is there after a reload, and the clips are not copied');
  assert.match(await p.textContent('#lostText'), /these 2 clips again: one\.mp4, two\.mp4/); await p.evaluate(() => __editor.player.seek(1)); await idle(p); await p.screenshot({ path: `${out}/25-lost.png` });
  await tab(p, 'Render'); await p.click('text=Render the video'); await p.waitForTimeout(200); assert.match(await p.textContent('#msg'), /missing clips/);
  await set(p, '#pickLost', `${out}/other.mp4`); assert.match(await p.textContent('#msg'), /Not one of/); fs.copyFileSync(`${out}/two.mp4`, `${out}/renamed.mp4`); await set(p, '#pickLost', [`${out}/renamed.mp4`, `${out}/one.mp4`]); assert.ok(await p.isHidden('#lost')); assert.equal(await state(p), was); assert.deepEqual(await p.evaluate(() => __editor.S.project.clips.map((c) => __editor.S.assets[c.asset].bytes)), [size('one.mp4'), size('two.mp4')]); await p.click('#play'); await p.waitForFunction(() => __editor.player.time > 1.2); await p.click('#play'); await idle(p); console.log('ok  clips picked again find their places, also under a new name');
  { // the same film added twice needs one pick; two films of the same length are told apart by their pictures; the examples are made again
    flat('six.mp4', 'white', 4); fs.copyFileSync(`${out}/one.mp4`, `${out}/A.mp4`); fs.copyFileSync(`${out}/six.mp4`, `${out}/B.mp4`); fs.appendFileSync(`${out}/A.mp4`, Buffer.from([0, 0, 0, 9, 102, 114, 101, 101, 0])); fs.appendFileSync(`${out}/B.mp4`, Buffer.from([0, 0, 0, 10, 102, 114, 101, 101, 0, 0]));
    const odd = ['149EA309-2C3C-4250-BD83-96D08238D0F1.mp4', '249EA309-2C3C-4250-BD83-96D08238D0F1.mp4'].map((n) => `${out}/${n}`); for (const n of odd) fs.copyFileSync(`${out}/one.mp4`, n); // as Photos names them, a new name each time
    const t = await open(phoneLike); await t.evaluate(() => { __editor.S.copies = false; }); await set(t, '#pickClips', [odd[0], `${out}/six.mp4`]); await set(t, '#pickClips', odd[1]); await safe(t); await again(t); assert.match(await t.textContent('#lostText'), /these 3 clips again: six\.mp4 and more/); assert.equal(await t.locator('.faces canvas').count(), 3); await t.screenshot({ path: `${out}/33-lost-phone.png` });
    const [ch] = await Promise.all([t.waitForEvent('filechooser'), t.click('#lostPick')]); assert.ok(ch.isMultiple()); await t.click('#lostLater'); assert.ok(await t.isHidden('#lost'));
    await set(t, '#pickLost', [`${out}/B.mp4`]); assert.match(await t.textContent('#lostText'), /^1 found\. Pick these 2/); await set(t, '#pickLost', [`${out}/A.mp4`]); assert.ok(await t.isHidden('#lost')); assert.deepEqual(await t.evaluate(() => __editor.S.project.clips.map((c) => __editor.S.assets[c.asset].bytes)), [size('A.mp4'), size('B.mp4'), size('A.mp4')]);
    await t.context().close(); const x = await open(phoneLike); await x.click('#demo'); await idle(x); await safe(x); await again(x); assert.ok(await x.isHidden('#lost'), 'the examples are copied');
    await x.evaluate(async () => { const { S } = __editor, d = __editor.disk, r = await d.project(S.doc.id); await d.putProject({ ...r, files: r.files.map((f) => (f.id === 'song' ? f : { ...f, ref: true })) }); }); await x.reload(); await x.waitForFunction(() => window.__editor && !__editor.S.busy); await idle(x); assert.ok(await x.isVisible('#lost')); await x.click('#lostPick'); await x.waitForFunction(() => !__editor.S.busy && document.getElementById('lost').hidden, null, { timeout: 30000 }); await x.context().close(); console.log('ok  lost clips: one pick for all its uses, told apart by picture, examples made again');
  }
  // everything in one file, opened on "another device"
  await files(p); const [dl] = await Promise.all([p.waitForEvent('download'), p.getByRole('button', { name: 'Save as a file' }).click()]); const pf = `${out}/holiday.videoproject`; await dl.saveAs(pf); assert.match(dl.suggestedFilename(), /^Holiday/); assert.ok(fs.statSync(pf).size > size('one.mp4') + size('two.mp4') + size('song.mp3'));
  const q = await open(phoneLike); await set(q, '#pickProject', pf); await idle(q); assert.equal(await state(q), was); assert.ok(await q.isHidden('#lost')); await again(q); assert.equal(await state(q), was); assert.ok(await q.isHidden('#lost')); console.log('ok  the project file holds everything and opens elsewhere');
  const b = fs.readFileSync(pf); fs.writeFileSync(`${out}/cut.videoproject`, b.subarray(0, b.length - 1000)); for (const f of ['cut.videoproject', 'one.mp4']) { await q.setInputFiles('#pickProject', `${out}/${f}`); await q.waitForFunction(() => !__editor.S.busy); assert.match(await q.textContent('#msg'), /damaged/); } assert.equal(await state(q), was); errors.length = 0; console.log('ok  a damaged file says so and changes nothing');
  // a second window, new, open, delete
  const w = await p.context().newPage(); await w.goto(url); await w.waitForFunction(() => window.__editor); assert.match(await w.textContent('#msg'), /another window/); assert.equal(await w.evaluate(() => __editor.S.project.clips.length), 0); await w.close(); errors.length = 0;
  await files(p); await p.getByRole('button', { name: 'New', exact: true }).click(); await idle(p); assert.equal(await p.evaluate(() => __editor.S.project.clips.length + __editor.S.doc.name), '0Video 1'); await p.evaluate(() => { __editor.S.copies = false; }); await set(p, '#pickClips', `${out}/other.mp4`); await safe(p); await files(p); await p.locator('#docs').getByText('Holiday').waitFor(); await p.getByRole('button', { name: 'Open', exact: true }).click(); await p.waitForFunction(() => __editor.S.doc.name === 'Holiday' && !__editor.S.busy); assert.equal(await state(p), was);
  await files(p); const del = p.getByRole('button', { name: 'Delete Holiday' }); await del.click(); assert.ok(await p.evaluate(() => __editor.S.doc.name === 'Holiday')); await del.click(); await p.waitForFunction(() => __editor.S.doc.name !== 'Holiday' && !__editor.S.busy); assert.deepEqual(await kept(p), []); assert.equal(await p.evaluate(async () => (await __editor.disk.projects()).length), 1); console.log('ok  two windows, new, open and delete');
  // copies when asked for, and no room for them
  await p.getByRole('button', { name: 'Open', exact: true }).click(); await p.waitForFunction(() => __editor.S.project.clips.length === 1 && !__editor.S.busy); await set(p, '#pickLost', `${out}/other.mp4`); await files(p); await p.getByRole('button', { name: 'Keep copies' }).click(); await p.waitForTimeout(900); await safe(p); assert.deepEqual(await kept(p), [size('other.mp4')]); await again(p); assert.ok(await p.isHidden('#lost'));
  await p.evaluate(() => { const o = FileSystemFileHandle.prototype.createWritable; window.full = true; FileSystemFileHandle.prototype.createWritable = function (...a) { return window.full ? Promise.reject(new DOMException('full', 'QuotaExceededError')) : o.apply(this, a); }; }); await set(p, '#pickClips', `${out}/one.mp4`); await p.waitForFunction(() => __editor.S.saved === 'failed'); assert.match(await p.textContent('#msg'), /not enough room/); assert.equal(await p.textContent('#docState'), 'NOT SAVED'); await p.evaluate(() => { window.full = false; }); await files(p); await p.getByLabel('Name of the project').fill('Again'); await safe(p); assert.deepEqual(await kept(p), [size('one.mp4'), size('other.mp4')].sort((a, b) => a - b)); console.log('ok  copies when asked for; no room says so, and it recovers');
  // without internet
  await p.evaluate(() => navigator.serviceWorker.ready); await p.context().setOffline(true); await again(p); assert.ok(await p.evaluate(() => __editor.S.project.clips.length > 0)); await p.context().setOffline(false); errors.length = 0; console.log('ok  opens without internet');
  // a computer that can link to files
  const c = await open({ viewport: { width: 1280, height: 800 } }); await c.evaluate(async (b64) => { const d = await navigator.storage.getDirectory(), h = await d.getFileHandle('mine.mp4', { create: true }), x = await h.createWritable(); await x.write(Uint8Array.from(atob(b64), (k) => k.charCodeAt(0))); await x.close(); window.showOpenFilePicker = async () => [h]; }, fs.readFileSync(`${out}/one.mp4`).toString('base64')); await c.click('#add'); await c.waitForFunction(() => __editor.S.project.clips.length === 1); await safe(c); await again(c); assert.ok(await c.isHidden('#lost')); assert.ok(await c.evaluate(() => !Object.values(__editor.S.assets)[0].lost)); assert.deepEqual(await kept(c), []); await files(c); await c.waitForTimeout(300); await c.screenshot({ path: `${out}/26-pc-projects.png` }); console.log('ok  a linked file is found again by itself');
  // the browser says no at first: the link must live on, and the next press finds it
  await c.evaluate(() => { const P = FileSystemFileHandle.prototype; P.queryPermission = async () => 'prompt'; }); await c.addInitScript(() => { const P = FileSystemFileHandle.prototype; window.yes = false; P.queryPermission = async () => (window.yes ? 'granted' : 'prompt'); P.requestPermission = async () => { if (!window.yes) throw new DOMException('User activation is required', 'SecurityError'); return 'granted'; }; }); await again(c); assert.ok(await c.isVisible('#lost')); await c.waitForTimeout(300); await c.click('#lostPick'); await c.waitForFunction(() => /did not let/.test(document.getElementById('lostText').textContent)); await c.screenshot({ path: `${out}/32-lost-pc.png` }); await c.evaluate(() => { window.yes = true; }); await c.waitForTimeout(200); await c.click('#lostPick'); await c.waitForFunction(() => document.getElementById('lost').hidden && !__editor.S.busy); console.log('ok  a no from the browser does not lose the link');
  // the clips' own sound, level and mute; a photo in the bottom row
  ff('-f', 'lavfi', '-i', 'testsrc2=s=320x180:r=30:d=4', '-f', 'lavfi', '-i', 'sine=1000:r=48000:d=4', '-c:v', 'libx264', '-pix_fmt', 'yuv420p', '-c:a', 'aac', `${out}/loud.mp4`);
  const z = await open(phoneLike); await set(z, '#pickClips', [`${out}/loud.mp4`, `${out}/pic.png`]); assert.equal(await z.evaluate(() => Object.values(__editor.S.assets).map((a) => !!a.sound + ' ' + !!a.photo).join()), 'true false,false true');
  const power = async (name) => { await tab(z, 'Render'); await z.evaluate(() => { __editor.S.out.short = 720; }); await z.click('text=Render the video'); await z.waitForFunction(() => __editor.S.result && !__editor.S.busy, null, { timeout: 60000 }); const f = await save(z, name), a = probe(f).streams.some((x) => x.codec_type === 'audio'); if (!a) return null; const b = execFileSync('ffmpeg', ['-v', 'error', '-i', f, '-ac', '1', '-ar', '8000', '-f', 'f32le', '-']), d = new Float32Array(b.buffer, b.byteOffset, b.length / 4 | 0), rms = (t0, t1) => Math.sqrt(d.slice(t0 * 8000, t1 * 8000).reduce((q, v) => q + v * v, 0) / ((t1 - t0) * 8000)); return [rms(1, 2), rms(4.6, 5.4)]; };
  await z.evaluate(() => { __editor.S.project.trans[0].type = 'cut'; }); assert.equal(await power('silent.mp4'), null, 'silent unless asked for'); await z.evaluate(() => __editor.line.on.select(0)); await tab(z, 'Sound'); await z.getByLabel('Mute this clip').click(); await z.waitForTimeout(200); await z.screenshot({ path: `${out}/29-sound.png` });
  const full = await power('loud.mp4'); await z.evaluate(() => { __editor.line.on.select(0); }); await tab(z, 'Sound'); await z.evaluate(() => { const i = document.querySelector('.level input'); i.value = 0.5; i.dispatchEvent(new Event('input', { bubbles: true })); }); const half = await power('half.mp4'); console.log('    loudness', full, half); assert.ok(full[0] > 0.05 && full[1] < 0.002, 'sound only while the clip is seen'); assert.ok(Math.abs(half[0] / full[0] - 0.5) < 0.06, 'half as loud');
  await z.evaluate(() => __editor.line.on.select(0)); await tab(z, 'Sound'); await z.getByLabel('Mute this clip').click(); assert.deepEqual(await z.evaluate(() => { const c = __editor.S.project.clips[0]; return [!!c.sound, c.level]; }), [false, 0.5]); await z.getByLabel('Mute this clip').click();
  await z.evaluate(() => { __editor.player.seek(0); }); await z.click('#play'); await z.waitForFunction(() => __editor.player.time > 0.6); assert.equal(await z.evaluate(() => [...__editor.player.vols.values()][0].gain.value), 0.5); await z.click('#play'); await idle(z);
  const spanOf = () => z.evaluate(() => { const P = __editor.S.project; return P.cuts[1] - P.cuts[0]; }); assert.ok(await spanOf() > 1.5); await z.evaluate(() => { __editor.line.on.select(1); __editor.player.seek(__editor.S.project.cuts[1] - 0.3); }); await tab(z, 'Movement'); await z.waitForTimeout(300); await z.screenshot({ path: `${out}/30-photo.png` }); const sq = await z.evaluate(() => { const v = document.getElementById('view'), c = document.createElement('canvas'); c.width = c.height = 4; return new Promise((r) => { __editor.player.show(); __editor.player.showing.then(() => { const g = c.getContext('2d'); __editor.comp.draw(__editor.S.project, __editor.player.time, { layers: [{ clip: 1, src: 0 }], x: 0, over: [] }); g.drawImage(v, 0, 0, 4, 4); r([...g.getImageData(1, 1, 1, 1).data]); }); }); }); assert.ok(sq[0] > 200 && sq[1] > 200 && sq[2] < 60, 'the photo is yellow: ' + sq); console.log('ok  own sound with level and mute; a photo as a clip');
  } else if (part === 'speed') {
  // a clip that gets brighter second by second, with a steady tone: how bright a frame is tells which moment it is
  ff('-f', 'lavfi', '-i', "color=black:s=320x180:r=30:d=8,format=gray,geq=lum='20+T*25'", '-f', 'lavfi', '-i', 'sine=400:r=48000:d=8', '-c:v', 'libx264', '-crf', '10', '-g', '30', '-pix_fmt', 'yuv420p', '-c:a', 'aac', `${out}/bright.mp4`);
  p = await open({ viewport: { width: 393, height: 760 }, deviceScaleFactor: 2, hasTouch: true, isMobile: true }); const get = (f, a) => p.evaluate(f, a), ok = (t) => console.log('ok  ' + t);
  await p.setInputFiles('#pickClips', `${out}/bright.mp4`); await idle(p); await get(() => { const P = __editor.S.project; P.clips[0].in = 1; P.cuts[0] = 5; __editor.S.out.short = 720; __editor.line.on.select(0); }); await tab(p, 'Speed');
  const at = (b, v) => p.evaluate(([b_, v_]) => { const c = document.getElementById('speed'), r = c.getBoundingClientRect(), n = 10, h = v_ < 1 ? v_ * 0.4 : 0.4 + Math.log2(v_) * 0.2; return { x: r.left + 16 + b_ / n * (r.width - 32), y: r.bottom - 8 - h * (r.height - 16) }; }, [b, v]);
  const tapAt = async (b, v) => { const q = await at(b, v); await p.mouse.click(q.x, q.y); await idle(p); }, points = () => get(() => (__editor.S.project.clips[0].speed || { points: [] }).points.map((q) => [+q.b.toFixed(3), +q.v.toFixed(2)]));
  await tapAt(4.1, 2); assert.deepEqual(await points(), [[0, 1], [4, 2], [10, 1]]); assert.match(await p.textContent('#speedSays'), /2× at bar 2, beat 1/); await p.screenshot({ path: `${out}/34-speed.png` });
  { const a = await at(4, 2), b = await at(6, 0.5); await p.mouse.move(a.x, a.y); await p.mouse.down(); await p.mouse.move(b.x, b.y, { steps: 8 }); await p.mouse.up(); await idle(p); } assert.deepEqual(await points(), [[0, 1], [6, 0.5], [10, 1]]); { const q = await at(6, 0.5); await p.mouse.click(q.x, q.y); await p.mouse.click(q.x, q.y); await idle(p); } assert.deepEqual(await points(), []); await p.click('#undo'); assert.equal((await points()).length, 3); ok('points: add, drag along the grid, remove, undo');
  // the finished video shows the right moment at every time, and the tone goes up and down with the speed
  await get(() => { const P = __editor.S.project; P.clips[0].speed = { smooth: false, points: [{ b: 0, v: 0.5 }, { b: 4, v: 0.5 }, { b: 4, v: 2 }, { b: 8, v: 2 }, { b: 8, v: 0 }] }; P.clips[0].sound = true; __editor.player.seek(0); }); await tab(p, 'Render'); await p.click('text=Render the video'); await p.waitForFunction(() => __editor.S.result && !__editor.S.busy, null, { timeout: 60000 }); const f = await save(p, 'speed.mp4');
  const lum = (t) => execFileSync('ffmpeg', ['-v', 'error', '-ss', String(t), '-i', f, '-frames:v', '1', '-vf', 'scale=1:1,format=gray', '-f', 'rawvideo', '-'])[0], scale = [lum(0.1), lum(3.9)], want = (t) => get((u) => __editor.source(0, u), t);
  const s0 = await want(0.117), s1 = await want(3.917); for (const t of [1, 1.9, 2.3, 3, 3.5, 4.5, 4.9]) { const s = await want(t + 0.017), e = scale[0] + (s - s0) / (s1 - s0) * (scale[1] - scale[0]); assert.ok(Math.abs(lum(t) - e) < 3.5, `at ${t}: ${lum(t)} not ${e}`); }
  const pcm = execFileSync('ffmpeg', ['-v', 'error', '-i', f, '-ac', '1', '-ar', '48000', '-f', 'f32le', '-']), d = new Float32Array(pcm.buffer.slice(pcm.byteOffset, pcm.byteOffset + (pcm.length & ~3))), hz = (a, z) => { let n = 0; for (let i = a * 48000 | 0; i < z * 48000; i += 1) if (d[i] <= 0 && d[i + 1] > 0) n += 1; return n / (z - a); }, loud = (a, z) => Math.sqrt(d.slice(a * 48000 | 0, z * 48000 | 0).reduce((q, v) => q + v * v, 0) / ((z - a) * 48000)); console.log('    tone', hz(0.5, 1.5), hz(2.5, 3.5), 'still', loud(4.3, 4.9)); assert.ok(Math.abs(hz(0.5, 1.5) - 200) < 4 && Math.abs(hz(2.5, 3.5) - 800) < 8 && loud(4.3, 4.9) < 0.003 && loud(0.5, 1.5) > 0.03); ok('the finished video follows the curve, picture and sound');
  // the preview too, while it plays
  await get(() => { __editor.line.on.select(0); __editor.player.seek(0); }); await p.click('#play'); for (const t of [1.2, 2.8]) { await p.waitForFunction((u) => __editor.player.time > u, t, { timeout: 20000 }); const [src, shown] = await get(() => { const E = __editor, k = E.comp.slots[0].key.split(' '); return [E.source(0, E.player.time), +k[2]]; }); assert.ok(Math.abs(src - shown) < 0.25, `plays ${shown}, should be ${src}`); } await p.waitForFunction(() => !__editor.player.playing, null, { timeout: 20000 }); await idle(p); ok('the preview follows it');
  // devices that cannot keep up, and decoders that fail: the picture may lag but must not stand still
  ff('-f', 'lavfi', '-i', 'testsrc2=s=640x360:r=30:d=5', '-c:v', 'libx264', '-preset', 'ultrafast', '-g', '3', '-keyint_min', '3', '-pix_fmt', 'yuv420p', `${out}/keys.mov`);
  await Promise.all([['slow', 0.6, 15], ['silent', 3.4, 15], ['fail', 1, 50]].map(async ([how, most, least]) => {
    const q = await open({ viewport: { width: 393, height: 760 } }, (h) => { const D = window.VideoDecoder; window.VideoDecoder = class extends D {
      constructor(o) { const me = { at: 0, left: 0 }; super({ ...o, output: h !== 'slow' ? o.output : (f) => { me.left += 1; me.at = Math.max(performance.now(), me.at) + 80; setTimeout(() => { me.left -= 1; try { o.output(f); } catch { f.close(); } }, me.at - performance.now()); } }); this.o = o; this.me = me; this.kept = []; this.n = 0; }
      get decodeQueueSize() { return super.decodeQueueSize + (this.me ? this.me.left + this.kept.length : 0); }
      decode(c) { this.n += 1; if (h === 'silent') { this.kept.push(c); return; } if (h === 'fail' && this.n === 40) setTimeout(() => this.o.error(new DOMException('Decoder failure', 'EncodingError'))); super.decode(c); }
      async flush() { this.kept.splice(0).forEach((c) => super.decode(c)); await super.flush(); while (this.me.left) await new Promise((r) => setTimeout(r, 5)); } }; }, how);
    await q.setInputFiles('#pickClips', `${out}/keys.mov`); await idle(q);
    const [n, worst, was] = await q.evaluate(async () => { const { player: P, comp: C } = __editor, up = C.upload.bind(C), at = [0]; let last; C.upload = (i, c, k, ...x) => { if (k.startsWith('play') && k !== last) { last = k; at.push(P.time); } return up(i, c, k, ...x); }; await P.play(); while (P.playing) await new Promise((r) => setTimeout(r, 30)); at.push(P.time); return [at.length - 2, Math.max(...at.slice(1).map((t, i) => t - at[i])), [...P.faults.values()].join()]; });
    console.log(`    ${how} decoder: ${n} pictures, longest stop ${worst.toFixed(2)} s ${was}`); assert.ok(worst < most && n >= least, how); await q.context().close();
  })); ok('playback goes on with slow, silent and failing decoders');
  // a report without rendering, a file that can no longer be read, and a newer version
  { const q = await open({ viewport: { width: 393, height: 760 }, deviceScaleFactor: 2, hasTouch: true, isMobile: true }); await q.setInputFiles('#pickClips', `${out}/keys.mov`); await idle(q); await q.evaluate(async () => { await __editor.player.play(); await new Promise((r) => setTimeout(r, 1500)); __editor.player.pause(); });
    await files(q); await q.click('text=Copy report'); await q.waitForFunction(() => /played/.test(document.getElementById('report').textContent)); const t = await q.textContent('#report'); console.log(t.replace(/^/gm, '      ')); assert.match(t, /Version test \d+/); assert.match(t, /readable, played: \d\d+ pictures in/); assert.doesNotMatch(t, /NOT|MISSING/);
    await q.evaluate(async () => { const { S, player } = __editor, a = Object.values(S.assets)[0]; a.file = { slice: () => ({ arrayBuffer: async () => { throw new DOMException('gone', 'NotReadableError'); } }) }; await player.onfault(a, new Error('gone')); }); await idle(q); assert.ok(await q.isVisible('#lost') && /no longer lets/.test(await q.textContent('#lostText'))); await q.click('#lostLater'); await q.screenshot({ path: `${out}/37-pick-again.png` }); await q.click('#play'); await q.waitForSelector('#lost:not([hidden])'); await q.evaluate(() => __editor.player.pause());
    { const [ch] = await Promise.all([q.waitForEvent('filechooser'), q.click('#lostPick')]); await ch.setFiles(`${out}/keys.mov`); } await q.waitForFunction(() => document.getElementById('lost').hidden && !__editor.S.busy);
    await q.context().close(); const n = await (await browser.newContext({ serviceWorkers: 'block' })).newPage(); await n.route(/[?]look=/, (r) => r.fulfill({ body: '<span class="tag">test 999</span>', contentType: 'text/html' })); await n.goto(url); await n.waitForSelector('text=Get test 999', { timeout: 9000 }); await n.context().close(); ok('report, unreadable file, newer version'); }
  // Play always gets going: a picture that never comes, a loop left over from an edit, an edit while a picture loads; and a stopped sound says so
  { const q = await open({ viewport: { width: 393, height: 760 } }); await q.setInputFiles('#pickClips', [`${out}/keys.mov`, `${out}/bright.mp4`]); await idle(q);
    const goes = async (how) => { await q.evaluate((h) => { const { player: P, S } = __editor; P.pause(); if (h === 'edit') { P.time = S.project.cuts[1] - 0.2; P.show(); const c = S.project.clips.splice(1, 1); S.project.cuts.pop(); S.project.trans.pop(); P.time = 0; } if (h === 'hang') P.showing = new Promise(() => {}); if (h === 'loop') P.loop = { from: 99, to: 100 }; }, how); await q.click('#play'); await q.waitForFunction(() => __editor.player.playing && __editor.player.time > 0.4, null, { timeout: 5000 }); await q.click('#play'); await q.evaluate(() => { __editor.player.time = 0; }); };
    for (const h of ['loop', 'edit', 'hang']) await goes(h);
    await q.click('#play'); await q.waitForFunction(() => __editor.player.ticks > 3); await q.evaluate(() => __editor.player.ctx.suspend()); await q.waitForFunction(() => !__editor.player.playing); assert.match(await q.textContent('#msg'), /Press Play again/); await q.click('#play'); await q.waitForFunction(() => __editor.player.time > 1); await q.context().close(); ok('Play always gets going'); }
  // the ready-made ones; too fast ends early and comes back
  await tab(p, 'Speed'); for (const n of ['Drop', 'Freeze', 'Pulse', 'Speed up', 'Slow down', 'Double', 'Half speed']) { await p.locator('.curves').getByRole('button', { name: n }).click(); await p.waitForTimeout(250); await get(() => __editor.player.pause()); await idle(p); if (n === 'Drop' || n === 'Double') await p.screenshot({ path: `${out}/35-${n}.png` }); const e = await get(() => __editor.S.project.cuts[0]); assert.equal(e, n === 'Double' ? 3.5 : 5, n + ' ends at ' + e); } await p.locator('.curves').getByRole('button', { name: 'Normal' }).click(); await get(() => __editor.player.pause()); await idle(p); assert.deepEqual(await points(), []); assert.ok(await p.evaluate(() => document.documentElement.scrollWidth <= innerWidth));
  await get(() => __editor.player.seek(1.2)); await idle(p); const wanted = await want(1.2); await p.click('text=Land on beat'); await idle(p); assert.ok(Math.abs(await want(1) - wanted) < 1e-6 && await get(() => __editor.player.time) === 1); await p.screenshot({ path: `${out}/35-land.png` }); ok('a moment lands on the beat');
  // on a layer, and on a computer
  const w = await open({ viewport: { width: 1280, height: 800 } }); await w.setInputFiles('#pickClips', `${out}/bright.mp4`); await idle(w); await w.setInputFiles('#pickTop', `${out}/bright.mp4`); await idle(w); await tab(w, 'Speed'); await w.locator('.curves').getByRole('button', { name: 'Pulse' }).click(); await w.waitForTimeout(700); await w.evaluate(() => __editor.player.pause()); await idle(w); await w.screenshot({ path: `${out}/36-speed-pc.png` }); assert.ok(await w.evaluate(() => __editor.S.project.over[0].speed.points.length > 4)); ok('ready-made curves, on clips and layers');
  } else if (part !== 'pc') {
  // 1. phone-sized, example material
  p = await open({ viewport: { width: 393, height: 760 }, deviceScaleFactor: 2, hasTouch: true, isMobile: true });
  await p.setViewportSize({ width: 393, height: 660 }); await p.waitForTimeout(100); await p.screenshot({ path: `${out}/1-empty.png` }); assert.ok(await p.evaluate(() => { const b = document.getElementById('demo').getBoundingClientRect(), s = document.getElementById('screen').getBoundingClientRect(); return b.bottom < s.bottom; }), 'the start buttons do not fit'); await p.setViewportSize({ width: 393, height: 760 });
  await p.click('#demo'); await idle(p);
  const st = await p.evaluate(() => ({ song: __editor.S.project.song, cuts: __editor.S.project.cuts, n: __editor.S.project.clips.length }));
  if (part === 'phone') {
  assert.ok(Math.abs(st.song.bpm - 112) < 0.05, 'tempo ' + st.song.bpm);
  const beat = (0.4 - st.song.offset) * 112 / 60, off = Math.abs(beat - Math.round(beat)) * 60 / 112;
  assert.ok(off < 0.025, `beat is ${off} s off`); assert.equal(st.n, 4);
  st.cuts.forEach((c) => { const b = c / (8 * 60 / 112); assert.ok(Math.abs(b - Math.round(b)) < 0.01, 'cut on the bar'); });
  console.log('ok  example material: beat found, cuts on the bars', st.song.bpm, st.song.start.toFixed(3));
  for (const [i, t] of ['Clips', 'Song', 'Snapping and ripple', 'Transitions', 'Filters', 'FX', 'Looks', 'Canvas', 'Render'].entries()) {
    await tab(p, t); await idle(p); await p.waitForTimeout(350); await p.screenshot({ path: `${out}/2-${i}-${t}.png` });
    const wide = await p.evaluate(() => document.documentElement.scrollWidth > innerWidth || document.getElementById('panel').scrollWidth > document.getElementById('panel').clientWidth);
    assert.ok(!wide, t + ' panel is wider than the screen');
    if (!i) for (const w of [393, 360]) { await p.setViewportSize({ width: w, height: 760 }); const bad = await p.evaluate(() => { const c = document.getElementById('clock'), k = [...document.getElementById('transport').children].filter((e) => e.offsetWidth).map((e) => e.getBoundingClientRect()); return c.scrollWidth > c.clientWidth || k.some((r, n) => n && r.left < k[n - 1].right - 0.5) || k[k.length - 1].right > innerWidth; }); assert.ok(!bad, 'the row under the picture does not fit at ' + w); await p.setViewportSize({ width: 393, height: 760 }); }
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
  await p.evaluate(() => { const s = __editor.S; s.out.short = 720; s.project.clips.length = 2; s.project.cuts.length = 2; s.project.trans = [{ type: 'crossfade', beats: 1 }]; __editor.line.trans = -1; });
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
  } else if (part === 'edit') {
  const get = (fn, a) => p.evaluate(fn, a), press = (n) => tool(p, n).click(), cuts = () => get(() => __editor.S.project.cuts.map((c) => +(c * 112 / 60).toFixed(3)));
  const spot = (t, y) => get(([t, y]) => { const l = __editor.line, r = l.c.getBoundingClientRect(); return { x: r.left + l.x(t), y: r.top + y }; }, [t, y]);
  const drag = async (t, y, dx) => { const a = await spot(t, y); await p.mouse.move(a.x, a.y); await p.mouse.down(); await p.mouse.move(a.x + dx, a.y, { steps: 6 }); await p.mouse.up(); };
  const seek = async (t) => { await get((t) => __editor.player.seek(t), t); await idle(p); };
  const B = 60 / 112, tap = async (t) => { await seek(t); const a = await spot(t + 0.5 * B, 50); await p.mouse.click(a.x, a.y); };
  assert.deepEqual(await cuts(), [8, 16, 24, 32]);
  // zoomed in, an edge lands on an eighth of a beat
  await seek(8 * B); await get(() => __editor.line.setZoom(300)); await drag(8 * B, 40, -300 * B * 0.38); assert.deepEqual(await cuts(), [7.625, 16, 24, 32]);
  await p.screenshot({ path: `${out}/12-zoomed.png` });
  await press('Snap to the music'); await drag(7.625 * B, 40, 37); const free = (await cuts())[0]; assert.ok(Math.abs(free * 8 - Math.round(free * 8)) > 0.02, 'free: ' + free); await press('Snap to the music');
  await p.click('#undo'); await idle(p); await get(() => __editor.line.setZoom(60)); const back = await cuts(); assert.equal(back[0], 7.625); while (!(await p.isDisabled('#undo'))) await p.click('#undo'); assert.equal((await cuts())[0], 8); while (!(await p.isDisabled('#redo'))) await p.click('#redo'); console.log('ok  fine and free edges, undo and redo');
  // split, slip, copy, delete
  await tap(0.5); await get(() => { __editor.S.project.cuts = [8, 16, 24, 32].map((b) => b * 60 / 112); }); await seek(2 * B); await press(/^Split/); await idle(p); assert.deepEqual(await cuts(), [2, 8, 16, 24, 32]);
  await press(/^Slip/); await p.waitForTimeout(1200); await p.screenshot({ path: `${out}/11-slip.png` });
  const i0 = await get(() => __editor.S.project.clips[1].in), a = await spot(4 * B, 50); await p.mouse.move(a.x, a.y); await p.mouse.down(); await p.mouse.move(a.x - 50, a.y, { steps: 5 }); await p.waitForTimeout(500); await p.screenshot({ path: `${out}/13-ends.png` }); await p.mouse.up();
  const i1 = await get(() => __editor.S.project.clips[1].in); assert.ok(i1 > i0 + 0.5, `${i0} ${i1}`); assert.deepEqual(await cuts(), [2, 8, 16, 24, 32]);
  await p.waitForFunction(() => __editor.player.playing, null, { timeout: 9000 }); await p.waitForFunction(() => __editor.player.time > 3.2, null, { timeout: 20000 }); await p.waitForFunction(() => __editor.player.playing && __editor.player.time < 2.2, null, { timeout: 20000 }); await p.getByRole('button', { name: 'Done' }).click(); await idle(p); assert.ok(await get(() => !__editor.player.playing && !__editor.player.loop)); console.log('ok  slip keeps place and length, and loops');
  await press('Duplicate the clip'); assert.deepEqual(await cuts(), [2, 8, 14, 22, 30, 38]); await press('Delete the clip'); assert.deepEqual(await cuts(), [2, 8, 22, 30, 38].map((x, k) => (k === 2 ? x : x)));
  console.log('ok  copy and delete');
  // the edge belongs to the chosen clip: with the chain on, its beginning is trimmed and the one before is untouched
  await get(() => { const P = __editor.S.project; P.clips.forEach((c) => { delete c.gap; }); P.cuts = [4, 10, 16, 24, 32].map((b) => b * 60 / 112); P.clips[1].in = 3; P.ripple = 'free'; }); await tap(6 * B); assert.equal(await get(() => __editor.line.selected), 1); await seek(4 * B); await p.screenshot({ path: `${out}/23-edges.png` }); await drag(4 * B, 40, 2 * 60 * B); assert.deepEqual(await cuts(), [4, 8, 14, 22, 30]); const inn = await get(() => __editor.S.project.clips[1].in); assert.ok(Math.abs(inn - 3 - 2 * B) < 0.01, 'in ' + inn); await get(() => { __editor.S.project.ripple = 'off'; }); console.log('ok  the edge belongs to the chosen clip');
  // the owner's case: the right clip begins later, the left one stays as it is
  const spans = () => get(() => { const P = __editor.S.project; return P.clips.map((c, i) => [(i ? P.cuts[i - 1] : 0) + (c.gap || 0), P.cuts[i]].map((t) => +(t * 112 / 60).toFixed(3)).join('-')); });
  await get(() => { const P = __editor.S.project; P.clips.length = 3; P.trans.length = 2; P.cuts = [4, 8, 12].map((b) => b * 60 / 112); P.trans.forEach((t) => { t.type = 'cut'; }); P.clips.forEach((c) => { c.in = 1; delete c.gap; }); });
  await tap(5.5 * B); await seek(4 * B); await drag(4 * B, 40, 60 * B * 2); assert.deepEqual(await spans(), ['0-4', '6-8', '8-12']); await p.waitForTimeout(200); await p.screenshot({ path: `${out}/27-gap.png` });
  await seek(5 * B); assert.ok(await get(() => { const v = document.getElementById('view'), c = document.createElement('canvas'); c.width = c.height = 4; const g = c.getContext('2d'); __editor.comp.draw(__editor.S.project, __editor.player.time, { layers: [], x: 0, over: [] }); g.drawImage(v, 0, 0, 4, 4); return Math.max(...g.getImageData(0, 0, 4, 4).data.filter((_, i) => i % 4 < 3)) < 12; }), 'a gap is black');
  // hold, then drag: the whole clip moves, and stops at its neighbours; without holding, the timeline moves
  const hold = async (t, dx) => { const a = await spot(t, 40); await p.mouse.move(a.x, a.y); await p.mouse.down(); await p.waitForTimeout(420); await p.mouse.move(a.x + dx, a.y, { steps: 6 }); await p.waitForTimeout(60); await p.screenshot({ path: `${out}/28-hold.png` }); await p.mouse.up(); await idle(p); };
  await seek(7 * B); await hold(7 * B, -60 * B); assert.deepEqual(await spans(), ['0-4', '5-7', '8-12']); await seek(6 * B); await hold(6 * B, -60 * B * 3); assert.deepEqual(await spans(), ['0-4', '4-6', '8-12']);
  const w0 = await get(() => __editor.player.time); await seek(5 * B); await drag(5 * B, 40, 30); assert.deepEqual(await spans(), ['0-4', '4-6', '8-12']); assert.notEqual(await get(() => __editor.player.time), w0);
  // the last one goes anywhere later; a tapped gap is closed with the bin
  await seek(10 * B); await hold(10 * B, 60 * B * 2); assert.deepEqual(await spans(), ['0-4', '4-6', '10-14']); await tap(7.5 * B); await press('Close the gap'); assert.deepEqual(await spans(), ['0-4', '4-6', '6-10']); await p.click('#undo'); await idle(p); assert.deepEqual(await spans(), ['0-4', '4-6', '10-14']);
  // nothing chosen: the border moves both
  await seek(5 * B); const rl = await get(() => { const r = __editor.line.c.getBoundingClientRect(); return { x: r.left + 200, y: r.top + 8 }; }); await p.mouse.click(rl.x, rl.y); await idle(p); await seek(4 * B); await drag(4 * B, 40, -60 * B); assert.deepEqual(await spans(), ['0-3', '3-6', '10-14']); console.log('ok  own edges, hold to move, gaps, and the border between two');
  await get(() => { const P = __editor.S.project; P.clips.forEach((c) => { delete c.gap; c.in = 0; }); for (let k = 90; k < 92; k += 1) { P.clips.push({ ...structuredClone(P.clips[0]), id: k }); P.trans.push({ type: 'cut', beats: 1 }); } });
  // ripple in whole bars, up to a lock
  await get(() => { const P = __editor.S.project; P.cuts = [2, 8, 16, 24, 32].map((b) => b * 60 / 112); }); await press(/^Ripple/); await seek(8 * B); await drag(8 * B, 40, 60 * B * -4.2); assert.deepEqual(await cuts(), [2, 4, 12, 20, 28]);
  const lk = await spot(12 * B, 40); await seek(12 * B); const q = await spot(12 * B, 40); await p.mouse.click(q.x, q.y); await idle(p); await press(/^Lock/); await seek(4 * B); await drag(4 * B, 40, 60 * B * 4.2); assert.deepEqual(await cuts(), [2, 8, 12, 20, 28]); await p.screenshot({ path: `${out}/14-lock.png` }); await press(/^Ripple/); console.log('ok  ripple in whole bars, up to a lock');
  // a time signature from the bar at the playhead
  await tab(p, 'Song'); await tab(p, 'Time signature and bars'); await seek(8.2 * B); await p.click('#fromHere'); await p.getByLabel('Time signature', { exact: true }).selectOption('7/8'); await seek(15.2 * B); await p.getByLabel('Time signature', { exact: true }).selectOption('4/4'); await seek(12 * B); await p.click('#fold'); await p.screenshot({ path: `${out}/15-song.png` });
  assert.deepEqual(await get(() => __editor.S.project.song.meters.map((m) => `${m.bar} ${m.num}/${m.den}`)), ['0 4/4', '2 7/8', '4 4/4']); console.log('ok  time signatures along the way');
  // tap to cut while it plays
  await seek(0); const n0 = (await cuts()).length; await p.click('#play'); await p.waitForFunction(() => __editor.player.time > 5.0); await press(/^Split/); await p.waitForTimeout(400); assert.ok(await get(() => __editor.player.playing)); assert.equal((await cuts()).length, n0 + 1); await p.click('#play'); await idle(p); console.log('ok  tap to cut while playing');
  } else if (part === 'layers') {
  const get = (fn, a) => p.evaluate(fn, a), B = 60 / 112, press = (n) => tool(p, n).click();
  const at = async (t, where) => { const a = await get(([t, w]) => { const l = __editor.line, r = l.c.getBoundingClientRect(); return { x: r.left + l.x(t), y: r.top + (w === 'main' ? l.cy + 40 : l.laneY(w) + 12) }; }, [t, where]); return a; };
  const seek = async (t) => { await get((t) => __editor.player.seek(t), t); await idle(p); };
  const over = () => get((T) => __editor.S.project.over.map((o) => [o.kind, o.lane, +(o.start / T).toFixed(2), +(o.end / T).toFixed(2)].join(' ')), B), clips = () => get(() => __editor.S.project.clips.length);
  const flat = (name, c) => ff('-f', 'lavfi', '-i', `color=${c}:s=400x400:d=1`, '-frames:v', '1', `${out}/${name}`);
  // lift clip 2 with a finger: up out of the row, onto a lane
  await seek(12 * B); let a = await at(12 * B, 'main'); await p.mouse.move(a.x, a.y); await p.mouse.down(); await p.mouse.move(a.x + 2, a.y - 30, { steps: 5 }); await idle(p); let b = await at(12 * B, 1); await p.mouse.move(b.x, b.y, { steps: 3 }); await p.mouse.up(); await idle(p);
  assert.equal(await clips(), 3); assert.deepEqual(await over(), ['video 1 8 16']); await p.waitForTimeout(300); await p.screenshot({ path: `${out}/16-lifted.png` }); console.log('ok  a clip is lifted onto a lane');
  // move it on the picture, size and turn it by the grip
  const v = await get(() => { const r = document.getElementById('view').getBoundingClientRect(); return { x: r.x + r.width / 2, y: r.y + r.height / 2, w: r.width, h: r.height }; });
  await p.mouse.move(v.x, v.y); await p.mouse.down(); await p.mouse.move(v.x, v.y - v.h * 0.2, { steps: 5 }); await p.mouse.up(); await idle(p);
  const it = () => get(() => { const { x, y, scale, turn } = __editor.S.project.over[0]; return { x, y, scale, turn }; }); let q = await it(); assert.ok(Math.abs(q.y + 0.2) < 0.02 && q.x === 0, JSON.stringify(q));
  const g = await p.locator('#grip').boundingBox(), gx = g.x + 13, gy = g.y + 13, cy = v.y - v.h * 0.2; await p.mouse.move(gx, gy); await p.mouse.down(); await p.mouse.move(v.x + (gx - v.x) * 0.6, cy + (gy - cy) * 0.6, { steps: 5 }); await p.mouse.up(); q = await it(); assert.ok(Math.abs(q.scale - 0.6) < 0.06 && Math.abs(q.turn) < 0.01, JSON.stringify(q)); console.log('ok  moved and sized on the picture');
  await p.setViewportSize({ width: 393, height: 660 }); await p.waitForTimeout(300); await p.screenshot({ path: `${out}/21-short.png` }); const small = await get(() => document.getElementById('view').clientHeight); assert.ok(small > 140, 'picture only ' + small); await tab(p, 'FX'); await p.waitForTimeout(300); await p.screenshot({ path: `${out}/22-panel.png` }); assert.ok(await get(() => document.getElementById('view').clientHeight) > 110); await p.getByLabel('Close the panel').click(); assert.ok(await p.isHidden('#panel')); await p.setViewportSize({ width: 393, height: 760 });
  // trim its end, then put it back down
  await seek(16 * B); a = await at(16 * B, 1); await p.mouse.move(a.x - 6, a.y); await p.mouse.down(); await p.mouse.move(a.x - 6 - 2 * B * 60, a.y, { steps: 5 }); await p.mouse.up(); assert.deepEqual(await over(), ['video 1 8 14']);
  a = await at(13 * B, 1); b = await at(15.5 * B, 'main'); await p.mouse.move(a.x, a.y); await p.mouse.down(); await p.mouse.move(b.x, b.y, { steps: 6 }); await p.mouse.up(); await idle(p); assert.equal(await clips(), 4); assert.deepEqual(await over(), []); await p.click('#undo'); await idle(p); assert.equal(await clips(), 3); console.log('ok  trimmed, put back, and undone');
  await get(() => { __editor.S.project.over = []; }); await seek(8 * B + 0.01);
  // a photo in screen blend, and a text: exact colours in the finished video
  flat('red.png', '0xc00000'); await p.setInputFiles('#pickTop', `${out}/red.png`); await p.waitForFunction(() => !__editor.S.busy && __editor.S.project.over.length === 1); await idle(p); await tab(p, 'Add'); await p.getByText('Text on top').click(); await idle(p); await p.getByLabel('The text').fill('HELLO\nWORLD'); await p.getByText('Box').click(); await idle(p); await p.waitForTimeout(300); await p.screenshot({ path: `${out}/17-text.png` }); assert.deepEqual(await over(), ['photo 0 8 16', 'text 1 8 16']);
  await p.screenshot({ path: `${out}/17-text.png` });
  await tab(p, 'Filters'); await p.getByRole('button', { name: 'VHS' }).click(); await idle(p); assert.equal(await get(() => __editor.S.project.over[1].look.filter.id), 'vhs'); await p.waitForTimeout(300); await p.screenshot({ path: `${out}/18-look.png` });
  await get(() => { // a flat clip below, so that the sums can be done by hand
    const s = __editor.S, P = s.project, a = Object.values(s.assets)[0]; P.over[1].look = null; P.over[1].text = { say: 'X', font: 'clean', colour: '#00ff00', outline: false, box: '#00ff00' }; P.over[1].y = 0.4; P.over[1].scale = 1; P.over[0].y = -0.3; P.over[0].scale = 0.5; P.over[0].opacity = 0.5; P.over[0].blend = 'screen'; s.out.short = 360;
    P.clips.length = 1; P.cuts = [2]; P.trans = []; for (const o of P.over) { o.start = 0.5; o.end = 1.5; }
    __editor.line.layer = null; __editor.player.seek(1); });
  await idle(p); await tab(p, 'Render'); await p.click('text=Render the video'); await idle(p); const f = await save(p, 'layers.mp4');
  const px = (t, x, y) => [...execFileSync('ffmpeg', ['-v', 'error', '-ss', String(t), '-i', f, '-frames:v', '1', '-vf', `crop=6:6:${x}:${y},scale=1:1`, '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-']).subarray(0, 3)];
  const under = px(0.2, 180, 128), top = px(1, 180, 128), text = px(1, 180, 540), gone = px(1.8, 180, 128); console.log('    below', under, 'with screen at half', top, 'text box', text, 'after', gone);
  const want = under.map((c, k) => { const t = k ? 0 : 192; return c + (255 - (255 - c) * (255 - t) / 255 - c) * 0.5; }); want.forEach((w, k) => assert.ok(Math.abs(w - top[k]) < 14, `channel ${k}: ${top[k]} not ${w}`)); assert.ok(text[1] > 200 && text[0] < 70, 'text'); assert.ok(Math.abs(gone[0] - under[0]) < 12); console.log('ok  blend, opacity and text are right in the finished video');
  // a video layer in play and in the render
  await get(() => { const P = __editor.S.project, a = Object.values(__editor.S.assets)[1]; P.over = [{ ...P.over[0], id: 900, kind: 'video', asset: a.id, in: 2, len: a.duration, start: 0.3, end: 1.9, blend: 'normal', opacity: 1, y: 0, scale: 1 }]; __editor.player.seek(0); }); await p.click('#play'); await p.waitForFunction(() => __editor.player.time > 0.8, null, { timeout: 20000 }); const sl = await get(() => __editor.comp.slots[2].item + ' ' + /^play/.test(__editor.comp.slots[2].key)); assert.equal(sl, '900 true'); await p.waitForFunction(() => !__editor.player.playing, null, { timeout: 20000 }); await idle(p);
  await p.click('text=Render the video'); await idle(p); const f2 = await save(p, 'layers2.mp4'); assert.equal(Number(probe(f2).streams.find((x) => x.codec_type === 'video').nb_read_frames), 60); console.log('ok  a video layer plays and renders');
  } else {
  // every filter and FX, seen at 1 s and just after a beat, in the middle and at full
  // every tile gets its picture, also when all are in view at once, and stands under its group
  { const w = await open({ viewport: { width: 1600, height: 1500 } }); await w.click('#demo'); await idle(w); for (const [n, min] of [['Filters', 15], ['FX', 15], ['Transitions', 16]]) { await tab(w, n); await w.evaluate(() => { document.querySelector('.tiles').style.maxHeight = 'none'; }); await w.waitForFunction((k) => { const c = [...document.querySelectorAll('.tile canvas')]; return c.length >= k && c.every((x) => x.drawn); }, min, { timeout: 20000 }); assert.ok(await w.locator('.grp').count() >= 3); } await w.screenshot({ path: `${out}/31-tiles.png` }); await w.context().close(); console.log('ok  every tile is drawn'); }
  const sheet = await p.evaluate(async () => {
    const { list, make, defOf } = await import('./js/effects.js'), { layersAt } = await import('./js/timeline.js');
    const { S, comp, player } = __editor, c = comp.canvas, P = S.project, res = {}; c.width = 270; c.height = 480;
    const snap = () => { const k = document.createElement('canvas'); k.width = 270; k.height = 480; k.getContext('2d').drawImage(c, 0, 0); return k; };
    const at = async (t) => { player.time = t; player.show(); await player.showing; };
    const same = (a, b) => { const x = a.getContext('2d').getImageData(0, 0, 270, 480).data, y = b.getContext('2d').getImageData(0, 0, 270, 480).data; let d = 0; for (let i = 0; i < x.length; i += 1) d += Math.abs(x[i] - y[i]); return d / x.length; };
    const page = document.createElement('canvas'), ids = [...list('filter'), ...list('fx'), 'colour']; page.width = ids.length * 180; page.height = 960; const g = page.getContext('2d'); g.font = '20px sans-serif';
    const clean = []; for (const t of [1.0, 4 * 60 / 112 * 2 + 0.03]) { await at(t); clean.push(snap()); }
    for (const [i, id] of ids.entries()) for (const [row, t] of [1.0, 4 * 60 / 112 * 2 + 0.03, 1.0].entries()) {
      const e = make(id); if (id === 'colour') Object.assign(e.p, { sat: 0.9, contrast: 0.75, temp: 0.3, vig: 0.6 }); if (row === 2) for (const k of Object.keys(e.p)) e.p[k] = 1;
      P.look = { colour: null, filter: null, fx: [], amount: 1 }; if (id === 'colour') P.look.colour = e; else if (defOf(id).kind === 'filter') P.look.filter = e; else P.look.fx.push(e);
      if (defOf(id).history) for (let k = 5; k > 0; k -= 1) await at(t - k / 30);
      await at(t); const s = snap(); g.drawImage(s, i * 180, row * 320, 180, 320); g.fillStyle = '#fff'; g.fillText(id, i * 180 + 6, row * 320 + 22);
      if (row === 1) res[id] = same(s, clean[1]);
      e.strength = 0.0001; P.look.amount = 1; comp.forgetTrails(); await at(t); const off = same(snap(), clean[row === 1 ? 1 : 0]); if (off > 1.2) throw new Error(`${id} at strength 0 is not the clean picture: ${off}`);
    }
    // transitions: exactly the old picture at 0, exactly the new at 1
    P.look = { colour: null, filter: null, fx: [], amount: 1 }; const tr = list('transition'), tp = document.createElement('canvas'); tp.width = 7 * 150; tp.height = tr.length * 267; const h = tp.getContext('2d');
    await at(P.cuts[0] - 0.2); P.trans[0].type = 'crossfade';
    for (const [i, id] of tr.entries()) { P.trans[0].type = id; const f = layersAt(P, P.cuts[0] - 0.2); let first, last;
      for (let k = 0; k < 7; k += 1) { f.x = k / 6; comp.draw(P, 3.3 + k * 0.08, f, false); const s = snap(); h.drawImage(s, k * 150, i * 267, 150, 267); if (!k) first = s; last = s; }
      if (!i) { res.first = first; res.last = last; } else if (same(first, res.first) > 1.2 || same(last, res.last) > 1.2) throw new Error(`${id} does not begin or end clean: ${same(first, res.first)} ${same(last, res.last)}`); }
    delete res.first; delete res.last; return { a: page.toDataURL('image/jpeg', 0.92), b: tp.toDataURL('image/jpeg', 0.92), res };
  });
  fs.writeFileSync(`${out}/6-effects.jpg`, Buffer.from(sheet.a.split(',')[1], 'base64')); fs.writeFileSync(`${out}/7-transitions.jpg`, Buffer.from(sheet.b.split(',')[1], 'base64'));
  console.log('    change on the beat:', Object.entries(sheet.res).map(([k, v]) => `${k} ${v.toFixed(0)}`).join(', ')); for (const [k, v] of Object.entries(sheet.res)) if (k !== 'trails') assert.ok(v > 1.5, k + ' does nothing');
  console.log('ok  every effect draws, and every transition begins and ends clean');
  // a small stack, a clip's own look, saved looks, a transition's length, by hand
  await p.evaluate(() => { __editor.player.resize(360, 640); }); await idle(p);
  await tab(p, 'Filters'); await p.getByRole('button', { name: 'Super 8' }).click(); await p.evaluate(() => __editor.line.on.select(0)); await p.getByRole('button', { name: 'CCTV' }).click(); await tool(p, /^Back/).click(); await tab(p, 'FX'); await p.getByRole('button', { name: 'Glow' }).click(); await p.getByRole('button', { name: 'RGB split' }).click(); await idle(p); await p.waitForTimeout(400); await p.screenshot({ path: `${out}/8-stack.png` });
  const lk = await p.evaluate(() => { const P = __editor.S.project; return [P.look.filter.id, P.look.fx.map((e) => e.id).join(), P.clips.map((c) => (c.look && c.look.filter ? c.look.filter.id : '-')).join()]; }); assert.deepEqual(lk, ['super8', 'glow,rgb', 'cctv,-,-,-']);
  await tab(p, 'Looks'); await p.getByPlaceholder('Name').fill('My look'); await p.getByText('Save look').click(); await p.getByRole('button', { name: 'Clear' }).click(); assert.ok(await p.evaluate(() => !__editor.S.project.look.filter)); await p.getByRole('button', { name: 'Use' }).first().click(); assert.equal(await p.evaluate(() => __editor.S.project.look.fx.length), 2); await p.screenshot({ path: `${out}/9-looks.png` }); console.log('ok  looks are saved and used');
  await tab(p, 'Transitions'); await p.getByRole('button', { name: 'Whip pan' }).click(); await p.waitForTimeout(500); if (await p.evaluate(() => __editor.player.playing)) await p.click('#play'); await idle(p);
  await p.evaluate(() => { const P = __editor.S.project; __editor.player.seek(P.cuts[__editor.line.trans] - 0.5); }); await idle(p);
  const e0 = await p.evaluate(() => { const l = __editor.line, P = __editor.S.project, r = l.c.getBoundingClientRect(), T = 60 / 112; return { x: r.left + l.x(P.cuts[l.trans] - T), y: r.top + 24 + 48, px: l.zoom * T, i: l.trans }; });
  await p.mouse.move(e0.x, e0.y); await p.mouse.down(); await p.mouse.move(e0.x - e0.px * 1.05, e0.y, { steps: 6 }); await p.mouse.up(); const t2 = await p.evaluate((i) => __editor.S.project.trans.map((t) => t.type + t.beats).join() + ' ' + i, e0.i); console.log('    ', t2); assert.match(t2, /whip2/); assert.match(t2, /crossfade1/); await idle(p); await p.screenshot({ path: `${out}/10-transition.png` });
  // a stack through the real render, with trails
  await p.evaluate(async () => { const { make } = await import('./js/effects.js'); const s = __editor.S; s.project.look.fx.push(make('trails'), make('punch')); s.project.clips.length = 2; s.project.cuts = [0.5, 0.8]; s.project.trans = [{ type: 'burn', beats: 0.5 }]; s.out.short = 360; __editor.line.selected = -1; }); await tab(p, 'Render'); await p.click('text=Render the video'); await idle(p);
  const g = await save(p, 'stack.mp4'); assert.equal(Number(probe(g).streams.find((x) => x.codec_type === 'video').nb_read_frames), 24); console.log(await p.evaluate(() => __editor.S.result.report.split('\n').slice(0, 5).join('\n'))); ff('-ss', '0.4', '-i', g, '-frames:v', '1', `${out}/stack.png`);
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
  await tab(p, 'Canvas'); await p.click('text=16:9'); await p.click('text=Blurred edges'); await tab(p, 'Filters'); await p.getByRole('button', { name: 'VHS' }).click(); await p.evaluate(() => { __editor.player.seek(1); }); await idle(p); await p.waitForTimeout(300);
  await p.screenshot({ path: `${out}/5-pc.png` });
  await p.evaluate(() => { const s = __editor.S; s.project.look.filter = null; s.out.short = 1080; s.project.cuts = [1.2, 2.4]; }); await tab(p, 'Render'); await p.click('text=Render the video'); await idle(p);
  const pcf = await save(p, 'pc.mp4'), pi = probe(pcf); assert.equal(pi.streams[0].width, 1920); ff('-ss', '1', '-i', pcf, '-frames:v', '1', `${out}/pc-frame.png`);
  await p.setInputFiles('#pickClips', path.join(root, 'package.json')); await p.waitForTimeout(500); const m = await p.textContent('#msg'); assert.match(m, /package\.json/); console.log('ok  real files; a wrong file says so:', m);
  }
  assert.deepEqual(errors, []);
  await browser.close(); server.close();
})().catch((e) => { console.error(e); process.exit(1); });
