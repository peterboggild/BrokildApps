/* What the PC does itself, with the program Syn++ (native/, C++): here the render, in slowmo.js smoother slow motion.

   The page works out what has to be drawn, for that is where every effect, marker and beat is known; it draws nothing. The same Compositor
   that draws the preview is given a pretended graphics chip that only writes its steps down. Syn++ reads the clips itself, plays
   the steps on the real chip and encodes. So an effect is written once, in the page, and looks alike in both. */
import { Compositor } from './compositor.js';
import { layersAt, placeOf } from './timeline.js';
import { films, fitSize, fileTime } from './media.js';
import { Mix } from './sound.js';
import { stillPicture } from './layers.js';

const AT = 'http://127.0.0.1:47810', SPEAKS = 1;
export const GET = 'https://github.com/peterboggild/BrokildApps/releases/download/syn-pp/SynPP-Setup.exe';
export const canHave = /Windows/.test(navigator.userAgent);

/* Is the program running on this computer? What it can do, or null. It is asked at an address that only this computer has. */
export async function lookFor(ms = 1500) {
  try { const h = await (await fetch(AT + '/hello', { signal: AbortSignal.timeout(ms), cache: 'no-store' })).json(); return h.app === 'syn++' ? { ...h, old: h.speaks < SPEAKS, tooNew: h.speaks > SPEAKS } : h.app === 'syn-render' ? { ...h, old: true, formats: [] } : null; } catch { return null; } // Syn Render: what Syn++ was called before
}
/* May the page ask without the browser first putting a question to the person? null = the browser has no such rule. */
export async function mayAsk() {
  for (const name of ['loopback-network', 'local-network-access']) try { return (await navigator.permissions.query({ name })).state; } catch { /* a name this browser does not know */ }
  return null;
}
export async function call(path, o = {}) {
  let r; try { r = await fetch(AT + path, o); } catch (err) { if (err.name === 'AbortError') throw err; throw new Error('Syn++ on this PC does not answer. Is it still open?'); }
  const j = await r.json().catch(() => ({})); if (!r.ok) throw new Error(j.error || `Syn++ said ${r.status}`); return j;
}

// ---------- the pretended graphics chip ----------
const TYPES = { sampler2D: 'SAMPLER_2D', vec2: 'FLOAT_VEC2', int: 'INT', float: 'FLOAT' };
class Tape {
  constructor() {
    for (const k of Object.keys(WebGL2RenderingContext)) if (typeof WebGL2RenderingContext[k] === 'number') this[k] = WebGL2RenderingContext[k];
    this.steps = []; this.n = 0; this.sent = new WeakMap(); this.fresh = []; this.prog = null;
  }
  take() { const s = this.steps, f = this.fresh; this.steps = []; this.fresh = []; return [s, f]; }
  put(...a) { this.steps.push(a); }
  id(x) { return x ? x.id : 0; }
  // textures and sheets
  createTexture() { const t = { id: ++this.n }; this.put('t', t.id); return t; } deleteTexture(t) { this.put('T', t.id); }
  bindTexture(_, t) { this.put('b', this.id(t)); } activeTexture(u) { this.put('u', u - this.TEXTURE0); } texParameteri(_, k, v) { this.put('p', k, v); } generateMipmap() { this.put('m'); }
  createFramebuffer() { const f = { id: ++this.n }; this.put('f', f.id); return f; } deleteFramebuffer(f) { this.put('F', f.id); } bindFramebuffer(_, f) { this.put('B', this.id(f)); }
  framebufferTexture2D(a, b, c, t) { this.put('A', this.id(t)); }
  pixelStorei(k, v) { if (k === this.UNPACK_PREMULTIPLY_ALPHA_WEBGL) this.soft = v; }
  texImage2D(...a) {
    if (a.length > 6) { this.put('s', a[3], a[4]); return; }
    const src = a[5]; if (src.reader !== undefined) { this.put('v', src.reader, src.at); return; }
    let n = this.sent.get(src); if (!n) { n = ++this.n; this.sent.set(src, n); this.fresh.push([n, src]); } this.put('i', n, this.soft ? 1 : 0);
  }
  // programs: what a program can be told is read from its own text
  createShader() { return {}; } shaderSource(s, text) { s.text = text; } compileShader() {} deleteShader() {} getShaderParameter() { return true; } getShaderInfoLog() { return ''; }
  createProgram() { return { id: ++this.n, texts: [], at: new Map() }; } attachShader(p, s) { p.texts.push(s.text); } deleteProgram(p) { this.put('D', p.id); if (this.prog === p) this.prog = null; } getProgramInfoLog() { return ''; }
  linkProgram(p) {
    this.put('P', p.id, ...p.texts); const all = p.texts.join('\n').replace(/\/\*[^]*?\*\/|\/\/.*/g, ''); p.uniforms = [];
    for (const m of all.matchAll(/\buniform\s+(?:(?:highp|mediump|lowp)\s+)?(\w+)\s+([^;]+);/g)) for (const n of m[2].split(',')) { const name = n.trim(); if (!p.uniforms.some((u) => u.name === name)) p.uniforms.push({ name, type: this[TYPES[m[1]]] }); }
  }
  getProgramParameter(p, k) { return k === this.ACTIVE_UNIFORMS ? p.uniforms.length : true; } getActiveUniform(p, i) { return p.uniforms[i]; }
  getUniformLocation(p, name) { let l = p.at.get(name); if (!l) { l = { id: ++this.n, was: undefined }; p.at.set(name, l); this.put('l', l.id, p.id, name); } return l; }
  useProgram(p) { if (this.prog !== p) this.put('U', p.id); this.prog = p; }
  tell(op, l, ...v) { const is = JSON.stringify(v); if (l.was === is) return; l.was = is; this.put(op, l.id, ...v); }
  uniform1f(l, x) { this.tell('1f', l, near(x)); } uniform2f(l, x, y) { this.tell('2f', l, near(x), near(y)); } uniform1i(l, x) { this.tell('1i', l, Math.trunc(Number(x)) || 0); }
  uniform1fv(l, v) { this.tell('fv', l, Array.from(v, near)); } uniform3fv(l, v) { this.tell('3v', l, Array.from(v, near)); } uniformMatrix3fv(l, _, v) { this.tell('m3', l, Array.from(v, near)); }
  // drawing
  bindVertexArray() {} createVertexArray() { return null; }
  viewport(...a) { this.put('V', ...a.map(Math.trunc)); } drawArrays() { this.put('d'); } clearColor(...a) { this.put('c', ...a); } clear() { this.put('C'); } enable(k) { this.put('e', k); } disable(k) { this.put('E', k); }
  scissor(...a) { this.put('x', ...a.map(Math.trunc)); } blendColor(...a) { this.put('y', ...a); } blendFunc(a, b) { this.put('z', a, b); } flush() { this.put('g'); }
  getError() { return 0; } isContextLost() { return false; } getExtension() { return null; }
}
const near = (x) => { const v = Number(x); return Number.isFinite(v) ? Number(v.toPrecision(9)) : 0; }; // as fine as the chip's own numbers

// ---------- sending ----------
/* The name of a copy: the same file is sent only once, however often it is rendered. */
async function markOf(file) {
  const ends = [file.slice(0, 65536), file.slice(-65536)], b = await new Blob([[file.name, file.size, file.lastModified].join('\n'), ...ends]).arrayBuffer();
  return [...new Uint8Array(await crypto.subtle.digest('SHA-256', b))].map((x) => x.toString(16).padStart(2, '0')).join('');
}

/* Syn++ has to be able to read the file: it finds it on the disk, or gets a copy. Its name there. */
export async function putClip(mark, file, signal) {
  if ((await call('/clip/' + mark, { signal })).have) return mark;
  // it looks for the file on the disk itself and reads it there; an older Syn++ does not know how, and a file it cannot find is copied
  const found = await call('/find', { method: 'POST', signal, body: JSON.stringify({ mark, name: file.name, size: file.size, modified: file.lastModified }) }).catch((err) => { if (err.name === 'AbortError') throw err; return {}; });
  if (!found.have) await call('/clip/' + mark, { method: 'PUT', body: file, signal }); return mark;
}
export const nameOf = (file) => markOf(file);

/* o: { project, assets, song, compositor (the preview's, for what it hears), w, h, fps, from, to, format, bitrate, fine, name, signal, onProgress(text, share) }
   Sends all there is to know and comes back; the PC then does the rest by itself, also if the page is closed. */
export async function send(o) {
  const { project: p, assets, song, w, h, fps, from, to, signal } = o, first = p.clips.length, items = [...p.clips, ...p.over], stop = () => { if (signal.aborted) throw new DOMException('Stopped', 'AbortError'); };
  const frames = Math.max(1, Math.round((to - from) * fps)), timeOf = (f) => from + (f + 0.5) / fps, last = new Map(), used = new Set();
  const real = (item) => !item.fractal && assets[item.asset] && !assets[item.asset].lost && !assets[item.asset].photo;
  for (let f = 0; f < frames; f += 1) {
    const now = layersAt(p, timeOf(f)); for (const i of [...now.layers.map((l) => l.clip), ...now.over.filter((x) => x.item.kind === 'video').map((x) => first + p.over.indexOf(x.item))]) if (real(items[i])) { last.set(i, f); used.add(items[i].asset); }
  }
  // the clips' files, if it does not have them already
  const clips = {}, all = [...used];
  for (const [k, id] of all.entries()) {
    const file = assets[id].file; if (!file) throw new Error(`${assets[id].name} is not at hand: pick it again`);
    const mark = await markOf(file).catch(() => { throw new Error(`${assets[id].name} can no longer be read: pick it again`); }); stop(); o.onProgress(all.length > 1 ? `Finding clip ${k + 1} of ${all.length}` : 'Finding the clip', k / all.length);
    await putClip(mark, file, signal); clips[id] = mark;
  }
  const mix = new Mix({ project: p, assets, song, from, to });
  const { id } = await call('/job', { method: 'POST', signal, body: JSON.stringify({ w, h, fps, frames, format: o.format, bitrate: o.bitrate, name: o.name, rate: mix.any ? mix.rate : 0, clips }) }), job = '/job/' + id;

  const soundOut = async () => {
    if (!mix.any) return; mix.start();
    for (let two; (two = await mix.next());) { stop(); const n = two[0].length, d = new Float32Array(n * 2); for (let i = 0; i < n; i += 1) { d[2 * i] = two[0][i]; d[2 * i + 1] = two[1][i]; } await call(job + '/sound', { method: 'PUT', body: d, signal }); }
    await call(job + '/sound?end=1', { method: 'PUT', body: new Uint8Array(0), signal });
  };
  const stepsOut = async () => {
    const tape = new Tape(), comp = new Compositor({ width: w, height: h, addEventListener() {}, getContext: () => tape }); comp.effort = o.fine ? 'fine' : 'quick'; comp.heard = o.compositor.heard; comp.heardId = o.compositor.heardId;
    let batch = [], size = 0, news = [], began = false; const known = new Set(), stand = new Map();
    const post = async (end) => { await call(job + '/frames' + (end ? '?end=1' : ''), { method: 'POST', signal, body: `{"readers":${JSON.stringify(news)},"frames":[${batch.join()}]}` }); batch = []; news = []; size = 0; };
    for (let f = 0; f < frames; f += 1) {
      const t = timeOf(f), now = layersAt(p, t), ends = [];
      const show = async (i, slot, src, extra) => {
        const item = items[i], a = assets[item.asset];
        if (!real(item)) { if (!a) return; if (!stand.has(a.id)) { const x = (await films(a).list([0]).next()).value; stand.set(a.id, x.canvas); } comp.upload(slot, stand.get(a.id), 'still ' + a.id, extra); return; }
        if (!known.has(i)) { known.add(i); news.push([i, item.asset]); }
        const at = near(fileTime(a, src) - a.first), way = a.hdr ? [1, a.gpu && a.gpu.way && a.gpu.way[0] ? a.gpu.way[1] : 1] : [0, 1]; // Syn++ turns the picture upright itself
        comp.film(slot, { rotation: 0, flip: false, codedWidth: a.w, codedHeight: a.h, toCanvasImageSource: () => ({ reader: i, at }) }, { ...a, gpu: { way, sure: true, seen: 0 } }, fitSize(a, w, h, i < first ? placeOf(item).scale : item.scale), `${i} ${at}`, extra);
        if (last.get(i) === f) ends.push(i);
      };
      for (let s = 0; s < now.layers.length; s += 1) if (!p.clips[now.layers[s].clip].fractal) await show(now.layers[s].clip, s, now.layers[s].src);
      for (const { item, src } of now.over) { if (item.kind === 'fx' || item.fractal) continue; const still = stillPicture(item, assets); if (still) comp.upload(2 + item.lane, still.canvas, 'render ' + still.key, { item: item.id, alpha: true, k: still.k }); else await show(first + p.over.indexOf(item), 2 + item.lane, src, { item: item.id }); }
      comp.draw(p, t, now); for (const i of ends) tape.put('q', i);
      const [steps, fresh] = tape.take(), text = JSON.stringify(steps); batch.push(text); size += text.length;
      for (const [n, c] of fresh) { const g = c.getContext ? c : new OffscreenCanvas(c.width, c.height), x = g.getContext('2d'); if (g !== c) x.drawImage(c, 0, 0); await call(`${job}/image?n=${n}&w=${c.width}&h=${c.height}`, { method: 'PUT', body: x.getImageData(0, 0, c.width, c.height).data, signal }); }
      if (!began || size > 2e6 || batch.length >= 120) { began = true; stop(); await post(); o.onProgress('Telling the PC what to draw', f / frames); }
    }
    await post(true);
  };
  try { await Promise.all([soundOut(), stepsOut()]); } catch (err) {
    // if the PC gave up in the middle, its own reason says more
    const s = await call(job).catch(() => null); drop(id); if (s && s.error && err.name !== 'AbortError') throw new Error(s.error); throw err;
  } finally { await mix.close(); }
  return { id, frames, fps, w, h };
}
export const how = (id) => call('/job/' + id); // { done, frames, finished, error, stopped, file, seconds, encoder }
export const drop = (id) => call('/job/' + id, { method: 'DELETE' }).catch(() => {});
export const reveal = (id) => call(`/job/${id}/show`, { method: 'POST' });
