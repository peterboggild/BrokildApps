// ORGAN DONOR - live check of the REAL standalone over WebView2's debugging port: the page got the processor's
// table through the bridge, a key on the panel makes the organ sound (the monitor's peak rises), a patch loads.
// Start the standalone with WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS=--remote-debugging-port=9251 first.
const pp = require(process.env.PUPPETEER || 'C:/Users/peter/AppData/Local/ink2latex-deps/node_modules/puppeteer-core');
let checks = 0, fails = 0;
const check = (ok, what) => { ++checks; if (!ok) { ++fails; console.log('  FAIL  ' + what); } };
const wait = ms => new Promise(r => setTimeout(r, ms));
(async () => {
  let br = null;
  for (let i = 0; i < 40 && !br; ++i) { try { br = await pp.connect({ browserURL: 'http://127.0.0.1:9251', defaultViewport: null }); } catch (e) { await wait(500); } }
  if (!br) { console.log('no debugging port'); process.exit(2); }
  let pg = null;
  for (let i = 0; i < 40 && !pg; ++i) { const ps = await br.pages(); pg = ps.find(p => /juce|resource|localhost|index/i.test(p.url())) || ps[0]; if (!pg) await wait(500); }
  for (let i = 0; i < 40; ++i) { if (await pg.evaluate(() => window.__OD && Object.keys(window.__OD.S.byId).length > 0).catch(() => false)) break; await wait(500); }
  const n = await pg.evaluate(() => Object.keys(window.__OD.S.byId).length);
  console.log('     the page holds ' + n + ' parameters from the processor');
  check(n >= 100, 'the page did not receive the parameter table through the bridge');
  await pg.evaluate(() => window.__OD.set('organ', 0, true));
  await wait(400);
  const quiet = await pg.evaluate(() => window.__OD.S.scope ? window.__OD.S.scope.peak : -1);
  await pg.evaluate(() => { window.__JUCE__.backend.emitEvent('od', { k: 'n', n: 60, on: true, ch: 1 }); window.__JUCE__.backend.emitEvent('od', { k: 'n', n: 64, on: true, ch: 1 }); });
  await wait(900);
  const loud = await pg.evaluate(() => window.__OD.S.scope ? window.__OD.S.scope.peak : -1);
  await pg.evaluate(() => { window.__JUCE__.backend.emitEvent('od', { k: 'n', n: 60, on: false, ch: 1 }); window.__JUCE__.backend.emitEvent('od', { k: 'n', n: 64, on: false, ch: 1 }); });
  console.log('     output peak before ' + quiet.toFixed(4) + ', with two keys ' + loud.toFixed(4));
  check(loud > 0.01 && loud > quiet * 3, 'a key played on the panel did not sound');
  for (const o of [1, 2, 3]) {
    await pg.evaluate(o => window.__OD.set('organ', o, true), o);
    await wait(300);
    await pg.evaluate(() => window.__JUCE__.backend.emitEvent('od', { k: 'n', n: 60, on: true, ch: 1 }));
    await wait(900);
    const pk = await pg.evaluate(() => window.__OD.S.scope.peak);
    await pg.evaluate(() => window.__JUCE__.backend.emitEvent('od', { k: 'n', n: 60, on: false, ch: 1 }));
    console.log('     organ ' + o + ' peak ' + pk.toFixed(4));
    check(pk > 0.005, 'organ ' + o + ' did not sound from the panel');
    await wait(600);
  }
  // greyed until reached (owner, 2026-12-12): the lower drawbars wake when the engine has played the lower manual
  await pg.evaluate(() => { window.__OD.set('organ', 0, true); window.__OD.set('split', 0, true); });
  await wait(400);
  const g0 = await pg.evaluate(() => window.__OD.S.els.l3.every(d => d.classList.contains('gated')));
  await pg.evaluate(() => window.__JUCE__.backend.emitEvent('od', { k: 'n', n: 48, on: true, ch: 2 }));
  await wait(700);
  await pg.evaluate(() => window.__JUCE__.backend.emitEvent('od', { k: 'n', n: 48, on: false, ch: 2 }));
  const g1 = await pg.evaluate(() => window.__OD.S.els.l3.every(d => d.classList.contains('gated')));
  console.log('     LOWER 8\' greyed before the lower manual was played: ' + g0 + ', after: ' + g1);
  check(g0 && !g1, 'the lower drawbars were not greyed until the lower manual was played (MIDI channel 2)');
  await pg.evaluate(() => window.__JUCE__.backend.emitEvent('od', { k: 'factory', i: 12 }));
  await wait(600);
  const org = await pg.evaluate(() => window.__OD.S.v.organ);
  console.log('     factory 12 (GARAGE 66) loaded, organ = ' + org);
  check(org === 1, 'a factory patch did not reach the panel through the echo');
  const shot = process.argv[2];
  if (shot) await pg.screenshot({ path: shot });
  console.log(`\n${checks} checks, ${fails} failed - ${fails ? 'FAILURES' : 'ALL CLEAR'}`);
  br.disconnect();
  process.exit(fails ? 1 : 0);
})().catch(e => { console.error(e); process.exit(2); });
