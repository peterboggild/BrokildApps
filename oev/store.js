// Øv's memory on this phone or computer: the songs (their facts and their MP3s, a piece per group), the sets, the faders of
// each song and the settings. IndexedDB: it holds large pieces, and every browser has it.
const open = new Promise((ok, no) => {
  const r = indexedDB.open('ov', 1);
  r.onupgradeneeded = () => { const d = r.result; for (const s of ['songs', 'sound', 'kept']) d.createObjectStore(s); };
  r.onsuccess = () => ok(r.result); r.onerror = () => no(r.error);
});
const run = async (store, mode, f) => { const d = await open; return new Promise((ok, no) => { const t = d.transaction(store, mode), q = f(t.objectStore(store)); t.oncomplete = () => ok(q?.result); t.onabort = t.onerror = () => no(t.error ?? new Error('Could not be saved')); }); };
export const get = (store, key) => run(store, 'readonly', s => s.get(key));
export const all = store => run(store, 'readonly', s => s.getAll());
export const put = (store, key, v) => run(store, 'readwrite', s => s.put(v, key));
export const del = (store, key) => run(store, 'readwrite', s => s.delete(key));
export const delRange = (store, from, to) => run(store, 'readwrite', s => s.delete(IDBKeyRange.bound(from, to)));

/** The header of a song file, checked. */
export async function readHeader(blob) {
  const bad = () => new Error('This is not a song for Øv. In Spor: Song menu > Export… > Øv');
  if (blob.size < 12 || new TextDecoder().decode(await blob.slice(0, 4).arrayBuffer()) !== 'OV1\n') throw bad();
  const n = new DataView(await blob.slice(4, 8).arrayBuffer()).getUint32(0, true); if (n > 5e7 || 8 + n > blob.size) throw bad();
  let h; try { h = JSON.parse(await blob.slice(8, 8 + n).text()); } catch { throw bad(); }
  if (!Array.isArray(h.groups) || !h.id) throw bad();
  if (blob.size !== 8 + n + h.groups.reduce((a, g) => a + g.bytes, 0)) throw new Error(`${h.name} is not whole: only a part of the file came through. Fetch it again`);
  return { h, at: 8 + n };
}
/** Keep a song. `piece(k)` gives group k's MP3 (an ArrayBuffer); the song itself is written last, so half a song never shows. */
export async function keepSong(h, piece, say = () => {}) {
  const key = h.id + '|' + h.stamp;
  try { for (let k = 0; k < h.groups.length; k++) { say(k / h.groups.length); const b = await piece(k); if (b.byteLength !== h.groups[k].bytes) throw new Error(h.name + ': ' + h.groups[k].name + ' did not come through whole'); await put('sound', `${key}|${k}`, b); } }
  catch (e) { await delRange('sound', key + '|', key + '|~').catch(() => {}); throw e?.name === 'QuotaExceededError' ? new Error('There is no more room for songs here. Remove one, or make room on the phone') : e; }
  const old = await get('songs', h.id); await put('songs', h.id, h);
  if (old && old.stamp !== h.stamp) await delRange('sound', `${old.id}|${old.stamp}|`, `${old.id}|${old.stamp}|~`);
  say(1);
}
export const sound = (h, k) => get('sound', `${h.id}|${h.stamp}|${k}`);
export async function removeSong(h) { await del('songs', h.id); await delRange('sound', h.id + '|', h.id + '|~'); }
export const bytes = h => h.groups.reduce((a, g) => a + g.bytes, 0);
