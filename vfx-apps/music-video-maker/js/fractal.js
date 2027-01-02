/* Fractals as clips: a picture that needs no file and is worked out from the time in the song.
   The shapes, colours and light are those of Fractal Video (vendor/fractal is a plain copy of its four files without a screen);
   here is only what a clip needs: a handful of settings, how they move with the music, and the shader that draws them. */
import * as F_ from '../vendor/fractal/formulas.js';
import * as P_ from '../vendor/fractal/palettes.js';
import * as S_ from '../vendor/fractal/schema.js';
import * as E_ from '../vendor/fractal/evaluator.js';

const G = globalThis, Formulas = F_.default || G.FVFormulas, Palettes = P_.default || G.FVPalettes, Schema = S_.default || G.FVSchema, Evaluator = E_.default || G.FVEvaluator;

/* Every fractal clip has this for its material: nothing to load, keep, lose or save. */
export const FRACTAL = 'fractal';
function fractalAsset() {
  const c = document.createElement('canvas'); c.width = c.height = 2;
  return { id: FRACTAL, name: 'Fractal', photo: c, thumb: c, w: 1, h: 1, first: 0, duration: 1e6, size: 0, codec: FRACTAL, kept: true, ref: true };
}

/* An empty shelf of materials. The fractals' own is always there, but is not counted among what the project brought. */
export const newShelf = () => Object.create({ [FRACTAL]: fractalAsset() });

export const SHAPES = Formulas.grouped().map(({ formula: f, group }) => ({ id: f.id, name: f.name, group }));
export const COLOURS = Schema.LOOK_PRESETS.map((l) => ({ id: l.id, name: l.name }));
/* The colours a shape has on its small picture, and is given until others are chosen. */
const WORN = { mandelbulb: 'doomsday', mandelbox: 'rustteal', amazingBox: 'golden', kaleidoscopic: 'neon', hybrid: 'aurora', julia: 'deepsea', apollonian: 'nocturne', sierpinski: 'golden', fractalSkyline: 'nocturne', cityWorld: 'nocturne', highWorld: 'aurora', machineWorld: 'bunker', moonWorld: 'noir', hollowWorld: 'ember', brokenWorld: 'rustteal', icosahedral: 'hellfire', kifsMenger: 'nocturne' },
  WORN_BY = { Architecture: ['nocturne', 'rustteal', 'deepsea'], Machines: ['bunker', 'rustteal', 'doomsday'], Landscapes: ['wasteland', 'nuclearwinter', 'arctic'], Nature: ['aurora', 'ember', 'pastel'], Mixed: ['neon', 'infrared', 'golden'], Planets: ['nocturne', 'aurora', 'ember'] };
export const wornBy = (id) => { const i = SHAPES.findIndex((s) => s.id === id); return WORN[id] || WORN_BY[SHAPES[i].group][i % 3]; };
/* Pairs that go well together, ready made. */
export const COMBOS = [
  ['City Planet', { shape: 'mandelbulb', colours: 'nocturne', b: { shape: 'skyline', how: 'raise', size: 0.2, tile: 'once', amount: 0.8, y: 0.0 } }],
  ['Temple Tree', { shape: 'ziggurat', colours: 'aurora', b: { shape: 'tree', how: 'melt', size: 0.4, tile: 'once', amount: 0.25, y: 0.27 } }],
  ['Clockwork Moons', { shape: 'apollonian', colours: 'ember', b: { shape: 'clockwork', how: 'raise', size: 0.2, tile: 'all', amount: 0.6 } }],
  ['Cube City', { shape: 'kifsMenger', colours: 'bunker', b: { shape: 'skyline', how: 'raise', size: 0.3, tile: 'once', amount: 0.85, tint: 0.5 } }],
  ['Desert Pyramids', { shape: 'ridges', colours: 'wasteland', b: { shape: 'octahedra', how: 'melt', size: 0.3, tile: 'field', amount: 0.2, y: 0.12 }, move: 'fly' }],
  ['Eaten Cube', { shape: 'kifsMenger', colours: 'nocturne', b: { shape: 'mandelbulb', how: 'shared', size: 0.6, tile: 'once' } }],
  ['Neon Shell', { shape: 'julia', colours: 'neon', b: { shape: 'hyperbolic', how: 'raise', size: 0.3, tile: 'all', amount: 0.55 } }],
  ['Alien Reactor', { shape: 'reactor', colours: 'infrared', b: { shape: 'kaliBox', how: 'raise', size: 0.3, tile: 'all', amount: 0.6 } }],
  ['Cracked Planet', { shape: 'mandelbulb', colours: 'doomsday', b: { shape: 'greeble', how: 'raise', size: 0.25, tile: 'all', amount: 0.6 } }],
  ['Burning Tree', { shape: 'tree', colours: 'hellfire', b: { shape: 'neuron', how: 'between', size: 0.5, tile: 'once', amount: 0.45 } }],
  ['Buried City', { shape: 'terrain', colours: 'wasteland', b: { shape: 'skyline', how: 'raise', size: 0.33, tile: 'once', amount: 0.95, y: -0.05 }, move: 'fly' }],
  ['Frozen City', { shape: 'skyline', colours: 'arctic', b: { shape: 'ridges', how: 'melt', size: 0.55, tile: 'once', amount: 0.35, y: 0.2 }, move: 'fly' }],
  ['Eroded City', { shape: 'skyline', colours: 'wasteland', b: { shape: 'terrain', how: 'between', size: 0.5, tile: 'once', amount: 0.35 }, move: 'fly' }],
  ['Broken Clockwork', { shape: 'clockwork', colours: 'rustteal', b: { shape: 'kifsMenger', how: 'cut', size: 0.45, tile: 'once', turn: 30 } }]
];
export const comboOf = (f) => (f.b ? COMBOS.findIndex(([, c]) => c.shape === f.shape && c.b.shape === f.b.shape && c.b.how === f.b.how) : -1);
export const calledShape = (id) => Formulas.get(id).name, shapeName = (f) => (comboOf(f) >= 0 ? COMBOS[comboOf(f)][0] : f.b ? `${calledShape(f.shape)} + ${calledShape(f.b.shape)}` : calledShape(f.shape));
export const MOVES = [['orbit', 'Orbit'], ['sway', 'Sway'], ['in', 'In'], ['out', 'Out'], ['fly', 'Fly'], ['still', 'Still']];
/* Flying needs a landscape without an end; a single thing would soon be behind the camera. */
/* A planet is flown round, near the ground. */
const wide = (id) => !!Formulas.get(id).planet || endlessLand(id), endlessLand = (id) => { const s = Formulas.get(id); return !!s.unbounded && ['skyline', 'fractalSkyline', 'pistons', 'terrain', 'kaliPlain', 'ridges', 'amazingSurf'].includes(s.id); };
/* A planet can be come down to; how high above its ground the camera is now decides how far a drag turns it. */
export const isPlanet = (f) => !!f && !f.scene && !!Formulas.get(f.shape).planet;
export const heightOf = (f) => 2.1 * 2 ** ((0.5 - f.near) * (f.near > 0.5 ? 13 : 4) - 6.5 * f.land);
export const canFly = (f) => wide(f.shape);

/* How it answers the music, ready made: [name, { how far it jumps closer, lights up, gives, how far its colours jump, how long a kick lasts }] */
export const FEELS = [['Calm', { zoom: 0.08, flash: 0.1, bend: 0.1, shift: 0, last: 0.8 }], ['Pulse', { zoom: 0.3, flash: 0.2, bend: 0.25, shift: 0, last: 0.5 }], ['Punch', { zoom: 0.6, flash: 0.45, bend: 0.3, shift: 0.15, last: 0.3 }], ['Wild', { zoom: 0.9, flash: 0.7, bend: 0.8, shift: 0.5, last: 0.5 }]];
/* All settings with what they are to begin with: [value, least, most]. A half is "as it is made". */
const NUM = {
  morph: [0.25, 0, 1], pace: [0.5, 0, 2], last: [0.5, 0, 1], near: [0.5, 0, 1], land: [0, 0, 1], tilt: [0, -90, 90], angle: [0, -180, 180],
  hue: [0, -180, 180], glow: [0.5, 0, 1], haze: [0.5, 0, 1], light: [0.5, 0, 1], flow: [0.15, 0, 1],
  zoom: [0.3, 0, 1], flash: [0.2, 0, 1], bend: [0.25, 0, 1], shift: [0, 0, 1]
};
/* A second shape, B, in f.b: { shape, p, iter, how, tile and these }. A is the fractal as it always was: its size, camera, colours and light count for both. */
const WITH = { amount: [0.5, 0, 1], fat: [0, 0, 1], size: [0.5, 0, 1], turn: [0, -180, 180], x: [0, -8, 8], y: [0, -8, 8], z: [0, -8, 8], /* 1 is one and a half sizes of A; up to 1 was all there was before 0.54 */ tint: [0.3, 0, 1] };
/* How the two are put together: [id, name, what "amount" is called] */
export const HOWS = [['melt', 'Melt', 'Softness'], ['cut', 'Cut out', 'Soft edge'], ['carve', 'Carve', 'Depth'], ['raise', 'Raise', 'Height'], ['shared', 'Shared', 'Soft edge'], ['between', 'Between', 'From A to B'], ['beside', 'Side by side', '']]; // the last has nothing to set: each shape stays as it is
/* Where B is: in one place, side by side over the ground, or in all directions */
export const TILES = [['once', 'Once'], ['field', 'In a field'], ['all', 'Everywhere']];
export const endless = (f) => !!Formulas.get(f.b.shape).unbounded;
/* Every setting can change over time (key markers) and move with the music. Its id is its name above, 'iter', or 'p:' and a setting of the shape; with 'b:' before it, it is B's.
   keys: { id: { how: smooth|straight|jump, at: [[source second, value]] } }: they belong to the picture as footage does, so cutting, trimming and moving a
   clip leaves them where they are in it. mod: { id: { src, by (-1 to 1 of the slider's length), slow } } */
export const SOUNDS = ['loud', 'bass', 'mid', 'high'], SOURCES = ['bar', 'beat', 'hit', ...SOUNDS], START = 5e5;
/* An effect or a look (js/effects.js) moves by the same rules: it has no shape, and all its settings go from 0 to 1. */
export function rangeOf(f, id) {
  if (!f.shape) return id === (f.p ? 'strength' : 'amount') || (f.p && Object.hasOwn(f.p, id)) ? [0, 1] : null;
  if (id.startsWith('b:')) { const k = id.slice(2); return !f.b ? null : Object.hasOwn(WITH, k) ? WITH[k].slice(1) : /^(iter$|p:)/.test(k) ? rangeOf(f.b, k) : null; }
  if (NUM[id]) return NUM[id].slice(1);
  const s = Formulas.get(f.shape); if (id === 'iter') return [s.iter.min, Math.min(s.iter.max, s.iter.def + 4)];
  const p = id.startsWith('p:') && s.params.find((q) => q.key === id.slice(2)); return p ? reachOf(p) : null;
}
const own = (f, id) => (f.shape && id.startsWith('b:') ? [f.b, id.slice(2)] : null);
const wholeOf = (f, id) => !!f.shape && (id === 'iter' || (id.startsWith('p:') && Formulas.get(f.shape).params.find((q) => q.key === id.slice(2))?.step >= 1));
export function baseOf(f, id) { const b = own(f, id); if (b) return Object.hasOwn(WITH, b[1]) ? b[0][b[1]] : baseOf(...b); if (!f.shape) return f.p && Object.hasOwn(f.p, id) ? f.p[id] : f[id]; if (NUM[id]) return f[id]; const s = Formulas.get(f.shape); return id === 'iter' ? f.iter ?? s.iter.def : f.p[id.slice(2)] ?? s.params.find((q) => q.key === id.slice(2)).def; }
export function setBase(f, id, v) { const b = own(f, id); if (b) { if (Object.hasOwn(WITH, b[1])) b[0][b[1]] = v; else setBase(...b, v); return; } if (!f.shape) { if (f.p && Object.hasOwn(f.p, id)) f.p[id] = v; else f[id] = v; return; } if (wholeOf(f, id)) v = Math.round(v); if (NUM[id]) f[id] = v; else if (id === 'iter') f.iter = v; else f.p[id.slice(2)] = v; }
const tidy = (o, k) => { if (o[k] && !Object.keys(o[k]).length) delete o[k]; };
/* Give a setting these markers; none = it stands still again, where the last one left it. */
export function setKeys(f, id, at, how) {
  const old = f.keys && f.keys[id];
  if (!at.length) { if (old) { if (old.at.length) { const v = old.at[old.at.length - 1][1]; setBase(f, id, id === 'angle' ? ((v + 180) % 360 + 360) % 360 - 180 : v); } delete f.keys[id]; tidy(f, 'keys'); } return; }
  (f.keys ||= {})[id] = { how: how || (old && old.how) || 'smooth', at: at.map((k) => [...k]).sort((a, b) => a[0] - b[0]) };
}
export function setMod(f, id, m) { if (m && m.src !== 'off') (f.mod ||= {})[id] = m; else if (f.mod) { delete f.mod[id]; tidy(f, 'mod'); } }
/* Without what belongs to the settings of its shape, for when it becomes another. */
export function loose(f, of = /^p:|^iter$/) { const g = { ...f }; for (const k of ['keys', 'mod']) if (g[k]) { g[k] = Object.fromEntries(Object.entries(g[k]).filter(([id]) => !of.test(id))); tidy(g, k); } return g; }
/* With another B, or with none. */
export function withB(f, shape) {
  if (!shape) { const g = loose(f, /^b:/); delete g.b; return g; }
  const g = loose(f, /^b:(p:|iter$)/), far = !!Formulas.get(f.shape).unbounded;
  return { ...g, b: f.b ? { ...f.b, shape, p: {}, iter: undefined } : { shape, p: {}, how: far ? 'raise' : 'melt', tile: far ? 'all' : 'once', size: far ? 0.35 : 0.5 } };
}
/* A becomes B and B becomes A: what moves in them goes along, and they keep their sizes beside each other. */
export function swapped(f) {
  const other = (v) => Math.round((1 - v) * 1e6) / 1e6, { shape, p, iter, how, tile, ...rest } = f.b, g = { ...f, shape, p, iter, b: { ...rest, how, tile, shape: f.shape, p: f.p, iter: f.iter, size: other(f.b.size), turn: 0 - f.b.turn, x: 0 - f.b.x, y: 0 - f.b.y, z: 0 - f.b.z, amount: how === 'between' ? other(f.b.amount) : f.b.amount } };
  for (const k of ['keys', 'mod']) if (f[k]) g[k] = Object.fromEntries(Object.entries(f[k]).map(([id, v]) => [/^p:|^iter$/.test(id) ? 'b:' + id : id.replace(/^b:(?=p:|iter$)/, ''), v]));
  for (const [id, back] of [['b:size', other], ['b:turn', (v) => 0 - v], ['b:x', (v) => 0 - v], ['b:y', (v) => 0 - v], ['b:z', (v) => 0 - v], ...(how === 'between' ? [['b:amount', other]] : [])]) {
    if (g.keys && g.keys[id]) g.keys[id] = { ...g.keys[id], at: g.keys[id].at.map(([t, v]) => [t, back(v)]) };
    if (g.mod && g.mod[id]) g.mod[id] = { ...g.mod[id], by: 0 - g.mod[id].by };
  }
  if (f.scene) g.scene = ownScene({ look: f.scene.look }, shape); // its colours and light stay; its camera was made for the other
  return g;
}
export function keyed({ how, at }, s) {
  if (s <= at[0][0]) return at[0][1];
  let i = at.length - 1; while (at[i][0] > s) i -= 1;
  if (i === at.length - 1 || how === 'jump') return at[i][1];
  let k = (s - at[i][0]) / (at[i + 1][0] - at[i][0]); if (how === 'smooth') k = k * k * (3 - 2 * k);
  return at[i][1] + (at[i + 1][1] - at[i][1]) * k;
}
/* What a setting is at source second s and song time t. hear: (source, slow, t) -> 0 to 1; hear.bar = seconds in four beats, hear.id = another for every song and tempo */
export function valueAt(f, id, s, t, hear) {
  const k = f.keys && f.keys[id], m = f.mod && f.mod[id], [lo, hi] = rangeOf(f, id); let v = k ? keyed(k, s) : baseOf(f, id);
  if (m) v += m.by * (hi - lo) * hear(m.src, m.slow, t);
  return f.shape && (id === 'hue' || id === 'angle' || id === 'b:turn') ? v : Math.min(Math.max(hi, baseOf(f, id)), Math.max(Math.min(lo, baseOf(f, id)), v));
}
/* A speed that changes has to be added up, or the picture would leap: how much further it has come by second s than at its own steady pace. */
const sums = new Map(), STEP = 0.04;
function gone(f, id, s, t, hear) {
  const off = t - s, name = JSON.stringify([f.keys && f.keys[id], f.mod && f.mod[id], baseOf(f, id), rangeOf(f, id), off.toFixed(4), hear.id, s < START]), way = s < START ? -1 : 1;
  let a = sums.get(name); if (!a) { if (sums.size > 40) sums.delete(sums.keys().next().value); sums.set(name, a = [0]); }
  const n = Math.abs(s - START) / STEP, i = Math.floor(n), base = baseOf(f, id);
  while (a.length < i + 2) { const q = START + way * (a.length - 0.5) * STEP; a.push(a[a.length - 1] + way * STEP * (valueAt(f, id, q, q + off, hear) - base) / hear.bar); }
  return a[i] + (a[i + 1] - a[i]) * (n - i);
}
/* The fractal as it is at one moment: all that moves put in its place. */
export function settled(f, s, t, hear) {
  const ids = new Set([...Object.keys(f.keys || {}), ...Object.keys(f.mod || {})]); if (!ids.size || s === undefined) return f;
  const g = { ...f, p: { ...f.p }, more: {}, ...(f.b ? { b: { ...f.b, p: { ...f.b.p } } } : {}) };
  for (const id of ids) if (id === 'flow' || (id === 'pace' && (f.move === 'orbit' || f.move === 'fly'))) g.more[id] = gone(f, id, s, t, hear); else setBase(g, id, valueAt(f, id, s, t, hear));
  return g;
}
/* The markers and what is followed, from a file into f. least: the earliest second a marker can lie at */
export function cleanMoves(f, x, least = 0) {
  const of = (o) => Object.entries(o && typeof o === 'object' ? o : {}).filter(([id, v]) => id !== 'last' && v && typeof v === 'object' && rangeOf(f, id));
  for (const [id, k] of of(x.keys)) { const seen = new Set(), at = (Array.isArray(k.at) ? k.at : []).slice(0, 500).filter((q) => Array.isArray(q) && q.length === 2 && q.every(Number.isFinite) && q[0] >= least && q[0] <= 1e6 && !seen.has(q[0]) && seen.add(q[0])).map(([s, v]) => { const [lo, hi] = id === 'angle' && f.shape ? [-7200, 7200] : rangeOf(f, id); return [s, Math.min(hi, Math.max(lo, v))]; }); if (at.length) setKeys(f, id, at, ['smooth', 'straight', 'jump'].includes(k.how) ? k.how : 'smooth'); }
  for (const [id, m] of of(x.mod)) if (SOURCES.includes(m.src)) setMod(f, id, { src: m.src, by: num(m.by, [0.3, -1, 1]), slow: m.slow === true });
  return f;
}
const num = (v, [d, lo, hi]) => (typeof v === 'number' && Number.isFinite(v) ? Math.min(hi, Math.max(lo, v)) : d);
/* In 0.31 and 0.32 a planet's Closeness did what its Fly-in does now. */
function landing(x) {
  if (x.land !== undefined || !Formulas.get(x.shape).planet || x.scene) return x;
  const g = structuredClone(x), to = (v) => Math.max(0, (v - 0.5) * 2);
  if (typeof g.near === 'number' && g.near > 0.5) { g.land = to(g.near); g.near = 0.5; } else g.land = 0;
  if (g.keys?.near?.at?.some?.((q) => q[1] > 0.5)) { g.keys.land = { ...g.keys.near, at: g.keys.near.at.map(([s, v]) => [s, to(v)]) }; delete g.keys.near; }
  if (g.mod?.near && (g.land || g.keys?.land)) { g.mod.land = { ...g.mod.near, by: Math.max(-1, Math.min(1, g.mod.near.by * 2)) }; delete g.mod.near; }
  return g;
}
/* Whatever comes from a file, made whole. */
export function cleanFractal(x) {
  x = landing(x && typeof x === 'object' ? x : {});
  const shape = Formulas.get(x.shape), f = { shape: shape.id, colours: COLOURS.some((c) => c.id === x.colours) ? x.colours : wornBy(shape.id), p: {}, move: MOVES.some(([m]) => m === x.move) ? x.move : 'orbit', kick: ['off', ...SOURCES].includes(x.kick) ? x.kick : 'beat', clear: x.clear === true };
  for (const [k, range] of Object.entries(NUM)) f[k] = num(x[k], range);
  if (f.move === 'fly' && !wide(shape.id)) f.move = 'orbit';
  for (const p of shape.params) if (x.p && typeof x.p[p.key] === 'number') f.p[p.key] = Formulas.clampParam(p, x.p[p.key]);
  if (typeof x.iter === 'number' && Number.isFinite(x.iter)) f.iter = Math.round(Math.min(shape.iter.max, Math.max(shape.iter.min, x.iter)));
  if (x.scene && typeof x.scene === 'object') f.scene = ownScene(x.scene, shape.id);
  if (x.b && typeof x.b === 'object' && Formulas.get(x.b.shape).id === x.b.shape) {
    const s = Formulas.get(x.b.shape), b = f.b = { shape: s.id, p: {}, how: HOWS.some(([h]) => h === x.b.how) ? x.b.how : 'melt', tile: TILES.some(([t]) => t === x.b.tile) ? x.b.tile : 'once' };
    for (const [k, range] of Object.entries(WITH)) b[k] = num(x.b[k], range);
    for (const p of s.params) if (x.b.p && typeof x.b.p[p.key] === 'number') b.p[p.key] = Formulas.clampParam(p, x.b.p[p.key]);
    if (typeof x.b.iter === 'number' && Number.isFinite(x.b.iter)) b.iter = Math.round(Math.min(s.iter.max, Math.max(s.iter.min, x.b.iter)));
  }
  return cleanMoves(f, x);
}
/* A new one turns slowly, once in 64 bars, and leaves the beat alone until it is asked to follow. */
export const ownPace = (move) => (move === 'orbit' ? 0.125 : 0.5);
export const newFractal = (o) => cleanFractal({ shape: 'mandelbulb', pace: ownPace(o?.move || 'orbit'), kick: 'off', ...o });
/* A scene made in Fractal Video keeps its own colours, light, space and camera. Pictures behind it stay there. */
function ownScene(raw, shape) {
  const { params, iter, id, name, backdrop, ...s } = Schema.normalizeProject({ version: 2, scenes: [{ ...raw, formula: shape }] }).scenes[0];
  return s;
}
/* The scenes in a project file of Fractal Video, as fractals: [{ name, f }] */
export function scenesIn(text) {
  const raw = JSON.parse(text);
  if (!raw || !Array.isArray(raw.scenes) || !raw.scenes.length) throw new Error('there are no fractal scenes in this file');
  return Schema.normalizeProject(raw).scenes.map((s) => ({ name: s.name, f: cleanFractal({ shape: s.formula, p: s.params, iter: s.iter, scene: s, move: Math.abs(s.camera.orbit) > 0.1 ? 'orbit' : 'still', pace: Math.min(1, Math.abs(s.camera.orbit) / 45), morph: 0, flow: Math.min(1, Math.abs(s.look.palCycle)) }) }));
}

/* The settings of the shape itself, as sliders: a stretch round what looks good, not all that is possible. */
export function shapeSliders(f) {
  const s = Formulas.get(f.shape);
  const out = s.params.map((p) => { const [lo, hi] = reachOf(p); return { key: p.key, name: p.label, lo, hi, whole: p.step >= 1, unit: p.unit || '', value: f.p[p.key] ?? p.def }; });
  return [...out, { key: 'iter', name: 'Detail', lo: s.iter.min, hi: Math.min(s.iter.max, s.iter.def + 4), whole: true, unit: '', value: f.iter ?? s.iter.def }];
}
const reachOf = (p) => { if (!p.calm) return [p.min, p.max]; const [a, b] = p.calm, m = b - a; return [Math.min(p.def, Math.max(p.min, a - m)), Math.max(p.def, Math.min(p.max, b + m))]; };
export function setShape(f, key, v) { if (key === 'iter') f.iter = v; else f.p[key] = v; }
/* Another one of the same kind: every setting somewhere in its good stretch. */
export function surprise(f, dice = Math.random) {
  if (f.b) surprise(f.b, dice);
  for (const p of Formulas.get(f.shape).params) if (p.key === 'seed') f.p.seed = Math.round(dice() * p.max); else if (p.calm) { const v = p.calm[0] + dice() * (p.calm[1] - p.calm[0]); f.p[p.key] = p.step >= 1 ? Math.round(v) : Math.round(v * 1000) / 1000; }
}

const PROJECT = { bpm: 120, beatsPerBar: 4, offset: 0, sections: [{ id: 's', length: 1e9, sceneId: 'a', transition: 0 }], mod: [], keys: [] };
const VIEW = { sceneId: 'a', animate: false, modulate: false, keys: false, flight: false };
/* Over a planet: from far away one looks at it, and on the way down the eyes are raised until the horizon lies above the middle of the picture.
   Flying, the way one goes is up in the picture. */
function lookOut(g, high, flying) { // high: how far down the landing itself has come, whatever Closeness does
  const ease = (a, b) => { const k = Math.min(1, Math.max(0, (Math.log(high) - Math.log(a)) / (Math.log(b) - Math.log(a)))); return k * k * (3 - 2 * k); };
  const r = Math.hypot(...g.camPos), turn = (a, b, by) => { const c = Math.cos(by), s = Math.sin(by); return [a.map((v, i) => v * c + b[i] * s), b.map((v, i) => v * c - a[i] * s)]; };
  if (flying) [g.camUp, g.camRight] = turn(g.camUp, g.camRight, Math.PI / 2 * ease(2.2, 0.5));
  [g.camFwd, g.camUp] = turn(g.camFwd, g.camUp, Math.max(0, Math.asin(Math.min(1, 1 / r)) - 0.2) * ease(1.1, 0.12));
}
/* Everything the shader is told for one picture. beats: the beat of the song (it runs on across a split); x: how far through the clip, 0 to 1;
   pulse: how fresh the last beat or hit is, 1 to 0. Nothing else goes in, so preview, a second look and the render are the same. */
export function fractalFrame(f, { beats = 0, x = 0, pulse: raw = 0 }) {
  const pulse = SOUNDS.includes(f.kick) ? raw : raw ** (2 ** ((0.5 - f.last) * 4)); // a kick that is over at once, or one that hangs on
  const s = Formulas.get(f.shape), scene = Schema.makeScene(s.id, '', f.colours);
  if (f.scene) { scene.look = { ...f.scene.look }; scene.space = { ...f.scene.space }; scene.camera = { ...f.scene.camera, orbit: 0 }; }
  scene.id = 'a'; scene.iter = f.iter ?? s.iter.def; Object.assign(scene.params, f.p);
  const bars = beats / 4, far = f.more || {}, c = scene.camera, l = scene.look, TAU = 2 * Math.PI, turn = f.scene && f.scene.camera.orbit < 0 ? -1 : 1;
  // the shape breathes slowly, and gives a little with the beat
  const breathe = (s, scene) => s.params.filter((p) => p.calm && p.step < 1).slice(-3).forEach((p, i) => { scene.params[p.key] += (p.calm[1] - p.calm[0]) / 2 * (f.morph * Math.sin(TAU * (bars / (16 + 6 * i) + i / 3)) * 0.9 + (i ? 0 : f.bend * pulse * 0.5)); });
  breathe(s, scene);
  // over a planet it is the height above the ground that shrinks and grows, not the way to its middle: one comes down, and never runs into it
  const ground = s.planet && !f.scene ? s.planet({ ...Formulas.defaults(s.id), ...scene.params }) : 0, high = c.dist - ground;
  c.dist = ground + high * 2 ** ((0.5 - f.near) * (ground && f.near > 0.5 ? 13 : 4) - (ground ? 6.5 * f.land : 0)) * (1 - 0.35 * f.zoom * pulse); c.pitch += f.tilt; c.yaw += f.angle;
  if (f.move === 'orbit') c.yaw += turn * (bars * f.pace + (far.pace || 0)) * 45; // a half is one turn in 16 bars
  if (f.move === 'sway') { c.yaw += Math.sin(TAU * bars / 8) * 60 * Math.min(1, f.pace); c.pitch += Math.sin(TAU * bars / 16) * 20 * Math.min(1, f.pace); }
  if (f.move === 'in' || f.move === 'out') c.dist = ground + (c.dist - ground) * 2 ** (-Math.min(1, f.pace) * (ground ? 8 : 3) * (f.move === 'in' ? x : 1 - x));
  const down = high * 2 ** (-6.5 * f.land - (f.move === 'in' ? 8 * Math.min(1, f.pace) * x : f.move === 'out' ? 8 * Math.min(1, f.pace) * (1 - x) : 0));
  if (ground) { c.dist = Math.max(ground + 0.012, c.dist); if (f.move === 'fly') c.yaw += (bars * f.pace + (far.pace || 0)) * 8; } // round it, forwards
  else if (f.move === 'fly') { const a = c.yaw * Math.PI / 180, d = (bars * f.pace + (far.pace || 0)) * s.size; c.tx -= Math.sin(a) * d; c.tz -= Math.cos(a) * d; }
  c.yaw = ((c.yaw + 180) % 360 + 360) % 360 - 180; c.dist = Math.max(0.02, c.dist);
  l.hue += f.hue; l.glow = l.glow * f.glow * 2 + f.flash * pulse * 0.6; l.fog *= f.haze <= 0 ? 0 : 2 ** ((f.haze - 0.5) * 6);
  l.exposure += (f.light - 0.5) * 4 + f.flash * pulse * 0.9; l.palOffset += (f.flow * bars + (far.flow || 0)) / 8 + f.shift * pulse * 0.35;
  const { gpu, post } = Evaluator.evaluate({ ...PROJECT, scenes: [scene] }, null, 0, VIEW);
  if (ground) lookOut(gpu, down, f.move === 'fly');
  if (!f.b) return { shape: s.id, gpu, post, clear: f.clear };
  const B = f.b, t = Formulas.get(B.shape), other = Schema.makeScene(t.id, '', f.colours); other.id = 'a'; other.iter = B.iter ?? t.iter.def; Object.assign(other.params, B.p); breathe(t, other);
  const g = Evaluator.evaluate({ ...PROJECT, scenes: [other] }, null, 0, VIEW).gpu, n = gpu.size, a = B.turn * Math.PI / 180, cos = Math.cos(a), sin = Math.sin(a), k = B.amount;
  if ((B.tile !== 'once' || t.unbounded) && ['melt', 'between', 'beside'].includes(B.how)) gpu.maxDist = Math.max(gpu.maxDist, c.dist + n * 16);
  const away = Math.hypot(B.x, B.y, B.z); if (B.how === 'beside' || away > 1) gpu.maxDist = Math.max(gpu.maxDist, c.dist + n * (4 + 1.5 * away + 3 * 2 ** ((B.size - 0.5) * 6))); // B can stand far from A: the ray goes on that far
  return { shape: kindOf(f), gpu, post, clear: f.clear, b: {
    how: B.how === 'beside' ? 7 : B.how === 'carve' && !DEEP.includes(s.id) ? 6 : HOWS.findIndex(([h]) => h === B.how), p: g.p, iter: g.iter, rotA: g.rotA, rotB: g.rotB, turn: [cos, 0, -sin, 0, 1, 0, sin, 0, cos], at: [B.x, B.y, B.z].map((v) => v * n * 1.5),
    scale: n * 2 ** ((B.size - 0.5) * 6) / g.size, cell: ['field', 'all'].map((w) => (!t.unbounded && (B.tile === w || B.tile === 'all') ? g.size * 0.9 : 0)), step: [gpu.step, g.step],
    // how far they melt, how deep or high, or how far from A to B; how much fatter B is; how far its colours lie from A's
    mix: [{ beside: n * 2 ** ((B.size - 0.5) * 6) /* how large B is, for whoever needs to know how far the pair reaches */, melt: 0.6 * k * n, cut: 0.15 * k * k * n, shared: 0.15 * k * k * n, carve: 0.2 * k * k * n, raise: 0.2 * k * k * n, between: k }[B.how], (0.12 * B.fat + (['cut', 'carve'].includes(B.how) ? 0.006 : 0)) * n, B.tint] } };
}

// ---------- the shader ----------
/* How hard it works. play: while the music runs, when a missed picture is worse than a rough one. still: paused. quick and fine: the render.
   samples = how many times each point is looked at, for smooth edges. */
export const EFFORT = {
  play: { steps: 90, shadow: 12, samples: 1, rough: 1.6 }, still: { steps: 170, shadow: 26, samples: 1, rough: 1 },
  quick: { steps: 200, shadow: 30, samples: 1, rough: 1 }, fine: { steps: 300, shadow: 48, samples: 4, rough: 1 }, tile: { steps: 80, shadow: 12, samples: 1, rough: 1.4 }
};
const HEAD = `#version 300 es
precision highp float; precision highp int;
out vec4 o;
uniform vec2 uRes,uJitter,uFrom; uniform vec3 uCamPos,uCamRight,uCamUp,uCamFwd; uniform float uFovT,uP[8]; uniform int uIter; uniform mat3 uRotA,uRotB;
uniform float uRepeat,uTwist,uBound,uStep,uDetail,uSize,uMaxDist,uAO; uniform int uMaxSteps,uShadowSteps;
uniform vec3 uPalC[8]; uniform float uPalP[8]; uniform int uPalN,uPalInterp,uColorSrc,uPalWrap,uFogMatch,uClear,uTone; uniform float uPalScale,uPalOffset,uFog,uAmbient,uSpec;
uniform vec3 uBgTop,uBgBot,uFogCol,uGlowCol,uSunDir,uSunCol,uFillCol; uniform float uExposure,uContrast,uSat,uHue,uVignette;
#define MAX_ITER 32
`;
/* From Fractal Video's renderer, without its pictures behind, its VR and its second pass: colours are finished here, so no large sheet is needed in between. */
const MAIN = `
float mapT(vec3 p, out vec4 trap, out float it){
  vec3 q=p;
  if(uTwist!=0.0){ float a=q.y*uTwist,c=cos(a),s=sin(a); q.xz=mat2(c,s,-s,c)*q.xz; }
  if(uRepeat>0.0) q-=uRepeat*floor(q/uRepeat+0.5);
  float d=fde(q,trap,it);
  if(uBound>0.0) d=max(d,length(p)-uBound);
  return d*uStep;
}
float mapD(vec3 p){ vec4 tr; float it; return mapT(p,tr,it); }
vec3 normalAt(vec3 p,float e){ const vec2 k=vec2(1.0,-1.0); return normalize(k.xyy*mapD(p+k.xyy*e)+k.yyx*mapD(p+k.yyx*e)+k.yxy*mapD(p+k.yxy*e)+k.xxx*mapD(p+k.xxx*e)); }
float hollow(vec3 p,vec3 n){
  if(uAO<=0.0) return 1.0;
  float occ=0.0,norm=0.0,w=1.0;
  for(int i=1;i<=5;i++){ float h=0.01*uSize*float(i*i); occ+=(h-mapD(p+n*h))*w; norm+=h*w; w*=0.65; }
  return mix(1.0,clamp(1.0-occ/norm,0.0,1.0),uAO);
}
float shade(vec3 ro,vec3 rd){
  float res=1.0,t=0.01*uSize;
  for(int i=0;i<64;i++){ if(i>=uShadowSteps) break; float h=mapD(ro+rd*t); res=min(res,10.0*h/t); t+=clamp(h,0.004*uSize,0.25*uSize); if(res<0.002||t>uMaxDist) break; }
  return clamp(res,0.0,1.0);
}
vec3 oklab(vec3 c){
  float l=c.x+0.3963377774*c.y+0.2158037573*c.z,m=c.x-0.1055613458*c.y-0.0638541728*c.z,s=c.x-0.0894841775*c.y-1.2914855480*c.z; l=l*l*l; m=m*m*m; s=s*s*s;
  return vec3(4.0767416621*l-3.3077115913*m+0.2309699292*s,-1.2684380046*l+2.6097574011*m-0.3413193965*s,-0.0041960863*l-0.7034186147*m+1.7076147010*s);
}
vec3 palette(float u){
  vec3 c=uPalC[0];
  for(int i=1;i<8;i++){
    if(i>=uPalN) break;
    float p0=uPalP[i-1],p1=uPalP[i];
    if(u>=p1){ c=uPalC[i]; continue; }
    if(u>p0){ float a=clamp((u-p0)/max(p1-p0,1e-5),0.0,1.0); if(uPalInterp==2) a=0.0; else if(uPalInterp==3) a=a*a*(3.0-2.0*a); c=mix(uPalC[i-1],uPalC[i],a); }
    break;
  }
  if(uPalInterp==1||uPalInterp==3) c=oklab(c);
  return max(c,vec3(0.0));
}
vec3 aces(vec3 x){ return clamp((x*(2.51*x+0.03))/(x*(2.43*x+0.59)+0.14),0.0,1.0); }
vec3 finish(vec3 c){
  c=min(max(c,vec3(0.0)),vec3(256.0))*exp2(uExposure); c=0.18*pow(max(c,vec3(1e-6))/0.18,vec3(uContrast));
  c=max(mix(vec3(dot(c,vec3(0.2126,0.7152,0.0722))),c,uSat),0.0);
  if(uHue!=0.0){ const vec3 k=vec3(0.57735); float a=cos(uHue); c=max(c*a+cross(k,c)*sin(uHue)+k*dot(k,c)*(1.0-a),0.0); }
  c=uTone==0?aces(c):uTone==1?c/(1.0+c):clamp(c,0.0,1.0);
  return c;
}
vec3 screen_(vec3 c){ c=clamp(c,0.0,1.0); return mix(c*12.92,1.055*pow(c,vec3(1.0/2.4))-0.055,step(0.0031308,c)); }
void main(){
  // the picture is written upside down, as pictures from a file are
  vec2 px=gl_FragCoord.xy-uFrom,at=vec2(px.x,uRes.y-px.y)+uJitter; float high=min(uRes.y,uRes.x*1.35);
  vec2 uv=(at-0.5*uRes)/(0.5*high);
  vec3 rd=normalize(uCamFwd+uFovT*(uv.x*uCamRight+uv.y*uCamUp)),ro=uCamPos;
  float pix=uFovT/(0.5*high)*uDetail,least=1e-5*uSize,t=0.0,d=1e9,glow=0.0; bool hit=false;
  for(int i=0;i<400;i++){
    if(i>=uMaxSteps) break;
    d=mapD(ro+rd*t); glow+=exp(-max(d,0.0)/(0.03*uSize));
    if(d<max(pix*t,least)){ hit=true; break; }
    t+=d; if(t>uMaxDist) break;
  }
  if(!hit&&t<uMaxDist&&d<pix*t*12.0) hit=true;
  vec3 sky=mix(uBgBot,uBgTop,smoothstep(-0.65,0.85,rd.y)),col=sky; float solid=0.0;
  if(hit){
    vec3 p=ro+rd*t; vec4 trap; float it; mapT(p,trap,it);
    float e=max(pix*t,least)*0.5; vec3 n=normalAt(p,e); float ao=hollow(p,n),v;
    if(uColorSrc==0) v=sqrt(trap.w); else if(uColorSrc==1) v=min(min(trap.x,trap.y),trap.z)*2.0; else if(uColorSrc==2) v=it; else if(uColorSrc==3) v=1.0-ao;
    else if(uColorSrc==4) v=n.y*0.5+0.5; else if(uColorSrc==5) v=length(p)/uSize*0.5; else v=t/uMaxDist;
    float u=v*uPalScale+uPalOffset;
    if(uPalWrap==0) u=fract(u); else if(uPalWrap==1) u=1.0-abs(1.0-2.0*fract(u*0.5)); else u=clamp(u,0.0,1.0);
    vec3 alb=palette(u);
    float dif=max(dot(n,uSunDir),0.0),sh=1.0; if(uShadowSteps>0&&dif>0.001) sh=shade(p+n*e*4.0,uSunDir);
    float fil=max(dot(n,normalize(vec3(-uSunDir.x,0.35,-uSunDir.z))),0.0),spe=pow(max(dot(n,normalize(uSunDir-rd)),0.0),48.0)*dif*sh,fre=pow(1.0-max(dot(n,-rd),0.0),3.0);
    vec3 air=mix(uBgBot,uBgTop,0.5+0.5*n.y),amb=uAmbient*(0.55+0.45*n.y)*(vec3(0.6)+0.8*air);
    col=alb*(amb*ao+uSunCol*dif*sh+uFillCol*fil*ao)+uSunCol*spe*uSpec*0.5+fre*ao*0.25*air*uAmbient;
    solid=exp(-uFog*t); if(uClear==0) col=mix(uFogMatch==1?sky:uFogCol,col,solid);
  } else if(uFogMatch==0) col=mix(col,uFogCol,1.0-exp(-uFog*uMaxDist));
  vec3 halo=uGlowCol*glow*0.012;
  if(any(isnan(col))||any(isinf(col))) col=vec3(0.0);
  if(uClear==1){ // nothing behind it: only the shape is solid, and its glow is light
    vec3 g=screen_(finish(halo)); float a=max(g.r,max(g.g,g.b)); a=clamp((a-0.02)/0.98,0.0,1.0);
    o=hit?vec4(screen_(finish(col+halo))*solid,solid):vec4(min(g,vec3(a)),a); return;
  }
  vec3 c=finish(col+halo); vec2 q=(at-0.5*uRes)/(0.5*uRes);
  c=screen_(c*mix(1.0,smoothstep(2.2,0.4,length(q*vec2(0.8,1.0))),uVignette));
  o=vec4(c+(fract(sin(dot(gl_FragCoord.xy,vec2(12.9898,78.233)))*43758.5453)-0.5)/255.0,1.0);
}`;
/* Two shapes in one shader. Every shape is a distance made of the same four inputs, so B is the same text with its names changed, and what is left is
   to put two distances together. Many shapes are 0 inside, not less, and cannot tell how deep in a point lies: only the ones in DEEP can (measured). */
const DEEP = ['skyline', 'fractalSkyline', 'pistons', 'ziggurat', 'greeble', 'turbine', 'pipeworks', 'clockwork', 'truss', 'reactor', 'terrain', 'kaliPlain', 'ridges', 'cityWorld', 'highWorld', 'machineWorld', 'moonWorld', 'tree', 'dendrite', 'neuron', 'root', 'mycelium', 'coral'];
const HEAD_B = `
uniform float uPb[8],uScaleB; uniform int uIterB,uHow; uniform mat3 uRotAb,uRotBb,uTurnB; uniform vec3 uAtB,uMixB; uniform vec2 uStepB,uCellB;
float gB=0.0;
`, BOTH = `
float fde(vec3 p,out vec4 trap,out float it){
  float a=fdeA_(p,trap,it),k=max(uMixB.x,1e-4*uSize); gB=0.0;
  // far from A nothing that only takes from it, or lies close on it, can be nearer: B need not be asked
  if((uHow==1||uHow==2||uHow==4)&&a>0.3*uSize) return a*uStepB.x;
  if((uHow==3||uHow==6)&&a-k>0.3*uSize) return (a-k)*uStepB.x;
  vec3 q=uTurnB*(p-uAtB)/uScaleB; if(uCellB.x>0.0) q.xz=abs(mod(q.xz+uCellB.x,4.0*uCellB.x)-2.0*uCellB.x)-uCellB.x; if(uCellB.y>0.0) q.y=abs(mod(q.y+uCellB.y,4.0*uCellB.y)-2.0*uCellB.y)-uCellB.y;
  vec4 tb; float ib,b=(fdeB_(q,tb,ib)*uScaleB-uMixB.y)*uStepB.y,c=(a-k)*uStepB.x,d,h; a*=uStepB.x;
  if(uHow==0){ h=clamp(0.5+0.5*(b-a)/k,0.0,1.0); d=mix(b,a,h)-k*h*(1.0-h); gB=1.0-h; }
  else if(uHow==1){ h=clamp(0.5-0.5*(a+b)/k,0.0,1.0); d=mix(a,-b,h)+k*h*(1.0-h); gB=h; }
  else if(uHow==2){ d=max(a,min(-b,a+k*uStepB.x)); gB=d>a+1e-5*uSize?1.0:0.0; } // into it
  else if(uHow==6){ d=min(a,max(c,-b)); gB=step(c,-b); } // it is built up round what is carved
  else if(uHow==3){ h=max(c,b); d=min(a,h); gB=h<a?1.0:0.0; }
  else if(uHow==4){ h=clamp(0.5-0.5*(b-a)/k,0.0,1.0); d=mix(b,a,h)+k*h*(1.0-h); gB=1.0-h; }
  else if(uHow==7){ d=min(a,b); gB=b<a?1.0:0.0; } // side by side: each as it is
  else { d=mix(a,b,uMixB.x); gB=uMixB.x; }
  trap=mix(trap,tb,gB); it=mix(it,ib,gB); return d;
}
`;
const once = (s, a, b) => { if (s.split(a).length !== 2) throw new Error('the fractal shader has changed: ' + a); return s.replace(a, () => b); };
const MAIN_B = once(once(MAIN, 'mapT(p,trap,it);\n', 'mapT(p,trap,it); float ofB=gB;\n'), 'v*uPalScale+uPalOffset;', 'v*uPalScale+uPalOffset+ofB*uMixB.z;');
/* All names a shape's text gives at its outermost level get an ending of their own. */
function renamed(glsl, end, uniforms) {
  const names = [...new Set([...glsl.matchAll(/^[ \t]*(?:const\s+)?(?:float|int|bool|void|[iu]?vec[234]|mat[234])\s+(\w+)\s*(?=\()/gm)].map((m) => m[1]))], to = { ...Object.fromEntries(names.map((n) => [n, n.replace(/_+$/, '') + end])), ...uniforms };
  return glsl.replace(new RegExp(`\\b(${Object.keys(to).join('|')})\\b`, 'g'), (n) => to[n]);
}
/* The name of the shader a fractal needs: its shape, or both. */
export const kindOf = (f) => (f.b ? `${f.shape}+${f.b.shape}` : f.shape);
export function shaderOf(kind) {
  const [a, b] = kind.split('+'); if (!b) return HEAD + Formulas.get(a).glsl + MAIN;
  return HEAD + HEAD_B + renamed(Formulas.get(a).glsl, 'A_', {}) + renamed(Formulas.get(b).glsl, 'B_', { uP: 'uPb', uIter: 'uIterB', uRotA: 'uRotAb', uRotB: 'uRotBb' }) + BOTH + MAIN_B;
}

/* Tell a finished program about one frame. u: name -> place. */
export function tell(gl, u, { gpu: g, post, b }, e, clear) {
  const f = (n, v) => gl.uniform1f(u[n], v), i = (n, v) => gl.uniform1i(u[n], v), v3 = (n, v) => gl.uniform3fv(u[n], v);
  v3('uCamPos', g.camPos); v3('uCamRight', g.camRight); v3('uCamUp', g.camUp); v3('uCamFwd', g.camFwd); f('uFovT', g.fovT); i('uIter', g.iter);
  gl.uniform1fv(u.uP, g.p); gl.uniformMatrix3fv(u.uRotA, false, g.rotA); gl.uniformMatrix3fv(u.uRotB, false, g.rotB);
  f('uRepeat', g.repeat); f('uTwist', g.twist); f('uBound', g.bound); f('uStep', b ? 1 : g.step); f('uDetail', g.detail * e.rough); f('uSize', g.size); f('uMaxDist', g.maxDist); f('uAO', g.ao);
  i('uMaxSteps', e.steps); i('uShadowSteps', g.shadows ? e.shadow : 0); v3('uPalC', g.palCol); gl.uniform1fv(u.uPalP, g.palPos); i('uPalN', g.palN); i('uPalInterp', g.palInterp); i('uColorSrc', g.colorSrc); i('uPalWrap', g.palWrap);
  f('uPalScale', g.palScale); f('uPalOffset', g.palOffset); f('uFog', g.fog); f('uAmbient', g.ambient); f('uSpec', g.specular); i('uFogMatch', g.fogColor ? 0 : 1); i('uClear', clear ? 1 : 0); i('uTone', post.tonemap);
  v3('uBgTop', g.bgTop); v3('uBgBot', g.bgBottom); v3('uFogCol', g.fogColor || g.bgBottom); v3('uGlowCol', g.glowColor); v3('uSunDir', g.sunDir); v3('uSunCol', g.sunColor); v3('uFillCol', g.fillColor);
  f('uExposure', post.exposure); f('uContrast', post.contrast); f('uSat', post.saturation); f('uHue', post.hue); f('uVignette', post.vignette);
  if (b) { gl.uniform1fv(u.uPb, b.p); i('uIterB', b.iter); i('uHow', b.how); for (const [n, m] of [['uRotAb', b.rotA], ['uRotBb', b.rotB], ['uTurnB', b.turn]]) gl.uniformMatrix3fv(u[n], false, m); v3('uAtB', b.at); v3('uMixB', b.mix); f('uScaleB', b.scale); gl.uniform2f(u.uCellB, ...b.cell); gl.uniform2f(u.uStepB, ...b.step); }
}
export const UNIFORMS = [...new Set((HEAD + HEAD_B).match(/\bu[A-Z]\w*/g))];

// ---------- its small picture ----------
/* One picture of every shape, made beforehand (fractals.jpg), so that choosing costs a phone nothing. */
const N = 128, ACROSS = 6;
let sheet = null; const made = new Map(), order = Formulas.FORMULAS.map((f) => f.id);
export const faceReady = () => (sheet ||= (async () => { const i = new Image(); i.src = new URL('../fractals.jpg', import.meta.url).href; await i.decode(); for (const [id, c] of made) print(c, id, i); return i; })().catch(() => null));
function print(c, id, i) { const n = order.indexOf(id); c.getContext('2d').drawImage(i, n % ACROSS * N, Math.floor(n / ACROSS) * N, N, N, 0, 0, N, N); }
export function shapeFace(id) {
  if (!made.has(id)) { const c = document.createElement('canvas'), g = c.getContext('2d'); c.width = c.height = N; g.fillStyle = '#241b3f'; g.fillRect(0, 0, N, N); made.set(id, c); faceReady().then((i) => i && print(c, id, i)); }
  return made.get(id);
}
/* The ready-made pairs have a sheet of their own (combos.jpg). */
let pairs = null; const paired = new Map();
export function comboFace(i) {
  if (!paired.has(i)) {
    const c = document.createElement('canvas'), g = c.getContext('2d'); c.width = c.height = N; g.fillStyle = '#241b3f'; g.fillRect(0, 0, N, N); paired.set(i, c);
    pairs ||= (async () => { const s = new Image(); s.src = new URL('../combos.jpg', import.meta.url).href; await s.decode(); return s; })().catch(() => null);
    c.ready = pairs.then((s) => s && g.drawImage(s, i % ACROSS * N, Math.floor(i / ACROSS) * N, N, N, 0, 0, N, N));
  }
  return paired.get(i);
}
const faceOf = (f) => (comboOf(f) >= 0 ? comboFace(comboOf(f)) : shapeFace(f.shape));
/* What a clip or layer is called and looks like in lists and on the timeline. */
export const matter = (item, assets) => (item.fractal ? { ...assets[FRACTAL], name: shapeName(item.fractal), thumb: faceOf(item.fractal), fractal: true } : assets[item.asset]);
