// Øv: the band's songs to practise with (owner, entries 1084-1096). Two pages: the sets and the songs (here), and one song
// playing, with a fader for each group (play.js). Everything it needs is on the phone once a song has been fetched.
import * as store from './store.js'; import * as cloud from './cloud.js';
import { Engine } from './engine.js'; import { schemes, SYSTEM, use } from './schemes.js';
import { $, h, mmss, size, secs, plural, here, say, sheet, menu, sure, ask } from './ui.js';
import { drawPlay, playing, openSong } from './play.js'; import { standStill } from './guard.js';
export const VERSION = '0.1.0';
const root = $('#app'), byName = (a, b) => a.name.localeCompare(b.name, 'da');

// ---------- what is kept
const prefs = { scheme: 'studio', me: null, without: false, count: 1, every: false, click: 0.7, metro: false, onward: true, gap: 5, awake: true };
let songs = new Map(), sets = [], mixes = {}, far = [];          // far: what the band has shared, when signed in
const keepPrefs = () => store.put('kept', 'prefs', prefs), keepSets = () => store.put('kept', 'sets', sets);
const engine = new Engine((err, ended) => { if (err) say(err.message); ended && playing.page ? playing.page.finished() : playing.page?.state(); });
const clicks = () => engine.setClick({ on: prefs.metro, level: prefs.click, count: prefs.count, every: prefs.every });
const newId = () => Date.now().toString(36) + Math.random().toString(36).slice(2, 7);
/** a song by its id: here, or only at the band's */
const songOf = id => songs.get(id) ?? far.find(x => x.id === id);
Object.assign(playing, { engine, prefs, keepPrefs, clicks, has: id => songs.has(id), song: id => songs.get(id), setName: () => sets.find(s => '#/set/' + s.id === playing.from)?.name ?? 'the set', mix: id => mixes[id] ??= {}, keepMixes: () => store.put('kept', 'mixes', mixes), gear, root });

function gear() { return h('button', { class: 'round', 'aria-label': 'Settings', title: 'Settings', onclick: settings }, h('span', { class: 'gear', 'aria-hidden': 'true' }, '⚙\uFE0E')); }
async function settings() {
  const seg = (label, list, now, set) => h('div', { class: 'row' }, h('span', { class: 'lab' }, label), h('div', { class: 'seg', role: 'radiogroup', 'aria-label': label },
    list.map(([v, t]) => h('button', { role: 'radio', 'aria-checked': String(v === now), onclick: e => { set(v); for (const b of e.currentTarget.parentNode.children) b.setAttribute('aria-checked', String(b === e.currentTarget)); } }, t))));
  const tick = (label, key, after = () => {}) => h('label', { class: 'tick' }, h('input', { type: 'checkbox', checked: prefs[key], onchange: e => { prefs[key] = e.target.checked; keepPrefs(); after(); } }), h('span', {}, label));
  const parts = new Map(); for (const s of [...songs.values(), ...far]) for (const g of s.groups ?? []) parts.set(g.id, g.name);
  const room = await navigator.storage?.estimate?.().catch(() => null), used = [...songs.values()].reduce((a, s) => a + store.bytes(s), 0);
  const look = (id, label) => h('label', {}, h('input', { type: 'radio', name: 'scheme', checked: prefs.scheme === id, onchange: () => { prefs.scheme = id; use(id); keepPrefs(); try { localStorage.setItem('kvantespor.look', id); } catch { /* here only */ } } }),
    h('i', { style: `background:linear-gradient(135deg,${id === 'system' ? '#0e1013 50%,#f4f2ee 50%' : `${schemes[id].color.bg} 50%,${schemes[id].color.accent} 50%`})` }), label);
  const secs_ = h('input', { type: 'number', class: 'secs', min: '0', max: '300', step: '1', inputmode: 'numeric', value: String(prefs.gap), disabled: !prefs.onward, onchange: e => { prefs.gap = Math.max(0, Math.min(300, Math.round(+e.target.value) || 0)); e.target.value = prefs.gap; keepPrefs(); } });
  const d = sheet('Settings', [
    h('h3', {}, 'My part'), h('label', { class: 'field' }, h('span', {}, 'What you play. “Without me” takes it out of the song'),
      h('select', { onchange: e => { prefs.me = e.target.value || null; if (!prefs.me) prefs.without = false; keepPrefs(); playing.page?.mix(); } }, h('option', { value: '' }, parts.size ? 'Not chosen' : 'Add a song first'), [...parts].map(([id, n]) => h('option', { value: id, selected: prefs.me === id }, n)))),
    h('h3', {}, 'Count-in and metronome'), seg('Count-in', [[0, 'Off'], [1, '1 bar'], [2, '2 bars']], prefs.count, v => { prefs.count = v; keepPrefs(); clicks(); playing.page?.state(); }),
    tick('Count in again at every turn of a loop', 'every', clicks),
    h('label', { class: 'field' }, h('span', {}, 'How loud the clicks are'), h('input', { type: 'range', min: '0.1', max: '1', step: '0.01', value: String(prefs.click), oninput: e => { prefs.click = +e.target.value; keepPrefs(); clicks(); } })),
    h('h3', {}, 'Playing'), tick('In a set, go on with the next song by itself', 'onward', () => { secs_.disabled = !prefs.onward; }), h('label', { class: 'row' }, h('span', { class: 'lab grow' }, 'Seconds between the songs'), secs_), tick('Keep the screen on while a song plays', 'awake', () => playing.page?.state()),
    cloud.ready() && [h('h3', {}, 'The band’s songs'), cloud.signedIn() ? h('div', { class: 'row' }, h('span', { class: 'grow' }, `Signed in${cloud.myName() ? ' as ' + cloud.myName() : ''}${cloud.maySend() ? '; you can send songs' : ''}`), cloud.maySend() && h('button', { onclick: () => { d.shut(); people(); } }, 'People…'), h('button', { onclick: () => { cloud.signOut(); far = []; d.shut(); draw(); } }, 'Sign out')) : h('button', { onclick: () => { d.shut(); signIn(); } }, 'Sign in…')],
    h('h3', {}, 'Colours'), h('div', { class: 'schemes', role: 'radiogroup', 'aria-label': 'Colours' }, Object.entries(schemes).map(([id, s]) => look(id, s.label)), look('system', SYSTEM)),
    h('h3', {}, 'On this ' + here()), h('p', { class: 'dim' }, `${plural(songs.size, 'song')}${used ? ', ' + size(used) : ''}.${room?.quota ? ` Room for about ${size(Math.max(1e6, room.quota - room.usage))} more.` : ''}`),
    h('p', { class: 'dim' }, `Øv ${VERSION}, one of the Kvantespor programs`)]);
}

// ---------- songs in
async function addFiles(files) {
  const list = [...files]; if (!list.length) return; let n = 0, last = null; navigator.storage?.persist?.().catch(() => {});
  for (const f of list) {
    try {
      const { h: head, at } = await store.readHeader(f), old = songs.get(head.id);
      await store.keepSong(head, k => f.slice(at + head.groups[k].at, at + head.groups[k].at + head.groups[k].bytes).arrayBuffer(), p => say(`${head.name}: ${Math.round(p * 100)} %`, true));
      songs.set(head.id, head); n++; last = [head, old];
      if (cloud.signedIn() && cloud.maySend()) await sendUp(f);
    } catch (e) { draw(); say(e.message); if (f === list.at(-1)) return; await new Promise(r => setTimeout(r, 3000)); }
  }
  draw(); if (n) say(n > 1 ? `${n} songs added` : last[1] ? `${last[0].name} is now the newer version` : `${last[0].name} added`);
}
async function sendUp(f) {
  const { h: head, at } = await store.readHeader(f);
  await cloud.send(head, k => f.slice(at + head.groups[k].at, at + head.groups[k].at + head.groups[k].bytes), p => say(`Sending ${head.name} to the band: ${Math.round(p * 100)} %`, true)); await sync();
}
const pick = () => { const i = h('input', { type: 'file', multiple: true, onchange: () => addFiles(i.files) }); i.click(); };
const fetching = new Map();
/** a song the band has shared, brought here (a second call waits for the first) */
function bring(id) {
  if (fetching.has(id)) return fetching.get(id);
  const x = far.find(y => y.id === id); if (!x) return Promise.reject(new Error('That song is not there any more'));
  const job = (async () => { const head = await cloud.head(x); await store.keepSong(head, k => cloud.piece(head, k), p => { for (const b of document.querySelectorAll('.fetch')) if (b.dataset.fetch === id) b.style.setProperty('--part', p); }); songs.set(id, head); })().finally(() => { fetching.delete(id); drawSoon(); });
  fetching.set(id, job); drawSoon(); navigator.storage?.persist?.().catch(() => {}); return job;
}
const bringNow = x => bring(x.id).then(() => say(`${x.name} is here now`)).catch(e => say(e.message));
// signing in: a code by mail when the server sends them, or the band's password. On a phone one leaves to read the mail and may come
// back to a page opened afresh: the address is remembered for as long as the code lives, and the question asked again
const PASS = Symbol('password'), waiting = { get: () => { try { const w = JSON.parse(localStorage.getItem('ov.code')); return w && w.at > Date.now() - 9 * 6e4 ? w.mail : null; } catch { return null; } }, set: mail => { try { mail ? localStorage.setItem('ov.code', JSON.stringify({ mail, at: Date.now() })) : localStorage.removeItem('ov.code'); } catch { /* not kept */ } } };
async function signIn(was = '') { if (waiting.get()) return typeCode(waiting.get()); if (!await cloud.byMail()) return password(); const m = await ask('The band’s songs', 'Your mail address', was, 'Send me a code', 'email', ['Password instead', PASS]); if (m === PASS) return password(); if (!m) return; try { await cloud.askCode(m); waiting.set(m); } catch (e) { return say(e.message); } return typeCode(m); }
async function typeCode(m) {
  for (;;) { const c = await ask('Look in your mail, and in spam', `Six digits are on their way to ${m}, if it is on the band’s list. They come from kode@kvantespor.xyz and often land in the spam folder`, '', 'Sign in', 'code', ['New code', PASS]); if (c === PASS) { waiting.set(null); return signIn(m); } if (!c) { waiting.set(null); return; } try { await cloud.useCode(m, c); break; } catch (e) { say(e.message); } }
  waiting.set(null); await sync(); say(`Welcome, ${cloud.myName()}`); draw();
}
async function password() { const p = await ask('The band’s songs', 'The band’s password', '', 'Sign in', 'password'); if (!p) return; try { await cloud.signIn(p); await sync(); say('Signed in'); } catch (e) { say(e.message); } draw(); }
/** who may sign in by mail */
async function people() {
  let list; try { list = await cloud.people(); } catch (e) { return say(e.message); } let d;
  const change = async f => { try { await f(); d.shut(); people(); } catch (e) { say(e.message); } };
  const edit = p => { const n = h('input', { value: p.name ?? '', 'aria-label': 'Name' }), m = h('input', { type: 'email', value: p.mail ?? '', 'aria-label': 'Mail address' }), s = h('input', { type: 'checkbox', checked: !!p.send }); const q = sheet(p.mail ? p.name : 'Invite', [h('label', { class: 'field' }, h('span', {}, 'Name'), n), h('label', { class: 'field' }, h('span', {}, 'Mail address'), m), h('label', { class: 'tick' }, s, h('span', {}, 'May also send and take away songs, and change this list'))], [p.mail && h('button', { class: 'warn', onclick: async () => { q.shut(); if (await sure(`Take ${p.name} off the list?`, 'They are signed out everywhere. Songs already on their phone stay there.', 'Take off')) change(() => cloud.dropPerson(p.id)); } }, 'Take off'), h('button', { class: 'go', onclick: () => change(async () => { await cloud.putPerson({ id: p.id, name: n.value, mail: m.value, send: s.checked }); q.shut(); }) }, 'Save')]); };
  d = sheet('Who may sign in', [list.length ? h('ul', { class: 'songs' }, list.sort(byName).map(p => h('li', { class: 'song' }, h('button', { class: 'main', onclick: () => edit(p) }, h('b', {}, p.name), h('span', {}, p.mail + (p.send ? ' · may send songs' : '')))))) : h('p', { class: 'dim' }, 'Nobody yet.')], h('button', { class: 'go', onclick: () => edit({ id: newId() }) }, 'Invite…'));
}
/** the band's list and shared sets, when there is a connection; without one, what is here goes on working */
async function sync() {
  if (!cloud.signedIn()) return;
  cloud.renew().catch(() => {}); navigator.storage?.persist?.().catch(() => {});
  try { far = await cloud.list(); store.put('kept', 'far', far); const m = await cloud.sets(sets); if (m) { sets = m; keepSets(); } drawSoon(); } catch (e) { if (e.signedOut) { say(e.message); drawSoon(); } }
}
const touchSet = s => { s.stamp = Date.now(); keepSets(); if (cloud.signedIn()) cloud.sets(sets).then(m => { if (m) { sets = m; keepSets(); } }).catch(() => {}); };

// ---------- the first page: sets and songs
const liveSets = () => sets.filter(s => !s.gone), total = s => s.songs.map(songOf).filter(Boolean).reduce((a, x) => a + secs(x), 0);
function songRow(x, i, list, from, { grip, items }) {
  const mine = songs.get(x.id), newer = mine && far.find(y => y.id === x.id && y.stamp > mine.stamp), busy = fetching.has(x.id);
  return h('li', { class: 'song' + (mine ? '' : ' away') }, grip, h('button', { class: 'main', onclick: () => mine ? openSong(list, i, from) : bringNow(x) }, h('b', {}, x.name), h('span', {}, [mmss(secs(x)), mine ? null : size(x.bytes ?? 0), newer ? 'a newer one is ready' : null].filter(Boolean).join(' · '))),
    (!mine || newer) && h('button', { class: 'round fetch' + (busy ? ' busy' : ''), 'data-fetch': x.id, 'aria-label': (busy ? 'Fetching ' : 'Fetch ') + x.name, onclick: () => bringNow(x) }, h('span', {}, '↓')),
    h('button', { class: 'round quiet', 'aria-label': `More for ${x.name}`, onclick: () => menu(x.name, items) }, '⋯'));
}
function allSongs() { const m = new Map(far.map(x => [x.id, x])); for (const s of songs.values()) m.set(s.id, s); return [...m.values()].sort(byName); }
const makeSet = async (with_ = []) => { const n = await ask('New set', 'Name', '', 'Make it'); if (!n) return null; const s = { id: newId(), name: n, songs: with_ }; sets.push(s); touchSet(s); return s; };
function drawHome() {
  const lib = allSongs(), ids = lib.map(x => x.id), mine = liveSets(), guest = cloud.ready() && !cloud.signedIn();
  const toSet = x => menu(`Put ${x.name} in`, [...mine.map(s => [s.name, () => { s.songs.push(x.id); touchSet(s); draw(); say(`${x.name} is in ${s.name}`); }]), ['A new set…', async () => { if (await makeSet([x.id])) draw(); }]]);
  const remove = async x => { if (!await sure(`Remove ${x.name}?`, cloud.signedIn() && far.some(y => y.id === x.id) ? 'It can be fetched again from the band’s songs.' : 'You need its file to get it back.', 'Remove')) return; await store.removeSong(x); songs.delete(x.id); draw(); };
  root.replaceChildren(h('header', { class: 'top' }, h('h1', { class: 'logo' }, 'Øv'), h('span', { class: 'grow' }), gear()),
    h('main', { class: 'home' },
      h('section', {}, h('div', { class: 'head' }, h('h2', {}, 'Sets'), h('button', { onclick: async () => { const s = await makeSet(); if (s) location.hash = '#/set/' + s.id; } }, '+ New set')),
        mine.length ? h('ul', { class: 'sets' }, mine.map(s => h('li', {}, h('a', { href: '#/set/' + s.id }, h('b', {}, s.name), h('span', {}, s.songs.length ? `${plural(s.songs.length, 'song')} · ${mmss(total(s))}` : 'Empty')))))
          : h('p', { class: 'dim' }, 'A set is a list of songs in the order you play them: a concert, or tonight’s rehearsal.')),
      h('section', {}, h('div', { class: 'head' }, h('h2', {}, 'Songs'), h('button', { onclick: pick }, '+ Add songs')),
        guest && h('div', { class: 'empty' }, h('b', {}, 'The band’s songs are online'), h('p', { class: 'dim' }, 'Sign in once and they are here, with the band’s sets.'), h('button', { class: 'wide go', onclick: () => signIn() }, 'Sign in for the band’s songs')),
        lib.length ? h('ul', { class: 'songs' }, lib.map((x, i) => songRow(x, i, ids, '#/', { items: [['Put in a set…', () => toSet(x)], songs.has(x.id) && [`Remove from this ${here()}`, () => remove(x), true],
            cloud.maySend() && far.some(y => y.id === x.id) && ['Remove it for the whole band', async () => { if (await sure(`Take ${x.name} away?`, 'Nobody can fetch it after this. Those who have it keep it.', 'Take away')) cloud.remove(x.id).then(sync).catch(e => say(e.message)); }, true]] })))
          : h('p', { class: 'dim' }, (guest ? 'Or a' : 'No songs yet. A') + 'dd a song’s file yourself: Spor makes it (Song menu > Export… > Øv).'))));
}
function drawSet(id) {
  const s = sets.find(x => x.id === id && !x.gone); if (!s) { location.hash = '#/'; return; }
  const ids = s.songs, from = '#/set/' + id, away = [...new Set(ids)].filter(x => far.some(y => y.id === x && !(songs.get(x)?.stamp >= y.stamp))), have = ids.some(x => songs.has(x)), busy = away.some(x => fetching.has(x)), change = () => { touchSet(s); draw(); };
  const move = (i, to) => { const [x] = ids.splice(i, 1); ids.splice(Math.max(0, Math.min(ids.length, to)), 0, x); change(); };
  const choose = () => {
    const on = new Set(), lib = allSongs(), d = sheet('Songs for ' + s.name, lib.length ? h('ul', { class: 'pick' }, lib.map(x => h('li', {}, h('label', {}, h('input', { type: 'checkbox', onchange: e => e.target.checked ? on.add(x.id) : on.delete(x.id) }), h('b', {}, x.name), h('span', {}, ids.includes(x.id) ? 'in the set' : mmss(secs(x)))))))
      : h('p', {}, 'There are no songs yet: add some on the first page.'), h('button', { class: 'go', onclick: () => { d.shut(); if (on.size) { ids.push(...on); change(); } } }, 'Put in the set'));
  };
  const about = () => menu(s.name, [['Rename…', async () => { const n = await ask('Rename the set', 'Name', s.name); if (n) { s.name = n; change(); } }],
    ['Make a copy', () => { const c = { id: newId(), name: s.name + ' (copy)', songs: [...ids] }; sets.push(c); touchSet(c); location.hash = '#/set/' + c.id; }],
    ['Delete the set', async () => { if (await sure(`Delete ${s.name}?`, 'The songs stay.', 'Delete')) { s.gone = true; touchSet(s); location.hash = '#/'; } }, true]]);
  const ul = h('ul', { class: 'songs' }, ids.map((x, i) => {
    const song = songOf(x), nudge = d => { move(i, i + d); root.querySelectorAll('.grip')[Math.max(0, Math.min(ids.length - 1, i + d))]?.focus(); };
    const grip = h('button', { class: 'grip', 'aria-label': `Move ${song?.name ?? 'song'}: drag, or the up and down arrows`, onkeydown: e => { if (e.key === 'ArrowUp' || e.key === 'ArrowDown') { e.preventDefault(); nudge(e.key === 'ArrowUp' ? -1 : 1); } } }, '⠿');
    const items = [['Move up', () => move(i, i - 1)], ['Move down', () => move(i, i + 1)], ['Take out of the set', () => { ids.splice(i, 1); change(); }, true]];
    return song ? songRow(song, i, ids, from, { grip, items }) : h('li', { class: 'song away' }, grip, h('span', { class: 'main' }, h('b', {}, 'A song that is not here')), h('button', { class: 'round quiet', 'aria-label': 'More', onclick: () => menu('This song', items) }, '⋯'));
  }));
  dragRows(ul, move);
  root.replaceChildren(h('header', { class: 'top' }, h('a', { class: 'round', href: '#/', 'aria-label': 'Back' }, '‹'), h('h1', {}, s.name), h('span', { class: 'grow' }), gear()),
    h('main', { class: 'home one' }, h('div', { class: 'head' }, h('span', { class: 'dim grow' }, `${plural(ids.length, 'song')} · ${mmss(total(s))}`), h('button', { onclick: choose }, '+ Songs'), h('button', { class: 'round quiet', 'aria-label': 'More for this set', onclick: about }, '⋯')),
      h('div', { class: 'first' }, have && h('button', { class: 'go', onclick: () => openSong(ids, ids.findIndex(x => songs.has(x)), from) }, '▶\uFE0E  Play the set'),
        away.length > 0 && h('button', { class: have ? '' : 'go', disabled: busy, onclick: async () => { for (const x of away) await bring(x).catch(e => say(e.message)); } }, busy ? `Fetching… ${plural(away.length, 'song')} to go` : `↓  Fetch ${away.length === ids.length ? 'all ' + away.length : away.length === 1 ? 'the last one' : away.length + ' more'} (${size(away.map(x => far.find(y => y.id === x)).reduce((a, x) => a + (x?.bytes ?? 0), 0))})`)),
      ids.length ? ul : h('p', { class: 'dim' }, 'Nothing in it yet.')));
}
/** a row moved by its grip, with a finger or the mouse */
function dragRows(ul, move) {
  ul.addEventListener('pointerdown', e => {
    const grip = e.target.closest('.grip'); if (!grip) return; e.preventDefault();
    const li = grip.closest('li'), rows = [...ul.children], from = rows.indexOf(li), y0 = e.clientY, tall = li.offsetHeight + 6; let to = from; grip.setPointerCapture(e.pointerId); li.classList.add('held');
    const mv = ev => { const dy = ev.clientY - y0; li.style.transform = `translateY(${dy}px)`; to = Math.max(0, Math.min(rows.length - 1, from + Math.round(dy / tall))); rows.forEach((r, i) => { if (r !== li) r.style.transform = i > from && i <= to ? `translateY(${-tall}px)` : i < from && i >= to ? `translateY(${tall}px)` : ''; }); };
    const end = ev => { grip.removeEventListener('pointermove', mv); for (const r of rows) r.style.transform = ''; li.classList.remove('held'); if (ev.type === 'pointerup' && to !== from) move(from, to); };
    grip.addEventListener('pointermove', mv); for (const t of ['pointerup', 'pointercancel']) grip.addEventListener(t, end, { once: true });
  });
}

// ---------- which page
let left = 0;
function draw() {
  const p = location.hash;
  // a stray swipe back while a song plays does not take it away: it takes two (the page's own ‹ goes at once)
  if (playing.page && engine.playing && p !== '#/play' && !playing.leave && Date.now() - left > 4000) { left = Date.now(); playing.held = true; location.hash = '#/play'; say('Still playing. Once more to leave the song'); return; }
  if (playing.held && p === '#/play' && playing.page) { playing.held = false; return; } playing.held = playing.leave = false;
  if (p === '#/play') { if (!playing.list.length) { location.hash = '#/'; return; } drawPlay(); return; }
  if (playing.page) { engine.pause(); playing.page.end(); }
  const s = p.match(/^#\/set\/(.+)$/); s ? drawSet(s[1]) : drawHome();
}
let soon = 0; const drawSoon = () => { if (location.hash === '#/play' || soon) return; soon = requestAnimationFrame(() => { soon = 0; draw(); }); };
addEventListener('hashchange', () => { draw(); if (!playing.page) scrollTo(0, 0); });
for (const t of ['dragover', 'drop']) addEventListener(t, e => { if (!e.dataTransfer?.types.includes('Files')) return; e.preventDefault(); document.body.classList.toggle('drop', t === 'dragover'); if (t === 'drop') addFiles(e.dataTransfer.files); });
addEventListener('dragleave', e => { if (!e.relatedTarget) document.body.classList.remove('drop'); });
document.addEventListener('visibilitychange', () => { if (!document.hidden) sync(); });

use('studio');
try {
  Object.assign(prefs, await store.get('kept', 'prefs')); prefs.scheme = localStorage.getItem('kvantespor.look') ?? prefs.scheme;       // (one choice for Snit, Plade and Øv, which share an address)
  use(prefs.scheme, () => playing.page?.colours());
  songs = new Map((await store.all('songs')).map(s => [s.id, s])); sets = (await store.get('kept', 'sets')) ?? []; mixes = (await store.get('kept', 'mixes')) ?? {}; far = (await store.get('kept', 'far')) ?? [];
  if (!cloud.signedIn()) far = [];
} catch (e) { say('Nothing can be kept in this browser (a private window?): ' + e.message); }
standStill(() => !!playing.page); clicks(); draw(); sync(); if (cloud.ready() && !cloud.signedIn() && waiting.get()) typeCode(waiting.get());
if ('serviceWorker' in navigator && isSecureContext) navigator.serviceWorker.register('./sw.js').catch(() => {});
window.__ov = { engine, prefs, playing, songs: () => songs, sets: () => sets, addFiles, sync };       // (for the tests)
