/* Bandphoto's own tools: what a photo needs before and after a look. Written like Syn's effects (../syn/js/effects.js):
   sliders 0..1, each a GLSL float of the same name, and vec3 effect(vec2 uv) that reads the picture with S(uv).

   Beside what Syn gives (size, unit, time, rnd, cloud, grey ...) a tool has:
     px       how many pixels of this sheet one pixel of the finished full-size picture is (1 at full size, less in the preview).
              Noise and sharpness live in the camera's pixels, so their reach is measured with it; everything else in parts of the picture.
     soft_()  a blurred copy at any reach (the tool asks for mips)
   A slider's third entry says how it is shown: 'pm' = from -100 to +100 with nothing in the middle.
   extra   more uniforms (GLSL text)        feed(e, u, ctx)   fills them in        data()   what it keeps beside its sliders (e.d)
   Tools keep what is brighter than white, so that a later one can bring it back; Syn's filters cut it off. */

export const TOOLHEAD = `
uniform float px;
vec3 lin(vec3 c){ return pow(max(c,0.),vec3(2.2)); }
vec3 enc(vec3 c){ return pow(max(c,0.),vec3(.4545455)); }
float luma(vec3 c){ return dot(c,vec3(.2126,.7152,.0722)); }
vec3 soft_(vec2 p,float r){ float lod=max(0.,log2(max(r*unit*.5,1.))); vec2 d=r*unit/size; vec3 s=textureLod(src,p,lod).rgb*.16;
  for(int i=0;i<12;i++){ float a=float(i)*2.39996,q=sqrt((float(i)+.5)/12.); s+=textureLod(src,p+vec2(cos(a),sin(a))*q*d,lod).rgb*.07; } return s; }
float hueOf(vec3 c){ float mx=max(c.r,max(c.g,c.b)),mn=min(c.r,min(c.g,c.b)),d=mx-mn; if(d<1e-5) return 0.; float h=mx==c.r?(c.g-c.b)/d:mx==c.g?2.+(c.b-c.r)/d:4.+(c.r-c.g)/d; return fract(h/6.); }
float satOf(vec3 c){ float mx=max(c.r,max(c.g,c.b)),mn=min(c.r,min(c.g,c.b)); return mx<1e-5?0.:(mx-mn)/mx; }
vec3 hueRgb(float h){ return clamp(abs(fract(h+vec3(0.,.6667,.3333))*6.-3.)-1.,0.,1.); }
vec3 turnHue(vec3 c,float a){ const vec3 k=vec3(.57735); return c*cos(a)+cross(k,c)*sin(a)+k*dot(k,c)*(1.-cos(a)); }
float sig(float x,float p){ x=clamp(x,0.,1.); float a=pow(x,p),b=pow(1.-x,p); return a/max(a+b,1e-6); }
vec3 sig3(vec3 c,float p){ return vec3(sig(c.r,p),sig(c.g,p),sig(c.b,p))+max(c-1.,0.); }
`;

/* The eight colours of the colour table and where they lie on the wheel (0..1). */
export const HUES = [['Red', 0], ['Orange', 0.0833], ['Yellow', 0.1667], ['Green', 0.3333], ['Aqua', 0.5], ['Blue', 0.6667], ['Purple', 0.75], ['Magenta', 0.8333]];
export const BLENDS = ['Normal', 'Screen', 'Multiply', 'Overlay', 'Soft light', 'Add', 'Darken', 'Lighten', 'Difference'];
export const MAXPTS = 8, MAXGRADS = 4;

/* A smooth curve through points that never turns back (Fritsch and Carlson), as 1024 values. */
export function curveValues(pts, n = 1024) {
  const p = [...pts].sort((a, b) => a[0] - b[0]), k = p.length, out = new Float32Array(n);
  if (k < 2) { for (let i = 0; i < n; i += 1) out[i] = i / (n - 1); return out; }
  const d = [], m = new Array(k);
  for (let i = 0; i < k - 1; i += 1) d.push((p[i + 1][1] - p[i][1]) / Math.max(p[i + 1][0] - p[i][0], 1e-6));
  m[0] = d[0]; m[k - 1] = d[k - 2];
  for (let i = 1; i < k - 1; i += 1) m[i] = d[i - 1] * d[i] <= 0 ? 0 : (d[i - 1] + d[i]) / 2;
  for (let i = 0; i < k - 1; i += 1) {
    if (d[i] === 0) { m[i] = m[i + 1] = 0; continue; }
    const a = m[i] / d[i], b = m[i + 1] / d[i], s = a * a + b * b;
    if (s > 9) { const t = 3 / Math.sqrt(s); m[i] = t * a * d[i]; m[i + 1] = t * b * d[i]; }
  }
  let j = 0;
  for (let i = 0; i < n; i += 1) {
    const x = i / (n - 1);
    if (x <= p[0][0]) { out[i] = p[0][1]; continue; }
    if (x >= p[k - 1][0]) { out[i] = p[k - 1][1]; continue; }
    while (j < k - 2 && x > p[j + 1][0]) j += 1;
    const h = p[j + 1][0] - p[j][0], t = (x - p[j][0]) / h, t2 = t * t, t3 = t2 * t;
    out[i] = Math.min(1, Math.max(0, (2 * t3 - 3 * t2 + 1) * p[j][1] + (t3 - 2 * t2 + t) * h * m[j] + (-2 * t3 + 3 * t2) * p[j + 1][1] + (t3 - t2) * h * m[j + 1]));
  }
  return out;
}
const straight = (pts) => pts.length === 2 && pts[0][0] === 0 && pts[0][1] === 0 && pts[1][0] === 1 && pts[1][1] === 1;
const line = () => [[0, 0], [1, 1]];

/* Sharpening that cannot overshoot: each point is kept between its neighbours' darkest and brightest, a little over. P: the reach of one pixel. */
const sharp = (P) => `vec3 effect(vec2 uv){ vec3 c=S(uv); float on=smoothstep(.15,.5,${P}); if(on<=0.) return c; vec2 d=mix(.6,2.6,radius)*${P}/size;
  vec3 n=S(uv+vec2(0.,d.y)),s=S(uv-vec2(0.,d.y)),e=S(uv+vec2(d.x,0.)),w=S(uv-vec2(d.x,0.)); vec3 b=c*.25+(n+s+e+w)*.125+(S(uv+d)+S(uv-d)+S(uv+vec2(d.x,-d.y))+S(uv+vec2(-d.x,d.y)))*.0625;
  float y=luma(c),df=y-luma(b),yn=luma(n),ys=luma(s),ye=luma(e),yw=luma(w),mn=min(y,min(min(yn,ys),min(ye,yw))),mx=max(y,max(max(yn,ys),max(ye,yw)));
  float y2=y+df*amount*4.*on*smoothstep(mask*.03,mask*.03+.02,abs(df)),sl=(mx-mn)*.2; return c+(clamp(y2,mn-sl,mx+sl)-y); }`;

export const TOOLS = {
  // ------------------------------------------------------------ noise, first of all: what is cleaned here is not made stronger later
  denoise: { name: 'Noise', mips: true,
    params: { fine: ['Grain and noise', 0], speck: ['Colour speckles', 0], keep: ['Keep the detail', 0.5] },
    glsl: `vec3 effect(vec2 uv){ vec3 c=S(uv); float on=smoothstep(.2,.55,px); if(on<=0.) return c; vec2 d=px/size; float y0=luma(c),sg=mix(.012,.11,fine)*mix(1.7,.45,keep),sc=.02+.12*speck;
  vec3 sum=c,cs=c; float w=1.,wc=1.;
  for(int j=-2;j<=2;j++) for(int i=-2;i<=2;i++){ if(i==0&&j==0) continue; vec2 o2=vec2(i,j); float r2=dot(o2,o2);
    vec3 s=textureLod(src,uv+o2*d*1.15,0.).rgb; float dy=luma(s)-y0,k=exp(-r2*.2-dy*dy/(sg*sg)); sum+=s*k; w+=k;
    vec3 t=textureLod(src,uv+o2*d*3.2,1.2).rgb; float dt_=luma(t)-y0,kc=exp(-r2*.12-dt_*dt_/(sc*sc)); cs+=t*kc; wc+=kc; }
  vec3 a=mix(c,sum/w,step(.002,fine)); vec3 b=cs/wc; float ya=luma(a); vec3 q=ya+(b-luma(b)); a=mix(a,q,smoothstep(0.,.25,speck)); return mix(c,a,on); }` },

  // ------------------------------------------------------------ light put on and taken off by hand: points, slopes and a brush
  local: { name: 'Local', mips: true, data: () => ({ pts: [], grads: [], paint: null }),
    params: { reach: ['Brush: how strong', 0.5] },
    idle: (e) => !e.d.pts.length && !e.d.grads.length && !e.d.paint,
    extra: `uniform vec4 pa[${MAXPTS}],pb[${MAXPTS}],pc[${MAXPTS}],pd[${MAXPTS}],ga[${MAXGRADS}],gb[${MAXGRADS}]; uniform int np,ng; uniform sampler2D paint; uniform float painted; uniform vec2 c0,ax,ay;`,
    glsl: `vec3 effect(vec2 uv){ vec3 c=S(uv); vec2 q=uv*size/unit; float ex=0.,co=0.,sa=0.,st=0.,wa=0.;
  for(int i=0;i<${MAXPTS};i++){ if(i>=np) break; vec4 a=pa[i]; float d=length(q-a.xy)/max(a.z,1e-4),w=1.-smoothstep(.3,1.,d);
    if(a.w>0.){ vec3 dc=clamp(c,0.,1.)-pb[i].rgb; w*=exp(-dot(dc,dc)/mix(.5,.01,a.w)); }
    ex+=pc[i].x*w; co+=pc[i].y*w; sa+=pc[i].z*w; st+=pc[i].w*w; wa+=pd[i].x*w; }
  for(int i=0;i<${MAXGRADS};i++){ if(i>=ng) break; vec2 a=ga[i].xy,b=ga[i].zw; float t=dot(q-a,b-a)/max(dot(b-a,b-a),1e-6),w=1.-smoothstep(0.,1.,t); ex+=gb[i].x*w; co+=gb[i].y*w; sa+=gb[i].z*w; wa+=gb[i].w*w; }
  if(painted>.5){ vec2 p=c0+ax*(uv.x-.5)+ay*(uv.y-.5); float m=texture(paint,p).r-.5; ex+=m*2.*mix(.6,3.2,reach); }
  if(ex!=0.) c=enc(lin(c)*exp2(ex*2.));
  if(co!=0.) c=sig3(c,exp2(co*1.2));
  float y=luma(c);
  if(st!=0.){ float a=luma(soft_(uv,.005)),b=luma(soft_(uv,.02)),d1=y-a,d2=a-b; float y2=max(y+(d1*(1.-smoothstep(.08,.25,abs(d1)))*1.7+d2*(1.-smoothstep(.12,.35,abs(d2)))*1.3)*st*1.4,0.); c=mix(c+(y2-y),c*(y2/max(y,1e-3)),smoothstep(0.,.1,y)); y=y2; }
  if(sa!=0.) c=y+(c-y)*max(1.+sa,0.);
  if(wa!=0.){ vec3 g=vec3(1.+.3*wa,1.,1.-.34*wa); c*=g/luma(g); }
  return c; }`,
    feed(e, u, ctx) {
      const A = [], B = [], C = [], D = [], n = Math.min(e.d.pts.length, MAXPTS);
      for (let i = 0; i < MAXPTS; i += 1) {
        const p = e.d.pts[i];
        if (!p || i >= n) { A.push(0, 0, 1, 0); B.push(0, 0, 0, 0); C.push(0, 0, 0, 0); D.push(0, 0, 0, 0); continue; }
        const [x, y] = ctx.toUnit(p.x, p.y);
        A.push(x, y, ctx.len(p.r), p.sel || 0); B.push(...(p.col || [0.5, 0.5, 0.5]), 0); C.push(p.ex || 0, p.co || 0, p.sa || 0, p.st || 0); D.push(p.wa || 0, 0, 0, 0);
      }
      const GA = [], GB = [], m = Math.min(e.d.grads.length, MAXGRADS);
      for (let i = 0; i < MAXGRADS; i += 1) {
        const g = e.d.grads[i];
        if (!g || i >= m) { GA.push(0, 0, 0, 1); GB.push(0, 0, 0, 0); continue; }
        GA.push(...ctx.toUnit(g.x1, g.y1), ...ctx.toUnit(g.x2, g.y2)); GB.push(g.ex || 0, g.co || 0, g.sa || 0, g.wa || 0);
      }
      Object.assign(u, { pa: A, pb: B, pc: C, pd: D, ga: GA, gb: GB, np: n, ng: m, c0: ctx.geo.c0, ax: ctx.geo.ax, ay: ctx.geo.ay });
      u.paint = e.d.paint ? ctx.engine.picture(e.d.paint) : null; u.painted = u.paint ? 1 : 0;
    } },

  // ------------------------------------------------------------ light
  light: { name: 'Light', mips: true,
    params: { exposure: ['Exposure', 0.5, 'pm'], contrast: ['Contrast', 0.5, 'pm'], highlights: ['Highlights', 0.5, 'pm'], shadows: ['Shadows', 0.5, 'pm'], whites: ['Whites', 0.5, 'pm'], blacks: ['Blacks', 0.5, 'pm'] },
    glsl: `vec3 effect(vec2 uv){ vec3 c=S(uv); float g=exp2((exposure-.5)*6.); c=enc(lin(c)*g);
  float sh=(shadows-.5)*2.,hi=(highlights-.5)*2.;
  if(sh!=0.||hi!=0.){ float yb=luma(enc(lin(soft_(uv,.035))*g)),y=luma(c),m=mix(y,yb,.75),ws=pow(clamp(1.-m*1.7,0.,1.),2.),wh=pow(clamp((m-.4)/.6,0.,1.),1.6); c*=exp2(sh*1.7*ws+hi*1.5*wh); }
  float b=(.5-blacks)*.22,w=1.-(whites-.5)*.44; c=(c-b)/max(w-b,.05);
  float k=(contrast-.5)*2.; if(k!=0.) c=sig3(c,exp2(k*1.25));
  return c; }` },

  curve: { name: 'Curve', data: () => ({ m: line(), r: line(), g: line(), b: line() }),
    params: { fade: ['Faded blacks', 0], dull: ['Dull whites', 0] },
    idle: (e) => e.p.fade === 0 && e.p.dull === 0 && ['m', 'r', 'g', 'b'].every((k) => straight(e.d[k])),
    extra: 'uniform sampler2D lut;',
    glsl: `vec3 effect(vec2 uv){ vec3 c=clamp(S(uv),0.,1.),q=c*(1023./1024.)+.5/1024.; c=vec3(texture(lut,vec2(q.r,.5)).r,texture(lut,vec2(q.g,.5)).g,texture(lut,vec2(q.b,.5)).b);
  c+=fade*.22*pow(1.-c,vec3(3.)); c*=1.-dull*.16*c; return c; }`,
    feed(e, u, ctx) {
      const key = JSON.stringify(e.d);
      u.lut = ctx.engine.table('curve', key, () => {
        const m = curveValues(e.d.m), ch = [curveValues(e.d.r), curveValues(e.d.g), curveValues(e.d.b)], out = new Float32Array(1024 * 4);
        const at = (t, x) => { const f = Math.min(1, Math.max(0, x)) * 1023, i = Math.floor(f), j = Math.min(1023, i + 1); return t[i] + (t[j] - t[i]) * (f - i); };
        for (let i = 0; i < 1024; i += 1) { for (let k = 0; k < 3; k += 1) out[i * 4 + k] = at(m, ch[k][i]); out[i * 4 + 3] = 1; }
        return out;
      });
    } },

  // ------------------------------------------------------------ colour
  colour: { name: 'Colour',
    params: { temp: ['Temperature', 0.5, 'pm'], tint: ['Green to magenta', 0.5, 'pm'], vib: ['Vibrance', 0.5, 'pm'], sat: ['Saturation', 0.5, 'pm'] },
    glsl: `vec3 effect(vec2 uv){ vec3 c=S(uv); float t=(temp-.5)*2.,n=(tint-.5)*2.;
  if(t!=0.||n!=0.){ vec3 g=vec3(1.+.45*t+.12*n,1.-.22*n,1.-.5*t+.12*n); c=enc(lin(c)*g/luma(g)); }
  float y=luma(c),v=(vib-.5)*2.,s=(sat-.5)*2.,cs=satOf(clamp(c,0.,1.)); float skin=1.-.55*smoothstep(.07,0.,abs(hueOf(c)-.06))*step(0.,v);
  float k=1.+s+(v>0.?v*1.3*(1.-cs)*(1.-cs)*skin:v*(1.-cs*.5)); return y+(c-y)*max(k,0.); }` },

  hsl: { name: 'Colour by colour', data: () => ({ h: new Array(8).fill(0), s: new Array(8).fill(0), l: new Array(8).fill(0) }), params: {},
    idle: (e) => [...e.d.h, ...e.d.s, ...e.d.l].every((v) => v === 0),
    extra: 'uniform float hh[8],hs[8],hl[8];',
    glsl: `const float HC[9]=float[9](0.,.0833,.1667,.3333,.5,.6667,.75,.8333,1.);
vec3 effect(vec2 uv){ vec3 c=S(uv); float h=hueOf(c),gate=smoothstep(.03,.22,satOf(clamp(c,0.,1.))),dh=0.,ds=0.,dl=0.;
  for(int i=0;i<8;i++){ float a=HC[i],b=HC[i+1]; if(h>=a&&h<b){ float f=(h-a)/(b-a); f=f*f*(3.-2.*f); int j=i==7?0:i+1; dh=mix(hh[i],hh[j],f); ds=mix(hs[i],hs[j],f); dl=mix(hl[i],hl[j],f); } }
  c=turnHue(c,dh*.7854*gate); float y=luma(c); c=y+(c-y)*max(1.+ds*gate,0.); return c*exp2(dl*1.3*gate); }`,
    feed(e, u) { u.hh = e.d.h; u.hs = e.d.s; u.hl = e.d.l; } },

  spot: { name: 'One colour only',
    params: { amount: ['How much', 0], hue: ['Which colour', 0], width: ['How wide', 0.3], darken: ['Darken the rest', 0.2] },
    idle: (e) => e.p.amount === 0,
    glsl: `vec3 effect(vec2 uv){ vec3 c=S(uv); float h=hueOf(c),d=abs(fract(h-hue+.5)-.5),w=mix(.015,.2,width),k=smoothstep(w+.05,w,d)*smoothstep(.06,.24,satOf(clamp(c,0.,1.))); float y=luma(c); return mix(c,mix(vec3(y)*(1.-.6*darken),c,k),amount); }` },

  bw: { name: 'Black and white',
    params: { red: ['Reds', 0.5, 'pm'], yellow: ['Yellows', 0.5, 'pm'], green: ['Greens', 0.5, 'pm'], cyan: ['Cyans', 0.5, 'pm'], blue: ['Blues', 0.5, 'pm'], magenta: ['Magentas', 0.5, 'pm'] },
    idle: (e) => !e.on,
    glsl: `vec3 effect(vec2 uv){ vec3 c=S(uv); float y=luma(c),h=hueOf(c),g=smoothstep(.02,.3,satOf(clamp(c,0.,1.)));
  float v[7]=float[7](red,yellow,green,cyan,blue,magenta,red); float x=h*6.; int i=clamp(int(floor(x)),0,5); float f=fract(x); f=f*f*(3.-2.*f);
  return vec3(y*exp2((mix(v[i],v[i+1],f)-.5)*3.4*g)); }` },

  // ------------------------------------------------------------ detail
  detail: { name: 'Detail', mips: true,
    params: { clarity: ['Clarity', 0.5, 'pm'], structure: ['Structure', 0.5, 'pm'], dehaze: ['Haze', 0.5, 'pm'] },
    glsl: `vec3 effect(vec2 uv){ vec3 c=S(uv); float k=(clarity-.5)*2.,s=(structure-.5)*2.,dz=(.5-dehaze)*2.;
  if(dz!=0.){ vec3 bl=soft_(uv,.04); float dk=min(bl.r,min(bl.g,bl.b)); const vec3 A=vec3(.88); float t=max(1.-dz*.8*clamp(dk/.88,0.,1.),.25); c=(c-A)/t+A; }
  float y=luma(c),o1=0.;
  if(k!=0.){ float d=luma(c)-luma(soft_(uv,.05)); o1+=d*k*.95*(1.-pow(abs(clamp(y,0.,1.)*2.-1.),3.))*(1.-.5*smoothstep(.25,.6,abs(d))); }
  if(s!=0.){ float a=luma(soft_(uv,.004)),b=luma(soft_(uv,.014)),d1=luma(S(uv))-a,d2=a-b; o1+=(d1*(1.-smoothstep(.07,.22,abs(d1)))*1.7+d2*(1.-smoothstep(.1,.3,abs(d2)))*1.3)*s; }
  if(o1==0.) return c; float y2=max(y+o1,0.); return mix(c+(y2-y),c*(y2/max(y,1e-3)),smoothstep(0.,.1,y)); }` },

  // ------------------------------------------------------------ the three-way tint: toning for black and white, grading for colour
  grade: { name: 'Toning',
    params: { shue: ['Shadows: which colour', 0.6, 'hue'], samt: ['Shadows: how much', 0], mhue: ['Middle: which colour', 0.08, 'hue'], mamt: ['Middle: how much', 0], hhue: ['Highlights: which colour', 0.12, 'hue'], hamt: ['Highlights: how much', 0], bal: ['Balance', 0.5, 'pm'] },
    idle: (e) => e.p.samt === 0 && e.p.mamt === 0 && e.p.hamt === 0,
    glsl: `vec3 tintOf(float h){ vec3 t=hueRgb(h); return t-luma(t); }
vec3 effect(vec2 uv){ vec3 c=S(uv); float y=clamp(luma(c),0.,1.),z=pow(y,exp2((.5-bal)*2.)),ws=(1.-z)*(1.-z),wh=z*z,wm=max(1.-ws-wh,0.);
  vec3 t=c+tintOf(shue)*samt*.5*ws*(.25+y)+tintOf(mhue)*mamt*.34*wm+tintOf(hhue)*hamt*.42*wh; t=max(t,0.); float y2=luma(t); return y2>1e-4?t*mix(1.,y/y2,.9):t; }` },

  // ------------------------------------------------------------ the lens
  lens: { name: 'Lens', mips: true,
    params: { vig: ['Dark corners', 0.5, 'pm'], mid: ['How far in', 0.5], feather: ['Soft edge', 0.6], round: ['Round', 0.5], keepb: ['Spare the bright', 0.3], cx: ['Middle: across', 0.5], cy: ['Middle: up', 0.5],
      soften: ['Blur away from the middle', 0], clear: ['Sharp part', 0.4], distort: ['Bulge', 0.5, 'pm'], fringe: ['Colour fringes', 0.5, 'pm'] },
    idle: (e) => e.p.vig === 0.5 && e.p.soften === 0 && e.p.distort === 0.5 && e.p.fringe === 0.5,
    glsl: `vec3 tap(vec2 p,float f,float r2){ if(f==0.) return S(p); vec2 d=(p-.5)*f*r2; return vec3(S(p+d).r,S(p).g,S(p-d).b); }
vec3 effect(vec2 uv){ vec2 s=size/unit,q=(uv-.5)*s; float R=length(s)*.5,r2=dot(q,q)/(R*R),k=(distort-.5)*.5; vec2 p=uv;
  if(k!=0.){ float e=min(s.x,s.y)*.5/R; float n=k>0.?1./(1.+k):1./(1.+k*e*e); p=q*(1.+k*r2)*n/s+.5; }
  float f=(fringe-.5)*.012; vec3 c;
  vec2 m=(uv-vec2(cx,cy))*s; float dm=length(m)/R;
  if(soften>0.){ float rb=soften*.03*smoothstep(clear*.9,clear*.9+.5,dm); if(rb*unit<.6) c=tap(p,f,r2); else { float lod=max(0.,log2(rb*unit*.45)); vec2 d=rb*unit/size; c=vec3(0.);
      for(int i=0;i<24;i++){ float a=float(i)*2.39996,t=sqrt((float(i)+.5)/24.); c+=textureLod(src,p+vec2(cos(a),sin(a))*t*d,lod).rgb; } c/=24.; } }
  else c=tap(p,f,r2);
  float v=(vig-.5)*2.; if(v!=0.){ vec2 e=m/s; float box=length(e)*1.414*length(s)*.5/R,d=mix(box,dm,round); float lo=mix(.15,1.1,mid),w=mix(.04,.7,feather),g=smoothstep(lo-w*.5,lo+w,d);
    float spare=1.-keepb*smoothstep(.55,1.,luma(c))*step(0.,v); c*=exp2(-v*3.2*g*spare); }
  return c; }` },

  // ------------------------------------------------------------ last: sharpness, grain, edges
  sharpen: { name: 'Sharpen',
    params: { amount: ['How much', 0], radius: ['How wide', 0.3], mask: ['Only the edges', 0.3] },
    idle: (e) => e.p.amount === 0, glsl: sharp('px') },
  /* The same on the pixels of the file that is saved, whatever its size: set where the picture is saved. */
  outsharp: { name: 'Sharpen for this size',
    params: { amount: ['How much', 0], radius: ['How wide', 0.15], mask: ['Only the edges', 0.2] },
    idle: (e) => e.p.amount === 0, glsl: sharp('1.') },

  grain: { name: 'Film grain',
    params: { amount: ['How much', 0], gsize: ['Size', 0.35], rough: ['Rough', 0.5], tinted: ['Colour in the grain', 0], where: ['In the dark or in the light', 0.4], vary: ['Another pattern', 0] },
    idle: (e) => e.p.amount === 0,
    glsl: `float gr_(vec2 q,float G,int sd){ float cell=unit/G; if(cell<1.3) return (rnd(ivec3(ivec2(q*unit),sd))-.5)*1.5*min(1.,cell*1.1); return ((cloud(q*G,sd)-.5)*1.7+(cloud(q*G*2.3+3.1,sd+1)-.5)*rough*1.5+(cloud(q*G*.37+1.7,sd+2)-.5)*.5)*.8; }
vec3 effect(vec2 uv){ vec3 c=S(uv); vec2 q=uv*size/unit; float G=mix(3200.,420.,gsize); int sd=int(vary*90.)*3+7; float y=clamp(luma(c),0.,1.);
  float wgt=mix(1.-.75*y,.35+.9*y,where)*(.25+.75*smoothstep(0.,.06,y)); vec3 n=vec3(gr_(q,G,sd)); if(tinted>0.) n=mix(n,vec3(gr_(q+3.3,G,sd+11),gr_(q+7.1,G,sd+23),gr_(q+11.9,G,sd+31)),tinted);
  return c+n*amount*.42*wgt; }` },

  edges: { name: 'Edges and frame',
    params: { burn: ['Burnt edges', 0.5, 'pm'], reach: ['How far in', 0.4], ragged: ['Uneven', 0.3], frame: ['Frame', 0], shade: ['Frame: black to white', 0] },
    idle: (e) => e.p.burn === 0.5 && e.p.frame === 0,
    glsl: `vec3 effect(vec2 uv){ vec3 c=S(uv); vec2 q=uv*size/unit,e=min(uv,1.-uv)*size/unit; float d=min(e.x,e.y),n=cloud(q*5.,71)*.6+cloud(q*14.,72)*.4,b=(burn-.5)*2.;
  if(b!=0.){ float w=mix(.03,.42,reach),k=1.-smoothstep(0.,w,d*(1.+(n-.5)*1.6*ragged)+e.x*e.y*2.); k*=k; c=b>0.?c*exp2(-b*4.*k):mix(c,vec3(1.),-b*k); }
  float fw=frame*.09; if(fw>0.) c=mix(c,vec3(shade),smoothstep(fw+1.2/unit,fw-1.2/unit,d)); return c; }` }
};
for (const [id, d] of Object.entries(TOOLS)) { d.id = id; d.kind = 'tool'; }

/* A picture laid over the photo: the band's logo, or a texture. Two of them, each with its own picture. */
const overlay = (name, start) => ({ name, kind: 'tool', data: () => ({ pic: null, mode: start.mode, invert: false }),
  params: { opacity: ['Opacity', start.opacity], scale: ['Size', start.scale], ox: ['Across', 0.5], oy: ['Up', start.oy], turn_: ['Turn', 0.5, 'pm'], white: ['Make it white or black', 0.5, 'pm'] },
  idle: (e) => !e.d.pic || e.p.opacity === 0,
  extra: 'uniform sampler2D pic; uniform vec2 ps; uniform int mode,inv; uniform float alpha_;',
  glsl: `vec3 effect(vec2 uv){ vec3 b=clamp(S(uv),0.,1.); vec2 s=size/unit,q=(uv-vec2(ox,oy))*s; float a=(turn_-.5)*6.28318,co=cos(a),si=sin(a); q=vec2(q.x*co+q.y*si,-q.x*si+q.y*co);
  float w=mix(.05,2.2,scale)*s.x; vec2 half_=vec2(w,w*ps.y/ps.x)*.5,p=q/half_*.5+.5; if(any(lessThan(p,vec2(0.)))||any(greaterThan(p,vec2(1.)))) return b;
  vec4 t=texture(pic,p); if(inv==1) t.rgb=1.-t.rgb; float wt=(white-.5)*2.; t.rgb=wt>0.?mix(t.rgb,vec3(1.),wt):mix(t.rgb,vec3(0.),-wt); float al=mix(1.,t.a,alpha_)*opacity; vec3 r=t.rgb;
  if(mode==1) r=1.-(1.-b)*(1.-t.rgb); else if(mode==2) r=b*t.rgb; else if(mode==3) r=mix(2.*b*t.rgb,1.-2.*(1.-b)*(1.-t.rgb),step(.5,b)); else if(mode==4) r=(1.-2.*t.rgb)*b*b+2.*t.rgb*b;
  else if(mode==5) r=min(b+t.rgb,1.); else if(mode==6) r=min(b,t.rgb); else if(mode==7) r=max(b,t.rgb); else if(mode==8) r=abs(b-t.rgb);
  return mix(b,r,al); }`,
  feed(e, u, ctx) { const t = ctx.engine.picture(e.d.pic); u.pic = t; if (!t) u.opacity = 0; u.ps = t ? [t.w, t.h] : [1, 1]; u.mode = e.d.mode; u.inv = e.d.invert ? 1 : 0; u.alpha_ = 1; } });
TOOLS.logo = { id: 'logo', ...overlay('Logo', { mode: 1, opacity: 0.9, scale: 0.12, oy: 0.12 }) };
TOOLS.texture = { id: 'texture', ...overlay('Texture', { mode: 3, opacity: 0.5, scale: 0.432, oy: 0.5 }) };
