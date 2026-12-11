// ORGAN DONOR - the panel probe: loads Source/ui/ui.html in headless Chrome with a stub bridge fed the REAL parameter
// table (paramdump.exe -> initial.json), then checks the page: no errors, every parameter has a control, nothing
// overflows the deck, each organ's tray shows, a click sends the right message. Screenshots with --shots <dir>.
// usage: node uiprobe.js <initial.json> [--shots dir]
const path = require('path'), fs = require('fs');
const pp = require(process.env.PUPPETEER || 'C:/Users/peter/AppData/Local/ink2latex-deps/node_modules/puppeteer-core');
const init = fs.readFileSync(process.argv[2], 'utf8');
const shots = process.argv.indexOf('--shots') > 0 ? process.argv[process.argv.indexOf('--shots') + 1] : null;
const html = path.resolve(__dirname, '../Source/ui/ui.html');
let checks = 0, fails = 0;
const check = (ok, what) => { ++checks; if (!ok) { ++fails; console.log('  FAIL  ' + what); } };
(async () => {
  const br = await pp.launch({ executablePath: 'C:/Program Files/Google/Chrome/Application/chrome.exe', headless: 'new',
                               args: ['--user-data-dir=' + path.join(require('os').tmpdir(), 'od-uiprobe'), '--allow-file-access-from-files'] });
  const pg = await br.newPage();
  await pg.setViewport({ width: 1360, height: 860 });
  const errors = [];
  pg.on('pageerror', e => errors.push(String(e)));
  //  bwfx-rack.js is served by the plug-in, not beside the file: its load failure is the probe's, not the page's
  pg.on('console', m => { if (m.type() === 'error' && !/bwfx-rack|Failed to load resource/.test(m.text())) errors.push(m.text()); });
  await pg.evaluateOnNewDocument(`
    window.__SENT = []; window.__L = {};
    window.__JUCE__ = { backend: {
      emitEvent: (n, m) => { window.__SENT.push(m); },
      addEventListener: (n, f) => { (window.__L[n] = window.__L[n] || []).push(f); } } };
    window.__FEED = (n, d) => (window.__L[n] || []).forEach(f => f(d));`);
  await pg.goto('file:///' + html.replace(/\\/g, '/'));
  await pg.evaluate(j => window.__FEED('initialState', JSON.parse(j)), init);
  await new Promise(r => setTimeout(r, 300));
  const st = JSON.parse(init);

  console.log('-- the page loads with no errors and says ready');
  check(errors.length === 0, 'page errors: ' + errors.join(' | '));
  check(await pg.evaluate(() => window.__SENT.some(m => m.k === 'ready')), 'the page did not say ready');

  console.log('-- every parameter has a control');
  const missing = await pg.evaluate(ids => ids.filter(id => id !== 'organ' && !window.__OD.S.placed.has(id)), st.params.map(p => p.id));
  check(missing.length === 0, 'parameters with no control: ' + missing.join(' '));

  console.log('-- each organ: its tray shows and nothing spills out of its sections or the deck');
  for (let o = 0; o < 4; ++o) {
    await pg.evaluate(o => window.__OD.set('organ', o, false), o);
    await new Promise(r => setTimeout(r, 50));
    const r = await pg.evaluate(o => {
      const t = document.getElementById('t' + o), out = [];
      if (getComputedStyle(t).display === 'none') out.push('tray hidden');
      for (const s of t.querySelectorAll('.sec')) {
        if (s.scrollHeight > s.clientHeight + 2 || s.scrollWidth > s.clientWidth + 2) out.push('section overflows: ' + s.querySelector('h3').textContent + ' ' + s.scrollWidth + 'x' + s.scrollHeight + ' in ' + s.clientWidth + 'x' + s.clientHeight);
        const sr = s.getBoundingClientRect(), tr = t.getBoundingClientRect();
        if (sr.right > tr.right + 1 || sr.bottom > tr.bottom + 1) out.push('section outside the tray: ' + s.querySelector('h3').textContent);
      }
      for (const s of document.querySelectorAll('#chain .sec')) if (s.scrollHeight > s.clientHeight + 2 || s.scrollWidth > s.clientWidth + 2) out.push('chain overflows: ' + s.querySelector('h3').textContent + ' ' + s.scrollWidth + 'x' + s.scrollHeight + ' in ' + s.clientWidth + 'x' + s.clientHeight);
      // a control's label must not be clipped
      for (const l of t.querySelectorAll('.lbl,.cap,.ft')) if (l.scrollWidth > l.clientWidth + 1 && l.clientWidth > 0) out.push('label clipped: ' + l.textContent);
      return out;
    }, o);
    check(r.length === 0, 'organ ' + o + ': ' + r.join(' | '));
    if (shots) await pg.screenshot({ path: path.join(shots, 'panel-organ' + o + '.png') });
  }

  console.log('-- a control sends what it shows');
  await pg.evaluate(() => window.__OD.set('organ', 1, false));
  await pg.evaluate(() => { window.__SENT = []; document.querySelector('.ftab').click(); });
  const sent = await pg.evaluate(() => window.__SENT);
  check(sent.some(m => m.k === 'p' && m.id === 'ff_t0' && m.v === 1), 'clicking BASS 16\' did not send ff_t0 = 1: ' + JSON.stringify(sent));
  await pg.evaluate(() => window.__FEED('hostParam', { ff_t0: 0 }));
  check(!(await pg.evaluate(() => document.querySelector('.ftab').classList.contains('on'))), 'a host change did not reach the tab');

  console.log('-- the monitor draws from the scope');
  await pg.evaluate(() => { window.__OD.set('organ', 0, false); window.__FEED('scope', { horn: 1.2, drum: 0.4, hornHz: 6.75, drumHz: 5.8, scan: 0.5, peak: 0.4 }); });
  const lit = await pg.evaluate(() => { const c = document.getElementById('moncv'), d = c.getContext('2d').getImageData(0, 0, c.width, c.height).data; let n = 0; for (let i = 0; i < d.length; i += 4) if (d[i + 3] > 0 && d[i + 1] > 150) ++n; return n; });
  check(lit > 200, 'the monitor drew nothing (' + lit + ' lit pixels)');
  if (shots) { await pg.evaluate(() => window.__OD.set('organ', 0, false)); await pg.screenshot({ path: path.join(shots, 'panel-organ0.png') }); }

  console.log(`\n${checks} checks, ${fails} failed - ${fails ? 'FAILURES' : 'ALL CLEAR'}`);
  await br.close();
  process.exit(fails ? 1 : 0);
})().catch(e => { console.error(e); process.exit(2); });
