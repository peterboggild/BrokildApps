/* The small pictures in the shape menu. node scripts/shape-sheet.cjs  ->  shapes.jpg, one square for every shape, in the menu's order. Needs Playwright. */
const http = require('http'), fs = require('fs'), path = require('path'), { chromium } = require('playwright');
const app = path.join(__dirname, '..'), N = 128, ACROSS = 6, T = { '.js': 'text/javascript', '.html': 'text/html', '.jpg': 'image/jpeg' };
const server = http.createServer((q, r) => fs.readFile(path.join(app, decodeURIComponent(q.url.split('?')[0])), (e, d) => { if (e) { r.writeHead(404); return r.end(); } r.writeHead(200, { 'content-type': T[path.extname(q.url)] || 'application/octet-stream' }); r.end(d); }));
server.listen(0, async () => {
  const browser = await chromium.launch(), page = await browser.newPage(), u = `http://localhost:${server.address().port}/`;
  page.on('pageerror', (e) => console.log('ERR', e.message));
  await page.goto(u + 'sw.js'); await page.setContent('<canvas id=c></canvas>');
  const { url, failed } = await page.evaluate(async ([u, N, ACROSS]) => {
    const M = await import(u + 'js/shapes-more.js'), { Compositor } = await import(u + 'syn/js/compositor.js'), F = await import(u + 'syn/js/fractal.js');
    const comp = new Compositor(document.getElementById('c')), sheet = document.createElement('canvas'), g = sheet.getContext('2d'), failed = [];
    sheet.width = ACROSS * N; sheet.height = Math.ceil(F.SHAPES.length / ACROSS) * N;
    F.SHAPES.forEach((x, n) => {
      const f = F.newFractal({ shape: x.id, colours: M.WORN[x.id], near: x.group === 'Planets' ? 0.5 : 0.56, flow: 0, morph: 0 }), sh = comp.shape(F.kindOf(f), true);
      if (!sh) { failed.push(x.id); return; }
      const t = comp.take(N, N), px = new Uint8ClampedArray(N * N * 4); comp.trace(sh, t, { ...F.fractalFrame(f, {}), clear: false }, F.EFFORT.fine);
      comp.gl.readPixels(0, 0, N, N, comp.gl.RGBA, comp.gl.UNSIGNED_BYTE, px); comp.give(t);
      const c = document.createElement('canvas'); c.width = c.height = N; c.getContext('2d').putImageData(new ImageData(px, N, N), 0, 0); g.drawImage(c, n % ACROSS * N, Math.floor(n / ACROSS) * N);
    });
    return { url: sheet.toDataURL('image/jpeg', 0.86), failed };
  }, [u, N, ACROSS]);
  fs.writeFileSync(path.join(app, 'shapes.jpg'), Buffer.from(url.split(',')[1], 'base64'));
  console.log(failed.length ? 'FAILED: ' + failed.join(', ') : 'all shapes drawn', fs.statSync(path.join(app, 'shapes.jpg')).size);
  await browser.close(); server.close();
});
