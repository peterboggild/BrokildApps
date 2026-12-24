/* The clips' own sound beside the song: what is heard when, and the mix for the finished video.
   A clip is silent until its sound is turned on. */
import { travel, speedAt } from './speed.js';
import { clipStart, fadeInto, duration, period, volOf, songVol } from './timeline.js';

const EDGE = 0.01; // seconds: in and out this quickly, or a cut clicks

/* Every clip and layer that is heard; all = also the muted, so they can be turned on while it plays. from, to: seconds in the video; at: the source second at `from`.
   With a speed curve, pass(t) is the footage passed since `from`, and fast(t) the speed.
   In a transition the two sounds pass into each other, like the pictures. */
export function sounds(p, assets, all) {
  const out = [], end = duration(p), T = period(p.song), has = (c) => (all || volOf(c) > 0) && assets[c.asset] && assets[c.asset].sound;
  p.clips.forEach((c, i) => {
    if (!has(c)) return;
    const into = fadeInto(p, i), s = clipStart(p, i);
    out.push({ ...curved(c, T, s, into), item: c, src: assets[c.asset].sound, vol: volOf(c), from: clipStart(p, i) - into, to: p.cuts[i], at: c.in, fadeIn: Math.max(EDGE, into), fadeOut: Math.max(EDGE, fadeInto(p, i + 1)) });
  });
  for (const o of p.over) if (o.kind === 'video' && has(o) && o.start < end) out.push({ ...curved(o, T, o.start, 0), item: o, src: assets[o.asset].sound, vol: volOf(o), from: o.start, to: Math.min(end, o.end), at: o.in, fadeIn: Math.max(EDGE, o.fadeIn * T), fadeOut: Math.max(EDGE, o.fadeOut * T) });
  return out;
}
const curved = (c, T, start, into) => (c.speed ? { pass: (t) => travel(c, T, -into, t - start), fast: (t) => speedAt(c, (t - start) / T) } : {});
/* How open it is at second t of the video, 0..1, without its volume. Equal power, so a crossfade does not dip. */
export function openAt(s, t) {
  if (t < s.from || t >= s.to) return 0;
  const k = Math.min(1, (t - s.from) / s.fadeIn) , j = Math.min(1, (s.to - t) / s.fadeOut);
  return Math.sin(k * Math.PI / 2) * Math.sin(j * Math.PI / 2);
}

/* Left and right of a buffer that may have one, two or six channels. */
export function pair(b) {
  const n = b.numberOfChannels, L = b.getChannelData(0);
  if (n < 2) return [L, L];
  const Rr = b.getChannelData(1);
  if (n < 6) return [L, Rr];
  const C = b.getChannelData(2), a = b.getChannelData(4), z = b.getChannelData(5), mix = (x, y) => x.map((v, i) => (v + 0.7 * C[i] + 0.7 * y[i]) * 0.6);
  return [mix(L, a), mix(Rr, z)];
}

/* One sound, read forwards and brought to the rate of the mix. */
export class Voice {
  constructor(s, rate) { this.s = s; this.rate = rate; this.held = []; this.it = null; this.done = false; }
  async add(out, t0, n) {
    const { s, rate } = this, t1 = t0 + n / rate;
    if (this.done || t1 <= s.from) return;
    if (t0 >= s.to) { await this.close(); return; }
    const sr = s.src.sampleRate, zero = (s.src.first || 0) + s.at;
    // at the song's own rate its samples are taken as they are
    let base = zero * sr, step = sr / rate; if (sr === rate) base = Math.round(base + (t0 - s.from) * sr) - (t0 - s.from) * sr;
    const k0 = Math.max(0, Math.ceil((s.from - t0) * rate - 1e-6)), k1 = Math.min(n, Math.ceil((s.to - t0) * rate - 1e-6)), straight = (k) => base + (t0 - s.from) * sr + k * step;
    if (k1 <= k0) return;
    const bent = s.pass && this.bend(t0, k0, k1, zero * sr, sr), place = bent ? (k) => bent[k - k0] : straight, more = bent ? 40 : 0; // a faster part is evened out over as many samples as it skips
    const i0 = Math.floor(place(k0)) - 1 - more, i1 = Math.ceil(place(k1 - 1)) + 3 + more;
    if (!this.it) this.it = s.src.chunks(Math.max(0, i0 / sr), zero + (s.pass ? s.pass(s.to) : s.to - s.from) + 0.1);
    while (!this.ended && (!this.held.length || this.held[this.held.length - 1].end < i1)) {
      const { value, done } = await this.it.next();
      if (done) { this.ended = true; break; }
      const start = Math.round(value.timestamp * sr); this.held.push({ start, end: start + value.buffer.length, two: pair(value.buffer) });
    }
    this.held = this.held.filter((h) => h.end > i0);
    const w = i1 - i0, two = [new Float32Array(w), new Float32Array(w)];
    for (const h of this.held) { const a = Math.max(i0, h.start), b = Math.min(i1, h.end); if (b > a) for (const c of [0, 1]) two[c].set(h.two[c].subarray(a - h.start, b - h.start), a - i0); }
    for (let k = k0; k < k1; k += 1) {
      const x = place(k) - i0, i = Math.floor(x + 1e-6), f = Math.max(0, x - i), g = s.vol * openAt(s, t0 + k / rate) * (s.fast ? Math.min(1, s.fast(t0 + k / rate) * 6) : 1); // standing still is silent
      if (!g) continue;
      const wide = bent ? Math.min(39, Math.round(bent[k - k0 + 1] - bent[k - k0])) : 1;
      if (wide > 1) { for (const c of [0, 1]) { let v = 0; for (let j = 0; j < wide; j += 1) v += two[c][i - (wide >> 1) + j] || 0; out[c][k] += v / wide * g; } continue; }
      for (const c of [0, 1]) {
        const d = two[c]; let v = d[i];
        if (f > 1e-5) { const a = d[i - 1], q = d[i + 1], z = d[i + 2]; v += 0.5 * f * (q - a + f * (2 * a - 5 * v + 4 * q - z + f * (3 * (v - q) + z - a))); }
        out[c][k] += v * g;
      }
    }
  }
  /* Where in the footage, in samples, each sample of the mix comes from: worked out every 32, with a straight line between. */
  bend(t0, k0, k1, base, sr) {
    const { s, rate } = this, n = k1 - k0 + 1, d = new Float64Array(n), at = (k) => base + s.pass(t0 + (k0 + k) / rate) * sr;
    for (let a = 0, x = at(0); a < n; a += 32) { const y = at(a + 32); for (let k = a; k < Math.min(n, a + 32); k += 1) d[k] = x + (y - x) * (k - a) / 32; x = y; }
    return d;
  }
  async close() { this.done = true; this.held = []; if (this.it) await this.it.return().catch(() => {}); }
}

/* Song and clips together, block by block. song: { chunks, sampleRate, duration } */
export class Mix {
  constructor({ project: p, assets, song, from, to }) {
    const list = sounds(p, assets), vol = songVol(p);
    if (song && vol > 0 && song.duration > p.song.start + from) { const till = Math.min(to, song.duration - p.song.start); list.push({ src: song, vol, from, to: till, at: p.song.start + from, fadeIn: 1e-9, fadeOut: 0.04 }); }
    this.list = list.filter((s) => s.from < to && s.to > from);
    this.loud = this.list.some((s) => s.vol > 1);
    this.rate = song ? song.sampleRate : 48000; this.time = from; this.from = from; this.end = Math.min(to, Math.max(from, ...this.list.map((s) => s.to))); this.at = 0;
  }
  get any() { return this.list.length > 0; }
  start(rate) { if (rate) this.rate = rate; this.voices = this.list.map((s) => new Voice(s, this.rate)); }
  /* The next half second, or null at the end. */
  async next() {
    const n = Math.min(Math.round(this.rate / 2), Math.round((this.end - this.from) * this.rate) - this.at);
    if (n <= 0) return null;
    const t0 = this.from + this.at / this.rate, out = [new Float32Array(n), new Float32Array(n)];
    let heard = 0;
    for (const v of this.voices) { if (v.s.from < t0 + n / this.rate && v.s.to > t0) heard += 1; await v.add(out, t0, n); }
    for (const d of out) for (let k = 0; k < n; k += 1) {
      if ((heard > 1 || this.loud) && Math.abs(d[k]) > 0.8) d[k] = Math.sign(d[k]) * (0.8 + 0.2 * Math.tanh((Math.abs(d[k]) - 0.8) / 0.2)); // together they may be too loud: bend, do not break
      const left = this.end - t0 - k / this.rate; if (left < 0.04) d[k] *= Math.max(0, left / 0.04); // no click at the very end
    }
    this.at += n; this.time = this.from + this.at / this.rate;
    return out;
  }
  async close() { if (this.voices) for (const v of this.voices) await v.close(); }
}
