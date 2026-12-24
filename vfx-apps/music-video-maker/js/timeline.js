/* The timeline, as pure functions: the beat grid, snapping, and which clip shows what at time t.
   Everything is in seconds of the finished video. Song time = video time + song.start. */

export const MIN_CLIP = 0.2;

export function newProject() {
  return {
    canvas: '9:16', fit: 'fill',
    clips: [],            // { id, asset, in, len, look }  in = seconds into the source where the clip begins, len = the source's length
    cuts: [],             // cuts[i] = the time clip i ends (the last one ends the video)
    trans: [],            // trans[i] = { type, beats, lock }: how clip i gives way to clip i + 1; type 'cut' = at once
    ripple: 'off',        // moving a cut: off = only that border (roll) | bars = all after follow, in whole bars | free
    snap: 'auto',         // auto = the finest lines the zoom shows | beat | bar | hit | off
    triplets: false,
    /* offset = song second of beat 0; barShift = the beat where bar 0 begins; start = song second where the
       video begins. meters: from which bar each time signature holds; the first also holds before it.
       A beat is always a quarter note, so a bar of 7/8 is 3.5 beats. */
    song: { bpm: 120, offset: 0, barShift: 0, start: 0, hits: [], meters: [{ bar: 0, num: 4, den: 4 }] },
    look: { colour: null, filter: null, fx: [], amount: 1 }   // of the whole video, on top of the clips' own
  };
}
export const newTransition = () => ({ type: 'crossfade', beats: 1 });
export const transitionAt = (p, i) => p.trans[i] || { type: 'cut', beats: 0 };

export const period = (song) => 60 / song.bpm;
export const beatTime = (song, k) => song.offset + k * period(song) - song.start;
export const beatAt = (song, t) => (t + song.start - song.offset) / period(song);

export const barBeats = (m) => m.num * 4 / m.den;
/* The bar that beat b (any number, not only whole) lies in: its number, first beat, length and signature. */
export function barAt(song, b) {
  const ms = song.meters;
  let at = song.barShift;
  for (let i = 0; ; i += 1) {
    const m = ms[i], len = barBeats(m), next = ms[i + 1];
    const end = next ? at + (next.bar - m.bar) * len : Infinity;
    if (b < end - 1e-6) { const k = Math.floor((b - at) / len + 1e-6); return { n: m.bar + k, start: at + k * len, len, num: m.num, den: m.den, section: i }; }
    at = end;
  }
}
/* The beat where bar n begins. */
export function barStart(song, n) {
  let at = song.barShift, i = 0;
  const ms = song.meters;
  while (ms[i + 1] && n >= ms[i + 1].bar) { at += (ms[i + 1].bar - ms[i].bar) * barBeats(ms[i]); i += 1; }
  return at + (n - ms[i].bar) * barBeats(ms[i]);
}
/* A time signature from bar n and on: until the next change, or to the end. */
export function setMeter(song, n, num, den) {
  n = Math.max(0, n);
  const ms = song.meters, i = ms.findIndex((m) => m.bar === n);
  if (i >= 0) Object.assign(ms[i], { num, den }); else { ms.push({ bar: n, num, den }); ms.sort((a, b) => a.bar - b.bar); }
  song.meters = ms.filter((m, k) => k === 0 || m.num !== ms[k - 1].num || m.den !== ms[k - 1].den);
}

/* Let bar 0 be the first whole bar of the song, whatever was done to the beat. */
export function firstBar(song) {
  const len = barBeats(song.meters[0]), at = (k) => song.offset + k * period(song);
  while (at(song.barShift - len) >= -1e-6) song.barShift -= len;
  while (at(song.barShift) < -1e-6) song.barShift += len;
}
/* The bar the video begins on, and beginning on another. */
export const startBar = (song) => barAt(song, (song.start - song.offset) / period(song) + 1e-3).n;
export function startAtBar(song, n) { song.start = Math.max(0, song.offset + barStart(song, Math.max(0, n)) * period(song)); }
/* The next place to count from beat b and on: a quarter in 4/4, an eighth in 7/8. */
export function nextCount(song, b) {
  const bar = barAt(song, b), u = 4 / bar.den, k = Math.ceil((b - bar.start) / u - 1e-3) * u;
  return k >= bar.len - 1e-3 ? { at: bar.start + bar.len, bar: true } : { at: bar.start + k, bar: k < 1e-3 };
}
/* Where in the music time t is, as one counts it: bar 5, count 3.25. */
export function place(song, t) {
  const b = beatAt(song, t), bar = barAt(song, b);
  return { bar: bar.n - barAt(song, beatAt(song, 0) + 1e-3).n + 1, count: Math.max(0, b - bar.start) * bar.den / 4 + 1 };
}

/* The finest grid that can be told apart at this zoom (pixels a second), in beats; 0 = whole bars only. */
export function gridStep(song, zoom, triplets, room = 13) {
  const px = period(song) * zoom;
  const steps = triplets ? [1 / 12, 1 / 6, 1 / 3, 1] : [1 / 8, 1 / 4, 1 / 2, 1];
  return steps.find((s) => px * s >= room) || 0;
}

function lowerBound(a, x) {
  let lo = 0, hi = a.length;
  while (lo < hi) { const m = (lo + hi) >> 1; if (a[m] < x) lo = m + 1; else hi = m; }
  return lo;
}

/* The nearest place on the grid. dir -1 or 1: the nearest that is not later or not earlier. */
export function snapTime(song, t, mode, step = 1, dir = 0) {
  if (mode === 'off') return Math.max(0, t);
  let a, b;
  if (mode === 'hit' && song.hits.length) {
    const s = t + song.start, i = lowerBound(song.hits, s + 1e-6);
    a = song.hits[i - 1]; b = song.hits[i];
    a = a === undefined ? -Infinity : a - song.start; b = b === undefined ? Infinity : b - song.start;
  } else {
    const at = beatAt(song, t), bar = barAt(song, at);
    const u = mode === 'bar' ? bar.len : mode === 'beat' ? 4 / bar.den : step || bar.len;
    const k = Math.floor((at - bar.start) / u + 1e-6);
    a = beatTime(song, bar.start + k * u); b = beatTime(song, bar.start + Math.min((k + 1) * u, bar.len));
  }
  if (a < -1e-6) return Math.max(0, dir < 0 ? 0 : b === Infinity ? t : b);
  if (Math.abs(a - t) < 1e-6) return Math.max(0, a);
  if (dir < 0 || b === Infinity) return Math.max(0, a);
  if (dir > 0) return b;
  return Math.max(0, t - a <= b - t ? a : b);
}

export const clipStart = (p, i) => (i === 0 ? 0 : p.cuts[i - 1]);
export const duration = (p) => (p.cuts.length ? p.cuts[p.cuts.length - 1] : 0);

/* Length of the transition into clip i. It ends exactly on the cut, so the new picture is fully
   there when the beat hits. Never longer than the clip it eats into, nor than half of what the incoming clip has. */
export function fadeInto(p, i) {
  if (i <= 0 || i >= p.clips.length) return 0;
  const { type, beats } = transitionAt(p, i - 1);
  if (type === 'cut') return 0;
  return Math.max(0, Math.min(beats * period(p.song), (p.cuts[i - 1] - clipStart(p, i - 1)) * 0.9, room(p, i) * 0.5));
}

/* The source second clip i shows at time t. Its in-point is the first picture seen, which is where
   the transition begins, not where the cut is. */
export function sourceTime(p, i, t) {
  return p.clips[i].in + Math.max(0, t - (clipStart(p, i) - fadeInto(p, i)));
}

/* What to draw at time t: one layer, or two and how far the transition has come (x, 0..1). */
export function layersAt(p, t) {
  const n = p.clips.length;
  if (!n) return { layers: [], x: 0 };
  let i = 0;
  while (i < n - 1 && t >= p.cuts[i]) i += 1;
  const layers = [{ clip: i, src: sourceTime(p, i, t) }];
  const d = fadeInto(p, i + 1);
  if (d > 0 && t > p.cuts[i] - d) {
    const x = (t - (p.cuts[i] - d)) / d;
    layers.push({ clip: i + 1, src: sourceTime(p, i + 1, t) });
    return { layers, x };
  }
  return { layers, x: 0 };
}

const room = (p, i) => p.clips[i].len - p.clips[i].in;

/* Does clip i have room for itself with these cuts? 0 = yes, 1 = too short, 2 = not enough footage */
function trouble(p, i) {
  const n = p.cuts[i] - clipStart(p, i);
  return n < MIN_CLIP - 1e-6 ? 1 : n + fadeInto(p, i) > room(p, i) + 1e-6 ? 2 : 0;
}

/* Move everything after cut i by `by` seconds, as far as the next locked cut; the clip before the lock takes up the change. */
function shiftAfter(p, i, by) {
  let k = i + 1;
  for (; k < p.cuts.length && !(p.trans[k] && p.trans[k].lock); k += 1) p.cuts[k] += by;
  return Math.min(k, p.cuts.length - 1); // the last clip touched
}

/* Move cut i towards t. o: { step (grid), ripple (instead of the project's own), why (gets the reason if it cannot go there) }
   Roll: takes from one clip and gives to the next. Ripple: the clip changes length and what follows moves along. */
export function moveCut(p, i, t, o = {}) {
  const was = p.cuts.slice(), ripple = o.ripple || p.ripple, last = i === p.clips.length - 1, song = p.song;
  if (!last && p.trans[i].lock) { o.why = 'This cut is locked'; return false; }
  const attempt = (to) => {
    p.cuts = was.slice(); p.cuts[i] = to;
    let end = last ? i : i + 1;
    if (!last && ripple !== 'off') end = shiftAfter(p, i, to - was[i]);
    for (let k = i; k <= end; k += 1) { const x = trouble(p, k); if (x) { o.why = x === 2 ? `Clip ${k + 1} has no more footage` : `Clip ${k + 1} cannot be shorter`; p.cuts = was.slice(); return false; } }
    return true;
  };
  let to;
  if (!last && ripple === 'bars') {
    // the same place in another bar, so what lay on a first beat still does
    const from = barAt(song, beatAt(song, was[i])), at = beatAt(song, was[i]) - from.start;
    const n = from.n + Math.round((beatAt(song, t) - beatAt(song, was[i])) / from.len);
    to = beatTime(song, barStart(song, n) + at);
  } else to = snapTime(song, t, p.snap, o.step);
  if (Math.abs(to - was[i]) < 1e-9) return false;
  if (attempt(to)) return true;
  if (!last && ripple === 'bars') return false;
  // Not that far, then: as far as it will go, a grid line at a time.
  const back = to > was[i] ? -1 : 1, why = o.why;
  for (let n = 0; n < 400; n += 1) {
    const next = p.snap === 'off' ? to + back * 0.02 : snapTime(song, to + back * 0.002, p.snap, o.step, back);
    if ((next - was[i]) * -back <= 1e-6 || Math.abs(next - to) < 1e-9) break;
    to = next;
    if (attempt(to)) { o.why = why; return true; }
  }
  o.why = why; p.cuts = was;
  return false;
}

/* Take clip i away. With ripple the rest closes up, if it can; otherwise the next clip fills the place. */
export function removeClip(p, i) {
  const n = p.cuts[i] - clipStart(p, i), last = i === p.clips.length - 1, first = i === 0;
  const drop = () => { p.clips.splice(i, 1); p.cuts.splice(i, 1); if (p.trans.length) p.trans.splice(first ? 0 : last ? i - 1 : i, 1); };
  drop();
  if (last || !p.clips.length) return;
  if (p.ripple !== 'off') {
    const was = p.cuts.slice(), end = shiftAfter(p, i - 1, -n);
    let ok = true;
    for (let k = i; k <= end; k += 1) if (trouble(p, k)) ok = false;
    if (ok) return;
    p.cuts = was;
  }
  settle(p);
}

/* Clip i once more, right after itself. False when a locked cut leaves no room for it. */
export function duplicate(p, i, id) {
  const was = [p.clips.slice(), p.cuts.slice(), p.trans.slice()], n = p.cuts[i] - clipStart(p, i);
  p.clips.splice(i + 1, 0, { ...structuredClone(p.clips[i]), id });
  p.cuts.splice(i + 1, 0, p.cuts[i] + n);
  p.trans.splice(i, 0, { type: 'cut', beats: 1 });
  // a lock on the clip's own end stays on that cut, which now ends the copy
  const pinned = p.trans[i + 1] && p.trans[i + 1].lock, end = shiftAfter(p, i + 1, n);
  let ok = !pinned;
  for (let k = i + 1; k <= end; k += 1) if (trouble(p, k)) ok = false;
  if (!ok) [p.clips, p.cuts, p.trans] = was;
  return ok;
}

/* Split clip i at time t, on the grid. The picture runs on through the new cut as if nothing happened.
   Returns false when there is no room for it. */
export function split(p, t, id, step) {
  const at = snapTime(p.song, t, p.snap, step), i = p.cuts.findIndex((c) => at < c);
  if (i < 0 || at < clipStart(p, i) + MIN_CLIP || at > p.cuts[i] - MIN_CLIP) return false;
  const c = p.clips[i];
  p.clips.splice(i + 1, 0, { ...structuredClone(c), id, in: sourceTime(p, i, at) });
  p.cuts.splice(i, 0, at);
  p.trans.splice(i, 0, { type: 'cut', beats: 1 });
  return i + 1;
}

/* How far into its material a clip may begin and still fill its place. */
export const maxIn = (p, i) => Math.max(0, p.clips[i].len - (p.cuts[i] - clipStart(p, i) + fadeInto(p, i)));
/* Slide the footage under a clip that stays where it is and as long as it is. */
export function slip(p, i, to) { p.clips[i].in = Math.max(0, Math.min(to, maxIn(p, i))); }

/* Put a clip at the end, at its own length, ending on the last beat it reaches. */
export function append(p, clip) {
  if (p.clips.length) p.trans.push(newTransition());
  p.clips.push(clip);
  const i = p.clips.length - 1, start = clipStart(p, i), have = start - fadeInto(p, i) + room(p, i);
  const b = snapTime(p.song, have, 'beat', 1, -1);
  p.cuts[i] = b >= start + MIN_CLIP ? b : have;
}

/* A cut every `beats` beats, from the first bar. Only the example material uses it. */
export function arrange(p, beats) {
  let start = 0, k = barStart(p.song, barAt(p.song, beatAt(p.song, 0) + 1e-3).n);
  for (let i = 0; i < p.clips.length; i += 1) {
    const have = start - fadeInto(p, i) + room(p, i);
    let next = k + beats;
    while (next > k + 1 && beatTime(p.song, next) > have + 1e-6) next -= 1;
    p.cuts[i] = Math.min(beatTime(p.song, next), Math.max(have, start + MIN_CLIP));
    start = p.cuts[i]; k = next;
  }
  p.cuts.length = p.clips.length;
}

/* A new song: every cut to its nearest beat. */
export function ontoBeats(p) {
  let start = 0;
  p.cuts = p.cuts.map((c) => { let t = snapTime(p.song, c, 'beat'); if (t < start + MIN_CLIP) t = snapTime(p.song, start + MIN_CLIP, 'beat', 1, 1); start = t; return t; });
  settle(p);
}

/* After a change of transition, order or in-point: pull in any clip that would run past its
   material. Cuts that are fine stay exactly where they were put. */
export function settle(p) {
  p.cuts.length = Math.min(p.cuts.length, p.clips.length);
  for (let i = 0; i < p.clips.length; i += 1) {
    const start = clipStart(p, i), have = start - fadeInto(p, i) + room(p, i);
    let t = p.cuts[i] ?? start + 2;
    if (t < start + MIN_CLIP - 1e-9) t = start + Math.max(MIN_CLIP, period(p.song));
    if (t > have + 1e-6) {
      const b = snapTime(p.song, have, 'beat', 1, -1); // the last beat it can reach
      t = p.snap !== 'off' && b >= start + MIN_CLIP ? b : have;
    }
    p.cuts[i] = t;
  }
}

/* Change the beat grid without moving any cut off its beat. The video begins on a bar, so a cut is
   simply so many beats in. */
export function keepBeats(p, change) {
  const beats = p.cuts.map((c) => c / period(p.song));
  change();
  p.cuts = beats.map((b) => b * period(p.song));
  settle(p);
}

/* Let the transition over cut i begin at t. Free when snapping is off; no length at all makes it a hard cut. */
export function dragFade(p, i, t, step) {
  const tr = p.trans[i], from = p.snap === 'off' ? t : snapTime(p.song, t, p.snap, step), beats = Math.max(0, Math.min(16, (p.cuts[i] - from) / period(p.song)));
  const b = beats * period(p.song) < 0.04 ? 0 : Math.round(beats * 1e6) / 1e6;
  if (tr.type === 'cut' ? !b : Math.abs(b - tr.beats) < 1e-6) return false;
  if (b) { if (tr.type === 'cut') tr.type = 'crossfade'; tr.beats = b; } else tr.type = 'cut';
  settle(p);
  return true;
}

/* 1 on the event, dying away after it; what makes an effect kick with the music. */
export function pulseAt(song, t, mode) {
  if (!mode || mode === 'off') return 0;
  let since;
  if (mode === 'hit') {
    const i = lowerBound(song.hits, t + song.start + 1e-6) - 1;
    if (i < 0) return 0;
    since = t + song.start - song.hits[i];
  } else {
    const b = beatAt(song, t) + 1e-6;
    const bar = barAt(song, b), u = 4 / bar.den, k = mode === 'bar' ? bar.start : bar.start + Math.floor((b - bar.start) / u) * u;
    since = t - beatTime(song, k);
  }
  return Math.exp(-Math.max(0, since) / 0.13);
}

export function outputSize(canvas, short) {
  const [a, b] = canvas.split(':').map(Number);
  const long = Math.round(short * Math.max(a, b) / Math.min(a, b) / 2) * 2;
  return a >= b ? { w: long, h: short } : { w: short, h: long };
}
