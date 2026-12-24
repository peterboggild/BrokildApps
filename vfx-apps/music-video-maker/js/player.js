/* The preview: plays the timeline at low resolution, with the song as the clock.
   When the device cannot keep up, pictures are skipped; the music never waits. */
import { layersAt, duration, beatTime, beatAt, nextCount, clipStart, fadeInto, volOf, songVol, sourceTime, overSource, period } from './timeline.js';
import { speedAt } from './speed.js';
import { pictures, fileTime, trim } from './media.js';
import { stillPicture } from './layers.js';
import { sounds, openAt, Voice } from './sound.js';

const AHEAD = 0.8;   // seconds before a clip is needed that its decoder is started
const QUEUE = 3;     // pictures kept ready per clip

class Stream {
  /* times: where a clip with a speed curve is read, picture by picture; otherwise it is read straight on */
  constructor(sink, at, times) { this.times = times; this.queue = []; this.now = null; this.stopped = false; this.wake = null; this.want = at; this.run(sink, at); }
  async run(sink, at) {
    this.it = this.times ? sink.canvasesAtTimestamps(this.times) : sink.canvases(at);
    let last = -1;
    try {
      while (!this.stopped) {
        if (this.queue.length >= QUEUE) { await new Promise((r) => { this.wake = r; }); continue; }
        const { value, done } = await this.it.next();
        if (done) { this.ended = true; break; }
        if (this.times) { if (!value || value.timestamp === last) continue; last = value.timestamp; }
        this.queue.push(value);
      }
    } catch (err) { this.error = err; }
    this.it.return().catch(() => {});
  }
  /* newest picture not later than t */
  at(t) {
    this.want = t;
    let skipped = -1;
    while (this.queue.length && this.queue[0].timestamp <= t + 0.002) { this.now = this.queue.shift(); skipped += 1; }
    if (this.wake) { const w = this.wake; this.wake = null; w(); }
    this.skipped = (this.skipped || 0) + Math.max(0, skipped);
    return this.now;
  }
  stop() { this.stopped = true; if (this.wake) this.wake(); }
}

/* The moments of the footage that are seen from t0 to t1, 30 a second, leaving out what would be the same picture. */
function* moments(t0, t1, at) { let last = -1; for (let t = t0; t < t1; t += 1 / 30) { const s = at(t); if (s > last + 0.008) { last = s; yield s; } } }

export class Player {
  /* get: () => ({ project, assets, song }) */
  constructor(compositor, get) {
    this.comp = compositor; this.get = get; this.time = 0; this.playing = false; this.click = false;
    this.streams = new Map(); this.stills = new Map(); this.serial = 0; this.bypass = false; this.onlag = null;
    compositor.onrestore = () => this.show();
  }

  resize(w, h) {
    const c = this.comp.canvas;
    if (c.width === w && c.height === h) return;
    c.width = w; c.height = h;
    this.stills.clear();
    if (this.playing) { this.dropStreams(); }
    this.show();
  }

  forget(assetId) { this.stills.delete(assetId); this.comp.slots.forEach((s) => { s.key = null; }); }

  paint(f, t) { this.comp.draw(this.get().project, t, f, this.bypass); }

  /* A photo or a text needs no decoder. */
  lay(item) {
    const s = stillPicture(item, this.get().assets);
    if (s) this.comp.upload(2 + item.lane, s.canvas, s.key, { item: item.id, alpha: true, k: s.k });
    return !!s;
  }

  /* Redraw the still picture. Only the latest wish is carried out, so scrubbing stays quick. */
  show() {
    if (this.playing || this.busy) return;
    this.wish = true;
    if (!this.showing) this.showing = this.showLoop().finally(() => { this.showing = null; });
  }

  async showLoop() {
    while (this.wish && !this.playing && !this.busy) {
      this.wish = false;
      const { project: p, assets } = this.get(), t = Math.min(this.time, Math.max(0, duration(p) - 0.001));
      const f = layersAt(p, t), { layers } = f;
      if (!p.clips.length) { this.comp.black(); continue; }
      try {
        for (let s = 0; s < layers.length; s += 1) {
          const a = assets[p.clips[layers[s].clip].asset];
          let sink = this.stills.get(a.id);
          if (!sink) { sink = pictures(a, this.comp.canvas.width, this.comp.canvas.height, 1); this.stills.set(a.id, sink); }
          const got = await sink.getCanvas(fileTime(a, layers[s].src));
          if (this.playing || this.busy) return;
          if (got) this.comp.upload(s, got.canvas, `still ${a.id} ${got.timestamp} ${got.canvas.width}`);
        }
        for (const { item, src } of f.over) {
          if (this.lay(item)) continue;
          const a = assets[item.asset];
          let sink = this.stills.get(a.id);
          if (!sink) { sink = pictures(a, this.comp.canvas.width, this.comp.canvas.height, 1); this.stills.set(a.id, sink); }
          const got = await sink.getCanvas(fileTime(a, src));
          if (this.playing || this.busy) return;
          if (got) this.comp.upload(2 + item.lane, got.canvas, `still ${a.id} ${got.timestamp} ${got.canvas.width}`, { item: item.id });
        }
        this.paint(f, t);
      } catch (err) { console.warn('preview', err); }
    }
  }

  async play() {
    const { project: p, song } = this.get();
    if (this.playing || this.busy || !duration(p)) return;
    if (navigator.audioSession) navigator.audioSession.type = 'playback'; // sound even with the iPhone's silent switch on
    this.ctx = this.ctx || new AudioContext({ latencyHint: 'playback' });
    this.ctx.resume();
    if (this.time >= duration(p) - 0.05) this.time = 0;
    if (this.loop && (this.time < this.loop.from || this.time >= this.loop.to - 0.05)) this.time = this.loop.from;
    this.playing = true;
    if (this.onstate) this.onstate();
    const run = this.serial += 1;
    const alive = () => this.playing && run === this.serial;
    if (this.showing) await this.showing;
    // Have the first pictures ready before the clock starts.
    this.tend(this.time);
    for (let i = 0; i < 40 && alive() && [...this.streams.values()].some((s) => !s.queue.length && !s.ended && !s.error); i += 1) await new Promise((r) => setTimeout(r, 25));
    for (let i = 0; i < 40 && alive() && this.ctx.state !== 'running'; i += 1) await new Promise((r) => setTimeout(r, 25));
    if (!alive()) return;
    this.gain = this.ctx.createGain(); this.gain.connect(this.ctx.destination);
    this.t0 = this.ctx.currentTime + 0.12 - this.time;
    this.since = performance.now(); this.ticks = 0; this.late = 0; this.playedFrom = this.time;
    this.vols = new Map();
    const { assets } = this.get(), end = duration(p);
    if (song) this.feed({ item: 'song', src: song, from: 0, to: end, at: p.song.start }, alive);
    for (const s of sounds(p, assets, true)) if (s.to > this.time) this.feed(s, alive, true);
    this.volumes();
    this.nextBeat = nextCount(p.song, beatAt(p.song, this.time));
    const tick = () => {
      if (!alive()) return;
      this.time = Math.max(this.playedFrom, this.ctx.currentTime - this.t0 - (this.ctx.outputLatency || 0));
      const { project: q } = this.get();
      if (this.loop && this.time >= Math.min(this.loop.to, duration(q)) - 0.005) { this.pause(); this.time = this.loop.from; this.play(); return; }
      if (this.stopAt && this.time >= this.stopAt) { this.stopAt = 0; this.pause(); return; }
      if (this.time >= duration(q)) { this.time = duration(q); this.pause(); return; }
      this.clicks(q);
      this.tend(this.time);
      const f = layersAt(q, this.time), { layers } = f;
      let ready = true;
      layers.forEach((l, s) => {
        const c = q.clips[l.clip], st = this.streams.get(c.id), want = fileTime(this.get().assets[c.asset], l.src);
        const got = st && st.at(want), k = c.speed ? Math.max(1, speedAt(c, (this.time - clipStart(q, l.clip)) / period(q.song))) : 1;
        if (got) {
          this.comp.upload(s, got.canvas, `play ${c.id} ${got.timestamp} ${got.canvas.width}`);
          if (want - got.timestamp > Math.max(0.12, got.duration * 2) * k && !st.ended) ready = false;
        } else ready = false;
        // Hopelessly behind: start again from where the music is.
        if (st && !st.ended && (got ? want - got.timestamp : 0) > k) { st.stop(); this.streams.delete(c.id); }
      });
      for (const { item, src } of f.over) {
        if (this.lay(item)) continue;
        const id = 'over ' + item.id, st = this.streams.get(id), want = fileTime(this.get().assets[item.asset], src), got = st && st.at(want), k = item.speed ? Math.max(1, speedAt(item, (this.time - item.start) / period(q.song))) : 1;
        if (got) this.comp.upload(2 + item.lane, got.canvas, `play ${id} ${got.timestamp} ${got.canvas.width}`, { item: item.id });
        if (!got || (want - got.timestamp > Math.max(0.12, got.duration * 2) * k && !st.ended)) ready = false;
        if (st && !st.ended && got && want - got.timestamp > k) { st.stop(); this.streams.delete(id); }
      }
      this.ticks += 1; if (!ready) this.late += 1;
      this.paint(f, this.time);
      if (this.ticks === 90) { this.fps = Math.round(90000 / (performance.now() - this.since)); this.lateShare = this.late / 90; this.since = performance.now(); if (this.late > 30 && this.onlag) this.onlag(); this.ticks = 0; this.late = 0; }
      if (this.onframe) this.onframe();
      requestAnimationFrame(tick);
    };
    requestAnimationFrame(tick);
  }

  /* Decoders for the clips on screen or about to be, and no others. */
  tend(t) {
    const { project: p, assets } = this.get(), keep = new Set();
    p.clips.forEach((c, i) => {
      const from = clipStart(p, i) - fadeInto(p, i), to = p.cuts[i];
      if (t < from - AHEAD || t >= to) return;
      keep.add(c.id);
      if (!this.streams.has(c.id)) {
        const a = assets[c.asset], at = (u) => fileTime(a, sourceTime(p, i, u));
        this.streams.set(c.id, new Stream(pictures(a, this.comp.canvas.width, this.comp.canvas.height, QUEUE + 3), at(t), c.speed && moments(Math.max(t, from), to, at)));
      }
    });
    for (const o of p.over) {
      if (o.kind !== 'video' || t < o.start - AHEAD || t >= Math.min(o.end, duration(p))) continue;
      const id = 'over ' + o.id, a = assets[o.asset], at = (u) => fileTime(a, overSource(p, o, u));
      keep.add(id);
      if (!this.streams.has(id)) this.streams.set(id, new Stream(pictures(a, this.comp.canvas.width, this.comp.canvas.height, QUEUE + 3), at(t), o.speed && moments(Math.max(t, o.start), o.end, at)));
    }
    for (const [id, s] of this.streams) if (!keep.has(id)) { s.stop(); this.streams.delete(id); }
  }

  /* A clip was split while playing: the picture that is running belongs to the new half once past the cut. */
  handOver(from, to) { const s = this.streams.get(from); if (s) { this.streams.delete(from); this.streams.set(to, s); } }

  dropStreams() { for (const s of this.streams.values()) s.stop(); this.streams.clear(); }

  /* The sliders are heard while it plays. */
  volumes() { if (this.playing && this.vols) for (const [item, g] of this.vols) g.gain.value = item === 'song' ? songVol(this.get().project) : volOf(item); }

  /* One sound, s as in sound.js, handed to the speakers a little ahead of time. */
  async feed(s, alive, shaped) {
    const gain = this.ctx.createGain(), begin = Math.max(s.from, this.time), shift = (s.src.first || 0) + s.at - s.from, a = begin + shift, b = s.to + shift;
    gain.connect(this.gain); this.vols.set(s.item, gain);
    if (s.pass) { await this.feedBent(s, begin, gain, alive); return; }
    try {
      while (alive() && this.t0 + begin - this.ctx.currentTime > 1.5) await new Promise((r) => setTimeout(r, 200));
      if (!alive()) return;
      for await (const chunk of s.src.chunks(Math.max(0, a), b)) {
        if (!alive()) return;
        const part = trim(chunk, a, b);
        if (!part) continue;
        const t = part.timestamp - shift, when = this.t0 + t, sr = part.buffer.sampleRate;
        if (shaped && (t < s.from + s.fadeIn || t + part.duration > s.to - s.fadeOut)) for (let c = 0; c < part.buffer.numberOfChannels; c += 1) { const d = part.buffer.getChannelData(c); for (let i = 0; i < d.length; i += 1) d[i] *= openAt(s, t + i / sr); }
        const src = this.ctx.createBufferSource();
        src.buffer = part.buffer; src.connect(gain);
        const late = this.ctx.currentTime - when;
        if (late < part.duration) src.start(Math.max(when, this.ctx.currentTime), Math.max(0, late));
        while (alive() && when - this.ctx.currentTime > 1.5) await new Promise((r) => setTimeout(r, 200));
      }
    } catch (err) { console.warn('sound', err); }
  }

  /* A sound that follows a speed curve is worked out here, as for the finished video, a quarter of a second at a time. */
  async feedBent(s, begin, gain, alive) {
    const rate = this.ctx.sampleRate, n = Math.round(rate / 4), v = new Voice({ ...s, vol: 1 }, rate);
    try {
      for (let k = 0; begin + k * n / rate < s.to; k += 1) {
        const t = begin + k * n / rate, when = this.t0 + t;
        while (alive() && when - this.ctx.currentTime > 1.2) await new Promise((r) => setTimeout(r, 150));
        if (!alive()) break;
        const two = [new Float32Array(n), new Float32Array(n)];
        await v.add(two, t, n);
        if (!alive()) break;
        const late = this.ctx.currentTime - when; if (late > n / rate) continue;
        const b = new AudioBuffer({ length: n, numberOfChannels: 2, sampleRate: rate }), src = this.ctx.createBufferSource();
        two.forEach((d, c) => b.copyToChannel(d, c)); src.buffer = b; src.connect(gain); src.start(Math.max(when, this.ctx.currentTime), Math.max(0, late));
      }
    } catch (err) { console.warn('sound', err); }
    await v.close();
  }

  clicks(p) {
    while (beatTime(p.song, this.nextBeat.at) < this.time + 0.25) {
      const t = beatTime(p.song, this.nextBeat.at), when = this.t0 + t;
      if (this.click && when > this.ctx.currentTime) {
        const o = this.ctx.createOscillator(), g = this.ctx.createGain();
        o.frequency.value = this.nextBeat.bar ? 1800 : 1200;
        g.gain.setValueAtTime(0.35, when); g.gain.exponentialRampToValueAtTime(0.001, when + 0.05);
        o.connect(g).connect(this.gain); o.start(when); o.stop(when + 0.06);
      }
      this.nextBeat = nextCount(p.song, this.nextBeat.at + 0.01);
    }
  }

  pause() {
    if (!this.playing) return;
    this.playing = false; this.serial += 1;
    if (this.gain) { this.gain.disconnect(); this.gain = null; }
    this.dropStreams();
    this.show();
    if (this.onstate) this.onstate();
  }

  seek(t) {
    const was = this.playing;
    if (was) this.pause();
    this.time = Math.max(0, Math.min(t, duration(this.get().project)));
    this.show();
  }
}
