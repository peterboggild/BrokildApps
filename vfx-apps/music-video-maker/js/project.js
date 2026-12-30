/* A project as data: what is written down, and a careful reading of what comes back.
   A project file may come from anywhere, so nothing in it is trusted: every value is checked. */
import { newProject, setPlace, newOver, settle, LANES, MIN_CLIP, LOUDEST } from './timeline.js';
import { EFFECTS, cleanLook } from './effects.js';
import { FASTEST } from './speed.js';
import { BLENDS, FONTS } from './layers.js';
import { FRACTAL, cleanFractal } from './fractal.js';

const num = (v, d, lo = -Infinity, hi = Infinity) => (typeof v === 'number' && Number.isFinite(v) ? Math.min(hi, Math.max(lo, v)) : d);
const one = (v, list, d) => (list.includes(v) ? v : d);
const text = (v, d, n) => (typeof v === 'string' ? v.slice(0, n) : d);
const arr = (v, n = 5000) => (Array.isArray(v) ? v.slice(0, n) : []);
const colour = (v, d) => (typeof v === 'string' && /^#[0-9a-f]{6}$/i.test(v) ? v : d);

/* x: a project from storage or a file; have: the ids of the materials that came with it */
export function cleanProject(x, have) {
  x = x && typeof x === 'object' ? x : {};
  const p = newProject(), s = x.song && typeof x.song === 'object' ? x.song : {}, ids = new Set();
  let top = 0;
  const id = (v) => { let n = Number.isInteger(v) && v > 0 && v < 1e9 && !ids.has(v) ? v : 0; if (!n) { n = Math.max(top, ...ids) + 1; } ids.add(n); top = Math.max(top, n); return n; };
  const look = (l) => (l && typeof l === 'object' ? cleanLook(l) : null);
  p.canvas = one(x.canvas, ['9:16', '16:9', '1:1', '4:5'], p.canvas); p.fit = one(x.fit, ['fill', 'fit', 'blur'], p.fit);
  p.ripple = one(x.ripple, ['off', 'bars', 'free'], p.ripple); p.snap = one(x.snap, ['auto', 'beat', 'bar', 'hit', 'off'], p.snap); p.triplets = x.triplets === true;
  Object.assign(p.song, { bpm: num(s.bpm, 120, 30, 300), offset: num(s.offset, 0, -1e4, 1e5), barShift: num(s.barShift, 0, -1e5, 1e5), start: num(s.start, 0, 0, 1e5), hits: arr(s.hits, 1e5).filter((h) => typeof h === 'number' && Number.isFinite(h)) });
  const meters = arr(s.meters, 500).filter((m) => m && Number.isInteger(m.bar) && m.bar >= 0 && Number.isInteger(m.num) && m.num > 0 && m.num < 33 && [2, 4, 8, 16].includes(m.den)).map(({ bar, num: n, den }) => ({ bar, num: n, den })).sort((a, b) => a.bar - b.bar).filter((m, i, a) => !i || m.bar !== a[i - 1].bar);
  if (meters.length && meters[0].bar === 0) p.song.meters = meters;
  const curve = (s) => { const q = arr(s && s.points, 1000).filter((x) => x && typeof x === 'object').map((x) => ({ b: num(x.b, 0, -1e5, 1e5), v: num(x.v, 1, 0, FASTEST) })).sort((a, b) => a.b - b.b); return q.length ? { speed: { points: q, smooth: s.smooth !== false } } : {}; };
  const footage = (c) => { const len = num(c.len, 0.5, 0.05, 1e6); return { asset: c.asset, in: num(c.in, 0, 0, Math.max(0, len - 0.05)), len, ...curve(c.speed) }; };
  const mark = (c) => { const v = num(c.mark, 0, -1e6, 1e6); return v ? { mark: v } : {}; };
  const volume = (c) => { const v = num(c.level, 1, 0, LOUDEST); return { ...(c.sound === true ? { sound: true } : {}), ...(v !== 1 ? { level: v } : {}) }; };
  if (num(x.songLevel, 1, 0, LOUDEST) !== 1) p.songLevel = num(x.songLevel, 1, 0, LOUDEST);
  if (x.songOff === true) p.songOff = true;
  let last = 0;
  arr(x.clips).forEach((c, i) => {
    const own = !!c && c.asset === FRACTAL;
    if (!c || (!own && !have.has(c.asset))) return;
    const gap = num(c.gap, 0, 0, 1e5);
    p.clips.push({ id: id(c.id), ...footage(c), ...(own ? { fractal: cleanFractal(c.fractal) } : {}), look: look(c.look), ...mark(c), ...(gap > 1e-6 ? { gap } : {}), ...volume(c), ...(['in', 'out'].includes(c.move) ? { move: c.move } : {}), ...(num(c.opacity, 1, 0, 1) < 1 ? { opacity: num(c.opacity, 1, 0, 1) } : {}) });
    if (c.place && typeof c.place === 'object') setPlace(p.clips[p.clips.length - 1], { x: num(c.place.x, 0, -2, 2), y: num(c.place.y, 0, -2, 2), scale: num(c.place.scale, 1, 0.05, 8), turn: num(c.place.turn, 0, -360, 360) });
    last = num(arr(x.cuts)[i], last + gap + 2, last + gap + MIN_CLIP, 2e5); p.cuts.push(last);
    if (p.clips.length > 1) { const t = arr(x.trans)[i - 1] || {}, known = typeof t.type === 'string' && Object.hasOwn(EFFECTS, t.type) && EFFECTS[t.type].kind === 'transition'; p.trans.push({ type: known ? t.type : 'cut', beats: num(t.beats, 1, 0.01, 16), ...(t.lock === true ? { lock: true } : {}) }); }
  });
  for (const o of arr(x.over, 1000)) {
    if (!o || !['video', 'photo', 'fractal', 'text', 'fx'].includes(o.kind) || (!['text', 'fx', FRACTAL].includes(o.kind) && !have.has(o.asset))) continue;
    const start = num(o.start, 0, 0, 1e5), t = o.text && typeof o.text === 'object' ? o.text : {}, still = o.kind !== 'video';
    const n = newOver({
      id: id(o.id), kind: o.kind, ...(still ? { asset: ['text', 'fx'].includes(o.kind) ? null : o.kind === FRACTAL ? FRACTAL : o.asset } : footage(o)), look: look(o.look), ...mark(o), ...(still ? {} : volume(o)), lane: num(o.lane, 0, 0, LANES - 1) | 0, start, end: num(o.end, start + 1, start + MIN_CLIP / 2, 1e5),
      x: num(o.x, 0, -2, 2), y: num(o.y, 0, -2, 2), scale: num(o.scale, 1, 0.05, 8), turn: num(o.turn, 0, -360, 360), opacity: num(o.opacity, 1, 0, 1),
      blend: one(o.blend, BLENDS.map(([b]) => b), 'normal'), fadeIn: num(o.fadeIn, 0, 0, 64), fadeOut: num(o.fadeOut, 0, 0, 64), clear: o.clear === true && o.kind !== 'fx'
    });
    if (o.kind === FRACTAL) Object.assign(n, { fractal: cleanFractal(o.fractal), len: 1e6, in: typeof o.in === 'number' && o.in >= 1 && o.in < 1e6 - 1 ? o.in : 5e5 }); // its markers count from there
    if (o.kind === 'text') n.text = { say: text(t.say, '', 300), font: Object.hasOwn(FONTS, t.font) ? t.font : 'clean', colour: colour(t.colour, '#ffffff'), outline: t.outline === true, box: colour(t.box, '') };
    if (!p.over.some((q) => q.lane === n.lane && q.start < n.end - 1e-6 && q.end > n.start + 1e-6)) p.over.push(n);
  }
  p.look = look(x.look) || p.look; p.finish = x.finish && typeof x.finish === 'object' ? cleanLook({ colour: x.finish }).colour : null;
  settle(p);
  return p;
}

/* The materials a project uses. A fractal needs none. */
export const usedBy = (p) => new Set([...p.clips, ...p.over].map((c) => c.asset).filter((a) => a && a !== FRACTAL));
export const topId = (p) => Math.max(0, ...p.clips.map((c) => c.id), ...p.over.map((o) => o.id));
