/*  The shipped ui.html with a stand-in for the plug-in, for headless Chrome.  All its data comes from the engine
    (pdpanel): the table, the sounds with their ways, and meter frames of real notes.                             */
const fs = require('fs'), path = require('path'), os = require('os'), http = require('http');
const ROOT = path.resolve(__dirname, '..');
const DATA = process.env.PDPANEL_DATA || 'C:/Users/peter/b/_build/PocketDimension/panel-data.json';
const pp = require(process.env.PUPPETEER || 'C:/Users/peter/AppData/Local/ink2latex-deps/node_modules/puppeteer-core');
const CHROME = ['C:/Program Files/Google/Chrome/Application/chrome.exe', 'C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe'].find(f => fs.existsSync(f));
const data = JSON.parse(fs.readFileSync(DATA, 'utf8'));
const BUILD = /PD_BUILD_ID "([^"]+)"/.exec(fs.readFileSync(path.join(ROOT, 'CMakeLists.txt'), 'utf8'))[1];

const STUB = (d, build) => {
  window.__errors = []; addEventListener('error', e => __errors.push(String(e.message)));
  window.__sent = [];
  const H = {}, fire = (n, v) => (H[n] || []).forEach(f => { try { f(v); } catch (e) { __errors.push(n + ': ' + e.stack); } });
  const vals = i => { const v = {}; d.params.forEach(p => v[p.id] = p.def); return Object.assign(v, d.factory[i].v); };
  const OF = ['pshp', 'cshp', 'fshp', 'lshp'];
  const N = window.__N = { fire, v: vals(0), at: 0, ways: JSON.parse(JSON.stringify(d.factory[0].ways)), kept: [], user: [{ name: 'BASEMENT', file: 'BASEMENT.json' }, { name: 'THIRD FLOOR', file: 'THIRD FLOOR.json' }], heard: [0], scene: null,
    init () { fire('initialState', { build, prefs: window.__prefs || '', bend: 12, params: d.params.map(p => Object.assign({}, p, { v: N.v[p.id] })), factory: d.factory.map(f => ({ name: f.name, group: f.group, about: f.about })), decals: window.__decals || [] });
      N.sound(N.heard[N.at]); N.tellWays(); N.tellHeard(); fire('userSounds', N.user); fire('ccmap', { map: {}, learn: '' }); },
    sound (i) { const f = d.factory[i]; fire('sound', { kind: 'factory', index: i, name: f.name, group: f.group, about: f.about, file: '', look: f.group, edited: false, loaded: d.params.map(p => N.v[p.id]) }); },
    blood: 1, family () { return ['blood=' + N.blood].concat(N.kept.map(k => 'keep=' + k + ':7:0.35')).join(' '); },
    tellWays () { fire('ways', { ways: N.ways, kept: N.kept, family: N.family() }); },
    tellHeard () { fire('heard', { at: N.at, from: 0, n: N.heard.length, before: '', after: '' }); },
    load (i) { N.v = Object.assign({}, vals(i), { volume: N.v.volume }); N.ways = JSON.parse(JSON.stringify(d.factory[i].ways)); N.kept = []; fire('hostParam', N.v); N.sound(i); N.tellWays(); N.tellHeard(); },
    idle () { fire('meter', { pk: 0, dry: 0, echo: 0, space: 0, ev: [], bend: 0, wheel: 0, roll: false, bpm: 120, beat: 0, bar: 4 }); },
    play (name, once) { clearInterval(N.scene); if (! name) { N.idle(); return; } const s = d.scenes[name].frames; let i = 0; N.scene = setInterval(() => { if (i >= s.length) { if (once) { clearInterval(N.scene); return; } i = 0; } fire('meter', s[i++]); }, 33); },
    scenery (name) { const s = d.scenes[name]; N.load(s.sound); fire('hostParam', { zip: s.zip, land: s.land }); }
  };
  window.__JUCE__ = { backend: {
    addEventListener (n, f) { (H[n] = H[n] || []).push(f); },
    emitEvent (n, m) { if (n !== 'pd') __errors.push('wrong channel ' + n); __sent.push(m);
      if (m.k === 'hello') setTimeout(() => N.init(), 5);
      if (m.k === 'p') { N.v[m.id] = m.v; const c = OF.indexOf(m.id); if (c >= 0) setTimeout(() => { if (m.v < 7) N.ways[c].tab = d.shapes[m.v].slice(); N.tellWays(); }, 5); }
      if (m.k === 'curve') { N.ways[m.c].pts = m.pts; N.ways[m.c].tab = __PD.S.ways[m.c].tab; setTimeout(() => N.tellWays(), 5); }
      if (m.k === 'keep') { N.kept = N.kept.filter(k => k !== m.n).concat(m.on ? [m.n] : []); setTimeout(() => N.tellWays(), 5); }
      if (m.k === 'newBlood') { N.blood++; setTimeout(() => N.tellWays(), 5); }
      if (m.k === 'family') { N.blood = +/blood=(\d+)/.exec(m.v)[1]; N.kept = [...m.v.matchAll(/keep=(\d+)/g)].map(q => +q[1]); setTimeout(() => N.tellWays(), 5); }
      if (m.k === 'userDelete') { N.user = N.user.filter(u => u.file !== m.file); setTimeout(() => fire('userSounds', N.user), 5); }
      if (m.k === 'factory') { N.heard.push(m.i); N.at = N.heard.length - 1; N.load(m.i); }
      if (m.k === 'goTo') { N.at = m.i; N.load(N.heard[m.i]); }
    } } };
};

async function open (opt = {}) {
  if (opt.patch) { const all = ['ui.html', 'skins.js', 'light.js', 'fractal.js', 'dance.js'].map(f => fs.readFileSync(path.join(ROOT, 'Source/ui', f), 'utf8')).join(''); for (const [a] of opt.patch) if (! all.includes(a)) throw new Error('nothing to break: ' + a); }
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'pocket-ui-'));
  const UI = opt.ui || path.join(ROOT, 'Source/ui');
  const srv = http.createServer((q, r) => {
    const u = q.url.split('?')[0], f = u === '/' ? path.join(UI, 'ui.html') : u === '/skins.js' ? path.join(UI, 'skins.js') : u === '/light.js' ? path.join(UI, 'light.js') : u === '/fractal.js' || u === '/dance.js' ? path.join(UI, u.slice(1)) : u.startsWith('/books/') ? path.join(UI, 'books', path.basename(u)) : u === '/mutate.js' ? path.resolve(ROOT, '../../shared/mutate.js') : u === '/lang.js' ? path.resolve(ROOT, '../../shared/panel-lang.js') : u === '/da.js' ? path.join(ROOT, 'Source/ui/da.js') : u === '/bwfx-rack.js' ? path.resolve(ROOT, '../../../BrokildWorldFX/ui/bwfx-rack.js')
      : u.startsWith('/decals/') && opt.decals ? path.join(opt.decals, path.basename(u)) : null;
    if (! f || ! fs.existsSync(f)) { r.writeHead(404); r.end(); return; }
    r.writeHead(200, { 'content-type': u === '/' ? 'text/html' : u.endsWith('.js') ? 'application/javascript' : 'image/png' }); let body = fs.readFileSync(f);
    if ((u === '/' || u === '/skins.js' || u === '/light.js' || u === '/fractal.js' || u === '/dance.js') && opt.patch) { let s = body.toString('utf8'); for (const [a, b] of opt.patch) s = s.replace(a, () => b); body = s; }
    r.end(body); });
  await new Promise(r => srv.listen(0, '127.0.0.1', r));
  const br = await pp.launch({ executablePath: CHROME, headless: 'new', userDataDir: dir, args: ['--mute-audio', '--no-first-run', '--enable-gpu', '--use-angle=d3d11', '--ignore-gpu-blocklist'].filter(a => ! (opt.args && /angle|enable-gpu/.test(a))).concat(opt.args || []) });
  const pg = await br.newPage();
  const failed = []; pg.on('requestfailed', q => failed.push(q.url())); pg.on('response', r => { if (r.status() >= 400 && ! /favicon/.test(r.url())) failed.push(r.status() + ' ' + r.url()); });
  await pg.setViewport({ width: opt.width || 1400, height: opt.height || 960, deviceScaleFactor: opt.dpr || 1 });
  if (opt.prefs !== undefined) await pg.evaluateOnNewDocument(p => { window.__prefs = p; }, opt.prefs);
  if (opt.decalNames) await pg.evaluateOnNewDocument(n => { window.__decals = n; }, opt.decalNames);
  await pg.evaluateOnNewDocument(STUB, opt.data || data, BUILD);
  await pg.goto('http://127.0.0.1:' + srv.address().port + '/');
  await pg.waitForFunction('window.__PD && __PD.S.built', { timeout: 15000 }).catch(() => {});
  await new Promise(r => setTimeout(r, 400));
  return { pg, br, failed, close: async () => { await br.close(); srv.close(); try { fs.rmSync(dir, { recursive: true, force: true, maxRetries: 5 }); } catch (e) {} } };
}
module.exports = { open, data, ROOT, BUILD, wait: ms => new Promise(r => setTimeout(r, ms)) };
