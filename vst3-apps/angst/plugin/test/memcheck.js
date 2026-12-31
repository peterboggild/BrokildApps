/*  What the panel holds in memory, on the real standalone (tools/live.ps1 -Memory): the plug-in itself, the page, the
    browser's graphics process (private MB) and what lies on the card (dedicated MB); after skins and sounds have been
    changed many times, and with two more windows on the same browser.  It must not go on growing.                  */
const pp = require(process.env.PUPPETEER || 'C:/Users/peter/AppData/Local/ink2latex-deps/node_modules/puppeteer-core'), { spawnSync } = require('child_process'), fs = require('fs');
const [, , port, pid, dir] = process.argv, wait = ms => new Promise(r => setTimeout(r, ms));
const ps = s => spawnSync('powershell', ['-NoProfile', '-Command', s], { encoding: 'utf8' }).stdout.trim();
(async () => {
  let br; for (let i = 0; i < 40 && ! br; ++i) try { br = await pp.connect({ browserURL: 'http://127.0.0.1:' + port, defaultViewport: null }); } catch (e) { await wait(400); }
  const pages = async () => (await br.pages()).filter(p => ! /about:blank/.test(p.url())), cdp = await br.target().createCDPSession();
  const ready = async p => { for (let i = 0; i < 80 && ! await p.evaluate(() => !! (window.__AN && __AN.S.built && __AN.S.sound.name)).catch(() => false); ++i) await wait(200); };
  const row = async name => { for (const p of await pages()) { const c = await p.createCDPSession(); await c.send('HeapProfiler.collectGarbage'); await c.detach(); } await wait(3000); const P = (await cdp.send('SystemInfo.getProcessInfo')).processInfo, out = {};
    for (const q of P) { const mb = +ps(`(Get-Process -Id ${q.id}).PrivateMemorySize64`) / 1048576; (out[q.type.toLowerCase()] = out[q.type.toLowerCase()] || []).push(Math.round(mb)); }
    const own = Math.round(+ps(`(Get-Process -Id ${pid}).PrivateMemorySize64`) / 1048576), card = Math.round(+ps(`(((Get-Counter '\\GPU Process Memory(*)\\Dedicated Usage' -ErrorAction SilentlyContinue).CounterSamples | Where-Object { $_.InstanceName -match '^pid_(${P.map(q => q.id).join('|')})_' } | Measure-Object CookedValue -Sum).Sum)`) / 1048576);
    const all = Object.values(out).flat().reduce((a, b) => a + b, 0); console.log(name.padEnd(40) + ' plug-in ' + own + '  page ' + (out.renderer || []).join(' + ') + '  graphics process ' + (out.gpu || []).join(' + ') + '  card ' + card + '  the whole browser ' + all); return { own, all, card }; };
  for (let i = 0; i < 60 && ! (await pages()).length; ++i) await wait(300); const [pg] = await pages(); await ready(pg); await wait(4000);
  //  20 changes of skin (all five four times, some crossed half way) and 126 of sound, notes in between
  const walk = p => p.evaluate(async () => { const w = ms => new Promise(r => setTimeout(r, ms)), K = Object.keys(__AN.SKINS); __AN.Skins.pref({ wander: false, slow: true, secs: 3 });
    for (let i = 0; i < 20; ++i) { __AN.Skins.to(K[(i * 2 + 1) % 5]); for (let k = 0; k < 6; ++k) { NB.send({ k: 'factory', i: (i * 6 + k) % 63 }); if (k === 2) dispatchEvent(new KeyboardEvent('keydown', { code: 'KeyA' })); if (k === 4) dispatchEvent(new KeyboardEvent('keyup', { code: 'KeyA' })); await w(i % 4 === 3 ? 250 : 650); } } __AN.Skins.to('black', true); await w(1200); });
  const first = await row('opened'), R = []; for (let i = 1; i <= 5; ++i) { await walk(pg); R.push(await row('20 skins and 120 sounds, ' + i + ' times')); }
  //  the first two may fill what is kept; after that nothing more may be added
  const grow = k => R[4][k] - R[1][k]; let bad = 0; for (const [k, most] of [['own', 8], ['all', 45], ['card', 25]]) if (grow(k) > most) { ++bad; console.log('  FAIL  ' + k + ' grew by ' + grow(k) + ' MB from the second time to the fifth'); }
  console.log('from the second time to the fifth: plug-in ' + grow('own') + ', browser ' + grow('all') + ', card ' + grow('card') + ' MB');
  fs.writeFileSync(dir + '/more.txt', '1'); for (let i = 0; i < 60 && (await pages()).length < 3; ++i) await wait(500); const all = await pages(); for (const p of all) await ready(p); await wait(3000);
  await row(all.length + ' windows'); if (all.length < 3) { ++bad; console.log('  FAIL  only ' + all.length + ' windows'); } br.disconnect(); process.exit(bad ? 1 : 0);
})().catch(e => { console.error(e); process.exit(2); });
