/*  The manual: docs/manual/manual.html with the lists of controls and sounds put in, and the PDF beside the page.

        node tools/build-manual.js

    The lists come from the engine itself (anpanel's data, ANPANEL_DATA names another file; make it again after a change of the
    engine or the sounds). The filled-in page is written to docs/manual/pages/ (not kept in git), measured there and printed.
    It stops if a parameter or a sound is missing, or if anything runs over a page.                                       */
'use strict';
const fs = require('fs'), path = require('path'), os = require('os'), cp = require('child_process');
const ROOT = path.resolve(__dirname, '..'), read = f => fs.readFileSync(path.join(ROOT, f), 'utf8').replace(/\r\n/g, '\n');
const esc = t => String(t).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
const BUILD = /AN_BUILD_ID "([^"]+)"/.exec(read('CMakeLists.txt'))[1], D = JSON.parse(fs.readFileSync(process.env.ANPANEL_DATA || 'C:/Users/peter/b/_build/Angst/panel-data.json', 'utf8'));
const P = {}, order = D.params.map(p => (P[p.id] = Object.assign({ used: 0 }, p), p.id)), n3 = v => String(+v.toPrecision(3)).replace('-', '\u2212');
const HOST = 2, choices = p => p.kind === 2 ? p.choices.split('|') : [], TOLD = /^(aux.*role|filt_type|drive_kind|mode)$/, HINT = {};
const hz = v => v >= 1000 ? n3(v / 1000) + ' kHz' : n3(v) + ' Hz', s = v => v < 1 ? n3(v * 1000) + ' ms' : n3(v) + ' s';
const range = p => ({ 0: () => '0 to 100 %', 1: () => '\u2212100 to 100 %', 3: () => n3(p.lo) + ' to ' + n3(p.hi), 4: () => hz(p.lo) + ' to ' + hz(p.hi), 5: () => s(p.lo) + ' to ' + s(p.hi), 6: () => n3(p.lo) + ' to ' + n3(p.hi) + ' dB', 7: () => n3(p.lo) + ' to ' + n3(p.hi) + ' st', 8: () => n3(p.lo) + ' to ' + n3(p.hi) + ' cents', 9: () => 'off, on' })[p.kind]();
//  the auxiliaries and the two LFOs are alike but for their number: one entry each
const alike = (t, ids, others) => { ids.forEach(i => others.forEach(o => { const q = P[o(i)], p = P[i], z = x => x.replace(/(auxiliary|oscillator|LFO) \d/gi, '#'); if (! q || z(q.hint) !== z(p.hint) || q.kind !== p.kind) throw new Error('not alike: ' + i); ++q.used; })); return [t, ids, x => x.replace(/^(AUX|LFO) \d /, '')]; };
Object.assign(HINT, { aux1_wave: 'What it plays: a sine, saw, square, pitched noise or a metallic cluster. With ROLE on SYNC only its pitch counts.', aux1_int: 'How many semitones above or below the played note it sits.', aux1_level: 'How much it does in its role: loudness, FM depth, ring depth, or how far the sync tone is swept.' });
for (const i of order) if (/^lfo1_/.test(i)) HINT[i] = P[i].hint.replace(/LFO 1/g, 'the LFO');
//  the nine knobs are told on a page of their own; their ATTACK depths are the red marks there
const nine = order.filter(i => /^pa_/.test(i)); nine.forEach(i => { ++P[i].used; ++P[i.replace('pa_', 'pd_')].used; });

const row = (id, name) => { const p = P[id]; ++p.used; const ch = choices(p); return `<div><b${p.flags & HOST ? ' class="h"' : ''}>${esc(name || p.name)}</b><i>${ch.length ? ch.length + ' choices' : range(p)}</i><span>${esc(HINT[id] || p.hint)}${ch.length && ! TOLD.test(id) ? ' <i>' + esc(ch.join(', ')) + '</i>' : ''}</span></div>`; };
const G = g => order.filter(i => P[i].group === g), list = gs => gs.map(([t, ids, f]) => `<h4>${t}</h4>` + ids.map(i => row(i, f && f(P[i].name))).join('')).join('');
const PAR = [
  list([['MAIN', G('MAIN')], ['CORE', G('CORE')], ['OSCILLATOR A', G('OSC A')], ['OSCILLATOR B', G('OSC B')], ['UNISON', G('UNISON')], alike('AUXILIARY 1, 2 AND 3', G('AUX 1'), [i => i.replace('1', '2'), i => i.replace('1', '3')])]),
  list([['FILTER', G('FILTER')], ['DRIVE', G('DRIVE')], ['HIT', G('HIT')], ['LOUDNESS', G('AMP')], ['FILTER ENVELOPE', G('ENV')]]),
  list([alike('LFO 1 AND 2', G('LFO 1'), [i => i.replace('1', '2')]), ['PLAYING', G('PLAY')], ['END', G('OUT')], ['ATTACK', G('ATTACK')]]) + '<h4>PANIC ATTACK</h4><div style="display:block">The nine knobs, all of them 0 to 100 % and offered to the host, are on page 6. Their red marks are nine more parameters, FLINCH ATTACK to BLACKOUT ATTACK, which are not offered to the host.</div>'
];
const S = D.factory, groups = [...new Set(S.map(x => x.group))]; if (S.length !== 63 || groups.length !== 8) throw new Error(S.length + ' sounds in ' + groups.length + ' groups');
const bank = k => '<div class="bank" style="grid-template-columns:repeat(4,1fr)">' + groups.slice(k * 4, k * 4 + 4).map(g => `<div><h3>${g}</h3>` + S.filter(x => x.group === g).map(x => `<p><b>${esc(x.name)}</b>${esc(x.about)}</p>`).join('') + '</div>').join('') + '</div>';
const FILL = [['<!--bank:0-->', bank(0)], ['<!--bank:1-->', bank(1)], ['<!--panic-->', nine.map(i => `<tr><td>${P[i].name}</td><td>${esc(P[i].hint)}</td></tr>`).join('')]];

/* ---- together */
const off = order.filter(i => P[i].used !== 1); if (off.length) throw new Error('not listed exactly once: ' + off.join(' '));
let h = read('docs/manual/manual.html'); const put = (a, b) => { if (h.split(a).length !== 2) throw new Error('marker ' + a); h = h.replace(a, () => b); };
PAR.forEach((p, i) => put(`<!--par:${i}-->`, `<div class="par">${p}</div>`)); FILL.forEach(([a, b]) => put(a, b));
h = h.replace(/(<span data-build>)[^<]*/g, '$1' + BUILD);
let n = 0; const toc = []; h = h.replace(/<section class="page"([^>]*)>/g, (m, a) => { ++n; const t = /data-toc="([^"]+)"/.exec(a); if (t) toc.push(`<p><b>${n}</b>${t[1]}</p>`); return m; });
put('<!--toc-->', toc.join('')); let q = 1; h = h.replace(/<!--folio-->/g, () => `<div class="folio"><span>Angst</span><span>${++q}</span></div>`); if (q !== n) throw new Error('folios');
const out = path.join(ROOT, 'docs/manual/pages'), page = path.join(out, 'manual.html'); fs.mkdirSync(out, { recursive: true }); fs.writeFileSync(page, h.replace(/\.\.\/\.\.\/\.\.\/img/g, '../../../../img'));

const g = cp.spawnSync(process.execPath, [path.join(__dirname, 'shoot-manual.js'), page, out], { stdio: 'inherit' }); if (g.status) { console.error('the manual does not fit its pages'); process.exit(1); }
const chrome = ['C:/Program Files/Google/Chrome/Application/chrome.exe', 'C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe'].find(f => fs.existsSync(f)), pdf = path.resolve(ROOT, '../Angst-Manual.pdf'), prof = fs.mkdtempSync(path.join(os.tmpdir(), 'angst-pdf-'));
if (fs.existsSync(pdf)) fs.unlinkSync(pdf);
cp.spawnSync(chrome, ['--headless=new', '--disable-gpu', '--no-first-run', '--user-data-dir=' + prof, '--no-pdf-header-footer', '--print-to-pdf=' + pdf, 'file:///' + page.replace(/\\/g, '/')], { stdio: 'ignore' });
const b = fs.readFileSync(pdf, 'latin1'), pp = (b.match(/\/Type\s*\/Page\b/g) || []).length; console.log(`PDF: ${pp} pages, ${(b.length / 1048576).toFixed(1)} MB, build ${BUILD}`); if (pp !== n) { console.error('expected ' + n + ' pages'); process.exit(1); }
