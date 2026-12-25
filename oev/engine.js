// Øv's player. The groups stay MP3 in workers and are decoded a second at a time, just ahead (a six-minute song of six groups
// would take 800 MB unpacked). Every stretch is placed on the sound card's own clock to the sample, so the groups never drift, a
// loop has no gap, and the clicks lie on the beats.
import { barMap } from './bars.js';
const AHEAD = 2.2, FIRST = 0.12, LID = 0.006;       // seconds kept ready; before the first sound

export class Engine {
  constructor(onState) { this.tell = onState; this.gen = 0; this.pos = 0; this.playing = false; this.loop = null; this.log = []; this.live = new Set(); this.level = {}; this.click = { on: false, level: 0.7, count: 1, every: false }; this.wait = new Map(); this.next = 0; }
  async start() {
    if (this.workers) return;
    const [src, wasm] = await Promise.all([fetch('./worker.js').then(r => r.text()), fetch('./mp3.wasm').then(r => r.arrayBuffer())]);
    const url = URL.createObjectURL(new Blob([src], { type: 'text/javascript' })), n = Math.max(1, Math.min(3, (navigator.hardwareConcurrency || 4) - 1));
    this.workers = Array.from({ length: n }, () => { const w = new Worker(url); w.onmessage = e => { const j = this.wait.get(e.data.id); if (!j) return; this.wait.delete(e.data.id); e.data.err ? j.no(new Error(e.data.err)) : j.ok(e.data.d); }; w.onerror = e => { for (const j of this.wait.values()) j.no(new Error(e.message || 'The decoder stopped')); this.wait.clear(); }; w.postMessage({ t: 'wasm', bytes: wasm }); return w; });
    // (a page in the background gets few timers; a worker's keep going)
    const tick = new Worker(URL.createObjectURL(new Blob(['setInterval(() => postMessage(0), 100)'], { type: 'text/javascript' }))); tick.onmessage = () => this.pump();
  }
  /** `pieces`: each group's MP3, handed over */
  async load(song, pieces) {
    this.stop(); await this.start(); this.song = song; this.map = barMap(song); this.pos = 0; this.loop = null; this.level = {};
    pieces.forEach((b, k) => this.workers[k % this.workers.length].postMessage({ t: 'stem', k, u: new Uint8Array(b), ch: song.groups[k].ch, delay: song.delay }, [b]));
    // the sound card at the song's own rate, so that nothing is converted at the seams
    if (!this.ctx || Math.abs(this.ctx.sampleRate - song.rate) > 0.5) { const old = this.ctx; const C = window.AudioContext || window.webkitAudioContext; try { this.ctx = new C({ sampleRate: song.rate, latencyHint: 'playback' }); } catch { this.ctx = new C({ latencyHint: 'playback' }); } old?.close().catch(() => {}); this.clicks = null; }
    this.out?.disconnect(); this.after?.disconnect(); this.lid?.disconnect(); const c = this.ctx;
    // all groups on is the finished mix, its peaks at -1 dB (Spor sees to that) and nothing here touches it; turned up they could
    // go over: held here, let go slowly so that it does not growl, and kept under full scale (the first moment of a hit slips by)
    this.out = c.createGain(); this.out.gain.value = 0.937;      // (what the compressor adds of its own accord)
     this.lid = c.createDynamicsCompressor(); Object.entries({ threshold: -1, knee: 0, ratio: 20, attack: 0.002, release: 0.25 }).forEach(([k, v]) => { this.lid[k].value = v; });
    const under = c.createGain(); under.gain.value = 0.95; this.lid.connect(under); under.connect(c.destination); this.out.connect(this.lid);
    this.gains = song.groups.map(() => { const g = c.createGain(); g.connect(this.out); return g; });
    // (the browser's compressor looks 6 ms ahead, so the song comes 6 ms late through it: the clicks wait as long)
    this.after = c.createDelay(0.1); this.after.delayTime.value = LID; this.after.connect(c.destination); this.metro = c.createGain(); this.metro.connect(this.after); this.counter = c.createGain(); this.counter.connect(this.after); this.setClick({});
  }
  setLevels(list) { this.level = list; if (this.gains) this.gains.forEach((g, k) => g.gain.setTargetAtTime(list[k] ?? 1, this.ctx.currentTime, 0.012)); }
  setClick(c) { Object.assign(this.click, c); if (this.metro) { this.metro.gain.setTargetAtTime(this.click.on ? this.click.level : 0, this.ctx.currentTime, 0.008); this.counter.gain.value = Math.max(0.25, this.click.level); } }
  sounds() {
    if (this.clicks) return this.clicks; const c = this.ctx, make = (f, a) => { const n = Math.round(c.sampleRate * 0.06), b = c.createBuffer(1, n, c.sampleRate), d = b.getChannelData(0); for (let i = 0; i < n; i++) d[i] = a * Math.sin(2 * Math.PI * f * i / c.sampleRate) * Math.exp(-i / (0.012 * c.sampleRate)) * Math.min(1, i / 12); return b; };
    return this.clicks = { one: make(1600, 0.8), beat: make(1000, 0.5) };
  }
  tick(t, one, to) { const s = this.ctx.createBufferSource(); s.buffer = one ? this.sounds().one : this.sounds().beat; s.connect(to); this.keep(s); s.start(Math.max(t, this.ctx.currentTime)); }
  keep(s) { this.live.add(s); s.onended = () => { this.live.delete(s); s.disconnect(); }; }
  block(k, from, n) { return new Promise((ok, no) => { const id = this.next++; this.wait.set(id, { ok, no }); this.workers[k % this.workers.length].postMessage({ id, k, from, n, len: n }); }); }

  async play(from = this.pos, count = true) {
    if (!this.song) return; const c = this.ctx; if (navigator.audioSession) try { navigator.audioSession.type = 'playback'; } catch { /* older */ }
    this.halt(); const L = this.loop; if (from >= this.song.frames - 64) from = 0;
    if (L && (from < L.a || from >= L.b)) from = L.a;
    const gen = ++this.gen; this.playing = true; this.q = from; this.at = null; this.first = count; this.pos = from; this.tell();
    if (c.state !== 'running') await Promise.race([c.resume(), new Promise(r => setTimeout(r, 1500))]).catch(() => {});
    if (gen === this.gen) this.pump();
  }
  /** clicks before the song comes in: as many beats as the bars hold there. From the middle of a beat the song comes in there,
   *  in time: the clicks lead into the next beat, wherever in the bar it is */
  countIn(bars) {
    if (!bars) return; const { spb } = this.map, rate = this.song.rate, r = this.map.sig(this.q), step = 4 / r.den * spb, n = Math.round(bars * r.num), tol = rate * 0.004;
    const next = this.map.beats(Math.max(0, this.q - tol), this.q + step + tol)[0], d = next ? Math.max(0, next.f - this.q) : 0;
    const index = Math.round((this.map.bar(this.q + d) - Math.floor(this.map.bar(this.q + d) + 1e-4)) * r.num), of = k => (((index - n + k) % r.num) + r.num) % r.num, len = (n * step - d) / rate;
    this.log.push({ t: this.at, pos: this.q, len, step: step / rate, of }); for (let k = 0; k < n; k++) this.tick(this.at + k * step / rate, of(k) === 0, this.counter);
    this.at = this.on(len);
  }
  async pump() {
    if (!this.playing || this.busy || !this.song || this.ctx.state === 'closed') return; const gen = this.gen, c = this.ctx, song = this.song; this.busy = true;
    try {
      while (this.playing && gen === this.gen && (this.at === null || this.at < c.currentTime + AHEAD)) {
        const L = this.loop, end = L && this.q < L.b ? L.b : song.frames, n = Math.min(Math.round(song.rate * (this.at === null ? 0.35 : 0.8)), end - this.q), q = this.q;
        if (n <= 0) { if (L) { this.wrap(L); continue; } if (c.currentTime > this.at) this.ended(); break; }
        const parts = await Promise.all(song.groups.map((g, k) => this.block(k, q, n)));
        if (gen !== this.gen || !this.playing) break;
        if (this.at === null) { this.at = Math.ceil((c.currentTime + FIRST) * c.sampleRate) / c.sampleRate; this.countIn(this.first ? this.click.count : 0); this.first = false; this.fadeIn = true; }
        else if (this.at < c.currentTime + 0.005) { this.late = (this.late ?? 0) + 1; this.at = Math.ceil((c.currentTime + 0.05) * c.sampleRate) / c.sampleRate; }       // (a phone that was busy: a gap, then on, all groups together)
        const seam = L && q + n === L.b, ramp = Math.round(song.rate * 0.003), soft = 24;       // (in: half a millisecond, or the hit on the one would lose its edge)
        parts.forEach((d, k) => {
          if (d.every(x => !x.some(v => v))) return;                       // silence costs nothing
          for (const x of d) { if (this.fadeIn && q > 0) for (let i = 0; i < Math.min(soft, n); i++) x[i] *= i / soft; if (seam) for (let i = 0; i < Math.min(ramp, n); i++) x[n - 1 - i] *= i / ramp; }
          const b = c.createBuffer(d.length, n, song.rate); d.forEach((x, i) => b.copyToChannel(x, i));
          const s = c.createBufferSource(); s.buffer = b; s.connect(this.gains[k]); this.keep(s); s.start(this.at);
        });
        this.fadeIn = false;
        for (const x of this.map.beats(q, q + n)) this.tick(this.at + (x.f - q) / song.rate, x.one, this.metro);
        this.log.push({ t: this.at, pos: q, len: n / song.rate }); if (this.log.length > 60) this.log.splice(0, 20);
        this.at = this.on(n / song.rate); this.q += n;
        if (L && this.q >= L.b) this.wrap(L);
      }
    } catch (e) { if (gen === this.gen) { this.halt(); this.playing = false; this.tell(e); } }
    finally { this.busy = false; if (gen !== this.gen && this.playing) this.pump(); }
  }
  /** the clock `secs` on, always a whole sample of the sound card: between two samples a stretch would be interpolated, and heard at the seam */
  on(secs) { return Math.round((this.at + secs) * this.ctx.sampleRate) / this.ctx.sampleRate; }
  wrap(L) { this.q = L.a; this.fadeIn = true; if (this.click.every) this.countIn(this.click.count); }
  ended() { this.halt(); this.playing = false; this.pos = 0; this.tell(null, true); }
  halt() { this.gen++; for (const s of this.live) { s.onended = null; try { s.stop(); } catch { /* not begun */ } s.disconnect(); } this.live.clear(); this.log = []; this.at = null; }
  /** Where it is heard now: {pos, count: the click of the count-in, or 0} */
  now() {
    if (!this.playing || !this.log.length) return { pos: this.pos, count: 0 };
    const t = this.ctx.currentTime - (this.ctx.outputLatency || 0) - LID; let x = this.log[0]; for (const y of this.log) if (y.t <= t) x = y;
    if (x.of) return { pos: x.pos, count: x.of(Math.max(0, Math.floor((t - x.t) / x.step + 1e-3))) + 1 };
    return { pos: Math.min(this.song.frames, Math.round(x.pos + Math.max(0, Math.min(x.len, t - x.t)) * this.song.rate)), count: 0 };
  }
  pause() { if (!this.playing) return; this.pos = this.now().pos; this.halt(); this.playing = false; this.tell(); }
  stop() { this.halt(); this.playing = false; }
  seek(f) { f = Math.max(0, Math.min(this.song.frames - 1, Math.round(f))); if (this.playing) this.play(f, false); else { this.pos = f; this.tell(); } }
  setLoop(l) { this.loop = l && l.b - l.a > 256 ? { a: Math.round(l.a), b: Math.round(l.b) } : null; if (this.playing) { const p = this.now().pos; this.seek(this.loop && (p < this.loop.a || p >= this.loop.b) ? this.loop.a : p); } }
}
