/* FractalViewer: the fractals, filters and effects of Syn, without the video editing. */
import * as F from '../syn/js/fractal.js';
import { EFFECTS, COLOUR, STARTERS, defOf, make, defaults, emptyLook, cleanLook, list } from '../syn/js/effects.js';
import { blank, stroke, keep, copyOf, pictureOf } from '../syn/js/area.js';
import * as S_ from '../syn/vendor/fractal/schema.js';
import * as P_ from '../syn/vendor/fractal/palettes.js';
import * as M_ from '../syn/vendor/fractal/formulas.js';
import { Engine } from './engine.js';

const G = globalThis, Schema = S_.default || G.FVSchema, Palettes = P_.default || G.FVPalettes, Formulas = M_.default || G.FVFormulas;
const $ = (id) => document.getElementById(id), clone = (x) => structuredClone(x), clamp = (v, a, b) => Math.min(b, Math.max(a, v));

// ---------- state ----------
const camOf = (shape) => ({ ...Schema.defaultCamera(shape), orbit: 0 }), spaceOf = (shape) => Schema.defaultSpace(shape);
const lookFor = (shape, colours) => Schema.makeScene(shape, '', colours).look;
/* The fractal always carries its own light, space and camera (f.scene), so that all of them can be changed. */
function own(f) { f.scene ||= { look: lookFor(f.shape, f.colours), space: spaceOf(f.shape), camera: camOf(f.shape) }; return f; }
const quiet = (l) => { for (const e of [l.filter, ...l.fx]) if (e) e.kick = 'off'; return l; };
const first = () => ({ f: own(F.newFractal({ shape: 'mandelbulb', colours: 'doomsday', move: 'orbit' })), look: emptyLook(), finish: make('colour') });
function whole(x) {
  const look = quiet(cleanLook(x.look || {}));
  return { f: own(F.cleanFractal(x.f)), look, finish: (x.finish && cleanLook({ colour: x.finish }).colour) || make('colour') };
}
const read = (k, d) => { try { return JSON.parse(localStorage.getItem(k)) ?? d; } catch { return d; } };
const write = (k, v) => { try { localStorage.setItem(k, JSON.stringify(v)); return true; } catch { return false; } };
/* Twice in a row without ever getting a picture up: what was saved is left alone and it starts afresh. ?fresh in the address does the same. */
const tries = Number(read('fractalviewer-tries', 0)) || 0; write('fractalviewer-tries', tries + 1);
const afresh = tries >= 2 || /[?&]fresh\b/.test(location.search);
let S; try { S = whole((!afresh && read('fractalviewer', null)) || first()); } catch { S = first(); }
let saved = read('fractalviewer-saved', []), tab = null, part = 'a', fxAt = 0, group = null;
const QUALITY = [['Fast', 4, 300, 48, 1], ['Good', 9, 450, 64, 0.9], ['Fine', 20, 700, 96, 0.8], ['Superb', 48, 1000, 128, 0.65], ['Fabulous', 120, 1500, 200, 0.5]];
const SHAPES_OF = [['screen', 'Full screen'], ['1:1', 'Square'], ['4:5', '4:5'], ['9:16', '9:16'], ['16:9', '16:9'], ['3:2', '3:2']], SIZES = [['screen', 'Screen'], [1920, 'HD'], [2560, '2.5K'], [3840, '4K'], [5760, '6K'], [7680, '8K']];
const pic = { size: 'screen', shape: 'screen', q: 2, blur: 0, soft: 0, shift: 0, focus: [0, 0], type: 'png' };
{ const was = read('fractalviewer-picture', {}); for (const k of ['q', 'blur', 'soft', 'shift']) if (typeof was[k] === 'number' && Number.isFinite(was[k])) pic[k] = was[k]; pic.q = clamp(Math.round(pic.q), 0, QUALITY.length - 1); pic.blur = clamp(pic.blur, 0, 1); pic.soft = clamp(pic.soft, 0, 1); pic.shift = clamp(pic.shift, -1, 1);
  if (SIZES.some(([v]) => v === was.size)) pic.size = was.size; if (SHAPES_OF.some(([v]) => v === was.shape)) pic.shape = was.shape; if (was.type === 'jpeg') pic.type = 'jpeg'; if (Array.isArray(was.focus) && was.focus.length === 2 && was.focus.every(Number.isFinite)) pic.focus = was.focus.map((v) => clamp(v, -2, 2)); }
const keepPic = () => write('fractalviewer-picture', pic);
let saveLater = 0; const keepState = () => { clearTimeout(saveLater); saveLater = setTimeout(() => write('fractalviewer', S), 500); };

// ---------- drawing ----------
const pointers = new Map(); let brush = null;
const view = $('view'); let engine;
try { engine = new Engine(view); } catch (err) { $('msg').textContent = 'This browser cannot draw it (no WebGL2).'; throw err; }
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
  return { f: g, beats: clock * 2, x: k < 1 ? k : 2 - k, look: S.look, finish: S.finish, time: clock };
}
function changed() { dirty = true; sharp = false; touched = performance.now(); keepState(); }
engine.comp.onrestore = () => { engine.sheet = null; engine.is = ''; goneAt = 0; changed(); };
engine.comp.onready = () => { dirty = true; sharp = false; };
engine.comp.onbad = () => { say('This phone cannot draw that shape.', 4000); setTimeout(() => rescue(true), 0); };
let sayUntil = 0; function say(t, ms = 0) { $('msg').textContent = t; sayUntil = ms ? performance.now() + ms : 0; }

function size() {
  const d = Math.min(2, devicePixelRatio || 1), w = Math.max(2, Math.round(view.clientWidth * d)), h = Math.max(2, Math.round(view.clientHeight * d));
  if (view.width !== w || view.height !== h) { view.width = w; view.height = h; engine.forget(); changed(); }
}
new ResizeObserver(() => { size(); mark(); }).observe(view);
/* While a picture is being set up the fractal is shown in the very shape the picture will have, with the rest of the stage left dark. */
function frame() {
  const on = tab === 'Picture' && !document.body.classList.contains('full'), box = $('stage'), st = view.style;
  box.classList.toggle('framed', on);
  if (!on) { st.left = st.top = st.width = st.height = ''; return; }
  const top = $('top').offsetHeight, gap = 10, w = Math.max(40, box.clientWidth - 2 * gap), h = Math.max(40, box.clientHeight - top - gap), { W, H } = pictureSize(), k = Math.min(w / W, h / H);
  st.width = W * k + 'px'; st.height = H * k + 'px'; st.left = (box.clientWidth - W * k) / 2 + 'px'; st.top = top + (h - H * k) / 2 + 'px';
}
new ResizeObserver(() => frame()).observe($('stage'));
addEventListener('resize', () => { if (tab === 'Picture' && !busy) panel(); });

/* Always a way back: another start for the fractal, and new graphics if the phone has taken them away. */
function restart() { clearTimeout(saveLater); write('fractalviewer', S); write('fractalviewer-again', Date.now()); location.reload(); }
function rescue(shapeToo) {
  const f = S.f;
  if (shapeToo) S = first();
  else { S = { f: own(F.newFractal({ shape: f.shape, colours: f.colours })), look: emptyLook(), finish: make('colour') }; }
  phase = clock = flowed = 0; darkAt = 0; paused = matchMedia('(prefers-reduced-motion: reduce)').matches; playFace(); $('rescue').hidden = true; changed(); panel();
  if (engine.gone) restart();
}
$('rescue').onclick = () => rescue(false);
/* The phone has taken the graphics away. It mostly gives them back by itself; if not, the page is opened again, once. */
function gone(now) {
  goneAt ||= now;
  if (now - goneAt < 1500) return;
  if (Date.now() - read('fractalviewer-again', 0) > 30000) { restart(); return; }
  say('The phone stopped the graphics.'); $('rescue').hidden = false;
}
/* The eye never stays inside the shape, where all is dark: it backs out until it is free. */
function backOut(now) {
  const f = S.f; if (F.isPlanet(f) || f.near <= 0.5) { retreat = false; return; }
  if (!retreat && now - probed < 250) return;
  probed = now; const a = engine.ahead(); retreat = !!(a && a.inside);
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
  const active = moves() || pointers.size > 0 || now - touched < 250;
  if (!dirty && !active && sharp) return;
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

// ---------- fingers ----------
let from = null, moved = false, tapped = 0;
const snapshot = () => [...pointers.values()].map((p) => ({ ...p }));
function grab() {
  const c = S.f.scene.camera;
  from = { at: snapshot(), angle: S.f.angle, tilt: S.f.tilt, near: S.f.near, land: S.f.land, roll: c.roll, t: [c.tx, c.ty, c.tz], shot: engine.shot, free: F.isPlanet(S.f) ? null : engine.ahead() };
}
const pair = ([a, b]) => ({ d: Math.max(24, Math.hypot(b.x - a.x, b.y - a.y)), a: Math.atan2(b.y - a.y, b.x - a.x), x: (a.x + b.x) / 2, y: (a.y + b.y) / 2 });
/* Closer by this many doublings. Over a planet one comes down to the ground instead. */
function closer(doublings, at = from) {
  if (F.isPlanet(S.f)) {
    const land = at.land + doublings / 6.5;
    S.f.land = clamp(land, 0, 1); S.f.near = clamp(at.near + Math.min(0, land) * 6.5 / 4, -0.25, at.near > 0.5 ? at.near : 0.5);
  } else {
    let near = at.near + doublings / 4; const g = at.shot && at.shot.gpu, a = at.free;
    if (g && a && a.way < Infinity && near > at.near) { // no closer than just before the surface
      const d = Math.hypot(g.camPos[0] - at.t[0], g.camPos[1] - at.t[1], g.camPos[2] - at.t[2]), least = d - a.way + Math.min(a.way, 0.01 * a.size);
      if (least > 0) near = Math.min(near, at.near + Math.log2(d / least) / 4);
    }
    S.f.near = clamp(near, -0.25, 1.75);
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
  [c.tx, c.ty, c.tz] = from.t.map((t, i) => clamp(t - g.camRight[i] * dx * k + g.camUp[i] * dy * k, -10, 10));
}
view.addEventListener('pointerdown', (e) => {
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
  if (tab === 'Picture' && pic.blur > 0) { // a tap chooses what is sharp
    const r = view.getBoundingClientRect(), high = Math.min(r.height, r.width * 1.35);
    pic.focus = [(e.clientX - r.left - r.width / 2) / (high / 2), -(e.clientY - r.top - r.height / 2) / (high / 2)]; keepPic(); mark(); return;
  }
  const now = performance.now();
  if (now - tapped < 320) { home(); tapped = 0; } else tapped = now;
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
    picture = new File([blob], `FractalViewer ${size[0]}x${size[1]}.${pic.type === 'jpeg' ? 'jpg' : 'png'}`, { type });
    const img = $('sheet').querySelector('img'), url = URL.createObjectURL(blob); URL.revokeObjectURL(img.src); img.src = url;
    $('save').href = url; $('save').download = picture.name; $('about').textContent = `${size[0]} × ${size[1]} · ${(blob.size / 1e6).toFixed(1)} MB`;
    $('share').hidden = !navigator.canShare?.({ files: [picture] }); $('sheet').hidden = false;
    return blob;
  } catch (err) {
    const why = err && err.message;
    if (why === 'stop') say('Stopped.', 2000);
    else if (why === 'lost') say('The graphics gave up. Try a smaller size or a lower quality.', 6000);
    else if (why === 'big') say('Too large for this device. Try a smaller size.', 6000);
    else { console.warn(err); say('The picture could not be made.', 4000); }
    return null;
  } finally { busy = false; $('cover').hidden = true; try { awake?.release(); } catch { /* gone already */ } engine.forget(); changed(); }
}
$('stop').onclick = () => { stopNow = true; $('coverSub').textContent = 'Stopping…'; };
$('share').onclick = () => navigator.share({ files: [picture] }).catch(() => {});
$('closeSheet').onclick = () => { $('sheet').hidden = true; };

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
  return groups.flatMap((g) => [head(g), el('div', { class: 'tiles' }, ...F.SHAPES.filter((s) => s.group === g).map((s) => faceTile(s.name, s.id === now, F.shapeFace(s.id), () => go(s.id))))]);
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
      seg(F.HOWS.map(([h, n]) => [h, n]), b.how, (v) => { b.how = v; redo(); }),
      F.endless(f) ? null : seg(F.TILES, b.tile, (v) => { b.tile = v; redo(); }),
      on(b, 'amount', how[2], 0, 1, pct), on(b, 'size', 'Size of B', 0, 1, plus), on(b, 'turn', 'B turned', -180, 180, deg),
      on(b, 'y', 'B up and down', -1, 1), on(b, 'x', 'B sideways', -1, 1), on(b, 'z', 'B back and forth', -1, 1), on(b, 'fat', 'B thicker', 0, 1, pct), on(b, 'tint', 'B’s own colours', 0, 1, pct),
      head('Shape B'), ...shapes(b.shape, pick)];
  },
  Form() {
    const f = S.f, of = f.b && part === 'b' ? f.b : f;
    return [f.b ? seg([['a', 'A: ' + F.calledShape(f.shape)], ['b', 'B: ' + F.calledShape(f.b.shape)]], part, (v) => { part = v; panel(); }) : null,
      ...F.shapeSliders(of).map((s) => dial(s.name + (s.unit ? ` (${s.unit})` : ''), s.value, s.lo, s.hi, (v) => F.setShape(of, s.key, v), num, s.whole)),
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
    return [on(f, 'light', 'Light', 0, 1, plus), on(f, 'glow', 'Glow', 0, 1, plus), on(f, 'haze', 'Haze', 0, 1, plus),
      head('Sun and shadow'), ...['sun', 'sunAz', 'sunEl', 'fill', 'ambient', 'specular', 'ao'].map(look),
      row(btn(l.shadows ? 'Shadows on' : 'Shadows off', () => { l.shadows = !l.shadows; redo(); }, { class: l.shadows ? 'on' : '' }), btn(l.fogMatch ? 'Haze takes the sky’s colour' : 'Haze has its own colour', () => { l.fogMatch = !l.fogMatch; redo(); })),
      head('Sky and light colours'), el('div', { class: 'row' }, ...Object.entries(Schema.LOOK_COLORS).map(([k, n]) => colour(k, n))),
      head('Picture'), ...['exposure', 'contrast', 'saturation', 'vignette', 'fog', 'glow'].map(look),
      seg(Schema.TONEMAPS.map((c) => [c.id, c.label]), l.tonemap, (v) => { l.tonemap = v; redo(); }),
      row(btn('As it was', () => { const stops = l.palette; f.scene.look = { ...lookFor(f.shape, f.colours), palette: stops }; Object.assign(f, { light: 0.5, glow: 0.5, haze: 0.5 }); redo(); }))];
  },
  Space() {
    const f = S.f, s = f.scene.space;
    const d = { repeat: ['Repeat spacing', 0, 12], twist: ['Twist', -2, 2], bound: ['Cut to a ball', 0, 12], detail: ['Surface detail (lower is finer)', 0.25, 4], step: ['Step (lower if holes show)', 0.2, 1.2] };
    return [...Object.entries(d).map(([k, [n, lo, hi]]) => on(s, k, n, lo, hi)), row(btn('As it was', () => { f.scene.space = spaceOf(f.shape); redo(); }))];
  },
  View() {
    const f = S.f, c = f.scene.camera;
    return [note('One finger turns. Two fingers zoom, move and roll. Double tap puts the view back.'),
      seg(F.MOVES.filter(([m]) => m !== 'fly' || F.canFly(f)), f.move, (v) => { f.move = v; if (v === 'orbit') f.pace = F.ownPace(v); else if (v !== 'still') f.pace = 0.5; phase = 0; redo(); }),
      f.move === 'still' ? null : on(f, 'pace', f.move === 'orbit' || f.move === 'fly' ? 'Speed' : 'How much', 0, f.move === 'orbit' || f.move === 'fly' ? 2 : 1, pct),
      F.isPlanet(f) ? on(f, 'land', 'Fly-in', 0, 1, pct) : null, on(f, 'near', 'Closeness', -0.25, F.isPlanet(f) ? 1 : 1.75, plus),
      on(f, 'angle', 'Turned', -180, 180, deg), on(f, 'tilt', 'From above', -90, 90, deg), on(c, 'roll', 'Roll', -180, 180, deg), on(c, 'fov', 'Lens (field of view)', 10, 120, deg),
      row(btn('Reset the view', home))];
  },
  Filters() {
    const e = S.look.filter;
    return [e ? settings(e, () => { S.look.filter = null; redo(); }, (n) => { S.look.filter = n; }) : null,
      ...effectTiles('filter', e && e.id, (id) => { S.look.filter = id ? { ...make(id), kick: 'off' } : null; redo(); })];
  },
  FX() {
    const fx = S.look.fx; fxAt = clamp(fxAt, 0, Math.max(0, fx.length - 1));
    const e = fx[fxAt];
    return [fx.length ? seg(fx.map((x, i) => [i, `${i + 1}. ${defOf(x.id).name}`]), fxAt, (i) => { fxAt = i; panel(); }) : note('Tap effects to stack them, up to six.'),
      e ? settings(e, () => { fx.splice(fxAt, 1); redo(); }, (n) => { fx[fxAt] = n; }) : null,
      ...effectTiles('fx', fx.map((x) => x.id), (id) => {
        if (!id) S.look.fx = []; else { const i = fx.findIndex((x) => x.id === id); if (i >= 0) fxAt = i; else if (fx.length < 6) { fx.push({ ...make(id), kick: 'off' }); fxAt = fx.length - 1; } else say('Six is the most. Remove one first.', 2500); }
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
  Saved() {
    return [row(btn('Save this one', () => {
      engine.draw({ ...moment(), effort: 'still', scale: 0.5 });
      const c = el('canvas', { width: 128, height: 128 }), k = Math.min(view.width, view.height);
      c.getContext('2d').drawImage(view, (view.width - k) / 2, (view.height - k) / 2, k, k, 0, 0, 128, 128);
      const next = [{ name: F.shapeName(S.f), pic: c.toDataURL('image/jpeg', 0.8), state: clone(S) }, ...saved];
      if (write('fractalviewer-saved', next)) saved = next; else say('No room to save it here.', 3000);
      redo();
    }, { class: 'main' }), btn('Start over', () => { S = first(); phase = 0; redo(); })),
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
  const run = ++tilesRun, ids = list(kind).filter((id) => EFFECTS[id].group !== 'Rhythm'), groups = [...new Set(ids.map((id) => EFFECTS[id].group))];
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
  frame(); mark();
  for (const b of $('tabs').children) { b.classList.toggle('on', b.textContent === tab); b.setAttribute('aria-pressed', b.textContent === tab); }
}
$('tabs').append(...Object.keys(PANELS).map((name) => btn(name, () => { if (brush) return; tab = tab === name ? null : name; panel(); })));
playFace(); panel(); size(); requestAnimationFrame(tick);
if ('serviceWorker' in navigator && location.protocol === 'https:') navigator.serviceWorker.register('sw.js').catch(() => {});
window.__viewer = { get state() { return S; }, engine, pic, makePicture };
