// ORGAN DONOR - the factory racks name only what exists: every module, SPECTRA character and parameter id in a patch's
// rack is checked against the rack's own descriptors (BrokildWorldFX/ui/bwfx-rack.js), and every value against its
// range. The rack ignores an id it does not know without a word, which is why this check exists.
// usage: node rackcheck.js
const fs = require('fs'), path = require('path');
const root = path.resolve(__dirname, '..');
const js = fs.readFileSync(path.resolve(root, '../../../BrokildWorldFX/ui/bwfx-rack.js'), 'utf8');
const grab = key => { const i = js.indexOf(key), a = js.indexOf('[', i); let d = 0, j = a;
  for (; j < js.length; j++) { if (js[j] === '[') d++; else if (js[j] === ']' && !--d) break; } return Function('return ' + js.slice(a, j + 1))(); };
const MOD = Object.fromEntries(grab('DEFAULT_DESC').map(m => [m.id, m])), CH = Object.fromEntries(grab('DEFAULT_CDESC').map(m => [m.id, m]));
//  Organ Donor does not read the SPECTRA modulation bus: only the characters with their own audio do anything in it
const AUDIO_CH = new Set(Object.values(CH).filter(c => c.audio).map(c => c.id));
const src = fs.readFileSync(path.join(root, 'Source/Presets.cpp'), 'utf8');
const rows = [...src.matchAll(/\{\s*"([^"]+)",\s*"([^"]+)",(?:\s|\/\/[^\n]*)*((?:"[^"]*"\s*)+),\s*((?:"[^"]*"\s*)+)\}/g)];
let checks = 0, fails = 0; const fail = m => { ++fails; console.log('  FAIL  ' + m); };
for (const r of rows) {
  const name = r[1], rack = [...r[4].matchAll(/"([^"]*)"/g)].map(m => m[1]).join('').replace(/'/g, '"');
  ++checks; let v; try { v = JSON.parse(rack); } catch (e) { fail(name + ': the rack is not valid JSON - ' + e.message); continue; }
  const on = Object.keys(v.modules || {}).length + Object.keys(v.spectra || {}).length;
  if (!on) fail(name + ': a rack with nothing in it');
  for (const id of v.order || []) if (!MOD[id]) fail(name + ': order names "' + id + '", no such module');
  for (const [kind, tab] of [['modules', MOD], ['spectra', CH]])
    for (const [id, m] of Object.entries(v[kind] || {})) {
      const d = tab[id]; if (!d) { fail(name + ': no ' + kind + ' "' + id + '"'); continue; }
      if (kind === 'spectra' && !AUDIO_CH.has(id)) fail(name + ': SPECTRA "' + id + '" only moves the modulation bus, which Organ Donor does not read');
      if (m.on !== 1) fail(name + ': ' + id + ' is not switched on');
      for (const [p, x] of Object.entries(m.p || {})) {
        const pd = d.params.find(q => q.id === p); ++checks;
        if (!pd) fail(name + ': ' + id + ' has no parameter "' + p + '"');
        else if (x < pd.lo || x > pd.hi) fail(name + ': ' + id + '.' + p + ' = ' + x + ' outside ' + pd.lo + '..' + pd.hi);
      }
      if (m.x !== undefined && !/^[0-8]{16}$/.test(m.x)) fail(name + ': ' + id + ' pattern "' + m.x + '" is not 16 steps of 0-8');
    }
  console.log('  ' + name.padEnd(22) + (v.order ? v.order.join(' > ') + ' ' : '') + '[' + Object.keys(v.modules || {}).concat(Object.keys(v.spectra || {})).join(', ') + ']');
}
if (rows.length < 24) fail('found ' + rows.length + ' racks, expected at least 24');
console.log('\n' + rows.length + ' racks, ' + checks + ' checks, ' + fails + ' failed' + (fails ? '' : ' - ALL CLEAR'));
process.exit(fails ? 1 : 0);
