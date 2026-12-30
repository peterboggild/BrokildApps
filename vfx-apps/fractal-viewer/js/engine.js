/* Draws the fractal and everything worn over it, with Syn's own shaders and effects. */
import { Compositor } from '../syn/js/compositor.js';
import { fractalFrame, EFFORT, shaderOf, tell, UNIFORMS, kindOf } from '../syn/js/fractal.js';
import { chain, finishing, HEAD } from '../syn/js/effects.js';
import { withSky, skyOf, litBy, tellSky, SKY_UNIFORMS } from './sky.js';

UNIFORMS.push(...SKY_UNIFORMS.filter((n) => !UNIFORMS.includes(n))); // every fractal program is asked for the sky's places too
const SKY_UNIT = 7;

/* Syn writes a fractal upside down, as pictures from a file are; this turns it upright. */
const FLIP = HEAD + 'uniform sampler2D src; void main(){ o=vec4(texture(src,vec2(uv.x,1.-uv.y)).rgb,1.); }';
const VERT = `#version 300 es
out vec2 uv; void main(){ vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2); uv=p; gl_Position=vec4(p*2.-1.,0.,1.); }`;
/* Every fractal shader also gets a way to tell how far off the shape is at one point, as a colour. */
const AT = 'if(!hit&&t<uMaxDist&&d<pix*t*12.0) hit=true;', RES = 'uniform vec2 uRes,uJitter,uFrom;';
const probing = (src) => (src.includes('uProbe') || src.split(AT).length !== 2 || src.split(RES).length !== 2 ? src : src.replace(RES, 'uniform int uProbe; ' + RES)
  .replace(AT, AT + '\n  if(uProbe==1){ float v=hit?clamp(t/uMaxDist,0.0,0.998):0.9999; vec3 e=fract(v*vec3(1.0,255.0,65025.0)); e.xy-=e.yz/255.0; o=vec4(e,1.0); return; }'));
const pause = (ms = 0) => new Promise((r) => setTimeout(r, ms));
const TILE = 224;
/* Points that fill a square evenly, however many are taken. */
const halton = (i, b) => { let f = 1, r = 0; for (; i > 0; i = Math.floor(i / b)) { f /= b; r += f * (i % b); } return r; };
const disc = (a, b) => { const r = Math.sqrt(a), t = 2 * Math.PI * b; return [r * Math.cos(t), r * Math.sin(t)]; };
const TO_LIGHT = Float32Array.from({ length: 256 }, (_, i) => { const c = i / 255; return c <= 0.04045 ? c / 12.92 : ((c + 0.055) / 1.055) ** 2.4; });
const fromLight = (c) => (c <= 0.0031308 ? c * 12.92 : 1.055 * c ** (1 / 2.4) - 0.055);

export class Engine {
  constructor(canvas) {
    this.canvas = canvas; this.comp = new Compositor(canvas); this.sheet = null; this.is = ''; this.shot = null; this.spot = new Uint8Array(4);
    const gl = this.comp.gl, was = gl.shaderSource.bind(gl); gl.shaderSource = (x, src) => was(x, probing(this.skyOff ? src : withSky(src))); this.small(); this.pic = null; this.skyTex = null; this.none = null; this.skyIs = 0; this.told = null;
    this.comp.onrestore = () => { this.sheet = null; this.is = ''; };
  }
  get gone() { return this.comp.lost || this.comp.gl.isContextLost(); }
  /* The picture for the background, as a canvas (null: none). avg: its colour on the whole, as light. */
  picture(canvas, avg = [0, 0, 0]) {
    const gl = this.comp.gl; if (this.skyTex && gl.isTexture(this.skyTex)) gl.deleteTexture(this.skyTex);
    this.skyTex = null; this.pic = canvas ? { canvas, aspect: canvas.width / canvas.height, avg } : null; this.skyIs += 1; this.is = '';
  }
  sky(bg) { return this.skyOff ? null : skyOf(bg, this.pic); }
  /* Should a phone refuse the fractal's shader with the sky in it, the shaders are made again without: true when that was done now. */
  dropSky() {
    if (this.skyOff) return false; const c = this.comp, gl = c.gl;
    this.skyOff = true; for (const s of c.shapes.values()) gl.deleteProgram(s.p); c.shapes.clear(); if (this.fine) { gl.deleteProgram(this.fine.p); this.fine = null; } this.is = ''; return true;
  }
  /* The sky's picture where the fractal's shader looks for it. Something is always there, or the shader would read the sheet it draws on. */
  bindSky() {
    const c = this.comp, gl = c.gl;
    if (this.pic && !(this.skyTex && gl.isTexture(this.skyTex))) { this.skyTex = c.texture(); gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, gl.RGBA, gl.UNSIGNED_BYTE, this.pic.canvas); }
    if (!(this.none && gl.isTexture(this.none))) { this.none = c.texture(); gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, 1, 1, 0, gl.RGBA, gl.UNSIGNED_BYTE, new Uint8Array([0, 0, 0, 255])); }
    gl.activeTexture(gl.TEXTURE0 + SKY_UNIT); gl.bindTexture(gl.TEXTURE_2D, (this.pic && this.skyTex) || this.none); gl.activeTexture(gl.TEXTURE0);
  }
  /* Tell one fractal program what is behind the fractal. s: { p, u } */
  tellSky(s, sky) { const gl = this.comp.gl; this.bindSky(); gl.useProgram(s.p); tellSky(gl, s.u, sky, SKY_UNIT); this.told = sky; }
  /* How far it is to the shape straight ahead, in the shape's own measure: 0 when the eye is inside it, Infinity when nothing is there,
     null when it cannot be told. inside: the same all round the middle, not only at one point. */
  ahead() {
    const c = this.comp, gl = c.gl, shot = this.shot, s = shot && !this.gone && c.shape(shot.shape); if (!s) return null;
    s.probe ??= gl.getUniformLocation(s.p, 'uProbe'); if (!s.probe) return null; this.bindSky();
    const g = shot.gpu, t = c.take(2, 2), W = this.canvas.width, H = this.canvas.height, high = Math.min(H, W * 1.35), px = this.spot, far = [];
    gl.useProgram(s.p); gl.bindFramebuffer(gl.FRAMEBUFFER, t.fb); gl.viewport(0, 0, 1, 1);
    tell(gl, s.u, { ...shot, clear: false }, EFFORT.still, false); gl.uniform2f(s.u.uRes, W, H); gl.uniform2f(s.u.uJitter, 0, 0); gl.uniform1i(s.probe, 1);
    for (const [x, y] of [[0, 0], [0.5, 0.4], [-0.5, 0.4], [0.5, -0.4], [-0.5, -0.4]]) {
      gl.uniform2f(s.u.uFrom, 0.5 - (0.5 * W + x * 0.5 * high), 0.5 - (H - (0.5 * H + y * 0.5 * high))); gl.drawArrays(gl.TRIANGLES, 0, 3); gl.readPixels(0, 0, 1, 1, gl.RGBA, gl.UNSIGNED_BYTE, px);
      const v = px[0] / 255 + px[1] / 65025 + px[2] / 16581375; far.push(v < 0.9985 ? v * g.maxDist : Infinity);
    }
    gl.uniform1i(s.probe, 0); c.give(t);
    return { way: far[0], inside: far.every((v) => v < 0.002 * g.size), size: g.size };
  }
  /* How far it is from the eye to the shape, each of several ways. Infinity where nothing is, null when it cannot be told. */
  probe(shot, dirs) {
    const c = this.comp, gl = c.gl, s = !this.gone && c.shape(shot.shape); if (!s) return null;
    s.probe ??= gl.getUniformLocation(s.p, 'uProbe'); if (!s.probe) return null; this.bindSky();
    const n = dirs.length, t = c.take(8, 1), px = new Uint8Array(n * 4), g = shot.gpu;
    gl.useProgram(s.p); gl.bindFramebuffer(gl.FRAMEBUFFER, t.fb);
    tell(gl, s.u, { ...shot, clear: false }, EFFORT.still, false); gl.uniform2f(s.u.uRes, 800, 800); gl.uniform2f(s.u.uJitter, 0, 0); gl.uniform1i(s.probe, 1);
    dirs.forEach((d, i) => { gl.viewport(i, 0, 1, 1); gl.uniform3fv(s.u.uCamFwd, d); gl.uniform2f(s.u.uFrom, i + 0.5 - 400, 0.5 - 400); gl.drawArrays(gl.TRIANGLES, 0, 3); });
    gl.readPixels(0, 0, n, 1, gl.RGBA, gl.UNSIGNED_BYTE, px); gl.uniform1i(s.probe, 0); c.give(t);
    return dirs.map((_, i) => { const v = px[4 * i] / 255 + px[4 * i + 1] / 65025 + px[4 * i + 2] / 16581375; return v < 0.9985 ? v * g.maxDist : Infinity; });
  }
  /* Whether there is nothing but one dark colour on the screen. */
  blank(pic) {
    const c = this.comp, gl = c.gl, t = c.take(24, 24), px = new Uint8Array(24 * 24 * 4); let m = 0, q = 0;
    c.copy(pic.tex, t); gl.bindFramebuffer(gl.FRAMEBUFFER, t.fb); gl.readPixels(0, 0, 24, 24, gl.RGBA, gl.UNSIGNED_BYTE, px); c.give(t);
    for (let i = 0; i < px.length; i += 4) { const v = (px[i] + px[i + 1] + px[i + 2]) / 3; m += v / 576; q += v * v / 576; }
    return m < 10 && Math.sqrt(Math.max(0, q - m * m)) < 3;
  }
  /* Pictures kept for the Echo effects are kept no larger than about a million points: a phone has room for that. */
  small() {
    const c = this.comp, echoes = c.echoes.bind(c);
    c.echoes = (def, u, key, from, time, kick) => {
      const { w, h } = from; let r = c.rings.get(key);
      if (r && (r.w !== w || r.h !== h || time < r.last - 1e-4 || time > r.last + 0.3)) { c.letGo(r); r = null; }
      if (!r) { const k = Math.min(1, Math.sqrt(1e6 / (w * h))); c.rings.set(key, { w, h, kw: Math.max(2, Math.round(w * k)), kh: Math.max(2, Math.round(h * k)), kept: [], stills: [], last: time - 0.05 }); }
      return echoes(def, u, key, from, time, kick);
    };
  }
  forget() { if (this.sheet) this.comp.give(this.sheet); this.sheet = null; this.is = ''; }
  /* f: the fractal; returns false while its shader is still being made (comp.onready tells when to come back).
     scale: how much smaller than the screen the fractal is worked out. */
  draw({ f, beats, x, look, finish, bg, time, effort, scale, check }) {
    const c = this.comp;
    if (this.gone) return false;
    c.sweep();
    const sky = this.sky(bg), shot = litBy(fractalFrame(f, { beats, x }), sky), e = EFFORT[effort];
    const W = this.canvas.width, H = this.canvas.height, w = Math.max(2, Math.round(W * scale)), h = Math.max(2, Math.round(H * scale));
    const is = JSON.stringify([shot, w, h, effort, sky, this.skyIs]);
    let traced = false;
    if (is !== this.is) {
      const s = c.shape(shot.shape);
      if (!s) return false;
      if (!this.sheet || this.sheet.w !== w || this.sheet.h !== h) { this.forget(); this.sheet = c.take(w, h); }
      this.tellSky(s, sky); c.trace(s, this.sheet, { ...shot, clear: false }, e);
      this.is = is; this.shot = shot; traced = true;
    }
    this.sheet.used = c.frame;
    let pic = c.take(W, H);
    c.pass(c.program('fv-flip', () => FLIP), pic, { src: this.sheet.tex });
    const none = () => 0, hear = Object.assign(() => 0, { bar: 2, id: 0 });
    pic = c.look(look, pic, time, none, 'all', time, hear);
    if (finishing(finish)) pic = c.look({ colour: finish, filter: null, fx: [], amount: 1 }, pic, time, none, 'finish', time, hear);
    c.copy(pic.tex, null);
    if (check) this.dark = this.blank(pic);
    c.give(pic);
    return traced ? 'traced' : true;
  }
  /* One picture of a movie on the canvas. m may hold a second fractal, g, that the first dissolves into. e: how hard to work; scale: how much
     finer than the canvas the fractal is worked out. false while a shader is being made. */
  film(m, e, scale) {
    const c = this.comp; if (this.gone) return false; c.sweep();
    const sky = this.sky(m.bg); let shots = [m.f, m.g].filter(Boolean).map((f) => ({ ...litBy(fractalFrame(f, m), sky), clear: false }));
    if (m.morph) { // one shape on the way to another: a single picture, with the measures of both
      const one = { ...litBy(fractalFrame(m.morph, m), sky), clear: false }, [a, b] = shots; one.gpu = { ...one.gpu }; for (const k of ['size', 'maxDist']) one.gpu[k] = a.gpu[k] + (b.gpu[k] - a.gpu[k]) * m.mix;
      if (c.shape(one.shape)) shots = [one]; else if (!c.shapes.get(one.shape)?.bad) return false; // where the phone cannot, they dissolve
    }
    const makers = shots.map((x) => c.shape(x.shape)); if (shots.some((x) => c.shapes.get(x.shape)?.bad)) throw new Error('shape'); if (makers.some((x) => !x)) return false;
    const W = this.canvas.width, H = this.canvas.height, lim = this.limits(), k = Math.min(scale, Math.max(1, Math.sqrt(lim.area / (W * H))), Math.max(1, lim.side / Math.max(W, H)));
    const pics = shots.map((shot, i) => { const t = c.take(Math.max(2, Math.round(W * k)), Math.max(2, Math.round(H * k))), pic = c.take(W, H); this.tellSky(makers[i], sky); c.trace(makers[i], t, shot, e); c.pass(c.program('fv-flip', () => FLIP), pic, { src: t.tex }); c.give(t); return pic; });
    let pic = pics[0];
    if (pics[1]) { pic = c.transition('crossfade', pics[0], pics[1], m.mix, m.time); c.give(pics[0]); c.give(pics[1]); }
    const none = () => 0, hear = Object.assign(() => 0, { bar: 2, id: 0 });
    pic = c.look(m.look, pic, m.time, none, 'movie', m.time, hear);
    if (finishing(m.finish)) pic = c.look({ colour: m.finish, filter: null, fx: [], amount: 1 }, pic, m.time, none, 'movie finish', m.time, hear);
    c.copy(pic.tex, null); c.give(pic); return true;
  }
  /* The large sheets of a render are not needed again. */
  letGo() { const c = this.comp, gl = c.gl; c.pool = c.pool.filter((t) => { if (t.busy) return true; gl.deleteTexture(t.tex); gl.deleteFramebuffer(t.fb); return false; }); }
  /* The shader of a shape for the finished picture: it may walk much further and look for shadow much longer than the one for the screen,
     and it can tell how far away the shape is at one point (for the focus). */
  async fineShader(kind) {
    const c = this.comp, gl = c.gl;
    if (this.fine && this.fine.kind === kind && gl.isProgram(this.fine.p)) return this.fine;
    if (this.fine) gl.deleteProgram(this.fine.p);
    let src = shaderOf(kind);
    const swap = (a, b) => { if (src.split(a).length !== 2) return false; src = src.replace(a, () => b); return true; };
    swap('for(int i=0;i<400;i++){', 'for(int i=0;i<2000;i++){');
    swap('for(int i=0;i<64;i++){ if(i>=uShadowSteps) break;', 'for(int i=0;i<256;i++){ if(i>=uShadowSteps) break;');
    src = probing(src); const probe = src.includes('uProbe');
    const p = gl.createProgram();
    for (const [type, text] of [[gl.VERTEX_SHADER, VERT], [gl.FRAGMENT_SHADER, src]]) { const x = gl.createShader(type); gl.shaderSource(x, text); gl.compileShader(x); gl.attachShader(p, x); gl.deleteShader(x); }
    gl.linkProgram(p);
    if (c.side) for (let n = 0; n < 1200 && !gl.isContextLost() && !gl.getProgramParameter(p, c.side.COMPLETION_STATUS_KHR); n += 1) await pause(50);
    if (!gl.getProgramParameter(p, gl.LINK_STATUS)) { const why = gl.isContextLost() ? 'lost' : 'shader: ' + gl.getProgramInfoLog(p); gl.deleteProgram(p); throw new Error(why); }
    const u = Object.fromEntries([...UNIFORMS, 'uProbe'].map((n) => [n, gl.getUniformLocation(p, n)]));
    return (this.fine = { kind, p, u, probe });
  }

  /* The finished picture, as a canvas of o.W x o.H. Every point is looked at o.samples times, each time through a slightly different place
     in the point, in the lens (o.blur) and in the sun (o.soft), and the answers are averaged as light. It is worked out a small tile at a
     time, so that no piece of work is long and the phone's memory holds little more than the picture itself.
     o: { W, H, samples, steps, shadow, rough, blur, soft, focus: [x, y] in the shader's own measure, shift, stop() }; progress(done 0..1, text) */
  async render(m, o, progress) {
    const c = this.comp, gl = c.gl, { W, H, samples } = o;
    const lost = () => { if (c.lost || gl.isContextLost()) throw new Error('lost'); if (o.stop()) throw new Error('stop'); };
    progress(0, 'Preparing the shape');
    const sky = this.sky(m.bg), shot = { ...litBy(fractalFrame(m.f, m), sky), clear: false }, g = shot.gpu, s = await this.fineShader(shot.shape), u = s.u;
    lost();
    const out = document.createElement('canvas'); out.width = W; out.height = H;
    const pen = out.getContext('2d'); if (!pen) throw new Error('big');
    const sheet = c.take(TILE, TILE), px = new Uint8Array(TILE * TILE * 4), sum = new Float32Array(TILE * TILE * 3);
    const set = () => { this.bindSky(); gl.useProgram(s.p); gl.bindFramebuffer(gl.FRAMEBUFFER, sheet.fb); gl.disable(gl.SCISSOR_TEST); gl.disable(gl.BLEND); };
    try {
      this.tellSky(s, sky); set(); tell(gl, u, shot, { steps: o.steps, shadow: o.shadow, rough: o.rough }, false); gl.uniform2f(u.uRes, W, H); gl.uniform2f(u.uJitter, 0, 0);
      // how far away is what should be sharp
      const high = Math.min(H, W * 1.35), add = (a, b, k) => a.map((v, i) => v + b[i] * k);
      let far = Math.max(1e-3, Math.hypot(...g.camPos));
      if (s.probe && o.blur > 0) {
        const seen = []; gl.viewport(0, 0, 1, 1); gl.uniform1i(u.uProbe, 1);
        for (const [dx, dy] of [[0, 0], [0.02, 0], [-0.02, 0], [0, 0.02], [0, -0.02]]) {
          const x = o.focus[0] + dx, y = o.focus[1] + dy;
          gl.uniform2f(u.uFrom, 0.5 - (0.5 * W + x * 0.5 * high), 0.5 - (H - (0.5 * H + y * 0.5 * high))); gl.drawArrays(gl.TRIANGLES, 0, 3); gl.readPixels(0, 0, 1, 1, gl.RGBA, gl.UNSIGNED_BYTE, px);
          const v = px[0] / 255 + px[1] / 65025 + px[2] / 16581375; if (v < 0.9985) seen.push(v * g.maxDist / Math.hypot(1, g.fovT * x, g.fovT * y));
        }
        if (seen.length) far = seen.sort((a, b) => a - b)[Math.floor(seen.length / 2)];
      }
      far *= 2 ** (o.shift || 0); gl.uniform1i(u.uProbe, 0);
      const lens = o.blur * 0.04 * far, cone = o.soft * 0.06;
      const sunX = (() => { const [x, y, z] = g.sunDir, n = Math.hypot(z, x) || 1; return Math.abs(y) > 0.999 ? [1, 0, 0] : [z / n, 0, -x / n]; })(), [a, b, d] = g.sunDir;
      const sunY = [b * sunX[2] - d * sunX[1], d * sunX[0] - a * sunX[2], a * sunX[1] - b * sunX[0]];
      const one = (n) => { // sample n: the same for every tile, so that each is one whole picture
        gl.uniform2f(u.uJitter, samples > 1 ? halton(n + 1, 2) - 0.5 : 0, samples > 1 ? halton(n + 1, 3) - 0.5 : 0);
        if (lens > 0) { const [x, y] = disc(halton(n + 1, 5), halton(n + 1, 7)), off = add(g.camRight.map((v) => v * x), g.camUp, y); gl.uniform3fv(u.uCamPos, add(g.camPos, off, lens)); gl.uniform3fv(u.uCamFwd, add(g.camFwd, off, -lens / far)); }
        if (cone > 0) { const [x, y] = disc(halton(n + 1, 11), halton(n + 1, 13)), v = add(add(g.sunDir, sunX, x * cone), sunY, y * cone), l = Math.hypot(...v); gl.uniform3fv(u.uSunDir, v.map((q) => q / l)); }
      };
      const cols = Math.ceil(W / TILE), rows = Math.ceil(H / TILE), all = cols * rows * samples, began = performance.now(); let done = 0, breath = began;
      for (let ty = 0; ty < H; ty += TILE) for (let tx = 0; tx < W; tx += TILE) {
        const w = Math.min(TILE, W - tx), h = Math.min(TILE, H - ty), n3 = w * h * 3; sum.fill(0, 0, n3);
        set(); gl.viewport(0, 0, w, h); gl.uniform2f(u.uFrom, -tx, -ty);
        for (let n = 0; n < samples; n += 1) {
          one(n); gl.drawArrays(gl.TRIANGLES, 0, 3); gl.readPixels(0, 0, w, h, gl.RGBA, gl.UNSIGNED_BYTE, px);
          for (let i = 0, j = 0; j < n3; i += 4, j += 3) { sum[j] += TO_LIGHT[px[i]]; sum[j + 1] += TO_LIGHT[px[i + 1]]; sum[j + 2] += TO_LIGHT[px[i + 2]]; }
          done += 1;
          if (performance.now() - breath > 60) { // let the screen and the Stop button have a turn
            const left = (performance.now() - began) / done * (all - done) / 1000;
            progress(done / all * 0.94, left > 90 ? `About ${Math.round(left / 60)} min left` : left > 5 ? `About ${Math.ceil(left / 5) * 5} s left` : 'Nearly there');
            await pause(); lost(); breath = performance.now(); set(); gl.viewport(0, 0, w, h);
          }
        }
        const img = pen.createImageData(w, h), q = img.data; let seed = (tx * 73856093) ^ (ty * 19349663);
        for (let i = 0, j = 0; j < n3; i += 4, j += 3) {
          seed = (Math.imul(seed, 1664525) + 1013904223) | 0; const noise = ((seed >>> 8) & 0xffff) / 65536 - 0.5; // hides the steps between 256 levels
          q[i] = fromLight(sum[j] / samples) * 255 + noise + 0.5; q[i + 1] = fromLight(sum[j + 1] / samples) * 255 + noise + 0.5; q[i + 2] = fromLight(sum[j + 2] / samples) * 255 + noise + 0.5; q[i + 3] = 255;
        }
        pen.putImageData(img, tx, ty);
      }
    } finally { c.give(sheet); gl.uniform1i(u.uProbe, 0); }
    lost();
    if (chain(m.look).length || finishing(m.finish)) { progress(0.95, 'Filters and effects'); await pause(30); await this.dress(out, pen, m, lost); }
    progress(1, 'Saving'); await pause(30);
    return out;
  }
  /* The look and the finish over the whole finished picture, on the graphics chip, and back again in strips. */
  async dress(out, pen, m, lost) {
    const c = this.comp, gl = c.gl, W = out.width, H = out.height, none = () => 0, hear = Object.assign(() => 0, { bar: 2, id: 0 });
    while (gl.getError()) { /* not ours */ }
    let pic = null;
    try {
      const tex = c.texture(); gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, gl.RGBA, gl.UNSIGNED_BYTE, out);
      pic = c.take(W, H);
      if (gl.checkFramebufferStatus(gl.FRAMEBUFFER) !== gl.FRAMEBUFFER_COMPLETE) { gl.deleteTexture(tex); throw new Error('big'); }
      c.pass(c.program('fv-flip', () => FLIP), pic, { src: tex }); gl.deleteTexture(tex);
      pic = c.look(m.look, pic, m.time, none, 'fv-render', m.time, hear);
      if (finishing(m.finish)) pic = c.look({ colour: m.finish, filter: null, fx: [], amount: 1 }, pic, m.time, none, 'fv-render-finish', m.time, hear);
      if (gl.getError() === gl.OUT_OF_MEMORY) throw new Error('big');
      const R = 256, buf = new Uint8Array(W * R * 4);
      for (let y = 0; y < H; y += R) {
        const r = Math.min(R, H - y), img = pen.createImageData(W, r);
        gl.bindFramebuffer(gl.FRAMEBUFFER, pic.fb); gl.readPixels(0, y, W, r, gl.RGBA, gl.UNSIGNED_BYTE, buf);
        for (let k = 0; k < r; k += 1) img.data.set(buf.subarray(k * W * 4, (k + 1) * W * 4), (r - 1 - k) * W * 4);
        pen.putImageData(img, 0, H - y - r);
        if (y % (R * 4) === 0) { await pause(); lost(); }
      }
    } finally {
      if (pic) c.give(pic); c.forgetTrails(); this.letGo();
    }
  }
  /* What this device can hold: the longest side of a picture, and how many points in all. */
  limits() {
    const gl = this.comp.gl, apple = /iPhone|iPad|iPod/.test(navigator.userAgent) || (/Macintosh/.test(navigator.userAgent) && navigator.maxTouchPoints > 1);
    return { side: Math.min(gl.getParameter(gl.MAX_TEXTURE_SIZE) || 4096, apple ? 4096 : 8192), area: apple ? 16.7e6 : 67e6 };
  }
  moving(look) { return chain(look).some((e) => e.id !== 'colour'); } // filters and FX have grain, flicker and drift of their own
  /* Small pictures of one shape with different settings. */
  minis(list, n, beats) { const c = this.comp, s = !this.gone && list.length && c.shape(kindOf(list[0])); if (!s) return null; this.tellSky(s, this.told); return c.minis(list, n, beats); }
}
