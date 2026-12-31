/* The movie into an MP4, one picture at a time, with the phone's own video encoder. */
import { Output, Mp4OutputFormat, StreamTarget, BufferTarget, CanvasSource, getFirstEncodableVideoCodec } from '../syn/vendor/mediabunny.min.js';
import { at, prepare, framesIn, breathed, pose } from './movie.js';
const PREFIX = 'fractal-movie-', wait = (ms) => new Promise((r) => setTimeout(r, ms));
const breathe = () => new Promise((r) => { const c = new MessageChannel(); c.port1.onmessage = () => { c.port1.close(); r(); }; c.port2.postMessage(0); });

/* Straight to the browser's own storage where it can, so that a long movie need not fit in memory. */
async function place() {
  try {
    const dir = await navigator.storage.getDirectory();
    for await (const name of dir.keys()) if (name.startsWith(PREFIX)) await dir.removeEntry(name).catch(() => {});
    const name = PREFIX + Date.now() + '.mp4', handle = await dir.getFileHandle(name, { create: true }), writable = await handle.createWritable();
    return { target: new StreamTarget(writable, { chunked: true, chunkSize: 4 * 1024 * 1024 }), file: () => handle.getFile(), discard: () => dir.removeEntry(name).catch(() => {}) };
  } catch { const target = new BufferTarget(); return { target, file: async () => new Blob([target.buffer], { type: 'video/mp4' }), discard: async () => {} }; }
}
/* o: { keys, between, fps, W, H, effort, scale, smooth, breath, vr, name, stop() }; progress(0..1, text). Stopped on the way, it gives what is done. */
export async function film(engine, o, progress) {
  const { W, H, fps } = o, canvas = engine.canvas, was = [canvas.width, canvas.height], movie = prepare(o.keys), frames = framesIn(o.keys.length, o.between);
  const bitrate = Math.min(80e6, Math.max(4e6, Math.round(W * H * fps * 0.25))), size = { width: W, height: H, bitrate };
  let hardwareAcceleration = 'prefer-hardware', codec = await getFirstEncodableVideoCodec(['avc', 'hevc'], { ...size, hardwareAcceleration }).catch(() => null);
  if (!codec) { hardwareAcceleration = 'no-preference'; codec = await getFirstEncodableVideoCodec(['avc', 'hevc', 'vp9', 'av1'], size).catch(() => null); }
  if (!codec) throw new Error('codec');
  const out = await place(), output = new Output({ format: new Mp4OutputFormat({ fastStart: false }), target: out.target });
  let done = 0;
  try {
    canvas.width = W; canvas.height = H; engine.forget(); engine.comp.forgetTrails();
    const video = new CanvasSource(canvas, { codec, bitrate, keyFrameInterval: 2, hardwareAcceleration }); output.addVideoTrack(video, { frameRate: fps }); await output.start();
    const began = performance.now(); let bad = 0, waited = 0;
    while (done < frames && !o.stop()) {
      if (document.hidden) { await wait(300); continue; } // another app is in front: the graphics come back with the page
      let ok = false;
      if (!engine.gone) try {
        const m_ = breathed(at(movie, done / o.between, o.smooth), done / fps, o.breath);
        ok = engine.film({ ...m_, time: done / fps }, o.effort, o.scale, false, o.vr ? { ...o.vr, far: pose(m_.f).D } : null);
        if (ok && !engine.gone) await video.add(done / fps, 1 / fps); else ok = false; // in the same breath as it was drawn, or the picture is gone
      } catch (err) { if (!engine.gone && err.name !== 'InvalidStateError') throw err; ok = false; bad += 1; }
      if (!ok) {
        if (engine.gone) bad += 1; else { waited += 1; progress(done / frames, 'Preparing the shape'); }
        if (bad > 60) throw new Error('lost'); if (waited > 900) throw new Error('shape');
        await wait(100); continue;
      }
      bad = waited = 0; done += 1;
      const left = (performance.now() - began) / done * (frames - done) / 1000;
      progress(done / frames, `Frame ${done} of ${frames}` + (done < 3 ? '' : left > 90 ? `, about ${Math.round(left / 60)} min left` : `, about ${Math.max(1, Math.ceil(left / 5) * 5)} s left`));
      await breathe();
    }
    if (!done) throw new Error('stop');
    progress(done / frames, 'Saving'); await output.finalize();
  } catch (err) { await output.cancel().catch(() => {}); await out.discard(); throw err; }
  finally { canvas.width = was[0]; canvas.height = was[1]; engine.forget(); engine.comp.forgetTrails(); engine.letGo(); }
  return { file: new File([await out.file()], `FractalViewer movie ${W}x${H}${o.name || ''}.mp4`, { type: 'video/mp4' }), frames: done, all: frames };
}
