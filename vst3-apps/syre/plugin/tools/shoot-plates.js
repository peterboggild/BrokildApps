/*  The pictures of the page and the manual, from the panel itself.

        node tools/shoot-plates.js <png folder> [name ...]

    The panel's own page is opened in headless Chrome and fed by the engine (sypanel's data, as in test/shots.js). They are
    pictures of the panel, not of a window in a host. SYPANEL_DATA names another data file. tools/make-media.js makes the
    JPEGs from them.                                                                                                    */
'use strict';
const { open, wait, data } = require('../test/panelpage.js'), path = require('path'), fs = require('fs');
const [, , dir, ...only] = process.argv;
if (! dir) { console.error('usage: node tools/shoot-plates.js <png folder> [name ...]'); process.exit(1); }
fs.mkdirSync(dir, { recursive: true });
const BUILD = /SY_BUILD_ID "([^"]+)"/.exec(fs.readFileSync(path.join(__dirname, '../CMakeLists.txt'), 'utf8'))[1];
const EDIT = [14, 252, 1372, 522], LOW = [14, 584, 1372, 186];
//  the sound, what is played (the scene, and up to which picture), the part of the panel, and what is done before it
const P = {
  panel: { sound: 'PROCESSION', play: ['wander', 20] }, 'plain-panel': { sound: 'PROCESSION', js: () => __SY.once('plain', 1) },
  plain: { sound: 'FIRST PRESSING', play: ['plain', 9], clip: [14, 70, 1372, 186] },
  lanes: { sound: 'SEVEN AGAINST FIVE', play: ['wander', 20], clip: [14, 256, 1372, 330] },
  'lane-accent': { sound: 'SEVEN AGAINST FIVE', js: () => __SY.openLane(0), play: ['plain', 9], clip: [14, 252, 1372, 340] },
  'lane-octave': { sound: 'PILGRIM', js: () => __SY.openLane(2), clip: [14, 252, 900, 340] },
  'lane-dirt': { sound: 'EIGHT ACIDS', js: () => __SY.openLane(4), clip: [14, 252, 900, 522] }, 'lane-filter': { sound: 'SEVEN AGAINST FIVE', js: () => __SY.openLane(5), clip: [14, 252, 900, 522] },
  plan: { sound: 'PROCESSION', js: () => __SY.openLane(3), play: ['wander', 20], clip: EDIT },
  extras: { sound: 'COURT ECHO', js: () => __SY.rpop(), play: ['reply', 14], clip: [14, 400, 700, 370] },
  tone: { sound: 'AQUA REGIA', clip: LOW },
  crest: { sound: 'LAST CHARGE', clip: [1134, 254, 256, 336], js: () => { for (const l of __SY.LID) { __SY.once(l + '_amt', 1); __SY.once(l + '_wild', .6); } for (const id of ['carry', 'grudge', 'reply', 'drain', 'after']) __SY.once(id, 1); } },
  keys: { sound: 'PROCESSION', play: ['wander', 20], clip: [14, 770, 1372, 126] }, help: { js: () => __SY.help(), clip: [320, 270, 760, 490] },
  drawer: { js: () => __SY.drawer(), clip: [560, 246, 826, 370] }, sounds: { sound: 'AQUA REGIA', js: () => __SY.chart(true) },
  learn: { clip: [170, 74, 420, 260], js: () => { __N.fire('ccmap', { map: { cutoff: 74 }, learn: '' }); const r = __SY.CTL.cutoff.e.getBoundingClientRect(); __SY.menu('cutoff', { clientX: r.left + 60, clientY: r.top + 56 }); } },
  settings: { js: () => __SY.settings(), clip: [900, 0, 500, 320] }, rack: { js: () => BWFX.open(), clip: [180, 32, 1054, 558] }
};
(async () => {
  let bad = 0;
  for (const n in P) {
    if (only.length && ! only.includes(n)) continue; const s = P[n], o = await open({ dpr: 2 }), pg = o.pg;
    if (s.sound) { const i = data.factory.findIndex(f => f.name === s.sound); if (i < 0) throw new Error(s.sound); await pg.evaluate(i => window.__JUCE__.backend.emitEvent('sy', { k: 'factory', i }), i); await wait(80); }
    if (s.js) await pg.evaluate(s.js); if (s.play) await pg.evaluate(p => { for (let i = Math.max(0, p[1] - 30); i <= p[1]; ++i) __N.play(p[0], i); }, s.play);
    await wait(700); const c = s.clip;
    await pg.screenshot({ path: path.join(dir, n + '.png'), ...(c ? { clip: { x: c[0], y: c[1], width: c[2], height: c[3] }, captureBeyondViewport: false } : {}) });
    const e = await pg.evaluate(() => __errors), id = await pg.evaluate(() => document.getElementById('build').textContent.match(/\b2[6-9]\d{4}\.\d+\b/));
    if (e.length || o.failed.length) { bad++; console.log(n + ': ' + (e[0] || '') + ' ' + (o.failed[0] || '')); } if (! id || id[0] !== BUILD) { bad++; console.log(n + ': the panel says build ' + (id && id[0]) + ', CMakeLists.txt ' + BUILD); }
    await o.close(); console.log(n);
  }
  process.exit(bad ? 1 : 0);
})().catch(e => { console.error(e); process.exit(1); });
