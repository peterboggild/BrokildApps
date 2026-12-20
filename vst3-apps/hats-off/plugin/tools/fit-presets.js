// The FREDEDRUMS cymbals: factory presets written from the fits (test/hofit.cpp), never typed by hand.
//
//   node tools/fit-presets.js              reads test/fits/<key>.txt (a fit's params.txt), writes ho_presets.cpp
//   then: hotest --levels > levels.txt; node tools/level-presets.js levels.txt   (a few times, it converges)
//
// Each preset = the values of the preset the fit started from, with the fit's own on top. KEYS is FIXED: one preset is
// one fitted sound, whatever note plays it. LEVEL is left to level-presets.js (a re-run keeps the levels already there).
const fs = require('fs'), path = require('path');
const P = path.resolve(__dirname, '../engine/ho_presets.cpp'), FITS = path.resolve(__dirname, '../test/fits');
const NL = String.fromCharCode(13, 10);
const LIST = [   // key, name, the base preset's values, words, values set on top of the fit
  ['hatclosed', 'Metal Hat Closed',    'vHat14',    "The band's hi-hat, closed, fitted to recordings."],
  ['hathalf',   'Metal Hat Half-Open', 'vHat14',    "The same hi-hat half open: the plates sizzle."],
  ['hatopen',   'Metal Hat Open',      'vHat14',    "The same hi-hat, open."],
  ['ridebow',   'Metal Ride',          'vJazzRide', "The band's ride on the bow, fitted to recordings."],
  ['ridebell',  'Metal Ride Bell',     'vRideBell', "The same ride on its bell: the ping.", { strike: 0 }],   // fitted with the BELL articulation, which is STRIKE 0
  ['crash1',    'Metal Crash 1',       'vCrash18',  "The first of the band's three crashes, fitted to recordings."],
  ['crash2',    'Metal Crash 2',       'vCrash18',  "The second crash."],
  ['crash3',    'Metal Crash 3',       'vCrash18',  "The third crash, the fullest."],
  ['splash',    'Metal Splash',        'vSplash',   "The band's splash, fitted to recordings."],
  ['china',     'Metal China',         'vChina',    "The band's china, fitted to recordings."],
];
let s = fs.readFileSync(P, 'utf8'); const crlf = s.includes(NL); if (crlf) s = s.split(NL).join('\n');
const ids = [...fs.readFileSync(path.resolve(__dirname, '../engine/ho_params.h'), 'utf8').matchAll(/^\s+\{ "(\w+)",\s*"/gm)].map(m => m[1]);
const valuesOf = v => { const m = s.match(new RegExp('HO_VALUES \\(' + v + ',([\\s\\S]*?)\\)\\n')); if (!m) throw Error('no ' + v);
  return Object.fromEntries([...m[1].matchAll(/\{"(\w+)",(-?[\d.]+)f?\}/g)].map(x => [x[1], +x[2]])); };
const lit = x => { const r = +x.toPrecision(4); return Number.isInteger(r) ? String(r) : r + 'f'; };
const A = '    // ---- FREDEDRUMS: written by tools/fit-presets.js from test/fits (edit there) ----\n', B = '    // ---- FREDEDRUMS end ----\n';
const TA = '        // FREDEDRUMS: written by tools/fit-presets.js\n', TB = '        // FREDEDRUMS end\n';
const cut = (t, a, b) => { const i = t.indexOf(a); return i < 0 ? t : t.slice(0, i) + t.slice(t.indexOf(b, i) + b.length); };
let block = '', rows = '';
for (const [key, name, base, words, over] of LIST) {
  const v = 'v' + name.replace(/[^A-Za-z0-9]/g, ''); let level = -12;
  try { level = valuesOf(v).level; } catch {}
  const fit = {}; for (const l of fs.readFileSync(path.join(FITS, key + '.txt'), 'utf8').split(/\r?\n/)) { const m = l.match(/^(\w+)=(-?[\d.eE+-]+)$/); if (m && ids.includes(m[1])) fit[m[1]] = +m[2]; }
  const all = { ...valuesOf(base), ...fit, ...over, keys: 0, level };
  const items = ['level', ...Object.keys(all).filter(k => k !== 'level')].map(k => '{"' + k + '",' + lit(all[k]) + '}');
  let line = '    HO_VALUES (' + v + ', ', out = '';
  for (const it of items) { if ((line + it).length > 118) { out += line + '\n'; line = '               '; } line += it + ','; }
  block += out + line.replace(/,$/, ')') + '\n';
  rows += '        { ' + ('"' + name + '",').padEnd(24) + '"FREDEDRUMS", "' + words + '", ' + v + ', HO_N (' + v + ') },\n';
}
s = cut(cut(s, A, B), TA, TB);
const at = '    HO_VALUES (vInit, '; if (s.split(at).length !== 2) throw Error('vInit');
s = s.replace(at, () => A + block + B + at);
const end = '    };\n}\n\nint numPresets()'; if (s.split(end).length !== 2) throw Error('table end');
s = s.replace(end, () => TA + rows + TB + end);
fs.writeFileSync(P, crlf ? s.split('\n').join(NL) : s); console.log(LIST.length + ' presets written');
