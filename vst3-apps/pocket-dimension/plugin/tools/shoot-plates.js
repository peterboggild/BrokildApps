/*  The pictures of the page and the manual, from the panel itself.

        node tools/shoot-plates.js <png folder> [name ...]

    The panel's own page is opened in headless Chrome and fed by the engine (pdpanel's data, as in test/groups.js); its
    clock is turned by hand, so a picture is the same every time. They are pictures of the panel, not of a window in a
    host. PDPANEL_DATA and PDGROUPS_DATA name other data files. tools/make-plates.js makes the JPEGs from them.        */
'use strict';
const { open, wait } = require('../test/panelpage.js'), fs = require('fs'), path = require('path');
const [, , dir, ...only] = process.argv;
if (! dir) { console.error('usage: node tools/shoot-plates.js <png folder> [name ...]'); process.exit(1); }
fs.mkdirSync(dir, { recursive: true });
const F = JSON.parse(fs.readFileSync(process.env.PDGROUPS_DATA || 'C:/Users/peter/b/_build/PocketDimension/groups-data.json', 'utf8'));
const AT = { SHORT: 34, DENSE: 46, PULSED: 50, SUSPENDED: 95, SLOW: 95, RISING: 78, LANDING: 60, FALLING: 64, SPARSE: 82, TURNING: 62 };
const ALL = null, POCKET = [14, 66, 1372, 372], TOP = [0, 0, 1400, 440], LOW = [0, 436, 1400, 396], KEYS = [0, 812, 1400, 148];
//  group, which of its three sounds, zip, tab, the part of the panel, and what is done before the picture
const P = {
  'panel':     ['SUSPENDED', 0, 100, 'play', ALL],
  'shut':      ['LANDING', 0, -100, 'play', POCKET], 'half': ['LANDING', 0, 0, 'play', POCKET], 'wide': ['LANDING', 0, 100, 'play', POCKET],
  'play':      ['LANDING', 0, 0, 'play', LOW],
  'engine':    ['DENSE', 0, 0, 'engine', LOW],
  'space':     ['RISING', 0, 0, 'space', LOW],
  'keys':      ['SPARSE', 0, 0, 'keys', LOW],
  'keyboard':  ['SPARSE', 0, 0, 'play', KEYS, () => { __N.kept = [48, 55, 63, 67]; __N.tellWays(); }],
  'drawn':     ['TURNING', 0, 0, 'play', LOW, () => { __PD.pickWay(2); __PD.once('fshp', 7); __PD.giveWay(2, [[0, .95], [.12, .2], [.24, .62], [.38, -.35], [.55, .4], [.74, -.72], [.9, -.1], [1, 0]]); }],
  'settings':  ['PULSED', 0, 100, 'play', [700, 0, 700, 500], () => __PD.settings(true)],
  'rack':      ['SLOW', 0, 0, 'play', [154, 36, 1092, 600], () => document.getElementById('bwfx').click()]
};
for (const g of Object.keys(AT)) P['dim-' + g.toLowerCase()] = [g, 0, 100, 'play', POCKET];
(async () => {
  let bad = 0;
  for (const n in P) {
    if (only.length && ! only.includes(n)) continue;
    const [g, nth, zip, tab, clip, go] = P[n], s = F.filter(s => s.group === g && s.zip === Math.max(0, zip))[nth], o = await open({ dpr: 2 }), pg = o.pg;
    await pg.evaluate(() => { window.__T = performance.now(); performance.now = () => __T; window.requestAnimationFrame = () => 0; document.querySelectorAll('.depth').forEach(c => c.style.transition = 'none'); __PD.S.picture = 'live'; __PD.S.film = true; });
    await pg.evaluate(s => __N.load(s.sound), s);
    await pg.waitForFunction("__PD.Light.live(__PD.S.sound.look)", { timeout: 9000, polling: 50 }).catch(() => { bad++; console.log(n + ': the live picture did not start'); });
    await pg.evaluate((s, zip, tab, upto) => { __T += 5000; __PD.tab(tab); __N.fire('hostParam', { zip }); __PD.M.ev.clear(); for (let i = 0; i < upto; ++i) { __N.fire('meter', s.frames[i]); __T += 33.4; __PD.frame(__T); } }, s, zip, tab, Math.min(AT[g], s.frames.length));
    if (go) { await pg.evaluate(go); await wait(300); await pg.evaluate(() => { __T += 34; __PD.frame(__T); }); }
    await pg.evaluate(() => { document.activeElement && document.activeElement.tagName !== 'INPUT' && document.activeElement.blur(); });
    await wait(250);
    await pg.screenshot({ path: path.join(dir, n + '.png'), ...(clip ? { clip: { x: clip[0], y: clip[1], width: clip[2], height: clip[3] } } : {}) });
    const e = await pg.evaluate(() => __errors); if (e.length || o.failed.length) { bad++; console.log(n + ': ' + (e[0] || '') + ' ' + (o.failed[0] || '')); }
    await o.close(); console.log(n);
  }
  process.exit(bad ? 1 : 0);
})().catch(e => { console.error(e); process.exit(1); });
