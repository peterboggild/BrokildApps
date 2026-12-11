// ORGAN DONOR - the patch arrows in the running standalone (port 9251): next, next, previous must walk 1 -> 2 -> 3 -> 2.
const pp = require(process.env.PUPPETEER || 'C:/Users/peter/AppData/Local/ink2latex-deps/node_modules/puppeteer-core');
const wait = ms => new Promise(r => setTimeout(r, ms));
(async () => {
  const br = await pp.connect({ browserURL: 'http://127.0.0.1:9251', defaultViewport: null });
  const ps = await br.pages(); const pg = ps.find(p => /juce|resource|localhost|index/i.test(p.url())) || ps[0];
  await pg.evaluate(() => window.__JUCE__.backend.emitEvent('od', { k: 'factory', i: 1 }));
  await wait(700);
  const seen = [];
  const cur = () => pg.evaluate(() => (window.__OD.S.cur || {}).i);
  seen.push(await cur());
  for (const id of ['next', 'next', 'prev']) { await pg.click('#' + id); await wait(600); seen.push(await cur()); }
  const lcd = await pg.evaluate(() => document.getElementById('lcd').textContent.trim());
  console.log('patch after each press: ' + seen.join(' -> ') + '   display: ' + lcd);
  console.log(JSON.stringify(seen) === '[1,2,3,2]' ? 'arrows ok' : 'ARROWS WRONG');
  await br.disconnect();
})();
