/* The render: every frame at full quality, one at a time, into an MP4. */
import {
  Output, Mp4OutputFormat, StreamTarget, BufferTarget, CanvasSource, AudioBufferSource,
  getFirstEncodableVideoCodec, getFirstEncodableAudioCodec
} from '../vendor/mediabunny.min.js';
import { layersAt, pulseAt } from './timeline.js';
import { pictures, fileTime, trim } from './media.js';

const PREFIX = 'render-';

/* Straight to the browser's private storage, so a long video need not fit in memory. */
async function openTarget() {
  try {
    const dir = await navigator.storage.getDirectory();
    for await (const name of dir.keys()) if (name.startsWith(PREFIX)) await dir.removeEntry(name).catch(() => {});
    const name = PREFIX + Date.now() + '.mp4';
    const handle = await dir.getFileHandle(name, { create: true });
    const writable = await handle.createWritable();
    return {
      where: 'storage', target: new StreamTarget(writable, { chunked: true, chunkSize: 4 * 1024 * 1024 }),
      file: () => handle.getFile(), discard: () => dir.removeEntry(name).catch(() => {})
    };
  } catch (err) {
    const target = new BufferTarget();
    return { where: 'memory', target, file: async () => new Blob([target.buffer], { type: 'video/mp4' }), discard: async () => {} };
  }
}

/* o: { project, assets, song, compositor, w, h, fps, from, to, signal, onProgress } */
export async function render(o) {
  const { project: p, assets, song, compositor: comp, w, h, fps, from, to, signal } = o;
  const bitrate = Math.min(40e6, Math.round(w * h * fps * 0.2));
  const videoCodec = await getFirstEncodableVideoCodec(['avc', 'hevc', 'vp9', 'av1'], { width: w, height: h, bitrate });
  if (!videoCodec) throw new Error(`This browser cannot make a ${w} × ${h} video. Try 720p.`);
  let audioCodec = null;
  const songFrom = p.song.start + from, songTo = song ? Math.min(song.duration, p.song.start + to) : 0;
  if (song && songTo > songFrom) {
    audioCodec = await getFirstEncodableAudioCodec(['aac', 'opus'], { numberOfChannels: song.channels, sampleRate: song.sampleRate, bitrate: 256e3 });
    if (!audioCodec) throw new Error('This browser cannot write sound into a video.');
  }

  const frames = Math.max(1, Math.round((to - from) * fps));
  const timeOf = (f) => from + (f + 0.5) / fps; // the middle of the frame, so a cut on the beat falls cleanly
  // Which source moment each clip must deliver, in order: lets the decoder run straight through.
  const need = p.clips.map(() => []);
  for (let f = 0; f < frames; f += 1) for (const l of layersAt(p, timeOf(f)).layers) need[l.clip].push(fileTime(assets[p.clips[l.clip].asset], l.src));
  const readers = need.map((times, i) => (times.length
    ? { left: times.length, it: pictures(assets[p.clips[i].asset], w, h, 2).canvasesAtTimestamps(times) } : null));

  const out = await openTarget();
  const output = new Output({ format: new Mp4OutputFormat({ fastStart: false }), target: out.target });
  const canvas = comp.canvas;
  const wasW = canvas.width, wasH = canvas.height;
  canvas.width = w; canvas.height = h;
  const video = new CanvasSource(canvas, { codec: videoCodec, bitrate, keyFrameInterval: 2 });
  output.addVideoTrack(video, { frameRate: fps });
  let audio = null, chunks = null, audioAt = songFrom;
  if (audioCodec) {
    audio = new AudioBufferSource({ codec: audioCodec, bitrate: 256e3 });
    output.addAudioTrack(audio);
    chunks = song.chunks(songFrom, songTo);
  }
  const time = { read: 0, make: 0, sound: 0 };
  const began = performance.now();
  const stop = () => { if (signal && signal.aborted) throw new DOMException('Stopped', 'AbortError'); };

  const feedSound = async (until) => {
    while (chunks && audioAt < until) {
      const { value, done } = await chunks.next();
      if (done) { chunks = null; break; }
      const part = trim(value, songFrom, songTo);
      if (part) { fadeEnd(part, songTo); await audio.add(part.buffer); audioAt = part.timestamp + part.duration; }
      else if (value.timestamp >= songTo) { await chunks.return(); chunks = null; }
    }
  };

  try {
    await output.start();
    for (let f = 0; f < frames; f += 1) {
      stop();
      const t = timeOf(f), { layers, mix } = layersAt(p, t);
      let t0 = performance.now();
      for (let s = 0; s < layers.length; s += 1) {
        const i = layers[s].clip, r = readers[i], { value } = await r.it.next();
        if (value) comp.upload(s, value.canvas, `render ${i} ${value.timestamp}`);
        r.left -= 1;
        if (!r.left) await r.it.return(); // let its decoder go: phones have few
      }
      let t1 = performance.now(); time.read += t1 - t0;
      if (comp.lost) throw new Error('The phone took the graphics away, most likely from lack of memory. Try 720p.');
      comp.draw({ mix, fit: p.fit, fx: p.fx, pulse: pulseAt(p, t), time: t });
      await video.add(f / fps, 1 / fps);
      t0 = performance.now(); time.make += t0 - t1;
      await feedSound(songFrom + (f + 1) / fps + 0.5);
      t1 = performance.now(); time.sound += t1 - t0;
      if (f % 6 === 0) {
        const spent = (performance.now() - began) / 1000;
        o.onProgress({ done: (f + 1) / frames, spent, left: spent / (f + 1) * (frames - f - 1) });
        await new Promise((r) => { const c = new MessageChannel(); c.port1.onmessage = () => { c.port1.close(); r(); }; c.port2.postMessage(0); });
      }
    }
    await feedSound(Infinity);
    await output.finalize();
  } catch (err) {
    await output.cancel().catch(() => {});
    await out.discard();
    throw err;
  } finally {
    for (const r of readers) if (r) r.it.return().catch(() => {});
    if (chunks) chunks.return().catch(() => {});
    canvas.width = wasW; canvas.height = wasH;
  }
  const raw = await out.file();
  const seconds = (performance.now() - began) / 1000;
  return {
    file: new File([raw], `music-video-${w}x${h}.mp4`, { type: 'video/mp4' }),
    stats: { frames, fps, w, h, length: frames / fps, seconds, readMs: time.read / frames, makeMs: time.make / frames, soundMs: time.sound / frames, videoCodec, audioCodec, where: out.where }
  };
}

/* 40 ms down to nothing at the very end, or the song stops with a click. */
function fadeEnd(part, end) {
  const { buffer, timestamp } = part, sr = buffer.sampleRate, from = end - 0.04;
  if (timestamp + part.duration < from) return;
  for (let c = 0; c < buffer.numberOfChannels; c += 1) {
    const d = buffer.getChannelData(c);
    for (let i = Math.max(0, Math.floor((from - timestamp) * sr)); i < d.length; i += 1) d[i] *= Math.min(1, Math.max(0, (end - timestamp - i / sr) / 0.04));
  }
}
