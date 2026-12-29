/* Speed curves: how fast a clip's footage runs, as pure functions.
   c.speed = { points: [{ b, v }], smooth }  b = beats from the beginning of the clip, v = speed (0 = stands still, 1 = as filmed).
   Before the first point and after the last it goes on as there; two points at the same beat are a jump.
   The points are never changed in place, only replaced, so a copy of a clip may share them. T = seconds a beat. */

import { moving } from './effects.js';

export const FASTEST = 8;

/* How far from one point to the next it has come, and the area under that. */
const ease = (x, smooth) => (smooth ? x * x * (3 - 2 * x) : x), area = (x, smooth) => (smooth ? x * x * x - x * x * x * x / 2 : x * x / 2);

export function speedAt(c, b) {
  if (!c.speed) return 1;
  const { points: q, smooth } = c.speed;
  let i = 0;
  while (i < q.length && q[i].b <= b) i += 1;
  if (!i) return q[0].v;
  if (i === q.length) return q[i - 1].v;
  const a = q[i - 1], z = q[i];
  return a.v + (z.v - a.v) * ease((b - a.b) / (z.b - a.b), smooth);
}
/* The footage passed from beat 0 of the curve to beat b, in beats. */
function sum(c, b) {
  const { points: q, smooth } = c.speed;
  if (b <= q[0].b) return q[0].v * (b - q[0].b);
  let s = 0;
  for (let i = 0; i < q.length; i += 1) {
    const a = q[i], z = q[i + 1];
    if (!z || b < z.b) { if (!z) return s + a.v * (b - a.b); const n = z.b - a.b, x = (b - a.b) / n; return s + n * (a.v * x + (z.v - a.v) * area(x, smooth)); }
    s += (a.v + z.v) / 2 * (z.b - a.b);
  }
  return s;
}
/* Seconds of footage that pass from a to z, both in seconds from the beginning of the clip. */
export const travel = (c, T, a, z) => (c.speed ? (sum(c, z / T) - sum(c, a / T)) * T : z - a);
/* The latest z that `have` seconds of footage last to, beginning at a. */
export function reach(c, T, a, have) {
  if (!c.speed) return a + have;
  const q = c.speed.points, last = Math.max(a, q[q.length - 1].b * T), all = travel(c, T, a, last), v = q[q.length - 1].v;
  if (all <= have) return v < 1e-6 ? 1e6 : Math.min(1e6, last + (have - all) / v);
  let lo = a, hi = last;
  for (let k = 0; k < 60; k += 1) { const m = (lo + hi) / 2; if (travel(c, T, a, m) <= have) lo = m; else hi = m; }
  return lo;
}
/* The earliest a from which `have` seconds of footage last to z. */
export function reachBack(c, T, z, have) {
  if (!c.speed) return z - have;
  const q = c.speed.points, first = Math.min(z, q[0].b * T), all = travel(c, T, first, z), v = q[0].v;
  if (all <= have) return v < 1e-6 ? -1e6 : Math.max(-1e6, first - (have - all) / v);
  let lo = first, hi = z;
  for (let k = 0; k < 60; k += 1) { const m = (lo + hi) / 2; if (travel(c, T, m, z) <= have) hi = m; else lo = m; }
  return hi;
}
/* The clip now begins `by` seconds later: the curve stays where it lies in the music. */
/* The beginning of a clip or layer moves by `by` seconds: its speed curve and the markers of its effects stay where they are in the music. */
export function shiftCurve(c, T, by) { if (by && moving(c.look)) c.mark = (c.mark || 0) + by; if (c.speed && by) c.speed = { ...c.speed, points: c.speed.points.map(({ b, v }) => ({ b: b - by / T, v })) }; }

/* What is seen at beat t is to be seen at beat b instead: what lies before it is stretched or squeezed, what comes after goes on as it was.
   null if that cannot be done. */
export function landOn(c, t, b) {
  const { points: q, smooth } = c.speed || { points: [{ b: 0, v: 1 }], smooth: true }, me = { speed: { points: q, smooth } }, want = travel(me, 1, 0, t);
  if (t < 0.05 || b < 0.05 || want < 1e-6) return null;
  const head = [{ b: 0, v: speedAt(me, 0) }, ...q.filter((x) => x.b > 1e-6 && x.b < t - 1e-6).map((x) => ({ b: x.b * b / t, v: x.v })), { b, v: speedAt(me, t - 1e-6) }];
  const k = want / travel({ speed: { points: head, smooth } }, 1, 0, b);
  if (!(k < 1e6) || head.some((x) => x.v * k > FASTEST + 1e-9)) return null;
  return { points: [...head.map((x) => ({ b: x.b, v: Math.min(FASTEST, x.v * k) })), { b, v: speedAt(me, t) }, ...q.filter((x) => x.b > Math.max(b, t) + 1e-6)], smooth };
}
/* Speed that goes with the music, for a clip n beats long: ev = the beats (from the clip's beginning) of the beats, bars or hits it rides on.
   ramp: fast on each of them, then slow (s = how much slower, L = how much of the way is the going down); over a beat it evens out.
   skip: a short burst that jumps ahead (s = how far, L = how hard the burst). hold: stands still (s = how still, L = how long), then catches up. */
export function ride(kind, ev, n, s, L) {
  ev = ev.filter((b, i) => b >= 0 && b < n - 0.02 && (!i || b > ev[i - 1] + 0.02)).slice(0, 240); if (!ev.length) return null;
  const q = [[0, 1]]; L = Math.max(0.08, Math.min(0.92, L));
  ev.forEach((b, i) => {
    const z = i + 1 < ev.length ? ev[i + 1] : Math.min(n, b + (i ? b - ev[i - 1] : 1)), d = z - b, lo = 1 - s; if (d < 0.02) return;
    if (kind === 'ramp') { const hi = Math.min(FASTEST, Math.max(lo, 2 * (1 - lo * (1 - L)) / L - lo)); q.push([b, hi], [b + L * d, lo], [z, lo]); }
    else if (kind === 'skip') { const v = 2 + (FASTEST - 2) * L, wide = Math.min(d * 0.9, s * d / (v - 1)); q.push([b, v], [b + wide, v], [b + wide, 1], [z, 1]); }
    else { const c = Math.min(FASTEST, (1 - lo * L) / (1 - L)); q.push([b, lo], [b + L * d, lo], [b + L * d, c], [z, c]); }
  });
  q.push([q[q.length - 1][0], 1]);
  return { points: q.map(([b, v]) => ({ b, v })), smooth: kind === 'ramp' };
}

/* Ready-made curves for a clip n beats long whose first whole beat lies `on` beats in; mid = where the drop comes. The faster and slower parts even out. */
export const CURVES = [
  ['Normal', () => null],
  ['Half speed', () => [[0, 0.5]]],
  ['Double', () => [[0, 2]]],
  ['Drop', (n, on, m) => { return [[0, 1], [Math.max(0, m - Math.min(2, m * 0.8)), 1.2], [m - 0.05, 4], [m, 0.35], [Math.min(n, m + 1.5), 0.35], [Math.max(n, m + 2), 1]]; }],
  ['Freeze', (n, on, m) => { const z = Math.min(n, m + 1); return [[0, 1], [m, 1], [m, 0], [z, 0], [z, 1]]; }],
  ['Pulse', (n, on) => { const q = []; for (let b = on > 0.01 ? on - 1 : on; b < n - 0.01 && q.length < 400; b += 1) q.push([b, 1.9], [b + 1, 0.2]); return q; }],
  ['Speed up', (n) => [[0, 0.4], [n, 2.2]]],
  ['Slow down', (n) => [[0, 2.2], [n, 0.4]]]
];
export const curveOf = (k, n, on, mid = Math.max(0, Math.round((n - on) / 2)) + on) => { const q = CURVES[k][1](n, on, mid); let at = -Infinity; return q && { points: q.map(([b, v]) => ({ b: (at = Math.max(at, b)), v })), smooth: true }; };
