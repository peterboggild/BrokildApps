import { CURVES, curveOf, landOn, travel as footage, speedAt, FASTEST, ride } from './speed.js';
import { SpeedView } from './speed-view.js';
import { KeyView } from './key-view.js';
import { standStill } from './touch.js';
import * as pcRender from './native.js';
import * as slowmo from './slowmo.js';
import { zoomStep, fill, wheelZoom, wheelWay } from './time-view.js';
import { placeOf, setPlace, layersAt, sourceTime, setSpeed, edgeState, uses, niceName, LOUDEST, PHOTO, gapOf, setGap, closeGap, newProject, newTransition, arrange, append, ontoBeats, settle, keepBeats, duration, outputSize, clipStart, fadeInto, period, snapTime, split, slip, maxIn, duplicate, insertAfter, removeClip, barAt, barStart, newOver, addOver, splitOver, laneFree, lift, lower, moveInto, moveBetween, moveClip, gapAt, fill as fillGap, LANES, setMeter, firstBar, startBar, startAtBar, beatAt } from './timeline.js';
import { stalls, openClip, lostClip, openSong, pictures, fileTime, filmstrip } from './media.js';
import { Analyser, tapTempo, followed, RATE } from './beat.js';
import { Compositor } from './compositor.js';
import { pace as rate, power, Player } from './player.js';
import { TimelineView } from './timeline-view.js';
import { openPhoto, sizeOf, stillPicture, BLENDS, FONTS } from './layers.js';
import { render, bitsFor } from './render.js';
import { list, defOf, make, defaults, emptyLook, isEmpty, chain, nameOf, STARTERS, cleanLook, parts, still, filtersOf, setFilters } from './effects.js';
import { helper } from './help.js';
import { exampleClip, exampleSong, wavFile } from './example.js';
import { FRACTAL, newShelf, matter, newFractal, ownPace, isPlanet, heightOf, SHAPES, COLOURS, MOVES, FEELS, canFly, shapeFace, faceReady, wornBy, shapeSliders, surprise, scenesIn, SOUNDS, rangeOf, baseOf, setBase, setKeys, setMod, keyed, valueAt, loose, COMBOS, comboOf, comboFace, HOWS, TILES, endless, withB, swapped, kindOf, calledShape } from './fractal.js';
import { cleanProject, usedBy, topId } from './project.js';
import * as area from './area.js';
import * as disk from './storage.js';

const $ = (id) => document.getElementById(id);
const phone = matchMedia('(pointer: coarse)').matches;
const S = {
  project: newProject(), doc: null, saved: 'new', assets: newShelf(), song: null, feats: null, tab: null, rippleKind: 'bars', meterFrom: 'all',
  preview: phone ? 360 : 540, auto: !phone, out: { short: 1080, fps: 30, high: false, range: 'all', fine: !phone }, result: null, busy: null, taps: [],
  fx: 0, open: null   // which look is being edited, which FX of its stack, and which of filter/colour shows its sliders
};
/* A phone has neither the memory nor the need for more than 1080p. */
const SIZES = [[720, '720p'], [1080, '1080p'], ...(phone ? [] : [[1440, '1440p'], [2160, '4K']])];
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
function seg(label, options, value, onpick, off = {}) { // off: { an option that cannot be chosen now: why not }
  const box = el('div', { class: 'seg' + (options.length > 6 ? ' many' : ''), role: 'group', 'aria-label': label });
  for (const [v, text] of options) box.append(btn(text, () => { for (const b of box.children) b.setAttribute('aria-pressed', b.dataset.v === String(v)); onpick(v); }, { 'aria-pressed': v === value }));
  options.forEach(([v], i) => { box.children[i].dataset.v = v; if (off[v]) { box.children[i].disabled = true; box.children[i].title = off[v]; } });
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
    zoom: () => { const k = line.zoom / 60; $('zoom1').hidden = line.tall || Math.abs(k - 1) < 0.05; $('zoom1').textContent = Math.round(k * 100) + '%'; acts(); }, away: () => { slipEnd(); if (line.selected >= 0 || line.item || line.gap >= 0) { line.selected = -1; line.layer = null; line.gap = -1; line.song = false; ui(); } else if (line.song || S.tab) { line.song = false; S.tab = null; ui(); } },
    song: () => { slipEnd(); pick('song'); ui(); },
    gap: (i) => { slipEnd(); pick('gap', i); ui(); },
    row: (x, y) => { quickOpen([x, y]); },
    whole: (which) => { slipEnd(); pick('all'); const l = S.project.look; openTab(which === 'finish' ? 'Finish' : l.fx.length ? 'FX' : 'Filters'); },
    ripple: (e) => (e.shiftKey ? (S.project.ripple === 'off' ? S.rippleKind : 'off') : S.project.ripple),
    why: (text) => { if (text) say(text); },
    slide: (v) => { slipTo(v); slipping(); }, slid: () => slipLoop(),
    layer: (id, dragging) => { if (id !== line.layer) slipEnd(); choose(id); if (!dragging && !line.slide) { const o = line.item; if (player.time < o.start || player.time >= o.end) player.seek(o.start + Math.min(0.1, (o.end - o.start) / 2)); } ui(); },
    moved: () => { frame(); clock(); },
    marked: () => ui(), // a key marker moved on the timeline: the key lane and the settings show it
    lift: lifted,
    into: (i, t, s) => { const p = S.project, n = p.cuts[i] - clipStart(p, i), j = moveInto(p, i, t, snapTime(p.song, s, p.snap, line.step)); if (j === false) { say('It cannot go there: a locked cut or a transition is in the way'); return; } if (p.cuts[j] - clipStart(p, j) < n - 1e-6) say('It fills the gap, from its beginning. Slip chooses another part of it'); line.selected = j; changed(true); ui(); },
    lower: (o, t) => { const n = o.end - o.start, i = lower(S.project, o, t); if (i === false) { say('A locked cut leaves no room for it here'); return; } if (S.project.cuts[i] - clipStart(S.project, i) < n - 1e-6) say('It fills the gap, from its beginning. Slip chooses another part of it'); line.layer = null; line.selected = i; changed(true); ui(); },
    select: (i) => { if (i !== line.selected || !line.slide) slipEnd(); pick('clip', i); ui(); },
    inserted: (i) => { line.many = []; line.selected = i; changed(true); ui(); },
    many: (ids) => { slipEnd(); if (ids.length === 1) pick('clip', ids[0]); else { pick('all'); line.many = ids.slice(); if (ids.length) S.tab = null; } ui(); },
    liftMany,
    trans: (i, dragging) => { slipEnd(); if (line.trans !== i || !S.tab) { pick('trans', i); S.tab = 'Transitions'; } if (dragging) { liveTrans(); clock(); acts(); } else { showTrans(); ui(); } }
  });
} catch (err) { say(err.message, true); throw err; }

function lifted(i) {
  slipEnd();
  if (S.project.clips.length < 2) { say('One clip must stay in the bottom row. Use + to put something on top of it.'); return null; }
  const v = $('view'), was = S.project.clips[i].place && clipBody(i).box(v.clientWidth, v.clientHeight)[0];
  const o = lift(S.project, i, !!S.assets[S.project.clips[i].asset].photo);
  if (!o) { say('All lanes are taken there'); return null; }
  if (was) o.scale = sized(o.scale * was / sizeOf(o, S.assets, v.clientWidth, v.clientHeight)[0]); // as large as it was seen
  choose(o.id); if (phone) foldSong(true); changed(true); ui(); return o;
    }
function clock() { nowInShelf(); for (const f of live) f(); $('clock').textContent = `${mmss(player.time)} / ${mmss(duration(S.project))}`; if ($('fromHere')) $('fromHere').textContent = `From bar ${barHere() - startBar(S.project.song) + 1}`; }
const seekShow = player.show.bind(player);
player.show = () => { seekShow(); if (line) line.draw(); clock(); if (S.ready) frame(); };
player.onframe = () => { line.draw(); clock(); if (S.tab === 'Speed' && lane) lane.draw(); };
const live = []; // what shows a value that changes over time, told as the time goes
player.onstate = () => { sharper(); frame(); if (player.playing && lost().length) { showLost(''); } $('play').textContent = player.playing ? '⏸' : '▶'; $('play').setAttribute('aria-label', player.playing ? 'Pause' : 'Play'); };
/* A phone may stop letting the page read a file that was picked. Then it has to be picked again. */
player.onfault = async (a, err) => {
  if (a.lost || a.photo || a.asking || S.assets[a.id] !== a) return;
  a.asking = true;
  try { if (a.file) await a.file.slice(0, 4096).arrayBuffer(); } catch {
    const b = await lostClip({ id: a.id, name: a.name, w: a.w, h: a.h, duration: a.duration, bytes: a.bytes || a.size, thumb: a.thumb.toDataURL('image/jpeg') });
    if (S.assets[a.id] !== a || S.busy) { a.asking = false; return; }
    player.pause(); S.assets[a.id] = Object.assign(b, { key: a.key, type: a.type, bytes: a.bytes || a.size, kept: true, ref: a.ref, file: null }); player.forget(a.id); a.input.dispose();
    showLost('The phone or browser no longer lets the app read it.'); ui(); player.show(); return;
  }
  a.asking = false; say(`${niceName(a.name)} does not play smoothly here (${err.message}). Projects, Copy report tells more.`);
};
player.onsilent = () => say('The phone or browser stopped the sound. Press Play again.');
/* On a PC the preview finds its own size: it begins well below what the machine can do, becomes sharper after a stretch that
   played smoothly, never sharper than the screen shows, and does not go back to a size that was too much. */
const STEPS = [180, 270, 360, 540, 720, 1080];
let room = 1080;
const strong = !phone && !/swiftshader|llvmpipe|software|basic render/i.test(graphics()) && (navigator.hardwareConcurrency || 4) >= 6 && (navigator.deviceMemory || 8) >= 8;
if (strong) { Object.assign(power, { ahead: 1.5, queue: 4, most: 6 }); S.preview = 720; comp.gap = 0.012; } else comp.ease = 0.75;
function graphics() { const gl = comp.gl, info = gl.getExtension('WEBGL_debug_renderer_info'); return info ? String(gl.getParameter(info.UNMASKED_RENDERER_WEBGL)) : ''; }
function sharper() {
  if (!player.playing && player.smooth >= 2 && comp.ease < (strong ? 1 : 0.75)) { comp.ease = Math.min(strong ? 1 : 0.75, comp.ease / 0.75); player.smooth = 0; return; } // fractals first get their size back
  if (!S.auto || player.playing || player.busy || !(player.smooth >= 2)) return;
  const v = $('view'), seen = Math.min(v.clientWidth, v.clientHeight) * (window.devicePixelRatio || 1), next = STEPS[STEPS.indexOf(S.preview) + 1];
  if (!next || next > room || S.preview >= seen) return;
  player.smooth = 0; S.preview = next; sizePreview(); if (S.tab === 'Canvas') ui();
}
player.onlag = (late) => {
  if (rate.gap < 0.02) { rate.gap = 0.028; return; } // first half as many pictures: that is hardly seen
  if (comp.frame - comp.part < 9 && comp.ease > 0.45) { comp.ease *= 0.75; return; } // a fractal is drawn smaller before everything else is
  if (!late) return;
  const i = STEPS.indexOf(S.preview);
  if (i > 0) { room = STEPS[i - 1]; S.preview = room; sizePreview(); say('Preview made lighter to keep up. The render is not affected.'); if (S.tab === 'Canvas') ui(); }
};
function sizePreview() { const { w, h } = outputSize(S.project.canvas, S.preview); player.resize(w, h); fitView(); }
/* The canvas keeps its shape and fills the space, whatever its real size. */
const look = { k: 1, x: 0, y: 0, of: '' }; // how close one looks at the canvas, and how far its middle is moved, in parts of its size; never part of the video
function fitView() {
  const box = $('screen'), W = box.clientWidth, H = box.clientHeight, [a, b] = S.project.canvas.split(':').map(Number), of = `${S.doc && S.doc.id} ${S.project.canvas}`;
  if (look.of !== of) Object.assign(look, { k: 1, x: 0, y: 0, of }); // another project or shape is seen whole
  const s = Math.min(W / a, H / b) * look.k, w = a * s, h = b * s, keep = (v, size, room) => { const m = Math.max(0, (size - room) / 2 / size) || 0; return Math.max(-m, Math.min(m, v)); };
  look.x = keep(look.x, w, W); look.y = keep(look.y, h, H);
  Object.assign($('view').style, { width: w + 'px', height: h + 'px', left: (W - w) / 2 + look.x * w + 'px', top: (H - h) / 2 + look.y * h + 'px' });
  $('screen').classList.toggle('near', look.k !== 1); $('whole1').hidden = look.k === 1; $('whole1').textContent = Math.round(look.k * 100) + '%'; if (S.ready) frame();
}
/* Look closer or from further away: k times the whole canvas, so that the point that was at (x0, y0) on the screen when the look was `was` comes to (x, y). */
function lookAt(k, was, [x0, y0], [x, y]) {
  k = Math.max(0.4, Math.min(8, k)); if (Math.abs(k - 1) < 0.04) k = 1;
  const r = $('screen').getBoundingClientRect(), cx = r.left + r.width / 2, cy = r.top + r.height / 2, z = k / was.k;
  Object.assign(look, { k, x: (x - cx - (x0 - cx - was.x * was.w) * z) / (was.w * z), y: (y - cy - (y0 - cy - was.y * was.h) * z) / (was.h * z) }); fitView();
}
const lookNow = () => ({ k: look.k, x: look.x, y: look.y, w: $('view').clientWidth, h: $('view').clientHeight });
const lookWhole = () => { Object.assign(look, { k: 1, x: 0, y: 0 }); fitView(); };
new ResizeObserver(fitView).observe($('screen'));

comp.onready = () => { if (S.tab === 'Colours') ui(); if (!player.playing) player.show(); };
/* What the song does at time t of the video, all of it or one part: 0 to 1. Worked out once per song. */
comp.heard = (p, t, src, slow) => {
  const f = S.feats, env = f && (src === 'loud' ? f.env : f.bands && f.bands[src]); if (!env) return 0;
  const e = ((f.moves ||= {})[src + !!slow] ||= followed(env, slow)), i = (t + p.song.start) * RATE, k = Math.max(0, Math.min(e.length - 2, Math.floor(i)));
  return e[k] + (e[k + 1] - e[k]) * Math.max(0, Math.min(1, i - k));
};
/* A song from before the parts were told apart is listened to once more, when one of them is asked for. */
async function hearParts() {
  const song = S.song, f = S.feats; if (!song || !f || f.bands || S.hearing) return;
  player.pause(); S.hearing = true;
  try { const got = await listen(song); if (S.feats === f) { f.bands = got.bands; f.moves = null; comp.heardId += 1; savedWords = ''; say(''); touch(); player.show(); ui(); } } catch (err) { say(`The song could not be listened to: ${err.message}`); } finally { S.hearing = false; }
}
const PARTS = ['bass', 'mid', 'high'], usesParts = () => { const p = S.project, own = [...p.clips, ...p.over]; return [p.finish, ...own.map((c) => c.fractal), ...[p, ...own].flatMap((c) => [c.look, ...parts(c.look)])].some((f) => f && [f.kick, ...Object.values(f.mod || {}).map((m) => m.src)].some((x) => PARTS.includes(x))); };
comp.onbad = () => say('This device cannot draw that shape. Choose another one.');
const fractalsIn = (p) => [...p.clips, ...p.over].filter((c) => c.fractal);
/* After anything that changes the edit. */
function changed(resettle) {
  const p = S.project; p.finish ||= make('colour');
  while (p.trans.length < p.clips.length - 1) p.trans.push(newTransition());
  p.trans.length = Math.max(0, p.clips.length - 1);
  if (line.trans >= p.trans.length) line.trans = -1;
  if (resettle) settle(S.project);
  player.time = Math.min(player.time, duration(S.project));
  $('empty').hidden = S.project.clips.length > 0;
  document.body.classList.toggle('bare', !S.project.clips.length);
  for (const id of [...new Set(fractalsIn(p).map((c) => kindOf(c.fractal)))].slice(0, 6)) comp.shape(id); // made ready before they are played
  if (!S.faces && fractalsIn(p).length) faceReady().then(() => { S.faces = true; line.draw(); shelfWas = ''; shelf(); });
  player.show(); acts();
}

// ---------- files ----------
const isPhoto = (f) => f.type.startsWith('image/') || /\.(jpe?g|png|webp|heic|heif|gif|avif)$/i.test(f.name);
/* New clips go to the end; into a gap when they were let go over one, or when one is chosen: the first at its beginning, the next after it, as long as
   there is room, and one too long for what is left fills it. */
async function addClips(files, spot = line.hole >= 0 ? clipStart(S.project, line.hole) - gapOf(S.project, line.hole) / 2 : null) {
  player.pause();
  const p = S.project;
  let bad = null, cut = false, first = -1;
  const add = (c, n) => { const g = spot === null ? -1 : gapAt(p, spot); if (g < 0) { append(p, c, n); return; } if (fillGap(p, c, g, n)) cut = true; if (first < 0) first = c.id; spot = p.cuts[g] + 1e-3; };
  for (const f of files) {
    say(`Reading ${f.name}`, true);
    try {
      if (isPhoto(f)) { const a = await openPhoto(f, 'p' + Date.now().toString(36) + nextClip); keepFile(a, f); add({ id: nextClip++, asset: a.id, ...PHOTO, move: 'in' }, barAt(p.song, beatAt(p.song, duration(p)) + 1e-3).len * period(p.song)); continue; }
      const a = await openClip(f);
      keepFile(a, f);
      // Begin a little way in: the first moments of a hand-held clip are usually the phone being raised.
      add({ id: nextClip++, asset: a.id, in: spot !== null && gapAt(p, spot) >= 0 ? 0 : a.duration > 6 ? 0.5 : 0, len: a.duration });
    } catch (err) { bad = `${f.name}: ${err.message}`; }
  }
  say(bad || (cut ? 'It fills the gap, from its beginning. Slip chooses another part of it' : null), !!bad);
  if (first >= 0) { line.gap = -1; line.selected = p.clips.findIndex((c) => c.id === first); }
  changed(); ui();
}

async function listen(song) {
  say('Listening to the song', true);
  const an = new Analyser(song.duration, song.sampleRate);
  let shown = 0;
  for await (const { buffer, timestamp } of song.chunks()) {
    an.push(Array.from({ length: Math.min(2, buffer.numberOfChannels) }, (_, c) => buffer.getChannelData(c)), timestamp);
    if (timestamp - shown > 10) { shown = timestamp; say(`Listening to the song: ${pct(timestamp / song.duration)}`, true); await new Promise((r) => setTimeout(r)); }
  }
  say('Finding the beat', true);
  await new Promise((r) => setTimeout(r, 30));
  return an.finish();
}
async function useSong(song, file) {
  const f = await listen(song);
  if (S.song) S.song.dispose();
  S.song = song; S.feats = f; comp.heardId += 1; keepFile(song, file);
  const s = S.project.song;
  forget(); // undo would bring back the old song's beat
  s.hits = f.hits;
  if (f.tempo) { s.bpm = f.tempo.bpm; s.offset = f.tempo.offset; s.barShift = f.tempo.barShift; } else { s.bpm = 120; s.offset = 0; s.barShift = 0; }
  s.meters = [{ bar: 0, num: 4, den: 4 }]; firstBar(s); startAtBar(s, 0);
  ontoBeats(S.project); player.time = 0;
  say(f.tempo ? (f.tempo.clear < 2.5 ? 'The beat is unclear here: check it with the click' : `Found ${f.tempo.bpm.toFixed(1)} BPM`) : 'No clear beat found: tap it in');
  changed(); ui();
}

async function busy(fn) { if (S.busy) return; S.busy = true; try { await fn(); } catch (err) { say(err.message || String(err), true); console.error(err); } finally { S.busy = null; keepHistory(); touch(); } }
$('pickClips').onchange = (e) => { const f = [...e.target.files]; e.target.value = ''; if (f.length) busy(() => addClips(f)); };
$('pickSong').onchange = (e) => { const f = e.target.files[0]; e.target.value = ''; if (f) busy(async () => { player.pause(); say('Opening the song', true); await useSong(await openSong(f), f); }); };
$('addFractal').onclick = () => { if (!S.busy) addFractal(); };
$('demo').onclick = () => busy(async () => {
  $('demo').disabled = true;
  try {
    const a = await exampleClip('sunset', 10, (x) => say(`Making example clip 1: ${pct(x)}`, true));
    const b = await exampleClip('night', 10, (x) => say(`Making example clip 2: ${pct(x)}`, true));
    await addClips([a, b, a, b]);
    if (!S.song) { const f = wavFile('Example song.wav', await exampleSong()); await useSong(await openSong(f), f); }
    arrange(S.project, 8); changed(); ui();
  } finally { $('demo').disabled = false; }
});
addEventListener('dragover', (e) => e.preventDefault());
addEventListener('drop', (e) => {
  e.preventDefault(); if (![...e.dataTransfer.types].includes('Files')) return; // something of ours, let go outside its place
  const items = [...e.dataTransfer.items].filter((x) => x.kind === 'file' && x.getAsFileSystemHandle).map((x) => [x.getAsFile(), x.getAsFileSystemHandle().catch(() => null)]);
  const box = $('line').getBoundingClientRect(), over = e.clientX >= box.left && e.clientX <= box.right && e.clientY >= box.top && e.clientY <= box.bottom && line.what(e.clientX - box.left, e.clientY - box.top), spot = over && over[0] === 'gap' ? line.t(e.clientX - box.left) : undefined;
  const f = [...e.dataTransfer.files], snd = f.find((x) => x.type.startsWith('audio/')), vid = f.filter((x) => x.type.startsWith('video/')), pic = f.filter((x) => x.type.startsWith('image/'));
  busy(async () => {
    for (const [x, h] of items) { const got = await h, same = got && f.find((y) => y.name === x.name && y.size === x.size); if (same) handles.set(same, got); }
    if (lost().length && vid.length) { await findLost(vid); return; }
    if (vid.length || !S.project.clips.length) await addClips([...vid, ...(S.project.clips.length ? [] : pic)].sort((a, b) => f.indexOf(a) - f.indexOf(b)), spot); else for (const x of pic) await addTop(x); if (snd) await useSong(await openSong(snd), snd); });
});

// ---------- projects ----------
/* Whether clips are copied into the app. S.copies is what was chosen for the project; without a choice a clip is pointed to where the
   browser can find it again by itself (a computer with Chrome or Edge), and copied where it cannot, on an iPhone above all. */
const canLink = !phone && !!window.showOpenFilePicker, keeps = () => S.copies ?? !canLink;
/* Songs and photos are small, and are copied into the browser's
   storage, one after the other, while one goes on working. */
let copying = Promise.resolve();
function keepFile(a, file) {
  if (a !== S.song) S.assets[a.id] = a;
  a.key = disk.newKey(); a.type = file.type; a.bytes = file.size; a.name = a.name || file.name;
  a.file = file; a.kept = false;
  if (S.disk === false) return;
  if (a.track && !keeps() && !MADE.test(file.name)) { a.ref = true; a.kept = true; const h = handles.get(file); if (h) disk.keepLink(a.key, h); return; }
  copyFile(a);
}
/* The example clips: made here, so nobody could find them again. They are always copied. */
const MADE = /^example (sunset|night) ?(drive)?\.mp4$/;
/* Files picked on a computer that can be linked to. */
const handles = new WeakMap();
function copyFile(a) {
  const { file } = a; a.ref = false; a.kept = false;
  a.copy = copying = copying.then(async () => { a.failed = null; try { await disk.putMedia(a.key, file); a.kept = true; } catch (err) { a.failed = err; } });
  a.again = () => { a.copy = copying = copying.then(async () => { if (a.kept) return; a.failed = null; try { await disk.putMedia(a.key, file); a.kept = true; } catch (err) { a.failed = err; } }); };
}
const words = () => { const { song: { hits, ...song }, ...rest } = S.project; return JSON.stringify([rest, song, S.doc.name, S.song && S.song.key, S.out.short, S.out.fps, S.out.high, S.rippleKind, S.copies, materials().map((a) => `${a.key} ${a.bytes}${a.ref ? ' ref' : ''}`)]); };
let savedWords = null, saveTimer, saving = null, asked = false;
function touch() {
  if (S.busy || S.disk === false || !S.ready) return;
  if (savedWords === null) { if (!S.project.clips.length && !S.song) return; } else if (words() === savedWords) return;
  if (S.saved !== 'saving') S.saved = 'waiting';
  showSaved(); clearTimeout(saveTimer); saveTimer = setTimeout(save, 700);
}
/* A row of numbers from 0 to 1 as a short text, and back. */
const packed = (e) => { let s = ''; for (let i = 0; i < e.length; i += 1) s += String.fromCharCode(Math.round(Math.max(0, Math.min(1, e[i])) * 255)); return btoa(s); }, unpacked = (t) => { const s = atob(t); return Float32Array.from({ length: s.length }, (_, i) => s.charCodeAt(i) / 255); };
const materials = () => [...[...usedBy(S.project)].map((id) => S.assets[id]), ...(S.song ? [S.song] : [])];
/* Writes the project down once all its files are safe, so what is stored is always whole. */
function save() {
  clearTimeout(saveTimer);
  if (saving) { S.again = true; return saving; }
  saving = (async () => {
    S.saved = 'saving'; showSaved();
    try {
      do {
        S.again = false;
        for (;;) {
          const wait = materials().filter((a) => !a.kept);
          if (!wait.length) break;
          for (const a of wait) if (a.failed) a.again();
          await Promise.all(wait.map((a) => a.copy));
          const bad = wait.find((a) => a.failed);
          if (bad) throw bad.failed;
        }
        const w = words(), all = materials(), song = S.song, f = S.feats;
        const r = { version: 1, id: S.doc.id, name: S.doc.name, changed: Date.now(), project: S.project, out: { short: S.out.short, fps: S.out.fps, high: S.out.high }, rippleKind: S.rippleKind, copies: S.copies === false ? 'no' : S.copies,
          files: all.map((a) => ({ id: a === song ? 'song' : a.id, key: a.key, name: a.name, type: a.type || '', bytes: a.bytes, ...(a === song || a.photo ? {} : { ref: !!a.ref, w: a.w, h: a.h, duration: a.duration, thumb: a.thumb.toDataURL('image/jpeg', 0.7) }) })),
          heard: song ? Array.from(f.env, (v) => Math.round(v * 255)) : null, parts: song && f.bands ? Object.fromEntries(Object.entries(f.bands).map(([k, e]) => [k, packed(e)])) : null };
        await disk.putProject(r);
        savedWords = w; S.savedAt = r.changed;
        try { localStorage.setItem('last-project-v1', S.doc.id); } catch { /* it is still in the list */ }
        if (!asked) { asked = true; if (navigator.storage.persist) navigator.storage.persist().catch(() => {}); }
      } while (S.again || words() !== savedWords);
      S.saved = 'saved';
    } catch (err) {
      S.saved = 'failed'; console.info('save', err);
      S.why = err.name === 'QuotaExceededError' ? 'there is not enough room for the clips on this device or in this browser' : err.message || String(err);
      say(`Not saved: ${S.why}. You can go on working, but do not close the page.`, true);
    } finally { saving = null; showSaved(); }
    return S.saved === 'saved';
  })();
  return saving;
}
const savedText = () => ({ new: 'Saved by itself as soon as there is something in it.', waiting: 'Saving…', saving: `Saving… ${materials().filter((a) => !a.kept).length ? 'copying the clips. Keep the page open.' : ''}`, saved: `Saved on this device at ${new Date(S.savedAt).toLocaleTimeString([], { hour: '2-digit', minute: '2-digit' })}.`, failed: `Not saved: ${S.why}.` }[S.saved]);
function showSaved() {
  $('docName').textContent = S.doc.name; $('docState').textContent = S.disk === false ? 'cannot save' : { new: 'projects', waiting: 'saving…', saving: 'saving…', saved: 'saved', failed: 'NOT SAVED' }[S.saved];
  $('toProjects').classList.toggle('bad', S.saved === 'failed');
  if ($('savedNote')) $('savedNote').textContent = savedText();
}
const mb = (b) => (b > 1e9 ? (b / 1e9).toFixed(1) + ' GB' : Math.max(1, Math.round(b / 1e6)) + ' MB');

/* One window at a time may have a project open, or they would write over each other. */
let release = null;
function claim(id) {
  if (!navigator.locks) return Promise.resolve(true);
  return new Promise((done) => {
    navigator.locks.request('project ' + id, { ifAvailable: true }, (lock) => {
      if (!lock) { done(false); return null; }
      const before = release;
      return new Promise((free) => { release = free; if (before) before(); done(true); });
    }).catch(() => done(true));
  });
}
/* Before leaving what is open. A second try leaves it even if it could not be saved. */
async function putAway() {
  player.pause(); slipEnd();
  if (S.disk === false || (savedWords === null && !S.project.clips.length && !S.song)) return true;
  if (savedWords !== words()) { say('Saving first', true); if (!(await save())) { if (S.leave) { S.leave = false; return true; } S.leave = true; say(`Not saved: ${S.why}. Do it once more to leave it anyway.`, true); return false; } }
  say(''); return true;
}
function clearDesk() {
  clearTimeout(saveTimer);
  for (const a of Object.values(S.assets)) if (a.input) a.input.dispose();
  if (S.song) S.song.dispose();
  if (S.result) { URL.revokeObjectURL(S.result.url); S.result = null; }
  player.stills.clear(); comp.forgetTrails(); comp.slots.forEach((s) => { s.key = null; });
  Object.assign(S, { project: newProject(), assets: newShelf(), song: null, feats: null, fx: 0, open: null, saved: 'new', savedAt: 0, leave: false, copies: undefined });
  pick('all'); line.slide = false; player.time = 0; savedWords = null; forget();
}
async function freshName() { const names = new Set((S.disk ? await disk.projects() : []).map((r) => r.name)); let n = 1; while (names.has('Video ' + n)) n += 1; return 'Video ' + n; }
async function newDoc() {
  if (!(await putAway())) return;
  const id = disk.newKey(); await claim(id);
  clearDesk(); S.doc = { id, name: await freshName() };
  S.tab = null; sizePreview(); changed(); comp.black(); undoKeys(); showSaved(); showLost(); ui();
}
/* Everything is opened before what is on the desk is put away, so a project that fails to open costs nothing. */
async function openDoc(r) {
  if (r.id !== S.doc.id && !(await claim(r.id))) throw new Error('That project is open in another window');
  const assets = {}; let song = null;
  try {
    let n = 0;
    for (const f of r.files) {
      say(`Opening “${String(r.name).slice(0, 60)}”: ${n += 1} of ${r.files.length}`, true);
      let file = f.ref ? await disk.linked(f.key) : await disk.media(f.key, f.name, f.type);
      if (f.ref && file && file.size !== f.bytes) file = null; // changed since: better asked for than wrong
      const a = !file ? await lostClip(f) : f.id === 'song' ? await openSong(file) : /^p/.test(f.id) ? await openPhoto(file, f.id) : await openClip(file);
      Object.assign(a, { key: f.key, type: f.type, bytes: file ? file.size : f.bytes, kept: true, ref: !!f.ref, file });
      if (f.id === 'song') song = a; else { a.id = f.id; assets[f.id] = a; }
    }
  } catch (err) { for (const a of Object.values(assets)) if (a.input) a.input.dispose(); if (song) song.dispose(); await claim(S.doc.id); throw err; }
  clearDesk();
  Object.assign(S.assets, assets); S.song = song; S.doc = { id: r.id, name: String(r.name || 'Video').slice(0, 60) };
  S.project = cleanProject(r.project, new Set(Object.keys(assets))); area.ready(S.project).then(() => { if (!player.playing) player.show(); });
  // a clip can never be longer than its file, whatever is written
  for (const c of [...S.project.clips, ...S.project.over]) if (c.asset && c.kind !== 'photo' && c.asset !== FRACTAL) { c.len = Math.min(c.len, assets[c.asset].duration); c.in = Math.min(c.in, Math.max(0, c.len - 0.05)); }
  S.feats = song && Array.isArray(r.heard) ? { env: Float32Array.from(r.heard, (v) => v / 255), hits: S.project.song.hits } : null; comp.heardId += 1;
  if (S.feats && r.parts) try { S.feats.bands = { bass: unpacked(r.parts.bass), mid: unpacked(r.parts.mid), high: unpacked(r.parts.high) }; } catch { /* listened to again when it is needed */ }
  if (r.out) { if (SIZES.some(([v]) => v === r.out.short)) S.out.short = r.out.short; S.out.high = r.out.high === true; if ([24, 30, 60].includes(r.out.fps)) S.out.fps = r.out.fps; }
  S.rippleKind = r.rippleKind === 'free' ? 'free' : 'bars'; S.copies = r.copies === true ? true : r.copies === 'no' ? false : undefined; // a plain false is from before there was a choice
  nextClip = topId(S.project) + 1; S.saved = 'saved'; S.savedAt = r.changed; S.tab = null;
  if (phone) foldSong(S.project.over.length > 0);
  sizePreview(); changed(true); savedWords = words(); undoKeys(); showSaved(); ui(); say(''); showLost(); if (usesParts()) setTimeout(hearParts, 500);
  try { localStorage.setItem('last-project-v1', r.id); } catch { /* it is still in the list */ }
}
/* Clips that have to be picked again. */
const lost = () => [...usedBy(S.project)].map((id) => S.assets[id]).filter((a) => a && a.lost);
let links = new Set(); // which of them the browser still has a link to
function showLost(why = '') {
  const l = lost(); $('lost').hidden = !l.length;
  if (!l.length) return;
const names = l.map((a) => niceName(a.name)).filter((x) => x !== 'clip');
  $('lostText').textContent = `${why ? why + ' ' : ''}${l.length === 1 ? 'Pick this clip' : `Pick these ${l.length} clips`} again${names.length ? `: ${names.slice(0, 3).join(', ')}${l.length > Math.min(3, names.length) ? ' and more' : ''}` : ''}`;
  if (!canLink && !why) $('lostText').prepend('The app is not allowed to look in your photos by itself. ', ...(keeps() ? ['Pick the clips one last time and it keeps them. '] : []));
  $('lostPick').textContent = canLink ? 'Find them' : 'Pick them';
  // the names a phone gives say nothing, so show what to look for
  $('lostText').append(el('span', { class: 'faces' }, ...l.slice(0, 12).map((a) => { const c = el('canvas', { width: 96, height: 96 }); c.getContext('2d').drawImage(a.thumb, 0, 0, 96, 96); return el('span', {}, c, `${a.duration.toFixed(0)} s`); })));
  if (!phone) Promise.all(l.map(async (a) => (await disk.hasLink(a.key) ? a.key : null))).then((k) => { links = new Set(k.filter(Boolean)); });
}
$('lostLater').onclick = () => { $('lost').hidden = true; };
async function relink(a, file, opened) {
  const b = opened || await openClip(file);
  Object.assign(b, { id: a.id, name: a.name, key: a.key, type: file.type, bytes: file.size, file, ref: a.ref && !keeps() && !MADE.test(a.name), kept: true });
  S.assets[a.id] = b; player.stills.delete(a.id); comp.slots.forEach((s) => { s.key = null; });
  const h = handles.get(file); if (h) await disk.keepLink(a.key, h);
  if (!b.ref) copyFile(b);
  for (const c of [...S.project.clips, ...S.project.over]) if (c.asset === a.id) c.len = b.duration;
}
$('lostPick').onclick = () => {
  if (S.busy) { showLost('Still working on something else, try again in a moment.'); return; }
  const l = lost(), made = l.filter((a) => MADE.test(a.name)), had = l.filter((a) => links.has(a.key));
  // The list of files must open in the same breath as the click, or a phone will not open it.
  if (!made.length && !had.length) { pickVideos('pickLost'); return; }
  busy(async () => {
    let no = 0, gone = 0;
    // On a computer the links may still be good and only need a yes. A no, or a question that came too late, keeps the link.
    for (const a of had) {
      const x = {}, f = await disk.linked(a.key, true, x);
      if (f && f.size === a.bytes) { try { await relink(a, f); } catch { gone += 1; links.delete(a.key); await disk.dropLink(a.key); } } else if (f || x.gone) { gone += 1; await disk.dropLink(a.key); } else no += 1;
    }
    for (const kind of ['sunset', 'night']) {
      const all = made.filter((a) => a.lost && a.name.includes(kind));
      if (all.length) { const f = await exampleClip(kind, 10, (x) => say(`Making the example clip again: ${pct(x)}`, true)); for (const a of all) await relink(a, f); }
    }
    say(''); changed(true); ui();
    showLost(no ? `The browser did not let the page open ${no} of them. Press Find them once more and say yes.` : gone ? 'Moved, renamed or changed since last time.' : '');
    if (!lost().length) say('All clips are back');
  });
};
/* How unlike two clips' small pictures are, 0 to 255. */
function unlike(a, b) {
  const [x, y] = [a, b].map((q) => { const c = el('canvas', { width: 16, height: 16 }), g = c.getContext('2d'); g.drawImage(q.thumb, 0, 0, 16, 16); return g.getImageData(0, 0, 16, 16).data; });
  return x.reduce((s, v, i) => s + Math.abs(v - y[i]), 0) / 768;
}
async function findLost(files) {
  let n = 0; const strange = [];
  for (const f of files) {
    say(`Looking at ${f.name}`, true);
    const l = lost(); if (!l.length) break;
    let b = null;
    try { b = await openClip(f); } catch { strange.push(f.name); continue; }
    // A phone may hand the same film over with another name or size, but hardly with another length and shape.
    const like = (a, d) => Math.abs(a.duration - b.duration) < d && Math.abs(a.w / a.h - b.w / b.h) < 0.02, near = l.filter((a) => like(a, 0.06));
    let hit = l.find((a) => a.name === f.name && a.bytes === f.size) || near.find((a) => a.bytes === f.size) || near.find((a) => a.name === f.name) || (near.length === 1 ? near[0] : null) || l.find((a) => a.name === f.name && like(a, 0.5));
    // Several of the same length: the one that looks the same.
    if (!hit && near.length) { const [d, a] = near.map((x) => [unlike(x, b), x]).sort((x, y) => x[0] - y[0])[0]; if (d < 25) hit = a; }
    // One missing, one picked, and it is long enough: take it.
    if (!hit && l.length === 1 && files.length === 1 && [...S.project.clips, ...S.project.over].every((c) => c.asset !== l[0].id || c.in + 0.5 < b.duration)) { [hit] = l; say(`Used ${f.name} in its place`); }
    if (!hit) { strange.push(f.name); b.input.dispose(); continue; }
    // The same film may have been added more than once: one pick is enough for all.
    const twins = l.filter((a) => a !== hit && a.bytes === hit.bytes && Math.abs(a.duration - hit.duration) < 0.01);
    await relink(hit, f, b); n += 1;
    for (const a of twins) { await relink(a, f); n += 1; }
  }
  const odd = strange.length ? `Not one of the missing clips: ${strange.slice(0, 3).join(', ')}${strange.length > 3 ? ' and more' : ''}.` : '';
  changed(true); ui(); showLost([n ? `${n} found.` : '', odd].filter(Boolean).join(' '));
  if (odd) say(odd); else if (n) say(lost().length ? `${n} found, ${lost().length} to go` : `All clips are back.${keeps() ? ' The app keeps them from now on.' : canLink ? '' : ' To avoid this next time, choose Keep copies under Projects.'}`);
}
$('pickLost').onchange = (e) => { const f = [...e.target.files]; e.target.value = ''; if (!f.length) return; if (S.busy) showLost('Still working on something else, try again in a moment.'); else busy(() => findLost(f)); };
/* On a computer that can keep links, clips are picked in the way that gives one. */
async function pickVideos(id) {
  if (phone || !window.showOpenFilePicker) { $(id).click(); return; }
  let got;
  try { got = await showOpenFilePicker({ multiple: true, types: [{ description: 'Video and photos', accept: { 'image/*': ['.jpg', '.jpeg', '.png', '.webp', '.gif', '.avif'], 'video/*': ['.mp4', '.mov', '.m4v', '.webm', '.mkv', '.ts'] } }] }); } catch (err) { if (err.name !== 'AbortError') $(id).click(); return; }
  const files = await Promise.all(got.map(async (h) => { const f = await h.getFile(); handles.set(f, h); return f; }));
  busy(() => (id === 'pickLost' ? findLost(files) : addClips(files)));
}

async function copyDoc() {
  if (!(await save())) return;
  const r = await disk.project(S.doc.id); await disk.putProject({ ...r, id: disk.newKey(), name: (r.name + ' copy').slice(0, 60), changed: Date.now() - 1 });
  say('Copied. You are still in the first one.'); ui();
}
/* Through the share sheet on a phone, where it can go to Files, Dropbox or a computer; a download on a PC. */
async function exportDoc() {
  if (lost().length) { showLost(); say('Pick the missing clips first, so that they can go into the file'); return; }
  if (savedWords !== words() && !(await save())) return;
  const r = await disk.project(S.doc.id), name = (r.name.replace(/[^\p{L}\p{N} _-]+/gu, ' ').trim() || 'video') + '.videoproject', file = new File([await disk.pack(r, (id) => S.assets[id].file)], name, { type: 'application/octet-stream' });
  if (phone && navigator.canShare && navigator.canShare({ files: [file] })) { try { await navigator.share({ files: [file] }); return; } catch (e) { if (e.name === 'AbortError') return; } }
  const url = URL.createObjectURL(file); el('a', { href: url, download: name }).click(); setTimeout(() => URL.revokeObjectURL(url), 600000);
  say(`Project file made: ${mb(file.size)}`);
}
$('pickProject').onchange = (e) => {
  const f = e.target.files[0]; e.target.value = '';
  if (f) busy(async () => { if (!(await putAway())) return; const r = await disk.unpack(f, (i, n) => say(`Reading the project file: ${i} of ${n}`, true)); await disk.putProject(r); await openDoc(r); });
};
async function listDocs(box) {
  let all, room;
  try { all = await disk.projects(); room = await navigator.storage.estimate(); } catch { return; }
  box.replaceChildren(...all.map((r) => {
    const here = r.id === S.doc.id;
    return el('div', { class: 'clip' + (here ? ' on' : '') }, el('div', { class: 'name' }, el('b', {}, here ? S.doc.name : r.name), el('small', {}, `${new Date(r.changed).toLocaleString([], { day: 'numeric', month: 'short', hour: '2-digit', minute: '2-digit' })} · ${mb(r.files.reduce((s, f) => s + (f.ref ? 0 : f.bytes || f.size || 0), 0))}${here ? ' · open now' : ''}`)),
      here ? null : btn('Open', () => busy(async () => { if (await putAway()) await openDoc(await disk.project(r.id)); })),
      btn('✕', (ev) => { const b = ev.currentTarget; if (b.textContent === '✕') { b.textContent = 'Delete?'; setTimeout(() => { b.textContent = '✕'; }, 3000); return; } busy(() => deleteDoc(r)); }, { 'aria-label': 'Delete ' + r.name }));
  }));
  if (room && room.quota && all.length) box.append(note(`${mb(room.usage)} used of about ${mb(room.quota)} this browser allows.`));
}
async function deleteDoc(r) {
  const here = r.id === S.doc.id;
  if (!here && !(await claimed(r.id))) throw new Error('That project is open in another window');
  if (here) { player.pause(); slipEnd(); clearTimeout(saveTimer); if (saving) await saving; }
  await disk.dropProject(r.id);
  if (here) { clearDesk(); const id = disk.newKey(); await claim(id); S.doc = { id, name: await freshName() }; sizePreview(); changed(); comp.black(); undoKeys(); showSaved(); showLost(); }
  await tidy(); openTab('Projects');
}
/* Is it free, without taking it? */
async function claimed(id) { if (!navigator.locks) return true; const { held } = await navigator.locks.query(); return !held.some((l) => l.name === 'project ' + id); }
/* Copies no project needs are let go, but never while another window may be in the middle of something. */
async function tidy() {
  if (navigator.locks) { const { held } = await navigator.locks.query(); if (held.some((l) => l.name.startsWith('project ') && l.name !== 'project ' + S.doc.id)) return; }
  await disk.sweep([...Object.values(S.assets), S.song].filter((a) => a && !a.ref).map((a) => a.key));
}
async function boot() {
  $('empty').inert = true;
  try {
    S.disk = await disk.works();
    if (!S.disk) { showSaved(); return; }
    S.doc.name = await freshName(); showSaved();
    let last = null; try { last = localStorage.getItem('last-project-v1'); } catch { /* none */ }
    const r = last && await disk.project(last).catch(() => null);
    if (r && r.files) await openDoc(r).catch(async (err) => { await claim(S.doc.id); say(`“${r.name}” did not open: ${err.message}`, true); });
    else await claim(S.doc.id);
    await tidy().catch(() => {});
  } finally { $('empty').inert = false; }
}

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
/* A look belongs to what is chosen; with nothing chosen, to the whole video. */
const scope = () => (line.item || line.selected >= 0 ? 'clip' : 'all');
function target() {
  const p = S.project;
  if (!p.clips.length) return null;
  if (scope() === 'all') return p.look;
  if (line.item) return (line.item.look = line.item.look || emptyLook());
  const c = p.clips[clipNow()];
  return (c.look = c.look || emptyLook());
}
/* Become another look or effect altogether, with nothing left of how the old one moved. */
const wear = (l, x) => { delete l.keys; delete l.mod; return Object.assign(l, x); };
const secondOf = (f) => { const { a, b, off } = where(f); return Math.max(a, Math.min(b, player.time)) + off; };
function done() { player.show(); ui(); }
/* Removed and added again, an effect comes back as it was set. */
const memory = new Map();
const remember = (e, of) => memory.set(e.id, still(e, secondOf(of)));
const recall = (id) => structuredClone(memory.get(id)) || make(id);
function favourite(id) {
  const on = store.favs.includes(id);
  return btn(on ? '★' : '☆', () => { store.favs = on ? store.favs.filter((x) => x !== id) : [...store.favs, id]; store.keep(); ui(); }, { 'aria-label': on ? 'Remove from favourites' : 'Make it a favourite', title: 'Favourites come first' });
}
function sliders(e, remove, more = []) {
  const d = defOf(e.id);
  return [
    el('div', { class: 'head' }, el('b', {}, d.name), ...more, d.kind === 'colour' ? null : favourite(e.id), btn('Reset', () => { const a = e.area; wear(e, make(e.id)); if (a) e.area = a; done(); }), btn('Remove', remove, { class: 'takeoff' })),
    ...(d.hint ? [note(d.hint)] : []),
    ...(d.area ? areaTools(e) : []),
    ...(d.kick ? [seg('Kick with', FOLLOWS().map(([v, n]) => [v, v === 'off' ? 'Nothing' : n]), e.kick, (v) => { e.kick = v; if (PARTS.includes(v)) hearParts(); player.show(); })] : []),
    ...Object.entries(d.params).map(([k, [label, , show]]) => knob(e, k, label, show || (d.kind === 'colour' && k !== 'vig' ? k === 'hue' ? (v) => degrees((v - 0.5) * 360) : half : pct), 0, 1)),
    knob(e, 'strength', 'Strength', pct, 0, 1)
  ];
}

/* At the playhead. While the song plays it cuts without stopping: tap along with the music. */
function doSplit() {
  const p = S.project, live = player.playing, t = player.time;
  slipEnd();
  if (!live && line.item) { if (!splitOver(p, line.item, t, nextClip, line.step)) { say('Put the playhead inside the layer to split it'); return; } line.layer = nextClip++; changed(); ui(); return; }
  const i = split(p, t, nextClip, line.step);
  if (i === false) { if (!live) say('Too close to a cut to split here. Move the timeline a little.'); return; }
  if (live && t >= clipStart(p, i)) player.handOver(p.clips[i - 1].id, nextClip);
  nextClip += 1; line.trans = -1;
  if (live) { line.selected = -1; line.layer = null; $('empty').hidden = true; } else { line.selected = i; player.seek(clipStart(p, i)); changed(); }
  ui();
}
function doDuplicate() {
  if (line.item) {
    player.pause(); slipEnd();
    const o = line.item, n = o.end - o.start, c = { ...structuredClone(o), id: nextClip };
    // right after itself, or on another lane when there is no room
    const at = o.end < duration(S.project) - 0.2 ? o.end : o.start;
    if (at === o.end && laneFree(S.project, o.lane, at, at + n)) S.project.over.push(Object.assign(c, { start: at, end: at + n }));
    else if (!addOver(S.project, c, at, n)) { say('All lanes are taken there'); return; }
    line.layer = nextClip++; player.seek(c.start + 0.05); changed(); ui(); return;
  } const i = line.selected; player.pause(); slipEnd(); if (!duplicate(S.project, i, nextClip)) { say('A locked cut leaves no room for a copy here'); return; } nextClip += 1; line.selected = i + 1; changed(true); ui(); }
/* Cut, copy and paste. What is copied stays in Syn, not on the computer's clipboard. A layer goes back in from the playhead, on a free lane;
   a clip of the bottom row goes in after the clip under the playhead, and what comes after moves on, as Duplicate does. */
let copied = null;
function doCopy(cut) {
  const p = S.project;
  if (line.item) copied = { layer: true, o: structuredClone(line.item), n: line.item.end - line.item.start };
  else if (chosen() === 'clip' && line.selected >= 0) { const i = line.selected, { gap, ...c } = structuredClone(p.clips[i]); copied = { layer: false, o: c, n: p.cuts[i] - clipStart(p, i) }; }
  else { say(`Choose a clip or a layer to ${cut ? 'cut' : 'copy'} first`); return; }
  if (cut) { doDelete(); say(`${copied.layer ? 'Layer' : 'Clip'} cut. Ctrl+V puts it back in at the playhead`); } else say(`${copied.layer ? 'Layer' : 'Clip'} copied. Ctrl+V puts it in at the playhead`);
}
function doPaste() {
  if (!copied) { say('Nothing copied yet: choose a clip or a layer and press Ctrl+C'); return; }
  const p = S.project, o = structuredClone(copied.o);
  if (o.asset && !S.assets[o.asset]) { say('What was copied belongs to another video'); return; }
  player.pause(); slipEnd(); o.id = nextClip++;
  if (copied.layer) { if (!addOver(p, o, player.time, copied.n)) { say('All lanes are taken there'); return; } line.selected = -1; line.layer = o.id; changed(); ui(); return; }
  if (!p.clips.length) { append(p, o, copied.n); line.layer = null; line.selected = 0; changed(true); ui(); return; }
  let i = p.cuts.findIndex((c) => player.time < c); if (i < 0) i = p.clips.length - 1;
  if (!insertAfter(p, i, o, copied.n)) { say('A locked cut leaves no room for it here'); return; }
  line.layer = null; line.selected = i + 1; player.seek(clipStart(p, i + 1) + 0.05); changed(true); ui();
}
function shutGap(i) { player.pause(); if (!closeGap(S.project, i)) { say('The gap cannot be closed: a locked cut is in the way'); return; } line.gap = -1; changed(); ui(); }
/* All the chosen clips up onto lanes; one clip must stay in the bottom row. */
function liftMany() {
  const ids = line.many.slice().sort((a, b) => b - a); let n = 0; player.pause();
  for (const i of ids) { if (S.project.clips.length < 2) { say('One clip must stay in the bottom row'); break; } if (!lifted(i)) break; n += 1; }
  pick('all'); if (n) changed(true); ui();
}
function doDelete() { player.pause(); slipEnd(); if (line.many.length > 1) { const p = S.project, ids = line.many.slice().sort((a, b) => b - a); for (const i of ids) removeClip(p, i); pick('all'); changed(true); ui(); return; } if (line.hole >= 0) { shutGap(line.hole); return; } if (line.item) { S.project.over = S.project.over.filter((o) => o !== line.item); line.layer = null; changed(); ui(); return; } removeClip(S.project, line.selected); line.selected = -1; line.trans = -1; changed(); ui(); }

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
  const p = S.project, { hits } = p.song, shape = p.canvas, held_ = line.item ? line.layer : null, clip = line.selected >= 0 ? p.clips[line.selected]?.id : null, tab = S.tab;
  delete p.songLevel; delete p.songOff; Object.assign(p, JSON.parse(past.list[past.at])); p.song.hits = hits;
  // what was chosen stays chosen, with its tool open, if it is still there
  const i = clip === null ? -1 : p.clips.findIndex((c) => c.id === clip); if (held_ !== null && p.over.some((o) => o.id === held_)) pick('layer', held_); else if (i >= 0) pick('clip', i); else pick('all');
  if (held_ !== null || clip !== null || line.trans < 0) S.tab = tab; S.fx = 0; S.open = null;
  if (p.canvas !== shape) sizePreview();
  changed(); ui(); undoKeys();
}
for (const n of ['pointerup', 'click', 'change', 'keyup']) document.addEventListener(n, () => setTimeout(() => { keepHistory(); touch(); if (S.ready && !line.drag) shelf(); }));

// ---------- slip: same place and length, another part of the footage ----------
let ends = null;
/* What is chosen, clip or layer: where it lies, how much footage it shows, and how far in that may begin. */
function held() {
  const p = S.project, o = line.item, i = line.selected;
  if (o) { const n = footage(o, period(p.song), 0, o.end - o.start); return { c: o, from: o.start, to: o.end, n, max: Math.max(0, o.len - n) }; }
  return { c: p.clips[i], from: clipStart(p, i), to: p.cuts[i], n: uses(p, i), max: maxIn(p, i) };
}
function slipTo(v) { if (line.item) line.item.in = Math.max(0, Math.min(v, held().max)); else slip(S.project, line.selected, v); }
function slipStart() {
  player.pause(); line.slide = true; S.tab = 'Slip'; line.trans = -1;
  const h = held();
  if (h.max < 0.05) { line.slide = false; say('This clip uses all its footage. Make it shorter first, then it can be slid.'); return; }
  if (player.time < h.from || player.time >= h.to) player.seek(h.from);
  ui(); slipping();
}
function slipEnd() { if (!line.slide) return; line.slide = false; player.loop = null; player.pause(); $('ends').hidden = true; ends = null; }
/* The first and last picture, following the finger. Only the latest place is fetched. */
async function slipping() {
  const { c, n } = held(), a = S.assets[c.asset];
  player.pause(); drawWhole(); line.draw();
  if (!ends || ends.clip !== c.id) { ends = { clip: c.id }; const box = $('screen'); ends.sinks = [0, 1].map(() => pictures(a, box.clientWidth / 2, box.clientHeight, 1)); }
  $('ends').hidden = false; ends.wish = true;
  if (ends.running) return;
  const e = ends; e.running = true;
  try {
    while (e.wish && ends === e) {
      e.wish = false;
      const got = await Promise.all([c.in, c.in + n - 0.03].map((s, k) => e.sinks[k].getCanvas(fileTime(a, s))));
      got.forEach((g, k) => { if (!g) return; const v = $('ends').querySelectorAll('canvas')[k]; v.width = g.canvas.width; v.height = g.canvas.height; v.getContext('2d').drawImage(g.canvas, 0, 0); });
    }
  } catch (err) { console.warn('slip', err); } finally { e.running = false; }
}
/* On letting go: that part again and again with the music. */
function slipLoop() {
  const h = held();
  $('ends').hidden = true;
  player.loop = { from: h.from, to: Math.min(h.to, duration(S.project)) }; player.stopAt = 0; player.time = player.loop.from; player.play();
}
/* The whole recording, with the part in use marked. */
function drawWhole() {
  const c = $('whole');
  if (!c || !line.slide) return;
  const { c: k, n } = held(), a = S.assets[k.asset], g = c.getContext('2d'), w = c.width, h = c.height;
  g.fillStyle = '#111a2a'; g.fillRect(0, 0, w, h);
  if (a.strip) g.drawImage(a.strip, 0, 0, w, h);
  const x0 = k.in / k.len * w, x1 = Math.min(w, (k.in + n) / k.len * w);
  g.fillStyle = 'rgba(4,6,11,.68)'; g.fillRect(0, 0, x0, h); g.fillRect(x1, 0, w, h);
  g.strokeStyle = '#ffb454'; g.lineWidth = 5; g.strokeRect(x0 + 2.5, 2.5, Math.max(4, x1 - x0 - 5), h - 5);
  if ($('part')) $('part').textContent = `${k.in.toFixed(1)} to ${(k.in + n).toFixed(1)} s of ${k.len.toFixed(1)} s`;
}
function slipPanel() {
  const { c: k, n } = held(), a = S.assets[k.asset];
  const c = el('canvas', { id: 'whole', width: 720, height: 104, 'aria-label': 'The whole recording: drag to choose the part' });
  const go = (e) => { const r = c.getBoundingClientRect(); slipTo((e.clientX - r.left) / r.width * k.len - n / 2); slipping(); };
  c.onpointerdown = (e) => { c.setPointerCapture(e.pointerId); go(e); }; c.onpointermove = (e) => { if (c.hasPointerCapture(e.pointerId)) go(e); }; c.onpointerup = () => slipLoop(); c.onpointercancel = c.onpointerup;
  filmstrip(a).then(drawWhole, () => {}); requestAnimationFrame(drawWhole);
  return [el('div', { class: 'head' }, el('b', { id: 'part' }, ''), btn('Done', () => { slipEnd(); ui(); }, { class: 'main' })), c, note('Drag on the clip in the timeline for fine steps, or here to jump. The clip keeps its place and length. Let go, and it plays in a loop with the music.')];
}

// ---------- the row of tools over the timeline ----------
const ICON = {
  shape: 'M12 3l8 4.5v9L12 21l-8-4.5v-9zM12 3v18M4 7.5l16 9M20 7.5l-16 9', both: 'M9 3a6 6 0 1 0 0 12a6 6 0 1 0 0-12M15 9a6 6 0 1 0 0 12a6 6 0 1 0 0-12', form: 'M4 7h9M17 7h3M4 17h3M11 17h9M15 5v4M9 15v4', hue: 'M12 3a9 9 0 1 0 0 18c2 0 2-1.500 1.500-2.500S13.500 16 15 16h2.500A3.500 3.500 0 0 0 21 12.500C21 7 17 3 12 3zM7.500 11h.01M10.500 7h.01M15 7.500h.01', camera: 'M3 7h11v10H3zM14 11l7-4v10l-7-4',
  add: 'M12 5v14M5 12h14', split: 'M12 3v18M8 7H4v10h4M16 7h4v10h-4', slip: 'M4 6v12M20 6v12M7 12h10M10 9l-3 3 3 3M14 9l3 3-3 3', copy: 'M9 9h11v11H9zM5 15H4V4h11v1',
  bin: 'M4 7h16M9 7V4h6v3M6 7l1 13h10l1-13M10 11v5M14 11v5', lock: 'M6 11h12v9H6zM8 11V8a4 4 0 0 1 8 0v3', chain: 'M10 14a4 4 0 0 0 6 .4l3-3a4 4 0 0 0-5.7-5.7l-1.2 1.2M14 10a4 4 0 0 0-6-.4l-3 3a4 4 0 0 0 5.7 5.7l1.2-1.2',
  sound: 'M4 9v6h4l5 4V5L8 9zM16.5 9a4 4 0 0 1 0 6M19 6.5a8 8 0 0 1 0 11', mute: 'M4 9v6h4l5 4V5L8 9zM17 9.5l5 5M22 9.5l-5 5', filter: 'M12 3s6 6.5 6 11a6 6 0 0 1-12 0c0-4.5 6-11 6-11zM9 14a3 3 0 0 0 3 3', fx: 'M12 3l1.8 5.2L19 10l-5.2 1.8L12 17l-1.8-5.2L5 10l5.2-1.8zM19 16v5M16.5 18.5h5M5 16v3M3.5 17.5h3',
  look: 'M6 3h12v18l-6-4.5L6 21z', song: 'M9 18V5l11-2v13M9 18a3 3 0 1 1-3-3 3 3 0 0 1 3 3zM20 16a3 3 0 1 1-3-3 3 3 0 0 1 3 3z', clips: 'M4 6h4M4 12h4M4 18h4M11 6h9M11 12h9M11 18h9', canvas: 'M4 8V4h4M16 4h4v4M20 16v4h-4M8 20H4v-4', back: 'M15 5l-7 7 7 7', text: 'M5 7V4h14v3M12 4v16M9 20h6', blend: 'M9 4a6 6 0 1 0 0 12A6 6 0 0 0 9 4zM15 8a6 6 0 1 0 0 12 6 6 0 0 0 0-12z',
  move: 'M12 3v18M3 12h18M9 6l3-3 3 3M9 18l3 3 3-3M6 9l-3 3 3 3M18 9l3 3-3 3', fade: 'M3 19L9 6h6l6 13M3 19h18', up: 'M12 15V4M7 9l5-5 5 5M4 20h16', beat: 'M8 21h8l-2.5-17h-3zM12 15l6-9M7 15h10', bars: 'M5 4v16M19 4v16M10 8v8M14.5 8v8', flag: 'M6 21V4h12l-3 4 3 4H6', trans: 'M3 5h8v14H3zM21 5l-7 7 7 7z', play: 'M7 4l13 8-13 8z', all: 'M4 5h7v6H4zM13 5h7v6h-7zM4 13h7v6H4zM13 13h7v6h-7z', eye: 'M2 12s4-7 10-7 10 7 10 7-4 7-10 7S2 12 2 12zM12 9a3 3 0 1 0 0 6 3 3 0 0 0 0-6z',
  speed: 'M4.5 18a9 9 0 1 1 15 0M12 14l4-5.5M12 14h.01',
  place: 'M4 9V4h5M20 15v5h-5M4 4l6 6M20 20l-6-6M15 4a5 5 0 0 1 5 5M9 20a5 5 0 0 1-5-5', undo: 'M9 14L4 9l5-5M4 9h10a6 6 0 0 1 0 12h-3', redo: 'M15 14l5-5-5-5M20 9H10a6 6 0 0 0 0 12h3', down: 'M6 9l6 6 6-6',
  finish: 'M4 7h10M18 7h2M16 5v4M4 12h3M11 12h9M9 10v4M4 17h8M16 17h4M14 15v4',
  snap: 'M6 4v8a6 6 0 0 0 12 0V4h-4v8a2 2 0 0 1-4 0V4zM6 8h4M14 8h4'
};
const stepText = () => { const s = line.step, k = S.project.triplets && s && s < 1 ? { 3: '⅓', 6: '⅙', 12: '1/12' }[Math.round(1 / s)] : { 0: 'bar', 1: '1', 0.5: '½', 0.25: '¼', 0.125: '⅛' }[s]; return { auto: k, beat: '1', bar: 'bar', hit: 'hit', off: 'off' }[S.project.snap]; };
const WIDE = matchMedia('(min-width:900px)'), BIG = matchMedia('(min-width:1100px) and (min-height:600px)');
const grown = () => { line.tall = BIG.matches; if (line.tall) $('zoom1').hidden = true; line.draw(); };
BIG.addEventListener('change', () => { if (S.ready) { grown(); ui(); } });
WIDE.addEventListener('change', () => { if (S.ready) ui(); });
/* What is chosen decides which tools there are. Only one thing is chosen at a time. */
function pick(what, id) {
  line.many = []; line.selected = what === 'clip' ? id : -1; line.layer = what === 'layer' ? id : null; line.trans = what === 'trans' ? id : -1; line.gap = what === 'gap' ? id : -1; line.song = what === 'song';
  if (HEAD.includes(S.tab)) S.tab = null;
}
const HEAD = ['Render', 'Projects', 'Keys'];
function chosen() {
  const n = S.project.clips.length;
  if (line.many.length > 1 && line.many.every((i) => i < n)) return 'many';
  return line.item ? 'layer' : line.selected >= 0 && line.selected < n ? 'clip' : line.trans >= 0 && line.trans < n - 1 ? 'trans' : line.hole >= 0 ? 'gap' : line.song ? 'song' : 'all';
}
const NAMES = { layer: () => (line.item.kind === 'text' ? 'Text' : line.item.kind === 'photo' ? 'Photo' : line.item.fractal ? 'Fractal' : line.item.kind === 'fx' ? 'Effect' : 'Layer'), clip: () => `${S.project.clips[line.selected].fractal ? 'Fractal' : 'Clip'} ${line.selected + 1}`, trans: () => `${line.trans + 1} to ${line.trans + 2}`, gap: () => 'Gap', song: () => 'Song', all: () => 'Whole video', many: () => `${line.many.length} clips` };
/* A tool: icon, name, and either the panel it opens or what it does. say: its longer name. */
const open = (icon, name, tab = name, o = {}) => ({ icon, name, tab, ...o }), does = (icon, name, fn, o = {}) => ({ icon, name, fn, ...o });
function tools(c) {
  const p = S.project, i = line.selected, it = line.item, any = p.clips.length > 0;
  const split = does('split', 'Split', doSplit, { say: 'Split at the playhead (S). While it plays: tap to cut' }), looks = [open('filter', 'Filters'), open('fx', 'FX'), open('look', 'Looks')]; // the three that dress the picture stand together
  const slipping_ = does('slip', 'Slip', () => { if (line.slide) { slipEnd(); S.tab = null; ui(); } else slipStart(); }, { on: !!line.slide, say: 'Slip: another part of the footage, same place and length' });
  const copy = does('copy', 'Duplicate', doDuplicate, { say: 'Duplicate the clip (Ctrl+D)' }), bin = does('bin', 'Delete', doDelete, { say: 'Delete the clip' }), sound = (x) => open(x.sound ? 'sound' : 'mute', 'Sound');
  const shaping = [open('shape', 'Shape'), open('both', 'Combine', 'Combine', { say: 'Combine: a second shape, put together with this one' }), open('form', 'Form'), open('hue', 'Colours'), open('camera', 'Camera'), open('beat', 'Beat')];
  if (c === 'clip') {
    const x = p.clips[i], photo = !!S.assets[x.asset].photo;
    return [...(x.fractal ? shaping : []), split, ...(x.fractal ? [] : photo ? [open('move', 'Movement')] : [open('speed', 'Speed'), slipping_, sound(x)]), open('place', 'Place'), ...looks, copy, does('up', 'Lift', () => { if (lifted(i)) line.draw(); }, { say: 'Lift it onto a lane above' }), bin];
  }
  if (it && it.kind === 'fx') return [...looks, open('fade', 'Fades'), split, copy, bin];
  if (c === 'layer') return [...(it.kind === 'text' ? [open('text', 'Words', 'Text', { say: 'The words, the letters and the colours' })] : it.fractal ? shaping : []), open('blend', 'Blend'), open('place', 'Place'), ...(it.kind === 'video' ? [open('speed', 'Speed'), slipping_, sound(it)] : []), ...looks, split, copy, bin];
  if (c === 'trans') { const t = p.trans[line.trans]; return [split, open('trans', 'Change', 'Transitions'), does('play', 'Try', playAround), does('lock', t.lock ? 'Locked' : 'Lock', () => { t.lock = !t.lock; say(t.lock ? 'Cut locked: it stays here, whatever is moved before it' : 'Cut unlocked'); line.draw(); acts(); }, { on: !!t.lock, say: t.lock ? 'Unlock this cut' : 'Lock this cut: ripple stops here' }), does('all', 'Use for all', () => { p.trans = p.trans.map((x) => ({ ...t, lock: x.lock })); settle(p); changed(); say('All transitions are now like this one'); })]; }
  if (c === 'many') return [does('up', 'Lift', liftMany, { say: 'Lift them onto lanes above' }), does('bin', 'Delete', doDelete, { say: 'Delete these clips' })];
  if (c === 'gap') return [does('bin', 'Close', () => shutGap(line.hole), { say: 'Close the gap' })];
  if (c === 'song') return S.song ? [...(any ? [split] : []), open(p.songOff ? 'mute' : 'sound', 'Level', 'Song'), open('beat', 'Tempo'), open('bars', 'Bars', 'Bars', { say: 'Time signature and bars' }), open('flag', 'Start', 'Start', { say: 'Where in the song the video starts' }), does('song', 'Change', () => $('pickSong').click(), { say: 'Another song' })] : [does('song', 'Add song', () => $('pickSong').click())];
  return [any ? open('add', 'Add') : does('add', 'Add', () => pickVideos('pickClips')), ...(any ? [split] : []), does('song', 'Song', () => { if (!S.song) { $('pickSong').click(); return; } pick('song'); S.tab = 'Song'; ui(); }), ...(any ? [...looks, open('finish', 'Finish', 'Finish', { say: 'Finish: brightness, contrast, hue and the rest, over everything' })] : []), open('canvas', 'Canvas'), ...(any ? [...(BIG.matches ? [] : [open('clips', 'Clips')]), open('snap', 'Grid', 'Grid', { say: 'Snapping and ripple' }), ...(p.trans.length ? [does('trans', 'Transitions', () => { pick('trans', nearestCut()); S.tab = 'Transitions'; showTrans(); ui(); })] : [])] : [])];
}
/* The panel for what is chosen when no tool has been opened: only where there is room for it, beside the picture. */
const FIRST = { many: 'Many', all: () => (BIG.matches && S.project.clips.length ? 'Filters' : 'Clips'), song: 'Song', trans: 'Transitions', gap: 'Gap', clip: () => { const a = S.assets[S.project.clips[line.selected].asset]; return a.id === FRACTAL ? 'Shape' : a.photo ? 'Movement' : a.sound ? 'Sound' : 'Filters'; }, layer: () => ({ text: 'Text', fx: 'Filters', fractal: 'Shape' }[line.item.kind] || 'Blend') };
const small = () => innerWidth < 600; // no room for the camera under the picture: there it is on only with its tool
function openTab(t) { if (t !== 'Slip') slipEnd(); S.eye = t === 'Camera' || (S.eye && t !== 'Place' && !small()); S.tab = t; ui(); $('panel').scrollTop = 0; }
function shut() { slipEnd(); if (small()) S.eye = false; S.tab = null; ui(); }
const svg = (icon) => `<svg viewBox="0 0 24 24" aria-hidden="true"><path d="${ICON[icon]}"/></svg>`;
let actsWere = '', ctxWas = '';
/* On a phone the tools lie in one row that slides: its right edge fades while there are more to come. */
function moreTabs() { const t = $('tabs'); t.classList.toggle('more', t.scrollWidth - t.clientWidth - t.scrollLeft > 8); }
$('tabs').addEventListener('scroll', moreTabs, { passive: true }); addEventListener('resize', moreTabs);
function acts() {
  if (!line) return;
  $('cam').hidden = !fractalsIn(S.project).length; $('cam').setAttribute('aria-pressed', !!(S.eye && ['clip', 'layer'].includes(chosen()) && curF()));
  const p = S.project, c = chosen(), list_ = tools(c), was = $('tabs').scrollLeft;
  if (innerWidth < 900 && p.clips.length && ['clip', 'layer', 'all'].includes(c)) list_.splice(c === 'all' ? list_.length : 0, 0, does('form', 'Quick', () => (quick.open ? quickShut() : quickOpen([innerWidth / 2, $('tabs').getBoundingClientRect().top])), { on: quick.open, say: 'Opacity, colour and the row of filters and effects' })); // on a phone the row beside the transport is full
  if (quick.open && quick.is !== [c, line.layer, line.selected].join()) quickDraw();
  const now = [c, NAMES[c](), S.tab, line.layer, p.ripple, p.snap, stepText(), ...list_.map((t) => t.icon + t.name + !!t.on)].join();
  if (now === actsWere) return;
  actsWere = now;
  const b = (t) => { const x = el('button', { type: 'button', 'aria-label': t.say || t.name, title: t.say || t.name, 'aria-pressed': t.tab ? S.tab === t.tab : !!t.on, onclick: t.fn || (() => (S.tab === t.tab && !WIDE.matches ? shut() : openTab(t.tab))) }); x.innerHTML = svg(t.icon); x.append(el('span', {}, t.name)); return x; };
  const back = c === 'all' ? null : b({ icon: 'back', name: NAMES[c](), say: 'Back: choose nothing', fn: () => { slipEnd(); pick('all'); S.tab = null; ui(); } });
  if (back) back.className = 'back';
  $('tabs').replaceChildren(...[back, ...list_.map(b)].filter(Boolean));
  $('tabs').scrollLeft = c === ctxWas ? was : 0; ctxWas = c; moreTabs();
  $('ripple').setAttribute('aria-pressed', p.ripple !== 'off'); $('snap').setAttribute('aria-pressed', p.snap !== 'off'); $('snapText').textContent = stepText();
}
$('ripple').onclick = () => { const p = S.project; p.ripple = p.ripple === 'off' ? S.rippleKind : 'off'; say(p.ripple === 'off' ? 'Each clip moves by itself. Deleting one leaves a gap' : p.ripple === 'bars' ? 'Everything after follows, in whole bars' : 'Everything after follows'); ui(); };
$('snap').onclick = () => { const p = S.project; if (p.snap === 'off') p.snap = S.snapWas || 'auto'; else { S.snapWas = p.snap; p.snap = 'off'; } ui(); };
for (const [id, i] of [['ripple', 'chain'], ['snap', 'snap'], ['orig', 'eye'], ['cam', 'camera'], ['undo', 'undo'], ['redo', 'redo']]) $(id).insertAdjacentHTML('afterbegin', svg(ICON[i] ? i : 'snap'));

// ---------- what is needed all the time: quick tools beside the transport, and the row of what a clip wears ----------
/* One small window over the timeline (#qpop) with, for what is chosen: the row of colour, filters and effects in the order they are applied,
   its opacity, and the colour sliders. On a wide screen the buttons that open it stand beside the transport, with Split, Duplicate and
   Delete; on a phone, where that row is full, one tool called Quick opens it. */
const quick = { open: false, sel: -1, at: null, is: '' };
const opaque = () => { const o = line.item || (chosen() === 'clip' ? S.project.clips[line.selected] : null); return o && o.kind !== 'fx' ? o : null; };
const opacityOf = (o) => o.opacity ?? 1;
function setOpacity(o, v) { v = Math.max(0, Math.min(1, v)); if (line.item === o || 'lane' in o) o.opacity = v; else if (v >= 0.995) delete o.opacity; else o.opacity = v; player.show(); line.draw(); }
function rowOf(l) { return l ? [...(l.colour ? [['colour', l.colour, 0]] : []), ...filtersOf(l).map((e, i) => ['filter', e, i]), ...l.fx.map((e, i) => ['fx', e, i])] : []; }
function quickShut() { if (!quick.open) return; quick.open = false; $('qpop').hidden = true; for (const b of document.querySelectorAll('#quick button[aria-pressed]')) b.setAttribute('aria-pressed', false); acts(); }
function quickOpen(at) { quick.open = true; quick.at = at || quick.at; quick.sel = -1; quickDraw(); acts(); }
function quickDraw() {
  if (!quick.open) return;
  const box = $('qpop'), l = target(), o = opaque(), row = rowOf(l), c = chosen(), parts_ = [];
  quick.is = [c, line.layer, line.selected].join();
  const head = el('div', { class: 'head' }, el('b', {}, c === 'all' || !['clip', 'layer'].includes(c) ? 'Whole video' : NAMES[c]()), btn('✕', quickShut, { 'aria-label': 'Close' }));
  parts_.push(head);
  { const b = (icon, name, fn) => { const x = el('button', { type: 'button', title: name, onclick: fn }); x.innerHTML = svg(icon); x.append(el('span', {}, name.split(' ')[0])); return x; }; if (c === 'clip' || c === 'layer') parts_.push(el('div', { class: 'qdo' }, b('split', 'Split at the playhead', () => doSplit()), b('copy', 'Duplicate', () => doDuplicate()), b('bin', 'Delete', () => { quickShut(); doDelete(); }))); }
  if (l) {
    quick.sel = Math.min(quick.sel, row.length - 1);
    const go = (kind, i) => { if (kind === 'fx') { S.fx = i; S.tab = 'FX'; } else { S.open = kind; S.fl = i; S.tab = 'Filters'; } ui(); };
    const chips = row.map(([kind, e, i], n) => { const b = el('button', { type: 'button', class: 'chip' + (n === quick.sel ? ' sel' : ''), title: 'Its place in the row. Press for its settings', onclick: () => { quick.sel = n; if (innerWidth >= 900) go(kind, i); quickDraw(); } }); b.innerHTML = svg(kind === 'colour' ? 'hue' : kind); b.append(el('span', {}, defOf(e.id).name)); return b; });
    const sel = row[quick.sel], list_ = sel && (sel[0] === 'fx' ? l.fx : sel[0] === 'filter' ? filtersOf(l) : null);
    const put = (list2) => { if (sel[0] === 'fx') l.fx = list2; else setFilters(l, list2); };
    const shift = (d) => () => { const a = list_.slice(), i = sel[2]; [a[i], a[i + d]] = [a[i + d], a[i]]; put(a); quick.sel += d; changed(); done(); quickDraw(); };
    const off = () => { if (sel[0] === 'colour') l.colour = null; else { const a = list_.slice(); a.splice(sel[2], 1); put(a); } quick.sel = -1; S.open = null; changed(); done(); quickDraw(); };
    parts_.push(el('div', { class: 'qrow' }, ...(row.length ? chips.flatMap((x, n) => (n ? [el('i', {}, '›'), x] : [x])) : [note('Nothing on it yet. Filters and FX put things here.')])));
    if (sel) parts_.push(row_(btn('◀', shift(-1), { disabled: !list_ || sel[2] === 0, 'aria-label': 'Earlier' }), btn('▶', shift(1), { disabled: !list_ || sel[2] === list_.length - 1, 'aria-label': 'Later' }), btn('Take off', off)));
    else if (row.length > 1) parts_.push(note('Applied from left to right. Press one to move it or take it off.'));
  }
  if (o) parts_.push(slide('Opacity', opacityOf(o), 1, pct, (v) => setOpacity(o, v), () => changed()));
  if (l) {
    const e = () => l.colour, d = defaults('colour');
    parts_.push(...Object.entries(defOf('colour').params).map(([k, [label]]) => slide(label, e() ? baseOf(e(), k) : d[k], 1, k === 'vig' ? pct : k === 'hue' ? (v) => degrees((v - 0.5) * 360) : half, (v) => {
      const x = (l.colour = l.colour || make('colour')); if (Math.abs(v - 0.5) < 0.012 && k !== 'vig') v = 0.5;
      if ((x.keys && x.keys[k]) || (x.mod && x.mod[k])) { say(label + ' has markers here: use Filters, Colour'); return; } setBase(x, k, v); player.show();
    }, () => { changed(); line.draw(); })));
    parts_.push(row_(btn('Colour as it was', () => { if (l.colour) { l.colour = null; changed(); done(); quickDraw(); } })));
  }
  box.replaceChildren(...parts_); box.hidden = false;
  const a = quick.at || [innerWidth / 2, innerHeight / 2], w = box.offsetWidth, h = box.offsetHeight;
  box.style.left = Math.max(6, Math.min(innerWidth - w - 6, a[0] - w / 2)) + 'px'; box.style.top = Math.max(6, a[1] - h - 10) + 'px';
}
const row_ = (...k) => el('div', { class: 'row' }, ...k);
{
  const q = $('quick'), b = (icon, name, fn, o = {}) => { const x = el('button', { type: 'button', 'aria-label': name, title: name, onclick: fn, ...o }); x.innerHTML = svg(icon); q.append(x); return x; };
  const over = (x) => { const r = x.getBoundingClientRect(); return [r.left + r.width / 2, r.top]; };
  b('split', 'Split at the playhead (S)', () => doSplit()); b('copy', 'Duplicate (Ctrl+D)', () => doDuplicate()); b('bin', 'Delete', () => doDelete());
  const more = b('form', 'Opacity, colour and the row of filters and effects, for what is chosen', () => { if (quick.open) quickShut(); else { more.setAttribute('aria-pressed', true); quickOpen(over(more)); } }, { 'aria-pressed': false, id: 'quickMore' });
  $('screen').parentNode.append(el('div', { id: 'qpop', hidden: true }));
  addEventListener('pointerdown', (e) => { if (quick.open && !e.target.closest('#qpop, #quick, #tabs, #line, #panel')) quickShut(); }, true);
  addEventListener('resize', quickShut);
  /* Split, Duplicate and Delete stand beside the transport only where there is room for them; they are in the window too. */
  const fit = () => { q.classList.remove('tight'); const t = $('transport'); if (t.scrollWidth > t.clientWidth + 1) q.classList.add('tight'); };
  new ResizeObserver(fit).observe($('transport'));
}
/* Alt and the wheel over a clip or a layer on the timeline: its opacity. (The wheel alone moves the timeline.) */
let opaqueDone = 0;
addEventListener('wheel', (e) => {
  if (!e.altKey || e.ctrlKey || e.target !== $('line') || S.busy) return;
  e.preventDefault(); e.stopImmediatePropagation();
  const r = $('line').getBoundingClientRect(), x = e.clientX - r.left, y = e.clientY - r.top, t = line.t(x), p = S.project;
  let o = null;
  if (y >= line.cy && y <= line.cy + line.ch) { const i = p.cuts.findIndex((c) => t < c); if (i >= 0 && t >= clipStart(p, i)) o = p.clips[i]; }
  else if (y < line.cy) { const lane = line.laneAt(y); o = p.over.find((v) => v.lane === lane && v.kind !== 'fx' && t >= v.start && t < v.end) || null; }
  if (!o) return;
  const d = e.deltaY || e.deltaX; setOpacity(o, Math.round((opacityOf(o) - Math.sign(d) * 0.05) * 20) / 20); say('Opacity ' + pct(opacityOf(o)));
  clearTimeout(opaqueDone); opaqueDone = setTimeout(() => { changed(); if (quick.open) quickDraw(); }, 400);
}, { capture: true, passive: false });

// ---------- layers ----------
function choose(id) { pick('layer', id); }
function laid(o, n, t = player.time, lane = -1) {
  if (!S.project.clips.length) { say('Add a clip first: layers lie on top of the clips'); return; }
  player.pause(); slipEnd();
  if (!addOver(S.project, o, snapTime(S.project.song, t, S.project.snap, line.step), n)) { say(`All ${LANES} lanes are taken here`); return; }
  if (lane >= 0 && laneFree(S.project, lane, o.start, o.end, o.id)) o.lane = lane;
  choose(o.id); if (o.kind === 'text') S.tab = 'Text'; if (o.fractal) S.tab = 'Shape'; if (o.kind === 'fx' && !['Filters', 'FX', 'Looks'].includes(S.tab)) S.tab = 'Filters'; if (phone) foldSong(true);
  player.seek(Math.min(o.start + 0.1, o.end)); changed(); ui();
}
const twoBars = (t = player.time) => barAt(S.project.song, beatAt(S.project.song, t)).len * 2 * period(S.project.song);
async function addTop(f) {
  say(`Reading ${f.name}`, true);
  const film = !isPhoto(f);
  const id = nextClip++, a = film ? await openClip(f) : await openPhoto(f, 'p' + Date.now().toString(36) + id);
  keepFile(a, f); say('');
  laid(newOver({ id, kind: film ? 'video' : 'photo', asset: a.id, len: film ? a.duration : 1e6 }), film ? a.duration : twoBars());
}
function addText() { laid(newOver({ id: nextClip++, kind: 'text', text: { say: 'Your text', font: 'clean', colour: '#ffffff', outline: false, box: '' } }), twoBars()); }
/* A fractal needs no file. After the last clip it is a picture of its own; on top only the shape is seen, with the clips behind it. */
function addFractal(top, f) {
  const p = S.project;
  if (top) { laid(newOver({ id: nextClip++, kind: 'fractal', asset: FRACTAL, ...PHOTO, fractal: newFractal({ clear: true, shape: 'kaleidoscopic', ...f }) }), twoBars() * 2); return; }
  player.pause(); slipEnd();
  append(p, { id: nextClip++, asset: FRACTAL, ...PHOTO, fractal: newFractal(f) }, twoBars(duration(p)) * 2);
  pick('clip', p.clips.length - 1); S.tab = 'Shape'; player.seek(clipStart(p, p.clips.length - 1) + 0.05); changed(); ui();
}
/* An effect of its own on a lane: it works on everything below it, for as long as it lasts. */
/* An effect on a lane, with a beginning and an end of its own. What the whole video wears goes onto it (that is what was just chosen, with nothing
   chosen on the timeline): the whole video is left without it, so the effect is on only where the lane is. */
function addEffect() {
  const p = S.project, moving = !isEmpty(p.look), look = moving ? p.look : emptyLook(), o = newOver({ id: nextClip++, kind: 'fx', look });
  if (moving) p.look = emptyLook();
  laid(o, twoBars());
  if (!p.over.includes(o)) { if (moving) p.look = look; return; }
  if (moving) { o.mark = o.start; changed(); ui(); say(`${nameOf(look) || 'The look'} is now on a lane: drag its ends to choose where in the video it is on`); }
}
/* An effect dragged from the panel to the timeline: onto a clip, a layer or a cut it belongs to that; anywhere else it becomes a block. */
let carried = null;
function landing(e) {
  const p = S.project, r = $('line').getBoundingClientRect(), x = e.clientX - r.left, y = e.clientY - r.top, t = Math.max(0, line.t(x)), d = defOf(carried), [what, id] = line.what(x, y);
  if (!p.clips.length || x < line.left) return null;
  if (d.kind === 'transition') { let i = -1; p.trans.forEach((_, k) => { if (!gapOf(p, k + 1) && (i < 0 || Math.abs(p.cuts[k] - t) < Math.abs(p.cuts[i] - t))) i = k; }); return i < 0 ? null : { what: 'trans', id: i, says: d.name }; }
  if (what === 'clip') return { what, id, says: `${d.name} on clip ${id + 1}` };
  if (what === 'layer') return { what, id, says: `Add ${d.name}` };
  if (what === 'whole') return { what, says: `${d.name} on the whole video` };
  if (t >= duration(p) || y > line.sy) return null;
  const start = snapTime(p.song, t, p.snap, line.step), end = Math.min(duration(p), start + twoBars(t)), lane = line.laneAt(y);
  return end - start < 0.1 ? null : { what: 'new', start, end, lane, says: `${d.name} from here` };
}
function putOn(l, id) {
  const k = defOf(id).kind;
  if (k === 'fx') { S.fx = l.fx.findIndex((e) => e.id === id); if (S.fx < 0) { l.fx.push(recall(id)); S.fx = l.fx.length - 1; } S.tab = 'FX'; }
  else if (k === 'colour') { l.colour = l.colour || make(id); S.open = k; S.tab = 'Filters'; }
  else { const F = filtersOf(l); let at = F.findIndex((e) => e.id === id); if (at < 0) { if (F.length >= 6) F.pop(); F.push(recall(id)); setFilters(l, F); at = F.length - 1; } S.fl = at; S.open = k; S.tab = 'Filters'; } // a filter dropped on something comes on top of the filters it has
}
function landed(at, id) {
  const p = S.project; player.pause(); slipEnd();
  if (at.what === 'trans') { const tr = p.trans[at.id]; tr.type = id; if (!tr.beats) tr.beats = 1; settle(p); pick('trans', at.id); S.tab = 'Transitions'; changed(); ui(); playAround(); return; }
  if (at.what === 'new') { const look = emptyLook(); putOn(look, id); laid(newOver({ id: nextClip++, kind: 'fx', look }), at.end - at.start, at.start, at.lane); return; }
  if (at.what === 'whole') { pick('all'); putOn(target(), id); changed(); done(); return; }
  pick(at.what, at.id); putOn(target(), id);
  const o = line.item, a = o ? o.start : clipStart(p, at.id), b = o ? o.end : p.cuts[at.id]; if (player.time < a || player.time >= b) player.seek(a + Math.min(0.5, (b - a) / 2));
  changed(); done();
}
/* A clip dragged from the list of clips to the timeline: over a gap, or past the end, it moves there. */
function listLanding(e) {
  const p = S.project, r = $('line').getBoundingClientRect(), x = e.clientX - r.left, y = e.clientY - r.top, i = dragged;
  if (i < 0 || i >= p.clips.length || x < line.left || y < line.cy - 8 || y > line.cy + line.ch + 8) return null;
  const copy = e.ctrlKey; // with Ctrl the clip stays where it is and a copy of it is put in
  const t = Math.max(0, line.t(x)), g = gapAt(p, t), n = p.cuts[i] - clipStart(p, i), s = snapTime(p.song, t, p.snap, line.step), k = line.joinNear(x, copy ? -9 : i);
  if (k !== null) { const a = k < 0 ? 0 : p.cuts[k]; return { what: 'gap', i, k, copy, start: a, end: a + n, says: copy ? 'Push a copy in here' : 'Push it in here' }; }
  if (g >= 0) return { what: 'gap', i, t, s, copy, near: !copy && (g === i || g === i + 1), start: clipStart(p, g) - gapOf(p, g), end: clipStart(p, g), says: copy ? 'A copy here' : 'Move it here' };
  if (t >= duration(p) && (copy || i < p.clips.length - 1)) { const a = Math.max(duration(p), s); return { what: 'gap', i, t, s, copy, start: a, end: a + n, says: copy ? 'A copy here' : 'Move it here' }; }
  return null;
}
$('line').addEventListener('dragover', (e) => { if (dragged < 0 || S.busy) return; e.preventDefault(); line.drop = listLanding(e); e.dataTransfer.dropEffect = !line.drop ? 'none' : line.drop.copy ? 'copy' : 'move'; line.draw(); });
$('line').addEventListener('drop', (e) => {
  if (dragged < 0) return; e.preventDefault(); e.stopPropagation(); const at = S.busy ? null : listLanding(e); dragged = -1; line.drop = null;
  if (!at) { line.draw(); return; }
  player.pause(); slipEnd();
  if (at.copy) { const p = S.project, h = at.k !== undefined ? moveBetween(p, at.i, at.k, nextClip) : moveInto(p, at.i, at.t, at.s, nextClip); if (h === false) { say('A copy cannot go there: a locked cut or a transition is in the way'); line.draw(); return; } nextClip += 1; pick('clip', h); player.seek(clipStart(p, h)); changed(true); ui(); return; }
  if (at.k !== undefined) { const h = moveBetween(S.project, at.i, at.k); if (h === false) { say('It cannot go there: a locked cut or a transition is in the way'); line.draw(); } else line.on.inserted(h); return; }
  if (at.near) { const p = S.project, o = { step: line.step, ripple: 'off' }; if (moveClip(p, at.i, at.s, o)) { line.selected = at.i; changed(true); ui(); } else { say(o.why); line.draw(); } return; }
  line.on.into(at.i, at.t, at.s);
});
$('line').addEventListener('dragover', (e) => { if (!carried || S.busy) return; e.preventDefault(); line.drop = landing(e); e.dataTransfer.dropEffect = line.drop ? 'copy' : 'none'; line.draw(); });
$('line').addEventListener('dragleave', () => { if (!carried && dragged < 0) return; line.drop = null; line.draw(); });
$('line').addEventListener('drop', (e) => { if (!carried) return; e.preventDefault(); e.stopPropagation(); const at = S.busy ? null : landing(e), id = carried; carried = null; line.drop = null; inFront('line'); if (at) landed(at, id); else line.draw(); });
const partOnly = () => (scope() !== 'all' ? [] : isEmpty(S.project.look) ? [row(btn('For a part of the video only', addEffect, { title: 'Lays an effect on a lane, with a beginning and an end of its own' }))]
  : [row(btn('Only for a part of the video', addEffect, { title: 'Moves what the whole video wears now onto a lane, with a beginning and an end of its own' }))]);
const fxThumb = () => { const c = el('canvas', { width: 128, height: 128 }), g = c.getContext('2d'); g.fillStyle = '#1d4f7a'; g.fillRect(0, 0, 128, 128); g.fillStyle = '#fff'; g.font = '72px system-ui'; g.textAlign = 'center'; g.textBaseline = 'middle'; g.fillText('✦', 64, 68); return c; };
const topThumb = (o) => (o.kind === 'fx' ? fxThumb() : o.kind === 'text' ? textThumb(o) : matter(o, S.assets).thumb), topName = (o) => (o.kind === 'fx' ? nameOf(o.look) || 'Effect' : o.kind === 'text' ? o.text.say || 'Text' : niceName(matter(o, S.assets).name));
const thumbs = new Map();
function textThumb(o) {
  const s = stillPicture(o, S.assets);
  if (!thumbs.has(s.key)) { if (thumbs.size > 8) thumbs.clear(); const c = el('canvas', { width: 128, height: 128 }), g = c.getContext('2d'), k = Math.min(120 / s.canvas.width, 120 / s.canvas.height); g.fillStyle = '#26364f'; g.fillRect(0, 0, 128, 128); g.drawImage(s.canvas, 64 - s.canvas.width * k / 2, 64 - s.canvas.height * k / 2, s.canvas.width * k, s.canvas.height * k); thumbs.set(s.key, c); }
  return thumbs.get(s.key);
}
/* What can be moved on the picture: a layer, or a main clip, with its size at 100% inside a picture W x H. set() writes the place down. */
const layerBody = (o) => ({ kind: 'layer', o, at: () => o, box: (W, H) => sizeOf(o, S.assets, W, H), set: (v) => Object.assign(o, v) });
function clipBody(i) {
  const c = S.project.clips[i], a = c.fractal ? null : S.assets[c.asset];
  return { kind: 'clip', o: c, i, at: () => placeOf(c), box: (W, H) => { if (!a) return [W, H]; const k = Math[S.project.fit === 'fill' ? 'max' : 'min'](W / a.w, H / a.h); return [a.w * k, a.h * k]; }, set: (v) => setPlace(c, { ...placeOf(c), ...v }) };
}
/* The clip seen now: the chosen one if it is, or the one there is most of. */
function clipSeen() { const { layers, x } = layersAt(S.project, player.time); return layers.length ? (layers.find((l) => l.clip === line.selected) || layers[layers.length > 1 && x > 0.5 ? 1 : 0]).clip : -1; }
function body() {
  const o = line && line.item;
  if (o && o.kind === 'fx') return null; // it covers all of the picture
  if (o) return player.time >= o.start && player.time < o.end ? layerBody(o) : null;
  return line && chosen() === 'clip' && clipSeen() === line.selected ? clipBody(line.selected) : null;
}
/* The frame on the picture round what is chosen. */
function frame() {
  const f = $('frame'), v = $('view'), q = !player.playing && !line?.slide && !player.busy && body();
  f.hidden = !q;
  if (!q) return;
  const W = v.clientWidth, H = v.clientHeight, [w, h] = q.box(W, H), o = q.at();
  Object.assign(f.style, { width: w * o.scale + 'px', height: h * o.scale + 'px', left: v.offsetLeft + (0.5 + o.x) * W - w * o.scale / 2 + 'px', top: v.offsetTop + (0.5 + o.y) * H - h * o.scale / 2 + 'px', transform: `rotate(${o.turn}deg)` });
  f.classList.toggle('mid', o.x === 0 || o.y === 0); f.classList.toggle('whole', q.kind === 'clip');
  // the grip stays within reach when the picture is larger than the screen
  const box = $('screen').getBoundingClientRect(), g = $('grip'); g.style.transform = '';
  const at = g.getBoundingClientRect(), dx = Math.min(0, box.right - 4 - at.right) + Math.max(0, box.left + 4 - at.left), dy = Math.min(0, box.bottom - 4 - at.bottom) + Math.max(0, box.top + 4 - at.top), t = -o.turn * Math.PI / 180;
  if (dx || dy) g.style.transform = `translate(${dx * Math.cos(t) - dy * Math.sin(t)}px,${dx * Math.sin(t) + dy * Math.cos(t)}px)`;
}
const near0 = (v, d) => (Math.abs(v) < d ? 0 : v);
const turned = (a) => { const q = ((a + 180) % 360 + 360) % 360 - 180, r = Math.round(q / 90) * 90; return Math.abs(q - r) < 4 ? r : q; };
const sized = (s) => Math.max(0.05, Math.min(8, s));
/* What is chosen and seen (it has the frame) is moved by one finger, and moved, sized and turned by two; the round grip sizes and turns with
   one. With nothing chosen two fingers zoom the canvas and one moves about in it. A tap chooses the clip seen, or lets go of what is chosen. */
const hands = new Map();
let hold = null, gaze = null, meant = null, poke = null, lastTap = null, tapWait = 0;
const layerHere = () => line.item && line.item.kind !== 'fx' && player.time >= line.item.start && player.time < line.item.end;
function stare() { const [a, b] = [...hands.values()]; gaze = a ? { was: lookNow(), a: { ...a }, b: b && { ...b } } : null; }
function tapped(t) {
  const twice = lastTap && t.at - lastTap.at < 350 && Math.hypot(t.x - lastTap.x, t.y - lastTap.y) < 40; lastTap = twice ? null : t; clearTimeout(tapWait);
  if (twice && look.k !== 1) { lookWhole(); return; }
  if (player.playing || t.layer) return;
  const go = () => {
    if (S.busy || player.playing) return;
    if (['layer', 'clip'].includes(chosen())) { slipEnd(); pick('all'); } else { const v = $('view').getBoundingClientRect(), i = clipSeen(); if (i < 0 || t.x < v.left || t.x > v.right || t.y < v.top || t.y > v.bottom) return; pick('clip', i); }
    ui(); line.draw(); frame();
  };
  if (look.k !== 1) tapWait = setTimeout(go, 360); else go(); // it may become a double tap
}
function under(x, y) {
  const v = $('view').getBoundingClientRect(), p = S.project;
  return [...p.over].filter((o) => o.kind !== 'fx' && player.time >= o.start && player.time < o.end).sort((a, b) => (b.clear - a.clear) || b.lane - a.lane).find((o) => {
    const [w, h] = sizeOf(o, S.assets, v.width, v.height), dx = x - v.left - (0.5 + o.x) * v.width, dy = y - v.top - (0.5 + o.y) * v.height, a = -o.turn * Math.PI / 180;
    return Math.abs(dx * Math.cos(a) - dy * Math.sin(a)) < Math.max(22, w * o.scale / 2) && Math.abs(dx * Math.sin(a) + dy * Math.cos(a)) < Math.max(22, h * o.scale / 2);
  }) || null;
}
function grasp() {
  const q = body(), [a, b] = [...hands.values()], o = q && q.at();
  hold = q && a ? { q, a: { ...a }, b: b && { ...b }, x: o.x, y: o.y, scale: o.scale, turn: o.turn } : null;
}
$('screen').addEventListener('mousedown', (e) => { if (e.button === 1) e.preventDefault(); });

// ---------- marking on the picture: the area an effect works on, and where it blows (js/area.js, js/effects-blow.js) ----------
/* While brush.e is an effect, the picture is painted on: a drag paints or rubs out its area, the round end of the arrow is dragged to say where it blows. */
const brush = { e: null, c: null, erase: false, size: 0.07, drag: null, at: null };
const FAR = [0.12, 1.5]; // "How far" 0..1 in parts of the short side, as in the shader
function brushOn(e) {
  player.pause(); const v = $('view'), old = e.area && area.pictureOf(e.area.png);
  brush.e = e; brush.c = old ? area.copyOf(old) : area.blank(v.width, v.height); brush.drag = null; brush.at = null;
  for (const id of ['mark', 'aim']) if (!$(id)) $('screen').append(el('canvas', { id }));
  if (S.eye) S.eye = false; markDraw(); say(phone ? 'Paint over what is to dissolve' : 'Paint over what is to dissolve. Drag the round end of the arrow to turn the wind', true);
}
function brushOff() { if (!brush.e) return; brush.e = null; brush.c = null; for (const id of ['mark', 'aim']) if ($(id)) $(id).remove(); say(''); }
/* Where the arrow begins and ends, in points of the screen. */
function aimNow(v) {
  const e = brush.e, b = e.area ? e.area.box : [0.3, 0.3, 0.7, 0.7], unit = Math.min(v.width, v.height), a = e.p.dir * 2 * Math.PI, d = (FAR[0] + (FAR[1] - FAR[0]) * e.p.far) * unit;
  const from = [v.left + (b[0] + b[2]) / 2 * v.width, v.top + (b[1] + b[3]) / 2 * v.height]; let k = 1;
  // an end outside the picture is shown at its edge
  for (const [p, q, lo, hi] of [[from[0], Math.cos(a) * d, v.left + 14, v.right - 14], [from[1], -Math.sin(a) * d, v.top + 14, v.bottom - 14]]) { if (p + q * k > hi) k = Math.max(0, (hi - p) / q); if (p + q * k < lo) k = Math.max(0, (lo - p) / q); }
  return { from, to: [from[0] + Math.cos(a) * d * k, from[1] - Math.sin(a) * d * k], unit };
}
function markDraw() {
  if (!brush.e || !$('mark')) return;
  const v = $('view').getBoundingClientRect(), s = $('screen').getBoundingClientRect(), m = $('mark'), aim = $('aim'), k = devicePixelRatio || 1;
  for (const c of [m, aim]) Object.assign(c.style, { left: v.left - s.left + 'px', top: v.top - s.top + 'px', width: v.width + 'px', height: v.height + 'px' });
  if (m.width !== brush.c.width || m.height !== brush.c.height) { m.width = brush.c.width; m.height = brush.c.height; }
  const g = m.getContext('2d'); g.globalCompositeOperation = 'source-over'; g.drawImage(brush.c, 0, 0); g.globalCompositeOperation = 'multiply'; g.fillStyle = '#ff9a2e'; g.fillRect(0, 0, m.width, m.height);
  const w = Math.round(v.width * k), h = Math.round(v.height * k); if (aim.width !== w || aim.height !== h) { aim.width = w; aim.height = h; }
  const x = aim.getContext('2d'), { from, to } = aimNow(v), P = (p) => [(p[0] - v.left) * k, (p[1] - v.top) * k], [a, b] = [P(from), P(to)];
  x.clearRect(0, 0, w, h); x.lineCap = 'round';
  for (const [col, wide] of [['rgba(0,0,0,.6)', 5 * k], ['#fff', 2 * k]]) { x.strokeStyle = col; x.lineWidth = wide; x.beginPath(); x.moveTo(...a); x.lineTo(...b); x.stroke(); x.beginPath(); x.arc(...b, 9 * k, 0, 7); x.stroke(); }
  x.fillStyle = '#ff9a2e'; x.beginPath(); x.arc(...b, 7 * k, 0, 7); x.fill();
  if (brush.at && brush.drag !== 'aim') { const r = brush.size * Math.min(v.width, v.height) * k; x.strokeStyle = 'rgba(0,0,0,.7)'; x.lineWidth = 3 * k; x.beginPath(); x.arc(...P(brush.at), r, 0, 7); x.stroke(); x.strokeStyle = '#fff'; x.lineWidth = 1.2 * k; x.stroke(); }
}
function brushKeep() { const e = brush.e, a = area.keep(brush.c); if (a) e.area = a; else delete e.area; changed(); player.show(); ui(); }
$('screen').addEventListener('pointerdown', (ev) => {
  if (!brush.e || S.busy || (ev.button !== 0 && ev.pointerType === 'mouse') || ev.target.closest('button') || brush.drag) return;
  ev.stopImmediatePropagation(); ev.preventDefault(); $('screen').setPointerCapture(ev.pointerId);
  const v = $('view').getBoundingClientRect(), { to } = aimNow(v), at = [ev.clientX, ev.clientY];
  brush.id = ev.pointerId; brush.at = at; brush.drag = Math.hypot(at[0] - to[0], at[1] - to[1]) < 22 ? 'aim' : 'paint';
  if (brush.drag === 'paint') { const p = [(at[0] - v.left) / v.width, (at[1] - v.top) / v.height]; area.stroke(brush.c, p, p, brush.size, brush.erase || ev.altKey); brush.last = p; }
  markDraw();
});
$('screen').addEventListener('pointermove', (ev) => {
  if (!brush.e) return; ev.stopImmediatePropagation();
  const v = $('view').getBoundingClientRect(), at = [ev.clientX, ev.clientY]; brush.at = at;
  if (brush.drag === 'paint' && ev.pointerId === brush.id) { const p = [(at[0] - v.left) / v.width, (at[1] - v.top) / v.height]; area.stroke(brush.c, brush.last, p, brush.size, brush.erase || ev.altKey); brush.last = p; }
  if (brush.drag === 'aim' && ev.pointerId === brush.id) {
    const e = brush.e, { from, unit } = aimNow(v), dx = at[0] - from[0], dy = from[1] - at[1];
    if ((e.keys && (e.keys.dir || e.keys.far)) || (e.mod && (e.mod.dir || e.mod.far))) say('Direction or How far has markers here: use the sliders');
    else if (Math.hypot(dx, dy) > 4) { e.p.dir = ((Math.atan2(dy, dx) / (2 * Math.PI)) % 1 + 1) % 1; e.p.far = Math.max(0, Math.min(1, (Math.hypot(dx, dy) / unit - FAR[0]) / (FAR[1] - FAR[0]))); player.show(); }
  }
  markDraw();
});
for (const n of ['pointerup', 'pointercancel']) $('screen').addEventListener(n, (ev) => {
  if (!brush.e || ev.pointerId !== brush.id || !brush.drag) return; ev.stopImmediatePropagation();
  const was = brush.drag; brush.drag = null; brush.id = null; if (was === 'paint') brushKeep(); else { changed(); ui(); } markDraw();
});
$('screen').addEventListener('pointerleave', () => { if (brush.e && !brush.drag) { brush.at = null; markDraw(); } });
addEventListener('resize', markDraw);
/* The panel is made anew all the time; when it no longer shows the effect that is being marked, marking ends. */
new MutationObserver(() => queueMicrotask(() => { if (brush.e && !$('panel').querySelector('.areaon')) brushOff(); else markDraw(); })).observe($('panel'), { childList: true });
/* What stands in an effect's settings when it works on an area. */
function areaTools(e) {
  const on = brush.e === e, ramp = () => { const { a, b, off } = where(e); setKeys(e, 'gone', [[a + off, 0], [b + off, 1]]); changed(); done(); say('Dissolved now goes from 0 to 100 % over the whole stretch'); };
  return [
    row(btn(on ? 'Done marking' : 'Mark on the picture', () => { if (on) brushOff(); else brushOn(e); ui(); }, { class: on ? 'areaon' : 'main', 'aria-pressed': on }), btn('From 0 to 100 %', ramp, { title: 'Puts two markers on Dissolved: nothing at the beginning of the stretch, all of it at the end' })),
    ...(on ? [seg('Brush', [['paint', 'Paints'], ['erase', 'Rubs out']], brush.erase ? 'erase' : 'paint', (v) => { brush.erase = v === 'erase'; }),
      slide('Brush size', brush.size, 0.25, (v) => Math.round(v * 100) + '', (v) => { brush.size = Math.max(0.005, v); }),
      row(btn('Clear the area', () => { brush.c = area.blank($('view').width, $('view').height); brushKeep(); markDraw(); }))] : []),
    ...(e.area ? [] : [note('Nothing is painted yet: an oval in the middle stands in.')]),
    note(line.item && parts(line.item.look).includes(e) ? 'This clip lies on a lane: the clips and lanes under it show where it has dissolved (“What lies below”).' : 'Behind what dissolves, the picture is only guessed from its surroundings here. For the real background: put this clip on a lane, and a picture of the empty place under it.')
  ];
}

/* While the camera under the picture is lit (S.eye; opening the Camera tool lights it, Place puts it out), the picture is the chosen fractal's camera: a drag turns it, the wheel or two fingers come closer, on a planet Shift
   and the wheel fly in. As with a slider, a setting that has markers gets one at the playhead; with "Set markers" on, all of them do. */
const eye = { hands: new Map(), from: null };
function eyed() {
  if (!S.eye || S.busy || line.slide || !['clip', 'layer'].includes(chosen())) return null;
  const f = curF(); if (!f) return null; const { a, b } = where(f); return player.time >= a - 1e-6 && player.time < b + 1e-6 ? f : null;
}
const eyeNow = (f) => { const s = secondOf(f), k = f.keys || {}; return Object.fromEntries(['land', 'near', 'tilt', 'angle'].map((id) => [id, k[id] ? keyed(k[id], s) : f[id]])); };
function eyeTo(f, to) {
  const s = secondOf(f), was = eyeNow(f), ids = S.marks ? ['near', 'tilt', 'angle', ...(isPlanet(f) ? ['land'] : [])] : Object.keys(to);
  if (player.playing && (S.marks || ids.some((id) => f.keys && f.keys[id]))) player.pause();
  for (const id of ids) {
    let v = to[id] ?? was[id]; const k = f.keys && f.keys[id]; v = id === 'tilt' ? Math.max(-90, Math.min(90, v)) : id === 'angle' ? v : Math.max(0, Math.min(1, v));
    if (k || S.marks) { const i = onKey(k, s); setKeys(f, id, i < 0 ? [...(k ? k.at : []), [s, v]] : k.at.map((q, n) => (n === i ? [q[0], v] : q))); } else f[id] = id === 'angle' ? ((v + 180) % 360 + 360) % 360 - 180 : v;
  }
  player.show(); line.draw(); if (keyLane) keyLane.draw();
}
const eyeStep = (f, now, d) => ({ near: now.near + d / (isPlanet(f) && now.near + d / 13 > 0.5 ? 13 : 4) }); // d: how many times twice as close
/* Lit or not. With no fractal chosen it chooses the one that is seen. */
$('cam').onclick = () => {
  const f = eyed(); if (f) { S.eye = false; ui(); return; }
  if (!['clip', 'layer'].includes(chosen()) || !curF()) {
    const o = [...S.project.over].filter((x) => x.fractal && player.time >= x.start && player.time < x.end).sort((a, b) => b.lane - a.lane)[0], i = clipSeen();
    if (i >= 0 && S.project.clips[i].fractal) pick('clip', i); else if (o) pick('layer', o.id); else { say('Put the playhead on a fractal first'); return; }
  }
  S.eye = true; ui(); if (!eyed()) say('Put the playhead on the fractal'); else say(phone ? 'Drag to turn the fractal, two fingers for closer' : 'Drag to turn the fractal, the wheel for closer');
};
function eyeGrab(f) { eye.from = { f, now: eyeNow(f), at: [...eye.hands.values()].map((h) => ({ ...h })) }; }
$('screen').addEventListener('pointerdown', (e) => {
  const f = eyed(); if (!f || (e.button !== 0 && e.pointerType === 'mouse') || e.target.id === 'grip' || e.target.closest('button') || eye.hands.size > 1) return;
  e.stopImmediatePropagation(); e.preventDefault(); $('screen').setPointerCapture(e.pointerId); eye.hands.set(e.pointerId, { x: e.clientX, y: e.clientY }); eyeGrab(f);
});
$('screen').addEventListener('pointermove', (e) => {
  if (!eye.hands.has(e.pointerId)) { if (!eye.hands.size) $('screen').style.cursor = eyed() ? 'grab' : ''; return; }
  e.stopImmediatePropagation(); eye.hands.set(e.pointerId, { x: e.clientX, y: e.clientY });
  const { f, now, at } = eye.from, [a, b] = [...eye.hands.values()]; if (eyed() !== f) return;
  if (b && at[1]) { eyeTo(f, eyeStep(f, now, Math.log2(Math.max(30, Math.hypot(a.x - b.x, a.y - b.y)) / Math.max(30, Math.hypot(at[0].x - at[1].x, at[0].y - at[1].y))))); eye.moved = true; return; }
  const dx = a.x - at[0].x, dy = a.y - at[0].y; if (!eye.moved && Math.hypot(dx, dy) < 4) return;
  eye.moved = true; $('screen').style.cursor = 'grabbing'; const k = 0.35 * (isPlanet(f) ? Math.max(0.015, Math.min(1, heightOf({ ...f, ...now }) / 1.4)) : 1); // near the ground a drag moves the ground, not the globe
  eyeTo(f, { angle: now.angle - dx * k, tilt: now.tilt + dy * k });
});
for (const n of ['pointerup', 'pointercancel']) $('screen').addEventListener(n, (e) => {
  if (!eye.hands.delete(e.pointerId)) return; e.stopImmediatePropagation(); $('screen').style.cursor = '';
  if (eye.hands.size) { eyeGrab(eye.from.f); return; } if (eye.moved) ui(); eye.moved = false; eye.from = null;
});
$('screen').addEventListener('pointerdown', (e) => {
  if (S.busy || line.slide || e.target.closest('button') || !S.project.clips.length || hands.size > 1) return;
  if (!hands.size && e.button === 1) { // the view is dragged, whatever lies under the mouse
    hands.set(e.pointerId, { x: e.clientX, y: e.clientY }); poke = null; hold = null; stare(); gaze.moved = true; $('screen').setPointerCapture(e.pointerId); return;
  }
  const grip = e.target.id === 'grip', first = !hands.size;
  hands.set(e.pointerId, { x: e.clientX, y: e.clientY });
  poke = null; let free = false;
  if (first && !grip) {
    meant = { layer: line.layer, clip: chosen() === 'clip' ? line.selected : -1 }; // two fingers mean what was chosen, whatever the first of them landed on
    const o = player.playing ? null : under(e.clientX, e.clientY);
    if (o && o.id !== line.layer) { choose(o.id); ui(); } else if (!o && layerHere()) free = true;
    if (e.button === 0) poke = { at: performance.now(), x: e.clientX, y: e.clientY, layer: !!o };
  } else if (!first && meant && !(hold && (hold.grip || hold.moved)) && !(gaze && gaze.moved)) {
    if (player.playing && body()) player.pause();
    if (line.layer !== meant.layer) { if (meant.clip >= 0) pick('clip', meant.clip); else pick(meant.layer ? 'layer' : 'all', meant.layer); ui(); frame(); }
  }
  $('screen').setPointerCapture(e.pointerId);
  if (player.playing || free || (gaze && gaze.moved)) hold = null; else grasp();
  if (hold) gaze = null; else { const m = gaze && gaze.moved; stare(); gaze.moved = m; }
  if (hold) { hold.grip = grip; hold.loose = !grip && (e.pointerType !== 'touch' || hold.q.kind === 'layer'); }
});
$('screen').addEventListener('pointermove', (e) => {
  if (!hands.has(e.pointerId)) return;
  hands.set(e.pointerId, { x: e.clientX, y: e.clientY });
  if (poke && Math.hypot(e.clientX - poke.x, e.clientY - poke.y) > 10) poke = null;
  if (gaze) {
    const [a, b] = [...hands.values()], { was, a: a0, b: b0 } = gaze;
    if (b && b0) { gaze.moved = true; const wide = (p, q) => Math.max(60, Math.hypot(q.x - p.x, q.y - p.y)); lookAt(was.k * wide(a, b) / wide(a0, b0), was, [(a0.x + b0.x) / 2, (a0.y + b0.y) / 2], [(a.x + b.x) / 2, (a.y + b.y) / 2]); }
    else if (look.k > 1 && (gaze.moved || !poke)) { gaze.moved = true; lookAt(was.k, was, [a0.x, a0.y], [a.x, a.y]); }
    return;
  }
  if (!hold) return;
  const v = $('view').getBoundingClientRect(), [a, b] = [...hands.values()], { q } = hold, to = { x: hold.x, y: hold.y, scale: hold.scale, turn: hold.turn };
  const from = (p, q_) => [Math.max(60, Math.hypot(q_.x - p.x, q_.y - p.y)), Math.atan2(q_.y - p.y, q_.x - p.x) * 180 / Math.PI];
  const near = (n, d) => near0(Math.max(-1.5, Math.min(1.5, n)), d / Math.max(1, look.k)), size = (n) => { const k = sized(n); return q.kind === 'clip' && Math.abs(k - 1) < 0.025 ? 1 : k; };
  // a finger resting on the picture is no wish to move the clip
  if (!b && !hold.grip && !hold.loose && !hold.moved) { if (Math.hypot(a.x - hold.a.x, a.y - hold.a.y) < 12) return; hold.a = { ...a }; }
  if (hold.grip || (b && hold.b)) {
    const mid = { x: v.left + (0.5 + hold.x) * v.width, y: v.top + (0.5 + hold.y) * v.height };
    const [d0, t0] = hold.grip ? from(mid, hold.a) : from(hold.a, hold.b), [d1, t1] = hold.grip ? from(mid, a) : from(a, b);
    to.scale = size(hold.scale * d1 / d0); to.turn = turned(hold.turn + t1 - t0);
    if (!hold.grip) { // what lies between the fingers stays between them
      const k = to.scale / hold.scale, r = (to.turn - hold.turn) * Math.PI / 180, x = (mid.x - (hold.a.x + hold.b.x) / 2) * k, y = (mid.y - (hold.a.y + hold.b.y) / 2) * k;
      to.x = near(((a.x + b.x) / 2 + x * Math.cos(r) - y * Math.sin(r) - v.left) / v.width - 0.5, 0.015); to.y = near(((a.y + b.y) / 2 + x * Math.sin(r) + y * Math.cos(r) - v.top) / v.height - 0.5, 0.012);
    }
  } else { to.x = near(hold.x + (a.x - hold.a.x) / v.width, 0.015); to.y = near(hold.y + (a.y - hold.a.y) / v.height, 0.012); }
  q.set(to); hold.moved = true; player.show(); frame();
});
for (const n of ['pointerup', 'pointercancel']) $('screen').addEventListener(n, (e) => { if (!hands.delete(e.pointerId)) return;
  if (gaze) { const m = gaze.moved; stare(); if (gaze) gaze.moved = m; } else { const m = hold && hold.moved; grasp(); if (hold) hold.moved = m; if (!hands.size) { hold = null; if (m && S.tab === 'Place') ui(); } }
  if (hands.size) poke = null; else if (poke) { const t = poke; poke = null; if (n === 'pointerup' && performance.now() - t.at < 400) tapped(t); }
});
$('whole1').onclick = lookWhole;
standStill();
$('zoom1').onclick = () => line.setZoom(60);
$('screen').addEventListener('wheel', (e) => {
  if (S.busy || line.slide || !S.project.clips.length || e.target.closest('#lost')) return;
  e.preventDefault(); const at = [e.clientX, e.clientY], [dx, dy] = wheelWay(e);
  if (e.ctrlKey || e.metaKey) { lookAt(look.k * wheelZoom(e), lookNow(), at, at); return; }
  const f = !e.altKey && eyed(); // a fractal's camera
  if (f) { const d = -(e.deltaY || e.deltaX) * (e.deltaMode ? 40 : 1) * 0.0025, now = eyeNow(f); eyeTo(f, e.shiftKey && isPlanet(f) ? { land: now.land + d / 6.5 } : eyeStep(f, now, d)); clearTimeout(S.wheel); S.wheel = setTimeout(() => { keepHistory(); touch(); if (S.tab === 'Camera') ui(); }, 300); return; }
  if (!e.altKey) { lookAt(look.k, lookNow(), at, [at[0] - dx, at[1] - dy]); return; }
  const q = !$('frame').hidden && body(); if (!q) return;
  const o = q.at(); if (e.shiftKey) q.set({ turn: turned(o.turn + (e.deltaY || e.deltaX) * 0.05) }); else q.set({ scale: sized(o.scale * Math.exp(-e.deltaY * 0.0015)) }); player.show(); frame(); clearTimeout(S.wheel); S.wheel = setTimeout(() => { keepHistory(); touch(); if (S.tab === 'Place') ui(); }, 300); }, { passive: false });

/* A level and a mute, for the song (c = the project) and for the sound a clip was filmed with. */
const LOUD = (v) => (v > 0.005 ? pct(v) : 'silent');
function level(c, song) {
  const L = song ? 'songLevel' : 'level', off = () => (song ? !!c.songOff : !c.sound), now = () => { player.volumes(); line.draw(); };
  const mute = btn(off() ? 'Muted' : 'Mute', () => { if (song) { if (c.songOff) delete c.songOff; else c.songOff = true; } else if (c.sound) delete c.sound; else c.sound = true; now(); ui(); }, { 'aria-pressed': off(), 'aria-label': song ? 'Mute the song' : 'Mute this clip' });
  // moving the level also turns the sound on: that is what one means by it
  return el('div', { class: 'row level' + (off() ? ' off' : '') }, slide(song ? 'Song level' : 'Level', c[L] ?? 1, LOUDEST, LOUD, (v) => { v = Math.abs(v - 1) < 0.03 ? 1 : v; if (v === 1) delete c[L]; else c[L] = v; if (off()) { if (song) delete c.songOff; else c.sound = true; mute.setAttribute('aria-pressed', false); mute.textContent = 'Mute'; mute.parentNode.classList.remove('off'); } now(); }), mute);
}
function ownSound(c) {
  const a = S.assets[c.asset], all = [...S.project.clips, ...S.project.over].filter((x) => x !== c && x.asset && S.assets[x.asset].sound);
  if (a.lost) return [];
  if (!a.sound) return [note('This clip has no sound of its own.')];
  return [level(c), c.speed ? note('The sound follows the speed, higher and lower like a tape.') : null, all.length ? row(btn(c.sound ? 'All clips like this' : 'Mute all clips', () => { for (const x of all) { delete x.sound; delete x.level; if (c.sound) x.sound = true; if (c.level !== undefined) x.level = c.level; } player.volumes(); say(c.sound ? 'All clips are heard this loud' : 'Only the song is heard'); ui(); })) : null].filter(Boolean);
}
const pickRow = (label, list, value, fn) => { const x = el('select', { class: 'grow', 'aria-label': label, onchange: (e) => { fn(e.target.value); player.show(); } }, ...list.map(([v, t]) => el('option', { value: v }, t))); x.value = value; return row(lab(label), x); };
const LAYER = {
  Text(o) {
    const show = () => player.show(), t = o.text;
    return [el('textarea', { value: t.say, rows: 2, maxLength: 300, 'aria-label': 'The text', oninput: (e) => { t.say = e.target.value; show(); } }),
      pickRow('Letters', Object.entries(FONTS).map(([k, f]) => [k, f[0]]), t.font, (v) => { t.font = v; }),
      row(lab('Colour'), el('input', { type: 'color', value: t.colour, 'aria-label': 'Colour of the letters', oninput: (e) => { t.colour = e.target.value; show(); } }), btn('Outline', () => { t.outline = !t.outline; done(); }, { 'aria-pressed': t.outline }), btn('Box', () => { t.box = t.box ? '' : '#0b0f18'; done(); }, { 'aria-pressed': !!t.box }), t.box ? el('input', { type: 'color', value: t.box, 'aria-label': 'Colour of the box', oninput: (e) => { t.box = e.target.value; show(); } }) : null)];
  },
  Place(o) {
    const q = o ? layerBody(o) : clipBody(line.selected), at = q.at(), now = () => { player.show(); frame(); };
    const fits = (how) => () => { const v = $('view'), [w, h] = q.box(v.clientWidth, v.clientHeight); q.set({ x: 0, y: 0, turn: 0, scale: Math[how](v.clientWidth / w, v.clientHeight / h) }); done(); };
    return [row(btn('Fit', fits('min')), btn('Fill', fits('max')), btn('Centre', () => { q.set({ x: 0, y: 0, turn: 0 }); done(); }),
        !o && S.project.clips.length > 1 ? btn('All like this', () => { for (const c of S.project.clips) setPlace(c, placeOf(q.o)); done(); say('Every clip lies like this one'); }) : null),
      slide('Size', Math.sqrt(at.scale), Math.sqrt(8), (v) => pct(sized(v * v)), (v) => { q.set({ scale: sized(v * v) }); now(); }),
      slide('Turn', at.turn + 180, 360, (v) => Math.round(v - 180) + '°', (v) => { q.set({ turn: turned(v - 180) }); now(); }),
      note(phone ? 'Or use two fingers on the picture: move, size and turn in one go. One finger moves it. Tap the picture to let go of it: then two fingers zoom the canvas.' : 'Or drag it on the picture. The round grip or the wheel sizes it, the wheel with Shift turns it, and the wheel with Ctrl zooms the canvas.')];
  },
  Fades(o) {
    const n = Math.max(1, Math.min(16, (o.end - o.start) / period(S.project.song))), fade = (k, label) => slide(label, Math.min(n, o[k]), n, (v) => (v ? `${+v.toFixed(1)} b` : 'none'), (v) => { o[k] = v; line.draw(); player.show(); });
    return [fade('fadeIn', 'Fade in, beats'), fade('fadeOut', 'Fade out, beats'), slide('Strength', o.look.amount, 1, pct, (v) => { o.look.amount = v; player.show(); }),
      note('It works on the clips and on every lane below its own. Drag it to a lower lane to keep a text or photo above it clean. Its ends are dragged on the timeline.')];
  },
  Blend(o) {
    const fade = (k, label) => slide(label, Math.min(4, o[k]), 4, (v) => (v ? `${+v.toFixed(1)} b` : 'none'), (v) => { o[k] = v; player.show(); });
    return [pickRow('Blend', BLENDS, o.blend, (v) => { o.blend = v; }), slide('Opacity', o.opacity, 1, pct, (v) => { o.opacity = v; player.show(); }), fade('fadeIn', 'Fade in, beats'), fade('fadeOut', 'Fade out, beats'),
      seg('Whole-video look', [[false, 'Covers it too'], [true, 'Leaves it clean']], o.clear, (v) => { o.clear = v; player.show(); })];
  }
};

// ---------- speed ----------
/* The lengths before the speed was touched, so a clip that ended early for lack of footage gets its length back. */
let paced = null, lane = null;
const layout = () => JSON.stringify([S.project.cuts, S.project.clips.map((c) => [c.id, c.gap || 0]), S.project.over.map((o) => [o.id, o.start, o.end])]);
function pace(speed) {
  const p = S.project, x = line.item || line.selected, c = line.item || p.clips[x];
  if (!paced || paced.id !== c.id || paced.now !== layout()) paced = { id: c.id, base: edgeState(p), end: c.end, n: line.item ? c.end - c.start : p.cuts[x] - clipStart(p, x) };
  const o = { base: paced.base, end: paced.end };
  if (speed && !(lane && lane.drag) && speed.points.every((q) => q.v === 1)) speed = null;
  const ok = setSpeed(p, x, speed, o);
  if (o.why) say(o.why);
  paced.now = layout(); line.draw(); return ok;
}
/* Slow motion shows each filmed picture several times, which stutters. Syn++ on this PC makes the pictures in between:
   the part of the clip that is used becomes a new file with K times as many pictures, and the clip runs K times as fast through it,
   so nothing moves in the edit. */
function smoothSlow() {
  const p = S.project, it = line.item, i = line.selected, c = it || p.clips[i], a = S.assets[c.asset], T = period(p.song), [x, y] = it ? [it.start, it.end] : [clipStart(p, i), p.cuts[i]];
  if (S.busy) return;
  if (!c.speed) { say('Slow the clip down first: choose a curve, or drag the line down'); return; }
  if (!a.file || a.lost) { say('Pick the clip again first'); return; }
  if (a.hdr) { say('Not for HDR clips yet: their colours would come out pale'); return; }
  let lo = Infinity, hi = 0; for (let k = 0; k <= 200; k += 1) { const v = speedAt(c, (y - x) / T * k / 200); lo = Math.min(lo, v); hi = Math.max(hi, v); }
  if (lo > 0.95) { say('It is not slower than filmed anywhere'); return; }
  let K = lo >= 0.45 ? 2 : lo >= 0.22 ? 4 : 8; while (K > 2 && hi * K > FASTEST) K /= 2;
  if (hi * K > FASTEST) { say('The fast part of this curve is too fast for it'); return; }
  const used = footage(c, T, 0, y - x), start = Math.max(0, c.in - 0.5), end = Math.min(a.duration, c.in + used + 0.5);
  if (end - start > 30) { say('More than 30 seconds of footage is too much for this: split the clip, so the slow part is a clip of its own'); return; }
  busy(async () => {
    player.pause(); slipEnd();
    const pp = await pcRender.lookFor(60000); if (pp && !PC.known) { PC.known = true; PC.keep(); }
    if (!pp) { say('Syn++ was not found. Start it from the Start menu (or get it under Render), and let the browser look for it.'); return; }
    if (pp.old || !pp.smooth) { say('This needs the new Syn++: get it under Render'); return; }
    abort = new AbortController(); $('cover').hidden = false; $('coverText').textContent = 'Starting'; $('coverSub').textContent = `${K} times as many pictures, made by this PC`; $('bar').value = 0;
    try {
      const got = await slowmo.make({ file: a.file, name: a.name, start, end, factor: K, short: Math.max(1080, S.out.short), signal: abort.signal, onProgress: (t, v) => { $('coverText').textContent = t; $('bar').value = v; } });
      const b = await openClip(got.file); keepFile(b, got.file); if (b.ref) copyFile(b); // nobody could find it again: it is always copied
      c.in = Math.max(0, (c.in - got.from) * K); c.len = b.duration; c.asset = b.id; c.speed = { ...c.speed, points: c.speed.points.map((q) => ({ b: q.b, v: q.v * K })) };
      const quiet = c.sound; delete c.sound;
      changed(); ui(); player.show(); say('Smoother now: ' + K + ' times as many pictures.' + (quiet ? ' The clip\'s own sound is not in the new file.' : ''));
    } catch (err) { if (err.name === 'AbortError') say('Stopped'); else throw err; } finally { abort = null; $('cover').hidden = true; }
  });
}
function speedPanel() {
  const p = S.project, it = line.item, i = line.selected, c = it || p.clips[i], span = () => (it ? [it.start, it.end] : [clipStart(p, i), p.cuts[i]]);
  const before = lane && lane.id === c.id ? lane : { point: -1, tap: null }, was = before.point, says = el('b', { class: 'grow', id: 'speedSays' }), cv = el('canvas', { id: 'speed', 'aria-label': 'Speed curve: tap twice to add a point, drag to move it, tap it twice to remove it' });
  lane = new SpeedView(cv, {
    get: () => { const [start, end] = span(); return { c, start, end, long: paced && paced.id === c.id && paced.now === layout() ? Math.max(paced.n, end - start) : end - start, project: p, feats: S.feats, time: player.time }; },
    begin: () => player.pause(),
    set: (points) => { const ok = pace(points.length ? { points, smooth: c.speed ? c.speed.smooth : true } : null); says.textContent = lane.text(); return ok; },
    show: (t) => { player.time = t; player.show(); says.textContent = lane.text(); clock(); line.draw(); },
    end: () => { changed(); ui(); }
  }, seenLane(`${c.id} speed`));
  lane.id = c.id; lane.tap = before.tap; lane.point = c.speed && c.speed.points[was] ? was : -1; says.textContent = lane.text();
  const [a, z] = span(), T = period(p.song), n = (z - a) / T, b0 = beatAt(p.song, a), on = Math.max(0, Math.ceil(b0 - 1e-3) - b0), bar = (snapTime(p.song, a + n * T / 2, 'bar') - a) / T, mid = bar > n * 0.2 && bar < n * 0.8 ? bar : undefined; // a drop comes on a bar if one is near the middle
  const go = () => { const [x, y] = span(); player.seek(Math.max(0, x - T)); player.stopAt = Math.min(duration(p), y + T); player.play(); };
  requestAnimationFrame(() => lane && lane.draw());
  return [cv, el('div', { class: 'row speedrow' }, says,
    lane.point >= 0 ? btn('Remove', () => lane.remove(), { 'aria-label': 'Remove the point' }) : null,
    c.speed && c.speed.points.length > 1 ? btn(c.speed.smooth ? 'Smooth' : 'Straight', () => { pace({ ...c.speed, smooth: !c.speed.smooth }); changed(); ui(); }, { 'aria-label': 'Smooth or straight lines' }) : null,
    btn('Try', go, { class: 'main' })),
  el('div', { class: 'curves' }, btn('Land on beat', () => {
    player.pause(); const [x, y] = span(), t = player.time, b = snapTime(p.song, t, 'beat');
    if (t <= x || t >= y) { say('Put the playhead on the moment in this clip that should hit the beat'); return; }
    if (Math.abs(b - t) < 0.004) { say('That moment is on a beat already'); return; }
    const s = b < y ? landOn(c, (t - x) / T, (b - x) / T) : null;
    if (!s) { say('That moment cannot reach the beat'); return; }
    lane.point = -1; if (pace(s)) { player.time = b; player.show(); changed(); ui(); say('The moment you were at now hits the beat'); }
  }, { class: 'land' }), pcRender.canHave && !phone && !it?.fractal && c.asset && S.assets[c.asset] && S.assets[c.asset].track ? btn('Smoother', smoothSlow, { class: 'land', title: 'Makes the pictures in between with Syn++ on this PC, so slow motion does not stutter' }) : null, ...CURVES.map(([name], k) => btn(name, () => { player.pause(); lane.point = -1; if (pace(curveOf(k, n, on, mid))) { changed(); ui(); go(); } }))),
  // speed that goes with the music: a curve is made from the beats, bars or hits inside the clip
  seg('With the music, on every', [['half', '½ beat'], ['beat', 'Beat'], ['two', '2 beats'], ['bar', 'Bar'], ['hit', 'Hit']], RIDE.on, (v) => { RIDE.on = v; }),
  slide('How much', RIDE.s, 1, pct, (v) => { RIDE.s = v; }), slide('How long', RIDE.l, 1, pct, (v) => { RIDE.l = v; }),
  el('div', { class: 'curves' }, ...[['ramp', 'Ramp'], ['skip', 'Skip ahead'], ['hold', 'Hold']].map(([kind, name]) => btn(name, () => {
    player.pause(); lane.point = -1; const [x, y] = span(), ev = [];
    if (RIDE.on === 'hit') { for (const h of p.song.hits) { const t = h - p.song.start; if (t >= x - 1e-6 && t < y) ev.push((t - x) / T); } }
    else if (RIDE.on === 'bar') { for (let t = snapTime(p.song, x, 'bar', 1, 1), k = 0; t < y && k < 400; k += 1) { ev.push((t - x) / T); const next = snapTime(p.song, t + 0.02, 'bar', 1, 1); if (!(next > t)) break; t = next; } }
    else { const step = { half: 0.5, beat: 1, two: 2 }[RIDE.on]; let b = on; while (b - step > -1e-6) b -= step; for (; b < n; b += step) ev.push(Math.max(0, b)); }
    const curve = ride(kind, ev, n, RIDE.s, RIDE.l);
    if (!curve) { say(RIDE.on === 'hit' ? 'There are no hits inside this clip' : 'There is no ' + (RIDE.on === 'bar' ? 'bar line' : 'beat') + ' inside this clip'); return; }
    if (pace(curve)) { changed(); ui(); go(); }
  })))];
}
/* What "With the music" in Speed was last set to. */
const RIDE = { on: 'beat', s: 0.6, l: 0.4 };

// ---------- fractals ----------
const curF = () => (line.item || S.project.clips[line.selected]).fractal;
const half = (v) => (v === 0.5 ? '0' : (v > 0.5 ? '+' : '−') + Math.round(Math.abs(v - 0.5) * 200)), degrees = (v) => Math.round(v) + '°', side = (v) => (Math.abs(v) < 0.005 ? '0' : (v > 0 ? '+' : '−') + Math.round(Math.abs(v) * 100));
/* A slider for one setting f[k] from lo to hi. */
const dial = (f, k, name, show = pct, lo = 0, hi = 1) => (k === 'last' ? slide(name, f[k] - lo, hi - lo, (v) => show(v + lo), (v) => { f[k] = v + lo; player.show(); }) : knob(f, k, name, show, lo, hi));
/* Where the thing with this fractal, effect or look lies in the video, and how far its own seconds are from the video's. */
function where(f) {
  const p = S.project, o = line.item, i = line.selected;
  if (!f.shape) { const c = o || p.clips[i], a = o ? o.start : c ? clipStart(p, i) : 0; return { a, b: o ? o.end : c ? p.cuts[i] : duration(p), off: c ? (c.mark || 0) - a : 0 }; }
  return o ? { a: o.start, b: o.end, off: o.in - o.start } : { a: clipStart(p, i), b: p.cuts[i], off: sourceTime(p, i, clipStart(p, i)) - clipStart(p, i) };
}
const FRAME = 0.02, onKey = (k, s) => (k ? k.at.findIndex((q) => Math.abs(q[0] - s) < FRAME) : -1);
let keyLane = null, keyTap = null;
/* The panel may stand a moment longer than what it is about: is this still what is chosen? */
const chosenIs = (f) => { const c = line.item || S.project.clips[line.selected]; if (f.shape) return !!c && c.fractal === f; if (f === S.project.finish) return true; const l = c ? c.look : S.project.look; return l === f || parts(l).includes(f); };
/* A slider for a setting that can also change over time and with the music: the mark beside it opens how. */
function knob(f, id, name, show, lo, hi) {
  const keys = () => f.keys && f.keys[id], here = () => secondOf(f), now = () => (keys() ? keyed(keys(), here()) : baseOf(f, id));
  const steady = (v) => (show === half && Math.abs(v - 0.5) < 0.012 ? 0.5 : v);
  const s = slide(name, now() - lo, hi - lo, (v) => show(v + lo), (v) => {
    v = steady(v + lo); const k = keys();
    if (k) { if (player.playing) player.pause(); const t = here(), i = onKey(k, t); setKeys(f, id, i < 0 ? [...k.at, [t, v]] : k.at.map((q, n) => (n === i ? [q[0], v] : q))); if (keyLane) keyLane.draw(); line.draw(); } else setBase(f, id, v);
    player.show();
  }, () => { if (keys()) ui(); });
  const open = S.dial === id, mark = btn('', () => { S.dial = open ? null : id; ui(); const d = $('panel').querySelector('.over'); if (d) d.parentNode.scrollIntoView({ block: WIDE.matches ? 'nearest' : 'start' }); }, { class: 'mark', 'aria-expanded': open, 'aria-label': `${name}: change over time or with the music`, title: 'Change over time or with the music' });
  const tell = () => { const k = keys(), m = f.mod && f.mod[id]; mark.textContent = (k ? '◆' : '') + (m ? '∿' : '') || '◇'; mark.classList.toggle('set', !!(k || m)); mark.classList.toggle('here', onKey(k, here()) >= 0); };
  const input = s.querySelector('input'), out = s.querySelector('output'); tell();
  if (keys()) live.push(() => { if (!chosenIs(f)) return; const v = now(); if (document.activeElement !== input || player.playing) input.value = v - lo; out.textContent = show(v); tell(); });
  return el('div', { class: 'knob' }, s, mark, open ? el('div', { class: 'over' }, ...overTime(f, id, lo, hi, here, now)) : null);
}
function overTime(f, id, lo, hi, here, now) {
  const k = f.keys && f.keys[id], m = f.mod && f.mod[id], i = onKey(k, here()), { a, b, off } = where(f), cv = el('canvas', { class: 'keylane', 'aria-label': 'Its value over the clip: drag a marker, tap twice for a new one' });
  const step = (d) => { const s = here(), q = k.at.map((x) => x[0]).filter((x) => x - off >= a - 1e-6 && x - off <= b + 1e-6 && (d > 0 ? x > s + FRAME : x < s - FRAME)); if (q.length) { player.pause(); player.seek((d > 0 ? Math.min(...q) : Math.max(...q)) - off); ui(); } };
  keyLane = new KeyView(cv, {
    get: () => { const w = where(f), hear = comp.hearing(S.project), q = f.mod && f.mod[id]; return { ...w, lo, hi, keys: f.keys && f.keys[id] ? f.keys[id].at : [], value: (t) => Math.max(lo, Math.min(hi, valueAt(f, id, t + w.off, t, hear))), sound: q ? (t) => hear(q.src, q.slow, t) : null, project: S.project, time: player.time }; },
    begin: () => player.pause(), set: (q) => { setKeys(f, id, q); line.draw(); }, show: (t) => { player.time = Math.min(t, duration(S.project) - 0.001); player.show(); }, end: (all) => { keyTap = { id, tap: keyLane && keyLane.tap }; if (all) changed(); ui(); } // the lane is made anew: a second tap must know the first
  }, seenLane(`${(line.item || S.project.clips[line.selected] || { id: 'all' }).id} ${id}`)); if (keyTap && keyTap.id === id) keyLane.tap = keyTap.tap;
  const drawn = () => { if (keyLane && chosenIs(f)) keyLane.draw(); }; requestAnimationFrame(drawn); live.push(drawn);
  const from = (list) => list.filter(([v]) => S.song || !SOUNDS.includes(v)).map(([v, n]) => [v, n]);
  const put = (src) => {
    const by = ['strength', 'amount'].includes(id) && !(f.p && id in f.p) ? 0.7 : 0.3;
    if (!m && !k && src !== 'off' && now() + by * (hi - lo) > hi) setBase(f, id, hi - by * (hi - lo)); // at the top there is no room to rise with the music: it starts lower
    setMod(f, id, src === 'off' ? null : { by, slow: false, ...m, src }); player.show(); if (PARTS.includes(src)) hearParts(); done(); };
  return [cv,
    row(btn('‹', () => step(-1), { 'aria-label': 'Marker before', disabled: !k }), btn(i >= 0 ? 'Remove marker' : 'Marker here', () => {
      const t = player.time; if (t < a - 1e-6 || t > b + 1e-6) { say('Put the playhead on what you have chosen first'); return; }
      player.pause(); setKeys(f, id, i >= 0 ? k.at.filter((_, n) => n !== i) : [...(k ? k.at : []), [here(), now()]]); done(); if (!k) say('Move the playhead, then the slider: that makes the next marker');
    }, { class: 'grow' + (i >= 0 ? ' nomark' : ' main') }), btn('›', () => step(1), { 'aria-label': 'Marker after', disabled: !k })),
    k && k.at.length > 1 ? seg('Between', [['smooth', 'Smooth'], ['straight', 'Even'], ['jump', 'Jump']], k.how, (v) => { setKeys(f, id, k.at, v); player.show(); }) : null,
    seg('Follows', from(FOLLOWS()), m ? m.src : 'off', put),
    m ? slide('How far', m.by + 1, 2, (v) => (v > 1 ? '+' : v < 1 ? '−' : '') + Math.abs(Math.round((v - 1) * 100)) + '%', (v) => { m.by = Math.abs(v - 1) < 0.02 ? 0 : v - 1; player.show(); }) : null,
    m ? seg('Reacts', [[false, 'Quick'], [true, 'Slowly']], m.slow, (v) => { m.slow = v; player.show(); }) : null,
    m || k ? loopRow(f) : null].filter(Boolean);
}
/* Heard and seen over and over while it is set: all of a short clip, or two bars from the playhead. */
function loopRow(f) {
  const { a, b } = where(f), on = !!(player.loop && player.loop.tune);
  return row(btn(on ? 'Stop the loop' : 'Play in a loop while you set it', () => { if (on) { player.pause(); player.loop = null; ui(); return; } player.pause(); const from = b - a <= twoBars(a) * 2 + 0.01 || player.time < a || player.time >= b - 0.2 ? a : snapTime(S.project.song, player.time, 'bar', 1, -1); player.loop = { from: Math.max(a, from), to: Math.min(b, Math.max(a, from) + twoBars(from)), tune: true }; player.time = player.loop.from; player.play(); ui(); }, { 'aria-pressed': on, class: on ? '' : 'main' }));
}
const memo = new Map(); // the small pictures of the colours, by shape
function colourFaces(f) {
  const key = JSON.stringify([f.shape, f.p, f.iter, f.scene, f.b]), had = memo.get(key);
  if (had) return had;
  if (player.playing || player.busy) return null;
  const got = comp.minis(COLOURS.map((c) => ({ ...f, colours: c.id, scene: undefined, hue: 0, glow: 0.5, haze: 0.5, light: 0.5, move: 'still', near: Math.max(0.5, f.near), tilt: 0, angle: 0 })), TILE, 0);
  if (got) { if (memo.size > 5) memo.delete(memo.keys().next().value); memo.set(key, got); }
  return got;
}
const face = (name, on, draw, onclick) => { const c = el('canvas', { width: TILE, height: TILE }); draw(c.getContext('2d')); return el('button', { type: 'button', class: 'tile' + (on ? ' sel' : ''), 'aria-pressed': on, title: name, onclick }, c, name); };
/* What changes the shape or how it is made; the clip's own settings stay. */
const reshape = (fn) => { const o = line.item || S.project.clips[line.selected]; o.fractal = newFractal(fn({ ...o.fractal })); comp.shape(kindOf(o.fractal)); line.draw(); done(); };
$('pickScene').onchange = async (e) => {
  const file = e.target.files[0]; e.target.value = ''; if (!file) return;
  let got; try { got = scenesIn(await file.text()); } catch (err) { say(`That file could not be used: ${err instanceof SyntaxError ? 'it is no Fractal Video project' : err.message}`); return; }
  if (!['layer', 'clip'].includes(chosen()) || !curF()) return;
  S.scenes = got; if (got.length === 1) reshape((f) => ({ ...got[0].f, clear: f.clear, kick: f.kick })); else ui(); say(`${got.length} scene${got.length > 1 ? 's' : ''} found in ${file.name}`);
};
const FOLLOWS = () => [['off', 'Off'], ['bar', 'Bar'], ['beat', 'Beat'], ['hit', 'Hit'], ...(S.song ? [['loud', 'Level'], ['bass', 'Bass'], ['mid', 'Mids'], ['high', 'Highs']] : [])];
/* All shapes as pictures, group by group. */
const shapeTiles = (on, pick_) => [...new Set(SHAPES.map((s) => s.group))].flatMap((g) => [el('span', { class: 'grp' }, g), ...SHAPES.filter((s) => s.group === g).map((s) => face(s.name, on === s.id, (c) => { const at = shapeFace(s.id), put = () => c.drawImage(at, 0, 0, TILE, TILE); put(); if (!S.faces) faceReady().then(put); }, () => pick_(s)))]);
/* Sliders for the settings of a shape; at is '' for A and 'b:' for B. */
const formRows = (f, of, at) => { const all = shapeSliders(of), few = S.more ? all : [...all.slice(0, 4), all[all.length - 1]];
  return [few.map((s) => knob(f, at + (s.key === 'iter' ? 'iter' : 'p:' + s.key), s.name, (v) => (s.whole ? String(Math.round(v)) : v.toFixed(s.unit ? 0 : 2)) + s.unit, s.lo, s.hi)), all.length > few.length || S.more ? btn(S.more ? 'Fewer' : `${all.length - few.length} more`, () => { S.more = !S.more; ui(); }) : null]; };
/* The shapes themselves as they are made; what moves in them stands still again. */
const plain = (f, of, at) => { const o = loose(f, new RegExp(`^${at}(p:|iter$)`)); for (const k of ['keys', 'mod']) if (o[k]) f[k] = o[k]; else delete f[k]; of.p = {}; delete of.iter; };
const FRACTALS = {
  Shape() {
    const f = curF(), ready = comboOf(f);
    const second = f.b && ready < 0 ? [row(note(`With ${calledShape(f.b.shape)} in it as well (${HOWS.find(([h]) => h === f.b.how)[1].toLowerCase()}, see Combine). It stays when you choose another shape here.`), btn('Take it out', () => reshape((x) => withB(x, null)), { class: 'main' }))] : [];
    return [...second, el('div', { class: 'tiles' }, el('span', { class: 'grp' }, 'Combined'), ...COMBOS.map(([name, c], i) => face(name, ready === i, (g) => { const at = comboFace(i), put = () => g.drawImage(at, 0, 0, TILE, TILE); put(); at.ready.then(put); }, () => { if (ready !== i) reshape((x) => ({ ...withB(loose(x), null), move: 'orbit', p: {}, iter: undefined, scene: undefined, near: 0.5, tilt: 0, pace: ownPace(c.move || 'orbit'), ...structuredClone(c) })); })),
      ...shapeTiles(ready < 0 ? f.shape : '', (s) => { if (ready >= 0 || f.shape !== s.id) reshape((x) => ({ ...loose(ready >= 0 ? withB(x, null) : x), shape: s.id, colours: x.colours === wornBy(x.shape) ? wornBy(s.id) : x.colours, p: {}, iter: undefined, scene: undefined })); })),
      row(btn('Surprise me', () => { surprise(f); done(); }), btn('As it was', () => { plain(f, f, ''); if (f.b) plain(f, f.b, 'b:'); done(); }), btn('From Fractal Video…', () => $('pickScene').click(), { title: 'A project file saved in Fractal Video' })),
      ...(S.scenes && S.scenes.length > 1 ? [row(lab('Its scenes'), ...S.scenes.map((s) => btn(s.name, () => reshape((x) => ({ ...s.f, clear: x.clear, kick: x.kick })))))] : [])];
  },
  /* A second shape and how the two are put together. */
  Combine() {
    const f = curF(), b = f.b;
    const tiles = el('div', { class: 'tiles' }, noneTile('None', '∅', !b, () => { if (b) reshape((x) => withB(x, null)); }), ...shapeTiles(b ? b.shape : '', (s) => { if (!b || b.shape !== s.id) reshape((x) => withB(x, s.id)); }));
    const wild = btn('Surprise me', () => reshape((x) => { const any = (l) => l[Math.floor(Math.random() * l.length)], far = canFly(x), g = withB(x, any(SHAPES.filter((s) => s.id !== x.shape)).id); Object.assign(g.b, { how: any(HOWS)[0], tile: any(far ? ['field', 'all'] : ['once', 'all']), size: 0.2 + Math.random() * 0.4, turn: 0, x: 0, y: 0, z: 0, amount: 0.3 + Math.random() * 0.5 }); surprise(g.b); return g; }));
    if (!b) return [tiles, note(`Choose a shape to put together with ${calledShape(f.shape)}. Ready-made pairs are under Shape.`), row(wild)];
    const how = HOWS.find(([h]) => h === b.how);
    return [tiles, row(btn('Swap A and B', () => reshape(swapped), { class: 'main' }), wild),
      seg('How', HOWS.map(([h, n]) => [h, n]), b.how, (v) => { b.how = v; if (v === 'beside' && !b.x && !b.y && !b.z) b.x = 0.6; done(); }),
      how[2] ? knob(f, 'b:amount', how[2], pct, 0, 1) : null, knob(f, 'b:size', 'Size of B', half, 0, 1), endless(f) ? null : seg('B stands', TILES, b.tile, (v) => { b.tile = v; done(); }),
      knob(f, 'b:turn', 'B turned', degrees, -180, 180), knob(f, 'b:y', 'B up and down', side, -1, 1), knob(f, 'b:x', 'B sideways', side, -1, 1), knob(f, 'b:z', 'B back and forth', side, -1, 1), knob(f, 'b:fat', 'B thicker', pct, 0, 1), knob(f, 'b:tint', 'B’s own colours', pct, 0, 1)];
  },
  Form() {
    const f = curF(), b = f.b && S.part === 'b', of = b ? f.b : f, [rows, more] = formRows(f, of, b ? 'b:' : '');
    return [f.b ? seg('Settings of', [['a', 'A: ' + calledShape(f.shape)], ['b', 'B: ' + calledShape(f.b.shape)]], b ? 'b' : 'a', (v) => { S.part = v; S.dial = null; ui(); }) : null, dial(f, 'morph', 'Drifts by itself'), ...rows,
      row(btn('Surprise me', () => { if (b) surprise(of); else { const { b: other, ...a } = f; surprise(a); } done(); }), btn('As it was', () => { plain(f, of, b ? 'b:' : ''); done(); }), more)];
  },
  Colours() {
    const f = curF(), pics = colourFaces(f);
    return [el('div', { class: 'tiles' }, ...COLOURS.map((c, i) => face(c.name, !f.scene && f.colours === c.id, (g) => { if (pics) g.putImageData(pics[i], 0, 0); }, () => { if (f.scene) reshape((x) => ({ ...x, colours: c.id, scene: undefined })); else { f.colours = c.id; done(); } }))),
      seg('Behind it', [[false, 'Its own sky'], [true, line.item ? 'See through' : 'Black']], f.clear, (v) => { f.clear = v; player.show(); }),
      dial(f, 'hue', 'Hue', degrees, -180, 180), dial(f, 'light', 'Light', half), dial(f, 'glow', 'Glow', half), dial(f, 'haze', 'Haze', half), dial(f, 'flow', 'Colours flow')];
  },
  Camera() {
    const f = curF();
    const round = Math.max(180, ...(f.keys && f.keys.angle ? f.keys.angle.at.map((q) => Math.ceil(Math.abs(q[1]) / 180) * 180) : [])); // turned further than once round by hand
    const turns = [4, 8, 16, 32, 64], bars = turns.reduce((a, b) => (Math.abs(8 / b - f.pace) < Math.abs(8 / a - f.pace) ? b : a));
    return [seg('Moves', MOVES.filter(([m]) => m !== 'fly' || canFly(f)), f.move, (v) => { const was = f.move; f.move = v; if ((was === 'orbit') !== (v === 'orbit')) f.pace = ownPace(v); else if (v !== 'orbit') f.pace = Math.min(1, f.pace); if (v === 'fly' && isPlanet(f) && f.land < 0.3 && !(f.keys && f.keys.land)) f.land = 0.8; if (v === 'orbit') f.pace = 8 / turns.reduce((a, b) => (Math.abs(8 / b - f.pace) < Math.abs(8 / a - f.pace) ? b : a)); done(); }),
      f.move === 'orbit' ? seg('One turn in, bars', turns.map((n) => [n, String(n)]), f.keys && f.keys.pace ? null : bars, (v) => { setKeys(f, 'pace', []); f.pace = 8 / v; done(); }) : null, f.move === 'still' ? null : dial(f, 'pace', ['fly', 'orbit'].includes(f.move) ? 'Speed' : 'How much', pct, 0, ['fly', 'orbit'].includes(f.move) ? 2 : 1), isPlanet(f) ? dial(f, 'land', 'Fly-in') : null, dial(f, 'near', 'Closeness', half), dial(f, 'tilt', 'From above', degrees, -90, 90), dial(f, 'angle', 'Turned', degrees, -round, round),
      seg('Set markers', [[false, 'Off'], [true, 'On']], !!S.marks, (v) => { S.marks = v; if (v && f.move !== 'still') { f.move = 'still'; say('Moves is now Still, so that only your markers move it'); } done(); }),
      note(!S.eye ? 'The camera under the picture is off: dragging moves the clip.' : S.marks ? 'Put the playhead somewhere and move the camera with the mouse: each time leaves a marker there.' : `On the picture: drag to turn it, ${phone ? 'two fingers' : 'the wheel'} for closer.${isPlanet(f) && !phone ? ' Shift and the wheel: Fly-in.' : ''} A setting with markers gets one at the playhead.`)];
  },
  Beat() {
    const f = curF();
    const feel = FEELS.find(([, x]) => Object.entries(x).every(([k, v]) => Math.abs(f[k] - v) < 1e-6));
    if (f.kick === 'off') return [seg('Follows', FOLLOWS(), f.kick, (v) => { f.kick = v; if (PARTS.includes(v)) hearParts(); done(); }), note('It moves by itself only: see Camera and Form.')];
    return [seg('Follows', FOLLOWS(), f.kick, (v) => { f.kick = v; if (PARTS.includes(v)) hearParts(); done(); }),
      loopRow(f), seg('Feel', FEELS.map(([n]) => [n, n]), feel ? feel[0] : '', (v) => { Object.assign(f, FEELS.find(([n]) => n === v)[1]); done(); }),
      SOUNDS.includes(f.kick) ? null : dial(f, 'last', 'Each kick lasts', (v) => (v < 0.34 ? 'short' : v > 0.66 ? 'long' : 'medium')), dial(f, 'zoom', 'Jumps closer'), dial(f, 'flash', 'Lights up'), dial(f, 'bend', 'Shape gives'), dial(f, 'shift', 'Colours jump')];
  }
};

// ---------- live tiles ----------
const TILE = 96;
let jobs = [];
const thumbOf = (i) => matter(S.project.clips[i], S.assets).thumb;
const thumbNow = () => (line.item && line.item.kind !== 'fx' ? (line.item.kind === 'text' ? textThumb(line.item) : matter(line.item, S.assets).thumb) : thumbOf(clipNow()));
const tileX = () => { const t = performance.now() / 1000 % 2.2; return Math.min(1, Math.max(0, (t - 0.4) / 1.2)); };
const faces = new Map(); // a tile keeps its picture when the panel is built again
function tile(id, o) {
  if (!faces.has(id)) faces.set(id, el('canvas', { width: TILE, height: TILE }));
  const c = faces.get(id);
  const b = el('button', { type: 'button', class: 'tile' + (o.sel ? ' sel' : ''), 'aria-pressed': o.on, onclick: o.pick, title: BIG.matches ? `${defOf(id).name}: click to use it, twice to take it off, or drag it to the timeline` : defOf(id).name, draggable: BIG.matches, ondragstart: (e) => { if (S.busy) { e.preventDefault(); return; } carried = id; e.dataTransfer.effectAllowed = 'copy'; e.dataTransfer.setData('text/plain', defOf(id).name); }, ondragend: () => { carried = null; line.drop = null; line.draw(); } }, c, defOf(id).name, o.no ? el('span', { class: 'no' }, String(o.no)) : null, store.favs.includes(id) ? el('span', { class: 'fav' }, '★') : null);
  jobs.push({ c, job: o.job });
  return b;
}
/* favourites first, then group by group, each with its name in front */
const grouped = (kind, draw) => {
  const ids = list(kind), favs = ids.filter((id) => store.favs.includes(id)), rest = ids.filter((id) => !favs.includes(id)), names = [...new Set(rest.map((id) => defOf(id).group))];
  return [['Favourites', favs], ...names.map((n) => [n, rest.filter((id) => defOf(id).group === n)])].filter(([, l]) => l.length).flatMap(([n, l]) => [el('span', { class: 'grp' }, n), ...l.map(draw)]);
};
/* Two clicks on the picture of something in use take it off. on: whether it was in use; what the first click of the two has just put on stays. */
let clicked = null;
function again(id, on) { const was = clicked, now = performance.now(); clicked = { id, on, now }; if (!was || was.id !== id || now - was.now > 400) return false; clicked = null; return was.on && on; }
const noneTile = (text, sign, on, pick) => el('button', { type: 'button', class: 'tile' + (on ? ' sel' : ''), 'aria-pressed': on, onclick: pick }, el('span', { class: 'none' }, sign), text);
function drawTiles() {
  if (!jobs.length || document.hidden || player.playing || player.busy || player.showing || S.busy) return;
  const box = ($('panel').querySelector('.tiles') || $('panel')).getBoundingClientRect();
  const seen = jobs.filter(({ c }) => { const r = c.getBoundingClientRect(); return r.width && r.right > box.left && r.left < box.right && r.bottom > box.top && r.top < box.bottom; }).sort((a, b) => (a.c.drawn || 0) - (b.c.drawn || 0)).slice(0, 12); // the ones that have waited longest
  const now = performance.now() / 1000 % 600, T = period(S.project.song);
  try {
    comp.tiles(seen.map((x) => x.job()), TILE, now, Math.exp(-(now % T) / 0.13)).forEach((d, i) => { seen[i].c.drawn = performance.now(); seen[i].c.getContext('2d').putImageData(d, 0, 0); });
  } catch (err) { jobs = []; say(err.message, true); }
}
setInterval(drawTiles, phone ? 125 : 80);

// ---------- transitions ----------
const nearestCut = () => { const p = S.project; let b = Math.max(0, p.trans.findIndex((_, i) => !gapOf(p, i + 1))); p.trans.forEach((_, i) => { if (!gapOf(p, i + 1) && Math.abs(p.cuts[i] - player.time) < Math.abs(p.cuts[b] - player.time)) b = i; }); return b; };
/* Put the playhead in the middle of the chosen transition, so it is what one sees. */
function showTrans() { const p = S.project, i = line.trans; line.selected = -1; line.layer = null; player.seek(p.cuts[i] - fadeInto(p, i + 1) / 2); }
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
  ...FRACTALS,
  Clips() {
    const p = S.project;
    if (!p.clips.length) return [note('Your clips are listed here. Tap a clip on the timeline to work on it, and a white handle to choose its transition.')];
    const out = [];
    p.clips.forEach((c, i) => {
      const a = matter(c, S.assets), on = line.selected === i;
      const th = el('canvas', { width: 128, height: 128 }); th.getContext('2d').drawImage(a.thumb, 0, 0);
      const swap = (j) => { const g = [gapOf(p, i), gapOf(p, j)]; [p.clips[i], p.clips[j]] = [p.clips[j], p.clips[i]]; setGap(p, i, g[0]); setGap(p, j, g[1]); changed(true); ui(); };
      out.push(el('div', { class: 'clip' + (on ? ' on' : ''), onclick: (e) => { if (e.target.closest('button') || on) return; pick('clip', i); player.seek(clipStart(p, i)); ui(); } },
        th, el('div', { class: 'name' }, el('b', {}, `${i + 1}  ${niceName(a.name)}`), el('small', {}, `${(p.cuts[i] - clipStart(p, i)).toFixed(2)} s ${a.fractal ? 'fractal' : `${a.photo ? 'photo' : `of ${a.duration.toFixed(1)}`} · ${a.w}×${a.h}`}${c.sound ? ' · ♪' : ''}${a.hdr ? ' HDR' : ''}${a.lost ? ' · pick it again' : ''}`)),
        btn('↑', () => swap(i - 1), { disabled: i === 0, 'aria-label': 'Earlier' }), btn('↓', () => swap(i + 1), { disabled: i === p.clips.length - 1, 'aria-label': 'Later' })));
    });
    return out;
  },
  Keys: () => [el('dl', { class: 'keys' }, ...KEYS.flatMap(([k, t]) => [el('dt', {}, ...k.split(' ').flatMap((x, i) => [i ? ' ' : '', el('kbd', {}, x.replace('_', ' '))])), el('dd', {}, t)])), note('With the mouse: click the right button on anything for its menu. Drag files from a folder into the window to add them. On the picture, drag what is chosen. The part you clicked last has a thin line and gets the keys. Zooming and moving about are as in Spor and Snit.')],
  Grid() {
    const p = S.project;
    return [
      seg('Snap to', [['auto', 'Zoom'], ['beat', 'Beat'], ['bar', 'Bar'], ['hit', 'Hit'], ['off', 'Off']], p.snap, (v) => { p.snap = v; line.draw(); acts(); }),
      seg('Beat split in', [[false, 'Halves'], [true, 'Thirds']], p.triplets, (v) => { p.triplets = v; line.draw(); acts(); }),
      seg('Ripple moves', [['bars', 'Whole bars'], ['free', 'Any step']], S.rippleKind, (v) => { S.rippleKind = v; if (p.ripple !== 'off') p.ripple = v; acts(); }),
      note('Tap a clip to drag its beginning or its end. Hold it for a moment, then drag, to move all of it. Tap beside the clips to choose nothing: then a white handle moves the border between two clips.'),
      note('Snap to Zoom: the lines you see are the ones you snap to, so zoom in to be more precise. Whole bars keep later cuts on the same beat of the bar.')
    ];
  },
  Slip: () => slipPanel(),
  Sound: () => ownSound(line.item || S.project.clips[line.selected]),
  Movement() { const c = S.project.clips[line.selected]; return [seg('Movement', [['', 'Still'], ['in', 'Slowly in'], ['out', 'Slowly out']], c.move || '', (v) => { if (v) c.move = v; else delete c.move; player.show(); }), note('The photo grows or shrinks a little for as long as it is seen.')]; },
  Speed: () => speedPanel(),
  Many: () => [note(`${line.many.length} clips are chosen. Drag one of them sideways to move them all, or upwards to lift them all onto lanes.`), row(btn('Lift onto lanes', liftMany), btn('Delete', doDelete))],
  Gap: () => [note('Nothing here: black in the video.'), row(btn('Close the gap', () => shutGap(line.hole)))],
  Text: () => LAYER.Text(line.item), Place: () => LAYER.Place(line.item), Blend: () => LAYER.Blend(line.item), Fades: () => LAYER.Fades(line.item),
  Add() {
    const top = (t, fn) => btn(t, fn);
    return [
      el('div', { class: 'adds' }, top('Clips or photos, after the last', () => pickVideos('pickClips')), top('Fractal, after the last', () => addFractal()), top('Video or photo on top', () => $('pickTop').click()), top('Text on top', addText), ...(S.project.clips.length ? [top('Fractal on top', () => addFractal(true)), top('Effect on top', addEffect)] : []), top(S.song ? 'Another song' : 'Song', () => $('pickSong').click())),
      note('What goes on top is laid where the playhead is. An effect on top works on everything below it, for as long as it lasts. You can also drag a clip up from the bottom row, and down again.')
    ];
  },
  Song: () => (S.song ? [row(el('b', { class: 'grow' }, S.song.name)), level(S.project, true)] : [row(btn('Add a song', () => $('pickSong').click(), { class: 'main' })), note('From Files on an iPhone: MP3, M4A, WAV, FLAC. The tempo, beats and bars are found for you.')]),
  Tempo() {
    const s = S.project.song;
    const tempo = (bpm) => { if (!(bpm >= 30 && bpm <= 300)) return; keepBeats(S.project, () => { const b = startBar(s); s.bpm = Math.round(bpm * 1000) / 1000; firstBar(s); startAtBar(s, b); }); changed(); ui(); };
    const click = btn('Click', () => { player.click = !player.click; click.setAttribute('aria-pressed', player.click); }, { 'aria-pressed': player.click });
    const nudge = (d) => { const b = startBar(s); s.offset += d; firstBar(s); startAtBar(s, b); changed(true); };
    return [
      row(lab('Tempo'), el('input', { type: 'number', step: 0.1, min: 30, max: 300, value: +s.bpm.toFixed(2), 'aria-label': 'Beats per minute', onchange: (e) => tempo(Number(e.target.value)) }), btn('÷2', () => tempo(s.bpm / 2)), btn('×2', () => tempo(s.bpm * 2)), click),
      note('Play with Click on: if the clicks miss the music, tap the beat or shift it.'),
      row(lab('Tap the beat'), btn('Tap', tap, { class: 'main', id: 'tap' }), el('span', { class: 'note', id: 'tapped' }, 'while the song plays')),
      row(lab('Shift the beat'), btn('◀ 10 ms', () => nudge(-0.01)), btn('10 ms ▶', () => nudge(0.01))),
    ];
  },
  Bars() {
    const s = S.project.song, from0 = startBar(s), here = barHere(), sig = barAt(s, barStart(s, here));
    /* A new signature may move the bars, but the video goes on beginning on one. */
    const meter = (fn) => { fn(); firstBar(s); startAtBar(s, startBar(s)); changed(); ui(); };
    return [
      row(lab('Time signature'), (() => { const x = el('select', { 'aria-label': 'Time signature', onchange: (e) => { const [n, d] = e.target.value.split('/').map(Number); meter(() => { if (S.meterFrom === 'all') s.meters = [{ bar: 0, num: n, den: d }]; else setMeter(s, barHere(), n, d); }); } }, ...METERS.map((m) => el('option', { value: m }, m))); x.value = `${sig.num}/${sig.den}`; return x; })(),
        el('div', { class: 'seg', role: 'group', 'aria-label': 'Where it holds' }, ...[['all', 'Whole song'], ['here', `From bar ${here - from0 + 1}`]].map(([v, t]) => btn(t, () => { S.meterFrom = v; ui(); }, { 'aria-pressed': S.meterFrom === v, id: v === 'here' ? 'fromHere' : '' })))),
      S.meterFrom === 'here' ? note('Put the playhead in the bar where it changes, then choose. It holds until the next change.') : null,
      ...(s.meters.length > 1 ? [row(lab('Changes'), ...s.meters.slice(1).map((m) => btn(`Bar ${m.bar - from0 + 1}: ${m.num}/${m.den}  ✕`, () => meter(() => { s.meters = s.meters.filter((x) => x !== m); }), { 'aria-label': `Remove the change to ${m.num}/${m.den}` })))] : []),
      row(lab('First of the bar'), btn('One beat later', () => { s.barShift += 4 / s.meters[0].den; firstBar(s); startAtBar(s, startBar(s)); changed(true); ui(); }))
    ];
  },
  Start() {
    const s = S.project.song, from0 = startBar(s);
    return [
      row(lab('Start at bar'), ...[['−', -1], [String(from0 + 1), 0], ['+', 1], ['+8', 8]].map(([t, d]) => (d ? btn(t, () => { startAtBar(s, from0 + d); if (s.start > S.song.duration - 2) startAtBar(s, from0); changed(); ui(); }) : el('b', {}, t)))),
      note('The video begins on this bar of the song.')
    ];
  },
  Transitions() {
    const p = S.project;
    if (p.clips.length < 2) return [note('Add two or more clips, and the ways from one to the next are chosen here.')];
    if (line.trans < 0) pick('trans', nearestCut());
    const i = line.trans, tr = p.trans[i], go = (j) => { line.trans = j; showTrans(); ui(); };
    if (gapOf(p, i + 1)) return [el('div', { class: 'head' }, btn('‹', () => go(i - 1), { disabled: i === 0, 'aria-label': 'Previous transition' }), el('b', {}, `Clip ${i + 1} to ${i + 2}`), btn('›', () => go(i + 1), { disabled: i === p.trans.length - 1, 'aria-label': 'Next transition' })), note('There is a gap between these two, so there is no transition.'), row(btn('Close the gap', () => shutGap(i + 1)))];
    const use = (type) => () => { tr.type = type; if (type !== 'cut' && !tr.beats) tr.beats = 1; settle(p); changed(); ui(); playAround(); };
    return [
      el('div', { class: 'head' }, btn('‹', () => go(i - 1), { disabled: i === 0, 'aria-label': 'Previous transition' }), el('b', {}, `Clip ${i + 1} to ${i + 2}`), btn('›', () => go(i + 1), { disabled: i === p.trans.length - 1, 'aria-label': 'Next transition' }),
        tr.type === 'cut' ? null : favourite(tr.type)),
      el('div', { class: 'tiles' }, noneTile('Cut', '|', tr.type === 'cut', use('cut')), ...grouped('transition', (id) => tile(id, { on: tr.type === id, sel: tr.type === id, pick: use(id), job: () => ({ transition: id, a: thumbOf(i), b: thumbOf(i + 1), x: tileX() }) }))),
      el('div', { id: 'lengths' }, ...lengths(i))
    ];
  },
  Filters() {
    const l = target(), out = [];
    if (!l) return [note('Add clips first, and then this is where they are given a look.')];
    const F = filtersOf(l); S.fl = Math.max(0, Math.min(S.fl || 0, F.length - 1));
    if (S.open === null || (S.open === 'filter' && !F.length) || (S.open === 'colour' && !l.colour)) S.open = F.length ? 'filter' : l.colour ? 'colour' : null;
    const drop = (at) => { remember(F[at], l); F.splice(at, 1); setFilters(l, F); S.fl = Math.max(0, Math.min(at, F.length - 1)); S.open = F.length ? 'filter' : null; };
    const t = [
      tile('colour', { on: !!l.colour, sel: S.open === 'colour', pick: () => { if (again('colour', !!l.colour)) { remember(l.colour, l); l.colour = null; S.open = null; } else { l.colour = l.colour || make('colour'); S.open = 'colour'; } done(); }, job: () => ({ a: thumbNow(), effect: l.colour || { ...make('colour'), p: { ...defaults('colour'), sat: 0.8, contrast: 0.65 } } }) }),
      noneTile('No filter', '∅', !F.length, () => { setFilters(l, []); S.open = null; S.more = false; done(); }),
      ...grouped('filter', (id) => {
        const at = F.findIndex((e) => e.id === id);
        return tile(id, { on: at >= 0, sel: S.open === 'filter' && at >= 0 && at === S.fl, no: at >= 0 && F.length > 1 ? at + 1 : null, pick: () => {
          if (again(id, at >= 0)) drop(at);
          else if (at >= 0) { S.fl = at; S.open = 'filter'; }
          else if (S.more || !F.length) { if (F.length >= 6) { say('Six filters at most'); return; } F.push(recall(id)); setFilters(l, F); S.fl = F.length - 1; S.open = 'filter'; S.more = false; } // one more, after the others
          else { const k = S.open === 'filter' ? S.fl : F.length - 1; F[k] = recall(id); setFilters(l, F); S.fl = k; S.open = 'filter'; } // another one in the place of the chosen one
          done();
        }, job: () => ({ a: thumbNow(), effect: at >= 0 ? F[at] : make(id) }) });
      })
    ];
    out.push(el('div', { class: 'tiles' }, ...t));
    if (S.open === 'colour') out.push(...sliders(l.colour, () => { remember(l.colour, l); l.colour = null; S.open = null; done(); }));
    else if (S.open === 'filter') {
      const swap = (d) => () => { [F[S.fl], F[S.fl + d]] = [F[S.fl + d], F[S.fl]]; setFilters(l, F); S.fl += d; done(); };
      const more = [...(F.length > 1 ? [btn('◀', swap(-1), { disabled: S.fl === 0, 'aria-label': 'Earlier in the row' }), btn('▶', swap(1), { disabled: S.fl === F.length - 1, 'aria-label': 'Later in the row' })] : []),
        btn('＋', () => { S.more = !S.more; ui(); say(S.more ? 'Now tap the filter that is to come on top of these' : ''); }, { 'aria-pressed': !!S.more, 'aria-label': 'One more filter', title: 'One more filter, on top of this one: press, then tap it' })];
      out.push(...sliders(F[S.fl], () => { drop(S.fl); done(); }, more));
      if (S.more) out.push(note('Tap a filter above: it is added after the ones in use. Without ＋, a tap puts another filter in the place of the chosen one.'));
    } else out.push(note('Tap a picture to use it. Colour works together with a filter. With ＋ there can be several filters, one after the other.'));
    return out.concat(partOnly());
  },
  FX() {
    const l = target(), out = [];
    if (!l) return [note('Add clips first, and then this is where they are given a look.')];
    S.fx = Math.min(S.fx, l.fx.length - 1);
    if (S.fx < 0 && l.fx.length) S.fx = 0;
    out.push(el('div', { class: 'tiles' }, ...grouped('fx', (id) => {
      const at = l.fx.findIndex((e) => e.id === id);
      return tile(id, { on: at >= 0, sel: at >= 0 && at === S.fx, no: at >= 0 && l.fx.length > 1 ? at + 1 : null, pick: () => { if (again(id, at >= 0)) { remember(l.fx[at], l); l.fx.splice(at, 1); S.fx = Math.min(at, l.fx.length - 1); } else if (at < 0) { l.fx.push(recall(id)); S.fx = l.fx.length - 1; } else S.fx = at; done(); }, job: () => ({ a: thumbNow(), effect: at >= 0 ? l.fx[at] : make(id) }) });
    })));
    const e = l.fx[S.fx];
    if (!e) { out.push(note('Tap one to add it. Several can work at once, in the order you add them. Tap one twice, quickly, to take it off.')); return out.concat(partOnly()); }
    const swap = (d) => () => { [l.fx[S.fx], l.fx[S.fx + d]] = [l.fx[S.fx + d], l.fx[S.fx]]; S.fx += d; done(); };
    const more = l.fx.length > 1 ? [btn('◀', swap(-1), { disabled: S.fx === 0, 'aria-label': 'Earlier in the stack' }), btn('▶', swap(1), { disabled: S.fx === l.fx.length - 1, 'aria-label': 'Later in the stack' })] : [];
    out.push(...sliders(e, () => { remember(e, l); l.fx.splice(S.fx, 1); done(); }, more));
    return out.concat(partOnly());
  },
  /* Colour once more, over clips, lanes, filters and effects: the last thing done to the picture. */
  Finish() {
    const p = S.project, e = p.finish; if (!p.clips.length || !e) return [note('Add clips first, and then this sets the colours of all of them.')];
    return [el('div', { class: 'head' }, el('b', {}, 'Over the whole video, last of all'), btn('Reset', () => { wear(e, make('colour')); done(); })),
      ...Object.entries(defOf('colour').params).map(([k, [label]]) => knob(e, k, label, k === 'vig' ? pct : k === 'hue' ? (v) => degrees((v - 0.5) * 360) : half, 0, 1)), knob(e, 'strength', 'Strength', pct, 0, 1)];
  },
  Looks() {
    const l = target(), out = [];
    if (!l) return [note('Add clips first, and then this is where they are given a look.')];
    const saved = store.looks, use = (x) => () => { wear(l, cleanLook(structuredClone(x))); S.fx = 0; S.open = null; done(); };
    const says = (x) => chain(x).map((e) => defOf(e.id).name).join(' + ') || 'empty';
    // what a look does, seen: the picture under the playhead wearing it, as the filters' tiles show theirs
    const face = (x) => { const k = 'look ' + JSON.stringify(x); if (!faces.has(k)) faces.set(k, el('canvas', { width: TILE, height: TILE })); const c = faces.get(k), whole = cleanLook(structuredClone(x)); jobs.push({ c, job: () => ({ a: thumbNow(), look: whole }) }); /* one saved before a slider was added lacks it */ return c; };
    const name = el('input', { type: 'text', class: 'grow', placeholder: 'Name', maxLength: 40, 'aria-label': 'Name of the look' });
    out.push(knob(l, 'amount', 'Look strength', pct, 0, 1));
    out.push(isEmpty(l) ? note('A look is a set of colour, filter and FX. Make one in the other tabs and save it here, or start from one of these.') : note('Now: ' + says(l)));
    if (!isEmpty(l)) out.push(row(name, btn('Save look', () => { const n = name.value.trim() || `Look ${saved.length + 1}`; const k = saved.findIndex((x) => x[0] === n); const it = [n, still(l, secondOf(l))]; if (k >= 0) saved[k] = it; else saved.push(it); say(store.keep() ? `Saved "${n}"` : 'Saved until you close the page: this browser would not store it'); ui(); }, { class: 'main' }), btn('Clear', () => { wear(l, emptyLook()); done(); })));
    for (const [n, x] of saved) out.push(el('div', { class: 'clip look' }, face(x), el('div', { class: 'name' }, el('b', {}, n), el('small', {}, says(x))), btn('Use', use(x)), btn('✕', (ev) => { const b = ev.currentTarget; if (b.textContent === '✕') { b.textContent = 'Delete?'; setTimeout(() => { b.textContent = '✕'; }, 3000); return; } saved.splice(saved.findIndex((y) => y[0] === n), 1); store.keep(); ui(); }, { 'aria-label': 'Delete ' + n })));
    for (const [n, x] of STARTERS) out.push(el('div', { class: 'clip look' }, face(x), el('div', { class: 'name' }, el('b', {}, n), el('small', {}, says(x))), btn('Use', use(x))));
    out.push(row(btn('Open looks from a file', () => $('pickLook').click()), saved.length ? btn('Save my looks as a file', saveLooks) : null));
    return out;
  },
  Projects() {
    const out = [];
    if (S.disk === false) return [note('This browser does not let the page save here, for example in a private window. Your work is lost when the page is closed.')];
    const name = el('input', { type: 'text', class: 'grow', value: S.doc.name, maxLength: 60, 'aria-label': 'Name of the project', oninput: (e) => { S.doc.name = e.target.value.trim() || 'Video'; touch(); showSaved(); } });
    out.push(row(name, btn('New', () => busy(newDoc))));
    out.push(el('p', { class: 'note', id: 'savedNote' }, savedText()));
    out.push(row(btn('Save as a file', () => busy(exportDoc), { disabled: S.saved === 'new' }), btn('Open a file', () => $('pickProject').click()), btn('Make a copy', () => busy(copyDoc), { disabled: S.saved === 'new' })));
    const box = el('div', { id: 'docs' }); out.push(box); listDocs(box);
    out.push(row(btn('Copy report', () => { const t = playReport(); $('report').hidden = false; t.then((x) => { $('report').textContent = x; }); (window.ClipboardItem ? navigator.clipboard.write([new ClipboardItem({ 'text/plain': t.then((x) => new Blob([x], { type: 'text/plain' })) })]) : t.then((x) => navigator.clipboard.writeText(x))).then(() => say('Report copied'), () => say('Mark the text below and copy it')); }), note('If a clip does not play: play it first, then copy this and send it.')), el('pre', { id: 'report', class: 'note', hidden: true, style: 'white-space:pre-wrap;user-select:text;-webkit-user-select:text' }));
    out.push(seg('Clips', [[false, 'Point to them'], [true, 'Keep copies']], keeps(), (v) => { S.copies = v; if (v) for (const a of Object.values(S.assets)) if (a.ref && a.file) copyFile(a); touch(); }),
      note(!canLink ? 'Copies open at once and take as much room as the clips; they go when the project is deleted. Pointing takes no room, but a phone does not let the app look in your photos: you would pick every clip again each time you come back.' : 'Pointing takes no room, and the clips are found again as long as they are not moved. Copies take as much room as the clips.'),
      ...(phone && !matchMedia('(display-mode: standalone)').matches && !navigator.standalone ? [note('As an app on your phone: Share, then Add to Home Screen. It opens full screen, also without internet. It keeps its own projects, so take one with you as a file.')] : []),
      note('“Save as a file” puts the clips, the song and the edit in one file that opens on a phone or a PC. A phone may clear what is kept here if the page is not opened for a long time, so do that with anything important.'));
    return out;
  },
  Canvas() {
    const p = S.project;
    return [
      seg('Shape', ['9:16', '16:9', '1:1', '4:5'].map((x) => [x, x]), p.canvas, (v) => { p.canvas = v; sizePreview(); player.show(); }),
      seg('Clips that differ', [['fill', 'Fill'], ['fit', 'Fit'], ['blur', 'Blurred edges']], p.fit, (v) => { p.fit = v; player.show(); }),
      seg('Preview', phone ? [[180, 'Lowest'], [360, 'Low'], [540, 'Medium'], [720, 'High']] : [['auto', 'Auto'], [360, 'Low'], [540, 'Medium'], [720, 'High'], [1080, 'Full']], S.auto ? 'auto' : S.preview, (v) => { S.auto = v === 'auto'; if (S.auto) room = 1080; else S.preview = v; sizePreview(); }),
      note('The preview is only for editing and lowers itself if it cannot keep up. The render is always full quality.')
    ];
  },
  Render() {
    const o = S.out, d = duration(S.project), { w, h } = outputSize(S.project.canvas, o.short), pc = PC.on && !!PC.has, kind = pc ? PC.has.formats.find((x) => x.id === PC.format) || PC.has.formats[0] : null;
    askPC();
    const size = el('p', { class: 'note' });
    const upd = () => { const q = outputSize(S.project.canvas, o.short), len = o.range === 'all' ? d : Math.min(10, d); const bits = pc && !kind.rate ? q.w * q.h * o.fps * 3.5 : bitsFor(q.w, q.h, o.fps, o.high); size.textContent = `${q.w} × ${q.h}, ${mmss(len)} long, about ${Math.max(1, Math.round(len * (bits + 256e3) / 8e6)).toLocaleString('en')} MB. ${pc ? 'You can go on editing while the PC makes it.' : 'Keep this page open and the screen on.'}`; };
    upd();
    const out = [
      seg('Made by', [[false, 'The browser'], [true, 'This PC']], pc, (v) => { PC.on = v; PC.keep(); ui(); }, PC.has ? {} : { true: 'Needs Syn++, a small program for Windows' }), ...pcRows(),
      ...(pc ? [seg('Format', PC.has.formats.map((x) => [x.id, x.name]), kind.id, (v) => { PC.format = v; PC.keep(); ui(); })] : []),
      seg('Size', SIZES, o.short, (v) => { o.short = v; upd(); }),
      ...(phone || (pc && !kind.rate) ? [] : [seg('Quality', [[false, 'Normal'], [true, 'High']], o.high, (v) => { o.high = v; upd(); })]),
      seg('Frames a second', [[24, '24'], [30, '30'], [60, '60']], o.fps, (v) => { o.fps = v; upd(); }),
      seg('How much', [['all', 'All of it'], ['test', '10 s speed test']], o.range, (v) => { o.range = v; upd(); }),
      ...(fractalsIn(S.project).length ? [seg('Fractals', [[false, 'Quicker'], [true, 'Finer']], !!o.fine, (v) => { o.fine = v; })] : []),
      size, el('div', { class: 'row go' }, btn('Render the video', () => busy(pc ? () => doPC(kind) : doRender), { class: 'main', disabled: !d || (pc && !!PC.job && !PC.job.over) }))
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
  if (!line.slide && !(player.loop && player.loop.tune && ['Combine', 'Form', 'Colours', 'Camera', 'Beat', 'Filters', 'FX', 'Looks', 'Finish'].includes(S.tab))) player.loop = null;
  live.length = 0; keyLane = null;
  // Tiles keep their place in the row when the panel is made anew.
  const c = chosen();
  // a tool that what is chosen does not have is put away
  if (S.tab && !HEAD.includes(S.tab) && !(S.tab === 'Slip' ? line.slide : tools(c).some((t) => t.tab === S.tab))) S.tab = null;
  const f = FIRST[c], tab = S.tab || (WIDE.matches ? (typeof f === 'function' ? f() : f) : null);
  const oldSets = $('panel').querySelector('.sets'), down = oldSets ? oldSets.scrollTop : 0, old = $('panel').querySelector('.tiles'), at = old ? [old.scrollLeft, old.scrollTop] : [0, 0], same = $('panel').dataset.tab === String(tab);
  jobs = [];
  for (const [id, t] of [['toRender', 'Render'], ['toProjects', 'Projects'], ['toKeys', 'Keys']]) $(id).setAttribute('aria-pressed', S.tab === t);
  $('panel').hidden = !tab;
  const about = ['Filters', 'FX', 'Looks'].includes(tab) ? `${tab}: ${NAMES[c]().toLowerCase()}` : { Slip: 'Slip', Song: 'Song level', Bars: 'Time signature', Start: 'Start of the song', Transitions: 'Transition', Grid: 'Snapping and ripple' }[tab] || tab;
  const body_ = tab ? TABS[tab]().filter(Boolean) : [], many = body_.find((x) => x.classList.contains('tiles')); // the pictures to choose from and, beside or under them, what is set
  $('panel').classList.toggle('split', !!many);
  $('panel').replaceChildren(...(tab ? [el('div', { class: 'title' }, el('h2', {}, about), WIDE.matches ? null : ((b) => { b.innerHTML = svg('down'); return b; })(btn('', shut, { 'aria-label': 'Close the panel' }))), ...(many ? [many, el('div', { class: 'sets' }, ...body_.filter((x) => x !== many))] : body_)] : []));
  $('panel').dataset.tab = String(tab);
  const row_ = $('panel').querySelector('.tiles');
  if (row_ && same) { [row_.scrollLeft, row_.scrollTop] = at; $('panel').querySelector('.sets').scrollTop = down; }
  drawTiles();
  line.draw(); clock(); acts(); shelf(); inFront();
}

// ---------- render ----------
/* The PC's own render (js/native.js). It can be chosen only where the program Syn++ answers. The browser asks the person before a page may
   look on its own computer, so the first time that waits for a button; after that it is looked for each time Render is open. */
const PC = { has: null, on: false, format: 'h264', known: false, job: null, asking: false, looked: 0,
  keep() { try { localStorage.setItem('mv-pc-render', JSON.stringify({ on: this.on, format: this.format, known: this.known })); } catch { /* not allowed to remember */ } } };
try { const k = JSON.parse(localStorage.getItem('mv-pc-render')); if (k) { PC.on = k.on === true; PC.known = k.known === true; if (typeof k.format === 'string') PC.format = k.format; } } catch { /* never used */ }
async function askPC(now) {
  if (PC.asking || S.tab !== 'Render' && !now || !now && performance.now() - PC.looked < 2500) return;
  PC.asking = true;
  try {
    if (!now && !PC.known && (await pcRender.mayAsk()) !== 'granted') return;
    const had = JSON.stringify(PC.has), got = await pcRender.lookFor(now ? 60000 : 1500); // the browser's question may take the person a while
    PC.has = got && !got.old && !got.tooNew && !got.trouble && got.ready && got.formats.length ? got : null; PC.why = got && !PC.has ? got.trouble || (got.app === 'syn-render' ? 'Syn Render is now called Syn++: get it here, it takes the old one away' : got.ready ? 'Syn++ and this page do not fit together: get the new Syn++' : 'Syn++ is getting ready') : '';
    if (got && !PC.known) { PC.known = true; if (now) PC.on = true; PC.keep(); }
    if (now && !got) say('Syn++ was not found. Is it open, and did the browser get leave to look?');
    if (JSON.stringify(PC.has) !== had && S.tab === 'Render' && !S.busy) ui();
  } finally { PC.asking = false; PC.looked = performance.now(); }
}
setInterval(() => { if (S.tab === 'Render' && !document.hidden && !S.busy) askPC(); }, 3000);
function pcRows() {
  if (PC.has) return [...(PC.on && PC.has.slow ? [note('No graphics chip was found on this PC, so it will be slow.')] : []), ...pcJob()];
  if (!pcRender.canHave) return [];
  return [row(btn('Look for Syn++', () => askPC(true)), el('a', { href: pcRender.GET }, btn('Get it for Windows', () => {}, { tabIndex: -1 }))), note(PC.why || (PC.known ? 'Syn++ is not open. Start it from the Start menu.' : 'Syn++ is what this PC does for Syn: it makes the video itself (4K, HEVC, AV1, ProRes, DNxHR) and makes slow motion smoother.'))];
}
function pcJob() {
  const j = PC.job; if (!j) return [];
  if (!j.over) return [el('div', { class: 'row', id: 'pcNow' }, el('progress', { max: 1, value: j.at || 0, class: 'grow' }), el('span', { class: 'lab' }, j.text), btn('Stop', () => { pcRender.drop(j.id); j.quiet = true; }))];
  if (!j.file) return [];
  return [el('div', { id: 'pcDone' }, row(el('b', { class: 'grow' }, 'Saved: ' + j.file.split(/[\\/]/).pop()), btn('Show it', () => pcRender.reveal(j.id).catch((e) => say(e.message, true)), { class: 'main' })), note(`${j.file}. ${j.report}`))];
}
async function doPC(kind) {
  slipEnd(); player.pause(); if (player.showing) await player.showing;
  if (lost().length) { showLost(); say('Pick the missing clips first'); return; }
  await area.ready(S.project);
  const p = structuredClone(S.project), o = S.out, size = outputSize(p.canvas, o.short), end = duration(p); abort = new AbortController();
  $('cover').hidden = false; $('coverText').textContent = 'Starting'; $('coverSub').textContent = ''; $('bar').value = 0; const shutOff = ['tools', 'transport', 'strip', 'toRender', 'toProjects']; for (const id of shutOff) $(id).inert = true;
  try {
    const job = await pcRender.send({ project: p, assets: S.assets, song: S.song, compositor: comp, w: size.w, h: size.h, fps: o.fps, from: 0, to: o.range === 'all' ? end : Math.min(10, end), fine: o.fine, format: kind.id, bitrate: bitsFor(size.w, size.h, o.fps, o.high), name: S.doc.name, signal: abort.signal, onProgress: (t, x) => { $('coverText').textContent = t; $('bar').value = x; } });
    PC.job = { ...job, at: 0, text: '0 %', kind }; followPC(PC.job); say('The PC is making your video. You can go on editing');
  } catch (err) { if (err.name === 'AbortError') say('Render stopped'); else { say('The render failed: ' + err.message, true); console.error(err); } } finally { abort = null; $('cover').hidden = true; for (const id of shutOff) $(id).inert = false; ui(); }
}
async function followPC(j) {
  let misses = 0;
  while (!j.over) {
    await new Promise((r) => setTimeout(r, 500)); let s; try { s = await pcRender.how(j.id); misses = 0; } catch { if ((misses += 1) < 6) continue; s = { finished: true, error: 'Syn++ was closed' }; }
    j.at = s.done / s.frames || 0; j.text = !s.done ? 'Getting the effects ready' : s.done < s.frames ? pct(j.at) : 'Finishing'; if (s.finished || s.error) { j.over = true; j.file = s.file; }
    if (s.file) { const len = j.frames / j.fps; j.report = `${j.w} × ${j.h}, ${j.kind.name} (${s.encoder}), ${mmss(len)} long, made in ${mmss(s.seconds)} (${(len / s.seconds).toFixed(1)}x real time)`; say('Your video is ready'); }
    else if (j.over) say(j.quiet || !s.error ? 'Render stopped' : 'The render failed: ' + s.error, !j.quiet);
    const now = $('pcNow'); if (j.over) { if (S.tab === 'Render' && !S.busy) ui(); } else if (now) { now.firstChild.value = j.at; now.children[1].textContent = j.text; }
    $('toRender').textContent = j.over ? 'Render' : j.text === 'Finishing' ? 'Render 100%' : 'Render ' + j.text;
  }
}
let abort = null;
$('stop').onclick = () => abort && abort.abort();
async function doRender() {
  slipEnd();
  player.pause();
  if (player.showing) await player.showing;
  if (lost().length) { showLost(); say('Pick the missing clips first'); return; }
  if (S.result) { URL.revokeObjectURL(S.result.url); S.result = null; }
  await area.ready(S.project);
  const p = structuredClone(S.project), o = S.out, size = outputSize(p.canvas, o.short), end = duration(p);
  abort = new AbortController();
  player.busy = true; frame();
  $('cover').hidden = false; $('coverText').textContent = 'Starting'; $('coverSub').textContent = ''; $('bar').value = 0; $('tools').inert = true; $('transport').inert = true; for (const id of ['strip', 'toRender', 'toProjects']) $(id).inert = true;
  let lock = null, hid = false;
  const keep = async () => { try { lock = await navigator.wakeLock.request('screen'); } catch { /* not offered here */ } };
  const vis = () => { if (document.hidden) hid = true; else keep(); };
  document.addEventListener('visibilitychange', vis);
  await keep();
  try {
    const { file, stats } = await render({
      project: p, assets: S.assets, song: S.song, compositor: comp, w: size.w, h: size.h, fps: o.fps, high: o.high, fine: o.fine, strong, from: 0, to: o.range === 'all' ? end : Math.min(10, end), signal: abort.signal,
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
    $('cover').hidden = true; for (const id of ['tools', 'transport', 'strip', 'toRender', 'toProjects']) $(id).inert = false;
    comp.slots.forEach((s) => { s.key = null; });
    openTab('Render'); player.show();
  }
}

/* How a clip's pictures reach the graphics chip. */
const wayOf = (a) => (!a.gpu ? 'not shown yet' : a.gpu.way === 'canvas' ? `through a canvas${a.gpu.off ? ` (colours ${a.gpu.off.toFixed(0)} off)` : ''}` : `direct${a.gpu.way && a.gpu.way[0] ? ' with HDR turned down' : ''} (${(a.gpu.off || 0).toFixed(0)} off)`);
/* The measures of the screen: they differ between an iPhone's browser and its Home Screen app. */
function screenReport() {
  const t = el('div', { style: 'position:fixed;visibility:hidden;width:0;height:100vh;padding:env(safe-area-inset-top) 0 env(safe-area-inset-bottom);box-sizing:content-box' }); document.body.append(t); const c = getComputedStyle(t), h = [c.height, c.paddingTop, c.paddingBottom].map(parseFloat); t.style.height = '100dvh'; h.push(parseFloat(getComputedStyle(t).height)); t.remove();
  return `Screen: ${screen.width}x${screen.height}, window ${innerWidth}x${innerHeight}, 100vh ${h[0]}, 100dvh ${h[3]}, insets ${h[1]} and ${h[2]}, page ${document.body.offsetHeight}`;
}
/* What there is to tell when a clip does not play, without having to render first. */
async function playReport() {
  const p = S.project, gl = comp.gl, info = gl.getExtension('WEBGL_debug_renderer_info'), used = [...usedBy(p)].map((id) => S.assets[id]).filter(Boolean);
  const read = async (a) => { try { await a.file.slice(-4096).arrayBuffer(); return 'readable'; } catch (e) { return a.file ? 'NOT readable: ' + e.message : 'no file'; } };
  return [`Version ${VERSION}, preview ${S.preview}p${player.fps ? `, ${player.fps} pictures a second${rate.gap > 0.02 ? ' (halved to keep up)' : ''}, ${player.work.toFixed(1)} ms each, ${pct(player.lateShare)} late` : ''}${navigator.standalone ? ', as an app' : ''}${keeps() ? ', keeps copies' : ', points to clips'}`,
    ...(await Promise.all(used.map(async (a) => `Clip: ${a.lost ? 'MISSING, ' : ''}${a.w}x${a.h} ${a.codec}${a.hdr ? ' HDR' : ''} ${a.photo ? 'photo' : `${a.duration.toFixed(1)} s, ${((a.bytes || a.size || 0) / 1e6).toFixed(0)} MB, ${a.lost ? '' : await read(a) + ', '}played: ${player.played.get(a.id) || 'not yet'}, ${wayOf(a)}`}`))),
    player.faults.size ? `Trouble: ${[...new Set(player.faults.values())].join('; ')}` : 'No trouble noted', stalls.n ? `The decoder fell silent ${stalls.n} times` : '', `Now: ${player.playing ? 'playing' : 'not playing'} at ${player.time.toFixed(1)} of ${duration(p).toFixed(1)}, ${p.clips.length} clips, ${p.over.length} layers, ${player.showing ? 'waiting for a picture, ' : ''}${S.busy ? 'busy, ' : ''}sound ${player.ctx ? player.ctx.state : 'not started'}`, info ? `Graphics: ${gl.getParameter(info.UNMASKED_RENDERER_WEBGL)}` : '', screenReport(), navigator.userAgent].filter(Boolean).join('\n');
}
/* The page may stay open for days on a phone: ask for a newer version when it is looked at again. */
const VERSION = document.querySelector('header .tag').textContent;
let looked = -1e9;
async function newer() {
  if (document.hidden || location.protocol === 'file:' || performance.now() - looked < 60000) return;
  looked = performance.now();
  try {
    const t = await (await fetch('./?look=' + Date.now(), { cache: 'no-store' })).text(), v = (t.match(/class="tag">([^<]+)</) || [])[1];
    if (!v || v === VERSION || document.getElementById('newer')) return;
    document.querySelector('header .tag').replaceWith(el('button', { id: 'newer', class: 'tag main', onclick: async () => { if (S.busy) { say('Wait until this is finished'); return; } await save(); location.reload(); } }, `Get ${v}`));
  } catch { /* no internet: the kept version does */ }
}
document.addEventListener('visibilitychange', newer); setTimeout(newer, 4000);

function reportOf(file, s, p, hid) {
  const gl = comp.gl, info = gl.getExtension('WEBGL_debug_renderer_info');
  const used = [...usedBy(p)].map((id) => S.assets[id]);
  return [
    `Rendered ${s.length.toFixed(1)} s in ${s.seconds.toFixed(1)} s (${(s.length / s.seconds).toFixed(2)}x real time)`,
    `${s.w}x${s.h}, ${s.fps} fps, ${(file.size / 1e6).toFixed(1)} MB, ${s.videoCodec} + ${s.audioCodec || 'no sound'}, via ${s.where}${s.rescued ? `, graphics lost ${s.rescued} times` : ''}`,
    `Per frame: decoding ${s.readMs.toFixed(1)} ms, to the graphics chip ${s.sendMs.toFixed(1)} ms, effects ${s.drawMs.toFixed(1)} ms, encoding ${s.encodeMs.toFixed(1)} ms${s.hardware ? ' (hardware)' : ' (software)'}, sound ${s.soundMs.toFixed(1)} ms`,
    `Effects: ${[p.look, ...[...p.clips, ...p.over].map((c) => c.look)].flatMap(chain).map((e) => defOf(e.id).name).join(', ') || 'none'}; transitions: ${[...new Set(p.trans.map((t) => t.type))].join(', ') || 'none'}; layers: ${p.over.map((o) => `${o.kind} ${o.blend}`).join(', ') || 'none'}`,
    `Preview ${S.preview}p${player.fps ? `, ${player.fps} pictures a second${rate.gap > 0.02 ? ' (halved to keep up)' : ''}, ${player.work.toFixed(1)} ms each, ${pct(player.lateShare)} late` : ', not played'}${hid ? ', page was hidden for a while' : ''}`,
    player.faults.size ? `Playing: ${[...new Set(player.faults.values())].join('; ')}` : '',
    ...used.map((a) => `Clip: ${a.w}x${a.h} ${a.codec}${a.hdr ? ' HDR' : ''}, ${wayOf(a)}, ${a.photo ? '' : a.duration.toFixed(1) + ' s, '}${a.sound ? 'sound ' + a.sound.sampleRate : 'no sound'}, ${(a.size / 1e6).toFixed(0)} MB`),
    info ? `Graphics: ${gl.getParameter(info.UNMASKED_RENDERER_WEBGL)}` : '', navigator.userAgent
  ].filter(Boolean).join('\n');
}

for (const [id, t] of [['toRender', 'Render'], ['toProjects', 'Projects'], ['toKeys', 'Keys']]) $(id).onclick = () => { if (S.tab === t && !WIDE.matches) { shut(); return; } pick('all'); openTab(t); };

// ---------- a large screen: the list on the left, the menu on the right mouse button, the height of the timeline ----------
const KEYS = [['Space', 'Play and pause'], ['Alt + wheel', 'Over a clip or a layer on the timeline: its opacity'], ['Ctrl + drag', 'A clip from the list onto the timeline: a copy of it goes there, and the clip stays'], ['S Ctrl+E', 'Split at the playhead, also while it plays'], ['← →', 'To the next beat; with Shift the next bar'], ['↑ ↓', 'To the next cut'], [', .', 'One picture back or on'], ['Home End', 'To the start, to the end'], ['Del', 'Delete what is chosen where you clicked last'], ['Ctrl+X Ctrl+C', 'Cut or copy the chosen clip or layer'], ['Ctrl+V', 'Paste at the playhead: a layer on a free lane, a clip after the one under the playhead'], ['Ctrl+D', 'Duplicate what is chosen'], ['Ctrl+Z Ctrl+Y', 'Undo and redo'], ['+ −', 'Zoom in and out where you clicked last'], ['Z', 'Zoom to what is chosen there, or to everything; again: back'], ['Ctrl+Wheel', 'Zoom round the mouse'], ['Wheel', 'Along the timeline; with Shift always sideways. Over a slider it moves the slider'], ['Middle_button', 'Drag the view'], ['F', 'See the whole video on the timeline'], ['Alt+= Alt+−', 'The timeline taller or lower'], ['0', 'See the whole canvas'], ['Camera_tool', 'With a fractal chosen: drag the picture to turn it, the wheel for closer, Shift and the wheel to fly in to a planet'], ['Alt+Wheel', 'Size the chosen clip on the picture; with Shift turn it'], ['N', 'Snapping on and off'], ['R', 'Ripple on and off; hold Shift while dragging for the other way'], ['Esc', 'Choose nothing']];
let shelfWas = '', dragged = -1;
const reorder = (from, to) => { const p = S.project, d = Math.sign(to - from); for (let i = from; i !== to; i += d) { const g = [gapOf(p, i), gapOf(p, i + d)]; [p.clips[i], p.clips[i + d]] = [p.clips[i + d], p.clips[i]]; setGap(p, i, g[0]); setGap(p, i + d, g[1]); } line.selected = to; changed(true); ui(); keepHistory(); touch(); };
function shelf() {
  if (!BIG.matches) return;
  const p = S.project, mark = JSON.stringify([!!S.song, p.cuts, line.selected, line.layer, p.clips.map((c) => [c.id, c.gap, c.sound, matter(c, S.assets).name, S.assets[c.asset].lost]), p.over.map((o) => [o.id, o.start, o.end, o.lane, o.text && o.text.say, o.kind === 'fx' && nameOf(o.look)])]);
  if (mark === shelfWas) return;
  shelfWas = mark;
  const pic = (t) => { const c = el('canvas', { width: 128, height: 128 }); c.getContext('2d').drawImage(t, 0, 0); return c; }, was = $('shelf').querySelector('.list'), top = was ? was.scrollTop : 0;
  const clips = p.clips.map((c, i) => {
    const a = matter(c, S.assets), go = () => { pick('clip', i); player.seek(clipStart(p, i)); ui(); };
    return el('div', { class: 'clip' + (line.selected === i ? ' on' : ''), draggable: true, tabIndex: 0, title: niceName(a.name), onclick: (e) => { if (!e.target.closest('button')) go(); }, onkeydown: (e) => { if (e.key === 'Enter' && e.target === e.currentTarget) go(); }, oncontextmenu: (e) => { e.preventDefault(); if (S.busy) return; go(); menu(e.clientX, e.clientY); },
      ondragstart: (e) => { if (S.busy) { e.preventDefault(); return; } dragged = i; e.dataTransfer.effectAllowed = 'copyMove'; e.dataTransfer.setData('text/plain', niceName(a.name)); e.currentTarget.classList.add('dragged'); }, ondragend: (e) => { dragged = -1; e.currentTarget.classList.remove('dragged'); },
      ondragover: (e) => { if (dragged >= 0) { e.preventDefault(); e.currentTarget.classList.toggle('over', dragged !== i); } }, ondragleave: (e) => e.currentTarget.classList.remove('over'), ondrop: (e) => { if (dragged < 0) return; e.preventDefault(); e.stopPropagation(); const from = dragged; dragged = -1; e.currentTarget.classList.remove('over'); if (from !== i) reorder(from, i); } },
      pic(a.thumb), el('div', { class: 'name' }, el('b', {}, `${i + 1}  ${niceName(a.name)}`), el('small', {}, `${(p.cuts[i] - clipStart(p, i)).toFixed(2)} s · ${a.fractal ? 'fractal' : a.photo ? 'photo' : `${a.w}×${a.h}`}${c.sound ? ' · ♪' : ''}${a.lost ? ' · pick again' : ''}`)),
      btn('↑', () => reorder(i, i - 1), { disabled: i === 0, class: 'up', 'aria-label': 'Earlier' }), btn('↓', () => reorder(i, i + 1), { disabled: i === p.clips.length - 1, class: 'dn', 'aria-label': 'Later' }));
  });
  const tops = [...p.over].sort((a, b) => a.start - b.start).map((o) => el('div', { class: 'clip' + (o.id === line.layer ? ' on' : ''), onclick: () => line.on.layer(o.id), oncontextmenu: (e) => { e.preventDefault(); if (S.busy) return; line.on.layer(o.id); menu(e.clientX, e.clientY); } }, pic(topThumb(o)), el('div', { class: 'name' }, el('b', {}, topName(o)), el('small', {}, `${(o.end - o.start).toFixed(2)} s · lane ${o.lane + 1}`))));
  $('shelf').replaceChildren(el('div', { class: 'adds' }, btn('Add clips', () => pickVideos('pickClips'), { class: 'main' }), btn(S.song ? 'Change song' : 'Add song', () => $('pickSong').click()), btn('Add a fractal', () => addFractal()), ...(p.clips.length ? [btn('Clip on top', () => $('pickTop').click()), btn('Text on top', addText), btn('Effect on top', addEffect), btn('Fractal on top', () => addFractal(true))]  : [])),
    el('div', { class: 'list' }, ...(clips.length ? [el('h2', {}, `Clips, in order · ${clips.length}`), ...clips] : [note('Your clips are listed here. You can also drag files from a folder into the window.')]), ...(tops.length ? [el('h2', {}, `On top · ${tops.length}`), ...tops] : [])));
  $('shelf').querySelector('.list').scrollTop = top; nowInShelf(true);
}
let nowWas = -1;
function nowInShelf(again) {
  if (!BIG.matches || !line) return;
  const i = S.project.cuts.findIndex((c, k) => player.time < c && player.time >= clipStart(S.project, k)); if (i === nowWas && !again) return;
  nowWas = i; const all = $('shelf').querySelectorAll('[draggable]'); all.forEach((x, k) => x.classList.toggle('now', k === i));
  if (player.playing && all[i]) all[i].scrollIntoView({ block: 'nearest' });
}
/* The tools of what is chosen, where the mouse is. more = extra lines first: [icon, name, what it does] */
function menu(x, y, more = []) {
  const c = chosen(), m = $('menu'), shortcut = { Split: 'S', Delete: 'Del', Duplicate: 'Ctrl+D', Close: 'Del', Cut: 'Ctrl+X', Copy: 'Ctrl+C', Paste: 'Ctrl+V' };
  const line_ = (icon, name, fn) => { const b = el('button', { type: 'button', role: 'menuitem', onclick: () => { shutMenu(); fn(); } }); b.innerHTML = svg(icon); b.append(name, shortcut[name] ? el('small', {}, shortcut[name]) : ''); return b; };
  m.replaceChildren(el('b', {}, NAMES[c]()), ...more.map((q) => line_(...q)), ...tools(c).map((t) => line_(t.icon, t.name, t.fn || (() => openTab(t.tab)))));
  m.hidden = false; m.style.left = Math.max(4, Math.min(x, innerWidth - m.offsetWidth - 4)) + 'px'; m.style.top = Math.max(4, Math.min(y, innerHeight - m.offsetHeight - 4)) + 'px';
  m.querySelector('button').focus({ preventScroll: true });
}
const shutMenu = () => { $('menu').hidden = true; };
addEventListener('pointerdown', (e) => { if (!e.target.closest('#menu')) shutMenu(); }, true); addEventListener('blur', shutMenu); addEventListener('resize', shutMenu);
$('menu').addEventListener('keydown', (e) => { const all = [...$('menu').querySelectorAll('button')], i = all.indexOf(document.activeElement), d = { ArrowDown: 1, ArrowUp: -1 }[e.key]; if (e.key === 'Tab') shutMenu(); if (e.key === 'Escape') { shutMenu(); $('play').focus(); } if (d) all[(i + d + all.length) % all.length].focus(); if (d || e.key === 'Escape') e.preventDefault(); e.stopPropagation(); });
let touched = false; addEventListener('pointerdown', (e) => { touched = e.pointerType === 'touch'; }, true);
$('line').addEventListener('contextmenu', (e) => {
  e.preventDefault(); if (touched || S.busy || !S.project.clips.length) return;
  player.pause(); const r = $('line').getBoundingClientRect(), x = e.clientX - r.left, [what, id] = line.what(x, e.clientY - r.top), t = line.t(x); slipEnd(); pick(what, id); ui();
  const paste = copied ? [['copy', 'Paste', () => { player.seek(Math.max(0, Math.min(duration(S.project), t))); doPaste(); }]] : [];
  menu(e.clientX, e.clientY, ['clip', 'layer'].includes(what) ? [['split', 'Split here', () => { player.seek(t); doSplit(); }], ['bin', 'Cut', () => doCopy(true)], ['copy', 'Copy', () => doCopy(false)], ...paste] : [['play', 'Playhead here', () => player.seek(Math.max(0, Math.min(duration(S.project), t)))], ...paste]);
});
$('screen').addEventListener('contextmenu', (e) => {
  if (touched || e.target.closest('button,input,textarea')) return; e.preventDefault(); if (S.busy || !S.project.clips.length) return;
  player.pause(); const o = under(e.clientX, e.clientY), i = clipSeen(); if (o) pick('layer', o.id); else if (i >= 0) pick('clip', i); else return; ui(); frame(); menu(e.clientX, e.clientY);
});
/* The bar over the timeline sets its height, which is remembered. */
const tall = (h) => { h = Math.round(Math.max(200, Math.min(innerHeight * 0.64, innerHeight - 330, h))); document.documentElement.style.setProperty('--tall', h + 'px'); return h; };
try { const h = +localStorage.getItem('mv-timeline-height'); if (h) document.documentElement.style.setProperty('--tall', Math.max(200, Math.min(2000, h)) + 'px'); } catch { /* not allowed to remember */ }
const keepTall = (h) => { try { localStorage.setItem('mv-timeline-height', tall(h)); } catch { /* not allowed to remember */ } };
$('sizer').onpointerdown = (e) => { $('sizer').setPointerCapture(e.pointerId); const y = e.clientY, h = $('strip').offsetHeight; $('sizer').onpointermove = (m) => tall(h + y - m.clientY); $('sizer').onpointerup = $('sizer').onpointercancel = () => { $('sizer').onpointermove = null; keepTall($('strip').offsetHeight); }; };
/* The edge between the picture and the tools can be moved too. */
const wide = (w) => { w = Math.round(Math.max(360, Math.min(innerWidth - $('shelf').offsetWidth - 330, w))); document.documentElement.style.setProperty('--tools', w + 'px'); return w; };
try { const w = +localStorage.getItem('mv-tools-width'); if (w) document.documentElement.style.setProperty('--tools', Math.max(360, Math.min(2000, w)) + 'px'); } catch { /* not allowed to remember */ }
const keepWide = (w) => { try { localStorage.setItem('mv-tools-width', wide(w)); } catch { /* not allowed to remember */ } };
$('wider').onpointerdown = (e) => { $('wider').setPointerCapture(e.pointerId); const x = e.clientX, w = $('tools').offsetWidth; $('wider').onpointermove = (m) => wide(w + x - m.clientX); $('wider').onpointerup = $('wider').onpointercancel = () => { $('wider').onpointermove = null; keepWide($('tools').offsetWidth); }; };
$('wider').ondblclick = () => { document.documentElement.style.removeProperty('--tools'); try { localStorage.removeItem('mv-tools-width'); } catch { /* nothing kept */ } };
$('wider').onkeydown = (e) => { const d = { ArrowLeft: 24, ArrowRight: -24 }[e.key]; if (!d) return; e.preventDefault(); e.stopPropagation(); keepWide($('tools').offsetWidth + d); };
$('sizer').ondblclick = () => { document.documentElement.style.removeProperty('--tall'); try { localStorage.removeItem('mv-timeline-height'); } catch { /* nothing kept */ } };
$('sizer').onkeydown = (e) => { const d = { ArrowUp: 24, ArrowDown: -24 }[e.key]; if (!d) return; e.preventDefault(); e.stopPropagation(); keepTall($('strip').offsetHeight + d); };
function toCut(d) { const p = S.project, all = [0, ...p.clips.map((_, i) => clipStart(p, i)), ...p.cuts].sort((a, b) => a - b), t = d > 0 ? all.find((x) => x > player.time + 0.01) : all.filter((x) => x < player.time - 0.01).pop(); if (t !== undefined) player.seek(t); }
function seeAll() { const n = duration(S.project); if (n && line.tall) { line.view = 0; line.setZoom((line.w - line.left - 24) / n, line.left); } else if (n) line.setZoom(($('line').clientWidth / 2 - 20) / Math.max(player.time, n - player.time)); }

/* The part of the window that was clicked last has the keys: + - Z and Delete act there and nowhere else. A thin line shows it. */
const PARTS_OF = [['lane', '.keylane,#speed'], ['line', '#strip'], ['screen', '#screen'], ['tools', '#tools'], ['shelf', '#shelf']];
let front = 'line';
const laneNow = () => (S.tab === 'Speed' ? lane : keyLane);
function inFront(to) {
  if (to) front = to; if (front === 'lane' && !document.querySelector('.keylane,#speed')) front = 'tools';
  const n = document.querySelector(PARTS_OF.find(([k]) => k === front)[1]); for (const x of document.querySelectorAll('.front')) if (x !== n) x.classList.remove('front'); if (n) n.classList.add('front');
}
document.addEventListener('pointerdown', (e) => { const at = PARTS_OF.find(([, q]) => e.target.closest && e.target.closest(q)); if (at) inFront(at[0]); }, true);
/* How a lane is seen, for as long as it is about the same setting of the same thing. */
const seenLane = (of) => { if (!S.laneSeen || S.laneSeen.of !== of) S.laneSeen = { of }; return S.laneSeen; };
/* Z: what is chosen fills the view, or everything when nothing is; Z again: as before. */
let lookedAt = null;
function focusOn() {
  const p = S.project; if (!p.clips.length) return;
  if (front === 'lane' && laneNow()) fill(laneNow(), ...laneNow().ends);
  else if (front === 'line') {
    const o = line.item, i = line.selected, h = line.hole, t = line.trans, all = [0, duration(p)];
    fill(line, ...(o ? [o.start, o.end] : i >= 0 ? [clipStart(p, i), p.cuts[i]] : h >= 0 ? [clipStart(p, h) - gapOf(p, h), clipStart(p, h)] : t >= 0 && t < p.trans.length ? [p.cuts[t] - twoBars(p.cuts[t]) / 2, p.cuts[t] + twoBars(p.cuts[t]) / 2] : all));
  } else if (front === 'screen') {
    const key = () => [look.k, look.x, look.y].map((v) => v.toFixed(4)).join(); if (lookedAt && lookedAt.to === key()) { Object.assign(look, lookedAt.was); lookedAt = null; fitView(); return; }
    const was = { k: look.k, x: look.x, y: look.y }, f = $('frame').hidden ? null : $('frame').getBoundingClientRect(), r = $('screen').getBoundingClientRect();
    if (f && f.width > 2) lookAt(look.k * Math.min(r.width / f.width, r.height / f.height) * 0.94, lookNow(), [f.left + f.width / 2, f.top + f.height / 2], [r.left + r.width / 2, r.top + r.height / 2]); else lookWhole();
    lookedAt = { was, to: key() };
  }
}
function keyZoom(d) {
  if (front === 'line') zoomStep(line, d); else if (front === 'lane' && laneNow()) zoomStep(laneNow(), d);
  else if (front === 'screen') { const r = $('screen').getBoundingClientRect(), m = [r.left + r.width / 2, r.top + r.height / 2]; lookAt(look.k * 1.4 ** d, lookNow(), m, m); }
}
function keyDelete() {
  if (front === 'lane' && S.tab === 'Speed') { if (lane && lane.point >= 0) lane.remove(); } else if (front === 'lane') { const b = $('panel').querySelector('.nomark'); if (b) b.click(); }
  else if (front === 'tools') { const b = $('panel').querySelector('.takeoff'); if (b) b.click(); }
  else if (line.selected >= 0 || line.item || line.hole >= 0) doDelete();
}
/* The wheel over a slider moves the slider, not what lies behind it. */
let wheeled = 0;
document.addEventListener('wheel', (e) => {
  const s = e.target; if (e.ctrlKey || e.metaKey || !(s instanceof HTMLInputElement) || s.type !== 'range') return;
  e.preventDefault(); if (s.disabled) return; const [x, y] = wheelWay(e), was = s.value;
  s.valueAsNumber += -(x || y) / 100 * (s.max - s.min) / 50; if (s.value === was) return;
  s.dispatchEvent(new Event('input', { bubbles: true })); clearTimeout(wheeled); wheeled = setTimeout(() => s.dispatchEvent(new Event('change', { bubbles: true })), 300);
}, { passive: false });

// ---------- transport ----------
$('play').onclick = () => { player.stopAt = 0; if (player.playing) player.pause(); else player.play(); };
$('clock').onclick = () => player.seek(0);
$('add').onclick = () => pickVideos('pickClips');
$('undo').onclick = () => travel(-1);
$('redo').onclick = () => travel(1);
function foldSong(want) { const f = $('line').classList.toggle('fold', want); $('fold').textContent = f ? '▴' : '▾'; $('fold').setAttribute('aria-expanded', !f); }
$('fold').onclick = () => foldSong();
$('pickTop').onchange = (e) => { const f = e.target.files[0]; e.target.value = ''; if (f) busy(() => addTop(f)); };
$('home').onclick = () => player.seek(0);
$('zoomIn').onclick = () => zoomStep(line, 1);
$('zoomOut').onclick = () => zoomStep(line, -1);
const orig = (v) => (e) => { if (e.type === 'pointerdown') e.preventDefault(); player.bypass = v; player.show(); };
$('orig').addEventListener('pointerdown', orig(true));
for (const n of ['pointerup', 'pointerleave', 'pointercancel']) $('orig').addEventListener(n, orig(false));
$('orig').addEventListener('contextmenu', (e) => e.preventDefault());
addEventListener('keydown', (e) => {
  if (S.busy || e.target.closest('input:not([type=range]),textarea,select')) return;
  const p = S.project, step = e.shiftKey ? 'bar' : 'beat';
  if ((e.ctrlKey || e.metaKey) && e.key.toLowerCase() === 'z') { e.preventDefault(); travel(e.shiftKey ? 1 : -1); }
  else if (e.ctrlKey || e.metaKey) {
    const k = e.key.toLowerCase();
    if (k === 'y') { e.preventDefault(); travel(1); } else if (k === 's') { e.preventDefault(); save(); } else if (k === 'd') { e.preventDefault(); if (line.item || chosen() === 'clip') doDuplicate(); } else if (k === 'x' || k === 'c') { if (line.item || chosen() === 'clip') { e.preventDefault(); doCopy(k === 'x'); } } else if (k === 'v') { e.preventDefault(); doPaste(); } else if (k === 'e') { e.preventDefault(); if (p.clips.length) doSplit(); }
  } else if (e.key.toLowerCase() === 's' && p.clips.length) doSplit();
  else if (e.key === ' ') { e.preventDefault(); $('play').click(); }
  else if (e.target.closest('input')) return;
  else if (e.key === 'ArrowRight' || e.key === 'ArrowLeft') { e.preventDefault(); const d = e.key === 'ArrowRight' ? 1 : -1; player.seek(snapTime(p.song, player.time + d * 0.002, step, 1, d)); }
  else if (e.key === 'Delete' || e.key === 'Backspace') keyDelete();
  else if (e.key === 'Escape') { slipEnd(); pick('all'); if (WIDE.matches) S.tab = null; ui(); frame(); }
  else if (e.key === 'ArrowUp' || e.key === 'ArrowDown') { e.preventDefault(); toCut(e.key === 'ArrowDown' ? 1 : -1); }
  else if (e.key === ',' || e.key === '.') { player.pause(); player.seek(Math.max(0, Math.min(duration(p), player.time + (e.key === '.' ? 1 : -1) / 30))); }
  else if (e.altKey && ['+', '=', '-'].includes(e.key)) { e.preventDefault(); if (line.tall) keepTall($('strip').offsetHeight + (e.key === '-' ? -32 : 32)); }
  else if (e.key.toLowerCase() === 'z') focusOn();
  else if (e.key === '+' || e.key === '=') keyZoom(1); else if (e.key === '-') keyZoom(-1);
  else if (e.key.toLowerCase() === 'f') seeAll(); else if (e.key.toLowerCase() === 'n') $('snap').click(); else if (e.key.toLowerCase() === 'r') $('ripple').click();
  else if (e.key === '0') lookWhole();
  else if (e.key === '?') openTab('Keys');
  else if (e.key === 'Home') player.seek(0); else if (e.key === 'End') player.seek(duration(p));
});
document.addEventListener('visibilitychange', () => { if (document.hidden) player.pause(); });

S.doc = { id: disk.newKey(), name: 'Video 1' }; S.ready = true; grown(); sizePreview(); ui(); comp.black();
if (!('VideoDecoder' in window) || !('VideoEncoder' in window)) say('This browser is too old for this test. On an iPhone it needs iOS 26 or newer.', true);
addEventListener('pagehide', () => { if (S.saved === 'waiting') save(); });
document.addEventListener('visibilitychange', () => { if (document.hidden && S.saved === 'waiting') save(); });
addEventListener('beforeunload', (e) => { if (['waiting', 'saving', 'failed'].includes(S.saved)) e.preventDefault(); });
await busy(boot);
const help = helper({ S, line, player, chosen, free: () => { slipEnd(); pick('all'); S.tab = null; ui(); }, newDoc: () => busy(newDoc) });
window.__editor = { S, PC, askPC, help, player, comp, line, disk, save, source: (i, t) => sourceTime(S.project, i, t) }; // for the automatic checks
if (location.protocol !== 'file:' && 'serviceWorker' in navigator) navigator.serviceWorker.register('sw.js').catch(() => {}); // opens without internet
