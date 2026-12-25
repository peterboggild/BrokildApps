/* Smoother slow motion: RIFE Slowmo, a program on this PC, makes the pictures between the filmed ones.
   It is asked at an address only this computer has, as Syn Render is. */
const AT = 'http://127.0.0.1:8097';
export const canHave = /Windows/.test(navigator.userAgent);

export async function lookFor(ms = 1500) {
  try { const h = await (await fetch(AT + '/api/hello', { signal: AbortSignal.timeout(ms), cache: 'no-store' })).json(); return h.app === 'rife-slowmo' ? h : null; } catch { return null; }
}
async function call(path, o = {}) {
  let r; try { r = await fetch(AT + path, { cache: 'no-store', ...o }); } catch (err) { if (err.name === 'AbortError') throw err; throw new Error('RIFE Slowmo does not answer. Is it still open?'); }
  const j = await r.json().catch(() => ({})); if (!r.ok) throw new Error(j.error || `RIFE Slowmo said ${r.status}`); return j;
}
/* The part of the file from start to end (seconds), `factor` times as many pictures, no larger than `short` on its short side.
   Gives { file, from, factor }: from = where in the old file the new one really begins. */
export async function make({ file, name, start, end, factor, short, signal, onProgress = () => {} }) {
  const q = new URLSearchParams({ name, start: start.toFixed(4), end: end.toFixed(4), factor, short });
  onProgress('Sending the clip to RIFE Slowmo', 0);
  await call('/api/slow?' + q, { method: 'POST', body: file, headers: { 'Content-Type': 'application/octet-stream' }, signal });
  try {
    for (;;) {
      await new Promise((r) => setTimeout(r, 500)); if (signal && signal.aborted) throw new DOMException('Stopped', 'AbortError');
      const j = await call('/api/job');
      if (j.state === 'error' || j.state === 'cancelled' || j.state === 'none') throw new Error(j.msg ? j.msg.split('\n')[0] : 'RIFE Slowmo stopped');
      if (j.state === 'done') {
        onProgress('Fetching the new clip', 1);
        const r = await fetch(AT + '/result', { signal }); if (!r.ok) throw new Error('The new clip could not be fetched');
        return { file: new File([await r.blob()], j.name || 'smooth.mp4', { type: 'video/mp4' }), from: j.from, factor };
      }
      onProgress(/^Interpolating/.test(j.stage) ? 'Making the pictures in between' : j.stage, /^Interpolating/.test(j.stage) && j.total ? j.done / j.total : 0);
    }
  } catch (err) { if (err.name === 'AbortError') fetch(AT + '/api/cancel', { method: 'POST' }).catch(() => {}); throw err; }
}
