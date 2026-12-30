/* Two films as sets of filters, effects and looks. How an entry is written stands in effects.js.
   Neon noir: the city of Blade Runner (1982, photographed by Jordan Cronenweth) and of its sequel: wet, smoky night, teal dark and
   coloured light, light that comes from outside the picture through blinds, smoke and rain; and the orange dust of the desert city.
   Metropolis: Fritz Lang's film of 1927: silver black-and-white that hardly saw red, light that glows, the rings of light round the
   machine woman, the arcs of the laboratory, the steam of the machine hall and the pictures laid over each other.
   film = the functions for dust, grain and scratches shared with the film filters */
import { FOG, SOFT } from './effects-dark.js';

/* Rain on a pane of glass, seen from inside. Beads that sit, and drops that gather weight, run, stick and run again, leaving a wet
   track with small beads in it. xy = where the drop is thick (-1..1 across it), z = how much drop, w = how wet the track is. */
const GLASS = `
vec4 bead_(vec2 d,float r){ float l=length(d)/r; return l<1.?vec4(d/r,smoothstep(1.,.82,l),0.):vec4(0.); }
vec4 beads_(vec2 q,float n,float some,float t,int s){ vec2 g=q*n; ivec2 i=ivec2(floor(g)); vec4 o=vec4(0.);
  for(int y=-1;y<=1;y++) for(int x=-1;x<=1;x++){ ivec2 k=i+ivec2(x,y); float h=rnd(ivec3(k,s)); if(h>some) continue; float life=fract(t*(.03+.05*rnd(ivec3(k,s+3)))+rnd(ivec3(k,s+4)));
    vec2 at=vec2(k)+.5+(vec2(rnd(ivec3(k,s+1)),rnd(ivec3(k,s+2)))-.5)*.8; float r=(.10+.30*rnd(ivec3(k,s+5)))*smoothstep(0.,.08,life)*smoothstep(1.,.85,life); vec4 b=bead_(g-at,max(r,1e-3)); if(b.z>o.z) o=b; } return o; }
vec4 runs_(vec2 q,float n,float some,float t,int s){ float gx=q.x*n,col=floor(gx),top=size.y/unit; vec4 o=vec4(0.);
  for(int x=-1;x<=1;x++){ int c=int(col)+x; float v=.05+.11*rnd(ivec3(c,s,1)),ph=rnd(ivec3(c,s,2)),u=t*v+ph,turn=floor(u),f=fract(u); if(rnd(ivec3(c,int(turn),s+3))>some) continue;
    f=f+.045*sin(f*31.)+.03*sin(f*73.+ph*9.); float head=(1.12-f*1.3)*top,r=.20+.22*rnd(ivec3(c,int(turn),s+4)); // it sticks and lets go
    float wob=.28*wave(q.y*n*.35,c,s+5)+.10*wave(q.y*n*1.3,c,s+6),cx=float(c)+.5+(rnd(ivec3(c,int(turn),s+7))-.5)*.4+wob,dx=gx-cx,dy=(q.y-head)*n;
    vec4 b=bead_(vec2(dx,dy*.8+.12*r),r); if(b.z>o.z) o.xyz=b.xyz;
    if(dy>0.){ float age=dy/(n*top),w=r*mix(.75,.35,smoothstep(0.,.5,age)); o.w=max(o.w,smoothstep(w,w*.5,abs(dx))*smoothstep(.75,.0,age));
      float k=floor(dy*1.6),by=(k+.5)/1.6; vec4 e=bead_(vec2(dx-(rnd(ivec3(c,int(k),s+8))-.5)*r,dy-by),r*.42*(1.-smoothstep(.1,.6,age))*step(.35,rnd(ivec3(c,int(k)+int(turn)*31,s+9)))+1e-3); if(e.z>o.z) o.xyz=e.xyz; } }
  return o; }
`;
const ORTHO = `float ortho_(vec3 c){ return dot(c,vec3(.09,.42,.49)); }\n`; // the film of the twenties hardly saw red: lips are dark, skies white

export const cinema = (film) => ({
  // ================================================================ Neon noir
  neonnoir: { kind: 'filter', group: 'Neon noir', name: 'Neon noir', kick: 'off', mips: true,
    params: { teal: ['Teal dark', 0.6], neon: ['Neon', 0.55], halo: ['Halation', 0.5], smoke: ['Smoke', 0.4], grain: ['Grain', 0.35] },
    hint: 'Night in the city of 2019: the dark goes teal, what is coloured and bright burns, and smoke hangs in between.',
    glsl: film + FOG + SOFT + `vec3 effect(vec2 uv){ int fr=int(floor(time*24.+.001)); vec2 q=uv*size/unit,dx=vec2(.0016*unit/size.x,0.); vec3 c=S(uv)*.5+(S(uv+dx)+S(uv-dx))*.25; c*=mix(1.,clamp(.26/max(mean_(),.03),1.,2.2),.6); // a wide lens, soft sideways; and a night that is too dark to see is opened up
  float y=grey(c),mx=max(c.r,max(c.g,c.b)),mn=min(c.r,min(c.g,c.b)),sat=(mx-mn)/max(mx,.02),lamp=smoothstep(.25,.6,sat)*smoothstep(.35,.8,mx),warm=smoothstep(0.,.25,c.r-c.b);
  c=curve(c,.4); vec3 dull=mix(vec3(y),c,.6)*mix(vec3(1.),vec3(.52,.98,1.12),teal*(1.-.55*warm))+vec3(-.004,.030,.044)*teal*(1.-smoothstep(0.,.45,y));
  vec3 lit=mix(vec3(y),c,1.+1.1*neon)*(1.+.6*neon); c=mix(dull,lit,clamp(lamp*(.35+neon)+warm*smoothstep(.55,.95,y)*.4,0.,1.));
  vec3 g=lit_(uv,.42); float gy=grey(g); vec3 own=mix(vec3(gy),g,1.6); // light blooms in its own colour, and red most of all, as it does in film
  c=1.-(1.-clamp(c,0.,1.))*(1.-clamp((own*.75+vec3(gy)*vec3(1.2,.42,.22)*.6)*halo*1.5*(1.+pulse*1.2),0.,1.));
  float n=fog(q*1.4+vec2(time*.03,time*.012),701); vec3 air=blur_(uv,.12)*vec3(.72,.92,1.)+vec3(.020,.042,.052); c=mix(c,air*1.25,smoke*(.08+.42*n));
  c+=grains(uv,fr)*grain*.12*(1.1-y); return c*(1.-.5*pow(corner(uv),2.)); }` },

  amberdust: { kind: 'filter', group: 'Neon noir', name: 'Orange dust', kick: 'off', mips: true,
    go: { go: (p) => 0.02 + 0.1 * p.dust },
    params: { dust: ['Dust', 0.6], heat: ['Burnt', 0.5], keep: ['Colour left', 0.12], sun: ['Sun through it', 0.4], grain: ['Grain', 0.3] },
    hint: 'The desert city: everything stands in orange dust, and what is far away is only a shade of it.',
    glsl: film + FOG + SOFT + `vec3 effect(vec2 uv){ int fr=int(floor(time*24.+.001)); vec2 q=uv*size/unit; vec3 c=soft(uv,.0012),w=blur_(uv,.07); float y=grey(c),far=grey(w),gain=clamp(.45/max(mean_(),.05),.8,2.2); y*=mix(1.,gain,.6); far*=mix(1.,gain,.6);
  float n=fog(q*1.2+vec2(go,go*.3),711),d=dust*(.55+.45*n),v=mix(y,mix(far,.56,.55)+(y-far)*.45,d); v=clamp(v+sun*.22*smoothstep(.2,1.,uv.y)*(.4+.6*far)*(1.+pulse),0.,1.);
  vec3 lo=mix(vec3(.10,.045,.015),vec3(.11,.025,.012),heat),mid=mix(vec3(.80,.47,.13),vec3(.86,.30,.05),heat),hi=mix(vec3(1.,.86,.52),vec3(1.,.70,.30),heat);
  vec3 o=mix(lo,mid,smoothstep(0.,.55,v)); o=mix(o,hi,smoothstep(.5,1.,v)); o=mix(o,o*.45+c*vec3(1.05,.85,.6)*.75,keep);
  o+=grains(uv,fr)*grain*.10*(1.1-v); return o*(1.-.4*pow(corner(uv),2.2)); }` },

  blinds: { kind: 'fx', group: 'Neon noir', name: 'Light through blinds', kick: 'off', mips: true,
    go: { go: (p) => p.drift * 0.5 }, params: { amount: ['Amount', 0.6], slats: ['Slats', 0.45], slant: ['Slant', 0.4], drift: ['Drift', 0.25], smoke: ['Smoke in the light', 0.45], tint: ['Warmth', 0.7] },
    hint: 'A lamp outside the window, the blinds half shut. The light moves as if something passed out there.',
    glsl: FOG + SOFT + `vec3 effect(vec2 uv){ vec2 q=uv*size/unit; float a=(slant-.5)*1.3,n=mix(4.,15.,slats),x=(q.y*cos(a)-q.x*sin(a))*n*(1.+.10*q.x)+go+.08*wave(q.x*1.3+go*.3,721,0),f=fract(x),pen=.10+.10*smoke;
  float band=smoothstep(0.,pen,f)*smoothstep(.56+pen,.56,f),bar=smoothstep(.0,.035,abs(fract(q.x*.62+q.y*.1*sin(a)+.31+go*.07)-.5)-.035); band*=.25+.75*bar; // and the frame of the window
  float sweep=.75+.25*wave(go*2.+q.x*.8,722,0); vec3 c=S(uv),warm=mix(vec3(.72,.90,1.15),vec3(1.20,.92,.60),tint); float y=grey(c),on=band*sweep*(.55+.45*drive);
  vec3 dark=c*mix(1.,.34,amount),lit=c*(1.+.55*amount)*mix(vec3(1.),warm,.6)+warm*.05*amount; c=mix(dark,lit,on);
  float sm=fog(q*2.2+vec2(go*.4,-go*.2),723); return c+warm*on*smoke*amount*(.05+.16*sm)*(1.-.5*y); }` },

  beams: { kind: 'fx', group: 'Neon noir', name: 'Searchlights', kick: 'off', mips: true,
    go: { go: (p) => 0.15 + 0.9 * p.speed }, params: { amount: ['Amount', 0.55], count: ['Beams', 0.5], speed: ['Sweep', 0.35], width: ['Width', 0.55], smoke: ['Smoke', 0.6], tint: ['Cold to warm', 0.15] },
    hint: 'Lights from above that search through smoke. What they pass over lights up.',
    glsl: FOG + SOFT + `vec3 effect(vec2 uv){ vec2 s=size/unit,q=uv*s; float L=0.,n=1.+floor(count*3.99);
  for(int i=0;i<4;i++){ if(float(i)>=n) break; vec2 o=vec2((.15+.7*rnd(ivec3(i,731,0)))*s.x,s.y+.10+.25*rnd(ivec3(i,732,0))); float ang=-1.5708+.85*sin(go*(.5+.6*rnd(ivec3(i,733,0)))+6.283*rnd(ivec3(i,734,0)));
    vec2 d=vec2(cos(ang),sin(ang)),r=q-o; float al=dot(r,d),ac=abs(r.x*d.y-r.y*d.x),w=(.012+.07*width)*(.35+al*1.1); L+=exp(-ac*ac/(w*w))*smoothstep(0.,.2,al)/(1.+al*.9); }
  float sm=fog(q*1.8+vec2(go*.12,-go*.05),735),thin=fog(q*5.+vec2(-go*.2,go*.08),737); vec3 col=mix(vec3(.62,.82,1.15),vec3(1.2,.92,.62),tint),c=S(uv); float k=amount*(.5+.5*drive);
  c*=1.+L*k*1.3; vec3 air=col*L*k*(.10+smoke*(.25+.75*sm)*(.7+.3*thin))*1.1; return 1.-(1.-clamp(c,0.,1.))*(1.-clamp(air,0.,1.)); }` },

  neonwash: { kind: 'fx', group: 'Neon noir', name: 'Neon signs', kick: 'beat', mips: true,
    params: { amount: ['Amount', 0.55], pair: ['Colours', 0.1], flick: ['Flicker', 0.4], reach: ['Reach', 0.5], wet: ['Glow in the air', 0.4] },
    hint: 'Signs just outside the picture, one on each side. Their colours fall over everything, and the tubes are not quite steady.',
    glsl: SOFT + `vec3 hue_(float h){ return clamp(abs(fract(h+vec3(0.,.6667,.3333))*6.-3.)-1.,0.,1.); }
float tube_(int k){ int fr=int(floor(time*30.+.001)); float slow=.85+.15*wave(time*.7,k,741),cut=step(flick*.30,rnd(ivec3(fr/2,k,742)))*step(flick*.5,.5+.5*wave(time*2.3,k,743)+.6*(1.-flick)); // a tube that stutters, and one that dies for a moment
  return slow*mix(1.,cut,flick)*(.55+.45*drive)+pulse*.35; }
vec3 effect(vec2 uv){ vec2 s=size/unit,q=uv*s; vec3 c=S(uv),soft_=blur_(uv,.03); float y=grey(c),h=pair*.9,r=mix(.6,1.6,reach);
  vec3 a=hue_(.88+h)*vec3(1.,.9,1.),b=hue_(.50+h*1.3),t=hue_(.0+h*.7); a=mix(a,a*a,.2); // pink and cyan to begin with
  float ia=tube_(1)/(1.+pow(length((q-vec2(-.12,.62*s.y))/r)*1.9,2.)),ib=tube_(2)/(1.+pow(length((q-vec2(s.x+.12,.40*s.y))/r)*1.9,2.)),it=.6*tube_(3)/(1.+pow(length((q-vec2(.5*s.x,s.y+.2))/r)*2.4,2.));
  vec3 light=a*ia+b*ib+t*it; float catch_=.25+.75*smoothstep(.02,.6,grey(soft_)); // what is there to be lit
  c=c*(1.-.25*amount)+(c*1.6+.10)*light*amount*catch_*1.15; return 1.-(1.-clamp(c,0.,1.))*(1.-clamp(light*wet*amount*.22,0.,1.)); }` },

  wetglass: { kind: 'fx', group: 'Neon noir', name: 'Rain on the window', kick: 'off', mips: true,
    go: { go: (p) => 0.25 + 1.5 * p.speed }, params: { amount: ['Rain', 0.5], size_: ['Drop size', 0.5], mist: ['Misted glass', 0.5], speed: ['Running', 0.4] },
    hint: 'Seen through a window in the rain. Drops show the world sharp and upside down; the glass between them is misted.',
    glsl: SOFT + GLASS + `vec3 effect(vec2 uv){ vec2 q=uv*size/unit; float n=mix(20.,7.,size_);
  vec4 a=runs_(q,n*.55,amount*.85,go,751),b=runs_(q+3.7,n*.95,amount*.6,go*1.25,761),d=beads_(q,n*1.5,amount*.55,time,771),e=beads_(q+1.3,n*3.4,amount*.7+.1,time,781);
  vec4 m=a; if(b.z>m.z) m.xyz=b.xyz; if(d.z>m.z) m.xyz=d.xyz; if(e.z>m.z) m.xyz=e.xyz; float track=max(a.w,b.w);
  float l=length(m.xy); vec2 bend=-m.xy*(.5+1.1*l*l)*m.z*mix(.035,.10,size_)*unit/size; // a drop is a small strong lens
  float fogged=mist*(1.-.8*track)*(1.-m.z); vec3 c=mix(S(uv+bend),blur_(uv,.004+.03*mist),fogged)+vec3(.035,.04,.045)*fogged;
  c*=1.-.45*m.z*smoothstep(.55,1.,l)*smoothstep(-.2,.9,m.y); c+=m.z*pow(max(0.,dot(m.xy,vec2(-.45,-.75))),3.)*.5*(.3+grey(blur_(uv,.05))); return c; }` },

  enhance: { kind: 'fx', group: 'Neon noir', name: 'Enhance', kick: 'bar',
    params: { amount: ['How far in', 0.5], cx: ['Left to right', 0.5], cy: ['Up and down', 0.55], grid: ['Grid', 0.5], tint: ['Monitor', 0.5] },
    hint: 'The machine that searches a photograph: on the kick it goes in on one part, line by line.',
    glsl: `vec3 effect(vec2 uv){ float z=1.+amount*2.2,k=smoothstep(.04,.16,drive); vec2 at=vec2(cx,cy),s=size/unit,q=uv*s; int fr=int(floor(time*30.+.001));
  float front=1.-smoothstep(1.,.55,drive)*1.15,in_=k*step(front,uv.y+.004*rnd(ivec3(int(uv.y*size.y),fr,791))); // the new picture is written from the top down
  vec2 p=mix(uv,at+(uv-at)/z,in_); vec3 c=S(clamp(p,0.,1.)); float y=grey(c); vec3 mon=vec3(y)*vec3(.55,.95,1.05)+vec3(0.,.02,.03); c=mix(c,mix(c,mon,.8),tint);
  c*=1.-.10*tint*(.5+.5*cos(uv.y*size.y/unit*820.))*smoothstep(1.2,2.4,size.y/410.); float px=1.5/unit;
  vec2 g=abs(fract(p*s*mix(4.,10.,grid)+.5)-.5)/mix(4.,10.,grid)*mix(1.,z,in_); float lines=smoothstep(px,0.,min(g.x,g.y))*.22+smoothstep(px,0.,min(abs(q.x-at.x*s.x),abs(q.y-at.y*s.y)))*.30;
  vec2 box=abs(uv-at)-.5/z*vec2(1.); float frame_=smoothstep(px*2.,0.,abs(max(box.x*s.x,box.y*s.y)))*(1.-in_)*smoothstep(.0,.2,drive);
  c+=vec3(.35,.95,1.)*(lines*grid+frame_*.8)*(.6+.4*step(.3,fract(time*3.))); c+=vec3(.6,1.,1.)*.5*smoothstep(.012,0.,abs(uv.y-front))*k*step(drive,.999); return c; }` },

  // ================================================================ Metropolis
  ufa: { kind: 'filter', group: 'Metropolis', name: 'Silver 1927', kick: 'off', mips: true,
    params: { light: ['Light and shadow', 0.5], glow: ['Glow', 0.5], tone: ['Toned', 0.0], flicker: ['Flicker', 0.3], iris: ['Iris', 0.25], age: ['Age', 0.3] },
    hint: 'The great silent films as they looked when new: silver, deep, glowing, and lit like a stage.',
    glsl: film + FOG + SOFT + ORTHO + `vec3 effect(vec2 uv){ int fr=int(floor(time*18.+.001)); float ft=float(fr)/18.; vec2 p=(uv-.5)*.985+.5+vec2(wave(ft*4.,801,0),wave(ft*6.,802,0)*1.5)*.004*(.3+age);
  float y=ortho_(soft(p,.0014)),wide=ortho_(blur_(p,.09)),gain=clamp(.42/max(mean_(),.05),.8,2.3); y*=mix(1.,gain,.7); wide*=mix(1.,gain,.7);
  y+=(y-wide)*light*.6; float w=mix(.66,.36,light); y=smoothstep(.46-w,.46+w,y); y=mix(y,y*y*(3.-2.*y),.4*light); // lit like a stage: the light is gathered, the rest falls away
  float g=ortho_(lit_(p,.55/gain))*gain; y=1.-(1.-y)*(1.-clamp(g*glow*.9*(1.+pulse),0.,.85)); y=mix(y,ortho_(blur_(p,.012))*gain,.12*glow); // lenses without coating: the light spreads
  y*=1.+flicker*((rnd(ivec3(fr,803,0))-.5)*.30+wave(ft*1.3,804,0)*.10); y+=grains(p*.8,fr)*(.05+.10*age)*(1.1-y);
  y+=lines_(p,fr,max(age-.35,0.)*.6)*.16; y=mix(y,.9,specks(p,fr,age*.6,12.)*.8*step(.4,rnd(ivec3(fr,805,1))));
  float v=length((uv-.5)*vec2(min(size.x/size.y,1.),min(size.y/size.x,1.)))*2.; y*=1.-smoothstep(mix(1.75,.80,iris),mix(2.,1.15,iris),v); y*=1.-.3*pow(corner(uv),2.)*(.5+age);
  float t=tone*3.; vec3 amber=vec3(y*1.08+.03,y*.90+.012,y*.60),blue=vec3(y*.66,y*.88+.01,y*1.10+.035),rose=vec3(y*1.08+.03,y*.80,y*.84+.02),o=vec3(y); // the prints were dyed: amber for lamplight, blue for night
  o=mix(o,amber,clamp(t,0.,1.)); o=mix(o,blue,clamp(t-1.,0.,1.)); o=mix(o,rose,clamp(t-2.,0.,1.)); return o; }` },

  poster27: { kind: 'filter', group: 'Metropolis', name: 'Poster 1927', kick: 'off', mips: true,
    params: { bold: ['Bold shapes', 0.4], gold: ['Gold', 0.6], crayon: ['Crayon', 0.5], paper: ['Paper', 0.4] },
    hint: 'Printed from stone in four inks: black, bronze, gold and the paper itself.',
    glsl: FOG + SOFT + ORTHO + `vec3 effect(vec2 uv){ vec2 q=uv*size/unit; float r=mix(.0025,.012,bold),y=ortho_(blur_(uv,r)),wide=ortho_(blur_(uv,.10)),gain=clamp(.45/max(mean_(),.05),.8,2.2); y=(y+(y-wide)*(.5+bold))*mix(1.,gain,.7);
  float n=cloud(q*210.,811)*.5+cloud(q*420.+3.,812)*.3+cloud(q*70.,813)*.2,v=y+(n-.5)*crayon*.30+pulse*.08,a=fwidth(v)*.9+.004; // the grain of the stone breaks every edge a little
  float t1=smoothstep(.20-a,.20+a,v),t2=smoothstep(.44-a,.44+a,v),t3=smoothstep(.70-a,.70+a,v);
  vec3 pap=mix(vec3(.96,.93,.84),vec3(.90,.83,.66),paper)*(1.-.06*paper*(fog(q*5.,814)-.5)*2.),k=vec3(.07,.06,.06),br=mix(vec3(.36,.30,.26),vec3(.42,.24,.10),gold),go_=mix(vec3(.66,.62,.54),vec3(.84,.62,.22),gold);
  vec3 o=mix(k,br,t1); o=mix(o,go_,t2); o=mix(o,pap,t3); return o*(1.-.10*crayon*(1.-t3)*(n-.3)); }` },

  rings: { kind: 'fx', group: 'Metropolis', name: 'Rings of light', kick: 'beat',
    go: { go: (p) => 0.3 + 1.6 * p.speed }, params: { amount: ['Amount', 0.6], count: ['Rings', 0.4], speed: ['Speed', 0.4], wide: ['Width', 0.5], cx: ['Left to right', 0.5], tint: ['White to violet', 0.25] },
    hint: 'Rings of light that rise and sink round whoever stands in the middle, as round the machine woman.',
    glsl: `vec3 effect(vec2 uv){ vec2 s=size/unit,q=uv*s-vec2(cx*s.x,0.); int fr=int(floor(time*24.+.001)); float n=2.+floor(count*5.99),R=mix(.16,.46,wide)*min(s.x,1.3),L=0.,H=0.;
  for(int i=0;i<8;i++){ if(float(i)>=n) break; float ph=float(i)/n,yc=(.5+.46*sin(go*(.8+.13*float(i))+ph*6.283))*s.y,rr=R*(.85+.3*rnd(ivec3(i,821,0)));
    vec2 e=vec2(q.x/rr,(q.y-yc)/(rr*.26)); float l=length(e),d=abs(l-1.)*rr*.55,front=mix(.30,1.,smoothstep(.25,-.25,e.y/max(l,1e-3))),fl=.8+.2*rnd(ivec3(fr,i,822));
    L+=exp(-d*d/2.4e-5)*front*fl; H+=front*fl*.020/(d+.016); }
  vec3 col=mix(vec3(1.,.98,.92),vec3(.72,.62,1.25),tint),c=S(uv); float k=amount*(.55+.45*drive)+pulse*.2; c*=1.+H*k*.9; return 1.-(1.-clamp(c,0.,1.))*(1.-clamp(col*(L*1.3+H*.45)*k,0.,1.)); }` },

  arcs: { kind: 'fx', group: 'Metropolis', name: 'Lightning arcs', kick: 'hit',
    params: { amount: ['Amount', 0.6], count: ['Arcs', 0.4], wild: ['Wild', 0.5], reach: ['From above to across', 0.3], tint: ['Blue to violet', 0.3] },
    hint: 'The laboratory: electricity that jumps. On the kick it strikes.',
    glsl: `float arc_(vec2 q,vec2 a,vec2 b,int k,float wild_){ vec2 d=b-a; float len=length(d); d/=len; vec2 r=q-a; float t=dot(r,d)/len; if(t<-.05||t>1.05) return 0.; float pin=sin(3.14159*clamp(t,0.,1.));
  float off=(wave(t*5.,k,831)*.11+wave(t*13.,k,832)*.045+wave(t*37.,k,833)*.016+wave(t*90.,k,834)*.006)*pin*(.4+1.6*wild_)*len,x=abs(r.x*d.y-r.y*d.x-off); return exp(-x*x/2.2e-6)+.0030/(x+.004)*.35; }
vec3 effect(vec2 uv){ vec2 s=size/unit,q=uv*s; int fr=int(floor(time*30.+.001)),strike=fr/2; float n=1.+floor(count*4.99),L=0.,live=drive*drive;
  for(int i=0;i<6;i++){ if(float(i)>=n) break; int k=strike*7+i; float side=rnd(ivec3(i,strike/6,835)); vec2 a=vec2((.12+.76*rnd(ivec3(i,strike/9,836)))*s.x,s.y+.02),b=mix(vec2(a.x+(rnd(ivec3(k,837,0))-.5)*.5,s.y*(.25+.5*rnd(ivec3(k,838,0)))),vec2((side<.5?.0:1.)*s.x,s.y*(.2+.7*rnd(ivec3(k,839,0)))),step(1.-reach,rnd(ivec3(i,strike/5,840))));
    L+=arc_(q,a,b,k,wild)*step(rnd(ivec3(k,841,0)),.35+.65*live); }
  vec3 col=mix(vec3(.62,.80,1.25),vec3(.86,.62,1.3),tint),c=S(uv); float k=amount*(.25+.75*live); float flash=min(L,1.)*0.+k*live*.35*step(.5,rnd(ivec3(strike,842,0)));
  c*=1.+flash*(1.3-grey(c)); c+=col*flash*.05; return 1.-(1.-clamp(c,0.,1.))*(1.-clamp((col*.7+.3)*L*k*1.4,0.,1.)); }` },

  steam: { kind: 'fx', group: 'Metropolis', name: 'Steam', kick: 'beat', mips: true,
    go: { go: (p) => 0.25 + 0.9 * p.speed }, params: { amount: ['Amount', 0.55], jets: ['Jets', 0.45], high: ['Height', 0.6], speed: ['Speed', 0.45], side: ['From the sides too', 0.3] },
    hint: 'The machine hall lets off steam: on the kick it bursts out and rises.',
    glsl: FOG + SOFT + `vec3 effect(vec2 uv){ vec2 s=size/unit,q=uv*s; float n=1.+floor(jets*5.99),D=0.,burst=.35+.65*drive+pulse*.25;
  for(int i=0;i<7;i++){ if(float(i)>=n) break; float fromSide=step(1.-side*.8,rnd(ivec3(i,851,0))),sx=(float(i)+.5+(rnd(ivec3(i,852,0))-.5)*.6)/n*s.x; vec2 o=mix(vec2(sx,-.03),vec2(rnd(ivec3(i,853,0))<.5?-.03:s.x+.03,(.15+.5*rnd(ivec3(i,854,0)))*s.y),fromSide);
    vec2 dir=mix(vec2((rnd(ivec3(i,855,0))-.5)*.35,1.),vec2(o.x<0.?1.:-1.,.35),fromSide); dir=normalize(dir); vec2 r=q-o; float al=dot(r,dir),ac=r.x*dir.y-r.y*dir.x,reach=(.25+1.1*high)*burst*(.7+.6*rnd(ivec3(i,856,0)));
    float wd=.07+al*(.50+.2*rnd(ivec3(i,857,0))),rise=go*(1.5+.5*float(i%3)),tur=fog(vec2(ac*2.2,al*1.6-rise)+float(i)*9.,858)-.5; ac+=tur*(.06+al*.6); // it rolls as it rises
    float puff=smoothstep(.34,.60,fog(vec2(ac*3.4,al*2.4-rise*1.6)+float(i)*5.,859)+.4*smoothstep(.3,0.,al)); D+=pow(exp(-ac*ac/(wd*wd)),.7)*smoothstep(-.02,.04,al)*smoothstep(reach,reach*.25,al)*puff*1.5; }
  float fine=fog(q*9.+vec2(0.,-go*2.6),861); D=clamp(D*(.7+.45*fine)*amount*1.9,0.,1.); vec3 c=S(uv),lit=blur_(uv,.10); float l=grey(lit);
  vec3 st=vec3(.84,.86,.88)*(.42+.75*l)+lit*.22; return mix(c,st,D*.93)+pulse*amount*.05*D; }` },

  exposures: { kind: 'fx', group: 'Metropolis', name: 'Many exposures', kick: 'bar',
    go: { go: (p) => p.turn * 0.5 }, params: { amount: ['Amount', 0.6], copies: ['Pictures', 0.4], spread: ['Apart', 0.45], turn: ['Turning', 0.2], small: ['Smaller ones', 0.5] },
    hint: 'The same film run through the camera again and again: the picture floats over itself.',
    glsl: `vec3 effect(vec2 uv){ vec2 s=size/unit; float n=2.+floor(copies*5.99),w=0.; vec3 base=S(uv),acc=vec3(1.); float out_=spread*(.22+.12*pulse)+.06*drive*spread;
  for(int i=0;i<8;i++){ if(float(i)>=n) break; float a=6.28318*float(i)/n+go,z=mix(1.,.55+.35*rnd(ivec3(i,871,0)),small),tw=(rnd(ivec3(i,872,0))-.5)*.5*turn+sin(go*.7+float(i))*.08; vec2 o=vec2(cos(a),sin(a))*out_/s*min(s.x,s.y);
    vec2 p=(uv-.5-o)*s; p=mat2(cos(tw),sin(tw),-sin(tw),cos(tw))*p/z; p=p/s+.5; vec2 e=smoothstep(vec2(0.),vec2(.10),p)*smoothstep(vec2(1.),vec2(.90),p); float m=e.x*e.y; // each has soft edges, as a mask in front of the lens gives
    acc*=1.-clamp(S(clamp(p,0.,1.)),0.,1.)*m*(.85-.25*float(i)/n); w+=m; }
  vec3 many=1.-acc*(1.-base*.35); return mix(base,many,amount); }` },
});

/* Looks: [name, filter, effects, colour] */
export const cinemaLooks = [
  ['Los Angeles, November', ['neonnoir', { teal: 0.65, neon: 0.6, smoke: 0.45 }], [['wetglass', { amount: 0.4, mist: 0.45 }], ['neonwash', { amount: 0.4, flick: 0.45 }, 'beat']]],
  ['Tears in rain', ['neonnoir', { teal: 0.8, neon: 0.35, smoke: 0.55, halo: 0.6 }], [['hardrain', { amount: 0.5, mist: 0.5 }], ['beams', { amount: 0.5, count: 0.35, tint: 0.05 }]], { contrast: 0.56, sat: 0.42 }],
  ['The interview', ['neonnoir', { teal: 0.4, neon: 0.3, smoke: 0.6, halo: 0.55 }], [['blinds', { amount: 0.65, smoke: 0.6, tint: 0.8 }]], { temp: 0.6, contrast: 0.55 }],
  ['Off-world', ['amberdust', { dust: 0.65, heat: 0.55, sun: 0.5 }], [['ashfall', { amount: 0.25, haze: 0.3 }]]],
  ['The upper city', ['ufa', { light: 0.5, glow: 0.7, iris: 0.2 }], [['exposures', { amount: 0.35, copies: 0.3, spread: 0.35 }, 'bar']]],
  ['The machine hall', ['ufa', { light: 0.8, glow: 0.35, flicker: 0.4, age: 0.4 }], [['steam', { amount: 0.6, jets: 0.5 }, 'beat'], ['tremor', { amount: 0.3 }, 'hit']]],
  ['The laboratory', ['ufa', { light: 0.7, glow: 0.6, tone: 0.5 }], [['rings', { amount: 0.6, count: 0.45 }, 'beat'], ['arcs', { amount: 0.6, count: 0.4 }, 'hit']]],
  ['Poster 1927', ['poster27', { bold: 0.5, gold: 0.7 }], []]
];
