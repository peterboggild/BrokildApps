/*  Pictures of the panel to look at:  node test/shots.js <folder> [name ...]  */
const { open, wait } = require('./panelpage.js'), path = require('path'), fs = require('fs');
const out = process.argv[2], want = process.argv.slice(3); fs.mkdirSync(out, { recursive: true });
const SHOTS = {
  front: { play: 'default' }, rest: {}, torn: { play: 'torn' }, clean: { play: 'clean' }, reese: { play: 'reese' },
  oscillators: { tab: 'osc' }, shape: { tab: 'shape', play: 'default' }, motion: { tab: 'motion', js: () => { __AN.once('lfo1_target', 1); __AN.once('lfo1_amt', .6); __AN.once('lfo1_shape', 1); } }, end: { tab: 'end', play: 'reese' },
  attack: { play: 'attack', js: () => document.getElementById('attackBtn').classList.add('held') },
  sounds: { js: () => __AN.chart(true) }, hint: { js: () => __AN.showHint(document.querySelector('[data-id=bite]')) }, menu: { js: () => { const r = document.querySelector('[data-id=cutoff]').getBoundingClientRect(); __AN.menu('cutoff', { clientX: r.left + 50, clientY: r.top + 50 }); } },
  'coming-motion': { tab: 'motion', coming: 1 }, 'coming-oscillators': { tab: 'osc', coming: 1 }, 'coming-more': { tab: 'more', coming: 1 },
  rack: { js: () => BWFX.open() },
  '150': { play: 'default', size: 1.5 }, '150-oscillators': { tab: 'osc', size: 1.5 }, 'smallest-attack': { play: 'attack', size: .6, js: () => document.getElementById('attackBtn').classList.add('held') },
  smallest: { play: 'default', size: .6 }, largest: { play: 'torn', size: 1.6 }, 'smallest-oscillators': { tab: 'osc', size: .6 }
};
(async () => {
  for (const n in SHOTS) {
    if (want.length && ! want.includes(n)) continue; const s = SHOTS[n], k = s.size || 1;
    const o = await open({ width: Math.round(1400 * k), height: Math.round(980 * k), data: s.coming ? require('./uiprobe.js').coming() : undefined });
    if (s.tab) await o.pg.evaluate(t => __AN.tab(t), s.tab); if (s.js) await o.pg.evaluate(s.js); if (s.play) await o.pg.evaluate(p => __N.play(p), s.play);
    await wait(900); await o.pg.screenshot({ path: path.join(out, n + '.png') });
    const e = await o.pg.evaluate(() => __errors); if (e.length) console.log(n, e.slice(0, 3)); await o.close(); console.log(n);
  }
})();
