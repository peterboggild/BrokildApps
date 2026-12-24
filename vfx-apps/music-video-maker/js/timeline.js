/* The timeline, as pure functions: the beat grid, snapping, and which clip shows what at time t.
   Everything is in seconds of the finished video. Song time = video time + song.start. */

export const MIN_CLIP = 0.2;

export function newProject() {
  return {
    canvas: '9:16', fit: 'fill',
    clips: [],            // { id, asset, in, len, look }  in = seconds into the source where the clip begins, len = the source's length
    cuts: [],             // cuts[i] = the time clip i ends (the last one ends the video)
    trans: [],            // trans[i] = { type, beats }: how clip i gives way to clip i + 1; type 'cut' = at once
    ripple: false,        // moving a cut: false = the next clip gives way, true = everything after follows
    snap: 'beat',         // half | beat | bar | hit | off
    song: { bpm: 120, offset: 0, barShift: 0, start: 0, hits: [] },
    look: { colour: null, filter: null, fx: [], amount: 1 }   // of the whole video, on top of the clips' own
  };
}
export const newTransition = () => ({ type: 'crossfade', beats: 1 });
export const transitionAt = (p, i) => p.trans[i] || { type: 'cut', beats: 0 };

export const period = (song) => 60 / song.bpm;
export const beatTime = (song, k) => song.offset + k * period(song) - song.start;
export const beatAt = (song, t) => (t + song.start - song.offset) / period(song);
export const isBar = (song, k) => (((k - song.barShift) % 4) + 4) % 4 === 0;

function lowerBound(a, x) {
  let lo = 0, hi = a.length;
  while (lo < hi) { const m = (lo + hi) >> 1; if (a[m] < x) lo = m + 1; else hi = m; }
  return lo;
}

export function snapTime(song, t, mode) {
  if (mode === 'off') return Math.max(0, t);
  if (mode === 'hit' && song.hits.length) {
    const s = t + song.start, i = lowerBound(song.hits, s);
    const a = song.hits[i - 1], b = song.hits[i];
    const best = a === undefined ? b : b === undefined ? a : s - a < b - s ? a : b;
    return Math.max(0, best - song.start);
  }
  const step = mode === 'half' ? 0.5 : mode === 'bar' ? 4 : 1;
  const base = mode === 'bar' ? song.barShift : 0;
  let k = Math.round((beatAt(song, t) - base) / step) * step + base;
  while (beatTime(song, k) < -1e-6) k += step;
  return Math.max(0, beatTime(song, k));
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

/* Move cut i to t. An inner cut takes from one clip and gives to the next; no clip may run past its material. */
export function moveCut(p, i, t) {
  const last = i === p.clips.length - 1;
  let lo = clipStart(p, i) + MIN_CLIP;
  let hi = clipStart(p, i) - fadeInto(p, i) + room(p, i);
  if (!last && !p.ripple) {
    hi = Math.min(hi, p.cuts[i + 1] - MIN_CLIP);
    lo = Math.max(lo, p.cuts[i + 1] - room(p, i + 1) + fadeInto({ ...p, cuts: p.cuts.map((c, k) => (k === i ? 1e6 : c)) }, i + 1));
  }
  if (lo > hi) return false;
  const snapped = snapTime(p.song, t, p.snap);
  // A snap that lands outside the allowed range is refused rather than put between two beats.
  if (snapped < lo - 1e-6 || snapped > hi + 1e-6) return false;
  if (Math.abs(p.cuts[i] - snapped) < 1e-9) return false;
  const by = snapped - p.cuts[i];
  p.cuts[i] = snapped;
  if (p.ripple) for (let k = i + 1; k < p.cuts.length; k += 1) p.cuts[k] += by;
  return true;
}

/* Split clip i at time t, on the grid. The picture runs on through the new cut as if nothing happened.
   Returns false when there is no room for it. */
export function split(p, t, id) {
  const at = snapTime(p.song, t, p.snap), i = p.cuts.findIndex((c) => at < c);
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

/* Lay all clips out with a cut every `beats` beats. A clip too short for that gets as many whole
   beats as it has material for. */
export function arrange(p, beats) {
  let first = Math.ceil(beatAt(p.song, 0) - 1e-6);
  if (beats >= 4) while (!isBar(p.song, first)) first += 1;
  let k = first;
  let start = 0;
  for (let i = 0; i < p.clips.length; i += 1) {
    const have = start - fadeInto(p, i) + room(p, i);
    let next = k + beats;
    while (next > k + 1 && beatTime(p.song, next) > have + 1e-6) next -= 1;
    // Material shorter than one beat: end where it ends.
    const end = Math.min(beatTime(p.song, next), Math.max(have, start + MIN_CLIP));
    p.cuts[i] = end;
    start = end;
    k = next;
  }
  p.cuts.length = p.clips.length;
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
      // the last beat it can reach
      const b = beatTime(p.song, Math.floor(beatAt(p.song, have) + 1e-6));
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

/* The length a dragged transition edge asks for: whole half-beats, at least a quarter. */
export const beatsFrom = (p, i, t) => { const b = (p.cuts[i] - t) / period(p.song); return b < 0.12 ? 0 : b < 0.38 ? 0.25 : Math.min(16, Math.round(b * 2) / 2); };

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
    const k = mode === 'bar' ? Math.floor((b - song.barShift) / 4) * 4 + song.barShift : Math.floor(b);
    since = t - beatTime(song, k);
  }
  return Math.exp(-Math.max(0, since) / 0.13);
}

export function outputSize(canvas, short) {
  const [a, b] = canvas.split(':').map(Number);
  const long = Math.round(short * Math.max(a, b) / Math.min(a, b) / 2) * 2;
  return a >= b ? { w: long, h: short } : { w: short, h: long };
}
