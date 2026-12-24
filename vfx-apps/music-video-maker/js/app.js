import { newProject, arrange, settle, duration, outputSize, beatTime, clipStart, period, snapTime } from './timeline.js';
import { openClip, openSong, songFromBuffer } from './media.js';
import { Analyser, tapTempo } from './beat.js';
import { Compositor } from './compositor.js';
import { Player } from './player.js';
import { TimelineView } from './timeline-view.js';
import { render } from './render.js';
import { exampleClip, exampleSong } from './example.js';

const $ = (id) => document.getElementById(id);
const phone = matchMedia('(pointer: coarse)').matches;
const S = {
  project: newProject(), assets: {}, song: null, feats: null, tab: 'Clips', every: 8,
  preview: phone ? 360 : 540, out: { short: 1080, fps: 30, range: 'all' }, result: null, busy: null, taps: []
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
    select: (i) => { S.tab = 'Clips'; line.selected = i; ui(); }
  });
} catch (err) { say(err.message, true); throw err; }

function clock() { $('clock').textContent = `${mmss(player.time)} / ${mmss(duration(S.project))}`; }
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
  if (resettle) settle(S.project);
  player.time = Math.min(player.time, duration(S.project));
  $('empty').hidden = S.project.clips.length > 0;
  player.show();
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
      p.clips.push({ id: nextClip++, asset: a.id, in: a.duration > 6 ? 0.5 : 0, len: a.duration });
    } catch (err) { bad = `${f.name}: ${err.message}`; }
  }
  arrange(p, S.every); player.time = 0;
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
  s.hits = f.hits;
  if (f.tempo) { s.bpm = f.tempo.bpm; s.offset = f.tempo.offset; s.barShift = f.tempo.barShift; } else { s.bpm = 120; s.offset = 0; s.barShift = 0; }
  startAtBar(0);
  arrange(S.project, S.every); player.time = 0;
  say(f.tempo ? (f.tempo.clear < 2.5 ? 'The beat is unclear here: check it with the click' : `Found ${f.tempo.bpm.toFixed(1)} BPM`) : 'No clear beat found: tap it in');
  changed(); ui();
}

/* Let the video begin on bar n of the song. */
function startAtBar(n) { const s = S.project.song; s.start = 0; let k = s.barShift % 4; while (beatTime(s, k) < -1e-6) k += 4; while (beatTime(s, k - 4) >= 0) k -= 4; s.start = Math.max(0, beatTime(s, k + n * 4)); }
const barNow = () => { const s = S.project.song; let k = s.barShift % 4; while (s.offset + (k - 4) * period(s) >= -1e-6) k -= 4; while (s.offset + k * period(s) < -1e-6) k += 4; return Math.round((s.start - (s.offset + k * period(s))) / period(s) / 4); };

async function busy(fn) { if (S.busy) return; S.busy = true; try { await fn(); } catch (err) { say(err.message || String(err), true); console.error(err); } finally { S.busy = null; } }
$('pickClips').onchange = (e) => { const f = [...e.target.files]; e.target.value = ''; if (f.length) busy(() => addClips(f)); };
$('pickSong').onchange = (e) => { const f = e.target.files[0]; e.target.value = ''; if (f) busy(async () => { player.pause(); say('Opening the song', true); await useSong(await openSong(f)); }); };
$('demo').onclick = () => busy(async () => {
  $('demo').disabled = true;
  try {
    const a = await exampleClip('sunset', 10, (x) => say(`Making example clip 1: ${pct(x)}`, true));
    const b = await exampleClip('night', 10, (x) => say(`Making example clip 2: ${pct(x)}`, true));
    await addClips([a, b, a, b]);
    if (!S.song) await useSong(songFromBuffer('Example song', await exampleSong()));
  } finally { $('demo').disabled = false; }
});
addEventListener('dragover', (e) => e.preventDefault());
addEventListener('drop', (e) => {
  e.preventDefault();
  const f = [...e.dataTransfer.files], snd = f.find((x) => x.type.startsWith('audio/')), vid = f.filter((x) => x.type.startsWith('video/'));
  busy(async () => { if (vid.length) await addClips(vid); if (snd) await useSong(await openSong(snd)); });
});

// ---------- panels ----------
const TABS = {
  Clips() {
    const p = S.project;
    const out = [row(btn('Add clips', () => $('pickClips').click(), { class: p.clips.length ? '' : 'main' }), p.clips.length ? note('Drag the white handles on the timeline to move the cuts.') : null)];
    p.clips.forEach((c, i) => {
      const a = S.assets[c.asset], on = line.selected === i;
      const th = el('canvas', { width: 96, height: 96 }); th.getContext('2d').drawImage(a.thumb, 0, 0);
      const swap = (j) => { [p.clips[i], p.clips[j]] = [p.clips[j], p.clips[i]]; line.selected = j; changed(true); ui(); };
      const box = el('div', { class: 'clip' + (on ? ' on' : ''), onclick: (e) => { if (e.target.closest('button,input') || on) return; line.selected = i; player.seek(clipStart(p, i)); ui(); } },
        th, el('div', { class: 'name' }, el('b', {}, a.name), el('small', {}, `${a.w}×${a.h} · ${mmss(a.duration)} · ${a.codec}${a.hdr ? ' HDR' : ''}`)),
        btn('↑', () => swap(i - 1), { disabled: i === 0, 'aria-label': 'Earlier' }), btn('↓', () => swap(i + 1), { disabled: i === p.clips.length - 1, 'aria-label': 'Later' }),
        btn('✕', () => { player.pause(); p.clips.splice(i, 1); p.cuts.splice(i, 1); line.selected = -1; if (p.clips.length) changed(true); else { p.cuts = []; changed(); } ui(); }, { 'aria-label': 'Remove' }),
        on ? slide('Begins at', c.in, Math.max(0, a.duration - 0.5), (v) => v.toFixed(1) + ' s', (v) => { c.in = v; settle(p); player.pause(); player.time = clipStart(p, i); changed(); }) : null);
      out.push(box);
    });
    return out;
  },
  Song() {
    const s = S.project.song;
    if (!S.song) return [row(btn('Add a song', () => $('pickSong').click(), { class: 'main' })), note('From Files on an iPhone: MP3, M4A, WAV, FLAC. The tempo, beats and bars are found for you.')];
    const tempo = (bpm) => { if (!(bpm >= 30 && bpm <= 300)) return; s.bpm = Math.round(bpm * 1000) / 1000; startAtBar(Math.max(0, barNow())); changed(true); ui(); };
    const click = btn('Click', () => { player.click = !player.click; click.setAttribute('aria-pressed', player.click); }, { 'aria-pressed': player.click });
    const nudge = (d) => { const b = barNow(); s.offset += d; while (s.offset < 0) { s.offset += period(s) * 4; } startAtBar(Math.max(0, b)); changed(true); };
    return [
      row(el('b', { class: 'grow' }, S.song.name), btn('Change', () => $('pickSong').click())),
      row(lab('Tempo'), el('input', { type: 'number', step: 0.1, min: 30, max: 300, value: +s.bpm.toFixed(2), 'aria-label': 'Beats per minute', onchange: (e) => tempo(Number(e.target.value)) }), btn('÷2', () => tempo(s.bpm / 2)), btn('×2', () => tempo(s.bpm * 2)), click),
      note('Play with Click on: if the clicks miss the music, tap the beat or shift it.'),
      row(lab('Tap the beat'), btn('Tap', tap, { class: 'main', id: 'tap' }), el('span', { class: 'note', id: 'tapped' }, 'while the song plays')),
      row(lab('Shift the beat'), btn('◀ 10 ms', () => nudge(-0.01)), btn('10 ms ▶', () => nudge(0.01))),
      row(lab('First of the bar'), btn('One beat later', () => { s.barShift = (s.barShift + 1) % 4; startAtBar(Math.max(0, barNow())); changed(true); ui(); })),
      row(lab('Start at bar'), btn('−', () => { startAtBar(Math.max(0, barNow() - 1)); changed(); ui(); }), el('b', {}, String(barNow() + 1)), btn('+', () => { startAtBar(barNow() + 1); if (s.start > S.song.duration - 2) startAtBar(barNow() - 1); changed(); ui(); }), btn('+8', () => { const b = barNow(); startAtBar(b + 8); if (s.start > S.song.duration - 2) startAtBar(b); changed(); ui(); }))
    ];
  },
  Cuts() {
    const p = S.project;
    return [
      seg('Snap to', [['half', '½ beat'], ['beat', 'Beat'], ['bar', 'Bar'], ['hit', 'Hit'], ['off', 'Off']], p.snap, (v) => { p.snap = v; line.draw(); }),
      seg('Crossfade', [[0, 'Cut'], [0.5, '½'], [1, '1'], [2, '2'], [4, '4 beats']], p.fade, (v) => { p.fade = v; changed(true); }),
      seg('New clip every', [[1, 'Beat'], [4, 'Bar'], [8, '2 bars'], [16, '4 bars'], [32, '8 bars']], S.every, (v) => { S.every = v; arrange(p, v); player.time = 0; changed(); }),
      note('A crossfade is finished exactly when the beat hits. A clip that is too short gets as many whole beats as it can fill.')
    ];
  },
  VHS() {
    const f = S.project.fx, set = (k) => (v) => { f[k] = v; player.show(); };
    const on = btn(f.on ? 'VHS on' : 'VHS off', () => { f.on = !f.on; player.show(); ui(); }, { 'aria-pressed': f.on });
    return [
      row(on, ...[['Fresh', 0.12], ['Rented', 0.5], ['Worn out', 1]].map(([t, a]) => btn(t, () => { f.on = true; f.age = a; player.show(); ui(); }))),
      slide('Age', f.age, 1, pct, set('age')), slide('Strength', f.strength, 1, pct, set('strength')),
      seg('Kick with', [['off', 'Nothing'], ['bar', 'Bar'], ['beat', 'Beat'], ['hit', 'Hit']], f.pulse, set('pulse')),
      slide('Colour bleed', f.bleed, 1, pct, set('bleed')), slide('Noise', f.noise, 1, pct, set('noise')), slide('Wobble', f.wobble, 1, pct, set('wobble')), slide('Damage', f.damage, 1, pct, set('damage'))
    ];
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
  s.bpm = r.bpm; const T = period(s);
  s.barShift = 0; s.offset = ((r.at % (4 * T)) + 4 * T) % (4 * T);
  startAtBar(0); changed(true); ui(); say(`Tapped ${r.bpm.toFixed(1)} BPM`);
}

function ui() {
  $('tabs').replaceChildren(...Object.keys(TABS).map((t) => btn(t, () => { S.tab = t; $('panel').scrollTop = 0; ui(); }, { role: 'tab', 'aria-selected': t === S.tab })));
  $('panel').replaceChildren(...TABS[S.tab]().filter(Boolean));
  line.draw(); clock();
}

// ---------- render ----------
let abort = null;
$('stop').onclick = () => abort && abort.abort();
async function doRender() {
  player.pause();
  if (player.showing) await player.showing;
  if (S.result) { URL.revokeObjectURL(S.result.url); S.result = null; }
  const p = structuredClone(S.project), o = S.out, size = outputSize(p.canvas, o.short), end = duration(p);
  abort = new AbortController();
  player.busy = true;
  $('cover').hidden = false; $('coverText').textContent = 'Starting'; $('coverSub').textContent = ''; $('bar').value = 0; $('tools').inert = true; $('transport').inert = true; $('line').inert = true;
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
    $('cover').hidden = true; for (const id of ['tools', 'transport', 'line']) $(id).inert = false;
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
    `VHS ${p.fx.on ? 'on' : 'off'}, preview ${S.preview}p${hid ? ', page was hidden for a while' : ''}`,
    ...used.map((a) => `Clip: ${a.w}x${a.h} ${a.codec}${a.hdr ? ' HDR' : ''}, ${a.duration.toFixed(1)} s, ${(a.size / 1e6).toFixed(0)} MB`),
    info ? `Graphics: ${gl.getParameter(info.UNMASKED_RENDERER_WEBGL)}` : '', navigator.userAgent
  ].filter(Boolean).join('\n');
}

// ---------- transport ----------
$('play').onclick = () => { if (player.playing) player.pause(); else player.play(); };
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
  if (e.key === ' ') { e.preventDefault(); $('play').click(); }
  else if (e.target.closest('input')) return;
  else if (e.key === 'ArrowRight' || e.key === 'ArrowLeft') { e.preventDefault(); const T = period(p.song) * (e.shiftKey ? 4 : 1); player.seek(snapTime(p.song, player.time + (e.key === 'ArrowRight' ? T : -T), step)); }
  else if (e.key === 'Home') player.seek(0); else if (e.key === 'End') player.seek(duration(p));
});
document.addEventListener('visibilitychange', () => { if (document.hidden) player.pause(); });

sizePreview(); ui(); comp.black();
if (!('VideoDecoder' in window) || !('VideoEncoder' in window)) say('This browser is too old for this test. On an iPhone it needs iOS 26 or newer.', true);
window.__editor = { S, player, comp, line }; // for the automatic checks
