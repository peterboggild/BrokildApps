/* The lane where one setting of a fractal or an effect is seen over the length of the clip: its line, its key markers and what it follows in the music.
   Drag a marker = another moment (on the grid; Alt is free) and another value. Tap elsewhere = move the playhead there.
   Two taps = a new marker, or take one away. Zooming and moving the view: js/time-view.js. */
import { Lane } from './time-view.js';
import { period, beatAt, barAt, snapTime, gridStep } from './timeline.js';

const PAD = 12, TOP = 10;
export class KeyView extends Lane {
  /* on: { get: () => { keys: [[at, v]], a, b (seconds in the video), off (at - time), lo, hi, value(t), sound(t) or null, project, time }, begin(), set(keys), show(t), end() } */
  constructor(canvas, on, memory) {
    super(canvas, PAD, memory); this.on = on; this.drag = null; this.tap = null;
    canvas.onpointerdown = (e) => this.press(e); canvas.onpointermove = (e) => this.move(e);
    canvas.onpointerup = (e) => this.up(e); canvas.onpointercancel = (e) => this.up(e, true);
  }
  get ends() { const { a, b } = this.on.get(); return [a, b]; }
  get headX() { return this.x(this.on.get().time); }
  y(v) { const { lo, hi } = this.on.get(); return this.h - TOP - (v - lo) / (hi - lo) * (this.h - 2 * TOP); }
  v(y) { const { lo, hi } = this.on.get(); return Math.max(lo, Math.min(hi, lo + (this.h - TOP - y) / (this.h - 2 * TOP) * (hi - lo))); }
  grid(x, free) {
    const { a, b, project: p } = this.on.get(), t = this.within(this.t(x)); if (free || p.snap === 'off') return t;
    const s = snapTime(p.song, t, p.snap, gridStep(p.song, this.zoom, p.triplets, 9));
    return [s, a, b].filter((q) => q >= a - 1e-6 && q <= b + 1e-6).sort((m, n) => Math.abs(m - t) - Math.abs(n - t))[0];
  }
  at(e) { const r = this.c.getBoundingClientRect(); return [e.clientX - r.left, e.clientY - r.top]; }
  press(e) {
    if (this.drag) return;
    const [x, y] = this.at(e), { keys, off } = this.on.get(); let k = -1, best = e.pointerType === 'mouse' ? 13 : 24;
    this.c.setPointerCapture(e.pointerId); e.preventDefault(); this.on.begin();
    keys.forEach(([s, v], i) => { if (!this.sees(this.x(s - off))) return; const d = Math.hypot(this.x(s - off) - x, this.y(v) - y); if (d < best) { best = d; k = i; } });
    this.drag = { id: e.pointerId, touch: e.pointerType === 'touch', t0: this.t(x), k, keys, x0: x, y0: y, dx: k >= 0 ? this.x(keys[k][0] - off) - x : 0, dy: k >= 0 ? this.y(keys[k][1]) - y : 0, moved: false };
    if (k >= 0) this.on.show(keys[k][0] - off); else if (e.pointerType !== 'touch') this.on.show(this.within(this.t(x))); this.draw();
  }
  move(e) {
    const d = this.drag; if (!d || d.id !== e.pointerId) return;
    const [x, y] = this.at(e); if (!d.moved && Math.hypot(x - d.x0, y - d.y0) < 4) return;
    d.moved = true;
    if (d.k < 0) { if (d.touch) this.put(d.t0, x); else { this.on.show(this.within(this.t(x))); this.draw(); } return; } // a finger swipes the view
    const { a, b, off } = this.on.get(), lo = d.k ? d.keys[d.k - 1][0] + 0.02 : -Infinity, hi = d.k < d.keys.length - 1 ? d.keys[d.k + 1][0] - 0.02 : Infinity;
    const s = Math.max(lo, Math.min(hi, this.grid(x + d.dx, e.altKey) + off)), q = d.keys.map((m) => [...m]); q[d.k] = [s, this.v(y + d.dy)];
    this.on.set(q); this.on.show(Math.max(a, Math.min(b - 0.01, s - off))); this.draw();
  }
  up(e, stop) {
    const d = this.drag; if (!d || d.id !== e.pointerId) return;
    this.drag = null; if (d.touch && d.k < 0 && !stop) { if (d.moved) return; this.on.show(this.within(this.t(d.x0))); }
    const now = performance.now(), had = this.tap; this.tap = d.moved || stop ? null : { k: d.k, at: now, x: d.x0 };
    if (had && this.tap && had.k === d.k && now - had.at < 400 && Math.abs(had.x - d.x0) < 20) {
      this.tap = null; const { keys, off } = this.on.get();
      this.on.set(d.k >= 0 ? keys.filter((_, i) => i !== d.k) : [...keys, [this.grid(d.x0, e.altKey) + off, this.v(d.y0)]].sort((m, n) => m[0] - n[0]));
    }
    this.on.end(d.moved && d.k >= 0 || !this.tap);
  }
  draw() {
    const { keys, a, b, off, value, sound, project: p, time } = this.on.get(), w = this.w, h = this.h, dpr = Math.min(3, devicePixelRatio || 1); if (!w) return;
    if (this.c.width !== Math.round(w * dpr) || this.c.height !== Math.round(h * dpr)) { this.c.width = Math.round(w * dpr); this.c.height = Math.round(h * dpr); }
    const g = this.c.getContext('2d'), T = period(p.song); g.setTransform(dpr, 0, 0, dpr, 0, 0); g.fillStyle = '#0b0f18'; g.fillRect(0, 0, w, h);
    if (sound) { g.fillStyle = 'rgba(255,180,84,.3)'; for (let x = PAD; x < w - PAD; x += 2) { const q = Math.max(0, Math.min(1, sound(this.t(x)))) * (h - 6); g.fillRect(x, h - q, 1.5, q); } }
    const b0 = beatAt(p.song, a), n = (b - a) / T, wide = this.zoom * T;
    for (let bar = barAt(p.song, b0 + 1e-3); bar.start < b0 + n; bar = barAt(p.song, bar.start + bar.len + 1e-3)) for (let k = 0; k < bar.len - 1e-6; k += wide > 7 ? 1 : 1e9) {
      const x = this.x(a + (bar.start + k - b0) * T); if (x < PAD - 1 || x > w - PAD + 1) continue;
      g.fillStyle = k ? 'rgba(143,161,184,.18)' : 'rgba(215,226,240,.42)'; g.fillRect(Math.round(x), 0, 1, h);
    }
    g.beginPath(); for (let x = PAD; x <= w - PAD; x += 1) g.lineTo(x, this.y(value(this.t(x)))); g.strokeStyle = '#5ef0da'; g.lineWidth = 2; g.stroke();
    for (const [s, v] of keys) { const x = this.x(s - off), y = this.y(v), on = Math.abs(s - off - time) < 0.03, r = on ? 9 : 7; if (!this.sees(x)) continue; g.beginPath(); g.moveTo(x, y - r); g.lineTo(x + r, y); g.lineTo(x, y + r); g.lineTo(x - r, y); g.closePath(); g.fillStyle = on ? '#ffb454' : '#fff'; g.fill(); g.strokeStyle = '#04060b'; g.stroke(); }
    const x = this.x(time); if (x >= PAD - 1 && x <= w - PAD + 1) { g.fillStyle = '#ff6b35'; g.fillRect(x - 0.75, 0, 1.5, h); }
  }
}
