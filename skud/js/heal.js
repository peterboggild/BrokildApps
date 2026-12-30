/* Retouching: a stroke painted over something that should go is filled with a piece of the photo from beside it.
   The piece keeps its own texture; its light and colour are bent to what lies round the stroke, so that no edge shows.
   It is all arithmetic on the pixels: the difference between the two places is measured round the stroke and spread
   smoothly across it (as a soap film would lie over the hole).

   A stroke: { pts: [[x, y] ...] in the photo's own pixels, r: brush radius, dx, dy: where the piece comes from, match: bend its light or copy it as it is } */

function region(h, sw, sh) {
  const f = Math.max(2, h.r * 0.45), pad = Math.ceil(h.r + f * 2 + 3), xs = h.pts.map((p) => p[0]), ys = h.pts.map((p) => p[1]);
  const x0 = Math.max(0, Math.floor(Math.min(...xs) - pad)), y0 = Math.max(0, Math.floor(Math.min(...ys) - pad)), x1 = Math.min(sw, Math.ceil(Math.max(...xs) + pad)), y1 = Math.min(sh, Math.ceil(Math.max(...ys) + pad));
  return { x: x0, y: y0, w: Math.max(1, x1 - x0), h: Math.max(1, y1 - y0), f };
}
/* How much of each point the stroke covers, 0..1, with a soft edge. */
function maskOf(h, g) {
  const c = new OffscreenCanvas(g.w, g.h), k = c.getContext('2d', { willReadFrequently: true });
  k.lineCap = k.lineJoin = 'round'; k.lineWidth = h.r * 2; k.strokeStyle = k.fillStyle = '#fff'; k.beginPath();
  if (h.pts.length === 1) { k.arc(h.pts[0][0] - g.x, h.pts[0][1] - g.y, h.r, 0, 7); k.fill(); } else { h.pts.forEach((p, i) => (i ? k.lineTo(p[0] - g.x, p[1] - g.y) : k.moveTo(p[0] - g.x, p[1] - g.y))); k.stroke(); }
  const d = k.getImageData(0, 0, g.w, g.h).data, n = g.w * g.h; let m = new Float32Array(n), t = new Float32Array(n);
  for (let i = 0; i < n; i += 1) m[i] = d[i * 4] / 255;
  const r = Math.max(1, Math.round(g.f / 2));
  for (let pass = 0; pass < 2; pass += 1) {
    for (let y = 0; y < g.h; y += 1) { let s = 0; const row = y * g.w; for (let x = -r; x < g.w; x += 1) { if (x + r < g.w) s += m[row + x + r]; if (x - r - 1 >= 0) s -= m[row + x - r - 1]; if (x >= 0) t[row + x] = s / (2 * r + 1); } }
    for (let x = 0; x < g.w; x += 1) { let s = 0; for (let y = -r; y < g.h; y += 1) { if (y + r < g.h) s += t[(y + r) * g.w + x]; if (y - r - 1 >= 0) s -= t[(y - r - 1) * g.w + x]; if (y >= 0) m[y * g.w + x] = s / (2 * r + 1); } }
  }
  return m;
}
const fitsIn = (g, dx, dy, sw, sh) => g.x + dx >= 0 && g.y + dy >= 0 && g.x + dx + g.w <= sw && g.y + dy + g.h <= sh;

/* Where to take the piece from: the place nearby whose surroundings differ most evenly from the surroundings here. */
export function chooseSource(ctx, h, sw, sh) {
  const g = region(h, sw, sh), m = maskOf(h, g), dst = ctx.getImageData(g.x, g.y, g.w, g.h).data, step = Math.max(1, Math.round(Math.sqrt(g.w * g.h) / 70)), D = Math.max(g.w, g.h) * 0.55 + h.r;
  let best = null;
  for (const far of [1, 1.6, 2.5, 3.6]) for (let a = 0; a < 16; a += 1) {
    const dx = Math.round(Math.cos(a * Math.PI / 8) * D * far), dy = Math.round(Math.sin(a * Math.PI / 8) * D * far);
    if (!fitsIn(g, dx, dy, sw, sh)) continue;
    const src = ctx.getImageData(g.x + dx, g.y + dy, g.w, g.h).data; let n = 0, ni = 0; const s = [0, 0, 0], q = [0, 0, 0], ring = [0, 0, 0], ins = [0, 0, 0], insq = [0, 0, 0];
    for (let y = 0; y < g.h; y += step) for (let x = 0; x < g.w; x += step) {
      const i = y * g.w + x;
      if (m[i] > 0.5) { ni += 1; for (let k = 0; k < 3; k += 1) { const v = src[i * 4 + k]; ins[k] += v; insq[k] += v * v; } continue; }
      if (m[i] > 0.02) continue; n += 1;
      for (let k = 0; k < 3; k += 1) { const d = dst[i * 4 + k] - src[i * 4 + k]; s[k] += d; q[k] += d * d; ring[k] += src[i * 4 + k]; }
    }
    if (n < 8) continue;
    // the surroundings should differ evenly, and the piece itself should hold nothing that its own surroundings do not: no edge, no object
    let score = [0, 1, 2].reduce((t, k) => t + q[k] / n - (s[k] / n) ** 2, 0);
    if (ni) score += [0, 1, 2].reduce((t, k) => t + 2 * (ins[k] / ni - ring[k] / n) ** 2 + 0.5 * Math.max(0, insq[k] / ni - (ins[k] / ni) ** 2), 0);
    score *= 1 + far * 0.08;
    if (!best || score < best.score) best = { score, dx, dy };
  }
  if (!best) { const dx = g.x + g.w * 2 <= sw ? g.w : -Math.min(g.w, g.x); best = { dx, dy: 0 }; }
  h.dx = best.dx; h.dy = best.dy; return h;
}

/* Do it. Gives the part that changed and what was there, so that it can be taken back. */
export function applyHeal(ctx, h, sw, sh) {
  const g = region(h, sw, sh), m = maskOf(h, g);
  const dx = Math.min(sw - g.w - g.x, Math.max(-g.x, Math.round(h.dx || 0))), dy = Math.min(sh - g.h - g.y, Math.max(-g.y, Math.round(h.dy || 0)));
  const before = ctx.getImageData(g.x, g.y, g.w, g.h), src = ctx.getImageData(g.x + dx, g.y + dy, g.w, g.h).data, out = new ImageData(new Uint8ClampedArray(before.data), g.w, g.h), d = out.data;
  const gw = Math.min(48, g.w), gh = Math.min(48, g.h), cells = gw * gh, grid = new Float32Array(cells * 3), count = new Float32Array(cells);
  if (h.match !== false) {
    for (let y = 0; y < g.h; y += 1) for (let x = 0; x < g.w; x += 1) {
      const i = y * g.w + x; if (m[i] > 0.02) continue;
      const c = Math.min(gh - 1, Math.floor(y * gh / g.h)) * gw + Math.min(gw - 1, Math.floor(x * gw / g.w)); count[c] += 1;
      for (let k = 0; k < 3; k += 1) grid[c * 3 + k] += d[i * 4 + k] - src[i * 4 + k];
    }
    const known = new Uint8Array(cells), mean = [0, 0, 0]; let n = 0;
    for (let c = 0; c < cells; c += 1) if (count[c] > 0) { known[c] = 1; n += 1; for (let k = 0; k < 3; k += 1) { grid[c * 3 + k] /= count[c]; mean[k] += grid[c * 3 + k]; } }
    for (let c = 0; c < cells; c += 1) if (!known[c]) for (let k = 0; k < 3; k += 1) grid[c * 3 + k] = n ? mean[k] / n : 0;
    for (let it = 0; it < 260; it += 1) for (let y = 0; y < gh; y += 1) for (let x = 0; x < gw; x += 1) {
      const c = y * gw + x; if (known[c]) continue;
      const l = x > 0 ? c - 1 : c, r = x < gw - 1 ? c + 1 : c, u = y > 0 ? c - gw : c, b = y < gh - 1 ? c + gw : c;
      for (let k = 0; k < 3; k += 1) grid[c * 3 + k] = (grid[l * 3 + k] + grid[r * 3 + k] + grid[u * 3 + k] + grid[b * 3 + k]) / 4;
    }
  }
  for (let y = 0; y < g.h; y += 1) {
    const fy = Math.min(gh - 1, Math.max(0, (y + 0.5) * gh / g.h - 0.5)), y0 = Math.floor(fy), y1 = Math.min(gh - 1, y0 + 1), ty = fy - y0;
    for (let x = 0; x < g.w; x += 1) {
      const i = y * g.w + x, a = m[i]; if (a <= 0.003) continue;
      const fx = Math.min(gw - 1, Math.max(0, (x + 0.5) * gw / g.w - 0.5)), x0 = Math.floor(fx), x1 = Math.min(gw - 1, x0 + 1), tx = fx - x0;
      for (let k = 0; k < 3; k += 1) {
        const corr = (grid[(y0 * gw + x0) * 3 + k] * (1 - tx) + grid[(y0 * gw + x1) * 3 + k] * tx) * (1 - ty) + (grid[(y1 * gw + x0) * 3 + k] * (1 - tx) + grid[(y1 * gw + x1) * 3 + k] * tx) * ty;
        d[i * 4 + k] = d[i * 4 + k] * (1 - a) + (src[i * 4 + k] + corr) * a;
      }
    }
  }
  ctx.putImageData(out, g.x, g.y);
  return { x: g.x, y: g.y, before, after: out };
}
