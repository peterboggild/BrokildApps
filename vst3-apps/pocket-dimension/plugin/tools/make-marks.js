/*  The icon and the name on the opening picture, drawn by the panel's own code:  node tools/make-marks.js
    Writes Source/ui/marks/icon.png, icon-small.png and name.png.                                                 */
const { open, ROOT } = require('../test/panelpage.js'), fs = require('fs'), path = require('path');
(async () => {
  const o = await open(), out = async (name, f, ...a) => fs.writeFileSync(path.join(ROOT, 'Source/ui/marks', name), Buffer.from((await o.pg.evaluate(f, ...a)).split(',')[1], 'base64'));
  await out('name.png', () => { const c = document.createElement('canvas'), k = 3; c.width = 480 * k; c.height = 64 * k; const x = c.getContext('2d'); x.scale(k, k); __PD.wordmark(x, 480, 64, 'POCKET DIMENSION', 41, { center: 1, k }); return c.toDataURL(); });
  //  the icon: the mouth of the pocket, its teeth and its light; the small one leaves out what nobody could see
  for (const [n, size, small] of [['icon.png', 512, false], ['icon-small.png', 64, true]]) await out(n, (size, small) => {
    const { ink, rr, grad, soft, stitches, toothOf, stitchLine, at_ } = __PD, c = document.createElement('canvas'); c.width = c.height = size; const x = c.getContext('2d'), k = size / 256, back = at_(k); x.scale(k, k);
    rr(x, 6, 6, 244, 244, 46); x.fillStyle = grad(x, 0, 0, 0, 256, [0, ink('clothUp')], [.4, ink('cloth')], [1, ink('clothLow')]); x.fill(); x.save(); x.clip();
    if (! small) for (let i = -256; i < 512; i += 5) { x.strokeStyle = ink('shade', .22); x.lineWidth = 1.6; x.beginPath(); x.moveTo(i, 256); x.lineTo(i + 256, 0); x.stroke(); }
    const T = [], B = []; for (let i = 0; i <= 60; ++i) { const u = i / 60, a = 36 + 138 * (.5 - .5 * Math.cos(Math.PI * u)), v = (a - 36) / 138; T.push([a, 82 - 5 * v]); B.push([a, 82 - 5 * v + 122 * Math.pow(Math.max(0, 1 - Math.pow(Math.abs(2 * v - 1), 2.7)), .62)]); }
    const leaf = () => { x.beginPath(); T.forEach(p => x.lineTo(...p)); for (let i = 60; i >= 0; --i) x.lineTo(...B[i]); x.closePath(); }; x.lineJoin = 'round'; leaf(); x.strokeStyle = ink('fold'); x.lineWidth = small ? 22 : 20; x.stroke(); x.lineCap = 'round'; x.beginPath(); x.moveTo(174, 77); x.lineTo(220, 76); x.stroke(); leaf(); leaf(); x.fillStyle = ink('deepest'); x.fill();
    x.save(); leaf(); x.clip(); for (const [col, a, w, h, q] of [['deep', 1, 104, 96, 1.6], ['haze', .85, 82, 66, 3], ['lamp', .95, 50, 40, 3.2]]) { x.save(); x.translate(103, 138); x.scale(w, h); x.fillStyle = soft(x, col, a, q); x.fillRect(-1, -1, 2, 2); x.restore(); } x.restore();
    if (small) { leaf(); x.strokeStyle = ink('metalTop'); x.lineWidth = 9; x.setLineDash([9, 8]); x.stroke(); x.beginPath(); x.moveTo(178, 77); x.lineTo(222, 76); x.stroke(); x.setLineDash([]); x.fillStyle = ink('metalTop'); rr(x, 160, 60, 30, 34, 6); x.fill(); rr(x, 167, 78, 16, 62, 7); x.fill(); }
    else { const t = toothOf(), teeth = (P, dir) => { let d = 4; for (let i = 1; i < P.length; ++i) { const a = P[i - 1], b = P[i], l = Math.hypot(b[0] - a[0], b[1] - a[1]), an = Math.atan2(b[1] - a[1], b[0] - a[0]) + (dir > 0 ? 0 : Math.PI); while (d < l) { x.save(); x.translate(a[0] + (b[0] - a[0]) * d / l, a[1] + (b[1] - a[1]) * d / l); x.rotate(an); x.drawImage(t, -4.6, -6, 9.2, 15.5); x.restore(); d += 9; } d -= l; } }; teeth(T, 1); teeth(B, -1); const S = [[172, 77], [196, 76.5], [222, 76]]; teeth(S, 1); teeth(S.map(p => [p[0] - 4.5, p[1]]), -1); x.save(); x.translate(174 - 38, 77 - 28); x.scale(1.4, 1.4); __PD.zipSlider(x, 54, 104); x.restore(); stitches(x, stitchLine(18, 18, 220, 220, 34), { t: 3.4, len: 12, gap: 5 }); }
    x.restore(); back(); return c.toDataURL(); }, size, small);
  await o.close();
})().catch(e => { console.error(e); process.exit(1); });
