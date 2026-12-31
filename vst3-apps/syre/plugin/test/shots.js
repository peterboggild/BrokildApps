/*  Pictures of the panel to look at:  node test/shots.js <folder> [name ...]
    node test/shots.js <folder> --release   the plates for the page: JPEG at twice the size (2800 x 1800)          */
const { open, wait } = require('./panelpage.js'), path = require('path'), fs = require('fs');
const out = process.argv[2], release = process.argv.includes('--release'), want = process.argv.slice(3).filter(a => a !== '--release'); fs.mkdirSync(out, { recursive: true });
const snd = i => `__N.fire; (${String(i)})`;
const SHOTS = {
  front: { sound: 6, play: ['wander', 20] }, rest: {}, plain: { sound: 6, js: () => __SY.once('plain', 1) },
  'lane-accent': { sound: 7, js: () => __SY.openLane(0), play: ['plain', 9] }, 'lane-dirt': { sound: 11, js: () => __SY.openLane(4) }, 'lane-filter': { sound: 7, js: () => __SY.openLane(5) }, 'lane-octave': { sound: 7, js: () => __SY.openLane(2) },
  plan: { sound: 6, js: () => __SY.openLane(3), play: ['wander', 20] }, 'plan-speakers': { sound: 8, js: () => { __SY.once('phones', 1); __SY.once('lx_amt', 0); __SY.openLane(6); } },
  extras: { sound: 8, js: () => __SY.rpop(), play: ['reply', 14] }, drawer: { js: () => __SY.drawer() }, sounds: { sound: 3, js: () => __SY.chart(true) }, 'sounds-smallest': { sound: 3, js: () => __SY.chart(true), size: .6 },
  grudge: { sound: 3, js: () => __SY.once('grudge', 1), play: ['angry', 60] }, drain: { sound: 11, play: ['drain', 40] },
  'grudge-drain': { sound: 11, js: () => { __SY.once('grudge', .9); }, play: ['drain', 100] }, 'acid-full': { sound: 11, js: () => { for (const l of __SY.LID) { __SY.once(l + '_amt', 1); __SY.once(l + '_wild', .6); } for (const id of ['carry', 'grudge', 'reply', 'drain', 'after']) __SY.once(id, 1); } },
  hint: { js: () => __SY.showHint(__SY.CTL.reso.e, 'reso') }, menu: { js: () => { const r = __SY.CTL.cutoff.e.getBoundingClientRect(); __SY.menu('cutoff', { clientX: r.left + 50, clientY: r.top + 50 }); } },
  settings: { js: () => __SY.settings() }, help: { js: () => __SY.help() }, rack: { js: () => BWFX.open() },
  smallest: { sound: 6, play: ['wander', 20], size: .6 }, 'smallest-plan': { sound: 6, js: () => __SY.openLane(3), size: .6 }, '150': { sound: 11, play: ['drain', 100], size: 1.5, js: () => __SY.once('grudge', .9) }, '150-lane': { sound: 11, js: () => __SY.openLane(4), size: 1.5 }, largest: { sound: 11, play: ['drain', 40], size: 2 }
};
const PLATES = { panel: 'rest', 'phrase-running': 'front', 'lanes-accent': 'lane-accent', 'lanes-drives': 'lane-dirt', 'lanes-filters': 'lane-filter', 'floor-plan': 'plan', 'floor-plan-speakers': 'plan-speakers', 'reply-details': 'extras', 'more-drawer': 'drawer',
                 settings: 'settings', 'keys-help': 'help', 'sound-list': 'sounds', rack: 'rack', 'midi-learn-menu': 'menu', 'falling-apart': 'grudge-drain', plain: 'plain' };
if (release) { for (const n in SHOTS) if (! Object.values(PLATES).includes(n)) delete SHOTS[n]; for (const p in PLATES) { const s = SHOTS[PLATES[p]]; s.dpr = 2; s.file = p + '.jpg'; } }
(async () => {
  for (const n in SHOTS) {
    if (want.length && ! want.includes(n)) continue; const s = SHOTS[n], k = s.size || 1;
    const o = await open({ width: Math.round(1400 * k), height: Math.round(900 * k), dpr: s.dpr || 1 });
    if (s.sound != null) { await o.pg.evaluate(i => window.__JUCE__.backend.emitEvent('sy', { k: 'factory', i: __OLD[i] }), s.sound); await wait(80); }
    if (s.js) await o.pg.evaluate(s.js); if (s.play) await o.pg.evaluate(p => { for (let i = Math.max(0, p[1] - 30); i <= p[1]; ++i) __N.play(p[0], i); }, s.play);
    await wait(700); await o.pg.screenshot(s.file ? { path: path.join(out, s.file), type: 'jpeg', quality: 88 } : { path: path.join(out, n + '.png') });
    const e = await o.pg.evaluate(() => __errors); if (e.length) console.log(n, e.slice(0, 3)); await o.close(); console.log(n);
  }
})();
