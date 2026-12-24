/* Checks of the parts that need no browser: node scripts/check.js */
import assert from 'node:assert/strict';
import * as T from '../js/timeline.js';
import { Analyser, tapTempo } from '../js/beat.js';

let n = 0;
const test = (name, fn) => { fn(); n += 1; console.log('ok  ' + name); };
const near = (a, b, e, m) => assert.ok(Math.abs(a - b) <= e, `${m || ''} ${a} is not ${b} ± ${e}`);

function song(bpm, first, seconds, { swingHat = true, bassOn = 0, jitter = 0 } = {}) {
  const sr = 22050, x = new Float32Array(sr * seconds), T0 = 60 / bpm;
  let seed = 1; const rnd = () => (seed = (seed * 16807) % 2147483647) / 2147483647 - 0.5;
  const add = (t, len, f) => { const s = Math.round(t * sr); for (let i = 0; i < len * sr && s + i < x.length; i += 1) if (s + i >= 0) x[s + i] += f(i / sr); };
  for (let k = 0; first + k * T0 < seconds; k += 1) {
    const t = first + k * T0 + rnd() * jitter;
    if (k % 2 === 0) add(t, 0.2, (u) => 0.5 * Math.sin(2 * Math.PI * 55 * u) * Math.exp(-u * 18));
    else add(t, 0.12, (u) => 0.5 * rnd() * Math.exp(-u * 30));
    if (swingHat) add(t + T0 / 2, 0.04, (u) => 0.15 * rnd() * Math.exp(-u * 90));
    if (k % 4 === bassOn) add(t, T0 * 2, (u) => 0.35 * Math.sin(2 * Math.PI * 82 * u) * Math.exp(-u * 2));
  }
  for (let i = 0; i < x.length; i += 1) x[i] += rnd() * 0.01;
  const a = new Analyser(seconds, sr);
  for (let i = 0; i < x.length; i += 4800) a.push([x.subarray(i, i + 4800)], i / sr);
  return a.finish();
}
const phaseErr = (r, first) => { const T0 = 60 / r.tempo.bpm; let d = (r.tempo.offset - first) % T0; if (d > T0 / 2) d -= T0; if (d < -T0 / 2) d += T0; return d; };

for (const [bpm, first, secs] of [[120, 0.35, 40], [93, 0.8, 60], [128, 0, 200], [140, 1.2, 60], [101.7, 0.5, 240], [174, 0.2, 60]]) {
  test(`tempo ${bpm} BPM over ${secs} s`, () => {
    const r = song(bpm, first, secs);
    const f = Math.abs(r.tempo.bpm / bpm - 0.5) < 0.02 ? 2 : 1; // half tempo is a fair reading of fast music
    near(r.tempo.bpm * f, bpm, 6 / secs, 'bpm');
    if (f === 1) {
      near(phaseErr(r, first), 0, 0.025, 'first beat');
      const k = Math.round((secs - first) * bpm / 60) - 1;
      const T0 = 60 / r.tempo.bpm, end = first + k * 60 / bpm;
      const e = (end - r.tempo.offset) / T0; near(e, Math.round(e), 0.08, 'still on the beat at the end');
    }
  });
}
test('tempo with a loosely played beat', () => near(song(110, 0.4, 90, { jitter: 0.02 }).tempo.bpm, 110, 0.1));
test('finds the first beat of the bar', () => {
  const r = song(120, 0.35, 40, { bassOn: 2 });
  const p = Math.round((r.tempo.offset - 0.35) / 0.5); // beats between the grid's beat 0 and the song's
  assert.equal((((r.tempo.barShift + p) % 4) + 4) % 4, 2);
});
test('silence has no tempo', () => { const a = new Analyser(10, 8000); a.push([new Float32Array(80000)], 0); assert.equal(a.finish().tempo, null); });
test('tapping', () => { const r = tapTempo([1, 1.51, 1.99, 2.5, 3.0]); near(r.bpm, 120, 1); assert.equal(tapTempo([1, 2]), null); });

const assets = { a: { duration: 10 }, b: { duration: 10 }, s: { duration: 1.3 } };
const close = (a, b) => { assert.equal(a.length, b.length); a.forEach((v, i) => near(v, b[i], 1e-9)); };
const make = (ids) => { const p = T.newProject(); p.song = { bpm: 120, offset: 0.2, barShift: 0, start: 0.2, hits: [0.3, 1.1, 2.9] }; p.clips = ids.map((x, i) => ({ id: i, asset: x, in: 0, len: assets[x].duration })); T.arrange(p, 8); return p; };

test('cuts are laid on the bars', () => { const p = make(['a', 'b']); close(p.cuts, [4, 8]); });
test('a short clip gets the whole beats it has', () => { const p = make(['s', 'a']); close(p.cuts, [1, 5]); });
test('no clip ever runs past its material', () => {
  for (const ids of [['a', 'b'], ['s', 's', 'a'], ['a', 's', 'b', 's']]) for (const fade of [0, 0.5, 1, 4]) for (const beats of [1, 4, 8, 32]) {
    const p = make(ids); p.fade = fade; T.arrange(p, beats);
    for (let t = 0; t < T.duration(p) - 1e-6; t += 0.013) for (const l of T.layersAt(p, t).layers) assert.ok(l.src >= 0 && l.src <= assets[p.clips[l.clip].asset].duration + 0.02, `${ids} fade ${fade} beats ${beats}: ${l.src} at ${t}`);
  }
});
test('settling keeps every clip inside its material', () => {
  let seed = 7; const r = () => (seed = (seed * 16807) % 2147483647) / 2147483647;
  for (let q = 0; q < 3000; q += 1) {
    const p = make(['a', 's', 'b', 's', 'a'].slice(0, 1 + Math.floor(r() * 5)));
    p.song.bpm = 60 + r() * 130; p.song.offset = r(); p.fade = [0, 0.5, 1, 2, 4][Math.floor(r() * 5)]; p.snap = ['half', 'beat', 'bar', 'hit', 'off'][Math.floor(r() * 5)];
    p.clips.forEach((c) => { c.in = r() * (c.len - 0.5); }); p.cuts = p.cuts.map((c) => c * r() * 2);
    T.settle(p);
    if (q % 2) for (let z = 0; z < 5; z += 1) T.moveCut(p, Math.floor(r() * p.clips.length), r() * 20);
    let last = 0; for (const c of p.cuts) { assert.ok(c > last, 'cuts in order'); last = c; }
    for (let t = 0; t < T.duration(p); t += 0.031) for (const l of T.layersAt(p, t).layers) assert.ok(l.src <= p.clips[l.clip].len + 0.12, `${q}: ${l.src} of ${p.clips[l.clip].len}`);
  }
});
test('the transition is finished exactly on the beat', () => {
  const p = make(['a', 'b']);
  assert.equal(T.layersAt(p, 3.49).layers.length, 1);
  assert.equal(T.layersAt(p, 3.75).layers.length, 2); near(T.layersAt(p, 3.75).mix, 0.5, 1e-9);
  near(T.layersAt(p, 3.9999).mix, 1, 1e-6);
  const after = T.layersAt(p, 4); assert.equal(after.layers.length, 1); assert.equal(after.layers[0].clip, 1);
  near(after.layers[0].src, 0.5, 1e-9); // the picture runs on through the cut without a jump
  near(T.layersAt(p, 3.9999).layers[1].src, 0.4999, 1e-6);
});
test('a hard cut', () => { const p = make(['a', 'b']); p.fade = 0; assert.equal(T.layersAt(p, 3.999).layers[0].clip, 0); assert.equal(T.layersAt(p, 4).layers[0].clip, 1); near(T.layersAt(p, 4).layers[0].src, 0, 1e-9); });
test('snapping', () => {
  const p = make(['a', 'b']);
  near(T.snapTime(p.song, 2.2, 'beat'), 2, 1e-9); near(T.snapTime(p.song, 2.2, 'half'), 2.25, 1e-9);
  near(T.snapTime(p.song, 2.9, 'bar'), 2, 1e-9); near(T.snapTime(p.song, 2.2, 'hit'), 2.7, 1e-9); assert.equal(T.snapTime(p.song, 2.2, 'off'), 2.2);
});
test('moving a cut keeps to the grid and inside the material', () => {
  const p = make(['a', 'b']);
  assert.ok(T.moveCut(p, 0, 5.1)); near(p.cuts[0], 5, 1e-9); near(p.cuts[1], 8, 1e-9);
  assert.ok(!T.moveCut(p, 0, 50)); assert.ok(!T.moveCut(p, 0, -3));
  assert.ok(T.moveCut(p, 1, 12.1)); near(p.cuts[1], 12, 1e-9);
  assert.ok(!T.moveCut(p, 1, 30));
});
test('the pulse peaks on the beat', () => { const p = make(['a', 'b']); p.fx.pulse = 'beat'; near(T.pulseAt(p, 1), 1, 1e-3); assert.ok(T.pulseAt(p, 1.4) < 0.1); p.fx.pulse = 'bar'; assert.ok(T.pulseAt(p, 1) < 0.01); near(T.pulseAt(p, 2), 1, 1e-3); });
test('output sizes', () => { assert.deepEqual(T.outputSize('9:16', 1080), { w: 1080, h: 1920 }); assert.deepEqual(T.outputSize('16:9', 720), { w: 1280, h: 720 }); assert.deepEqual(T.outputSize('4:5', 1080), { w: 1080, h: 1350 }); });
console.log(`\n${n} checks passed`);
