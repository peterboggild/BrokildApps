/*  Pictures of the panel to look at:  node test/shots.js <folder> [name ...]   (docs/shots holds the last set)       */
const { open, wait } = require('./panelpage.js'), path = require('path'), fs = require('fs');
const dir = process.argv[2], only = process.argv.slice(3); fs.mkdirSync(dir, { recursive: true });
const SHOTS = {
  'front':        { },
  'sounding':     { scene: 'crowd', ms: 1000 },
  'open':         { scene: 'open', ms: 1100 },
  'shut':         { scene: 'shut', ms: 500 },
  'one':          { scene: 'one', ms: 500 },
  'engine':       { tab: 'engine' },
  'echo-space':   { tab: 'space' },
  'keys':         { tab: 'keys' },
  'drawn':        { go: () => { __PD.pickWay(2); __PD.once('fshp', 7); __PD.giveWay(2, [[0, .95], [.12, .2], [.24, .62], [.38, -.35], [.55, .4], [.74, -.72], [.9, -.1], [1, 0]]); __N.kept = [48, 55, 63, 67]; } },
  'sounds':       { go: () => __PD.chart(true) },
  'settings':     { go: () => __PD.settings(true) },
  'menu':         { go: () => { const e = document.querySelector('[data-id=travel]'), r = e.getBoundingClientRect(); e.dispatchEvent(new MouseEvent('contextmenu', { clientX: r.x + 50, clientY: r.y + 50, bubbles: true })); } },
  'rack':         { go: () => document.getElementById('bwfx').click() },
  'hint':         { go: () => __PD.showHint(document.querySelector('[data-id=throwall]')) },
  'smallest':     { k: .6 },
  'smallest-engine': { k: .6, tab: 'engine' },
  '150':          { k: 1.5, scene: 'crowd', ms: 1000 },
  '150-engine':   { k: 1.5, tab: 'engine' }
};
(async () => {
  for (const n in SHOTS) { if (only.length && ! only.includes(n)) continue; const s = SHOTS[n], k = s.k || 1, o = await open({ width: 1400 * k, height: 960 * k });
    if (s.tab) await o.pg.evaluate(t => __PD.tab(t), s.tab);
    if (s.scene) { await o.pg.evaluate(n => { __N.scenery(n); }, s.scene); await wait(300); await o.pg.evaluate(n => __N.play(n, true), s.scene); await wait(s.ms); await o.pg.evaluate(() => { clearInterval(__N.scene); const n = performance.now; const t = n.call(performance); performance.now = () => t; requestAnimationFrame = () => 0; }); }
    if (s.go) await o.pg.evaluate(s.go); await wait(250);
    await o.pg.screenshot({ path: path.join(dir, n + '.png') }); const e = await o.pg.evaluate(() => __errors); if (e.length || o.failed.length) console.log(n + ': ' + e[0] + ' ' + o.failed[0]); await o.close(); }
})().catch(e => { console.error(e); process.exit(1); });
