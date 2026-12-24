/* Draws one finished frame: clips fitted to the canvas, the transition, then VHS.
   The preview and the render use this same code, only at different sizes. */

const VERT = `#version 300 es
out vec2 uv; void main(){ vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2); uv=p; gl_Position=vec4(p*2.-1.,0.,1.); }`;

const HEAD = `#version 300 es
precision highp float; precision highp int; in vec2 uv; out vec4 o;
uint pcg(uint v){ uint s=v*747796405u+2891336453u; uint w=((s>>((s>>28u)+4u))^s)*277803737u; return (w>>22u)^w; }
// Whole-number noise: the same on every graphics chip, so phone and PC give the same picture.
float rnd(ivec3 p){ return float(pcg(uint(p.x)+pcg(uint(p.y)+pcg(uint(p.z)))))/4294967295.; }
float wave(float x,int k,int s){ float i=floor(x),f=x-i; f=f*f*(3.-2.*f); return mix(rnd(ivec3(int(i),k,s)),rnd(ivec3(int(i)+1,k,s)),f)*2.-1.; }
`;

const MIX = HEAD + `
uniform sampler2D a,b; uniform vec2 sa,sb,size; uniform float amount; uniform int fitMode;
vec3 pic(sampler2D t,vec2 s){
  vec2 p=uv-.5; float pic=s.x/s.y, out_=size.x/size.y;
  vec2 cover=pic>out_?vec2(out_/pic,1.):vec2(1.,pic/out_);
  vec2 contain=pic>out_?vec2(1.,pic/out_):vec2(out_/pic,1.);
  vec2 c=p*(fitMode==0?cover:contain)+.5; c.y=1.-c.y;
  if(fitMode==0) return textureLod(t,c,0.).rgb;
  if(all(greaterThanEqual(c,vec2(0.)))&&all(lessThanEqual(c,vec2(1.)))) return textureLod(t,c,0.).rgb;
  if(fitMode==1) return vec3(0.);
  vec2 q=p*cover*.9+.5; q.y=1.-q.y; vec3 sum=vec3(0.); float lod=log2(max(s.x,s.y)/28.);
  for(int i=0;i<12;i++){ float r=sqrt((float(i)+.5)/12.)*.07,g=float(i)*2.39996; sum+=textureLod(t,q+vec2(cos(g),sin(g))*r,lod).rgb; }
  return sum/12.*.55;
}
void main(){ vec3 c=pic(a,sa); if(amount>0.) c=mix(c,pic(b,sb),amount); o=vec4(c,1.); }`;

/* What the tape can hold: a sharp-ish brightness and a very soft colour (as Y, I, Q). */
const RECORD = HEAD + `
uniform sampler2D src; uniform vec2 tape; uniform float age,bleed;
vec3 yiq(vec3 c){ return vec3(dot(c,vec3(.299,.587,.114)),dot(c,vec3(.596,-.274,-.322)),dot(c,vec3(.211,-.523,.312))); }
void main(){
  float px=1./tape.x, ly=mix(.35,1.7,age), lc=(1.5+bleed*mix(3.,13.,age)); vec3 s=vec3(0.); vec2 w=vec2(0.);
  for(int i=-6;i<=6;i++){ float x=float(i); float g=exp(-x*x/8.);
    s.x+=yiq(texture(src,uv+vec2(x*ly*.5*px,0.)).rgb).x*g; w.x+=g;
    s.yz+=yiq(texture(src,uv+vec2(x*lc*.5*px-lc*.6*px,-1.5/tape.y*age)).rgb).yz*g; w.y+=g; }
  o=vec4(s.x/w.x,s.yz/w.y*.8+.5,1.);
}`;

/* What the worn machine makes of it on the way back. */
const PLAY = HEAD + `
uniform sampler2D tex,clean; uniform vec2 tape; uniform float age,noise_,wobble,damage,pulse,strength,time;
vec3 rgb(vec3 y){ return vec3(y.x+.956*y.y+.621*y.z,y.x-.272*y.y-.647*y.z,y.x-1.106*y.y+1.703*y.z); }
void main(){
  int fr=int(floor(time*30.+.001)); float line=floor(uv.y*tape.y); int L=int(line); float y=(line+.5)/tape.y;
  float wear=age*age;
  // the picture will not stand still: slow sway, line jitter
  float sx=wave(y*3.+time*1.7,1,0)*wobble*(.0015+.006*wear)+wave(y*60.+time*31.,2,0)*wobble*(.0004+.0022*age)
          +(rnd(ivec3(L,fr,3))-.5)*wobble*.0035*wear;
  float bob=wave(time*2.3,4,0)*wobble*.0035*wear;
  // where the heads change over, at the bottom edge
  float hs=smoothstep(.012+.028*age,0.,y)*step(.08,age); sx+=hs*(.03+.09*rnd(ivec3(fr/2,5,0)))*(.4+.6*rnd(ivec3(L,fr,6)));
  // a band of bad tracking wandering through; it jumps in on the beat
  float amt=damage*smoothstep(.25,1.,age)+pulse*(.35+.65*damage);
  float by=fract(.2+time*.043+wave(time*.3,7,0)*.3+pulse*.12), bh=.03+.05*damage+.06*pulse;
  float band=amt*smoothstep(bh,0.,abs(y-by)); float tear=(rnd(ivec3(L/3,fr,8))-.3)*band*.075; sx+=tear;
  float roll=pulse*(.35+.65*wobble)*.022*sin(y*9.+time*40.); sx+=roll;
  vec2 p=vec2(uv.x+sx,uv.y+bob); p=clamp(p,vec2(.001),vec2(.999));
  vec2 px=1./tape;
  vec3 c=texture(tex,p).xyz; float before=texture(tex,p-vec2(2.6*px.x,0.)).x, after=texture(tex,p+vec2(2.*px.x,0.)).x;
  c.x+=(c.x-before)*(.28+.5*age)+(c.x-after)*.18;           // the machine's own sharpening, with its halo
  float ghost=texture(tex,p-vec2(.022,0.)).x; c.x=mix(c.x,ghost,.07*wear);
  vec2 q=c.yz-.5; q/=.8;
  // noise: fine and streaked in brightness, blotchy in colour
  int cx=int(uv.x*tape.x); float n=noise_*(.02+.13*age)*(1.25-.6*c.x);
  float fine=rnd(ivec3(cx,L,fr))-.5, streak=rnd(ivec3(cx/5,L,fr+99))-.5;
  c.x+=(fine*.75+streak*.65)*n;
  float bx=uv.x*tape.x/11.; ivec2 bl=ivec2(int(bx),L/3); float f=fract(bx);
  vec2 cn=mix(vec2(rnd(ivec3(bl,fr+7)),rnd(ivec3(bl,fr+8))),vec2(rnd(ivec3(bl+ivec2(1,0),fr+7)),rnd(ivec3(bl+ivec2(1,0),fr+8))),f)-.5;
  q+=cn*noise_*(.02+.2*wear);
  q*=1.+(rnd(ivec3(L/2,fr,12))-.5)*.5*wear;
  // snow in the bad band and at the head change
  float snow=max(band,hs*.8); float sn=rnd(ivec3(cx/4,L,fr+31));
  c.x+=step(1.-.38*snow,sn)*(.35+.6*rnd(ivec3(cx/9,L,fr+32))); q*=1.-.75*clamp(snow,0.,1.);
  // drop-outs: the oxide is gone, the line flashes white with a tail
  if(rnd(ivec3(L,fr,21))<damage*(.0008+.016*wear)+pulse*damage*.02){ float x0=rnd(ivec3(L,fr,22)),len=.02+.16*rnd(ivec3(L,fr,23)); float d=(uv.x-x0)/len; if(d>0.&&d<1.) c.x+=(1.-d)*(1.-d)*.85; }
  // faded: weak colour, milky blacks, dull whites, a cast
  q*=mix(1.02,.5,wear); q+=vec2(.018,-.006)*age; c.x=mix(c.x,.07+c.x*.82,age);
  c.x*=1.+wave(time*5.,13,0)*.05*wear;
  vec3 r=rgb(vec3(c.x,q)); r*=1.-.07*age*(.5-.5*cos(uv.y*tape.y*6.28318));
  o=vec4(mix(texture(clean,uv).rgb,clamp(r,0.,1.),strength),1.);
}`;

const COPY = HEAD + `uniform sampler2D src; void main(){ o=vec4(texture(src,uv).rgb,1.); }`;

export class Compositor {
  constructor(canvas) {
    this.canvas = canvas;
    this.lost = false;
    canvas.addEventListener('webglcontextlost', (e) => { e.preventDefault(); this.lost = true; });
    canvas.addEventListener('webglcontextrestored', () => { this.init(); this.lost = false; if (this.onrestore) this.onrestore(); });
    this.init();
  }

  init() {
    const gl = this.gl = this.gl || this.canvas.getContext('webgl2', { alpha: false, antialias: false, depth: false, stencil: false, powerPreference: 'high-performance' });
    if (!gl) throw new Error('This browser has no WebGL2, which the effects need.');
    gl.bindVertexArray(gl.createVertexArray());
    this.progs = {};
    for (const [k, src] of Object.entries({ mix: MIX, record: RECORD, play: PLAY, copy: COPY })) this.progs[k] = this.program(src);
    this.slots = [0, 1].map(() => ({ tex: this.texture(), w: 1, h: 1, key: null }));
    this.comp = this.target(); this.tape = this.target();
  }

  program(frag) {
    const gl = this.gl, p = gl.createProgram();
    for (const [type, src] of [[gl.VERTEX_SHADER, VERT], [gl.FRAGMENT_SHADER, frag]]) {
      const s = gl.createShader(type); gl.shaderSource(s, src); gl.compileShader(s); gl.attachShader(p, s);
      if (!gl.getShaderParameter(s, gl.COMPILE_STATUS) && !gl.isContextLost()) throw new Error('effect did not compile: ' + gl.getShaderInfoLog(s));
    }
    gl.linkProgram(p);
    const u = {};
    for (let i = 0, n = gl.getProgramParameter(p, gl.ACTIVE_UNIFORMS); i < n; i += 1) { const x = gl.getActiveUniform(p, i); u[x.name] = [gl.getUniformLocation(p, x.name), x.type]; }
    return { p, u };
  }

  texture() {
    const gl = this.gl, t = gl.createTexture();
    gl.bindTexture(gl.TEXTURE_2D, t);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.LINEAR); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.LINEAR);
    return t;
  }

  target() { return { tex: this.texture(), fb: this.gl.createFramebuffer(), w: 0, h: 0 }; }

  sized(t, w, h) {
    if (t.w === w && t.h === h) return t;
    const gl = this.gl;
    gl.bindTexture(gl.TEXTURE_2D, t.tex); gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA8, w, h, 0, gl.RGBA, gl.UNSIGNED_BYTE, null);
    gl.bindFramebuffer(gl.FRAMEBUFFER, t.fb); gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, gl.TEXTURE_2D, t.tex, 0);
    t.w = w; t.h = h;
    return t;
  }

  /* key tells pictures apart, so a frame shown twice is only sent once */
  upload(slot, source, key) {
    const s = this.slots[slot], gl = this.gl;
    if (this.lost || s.key === key) return;
    gl.bindTexture(gl.TEXTURE_2D, s.tex);
    gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, gl.RGBA, gl.UNSIGNED_BYTE, source);
    s.w = source.width; s.h = source.height; s.key = key; s.mips = false;
  }

  pass(name, target, uniforms) {
    const gl = this.gl, { p, u } = this.progs[name];
    gl.useProgram(p);
    let unit = 0;
    for (const [k, v] of Object.entries(uniforms)) {
      if (!u[k]) continue;
      const [loc, type] = u[k];
      if (type === gl.SAMPLER_2D) { gl.activeTexture(gl.TEXTURE0 + unit); gl.bindTexture(gl.TEXTURE_2D, v); gl.uniform1i(loc, unit); unit += 1; }
      else if (type === gl.FLOAT_VEC2) gl.uniform2f(loc, v[0], v[1]);
      else if (type === gl.INT) gl.uniform1i(loc, v);
      else gl.uniform1f(loc, v);
    }
    gl.activeTexture(gl.TEXTURE0);
    gl.bindFramebuffer(gl.FRAMEBUFFER, target ? target.fb : null);
    gl.viewport(0, 0, target ? target.w : this.canvas.width, target ? target.h : this.canvas.height);
    gl.drawArrays(gl.TRIANGLES, 0, 3);
  }

  /* f: { mix, fit, fx, pulse, time } */
  draw(f) {
    if (this.lost) return;
    const gl = this.gl, W = this.canvas.width, H = this.canvas.height, [a, b] = this.slots, fx = f.fx;
    const fit = { fill: 0, fit: 1, blur: 2 }[f.fit];
    if (fit === 2) for (const s of f.mix > 0 ? [a, b] : [a]) if (!s.mips) {
      gl.bindTexture(gl.TEXTURE_2D, s.tex); gl.generateMipmap(gl.TEXTURE_2D);
      gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.LINEAR_MIPMAP_LINEAR); s.mips = true;
    }
    if (fit !== 2) for (const s of [a, b]) { gl.bindTexture(gl.TEXTURE_2D, s.tex); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.LINEAR); }
    const on = fx && fx.on && fx.strength > 0;
    const mixU = { a: a.tex, b: b.tex, sa: [a.w, a.h], sb: [b.w, b.h], size: [W, H], amount: f.mix, fitMode: fit };
    if (!on) { this.pass('mix', null, mixU); return; }
    this.sized(this.comp, W, H);
    this.pass('mix', this.comp, mixU);
    // The tape has the same number of lines whatever size is drawn, so preview and render look alike.
    const k = 480 / Math.min(W, H), tw = Math.round(W * k), th = Math.round(H * k);
    this.sized(this.tape, tw, th);
    this.pass('record', this.tape, { src: this.comp.tex, tape: [tw, th], age: fx.age, bleed: fx.bleed * 1.4 });
    this.pass('play', null, {
      tex: this.tape.tex, clean: this.comp.tex, tape: [tw, th], age: fx.age, noise_: fx.noise * 2, wobble: fx.wobble * 2,
      damage: fx.damage, pulse: f.pulse, strength: fx.strength, time: f.time
    });
  }

  black() { const gl = this.gl; gl.bindFramebuffer(gl.FRAMEBUFFER, null); gl.clearColor(0, 0, 0, 1); gl.clear(gl.COLOR_BUFFER_BIT); }
}
