/* The dark ones: dystopia, science fiction, the end of the world. Made for doom and metal, and meant to be believed: they are built on
   what film, lenses, weather and broken machines do, and start out restrained. How an entry is written stands in effects.js.
   film = the functions for dust, grain and scratches shared with the film filters */
const FOG = `
float fog(vec2 p,int s){ float v=0.,a=.5; for(int i=0;i<5;i++){ v+=a*cloud(p,s+i); p=mat2(.8,.6,-.6,.8)*p*2.03+17.3; a*=.5; } return v/.97; }
vec3 curve(vec3 c,float k){ c=clamp(c,0.,1.); return mix(c,c*c*(3.-2.*c),k); }
`;
// for those that ask for blurred copies (mips): the light in the whole picture, and a soft copy of it, r in parts of the short side
const SOFT = `
float mean_(){ return grey(textureLod(src,vec2(.5),16.).rgb)*.5+.125*(grey(textureLod(src,vec2(.25),2.+log2(unit)-3.).rgb)+grey(textureLod(src,vec2(.75),2.+log2(unit)-3.).rgb)+grey(textureLod(src,vec2(.25,.75),2.+log2(unit)-3.).rgb)+grey(textureLod(src,vec2(.75,.25),2.+log2(unit)-3.).rgb)); }
vec3 blur_(vec2 p,float r){ float l=max(0.,log2(r*unit)); vec2 d=r*.6*unit/size; return (textureLod(src,p,l).rgb*2.+textureLod(src,p+d,l).rgb+textureLod(src,p-d,l).rgb+textureLod(src,p+vec2(d.x,-d.y),l).rgb+textureLod(src,p+vec2(-d.x,d.y),l).rgb)/6.; }
vec3 lit_(vec2 p,float from){ vec3 b=vec3(0.); for(int i=0;i<4;i++){ vec3 v=blur_(p,.006*pow(2.6,float(i))); float m=max(v.r,max(v.g,v.b)); b+=v*smoothstep(from,from+.35,m); } return b*.25; }
`;
/* Glass that was hit at a point: long cracks outwards, each wedge broken straight across where it happened to break.
   Gives how far it is to the nearest crack and to the blow, which piece this is and where its middle lies. */
const SHARDS = `
float ray_(int k,int m,float r){ int w=int(mod(float(k)+float(m)*4.,float(m))); return float(k)+.85*(rnd(ivec3(w,301,m))-.5)+.13*(cloud(vec2(r*4.5+float(w)*7.,3.),302)-.5)*min(r*6.,1.); }
vec2 split_(vec2 p,vec2 at,float n,out ivec2 id,out vec2 mid){ vec2 d=p-at; float r=length(d); int m=int(n); float q=(r>1e-5?atan(d.y,d.x)/6.28318+.5:.5)*float(m); int k=int(floor(q)); if(q<ray_(k,m,r)) k--; else if(q>=ray_(k+1,m,r)) k++;
  float a0=ray_(k,m,r),a1=ray_(k+1,m,r),u=6.28318/float(m),e=min(sin(min((q-a0)*u,1.5)),sin(min((a1-q)*u,1.5)))*r; int w=int(mod(float(k)+float(m)*4.,float(m)));
  float c=((ray_(k,m,.3)+ray_(k+1,m,.3))*.5/float(m)-.5)*6.28318,t=c+(rnd(ivec3(w,303,m))-.5)*1.1; float s=max(dot(d,vec2(cos(t),sin(t))),0.),f=1.9,g=log2(s*7.+1.)*f+rnd(ivec3(w,304,m)); int j=int(floor(g)); float b0=float(j)+.6*rnd(ivec3(w,j,305)),b1=float(j+1)+.6*rnd(ivec3(w,j+1,305)); if(g<b0){ j--; b1=b0; b0=float(j)+.6*rnd(ivec3(w,j,305)); }
  float slope=f*7./((s*7.+1.)*.6931); e=min(e,min(j<=0?9.:g-b0,b1-g)/slope); float sm=(exp2(((b0+b1)*.5-rnd(ivec3(w,304,m)))/f)-1.)/7.; id=ivec2(w,j); mid=at+vec2(cos(c),sin(c))*max(sm,0.); return vec2(e,r); }
`;

export const dark = (film) => ({
  // ---------------------------------------------------------------- filters
  iron: { kind: 'filter', group: 'Dark', name: 'Ash and iron', kick: 'off',
    params: { silver: ['Silver', 0.65], crush: ['Black', 0.45], cold: ['Cold', 0.45], grain: ['Grain', 0.4] },
    hint: 'As when the silver is left in the film: hard, drained and heavy.',
    glsl: film + FOG + `vec3 effect(vec2 uv){ int fr=int(floor(time*24.+.001)); vec3 c=soft(uv,.0009); float y=grey(c); c=mix(c,vec3(y),.25+.55*silver);
  vec3 h=mix(2.*c*y,1.-2.*(1.-c)*(1.-y),smoothstep(.35,.65,y)); c=mix(c,h,.35+.55*silver); float b=crush*.11; c=max(c-b,0.)/(1.-b); c=curve(c,crush*.6);
  y=grey(c); c*=mix(vec3(1.),vec3(.90,1.,1.07),cold); c+=vec3(-.004,.006,.020)*cold*(1.-smoothstep(0.,.45,y)); c=min(c,vec3(.94,.95,.94)); c*=1.+pulse*.30;
  c+=grains(uv,fr)*grain*.16*(1.1-y)*smoothstep(-.05,.25,y+.1); return c*(1.-.5*pow(corner(uv),2.2)); }` },

  blackmetal: { kind: 'filter', group: 'Dark', name: 'Black metal', kick: 'off', mips: true,
    params: { harsh: ['Hard', 0.55], mist: ['Mist', 0.45], grain: ['Grain', 0.55], wear: ['Worn copy', 0.35] },
    hint: 'Black and white as a photocopied tape cover. It finds the light by itself.',
    glsl: film + FOG + SOFT + `float tone_(vec3 c){ return dot(c,vec3(.24,.40,.36)); }
vec3 effect(vec2 uv){ int fr=int(floor(time*24.+.001)); float y=tone_(soft(uv,.0014)),m=max(mean_(),.06),l=tone_(blur_(uv,.05)); y+=(y-l)*harsh*.9; float gain=clamp(.40/m,.75,2.2); y*=mix(1.,gain,.75);
  float w=mix(.62,.20,harsh); y=smoothstep(.44-w,.44+w,y); y=mix(y,y*y,.35); float g=tone_(lit_(uv,.35/gain))*gain; y=1.-(1.-y)*(1.-clamp(g*mist*1.1*(1.+pulse),0.,.9));
  float n=fog(uv*size/unit*2.4+vec2(time*.06,0.),311); y=mix(y,.42+.25*n,mist*.22*smoothstep(.75,.0,uv.y)*n*2.); vec2 q=uv*size/unit; float gr=grains(uv*.62,fr)*.7+grains(uv,fr+3)*.4; y+=gr*grain*(.10+.34*y*(1.-y)*2.);
  float copy=fog(q*vec2(3.,2.),316),dirt=max(specks(uv,5,wear*(.5+copy*2.),34.),specks(uv+.37,fr/8,wear*.8,19.)); y=mix(y,y<.35?.62:.04,dirt*.75); y*=1.-wear*.35*smoothstep(.45,.75,copy);
  y*=1.-.75*pow(corner(uv),2.); return vec3(.018,.018,.021)+vec3(.90,.92,.93)*clamp(y,0.,1.); }` },

  tintype: { kind: 'filter', group: 'Dark', name: 'Tintype', kick: 'off', mips: true,
    params: { age: ['Age', 0.45], pour: ['Chemistry', 0.5], lens: ['Soft edges', 0.5], warm: ['Warmth', 0.4] },
    hint: 'A portrait on a metal plate from the 1860s. Red turns dark, eyes turn pale.',
    glsl: film + FOG + SOFT + `vec3 effect(vec2 uv){ vec2 q=uv*size/unit,s=size/unit; float k=corner(uv),away=smoothstep(.25,.95,k)*lens; vec3 v=mix(soft(uv,.0012),blur_(uv,.004+.020*away),clamp(away*1.6,0.,1.)); float y=dot(v,vec3(.10,.42,.48)),m=max(mean_(),.08); y*=clamp(.36/m,.7,1.8); y=smoothstep(-.03,.88,y); y=mix(y,y*y*(3.-2.*y),.55); y=pow(y,1.12);
  float e=min(min(uv.x,1.-uv.x)*s.x,min(uv.y,1.-uv.y)*s.y),n=fog(q*2.6+3.,321),f=fog(vec2(q.x*7.,q.y*1.3),326); float eaten=smoothstep(.10*pour+.02,0.,e-.16*pour*(n-.35)); // the edge the liquid never reached
  float run=smoothstep(.55,.72,f)*smoothstep(.45,0.,e)*pour; y=mix(y,y*.45+.05,run*.8); y=mix(y,.62+.2*n,exp(-pow((e-.16*pour*(n-.35)-.10*pour)*42.,2.))*pour*.42); y=mix(y,.03,eaten);
  float scr=0.; for(int i=0;i<7;i++){ float a=rnd(ivec3(i,331,0))*3.14159; vec2 c=vec2(rnd(ivec3(i,332,0)),rnd(ivec3(i,333,0)))*s,d=mat2(cos(a),sin(a),-sin(a),cos(a))*(q-c); scr+=smoothstep(.0016,.0003,abs(d.y+.02*d.x*d.x))*smoothstep(.05+.4*rnd(ivec3(i,334,0)),0.,abs(d.x)); }
  float pits=max(specks(uv,335,age*1.1*(.4+n),26.),specks(uv+.21,336,age*.5,11.)); y=mix(y,.05,pits*age*.8); y=mix(y,.75,min(scr,1.)*age*.6); y+=(cloud(q*330.,337)-.5)*.06*(.5+age); y*=1.+.05*wave(time*7.,338,0)*age+pulse*.2;
  vec3 dk=mix(vec3(.030,.030,.034),vec3(.050,.034,.024),warm),li=mix(vec3(.84,.86,.86),vec3(.90,.81,.67),warm); return mix(dk,li,clamp(y,0.,1.))*(1.-.4*k*k); }` },

  furnace: { kind: 'filter', group: 'Dark', name: 'Furnace', kick: 'beat', mips: true,
    params: { heat: ['Heat', 0.45], shine: ['Glow', 0.45], shimmer: ['Shimmer', 0.3], real: ['Own colours', 0.15] },
    glsl: film + FOG + SOFT + `vec3 fire_(float t){ vec3 c=mix(vec3(.012,.008,.010),vec3(.20,.018,.010),smoothstep(.02,.32,t)); c=mix(c,vec3(.66,.085,.018),smoothstep(.25,.58,t)); c=mix(c,vec3(.98,.40,.10),smoothstep(.52,.82,t)); return mix(c,vec3(1.,.86,.62),smoothstep(.80,1.04,t)); }
vec3 effect(vec2 uv){ int fr=int(floor(time*24.+.001)); vec2 q=uv*size/unit; vec2 p=uv+vec2(fog(vec2(q.x*7.,q.y*5.-time*1.3),341)-.5,0.)*.010*shimmer*unit/size*(1.3-uv.y); vec3 c=soft(p,.0012); float y=grey(c),m=max(mean_(),.06); y*=mix(1.,clamp(.36/m,.7,2.),.7); y=y*(.62+.62*heat)+pulse*.10*y; y=mix(y,y*y*(3.-2.*y),.45);
  vec3 f=mix(fire_(y),c*vec3(1.1,.62,.42)*(.35+y),real); vec3 g=lit_(p,.42); f=1.-(1.-clamp(f,0.,1.))*(1.-clamp(vec3(.95,.26,.05)*grey(g)*shine*(.8+pulse*1.2),0.,.95)); f+=grains(uv,fr)*.045*(1.-y); return min(f,1.)*(1.-.55*pow(corner(uv),2.)); }` },

  wasteland: { kind: 'filter', group: 'Dark', name: 'Wasteland', kick: 'off', mips: true,
    go: { go: (p) => 0.05 + 0.5 * p.wind, go2: (p) => 2 + 14 * p.wind }, params: { dust: ['Dust in the air', 0.55], sun: ['Burnt', 0.5], wind: ['Wind', 0.4], grit: ['Grit', 0.4] },
    glsl: film + FOG + SOFT + `vec3 effect(vec2 uv){ int fr=int(floor(time*24.+.001)); vec2 q=uv*size/unit; vec2 p=uv+vec2(0.,fog(vec2(q.x*9.,q.y*6.-time*1.1),351)-.5)*.006*sun*unit/size*smoothstep(.8,.2,uv.y); vec3 c=soft(p,.001); float y=grey(c); c=mix(vec3(y),c,.50); c=curve(c,.35+.3*sun); c*=mix(vec3(1.),vec3(1.14,.93,.66),.5+.5*sun);
  c+=vec3(.030,.014,-.004)*(1.-smoothstep(0.,.5,y)); vec2 w=q-vec2(go,time*.02); float n=fog(w*vec2(1.1,1.9)+.6*fog(w*1.7,356),361); vec3 far=grey(blur_(uv,.08))*vec3(.62,.46,.27)+vec3(.42,.29,.155); // dust takes the light that is there
  float thick=dust*(.16+.95*smoothstep(.30,.78,n))*(.55+.45*smoothstep(1.,.1,uv.y))+dust*.30*smoothstep(.45,.95,y); c=mix(c,far,clamp(thick,0.,.86));
  float blow=cloud(vec2(q.x*9.-go2,q.y*150.),366)*cloud(vec2(q.x*2.-time*3.,q.y*7.),367); c+=vec3(.9,.7,.42)*smoothstep(.55,.85,blow)*wind*dust*.30; c+=grains(uv,fr)*grit*.15*(1.1-y); c=mix(c,vec3(.07,.05,.03),specks(uv,fr/3,grit*.4,13.)*.6);
  return c*(1.+pulse*.2)*(1.-.45*pow(corner(uv),2.2)); }` },

  fallout: { kind: 'filter', group: 'Dark', name: 'Fallout', kick: 'off', mips: true,
    params: { sick: ['Sickly', 0.5], rays: ['Radiation', 0.4], veil: ['Fogged film', 0.45], grain: ['Grain', 0.45] },
    glsl: film + FOG + SOFT + `vec3 effect(vec2 uv){ int fr=int(floor(time*18.+.001)); vec2 q=uv*size/unit; vec3 c=soft(uv,.0014); float y=grey(c); c=mix(vec3(y),c,.60-.25*sick); c=curve(c,.45); c*=mix(vec3(1.),vec3(.93,1.02,.66),sick); c+=vec3(.012,.034,.014)*sick*(1.-smoothstep(0.,.5,y)); c=mix(c,vec3(y*.94,y,y*.55)+.02,sick*.35);
  // rays leave the film dark at the edges of the roll, in slow swells
  float e=1.-min(min(uv.x,1.-uv.x)*size.x,min(uv.y,1.-uv.y)*size.y)/unit*2.2,n=fog(q*1.5+vec2(time*.05,-time*.03),371); float v=smoothstep(.55,1.45,e*.9+n)*veil*(.8+.35*wave(time*.8,376,0))+pulse*veil*.25; c=mix(c,vec3(.60,.63,.36)*(.5+.8*n)+.35*c,clamp(v*.75,0.,.9));
  for(int k=0;k<2;k++){ float s=k==0?34.:70.; vec2 g=q*s; ivec2 i=ivec2(floor(g)); vec2 f=fract(g)-.5; float h=rnd(ivec3(i,fr*2+k+380)); if(h<rays*.012){ float a=rnd(ivec3(i,fr+390))*6.28318; vec2 d=mat2(cos(a),sin(a),-sin(a),cos(a))*f; c+=vec3(.92,1.,.80)*smoothstep(.13,.02,length(d*vec2(rnd(ivec3(i,fr+391))<.25?.32:1.,1.)))*.85; } }
  c+=grains(uv,fr)*grain*.20*(1.15-y); return c*(1.-.45*pow(corner(uv),2.4)); }` },

  corroded: { kind: 'filter', group: 'Dark', name: 'Corroded', kick: 'off',
    params: { rot: ['How far', 0.45], rust: ['Rust', 0.5], plate: ['Metal', 0.45], drain: ['Drained', 0.5] },
    glsl: film + FOG + `vec3 effect(vec2 uv){ vec2 q=uv*size/unit; vec3 c=soft(uv,.001); float y=grey(c); c=mix(c,vec3(y),.25+.6*drain); c=curve(c,.5); float e=1.-min(min(uv.x,1.-uv.x)*size.x,min(uv.y,1.-uv.y)*size.y)/unit*2.; vec2 w=vec2(fog(q*2.3,401),fog(q*2.3+9.,402))-.5; float n=fog(q*3.1+w*1.5,406),fine=fog(q*17.+w*3.,411);
  float h=n*.72+fine*.30+.26*max(e,0.)-.16*y+.34*rot-.885+pulse*.07; float stain=smoothstep(-.16,.02,h),eat=smoothstep(0.,.10,h),lip=exp(-pow(h*38.,2.));
  float lift=fine-fog((q+vec2(.004,.006))*17.+w*3.,411); vec3 ru=mix(vec3(.105,.042,.020),vec3(.46,.195,.062),smoothstep(.30,.72,fine))*(1.+lift*5.); ru=mix(vec3(grey(ru))*.9,ru,rust); c=mix(c,c*mix(vec3(.62),vec3(.80,.50,.32),rust),stain*.75); c=mix(c,ru*(.55+.7*y),eat*.92); c*=1.-.65*lip; 
  float brush=cloud(vec2(q.x*2.5+fine*.3,q.y*240.),416)-.5; c*=1.+plate*(brush*.20+lift*1.6); c+=plate*.05*smoothstep(.70,.95,cloud(vec2(q.x*5.,q.y*60.),417))*(1.-eat); return c*(1.-.45*pow(corner(uv),2.)); }` },

  coldworld: { kind: 'filter', group: 'Dark', name: 'Cold future', kick: 'off', mips: true,
    params: { teal: ['Steel', 0.6], amber: ['Amber lights', 0.45], halo: ['Halo', 0.4], haze: ['Haze', 0.35] },
    hint: 'Wet concrete, sodium lamps and smog.',
    glsl: film + FOG + SOFT + `vec3 effect(vec2 uv){ int fr=int(floor(time*24.+.001)); vec2 q=uv*size/unit; vec3 c=soft(uv,.0010); float y=grey(c),hot=smoothstep(.0,.35,c.r-c.b+.04)*smoothstep(.30,.85,y); c=mix(vec3(y),c,.72-.25*teal); c=curve(c*.92,.45);
  vec3 cool=c*mix(vec3(1.),vec3(.62,.96,1.10),teal)+vec3(-.006,.012,.022)*teal*(1.-smoothstep(0.,.4,y)); vec3 lamp=c*mix(vec3(1.),vec3(1.26,.88,.52),amber); c=mix(cool,lamp,clamp(hot*(.4+amber)+smoothstep(.70,1.,y)*amber*.5,0.,1.));
  vec3 g=lit_(uv,.45); c=1.-(1.-clamp(c,0.,1.))*(1.-clamp(mix(vec3(grey(g))*vec3(.45,.85,1.),g*vec3(1.35,.72,.42),.35+.5*amber)*halo*(.95+pulse*1.3),0.,1.)); float n=fog(q*1.3+vec2(time*.035,time*.01),421); vec3 air=blur_(uv,.10)*vec3(.55,.80,.90)+vec3(.030,.055,.068); c=mix(c,air,haze*(.18+.62*n*smoothstep(1.1,.0,uv.y)));
  c+=grains(uv,fr)*.055*(1.1-y); return c*(1.-.45*pow(corner(uv),2.2)); }` },

  nightvision: { kind: 'filter', group: 'Dark', name: 'Night vision', kick: 'off', mips: true,
    params: { hiss: ['Noise', 0.45], bloom: ['Bloom', 0.35], tube: ['Tube edge', 0.6], pale: ['Pale phosphor', 0.2] },
    glsl: film + FOG + SOFT + `vec3 effect(vec2 uv){ int fr=int(floor(time*30.+.001)); vec2 q=(uv-.5)*size/unit; vec2 p=uv+(uv-.5)*dot(q,q)*.05*tube; vec3 v=soft(mir(p),.0022); float y=dot(v,vec3(.45,.40,.15)),m=max(mean_(),.04); float gain=clamp(.28/m,.65,3.2); y=1.-exp(-y*gain*1.5); y=y*y*(1.6-.6*y);
  float b=grey(lit_(mir(p),.50))*bloom*1.5; y+=b; float n=grains(p*.72,fr)*.7+grains(p*1.3,fr+5)*.35; y+=n*hiss*(.10+.16*(1.-y)); vec2 g=uv*size/unit*150.; if(rnd(ivec3(ivec2(floor(g)),fr+430))<hiss*.0035) y+=.55*smoothstep(.5,.1,length(fract(g)-.5)); // single electrons
  y*=.95+.05*wave(time*9.,431,0)+pulse*.45; float honey=abs(fract(uv.x*size.x/unit*210.)-.5)*.5+abs(fract(uv.y*size.y/unit*210.)-.5)*.5; y*=1.-.05*honey; y=clamp(y,0.,1.15); vec3 c=mix(vec3(.16,.74,.36),vec3(.62,.86,.90),pale)*y; c+=vec3(.45,.55,.40)*smoothstep(.72,1.15,y)*.8; c+=vec3(.004,.016,.008);
  float r=length(q/vec2(max(1.,size.x/unit*.82),max(1.,size.y/unit*.82))); return c*mix(1.,smoothstep(.62,.44,r)*.97+.03,tube); }` },

  machine: { kind: 'filter', group: 'Dark', name: 'Machine eye', kick: 'bar', mips: true,
    params: { contour: ['Contours', 0.4], colour: ['Ice to blood', 0.75], sweep: ['Sweep', 0.4], coarse: ['Coarse', 0.35] },
    hint: 'How something that does not care would see it.',
    glsl: film + FOG + SOFT + `vec3 effect(vec2 uv){ int fr=int(floor(time*15.+.001)); vec2 g=floor(size/unit*mix(520.,150.,coarse)),p=(floor(uv*g)+.5)/g; float y=grey(textureLod(src,p,max(0.,log2(unit/mix(520.,150.,coarse)))).rgb),m=max(mean_(),.06); y*=clamp(.38/m,.7,2.); y=smoothstep(.02,.98,y);
  float l=grey(blur_(uv,.007))*clamp(.38/m,.7,2.)*9.,aa=max(fwidth(l),.001),iso=abs(fract(l)-.5)/aa; float line=(1.-smoothstep(.6,1.7,.5/aa-iso))*smoothstep(.9,.25,aa); 
  vec2 d=vec2(1.6)/g; float e=length(vec2(grey(S(p+vec2(d.x,0.)))-grey(S(p-vec2(d.x,0.))),grey(S(p+vec2(0.,d.y)))-grey(S(p-vec2(0.,d.y))))); vec3 lo=mix(vec3(.010,.018,.024),vec3(.022,.006,.008),colour),mi=mix(vec3(.18,.42,.50),vec3(.52,.055,.045),colour),hi=mix(vec3(.86,.97,1.),vec3(1.,.66,.55),colour);
  vec3 c=mix(lo,mi,smoothstep(0.,.72,y)); c=mix(c,hi,smoothstep(.62,1.05,y)); c=mix(c,hi*.75,line*contour*.55*(.35+y)); c+=mi*smoothstep(.10,.5,e)*.7*contour; float s=fract(uv.y+time*.22),bar=exp(-s*9.)+exp(-(1.-s)*160.); c+=mi*bar*sweep*(.30+.7*pulse); c*=1.-.16*sweep*step(.5,fract(uv.y*g.y*.5));
  c+=mi*(rnd(ivec3(ivec2(floor(uv*g)),fr))-.5)*.20; return c*(1.-.5*pow(corner(uv),2.)); }` },

  // ---------------------------------------------------------------- FX
  smoke: { kind: 'fx', group: 'Dark', name: 'Smoke', kick: 'off', mips: true,
    go: { go: (p) => 0.25 + 2.15 * p.flow }, params: { amount: ['Amount', 0.5], pale: ['Black to pale', 0.45], rise: ['From below', 0.6], flow: ['Drift', 0.4] },
    glsl: FOG + SOFT + `float smoke_(vec2 p,float t){ vec2 w=vec2(fog(p*1.25+vec2(t*.10,-t*.05),441),fog(p*1.25+vec2(-t*.06,-t*.09)+7.7,446)); return fog(p*1.6+(w-.5)*2.1-vec2(t*.05,t*.22),451); }
vec3 effect(vec2 uv){ vec2 p=uv*size/unit; float t=go+20.,n=smoke_(p,t),up=smoke_(p+vec2(.03,.05),t); float bank=mix(.10,.34*(1.-uv.y)*1.9-.20,rise),d=smoothstep(.36,.74,n+bank+pulse*.12)*amount*2.6; d=1.-exp(-d*1.5);
  float form=clamp(.5+(n-up)*3.2,0.,1.); vec3 l=blur_(uv,.10); vec3 c=mix(vec3(.018,.018,.021),(l*.45+grey(l)*.45+.17)*vec3(.94,.97,1.),pale)*(.45+.95*form); return mix(S(uv),c,clamp(d,0.,.95)); }` },

  ashfall: { kind: 'fx', group: 'Dark', name: 'Falling ash', kick: 'off', mips: true,
    go: { go: (p) => 1.5 - 0.78 * p.size_, go2: (p) => p.wind * (1.5 - 0.78 * p.size_) }, params: { amount: ['Amount', 0.5], size_: ['Size', 0.45], wind: ['Wind', 0.35], haze: ['Grey air', 0.3] },
    glsl: FOG + SOFT + `vec3 effect(vec2 uv){ vec2 q=uv*size/unit; vec3 c=S(uv),l=blur_(uv,.12); float y=grey(c); c=mix(c,vec3(grey(l))*.55+vec3(.17,.172,.178),haze*(.35+.5*fog(q*1.4+vec2(time*.05,0.),461)));
  for(int k=0;k<5;k++){ float z=float(k)/4.,n=mix(22.,3.6,z*z),s=n*mix(1.5,.72,size_); vec2 p=q*s+vec2(-go2*.35*n*mix(.35,1.,z)+wave(q.y*1.5+time*.35,k,466)*.45,go*mix(.055,.24,z)*n+pulse*.05); p.x+=float(k)*13.7; ivec2 i=ivec2(floor(p)); vec2 f=fract(p); if(rnd(ivec3(i,470+k))>amount*mix(.62,.30,z)) continue;
    float a=rnd(ivec3(i,476+k))*6.28318+time*(rnd(ivec3(i,481+k))-.5)*2.4; vec2 d=f-.5-(vec2(rnd(ivec3(i,486+k)),rnd(ivec3(i,491+k)))-.5)*.36; d=mat2(cos(a),sin(a),-sin(a),cos(a))*d; d.y*=1.1+.9*abs(sin(time*1.3+a)); float r=.075+.17*pow(rnd(ivec3(i,496+k)),2.),blur=mix(.35,1.5,abs(z-.45)*1.8); float e=length(d)+.07*(cloud(d*17.+vec2(i)*3.,k)-.5); // ragged
    float m=smoothstep(r*(1.+blur*.6),r*(1.-blur*.5),e); vec3 fl=vec3(.33,.33,.335)*(.7+.6*rnd(ivec3(i,501+k)))+l*.40; c=mix(c,fl,m*mix(.75,.34,z)); } return c; }` },

  embers: { kind: 'fx', group: 'Dark', name: 'Embers', kick: 'beat', mips: true,
    go: { go: (p) => 0.12 + 0.78 * p.speed, go2: (p) => p.wind }, params: { amount: ['Amount', 0.6], speed: ['Speed', 0.45], glow_: ['Glow on the picture', 0.4], wind: ['Wind', 0.4] },
    glsl: FOG + SOFT + `vec3 effect(vec2 uv){ vec2 q=uv*size/unit; vec3 c=S(uv),add=vec3(0.); float push_=.75+.9*pulse; for(int k=0;k<5;k++){ float z=float(k)/4.,s=mix(17.,4.5,z),v=go*mix(.45,1.1,z); vec2 p=q; p.x+=(fog(vec2(q.y*1.7-v*.8,float(k)*3.1+time*.12),511)-.5)*.42-go2*.22*mix(.5,1.,z); p.y-=v; p=p*s+float(k)*19.3; ivec2 i=ivec2(floor(p)); vec2 f=fract(p); float h=rnd(ivec3(i,516+k)); if(h>amount*.34) continue;
    vec2 d=f-.5-(vec2(rnd(ivec3(i,521+k)),rnd(ivec3(i,526+k)))-.5)*.5; float a=(rnd(ivec3(i,531+k))-.5)*1.3+wind*.7; d=mat2(cos(a),sin(a),-sin(a),cos(a))*d; float r=.012+.040*pow(rnd(ivec3(i,536+k)),3.); d.y*=mix(.55,.24,speed); float e=length(d); float life=.35+.65*smoothstep(-.4,.7,wave(time*3.1+h*90.,i.x,i.y)); life*=smoothstep(1.15,.35,uv.y+.25*rnd(ivec3(i,541+k)));
    float core=smoothstep(r,r*.25,e),aura=exp(-e*e/(r*r*9.))*.30; add+=(vec3(1.,.62,.26)*core*1.25+vec3(1.,.22,.035)*aura)*life*mix(.75,1.,z); }
  float fire=smoothstep(.95,-.15,uv.y)*(.75+.25*wave(time*5.,546,0)); c=mix(c,c*vec3(1.04,.80,.66),glow_*.35); c+=vec3(.55,.13,.02)*fire*fire*glow_*(.28+.55*pulse)*(.35+grey(c)*1.6); return 1.-(1.-clamp(c,0.,1.))*(1.-clamp(add*push_,0.,1.)); }` },

  hardrain: { kind: 'fx', group: 'Dark', name: 'Hard rain', kick: 'off', mips: true,
    params: { amount: ['Amount', 0.5], slant: ['Slant', 0.35], mist: ['Mist', 0.4], drain: ['Drain colour', 0.35] },
    glsl: FOG + SOFT + `vec3 effect(vec2 uv){ vec2 q=uv*size/unit; vec3 c=S(uv),l=blur_(uv,.07); float y=grey(c); c=mix(c,vec3(y)*vec3(.88,.97,1.05),drain); c*=1.-.18*drain; float a=(slant-.5)*.9; vec2 r=mat2(cos(a),sin(a),-sin(a),cos(a))*q; float s=0.;
  for(int k=0;k<4;k++){ float z=float(k)/3.,n=mix(95.,26.,z); vec2 p=vec2(r.x*n+wave(r.y*.8+time*.6,k,551)*.4,r.y*mix(6.5,2.6,z)+time*mix(17.,11.,z)); float col=floor(p.x); p.y+=rnd(ivec3(int(col),k,552))*17.; ivec2 i=ivec2(int(col),int(floor(p.y))); if(rnd(ivec3(i,553+k))>amount*mix(.62,.30,z)) continue; vec2 f=vec2(fract(p.x)-.5,fract(p.y)); float w=mix(.30,.10,z); s+=exp(-pow(f.x/w*1.5,2.))*pow(sin(3.14159*f.y),1.5)*mix(.20,.34,z)*(.4+.6*rnd(ivec3(i,558+k))); }
  float sheet=fog(vec2(r.x*2.2,r.y*.7+time*1.6),561); c=mix(c,l*.8+vec3(.075,.085,.095),mist*(.20+.50*sheet*smoothstep(.95,.05,uv.y))); return c+(l*1.15+vec3(.12,.135,.15))*s*(.55+.45*sheet); }` },

  anamorphic: { kind: 'fx', group: 'Dark', name: 'Lens streaks', kick: 'beat', mips: true,
    params: { amount: ['Amount', 0.5], from: ['Only the bright', 0.6], reach: ['Length', 0.6], tint: ['Blue to amber', 0.15] },
    hint: 'The long flares of cinema lenses. They need bright lights in the picture.',
    lines: 180, // the streaks themselves are drawn small: they are soft, and it is heavy work
    before: `void main(){ vec2 size=vec2(textureSize(src,0)); float unit=min(size.x,size.y),L=mix(.15,.80,reach),th=mix(.40,.90,from),far=max(0.,log2(unit*.17)); float j=rnd(ivec3(ivec2(gl_FragCoord.xy),7)); vec3 s=vec3(0.);
  for(int i=0;i<20;i++){ float t=(float(i)+.25+.5*j)/20.,x=t*t*L,lod=max(0.,log2(unit*max(t*L*.055,.0032))),w=exp(-t*2.2)*(.12+t); for(int k=-1;k<=1;k+=2){ vec2 p=uv+vec2(x*float(k)*unit/size.x,0.); if(p.x<0.||p.x>1.) continue; vec3 v=textureLod(src,p,lod).rgb; float m=mix(grey(v),max(v.r,max(v.g,v.b)),.25); if(m<th*.6) continue; float near=grey(textureLod(src,p,far).rgb); s+=(v*.4+m*.6)*smoothstep(th*.6,th,m)*smoothstep(.16,.42,m-near)*w; } }
  o=vec4(1.-exp(-s*.85),1.); }`,
    glsl: `uniform sampler2D tex; uniform vec2 tape; vec3 effect(vec2 uv){ vec2 d=vec2(1.3/tape.x,0.); vec3 s=(texture(tex,uv).rgb*2.+texture(tex,uv+d).rgb+texture(tex,uv-d).rgb)*.25; s*=2.2*mix(vec3(.30,.60,1.20),vec3(1.25,.70,.28),tint)*amount*(.45+1.1*drive); s*=min(1.,.9/max(max(s.r,max(s.g,s.b)),.01)); return 1.-(1.-clamp(S(uv),0.,1.))*(1.-s); }` },

  searchlight: { kind: 'fx', group: 'Dark', name: 'Searchlight', kick: 'off', mips: true,
    go: { go: (p) => 0.05 + 0.5 * p.sweep, go2: (p) => 0.08 + 0.82 * p.sweep }, params: { night: ['Darkness', 0.6], width: ['Width', 0.4], sweep: ['Sweep', 0.5], air: ['Dust in the beam', 0.5] },
    glsl: FOG + SOFT + `vec3 effect(vec2 uv){ vec2 s=size/unit,p=uv*s,at=vec2(s.x*(.5+.18*wave(time*.13,571,0)),s.y+.28); float a=wave(go,572,0)*.62+wave(go2,573,0)*.16; vec2 d=p-at; float r=length(d),th=atan(d.x,-d.y)-a,w=mix(.07,.34,width); float beam=exp(-pow(abs(th)/w,2.6)),core=exp(-pow(abs(th)/(w*.45),2.));
  float n=fog(p*2.1+vec2(time*.10,-time*.06),576),fine=fog(p*7.+vec2(time*.2,0.),581); vec3 c=S(uv); float y=grey(c); vec3 dim=mix(vec3(y),c,.55)*vec3(.72,.86,1.)*mix(1.,.07,night); vec3 lit=1.-exp(-c*(1.15+.45*core+pulse*.5)*1.15); c=mix(dim,lit,mix(beam,1.,(1.-night)*.35)); float fall=exp(-r*1.1); return c+vec3(.62,.74,.80)*(beam*.55+core*.45)*(.10+1.1*n*(.4+fine))*air*fall*.62*(1.+pulse*.6); }` },

  scanline: { kind: 'fx', group: 'Dark', name: 'Scanner', kick: 'bar',
    go: { go: (p) => 0.08 + 0.62 * p.speed }, params: { amount: ['Amount', 0.6], speed: ['Speed', 0.4], tail: ['Afterglow', 0.45], tint: ['Ice to blood', 0.15] },
    glsl: `vec3 effect(vec2 uv){ float at=1.15-fract(go)*1.3,d=uv.y-at,t=mix(.10,.80,tail); vec3 k=mix(vec3(.45,.92,1.),vec3(1.,.20,.12),tint); vec2 b=vec2(.0022)*unit/size; vec3 c=S(uv); float e=abs(grey(S(uv+vec2(b.x,0.)))-grey(S(uv-vec2(b.x,0.))))+abs(grey(S(uv+vec2(0.,b.y)))-grey(S(uv-vec2(0.,b.y))));
  float after=d>0.?exp(-d/t*2.6):0.,px=unit/size.y,line=exp(-pow(d/px/.0028,2.)),halo=exp(-abs(d)/px*26.); float grid=.55+.45*step(.5,fract(uv.y*size.y/unit*170.)); c=mix(c,vec3(grey(c))*.45,amount*after*.75); c+=k*after*amount*(smoothstep(.04,.32,e)*1.3+grey(c)*.34)*grid*(.8+drive*.6); return c+k*(line*.95+halo*.30)*amount*(.65+.6*pulse); }` },

  interference: { kind: 'fx', group: 'Dark', name: 'Interference', kick: 'hit',
    params: { amount: ['Amount', 0.5], ghost: ['Ghost picture', 0.45], bars: ['Rolling bars', 0.45], drop: ['Drop-outs', 0.35] },
    glsl: `vec3 effect(vec2 uv){ int fr=int(floor(time*24.+.001)); float d=amount*(.35+.65*drive),L=floor(uv.y*300.); float tear=wave(uv.y*4.+time*1.1,591,0); tear=smoothstep(.55,.95,tear)*(wave(uv.y*90.+time*21.,592,0)*.5+rnd(ivec3(int(L),fr,598))-.5); vec2 p=uv; p.x+=tear*.040*d+(rnd(ivec3(int(L),fr,593))-.5)*.0045*d+pulse*amount*.030*wave(uv.y*9.+float(fr),594,0);
  vec3 c=S(mir(p)); float off=(.030+.012*wave(time*.5,595,0))*unit/size.x; vec3 g=S(mir(p-vec2(off,0.))),h=S(mir(p+vec2(off*1.7,0.))); c=c*(1.-.22*ghost*amount)+(g*.30-h*.16)*ghost*amount; float bar=sin((uv.y*1.6+time*.31)*6.28318),hum=sin((uv.y*5.3-time*.8)*6.28318); c*=1.+bars*amount*(.24*bar+.07*hum);
  float sn=rnd(ivec3(ivec2(uv*size/unit*vec2(230.,300.)),fr)); int R=int(uv.y*150.); float gone=step(rnd(ivec3(R,fr/2,597)),drop*d*.10)*smoothstep(0.,.02,uv.x-rnd(ivec3(R,fr/2,599))*1.1+.35)*smoothstep(.0,.25,rnd(ivec3(R,fr/2,600))*1.3+.1-uv.x); c=mix(c,vec3(sn*sn*.75)+c*.2,gone); c+=(sn-.5)*.11*d; return c*(1.-pulse*amount*drop*.5); }` },

  slowdeath: { kind: 'fx', group: 'Dark', name: 'Dark trails', kick: 'off', history: true, moving: true, hint: 'What is dark smears behind what moves. Press play to see it.',
    params: { keepOn: ['Length', 0.6], sink: ['Rise', 0.35], smear: ['Smear', 0.4], drain: ['Drain colour', 0.4] },
    glsl: FOG + `uniform sampler2D prev; uniform float dt; vec3 effect(vec2 uv){ vec3 c=S(uv); c=mix(c,vec3(grey(c)),drain*.7); if(dt<=0.) return c; float k=min(dt*30.,3.); vec2 q=uv*size/unit,w=(vec2(fog(q*3.+time*.2,601),fog(q*3.+5.-time*.2,606))-.5)*.014*smear*k*unit/size; vec2 p=uv+w-vec2(0.,(.0055*sink+.006*pulse)*k)*unit/size,b=vec2(.0016)*unit/size*(1.+smear);
  vec3 l=(texture(prev,p).rgb*2.+texture(prev,p+b).rgb+texture(prev,p-b).rgb+texture(prev,p+vec2(b.x,-b.y)).rgb+texture(prev,p+vec2(-b.x,b.y)).rgb)/6.; float keep=pow(mix(.60,.965,keepOn),k); return min(c,mix(c,l,keep)+.0015)*.86+mix(c,l,keep*.5)*.14; }` },

  tremor: { kind: 'fx', group: 'Dark', name: 'Tremor', kick: 'hit',
    go: { go: (p) => 7 + 19 * p.speed }, params: { amount: ['Amount', 0.45], speed: ['Speed', 0.5], roll: ['Roll', 0.4], blur: ['Blur', 0.5] },
    hint: 'The weight of the drum, as if the camera stood on the floor.',
    glsl: `vec3 effect(vec2 uv){ float a=amount*drive,t=go; vec2 v=vec2(wave(t,611,0)*.7,wave(t*1.13,612,0))*.040*a,w=vec2(wave(t+.55,611,0)*.7,wave(t*1.13+.55,612,0))*.040*a-v; float an=wave(t*.7,613,0)*.045*roll*a,z=1.-.075*a; vec2 q=(uv-.5)*size/unit; q=mat2(cos(an),sin(an),-sin(an),cos(an))*q*z; vec3 c=vec3(0.); float j=rnd(ivec3(ivec2(uv*size),9)); for(int i=0;i<9;i++){ float s=((float(i)+j)/9.-.5)*2.*blur; c+=S(mir((q+v+w*s)*unit/size+.5)); } return c/9.; }` },

  dread: { kind: 'fx', group: 'Dark', name: 'Closing dark', kick: 'bar', mips: true,
    go: { go: (p) => p.alive }, params: { amount: ['Amount', 0.55], alive: ['Creeping', 0.5], drain: ['Drain colour', 0.5], lose: ['Lose focus', 0.4] },
    glsl: FOG + SOFT + `vec3 effect(vec2 uv){ vec2 s=size/unit,q=uv*s,k=(uv-.5)*s/mix(vec2(1.),s,.75); float n=fog(q*1.9+vec2(.07,-.11)*go*2.,621),f=fog(q*6.+n*2.-vec2(0.,go*.15),626); float r=length(k)*1.65+(n-.5)*(.25+.75*alive)+(f-.5)*.22*alive-.05*sin(time*.9)*alive; float in_=r-mix(1.25,.62,amount)-.16*(1.-drive)*amount+.10*drive; float d=smoothstep(-.42,.34,in_);
  vec3 c=mix(S(uv),blur_(uv,.004+.02*d),smoothstep(.05,.5,d)*lose); c=mix(c,vec3(grey(c)),d*drain); return c*pow(1.-d,1.6)+vec3(.007,.007,.009)*d; }` },

  cracked: { kind: 'fx', group: 'Dark', name: 'Cracked glass', kick: 'hit',
    params: { shift: ['Out of place', 0.4], pieces: ['Pieces', 0.45], across: ['Sideways', 0.62], height: ['Height', 0.6] },
    glsl: SHARDS + `vec3 effect(vec2 uv){ vec2 s=size/unit,p=uv*s,at=vec2(across,height)*s; ivec2 id; vec2 mid; float n=floor(mix(8.,21.,pieces)),px=1./unit; vec2 e=split_(p,at,n,id,mid); float far=smoothstep(.95,.05,e.y);
  vec2 mv=(vec2(rnd(ivec3(id,311)),rnd(ivec3(id,312)))-.5)*shift*(.030+.070*pulse)*(.35+.65*far); float t=(rnd(ivec3(id,313))-.5)*shift*(.07+.20*pulse); vec2 d=p-mid; d=mat2(cos(t),sin(t),-sin(t),cos(t))*d; vec3 c=S(mir((mid+d+mv)/s)); c*=1.+(rnd(ivec3(id,314))-.5)*.34*shift;
  float w=.0003+.0014*far*rnd(ivec3(id,315)),bev=smoothstep(.016+.012*far,0.,e.x); vec3 bent=S(mir((mid+d*.90+mv*2.2)/s)); c=mix(c,bent*.80+.03,bev*.5); float lit=rnd(ivec3(id,316)); c+=vec3(.60,.68,.72)*exp(-pow((e.x-w-.0014)/(.0009+px*.45),2.))*lit*lit*.9; c=mix(c,vec3(.015,.018,.021),clamp((w-e.x)/px+.6,0.,1.)*(.35+.5*rnd(ivec3(id,320))));
  float hub=smoothstep(.045,.004,e.y+.02*cloud(p*60.,317)); return mix(c,vec3(.55,.60,.62)*(.25+.9*cloud(p*150.,318)),hub*.75); }` },

  // ---------------------------------------------------------------- transitions
  toash: { kind: 'transition', group: 'Dark', name: 'To ash',
    glsl: FOG + `vec3 effect(vec2 uv,float x){ if(x<=0.) return A(uv); if(x>=1.) return B(uv); vec2 q=uv*size/unit; float n=fog(q*2.6,641)*.80+fog(q*17.,646)*.20,front=x*1.75-.38-.42*(1.-uv.y)*.9; float h=front-n; // over 0: gone
  float lift=smoothstep(-.02,.42,h); vec2 dr=vec2((fog(q*4.+x*2.,651)-.35)*.20,-.22)*lift*unit/size; vec2 g=q+dr*size/unit; float fl=fog(g*24.,656),left=smoothstep(lift*.62+.22,lift*.62+.30,fl)*(1.-smoothstep(.26,.46,h)); vec3 a=A(mir(uv+dr)); float y=grey(a),char_=smoothstep(-.20,.02,h); a=mix(a,vec3(y*.40+.03)*(.55+.9*fog(g*13.,666)),char_); a+=vec3(1.,.34,.07)*exp(-pow((h+.010)*75.,2.))*.42*smoothstep(.35,.65,fog(q*9.,661))*smoothstep(0.,.1,x)*smoothstep(1.,.9,x);
  return mix(B(uv),a,h<0.?1.:left); }` },
  powercut: { kind: 'transition', group: 'Dark', name: 'Power failure',
    glsl: `vec3 effect(vec2 uv,float x){ bool b=x>.5; float k=b?(1.-x)*2.:x*2.; int s=int(floor(k*(b?11.:9.))); float on=k<.08?1.:step(k*.95,rnd(ivec3(s,b?661:662,0))); float lamp=mix(1.,on*(1.-.45*k)+.0,smoothstep(.04,.12,k)); lamp*=1.-smoothstep(.80,.97,k); vec3 c=b?B(uv):A(uv); float y=grey(c); vec3 dying=c*mix(vec3(1.),vec3(1.,.46,.20),smoothstep(.2,.9,k))*lamp; dying+=vec3(.55,.10,.03)*smoothstep(.62,1.,y)*(1.-lamp)*(1.-smoothstep(.75,1.,k))*smoothstep(.06,.2,k)*.55; return dying; }` },
  smokewipe: { kind: 'transition', group: 'Dark', name: 'Through smoke',
    glsl: FOG + `vec3 effect(vec2 uv,float x){ vec2 p=uv*size/unit; float w=sin(3.14159*clamp(x,0.,1.)),t=time*.5+x*1.6; vec2 q=vec2(fog(p*1.3+vec2(t*.2,-t*.3),671),fog(p*1.3+vec2(4.,-t*.4),676))-.5; float n=fog(p*1.7+q*2.2-vec2(0.,t*.6),681),up=fog(p*1.7+vec2(.05,.09)+q*2.2-vec2(0.,t*.6),681); float d=smoothstep(.72-.75*w,1.12-.75*w,n+.12*(1.-uv.y)); d=mix(d,1.,smoothstep(.86,1.,w)*.75)*smoothstep(0.,.10,w); vec3 c=mix(A(uv),B(uv),smoothstep(.40,.60,x+(n-.5)*.25*w)); vec3 s=vec3(.205,.208,.215)*(.45+1.1*clamp(.5+(n-up)*2.3,0.,1.))*(.55+.8*n); return mix(c,s,d*.97); }` },
  shockwave: { kind: 'transition', group: 'Dark', name: 'Shockwave',
    glsl: FOG + `vec3 effect(vec2 uv,float x){ if(x<=0.) return A(uv); if(x>=1.) return B(uv); vec2 s=size/unit,p=(uv-.5)*s; float far=length(s*.5)+.30,r=length(p),e=mix(x,1.-pow(1.-x,1.6),.5),R=e*(far+.1)-.10,n=fog((r>1e-4?p/r:vec2(0.))*2.6+r*.8+7.,691); float d=r-R+(n-.5)*.10*smoothstep(0.,.25,r); float live=smoothstep(0.,.08,x)*smoothstep(1.,.85,x),ring=exp(-pow(d*9.,2.))*live; vec2 dir=r>1e-4?p/r:vec2(0.); float j=rnd(ivec3(ivec2(uv*size),11)); vec3 a=vec3(0.),b=vec3(0.);
  for(int i=0;i<8;i++){ float k=((float(i)+j)/8.)*ring*.13; vec2 u=mir(uv-dir*(ring*.04+k)/s); a+=A(u); b+=B(u); } vec3 c=mix(b,a,smoothstep(-.012,.012,d))/8.; float dust=smoothstep(-.55,-.02,d)*smoothstep(.02,-.01,d)*live*(.35+.65*n); c=mix(c,vec3(.30,.27,.24)*(.55+.9*n),dust*.8); return c*(1.+ring*.12)+vec3(.80,.62,.44)*exp(-pow(d*30.,2.))*live*.16*(.4+n); }` },
  fracture: { kind: 'transition', group: 'Dark', name: 'Fracture',
    glsl: SHARDS + `vec3 effect(vec2 uv,float x){ if(x<=0.) return A(uv); if(x>=1.) return B(uv); vec2 s=size/unit,p=uv*s,at=vec2(.46,.56)*s; float px=1./unit,open=smoothstep(0.,.07,x); vec3 b=B(uv)*mix(.30,1.,smoothstep(.40,1.,x)),a=vec3(0.); float have=0.;
  for(int g=0;g<1;g++){ ivec2 id; vec2 mid,q=p; split_(q,at,14.,id,mid); float far=clamp(length(mid-at)/length(s)*1.4,0.,1.),late=.20+far*.36+.10*rnd(ivec3(id,308)),t=clamp((x-late)/.34,0.,1.); t*=t; float z=1.-t; if(z<.04) break; float an=(rnd(ivec3(id,309))-.5)*1.7*t+(rnd(ivec3(id,313))-.5)*.05*open; vec2 fall=vec2((rnd(ivec3(id,310))-.5)*.22,-.30*rnd(ivec3(id,319))-.05)*t; vec2 d=(p-mid-fall)/z; d=mat2(cos(an),sin(an),-sin(an),cos(an))*d; q=mid+d; ivec2 i2; vec2 m2; vec2 e=split_(q,at,14.,i2,m2); if(any(notEqual(id,i2))) break;
    vec2 mv=(vec2(rnd(ivec3(id,311)),rnd(ivec3(id,312)))-.5)*.022*open; a=A(mir((q+mv)/s))*(1.-.60*t)*(1.+(rnd(ivec3(id,314))-.5)*.25*open); float l=rnd(ivec3(id,316)); a+=vec3(.60,.68,.72)*exp(-pow((e.x-.003)/(.0014+px*.5),2.))*l*l*.7*open; a=mix(a,vec3(.012),clamp((.0012-e.x)/px+.6,0.,1.)*.7*open); have=smoothstep(0.,px,e.x*z); break; }
  return mix(b,a,have); }` },
  scanwipe: { kind: 'transition', group: 'Dark', name: 'Scan',
    glsl: `vec3 effect(vec2 uv,float x){ if(x<=0.) return A(uv); if(x>=1.) return B(uv); float px=unit/size.y,at=1.12-x*1.24,d=(uv.y-at)/px,live=smoothstep(0.,.06,x)*smoothstep(1.,.94,x); vec2 b=vec2(.0024)*unit/size; vec3 c=d>0.?B(uv):A(uv); float e=d>0.?abs(grey(B(uv+vec2(b.x,0.)))-grey(B(uv-vec2(b.x,0.))))+abs(grey(B(uv+vec2(0.,b.y)))-grey(B(uv-vec2(0.,b.y)))):0.; float near=d>0.?exp(-d*6.):exp(d*22.)*.5; vec3 k=vec3(.50,.90,1.); float grid=.5+.5*step(.5,fract(uv.y/px*170.)); c=mix(c,c*.25+k*(smoothstep(.04,.35,e)*1.1+grey(c)*.25)*grid,near*live*.9); return c+k*(exp(-pow(d/.0030,2.))*.95+exp(-abs(d)*30.)*.25)*live; }` }
});

/* Looks made of them. make = [filter, FX, colour] as in effects.js */
export const darkLooks = [
  ['Funeral doom', ['iron', { silver: 0.7, crush: 0.6, cold: 0.6 }], [['smoke', { amount: 0.4, pale: 0.35 }], ['dread', { amount: 0.5 }, 'bar']]],
  ['Forest tape 1993', ['blackmetal', { harsh: 0.6, grain: 0.6, wear: 0.45 }], [['slowdeath', { keepOn: 0.45, smear: 0.3 }]]],
  ['After the bomb', ['wasteland', { dust: 0.5, sun: 0.6 }], [['ashfall', { amount: 0.5, haze: 0.2 }], ['tremor', { amount: 0.35 }, 'hit']]],
  ['Dead colony', ['coldworld', { teal: 0.65, haze: 0.45 }], [['anamorphic', { amount: 0.45 }, 'beat'], ['interference', { amount: 0.3 }, 'hit']]],
  ['The forge', ['furnace', { heat: 0.4, shine: 0.5 }], [['embers', { amount: 0.5 }, 'beat'], ['tremor', { amount: 0.3 }, 'hit']]],
  ['Last transmission', ['fallout', { sick: 0.55, rays: 0.5 }], [['interference', { amount: 0.5, drop: 0.45 }, 'hit']]]
];
