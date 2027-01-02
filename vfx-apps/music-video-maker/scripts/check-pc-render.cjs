/* The render made by the PC (native/) against the one made by the browser: the same edit, both ways, picture for picture.
   node scripts/check-pc-render.cjs <Syn++ program> [look|every|formats|smooth|big|all] [folder]     needs playwright and ffmpeg; CHANNEL=msedge for another browser;
   SMOOTH=must: a PC that cannot make the pictures in between fails the check (without it, that is only said) */
const { chromium } = require('playwright');
const http = require('http'), fs = require('fs'), path = require('path'), assert = require('assert/strict'), { execFileSync, spawn } = require('child_process');
const exe = path.resolve(process.argv[2]), part = process.argv[3] || 'all', root = path.resolve(__dirname, '..'), out = path.resolve(process.argv[4] || fs.mkdtempSync(require('os').tmpdir() + '/pc-')); fs.mkdirSync(out, { recursive: true });
const on = (x) => part === x || part === 'all', TYPE = { '.html': 'text/html', '.js': 'text/javascript', '.css': 'text/css' };
const server = http.createServer((q, r) => { const f = path.join(root, decodeURIComponent(q.url.split('?')[0]).replace(/\/$/, '/index.html')); if (!f.startsWith(root) || !fs.existsSync(f)) { r.statusCode = 404; r.end(); return; } r.setHeader('content-type', TYPE[path.extname(f)] || 'application/octet-stream'); r.end(fs.readFileSync(f)); });
const ff = (...a) => execFileSync('ffmpeg', ['-v', 'error', '-y', ...a]), probe = (f) => JSON.parse(execFileSync('ffprobe', ['-v', 'error', '-count_frames', '-show_streams', '-show_format', '-of', 'json', f]));
const W = 48, H = 27, shots = (f, n) => { const b = execFileSync('ffmpeg', ['-v', 'error', '-i', f, '-vf', `scale=${W}:${H}:flags=area:in_color_matrix=bt709`, '-fps_mode', 'passthrough', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-'], { maxBuffer: 1 << 28 }), s = W * H * 3; assert.equal(b.length / s, n, f); return Array.from({ length: n }, (_, i) => b.subarray(i * s, i * s + s)); };
const off = (a, b) => a.reduce((s, v, i) => s + Math.abs(v - b[i]), 0) / a.length;
(async () => {
  await new Promise((r) => server.listen(0, r)); const url = `http://localhost:${server.address().port}/`;
  const port = process.env.PORT || '47810'; // PORT=47811: beside a Syn++ that is installed and open
  const mod = spawn(exe, ['--headless', '--port', port, '--look', out, '--origin', url.slice(0, -1), '--videos', path.join(out, 'videos'), '--cache', path.join(out, 'cache')], { stdio: ['ignore', 'pipe', 'inherit'] }); let said = ''; mod.stdout.on('data', (d) => { said += d; });
  const browser = await chromium.launch({ channel: process.env.CHANNEL || undefined, args: ['--disable-features=LocalNetworkAccessChecks'] });
  try {
    for (let i = 0; i < 300 && !/DNxHR.*\n/.test(said); i += 1) { assert.equal(mod.exitCode, null, 'the program ended'); await new Promise((r) => setTimeout(r, 100)); } console.log(said);
    ff('-f', 'lavfi', '-i', 'testsrc2=s=640x360:r=30:d=6', '-f', 'lavfi', '-i', 'sine=440:r=48000:d=6', '-c:v', 'libx264', '-g', '45', '-pix_fmt', 'yuv420p', '-colorspace', 'bt709', '-color_primaries', 'bt709', '-color_trc', 'bt709', '-c:a', 'aac', `${out}/a.mp4`);
    ff('-f', 'lavfi', '-i', 'smptehdbars=s=360x640:r=25:d=6', '-vf', 'drawbox=x=t*50:y=60:w=70:h=70:c=orange:t=fill', '-c:v', 'libx264', '-bf', '2', '-pix_fmt', 'yuv420p', `${out}/b0.mp4`); ff('-display_rotation', '90', '-i', `${out}/b0.mp4`, '-c', 'copy', `${out}/b.mp4`);
    ff('-f', 'lavfi', '-i', 'testsrc=s=300x200', '-frames:v', '1', `${out}/p.png`);
    const page = await (await browser.newContext({ viewport: { width: 1440, height: 900 } })).newPage(), errors = []; page.on('pageerror', (e) => errors.push(e.message)); page.on('console', (m) => { if (m.type() === 'error') errors.push(m.text()); }); page.setDefaultTimeout(60000);
    if (port !== '47810') await page.route('http://127.0.0.1:47810/**', (r) => r.continue({ url: r.request().url().replace(':47810', ':' + port) }));
    await page.goto(url); await page.waitForFunction(() => window.__editor); const idle = () => page.waitForFunction(() => !__editor.S.busy && !__editor.player.showing, null, { timeout: 120000 });
    await page.setInputFiles('#pickClips', [`${out}/a.mp4`, `${out}/b.mp4`]); await idle();
    const set = (o) => page.evaluate((x) => { Object.assign(__editor.S.out, x); }, o), render = () => page.locator('#toRender'), text = () => page.textContent('#panel');
    await render().click(); const mine = page.getByRole('button', { name: 'This PC' }); assert.ok(await mine.isDisabled(), 'greyed until it is found');
    if (process.platform === 'win32') { await page.getByRole('button', { name: 'Look for Syn++' }).click(); } else await page.evaluate(() => { __editor.askPC(true); });
    await page.waitForFunction(() => /This PC/.test(document.getElementById('panel').textContent) && [...document.querySelectorAll('#panel .seg button')].find((b) => b.textContent === 'This PC')?.getAttribute('aria-pressed') === 'true'); console.log('ok  found: the choice is no longer grey');
    const onPC = async (name, o) => { await set(o); await mine.click(); await page.locator('#panel .seg').getByRole('button', { name, exact: true }).click(); await page.click('text=Render the video'); await page.waitForFunction(() => __editor.PC.job && __editor.PC.job.over && !__editor.S.busy || /failed/.test(document.getElementById('msg').textContent), null, { timeout: 240000 }); const j = await page.evaluate(() => __editor.PC.job); assert.ok(j && j.file, await page.textContent('#msg')); console.log('    ' + j.report); await page.evaluate(() => { __editor.PC.job = null; }); return j.file; };
    const inPage = async (o) => { await set(o); await page.getByRole('button', { name: 'The browser' }).click(); await page.click('text=Render the video'); await page.waitForFunction(() => __editor.S.result && !__editor.S.busy, null, { timeout: 240000 }); const b = await page.evaluate(async () => { const a = new Uint8Array(await __editor.S.result.file.arrayBuffer()); let s = ''; for (let i = 0; i < a.length; i += 32768) s += String.fromCharCode(...a.subarray(i, i + 32768)); __editor.S.result = null; return btoa(s); }); fs.writeFileSync(`${out}/page.mp4`, Buffer.from(b, 'base64')); return `${out}/page.mp4`; };
    // the edit: a turned clip, a crossfade, blurred edges, effects with memory, a look on it all, a text, a photo, a fractal, a speed curve
    await page.evaluate(() => { const { S } = __editor, p = S.project; p.canvas = '16:9'; p.fit = 'blur'; p.cuts = [1.2, 2.6]; p.trans[0] = { ...p.trans[0], type: 'crossfade' }; p.clips[1].speed = { smooth: false, points: [{ b: 0, v: 0.5 }, { b: 3, v: 2 }] }; p.clips[0].sound = true; });
    const lookPart = on('look') || on('every'); if (lookPart) {
      const compare = async (what, most, n = 78, names = null) => { const a = shots(await inPage({ short: 360, fps: 30, high: true, range: 'all' }), n), b = shots(await onPC('H.264', { short: 360, fps: 30, high: true, range: 'all' }), n), d = a.map((x, i) => off(x, b[i])), worst = Math.max(...d); console.log(`    ${what}: ${(d.reduce((x, y) => x + y) / d.length).toFixed(2)} off on average, ${worst.toFixed(2)} at most (picture ${d.indexOf(worst)})`); if (worst >= most) { ff('-i', `${out}/page.mp4`, '-vf', `select=eq(n\\,${d.indexOf(worst)})`, '-frames:v', '1', `${out}/${what}-page.png`); } if (names) { const by = names.map((x, k) => [x, Math.max(...d.slice(k * 3, k * 3 + 3))]).sort((x, y) => y[1] - x[1]); console.log('    furthest off: ' + by.slice(0, 6).map(([x, v]) => `${x} ${v.toFixed(1)}`).join(', ')); } assert.ok(worst < most, what); };
      if (on('every')) { // each effect, transition and a few fractals for three pictures
        const keep = await page.evaluate(() => JSON.stringify(__editor.S.project));
        for (const kind of ['fx', 'transition']) {
          const names = await page.evaluate(async (k) => { const { EFFECTS, make } = await import('/js/effects.js'), p = __editor.S.project, ids = Object.keys(EFFECTS).filter((x) => (EFFECTS[x].kind === 'transition') === (k === 'transition')), c = p.clips[0], n = ids.length, tr = k === 'transition';
            p.clips = Array.from({ length: tr ? n + 1 : n }, (_, i) => ({ ...structuredClone(c), id: 'e' + i, speed: null, in: (i * 0.37) % 4, look: { colour: null, filter: null, fx: tr ? [] : [make(ids[i])], amount: 1 } })); p.cuts = p.clips.map((_, i) => 0.1 * (i + 1)); p.trans = p.clips.slice(1).map((_, i) => ({ ...p.trans[0], type: tr ? ids[i] : 'cut' })); p.over = []; return ids; }, kind);
          console.log(`    ${names.length} x ${kind}`); await compare(kind, kind === 'fx' ? 11 : 9, kind === 'fx' ? names.length * 3 : names.length * 3 + 3, names);
        }
        await page.evaluate((k) => { __editor.S.project = JSON.parse(k); }, keep);
      }
      if (on('look')) {
      await compare('clips, turned, crossfade and speed', 4);
      await page.evaluate(async () => { const { make } = await import('/js/effects.js'), { S } = __editor, p = S.project, l = (...x) => ({ colour: null, filter: null, fx: x.map(make), amount: 1 }); p.clips[0].look = l('trails', 'glitch'); p.clips[1].look = l('slowdeath'); });
      await page.setInputFiles('#pickTop', `${out}/p.png`); await idle(); await page.evaluate(() => { const o = __editor.S.project.over[0]; Object.assign(o, { start: 0.3, end: 2, x: 0.2, y: -0.1, scale: 0.5, turn: 20, blend: 'screen' }); }); await render().click(); await compare('effects with memory, and a photo', 5);
      await page.evaluate(async () => { const { make } = await import('/js/effects.js'), p = __editor.S.project, l = (...x) => ({ colour: null, filter: null, fx: x.map(make), amount: 1 }); p.clips[0].look = l('echo', 'stutter'); p.clips[1].look = l('stills', 'ghost'); p.clips[1].look.fx[1].p.lag = 0.8; }); await compare('echoes, stills, stutter and a ghost ahead', 5);
      await page.evaluate(async () => { const { newFractal } = await import('/js/fractal.js'), E = __editor; E.S.project.over = []; E.S.project.trans[0].type = 'cut'; E.S.project.clips[1].fractal = newFractal(); }); await compare('a fractal', 6); await page.evaluate(async () => { const F = await import('/js/fractal.js'); __editor.S.project.clips[1].fractal = F.newFractal(F.COMBOS.find(([n]) => n === 'Neon Shell')[1]); }); await compare('two fractals in one', 6);
      console.log('ok  the PC and the browser make the same pictures'); }
    }
    if (on('formats')) {
      const want = { 'H.264': ['h264', 'yuv420p', 'aac', 'mp4'], HEVC: ['hevc', 'yuv420p', 'aac', 'mp4'], 'HEVC 10-bit': ['hevc', 'yuv420p10le', 'aac', 'mp4'], 'AV1 10-bit': ['av1', 'yuv420p10le', 'aac', 'mp4'], 'ProRes 422 HQ': ['prores', 'yuv422p10le', 'pcm_s24le', 'mov'], 'DNxHR HQX': ['dnxhd', 'yuv422p10le', 'pcm_s24le', 'mov'] }; let first = null;
      for (const [name, [codec, pix, sound, ext]] of Object.entries(want)) { const f = await onPC(name, { short: 360, fps: 30, high: true, range: 'all' }), i = probe(f), v = i.streams.find((s) => s.codec_type === 'video'), a = i.streams.find((s) => s.codec_type === 'audio'); assert.deepEqual([v.codec_name, v.pix_fmt, a.codec_name, path.extname(f).slice(1), v.width, v.height, +v.nb_read_frames, v.color_space], [codec, pix, sound, ext, 640, 360, 78, 'bt709']); assert.ok(Math.abs(a.duration - 1.2) < 0.06 && Math.abs(v.duration - 2.6) < 0.05, `sound ${a.duration} picture ${v.duration}`); const s = shots(f, 78); if (!first) first = s; else { const d = Math.max(...s.map((x, k) => off(x, first[k]))); assert.ok(d < 4, `${name} is ${d} off`); } }
      console.log('ok  every format: right kind, size, length, sound and colours');
    }
    if (lookPart || on('formats')) { const copies = fs.readdirSync(`${out}/cache`).filter((x) => /^[0-9a-f]{64}/.test(x)); assert.deepEqual(copies, [], 'the clips were read where they lie: no copies'); assert.ok(fs.existsSync(`${out}/found.json`)); console.log('ok  the clips were read where they lie on the disk, not copied'); }
    if (on('smooth')) { // slow motion made smoother, and taken back
      const hello = await page.evaluate(async () => (await import('/js/native.js')).lookFor()), must = process.env.SMOOTH === 'must';
      if (!hello.smooth) { assert.ok(!must, 'the part for slow motion is missing'); console.log('--  no RIFE beside this program: smoother slow motion not tried'); }
      else {
        const was = await page.evaluate(async () => { const E = __editor, M = await import('/js/timeline.js'), p = E.S.project; for (const c of p.clips) c.fractal = null; M.setSpeed(p, 0, { points: [{ b: 0, v: 0.5 }], smooth: false }); E.line.on.select(0); E.line.draw(); return { asset: p.clips[0].asset, cut: p.cuts[0] }; });
        await page.locator('#tabs, #transport').getByRole('button', { name: /^Speed/ }).click(); await page.getByRole('button', { name: 'Smoother' }).click();
        await page.waitForFunction(() => !__editor.S.busy && document.getElementById('cover').hidden, null, { timeout: 240000 });
        const now = await page.evaluate(() => { const p = __editor.S.project, c = p.clips[0], a = __editor.S.assets[c.asset]; return { asset: c.asset, name: a.name, v: c.speed.points[0].v, cut: p.cuts[0], w: a.w, h: a.h, said: document.getElementById('msg').textContent }; });
        if (now.asset === was.asset && !must && /could not be made/.test(errors.join())) { console.log('--  this machine cannot run RIFE: ' + errors.join().split(String.fromCharCode(10))[0]); errors.length = 0; }
        else {
          assert.ok(now.asset !== was.asset && /x2 smooth/.test(now.name), now.said + ' ' + errors.join()); assert.deepEqual([now.v, now.cut, now.w, now.h], [1, was.cut, 640, 360]);
          const made = fs.readdirSync(`${out}/videos/Slow motion`).filter((x) => /smooth\.mp4$/.test(x)); assert.equal(made.length, 1); const v = probe(`${out}/videos/Slow motion/${made[0]}`).streams[0]; assert.equal(+v.nb_read_frames % 2, 1, 'twice as many pictures, less the one after the last');
          assert.deepEqual(fs.existsSync(`${out}/work`) ? fs.readdirSync(`${out}/work`) : [], []); await page.click('#undo'); assert.equal(await page.evaluate(() => __editor.S.project.clips[0].asset), was.asset);
          console.log(`ok  slow motion made smoother (${v.nb_read_frames} pictures) and taken back`);
        }
      }
      await page.evaluate(() => { __editor.S.project.clips[0].speed = null; }); await render().click();
    }
    if (on('big')) {
      await page.evaluate(() => { for (const c of __editor.S.project.clips) c.fractal = null; }); // too much for a computer without a graphics card
      const f = await onPC('H.264', { short: 2160, fps: 30, high: false, range: 'all' }), v = probe(f).streams.find((s) => s.codec_type === 'video'); assert.deepEqual([v.width, v.height, +v.nb_read_frames], [3840, 2160, 78]); console.log('ok  4K');
      // stopping, and a page that is not Syn's
      await set({ short: 2160 }); await page.click('text=Render the video'); await page.waitForSelector('#pcNow'); await page.locator('#pcNow').getByRole('button', { name: 'Stop' }).click(); await page.waitForFunction(() => __editor.PC.job.over); assert.equal(fs.readdirSync(`${out}/videos`).filter((x) => /part$/.test(x)).length, 0); await page.evaluate(() => { __editor.PC.job = null; });
      const ask = (h) => new Promise((ok) => http.get({ host: '127.0.0.1', port: +port, path: '/hello', headers: h }, (r) => { r.resume(); ok(r.statusCode); })); assert.deepEqual([await ask({ Origin: 'https://evil.example' }), await ask({}), await ask({ Origin: url.slice(0, -1), Host: 'evil.example:' + port }), await ask({ Origin: url.slice(0, -1) })], [403, 403, 403, 200]); console.log('ok  stopped halfway leaves nothing behind; other pages are turned away');
      mod.kill(); await page.waitForFunction(() => { const b = [...document.querySelectorAll('#panel .seg button')].find((x) => x.textContent === 'This PC'); return b && b.disabled; }, null, { timeout: 15000 }); await page.screenshot({ path: `${out}/pc-gone.png` }); console.log('ok  the program closed: the choice is grey again'); errors.length = 0;
    }
    assert.deepEqual(errors, []);
  } catch (err) { console.error(err); process.exitCode = 1; } finally { mod.kill(); await browser.close(); server.close(); }
})();
