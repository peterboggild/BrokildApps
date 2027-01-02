/* FractalViewer: the fractals, filters and effects of Syn, without the video editing. */
import { shapeFace, iterName } from './shapes-more.js'; // first: it changes the list of shapes that the next line reads
import * as F from '../syn/js/fractal.js';
import { EFFECTS, COLOUR, STARTERS, defOf, make, defaults, emptyLook, cleanLook, list, filtersOf, setFilters } from '../syn/js/effects.js';
import { blank, stroke, keep, copyOf, pictureOf } from '../syn/js/area.js';
import * as S_ from '../syn/vendor/fractal/schema.js';
import * as P_ from '../syn/vendor/fractal/palettes.js';
import * as M_ from '../syn/vendor/fractal/formulas.js';
import { CLOCK } from './effects-more.js';
import { Engine } from './engine.js';
import * as pcRender from './native.js';
import { keyOf, prepare, at, framesIn, pose, setEye, flown, breathed, cleanBreath, MODES } from './movie.js';
import { film } from './film.js';
import { OBJECTS, MOST, newBg, cleanBg, surpriseBg, newObject, placeOf } from './sky.js';

const G = globalThis, Schema = S_.default || G.FVSchema, Palettes = P_.default || G.FVPalettes, Formulas = M_.default || G.FVFormulas;
const $ = (id) => document.getElementById(id), clone = (x) => structuredClone(x), clamp = (v, a, b) => Math.min(b, Math.max(a, v));

// ---------- state ----------
const camOf = (shape) => ({ ...Schema.defaultCamera(shape), orbit: 0 }), spaceOf = (shape) => Schema.defaultSpace(shape);
const lookFor = (shape, colours) => Schema.makeScene(shape, '', colours).look;
/* The fractal always carries its own light, space and camera (f.scene), so that all of them can be changed. */
function own(f) { f.scene ||= { look: lookFor(f.shape, f.colours), space: spaceOf(f.shape), camera: camOf(f.shape) }; return f; }
const quiet = (l) => { for (const e of [...filtersOf(l), ...l.fx]) if (e) e.kick = 'off'; return l; };
const first = () => ({ f: own(F.newFractal({ shape: 'mandelbulb', colours: 'doomsday', move: 'orbit' })), look: emptyLook(), finish: make('colour'), bg: newBg() });
function whole(x) {
  const look = quiet(cleanLook(x.look || {}));
  const dressed = F.COLOURS.some((c) => c.id === x.f?.colours) ? x.f : { ...x.f, colours: 'nocturne' }; // Syn has no colours of its own for the shapes of shapes-more.js
  const f = own(F.cleanFractal(dressed)), cam = x.f?.scene?.camera; // flying goes farther and closer than Syn's own limits
  if (cam && f.scene) { for (const k of ['dist', 'tx', 'ty', 'tz']) if (Number.isFinite(cam[k])) f.scene.camera[k] = clamp(cam[k], k === 'dist' ? 0.02 : -1e4, 1e4); if (Number.isFinite(x.f.near)) f.near = clamp(x.f.near, FAR, 1.75); }
  return { f, look, finish: (x.finish && cleanLook({ colour: x.finish }).colour) || make('colour'), bg: cleanBg(x.bg) };
}
const read = (k, d) => { try { return JSON.parse(localStorage.getItem(k)) ?? d; } catch { return d; } };
const write = (k, v) => { try { localStorage.setItem(k, JSON.stringify(v)); return true; } catch { return false; } };
/* Twice in a row without ever getting a picture up: what was saved is left alone and it starts afresh. ?fresh in the address does the same. */
const tries = Number(read('fractalviewer-tries', 0)) || 0; write('fractalviewer-tries', tries + 1);
const afresh = tries >= 2 || /[?&]fresh\b/.test(location.search);
let skyGone = tries >= 1; // it did not come up last time: without the background, then
let S; try { S = whole((!afresh && read('fractalviewer', null)) || first()); } catch { S = first(); }
if (skyGone && S.bg.kind !== 'none') S.bg.kind = 'none'; else skyGone = false;
let saved = read('fractalviewer-saved', []), tab = null, part = 'a', fxAt = 0, filterAt = 0, group = null, objAt = null;
const QUALITY = [['Fast', 4, 300, 48, 1], ['Good', 9, 450, 64, 0.9], ['Fine', 20, 700, 96, 0.8], ['Superb', 48, 1000, 128, 0.65], ['Fabulous', 120, 1500, 200, 0.5]];
const SHAPES_OF = [['screen', 'Full screen'], ['1:1', 'Square'], ['4:5', '4:5'], ['9:16', '9:16'], ['16:9', '16:9'], ['3:2', '3:2']], SIZES = [['screen', 'Screen'], [1920, 'HD'], [2560, '2.5K'], [3840, '4K'], [5760, '6K'], [7680, '8K']];
const pic = { size: 'screen', shape: 'screen', q: 2, blur: 0, soft: 0, shift: 0, focus: [0, 0], type: 'png' };
{ const was = read('fractalviewer-picture', {}); for (const k of ['q', 'blur', 'soft', 'shift']) if (typeof was[k] === 'number' && Number.isFinite(was[k])) pic[k] = was[k]; pic.q = clamp(Math.round(pic.q), 0, QUALITY.length - 1); pic.blur = clamp(pic.blur, 0, 1); pic.soft = clamp(pic.soft, 0, 1); pic.shift = clamp(pic.shift, -1, 1);
  if (SIZES.some(([v]) => v === was.size)) pic.size = was.size; if (SHAPES_OF.some(([v]) => v === was.shape)) pic.shape = was.shape; if (was.type === 'jpeg') pic.type = 'jpeg'; if (Array.isArray(was.focus) && was.focus.length === 2 && was.focus.every(Number.isFinite)) pic.focus = was.focus.map((v) => clamp(v, -2, 2)); }
/* The movie: how it is made, and its keyframes. A keyframe is all that is seen at that moment. */
const MOVIE_Q = [['Fast', { steps: 130, shadow: 18, samples: 1, rough: 1.3 }, 0.6], ['Good', { steps: 220, shadow: 32, samples: 1, rough: 1 }, 1], ['Fine', { steps: 300, shadow: 48, samples: 4, rough: 1 }, 1], ['Superb', { steps: 380, shadow: 64, samples: 2, rough: 1 }, 2], ['Fabulous', { steps: 400, shadow: 64, samples: 4, rough: 0.8 }, 2]];
/* For a headset: the whole sphere, the same for two eyes (left above right), or the front half for two eyes (left beside right). The size is the height of one eye's picture. */
const VR = [['off', 'Off'], ['360', '360°'], ['360tb', '360° 3D'], ['180lr', '180° 3D']], VR_SIZES = [[1440, 'Small'], [1920, 'Medium'], [2880, 'Large']];
const VR_OF = { 360: [1, 2, 1, '_360'], '360tb': [2, 2, 2, '_360_TB'], '180lr': [3, 2, 1, '_180_LR'] }; // mode, how many heights wide, how many high, the name players know it by
const LINES = [[720, '720p'], [1080, '1080p'], [1440, '1440p'], [2160, '4K']], RATES = [[24, '24'], [25, '25'], [30, '30'], [60, '60']];
const mov = { shape: '16:9', lines: 1080, q: 1, fps: 30, between: 60, smooth: true, breath: cleanBreath(), vr: 'off', vrSize: 1920, depth: 0.5 }, reel = { keys: [], on: false, at: -1, play: null, made: null, sel: new Set(), gone: null };
/* The settings and keyframes of a movie, from what was kept or from a file. */
function takeMovie(was) { const ok = (list_, v) => list_.some(([x]) => x === v);
  if (ok(SHAPES_OF, was.shape)) mov.shape = was.shape; if (ok(LINES, was.lines)) mov.lines = was.lines; if (ok(RATES, was.fps)) mov.fps = was.fps; mov.smooth = was.smooth !== false; mov.breath = cleanBreath(was.breath); if (ok(VR, was.vr)) mov.vr = was.vr; if (ok(VR_SIZES, was.vrSize)) mov.vrSize = was.vrSize; if (typeof was.depth === 'number' && was.depth >= 0 && was.depth <= 1) mov.depth = was.depth;
  if (Number.isInteger(was.q) && MOVIE_Q[was.q]) mov.q = was.q; if (Number.isInteger(was.between)) mov.between = clamp(was.between, 1, 300);
  for (const k of Array.isArray(was.keys) ? was.keys : []) try { F.fractalFrame(k.f, k); prepare([k]); k.look = quiet(cleanLook(k.look)); k.bg = cleanBg(k.bg); if (k.finish.p) reel.keys.push(k); } catch { /* one that cannot be read is left out */ } }
takeMovie(read('fractalviewer-movie', {}) || {});
const keepMovie = () => { reel.made = null; if (!write('fractalviewer-movie', { ...mov, keys: reel.keys })) say('No room to keep the movie here after you close the app.', 4000); };
const keepPic = () => write('fractalviewer-picture', pic);
let saveLater = 0; const keepState = () => { clearTimeout(saveLater); saveLater = setTimeout(() => write('fractalviewer', S), 500); };

// ---------- drawing ----------
const pointers = new Map(); let brush = null;
const view = $('view'); let engine;
try { engine = new Engine(view); engine.comp.song = CLOCK; } catch (err) { $('msg').textContent = 'This browser cannot draw it (no WebGL2).'; throw err; }
/* From quickest to finest; the step used while things move follows how fast the phone manages. */
const STEPS = [['play', 0.3], ['play', 0.42], ['play', 0.55], ['play', 0.72], ['still', 0.7], ['still', 0.9]];
let level = 2, slow = 0, fast = 0;
let goneAt = 0, waitAt = 0, looked = 0, probed = 0, darkAt = 0, drawn = 0, retreat = false;
let paused = matchMedia('(prefers-reduced-motion: reduce)').matches, clock = 0, phase = 0, flowed = 0;
let dirty = true, touched = 0, sharp = false, last = 0, busy = false, lastDrew = false;

const moves = () => !paused && (S.f.move !== 'still' || S.f.morph > 0 || S.f.flow > 0 || engine.moving(S.look));
function moment() {
  const f = S.f, round = f.move === 'orbit' || f.move === 'fly', g = { ...f, kick: 'off', flow: 0, pace: round ? 0 : f.pace, more: { pace: phase, flow: flowed } };
  const k = (clock / 32) % 2;
  return { f: g, beats: clock * 2, x: k < 1 ? k : 2 - k, look: S.look, finish: S.finish, bg: S.bg, time: clock };
}
function changed() { dirty = true; sharp = false; touched = performance.now(); keepState(); if (toAll && tab === 'Filters') spread(); clearTimeout(settleSoon); settleSoon = setTimeout(settle, 500); }
/* Undo: what the fractal was each time the hands came to rest. A dial dragged, or the camera turned, is one step. */
const past = [], ahead = []; let seenState = JSON.stringify(S), settleSoon = 0; $('undo').onclick = () => stepBack(true); $('redo').onclick = () => stepBack(false);
function settle() { clearTimeout(settleSoon); const now = JSON.stringify(S); if (now === seenState) return; if (seenState) { past.push(seenState); if (past.length > 80) past.shift(); ahead.length = 0; } seenState = now; undoFace(); }
function undoFace() { $('undo').disabled = !past.length; $('redo').disabled = !ahead.length; }
function stepBack(back) {
  settle(); const from = back ? past : ahead, to = back ? ahead : past; if (!from.length) { say(back ? 'Nothing to undo.' : 'Nothing to redo.', 2000); return; }
  to.push(seenState); try { S = whole(JSON.parse(from.pop())); } catch { say('That step could not be brought back.', 3000); to.pop(); undoFace(); return; }
  seenState = JSON.stringify(S); dirty = true; sharp = false; touched = performance.now(); keepState(); panel(); undoFace();
}
/* Filters into every keyframe of the movie: each filter shown on the Filters tab is put into every keyframe with the settings it has here
   (in place of the same filter, if the keyframe had it; after its other filters, if not). The keyframes' other filters are left alone. */
let toAll = false, keepSoon = 0;
function spread(gone = []) {
  if (!reel.keys.length) return; const now = filtersOf(S.look);
  for (const k of reel.keys) {
    const list = filtersOf(k.look).filter((e) => !gone.includes(e.id));
    for (const e of now) { const i = list.findIndex((q) => q.id === e.id), copy = { ...clone(e), kick: 'off' }; if (i >= 0) list[i] = copy; else if (list.length < 6) list.push(copy); }
    setFilters(k.look, list);
  }
  clearTimeout(keepSoon); keepSoon = setTimeout(keepMovie, 500); // a dial being dragged comes here many times a second
}
engine.comp.onrestore = () => { engine.reborn(); goneAt = 0; changed(); };
engine.onnosky = () => { say('This phone cannot draw the background.', 5000); S.bg.kind = 'none'; changed(); if (tab === 'Background') panel(); };
engine.comp.onready = () => { dirty = true; sharp = false; };
engine.comp.onbad = () => { if (engine.lamps) { engine.useLamps(false); changed(); return; } if (busy || reel.play) return; say('This phone cannot draw that shape.', 4000); setTimeout(() => rescue(true), 0); };
let sayUntil = 0; function say(t, ms = 0) { $('msg').textContent = t; sayUntil = ms ? performance.now() + ms : 0; }

function size() {
  if (busy) return; // a render has the canvas
  const d = Math.min(2, devicePixelRatio || 1), w = Math.max(2, Math.round(view.clientWidth * d)), h = Math.max(2, Math.round(view.clientHeight * d));
  if (view.width !== w || view.height !== h) { view.width = w; view.height = h; engine.forget(); changed(); }
}
new ResizeObserver(() => { size(); mark(); }).observe(view);
function movieSize(file = false) {
  if (file && mov.vr !== 'off') { const [, w, h] = VR_OF[mov.vr]; return { W: w * mov.vrSize, H: h * mov.vrSize }; } // on the stage the movie is seen as a window, as always
  const [a, b] = mov.shape === 'screen' ? [innerWidth, innerHeight] : mov.shape.split(':').map(Number), k = mov.lines / Math.min(a, b), even = (v) => Math.max(16, Math.round(v * k / 2) * 2);
  return { W: even(a), H: even(b) };
}
/* While a picture or a movie is being set up the fractal is shown in the very shape the picture will have, with the rest of the stage left dark. */
function frame() {
  const film_ = reel.on || reel.play || tab === 'Movie', on = film_ || (tab === 'Picture' && !document.body.classList.contains('full')), box = $('stage'), st = view.style;
  box.classList.toggle('framed', on);
  if (!on) { st.left = st.top = st.width = st.height = ''; return; }
  const top = $('top').offsetHeight, gap = 10, w = Math.max(40, box.clientWidth - 2 * gap), h = Math.max(40, box.clientHeight - top - gap), { W, H } = film_ ? movieSize() : pictureSize(), k = Math.min(w / W, h / H);
  st.width = W * k + 'px'; st.height = H * k + 'px'; st.left = (box.clientWidth - W * k) / 2 + 'px'; st.top = top + (h - H * k) / 2 + 'px';
}
new ResizeObserver(() => frame()).observe($('stage'));
addEventListener('resize', () => { if ((tab === 'Picture' || tab === 'Movie') && !busy) panel(); });

/* Always a way back: another start for the fractal, and new graphics if the phone has taken them away. */
function restart() { clearTimeout(saveLater); write('fractalviewer', S); write('fractalviewer-again', Date.now()); location.reload(); }
function rescue(shapeToo) {
  const f = S.f;
  if (shapeToo) S = first();
  else { S = { f: own(F.newFractal({ shape: f.shape, colours: f.colours })), look: emptyLook(), finish: make('colour'), bg: { ...S.bg, kind: 'none' } }; }
  phase = clock = flowed = 0; darkAt = 0; paused = matchMedia('(prefers-reduced-motion: reduce)').matches; playFace(); $('rescue').hidden = true; changed(); panel();
  if (engine.gone) restart();
}
$('rescue').onclick = () => rescue(false);
let shownAt = 0; document.addEventListener('visibilitychange', () => { shownAt = performance.now(); });
/* The background is the first to go when the phone cannot keep up. */
function skyOut() { if (S.bg.kind === 'none') return; S.bg.kind = 'none'; write('fractalviewer', S); say('The background was too much for the phone and is turned off.', 8000); if (tab === 'Background') panel(); }
/* The phone has taken the graphics away. It mostly gives them back by itself; if not, the page is opened again, once. */
function gone(now) {
  if (!goneAt) { goneAt = now; if (now - shownAt > 2000) skyOut(); } // only when it is not just that another app was in front
  if (now - goneAt < 1500) return;
  if (Date.now() - read('fractalviewer-again', 0) > 30000) { restart(); return; }
  say('The phone stopped the graphics.'); $('rescue').hidden = false;
}
/* The eye never stays inside the shape, where all is dark: it backs out until it is free. */
function backOut(now) {
  const f = S.f, away = flown(f); if (F.isPlanet(f) || flying || (!away && f.near <= 0.5)) { retreat = false; return; }
  if (!retreat && now - probed < 250) return;
  probed = now;
  if (away) { // flown there: moved clear as in flight
    const { eye } = pose(f), shot = shotNow(), g = shot.gpu, [axes, six] = around(g), a = engine.probe(shot, six); if (!a) { retreat = false; return; }
    const to = clear(eye, a, axes, g.size, 0.0015 * g.size); retreat = to !== eye; if (retreat) { setEye(f, to); if (pointers.size) grab(); changed(); } return;
  }
  const a = engine.ahead(); retreat = !!(a && a.inside);
  if (retreat) { f.near = Math.max(0.5, f.near - 0.02); if (pointers.size) grab(); changed(); }
}
function tick(now) {
  requestAnimationFrame(tick);
  if (busy || document.hidden) { last = 0; goneAt = 0; return; }
  if (engine.gone) { gone(now); return; }
  const dt = last ? Math.min(0.1, (now - last) / 1000) : 0; last = now;
  if (!paused) { clock += dt; if (S.f.move === 'orbit' || S.f.move === 'fly') phase += dt * 0.5 * S.f.pace; flowed += dt * 0.5 * S.f.flow; }
  if (sayUntil && now > sayUntil) say('');
  if (lastDrew && dt > 0) { // only frames that had to trace tell how heavy it is
    if (dt > 0.042) { slow += 1; fast = 0; } else if (dt < 0.022) { fast += 1; slow = 0; }
    if (slow > 3 && level > 0) { level -= 1; slow = 0; }
    if (fast > 30 && level < STEPS.length - 1) { level += 1; fast = 0; }
  }
  lastDrew = false;
  if (reel.play) {
    const p = reel.play, [name, scale] = STEPS[level]; if (p.going) p.t += dt; p.going = false;
    const pos = p.t * mov.fps / mov.between; let ok; try { ok = engine.film({ ...breathed(at(p.movie, pos, mov.smooth), p.t, mov.breath), time: p.t }, F.EFFORT[name], scale, true); } catch (err) { console.warn(err); say('This phone cannot draw one of the shapes.', 4000); stopPlay(); return; }
    if (ok) { p.going = lastDrew = true; if ($('msg').textContent === 'Preparing the shape…') say(''); } else say('Preparing the shape…');
    if (pos >= p.n - 1) stopPlay();
    return;
  }
  roam(dt, now);
  const active = moves() || flying || pointers.size > 0 || now - touched < 250;
  if (!dirty && !active && sharp && !engine.unfinished) return;
  const [effort, scale] = active ? STEPS[level] : ['still', 1];
  const check = !active || now - looked > 600; if (check) looked = now;
  const r = engine.draw({ ...moment(), effort, scale, check });
  if (!r) { waitAt ||= now; say('Preparing the shape…'); if (now - waitAt > 30000) $('rescue').hidden = false; return; }
  waitAt = 0; if ((drawn += 1) === 1) setTimeout(() => write('fractalviewer-tries', 0), 3000);
  if (check) { darkAt = engine.dark ? darkAt || now : 0; $('rescue').hidden = !darkAt || !!brush; }
  backOut(now);
  if ($('msg').textContent === 'Preparing the shape…') say('');
  lastDrew = active && r === 'traced'; if (!retreat) { dirty = false; sharp = !active; }
}

// ---------- flying: two sticks ----------
/* Left: forwards, back and to the sides. Right: up, down and turning. The nearer the shape, the slower, so that one can go in anywhere. */
const FAR = -1; // how far out one can zoom: Closeness at its least is 64 times the shape's own distance
const stick = { l: [0, 0], r: [0, 0] }, go = [0, 0, 0, 0, 0], held = new Set(); let flying = false, felt = 0, room = null;
let sticksOn = read('fractalviewer-sticks', true) !== false;
const shotNow = () => { const m = moment(); return F.fractalFrame(m.f, m); };
/* What the eye looks at becomes the middle of turning and zooming, and it all starts from there. */
function anchor() {
  const f = S.f, { eye, D } = pose(f), shot = shotNow(), a = engine.probe(shot, [shot.gpu.camFwd]), way = a ? a[0] : D;
  f.scene.camera.dist = Math.max(0.02, way < Infinity ? way : Math.max(D, Math.hypot(...eye))); f.near = 0.5; setEye(f, eye);
}
function takeOff() { // the motion of its own stops where it is; colours and shape go on living
  const f = S.f, k = keyOf(moment()).f; Object.assign(f, { angle: k.angle, tilt: k.tilt, near: k.near }); if (f.move !== 'still') f.move = 'still';
  f.scene.camera = { ...k.scene.camera }; phase = 0; anchor(); flying = true; felt = 0; if (tab === 'View') panel();
}
/* The shape breathes and may swell over the eye: it is moved clear, first to where it last was free, else outwards (up, over a land). */
let safe = null;
function clear(eye, a, axes, size_, edge) {
  const near = Math.min(...a.slice(0, 6)), inside = a.slice(0, 6).every((v) => v < 1e-3 * size_);
  if (!inside) { if (near >= edge) { safe = eye; return eye; } const i = a.indexOf(near); return eye.map((v, k) => v + axes[i >> 1][k] * (i & 1 ? 1 : -1) * edge); }
  if (safe && Math.hypot(...safe.map((v, k) => v - eye[k])) < 0.3 * size_) { const to = safe; safe = null; return to; }
  const n = Math.hypot(...eye), up = F.canFly(S.f) || n < 1e-3 ? [0, 1, 0] : eye.map((v) => v / n); return eye.map((v, k) => v + up[k] * 0.06 * size_);
}
const around = (g) => { const axes = [g.camRight, g.camUp, g.camFwd]; return [axes, axes.flatMap((v) => [v, v.map((q) => -q)])]; };
function roam(dt, now) {
  const key = (a, b) => (held.has(a) ? 1 : 0) - (held.has(b) ? 1 : 0), bend = (v) => v * Math.abs(v);
  const want = [bend(stick.l[0]) + key('d', 'a'), bend(stick.r[1]) + key('r', 'f'), bend(stick.l[1]) + key('w', 's'), bend(stick.r[0]) + key('e', 'q') + key('arrowright', 'arrowleft'), key('arrowup', 'arrowdown')].map((v) => clamp(v, -1, 1)), any = want.some(Boolean);
  if (!any && !flying) return; if (!flying) takeOff();
  const soft = 1 - Math.exp(-dt * 9); want.forEach((v, i) => { go[i] += (v - go[i]) * soft; });
  if (!any && Math.max(...go.map(Math.abs)) < 0.02) { go.fill(0); flying = false; anchor(); changed(); return; }
  const f = S.f; let { eye } = pose(f);
  if (go[3] || go[4]) { // the eye turns where it is: round, and up and down
    f.angle = ((f.angle - go[3] * 75 * dt) % 360 + 540) % 360 - 180; const p = f.scene.camera.pitch; f.tilt = clamp(f.tilt - go[4] * 60 * dt, Math.max(-90, -89 - p), Math.min(90, 89 - p)); setEye(f, eye); }
  const shot = shotNow(), g = shot.gpu, size_ = g.size, edge = 0.003 * size_, [axes, six] = around(g), len = Math.hypot(go[0], go[1], go[2]);
  if (len > 0.004) {
    const dir = [0, 1, 2].map((k) => (axes[0][k] * go[0] + axes[1][k] * go[1] + axes[2][k] * go[2]) / len);
    if (!room || now - felt > 90) {
      const a = engine.probe(shot, [...six, dir]); felt = now;
      room = a && { near: Math.min(...a), side: a.slice(0, 6), ahead: a[6], inside: a.every((v) => v < 1e-3 * size_) };
      if (a) eye = clear(eye, a, axes, size_, edge);
      if (a) { const way = a[4], D = pose(f).D, far = way < Infinity ? way : Math.max(D, Math.hypot(...eye)); f.scene.camera.dist = Math.max(0.02, far); f.near = 0.5; setEye(f, eye); }
    }
    const pace = room && !room.inside ? clamp(room.near * 0.9, 0.006 * size_, 0.9 * size_) : 0; let step = pace * Math.min(1, len) * dt, way = dir;
    if (room && !room.inside && room.ahead - step < edge) { // a wall that way: slide along it, if one can
      let best = -1, most = 0; for (let i = 0; i < 3; i += 1) { const free = room.side[2 * i + (go[i] < 0 ? 1 : 0)]; if (Math.abs(go[i]) > 0.15 && free - step > 2 * edge && Math.abs(go[i]) > most) { best = i; most = Math.abs(go[i]); } }
      if (best < 0) step = 0; else { way = axes[best].map((v) => v * Math.sign(go[best])); step *= most; room.side[2 * best + (go[best] < 0 ? 1 : 0)] -= step; }
    } else if (room) room.ahead -= step;
    eye = eye.map((v, k) => v + way[k] * step); setEye(f, eye);
  }
  changed();
}
for (const [id, k] of [['stickL', 'l'], ['stickR', 'r']]) {
  const pad = $(id), knob = pad.firstElementChild; let who = null;
  const put = (e) => { const r = pad.getBoundingClientRect(), R = r.width / 2; let x = (e.clientX - r.left - R) / (R * 0.75), y = (e.clientY - r.top - R) / (R * 0.75); const n = Math.hypot(x, y); if (n > 1) { x /= n; y /= n; }
    const dead = (v) => (Math.abs(v) < 0.12 ? 0 : (v - Math.sign(v) * 0.12) / 0.88); stick[k] = [dead(x), -dead(y)]; knob.style.transform = `translate(${x * R * 0.6}px,${y * R * 0.6}px)`; };
  pad.addEventListener('pointerdown', (e) => { e.preventDefault(); if (who !== null) return; if (reel.play) stopPlay(); who = e.pointerId; try { pad.setPointerCapture(who); } catch { /* it works without */ } pad.classList.add('on'); put(e); });
  pad.addEventListener('pointermove', (e) => { if (e.pointerId === who) put(e); });
  for (const n of ['pointerup', 'pointercancel', 'lostpointercapture']) pad.addEventListener(n, (e) => { if (e.pointerId !== who) return; who = null; stick[k] = [0, 0]; knob.style.transform = ''; pad.classList.remove('on'); });
}
const FLY_KEYS = ['w', 'a', 's', 'd', 'q', 'e', 'r', 'f', 'arrowleft', 'arrowright', 'arrowup', 'arrowdown'];
addEventListener('keydown', (e) => { const k = e.key.toLowerCase(), typing = /TEXTAREA|SELECT/.test(e.target.tagName) || (e.target.tagName === 'INPUT' && e.target.type !== 'range');
  if (k === 'escape' && (menuEl || reel.sel.size)) { closeMenu(); if (reel.sel.size) { reel.sel.clear(); if (tab === 'Movie') panel(); } return; }
  if (tab === 'Movie' && !typing && !busy) { if (k === 'delete' && chosenKeys().length) { e.preventDefault(); deleteKeys(chosenKeys()); return; } if ((e.ctrlKey || e.metaKey) && k === 'a' && reel.keys.length) { e.preventDefault(); reel.sel = new Set(reel.keys.map((_, j) => j)); panel(); return; } }
  if ((e.ctrlKey || e.metaKey) && !e.altKey && (k === 'z' || k === 'y') && !(/TEXTAREA|SELECT/.test(e.target.tagName) || (e.target.tagName === 'INPUT' && e.target.type !== 'range'))) { e.preventDefault(); stepBack(k === 'z' && !e.shiftKey); return; } if (!e.metaKey && !e.ctrlKey && !e.altKey && FLY_KEYS.includes(k) && !/INPUT|TEXTAREA|SELECT/.test(e.target.tagName)) { held.add(k); if (k.startsWith('arrow')) e.preventDefault(); } }); // arrows on a dial move the dial
addEventListener('keyup', (e) => held.delete(e.key.toLowerCase())); addEventListener('blur', () => held.clear());
function sticks() { const on = sticksOn && !tab && !brush; $('stickL').hidden = $('stickR').hidden = !on; $('stage').classList.toggle('sticks', on); $('fly').classList.toggle('on', sticksOn); if (!on) { stick.l = [0, 0]; stick.r = [0, 0]; } }
$('fly').onclick = () => { sticksOn = tab ? true : !sticksOn; write('fractalviewer-sticks', sticksOn); if (tab) { tab = null; panel(); } else sticks(); };

// ---------- fingers ----------
let from = null, moved = false, tapped = 0;
const snapshot = () => [...pointers.values()].map((p) => ({ ...p }));
function grab() {
  const c = S.f.scene.camera; room = null;
  from = { at: snapshot(), angle: S.f.angle, tilt: S.f.tilt, near: S.f.near, land: S.f.land, roll: c.roll, t: [c.tx, c.ty, c.tz], shot: engine.shot, free: F.isPlanet(S.f) ? null : engine.ahead() };
}
const pair = ([a, b]) => ({ d: Math.max(24, Math.hypot(b.x - a.x, b.y - a.y)), a: Math.atan2(b.y - a.y, b.x - a.x), x: (a.x + b.x) / 2, y: (a.y + b.y) / 2 });
/* Closer by this many doublings. Over a planet one comes down to the ground instead. */
function closer(doublings, at = from) {
  if (F.isPlanet(S.f)) {
    const land = at.land + doublings / 6.5;
    S.f.land = clamp(land, 0, 1); S.f.near = clamp(at.near + Math.min(0, land) * 6.5 / 4, FAR, at.near > 0.5 ? at.near : 0.5);
  } else {
    let near = at.near + doublings / 4; const g = at.shot && at.shot.gpu, a = at.free;
    if (g && a && a.way < Infinity && near > at.near) { // no closer than just before the surface
      const d = Math.hypot(g.camPos[0] - at.t[0], g.camPos[1] - at.t[1], g.camPos[2] - at.t[2]), least = d - a.way + Math.min(a.way, 0.01 * a.size);
      if (least > 0) near = Math.min(near, at.near + Math.log2(d / least) / 4);
    }
    S.f.near = clamp(near, FAR, 1.75);
  }
}
function turn(dx, dy) {
  const f = S.f, k = 0.35 * (F.isPlanet(f) ? clamp(F.heightOf(f) / 1.4, 0.015, 1) : 1), pitch = f.scene.camera.pitch;
  f.angle = ((from.angle - dx * k) % 360 + 540) % 360 - 180; f.tilt = clamp(from.tilt + dy * k, -88 - pitch, 88 - pitch);
}
function two() {
  const a = pair(from.at), b = pair(snapshot()), c = S.f.scene.camera, g = from.shot && from.shot.gpu;
  closer(Math.log2(b.d / a.d));
  let r = (b.a - a.a) * 180 / Math.PI; r = ((r + 540) % 360) - 180;
  c.roll = ((from.roll + r) % 360 + 540) % 360 - 180;
  if (!g) return;
  const far = Math.hypot(g.camPos[0] - from.t[0], g.camPos[1] - from.t[1], g.camPos[2] - from.t[2]);
  const k = Math.min(far, 4 * g.size) * g.fovT / (0.5 * Math.min(view.clientHeight, view.clientWidth * 1.35)), dx = b.x - a.x, dy = b.y - a.y;
  [c.tx, c.ty, c.tz] = from.t.map((t, i) => clamp(t - g.camRight[i] * dx * k + g.camUp[i] * dy * k, -1e4, 1e4));
}
view.addEventListener('pointerdown', (e) => {
  if (reel.play) { stopPlay(); return; }
  if (pointers.size >= 2) return;
  view.setPointerCapture(e.pointerId); pointers.set(e.pointerId, { x: e.clientX, y: e.clientY });
  if (pointers.size === 1) moved = false; else moved = true;
  grab();
});
view.addEventListener('pointermove', (e) => {
  if (!pointers.has(e.pointerId)) return;
  pointers.set(e.pointerId, { x: e.clientX, y: e.clientY });
  const [a] = snapshot();
  if (pointers.size > 1) two();
  else { const dx = a.x - from.at[0].x, dy = a.y - from.at[0].y; if (!moved && Math.hypot(dx, dy) < 6) return; moved = true; turn(dx, dy); }
  changed();
});
const lift = (e) => {
  if (!pointers.delete(e.pointerId)) return;
  if (pointers.size) { grab(); return; }
  touched = performance.now(); sharp = false;
  if (moved) { if (tab === 'View') panel(); return; }
  if (tab === 'Picture' && pic.blur > 0 && !reel.on) { // a tap chooses what is sharp
    const r = view.getBoundingClientRect(), high = Math.min(r.height, r.width * 1.35);
    pic.focus = [(e.clientX - r.left - r.width / 2) / (high / 2), -(e.clientY - r.top - r.height / 2) / (high / 2)]; keepPic(); mark(); return;
  }
  const now = performance.now();
  if (now - tapped < 320) { if (reel.on) addKey(); else home(); tapped = 0; } else tapped = now;
  if (document.body.classList.contains('full')) showLeave();
};
view.addEventListener('pointerup', lift); view.addEventListener('pointercancel', lift);
view.addEventListener('wheel', (e) => { e.preventDefault(); grab(); closer(-e.deltaY * 0.0025); from = null; changed(); }, { passive: false });
for (const n of ['gesturestart', 'gesturechange', 'dblclick']) document.addEventListener(n, (e) => e.preventDefault(), { passive: false });
function home() {
  if (engine.gone || !$('rescue').hidden) { rescue(false); return; } // when nothing is to be seen, everything but the shape starts again
  const f = S.f; Object.assign(f, { near: 0.5, land: 0, tilt: 0, angle: 0 }); f.scene.camera = camOf(f.shape); phase = 0; changed(); if (tab === 'View') panel();
}

// ---------- full screen, pause, picture ----------
let fade = 0;
function showLeave() { $('leave').classList.remove('faded'); clearTimeout(fade); fade = setTimeout(() => $('leave').classList.add('faded'), 2500); }
function full(on) {
  document.body.classList.toggle('full', on); frame(); $('leave').hidden = !on; if (on) showLeave();
  const d = document, r = d.documentElement;
  try {
    if (on) (r.requestFullscreen || r.webkitRequestFullscreen)?.call(r)?.catch?.(() => {});
    else if (d.fullscreenElement || d.webkitFullscreenElement) (d.exitFullscreen || d.webkitExitFullscreen).call(d);
  } catch { /* the hidden tools are full screen enough */ }
}
$('full').onclick = () => full(true); $('leave').onclick = () => full(false);
for (const n of ['fullscreenchange', 'webkitfullscreenchange']) document.addEventListener(n, () => { if (!document.fullscreenElement && !document.webkitFullscreenElement && document.body.classList.contains('full')) full(false); });
const playFace = () => { $('play').textContent = paused ? '▶' : '❚❚'; $('play').setAttribute('aria-label', paused ? 'Start the motion' : 'Pause the motion'); };
$('play').onclick = () => { paused = !paused; playFace(); changed(); };
$('home').onclick = home;

// ---------- the movie ----------
const secs = (n) => { const s = n / mov.fps; return s < 60 ? `${Math.round(s * 10) / 10} s` : `${Math.floor(s / 60)}:${String(Math.round(s % 60)).padStart(2, '0')} min`; };
function pill() {
  const n = reel.keys.length; $('reel').hidden = !(reel.on && tab !== 'Movie');
  $('count').textContent = `● ${n} keyframe${n === 1 ? '' : 's'}` + (n > 1 ? ` · ${secs(framesIn(n, mov.between))}` : '');
}
function keyNow() {
  const key = keyOf(moment()); engine.draw({ ...moment(), effort: 'still', scale: 0.5 });
  const c = el('canvas', { width: 128, height: 128 }), k = Math.min(view.width, view.height); c.getContext('2d').drawImage(view, (view.width - k) / 2, (view.height - k) / 2, k, k, 0, 0, 128, 128);
  key.pic = c.toDataURL('image/jpeg', 0.7); dirty = true; return key;
}
function addKey() {
  if (busy || engine.gone) return; if (reel.keys.length >= 200) { say('200 keyframes is the most.', 2500); return; }
  reel.keys.push(keyNow()); reel.at = reel.keys.length - 1; reel.sel.clear(); reel.gone = null; keepMovie(); say(`Keyframe ${reel.keys.length}`, 1200);
  $('stage').classList.remove('flash'); void $('stage').offsetWidth; $('stage').classList.add('flash'); pill(); if (tab === 'Movie') panel();
}
/* Several keyframes at once: chosen with Ctrl or Shift, moved, hidden, deleted. A hidden one stays in the row but is left out of the movie. */
const shownKeys = () => reel.keys.filter((k) => !k.off);
const chosenKeys = (j = reel.at) => (reel.sel.size && (j < 0 || reel.sel.has(j)) ? [...reel.sel].filter((x) => x < reel.keys.length).sort((a, b) => a - b) : j >= 0 && reel.keys[j] ? [j] : []);
function pickKey(j, ev) {
  if (ev && (ev.ctrlKey || ev.metaKey)) { if (!reel.sel.size && reel.at >= 0 && reel.at !== j) reel.sel.add(reel.at); if (reel.sel.has(j)) reel.sel.delete(j); else reel.sel.add(j); panel(); return; }
  if (ev && ev.shiftKey) { const a = reel.at >= 0 ? reel.at : j; reel.sel = new Set(); for (let x = Math.min(a, j); x <= Math.max(a, j); x += 1) reel.sel.add(x); panel(); return; }
  reel.sel.clear(); goTo(j);
}
function moveKeys(idx, d) {
  const set = new Set(idx), cur = reel.keys[reel.at];
  for (const j of d < 0 ? [...idx] : [...idx].reverse()) { const to = j + d; if (to < 0 || to >= reel.keys.length || set.has(to)) continue; [reel.keys[j], reel.keys[to]] = [reel.keys[to], reel.keys[j]]; set.delete(j); set.add(to); }
  if (reel.sel.size) reel.sel = set; reel.at = reel.keys.indexOf(cur); stopPlay(); keepMovie(); panel();
}
function deleteKeys(idx) {
  if (!idx.length) return; stopPlay(); reel.gone = idx.map((j) => [j, reel.keys[j]]); for (const j of [...idx].reverse()) reel.keys.splice(j, 1);
  reel.sel.clear(); reel.at = -1; keepMovie(); pill(); panel(); say(idx.length === 1 ? 'Keyframe ' + (idx[0] + 1) + ' deleted. Bring it back under Movie.' : idx.length + ' keyframes deleted. Bring them back under Movie.', 4000);
}
function bringBack() { if (!reel.gone) return; for (const [j, k] of reel.gone) reel.keys.splice(Math.min(j, reel.keys.length), 0, k); reel.gone = null; keepMovie(); pill(); panel(); }
function hideKeys(idx) { const all = idx.every((j) => reel.keys[j].off); for (const j of idx) { if (all) delete reel.keys[j].off; else reel.keys[j].off = true; } stopPlay(); keepMovie(); panel(); }
/* A keyframe's small picture, made again after something in it changed. */
function reshoot(k) {
  const was = [S, phase, flowed, clock];
  try { S = { f: clone(k.f), look: clone(k.look), finish: clone(k.finish), bg: cleanBg(k.bg) }; delete S.f.more; phase = flowed = 0; clock = k.beats / 2;
    if (engine.draw({ ...moment(), effort: 'still', scale: 0.5 }) !== false) { const c = el('canvas', { width: 128, height: 128 }), q = Math.min(view.width, view.height); c.getContext('2d').drawImage(view, (view.width - q) / 2, (view.height - q) / 2, q, q, 0, 0, 128, 128); k.pic = c.toDataURL('image/jpeg', 0.7); }
  } catch { /* the old picture stays */ }
  [S, phase, flowed, clock] = was; dirty = true;
}
function unfilterKeys(idx, id) {
  for (const j of idx) { const k = reel.keys[j]; setFilters(k.look, id ? filtersOf(k.look).filter((e) => e.id !== id) : []); reshoot(k); }
  if (idx.includes(reel.at)) { setFilters(S.look, id ? filtersOf(S.look).filter((e) => e.id !== id) : []); changed(); }
  keepMovie(); panel();
}
let menuEl = null; function closeMenu() { if (menuEl) { menuEl.remove(); menuEl = null; } }
addEventListener('pointerdown', (e) => { if (menuEl && !menuEl.contains(e.target)) closeMenu(); }, true);
function openMenu(x, y, items) {
  closeMenu(); menuEl = el('div', { class: 'menu' }, ...items.filter(Boolean).map(([name, go]) => btn(name, () => { closeMenu(); go(); }))); document.body.append(menuEl);
  const r = menuEl.getBoundingClientRect(); menuEl.style.left = Math.max(6, Math.min(x, innerWidth - r.width - 6)) + 'px'; menuEl.style.top = Math.max(6, Math.min(y, innerHeight - r.height - 6)) + 'px';
}
function keyMenu(j, x, y) {
  const idx = chosenKeys(j), n = idx.length, many = n > 1 ? ' (' + n + ')' : '', ids = [...new Set(idx.flatMap((q) => filtersOf(reel.keys[q].look).map((e) => e.id)))], off = idx.every((q) => reel.keys[q].off);
  openMenu(x, y, [n === 1 ? ['Show keyframe ' + (j + 1), () => pickKey(j)] : null,
    [reel.sel.has(j) ? 'Unselect' : 'Select', () => { if (!reel.sel.size && reel.at >= 0 && reel.at !== j) reel.sel.add(reel.at); if (reel.sel.has(j)) reel.sel.delete(j); else reel.sel.add(j); panel(); }],
    [(off ? 'Show in the movie' : 'Hide from the movie') + many, () => hideKeys(idx)],
    ...ids.map((id) => ['Remove filter: ' + defOf(id).name + many, () => unfilterKeys(idx, id)]), ids.length > 1 ? ['Remove all filters' + many, () => unfilterKeys(idx, null)] : null,
    n === 1 ? ['Replace with what is shown', () => { reel.keys[j] = keyNow(); keepMovie(); panel(); }] : null,
    ['Delete' + many, () => deleteKeys(idx)]]);
}
/* Keyframes are dragged to another place in the row with the mouse; those chosen go together and land next to each other, in their order. */
function dropKeys(idx, before) {
  const set = new Set(idx), cur = reel.keys[reel.at], moved = idx.map((j) => reel.keys[j]), rest = reel.keys.filter((_, j) => !set.has(j)), at = reel.keys.slice(0, before).filter((_, j) => !set.has(j)).length;
  rest.splice(at, 0, ...moved); if (rest.every((k, j) => k === reel.keys[j])) return; reel.keys = rest; if (reel.sel.size) reel.sel = new Set(moved.map((_, q) => at + q)); reel.at = reel.keys.indexOf(cur); stopPlay(); keepMovie();
}
let dragged = false;
function dragKey(t, j) {
  t.onpointerdown = (ev) => {
    if (ev.pointerType === 'touch' || ev.button !== 0) return; const x0 = ev.clientX, y0 = ev.clientY, box = t.parentNode; let on = false, before = -1;
    const mark = (to) => { for (const q of box.children) q.classList.remove('dropL', 'dropR'); before = to; if (to < 0) return; if (to < box.children.length) box.children[to].classList.add('dropL'); else box.children[to - 1].classList.add('dropR'); };
    const move = (e) => {
      if (!on && Math.hypot(e.clientX - x0, e.clientY - y0) < 7) return; if (!on) { on = true; for (const q of chosenKeys(j)) box.children[q].classList.add('drag'); }
      const over = document.elementFromPoint(e.clientX, e.clientY), tl = over && over.closest('.tile'); if (!tl || tl.parentNode !== box) { mark(-1); return; }
      const r = tl.getBoundingClientRect(), q = [...box.children].indexOf(tl); mark(e.clientX < r.left + r.width / 2 ? q : q + 1);
    };
    const end = () => { removeEventListener('pointermove', move); removeEventListener('pointerup', end); removeEventListener('pointercancel', end); if (!on) return; dragged = true; setTimeout(() => { dragged = false; }, 0); if (before >= 0) dropKeys(chosenKeys(j), before); panel(); };
    addEventListener('pointermove', move); addEventListener('pointerup', end); addEventListener('pointercancel', end);
  };
  t.ondragstart = (ev) => ev.preventDefault();
}
/* The fractal as it is in a keyframe, to look at or go on from. */
function goTo(i) {
  const k = reel.keys[i]; if (!k) return; stopPlay(); reel.at = i;
  S = { f: clone(k.f), look: clone(k.look), finish: clone(k.finish), bg: cleanBg(k.bg) }; delete S.f.more; phase = flowed = 0; clock = k.beats / 2; paused = true; playFace(); redo();
}
function record(on) {
  stopPlay(); reel.on = on;
  if (on) { paused = true; playFace(); tab = null; say(reel.keys.length ? 'Double tap to add the next keyframe' : 'Double tap to set the first keyframe', 4000); }
  changed(); panel();
}
function playMovie() { const keys = shownKeys(); if (keys.length < 2) return; reel.play = { t: 0, n: keys.length, movie: prepare(keys), going: false }; engine.comp.forgetTrails(); panel(); }
function stopPlay() { if (!reel.play) return; reel.play = null; engine.comp.forgetTrails(); engine.forget(); changed(); panel(); }
$('addKey').onclick = addKey; $('count').onclick = () => { tab = 'Movie'; panel(); };
async function makeMovie(o = {}) {
  if (busy || shownKeys().length < 2) return null; stopPlay();
  const { W, H } = movieSize(true), [name, effort, scale] = MOVIE_Q[mov.q], vr = mov.vr === 'off' ? null : { mode: VR_OF[mov.vr][0], sep: 0.016 * 2 ** ((mov.depth - 0.5) * 4) };
  busy = true; stopNow = false; $('cover').hidden = false; $('cover').classList.add('film'); $('bar').value = 0; $('stop').textContent = 'Stop and keep what is done';
  $('coverText').textContent = `${W} × ${H}, ${mov.fps} a second, ${name.toLowerCase()}`; $('coverSub').textContent = 'Preparing';
  let awake = null; try { awake = await navigator.wakeLock?.request('screen'); } catch { /* the screen may sleep */ }
  try {
    const r = await film(engine, { keys: shownKeys(), between: mov.between, fps: mov.fps, smooth: mov.smooth, breath: mov.breath, vr, name: vr ? VR_OF[mov.vr][3] : '', W, H, effort, scale, stop: () => stopNow, ...o }, (k, text) => { $('bar').value = k; $('coverSub').textContent = text; });
    show(r.file, `${W} × ${H} · ${secs(r.frames)} · ${(r.file.size / 1e6).toFixed(1)} MB` + (r.frames < r.all ? ` · stopped at frame ${r.frames} of ${r.all}` : '')); return r;
  } catch (err) {
    const why = err && err.message;
    if (why === 'stop') say('Stopped.', 2000);
    else if (why === 'lost') say('The phone took the graphics away. Try a lower quality.', 6000);
    else if (why === 'shape') say('This phone cannot draw one of the shapes.', 6000);
    else if (why === 'codec') say(`No video of ${W} × ${H} on this device. Try ${vr ? 'a smaller size' : '1080p'}.`, 6000);
    else { console.warn(err); say('The movie could not be made.', 5000); }
    return null;
  } finally { busy = false; $('cover').hidden = true; $('cover').classList.remove('film'); $('stop').textContent = 'Stop'; try { awake?.release(); } catch { /* gone already */ } size(); changed(); }
}
/* The PC's own render (js/native.js), where the program Syn++ answers: the same movie, made by the PC itself. It goes on with the page
   hidden or closed, in sizes and kinds of video the browser cannot make. The browser asks the person before a page may talk to a program
   on the computer, so it is only looked for unasked once that has been allowed. */
const PC = { has: null, why: '', format: 'h264', known: false, last: null, looking: false };
{ const k = read('fractalviewer-pc', null); if (k) { PC.known = k.known === true; if (typeof k.format === 'string') PC.format = k.format; } }
const keepPC = () => write('fractalviewer-pc', { known: PC.known, format: PC.format });
async function askPC(now) {
  if (!pcRender.canHave || PC.looking) return; PC.looking = true;
  try {
    if (!now && !PC.known && (await pcRender.mayAsk()) !== 'granted') return;
    const had = JSON.stringify([PC.has, PC.why]), got = await pcRender.lookFor(now ? 60000 : 1500); // the browser's question may take the person a while
    PC.has = got && !got.old && !got.tooNew && !got.trouble && got.ready && got.formats.length ? got : null;
    PC.why = got && !PC.has ? got.trouble || (got.ready ? 'Syn++ and this page do not fit together: get the new Syn++.' : 'Syn++ is getting ready.') : '';
    if (got && !PC.known) { PC.known = true; keepPC(); } if (PC.has && !PC.has.formats.some((f) => f.id === PC.format)) PC.format = PC.has.formats[0].id;
    if (now && !got) say('Syn++ did not answer. Start it from the Start menu, or get it first.', 5000);
    if (JSON.stringify([PC.has, PC.why]) !== had && tab === 'Movie') panel();
  } finally { PC.looking = false; }
}
async function makeMovieOnPC() {
  if (busy || shownKeys().length < 2 || !PC.has) return; stopPlay();
  const { W, H } = movieSize(true), [name, effort, scale] = MOVIE_Q[mov.q], vr = mov.vr === 'off' ? null : { mode: VR_OF[mov.vr][0], sep: 0.016 * 2 ** ((mov.depth - 0.5) * 4) }, kind = PC.has.formats.find((f) => f.id === PC.format);
  if (Math.max(W, H) > (PC.has.most || 8192)) { say(`This PC's graphics chip cannot hold a picture of ${W} × ${H}.`, 6000); return; }
  busy = true; stopNow = false; $('cover').hidden = false; $('cover').classList.add('film'); $('bar').value = 0; $('stop').textContent = 'Stop';
  $('coverText').textContent = `${W} × ${H}, ${mov.fps} a second, ${name.toLowerCase()}, ${kind.name} with Syn++`; $('coverSub').textContent = 'Preparing';
  const abort = new AbortController(), watch = setInterval(() => { if (stopNow) abort.abort(); }, 150); let id = null;
  try {
    const job = await pcRender.send({ keys: shownKeys(), between: mov.between, fps: mov.fps, smooth: mov.smooth, breath: mov.breath, vr, W, H, effort, scale, format: kind.id,
      bitrate: Math.round(Math.min(400e6, Math.max(8e6, W * H * mov.fps * 0.4))), name: 'FractalViewer movie' + (vr ? VR_OF[mov.vr][3] : ''), mark: vr ? mov.vr : '', picture: S.bg.kind === 'image' ? engine.pic : null, most: PC.has.most, signal: abort.signal,
      onProgress: (text, k) => { $('bar').value = k * 0.15; $('coverSub').textContent = text; } });
    id = job.id; $('stop').textContent = 'Stop'; let s;
    for (;;) { // the PC has all it needs now: it goes on also if this page is closed
      s = await pcRender.how(id); if (s.error) throw new Error(s.error); if (s.finished) break; if (stopNow) throw new DOMException('Stopped', 'AbortError');
      $('bar').value = 0.15 + 0.85 * s.done / job.frames; $('coverSub').textContent = `The PC is drawing: frame ${s.done} of ${job.frames}. It goes on if you close this page.`; await new Promise((r) => setTimeout(r, 400));
    }
    const made = s.name || String(s.file || "").split(/[\\/]/).pop() || "the movie"; PC.last = { id, name: made, folder: PC.has.folder }; say(`Done: ${made}, in ${PC.has.folder}`, 8000);
  } catch (err) {
    if (id) pcRender.drop(id); if (err.name === 'AbortError') say('Stopped.', 2000); else { console.warn(err); say(err.message || 'The movie could not be made.', 8000); }
  } finally { clearInterval(watch); busy = false; $('cover').hidden = true; $('cover').classList.remove('film'); $('stop').textContent = 'Stop'; changed(); panel(); }
}
/* A finished picture or movie, to look at, share and save. */
function show(file, about) {
  const film_ = file.type.startsWith('video'), img = $('sheet').querySelector('img'), video = $('sheet').querySelector('video'), url = URL.createObjectURL(file);
  URL.revokeObjectURL($('save').href); img.hidden = film_; video.hidden = !film_; if (film_) { img.removeAttribute('src'); video.src = url; } else { video.removeAttribute('src'); img.src = url; }
  picture = file; $('save').href = url; $('save').download = file.name; $('about').textContent = about; $('how').textContent = film_ ? 'Tap Share, then Save Video, to have it in Photos.' : 'Press and hold the picture to save it to Photos.';
  $('share').hidden = !navigator.canShare?.({ files: [file] }); $('sheet').hidden = false;
}
let picture = null, stopNow = false;
$('shot').onclick = () => { if (brush) return; tab = 'Picture'; panel(); };
/* Where the tap for the focus lies, shown while lens blur is in use. */
function mark() {
  const m = $('focus'), r = view.getBoundingClientRect(), high = Math.min(r.height, r.width * 1.35);
  m.hidden = !(tab === 'Picture' && pic.blur > 0);
  m.style.left = view.offsetLeft + r.width / 2 + pic.focus[0] * high / 2 + 'px'; m.style.top = view.offsetTop + r.height / 2 - pic.focus[1] * high / 2 + 'px';
}
function pictureSize(size = pic.size) {
  const lim = engine.limits(), d = Math.min(2, devicePixelRatio || 1), sw = innerWidth * d, sh = innerHeight * d; // the whole screen, as in full screen
  const [a, b] = pic.shape === 'screen' ? [sw, sh] : pic.shape.split(':').map(Number), ratio = a / b;
  const long = size === 'screen' ? Math.max(sw, sh) : size;
  let W = ratio >= 1 ? long : long * ratio, H = ratio >= 1 ? long / ratio : long;
  W = Math.max(16, Math.round(W / 2) * 2); H = Math.max(16, Math.round(H / 2) * 2);
  return { W, H, fits: Math.max(W, H) <= lim.side && W * H <= lim.area };
}
async function makePicture(o) {
  if (busy) return null;
  const [, samples, steps, shadow, rough] = QUALITY[pic.q], { W, H } = pictureSize();
  busy = true; stopNow = false; $('cover').hidden = false; $('bar').value = 0; $('coverText').textContent = `${W} × ${H}, ${QUALITY[pic.q][0].toLowerCase()}`; $('coverSub').textContent = '';
  let awake = null; try { awake = await navigator.wakeLock?.request('screen'); } catch { /* the screen may sleep */ }
  try {
    const canvas = await engine.render(moment(), { W, H, samples, steps, shadow, rough, blur: pic.blur, soft: pic.soft, shift: pic.shift, focus: pic.focus, stop: () => stopNow, ...o }, (k, text) => { $('bar').value = k; $('coverSub').textContent = text; });
    const type = pic.type === 'jpeg' ? 'image/jpeg' : 'image/png';
    const blob = await new Promise((r) => canvas.toBlob(r, type, 0.95));
    const size = [canvas.width, canvas.height]; canvas.width = canvas.height = 0; // its memory back at once
    if (!blob) throw new Error('big');
    show(new File([blob], `FractalViewer ${size[0]}x${size[1]}.${pic.type === 'jpeg' ? 'jpg' : 'png'}`, { type }), `${size[0]} × ${size[1]} · ${(blob.size / 1e6).toFixed(1)} MB`);
    return blob;
  } catch (err) {
    const why = err && err.message;
    if (why === 'stop') say('Stopped.', 2000);
    else if (why === 'lost') say('The graphics gave up. Try a smaller size or a lower quality.', 6000);
    else if (why === 'sky') say('This device cannot draw the background in a finished picture. Turn it off and try again.', 6000);
    else if (why === 'big') say('Too large for this device. Try a smaller size.', 6000);
    else { console.warn(err); say('The picture could not be made.', 4000); }
    return null;
  } finally { busy = false; $('cover').hidden = true; try { awake?.release(); } catch { /* gone already */ } engine.forget(); changed(); }
}
$('stop').onclick = () => { stopNow = true; $('coverSub').textContent = 'Stopping…'; };
$('share').onclick = () => navigator.share({ files: [picture] }).catch(() => {});
$('closeSheet').onclick = () => { $('sheet').querySelector('video').pause(); $('sheet').hidden = true; };

// ---------- what is behind the fractal ----------
/* One picture of one's own is kept in the browser, beside everything else. */
const shelf = (mode, ask) => new Promise((done, fail) => {
  const open = indexedDB.open('fractalviewer', 1); open.onupgradeneeded = () => open.result.createObjectStore('kept'); open.onerror = () => fail(open.error);
  open.onsuccess = () => { const db = open.result, t = db.transaction('kept', mode), q = ask(t.objectStore('kept')); t.oncomplete = () => { db.close(); done(q.result); }; t.onerror = t.onabort = () => { db.close(); fail(t.error); }; };
});
async function usePicture(file, keepIt) {
  const url = URL.createObjectURL(file), img = new Image(); img.src = url;
  try { await img.decode(); } finally { URL.revokeObjectURL(url); }
  const k = Math.min(1, Math.min(4096, engine.limits().side) / Math.max(img.naturalWidth, img.naturalHeight));
  const c = el('canvas', { width: Math.max(1, Math.round(img.naturalWidth * k)), height: Math.max(1, Math.round(img.naturalHeight * k)) }); c.getContext('2d').drawImage(img, 0, 0, c.width, c.height);
  const tiny = el('canvas', { width: 8, height: 8 }), g = tiny.getContext('2d', { willReadFrequently: true }); g.drawImage(c, 0, 0, 8, 8);
  const d = g.getImageData(0, 0, 8, 8).data, avg = [0, 1, 2].map((n) => { let v = 0; for (let i = n; i < d.length; i += 4) v += (d[i] / 255) ** 2.2 / 64; return v; });
  engine.picture(c, avg);
  if (keepIt) { S.bg.wrap = Math.abs(c.width / c.height - 2) < 0.05 ? 'round' : 'flat'; shelf('readwrite', (st) => st.put(file, 'background')).catch(() => say('No room to keep the picture here after you close the app.', 4000)); }
  changed(); if (tab === 'Background') panel();
}
try { shelf('readonly', (st) => st.get('background')).then((file) => file && usePicture(file, false)).catch(() => {}); } catch { /* no storage here */ }
function addObject(type) {
  const b = S.bg; if (b.objects.filter((o) => o.type === type).length >= MOST) { say('Four of each is the most.', 2500); return; }
  // the first sun stands where the light already comes from, so the fractal looks as it did; everything else comes in a corner of the view
  const g = shotNow().gpu, n = b.objects.length, first = type === 'sun' && !b.objects.some((q) => q.type === 'sun'), high = Math.min(view.height, view.width * 1.35);
  const x = [-1, 1, 1, -1][n % 4] * 0.72 * view.width / high * g.fovT, y = [1, 1, -1, -1][n % 4] * 0.66 * view.height / high * g.fovT;
  const o = newObject(type, { ...placeOf(first ? g.sunDir : g.camFwd.map((v, i) => v + g.camRight[i] * x + g.camUp[i] * y)), ...(type === 'sun' && !first ? { light: 0.25 } : {}) }); b.objects.push(o); objAt = o.id; redo();
  if (first && b.lit) say('The sun stands where the light came from.', 5000);
}
function objectDials(o) {
  const b = S.bg, tone = (v) => (v < 0.2 ? 'red' : v < 0.4 ? 'orange' : v < 0.55 ? 'yellow' : v < 0.75 ? 'white' : 'blue'), kinds = OBJECTS[o.type].kinds;
  const own = { sun: [on(o, 'temp', 'Colour', 0, 1, tone), on(o, 'bright', 'Brightness', 0, 1, plus), on(o, 'rays', 'Rays', 0, 1, pct), on(o, 'light', 'Light on the shape', 0, 1, pct)],
    planet: [on(o, 'rings', 'Rings', 0, 1, pct), on(o, 'tip', 'Rings open', -80, 80, deg), on(o, 'lean', 'Leaning', -90, 90, deg), on(o, 'spin', 'Turned round itself', -180, 180, deg), on(o, 'air', 'Air', 0, 1, pct), on(o, 'hue', 'Colour', -180, 180, deg)],
    galaxy: [on(o, 'bright', 'Brightness', 0, 1, plus), on(o, 'lean', 'Seen from the side', 0, 88, deg), on(o, 'turn', 'Turned', -180, 180, deg), o.kind === 'elliptical' ? null : on(o, 'arms', 'Arms', 2, 6, num, true), on(o, 'hue', 'Colour', -180, 180, deg)] }[o.type];
  return [kinds ? seg(kinds, o.kind, (v) => { o.kind = v; redo(); }) : null,
    row(btn('Into the middle of the view', () => { Object.assign(o, placeOf(shotNow().gpu.camFwd)); redo(); }), o.type === 'sun' ? null : btn('Another one', () => { o.seed = Math.floor(Math.random() * 1000); redo(); }), btn('Remove', () => { b.objects = b.objects.filter((q) => q !== o); objAt = null; redo(); })),
    on(o, 'az', 'Round', -180, 180, deg), on(o, 'el', 'Up and down', -90, 90, deg), on(o, 'size', 'Size', 0, 1, pct), ...own];
}

// ---------- the panel ----------
function el(tag, at = {}, ...kids) {
  const e = document.createElement(tag);
  for (const [k, v] of Object.entries(at)) if (k.startsWith('on')) e[k] = v; else if (v !== false && v !== undefined) e.setAttribute(k, v === true ? '' : v);
  e.append(...kids.flat().filter((x) => x !== null && x !== undefined && x !== false));
  return e;
}
const btn = (name, go, at = {}) => el('button', { type: 'button', onclick: go, ...at }, name);
const head = (t) => el('h3', {}, t), note = (t) => el('p', { class: 'note' }, t), row = (...k) => el('div', { class: 'row' }, ...k);
const seg = (choices, now, pick) => el('div', { class: 'seg' }, ...choices.map(([v, n]) => btn(n, () => pick(v), { class: v === now ? 'on' : '' })));
const pct = (v) => Math.round(v * 100) + '%', deg = (v) => Math.round(v) + '°', num = (v) => (Math.round(v * 100) / 100).toString(), plus = (v) => (Math.abs(v - 0.5) < 0.005 ? '0' : (v > 0.5 ? '+' : '−') + Math.round(Math.abs(v - 0.5) * 200));
function dial(name, value, lo, hi, set, fmt = num, whole = false) {
  const out = el('output', {}, fmt(value)), input = el('input', { type: 'range', min: lo, max: hi, step: whole ? 1 : (hi - lo) / 1000, 'aria-label': name });
  input.value = value;
  input.oninput = () => { const v = Number(input.value); set(v); out.textContent = fmt(v); changed(); };
  return el('label', { class: 'dial' }, el('span', {}, name), out, input);
}
/* The movie's breathing: the shape swings while the movie plays and in the rendered file. */
function breathing(save) {
  const b = mov.breath, s = (v) => (v < 10 ? Math.round(v * 10) / 10 : Math.round(v)) + ' s', time = (k, name, lo, hi) => dial(name, Math.log2(b[k]), Math.log2(lo), Math.log2(hi), (v) => { b[k] = 2 ** v; save(); }, (v) => s(2 ** v));
  const shown = b.depth > 0, depth = dial('Depth', b.depth, 0, 1, (v) => { b.depth = v; save(); }, (v) => (v > 0 ? pct(v) : 'Off'));
  depth.querySelector('input').addEventListener('change', () => { if (shown !== b.depth > 0) panel(); }); // the other dials come and go when the finger lets go
  return [head('Breathing'), depth,
    ...(b.depth > 0 ? [seg(MODES, b.mode, (v) => { b.mode = v; save(); panel(); }),
      b.mode === 'pulse' ? null : time('pace', 'One breath takes', 1, 120),
      b.mode === 'steady' ? null : time('step', b.mode === 'ladder' ? 'Slow and fast, one of each, takes' : 'One pulse takes', 0.5, 60),
      dial('From simple to complex: measures that change', b.count, 1, 6, (v) => { b.count = v; save(); }, String, true),
      note(b.mode === 'steady' ? 'The shape changes all through the movie and never stops. Keyframes after the first will not look exactly as you set them.' : b.mode === 'ladder' ? 'The change goes slowly, then fast, then slowly again. Keyframes after the first will not look exactly as you set them.' : 'The shape swells and comes back to rest, each time another way. A keyframe looks as you set it when a pulse ends there.')] : [note('The shape changes by itself while the movie plays. It is seen in Play and in the rendered movie.')])];
}
/* Fractals and movie sets as files, to keep anywhere and to move between devices. A movie set is the keyframes and the settings, not the film. */
async function saveFile(name, kind, what) {
  const blob = new Blob([JSON.stringify({ app: 'FractalViewer', kind, ...what })], { type: 'application/json' });
  if (window.showSaveFilePicker) try {
    const h = await window.showSaveFilePicker({ suggestedName: name, types: [{ description: 'FractalViewer ' + kind, accept: { 'application/json': ['.json'] } }] }), w = await h.createWritable(); await w.write(blob); await w.close(); say('Saved as ' + h.name, 3000); return;
  } catch (err) { if (err && err.name === 'AbortError') return; }
  const a = el('a', { href: URL.createObjectURL(blob), download: name }); document.body.append(a); a.click(); a.remove(); setTimeout(() => URL.revokeObjectURL(a.href), 10000); say('Saved with your downloads as ' + name, 4000);
}
/* Either kind opens from either button: the file says what it is. */
function takeFile(x) {
  if (!x || x.app !== 'FractalViewer') throw new Error('not ours');
  if (x.kind === 'fractal') { S = whole(clone(x.state)); phase = 0; stopPlay(); redo(); say('Opened the fractal' + (S.bg.kind === 'image' && !engine.pic ? '. Its background picture is not in the file: choose it again under Background.' : '.'), 5000); return; }
  if (x.kind === 'movie') { stopPlay(); const before = reel.keys; reel.keys = []; takeMovie(x.movie || {}); if (!reel.keys.length) { reel.keys = before; throw new Error('no keyframes'); } reel.at = -1; reel.sel.clear(); reel.gone = null; keepMovie(); tab = 'Movie'; redo(); say(`Opened the movie set: ${reel.keys.length} keyframes.`, 4000); return; }
  throw new Error('kind');
}
function openFile() {
  const i = el('input', { type: 'file', accept: '.json,application/json', hidden: true, onchange: async () => { const f = i.files[0]; i.remove(); if (!f) return; try { takeFile(JSON.parse(await f.text())); } catch (err) { console.warn(err); say('That is not a FractalViewer file, or it could not be read.', 5000); } } });
  document.body.append(i); i.click();
}
const fileName = (t) => t.replace(/[\\/:*?"<>|]+/g, ' ').trim() || 'fractal';
/* A dial on one key of an object. */
const on = (o, k, name, lo, hi, fmt, whole) => dial(name, o[k], lo, hi, (v) => { o[k] = v; }, fmt, whole);
function tile(name, is, pic, go) { return el('button', { type: 'button', class: 'tile' + (is ? ' on' : ''), onclick: go }, pic, el('span', {}, name)); }
const redo = () => { changed(); panel(); };

/* The fractal becomes another; light and colours stay, camera and space are the new shape's own. */
function reshape(g) {
  const newShape = g.shape !== S.f.shape;
  if (newShape || !g.scene?.camera) g.scene = { look: clone(S.f.scene.look), space: spaceOf(g.shape), camera: camOf(g.shape) };
  S.f = own(F.cleanFractal(g)); phase = 0; redo();
}
function setShape(shape) { reshape({ ...F.loose(S.f), shape, p: {}, iter: undefined, scene: undefined, near: 0.5, land: 0, tilt: 0, angle: 0, move: S.f.move === 'fly' && !F.canFly({ shape }) ? 'orbit' : S.f.move }); }
function setCombo(c) {
  const g = F.cleanFractal({ ...clone(c), kick: 'off', move: c.move || 'orbit', pace: F.ownPace(c.move || 'orbit') });
  S.f = own(g); phase = 0; redo();
}
const faceTile = (name, is, face, go) => { const c = el('canvas', { width: 128, height: 128 }); const paintIt = () => c.getContext('2d').drawImage(face, 0, 0); paintIt(); (face.ready || F.faceReady()).then(() => requestAnimationFrame(paintIt)); return tile(name, is, c, go); };
function shapes(now, go) {
  const groups = [...new Set(F.SHAPES.map((s) => s.group))];
  return groups.flatMap((g) => [head(g), el('div', { class: 'tiles' }, ...F.SHAPES.filter((s) => s.group === g).map((s) => faceTile(s.name, s.id === now, shapeFace(s.id), () => go(s.id))))]);
}
function surpriseAll() {
  const any = (l) => l[Math.floor(Math.random() * l.length)], shape = any(F.SHAPES).id, colours = any(F.COLOURS).id;
  const f = F.newFractal({ shape, colours }); F.surprise(f); S.f = own(f); phase = 0; redo();
}
function wheel(n, make_) { // small pictures of the fractal itself, once its shader is there
  const tiles = make_(); const shot = () => { const list_ = tiles.map((t) => t.f), pics = engine.minis(list_, n, clock * 2); if (!pics) { if (tiles[0].c.isConnected) setTimeout(shot, 300); return; } pics.forEach((p, i) => tiles[i].c.getContext('2d').putImageData(p, 0, 0)); };
  setTimeout(shot, 30); return tiles;
}
const hex = () => '#' + [0, 1, 2].map(() => Math.floor(Math.random() * 256).toString(16).padStart(2, '0')).join('');
const grad = (stops) => `background:linear-gradient(90deg,${[...stops].sort((a, b) => a.p - b.p).map((s) => `${s.c} ${s.p * 100}%`).join(',')})`;

const PANELS = {
  Shape() {
    const f = S.f, at = F.comboOf(f);
    return [row(btn('Surprise me', surpriseAll, { class: 'main' }), f.b ? btn('Take B out', () => reshape(F.withB(F.loose(S.f), null))) : null),
      head('Ready-made pairs'), el('div', { class: 'tiles' }, ...F.COMBOS.map(([name, c], i) => faceTile(name, at === i, F.comboFace(i), () => setCombo(c)))),
      ...shapes(at < 0 && !f.b ? f.shape : '', setShape)];
  },
  Combine() {
    const f = S.f, b = f.b;
    const pick = (id) => reshape(F.withB(S.f, id));
    if (!b) return [note(`Choose a second shape to put together with ${F.calledShape(f.shape)}.`), ...shapes('', pick)];
    const how = F.HOWS.find(([h]) => h === b.how);
    return [row(btn('Swap A and B', () => reshape(F.swapped(S.f)), { class: 'main' }), btn('Take B out', () => reshape(F.withB(S.f, null)))),
      seg(F.HOWS.map(([h, n]) => [h, n]), b.how, (v) => { b.how = v; if (v === 'beside' && !b.x && !b.y && !b.z) b.x = 1.6; redo(); }),
      b.how === 'beside' ? note('The two stand beside each other, each as it is. Move B with the dials below; zoom out to see both.') : null,
      F.endless(f) ? null : seg(F.TILES, b.tile, (v) => { b.tile = v; redo(); }),
      how[2] ? on(b, 'amount', how[2], 0, 1, pct) : null, on(b, 'size', 'Size of B', 0, 1, plus), on(b, 'turn', 'B turned', -180, 180, deg),
      on(b, 'y', 'B up and down', -8, 8), on(b, 'x', 'B sideways', -8, 8), on(b, 'z', 'B back and forth', -8, 8), on(b, 'fat', 'B thicker', 0, 1, pct), on(b, 'tint', 'B’s own colours', 0, 1, pct),
      head('Shape B'), ...shapes(b.shape, pick)];
  },
  Form() {
    const f = S.f, of = f.b && part === 'b' ? f.b : f;
    return [f.b ? seg([['a', 'A: ' + F.calledShape(f.shape)], ['b', 'B: ' + F.calledShape(f.b.shape)]], part, (v) => { part = v; panel(); }) : null,
      ...F.shapeSliders(of).map((s) => dial((s.key === 'iter' ? iterName(of.shape) : s.name) + (s.unit ? ` (${s.unit})` : ''), s.value, s.lo, s.hi, (v) => F.setShape(of, s.key, v), num, s.whole)),
      on(f, 'morph', 'Breathes by itself', 0, 1, pct),
      row(btn('Surprise me', () => { if (of === f) { const { b, ...a } = f; F.surprise(a); } else F.surprise(of); redo(); }), btn('As it was', () => { of.p = {}; of.iter = undefined; redo(); }))];
  },
  Colour() {
    const f = S.f, l = f.scene.look, pal = l.palette;
    const presets = wheel(96, () => F.COLOURS.map((c) => ({ id: c.id, name: c.name, c: el('canvas', { width: 96, height: 96 }), f: { ...f, colours: c.id, scene: { ...f.scene, look: lookFor(f.shape, c.id) } } })));
    const paint = (stops) => { pal.stops = stops; redo(); };
    const strip = el('i', { style: grad(pal.stops) }), live = () => strip.setAttribute('style', grad(pal.stops));
    return [head('Colour and light, ready made'),
      el('div', { class: 'tiles' }, ...presets.map((t) => tile(t.name, f.colours === t.id, t.c, () => { f.colours = t.id; f.scene.look = lookFor(f.shape, t.id); redo(); }))),
      head('Your own colours'), el('div', { class: 'tile pal' }, strip),
      ...pal.stops.map((s, i) => el('div', { class: 'stop' },
        el('input', { type: 'color', value: s.c, 'aria-label': `Colour ${i + 1}`, oninput: (e) => { s.c = e.target.value; live(); changed(); } }),
        el('input', { type: 'range', min: 0, max: 1, step: 0.005, value: s.p, 'aria-label': `Place of colour ${i + 1}`, oninput: (e) => { s.p = Number(e.target.value); live(); changed(); } }),
        pal.stops.length > 2 ? btn('−', () => paint(pal.stops.filter((q) => q !== s)), { 'aria-label': `Remove colour ${i + 1}` }) : null)),
      row(pal.stops.length < 8 ? btn('+ Colour', () => paint([...pal.stops, { p: 1, c: hex() }])) : null,
        btn('Random', () => paint([0, 0.25, 0.5, 0.75, 1].map((p) => ({ p, c: hex() })))), btn('Reverse', () => paint(pal.stops.map((s) => ({ p: 1 - s.p, c: s.c })).reverse()))),
      head('How they lie on the shape'),
      seg(Schema.COLOR_SOURCES.map((c) => [c.id, c.label]), pal.source, (v) => { pal.source = v; redo(); }),
      seg(Schema.WRAPS.map((c) => [c.id, c.label]), pal.wrap, (v) => { pal.wrap = v; redo(); }),
      seg(Schema.INTERPS.map((c) => [c.id, c.label]), pal.interp, (v) => { pal.interp = v; redo(); }),
      on(l, 'palScale', 'Repeats', 0.05, 8), on(l, 'palOffset', 'Shift', 0, 1, pct), on(f, 'hue', 'Hue', -180, 180, deg), on(f, 'flow', 'Colours flow', 0, 1, pct),
      head('Palettes'), el('div', { class: 'tiles pal' }, ...Palettes.PRESETS.map((p) => tile(p.name, false, el('i', { style: grad(p.stops) }), () => paint(clone(p.stops)))))];
  },
  Light() {
    const f = S.f, l = f.scene.look;
    const colour = (k, name) => el('label', { class: 'stop' }, el('input', { type: 'color', value: l[k], oninput: (e) => { l[k] = e.target.value; changed(); } }), el('span', {}, name));
    const look = (k) => { const d = Schema.LOOK_NUM[k]; return on(l, k, d.label, d.min, d.max); };
    const bg = S.bg, behind = bg.kind === 'stars' || (bg.kind === 'image' && engine.pic), sun = behind && bg.lit ? bg.objects.find((q) => q.type === 'sun') : null; // a sun in the background is the light
    return [on(f, 'light', behind ? 'Light on the shape' : 'Light', 0, 1, plus), on(f, 'glow', 'Glow', 0, 1, plus), on(f, 'haze', 'Haze', 0, 1, plus),
      behind ? note('The background has its own Brightness, under Background.') : null,
      head('Sun and shadow'), ...(sun ? [note('Sun 1 in the background is the light here. Where it stands and its colour are set under Background.'), on(sun, 'light', 'Sun 1: light on the shape', 0, 1, pct)] : ['sun', 'sunAz', 'sunEl'].map(look)), ...['fill', 'ambient', 'specular', 'ao'].map(look),
      row(btn(l.shadows ? 'Shadows on' : 'Shadows off', () => { l.shadows = !l.shadows; redo(); }, { class: l.shadows ? 'on' : '' }), behind ? null : btn(l.fogMatch ? 'Haze takes the sky’s colour' : 'Haze has its own colour', () => { l.fogMatch = !l.fogMatch; redo(); })),
      head(behind ? 'Light colours' : 'Sky and light colours'), el('div', { class: 'row' }, ...Object.entries(Schema.LOOK_COLORS).filter(([k]) => !(sun && k === 'sunColor') && !(behind && ['bgTop', 'bgBottom', 'fogColor'].includes(k))).map(([k, n]) => colour(k, n))),
      head(behind ? 'Picture: the shape and the background' : 'Picture'), ...['exposure', 'contrast', 'saturation', 'vignette', 'fog', 'glow'].map(look),
      seg(Schema.TONEMAPS.map((c) => [c.id, c.label]), l.tonemap, (v) => { l.tonemap = v; redo(); }),
      row(btn('As it was', () => { const stops = l.palette; f.scene.look = { ...lookFor(f.shape, f.colours), palette: stops }; Object.assign(f, { light: 0.5, glow: 0.5, haze: 0.5 }); redo(); }))];
  },
  Space() {
    const f = S.f, s = f.scene.space;
    const d = { repeat: ['Repeat spacing', 0, 12], twist: ['Twist', -2, 2], bound: ['Cut to a ball', 0, 12], detail: ['Surface detail (lower is finer)', 0.25, 4], step: ['Step (lower if holes show)', 0.2, 1.2] };
    return [...Object.entries(d).map(([k, [n, lo, hi]]) => on(s, k, n, lo, hi)), row(btn('As it was', () => { f.scene.space = spaceOf(f.shape); redo(); }))];
  },
  Background() {
    const b = S.bg, o = b.objects.find((q) => q.id === objAt) || null, count = {};
    const kinds = seg([['none', 'None'], ['stars', 'Universe'], ['image', 'Picture']], b.kind, (v) => { b.kind = v; redo(); });
    if (b.kind === 'none') return [kinds, note('The fractal has the sky set under Light. Universe puts stars, the Milky Way, glowing gas, galaxies, planets and suns behind it, all worked out from numbers and sharp in any size. Picture puts one of your own there.')];
    const pick = el('input', { type: 'file', accept: 'image/*', hidden: true, onchange: (e) => { const file = e.target.files[0]; if (file) usePicture(file, true).catch(() => say('That picture could not be read.', 4000)); } });
    const sky = b.kind === 'stars' ? [
      row(btn('Surprise me', () => { const g = shotNow().gpu; surpriseBg(b, { fwd: g.camFwd, right: g.camRight, up: g.camUp }); objAt = null; redo(); }, { class: 'main' }), btn('Another sky', () => { b.seed = Math.floor(Math.random() * 1000); redo(); })),
      on(b, 'level', 'Brightness', 0, 1, plus),
      head('Stars'), on(b, 'density', 'How many', 0, 1, pct), on(b, 'size', 'Size', 0, 1, pct), on(b, 'colour', 'Colours', 0, 1, pct), on(b, 'glint', 'Glints on the bright ones', 0, 1, pct),
      head('Milky Way and gas'), on(b, 'milky', 'Milky Way', 0, 1, pct), on(b, 'dust', 'Dark dust', 0, 1, pct), on(b, 'gas', 'Glowing gas', 0, 1, pct), on(b, 'gasSize', 'Size of the clouds', 0, 1, pct), on(b, 'gasHue', 'Colour of the gas', -180, 180, deg),
      head('The whole sky turned'), on(b, 'turn', 'Round', -180, 180, deg), on(b, 'tilt', 'Tilted', -90, 90, deg)]
      : [row(btn(engine.pic ? 'Choose another picture' : 'Choose a picture', () => pick.click(), { class: 'main' }), pick),
        engine.pic ? null : note('Until a picture is chosen the fractal keeps its own sky.'),
        seg([['flat', 'Flat behind'], ['round', 'All round (360° picture)']], b.wrap, (v) => { b.wrap = v; redo(); }), on(b, 'level', 'Brightness', 0, 1, plus),
        ...(b.wrap === 'round' ? [on(b, 'turn', 'Round', -180, 180, deg), on(b, 'tilt', 'Tilted', -90, 90, deg)] : [])];
    return [kinds, ...sky,
      head('Suns, planets and galaxies'), row(btn('+ Sun', () => addObject('sun')), btn('+ Planet', () => addObject('planet')), btn('+ Galaxy', () => addObject('galaxy'))),
      b.objects.length ? seg(b.objects.map((q) => [q.id, `${OBJECTS[q.type].name} ${(count[q.type] = (count[q.type] || 0) + 1)}`]), o && o.id, (id) => { objAt = objAt === id ? null : id; panel(); }) : note('They can be put anywhere in the sky. A sun also lights the fractal, and the planets, from where it stands.'),
      ...(o ? objectDials(o) : []),
      b.objects.some((q) => q.type === 'sun') ? row(btn(b.lit ? 'Suns light the shape' : 'Suns do not light the shape', () => { b.lit = !b.lit; redo(); }, { class: b.lit ? 'on' : '' })) : null,
      b.objects.some((q) => q.type === 'sun') && b.lit ? note('The first sun takes the place of the sun set under Light, shadows and all. More suns each add their own. Planets are lit by the first sun.') : null];
  },
  View() {
    const f = S.f, c = f.scene.camera;
    return [note('One finger turns. Two fingers zoom, move and roll. Double tap puts the view back. The left stick flies forwards, back and to the sides, the right one up, down and round.'),
      seg(F.MOVES.filter(([m]) => m !== 'fly' || F.canFly(f)), f.move, (v) => { f.move = v; if (v === 'orbit') f.pace = F.ownPace(v); else if (v !== 'still') f.pace = 0.5; phase = 0; redo(); }),
      f.move === 'still' ? null : on(f, 'pace', f.move === 'orbit' || f.move === 'fly' ? 'Speed' : 'How much', 0, f.move === 'orbit' || f.move === 'fly' ? 2 : 1, pct),
      F.isPlanet(f) ? on(f, 'land', 'Fly-in', 0, 1, pct) : null, on(f, 'near', 'Closeness', FAR, F.isPlanet(f) ? 1 : 1.75, plus),
      on(f, 'angle', 'Turned', -180, 180, deg), on(f, 'tilt', 'From above', -90, 90, deg), on(c, 'roll', 'Roll', -180, 180, deg), on(c, 'fov', 'Lens (field of view)', 10, 120, deg),
      row(btn('Reset the view', home))];
  },
  Filters() {
    const fs = filtersOf(S.look), put = () => setFilters(S.look, fs); filterAt = clamp(filterAt, 0, Math.max(0, fs.length - 1)); // one after the other, as in Syn
    const e = fs[filterAt];
    return [fs.length > 1 ? seg(fs.map((x, i) => [i, `${i + 1}. ${defOf(x.id).name}`]), filterAt, (i) => { filterAt = i; panel(); }) : fs.length ? null : note('Tap a filter; tap it again to take it away. Tap more to lay them over each other, up to six; each works on what the one before made.'),
      reel.on || reel.keys.length ? row(btn(toAll ? 'In all keyframes: on' : 'In all keyframes: off', () => { toAll = !toAll; if (toAll) spread(); panel(); }, { class: toAll ? 'on' : '' })) : null,
      reel.on || reel.keys.length ? note(toAll ? `The filters here are in all ${reel.keys.length} keyframes of the movie, with the settings they have here. Removing one here takes it out of them all. Other filters a keyframe has are left alone.` : 'Turn on to put the filters here into every keyframe of the movie, and to change or remove them in all at once.') : null,
      e ? settings(e, () => { const [was] = fs.splice(filterAt, 1); put(); if (toAll) spread([was.id]); redo(); }, (n) => { fs[filterAt] = n; put(); }) : null,
      ...effectTiles('filter', fs.map((x) => x.id), (id) => {
        if (!id) { if (toAll) { const was = fs.map((x) => x.id); fs.length = 0; put(); spread(was); } fs.length = 0; } else { const i = fs.findIndex((x) => x.id === id); if (i >= 0) { fs.splice(i, 1); if (toAll) { put(); spread([id]); } filterAt = Math.min(filterAt, Math.max(0, fs.length - 1)); } else if (fs.length < 6) { fs.push({ ...make(id), kick: 'off' }); filterAt = fs.length - 1; } else say('Six is the most. Remove one first.', 2500); }
        put(); redo(); })];
  },
  FX() {
    const fx = S.look.fx; fxAt = clamp(fxAt, 0, Math.max(0, fx.length - 1));
    const e = fx[fxAt];
    return [fx.length ? seg(fx.map((x, i) => [i, `${i + 1}. ${defOf(x.id).name}`]), fxAt, (i) => { fxAt = i; panel(); }) : note('Tap effects to stack them, up to six; tap one again to take it away.'),
      e ? settings(e, () => { fx.splice(fxAt, 1); redo(); }, (n) => { fx[fxAt] = n; }) : null,
      ...effectTiles('fx', fx.map((x) => x.id), (id) => {
        if (!id) S.look.fx = []; else { const i = fx.findIndex((x) => x.id === id); if (i >= 0) { fx.splice(i, 1); fxAt = Math.min(fxAt, Math.max(0, fx.length - 1)); } else if (fx.length < 6) { fx.push({ ...make(id), kick: 'off' }); fxAt = fx.length - 1; } else say('Six is the most. Remove one first.', 2500); }
        redo(); $('panel').scrollTop = 0;
      })];
  },
  Adjust() {
    const block = (get, set) => { const e = get(); return Object.entries(COLOUR.params).map(([k, [name]]) => dial(name, e.p[k], 0, 1, (v) => { e.p[k] = v; set(e); }, k === 'vig' ? pct : k === 'hue' ? (v) => deg((v - 0.5) * 360) : plus)); };
    const early = S.look.colour || make('colour');
    return [head('Before filter and FX'), ...block(() => early, (e) => { S.look.colour = e; }),
      head('Finish, over everything'), ...block(() => S.finish, () => {}),
      row(btn('Reset both', () => { S.look.colour = null; S.finish = make('colour'); redo(); }))];
  },
  Looks() {
    return [note('A look sets colour, filter and effects together.'),
      row(btn('No look', () => { S.look = emptyLook(); S.finish = make('colour'); redo(); }, { class: 'main' })),
      el('div', { class: 'row' }, ...STARTERS.map(([name, l]) => btn(name, () => { S.look = quiet(clone(l)); fxAt = 0; redo(); }))),
      dial('How much of the look', S.look.amount, 0, 1, (v) => { S.look.amount = v; }, pct)];
  },
  Picture() {
    const lim = engine.limits(), now = pictureSize(), q = (v) => `${QUALITY[v][0]} · ${QUALITY[v][1]} looks at each point`;
    const fits = (size) => { const p = pictureSize(size); return p.fits; };
    const said = el('p', { class: 'note' }), tell_ = () => { const p = pictureSize(); said.textContent = `${p.W} × ${p.H} points, ${(p.W * p.H / 1e6).toFixed(1)} megapixels. ${pic.q > 2 && p.W * p.H > 4e6 ? 'This one takes minutes; keep the app open.' : ''}`; };
    if (!now.fits) { pic.size = 'screen'; keepPic(); }
    tell_(); setTimeout(() => { if (said.isConnected) tell_(); }, 60); // the panel has taken its place by then
    return [head('Size'), seg(SIZES.filter(([v]) => v === 'screen' || fits(v)), pic.size, (v) => { pic.size = v; keepPic(); panel(); }),
      seg(SHAPES_OF, pic.shape, (v) => { pic.shape = v; if (!pictureSize().fits) pic.size = 'screen'; keepPic(); panel(); }), said,
      head('Quality, from fast to fabulous'), dial('Quality', pic.q, 0, QUALITY.length - 1, (v) => { pic.q = v; keepPic(); tell_(); }, q, true),
      head('Lens'), dial('Lens blur', pic.blur, 0, 1, (v) => { pic.blur = v; keepPic(); mark(); }, pct),
      dial('Sharp nearer or farther', pic.shift, -1, 1, (v) => { pic.shift = v; keepPic(); }, (v) => (Math.abs(v) < 0.02 ? 'where you tapped' : v < 0 ? 'nearer' : 'farther')),
      note('With lens blur on, tap the fractal where it should be sharp. Blur and soft shadows need Fine or better to be smooth.'),
      dial('Soft shadows', pic.soft, 0, 1, (v) => { pic.soft = v; keepPic(); }, pct),
      seg([['png', 'PNG (lossless)'], ['jpeg', 'JPEG (smaller)']], pic.type, (v) => { pic.type = v; keepPic(); panel(); }),
      row(btn('Make the picture', () => makePicture(), { class: 'main' }))];
  },
  Movie() {
    askPC(false); const n = reel.keys.length, live = shownKeys().length, group = chosenKeys(), { W, H } = movieSize(true), said = el('p', { class: 'note' }), save = () => { keepMovie(); tell_(); };
    const tell_ = () => { const f = framesIn(live, mov.between); said.textContent = `${W} × ${H} points. ` + (live > 1 ? `${live} keyframes${live < n ? ` (${n - live} hidden)` : ''}, ${f} frames, ${secs(f)}.` : n ? 'One keyframe; it takes two to make a movie.' : `${secs(mov.between)} from one keyframe to the next.`); };
    const pick = (k) => (v) => { mov[k] = v; save(); panel(); }, i = reel.at; tell_();
    return [row(btn(reel.on ? 'Stop' : n ? 'Go on with keyframes' : 'Start the movie', () => record(!reel.on), { class: reel.on || !n ? 'main' : '' }),
      live > 1 ? btn(reel.play ? 'Stop playing' : 'Play', () => (reel.play ? stopPlay() : playMovie())) : null, live > 1 ? btn('Render', () => makeMovie(), { class: 'main' }) : null),
      note(reel.on ? 'Fly, turn, zoom and change anything, then double tap the picture for each keyframe. Render whenever you like.' : 'Set the format, tap Start, then double tap the picture for each keyframe.'), said,
      n ? el('div', { class: 'tiles' }, ...reel.keys.map((k, j) => { const t = tile(String(j + 1) + (k.off ? ' · hidden' : ''), j === i, el('img', { src: k.pic, alt: `Keyframe ${j + 1}` }), (ev) => { if (!dragged) pickKey(j, ev); }); dragKey(t, j); if (reel.sel.has(j)) t.classList.add('sel'); if (k.off) t.classList.add('off'); t.oncontextmenu = (ev) => { ev.preventDefault(); keyMenu(j, ev.clientX, ev.clientY); }; return t; })) : null,
      n ? note('Drag a keyframe to another place with the mouse. Ctrl or Shift and a tap chooses several: they are dragged together. Right-click, or a long press, opens a menu. The Delete key deletes what is chosen.') : null,
      reel.gone ? row(btn(reel.gone.length === 1 ? 'Bring back the deleted keyframe' : `Bring back the ${reel.gone.length} deleted keyframes`, bringBack)) : null,
      group.length ? row(group.length === 1 ? btn('Replace with what is shown', () => { reel.keys[group[0]] = keyNow(); save(); panel(); }) : null, btn('◀ Earlier', () => moveKeys(group, -1)), btn('Later ▶', () => moveKeys(group, 1)), btn(group.every((j) => reel.keys[j].off) ? 'Show in the movie' : 'Hide from the movie', () => hideKeys(group)), btn(group.length === 1 ? `Delete ${group[0] + 1}` : `Delete ${group.length}`, () => deleteKeys(group))) : null,
      head('Format'), seg(SHAPES_OF, mov.shape, pick('shape')), head('Resolution'), seg(LINES, mov.lines, pick('lines')),
      head('Quality, from fast to fabulous'), dial('Render quality', mov.q, 0, MOVIE_Q.length - 1, (v) => { mov.q = v; save(); }, (v) => MOVIE_Q[v][0], true),
      head('Time'), dial('Frames between keyframes', mov.between, 1, 300, (v) => { mov.between = v; save(); }, (v) => `${v} · ${secs(v)}`, true),
      seg(RATES.map(([v, t]) => [v, t + ' a second']), mov.fps, pick('fps')), seg([[true, 'Smooth path'], [false, 'Even speed']], mov.smooth, pick('smooth')),
      ...breathing(save),
      head('For a headset (VR)'), seg(VR, mov.vr, pick('vr')),
      ...(mov.vr === 'off' ? [note('Makes a movie one can look round in, with a headset or by dragging on a phone or computer.')] : [seg(VR_SIZES, mov.vrSize, pick('vrSize')),
        mov.vr === '360' ? null : dial('Depth: how far apart the eyes are', mov.depth, 0, 1, (v) => { mov.depth = v; save(); }, plus),
        note((mov.vr === '360' ? 'All round, the same for both eyes.' : mov.vr === '360tb' ? 'All round and in depth: the left eye above the right.' : 'The front half, in depth: the left eye beside the right.') + ` The file is ${W} × ${H} points; Format and Resolution above are not used. The horizon is level, and the middle of the picture is the way you look. Play still shows the ordinary view. The file name ends in ${VR_OF[mov.vr][3]}, which headset players go by. Filters and FX that work on the edges or blur the picture can show a seam.`)]),
      ...(pcRender.canHave ? [head('On this PC, with Syn++'),
        ...(PC.has ? [n > 1 ? row(btn('Render with Syn++', () => makeMovieOnPC(), { class: 'main' })) : null, seg(PC.has.formats.map((f) => [f.id, f.name]), PC.format, (v) => { PC.format = v; keepPC(); panel(); }),
          note(`The PC makes the movie itself: the same picture, in sizes and kinds of video the browser cannot make, and it goes on with this page hidden or closed. The file is put in ${PC.has.folder}.`),
          mov.vr === 'off' ? null : PC.has.vr ? note('Syn++ also writes into the file that it is a headset movie and of which kind, so YouTube and players know without going by the name.')
            : row(note('This Syn++ is an older one: it makes the movie, but does not write into the file that it is for a headset. The newer one does.'), el('a', { href: pcRender.GET }, btn('Get the newer Syn++', () => {}, { tabIndex: -1 }))),
          PC.last ? row(btn(`Show “${PC.last.name}” in its folder`, () => pcRender.reveal(PC.last.id).catch(() => say('Syn++ no longer has it at hand. It is in ' + PC.last.folder, 6000)))) : null]
          : [row(btn('Look for Syn++', () => askPC(true)), el('a', { href: pcRender.GET }, btn('Get it for Windows', () => {}, { tabIndex: -1 }))),
            note(PC.why || (PC.known ? 'Syn++ is not open. Start it from the Start menu, then tap Look for Syn++.' : 'Syn++ is the program Syn uses on a PC. With it open, the PC makes the movie itself: large VR sizes, HEVC, AV1, ProRes, and it goes on while the browser is hidden.'))])] : []),
      head('The movie set as a file'), row(n ? btn('Save the movie set…', () => saveFile('FractalViewer movie set.movie.json', 'movie', { movie: { ...mov, keys: reel.keys } })) : null, btn('Open a movie set…', openFile)),
      note('The keyframes and all the settings here, without the film itself: open it later, or on another device, and render again.'),
      n ? row(btn('Delete all keyframes', (ev) => { const b = ev.currentTarget; if (b.dataset.sure !== '1') { b.dataset.sure = '1'; b.textContent = `Tap again to delete all ${n}`; return; } deleteKeys(reel.keys.map((_, j) => j)); })) : null];
  },
  Saved() {
    return [row(btn('Save this one', () => {
      engine.draw({ ...moment(), effort: 'still', scale: 0.5 });
      const c = el('canvas', { width: 128, height: 128 }), k = Math.min(view.width, view.height);
      c.getContext('2d').drawImage(view, (view.width - k) / 2, (view.height - k) / 2, k, k, 0, 0, 128, 128);
      const next = [{ name: F.shapeName(S.f), pic: c.toDataURL('image/jpeg', 0.8), state: clone(S) }, ...saved];
      if (write('fractalviewer-saved', next)) saved = next; else say('No room to save it here.', 3000);
      redo();
    }, { class: 'main' }), btn('Start over', () => { S = first(); phase = 0; redo(); })),
    head('As a file'), row(btn('Save to a file…', () => saveFile(fileName(F.shapeName(S.f)) + '.fractal.json', 'fractal', { state: clone(S) })), btn('Open a file…', openFile)),
    note('A file holds everything about the fractal: shape, colours, light, background, filters and FX. It can be kept anywhere and opened on another device. A background picture of your own is not in the file.'),
    head('In this browser'),
    saved.length ? el('div', { class: 'tiles' }, ...saved.map((s) => tile(s.name, false, el('img', { src: s.pic, alt: '' }), () => { try { S = whole(clone(s.state)); phase = 0; redo(); } catch { say('It could not be opened.', 3000); } }))) : note('Nothing saved yet. Saved ones stay in this browser.'),
    saved.length ? row(btn('Delete the one that is open', (ev) => { const b = ev.currentTarget; const now = JSON.stringify(S), i = saved.findIndex((s) => JSON.stringify(whole(clone(s.state))) === now); if (i < 0) { say('Open a saved one first, without changing it.', 3000); return; } if (b.dataset.sure !== '1') { b.dataset.sure = '1'; b.textContent = `Tap again to delete “${saved[i].name}”`; return; } saved.splice(i, 1); write('fractalviewer-saved', saved); panel(); })) : null];
  }
};

// ---------- filters and FX ----------
function settings(e, remove, put) {
  const d = defOf(e.id);
  return el('div', {}, row(el('b', {}, d.name), btn('Reset', () => { put({ ...make(e.id), kick: 'off', area: e.area }); redo(); }), btn('Remove', remove)),
    d.hint ? note(d.hint.replace(/ Press play to see it\.| press play to see them\./i, '')) : null,
    d.area ? row(btn(e.area ? 'Change the painted area' : 'Paint the area', () => paintArea(e)), e.area ? btn('Forget the area', () => { delete e.area; redo(); }) : null) : null,
    ...Object.entries(d.params).map(([k, [name, , show]]) => on(e.p, k, name, 0, 1, show || pct)),
    on(e, 'strength', 'Strength', 0, 1, pct));
}
/* Small pictures of each, made a few at a time so the phone is not held up. */
let tilesRun = 0;
function effectTiles(kind, now, go) {
  const run = ++tilesRun, ids = list(kind), groups = [...new Set(ids.map((id) => EFFECTS[id].group))];
  if (!groups.includes(group)) group = groups[0];
  const shown = ids.filter((id) => EFFECTS[id].group === group), cv = shown.map(() => el('canvas', { width: 96, height: 96 }));
  const src = el('canvas', { width: 96, height: 96 });
  let i = 0, tries = 0;
  const step = () => {
    if (run !== tilesRun || i >= shown.length) return;
    if (i === 0) { const p = engine.minis([S.f], 96, clock * 2); if (!p) { if ((tries += 1) < 40) setTimeout(step, 250); return; } src.getContext('2d').putImageData(p[0], 0, 0); }
    try { const [img] = engine.comp.tiles([{ effect: { ...make(shown[i]), kick: 'off' }, a: src }], 96, 1.3, 0); if (img) cv[i].getContext('2d').putImageData(img, 0, 0); } catch (err) { console.warn(shown[i], err); }
    i += 1; setTimeout(step, 30);
  };
  setTimeout(step, 30);
  const has = (id) => (Array.isArray(now) ? now.includes(id) : now === id);
  return [seg(groups.map((g) => [g, g]), group, (v) => { group = v; panel(); }),
    el('div', { class: 'tiles' }, tile(kind === 'fx' ? 'Remove all' : 'None', !now || !now.length, el('i'), () => go(null)), ...shown.map((id, k) => tile(EFFECTS[id].name, has(id), cv[k], () => go(id))))];
}

// ---------- painting the area of the Dissolve effects ----------
function paintArea(e) {
  const c = $('paint'), mask = blank(view.width, view.height);
  const old = e.area && pictureOf(e.area.png); if (old) mask.getContext('2d').drawImage(old, 0, 0, mask.width, mask.height);
  brush = { e, mask, erase: false, at: null }; c.width = mask.width; c.height = mask.height; c.hidden = false; $('paintBar').hidden = false;
  document.body.classList.add('painting'); tab = null; panel(); showMask(); say('Paint over what is to dissolve', 3000);
}
function showMask() { const g = $('paint').getContext('2d'); g.globalCompositeOperation = 'source-over'; g.drawImage(brush.mask, 0, 0); }
const spot = (ev) => { const r = $('paint').getBoundingClientRect(); return [(ev.clientX - r.left) / r.width, (ev.clientY - r.top) / r.height]; };
const daub = (ev) => { const p = spot(ev); stroke(brush.mask, brush.at || p, p, 0.06, brush.erase); brush.at = p; showMask(); };
$('paint').onpointerdown = (ev) => { $('paint').setPointerCapture(ev.pointerId); brush.at = null; daub(ev); };
$('paint').onpointermove = (ev) => { if (brush && brush.at) daub(ev); };
$('paint').onpointerup = $('paint').onpointercancel = () => { if (brush) brush.at = null; };
$('paintBar').onclick = (ev) => {
  const what = ev.target.dataset.p; if (!what || !brush) return;
  if (what === 'clear') { const g = brush.mask.getContext('2d'); g.fillStyle = '#000'; g.fillRect(0, 0, brush.mask.width, brush.mask.height); showMask(); return; }
  if (what !== 'done') { brush.erase = what === 'erase'; for (const b of $('paintBar').children) if (b.dataset.p !== 'done') b.classList.toggle('on', b.dataset.p === what); return; }
  const a = keep(copyOf(brush.mask)); if (a) brush.e.area = a; else delete brush.e.area;
  brush = null; $('paint').hidden = true; $('paintBar').hidden = true; tab = 'FX'; redo();
};

// ---------- tabs ----------
function panel() {
  const p = $('panel'), y = p.dataset.tab === tab ? p.scrollTop : 0;
  p.hidden = !tab; p.dataset.tab = tab || '';
  if (tab) { tilesRun += 1; p.replaceChildren(...PANELS[tab]().filter(Boolean)); p.scrollTop = y; } else p.replaceChildren();
  frame(); mark(); pill(); sticks();
  for (const b of $('tabs').children) { b.classList.toggle('on', b.textContent === tab); b.setAttribute('aria-pressed', b.textContent === tab); }
}
$('tabs').append(...Object.keys(PANELS).map((name) => btn(name, () => { if (brush) return; tab = tab === name ? null : name; panel(); })));
playFace(); panel(); size(); requestAnimationFrame(tick);
if (skyGone) say('It did not start last time, so the background is turned off.', 8000);
if ('serviceWorker' in navigator && location.protocol === 'https:') navigator.serviceWorker.register('sw.js').catch(() => {});
window.__viewer = { get state() { return S; }, cleanBg, engine, pic, makePicture, mov, reel, makeMovie, makeMovieOnPC, askPC, PC, moment, own, stick, room: () => room };
