/*  The manual: docs/manual/manual.html with the lists of controls and sounds put in, and the PDF beside the page.

        node tools/build-manual.js

    The lists come from Source/Params.h, Source/Sounds.cpp and Source/ui/skins.js, so they are those of the build. The filled-in
    page is written to docs/manual/pages/ (not kept in git), measured there and printed. It stops if a parameter or a sound
    is missing, or if anything runs over a page.                                                                        */
'use strict';
const fs = require('fs'), path = require('path'), os = require('os'), cp = require('child_process');
const ROOT = path.resolve(__dirname, '..'), read = f => fs.readFileSync(path.join(ROOT, f), 'utf8').replace(/\r\n/g, '\n');
const esc = t => String(t).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
const BUILD = /PD_BUILD_ID "([^"]+)"/.exec(read('CMakeLists.txt'))[1], src = read('Source/Params.h');

/* ---- controls */
const P = {}, order = [];
for (const m of src.matchAll(/^X\((\w+),\s*(\d),\s*"([^"]*)",\s*"([^"]*)",\s*(\w+),\s*([-\d.f]+),\s*([-\d.f]+),\s*([-\d.f]+),\s*"([^"]*)",\s*(PD_SHAPES|"[^"]*"),\s*"([^"]*)"\)/gm)) { P[m[1]] = { host: m[2] === '1', name: m[3], group: m[4], kind: m[5], lo: parseFloat(m[6]), hi: parseFloat(m[7]), unit: m[9], choices: m[10] === 'PD_SHAPES' ? '' : m[10].slice(1, -1), shape: m[10] === 'PD_SHAPES', hint: m[11] }; order.push(m[1]); }
if (order.length !== (src.match(/^X\(\w+,\s*\d,/gm) || []).length) throw new Error('some parameters were not understood');
const num = v => String(+v.toPrecision(3)).replace('-', '\u2212');
const val = (v, u) => u === 's' ? (v < 1 ? num(v * 1000) + ' ms' : num(v) + ' s') : u === 'Hz' ? (v >= 1000 ? num(v / 1000) + ' kHz' : num(v) + ' Hz') : u === 'x' ? 'x' + num(v) : u === 'c' ? num(v) + ' cents' : num(v) + (u === '/s' ? '/s' : u ? ' ' + u : '');
const range = p => p.name === 'VOLUME' ? 'off to ' + val(p.hi, p.unit) : p.shape ? 'the eight shapes' : p.choices ? p.choices.split('|').length + ' choices' : p.unit && ! 's Hz x'.split(' ').includes(p.unit) ? num(p.lo) + ' to ' + val(p.hi, p.unit) : val(p.lo, p.unit) + ' to ' + val(p.hi, p.unit);
const nice = t => t.replace(/\bOUT AND BACK\b/g, 'OUT AND BACK');
const row = id => { const p = P[id]; p.used = (p.used || 0) + 1; return `<div><b${p.host ? ' class="h"' : ''}>${esc(p.name)}</b><i>${range(p)}</i><span>${esc(nice(p.hint))}${p.choices && ! /^(FAMILY|OFF\|BEAT|ONE SHOT|SINE)/.test(p.choices) && id !== 'root' ? ' <i>' + esc(p.choices.split('|').join(', ')) + '</i>' : ''}</span></div>`; };
const G = g => order.filter(i => P[i].group === g), list = (...gs) => gs.map(([t, ids]) => `<h4>${t}</h4>` + ids.map(row).join('')).join('');
const front = ['zip', 'travel', 'strange', 'density', 'throwall', 'kinship', 'volume'], keysTab = ['voices', 'vary', 'vlev', 'vcol', 'tune', 'stretch', 'staya', 'stayb'];
const PAR = {
  play: list(['PLAY: IN FRONT', [...front, 'len', 'lensync', 'land', 'hold']], ['PLAY: THE CURVES', G('PATH')], ['KEYS: WHAT A KEY MEANS', G('KEYS')], ['KEYS: EVENTS AND VELOCITY', keysTab], ['KEYS: LEVEL ALONG THE WAY', G('LEVEL')]),
  engine1: list(['SOURCES', G('SOURCE')], ['BETWEEN', G('BETWEEN')], ['INNER LIFE', G('LIFE')]),
  engine2: list(['GRAIN', G('GRAIN')], ['BODY', G('BODY')], ['FILTER AND HEAT', G('FILTER')], ['RIPPLE', G('RIPPLE')], ['WHAT COLOUR MOVES', G('COLOUR')]),
  space: list(['PLACE', G('PLACE')], ['THROW', G('THROW')], ['ECHO', G('ECHO')], ['SPACE', G('SPACE')], ['MAKE ROOM', G('ROOM')], ['OUT', ['trim']])
};
const off = order.filter(i => P[i].used !== 1); if (off.length) throw new Error('not listed exactly once: ' + off.join(' '));

/* ---- sounds */
const S = [...read('Source/Sounds.cpp').matchAll(/^\{ "([^"]+)", "([A-Z]+)", "([^"]+)"/gm)].map(m => ({ name: m[1], group: m[2], about: m[3] })), groups = [...new Set(S.map(s => s.group))];
if (S.length !== 100 || groups.length !== 10) throw new Error(S.length + ' sounds in ' + groups.length + ' groups');
const DIM = {}; for (const m of read('Source/ui/skins.js').matchAll(/([A-Z]+): \["([A-Z]+)", "(\w+)"\]/g)) DIM[m[1]] = [m[2], m[3]];
const bank = k => '<div class="bank">' + groups.slice(k * 5, k * 5 + 5).map(g => `<div><h3>${DIM[g][0]}</h3><p>${DIM[g][1]}</p>` + S.filter(s => s.group === g).map(s => `<p><b>${esc(s.name)}</b>${esc(s.about)}</p>`).join('') + '</div>').join('') + '</div>';
const WORD = { SHORT: 'Single events of under half a second.', FALLING: 'Events that sink, from under a second to two bars long.', RISING: 'Events that rise, most of them up to a bar line.', TURNING: 'Events that leave, turn and come back changed.', DENSE: 'Crowded sounds with much drive.', SPARSE: 'Separate moments with gaps between them.', LANDING: 'Events timed to end on a bar line.', SUSPENDED: 'Long sounds that stay for as long as the key is held.', SLOW: 'Slowly changing textures of about five to ten seconds.', PULSED: 'Sounds cut into pulses, with a length tied to the song tempo.' };
const dims = groups.map(g => `<div><img src="../../../img/dim-${g.toLowerCase()}.jpg" alt="" /><p style="margin:0"><b style="color:var(--lamp)">${DIM[g][0]}</b><br><b>${DIM[g][1]}</b><br>${WORD[g]}</p></div>`).join('\n');

/* ---- together */
let h = read('docs/manual/manual.html'); const put = (a, b) => { if (h.split(a).length !== 2) throw new Error('marker ' + a); h = h.replace(a, () => b); };
for (const k in PAR) put(`<!--par:${k}-->`, `<div class="par">${PAR[k]}</div>`);
put('<!--bank:0-->', bank(0)); put('<!--bank:1-->', bank(1)); put('<!--dims-->', dims);
h = h.replace(/(<span data-build>)[^<]*/g, '$1' + BUILD);
let n = 0; const toc = []; h = h.replace(/<section class="page"([^>]*)>/g, (m, a) => { ++n; const t = /data-toc="([^"]+)"/.exec(a); if (t) toc.push(`<p><b>${n}</b>${t[1]}</p>`); return m; });
put('<!--toc-->', toc.join('')); let q = 1; h = h.replace(/<!--folio-->/g, () => `<div class="folio"><span>Pocket Dimension</span><span>${++q}</span></div>`); if (q !== n) throw new Error('folios');
const out = path.join(ROOT, 'docs/manual/pages'), page = path.join(out, 'manual.html'); fs.mkdirSync(out, { recursive: true }); fs.writeFileSync(page, h.replace(/\.\.\/\.\.\/\.\.\/img/g, '../../../../img'));

const g = cp.spawnSync(process.execPath, [path.join(__dirname, 'shoot-manual.js'), page, out], { stdio: 'inherit' }); if (g.status) { console.error('the manual does not fit its pages'); process.exit(1); }
const chrome = ['C:/Program Files/Google/Chrome/Application/chrome.exe', 'C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe'].find(f => fs.existsSync(f)), pdf = path.resolve(ROOT, '../Pocket-Dimension-Manual.pdf'), prof = fs.mkdtempSync(path.join(os.tmpdir(), 'pocket-pdf-'));
if (fs.existsSync(pdf)) fs.unlinkSync(pdf);
cp.spawnSync(chrome, ['--headless=new', '--disable-gpu', '--no-first-run', '--user-data-dir=' + prof, '--no-pdf-header-footer', '--print-to-pdf=' + pdf, 'file:///' + page.replace(/\\/g, '/')], { stdio: 'ignore' });
const b = fs.readFileSync(pdf, 'latin1'), pp = (b.match(/\/Type\s*\/Page\b/g) || []).length; console.log(`PDF: ${pp} pages, ${(b.length / 1048576).toFixed(1)} MB, build ${BUILD}`); if (pp !== n) { console.error('expected ' + n + ' pages'); process.exit(1); }
