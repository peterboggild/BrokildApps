// runs in the page: edits and plays at random; says when playing did not get going
const [names, secs, seed0, done] = arguments; (async () => {
  const nap = (n) => new Promise((r) => setTimeout(r, n)), log = []; window.addEventListener('error', (e) => log.push('ERROR ' + e.message + ' ' + (e.error && e.error.stack || '').slice(0, 300))); window.addEventListener('unhandledrejection', (e) => log.push('REJECT ' + (e.reason && e.reason.message)));
  for (const k of ['warn', 'info', 'error']) { const o = console[k]; console[k] = (...a) => { log.push(k + ' ' + a.map((x) => (x && x.message) || String(x)).join(' ').slice(0, 200)); o.apply(console, a); }; }
  if (window.FAKECLOCK) { Object.defineProperty(BaseAudioContext.prototype, 'currentTime', { get() { return performance.now() / 1000; } }); Object.defineProperty(BaseAudioContext.prototype, 'state', { get() { return 'running'; } }); }
  const acts = [], blocks = [], timed = (o, k, name) => { const f = o[k]; o[k] = function (...a) { const t = performance.now(); try { return f.apply(this, a); } finally { const d = performance.now() - t; if (d > 400) blocks.push('BLOCK ' + name + ' ' + (d | 0) + ' ms after ' + acts.slice(-3)); } }; };
  for (const k of ['drawImage', 'getImageData', 'putImageData']) timed(CanvasRenderingContext2D.prototype, k, k); for (const k of ['texImage2D', 'readPixels', 'drawArrays', 'linkProgram', 'getProgramParameter', 'compileShader', 'getShaderParameter', 'finish', 'generateMipmap', 'getError', 'getUniformLocation']) if (WebGL2RenderingContext.prototype[k]) timed(WebGL2RenderingContext.prototype, k, k); timed(HTMLCanvasElement.prototype, 'toDataURL', 'toDataURL'); timed(VideoDecoder.prototype, 'close', 'dec.close'); timed(VideoDecoder.prototype, 'configure', 'dec.configure'); timed(VideoDecoder.prototype, 'decode', 'dec.decode'); timed(VideoFrame.prototype, 'close', 'frame.close');
  let open = 0, most = 0; const D = window.VideoDecoder, cl = D.prototype.close; window.VideoDecoder = class extends D { constructor(o) { super({ output: o.output, error: (e) => { drop(this); o.error(e); } }); this.live = true; open += 1; most = Math.max(most, open); } close() { drop(this); super.close(); } }; const drop = (d) => { if (d.live) { d.live = false; open -= 1; } };
  for (let i = 0; i < 100 && !window.__editor; i += 1) await nap(100); const E = window.__editor, P = E.player, S = E.S;
  const add = async (n, id = 'pickClips') => { const b = await (await fetch('/mov/' + n)).blob(), dt = new DataTransfer(); dt.items.add(new File([b], n, { type: 'video/quicktime' })); const x = document.getElementById(id); x.files = dt.files; x.dispatchEvent(new Event('change', { bubbles: true })); await nap(100); for (let i = 0; i < 200 && S.busy; i += 1) await nap(100); };
  for (const n of names) await add(n);
  let seed = seed0; const r = () => (seed = (seed * 16807) % 2147483647) / 2147483647, btn = (t) => [...document.querySelectorAll('#tabs button, #transport button, #panel button')].find((b) => b.textContent.trim() === t && !b.disabled), stuck = []; let plays = 0;
  const t0 = performance.now(); let last = t0; const hb = setInterval(() => { const n = performance.now(); if (n - last > 700) blocks.push('FROZEN ' + (n - last | 0) + ' ms after ' + acts.slice(-3)); last = n; }, 50);
  while (performance.now() - t0 < secs * 1000 && stuck.length < 3) {
    const k = r(), p = S.project, i = Math.floor(r() * p.clips.length); let a = '';
    if (k < 0.2) { a = 'seek'; for (let q = 0; q < 6; q += 1) { P.seek(r() * p.cuts[p.cuts.length - 1]); await nap(25); } }
    else if (k < 0.4) { a = 'split'; P.seek(r() * p.cuts[p.cuts.length - 1]); if (p.clips.length < 12) { const b = btn('Split'); if (b) b.click(); } }
    else if (k < 0.5) { a = 'copy'; E.line.on.select(i); await nap(30); if (p.clips.length < 12) { const b = btn('Duplicate'); if (b) b.click(); } }
    else if (k < 0.58) { a = 'delete'; if (p.clips.length > 2) { E.line.on.select(i); await nap(30); const b = btn('Delete'); if (b) b.click(); } }
    else if (k < 0.66) { a = 'lift'; if (p.clips.length > 2 && p.over.length < 2) { E.line.on.select(i); await nap(30); const b = btn('Lift'); if (b) b.click(); } }
    else if (k < 0.78) { a = 'speed'; E.line.on.select(i); await nap(30); let b = btn('Speed'); if (b) b.click(); await nap(40); b = btn(['Drop', 'Pulse', 'Freeze', 'Double', 'Normal'][Math.floor(r() * 5)]); if (b) b.click(); await nap(r() * 400); }
    else if (k < 0.86) { a = 'undo'; document.getElementById('undo').click(); }
    else { a = 'slip'; E.line.on.select(i); await nap(30); let b = btn('Slip'); if (b) { b.click(); await nap(80); E.line.on.slide(r() * 2); E.line.on.slid(); await nap(200); E.line.on.away(); } }
    acts.push(a); await nap(r() * 60);
    if (r() < 0.5) {
      if (P.playing) P.pause(); const at = P.time; document.getElementById('play').click(); plays += 1; const b = performance.now(); let ok = false, stopped = false, first = null;
      while (performance.now() - b < 5000) { await nap(30); if (!P.playing) { ok = true; stopped = true; break; } if (first === null) first = P.time; if (P.time - first > 0.25 && P.ticks > 3) { ok = true; break; } }
      const slots = E.comp.slots[0].key; if (!ok) { stuck.push({ after: acts.slice(-5), at, time: P.time, showing: !!P.showing, AT: window.AT, PL: window.PL, WHERE: window.WHERE, dur: p.cuts[p.cuts.length - 1], busy: !!S.busy, ctx: P.ctx && P.ctx.state, slots, open, streams: [...P.streams.values()].map((s) => [s.queue.length, !!s.ended, !!s.singly, String(s.error || '')]) }); }
      await nap(r() * 500); if (r() < 0.7) P.pause();
    }
  }
  P.pause(); await nap(1500); clearInterval(hb);
  return { blocks: blocks.slice(0, 30), plays, acts: acts.length, clips: S.project.clips.length, over: S.project.over.length, stuck, openAtEnd: open, mostOpen: most, log: [...new Set(log)].slice(0, 12) };
})().then(done, (e) => done({ err: String(e), stack: e.stack }));
