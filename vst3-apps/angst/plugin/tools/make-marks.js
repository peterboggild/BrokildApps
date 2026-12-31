/*  Writes the icon (Source/ui/marks/icon.png, icon-small.png) and the opening picture's name (name.png) from the
    panel's own drawing of the name, so there is one hand:  node tools/make-marks.js  */
const { open, ROOT } = require('../test/panelpage.js'), fs = require('fs'), path = require('path');
(async () => {
  const o = await open(), dir = path.join(ROOT, 'Source/ui/marks'); fs.mkdirSync(dir, { recursive: true });
  const r = await o.pg.evaluate(() => {
    const make = (w, h, f) => { const c = document.createElement('canvas'); c.width = w; c.height = h; f(c.getContext('2d')); return c.toDataURL('image/png').split(',')[1]; };
    const icon = (n, t, sp, dx) => make(n, n, c => { c.scale(n / 64, n / 64); c.beginPath(); c.roundRect(1, 1, 62, 62, 10); const g = c.createLinearGradient(0, 0, 0, 64); g.addColorStop(0, '#2a302d'); g.addColorStop(.12, '#161a18'); g.addColorStop(1, '#0a0b0b'); c.fillStyle = g; c.fill();
      c.strokeStyle = 'rgba(200,222,212,.34)'; c.lineWidth = 1; c.stroke(); __AN.wordmark(c, 11, 11, 42, 'A', 0, { t, sp, dx, gap: 0, slope: 0, cut: 46, col: '#efebde' }); });
    return { 'icon.png': icon(256, 17, 7, 13), 'icon-small.png': icon(32, 20, 11, 15), 'name.png': make(1006, 230, c => __AN.wordmark(c, 30, 15, 200, 'ANGST', 0)) };
  });
  for (const n in r) fs.writeFileSync(path.join(dir, n), Buffer.from(r[n], 'base64')); await o.close(); console.log(Object.keys(r).join(' '));
})();
