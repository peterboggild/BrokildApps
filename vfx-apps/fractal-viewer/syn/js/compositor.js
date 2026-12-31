/* Draws one finished frame: each clip fitted to the canvas with its own look, the transition,
   then the look of the whole video. Preview and render use this same code at different sizes. */
import { HEAD, defOf, chain, settle, gone, ownSecond, finishing, parts } from './effects.js';
import { period, pulseAt, transitionAt, LANES, zoomAt, placeOf, beatAt, clipStart, eventsBefore } from './timeline.js';
import { BLENDS, baseSize } from './layers.js';
import { pictureOf } from './area.js';
import { settled, SOUNDS, fractalFrame, shaderOf, kindOf, tell, UNIFORMS, EFFORT } from './fractal.js';

const VERT = `#version 300 es
out vec2 uv; void main(){ vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2); uv=p; gl_Position=vec4(p*2.-1.,0.,1.); }`;

const FIT = HEAD + `
uniform sampler2D a; uniform vec2 sa,size; uniform int fitMode,placed; uniform float zoom,turn,dark; uniform vec2 shift;
void main(){
  vec2 p=uv-.5,z=p;
  if(placed==1){ vec2 d=(p-shift)*size; float c=cos(turn),s=sin(turn); z=vec2(d.x*c-d.y*s,d.x*s+d.y*c)/size; }
  z/=zoom>0.?zoom:1.; float pic=sa.x/sa.y,out_=size.x/size.y;
  vec2 cover=pic>out_?vec2(out_/pic,1.):vec2(1.,pic/out_),contain=pic>out_?vec2(1.,pic/out_):vec2(out_/pic,1.);
  vec2 c=z*(fitMode==0?cover:contain)+.5; c.y=1.-c.y; o=vec4(0.,0.,0.,1.);
  float in_=fitMode==0||(all(greaterThanEqual(c,vec2(0.)))&&all(lessThanEqual(c,vec2(1.))))?1.:0.;
  if(placed==1){ vec2 e=(.5-abs(c-.5))/max(fwidth(c),vec2(1e-6)); in_=clamp(min(e.x,e.y)+.5,0.,1.); } // its own edges, smooth when turned
  vec3 pic_=textureLod(a,clamp(c,0.,1.),0.).rgb;
  if(in_>=1.||fitMode!=2){ o.rgb=pic_*in_*(1.-dark); return; }
  vec2 q=p*cover*.9+.5; q.y=1.-q.y; vec3 sum=vec3(0.); float lod=log2(max(sa.x,sa.y)/28.);
  for(int i=0;i<12;i++){ float r=sqrt((float(i)+.5)/12.)*.07,g=float(i)*2.39996; sum+=textureLod(a,q+vec2(cos(g),sin(g))*r,lod).rgb; }
  o.rgb=mix(sum/12.*.55,pic_,in_)*(1.-dark);
}`;
/* A picture as the decoder gave it: turned upright, made smaller without flicker, and HDR (HLG) brought down to an ordinary screen. */
const FILM = HEAD + `uniform sampler2D src; uniform vec2 size,from; uniform int turn,mirror,hdr; uniform float gain;
vec2 at(vec2 p){ if(mirror==1) p.x=1.-p.x; return turn==90?vec2(p.y,1.-p.x):turn==180?1.-p:turn==270?vec2(1.-p.y,p.x):p; }
void main(){
  float n=clamp(ceil(max(from.x/size.x,from.y/size.y)*.5),1.,6.); vec3 s=vec3(0.);
  for(float y=0.;y<n;y+=1.) for(float x=0.;x<n;x+=1.) s+=textureLod(src,at(uv+((vec2(x,y)+.5)/n-.5)/size),0.).rgb;
  s/=n*n;
  if(hdr==1){
    vec3 l=mix(s*s/3.,(exp((s-.55991073)/.17883277)+.28466892)/12.,step(.5,s)); float Y=dot(l,vec3(.2627,.678,.0593));
    l*=pow(max(Y,1e-4),.2)*gain*3.;
    l=mat3(1.6605,-.1246,-.0182,-.5876,1.1329,-.1006,-.0728,-.0083,1.1187)*l; l=max(l,0.); l=mix(l,1.-exp(-(l-.7)/.3)*.3,step(.7,l));
    s=mix(l*12.92,1.055*pow(max(l,1e-5),vec3(1./2.4))-.055,step(.0031308,l));
  }
  o=vec4(clamp(s,0.,1.),1.);
}`;
const COPY = HEAD + `uniform sampler2D src; uniform vec2 shift; uniform float scale; void main(){ o=vec4(texture(src,(uv-.5)*scale+.5+shift).rgb,1.); }`;
const BLEND = HEAD + `uniform sampler2D src,clean; uniform float strength; void main(){ o=vec4(mix(texture(clean,uv).rgb,texture(src,uv).rgb,strength),1.); }`;

/* A layer laid over what is below it. Its colours come multiplied by how solid they are, so soft edges stay clean. */
const OVER = HEAD + `uniform sampler2D base,pic,mask; uniform vec2 size,centre,half_; uniform float turn,alpha; uniform int mode,masked;
void main(){
  vec3 b=texture(base,uv).rgb; vec2 d=uv*size-centre; float c=cos(turn),s=sin(turn); vec2 q=vec2(d.x*c-d.y*s,d.x*s+d.y*c);
  vec2 e=half_-abs(q); float a=clamp(min(e.x,e.y)+.5,0.,1.); vec2 p=clamp(q/half_*.5+.5,0.,1.); vec3 t=texture(pic,p).rgb;
  float m=texture(mask,vec2(p.x,1.-p.y)).a; if(masked==1){ t=m>.002?min(t/m,1.):vec3(0.); a*=m; } a*=alpha; vec3 r=t;
  if(mode==1) r=1.-(1.-b)*(1.-t); else if(mode==2) r=min(b+t,1.); else if(mode==3) r=b*t;
  else if(mode==4) r=mix(2.*b*t,1.-2.*(1.-b)*(1.-t),step(.5,b)); else if(mode==5) r=(1.-2.*t)*b*b+2.*t*b;
  else if(mode==6) r=max(b,t); else if(mode==7) r=min(b,t); else if(mode==8) r=abs(b-t);
  o=vec4(mix(b,r,a),1.);
}`;

/* What is drawn so far, as the layer that comes next sees it from its own place: for an effect on the layer that lets it show (below). */
const UNDER = HEAD + `uniform sampler2D base; uniform vec2 size,centre,half_; uniform float turn;
void main(){ vec2 q=(uv-.5)*2.*half_; float c=cos(turn),s=sin(turn); vec2 d=vec2(q.x*c+q.y*s,q.y*c-q.x*s); o=vec4(texture(base,(d+centre)/size).rgb,1.); }`;

/* No larger than it is seen, in few steps so that pinching does not make it anew all the time. */
const sizeFor = (scale, W, H) => { const k = scale > 1 ? 1 : scale > 0.7 ? scale > 0.99 ? 1 : 0.85 : scale > 0.4 ? 0.6 : 0.35; return [W * k, H * k]; };
function source(def) {
  const own = [...Object.keys(def.params || {}), ...Object.keys(def.go || {})].map((k) => `uniform float ${k};`).join('');
  const common = `uniform vec2 size; uniform float time,pulse,drive,strength,unit; ${own}${def.echo ? 'uniform sampler2D e0,e1,e2,e3; uniform float a0,a1,a2,a3;' : ''}\n`;
  if (def.kind === 'transition') return HEAD + common + `uniform sampler2D a,b; uniform float x; vec3 A(vec2 p){return texture(a,p).rgb;} vec3 B(vec2 p){return texture(b,p).rgb;}\n${def.glsl}\nvoid main(){ o=vec4(clamp(effect(uv,x),0.,1.),1.); }`;
  return HEAD + common + `uniform sampler2D src; vec3 S(vec2 p){return texture(src,p).rgb;}\n${def.glsl}\nvoid main(){ o=vec4(mix(S(uv),clamp(effect(uv),0.,1.),strength),1.); }`;
}
const beforeSource = (def, text) => HEAD + Object.keys(def.params).map((k) => `uniform float ${k};`).join('') + 'uniform sampler2D src;' + text;

export class Compositor {
  constructor(canvas) {
    this.canvas = canvas; this.lost = false;
    /* How hard fractals are worked on (EFFORT), and how much smaller they are drawn while playing when the device cannot keep up. */
    this.effort = 'still'; this.heard = null; /* (project, time, loud|bass|mid|high, slow) -> how much of it there is, 0 to 1 */ this.heardId = 0; this.ease = 1; this.gap = 0.028; this.part = -99;
    canvas.addEventListener('webglcontextlost', (e) => { e.preventDefault(); this.lost = true; });
    canvas.addEventListener('webglcontextrestored', () => { this.init(); this.lost = false; if (this.onrestore) this.onrestore(); });
    this.init();
  }

  init() {
    const gl = this.gl = this.gl || this.canvas.getContext('webgl2', { alpha: false, antialias: false, depth: false, stencil: false, powerPreference: 'high-performance' });
    if (!gl) throw new Error('This browser has no WebGL2, which the effects need.');
    gl.bindVertexArray(gl.createVertexArray());
    this.progs = {};
    this.slots = Array.from({ length: 2 + LANES }, () => ({ tex: this.texture(), w: 1, h: 1, key: null }));
    this.raw = this.texture(); this.fb = gl.createFramebuffer();
    this.pool = []; this.history = new Map(); this.rings = new Map(); this.thumbs = new Map(); this.frame = 0;
    this.areas = new Map(); this.shapes = new Map(); this.side = gl.getExtension('KHR_parallel_shader_compile');
  }

  /* Shaders are made the first time they are needed: with many effects, making all of them would hold up the start. */
  program(name, make) {
    if (this.progs[name]) return this.progs[name];
    const gl = this.gl, p = gl.createProgram();
    for (const [type, src] of [[gl.VERTEX_SHADER, VERT], [gl.FRAGMENT_SHADER, make()]]) {
      const s = gl.createShader(type); gl.shaderSource(s, src); gl.compileShader(s); gl.attachShader(p, s);
      if (!gl.getShaderParameter(s, gl.COMPILE_STATUS) && !gl.isContextLost()) throw new Error(`effect ${name} did not compile: ${gl.getShaderInfoLog(s)}`);
      gl.deleteShader(s);
    }
    gl.linkProgram(p);
    const u = {};
    for (let i = 0, n = gl.getProgramParameter(p, gl.ACTIVE_UNIFORMS) || 0; i < n; i += 1) { const x = gl.getActiveUniform(p, i); u[x.name] = [gl.getUniformLocation(p, x.name), x.type]; }
    return (this.progs[name] = { p, u });
  }

  texture() {
    const gl = this.gl, t = gl.createTexture();
    gl.bindTexture(gl.TEXTURE_2D, t);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE);
    this.filter(t, false); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.LINEAR);
    return t;
  }

  filter(tex, mips) { const gl = this.gl; gl.bindTexture(gl.TEXTURE_2D, tex); if (mips) gl.generateMipmap(gl.TEXTURE_2D); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, mips ? gl.LINEAR_MIPMAP_LINEAR : gl.LINEAR); }

  /* A sheet to draw on, reused from frame to frame. */
  take(w, h) {
    let t = this.pool.find((x) => !x.busy && x.w === w && x.h === h);
    if (!t) {
      const gl = this.gl;
      t = { tex: this.texture(), fb: gl.createFramebuffer(), w, h };
      gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA8, w, h, 0, gl.RGBA, gl.UNSIGNED_BYTE, null);
      gl.bindFramebuffer(gl.FRAMEBUFFER, t.fb); gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, gl.TEXTURE_2D, t.tex, 0);
      this.pool.push(t);
    }
    t.busy = true; t.used = this.frame;
    return t;
  }
  give(t) { t.busy = false; }
  /* Let go of sheets no size uses any more. */
  sweep() {
    this.frame += 1;
    if (this.frame % 60) return;
    const gl = this.gl;
    this.pool = this.pool.filter((t) => { if (t.busy || this.frame - t.used < 120) return true; gl.deleteTexture(t.tex); gl.deleteFramebuffer(t.fb); return false; });
    for (const [k, h] of this.history) if (this.frame - h.used > 120) { this.give(h.t); this.history.delete(k); }
    for (const [k, r] of this.rings) if (this.frame - r.used > 120) { this.letGo(r); this.rings.delete(k); }
  }
  forgetTrails() { for (const h of this.history.values()) this.give(h.t); this.history.clear(); for (const r of this.rings.values()) this.letGo(r); this.rings.clear(); }

  /* Pictures kept from a moment ago, for the effects that show them again (Rhythm). They are kept no larger than about two million points,
     and at most forty at a time. A jump in time empties them: what was kept is from somewhere else. */
  letGo(r) { for (const x of [...r.kept, ...r.stills]) this.give(x.sheet); r.kept = []; r.stills = []; }
  echoes(def, u, key, from, time, kick) {
    const { w, h } = from, song = this.song; let r = this.rings.get(key);
    if (r && (r.w !== w || r.h !== h || time < r.last - 1e-4 || time > r.last + 0.3)) { this.letGo(r); r = null; }
    if (!r) { const k = Math.min(1, Math.sqrt(2e6 / (w * h))); r = { w, h, kw: Math.max(2, Math.round(w * k)), kh: Math.max(2, Math.round(h * k)), kept: [], stills: [], last: time - 0.05 }; this.rings.set(key, r); }
    r.used = this.frame; for (let k = 0; k < 4; k += 1) { u['e' + k] = from.tex; u['a' + k] = 0; }
    if (!song) { r.keep = 0; r.grab = 0; r.events = []; return r; }
    const mode = ['bar', 'beat', 'hit'].includes(kick) && (kick !== 'hit' || song.hits.length) ? kick : 'beat', T = period(song), events = (n) => eventsBefore(song, time, mode, n), two = events(2);
    const want = def.echo(u, { time, T, gap: two.length > 1 && two[0] - two[1] < 8 * T ? Math.max(0.05, two[0] - two[1]) : T, events });
    r.keep = Math.min(2.5, want.keep || 0); r.grab = want.grab || 0; r.events = r.grab ? events(r.grab) : [];
    want.show.slice(0, 4).forEach((s, k) => {
      let got = null;
      if (s.still !== undefined) got = r.stills.find((x) => x.e === r.events[s.still]);
      else if (s.t < time - 1e-6) { for (const x of r.kept) { if (x.time > s.t + 1e-4) break; got = x; } if (got && s.t - got.time > 0.25) got = null; }
      if (got && s.a > 0) { u['e' + k] = got.sheet.tex; u['a' + k] = Math.min(1, s.a); }
    });
    Object.assign(u, want.set);
    return r;
  }
  remember(r, from, time) {
    const hold = () => { const t = this.take(r.kw, r.kh); this.copy(from.tex, t); return t; };
    if (r.grab) {
      const e = r.events[0]; // a still is taken with the first picture after the beat
      if (e !== undefined && e > r.last + 1e-6 && !r.stills.some((x) => x.e === e)) r.stills.push({ e, sheet: hold() });
      r.stills = r.stills.filter((x) => { if (r.events.includes(x.e)) return true; this.give(x.sheet); return false; });
    } else if (r.stills.length) { for (const x of r.stills) this.give(x.sheet); r.stills = []; }
    if (r.keep > 0 && time > r.last + 1e-6) { const newest = r.kept[r.kept.length - 1]; if (!newest || time - newest.time >= r.keep / 40 - 1e-6) r.kept.push({ time, sheet: hold() }); }
    while (r.kept.length && (r.keep <= 0 || r.kept[0].time < time - r.keep - 0.05)) this.give(r.kept.shift().sheet);
    if (time > r.last) r.last = time;
  }

  /* key tells pictures apart, so a frame shown twice is only sent once */
  upload(slot, src, key, o = {}) {
    const s = this.slots[slot], gl = this.gl;
    s.item = o.item; s.k = o.k || 1;
    if (this.lost || s.key === key) return;
    gl.bindTexture(gl.TEXTURE_2D, s.tex);
    if (o.alpha) gl.pixelStorei(gl.UNPACK_PREMULTIPLY_ALPHA_WEBGL, true);
    gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, gl.RGBA, gl.UNSIGNED_BYTE, src);
    if (o.alpha) gl.pixelStorei(gl.UNPACK_PREMULTIPLY_ALPHA_WEBGL, false);
    if (slot > 1) this.filter(s.tex, !!o.alpha);
    s.alpha = !!o.alpha; s.w = src.width; s.h = src.height; s.key = key; s.made = '';
  }

  /* A decoded picture, straight from the decoder to the graphics chip and there made w x h. What a browser makes of its colours, above
     all HDR, is compared once with the slow way through a canvas; if no way of reading it looks right, the slow way is used for that clip. */
  film(slot, sample, asset, [w, h], key, o = {}) {
    const s = this.slots[slot], gl = this.gl;
    s.item = o.item; s.k = 1;
    if (this.lost || s.key === key) return;
    const how = asset.gpu || (asset.gpu = { way: null, sure: false, seen: 0 });
    let done = false;
    if (how.way !== 'canvas') try {
      while (gl.getError()) { /* not ours */ }
      gl.bindTexture(gl.TEXTURE_2D, this.raw); gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, gl.RGBA, gl.UNSIGNED_BYTE, sample.toCanvasImageSource());
      done = !how.way || how.sure || !gl.getError();
      if (!how.sure && (how.seen += 1) % 12 === 1) done = !gl.getError() && this.judge(s, sample, how, w, h);
      if (done) this.develop(s, sample, how.way, w, h);
    } catch (err) { console.info('film', err); done = false; }
    if (!done) { if (!this.lost && !gl.isContextLost()) { how.way = 'canvas'; how.sure = true; } gl.bindTexture(gl.TEXTURE_2D, s.tex); gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, gl.RGBA, gl.UNSIGNED_BYTE, this.plain(sample, w, h)); s.made = ''; }
    this.filter(s.tex, false);
    s.alpha = false; s.w = w; s.h = h; s.key = key;
  }
  /* this.raw, upright and w x h, into the texture of slot s */
  develop(s, sample, [hdr, gain], w, h) {
    const gl = this.gl, made = `${w} ${h}`;
    if (s.made !== made) { gl.bindTexture(gl.TEXTURE_2D, s.tex); gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA8, w, h, 0, gl.RGBA, gl.UNSIGNED_BYTE, null); s.made = made; }
    gl.bindFramebuffer(gl.FRAMEBUFFER, this.fb); gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, gl.TEXTURE_2D, s.tex, 0);
    this.pass(this.program('film', () => FILM), { fb: this.fb, w, h }, { src: this.raw, size: [w, h], from: sample.rotation % 180 ? [sample.codedHeight, sample.codedWidth] : [sample.codedWidth, sample.codedHeight], turn: sample.rotation, mirror: sample.flip ? 1 : 0, hdr, gain });
  }
  plain(sample, w, h) {
    const c = this.paper = this.paper || document.createElement('canvas'); if (c.width !== w || c.height !== h) { c.width = w; c.height = h; }
    sample.drawWithFit(c.getContext('2d', { alpha: false }), { fit: 'fill' }); return c;
  }
  judge(s, sample, how, w, h) {
    const gl = this.gl, N = 16, look = () => { const t = this.take(N, N), px = new Uint8Array(N * N * 4); this.filter(s.tex, false); this.pass(this.program('film', () => FILM), t, { src: s.tex, size: [N, N], from: [w, h], turn: 0, mirror: 0, hdr: 0, gain: 1 }); gl.readPixels(0, 0, N, N, gl.RGBA, gl.UNSIGNED_BYTE, px); this.give(t); return px.filter((_, i) => i % 4 < 3); };
    gl.bindTexture(gl.TEXTURE_2D, s.tex); gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, gl.RGBA, gl.UNSIGNED_BYTE, this.plain(sample, w, h)); s.made = '';
    const right = look(), mean = right.reduce((a, v) => a + v, 0) / right.length, spread = right.reduce((a, v) => a + Math.abs(v - mean), 0) / right.length;
    let best = null, off = 1e9;
    for (const way of [[0, 1], [1, 0.7], [1, 1], [1, 1.5], [1, 2.2]]) { this.develop(s, sample, way, w, h); const px = look(), d = px.reduce((a, v, i) => a + Math.abs(v - right[i]), 0) / px.length; if (d < off - 1) { off = d; best = way; } if (off < 6) break; }
    how.off = off; if (off > 18) return false;
    how.way = best; how.sure = spread > 10 || how.seen > 100; // a black or even picture tells too little
    return true;
  }

  pass(prog, target, uniforms, view) {
    const gl = this.gl, { p, u } = prog;
    gl.useProgram(p);
    let unit = 0;
    for (const [k, [loc, type]] of Object.entries(u)) {
      const v = uniforms[k];
      if (type === gl.SAMPLER_2D) { gl.activeTexture(gl.TEXTURE0 + unit); gl.bindTexture(gl.TEXTURE_2D, v); gl.uniform1i(loc, unit); unit += 1; }
      else if (type === gl.FLOAT_VEC2) gl.uniform2f(loc, v ? v[0] : 0, v ? v[1] : 0);
      else if (type === gl.INT) gl.uniform1i(loc, v || 0);
      else gl.uniform1f(loc, v || 0);
    }
    gl.activeTexture(gl.TEXTURE0);
    gl.bindFramebuffer(gl.FRAMEBUFFER, target ? target.fb : null);
    if (view) gl.viewport(...view); else gl.viewport(0, 0, target ? target.w : this.canvas.width, target ? target.h : this.canvas.height);
    gl.drawArrays(gl.TRIANGLES, 0, 3);
  }

  copy(tex, target, view, shift, scale) { this.pass(this.program('copy', () => COPY), target, { src: tex, shift, scale: scale || 1 }, view); }

  /* Put one effect on a sheet; returns a new sheet and frees the old. */
  effect(e, from, time, pulse, key, ran = gone(e, time)) {
    const def = defOf(e.id), { w, h } = from, unit = Math.min(w, h), out = this.take(w, h);
    const u = { ...e.p, ...ran, src: from.tex, size: [w, h], unit, time, pulse, drive: e.kick === 'off' ? 1 : pulse, strength: e.strength };
    let tapes = [], past;
    if (def.mips) this.filter(from.tex, true);
    if (def.area) this.areaFor(e, u, w, h);
    if (def.before) {
      // The tape has the same number of lines whatever size is drawn, so preview and render look alike.
      const k = Math.min(def.lines || 480, def.most ? unit * def.most : Infinity) / unit; u.tape = [Math.round(w * k), Math.round(h * k)];
      // One pass, or several after each other: each reads the one before as tex, and any of them as t0, t1 ...
      [].concat(def.before).forEach((text, i) => { const t = this.take(...u.tape); this.pass(this.program(`${e.id} before${i || ''}`, () => beforeSource(def, text)), t, u); tapes.push(t); u.tex = u['t' + i] = t.tex; });
    }
    if (def.history) {
      past = this.history.get(key);
      if (past && (past.t.w !== w || past.t.h !== h)) { this.give(past.t); this.history.delete(key); past = null; }
      if (!past) { past = { t: this.take(w, h), time: -9 }; this.history.set(key, past); }
      const dt = time - past.time; u.prev = past.t.tex; u.dt = dt > 0 && dt < 0.25 ? dt : 0;
    }
    const ring = def.echo ? this.echoes(def, u, key, from, time, e.kick) : null;
    this.pass(this.program(e.id, () => source(def)), out, u);
    if (def.mips) this.filter(from.tex, false);
    for (const t of tapes) this.give(t);
    if (past) { this.copy(out.tex, past.t); past.time = time; past.used = this.frame; }
    if (ring) this.remember(ring, from, time);
    this.give(from);
    return out;
  }

  /* The area an effect works on (js/area.js), as the shader wants it: the small picture, its middle and how far it reaches from there
     in parts of the short side. bare: 0 = painted, 1 = nothing painted, an oval stands in, 2 = painted but not read yet. */
  areaFor(e, u, w, h) {
    const gl = this.gl, unit = Math.min(w, h), a = e.area;
    u.below = this.below || u.src; u.plate = this.below ? 1 : 0;
    u.area = u.src; u.bare = a ? 2 : 1; u.mid = [0.5 * w / unit, 0.5 * h / unit]; u.reach = 0.3;
    if (!a) return;
    const [x0, y0, x1, y1] = a.box;
    u.mid = [(x0 + x1) / 2 * w / unit, (1 - (y0 + y1) / 2) * h / unit]; u.reach = Math.max(0.02, Math.hypot((x1 - x0) * w, (y1 - y0) * h) / 2 / unit);
    const pic = pictureOf(a.png, () => { if (this.onready) this.onready(); }); if (!pic) return;
    let t = this.areas.get(a.png);
    if (!t) {
      if (this.areas.size > 12) { for (const old of this.areas.values()) gl.deleteTexture(old); this.areas.clear(); }
      t = this.texture(); gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, gl.RGBA, gl.UNSIGNED_BYTE, pic); this.areas.set(a.png, t);
    }
    u.area = t; u.bare = 0;
  }

  /* s: the look's own second, where its markers lie. alpha: how much of it there is just now, beside its own strength */
  look(l, from, time, pulseOf, key, s, hear, alpha = 1) {
    const list = chain(l), amount = list.length ? settle(l, s, time, hear).amount * alpha : 0;
    if (amount <= 0) return from;
    let clean = null, pic = from;
    if (amount < 1) { clean = this.take(from.w, from.h); this.copy(from.tex, clean); }
    list.forEach((e, i) => { const now = settle(e, s, time, hear); if (now.strength > 0) pic = this.effect(now, pic, time, pulseOf(e.kick), `${key} ${i} ${e.id}`, gone(e, time, s, hear)); });
    if (clean) {
      const out = this.take(pic.w, pic.h);
      this.pass(this.program('blend', () => BLEND), out, { src: pic.tex, clean: clean.tex, strength: amount });
      this.give(pic); this.give(clean); pic = out;
    }
    return pic;
  }

  /* Draw time t of project p. f = layersAt(p, t); the pictures are already in the slots. */
  draw(p, t, f, plain) {
    if (this.lost) return;
    this.sweep(); this.song = p.song;
    const W = this.canvas.width, H = this.canvas.height, fitMode = { fill: 0, fit: 1, blur: 2 }[p.fit];
    const pulses = {}, hear = this.hearing(p), pulseOf = (m) => (pulses[m] ??= hear(m, false, t));
    const sheets = f.layers.map((l, i) => {
      const clip = p.clips[l.clip], own = clip.fractal && this.fractal(clip, p, t, clipStart(p, l.clip), p.cuts[l.clip], W, H, pulseOf, l.src), s = own || this.slots[i], at = placeOf(clip), sheet = this.take(W, H);
      this.filter(s.tex, fitMode === 2);
      this.pass(this.program('fit', () => FIT), sheet, { a: s.tex, sa: [s.w, s.h], size: [W, H], fitMode, zoom: zoomAt(p, l.clip, t) * at.scale, placed: clip.place ? 1 : 0, shift: [at.x, -at.y], turn: at.turn * Math.PI / 180, dark: 1 - (clip.opacity ?? 1) }); // a clip in the main row has nothing under it: less of it is darker
      return plain ? sheet : this.look(clip.look, sheet, t, pulseOf, 'clip' + clip.id, ownSecond(clip, clipStart(p, l.clip), t), hear);
    });
    let s = sheets[0];
    if (!s) { s = this.take(W, H); const gl = this.gl; gl.bindFramebuffer(gl.FRAMEBUFFER, s.fb); gl.clearColor(0, 0, 0, 1); gl.clear(gl.COLOR_BUFFER_BIT); } // a gap between clips
    if (sheets[1]) { s = this.transition(transitionAt(p, f.layers[0].clip).type, sheets[0], sheets[1], f.x, t); this.give(sheets[0]); this.give(sheets[1]); }
    for (const o of f.over) {
      if (o.item.kind === 'fx') { const l = o.item.look; if (!plain && l && o.alpha > 0) s = this.look(l, s, t, pulseOf, 'over' + o.item.id, ownSecond(o.item, o.item.start, t), hear, o.alpha); } // an effect on all that is drawn so far
      else if (!o.item.clear) s = this.over(s, o, t, pulseOf, plain, p);
    }
    if (!plain) s = this.look(p.look, s, t, pulseOf, 'all', t, hear);
    for (const o of f.over) if (o.item.clear) s = this.over(s, o, t, pulseOf, plain, p);
    if (!plain && finishing(p.finish)) s = this.look({ colour: p.finish, filter: null, fx: [], amount: 1 }, s, t, pulseOf, 'finish', t, hear); // over everything
    this.copy(s.tex, null);
    this.give(s);
  }

  /* One layer on top of a sheet; returns a new sheet and frees the old. */
  over(base, { item: i, alpha, src }, time, pulseOf, plain, p) {
    const own = i.fractal && this.fractal(i, p, time, i.start, i.end, ...sizeFor(i.scale, base.w, base.h), pulseOf, src), slot = i.fractal ? own || {} : this.slots[2 + i.lane];
    if (!slot.key || slot.item !== i.id || alpha <= 0) return base; // its picture is not here yet
    const { w: W, h: H } = base, [w, h] = own ? [W, H] : baseSize(i.kind, slot.w, slot.h, slot.k, W, H);
    // Drawn no larger than it is seen, in few sizes so that pinching does not fill the memory.
    const q = (i.scale > 1 ? 2 : i.scale > 0.5 ? 1 : 0.5) * Math.min(1, 2048 / Math.max(w, h) / 2), sheet = this.take(Math.max(2, Math.round(w * q)), Math.max(2, Math.round(h * q)));
    this.pass(this.program('fit', () => FIT), sheet, { a: slot.tex, sa: [sheet.w, sheet.h], size: [sheet.w, sheet.h], fitMode: 0, zoom: 1 });
    const at = { size: [W, H], centre: [(0.5 + i.x) * W, (0.5 - i.y) * H], half_: [Math.max(0.5, w * i.scale / 2), Math.max(0.5, h * i.scale / 2)], turn: i.turn * Math.PI / 180 };
    let under = null; // an effect on this layer may let what lies below show
    if (!plain && parts(i.look).some((e) => defOf(e.id).area && (e.p.under > 0 || (e.keys && e.keys.under) || (e.mod && e.mod.under)))) { under = this.take(sheet.w, sheet.h); this.pass(this.program('under', () => UNDER), under, { base: base.tex, ...at }); this.below = under.tex; }
    const pic = plain ? sheet : this.look(i.look, sheet, time, pulseOf, 'over' + i.id, ownSecond(i, i.start, time), this.hearing(p)), out = this.take(W, H);
    this.below = null; if (under) this.give(under);
    this.pass(this.program('over', () => OVER), out, { base: base.tex, pic: pic.tex, mask: slot.tex, ...at, alpha, mode: Math.max(0, BLENDS.findIndex(([b]) => b === i.blend)), masked: slot.alpha ? 1 : 0 });
    this.give(pic); this.give(base);
    return out;
  }

  // ---------- fractals ----------
  /* The program for one shape, or null while it is being made. That takes a phone a moment, so it is done beside everything else
     and onready() tells when; the render waits for it. */
  shape(id, now) {
    const gl = this.gl; let s = this.shapes.get(id);
    if (s && s.bad) return null;
    if (!s) {
      if (this.shapes.size >= 8) { const [old, x] = [...this.shapes].sort((a, b) => a[1].used - b[1].used)[0]; gl.deleteProgram(x.p); this.shapes.delete(old); }
      s = { p: gl.createProgram(), u: null, used: performance.now() };
      for (const [type, src] of [[gl.VERTEX_SHADER, VERT], [gl.FRAGMENT_SHADER, shaderOf(id)]]) { const x = gl.createShader(type); gl.shaderSource(x, src); gl.compileShader(x); gl.attachShader(s.p, x); gl.deleteShader(x); }
      gl.linkProgram(s.p); this.shapes.set(id, s);
    }
    s.used = performance.now();
    if (s.u) return s;
    if (!now && this.side && !gl.getProgramParameter(s.p, this.side.COMPLETION_STATUS_KHR)) {
      this.waiting ??= setInterval(() => { if (this.lost || ![...this.shapes.values()].some((x) => !x.u && !x.bad && !gl.getProgramParameter(x.p, this.side.COMPLETION_STATUS_KHR))) { clearInterval(this.waiting); this.waiting = null; if (this.onready) this.onready(); } }, 50);
      return null;
    }
    if (!gl.getProgramParameter(s.p, gl.LINK_STATUS)) { if (gl.isContextLost()) return null; s.bad = true; console.warn('fractal', id, gl.getProgramInfoLog(s.p)); if (this.onbad) this.onbad(id); return null; }
    s.u = Object.fromEntries(UNIFORMS.map((n) => [n, gl.getUniformLocation(s.p, n)]));
    return s;
  }
  /* A fractal clip or layer as a picture of about w x h, kept for as long as it stays the same. It is drawn in strips, so that no single
     piece of work is so long that a phone takes the graphics away. */
  hearing(p) {
    const hear = (src, slow, t) => { if (SOUNDS.includes(src)) return this.heard ? this.heard(p, t, src, slow) : 0; const v = pulseAt(p.song, t, src); return slow ? v ** 0.4 : v; };
    hear.bar = 4 * period(p.song); hear.id = [this.heardId, p.song.bpm, p.song.offset, p.song.barShift, p.song.start, JSON.stringify(p.song.meters || 0)].join(); return hear;
  }
  fractal(item, p, t, from, to, w, h, pulseOf, src) {
    const f = item.fractal, live = this.effort === 'play', key = 'fractal ' + item.id, e = EFFORT[this.effort], k = live ? this.ease : 1, had = this.history.get(key);
    this.part = this.frame; // seen just now
    const W = Math.max(2, Math.round(w * k)), H = Math.max(2, Math.round(h * k)), give = (x) => { x.used = this.frame; return { tex: x.t.tex, w: x.t.w, h: x.t.h, alpha: x.alpha, k: 1, key, item: item.id }; };
    // 30 pictures a second are enough for something this heavy
    if (live && had && had.t.w === W && had.t.h === H && t >= had.time && t - had.time < this.gap && had.f === f) return give(had);
    const shot = fractalFrame(settled(f, src, t, this.hearing(p)), { beats: beatAt(p.song, t), x: Math.min(1, Math.max(0, (t - from) / (to - from))), pulse: pulseOf(f.kick) }), is = JSON.stringify([shot, W, H, e]);
    if (had && had.is === is) return give(had);
    const s = this.shape(shot.shape, this.effort === 'quick' || this.effort === 'fine');
    if (!s) return had ? give(had) : null;
    let x = had;
    if (!x || x.t.w !== W || x.t.h !== H) { if (x) this.give(x.t); x = { t: this.take(W, H) }; this.history.set(key, x); }
    this.trace(s, x.t, shot, e);
    Object.assign(x, { is, f, time: t, alpha: shot.clear });
    return give(x);
  }
  trace(s, t, shot, e, [x0, y0, w, h] = [0, 0, t.w, t.h]) {
    const gl = this.gl, rows = Math.max(8, Math.floor(180000 / w));
    gl.useProgram(s.p); gl.bindFramebuffer(gl.FRAMEBUFFER, t.fb); gl.viewport(x0, y0, w, h); gl.enable(gl.SCISSOR_TEST);
    tell(gl, s.u, shot, e, shot.clear); gl.uniform2f(s.u.uRes, w, h); gl.uniform2f(s.u.uFrom, x0, y0);
    for (let n = 0; n < e.samples; n += 1) {
      gl.uniform2f(s.u.uJitter, e.samples > 1 ? (n % 2) * 0.5 - 0.25 + (n > 1 ? 0.12 : -0.12) : 0, e.samples > 1 ? (n > 1 ? 0.25 : -0.25) + (n % 2 ? -0.12 : 0.12) : 0);
      if (n) { gl.enable(gl.BLEND); gl.blendColor(0, 0, 0, 1 / (n + 1)); gl.blendFunc(gl.CONSTANT_ALPHA, gl.ONE_MINUS_CONSTANT_ALPHA); }
      for (let y = 0; y < h; y += rows) { gl.scissor(x0, y0 + y, w, Math.min(rows, h - y)); gl.drawArrays(gl.TRIANGLES, 0, 3); gl.flush(); }
    }
    gl.disable(gl.BLEND); gl.disable(gl.SCISSOR_TEST);
  }
  /* Small pictures of fractals of one shape, for the panel: list of settings -> ImageData each, or null while the shape is being made. */
  minis(list, N, beats) {
    if (this.lost || !list.length) return null;
    const s = this.shape(kindOf(list[0])); if (!s) return null;
    const gl = this.gl, sheet = this.take(N, N * list.length), px = new Uint8ClampedArray(N * N * list.length * 4);
    list.forEach((f, i) => this.trace(s, sheet, { ...fractalFrame(f, { beats, x: 0.5 }), clear: false }, EFFORT.tile, [0, i * N, N, N]));
    gl.bindFramebuffer(gl.FRAMEBUFFER, sheet.fb); gl.readPixels(0, 0, N, N * list.length, gl.RGBA, gl.UNSIGNED_BYTE, px); this.give(sheet);
    return list.map((_, i) => new ImageData(px.slice(i * N * N * 4, (i + 1) * N * N * 4), N, N)); // already with the top row first
  }

  transition(type, a, b, x, time) {
    const out = this.take(a.w, a.h), def = defOf(type) || defOf('crossfade');
    this.pass(this.program(type, () => source(def)), out, { a: a.tex, b: b.tex, x, size: [a.w, a.h], unit: Math.min(a.w, a.h), time });
    return out;
  }

  black() { const gl = this.gl; gl.bindFramebuffer(gl.FRAMEBUFFER, null); gl.clearColor(0, 0, 0, 1); gl.clear(gl.COLOR_BUFFER_BIT); }

  /* Small live pictures for the tabs, all on one sheet so the phone is asked for pixels only once.
     jobs: [{ effect | transition | plain, a, b, x }] with a and b canvases; returns ImageData per job */
  tiles(jobs, N, time, pulse) {
    if (this.lost || !jobs.length) return [];
    const gl = this.gl, sheet = this.take(N * jobs.length, N);
    const tex = (c) => {
      let t = this.thumbs.get(c);
      if (!t) {
        if (this.thumbs.size > 24) { for (const old of this.thumbs.values()) gl.deleteTexture(old); this.thumbs.clear(); }
        t = this.texture(); gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, gl.RGBA, gl.UNSIGNED_BYTE, c); this.thumbs.set(c, t);
      }
      return t;
    };
    const fit = (c, shift) => { const s = this.take(N, N); this.pass(this.program('fit', () => FIT), s, { a: tex(c), sa: [1, 1], size: [1, 1], fitMode: 0, zoom: 1 }); if (!shift) return s; const m = this.take(N, N); this.copy(s.tex, m, null, shift, 0.7); this.give(s); return m; };
    jobs.forEach((j, i) => {
      let s;
      if (j.transition) { const a = fit(j.a), b = fit(j.b); s = this.transition(j.transition, a, b, j.x, time); this.give(a); this.give(b); }
      else { s = fit(j.a, j.effect && defOf(j.effect.id).moving ? [Math.sin(time * 5) * 0.14, Math.cos(time * 3.1) * 0.08] : null); if (j.effect) s = this.effect(j.effect, s, time, j.effect.kick === 'off' ? 0 : pulse, 'tile ' + j.effect.id); if (j.look) s = this.look(j.look, s, time, () => pulse, 'tile look ' + i, time, () => 0); }
      this.copy(s.tex, sheet, [i * N, 0, N, N]); this.give(s);
    });
    const px = new Uint8ClampedArray(N * jobs.length * N * 4);
    gl.bindFramebuffer(gl.FRAMEBUFFER, sheet.fb); gl.readPixels(0, 0, N * jobs.length, N, gl.RGBA, gl.UNSIGNED_BYTE, px); this.give(sheet);
    return jobs.map((_, i) => { const d = new ImageData(N, N); for (let y = 0; y < N; y += 1) { const a = ((N - 1 - y) * N * jobs.length + i * N) * 4; d.data.set(px.subarray(a, a + N * 4), y * N * 4); } return d; });
  }
}
