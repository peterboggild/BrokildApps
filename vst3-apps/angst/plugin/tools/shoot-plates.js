/*  The pictures of the page and the manual, from the panel itself.

        node tools/shoot-plates.js <png folder> [name ...]

    The panel's own page is opened in headless Chrome and fed by the engine (anpanel's data, as in test/shots.js). They are
    pictures of the panel, not of a window in a host. ANPANEL_DATA names another data file. tools/make-media.js makes the
    JPEGs from them.                                                                                                    */
'use strict';
const { open, wait, data } = require('../test/panelpage.js'), path = require('path'), fs = require('fs');
const [, , dir, ...only] = process.argv;
if (! dir) { console.error('usage: node tools/shoot-plates.js <png folder> [name ...]'); process.exit(1); }
fs.mkdirSync(dir, { recursive: true });
const BUILD = /AN_BUILD_ID "([^"]+)"/.exec(fs.readFileSync(path.join(__dirname, '../CMakeLists.txt'), 'utf8'))[1];
const ALL = null, PANIC = [30, 466, 1340, 186], LOW = [30, 654, 1340, 326], TOP = [30, 0, 1340, 462];
//  what is played, the drawer, the part of the panel, what is done before the picture, and the settings of the skins
const held = () => document.getElementById('attackBtn').classList.add('held');
const P = {
  panel: { play: 'default' },
  display: { play: 'torn', clip: [372, 84, 656, 372] }, main: { play: 'default', clip: TOP },
  attack: { play: 'attack', js: held, clip: PANIC },
  keyboard: { play: 'default', clip: LOW }, oscillators: { tab: 'osc', clip: LOW }, shape: { tab: 'shape', play: 'default', clip: LOW },
  motion: { tab: 'motion', clip: LOW, js: () => { __AN.once('lfo1_target', 1); __AN.once('lfo1_amt', .6); __AN.once('lfo1_shape', 1); __AN.once('lfo2_range', 2); __AN.once('lfo2_target', 13); __AN.once('lfo2_amt', .4); } },
  end: { tab: 'end', play: 'reese', clip: LOW },
  sounds: { js: () => __AN.chart(true) },
  learn: { clip: [1040, 80, 330, 250], js: () => { __N.fire('ccmap', { map: { cutoff: 74 }, learn: '' }); const r = document.querySelector('[data-id=cutoff]').getBoundingClientRect(); __AN.menu('cutoff', { clientX: r.left + 40, clientY: r.top + 40 }); } },
  settings: { prefs: { wander: true }, wait: 2000, clip: [200, 66, 1000, 400], js: () => __AN.settings(true) },
  cracks: { prefs: { skin: 'bone', wander: true, part: ['red'] }, play: 'default', js: () => __AN.Skins.crack(1), clip: [30, 460, 700, 520] },
  rack: { js: () => BWFX.open(), clip: [154, 36, 1092, 550] }
};
for (const s of ['black', 'red', 'green', 'bone', 'steel']) P['skin-' + s] = { prefs: { skin: s }, play: 'default' };
(async () => {
  let bad = 0;
  for (const n in P) {
    if (only.length && ! only.includes(n)) continue; const s = P[n];
    const o = await open({ dpr: 2, prefs: Object.assign({ skin: 'black', wander: false, slow: true, secs: 20, cracks: true }, s.prefs) }), pg = o.pg;
    await wait(400); if (s.tab) await pg.evaluate(t => __AN.tab(t), s.tab); if (s.js) await pg.evaluate(s.js); if (s.play) await pg.evaluate(p => __N.play(p), s.play);
    await wait(s.wait || 900); const c = s.clip;
    await pg.screenshot({ path: path.join(dir, n + '.png'), ...(c ? { clip: { x: c[0], y: c[1], width: c[2], height: c[3] }, captureBeyondViewport: false } : {}) });
    const e = await pg.evaluate(() => __errors.concat(__AN.Skins.trouble || [])), id = await pg.evaluate(() => document.body.innerText.match(/\b2[6-9]\d{4}\.\d+\b/));
    if (e.length || o.failed.length) { bad++; console.log(n + ': ' + (e[0] || '') + ' ' + (o.failed[0] || '')); } if (! id || id[0] !== BUILD) { bad++; console.log(n + ': the panel says build ' + (id && id[0]) + ', CMakeLists.txt ' + BUILD); }
    await o.close(); console.log(n);
  }
  process.exit(bad ? 1 : 0);
})().catch(e => { console.error(e); process.exit(1); });
