/*  The plates for page and manual:  node test/release.js <folder>      (docs/shots/release holds the last set)
    The whole panel at double size with a phrase sounding, each drawer, the sound list, the settings, and the ten
    dimensions large.  The meter frames are the engine's (pdpanel groups > groups-data.json); the clock is turned by hand. */
const { open, wait } = require('./panelpage.js'), fs = require('fs'), path = require('path');
const dir = process.argv[2], only = process.argv.slice(3), F = JSON.parse(fs.readFileSync(process.env.PDGROUPS_DATA || 'C:/Users/peter/b/_build/PocketDimension/groups-data.json', 'utf8')); fs.mkdirSync(dir, { recursive: true });
const AT = { SHORT: 34, DENSE: 46, PULSED: 50, SUSPENDED: 95, SLOW: 95, RISING: 78, LANDING: 60, FALLING: 64, SPARSE: 82, TURNING: 62 };
const PLATES = {
  'panel':     { g: 'DENSE' },
  'panel-2':   { g: 'FALLING' },
  'engine':    { g: 'SUSPENDED', go: () => __PD.tab('engine') },
  'space':     { g: 'SLOW', go: () => __PD.tab('space') },
  'keys':      { g: 'RISING', go: () => { __PD.tab('keys'); __N.kept = [48, 55, 63, 67]; __N.tellWays(); } },
  'ways':      { g: 'LANDING', go: () => { __PD.pickWay(2); __PD.once('fshp', 7); __PD.giveWay(2, [[0, .95], [.12, .2], [.24, .62], [.38, -.35], [.55, .4], [.74, -.72], [.9, -.1], [1, 0]]); } },
  'sounds':    { g: 'DENSE', go: () => __PD.chart(true) },
  'settings':  { g: 'DENSE', go: () => __PD.settings(true) },
  'rack':      { g: 'DENSE', go: () => document.getElementById('bwfx').click() }
};
(async () => {
  const o = await open({ dpr: 2 }), pg = o.pg; await pg.mouse.move(1390, 5); await pg.evaluate(() => { __N.user = []; __N.fire('userSounds', []); window.__T = performance.now(); performance.now = () => __T; window.requestAnimationFrame = () => 0; document.querySelectorAll('.depth').forEach(c => c.style.transition = 'none'); });
  const play = async g => { const s = F.find(s => s.group === g), n = Math.min(AT[g], s.frames.length); await pg.evaluate(s => { __PD.tab('play'); __PD.pickWay(0); __PD.chart(false); __PD.settings(false); BWFX.isOpen() && BWFX.close(); __N.load(s.sound); document.activeElement && document.activeElement.blur(); }, s); await pg.waitForFunction(g => __PD.Light.live(g), { timeout: 20000, polling: 50 }, g); await pg.evaluate(([s, n]) => { __T += 5000; __N.fire('hostParam', { zip: s.zip }); __PD.M.ev.clear(); for (let i = 0; i < n; ++i) { __N.fire('meter', s.frames[i]); __T += 33.4; __PD.frame(__T); } }, [s, n]); await wait(500); };
  const shot = (name, clip) => pg.screenshot({ path: path.join(dir, name + '.jpg'), type: 'jpeg', quality: 92, ...(clip ? { clip } : {}) });
  for (const n in PLATES) { if (only.length && ! only.includes(n)) continue; await play(PLATES[n].g); if (PLATES[n].go) { await pg.evaluate(PLATES[n].go); await wait(500); } await shot(n); }
  for (const g in AT) { const name = await pg.evaluate(g => DIMENSIONS[g][0].toLowerCase(), g); if (only.length && ! only.includes(name)) continue; await play(g); await shot('dimension-' + name, { x: 20, y: 4, width: 1360, height: 436 }); }
  const e = await pg.evaluate(() => __errors); if (e.length || o.failed.length) { console.log(e[0], o.failed[0]); process.exitCode = 1; } await o.close();
})().catch(e => { console.error(e); process.exit(1); });
