/* Every filter, FX and transition. To add one, add an entry here; the tabs, sliders, previews and
   the render all follow from it.

   kind    'filter' (how the picture looks), 'fx' (what happens to it), 'transition' (from A to B)
   group   the heading its tile stands under
   params  sliders 0..1, each a GLSL float of the same name: [label, start value]
   glsl    filter/fx:   vec3 effect(vec2 uv)            read the picture with S(uv)
           transition:  vec3 effect(vec2 uv, float x)   A(uv) and B(uv); x goes 0..1 and must give
                        exactly A at 0 and B at 1
   Given: size (pixels), unit (short side, pixels), time (s), pulse (1 on the kick, dying away),
          drive (the same, or 1 when no kick is chosen), rnd(), wave(), cloud(), mir()
   uv runs 0..1 with y upwards. Measure in parts of the picture, never in pixels, or the preview
   and the render will differ.
   kick    what it kicks with to begin with: off | bar | beat | hit (absent = no such choice)
   mips    ask for blurred copies of the picture (textureLod)      before   a pass of its own first, on a sheet called tex (or a list of passes: each reads the one before as tex, and all are there as t0, t1 ...)
   lines   how fine that sheet is (absent = 480 lines)                most    but never more than this many times finer than the picture itself
   history also gets the last finished picture, as last(uv), with dt  hint     shown under the sliders
   area    works on a part of the picture that is painted on it (js/area.js, js/effects-blow.js)
   echo    shows the picture as it was a moment ago (see Rhythm); a slider may have a third entry: how its value is written */

import { dark, darkLooks } from './effects-dark.js';
import { drawn } from './effects-drawn.js';
import { cinema, cinemaLooks } from './effects-cinema.js';
import { films } from './effects-film.js';
import { blow } from './effects-blow.js';
import { clean as cleanArea } from './area.js';
import { SOURCES, valueAt, baseOf, setBase, keyed, cleanMoves } from './fractal.js';

export const HEAD = `#version 300 es
precision highp float; precision highp int; in vec2 uv; out vec4 o;
uint pcg(uint v){ uint s=v*747796405u+2891336453u; uint w=((s>>((s>>28u)+4u))^s)*277803737u; return (w>>22u)^w; }
// Whole-number noise: the same on every graphics chip, so phone and PC give the same picture.
float rnd(ivec3 p){ return float(pcg(uint(p.x)+pcg(uint(p.y)+pcg(uint(p.z)))))/4294967295.; }
float wave(float x,int k,int s){ float i=floor(x),f=x-i; f=f*f*(3.-2.*f); return mix(rnd(ivec3(int(i),k,s)),rnd(ivec3(int(i)+1,k,s)),f)*2.-1.; }
float cloud(vec2 p,int s){ vec2 i=floor(p),f=p-i; f=f*f*(3.-2.*f); ivec2 k=ivec2(i);
  return mix(mix(rnd(ivec3(k,s)),rnd(ivec3(k+ivec2(1,0),s)),f.x),mix(rnd(ivec3(k+ivec2(0,1),s)),rnd(ivec3(k+ivec2(1,1),s)),f.x),f.y); }
vec2 mir(vec2 p){ return 1.-abs(mod(p,2.)-1.); }
float grey(vec3 c){ return dot(c,vec3(.299,.587,.114)); }
`;

const FILM = `
float specks(vec2 uv,int fr,float amount,float cells){ // dust: small ragged spots, new ones every frame
  vec2 p=uv*size/unit*cells; ivec2 c=ivec2(floor(p)); vec2 f=fract(p); if(rnd(ivec3(c,fr))>amount*.09) return 0.;
  vec2 at=.25+.5*vec2(rnd(ivec3(c,fr+1)),rnd(ivec3(c,fr+2))); float r=.03+.13*pow(rnd(ivec3(c,fr+3)),3.);
  vec2 d=f-at; d.x*=1.+rnd(ivec3(c,fr+4)); return smoothstep(r,r*.6,length(d)+.03*wave(atan(d.y,d.x)*3.,c.x,fr)); }
float hair(vec2 uv,int fr,float amount){ int k=fr/4; if(rnd(ivec3(k,71,0))>amount*.45) return 0.;
  vec2 p=uv*size/unit,c=vec2(rnd(ivec3(k,72,0)),rnd(ivec3(k,73,0)))*size/unit; float r=.05+.12*rnd(ivec3(k,74,0)); vec2 d=p-c; float a=atan(d.y,d.x);
  return smoothstep(.0035,.001,abs(length(d)-r-.012*sin(a*3.+float(k))))*step(abs(a-1.),.7+.8*rnd(ivec3(k,75,0))); }
float lines_(vec2 uv,int fr,float amount){ float s=0.; // scratches that run along with the film
  for(int i=0;i<5;i++){ int k=fr/(9+i*7); if(rnd(ivec3(i,k,81))>amount*.8) continue; float x=rnd(ivec3(i,k,82))+wave(time*3.,i,83)*.004;
    s+=smoothstep(.0022,.0004,abs(uv.x-x)*size.x/unit)*(.25+.75*cloud(vec2(uv.y*7.+time*9.,float(i)),84)); } return min(s,1.); }
float grains(vec2 uv,int fr){ vec2 p=uv*size/unit*520.; return cloud(p,fr)+cloud(p*.53,fr+9)-1.; }
vec3 soft(vec2 p,float r){ vec2 d=r*unit/size; return S(p)*.36+(S(p+vec2(d.x,d.y*.4))+S(p-vec2(d.x,d.y*.4))+S(p+vec2(-d.x*.4,d.y))+S(p-vec2(-d.x*.4,d.y)))*.16; }
float corner(vec2 uv){ vec2 p=abs(uv-.5)*size/unit,h=.5*size/unit; return clamp(length((p)/h)/1.414,0.,1.); }
`;

/* For the Rhythm effects: how a number of echoes and a distance in beats are told, and a kept picture laid over what is there. */
const COUNT = (v) => String(1 + Math.round(v * 3)), apart = (v) => 2 ** (Math.round(v * 4) - 4), APART = (v) => ['1/16', '1/8', '1/4', '1/2', '1'][Math.round(v * 4)] + ' beat', UNEVEN = [0.37, -0.52, 0.81, -0.23];
const ECHO = `vec3 lay(vec3 base,sampler2D e,vec2 p,float a,float k){ if(a<=0.) return base; vec2 d=soft*.004*k*vec2(unit)/size; vec3 c=soft>0.?(texture(e,p).rgb*2.+texture(e,p+d).rgb+texture(e,p-d).rgb+texture(e,p+vec2(d.x,-d.y)).rgb+texture(e,p+vec2(-d.x,d.y)).rgb)/6.:texture(e,p).rgb;
  c=mix(c,c.brg,clamp(drift*k*.3,0.,1.)); return mix(mix(base,c,a),max(base,c*min(1.,a*1.6)),light); }
`;

export const EFFECTS = {
  ...films(FILM), // Cinema and Film stock: the picture graded as films of different kinds are: effects-film.js
  // ---------------------------------------------------------------- filters
  vhs: { kind: 'filter', group: 'Tape and TV', name: 'VHS', kick: 'bar',
    params: { age: ['Age', 0.5], bleed: ['Colour bleed', 0.5], hiss: ['Noise', 0.5], wobble: ['Wobble', 0.5], damage: ['Damage', 0.5] },
    before: `uniform vec2 tape;
vec3 yiq(vec3 c){ return vec3(dot(c,vec3(.299,.587,.114)),dot(c,vec3(.596,-.274,-.322)),dot(c,vec3(.211,-.523,.312))); }
void main(){
  float px=1./tape.x, ly=mix(.35,1.7,age), lc=(1.5+bleed*1.4*mix(3.,13.,age)); vec3 s=vec3(0.); vec2 w=vec2(0.);
  for(int i=-6;i<=6;i++){ float x=float(i); float g=exp(-x*x/8.);
    s.x+=yiq(texture(src,uv+vec2(x*ly*.5*px,0.)).rgb).x*g; w.x+=g;
    s.yz+=yiq(texture(src,uv+vec2(x*lc*.5*px-lc*.6*px,-1.5/tape.y*age)).rgb).yz*g; w.y+=g; }
  o=vec4(s.x/w.x,s.yz/w.y*.8+.5,1.);
}`,
    glsl: `uniform sampler2D tex; uniform vec2 tape;
vec3 rgb(vec3 y){ return vec3(y.x+.956*y.y+.621*y.z,y.x-.272*y.y-.647*y.z,y.x-1.106*y.y+1.703*y.z); }
vec3 effect(vec2 uv){ float noise_=hiss*2., wob=wobble*2.;
  int fr=int(floor(time*30.+.001)); float line=floor(uv.y*tape.y); int L=int(line); float y=(line+.5)/tape.y;
  float wear=age*age;
  // the picture will not stand still: slow sway, line jitter
  float sx=wave(y*3.+time*1.7,1,0)*wob*(.0015+.006*wear)+wave(y*60.+time*31.,2,0)*wob*(.0004+.0022*age)
          +(rnd(ivec3(L,fr,3))-.5)*wob*.0035*wear;
  float bob=wave(time*2.3,4,0)*wob*.0035*wear;
  // where the heads change over, at the bottom edge
  float hs=smoothstep(.012+.028*age,0.,y)*step(.08,age); sx+=hs*(.03+.09*rnd(ivec3(fr/2,5,0)))*(.4+.6*rnd(ivec3(L,fr,6)));
  // a band of bad tracking wandering through; it jumps in on the beat
  float amt=damage*smoothstep(.25,1.,age)+pulse*(.35+.65*damage);
  float by=fract(.2+time*.043+wave(time*.3,7,0)*.3+pulse*.12), bh=.03+.05*damage+.06*pulse;
  float band=amt*smoothstep(bh,0.,abs(y-by)); float tear=(rnd(ivec3(L/3,fr,8))-.3)*band*.075; sx+=tear;
  float roll=pulse*(.35+.65*wob)*.022*sin(y*9.+time*40.); sx+=roll;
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
  return r;
}` },

  tv50: { kind: 'filter', group: 'Tape and TV', name: '50s TV', kick: 'off',
    params: { age: ['Age', 0.5], hiss: ['Static', 0.4], ghost: ['Ghosting', 0.5], roll: ['Rolling', 0.3] },
    glsl: `vec3 effect(vec2 uv){
  vec2 q=uv-.5; float b=.10+.12*age; vec2 p=q*(1.+b*dot(q,q)*1.6)+.5; if(any(lessThan(p,vec2(0.)))||any(greaterThan(p,vec2(1.)))) return vec3(.012);
  int fr=int(floor(time*30.+.001)); float lines=260.,fine=smoothstep(1.6,3.2,size.y/260.); // lines only where there are pixels to draw them
  float L=floor(p.y*lines);
  float slip=roll*(step(.93-.2*roll,rnd(ivec3(int(time*1.3),41,0)))*fract(time*1.3)*age+pulse*.35); p.y=fract(p.y+slip); float seam=smoothstep(.03,0.,abs(p.y-.5+.5*sign(slip))) *step(.001,slip);
  p.x+=wave(p.y*9.+time*2.,42,0)*.004*age+(rnd(ivec3(int(L),fr,43))-.5)*.004*age+pulse*roll*.05*wave(p.y*14.,44,fr/2);
  float s=0.,w=0.; for(int i=-3;i<=3;i++){ float g=exp(-float(i*i)/4.); s+=grey(S(p+vec2(float(i)*(.0012+.0022*age)*unit/size.x,0.)))*g; w+=g; } s/=w;
  s+=ghost*.28*(grey(S(p-vec2(.045,0.)))-.35)+ghost*.12*(grey(S(p-vec2(.09,.0)))-.35);
  float hum=.5+.5*sin((p.y+time*.21)*6.283); s*=1.-.16*age*hum;
  s=(s-.5)*(1.15+.35*age)+.5+.02; s+=(rnd(ivec3(int(p.x*size.x/unit*430.),int(L),fr))-.5)*(.08+.75*hiss*(.25+age))*(1.-.4*s);
  s+=step(.9985-.004*hiss*age,rnd(ivec3(int(p.x*size.x/unit*60.),int(L),fr+7)))*.6; s=mix(s,.05,seam);
  s*=1.-fine*.2*(1.-cos(p.y*lines*6.283)); s*=1.-.9*pow(length(q)*1.28,3.5);
  return clamp(s,0.,1.2)*vec3(.90,1.0,1.06); }` },

  cctv: { kind: 'filter', group: 'Digital', name: 'CCTV', kick: 'off',
    params: { age: ['Age', 0.5], coarse: ['Coarseness', 0.5], hiss: ['Noise', 0.5], smear: ['Smear', 0.5] },
    glsl: `vec3 effect(vec2 uv){
  vec2 q=(uv-.5)*(1.+.22*dot(uv-.5,uv-.5)); int fr=int(floor(time*12.+.001)); float n=mix(420.,130.,coarse); vec2 g=size/unit*n;
  float field=float(fr%2); vec2 p=q+.5; p.x+=(mod(floor(p.y*g.y),2.)*2.-1.)*(.0015*age+.02*pulse); vec2 c=(floor(p*g)+.5)/g; vec3 v=S(c);
  float y=grey(v); vec3 m=mix(v,vec3(y),.55+.4*age); m*=mix(vec3(1.),vec3(.86,1.06,.92),.5+.5*age);
  float hot=0.; for(int i=1;i<7;i++) hot+=max(0.,grey(S(vec2(c.x,c.y+(float(i)-3.5)*.13)))-.80); m+=hot*.9*smear;
  vec2 bl=floor(c*g/8.); float k=(rnd(ivec3(ivec2(bl),fr/3))-.5)*.10*age; float dark=1.-y;
  m=(m-.5)*(1.1+.35*age)+.5+k*.6; m+=(rnd(ivec3(ivec2(floor(p*g)),fr))-.5)*hiss*(.08+.45*age)*(.35+dark);
  m=floor(m*mix(48.,14.,age*coarse)+.5)/mix(48.,14.,age*coarse); m*=.93+.07*step(.5,fract(p.y*g.y*.5+field*.5));
  if(rnd(ivec3(int(p.y*22.),fr,51))<.02*age+.5*pulse) m=m.gbr*1.1; m*=1.-1.1*dot(q,q)*(.5+.6*age); return m; }` },

  super8: { kind: 'filter', group: 'Film', name: 'Super 8', kick: 'off',
    params: { age: ['Age', 0.5], grain: ['Grain', 0.5], dust: ['Dust', 0.5], weave: ['Unsteady', 0.5], leak: ['Light leaks', 0.4] },
    glsl: FILM + `vec3 effect(vec2 uv){
  int fr=int(floor(time*18.+.001)); float ft=float(fr)/18.; vec2 p=uv-.5; p*=.975; p+=vec2(wave(ft*5.,61,0),wave(ft*7.,62,0)*1.3)*.009*weave*(.4+age)+vec2(0.,(rnd(ivec3(fr,63,0))-.5)*.006*weave); p+=.5;
  vec3 c=soft(p,.0022+.002*age); float y=grey(c);
  c=mix(vec3(y),c,1.18-.35*age); c=c*c*(3.-2.*c)*.55+c*.45; c*=vec3(1.10,1.0,.80+.08*(1.-age)); c+=vec3(.05,.022,-.01)*(.5+age)*(1.-y); c=mix(c,vec3(.10,.055,.05)+c*.86,age);
  c+=grains(p,fr)*grain*(.10+.18*age)*(1.15-y); float d=specks(p,fr,dust*(.3+age),13.),h=hair(p,fr,dust*age); c=mix(c,vec3(.04),d*step(.35,rnd(ivec3(fr,64,1)))*.85); c=mix(c,vec3(.03),h*.8);
  c+=lines_(p,fr,dust*age*.6)*.35; float lk=leak*(smoothstep(.45,1.,cloud(vec2(ft*.9,3.),65))*(.5+age)+pulse*1.3);
  float e=smoothstep(.62,0.,uv.x+.16*wave(uv.y*2.+ft*1.4,66,0)); c+=vec3(1.,.42,.10)*e*lk*1.1; e=smoothstep(.7,1.05,uv.x+.1*wave(uv.y*2.5-ft,67,0)); c+=vec3(1.,.22,.12)*e*lk*.6;
  c*=1.+(rnd(ivec3(fr,68,0))-.5)*.16*(.3+age); float v=corner(uv); c*=1.-.75*pow(v,2.6)*(.6+.5*age);
  vec2 k=abs(uv-.5)*size/unit-(.5*size/unit-.055); float cr=length(max(k,0.)); c*=smoothstep(.056,.050,cr); return c; }` },

  silent: { kind: 'filter', group: 'Film', name: 'Silent film', kick: 'off',
    params: { age: ['Age', 0.6], flicker: ['Flicker', 0.5], scratch: ['Scratches', 0.5], sepia: ['Sepia', 0.45], iris: ['Iris', 0.4] },
    glsl: FILM + `vec3 effect(vec2 uv){
  int fr=int(floor(time*16.+.001)); float ft=float(fr)/16.; vec2 p=(uv-.5)*.965+.5; p+=vec2(wave(ft*4.,31,0),wave(ft*6.,32,0)*1.6)*.010*age; if(rnd(ivec3(fr/3,33,0))<.05*age) p.y+=.03*rnd(ivec3(fr,34,0));
  vec3 s=soft(p,.003+.003*age); float y=dot(s,vec3(.08,.40,.52)); // old film hardly saw red
  y=mix(y,smoothstep(.06,.86,y),.75); y=mix(y,.10+.80*y,age*.6);
  float blot=smoothstep(.62,.9,cloud(p*size/unit*3.+vec2(0.,float(fr)*1.7),35))*age; y+=blot*.22*(rnd(ivec3(fr,36,0))-.3);
  y+=grains(p,fr)*(.09+.16*age); y*=1.+flicker*((rnd(ivec3(fr,37,0))-.5)*.55+wave(ft*1.7,38,0)*.18); y+=pulse*flicker*.7;
  y+=lines_(p,fr,scratch*(.35+age))*.55; float d=specks(p,fr,scratch*(.5+age),11.); y=mix(y,step(.5,rnd(ivec3(fr,39,2))),d*.9); y=mix(y,.95,hair(p,fr,scratch*age)*.8);
  float v=length((uv-.5)*vec2(min(size.x/size.y,1.),min(size.y/size.x,1.)))*2.; y*=1.-smoothstep(mix(1.7,.78,iris),mix(1.9,1.12,iris),v+.02*wave(ft*8.,40,0)); y*=1.-.35*corner(uv)*age;
  vec3 g=vec3(y),t=vec3(y*1.10+.035,y*.93+.012,y*.70); return mix(g,t,sepia*1.3); }` },

  print70: { kind: 'filter', group: 'Film', name: '70s print', kick: 'off',
    params: { age: ['Age', 0.5], fade: ['Fading', 0.5], grain: ['Grain', 0.4], dust: ['Dust', 0.3], halo: ['Halo', 0.4] },
    mips: true,
    glsl: FILM + `vec3 effect(vec2 uv){
  int fr=int(floor(time*24.+.001)); float ft=float(fr)/24.; vec2 p=uv+vec2(wave(ft*3.,21,0),wave(ft*4.,22,0))*.0028*age; vec3 c=soft(p,.0012+.0012*age);
  float lod=log2(unit/42.); vec3 b=vec3(0.); for(int i=0;i<4;i++){ float a=float(i)*1.571+.6; b+=textureLod(src,p+vec2(cos(a),sin(a))*.018*unit/size,lod).rgb; } b*=.25;
  c+=max(b-.45,0.)*vec3(1.25,.50,.22)*halo*1.5; // red light spreading round what is bright
  float y=grey(c),f=fade*(.35+age); c=mix(vec3(y),c,1.06-.42*f); vec3 lift=vec3(.17,.055,.095)*f; // the cyan dye goes first: shadows turn red
  c=lift+c*(1.-lift)*mix(vec3(1.),vec3(1.02,.88,.80),f); c=mix(c,c*c*(3.-2.*c),.35*(1.-f)); c+=vec3(.05,.03,-.02)*y*f;
  c+=grains(p,fr)*grain*(.06+.13*age); float d=specks(p,fr,dust*(.2+age),15.); c=mix(c,vec3(.92,.90,.84),d*.8*step(.3,rnd(ivec3(fr,23,1)))); c=mix(c,vec3(.06),hair(p,fr,dust*age*.7)*.7); c+=vec3(.25,.5,.3)*lines_(p,fr,dust*age*.7)*.6;
  c*=1.+(rnd(ivec3(fr,24,0))-.5)*.05*age+pulse*.35; c*=1.-.40*pow(corner(uv),2.5)*(.5+age); return c; }` },

  film16: { kind: 'filter', group: 'Film', name: '16mm', kick: 'off',
    params: { age: ['Age', 0.4], grain: ['Grain', 0.5], dust: ['Dust', 0.4], weave: ['Unsteady', 0.4], rich: ['Colour', 0.6] },
    glsl: FILM + `vec3 effect(vec2 uv){
  int fr=int(floor(time*24.+.001)); float ft=float(fr)/24.; vec2 p=(uv-.5)*.985+.5+vec2(wave(ft*4.,121,0),wave(ft*6.,122,0)*1.4)*.006*weave;
  vec3 c=soft(p,.0014+.0016*age); float y=grey(c); c=mix(vec3(y),c,.55+.8*rich); c=mix(c,c*c*(3.-2.*c),.55);
  c*=mix(vec3(1.),vec3(1.05,1.01,.90),.4+age*.6); c+=vec3(-.012,.012,.030)*(1.-smoothstep(0.,.4,y)); c=mix(c,vec3(.06,.055,.05)+c*.88,age); // greenish-blue shadows, creamy lights
  c+=grains(p,fr)*grain*(.09+.14*age)*(1.2-y); float d=specks(p,fr,dust*(.25+age),16.); c=mix(c,vec3(.03),d*.8*step(.4,rnd(ivec3(fr,123,1)))); c=mix(c,vec3(.95,.93,.85),d*.7*step(rnd(ivec3(fr,123,1)),.4)); c=mix(c,vec3(.04),hair(p,fr,dust*age)*.75);
  c+=vec3(.55,.75,.35)*lines_(p,fr,dust*age)*.4;
  vec2 cue=(uv-vec2(.93,.93))*size/unit; if(mod(ft,8.)<.17) c=mix(vec3(.02),c,smoothstep(.018,.022,length(cue))); // the mark that tells the projectionist to change reels
  c*=1.+(rnd(ivec3(fr,124,0))-.5)*.07*(.3+age)+pulse*.4; vec2 k=abs(uv-.5)*size/unit-(.5*size/unit-.02); return c*(1.-.45*pow(corner(uv),2.4))*smoothstep(.0215,.018,length(max(k,0.))); }` },

  burnt: { kind: 'filter', group: 'Film', name: 'Burnt film', kick: 'bar',
    params: { damage: ['Damage', 0.5], heat: ['Heat', 0.5], flicker: ['Flicker', 0.5], grain: ['Grain', 0.5] },
    glsl: FILM + `vec3 effect(vec2 uv){
  int fr=int(floor(time*18.+.001)); float ft=float(fr)/18.; int k=fr/5; vec2 p=(uv-.5)*.97+.5; p.y+=(rnd(ivec3(fr,131,0))-.5)*.012*flicker; p.x+=wave(p.y*6.+ft*3.,132,0)*.006*heat;
  vec3 c=soft(p,.003); float y=grey(c); c=mix(vec3(y),c,.55); c=c*vec3(1.16,.92,.66)+vec3(.07,.02,0.); c=mix(c,c*c*(3.-2.*c),.5);
  vec2 q=uv*size/unit; vec2 far=vec2(rnd(ivec3(k,133,0)),rnd(ivec3(k,134,0)))*37.; float n=cloud(q*2.1+far+ft*.12,135)*.52+cloud(q*5.3+far,136)*.30+cloud(q*14.+far,137)*.18;
  float edge=1.-min(min(uv.x,1.-uv.x)*size.x,min(uv.y,1.-uv.y)*size.y)/unit*3.; float h=n+.16*edge+.30*damage+.24*pulse-.93; // over 0 there is a hole
  float warm=smoothstep(-.34,0.,h); c=mix(c,c*vec3(.95,.48,.18)+vec3(.12,.03,0.)*heat,warm); float bub=cloud(q*46.+far,138); c*=1.-.8*smoothstep(-.13,-.02,h)*(.55+.45*bub);
  c+=vec3(1.,.40,.08)*exp(-pow((h+.012)*46.,2.))*heat*1.3; float hole=smoothstep(0.,.03,h); c=mix(c,vec3(1.,.94,.78)*(.9+.12*rnd(ivec3(fr,139,0))),hole);
  c+=grains(p,fr)*grain*.2*(1.-hole); c=mix(c,vec3(.03),specks(p,fr,.4+damage,12.)*.8); c+=lines_(p,fr,damage)*.35; c*=1.+(rnd(ivec3(fr,140,0))-.5)*.4*flicker; return c*(1.-.5*pow(corner(uv),2.)); }` },

  camcorder: { kind: 'filter', group: 'Tape and TV', name: '90s camcorder', kick: 'off',
    params: { age: ['Age', 0.4], sharp: ['Hard edges', 0.6], smear: ['Light smear', 0.5], comb: ['Interlace', 0.5], hiss: ['Noise', 0.4] },
    glsl: `vec3 effect(vec2 uv){
  int fr=int(floor(time*30.+.001)); vec2 g=size/unit*480.,s=1./g; vec2 p=uv; float L=floor(p.y*g.y); p.y=(L+.5)/g.y;
  p.x+=(mod(L,2.)-.5)*(.0035*comb+.02*pulse)*(.35+abs(wave(time*2.,141,0))); p.x+=(rnd(ivec3(int(L),fr,142))-.5)*.003*age;
  vec3 m=S(p); float y=grey(m),l=grey(S(p-vec2(s.x*1.6,0.))),r=grey(S(p+vec2(s.x*1.6,0.))),u=grey(S(p+vec2(0.,s.y*2.))),d=grey(S(p-vec2(0.,s.y*2.)));
  vec3 q=vec3(0.); for(int i=-3;i<=3;i++) q+=S(p+vec2(float(i)*s.x*(2.2+3.*age)-.003*age,0.)); q=q/7.; q-=grey(q); // colour is coarser than light
  y+=(4.*y-l-r-u-d)*(.15+.9*sharp)*.5; y=(y-.5)*1.12+.52; float hot=0.; for(int i=0;i<9;i++) hot+=smoothstep(.86,1.,grey(S(vec2(p.x,(float(i)+.5)/9.)))); 
  y+=hot/9.*smear*.8; y=y>.85?.85+(y-.85)*.35+smoothstep(.85,.95,y)*.08:y;
  y+=(rnd(ivec3(int(p.x*g.x),int(L),fr))-.5)*hiss*(.05+.22*age)*(1.3-y); vec3 cn=vec3(rnd(ivec3(int(p.x*g.x/9.),int(L/4.),fr+3)),rnd(ivec3(int(p.x*g.x/9.),int(L/4.),fr+4)),rnd(ivec3(int(p.x*g.x/9.),int(L/4.),fr+5)))-.5;
  vec3 c=vec3(y)+q*(1.35-.4*age)+cn*hiss*(.02+.14*age); c*=vec3(.97,1.,1.07); c=mix(c,vec3(.05)+c*.9,age); float b=step(1.-(uv.y),.004+.014*age); return c*(1.-b); }` },

  webcam: { kind: 'filter', group: 'Digital', name: 'Early webcam', kick: 'off',
    params: { coarse: ['Coarseness', 0.5], squeeze: ['Compression', 0.6], hiss: ['Dim-room noise', 0.5], tinge: ['Colour cast', 0.5] },
    glsl: `vec3 effect(vec2 uv){
  int fr=int(floor(time*10.+.001)); vec2 g=floor(size/unit*mix(300.,110.,coarse)); vec2 at=uv*g,c0=floor(at),f=fract(at); f=smoothstep(.25,.75,f); // enlarged by a cheap player: soft, but one still sees the dots
  vec2 a=(c0+.5)/g,b=1./g; vec3 c=mix(mix(S(a),S(a+vec2(b.x,0.)),f.x),mix(S(a+vec2(0.,b.y)),S(a+b),f.x),f.y);
  vec2 bl=floor(c0/8.),m=(bl*8.+4.)/g; vec3 blk=(S(m)+S(m+b*2.)+S(m-b*2.)+S(m+vec2(b.x,-b.y)*2.))*.25; float detail=length(S(m+b*3.)-S(m-b*3.)); // flat blocks lose all their detail
  float lose=squeeze*smoothstep(.35,.02,detail)*.95; c=mix(c,blk,lose); vec3 q=blk-grey(blk); c=grey(c)+mix(c-grey(c),q,squeeze);
  float dark=1.-grey(c); c+=(vec3(rnd(ivec3(ivec2(c0),fr)),rnd(ivec3(ivec2(c0),fr+1)),rnd(ivec3(ivec2(c0),fr+2)))-.5)*hiss*(.10+.34*dark);
  c=pow(max(c,0.),vec3(.82)); c=mix(c,c*vec3(.86,1.03,1.16)+vec3(.0,.02,.05),tinge); float n=mix(40.,11.,squeeze); c=floor(c*n+.5)/n; c=mix(c,vec3(1.),step(.9,c));
  vec2 e=step(mod(c0,8.),vec2(.5)); c*=1.-.07*squeeze*max(e.x,e.y); if(rnd(ivec3(int(bl.y),fr,151))<.03*squeeze+.35*pulse) c=mix(c,S(m+vec2(.09,0.)),.8); return c*(1.-.35*dot(uv-.5,uv-.5)*2.); }` },

  oldphone: { kind: 'filter', group: 'Digital', name: 'Old phone', kick: 'off',
    params: { coarse: ['Coarseness', 0.5], squeeze: ['Compression', 0.6], wash: ['Washed out', 0.5], jelly: ['Jelly', 0.4] },
    glsl: `vec3 effect(vec2 uv){
  int fr=int(floor(time*12.+.001)); float ft=float(fr)/12.; vec2 p=uv; p.x+=wave(ft*3.1+uv.y*1.3,161,0)*.022*jelly+pulse*.03*sin(uv.y*7.); // the chip is read from top to bottom, so the picture leans
  vec2 g=floor(size/unit*mix(260.,120.,coarse)),b=1./g; vec2 mb=floor(p*g/16.); vec2 slip=(vec2(rnd(ivec3(ivec2(mb),fr/7)),rnd(ivec3(ivec2(mb),fr/7+50)))-.5)*step(.72,rnd(ivec3(ivec2(mb),fr/7+90)))*squeeze*.030;
  vec2 q=p+slip; vec3 c=vec3(0.); for(int i=0;i<9;i++){ vec2 o_=vec2(float(i%3)-1.,float(i/3)-1.); c+=S((floor((q+o_*b*.8)*g)+.5)*b); } c/=9.; vec3 h=S((floor(q*g)+.5)*b); vec3 w=c+(h-c)*(1.9-squeeze); // smeared, then sharpened again
  vec3 k=S((floor(q*g/8.)*8.+4.)*b); c=grey(w)+(mix(w,k,.75)-grey(mix(w,k,.75)))*(1.-.35*wash); float ring=(rnd(ivec3(ivec2(floor(q*g/2.)),fr))-.5)*length(h-c)*squeeze*.9; c+=ring;
  c=c*mix(1.,.80,wash)+.13*wash; c=mix(c,smoothstep(vec3(0.),vec3(.86),c),.6); c*=vec3(1.04,1.01,.88); float n=mix(64.,18.,squeeze); c=floor(c*n+.5)/n; return c*(1.-.5*pow(length(uv-.5)*1.3,3.)); }` },

  corrupt: { kind: 'filter', group: 'Digital', name: 'Corrupted file', kick: 'bar',
    params: { damage: ['Damage', 0.5], blocks: ['Block size', 0.4], colour: ['Wrong colours', 0.5], drag: ['Dragged', 0.5] },
    glsl: `vec3 effect(vec2 uv){
  int fr=int(floor(time*6.+.001)); float a=clamp(damage*(.55+.45*wave(time*.7,171,0))+pulse*(.3+.5*damage),0.,1.); vec2 g=size/unit*mix(64.,16.,blocks); vec2 c=floor(uv*g); ivec2 b=ivec2(c); vec2 p=uv;
  ivec2 big=ivec2(floor(c/vec2(7.,3.))); float bad=rnd(ivec3(big,fr/3)); if(bad<a*.75){ vec2 v=(vec2(rnd(ivec3(big,fr/3+11)),rnd(ivec3(big,fr/3+12)))-.5)*vec2(.34,.16)*drag; p+=v*fract(time*1.0+rnd(ivec3(big,13))); }
  float near=bad<a*.55?2.2:.12; float one_=rnd(ivec3(b,fr+20)); bool dead=one_<a*.20*near; if(dead) p=(c+.5+vec2(0.,3.*rnd(ivec3(b.x,fr,21))))/g; if(rnd(ivec3(b.y,fr/2,22))<a*.22) p.x=mix(p.x,(floor(p.x*5.)+.5)/5.,.9); // a line that repeats its last good block
  p=mir(p); vec3 v=S(p); if(bad<a*.75*.6) v=mix(v,vec3(grey(v))+(S(mir(p+vec2(.07,.0)))-grey(S(mir(p+vec2(.07,0.)))))*1.6,colour);
  float s=rnd(ivec3(b,fr/2+30)); if(s<a*.09*near*(.3+colour)){ float t=rnd(ivec3(b.y,fr/2,31)); v=mix(v,t<.34?vec3(.0,.85,.35):t<.67?vec3(.95,.10,.75):vec3(grey(v)),.75); }
  if(s>1.-a*.10*near){ vec2 f=fract(uv*g*vec2(4.,1.)); v=mix(v,vec3(step(.5,f.x)),.35); } float n=mix(256.,7.,a*step(bad,a*.5)); v=floor(v*n+.5)/n; if(uv.y<a*rnd(ivec3(fr/4,32,0))*.35-.12) v=mix(vec3(.45,.46,.45),v,.12); return v; }` },

  thermal: { kind: 'filter', group: 'Strange', name: 'Heat camera', kick: 'beat',
    params: { range: ['Contrast', 0.5], shift: ['Warmer', 0.4], hiss: ['Noise', 0.3], outline: ['Outlines', 0.3] },
    glsl: `vec3 heat_(float t){ t=clamp(t,0.,1.); vec3 c=mix(vec3(.01,.0,.10),vec3(.22,.02,.55),smoothstep(0.,.25,t)); c=mix(c,vec3(.80,.08,.45),smoothstep(.2,.45,t)); c=mix(c,vec3(1.,.42,.05),smoothstep(.42,.65,t)); c=mix(c,vec3(1.,.86,.18),smoothstep(.62,.84,t)); return mix(c,vec3(1.),smoothstep(.84,1.,t)); }
vec3 effect(vec2 uv){ int fr=int(floor(time*15.+.001)); vec2 g=size/unit*200.,b=1./g,p=(floor(uv*g)+.5)/g; p=mix(p,uv,.55); float y=0.; for(int i=0;i<9;i++) y+=grey(S(p+vec2(float(i%3)-1.,float(i/3)-1.)*b*1.3)); y/=9.;
  float e=abs(grey(S(p+vec2(b.x*1.5,0.)))-grey(S(p-vec2(b.x*1.5,0.))))+abs(grey(S(p+vec2(0.,b.y*1.5)))-grey(S(p-vec2(0.,b.y*1.5)))); y=(y-.45)*(.8+range*1.4)+.45+(shift-.4)*.7+pulse*.22; y+=(rnd(ivec3(ivec2(floor(uv*g)),fr))-.5)*hiss*.22+(rnd(ivec3(int(uv.y*g.y),fr,7))-.5)*hiss*.05;
  return heat_(y)+e*outline*1.6; }` },

  riso: { kind: 'filter', group: 'Strange', name: 'Two inks', kick: 'off',
    params: { dots: ['Dot size', 0.4], ink: ['First ink', 0.62], second: ['Second ink', 0.94], slip: ['Misprint', 0.4], paper: ['Paper', 0.5] },
    glsl: `vec3 hue_(float h){ return clamp(abs(fract(h+vec3(0.,.667,.333))*6.-3.)-1.,0.,1.); }
float dot_(vec2 uv,float a,float tone){ float n=mix(150.,42.,dots); mat2 m=mat2(cos(a),sin(a),-sin(a),cos(a)); vec2 f=fract(m*(uv*size/unit)*n)-.5; float r=sqrt(clamp(tone,0.,1.))*.72,w=max(.06,n/unit*.9); return smoothstep(r+w,r-w,length(f)); }
vec3 effect(vec2 uv){ int fr=int(floor(time*8.+.001)); vec2 mv=vec2(.0045,.003)*slip*2.+vec2(wave(float(fr),181,0),wave(float(fr),182,0))*.003*slip+pulse*vec2(.02,-.012); vec3 a=S(uv),b=S(clamp(uv+mv,0.,1.));
  float ya=1.-grey(a),yb=1.-grey(b); float k1=smoothstep(.12,.95,ya),k2=clamp(.25+.9*(b.r-b.b)+.55*yb-.25,0.,1.); vec3 i1=mix(vec3(.10),hue_(ink),.75)*.72,i2=mix(vec3(1.),hue_(second),.86); vec2 q=uv*size/unit;
  float fib=cloud(q*180.,183)*.5+cloud(q*vec2(60.,14.),184)*.5; vec3 c=mix(vec3(.98),vec3(.95,.91,.82),paper)-fib*.07*paper; float wear=.86+.14*step(.10,cloud(q*230.,185));
  c*=mix(vec3(1.),i2,dot_(uv+mv,1.31,k2)*wear); c*=mix(vec3(1.),i1,dot_(uv,.26,k1)*wear); return c; }` },

  neon: { kind: 'filter', group: 'Strange', name: 'Neon lines', kick: 'beat',
    go: { go: (p) => p.flow }, params: { lines: ['Lines', 0.6], shine: ['Glow', 0.5], colour: ['Colour', 0.5], picture: ['Picture behind', 0.15], flow: ['Colour flow', 0.4] },
    glsl: `float edge_(vec2 p,float r){ vec2 d=r*unit/size; float a=grey(S(p+vec2(-d.x,d.y))),b=grey(S(p+vec2(0.,d.y))),c=grey(S(p+d)),e=grey(S(p-vec2(d.x,0.))),f=grey(S(p+vec2(d.x,0.))),g=grey(S(p-d)),h=grey(S(p-vec2(0.,d.y))),i=grey(S(p+vec2(d.x,-d.y))); return length(vec2(c+2.*f+i-a-2.*e-g,a+2.*b+c-g-2.*h-i)); }
vec3 effect(vec2 uv){ float t=mix(1.1,.16,lines),e=smoothstep(t*.5,t*1.3,edge_(uv,.0032)),w=edge_(uv,.010)*.5+edge_(uv,.022)*.35; vec2 q=uv*size/unit; float h=colour+.22*sin(q.x*2.1+go*2.)+.20*cos(q.y*1.7-go*1.4);
  vec3 k=.5+.5*cos(6.28318*(h+vec3(0.,.33,.67))); k=mix(k,vec3(1.),.08); float p_=.75+.9*pulse; return S(uv)*picture*(1.-.4*e)+k*e*1.25*p_+vec3(1.)*pow(e,4.)*.35+k*min(w,1.2)*shine*.75*p_; }` },

  // ---------------------------------------------------------------- fx
  glitch: { kind: 'fx', group: 'Broken', name: 'Glitch', kick: 'beat',
    params: { amount: ['Amount', 0.6], blocks: ['Block size', 0.5], split: ['Colour split', 0.5] },
    glsl: `vec3 effect(vec2 uv){
  float a=amount*drive; if(a<.01) return S(uv); int fr=int(floor(time*20.+.001)); vec2 p=uv; float rows=mix(46.,9.,blocks);
  int r=int(floor(uv.y*rows+rnd(ivec3(fr,1,1))*3.)); if(rnd(ivec3(r,fr,2))<a*.55) p.x+=(rnd(ivec3(r,fr,3))-.5)*.42*a;
  int r2=int(floor(uv.y*rows*4.)); if(rnd(ivec3(r2,fr,4))<a*.25) p.x+=(rnd(ivec3(r2,fr,5))-.5)*.12*a;
  vec2 cells=size/unit*mix(16.,5.,blocks); ivec2 b=ivec2(floor(uv*cells)); float hit=rnd(ivec3(b,fr+6)); if(hit<a*.13) p+=(vec2(rnd(ivec3(b,fr+7)),rnd(ivec3(b,fr+8)))-.5)*.5;
  float s=split*a*.05*(.4+rnd(ivec3(r,fr,9))); p=mir(p); vec3 c=vec3(S(mir(p+vec2(s,0.))).r,S(p).g,S(mir(p-vec2(s,0.))).b);
  if(hit>1.-a*.035) c=rnd(ivec3(b,fr+10))<.5?c.brg:1.-c; return c+step(1.-a*.05,rnd(ivec3(r2,fr,11)))*.18; }` },

  rgb: { kind: 'fx', group: 'Broken', name: 'RGB split', kick: 'beat',
    params: { amount: ['Amount', 0.5], angle: ['Direction', 0], edges: ['More at edges', 0.4] },
    glsl: `vec3 effect(vec2 uv){ vec2 q=uv-.5; float a=angle*6.28318; vec2 d=vec2(cos(a),sin(a))*unit/size*.055*amount*drive*(1.-edges)+q*edges*.17*amount*drive;
  vec3 c=vec3(0.),w=vec3(0.); for(int i=0;i<7;i++){ float t=float(i)/6.; vec3 k=vec3(max(0.,1.-t*2.),1.-abs(t*2.-1.),max(0.,t*2.-1.)); c+=S(clamp(uv+d*(t*2.-1.),0.,1.))*k; w+=k; } return c/w; }` },

  kaleido: { kind: 'fx', group: 'Bend', name: 'Kaleidoscope', kick: 'off',
    go: { go: (p) => p.spin }, params: { segments: ['Segments', 0.4], spin: ['Spin', 0.3], zoom: ['Zoom', 0.3], drift: ['Drift', 0.4] },
    glsl: `vec3 effect(vec2 uv){ vec2 p=(uv-.5)*size/unit; float n=floor(3.+segments*9.),r=length(p)*(1.6-zoom*1.2)*(1.-.28*pulse),a=atan(p.y,p.x)+go*.8+.5236;
  float s=6.28318/n; a=mod(a,s); a=min(a,s-a); vec2 q=vec2(cos(a),sin(a))*r; q+=vec2(sin(time*.31),cos(time*.23))*.35*drift+.5; return S(mir(q)); }` },

  punch: { kind: 'fx', group: 'Motion', name: 'Zoom punch', kick: 'beat',
    params: { amount: ['Amount', 0.4], shake: ['Shake', 0.3], blur: ['Blur', 0.4] },
    glsl: `vec3 effect(vec2 uv){ float a=drive*amount; vec2 sh=vec2(wave(time*19.,1,1),wave(time*23.,2,1))*.07*shake*drive; float z=1.-.34*a-.10*shake*drive; vec2 q=(uv-.5)*z+sh*(1.-z)*2.; vec3 c=vec3(0.);
  for(int i=0;i<10;i++){ float t=float(i)/9.; c+=S(mir(q*(1.-t*.30*blur*a)+.5)); } return c*.1; }` },

  glow: { kind: 'fx', group: 'Light', name: 'Glow', kick: 'beat', mips: true,
    params: { amount: ['Amount', 0.5], from: ['Only the bright', 0.5], spread: ['Spread', 0.6], tint: ['Warmth', 0.5] },
    glsl: `vec3 effect(vec2 uv){ vec3 c=S(uv),b=vec3(0.); float top=log2(unit/mix(90.,14.,spread)),w=0.;
  for(int l=0;l<4;l++){ float lod=max(0.,top-float(l)*.9),r=exp2(lod)/unit; for(int i=0;i<6;i++){ float a=float(i)*1.0472+float(l)*.5; vec3 v=textureLod(src,uv+vec2(cos(a),sin(a))*r*unit/size,lod).rgb; float m=max(v.r,max(v.g,v.b)); b+=v*smoothstep(from*.16,from*.16+.12+from*.5,m); w+=1.; } }
  b=b/w*mix(vec3(.75,.95,1.3),vec3(1.3,.95,.70),tint)*amount*2.7*(.2+.8*drive); return 1.-(1.-clamp(c,0.,1.))*(1.-clamp(b,0.,1.)); }` },

  // ---------------------------------------------------------------- Rhythm: the picture as it was a moment ago
  // echo(p, x) says which kept pictures are shown: x = { time, T (seconds a beat), gap (seconds between the beats, bars or hits it goes with), events(n) (their times, newest first) }
  //   gives { keep: seconds of pictures to keep, grab: how many stills taken on the events to keep, show: up to four of { t: the picture of that time } or { still: n }, each with a: how solid }
  freeze: { kind: 'fx', group: 'Rhythm', name: 'Freeze', kick: 'beat', moving: true, hint: 'The picture stands still on every beat, bar or hit, then lets go. Press play to see it.',
    params: { hold: ['Hold', 0.4], fade: ['Let go', 0.3] },
    echo: (p, x) => { const e = x.events(1)[0], age = x.time - e; return { grab: 1, show: [{ still: 0, a: age < p.hold * x.gap ? 1 : Math.max(0, 1 - (age - p.hold * x.gap) / (p.fade * x.gap + 0.02)) }] }; },
    glsl: `vec3 effect(vec2 uv){ return mix(S(uv),texture(e0,uv).rgb,a0); }` },
  stills: { kind: 'fx', group: 'Rhythm', name: 'Freeze echoes', kick: 'beat', moving: true, hint: 'Every beat, bar or hit leaves a still behind that fades while the picture goes on. Press play to see it.',
    params: { count: ['Stills', 0.67, COUNT], life: ['Last', 0.35], soft: ['Soft', 0.15], drift: ['Colour drift', 0.2], light: ['Light', 0.4] },
    echo: (p, x) => { const n = 1 + Math.round(p.count * 3), long = (0.5 + 3.5 * p.life) * x.gap; return { grab: n, show: x.events(n).map((e, k) => ({ still: k, a: 0.85 * Math.max(0, 1 - (x.time - e) / long) })) }; },
    glsl: ECHO + `vec3 effect(vec2 uv){ vec3 c=S(uv); c=lay(c,e3,uv,a3,4.); c=lay(c,e2,uv,a2,3.); c=lay(c,e1,uv,a1,2.); return lay(c,e0,uv,a0,1.); }` },
  echo: { kind: 'fx', group: 'Rhythm', name: 'Echo', moving: true, hint: 'The picture comes again a little later, as often as you like. Press play to see it.',
    params: { count: ['Echoes', 0.34, COUNT], gap: ['Apart', 0.5, APART], random: ['Uneven', 0], fade: ['Fade', 0.5], soft: ['Soft', 0.2], drift: ['Colour drift', 0.2], light: ['Light', 0.4] },
    echo: (p, x) => { const n = 1 + Math.round(p.count * 3), g = apart(p.gap) * x.T, show = []; let a = 1, far = 0; for (let k = 0; k < n; k += 1) { const d = (k + 1) * g * (1 + p.random * UNEVEN[k] * 0.9); a *= 0.35 + 0.55 * p.fade; far = Math.max(far, d); show.push({ t: x.time - d, a }); } return { keep: far + 0.1, show }; },
    glsl: ECHO + `vec3 effect(vec2 uv){ vec3 c=S(uv); c=lay(c,e3,uv,a3,4.); c=lay(c,e2,uv,a2,3.); c=lay(c,e1,uv,a1,2.); return lay(c,e0,uv,a0,1.); }` },
  stutter: { kind: 'fx', group: 'Rhythm', name: 'Stutter', kick: 'beat', moving: true, hint: 'The beginning of every beat, bar or hit is played again and again until the next one. Press play to see it.',
    params: { cut: ['Pieces', 0.17, (v) => String(2 + Math.round(v * 6))], amount: ['Amount', 1] },
    echo: (p, x) => { const n = 2 + Math.round(p.cut * 6), e = x.events(1)[0], L = x.gap / n, age = x.time - e; return { keep: x.gap + 0.15, show: [age >= L ? { t: e + (age % L), a: p.amount } : { t: x.time, a: 0 }] }; },
    glsl: `vec3 effect(vec2 uv){ return mix(S(uv),texture(e0,uv).rgb,a0); }` },
  ghost: { kind: 'fx', group: 'Rhythm', name: 'Ghost', moving: true, hint: 'A second picture that runs behind the first, or ahead of it. With Swing it goes back and forth between the two. Press play to see it.',
    params: { lag: ['Behind or ahead', 0.3, (v) => (Math.abs(v - 0.5) < 0.006 ? '0' : Math.round(Math.abs(v - 0.5) * 1000) + (v < 0.5 ? ' ms behind' : ' ms ahead'))], swing: ['Swing', 0.3], rate: ['Swing speed', 0.34, (v) => ['8 beats', '4 beats', '2 beats', '1 beat'][Math.round(v * 3)]], level: ['Ghost', 0.5], soft: ['Soft', 0.2], drift: ['Colour drift', 0.3], light: ['Light', 0.4] },
    echo: (p, x) => { const off = (p.lag - 0.5) + p.swing * 0.3 * Math.sin(x.time / x.T * Math.PI * 2 / [8, 4, 2, 1][Math.round(p.rate * 3)]), d = Math.min(0.6, Math.abs(off)); return { keep: 0.75, show: [{ t: x.time - d, a: d < 0.012 ? 0 : 1 }], set: { lead: off > 0 ? 1 : 0 } }; },
    // ahead: what was kept is the picture and what comes now is the ghost, so the ghost is the one in front
    glsl: 'uniform float lead; ' + ECHO + `vec3 effect(vec2 uv){ vec3 now=S(uv); if(a0<.5) return now; vec3 then=texture(e0,uv).rgb; if(lead>.5){ vec3 g=mix(now,now.brg,drift*.5); return mix(mix(then,g,level*.8),max(then,g*level),light); } return lay(now,e0,uv,level*.8,1.6); }` },

  trails: { kind: 'fx', group: 'Motion', name: 'Trails', kick: 'off', history: true, moving: true, hint: 'Trails need movement: press play to see them.',
    params: { keepOn: ['Length', 0.6], light: ['Light', 0.5], grow: ['Grow', 0.2], turn: ['Colour drift', 0.2] },
    glsl: `uniform sampler2D prev; uniform float dt; vec3 effect(vec2 uv){ vec3 c=S(uv); if(dt<=0.) return c; float k=dt*30.; float z=1.-(.045*grow+.06*pulse)*k; vec3 l=texture(prev,(uv-.5)*z+.5).rgb;
  l=mix(l,l.brg,turn*.12*k); float keep=pow(mix(.55,.965,keepOn),k); return mix(mix(c,l,keep*.93),max(c,l*keep-.002*k),light); }` },

  strobe: { kind: 'fx', group: 'Light', name: 'Strobe', kick: 'beat', hint: 'Fast flashes can be dangerous for people with photosensitive epilepsy.',
    go: { go: (p) => 2 + 10 * p.speed }, params: { amount: ['Amount', 0.7], white: ['Black to white', 1], flick: ['Flicker', 0], speed: ['Flicker speed', 0.4] },
    glsl: `vec3 effect(vec2 uv){ float a=amount*drive*mix(1.,step(.5,fract(go)),flick); vec3 c=S(uv); return mix(c,mix(c*c*.15,vec3(1.)-(1.-c)*.25,white),a); }` },

  negative: { kind: 'fx', group: 'Light', name: 'Negative', kick: 'beat',
    params: { amount: ['Amount', 0.9], hue: ['Colour turn', 0], solar: ['Half and half', 0] },
    glsl: `vec3 effect(vec2 uv){ vec3 c=S(uv),n=1.-c; vec3 s=1.-abs(c*2.-1.); n=mix(n,s*1.1,solar); float a=hue*6.28318,k=cos(a),q=sin(a); vec3 u=vec3(.57735); n=n*k+cross(u,n)*q+u*dot(u,n)*(1.-k); return mix(c,clamp(n,0.,1.),smoothstep(0.,.5,drive)*amount); }` },

  mirror: { kind: 'fx', group: 'Bend', name: 'Mirror', kick: 'off',
    params: { angle: ['Direction', 0], place: ['Which part', 0.5], four: ['Four ways', 0], sway: ['Sway', 0.2] },
    glsl: `vec3 effect(vec2 uv){ vec2 p=(uv-.5)*size/unit; float a=angle*3.14159; mat2 m=mat2(cos(a),-sin(a),sin(a),cos(a)); vec2 q=m*p; float s=(place-.5)*.9+sin(time*.7)*.12*sway+pulse*.16; q.x=abs(q.x)+s; if(four>.5) q.y=abs(q.y)+s*.6; q=transpose(m)*q; return S(mir(q*unit/size+.5)); }` },

  waves: { kind: 'fx', group: 'Bend', name: 'Ripples', kick: 'beat',
    go: { go: (p) => 4 + 22 * p.speed }, params: { amount: ['Amount', 0.5], length_: ['Wave length', 0.4], speed: ['Speed', 0.5], shine: ['Shine', 0.3] },
    glsl: `vec3 effect(vec2 uv){ vec2 p=(uv-.5)*size/unit; float r=length(p),k=mix(70.,14.,length_),w=r*k-go,a=amount*drive*.05*exp(-r*.8); vec2 d=r>1e-4?p/r:vec2(0.); vec2 q=uv+d*sin(w)*a*unit/size; float l=cos(w)*drive*amount; return S(mir(q))*(1.+l*shine*.6)+max(l,0.)*shine*.06; }` },

  pixels: { kind: 'fx', group: 'Broken', name: 'Pixels', kick: 'beat',
    params: { coarse: ['Coarseness', 0.6], levels: ['Few colours', 0.3], gap: ['Gaps', 0.2] },
    glsl: `vec3 effect(vec2 uv){ float d=smoothstep(0.,.35,drive); if(d<.01) return S(uv); float n=mix(260.,mix(120.,12.,coarse),ceil(d*4.)/4.); vec2 g=max(floor(size/unit*n),1.),c=(floor(uv*g)+.5)/g,b=.25/g; vec3 v=(S(c+b)+S(c-b)+S(c+vec2(b.x,-b.y))+S(c+vec2(-b.x,b.y)))*.25;
  float k=mix(64.,4.,sqrt(levels)); v=mix(v,floor(v*k+.5)/k,step(.01,levels)); vec2 f=abs(fract(uv*g)-.5)*2.; float e=max(f.x,f.y); return v*(1.-gap*d*.85*smoothstep(.80,.92,e)); }` },

  slices: { kind: 'fx', group: 'Broken', name: 'Slices', kick: 'beat',
    params: { amount: ['Amount', 0.5], count: ['Slices', 0.4], angle: ['Direction', 0], uneven: ['Uneven', 0.5] },
    glsl: `vec3 effect(vec2 uv){ vec2 p=(uv-.5)*size/unit; float a=angle*3.14159; mat2 m=mat2(cos(a),-sin(a),sin(a),cos(a)); vec2 q=m*p; float n=floor(mix(3.,40.,count*count)); float k=q.y*n; k+=uneven*.8*wave(k*.6,191,0); int i=int(floor(k)); float dir=mod(float(i)+400.,2.)*2.-1.;
  q.x+=dir*mix(1.,.3+1.5*rnd(ivec3(i,192,0)),uneven)*amount*.55*drive*drive; vec3 c=S(mir(transpose(m)*q*unit/size+.5)); return c*(1.-.35*smoothstep(.44,.5,abs(fract(k)-.5))*min(drive*amount*3.,1.)); }` },

  rays: { kind: 'fx', group: 'Light', name: 'Light rays', kick: 'beat', mips: true,
    params: { amount: ['Amount', 0.5], from: ['Only the bright', 0.5], reach: ['Length', 0.6], side: ['From the side', 0.5], tint: ['Warmth', 0.6] },
    glsl: `vec3 effect(vec2 uv){ vec2 at=vec2(side,.72),d=(uv-at)*mix(.25,.92,reach)/20.,p=uv; float j=rnd(ivec3(ivec2(uv*size),3)); p-=d*j; vec3 r=vec3(0.); float w=1.,sum=0.,lod=max(0.,log2(unit/300.));
  for(int i=0;i<20;i++){ vec3 v=textureLod(src,p,lod).rgb; float m=max(v.r,max(v.g,v.b)); r+=v*smoothstep(from*.75,from*.75+.25,m)*w; sum+=w; w*=.93; p-=d; } r=r/sum*mix(vec3(.75,.95,1.3),vec3(1.3,.98,.68),tint)*amount*3.*(.25+.75*drive); return 1.-(1.-clamp(S(uv),0.,1.))*(1.-clamp(r,0.,1.)); }` },

  tunnel: { kind: 'fx', group: 'Bend', name: 'Tunnel', kick: 'off',
    go: { go: (p) => p.flow }, params: { depth: ['Picture size', 0.55], flow: ['Travel', 0.4], turn: ['Twist', 0.3], shade_: ['Darker inside', 0.3] },
    glsl: `vec3 effect(vec2 uv){ float s=mix(.35,.86,depth),k=fract(go*.9),a=(turn-.0)*.6; vec2 r=size/unit; vec2 p=(uv-.5)*r*(1.-.15*pulse); float g=pow(s,k); float b=a*k; p=mat2(cos(b),sin(b),-sin(b),cos(b))*p*g; float dim=-k;
  mat2 m=mat2(cos(a),sin(a),-sin(a),cos(a)); for(int i=0;i<16;i++){ vec2 q=m*p/s; if(any(greaterThan(abs(q),r*.5))) break; p=q; dim+=1.; } return S(mir(p/r+.5))*pow(1.-.45*shade_,max(dim,0.)); }` },

  bubble: { kind: 'fx', group: 'Bend', name: 'Bubble', kick: 'beat',
    params: { amount: ['Amount', 0.6], width: ['Size', 0.6], pinch: ['In or out', 0], drift: ['Drift', 0.3] },
    glsl: `vec3 effect(vec2 uv){ vec2 at=vec2(wave(time*.4,201,0),wave(time*.33,202,0))*.30*drift,p=(uv-.5)*size/unit-at; float R=mix(.18,.75,width),r=length(p)/R; if(r>=1.) return S(uv); float f=1.-r*r; f*=f; float k=amount*drive*(pinch>.5?-1.1:.72); vec2 q=p*(1.-k*f); vec3 c=S(mir((q+at)*unit/size+.5)); vec2 l=p/R-vec2(-.35,.45); return c+smoothstep(.16,0.,length(l))*.25*amount*drive*step(pinch,.5); }` },

  // ---------------------------------------------------------------- transitions
  crossfade: { kind: 'transition', group: 'Soft', name: 'Crossfade', glsl: `vec3 effect(vec2 uv,float x){ return mix(A(uv),B(uv),x*x*(3.-2.*x)); }` },
  black: { kind: 'transition', group: 'Soft', name: 'Through black', glsl: `vec3 effect(vec2 uv,float x){ float a=1.-smoothstep(0.,.5,x),b=smoothstep(.5,1.,x); return A(uv)*a+B(uv)*b; }` },
  whip: { kind: 'transition', group: 'Moving', name: 'Whip pan',
    glsl: `vec3 strip(vec2 p){ float k=floor(p.x); vec2 q=vec2(p.x-k,p.y); if(mod(abs(k),2.)>.5&&k<2.5) q.x=1.-q.x; return k<.5?A(q):k>2.5?B(q):(k<1.5?A(q):B(q)); }
vec3 effect(vec2 uv,float x){ float e=x<.5?4.*x*x*x:1.-pow(2.-2.*x,3.)*.5,v=12.*pow(min(x,1.-x),2.),j=rnd(ivec3(ivec2(uv*size),5)); vec3 c=vec3(0.);
  for(int i=0;i<14;i++){ float t=((float(i)+j)/14.-.5)*v*.16; c+=strip(vec2(clamp(uv.x+e*3.+t,0.,3.9999),uv.y)); } return c/14.; }` },
  through: { kind: 'transition', group: 'Moving', name: 'Zoom through',
    glsl: `vec3 effect(vec2 uv,float x){ vec2 q=uv-.5; float e=x<.5?4.*x*x*x:1.-pow(2.-2.*x,3.)*.5,v=4.*x*(1.-x); float j=rnd(ivec3(ivec2(uv*size),5)),za=exp(-e*2.2),zb=exp((1.-e)*1.6); vec3 a=vec3(0.),b=vec3(0.);
  for(int i=0;i<12;i++){ float t=1.-((float(i)+j)/12.)*.32*v; a+=A(mir(q*za*t+.5)); b+=B(mir(q*zb*t+.5)); } return mix(a,b,smoothstep(.35,.65,x))/12.; }` },
  shatter: { kind: 'transition', group: 'Broken', name: 'Glitch',
    glsl: `vec3 effect(vec2 uv,float x){ float a=sin(3.14159*clamp(x,0.,1.)); int fr=int(floor(time*24.+.001)); vec2 g=size/unit*vec2(5.,16.); ivec2 b=ivec2(floor(uv*g)); int r=int(floor(uv.y*26.));
  bool in_=rnd(ivec3(b,3))*.96+.02<x; vec2 p=uv; if(rnd(ivec3(r,fr,1))<a*.6) p.x+=(rnd(ivec3(r,fr,2))-.5)*.45*a; float s=.035*a*(rnd(ivec3(r,fr,4))+.3); vec2 u=mir(p+vec2(s,0.)),w=mir(p-vec2(s,0.)); p=mir(p);
  return in_?vec3(B(u).r,B(p).g,B(w).b):vec3(A(u).r,A(p).g,A(w).b); }` },
  burn: { kind: 'transition', group: 'Broken', name: 'Film burn',
    glsl: `vec3 effect(vec2 uv,float x){ vec2 p=uv*size/unit; float n=cloud(p*2.2+vec2(time*.5,0.),1)*.55+cloud(p*5.+vec2(0.,time*.9),2)*.3+cloud(p*13.,3)*.15; float h=x*1.7-.35-n; // how far the fire has come here
  vec3 a=A(uv),b=B(uv); float live=smoothstep(0.,.08,x)*smoothstep(1.,.88,x); float hot=smoothstep(-.34,0.,h)*live,gone=smoothstep(.0,.30,h); a=mix(a,a*vec3(1.4,.8,.45),hot);
  vec3 c=mix(a,b,x<=0.?0.:x>=1.?1.:gone); float rim=exp(-pow((h-.06)*7.5,2.))*live; return c+vec3(1.5,.62,.14)*rim+vec3(1.,.85,.6)*pow(rim,3.)*.9; }` },
  flash: { kind: 'transition', group: 'Soft', name: 'White flash', glsl: `vec3 effect(vec2 uv,float x){ float w=1.-abs(2.*x-1.); vec3 c=x<.5?A(uv):B(uv); return mix(c*(1.+w*1.5),vec3(1.),w*w*w); }` },
  leak: { kind: 'transition', group: 'Soft', name: 'Light leak',
    glsl: `vec3 effect(vec2 uv,float x){ vec2 p=uv*size/unit; float w=sin(3.14159*clamp(x,0.,1.)); w*=w; float n=cloud(p*1.4+vec2(time*.8,x*3.),211)*.6+cloud(p*3.1-vec2(time*.5,0.),212)*.4; float d=length((uv-vec2(1.35-x*1.7,.6+.2*n))*vec2(1.,.7)); float l=w*smoothstep(1.05,.05,d+.35*n-.25*w);
  vec3 c=mix(A(uv),B(uv),smoothstep(.36,.64,x)); return 1.-(1.-clamp(c,0.,1.))*(1.-clamp(l*vec3(1.6,.75,.26)+l*l*vec3(.6,.9,.8),0.,1.)); }` },
  push: { kind: 'transition', group: 'Moving', name: 'Push up',
    glsl: `vec3 effect(vec2 uv,float x){ float e=x<.5?4.*x*x*x:1.-pow(2.-2.*x,3.)*.5,v=12.*pow(min(x,1.-x),2.),j=rnd(ivec3(ivec2(uv*size),5)); vec3 c=vec3(0.); for(int i=0;i<12;i++){ float y=clamp(uv.y-e+1.+((float(i)+j)/12.-.5)*v*.07,0.,1.9999); c+=y<1.?B(vec2(uv.x,y)):A(vec2(uv.x,y-1.)); } return c/12.; }` },
  spin: { kind: 'transition', group: 'Moving', name: 'Spin',
    glsl: `vec2 turn_(vec2 q,float a,float z){ q*=size/unit; q=mat2(cos(a),sin(a),-sin(a),cos(a))*q*z; return mir(q*unit/size+.5); }
vec3 effect(vec2 uv,float x){ vec2 q=uv-.5; float e=x<.5?4.*x*x*x:1.-pow(2.-2.*x,3.)*.5,v=4.*x*(1.-x); v*=v; float j=rnd(ivec3(ivec2(uv*size),5)),z=1.+.5*v; vec3 a=vec3(0.),b=vec3(0.); for(int i=0;i<14;i++){ float t=((float(i)+j)/14.-.5)*.75*v; a+=A(turn_(q,e*3.14159+t,z)); b+=B(turn_(q,(e-1.)*3.14159+t,z)); } return mix(a,b,smoothstep(.4,.6,x))/14.; }` },
  iris: { kind: 'transition', group: 'Soft', name: 'Iris',
    glsl: `vec3 effect(vec2 uv,float x){ vec2 p=(uv-.5)*size/unit; float far=length(.5*size/unit)+.06,e=x*x*(3.-2.*x),r=e*(far+.06)-.06,d=length(p)-r; float w=sin(3.14159*clamp(x,0.,1.)); vec3 c=mix(B(uv),A(uv),smoothstep(-.004,.004,d)); return c*(1.-.55*w*smoothstep(.10,0.,d)*step(0.,d))+vec3(1.,.9,.7)*w*smoothstep(.012,0.,abs(d))*.5; }` },
  melt: { kind: 'transition', group: 'Soft', name: 'Melt',
    glsl: `vec3 effect(vec2 uv,float x){ vec2 p=uv*size/unit; float n=cloud(vec2(p.x*9.,p.y*1.2),221)*.6+cloud(p*4.,222)*.4,run=x*x*(.25+.9*cloud(vec2(p.x*14.,1.),223)); vec3 a=A(vec2(uv.x,min(uv.y+run*.55*(1.-uv.y*.3),1.))); float t=(1.-grey(a))*.5+n*.5,k=smoothstep(t-.16,t+.16,x*1.36-.18); return mix(mix(A(uv),a,smoothstep(0.,.12,x)),B(uv),k); }` },
  ink: { kind: 'transition', group: 'Soft', name: 'Ink',
    glsl: `vec3 effect(vec2 uv,float x){ vec2 p=uv*size/unit,s=size/unit; float n=cloud(p*3.,231)*.5+cloud(p*8.,232)*.3+cloud(p*21.,233)*.2,d=9.; for(int i=0;i<5;i++){ vec2 c=(vec2(rnd(ivec3(i,234,0)),rnd(ivec3(i,235,0)))*.8+.1)*s; d=min(d,length(p-c)+.12*rnd(ivec3(i,236,0))); } float w=smoothstep(0.,.06,x)*smoothstep(1.,.9,x),h=x*x*(max(s.x,s.y)*.95+.75)-.02-d-(n-.5)*.42*min(x*4.,1.); // the drops spread
  float in_=x<=0.?0.:x>=1.?1.:smoothstep(0.,.02,h); vec3 c=mix(A(uv),B(uv),in_); float wet=w*(smoothstep(-.07,0.,h)*(1.-in_)+in_*exp(-max(h,0.)*9.)); return mix(c,vec3(.025,.02,.06),clamp(wet,0.,1.)*.92); }` },
  mosaic: { kind: 'transition', group: 'Broken', name: 'Mosaic',
    glsl: `vec3 effect(vec2 uv,float x){ float w=1.-abs(2.*x-1.); vec2 p=uv; if(w>.04){ float n=max(6.,floor(420.*pow(.018,w))); vec2 g=max(floor(size/unit*n),1.); p=(floor(uv*g)+.5)/g; } return mix(A(p),B(p),smoothstep(.38,.62,x)); }` },
  tiles: { kind: 'transition', group: 'Moving', name: 'Flip tiles',
    glsl: `vec3 effect(vec2 uv,float x){ vec2 g=floor(size/unit*4.+.5),c=floor(uv*g),f=fract(uv*g)-.5; float late=(c.x+(g.y-1.-c.y))/(g.x+g.y-2.)*.75+rnd(ivec3(ivec2(c),241))*.25,t=clamp(x*2.-late,0.,1.); t=t*t*(3.-2.*t); float k=cos(3.14159*t),s=abs(k); if(abs(f.x)>.5*s) return vec3(.015,.018,.028); float fx=f.x/max(s,.001); fx*=1.+(1.-s)*.10*f.y; vec2 q=(c+vec2(clamp(fx,-.5,.5),f.y)+.5)/g; return (t<.5?A(q):B(q))*(.35+.65*s); }` },
  tape: { kind: 'transition', group: 'Broken', name: 'Tape jump',
    glsl: `vec3 effect(vec2 uv,float x){ float w=sin(3.14159*clamp(x,0.,1.)); int fr=int(floor(time*30.+.001)),L=int(uv.y*240.); float roll=smoothstep(0.,1.,x); vec2 p=uv; float y=uv.y+roll*3.; bool b=x>.5; p.y=fract(y); p.x+=(wave(uv.y*5.+time*9.,251,0)*.10+(rnd(ivec3(L,fr,252))-.5)*.07)*w*w; float seam=smoothstep(.05,0.,min(p.y,1.-p.y))*w;
  p=mir(p); float s=.012*w; vec3 c=b?vec3(B(mir(p+vec2(s,0.))).r,B(p).g,B(mir(p-vec2(s,0.))).b):vec3(A(mir(p+vec2(s,0.))).r,A(p).g,A(mir(p-vec2(s,0.))).b); float sn=rnd(ivec3(int(uv.x*size.x/unit*150.),L,fr)),a=smoothstep(.25,.95,w); a*=a; c=mix(c,vec3(sn*sn),a*.8*step(.25,rnd(ivec3(L/9,fr,253)))); return mix(c,vec3(.04),seam*.8); }` },

  ...dark(FILM), // Dark: effects-dark.js
  ...drawn(), // Drawn: effects-drawn.js
  ...cinema(FILM), // Neon noir and Metropolis: effects-cinema.js
  ...blow() // a part of the picture blown away: effects-blow.js
};

/* The colour sliders: always there beside the filter. .5 is "leave it". */
export const COLOUR = { kind: 'colour', name: 'Colour',
  params: { bright: ['Brightness', 0.5], contrast: ['Contrast', 0.5], sat: ['Saturation', 0.5], temp: ['Temperature', 0.5], hue: ['Hue', 0.5], shade: ['Shadows', 0.5], high: ['Highlights', 0.5], vig: ['Vignette', 0] },
  glsl: `vec3 effect(vec2 uv){ vec3 c=S(uv); c*=exp2((bright-.5)*2.4); float y=grey(c); float t=(temp-.5)*2.; c*=vec3(1.+.22*t,1.+.02*t,1.-.26*t);
  c+=(shade-.5)*.55*(1.-smoothstep(0.,.55,y))*(.25+c); c+=(high-.5)*.7*smoothstep(.45,1.,y)*c; c=(c-.45)*(contrast<.5?.4+contrast*1.2:1.+(contrast-.5)*2.4)+.45; y=grey(c); c=mix(vec3(y),c,sat*2.);
  float a=(hue-.5)*6.28318; vec3 u=vec3(.57735); c=c*cos(a)+cross(u,c)*sin(a)+u*dot(u,c)*(1.-cos(a));
  vec2 q=(uv-.5)*1.414; return c*(1.-vig*smoothstep(.25,1.,dot(q,q))); }` };

export const list = (kind) => Object.entries(EFFECTS).filter(([, e]) => e.kind === kind).map(([id]) => id);
export const defOf = (id) => (id === 'colour' ? COLOUR : EFFECTS[id]);
export const defaults = (id) => Object.fromEntries(Object.entries(defOf(id).params || {}).map(([k, v]) => [k, v[1]]));
export const make = (id) => ({ id, strength: 1, kick: defOf(id).kick || 'off', p: defaults(id) });
/* The finish: colour once more, after all the rest (project.finish). As it is made it changes nothing, and is then not drawn at all. */
export const finishing = (e) => !!e && (!!e.keys || !!e.mod || (e.strength > 0 && Object.entries(defaults('colour')).some(([k, v]) => e.p[k] !== v)));
export const emptyLook = () => ({ colour: null, filter: null, fx: [], amount: 1 });
/* What it does, in a few words. */
export const nameOf = (l) => chain(l).map((e) => defOf(e.id).name).join(' + ');
export const isEmpty = (l) => !l || (!l.colour && !l.filter && !l.fx.length);
/* All that a look is made of. */
export const parts = (l) => (l ? [l.colour, l.filter, ...(l.more || []), ...l.fx].filter((e) => e && defOf(e.id)) : []);
/* A look can have several filters, one after the other: `filter` is the first, `more` the ones after it (absent when there is only one). */
export const filtersOf = (l) => (l && l.filter ? [l.filter, ...(l.more || [])] : []);
export function setFilters(l, list) { l.filter = list[0] || null; if (list.length > 1) l.more = list.slice(1, 6); else delete l.more; }
/* What is applied, in order: colour, then the filter, then the FX as they are stacked. */
export const chain = (l) => parts(l).filter((e) => e.strength > 0 || (e.keys && e.keys.strength) || (e.mod && e.mod.strength));

/* ---------- settings that change over time or with the music: the same markers and the same following as a fractal's (js/fractal.js).
   They lie in the seconds of what the look belongs to: from the beginning of a clip or layer, plus its `mark`, which cutting and trimming
   move along (js/speed.js) so that a marker stays where it is in the music. The whole video's look uses the video's own seconds. */
export const ownSecond = (item, start, t) => t - start + (item.mark || 0);
export const moving = (l) => !!l && [l, ...parts(l)].some((e) => e.keys);
/* A look or an effect without its markers, as it is at second s: for another place, where they would mean nothing. What it follows it keeps. */
export function still(x, s = 0) {
  const o = structuredClone(x);
  for (const e of o.p ? [o] : [o, ...parts(o)]) { for (const [id, k] of Object.entries(e.keys || {})) setBase(e, id, keyed(k, s)); delete e.keys; }
  return o;
}
/* How far something has come that runs at a pace which is set: def.go = { name: (p) => pace }. The shader gets it instead of time * pace, which
   would leap each time the pace changes; so what a moving pace adds is summed up step by step. */
const sums = new Map(), STEP = 0.04, used = new Map();
const usedBy = (pace) => { if (!used.has(pace)) { const ids = new Set(); pace(new Proxy({}, { get: (_, id) => { ids.add(id); return 0; } })); used.set(pace, [...ids]); } return used.get(pace); };
export function gone(e, t, s, hear) {
  const go = defOf(e.id).go, out = {};
  for (const name in go) {
    const pace = go[name]; out[name] = pace(e.p) * t;
    const ids = usedBy(pace); if (s === undefined || !ids.some((id) => (e.keys && e.keys[id]) || (e.mod && e.mod[id]))) continue;
    const off = t - s, key = JSON.stringify([e.id, name, ids.map((id) => [e.p[id], e.keys && e.keys[id], e.mod && e.mod[id]]), off.toFixed(4), hear.id, s < 0]), way = s < 0 ? -1 : 1;
    let a = sums.get(key); if (!a) { if (sums.size > 40) sums.delete(sums.keys().next().value); sums.set(key, a = [0]); }
    const n = Math.abs(s) / STEP, i = Math.floor(n), base = pace(e.p);
    while (a.length < i + 2) { const q = way * (a.length - 0.5) * STEP; a.push(a[a.length - 1] + way * STEP * (pace(settle(e, q, q + off, hear).p) - base)); }
    out[name] += a[i] + (a[i + 1] - a[i]) * (n - i);
  }
  return out;
}
/* As it is at its own second s and second t of the video. */
export function settle(e, s, t, hear) {
  if (!e.keys && !e.mod) return e;
  const g = { ...e, ...(e.p ? { p: { ...e.p } } : {}) };
  for (const id of new Set([...Object.keys(e.keys || {}), ...Object.keys(e.mod || {})])) setBase(g, id, valueAt(e, id, s, t, hear));
  return g;
}

/* Looks that come with the app. */
const look = (filter, fx, colour) => {
  const mk = ([id, p, kick]) => { const e = make(id); Object.assign(e.p, p); if (kick) e.kick = kick; return e; };
  return { colour: colour ? mk(['colour', colour]) : null, filter: filter ? mk(filter) : null, fx: fx.map(mk), amount: 1 };
};
export const STARTERS = [
  ['Rented tape', look(['vhs', { age: 0.55, bleed: 0.6 }, 'bar'], [['rgb', { amount: 0.25, edges: 0.7 }, 'beat']])],
  ['Home movie 1974', look(['super8', { age: 0.7, leak: 0.6 }], [], { sat: 0.55, temp: 0.6 })],
  ['Club', look(null, [['glow', { amount: 0.7, tint: 0.3 }, 'beat'], ['punch', { amount: 0.35 }, 'beat'], ['trails', { keepOn: 0.45 }]], { contrast: 0.65, sat: 0.65 })],
  ['Broken broadcast', look(['tv50', { age: 0.7, roll: 0.6 }, 'bar'], [['glitch', { amount: 0.45 }, 'beat']])],
  ...darkLooks.map(([name, ...parts]) => [name, look(...parts)]),
  ...cinemaLooks.map(([name, ...parts]) => [name, look(...parts)])
];

/* A look from a file or an older version: keep what is known, fill in what is missing. */
export function cleanLook(x) {
  const num = (v, d) => (typeof v === 'number' && v >= 0 && v <= 1 ? v : d);
  const one = (e, kind) => {
    const d = e && Object.hasOwn({ ...EFFECTS, colour: 1 }, e.id) ? defOf(e.id) : null;
    if (!d || d.kind !== kind) return null;
    const m = make(e.id);
    for (const k of Object.keys(m.p)) m.p[k] = num(e.p && e.p[k], m.p[k]);
    m.strength = num(e.strength, 1);
    if (d.kick && ['off', ...SOURCES].includes(e.kick)) m.kick = e.kick;
    if (d.area) { const a = cleanArea(e.area); if (a) m.area = a; }
    return cleanMoves(m, e, -1e6);
  };
  const l = { colour: one(x.colour, 'colour'), filter: one(x.filter, 'filter'), fx: (Array.isArray(x.fx) ? x.fx : []).map((e) => one(e, 'fx')).filter(Boolean).slice(0, 12), amount: num(x.amount, 1) };
  const more = (Array.isArray(x.more) ? x.more : []).map((e) => one(e, 'filter')).filter((e) => e && e.id !== l.filter?.id).slice(0, 5); if (l.filter && more.length) l.more = more;
  return cleanMoves(l, x, -1e6);
}
