/* Every filter, FX and transition. To add one, add an entry here; the tabs, sliders, previews and
   the render all follow from it.

   kind    'filter' (how the picture looks), 'fx' (what happens to it), 'transition' (from A to B)
   params  sliders 0..1, each a GLSL float of the same name: [label, start value]
   glsl    filter/fx:   vec3 effect(vec2 uv)            read the picture with S(uv)
           transition:  vec3 effect(vec2 uv, float x)   A(uv) and B(uv); x goes 0..1 and must give
                        exactly A at 0 and B at 1
   Given: size (pixels), unit (short side, pixels), time (s), pulse (1 on the kick, dying away),
          drive (the same, or 1 when no kick is chosen), rnd(), wave(), cloud(), mir()
   uv runs 0..1 with y upwards. Measure in parts of the picture, never in pixels, or the preview
   and the render will differ.
   kick    what it kicks with to begin with: off | bar | beat | hit (absent = no such choice)
   mips    ask for blurred copies of the picture (textureLod)      before   a pass of its own first
   history also gets the last finished picture, as last(uv), with dt  hint     shown under the sliders */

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

export const EFFECTS = {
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
    params: { segments: ['Segments', 0.4], spin: ['Spin', 0.3], zoom: ['Zoom', 0.3], drift: ['Drift', 0.4] },
    glsl: `vec3 effect(vec2 uv){ vec2 p=(uv-.5)*size/unit; float n=floor(3.+segments*9.),r=length(p)*(1.6-zoom*1.2)*(1.-.28*pulse),a=atan(p.y,p.x)+spin*time*.8+.5236;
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

  trails: { kind: 'fx', group: 'Motion', name: 'Trails', kick: 'off', history: true, moving: true, hint: 'Trails need movement: press play to see them.',
    params: { keepOn: ['Length', 0.6], light: ['Light', 0.5], grow: ['Grow', 0.2], turn: ['Colour drift', 0.2] },
    glsl: `uniform sampler2D prev; uniform float dt; vec3 effect(vec2 uv){ vec3 c=S(uv); if(dt<=0.) return c; float k=dt*30.; float z=1.-(.045*grow+.06*pulse)*k; vec3 l=texture(prev,(uv-.5)*z+.5).rgb;
  l=mix(l,l.brg,turn*.12*k); float keep=pow(mix(.55,.965,keepOn),k); return mix(mix(c,l,keep*.93),max(c,l*keep-.002*k),light); }` },

  // ---------------------------------------------------------------- transitions
  crossfade: { kind: 'transition', name: 'Crossfade', glsl: `vec3 effect(vec2 uv,float x){ return mix(A(uv),B(uv),x*x*(3.-2.*x)); }` },
  black: { kind: 'transition', name: 'Through black', glsl: `vec3 effect(vec2 uv,float x){ float a=1.-smoothstep(0.,.5,x),b=smoothstep(.5,1.,x); return A(uv)*a+B(uv)*b; }` },
  whip: { kind: 'transition', name: 'Whip pan',
    glsl: `vec3 strip(vec2 p){ float k=floor(p.x); vec2 q=vec2(p.x-k,p.y); if(mod(abs(k),2.)>.5&&k<2.5) q.x=1.-q.x; return k<.5?A(q):k>2.5?B(q):(k<1.5?A(q):B(q)); }
vec3 effect(vec2 uv,float x){ float e=x<.5?4.*x*x*x:1.-pow(2.-2.*x,3.)*.5,v=12.*pow(min(x,1.-x),2.),j=rnd(ivec3(ivec2(uv*size),5)); vec3 c=vec3(0.);
  for(int i=0;i<14;i++){ float t=((float(i)+j)/14.-.5)*v*.16; c+=strip(vec2(clamp(uv.x+e*3.+t,0.,3.9999),uv.y)); } return c/14.; }` },
  through: { kind: 'transition', name: 'Zoom through',
    glsl: `vec3 effect(vec2 uv,float x){ vec2 q=uv-.5; float e=x<.5?4.*x*x*x:1.-pow(2.-2.*x,3.)*.5,v=4.*x*(1.-x); float j=rnd(ivec3(ivec2(uv*size),5)),za=exp(-e*2.2),zb=exp((1.-e)*1.6); vec3 a=vec3(0.),b=vec3(0.);
  for(int i=0;i<12;i++){ float t=1.-((float(i)+j)/12.)*.32*v; a+=A(mir(q*za*t+.5)); b+=B(mir(q*zb*t+.5)); } return mix(a,b,smoothstep(.35,.65,x))/12.; }` },
  shatter: { kind: 'transition', name: 'Glitch',
    glsl: `vec3 effect(vec2 uv,float x){ float a=sin(3.14159*clamp(x,0.,1.)); int fr=int(floor(time*24.+.001)); vec2 g=size/unit*vec2(5.,16.); ivec2 b=ivec2(floor(uv*g)); int r=int(floor(uv.y*26.));
  bool in_=rnd(ivec3(b,3))*.96+.02<x; vec2 p=uv; if(rnd(ivec3(r,fr,1))<a*.6) p.x+=(rnd(ivec3(r,fr,2))-.5)*.45*a; float s=.035*a*(rnd(ivec3(r,fr,4))+.3); vec2 u=mir(p+vec2(s,0.)),w=mir(p-vec2(s,0.)); p=mir(p);
  return in_?vec3(B(u).r,B(p).g,B(w).b):vec3(A(u).r,A(p).g,A(w).b); }` },
  burn: { kind: 'transition', name: 'Film burn',
    glsl: `vec3 effect(vec2 uv,float x){ vec2 p=uv*size/unit; float n=cloud(p*2.2+vec2(time*.5,0.),1)*.55+cloud(p*5.+vec2(0.,time*.9),2)*.3+cloud(p*13.,3)*.15; float h=x*1.7-.35-n; // how far the fire has come here
  vec3 a=A(uv),b=B(uv); float live=smoothstep(0.,.08,x)*smoothstep(1.,.88,x); float hot=smoothstep(-.34,0.,h)*live,gone=smoothstep(.0,.30,h); a=mix(a,a*vec3(1.4,.8,.45),hot);
  vec3 c=mix(a,b,x<=0.?0.:x>=1.?1.:gone); float rim=exp(-pow((h-.06)*7.5,2.))*live; return c+vec3(1.5,.62,.14)*rim+vec3(1.,.85,.6)*pow(rim,3.)*.9; }` }
};

/* The colour sliders: always there beside the filter. .5 is "leave it". */
export const COLOUR = { kind: 'colour', name: 'Colour',
  params: { bright: ['Brightness', 0.5], contrast: ['Contrast', 0.5], sat: ['Saturation', 0.5], temp: ['Temperature', 0.5], shade: ['Shadows', 0.5], high: ['Highlights', 0.5], vig: ['Vignette', 0] },
  glsl: `vec3 effect(vec2 uv){ vec3 c=S(uv); c*=exp2((bright-.5)*2.4); float y=grey(c); float t=(temp-.5)*2.; c*=vec3(1.+.22*t,1.+.02*t,1.-.26*t);
  c+=(shade-.5)*.55*(1.-smoothstep(0.,.55,y))*(.25+c); c+=(high-.5)*.7*smoothstep(.45,1.,y)*c; c=(c-.45)*(contrast<.5?.4+contrast*1.2:1.+(contrast-.5)*2.4)+.45; y=grey(c); c=mix(vec3(y),c,sat*2.);
  vec2 q=(uv-.5)*1.414; return c*(1.-vig*smoothstep(.25,1.,dot(q,q))); }` };

export const list = (kind) => Object.entries(EFFECTS).filter(([, e]) => e.kind === kind).map(([id]) => id);
export const defOf = (id) => (id === 'colour' ? COLOUR : EFFECTS[id]);
export const defaults = (id) => Object.fromEntries(Object.entries(defOf(id).params || {}).map(([k, v]) => [k, v[1]]));
export const make = (id) => ({ id, strength: 1, kick: defOf(id).kick || 'off', p: defaults(id) });
export const emptyLook = () => ({ colour: null, filter: null, fx: [], amount: 1 });
export const isEmpty = (l) => !l || (!l.colour && !l.filter && !l.fx.length);
/* What is applied, in order: colour, then the filter, then the FX as they are stacked. */
export const chain = (l) => (l ? [l.colour, l.filter, ...l.fx].filter((e) => e && defOf(e.id) && e.strength > 0) : []);

/* Looks that come with the app. */
const look = (filter, fx, colour) => {
  const mk = ([id, p, kick]) => { const e = make(id); Object.assign(e.p, p); if (kick) e.kick = kick; return e; };
  return { colour: colour ? mk(['colour', colour]) : null, filter: filter ? mk(filter) : null, fx: fx.map(mk), amount: 1 };
};
export const STARTERS = [
  ['Rented tape', look(['vhs', { age: 0.55, bleed: 0.6 }, 'bar'], [['rgb', { amount: 0.25, edges: 0.7 }, 'beat']])],
  ['Home movie 1974', look(['super8', { age: 0.7, leak: 0.6 }], [], { sat: 0.55, temp: 0.6 })],
  ['Club', look(null, [['glow', { amount: 0.7, tint: 0.3 }, 'beat'], ['punch', { amount: 0.35 }, 'beat'], ['trails', { keepOn: 0.45 }]], { contrast: 0.65, sat: 0.65 })],
  ['Broken broadcast', look(['tv50', { age: 0.7, roll: 0.6 }, 'bar'], [['glitch', { amount: 0.45 }, 'beat']])]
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
    if (d.kick && ['off', 'bar', 'beat', 'hit'].includes(e.kick)) m.kick = e.kick;
    return m;
  };
  return { colour: one(x.colour, 'colour'), filter: one(x.filter, 'filter'), fx: (Array.isArray(x.fx) ? x.fx : []).map((e) => one(e, 'fx')).filter(Boolean).slice(0, 12), amount: num(x.amount, 1) };
}
