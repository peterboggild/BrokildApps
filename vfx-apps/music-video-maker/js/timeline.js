/* The timeline, as pure functions: the beat grid, snapping, and which clip shows what at time t.
   Everything is in seconds of the finished video. Song time = video time + song.start. */

import { travel, reach, reachBack, shiftCurve } from './speed.js';

export const MIN_CLIP = 0.2;

export function newProject() {
  return {
    canvas: '9:16', fit: 'fill',
    clips: [],            // { id, asset, in, len, look, gap, speed }  speed: see speed.js  gap = seconds of nothing before it (absent = none), in = seconds into the source where the clip begins, len = the source's length
    cuts: [],             // cuts[i] = the time clip i ends (the last one ends the video)
    trans: [],            // trans[i] = { type, beats, lock }: how clip i gives way to clip i + 1; type 'cut' = at once
    /* layers over the clips: { id, kind: video|photo|fractal|text|fx (a look for all that lies below it), asset, in, len, look, text, lane (0 lies lowest), start, end,
       x, y (centre, parts of the canvas from its middle, y downwards), scale, turn (degrees), opacity, blend,
       fadeIn, fadeOut (beats), clear (true = the look of the whole video does not touch it) } */
    over: [],
    ripple: 'off',        // moving a cut: off = only that border (roll) | bars = all after follow, in whole bars | free
    snap: 'auto',         // auto = the finest lines the zoom shows | beat | bar | hit | off
    triplets: false,
    /* offset = song second of beat 0; barShift = the beat where bar 0 begins; start = song second where the
       video begins. meters: from which bar each time signature holds; the first also holds before it.
       A beat is always a quarter note, so a bar of 7/8 is 3.5 beats. */
    song: { bpm: 120, offset: 0, barShift: 0, start: 0, hits: [], meters: [{ bar: 0, num: 4, den: 4 }] },
    look: { colour: null, filter: null, fx: [], amount: 1 },  // of the whole video, on top of the clips' own
    finish: null          // a colour (js/effects.js) over everything, last of all; its markers are in the video's own seconds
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

/* Photos on an iPhone hands clips over under made-up names such as 149EA309-2C3C-4250-BD83-96D08238D0F1.mov. */
export const niceName = (n) => (/^[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f-]{12,}/i.test(n) ? 'clip' : n);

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

/* Every clip has a beginning and an end of its own; between two there may be nothing. */
export const gapOf = (p, i) => (p.clips[i] && p.clips[i].gap) || 0;
export const setGap = (p, i, g) => { if (g > 1e-6) p.clips[i].gap = g; else delete p.clips[i].gap; };
export const clipStart = (p, i) => (i <= 0 ? 0 : p.cuts[i - 1]) + gapOf(p, i);
export const duration = (p) => (p.cuts.length ? p.cuts[p.cuts.length - 1] : 0);

/* Length of the transition into clip i. It ends exactly on the cut, so the new picture is fully
   there when the beat hits. Never longer than the clip it eats into, nor than half of what the incoming clip has. */
export function fadeInto(p, i) {
  if (i <= 0 || i >= p.clips.length || gapOf(p, i)) return 0;
  const { type, beats } = transitionAt(p, i - 1);
  if (type === 'cut') return 0;
  const n = Math.min(beats * period(p.song), (p.cuts[i - 1] - clipStart(p, i - 1)) * 0.9), c = p.clips[i];
  return Math.max(0, Math.min(n, c.speed ? -reachBack(c, period(p.song), 0, room(p, i) * 0.5) : room(p, i) * 0.5));
}

/* The source second clip i shows at time t. Its in-point is the first picture seen, which is where
   the transition begins, not where the cut is. */
export function sourceTime(p, i, t) {
  const s = clipStart(p, i), f = -fadeInto(p, i);
  return p.clips[i].in + travel(p.clips[i], period(p.song), f, Math.max(f, t - s));
}

/* The same for a layer. */
export const overSource = (p, o, t) => o.in + travel(o, period(p.song), 0, Math.max(0, t - o.start));

/* Where a main clip's picture lies in the frame, on top of how it is fitted: x and y as parts of the frame, turn in degrees.
   Only written down when it is not the ordinary one. */
// c may be gone: a clip can be deleted while its picture is on the way
export const placeOf = (c) => (c && c.place) || { x: 0, y: 0, scale: 1, turn: 0 };
export function setPlace(c, { x, y, scale, turn }) { if (Math.abs(x) + Math.abs(y) + Math.abs(turn) < 1e-6 && Math.abs(scale - 1) < 1e-6) delete c.place; else c.place = { x, y, scale, turn }; }

/* How far a photo that moves slowly has been enlarged at time t. */
export function zoomAt(p, i, t) {
  const { move } = p.clips[i], a = clipStart(p, i) - fadeInto(p, i), x = Math.max(0, Math.min(1, (t - a) / (p.cuts[i] - a)));
  return move === 'in' ? 1 + 0.18 * x : move === 'out' ? 1.18 - 0.18 * x : 1;
}

/* What to draw at time t: one layer, or two and how far the transition has come (x, 0..1). */
export function layersAt(p, t) {
  const n = p.clips.length;
  if (!n) return { layers: [], x: 0, over: [] };
  const over = overAt(p, t);
  let i = 0;
  while (i < n - 1 && t >= p.cuts[i]) i += 1;
  if (t < clipStart(p, i)) return { layers: [], x: 0, over };
  const layers = [{ clip: i, src: sourceTime(p, i, t) }];
  const d = fadeInto(p, i + 1);
  if (d > 0 && t > p.cuts[i] - d) {
    const x = (t - (p.cuts[i] - d)) / d;
    layers.push({ clip: i + 1, src: sourceTime(p, i + 1, t) });
    return { layers, x, over };
  }
  return { layers, x: 0, over };
}

// ---------- layers over the clips ----------
export const LANES = 8; // the most there can be; the timeline shows as many as are wanted
/* A photo has no beginning: it starts in the middle of a million seconds, so either edge can be dragged as far as one likes. */
export const PHOTO = { in: 5e5, len: 1e6 };
const asClip = (o) => ({ id: o.id, asset: o.asset, ...(o.fractal ? { fractal: o.fractal } : {}), ...(o.kind === 'photo' ? PHOTO : { in: o.in, len: o.len }), look: o.look, ...(o.mark ? { mark: o.mark } : {}), ...(o.speed ? { speed: o.speed } : {}), ...(o.sound ? { sound: true } : {}), ...(o.level === undefined ? {} : { level: o.level }) });
/* How loud a clip is heard. Its own sound is off until it is turned on; the level is remembered while it is off. */
export const LOUDEST = 2;
export const volOf = (c) => (c.sound ? c.level ?? 1 : 0);
export const songVol = (p) => (p.songOff ? 0 : p.songLevel ?? 1);
export const newOver = (o) => ({ asset: null, in: 0, len: 1e6, look: null, x: 0, y: 0, scale: 1, turn: 0, opacity: 1, blend: 'normal', fadeIn: 0, fadeOut: 0, clear: false, ...o });
/* What is seen over the clips at time t, lowest first: how solid it is, and its source second. */
export function overAt(p, t) {
  const T = period(p.song);
  return p.over.filter((o) => t >= o.start && t < o.end).sort((a, b) => a.lane - b.lane).map((o) => {
    const a = o.fadeIn ? Math.min(1, (t - o.start) / (o.fadeIn * T)) : 1, b = o.fadeOut ? Math.min(1, (o.end - t) / (o.fadeOut * T)) : 1;
    return { item: o, src: overSource(p, o, t), alpha: o.opacity * Math.min(a, b) };
  });
}
export const laneFree = (p, lane, from, to, but) => !p.over.some((o) => o.id !== but && o.lane === lane && o.start < to - 1e-6 && o.end > from + 1e-6);
/* Lay a new one at t for n seconds, on the lowest lane with room. False when every lane is taken there. */
export function addOver(p, o, t, n) {
  const end = duration(p), long = Math.min(n, reach(o, period(p.song), 0, o.len - o.in), Math.max(MIN_CLIP, end));
  const start = Math.max(0, Math.min(t, end - Math.min(long, 1)));
  const to = Math.min(start + long, Math.max(end, start + MIN_CLIP));
  // an effect covers what is below it, so it goes above what is there already; anything else as low as there is room
  const top = o.kind === 'fx' ? Math.max(-1, ...p.over.filter((x) => x !== o && x.start < to - 1e-6 && x.end > start + 1e-6).map((x) => x.lane)) + 1 : 0;
  for (const lane of Array.from({ length: LANES }, (_, i) => (i + top) % LANES)) if (laneFree(p, lane, start, to, o.id)) { p.over.push(Object.assign(o, { lane, start, end: to })); return true; }
  return false;
}
/* Move it, keeping its length. It never lies on top of another in its own lane. */
export function moveOver(p, o, start, lane, step) {
  const n = o.end - o.start, last = Math.max(0, duration(p) - MIN_CLIP), s = Math.min(snapTime(p.song, Math.max(0, start), p.snap, step), last);
  const l = Math.max(0, Math.min(LANES - 1, lane));
  if ((s === o.start && l === o.lane)) return false;
  if (laneFree(p, l, s, s + n, o.id)) { o.start = s; o.end = s + n; o.lane = l; return true; }
  if (l !== o.lane && laneFree(p, l, o.start, o.end, o.id)) { o.lane = l; return true; }
  return false;
}
/* Drag its beginning (side -1) or end (1). The footage stays where it is in the music. */
export function trimOver(p, o, side, t, step) {
  const at = snapTime(p.song, Math.max(0, t), p.snap, step), same = p.over.filter((x) => x.lane === o.lane && x !== o), film = o.kind === 'video' || o.kind === 'fractal', T = period(p.song);
  if (side < 0) {
    const low = Math.max(0, film ? o.start + reachBack(o, T, 0, o.in) : 0, ...same.filter((x) => x.end <= o.start + 1e-6).map((x) => x.end)), s = Math.max(low, Math.min(at, o.end - MIN_CLIP));
    if (Math.abs(s - o.start) < 1e-9) return false;
    if (film) o.in = Math.max(0, o.in + travel(o, T, 0, s - o.start));
    shiftCurve(o, T, s - o.start);
    o.start = s;
  } else {
    const high = Math.min(o.start + reach(o, T, 0, o.len - o.in), ...same.filter((x) => x.start >= o.end - 1e-6).map((x) => x.start)), e = Math.min(high, Math.max(at, o.start + MIN_CLIP));
    if (Math.abs(e - o.end) < 1e-9) return false;
    o.end = e;
  }
  return true;
}
export function splitOver(p, o, t, id, step) {
  const at = snapTime(p.song, t, p.snap, step);
  if (at < o.start + MIN_CLIP || at > o.end - MIN_CLIP) return false;
  const b = { ...structuredClone(o), id, start: at, in: ['video', 'fractal'].includes(o.kind) ? overSource(p, o, at) : 0, fadeIn: 0 };
  shiftCurve(b, period(p.song), at - o.start);
  o.end = at; o.fadeOut = 0; p.over.push(b);
  return true;
}
/* Take main clip i up over the others. What it leaves is filled as when a clip is deleted. */
export function lift(p, i, photo) {
  if (p.clips.length < 2) return null;
  const { gap, ...c } = p.clips[i], start = clipStart(p, i), end = p.cuts[i], { move, place: at, ...rest } = c, o = newOver({ ...rest, ...(at || {}), ...(photo ? c.fractal ? { kind: 'fractal', in: sourceTime(p, i, start) } : { kind: 'photo', in: 0 } : { kind: 'video', in: sourceTime(p, i, start) }) });
  const was = keepAll(p);
  removeClip(p, i);
  if (addOver(p, o, start, end - start)) return o;
  was();
  return null;
}
/* Put a layer in among the main clips: into the gap it is let go over, or else at the cut nearest to t, and then
   everything after moves along. A gap too short for it is filled from the clip's own beginning: the rest of the
   footage is still there, to slip to. */
export function lower(p, o, t) {
  if (!o.asset) return false; // a text or an effect is no clip
  const back = keepAll(p), hole = p.clips.findIndex((c, i) => gapOf(p, i) >= MIN_CLIP - 1e-6 && t < clipStart(p, i) && t >= clipStart(p, i) - gapOf(p, i)), n = hole >= 0 ? Math.min(o.end - o.start, gapOf(p, hole)) : o.end - o.start;
  if (hole >= 0) {
    const to = clipStart(p, hole), from = to - gapOf(p, hole), at = Math.max(from, Math.min(o.start, to - n));
    setGap(p, hole, to - at - n);
    p.clips.splice(hole, 0, asClip(o));
    setGap(p, hole, at - from); p.cuts.splice(hole, 0, at + n);
    p.trans.splice(hole, 0, { type: 'cut', beats: 1 });
    if (hole > 0) p.trans[hole - 1] = { ...p.trans[hole - 1], type: 'cut' };
    p.over = p.over.filter((x) => x !== o);
    return hole;
  }
  const edges = [0, ...p.cuts];
  const j = edges.reduce((b, e, k) => (Math.abs(e - t) < Math.abs(edges[b] - t) ? k : b), 0);
  const locked = j > 0 && p.trans[j - 1] && p.trans[j - 1].lock;
  p.clips.splice(j, 0, asClip(o));
  p.cuts.splice(j, 0, edges[j] + n);
  p.trans.splice(Math.min(j, p.trans.length), 0, { type: 'cut', beats: 1 });
  // the way into it is a hard cut, or it would need footage from before its beginning
  if (j > 0) p.trans[j - 1] = { ...p.trans[j - 1], type: 'cut', lock: locked };
  const end = j === p.clips.length - 1 ? j : shiftAfter(p, j, n);
  for (let k = j; k <= end; k += 1) if (trouble(p, k)) { back(); return false; }
  p.over = p.over.filter((x) => x !== o);
  return j;
}

/* Gives back a way to undo what follows. */
function keepAll(p) { const c = p.clips.map((x) => ({ ...x })), all = p.clips.slice(), cuts = p.cuts.slice(), trans = p.trans.slice(); return () => { all.forEach((x, i) => { delete x.gap; delete x.mark; Object.assign(x, c[i]); }); p.clips = all; p.cuts = cuts; p.trans = trans; }; }

const room = (p, i) => p.clips[i].len - p.clips[i].in;

/* Does clip i have room for itself with these cuts? 0 = yes, 1 = too short, 2 = not enough footage */
function trouble(p, i) {
  const n = p.cuts[i] - clipStart(p, i);
  return n < MIN_CLIP - 1e-6 ? 1 : travel(p.clips[i], period(p.song), -fadeInto(p, i), n) > room(p, i) + 1e-6 ? 2 : 0;
}
/* The transition into a clip was f0 long and is now f1: the picture on its first beat stays the same. */
const refade = (p, c, f0, f1) => { c.in = Math.max(0, c.in + travel(c, period(p.song), -f0, -f1)); };
/* How late clip i can last with the footage it has. */
const lasts = (p, i) => clipStart(p, i) + reach(p.clips[i], period(p.song), -fadeInto(p, i), room(p, i));

/* Move everything after cut i by `by` seconds, as far as the next locked cut; the clip before the lock takes up the change. */
function shiftAfter(p, i, by) {
  let k = i + 1;
  for (; k < p.cuts.length && !(p.trans[k] && p.trans[k].lock); k += 1) p.cuts[k] += by;
  return Math.min(k, p.cuts.length - 1); // the last clip touched
}

/* What a drag of an edge needs to start from, so that dragging back brings everything back. */
export const edgeState = (p) => ({ cuts: p.cuts.slice(), ins: p.clips.map((c) => c.in), speeds: p.clips.map((c) => c.speed), marks: p.clips.map((c) => c.mark), gaps: p.clips.map((_, i) => gapOf(p, i)) });
const putState = (p, s) => { p.cuts = s.cuts.slice(); p.clips.forEach((c, k) => { c.in = s.ins[k]; if (s.speeds[k]) c.speed = s.speeds[k]; else delete c.speed; if (s.marks[k]) c.mark = s.marks[k]; else delete c.mark; setGap(p, k, s.gaps[k]); }); };
const differs = (p, s) => p.cuts.some((c, k) => Math.abs(c - s.cuts[k]) > 1e-9) || p.clips.some((c, k) => Math.abs(c.in - s.ins[k]) > 1e-9 || Math.abs(gapOf(p, k) - s.gaps[k]) > 1e-9);
/* The grid comes first. A place off the grid is only gone back to when the finger is as good as there again. */
const backTo = (to, was, t) => (Math.abs(t - was) < Math.abs(to - was) / 4 ? was : to);
/* The same place in another bar, so what lay on a first beat still does. */
function wholeBars(song, was, t) {
  const from = barAt(song, beatAt(song, was)), at = beatAt(song, was) - from.start, n = from.n + Math.round((beatAt(song, t) - beatAt(song, was)) / from.len);
  return beatTime(song, barStart(song, n) + at);
}

/* Move an edge towards t. Nothing is ever lost: a clip only shows more or less of its footage.
   o: { edge, step (grid), ripple (instead of the project's own), base (edgeState when the drag began), why (gets the
   reason if it cannot go there) }
   edge 'end'    the end of clip i, and nothing else: up to the next clip, or leaving a gap
        'start'  the beginning of clip i + 1, likewise (i may be -1); its pictures stay where they are in the music
        'both'   the border between two that touch (a roll)
   With ripple on only that clip gets longer or shorter, and all after it move along whole. */
export function moveCut(p, i, t, o = {}) {
  const before = edgeState(p), base = o.base || before, song = p.song, ripple = o.ripple || p.ripple, last = i === p.clips.length - 1, j = i + 1;
  putState(p, base);
  const edge = last ? 'end' : o.edge || (gapOf(p, j) ? 'end' : 'both'), rolling = ripple === 'off', trimStart = edge === 'start' && !rolling;
  const no = (why) => { o.why = why; putState(p, before); return false; };
  if (!last && i >= 0 && p.trans[i].lock && !trimStart) return no('This cut is locked');
  const start = last ? 0 : clipStart(p, j), was = edge === 'start' ? start : base.cuts[i], fade = last ? 0 : fadeInto(p, j), T = period(song);
  const attempt = (to) => {
    putState(p, base);
    const by = to - was;
    let begin = i, end = i;
    if (edge === 'start') {
      begin = end = j;
      const c = p.clips[j];
      if (trimStart) { const at = c.in + travel(c, T, -fade, by - fade); if (at < -1e-6) return no(`Clip ${j + 1} begins with its first picture`); c.in = Math.max(0, at); shiftCurve(c, T, by); end = shiftAfter(p, i, -by); }
      else {
        setGap(p, j, gapOf(p, j) + by);
        const at = c.in + travel(c, T, -fade, by); // the footage under the edge
        if (at < -1e-6) return no(`Clip ${j + 1} begins with its first picture`);
        shiftCurve(c, T, by); c.in = Math.max(0, at - travel(c, T, -fadeInto(p, j), 0));
      }
    } else {
      p.cuts[i] = to;
      if (!last && !rolling) end = shiftAfter(p, i, by);
      else if (edge === 'both') { const c = p.clips[j]; c.in = Math.max(0, c.in + travel(c, T, -fade, by - fade)); shiftCurve(c, T, by); end = j; }
      else if (!last) { setGap(p, j, gapOf(p, j) - by); if (fadeInto(p, j) !== fade) refade(p, p.clips[j], fade, fadeInto(p, j)); }
    }
    for (let k = begin; k <= Math.min(end + 1, p.clips.length - 1); k += 1) { // also the next: a longer clip leaves room for a longer transition out of it
      const x = trouble(p, k);
      if (x) return no(x === 1 ? `Clip ${k + 1} cannot be shorter` : `Clip ${k + 1} has no more footage`);
    }
    return true;
  };
  let to = !last && ripple === 'bars' ? wholeBars(song, was, t) : snapTime(song, t, p.snap, o.step), why;
  to = backTo(to, was, t);
  if (rolling && !last && edge !== 'both') {
    // the neighbour is where it stops, exactly
    const lo = edge === 'start' ? (i < 0 ? 0 : base.cuts[i]) : 0, hi = edge === 'end' ? start : Infinity;
    if (to < lo || to > hi) { if (edge === 'end' || i >= 0) why = `Clip ${edge === 'end' ? j + 1 : j} is in the way. To move the border between them, tap beside the clips first`; to = Math.max(lo, Math.min(hi, to)); }
  }
  if (attempt(to)) { o.why = why; return differs(p, before); }
  if (!last && ripple === 'bars') return false;
  // Not that far, then: as far as it will go, a grid line at a time.
  const back = to > was ? -1 : 1; why = o.why;
  for (let n = 0; n < 400; n += 1) {
    const next = p.snap === 'off' ? to + back * 0.02 : snapTime(song, to + back * 0.002, p.snap, o.step, back);
    if ((next - was) * -back <= 1e-6 || Math.abs(next - to) < 1e-9) break;
    to = next;
    if (attempt(to)) { o.why = why; return differs(p, before); }
  }
  o.why = why;
  return false;
}

/* Move the whole clip, as long as it is, between its neighbours. Its beginning is what lies on the grid; pushed all the
   way against a neighbour it touches that one instead. With ripple on all after it come along. */
export function moveClip(p, i, t, o = {}) {
  const before = edgeState(p), base = o.base || before, ripple = o.ripple || p.ripple, last = i === p.clips.length - 1;
  putState(p, base);
  const no = (why) => { o.why = why; putState(p, before); return false; };
  if ((i > 0 && p.trans[i - 1].lock) || (!last && p.trans[i].lock)) return no('A cut beside this clip is locked');
  const was = clipStart(p, i), lo = was - gapOf(p, i), hi = last || ripple !== 'off' ? Infinity : was + gapOf(p, i + 1);
  if (hi - lo < 1e-6) return no('No room to move this clip. Make a clip beside it shorter first, or drag it up');
  let to = ripple === 'bars' && !last ? wholeBars(p.song, was, t) : snapTime(p.song, t, p.snap, o.step);
  to = backTo(to, was, t);
  if (to < lo || to > hi) {
    const wall = to < lo ? lo : hi, line = p.snap === 'off' ? wall : snapTime(p.song, wall, p.snap, o.step, to < lo ? 1 : -1); // the last line there is room for
    to = line >= lo && line <= hi && Math.abs(t - line) < Math.abs(t - wall) ? line : wall;
  }
  const by = to - was, f0 = fadeInto(p, i), f1 = last ? 0 : fadeInto(p, i + 1), c = p.clips[i], next = p.clips[i + 1];
  setGap(p, i, gapOf(p, i) + by); p.cuts[i] += by;
  let end = i;
  if (!last) { if (ripple === 'off') setGap(p, i + 1, gapOf(p, i + 1) - by); else end = shiftAfter(p, i, by); }
  // a transition that comes or goes with the gap must not change which pictures are seen
  refade(p, c, f0, fadeInto(p, i)); if (next && ripple === 'off') refade(p, next, f1, fadeInto(p, i + 1));
  for (let k = i; k <= Math.max(end, last ? i : i + 1); k += 1) if (trouble(p, k)) return no(`Clip ${k + 1} has too little footage for the transition there. Make it a cut first`);
  return differs(p, before);
}
/* Several clips of the main row moved together by so many seconds. The others stay where they are, and are walls. */
export function moveMany(p, idx, by, o = {}) {
  const before = edgeState(p), n = p.clips.length, sel = new Set(idx); putState(p, o.base || before);
  const no = (why) => { o.why = why; putState(p, before); return false; };
  let lo = -Infinity, hi = Infinity;
  for (const i of sel) {
    const first = !sel.has(i - 1), end = i < n - 1 && !sel.has(i + 1);
    if ((first && i > 0 && p.trans[i - 1].lock) || (end && p.trans[i].lock)) return no('A cut beside these clips is locked');
    if (first) lo = Math.max(lo, -gapOf(p, i));
    if (end) hi = Math.min(hi, gapOf(p, i + 1));
  }
  by = Math.max(lo, Math.min(hi, by));
  const fades = p.clips.map((_, k) => fadeInto(p, k));
  for (let i = 0; i < n; i += 1) { const a = sel.has(i), b = sel.has(i - 1); if (a && !b) setGap(p, i, gapOf(p, i) + by); else if (!a && b) setGap(p, i, gapOf(p, i) - by); }
  for (const i of sel) p.cuts[i] += by;
  for (let k = 0; k < n; k += 1) { const f = fadeInto(p, k); if (Math.abs(f - fades[k]) > 1e-9) refade(p, p.clips[k], fades[k], f); }
  for (let k = 0; k < n; k += 1) if (trouble(p, k)) return no(`Clip ${k + 1} has too little footage for the transition there. Make it a cut first`);
  return differs(p, before);
}
export const keep = (p) => keepAll(p);
/* Take clip i out of its place and push it in right after clip k (k = -1: at the very beginning), where there is no gap.
   What follows moves to the right to make room, as far as the next gap can not take it up. Gives its new number, or false. */
export function moveBetween(p, i, k, copy) { // copy: the number of a new clip; then clip i stays where it is and a copy of it goes in
  const last = p.clips.length - 1;
  if (k < -1 || k >= last || gapOf(p, k + 1) > 1e-6 || (k >= 0 && p.trans[k].lock) || (!copy && (k === i || k === i - 1 || (i > 0 && p.trans[i - 1].lock) || (i < last && p.trans[i].lock)))) return false;
  const back = keepAll(p), c = copy ? { ...structuredClone(p.clips[i]), id: copy } : p.clips[i], next = p.clips[k + 1], start = clipStart(p, i), n = p.cuts[i] - start, from = sourceTime(p, i, start);
  if (!copy) removeClip(p, i);
  const h = p.clips.indexOf(next), at = clipStart(p, h) - gapOf(p, h), f = fadeInto(p, h);
  if (h > 0) p.trans[h - 1] = { ...p.trans[h - 1], type: 'cut' };
  refade(p, next, f, 0); setGap(p, h, 0);
  delete c.gap; c.in = from;
  p.clips.splice(h, 0, c); p.cuts.splice(h, 0, at + n); p.trans.splice(h, 0, { type: 'cut', beats: 1 });
  let rem = n; p.cuts[h + 1] += rem;
  for (let j = h + 2; j < p.clips.length && rem > 1e-9; j += 1) {
    const g = gapOf(p, j), take = Math.min(g, rem); setGap(p, j, g - take); rem -= take;
    if (rem > 1e-9) { if (p.trans[j - 1] && p.trans[j - 1].lock) { back(); return false; } p.cuts[j] += rem; }
  }
  for (let j = Math.max(0, h - 1); j < p.clips.length; j += 1) if (trouble(p, j)) { back(); return false; }
  return h;
}
/* The gap t is in: the number of the clip after it, or -1. */
export const gapAt = (p, t) => p.clips.findIndex((c, i) => gapOf(p, i) >= MIN_CLIP - 1e-6 && t < clipStart(p, i) && t >= clipStart(p, i) - gapOf(p, i));
/* Take clip i out of its place and put it into the gap at t, beginning at s if there is room for that. A gap too short
   for it is filled from the clip's own beginning. Past the end of the video it goes after the last clip, at s. Gives its
   new number, or false. */
export function moveInto(p, i, t, s = t, copy) { // copy: as in moveBetween
  const g = gapAt(p, t), last = p.clips.length - 1;
  const past = g < 0 && (copy || i < last) && t >= duration(p);
  if ((g < 0 && !past) || (!copy && (g === i || g === i + 1 || (i > 0 && p.trans[i - 1].lock) || (i < last && p.trans[i].lock)))) return false;
  const back = keepAll(p), c = copy ? { ...structuredClone(p.clips[i]), id: copy } : p.clips[i], after = p.clips[g], start = clipStart(p, i), n0 = p.cuts[i] - start, from = sourceTime(p, i, start);
  if (!copy) removeClip(p, i);
  if (past) {
    const end = duration(p), at = Math.max(end, s);
    c.in = from; p.clips.push(c); setGap(p, p.clips.length - 1, at - end); p.cuts.push(at + n0); p.trans.push({ type: 'cut', beats: 1 });
    if (trouble(p, p.clips.length - 1)) { back(); return false; }
    return p.clips.length - 1;
  }
  const h = p.clips.indexOf(after), to = clipStart(p, h), gap = gapOf(p, h), lo = to - gap, n = Math.min(n0, gap);
  if (gap < MIN_CLIP - 1e-6) { back(); return false; }
  const at = Math.max(lo, Math.min(s, to - n));
  delete c.gap; c.in = from;
  setGap(p, h, to - at - n);
  p.clips.splice(h, 0, c); setGap(p, h, at - lo); p.cuts.splice(h, 0, at + n);
  p.trans.splice(h, 0, { type: 'cut', beats: 1 });
  if (h > 0) p.trans[h - 1] = { ...p.trans[h - 1], type: 'cut' };
  for (let k = Math.max(0, h - 1); k <= Math.min(p.clips.length - 1, h + 1); k += 1) if (trouble(p, k)) { back(); return false; }
  return h;
}
/* Close the gap before clip i; what follows moves along. */
export function closeGap(p, i) {
  const g = gapOf(p, i), back = keepAll(p);
  const shut = () => { setGap(p, i, 0); refade(p, p.clips[i], 0, fadeInto(p, i)); const end = shiftAfter(p, i - 1, -g); for (let k = i; k <= end; k += 1) if (trouble(p, k)) return false; return true; };
  if (shut()) return true;
  back();
  if (i > 0) { const tr = p.trans[i - 1]; p.trans = p.trans.slice(); p.trans[i - 1] = { ...tr, type: 'cut' }; if (shut()) return true; }
  back(); return false;
}

/* Take clip i away. It leaves a gap; with ripple on the rest closes up, if it can. */
export function removeClip(p, i) {
  const own = gapOf(p, i), n = p.cuts[i] - clipStart(p, i) + own, last = i === p.clips.length - 1;
  const fade = last ? 0 : fadeInto(p, i + 1);
  p.clips.splice(i, 1); p.cuts.splice(i, 1);
  if (p.trans.length) p.trans.splice(i === 0 ? 0 : last ? i - 1 : i, 1);
  if (last || !p.clips.length) return;
  const c = p.clips[i], g = gapOf(p, i), leave = () => { setGap(p, i, g + n); refade(p, c, fade, 0); };
  if (p.ripple === 'off') { leave(); return; }
  const was = p.cuts.slice(), end = shiftAfter(p, i - 1, -n);
  for (let k = i; k <= end; k += 1) if (trouble(p, k)) { p.cuts = was; leave(); return; }
}

/* Clip i once more, right after itself. False when a locked cut leaves no room for it. */
export function duplicate(p, i, id) {
  const { gap, ...copy } = structuredClone(p.clips[i]);
  return insertAfter(p, i, { ...copy, id }, p.cuts[i] - clipStart(p, i));
}
/* A clip n seconds long, right after clip i; what comes after moves on (a gap after it is used first). False when a locked cut leaves no room. */
export function insertAfter(p, i, clip, n) {
  const back = keepAll(p);
  p.clips.splice(i + 1, 0, clip);
  p.cuts.splice(i + 1, 0, p.cuts[i] + n);
  p.trans.splice(i, 0, { type: 'cut', beats: 1 });
  // a lock on the clip's own end stays on that cut, which now ends the copy
  const pinned = p.trans[i + 1] && p.trans[i + 1].lock, free = p.clips[i + 2] ? Math.min(gapOf(p, i + 2), n) : 0;
  if (free) setGap(p, i + 2, gapOf(p, i + 2) - free); // a gap after it is used first
  const end = n - free > 1e-6 ? shiftAfter(p, i + 1, n - free) : i + 1;
  let ok = !pinned;
  for (let k = i + 1; k <= end; k += 1) if (trouble(p, k)) ok = false;
  if (!ok) back();
  return ok;
}

/* Split clip i at time t, on the grid. The picture runs on through the new cut as if nothing happened.
   Returns false when there is no room for it. */
export function split(p, t, id, step) {
  const at = snapTime(p.song, t, p.snap, step), i = p.cuts.findIndex((c) => at < c);
  if (i < 0 || at < clipStart(p, i) + MIN_CLIP || at > p.cuts[i] - MIN_CLIP) return false;
  const { gap, ...c } = p.clips[i];
  p.clips.splice(i + 1, 0, { ...structuredClone(c), id, in: sourceTime(p, i, at) });
  shiftCurve(p.clips[i + 1], period(p.song), at - clipStart(p, i));
  p.cuts.splice(i, 0, at);
  p.trans.splice(i, 0, { type: 'cut', beats: 1 });
  return i + 1;
}

/* Seconds of footage that clip i shows. */
export const uses = (p, i) => travel(p.clips[i], period(p.song), -fadeInto(p, i), p.cuts[i] - clipStart(p, i));
/* How far into its material a clip may begin and still fill its place. */
export const maxIn = (p, i) => Math.max(0, p.clips[i].len - uses(p, i));
/* Slide the footage under a clip that stays where it is and as long as it is. */
export function slip(p, i, to) { p.clips[i].in = Math.max(0, Math.min(to, maxIn(p, i))); }

/* Give clip i (or layer x) another speed curve; null = as filmed. The picture on its first beat stays, and so does its length, unless
   the footage runs out: then it ends earlier, and what follows stays (with ripple in any step it follows).
   o: { base (edgeState when the drag began), end (the layer's end then), why } */
export function setSpeed(p, x, speed, o = {}) {
  const T = period(p.song), put = (c) => { if (speed) c.speed = speed; else delete c.speed; };
  const cutTo = (start, have) => { const b = snapTime(p.song, have, 'auto', 0.5, -1); return p.snap !== 'off' && b >= start + MIN_CLIP ? b : have; };
  if (typeof x === 'object') {
    const was = x.speed, end = o.end ?? x.end; put(x);
    const have = x.start + reach(x, T, 0, x.len - x.in);
    if (have < x.start + MIN_CLIP) { if (was) x.speed = was; else delete x.speed; return false; }
    x.end = end > have + 1e-6 ? cutTo(x.start, have) : end;
    if (x.end < end) o.why = 'The footage runs out there, so it ends earlier';
    return true;
  }
  const before = edgeState(p), base = o.base || before, i = x, last = i === p.clips.length - 1, c = p.clips[i];
  const no = (why) => { o.why = why; putState(p, before); return false; };
  putState(p, base);
  const start = clipStart(p, i), f0 = fadeInto(p, i), at = c.in + travel(c, T, -f0, 0), fade = last ? 0 : fadeInto(p, i + 1);
  put(c); c.in = at; // the transition may be no longer than what lies before the first beat
  let f = Math.min(f0, -reachBack(c, T, 0, at)); c.in = Math.max(0, at - travel(c, T, -f, 0)); f = fadeInto(p, i); c.in = Math.max(0, at - travel(c, T, -f, 0));
  const have = lasts(p, i);
  if (have < start + MIN_CLIP) return no('Too fast: there is hardly any footage left for it');
  if (p.cuts[i] > have + 1e-6) {
    if (!last && p.trans[i].lock) return no('The footage runs out before the locked cut');
    const to = cutTo(start, have), by = p.cuts[i] - to; p.cuts[i] = to; o.why = 'The footage runs out there, so the clip ends earlier';
    if (!last) { if (p.ripple === 'free') shiftAfter(p, i, -by); else { setGap(p, i + 1, gapOf(p, i + 1) + by); refade(p, p.clips[i + 1], fade, fadeInto(p, i + 1)); } }
  }
  for (let k = i; k < p.clips.length; k += 1) if (trouble(p, k)) return no(`Clip ${k + 1} has too little footage for this`);
  return true;
}

/* Put a clip at the end, at its own length or `n` seconds, ending on the last beat it reaches. */
export function append(p, clip, n = Infinity) {
  if (p.clips.length) p.trans.push(newTransition());
  p.clips.push(clip);
  const i = p.clips.length - 1, start = clipStart(p, i), have = Math.min(start + n, lasts(p, i));
  const b = snapTime(p.song, have, 'beat', 1, -1);
  p.cuts[i] = b >= start + MIN_CLIP ? b : have;
}

/* A new clip at the beginning of the gap before clip g, for n seconds at most. One too long for the gap fills it, from
   its own beginning. Gives true when it had to be cut to fit. */
export function fill(p, clip, g, n = Infinity) {
  const to = clipStart(p, g), gap = gapOf(p, g), lo = to - gap, have = Math.min(n, clip.len - clip.in), b = snapTime(p.song, lo + have, 'beat', 1, -1);
  const len = have >= gap - 1e-6 ? gap : b >= lo + MIN_CLIP ? b - lo : have;
  setGap(p, g, gap - len);
  p.clips.splice(g, 0, clip); p.cuts.splice(g, 0, lo + len);
  p.trans.splice(g, 0, { type: 'cut', beats: 1 });
  if (g > 0) p.trans[g - 1] = { ...p.trans[g - 1], type: 'cut' };
  return have > gap + 1e-6;
}

/* A cut every `beats` beats, from the first bar. Only the example material uses it. */
export function arrange(p, beats) {
  p.clips.forEach((_, i) => setGap(p, i, 0));
  let start = 0, k = barStart(p.song, barAt(p.song, beatAt(p.song, 0) + 1e-3).n);
  for (let i = 0; i < p.clips.length; i += 1) {
    const have = lasts(p, i);
    let next = k + beats;
    while (next > k + 1 && beatTime(p.song, next) > have + 1e-6) next -= 1;
    p.cuts[i] = Math.min(beatTime(p.song, next), Math.max(have, start + MIN_CLIP));
    start = p.cuts[i]; k = next;
  }
  p.cuts.length = p.clips.length;
}

/* A new song: every cut to its nearest beat. */
export function ontoBeats(p) {
  let end = 0;
  const from = p.clips.map((_, i) => (gapOf(p, i) ? clipStart(p, i) : null));
  p.cuts = p.cuts.map((c, i) => { const start = from[i] === null ? end : Math.max(end, snapTime(p.song, from[i], 'beat')); setGap(p, i, start - end); let t = snapTime(p.song, c, 'beat'); if (t < start + MIN_CLIP) t = snapTime(p.song, start + MIN_CLIP, 'beat', 1, 1); end = t; return t; });
  p.over.forEach((o) => { o.start = snapTime(p.song, o.start, 'beat'); o.end = Math.max(o.start + MIN_CLIP, Math.min(snapTime(p.song, o.end, 'beat'), o.start + reach(o, period(p.song), 0, o.len - o.in))); });
  clearLanes(p); settle(p);
}
/* Two that have come to lie on each other in one lane: the first gives way. */
function clearLanes(p) {
  const by = [...p.over].sort((a, b) => a.start - b.start);
  by.forEach((o, i) => { const next = by.slice(i + 1).find((x) => x.lane === o.lane); if (next && o.end > next.start) o.end = next.start; });
  p.over = p.over.filter((o) => o.end - o.start > MIN_CLIP / 2);
}

/* After a change of transition, order or in-point: pull in any clip that would run past its
   material. Cuts that are fine stay exactly where they were put. */
export function settle(p) {
  p.cuts.length = Math.min(p.cuts.length, p.clips.length);
  const from = p.clips.map((_, i) => (gapOf(p, i) ? clipStart(p, i) : null));
  for (let i = 0; i < p.clips.length; i += 1) {
    if (from[i]) setGap(p, i, from[i] - (i ? p.cuts[i - 1] : 0)); // one that stands by itself stays where it stands
    const start = clipStart(p, i), have = lasts(p, i);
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
  const was = period(p.song);
  change();
  const k = period(p.song) / was;
  p.cuts = p.cuts.map((c) => c * k);
  p.clips.forEach((_, i) => setGap(p, i, gapOf(p, i) * k));
  p.over.forEach((o) => { o.start *= k; o.end = Math.min(o.end * k, o.start + reach(o, period(p.song), 0, o.len - o.in)); });
  settle(p);
}

/* Let the transition over cut i begin at t. Free when snapping is off; no length at all makes it a hard cut. */
export function dragFade(p, i, t, step) {
  if (gapOf(p, i + 1)) return false;
  const tr = p.trans[i], from = p.snap === 'off' ? t : snapTime(p.song, t, p.snap, step), beats = Math.max(0, Math.min(16, (p.cuts[i] - from) / period(p.song)));
  const b = beats * period(p.song) < 0.04 ? 0 : Math.round(beats * 1e6) / 1e6;
  if (tr.type === 'cut' ? !b : Math.abs(b - tr.beats) < 1e-6) return false;
  if (b) { if (tr.type === 'cut') tr.type = 'crossfade'; tr.beats = b; } else tr.type = 'cut';
  settle(p);
  return true;
}

/* The time of the last hit, beat or bar that is not after t. */
export function eventBefore(song, t, mode) {
  if (mode === 'hit') { const i = lowerBound(song.hits, t + song.start + 1e-6) - 1; return i < 0 ? -Infinity : song.hits[i] - song.start; }
  const b = beatAt(song, t) + 1e-6, bar = barAt(song, b), u = 4 / bar.den;
  return beatTime(song, mode === 'bar' ? bar.start : bar.start + Math.floor((b - bar.start) / u) * u);
}
/* The last n of them, newest first. */
export function eventsBefore(song, t, mode, n) { const out = []; for (let at = t; out.length < n;) { const e = eventBefore(song, at, mode); if (!(e > -1e5)) break; out.push(e); at = e - 1e-3; } return out; }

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
