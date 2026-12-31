/*  Writes docs/PANEL-PARTS.md from the panel itself, so the table cannot disagree with it:  node tools/make-parts.js  */
const { open, ROOT } = require('../test/panelpage.js'), fs = require('fs'), path = require('path');
const WHAT = {
  'ground': 'The whole panel behind everything: dark cloth, the collar with its seam along the top, and the pocket sewn on with two rows. No text. The mouth of the pocket, its tape and its teeth are drawn over it, because they move with the zip.',
  'snap-large-body': 'Body of the six large knobs. Does not turn, so the light on it stays put. Round, transparent outside, its own shadow included.', 'snap-large-pointer': 'The mark that turns, drawn pointing straight up, same canvas and same centre as the body, all else transparent.',
  'snap-mid-body': 'As above, for the medium knobs.', 'snap-mid-pointer': 'Its mark.', 'snap-small-body': 'As above, for the small knobs.', 'snap-small-pointer': 'Its mark.',
  'patch': 'A small patch of cloth, not chosen. Stretched to every button and list window (30 to 190 wide), so keep the ends plain. No text.', 'patch-on': 'The same patch chosen. Must register exactly with patch; dark text is printed on it.',
  'zip-slider': 'The slider of the zip with its pull. The line of the zip runs through it 21 below its top, in the middle.', 'zip-stop': 'The stop at each end of the zip.', 'wheel-well': 'Slot of the two wheels.', 'wheel-cap': 'The part of the wheel that moves in it.'
};
(async () => {
  const o = await open(), d = await o.pg.evaluate(() => ({ geo: __PD.GEO, pic: Object.fromEntries(Object.entries(__PD.PIC).map(([k, v]) => [k, [v[0], v[1]]])), tabs: __PD.TABS, names: Object.fromEntries(Object.entries(__PD.S.P).map(([k, p]) => [k, p.name])), colours: Object.keys(__PD.SKINS.violet).length })); await o.close();
  const L = [], put = (...a) => L.push(...a);
  put('# Pocket Dimension: parts of the panel', '', 'Written by `node tools/make-parts.js` from `Source/ui/ui.html`; change the tables there (`GEO`, `PIC`), not here.', '',
    'The panel measures **1400 x 960 units**. The window keeps that shape from 0.6 to 2 times, so deliver pictures at **3 times** the size below (PNG, transparent where the part is not).', '',
    `All ${d.colours} colours are in \`Source/ui/skins.js\`, with the numbers of the materials (weave, stitch, tooth). A second skin is a second table with the same names.`, '',
    '## 1. Pictures', '', 'Each part is drawn by the panel unless `Source/ui/decals/<name>.png` exists; then the picture is stretched to the size given. Any number of them may be replaced, in any order. After adding one: run `cmake -S . -B <build folder>` again, then build.', '',
    'Drawn by the panel and not part of any picture: all text, the stitches round the knobs (they are the scale), the mouth of the pocket with its tape, teeth and depth, what sounds in it, the graph of the ways, the keys and their pins, the name (`tools/make-marks.js` makes it, the icon and the opening picture from the same drawing).', '',
    '| part | w | h | what it is |', '|---|---:|---:|---|');
  for (const n in d.pic) { if (! WHAT[n]) throw new Error('describe ' + n); put(`| \`${n}\` | ${d.pic[n][0]} | ${d.pic[n][1]} | ${WHAT[n]} |`); }
  const inTab = new Set(Object.values(d.tabs).flat()), t = (title, ids) => { put('', '### ' + title, '', '| part | prints | x | y | w | h |', '|---|---|---:|---:|---:|---:|'); for (const i of ids) put(`| \`${i}\` | ${d.names[i] || ''} | ${d.geo[i].map(v => Math.round(v * 10) / 10).join(' | ')} |`); }, rest = Object.keys(d.geo).filter(i => ! inTab.has(i)), play = ['ways', 'graph', 'shapes', 'way-amt', 'way-bend', 'loose', 'len', 'travel', 'strange', 'density', 'throwall', 'kinship', 'land', 'hold', 'lensync'];
  put('', '## 2. Places', '', 'x and y are the upper left corner. A knob\'s box holds its stitches; its body fills 0.68 of it (large), 0.70 (medium) or 0.69 (small), shadow included, centred; name and value stand below it. The zip travels from x = 640 (shut) to 1318 (open) along the upper edge of the pocket.');
  t('Always in sight', rest.filter(i => ! play.includes(i))); t('PLAY', play); for (const [k, n] of [['engine', 'ENGINE'], ['space', 'ECHO & SPACE'], ['keys', 'KEYS'], ...(d.tabs.more ? [['more', 'MORE']] : [])]) t(n, d.tabs[k]);
  fs.writeFileSync(path.join(ROOT, 'docs', 'PANEL-PARTS.md'), L.join('\n') + '\n'); console.log(Object.keys(d.pic).length + ' pictures, ' + Object.keys(d.geo).length + ' places');
})();
