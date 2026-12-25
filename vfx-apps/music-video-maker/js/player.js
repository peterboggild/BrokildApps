/* The preview: plays the timeline at low resolution, with the song as the clock.
   When the device cannot keep up, pictures are skipped; the music never waits. */
import { placeOf, layersAt, duration, beatTime, beatAt, nextCount, clipStart, fadeInto, volOf, songVol, sourceTime, overSource, period } from './timeline.js';
import { speedAt } from './speed.js';
import { films, shut, fitSize, running, keyBefore, fileTime, trim } from './media.js';
import { stillPicture } from './layers.js';
import { sounds, openAt, Voice } from './sound.js';

/* What a phone can bear. A PC with room to spare is given more (see app.js).
   ahead = seconds before a clip is needed that its decoder is started; queue = pictures kept ready per clip;
   most = clips decoded at once: each takes a phone tens of megabytes. */
export const power = { ahead: 0.8, queue: 3, most: 3 };
/* How close pictures may follow each other: 60 a second, or 30 when the device cannot keep up. */
export const pace = { gap: 0.0155 };

/* The pictures of one clip, decoded while it plays.
   place(u) = the file time seen at time u of the video; bent(u) = the list of those times from u on, for a clip with a speed curve.
   A device that cannot keep up must never lose what it has decoded to a fresh start that is late as well: it shows what it has,
   a little late, and jumps ahead only to a place where decoding can begin at once.
   A decoder that fails or falls silent is left, and pictures are fetched one by one instead, as when scrubbing. */
class Stream {
  constructor(asset, place, u, bent) {
    Object.assign(this, { asset, place, bent, queue: [], now: null, stopped: false, wake: null, u, fails: 0, lead: 0.25 });
    this.want = place(u); this.run(u);
  }
  async run(u, from = this.place(u)) {
    const id = this.round = (this.round || 0) + 1, began = performance.now(), alive = () => !this.stopped && id === this.round;
    this.reached = from; this.began = began; this.heard = this.heard || began;
    let drawn = -1, last = -1;
    const skip = (t) => {
      if (!alive()) return true;
      this.reached = t; this.heard = performance.now();
      // more than about 60 a second is not seen, and one that is late is worth showing only if there has been none for a while
      if (!this.bent && t < last + pace.gap) return true;
      if (this.bent && t === last) return true;
      if (t < this.want - 0.15 && performance.now() - drawn < 90) return true;
      last = t; drawn = performance.now(); return false;
    };
    this.letGo(); const hold = this.hold = {}, it = running(this.asset, this.bent ? this.bent(u) : from, skip, hold);
    try {
      while (alive()) {
        if (this.queue.length >= power.queue) { await new Promise((r) => { this.wake = r; }); continue; }
        const { value, done } = await it.next();
        if (!alive()) { shut(value); break; }
        if (done) { this.ended = true; break; }
        if (!this.first) { this.first = true; this.lead = Math.min(1.5, Math.max(this.lead, (performance.now() - began) / 1000 * 1.2)); }
        this.queue.push(value);
      }
    } catch (err) {
      if (alive()) { console.info('playing', err); this.fails += 1; this.fault = err; if (this.fails > 2) this.single(); else setTimeout(() => { if (alive()) { this.clear(); this.run(this.u + 0.1); } }, 150 * this.fails); }
    }
    it.return().catch(() => {});
  }
  /* One picture at a time, always the one wanted now. */
  async single() {
    const id = this.round += 1, alive = () => !this.stopped && id === this.round;
    this.letGo(); this.singly = true; this.clear(); if (this.wake) { this.wake(); this.wake = null; }
    const sink = this.sink = films(this.asset);
    while (alive()) {
      try {
        const t = this.want, got = await sink.get(t);
        if (alive() && got && (!this.now || got.timestamp !== this.now.timestamp)) { shut(this.now); this.now = got; this.shown = (this.shown || 0) + 1; } else shut(got);
        this.misses = 0; await new Promise((r) => setTimeout(r, 15));
      } catch (err) { this.fault = err; this.misses = (this.misses || 0) + 1; if (this.misses > 5) { if (alive()) this.error = err; return; } await new Promise((r) => setTimeout(r, 300)); }
    }
  }
  /* newest picture not later than file time t, at time u of the video */
  at(t, u) {
    this.want = t; this.u = u;
    const now = performance.now(); if (now - (this.asked || 0) > 500) this.heard = now; // just begun, or the page was hidden
    if (this.asked && now - this.asked < 500) this.seconds = (this.seconds || 0) + (now - this.asked) / 1000;
    this.asked = now;
    while (this.queue.length && this.queue[0].timestamp <= t + 0.002) { shut(this.now); this.now = this.queue.shift(); this.shown = (this.shown || 0) + 1; }
    if (this.wake) { const w = this.wake; this.wake = null; w(); }
    if (this.singly) return this.now;
    if (!this.ended && !this.queue.length && t > (this.now ? this.now.timestamp : -1) + 0.5 && now - this.heard > 2500) { this.fault = this.fault || new Error('no pictures while playing'); this.single(); return this.now; }
    if (!this.ended && !this.error && !this.jumping && t - this.reached > 0.4 && performance.now() - this.began > 700) this.jump();
    return this.now;
  }
  async jump() {
    this.jumping = true;
    try {
      const u = this.u + this.lead, key = await keyBefore(this.asset, this.place(u));
      // not to a place already passed: decoding straight on is quicker then
      if (this.singly) return;
      if (key !== null && key > this.reached + 0.2 && !this.stopped) { this.clear(); this.first = false; this.lead = Math.max(0.15, this.lead * 0.8); if (this.wake) { this.wake(); this.wake = null; } this.run(u, key); }
      else this.began = performance.now(); // look again in a while
    } catch (err) { console.info('playing', err); } finally { this.jumping = false; }
  }
  letGo() { const h = this.hold; if (h) { h.quit = true; if (h.it) h.it.return().catch(() => {}); } if (this.sink) this.sink.drop(); }
  stop() { this.stopped = true; this.letGo(); if (this.wake) this.wake(); this.clear(); shut(this.now); this.now = null; }
  clear() { this.queue.forEach(shut); this.queue = []; }
}

/* The moments of the footage that are seen from t0 to t1, 30 a second, leaving out what would be the same picture. */
function* moments(t0, t1, at) { let last = -1; for (let t = t0; t < t1; t += 1 / 30) { const s = at(t); if (s > last + 0.008) { last = s; yield s; } } }

export class Player {
  /* get: () => ({ project, assets, song }) */
  constructor(compositor, get) {
    this.comp = compositor; this.get = get; this.time = 0; this.playing = false; this.click = false;
    this.streams = new Map(); this.stills = new Map(); this.faults = new Map(); this.played = new Map(); this.serial = 0; this.bypass = false; this.onlag = null;
    compositor.onrestore = () => this.show();
  }

  resize(w, h) {
    const c = this.comp.canvas;
    if (c.width === w && c.height === h) return;
    c.width = w; c.height = h;
    this.stills.clear();
    // what is playing goes on in the new size: starting the decoders again would hold the picture still
    this.show();
  }

  forget(assetId) { this.stills.delete(assetId); this.comp.slots.forEach((s) => { s.key = null; }); }

  /* A picture into its place on the graphics chip, no larger than the preview needs. */
  send(slot, a, got, key, scale, o) {
    if (!got.sample) { this.comp.upload(slot, got.canvas, `${key} ${got.timestamp}`, o); return; }
    const size = fitSize(a, this.comp.canvas.width, this.comp.canvas.height, scale);
    this.comp.film(slot, got.sample, a, size, `${key} ${got.timestamp} ${size[0]}`, o);
  }

  paint(f, t) { this.comp.effort = this.playing ? 'play' : 'still'; this.comp.draw(this.get().project, t, f, this.bypass); }

  /* A photo or a text needs no decoder, and an effect no picture of its own. */
  lay(item) {
    if (item.kind === 'fx' || item.fractal) return true;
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
      const f = layersAt(p, t), { layers } = f, seen = layers.map((l) => p.clips[l.clip]), edited = () => { if (layers.some((l, i) => p.clips[l.clip] !== seen[i])) this.wish = true; return this.wish; };
      if (!p.clips.length) { this.comp.black(); continue; }
      try {
        for (let s = 0; s < layers.length; s += 1) {
          const a = assets[p.clips[layers[s].clip].asset];
          let sink = this.stills.get(a.id);
          if (!sink) { sink = films(a); this.stills.set(a.id, sink); }
          const got = await sink.get(fileTime(a, layers[s].src));
          if (this.playing || this.busy) { shut(got); return; }
          if (edited()) { shut(got); break; } // edited meanwhile: what was asked for may not be there any more
          if (got) { this.send(s, a, got, `still ${a.id}`, placeOf(p.clips[layers[s].clip]).scale); shut(got); }
        }
        if (this.wish) continue;
        for (const { item, src } of f.over) {
          if (this.lay(item)) continue;
          const a = assets[item.asset];
          let sink = this.stills.get(a.id);
          if (!sink) { sink = films(a); this.stills.set(a.id, sink); }
          const got = await sink.get(fileTime(a, src));
          if (this.playing || this.busy) { shut(got); return; }
          if (edited()) { shut(got); break; }
          if (got) { this.send(2 + item.lane, a, got, `still ${a.id}`, item.scale, { item: item.id }); shut(got); }
        }
        if (edited()) continue;
        this.paint(f, t);
      } catch (err) { console.warn('preview', err); if (this.onfault) for (const id of new Set([...layers.map((l) => (p.clips[l.clip] || {}).asset), ...f.over.map((x) => x.item.asset)])) if (assets[id]) this.onfault(assets[id], err); }
    }
  }

  async play() {
    const { project: p, song } = this.get();
    if (this.playing || this.busy || !duration(p)) return;
    if (navigator.audioSession) navigator.audioSession.type = 'playback'; // sound even with the iPhone's silent switch on
    this.ctx = this.ctx || new AudioContext({ latencyHint: 'playback' });
    this.ctx.resume();
    if (this.time >= duration(p) - 0.05) this.time = 0;
    if (this.loop && this.loop.from >= duration(p) - 0.1) this.loop = null; // left over from before an edit: it would begin again for ever
    if (this.stopAt && this.stopAt <= this.time) this.stopAt = 0;
    if (this.loop && (this.time < this.loop.from || this.time >= this.loop.to - 0.05)) this.time = this.loop.from;
    this.playing = true;
    if (this.onstate) this.onstate();
    const run = this.serial += 1;
    const alive = () => this.playing && run === this.serial;
    // A still picture that is on its way may finish first, but playing never depends on it.
    for (const s of this.stills.values()) s.drop();
    if (this.showing) await Promise.race([this.showing.catch(() => {}), new Promise((r) => setTimeout(r, 600))]);
    if (!alive()) return;
    // Have the first pictures ready before the clock starts.
    this.tend(this.time);
    for (let i = 0; i < 40 && alive() && [...this.streams.values()].some((s) => !s.queue.length && !s.ended && !s.error); i += 1) await new Promise((r) => setTimeout(r, 25));
    for (let i = 0; i < 40 && alive() && this.ctx.state !== 'running'; i += 1) await new Promise((r) => setTimeout(r, 25));
    if (!alive()) return;
    if (this.ctx.state !== 'running') { this.silent(); return; }
    this.gain = this.ctx.createGain(); this.gain.connect(this.ctx.destination);
    this.t0 = this.ctx.currentTime + 0.12 - this.time;
    this.since = performance.now(); this.ticks = 0; this.late = 0; this.playedFrom = this.time; this.pace = null;
    this.vols = new Map();
    const { assets } = this.get(), end = duration(p);
    if (song) this.feed({ item: 'song', src: song, from: 0, to: end, at: p.song.start }, alive);
    for (const s of sounds(p, assets, true)) if (s.to > this.time) this.feed(s, alive, true);
    this.volumes();
    this.nextBeat = nextCount(p.song, beatAt(p.song, this.time));
    this.smooth = 0;
    let heard = -1, moved = performance.now(), drawn = 0;
    const tick = () => {
      if (!alive()) return;
      // The sound is the clock. If the phone has stopped it (a call, another app), say so instead of standing still.
      const now = performance.now(); if (now - drawn < 10.5) { requestAnimationFrame(tick); return; } // a 120 or 144 Hz screen needs no picture for every turn
      drawn = now; if (this.ctx.currentTime !== heard) { heard = this.ctx.currentTime; moved = now; } else if (now - moved > 1500) { this.silent(); return; }
      try { step(); } catch (err) { console.warn('playing', err); if (!alive()) return; }
      if (alive()) requestAnimationFrame(tick);
    };
    const step = () => {
      this.time = Math.max(this.playedFrom, this.even(this.ctx.currentTime - this.t0 - (this.ctx.outputLatency || 0)));
      const { project: q } = this.get();
      if (this.loop && this.loop.from >= duration(q) - 0.1) this.loop = null;
      if (this.loop && this.time >= Math.min(this.loop.to, duration(q)) - 0.005) { this.pause(); this.time = this.loop.from; this.play(); return; }
      if (this.stopAt && this.time >= this.stopAt) { this.stopAt = 0; this.pause(); return; }
      if (this.time >= duration(q)) { this.time = duration(q); this.pause(); return; }
      const began = performance.now();
      this.clicks(q);
      this.tend(this.time);
      const f = layersAt(q, this.time), { layers } = f;
      let ready = true;
      layers.forEach((l, s) => {
        const c = q.clips[l.clip], st = this.streams.get(c.id), want = fileTime(this.get().assets[c.asset], l.src);
        const got = st && st.at(want, this.time), k = c.speed ? Math.max(1, speedAt(c, (this.time - clipStart(q, l.clip)) / period(q.song))) : 1;
        if (got) {
          this.send(s, st.asset, got, `play ${c.id}`, placeOf(c).scale);
          if (want - got.timestamp > Math.max(0.12, got.duration * 2) * k && !st.ended) ready = false;
        } else ready = false;
      });
      for (const { item, src } of f.over) {
        if (this.lay(item)) continue;
        const id = 'over ' + item.id, st = this.streams.get(id), want = fileTime(this.get().assets[item.asset], src), got = st && st.at(want, this.time), k = item.speed ? Math.max(1, speedAt(item, (this.time - item.start) / period(q.song))) : 1;
        if (got) this.send(2 + item.lane, st.asset, got, `play ${id}`, item.scale, { item: item.id });
        if (!got || (want - got.timestamp > Math.max(0.12, got.duration * 2) * k && !st.ended)) ready = false;
      }
      for (const [id, st] of this.streams) if (st.fault && !this.faults.has(id)) { this.faults.set(id, `${st.asset.codec} ${st.asset.w}x${st.asset.h}: ${st.fault.message}`); console.info('playing', id, st.fault); if (this.onfault) this.onfault(st.asset, st.fault); }
      this.ticks += 1; if (!ready) this.late += 1;
      this.paint(f, this.time); this.spent = (this.spent || 0) + performance.now() - began;
      if (this.ticks === 90) { this.fps = Math.round(90000 / (performance.now() - this.since)); this.lateShare = this.late / 90; this.work = this.spent / 90; this.spent = 0; this.smooth = !this.late && this.fps >= 55 && this.work < 5 ? this.smooth + 1 : 0; this.since = performance.now(); if ((this.late > 30 || this.fps < 40) && this.onlag) this.onlag(this.late > 30); this.ticks = 0; this.late = 0; }
      if (this.onframe) this.onframe();
    };
    requestAnimationFrame(tick);
  }

  /* The clock of the sound may move in uneven steps, on a phone above all. In between, time runs on evenly and is drawn gently towards it. */
  even(heard) {
    const now = performance.now() / 1000, was = this.pace;
    if (was && now > was.now && now - was.now < 0.25) { const t = was.t + now - was.now, off = heard - t; if (off < -0.12 && off > -2) { this.pace = { now, t: was.t }; return was.t; } if (Math.abs(off) < 0.12) { this.pace = { now, t: t + off * 0.06 }; return this.pace.t; } }
    this.pace = { now, t: heard }; return heard;
  }

  /* The sound does not run: begin with a fresh one next time Play is pressed. */
  silent() { const c = this.ctx; this.pause(); this.ctx = null; c.close().catch(() => {}); if (this.onsilent) this.onsilent(); }

  /* Decoders for the clips on screen or about to be, and no others. */
  tend(t) {
    const { project: p, assets } = this.get(), keep = new Set();
    p.clips.forEach((c, i) => {
      const from = clipStart(p, i) - fadeInto(p, i), to = p.cuts[i];
      if (t < from - power.ahead || t >= to) return;
      keep.add(c.id);
      if (!this.streams.has(c.id)) {
        if (t < from && this.streams.size >= power.most) return; // not needed yet: there will be room
        const a = assets[c.asset], at = (u) => fileTime(a, sourceTime(p, i, u));
        this.streams.set(c.id, new Stream(a, at, t, c.speed && ((u) => moments(Math.max(u, from), to, at))));
      }
    });
    for (const o of p.over) {
      if (o.kind !== 'video' || t < o.start - power.ahead || t >= Math.min(o.end, duration(p))) continue;
      const id = 'over ' + o.id, a = assets[o.asset], at = (u) => fileTime(a, overSource(p, o, u));
      keep.add(id);
      if (!this.streams.has(id) && (t >= o.start || this.streams.size < power.most)) this.streams.set(id, new Stream(a, at, t, o.speed && ((u) => moments(Math.max(u, o.start), o.end, at))));
    }
    for (const [id, s] of this.streams) if (!keep.has(id)) { this.retire(s); this.streams.delete(id); }
  }

  /* A clip was split while playing: the picture that is running belongs to the new half once past the cut. */
  handOver(from, to) { const s = this.streams.get(from); if (s) { this.streams.delete(from); this.streams.set(to, s); } }

  /* What each clip did when last played, for the report. */
  retire(s) { s.stop(); if (s.seconds > 0.5) this.played.set(s.asset.id, `${s.shown || 0} pictures in ${s.seconds.toFixed(1)} s${s.singly ? ', one by one' : ''}`); }
  dropStreams() { for (const s of this.streams.values()) this.retire(s); this.streams.clear(); }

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
