/* A part of the picture goes to pieces and is carried off by a wind: Blow away (the pieces thin out and are gone) and Into the wall
   (they land a distance away and leave a shadow of the same shape there). Plain mathematics, nothing learned from pictures.

   Behind a piece that has left, the picture around the area is drawn in; or, with `under` turned up and the clip lying on a lane, what
   lies below that lane shows (`below`, with plate = 1 when there is something below).

   area: true asks for the area painted on the picture (js/area.js); the Compositor then also gives `mid` and `reach`, the middle of the
   area and how far it reaches from there, in parts of the short side. With nothing painted, an oval in the middle stands in.

   How it is drawn. The picture is laid out in small upright squares. Each square leaves when the front reaches it (`gone` moves
   the front; the first pass draws where the front goes, and the area, on a small sheet). From then on a square only depends on how long
   ago that was (u, 0..1), so any moment can be drawn without the ones before it. Squares come in M kinds, each with its own pace and
   its own lean to the side. A point of the finished picture asks, for each kind: where would a square of this kind have to come from to
   be here now? That place is found by halving, and if the square lying there is of that kind, it is drawn. So every square is found, and
   none is drawn twice. */
const degrees = (v) => Math.round(v * 360) + '°';

const BEFORE = `uniform sampler2D area; uniform vec2 size; uniform float unit,bare;
void main(){ vec2 q=uv*size/unit; float n=.55*cloud(q*4.,901)+.3*cloud(q*11.,902)+.15*cloud(q*37.,903); n=smoothstep(.22,.78,n);
  float m=0.; if(bare<.5) m=texture(area,vec2(uv.x,1.-uv.y)).r; else if(bare<1.5){ vec2 d=(q-.5*size/unit)/vec2(.2,.27); m=1.-smoothstep(.9,1.1,length(d)); }
  o=vec4(n,m,0.,1.); }`;

const body = (land) => `${land ? '#define LAND\nconst float fall=0.;\n' : ''}
uniform sampler2D tex,below; uniform vec2 mid; uniform float reach,plate;
const int M=32;
vec2 W_,P_; float G_,L_,D_;
float mk(vec2 q){ vec2 p=q*unit/size; return (p.x<0.||p.y<0.||p.x>1.||p.y>1.)?0.:texture(tex,p).g; }
float U(vec2 q){ float n=texture(tex,clamp(q*unit/size,0.,1.)).r,al=clamp(.5-dot(q-mid,W_)/(2.*reach),0.,1.); return clamp((gone*(1.+L_)-mix(n,al*.8+n*.2,order))/L_,0.,1.); }
vec2 off(vec2 q,float u,float k){ vec2 a=q*2.7+vec2(time*.06,time*.02); float n1=cloud(a,921)-.5,n2=cloud(a+31.7,922)-.5,n3=cloud(q*9.+time*.17,923)-.5;
  return ((P_*n1+W_*n2*.4)*.6+P_*n3*.07)*swirl*u*k+vec2(0.,-1.)*fall*D_*.6*u*u; }
int cls(ivec2 c){ return int(mod(float(c.x)+floor(rnd(ivec3(c.y,931,0))*float(M)),float(M))); }
vec2 lat(vec2 q){ return q/G_; }
vec2 mid_(ivec2 c){ return (vec2(c)+.5)*G_; }
// how far short of q a square of this kind falls, when it comes from d upwind; s: where it comes from, u: how long it has been on its way
#ifdef LAND
float ev(vec2 q,float d,float sp,float lt,float ua,out vec2 s,out float u){ float x=d/D_,b=4.*x*(1.-x); vec2 s1=q-W_*d-P_*lt*(.03+.14*swirl)*D_*b; float u1=U(s1); s=s1-off(s1,u1,b); u=U(s); return d-D_*min(pow(u/ua,1.5),1.); }
#else
float ev(vec2 q,float d,float sp,float lt,float ua,out vec2 s,out float u){ vec2 s1=q-(W_+P_*lt*(.05+.3*swirl))*d; float u1=U(s1); s=s1-off(s1,u1,1.); u=U(s); return d-D_*sp*u*sqrt(u); }
#endif
// where the square that lies at s is now
vec2 fwd(vec2 s,float sp,float lt,float ua){ float u=U(s);
#ifdef LAND
  float x=min(pow(u/ua,1.5),1.),b=4.*x*(1.-x); return s+W_*D_*x+P_*lt*(.03+.14*swirl)*D_*b+off(s,u,b);
#else
  return s+(W_+P_*lt*(.05+.3*swirl))*D_*sp*u*sqrt(u)+off(s,u,1.);
#endif
}
// what lies behind a piece that has left: the picture around the area, drawn in from all sides
vec3 behind(vec2 q){ vec3 sum=vec3(0.); float ws=0.;
  float turn=rnd(ivec3(ivec2(floor(q*1080.)),953)); // each point looks out in its own directions, so no rays show
  for(int i=0;i<16;i++){ float a=(float(i)+turn)*.392699; vec2 dr=vec2(cos(a),sin(a)); float t=.01,open=1.;
    for(int k=0;k<13;k++){ vec2 x=q+dr*t; float w=(1.-smoothstep(.3,.7,mk(x)))*open/t; if(w>0.){ sum+=w*textureLod(src,clamp((x+dr*.012)*unit/size,0.,1.),max(0.,log2(t*unit*.45))).rgb; ws+=w; open*=.45; } t*=1.5; } }
  return ws>0.?sum/ws:vec3(.02); }
// a piece on its way: its colour, taken from the picture at p, and how much of it is left
vec4 piece(vec2 p,float u,float ua){ vec3 c=textureLod(src,clamp(p*unit/size,0.,1.),0.).rgb;
#ifdef LAND
  float A=min(pow(u/ua,1.5),1.); return vec4(c*mix(1.,.4,ash*A),1.-smoothstep(.9,1.,A));
#else
  return vec4(mix(c,vec3(grey(c))*vec3(.62,.58,.54)+.03,ash*smoothstep(0.,.7,u)),1.-smoothstep(.55,1.,u));
#endif
}
vec3 effect(vec2 uv){
  float an=dir*6.28318; W_=vec2(cos(an),sin(an)); P_=vec2(-W_.y,W_.x); G_=max(mix(.0004,.07,pow(grain,2.2)),1./unit); L_=mix(.12,.8,trail); D_=mix(.12,1.5,far); // G_: from one point of the finished picture to squares a fourteenth of its short side across
  vec2 q=uv*size/unit; vec3 base=textureLod(src,uv,0.).rgb; if(gone<=0.) return base;
  vec2 l=lat(q); ivec2 c=ivec2(floor(l)); vec2 pc=mid_(c);
  if(mk(pc)>.5){ float u=U(pc); if(u>0.){ float see=under*plate; vec3 h=see<1.?mix(vec3(.015),behind(q)+(cloud(q*310.,951)-.5)*.02,hole):vec3(0.); h=mix(h,textureLod(below,uv,0.).rgb,see); base=mix(base,h,smoothstep(0.,.05,u)); } }
#ifdef LAND
  { vec2 s=q-W_*D_; ivec2 ci=ivec2(floor(lat(s))); vec2 pi=mid_(ci);
    if(mk(pi)>.5){ float ua=.5+.5*fract(float(cls(ci))*.445+.2),imp=smoothstep(ua-.02,ua+.02,U(pi)),tone=.75+.5*cloud(q*70.,941);
      float rl=mk(s+vec2(-.006,.006))-mk(s-vec2(-.006,.006)); base=max(base*(1.-shade*.8*imp*tone)+relief*.2*rl*imp,0.); } }
#endif
  if(length(q-mid)>reach+D_*1.6+.4) return base;
  for(int m=0;m<M;m++){
    float fm=float(m),sp=.5+fract(fm*.618034+.31),lt=fract(fm*.754878+.13)*2.-1.,ua=.5+.5*fract(fm*.445+.2);
#ifdef LAND
    float dm=D_;
#else
    float dm=D_*sp*1.02;
#endif
    vec2 s; float u,d0=0.,f0=ev(q,0.,sp,lt,ua,s,u),d1=0.,f1=0.; bool got=false;
    for(int k=1;k<=6;k++){ d1=dm*float(k)/6.; f1=ev(q,d1,sp,lt,ua,s,u); if(f0<0.&&f1>=0.){ got=true; break; } d0=d1; f0=f1; }
    if(!got) continue;
    for(int k=0;k<5;k++){ float dc=.5*(d0+d1),fc=ev(q,dc,sp,lt,ua,s,u); if(fc<0.){ d0=dc; f0=fc; } else { d1=dc; f1=fc; } }
    ev(q,f1-f0>1e-7?d0-f0*(d1-d0)/(f1-f0):d0,sp,lt,ua,s,u);
    vec2 ls=lat(s);
    if(G_>.004){ // squares large enough to be seen as squares fly whole and upright: each of the four lying nearest is drawn where it is now, with its own piece of the picture
      ivec2 c0=ivec2(floor(ls-.5));
      for(int k=0;k<4;k++){ ivec2 cc=c0+ivec2(k&1,k>>1); vec2 pk=mid_(cc); if(mk(pk)<.5) continue; float uk=U(pk); if(uk<=0.) continue;
        float fk=float(cls(cc)),uak=.5+.5*fract(fk*.445+.2); vec2 dv=q-fwd(pk,.5+fract(fk*.618034+.31),fract(fk*.754878+.13)*2.-1.,uak); if(max(abs(dv.x),abs(dv.y))>G_*.5*(1.-.35*uk)) continue;
        vec4 pc4=piece(pk+dv,uk,uak); base=mix(base,pc4.rgb,pc4.a); }
      continue; }
    ivec2 cs=ivec2(floor(ls)); if(u<=0.||cls(cs)!=m) continue;
    vec2 ps=mid_(cs); if(mk(ps)<.5) continue;
    vec2 fc=fract(ls)-.5; float st=max((f1-f0)/max(d1-d0,1e-6),1.),hs=.5*(1.-.5*u); if(max(abs(fc.x),abs(fc.y))>hs||abs(dot(fc,W_))>hs*1.3*min(st,2.2)/st) continue; // a piece is not drawn out as far as the wind pulls the cloud apart
    vec4 pc4=piece(ps,u,ua); base=mix(base,pc4.rgb,pc4.a);
  }
  return base;
}`;

const shared = { gone: ['Dissolved', 0.5], grain: ['Dust to pixels', 0.22], dir: ['Direction', 0.03, degrees], far: ['How far', 0.4], trail: ['Trail', 0.5], swirl: ['Swirl', 0.45], order: ['From one side', 0.65] };

export const blow = () => ({
  blowaway: { kind: 'fx', group: 'Dissolve', name: 'Blow away', area: true, mips: true, lines: 540, before: BEFORE,
    params: { ...shared, fall: ['Fall', 0.1], ash: ['Ash', 0.35], hole: ['Filled in behind', 1], under: ['What lies below', 1] },
    hint: 'A part of the picture turns to dust and blows away. Paint the part on the picture, then put markers on Dissolved: from 0 to 100 %.',
    glsl: body(false) },
  intowall: { kind: 'fx', group: 'Dissolve', name: 'Into the wall', area: true, mips: true, lines: 540, before: BEFORE,
    params: { ...shared, far: ['How far', 0.3], ash: ['Darkens on the way', 0.5], shade: ['Shadow', 0.6], relief: ['Relief', 0.4], hole: ['Filled in behind', 1], under: ['What lies below', 1] },
    hint: 'The part blows over to another place in the picture and stays there as a shadow of the same shape. The arrow on the picture shows where.',
    glsl: body(true) }
});
