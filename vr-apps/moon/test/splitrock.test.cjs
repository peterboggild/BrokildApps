/* Split Rock (src/split-rock.js), the Station 6 boulder, on the flat screen with Playwright and software GL.
 *   python -m http.server 8765        (from the repository root)
 *   set NODE_PATH=<dir>\node_modules  (playwright-core)
 *   node vr-apps/moon/test/splitrock.test.cjs [folder for pictures]
 * Checks: it lies where the Journal puts Station 6 (about 3.1 km north of the LM, some 76 m up the North Massif's
 * foot, on a slope of 11 to 20 degrees); it is the size of the real one; you cannot walk into it; it is drawn from
 * close by and from the LM; no errors. */
const path = require('path');
const { chromium } = require('playwright-core');
const outDir = process.argv[2] || null;
let fails = 0;
const ok = (n, c, i = '') => { console.log(`${c ? 'ok  ' : 'FAIL'} ${n}${i ? '  ' + i : ''}`); if (!c) fails++; };
(async () => {
  const b = await chromium.launch({ channel: 'chrome', args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist', '--no-sandbox'] });
  const p = await b.newPage({ viewport: { width: 1000, height: 620 } });
  const errs = []; p.on('pageerror', e => errs.push(e.message)); p.on('console', m => { if (m.type() === 'error' && !/favicon|404|ERR_CONNECTION/.test(m.text())) errs.push(m.text()); });
  await p.goto('http://127.0.0.1:8765/vr-apps/moon/surface.html?walk&shot');
  await p.waitForFunction(() => window.__moon && __moon.S.ready && __moon.splitRock, null, { timeout: 300000 });
  const fr = n => p.evaluate(n => new Promise(r => { let k = 0; const f = () => { __moon.afterFrame = () => (++k >= n ? r() : f()); }; f(); }), n);
  const i = await p.evaluate(() => __moon.splitRock.info);
  ok('where Station 6 is: 3.1 km north (a little east) of the LM, some 76 m up, on the massif\'s foot', i.dist > 3000 && i.dist < 3300 && i.up > 60 && i.up < 90 && i.bearing > 0 && i.bearing < 25 && i.slope > 10 && i.slope < 22, JSON.stringify(i));
  const sz = await p.evaluate(() => { const o = __moon, g = o.splitRock.group, V = g.position.constructor, v = new V(), mn = [1e9, 1e9, 1e9], mx = [-1e9, -1e9, -1e9];
    g.updateMatrixWorld(true); g.children[0].traverse(m => { if (!m.isMesh) return; const pa = m.geometry.attributes.position; for (let k = 0; k < pa.count; k += 5) { v.fromBufferAttribute(pa, k).applyMatrix4(m.matrixWorld); [v.x, v.y, v.z].forEach((x, j) => { mn[j] = Math.min(mn[j], x); mx[j] = Math.max(mx[j], x); }); } });
    return mx.map((x, j) => +(x - mn[j]).toFixed(1)); });
  ok('the size of the real one: some 10 m long, 5 to 7 m high', Math.max(sz[0], sz[2]) > 8.5 && Math.max(sz[0], sz[2]) < 14 && sz[1] > 4.5 && sz[1] < 8, JSON.stringify(sz));
  /* walking straight at it: you stop at its side */
  const stop = await p.evaluate(async () => { const o = __moon, a = o.splitRock.at, d = o.splitRock.down; o.S.pos.set(a.x + d[0] * 12, 0, a.z + d[1] * 12);
    for (let k = 0; k < 40; k++) { o.S.pos.x -= d[0] * 0.4; o.S.pos.z -= d[1] * 0.4; await new Promise(r => { o.afterFrame = r; }); }
    return +Math.hypot(o.S.pos.x - a.x, o.S.pos.z - a.z).toFixed(1); });
  ok('you cannot walk into it', stop > 3, stop + ' m from its middle');
  const look = async (name, x, z) => { await p.evaluate(([x, z]) => { const o = __moon, a = o.splitRock.at; o.S.pos.set(x, 0, z); o.S.heading = 0; o.S.yaw = Math.atan2(-(a.x - x), -(a.z - z)) * 180 / Math.PI; o.S.pitch = 4; }, [x, z]); await fr(20); if (outDir) await p.screenshot({ path: path.join(outDir, name + '.png') }); };
  const a = await p.evaluate(() => [__moon.splitRock.at.x, __moon.splitRock.at.z, ...__moon.splitRock.down]);
  await look('splitrock-near', a[0] + a[2] * 18 + 3, a[1] + a[3] * 18);
  const drawn = await p.evaluate(() => __moon.splitRock.group.visible && __moon.splitRock.shadow.mesh.visible);
  ok('drawn, with its shadow', drawn);
  await look('splitrock-from-lm', 8, 8);
  ok('no errors', errs.length === 0, errs.slice(0, 3).join(' | '));
  await b.close();
  console.log(fails ? `${fails} FAILED` : 'all passed');
  process.exit(fails ? 1 : 0);
})().catch(e => { console.error(e); process.exit(1); });
