/*  Writes docs/PANEL-PARTS.md from the panel itself, so the table cannot disagree with it:  node tools/make-parts.js  */
const { open, ROOT } = require('../test/panelpage.js'), fs = require('fs'), path = require('path');
const WHAT = {
  'panel-ground': 'The whole panel behind everything: black lacquer under one cold tube. No text, no lines.',
  'display-bezel': 'Frame and black glass of the central display. The glass starts 5 in from each edge; the signal is drawn on it.',
  'display-gloss': 'Reflection laid OVER the signal. Mostly transparent.',
  'dial-large-body': 'Body of the eight main knobs. Does not turn, so the light on it stays put. Round, transparent outside, its own shadow included.',
  'dial-large-pointer': 'The mark that turns, drawn pointing straight up, same canvas and same centre as the body, all else transparent.',
  'dial-panic-body': 'As above, for the nine PANIC knobs and the medium knobs in the drawer.', 'dial-panic-pointer': 'Its mark.',
  'dial-small-body': 'As above, for the small knobs.', 'dial-small-pointer': 'Its mark.',
  'key-up': 'A flat key, not pressed. Stretched to every button on the panel (30 to 220 wide), so keep the ends plain. No text.', 'key-down': 'The same key chosen or on, lit from behind. Must register exactly with key-up.',
  'attack-up': 'The ATTACK button at rest, frame included. No text: ATTACK and HOLD are printed over it.', 'attack-down': 'The same, pressed. Red light grows over it, inside a border of 17, as the attack rises.',
  'wheel-well': 'Slot of the two wheels.', 'wheel-cap': 'The part of the wheel that moves in it.',
  'key-white': 'One white piano key.', 'key-white-down': 'The same, pressed.', 'key-black': 'One black key.', 'key-black-down': 'The same, pressed.'
};
(async () => {
  const o = await open(), d = await o.pg.evaluate(() => ({ geo: __AN.GEO, pic: Object.fromEntries(Object.entries(__AN.PIC).map(([k, v]) => [k, [v[0], v[1]]])), tabs: __AN.TABS, names: Object.fromEntries(Object.entries(__AN.S.P).map(([k, p]) => [k, p.name])) })); await o.close();
  const L = [], put = (...a) => L.push(...a);
  put('# Angst: parts of the panel', '', 'Written by `node tools/make-parts.js` from `Source/ui/ui.html`; change the table there (`GEO`, `PIC`), not here.', '',
    'The panel measures **1400 x 980 units**. The window keeps that shape from 0.6 to 2 times, so deliver pictures at **3 times** the size below (PNG, transparent where the part is not).', '',
    '## 1. Pictures', '', 'Each part is drawn by the panel unless `Source/ui/decals/<name>.png` exists; then the picture is stretched to the size given. Any number of them may be replaced, in any order. After adding one: run `cmake -S . -B <build folder>` again, then build.', '',
    'Fixed by the panel and not part of any picture: all text, the scale marks round the knobs, the red markers, the signal, the lines between the sections (they bend while ATTACK is held), the name (drawn once, for the panel, the icon and the opening picture: `tools/make-marks.js`), the recesses of the choice lists.', '',
    '| part | w | h | what it is |', '|---|---:|---:|---|');
  for (const n in d.pic) { if (! WHAT[n]) throw new Error('describe ' + n); put(`| \`${n}\` | ${d.pic[n][0]} | ${d.pic[n][1]} | ${WHAT[n]} |`); }
  const inTab = new Set(Object.values(d.tabs).flat()), beside = ['glide', 'octave', 'velocity', 'bend_range', 'mode', 'wheel', 'wheel-pitch', 'wheel-mod', 'keys', 'stage'];
  const t = (title, ids) => { put('', '### ' + title, '', '| part | prints | x | y | w | h |', '|---|---|---:|---:|---:|---:|'); for (const i of ids) put(`| \`${i}\` | ${d.names[i] || ''} | ${d.geo[i].map(v => Math.round(v * 10) / 10).join(' | ')} |`); };
  put('', '## 2. Places', '', 'x and y are the upper left corner. A knob\'s box holds its scale; its body fills 0.81 of it (large), 0.77 (PANIC, medium) or 0.74 (small), centred; name and value stand below it.');
  t('Always in sight', Object.keys(d.geo).filter(i => ! inTab.has(i) && ! beside.includes(i))); t('KEYBOARD', beside);
  for (const [k, n] of [['osc', 'OSCILLATORS'], ['shape', 'SHAPE'], ['motion', 'MOTION'], ['end', 'END'], ...(d.tabs.more ? [['more', 'MORE']] : [])]) t(n, d.tabs[k]);
  fs.writeFileSync(path.join(ROOT, 'docs', 'PANEL-PARTS.md'), L.join('\n') + '\n'); console.log(Object.keys(d.pic).length + ' pictures, ' + Object.keys(d.geo).length + ' places');
})();
