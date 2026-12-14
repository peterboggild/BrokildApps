// ORGAN DONOR - open the BWFX rack in the running standalone (debugging port 9251) and photograph it.
// usage: node bwfxshot.js <out.png> [panel.png]
const pp = require(process.env.PUPPETEER || 'C:/Users/peter/AppData/Local/ink2latex-deps/node_modules/puppeteer-core');
const wait = ms => new Promise(r => setTimeout(r, ms));
(async () => {
  let br = null;
  for (let i = 0; i < 40 && !br; ++i) { try { br = await pp.connect({ browserURL: 'http://127.0.0.1:9251', defaultViewport: null }); } catch (e) { await wait(500); } }
  if (!br) { console.log('no debugging port'); process.exit(2); }
  const ps = await br.pages(); const pg = ps.find(p => /juce|resource|localhost|index/i.test(p.url())) || ps[0];
  for (let i = 0; i < 40; ++i) { if (await pg.evaluate(() => window.__OD && Object.keys(window.__OD.S.byId).length > 0).catch(() => false)) break; await wait(500); }
  const errs = [];
  pg.on('pageerror', e => errs.push(String(e)));
  if (process.argv[3]) await pg.screenshot({ path: process.argv[3] });
  const info = await pg.evaluate(() => ({ hasBWFX: typeof window.BWFX, opener: !!document.querySelector('[data-bwfx-open]'),
    scripts: [...document.scripts].map(s => s.src).filter(Boolean) }));
  console.log(JSON.stringify(info));
  await pg.evaluate(() => { const b = document.querySelector('[data-bwfx-open]'); if (b) b.click(); });
  await wait(1200);
  const st = await pg.evaluate(() => { const w = document.querySelector('.bwfx-win, .bwfx-overlay, #bwfx-overlay');
    return { win: !!w, cls: w ? w.className : '', pedals: document.querySelectorAll('.bwfx-pedal, [data-bwfx-module]').length,
      body: document.body.children.length }; });
  console.log(JSON.stringify(st));
  await pg.screenshot({ path: process.argv[2] });
  if (errs.length) console.log('errors: ' + errs.join(' | '));
  await br.disconnect();
})();
