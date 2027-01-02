/* Movies made by the PC itself, with the program Syn++ (the one Syn uses; ../music-video-maker/native, C++).

   As in Syn, the page works out what has to be drawn and draws nothing: a second Engine is given a pretended graphics chip that only writes
   its steps down, and Syn++ plays the steps on the real chip and encodes. So the shape, the sky, breathing, filters and VR are written once,
   here in the page, and look alike in both. Syn++ knows nothing of FractalViewer and needed no change: what its steps lack (numbers in
   fours) is put in other words below. */
import { Engine } from './engine.js';
import { at, prepare, framesIn, breathed, pose } from './movie.js';

const AT = 'http://127.0.0.1:47810', SPEAKS = 1;
export const GET = 'https://github.com/peterboggild/BrokildApps/releases/download/syn-pp/SynPP-Setup.exe';
export const canHave = /Windows/.test(navigator.userAgent);

/* Is the program running on this computer? What it can do, or null. */
export async function lookFor(ms = 1500) {
  try { const h = await (await fetch(AT + '/hello', { signal: AbortSignal.timeout(ms), cache: 'no-store' })).json(); return h.app === 'syn++' ? { ...h, old: h.speaks < SPEAKS, tooNew: h.speaks > SPEAKS } : null; } catch { return null; }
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
export const how = (id) => call('/job/' + id); // { done, finished, error, stopped, file, name, seconds }
export const drop = (id) => call('/job/' + id, { method: 'DELETE' }).catch(() => {});
export const reveal = (id) => call(`/job/${id}/show`, { method: 'POST' });

// ---------- the pretended graphics chip ----------
const TYPES = { sampler2D: 'SAMPLER_2D', vec2: 'FLOAT_VEC2', int: 'INT', float: 'FLOAT' };
const near = (x) => { const v = Number(x); return Number.isFinite(v) ? Number(v.toPrecision(9)) : 0; }; // as fine as the chip's own numbers
const FOURS = /\buniform\s+vec4\s+([^;]+);/g, MAIN = /void\s+main\s*\(\s*\)\s*\{/;
/* Syn++ can be told single numbers, twos, threes and rows of numbers, but not fours. A program's fours are therefore handed over as a row
   of numbers and put together again at the start of its main(): `uniform vec4 a[2];` becomes `uniform float a_f[8]; vec4 a[2];`. */
function withoutFours(text, fours) {
  if (!MAIN.test(text)) return text; let fill = '';
  const out = text.replace(FOURS, (_, names) => names.split(',').map((n) => {
    const m = n.trim().match(/^(\w+)(?:\[(\d+)\])?$/); if (!m) throw new Error('a uniform this page cannot hand to Syn++: ' + n);
    const name = m[1], count = m[2] ? Number(m[2]) : 0; fours.add(name);
    fill += count ? ` for(int i_=0;i_<${count};i_++) ${name}[i_]=vec4(${name}_f[4*i_],${name}_f[4*i_+1],${name}_f[4*i_+2],${name}_f[4*i_+3]);` : ` ${name}=vec4(${name}_f[0],${name}_f[1],${name}_f[2],${name}_f[3]);`;
    return `uniform float ${name}_f[${4 * (count || 1)}]; vec4 ${name}${count ? `[${count}]` : ''};`;
  }).join(' '));
  return fill ? out.replace(MAIN, (m) => m + fill) : out;
}
class Tape {
  constructor(most) {
    for (const k of Object.keys(WebGL2RenderingContext)) if (typeof WebGL2RenderingContext[k] === 'number') this[k] = WebGL2RenderingContext[k];
    this.steps = []; this.n = 0; this.sent = new WeakMap(); this.fresh = []; this.prog = null; this.most = most;
  }
  take() { const s = this.steps, f = this.fresh; this.steps = []; this.fresh = []; return [s, f]; }
  put(...a) { this.steps.push(a); }
  id(x) { return x ? x.id : 0; }
  getParameter(k) { return k === this.MAX_TEXTURE_SIZE ? this.most : 0; }
  // textures and sheets
  createTexture() { const t = { id: ++this.n }; this.put('t', t.id); return t; } deleteTexture(t) { if (t) this.put('T', t.id); } isTexture(t) { return !!t; }
  bindTexture(kind, t) { if (kind === this.TEXTURE_2D) this.put('b', this.id(t)); } // the sky's cube is not used in a finished picture
  activeTexture(u) { this.put('u', u - this.TEXTURE0); } texParameteri(kind, k, v) { if (kind === this.TEXTURE_2D) this.put('p', k, v); } generateMipmap() { this.put('m'); }
  createFramebuffer() { const f = { id: ++this.n }; this.put('f', f.id); return f; } deleteFramebuffer(f) { this.put('F', f.id); } bindFramebuffer(_, f) { this.put('B', this.id(f)); }
  framebufferTexture2D(a, b, c, t) { this.put('A', this.id(t)); }
  pixelStorei(k, v) { if (k === this.UNPACK_PREMULTIPLY_ALPHA_WEBGL) this.soft = v; }
  texImage2D(...a) {
    if (a.length > 6) { this.put('s', a[3], a[4]); return; }
    const src = a[5]; let n = this.sent.get(src); if (!n) { n = ++this.n; this.sent.set(src, n); this.fresh.push([n, src]); } this.put('i', n, this.soft ? 1 : 0);
  }
  // programs: what a program can be told is read from its own text
  createShader() { return {}; } shaderSource(s, text) { s.text = text; } compileShader() {} deleteShader() {} getShaderParameter() { return true; } getShaderInfoLog() { return ''; }
  createProgram() { return { id: ++this.n, texts: [], at: new Map(), fours: new Set() }; } attachShader(p, s) { p.texts.push(s.text); } deleteProgram(p) { this.put('D', p.id); if (this.prog === p) this.prog = null; } getProgramInfoLog() { return ''; }
  linkProgram(p) {
    const all = p.texts.join('\n').replace(/\/\*[^]*?\*\/|\/\/.*/g, ''); p.uniforms = [];
    for (const m of all.matchAll(/\buniform\s+(?:(?:highp|mediump|lowp)\s+)?(\w+)\s+([^;]+);/g)) for (const n of m[2].split(',')) for (const name of new Set([n.trim(), n.trim().replace(/\[\d+\]$/, '[0]')])) if (!p.uniforms.some((u) => u.name === name)) p.uniforms.push({ name, type: this[TYPES[m[1]]] }); // a row also under the name a real chip gives it
    this.put('P', p.id, ...p.texts.map((t) => withoutFours(t, p.fours)));
  }
  getProgramParameter(p, k) { return k === this.ACTIVE_UNIFORMS ? p.uniforms.length : true; } getActiveUniform(p, i) { return p.uniforms[i]; }
  getUniformLocation(p, name) {
    name = name.replace(/\[\d+\]$/, ''); let l = p.at.get(name);
    if (!l) { l = { id: ++this.n, was: undefined }; p.at.set(name, l); this.put('l', l.id, p.id, p.fours.has(name) ? name + '_f' : name); } return l;
  }
  useProgram(p) { if (this.prog !== p) this.put('U', p.id); this.prog = p; }
  tell(op, l, ...v) { if (!l) return; const is = JSON.stringify(v); if (l.was === is) return; l.was = is; this.put(op, l.id, ...v); }
  uniform1f(l, x) { this.tell('1f', l, near(x)); } uniform2f(l, x, y) { this.tell('2f', l, near(x), near(y)); } uniform1i(l, x) { this.tell('1i', l, Math.trunc(Number(x)) || 0); }
  uniform1fv(l, v) { this.tell('fv', l, Array.from(v, near)); } uniform3fv(l, v) { this.tell('3v', l, Array.from(v, near)); } uniformMatrix3fv(l, _, v) { this.tell('m3', l, Array.from(v, near)); }
  uniform4fv(l, v) { this.tell('fv', l, Array.from(v, near)); }
  // drawing
  bindVertexArray() {} createVertexArray() { return null; }
  viewport(...a) { this.put('V', ...a.map(Math.trunc)); } drawArrays() { this.put('d'); } clearColor(...a) { this.put('c', ...a); } clear() { this.put('C'); } enable(k) { this.put('e', k); } disable(k) { this.put('E', k); }
  scissor(...a) { this.put('x', ...a.map(Math.trunc)); } blendColor(...a) { this.put('y', ...a); } blendFunc(a, b) { this.put('z', a, b); } flush() { this.put('g'); }
  getError() { return 0; } isContextLost() { return false; } getExtension() { return null; }
}

/* o: { keys, between, fps, smooth, breath, vr, mark (the kind of headset movie, written into the file by Syn++ 0.3.1 and later), W, H, effort, scale, format, bitrate, name, picture (the background's own: { canvas, avg } or null),
        most (the largest picture the PC's chip can hold), signal, onProgress(text, share) }
   Sends all there is to know and comes back; the PC then does the rest by itself, also if the page is closed. */
export async function send(o) {
  const { W, H, fps, signal } = o, movie = prepare(o.keys), frames = framesIn(o.keys.length, o.between), stop = () => { if (signal.aborted) throw new DOMException('Stopped', 'AbortError'); };
  const tape = new Tape(o.most || 8192), engine = new Engine({ width: W, height: H, addEventListener() {}, getContext: () => tape });
  if (o.picture) engine.picture(o.picture.canvas, o.picture.avg);
  const { id } = await call('/job', { method: 'POST', signal, body: JSON.stringify({ w: W, h: H, fps, frames, format: o.format, bitrate: o.bitrate, name: o.name, vr: o.mark || '', rate: 0, clips: {} }) }), job = '/job/' + id;
  try {
    let batch = [], size = 0, began = false;
    const post = async (end) => { await call(job + '/frames' + (end ? '?end=1' : ''), { method: 'POST', signal, body: `{"readers":[],"frames":[${batch.join()}]}` }); batch = []; size = 0; };
    for (let f = 0; f < frames; f += 1) {
      const m = breathed(at(movie, f / o.between, o.smooth), f / fps, o.breath); let ok = false;
      for (let tries = 0; tries < 50 && !ok; tries += 1) ok = engine.film({ ...m, time: f / fps }, o.effort, o.scale, false, o.vr ? { ...o.vr, far: pose(m.f).D } : null);
      if (!ok) throw new Error('One of the shapes could not be written down for Syn++');
      const [steps, fresh] = tape.take(), text = JSON.stringify(steps); batch.push(text); size += text.length;
      for (const [n, c] of fresh) { const g = c.getContext ? c : new OffscreenCanvas(c.width, c.height), x = g.getContext('2d'); if (g !== c) x.drawImage(c, 0, 0); await call(`${job}/image?n=${n}&w=${c.width}&h=${c.height}`, { method: 'PUT', body: x.getImageData(0, 0, c.width, c.height).data, signal }); }
      if (!began || size > 2e6 || batch.length >= 120) { began = true; stop(); await post(); o.onProgress('Telling the PC what to draw', f / frames); await new Promise((r) => setTimeout(r, 0)); }
    }
    await post(true);
  } catch (err) {
    const s = await call(job).catch(() => null); drop(id); if (s && s.error && err.name !== 'AbortError') throw new Error(s.error); throw err; // if the PC gave up in the middle, its own reason says more
  }
  return { id, frames, fps, W, H };
}
