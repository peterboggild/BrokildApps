// Øv: the band's songs at Cloudflare (oev/server/worker.js, storage R2; owner, entries 1087-1096). The band's password gives a
// ticket, kept here; the password itself is not. Songs can come as files too.
export const BASE = 'https://ov.kvantespor.workers.dev';
const KEY = 'ov.ticket';
let ticket = null; try { ticket = JSON.parse(localStorage.getItem(KEY)); } catch { /* none */ }
const base = () => { try { return localStorage.getItem('ov.base') || BASE; } catch { return BASE; } };         // (the tests point it at a server of their own)
export const ready = () => !!base(), signedIn = () => ready() && !!ticket, maySend = () => signedIn() && ticket.send === true;
const keep = t => { ticket = t; try { t ? localStorage.setItem(KEY, JSON.stringify(t)) : localStorage.removeItem(KEY); } catch { /* until the page closes */ } };
export const signOut = () => keep(null);

async function call(path, { method = 'GET', body, type } = {}) {
  let r; try { r = await fetch(base() + path, { method, body, headers: { ...(ticket ? { authorization: 'Bearer ' + ticket.t } : {}), ...(type ? { 'content-type': type } : {}) } }); } catch { throw new Error('No connection to the band’s songs'); }
  if (r.status === 401 && ticket) { signOut(); throw Object.assign(new Error('You are signed out: sign in again'), { signedOut: true }); }
  if (!r.ok) throw new Error((await r.json().catch(() => null))?.error ?? `The band’s songs did not answer (${r.status})`); return r;
}
const json = (path, o) => call(path, o).then(r => r.json());
export async function signIn(password) { keep(null); keep(await json('/login', { method: 'POST', type: 'application/json', body: JSON.stringify({ password }) })); }
/** codes by mail, when the server can send them */
export const byMail = () => json('/ways').then(w => w.mail === true, () => false), askCode = mail => json('/code', { method: 'POST', type: 'application/json', body: JSON.stringify({ mail }) });
export async function useCode(mail, code) { keep(null); keep(await json('/code/check', { method: 'POST', type: 'application/json', body: JSON.stringify({ mail, code }) })); }
export const myName = () => ticket?.name ?? null, people = () => json('/people'), putPerson = p => call('/people/' + p.id, { method: 'PUT', type: 'application/json', body: JSON.stringify(p) }), dropPerson = id => call('/people/' + id, { method: 'DELETE' });
/** signed in for a year, and from now again each week the app is used: nobody who uses it is signed out (owner, entry 1105) */
export async function renew() { if (signedIn() && +ticket.t.split('.')[0] - Date.now() < 358 * 864e5) keep(await json('/renew', { method: 'POST' })); }
/** every song: {id, name, stamp, frames, rate, bytes, groups: [{id, name, bytes}]} */
export const list = () => json('/songs');
export const head = x => json(`/songs/${x.id}/${x.stamp}/head`);
export const piece = (h, k) => call(`/songs/${h.id}/${h.stamp}/${k}`).then(r => r.arrayBuffer());
/** a song to the band: its pieces first, the head last, so a half-sent song is never seen */
export async function send(h, blob, say) { for (let k = 0; k < h.groups.length; k++) { say(k / h.groups.length); await call(`/songs/${h.id}/${h.stamp}/${k}`, { method: 'PUT', body: blob(k), type: 'audio/mpeg' }); } await call(`/songs/${h.id}/${h.stamp}/head`, { method: 'PUT', body: JSON.stringify(h), type: 'application/json' }); say(1); }
export const remove = id => call('/songs/' + id, { method: 'DELETE' });
/** the sets, shared by the band: ours are laid beside theirs, the newest of each kept. The result, or null when nothing is new here */
export async function sets(mine) {
  const theirs = await json('/sets'), m = new Map(theirs.map(s => [s.id, s])); let send = false, news = false; const own = new Map(mine.map(s => [s.id, s]));
  for (const s of mine) { const t = m.get(s.id); if (!t || (s.stamp ?? 0) > (t.stamp ?? 0)) { m.set(s.id, s); send = true; } }
  for (const [id, t] of m) if (own.get(id) !== t) news = true;
  if (send) await call('/sets', { method: 'PUT', type: 'application/json', body: JSON.stringify([...m.values()]) }); return news ? [...m.values()] : null;
}
