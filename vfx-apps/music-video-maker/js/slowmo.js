/* Smoother slow motion: Syn++, the program on this PC (native/src/slow.cpp), makes the pictures between the filmed ones with RIFE. */
import { call, putClip, nameOf } from './native.js';

/* The part of the file from start to end (seconds), `factor` times as many pictures, no larger than `short` on its short side.
   Gives { file, from, factor }: from = where in the old file the new one really begins. */
export async function make({ file, name, start, end, factor, short, signal, onProgress = () => {} }) {
  onProgress('Copying the clip', 0); const clip = await putClip(await nameOf(file), file, signal);
  const { id } = await call('/slow', { method: 'POST', signal, body: JSON.stringify({ clip, name, start, end, factor, short }) });
  try {
    for (;;) {
      await new Promise((r) => setTimeout(r, 400)); if (signal && signal.aborted) throw new DOMException('Stopped', 'AbortError');
      const j = await call('/slow/' + id);
      if (j.error || j.stopped) throw new Error(j.error || 'Syn++ stopped');
      if (j.finished) {
        onProgress('Fetching the new clip', 1);
        const r = await fetch('http://127.0.0.1:47810/slow/' + id + '/file', { signal, cache: 'no-store' }); if (!r.ok) throw new Error('The new clip could not be fetched');
        return { file: new File([await r.blob()], j.name || 'smooth.mp4', { type: 'video/mp4' }), from: j.from, factor, repaired: j.repaired };
      }
      onProgress(j.stage, j.total ? j.done / j.total : 0);
    }
  } catch (err) { call('/slow/' + id, { method: 'DELETE' }).catch(() => {}); throw err; }
}
