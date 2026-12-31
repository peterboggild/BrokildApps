/*  Every control with its MIDI tag on, tab by tab:  node test/learnshot.js <folder> [skin] */
const { open, wait } = require('./panelpage.js'), path = require('path'), fs = require('fs'); fs.mkdirSync(process.argv[2], { recursive: true });
(async () => { const o = await open({ dpr: 1, prefs: { skin: process.argv[3] || 'black', wander: false } }), pg = o.pg; await wait(600);
  for (const t of ['keys', 'osc', 'shape', 'motion', 'end']) { await pg.evaluate(t => { try { __AN.tab(t); } catch (e) {} const m = {}; Object.keys(__AN.S.P).forEach((id, i) => m[id] = 14 + i % 100); __N.fire('ccmap', { map: m, learn: '' }); }, t); await wait(500); await pg.screenshot({ path: path.join(process.argv[2], t + '.png') }); }
  await pg.evaluate(() => { const m = {}; for (let i = 1; i < 5; ++i) m['bwfx_macro' + i] = 20 + i; BWFX.open(); __N.fire('ccmap', { map: m, learn: 'bwfx_macro5' }); }); await wait(900); await pg.screenshot({ path: path.join(process.argv[2], 'rack.png') });
  console.log(await pg.evaluate(() => __errors)); await o.close(); })();
