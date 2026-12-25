/* Zooming, moving the view and focus: the same rules in every view with a time axis, and the same as in Spor and Snit.
   The timeline, the lane of the key markers and the lane of the speed curve all come here; none has a copy of its own.
   Nothing here touches the project or the undo steps.

   A view v has: c (its canvas), room [left, right] in pixels, zoom (pixels for one second or beat), limit(zoom), t(x), headX (where the
   playhead is), put(t, x) (move so that t lies at x), letGo() (let go of what one finger had taken hold of). */
import { rolls } from './touch.js';

const STEP = 1.4;
const px = (e) => (e.deltaMode === 1 ? 16 : e.deltaMode === 2 ? 400 : 1);
/* How much one event of the wheel (or a pinch on a trackpad) zooms. */
export const wheelZoom = (e) => Math.exp(-(e.deltaY || e.deltaX) * px(e) * 0.0022);
/* Where one event of the wheel goes: [sideways, down]. Shift turns it sideways. */
export const wheelWay = (e) => { const x = e.deltaX * px(e), y = e.deltaY * px(e); return e.shiftKey && !x ? [y, 0] : Math.abs(x) > Math.abs(y) ? [x, 0] : [0, y]; };

const place = (v, e) => e.clientX - v.c.getBoundingClientRect().left;
/* What is under x stays under it. */
export function zoomTo(v, zoom, x) { const t = v.t(x); v.zoom = v.limit(zoom); v.put(t, x); }
const slide = (v, by) => v.put(v.t(v.room[0] + by), v.room[0]);

/* + and -: round the playhead, or round the middle of the view if the playhead is not in it. The view never jumps to the playhead. */
export function zoomStep(v, dir) {
  const [l, r] = v.room, h = v.headX;
  zoomTo(v, v.zoom * STEP ** dir, h >= l - 1 && h <= r + 1 ? h : (l + r) / 2);
}
/* Z: a to b fill the view, with a little air. Z again: as it was seen before. */
const before = new WeakMap();
export function fill(v, a, b) {
  const [l, r] = v.room, now = () => [v.zoom, v.t(l)], same = (p, q) => Math.abs(p[0] / q[0] - 1) < 1e-6 && Math.abs(p[1] - q[1]) * p[0] < 0.5, was = now(), had = before.get(v.memory || v);
  const go = ([zoom, t]) => { v.zoom = v.limit(zoom); v.put(t, l); };
  if (had && same(had.to, was)) { before.delete(v.memory || v); go(had.was); return; }
  const zoom = v.limit((r - l) / (Math.max(0.05, b - a) * 1.06)); go([zoom, (a + b) / 2 - (r - l) / 2 / zoom]);
  before.set(v.memory || v, { was, to: now() });
}

/* The wheel, the middle button and two fingers. To be called before the view listens to its canvas itself. */
export function steer(v) {
  const c = v.c, fingers = new Map(); let hand = null, two = null, rest = false;
  const on = (n, f) => c.addEventListener(n, f, { capture: true, passive: false }), mine = (e) => { e.preventDefault(); e.stopImmediatePropagation(); };
  on('mousedown', (e) => { if (e.button === 1) e.preventDefault(); }); // or the browser scrolls by itself
  on('wheel', (e) => {
    if (e.ctrlKey || e.metaKey) { mine(e); zoomTo(v, v.zoom * wheelZoom(e), place(v, e)); return; }
    const [x, y] = wheelWay(e);
    if (!x && rolls(c, false)) return; // there is something above or below: that scrolls
    mine(e); slide(v, x || y);
  });
  const pair = () => { const [a, b] = [...fingers.values()], l = c.getBoundingClientRect().left; return [Math.max(60, Math.hypot(a[0] - b[0], a[1] - b[1])), (a[0] + b[0]) / 2 - l]; }; // close together they count as further apart, or a small move would be a leap
  on('pointerdown', (e) => {
    if (e.button === 1 && !hand) { mine(e); c.setPointerCapture(e.pointerId); hand = { id: e.pointerId, t: v.t(place(v, e)), was: c.style.cursor }; c.style.cursor = 'grabbing'; return; }
    if (e.pointerType !== 'touch') return;
    fingers.set(e.pointerId, [e.clientX, e.clientY]);
    if (fingers.size === 1) { rest = false; return; }
    mine(e); c.setPointerCapture(e.pointerId);
    if (fingers.size === 2) { v.letGo(); const [d, m] = pair(); two = { d, zoom: v.zoom, t: v.t(m) }; rest = true; }
  });
  on('pointermove', (e) => {
    if (hand && hand.id === e.pointerId) { mine(e); v.put(hand.t, place(v, e)); return; }
    if (!fingers.has(e.pointerId)) return;
    fingers.set(e.pointerId, [e.clientX, e.clientY]);
    if (two && fingers.size === 2) { const [d, m] = pair(); v.zoom = v.limit(two.zoom * d / two.d); v.put(two.t, m); }
    if (rest) mine(e); // what is left on the glass after two fingers does nothing more
  });
  for (const n of ['pointerup', 'pointercancel']) on(n, (e) => {
    if (hand && hand.id === e.pointerId) { mine(e); c.style.cursor = hand.was; hand = null; return; }
    if (!fingers.delete(e.pointerId)) return;
    if (fingers.size < 2) two = null;
    if (rest) mine(e);
  });
}

/* A view of one clip: from `ends` [a, b] all of it is seen to begin with, and it can be zoomed in 40 times. How it is seen outlives the
   lane itself, which is made anew when the panel is: `memory` = { k, from }. */
export class Lane {
  constructor(canvas, pad, memory) { this.c = canvas; this.pad = pad; this.memory = memory || {}; this.memory.k ||= 1; this.memory.from ||= 0; steer(this); }
  get w() { return this.c.clientWidth; } get h() { return this.c.clientHeight; }
  get room() { return [this.pad, this.w - this.pad]; }
  get fit() { const [a, b] = this.ends; return Math.max(1, this.w - 2 * this.pad) / (b - a); }
  get zoom() { return this.fit * this.memory.k; } set zoom(z) { this.memory.k = z / this.fit; }
  get from() { const [a, b] = this.ends, m = this.memory; return a + Math.max(0, Math.min(m.from, 1 - 1 / m.k)) * (b - a); }
  limit(z) { return Math.max(this.fit, Math.min(this.fit * 40, z)); }
  x(t) { return this.pad + (t - this.from) * this.zoom; }
  t(x) { return this.from + (x - this.pad) / this.zoom; }
  within(t) { const [a, b] = this.ends; return Math.max(a, Math.min(b, t)); }
  sees(x) { return x >= this.pad - 1.5 && x <= this.w - this.pad + 1.5; }
  put(t, x) { const [a, b] = this.ends, m = this.memory; m.from = Math.max(0, Math.min(1 - 1 / m.k, (t - (x - this.pad) / this.zoom - a) / (b - a))); this.draw(); }
  letGo() { this.drag = null; }
}
