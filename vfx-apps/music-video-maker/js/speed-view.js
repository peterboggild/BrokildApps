/* The lane where the speed curve of a clip is drawn. Its width is the clip, its height the speed.
   Two taps = a new point, or take one away; drag = move it (Shift: finely). One tap = the playhead. Points land on the grid; Alt is free.
   Zooming and moving the view: js/time-view.js. */
import { Lane } from './time-view.js';
import { period, beatAt, barAt, snapTime, gridStep, place } from './timeline.js';
import { speedAt, FASTEST } from './speed.js';
import { RATE } from './beat.js';

const PAD = 16, TOP = 8, LINES = [0, 0.5, 1, 2, 4, 8], NICE = [0, 0.25, 0.5, 1, 1.5, 2, 3, 4, 6, 8];
/* Standing still at the bottom, as filmed at 2/5, then as much for every doubling. */
const up = (v) => (v < 1 ? v * 0.4 : 0.4 + Math.log2(v) * 0.2), down = (h) => (h < 0.4 ? h / 0.4 : 2 ** ((h - 0.4) / 0.2));
export const times = (v) => `${v < 0.995 ? +v.toFixed(2) : +v.toFixed(1)}×`;

export class SpeedView extends Lane { // its axis counts beats from the beginning of the clip
  /* on: { get: () => { c, start, end, long (its length before the footage ran out), project, feats, time }, begin(), set(points): done?, show(t), end() } */
  constructor(canvas, on, memory) {
    super(canvas, PAD, memory); this.on = on; this.point = -1; this.drag = null; this.tap = null;
    canvas.onpointerdown = (e) => this.press(e); canvas.onpointermove = (e) => this.move(e);
    canvas.onpointerup = (e) => this.up(e); canvas.onpointercancel = (e) => this.up(e, true);
  }
  get beats() { const { long, project: p } = this.on.get(); return long / period(p.song); }
  get ends() { return [0, this.beats]; }
  get headX() { const { start, time, project: p } = this.on.get(); return this.x((time - start) / period(p.song)); }
  y(v) { return this.h - TOP - up(v) * (this.h - 2 * TOP); }
  v(y) { return Math.max(0, Math.min(FASTEST, down(Math.max(0, Math.min(1, (this.h - TOP - y) / (this.h - 2 * TOP)))))); }
  get points() { const { c } = this.on.get(); return c.speed ? c.speed.points : []; }
  seen(q) { return q.b > -1e-6 && q.b < this.beats + 1e-6 && this.sees(this.x(q.b)); }

  /* From the finger to a place on the grid. */
  spot(x, y, free) {
    const { start, project: p } = this.on.get(), T = period(p.song), n = this.beats;
    let b = Math.max(0, Math.min(n, this.t(x))), v = this.v(y);
    if (!free) {
      const step = gridStep(p.song, this.zoom / T, p.triplets, 9), g = (snapTime(p.song, start + b * T, p.snap, step) - start) / T;
      // the ends of the clip are places too, on the grid or not
      const c = [g, 0, n].filter((k) => k > -1e-6 && k < n + 1e-6).sort((m, k) => Math.abs(m - b) - Math.abs(k - b))[0]; if (p.snap !== 'off') b = c;
      const near = NICE.find((k) => Math.abs(this.y(k) - y) < 5); if (near !== undefined) v = near;
    }
    return { b, v };
  }

  press(e) {
    const r = this.c.getBoundingClientRect(), x = e.clientX - r.left, y = e.clientY - r.top;
    if (this.drag) return;
    this.c.setPointerCapture(e.pointerId); e.preventDefault();
    this.on.begin();
    const q = this.points.slice(); let k = -1, best = e.pointerType === 'mouse' ? 13 : 24;
    q.forEach((a, i) => { const d = Math.hypot(this.x(a.b) - x, this.y(a.v) - y); if (this.seen(a) && d < best) { best = d; k = i; } });
    this.drag = { id: e.pointerId, touch: e.pointerType === 'touch', t0: this.t(x), k, q, x0: x, y0: y, x, y, dx: k >= 0 ? this.x(q[k].b) - x : 0, dy: k >= 0 ? this.y(q[k].v) - y : 0, moved: false };
    this.point = k;
    if (k >= 0) this.follow(); else if (!this.drag.touch) this.head(x);
    this.draw();
  }
  /* The playhead to the place under x. */
  head(x) { const { start, end, project: p } = this.on.get(); this.on.show(Math.max(start, Math.min(end - 0.01, start + this.t(x) * period(p.song)))); }
  add(x, y, free) {
    const { c } = this.on.get(), n = this.beats, q = this.points.slice(), a = this.spot(x, y, free);
    // a new point bends the curve only between its neighbours, so the ends get points of their own
    if (!q.some((m) => m.b <= 1e-6)) q.unshift({ b: 0, v: speedAt(c, 0) });
    if (!q.some((m) => m.b >= n - 1e-6)) q.push({ b: n, v: speedAt(c, n) });
    let k = q.findIndex((m) => m.b > a.b + 1e-6); if (k < 0) k = q.length;
    if (k > 0 && Math.abs(q[k - 1].b - a.b) < 1e-6 && (a.b < 1e-6 || a.b > n - 1e-6)) { k -= 1; q[k] = a; } else q.splice(k, 0, a);
    this.point = k; if (!this.on.set(q)) this.point = -1; this.follow();
  }
  move(e) {
    const d = this.drag;
    if (!d || d.id !== e.pointerId) return;
    const r = this.c.getBoundingClientRect(), x = e.clientX - r.left, y = e.clientY - r.top;
    if (!d.moved && Math.hypot(x - d.x0, y - d.y0) < 4) return;
    d.moved = true;
    if (d.k < 0) { if (d.touch) this.put(d.t0, x); else { this.head(x); this.draw(); } return; } // a finger swipes the view
    // Shift: the point goes a fifth of the way, from wherever it was when Shift went down
    if (e.shiftKey) { d.dx -= (x - d.x) * 0.8; d.dy -= (y - d.y) * 0.8; }
    d.x = x; d.y = y;
    const a = this.spot(x + d.dx, y + d.dy, e.altKey || e.shiftKey), lo = d.k ? d.q[d.k - 1].b : -Infinity, hi = d.k < d.q.length - 1 ? d.q[d.k + 1].b : Infinity;
    a.b = Math.max(lo, Math.min(hi, a.b));
    const q = d.q.slice(); q[d.k] = a;
    if (this.on.set(q)) d.q = q;
    this.follow(); this.draw();
  }
  up(e, off) {
    const d = this.drag;
    if (!d || d.id !== e.pointerId) return;
    this.drag = null;
    if (d.k < 0 && d.moved) return;
    const now = performance.now(), again = !off && !d.moved && this.tap && this.tap.k === d.k && now - this.tap.at < 400 && Math.abs(this.tap.x - d.x0) < 20;
    this.tap = d.moved || off || again ? null : { k: d.k, at: now, x: d.x0 };
    if (d.k < 0) { if (off) return; if (again) { this.add(d.x0, d.y0, e.altKey); this.on.end(); } else { if (d.touch) this.head(d.x0); this.on.end(); } return; }
    if (again) this.remove(); else this.on.end();
  }
  remove() { const q = this.points.slice(); if (!q[this.point]) return; q.splice(this.point, 1); this.on.begin(); this.on.set(q); this.point = -1; this.tap = null; this.on.end(); }
  follow() { const q = this.points[this.point], { start, end, project: p } = this.on.get(); if (q) this.on.show(Math.max(start, Math.min(end - 0.01, start + q.b * period(p.song)))); }

  /* What the chosen point says. */
  text() {
    const q = this.points[this.point], { c, start, project: p } = this.on.get();
    if (!q) return c.speed ? 'Tap twice for a new point' : 'Tap the line twice to bend it';
    const at = place(p.song, start + q.b * period(p.song));
    return `${times(q.v)} at bar ${at.bar}, beat ${+at.count.toFixed(2)}`;
  }

  draw() {
    const { c, start, end, project: p, feats, time } = this.on.get(), w = this.w, h = this.h, dpr = Math.min(3, devicePixelRatio || 1), T = period(p.song), n = this.beats;
    if (!w) return;
    if (this.c.width !== Math.round(w * dpr) || this.c.height !== Math.round(h * dpr)) { this.c.width = Math.round(w * dpr); this.c.height = Math.round(h * dpr); }
    const g = this.c.getContext('2d'); g.setTransform(dpr, 0, 0, dpr, 0, 0);
    g.fillStyle = '#0b0f18'; g.fillRect(0, 0, w, h);
    if (feats) { g.fillStyle = 'rgba(42,157,143,.25)'; for (let x = PAD; x < w - PAD; x += 2) { const s = Math.floor((start + this.t(x) * T + p.song.start) * RATE), m = Math.max(1, Math.ceil(2 / this.zoom * T * RATE)); let q = 0; for (let i = s; i < s + m; i += 1) q = Math.max(q, feats.env[i] || 0); g.fillRect(x, h - q * h * 0.6, 1.5, q * h * 0.6); } }
    const b0 = beatAt(p.song, start), step = gridStep(p.song, this.zoom / T, p.triplets, 9) || 1;
    for (let bar = barAt(p.song, b0 + 1e-3); bar.start < b0 + n; bar = barAt(p.song, bar.start + bar.len + 1e-3)) for (let k = 0; k < bar.len - 1e-6; k += step) {
      const x = this.x(bar.start + k - b0); if (x < PAD - 1 || x > w - PAD + 1) continue;
      g.fillStyle = k < 1e-6 ? 'rgba(215,226,240,.5)' : Math.abs(k - Math.round(k)) < 1e-6 ? 'rgba(143,161,184,.32)' : 'rgba(143,161,184,.13)'; g.fillRect(Math.round(x), 0, 1, h);
    }
    g.font = '10px system-ui'; g.textAlign = 'left';
    for (const v of LINES) { const y = this.y(v); g.fillStyle = v === 1 ? 'rgba(94,240,218,.45)' : 'rgba(143,161,184,.2)'; g.fillRect(PAD, Math.round(y), w - 2 * PAD, 1); g.fillStyle = '#8fa1b8'; g.fillText(v === 0.5 ? '½' : v, 3, y + 3); }
    const last = Math.max(PAD, Math.min(w - PAD, this.x((end - start) / T)));
    g.beginPath(); g.moveTo(PAD, this.y(0));
    for (let x = PAD; x <= last; x += 1) g.lineTo(x, this.y(speedAt(c, this.t(x))));
    g.lineTo(last, this.y(speedAt(c, Math.min(this.t(last), (end - start) / T) - 1e-6))); g.lineTo(last, this.y(0)); g.fillStyle = 'rgba(94,240,218,.14)'; g.fill();
    g.beginPath(); for (let x = PAD; x <= last; x += 1) g.lineTo(x, this.y(speedAt(c, this.t(x)))); g.strokeStyle = '#5ef0da'; g.lineWidth = 2; g.stroke();
    if (last < w - PAD - 1) { g.fillStyle = 'rgba(255,107,53,.16)'; g.fillRect(last, 0, w - PAD - last, h); g.fillStyle = '#ffb454'; g.textAlign = 'center'; if (w - PAD - last > 90) g.fillText('no more footage', (last + w - PAD) / 2, h / 2); }
    this.points.forEach((q, i) => { if (!this.seen(q)) return; g.beginPath(); g.arc(this.x(q.b), this.y(q.v), i === this.point ? 8 : 6, 0, 7); g.fillStyle = i === this.point ? '#ffb454' : '#5ef0da'; g.fill(); g.lineWidth = 2; g.strokeStyle = '#04060b'; g.stroke(); });
    const x = this.x((time - start) / T); if (x >= PAD - 1 && x <= w - PAD + 1) { g.fillStyle = '#ff6b35'; g.fillRect(x - 0.75, 0, 1.5, h); }
  }
}
