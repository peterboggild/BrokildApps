import { newProject, newTransition, arrange, append, ontoBeats, settle, keepBeats, duration, outputSize, clipStart, fadeInto, period, snapTime, split, slip, maxIn, duplicate, removeClip, barAt, barStart, setMeter, firstBar, startBar, startAtBar, beatAt } from './timeline.js';
import { openClip, openSong, songFromBuffer, pictures, fileTime, filmstrip } from './media.js';
import { Analyser, tapTempo } from './beat.js';
import { Compositor } from './compositor.js';
import { Player } from './player.js';
import { TimelineView } from './timeline-view.js';
import { render } from './render.js';
import { list, defOf, make, defaults, emptyLook, isEmpty, chain, STARTERS, cleanLook } from './effects.js';
import { exampleClip, exampleSong } from './example.js';

const $ = (id) => document.getElementById(id);
const phone = matchMedia('(pointer: coarse)').matches;
const S = {
  project: newProject(), assets: {}, song: null, feats: null, tab: 'Clips', rippleKind: 'bars', meterFrom: 'all',
  preview: phone ? 360 : 540, out: { short: 1080, fps: 30, range: 'all' }, result: null, busy: null, taps: [],
  scope: 'all', fx: 0, open: null   // which look is being edited, which FX of its stack, and which of filter/colour shows its sliders
};
const get = () => S;
let nextClip = 1;

let msgTimer;
function say(text, hold) { $('msg').textContent = text || ''; clearTimeout(msgTimer); if (text && !hold) msgTimer = setTimeout(() => { $('msg').textContent = ''; }, 6000); }
window.addEventListener('error', (e) => say('Something went wrong: ' + e.message, true));
window.addEventListener('unhandledrejection', (e) => say('Something went wrong: ' + ((e.reason && e.reason.message) || e.reason), true));

// ---------- small building blocks ----------
function el(tag, props = {}, ...kids) {
  const e = document.createElement(tag);
  for (const [k, v] of Object.entries(props)) { if (k.startsWith('on')) e.addEventListener(k.slice(2), v); else if (k === 'class') e.className = v; else if (k in e && k !== 'list') e[k] = v; else e.setAttribute(k, v); }
  e.append(...kids.filter((x) => x !== null && x !== undefined));
  return e;
}
const row = (...k) => el('div', { class: 'row' }, ...k);
const lab = (t) => el('span', { class: 'lab' }, t);
const btn = (t, onclick, props = {}) => el('button', { type: 'button', onclick, ...props }, t);
const note = (t) => el('p', { class: 'note' }, t);
function seg(label, options, value, onpick) {
  const box = el('div', { class: 'seg', role: 'group', 'aria-label': label });
  for (const [v, text] of options) box.append(btn(text, () => { for (const b of box.children) b.setAttribute('aria-pressed', b.dataset.v === String(v)); onpick(v); }, { 'aria-pressed': v === value }));
  options.forEach(([v], i) => { box.children[i].dataset.v = v; });
  return row(lab(label), box);
}
function slide(label, value, max, show, oninput, onchange) {
  const out = el('output', {}, show(value));
  return el('label', { class: 'slide' }, el('span', {}, label),
    el('input', { type: 'range', min: 0, max, step: max / 200, value, oninput: (e) => { const v = Number(e.target.value); out.textContent = show(v); oninput(v); }, onchange: onchange || (() => {}) }), out);
}
const pct = (v) => Math.round(v * 100) + '%';
const mmss = (t) => `${Math.floor(t / 60)}:${(Math.floor(t * 10) / 10 % 60).toFixed(1).padStart(4, '0')}`;

// ---------- the machine ----------
let comp, player, line;
try {
  comp = new Compositor($('view'));
  player = new Player(comp, get);
  line = new TimelineView($('line'), player, get, {
    cut: () => clock(),
    zoom: () => acts(), away: () => { if (line.slide) { slipEnd(); ui(); } },
    ripple: (e) => (e.shiftKey ? (S.project.ripple === 'off' ? S.rippleKind : 'off') : S.project.ripple),
    why: (text) => { if (text) say(text); },
    slide: () => slipping(), slid: () => slipLoop(),
    select: (i) => { if (i !== line.selected || !line.slide) slipEnd(); line.selected = i; line.trans = -1; if (S.tab === 'Transitions') S.tab = 'Clips'; ui(); },
    trans: (i, dragging) => { slipEnd(); S.tab = 'Transitions'; line.trans = i; if (dragging) { liveTrans(); clock(); acts(); } else { showTrans(); ui(); } }
  });
} catch (err) { say(err.message, true); throw err; }

function clock() { $('clock').textContent = `${mmss(player.time)} / ${mmss(duration(S.project))}`; if ($('fromHere')) $('fromHere').textContent = `From bar ${barHere() - startBar(S.project.song) + 1}`; }
const seekShow = player.show.bind(player);
player.show = () => { seekShow(); if (line) line.draw(); clock(); };
player.onframe = () => { line.draw(); clock(); };
player.onstate = () => { $('play').textContent = player.playing ? '⏸' : '▶'; $('play').setAttribute('aria-label', player.playing ? 'Pause' : 'Play'); };
player.onlag = () => {
  const steps = [180, 270, 360, 540, 720], i = steps.indexOf(S.preview);
  if (i > 0) { S.preview = steps[i - 1]; sizePreview(); say('Preview made lighter to keep up. The render is not affected.'); if (S.tab === 'Canvas') ui(); }
};
function sizePreview() { const { w, h } = outputSize(S.project.canvas, S.preview); player.resize(w, h); fitView(); }
/* The canvas keeps its shape and fills the space, whatever its real size. */
function fitView() {
  const box = $('screen'), [a, b] = S.project.canvas.split(':').map(Number), s = Math.min(box.clientWidth / a, box.clientHeight / b);
  $('view').style.width = a * s + 'px'; $('view').style.height = b * s + 'px';
}
new ResizeObserver(fitView).observe($('screen'));

/* After anything that changes the edit. */
function changed(resettle) {
  const p = S.project;
  while (p.trans.length < p.clips.length - 1) p.trans.push(newTransition());
  p.trans.length = Math.max(0, p.clips.length - 1);
  if (line.trans >= p.trans.length) line.trans = -1;
  if (resettle) settle(S.project);
  player.time = Math.min(player.time, duration(S.project));
  $('empty').hidden = S.project.clips.length > 0;
  player.show(); acts();
}

// ---------- files ----------
async function addClips(files) {
  player.pause();
  const p = S.project;
  let bad = null;
  for (const f of files) {
    say(`Reading ${f.name}`, true);
    try {
      const a = await openClip(f);
      S.assets[a.id] = a;
      // Begin a little way in: the first moments of a hand-held clip are usually the phone being raised.
      append(p, { id: nextClip++, asset: a.id, in: a.duration > 6 ? 0.5 : 0, len: a.duration });
    } catch (err) { bad = `${f.name}: ${err.message}`; }
  }
  say(bad, !!bad);
  changed(); ui();
}

async function useSong(song) {
  say('Listening to the song', true);
  const an = new Analyser(song.duration, song.sampleRate);
  let shown = 0;
  for await (const { buffer, timestamp } of song.chunks()) {
    an.push(Array.from({ length: Math.min(2, buffer.numberOfChannels) }, (_, c) => buffer.getChannelData(c)), timestamp);
    if (timestamp - shown > 10) { shown = timestamp; say(`Listening to the song: ${pct(timestamp / song.duration)}`, true); await new Promise((r) => setTimeout(r)); }
  }
  say('Finding the beat', true);
  await new Promise((r) => setTimeout(r, 30));
  const f = an.finish();
  if (S.song) S.song.dispose();
  S.song = song; S.feats = f;
  const s = S.project.song;
  forget(); // undo would bring back the old song's beat
  s.hits = f.hits;
  if (f.tempo) { s.bpm = f.tempo.bpm; s.offset = f.tempo.offset; s.barShift = f.tempo.barShift; } else { s.bpm = 120; s.offset = 0; s.barShift = 0; }
  s.meters = [{ bar: 0, num: 4, den: 4 }]; firstBar(s); startAtBar(s, 0);
  ontoBeats(S.project); player.time = 0;
  say(f.tempo ? (f.tempo.clear < 2.5 ? 'The beat is unclear here: check it with the click' : `Found ${f.tempo.bpm.toFixed(1)} BPM`) : 'No clear beat found: tap it in');
  changed(); ui();
}

async function busy(fn) { if (S.busy) return; S.busy = true; try { await fn(); } catch (err) { say(err.message || String(err), true); console.error(err); } finally { S.busy = null; keepHistory(); } }
$('pickClips').onchange = (e) => { const f = [...e.target.files]; e.target.value = ''; if (f.length) busy(() => addClips(f)); };
$('pickSong').onchange = (e) => { const f = e.target.files[0]; e.target.value = ''; if (f) busy(async () => { player.pause(); say('Opening the song', true); await useSong(await openSong(f)); }); };
$('demo').onclick = () => busy(async () => {
  $('demo').disabled = true;
  try {
    const a = await exampleClip('sunset', 10, (x) => say(`Making example clip 1: ${pct(x)}`, true));
    const b = await exampleClip('night', 10, (x) => say(`Making example clip 2: ${pct(x)}`, true));
    await addClips([a, b, a, b]);
    if (!S.song) await useSong(songFromBuffer('Example song', await exampleSong()));
    arrange(S.project, 8); changed(); ui();
  } finally { $('demo').disabled = false; }
});
addEventListener('dragover', (e) => e.preventDefault());
addEventListener('drop', (e) => {
  e.preventDefault();
  const f = [...e.dataTransfer.files], snd = f.find((x) => x.type.startsWith('audio/')), vid = f.filter((x) => x.type.startsWith('video/'));
  busy(async () => { if (vid.length) await addClips(vid); if (snd) await useSong(await openSong(snd)); });
});

// ---------- effects: shared pieces ----------
const store = {
  looks: [], favs: [],
  keep() { try { localStorage.setItem('looks-v1', JSON.stringify(this.looks)); localStorage.setItem('favourites-v1', JSON.stringify(this.favs)); return true; } catch { return false; } }
};
const readLooks = (a) => (Array.isArray(a) ? a : []).filter((x) => Array.isArray(x) && typeof x[0] === 'string' && x[1] && typeof x[1] === 'object').map(([n, l]) => [n.slice(0, 40), cleanLook(l)]).filter(([, l]) => !isEmpty(l));
try { store.looks = readLooks(JSON.parse(localStorage.getItem('looks-v1'))); store.favs = [].concat(JSON.parse(localStorage.getItem('favourites-v1')) || []).filter((x) => defOf(x)); } catch { /* none stored */ }
async function saveLooks() {
  const file = new File([JSON.stringify({ kind: 'looks', version: 1, looks: store.looks }, null, 1)], 'my looks.json', { type: 'application/json' });
  if (phone && navigator.canShare && navigator.canShare({ files: [file] })) { try { await navigator.share({ files: [file] }); return; } catch (e) { if (e.name === 'AbortError') return; } }
  const url = URL.createObjectURL(file); el('a', { href: url, download: file.name }).click(); setTimeout(() => URL.revokeObjectURL(url), 10000);
}
$('pickLook').onchange = async (e) => {
  const f = e.target.files[0]; e.target.value = '';
  if (!f) return;
  let got = [];
  try { got = readLooks(JSON.parse(await f.text()).looks); } catch { /* not a looks file */ }
  if (!got.length) { say('There are no looks in that file'); return; }
  for (const it of got) { const k = store.looks.findIndex((x) => x[0] === it[0]); if (k >= 0) store.looks[k] = it; else store.looks.push(it); }
  store.keep(); say(`${got.length} look${got.length > 1 ? 's' : ''} added`); ui();
};

const clipNow = () => { const p = S.project; if (line.selected >= 0 && line.selected < p.clips.length) return line.selected; const i = p.cuts.findIndex((c) => player.time < c); return i < 0 ? p.clips.length - 1 : i; };
/* The look being edited: the whole video's, or one clip's own. */
function target() {
  const p = S.project;
  if (!p.clips.length) return null;
  if (S.scope === 'all') return p.look;
  const c = p.clips[clipNow()];
  return (c.look = c.look || emptyLook());
}
function scopeRow() {
  if (!S.project.clips.length) return note('Add clips first, and then this is where they are given a look.');
  return seg('Works on', [['all', 'Whole video'], ['clip', `Clip ${clipNow() + 1} only`]], S.scope, (v) => { S.scope = v; if (v === 'clip') line.selected = clipNow(); S.fx = 0; S.open = null; ui(); });
}
function done() { player.show(); ui(); }
/* Removed and added again, an effect comes back as it was set. */
const memory = new Map();
const remember = (e) => memory.set(e.id, structuredClone(e));
const recall = (id) => structuredClone(memory.get(id)) || make(id);
const order = (ids) => [...ids].sort((a, b) => store.favs.includes(b) - store.favs.includes(a));
function favourite(id) {
  const on = store.favs.includes(id);
  return btn(on ? '★' : '☆', () => { store.favs = on ? store.favs.filter((x) => x !== id) : [...store.favs, id]; store.keep(); ui(); }, { 'aria-label': on ? 'Remove from favourites' : 'Make it a favourite', title: 'Favourites come first' });
}
function sliders(e, remove, more = []) {
  const d = defOf(e.id), set = (k) => (v) => { e.p[k] = v; player.show(); };
  return [
    el('div', { class: 'head' }, el('b', {}, d.name), ...more, d.kind === 'colour' ? null : favourite(e.id), btn('Reset', () => { Object.assign(e, make(e.id)); done(); }), btn('Remove', remove)),
    ...(d.hint ? [note(d.hint)] : []),
    ...(d.kick ? [seg('Kick with', [['off', 'Nothing'], ['bar', 'Bar'], ['beat', 'Beat'], ['hit', 'Hit']], e.kick, (v) => { e.kick = v; player.show(); })] : []),
    ...Object.entries(d.params).map(([k, [label]]) => (d.kind === 'colour' && k !== 'vig' ? slide(label, e.p[k], 1, (v) => (v === 0.5 ? '0' : (v > 0.5 ? '+' : '−') + Math.round(Math.abs(v - 0.5) * 200)), set(k)) : slide(label, e.p[k], 1, pct, set(k)))),
    slide('Strength', e.strength, 1, pct, (v) => { e.strength = v; player.show(); })
  ];
}

/* At the playhead. While the song plays it cuts without stopping: tap along with the music. */
function doSplit() {
  const p = S.project, live = player.playing, t = player.time;
  slipEnd();
  const i = split(p, t, nextClip, line.step);
  if (i === false) { if (!live) say('Too close to a cut to split here. Move the timeline a little.'); return; }
  if (live && t >= clipStart(p, i)) player.handOver(p.clips[i - 1].id, nextClip);
  nextClip += 1; line.trans = -1;
  if (live) { line.selected = -1; $('empty').hidden = true; } else { line.selected = i; player.seek(clipStart(p, i)); changed(); }
  ui();
}
function doDuplicate() { const i = line.selected; player.pause(); slipEnd(); if (!duplicate(S.project, i, nextClip)) { say('A locked cut leaves no room for a copy here'); return; } nextClip += 1; line.selected = i + 1; changed(true); ui(); }
function doDelete() { player.pause(); slipEnd(); removeClip(S.project, line.selected); line.selected = -1; line.trans = -1; changed(); ui(); }

// ---------- undo ----------
/* A copy is kept after every touch, click or key that changed the edit. Switches such as snapping are not steps to undo. */
const past = { list: [], at: -1 };
const copyOf = () => { const { song: { hits, ...song }, ripple, snap, triplets, ...rest } = S.project; return JSON.stringify({ ...rest, song }); };
function keepHistory() {
  const now = copyOf();
  if (now === past.list[past.at] || S.busy || line.drag) return;
  past.list.length = past.at + 1; past.list.push(now);
  if (past.list.length > 100) past.list.shift();
  past.at = past.list.length - 1; undoKeys();
}
function forget() { past.list = []; past.at = -1; }
function undoKeys() { $('undo').disabled = past.at < 1; $('redo').disabled = past.at >= past.list.length - 1; }
function travel(d) {
  if (S.busy || !past.list[past.at + d]) return;
  player.pause(); slipEnd(); past.at += d;
  const p = S.project, { hits } = p.song, shape = p.canvas;
  Object.assign(p, JSON.parse(past.list[past.at])); p.song.hits = hits;
  line.selected = -1; line.trans = -1; S.fx = 0; S.open = null;
  if (p.canvas !== shape) sizePreview();
  changed(); ui(); undoKeys();
}
for (const n of ['pointerup', 'click', 'change', 'keyup']) document.addEventListener(n, () => setTimeout(keepHistory));

// ---------- slip: same place and length, another part of the footage ----------
let ends = null;
function slipStart() {
  player.pause(); line.slide = true; S.tab = 'Clips'; line.trans = -1;
  const p = S.project, i = line.selected;
  if (maxIn(p, i) < 0.05) { line.slide = false; say('This clip uses all its footage. Make it shorter first, then it can be slid.'); return; }
  if (player.time < clipStart(p, i) || player.time >= p.cuts[i]) player.seek(clipStart(p, i));
  ui(); slipping();
}
function slipEnd() { if (!line.slide) return; line.slide = false; player.loop = null; player.pause(); $('ends').hidden = true; ends = null; }
/* The first and last picture, following the finger. Only the latest place is fetched. */
async function slipping() {
  const p = S.project, i = line.selected, c = p.clips[i], a = S.assets[c.asset];
  player.pause(); drawWhole();
  if (!ends || ends.clip !== c.id) { ends = { clip: c.id }; const box = $('screen'); ends.sinks = [0, 1].map(() => pictures(a, box.clientWidth / 2, box.clientHeight, 1)); }
  $('ends').hidden = false; ends.wish = true;
  if (ends.running) return;
  const e = ends; e.running = true;
  try {
    while (e.wish && ends === e) {
      e.wish = false;
      const n = p.cuts[i] - clipStart(p, i) + fadeInto(p, i);
      const got = await Promise.all([c.in, c.in + n - 0.03].map((s, k) => e.sinks[k].getCanvas(fileTime(a, s))));
      got.forEach((g, k) => { if (!g) return; const v = $('ends').querySelectorAll('canvas')[k]; v.width = g.canvas.width; v.height = g.canvas.height; v.getContext('2d').drawImage(g.canvas, 0, 0); });
    }
  } catch (err) { console.warn('slip', err); } finally { e.running = false; }
}
/* On letting go: that part again and again with the music. */
function slipLoop() {
  const p = S.project, i = line.selected;
  $('ends').hidden = true;
  player.loop = { from: clipStart(p, i), to: p.cuts[i] }; player.time = player.loop.from; player.play();
}
/* The whole recording, with the part in use marked. */
function drawWhole() {
  const c = $('whole'), p = S.project, i = line.selected;
  if (!c || i < 0) return;
  const k = p.clips[i], a = S.assets[k.asset], g = c.getContext('2d'), w = c.width, h = c.height, n = p.cuts[i] - clipStart(p, i) + fadeInto(p, i);
  g.fillStyle = '#111a2a'; g.fillRect(0, 0, w, h);
  if (a.strip) g.drawImage(a.strip, 0, 0, w, h);
  const x0 = k.in / k.len * w, x1 = Math.min(w, (k.in + n) / k.len * w);
  g.fillStyle = 'rgba(4,6,11,.68)'; g.fillRect(0, 0, x0, h); g.fillRect(x1, 0, w, h);
  g.strokeStyle = '#ffb454'; g.lineWidth = 5; g.strokeRect(x0 + 2.5, 2.5, Math.max(4, x1 - x0 - 5), h - 5);
  if ($('part')) $('part').textContent = `${k.in.toFixed(1)} to ${(k.in + n).toFixed(1)} s of ${k.len.toFixed(1)} s`;
}
function slipPanel() {
  const p = S.project, i = line.selected, k = p.clips[i], a = S.assets[k.asset];
  const c = el('canvas', { id: 'whole', width: 720, height: 104, 'aria-label': 'The whole recording: drag to choose the part' });
  const go = (e) => { const r = c.getBoundingClientRect(), n = p.cuts[i] - clipStart(p, i) + fadeInto(p, i); slip(p, i, (e.clientX - r.left) / r.width * k.len - n / 2); slipping(); line.draw(); };
  c.onpointerdown = (e) => { c.setPointerCapture(e.pointerId); go(e); }; c.onpointermove = (e) => { if (c.hasPointerCapture(e.pointerId)) go(e); }; c.onpointerup = () => slipLoop(); c.onpointercancel = c.onpointerup;
  filmstrip(a).then(drawWhole, () => {}); requestAnimationFrame(drawWhole);
  return [el('div', { class: 'head' }, el('b', { id: 'part' }, ''), btn('Done', () => { slipEnd(); ui(); }, { class: 'main' })), c, note('Drag on the clip in the timeline for fine steps, or here to jump. The clip keeps its place and length. Let go, and it plays in a loop with the music.')];
}

// ---------- the row of tools over the timeline ----------
const ICON = {
  add: 'M12 5v14M5 12h14', split: 'M12 3v18M8 7H4v10h4M16 7h4v10h-4', slip: 'M4 6v12M20 6v12M7 12h10M10 9l-3 3 3 3M14 9l3 3-3 3', copy: 'M9 9h11v11H9zM5 15H4V4h11v1',
  bin: 'M4 7h16M9 7V4h6v3M6 7l1 13h10l1-13M10 11v5M14 11v5', lock: 'M6 11h12v9H6zM8 11V8a4 4 0 0 1 8 0v3', chain: 'M10 14a4 4 0 0 0 6 .4l3-3a4 4 0 0 0-5.7-5.7l-1.2 1.2M14 10a4 4 0 0 0-6-.4l-3 3a4 4 0 0 0 5.7 5.7l1.2-1.2',
  snap: 'M6 4v8a6 6 0 0 0 12 0V4h-4v8a2 2 0 0 1-4 0V4zM6 8h4M14 8h4'
};
const stepText = () => { const s = line.step, k = S.project.triplets && s && s < 1 ? { 3: '⅓', 6: '⅙', 12: '1/12' }[Math.round(1 / s)] : { 0: 'bar', 1: '1', 0.5: '½', 0.25: '¼', 0.125: '⅛' }[s]; return { auto: k, beat: '1', bar: 'bar', hit: 'hit', off: 'off' }[S.project.snap]; };
let actsWere = '';
function acts() {
  if (!line) return;
  const p = S.project, any = p.clips.length > 0, on = line.selected >= 0, cut = line.trans, onCut = cut >= 0 && cut < p.trans.length, locked = onCut && !!p.trans[cut].lock;
  const now = [any, on, line.slide, cut, locked, p.ripple, p.snap, stepText(), onCut].join();
  if (now === actsWere && $('acts').children.length) return;
  actsWere = now;
  const a = (icon, label, fn, o = {}, text) => { const b = btn('', fn, { 'aria-label': label, title: label, ...o }); b.innerHTML = `<svg viewBox="0 0 24 24" aria-hidden="true"><path d="${ICON[icon]}"/></svg>`; if (text) b.append(text); return b; };
  $('acts').replaceChildren(
    a('add', 'Add clips', () => $('pickClips').click()),
    a('split', 'Split at the playhead (S). While it plays: tap to cut', doSplit, { disabled: !any }),
    a('slip', 'Slip: another part of the footage, same place and length', () => { if (line.slide) { slipEnd(); ui(); } else slipStart(); }, { disabled: !on, 'aria-pressed': !!line.slide }),
    a('copy', 'Duplicate the clip', doDuplicate, { disabled: !on }),
    a('bin', 'Delete the clip', doDelete, { disabled: !on }),
    a('lock', locked ? 'Unlock this cut' : 'Lock this cut: ripple stops here', () => { p.trans[cut].lock = !locked; say(locked ? 'Cut unlocked' : 'Cut locked: it stays here, whatever is moved before it'); line.draw(); acts(); }, { disabled: !onCut, 'aria-pressed': locked }),
    a('chain', 'Ripple: everything after follows', () => { p.ripple = p.ripple === 'off' ? S.rippleKind : 'off'; say(p.ripple === 'off' ? 'Only the border you drag moves' : p.ripple === 'bars' ? 'Everything after follows, in whole bars' : 'Everything after follows'); acts(); if (S.tab === 'Clips') ui(); }, { 'aria-pressed': p.ripple !== 'off' }),
    a('snap', 'Snap to the music', () => { if (p.snap === 'off') p.snap = S.snapWas || 'auto'; else { S.snapWas = p.snap; p.snap = 'off'; } line.draw(); acts(); if (S.tab === 'Clips') ui(); }, { 'aria-pressed': p.snap !== 'off' }, stepText()));
}

// ---------- live tiles ----------
const TILE = 96;
let jobs = [];
const thumbOf = (i) => S.assets[S.project.clips[i].asset].thumb;
const thumbNow = () => thumbOf(clipNow());
const tileX = () => { const t = performance.now() / 1000 % 2.2; return Math.min(1, Math.max(0, (t - 0.4) / 1.2)); };
function tile(id, o) {
  const c = el('canvas', { width: TILE, height: TILE });
  const b = el('button', { type: 'button', class: 'tile' + (o.sel ? ' sel' : ''), 'aria-pressed': o.on, onclick: o.pick, title: defOf(id).name }, c, defOf(id).name, o.no ? el('span', { class: 'no' }, String(o.no)) : null, store.favs.includes(id) ? el('span', { class: 'fav' }, '★') : null);
  jobs.push({ c, job: o.job });
  return b;
}
const noneTile = (text, sign, on, pick) => el('button', { type: 'button', class: 'tile' + (on ? ' sel' : ''), 'aria-pressed': on, onclick: pick }, el('span', { class: 'none' }, sign), text);
function drawTiles() {
  if (!jobs.length || document.hidden || player.playing || player.busy || player.showing || S.busy) return;
  const box = $('panel').getBoundingClientRect();
  const seen = jobs.filter(({ c }) => { const r = c.getBoundingClientRect(); return r.width && r.right > box.left && r.left < box.right && r.bottom > box.top && r.top < box.bottom; }).slice(0, 12);
  const now = performance.now() / 1000 % 600, T = period(S.project.song);
  try {
    comp.tiles(seen.map((x) => x.job()), TILE, now, Math.exp(-(now % T) / 0.13)).forEach((d, i) => seen[i].c.getContext('2d').putImageData(d, 0, 0));
  } catch (err) { jobs = []; say(err.message, true); }
}
setInterval(drawTiles, phone ? 125 : 80);

// ---------- transitions ----------
const nearestCut = () => { const p = S.project; let b = 0; p.trans.forEach((_, i) => { if (Math.abs(p.cuts[i] - player.time) < Math.abs(p.cuts[b] - player.time)) b = i; }); return b; };
/* Put the playhead in the middle of the chosen transition, so it is what one sees. */
function showTrans() { const p = S.project, i = line.trans; line.selected = -1; player.seek(p.cuts[i] - fadeInto(p, i + 1) / 2); }
function playAround() { const p = S.project, i = line.trans, T = period(p.song); player.seek(Math.max(0, p.cuts[i] - fadeInto(p, i + 1) - T)); player.stopAt = Math.min(duration(p), p.cuts[i] + T); player.play(); }
const beatsText = (b) => (b === 0.25 ? '¼ beat' : b === 0.5 ? '½ beat' : b === 1 ? '1 beat' : `${+b.toFixed(2)} beats`);
function lengths(i) {
  const p = S.project, tr = p.trans[i];
  if (tr.type === 'cut') return [note('A hard cut, exactly on its place. Drag the orange handle on the timeline to the left to make it last.')];
  const says = () => { const real = fadeInto(p, i + 1) / period(p.song); return real < tr.beats - 0.01 ? `${beatsText(tr.beats)}, shortened to ${real.toFixed(1)} because the clips are short.` : `${beatsText(tr.beats)}, ${(real * period(p.song)).toFixed(2)} s. It is finished exactly on the cut.`; };
  const told = note(says());
  return [
    seg('Length', [[0.25, '¼'], [0.5, '½'], [1, '1'], [2, '2'], [4, '4'], [8, '8']], tr.beats, (v) => { tr.beats = v; settle(p); showTrans(); changed(); liveTrans(); }),
    slide('Exactly', tr.beats, Math.max(4, Math.ceil(tr.beats)), (v) => Math.max(0.05, v).toFixed(2), (v) => { tr.beats = Math.max(0.05, v); settle(p); told.textContent = says(); player.show(); }, () => liveTrans()),
    told
  ];
}
function liveTrans() { if ($('lengths')) $('lengths').replaceChildren(...lengths(line.trans)); }

// ---------- panels ----------
const barHere = () => { const s = S.project.song; return Math.max(0, barAt(s, beatAt(s, player.time) + 1e-3).n); };
const METERS = ['2/4', '3/4', '4/4', '5/4', '6/4', '7/4', '3/8', '5/8', '6/8', '7/8', '9/8', '10/8', '11/8', '12/8', '13/8', '15/8'];
const TABS = {
  Clips() {
    const p = S.project;
    if (line.slide && line.selected >= 0) return slipPanel();
    if (!p.clips.length) return [note('Your clips are listed here. Tap a clip on the timeline to work on it, and a white handle to choose its transition.')];
    const out = [];
    p.clips.forEach((c, i) => {
      const a = S.assets[c.asset], on = line.selected === i;
      const th = el('canvas', { width: 128, height: 128 }); th.getContext('2d').drawImage(a.thumb, 0, 0);
      const swap = (j) => { [p.clips[i], p.clips[j]] = [p.clips[j], p.clips[i]]; line.selected = j; changed(true); ui(); };
      out.push(el('div', { class: 'clip' + (on ? ' on' : ''), onclick: (e) => { if (e.target.closest('button') || on) return; line.selected = i; line.trans = -1; player.seek(clipStart(p, i)); ui(); } },
        th, el('div', { class: 'name' }, el('b', {}, `${i + 1}  ${a.name}`), el('small', {}, `${(p.cuts[i] - clipStart(p, i)).toFixed(2)} s of ${a.duration.toFixed(1)} · ${a.w}×${a.h}${a.hdr ? ' HDR' : ''}`)),
        btn('↑', () => swap(i - 1), { disabled: i === 0, 'aria-label': 'Earlier' }), btn('↓', () => swap(i + 1), { disabled: i === p.clips.length - 1, 'aria-label': 'Later' })));
    });
    out.push(
      seg('Snap to', [['auto', 'Zoom'], ['beat', 'Beat'], ['bar', 'Bar'], ['hit', 'Hit'], ['off', 'Off']], p.snap, (v) => { p.snap = v; line.draw(); acts(); }),
      seg('Beat split in', [[false, 'Halves'], [true, 'Thirds']], p.triplets, (v) => { p.triplets = v; line.draw(); acts(); }),
      seg('Ripple moves', [['bars', 'Whole bars'], ['free', 'Any step']], S.rippleKind, (v) => { S.rippleKind = v; if (p.ripple !== 'off') p.ripple = v; acts(); }),
      note('Snap to Zoom: the lines you see are the ones you snap to, so zoom in to be more precise. Whole bars keep later cuts on the same beat of the bar.'));
    return out;
  },
  Song() {
    const s = S.project.song;
    if (!S.song) return [row(btn('Add a song', () => $('pickSong').click(), { class: 'main' })), note('From Files on an iPhone: MP3, M4A, WAV, FLAC. The tempo, beats and bars are found for you.')];
    const tempo = (bpm) => { if (!(bpm >= 30 && bpm <= 300)) return; keepBeats(S.project, () => { const b = startBar(s); s.bpm = Math.round(bpm * 1000) / 1000; firstBar(s); startAtBar(s, b); }); changed(); ui(); };
    const click = btn('Click', () => { player.click = !player.click; click.setAttribute('aria-pressed', player.click); }, { 'aria-pressed': player.click });
    const nudge = (d) => { const b = startBar(s); s.offset += d; firstBar(s); startAtBar(s, b); changed(true); };
    const from0 = startBar(s), here = barHere(), sig = barAt(s, barStart(s, here));
    /* A new signature may move the bars, but the video goes on beginning on one. */
    const meter = (fn) => { fn(); firstBar(s); startAtBar(s, startBar(s)); changed(); ui(); };
    return [
      row(el('b', { class: 'grow' }, S.song.name), btn('Change', () => $('pickSong').click())),
      row(lab('Tempo'), el('input', { type: 'number', step: 0.1, min: 30, max: 300, value: +s.bpm.toFixed(2), 'aria-label': 'Beats per minute', onchange: (e) => tempo(Number(e.target.value)) }), btn('÷2', () => tempo(s.bpm / 2)), btn('×2', () => tempo(s.bpm * 2)), click),
      row(lab('Time signature'), (() => { const x = el('select', { 'aria-label': 'Time signature', onchange: (e) => { const [n, d] = e.target.value.split('/').map(Number); meter(() => { if (S.meterFrom === 'all') s.meters = [{ bar: 0, num: n, den: d }]; else setMeter(s, barHere(), n, d); }); } }, ...METERS.map((m) => el('option', { value: m }, m))); x.value = `${sig.num}/${sig.den}`; return x; })(),
        el('div', { class: 'seg', role: 'group', 'aria-label': 'Where it holds' }, ...[['all', 'Whole song'], ['here', `From bar ${here - from0 + 1}`]].map(([v, t]) => btn(t, () => { S.meterFrom = v; ui(); }, { 'aria-pressed': S.meterFrom === v, id: v === 'here' ? 'fromHere' : '' })))),
      S.meterFrom === 'here' ? note('Put the playhead in the bar where it changes, then choose. It holds until the next change.') : null,
      ...(s.meters.length > 1 ? [row(lab('Changes'), ...s.meters.slice(1).map((m) => btn(`Bar ${m.bar - from0 + 1}: ${m.num}/${m.den}  ✕`, () => meter(() => { s.meters = s.meters.filter((x) => x !== m); }), { 'aria-label': `Remove the change to ${m.num}/${m.den}` })))] : []),
      note('Play with Click on: if the clicks miss the music, tap the beat or shift it.'),
      row(lab('Tap the beat'), btn('Tap', tap, { class: 'main', id: 'tap' }), el('span', { class: 'note', id: 'tapped' }, 'while the song plays')),
      row(lab('Shift the beat'), btn('◀ 10 ms', () => nudge(-0.01)), btn('10 ms ▶', () => nudge(0.01))),
      row(lab('First of the bar'), btn('One beat later', () => { s.barShift += 4 / s.meters[0].den; firstBar(s); startAtBar(s, startBar(s)); changed(true); ui(); })),
      row(lab('Start at bar'), ...[['−', -1], [String(from0 + 1), 0], ['+', 1], ['+8', 8]].map(([t, d]) => (d ? btn(t, () => { startAtBar(s, from0 + d); if (s.start > S.song.duration - 2) startAtBar(s, from0); changed(); ui(); }) : el('b', {}, t))))
    ];
  },
  Transitions() {
    const p = S.project;
    if (p.clips.length < 2) return [note('Add two or more clips, and the ways from one to the next are chosen here.')];
    if (line.trans < 0) line.trans = nearestCut();
    const i = line.trans, tr = p.trans[i], go = (j) => { line.trans = j; showTrans(); ui(); };
    const pick = (type) => () => { tr.type = type; if (type !== 'cut' && !tr.beats) tr.beats = 1; settle(p); changed(); ui(); playAround(); };
    return [
      el('div', { class: 'head' }, btn('‹', () => go(i - 1), { disabled: i === 0, 'aria-label': 'Previous transition' }), el('b', {}, `Clip ${i + 1} to ${i + 2}`), btn('›', () => go(i + 1), { disabled: i === p.trans.length - 1, 'aria-label': 'Next transition' }),
        btn('▶ Try', playAround), btn('Apply to all', () => { p.trans = p.trans.map((x) => ({ ...tr, lock: x.lock })); settle(p); changed(); say('All transitions are now like this one'); })),
      el('div', { class: 'tiles' }, noneTile('Cut', '|', tr.type === 'cut', pick('cut')), ...order(list('transition')).map((id) => tile(id, { on: tr.type === id, sel: tr.type === id, pick: pick(id), job: () => ({ transition: id, a: thumbOf(i), b: thumbOf(i + 1), x: tileX() }) }))),
      el('div', { id: 'lengths' }, ...lengths(i)),
      ...(tr.type === 'cut' ? [] : [row(favourite(tr.type))])
    ];
  },
  Filters() {
    const l = target(), out = [scopeRow()];
    if (!l) return out;
    if (S.open === null || (S.open === 'filter' && !l.filter) || (S.open === 'colour' && !l.colour)) S.open = l.filter ? 'filter' : l.colour ? 'colour' : null;
    const t = [
      tile('colour', { on: !!l.colour, sel: S.open === 'colour', pick: () => { l.colour = l.colour || make('colour'); S.open = 'colour'; done(); }, job: () => ({ a: thumbNow(), effect: l.colour || { ...make('colour'), p: { ...defaults('colour'), sat: 0.8, contrast: 0.65 } } }) }),
      noneTile('No filter', '∅', !l.filter, () => { l.filter = null; S.open = null; done(); }),
      ...order(list('filter')).map((id) => tile(id, { on: !!l.filter && l.filter.id === id, sel: S.open === 'filter' && l.filter.id === id, pick: () => { if (!l.filter || l.filter.id !== id) l.filter = recall(id); S.open = 'filter'; done(); }, job: () => ({ a: thumbNow(), effect: l.filter && l.filter.id === id ? l.filter : make(id) }) }))
    ];
    out.push(el('div', { class: 'tiles' }, ...t));
    if (S.open) out.push(...sliders(l[S.open], () => { remember(l[S.open]); l[S.open] = null; S.open = null; done(); }));
    else out.push(note('Tap a picture to use it. Colour works together with a filter.'));
    return out;
  },
  FX() {
    const l = target(), out = [scopeRow()];
    if (!l) return out;
    S.fx = Math.min(S.fx, l.fx.length - 1);
    if (S.fx < 0 && l.fx.length) S.fx = 0;
    out.push(el('div', { class: 'tiles' }, ...order(list('fx')).map((id) => {
      const at = l.fx.findIndex((e) => e.id === id);
      return tile(id, { on: at >= 0, sel: at >= 0 && at === S.fx, no: at >= 0 && l.fx.length > 1 ? at + 1 : null, pick: () => { if (at < 0) { l.fx.push(recall(id)); S.fx = l.fx.length - 1; } else S.fx = at; done(); }, job: () => ({ a: thumbNow(), effect: at >= 0 ? l.fx[at] : make(id) }) });
    })));
    const e = l.fx[S.fx];
    if (!e) { out.push(note('Tap one to add it. Several can work at once, in the order you add them.')); return out; }
    const swap = (d) => () => { [l.fx[S.fx], l.fx[S.fx + d]] = [l.fx[S.fx + d], l.fx[S.fx]]; S.fx += d; done(); };
    const more = l.fx.length > 1 ? [btn('◀', swap(-1), { disabled: S.fx === 0, 'aria-label': 'Earlier in the stack' }), btn('▶', swap(1), { disabled: S.fx === l.fx.length - 1, 'aria-label': 'Later in the stack' })] : [];
    out.push(...sliders(e, () => { remember(e); l.fx.splice(S.fx, 1); done(); }, more));
    return out;
  },
  Looks() {
    const l = target(), out = [scopeRow()];
    if (!l) return out;
    const saved = store.looks, use = (x) => () => { Object.assign(l, cleanLook(structuredClone(x))); S.fx = 0; S.open = null; done(); };
    const says = (x) => chain(x).map((e) => defOf(e.id).name).join(' + ') || 'empty';
    const name = el('input', { type: 'text', class: 'grow', placeholder: 'Name', maxLength: 40, 'aria-label': 'Name of the look' });
    out.push(slide('Look strength', l.amount, 1, pct, (v) => { l.amount = v; player.show(); }));
    out.push(isEmpty(l) ? note('A look is a set of colour, filter and FX. Make one in the other tabs and save it here, or start from one of these.') : note('Now: ' + says(l)));
    if (!isEmpty(l)) out.push(row(name, btn('Save look', () => { const n = name.value.trim() || `Look ${saved.length + 1}`; const k = saved.findIndex((x) => x[0] === n); const it = [n, structuredClone(l)]; if (k >= 0) saved[k] = it; else saved.push(it); say(store.keep() ? `Saved "${n}"` : 'Saved until you close the page: this browser would not store it'); ui(); }, { class: 'main' }), btn('Clear', () => { Object.assign(l, emptyLook()); done(); })));
    for (const [n, x] of saved) out.push(el('div', { class: 'clip' }, el('div', { class: 'name' }, el('b', {}, n), el('small', {}, says(x))), btn('Use', use(x)), btn('✕', (ev) => { const b = ev.currentTarget; if (b.textContent === '✕') { b.textContent = 'Delete?'; setTimeout(() => { b.textContent = '✕'; }, 3000); return; } saved.splice(saved.findIndex((y) => y[0] === n), 1); store.keep(); ui(); }, { 'aria-label': 'Delete ' + n })));
    for (const [n, x] of STARTERS) out.push(el('div', { class: 'clip' }, el('div', { class: 'name' }, el('b', {}, n), el('small', {}, says(x))), btn('Use', use(x))));
    out.push(row(btn('Open looks from a file', () => $('pickLook').click()), saved.length ? btn('Save my looks as a file', saveLooks) : null));
    return out;
  },
  Canvas() {
    const p = S.project;
    return [
      seg('Shape', ['9:16', '16:9', '1:1', '4:5'].map((x) => [x, x]), p.canvas, (v) => { p.canvas = v; sizePreview(); player.show(); }),
      seg('Clips that differ', [['fill', 'Fill'], ['fit', 'Fit'], ['blur', 'Blurred edges']], p.fit, (v) => { p.fit = v; player.show(); }),
      seg('Preview', [[180, 'Lowest'], [360, 'Low'], [540, 'Medium'], [720, 'High']], S.preview, (v) => { S.preview = v; sizePreview(); }),
      note('The preview is only for editing and lowers itself if it cannot keep up. The render is always full quality.')
    ];
  },
  Render() {
    const o = S.out, d = duration(S.project), { w, h } = outputSize(S.project.canvas, o.short);
    const size = el('p', { class: 'note' });
    const upd = () => { const q = outputSize(S.project.canvas, o.short), len = o.range === 'all' ? d : Math.min(10, d); size.textContent = `${q.w} × ${q.h}, ${mmss(len)} long, about ${Math.max(1, Math.round(len * (Math.min(40e6, q.w * q.h * o.fps * 0.2) + 256e3) / 8e6))} MB. Keep this page open and the screen on.`; };
    upd();
    const out = [
      seg('Size', [[720, '720p'], [1080, '1080p']], o.short, (v) => { o.short = v; upd(); }),
      seg('Frames a second', [[24, '24'], [30, '30'], [60, '60']], o.fps, (v) => { o.fps = v; upd(); }),
      seg('How much', [['all', 'All of it'], ['test', '10 s speed test']], o.range, (v) => { o.range = v; upd(); }),
      size, row(btn('Render the video', () => busy(doRender), { class: 'main', disabled: !d }))
    ];
    if (S.result) {
      const { file, url, report } = S.result, can = navigator.canShare && navigator.canShare({ files: [file] });
      out.unshift(el('div', { id: 'result' },
        row(can ? btn('Save or share', () => navigator.share({ files: [file] }).catch((e) => { if (e.name !== 'AbortError') say('Sharing failed: ' + e.message, true); }), { class: 'main' }) : null,
          el('a', { href: url, download: file.name }, btn('Download', () => {}, { tabIndex: -1 })),
          btn('Copy report', async () => { try { await navigator.clipboard.writeText(report); say('Report copied'); } catch { say('Mark the text below and copy it'); } })),
        el('video', { src: url, controls: true, playsInline: true, preload: 'metadata' }), el('pre', {}, report)));
    }
    return out;
  }
};

/* Tapping sets the tempo and puts the beat under the finger. */
function tap() {
  if (!player.playing) { player.play(); S.taps = []; $('tapped').textContent = 'now tap along'; return; }
  const s = S.project.song, now = player.time + s.start;
  if (S.taps.length && now - S.taps[S.taps.length - 1] > 2) S.taps = [];
  S.taps.push(now);
  $('tapped').textContent = S.taps.length < 8 ? `${8 - S.taps.length} more` : 'done';
  if (S.taps.length < 8) return;
  const r = tapTempo(S.taps); S.taps = [];
  if (!r) return;
  player.pause();
  keepBeats(S.project, () => {
  s.bpm = r.bpm; const T = period(s);
  s.barShift = 0; s.offset = ((r.at % T) + T) % T; s.barShift = Math.round((r.at - s.offset) / T);
  firstBar(s); startAtBar(s, 0); });
  changed(); ui(); say(`Tapped ${r.bpm.toFixed(1)} BPM`);
}

function ui() {
  // Tiles keep their place in the row when the panel is made anew.
  const old = $('panel').querySelector('.tiles'), at = old ? old.scrollLeft : 0, same = $('panel').dataset.tab === S.tab;
  jobs = [];
  for (const [id, t] of [['toCanvas', 'Canvas'], ['toRender', 'Render']]) $(id).setAttribute('aria-pressed', S.tab === t);
  $('tabs').replaceChildren(...['Clips', 'Song', 'Transitions', 'Filters', 'FX', 'Looks'].map((t) => btn(t, () => { if (t !== 'Clips') slipEnd(); S.tab = t; ui(); $('panel').scrollTop = 0; if (t === 'Transitions' && S.project.trans.length) showTrans(); else line.trans = -1; line.draw(); }, { role: 'tab', 'aria-selected': t === S.tab })));
  $('panel').replaceChildren(...TABS[S.tab]().filter(Boolean));
  $('panel').dataset.tab = S.tab;
  const row_ = $('panel').querySelector('.tiles');
  if (row_ && same) row_.scrollLeft = at;
  drawTiles();
  line.draw(); clock(); acts();
}

// ---------- render ----------
let abort = null;
$('stop').onclick = () => abort && abort.abort();
async function doRender() {
  slipEnd();
  player.pause();
  if (player.showing) await player.showing;
  if (S.result) { URL.revokeObjectURL(S.result.url); S.result = null; }
  const p = structuredClone(S.project), o = S.out, size = outputSize(p.canvas, o.short), end = duration(p);
  abort = new AbortController();
  player.busy = true;
  $('cover').hidden = false; $('coverText').textContent = 'Starting'; $('coverSub').textContent = ''; $('bar').value = 0; $('tools').inert = true; $('transport').inert = true; for (const id of ['strip', 'acts', 'toCanvas', 'toRender']) $(id).inert = true;
  let lock = null, hid = false;
  const keep = async () => { try { lock = await navigator.wakeLock.request('screen'); } catch { /* not offered here */ } };
  const vis = () => { if (document.hidden) hid = true; else keep(); };
  document.addEventListener('visibilitychange', vis);
  await keep();
  try {
    const { file, stats } = await render({
      project: p, assets: S.assets, song: S.song, compositor: comp, w: size.w, h: size.h, fps: o.fps, from: 0, to: o.range === 'all' ? end : Math.min(10, end), signal: abort.signal,
      onProgress: (x) => { $('bar').value = x.done; $('coverText').textContent = `Rendering ${pct(x.done)}`; $('coverSub').textContent = x.spent > 1.5 ? `about ${mmss(x.left).replace(/\.\d$/, '')} left` : ''; }
    });
    S.result = { file, url: URL.createObjectURL(file), report: reportOf(file, stats, p, hid) };
    say('Your video is ready');
  } catch (err) {
    if (err.name === 'AbortError') say('Render stopped'); else say('The render failed: ' + err.message, true);
    if (err.name !== 'AbortError') console.error(err);
  } finally {
    document.removeEventListener('visibilitychange', vis);
    if (lock) lock.release().catch(() => {});
    player.busy = false; abort = null;
    $('cover').hidden = true; for (const id of ['tools', 'transport', 'strip', 'acts', 'toCanvas', 'toRender']) $(id).inert = false;
    comp.slots.forEach((s) => { s.key = null; });
    S.tab = 'Render'; ui(); $('panel').scrollTop = 0; player.show();
  }
}

function reportOf(file, s, p, hid) {
  const gl = comp.gl, info = gl.getExtension('WEBGL_debug_renderer_info');
  const used = [...new Set(p.clips.map((c) => c.asset))].map((id) => S.assets[id]);
  return [
    `Rendered ${s.length.toFixed(1)} s in ${s.seconds.toFixed(1)} s (${(s.length / s.seconds).toFixed(2)}x real time)`,
    `${s.w}x${s.h}, ${s.fps} fps, ${(file.size / 1e6).toFixed(1)} MB, ${s.videoCodec} + ${s.audioCodec || 'no sound'}, via ${s.where}`,
    `Per frame: reading ${s.readMs.toFixed(1)} ms, effect and encoding ${s.makeMs.toFixed(1)} ms, sound ${s.soundMs.toFixed(1)} ms`,
    `Effects: ${[p.look, ...p.clips.map((c) => c.look)].flatMap(chain).map((e) => defOf(e.id).name).join(', ') || 'none'}; transitions: ${[...new Set(p.trans.map((t) => t.type))].join(', ') || 'none'}`,
    `Preview ${S.preview}p${player.fps ? `, ${player.fps} pictures a second, ${pct(player.lateShare)} late` : ', not played'}${hid ? ', page was hidden for a while' : ''}`,
    ...used.map((a) => `Clip: ${a.w}x${a.h} ${a.codec}${a.hdr ? ' HDR' : ''}, ${a.duration.toFixed(1)} s, ${(a.size / 1e6).toFixed(0)} MB`),
    info ? `Graphics: ${gl.getParameter(info.UNMASKED_RENDERER_WEBGL)}` : '', navigator.userAgent
  ].filter(Boolean).join('\n');
}

for (const [id, t] of [['toCanvas', 'Canvas'], ['toRender', 'Render']]) $(id).onclick = () => { slipEnd(); S.tab = t; line.trans = -1; ui(); $('panel').scrollTop = 0; };

// ---------- transport ----------
$('play').onclick = () => { player.stopAt = 0; if (player.playing) player.pause(); else player.play(); };
$('add').onclick = () => $('pickClips').click();
$('undo').onclick = () => travel(-1);
$('redo').onclick = () => travel(1);
$('fold').onclick = () => { const f = $('line').classList.toggle('fold'); $('fold').textContent = f ? '▴' : '▾'; $('fold').setAttribute('aria-expanded', !f); };
$('home').onclick = () => player.seek(0);
$('zoomIn').onclick = () => line.setZoom(line.zoom * 1.5);
$('zoomOut').onclick = () => line.setZoom(line.zoom / 1.5);
const orig = (v) => (e) => { if (e.type === 'pointerdown') e.preventDefault(); player.bypass = v; player.show(); };
$('orig').addEventListener('pointerdown', orig(true));
for (const n of ['pointerup', 'pointerleave', 'pointercancel']) $('orig').addEventListener(n, orig(false));
$('orig').addEventListener('contextmenu', (e) => e.preventDefault());
addEventListener('keydown', (e) => {
  if (S.busy || e.target.closest('input:not([type=range])')) return;
  const p = S.project, step = e.shiftKey ? 'bar' : 'beat';
  if ((e.ctrlKey || e.metaKey) && e.key.toLowerCase() === 'z') { e.preventDefault(); travel(e.shiftKey ? 1 : -1); }
  else if (e.key === 's' && !e.ctrlKey && !e.metaKey && p.clips.length) doSplit();
  else if (e.key === ' ') { e.preventDefault(); $('play').click(); }
  else if (e.target.closest('input')) return;
  else if (e.key === 'ArrowRight' || e.key === 'ArrowLeft') { e.preventDefault(); const d = e.key === 'ArrowRight' ? 1 : -1; player.seek(snapTime(p.song, player.time + d * 0.002, step, 1, d)); }
  else if ((e.key === 'Delete' || e.key === 'Backspace') && line.selected >= 0) doDelete();
  else if (e.key === 'Escape') { slipEnd(); ui(); }
  else if (e.key === 'Home') player.seek(0); else if (e.key === 'End') player.seek(duration(p));
});
document.addEventListener('visibilitychange', () => { if (document.hidden) player.pause(); });

sizePreview(); ui(); comp.black();
if (!('VideoDecoder' in window) || !('VideoEncoder' in window)) say('This browser is too old for this test. On an iPhone it needs iOS 26 or newer.', true);
window.__editor = { S, player, comp, line }; // for the automatic checks
