/* Song analysis: loudness, hits, tempo and where the beats and bars are.
   Adapted from fractal-video/js/audio.js, but fed in pieces so a long song is never held in memory.
   The tempo is assumed steady through the song. */

export const RATE = 100; // analysis frames per second

function biquad(type, f0, fs) {
  const w = 2 * Math.PI * f0 / fs, c = Math.cos(w), al = Math.sin(w) / (2 * Math.SQRT1_2), a0 = 1 + al;
  const k = type === 'lp' ? (1 - c) / 2 : (1 + c) / 2;
  return { b0: k / a0, b1: (type === 'lp' ? 2 * k : -2 * k) / a0, b2: k / a0, a1: -2 * c / a0, a2: (1 - al) / a0, x1: 0, x2: 0, y1: 0, y2: 0 };
}

const percentile = (arr, q) => {
  const c = Array.from(arr).filter((v) => v > 1e-6).sort((a, b) => a - b);
  return c.length ? c[Math.min(c.length - 1, Math.floor(q * c.length))] : 1;
};

const run = (q, x) => { const y = q.b0 * x + q.b1 * q.x1 + q.b2 * q.x2 - q.a1 * q.y1 - q.a2 * q.y2; q.x2 = q.x1; q.x1 = x; q.y2 = q.y1; q.y1 = y; return y; };
/* One part of the sound from 0, as in the song's quiet moments, to 1, as when it is loudest. */
const spread = (v) => { const top = percentile(v, 0.98), low = Math.min(percentile(v, 0.15), top * 0.5); return Float32Array.from(v, (x) => Math.min(1, Math.max(0, (x - low) / (top - low)))); };

/* What a picture can follow: the loudness of a part of the song over time, made to move well. Quick jumps up and falls in a tenth of a second; slow
   swells and sinks. Worked out once for the whole song, so that the same moment always gives the same. */
export function followed(env, slow) {
  const up = 1 - Math.exp(-1 / (RATE * (slow ? 0.3 : 0.012))), down = 1 - Math.exp(-1 / (RATE * (slow ? 0.9 : 0.12))), out = new Float32Array(env.length);
  let s = 0; for (let i = 0; i < env.length; i += 1) { const v = env[i] ** 1.4; s += (v - s) * (v > s ? up : down); out[i] = s; }
  return out;
}

export class Analyser {
  constructor(duration, sampleRate) {
    this.sr = sampleRate;
    this.n = Math.max(1, Math.ceil(duration * RATE) + 1);
    this.sum = new Float64Array(this.n);
    this.low = new Float64Array(this.n);
    this.count = new Uint32Array(this.n);
    this.lp = biquad('lp', 150, sampleRate);
    this.mid = new Float64Array(this.n); this.high = new Float64Array(this.n);
    this.m1 = biquad('hp', 300, sampleRate); this.m2 = biquad('lp', 3000, sampleRate); this.hp = biquad('hp', Math.min(5000, sampleRate * 0.4), sampleRate);
  }

  /* channels: Float32Array[]; t0: the song time of the first sample */
  push(channels, t0) {
    const { sum, low, mid, high, count, lp, m1, m2, hp, sr, n } = this;
    const L = channels[0], R = channels[1] || L;
    for (let i = 0; i < L.length; i += 1) {
      const x = (L[i] + R[i]) * 0.5;
      const y = lp.b0 * x + lp.b1 * lp.x1 + lp.b2 * lp.x2 - lp.a1 * lp.y1 - lp.a2 * lp.y2;
      lp.x2 = lp.x1; lp.x1 = x; lp.y2 = lp.y1; lp.y1 = y;
      const f = Math.floor((t0 + i / sr) * RATE);
      if (f < 0 || f >= n) continue;
      const m = run(m2, run(m1, x)), h = run(hp, x);
      sum[f] += x * x; low[f] += y * y; mid[f] += m * m; high[f] += h * h; count[f] += 1;
    }
  }

  finish() {
    const rms = new Float32Array(this.n), low = new Float32Array(this.n);
    for (let i = 0; i < this.n; i += 1) {
      const c = this.count[i] || 1;
      rms[i] = Math.sqrt(this.sum[i] / c); low[i] = Math.sqrt(this.low[i] / c);
    }
    const flux = rise(rms), lowFlux = rise(low);
    const ref = percentile(rms, 0.98);
    const env = rms.map((v) => Math.min(1, v / ref));
    const hits = pickHits(flux);
    const tempo = findTempo(flux);
    const bands = { bass: spread(low), mid: spread(this.mid.map((v, i) => Math.sqrt(v / (this.count[i] || 1)))), high: spread(this.high.map((v, i) => Math.sqrt(v / (this.count[i] || 1)))) };
    return { env, bands, hits, tempo: tempo && { ...tempo, barShift: findBar(lowFlux, tempo) } };
  }
}

/* How suddenly the sound gets louder. */
function rise(rms) {
  const n = rms.length, e = rms.map((v) => Math.log(1e-3 + v)), out = new Float32Array(n), floor = Math.log(1e-3);
  const at = (i) => (i >= 0 ? e[i] : floor);
  for (let i = 0; i < n; i += 1) out[i] = Math.max(0, e[i] - (at(i - 1) + at(i - 2) + at(i - 3)) / 3);
  return out;
}

function pickHits(flux) {
  const n = flux.length, W = 30, times = [], power = [];
  const cum = new Float64Array(n + 1);
  for (let i = 0; i < n; i += 1) cum[i + 1] = cum[i] + flux[i];
  let last = -99;
  const at = (i) => (i >= 0 && i < n ? flux[i] : 0);
  for (let i = 0; i < n; i += 1) {
    const a = Math.max(0, i - W), b = Math.min(n, i + W + 1), v = flux[i];
    if (v > (cum[b] - cum[a]) / (b - a) * 1.6 + 0.08 && v >= at(i - 1) && v >= at(i + 1) && v >= at(i - 2) && v >= at(i + 2) && i - last >= 8) {
      times.push(i / RATE); power.push(v); last = i;
    }
  }
  const cut = power.length ? percentile(power, 0.9) * 0.3 : 0;
  return times.filter((_, i) => power[i] >= cut);
}

/* Read between two frames, so a tempo a hair off is told from the right one. */
const sample = (a, x) => { const i = Math.floor(x), f = x - i; return i < 0 || i + 1 >= a.length ? 0 : a[i] * (1 - f) + a[i + 1] * f; };

function comb(flux, bpm, step) {
  const T = 60 * RATE / bpm;
  let best = -1, phase = 0;
  for (let ph = 0; ph < T; ph += step) {
    let s = 0, c = 0;
    for (let x = ph; x < flux.length - 1; x += T) { s += sample(flux, x); c += 1; }
    s /= c || 1;
    if (s > best) { best = s; phase = ph; }
  }
  return { score: best, phase };
}

export function findTempo(raw) {
  if (raw.length < RATE * 4) return null;
  // Blurred a little: played music is not on the frame, and a comb with sharp teeth would miss it.
  const flux = raw.map((v, i) => (raw[i - 2] || 0) * 0.1 + (raw[i - 1] || 0) * 0.2 + v * 0.4 + (raw[i + 1] || 0) * 0.2 + (raw[i + 2] || 0) * 0.1);
  if (!flux.some((v) => v > 0.02)) return null;
  // 1. roughly, from how well the song matches itself one beat later
  let best = null;
  for (let bpm = 65; bpm <= 190; bpm += 0.25) {
    const lag = 60 * RATE / bpm;
    let s = 0;
    for (let i = 0; i + lag + 1 < flux.length; i += 1) s += flux[i] * sample(flux, i + lag);
    s = s / (flux.length - lag) * Math.exp(-0.5 * (Math.log2(bpm / 120) / 0.6) ** 2);
    if (!best || s > best.s) best = { s, bpm };
  }
  // 2. exactly, by laying a grid over the whole song: 0.05 BPM wrong is 0.1 s after four minutes.
  // In narrowing steps, each fine enough that the grid cannot slip past the right answer.
  const minutes = flux.length / RATE / 60;
  let bpm = best.bpm;
  for (const [span, sec] of [[2.5, 20], [0.35, 60], [0.1, 1e9]]) {
    const part = flux.subarray(0, Math.min(flux.length, sec * RATE));
    const step = Math.max(0.005, 0.02 / Math.max(0.33, part.length / RATE / 60));
    let top = null;
    for (let b = bpm - span; b <= bpm + span; b += step) {
      const c = comb(part, b, 1);
      if (!top || c.score > top.score) top = { ...c, b };
    }
    bpm = top.b;
  }
  let fin = comb(flux, bpm, 0.5);
  // Most recorded music sits on a whole tempo; take it when the song agrees just as well.
  const whole = Math.round(bpm);
  if (Math.abs(whole - bpm) < 0.12 / Math.max(0.5, minutes)) {
    const w = comb(flux, whole, 0.5);
    if (w.score > fin.score * 0.97) { fin = w; bpm = whole; }
  }
  // A clear beat stands well above the average; a drone does not.
  const mean = flux.reduce((a, b) => a + b, 0) / flux.length;
  return { bpm: Math.round(bpm * 1000) / 1000, offset: fin.phase / RATE, clear: fin.score / (mean || 1) };
}

/* Which beat of four is the first of the bar: the one with the most bass arriving on it. A guess. */
function findBar(lowFlux, tempo) {
  const T = 60 * RATE / tempo.bpm, s = [0, 0, 0, 0];
  for (let k = 0, x = tempo.offset * RATE; x < lowFlux.length; k += 1, x += T) {
    let m = 0;
    for (let d = -3; d <= 3; d += 1) m = Math.max(m, lowFlux[Math.round(x) + d] || 0);
    s[k % 4] += m;
  }
  return s.indexOf(Math.max(...s));
}

/* Tempo from taps on the beat (times in seconds). */
export function tapTempo(taps) {
  if (taps.length < 4) return null;
  // Straight line through the taps: steadier than averaging the gaps.
  const n = taps.length, mx = (n - 1) / 2, my = taps.reduce((a, b) => a + b, 0) / n;
  let a = 0, b = 0;
  taps.forEach((y, x) => { a += (x - mx) * (y - my); b += (x - mx) ** 2; });
  const T = a / b;
  return T > 0.2 && T < 2 ? { bpm: Math.round(600 / T) / 10, at: my - mx * T } : null;
}
