/* "Find this button" (src/coach.js), in chapter 4 in an emulated Meta Quest 3 (IWER), Playwright, software GL.
 *   python -m http.server 8765        (from the repository root)
 *   set NODE_PATH=<dir>\node_modules  (playwright-core, iwer)
 *   node vr-apps/moon/test/coach.test.cjs [folder for screenshots]
 * Checks: with "show each new button once" the card comes up at the tunnel with X lit and time at x1; pressing
 * X says "Found it" and floats you into the tunnel; the moment is remembered (not asked a
 * second time); with "when I seem stuck" it waits its while first; "off" never shows it; no errors. */
const fs = require('fs');
const path = require('path');
const { chromium } = require('playwright-core');
const IWER = process.env.IWER || require.resolve('iwer/build/iwer.min.js');
const outDir = process.argv[2] || null;
let fails = 0;
const ok = (n, c, i = '') => { console.log(`${c ? 'ok  ' : 'FAIL'} ${n}${i ? '  ' + i : ''}`); if (!c) fails++; };
(async () => {
  const b = await chromium.launch({ channel: 'chrome', args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist', '--no-sandbox', '--autoplay-policy=no-user-gesture-required'] });
  const errs = [];
  const ctx = await b.newContext({ viewport: { width: 1400, height: 700 } });
  const open = async (help, forget) => {
    const p = await ctx.newPage();          /* one browser profile: what was learnt is kept, as in the headset */
    p.on('pageerror', e => errs.push(e.message));
    p.on('console', m => { if (m.type() === 'error' && !/favicon|404|ERR_CONNECTION/.test(m.text())) errs.push(m.text()); });
    await p.addInitScript({ content: fs.readFileSync(IWER, 'utf8') + ';window.__dev = new IWER.XRDevice(IWER.metaQuest3); window.__dev.stereoEnabled = true; window.__dev.installRuntime({ forceInstall: true });' });
    await p.addInitScript(([help, forget]) => {
      try { const s = JSON.parse(localStorage.getItem('moon-settings') || '{}'); s.help = help; localStorage.setItem('moon-settings', JSON.stringify(s)); if (forget) localStorage.removeItem('moon-coach-learnt'); } catch (e) { /* */ }
    }, [help, forget]);
    await p.goto('http://127.0.0.1:8765/vr-apps/moon/lm.html');
    await p.waitForFunction(() => window.__lm && __lm.S.ready, null, { timeout: 180000 });
    await p.waitForSelector('#vr:not([disabled])', { timeout: 30000 });
    await p.click('#vr');
    await p.waitForFunction(() => __lm.renderer.xr.isPresenting, null, { timeout: 60000 });
    return p;
  };
  const frames = (p, n) => p.evaluate(n => new Promise(r => { let k = 0; const t = () => { __lm.afterFrame = () => (++k >= n ? r() : t()); }; t(); }), n);

  /* learn: at once */
  let p = await open('learn', true);
  await p.waitForFunction(() => __lm.coach.current === 'tunnel', null, { timeout: 60000 });
  await frames(p, 6);
  const t0 = await p.evaluate(() => ({ t: __lm.S.t, mode: __lm.S.mode, k: __lm.coach.k }));
  await p.evaluate(() => { __lm.S.warp = 100; });
  await frames(p, 6);
  const t1 = await p.evaluate(() => __lm.S.warp);
  if (outDir) await p.screenshot({ path: path.join(outDir, 'coach-card.png') });
  ok('learn: the card at the tunnel, X lit, time at x1 while it is up', t0.k > 0.5 && t0.mode === 'cm' && t1 === 1, JSON.stringify({ ...t0, warp: t1 }));
  await p.evaluate(async () => { __dev.controllers.left.updateButtonValue('x-button', 1); await new Promise(r => setTimeout(r, 300)); __dev.controllers.left.updateButtonValue('x-button', 0); });
  await frames(p, 2);
  const f = await p.evaluate(() => ({ found: __lm.coach.found, mode: __lm.S.mode, auto: __lm.S.auto }));
  if (outDir) await p.screenshot({ path: path.join(outDir, 'coach-found.png') });
  ok('X: found, and it floats you into the tunnel', f.found === 1 && f.mode !== 'cm' && f.auto, JSON.stringify(f));
  const remembered = await p.evaluate(() => JSON.parse(localStorage.getItem('moon-coach-learnt') || '{}').tunnel === true);
  ok('the moment is remembered', remembered);
  await p.close();

  /* learn again, the same moment: not asked a second time */
  p = await open('learn', false);
  await frames(p, 30);
  ok('learnt: not asked again', await p.evaluate(() => __lm.coach.shown === 0 && __lm.S.mode === 'cm'));
  await p.close();

  /* stuck: only after its while (30 s of the chapter's own frames) */
  p = await open('stuck', true);
  await frames(p, 20);
  const early = await p.evaluate(() => __lm.coach.shown);
  await p.waitForFunction(() => __lm.coach.current === 'tunnel', null, { timeout: 600000 }).catch(() => {});
  ok('stuck: not at once, then after a while at the tunnel', early === 0 && await p.evaluate(() => __lm.coach.current === 'tunnel'), 'shown early: ' + early);
  await p.close();

  /* off */
  p = await open('off', true);
  await frames(p, 40);
  ok('off: never', await p.evaluate(() => __lm.coach.shown === 0));
  await p.close();

  ok('no errors', errs.length === 0, errs.slice(0, 3).join(' | '));
  await b.close();
  console.log(fails ? `${fails} FAILED` : 'all passed');
  process.exit(fails ? 1 : 0);
})().catch(e => { console.error(e); process.exit(1); });
