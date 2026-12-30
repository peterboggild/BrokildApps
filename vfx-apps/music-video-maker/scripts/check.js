import { sounds, openAt, Mix } from '../js/sound.js';
/* Checks of the parts that need no browser: node scripts/check.js */
import fs from 'node:fs';
import { cleanProject, topId, usedBy } from '../js/project.js';
import assert from 'node:assert/strict';
import * as T from '../js/timeline.js';
import * as V from '../js/speed.js';
import * as E from '../js/effects.js';
import * as F from '../js/fractal.js';
import { Analyser, tapTempo } from '../js/beat.js';
import * as B from '../js/beat.js';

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
const fades = (p, f) => { p.trans = p.trans.map(() => (f ? { type: 'whip', beats: f } : { type: 'cut', beats: 1 })); };
const make = (ids) => { const p = T.newProject(); p.song = { bpm: 120, offset: 0.2, barShift: 0, meters: [{ bar: 0, num: 4, den: 4 }], start: 0.2, hits: [0.3, 1.1, 2.9] }; p.trans = ids.slice(1).map(() => T.newTransition()); p.clips = ids.map((x, i) => ({ id: i, asset: x, in: 0, len: assets[x].duration })); T.arrange(p, 8); return p; };

test('cuts are laid on the bars', () => { const p = make(['a', 'b']); close(p.cuts, [4, 8]); });
test('a short clip gets the whole beats it has', () => { const p = make(['s', 'a']); close(p.cuts, [1, 5]); });
test('no clip ever runs past its material', () => {
  for (const ids of [['a', 'b'], ['s', 's', 'a'], ['a', 's', 'b', 's']]) for (const fade of [0, 0.5, 1, 4]) for (const beats of [1, 4, 8, 32]) {
    const p = make(ids); fades(p, fade); T.arrange(p, beats);
    for (let t = 0; t < T.duration(p) - 1e-6; t += 0.013) for (const l of T.layersAt(p, t).layers) assert.ok(l.src >= 0 && l.src <= assets[p.clips[l.clip].asset].duration + 0.02, `${ids} fade ${fade} beats ${beats}: ${l.src} at ${t}`);
  }
});
test('settling keeps every clip inside its material', () => {
  let seed = 7; const r = () => (seed = (seed * 16807) % 2147483647) / 2147483647;
  for (let q = 0; q < 3000; q += 1) {
    const p = make(['a', 's', 'b', 's', 'a'].slice(0, 1 + Math.floor(r() * 5)));
    p.song.bpm = 60 + r() * 130; p.song.offset = r(); p.trans = p.trans.map(() => ({ type: ['cut', 'burn'][Math.floor(r() * 2)], beats: [0.25, 0.5, 1, 3, 8][Math.floor(r() * 5)] })); p.snap = ['auto', 'beat', 'bar', 'hit', 'off'][Math.floor(r() * 5)]; p.ripple = ['off', 'bars', 'free'][q % 3]; p.trans.forEach((x) => { x.lock = r() < 0.2; });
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
  assert.equal(T.layersAt(p, 3.75).layers.length, 2); near(T.layersAt(p, 3.75).x, 0.5, 1e-9);
  near(T.layersAt(p, 3.9999).x, 1, 1e-3);
  const after = T.layersAt(p, 4); assert.equal(after.layers.length, 1); assert.equal(after.layers[0].clip, 1);
  near(after.layers[0].src, 0.5, 1e-9); // the picture runs on through the cut without a jump
  near(T.layersAt(p, 3.9999).layers[1].src, 0.4999, 1e-6);
});
test('a hard cut', () => { const p = make(['a', 'b']); fades(p, 0); assert.equal(T.layersAt(p, 3.999).layers[0].clip, 0); assert.equal(T.layersAt(p, 4).layers[0].clip, 1); near(T.layersAt(p, 4).layers[0].src, 0, 1e-9); });
test('snapping', () => {
  const p = make(['a', 'b']);
  near(T.snapTime(p.song, 2.2, 'beat'), 2, 1e-9); near(T.snapTime(p.song, 2.2, 'auto', 0.5), 2.25, 1e-9); near(T.snapTime(p.song, 2.2, 'auto', 1 / 8), 2.1875, 1e-9); near(T.snapTime(p.song, 2.2, 'beat', 1, -1), 2, 1e-9); near(T.snapTime(p.song, 2.2, 'beat', 1, 1), 2.5, 1e-9);
  near(T.snapTime(p.song, 2.9, 'bar'), 2, 1e-9); near(T.snapTime(p.song, 2.2, 'hit'), 2.7, 1e-9); assert.equal(T.snapTime(p.song, 2.2, 'off'), 2.2);
});
test('moving a cut keeps to the grid and inside the material', () => {
  const p = make(['a', 'b']);
  assert.ok(T.moveCut(p, 0, 5.1)); near(p.cuts[0], 5, 1e-9); near(p.cuts[1], 8, 1e-9);
  // too far: it goes as far as the footage or the neighbour lets it, and says why
  const o = {}; assert.ok(T.moveCut(p, 0, 50, o)); near(p.cuts[0], 7.5, 1e-9); near(p.cuts[1], 8, 1e-9); assert.match(o.why, /Clip 1/);
  assert.ok(T.moveCut(p, 0, -3)); near(p.cuts[0], 0.5, 1e-9);
  assert.ok(T.moveCut(p, 1, 30)); near(p.cuts[1], 10, 1e-9); // 10 s of footage from 0.05 s before the cut
});
test('the pulse peaks on the beat', () => { const g = make(['a', 'b']).song; near(T.pulseAt(g, 1, 'beat'), 1, 1e-3); assert.ok(T.pulseAt(g, 1.4, 'beat') < 0.1); assert.ok(T.pulseAt(g, 1, 'bar') < 0.01); near(T.pulseAt(g, 2, 'bar'), 1, 1e-3); assert.equal(T.pulseAt(g, 2, 'off'), 0); });
test('a new tempo keeps every cut on its beat', () => { const p = make(['a', 'b']); T.keepBeats(p, () => { p.song.bpm = 150; }); close(p.cuts, [3.2, 6.4]); });
test('each transition has its own length, dragged in half beats', () => {
  const p = make(['a', 'b', 'a']); p.trans[0] = { type: 'whip', beats: 2 }; p.trans[1] = { type: 'cut', beats: 1 };
  near(T.fadeInto(p, 1), 1, 1e-9); assert.equal(T.fadeInto(p, 2), 0);
  assert.ok(T.dragFade(p, 0, 3.24, 0.5)); near(p.trans[0].beats, 1.5, 1e-9); p.snap = 'off'; T.dragFade(p, 0, 3.337); near(p.trans[0].beats, 1.326, 1e-9);
  T.dragFade(p, 0, 3.99); assert.equal(p.trans[0].type, 'cut'); T.dragFade(p, 1, 7); assert.equal(p.trans[1].type, 'crossfade'); near(p.trans[1].beats, 2, 1e-9);
});
test('a split changes nothing that is seen', () => {
  const p = make(['a', 'b']); p.trans[0] = { type: 'crossfade', beats: 1 };
  const seen = (t) => T.layersAt(p, t).layers.map((l) => [p.clips[l.clip].asset, l.src]);
  const was = []; for (let t = 0.01; t < 7.4; t += 0.07) was.push(seen(t));
  assert.equal(T.split(p, 6.1, 99), 2); assert.equal(T.split(p, 2.02, 98), 1); assert.equal(T.split(p, 2, 97), false); assert.equal(T.split(p, 90, 97), false);
  assert.equal(p.clips.length, 4); assert.equal(p.trans.length, 3); close(p.cuts, [2, 4, 6, 8]);
  let n = 0; for (let t = 0.01; t < 7.4; t += 0.07) { const now = seen(t); was[n].forEach((w, k) => { assert.equal(now[k][0], w[0]); near(now[k][1], w[1], 1e-6, 'at ' + t); }); n += 1; }
});
test('sliding footage keeps the clip in its place', () => {
  const p = make(['a', 'b']); T.slip(p, 1, 3); near(p.clips[1].in, 3, 1e-9); T.slip(p, 1, 99); near(T.sourceTime(p, 1, 8), 10, 1e-6); T.slip(p, 1, -4); assert.equal(p.clips[1].in, 0); close(p.cuts, [4, 8]);
});
test('ripple: free, in whole bars, and up to a lock', () => {
  let p = make(['a', 'b', 'a']); p.ripple = 'free'; assert.ok(T.moveCut(p, 0, 3.1)); close(p.cuts, [3, 7, 11]);
  p = make(['a', 'b', 'a']); p.ripple = 'bars'; assert.ok(!T.moveCut(p, 0, 3.1)); assert.ok(T.moveCut(p, 0, 2.4)); close(p.cuts, [2, 6, 10]);
  p = make(['a', 'b', 'a']); p.cuts = [3, 6, 9]; p.trans[1].lock = true; p.ripple = 'free'; assert.ok(T.moveCut(p, 0, 4)); close(p.cuts, [4, 6, 9]); assert.ok(!T.moveCut(p, 1, 7));
  p = make(['a', 'b', 'a', 'b']); p.cuts = [3, 6, 9, 12]; p.trans[2].lock = true; p.ripple = 'free'; assert.ok(T.moveCut(p, 0, 4)); close(p.cuts, [4, 7, 9, 12]);
});
test('removing a clip: leave a gap, or close up', () => {
  const three = () => { const p = make(['a', 'b', 'a']); p.cuts = [3, 5, 8]; return p; }, at = (p) => p.clips.map((_, i) => [T.clipStart(p, i), p.cuts[i]]);
  let p = three(); const src = T.sourceTime(p, 2, 6); T.removeClip(p, 1); assert.deepEqual(at(p), [[0, 3], [5, 8]]); near(T.sourceTime(p, 1, 6), src, 1e-9); assert.equal(p.trans.length, 1); assert.deepEqual(T.layersAt(p, 4).layers, []);
  p = three(); p.ripple = 'free'; T.removeClip(p, 1); close(p.cuts, [3, 6]); p = three(); p.ripple = 'free'; T.removeClip(p, 0); close(p.cuts, [2, 5]);
  p = three(); T.removeClip(p, 2); close(p.cuts, [3, 5]); T.removeClip(p, 0); T.removeClip(p, 0); assert.deepEqual([p.clips.length, p.cuts.length, p.trans.length], [0, 0, 0]);
});
test('each clip has its own beginning and end', () => {
  let seed = 5; const r = () => (seed = (seed * 16807) % 2147483647) / 2147483647;
  const p = make(['a', 'b', 'a']); p.cuts = [3, 6, 9]; p.clips.forEach((c) => { c.in = 1; }); const start = structuredClone(p), base = T.edgeState(p), first = structuredClone(p.clips[0]), seen = T.sourceTime(p, 1, 5), at = () => p.clips.map((_, i) => [T.clipStart(p, i), p.cuts[i]].map((v) => +v.toFixed(9)));
  assert.ok(T.moveCut(p, 0, 4, { edge: 'start', base })); assert.deepEqual(at(), [[0, 3], [4, 6], [6, 9]]); assert.deepEqual(p.clips[0], first); near(T.sourceTime(p, 1, 5), seen, 1e-9); // the owner's case: the first is left alone
  assert.ok(T.moveCut(p, 1, 5, { edge: 'end' })); assert.deepEqual(at(), [[0, 3], [4, 5], [6, 9]]); let o = { edge: 'end' }; assert.ok(T.moveCut(p, 1, 8, o)); assert.deepEqual(at(), [[0, 3], [4, 6], [6, 9]]); assert.match(o.why, /Clip 3 is in the way/);
  o = { edge: 'start', base }; assert.ok(T.moveCut(p, 0, 1, o)); assert.deepEqual(p, start); assert.match(o.why, /Clip 1 is in the way/);
  assert.ok(T.moveCut(p, -1, 1, { edge: 'start' })); assert.deepEqual(at()[0], [1, 3]); assert.ok(T.moveCut(p, -1, 0, { edge: 'start' })); assert.deepEqual(p, start);
  // move a whole clip: between its neighbours, and the last one freely
  const oo = {}; assert.ok(!T.moveClip(p, 1, 4, oo)); assert.match(oo.why, /No room/); const b2 = T.edgeState(p); assert.ok(T.moveClip(p, 2, 8, { base: b2 })); assert.deepEqual(at()[2], [8, 11]); assert.ok(T.moveClip(p, 1, 9, {})); assert.deepEqual(at()[1], [5, 8]); assert.equal(T.closeGap(p, 1), true); assert.deepEqual(at(), [[0, 3], [3, 6], [6, 9]]);
  { // it is the beginning of a clip that lies on the grid (120 BPM, a line every 0.5 s)
    const m = make(['a', 'b', 'a']); m.cuts = [3, 5.33, 12]; m.clips.forEach((c) => { c.in = 1; }); T.setGap(m, 1, 0.13); T.setGap(m, 2, 3); const b = T.edgeState(m), go = (t) => { T.moveClip(m, 1, t, { base: b, step: 1 }); return [T.clipStart(m, 1), m.cuts[1]]; };
    close(go(3.35), [3.5, 5.7]); close(go(3.2), [3, 5.2]); close(go(4.6), [4.5, 6.7]); close(go(3.14), [3.13, 5.33]); // though its end is off the grid
    close(go(6.05), [6, 8.2]); close(go(7), [6.13, 8.33]); // pushed all the way it touches the next clip
    T.moveClip(m, 1, 3, { base: b, step: 1 }); T.moveCut(m, 1, 5.4, { edge: 'end', step: 1 }); close([T.clipStart(m, 1), m.cuts[1]], [3, 5.5]); // the end lies on it when the end is dragged
  }
  for (let q = 0; q < 3000; q += 1) { // whatever is done, clips stay in order and inside their footage
    const i = Math.floor(r() * 4) - 1, e = ['start', 'end', 'both'][q % 3]; p.ripple = ['off', 'off', 'free', 'bars'][Math.floor(r() * 4)]; if (r() < 0.2) T.moveClip(p, Math.max(0, i), r() * 12); else if (i >= 0 || e === 'start') T.moveCut(p, Math.min(i, e === 'end' ? 2 : 1), r() * 14, { edge: e === 'both' && T.gapOf(p, Math.min(i, 1) + 1) ? 'end' : e, step: 0.5 });
    p.clips.forEach((c, k) => { const s = T.clipStart(p, k); assert.ok(T.gapOf(p, k) >= 0 && p.cuts[k] - s >= T.MIN_CLIP - 1e-6 && c.in >= 0 && T.sourceTime(p, k, p.cuts[k]) <= c.len + 1e-6, `step ${q} clip ${k} ${JSON.stringify(p.clips)} ${p.cuts}`); });
  }
});
test('a new clip keeps its own length and ends on a beat', () => { const p = make(['a']); T.append(p, { id: 9, asset: 's', in: 0, len: 1.3 }); near(p.cuts[1], 4.5, 1e-9); T.append(p, { id: 8, asset: 'b', in: 0, len: 10 }); near(p.cuts[2], 14, 1e-9); });
test('time signatures, changing along the way', () => {
  const g = make(['a']).song; g.barShift = 1; T.setMeter(g, 2, 7, 8); T.setMeter(g, 4, 4, 4); // two bars of 4/4, two of 7/8, then 4/4
  assert.deepEqual([0, 1, 2, 3, 4, 5].map((n) => T.barStart(g, n)), [1, 5, 9, 12.5, 16, 20]); assert.equal(T.barStart(g, -1), -3);
  for (let n = -2; n < 9; n += 1) { const b = T.barAt(g, T.barStart(g, n)); assert.equal(b.n, n); assert.equal(T.barAt(g, T.barStart(g, n) - 0.01).n, n - 1); }
  assert.equal(T.barAt(g, 13).num, 7);
  near(T.beatAt(g, T.snapTime(g, T.beatTime(g, 12.3), 'bar')), 12.5, 1e-9); near(T.beatAt(g, T.snapTime(g, T.beatTime(g, 12.1), 'beat')), 12, 1e-9); near(T.beatAt(g, T.snapTime(g, T.beatTime(g, 12.4), 'auto', 1)), 12.5, 1e-9);
  near(T.pulseAt(g, T.beatTime(g, 12.5), 'bar'), 1, 1e-3); near(T.pulseAt(g, T.beatTime(g, 9.5), 'beat'), 1, 1e-3);
  T.setMeter(g, 2, 4, 4); assert.equal(g.meters.length, 1);
});
test('zooming in gives a finer grid', () => { const g = make(['a']).song; assert.deepEqual([4, 30, 60, 120, 400].map((z) => T.gridStep(g, z)), [0, 1, 0.5, 0.25, 0.125]); near(T.gridStep(g, 100, true), 1 / 3, 1e-9); });
test('a border after a split: whichever clip owns it, nothing is lost and dragging back restores it', () => {
  const p = make(['a', 'b']); p.trans[0].type = 'cut'; p.cuts = [6, 10]; p.clips[0].in = 1; assert.equal(T.split(p, 3, 77, 0.5), 1); const seen = (t) => { const l = T.layersAt(p, t).layers[0]; return p.clips[l.clip].asset + l.src.toFixed(6); };
  const was = [0.5, 1.9, 2.9, 3.1, 4, 5.5].map(seen), start = structuredClone(p), base = T.edgeState(p);
  assert.ok(T.moveCut(p, 0, 4.5, { base })); close(p.cuts, [4.5, 6, 10]); assert.deepEqual([0.5, 1.9, 2.9, 3.1, 4, 5.5].map(seen), was); // roll across a split changes nothing seen
  assert.ok(T.moveCut(p, 0, 1, { base })); assert.deepEqual([0.5, 1.9, 2.9, 3.1, 4, 5.5].map(seen), was); assert.ok(T.moveCut(p, 0, 3, { base })); assert.deepEqual(p, start);
  // ripple, the end of the first: the second keeps every picture and moves along
  const o = { base, ripple: 'free' }; assert.ok(T.moveCut(p, 0, 2, o)); close(p.cuts, [2, 5, 9]); assert.equal(p.clips[1].in, start.clips[1].in); assert.ok(T.moveCut(p, 0, 3, o)); assert.deepEqual(p, start);
  // ripple, the beginning of the second: the first is untouched, the second loses its first second
  const q = { base, ripple: 'free', edge: 'start' }; assert.ok(T.moveCut(p, 0, 4, q)); close(p.cuts, [3, 5, 9]); near(p.clips[1].in, start.clips[1].in + 1, 1e-9); assert.ok(T.moveCut(p, 0, 2, q)); close(p.cuts, [3, 7, 11]); assert.ok(T.moveCut(p, 0, 3, q)); assert.deepEqual(p, start);
});
test('layers: laid, moved, trimmed, split, never on top of each other in a lane', () => {
  const p = make(['a', 'b', 'a']); p.cuts = [3, 6, 9]; const V = (id) => T.newOver({ id, kind: 'video', asset: 'x', in: 1, len: 8 });
  const a = V(50), b = V(51); assert.ok(T.addOver(p, a, 2, 4)); assert.ok(T.addOver(p, b, 3, 4)); assert.deepEqual([a.lane, b.lane, b.end], [0, 1, 7]);
  assert.ok(!T.moveOver(p, b, 3, 0)); assert.ok(T.moveOver(p, b, 6.1, 0)); assert.deepEqual([b.start, b.end, b.lane], [6, 10, 0]);
  assert.ok(!T.trimOver(p, a, 1, 9)); near(a.end, 6, 1e-9); assert.ok(T.trimOver(p, a, -1, 0)); near(a.start, 1, 1e-9); near(a.in, 0, 1e-9);
  assert.ok(T.splitOver(p, a, 3, 52)); const c = p.over.find((o) => o.id === 52); assert.deepEqual([a.end, c.start, c.end, c.in], [3, 3, 6, 2]);
  a.fadeIn = 2; near(T.overAt(p, 1.5)[0].alpha, 0.5, 1e-9); assert.equal(T.overAt(p, 5)[0].src, 4); assert.equal(T.overAt(p, 0.5).length, 0);
});
test('an effect on a lane: over what is there, trimmed, split, faded, saved, and never a clip', () => {
  const p = make(['a', 'b', 'a']); p.cuts = [3, 6, 9]; const look = E.cleanLook({ filter: { id: 'vhs' } }), X = (id) => T.newOver({ id, kind: 'fx', look: structuredClone(look) });
  assert.ok(T.addOver(p, T.newOver({ id: 60, kind: 'text', text: { say: 'Hi' } }), 1, 4)); const x = X(61); assert.ok(T.addOver(p, x, 2, 4)); assert.deepEqual([x.lane, x.start, x.end], [1, 2, 6]);
  const y = X(62); assert.ok(T.addOver(p, y, 6, 2)); assert.equal(y.lane, 0); assert.ok(T.moveOver(p, x, 3, 2)); assert.deepEqual([x.lane, x.start, x.end], [2, 3, 7]);
  assert.ok(T.trimOver(p, x, 1, 9)); assert.ok(T.trimOver(p, x, -1, 0)); assert.deepEqual([x.start, x.end], [0, 9]); // no footage to run out of
  x.fadeIn = 2; x.fadeOut = 2; near(T.overAt(p, 0.5).find((o) => o.item === x).alpha, 0.5, 1e-9); near(T.overAt(p, 8.75).find((o) => o.item === x).alpha, 0.25, 1e-9);
  assert.ok(T.splitOver(p, x, 4, 63)); const z = p.over.find((o) => o.id === 63); assert.deepEqual([x.end, x.fadeOut, z.start, z.fadeIn, z.look.filter.id], [4, 0, 4, 0, 'vhs']); z.look.filter = null; assert.equal(x.look.filter.id, 'vhs');
  assert.equal(T.lower(p, x, 2), false); assert.equal(p.clips.length, 3);
});
test('a layer let go over a gap too short for it fills the gap from its own beginning', () => {
  const p = make(['a', 'b', 'a']); p.cuts = [3, 5, 8]; const o = T.lift(p, 1), was = o.in; close(p.cuts, [3, 8]); T.trimOver(p, o, -1, 2.5); T.trimOver(p, o, 1, 6); const from = o.in;
  assert.equal(T.lower(p, o, 4), 1); close(p.cuts, [3, 5, 8]); near(T.clipStart(p, 1), 3, 1e-9); assert.equal(T.gapOf(p, 1), 0); assert.equal(T.gapOf(p, 2), 0); near(p.clips[1].in, from, 1e-9); assert.ok(from <= was); assert.equal(p.over.length, 0);
  const q = make(['a', 'b']); q.cuts = [3, 6]; T.setGap(q, 0, 1); q.cuts = [4, 7]; const v = T.lift(q, 1); assert.equal(T.lower(q, v, 0.5), 0); near(T.clipStart(q, 0), 0, 1e-9); near(q.cuts[0], 1, 1e-9);
});
test('a clip dragged into a gap elsewhere goes there, and fills one too short for it', () => {
  const p = make(['a', 'b', 'a', 'b']); p.ripple = 'off'; p.cuts = [3, 5, 8, 10]; T.removeClip(p, 1); close(p.cuts, [3, 8, 10]); const c = p.clips[2], from = T.sourceTime(p, 2, 8);
  assert.equal(T.moveInto(p, 2, 9), false); assert.equal(T.moveInto(p, 2, 4, 3.5), 1); assert.equal(p.clips[1], c); close(p.cuts, [3, 5, 8]); near(T.clipStart(p, 1), 3, 1e-9); near(T.clipStart(p, 2), 5, 1e-9); near(c.in, from, 1e-9); assert.equal(p.trans.length, 2);
  const q = make(['a', 'b', 'a']); q.ripple = 'off'; q.cuts = [3, 6, 9]; T.setGap(q, 0, 1); q.cuts = [4, 7, 10]; const d = q.clips[2], f = T.sourceTime(q, 2, 7); assert.equal(T.moveInto(q, 2, 0.5), 0); assert.equal(q.clips[0], d); close(q.cuts, [1, 4, 7]); near(T.clipStart(q, 0), 0, 1e-9); near(d.in, f, 1e-9);
});
test('a new clip put into a gap: at its beginning, and cut to fit when it is too long', () => {
  const p = make(['a', 'b', 'a']); p.ripple = 'off'; p.cuts = [3, 6, 9]; T.removeClip(p, 1); assert.equal(T.gapAt(p, 4), 1); assert.equal(T.gapAt(p, 7), -1);
  assert.equal(T.fill(p, { id: 90, asset: 'a', in: 0, len: 20 }, 1), true); close(p.cuts, [3, 6, 9]); assert.equal(p.clips[1].id, 90); assert.equal(p.clips[1].in, 0); assert.equal(T.gapOf(p, 2), 0); assert.equal(p.trans.length, 2);
  const q = make(['a', 'b']); q.cuts = [3, 6]; T.setGap(q, 0, 4); q.cuts = [7, 10]; assert.equal(T.fill(q, { id: 91, asset: 'a', in: 0, len: 1 }, 0), false); near(T.clipStart(q, 0), 0, 1e-9); assert.ok(q.cuts[0] <= 1 + 1e-9); near(T.clipStart(q, 1), 4, 1e-9); close(q.cuts.slice(1), [7, 10]);
});
test('a clip dragged past the end goes after the last one', () => {
  const p = make(['a', 'b', 'a']); p.ripple = 'off'; p.cuts = [3, 6, 9]; const c = p.clips[0]; assert.equal(T.moveInto(p, 2, 12, 12), false); assert.equal(T.moveInto(p, 0, 10, 10), 2); assert.equal(p.clips[2], c); close(p.cuts, [6, 9, 13]); near(T.clipStart(p, 0), 3, 1e-9); near(T.clipStart(p, 2), 10, 1e-9); assert.equal(p.trans.length, 2);
});
test('several clips moved together: the others are walls', () => {
  const p = make(['a', 'b', 'a', 'b']); p.ripple = 'off'; p.cuts = [2, 4, 6, 8]; p.trans = p.trans.map(() => ({ type: 'cut', beats: 1 })); T.setGap(p, 0, 0); T.removeClip(p, 0); close(p.cuts, [4, 6, 8]);
  assert.ok(T.moveMany(p, [0, 1], -1)); close(p.cuts, [3, 5, 8]); near(T.clipStart(p, 0), 1, 1e-9); near(T.clipStart(p, 2), 6, 1e-9);
  assert.ok(T.moveMany(p, [0, 1], -5)); close(p.cuts, [2, 4, 8]); near(T.clipStart(p, 0), 0, 1e-9); assert.ok(T.moveMany(p, [0, 1], 9)); close(p.cuts, [4, 6, 8]); near(T.clipStart(p, 2), 6, 1e-9);
  assert.equal(T.moveMany(p, [0, 2], -1), false); close(p.cuts, [4, 6, 8]);
});
test('a clip pushed in between two that touch: what follows moves to the right, as far as a gap does not take it up', () => {
  const p = make(['a', 'b', 'a', 'b']); p.ripple = 'off'; p.cuts = [2, 4, 6, 9]; p.trans = p.trans.map(() => ({ type: 'cut', beats: 1 })); const [A, B, C, D] = p.clips;
  assert.equal(T.moveBetween(p, 3, 2), false); assert.equal(T.moveBetween(p, 3, 3), false); let undo = T.keep(p);
  assert.equal(T.moveBetween(p, 3, 0), 1); assert.deepEqual(p.clips, [A, D, B, C]); close(p.cuts, [2, 5, 7, 9]); assert.equal(p.trans.length, 3); undo(); assert.deepEqual(p.clips, [A, B, C, D]); close(p.cuts, [2, 4, 6, 9]); undo = T.keep(p);
  assert.equal(T.moveBetween(p, 0, 2), 2); assert.deepEqual(p.clips, [B, C, A, D]); close(p.cuts, [4, 6, 8, 11]); near(T.clipStart(p, 0), 2, 1e-9); undo(); assert.deepEqual(p.clips, [A, B, C, D]);
  assert.equal(T.moveBetween(p, 2, -1), 0); assert.deepEqual(p.clips, [C, A, B, D]); close(p.cuts, [2, 4, 6, 9]); near(T.gapOf(p, 3), 0, 1e-9);
});
test('a clip lifted up and put back shows the same footage', () => {
  const p = make(['a', 'b', 'a']); p.cuts = [3, 5, 8]; const was = T.sourceTime(p, 1, 3), o = T.lift(p, 1); assert.deepEqual([o.start, o.end, o.in], [3, 5, was]); close(p.cuts, [3, 8]); near(T.clipStart(p, 1), 5, 1e-9);
  assert.equal(T.lower(p, o, 3.2), 1); close(p.cuts, [3, 5, 8]); assert.equal(p.over.length, 0); near(T.sourceTime(p, 1, 3), was, 1e-9);
  const one = make(['a']); assert.equal(T.lift(one, 0), null);
});
test('a project reads back as it was written, and nonsense does no harm', () => {
  const p = make(['a', 'b', 'a']); p.clips.forEach((c, i) => { c.id = i + 1; c.look = null; }); p.trans[1].lock = true; p.trans[0].type = 'whip'; T.setMeter(p.song, 3, 7, 8);
  T.addOver(p, T.newOver({ id: 9, kind: 'text', text: { say: 'Hi', font: 'serif', colour: '#ff0000', outline: true, box: '' } }), 1, 2); T.addOver(p, T.newOver({ id: 10, kind: 'video', asset: 'b', in: 1, len: 5, blend: 'screen', turn: 30 }), 1, 2);
  T.addOver(p, T.newOver({ id: 8, kind: 'fx', look: E.cleanLook({ filter: { id: 'vhs' } }), fadeIn: 2 }), 1, 2);
  const have = new Set(['a', 'b']), back = cleanProject(JSON.parse(JSON.stringify(p)), have); assert.deepEqual(back, p); assert.equal(topId(back), 10);
  for (const x of [null, 5, {}, { clips: 3, over: [null, 4], song: { bpm: 'x', meters: [{ bar: 2 }] } }, { clips: [{ asset: 'a', in: -5, len: 'q', id: 'x' }, { asset: 'gone' }, { asset: 'b', id: 1e99, len: 4 }], cuts: [NaN, 1, -4], trans: [{ type: 'constructor' }], over: [{ kind: 'text', lane: 99, start: 1, text: { font: '__proto__', colour: 'red;x' } }] }]) {
    const c = cleanProject(x, have); assert.equal(c.cuts.length, c.clips.length); assert.ok(c.cuts.every(Number.isFinite)); assert.equal(c.trans.length, Math.max(0, c.clips.length - 1)); T.layersAt(c, 0.5); assert.ok(c.over.every((o) => o.lane < T.LANES && o.text.font === 'clean'));
  }
});
const tone = (sr, hz, secs, first = 0) => ({ sampleRate: sr, first, duration: secs, async* chunks(from, to) { const n = 1024; for (let a = Math.floor(from * sr / n) * n; a < Math.min(to, secs) * sr; a += n) { const d = Float32Array.from({ length: n }, (_, i) => 0.4 * Math.sin(2 * Math.PI * hz * (a + i) / sr)); yield { timestamp: a / sr, duration: n / sr, buffer: { length: n, sampleRate: sr, numberOfChannels: 1, getChannelData: () => d } }; } } });
const mixAll = async (o) => { const m = new Mix(o); m.start(); const out = []; for (let b; (b = await m.next());) out.push(...b[0]); await m.close(); return { out, rate: m.rate }; };
const soundChecks = async () => {
  const p = make(['a', 'b']); p.clips.forEach((c) => { c.in = 1; }); p.cuts = [2, 4]; p.trans[0] = { type: 'cut', beats: 1 }; p.song.start = 1; const assets = { a: { sound: tone(48000, 440, 9) }, b: { sound: tone(44100, 1000, 9, 0.25) } }, song = tone(44100, 100, 30), at = (sr, hz, t) => 0.4 * Math.sin(2 * Math.PI * hz * t);
  test('only the song unless a clip is turned up', () => assert.equal(sounds(p, assets).length, 0));
  let { out, rate } = await mixAll({ project: p, assets, song, from: 0, to: 4 });
  test('the song goes through untouched', () => { assert.equal(rate, 44100); assert.equal(out.length, 4 * 44100); for (let i = 0; i < 3.9 * 44100; i += 97) near(out[i], at(44100, 100, 1 + i / 44100), 1e-5); near(out[out.length - 1], 0, 1e-3); });
  Object.assign(p.clips[0], { sound: true, level: 0.5 }); p.clips[1].sound = true; p.songOff = true; ({ out } = await mixAll({ project: p, assets, song, from: 0, to: 4 }));
  test('own sound, in step with its pictures and at another rate', () => { for (let i = 2000; i < 1.98 * 44100; i += 97) near(out[i], 0.5 * at(48000, 440, 1 + i / 44100), 2e-4); for (let i = 2.02 * 44100; i < 3.95 * 44100; i += 97) near(out[Math.floor(i)], at(44100, 1000, 1.25 + Math.floor(i) / 44100 - 2), 2e-2); });
  p.trans[0] = { type: 'crossfade', beats: 1 }; test('sounds cross as the pictures do', () => { const [a, b] = sounds(p, assets), d = T.fadeInto(p, 1), m = 2 - d / 2; assert.ok(d > 0.3); near(b.from, 2 - d, 1e-9); near(openAt(a, m) ** 2 + openAt(b, m) ** 2, 1, 1e-6); assert.equal(openAt(a, 2.01), 0); });
  p.trans[0].type = 'cut'; delete p.songOff; song.chunks = tone(44100, 440, 30).chunks; ({ out } = await mixAll({ project: p, assets, song, from: 0, to: 4 })); test('together never over the top', () => assert.ok(out.every((v) => Math.abs(v) <= 1)));
};
test('speed curves: footage is the area under the curve', () => {
  const c = { speed: { smooth: true, points: [{ b: 1, v: 1 }, { b: 3, v: 4 }, { b: 3, v: 0 }, { b: 5, v: 0 }, { b: 6, v: 2 }] } };
  for (const smooth of [true, false]) { c.speed = { ...c.speed, smooth }; for (const [a, z] of [[-1, 0.3], [0.2, 2.1], [0, 4], [1.2, 3.9]]) { let s = 0; const N = 40000; for (let k = 0; k < N; k += 1) s += V.speedAt(c, (a + (z - a) * (k + 0.5) / N) / 0.5) * (z - a) / N; near(V.travel(c, 0.5, a, z), s, 1e-3); } }
  for (const have of [0.3, 1.1, 2.4, 9]) { const z = V.reach(c, 0.5, -0.4, have); near(V.travel(c, 0.5, -0.4, z), have, 1e-6); near(V.travel(c, 0.5, V.reachBack(c, 0.5, 2.9, have), 2.9), have, 1e-6); }
  assert.ok(V.reach({ speed: { points: [{ b: 0, v: 0 }] } }, 0.5, 0, 1) > 1e5); for (let k = 1; k < V.CURVES.length; k += 1) for (const [n, on] of [[8, 0], [3.5, 0.4], [0.5, 0.2]]) { const q = V.curveOf(k, n, on).points; assert.ok(q.length && q.every((x, i) => x.v >= 0 && x.v <= V.FASTEST && (!i || x.b >= q[i - 1].b)), V.CURVES[k][0] + n); }
});
test('a moment is made to land on a beat', () => {
  for (const speed of [undefined, { smooth: true, points: [{ b: 0, v: 0.5 }, { b: 3, v: 2 }, { b: 6, v: 1 }] }, V.curveOf(4, 8, 0)]) for (const [t, b] of [[2.3, 2], [2.6, 3], [4.4, 4]]) { const c = { speed }, d = { speed: V.landOn(c, t, b) }; near(V.travel(d, 0.5, 0, b * 0.5), V.travel(c, 0.5, 0, t * 0.5), 1e-9); near(V.speedAt(d, 7), V.speedAt(c, 7), 1e-9); assert.ok(d.speed.points.every((q, i, all) => !i || q.b >= all[i - 1].b)); }
  assert.equal(V.landOn({}, 9, 1), null); assert.equal(V.landOn({}, 0, 1), null);
});
test('a clip with a speed curve is edited like any other', () => {
  const p = make(['a', 'b', 'a']); p.cuts = [3, 6, 9]; fades(p, 1); p.clips.forEach((c) => { c.in = 1; }); const see = (i, t) => T.sourceTime(p, i, t), o = {};
  const first = see(1, 3); assert.ok(T.setSpeed(p, 1, V.curveOf(3, 6, 0), o)); near(see(1, 3), first, 1e-9); close(p.cuts, [3, 6, 9]); const was = [3, 4, 5, 5.9].map((t) => see(1, t));
  const same = () => [4, 5].forEach((t, k) => near(see(1, t), was[k + 1], 1e-9)); const base = T.edgeState(p);
  assert.ok(T.moveCut(p, 0, 3.5, { edge: 'start', base, step: 1 })); same(); assert.ok(T.moveCut(p, 0, 3, { edge: 'start', base })); T.moveCut(p, 0, 2.5, { edge: 'both', base, step: 1 }); same(); T.moveCut(p, 0, 3, { edge: 'both', base, step: 1 }); [3, 4, 5, 5.9].forEach((t, k) => near(see(1, t), was[k], 1e-9));
  const i = T.split(p, 4.5, 77, 1); assert.equal(i, 2); near(T.sourceTime(p, 1, 4), was[1], 1e-9); near(T.sourceTime(p, 2, 5), was[2], 1e-9); near(T.sourceTime(p, 2, 5.9), was[3], 1e-9);
  T.keepBeats(p, () => { p.song.bpm = 60; }); near(T.sourceTime(p, 2, 10) - T.sourceTime(p, 2, 9), 2 * V.travel(p.clips[2], 0.5, 0, 0.5), 1e-6);
});
test('too little footage for the speed: it ends earlier, and slower again it comes back', () => {
  const p = make(['a', 'b', 'a']); p.cuts = [3, 6, 9]; fades(p, 0); p.clips.forEach((c) => { c.in = 1; }); const base = T.edgeState(p), o = { base }, k = (v) => ({ points: [{ b: 0, v }], smooth: true });
  assert.ok(T.setSpeed(p, 1, k(6), o)); assert.match(o.why, /runs out/); close(p.cuts, [3, 4.5, 9]); near(T.clipStart(p, 2), 6, 1e-9); near(T.sourceTime(p, 2, 7), 2, 1e-9);
  assert.ok(T.setSpeed(p, 1, k(1), { base })); close(p.cuts, [3, 6, 9]); p.clips[1].in = 9.5; assert.ok(!T.setSpeed(p, 1, k(8), {})); assert.equal(p.clips[1].speed.points[0].v, 1);
  p.clips[1].in = 1; T.setSpeed(p, 1, k(0.5)); const v = T.lift(p, 1); near(v.speed.points[0].v, 0.5, 0); near(T.overAt(p, 5)[0].src, 2, 1e-9); T.trimOver(p, v, 1, 5.5, 1); T.trimOver(p, v, -1, 4, 1); near(T.overAt(p, 5)[0].src, 2, 1e-9); T.lower(p, v, 4); near(T.sourceTime(p, 1, T.clipStart(p, 1) + 1), 2, 1e-9);
});
test('whatever is done with speeds, clips stay inside their footage', () => {
  let seed = 11; const r = () => (seed = (seed * 16807) % 2147483647) / 2147483647, p = make(['a', 'b', 'a', 'b']); p.clips.forEach((c) => { c.in = 1; }); fades(p, 0.5);
  for (let q = 0; q < 4000; q += 1) {
    p.ripple = ['off', 'off', 'free', 'bars'][Math.floor(r() * 4)]; const i = Math.floor(r() * 4), w = r();
    if (w < 0.35) { const k = Math.floor(r() * V.CURVES.length); T.setSpeed(p, i, r() < 0.5 ? V.curveOf(k, r() * 9 + 0.3, r()) : { smooth: r() < 0.5, points: [0, 1, 2].map(() => ({ b: r() * 8 - 1, v: r() * 8 * r() })).sort((a, b) => a.b - b.b) }); }
    else if (w < 0.5) T.moveClip(p, i, r() * 14); else if (w < 0.6) { p.trans[Math.floor(r() * 3)].beats = r() * 3; T.settle(p); } else T.moveCut(p, Math.min(i, 2), r() * 16, { edge: ['start', 'end'][q % 2], step: 0.5 });
    p.clips.forEach((c, k) => { const s = T.clipStart(p, k); assert.ok(p.cuts[k] - s >= T.MIN_CLIP - 1e-6 && c.in >= 0 && T.sourceTime(p, k, p.cuts[k]) <= c.len + 1e-5, `step ${q} clip ${k} ${JSON.stringify(c)} ${s} ${p.cuts}`); });
  }
});
await soundChecks();
test('a photo can be any length, both ways', () => {
  const p = make(['a']); p.clips[0].in = 0; p.cuts = [3]; T.append(p, { id: 5, asset: 'p', ...T.PHOTO, move: 'in' }, 2); near(p.cuts[1], 5, 0.3); assert.ok(T.moveCut(p, 1, 90, { edge: 'end' })); near(p.cuts[1], 90, 0.3); p.trans[0].type = 'cut'; assert.ok(T.moveCut(p, 0, 4, { edge: 'start' })); assert.ok(T.moveCut(p, 0, 3, { edge: 'start' })); near(T.zoomAt(p, 1, 3), 1, 1e-6); near(T.zoomAt(p, 1, p.cuts[1]), 1.18, 1e-6);
  p.clips[0].level = 0.3; p.songLevel = 1.5; p.songOff = true; p.clips.forEach((c, i) => { c.id = i + 1; c.look = null; }); assert.deepEqual(JSON.parse(JSON.stringify(cleanProject(JSON.parse(JSON.stringify(p)), new Set(['a', 'p'])))), JSON.parse(JSON.stringify(p)));
  const o = T.lift(p, 1, true); assert.equal(o.kind, 'photo'); assert.equal(o.in, 0); T.lower(p, o, 3); assert.equal(p.clips[1].in, T.PHOTO.in);
});
test('everything the app needs is kept for use without internet', () => {
  const sw = fs.readFileSync(new URL('../sw.js', import.meta.url), 'utf8'), kept = [...sw.matchAll(/^  '([^']+)'/gm)].map((m) => m[1]);
  for (const f of fs.readdirSync(new URL('../js/', import.meta.url))) assert.ok(kept.includes('js/' + f), f + ' is missing in sw.js');
  for (const f of kept) assert.ok(fs.existsSync(new URL('../' + f, import.meta.url)), f + ' does not exist');
});
test('looks from a file are checked', () => {
  const l = E.cleanLook({ filter: { id: 'vhs', p: { age: 9, hiss: 0.2 }, kick: 'nonsense' }, fx: [{ id: 'glitch' }, { id: 'vhs' }, { id: 'constructor' }, null, 7], colour: 'x' });
  assert.equal(l.filter.p.age, 0.5); assert.equal(l.filter.p.hiss, 0.2); assert.equal(l.filter.kick, 'bar'); assert.deepEqual(l.fx.map((e) => e.id), ['glitch']); assert.equal(l.colour, null);
  for (const [n, x] of E.STARTERS) assert.deepEqual(E.cleanLook(structuredClone(x)), x, n);
});
test('fractals: made whole, kept, moved between lanes, and the same picture for the same moment', () => {
  const bad = F.cleanFractal({ shape: 'nothing', colours: 7, near: 99, hue: 'x', p: { power: 1e9, evil: 3 }, iter: 1e9, move: 'fly', kick: {} }); assert.equal(bad.shape, 'mandelbulb'); assert.equal(bad.near, 1); assert.equal(bad.hue, 0); assert.deepEqual(bad.p, { power: 16 }); assert.equal(bad.iter, 16); assert.equal(bad.move, 'orbit');
  const p = make(['a']), f = F.newFractal({ shape: 'skyline', move: 'fly', p: { height: 1 } }); assert.equal(f.move, 'fly'); T.append(p, { id: 5, asset: F.FRACTAL, ...T.PHOTO, fractal: f }, 4); assert.ok(T.split(p, p.cuts[0] + 2, 6)); assert.notEqual(p.clips[1].fractal, p.clips[2].fractal); assert.deepEqual(p.clips[1].fractal, p.clips[2].fractal);
  const o = T.lift(p, 2, true); assert.equal(o.kind, 'fractal'); const back = cleanProject(JSON.parse(JSON.stringify(p)), new Set(['a'])); assert.deepEqual(back.clips[1].fractal, f); assert.deepEqual(back.over[0].fractal, f); assert.equal(back.over[0].asset, F.FRACTAL); assert.deepEqual([...usedBy(back)], ['a']); T.lower(p, o, 99); assert.deepEqual(p.clips[2].fractal, f); near(p.clips[2].in, o.in, 1e-9);
  for (const s of F.SHAPES) for (const move of ['orbit', 'sway', 'in', 'out', 'still']) { const g = F.newFractal({ shape: s.id, move, kick: 'beat' }), at = { beats: 1234.5, x: 0.7, pulse: 0.6 }, a = F.fractalFrame(g, at); assert.deepEqual(a, F.fractalFrame(structuredClone(g), at)); assert.ok([...a.gpu.camPos, ...a.gpu.p, ...a.gpu.rotA, a.gpu.fog, a.gpu.palOffset, a.post.exposure].every(Number.isFinite), s.id); }
  assert.deepEqual(F.fractalFrame(F.newFractal({ move: 'still', morph: 0, flow: 0, kick: 'off' }), { beats: 3 }), F.fractalFrame(F.newFractal({ move: 'still', morph: 0, flow: 0 }), { beats: 90 }));
  const [x] = F.scenesIn(JSON.stringify({ version: 2, scenes: [{ name: 'Drop', formula: 'julia', iter: 9, params: { cx: 0.1 }, camera: { orbit: -9, dist: 4 }, look: { glow: 2, palette: { stops: [{ p: 0, c: '#000000' }, { p: 1, c: '#ff0000' }] } } }] })); assert.equal(x.name, 'Drop'); assert.equal(x.f.shape, 'julia'); assert.equal(x.f.scene.look.glow, 2); near(x.f.pace, 0.2, 1e-9); assert.deepEqual(F.cleanFractal(JSON.parse(JSON.stringify(x.f))), x.f);
  assert.throws(() => F.scenesIn('{"scenes":[]}'));
  const d = (o, pulse) => F.fractalFrame(F.newFractal({ move: 'still', morph: 0, flow: 0, flash: 1, zoom: 0, bend: 0, ...o }), { pulse }).post.exposure; assert.ok(d({ last: 1 }, 0.3) > d({ last: 0.5 }, 0.3) && d({ last: 0.5 }, 0.3) > d({ last: 0 }, 0.3)); near(d({ last: 0 }, 1), d({ last: 1 }, 1), 1e-9); near(d({ kick: 'loud', last: 0 }, 0.3), d({ last: 0.5 }, 0.3), 1e-9);
  const yaw = (pace, beats) => F.fractalFrame(F.newFractal({ move: 'orbit', pace, morph: 0, flow: 0 }), { beats }).gpu.camPos; assert.deepEqual(yaw(0.5, 0).map((v) => +v.toFixed(6)), yaw(0.5, 64).map((v) => +v.toFixed(6)), 'one turn in 16 bars');
  for (const [n, x] of F.FEELS) assert.deepEqual(F.cleanFractal({ ...F.newFractal({}), ...x }), { ...F.newFractal({}), ...x }, n);
});
test('effects: the drawn ones, and no name taken twice', async () => {
  const { drawn } = await import('../js/effects-drawn.js'), { dark } = await import('../js/effects-dark.js'), mine = drawn(), ids = Object.keys(mine); assert.deepEqual(ids, ['novel', 'comic', 'engraving', 'oil']);
  for (const id of ids) { const d = E.defOf(id); assert.equal(d.name, mine[id].name, id + ': another effect has this name'); assert.equal(d.group, 'Drawn'); assert.ok(d.before.length === 6 && d.mips && d.most && d.hint, id); assert.ok(!/[^\x00-\x7f]/.test(d.glsl + d.before.join('')), 'plain letters in the shader'); for (const k of Object.keys(d.params)) assert.ok(!['flat', 'cross', 'smooth', 'mix', 'step', 'sample', 'input', 'output', 'filter', 'common', 'half', 'fixed', 'active', 'partition'].includes(k), `${id}: ${k} is a word of the shader language`); }
  const { cinema, cinemaLooks } = await import('../js/effects-cinema.js'), film = cinema(''); assert.equal(Object.keys(film).length, 7);
  for (const [id, d] of Object.entries(film)) { assert.ok(['Neon noir', 'Metropolis'].includes(d.group) && d.hint, id); assert.ok(!/[^\x00-\x7f]/.test(d.glsl), id + ': plain letters in the shader'); for (const k of Object.keys(d.go || {})) assert.ok(Number.isFinite(d.go[k](E.defaults(id))), id); }
  for (const [name, f, fx, colour] of cinemaLooks) { for (const [id, p] of [f, ...fx]) { assert.ok(E.EFFECTS[id], `${name}: ${id}`); for (const k of Object.keys(p || {})) assert.ok(k in E.EFFECTS[id].params, `${name}: ${id} has no ${k}`); } for (const k of Object.keys(colour || {})) assert.ok(k in E.COLOUR.params, name); assert.ok(E.STARTERS.some(([n]) => n === name)); }
  for (const part of [dark(''), mine, film]) for (const id of Object.keys(part)) assert.equal(E.EFFECTS[id].name, part[id].name, id + ' is there twice'); // a name used twice would silently replace the first
});
test('fractals: two in one, made whole, swapped and named', () => {
  for (const [name, c] of F.COMBOS) { const f = F.newFractal(c); assert.equal(F.shapeName(f), name); assert.deepEqual(F.cleanFractal(JSON.parse(JSON.stringify(f))), f); for (const k of ['size', 'amount', 'y', 'tile', 'how']) if (k in c.b) assert.equal(f.b[k], c.b[k], name + k); assert.equal(f.move, c.move || 'orbit'); }
  for (const s of F.SHAPES) { const t = F.shaderOf(`${s.id}+${s.id}`); for (const n of ['fdeA_', 'fdeB_', 'fde']) assert.equal(t.split(`float ${n}(`).length, 2, s.id + n); assert.ok(F.shaderOf(s.id).length < t.length); }
  assert.equal(F.cleanFractal({ shape: 'tree', b: { shape: 'nothing' } }).b, undefined); const f = F.cleanFractal({ shape: 'tree', b: { shape: 'julia', how: 'evil', tile: 7, amount: 9, p: { cx: 1e9, evil: 1 } } }); assert.deepEqual([f.b.how, f.b.tile, f.b.amount, Object.keys(f.b.p).join()], ['melt', 'once', 1, 'cx']);
  const at = F.START, g = F.newFractal(F.COMBOS[0][1]); F.setKeys(g, 'b:amount', [[at, 0], [at + 2, 1]]); F.setKeys(g, 'p:power', [[at, 4], [at + 2, 8]]); F.setMod(g, 'b:p:height', { src: 'bass', by: 0.3, slow: false }); assert.deepEqual(F.cleanFractal(JSON.parse(JSON.stringify(g))), g);
  const hear = () => 0.5; hear.bar = 2; hear.id = 'x'; const before = JSON.stringify(g), see = (t) => F.fractalFrame(F.settled(g, at + t, t, hear), { beats: 0 }).b; assert.ok(see(0).mix[0] < see(2).mix[0]); assert.equal(JSON.stringify(g), before, 'looking changes nothing');
  const s = F.cleanFractal(F.swapped(g)); assert.deepEqual([s.shape, s.b.shape, Object.keys(s.keys).sort().join(), Object.keys(s.mod).join()], ['skyline', 'mandelbulb', 'b:amount,b:p:power', 'p:height']); assert.deepEqual(F.cleanFractal(F.swapped(s)), g); assert.equal(JSON.stringify(F.cleanFractal(F.withB(g, null))).includes('b:'), false);
});
test('fractals: any setting over time and with the music', () => {
  const hear = (src, slow, t) => ({ bass: 0.5, high: (t * 2) % 1, beat: 1 }[src] ?? 0); hear.bar = 2; hear.id = 'x';
  const at = F.START, f = F.newFractal({ shape: 'mandelbulb' });
  F.setKeys(f, 'near', [[at + 4, 1], [at, 0]]); assert.deepEqual(f.keys.near.at.map((k) => k[0]), [at, at + 4]);
  near(F.valueAt(f, 'near', at + 1, 0, hear), 0.15625, 1e-9); F.setKeys(f, 'near', f.keys.near.at, 'straight'); near(F.valueAt(f, 'near', at + 1, 0, hear), 0.25, 1e-9); F.setKeys(f, 'near', f.keys.near.at, 'jump'); assert.equal(F.valueAt(f, 'near', at + 3.99, 0, hear), 0); assert.equal(F.valueAt(f, 'near', at + 9, 0, hear), 1);
  F.setMod(f, 'near', { src: 'bass', by: 0.5, slow: false }); near(F.valueAt(f, 'near', at + 1, 0, hear), 0.25, 1e-9); assert.equal(F.valueAt(f, 'near', at + 9, 0, hear), 1, 'never past its end');
  // every setting there is, of every shape, by itself
  for (const s of F.SHAPES) { const ids = ['morph', 'pace', 'near', 'tilt', 'angle', 'hue', 'glow', 'haze', 'light', 'flow', 'zoom', 'flash', 'bend', 'shift', 'iter', ...F.shapeSliders(F.newFractal({ shape: s.id })).filter((q) => q.key !== 'iter').map((q) => 'p:' + q.key)];
    for (const id of ids) { const g = F.newFractal({ shape: s.id, move: 'orbit' }), [lo, hi] = F.rangeOf(g, id); F.setKeys(g, id, [[at, lo], [at + 2, hi]]); F.setMod(g, id, { src: 'high', by: -0.4, slow: true }); assert.deepEqual(F.cleanFractal(JSON.parse(JSON.stringify(g))), g, s.id + id);
      const see = (t) => F.fractalFrame(F.settled(g, at + t, t, hear), { beats: t * 2, pulse: 0.5 }), a = see(0.2), b = see(1.7); assert.notDeepEqual(a, b, s.id + ' ' + id); assert.deepEqual(a, see(0.2)); assert.ok([...b.gpu.camPos, ...b.gpu.p, b.gpu.palOffset, b.post.exposure].every(Number.isFinite)); } }
  // a speed that changes never makes the picture leap, and one that is steady is as before
  const g = F.newFractal({ move: 'orbit', pace: 0.5, morph: 0, flow: 0.2, kick: 'off' }), look = (x, t) => F.fractalFrame(F.settled(x, at + t, t + 100, hear), { beats: (t + 100) * 2 }).gpu, h = structuredClone(g);
  F.setKeys(h, 'pace', [[at, 0.5], [at + 5, 0.5]]); F.setKeys(h, 'flow', [[at, 0.2], [at + 5, 0.2]]); look(h, 3).camPos.forEach((v, i) => near(v, look(g, 3).camPos[i], 1e-9));
  F.setKeys(h, 'pace', [[at, 0], [at + 5, 2]]); F.setKeys(h, 'flow', [[at, 0], [at + 5, 1]]); let was = look(h, 0); for (let t = 0.02; t < 6; t += 0.02) { const n = look(h, t); assert.ok(Math.hypot(...n.camPos.map((v, i) => v - was.camPos[i])) < 0.2 && Math.abs(n.palOffset - was.palOffset) < 0.01, 'leap at ' + t); was = n; }
  assert.equal(F.loose({ ...h, keys: { ...h.keys, 'p:power': h.keys.pace } }).keys['p:power'], undefined);
  F.setKeys(f, 'near', []); assert.equal(f.near, 1); assert.equal(f.keys, undefined); F.setMod(f, 'near', null); assert.equal(f.mod, undefined);
  assert.equal(F.cleanFractal({ keys: { nope: { at: [[1, 2]] }, near: { at: [['a', 1]] } }, mod: { near: { src: 'evil' } } }).keys, undefined);
  // markers stay where they are in the picture when it is cut, trimmed and moved between lanes
  const p = make(['a']), q = F.newFractal({}); F.setKeys(q, 'near', [[at + 1, 0], [at + 3, 1]]); T.append(p, { id: 5, asset: F.FRACTAL, ...T.PHOTO, fractal: q }, 6); const t0 = p.cuts[0], val = (t) => { const i = p.cuts.findIndex((c) => t < c), o = p.over[0]; return o && t >= o.start && t < o.end ? F.valueAt(o.fractal, 'near', T.overSource(p, o, t), t, hear) : F.valueAt(p.clips[i].fractal, 'near', T.sourceTime(p, i, t), t, hear); }, v = val(t0 + 2.2);
  T.split(p, t0 + 2, 6); near(val(t0 + 2.2), v, 1e-6); const d = t0 + 2.2 - T.clipStart(p, 2), o = T.lift(p, 2, true); near(F.valueAt(o.fractal, 'near', T.overSource(p, o, o.start + d), 0, hear), v, 1e-6); const s0 = o.start, e0 = o.end; p.snap = 'off'; T.trimOver(p, o, -1, s0 + 0.1, 0); near(F.valueAt(o.fractal, 'near', T.overSource(p, o, s0 + d), 0, hear), v, 1e-6);
  const back = cleanProject(JSON.parse(JSON.stringify(p)), new Set(['a'])); assert.equal(back.over[0].in, o.in); assert.ok(e0 > s0);
});
test('effects: any setting over time and with the music', () => {
  const hear = (src, slow, t) => ({ bass: 0.5, high: (t * 2) % 1, beat: 1 }[src] ?? 0); hear.bar = 2; hear.id = 'y';
  // every setting of every effect can move, comes whole out of a file, and does something
  for (const [id, d] of Object.entries({ ...E.EFFECTS, colour: E.COLOUR })) if (d.kind !== 'transition') for (const k of [...Object.keys(d.params), 'strength']) {
    const e = E.make(id); F.setKeys(e, k, [[-1, 0], [2, 1]]); F.setMod(e, k, { src: 'high', by: -0.4, slow: true }); const l = E.cleanLook(JSON.parse(JSON.stringify({ ...E.emptyLook(), ...(d.kind === 'fx' ? { fx: [e] } : { [d.kind]: e }) }))); assert.deepEqual(E.parts(l), [e], id + k); assert.notEqual(F.baseOf(E.settle(e, 0, 0, hear), k), F.baseOf(E.settle(e, 1.5, 1.7, hear), k)); }
  const bad = E.cleanLook({ filter: { id: 'vhs', keys: { evil: { at: [[1, 1]] }, constructor: { at: [[1, 1]] }, age: { at: [[1, 9], ['x', 1]] } }, mod: { age: { src: 'evil' }, __proto__: { src: 'bass' } } }, keys: { amount: { at: [[1, 0.5]] }, colour: { at: [[1, 1]] } } }); assert.deepEqual(bad.filter.keys, { age: { how: 'smooth', at: [[1, 1]] } }); assert.equal(bad.filter.mod, undefined); assert.deepEqual(Object.keys(bad.keys), ['amount']);
  // what runs at a pace goes on from where it is when the pace changes, forwards and backwards, and is the same whenever it is asked for
  for (const [id, d] of Object.entries(E.EFFECTS)) for (const name of Object.keys(d.go || {})) { const e = E.make(id); for (const k of Object.keys(e.p)) F.setKeys(e, k, [[-2, 0], [2, 1], [3, 0.1]]); const at = (s) => E.gone(e, s + 200, s, hear)[name], most = Math.max(...[0, 1].map((v) => d.go[name](Object.fromEntries(Object.keys(e.p).map((k) => [k, v])))), 1.6) * 0.02 + 1e-6; let was = at(-3); for (let s = -2.98; s < 5; s += 0.02) { const n = at(s); assert.ok(Math.abs(n - was) <= most, `${id} ${name} leaps at ${s}`); was = n; } near(at(1.3), at(1.3), 0);
    const still = E.make(id); near(E.gone(still, 7, 7, hear)[name], d.go[name](still.p) * 7, 1e-9); }
  // turned all the way down and brought up by a marker or the music it still counts as there
  const g = E.make('glitch'); g.strength = 0; const l = { ...E.emptyLook(), fx: [g] }; assert.equal(E.chain(l).length, 0); F.setMod(g, 'strength', { src: 'beat', by: 1, slow: false }); assert.equal(E.chain(l).length, 1); near(E.settle(g, 0, 0, hear).strength, 1, 1e-9);
  // for another place: as it is now, still following the music
  F.setKeys(g, 'amount', [[0, 0], [2, 1]]); F.setKeys(l, 'amount', [[0, 1], [2, 0]]); const s = E.still(l, 1); near(s.fx[0].p.amount, 0.5, 1e-9); near(s.amount, 0.5, 1e-9); assert.equal(s.keys || s.fx[0].keys, undefined); assert.ok(s.fx[0].mod.strength && g.keys.amount);
  // the markers stay where they are in the music when a clip is cut, trimmed (also when dragged back), lifted, trimmed as a layer and put back, at any speed
  const p = make(['a', 'b', 'a']); p.cuts = [6, 12, 18]; p.snap = 'off'; const look = E.cleanLook({ fx: [g] }); look.fx[0].strength = 1; F.setKeys(look.fx[0], 'amount', [[1, 0], [5, 1]]); p.clips[1].look = look; p.clips[1].in = 1; p.clips[1].speed = { smooth: true, points: [{ b: 0, v: 0.5 }, { b: 6, v: 1.2 }] };
  const see = (t) => { const o = p.over.find((q) => t >= q.start && t < q.end), i = p.cuts.findIndex((c) => t < c), c = o || p.clips[i]; return E.settle(c.look.fx[0], E.ownSecond(c, o ? o.start : T.clipStart(p, i), t), t, hear).p.amount; }, v = see(10.5);
  assert.ok(T.split(p, 9, 7)); near(see(10.5), v, 1e-9); near(see(8), 0.15625, 1e-9); p.ripple = 'off'; const base = T.edgeState(p), plain = JSON.stringify(p.clips); assert.ok(T.moveCut(p, 1, 9.7, { edge: 'both', step: 0, base })); assert.notEqual(p.clips[2].mark, base.marks[2]); near(see(10.5), v, 1e-9); assert.ok(T.moveCut(p, 1, 9.3, { edge: 'both', step: 0, base })); near(see(10.5), v, 1e-9); T.moveCut(p, 1, 9, { edge: 'both', step: 0, base }); assert.equal(JSON.stringify(p.clips), plain);
  assert.ok(T.moveCut(p, 1, 9.5, { edge: 'start', step: 0 })); near(see(10.5), v, 1e-9); const o = T.lift(p, 2, false); assert.ok(o); const d = 10.5 - 9.5; near(see(o.start + d), v, 1e-9); const s0 = o.start; T.trimOver(p, o, -1, s0 + 0.4, 0); near(see(s0 + d), v, 1e-9);
  const back = cleanProject(JSON.parse(JSON.stringify(p)), new Set(['a', 'b'])); assert.equal(back.over[0].mark, o.mark); assert.deepEqual(back.over[0].look, o.look);
  for (const kind of ['fx', 'text']) { const q = make(['a']); q.cuts = [12]; q.snap = 'off'; const x = T.newOver({ id: 9, kind, look: structuredClone(look) }); T.addOver(q, x, 2, 8); const at = (t) => { const y = q.over.find((z) => t >= z.start && t < z.end); return F.keyed(y.look.fx[0].keys.amount, E.ownSecond(y, y.start, t)); }, w = at(5.5); T.trimOver(q, x, -1, 3, 0); near(at(5.5), w, 1e-9); assert.ok(T.splitOver(q, x, 5, 10, 0)); near(at(5.5), w, 1e-9); }
});
test('the parts of a song are told apart, and followed smoothly', () => {
  const sr = 24000, an = new B.Analyser(6, sr), x = new Float32Array(sr * 6); for (let i = 0; i < x.length; i += 1) { const t = i / sr; x[i] = 0.4 * Math.sin(2 * Math.PI * (t % 3 < 1 ? 60 : t % 3 < 2 ? 1000 : 9000) * t); }
  an.push([x], 0); const { bands } = an.finish(), mean = (e, t) => e.slice(t * 100 + 20, t * 100 + 80).reduce((a, b) => a + b) / 60;
  ['bass', 'mid', 'high'].forEach((k, i) => { for (let j = 0; j < 3; j += 1) { const v = mean(bands[k], j); assert.ok(i === j ? v > 0.85 : v < 0.1, `${k} ${j} ${v}`); } });
  const e = new Float32Array(300); e.fill(1, 100, 200); const quick = B.followed(e, false), slow = B.followed(e, true); assert.ok(quick[104] > 0.9 && quick[215] < 0.4 && slow[110] < 0.4 && slow[215] > 0.7 && quick[99] === 0);
});
test('an effect on a part of the picture keeps its painted area', () => {
  const png = 'data:image/png;base64,AAAA', e = E.make('blowaway'); e.area = { png, box: [0.1, 0.2, 0.5, 0.6], more: 1 }; F.setKeys(e, 'gone', [[0, 0], [4, 1]]);
  const l = E.cleanLook(JSON.parse(JSON.stringify({ fx: [e, { ...E.make('intowall'), area: { png: 'javascript:1', box: [0, 0, 1, 1] } }, { ...E.make('glow'), area: { png, box: [0, 0, 1, 1] } }] })));
  assert.deepEqual(l.fx[0].area, { png, box: [0.1, 0.2, 0.5, 0.6] }); assert.ok(l.fx[0].keys.gone); assert.equal(l.fx[1].area, undefined, 'only a small picture is kept'); assert.equal(l.fx[2].area, undefined, 'only where it is used');
  for (const id of ['blowaway', 'intowall']) { const d = E.defOf(id); assert.ok(d.area && d.before && d.params.gone && d.params.dir && d.params.far, id); assert.ok(!/[^\x00-\x7f]/.test(d.glsl + d.before), 'plain letters in the shader'); }
});
test('several filters on one look, in order', () => {
  const l = E.emptyLook(); E.setFilters(l, [E.make('vhs'), E.make('tv50'), E.make('cctv')]); assert.deepEqual(E.filtersOf(l).map((e) => e.id), ['vhs', 'tv50', 'cctv']); assert.deepEqual(E.parts(l).map((e) => e.id), ['vhs', 'tv50', 'cctv']);
  const back = E.cleanLook(JSON.parse(JSON.stringify({ ...l, more: [...l.more, { id: 'vhs' }, { id: 'glitch' }, null] }))); assert.deepEqual(E.filtersOf(back).map((e) => e.id), ['vhs', 'tv50', 'cctv'], 'the same filter twice, or an effect among them, is left out');
  E.setFilters(l, [l.more[0]]); assert.equal(l.filter.id, 'tv50'); assert.equal(l.more, undefined); E.setFilters(l, []); assert.equal(l.filter, null); assert.ok(E.isEmpty(l));
  assert.equal(E.cleanLook({ more: [{ id: 'vhs' }] }).more, undefined, 'no first filter, no more');
});
test('a copy of a clip put in elsewhere leaves the clip where it is', () => {
  const p = make(['a', 'b', 'a']); p.cuts = [4, 8, 12]; p.ripple = 'off'; const ids = () => p.clips.map((c) => c.id);
  const first = p.clips[0].id, h = T.moveBetween(p, 0, 1, 77); assert.equal(h, 2); assert.equal(p.clips.length, 4); assert.equal(p.clips[0].id, first); assert.equal(p.clips[2].id, 77); assert.equal(p.clips[2].asset, p.clips[0].asset); assert.equal(p.cuts[3], 16);
  const k = T.moveInto(p, 1, 30, 18, 78); assert.equal(k, 4); assert.equal(ids().length, 5); assert.equal(p.clips[4].id, 78); near(T.clipStart(p, 4), 18, 1e-6); assert.equal(p.trans.length, 4);
});
test('the cinema filters are all there, each under a name and a number of its own', async () => {
  const { films } = await import('../js/effects-film.js'), mine = films(''), ids = Object.keys(mine); assert.equal(ids.length, 16);
  for (const id of ids) { const d = E.defOf(id); assert.equal(d.name, mine[id].name, id + ': another effect has this number'); assert.ok(['Cinema', 'Film stock'].includes(d.group) && d.kind === 'filter' && d.hint && Object.keys(d.params).length === 4, id); assert.ok(!/[^\x00-\x7f]/.test(d.glsl), 'plain letters in the shader'); assert.equal(Object.values(E.EFFECTS).filter((e) => e.name === d.name).length, 1, d.name); }
  for (const id of ['blinds', 'beams', 'wetglass', 'rings', 'arcs', 'steam']) assert.equal(E.EFFECTS[id], undefined, id + ' was taken out');
});
test('output sizes', () => { assert.deepEqual(T.outputSize('9:16', 1080), { w: 1080, h: 1920 }); assert.deepEqual(T.outputSize('16:9', 720), { w: 1280, h: 720 }); assert.deepEqual(T.outputSize('4:5', 1080), { w: 1080, h: 1350 }); });
console.log(`\n${n} checks passed`);
