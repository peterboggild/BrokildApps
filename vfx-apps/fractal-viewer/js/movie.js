/* The movie as arithmetic: keyframes in, the fractal at any place between them out. Nothing is drawn here. */
import * as M_ from '../syn/vendor/fractal/formulas.js';
import { make, emptyLook, filtersOf, setFilters } from '../syn/js/effects.js';
import { mixBg, cleanBg } from './sky.js';
const Formulas = M_.default || globalThis.FVFormulas, TAU = 2 * Math.PI, clone = (x) => structuredClone(x);
const filled = (o) => { const s = Formulas.get(o.shape); o.p = { ...Formulas.defaults(s.id), ...o.p }; o.iter ??= s.iter.def; return o; };

const DEG = Math.PI / 180, lin = (a, b, x) => a + (b - a) * x;
/* Where the eye is and which way it looks. dir points from what it looks at, back to the eye; D is how far that is. */
export function pose(f) {
  const c = f.scene.camera, y = (c.yaw + f.angle) * DEG, p = Math.min(89.5, Math.max(-89.5, c.pitch + f.tilt)) * DEG, D = Math.max(0.02, c.dist * 2 ** ((0.5 - f.near) * 4));
  const dir = [Math.sin(y) * Math.cos(p), Math.sin(p), Math.cos(y) * Math.cos(p)]; return { eye: [c.tx + dir[0] * D, c.ty + dir[1] * D, c.tz + dir[2] * D], dir, D };
}
/* Put the eye somewhere without turning it. */
export function setEye(f, eye) { const { dir, D } = pose(f), c = f.scene.camera; [c.tx, c.ty, c.tz] = eye.map((v, i) => v - dir[i] * D); }
/* Whether the eye has been flown away from the shape's own place. */
export const flown = (f) => Math.abs(f.scene.camera.dist - Formulas.get(f.shape).camera.dist) > 1e-6;

/* What is seen at this moment, as a keyframe: the motion of its own (orbit, sway, fly and so on) is written into the camera, which then
   stands still, so that the path between two keyframes is the movie's alone. m: { f, beats, x, look, finish, bg } */
export function keyOf(m) {
  const { more = {}, ...f } = clone(m.f), c = f.scene.camera, bars = m.beats / 4, pace = Math.min(1, m.f.pace), phase = more.pace || 0;
  if (f.move === 'orbit') f.angle += phase * 45;
  if (f.move === 'sway') { f.angle += Math.sin(TAU * bars / 8) * 60 * pace; f.tilt += Math.sin(TAU * bars / 16) * 20 * pace; }
  if (f.move === 'in' || f.move === 'out') f.near += pace * 0.75 * (f.move === 'in' ? m.x : 1 - m.x);
  if (f.move === 'fly') { const a = (c.yaw + f.angle) * Math.PI / 180, d = phase * Formulas.get(f.shape).size; c.tx -= Math.sin(a) * d; c.tz -= Math.cos(a) * d; }
  f.angle = ((f.angle + 180) % 360 + 360) % 360 - 180;
  f.scene.look.palOffset += (more.flow || 0) / 8;
  f.move = 'still'; f.pace = 0; f.flow = 0; f.kick = 'off'; filled(f); if (f.b) filled(f.b);
  f.scene.look.palette.stops.sort((a, b) => a.p - b.p);
  return { f, beats: m.beats, look: clone(m.look), finish: clone(m.finish), bg: cleanBg(m.bg) };
}

const HEX = /^#[0-9a-f]{6}$/i, AROUND = /^(angle|hue|b\.turn|scene\.camera\.(roll|yaw)|scene\.look\.sunAz)$/, OWN = /^(p|b|iter|shape)(\.|$)/;
/* All numbers of a fractal by their path; a colour is three. What is neither goes in `kind`: between two of different kinds nothing in between exists.
   Own: what belongs to the shape itself. */
function flat(f) {
  const n = new Map(), kind = [], own = [];
  const walk = (x, at) => {
    if (typeof x === 'number') { n.set(at, x); if (/^scene\.space\.(repeat|bound)$/.test(at)) kind.push(at + (x > 0)); } // 0 is "off" there, not a small one
    else if (typeof x === 'string' && HEX.test(x)) for (let i = 0; i < 3; i += 1) n.set(`${at}#${i}`, parseInt(x.slice(1 + 2 * i, 3 + 2 * i), 16));
    else if (x && typeof x === 'object') { for (const k of Object.keys(x).sort()) if (at || k !== 'colours') walk(x[k], at ? `${at}.${k}` : k); }
    else (OWN.test(at) ? own : kind).push(at + '=' + x);
  };
  walk(f, ''); return { n, kind: kind.join(), own: own.join() };
}
const get = (f, path) => path.split('.').reduce((o, k) => o[k], f);
function put(f, path, v) { const parts = path.split('.'), last = parts.pop(); parts.reduce((o, k) => o[k], f)[last] = v; }
function set(f, path, y) {
  const k = path.indexOf('#'); if (k < 0) { put(f, path, /(^|\.)iter$/.test(path) ? Math.round(y) : y); return; }
  const c = path.slice(0, k), was = get(f, c), n = Number(path[k + 1]);
  put(f, c, was.slice(0, 1 + 2 * n) + Math.min(255, Math.max(0, Math.round(y))).toString(16).padStart(2, '0') + was.slice(3 + 2 * n));
}
const ease = (x) => x * x * (3 - 2 * x);
/* Slopes that never carry a line past the keyframes it goes between: the camera is not thrown into the shape. still(j): it comes to rest there. */
const slopes = (v, still) => { const d = v.slice(1).map((x, j) => x - v[j]); return v.map((_, j) => (still(j) || d[j - 1] * d[j] <= 0 ? 0 : 2 * d[j - 1] * d[j] / (d[j - 1] + d[j]))); };
const curve = (v, m, i, x) => { const x2 = x * x, x3 = x2 * x; return (2 * x3 - 3 * x2 + 1) * v[i] + (x3 - 2 * x2 + x) * m[i] + (3 * x2 - 2 * x3) * v[i + 1] + (x3 - x2) * m[i + 1]; };

export function prepare(keys) {
  const most = Math.max(...keys.map((k) => k.f.scene.look.palette.stops.length));
  const fs = keys.map((k) => { const f = clone(k.f), s = f.scene.look.palette.stops; while (s.length < most) s.push({ ...s[s.length - 1] }); return f; }), flats = fs.map(flat), last = keys.length - 1;
  // same: every number goes from one to the next. morph: one shape turns into another. dissolve: the picture of one fades into that of the other.
  const how = flats.slice(1).map((b, i) => { const a = flats[i]; return a.kind !== b.kind ? 'dissolve' : a.own === b.own ? 'same' : !fs[i].b && !fs[i + 1].b ? 'morph' : 'dissolve'; });
  // flown to another place: the eye itself goes straight there. Otherwise it goes round what it looks at.
  const poses = fs.map(pose), T = fs.map((f) => { const c = f.scene.camera; return [c.tx, c.ty, c.tz]; }), away = fs.map(flown);
  const fly = how.map((_, i) => (away[i] || away[i + 1]) && Math.hypot(...T[i].map((v, k) => v - T[i + 1][k])) > 1e-5);
  const paths = new Map(), all = [...flats.reduce((s, f) => { for (const k of f.n.keys()) s.add(k); return s; }, new Set())];
  for (const path of all) {
    const v = []; for (let j = 0; j <= last; j += 1) { let x = flats[j].n.get(path); if (x === undefined) x = NaN; else if (AROUND.test(path) && v.length && !Number.isNaN(v[j - 1])) x += 360 * Math.round((v[j - 1] - x) / 360); v.push(x); }
    const own = OWN.test(path); paths.set(path, { v, own, m: slopes(v, (j) => j === 0 || j === last || Number.isNaN(v[j - 1]) || Number.isNaN(v[j + 1]) || Number.isNaN(v[j]) || (own && (how[j - 1] !== 'same' || how[j] !== 'same'))) });
  }
  const eye = [0, 1, 2].map((k) => { const v = poses.map((q) => q.eye[k]); return { v, m: slopes(v, (j) => j === 0 || j === last || !fly[j - 1] || !fly[j]) }; });
  return { keys, fs, how, fly, paths, eye };
}
const mixP = (a, b, x) => Object.fromEntries(Object.keys(a).map((k) => [k, a[k] + ((b[k] ?? a[k]) - a[k]) * x]));
/* One effect on the way to another: the same one changes its settings, another goes out and the new one comes in. */
function mixEffect(a, b, x) {
  if (a && b && a.id === b.id) return { ...a, area: a.area || b.area, p: mixP(a.p, b.p, x), strength: a.strength + (b.strength - a.strength) * x };
  return null;
}
function mixLook(a, b, x) {
  if (x <= 0) return a; if (x >= 1) return b;
  const out = emptyLook(); out.amount = a.amount + (b.amount - a.amount) * x;
  if (a.colour || b.colour) out.colour = mixEffect(a.colour || make('colour'), b.colour || make('colour'), x);
  if (a.filter || b.filter) out.filter = mixEffect(a.filter, b.filter, x) || (x < 0.5 ? a.filter && { ...a.filter, strength: a.filter.strength * (b.filter ? 1 - 2 * x : 1 - x) } : null)
    || (b.filter ? { ...b.filter, strength: b.filter.strength * (a.filter ? Math.max(0, 2 * x - 1) : x) } : a.filter && { ...a.filter, strength: a.filter.strength * (1 - x) });
  if (a.more || b.more) { // several filters: the same ones change their settings, the others go out and come in
    const A = filtersOf(a), B = filtersOf(b), all = A.map((e) => { const o = B.find((q) => q.id === e.id); return o ? mixEffect(e, o, x) : { ...e, strength: e.strength * (1 - x) }; });
    for (const e of B) if (!A.some((q) => q.id === e.id)) all.push({ ...e, strength: e.strength * x }); setFilters(out, all);
  }
  out.fx = a.fx.map((e) => { const o = b.fx.find((q) => q.id === e.id); return o ? mixEffect(e, o, x) : { ...e, strength: e.strength * (1 - x) }; });
  for (const e of b.fx) if (!a.fx.some((q) => q.id === e.id)) out.fx.push({ ...e, strength: e.strength * x });
  return out;
}
/* The movie at `pos`: 0 is the first keyframe, 1 the second, 1.5 half way to the third. g and mix: the fractal it is on the way to, when they
   cannot be one; morph: the two as one shape in between. */
export function at(movie, pos, smooth = true) {
  const { keys, fs, how, fly, paths, eye } = movie, last = keys.length - 1, p = Math.min(last, Math.max(0, pos)), i = Math.min(Math.max(0, last - 1), Math.floor(p)), x = p - i;
  const A = keys[i], B = keys[Math.min(last, i + 1)], e = smooth ? ease(x) : x;
  const rest = { beats: lin(A.beats, B.beats, e), x: 0, look: mixLook(A.look, B.look, e), finish: mixEffect(A.finish, B.finish, e) || A.finish, bg: mixBg(A.bg, B.bg, e) };
  if (x <= 0) return { f: fs[i], ...rest };
  if (x >= 1) return { f: fs[i + 1], ...rest };
  const same = how[i] === 'same', two = same ? [clone(fs[i])] : [clone(fs[i]), clone(fs[i + 1])];
  for (const [path, { v, m, own }] of paths) {
    if (v[i] === v[i + 1] || Number.isNaN(v[i]) || Number.isNaN(v[i + 1]) || (own && !same)) continue;
    const y = smooth ? curve(v, m, i, x) : lin(v[i], v[i + 1], x); for (const f of two) set(f, path, y);
  }
  if (fly[i]) { const to = eye.map(({ v, m }) => (smooth ? curve(v, m, i, x) : lin(v[i], v[i + 1], x))); for (const f of two) setEye(f, to); }
  if (same) return { f: two[0], ...rest };
  const [f, g] = two; if (how[i] === 'dissolve') return { f, g, mix: e, ...rest };
  const sa = Formulas.get(f.shape).size, sb = Formulas.get(g.shape).size;
  const b = { shape: g.shape, p: g.p, iter: g.iter, how: 'between', tile: 'once', amount: e, fat: 0, size: 0.5 + Math.log2(sb / sa) / 6, turn: 0, x: 0, y: 0, z: 0, tint: 0 };
  return { f, g, mix: e, morph: { ...clone(f), b }, ...rest };
}
/* The breathing of the movie: the shape's own measures swing while it plays, on a clock that runs from the first frame and is laid over the
   keyframes. depth 0: none. pace: seconds for one breath of the first measure (the others are slower, each at a pace of its own). mode:
   'steady' never stops, 'ladder' goes slow, fast, slow, fast (one of each in `step` seconds), 'pulse' swells and comes to rest every `step`
   seconds, each time another way. count: how many measures swing. All are at rest at the start. */
export const BREATH = { depth: 0, mode: 'steady', pace: 16, step: 4, count: 3 }, MODES = [['steady', 'Steady'], ['ladder', 'Ladder'], ['pulse', 'Pulse']];
export function cleanBreath(b) {
  const o = { ...BREATH }, ok = (v, lo, hi) => typeof v === 'number' && Number.isFinite(v) && v >= lo && v <= hi; if (!b || typeof b !== 'object') return o;
  if (ok(b.depth, 0, 1)) o.depth = b.depth; if (ok(b.pace, 1, 240)) o.pace = b.pace; if (ok(b.step, 0.25, 120)) o.step = b.step;
  if (ok(b.count, 1, 6)) o.count = Math.round(b.count); if (MODES.some(([m]) => m === b.mode)) o.mode = b.mode; return o;
}
function swing(b, t, i) {
  if (b.mode === 'pulse') { const n = Math.floor(t / b.step), v = Math.cos(TAU * (n * 0.618 * (i + 1) + i / 3)); return Math.sin(Math.PI * (t / b.step - n)) ** 2 * Math.sign(v || 1) * (0.55 + 0.45 * Math.abs(v)); }
  const w = b.mode === 'ladder' ? t - 0.85 * b.step / TAU * Math.sin(TAU * t / b.step) : t;
  return (i % 2 ? -1 : 1) * Math.sin(TAU * w / (b.pace * (1 + 0.375 * i)));
}
function sway(o, b, t) {
  if (!o) return o; const s = Formulas.get(o.shape), p = { ...Formulas.defaults(s.id), ...o.p };
  s.params.filter((q) => q.calm && q.step < 1).slice(-b.count).forEach((q, i) => { p[q.key] = Math.min(q.max, Math.max(q.min, p[q.key] + (q.calm[1] - q.calm[0]) / 2 * 0.9 * b.depth * swing(b, t, i))); });
  return { ...o, p, ...(o.b ? { b: sway(o.b, b, t) } : {}) };
}
/* A moment of the movie (from `at`), `t` seconds in, breathing. */
export function breathed(m, t, b) {
  if (!b || !(b.depth > 0)) return m; const out = { ...m, f: sway(m.f, b, t) };
  if (m.g) out.g = sway(m.g, b, t); if (m.morph) out.morph = sway(m.morph, b, t); return out;
}
/* `between` frames from one keyframe to the next. */
export const framesIn = (count, between) => (count < 2 ? 0 : (count - 1) * between + 1);
