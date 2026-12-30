/* Skud: the screen. The recipe (js/recipe.js) is what is being edited; js/engine.js makes the picture from it. */
import { EFFECTS } from '../syn/js/effects.js';
import { filterIds, fxIds } from './doom.js';
import { TOOLS, HUES, BLENDS, MAXPTS, MAXGRADS, curveValues } from './tools.js';
import { Engine, softens } from './engine.js';
import { fresh, clean, chain, idle, makeTool, makeFx, applyLook, lookOf, READY, MAXFILTERS, MAXFX, outSize, outToSrc, srcToOut, upright, inside, fitBox, fullBox } from './recipe.js';
import { applyHeal, chooseSource } from './heal.js';
import { pngWriter, withPpi } from './png16.js';
import { tiffWriter } from './tiff.js';

const VERSION = '0.3';
const $ = (id) => document.getElementById(id), cv = $('view'), ov = $('over'), og = ov.getContext('2d');
const clone = (x) => JSON.parse(JSON.stringify(x)), clamp = (v, a = 0, b = 1) => Math.min(b, Math.max(a, v));
const PHONE = matchMedia('(pointer:coarse)').matches && Math.min(screen.width, screen.height) < 700;
const LIMIT = PHONE ? 12e6 : 70e6; // the most pixels a photo is worked on with
let engine; try { engine = new Engine(cv); } catch (err) { $('drop').querySelector('p').textContent = err.message; throw err; }

let R = fresh(), photo = null, tab = 'looks', cur = null, bef = null, befKey = '', rev = 0, shownKey = '';
const view = { s: 1, cx: 0.5, cy: 0.5, fit: true };
const ui = { hold: false, split: false, splitX: 0.5, warn: false, local: 'points', sel: -1, gsel: -1, brush: 'light', bsize: 0.05, flow: 0.5, heal: 'heal', hsize: 0.012, match: true, srcPt: null, picking: null, hsl: 's', ch: 'm', open: {}, stroke: null, hover: null };
const keys = { space: false };

/* ---------- small things kept in the browser */
const db = new Promise((res, rej) => { const r = indexedDB.open('skud', 1); r.onupgradeneeded = () => r.result.createObjectStore('kv'); r.onsuccess = () => res(r.result); r.onerror = () => rej(r.error); });
const put = (k, v) => db.then((d) => new Promise((res, rej) => { const t = d.transaction('kv', 'readwrite'); t.objectStore('kv').put(v, k); t.oncomplete = res; t.onerror = () => rej(t.error); })).catch(() => {});
const get = (k) => db.then((d) => new Promise((res) => { const q = d.transaction('kv').objectStore('kv').get(k); q.onsuccess = () => res(q.result); q.onerror = () => res(undefined); })).catch(() => undefined);
let ownLooks = [];

/* ---------- messages */
let sayT = 0; function say(t, ms = 0) { $('msg').textContent = t; clearTimeout(sayT); if (ms) sayT = setTimeout(() => { $('msg').textContent = ''; }, ms); }
function el(tag, at = {}, ...kids) {
  const e = document.createElement(tag);
  for (const [k, v] of Object.entries(at)) { if (v === undefined || v === null || v === false) continue; if (k.startsWith('on')) e[k] = v; else if (k === 'class') e.className = v; else if (k === 'style') e.style.cssText = v; else e.setAttribute(k, v === true ? '' : v); }
  e.append(...kids.flat(5).filter((k) => k !== null && k !== undefined && k !== false)); return e;
}
const note = (t) => el('p', { class: 'note' }, t);
const btn = (t, go, at = {}) => el('button', { type: 'button', onclick: go, ...at }, t);
const seg = (opts, now, go) => el('div', { class: 'seg' }, opts.map(([v, name]) => btn(name, () => go(v), { class: v === now ? 'on' : '' })));
const signed = (n) => (n > 0 ? '+' + n : String(n));

/* ---------- undo, and what is kept */
let past = [], future = [], lastSaved = JSON.stringify(R), keepT = 0;
function keep() { clearTimeout(keepT); keepT = setTimeout(() => put('recipe', lastSaved), 400); }
function commit() { const s = JSON.stringify(R); if (s === lastSaved) return; past.push(lastSaved); if (past.length > 60) past.shift(); future = []; lastSaved = s; keep(); buttons(); }
function setR(s) { R = clean(JSON.parse(s)); lastSaved = s; healSync(); maskSync(); ui.sel = ui.gsel = -1; changed(false); panel(); keep(); buttons(); }
function undo() { if (!past.length) return; future.push(lastSaved); setR(past.pop()); }
function redo() { if (!future.length) return; past.push(lastSaved); setR(future.pop()); }
function buttons() {
  $('undo').disabled = !past.length; $('redo').disabled = !future.length; $('save').disabled = !photo;
  $('splitB').classList.toggle('on', ui.split); $('warnB').classList.toggle('on', ui.warn);
  const used = { light: ['light', 'curve'], colour: ['colour', 'hsl', 'spot', 'grade'], bw: ['bw'], local: ['local'], detail: ['denoise', 'detail', 'sharpen'], lens: ['lens'], finish: ['grain', 'edges', 'logo', 'texture'] };
  for (const b of $('tabs').children) { const id = b.dataset.tab; b.classList.toggle('used', id === 'filters' ? R.filters.length > 0 : id === 'air' ? R.fx.length > 0 : id === 'retouch' ? R.heal.length > 0 : id === 'crop' ? JSON.stringify(R.geo) !== JSON.stringify(fresh().geo) : (used[id] || []).some((t) => !idle(R.t[t]))); }
}

/* ---------- the photo */
let applied = [], mask = null, maskUrl;
async function openPhoto(file, o = {}) {
  say('Opening…'); let bmp;
  try { bmp = await createImageBitmap(file, { imageOrientation: 'from-image' }); } catch { say('That file could not be read as a picture.', 5000); return false; }
  const w = bmp.width, h = bmp.height, k = Math.min(1, engine.max / Math.max(w, h), Math.sqrt(LIMIT / (w * h)));
  const c = document.createElement('canvas'); c.width = Math.max(1, Math.round(w * k)); c.height = Math.max(1, Math.round(h * k));
  const g = c.getContext('2d', { willReadFrequently: true }); g.imageSmoothingQuality = 'high'; g.drawImage(bmp, 0, 0, c.width, c.height); bmp.close();
  const sk = Math.min(1, 1024 / Math.max(c.width, c.height)), small = document.createElement('canvas'); small.width = Math.max(1, Math.round(c.width * sk)); small.height = Math.max(1, Math.round(c.height * sk));
  small.getContext('2d', { willReadFrequently: true }).drawImage(c, 0, 0, small.width, small.height);
  photo = { canvas: c, g, w: c.width, h: c.height, small, name: (o.name || file.name || 'photo').replace(/\.[^.]+$/, '') };
  engine.setSource(c, c.width, c.height); applied = []; mask = null; maskUrl = undefined; befKey = '';
  if (!o.keep) { R = fresh(); past = []; future = []; lastSaved = JSON.stringify(R); put('photo', file); put('name', photo.name); keep(); }
  healSync(); maskSync(); view.fit = true; $('drop').hidden = true; resize(); panel(); buttons();
  say(k < 1 ? `Opened at ${c.width} × ${c.height}: the photo is ${w} × ${h}, more than this device can work on at once.` : `${w} × ${h}`, k < 1 ? 7000 : 2500);
  return true;
}
function healSync() {
  if (!photo) return; const want = R.heal.map((h) => JSON.stringify(h)); let n = 0, did = false;
  while (n < applied.length && n < want.length && applied[n].key === want[n]) n += 1;
  while (applied.length > n) { const a = applied.pop(); photo.g.putImageData(a.before, a.x, a.y); engine.patchSource(a.before, a.x, a.y, false); did = true; }
  for (let i = n; i < want.length; i += 1) { const r = applyHeal(photo.g, R.heal[i], photo.w, photo.h); applied.push({ key: want[i], x: r.x, y: r.y, before: r.before }); engine.patchSource(r.after, r.x, r.y, false); did = true; }
  if (did) { engine.mips(engine.src.tex, true); befKey = ''; }
}
/* The painted light: a grey picture in the photo's own shape; lighter than middle grey lightens, darker darkens. */
function maskCanvas() {
  if (!mask) { const k = 1024 / Math.max(photo.w, photo.h); mask = document.createElement('canvas'); mask.width = Math.max(1, Math.round(photo.w * k)); mask.height = Math.max(1, Math.round(photo.h * k)); const g = mask.getContext('2d'); g.fillStyle = 'rgb(128,128,128)'; g.fillRect(0, 0, mask.width, mask.height); }
  return mask;
}
function maskSync() {
  const url = R.t.local.d.paint; if (url === maskUrl || !photo) return; maskUrl = url;
  const m = maskCanvas(), g = m.getContext('2d'); g.globalAlpha = 1; g.fillStyle = 'rgb(128,128,128)'; g.fillRect(0, 0, m.width, m.height);
  if (url && url.startsWith('data:')) { const img = new Image(); img.onload = () => { if (maskUrl === url) g.drawImage(img, 0, 0, m.width, m.height); }; img.src = url; }
}

/* ---------- what is on the screen */
const vg = () => (tab === 'crop' ? { q: R.geo.q, flip: R.geo.flip, angle: 0, box: [0.5, 0.5, 1, 1] } : R.geo);
const fullSize = () => outSize(vg(), photo.w, photo.h);
const fitScale = () => { const [ow, oh] = fullSize(); return Math.min(cv.width / ow, cv.height / oh) * 0.95; };
const outScr = (u, v) => { const [ow, oh] = fullSize(); return [cv.width / 2 + (u - view.cx) * ow * view.s, cv.height / 2 + (v - view.cy) * oh * view.s]; };
const scrOut = (x, y) => { const [ow, oh] = fullSize(); return [view.cx + (x - cv.width / 2) / (ow * view.s), view.cy + (y - cv.height / 2) / (oh * view.s)]; };
const scrSrc = (x, y) => outToSrc(vg(), photo.w, photo.h, ...scrOut(x, y));
const srcScr = (xn, yn) => outScr(...srcToOut(vg(), photo.w, photo.h, xn, yn));
const dprNow = () => Math.min(window.devicePixelRatio || 1, 2);

function resize() {
  const r = $('stage').getBoundingClientRect(), d = dprNow(), w = Math.max(2, Math.round(r.width * d)), h = Math.max(2, Math.round(r.height * d));
  if (cv.width !== w || cv.height !== h) { cv.width = ov.width = w; cv.height = ov.height = h; }
  if (photo && view.fit) { view.s = fitScale(); view.cx = view.cy = 0.5; }
  changed(false);
}
function workSize(draft) {
  const [ow, oh] = fullSize(); let q = Math.min(1, view.s); if (!view.fit) q = q > 0.7 ? 1 : q > 0.35 ? 0.5 : q;
  if (draft) q = Math.min(q, 1500 / Math.max(ow, oh));
  q = Math.min(q, Math.sqrt(LIMIT / (ow * oh)), 1);
  return [Math.max(2, Math.round(ow * q)), Math.max(2, Math.round(oh * q))];
}
let dirty = 0, fullT = 0, histoAt = 0;
/* Something changed: a quick picture now, the full one when the hand has stopped. */
function changed(draft = true) { rev += 1; dirty = Math.max(dirty, draft ? 2 : 3); clearTimeout(fullT); if (draft) fullT = setTimeout(() => { dirty = Math.max(dirty, 3); }, 280); }
const viewR = () => ({ ...R, geo: vg() });
function paint(draft) {
  const [W, H] = workSize(draft), key = `${W}x${H}:${rev}`;
  if (key !== shownKey) { const s = engine.render(viewR(), W, H); if (cur && (cur.w !== W || cur.h !== H)) { engine.give(cur); engine.sweep(); } else engine.give(cur); cur = s; shownKey = key; }
  if (ui.hold || ui.split) { const k = `${W}x${H}:${tab === 'crop'}:${JSON.stringify(R.geo)}:${applied.length}`; if (k !== befKey || !bef) { engine.give(bef); bef = engine.render(viewR(), W, H, { plain: true }); befKey = k; } }
  present();
  if (performance.now() - histoAt > 90) { histoAt = performance.now(); histogram(); }
}
function present() {
  if (!cur) return; const [ow, oh] = fullSize(), v = { at: [view.cx, 1 - view.cy], span: [cv.width / (ow * view.s), cv.height / (oh * view.s)] }, b = (ui.hold || ui.split) && bef;
  engine.show(ui.hold && b ? bef : cur, v, { before: ui.split && b && !ui.hold ? bef : null, split: ui.splitX, warn: ui.warn });
  overlay(); $('zoom').textContent = `${Math.round(view.s / dprNow() * 100)} %  ·  ${ow} × ${oh}`;
}
function histogram() {
  const c = $('histo'); if (!cur || !c.offsetParent) return; const w = 96, h = Math.max(8, Math.round(96 * cur.h / cur.w)), px = engine.pixels(cur, w, h), g = c.getContext('2d'), bins = [new Float32Array(64), new Float32Array(64), new Float32Array(64)];
  for (let i = 0; i < px.length; i += 4) for (let k = 0; k < 3; k += 1) bins[k][px[i + k] >> 2] += 1;
  const all = bins.flatMap((b) => Array.from(b.subarray(1, 63))).sort((a, b) => a - b), top = Math.max(1, all[Math.floor(all.length * 0.97)] * 1.25);
  g.globalCompositeOperation = 'source-over'; g.fillStyle = '#0e0e10'; g.fillRect(0, 0, 256, 56); g.globalCompositeOperation = 'lighter';
  bins.forEach((b, k) => { g.fillStyle = ['#7a1c1c', '#1c6a1c', '#1c2c8a'][k]; g.beginPath(); g.moveTo(0, 56); for (let i = 0; i < 64; i += 1) g.lineTo(i * 4 + 2, 56 - Math.min(1, b[i] / top) * 54); g.lineTo(256, 56); g.fill(); });
  g.globalCompositeOperation = 'source-over'; g.fillStyle = '#e33'; if (bins.some((b) => b[63] > px.length / 4 * 0.004)) g.fillRect(250, 2, 4, 4); g.fillStyle = '#39f'; if (bins.some((b) => b[0] > px.length / 4 * 0.004)) g.fillRect(2, 2, 4, 4);
  ui.histo = bins;
}
function tick() {
  requestAnimationFrame(tick); if (!photo || engine.lost) return;
  try { if (dirty >= 2) { const d = dirty; dirty = 0; paint(d === 2); } else if (dirty === 1) { dirty = 0; present(); } thumbStep(); }
  catch (err) { console.error(err); say(String(err.message || err), 8000); }
}
const redraw = () => { dirty = Math.max(dirty, 1); };

/* ---------- small pictures on the tiles: the photo with a look or a filter, one a frame */
let jobs = [], run = 0;
function squareR(RR) { const [uw, uh] = upright(RR.geo, photo.w, photo.h), [bx, by, bw, bh] = RR.geo.box, side = Math.min(bw * uw, bh * uh); return { ...RR, geo: { ...RR.geo, box: [bx, by, side / uw, side / uh] } }; }
function thumb(make) { const c = el('canvas', { width: 132, height: 132 }); jobs.push({ c, make, run }); return c; }
function thumbStep() {
  const j = jobs.shift(); if (!j) return; if (j.run !== run || !photo) { jobs = jobs.filter((x) => x.run === run); return; }
  try { const s = engine.render(squareR(j.make()), 132, 132), px = engine.pixels(s, 132, 132); engine.give(s); j.c.getContext('2d').putImageData(new ImageData(px, 132, 132), 0, 0); } catch (err) { console.warn(err); }
}
const tile = (name, on, pic, go, more) => el('button', { type: 'button', class: 'tile' + (on ? ' on' : ''), onclick: go, title: more && more.title }, pic, el('span', {}, name), more && more.x);

/* ---------- sliders */
function dial(name, v, set, o = {}) {
  const out = el('output'), inp = el('input', { type: 'range', min: 0, max: 1, step: 0.001, value: v });
  const show = (x) => { out.textContent = o.fmt ? o.fmt(x) : o.kind === 'pm' ? signed(Math.round((x - 0.5) * 200)) : o.kind === 'hue' ? '●' : String(Math.round(x * 100)); if (o.kind === 'hue') out.style.color = `hsl(${x * 360} 85% 55%)`; };
  show(v);
  inp.oninput = () => { const x = +inp.value; show(x); set(x); changed(); if (o.live) o.live(); };
  inp.onchange = () => { commit(); };
  inp.ondblclick = () => { if (o.def === undefined) return; inp.value = o.def; show(o.def); set(o.def); changed(); commit(); };
  return el('label', { class: 'dial' + (o.kind === 'pm' ? ' pm' : ''), title: o.def !== undefined ? 'Double click to put it back' : undefined }, el('span', {}, name), out, inp);
}
function head(name, o = {}) {
  return el('h3', { class: o.off ? 'off' : '' }, el('span', {}, name), o.reset && btn('Reset', o.reset, { class: 'mini' }), o.toggle && btn(o.off ? 'Off' : 'On', o.toggle, { class: 'mini' + (o.off ? '' : ' on'), title: 'Switch this on and off to see what it does' }));
}
function toolHead(id, name) {
  const e = R.t[id];
  return head(name || TOOLS[id].name, { off: !!e.off, toggle: () => { if (e.off) delete e.off; else e.off = true; changed(); commit(); panel(); }, reset: () => { const on = e.on; R.t[id] = makeTool(id); if (id === 'bw') R.t[id].on = on; if (id === 'local') maskSync(); changed(); commit(); panel(); } });
}
function toolDials(id, only) { const e = R.t[id], d = TOOLS[id]; return (only || Object.keys(d.params)).map((k) => dial(d.params[k][0], e.p[k], (x) => { e.p[k] = x; }, { kind: d.params[k][2], def: d.params[k][1] })); }
const toolBlock = (id, name, only) => [toolHead(id, name), ...toolDials(id, only)];

/* ---------- panels */
const TABS = [['looks', 'Looks'], ['crop', 'Crop'], ['light', 'Light'], ['colour', 'Colour'], ['bw', 'B&W'], ['local', 'Local'], ['retouch', 'Retouch'], ['detail', 'Detail'], ['filters', 'Filters'], ['air', 'Air'], ['lens', 'Lens'], ['finish', 'Finish']];
function setTab(t) { const was = tab; tab = t; ui.picking = null; ui.stroke = null; if ((was === 'crop') !== (t === 'crop')) { view.fit = true; befKey = ''; resize(); } for (const b of $('tabs').children) b.classList.toggle('on', b.dataset.tab === t); panel(); redraw(); }
function panel() { const p = $('panel'), y = p.scrollTop; run += 1; jobs = []; p.replaceChildren(...(photo ? PANELS[tab]() : [note('Open a photo to begin.')]).flat(5).filter(Boolean)); p.scrollTop = y; buttons(); cursor(); }

const RATIOS = [[0, 'Free'], [-1, 'As shot'], [1, '1 : 1'], [4 / 5, '4 : 5'], [5 / 4, '5 : 4'], [3 / 2, '3 : 2'], [2 / 3, '2 : 3'], [16 / 9, '16 : 9'], [9 / 16, '9 : 16']];
const BWSETS = [['Even', {}], ['Red filter', { red: 0.78, yellow: 0.66, green: 0.4, cyan: 0.22, blue: 0.18, magenta: 0.6 }], ['Orange filter', { red: 0.68, yellow: 0.68, green: 0.46, cyan: 0.3, blue: 0.26, magenta: 0.55 }], ['Yellow filter', { red: 0.58, yellow: 0.68, green: 0.55, cyan: 0.38, blue: 0.34 }],
  ['Green filter', { red: 0.38, yellow: 0.6, green: 0.7, cyan: 0.5, blue: 0.36, magenta: 0.34 }], ['Blue filter', { red: 0.24, yellow: 0.3, green: 0.4, cyan: 0.64, blue: 0.76, magenta: 0.56 }], ['Weathered skin', { red: 0.3, yellow: 0.36, magenta: 0.36, blue: 0.56 }], ['Black sky', { cyan: 0.1, blue: 0.06, red: 0.6, yellow: 0.6 }]];

function stack(kind) {
  const list = kind === 'filter' ? R.filters : R.fx, ids = kind === 'filter' ? filterIds() : fxIds(), max = kind === 'filter' ? MAXFILTERS : MAXFX, groups = [...new Set(ids.map((id) => EFFECTS[id].group))];
  const rows = list.map((e, i) => {
    const d = EFFECTS[e.id], open = ui.open[kind] === i, move = (to) => { list.splice(to, 0, ...list.splice(i, 1)); ui.open[kind] = to; changed(); commit(); panel(); };
    return el('div', { class: 'fxrow' + (e.off ? ' off' : '') },
      el('div', {}, el('b', { onclick: () => { ui.open[kind] = open ? -1 : i; panel(); } }, `${i + 1}. ${d.name}`),
        btn(e.off ? 'Off' : 'On', () => { if (e.off) delete e.off; else e.off = true; changed(); commit(); panel(); }, { class: 'mini' + (e.off ? '' : ' on') }),
        i > 0 && btn('▲', () => move(i - 1), { class: 'mini', title: 'Earlier' }), i < list.length - 1 && btn('▼', () => move(i + 1), { class: 'mini', title: 'Later' }),
        btn('✕', () => { list.splice(i, 1); ui.open[kind] = -1; changed(); commit(); panel(); }, { class: 'mini', title: 'Take it off' })),
      open && [d.hint && note(d.hint), dial('How much of it', e.strength, (x) => { e.strength = x; }, { def: 1 }), ...Object.entries(d.params || {}).map(([k, v]) => dial(v[0], e.p[k], (x) => { e.p[k] = x; }, { def: v[1] })),
        softens(d) && dial('Soft, as on film', e.soft || 0, (x) => { e.soft = x; }, { def: 0 }),
        !('vary' in (d.params || {})) && dial('Another pattern', e.t || 0, (x) => { e.t = x; }, { def: 0 })]);
  });
  const has = (id) => list.some((e) => e.id === id);
  const pick = (id) => { const at = list.findIndex((e) => e.id === id); if (at >= 0) { list.splice(at, 1); ui.open[kind] = -1; } else { if (list.length >= max) { say(`No more than ${max} at once. Take one off first.`, 3500); return; } list.push(makeFx(id)); ui.open[kind] = list.length - 1; } changed(); commit(); panel(); };
  return [list.length ? [head(kind === 'filter' ? 'On the photo, in this order' : 'On the photo, in this order'), ...rows] : note(kind === 'filter' ? 'A filter gives the photo a look. Several can lie on top of each other; each has its own sliders and can be turned down.' : 'Air, light and what the lens does. Nothing here moves.'),
    ...groups.flatMap((g) => [head(g), el('div', { class: 'tiles' }, ids.filter((id) => EFFECTS[id].group === g).map((id) => tile(EFFECTS[id].name, has(id), thumb(() => (kind === 'filter' ? { ...viewR(), filters: [makeFx(id)], fx: [] } : { ...viewR(), fx: [makeFx(id)] })), () => pick(id), { title: EFFECTS[id].hint })))])];
}

function curveEditor() {
  const c = el('canvas', { id: 'curve', width: 480, height: 480 }), g = c.getContext('2d'), pts = () => R.t.curve.d[ui.ch];
  const draw = () => {
    g.fillStyle = '#0e0e10'; g.fillRect(0, 0, 480, 480); g.strokeStyle = '#26262b'; g.lineWidth = 1; g.beginPath(); for (let i = 1; i < 4; i += 1) { g.moveTo(i * 120, 0); g.lineTo(i * 120, 480); g.moveTo(0, i * 120); g.lineTo(480, i * 120); } g.moveTo(0, 480); g.lineTo(480, 0); g.stroke();
    if (ui.histo) { const b = ui.histo, top = Math.max(1, ...Array.from(b[1]).slice(1, 63)); g.fillStyle = '#1d1d22'; g.beginPath(); g.moveTo(0, 480); for (let i = 0; i < 64; i += 1) g.lineTo(i * 7.5 + 3.75, 480 - Math.min(1, Math.sqrt((b[0][i] + b[1][i] + b[2][i]) / 3 / top)) * 300); g.lineTo(480, 480); g.fill(); }
    const v = curveValues(pts(), 160); g.strokeStyle = { m: '#e9e7e4', r: '#e44', g: '#4c4', b: '#59f' }[ui.ch]; g.lineWidth = 2.5; g.beginPath(); for (let i = 0; i < 160; i += 1) g[i ? 'lineTo' : 'moveTo'](i / 159 * 480, 480 - v[i] * 480); g.stroke();
    g.fillStyle = '#fff'; for (const [x, y] of pts()) { g.beginPath(); g.arc(x * 480, 480 - y * 480, 7, 0, 7); g.fill(); }
  };
  const at = (e) => { const r = c.getBoundingClientRect(); return [clamp((e.clientX - r.left) / r.width), clamp(1 - (e.clientY - r.top) / r.height)]; };
  let grab = -1;
  c.onpointerdown = (e) => { const [x, y] = at(e), p = pts(); grab = p.findIndex((q) => Math.hypot(q[0] - x, q[1] - y) < 0.05); if (grab < 0) { p.push([x, y]); p.sort((a, b) => a[0] - b[0]); grab = p.findIndex((q) => q[0] === x && q[1] === y); changed(); } c.setPointerCapture(e.pointerId); draw(); };
  c.onpointermove = (e) => { if (grab < 0) return; const [x, y] = at(e), p = pts(), last = p.length - 1; p[grab] = [grab === 0 ? 0 : grab === last ? 1 : clamp(x, p[grab - 1][0] + 0.01, p[grab + 1][0] - 0.01), y]; changed(); draw(); };
  c.onpointerup = c.onpointercancel = () => { if (grab >= 0) commit(); grab = -1; };
  c.ondblclick = (e) => { const [x, y] = at(e), p = pts(), i = p.findIndex((q) => Math.hypot(q[0] - x, q[1] - y) < 0.05); if (i > 0 && i < p.length - 1) { p.splice(i, 1); changed(); commit(); draw(); } };
  draw();
  return [seg([['m', 'All'], ['r', 'Red'], ['g', 'Green'], ['b', 'Blue']], ui.ch, (v) => { ui.ch = v; panel(); }), c, note('Click to set a point and drag it; double click a point to take it away.')];
}

function overlayBlock(id) {
  const e = R.t[id], has = !!e.d.pic;
  return [toolHead(id), el('div', { class: 'row' }, btn(has ? 'Another picture…' : 'Choose a picture…', () => pickPicture(id)), has && btn('Take it away', () => { e.d.pic = null; engine.setPicture(id, null); put('pic:' + id, null); changed(); commit(); panel(); })),
    !has && note(id === 'logo' ? 'The band\'s logo, laid over the photo. A PNG with a see-through background is best; a black logo on white works with Multiply, a white one on black with Screen.' : 'A picture of a surface laid over the whole photo: scratched metal, concrete, paper, smoke.'),
    has && [el('div', { class: 'row' }, el('span', { class: 'dim' }, 'Laid on as'), el('select', { onchange: (ev) => { e.d.mode = +ev.target.value; changed(); commit(); } }, BLENDS.map((n, i) => el('option', { value: i, selected: i === e.d.mode }, n))), btn('Negative', () => { e.d.invert = !e.d.invert; changed(); commit(); panel(); }, { class: e.d.invert ? 'on' : '' })),
      ...toolDials(id), id === 'logo' && note('Drag the logo on the photo to move it.')]];
}

const PANELS = {
  looks: () => [
    note('A look sets light, colour, filters, grain and corners in one go. Crop, retouching and local light stay as they are. Everything it set can be changed afterwards.'),
    el('div', { class: 'tiles' }, tile('None', false, thumb(() => applyLook(clone(viewR()), {})), () => { applyLook(R, {}); changed(); commit(); panel(); }),
      READY.map(({ name, look }) => tile(name, false, thumb(() => applyLook(clone(viewR()), look)), () => { applyLook(R, look); changed(); commit(); panel(); say(name, 1500); }))),
    head('Your own'),
    ownLooks.length ? el('div', { class: 'tiles' }, ownLooks.map((l, i) => tile(l.name, false, thumb(() => applyLook(clone(viewR()), l.look)), () => { applyLook(R, l.look); changed(); commit(); panel(); },
      { x: btn('✕', (ev) => { ev.stopPropagation(); if (confirm(`Delete the look "${l.name}"?`)) { ownLooks.splice(i, 1); put('looks', ownLooks); panel(); } }, { class: 'x', title: 'Delete this look' }) }))) : note('None yet.'),
    el('div', { class: 'row' }, btn('Keep the look of this photo…', () => { const name = prompt('A name for the look:'); if (!name) return; ownLooks.push({ name: name.slice(0, 40), look: lookOf(R) }); put('looks', ownLooks); panel(); }, { title: 'Kept in this browser, among your own looks' }),
      btn('Start over', () => { if (!confirm('Take everything off this photo, crop and retouching too?')) return; R = fresh(); healSync(); maskSync(); changed(); commit(); panel(); })),
    head('As files'), note('A look file holds what a look sets and can be put on any photo. A work file holds everything done to this photo, crop and retouching too; the photo itself is not in it.'),
    el('div', { class: 'row' }, btn('Save the look…', () => saveText('look')), btn('Save the work…', () => saveText('work')), btn('Open a look or work file…', openText))
  ],
  crop: () => {
    const g = R.geo, [ow, oh] = outSize(g, photo.w, photo.h), setRatio = (r) => { g.ratio = r; const [uw, uh] = upright(g, photo.w, photo.h); if (r) fullBox(g, photo.w, photo.h, r < 0 ? uw / uh : r); changed(); commit(); panel(); };
    return [note('Drag the frame or its corners on the photo.'), seg(RATIOS, RATIOS.some(([v]) => v === g.ratio) ? g.ratio : 0, setRatio),
      dial('Straighten', (g.angle + 15) / 30, (x) => { g.angle = Math.round((x * 30 - 15) * 10) / 10; fitBox(g, photo.w, photo.h); }, { fmt: (x) => (x * 30 - 15).toFixed(1) + '°', def: 0.5, kind: 'pm' }),
      el('div', { class: 'row' }, btn('⟲ Turn left', () => { g.q = (g.q + 3) & 3; fullBox(g, photo.w, photo.h, g.ratio > 0 ? g.ratio : 0); changed(); commit(); view.fit = true; resize(); panel(); }), btn('⟳ Turn right', () => { g.q = (g.q + 1) & 3; fullBox(g, photo.w, photo.h, g.ratio > 0 ? g.ratio : 0); changed(); commit(); view.fit = true; resize(); panel(); }),
        btn('Mirror', () => { g.flip = !g.flip; changed(); commit(); panel(); }, { class: g.flip ? 'on' : '' }), btn('Reset', () => { R.geo = fresh().geo; changed(); commit(); view.fit = true; resize(); panel(); })),
      note(`The finished picture: ${ow} × ${oh} pixels (${(ow * oh / 1e6).toFixed(1)} megapixels).`)];
  },
  light: () => [...toolBlock('light'), toolHead('curve'), ...curveEditor(), ...toolDials('curve')],
  colour: () => {
    const h = R.t.hsl, key = ui.hsl;
    return [...toolBlock('colour'),
      head('Colour by colour', { off: !!h.off, toggle: () => { if (h.off) delete h.off; else h.off = true; changed(); commit(); panel(); }, reset: () => { R.t.hsl = makeTool('hsl'); changed(); commit(); panel(); } }),
      seg([['h', 'Shade'], ['s', 'Strength'], ['l', 'Brightness']], key, (v) => { ui.hsl = v; panel(); }),
      ...HUES.map(([name, hue], i) => { const d = dial(name, h.d[key][i] / 2 + 0.5, (x) => { h.d[key][i] = Math.round((x * 2 - 1) * 1000) / 1000; }, { kind: 'pm', def: 0.5 }); d.firstChild.prepend(el('i', { class: 'chip', style: `background:hsl(${hue * 360} 80% 50%)` })); return d; }),
      toolHead('spot'), el('div', { class: 'row' }, btn(ui.picking === 'spot' ? 'Now click the colour on the photo' : 'Pick the colour from the photo', () => { ui.picking = ui.picking === 'spot' ? null : 'spot'; panel(); }, { class: ui.picking === 'spot' ? 'on' : '' })),
      ...toolDials('spot').map((d, i) => { if (i === 1) d.querySelector('output').style.color = `hsl(${R.t.spot.p.hue * 360} 85% 55%)`; return d; }),
      ...toneBlock()];
  },
  bw: () => {
    const e = R.t.bw;
    return [el('div', { class: 'row' }, btn(e.on ? 'Black and white: on' : 'Make it black and white', () => { e.on = !e.on; changed(); commit(); panel(); }, { class: e.on ? 'on main' : 'main' })),
      e.on && [note('How bright each colour of the photo becomes, as a coloured glass in front of the lens would decide. A red filter darkens skies and lifts faces; a blue one roughens skin.'),
        seg(BWSETS.map(([n], i) => [i, n]), -1, (i) => { e.p = { ...makeTool('bw').p, ...BWSETS[i][1] }; changed(); commit(); panel(); }),
        dial('How much of it', e.strength, (x) => { e.strength = x; }, { def: 1 }), ...toolDials('bw')],
      ...toneBlock()];
  },
  local: () => {
    const L = R.t.local, d = L.d, p = d.pts[ui.sel], gr = d.grads[ui.gsel];
    const pd = (name, key, o = {}) => dial(name, o.plain ? p[key] : (p[key] || 0) / 2 + 0.5, (x) => { p[key] = o.plain ? x : Math.round((x * 2 - 1) * 1000) / 1000; }, o.plain ? { def: o.def } : { kind: 'pm', def: 0.5 });
    const gd = (name, key) => dial(name, (gr[key] || 0) / 2 + 0.5, (x) => { gr[key] = Math.round((x * 2 - 1) * 1000) / 1000; }, { kind: 'pm', def: 0.5 });
    return [toolHead('local', 'Light put on by hand'), seg([['points', 'Points'], ['slopes', 'Slopes'], ['brush', 'Brush']], ui.local, (v) => { ui.local = v; panel(); redraw(); }),
      ui.local === 'points' && [note(`Click the photo to set a point (up to ${MAXPTS}), then say what happens round it. It can keep to the colour it was set on: a face without the wall behind it.`),
        d.pts.length ? el('div', { class: 'seg list' }, d.pts.map((_, i) => btn(String(i + 1), () => { ui.sel = i; panel(); redraw(); }, { class: i === ui.sel ? 'on' : '' }))) : null,
        p && [pd('Size', 'r', { plain: true, def: 0.25 }), pd('Only this colour', 'sel', { plain: true, def: 0 }), pd('Exposure', 'ex'), pd('Contrast', 'co'), pd('Saturation', 'sa'), pd('Structure', 'st'), pd('Warmth', 'wa'),
          el('div', { class: 'row' }, btn('Take this point away', () => { d.pts.splice(ui.sel, 1); ui.sel = Math.min(ui.sel, d.pts.length - 1); changed(); commit(); panel(); }))]],
      ui.local === 'slopes' && [note(`Drag across the photo: the change is full where you start and gone where you let go (up to ${MAXGRADS}). For a heavy sky, drag from the top down.`),
        d.grads.length ? el('div', { class: 'seg list' }, d.grads.map((_, i) => btn(String(i + 1), () => { ui.gsel = i; panel(); redraw(); }, { class: i === ui.gsel ? 'on' : '' }))) : null,
        gr && [gd('Exposure', 'ex'), gd('Contrast', 'co'), gd('Saturation', 'sa'), gd('Warmth', 'wa'), el('div', { class: 'row' }, btn('Take this slope away', () => { d.grads.splice(ui.gsel, 1); ui.gsel = Math.min(ui.gsel, d.grads.length - 1); changed(); commit(); panel(); }))]],
      ui.local === 'brush' && [note('Paint light on or off: eye sockets darker, a face out of the dark, a bright shirt down. Hold Space and drag to move the photo.'),
        seg([['light', 'Lighten'], ['dark', 'Darken'], ['erase', 'Rub out']], ui.brush, (v) => { ui.brush = v; panel(); }),
        dial('Brush size', ui.bsize * 4, (x) => { ui.bsize = Math.max(0.004, x / 4); }, { live: redraw, fmt: (x) => String(Math.round(x * 100)) }), dial('Each stroke', ui.flow, (x) => { ui.flow = x; }), ...toolDials('local'),
        el('div', { class: 'row' }, btn('Clear what is painted', () => { d.paint = null; maskSync(); changed(); commit(); panel(); }, { disabled: !d.paint }))]];
  },
  retouch: () => [
    note('Paint over what should go: a spot, a cable, a sign. It is filled from beside it, with its light bent to fit. Hold Space and drag to move the photo.'),
    seg([['heal', 'Find the piece itself'], ['copy', 'I choose where from']], ui.heal, (v) => { ui.heal = v; ui.srcPt = null; panel(); redraw(); }),
    ui.heal === 'copy' && note(ui.srcPt ? 'Now paint. Alt + click (or the button below) chooses another place.' : 'First Alt + click the place to copy from (or use the button below, then click).'),
    ui.heal === 'copy' && el('div', { class: 'row' }, btn(ui.picking === 'src' ? 'Now click the place to copy from' : 'Choose where from', () => { ui.picking = ui.picking === 'src' ? null : 'src'; panel(); }, { class: ui.picking === 'src' ? 'on' : '' })),
    dial('Brush size', ui.hsize * 10, (x) => { ui.hsize = Math.max(0.002, x / 10); }, { live: redraw, fmt: (x) => String(Math.round(x * 100)) }),
    el('div', { class: 'row' }, btn('Bend its light to fit', () => { ui.match = !ui.match; panel(); }, { class: ui.match ? 'on' : '' })),
    el('div', { class: 'row' }, btn('Take the last one back', () => { R.heal.pop(); healSync(); changed(); commit(); panel(); }, { disabled: !R.heal.length }), btn('Take them all back', () => { R.heal = []; healSync(); changed(); commit(); panel(); }, { disabled: !R.heal.length })),
    note(`${R.heal.length} retouched.`)
  ],
  detail: () => [note('Noise and sharpening live in the camera\'s own pixels: judge them at 100 %.'), ...toolBlock('denoise'), ...toolBlock('detail'), ...toolBlock('sharpen')],
  filters: () => stack('filter'),
  air: () => stack('fx'),
  lens: () => [toolHead('lens'), el('div', { class: 'row' }, btn(ui.picking === 'lens' ? 'Now click where the middle is' : 'Set the middle on the photo', () => { ui.picking = ui.picking === 'lens' ? null : 'lens'; panel(); }, { class: ui.picking === 'lens' ? 'on' : '' })), ...toolDials('lens')],
  finish: () => [...toolBlock('grain'), ...toolBlock('edges'), ...overlayBlock('logo'), ...overlayBlock('texture')]
};
function toneBlock() { return [toolHead('grade'), note('A tint in the shadows, the middle and the highlights: selenium or sepia for black and white, a cold or sick cast for colour.'), ...toolDials('grade')]; }
async function pickPicture(id) {
  const f = $('file2'); f.value = ''; f.onchange = async () => {
    const file = f.files[0]; if (!file) return; let bmp; try { bmp = await createImageBitmap(file, { premultiplyAlpha: 'none' }); } catch { say('That file could not be read as a picture.', 4000); return; }
    engine.setPicture(id, bmp); R.t[id].d.pic = id; put('pic:' + id, file); changed(); commit(); panel();
  }; f.click();
}

/* ---------- what is drawn over the photo: the crop frame, points, slopes, brushes */
function cropCorners(g = R.geo) { const [uw, uh] = upright(g, photo.w, photo.h), [bx, by, bw, bh] = g.box, a = g.angle * Math.PI / 180, c = Math.cos(a), s = Math.sin(a); return [[-1, -1], [1, -1], [1, 1], [-1, 1]].map(([i, j]) => { const dx = i * bw * uw / 2, dy = j * bh * uh / 2; return outScr((bx * uw + dx * c - dy * s) / uw, (by * uh + dx * s + dy * c) / uh); }); }
function overlay() {
  const g = og, d = dprNow(); g.setTransform(1, 0, 0, 1, 0, 0); g.clearRect(0, 0, ov.width, ov.height); if (!photo) return; g.lineWidth = 1.5 * d;
  if (tab === 'crop') {
    const c = cropCorners(); g.fillStyle = 'rgba(0,0,0,.62)'; g.beginPath(); g.rect(0, 0, ov.width, ov.height); g.moveTo(...c[0]); for (const i of [3, 2, 1]) g.lineTo(...c[i]); g.closePath(); g.fill('evenodd');
    g.strokeStyle = '#fff'; g.beginPath(); g.moveTo(...c[0]); for (const i of [1, 2, 3]) g.lineTo(...c[i]); g.closePath(); g.stroke();
    g.strokeStyle = 'rgba(255,255,255,.35)'; g.lineWidth = d; g.beginPath(); for (const t of [1 / 3, 2 / 3]) { const m = (a, b) => [a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t]; g.moveTo(...m(c[0], c[1])); g.lineTo(...m(c[3], c[2])); g.moveTo(...m(c[0], c[3])); g.lineTo(...m(c[1], c[2])); } g.stroke();
    g.fillStyle = '#fff'; for (const p of c) { g.beginPath(); g.arc(p[0], p[1], 6 * d, 0, 7); g.fill(); }
  }
  const scale = view.s * Math.min(photo.w, photo.h);
  if (tab === 'local' && ui.local === 'points') R.t.local.d.pts.forEach((p, i) => { const [x, y] = srcScr(p.x, p.y), on = i === ui.sel; g.strokeStyle = on ? '#fff' : 'rgba(255,255,255,.5)'; if (on) { g.setLineDash([6 * d, 5 * d]); g.beginPath(); g.arc(x, y, p.r * scale, 0, 7); g.stroke(); g.setLineDash([]); }
    g.fillStyle = on ? '#b3191f' : 'rgba(20,20,22,.8)'; g.beginPath(); g.arc(x, y, 9 * d, 0, 7); g.fill(); g.stroke(); g.fillStyle = '#fff'; g.font = `${11 * d}px sans-serif`; g.textAlign = 'center'; g.textBaseline = 'middle'; g.fillText(String(i + 1), x, y + d); });
  if (tab === 'local' && ui.local === 'slopes') R.t.local.d.grads.forEach((q, i) => { const a = srcScr(q.x1, q.y1), b = srcScr(q.x2, q.y2), on = i === ui.gsel, n = [-(b[1] - a[1]), b[0] - a[0]], l = Math.hypot(...n) || 1, k = 4000 * d / l; g.strokeStyle = on ? '#fff' : 'rgba(255,255,255,.4)';
    g.beginPath(); g.moveTo(a[0] - n[0] * k, a[1] - n[1] * k); g.lineTo(a[0] + n[0] * k, a[1] + n[1] * k); g.stroke(); g.setLineDash([6 * d, 5 * d]); g.beginPath(); g.moveTo(b[0] - n[0] * k, b[1] - n[1] * k); g.lineTo(b[0] + n[0] * k, b[1] + n[1] * k); g.moveTo(...a); g.lineTo(...b); g.stroke(); g.setLineDash([]);
    for (const [p, fill] of [[a, '#b3191f'], [b, '#222']]) { g.fillStyle = fill; g.beginPath(); g.arc(p[0], p[1], 7 * d, 0, 7); g.fill(); g.stroke(); } });
  const brush = brushOn(); if (brush && ui.hover) { g.strokeStyle = '#fff'; g.beginPath(); g.arc(ui.hover.x, ui.hover.y, brush * scale, 0, 7); g.stroke(); g.strokeStyle = 'rgba(0,0,0,.6)'; g.beginPath(); g.arc(ui.hover.x, ui.hover.y, brush * scale + 1.5 * d, 0, 7); g.stroke(); }
  if (tab === 'retouch') {
    if (ui.stroke) { g.strokeStyle = 'rgba(200,30,30,.55)'; g.lineCap = g.lineJoin = 'round'; g.lineWidth = Math.max(2, ui.hsize * scale * 2); g.beginPath(); ui.stroke.forEach((p, i) => { const s = srcScr(p[0] / photo.w, p[1] / photo.h); g[i ? 'lineTo' : 'moveTo'](...s); }); if (ui.stroke.length === 1) g.lineTo(...srcScr(ui.stroke[0][0] / photo.w, ui.stroke[0][1] / photo.h)); g.stroke(); g.lineWidth = 1.5 * d; }
    if (ui.heal === 'copy' && ui.srcPt) { const [x, y] = srcScr(ui.srcPt[0] / photo.w, ui.srcPt[1] / photo.h); g.strokeStyle = '#fff'; g.beginPath(); g.moveTo(x - 9 * d, y); g.lineTo(x + 9 * d, y); g.moveTo(x, y - 9 * d); g.lineTo(x, y + 9 * d); g.stroke(); }
  }
  if (tab === 'lens' && ui.picking === 'lens') { const [x, y] = outScr(R.t.lens.p.cx, 1 - R.t.lens.p.cy); g.strokeStyle = '#fff'; g.beginPath(); g.arc(x, y, 12 * d, 0, 7); g.moveTo(x - 20 * d, y); g.lineTo(x + 20 * d, y); g.moveTo(x, y - 20 * d); g.lineTo(x, y + 20 * d); g.stroke(); }
}
/* The brush that is in the hand just now, as a part of the photo's short side; 0 when none is. */
const brushOn = () => (tab === 'local' && ui.local === 'brush' ? ui.bsize : tab === 'retouch' && ui.picking !== 'src' ? ui.hsize : 0);
function cursor() { ov.style.cursor = brushOn() ? 'none' : ui.picking || (tab === 'local' && ui.local !== 'brush') ? 'crosshair' : 'default'; }

/* ---------- the mouse and fingers on the photo */
const ptrs = new Map(); let drag = null, pinch = null;
const at = (e) => { const r = ov.getBoundingClientRect(), d = ov.width / r.width; return { x: (e.clientX - r.left) * d, y: (e.clientY - r.top) * d }; };
function zoomAt(p, s) { const [u, v] = scrOut(p.x, p.y), lo = fitScale() * 0.5; view.s = clamp(s, lo, 8 * dprNow()); view.fit = false; const [ow, oh] = fullSize(); view.cx = clamp(u - (p.x - cv.width / 2) / (ow * view.s)); view.cy = clamp(v - (p.y - cv.height / 2) / (oh * view.s)); rev -= 1; changed(); }
const panDrag = (p0) => { const c = [view.cx, view.cy], [ow, oh] = fullSize(); return { move: (p) => { view.cx = clamp(c[0] - (p.x - p0.x) / (ow * view.s)); view.cy = clamp(c[1] - (p.y - p0.y) / (oh * view.s)); view.fit = false; redraw(); } }; };
function sampleSmall(xn, yn) { const s = photo.small, x = clamp(Math.round(xn * s.width) - 1, 0, s.width - 3), y = clamp(Math.round(yn * s.height) - 1, 0, s.height - 3), d = s.getContext('2d').getImageData(x, y, 3, 3).data, c = [0, 0, 0]; for (let i = 0; i < d.length; i += 4) for (let k = 0; k < 3; k += 1) c[k] += d[i + k] / 9 / 255; return c; }
function stamp(xn, yn) {
  const m = maskCanvas(), g = m.getContext('2d'), k = m.width / photo.w, r = Math.max(1.5, ui.bsize * Math.min(photo.w, photo.h) * k), x = xn * m.width, y = yn * m.height, v = ui.brush === 'light' ? 255 : ui.brush === 'dark' ? 0 : 128, gr = g.createRadialGradient(x, y, 0, x, y, r), a = (ui.brush === 'erase' ? 0.5 : 0.04 + 0.2 * ui.flow);
  gr.addColorStop(0, `rgba(${v},${v},${v},${a})`); gr.addColorStop(0.5, `rgba(${v},${v},${v},${a * 0.6})`); gr.addColorStop(1, `rgba(${v},${v},${v},0)`); g.fillStyle = gr; g.fillRect(x - r, y - r, r * 2, r * 2);
}
function startTool(p, e) {
  const d = dprNow(), near = (a, b, r = 14) => Math.hypot(a[0] - b.x, a[1] - b.y) < r * d;
  if (ui.split && Math.abs(p.x - ui.splitX * cv.width) < 14 * d) return { move: (q) => { ui.splitX = clamp(q.x / cv.width, 0.02, 0.98); redraw(); } };
  if (ui.picking === 'spot') { const c = sampleSmall(...scrSrc(p.x, p.y)), mx = Math.max(...c), mn = Math.min(...c), dd = mx - mn; let h = 0; if (dd > 1e-4) h = mx === c[0] ? (c[1] - c[2]) / dd : mx === c[1] ? 2 + (c[2] - c[0]) / dd : 4 + (c[0] - c[1]) / dd; R.t.spot.p.hue = ((h / 6) % 1 + 1) % 1; if (R.t.spot.p.amount === 0) R.t.spot.p.amount = 1; ui.picking = null; changed(); commit(); panel(); return { move() {} }; }
  if (ui.picking === 'lens') { const set = (q) => { const [u, v] = scrOut(q.x, q.y); R.t.lens.p.cx = clamp(u); R.t.lens.p.cy = clamp(1 - v); changed(); }; set(p); return { move: set, end: () => { ui.picking = null; commit(); panel(); } }; }
  if (tab === 'crop') {
    const g = R.geo, [uw, uh] = upright(g, photo.w, photo.h), a = g.angle * Math.PI / 180, co = Math.cos(a), si = Math.sin(a), c = cropCorners(), hit = c.findIndex((q) => near(q, p, 20)), start = clone(g.box), toUp = (q) => { const [u, v] = scrOut(q.x, q.y); return [u * uw, v * uh]; };
    if (hit >= 0) {
      const sg = [[-1, -1], [1, -1], [1, 1], [-1, 1]][hit], C = [start[0] * uw, start[1] * uh], hw = start[2] * uw / 2, hh = start[3] * uh / 2, O = [C[0] + (-sg[0] * hw) * co - (-sg[1] * hh) * si, C[1] + (-sg[0] * hw) * si + (-sg[1] * hh) * co], ratio = g.ratio < 0 ? uw / uh : g.ratio;
      return { move: (q) => { const P = toUp(q), dx = P[0] - O[0], dy = P[1] - O[1]; let w = Math.max(24, (dx * co + dy * si) * sg[0]), h = Math.max(24, (-dx * si + dy * co) * sg[1]); if (ratio) { w = Math.max(w, h * ratio); h = w / ratio; }
        const nc = [O[0] + (sg[0] * w / 2) * co - (sg[1] * h / 2) * si, O[1] + (sg[0] * w / 2) * si + (sg[1] * h / 2) * co], was = g.box; g.box = [nc[0] / uw, nc[1] / uh, w / uw, h / uh]; if (!inside(g, photo.w, photo.h)) g.box = was; changed(); }, end: () => { commit(); panel(); } };
    }
    const P0 = toUp(p), [u0, v0] = scrOut(p.x, p.y), r0 = (u0 * uw - start[0] * uw) * co + (v0 * uh - start[1] * uh) * si, r1 = -(u0 * uw - start[0] * uw) * si + (v0 * uh - start[1] * uh) * co;
    if (Math.abs(r0) < start[2] * uw / 2 && Math.abs(r1) < start[3] * uh / 2) return { move: (q) => { const P = toUp(q), was = g.box; g.box = [start[0] + (P[0] - P0[0]) / uw, start[1] + (P[1] - P0[1]) / uh, start[2], start[3]]; if (!inside(g, photo.w, photo.h)) g.box = was; changed(); }, end: () => { commit(); } };
    return null;
  }
  if (tab === 'local' && ui.local === 'points') {
    const L = R.t.local.d; let i = L.pts.findIndex((q) => near(srcScr(q.x, q.y), p));
    if (i < 0) { if (L.pts.length >= MAXPTS) { say(`No more than ${MAXPTS} points.`, 3000); return { move() {} }; } const [x, y] = scrSrc(p.x, p.y); if (x < 0 || x > 1 || y < 0 || y > 1) return null; L.pts.push({ x, y, r: 0.25, sel: 0, col: sampleSmall(x, y), ex: 0.25, co: 0, sa: 0, st: 0, wa: 0 }); i = L.pts.length - 1; changed(); }
    ui.sel = i; panel(); redraw();
    return { move: (q) => { const [x, y] = scrSrc(q.x, q.y); L.pts[i].x = clamp(x); L.pts[i].y = clamp(y); L.pts[i].col = sampleSmall(L.pts[i].x, L.pts[i].y); changed(); }, end: () => commit() };
  }
  if (tab === 'local' && ui.local === 'slopes') {
    const L = R.t.local.d; for (let i = 0; i < L.grads.length; i += 1) for (const k of [1, 2]) if (near(srcScr(L.grads[i]['x' + k], L.grads[i]['y' + k]), p)) { ui.gsel = i; panel(); return { move: (q) => { const [x, y] = scrSrc(q.x, q.y); L.grads[i]['x' + k] = x; L.grads[i]['y' + k] = y; changed(); }, end: () => commit() }; }
    if (L.grads.length >= MAXGRADS) { say(`No more than ${MAXGRADS} slopes.`, 3000); return { move() {} }; }
    const [x, y] = scrSrc(p.x, p.y), q0 = { x1: x, y1: y, x2: x, y2: y + 0.001, ex: -0.3, co: 0, sa: 0, wa: 0 }; let made = false;
    return { move: (q) => { if (!made) { if (Math.hypot(q.x - p.x, q.y - p.y) < 8 * d) return; L.grads.push(q0); ui.gsel = L.grads.length - 1; made = true; } [q0.x2, q0.y2] = scrSrc(q.x, q.y); changed(); }, end: () => { if (made) { commit(); panel(); } } };
  }
  if (tab === 'local' && ui.local === 'brush') {
    const L = R.t.local.d; let last = scrSrc(p.x, p.y); maskCanvas(); stamp(...last); L.paint = 'live'; maskUrl = 'live'; engine.setPicture('live', mask); changed();
    return { move: (q) => { const now = scrSrc(q.x, q.y), step = ui.bsize * 0.3 * Math.min(photo.w, photo.h), dist = Math.hypot((now[0] - last[0]) * photo.w, (now[1] - last[1]) * photo.h), n = Math.floor(dist / Math.max(step, 1)); if (!n) return; for (let i = 1; i <= n; i += 1) stamp(last[0] + (now[0] - last[0]) * i / n, last[1] + (now[1] - last[1]) * i / n); last = now; engine.setPicture('live', mask); changed(); },
      end: () => { const url = mask.toDataURL('image/png'); L.paint = url; maskUrl = url; engine.setPicture(url, mask); changed(); commit(); panel(); } };
  }
  if (tab === 'retouch') {
    const px = (q) => { const [x, y] = scrSrc(q.x, q.y); return [clamp(x) * photo.w, clamp(y) * photo.h]; };
    if (e.altKey || ui.picking === 'src') { ui.heal = 'copy'; ui.srcPt = px(p); ui.picking = null; panel(); redraw(); return { move() {} }; }
    if (ui.heal === 'copy' && !ui.srcPt) { say('First choose where to copy from: Alt + click.', 3500); return { move() {} }; }
    ui.stroke = [px(p)]; redraw();
    return { move: (q) => { const n = px(q), l = ui.stroke[ui.stroke.length - 1]; if (Math.hypot(n[0] - l[0], n[1] - l[1]) > Math.max(2, ui.hsize * Math.min(photo.w, photo.h) * 0.25)) { ui.stroke.push(n); redraw(); } },
      end: () => { const pts = ui.stroke.map(([x, y]) => [Math.round(x), Math.round(y)]); ui.stroke = null; const h = { pts, r: Math.max(2, Math.round(ui.hsize * Math.min(photo.w, photo.h))), match: ui.match, dx: 0, dy: 0 };
        if (ui.heal === 'copy') { h.dx = Math.round(ui.srcPt[0] - pts[0][0]); h.dy = Math.round(ui.srcPt[1] - pts[0][1]); } else chooseSource(photo.g, h, photo.w, photo.h);
        R.heal.push(h); healSync(); changed(false); commit(); panel(); } };
  }
  if (tab === 'finish' && R.t.logo.d.pic && !idle(R.t.logo)) {
    const e2 = R.t.logo, [u, v] = scrOut(p.x, p.y), [ow, oh] = fullSize(), w = (0.05 + 2.15 * e2.p.scale), dx = (u - e2.p.ox), dy = ((1 - v) - e2.p.oy) * oh / ow;
    if (Math.abs(dx) < w / 2 && Math.abs(dy) < w / 2) { const o0 = [e2.p.ox, e2.p.oy]; return { move: (q) => { const [u2, v2] = scrOut(q.x, q.y); e2.p.ox = clamp(o0[0] + u2 - u); e2.p.oy = clamp(o0[1] - (v2 - v)); changed(); }, end: () => { commit(); panel(); } }; }
  }
  return null;
}
ov.addEventListener('pointerdown', (e) => {
  if (!photo) return; ov.setPointerCapture(e.pointerId); const p = at(e); ptrs.set(e.pointerId, p);
  if (ptrs.size === 2) { if (drag && drag.cancel) drag.cancel(); drag = null; ui.stroke = null; const [a, b] = [...ptrs.values()]; pinch = { d: Math.hypot(a.x - b.x, a.y - b.y), s: view.s }; return; }
  if (ptrs.size > 2) return;
  drag = (e.button === 1 || e.button === 2 || keys.space) ? panDrag(p) : (startTool(p, e) || panDrag(p));
});
ov.addEventListener('pointermove', (e) => {
  if (!photo) return; const p = at(e); ui.hover = e.pointerType === 'mouse' || ptrs.has(e.pointerId) ? p : null;
  if (ptrs.has(e.pointerId)) ptrs.set(e.pointerId, p);
  if (pinch && ptrs.size === 2) { const [a, b] = [...ptrs.values()], mid = { x: (a.x + b.x) / 2, y: (a.y + b.y) / 2 }; zoomAt(mid, pinch.s * Math.hypot(a.x - b.x, a.y - b.y) / Math.max(pinch.d, 1)); return; }
  if (drag) drag.move(p, e); else if (brushOn()) redraw();
});
const lift = (e) => { const had = ptrs.delete(e.pointerId); if (pinch) { if (ptrs.size < 2) pinch = null; return; } if (had && drag) { const d = drag; drag = null; if (d.end) d.end(at(e), e); } };
ov.addEventListener('pointerup', lift); ov.addEventListener('pointercancel', lift);
ov.addEventListener('pointerleave', () => { ui.hover = null; redraw(); });
ov.addEventListener('contextmenu', (e) => e.preventDefault());
ov.addEventListener('wheel', (e) => { if (!photo) return; e.preventDefault(); zoomAt(at(e), view.s * Math.exp(-e.deltaY * (e.ctrlKey ? 0.01 : 0.0016))); }, { passive: false });
ov.addEventListener('dblclick', () => { if (!photo || brushOn() || tab === 'crop' || (tab === 'local')) return; if (view.fit) { view.s = dprNow(); view.fit = false; } else { view.fit = true; } resize(); });

/* ---------- files: where a picture, a look or the whole work is saved, and looks and work opened again */
const KINDS = { jpeg: ['JPEG', 'jpg', 'image/jpeg'], png: ['PNG', 'png', 'image/png'], png16: ['PNG, 16 bits', 'png', 'image/png'], tiff: ['TIFF', 'tif', 'image/tiff'], tiff16: ['TIFF, 16 bits', 'tif', 'image/tiff'], webp: ['WebP', 'webp', 'image/webp'] };
/* Ask where it should go (a Save dialog), where the browser can; elsewhere the file goes to the downloads. Gives null when the dialog was closed. */
async function place(name, what, mime, ext) {
  if (!window.showSaveFilePicker) return { name };
  try { const handle = await window.showSaveFilePicker({ suggestedName: name, types: [{ description: what, accept: { [mime]: ['.' + ext] } }] }); return { handle, name: handle.name }; }
  catch (err) { if (err.name === 'AbortError') return null; return { name }; }
}
async function put2(where, blob) {
  if (where.handle) { const w = await where.handle.createWritable(); await w.write(blob); await w.close(); return; }
  const file = new File([blob], where.name, { type: blob.type });
  if (PHONE && navigator.canShare && navigator.canShare({ files: [file] })) { try { await navigator.share({ files: [file] }); return; } catch { /* the download below */ } }
  const a = el('a', { href: URL.createObjectURL(blob), download: where.name }); document.body.append(a); a.click(); a.remove(); setTimeout(() => URL.revokeObjectURL(a.href), 60000);
}
const save = { type: 'jpeg', quality: 0.93, long: 0, sharp: 0, ink: 'rgb', ppi: 300 };
get('save').then((v) => { if (v && typeof v === 'object') Object.assign(save, v); });
function saveSize() { const [ow, oh] = outSize(R.geo, photo.w, photo.h), big = Math.max(ow, oh), most = Math.min(engine.max, Math.floor(big * 2)), long = save.long ? clamp(Math.round(save.long), 16, most) : big, k = long / big; return { ow, oh, big, most, W: Math.max(1, Math.round(ow * k)), H: Math.max(1, Math.round(oh * k)) }; }
function saveSheet() {
  if (!photo) return; const { big, most, W, H } = saveSize(), longs = [0, 6000, 4000, 3000, 2048, 1600, 1080].filter((l) => !l || l < big), again = () => { put('save', save); saveSheet(); };
  if (save.ink !== 'rgb' && !save.type.startsWith('tiff')) save.type = 'tiff';
  const cm = (px) => (px / save.ppi * 2.54).toFixed(1);
  const num = (value, lo, hi, set) => el('input', { type: 'number', value, min: lo, max: hi, style: 'width:92px;background:var(--fill);border:0;border-radius:7px;padding:7px 8px', onchange: (ev) => { const v = +ev.target.value; if (Number.isFinite(v)) set(clamp(Math.round(v), lo, hi)); again(); } });
  $('sheetIn').replaceChildren(...[el('h2', {}, 'Save the picture'),
    head('Kind of file'), seg(Object.entries(KINDS).map(([k, v]) => [k, v[0]]), save.type, (v) => { save.type = v; if (!v.startsWith('tiff')) save.ink = 'rgb'; again(); }),
    note({ jpeg: 'The usual choice for the web and the press.', png: 'Nothing is lost, and the file is large.', png16: engine.deep ? 'For more work in another program: every step of brightness is kept. Very large.' : 'This device works with 8 bits, so the file holds no more than an ordinary PNG.',
      tiff: 'What print shops and layout programs ask for. Nothing is lost.', tiff16: engine.deep ? 'For more work in Photoshop or for the finest print: every step of brightness is kept. Very large.' : 'This device works with 8 bits, so the file holds no more than an ordinary TIFF.', webp: 'Small and good, for the web.' }[save.type]),
    (save.type === 'jpeg' || save.type === 'webp') && dial('Quality', save.quality, (x) => { save.quality = Math.max(0.3, x); }, { def: 0.93 }),
    head('Colours'), seg([['rgb', 'RGB'], ['grey', 'Grey'], ['cmyk', 'CMYK']], save.ink, (v) => { save.ink = v; if (v !== 'rgb' && !save.type.startsWith('tiff')) save.type = 'tiff'; if (v === 'cmyk') save.type = 'tiff'; again(); }),
    note(save.ink === 'rgb' ? 'Red, green and blue (sRGB): for screens, and what most printers want to be sent.' : save.ink === 'grey' ? 'One channel of brightness, as a TIFF: for a black-and-white print. A toned picture loses its tone.'
      : 'The four printing inks, as an 8-bit TIFF. It is a plain separation worked out from the colours (black takes over in the dark, never more than 300 % ink), not matched to a press or a paper. Send it only when CMYK is asked for; otherwise RGB, which the printer converts better.'),
    head('Size'), seg(longs.map((l) => [l, l ? `${l} px` : 'Full size']), longs.includes(save.long) ? save.long : -1, (v) => { save.long = v; again(); }),
    el('div', { class: 'row' }, el('span', { class: 'dim' }, 'Long side, pixels'), num(save.long || big, 16, most, (v) => { save.long = v === big ? 0 : v; }), el('span', { class: 'dim' }, 'Pixels per inch'), num(save.ppi, 30, 2400, (v) => { save.ppi = v; })),
    note(`${W} × ${H} pixels, ${(W * H / 1e6).toFixed(1)} megapixels. On paper at ${save.ppi} pixels per inch: ${cm(W)} × ${cm(H)} cm.` + (W > saveSize().ow ? ' Larger than the photo: it is made bigger, which adds no detail.' : '')),
    dial('Sharpen for this size', save.sharp, (x) => { save.sharp = x; put('save', save); }, { def: 0 }), note('A made-smaller picture loses a little bite; this gives it back on the pixels of the file itself. About 25 for the web.'),
    el('div', { class: 'row' }, btn(window.showSaveFilePicker ? 'Save as…' : 'Save', () => { $('sheet').hidden = true; makeFile(W, H); }, { class: 'main' }), btn('Cancel', () => { $('sheet').hidden = true; })),
    !window.showSaveFilePicker && note('This browser cannot ask where to put the file: it goes to the downloads folder. Chrome and Edge on a computer can ask.')].flat(5).filter(Boolean));
  $('sheet').hidden = false;
}
async function makeFile(W, H) {
  const [, ext, mime] = KINDS[save.type], where = await place(`${photo.name} skud.${ext}`, KINDS[save.type][0], mime, ext); if (!where) return;
  const RR = clone(R); RR.t.outsharp.p.amount = save.sharp; const sixteen = save.type.endsWith('16') && engine.deep && save.ink !== 'cmyk', progress = (v) => { $('prog').value = v; };
  $('cover').hidden = false; $('coverText').textContent = `Making ${W} × ${H}…`; progress(0); await new Promise((r) => setTimeout(r, 30));
  let blob = null, ok = false;
  try {
    if (save.type.startsWith('tiff')) { const w = tiffWriter(W, H, { bits: sixteen ? 16 : 8, colour: save.ink, ppi: save.ppi }); ok = await engine.finish(RR, W, H, sixteen, (y, n, buf, float) => w.rows(n, buf.subarray(0, n * W * 4), float), progress); if (ok) { $('coverText').textContent = 'Writing the file…'; blob = await w.done(); } }
    else if (sixteen) { const w = pngWriter(W, H, save.ppi); ok = await engine.finish(RR, W, H, true, (y, n, buf) => w.rows(n, buf.subarray(0, n * W * 4)), progress); if (ok) { $('coverText').textContent = 'Writing the file…'; blob = await w.done(); } }
    else {
      const c = document.createElement('canvas'); c.width = W; c.height = H; const g = c.getContext('2d');
      ok = await engine.finish(RR, W, H, false, (y, n, buf) => { const img = new ImageData(W, n); for (let r = 0; r < n; r += 1) img.data.set(buf.subarray((n - 1 - r) * W * 4, (n - r) * W * 4), r * W * 4); g.putImageData(img, 0, y); }, progress);
      if (ok) { $('coverText').textContent = 'Writing the file…'; blob = await new Promise((r) => c.toBlob(r, mime, save.quality)); if (blob) blob = await withPpi(blob, save.ppi); }
    }
    if (ok && blob) await put2(where, blob);
  } catch (err) { console.error(err); ok = false; }
  $('cover').hidden = true; shownKey = ''; changed(false);
  if (!ok || !blob) { say('The picture could not be made or written at this size. Try a smaller size, or another place.', 8000); return; }
  say(`Saved ${where.name}: ${W} × ${H}, ${(blob.size / 1e6).toFixed(1)} MB`, 6000);
}
/* A look (what a look sets) or the whole work (crop, retouching and local light too) as a small file, to keep, to send, or to put on another photo. */
async function saveText(kind) {
  const look = kind === 'look', name = look ? (prompt('A name for the look:', photo.name) || '').trim() : photo.name; if (!name) return;
  const body = look ? { app: 'skud', kind: 'look', version: VERSION, name, look: lookOf(R) } : { app: 'skud', kind: 'work', version: VERSION, photo: { name: photo.name, w: photo.w, h: photo.h }, recipe: R };
  const ext = look ? 'skudlook' : 'skud', where = await place(`${name}.${ext}`, look ? 'Skud look' : 'Skud work', 'application/json', ext); if (!where) return;
  try { await put2(where, new Blob([JSON.stringify(body)], { type: 'application/json' })); say(`Saved ${where.name}`, 4000); } catch (err) { console.error(err); say('It could not be written there.', 6000); }
}
function openText() {
  const f = $('file3'); f.value = ''; f.onchange = async () => {
    const file = f.files[0]; if (!file) return; let x; try { x = JSON.parse(await file.text()); } catch { x = null; }
    if (!x || x.app !== 'skud' || (x.kind === 'look' ? !x.look : !x.recipe)) { say('That is not a look or a work file from Skud.', 5000); return; }
    if (x.kind === 'look') { applyLook(R, x.look); ownLooks.push({ name: String(x.name || file.name.replace(/\.[^.]+$/, '')).slice(0, 40), look: lookOf(R) }); put('looks', ownLooks); say(`The look "${x.name || ''}" is on the photo, and among your own looks.`, 5000); }
    else {
      const same = x.photo && x.photo.w === photo.w && x.photo.h === photo.h, was = R; R = clean(x.recipe);
      if (!same) { R.heal = []; R.t.local = was.t.local; R.geo = was.geo; say('The work was made on another photo: its retouching, crop and painted light were left out.', 8000); } else say(`Opened ${file.name}`, 4000);
      for (const id of ['logo', 'texture']) if (R.t[id].d.pic && !engine.pics.has(id)) R.t[id].d.pic = null;
    }
    healSync(); maskSync(); changed(false); commit(); panel();
  }; f.click();
}
function helpSheet() {
  const rows = [['Mouse wheel, pinch', 'Zoom in and out'], ['Drag, Space + drag, right button', 'Move the photo (with a brush in the hand: Space or the right button)'], ['Double click', 'Between the whole picture and 100 %'], ['F and 1', 'The whole picture; 100 %'], ['\\ (hold)', 'The photo as it was'], ['Ctrl + Z, Ctrl + Y', 'Undo and redo'],
    ['[ and ]', 'Brush smaller and larger'], ['Double click a slider', 'Put it back'], ['Ctrl + O, Ctrl + S', 'Open a photo; save the picture (asks where)'], ['Ctrl + V', 'Paste a photo']];
  $('sheetIn').replaceChildren(el('h2', {}, `Skud ${VERSION}`), note('Finishes a band photo: light, colour, black and white, retouching, dark looks, grain, a logo. Nothing is done to the photo itself; what you do is written down and can be changed or undone at any time. The photo never leaves this device.'),
    note('The steps come in this order whatever order you use them in: noise, light put on by hand, light, curve, colour, black and white, detail, filters, toning, air, lens, sharpening, grain, edges, texture, logo.'),
    el('table', {}, rows.map(([a, b]) => el('tr', {}, el('td', {}, a), el('td', {}, b)))), el('div', { class: 'row' }, btn('Close', () => { $('sheet').hidden = true; }, { class: 'main' })));
  $('sheet').hidden = false;
}

/* ---------- buttons and keys */
$('tabs').append(...TABS.map(([id, name]) => { const b = btn(name, () => setTab(id)); b.dataset.tab = id; if (id === tab) b.className = 'on'; return b; }));
$('open').onclick = $('open2').onclick = () => { $('file').value = ''; $('file').click(); };
$('file').onchange = () => { if ($('file').files[0]) openPhoto($('file').files[0]); };
$('undo').onclick = undo; $('redo').onclick = redo; $('save').onclick = saveSheet; $('help').onclick = helpSheet;
$('fit').onclick = () => { view.fit = true; resize(); };
$('one').onclick = () => { if (!photo) return; view.s = dprNow(); view.fit = false; changed(false); };
$('splitB').onclick = () => { ui.split = !ui.split; buttons(); changed(false); };
$('warnB').onclick = () => { ui.warn = !ui.warn; buttons(); redraw(); };
const holdOn = (on) => { if (ui.hold === on) return; ui.hold = on; $('before').classList.toggle('on', on); dirty = Math.max(dirty, 3); };
$('before').onpointerdown = () => holdOn(true); for (const n of ['pointerup', 'pointerleave', 'pointercancel']) $('before').addEventListener(n, () => holdOn(false));
$('sheet').onclick = (e) => { if (e.target === $('sheet')) $('sheet').hidden = true; };
addEventListener('keydown', (e) => {
  const typing = e.target.matches && e.target.matches('input:not([type=range]),select,textarea');
  if (e.key === ' ' && !typing) { keys.space = true; e.preventDefault(); }
  if ((e.ctrlKey || e.metaKey) && !e.altKey) { const k = e.key.toLowerCase(); if (k === 'z') { e.preventDefault(); if (e.shiftKey) redo(); else undo(); } else if (k === 'y') { e.preventDefault(); redo(); } else if (k === 'o') { e.preventDefault(); $('open').click(); } else if (k === 's') { e.preventDefault(); saveSheet(); } return; }
  if (typing || !photo) return;
  if (e.key === '\\') holdOn(true); else if (e.key === 'f') { view.fit = true; resize(); } else if (e.key === '1') $('one').click(); else if (e.key === 'Escape') { $('sheet').hidden = true; ui.picking = null; panel(); }
  else if (e.key === '[' || e.key === ']') { const k = e.key === ']' ? 1.15 : 1 / 1.15; if (tab === 'retouch') ui.hsize = clamp(ui.hsize * k, 0.002, 0.1); else ui.bsize = clamp(ui.bsize * k, 0.004, 0.25); redraw(); }
});
addEventListener('keyup', (e) => { if (e.key === ' ') keys.space = false; if (e.key === '\\') holdOn(false); });
addEventListener('blur', () => { keys.space = false; holdOn(false); });
addEventListener('resize', resize); new ResizeObserver(resize).observe($('stage'));
addEventListener('dragover', (e) => { e.preventDefault(); $('drop').classList.add('over'); });
addEventListener('dragleave', () => $('drop').classList.remove('over'));
addEventListener('drop', (e) => { e.preventDefault(); $('drop').classList.remove('over'); const f = [...e.dataTransfer.files].find((x) => x.type.startsWith('image/')); if (f) openPhoto(f); });
addEventListener('paste', (e) => { const f = [...(e.clipboardData?.files || [])].find((x) => x.type.startsWith('image/')); if (f) openPhoto(f, { name: 'pasted' }); });
engine.onready = () => changed(false);
engine.onrestore = () => { cur = bef = null; shownKey = befKey = ''; if (photo) { engine.setSource(photo.canvas, photo.w, photo.h); changed(false); } };

/* ---------- begin: bring back what was being worked on */
(async () => {
  $('ver').textContent = VERSION; buttons(); requestAnimationFrame(tick);
  ownLooks = (await get('looks')) || [];
  for (const id of ['logo', 'texture']) { const f = await get('pic:' + id); if (f) try { engine.setPicture(id, await createImageBitmap(f, { premultiplyAlpha: 'none' })); } catch { /* it is asked for again */ } }
  const file = await get('photo'), saved = await get('recipe'), name = await get('name');
  if (file && !photo) { if (saved) try { R = clean(JSON.parse(saved)); lastSaved = JSON.stringify(R); } catch { R = fresh(); } await openPhoto(file, { keep: true, name }); }
  if ('serviceWorker' in navigator && location.protocol === 'https:') navigator.serviceWorker.register('sw.js').catch(() => {});
})();
window.__skud = { get R() { return R; }, engine, openPhoto, setTab, changed, commit, panel, view, ui, save, makeFile, get photo() { return photo; }, get cur() { return cur; }, paint: () => paint(false), undo, redo };
