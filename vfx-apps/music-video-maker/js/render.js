/* The render: every frame at full quality, one at a time, into an MP4. */
import {
  Output, Mp4OutputFormat, StreamTarget, BufferTarget, CanvasSource, AudioBufferSource,
  getFirstEncodableVideoCodec, getFirstEncodableAudioCodec
} from '../vendor/mediabunny.min.js';
import { layersAt, placeOf } from './timeline.js';
import { films, shut, fitSize, fileTime } from './media.js';
import { Mix } from './sound.js';
import { stillPicture } from './layers.js';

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

/* Bits a second. High is for what will be cut or packed again elsewhere. */
export const bitsFor = (w, h, fps, high) => Math.min(high ? 120e6 : 60e6, Math.round(w * h * fps * (high ? 0.38 : 0.2)));

/* o: { project, assets, song, compositor, w, h, fps, from, to, signal, onProgress } */
export async function render(o) {
  const { project: p, assets, song, compositor: comp, w, h, fps, from, to, signal } = o;
  const bitrate = bitsFor(w, h, fps, o.high);
  // The chip made for encoding is several times quicker than doing it in software; where there is none, software does.
  let hardwareAcceleration = 'prefer-hardware', videoCodec = await getFirstEncodableVideoCodec(['avc', 'hevc'], { width: w, height: h, bitrate, hardwareAcceleration }).catch(() => null);
  if (!videoCodec) { hardwareAcceleration = 'no-preference'; videoCodec = await getFirstEncodableVideoCodec(['avc', 'hevc', 'vp9', 'av1'], { width: w, height: h, bitrate }); }
  if (!videoCodec) throw new Error(`This browser cannot make a ${w} × ${h} video. Try 720p.`);
  let audioCodec = null;
  const mix = new Mix({ project: p, assets, song, from, to });
  if (mix.any) {
    const can = (sampleRate) => getFirstEncodableAudioCodec(['aac', 'opus'], { numberOfChannels: 2, sampleRate, bitrate: 256e3 });
    audioCodec = await can(mix.rate);
    if (!audioCodec) { mix.rate = 48000; audioCodec = await can(48000); }
    if (!audioCodec) throw new Error('This browser cannot write sound into a video.');
  }

  const frames = Math.max(1, Math.round((to - from) * fps));
  const timeOf = (f) => from + (f + 0.5) / fps; // the middle of the frame, so a cut on the beat falls cleanly
  // Which source moment each clip must deliver, in order: lets the decoder run straight through.
  const need = [...p.clips, ...p.over].map(() => []), first = p.clips.length, overNo = (item) => first + p.over.indexOf(item);
  const begins = [], want = (i, f, t) => { begins[i] ??= f; need[i].push(t); };
  for (let f = 0; f < frames; f += 1) {
    const now = layersAt(p, timeOf(f));
    for (const l of now.layers) want(l.clip, f, fileTime(assets[p.clips[l.clip].asset], l.src));
    for (const o of now.over) if (o.item.kind === 'video') want(overNo(o.item), f, fileTime(assets[o.item.asset], o.src));
  }
  const readers = need.map((times, i) => (times.length
    ? { left: times.length, a: assets[(p.clips[i] || p.over[i - first]).asset], it: films(assets[(p.clips[i] || p.over[i - first]).asset]).list(times) } : null));

  // Decoder, graphics chip and encoder are three machines that work side by side, so each picture is asked for while the one before is
  // drawn, and a clip's decoder is started a little before the clip begins.
  const ask = (r) => { r.next = r.it.next(); r.next.catch(() => {}); };
  const soon = Math.round(fps * (o.strong ? 1 : 0.4)), starts = new Map();
  need.forEach((times, i) => { if (times.length) { const f = Math.max(0, begins[i] - soon); starts.set(f, [...(starts.get(f) || []), readers[i]]); } });

  const out = await openTarget();
  const output = new Output({ format: new Mp4OutputFormat({ fastStart: false }), target: out.target });
  const canvas = comp.canvas;
  const wasW = canvas.width, wasH = canvas.height;
  canvas.width = w; canvas.height = h;
  comp.forgetTrails(); comp.effort = o.fine ? 'fine' : 'quick';
  const video = new CanvasSource(canvas, { codec: videoCodec, bitrate, keyFrameInterval: 2, hardwareAcceleration });
  output.addVideoTrack(video, { frameRate: fps });
  let audio = null;
  if (audioCodec) {
    audio = new AudioBufferSource({ codec: audioCodec, bitrate: 256e3 });
    output.addAudioTrack(audio);
    mix.start();
  }
  // The pictures now in use stay at hand: if the phone takes the graphics away in the middle, they are sent once more.
  const held = [], show = (g) => (g.sample ? comp.film(g.slot, g.sample, g.a, fitSize(g.a, w, h, g.i < first ? placeOf(p.clips[g.i]).scale : p.over[g.i - first].scale), `render ${g.i} ${g.timestamp}`, g.o) : comp.upload(g.slot, g.canvas, `render ${g.i} ${g.timestamp}`, g.o));
  let rescued = 0;
  const onrestore = comp.onrestore; comp.onrestore = null; // the preview keeps away until the render is done
  const shoot = async (f, t, now) => {
    for (let tries = 0; ; tries += 1) {
      let err = null;
      if (!comp.gl.isContextLost() && !comp.lost) try { const a = performance.now(); comp.draw(p, t, now); if (comp.gl.isContextLost()) throw new DOMException('graphics lost', 'InvalidStateError'); const b = performance.now(); await video.add(f / fps, 1 / fps); time.draw += b - a; time.encode += performance.now() - b; return; } catch (e) { err = e; }
      if (err && err.name !== 'InvalidStateError' && !comp.gl.isContextLost()) throw err;
      stop();
      while (document.hidden) { await new Promise((r) => setTimeout(r, 300)); stop(); } // another app is in front: graphics come back with the page
      if (tries > 5) throw new Error(`The phone took the graphics away, most likely from lack of memory. ${h > 720 && w > 720 ? 'Try 720p, and close' : 'Close'} other apps.`);
      rescued += 1; console.info('render', `picture ${f} once more: ${err ? err.message : 'graphics lost'}`);
      for (let k = 0; k < 40 && (comp.lost || comp.gl.isContextLost()); k += 1) await new Promise((r) => setTimeout(r, 100));
      await new Promise((r) => setTimeout(r, 60 * (tries + 1)));
      if (canvas.width !== w || canvas.height !== h) { canvas.width = w; canvas.height = h; }
      if (!comp.lost) { for (const s of comp.slots) s.key = null; for (const g of held) if (g) show(g); for (const { item } of now.over) lay(item); }
    }
  };
  const lay = (item) => { if (item.kind === 'fx' || item.fractal) return true; const still = stillPicture(item, assets); if (still) comp.upload(2 + item.lane, still.canvas, 'render ' + still.key, { item: item.id, alpha: true, k: still.k }); return !!still; };
  const time = { read: 0, make: 0, sound: 0, send: 0, draw: 0, encode: 0 };
  const began = performance.now();
  const stop = () => { if (signal && signal.aborted) throw new DOMException('Stopped', 'AbortError'); };

  const feedSound = async (until) => {
    while (audio && mix.time < until) {
      const two = await mix.next();
      if (!two) return;
      const b = new AudioBuffer({ length: two[0].length, numberOfChannels: 2, sampleRate: mix.rate });
      two.forEach((d, c) => b.copyToChannel(d, c));
      await audio.add(b);
    }
  };

  try {
    await output.start();
    for (let f = 0; f < frames; f += 1) {
      stop();
      for (const r of starts.get(f) || []) if (!r.next && r.left) ask(r);
      const t = timeOf(f), now = layersAt(p, t), { layers } = now;
      let t0 = performance.now();
      const read = async (i, slot, o) => {
        const r = readers[i], { value } = await (r.next || r.it.next()); r.next = null;
        if (value) { shut(held[slot]); held[slot] = Object.assign(value, { slot, i, a: r.a, o }); const a = performance.now(); show(value); time.send += performance.now() - a; }
        r.left -= 1;
        if (r.left) ask(r); else await r.it.return(); // let its decoder go: phones have few
      };
      for (let s = 0; s < layers.length; s += 1) await read(layers[s].clip, s);
      for (const { item } of now.over) {
        if (!lay(item)) await read(overNo(item), 2 + item.lane, { item: item.id });
      }
      let t1 = performance.now(); time.read += t1 - t0;
      await shoot(f, t, now);
      t0 = performance.now(); time.make += t0 - t1;
      await feedSound(from + (f + 1) / fps + 0.5);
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
    for (const r of readers) if (r) { if (r.next) r.next.then((x) => shut(x.value)).catch(() => {}); r.it.return().catch(() => {}); }
    comp.onrestore = onrestore; comp.effort = 'still';
    held.forEach(shut);
    await mix.close();
    comp.forgetTrails();
    canvas.width = wasW; canvas.height = wasH;
  }
  const raw = await out.file();
  const seconds = (performance.now() - began) / 1000;
  return {
    file: new File([raw], `music-video-${w}x${h}.mp4`, { type: 'video/mp4' }),
    stats: { frames, fps, w, h, length: frames / fps, seconds, readMs: (time.read - time.send) / frames, sendMs: time.send / frames, drawMs: time.draw / frames, encodeMs: time.encode / frames, hardware: hardwareAcceleration === 'prefer-hardware', makeMs: time.make / frames, soundMs: time.sound / frames, videoCodec, audioCodec, where: out.where, rescued }
  };
}
