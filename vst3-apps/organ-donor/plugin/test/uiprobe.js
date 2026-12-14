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

  console.log('-- what cannot be heard right now is greyed, with the reason (owner, 2026-12-12)');
  const gated = id => pg.evaluate(i => { const e = window.__OD.S.els[i]; return !!e && e.every(d => d.classList.contains('gated')) && e.every(d => d.title.length > 10); }, id);
  const live = id => pg.evaluate(i => { const e = window.__OD.S.els[i]; return !!e && e.every(d => !d.classList.contains('gated')); }, id);
  await pg.evaluate(() => { window.__OD.set('organ', 0, false); window.__OD.set('split', 0, false); window.__OD.set('perc', 0, false); window.__FEED('scope', { horn: 0, drum: 0, scan: 0, peak: 0, reached: 1 }); });
  check(await gated('l3') && await gated('p16') && await gated('vib_lo'), 'tonewheel, one keyboard: the lower and pedal drawbars and VIBRATO LOWER are greyed with a reason');
  check(await live('u3') && await live('u1'), 'the upper drawbars are not greyed');
  check(await gated('perc_vol') && await gated('split_key'), 'PERC VOLUME greyed while PERCUSSION is off; SPLIT KEY while SPLIT is off');
  await pg.evaluate(() => window.__OD.set('split', 1, false));
  check(await live('l3') && await live('split_key') && await gated('p16'), 'SPLIT = LOWER wakes the lower drawbars and SPLIT KEY; the pedal stays greyed');
  await pg.evaluate(() => { window.__OD.set('split', 0, false); window.__FEED('scope', { horn: 0, drum: 0, scan: 0, peak: 0, reached: 5 }); });
  check(await gated('l3') && await live('p16'), 'notes on MIDI channel 3 (the pedal reached) wake the pedal drawbars');
  await pg.evaluate(() => { window.__OD.set('organ', 3, false); window.__FEED('scope', { horn: 0, drum: 0, scan: 0, peak: 0, reached: 1 }); window.__OD.set('pp_cp_sw_gt', 0, false); });
  check(await gated('bend_range') && await gated('pp_sw_oboe8') && await gated('pp_swellbox') && await gated('pp_pd_subbass16'), 'pipes, one keyboard: BEND, the Swell (uncoupled) and the Pedal are greyed');
  check(await live('pp_gt_princ8'), 'the Great is not greyed');
  await pg.evaluate(() => window.__OD.set('pp_cp_sw_gt', 1, false));
  check(await live('pp_sw_oboe8') && await live('pp_swellbox'), 'SWELL TO GREAT wakes the Swell stops and the swell box');
  await pg.evaluate(() => { window.__OD.set('pp_cp_sw_gt', 0, false); window.__OD.set('organ', 0, false); });

  console.log(`\n${checks} checks, ${fails} failed - ${fails ? 'FAILURES' : 'ALL CLEAR'}`);
  await br.close();
  process.exit(fails ? 1 : 0);
})().catch(e => { console.error(e); process.exit(2); });
