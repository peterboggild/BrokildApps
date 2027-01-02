/* Draws the fractal and everything worn over it, with Syn's own shaders and effects. */
import { Compositor } from '../syn/js/compositor.js';
import { fractalFrame as frameOf, EFFORT, shaderOf, tell, UNIFORMS } from '../syn/js/fractal.js';
import * as Formulas_ from '../syn/vendor/fractal/formulas.js';
const Formulas = Formulas_.default || globalThis.FVFormulas;
/* A frame for a headset. The horizon is level whichever way the eye was tilted (a tilted world all round one is hard to bear), the middle of
   the picture is the way it looked, and the darker edges are left out. vr: { mode: 1|2|3, sep: half the way between the eyes, as a part of the way to what is looked at }. */
function rounded(shot, vr) {
  const g = shot.gpu, n3 = (v) => { const l = Math.hypot(...v) || 1; return v.map((q) => q / l); }; let F = [g.camFwd[0], 0, g.camFwd[2]];
  if (Math.hypot(...F) < 1e-3) F = [g.camUp[0], 0, g.camUp[2]]; if (Math.hypot(...F) < 1e-3) F = [0, 0, 1]; F = n3(F);
  let R = [F[2], 0, -F[0]]; if (R[0] * g.camRight[0] + R[2] * g.camRight[2] < 0) R = R.map((v) => -v);
  return { ...shot, post: { ...shot.post, vignette: 0 }, gpu: { ...g, camFwd: F, camRight: R, camUp: [0, 1, 0], round: vr.mode, eyeSep: vr.mode > 1 ? vr.sep * (vr.far || 1) : 0 } };
}
/* Seen from further away than the shape's own place, the haze thins by as much: the shape keeps the haze it had and does not sink into it. */
function fractalFrame(f, m) {
  const shot = frameOf(f, m), s = Formulas.get(f.shape); if (s.planet && !f.scene) return shot;
  const home = s.camera.dist, D = Math.max(0.02, f.scene ? f.scene.camera.dist : home) * 2 ** ((0.5 - f.near) * 4);
  return D > home ? { ...shot, gpu: { ...shot.gpu, fog: shot.gpu.fog * home / D } } : shot;
}
import { chain, finishing, HEAD } from '../syn/js/effects.js';
import { withLamps, skyOf, litBy, tellSky, tellLamps, tellRound, ROUND_GLSL, tellSpace, spaceKey, PROGRAMS, OVER, SKY_UNIFORMS } from './sky.js';

UNIFORMS.push(...[...SKY_UNIFORMS, 'uRound', 'uEyeSep'].filter((n) => !UNIFORMS.includes(n))); // where a fractal's program has them
const PIC_UNIT = 6, CUBE_UNIT = 7, OVER_ = HEAD + OVER;

/* Syn writes a fractal upside down, as pictures from a file are; this turns it upright. */
const FLIP = HEAD + 'uniform sampler2D src; void main(){ o=vec4(texture(src,vec2(uv.x,1.-uv.y)).rgb,1.); }';
const VERT = `#version 300 es
out vec2 uv; void main(){ vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2); uv=p; gl_Position=vec4(p*2.-1.,0.,1.); }`;
/* Every fractal shader also gets a way to tell how far off the shape is at one point, as a colour. */
const AT = 'if(!hit&&t<uMaxDist&&d<pix*t*12.0) hit=true;', RES = 'uniform vec2 uRes,uJitter,uFrom;';
/* From far away the way to the shape is misjudged and the ray steps past it: where the shape says itself that nothing is nearer, the ray
   starts at a ball round it (three times its size) instead of at the eye. */
const START = 't=0.0,d=1e9,glow=0.0; bool hit=false;';
const MAIN = 'void main(){\n  // the picture is written upside down', RAY = 'vec3 rd=normalize(uCamFwd+uFovT*(uv.x*uCamRight+uv.y*uCamUp)),ro=uCamPos;';
/* For a headset every point of the picture is a way to look, all round; the two eyes stand a little apart. */
const allRound = (src) => (src.includes('uRound') || [MAIN, RAY, START].some((a) => src.split(a).length !== 2) ? src : src.replace(MAIN, ROUND_GLSL + MAIN)
  .replace(RAY, RAY + ' float roundPix_=0.0; if(uRound>0){ vec3 off_; rd=roundDir_(at/uRes*2.0-1.0,off_,roundPix_); ro+=off_; }').replace(START, START + ' if(uRound>0) pix=roundPix_*uDetail;'));
const fromAfar = (src) => (src.includes('farB_') || src.split(START).length !== 2 ? src : src.replace(START, START + '\n  if(uRepeat<=0.0){ float farR_=3.0*uSize'+(src.includes('uAtB') ? '+length(uAtB)+(uHow==7?3.0*uMixB.x:3.0*uSize)' : '')+',farB_=dot(ro,rd),farC_=dot(ro,ro)-farR_*farR_,farH_=farB_*farB_-farC_; if(farC_>0.0&&farH_>0.0&&farB_<0.0){ float farT_=-farB_-sqrt(farH_); if(mapD(ro)>=farT_*0.5) t=farT_; } }'));
const probing = (src) => fromAfar(allRound(probing_(src)));
const probing_ = (src) => (src.includes('uProbe') || src.split(AT).length !== 2 || src.split(RES).length !== 2 ? src : src.replace(RES, 'uniform int uProbe; ' + RES)
  .replace(AT, AT + '\n  if(uProbe==1){ float v=hit?clamp(t/uMaxDist,0.0,0.998):0.9999; vec3 e=fract(v*vec3(1.0,255.0,65025.0)); e.xy-=e.yz/255.0; o=vec4(e,1.0); return; }'));
const pause = (ms = 0) => new Promise((r) => setTimeout(r, ms));
const TILE = 224, clamp01 = (v) => Math.min(1, Math.max(0, v));
/* Points that fill a square evenly, however many are taken. */
const halton = (i, b) => { let f = 1, r = 0; for (; i > 0; i = Math.floor(i / b)) { f /= b; r += f * (i % b); } return r; };
const disc = (a, b) => { const r = Math.sqrt(a), t = 2 * Math.PI * b; return [r * Math.cos(t), r * Math.sin(t)]; };
const TO_LIGHT = Float32Array.from({ length: 256 }, (_, i) => { const c = i / 255; return c <= 0.04045 ? c / 12.92 : ((c + 0.055) / 1.055) ** 2.4; });
const fromLight = (c) => (c <= 0.0031308 ? c * 12.92 : 1.055 * c ** (1 / 2.4) - 0.055);

export class Engine {
  constructor(canvas) {
    this.canvas = canvas; this.comp = new Compositor(canvas); this.sheet = null; this.is = ''; this.shot = null; this.spot = new Uint8Array(4);
    const gl = this.comp.gl, was = gl.shaderSource.bind(gl); gl.shaderSource = (x, src) => was(x, probing(this.lamps ? withLamps(src) : src)); this.small(); this.pic = null; this.skyIs = 0; this.lamps = false; this.skyOff = false; this.reborn();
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
  /* Nothing on the graphics chip has outlived the loss of it. */
  reborn() { this.sheet = null; this.is = ''; this.skyTex = null; this.skyProgs = {}; this.cubes = {}; this.skySheet = null; this.skyWas = ''; this.fine = null; }
  sky(bg) { return this.skyOff ? null : skyOf(bg, this.pic); }
  /* From the first background on, the fractals are made with the light of more suns in them. */
  useLamps(on) {
    if (this.lamps === on || (on && this.noLamps)) return; const c = this.comp, gl = c.gl;
    this.lamps = on; if (!on) this.noLamps = true; for (const s of c.shapes.values()) gl.deleteProgram(s.p); c.shapes.clear(); if (this.fine) { gl.deleteProgram(this.fine.p); this.fine = null; } this.is = '';
  }
  /* One of the sky's programs, or null while it is being made (comp.onready tells). Where it cannot be made there is no background. */
  skyProgram(name) {
    const c = this.comp, gl = c.gl; let s = this.skyProgs[name];
    if (!s) {
      s = this.skyProgs[name] = { p: gl.createProgram(), u: null };
      for (const [type, src] of [[gl.VERTEX_SHADER, VERT], [gl.FRAGMENT_SHADER, PROGRAMS[name]]]) { const x = gl.createShader(type); gl.shaderSource(x, src); gl.compileShader(x); gl.attachShader(s.p, x); gl.deleteShader(x); }
      gl.linkProgram(s.p);
    }
    if (s.u) return s;
    if (c.side && !gl.getProgramParameter(s.p, c.side.COMPLETION_STATUS_KHR)) { if (!s.wait) { s.wait = true; setTimeout(() => { s.wait = false; c.onready?.(); }, 60); } return null; }
    if (!gl.getProgramParameter(s.p, gl.LINK_STATUS)) { if (!gl.isContextLost()) { console.warn('sky', name, gl.getProgramInfoLog(s.p)); this.skyOff = true; this.is = ''; } return null; }
    s.u = {}; for (let i = 0, n = gl.getProgramParameter(s.p, gl.ACTIVE_UNIFORMS); i < n; i += 1) { const x = gl.getActiveUniform(s.p, i).name; s.u[x.replace('[0]', '')] = gl.getUniformLocation(s.p, x); }
    return s;
  }
  /* The Milky Way and the gas on a cube: a small one at once, and a large one a tile at a time while nothing changes. */
  cube(sky) {
    const s = this.skyProgram('bake'); if (!s) return null;
    const c = this.comp, gl = c.gl, key = spaceKey(sky), now = performance.now(), big = this.limits().side <= 4096 ? 512 : 1024;
    const make = (n) => { const tex = gl.createTexture(), fb = gl.createFramebuffer(); gl.activeTexture(gl.TEXTURE0 + CUBE_UNIT); gl.bindTexture(gl.TEXTURE_CUBE_MAP, tex); gl.texStorage2D(gl.TEXTURE_CUBE_MAP, 1, gl.RGBA8, n, n);
      for (const [k, v] of [[gl.TEXTURE_MIN_FILTER, gl.LINEAR], [gl.TEXTURE_MAG_FILTER, gl.LINEAR], [gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE], [gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE]]) gl.texParameteri(gl.TEXTURE_CUBE_MAP, k, v); gl.activeTexture(gl.TEXTURE0); return { tex, fb, n, key: '', at: 0 }; };
    const part = (q, face, x, y, w) => { gl.useProgram(s.p); tellSpace(gl, s.u, sky); gl.uniform1i(s.u.uFace, face); gl.uniform1f(s.u.uSide, q.n); gl.bindFramebuffer(gl.FRAMEBUFFER, q.fb); gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, gl.TEXTURE_CUBE_MAP_POSITIVE_X + face, q.tex, 0);
      gl.viewport(0, 0, q.n, q.n); gl.enable(gl.SCISSOR_TEST); gl.scissor(x, y, w, w); gl.drawArrays(gl.TRIANGLES, 0, 3); gl.disable(gl.SCISSOR_TEST); gl.flush(); };
    const small = (this.cubes.small ||= make(96)), large = (this.cubes.large ||= make(big));
    gl.activeTexture(gl.TEXTURE0 + CUBE_UNIT); gl.bindTexture(gl.TEXTURE_CUBE_MAP, null); gl.activeTexture(gl.TEXTURE0); // never looked up while it is drawn on
    if (large.key === key && large.at < 0) return large;
    if (small.key !== key) { for (let f = 0; f < 6; f += 1) part(small, f, 0, 0, 96); small.key = key; small.since = now; large.key = ''; }
    else if (now - small.since > 250) {
      if (large.key !== key) { large.key = key; large.at = 0; }
      const T = 128, a = big / T, i = large.at; part(large, Math.floor(i / (a * a)), (i % a) * T, Math.floor(i / a) % a * T, T); large.at = i + 1 >= 6 * a * a ? -1 : i + 1;
      if (large.at < 0) return large;
    }
    return small;
  }
  /* More of the sky is still to come: draw again. */
  get unfinished() { return !!this.growing; }
  bindSky(s, cube) {
    const c = this.comp, gl = c.gl; gl.useProgram(s.p);
    if (this.pic && !this.skyTex) { this.skyTex = c.texture(); gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, gl.RGBA, gl.UNSIGNED_BYTE, this.pic.canvas); }
    gl.activeTexture(gl.TEXTURE0 + PIC_UNIT); gl.bindTexture(gl.TEXTURE_2D, this.pic ? this.skyTex : null);
    gl.activeTexture(gl.TEXTURE0 + CUBE_UNIT); gl.bindTexture(gl.TEXTURE_CUBE_MAP, cube ? cube.tex : null); gl.activeTexture(gl.TEXTURE0);
    if (s.u.uBgTex) gl.uniform1i(s.u.uBgTex, PIC_UNIT); if (s.u.uBgCube) gl.uniform1i(s.u.uBgCube, CUBE_UNIT);
  }
  /* The sky of one frame on the sheet t, in strips. false while its program is being made. */
  paintSky(t, sky, shot, fine) {
    const gl = this.comp.gl; let cube = null; this.growing = false;
    if (sky.kind === 1 && !fine) { cube = this.cube(sky); if (!cube) return false; this.growing = cube.n === 96; }
    const s = this.skyProgram(fine ? 'fine' : 'live'); if (!s) return false;
    this.bindSky(s, cube); tellSky(gl, s.u, sky, shot); gl.uniform2f(s.u.uRes, t.w, t.h); gl.uniform2f(s.u.uFrom, 0, 0); gl.uniform2f(s.u.uJitter, 0, 0);
    gl.bindFramebuffer(gl.FRAMEBUFFER, t.fb); gl.viewport(0, 0, t.w, t.h); gl.enable(gl.SCISSOR_TEST); const rows = Math.max(8, Math.floor((fine ? 90000 : 180000) / t.w));
    for (let y = 0; y < t.h; y += rows) { gl.scissor(0, y, t.w, Math.min(rows, t.h - y)); gl.drawArrays(gl.TRIANGLES, 0, 3); gl.flush(); }
    gl.disable(gl.SCISSOR_TEST); return true;
  }
  /* The fractal's sheet upright on `to`, over the sky where there is one. */
  lay(sheet, behind, shot, to) {
    const c = this.comp;
    if (behind) c.pass(c.program('fv-over', () => OVER_), to, { src: sheet.tex, behind: behind.tex, vig: shot.post.vignette });
    else c.pass(c.program('fv-flip', () => FLIP), to, { src: sheet.tex });
  }
  /* How far it is to the shape straight ahead, in the shape's own measure: 0 when the eye is inside it, Infinity when nothing is there,
     null when it cannot be told. inside: the same all round the middle, not only at one point. */
  ahead() {
    const c = this.comp, gl = c.gl, shot = this.shot, s = shot && !this.gone && c.shape(shot.shape); if (!s) return null;
    s.probe ??= gl.getUniformLocation(s.p, 'uProbe'); if (!s.probe) return null;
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
    s.probe ??= gl.getUniformLocation(s.p, 'uProbe'); if (!s.probe) return null;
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
    const c = this.comp, gl = c.gl;
    if (this.gone) return false;
    c.sweep();
    let sky = this.sky(bg); if (sky) this.useLamps(true); const shot = litBy(fractalFrame(f, { beats, x }), sky, f), e = EFFORT[effort];
    const W = this.canvas.width, H = this.canvas.height, w = Math.max(2, Math.round(W * scale)), h = Math.max(2, Math.round(H * scale));
    const is = JSON.stringify([shot, w, h, effort, sky && [sky.fog, sky.lightN, sky.lightDir, sky.lightCol]]);
    let traced = false;
    if (is !== this.is) {
      const s = c.shape(shot.shape);
      if (!s) return false;
      if (!this.sheet || this.sheet.w !== w || this.sheet.h !== h) { this.forget(); this.sheet = c.take(w, h); }
      gl.useProgram(s.p); tellLamps(gl, s.u, sky); tellRound(gl, s.u, shot.gpu); c.trace(s, this.sheet, { ...shot, clear: !!sky }, e);
      this.is = is; this.shot = shot; traced = true;
    }
    this.sheet.used = c.frame;
    if (sky) {
      const k = Math.min(1, scale * 1.4), sw = Math.max(2, Math.round(W * k)), sh = Math.max(2, Math.round(H * k)), g = shot.gpu, now = JSON.stringify([sky, this.skyIs, sw, sh, g.camFwd, g.camUp, g.fovT, g.sunDir, g.sunColor, shot.post]);
      if (!this.skySheet || this.skySheet.w !== sw || this.skySheet.h !== sh) { if (this.skySheet) c.give(this.skySheet); this.skySheet = c.take(sw, sh); this.skyWas = ''; }
      this.skySheet.used = c.frame;
      if (now !== this.skyWas || this.growing) { if (!this.paintSky(this.skySheet, sky, shot, false)) { if (this.skyOff) this.onnosky?.(); return false; } this.skyWas = now; }
    } else { this.growing = false; if (this.skySheet) { c.give(this.skySheet); this.skySheet = null; } }
    let pic = c.take(W, H);
    this.lay(this.sheet, sky && this.skySheet, shot, pic);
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
  film(m, e, scale, live = false, vr = null) {
    const c = this.comp; if (this.gone) return false; c.sweep();
    const sky = this.sky(m.bg), gl = c.gl; if (sky) this.useLamps(true); let shots = [m.f, m.g].filter(Boolean).map((f) => ({ ...litBy(fractalFrame(f, m), sky, f), clear: !!sky }));
    if (m.morph) { // one shape on the way to another: a single picture, with the measures of both
      const one = { ...litBy(fractalFrame(m.morph, m), sky, m.morph), clear: !!sky }, [a, b] = shots; one.gpu = { ...one.gpu }; for (const k of ['size', 'maxDist']) one.gpu[k] = a.gpu[k] + (b.gpu[k] - a.gpu[k]) * m.mix;
      if (c.shape(one.shape)) shots = [one]; else if (!c.shapes.get(one.shape)?.bad) return false; // where the phone cannot, they dissolve
    }
    if (vr && !live) shots = shots.map((x) => rounded(x, vr));
    const makers = shots.map((x) => c.shape(x.shape)); if (shots.some((x) => c.shapes.get(x.shape)?.bad)) throw new Error('shape'); if (makers.some((x) => !x)) return false;
    const W = this.canvas.width, H = this.canvas.height, lim = this.limits(), k = Math.min(scale, Math.max(1, Math.sqrt(lim.area / (W * H))), Math.max(1, lim.side / Math.max(W, H)));
    const back = sky && c.take(live ? Math.max(2, Math.round(W * k)) : W, live ? Math.max(2, Math.round(H * k)) : H);
    if (back && !this.paintSky(back, sky, shots[0], !live)) { c.give(back); return false; }
    const pics = shots.map((shot, i) => { const t = c.take(Math.max(2, Math.round(W * k)), Math.max(2, Math.round(H * k))), pic = c.take(W, H); gl.useProgram(makers[i].p); tellLamps(gl, makers[i].u, sky); tellRound(gl, makers[i].u, shot.gpu); c.trace(makers[i], t, shot, e); this.lay(t, back, shot, pic); c.give(t); return pic; });
    if (back) c.give(back);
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
    const sky = this.sky(m.bg), shot = { ...litBy(fractalFrame(m.f, m), sky, m.f), clear: !!sky }, g = shot.gpu, s = (sky && this.useLamps(true), await this.fineShader(shot.shape)), u = s.u;
    lost();
    let back = null; if (sky) for (let i = 0; !(back = this.skyProgram('fine')) && !this.skyOff && i < 1200; i += 1) { await pause(50); lost(); }
    if (sky && !back) throw new Error('sky');
    const out = document.createElement('canvas'); out.width = W; out.height = H;
    const pen = out.getContext('2d'); if (!pen) throw new Error('big');
    const sheet = c.take(TILE, TILE), px = new Uint8Array(TILE * TILE * 4), sum = new Float32Array(TILE * TILE * 3), far_ = back && new Float32Array(TILE * TILE * 3), vig = shot.post.vignette;
    const set = () => { gl.useProgram(s.p); gl.bindFramebuffer(gl.FRAMEBUFFER, sheet.fb); gl.disable(gl.SCISSOR_TEST); gl.disable(gl.BLEND); };
    try {
      set(); tellLamps(gl, u, sky); tellRound(gl, u, shot.gpu); tell(gl, u, shot, { steps: o.steps, shadow: o.shadow, rough: o.rough }, !!sky); gl.uniform2f(u.uRes, W, H); gl.uniform2f(u.uJitter, 0, 0);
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
      const one = (n, u = s.u, own = true) => { // sample n: the same for every tile, so that each is one whole picture
        gl.uniform2f(u.uJitter, samples > 1 ? halton(n + 1, 2) - 0.5 : 0, samples > 1 ? halton(n + 1, 3) - 0.5 : 0);
        if (lens > 0) { const [x, y] = disc(halton(n + 1, 5), halton(n + 1, 7)), off = add(g.camRight.map((v) => v * x), g.camUp, y); if (own) gl.uniform3fv(u.uCamPos, add(g.camPos, off, lens)); gl.uniform3fv(u.uCamFwd, add(g.camFwd, off, -lens / far)); }
        if (own && cone > 0) { const [x, y] = disc(halton(n + 1, 11), halton(n + 1, 13)), v = add(add(g.sunDir, sunX, x * cone), sunY, y * cone), l = Math.hypot(...v); gl.uniform3fv(u.uSunDir, v.map((q) => q / l)); }
      };
      const cols = Math.ceil(W / TILE), rows = Math.ceil(H / TILE), all = cols * rows * samples, began = performance.now(); let done = 0, breath = began;
      for (let ty = 0; ty < H; ty += TILE) for (let tx = 0; tx < W; tx += TILE) {
        const w = Math.min(TILE, W - tx), h = Math.min(TILE, H - ty), n3 = w * h * 3; sum.fill(0, 0, n3);
        if (back) { // the sky of this tile first; blurred by the lens it needs more looks
          const many = lens > 0 ? Math.min(samples, 24) : Math.min(samples, 4); far_.fill(0);
          this.bindSky(back, null); tellSky(gl, back.u, sky, shot); gl.uniform2f(back.u.uRes, W, H); gl.uniform2f(back.u.uFrom, -tx, -ty); gl.bindFramebuffer(gl.FRAMEBUFFER, sheet.fb); gl.viewport(0, 0, w, h);
          for (let n = 0; n < many; n += 1) { one(n, back.u, false); gl.drawArrays(gl.TRIANGLES, 0, 3); gl.readPixels(0, 0, w, h, gl.RGBA, gl.UNSIGNED_BYTE, px); for (let i = 0, j = 0; j < n3; i += 4, j += 3) { far_[j] += TO_LIGHT[px[i]] / many; far_[j + 1] += TO_LIGHT[px[i + 1]] / many; far_[j + 2] += TO_LIGHT[px[i + 2]] / many; } }
          for (let j = 0; j < n3; j += 1) far_[j] = fromLight(far_[j]);
        }
        set(); gl.viewport(0, 0, w, h); gl.uniform2f(u.uFrom, -tx, -ty);
        for (let n = 0; n < samples; n += 1) {
          one(n); gl.drawArrays(gl.TRIANGLES, 0, 3); gl.readPixels(0, 0, w, h, gl.RGBA, gl.UNSIGNED_BYTE, px);
          if (back) for (let i = 0, j = 0; j < n3; i += 4, j += 3) { const a = 255 - px[i + 3]; for (let k = 0; k < 3; k += 1) sum[j + k] += TO_LIGHT[Math.min(255, px[i + k] + a * far_[j + k] + 0.5) | 0]; }
          else for (let i = 0, j = 0; j < n3; i += 4, j += 3) { sum[j] += TO_LIGHT[px[i]]; sum[j + 1] += TO_LIGHT[px[i + 1]]; sum[j + 2] += TO_LIGHT[px[i + 2]]; }
          done += 1;
          if (performance.now() - breath > 60) { // let the screen and the Stop button have a turn
            const left = (performance.now() - began) / done * (all - done) / 1000;
            progress(done / all * 0.94, left > 90 ? `About ${Math.round(left / 60)} min left` : left > 5 ? `About ${Math.ceil(left / 5) * 5} s left` : 'Nearly there');
            await pause(); lost(); breath = performance.now(); set(); gl.viewport(0, 0, w, h);
          }
        }
        if (back && vig) for (let y = 0, j = 0; y < h; y += 1) for (let x = 0; x < w; x += 1, j += 3) { const e = clamp01((2.2 - Math.hypot((2 * (tx + x + 0.5) / W - 1) * 0.8, 2 * (ty + y + 0.5) / H - 1)) / 1.8), v = 1 + (e * e * (3 - 2 * e) - 1) * vig; sum[j] *= v; sum[j + 1] *= v; sum[j + 2] *= v; }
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
  minis(list, n, beats) { return this.comp.minis(list, n, beats); }
}
