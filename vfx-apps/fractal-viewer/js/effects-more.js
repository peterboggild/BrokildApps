/* FractalViewer's own filters, FX and looks, beside Syn's. How an entry is written stands in ../syn/js/effects.js.
   Importing this file adds them, and gives Syn's Rhythm effects a clock of one second instead of a song. */
import { EFFECTS, STARTERS, make } from '../syn/js/effects.js';

const TOOLS = `
vec3 hues(float h){ return .5+.5*cos(6.28318*(h+vec3(0.,.33,.67))); }
vec3 turned(vec3 c,float a){ const vec3 k=vec3(.57735); return c*cos(a)+cross(k,c)*sin(a)+k*dot(k,c)*(1.-cos(a)); }
vec3 near5(vec2 p,float r){ vec2 d=r*unit/size; return S(p)*.36+(S(p+vec2(d.x,d.y*.4))+S(p-vec2(d.x,d.y*.4))+S(p+vec2(-d.x*.4,d.y))+S(p-vec2(-d.x*.4,d.y)))*.16; }
float edges(vec2 p,float r){ vec2 d=r*unit/size; float a=grey(S(p+vec2(-d.x,d.y))),b=grey(S(p+vec2(0.,d.y))),c=grey(S(p+d)),e=grey(S(p-vec2(d.x,0.))),f=grey(S(p+vec2(d.x,0.))),g=grey(S(p-d)),h=grey(S(p-vec2(0.,d.y))),i=grey(S(p+vec2(d.x,-d.y))); return length(vec2(c+2.*f+i-a-2.*e-g,a+2.*b+c-g-2.*h-i)); }
// brightness with the picture's own light evened out and its shape brought forward; needs blurred copies (mips)
float form_(vec2 p){ float y=grey(near5(p,.0016)),m=max(grey(textureLod(src,vec2(.5),16.).rgb),.05),l=grey(textureLod(src,p,log2(unit*.05)).rgb),h=grey(textureLod(src,p,log2(unit*.012)).rgb); return clamp((l*.75+(y-h)*1.1+(h-l)*1.5)*clamp(.46/m,.55,2.6)+.10,0.,1.); }
float paper(vec2 q){ return cloud(q*230.,901)*.6+cloud(q*97.,902)*.4-.5; }
`;
/* The middle of the cell a point lies in, and how far it is to the border. */
const CELLS = `
vec4 cell_(vec2 p,int s){ vec2 i=floor(p),f=p-i,best=vec2(0.); float d=9.,e=9.; for(int y=-1;y<=1;y++) for(int x=-1;x<=1;x++){ vec2 g=vec2(x,y),o_=.12+.76*vec2(rnd(ivec3(i+g,s)),rnd(ivec3(i+g,s+1))),r=g+o_-f; float q=dot(r,r); if(q<d){ d=q; best=r; } }
  for(int y=-2;y<=2;y++) for(int x=-2;x<=2;x++){ vec2 g=vec2(x,y),o_=.12+.76*vec2(rnd(ivec3(i+g,s)),rnd(ivec3(i+g,s+1))),r=g+o_-f; if(dot(r-best,r-best)>1e-5) e=min(e,dot(.5*(r+best),normalize(r-best))); } return vec4(p+best,e,sqrt(d)); }
`;
const filter = (group, name, params, glsl, more = {}) => ({ kind: 'filter', group, name, kick: 'off', params, glsl: TOOLS + glsl, ...more });
const fx = (group, name, params, glsl, more = {}) => ({ kind: 'fx', group, name, kick: 'off', params, glsl: TOOLS + glsl, ...more });

Object.assign(EFFECTS, {
  // ---------------------------------------------------------------- filters: drawn and painted
  engraving: filter('Drawn', 'Engraving', { fine: ['Fine lines', 0.45], depth: ['Dark', 0.5], swell: ['Follow the shape', 0.5], ink: ['Ink colour', 0], old: ['Old paper', 0.5] }, `
vec3 effect(vec2 uv){ vec2 q=uv*size/unit; float y=form_(uv),w=clamp(1.-pow(y,mix(.55,1.5,depth))*1.05,0.,1.),n=min(mix(45.,150.,fine),unit*.15),aa=clamp(2.6*n/unit,.04,.6);
  float a=abs(fract((q.y+q.x*.12+(y-.5)*.07*swell+.006*sin(q.x*9.))*n)-.5)*2.,b=abs(fract((q.x*.8-q.y*.7+(y-.5)*.05*swell)*n)-.5)*2.;
  float k=smoothstep(w+aa,w-aa,a+.04); k=max(k,smoothstep(w-.52+aa,w-.52-aa,b*.6)); k=mix(k,w,smoothstep(.45,.6,aa)); vec3 page=mix(vec3(.97),vec3(.93,.87,.74),old)+paper(q)*.07*old,dye=mix(vec3(.06,.06,.08),hues(ink*.95+.55)*.35,smoothstep(0.,.12,ink)); return mix(page,dye,k); }`, { mips: true }),
  comic: filter('Drawn', 'Comic', { dots: ['Dots', 0.5], steps: ['Colour steps', 0.35], ink: ['Ink lines', 0.6], punchy: ['Strong colours', 0.6] }, `
vec3 effect(vec2 uv){ vec2 q=uv*size/unit; vec3 c=near5(uv,.0028); float y=max(grey(c),1e-3),n=floor(3.+steps*6.),t=(floor(y*n)+smoothstep(.42,.58,fract(y*n)))/n; c=c/y*mix(t,y,.15); c=mix(vec3(grey(c)),c,1.+punchy*.9);
  float m=mix(95.,42.,dots); vec2 g=mat2(.866,.5,-.5,.866)*q*m,f=fract(g)-.5; float r=.62*sqrt(clamp(1.-y*1.25,0.,1.)),d=smoothstep(r+.09,r-.09,length(f)); c=mix(c,c*.42,d*smoothstep(0.,.25,dots)); c=mix(c,vec3(1.,.98,.92),smoothstep(.82,.95,y)*.5);
  float e=smoothstep(mix(1.2,.28,ink),mix(1.7,.6,ink),edges(uv,.0030)); return mix(clamp(c,0.,1.),vec3(.04,.03,.06),e*smoothstep(0.,.1,ink)); }`),
  oil: filter('Drawn', 'Oil paint', { brush: ['Brush', 0.45], relief: ['Thick paint', 0.5], rich: ['Rich colours', 0.4], weave: ['Canvas', 0.3] }, `
vec3 side(vec2 p,vec2 d,vec2 a,vec2 b,out float v){ vec3 m=vec3(0.),s=vec3(0.); for(int j=0;j<4;j++) for(int i=0;i<4;i++){ vec3 c=S(p+(a*float(i)+b*float(j))*d/3.); m+=c; s+=c*c; } m/=16.; s=s/16.-m*m; v=s.r+s.g+s.b; return m; }
vec3 paint(vec2 p){ vec2 q=p*size/unit; float a=(cloud(q*5.,911)-.5)*5.; vec2 x=vec2(cos(a),sin(a)),y=vec2(-x.y,x.x),d=mix(.004,.019,brush)*unit/size; vec3 sum=vec3(0.); float w=0.,v; vec3 m;
  m=side(p,d,x,y,v); v=1./(1e-4+v*v*400.+v); sum+=m*v; w+=v; m=side(p,d,-x,y,v); v=1./(1e-4+v*v*400.+v); sum+=m*v; w+=v; m=side(p,d,x,-y,v); v=1./(1e-4+v*v*400.+v); sum+=m*v; w+=v; m=side(p,d,-x,-y,v); v=1./(1e-4+v*v*400.+v); sum+=m*v; w+=v; return sum/w; }
vec3 effect(vec2 uv){ vec2 q=uv*size/unit; vec3 c=paint(uv); float a=(cloud(q*5.,911)-.5)*5.; vec2 al=vec2(cos(a),sin(a)); float s1=cloud(vec2(dot(q,al)*38.,dot(q,vec2(-al.y,al.x))*260.),912)-.5,s2=cloud(vec2(dot(q+.0015,al)*38.,dot(q+.0015,vec2(-al.y,al.x))*260.),912)-.5;
  c=mix(vec3(grey(c)),c,1.+rich*.7); c*=1.+(s1-s2)*1.3*relief+s1*.16*relief; float t=sin(q.x*900.)*sin(q.y*900.); c*=1.+t*.05*weave*smoothstep(500.,1000.,unit)+paper(q)*.10*weave; return clamp(c,0.,1.); }`),
  watercolour: filter('Drawn', 'Watercolour', { wet: ['Wet', 0.5], pale: ['Pale', 0.45], rim: ['Dark rims', 0.5], grainy: ['Paper', 0.5] }, `
vec3 effect(vec2 uv){ vec2 q=uv*size/unit,w=(vec2(cloud(q*7.,921),cloud(q*7.+9.,922))-.5)*.030*wet+(vec2(cloud(q*31.,923),cloud(q*31.+5.,924))-.5)*.010*wet; vec2 p=uv+w*unit/size; float l=log2(max(1.,unit*.0035*(1.+2.*wet))); vec3 c=textureLod(src,p,l).rgb,b=textureLod(src,p,l+2.2).rgb;
  float y=grey(c),n=5.,t=(floor(y*n)+smoothstep(.3,.7,fract(y*n)))/n; c*=mix(1.,t/max(y,.02),.45); float r=clamp((grey(b)-y)*2.6,0.,.6); vec3 ink=clamp(1.-c,0.,1.); ink*=mix(1.05,.52,pale); ink+=r*rim*.7*(ink+.12); ink*=.86+.42*cloud(q*4.,925)*(.4+wet*.6);
  float e=min(min(uv.x,1.-uv.x)*size.x,min(uv.y,1.-uv.y)*size.y)/unit; ink*=smoothstep(.004,.03,e-.03*cloud(q*12.,926)); return clamp(vec3(.985,.97,.94)-ink+paper(q)*.11*grainy,0.,1.); }`, { mips: true }),
  blueprint: filter('Drawn', 'Blueprint', { lines: ['Lines', 0.55], grid: ['Grid', 0.4], tone: ['Shading', 0.35], worn: ['Worn', 0.3] }, `
vec3 effect(vec2 uv){ vec2 q=uv*size/unit; float t=mix(1.2,.18,lines),e=smoothstep(t*.4,t*1.4,edges(uv,.0024)),y=grey(near5(uv,.0014)),px=1.6/unit; vec2 a=abs(fract(q*8.-.5)-.5)/8.,b=abs(fract(q*40.-.5)-.5)/40.;
  float g=smoothstep(px*1.2,0.,min(a.x,a.y))*.55+smoothstep(px,0.,min(b.x,b.y))*.22*smoothstep(300.,700.,unit); float k=max(e,g*grid)+y*tone*.45; vec3 c=mix(vec3(.035,.14,.36),vec3(.90,.95,1.),clamp(k,0.,1.)); return c*(1.+paper(q)*.16*worn)-cloud(q*3.,931)*.10*worn; }`),
  stained: filter('Drawn', 'Stained glass', { pieces: ['Piece size', 0.4], lead: ['Lead', 0.45], shine: ['Light behind', 0.5], uneven: ['Uneven glass', 0.5] }, CELLS + `
vec3 effect(vec2 uv){ vec2 q=uv*size/unit; float n=mix(46.,11.,pieces); vec4 v=cell_(q*n,941); vec2 m=v.xy/n*unit/size; vec3 c=textureLod(src,mir(m),max(0.,log2(unit/n*.35))).rgb; c=mix(c,S(uv),.18); float y=grey(c); c=mix(vec3(y),c,1.6)*(1.1+shine*.9); c+=hues(rnd(ivec3(floor(v.xy*7.),942)))*.05;
  c*=1.+(cloud(q*18.+v.xy,943)-.5)*.55*uneven-(1.-smoothstep(0.,.35,v.z))*.25; float w=.02+.085*lead,k=smoothstep(w+.03,w-.02,v.z); return clamp(mix(c,vec3(.035,.035,.045)+.09*smoothstep(w,0.,v.z),k),0.,1.); }`, { mips: true }),
  // ---------------------------------------------------------------- filters: colour
  duotone: filter('Colour', 'Two tones', { dark: ['Dark colour', 0.38], bright: ['Light colour', 0.92], hard: ['Contrast', 0.45], real: ['Own colours', 0] }, `
vec3 effect(vec2 uv){ vec3 c=S(uv); float y=form_(uv),w=mix(.75,.24,hard); y=smoothstep(.47-w,.47+w,y); vec3 a=hues(dark)*vec3(.34),b=mix(hues(bright),vec3(1.),.25); vec3 m=mix(a,b,y); m+=.35*y*(1.-y)*hues((dark+bright)*.5); return mix(m,c,real); }`, { mips: true }),
  pearl: filter('Colour', 'Mother of pearl', { bands: ['Bands', 0.4], strong: ['Shimmer', 0.6], light_: ['Light', 0.5], flow: ['Flow', 0.3] }, `
vec3 effect(vec2 uv){ vec3 c=near5(uv,.0016); float y=grey(c),r=.004; vec2 d=r*unit/size; vec2 g=vec2(grey(near5(uv+vec2(d.x,0.),r))-grey(near5(uv-vec2(d.x,0.),r)),grey(near5(uv+vec2(0.,d.y),r))-grey(near5(uv-vec2(0.,d.y),r)));
  vec3 n=normalize(vec3(-g*5.,1.)); float h=y*mix(.8,4.5,bands)+n.x*.55+n.y*.35+go*.25; vec3 s=mix(vec3(.93,.90,.94),hues(h),.55*strong+.1); float l=.35+.9*pow(y,.8)*mix(.8,1.35,light_),sp=pow(max(dot(n,normalize(vec3(.4,.6,.8))),0.),24.); return clamp(s*l+sp*.35*(1.-n.z*.6)*2.,0.,1.); }`, { go: { go: (p) => p.flow } }),
  chrome: filter('Colour', 'Liquid metal', { polish: ['Polish', 0.6], warm: ['Silver to gold', 0.15], real: ['Own colours', 0.15], flow: ['Moving light', 0.3] }, `
vec3 effect(vec2 uv){ float l=max(0.,log2(unit*.0085)); vec2 d=.009*unit/size; vec2 g=vec2(grey(textureLod(src,uv+vec2(d.x,0.),l).rgb)-grey(textureLod(src,uv-vec2(d.x,0.),l).rgb),grey(textureLod(src,uv+vec2(0.,d.y),l).rgb)-grey(textureLod(src,uv-vec2(0.,d.y),l).rgb));
  vec3 n=normalize(vec3(-g*mix(3.,8.,polish),1.)),r=reflect(vec3((uv-.5)*.5,-1.),n); vec3 c=S(uv); float y=grey(c),b=r.y*1.5+r.x*.5+y*1.2+sin(go*.8)*.4; float e=.5+.5*sin(b*3.4+cos(b*1.7)*1.2); e=mix(e,smoothstep(.15,.85,e),polish);
  vec3 m=mix(mix(vec3(.05,.06,.09),vec3(.94,.97,1.),e),mix(vec3(.13,.05,.01),vec3(1.,.86,.48),e),warm); m*=.30+1.1*smoothstep(0.,.5,y); m+=pow(e,14.)*.35; return clamp(mix(m,c*(.4+m),real),0.,1.); }`, { mips: true, go: { go: (p) => p.flow } }),
  dream: filter('Colour', 'Pastel dream', { milk: ['Milky', 0.5], pink: ['Pink to mint', 0.35], bloom: ['Soft light', 0.6] }, `
vec3 effect(vec2 uv){ vec3 c=near5(uv,.0012),b=vec3(0.); float l=log2(unit*.02); for(int i=0;i<4;i++) b+=textureLod(src,uv,l+float(i)*1.1).rgb*.25; c=1.-(1.-c)*(1.-b*bloom*.75); float y=grey(c); c=mix(vec3(y),c,.72); vec3 t=mix(vec3(1.06,.90,1.),vec3(.88,1.05,.98),pink); c=c*(1.-.38*milk)+.38*milk*mix(vec3(.80,.72,.92),vec3(1.,.95,.90),y); return clamp(c*t,0.,1.); }`, { mips: true }),

  // ---------------------------------------------------------------- fx: bend
  swirl: fx('Bend', 'Swirl', { twist: ['Twist', 0.62], reach: ['Reach', 0.6], rock: ['Back and forth', 0.4] }, `
vec3 effect(vec2 uv){ vec2 p=(uv-.5)*size/unit; float r=length(p),R=mix(.25,1.1,reach),k=smoothstep(R,0.,r),a=(twist-.5)*14.*(1.-rock*(.5+.5*sin(time*.6)))*k*k; p=mat2(cos(a),sin(a),-sin(a),cos(a))*p; return S(mir(p*unit/size+.5)); }`),
  liquid: fx('Bend', 'Liquid', { amount: ['Amount', 0.45], scale_: ['Large waves', 0.5], flow: ['Flow', 0.4], oily: ['Colour edges', 0.3] }, `
vec2 warp(vec2 q){ float s=mix(7.,2.,scale_); vec2 a=vec2(cloud(q*s+vec2(go*.7,0.),951),cloud(q*s+vec2(3.,go*.6),952))-.5; return vec2(cloud(q*s*.8+a*2.4+go*.3,953),cloud(q*s*.8+a*2.4-go*.25+7.,954))-.5; }
vec3 effect(vec2 uv){ vec2 q=uv*size/unit,w=warp(q)*amount*.42*unit/size; vec3 c; c.r=S(mir(uv+w*(1.+oily*.14))).r; c.g=S(mir(uv+w)).g; c.b=S(mir(uv+w*(1.-oily*.14))).b; return c; }`, { go: { go: (p) => p.flow } }),
  endless: fx('Bend', 'Endless zoom', { speed: ['Speed', 0.35], step_: ['Distance', 0.4], turn: ['Turn', 0.3], rim: ['Soft edge', 0.4] }, `
vec3 effect(vec2 uv){ vec2 p=(uv-.5)*size/unit; float s=mix(2.,5.,step_),t=fract(go*.6),a=(turn-.0)*1.2; vec3 c=vec3(0.); for(int k=3;k>=0;k--){ float e=t+float(k)-2.,z=pow(s,e),b=-a*e; vec2 q=mat2(cos(b),sin(b),-sin(b),cos(b))*p/z; float m=k==3?1.:smoothstep(.5,.5-.02-.28*rim,length(q)); if(k==0) m*=t; if(m>0.) c=mix(c,S(mir(q*unit/size+.5)),m); } return c; }`, { go: { go: (p) => p.speed } }),
  planetoid: fx('Bend', 'Petals', { small: ['Size', 0.45], around: ['How many', 0.7], spin: ['Spin', 0.2], inside: ['Inside out', 0] }, `
vec3 effect(vec2 uv){ vec2 p=(uv-.5)*size/unit; float r=length(p)/mix(1.15,.42,1.-small),a=atan(p.y,p.x)/3.14159+go*.12; float n=floor(1.+around*3.); r=mix(r,max(0.,1.15-r),step(.5,inside)); return S(mir(vec2(a*n,pow(r,.75)))); }`, { go: { go: (p) => p.spin } }),
  honeycomb: fx('Bend', 'Honeycomb', { big: ['Cell size', 0.4], bulge: ['Lens', 0.5], gap: ['Gaps', 0.25] }, `
vec3 effect(vec2 uv){ float n=mix(42.,8.,big); vec2 q=uv*size/unit*n,s=vec2(1.,1.732),a=mod(q,s)-s*.5,b=mod(q-s*.5,s)-s*.5,f=dot(a,a)<dot(b,b)?a:b,m=q-f; vec2 g=abs(f); float e=.5-max(g.x,dot(g,s*.5)); vec2 p=(m+f*mix(1.,-1.1,bulge*smoothstep(.0,.35,e)))/n*unit/size; vec3 c=S(mir(p)); c*=.82+.5*e+.25*bulge*(f.y+f.x*.4); return c*smoothstep(gap*.10,gap*.10+.04,e+.02); }`),
  // ---------------------------------------------------------------- fx: light
  starburst: fx('Light', 'Backlight', { amount: ['Amount', 0.5], long_: ['Length', 0.5], from: ['Only the edge', 0.55], rays: ['Rays', 0.35], rainbow: ['Rainbow', 0.35] }, `
vec3 effect(vec2 uv){ vec3 c=S(uv),b=vec3(0.); int n=2+int(rays*3.99); float L=mix(.06,.40,long_); for(int k=0;k<n;k++){ float a=.42+3.14159*float(k)/float(n); vec2 d=vec2(cos(a),sin(a))*unit/size; for(int i=1;i<=14;i++){ float t=float(i)/14.,w=(1.-t)*(1.-t); for(int s=-1;s<=1;s+=2){ vec3 v=textureLod(src,uv+d*L*t*t*float(s),log2(max(1.,unit*.0035*(1.+3.*t)))).rgb; vec3 r_=textureLod(src,uv+d*L*t*t*float(s),log2(max(1.,unit*.045))).rgb; float m=max(v.r,max(v.g,v.b))-.92*max(r_.r,max(r_.g,r_.b)); b+=mix(v,vec3(1.),.35)*smoothstep(from*.26,from*.26+.16,m)*w*mix(vec3(1.),hues(t*1.1)*1.7,rainbow); } } }
  return 1.-(1.-clamp(c,0.,1.))*(1.-clamp(b*amount*2.6/float(n),0.,1.)); }`, { mips: true }),
  prism: fx('Light', 'Prism', { amount: ['Spread', 0.4], angle_: ['Direction', 0.1], round_: ['From the middle', 0.6], light: ['Light', 0.3] }, `
vec3 effect(vec2 uv){ vec2 p=uv-.5; float a=angle_*6.28318; vec2 d=mix(vec2(cos(a),sin(a))*.5*unit/size,p*length(p*size/unit)*1.8,round_)*amount*.16; vec3 c=vec3(0.),w=vec3(0.); for(int i=0;i<16;i++){ float t=float(i)/15.; vec3 h=clamp(vec3(1.5-abs(4.*t-.6),1.5-abs(4.*t-2.),1.5-abs(4.*t-3.4)),0.,1.); c+=S(mir(uv+d*(t-.5)*2.))*h; w+=h; } c/=w; return mix(c,max(c,S(uv)),light); }`),
  stardust: fx('Light', 'Stardust', { many: ['How many', 0.5], big: ['Size', 0.4], twinkle: ['Twinkle', 0.5], colour: ['Colour', 0.35], bright: ['Where it is bright', 0.4] }, `
vec3 effect(vec2 uv){ vec3 c=S(uv),b=vec3(0.); vec2 q=uv*size/unit; for(int l=0;l<3;l++){ float n=mix(9.,20.,float(l)*.5); vec2 g=q*n+float(l)*17.+vec2(time*.05*float(l+1),time*.08); ivec2 k=ivec2(floor(g)); vec2 f=fract(g); if(rnd(ivec3(k,961+l))>many*.85+.05) continue; vec2 at=.3+.4*vec2(rnd(ivec3(k,964+l)),rnd(ivec3(k,967+l))),d=f-at; float t=.5+.5*sin(time*(1.5+4.*twinkle)*(.5+rnd(ivec3(k,970+l)))+rnd(ivec3(k,973+l))*6.28),r=length(d),z=mix(.018,.055,big);
    float s=z*z/(r*r+z*z*.12)*.35+z*.10/(abs(d.x)+.006)*smoothstep(.28,0.,abs(d.y))*smoothstep(.03,0.,abs(d.x))+z*.10/(abs(d.y)+.006)*smoothstep(.28,0.,abs(d.x))*smoothstep(.03,0.,abs(d.y)); s*=smoothstep(.30,.0,r)*mix(1.,t*t,.35+.65*twinkle); vec3 v=S(uv-d/n*unit/size); s*=mix(1.,smoothstep(.12,.6,max(v.r,max(v.g,v.b))),bright); b+=s*mix(vec3(1.),hues(rnd(ivec3(k,976+l))),colour); } return 1.-(1.-clamp(c,0.,1.))*(1.-clamp(b,0.,1.)); }`),
  hueflow: fx('Light', 'Colour flow', { speed: ['Speed', 0.35], spread: ['Across the picture', 0.3], tone: ['By brightness', 0.4], strong: ['Stronger colours', 0.3] }, `
vec3 effect(vec2 uv){ vec3 c=S(uv); vec2 q=(uv-.5)*size/unit; float y=grey(c); c=turned(c,6.28318*(go*.25+spread*(q.x*.6+q.y*.4)+tone*y*.9)); c=mix(vec3(grey(c)),c,1.+strong*.9); return clamp(c,0.,1.); }`, { go: { go: (p) => p.speed } }),
  // ---------------------------------------------------------------- fx: air and lens
  snow: fx('Air and lens', 'Snow', { many: ['How much', 0.5], wind: ['Wind', 0.35], near_: ['Close flakes', 0.4], cold: ['Cold', 0.3] }, `
vec3 effect(vec2 uv){ vec3 c=S(uv); c=mix(c,vec3(grey(c))*vec3(.86,.96,1.12)+.03,cold*.7); vec2 q=uv*size/unit; float s=0.; for(int l=0;l<6;l++){ float z=1.+float(l)*.9,n=26./z*1.2; vec2 g=q*n+vec2(-time*(wind*2.-.3)*1.6+sin(time*.5+q.y*2.+float(l))*.25,time*(1.5+.35*float(l)))+float(l)*31.; ivec2 k=ivec2(floor(g)); vec2 f=fract(g); if(rnd(ivec3(k,981+l))>many*.55) continue; vec2 at=.28+.44*vec2(rnd(ivec3(k,987+l)),rnd(ivec3(k,993+l))); float r=mix(.07,.22,rnd(ivec3(k,999+l))),b=l>3?.5:.75; float a=smoothstep(r,r*(1.-b),length(f-at))*(l>3?near_*.7:.85-.08*float(l)); s=max(s,a); } return mix(c,vec3(.95,.97,1.),s); }`),
  fireflies: fx('Air and lens', 'Fireflies', { many: ['How many', 0.45], big: ['Size', 0.4], colour: ['Colour', 0.84], wander: ['Wander', 0.5] }, `
vec3 effect(vec2 uv){ vec3 c=S(uv),b=vec3(0.); vec2 s=size/unit,q=uv*s; vec3 h=mix(hues(colour),vec3(1.,.95,.8),.25); int n=int(8.+many*38.); for(int i=0;i<n;i++){ float r1=rnd(ivec3(i,1011,0)),r2=rnd(ivec3(i,1012,0)),t=time*(.10+.25*wander); vec2 p=vec2(r1+.16*wave(t+r2*50.,i,1013)+.05*wave(t*3.+r1*20.,i,1014),r2+.16*wave(t+r1*40.,i,1015)+.05*wave(t*2.7,i,1016)); p=mod(p,1.)*s; float d=length(q-p),z=mix(.005,.016,big)*(.5+r1),l=smoothstep(.15,.9,.5+.5*sin(time*(.8+r2*1.6)+r1*6.28)); b+=h*l*(z*z*1.3/(d*d+z*z*.4)+.10*exp(-d*d/(z*z*90.))); } return 1.-(1.-clamp(c,0.,1.))*(1.-clamp(b,0.,1.)); }`),
  miniature: fx('Air and lens', 'Miniature', { blur: ['Blur', 0.6], band: ['Sharp band', 0.35], place_: ['Where', 0.5], tilt_: ['Tilt', 0.5], toy: ['Toy colours', 0.4] }, `
vec3 effect(vec2 uv){ vec2 q=(uv-.5)*size/unit; float a=(tilt_-.5)*2.4,d=abs(q.y*cos(a)-q.x*sin(a)-(place_-.5)*size.y/unit),k=smoothstep(band*.35,band*.35+.42,d)*blur,r=k*.030; vec3 c=vec3(0.); float w=0.; for(int i=0;i<24;i++){ float f=float(i)+.5,t=f*2.39996,s=sqrt(f/24.); vec3 v=textureLod(src,uv+vec2(cos(t),sin(t))*s*r*unit/size,log2(max(1.,r*unit*.32))).rgb; float g=1.+2.*smoothstep(.6,1.,grey(v))*k; c+=v*g; w+=g; } c/=w; c=mix(vec3(grey(c)),c,1.+toy*.7); c=mix(c,c*c*(3.-2.*c),toy*.6); return clamp(c,0.,1.); }`, { mips: true }),
  mist: fx('Air and lens', 'Drifting mist', { thick: ['Thick', 0.45], low: ['Lies low', 0.4], drift: ['Drift', 0.35], colour: ['Takes the colours', 0.6] }, `
vec3 effect(vec2 uv){ vec3 c=S(uv); vec2 q=uv*size/unit*2.2; float v=0.,a=.5; vec2 p=q+vec2(go*.5,0.); for(int i=0;i<5;i++){ v+=a*cloud(p+vec2(0.,go*.08*float(i)),1021+i); p=mat2(.8,.6,-.6,.8)*p*2.03+11.; a*=.5; } float m=smoothstep(.30,.80,v+.18)*mix(1.,smoothstep(1.05,.05,uv.y),low); vec3 air=mix(vec3(.80,.84,.90),textureLod(src,vec2(.5),log2(unit)-2.).rgb*1.3+.22,colour); return mix(c,air,clamp(m*thick*1.35,0.,.94)); }`, { mips: true, go: { go: (p) => p.drift } })
});

/* Syn's Rhythm effects without music: they go by the second. */
export const CLOCK = { bpm: 60, offset: 0, start: 0, barShift: 0, meters: [{ bar: 0, num: 4, den: 4 }], hits: [] };
for (const e of Object.values(EFFECTS)) if (e.group === 'Rhythm') {
  e.group = 'Echoes'; e.kick = 'off'; e.hint = e.hint.replace(/beat, bar or hit/g, 'second').replace(' Press play to see it.', ' It needs movement: it does not show in a single picture.');
  for (const p of Object.values(e.params)) if (p[2]) { const f = p[2]; p[2] = (v) => String(f(v)).replace(/ beats?$/, ' s'); }
}

const look = (filter_, effects = [], colour) => { const mk = ([id, p]) => { const e = make(id); Object.assign(e.p, p); e.kick = 'off'; return e; }; return { colour: colour ? mk(['colour', colour]) : null, filter: filter_ ? mk(filter_) : null, fx: effects.map(mk), amount: 1 }; };
STARTERS.push(
  ['Old banknote', look(['engraving', { fine: 0.55, ink: 0.42, old: 0.7 }])],
  ['Pop art', look(['comic', { dots: 0.7, punchy: 0.9 }], [['hueflow', { speed: 0.05, spread: 0.55, tone: 0 }]])],
  ['Old master', look(['oil', { brush: 0.55, rich: 0.35, relief: 0.6 }], [['glow', { amount: 0.12, tint: 0.8 }]], { contrast: 0.58, temp: 0.6 })],
  ['Rainy window', look(['watercolour', { wet: 0.8, pale: 0.35 }], [['liquid', { amount: 0.12, scale_: 0.3, flow: 0.25 }]])],
  ['Cathedral', look(['stained', { pieces: 0.35, shine: 0.25 }], [['kaleido', { segments: 0.55, spin: 0.12, drift: 0.2 }], ['glow', { amount: 0.18 }]])],
  ['Mercury', look(['chrome', { polish: 0.8 }], [['liquid', { amount: 0.18 }], ['starburst', { amount: 0.35, rainbow: 0 }]])],
  ['Gold leaf', look(['chrome', { polish: 0.45, warm: 1 }], [['stardust', { many: 0.4, colour: 0, bright: 0.8 }]])],
  ['Shell', look(['pearl', {}], [['glow', { amount: 0.12 }], ['prism', { amount: 0.2 }]])],
  ['Fairy forest', look(null, [['mist', { thick: 0.35 }], ['fireflies', { many: 0.7, big: 0.6 }], ['glow', { amount: 0.18 }]], { temp: 0.45, sat: 0.55 })],
  ['First snow', look(['dream', { milk: 0.35, pink: 0.7, bloom: 0.5 }], [['snow', { many: 0.6 }]])],
  ['Toy world', look(null, [['miniature', { blur: 0.75, toy: 0.7 }]])],
  ['Rabbit hole', look(null, [['endless', { speed: 0.4, turn: 0.5 }], ['prism', { amount: 0.3 }]])],
  ['Acid', look(null, [['liquid', { amount: 0.5, oily: 0.7 }], ['hueflow', { speed: 0.6, tone: 0.8, strong: 0.6 }], ['trails', { keepOn: 0.5 }]])],
  ['Memory', look(['dream', { milk: 0.6 }], [['echo', { gap: 0.25, count: 0.67, fade: 0.6, soft: 0.5 }]])]
);
