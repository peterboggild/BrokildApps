/* Makes the picture a recipe describes, on the graphics chip. The preview and the finished file come from this same code at
   different sizes. Sheets hold 16-bit numbers where the device can, so that many steps after each other leave no bands in dark
   skies and vignettes; the last step to 8 bits adds a little noise for the same reason. */
import { HEAD, gone } from '../syn/js/effects.js';
import { TOOLHEAD } from './tools.js';
import { defOf, chain, affine, outSize, srcToOut } from './recipe.js';

const VERT = `#version 300 es
out vec2 uv; void main(){ vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2); uv=p; gl_Position=vec4(p*2.-1.,0.,1.); }`;

/* The photo as it came, cropped and turned onto a sheet. Made larger or kept its size, each point is weighed from sixteen
   around it (Catmull-Rom); made smaller, from blurred copies, four to a point. */
const GEO = HEAD + `uniform sampler2D src; uniform vec2 c0,ax,ay,ssize,sx,sy; uniform float down;
vec3 crom(vec2 p){ vec2 sp=p*ssize,tp=floor(sp-.5)+.5,f=sp-tp,w0=f*(-.5+f*(1.-.5*f)),w1=1.+f*f*(-2.5+1.5*f),w2=f*(.5+f*(2.-1.5*f)),w3=f*f*(-.5+.5*f),w12=w1+w2,o12=w2/w12,t0=(tp-1.)/ssize,t3=(tp+2.)/ssize,t12=(tp+o12)/ssize; vec3 r=vec3(0.);
  r+=textureLod(src,vec2(t0.x,t0.y),0.).rgb*w0.x*w0.y; r+=textureLod(src,vec2(t12.x,t0.y),0.).rgb*w12.x*w0.y; r+=textureLod(src,vec2(t3.x,t0.y),0.).rgb*w3.x*w0.y;
  r+=textureLod(src,vec2(t0.x,t12.y),0.).rgb*w0.x*w12.y; r+=textureLod(src,vec2(t12.x,t12.y),0.).rgb*w12.x*w12.y; r+=textureLod(src,vec2(t3.x,t12.y),0.).rgb*w3.x*w12.y;
  r+=textureLod(src,vec2(t0.x,t3.y),0.).rgb*w0.x*w3.y; r+=textureLod(src,vec2(t12.x,t3.y),0.).rgb*w12.x*w3.y; r+=textureLod(src,vec2(t3.x,t3.y),0.).rgb*w3.x*w3.y; return r; }
void main(){ vec2 p=c0+ax*(uv.x-.5)+ay*(uv.y-.5); vec3 c;
  if(down>1.2){ float lod=max(0.,log2(down)-1.); c=(textureLod(src,p+sx+sy,lod).rgb+textureLod(src,p-sx+sy,lod).rgb+textureLod(src,p+sx-sy,lod).rgb+textureLod(src,p-sx-sy,lod).rgb)*.25; }
  else c=crom(p);
  o=vec4(clamp(c,0.,1.),1.); }`;
const CLAMP = HEAD + 'uniform sampler2D src; void main(){ o=vec4(clamp(texture(src,uv).rgb,0.,1.),1.); }';
const COPY = HEAD + 'uniform sampler2D src; void main(){ o=vec4(texture(src,uv).rgb,1.); }';
const noise = '(rnd(ivec3(ivec2(gl_FragCoord.xy),7))+rnd(ivec3(ivec2(gl_FragCoord.xy),8))-1.)/255.';
const OUT8 = HEAD + `uniform sampler2D src; uniform float dither; void main(){ o=vec4(clamp(texture(src,uv).rgb,0.,1.)+dither*${noise},1.); }`;
/* Onto the screen: a part of the sheet, the photo as it was to the left of a line, and where it is burnt out or blocked up. */
const SHOW = HEAD + `uniform sampler2D a,b; uniform vec2 at,span,cs; uniform float split,warn,hasb;
void main(){ vec2 p=(uv-.5)*span+at; if(any(lessThan(p,vec2(0.)))||any(greaterThan(p,vec2(1.)))){ o=vec4(.05,.05,.055,1.); return; }
  vec3 c=texture(a,p).rgb; if(hasb>.5&&uv.x<split) c=texture(b,p).rgb; c=clamp(c,0.,1.);
  if(warn>.5){ if(min(c.r,min(c.g,c.b))>=.996) c=vec3(1.,0.,0.); else if(max(c.r,max(c.g,c.b))<=.004) c=vec3(0.,.35,1.); }
  c+=${noise}; if(hasb>.5&&split>0.&&split<1.&&abs(uv.x-split)*cs.x<1.) c=vec3(1.); o=vec4(c,1.); }`;

/* Syn's filters read the picture a little softened, by a reach set in parts of the picture: right for video, but on a large photo it
   wipes out what the camera saw. Here that reach is held to about a pixel, unless the filter is asked to be as soft as on film. */
const SOFT = 'vec3 soft(vec2 p,float r){ vec2 d=r*unit/size;', SHARP = 'vec3 soft(vec2 p,float r){ vec2 d=r*fine_*unit/size;';
/* The same for their grain: sized for a video picture, it comes out as blocks ten pixels wide on a large photo. Here it is kept to two or three pixels. */
const GRAIN = 'float grains(vec2 uv,int fr){ vec2 p=uv*size/unit*520.;', FINER = 'float grains(vec2 uv,int fr){ vec2 p=uv*size/unit*520.*grainy_;';
export const softens = (def) => def.kind !== 'tool' && typeof def.glsl === 'string' && def.glsl.includes(SOFT);
function source(def) {
  const own = [...Object.keys(def.params || {}), ...Object.keys(def.go || {})].map((k) => `uniform float ${k};`).join('');
  const common = `uniform vec2 size; uniform float time,pulse,drive,strength,unit; ${own}\nuniform sampler2D src; vec3 S(vec2 p){return texture(src,p).rgb;}\n`;
  if (def.kind === 'tool') return HEAD + common + TOOLHEAD + (def.extra || '') + '\n' + def.glsl + '\nvoid main(){ o=vec4(mix(S(uv),clamp(effect(uv),0.,8.),strength),1.); }';
  return HEAD + common + 'uniform float fine_,grainy_;\n' + def.glsl.split(SOFT).join(SHARP).split(GRAIN).join(FINER) + '\nvoid main(){ o=vec4(mix(S(uv),clamp(effect(uv),0.,1.),strength),1.); }';
}
const beforeSource = (def, text) => HEAD + Object.keys(def.params).map((k) => `uniform float ${k};`).join('') + 'uniform sampler2D src;' + text;

export class Engine {
  constructor(canvas) {
    this.canvas = canvas; this.lost = false; this.src = null; this.sent = new Map();
    canvas.addEventListener('webglcontextlost', (e) => { e.preventDefault(); this.lost = true; });
    canvas.addEventListener('webglcontextrestored', () => { this.init(); this.lost = false; if (this.onrestore) this.onrestore(); });
    this.init();
  }

  init() {
    const gl = this.gl = this.gl || this.canvas.getContext('webgl2', { alpha: false, antialias: false, depth: false, stencil: false, powerPreference: 'high-performance' });
    if (!gl) throw new Error('This browser has no WebGL2, which Bandphoto needs.');
    gl.bindVertexArray(gl.createVertexArray());
    this.deep = !!(gl.getExtension('EXT_color_buffer_float') || gl.getExtension('EXT_color_buffer_half_float'));
    this.max = gl.getParameter(gl.MAX_TEXTURE_SIZE);
    this.progs = {}; this.pool = []; this.pics = new Map(); this.tables = new Map(); this.src = null;
    this.blank = this.texture(); gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, 1, 1, 0, gl.RGBA, gl.UNSIGNED_BYTE, new Uint8Array([128, 128, 128, 255]));
    for (const [key, pic] of this.sent) this.setPicture(key, pic);
  }

  program(name, make) {
    if (this.progs[name]) return this.progs[name];
    const gl = this.gl, p = gl.createProgram();
    for (const [type, src] of [[gl.VERTEX_SHADER, VERT], [gl.FRAGMENT_SHADER, make()]]) {
      const s = gl.createShader(type); gl.shaderSource(s, src); gl.compileShader(s); gl.attachShader(p, s);
      if (!gl.getShaderParameter(s, gl.COMPILE_STATUS) && !gl.isContextLost()) throw new Error(`${name} did not compile: ${gl.getShaderInfoLog(s)}`);
      gl.deleteShader(s);
    }
    gl.linkProgram(p);
    const u = [];
    for (let i = 0, n = gl.getProgramParameter(p, gl.ACTIVE_UNIFORMS) || 0; i < n; i += 1) { const x = gl.getActiveUniform(p, i); u.push({ name: x.name.replace(/\[0\]$/, ''), loc: gl.getUniformLocation(p, x.name), type: x.type, n: x.size }); }
    return (this.progs[name] = { p, u });
  }

  texture() {
    const gl = this.gl, t = gl.createTexture();
    gl.bindTexture(gl.TEXTURE_2D, t);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.LINEAR); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.LINEAR);
    return t;
  }
  mips(tex, on) { const gl = this.gl; gl.bindTexture(gl.TEXTURE_2D, tex); if (on) gl.generateMipmap(gl.TEXTURE_2D); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, on ? gl.LINEAR_MIPMAP_LINEAR : gl.LINEAR); }

  /* A sheet to draw on, reused. eight: 8 bits a colour (for reading back), else 16 where the device can. */
  take(w, h, eight = false) {
    const deep = this.deep && !eight;
    let t = this.pool.find((x) => !x.busy && x.w === w && x.h === h && x.deep === deep);
    if (!t) {
      const gl = this.gl;
      t = { tex: this.texture(), fb: gl.createFramebuffer(), w, h, deep };
      if (deep) gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA16F, w, h, 0, gl.RGBA, gl.HALF_FLOAT, null); else gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA8, w, h, 0, gl.RGBA, gl.UNSIGNED_BYTE, null);
      gl.bindFramebuffer(gl.FRAMEBUFFER, t.fb); gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, gl.TEXTURE_2D, t.tex, 0);
      this.pool.push(t);
    }
    t.busy = true; return t;
  }
  give(t) { if (t) t.busy = false; }
  /* Let go of every sheet nobody holds: large ones would otherwise lie about after a finished picture was made. */
  sweep(keepSmall = true) {
    const gl = this.gl;
    this.pool = this.pool.filter((t) => { if (t.busy || (keepSmall && t.w * t.h <= 600 * 600)) return true; gl.deleteTexture(t.tex); gl.deleteFramebuffer(t.fb); return false; });
  }

  /* The photo. pic: a canvas or a decoded picture, its own way up. */
  setSource(pic, w, h) {
    const gl = this.gl; if (this.src) gl.deleteTexture(this.src.tex);
    const tex = this.texture(); gl.pixelStorei(gl.UNPACK_FLIP_Y_WEBGL, true); gl.pixelStorei(gl.UNPACK_PREMULTIPLY_ALPHA_WEBGL, false);
    gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA8, gl.RGBA, gl.UNSIGNED_BYTE, pic); gl.pixelStorei(gl.UNPACK_FLIP_Y_WEBGL, false);
    this.mips(tex, true); this.src = { tex, w, h };
  }
  /* A part of it changed (retouching). */
  patchSource(data, x, y, mip = true) {
    const gl = this.gl, s = this.src; if (!s) return;
    gl.bindTexture(gl.TEXTURE_2D, s.tex); gl.pixelStorei(gl.UNPACK_FLIP_Y_WEBGL, true);
    gl.texSubImage2D(gl.TEXTURE_2D, 0, x, s.h - y - data.height, gl.RGBA, gl.UNSIGNED_BYTE, data); gl.pixelStorei(gl.UNPACK_FLIP_Y_WEBGL, false);
    if (mip) gl.generateMipmap(gl.TEXTURE_2D);
  }

  /* Other pictures a tool reads: the painted light, a logo, a texture. Kept by a name the recipe holds. */
  setPicture(key, pic) {
    const gl = this.gl, old = this.pics.get(key); if (old) gl.deleteTexture(old.tex);
    if (!pic) { this.pics.delete(key); this.sent.delete(key); return; }
    if (typeof ImageBitmap !== 'undefined' && pic instanceof ImageBitmap) { const c = document.createElement('canvas'); c.width = pic.width; c.height = pic.height; c.getContext('2d').drawImage(pic, 0, 0); pic = c; } // a decoded picture is not turned over when it is sent to the chip, a canvas is
    const tex = this.texture(); gl.pixelStorei(gl.UNPACK_FLIP_Y_WEBGL, true); gl.pixelStorei(gl.UNPACK_PREMULTIPLY_ALPHA_WEBGL, false);
    gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA8, gl.RGBA, gl.UNSIGNED_BYTE, pic); gl.pixelStorei(gl.UNPACK_FLIP_Y_WEBGL, false);
    this.mips(tex, true); const t = { tex, w: pic.width, h: pic.height }; this.pics.set(key, t); this.sent.set(key, pic);
    if (this.sent.size > 12) { const first = [...this.sent.keys()].find((k) => k !== key && k.startsWith('data:')); if (first) this.setPicture(first, null); }
  }
  /* Asked for by a tool. A painted picture that is only a data address is read first, and the picture drawn again when it is there. */
  picture(key) {
    if (!key) return null; const t = this.pics.get(key); if (t) return t;
    if (typeof key === 'string' && key.startsWith('data:') && !this.reading?.has(key)) {
      (this.reading ||= new Set()).add(key);
      const img = new Image(); img.onload = () => { this.reading.delete(key); if (!this.lost) { this.setPicture(key, img); if (this.onready) this.onready(); } }; img.onerror = () => this.reading.delete(key); img.src = key;
    }
    return null;
  }
  /* A row of 1024 numbers a tool reads (a curve). */
  table(name, key, make) {
    const gl = this.gl; let t = this.tables.get(name);
    if (t && t.key === key) return t.tex;
    if (!t) { t = { tex: this.texture() }; this.tables.set(name, t); }
    gl.bindTexture(gl.TEXTURE_2D, t.tex); gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA16F, 1024, 1, 0, gl.RGBA, gl.FLOAT, make()); t.key = key;
    return t.tex;
  }

  pass(prog, target, uniforms, view) {
    const gl = this.gl, { p, u } = prog;
    gl.useProgram(p);
    let unit = 0;
    for (const { name, loc, type, n } of u) {
      const v = uniforms[name];
      if (type === gl.SAMPLER_2D) { gl.activeTexture(gl.TEXTURE0 + unit); gl.bindTexture(gl.TEXTURE_2D, (v && v.tex) || v || this.blank); gl.uniform1i(loc, unit); unit += 1; }
      else if (type === gl.FLOAT_VEC2) { if (n > 1) gl.uniform2fv(loc, new Float32Array(v)); else gl.uniform2f(loc, v ? v[0] : 0, v ? v[1] : 0); }
      else if (type === gl.FLOAT_VEC4) gl.uniform4fv(loc, new Float32Array(v || n * 4));
      else if (type === gl.FLOAT_VEC3) gl.uniform3fv(loc, new Float32Array(v || n * 3));
      else if (type === gl.INT) gl.uniform1i(loc, v || 0);
      else if (n > 1) gl.uniform1fv(loc, new Float32Array(v || n));
      else gl.uniform1f(loc, v || 0);
    }
    gl.activeTexture(gl.TEXTURE0);
    gl.bindFramebuffer(gl.FRAMEBUFFER, target ? target.fb : null);
    if (view) gl.viewport(...view); else gl.viewport(0, 0, target ? target.w : this.canvas.width, target ? target.h : this.canvas.height);
    gl.drawArrays(gl.TRIANGLES, 0, 3);
  }

  /* One tool, filter or FX put on a sheet; gives a new sheet and frees the old. */
  run(e, from, ctx) {
    const def = defOf(e.id), { w, h } = from, unit = Math.min(w, h), out = this.take(w, h), time = 3.1 + (e.t || 0) * 7.3, tapes = [];
    const u = { ...e.p, src: from.tex, size: [w, h], unit, time, pulse: 0, drive: 1, strength: e.strength ?? 1, px: ctx.px, fine_: (e.soft || 0) + (1 - (e.soft || 0)) * Math.min(1, 600 / unit), grainy_: (e.soft || 0) + (1 - (e.soft || 0)) * Math.max(1, unit / 1300) };
    if (def.go) Object.assign(u, gone(e, time));
    if (def.feed) def.feed(e, u, ctx);
    if (def.mips) this.mips(from.tex, true);
    if (def.before) {
      const k = Math.min(def.lines || 480, def.most ? unit * def.most : Infinity) / unit; u.tape = [Math.round(w * k), Math.round(h * k)];
      [].concat(def.before).forEach((text, i) => { const t = this.take(...u.tape); this.pass(this.program(`${e.id} before${i || ''}`, () => beforeSource(def, text)), t, u); tapes.push(t); u.tex = u['t' + i] = t.tex; });
    }
    this.pass(this.program(e.id, () => source(def)), out, u);
    if (def.mips) this.mips(from.tex, false);
    for (const t of tapes) this.give(t);
    this.give(from);
    return out;
  }

  /* The whole recipe at W by H. o.plain: only the crop (the photo as it was); o.only: just these stages. The sheet is the caller's to give back. */
  render(R, W, H, o = {}) {
    const s = this.src, [ow, oh] = outSize(R.geo, s.w, s.h), geo = affine(R.geo, s.w, s.h), px = W / ow, unit = Math.min(W, H);
    let pic = this.take(W, H);
    this.pass(this.program('geo', () => GEO), pic, { src: s.tex, ...geo, ssize: [s.w, s.h], down: 1 / px, sx: [geo.ax[0] / W * 0.25, geo.ax[1] / W * 0.25], sy: [geo.ay[0] / H * 0.25, geo.ay[1] / H * 0.25] });
    if (o.plain) return pic;
    const ctx = { px, geo, engine: this, W, H, toUnit: (xn, yn) => { const [u, v] = srcToOut(R.geo, s.w, s.h, xn, yn); return [u * W / unit, (1 - v) * H / unit]; }, len: (r) => r * Math.min(s.w, s.h) / Math.min(ow, oh) };
    let open = false;
    for (const e of chain(R)) {
      const tool = defOf(e.id).kind === 'tool';
      if (!tool && open) { const c = this.take(W, H); this.pass(this.program('clamp', () => CLAMP), c, { src: pic.tex }); this.give(pic); pic = c; open = false; }
      pic = this.run(e, pic, ctx); if (tool) open = true;
    }
    return pic;
  }

  /* The sheet on the screen. view: { at: middle shown (0..1, y up), span: how much of the sheet the canvas covers }, before: a sheet to the left of split. */
  show(sheet, view, o = {}) {
    const gl = this.gl, big = sheet.w * view.span[0] / this.canvas.width;
    gl.bindTexture(gl.TEXTURE_2D, sheet.tex); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, big < 0.5 ? gl.NEAREST : gl.LINEAR);
    if (o.before) { gl.bindTexture(gl.TEXTURE_2D, o.before.tex); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, big < 0.5 ? gl.NEAREST : gl.LINEAR); }
    this.pass(this.program('show', () => SHOW), null, { a: sheet.tex, b: o.before ? o.before.tex : sheet.tex, hasb: o.before ? 1 : 0, split: o.split ?? 1, warn: o.warn ? 1 : 0, at: view.at, span: view.span, cs: [this.canvas.width, this.canvas.height] });
    gl.bindTexture(gl.TEXTURE_2D, sheet.tex); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.LINEAR);
  }

  /* A sheet as 8-bit numbers, w by h, top row first. */
  pixels(sheet, w, h, dither = 0) {
    const gl = this.gl, small = this.take(w, h, true); this.mips(sheet.tex, true);
    this.pass(this.program('out8', () => OUT8), small, { src: sheet.tex, dither }); this.mips(sheet.tex, false);
    const px = new Uint8ClampedArray(w * h * 4), out = new Uint8ClampedArray(w * h * 4);
    gl.bindFramebuffer(gl.FRAMEBUFFER, small.fb); gl.readPixels(0, 0, w, h, gl.RGBA, gl.UNSIGNED_BYTE, px); this.give(small);
    for (let y = 0; y < h; y += 1) out.set(px.subarray((h - 1 - y) * w * 4, (h - y) * w * 4), y * w * 4);
    return out;
  }

  /* The finished picture, a band of rows at a time so that a large one need not lie in memory twice.
     rows(y, n, data): n rows from row y downwards, 8-bit RGBA or (deep) floats. Gives false when the device gave up. */
  async finish(R, W, H, deep, rows, progress = () => {}) {
    const gl = this.gl; this.sweep(false);
    let sheet = this.render(R, W, H);
    if (!deep || !this.deep) { const s8 = this.take(W, H, true); this.pass(this.program('out8', () => OUT8), s8, { src: sheet.tex, dither: 1 }); this.give(sheet); sheet = s8; }
    const float = sheet.deep, band = Math.max(16, Math.floor(8e6 / W)), buf = float ? new Float32Array(W * band * 4) : new Uint8Array(W * band * 4);
    for (let y = 0; y < H; y += band) {
      const n = Math.min(band, H - y);
      gl.bindFramebuffer(gl.FRAMEBUFFER, sheet.fb); gl.readPixels(0, H - y - n, W, n, gl.RGBA, float ? gl.FLOAT : gl.UNSIGNED_BYTE, buf);
      if (gl.getError() !== gl.NO_ERROR || this.lost) { this.give(sheet); this.sweep(false); return false; }
      rows(y, n, buf, float); progress((y + n) / H);
      await new Promise((r) => setTimeout(r));
    }
    this.give(sheet); this.sweep(false);
    return true;
  }
}
