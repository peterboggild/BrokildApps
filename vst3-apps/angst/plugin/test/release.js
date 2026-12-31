/*  The plates for page and manual:  node test/release.js <folder> [name ...]     (docs/shots/release holds the last set)
    The panel at double size.  Every curve in the display is the engine's own, played by the sound whose name is shown. */
const { open, wait } = require('./panelpage.js'), fs = require('fs'), path = require('path');
const dir = process.argv[2], only = process.argv.slice(3); fs.mkdirSync(dir, { recursive: true });
const held = () => document.getElementById('attackBtn').classList.add('held');
const PLATES = {
  'panel':        { sound: 'KNUCKLE' },
  'phrase':       { sound: 'KNUCKLE', play: 'default' },
  'attack':       { sound: 'KNUCKLE', play: 'attack', go: held },
  'skin-black':   { sound: 'KNUCKLE', play: 'default' },
  'skin-red':     { skin: 'red', sound: 'KNUCKLE', play: 'default' },
  'skin-green':   { skin: 'green', sound: 'KNUCKLE', play: 'default' },
  'skin-bone':    { skin: 'bone', sound: 'KNUCKLE', play: 'default' },
  'skin-steel':   { skin: 'steel', sound: 'KNUCKLE', play: 'default' },
  'skin-change':  { sound: 'KNUCKLE', play: 'default', go: async () => { __AN.Skins.hold(0); await __AN.Skins.to('red'); await new Promise(r => setTimeout(r, 400)); __AN.Skins.hold(.5); } },
  'cracks':       { sound: 'KNUCKLE', play: 'default', wander: true, go: () => __AN.Skins.crack(.8) },
  'keyboard':     { sound: 'KNUCKLE', play: 'default', clip: { x: 20, y: 655, width: 1360, height: 310 } },
  'oscillators':  { sound: 'KNUCKLE', play: 'default', tab: 'osc' },
  'shape':        { sound: 'KNUCKLE', play: 'default', tab: 'shape' },
  'motion':       { sound: 'KNUCKLE', play: 'default', tab: 'motion', go: () => { __AN.once('lfo1_target', 1); __AN.once('lfo1_amt', .6); __AN.once('lfo1_shape', 1); } },
  'end':          { sound: 'KNUCKLE', play: 'default', tab: 'end' },
  'settings':     { asItComes: true, sound: 'KNUCKLE', go: async () => { __AN.settings(true); await new Promise(r => setTimeout(r, 2500)); } },
  'settings-window': { sound: 'KNUCKLE', go: () => { __AN.settings(true); document.querySelector('#settings [data-h=set-window]').click(); } },
  'sounds':       { sound: 'KNUCKLE', go: () => __AN.chart(true) },
  'rack':         { sound: 'KNUCKLE', go: () => BWFX.open() },
  'midi-learn':   { sound: 'KNUCKLE', go: () => { __N.fire('ccmap', { map: { cutoff: 74, bite: 21 }, learn: 'dirt' }); } }
};
(async () => {
  for (const n in PLATES) {
    if (only.length && ! only.includes(n)) continue; const s = PLATES[n];
    const o = await open({ dpr: 2, prefs: s.asItComes ? { skin: 'black' } : { skin: s.skin || 'black', wander: !! s.wander, every: 30, part: ['red'], slow: true, secs: 20, cracks: true } }), pg = o.pg;
    await pg.mouse.move(700, 480); await pg.evaluate(() => { __N.user = []; __N.fire('userSounds', []); }); await wait(500);
    if (s.tab) await pg.evaluate(t => __AN.tab(t), s.tab); if (s.play) await pg.evaluate(p => __N.play(p), s.play); if (s.go) await pg.evaluate(s.go);
    if (! s.play) await wait(700); await wait(1100); await pg.screenshot({ path: path.join(dir, n + '.jpg'), type: 'jpeg', quality: 92, ...(s.clip ? { clip: s.clip } : {}) });
    const e = await pg.evaluate(() => __errors.concat(__AN.Skins.trouble || [])); if (e.length || o.failed.length) { console.log(n, e[0], o.failed[0]); process.exitCode = 1; } await o.close(); console.log(n);
  }
})().catch(e => { console.error(e); process.exit(1); });
