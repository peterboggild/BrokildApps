/*  What the panel costs, measured on the real standalone (tools/live.ps1 -Load [-Width n]): processor time of the
    browser's processes and of the plug-in itself, as a share of ONE core, and the graphics card's 3D engine.  At rest,
    with a note held, and through each way a skin arrives (20 s).                                                    */
const pp = require(process.env.PUPPETEER || 'C:/Users/peter/AppData/Local/ink2latex-deps/node_modules/puppeteer-core'), { spawnSync, spawn } = require('child_process');
const [, , port, pid] = process.argv, wait = ms => new Promise(r => setTimeout(r, ms));
const ps = s => spawnSync('powershell', ['-NoProfile', '-Command', s], { encoding: 'utf8' }).stdout.trim();
(async () => {
  let br, pg; for (let i = 0; i < 40 && ! br; ++i) try { br = await pp.connect({ browserURL: 'http://127.0.0.1:' + port, defaultViewport: null }); } catch (e) { await wait(400); }
  for (let i = 0; i < 40 && ! pg; ++i) { pg = (await br.pages()).find(p => ! /about:blank/.test(p.url())); if (! pg) await wait(300); }
  for (let i = 0; i < 50 && ! await pg.evaluate(() => !! (window.__AN && __AN.S.built && __AN.S.sound.name)).catch(() => false); ++i) await wait(200);
  const cdp = await br.target().createCDPSession(), info = async () => (await cdp.send('SystemInfo.getProcessInfo')).processInfo;
  const ids = (await info()).map(p => p.id), own = () => +ps(`(Get-Process -Id ${pid}).TotalProcessorTime.TotalSeconds.ToString([Globalization.CultureInfo]::InvariantCulture)`);
  const gpu = secs => new Promise(done => { const c = spawn('powershell', ['-NoProfile', '-Command', `$s=(Get-Counter '\\GPU Engine(*engtype_3D)\\Utilization Percentage' -SampleInterval 1 -MaxSamples ${secs} -ErrorAction SilentlyContinue).CounterSamples | Where-Object { $_.InstanceName -match '^pid_(${ids.concat(pid).join('|')})_' }; ((($s | Measure-Object CookedValue -Sum).Sum) / ${secs}).ToString([Globalization.CultureInfo]::InvariantCulture)`]); let t = ''; c.stdout.on('data', d => t += d); c.on('close', () => done(parseFloat(t) || 0)); });
  console.log('window ' + await pg.evaluate(() => innerWidth + ' x ' + innerHeight + ' x ' + devicePixelRatio)); await wait(5000);
  const row = async (name, secs) => { const a = await info(), h = own(), t = Date.now(), g = gpu(Math.floor(secs - 3)), f0 = await pg.evaluate(() => window.__raf || 0); await wait(secs * 1000); const b = await info(), h2 = own(), s = (Date.now() - t) / 1000, by = {}; for (const p of b) { const q = a.find(x => x.id === p.id); by[p.type] = (by[p.type] || 0) + (p.cpuTime - (q ? q.cpuTime : 0)); }
    const pc = x => (100 * x / s).toFixed(2).padStart(6), all = Object.values(by).reduce((x, y) => x + y, 0); console.log(name.padEnd(26) + ' page ' + pc(by.renderer || 0) + '  graphics process ' + pc(by.GPU || by.gpu || 0) + '  other ' + pc(all - (by.renderer || 0) - (by.GPU || by.gpu || 0)) + '  browser together ' + pc(all) + '  plug-in ' + pc(h2 - h) + '  | card ' + (await g).toFixed(2) + ' %  | frames/s ' + ((await pg.evaluate(() => window.__raf || 0) - f0) / s).toFixed(1)); };
  await pg.evaluate(() => { const r = requestAnimationFrame; window.__raf = 0; window.requestAnimationFrame = f => { ++__raf; return r(f); }; });
  await row('at rest', 20); await row('at rest, again', 20);
  if (process.argv[4] !== 'rest' && await pg.evaluate(() => !! __AN.Skins)) for (const s of ['red', 'green', 'black', 'steel', 'bone']) { await pg.evaluate(s => { __AN.Skins.pref({ wander: false, slow: true, secs: 24 }); __AN.Skins.to(s); }, s); await wait(1200); await row('to ' + s, 20); await wait(5000); }
  await pg.evaluate(() => dispatchEvent(new KeyboardEvent('keydown', { code: 'KeyA' }))); await wait(500); await row('a note held', 12); await pg.evaluate(() => dispatchEvent(new KeyboardEvent('keyup', { code: 'KeyA' })));
  await wait(4000); await row('at rest, afterwards', 15); br.disconnect(); process.exit(0);
})().catch(e => { console.error(e); process.exit(2); });
