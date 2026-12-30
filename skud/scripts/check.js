/* node scripts/check.js : what can be checked without a browser. */
const fs = require('fs'), path = require('path'), root = path.join(__dirname, '..'), url = (f) => 'file:///' + path.join(root, f).replace(/\\/g, '/');
let n = 0; const ok = (what, cond) => { n += 1; if (!cond) { console.error('FAILED: ' + what); process.exitCode = 1; } };
(async () => {
  const { EFFECTS } = await import(url('syn/js/effects.js')), doom = await import(url('js/doom.js')), { TOOLS, curveValues } = await import(url('js/tools.js')), rc = await import(url('js/recipe.js'));
  const near = (a, b, e = 1e-6) => Math.abs(a - b) < e;

  // the crop: a point of the finished picture and back, for every turn, mirrored or not, at an angle
  for (const q of [0, 1, 2, 3]) for (const flip of [false, true]) for (const angle of [0, 7.5, -12]) {
    const g = { q, flip, angle, box: [0.45, 0.55, 0.5, 0.4] }, [x, y] = rc.outToSrc(g, 6000, 4000, 0.3, 0.8), [u, v] = rc.srcToOut(g, 6000, 4000, x, y);
    ok(`crop there and back q${q} flip${flip} ${angle}`, near(u, 0.3) && near(v, 0.8));
  }
  ok('a quarter turn swaps the sides', rc.outSize({ q: 1, box: [0.5, 0.5, 1, 1] }, 6000, 4000).join() === '4000,6000');
  { const g = { q: 0, flip: false, angle: 10, box: [0.5, 0.5, 1, 1] }; rc.fitBox(g, 6000, 4000); ok('a turned frame is made to fit', rc.inside(g, 6000, 4000) && g.box[2] < 1 && near(g.box[2] / g.box[3], 1, 1e-3)); }
  { const g = { q: 0, flip: false, angle: 0, box: [0.5, 0.5, 1, 1] }; rc.fullBox(g, 6000, 4000, 1); ok('a square frame in a wide photo', near(g.box[2] * 6000, g.box[3] * 4000, 1e-3) && near(g.box[3], 1)); }
  { const a = rc.affine({ q: 0, flip: false, angle: 0, box: [0.5, 0.5, 1, 1] }, 6000, 4000); ok('nothing done is the photo as it is', near(a.c0[0], 0.5) && near(a.c0[1], 0.5) && near(a.ax[0], 1) && near(a.ay[1], 1) && near(a.ax[1], 0)); }

  // the recipe
  const R = rc.fresh(); ok('a new recipe does nothing', rc.chain(R).length === 0);
  R.t.grain.p.amount = 0.3; R.t.light.p.contrast = 0.6; R.filters.push(rc.makeFx('funeral')); R.fx.push(rc.makeFx('mist')); R.t.bw.on = true;
  ok('steps come in their set order', rc.chain(R).map((e) => e.id).join() === 'light,bw,funeral,mist,grain');
  R.t.light.off = true; ok('a tool switched off is left out', !rc.chain(R).some((e) => e.id === 'light'));
  const back = rc.clean(JSON.parse(JSON.stringify(R))); ok('a recipe comes back from storage as it was', JSON.stringify(back) === JSON.stringify(R));
  ok('a broken recipe gives a new one', rc.chain(rc.clean({ t: { light: { p: { contrast: 'x' } } }, filters: [{ id: 'nothing' }, { id: 'glow' }], fx: 7 })).length === 0);
  ok('settings outside their range are brought in', rc.clean({ t: { grain: { p: { amount: 9 } } } }).t.grain.p.amount === 1);

  // the looks name things that are there
  for (const { name, look } of rc.READY) {
    for (const [id, spec] of Object.entries(look.t || {})) { ok(`${name}: tool ${id}`, !!TOOLS[id]); const p = spec.p || (spec.on !== undefined ? {} : spec); for (const k of Object.keys(p)) ok(`${name}: ${id}.${k}`, TOOLS[id] && k in TOOLS[id].params); }
    for (const [id, p] of [...(look.filters || []), ...(look.fx || [])]) { ok(`${name}: ${id}`, !!EFFECTS[id]); for (const k of Object.keys(p || {})) ok(`${name}: ${id}.${k}`, EFFECTS[id] && k in EFFECTS[id].params); }
    const made = rc.applyLook(rc.fresh(), look); ok(`${name} does something`, rc.chain(made).length > 0);
  }
  const R2 = rc.fresh(); R2.t.local.d.pts.push({ x: 0.5, y: 0.5, r: 0.2 }); R2.geo.angle = 3; R2.heal.push({ pts: [[1, 1]], r: 4 }); rc.applyLook(R2, rc.READY[0].look);
  ok('a look leaves crop, retouching and local light alone', R2.t.local.d.pts.length === 1 && R2.geo.angle === 3 && R2.heal.length === 1);
  const saved = rc.lookOf(R2), R3 = rc.applyLook(rc.fresh(), saved); ok('a saved look gives the same again', JSON.stringify(rc.lookOf(R3)) === JSON.stringify(saved));

  // filters and FX
  const fl = doom.filterIds(), fx = doom.fxIds();
  ok('filters are there', fl.length >= 40 && fl.every((id) => EFFECTS[id].kind === 'filter')); ok('fx are there', fx.length >= 10 && fx.every((id) => EFFECTS[id].kind === 'fx'));
  ok('nothing offered needs earlier frames', [...fl, ...fx].every((id) => !EFFECTS[id].history && !EFFECTS[id].echo));
  const names = [...fl, ...fx].map((id) => EFFECTS[id].name); ok('no two share a name', new Set(names).size === names.length);
  for (const [id, d] of Object.entries(TOOLS)) { ok(`tool ${id} is whole`, d.kind === 'tool' && d.name && typeof d.glsl === 'string' && d.glsl.includes('vec3 effect(vec2 uv)')); ok(`tool ${id}: no comment inside a shader`, !d.glsl.includes('//')); }

  // the curve
  const flat = curveValues([[0, 0], [1, 1]]); ok('a straight curve is straight', near(flat[0], 0) && near(flat[1023], 1) && near(flat[512], 512 / 1023, 1e-4));
  const s = curveValues([[0, 0], [0.25, 0.1], [0.75, 0.9], [1, 1]]); let up = true; for (let i = 1; i < 1024; i += 1) if (s[i] < s[i - 1] - 1e-6) up = false; ok('a curve never turns back', up && s[256] < 0.12 && s[767] > 0.88);

  // the 16-bit PNG: head and checksums as the format asks
  const { pngWriter } = await import(url('js/png16.js')), w = pngWriter(3, 2); w.rows(2, new Float32Array([1, 0, 0, 1, 0, 1, 0, 1, 0, 0, 1, 1, 0, 0, 0, 1, 0.5, 0.5, 0.5, 1, 1, 1, 1, 1]));
  const png = Buffer.from(await (await w.done()).arrayBuffer()), zlib = require('zlib');
  ok('png: signature and head', png.subarray(0, 8).toString('hex') === '89504e470d0a1a0a' && png.readUInt32BE(16) === 3 && png.readUInt32BE(20) === 2 && png[24] === 16 && png[25] === 2);
  let at = 8, data = []; while (at < png.length) { const len = png.readUInt32BE(at), type = png.subarray(at + 4, at + 8).toString(); ok(`png: checksum of ${type}`, zlib.crc32(png.subarray(at + 4, at + 8 + len)) === png.readUInt32BE(at + 8 + len)); if (type === 'IDAT') data.push(png.subarray(at + 8, at + 8 + len)); at += 12 + len; }
  const raw = zlib.inflateSync(Buffer.concat(data)); ok('png: the rows', raw.length === 2 * (1 + 18) && raw[0] === 1 && raw[19] === 1);
  ok('png: the top row is the last one handed over', raw.readUInt16BE(1) === 0 && raw.readUInt16BE(7) === 32768 && raw.readUInt16BE(20) === 65535);

  // the TIFF: inks, and a file another program must be able to read
  const { inks, tiffWriter } = await import(url('js/tiff.js'));
  ok('white takes no ink, black only black', inks(1, 1, 1).join() === '0,0,0,0' && inks(0, 0, 0).join() === '0,0,0,1'); ok('red is magenta and yellow', inks(1, 0, 0).map((v) => Math.round(v)).join() === '0,1,1,0');
  let most = 0; for (let r = 0; r <= 1; r += 0.1) for (let g = 0; g <= 1; g += 0.1) for (let b = 0; b <= 1; b += 0.1) most = Math.max(most, inks(r, g, b).reduce((a, v) => a + v, 0)); ok('never more than 300 % ink', most <= 3.0001);
  for (const [bits, colour, per] of [[8, 'rgb', 3], [16, 'rgb', 6], [8, 'cmyk', 4], [16, 'grey', 2]]) { const t = tiffWriter(5, 4, { bits, colour, ppi: 300 }); t.rows(4, new Float32Array(5 * 4 * 4).fill(0.5), true); const b = Buffer.from(await (await t.done()).arrayBuffer()), ifd = b.readUInt32LE(4), n = b.readUInt16LE(ifd), tags = {};
    for (let i = 0; i < n; i += 1) { const p = ifd + 2 + i * 12; tags[b.readUInt16LE(p)] = [b.readUInt16LE(p + 2), b.readUInt32LE(p + 4), b.readUInt32LE(p + 8)]; }
    const strip = zlib.inflateSync(b.subarray(tags[273][2], tags[273][2] + tags[279][2])); ok(`tiff ${colour} ${bits}: head, tags and rows`, b.readUInt16LE(0) === 0x4949 && b.readUInt16LE(2) === 42 && tags[256][2] === 5 && tags[257][2] === 4 && (tags[262][2] & 0xffff) === (colour === 'cmyk' ? 5 : colour === 'grey' ? 1 : 2) && strip.length === 5 * 4 * per); }

  // what works without a network holds every file
  const sw = fs.readFileSync(path.join(root, 'sw.js'), 'utf8');
  for (const f of [...fs.readdirSync(path.join(root, 'js')).map((x) => 'js/' + x), ...fs.readdirSync(path.join(root, 'syn/js')).map((x) => 'syn/js/' + x)]) { const [dir, name] = [path.dirname(f), path.basename(f, '.js')]; ok(`sw.js keeps ${f}`, sw.includes(`'${name}'`) && sw.includes(dir + '/')); }
  // Syn's files are Syn's, untouched
  const syn = path.join(root, '../vfx-apps/music-video-maker/js'); if (fs.existsSync(syn)) for (const f of fs.readdirSync(path.join(root, 'syn/js'))) if (f !== 'fractal.js') ok(`syn/js/${f} is the file Syn has or had`, fs.existsSync(path.join(syn, f)));
  console.log(process.exitCode ? 'checks failed' : `${n} checks passed`);
})();
