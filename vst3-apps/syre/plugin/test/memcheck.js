/*  What the real standalone holds in memory while sounds are changed many times (tools/live.ps1 -Memory): the program
    itself and every process of its browser, private MB, after the page's garbage is collected.  It must not grow
    once everything has been opened (the first few hundred changes fill the browser's stores).                     */
const pp = require(process.env.PUPPETEER || 'C:/Users/peter/AppData/Local/ink2latex-deps/node_modules/puppeteer-core'), { spawnSync } = require('child_process');
const [, , port, pid] = process.argv, wait = ms => new Promise(r => setTimeout(r, ms));
const ps = s => spawnSync('powershell', ['-NoProfile', '-Command', s], { encoding: 'utf8' }).stdout.trim();
(async () => {
  let br; for (let i = 0; i < 40 && ! br; ++i) try { br = await pp.connect({ browserURL: 'http://127.0.0.1:' + port, defaultViewport: null }); } catch (e) { await wait(400); }
  if (! br) { console.log('no debugging port'); process.exit(2); }
  let pg; for (let i = 0; i < 40 && ! pg; ++i) { pg = (await br.pages()).find(p => ! /about:blank/.test(p.url())); if (! pg) await wait(300); }
  for (let i = 0; i < 50 && ! await pg.evaluate(() => !! (window.__SY && __SY.S.built && __SY.S.sound.name)).catch(() => false); ++i) await wait(200);
  const cdp = await br.target().createCDPSession(), rows = [];
  const row = async name => { const c = await pg.createCDPSession(); await c.send('HeapProfiler.collectGarbage'); const heap = (await c.send('Runtime.getHeapUsage')).usedSize / 1048576; await c.detach(); await wait(2000);
    const P = (await cdp.send('SystemInfo.getProcessInfo')).processInfo, out = {}; let browser = 0;
    for (const q of P) { const mb = +ps(`(Get-Process -Id ${q.id}).PrivateMemorySize64`) / 1048576; out[q.type] = Math.round((out[q.type] || 0) + mb); browser += mb; }
    const own = +ps(`(Get-Process -Id ${pid}).PrivateMemorySize64`) / 1048576, nodes = await pg.evaluate(() => document.getElementsByTagName('*').length);
    rows.push({ name, own, browser, heap, page: out.renderer || 0 }); console.log(name.padEnd(30), 'the program', own.toFixed(1), 'MB   its browser', browser.toFixed(1), 'MB (page ' + (out.renderer || 0) + ')   the page\'s own data', heap.toFixed(2), 'MB  ', nodes, 'elements'); };
  const round = n => pg.evaluate(async n => { const N = __SY.S.factory.length; for (let i = 0; i < n; ++i) { window.__JUCE__.backend.emitEvent('sy', { k: 'factory', i: (i * 7 + 3) % N }); await new Promise(r => setTimeout(r, 45));
      if (i % 10 === 0) { dispatchEvent(new KeyboardEvent('keydown', { code: 'KeyA' })); await new Promise(r => setTimeout(r, 60)); dispatchEvent(new KeyboardEvent('keyup', { code: 'KeyA' })); }
      if (i % 25 === 0) { __SY.chart(true); await new Promise(r => setTimeout(r, 60)); __SY.closeOver(); __SY.openLane(i % 7); await new Promise(r => setTimeout(r, 60)); __SY.closeOver(); } } }, n);
  await wait(1500); await row('opened'); await round(100); await wait(1500); await row('after 100 changes of sound');
  for (const n of [400, 700, 1000]) { await round(300); await wait(1500); await row('after ' + n + ' changes of sound'); }
  const a = rows[2], b = rows[rows.length - 1],       // from 400: by then every window has been opened once and the browser has filled its stores
   grown = (b.own + b.browser) - (a.own + a.browser), heap = b.heap - a.heap, errs = await pg.evaluate(() => (window.__errs || []).length);
  console.log('from 400 to 1000 changes: program and browser ' + (grown >= 0 ? '+' : '') + grown.toFixed(1) + ' MB, the page\'s own data ' + (heap >= 0 ? '+' : '') + heap.toFixed(2) + ' MB');
  const ok = grown < 12 && heap < 1 && b.own - a.own < 3; console.log(ok ? 'memory does not grow with changes of sound' : 'FAIL  memory grows'); br.disconnect(); process.exit(ok ? 0 : 1);
})().catch(e => { console.error(e); process.exit(2); });
