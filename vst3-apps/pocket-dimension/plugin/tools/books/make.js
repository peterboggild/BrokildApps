/*  Makes the books:  node tools/books/make.js [GROUP ...]
    A book is the way of one 3D fractal through its own numbers (WAYS in Source/ui/fractal.js), drawn page by page with the
    shader the panel also draws live with, 16 looks a point, and kept as sheets of 3 x 8 pages, Source/ui/books/<group>-NN.webp:
    one value a point, the root of its light.  Says the size and how far neighbouring pages are apart.               */
const fs = require('fs'), path = require('path'), UI = path.join(__dirname, '../../Source/ui'), OUT = path.join(UI, 'books');
const BENCH = `const Bench = (() => { const cv = document.createElement('canvas'), gl = cv.getContext('webgl2', { preserveDrawingBuffer: true, antialias: false }), P = {}; return { cv, gl, page: (s, n, o) => { o = Object.assign({ w: 512, h: 140, steps: 300, pix: .0009 }, o); const p = P[s.shape] || (P[s.shape] = Fractal.make(gl, s.shape)); while (! p.ready()) if (p.trouble) throw new Error(p.trouble); if (cv.width !== o.w || cv.height !== o.h) { cv.width = o.w; cv.height = o.h; } Fractal.draw(gl, p, s, o.w, o.h, { looks: n, steps: o.steps, pix: o.pix, pace: o.pace }); return cv; } }; })(); window.Bench = Bench; window.Fractal = Fractal;`;
async function stage (more) { const pp = require(process.env.PUPPETEER || 'C:/Users/peter/AppData/Local/ink2latex-deps/node_modules/puppeteer-core'), br = await pp.launch({ executablePath: 'C:/Program Files/Google/Chrome/Application/chrome.exe', headless: 'new', protocolTimeout: 1200000, args: ['--use-angle=d3d11', '--enable-gpu', '--ignore-gpu-blocklist', '--no-first-run'] }), pg = await br.newPage(); if (more) await pg.addScriptTag({ content: more }); await pg.addScriptTag({ content: fs.readFileSync(path.join(UI, 'fractal.js'), 'utf8') + BENCH }); return [pg, () => br.close()]; }
module.exports = { stage };
if (require.main === module) (async () => {
  const [pg, end] = await stage(), want = process.argv.slice(2); fs.mkdirSync(OUT, { recursive: true }); let all = 0;
  for (const g of await pg.evaluate(() => Object.keys(Fractal.WAYS))) { if (want.length && ! want.includes(g)) continue;
    const r = await pg.evaluate(async (g, quality) => { const { w: W, h: H, across: A, down: D } = Fractal.BOOK, n = Fractal.WAYS[g].pages, sheets = []; let was = null, far = [0, 0], sum = 0;
      for (let s = 0; s * A * D < n; ++s) { const S = document.createElement('canvas'); S.width = W * A; S.height = H * D; const x = S.getContext('2d', { willReadFrequently: true }); x.fillStyle = '#000'; x.fillRect(0, 0, S.width, S.height);
        for (let k = 0; k < A * D && s * A * D + k < n; ++k) { const i = s * A * D + k, X = k % A * W, Y = Math.floor(k / A) * H; x.drawImage(Bench.page(Fractal.at(g, i / (n - 1)), 16), X, Y); const d = x.getImageData(X, Y, W, H).data; if (was) { let e = 0; for (let p = 0; p < d.length; p += 4) e += Math.abs(d[p] - was[p]); e /= d.length / 4; sum += e; if (e > far[0]) far = [e, i]; } was = d; }
        const b = await new Promise(r => S.toBlob(r, 'image/webp', quality)), a = new Uint8Array(await b.arrayBuffer()); let t = ''; for (let p = 0; p < a.length; p += 32768) t += String.fromCharCode(...a.subarray(p, p + 32768)); sheets.push(btoa(t)); }
      return { n, sheets, far, mean: sum / (n - 1) }; }, g, +process.env.QUALITY || .6);
    for (const f of fs.readdirSync(OUT)) if (f.startsWith(g.toLowerCase() + '-')) fs.unlinkSync(path.join(OUT, f));
    let size = 0; r.sheets.forEach((s, i) => { const b = Buffer.from(s, 'base64'); size += b.length; fs.writeFileSync(path.join(OUT, `${g.toLowerCase()}-${String(i).padStart(2, '0')}.webp`), b); }); all += size;
    console.log(`${g}: ${r.n} pages on ${r.sheets.length} sheets, ${(size / 1e6).toFixed(2)} MB; neighbours differ by ${r.mean.toFixed(2)} of 255 on average, at most ${r.far[0].toFixed(2)} (page ${r.far[1]})`); }
  console.log(`together ${(all / 1e6).toFixed(2)} MB`); await end();
})().catch(e => { console.error(e.message); process.exit(1); });
