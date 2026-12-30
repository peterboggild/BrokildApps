/* Bandphoto's own filters and FX, beside those it takes from Syn; which of Syn's it offers; and the ready-made looks.
   How an entry is written stands in ../syn/js/effects.js. Importing this file adds them to Syn's table.
   Nothing here moves: where Syn's effects ask for the time, Bandphoto gives a fixed moment ("Another pattern"). */
import { EFFECTS } from '../syn/js/effects.js';

const DH = `
float lm(vec3 c){ return dot(c,vec3(.2126,.7152,.0722)); }
vec3 bl_(vec2 p,float r){ float lod=max(0.,log2(max(r*unit*.5,1.))); vec2 d=r*unit/size; vec3 s=textureLod(src,p,lod).rgb*.16;
  for(int i=0;i<12;i++){ float a=float(i)*2.39996,q=sqrt((float(i)+.5)/12.); s+=textureLod(src,p+vec2(cos(a),sin(a))*q*d,lod).rgb*.07; } return s; }
float gr1(vec2 uv,float G,int sd){ vec2 q=uv*size/unit; float cell=unit/G; if(cell<1.3) return (rnd(ivec3(ivec2(q*unit),sd))-.5)*1.5*min(1.,cell*1.1); return ((cloud(q*G,sd)-.5)*1.7+(cloud(q*G*2.3+3.1,sd+1)-.5)*.8)*.8; }
float hue1(vec3 c){ float mx=max(c.r,max(c.g,c.b)),mn=min(c.r,min(c.g,c.b)),d=mx-mn; if(d<1e-5) return 0.; float h=mx==c.r?(c.g-c.b)/d:mx==c.g?2.+(c.b-c.r)/d:4.+(c.r-c.g)/d; return fract(h/6.); }
float sat1(vec3 c){ float mx=max(c.r,max(c.g,c.b)),mn=min(c.r,min(c.g,c.b)); return mx<1e-5?0.:(mx-mn)/mx; }
vec3 sc(vec3 c,float k){ c=clamp(c,0.,1.); return mix(c,c*c*(3.-2.*c),k); }
float fbm1(vec2 p,int s){ float v=0.,a=.5; for(int i=0;i<5;i++){ v+=a*cloud(p,s+i); p=mat2(.8,.6,-.6,.8)*p*2.03+17.3; a*=.5; } return v/.97; }
`;
const filter = (group, name, hint, params, glsl, more = {}) => ({ kind: 'filter', group, name, hint, kick: 'off', params, glsl: DH + glsl, ...more });
const fx = (group, name, hint, params, glsl, more = {}) => ({ kind: 'fx', group, name, hint, kick: 'off', params, glsl: DH + glsl, ...more });

Object.assign(EFFECTS, {
  // ---------------------------------------------------------------- Doom
  funeral: filter('Doom', 'Funeral', 'Cold and low: blue-black shadows, pale skin, hardly any colour left.',
    { cold: ['Cold', 0.6], deep: ['Deep black', 0.55], drain: ['Drained', 0.6], pale: ['Pale skin', 0.4] }, `
vec3 effect(vec2 uv){ vec3 s0=S(uv),c=s0; float y=lm(c); c=mix(c,vec3(y),drain*.78); float sk=smoothstep(.09,0.,abs(hue1(s0)-.06))*smoothstep(.1,.35,sat1(s0)); c=mix(c,vec3(lm(c))*vec3(1.03,1.,.97)*1.07,sk*pale*.6);
  c=pow(clamp(c,0.,1.),vec3(1.+deep*.75)); c=sc(c,.35+.3*deep); float z=lm(c); c*=mix(vec3(1.),mix(vec3(.7,.96,1.3),vec3(.94,1.,1.05),smoothstep(0.,.7,z)),cold); return c; }`),
  grit: filter('Doom', 'Hard portrait', 'Every pore and crease brought out, the colour drained, the light made heavy.',
    { rough: ['Grit', 0.6], drain: ['Drained', 0.5], heavy: ['Dark', 0.4], warm: ['Warm', 0.3] }, `
vec3 effect(vec2 uv){ vec3 c=S(uv); float y=lm(c),a=lm(bl_(uv,.004)),b=lm(bl_(uv,.016)),d=lm(bl_(uv,.06)); float y2=clamp(y+((y-a)*1.8+(a-b)*1.6+(b-d)*.9)*rough*1.5,0.,1.);
  y2=mix(y2,y2*y2*(3.-2.*y2),.4+.3*heavy)*(1.-.2*heavy); c=mix(c+(y2-y),c*(y2/max(y,1e-3)),smoothstep(0.,.1,y)); c=mix(c,vec3(y2),drain*.72); return c*mix(vec3(1.),vec3(1.07,1.,.9),warm*.6); }`, { mips: true }),
  bleach: filter('Doom', 'Bleach bypass', 'Film that kept its silver: hard, pale, metallic.',
    { silver: ['Silver left in', 0.7], hard: ['Hard', 0.5], cold: ['Cold', 0.3], grainy: ['Grain', 0.3] }, `
vec3 effect(vec2 uv){ vec3 c=clamp(S(uv),0.,1.); float y=lm(c); vec3 ov=mix(2.*c*y,1.-2.*(1.-c)*(1.-y),step(.5,y)); c=mix(c,ov,silver); c=mix(vec3(lm(c)),c,1.-.55*silver);
  c=(c-.5)*(1.+hard*.5)+.5-.03*hard; c*=mix(vec3(1.),vec3(.94,1.,1.08),cold); return c+gr1(uv,1500.,3)*grainy*.14*(1.-.6*y); }`),
  blood: filter('Doom', 'Blood', 'One colour on black.',
    { deep: ['Deep black', 0.5], rust: ['Blood to rust', 0.15], pale: ['Pale highlights', 0.35], grainy: ['Grain', 0.25] }, `
vec3 effect(vec2 uv){ float y=lm(S(uv)); y=clamp((y-.08*deep)/(1.-.08*deep),0.,1.); y=pow(y,1.+deep*.8)+gr1(uv,1300.,5)*grainy*.12; vec3 red=mix(vec3(.78,.03,.04),vec3(.72,.17,.03),rust);
  vec3 c=mix(vec3(.02,0.,0.),red,smoothstep(0.,.6,y)); return mix(c,mix(red,vec3(1.,.9,.82),pale),smoothstep(.55,1.,y)); }`),
  gloom: filter('Doom', 'Overcast', 'A grey day in the north: flat light, moss and wet stone.',
    { flat_: ['Flat light', 0.5], moss: ['Moss', 0.4], drain: ['Drained', 0.5], haze: ['Haze far off', 0.3] }, `
vec3 effect(vec2 uv){ vec3 c=S(uv); float y=lm(c); c=mix(c,vec3(y),drain*.62); c=mix(c,c*.78+.07,flat_); c*=mix(vec3(1.),vec3(.9,1.03,.93),moss); return mix(c,vec3(.56,.61,.61),haze*.3*smoothstep(.25,.95,uv.y)*smoothstep(.15,.6,y)); }`),
  crossproc: filter('Doom', 'Wrong chemicals', 'Slide film developed as negative film: sour yellow lights, blue-black shadows.',
    { amount: ['How much', 0.7], yellow: ['Sour', 0.5], rich: ['Rich', 0.4] }, `
vec3 effect(vec2 uv){ vec3 c=clamp(S(uv),0.,1.); vec3 x=vec3(c.r*c.r*(3.-2.*c.r),mix(c.g,c.g*c.g*(3.-2.*c.g),.6)*1.04+.02,mix(c.b,.25+c.b*.55,.8)); x*=mix(vec3(1.),vec3(1.05,1.06,.8),yellow); c=mix(c,x,amount); return mix(vec3(lm(c)),c,1.+.3*rich); }`),

  // ---------------------------------------------------------------- Darkroom
  infrared: filter('Darkroom', 'Infrared', 'Infrared film: leaves and grass turn white, the sky turns black, bright things glow.',
    { foliage: ['White leaves', 0.7], sky: ['Black sky', 0.7], halo: ['Halo', 0.5], grainy: ['Grain', 0.4] }, `
float ir_(vec3 c){ float h=hue1(c),s=sat1(c),leaf=smoothstep(.11,.2,h)*smoothstep(.47,.36,h)*smoothstep(.08,.3,s),sk=smoothstep(.5,.56,h)*smoothstep(.76,.68,h)*smoothstep(.22,.5,s); return lm(c)*exp2(leaf*foliage*2.2-sk*sky*2.6); }
vec3 effect(vec2 uv){ float y=clamp(ir_(S(uv)),0.,1.),hl=smoothstep(.6,1.,ir_(bl_(uv,.012)))*.6+smoothstep(.55,1.,ir_(bl_(uv,.045)))*.4; y=1.-(1.-y)*(1.-hl*halo*.6); y=mix(y,y*y*(3.-2.*y),.5); return vec3(y+gr1(uv,1100.,5)*grainy*.2); }`, { mips: true }),
  lith: filter('Darkroom', 'Lith print', 'Blacks that spread like ink, gritty middle tones and soft peach highlights.',
    { hard: ['Hard blacks', 0.5], rough: ['Grit', 0.5], warm: ['Peach to pink', 0.3], tone: ['Colour', 0.8] }, `
vec3 effect(vec2 uv){ float y=clamp(lm(S(uv)),0.,1.),g=gr1(uv,900.,9)+gr1(uv*1.9+.3,900.,12)*.6; float d=smoothstep(.1+.1*hard,.44-.1*hard,y+g*rough*.14),v=clamp(mix(d*.5,pow(y,.8),smoothstep(.25,.7,y))+g*rough*.06*(1.-y),0.,1.);
  vec3 col=mix(vec3(.04,.03,.03),vec3(.6,.4,.29),smoothstep(0.,.55,v)); col=mix(col,mix(vec3(.98,.9,.78),vec3(.98,.84,.83),warm),smoothstep(.4,1.,v)); return mix(vec3(v),col,tone); }`),
  solar: filter('Darkroom', 'Solarised', 'A print flashed with light halfway through: the bright parts turn dark, with a line of light where they meet.',
    { turned: ['Turned', 0.6], edge: ['Line of light', 0.5], mono: ['Black and white', 1] }, `
vec3 effect(vec2 uv){ vec3 c=clamp(S(uv),0.,1.); float y=lm(c),t=mix(.88,.4,turned),v=y<t?y/t:(1.-y)/(1.-t); v=pow(clamp(v,0.,1.),.9); v=mix(v,1.,(1.-smoothstep(0.,.06,abs(y-t)))*edge*.7); return mix(c*(v/max(y,1e-3)),vec3(v),mono); }`),
  stencil: filter('Darkroom', 'Stencil', 'Two tones only, as cut for a screen print or a patch.',
    { level: ['Where it turns', 0.45], smooth_: ['Soft edge', 0.15], fine: ['Fine detail', 0.5], red: ['Black, or blood', 0] }, `
vec3 effect(vec2 uv){ float y=lm(bl_(uv,.0015)),m=lm(bl_(uv,.05)),v=y-(m-.5)*fine*.8,w=mix(.004,.12,smooth_),k=smoothstep(level-w,level+w,v); return mix(mix(vec3(.03),vec3(.5,.02,.03),red),vec3(.95,.94,.92),k); }`, { mips: true }),
  xerox: filter('Darkroom', 'Photocopy', 'Copied on the machine at the library, and then the copy copied: for a demo tape or a flyer.',
    { toner: ['Toner', 0.5], hard: ['Hard', 0.6], dirt: ['Dirt', 0.4], worn: ['Copies of copies', 0.3] }, `
vec3 effect(vec2 uv){ vec2 q=uv*size/unit; float y=lm(S(uv)),m=lm(bl_(uv,.03)),t=mix(y,y-m+.5,.35*worn+.15),n=fbm1(q*vec2(3.,90.),31)*.5+gr1(uv,700.,33)*.9,th=mix(.62,.3,toner)+(n-.25)*.22*dirt,w=mix(.2,.015,hard);
  float k=smoothstep(th-w,th+w,t); k=min(k,1.-smoothstep(.985,1.,cloud(vec2(q.x*40.,1.),35))*dirt*.8); if(rnd(ivec3(ivec2(q*260.),37))>.9985-.004*dirt) k=0.; return mix(vec3(.07,.07,.08),vec3(.95,.94,.9),k); }`, { mips: true }),
  halftone: filter('Darkroom', 'Newsprint', 'Printed in dots, as in a paper or a fanzine.',
    { dots: ['Dot size', 0.4], angle: ['Angle', 0.125], ink: ['Ink', 0.5], paper_: ['Old paper', 0.3] }, `
vec3 effect(vec2 uv){ vec2 q=uv*size/unit; float n=mix(170.,45.,dots),a=angle*3.14159; mat2 m=mat2(cos(a),-sin(a),sin(a),cos(a)); vec2 g=m*q*n,cell=floor(g)+.5,f=g-cell,cuv=(transpose(m)*cell/n)*unit/size;
  float y=lm(textureLod(src,clamp(cuv,0.,1.),max(0.,log2(unit/n*.7))).rgb); y=clamp((y-.5)*(1.+ink*.8)+.5,0.,1.); float r=sqrt(1.-y)*.72,aa=n/unit*1.2,k=smoothstep(r+aa,r-aa,length(f)); k=mix(k,1.-y,smoothstep(.35,.6,aa));
  vec3 pap=mix(vec3(.96),vec3(.9,.86,.76),paper_)+(cloud(q*240.,41)-.5)*.06*paper_; return mix(pap,vec3(.06,.055,.06),k); }`, { mips: true }),

  // ---------------------------------------------------------------- FX: air and lens
  mist: fx('Air', 'Mist', 'Fog lying in the picture. It cannot know what is near and what is far, so it can be told to leave the bright things alone.',
    { amount: ['How much', 0.5], height: ['How high', 0.5], patchy: ['Patchy', 0.6], fine: ['Fine or wide', 0.4], tint: ['Cold to warm', 0.35], hide: ['Leave the bright alone', 0.4], vary: ['Another pattern', 0] }, `
vec3 effect(vec2 uv){ vec3 c=S(uv); vec2 q=uv*size/unit; int sd=int(vary*50.)*7+3; float n=fbm1(q*vec2(.45,1.)*mix(1.4,5.,fine)+vec2(0.,fbm1(q*vec2(.8,2.),sd+9)*.7),sd);
  float lay=1.-smoothstep(height*.9-.25,height*1.35+.05,uv.y),dens=amount*1.15*lay*mix(1.,smoothstep(.3,.72,n)*1.7,patchy); dens*=1.-hide*smoothstep(.45,.85,grey(c));
  float avg=grey(textureLod(src,vec2(.5),16.).rgb); vec3 fog=mix(vec3(.62,.68,.74),vec3(.75,.7,.62),tint)*(.6+.4*n)*(.38+1.15*avg); return mix(c,fog,clamp(dens,0.,.96)); }`, { mips: true }),
  halation: fx('Air', 'Halation', 'The red glow film gives round the brightest things, from light bouncing back through it.',
    { amount: ['How much', 0.5], from: ['Only the bright', 0.6], spread: ['Spread', 0.5], hue: ['Red to orange', 0.3] }, `
vec3 hl_(vec2 p,float r){ vec3 v=bl_(p,r); return v*smoothstep(from*.8,from*.8+.25,max(v.r,max(v.g,v.b))); }
vec3 effect(vec2 uv){ vec3 c=clamp(S(uv),0.,1.); float r=mix(.004,.02,spread); vec3 b=hl_(uv,r)*.5+hl_(uv,r*2.6)*.33+hl_(uv,r*6.)*.17; vec3 t=mix(vec3(1.,.16,.07),vec3(1.,.42,.1),hue); float own=smoothstep(from*.8,from*.8+.25,max(c.r,max(c.g,c.b))); return 1.-(1.-c)*(1.-clamp(lm(b)*t*amount*2.2*(1.-.9*own),0.,1.)); }`, { mips: true }),
  dust: fx('Air', 'Dust and scratches', 'What settles on a negative: specks, hairs and scratches. They stand still.',
    { amount: ['Specks', 0.4], hairs: ['Hairs', 0.3], scratch: ['Scratches', 0.3], tone: ['Dark or bright', 1], vary: ['Another pattern', 0] }, `
float sp_(vec2 q,float cells,int sd,float amt){ vec2 p=q*cells; ivec2 c=ivec2(floor(p)); vec2 f=fract(p); if(rnd(ivec3(c,sd))>amt) return 0.; vec2 at=.2+.6*vec2(rnd(ivec3(c,sd+1)),rnd(ivec3(c,sd+2))); float r=.04+.2*pow(rnd(ivec3(c,sd+3)),4.); vec2 d=f-at; d.x*=1.+rnd(ivec3(c,sd+4)); return smoothstep(r,r*.5,length(d)); }
float hair_(vec2 q,int k,int sd){ vec2 c=vec2(rnd(ivec3(k,sd,1)),rnd(ivec3(k,sd,2)))*size/unit; float r=.04+.1*rnd(ivec3(k,sd,3)); vec2 d=q-c; float a=atan(d.y,d.x),a0=rnd(ivec3(k,sd,4))*6.28-3.14,span=.5+.9*rnd(ivec3(k,sd,5)),da=abs(mod(a-a0+3.14159,6.28318)-3.14159);
  return smoothstep(.0016,.0005,abs(length(d)-r-.01*sin(a*3.+float(k))))*step(da,span); }
float scr_(vec2 uv,int i,int sd){ float x=rnd(ivec3(i,sd,6)),wob=(cloud(vec2(uv.y*3.,float(i)),sd+7)-.5)*.004,len=smoothstep(0.,.1,cloud(vec2(uv.y*5.,float(i)+9.),sd+8)-.35); return smoothstep(.0011,.0003,abs(uv.x-x-wob)*size.x/unit)*len; }
vec3 effect(vec2 uv){ vec3 c=S(uv); vec2 q=uv*size/unit; int sd=int(vary*60.)*13+3; float m=sp_(q,26.,sd,amount*.3)+sp_(q+3.7,70.,sd+20,amount*.35);
  for(int k=0;k<6;k++){ if(float(k)>=hairs*6.) break; m+=hair_(q,k,sd+40); } for(int i=0;i<5;i++){ if(float(i)>=scratch*5.) break; m+=scr_(uv,i,sd+60); }
  return mix(c,mix(vec3(.02),vec3(.95),tone),clamp(m,0.,1.)*.85); }`)
});

/* Which filters and FX are offered, and in what order the groups come. Anything Syn no longer has is left out. */
const GROUPS = ['Doom', 'Dark', 'Cinema', 'Film stock', 'Darkroom', 'Film', 'Neon noir', 'Metropolis', 'Drawn', 'Strange', 'Tape and TV', 'Digital', 'Air', 'Light', 'Broken', 'Bend'];
const FILTERS = ['funeral', 'grit', 'bleach', 'blood', 'gloom', 'crossproc', 'iron', 'blackmetal', 'tintype', 'furnace', 'wasteland', 'fallout', 'corroded', 'coldworld',
  'blockbuster', 'action', 'simulation', 'deepspace', 'contact', 'technicolor', 'seventies', 'western', 'thriller', 'noir', 'pastel', 'hongkong', 'dayfornight', 'slide', 'portrait', 'tungsten',
  'infrared', 'lith', 'solar', 'stencil', 'xerox', 'halftone', 'silent', 'print70', 'film16', 'super8', 'burnt', 'neonnoir', 'amberdust', 'ufa', 'poster27', 'novel', 'comic', 'engraving', 'oil', 'riso', 'vhs', 'cctv'];
const FXS = ['mist', 'halation', 'dust', 'ashfall', 'embers', 'hardrain', 'anamorphic', 'dread', 'glow', 'rays', 'negative', 'rgb', 'mirror'];
const usable = (id, kind) => { const d = EFFECTS[id]; return !!d && d.kind === kind && !d.history && !d.echo && !d.area; };
const sorted = (ids, kind) => ids.filter((id) => usable(id, kind)).sort((a, b) => GROUPS.indexOf(EFFECTS[a].group) - GROUPS.indexOf(EFFECTS[b].group));
export const filterIds = () => sorted(FILTERS, 'filter');
export const fxIds = () => sorted(FXS, 'fx');

/* Ready-made looks. t: tools and their sliders (only what differs from doing nothing); filters and fx: [id, sliders, strength]. */
export const LOOKS = [
  ['Monolith', { t: { bw: { on: true, p: { red: 0.4, blue: 0.3 } }, light: { contrast: 0.66, blacks: 0.4, shadows: 0.44 }, detail: { clarity: 0.66, structure: 0.62 }, lens: { vig: 0.72 }, grain: { amount: 0.3 } } }],
  ['Funeral', { t: { light: { contrast: 0.57 }, lens: { vig: 0.68 }, grain: { amount: 0.18 } }, filters: [['funeral']] }],
  ['Ash and iron', { t: { detail: { structure: 0.6 }, lens: { vig: 0.66 } }, filters: [['iron']] }],
  ['Hard portrait', { t: { lens: { vig: 0.64 }, sharpen: { amount: 0.3 } }, filters: [['grit']] }],
  ['Cold grave', { t: { bw: { on: true, p: { red: 0.45 } }, grade: { shue: 0.6, samt: 0.55, hhue: 0.55, hamt: 0.15 }, light: { blacks: 0.42, contrast: 0.6 }, lens: { vig: 0.68 }, grain: { amount: 0.25 } } }],
  ['Blood moon', { t: { lens: { vig: 0.7 } }, filters: [['blood']] }],
  ['Bleach', { t: { detail: { clarity: 0.62 }, lens: { vig: 0.62 } }, filters: [['bleach']] }],
  ['Sabbath 1970', { t: { curve: { fade: 0.3 }, grain: { amount: 0.22, gsize: 0.5 }, lens: { vig: 0.62 } }, filters: [['seventies']], fx: [['halation', { amount: 0.4 }]] }],
  ['Last light', { t: { light: { exposure: 0.46, contrast: 0.6 }, colour: { temp: 0.58, sat: 0.42 }, grade: { shue: 0.52, samt: 0.5, hhue: 0.08, hamt: 0.4 }, lens: { vig: 0.7 } }, fx: [['halation', { amount: 0.35 }]] }],
  ['Fog', { t: { colour: { sat: 0.4 }, lens: { vig: 0.6 } }, filters: [['gloom']], fx: [['mist', { amount: 0.55, height: 0.6 }]] }],
  ['Thriller', { t: { lens: { vig: 0.66 } }, filters: [['thriller']] }],
  ['Noir', { t: { lens: { vig: 0.62 } }, filters: [['noir']] }],
  ['Black metal', { t: { grain: { amount: 0.3 } }, filters: [['blackmetal']] }],
  ['Infrared', { t: { lens: { vig: 0.62 } }, filters: [['infrared']] }],
  ['Selenium', { t: { bw: { on: true }, grade: { shue: 0.8, samt: 0.3, hhue: 0.1, hamt: 0.14 }, light: { contrast: 0.58 }, grain: { amount: 0.2 } } }],
  ['Lith', { t: { edges: { burn: 0.66 } }, filters: [['lith']] }],
  ['Tintype', { filters: [['tintype']] }],
  ['Wasteland', { t: { lens: { vig: 0.62 } }, filters: [['wasteland']], fx: [['dust', { amount: 0.25, scratch: 0.15, hairs: 0.2 }]] }],
  ['Photocopy', { filters: [['xerox']] }],
  ['Stencil', { filters: [['stencil']] }]
];
