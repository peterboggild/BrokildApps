/*  The shipped ui.html with a stand-in for the plug-in, for headless Chrome.  All its data comes from the engine
    (anpanel): the table, the sounds, and meter frames of real notes.                                             */
const fs = require('fs'), path = require('path'), os = require('os'), http = require('http');
const ROOT = path.resolve(__dirname, '..');
const DATA = process.env.ANPANEL_DATA || 'C:/Users/peter/b/_build/Angst/panel-data.json';
const pp = require(process.env.PUPPETEER || 'C:/Users/peter/AppData/Local/ink2latex-deps/node_modules/puppeteer-core');
const CHROME = ['C:/Program Files/Google/Chrome/Application/chrome.exe', 'C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe'].find(f => fs.existsSync(f));
const data = JSON.parse(fs.readFileSync(DATA, 'utf8'));

//  what a factory sound sets, as the processor would send it
const values = i => { const v = {}; data.params.forEach(p => v[p.id] = p.def); Object.assign(v, data.factory[i].v); v.trim = data.factory[i].trim; return v; };

const STUB = d => {
  window.__errors = []; addEventListener('error', e => __errors.push(String(e.message)));
  window.__sent = [];
  const H = {};
  const fire = (n, v) => (H[n] || []).forEach(f => { try { f(v); } catch (e) { __errors.push(n + ': ' + e.stack); } });
  const vals = i => { const v = {}; d.params.forEach(p => v[p.id] = p.def); Object.assign(v, d.factory[i].v); v.trim = d.factory[i].trim; return v; };
  const N = window.__N = { fire, v: vals(0), user: [{ name: 'BASEMENT', file: 'BASEMENT.json' }, { name: 'THIRD FLOOR', file: 'THIRD FLOOR.json' }], scene: null, silent: false,
    init (decals) { fire('initialState', { build: '270101.6', prefs: window.__prefs || '', stages: d.stages, params: d.params.map(p => Object.assign({}, p, { v: N.v[p.id] })), factory: d.factory.map(f => ({ name: f.name, group: f.group, about: f.about })), decals: decals || [] });
      N.sound(0); fire('userSounds', N.user); fire('still', d.still[0]); fire('ccmap', { map: {}, learn: '' }); },
    sound (i) { const f = d.factory[i]; fire('sound', { kind: 'factory', index: i, name: f.name, group: f.group, about: f.about, file: '', edited: false, loaded: d.params.map(p => N.v[p.id]) }); },
    idle () { fire('meter', { pk: 0, core: 0, up: 0, drv: 0, env: 0, fe: 0, cut: 900, glue: 0, clip: 0, att: 0, note: -1, bend: 0, wheel: 0, panic: [0,0,0,0,0,0,0,0,0], live: [0,0,0,0,0,0,0,0,0] }); },
    play (name) { let i = 0; clearInterval(N.scene); if (! name) { N.idle(); return; } const s = d.scenes[name]; N.scene = setInterval(() => fire('meter', s[i++ % s.length]), 33); }
  };
  window.__JUCE__ = { backend: {
    addEventListener (n, f) { (H[n] = H[n] || []).push(f); },
    emitEvent (n, m) { if (n !== 'an') __errors.push('wrong channel ' + n); __sent.push(m);
      if (m.k === 'hello') setTimeout(() => N.init(window.__decals), 5);
      if (m.k === 'morphTo') { const f = m.kind === 'factory' ? d.factory[m.i] : null; fire('morph', { on: m.kind !== 'none', kind: m.kind, index: m.i || 0, file: m.file || '', name: f ? f.name : (m.file || '').replace('.json', ''), group: f ? f.group : 'YOURS', v: m.kind === 'none' ? {} : f ? Object.fromEntries(Object.entries(vals(m.i)).filter(([k]) => ! ['morph', 'volume', 'bend_range', 'attack'].includes(k))) : { cutoff: 900 } }); }
      if (m.k === 'p') N.v[m.id] = m.v;
      if (m.k === 'factory') { N.v = Object.assign({}, vals(m.i), { volume: N.v.volume, bend_range: N.v.bend_range }); fire('hostParam', N.v); N.sound(m.i); }
    } } };
};

async function open (opt = {}) {
  if (opt.patch) { const all = ['ui.html', 'skins.js'].map(f => fs.readFileSync(path.join(ROOT, 'Source/ui', f), 'utf8')).join(''); for (const [a] of opt.patch) if (! all.includes(a)) throw new Error('nothing to break: ' + a); }
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'angst-ui-'));
  const srv = http.createServer((q, r) => {
    const u = q.url.split('?')[0], f = u === '/' ? path.join(ROOT, 'Source/ui/ui.html') : u === '/skins.js' ? path.join(ROOT, 'Source/ui/skins.js') : u === '/mutate.js' ? path.resolve(ROOT, '../../shared/mutate.js') : u === '/lang.js' ? path.resolve(ROOT, '../../shared/panel-lang.js') : u === '/da.js' ? path.join(ROOT, 'Source/ui/da.js') : u === '/bwfx-rack.js' ? path.resolve(ROOT, '../../../BrokildWorldFX/ui/bwfx-rack.js')
      : u.startsWith('/decals/') && opt.decals ? path.join(opt.decals, path.basename(u)) : null;
    if (! f || ! fs.existsSync(f)) { r.writeHead(404); r.end(); return; }
    r.writeHead(200, { 'content-type': u === '/' ? 'text/html' : u.endsWith('.js') ? 'application/javascript' : 'image/png' }); let body = fs.readFileSync(f);
    if ((u === '/' || u === '/skins.js') && opt.patch) { let s = body.toString('utf8'); for (const [a, b] of opt.patch) s = s.replace(a, () => b); body = s; }
    r.end(body); });
  await new Promise(r => srv.listen(0, '127.0.0.1', r));
  const br = await pp.launch({ executablePath: CHROME, headless: 'new', userDataDir: dir, args: ['--mute-audio', '--no-first-run', '--enable-gpu', '--use-angle=d3d11', '--ignore-gpu-blocklist'] });
  const pg = await br.newPage();
  const failed = []; pg.on('requestfailed', q => failed.push(q.url())); pg.on('response', r => { if (r.status() >= 400 && ! /favicon/.test(r.url())) failed.push(r.status() + ' ' + r.url()); });
  await pg.setViewport({ width: opt.width || 1400, height: opt.height || 980, deviceScaleFactor: opt.dpr || 1 });
  if (opt.prefs !== undefined) await pg.evaluateOnNewDocument(p => { window.__prefs = p; }, typeof opt.prefs === 'string' ? opt.prefs : JSON.stringify(opt.prefs));
  if (opt.reduced) await pg.emulateMediaFeatures([{ name: 'prefers-reduced-motion', value: 'reduce' }]);
  if (opt.decalNames) await pg.evaluateOnNewDocument(n => { window.__decals = n; }, opt.decalNames);
  await pg.evaluateOnNewDocument(STUB, opt.data || data);
  await pg.goto('http://127.0.0.1:' + srv.address().port + '/');
  await pg.waitForFunction('window.__AN && __AN.S.built', { timeout: 15000 }).catch(() => {});
  await new Promise(r => setTimeout(r, 250));
  return { pg, br, failed, port: srv.address().port, close: async () => { await br.close(); srv.close(); try { fs.rmSync(dir, { recursive: true, force: true, maxRetries: 5 }); } catch (e) {} } };
}
module.exports = { open, data, values, ROOT, wait: ms => new Promise(r => setTimeout(r, ms)) };
