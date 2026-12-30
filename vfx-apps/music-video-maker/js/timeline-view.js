/* The strip under the preview. On a phone the playhead stands still in the middle and the film slides under it. On a large
   screen (tall) the film stands still and the playhead moves; `view` is then the time at the left edge. */
import { matter } from './fractal.js';
import { niceName, beatTime, beatAt, barAt, barStart, gridStep, place, clipStart, sourceTime, fadeInto, duration, gapOf, gapAt, moveCut, moveClip, moveMany, moveBetween, keep, edgeState, dragFade, moveOver, trimOver, snapTime, LANES } from './timeline.js';
import { speedAt } from './speed.js';
import { RATE } from './beat.js';
import { steer, zoomTo } from './time-view.js';
import { isEmpty, nameOf, parts, finishing } from './effects.js';

const OPEN = 4, WHOLE = 22; // the lanes a large screen always shows, and the height of the row for the whole video
const RULER = 20, CLIP_H = 54, LANE = 28, GRAB = 24, HOLD = 320, NAMES_W = 58, BAR = 12; // a key marker is 2 x mark wide (the getter mark)

export class TimelineView {
  constructor(canvas, player, get, on) {
    this.c = canvas; this.player = player; this.get = get; this.on = on;
    this.tall = false; this.ch = CLIP_H; this.lh = LANE; // tall = a large screen: all lanes open, and rows as high as there is room for
    this.view = 0; this.w = 0; this.seen = 0; this.loose = false; this.drop = null;
    this.zoom = 60; this.held1 = null; this.drag = null; this.selected = -1; this.trans = -1; this.layer = null; this.lanes = 0; this.more = 0; this.wh = 0; this.gap = -1; this.song = false; this.many = []; this.band = null;
    new ResizeObserver(() => this.draw()).observe(canvas);
    steer(this);
    canvas.addEventListener('pointerdown', (e) => this.down(e));
    canvas.addEventListener('pointermove', (e) => this.move(e));
    for (const n of ['pointerup', 'pointercancel']) canvas.addEventListener(n, (e) => this.up(e));
    canvas.addEventListener('contextmenu', (e) => e.preventDefault()); // a long press moves a clip
  }

  /* As the shared rules (js/time-view.js) need it. On a phone the playhead stands still in the middle: there the view moves by moving in the song. */
  get room() { return [this.left, this.w]; }
  get headX() { return this.x(this.player.time); }
  limit(z) { return Math.min(900, Math.max(this.tall ? 2 : 6, z)); }
  put(t, x) {
    if (this.tall) { this.view = t - (x - this.left) / this.zoom; this.loose = this.player.playing; } else { const to = Math.max(0, Math.min(duration(this.get().project), t - (x - this.w / 2) / this.zoom)); if (Math.abs(to - this.player.time) > 1e-4 && !this.player.playing) this.player.seek(to); }
    this.draw(); this.on.zoom();
  }
  letGo() { this.drag = null; }
  /* Without x: round the playhead, if it can be seen. */
  setZoom(z, x) { const p = this.headX; zoomTo(this, z, x ?? (p >= this.left && p <= this.w ? p : (this.left + this.w) / 2)); }
  /* Large screen: how much time is seen, how far there is to go, and moving along. */
  get left() { return this.tall ? NAMES_W : 0; }
  get foot() { return this.tall ? BAR : 0; }
  get span() { return Math.max(1, this.w - this.left) / this.zoom; }
  get far() { return Math.max(this.span, duration(this.get().project) + this.span * 0.25); }
  pan(px) { this.view += px / this.zoom; this.loose = this.player.playing; this.draw(); }
  /* Keep the playhead in sight, page by page, unless one is looking somewhere else. */
  follow() {
    const t = this.player.time, x = this.x(t), out = x < this.left || x > this.w - 12;
    if (!out) this.loose = false;
    if (Math.abs(t - this.seen) > 1e-6 && out && !this.drag && !(this.loose && this.player.playing)) this.view = t - this.span * 0.1;
    this.seen = t; this.view = Math.min(this.view, this.far - this.span); if (this.view < 8 / this.zoom) this.view = -8 / this.zoom; // a little air before the first bar
  }
  /* Something held at the edge of the window pulls the rest into sight. */
  pull(e) {
    const r = this.c.getBoundingClientRect(), x = e.clientX - r.left, d = this.drag, by = x > this.w - 28 ? 1 : x < this.left + 20 ? -1 : 0;
    this.held = e;
    if (!by || this.pulling || !d || !d.moved || d.bar || d.pan) return;
    this.pulling = setInterval(() => {
      const h = this.held, q = h.clientX - this.c.getBoundingClientRect().left, way = q > this.w - 28 ? 1 : q < this.left + 20 ? -1 : 0, was = this.view;
      if (!this.drag || !way) { clearInterval(this.pulling); this.pulling = 0; return; }
      this.view = Math.max(-8 / this.zoom, Math.min(this.view + way * 9 / this.zoom, this.far - this.span));
      if (this.view !== was) this.move(h);
    }, 30);
  }
  /* The grid that can be seen is the grid that is snapped to. */
  /* The lanes over the clips take room only when there is something in them, or something on its way up. */
  get cy() { return this.top + this.lanes * this.lh; }
  /* Above the lanes, for it lies over everything: what the whole video wears. The row is there when it wears something. */
  get top() { return 24 + this.wh; }
  laneAt(y) { return Math.max(0, Math.min(LANES, this.lanes) - 1 - Math.max(0, Math.floor((y - this.top) / this.lh))); }
  onWhole(x, y) { return this.wh > 0 && y >= 23 && y < this.top && x >= Math.max(this.left, this.x(0)) && x <= this.x(duration(this.get().project)); }
  /* The + beside the name of the highest lane. */
  onPlus(x, y) { return this.tall && this.lanes < LANES && x >= NAMES_W - 22 && x < NAMES_W && y >= this.top && y < this.top + this.lh; }
  get sy() { return this.cy + this.ch + 6; }
  laneY(l) { return this.top + (this.lanes - 1 - l) * this.lh; }
  setLanes() {
    const h = this.c.clientHeight - 24;
    const { over, look, finish } = this.get().project, d = this.drag, carry = d && d.item && d.moved && !d.side && !d.slide, high = Math.max(-1, ...over.map((o) => o.lane));
    // one free lane stays on top. While something is carried the number of lanes stands still, or it would climb by itself
    let n = this.tall ? Math.min(LANES, Math.max(OPEN, this.more, high + 2)) : over.length ? Math.min(LANES, Math.max(2, high + (carry ? 2 : 1))) : 0;
    if (carry) n = d.rows = d.rows || n;
    const wh = this.get().project.clips.length && (!isEmpty(look) || finishing(finish)) ? WHOLE : 0;
    if (this.tall) {
      this.lh = Math.max(24, Math.min(46, Math.round(h * 0.11))); if (n > OPEN) this.lh = Math.max(14, Math.min(this.lh, Math.floor(h * 0.5 / n)));
      this.ch = Math.max(h < 220 && n > OPEN ? 36 : CLIP_H, Math.min(120, Math.round((h - wh - n * this.lh) * 0.55)));
    } else { this.lh = n > OPEN ? Math.max(16, Math.floor(LANE * 5 / n)) : LANE; this.ch = CLIP_H; }
    const room = n * (this.tall ? 1 : this.lh / LANE); this.lanes = n;
    if (room !== this.laneRoom) { this.laneRoom = room; this.c.style.setProperty('--lanes', room); }
    if (wh !== this.wh) { this.wh = wh; this.c.style.setProperty('--whole', wh + 'px'); }
  }
  /* What lies at a place on the timeline. */
  what(x, y) {
    const { project: p } = this.get(), t = this.t(x), hit = this.itemAt(x, y);
    if (hit) return ['layer', hit.o.id];
    if (this.onWhole(x, y)) return ['whole', this.fin && (this.fin[0] === null || (x >= this.fin[0] && x <= this.fin[1])) ? 'finish' : 'look'];
    if (y >= this.cy - 4 && y <= this.cy + this.ch + 4) {
      const g = p.clips.findIndex((_, i) => t < clipStart(p, i) && t >= clipStart(p, i) - gapOf(p, i)); if (g >= 0) return ['gap', g];
      const i = p.cuts.findIndex((c) => t < c); if (i >= 0 && t >= 0) return ['clip', i];
    }
    return y > this.sy ? ['song'] : ['all'];
  }
  get item() { return this.get().project.over.find((o) => o.id === this.layer) || null; }
  /* The chosen gap, as the clip after it. */
  get hole() { return this.selected < 0 && this.trans < 0 && this.layer === null && gapOf(this.get().project, this.gap) > 0 ? this.gap : -1; }
  itemAt(x, y) {
    if (y < this.top - 2 || y >= this.cy - 2) return null;
    const o = this.get().project.over.find((q) => { const top = this.laneY(q.lane); return y >= top && y < top + this.lh && x > this.x(q.start) - 10 && x < this.x(q.end) + 10; });
    if (!o) return null;
    const a = this.x(o.start), b = this.x(o.end), g = Math.min(18, (b - a) / 3);
    return { o, edge: o.id !== this.layer ? 0 : x < a + g ? -1 : x > b - g ? 1 : 0 };
  }
  /* Where the settings of a fractal, or of the effects on something, have their key markers. off: how far their own seconds are from the video's.
     One marker stands for every setting with a key at that moment, and dragging it sideways moves them all (markAt, down, move). */
  marks(g, all, off, y, x0, x1, size = this.mark) {
    all = all.filter((f) => f && f.keys); if (!all.length) return;
    g.save(); g.shadowBlur = 0; g.strokeStyle = '#04060b'; g.lineWidth = 1.5;
    const held = this.drag && this.drag.mark;
    for (const s of new Set(all.flatMap((f) => Object.values(f.keys)).flatMap((k) => k.at.map((q) => q[0])))) {
      const x = this.x(s - off); if (x < x0 || x > x1 || x < this.left || x > this.w) continue;
      const on = held && held.all[0] === all[0] && Math.abs(held.s - s) < 1e-6, r = on ? size + 2 : size;
      g.beginPath(); g.moveTo(x, y - r); g.lineTo(x + r, y); g.lineTo(x, y + r); g.lineTo(x - r, y); g.closePath(); g.fillStyle = on ? '#ffb454' : '#fff'; g.fill(); g.stroke();
      this.spots.push({ x, y, r, s, off, all, a: this.t(Math.max(x0, this.left)), b: this.t(Math.min(x1, this.w)) });
    }
    g.restore();
  }
  /* The key marker under a point, as drawn last; the nearest one, the last drawn if two lie on each other. */
  markAt(x, y, touch) {
    let best = null, d = Infinity;
    for (const m of this.spots || []) { const e = Math.max(Math.abs(m.x - x), Math.abs(m.y - y) * 1.2); if (e <= (touch ? Math.max(18, m.r + 6) : m.r + 3) && e < d) { d = e; best = m; } }
    return best;
  }
  /* Drag a key marker to video time t: every key at that moment, in every setting it stands for, moves there, never past its neighbours. */
  moveMark(d, t) {
    const m = d.mark, s = Math.max(m.a, Math.min(m.b, t)) + m.off;
    m.all.forEach((f, j) => {
      for (const [id, at] of Object.entries(d.was[j])) {
        const i = at.findIndex((q) => Math.abs(q[0] - m.s0) < 1e-6); if (i < 0) continue;
        const lo = i ? at[i - 1][0] + 0.02 : -Infinity, hi = i < at.length - 1 ? at[i + 1][0] - 0.02 : Infinity;
        f.keys[id].at = at.map((q, k) => (k === i ? [Math.max(lo, Math.min(hi, s)), q[1]] : [...q]));
      }
    });
    m.s = s; return s - m.off;
  }
  get mark() { return this.tall ? 10 : 8; }
  get step() { const { project: p } = this.get(); return gridStep(p.song, this.zoom, p.triplets); }
  x(t) { return this.tall ? NAMES_W + (t - this.view) * this.zoom : this.w / 2 + (t - this.player.time) * this.zoom; }
  t(x) { return this.tall ? this.view + (x - NAMES_W) / this.zoom : this.player.time + (x - this.w / 2) / this.zoom; }

  /* Every edge that can be dragged. A chosen clip has its own two; otherwise a border between two that touch moves both.
     cut = the clip before the edge, at = 'start' | 'end' | 'both' */
  edges() {
    const { project: p } = this.get(), k = this.selected, out = [], n = p.clips.length;
    for (let i = -1; i < n; i += 1) {
      if (i < n - 1 && (i + 1 === k || gapOf(p, i + 1))) out.push({ cut: i, at: 'start', t: clipStart(p, i + 1) });
      if (i >= 0 && (i === k || i === n - 1 || gapOf(p, i + 1))) out.push({ cut: i, at: 'end', t: p.cuts[i] });
      else if (i >= 0 && i + 1 !== k) out.push({ cut: i, at: 'both', t: p.cuts[i] });
    }
    return out;
  }
  cutNear(x, y) {
    const { project: p } = this.get();
    if (y < this.cy - 8 || y > this.cy + this.ch + 8) return null;
    // A narrow clip keeps its middle third free, so it can still be tapped.
    const on = p.cuts.findIndex((c, i) => this.t(x) >= clipStart(p, i) && this.t(x) < c), room = on < 0 ? GRAB : (p.cuts[on] - clipStart(p, on)) * this.zoom / 3;
    let best = null, d = GRAB;
    for (const g of this.edges()) { const e = Math.abs(this.x(g.t) - x); if (e < d && e <= room) { d = e; best = g; } }
    return best;
  }

  /* The round handle where the chosen transition begins, on the lower half of the clips. */
  edgeNear(x, y) {
    const { project: p } = this.get(), i = this.trans;
    if (i < 0 || i >= p.clips.length - 1 || y < this.cy + this.ch / 2 || y > this.cy + this.ch + 14) return false;
    const e = Math.abs(this.x(p.cuts[i] - fadeInto(p, i + 1)) - x), c = Math.abs(this.x(p.cuts[i]) - x);
    return e < GRAB && e <= c;
  }

  down(e) {
    const r = this.c.getBoundingClientRect(), x = e.clientX - r.left, y = e.clientY - r.top;
    if (e.button === 2) return; // the menu
    this.c.setPointerCapture(e.pointerId);
    this.held1 = e.pointerId;
    if (this.tall && y > this.c.clientHeight - BAR - 2) { this.drag = { bar: true, x0: x, v0: this.view, moved: true }; return; }
    if (this.tall && y < 23) { this.player.pause(); this.drag = { scrub: true, x0: x, y0: y, moved: true }; this.scrub(x); return; }
    if (this.onPlus(x, y)) { this.more = this.lanes + 1; this.drag = null; this.draw(); return; }
    const mark = this.markAt(x, y, e.pointerType === 'touch');
    if (mark) { // a key marker: the playhead goes to it, and a drag sideways moves it
      if (this.player.playing) this.player.pause();
      this.drag = { mark: { ...mark, s0: mark.s }, was: mark.all.map((f) => Object.fromEntries(Object.entries(f.keys).map(([id, k]) => [id, k.at.map((q) => [...q])]))), x0: x, y0: y, grab: mark.x - x, moved: false };
      this.player.seek(Math.max(0, mark.s - mark.off)); this.draw(); return;
    }
    const hit = this.itemAt(x, y);
    if (hit) {
      if (this.player.playing) this.player.pause();
      const { o, edge } = hit;
      this.drag = { cut: -1, item: o, side: edge, slide: this.slide && o.id === this.layer, in0: o.in, grab: this.t(x) - (edge > 0 ? o.end : o.start), touch: e.pointerType === 'touch', x0: x, y0: y, moved: false };
      this.draw(); return;
    }
    const p = this.get().project, k = this.selected, slide = this.slide && k >= 0 && y >= this.cy && y <= this.cy + this.ch && x > this.x(clipStart(p, k)) && x < this.x(p.cuts[k]);
    const on = y >= this.cy && y <= this.cy + this.ch ? p.cuts.findIndex((c, i) => this.t(x) >= clipStart(p, i) && this.t(x) < c) : -1;
    const edge = !slide && this.edgeNear(x, y), near = edge || slide ? null : this.cutNear(x, y);
    if (this.player.playing) this.player.pause();
    const d = this.drag = { cut: near ? near.cut : -1, at: near && near.at, from: near && near.t, edge, slide, base: edgeState(p), up: !near && !edge && !slide ? on : -1, in0: slide ? p.clips[k].in : 0, x0: x, y0: y, slack: e.pointerType === 'mouse' ? 4 : 7, mouse: e.pointerType === 'mouse', touch: e.pointerType === 'touch', t0: this.t(x), v0: this.view, time0: this.player.time, moved: false };
    if (d.mouse && on < 0 && !near && !edge && !slide && y >= this.cy && y <= this.cy + this.ch && this.t(x) >= 0) d.band = true; // from an empty place on the clips row: a rectangle that chooses what it touches
    // held still for a moment: the clip itself is taken hold of
    if (d.up >= 0) setTimeout(() => {
      if (this.drag !== d || d.moved || d.up < 0) return;
      if (navigator.vibrate) navigator.vibrate(12);
      if (this.many.length > 1 && this.many.includes(on)) d.group = true; else this.on.select(on);
      d.from = clipStart(this.get().project, on); d.hold = on; this.draw();
    }, HOLD);
    this.draw();
  }

  scrub(x) { this.player.seek(Math.max(0, Math.min(duration(this.get().project), this.t(x)))); this.draw(); }

  move(e) {
    const r = this.c.getBoundingClientRect(), x = e.clientX - r.left, y = e.clientY - r.top;
    if (this.held1 !== e.pointerId) { this.c.style.cursor = this.onPlus(x, y) || (this.onWhole(x, y) && !this.markAt(x, y, false)) ? 'pointer' : this.markAt(x, y, false) ? 'ew-resize' : (this.edgeNear(x, e.clientY - r.top) || this.cutNear(x, e.clientY - r.top) || (this.itemAt(x, e.clientY - r.top) || {}).edge) ? 'ew-resize' : this.tall && (y < 23 || y > this.c.clientHeight - BAR || !['clip', 'layer'].includes(this.what(x, y)[0])) ? 'default' : 'grab'; return; }
    const d = this.drag;
    if (!d) return;
    if (this.tall) this.pull(e);
    if (d.bar) { this.view = d.v0 + (x - d.x0) / (this.w - this.left) * this.far; this.loose = this.player.playing; this.draw(); return; }
    if (d.scrub) { this.scrub(x); return; }
    if (d.mark) {
      if (!d.moved && Math.abs(x - d.x0) < 4) return;
      d.moved = true; const p = this.get().project; let t = this.t(x + d.grab);
      if (!e.altKey && p.snap !== 'off') t = snapTime(p.song, t, p.snap, this.step);
      this.player.seek(Math.max(0, this.moveMark(d, t))); this.on.moved(); this.draw(); return;
    }
    // a clip taken upwards leaves the row and becomes a layer under the same finger
    if (d.up >= 0 && this.many.length > 1 && this.many.includes(d.up) && y < d.y0 - 16 && Math.abs(x - d.x0) < 30 && d.y0 - y > Math.abs(x - d.x0)) { this.drag = null; this.on.liftMany(); return; }
    if (d.up >= 0 && y < d.y0 - 16 && Math.abs(x - d.x0) < 30 && d.y0 - y > Math.abs(x - d.x0)) {
      const at = this.t(d.x0), o = this.on.lift(d.up);
      d.up = -1;
      if (!o) return;
      this.drag = { cut: -1, item: o, side: 0, grab: at - o.start, x0: x, y0: y, moved: true }; this.setLanes(); this.draw(); return;
    }
    if (!d.moved && Math.abs(x - d.x0) < (d.slack || 4) && !(d.item && Math.abs(y - d.y0) > 8)) return;
    // with a mouse on a large screen a clip is simply dragged; there is no need to hold it first
    if (this.tall && d.mouse && d.up >= 0 && !d.moved) { const i = d.up; d.up = -1; if (this.many.length > 1 && this.many.includes(i)) d.group = true; else this.on.select(i); d.from = clipStart(this.get().project, i); d.hold = i; }
    d.moved = true;
    if (d.item && !d.slide) {
      const p = this.get().project, o = d.item, t = this.t(x) - d.grab;
      if (this.layer !== o.id) this.on.layer(o.id, true);
      d.down = !d.side && o.asset && y > this.cy + 8 && y < this.sy + 30 ? Math.max(0, this.t(x)) : null;
      if (d.down === null && (d.side ? trimOver(p, o, d.side, t, this.step) : moveOver(p, o, t, y < this.cy ? this.laneAt(y) : o.lane, this.step))) { this.on.moved(); this.player.show(); }
      this.draw(); return;
    }
    if (d.band) {
      const p = this.get().project, a = Math.min(this.t(d.x0), this.t(x)), b = Math.max(this.t(d.x0), this.t(x)), y0 = Math.min(d.y0, y), y1 = Math.max(d.y0, y);
      this.band = { x0: Math.min(d.x0, x), x1: Math.max(d.x0, x), y0, y1 };
      this.many = y1 >= this.cy && y0 <= this.cy + this.ch ? p.clips.map((_, i) => i).filter((i) => clipStart(p, i) < b && p.cuts[i] > a) : [];
      this.draw(); return;
    }
    if (d.group) {
      const p = this.get().project, o = { base: d.base }, t = d.from + this.t(x) - d.t0, to = p.snap === 'off' ? t : snapTime(p.song, t, p.snap, this.step);
      if (moveMany(p, this.many, to - d.from, o)) { this.on.cut(); this.player.show(); }
      this.on.why(o.why); this.draw(); return;
    }
    if (d.slide) { this.on.slide(d.in0 - (x - d.x0) / this.zoom); } else if (d.edge) {
      if (dragFade(this.get().project, this.trans, this.t(x), this.step)) { this.on.trans(this.trans, true); this.player.show(); }
    } else if (d.at || d.hold !== undefined) {
      const o = { step: this.step, ripple: this.on.ripple(e), edge: d.at, base: d.base }, p = this.get().project, t = d.from + this.t(x) - d.t0;
      // a clip held close to a cut with no gap pushes itself in there for as long as it is held close; let go there, it stays
      const inRow = y > this.cy - 8 && y < this.cy + this.ch + 8;
      if (d.ins) {
        if (inRow && Math.abs(x - this.x(d.ins.T)) < 34) { this.draw(); return; }
        d.ins.back(); d.hold = d.ins.was; this.selected = d.hold; d.ins = null; this.on.cut(); this.player.show();
      } else if (!d.at && inRow) {
        if (moveClip(p, d.hold, d.from, { ...o, ripple: 'off' })) this.on.cut();
        const k = this.joinNear(x, d.hold);
        if (k !== null) {
          const back = keep(p), was = d.hold, h = moveBetween(p, d.hold, k);
          if (h !== false) { d.ins = { T: clipStart(p, h), back, was }; d.into = null; this.drop = null; d.hold = h; this.selected = h; this.on.cut(); this.player.show(); this.draw(); return; }
        }
      }
      // a clip held over a gap somewhere else is going there: it is shown, and done when it is let go
      const g = d.at ? -1 : gapAt(p, this.t(x)), past = !d.at && g < 0 && d.hold < p.clips.length - 1 && this.t(x) >= duration(p), far = (past || (g >= 0 && g !== d.hold && g !== d.hold + 1)) && y > this.cy - 8 && y < this.cy + this.ch + 8;
      if (far) {
        if (moveClip(p, d.hold, d.from, { ...o, ripple: 'off' })) { this.on.cut(); this.player.show(); }
        d.into = { t: this.t(x), s: t }; const a = Math.max(duration(p), t); this.drop = past ? { what: 'gap', start: a, end: a + p.cuts[d.hold] - clipStart(p, d.hold), says: 'Move it here' } : { what: 'gap', start: clipStart(p, g) - gapOf(p, g), end: clipStart(p, g), says: 'Move it here' };
      } else {
        if (d.into) { d.into = null; this.drop = null; }
        if (d.at ? moveCut(p, d.cut, t, o) : moveClip(p, d.hold, t, o)) { this.on.cut(); this.player.show(); }
        this.on.why(o.why);
      }
    }
    else if (this.tall && d.mouse) this.scrub(x);
    else { d.pan = true; this.put(d.t0, x); }
    this.draw();
  }

  up(e) {
    if (this.held1 === e.pointerId) this.held1 = null;
    const d = this.drag;
    this.drag = null;
    if (d && (d.bar || d.scrub)) { this.draw(); return; }
    if (d && d.mark) { if (d.moved) this.on.marked(); this.draw(); return; }
    if (d && d.slide && d.moved) this.on.slid();
    if (d && d.band && d.moved) { this.band = null; this.on.many(this.many); this.draw(); return; }
    if (d && d.group && d.moved) { this.draw(); return; }
    if (d && d.ins) { if (e.type === 'pointerup') this.on.inserted(d.hold); else { d.ins.back(); this.selected = d.ins.was; this.on.cut(); } this.draw(); return; }
    if (d && d.into) { this.drop = null; if (e.type === 'pointerup') this.on.into(d.hold, d.into.t, d.into.s); this.draw(); return; }
    if (d && d.item && d.down != null && e.type === 'pointerup') this.on.lower(d.item, d.down);
    if (d && d.item && !d.moved && e.type === 'pointerup') { if (d.slide) this.on.slid(); else { const t = this.t(d.x0); this.on.layer(d.item.id); if (d.touch) this.player.seek(t); if (!isEmpty(d.item.look) && d.x0 - Math.max(this.x(d.item.start), this.left) < 24) this.on.row(e.clientX, e.clientY); } this.draw(); return; } // on its star: the row of what it wears
    if (d && !d.moved && e.type === 'pointerup') {
      const { project: p } = this.get(), t = this.t(d.x0);
      const border = d.at && d.cut >= 0 && d.cut < p.clips.length - 1 && !gapOf(p, d.cut + 1), hole = p.clips.findIndex((_, k) => t < clipStart(p, k) && t >= clipStart(p, k) - gapOf(p, k));
      const i = border ? d.cut : d.at || hole >= 0 ? -1 : p.cuts.findIndex((c, k) => k < p.clips.length - 1 && t < c && t > c - fadeInto(p, k + 1));
      const [row, which] = this.what(d.x0, d.y0);
      const sk = d.y0 > this.cy + this.ch - 24 && d.y0 <= this.cy + this.ch && t >= 0 && t < duration(p) ? p.cuts.findIndex((c) => t < c) : -1, star = sk >= 0 && t >= clipStart(p, sk) && !isEmpty(p.clips[sk].look) && d.x0 - Math.max(this.x(clipStart(p, sk)), this.left) < 24; // on the star of a clip: the row of what it wears
      if (d.slide) this.on.slid();
      else if (star) { this.on.select(sk); this.on.row(e.clientX, e.clientY); }
      else if (row === 'whole') { this.on.whole(which); if (d.touch) this.player.seek(t); }
      else if (d.hold !== undefined) { /* already chosen */ }
      else if (d.edge) this.on.trans(this.trans);
      else if (i >= 0 && d.y0 >= this.cy - 8 && d.y0 <= this.cy + this.ch + 8) this.on.trans(i);
      else if (d.at) this.on.select(d.at === 'start' ? d.cut + 1 : d.cut);
      else if (hole >= 0 && d.y0 >= this.cy && d.y0 <= this.cy + this.ch) this.on.gap(hole);
      else if (d.y0 >= this.cy && d.y0 <= this.cy + this.ch && t >= 0 && t < duration(p)) { const k = p.cuts.findIndex((c) => t < c); this.on.select(k); if (d.touch) this.player.seek(t); if (!isEmpty(p.clips[k].look) && d.x0 - Math.max(this.x(clipStart(p, k)), this.left) < 24 && d.y0 > this.cy + this.ch - 24) this.on.row(e.clientX, e.clientY); } // with a finger a tap also moves the playhead
      else if (d.y0 > this.sy) { this.on.song(); this.player.seek(t); }
      else { this.on.away(); this.player.seek(t); }
    }
    this.draw();
  }

  draw() {
    this.setLanes();
    const c = this.c, dpr = Math.min(3, window.devicePixelRatio || 1), w = c.clientWidth, full = c.clientHeight, h = full - this.foot;
    if (!w) return;
    this.w = w; this.spots = []; if (this.tall) this.follow();
    if (c.width !== Math.round(w * dpr) || c.height !== Math.round(full * dpr)) { c.width = Math.round(w * dpr); c.height = Math.round(full * dpr); }
    const g = c.getContext('2d'), { project: p, assets, feats } = this.get(), song = p.song;
    g.setTransform(dpr, 0, 0, dpr, 0, 0);
    g.fillStyle = '#0b0f18'; g.fillRect(0, 0, w, full);
    const from = this.t(this.left), to = this.t(w), end = duration(p);

    // the song
    const thin = h - this.sy < 24, mid = (this.sy + h) / 2, amp = (h - this.sy) / 2 - (thin ? 1 : 3);
    if (feats) {
      g.fillStyle = thin ? '#1d5f5b' : '#2a9d8f';
      for (let x = 0; x < w; x += 2) {
        const s = Math.floor((this.t(x) + song.start) * RATE), n = Math.max(1, Math.ceil(2 / this.zoom * RATE));
        if (this.t(x) < 0) continue;
        let m = 0; for (let i = s; i < s + n; i += 1) m = Math.max(m, feats.env[i] || 0);
        if (m) g.fillRect(x, mid - m * amp, 1.5, m * amp * 2);
      }
      if (p.snap === 'hit') { g.fillStyle = '#ffb454'; for (const s of song.hits) { const t = s - song.start; if (t >= from && t <= to && t >= 0) { g.beginPath(); g.arc(this.x(t), this.sy + 4, 2.5, 0, 7); g.fill(); } } }
    } else { g.fillStyle = '#5c6c83'; g.font = '12px system-ui'; g.textAlign = 'left'; if (this.x(0) < w) g.fillText('No song yet', Math.max(this.left + (this.tall ? 8 : 44), this.x(0) + 8), mid + 4); }

    if (this.song && this.selected < 0 && this.layer === null) { g.strokeStyle = '#ffb454'; g.lineWidth = 2; g.strokeRect(Math.max(1, this.x(0)), this.sy + 1, Math.min(w - 1, this.x(end)) - Math.max(1, this.x(0)), h - this.sy - 2); }
    // clips
    g.save();
    p.clips.forEach((clip, i) => {
      if (gapOf(p, i)) { // nothing here: black in the video
        const b = this.x(clipStart(p, i)), a0 = b - gapOf(p, i) * this.zoom, sel = i === this.hole;
        g.save(); g.setLineDash([4, 4]); g.lineWidth = sel ? 2 : 1; g.strokeStyle = sel ? '#ffb454' : '#33465f'; g.fillStyle = sel ? 'rgba(255,180,84,.12)' : '#04060b'; g.beginPath(); g.roundRect(a0 + 2, this.cy + 1, Math.max(1, b - a0 - 4), this.ch - 2, 6); g.fill(); g.stroke(); g.restore();
        if (b - a0 > 70) { g.fillStyle = sel ? '#ffb454' : '#5c6c83'; g.font = '11px system-ui'; g.textAlign = 'center'; g.fillText('gap', (Math.max(this.left, a0) + Math.min(w, b)) / 2, this.cy + 31); }
      }
      const a = matter(clip, assets), x0 = this.x(clipStart(p, i)), x1 = this.x(p.cuts[i]);
      if (x1 < 0 || x0 > w) return;
      g.save(); g.beginPath(); g.roundRect(x0 + 1, this.cy, x1 - x0 - 2, this.ch, 7); g.clip();
      for (let x = x0 + Math.max(0, Math.floor(-x0 / this.ch)) * this.ch; x < Math.min(x1, w); x += this.ch) g.drawImage(a.thumb, x, this.cy, this.ch, this.ch);
      g.fillStyle = 'rgba(4,6,11,.35)'; g.fillRect(x0, this.cy, x1 - x0, this.ch);
      const d = fadeInto(p, i + 1);
      if (d) { const xf = this.x(p.cuts[i] - d); g.fillStyle = i === this.trans ? 'rgba(255,180,84,.7)' : 'rgba(94,240,218,.45)'; g.beginPath(); g.moveTo(xf, this.cy + this.ch); g.lineTo(x1, this.cy + this.ch); g.lineTo(x1, this.cy); g.fill(); }
      g.fillStyle = '#fff'; g.font = '600 11px system-ui'; g.textAlign = 'left'; g.shadowColor = '#000'; g.shadowBlur = 3; g.fillText(`${i + 1}  ${niceName(a.name)}`, Math.max(x0, this.left) + (i === this.selected && !this.slide ? 18 : 8), this.cy + 15);
      if (a.lost) { g.fillStyle = 'rgba(120,20,20,.55)'; g.fillRect(x0, this.cy, x1 - x0, this.ch); g.fillStyle = '#ffb454'; if (x1 - x0 > 70) g.fillText('pick again', Math.max(x0, this.left) + 8, this.cy + 32); }
      if (clip.speed) { // how fast it runs: as filmed lies in the middle
        const s = clipStart(p, i), T = 60 / song.bpm; g.beginPath();
        for (let x = Math.max(this.left, x0); x <= Math.min(w, x1); x += 2) { const v = speedAt(clip, (this.t(x) - s) / T); g.lineTo(x, this.cy + this.ch * (v < 1 ? 0.92 - 0.37 * v : 0.55 - 0.12 * Math.log2(v))); }
        g.strokeStyle = '#5ef0da'; g.lineWidth = 2; g.shadowBlur = 0; g.stroke(); g.shadowBlur = 3;
      }
      if (clip.fractal) this.marks(g, [clip.fractal], sourceTime(p, i, clipStart(p, i)) - clipStart(p, i), this.cy + this.ch - this.mark - 5, x0, x1);
      this.marks(g, [clip.look, ...parts(clip.look)], (clip.mark || 0) - clipStart(p, i), this.cy + this.ch - this.mark - 5, x0, x1);
      if (clip.sound) { g.fillStyle = '#5ef0da'; g.fillText('♪', Math.max(x0, this.left) + (isEmpty(clip.look) ? 8 : 22), this.cy + this.ch - 7); }
      if (i === this.selected && x1 - x0 > 90) { g.fillStyle = '#fff'; g.textAlign = 'right'; g.fillText(`${(p.cuts[i] - clipStart(p, i)).toFixed(2)} s`, Math.min(x1, w) - 18, this.cy + this.ch - 7); g.textAlign = 'left'; }
      if (!isEmpty(clip.look)) { g.fillStyle = '#5ef0da'; g.fillText('✦', Math.max(x0, this.left) + 8, this.cy + this.ch - 7); }
      g.restore();
      if (i === this.selected && this.slide) { g.fillStyle = 'rgba(255,180,84,.3)'; g.fillRect(x0 + 1, this.cy, x1 - x0 - 2, this.ch); g.fillStyle = '#fff'; g.font = '600 13px system-ui'; g.textAlign = 'center'; g.fillText('◀ slide ▶', (Math.max(this.left, x0) + Math.min(w, x1)) / 2, this.cy + 34); }
      if (this.many.length > 1 && this.many.includes(i)) { g.strokeStyle = '#ffb454'; g.lineWidth = 2; g.fillStyle = 'rgba(255,180,84,.18)'; g.beginPath(); g.roundRect(x0 + 2, this.cy + 1, x1 - x0 - 4, this.ch - 2, 6); g.fill(); g.stroke(); }
      if (i === this.selected) { g.strokeStyle = '#ffb454'; g.lineWidth = 2; g.beginPath(); g.roundRect(x0 + 2, this.cy + 1, x1 - x0 - 4, this.ch - 2, 6); if (this.drag && this.drag.hold === i) { g.lineWidth = 4; g.fillStyle = 'rgba(255,180,84,.2)'; g.fill(); } g.stroke(); }
    });
    g.restore();

    // layers
    for (let l = 0; l < this.lanes; l += 1) { g.fillStyle = 'rgba(143,161,184,.07)'; g.fillRect(Math.max(0, this.x(0)), this.laneY(l), Math.min(w, this.x(end)) - Math.max(0, this.x(0)), this.lh - 3); }
    for (const o of p.over) {
      const x0 = this.x(o.start), x1 = this.x(o.end), y = this.laneY(o.lane), H = this.lh - 3, a = matter(o, assets), sel = o.id === this.layer;
      if (x1 < 0 || x0 > w) continue;
      g.save(); g.globalAlpha = o.start >= end || (this.drag && this.drag.item === o && this.drag.down != null) ? 0.35 : 1;
      g.beginPath(); g.roundRect(x0 + 0.5, y, x1 - x0 - 1, H, 5); g.clip();
      g.fillStyle = o.kind === 'text' ? '#5b3d8f' : o.kind === 'fx' ? '#1d4f7a' : '#1b2a40'; g.fillRect(x0, y, x1 - x0, H);
      if (a) { for (let x = x0 + Math.max(0, Math.floor(-x0 / H)) * H; x < Math.min(x1, w); x += H) g.drawImage(a.thumb, x, y, H, H); g.fillStyle = 'rgba(4,6,11,.4)'; g.fillRect(x0, y, x1 - x0, H); }
      const T = this.zoom * 60 / song.bpm; g.fillStyle = 'rgba(94,240,218,.5)';
      if (o.fadeIn) { g.beginPath(); g.moveTo(x0, y); g.lineTo(Math.min(x1, x0 + o.fadeIn * T), y); g.lineTo(x0, y + H); g.fill(); }
      if (o.fadeOut) { g.beginPath(); g.moveTo(x1, y); g.lineTo(Math.max(x0, x1 - o.fadeOut * T), y); g.lineTo(x1, y + H); g.fill(); }
      g.fillStyle = '#fff'; g.font = '600 11px system-ui'; g.textAlign = 'left'; g.shadowColor = '#000'; g.shadowBlur = 3;
      if (a && a.lost) { g.fillStyle = 'rgba(120,20,20,.55)'; g.fillRect(x0, y, x1 - x0, H); g.fillStyle = '#ffb454'; }
      g.fillText((a && a.lost ? 'pick again: ' : '') + (o.sound ? '♪ ' : '') + (isEmpty(o.look) && o.kind !== 'fx' ? '' : '✦ ') + (o.kind === 'fx' ? nameOf(o.look) || 'Effect: choose one' : o.kind === 'text' ? `“${o.text.say.replace(/\n/g, ' ')}”` : niceName(a.name)), Math.max(x0, this.left) + (sel ? 16 : 7), y + H / 2 + 4.5);
      g.restore();
      if (o.fractal) this.marks(g, [o.fractal], o.in - o.start, y + H / 2, x0, x1, Math.min(this.mark, H / 2 - 2));
      this.marks(g, [o.look, ...parts(o.look)], (o.mark || 0) - o.start, y + H / 2, x0, x1, Math.min(this.mark, H / 2 - 2));
      if (sel) {
        g.strokeStyle = '#ffb454'; g.lineWidth = 2; g.beginPath(); g.roundRect(x0 + 1, y + 1, x1 - x0 - 2, H - 2, 5); g.stroke();
        if (this.slide) { g.fillStyle = 'rgba(255,180,84,.35)'; g.fillRect(x0, y, x1 - x0, H); }
        else { g.fillStyle = '#ffb454'; for (const q of [x0 + 2, x1 - 11]) { g.beginPath(); g.roundRect(q, y + 3, 9, H - 6, 4); g.fill(); } }
      }
    }
    if (this.drag && this.drag.down != null) { const b = [0, ...p.cuts].reduce((m, c) => (Math.abs(c - this.drag.down) < Math.abs(m - this.drag.down) ? c : m), 0); g.fillStyle = '#ffb454'; g.fillRect(this.x(b) - 2, this.cy - 3, 4, this.ch + 6); }

    // what the whole video wears
    this.fin = null; // where Finish can be pressed; [null] when there is nothing else
    if (this.wh) {
      const x0 = this.x(0), x1 = this.x(end), y = 24, H = this.wh - 3, L = Math.max(x0, this.left) + 7, a = isEmpty(p.look) ? '' : `✦ Whole video: ${nameOf(p.look)}`, b = finishing(p.finish) ? (a ? 'Finish' : '✦ Whole video: Finish') : '';
      g.save(); g.beginPath(); g.roundRect(x0 + 0.5, y, Math.max(1, x1 - x0 - 1), H, 5); g.clip(); g.fillStyle = '#14506a'; g.fillRect(x0, y, x1 - x0, H);
      g.font = '600 11px system-ui'; g.textAlign = 'left'; g.fillStyle = '#fff'; const n = a ? g.measureText(a).width + 12 : 0;
      if (b) { const m = g.measureText(b).width; this.fin = a ? [L + n - 6, L + n + m + 6] : [null]; if (a) { g.fillStyle = '#8a5f14'; g.beginPath(); g.roundRect(L + n - 6, y + 2, m + 12, H - 4, 4); g.fill(); g.fillStyle = '#fff'; } g.fillText(b, L + n, y + H / 2 + 4); }
      if (a) g.fillText(a, L, y + H / 2 + 4);
      g.restore();
      this.marks(g, [p.look, ...parts(p.look), p.finish], 0, y + H / 2, x0, x1, H / 2 - 2);
    }

    // bars, beats and finer, only as close together as can be told apart
    const bar0 = barAt(song, beatAt(song, 0) + 1e-3).n, step = this.step, px = (b) => this.x(beatTime(song, b));
    g.textAlign = 'center'; g.font = '10px system-ui';
    const v0 = barAt(song, beatAt(song, Math.max(0, from)) + 1e-3), group = Math.max(1, Math.ceil(26 / (px(v0.start + v0.len) - px(v0.start))));
    let last = null;
    for (let n = v0.n; ; n += 1) {
      const a = barStart(song, n), x = px(a), no = n - bar0;
      if (x > w) break;
      const bar = barAt(song, a), count = 4 / bar.den, turn = no >= 0 && (n === bar0 ? bar.num !== 4 || bar.den !== 4 : barAt(song, a - 0.01).section !== bar.section);
      if (no >= 0 && (group === 1 || no % group === 0 || group < 5)) { g.fillStyle = 'rgba(215,226,240,.5)'; g.fillRect(x - 0.5, RULER - 6, 1, h - RULER + 6); if (thin) g.fillRect(x - 1, this.sy, 2, h - this.sy); }
      if (no >= 0 && (no % group === 0 || turn)) { g.fillStyle = turn ? '#ffb454' : '#8496ad'; if (!last || x - last > 24) { g.fillText(turn ? `${no + 1} · ${bar.num}/${bar.den}` : no + 1, x, 11); last = x + (turn ? 16 : 0); } }
      if (!step) continue;
      for (let k = step; k < bar.len - 1e-6; k += step) {
        const q = px(a + k); if (q < 0 || q > w || a + k < beatAt(song, 0) - 1e-6) continue;
        const on = Math.abs(k / count - Math.round(k / count)) < 1e-6, half = Math.abs(k / count * 2 - Math.round(k / count * 2)) < 1e-6;
        g.fillStyle = on ? 'rgba(215,226,240,.24)' : half ? 'rgba(215,226,240,.13)' : 'rgba(215,226,240,.08)';
        g.fillRect(q - 0.5, on ? RULER - 1 : RULER + 3, 1, h - RULER);
        if (thin && on) { g.fillStyle = 'rgba(215,226,240,.6)'; g.fillRect(q - 1, this.sy + 3, 2, h - this.sy - 6); }
      }
    }

    // the edges: amber are the chosen clip's own, white the rest
    if (!this.slide) for (const { cut, at, t } of this.edges()) {
      const x = this.x(t), k = this.selected, own = k >= 0 && ((at === 'start' && cut === k - 1) || (at === 'end' && cut === k)), held = this.drag && this.drag.at === at && this.drag.cut === cut;
      if (x < -20 || x > w + 20) continue;
      const hot = own || held || (at === 'both' && this.trans === cut), q = own ? (at === 'start' ? x + 1 : x - 13) : x - 5;
      if (!own && k >= 0 && (Math.abs(t - clipStart(p, k)) < 1e-6 || Math.abs(t - p.cuts[k]) < 1e-6)) continue;
      g.fillStyle = hot ? '#ffb454' : '#fff'; g.beginPath(); if (own) g.roundRect(q, this.cy, 12, this.ch, 5); else g.roundRect(q, this.cy + 8, 10, this.ch - 16, 5); g.fill();
      g.fillStyle = '#0b0f18'; g.fillRect(q + (own ? 5 : 4), this.cy + 18, 2, this.ch - 36);
      if (held) { g.fillStyle = '#ffb454'; g.fillRect(x - 0.75, 0, 1.5, h); }
    }
    p.trans.forEach((tr, i) => { if (!tr.lock || i >= p.cuts.length) return; const x = this.x(p.cuts[i]); if (x < -20 || x > w + 20) return; g.fillStyle = '#ffb454'; g.beginPath(); g.roundRect(x - 7, this.cy - 4, 14, 10, 2.5); g.fill(); g.strokeStyle = '#ffb454'; g.lineWidth = 2; g.beginPath(); g.arc(x, this.cy - 4, 4, Math.PI, 0); g.stroke(); });
    if (this.trans >= 0 && this.trans < p.clips.length - 1) {
      const x = this.x(p.cuts[this.trans] - fadeInto(p, this.trans + 1)), y = this.cy + this.ch - 4;
      g.fillStyle = '#ffb454'; g.fillRect(x - 1, this.cy, 2, this.ch); g.beginPath(); g.arc(x, y, 9, 0, 7); g.fill(); g.strokeStyle = '#0b0f18'; g.lineWidth = 2; g.stroke();
    }
    if (!p.clips.length) { g.fillStyle = '#5c6c83'; g.font = '12px system-ui'; g.textAlign = 'left'; g.fillText('No clips yet', this.x(0) + 8, this.cy + 32); }
    if (this.tall && !p.over.length && p.clips.length) { g.fillStyle = '#5c6c83'; g.font = '12px system-ui'; g.textAlign = 'left'; g.fillText('Lanes on top: drag a clip up here, or add a photo, a text, a clip or an effect on top', Math.max(this.left + 8, this.x(0) + 8), this.laneY(0) + this.lh / 2 + 3); }

    g.fillStyle = 'rgba(4,6,11,.6)'; if (this.x(0) > 0) g.fillRect(0, 0, this.x(0), h); if (this.x(end) < w) g.fillRect(this.x(end) + 6, this.sy - 2, w, h);
    // where in the music the edge under the finger is
    if (this.drag && this.drag.moved && (this.drag.at || this.drag.hold !== undefined || this.drag.edge || (this.drag.item && !this.drag.slide && this.drag.down == null))) {
      const it = this.drag.item, t = it ? (this.drag.side > 0 ? it.end : it.start) : this.drag.edge ? p.cuts[this.trans] - fadeInto(p, this.trans + 1) : this.drag.hold !== undefined ? clipStart(p, this.drag.hold) : this.drag.at === 'start' ? clipStart(p, this.drag.cut + 1) : p.cuts[this.drag.cut], at = place(song, t), text = `bar ${at.bar}, beat ${+at.count.toFixed(2)}`;
      g.font = '600 12px system-ui'; const q = g.measureText(text).width + 14, x = Math.max(2, Math.min(w - q - 2, this.x(t) - q / 2));
      g.fillStyle = '#ffb454'; g.beginPath(); g.roundRect(x, 1, q, 18, 6); g.fill(); g.fillStyle = '#0b0f18'; g.textAlign = 'left'; g.fillText(text, x + 7, 14);
    }
    const now = this.tall ? this.x(this.player.time) : w / 2;
    if (this.drop) this.drawDrop(g, w);
    if (this.band) { const q = this.band; g.fillStyle = 'rgba(255,180,84,.12)'; g.strokeStyle = '#ffb454'; g.lineWidth = 1; g.setLineDash([5, 4]); g.fillRect(q.x0, q.y0, q.x1 - q.x0, q.y1 - q.y0); g.strokeRect(q.x0 + 0.5, q.y0 + 0.5, q.x1 - q.x0, q.y1 - q.y0); g.setLineDash([]); }
    if (now >= this.left - 1 && now <= w + 6) { g.fillStyle = '#ff6b35'; g.fillRect(now - 1, 0, 2, h); g.beginPath(); g.moveTo(now - 6, 0); g.lineTo(now + 6, 0); g.lineTo(now, 8); g.fill(); }
    if (this.tall) this.drawSides(g, w, h, end);
  }
  /* The names of the rows, and the bar at the bottom: the whole video small, with the part that is seen. */
  drawSides(g, w, h, end) {
    const L = this.left, p = this.get().project;
    g.fillStyle = '#0d1420'; g.fillRect(0, 0, L, h + BAR); g.fillStyle = '#22324a'; g.fillRect(L - 1, 0, 1, h + BAR);
    g.fillStyle = '#8496ad'; g.font = '11px system-ui'; g.textAlign = 'left';
    if (this.wh) g.fillText('Whole', 9, 24 + this.wh / 2 + 3);
    if (this.lanes < LANES) { g.textAlign = 'center'; g.fillStyle = '#5ef0da'; g.font = '600 16px system-ui'; g.fillText('+', NAMES_W - 11, this.top + this.lh / 2 + 4); g.textAlign = 'left'; g.fillStyle = '#8496ad'; g.font = '11px system-ui'; }
    for (let l = 0; l < this.lanes; l += 1) g.fillText(`Lane ${l + 1}`, 9, this.laneY(l) + this.lh / 2 + 3);
    g.fillText('Clips', 9, this.cy + this.ch / 2 + 4); if (h - this.sy > 14) g.fillText('Song', 9, (this.sy + h) / 2 + 4); g.fillText('Bar', 9, 13);
    const k = (w - L) / this.far, y = h + 2, H = BAR - 4; g.fillStyle = '#141d2d'; g.fillRect(L, h, w - L, BAR);
    g.save(); g.beginPath(); g.rect(L, h, w - L, BAR); g.clip();
    p.clips.forEach((_, i) => { g.fillStyle = i % 2 ? '#2b3d58' : '#34496a'; g.fillRect(L + clipStart(p, i) * k, y + H / 2 - 1, Math.max(1, (p.cuts[i] - clipStart(p, i)) * k - 1), 2); });
    g.fillStyle = this.drag && this.drag.bar ? 'rgba(94,240,218,.6)' : 'rgba(143,161,184,.45)'; g.beginPath(); g.roundRect(L + this.view * k + 1, y, Math.max(16, this.span * k - 2), H, 4); g.fill();
    g.fillStyle = '#ff6b35'; g.fillRect(L + this.player.time * k - 1, h, 2, BAR); g.restore();
  }
  /* The cut with no gap that x is close to, where clip i could push itself in: the number of the clip before it (-1 = the
     very beginning), or null. Its own two edges do not count. */
  joinNear(x, i) {
    const p = this.get().project; let best = null, d = 26;
    for (let k = -1; k < p.clips.length - 1; k += 1) {
      if (k === i || k === i - 1 || gapOf(p, k + 1) > 1e-6) continue;
      const e = Math.abs(this.x(k < 0 ? 0 : p.cuts[k]) - x); if (e < d) { d = e; best = k; }
    }
    return best;
  }
  /* Where an effect dragged from the panel would land. */
  drawDrop(g, w) {
    const p = this.get().project, d = this.drop; let a, b, y, H;
    if (d.what === 'trans') { const x = this.x(p.cuts[d.id]); [a, b, y, H] = [x - 12, x + 12, this.cy, this.ch]; }
    else if (d.what === 'gap') [a, b, y, H] = [this.x(d.start), this.x(d.end), this.cy, this.ch];
    else if (d.what === 'clip') [a, b, y, H] = [this.x(clipStart(p, d.id)), this.x(p.cuts[d.id]), this.cy, this.ch];
    else if (d.what === 'whole') [a, b, y, H] = [this.x(0), this.x(duration(p)), 24, this.wh - 3];
    else if (d.what === 'layer') { const o = p.over.find((q) => q.id === d.id); if (!o) return; [a, b, y, H] = [this.x(o.start), this.x(o.end), this.laneY(o.lane), this.lh - 3]; }
    else [a, b, y, H] = [this.x(d.start), this.x(d.end), this.laneY(d.lane), this.lh - 3];
    g.fillStyle = 'rgba(94,240,218,.28)'; g.strokeStyle = '#5ef0da'; g.lineWidth = 2; g.beginPath(); g.roundRect(a + 1, y + 1, Math.max(8, b - a - 2), H - 2, 6); g.fill(); g.stroke();
    g.font = '600 12px system-ui'; const n = g.measureText(d.says).width + 14, x = Math.max(this.left + 2, Math.min(w - n - 2, a)); g.fillStyle = '#5ef0da'; g.beginPath(); const v = Math.max(21, y); g.roundRect(x, v - 20, n, 18, 6); g.fill(); g.fillStyle = '#03211c'; g.textAlign = 'left'; g.fillText(d.says, x + 7, v - 7);
  }
}
