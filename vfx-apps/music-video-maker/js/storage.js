/* Projects in the browser's private storage on this device, and as one file that holds everything.
   projects/<id>.json   the edit, its name, and which files it needs
   media/<key>          copies of songs and photos, and of clips where they could not be found again, or when that is asked for
   Clips are otherwise only pointed to. Chrome and Edge on a computer can keep a link to a file (a handle, kept in
   IndexedDB); everywhere else, an iPhone above all, a page may not, and the clip has to be picked again. */
const MARK = 'BVPROJ01'; // the first eight bytes of a project file, then the length of the description, the description, the files
const PIECE = 4 << 20;
let root;
async function dir(name) { root = root || await navigator.storage.getDirectory(); return root.getDirectoryHandle(name, { create: true }); }
async function write(where, name, blob) {
  const w = await (await (await dir(where)).getFileHandle(name, { create: true })).createWritable();
  // The new file takes the old one's place only when it is whole.
  // A piece at a time: as one stream, Safari may take a whole clip into memory.
  try { for (let at = 0; at < blob.size; at += PIECE) await w.write(await blob.slice(at, at + PIECE).arrayBuffer()); await w.close(); } catch (err) { await w.abort().catch(() => {}); throw err; }
}
const plain = (id) => { if (!/^[a-z0-9-]{1,64}$/i.test(id)) throw new Error('bad name in storage'); return id; };

export const newKey = () => (crypto.randomUUID ? crypto.randomUUID() : [...crypto.getRandomValues(new Uint8Array(16))].map((b) => b.toString(16).padStart(2, '0')).join(''));
export async function works() { try { const f = await (await dir('projects')).getFileHandle('test', { create: true }); const ok = !!f.createWritable; await (await dir('projects')).removeEntry('test'); return ok; } catch { return false; } }

export const putMedia = (key, file) => write('media', plain(key), file);
export async function media(key, name, type) {
  let f;
  try { f = await (await (await dir('media')).getFileHandle(plain(key))).getFile(); } catch { throw new Error(`“${name}” is missing from this browser's storage`); }
  return new File([f], name, { type });
}
export const putProject = (r) => write('projects', plain(r.id) + '.json', new Blob([JSON.stringify(r)]));
export async function project(id) { return JSON.parse(await (await (await (await dir('projects')).getFileHandle(plain(id) + '.json')).getFile()).text()); }
/* Newest first. One that cannot be read is left alone, not shown. */
export async function projects() {
  const out = [];
  for await (const name of (await dir('projects')).keys()) if (name.endsWith('.json')) try { const r = await project(name.slice(0, -5)); if (r.files) out.push(r); } catch { /* unreadable */ }
  return out.sort((a, b) => b.changed - a.changed);
}
export async function dropProject(id) { await (await dir('projects')).removeEntry(plain(id) + '.json'); }
/* Let go of copies no project uses. keep = keys in use right now. */
export async function sweep(keep) {
  const d = await dir('projects'), used = new Set(keep), links = new Set(keep);
  for await (const name of d.keys()) { let r; try { r = await project(name.slice(0, -5)); } catch { return; } for (const f of r.files || []) { links.add(f.key); if (!f.ref) used.add(f.key); } } // unsure: delete nothing
  const m = await dir('media'), gone = [];
  for await (const name of m.keys()) if (!used.has(name)) gone.push(name);
  for (const name of gone) await m.removeEntry(name).catch(() => {});
  for (const k of await link('getAllKeys')) if (!links.has(k)) await link('delete', k);
}

/* Links to files on a computer. */
let db;
function link(what, ...a) {
  db = db || new Promise((ok, no) => { const q = indexedDB.open('links', 1); q.onupgradeneeded = () => q.result.createObjectStore('files'); q.onsuccess = () => ok(q.result); q.onerror = () => no(q.error); });
  return db.then((d) => new Promise((ok, no) => { const q = d.transaction('files', ['put', 'delete'].includes(what) ? 'readwrite' : 'readonly').objectStore('files')[what](...a); q.onsuccess = () => ok(q.result); q.onerror = () => no(q.error); }));
}
export const keepLink = (key, handle) => link('put', handle, key).catch(() => {});
export const dropLink = (key) => link('delete', key).catch(() => {});
/* The linked file, or null; why.gone says that it is no longer there, and not just that the browser said no.
   ask = may show the browser's question, which needs a click. */
export async function linked(key, ask, why = {}) {
  try {
    const h = await link('get', key);
    if (!h) return null;
    const o = { mode: 'read' };
    if (await h.queryPermission(o) !== 'granted' && !(ask && await h.requestPermission(o) === 'granted')) return null;
    return await h.getFile();
  } catch (err) { why.gone = err.name === 'NotFoundError'; return null; }
}
export const hasLink = async (key) => !!(await link('get', key).catch(() => null));

/* The files are only pointed to, not read into memory. */
export async function pack(r, fileOf) {
  const files = await Promise.all(r.files.map((f) => (f.ref ? fileOf(f.id) : media(f.key, f.name, f.type))));
  const head = new TextEncoder().encode(JSON.stringify({ ...r, files: r.files.map((f, i) => ({ ...f, ref: false, size: files[i].size })) }));
  const n = new Uint8Array(4); new DataView(n.buffer).setUint32(0, head.length);
  return new Blob([MARK, n, head, ...files], { type: 'application/octet-stream' });
}
/* Reads a project file, copies its files in, and gives back a new project of that name. */
export async function unpack(file, tell) {
  const wrong = () => new Error('this is not a project file, or it is damaged');
  if (await file.slice(0, 8).text() !== MARK) throw wrong();
  const n = new DataView(await file.slice(8, 12).arrayBuffer()).getUint32(0);
  if (!n || n > 5e7 || 12 + n > file.size) throw wrong();
  let r; try { r = JSON.parse(await file.slice(12, 12 + n).text()); } catch { throw wrong(); }
  if (!r || !Array.isArray(r.files) || !r.project) throw wrong();
  let at = 12 + n; const files = [], put = [];
  if (r.files.some((f) => !f || typeof f.name !== 'string' || typeof f.id !== 'string' || !Number.isSafeInteger(f.size) || f.size < 0) || at + r.files.reduce((s, f) => s + f.size, 0) !== file.size) throw wrong();
  try {
    for (const f of r.files) {
      const key = newKey(); put.push(key);
      tell(files.length + 1, r.files.length);
      await putMedia(key, file.slice(at, at + f.size)); at += f.size;
      files.push({ ...f, key, ref: false });
    }
  } catch (err) { const m = await dir('media'); for (const k of put) await m.removeEntry(k).catch(() => {}); throw err; }
  return { ...r, id: newKey(), files, changed: Date.now() };
}
