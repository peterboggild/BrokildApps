/* Reading clips and songs. Everything is read in pieces from the file; nothing is held whole
   (except a song in a format only the browser's older decoder knows). */
import {
  Input, BlobSource, ALL_FORMATS, CanvasSink, AudioBufferSink, VideoSampleSink, EncodedPacketSink
} from '../vendor/mediabunny.min.js';

/* Ids that stay unique when projects are saved and opened again. */
const newId = () => 'v' + Date.now().toString(36) + Math.random().toString(36).slice(2, 8);

export async function openClip(file) {
  const input = new Input({ source: new BlobSource(file), formats: ALL_FORMATS });
  try {
    const track = await input.getPrimaryVideoTrack();
    if (!track) throw new Error('there is no picture in this file');
    if (!(await track.canDecode())) throw new Error(`this browser cannot read its format (${(await track.getCodec()) || 'unknown'})`);
    const first = await input.getFirstTimestamp([track]);
    const end = await input.computeDuration([track]);
    const w = await track.getDisplayWidth(), h = await track.getDisplayHeight();
    const codec = await track.getCodec();
    const hdr = await track.hasHighDynamicRange().catch(() => false);
    const asset = {
      id: newId(), name: file.name || 'clip', size: file.size, input, track,
      first, duration: end - first, w, h, codec, hdr
    };
    asset.sound = await soundOf(input);
    asset.thumb = await thumbnail(asset);
    return asset;
  } catch (err) { input.dispose(); throw err; }
}

/* The clip's own sound, or null. Newer iPhones write a second track for spatial sound that browsers cannot read. */
async function soundOf(input) {
  try {
    const main = await input.getPrimaryAudioTrack(), all = main ? [main, ...(await input.getAudioTracks()).filter((t) => t !== main)] : [];
    for (const track of all) if (await track.canDecode()) {
      const sink = new AudioBufferSink(track);
      return { sampleRate: await track.getSampleRate(), first: await input.getFirstTimestamp([await input.getPrimaryVideoTrack()]), chunks: (from = 0, to = Infinity) => sink.buffers(from, to) };
    }
  } catch (err) { console.info('sound', err); }
  return null;
}

/* A reader that hands out pictures of the clip, upright and no larger than needed to fill w x h. */
export function pictures(asset, w, h, poolSize) {
  if (asset.lost || asset.photo) return standIn(asset);
  const s = Math.min(1, Math.max(w / asset.w, h / asset.h));
  const sink = new CanvasSink(asset.track, {
    width: Math.max(2, Math.round(asset.w * s)), height: Math.max(2, Math.round(asset.h * s)), fit: 'fill', poolSize
  });
  // drop() = the picture on its way is no longer wanted: its decoder is closed at once
  const one = {}; one.drop = () => { if (one.it) one.it.return().catch(() => {}); };
  return { drop: one.drop, getCanvas: (t) => patient((left) => (one.it = sink.canvasesAtTimestamps(left)), [t], [2500, 4000, 8000]).next().then((r) => r.value ?? null), canvasesAtTimestamps: (list) => patient((left) => sink.canvasesAtTimestamps(left), list, [10000, 10000, 15000]) };
}
/* A decoder may fall silent: no picture, no error, for ever. So nobody waits without an end: it is closed, and a new one
   goes on from the first picture that is missing. waits = how long to give each try. */
async function* patient(begin, list, waits) {
  let at = 0, tries = 0, it = begin(list);
  try {
    while (at < list.length) {
      let timer; const late = new Promise((r) => { timer = setTimeout(r, waits[tries], patient); }), asked = it.next(), got = await Promise.race([asked, late]); clearTimeout(timer);
      if (got === patient) {
        console.info('playing', `the decoder fell silent at ${list[at].toFixed(2)} s`); asked.then((r) => { if (r.value && r.value.close) r.value.close(); }).catch(() => {}); it.return().catch(() => {}); tries += 1; stalls.n += 1;
        if (tries >= waits.length) throw new Error('the decoder gives no pictures');
        it = begin(list.slice(at)); continue;
      }
      if (got.done) return;
      tries = 0; at += 1; yield got.value;
      if (at === list.length) return;
    }
  } finally { it.return().catch(() => {}); }
}
export const stalls = { n: 0 };

/* Large enough to fill w x h, and no larger than the clip itself. */
export function fitSize(asset, w, h, scale = 1) {
  const k = scale <= 1 ? 1 : scale <= 1.5 ? 1.5 : scale <= 2 ? 2 : scale <= 3 ? 3 : 8, s = Math.min(1, k * Math.max(w / asset.w, h / asset.h)); // in few steps, so that pinching does not make it anew each time
  return [Math.max(2, Math.round(asset.w * s)), Math.max(2, Math.round(asset.h * s))];
}

/* Pictures as the decoder made them, for the graphics chip: { sample, timestamp, duration }, or { canvas, ... } for a stand-in.
   Whoever gets one lets it go with shut(): a phone has room for few. */
export const shut = (got) => { if (got && got.sample) got.sample.close(); };
const film = (x) => (x ? { sample: x, timestamp: x.timestamp, duration: x.duration } : null);
export function films(asset) {
  if (asset.lost || asset.photo) { const s = standIn(asset); return { drop() {}, get: s.getCanvas, list: s.canvasesAtTimestamps }; }
  const sink = new VideoSampleSink(asset.track), one = {};
  return {
    drop() { if (one.it) one.it.return().catch(() => {}); },
    get: async (t) => film((await patient((left) => (one.it = sink.samplesAtTimestamps(left)), [t], [2500, 4000, 8000]).next()).value),
    async* list(times) { for await (const x of patient((left) => sink.samplesAtTimestamps(left), times, [10000, 10000, 15000])) yield film(x); }
  };
}

/* The same for playing, straight on. from = a time in the file, or a list of times; those that skip(timestamp) says no to are left out;
   hold.it = what to end when no more is wanted, without waiting for the next picture. */
export async function* running(asset, from, skip, hold = {}) {
  const list = typeof from !== 'number';
  if (asset.lost || asset.photo) { const s = standIn(asset); yield* list ? s.canvasesAtTimestamps(from) : s.canvases(); return; }
  const sink = new VideoSampleSink(asset.track);
  hold.it = list ? sink.samplesAtTimestamps(from) : sink.samples(from);
  if (hold.quit) { hold.it.return(); return; }
  for await (const x of hold.it) { if (!x) continue; if (skip(x.timestamp)) { x.close(); continue; } yield film(x); }
}
/* The last place not after t where decoding can begin, in the file's time. */
export async function keyBefore(asset, t) {
  if (asset.lost || asset.photo) return null;
  const k = await (asset.keys = asset.keys || new EncodedPacketSink(asset.track)).getKeyPacket(t, { metadataOnly: true });
  return k && k.timestamp;
}

/* A clip whose file has to be picked again: its size, length and one small picture are known, so the edit can be seen
   and worked on meanwhile. */
export async function lostClip(f) {
  const n = (v, d) => (typeof v === 'number' && v > 0 && v < 1e6 ? v : d), thumb = document.createElement('canvas'), g = thumb.getContext('2d');
  thumb.width = thumb.height = 128; g.fillStyle = '#26364f'; g.fillRect(0, 0, 128, 128);
  if (typeof f.thumb === 'string' && f.thumb.startsWith('data:image/jpeg;base64,')) try { const i = new Image(); i.src = f.thumb; await i.decode(); g.drawImage(i, 0, 0, 128, 128); } catch { /* the plain colour will do */ }
  return { id: f.id, name: f.name, lost: true, w: n(f.w, 16), h: n(f.h, 9), duration: n(f.duration, 1), first: 0, codec: 'missing', size: f.bytes || 0, thumb };
}
function standIn(a) {
  if (a.photo) a.still = a.photo;
  if (!a.still) { const c = a.still = document.createElement('canvas'), s = 160 / Math.max(a.w, a.h), g = c.getContext('2d'); c.width = Math.max(2, Math.round(a.w * s)); c.height = Math.max(2, Math.round(a.h * s)); const m = Math.max(c.width, c.height); g.filter = 'blur(3px)'; g.drawImage(a.thumb, (c.width - m) / 2, (c.height - m) / 2, m, m); }
  const one = { canvas: a.still, timestamp: 0, duration: 1e9 };
  return { drop() {}, getCanvas: async () => one, async* canvases() { yield one; }, async* canvasesAtTimestamps(times) { for await (const t of times) yield { ...one, t }; } };
}

/* The whole clip as n small pictures side by side, made once. */
export async function filmstrip(asset, n = 10) {
  if (asset.strip) return asset.strip;
  const c = document.createElement('canvas'), g = c.getContext('2d'), sink = pictures(asset, 72, 72, 1);
  c.width = n * 72; c.height = 72;
  for (let i = 0; i < n; i += 1) {
    const got = await sink.getCanvas(fileTime(asset, (i + 0.5) / n * asset.duration));
    if (!got) continue;
    const { width: w, height: h } = got.canvas, s = Math.max(72 / w, 72 / h);
    g.save(); g.beginPath(); g.rect(i * 72, 0, 72, 72); g.clip(); g.drawImage(got.canvas, i * 72 + (72 - w * s) / 2, (72 - h * s) / 2, w * s, h * s); g.restore();
  }
  return (asset.strip = c);
}

/* Seconds into the clip -> the file's own clock, kept inside the file. */
export const fileTime = (asset, src) => asset.first + Math.min(Math.max(0, src), Math.max(0, asset.duration - 0.001));

async function thumbnail(asset) {
  const got = await pictures(asset, 128, 128, 1).getCanvas(fileTime(asset, asset.duration * 0.3));
  const c = document.createElement('canvas');
  c.width = 128; c.height = 128;
  if (got) {
    const { width: w, height: h } = got.canvas, s = Math.max(128 / w, 128 / h);
    c.getContext('2d').drawImage(got.canvas, (128 - w * s) / 2, (128 - h * s) / 2, w * s, h * s);
  }
  return c;
}

/* A song: { name, duration, sampleRate, channels, chunks(from, to) } where chunks yields
   { buffer: AudioBuffer, timestamp } in song time. */
export async function openSong(file) {
  let why;
  const input = new Input({ source: new BlobSource(file), formats: ALL_FORMATS });
  try {
    const track = await input.getPrimaryAudioTrack();
    if (track && await track.canDecode()) {
      const sink = new AudioBufferSink(track);
      const song = {
        name: file.name || 'song', duration: await input.computeDuration([track]),
        sampleRate: await track.getSampleRate(), channels: await track.getNumberOfChannels(),
        chunks: (from = 0, to = Infinity) => sink.buffers(from, to), dispose: () => input.dispose()
      };
      if (await sink.getBuffer(Math.min(1, song.duration / 2))) return song; // it really does decode
    }
  } catch (err) { why = err; }
  input.dispose();
  // Formats the piecewise reader does not know (AIFF, for one), decoded in one go.
  try {
    const buffer = await new OfflineAudioContext(2, 1, 48000).decodeAudioData(await file.arrayBuffer());
    return songFromBuffer(file.name || 'song', buffer);
  } catch (err) { throw new Error('this browser cannot read the sound in it' + (why ? ` (${why.message})` : '')); }
}

export function songFromBuffer(name, buffer) {
  const { sampleRate: sr, numberOfChannels: ch } = buffer;
  return {
    name, duration: buffer.duration, sampleRate: sr, channels: ch, dispose() {},
    async* chunks(from = 0, to = Infinity) {
      for (let s = Math.max(0, Math.floor(from * 2) / 2); s < Math.min(to, buffer.duration); s += 0.5) {
        const a = Math.round(s * sr), n = Math.min(Math.round((s + 0.5) * sr), buffer.length) - a;
        if (n <= 0) return;
        const out = new AudioBuffer({ length: n, numberOfChannels: ch, sampleRate: sr });
        for (let c = 0; c < ch; c += 1) out.copyToChannel(buffer.getChannelData(c).subarray(a, a + n), c);
        yield { buffer: out, timestamp: s, duration: n / sr };
      }
    }
  };
}

/* The part of a chunk that lies inside [from, to), or null. */
export function trim(chunk, from, to) {
  const { buffer, timestamp } = chunk, sr = buffer.sampleRate;
  const a = Math.max(0, Math.round((from - timestamp) * sr));
  const b = Math.min(buffer.length, Math.round((to - timestamp) * sr));
  if (b <= a) return null;
  if (a === 0 && b === buffer.length) return chunk;
  const out = new AudioBuffer({ length: b - a, numberOfChannels: buffer.numberOfChannels, sampleRate: sr });
  for (let c = 0; c < buffer.numberOfChannels; c += 1) out.copyToChannel(buffer.getChannelData(c).subarray(a, b), c);
  return { buffer: out, timestamp: timestamp + a / sr, duration: (b - a) / sr };
}
