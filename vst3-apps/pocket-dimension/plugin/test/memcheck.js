/*  What the panel holds in memory, on the real standalone (tools/live.ps1 -Memory): the page, the browser's graphics
    process (both private MB) and what lies on the card (dedicated MB); LIVE and BOOK, after all ten dimensions once and
    twice, and with two more windows on the same browser.                                                              */
const pp = require(process.env.PUPPETEER || 'C:/Users/peter/AppData/Local/ink2latex-deps/node_modules/puppeteer-core'), { spawnSync } = require('child_process'), fs = require('fs');
const [, , port, pid, dir] = process.argv, wait = ms => new Promise(r => setTimeout(r, ms));
const ps = s => spawnSync('powershell', ['-NoProfile', '-Command', s], { encoding: 'utf8' }).stdout.trim();
(async () => {
  const br = await pp.connect({ browserURL: 'http://127.0.0.1:' + port, defaultViewport: null }), pages = async () => (await br.pages()).filter(p => ! /about:blank/.test(p.url()));
  const ready = async p => { for (let i = 0; i < 80 && ! await p.evaluate(() => !! (window.__PD && __PD.S.built && __PD.S.sound.name)).catch(() => false); ++i) await wait(200); };
  const cdp = await br.target().createCDPSession();
  const row = async name => { for (const p of await pages()) { const c = await p.createCDPSession(); await c.send('HeapProfiler.collectGarbage'); await c.detach(); } await wait(2500); const P = (await cdp.send('SystemInfo.getProcessInfo')).processInfo, out = {};
    for (const q of P) { const mb = +ps(`(Get-Process -Id ${q.id}).PrivateMemorySize64`) / 1048576; (out[q.type] = out[q.type] || []).push(Math.round(mb)); }
    const ids = P.map(q => q.id).join('|'), card = +ps(`(((Get-Counter '\\GPU Process Memory(*)\\Dedicated Usage' -ErrorAction SilentlyContinue).CounterSamples | Where-Object { $_.InstanceName -match '^pid_(${ids})_' } | Measure-Object CookedValue -Sum).Sum)`) / 1048576;
    console.log(name.padEnd(34), 'page', (out.renderer || []).join(' + '), ' graphics process', (out.GPU || out.gpu || []).join(' + '), ' card', Math.round(card), ' the whole browser', Object.values(out).flat().reduce((a, b) => a + b, 0), ' (' + Object.entries(out).map(e => e[0] + ' ' + e[1].join('+')).join(', ') + ')', ' book held:', (await Promise.all((await pages()).map(p => p.evaluate(() => __PD.Light.book() || '-').catch(() => '?')))).join(' ')); };
  for (let i = 0; i < 60 && ! (await pages()).length; ++i) await wait(300); const [pg] = await pages(); await ready(pg); await wait(4000);
  const walk = p => p.evaluate(async () => { for (const g of Object.keys(DIMENSIONS)) { NB.send({ k: 'factory', i: __PD.S.factory.findIndex(f => f.group === g) }); await new Promise(r => setTimeout(r, 600)); dispatchEvent(new KeyboardEvent('keydown', { code: 'KeyA' })); await new Promise(r => setTimeout(r, 1400)); dispatchEvent(new KeyboardEvent('keyup', { code: 'KeyA' })); await new Promise(r => setTimeout(r, 300)); } });
  const way = (p, w) => p.evaluate(w => { __PD.S.picture = w; pictureWay(); }, w);
  //  MEM_BOOK=12: only the book, that many times through all ten, quicker
  if (process.env.MEM_BOOK) { await way(pg, 'book'); await wait(3000); await row('book'); for (let i = 1; i <= +process.env.MEM_BOOK; ++i) { await pg.evaluate(async () => { for (const g of Object.keys(DIMENSIONS)) { NB.send({ k: 'factory', i: __PD.S.factory.findIndex(f => f.group === g) }); for (let k = 0; k < 60 && __PD.Light.book() !== g; ++k) await new Promise(r => setTimeout(r, 100)); await new Promise(r => setTimeout(r, 100)); } }); if (i % 3 === 0) await row('book, all ten ' + i + ' times'); } br.disconnect(); process.exit(0); }
  for (const w of ['live', 'book']) { await way(pg, w); await wait(3000); await row(w + ', one window, opened'); for (const n of ['once', 'twice', 'three times']) { await walk(pg); await wait(4000); await row(w + ', all ten ' + n); } }
  await way(pg, 'live'); await wait(2500); await row('live again');
  fs.writeFileSync(dir + '/more.txt', '1'); for (let i = 0; i < 60 && (await pages()).length < 3; ++i) await wait(500);
  const all = await pages(); console.log('windows on one browser: ' + all.length); for (const p of all) await ready(p); await wait(3000);
  for (const w of ['live', 'book']) { for (const p of all) await way(p, w); for (const p of all) await walk(p); await wait(4000); await row(w + ', ' + all.length + ' windows, all ten'); }
  br.disconnect(); process.exit(0);
})().catch(e => { console.error(e); process.exit(2); });
