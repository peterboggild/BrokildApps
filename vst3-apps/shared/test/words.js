/*  The Danish words of all panels beside each other:   node shared/test/words.js            short texts that differ between panels
                                                        node shared/test/words.js all        every short text, with who uses it
                                                        node shared/test/words.js new <file> which words of a list (one a line, or a
                                                                                             panel's data as JSON) have no Danish yet   */
const fs = require('fs'), path = require('path'), V = path.resolve(__dirname, '../..'), W = {};
for (const p of fs.readdirSync(V)) { const f = path.join(V, p, 'plugin/Source/ui/da.js'); if (! fs.existsSync(f)) continue;
  const window = {}; new Function('window', 'PanelLang', fs.readFileSync(f, 'utf8'))(window, { tr: x => x, on: true }); const w = window.PANEL_DA.words; for (const k in w) if (k.length <= 28) ((W[k] = W[k] || {})[w[k]] = W[k][w[k]] || []).push(p); }
const line = k => k + '\t' + Object.entries(W[k]).map(([d, p]) => d + ' (' + p.join(', ') + ')').join('  |  '), keys = Object.keys(W).sort((a, b) => a.localeCompare(b)), how = process.argv[2];
if (how === 'all') keys.forEach(k => console.log(line(k)));
else if (how === 'new') { const t = fs.readFileSync(process.argv[3], 'utf8'); let l; try { const d = JSON.parse(t); l = []; for (const p of d.params) { l.push(p.name); if (p.choices) l.push(...p.choices.split('|')); } } catch (e) { l = t.split(/\r?\n/); } console.log([...new Set(l.map(x => x.trim()).filter(x => x && ! W[x] && /[A-Za-z]{2}/.test(x)))].join('\n')); }
else keys.filter(k => Object.keys(W[k]).length > 1).forEach(k => console.log(line(k)));
