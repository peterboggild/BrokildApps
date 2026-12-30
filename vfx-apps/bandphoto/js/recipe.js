/* What is done to a photo, written down: nothing here touches the picture itself, so everything can be changed or undone
   at any time, and the same recipe gives the same picture at any size.

   R = { geo: the crop, heal: what was retouched away, t: one entry per tool (js/tools.js), filters: [], fx: [] }
   Order: noise, local light, light, curve, colour, black and white, detail, the filters, toning, the FX, lens, sharpening, grain,
   edges, texture, logo. */
import { EFFECTS } from '../syn/js/effects.js';
import { LOOKS } from './doom.js';
import { TOOLS } from './tools.js';

export const defOf = (id) => TOOLS[id] || EFFECTS[id];
export const STAGES = ['denoise', 'local', 'light', 'curve', 'colour', 'hsl', 'spot', 'bw', 'detail', '@filters', 'grade', '@fx', 'lens', 'sharpen', 'grain', 'edges', 'texture', 'logo', 'outsharp'];
/* What a look sets. Crop, retouching, local light, noise, sharpening, texture and logo belong to the photo and stay. */
export const LOOKED = ['light', 'curve', 'colour', 'hsl', 'spot', 'bw', 'detail', 'grade', 'lens', 'grain', 'edges'];
export const MAXFILTERS = 6, MAXFX = 8;
const clone = (x) => JSON.parse(JSON.stringify(x));

export const startOf = (id) => Object.fromEntries(Object.entries(defOf(id).params || {}).map(([k, v]) => [k, v[1]]));
export function makeTool(id) { const d = TOOLS[id], e = { id, strength: 1, p: startOf(id) }; if (d.data) e.d = d.data(); if (id === 'bw') e.on = false; return e; }
export const makeFx = (id, p, strength = 1) => ({ id, strength, t: 0, p: { ...startOf(id), ...(p || {}) } });
export function fresh() {
  return { v: 1, geo: { q: 0, flip: false, angle: 0, box: [0.5, 0.5, 1, 1], ratio: 0 }, heal: [], t: Object.fromEntries(Object.keys(TOOLS).map((id) => [id, makeTool(id)])), filters: [], fx: [] };
}
export function idle(e) {
  const d = defOf(e.id); if (!d || e.off || !(e.strength > 0)) return true;
  if (d.kind !== 'tool') return false;
  if (d.idle) return d.idle(e);
  return Object.entries(d.params).every(([k, v]) => e.p[k] === v[1]);
}
export const chain = (R) => STAGES.flatMap((s) => (s === '@filters' ? R.filters : s === '@fx' ? R.fx : [R.t[s]])).filter((e) => e && !idle(e));
/* Is anything at all done beside the crop and the retouching? */
export const untouched = (R) => !chain(R).length;

/* A recipe from storage or a file: keep what is known, fill in what is missing. */
export function clean(x) {
  const R = fresh(); if (!x || typeof x !== 'object') return R;
  const num = (v, d, lo = 0, hi = 1) => (typeof v === 'number' && Number.isFinite(v) ? Math.min(hi, Math.max(lo, v)) : d);
  const g = x.geo || {}; R.geo = { q: (Math.round(num(g.q, 0, 0, 3)) & 3), flip: !!g.flip, angle: num(g.angle, 0, -45, 45), box: Array.isArray(g.box) && g.box.length === 4 ? g.box.map((v, i) => num(v, R.geo.box[i], 0.001, 1)) : R.geo.box, ratio: num(g.ratio, 0, 0, 10) };
  if (Array.isArray(x.heal)) R.heal = x.heal.filter((h) => h && Array.isArray(h.pts) && h.pts.length && typeof h.r === 'number').slice(0, 400).map(clone);
  for (const id of Object.keys(TOOLS)) {
    const from = x.t && x.t[id], e = R.t[id]; if (!from) continue;
    for (const k of Object.keys(e.p)) e.p[k] = num(from.p && from.p[k], e.p[k]);
    e.strength = num(from.strength, 1); if (from.off) e.off = true; if (id === 'bw') e.on = !!from.on;
    if (e.d && from.d && typeof from.d === 'object') e.d = { ...e.d, ...clone(from.d) };
  }
  const list = (a, kind, max) => (Array.isArray(a) ? a : []).filter((e) => e && EFFECTS[e.id] && EFFECTS[e.id].kind === kind && !EFFECTS[e.id].history && !EFFECTS[e.id].echo).slice(0, max)
    .map((e) => { const m = makeFx(e.id); for (const k of Object.keys(m.p)) m.p[k] = num(e.p && e.p[k], m.p[k]); m.strength = num(e.strength, 1); m.t = num(e.t, 0); if (e.soft) m.soft = num(e.soft, 0); if (e.off) m.off = true; return m; });
  R.filters = list(x.filters, 'filter', MAXFILTERS); R.fx = list(x.fx, 'fx', MAXFX);
  return R;
}

/* ---------- looks: the tools a look sets, the filters and the FX */
export function lookOf(R) { return { t: Object.fromEntries(LOOKED.map((id) => [id, clone(R.t[id])])), filters: clone(R.filters), fx: clone(R.fx) }; }
/* A ready-made look (short form, js/doom.js) or one that was saved (whole tools). */
export function applyLook(R, look) {
  for (const id of LOOKED) R.t[id] = makeTool(id);
  for (const [id, spec] of Object.entries(look.t || {})) {
    if (!TOOLS[id]) continue;
    if (spec && spec.id === id) { R.t[id] = clean({ t: { [id]: spec } }).t[id]; continue; }
    const e = R.t[id] = makeTool(id), p = spec.p || (spec.on !== undefined ? {} : spec);
    for (const [k, v] of Object.entries(p)) if (k in e.p) e.p[k] = v;
    if (spec.on !== undefined) e.on = !!spec.on;
  }
  const mk = (a, kind) => (a || []).map((x) => (Array.isArray(x) ? makeFx(x[0], x[1], x[2] ?? 1) : clone(x))).filter((e) => EFFECTS[e.id] && EFFECTS[e.id].kind === kind);
  R.filters = mk(look.filters, 'filter'); R.fx = mk(look.fx, 'fx');
  return R;
}
export const READY = LOOKS.map(([name, look]) => ({ name, look }));

/* ---------- the crop: a quarter turn (q, clockwise), a flip, then a box with its middle and size in parts of the upright picture, turned by an angle */
export const upright = (g, sw, sh) => (g.q % 2 ? [sh, sw] : [sw, sh]);
export function outSize(g, sw, sh) { const [uw, uh] = upright(g, sw, sh); return [Math.max(1, Math.round(g.box[2] * uw)), Math.max(1, Math.round(g.box[3] * uh))]; }
/* A point of the finished picture (u across, v down, 0..1) in the photo as it came (x across, y down, 0..1). */
export function outToSrc(g, sw, sh, u, v) {
  const [uw, uh] = upright(g, sw, sh), [bx, by, bw, bh] = g.box, a = g.angle * Math.PI / 180, dx = (u - 0.5) * bw * uw, dy = (v - 0.5) * bh * uh;
  let x = bx * uw + dx * Math.cos(a) - dy * Math.sin(a); const y = by * uh + dx * Math.sin(a) + dy * Math.cos(a);
  if (g.flip) x = uw - x;
  const q = g.q & 3, xs = q === 0 ? x : q === 1 ? y : q === 2 ? sw - x : sw - y, ys = q === 0 ? y : q === 1 ? sh - x : q === 2 ? sh - y : x;
  return [xs / sw, ys / sh];
}
export function srcToOut(g, sw, sh, xn, yn) {
  const o = outToSrc(g, sw, sh, 0.5, 0.5), a1 = outToSrc(g, sw, sh, 1, 0.5), a0 = outToSrc(g, sw, sh, 0, 0.5), b1 = outToSrc(g, sw, sh, 0.5, 1), b0 = outToSrc(g, sw, sh, 0.5, 0);
  const A = [a1[0] - a0[0], a1[1] - a0[1]], B = [b1[0] - b0[0], b1[1] - b0[1]], px = xn - o[0], py = yn - o[1], det = A[0] * B[1] - A[1] * B[0] || 1e-9;
  return [0.5 + (px * B[1] - py * B[0]) / det, 0.5 + (A[0] * py - A[1] * px) / det];
}
/* The same for the shader, where y runs upwards: p = c0 + ax*(uv.x-.5) + ay*(uv.y-.5). */
export function affine(g, sw, sh) {
  const T = (u, v) => { const [x, y] = outToSrc(g, sw, sh, u, v); return [x, 1 - y]; }, c0 = T(0.5, 0.5), r = T(1, 0.5), l = T(0, 0.5), up = T(0.5, 0), dn = T(0.5, 1);
  return { c0, ax: [r[0] - l[0], r[1] - l[1]], ay: [up[0] - dn[0], up[1] - dn[1]] };
}
export function inside(g, sw, sh, eps = 1e-4) {
  return [[0, 0], [1, 0], [0, 1], [1, 1]].every(([u, v]) => { const [x, y] = outToSrc(g, sw, sh, u, v); return x >= -eps && x <= 1 + eps && y >= -eps && y <= 1 + eps; });
}
/* Make the box small enough to lie inside the photo, about its own middle. */
export function fitBox(g, sw, sh) {
  const b = g.box; b[0] = Math.min(1, Math.max(0, b[0])); b[1] = Math.min(1, Math.max(0, b[1]));
  if (inside(g, sw, sh)) return g;
  const [w, h] = [b[2], b[3]]; let lo = 0, hi = 1;
  for (let i = 0; i < 24; i += 1) { const m = (lo + hi) / 2; b[2] = w * m; b[3] = h * m; if (inside(g, sw, sh)) lo = m; else hi = m; }
  b[2] = Math.max(0.002, w * lo); b[3] = Math.max(0.002, h * lo);
  return g;
}
/* The largest box of a given shape (width / height of the finished picture; 0 = the photo's own) about the middle. */
export function fullBox(g, sw, sh, ratio) {
  const [uw, uh] = upright(g, sw, sh), want = ratio || uw / uh; let w = 1, h = (uw / want) / uh; if (h > 1) { h = 1; w = (uh * want) / uw; }
  g.box = [0.5, 0.5, w, h]; return fitBox(g, sw, sh);
}
