/*  The manual: docs/manual/manual.html with the lists of controls and sounds put in, and the PDF beside the page.

        node tools/build-manual.js

    The lists come from the engine itself (sypanel's data, SYPANEL_DATA names another file; make it again after a change of the
    engine or the sounds). The filled-in page is written to docs/manual/pages/ (not kept in git), measured there and printed.
    It stops if a parameter or a sound is missing, or if anything runs over a page.                                       */
'use strict';
const fs = require('fs'), path = require('path'), os = require('os'), cp = require('child_process');
const ROOT = path.resolve(__dirname, '..'), read = f => fs.readFileSync(path.join(ROOT, f), 'utf8').replace(/\r\n/g, '\n');
const esc = t => String(t).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
const BUILD = /SY_BUILD_ID "([^"]+)"/.exec(read('CMakeLists.txt'))[1], D = JSON.parse(fs.readFileSync(process.env.SYPANEL_DATA || 'C:/Users/peter/b/_build/Syre/panel-data.json', 'utf8'));
const P = {}, order = D.params.map(p => (P[p.id] = Object.assign({ used: 0 }, p), p.id)), n3 = v => String(+v.toPrecision(3)).replace('-', '\u2212');
const HOST = 1, choices = p => p.kind === 5 ? p.choices.split('|') : [], TOLD = /^(phones|replygap|legato|plain)$/;
//  two hints of the panel speak of "the original"; here in other words
const HINT = { beyond: 'Takes the resonance further than RESONANCE goes, until the filter sings by itself.', accdecay: 'How long the sweep of an accented note takes; 200 ms is the short one.' };
const range = p => p.kind === 0 ? '0 to 100 %' : n3(p.lo) + ' to ' + n3(p.hi) + ({ 2: ' ms', 3: ' st', 4: ' dB', 7: ' st' }[p.kind] || '');

const row = (id, name) => { const p = P[id]; ++p.used; const ch = choices(p); return `<div><b${p.flags & HOST ? ' class="h"' : ''}>${esc(name || p.name)}</b><i>${ch.length ? ch.length + ' choices' : range(p)}</i><span>${esc(HINT[id] || p.hint)}${ch.length && ! TOLD.test(id) ? ' <i>' + esc(ch.join(', ')) + '</i>' : ''}</span></div>`; };
const G = g => order.filter(i => P[i].group === g), list = gs => gs.map(([t, ids, f]) => `<h4>${t}</h4>` + ids.map(i => row(i, f && f(P[i].name))).join('')).join('');
const lane = order.filter(i => /^l._(amt|wild)$/.test(i)), PAR = [
  list([['THE PLAIN INSTRUMENT', G('PLAIN')], ['MORE', G('MORE')], ['PLAYING', G('PLAY')], ['DIRT AND FILTER', G('DIRT')], ['PLACE', G('PLACE')]]),
  list([['NOTE LANES: AMOUNT, AND RESTART', [...lane.filter(i => /amt/.test(i)), 'restart']], ['THE FIVE EXTRAS', G('EXTRAS')]]).replace('<h4>THE FIVE EXTRAS', '<h4>NOTE LANES: WILD</h4>' + (lane.filter(i => /wild/.test(i)).forEach(i => ++P[i].used), '<div><b class="h">... WILD</b><i>0 to 100 %</i><span>One for each lane, ACCENT WILD to DISTANCE WILD: from the lane as drawn at 0 % to fully chaotic at 100 %. The chaos is fixed by the lane\u2019s seed, so it repeats.</span></div>') + '<h4>THE FIVE EXTRAS')
];
const S = D.factory, groups = [...new Set(S.map(x => x.group))]; if (S.length !== 62 || groups.length !== 6 || D.laneSets.length !== 8) throw new Error(S.length + ' sounds in ' + groups.length + ' groups, ' + D.laneSets.length + ' lane sets');
const bank = k => '<div class="bank" style="grid-template-columns:repeat(3,1fr)">' + groups.slice(k * 3, k * 3 + 3).map(g => `<div><h3>${g}</h3>` + S.filter(x => x.group === g).map(x => `<p><b>${esc(x.name)}</b>${esc(x.about)}</p>`).join('') + '</div>').join('') + '</div>';
const ui = read('Source/ui/ui.html'), M = new Function('return ' + /const MARKERS = (\[\[[\s\S]*?\]\]);/.exec(ui)[1])(), N = ['C-2', 'C#-2', 'D-2', 'D#-2', 'E-2', 'F-2', 'F#-2', 'G-2']; if (M.length !== 8) throw new Error('marker keys');
const FILL = [['<!--bank:0-->', bank(0)], ['<!--bank:1-->', bank(1)], ['<!--sets-->', D.laneSets.map(x => `<tr><td>${esc(x.name)}</td><td>${esc(x.about)}</td></tr>`).join('')], ['<!--markers-->', M.map(([a, t], i) => `<tr><td>${N[i]} &nbsp;${a}</td><td>${esc(t)}</td></tr>`).join('')]];

/* ---- together */
const off = order.filter(i => P[i].used !== 1); if (off.length) throw new Error('not listed exactly once: ' + off.join(' '));
let h = read('docs/manual/manual.html'); const put = (a, b) => { if (h.split(a).length !== 2) throw new Error('marker ' + a); h = h.replace(a, () => b); };
PAR.forEach((p, i) => put(`<!--par:${i}-->`, `<div class="par">${p}</div>`)); FILL.forEach(([a, b]) => put(a, b));
h = h.replace(/(<span data-build>)[^<]*/g, '$1' + BUILD);
let n = 0; const toc = []; h = h.replace(/<section class="page"([^>]*)>/g, (m, a) => { ++n; const t = /data-toc="([^"]+)"/.exec(a); if (t) toc.push(`<p><b>${n}</b>${t[1]}</p>`); return m; });
put('<!--toc-->', toc.join('')); let q = 1; h = h.replace(/<!--folio-->/g, () => `<div class="folio"><span>Syre</span><span>${++q}</span></div>`); if (q !== n) throw new Error('folios');
const out = path.join(ROOT, 'docs/manual/pages'), page = path.join(out, 'manual.html'); fs.mkdirSync(out, { recursive: true }); fs.writeFileSync(page, h.replace(/\.\.\/\.\.\/\.\.\/img/g, '../../../../img'));

const g = cp.spawnSync(process.execPath, [path.join(__dirname, 'shoot-manual.js'), page, out], { stdio: 'inherit' }); if (g.status) { console.error('the manual does not fit its pages'); process.exit(1); }
const chrome = ['C:/Program Files/Google/Chrome/Application/chrome.exe', 'C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe'].find(f => fs.existsSync(f)), pdf = path.resolve(ROOT, '../Syre-Manual.pdf'), prof = fs.mkdtempSync(path.join(os.tmpdir(), 'syre-pdf-'));
if (fs.existsSync(pdf)) fs.unlinkSync(pdf);
cp.spawnSync(chrome, ['--headless=new', '--disable-gpu', '--no-first-run', '--user-data-dir=' + prof, '--no-pdf-header-footer', '--print-to-pdf=' + pdf, 'file:///' + page.replace(/\\/g, '/')], { stdio: 'ignore' });
const b = fs.readFileSync(pdf, 'latin1'), pp = (b.match(/\/Type\s*\/Page\b/g) || []).length; console.log(`PDF: ${pp} pages, ${(b.length / 1048576).toFixed(1)} MB, build ${BUILD}`); if (pp !== n) { console.error('expected ' + n + ' pages'); process.exit(1); }
