/* The drawn ones: a picture as ink, print, engraving and paint. How an entry is written stands in effects.js.

   They are built the way a hand works, not as an outline laid over a photo. Four small passes first find how the picture runs:
     t0  which way every edge lies (its direction twice round, so that the two sides of a line agree) and how light it is
     t1  the same, evened out over its neighbourhood: the flow that strokes follow
     t2  light against its surroundings, measured straight across the flow (a difference of two blurs: Winnemoeller's XDoG)
     t3  that, gathered along the flow, so that a line is one unbroken stroke and not a row of specks
   They are made on a sheet with a fixed number of lines, so a stroke is the same part of the picture in the preview and in the render,
   and what is drawn from them is cut sharp at the size it is shown. */

const PACK = `
vec2 unpack2(vec2 e){ vec2 d=e*2.-1.; float m=length(d); return m>.012?d*m:vec2(0.); }
vec2 pack2(vec2 v){ float m=length(v); return m>1e-6?v/m*sqrt(min(m,1.))*.5+.5:vec2(.5); }
vec2 grad_(vec2 e){ vec2 v=unpack2(e); float m=length(v); if(m<1e-6) return vec2(0.,1.); return v.x>=0.?normalize(vec2(v.x+m,v.y)):normalize(vec2(v.y,m-v.x)); }
`;
/* sigma: how wide the fine blur is, in lines of the sheet (GLSL, may use the sliders) */
const passes = (sigma) => [
  PACK + `uniform vec2 tape;
void main(){ vec2 d=1./tape;
  vec3 a=texture(src,uv+d*vec2(-1.,1.)).rgb,b=texture(src,uv+d*vec2(0.,1.)).rgb,c=texture(src,uv+d*vec2(1.,1.)).rgb,e=texture(src,uv+d*vec2(-1.,0.)).rgb,f=texture(src,uv).rgb,g=texture(src,uv+d*vec2(1.,0.)).rgb,
       h=texture(src,uv+d*vec2(-1.,-1.)).rgb,i=texture(src,uv+d*vec2(0.,-1.)).rgb,j=texture(src,uv+d*vec2(1.,-1.)).rgb;
  vec3 gx=(c+2.*g+j)-(a+2.*e+h),gy=(a+2.*b+c)-(h+2.*i+j); float E=dot(gx,gx),G=dot(gy,gy),F=dot(gx,gy),l=E+G; vec2 v=l>1e-8?vec2(E-G,2.*F)/sqrt(l)*.3:vec2(0.);
  o=vec4(pack2(v),grey((a+c+h+j)*.0625+(b+e+g+i)*.125+f*.25),1.); }`,
  PACK + `uniform sampler2D tex; uniform vec2 tape;
void main(){ vec2 d=1.5/tape,s=vec2(0.); float n=0.,w=0.;
  for(int y=-2;y<=2;y++) for(int x=-2;x<=2;x++){ float g=exp(-float(x*x+y*y)*.28); vec2 v=unpack2(texture(tex,uv+vec2(float(x),float(y))*d).rg); s+=v*g; n+=length(v)*g; w+=g; }
  o=vec4(pack2(s/w),texture(tex,uv).b,n>1e-5?length(s)/n:0.); }`,
  // texture is evened out, edges are not: light is only shared with neighbours that are about as light, first across the flow, then along it
  ...[0, 1].map((along) => PACK + `uniform sampler2D tex; uniform vec2 tape;
void main(){ vec4 c=texture(tex,uv); vec2 g=grad_(c.rg); ${along ? 'g=vec2(-g.y,g.x);' : ''} g/=tape; float s=c.b,w=1.;
  for(int i=1;i<=5;i++){ float x=float(i); for(int k=0;k<2;k++){ float l=texture(tex,uv+g*(k==0?x:-x)).b,d=(l-c.b)/${along ? '.09' : '.06'},q=exp(-x*x/${along ? '14.' : '9.'}-d*d); s+=l*q; w+=q; } }
  o=vec4(c.rg,s/w,c.a); }`),
  PACK + `uniform sampler2D tex; uniform vec2 tape;
void main(){ vec4 c=texture(tex,uv); vec2 g=grad_(c.rg)/tape; float se=${sigma},a=c.b,b=c.b,wa=1.,wb=1.;
  for(int i=1;i<=7;i++){ float x=float(i),w1=exp(-x*x/(2.*se*se)),w2=exp(-x*x/(5.12*se*se)),l=texture(tex,uv+g*x).b+texture(tex,uv-g*x).b; a+=l*w1; wa+=2.*w1; b+=l*w2; wb+=2.*w2; }
  a/=wa; b/=wb; float d=clamp((a-b)*4.+.5,0.,1.)*255.; o=vec4(a,floor(d)/255.,fract(d),c.b); }`,
  PACK + `uniform sampler2D tex,t1; uniform vec2 tape;
vec2 tang_(vec2 p){ vec2 g=grad_(texture(t1,p).rg); return vec2(-g.y,g.x); }
vec2 val_(vec2 p){ vec4 c=texture(tex,p); return vec2(c.r,c.g+c.b/255.); }
void main(){ vec2 s=val_(uv),t0=tang_(uv); float w=1.;
  for(int k=0;k<2;k++){ vec2 p=uv,t=k==0?t0:-t0; for(int i=1;i<=6;i++){ p+=t/tape; float x=float(i),g=exp(-x*x/16.); s+=val_(p)*g; w+=g; vec2 n=tang_(p); t=dot(n,t)<0.?-n:n; } }
  s/=w; float d=clamp(s.y,0.,1.)*255.; o=vec4(s.x,floor(d)/255.,fract(d),texture(t1,uv).b); }`,
];

/* For the last pass. field_: light, light against its surroundings, and light unsmoothed, read smoothly so that a line cut from them has no corners. */
const DRAW = PACK + `uniform sampler2D tex,t1; uniform vec2 tape;
vec4 smooth_(sampler2D t,vec2 p){ vec2 q=p*tape-.5,f=fract(q),i=q-f; vec2 w0=(1.-f)*(1.-f)*(1.-f)/6.,w1=(4.-6.*f*f+3.*f*f*f)/6.,w3=f*f*f/6.,w2=1.-w0-w1-w3;
  vec2 a=w0+w1,b=w2+w3,x=(i-.5+w1/a)/tape,y=(i+1.5+w3/b)/tape; return (texture(t,x)*a.x+texture(t,vec2(y.x,x.y))*b.x)*a.y+(texture(t,vec2(x.x,y.y))*a.x+texture(t,y)*b.x)*b.y; }
vec3 field_(vec2 p){ vec4 c=smooth_(tex,p); return vec3(c.r,(c.g+c.b/255.-.5)*.25,c.a); }
// the same, but where nothing is going on it is read from further around: a wall becomes one clean shape and not a thousand specks
vec3 calm_(vec2 p){ vec3 f=field_(p); vec2 d=2.4/tape; vec3 n=vec3(0.);
  for(int i=0;i<8;i++){ float a=float(i)*.7854; vec4 c=texture(tex,p+vec2(cos(a),sin(a))*d*(1.+.6*float(i%2))); n+=vec3(c.r,(c.g+c.b/255.-.5)*.25,c.a); }
  return mix(n*.125,f,smoothstep(.003,.012,abs(f.y))); }
vec4 flow_(vec2 p){ vec4 c=texture(t1,p); vec2 g=grad_(c.rg); return vec4(-g.y,g.x,length(unpack2(c.rg)),c.a); } // the way strokes run, how strong the edge is, how sure the direction
float mean_(){ float l=log2(unit)-1.; return grey(textureLod(src,vec2(.5),16.).rgb)*.4+.15*(grey(textureLod(src,vec2(.3),l).rgb)+grey(textureLod(src,vec2(.7),l).rgb)+grey(textureLod(src,vec2(.3,.7),l).rgb)+grey(textureLod(src,vec2(.7,.3),l).rgb)); }
vec3 wide_(vec2 p,float r){ float l=max(0.,log2(r*unit)); vec2 d=r*.6*unit/size; return (textureLod(src,p,l).rgb*2.+textureLod(src,p+d,l).rgb+textureLod(src,p-d,l).rgb+textureLod(src,p+vec2(d.x,-d.y),l).rgb+textureLod(src,p+vec2(-d.x,d.y),l).rgb)/6.; }
float tooth_(vec2 p,float n,int s){ vec2 q=p*size/unit*n; return cloud(q,s)*.5+cloud(q*2.17+5.,s+1)*.3+cloud(q*4.9+11.,s+2)*.2; } // paper: it does not move with the picture
// a screen of round dots as a printer makes it: n dots to the short side, cover = how much of the paper they hide
float dots_(vec2 P,float n,float ang,float cover){ float c=cos(ang),s=sin(ang); vec2 q=mat2(c,-s,s,c)*P*n; float sp=(cos(6.28318*q.x)+cos(6.28318*q.y))*.25+.5,a=fwidth(sp)*.8+1e-4,th=mix(cover,cover*cover*(3.-2.*cover),.45);
  return mix(smoothstep(th+a,th-a,sp),cover,smoothstep(.25,.5,fwidth(q.x)+fwidth(q.y))); }
// ruled lines as an engraver cuts them: n to the short side, wide = how much of the way to the next line is ink
float rule_(vec2 P,float n,float ang,float bend,float wide){ float x=(dot(P,vec2(-sin(ang),cos(ang)))+bend)*n,f=abs(fract(x)-.5),px=fwidth(x); return mix(clamp((wide*.5-f)/max(px,1e-4)+.5,0.,1.),wide,smoothstep(.3,.55,px))*step(.004,wide); }
/* Paint: of eight wedges round a point, the colour of the calmest (Kuwahara, as Kyprianidis made it follow the flow). An edge stays an edge,
   and what lies between becomes one dab. r in parts of the short side. */
const vec3 KS[5]=vec3[5](vec3(.30,0.,1.),vec3(.58,-.21,.8),vec3(.58,.21,.8),vec3(.90,-.27,.5),vec3(.90,.27,.5));
vec3 kuwa_(vec2 p,float r,float hard){ vec4 fl=flow_(p); float A=.9*fl.w*smoothstep(.02,.10,fl.z),a=r*(1.+A),b=r/(1.+A),lod=max(0.,log2(r*unit*.33)); vec2 t=fl.xy,n=vec2(-t.y,t.x),px=unit/size;
  vec3 c0=textureLod(src,p,lod).rgb,m[8],s[8]; float w[8];
  for(int k=0;k<8;k++){ m[k]=vec3(0.); s[k]=vec3(0.); w[k]=0.; float ang=float(k)*.7854;
    for(int j=0;j<5;j++){ float th=ang+KS[j].y; vec2 v=KS[j].x*vec2(cos(th),sin(th)); vec3 c=textureLod(src,p+(t*v.x*a+n*v.y*b)*px,lod).rgb; float g=KS[j].z; m[k]+=c*g; s[k]+=c*c*g; w[k]+=g; } }
  vec3 acc=vec3(0.); float W=0.;
  for(int k=0;k<8;k++){ int l=(k+7)%8,h=(k+1)%8; float N=w[k]+.5*(w[l]+w[h])+.6; vec3 M=(m[k]+.5*(m[l]+m[h])+c0*.6)/N,v=abs((s[k]+.5*(s[l]+s[h])+c0*c0*.6)/N-M*M); float q=hard*(v.r+v.g+v.b)*900.,ww=1./(1.+q*q*q*q); acc+=M*ww; W+=ww; }
  return acc/W; }
float corner_(vec2 uv){ vec2 p=abs(uv-.5)*size/unit,h=.5*size/unit; return clamp(length(p/h)/1.414,0.,1.); }
vec3 hue_(float h){ return clamp(abs(fract(h+vec3(0.,.6667,.3333))*6.-3.)-1.,0.,1.); }
`;

export const drawn = () => ({
  novel: { kind: 'filter', group: 'Drawn', name: 'Graphic novel', kick: 'off', mips: true, lines: 540, most: 2,
    params: { black: ['Black', 0.45], line: ['Detail', 0.5], spot: ['One colour kept', 0.5], hue: ['Which colour', 0.0], paper: ['Paper', 0.35] },
    hint: 'Brush and ink: the shadows are filled in, the light is left as paper. One colour can stay.',
    before: passes('mix(1.7,.75,line)'),
    glsl: DRAW + `vec3 effect(vec2 uv){ vec3 f=calm_(uv); float sure=smoothstep(.22,.55,flow_(uv).w),gain=mix(1.,clamp(.42/max(mean_(),.04),.9,2.6),.75),loc=grey(wide_(uv,.2))*gain;
  // where the picture is only texture (leaves, gravel) no single line is to be trusted: there it is drawn as masses
  float p=mix(14.,34.,line)*mix(.3,1.,sure),S=(mix(grey(wide_(uv,.014)),f.x,.5*sure)+p*f.y)*gain,eps=mix(.16,.64,black)*mix(1.,clamp(loc/.42,.5,1.7),.5)+pulse*.10;
  float t=tooth_(uv,170.,401),a=fwidth(S)*.75+1e-4; eps+=(t-.5)*paper*min(a*unit*.012,.2); // the brush frays where it meets the paper, never out in the open
  float k=1.-smoothstep(eps-a,eps+a,S);
  vec3 c=textureLod(src,uv,1.5).rgb; float mx=max(c.r,max(c.g,c.b)),mn=min(c.r,min(c.g,c.b)),sat=(mx-mn)/max(mx,1e-3);
  float h=mx==c.r?(c.g-c.b)/max(mx-mn,1e-4):mx==c.g?2.+(c.b-c.r)/max(mx-mn,1e-4):4.+(c.r-c.g)/max(mx-mn,1e-4); h=fract(h/6.);
  float dh=abs(fract(h-hue+.5)-.5),m=smoothstep(.085,.04,dh)*smoothstep(.3,.5,sat)*smoothstep(.16,.3,mx-mn)*step(.01,spot),ma=fwidth(m)+.02; m=smoothstep(.5-ma,.5+ma,m+(spot-.5)*.6);
  vec3 pap=mix(vec3(1.),vec3(.955,.94,.90),paper)*(1.-paper*.07*(tooth_(uv,60.,407)-.5)*2.),red=hue_(hue)*.86+.02; red=mix(red,red*red,.35);
  vec3 col=mix(pap,red*mix(1.,.72,smoothstep(.55,.2,S/max(eps,1e-3)*.5)),m);
  return mix(col,vec3(.035,.035,.045)+paper*.05*t,k); }` },

  comic: { kind: 'filter', group: 'Drawn', name: 'Comic print', kick: 'off', mips: true, lines: 540, most: 2,
    params: { even: ['Flat colour', 0.5], ink: ['Ink', 0.5], dots: ['Print dots', 0.35], colour: ['Colour', 0.45], paper: ['Old paper', 0.3] },
    hint: 'Inked outlines over flat colour, printed: tones in steps, with a screen of dots between them.',
    before: passes('1.1'),
    glsl: DRAW + `vec3 effect(vec2 uv){ vec2 P=uv*size/unit; vec3 f=calm_(uv); float sure=smoothstep(.22,.55,flow_(uv).w),gain=mix(1.,clamp(.45/max(mean_(),.04),.9,2.4),.6);
  vec3 c=kuwa_(uv+paper*vec2(.0022,-.0013)*unit/size,mix(.004,.015,even),1.)*gain; float y=max(grey(c),1e-3);
  // the tones in steps; what lies between two steps is a screen of dots
  float n=mix(7.5,3.6,even),v=clamp(y,0.,1.)*n,lo=floor(v),fr=v-lo,w=max(dots,.04),up=dots_(P,mix(95.,70.,dots),.785,1.-clamp((fr-.5)/w+.5,0.,1.));
  up=mix(smoothstep(.5-fwidth(v),.5+fwidth(v),fr),1.-up,step(.04,dots)); float yq=(lo+up*.9+.1)/n; c*=min(yq/y,2.5);
  float s=grey(c); c=mix(vec3(s),c,mix(.25,1.45,colour)); c=mix(c,c*vec3(.78,.86,1.08),(1.-smoothstep(.0,.5,s))*.6); // shadows go to blue-black, as in a printed night
  vec3 pap=mix(vec3(1.),vec3(.93,.88,.74),paper)*(1.-paper*.10*(tooth_(uv,70.,411)-.5)*2.); c=min(c,1.)*pap; c=mix(c,c*.92+pap*.06,paper);
  float p=mix(10.,26.,ink)*mix(.35,1.,sure),loc=grey(wide_(uv,.2))*gain,S=(mix(grey(wide_(uv,.014)),f.x,.5*sure)+p*f.y)*gain,eps=mix(.07,.40,ink)*mix(1.,clamp(loc/.45,.5,1.7),.6)+pulse*.08;
  float a=fwidth(S)*.75+1e-4,k=1.-smoothstep(eps-a,eps+a,S+(tooth_(uv,170.,415)-.5)*paper*min(a*unit*.012,.2));
  return mix(c,mix(vec3(.04,.04,.05),vec3(.10,.09,.10),paper),k); }` },

  engraving: { kind: 'filter', group: 'Drawn', name: 'Engraving', kick: 'off', mips: true, lines: 540, most: 2,
    params: { fine: ['Fine lines', 0.65], deep: ['Depth', 0.5], hatch: ['Cross-hatching', 0.6], form: ['Follows the form', 0.5], paper: ['Old paper', 0.4] },
    hint: 'Cut in copper: the light is told by how thick the lines are, the dark by lines across lines.',
    before: passes('1.0'),
    glsl: DRAW + `vec3 effect(vec2 uv){ vec2 P=uv*size/unit; vec3 f=calm_(uv); float n_=mix(58.,128.,fine),gain=mix(1.,clamp(.47/max(mean_(),.04),.9,2.4),.7),y=f.x*gain,loc=grey(wide_(uv,.07))*gain;
  y=mix(y,grey(wide_(uv,.5/n_))*gain,.85); y=clamp(y+(y-loc)*deep*1.1,0.,1.); y=mix(y,smoothstep(.03,.97,y),.25+.5*deep); float D=1.-y+pulse*.12,n=mix(58.,128.,fine);
  // the lines bend over what is light, as if they ran across the form; and no hand rules them dead straight
  float bend=form*(grey(wide_(uv,.035))*.085+f.x*.02)+.0016*(cloud(P*2.3,421)-.5)*8.;
  float l1=rule_(P,n,.50,bend,clamp(D*1.22-.07,0.,.9)),l2=rule_(P,n*.94,-.66,-bend*.8,clamp((D-.40)*1.6,0.,.84)*hatch),l3=rule_(P,n*1.06,1.42,bend*.6,clamp((D-.70)*2.4,0.,.8)*hatch);
  float S=(f.x+mix(12.,22.,deep)*f.y)*gain,eps=mix(.10,.22,deep)*clamp(loc/.45,.6,1.5),a=fwidth(S)*.75+1e-4,con=1.-smoothstep(eps-a,eps+a,S);
  float k=1.-(1.-l1)*(1.-l2)*(1.-l3)*(1.-con);
  float t=tooth_(uv,55.,423),q=length((uv-.5)*size/unit); vec3 pap=mix(vec3(.985,.975,.95),vec3(.86,.78,.60),paper*(.55+.45*smoothstep(.15,.85,q)+.25*(t-.5)))*(1.-.05*paper*(tooth_(uv,300.,425)-.5)*2.);
  return mix(pap,mix(vec3(.05,.05,.06),vec3(.15,.09,.06),paper),k*(1.-.12*paper*tooth_(uv,220.,427))); }` },

  oil: { kind: 'filter', group: 'Drawn', name: 'Dark oil', kick: 'off', mips: true, lines: 540, most: 2,
    params: { brush: ['Brush', 0.5], paint: ['Thick paint', 0.5], deep: ['Darkness', 0.5], varnish: ['Old varnish', 0.35] },
    hint: 'Painted with a loaded brush that follows the form, and hung in a dark room for three hundred years.',
    before: passes('1.1'),
    glsl: DRAW + `// the way the brush went: the flow of a whole neighbourhood, and where there is none, the painter's own slant
vec2 sweep_(vec2 p){ vec2 v=unpack2(texture(t1,p).rg)*2.; for(int i=0;i<12;i++){ float a=float(i)*2.39996,r=(4.+3.2*float(i))/tape.y; v+=unpack2(texture(t1,p+vec2(cos(a),sin(a))*r*vec2(tape.y/tape.x,1.)).rg); }
  v=v/14.-vec2(.28,.96)*.004; float m=length(v); vec2 g=v.x>=0.?normalize(vec2(v.x+m,v.y)):normalize(vec2(v.y,m-v.x)); return vec2(-g.y,g.x); }
// the marks of the bristles: grain drawn out along the stroke
float stroke_(vec2 P,vec2 t,float n){ float h=0.,w=0.; for(int i=-8;i<=8;i++){ float x=float(i),g=1.-abs(x)*.11; h+=cloud((P+t*x*.6/n)*n,431)*g; w+=g; } return clamp((h/w-.5)*2.6+.5,0.,1.); }
vec3 effect(vec2 uv){ vec2 P=uv*size/unit; vec4 fl=flow_(uv); float r=mix(.006,.024,brush),gain=mix(1.,clamp(.40/max(mean_(),.04),.9,2.),.5);
  vec3 c=kuwa_(uv,r,1.)*gain; float y=grey(c);
  c=mix(c,c*c*(3.-2.*c),.25+.5*deep); c*=mix(1.,.30+.70*smoothstep(0.,.55,y),deep); y=grey(c); c=mix(vec3(y),c,1.+.25*(1.-deep)); // the light is kept, the rest sinks into the dark
  float n=mix(125.,58.,brush); vec2 t=sweep_(uv); float h0=stroke_(P,t,n),h1=stroke_(P+vec2(-.6,.8)*.3/n,t,n),rel=(h1-h0)*paint*.9;
  c*=1.+(h0-.5)*.10*paint; c+=rel*(.06+.9*y*y)*vec3(1.,.97,.9)+pulse*.06*c; // thick paint catches the light where it is light
  float weave=(sin(P.x*900.)*sin(P.y*900.))*.5+.5; c*=1.-.045*paint*weave*smoothstep(.5,.2,fwidth(P.x)*900.);
  c=mix(c,c*vec3(1.05,.93,.66)+vec3(.035,.022,.0),varnish); c*=1.-(.35+.4*deep)*pow(corner_(uv),2.4);
  return c; }` },
});
