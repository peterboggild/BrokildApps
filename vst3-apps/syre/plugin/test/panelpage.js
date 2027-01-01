/*  The shipped ui.html with a stand-in for the plug-in, for headless Chrome.  All its data comes from the engine
    (sypanel): the table, the sounds and lane sets, and meter frames of the standard riff.                          */
const fs = require('fs'), path = require('path'), os = require('os'), http = require('http');
const ROOT = path.resolve(__dirname, '..');
const DATA = process.env.SYPANEL_DATA || 'C:/Users/peter/b/_build/Syre/panel-data.json';
const pp = require(process.env.PUPPETEER || 'C:/Users/peter/AppData/Local/ink2latex-deps/node_modules/puppeteer-core');
const CHROME = ['C:/Program Files/Google/Chrome/Application/chrome.exe', 'C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe'].find(f => fs.existsSync(f));
const data = JSON.parse(fs.readFileSync(DATA, 'utf8'));

const STUB = d => {
  window.__errors = []; addEventListener('error', e => __errors.push(String(e.message)));
  window.__sent = []; window.__raf = 0; const raf = window.requestAnimationFrame; window.requestAnimationFrame = f => { ++window.__raf; return raf(f); };
  const H = {};
  const fire = (n, v) => (H[n] || []).forEach(f => { try { f(v); } catch (e) { __errors.push(n + ': ' + e.stack); } });
  const NOSTORE = d.params.filter(p => p.flags & 2).map(p => p.id);
  const vals = i => { const v = {}; d.params.forEach(p => v[p.id] = p.def); Object.assign(v, d.factory[i].v); NOSTORE.forEach(id => { if (N && N.v) v[id] = N.v[id]; }); return v; };
  window.__OLD = ['FIRST PRESSING', 'HOLLOW CROWN', 'ETCHED', 'AQUA REGIA', 'UNDERCROFT', 'LEAD ROOF', 'PROCESSION', 'SEVEN AGAINST FIVE', 'COURT ECHO', 'HERALD', 'TARNISH', 'LAST CHARGE'].map(n => d.factory.findIndex(f => f.name === n));   // the first twelve by their old numbers
  let N = null;
  N = window.__N = { fire, v: null, lanes: d.factory[0].lanes, kept: {}, snd: null, user: [{ name: 'CELLAR', file: 'CELLAR.json' }], sets: [{ name: 'MY ROUND', file: 'MY ROUND.json' }], scene: null,
    init () { fire('initialState', { build: '270101.4', prefs: window.__prefs || '', params: d.params.map(p => Object.assign({}, p, { v: N.v[p.id] })), factory: d.factory.map(f => ({ name: f.name, group: f.group, about: f.about })),
        laneSets: d.laneSets.map(f => ({ name: f.name, about: f.about })), laneNames: d.laneNames, lanes: N.lanes, locks: 0, demo: false, decals: window.__decals || [] });
      fire('sound', N.snd); fire('userSounds', N.user); fire('userLaneSets', N.sets); fire('ccmap', { map: {}, learn: '' }); },
    sound (i) { const f = d.factory[i]; N.snd = { kind: 'factory', index: i, name: f.name, group: f.group, about: f.about, file: '', laneSet: '', edited: false, loaded: d.params.map(p => N.v[p.id]) }; fire('sound', N.snd); },
    idle () { fire('meter', { pk: 0, env: 0, amp: 0, cap: 0, cut: 300, pitch: 33, note: -1, acc: false, sl: false, count: 0, px: 0, py: .35, anger: 0, rep: 0, eng: 0, filt: 0, idle: true, demo: -1, steps: [0,0,0,0,0,0,0], grudge: [0,0,0,0,0,0,0,0,0,0,0,0] }); },
    play (name, at) { clearInterval(N.scene); N.scene = null; if (! name) { N.idle(); return; } const s = d.scenes[name]; if (at != null) { fire('meter', s[at]); return; } let i = 0; N.scene = setInterval(() => fire('meter', s[i++ % s.length]), 33); }
  };
  N.v = vals(0); N.snd = { kind: 'factory', index: 0, name: d.factory[0].name, group: d.factory[0].group, about: d.factory[0].about, file: '', laneSet: '', edited: false, loaded: [] };
  window.__JUCE__ = { backend: {
    addEventListener (n, f) { (H[n] = H[n] || []).push(f); },
    emitEvent (n, m) { if (n !== 'sy') __errors.push('wrong channel ' + n); __sent.push(m);
      if (m.k === 'hello') setTimeout(() => N.init(), 5);
      if (m.k === 'morphTo') { const f = m.kind === 'factory' ? d.factory[m.i] : null; fire('morph', { on: m.kind !== 'none', kind: m.kind, index: m.i || 0, file: m.file || '', name: f ? f.name : (m.file || '').replace('.json', ''), group: f ? f.group : 'YOURS', v: m.kind === 'none' ? {} : f ? Object.fromEntries(Object.entries(vals(m.i)).filter(([k]) => ! ['morph', 'volume', 'bend_range', 'attack'].includes(k))) : { cutoff: 900 } }); }
      if (m.k === 'p') N.v[m.id] = m.v;
      if (m.k === 'lanes') N.lanes = m.text;
      if (m.k === 'keep') N.kept[m.to] = { v: Object.assign({}, N.v), lanes: N.lanes, snd: N.snd };
      if (m.k === 'restore') { N.kept[m.to] = { v: Object.assign({}, N.v), lanes: N.lanes, snd: N.snd }; const k = N.kept[m.from]; if (k) { N.v = Object.assign({}, k.v); N.lanes = k.lanes; N.snd = k.snd; fire('hostParam', N.v); fire('lanes', { text: N.lanes, locks: 0 }); fire('sound', N.snd); } }
      if (m.k === 'factory') { N.v = vals(m.i); N.lanes = d.factory[m.i].lanes; fire('hostParam', N.v); fire('lanes', { text: N.lanes, locks: 0 }); N.sound(m.i); }
      if (m.k === 'laneSet') { const s = d.laneSets[m.i]; d.params.forEach(p => { if (/^l._(amt|wild)$|^restart$/.test(p.id)) N.v[p.id] = p.def; }); Object.assign(N.v, s.v); N.lanes = s.lanes; fire('hostParam', N.v); fire('lanes', { text: N.lanes, locks: 0 }); N.snd = Object.assign({}, N.snd, { laneSet: s.name }); fire('sound', N.snd); }
      if (m.k === 'demo') { fire('demo', m.on); N.play(m.on ? 'plain' : null); }
      if (m.k === 'allOff') { fire('demo', false); N.play(null); }
    } } };
};

async function open (opt = {}) {
  if (opt.patch) { const all = fs.readFileSync(path.join(ROOT, 'Source/ui/ui.html'), 'utf8'); for (const [a] of opt.patch) if (! all.includes(a)) throw new Error('nothing to break: ' + a); }
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'syre-ui-'));
  const srv = http.createServer((q, r) => {
    const u = q.url.split('?')[0], f = u === '/' ? path.join(ROOT, 'Source/ui/ui.html') : u === '/lang.js' ? path.resolve(ROOT, '../../shared/panel-lang.js') : u === '/da.js' ? path.join(ROOT, 'Source/ui/da.js') : u === '/bwfx-rack.js' ? path.resolve(ROOT, '../../../BrokildWorldFX/ui/bwfx-rack.js')
      : u.startsWith('/decals/') && opt.decals ? path.join(opt.decals, path.basename(u)) : null;
    if (! f || ! fs.existsSync(f)) { r.writeHead(404); r.end(); return; }
    r.writeHead(200, { 'content-type': u === '/' ? 'text/html' : u.endsWith('.js') ? 'application/javascript' : 'image/png' }); let body = fs.readFileSync(f);
    if (u === '/' && opt.patch) { let s = body.toString('utf8'); for (const [a, b] of opt.patch) s = s.replace(a, () => b); body = s; }
    r.end(body); });
  await new Promise(r => srv.listen(0, '127.0.0.1', r));
  const br = await pp.launch({ executablePath: CHROME, headless: 'new', userDataDir: dir, args: ['--mute-audio', '--no-first-run', '--enable-gpu', '--use-angle=d3d11', '--ignore-gpu-blocklist'] });
  const pg = await br.newPage();
  const failed = []; pg.on('requestfailed', q => failed.push(q.url())); pg.on('response', r => { if (r.status() >= 400 && ! /favicon/.test(r.url())) failed.push(r.status() + ' ' + r.url()); });
  await pg.setViewport({ width: opt.width || 1400, height: opt.height || 900, deviceScaleFactor: opt.dpr || 1 });
  if (opt.prefs !== undefined) await pg.evaluateOnNewDocument(p => { window.__prefs = p; }, typeof opt.prefs === 'string' ? opt.prefs : JSON.stringify(opt.prefs));
  if (opt.decalNames) await pg.evaluateOnNewDocument(n => { window.__decals = n; }, opt.decalNames);
  await pg.evaluateOnNewDocument(STUB, opt.data || data);
  await pg.goto('http://127.0.0.1:' + srv.address().port + '/');
  await pg.waitForFunction('window.__SY && __SY.S.built && __SY.S.sound.name', { timeout: 15000 }).catch(() => {});
  await new Promise(r => setTimeout(r, 250));
  return { pg, br, failed, port: srv.address().port, close: async () => { await br.close(); srv.close(); try { fs.rmSync(dir, { recursive: true, force: true, maxRetries: 5 }); } catch (e) {} } };
}
module.exports = { open, data, ROOT, wait: ms => new Promise(r => setTimeout(r, ms)) };
