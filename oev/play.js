// Øv, the second page: a song by its groups. Each has a fader, mute and solo, and its waveform when its name is tapped; over them
// the whole mix's waveform and a ruler with the song's parts and bars, where a stretch to repeat is marked (it snaps to the bars; Alt: free). Moving and zooming as in Spor and Snit.
import { sound } from './store.js'; import { h, mmss, secs, say, menu } from './ui.js';
const KIND = { drums: 'Drums', edrums: 'Edrums', guitar: 'Guitar', bass: 'Bass', vocal: 'Vocal', synth: 'Synth' };
const UNITY = 80, gainOf = v => (v / UNITY) ** 2;              // the fader: 80 is as in the finished mix, 100 is +3.9 dB
const un64 = s => { const b = atob(s), u = new Uint8Array(b.length); for (let i = 0; i < b.length; i++) u[i] = b.charCodeAt(i); return u; };
const lastAt = (list, f) => { let i = -1; list.forEach((x, k) => { if (x <= f) i = k; }); return i; };

/** what is playing: the list it came from, and what app.js lends (engine, prefs, songs, faders) */
export const playing = { page: null, list: [], at: 0, from: '#/', gen: 0 };
export function openSong(list, i, from) { playing.list = [...list]; playing.from = from; playing.at = i; if (location.hash === '#/play') drawPlay(); else location.hash = '#/play'; }
const step = d => { for (let i = playing.at + d; i >= 0 && i < playing.list.length; i += d) if (playing.has(playing.list[i])) return i; return -1; };

let lock = null, locking = false;
async function awake() {
  if (locking) return; locking = true; const want = playing.prefs.awake && playing.engine.playing && !document.hidden;
  try { if (want && !lock) { lock = await navigator.wakeLock?.request('screen') ?? null; lock?.addEventListener('release', () => { lock = null; }); } else if (!want && lock) { await lock.release(); lock = null; } } catch { lock = null; } finally { locking = false; }
}
document.addEventListener('visibilitychange', () => { const e = playing.engine; if (!e) return; awake(); if (!document.hidden && e.playing && e.ctx?.state !== 'running') e.ctx.resume().catch(() => {}); });

export async function drawPlay() {
  const { engine, prefs, keepPrefs, clicks, root, keepMixes } = playing, x = playing.song(playing.list[playing.at]); if (!x) { location.hash = playing.from; return; }
  engine.stop(); playing.page?.end(); const mix = playing.mix(x.id), gen = ++playing.gen;
  for (const g of x.groups) mix[g.id] ??= { v: UNITY, m: false, s: false };
  const V = { a: 0, b: x.frames, hold: 0, last: null };       // the view, in samples; when it was moved by hand; the last loop, to be switched on again
  const me = () => x.groups.findIndex(g => g.id === prefs.me), peaks = x.groups.map(g => un64(g.peaks)), colour = g => 'group' + (KIND[g.kind] ?? 'Other');
  const sum = Uint8Array.from(peaks[0] ?? [], (_, i) => Math.min(255, Math.hypot(...peaks.map(p => p[i] ?? 0))));       // the finished mix, near enough to find one's way by

  // ---- the page
  const loopBox = h('div', { class: 'loop', hidden: true }), line = h('div', { class: 'line' }), ruler = h('canvas', { class: 'ruler', 'aria-label': 'The time: tap to go there, drag to mark a loop' }), all = h('canvas', { class: 'wave', 'aria-label': 'The whole mix: tap to go there' }), big = h('div', { class: 'count', hidden: true, 'aria-hidden': 'true' });
  const lanes = x.groups.map(g => {
    const st = mix[g.id], set = v => { st.v = Math.abs(v - UNITY) < 2.5 ? UNITY : v; levels(); };
    const fader = h('input', { type: 'range', min: '0', max: '100', step: '1', value: String(st.v), 'aria-label': g.name + ' level', title: 'Double-click: as mixed', oninput: e => set(+e.target.value), onchange: e => { e.target.value = st.v; keepMixes(); }, ondblclick: e => { set(UNITY); e.target.value = UNITY; keepMixes(); } });
    const m = h('button', { class: 'ms m', 'aria-label': 'Mute ' + g.name, onclick: () => { st.m = !st.m; levels(); keepMixes(); } }, 'M'), s = h('button', { class: 'ms s', 'aria-label': 'Solo ' + g.name, onclick: () => { st.s = !st.s; levels(); keepMixes(); } }, 'S'), wave = h('canvas', { class: 'wave', hidden: true });
    const name = h('button', { class: 'name', 'aria-expanded': 'false', title: 'Show or hide its waveform', onclick: () => { wave.hidden = !wave.hidden; name.setAttribute('aria-expanded', String(!wave.hidden)); waves(); } }, g.name);
    return { g, st, fader, m, s, wave, el: h('div', { class: 'lane', style: `--g:var(--c-${colour(g)})` }, h('div', { class: 'lh' }, name, fader, m, s), wave) };
  });
  const btn = (cls, label, icon, text, act) => h('button', { class: cls, 'aria-label': label, title: label, onclick: act }, h('i', { 'aria-hidden': 'true' }, icon), text != null && h('span', {}, text));
  const bPlay = btn('play', 'Play (Space)', '▶\uFE0E', null, () => toggle()), bStart = btn('t', 'To the start (Home)', '⏮\uFE0E', 'Start', () => toStart());
  const bLoop = btn('t', 'Loop (L): the part you are in, or the last loop', '⟳', 'Loop', () => loopKey()), bMetro = btn('t', 'Metronome (M)', '♩', 'Click', () => { prefs.metro = !prefs.metro; keepPrefs(); clicks(); state(); });
  const bCount = btn('t', 'Count-in (C): none, one bar, two bars', '1', 'Count-in', () => { prefs.count = (prefs.count + 1) % 3; keepPrefs(); clicks(); state(); });
  const bWithout = h('button', { class: 'chip', title: 'The song without your own part (W)', onclick: () => without() }), bAll = h('button', { class: 'chip', title: 'Every fader back, nothing muted: the finished mix', onclick: () => { for (const l of lanes) { Object.assign(l.st, { v: UNITY, m: false, s: false }); l.fader.value = UNITY; } prefs.without = false; keepPrefs(); keepMixes(); levels(); } }, 'As mixed');
  const time = h('b', {}, '0:00'), bar = h('span', { title: 'Bar and beat' }, 'bar 1.1'), zoom = h('div', { class: 'zoom' }, btn('', 'Zoom out (−)', '−', null, () => zoomBy(2)), btn('', 'The whole song (Z)', 'All', null, () => view(0, x.frames)), btn('', 'Zoom in (+)', '+', null, () => zoomBy(0.5)));
  const after = h('div', { class: 'after', role: 'group', 'aria-label': 'What now', hidden: true });
  const prev = step(-1), next = step(1), inSet = playing.from !== '#/', go = i => { if (i < 0) return; const on = engine.playing; playing.at = i; drawPlay().then(() => on && engine.play(0)); };
  const tl = h('div', { class: 'tl' }, h('div', { class: 'rrow' }, h('div', { class: 'lh clock' }, time, bar, zoom), h('div', { class: 'rcol' }, ruler, all)), lanes.map(l => l.el), h('div', { class: 'over' }, loopBox, line));
  root.replaceChildren(h('header', { class: 'top' }, h('a', { class: 'round', href: playing.from, onclick: () => { playing.leave = true; }, 'aria-label': inSet ? 'Back to ' + playing.setName() : 'Back' }, '‹'), h('h1', {}, x.name), h('span', { class: 'grow' }),
      inSet && [h('button', { class: 'round', 'aria-label': 'The song before (Page Up)', disabled: prev < 0, onclick: () => go(prev) }, '⏮\uFE0E'), h('span', { class: 'dim num' }, `${playing.at + 1} of ${playing.list.length}`), h('button', { class: 'round', 'aria-label': 'The next song (Page Down)', disabled: next < 0, onclick: () => go(next) }, '⏭\uFE0E')], playing.gear()),
    h('main', { class: 'playpage' }, tl, h('div', { class: 'chips' }, bWithout, bAll)), after, big, h('nav', { class: 'bar', 'aria-label': 'Playing' }, bStart, bLoop, bPlay, bMetro, bCount));

  // ---- what sounds
  function levels() {
    const solo = lanes.some(l => l.st.s), out = prefs.without ? me() : -1;
    engine.setLevels(lanes.map((l, k) => {
      const on = (solo ? l.st.s : !l.st.m) && !(k === out && !l.st.s); l.el.classList.toggle('off', !on); l.m.setAttribute('aria-pressed', String(l.st.m)); l.s.setAttribute('aria-pressed', String(l.st.s)); l.fader.style.setProperty('--v', l.st.v + '%'); return on ? gainOf(l.st.v) : 0; }));
    bWithout.textContent = me() >= 0 ? `Without ${x.groups[me()].name}` : 'Without me'; bWithout.setAttribute('aria-pressed', String(out >= 0));
    bAll.hidden = !lanes.some(l => l.st.m || l.st.s || l.st.v !== UNITY) && out < 0;
  }
  function without() {
    if (me() < 0) return menu('What do you play?', x.groups.map(g => [g.name, () => { prefs.me = g.id; prefs.without = true; keepPrefs(); levels(); }]));
    prefs.without = !prefs.without; keepPrefs(); levels();
  }

  // ---- drawing
  const css = n => getComputedStyle(document.documentElement).getPropertyValue('--c-' + n).trim(), frac = f => (f - V.a) / (V.b - V.a);
  const fit = c => { const r = c.getBoundingClientRect(), d = devicePixelRatio || 1, w = Math.max(1, Math.round(r.width * d)), t = Math.max(1, Math.round(r.height * d)); if (c.width !== w || c.height !== t) { c.width = w; c.height = t; } return [c.getContext('2d'), w, t, d]; };
  function waves() {
    [[all, sum, 'textDim'], ...lanes.map((l, k) => [l.wave, peaks[k], colour(l.g)])].forEach(([c, p, ink]) => {
      if (c.hidden) return; const [g, w, t] = fit(c), f = (V.b - V.a) / w; g.clearRect(0, 0, w, t); g.fillStyle = css(ink);
      for (let i = 0; i < w; i++) { let v = 0; const a = Math.floor((V.a + i * f) / x.peak), b = Math.max(a + 1, Math.ceil((V.a + (i + 1) * f) / x.peak)); for (let j = a; j < b; j++) if (p[j] > v) v = p[j]; const y = Math.max(0.5, (v / 255) ** (c === all ? 2.2 : 1.4) * t * 0.5); g.fillRect(i, t / 2 - y, 1, 2 * y); }
    });
    const [g, w, t, d] = fit(ruler), X = f => frac(f) * w, m = engine.song === x ? engine.map : null; g.clearRect(0, 0, w, t); if (!m) return;
    const band = x.parts.length ? 20 * d : 0; g.textBaseline = 'middle'; g.font = `600 ${11 * d}px system-ui, sans-serif`;
    x.parts.forEach((q, i) => {
      const a = X(m.beatOf(q.beat)), b = i + 1 < x.parts.length ? X(m.beatOf(x.parts[i + 1].beat)) : X(x.frames); if (b < 0 || a > w) return;
      g.fillStyle = css('part' + (i % 6 + 1)); g.fillRect(a, 0, Math.max(1, b - a - d), band - 3 * d); g.save(); g.beginPath(); g.rect(a, 0, b - a - 4 * d, band); g.clip(); g.fillStyle = '#111'; g.fillText(q.name, Math.max(a, 0) + 5 * d, (band - 2 * d) / 2); g.restore();
    });
    const per = w / d * m.runs[0].len * m.spb / (V.b - V.a); let every = 1; while (per * every < 34) every *= 2;
    g.font = `${10.5 * d}px system-ui, sans-serif`;
    for (let b = Math.max(1, Math.floor(m.bar(V.a))), end = Math.ceil(m.bar(V.b)); b <= end; b++) {
      const named = (b - 1) % every === 0; if (!named && per < 7) continue; const at = Math.round(X(m.frame(b))); g.fillStyle = css(named ? 'textDim' : 'lineStrong'); g.fillRect(at, named ? band : t - 6 * d, Math.max(1, Math.round(d)), t);
      if (named) g.fillText(String(b), at + 4 * d, band + (t - band) / 2);
    }
    if (per > 90) { g.fillStyle = css('lineStrong'); for (const q of m.beats(V.a, V.b)) if (!q.one) g.fillRect(Math.round(X(q.f)), t - 5 * d, Math.max(1, Math.round(d)), 5 * d); }
    place();
  }
  /** the playhead, the loop, the time and the count; where the playhead is in the view */
  function place(shown) {
    const l = shown ?? engine.loop ?? V.last, a = l ? Math.max(-0.02, frac(l.a)) : 0, b = l ? Math.min(1.02, frac(l.b)) : 0; loopBox.hidden = !l || b < 0 || a > 1;
    if (l) { loopBox.style.left = a * 100 + '%'; loopBox.style.width = Math.max(0, b - a) * 100 + '%'; loopBox.classList.toggle('idle', !shown && !engine.loop); }
    const n = engine.now(), p = frac(n.pos), m = engine.map; line.style.left = p * 100 + '%'; line.hidden = p < 0 || p > 1; time.textContent = mmss(n.pos / x.rate);
    if (m) { const q = m.bar(n.pos) + 1e-6, s = m.sig(n.pos), i = Math.floor(q); bar.textContent = `bar ${i}.${Math.min(s.num, Math.floor((q - i) * s.num) + 1)}`; }
    big.hidden = !n.count; if (n.count) big.textContent = n.count; return p;
  }
  function view(a, b) { const w = Math.max(x.rate * 1.5, Math.min(x.frames, b - a)); a = Math.max(0, Math.min(x.frames - w, a)); if (a === V.a && a + w === V.b) return; V.a = a; V.b = a + w; waves(); }
  /** round `at` (the mouse), or round the playhead */
  function zoomBy(k, at) { const q = engine.now().pos, p = at ?? (q >= V.a && q <= V.b ? q : (V.a + V.b) / 2), w = Math.max(x.rate * 1.5, Math.min(x.frames, (V.b - V.a) * k)), t = frac(p); view(p - t * w, p + (1 - t) * w); }
  let raf = 0; const follow = () => { raf = requestAnimationFrame(follow); if (!engine.playing) return; const p = place(); if (!hand && V.b - V.a < x.frames && (p > 0.94 || p < 0) && performance.now() - V.hold > 2500) { const w = V.b - V.a, q = engine.now().pos; view(q - 0.08 * w, q + 0.92 * w); } };

  // ---- playing
  function state() {
    const on = engine.playing; if (on) shutNext(); bPlay.firstChild.textContent = on ? '⏸\uFE0E' : '▶\uFE0E'; bPlay.setAttribute('aria-label', on ? 'Pause (Space)' : 'Play (Space)');
    bLoop.setAttribute('aria-pressed', String(!!engine.loop)); bMetro.setAttribute('aria-pressed', String(prefs.metro)); bCount.setAttribute('aria-pressed', String(prefs.count > 0)); bCount.firstChild.textContent = prefs.count || '–';
    place(); awake(); if ('mediaSession' in navigator) navigator.mediaSession.playbackState = on ? 'playing' : 'paused';
  }
  const ready = () => engine.song === x, toggle = () => { if (!ready()) return; V.hold = 0; engine.playing ? engine.pause() : engine.play(); }, toStart = () => { if (ready()) engine.seek(engine.loop ? engine.loop.a : 0); };
  const setLoop = l => { engine.setLoop(l); V.last = engine.loop; state(); };
  function loopKey() {
    if (!ready()) return; if (engine.loop) { V.last = engine.loop; engine.setLoop(null); return state(); }
    if (V.last) return setLoop(V.last);
    const m = engine.map, p = engine.now().pos, at = x.parts.map(q => m.beatOf(q.beat)), i = lastAt(at, p + 10); if (i >= 0) return setLoop({ a: at[i], b: at[i + 1] ?? x.frames });
    const b = Math.floor(m.bar(p) + 1e-6), from = b - (b - 1) % 4; setLoop({ a: m.frame(from), b: Math.min(x.frames, m.frame(from + 4)) }); say(`Bars ${from} to ${from + 3}, round and round. Drag on the bar numbers to choose others`);          // no parts: the four bars one is in
  }
  const go2 = i => { playing.at = i; drawPlay().then(() => engine.play(0)); };
  // the song in a set is over: on with the next by itself after the seconds chosen in the settings, or a choice (owner, entry 1103)
  let tick = 0; const shutNext = () => { clearInterval(tick); tick = 0; after.hidden = true; };
  function finished() {
    state(); if (!inSet) return; if (prefs.onward && next >= 0 && !prefs.gap) return go2(next);
    const set = playing.setName(), left = h('span', { class: 'dim', 'aria-live': 'off' }), wait = h('button', { onclick: () => { clearInterval(tick); tick = 0; left.textContent = ''; wait.remove(); } }, 'Wait here');
    const on = next >= 0 ? h('button', { class: 'go', onclick: () => go2(next) }, 'Play it now') : h('button', { class: 'go', onclick: () => { const i = playing.list.findIndex(playing.has); go2(i); } }, 'From the top');
    after.replaceChildren(h('p', { class: 'dim' }, next >= 0 ? 'Next' : 'That was the last song in'), h('b', {}, next >= 0 ? playing.song(playing.list[next]).name : set), left, h('div', {}, on, prefs.onward && next >= 0 && wait, h('a', { class: 'btn', href: playing.from, onclick: () => { playing.leave = true; } }, 'Back to ' + set)));
    after.hidden = false; on.focus({ preventScroll: true }); if (!prefs.onward || next < 0) return;
    const end = Date.now() + prefs.gap * 1000, show = () => { const s = Math.ceil((end - Date.now()) / 1000); if (s <= 0) { shutNext(); go2(next); } else left.textContent = `in ${s} second${s === 1 ? '' : 's'}`; }; show(); tick = setInterval(show, 200);
  }

  // ---- fingers and the mouse, on the ruler and the waveforms
  const down = new Map(); let hand = null; const at = e => { const r = ruler.getBoundingClientRect(); return V.a + Math.max(0, Math.min(1, (e.clientX - r.left) / r.width)) * (V.b - V.a); };
  tl.addEventListener('pointerdown', e => {
    const c = e.target.closest('canvas'); if (!c || e.button > 1 || !ready()) return; if (e.button === 1) e.preventDefault();
    down.set(e.pointerId, { x: e.clientX, y: e.clientY }); try { c.setPointerCapture(e.pointerId); } catch { /* let go already */ }
    const r = ruler.getBoundingClientRect(), q = [...down.values()], mouse = e.pointerType === 'mouse';
    if (!hand) {
      hand = { kind: 'press', x0: e.clientX, y0: e.clientY, from: at(e), ruler: c === ruler, mouse, mid: e.button === 1, a: V.a, w: V.b - V.a, r };
      const l = engine.loop ?? V.last, X = f => r.left + frac(f) * r.width, reach = mouse ? 6 : 18; if (hand.ruler && l && (mouse || X(l.b) - X(l.a) > 3 * reach)) { if (Math.abs(X(l.b) - e.clientX) < reach) hand.fixed = l.a; else if (Math.abs(X(l.a) - e.clientX) < reach) hand.fixed = l.b; }
    }
    if (q.length === 2) Object.assign(hand, { kind: 'pinch', a: V.a, w: V.b - V.a, d: Math.max(24, Math.abs(q[0].x - q[1].x)), mid0: (q[0].x + q[1].x) / 2 });
  });
  tl.addEventListener('pointermove', e => {
    const p = down.get(e.pointerId); if (!p || !hand) return; p.x = e.clientX; p.y = e.clientY; const m = engine.map, q = [...down.values()], r = hand.r;
    if (hand.kind === 'pinch') { if (q.length < 2) return; const w = Math.max(x.rate * 1.5, Math.min(x.frames, hand.w * hand.d / Math.max(24, Math.abs(q[0].x - q[1].x)))), t = hand.a + (hand.mid0 - r.left) / r.width * hand.w, c = ((q[0].x + q[1].x) / 2 - r.left) / r.width; V.hold = performance.now(); view(t - c * w, t + (1 - c) * w); return; }
    if (hand.kind === 'press') { if (Math.hypot(e.clientX - hand.x0, e.clientY - hand.y0) < (hand.mouse ? 4 : 9)) return; hand.kind = hand.mid || (!hand.ruler && !hand.mouse) ? 'pan' : 'loop'; }
    if (hand.kind === 'pan') { V.hold = performance.now(); const a = hand.a - (e.clientX - hand.x0) / r.width * hand.w; view(a, a + hand.w); return; }
    if (hand.kind !== 'loop') return;
    const a = hand.fixed ?? hand.from, b = at(e), lo = Math.min(a, b), hi = Math.max(a, b); let s = lo, t = hi;
    if (!e.altKey) { s = m.snap(lo); t = m.snap(hi); if (t <= s) { s = m.frame(Math.floor(m.bar(lo) + 1e-6)); t = m.frame(Math.floor(m.bar(lo) + 1e-6) + 1); } }        // never less than the bar one is in
    hand.loop = { a: s, b: Math.min(x.frames, t) }; place(hand.loop);
  });
  const lift = e => {
    if (!down.delete(e.pointerId) || !hand) return; if (down.size) { hand.kind = 'done'; return; } const g = hand; hand = null; if (e.type === 'pointercancel') { place(); return; }
    if (g.loop) { setLoop(g.loop); if (!engine.playing) engine.seek(g.loop.a); return; }
    if (g.kind !== 'press' || g.mid) return; const m = engine.map, f = at(e), l = engine.loop; let to = f;
    if (g.ruler && x.parts.length && e.clientY - g.r.top < 20) { const list = x.parts.map(q => m.beatOf(q.beat)), i = lastAt(list, f); if (i >= 0) to = list[i]; } else if (g.ruler && !e.altKey) to = m.snap(f);
    if (l && (to < l.a || to >= l.b)) { V.last = l; engine.setLoop(null); } shutNext(); engine.seek(to); state();
  };
  tl.addEventListener('pointerup', lift); tl.addEventListener('pointercancel', lift);
  tl.addEventListener('wheel', e => {
    if (e.target.closest('.lh')) return; if (e.ctrlKey) { e.preventDefault(); V.hold = performance.now(); zoomBy(Math.exp(e.deltaY * 0.0022), at(e)); return; }
    const dx = e.shiftKey ? e.deltaY || e.deltaX : e.deltaX; if (dx) { e.preventDefault(); V.hold = performance.now(); const d = dx / ruler.getBoundingClientRect().width * (V.b - V.a); view(V.a + d, V.b + d); }
  }, { passive: false });
  const key = e => {
    if (document.querySelector('dialog[open]') || e.ctrlKey || e.metaKey || !ready()) return; const m = engine.map, b = m.bar(engine.now().pos) + 1e-6, i = Math.floor(b), k = e.key.toLowerCase(); if (k.startsWith('arrow') && e.target.type === 'range') return;
    const does = { ' ': toggle, home: toStart, l: loopKey, m: () => bMetro.click(), c: () => bCount.click(), w: without, z: () => view(0, x.frames), '+': () => zoomBy(0.5), '=': () => zoomBy(0.5), '-': () => zoomBy(2), arrowleft: () => engine.seek(m.frame(Math.max(1, b - i > 0.15 ? i : i - 1))), arrowright: () => engine.seek(m.frame(i + 1)), pagedown: () => go(next), pageup: () => go(prev) }[k];
    if (!does) return; e.preventDefault(); if (k === ' ') document.activeElement?.blur?.(); does();
  };
  addEventListener('keydown', key); const seen = new ResizeObserver(waves); seen.observe(tl);
  playing.page = { state, mix: levels, colours: waves, finished, end() { shutNext(); cancelAnimationFrame(raf); removeEventListener('keydown', key); seen.disconnect(); keepMixes(); playing.page = null; playing.gen++; awake(); } };
  const mine = playing.gen; bPlay.disabled = true; levels(); waves();
  try {
    const pieces = await Promise.all(x.groups.map((_, k) => sound(x, k))); if (mine !== playing.gen) return;
    if (pieces.some(p => !p)) throw new Error('Part of this song is gone from here. Add it again'); await engine.load(x, pieces);
  } catch (e) { if (mine === playing.gen) say(e.message); return; }
  if (mine !== playing.gen) return; clicks(); levels(); bPlay.disabled = false; waves(); state(); follow();
  if ('mediaSession' in navigator) {
    navigator.mediaSession.metadata = new MediaMetadata({ title: x.name, artist: 'Øv', artwork: [{ src: 'icon-512.png', sizes: '512x512', type: 'image/png' }] });
    for (const [a, f] of [['play', () => engine.playing || toggle()], ['pause', () => engine.playing && toggle()], ['previoustrack', prev >= 0 ? () => go(prev) : null], ['nexttrack', next >= 0 ? () => go(next) : null]]) try { navigator.mediaSession.setActionHandler(a, f); } catch { /* not here */ }
  }
}
