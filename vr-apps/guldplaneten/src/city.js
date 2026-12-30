/* ===================================================================
 * city.js — BYPLANETEN: a soft green world with a small town on it.
 *
 * Inlined into index.html by inline.js, like planetgen.js.
 *
 * Everything that stands still is merged into three meshes, so the
 * whole town is a handful of draw calls on a Quest:
 *   lit   outsides, shaded by the sun
 *   flat  insides, shading painted into the colours (the sun would
 *         otherwise light a room straight through its roof)
 *   glow  windows, lamps and trim
 * Walls are also 2D line segments, which is all the walking, the
 * teleport and the townsfolk need in order not to pass through them.
 *
 * Town coordinates: the landing pad is at (0,0), the town lies towards
 * -z, which is what the pilot sees out of the windscreen.
 * =================================================================== */

/* The one list of what is said. make-voices.py reads it to record the
 * translator's voice, so change a line here and run that again. */
const CITY_LINES=/*LINES*/{
 "hello":["Hej, pilot! Velkommen til byen.","Goddag! Har du haft en god tur?","Hej! Sikke et flot rumskib.","Velkommen! Kig endelig indenfor."],
 "walker":["Jeg skal ned på torvet.","Har du set springvandet?","I aften tænder vi alle lamperne.","Min fætter bor på Guldplaneten.","Jeg går en tur. Vil du med?"],
 "baker":["Brødet er lige bagt!","Vil du smage en stjernebolle?","Jeg står op, før solen gør."],
 "cafe":["Sæt dig ned og få en kop.","Vores månesaft er den bedste.","Her er altid plads til en pilot."],
 "school":["Vi lærer om planeterne i dag.","Kan du tælle til ti?","Ræk hånden op, hvis du vil spørge."],
 "library":["Hys! Her læser vi.","Jeg har en bog om Jorden.","Bøgerne her kan godt lide dig."],
 "music":["Hør min nye sang!","Bum bum! Jeg spiller tromme.","Vil du synge med?"],
 "workshop":["Jeg reparerer en flyvende tallerken.","Pas på, der ligger tandhjul.","Dit skib ser ud til at have det godt."],
 "flower":["Mine blomster lyser om natten.","Den lilla er min yndlingsblomst.","Husk at vande dem med stjernestøv."],
 "home":["Velkommen i mit hjem.","Du må gerne sidde på sengen.","Jeg har lige gjort rent.","Vil du blive til aftensmad?"],
 "mayor":["Velkommen til rådhuset!","Jeg er borgmester her i byen.","Du er altid velkommen hos os."],
 "child":["Fang mig, hvis du kan!","Se, hvor højt jeg kan hoppe!","Er du en rigtig astronaut?"],
 "thanks":["Oversætteren virker! Nu forstår du os."],
 "prik":["Psst! Det er mig, oversætteren.","Jeg hedder Prik. Vil du være min ven?","Hurra! Nu er vi venner.","Det er okay. Spørg mig bare senere.","Jeg har tabt tre lysperler. Vil du finde dem?","Snak lidt med folk. Jeg lytter med.","Én perle! Der mangler to.","To perler! Der mangler én.","Alle tre! Tusind tak.","Vis mig musikhuset og biblioteket.","Jeg har lavet et venskabsbånd til dig.","Sikke en fin lyd! Nu mangler biblioteket.","Sikke mange bøger! Nu mangler musikhuset.","Tak for turen!","Her får du min bedste kikkert.","Min ballon er fløjet væk. Kan du finde den?","Kig til højre for det store tårn.","Der er den! Du er verdens bedste ven.","Nu skal der være fyrværkeri!","Venner holder sammen. Se op!","Jeg oversætter, når vi er i Lysby.","Jeg savner Lysby. Skal vi flyve derhen?","Sikke et sted! Det har jeg aldrig set før.","Hej! Jeg hedder Prik. Jeg oversætter for dig.","Psst! Vil du være min ven?","Nik for ja. Ryst på hovedet for nej.","Følg det gule mærke. Der er den, du skal finde.","Det gjorde du godt!","Nu blev de glade!","Du har hjulpet alle fire! Se op!"],
 "tale":["Vil du smage min nye stjernebolle?","Værsgo! Tag også en med til blomsterhandleren.","Det er helt i orden. Kom igen, hvis du bliver sulten.","Er du blevet sulten? Vil du smage nu?","En bolle til mig? Tak! Giv bageren denne blomst.","Sikke en fin blomst! Du er en god ven.","Jeg har lavet en ny sang. Vil du høre den?","Dejligt! Syng den også for børnene i skolen.","Så spiller jeg lidt for mig selv.","Vil du høre min sang nu?","Sikke en god sang! Nu kan alle børnene den.","Kan børnene min sang? Så er jeg glad!","Min bog er blevet væk. Vil du hjælpe mig?","Tak! Jeg tror, den ligger på caféen.","Det er okay. Så leder jeg selv lidt.","Jeg leder stadig efter min bog. Vil du hjælpe?","Bogen? Ja, den lå under bordet. Værsgo!","Min bog! Vil du vide, hvad den handler om?","Den handler om en pilot, der finder nye venner. Ligesom dig!","Så gemmer jeg historien til en anden dag.","Min tallerken kan ikke flyve. Vil du hjælpe mig?","Tusind tak! Jeg mangler et tandhjul. Spørg på rådhuset.","Det gør ikke noget. Jeg prøver igen i morgen.","Tallerkenen driller stadig. Vil du hjælpe?","Et tandhjul? Jeg har brugt det som brevpresser. Tag det!","Nu passer det! Skal vi starte motoren?","Hør, den brummer! Nu kan den flyve igen.","Så venter vi lidt. Tak for hjælpen!"],
 "goal":["Giv blomsterhandleren stjernebollen.","Giv bageren blomsten.","Lær børnene i skolen sangen.","Fortæl musikeren, at børnene kan sangen.","Hent bogen på caféen.","Giv bibliotekaren bogen.","Hent et tandhjul på rådhuset.","Giv værkstedet tandhjulet."],
 "sign":["Her er bageriet.","Her er caféen.","Her er skolen.","Her er biblioteket.","Her er musikhuset.","Her er værkstedet.","Her er blomsterbutikken.","Her er rådhuset."]
}/*END LINES*/;

const CITY={built:false,root:null,walls:[],circles:[],houses:[],nodes:[],
  folk:[],parts:null,translator:false,device:null,saucers:null,jets:null,
  t:0,cool:0,bubble:null,devicePos:{x:-6.2,z:-23.5},spoke:0,site:"lys",builtSite:null};
const CITY_WALL_H=3.2, CITY_DOOR_H=2.45, CITY_DOOR_W=2.0;

/* Two qualities, chosen on the start page: "low" is the town as flat
 * colour, "high" adds grain to the surfaces, a low evening sun with real
 * shadows, smoke and fireflies. ?gfx=flot or ?gfx=enkel overrides. */
const GFX_KEY="guldplaneten.gfx";
let GFX="low";
(function(){
  try{GFX=localStorage.getItem(GFX_KEY)==="high"?"high":"low";}catch(e){}
  const m=/[?&]gfx=(\w+)/.exec(location.search);
  if(m)GFX=m[1]==="flot"||m[1]==="high"?"high":"low";
})();
function setGfx(k){
  if(k===GFX)return;
  GFX=k;try{localStorage.setItem(GFX_KEY,k);}catch(e){}
  if(CITY.built)location.reload();           /* the town is built once */
}
/* Two towns on the one planet. Only the one you are flying to is built. */
const CITY_SITES={
  lys:{name:"Lysby",heart:{x:0,z:-62},play:{x:0,z:-62,r:6.1},pearl:{x:-8.6,z:-69},
       about:"Torvet og springvandet"},
  so:{name:"Søby",heart:{x:9,z:-67},play:{x:-31,z:-25,r:4},pearl:{x:-4.8,z:-100.1},
      about:"Den hvide by ved søen"}
};
function citySite(){return CITY_SITES[CITY.site]||CITY_SITES.lys;}
(function(){const m=/[?&]by=(\w+)/.exec(location.search);if(m&&CITY_SITES[m[1]])setTimeout(()=>{CITY.site=m[1];},0);})();   /* ?by=so, for trying a town out */
/* What a surface is made of: 1 plaster, 2 wood, 3 roof tiles, 4 stone.
 * 0 lets cityPut guess from the shape and the colour. */
let CITY_KIND=0;
const CITY_TILE=[0,.4,1,.5,.7];

/* Flat where the town is, rolling green hills beyond it. */
function cityGroundH(x,z){
  const d=Math.hypot(x,z+60);
  if(d<150)return 0;
  const t=Math.min(1,(d-150)/280), e=t*t*(3-2*t);
  return e*(10+70*noiseC(x/240+3,z/240,4))+(noiseA(x/60,z/60,3)-.5)*5*e;
}

/* ---------- walls ---------- */
/* Everything solid has a height: a wall from the ground to the eaves, the
 * lintel over a door from head height up, a tower far taller than a jump.
 * "feet" is how high off the ground whoever asks is standing. */
function cityWall(x1,z1,x2,z2,lo,hi){
  CITY.walls.push({x1:x1,z1:z1,x2:x2,z2:z2,lo:lo||0,hi:hi===undefined?CITY_WALL_H:hi});
}
function cityRound(x,z,r,h){CITY.circles.push({x:x,z:z,r:r,hi:h===undefined?3.4:h});}
function citySolidAt(s,feet){return feet>=s.lo&&feet<s.hi-.3;}
/* Push a point out of anything solid. */
function cityResolve(p,rad,feet){
  if(!CITY.built)return;
  feet=feet||0;
  for(let it=0;it<3;it++){
    for(const s of CITY.walls){
      if(!citySolidAt(s,feet))continue;
      const dx=s.x2-s.x1, dz=s.z2-s.z1, L=dx*dx+dz*dz;
      const t=L?Math.max(0,Math.min(1,((p.x-s.x1)*dx+(p.z-s.z1)*dz)/L)):0;
      const ex=p.x-(s.x1+dx*t), ez=p.z-(s.z1+dz*t), d=Math.hypot(ex,ez);
      if(d<rad&&d>1e-5){p.x+=ex/d*(rad-d);p.z+=ez/d*(rad-d);}
    }
    for(const c of CITY.circles){
      if(feet>=c.hi-.3)continue;
      const ex=p.x-c.x, ez=p.z-c.z, d=Math.hypot(ex,ez), m=c.r+rad;
      if(d<m&&d>1e-5){p.x=c.x+ex/d*m;p.z=c.z+ez/d*m;}
    }
  }
}
/* How far along a straight line before it hits a wall: 1 means never. */
function cityClip(x0,z0,x1,z1,feet){
  let best=1;
  if(!CITY.built)return best;
  feet=feet||0;
  const rx=x1-x0, rz=z1-z0;
  for(const s of CITY.walls){
    if(!citySolidAt(s,feet))continue;
    const sx=s.x2-s.x1, sz=s.z2-s.z1, den=rx*sz-rz*sx;
    if(Math.abs(den)<1e-9)continue;
    const t=((s.x1-x0)*sz-(s.z1-z0)*sx)/den, u=((s.x1-x0)*rz-(s.z1-z0)*rx)/den;
    if(t>=0&&t<best&&u>=0&&u<=1)best=t;
  }
  return best;
}

/* Which house a point is in, and the height of what you would stand on
 * there: the floor if you came in by the door, the roof if you came down
 * from above. */
function cityHouseAt(x,z){
  for(const h of CITY.houses){
    const dx=x-h.x, dz=z-h.z;
    if(dx*dx+dz*dz>h.reach*h.reach)continue;
    if(h.round)return h;
    const c=Math.cos(h.ry), s=Math.sin(h.ry), lx=dx*c-dz*s, lz=dx*s+dz*c;
    if(Math.abs(lx)<=h.w/2&&Math.abs(lz)<=h.d/2)return h;
  }
  return null;
}
function cityRoofH(h,x,z){
  if(!h.round)return CITY_WALL_H+.4;
  const r=Math.hypot(x-h.x,z-h.z)/(h.R+.45);
  return CITY_WALL_H+h.R*.62*Math.sqrt(Math.max(0,1-r*r));
}
function cityFloor(x,z,feet){
  if(!CITY.built||feet<2.7)return 0;
  const h=cityHouseAt(x,z);
  return h?cityRoofH(h,x,z):0;
}
/* Where the player's head is, measured from the spot the game calls
 * "you". In a headset the two differ by however far you have stepped
 * across your own floor, and it is the head that must not go through a
 * wall. */
const _cyho={x:0,z:0};
function cityHeadOff(){
  const s=prikHead().world.pos, c=Math.cos(WALK.yaw), si=Math.sin(WALK.yaw);
  _cyho.x=s.x*c+s.z*si;_cyho.z=-s.x*si+s.z*c;
  return _cyho;
}
/* Once a frame on foot: nothing gets you through a wall - not the stick,
 * not a jump, not the jet pack, and not walking across your own room. */
function cityBody(){
  if(!CITY.built)return;
  const o=cityHeadOff(), p={x:WALK.pos.x+o.x,z:WALK.pos.z+o.z};
  const feet=WALK.pos.y-WALK.eye-cityGroundH(p.x,p.z);
  /* a step is checked against where you were; a deliberate move across
   * town (a hop to a marker, a new visit) is simply put right */
  const L=(CITY.last&&Math.hypot(p.x-CITY.last.x,p.z-CITY.last.z)<6)?CITY.last:null;
  if(L&&cityClip(L.x,L.z,p.x,p.z,feet)<1){p.x=L.x;p.z=L.z;}
  cityResolve(p,.3,feet);
  if(L&&cityClip(L.x,L.z,p.x,p.z,feet)<1){p.x=L.x;p.z=L.z;}
  WALK.pos.x=p.x-o.x;WALK.pos.z=p.z-o.z;
  CITY.last=CITY.last||{x:0,z:0};CITY.last.x=p.x;CITY.last.z=p.z;
  /* a ceiling over your head indoors */
  const h=feet<2.7?cityHouseAt(p.x,p.z):null;
  CITY.indoors=h;
  if(h){
    const top=h.round?2.4:1.7;
    if(feet>top){WALK.pos.y-=feet-top;if(WALK.vy>0)WALK.vy=0;}
    if(WALK.fly){WALK.fly=false;WALK.air=true;Audio_.jetStop();showMsg("Jetpacken slukker indenfor.",3);}
  }
  /* step off a roof and you drop, you are not put down */
  if(!WALK.air&&!WALK.fly&&feet>1.2&&cityFloor(p.x,p.z,feet)<feet-1){WALK.air=true;WALK.vy=0;}
}

/* ---------- the builder ---------- */
const CITY_GEO={};
function cityGeo(k){
  if(!CITY_GEO[k]){
    CITY_GEO[k]=
      k==="box"?new THREE.BoxGeometry(1,1,1):
      k==="quad"?new THREE.PlaneGeometry(1,1):
      k==="cyl"?new THREE.CylinderGeometry(1,1,1,14):
      k==="taper"?new THREE.CylinderGeometry(.6,1,1,14):
      k==="cone"?new THREE.ConeGeometry(1,1,14):
      k==="ball"?new THREE.SphereGeometry(1,14,10):
      k==="pea"?new THREE.SphereGeometry(1,7,5):
      k==="blob"?new THREE.SphereGeometry(1,10,7):
      k==="band"?new THREE.TorusGeometry(1,.03,4,28):
      k==="dome"?new THREE.SphereGeometry(1,24,7,0,Math.PI*2,0,Math.PI/2):
      k==="hoop"?new THREE.TorusGeometry(1,.09,5,14):
      k==="disc"?new THREE.CircleGeometry(1,32):
      k==="torus"?new THREE.TorusGeometry(1,.09,8,32):
      new THREE.TorusGeometry(1,.28,8,12);
  }
  return CITY_GEO[k];
}
const CITY_BUF={lit:null,flat:null,glow:null,lamp:null};
/* Lights that are switched on when evening comes: windows, street lamps,
 * the lamps in the rooms. They are told apart by their colour. */
const CITY_LAMPS={0xffd98a:1,0xffc060:1,0xfff0b8:1};
const _cycm=new THREE.Matrix4(),_cycq=new THREE.Quaternion(),_cycv=new THREE.Vector3(),
      _cycs=new THREE.Vector3(),_cyce=new THREE.Euler(),_cycc=new THREE.Color();
/* A frame is where a house stands and which way it faces. */
let _cyframe=new THREE.Matrix4();
function cityFrame(x,z,ry){_cyframe.makeRotationY(ry||0).setPosition(x,0,z);}
function cityNoFrame(){_cyframe.identity();}
function cityWorld(x,z,ry,lx,lz){
  return {x:x+lx*Math.cos(ry)+lz*Math.sin(ry), z:z-lx*Math.sin(ry)+lz*Math.cos(ry)};
}
/* put(bucket, shape, colour, position, size, rotation, inside-out) */
function cityPut(b,shape,hex,x,y,z,sx,sy,sz,rx,ry,rz,flip){
  if(shape==="ball"&&Math.max(sx,sy,sz)<.3)shape="pea";
  if(shape==="torus"&&Math.max(sx,sy)<1)shape="hoop";
  if(b==="glow"&&CITY_LAMPS[hex])b="lamp";
  const src=cityGeo(shape);
  const g=src.index?src.toNonIndexed():src.clone();
  _cyce.set(rx||0,ry||0,rz||0,"YXZ");
  _cycm.compose(_cycv.set(x,y,z),_cycq.setFromEuler(_cyce),_cycs.set(sx,sy,sz));
  _cycm.premultiply(_cyframe);
  const hi=GFX==="high"&&b!=="glow"&&b!=="lamp";
  let kind=0, lp=null, ln=null, uv=null;
  _cycc.setHex(hex);
  if(hi){
    kind=CITY_KIND;
    if(!kind){
      if(shape==="dome"&&b==="lit")kind=3;
      else if(_cycc.r>_cycc.g&&_cycc.g>_cycc.b&&_cycc.r-_cycc.b>.15&&_cycc.r<.75)kind=2;
    }
    if(kind){lp=g.attributes.position.array.slice();ln=g.attributes.normal.array.slice();uv=g.attributes.uv.array;}
  }
  g.applyMatrix4(_cycm);
  const p=g.attributes.position.array, n=g.attributes.normal.array, B=CITY_BUF[b];
  const flatShape=shape==="box"||shape==="quad"||shape==="disc", tile=CITY_TILE[kind];
  const round=Math.max(1,Math.round(6.283*Math.max(sx,sz)*tile)), ox=(x*.37+z*.61)%1;
  const order=flip?[0,2,1]:[0,1,2];
  for(let t=0;t<p.length;t+=9)for(const k of order){
    const i=t+k*3, ny=flip?-n[i+1]:n[i+1], nx=flip?-n[i]:n[i];
    B.p.push(p[i],p[i+1],p[i+2]);
    B.n.push(nx,ny,flip?-n[i+2]:n[i+2]);
    let s=1;
    if(b==="lit"&&ny<.5)s=.80+.22*Math.max(0,Math.min(1,p[i+1]/3.2));
    if(b==="flat")s=(0.80+0.14*ny+0.07*nx)*(0.80+0.20*Math.max(0,Math.min(1,p[i+1]/2.6)));
    B.c.push(s2l(Math.min(1,_cycc.r*s)),s2l(Math.min(1,_cycc.g*s)),s2l(Math.min(1,_cycc.b*s)));
    if(!hi)continue;
    if(!kind){B.d.push(0,0,0);continue;}
    /* where on the surface this corner is, in metres */
    let u,v;
    if(flatShape){
      const qx=lp[i]*sx, qy=lp[i+1]*sy, qz=lp[i+2]*sz, ax=Math.abs(ln[i]), ay=Math.abs(ln[i+1]);
      if(ay>.7){u=qx;v=qz;}else if(ax>.7){u=qz;v=qy;}else{u=qx;v=qy;}
      u=u*tile+ox;v=v*tile;
    }else{
      const j=i/3*2;
      u=uv[j]*round;v=uv[j+1]*sy*(shape==="dome"?1.5:1)*tile;
    }
    B.d.push(u,v,kind);
  }
  g.dispose();
}
/* Three things that make a model town look like a place: a soft shadow
 * where each thing meets the ground, a pool of light under each lamp and
 * window, and a glow round each light. One mesh apiece. */
const CITY_FX={shade:null,pool:null,halo:null};
let _cyrnd=mulberry32(4242);
function cityTint(hex,k){
  _cycc.setHex(hex).multiplyScalar(k);
  return (Math.min(255,_cycc.r*255)<<16)|(Math.min(255,_cycc.g*255)<<8)|Math.min(255,_cycc.b*255|0);
}
function cityVary(hex,a){return cityTint(hex,1-a+_cyrnd()*a*2);}
function cityFx(k,x,y,z,sx,sz,ry,hex,a,box){
  const B=CITY_FX[k], c=Math.cos(ry||0), s=Math.sin(ry||0), u0=box?.5:0;
  _cycc.setHex(hex);
  const C=[[-1,-1],[1,-1],[1,1],[-1,-1],[1,1],[-1,1]];
  for(const q of C){
    const lx=q[0]*sx/2, lz=q[1]*sz/2;
    _cycv.set(x+lx*c+lz*s,y,z-lx*s+lz*c).applyMatrix4(_cyframe);
    B.p.push(_cycv.x,_cycv.y,_cycv.z);
    B.u.push(u0+(q[0]+1)/4,(q[1]+1)/2);
    B.t.push(_cycc.r,_cycc.g,_cycc.b,a);
  }
}
function cityHalo(x,y,z,hex){
  _cycv.set(x,y,z).applyMatrix4(_cyframe);_cycc.setHex(hex).convertSRGBToLinear();
  CITY_FX.halo.p.push(_cycv.x,_cycv.y,_cycv.z);CITY_FX.halo.c.push(_cycc.r,_cycc.g,_cycc.b);
}
function cityFxBuild(){
  /* left half a round blot, right half a soft-edged square */
  const c=cvs(256,128), g=c.getContext("2d");
  const rg=g.createRadialGradient(64,64,0,64,64,64);
  rg.addColorStop(0,"rgba(255,255,255,1)");rg.addColorStop(.55,"rgba(255,255,255,.62)");
  rg.addColorStop(.82,"rgba(255,255,255,.16)");rg.addColorStop(1,"rgba(255,255,255,0)");
  g.fillStyle=rg;g.fillRect(0,0,128,128);
  g.save();g.beginPath();g.rect(128,0,128,128);g.clip();
  g.filter="blur(11px)";g.fillStyle="#fff";g.fillRect(128+24,24,80,80);g.restore();
  const t=tex(c);
  const mk=(k,blend)=>{
    const B=CITY_FX[k], geo=new THREE.BufferGeometry();
    geo.setAttribute("position",new THREE.Float32BufferAttribute(B.p,3));
    geo.setAttribute("uv",new THREE.Float32BufferAttribute(B.u,2));
    geo.setAttribute("tint",new THREE.Float32BufferAttribute(B.t,4));
    const m=new THREE.Mesh(geo,new THREE.ShaderMaterial({uniforms:{map:{value:t},uK:{value:1}},transparent:true,
      depthWrite:false,blending:blend,polygonOffset:true,polygonOffsetFactor:-2,polygonOffsetUnits:-2,
      vertexShader:"attribute vec4 tint;varying vec4 vT;varying vec2 vU;void main(){vT=tint;vU=uv;"+
        "gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}",
      fragmentShader:"uniform sampler2D map;uniform float uK;varying vec4 vT;varying vec2 vU;void main(){"+
        "gl_FragColor=vec4(vT.rgb,texture2D(map,vU).a*vT.a*uK);}"}));
    m.renderOrder=-5;m.frustumCulled=false;CITY.root.add(m);return m;
  };
  mk("shade",THREE.NormalBlending);CITY.pool=mk("pool",THREE.AdditiveBlending);
  const d=cvs(64,64), g2=d.getContext("2d"), r2=g2.createRadialGradient(32,32,0,32,32,32);
  r2.addColorStop(0,"rgba(255,255,255,.9)");r2.addColorStop(.25,"rgba(255,255,255,.34)");
  r2.addColorStop(.6,"rgba(255,255,255,.08)");r2.addColorStop(1,"rgba(255,255,255,0)");
  g2.fillStyle=r2;g2.fillRect(0,0,64,64);
  const H=CITY_FX.halo, hg=new THREE.BufferGeometry();
  hg.setAttribute("position",new THREE.Float32BufferAttribute(H.p,3));
  hg.setAttribute("color",new THREE.Float32BufferAttribute(H.c,3));
  const pts=new THREE.Points(hg,new THREE.PointsMaterial({map:tex(d),size:2.6,sizeAttenuation:true,
    vertexColors:true,transparent:true,depthWrite:false,blending:THREE.AdditiveBlending,toneMapped:false,fog:false}));
  pts.frustumCulled=false;pts.renderOrder=-4;CITY.root.add(pts);CITY.halo=pts;
  /* and one soft shadow for each of the townsfolk, moved with them */
  const sc=cvs(64,64), g3=sc.getContext("2d"), r3=g3.createRadialGradient(32,32,0,32,32,32);
  r3.addColorStop(0,"rgba(20,10,40,.62)");r3.addColorStop(.6,"rgba(20,10,40,.3)");r3.addColorStop(1,"rgba(20,10,40,0)");
  g3.fillStyle=r3;g3.fillRect(0,0,64,64);
  const fg=new THREE.PlaneGeometry(1,1);fg.rotateX(-Math.PI/2);
  CITY.shadows=new THREE.InstancedMesh(fg,new THREE.MeshBasicMaterial({map:tex(sc),transparent:true,
    depthWrite:false,toneMapped:false,polygonOffset:true,polygonOffsetFactor:-3,polygonOffsetUnits:-3}),CITY.folk.length);
  CITY.shadows.frustumCulled=false;CITY.shadows.renderOrder=-3;CITY.root.add(CITY.shadows);
}
/* ---------- grain: one small picture, four materials ---------- */
let CITY_GRAIN=null;
const CITY_GRAIN_ON={value:1};
/* The plain town, for when the frame rate matters more than the finish
 * (a race): no shadow-casting sun, no grain, no smoke or fireflies, and
 * the insides of the houses, which nobody on the track can see, are not
 * drawn at all. Costs one hitch each way, taken while the screen is dark. */
function cityLite(on){
  if(CITY.lite===on||!CITY.built)return;
  CITY.lite=on;
  CITY_GRAIN_ON.value=on?0:1;
  if(CITY.sun)CITY.sun.visible=!on;
  if(CITY.smoke)CITY.smoke.visible=!on;
  if(CITY.flies)CITY.flies.visible=!on;
  if(CITY.flat)CITY.flat.visible=!on;
  /* and the headset may blur the corners of the picture more */
  try{
    const L=renderer.xr.isPresenting&&renderer.xr.getSession().renderState.baseLayer;
    if(L&&"fixedFoveation" in L){
      if(on){CITY.fov=L.fixedFoveation;L.fixedFoveation=1;}
      else if(CITY.fov!==undefined&&CITY.fov!==null)L.fixedFoveation=CITY.fov;
    }
  }catch(e){}
}
function cityGrainTex(){
  if(CITY_GRAIN)return CITY_GRAIN;
  const N=256, D=new Uint8Array(N*N*4), R=mulberry32(77), H=new Float32Array(4096);
  for(let i=0;i<4096;i++)H[i]=R();
  /* value noise that repeats every "per" cells, so the picture tiles */
  const vn=(x,y,per,seed)=>{
    const xi=Math.floor(x), yi=Math.floor(y), fx=x-xi, fy=y-yi;
    const h=(a,b)=>H[(((a%per+per)%per)*57+((b%per+per)%per)*131+seed*17)&4095];
    const sx=fx*fx*(3-2*fx), sy=fy*fy*(3-2*fy);
    return (h(xi,yi)*(1-sx)+h(xi+1,yi)*sx)*(1-sy)+(h(xi,yi+1)*(1-sx)+h(xi+1,yi+1)*sx)*sy;
  };
  const c8=v=>Math.max(0,Math.min(255,Math.round(v*255)));
  for(let j=0;j<N;j++)for(let i=0;i<N;i++){
    const u=i/N, v=j/N, k=(j*N+i)*4;
    /* plaster: soft blotches and a fine tooth */
    D[k]=c8(.5+(vn(u*4,v*4,4,1)-.5)*.7+(vn(u*16,v*16,16,2)-.5)*.4+(vn(u*64,v*64,64,3)-.5)*.35);
    /* wood: four planks, each its own shade, grain running along them */
    const pl=Math.floor(v*4), pv=v*4-pl, sh=H[pl*7+3]*.3;
    let w=.42+sh+(vn(u*6+pl*3.1,pv*22,6,4+pl)-.5)*.5+(vn(u*2,pv*64,2,9)-.5)*.2;
    if(pv<.06||pv>.94)w=.06;
    if(Math.abs(u-H[pl*11+5])<.006)w=.1;                       /* where two boards meet end to end */
    D[k+1]=c8(w);
    /* roof tiles: six rows, every other row shifted half a tile */
    const row=Math.floor(v*6), fy=v*6-row, tx=u*6+(row%2)*.5, col=Math.floor(tx), fx=tx-col;
    let t=.78-.5*fy*fy+(H[(row*13+((col%6+6)%6)*29)&4095]-.5)*.26;
    const edge=Math.abs(fx-.5);
    if(edge>.46)t=.16;
    if(fy<.3&&edge>.34+fy*.4)t=.2;                           /* the lower corners cut off */
    if(fy>.93)t=.12;
    D[k+2]=c8(t);
    /* stone: speckle and a few pits */
    let s=.52+(vn(u*8,v*8,8,5)-.5)*.5+(vn(u*48,v*48,48,6)-.5)*.5;
    if(vn(u*24,v*24,24,7)>.86)s-=.3;
    D[k+3]=c8(s);
  }
  const t=new THREE.DataTexture(D,N,N,THREE.RGBAFormat);
  t.wrapS=t.wrapT=THREE.RepeatWrapping;t.generateMipmaps=true;
  t.minFilter=THREE.LinearMipmapLinearFilter;t.magFilter=THREE.LinearFilter;
  t.anisotropy=Math.min(4,renderer.capabilities.getMaxAnisotropy());t.needsUpdate=true;
  return CITY_GRAIN=t;
}
function cityGrain(mat){
  const tx=cityGrainTex();
  mat.onBeforeCompile=sh=>{
    sh.uniforms.uDet={value:tx};sh.uniforms.uGrain=CITY_GRAIN_ON;
    sh.vertexShader=sh.vertexShader
      .replace("#include <common>","#include <common>\nattribute vec3 detail;varying vec3 vDet;")
      .replace("#include <begin_vertex>","#include <begin_vertex>\nvDet=detail;");
    sh.fragmentShader=sh.fragmentShader
      .replace("#include <common>","#include <common>\nuniform sampler2D uDet;uniform float uGrain;varying vec3 vDet;")
      .replace("#include <color_fragment>","#include <color_fragment>\n"+
        "if(vDet.z>.5&&uGrain>.5){vec4 dt=texture2D(uDet,vDet.xy);float k=vDet.z;"+
        "float d=k<1.5?dt.r:(k<2.5?dt.g:(k<3.5?dt.b:dt.a));"+
        "float a=k<1.5?.22:(k<2.5?.62:(k<3.5?.72:.36));"+
        "diffuseColor.rgb*=1.-a*.5+a*d;}");
  };
}
function cityMerge(b,mat){
  const B=CITY_BUF[b], g=new THREE.BufferGeometry();
  g.setAttribute("position",new THREE.Float32BufferAttribute(B.p,3));
  g.setAttribute("normal",new THREE.Float32BufferAttribute(B.n,3));
  g.setAttribute("color",new THREE.Float32BufferAttribute(B.c,3));
  if(B.d.length){g.setAttribute("detail",new THREE.Float32BufferAttribute(B.d,3));cityGrain(mat);}
  g.computeBoundingSphere();
  const m=new THREE.Mesh(g,mat);CITY.root.add(m);return m;
}
function citySign(text,x,y,z,ry,w,col){
  const c=labelCanvas(text,{w:512,h:96,size:54,weight:600,bg:"#1b1440",
    border:col||"#ffd978",color:col||"#ffe7a8",glow:false});
  const m=new THREE.Mesh(new THREE.PlaneGeometry(w,w*96/512),
    new THREE.MeshBasicMaterial({map:tex(c),toneMapped:false}));
  const q=_cycv.set(x,y,z).applyMatrix4(_cyframe);
  m.position.copy(q);
  m.rotation.y=ry+new THREE.Euler().setFromRotationMatrix(_cyframe,"YXZ").y;
  CITY.root.add(m);return m;
}

/* A flat stretch of wall between two local points: one face out in the
 * sun, one face in, and optionally a window through it. */
function cityPanel(ax,az,bx,bz,outHex,inHex,y0,y1,win){
  const mx=(ax+bx)/2, mz=(az+bz)/2, len=Math.hypot(bx-ax,bz-az);
  let nx=(bz-az)/len, nz=-(bx-ax)/len;
  if(nx*mx+nz*mz<0){nx=-nx;nz=-nz;}            // outwards from the middle
  const ry=Math.atan2(nx,nz), h=y1-y0, ym=(y0+y1)/2;
  CITY_KIND=1;
  cityPut("lit","quad",outHex,mx+nx*.11,ym,mz+nz*.11,len+.14,h,1,0,ry,0);
  cityPut("flat","quad",inHex,mx-nx*.11,ym,mz-nz*.11,len,h,1,0,ry+Math.PI,0);
  CITY_KIND=0;
  if(win){
    /* a proper window: frame, glazing bars, a sill, shutters outside and
     * curtains inside, and now and then a box of flowers */
    const ww=Math.min(1.1,len*.6), tx=nz, tz=-nx, fr=0xfbf1dc, n=CITY_WIN++;
    const O=(d,u,v)=>[mx+nx*d+tx*u,v,mz+nz*d+tz*u];
    const box=(b,hex,d,u,v,w,hh,t)=>{const q=O(d,u,v);cityPut(b,"box",hex,q[0],q[1],q[2],w,hh,t,0,ry,0);};
    let q=O(.13,0,1.75);cityPut("glow","quad",0xffd98a,q[0],q[1],q[2],ww,.85,1,0,ry,0);
    q=O(.135,0,1.52);cityPut("glow","quad",0xffc060,q[0],q[1],q[2],ww,.36,1,0,ry,0);
    box("lit",fr,.15,0,2.21,ww+.16,.08,.07);box("lit",fr,.15,0,1.30,ww+.16,.08,.07);
    for(const s of [-1,1])box("lit",fr,.15,s*(ww/2+.04),1.75,.08,.99,.07);
    box("lit",fr,.145,0,1.75,.05,.85,.05);box("lit",fr,.145,0,1.82,ww,.05,.05);
    box("lit",0xe8dcc0,.2,0,1.24,ww+.3,.07,.2);
    for(const s of [-1,1]){
      box("lit",CITY_TRIM,.14,s*(ww/2+.31),1.75,.4,.99,.04);
      box("lit",cityTint(CITY_TRIM,1.2),.165,s*(ww/2+.31),1.75,.3,.86,.015);
    }
    if(n%3===0){
      box("lit",0x8a5a3c,.3,0,1.12,ww+.1,.18,.2);
      for(let k=0;k<5;k++){const f=O(.3,-ww/2+.12+k*(ww-.24)/4,1.27+(k%2)*.05);
        cityPut("glow","ball",[0xff7ab8,0xffe070,0xff9a5a,0xd08aff][(n+k)%4],f[0],f[1],f[2],.08,.08,.08);
        cityPut("lit","ball",0x3f9a6a,f[0],f[1]-.07,f[2],.09,.06,.09);}
    }
    cityFx("pool",mx+nx*1.3,.085,mz+nz*1.3,2.0,2.6,ry,0xffb060,.2);
    q=O(-.13,0,1.75);cityPut("glow","quad",0x86a8ff,q[0],q[1],q[2],ww,.85,1,0,ry+Math.PI,0);
    box("flat",0xfff0d0,-.14,0,1.75,.05,.85,.03);box("flat",0xfff0d0,-.14,0,1.82,ww,.05,.03);
    box("flat",0xfff0d0,-.15,0,2.22,ww+.14,.08,.06);
    box("flat",0xfff0d0,-.17,0,1.29,ww+.2,.08,.16);
    box("flat",0x8a5a3c,-.19,0,2.3,ww+.5,.04,.04);
    for(const s of [-1,1])for(let k=0;k<2;k++)
      box("flat",cityTint(CITY_CURTAIN,k?1.14:1),-.19,s*(ww/2-.02-k*.1),1.76,.1,1.04,.03);
  }
}
let CITY_WIN=0, CITY_TRIM=0x5b3f8c, CITY_CURTAIN=0xe86f8f;
function cityDoorFrame(zd,trim){
  const hw=CITY_DOOR_W/2;
  for(const s of [-1,1]){
    cityPut("lit","box",0xf4e3b0,s*(hw+.1),CITY_DOOR_H/2,zd,.22,CITY_DOOR_H,.42);
    cityPut("glow","box",trim,s*(hw+.1),CITY_DOOR_H/2,zd+.23,.07,CITY_DOOR_H,.04);
  }
  cityPut("lit","box",0xf4e3b0,0,CITY_DOOR_H+.1,zd,CITY_DOOR_W+.42,.22,.42);
  cityPut("glow","box",trim,0,CITY_DOOR_H+.1,zd+.23,CITY_DOOR_W+.3,.07,.04);
  cityPut("lit","box",0xb8a6d8,0,.04,zd+.7,CITY_DOOR_W+.6,.08,1.2);
  cityPut("lit","box",0x8a5a3c,0,.09,zd+.75,1.5,.03,.8);              // doormat
  /* the door itself, standing open against the wall */
  const th=1.83, dx=Math.cos(th), dz=Math.sin(th), W=CITY_DOOR_W-.12, hx=-hw, hz=zd+.24;
  const L=(u,o)=>[hx+dx*u-dz*o,hz+dz*u+dx*o];
  let q=L(W/2,0);cityPut("lit","box",CITY_TRIM,q[0],1.2,q[1],W,2.36,.07,0,-th,0);
  for(const o of [-.045,.045])for(const y of [.72,1.72]){
    q=L(W/2,o);cityPut("lit","box",cityTint(CITY_TRIM,1.25),q[0],y,q[1],W-.36,y<1?.9:.84,.02,0,-th,0);
  }
  for(const o of [-.08,.08]){q=L(W-.16,o);cityPut("glow","ball",0xffd978,q[0],1.12,q[1],.05,.05,.05);}
  for(const y of [.4,2.0]){q=L(.02,0);cityPut("lit","cyl",0xffd978,q[0],y,q[1],.035,.2,.035);}
  cityFx("pool",0,.1,zd+1.7,3.0,4.2,0,0xffc070,.3);
  cityFx("shade",hx+dx*W/2,.095,hz+dz*W/2,.9,W+.5,0,0x140a28,.4,true);
  CITY_DOORLEAF=[hx,hz,hx+dx*W,hz+dz*W];
}
let CITY_DOORLEAF=null;

/* ---------- what is in the rooms ----------
 * All in house coordinates, door towards +z. The strip from the door to
 * the middle of the room is left empty, so you and they can walk in. */
function cityLamp(y){
  cityPut("flat","cyl",0x6a5a8a,0,y+.35,0,.02,.7,.02);
  cityPut("glow","ball",0xfff0b8,0,y,0,.22,.18,.22);
  cityPut("flat","cone",0xe86f8f,0,y+.14,0,.42,.22,.42);
  cityFx("pool",0,.11,0,6.5,6.5,0,0xffd890,.22);
}
function citySolid(h,lx,lz,r){const q=cityWorld(h.x,h.z,h.ry,lx,lz);cityRound(q.x,q.z,r);}
function cityBed(h,x,z,col){
  cityPut("flat","box",0x8a5a3c,x,.25,z,1.1,.3,1.9);
  cityPut("flat","box",col,x,.45,z+.2,1.12,.16,1.4);
  cityPut("flat","ball",0xfff8ee,x,.5,z-.68,.38,.14,.24);
  cityPut("flat","box",0x8a5a3c,x,.62,z-.98,1.15,.75,.1);
  cityPut("flat","box",0x8a5a3c,x,.38,z+.93,1.15,.36,.08);
  cityPut("flat","box",cityTint(col,1.25),x,.54,z-.28,1.14,.05,.3);          // the sheet turned down
  for(const sx of [-1,1])for(const sz of [-1,1])cityPut("flat","box",0x6a4428,x+sx*.5,.06,z+sz*.88,.1,.12,.1);
  cityFx("shade",x,.1,z,1.9,2.7,0,0x140a28,.5,true);
  citySolid(h,x,z,.8);
}
function cityTable(h,x,z,col){
  cityPut("flat","cyl",0x8a5a3c,x,.3,z,.08,.6,.08);
  cityPut("flat","cyl",0x8a5a3c,x,.03,z,.34,.06,.34);
  cityPut("flat","cyl",col,x,.63,z,.62,.08,.62);
  cityPut("flat","cyl",0xfff4e0,x,.675,z,.46,.01,.46);                          // a cloth
  cityFx("shade",x,.1,z,2.9,1.9,0,0x140a28,.45);
  for(const s of [-1,1]){
    cityPut("flat","cyl",0x5cc8b8,x+s*.92,.42,z,.24,.06,.24);
    for(let k=0;k<3;k++)cityPut("flat","box",0x8a5a3c,x+s*.92+Math.cos(k*2.1)*.17,.2,z+Math.sin(k*2.1)*.17,.05,.4,.05);
    cityPut("flat","box",0x5cc8b8,x+s*1.14,.72,z,.05,.5,.42);
    cityPut("flat","box",0x8a5a3c,x+s*1.14,.5,z,.04,.14,.3);
    cityPut("flat","cyl",0xfff4e0,x+s*.25,.73,z+s*.12,.09,.13,.09);
  }
  cityPut("glow","ball",0xffb45e,x,.76,z-.12,.09,.09,.09);
  citySolid(h,x,z,.7);
}
function cityShelf(h,x,z,ry,books){
  const c=Math.cos(ry), s=Math.sin(ry);
  cityPut("flat","box",0x7a4c34,x,1.05,z,1.7,2.1,.3,0,ry,0);
  const cols=[0xe0566a,0x4fb0e0,0xf0c04a,0x7ad07a,0xb482f5,0xff9a5a];
  for(let r=0;r<4;r++){
    cityPut("flat","box",0xc89870,x+s*.18,.32+r*.48,z+c*.18,1.62,.05,.1,0,ry,0);
    for(let i=0;i<9;i++){
      const u=-.72+i*.18, hh=books?.3+((i*7+r*3)%4)*.03:.18;
      cityPut("flat",books?"box":"ball",cols[(i+r*2)%6],x+c*u+s*.19,.36+r*.48+hh/2,z-s*u+c*.19,
        books?.13:.08,books?hh:.09,books?.08:.08,0,ry,0);
    }
  }
  const q=[x+s*.3,z+c*.3];
  cityFx("shade",q[0],.1,q[1],2.2,1.1,ry,0x140a28,.45,true);
  citySolid(h,x,z,.75);
}
function cityPot(x,y,z,col){
  cityPut("flat","taper",0xc06a48,x,y+.18,z,.24,.36,.24,Math.PI,0,0);
  cityPut("flat","ball",0x4aa878,x,y+.45,z,.22,.18,.22);
  for(let i=0;i<5;i++){
    const a=i*1.26;
    cityPut("glow","ball",col,x+Math.cos(a)*.17,y+.6+(i%2)*.08,z+Math.sin(a)*.17,.08,.08,.08);
  }
}
function cityFurnish(h){
  const bx=h.w/2-.85, bz=-(h.d/2-.95);        // as far back and out as is safe
  const R=h.round?h.R:0;
  const back=h.round?-(R-1.25):bz, side=h.round?R*.60:bx-.1;
  cityLamp(2.75);
  cityPut("flat","disc",h.rug,0,.075,-.2,h.round?R*.55:1.9,h.round?R*.55:1.5,1,-Math.PI/2,0,0);
  cityPut("flat","disc",0xfff0c8,0,.085,-.2,h.round?R*.28:.9,h.round?R*.28:.7,1,-Math.PI/2,0,0);
  switch(h.type){
    case "home":
      cityBed(h,-side,-.9,h.rug);cityTable(h,side*.95,-.6,0xf0c878);
      cityShelf(h,0,back-.05,0,false);cityPot(side*.8,0,h.round?R*.45:1.6,0xff7ab8);
      break;
    case "baker":
      cityPut("flat","box",0x8a5a3c,0,.45,back+.75,2.6,.9,.6);
      cityPut("flat","box",0xfff0d8,0,.93,back+.75,2.75,.08,.72);
      for(let i=0;i<6;i++)cityPut("flat","ball",i%2?0xd9963f:0xc47a2c,-1+i*.4,1.08,back+.75,.17,.12,.24);
      cityPut("flat","dome",0x9a5a5a,-side,.6,-.8,.9,1.0,.9);
      cityPut("flat","cyl",0x6a4a4a,-side,.3,-.8,.95,.6,.95);
      cityPut("glow","ball",0xff8a2a,-side+.6,.8,-.45,.28,.24,.28);
      citySolid(h,-side,-.8,1.0);for(const u of [-.8,0,.8])citySolid(h,u,back+.75,.45);
      cityShelf(h,side,-.8,-Math.PI/2,false);
      break;
    case "cafe":
      cityTable(h,-side*.85,-.9,0x9ad8ff);cityTable(h,side*.85,-.9,0xff9ac0);
      cityPut("flat","box",0x4a8a8a,0,.5,back+.5,2.4,1.0,.55);
      for(let i=0;i<5;i++)cityPut("glow","cyl",[0x7affd0,0xff8ad0,0xffd860][i%3],-.8+i*.4,1.18,back+.5,.08,.32,.08);
      for(const u of [-.7,0,.7])citySolid(h,u,back+.5,.42);
      break;
    case "school":
      for(let r=0;r<2;r++)for(const u of [-1,1]){
        const x=u*(side*.62), z=-.5-r*1.3+.5;
        cityPut("flat","box",0xf0b060,x,.55,z,1.0,.08,.6);
        cityPut("flat","box",0x7a4c34,x,.27,z,.1,.52,.1);
        cityPut("flat","cyl",0x5cc8b8,x,.2,z+.55,.2,.4,.2);
        citySolid(h,x,z,.45);
      }
      cityPut("flat","box",0x1f4a44,0,1.7,-h.d/2+.22,3.2,1.5,.08);
      for(let i=0;i<4;i++){
        cityPut("glow","torus",0xfff4d0,-1.1+i*.72,1.9,-h.d/2+.29,.17+.04*(i%2),.17+.04*(i%2),.2);
        cityPut("glow","ball",[0xffd860,0x7ad8ff,0xff8a6a,0x9affb0][i],-1.1+i*.72,1.45,-h.d/2+.29,.09,.09,.04);
      }
      break;
    case "library":
      cityShelf(h,-1.6,bz-.55,0,true);cityShelf(h,1.6,bz-.55,0,true);cityShelf(h,0,bz-.55,0,true);
      cityShelf(h,-bx-.45,-.6,Math.PI/2,true);cityShelf(h,bx+.45,-.6,-Math.PI/2,true);
      cityTable(h,side*.55,.2,0xd0a070);
      break;
    case "music":
      for(let i=0;i<3;i++){
        const x=-side+i*.15, z=-1.3+i*.75;
        cityPut("flat","cyl",[0xe0566a,0x4fb0e0,0xf0c04a][i],x,.3,z,.34-i*.04,.6,.34-i*.04);
        cityPut("flat","cyl",0xfff4e0,x,.62,z,.35-i*.04,.05,.35-i*.04);
        citySolid(h,x,z,.4);
      }
      cityPut("flat","cone",0xf0c04a,side,1.1,-.8,.55,1.0,.55,0,0,2.2);
      cityPut("flat","cyl",0xc89030,side+.25,.55,-.8,.07,1.1,.07);
      for(let i=0;i<7;i++)cityPut("glow","box",0xfff0a8,-.45+i*.15,1.0,back,.02,1.0+i*.09,.02);
      cityPut("flat","torus",0xc89030,0,1.1,back,.75,.85,1);
      citySolid(h,side,-.8,.6);citySolid(h,0,back,.7);
      break;
    case "workshop":
      cityPut("flat","box",0x7a5a44,0,.45,back+.55,2.4,.9,.7);
      for(let i=0;i<4;i++)cityPut("flat","ring",i%2?0xc9d0dc:0xf0b04a,-.8+i*.55,1.05,back+.55,.18,.18,.3,Math.PI/2,0,0);
      for(let i=0;i<5;i++)cityPut("flat","ring",0x9aa4b8,-1.1+i*.55,1.8+(i%2)*.25,back-.1,.22,.22,.3);
      cityPut("flat","ball",0xb8c4d8,side*.75,.55,-.7,.85,.2,.85);
      cityPut("glow","dome",0x7ad8ff,side*.75,.66,-.7,.38,.32,.38);
      cityPut("flat","cyl",0x6a7080,side*.75,.2,-.7,.2,.4,.2);
      citySolid(h,side*.75,-.7,.9);for(const u of [-.75,0,.75])citySolid(h,u,back+.55,.42);
      break;
    case "flower":
      for(let i=0;i<4;i++){
        cityPot(-side-.1,0,-1.4+i*.7,[0xff7ab8,0xb482f5,0x7affd0,0xffd860][i]);
        cityPot(side+.1,0,-1.4+i*.7,[0x7ad8ff,0xff8a6a,0xfff07a,0xd07aff][i]);
        citySolid(h,-side-.1,-1.4+i*.7,.35);citySolid(h,side+.1,-1.4+i*.7,.35);
      }
      for(let i=0;i<5;i++)cityPot(-1.2+i*.6,0,back+.2,[0xff7ab8,0xffd860,0x7affd0][i%3]);
      break;
    case "mayor":
      cityPut("flat","box",0x8a3a5a,0,.45,-2.4,2.6,.9,.9);
      cityPut("flat","box",0xffd978,0,.93,-2.4,2.8,.08,1.0);
      cityPut("glow","ball",0x9affd8,.8,1.15,-2.4,.18,.18,.18);
      cityPut("flat","box",0xc03a5a,0,1.1,bz,1.4,2.2,.3);
      cityPut("glow","ball",0xffe070,0,2.4,bz,.22,.22,.22);
      for(const s of [-1,1]){
        cityPut("flat","box",0x4a2a8a,s*3.4,1.8,-h.d/2+.2,1.3,2.4,.08);
        cityPut("glow","torus",0xffe070,s*3.4,2.1,-h.d/2+.28,.4,.4,.3);
        cityShelf(h,s*(bx+.45),-1.0,-s*Math.PI/2,true);
        cityPot(s*3.0,0,h.d/2-1.0,0xffd860);
      }
      for(const u of [-.9,0,.9])citySolid(h,u,-2.4,.55);
      break;
  }
}

/* ---------- houses ---------- */
function cityHouse(o){
  const h=Object.assign({round:true,R:4.4,w:9,d:8,wall:0xf2d9a0,inner:0xffe6c4,
    roof:0x7a54b8,floor:0xb98a62,rug:0x4fb0c8,trim:0x6affd8,type:"home",name:null},o);
  h.ry=Math.atan2(h.face[0],h.face[1]);
  if(!o.inner)h.inner={home:0xffe2c0,baker:0xffd2a8,cafe:0xc4ecdf,school:0xfff0b8,library:0xd8d4f6,
    music:0xf4d2ee,workshop:0xd6e6cc,flower:0xdcf2c8,mayor:0xf8e0c8}[h.type];
  if(h.type==="home")h.inner=[0xffe2c0,0xffd6dc,0xd4ecf6,0xe4f2cc,0xead8f8][CITY.houses.length%5];
  cityFrame(h.x,h.z,h.ry);
  CITY_TRIM=cityTint(h.roof,.9);CITY_CURTAIN=h.rug;
  const wall=(ax,az,bx,bz,lo,hi)=>{
    const a=cityWorld(h.x,h.z,h.ry,ax,az), b=cityWorld(h.x,h.z,h.ry,bx,bz);
    cityWall(a.x,a.z,b.x,b.z,lo,hi);
  };
  const hw=CITY_DOOR_W/2;
  let zd;
  if(h.round){
    const R=h.R, th=Math.asin((hw+.12)/R), N=18, span=Math.PI*2-th*2;
    zd=R*Math.cos(th);
    for(let i=0;i<N;i++){
      const a=th+span*i/N, b=th+span*(i+1)/N;
      const ax=R*Math.sin(a), az=R*Math.cos(a), bx=R*Math.sin(b), bz=R*Math.cos(b);
      cityPanel(ax,az,bx,bz,cityVary(h.wall,.025),h.inner,0,CITY_WALL_H,i%3===1);
      wall(ax,az,bx,bz);
      /* a painted foot and a glowing band under the roof */
      const m=(a+b)/2, l=Math.hypot(bx-ax,bz-az);
      cityPut("lit","box",h.roof,(R+.16)*Math.sin(m),.25,(R+.16)*Math.cos(m),l+.1,.5,.12,0,m,0);
      cityPut("glow","box",h.trim,(R+.17)*Math.sin(m),2.92,(R+.17)*Math.cos(m),l+.05,.09,.06,0,m,0);
    }
    cityPanel(-hw-.12,zd,hw+.12,zd,h.wall,h.inner,CITY_DOOR_H,CITY_WALL_H,false);
    cityPut("lit","dome",h.roof,0,CITY_WALL_H,0,R+.45,R*.62,R+.45);
    cityPut("flat","dome",0xf0d8f0,0,CITY_WALL_H-.01,0,R+.08,R*.55,R+.08,0,0,0,true);
    cityPut("lit","torus",0xf4e3b0,0,CITY_WALL_H,0,R+.4,R+.4,1.6,Math.PI/2,0,0);
    cityPut("flat","disc",h.floor,0,.06,0,R,R,1,-Math.PI/2,0,0);
    const top=CITY_WALL_H+R*.62;
    cityPut("lit","cyl",0xf4e3b0,0,top+.5,0,.09,1.0,.09);
    cityPut("glow","ball",h.trim,0,top+1.2,0,.3,.3,.3);
    cityPut("lit","torus",0xffd978,0,top+1.2,0,.55,.55,.6,1.25,0,0);
    cityHalo(0,top+1.2,0,h.trim);
    /* seams in the roof, a chimney on the homes, and its shadow on the ground */
    for(const f of [.5,1.0]){
      const rr=(R+.47)*Math.cos(f);
      cityPut("lit","band",cityTint(h.roof,.72),0,CITY_WALL_H+R*.62*Math.sin(f),0,rr,rr,1.6,Math.PI/2,0,0);
    }
    if(h.type==="home"||h.type==="baker"||h.type==="cafe"){
      const cx=-R*.5, cz=-R*.42, cy=CITY_WALL_H+R*.62*Math.sqrt(1-(cx*cx+cz*cz)/((R+.45)*(R+.45)));
      cityPut("lit","cyl",0xe8d8c0,cx,cy+.75,cz,.3,1.3,.3);
      cityPut("lit","cyl",cityTint(h.roof,.8),cx,cy+1.34,cz,.38,.12,.38);
      cityPut("lit","cyl",0x2a2030,cx,cy+1.41,cz,.24,.02,.24);
      const cw=cityWorld(h.x,h.z,h.ry,cx,cz);CITY.chimneys.push({x:cw.x,y:cy+1.45,z:cw.z});
    }
    cityFx("shade",0,.052,0,2*R+3.4,2*R+3.4,0,0x140a28,.62);
    h.front=R;h.reach=R;
  }else{
    const x=h.w/2, z=h.d/2;
    zd=z;
    const run=(ax,az,bx,bz,windows)=>{
      const L=Math.hypot(bx-ax,bz-az), n=Math.max(1,Math.round(L/1.8));
      for(let i=0;i<n;i++){
        const px=ax+(bx-ax)*i/n, pz=az+(bz-az)*i/n, qx=ax+(bx-ax)*(i+1)/n, qz=az+(bz-az)*(i+1)/n;
        cityPanel(px,pz,qx,qz,cityVary(h.wall,.025),h.inner,0,CITY_WALL_H,windows&&i%2===(n>2?1:0));
      }
      wall(ax,az,bx,bz);
    };
    run(-x,-z,x,-z,h.type!=="school"&&h.type!=="library"&&h.type!=="mayor");
    run(-x,-z,-x,z,h.type!=="library");
    run(x,-z,x,z,h.type!=="library");
    run(-x,z,-hw-.12,z,true);
    run(hw+.12,z,x,z,true);
    cityPanel(-hw-.12,z,hw+.12,z,h.wall,h.inner,CITY_DOOR_H,CITY_WALL_H,false);
    for(const sx of [-1,1])for(const sz of [-1,1]){
      cityPut("lit","cyl",0xf4e3b0,sx*x,CITY_WALL_H/2+.1,sz*z,.3,CITY_WALL_H+.2,.3);
      cityPut("glow","ball",h.trim,sx*x,CITY_WALL_H+.45,sz*z,.24,.24,.24);
    }
    CITY_KIND=3;cityPut("lit","box",h.roof,0,CITY_WALL_H+.2,0,h.w+.7,.4,h.d+.7);CITY_KIND=0;
    cityPut("flat","quad",0xf0d8f0,0,CITY_WALL_H-.01,0,h.w,h.d,1,Math.PI/2,0,0);
    for(let u=-x+1.5;u<x-1;u+=2.4)cityPut("flat","box",0xa87850,u,CITY_WALL_H-.12,0,.22,.2,h.d-.2);
    for(const s of [-1,1])cityPut("glow","box",0xffe2a0,0,CITY_WALL_H-.14,s*(z-.18),h.w-.5,.05,.05);
    cityPut("lit","dome",h.roof,0,CITY_WALL_H+.4,0,h.w*.36,h.w*.24,h.d*.36);
    cityPut("glow","ball",h.trim,0,CITY_WALL_H+.45+h.w*.24,0,.3,.3,.3);
    cityPut("glow","box",h.trim,0,CITY_WALL_H+.02,z+.37,h.w+.6,.09,.04);
    cityPut("flat","quad",h.floor,0,.06,0,h.w,h.d,1,-Math.PI/2,0,0);
    for(let i=1;i<h.w/1.2;i++)cityPut("flat","quad",0x9a6e4c,-x+i*1.2,.065,0,.04,h.d,1,-Math.PI/2,0,0);
    cityHalo(0,CITY_WALL_H+.45+h.w*.24,0,h.trim);
    cityPut("lit","box",cityTint(h.roof,.78),0,CITY_WALL_H+.07,0,h.w+.9,.08,h.d+.9);   // the eaves
    cityFx("shade",0,.052,0,h.w+4.4,h.d+4.4,0,0x140a28,.62,true);
    h.front=z;h.reach=Math.hypot(x,z);
  }
  cityDoorFrame(zd,h.trim);
  /* over the door is wall too, from head height up; and the open door is
   * a thing you walk round */
  wall(-hw-.12,zd,hw+.12,zd,.9,CITY_WALL_H);
  wall(CITY_DOORLEAF[0],CITY_DOORLEAF[1],CITY_DOORLEAF[2],CITY_DOORLEAF[3],0,CITY_DOOR_H);
  if(h.name){
    cityPut("lit","box",0x3a2a66,0,CITY_DOOR_H+.55,zd+.2,2.5,.55,.14);
    citySign(h.name,0,CITY_DOOR_H+.55,zd+.29,0,2.4);
  }
  cityFurnish(h);
  cityNoFrame();
  CITY.houses.push(h);
  return h;
}

/* ---------- streets and street furniture ---------- */
function cityFlat(shape,hex,x,y,z,sx,sz,ry){
  cityPut("lit",shape,hex,x,y,z,sx,sz,1,-Math.PI/2,ry||0,0);
}
function cityLampPost(x,z){
  cityPut("lit","taper",0x5b3f8c,x,1.5,z,.13,3.0,.13);
  cityPut("lit","torus",0xffd978,x,3.0,z,.28,.28,1,Math.PI/2,0,0);
  cityPut("glow","ball",0xfff0b8,x,3.22,z,.27,.27,.27);
  cityPut("lit","taper",0x4a3278,x,.2,z,.26,.4,.26);
  cityPut("lit","cyl",0xffd978,x,.42,z,.2,.05,.2);
  cityPut("lit","cone",0x4a3278,x,3.58,z,.36,.22,.36);
  for(let k=0;k<4;k++)cityPut("lit","box",0x4a3278,x+Math.cos(k*1.57)*.27,3.22,z+Math.sin(k*1.57)*.27,.025,.5,.025);
  cityFlat("disc",0xd8c8f0,x,.05,z,.55,.55);
  cityFx("shade",x,.07,z,1.5,1.5,0,0x140a28,.6);
  cityFx("pool",x,.09,z,9,9,0,0xffcf80,.26);
  cityHalo(x,3.22,z,0xffd890);
  cityRound(x,z,.2,3.8);
}
function cityTree(x,z,s,col){
  CITY_KIND=2;
  cityPut("lit","taper",0x8a6a9a,x,1.1*s,z,.22*s,2.2*s,.22*s);
  cityPut("lit","cone",0x7a5a8a,x,.22*s,z,.42*s,.5*s,.42*s);                   // roots
  CITY_KIND=1;
  cityPut("lit","blob",cityTint(col,.62),x,2.35*s,z,1.0*s,.5*s,1.0*s);          // the shaded underside
  cityPut("lit","blob",col,x,2.75*s,z,1.15*s,1.0*s,1.15*s);
  cityPut("lit","blob",cityTint(col,1.1),x+.7*s,2.25*s,z+.2*s,.62*s,.55*s,.62*s);
  cityPut("lit","blob",cityTint(col,.9),x-.55*s,2.3*s,z-.4*s,.66*s,.6*s,.66*s);
  cityPut("lit","blob",cityTint(col,1.18),x+.15*s,3.3*s,z-.2*s,.7*s,.55*s,.7*s);
  cityPut("lit","blob",cityTint(col,.96),x-.2*s,2.5*s,z+.75*s,.55*s,.5*s,.55*s);
  CITY_KIND=0;
  cityFlat("disc",0x3a6a54,x,.035,z,.9*s,.9*s);                                  // a bed of earth
  cityFx("shade",x,.07,z,4.2*s,4.2*s,0,0x140a28,.55);
  for(let i=0;i<5;i++)cityPut("glow","ball",0xffe58a,x+Math.cos(i*1.9)*1.05*s,2.55*s+(i%3)*.3*s,z+Math.sin(i*1.9)*1.05*s,.09,.09,.09);
  cityRound(x,z,.25*s,3.6*s);
}
function cityBench(x,z,ry){
  cityFrame(x,z,ry);
  for(const u of [-.17,0,.17])cityPut("lit","box",0x5cc8b8,0,.44,u,1.6,.05,.14);       // slats
  for(const v of [.66,.86])cityPut("lit","box",0x5cc8b8,0,v,-.26,1.6,.14,.05,-.15,0,0);
  for(const s of [-1,1]){
    cityPut("lit","box",0x5b3f8c,s*.7,.21,0,.07,.42,.5);
    cityPut("lit","box",0x5b3f8c,s*.7,.7,-.27,.07,.6,.07,-.15,0,0);
    cityPut("lit","box",0x5b3f8c,s*.7,.62,-.02,.08,.05,.5);                        // arm rest
  }
  cityFx("shade",0,.07,0,2.3,1.2,0,0x140a28,.55,true);
  cityNoFrame();
  for(const s of [-.5,.5]){const q=cityWorld(x,z,ry,s,0);cityRound(q.x,q.z,.35);}
}
function cityStall(x,z,ry,a){
  cityFrame(x,z,ry);
  cityPut("lit","box",0x9a6a48,0,.5,0,2.4,1.0,.8);
  for(const s of [-1,1])cityPut("lit","cyl",0xf4e3b0,s*1.15,1.4,-.3,.06,2.8,.06);
  for(let i=0;i<6;i++)cityPut("lit","box",i%2?a:0xfff4e4,-1.1+i*.44,2.75,.1,.45,.08,1.5,.22,0,0);
  for(let i=0;i<8;i++)cityPut("glow","ball",[0xffb45e,0xff7ab8,0x9affb0,0xffe070][i%4],-.95+i*.27,1.12,.08*(i%3),.13,.13,.13);
  cityPut("lit","box",0xf4e3b0,0,1.03,0,2.5,.06,.9);
  for(const u of [-.8,0,.8])cityPut("lit","box",0x7a5238,u,.5,.41,.05,.9,.02);
  cityFx("shade",0,.07,.1,3.4,2.6,0,0x140a28,.55,true);
  cityNoFrame();
  for(const s of [-.8,0,.8]){const q=cityWorld(x,z,ry,s,0);cityRound(q.x,q.z,.5);}
}
/* Little flags on a string between two points. */
function cityBunting(ax,az,bx,bz,y){
  const n=18, ry=Math.atan2(bx-ax,bz-az)+Math.PI/2;
  const cols=[0xff6a8a,0xffd860,0x6ae0c0,0x8ab0ff,0xd08aff];
  for(let i=0;i<=n;i++){
    const u=i/n, x=ax+(bx-ax)*u, z=az+(bz-az)*u, sag=Math.sin(u*Math.PI)*.45;
    cityPut("glow","cone",cols[i%5],x,y-sag-.13,z,.1,.22,.02,Math.PI,ry,0);
    if(i<n){ /* the string itself, one short piece to the next flag */
      const v=(i+1)/n, x2=ax+(bx-ax)*v, z2=az+(bz-az)*v, y2=y-Math.sin(v*Math.PI)*.45;
      const len=Math.hypot(x2-x,z2-z), rise=y2-(y-sag);
      cityPut("flat","box",0xf4e3b0,(x+x2)/2,(y-sag+y2)/2,(z+z2)/2,Math.hypot(len,rise),.018,.018,0,
        Math.atan2(-(z2-z),x2-x),Math.atan2(rise,len));
    }
  }
}
function cityStreets(){
  const pave=0x9d8cc4, edge=0xe8dcb0, stone=0xc8b8e4;
  CITY_KIND=4;
  cityPad();
  /* laid stone by stone, no two quite the same colour, with a kerb */
  const street=(x,z,w,d)=>{
    cityFlat("quad",cityTint(pave,.62),x,.02,z,w,d);
    const nx=Math.round(w/1.4), nz=Math.round(d/1.4), tw=w/nx, td=d/nz;
    for(let i=0;i<nx;i++)for(let j=0;j<nz;j++)
      cityFlat("quad",cityVary(pave,.06),x-w/2+(i+.5)*tw+((j%2)&&w>d?0:0),.03,z-d/2+(j+.5)*td,tw-.07,td-.07);
    if(w<d)for(const s of [-1,1])cityPut("lit","box",edge,x+s*(w/2+.14),.06,z,.28,.12,d);
    else for(const s of [-1,1])cityPut("lit","box",edge,x,.06,z+s*(d/2+.14),w,.12,.28);
  };
  street(0,-33,7,26);                     // the avenue from the pad
  for(const s of [-1,1])street(s*39.2,-62,46.2,7);   // the cross street, either side of the plaza
  street(0,-97.6,7,38.8);                 // up to the town hall
  cityFlat("disc",edge,0,.035,-62,17,17);
  cityFlat("disc",cityTint(stone,.66),0,.04,-62,16.4,16.4);
  cityFlat("disc",stone,0,.055,-62,8.05,8.05);
  for(const h of CITY.houses){
    const a=cityWorld(h.x,h.z,h.ry,0,h.front+2.6);
    cityPut("lit","quad",stone,a.x,.048,a.z,2.2,4.6,1,-Math.PI/2,h.ry,0);
  }
  /* the plaza is laid in rings of stone */
  for(let ring=0;ring<4;ring++){
    const r0=8.1+ring*2.05, n=20+ring*6;
    for(let i=0;i<n;i++){
      const a=(i+(ring%2)*.5)/n*Math.PI*2, rm=r0+1.0;
      cityPut("lit","quad",cityVary(ring%2?pave:stone,.05),Math.sin(a)*rm,.055,-62+Math.cos(a)*rm,
        rm*2*Math.PI/n-.08,1.95,1,-Math.PI/2,a,0);
    }
  }
}
function cityDecor(){
  cityGate();
  /* fountain with a golden villager on top */
  cityPut("lit","cyl",0xf4e3b0,0,.32,-62,4.3,.55,4.3);
  cityPut("lit","torus",0xf4e3b0,0,.62,-62,4.2,4.2,3,Math.PI/2,0,0);
  cityFlat("disc",0x54c8e8,0,.64,-62,3.95,3.95);
  cityPut("glow","torus",0xaaf4ff,0,.66,-62,2.7,2.7,.25,Math.PI/2,0,0);
  cityPut("lit","taper",0xc8b8e4,0,1.5,-62,.8,2.0,.8);
  cityPut("lit","cyl",0xf4e3b0,0,2.55,-62,1.5,.2,1.5);
  cityPut("lit","ball",0xf0c050,0,3.4,-62,.75,.75,.75);
  cityPut("lit","ball",0xf0c050,0,4.45,-61.9,.42,.42,.42);
  for(const s of [-1,1]){
    cityPut("glow","ball",0xfff6e0,s*.17,4.52,-61.52,.13,.13,.08);
    cityPut("lit","ball",0x6327b4,s*.17,4.52,-61.44,.065,.065,.04);
  }
  cityFx("shade",0,.08,-62,11.6,11.6,0,0x140a28,.5);
  cityFx("pool",0,.67,-62,7,7,0,0x80e8ff,.2);
  cityRound(0,-62,4.55,1.2);
  /* lamps, set between the front paths */
  for(const s of [-1,1]){
    for(const z of [-28.5,-38.2])cityLampPost(s*4.4,z);
    for(const x of [20,33.5,46.5,60]){cityLampPost(s*x,-57.6);cityLampPost(s*x,-66.4);}
    for(const z of [-82,-96.5,-110])cityLampPost(s*4.4,z);
  }
  for(let i=0;i<8;i++){
    const a=(i+.5)/8*Math.PI*2;
    cityLampPost(Math.sin(a)*15,-62+Math.cos(a)*15);
    if(i%2===0)cityBench(Math.sin(a)*13.4,-62+Math.cos(a)*13.4,a+Math.PI);
  }
  cityStall(-10.2,-54.5,.75,0xe0566a);cityStall(10.2,-54.5,-.75,0x4fb0e0);
  cityStall(-10.2,-69.5,2.4,0xf0a030);cityStall(10.2,-69.5,-2.4,0x7ac060);
  const leaf=[0x3fc0a8,0xe878b8,0x8a7ae8,0x58b8e8,0xf0a060];
  const trees=[[-20,-29],[20,-29],[-24,-38],[24,-38],[-33.5,-45],[33.5,-45],[-46.5,-45],[46.5,-45],
    [-33.5,-79],[33.5,-79],[-46.5,-79],[46.5,-79],[-20,-82],[20,-82],[-24,-96],[24,-96],
    [-27,-16],[27,-16],[-30,0],[30,0],[-26,16],[26,16],[-63,-45],[63,-45],[-63,-79],[63,-79],
    [-22,-113],[22,-113],[-38,-100],[38,-100],[-40,-24],[40,-24]];
  trees.forEach((t,i)=>cityTree(t[0],t[1],1+((i*7)%5)*.12,leaf[i%5]));
  cityBunting(-7,-33,7,-33,4.3);cityBunting(-9,-43,9,-43,4.3);
  for(const x of [-33.5,-20,20,33.5,46.5])cityBunting(x,-57.6,x,-66.4,3.9);
  cityBunting(-6,-90,6,-90,4.0);cityBunting(-6,-103,6,-103,4.0);
  /* the great tower behind the town hall */
  cityPut("lit","taper",0xf2d9a0,0,13,-140,6.5,26,6.5);
  cityPut("lit","taper",0xc9a8e8,0,31,-140,3.6,12,3.6);
  for(const y of [7,13,19,25,31])cityPut("glow","torus",0x6affd8,0,y,-140,6.6-y*.11,6.6-y*.11,2,Math.PI/2,0,0);
  cityPut("lit","ball",0xf0c050,0,39,-140,3.2,3.2,3.2);
  cityPut("lit","torus",0xffd978,0,39,-140,5.4,5.4,3,1.2,0,.25);
  cityPut("glow","ball",0xfff0b8,0,44,-140,.8,.8,.8);
  cityFx("shade",0,.07,-140,20,20,0,0x140a28,.6);
  cityRound(0,-140,6.6,45);
}

/* ---------- the plan ---------- */
function cityPlan(){
  if(CITY.site==="so"){cityPlanSo();return;}
  const H=(o)=>cityHouse(o);
  const E=[1,0],W=[-1,0],S=[0,1],N=[0,-1];
  H({x:-11,z:-33,face:E,type:"baker",name:"BAGERI",wall:0xf6c8a0,roof:0xc0587a,rug:0xf0a030});
  H({x:11,z:-33,face:W,type:"cafe",name:"CAFÉ",wall:0x9ad8d0,roof:0x3a8aa8,rug:0xe878b8});
  H({x:-14,z:-43,face:E,wall:0xf2d9a0,roof:0x4a9a78,R:4.0});
  H({x:14,z:-43,face:W,wall:0xf0b8c8,roof:0x7a54b8,R:4.0,rug:0x7ac060});
  H({x:-27,z:-51,face:N,round:false,type:"school",name:"SKOLE",wall:0xffd890,roof:0xc0587a,rug:0x8ab0ff});
  H({x:27,z:-51,face:N,round:false,type:"library",name:"BIBLIOTEK",wall:0xb8c8f0,roof:0x4a3c98,rug:0xc0587a});
  H({x:-27,z:-73,face:S,type:"music",name:"MUSIK",wall:0xd8b8f0,roof:0xd08a40,R:4.8,rug:0xe0566a});
  H({x:27,z:-73,face:S,type:"workshop",name:"VÆRKSTED",wall:0xc8d8b0,roof:0x3a6a88,R:4.8,rug:0xd0a030});
  H({x:-40,z:-51,face:N,wall:0xa8e0c0,roof:0x7a54b8});
  H({x:40,z:-51,face:N,wall:0xf2d9a0,roof:0xd08a40,rug:0x8a7ae8});
  H({x:-40,z:-73,face:S,wall:0xf6c8a0,roof:0x3a8aa8,rug:0x7ac060,R:4.1});
  H({x:40,z:-73,face:S,wall:0x9ad0e8,roof:0xc0587a,rug:0xf0a030,R:4.1});
  H({x:-53,z:-51,face:N,type:"flower",name:"BLOMSTER",wall:0xc8f0b8,roof:0xe878a8,rug:0x4a9a78});
  H({x:53,z:-51,face:N,wall:0xd8b8f0,roof:0x4a9a78});
  H({x:-53,z:-73,face:S,wall:0xf0b8b0,roof:0x4a3c98});
  H({x:53,z:-73,face:S,wall:0xf2d9a0,roof:0x7a54b8,rug:0xe878b8});
  H({x:-12,z:-90,face:E,wall:0xb8e0e8,roof:0xd08a40});
  H({x:12,z:-90,face:W,wall:0xf6d0a0,roof:0x3a8aa8,rug:0xc0587a});
  H({x:-12,z:-103,face:E,wall:0xe8c0e0,roof:0x4a9a78,R:4.2});
  H({x:12,z:-103,face:W,wall:0xc0e8b8,roof:0x7a54b8,R:4.2});
  H({x:0,z:-124,face:S,round:false,w:15,d:11,type:"mayor",name:"RÅDHUS",wall:0xfbeac0,roof:0x9a3a6a,rug:0x9a2a4a,trim:0xffd860,floor:0xd8c0e8});
  cityStreets();CITY_KIND=0;
  cityDecor();
  ridesStatic();
  cityBackdrop(2718,[0xf2d9a0,0xc9a8e8,0x9ad0d8,0xf0b8b0,0xb8e0b0],[0x7a54b8,0xc0587a,0x3a8aa8,0xd08a40,0x4a9a78],-66);
}
function cityPad(){
  /* the landing pad: rings, spokes and lamps */
  cityFlat("disc",0xf4e3b0,0,.045,0,21,21);
  cityFlat("disc",0x4a3c78,0,.05,0,20.2,20.2);
  cityFlat("disc",0x6a58a0,0,.055,0,13,13);
  cityPut("glow","torus",0x6affd8,0,.1,0,13,13,.6,Math.PI/2,0,0);
  cityPut("glow","torus",0xffd978,0,.1,0,20.4,20.4,.9,Math.PI/2,0,0);
  cityFlat("disc",0xf4e3b0,0,.06,0,3,3);
  cityFlat("disc",0x4a3c78,0,.062,0,2.3,2.3);
  cityFlat("disc",0xffd978,0,.064,0,1.0,1.0);
  for(let i=0;i<8;i++){
    const a=i/8*Math.PI*2;
    cityPut("lit","quad",0xf4e3b0,Math.sin(a)*8,.066,Math.cos(a)*8,.5,7,1,-Math.PI/2,a,0);
  }
  for(let i=0;i<16;i++){
    const a=(i+.5)/16*Math.PI*2, x=Math.sin(a)*21.6, z=Math.cos(a)*21.6;
    cityPut("lit","cyl",0x5b3f8c,x,.35,z,.22,.7,.22);
    cityPut("glow","ball",i%2?0x6affd8:0xff8ad0,x,.82,z,.2,.2,.2);
    cityHalo(x,.82,z,i%2?0x6affd8:0xff8ad0);
    cityFx("pool",x,.09,z,3.4,3.4,0,i%2?0x40d8b0:0xe060a8,.3);
    cityRound(x,z,.22,1);
  }
}
function cityGate(){
  /* the gate */
  for(const s of [-1,1]){
    cityPut("lit","taper",0xf2d9a0,s*4.6,2.6,-25.5,.55,5.2,.55);
    cityPut("glow","ball",0x6affd8,s*4.6,5.6,-25.5,.45,.45,.45);
    cityPut("lit","cyl",0xe8d8b0,s*4.6,.25,-25.5,.75,.5,.75);
    for(const y of [1.6,3.4])cityPut("lit","band",0xffd978,s*4.6,y,-25.5,.55-.04*y,.55-.04*y,4,Math.PI/2,0,0);
    cityHalo(s*4.6,5.6,-25.5,0x6affd8);
    cityFx("shade",s*4.6,.07,-25.5,2.6,2.6,0,0x140a28,.6);
    cityRound(s*4.6,-25.5,.6,5.5);
  }
  cityPut("lit","box",0x3a2a66,0,4.55,-25.5,9.2,1.05,.35);
  cityPut("glow","box",0xffd978,0,5.12,-25.5,9.2,.1,.4);
  citySign("VELKOMMEN TIL "+citySite().name.toUpperCase(),0,4.55,-25.3,0,8.2);
  citySign("PÅ GENSYN",0,4.55,-25.7,Math.PI,4.6);
}
function cityBackdrop(seed,walls,roofs,cz){
  /* and the rest of the city round about */
  const r=mulberry32(seed);
  for(let i=0;i<64;i++){
    const a=i/64*Math.PI*2+(r()-.5)*.06, rad=88+r()*48;
    const x=Math.sin(a)*rad, z=cz+Math.cos(a)*rad;
    if(Math.hypot(x,z)<52||(Math.abs(x)<14&&z<-105))continue;   // keep the pad's sky open
    if(CITY.site==="so"?coasterArea(x,z):raceArea(x,z))continue;  // and room for the ride
    const w=2.5+r()*3.5, hh=5+r()*15, c=walls[(r()*5)|0], rc=roofs[(r()*5)|0];
    cityPut("lit","taper",c,x,hh/2,z,w,hh,w);
    if(r()<.55)cityPut("lit","dome",rc,x,hh,z,w*.72,w*.62,w*.72);
    else cityPut("lit","cone",rc,x,hh+w*.7,z,w*.85,w*1.4,w*.85);
    cityPut("glow","ball",0x6affd8,x,hh+w*1.45,z,.35,.35,.35);
    const face=Math.atan2(-x,cz-z);
    for(let y=2;y<hh-1.5;y+=2.6)for(let k=-1;k<=1;k++){
      const b=face+k*.55, rr=w*(1-.4*y/hh)+.04;
      if(r()<.72)cityPut("glow","quad",0xffd98a,x+Math.sin(b)*rr,y,z+Math.cos(b)*rr,.6,.9,1,0,b,0);
    }
    cityFx("shade",x,.07,z,w*3.2,w*3.2,0,0x140a28,.6);
    cityRound(x,z,w,hh+w);
  }
}
/* Paving laid in rings round a point, as on a plaza or a quay. */
function cityRingPave(cx,cz,r0,rings,step,colA,colB){
  for(let ring=0;ring<rings;ring++){
    const rm=r0+(ring+.5)*step, n=Math.round(rm*2*Math.PI/2.9);
    for(let i=0;i<n;i++){
      const a=(i+(ring%2)*.5)/n*Math.PI*2;
      cityPut("lit","quad",cityVary(ring%2?colA:colB,.05),cx+Math.sin(a)*rm,.055,cz+Math.cos(a)*rm,
        rm*2*Math.PI/n-.08,step-.1,1,-Math.PI/2,a,0);
    }
  }
}
function cityRoad(x,z,w,d,pave,edge){
  cityFlat("quad",cityTint(pave,.62),x,.02,z,w,d);
  const nx=Math.round(w/1.4), nz=Math.round(d/1.4), tw=w/nx, td=d/nz;
  for(let i=0;i<nx;i++)for(let j=0;j<nz;j++)
    cityFlat("quad",cityVary(pave,.06),x-w/2+(i+.5)*tw,.03,z-d/2+(j+.5)*td,tw-.07,td-.07);
  for(const s of [-1,1])cityPut("lit","box",edge,x+s*(w/2+.14),.06,z,.28,.12,d);
}

/* ===================================================================
 * SØBY, the second town: white houses with blue roofs in a ring round a
 * lake, a lighthouse on an island in the middle. Same houses, same
 * people, another place.
 * =================================================================== */
const CITY_SO={x:0,z:-76};
function cityPlanSo(){
  const C=CITY_SO, D=Math.PI/180;
  const W=[0xfaf3e6,0xf6ead8,0xfde6dc,0xeef4f6,0xfff6d8], Rf=[0x2f6fd0,0x2a8fc8,0x1f4fa8,0x30a8a0,0x3a7fe0];
  let i=0;
  const H=(deg,r,o)=>{
    i++;
    cityHouse(Object.assign({x:C.x+Math.sin(deg*D)*r,z:C.z+Math.cos(deg*D)*r,
      face:[-Math.sin(deg*D),-Math.cos(deg*D)],wall:W[i%5],roof:Rf[(i*3)%5],trim:0xffd978},o||{}));
  };
  H(30,35,{type:"baker",name:"BAGERI",roof:0xe86a5a,rug:0xf0a030});
  H(330,35,{type:"cafe",name:"CAFÉ",roof:0xe86a5a,rug:0xe878b8});
  H(60,35,{R:4.0,rug:0x7ac060});
  H(300,35,{R:4.0});
  H(90,36,{round:false,type:"school",name:"SKOLE",rug:0x8ab0ff});
  H(270,36,{round:false,type:"library",name:"BIBLIOTEK",rug:0xc0587a});
  H(150,35,{type:"music",name:"MUSIK",R:4.8,rug:0xe0566a});
  H(210,35,{type:"workshop",name:"VÆRKSTED",R:4.8,rug:0xd0a030});
  H(120,35,{rug:0xf0a030});
  H(240,35,{rug:0x8a7ae8});
  H(45,52,{type:"flower",name:"BLOMSTER",roof:0x30a8a0,rug:0x4a9a78});
  H(315,52,{rug:0xe878b8});
  H(135,52,{});
  H(225,52,{rug:0x7ac060});
  H(180,40,{round:false,w:15,d:11,type:"mayor",name:"RÅDHUS",roof:0xe86a5a,rug:0x1f4fa8,trim:0xffd860,floor:0xe8d8c0});
  /* ---- ground: avenue, quay, lake ---- */
  const pave=0xe8cfa0, edge=0xfff2d6, stone=0xf2e2c0;
  CITY_KIND=4;
  cityRoad(0,-35.2,7,29.6,pave,edge);
  cityFlat("disc",edge,C.x,.035,C.z,26.5,26.5);
  cityFlat("disc",cityTint(stone,.66),C.x,.04,C.z,26.2,26.2);
  cityRingPave(C.x,C.z,20.7,3,1.8,pave,stone);
  for(const h of CITY.houses){
    const a=cityWorld(h.x,h.z,h.ry,0,h.front+2.6);
    cityPut("lit","quad",stone,a.x,.048,a.z,2.2,4.6,1,-Math.PI/2,h.ry,0);
  }
  cityPad();
  CITY_KIND=0;
  cityFlat("disc",0x2e9fd0,C.x,.06,C.z,20.6,20.6);                      // the lake
  cityFlat("disc",0x3ab4e0,C.x-3,.065,C.z+2,12,12);
  for(let k=0;k<44;k++){                                                 // the quay wall
    const a=k/44*Math.PI*2;
    cityPut("lit","box",edge,C.x+Math.sin(a)*20.75,.2,C.z+Math.cos(a)*20.75,3.02,.4,.4,0,a,0);
  }
  cityRound(C.x,C.z,20.6,14);
  const r=mulberry32(909);
  for(let k=0;k<26;k++){                                                 // lily pads and glints
    const a=r()*6.28, d=6+r()*13, x=C.x+Math.sin(a)*d, z=C.z+Math.cos(a)*d;
    if(k%2)cityFlat("disc",0x4ab878,x,.075,z,.35+r()*.3,.35+r()*.3);
    else cityPut("glow","ball",0xd8f6ff,x,.09,z,.07,.02,.07);
    if(k%6===1)cityPut("glow","ball",0xff9ad0,x,.14,z,.1,.08,.1);
  }
  /* the island and its lighthouse */
  cityFlat("disc",0xf2e2c0,C.x,.12,C.z,4.4,4.4);
  cityPut("lit","cyl",0xe8d8b0,C.x,.3,C.z,2.9,.5,2.9);
  cityPut("lit","taper",0xfaf6ee,C.x,6.5,C.z,2.3,12,2.3);
  for(const y of [3.4,8.2])cityPut("lit","cyl",0xe04a4a,C.x,y,C.z,2.3-y*.077+.03,1.5,2.3-y*.077+.03);
  cityPut("lit","cyl",0x2a3a5a,C.x,12.6,C.z,2.0,.25,2.0);
  cityPut("glow","cyl",0xfff0b8,C.x,13.6,C.z,1.05,1.7,1.05);
  for(let k=0;k<6;k++)cityPut("lit","box",0x2a3a5a,C.x+Math.sin(k*1.047)*1.08,13.6,C.z+Math.cos(k*1.047)*1.08,.08,1.7,.08);
  cityPut("lit","cone",0xe04a4a,C.x,15.2,C.z,1.6,1.5,1.6);
  cityPut("glow","ball",0xfff0b8,C.x,16.2,C.z,.25,.25,.25);
  cityHalo(C.x,13.6,C.z,0xfff0b8);cityHalo(C.x+.5,13.8,C.z,0xffe090);cityHalo(C.x-.5,13.4,C.z,0xffe090);
  cityFx("pool",C.x,.1,C.z,30,30,0,0xfff0b8,.16);
  cityFx("shade",C.x,.13,C.z,8,8,0,0x140a28,.5);
  /* boats */
  [[70,12,0xe04a4a],[200,13,0xfaf6ee],[300,9,0x2f6fd0]].forEach(b=>{
    const a=b[0]*D, x=C.x+Math.sin(a)*b[1], z=C.z+Math.cos(a)*b[1], ry=a+1.2;
    cityFrame(x,z,ry);
    cityPut("lit","box",b[2],0,.28,0,2.3,.4,.9);
    cityPut("lit","cone",b[2],1.5,.28,0,.45,.7,.2,0,0,-Math.PI/2);
    cityPut("lit","box",0x8a5a3c,0,.5,0,2.1,.05,.7);
    cityPut("lit","cyl",0x8a5a3c,.1,1.6,0,.04,2.3,.04);
    cityPut("lit","cone",0xfff8ee,-.38,1.75,0,.95,1.9,.03,0,0,0);
    cityPut("glow","cone",0xffd860,.1,2.85,0,.14,.2,.02,0,0,-Math.PI/2);
    cityFx("shade",0,.08,0,3.4,1.8,0,0x0a2848,.4,true);
    cityNoFrame();
  });
  /* a spout out in the water, where Lysby has its fountain */
  const F=citySite().heart;
  cityPut("lit","cyl",0xe8d8b0,F.x,.35,F.z,1.0,.6,1.0);
  cityPut("lit","taper",0xfaf6ee,F.x,1.5,F.z,.5,1.8,.5);
  /* ---- street furniture ---- */
  cityGate();
  for(const s of [-1,1])for(const z of [-28.5,-38.2])cityLampPost(s*4.4,z);
  for(let k=0;k<16;k++){
    const a=(k+.5)/16*Math.PI*2;
    cityLampPost(C.x+Math.sin(a)*27.2,C.z+Math.cos(a)*27.2);
    if(k%2===1)cityBench(C.x+Math.sin(a)*22.0,C.z+Math.cos(a)*22.0,a+Math.PI);
  }
  cityStall(-9,-43.5,1.0,0xe0566a);cityStall(9,-43.5,-1.0,0x2f6fd0);
  const leaf=[0xf0a060,0xe878b8,0x3fc0a8,0xffd060,0x58b8e8];
  const trees=[[-27,-16],[27,-16],[-30,0],[30,0],[-26,16],[26,16],[-40,-24],[40,-24]];
  for(const deg of [15,75,105,165,195,255,285,345])trees.push([C.x+Math.sin(deg*D)*46,C.z+Math.cos(deg*D)*46]);
  for(const deg of [0,90,180,270])trees.push([C.x+Math.sin(deg*D)*61,C.z+Math.cos(deg*D)*61]);
  trees.forEach((t,k)=>cityTree(t[0],t[1],1+((k*7)%5)*.12,leaf[k%5]));
  cityBunting(-7,-33,7,-33,4.3);cityBunting(-9,-41,9,-41,4.3);
  /* a maypole on the green, for the children to run round */
  const P=citySite().play;
  cityPut("lit","taper",0xfaf6ee,P.x,2.6,P.z,.16,5.2,.16);
  cityPut("glow","ball",0xffd860,P.x,5.35,P.z,.28,.28,.28);cityHalo(P.x,5.35,P.z,0xffd860);
  for(const y of [1.2,2.4,3.6])cityPut("lit","cyl",0xe04a4a,P.x,y,P.z,.14,.5,.14);
  cityBunting(P.x-5,P.z,P.x+5,P.z,4.9);cityBunting(P.x,P.z-5,P.x,P.z+5,4.9);
  cityFlat("disc",0xf2e2c0,P.x,.04,P.z,5.2,5.2);cityFlat("disc",0x6ab888,P.x,.045,P.z,3.2,3.2);
  cityRound(P.x,P.z,.3,5);
  ridesStatic();
  cityBackdrop(1618,[0xfaf3e6,0xf6ead8,0xfde6dc,0xeef4f6,0xfff6d8],[0x2f6fd0,0x2a8fc8,0x1f4fa8,0xe86a5a,0x30a8a0],C.z);
}
function cityGraphSo(){
  const n=cityNode, C=CITY_SO;
  const gate=n(0,-24), a1=n(0,-33), a2=n(0,-43), ring=[];
  for(let k=0;k<16;k++){const a=k/16*Math.PI*2;ring.push(n(C.x+Math.sin(a)*24.6,C.z+Math.cos(a)*24.6));}
  for(let k=0;k<16;k++)cityLink(ring[k],ring[(k+1)%16]);
  cityLink(gate,a1);cityLink(a1,a2);cityLink(a2,ring[0]);
  cityGraphHouses();
}

/* ---------- where the townsfolk may walk ---------- */
function cityNode(x,z){CITY.nodes.push({x:x,z:z,to:[]});return CITY.nodes.length-1;}
function cityLink(a,b){CITY.nodes[a].to.push(b);CITY.nodes[b].to.push(a);}
function cityGraphHouses(){
  const n=cityNode, chain=a=>{for(let i=1;i<a.length;i++)cityLink(a[i-1],a[i]);};
  const streets=CITY.nodes.length;
  CITY.houses.forEach(h=>{
    let best=0,bd=1e9;
    const q=cityWorld(h.x,h.z,h.ry,0,h.front+2.2);
    for(let i=0;i<streets;i++){
      const d=Math.hypot(CITY.nodes[i].x-q.x,CITY.nodes[i].z-q.z);
      if(d<bd){bd=d;best=i;}
    }
    const p=cityWorld(h.x,h.z,h.ry,0,h.front-1.3), m=cityWorld(h.x,h.z,h.ry,0,.2);
    const out=n(q.x,q.z), ins=n(p.x,p.z), mid=n(m.x,m.z);
    chain([best,out,ins,mid]);
    h.mid=mid;
  });
}
function cityGraph(){
  if(CITY.site==="so"){cityGraphSo();return;}
  const n=cityNode, chain=a=>{for(let i=1;i<a.length;i++)cityLink(a[i-1],a[i]);};
  const gate=n(0,-24), a1=n(0,-33), a2=n(0,-43);
  const ring=[];
  for(let i=0;i<8;i++){const a=i/8*Math.PI*2;ring.push(n(Math.sin(a)*8.2,-62+Math.cos(a)*8.2));}
  for(let i=0;i<8;i++)cityLink(ring[i],ring[(i+1)%8]);
  chain([gate,a1,a2,ring[0]]);
  const we=[ring[6],n(-20,-62),n(-27,-62),n(-40,-62),n(-53,-62)];chain(we);
  const ea=[ring[2],n(20,-62),n(27,-62),n(40,-62),n(53,-62)];chain(ea);
  const no=[ring[4],n(0,-80),n(0,-90),n(0,-103),n(0,-114)];chain(no);
  cityGraphHouses();
}

/* ---------- the townsfolk ----------
 * The same golden snowmen as on Guldplaneten, with hats. */
function cityFolk(){
  const r=mulberry32(5150), F=CITY.folk;
  const add=o=>{
    F.push(Object.assign({yaw:r()*Math.PI*2,sc:.9+r()*.3,speed:0,think:r()*3,talk:0,
      blink:1+r()*5,blinkT:0,lean:0,line:(r()*9)|0,hat:(r()*4)|0,
      col:(r()*ALIEN_TINT.length)|0,path:null,prev:-1,hop:0},o));
  };
  /* someone at home in every house */
  CITY.houses.forEach((h,i)=>{
    /* a step to one side, so whoever comes in can see the room */
    const side=(i%2?1:-1)*(h.type==="mayor"?1.4:.95);
    const p=cityWorld(h.x,h.z,h.ry,side+(r()-.5)*.3,h.type==="mayor"?-1.1:-.5);
    add({mode:"home",role:h.type,x:p.x,z:p.z,ax:p.x,az:p.z,house:i,
      yaw:Math.atan2(-Math.sin(h.ry),-Math.cos(h.ry)),sc:h.type==="mayor"?1.3:.95+r()*.2,
      hat:h.type==="mayor"?3:(h.type==="baker"?1:(r()*4)|0)});
  });
  /* out in the streets */
  for(let i=0;i<18;i++){
    let k=(i*5+3)%CITY.nodes.length;
    const N=CITY.nodes[k];
    add({mode:"walk",role:"walker",x:N.x,z:N.z,node:k,goal:k});
  }
  /* one to meet you at the gate, and children round the fountain */
  add({mode:"post",role:"hello",x:2.6,z:-23.2,ax:2.6,az:-23.2,yaw:Math.PI,sc:1.1,hat:3});
  for(let i=0;i<5;i++)add({mode:"play",role:"child",x:citySite().play.x,z:citySite().play.z,a:i*1.256,sc:.55+r()*.1,hat:2});
  const n=F.length;
  const gold=new THREE.MeshStandardMaterial({color:0xffffff,roughness:.44,metalness:.3,
    emissive:0x3a2806,vertexColors:true});
  const white=g=>{const a=new Float32Array(g.attributes.position.count*3);a.fill(1);
    g.setAttribute("color",new THREE.BufferAttribute(a,3));return g;};
  const mk=(geo,mat,count)=>{const m=new THREE.InstancedMesh(geo,mat,count||n);
    m.frustumCulled=false;CITY.root.add(m);return m;};
  const eye=new THREE.MeshBasicMaterial({color:0xf6eedd});
  const pup=new THREE.MeshBasicMaterial({color:0x5a1faa});
  const hatMat=new THREE.MeshLambertMaterial({color:0xffffff,vertexColors:true});
  CITY.parts={
    body:mk(white(new THREE.SphereGeometry(1,20,14)),gold),
    head:mk(white(new THREE.SphereGeometry(1,18,12)),gold),
    eyeL:mk(new THREE.CircleGeometry(1,12),eye),eyeR:mk(new THREE.CircleGeometry(1,12),eye),
    pupL:mk(new THREE.CircleGeometry(1,10),pup),pupR:mk(new THREE.CircleGeometry(1,10),pup),
    scarf:mk(white(new THREE.TorusGeometry(1,.26,8,18)),hatMat),
    hats:[mk(white(new THREE.ConeGeometry(.75,1.3,14)),hatMat),
          mk(white(new THREE.CylinderGeometry(.75,.55,.85,14)),hatMat),
          mk(white(new THREE.SphereGeometry(.28,10,8)),hatMat),
          mk(white(new THREE.CylinderGeometry(.55,.6,1.1,14)),hatMat)]
  };
  const hatCol=[0xe0566a,0xfff4e4,0x6ae0c0,0x3a2a8a], scarf=[0xe0566a,0x4fb0e0,0x7ac060,0xd08aff,0xf0a030];
  const c=new THREE.Color(), P=CITY.parts;
  const zero=new THREE.Matrix4().makeScale(0,0,0);
  F.forEach((a,i)=>{
    c.setHex(ALIEN_TINT[a.col]);P.body.setColorAt(i,c);P.head.setColorAt(i,c);
    c.setHex(scarf[i%5]).convertSRGBToLinear();P.scarf.setColorAt(i,c);
    P.hats.forEach((m,k)=>{c.setHex(hatCol[k]).convertSRGBToLinear();m.setColorAt(i,c);m.setMatrixAt(i,zero);});
    /* something to point at or touch */
    const hit=new THREE.Mesh(new THREE.SphereGeometry(.55,8,6),
      new THREE.MeshBasicMaterial({visible:false}));
    CITY.root.add(hit);a.hit=hit;
    makeInteractive(hit,{poke:.45,onPress:()=>citySpeak(i)});
  });
}

/* ---------- the translator ---------- */
function cityDevice(){
  const d=CITY.devicePos, g=new THREE.Group();g.position.set(d.x,0,d.z);
  const lam=c=>new THREE.MeshLambertMaterial({color:c});
  const lit=c=>new THREE.MeshBasicMaterial({color:c,toneMapped:false});
  const stand=new THREE.Mesh(new THREE.CylinderGeometry(.22,.34,.9,14),lam(0x5b3f8c));
  stand.position.y=.45;g.add(stand);
  const gadget=new THREE.Group();gadget.position.y=1.2;g.add(gadget);
  /* It is Prik, asleep: the same round fellow who will float beside you. */
  const pb=(r,c,x,y,z,sy)=>{const m=new THREE.Mesh(new THREE.SphereGeometry(r,18,14),lit(c));
    m.position.set(x,y,z);m.scale.y=sy||1;gadget.add(m);return m;};
  pb(.2,0x3fd8c0,0,0,0);pb(.1,0x2fb8a4,0,.02,.15,.22);
  pb(.037,0xff8ab8,-.12,-.06,.14);pb(.037,0xff8ab8,.12,-.06,.14);
  pb(.016,0xd8c8ff,0,.25,0);pb(.048,0xffe070,0,.33,0);
  const sg=new THREE.Mesh(new THREE.PlaneGeometry(1.5,.34),
    new THREE.MeshBasicMaterial({map:tex(labelCanvas("OVERSÆTTER",{w:512,h:116,size:60,
      bg:"#1b1440",border:"#6affd8",color:"#cffff0",glow:false})),toneMapped:false,side:THREE.DoubleSide}));
  sg.position.y=2.05;g.add(sg);
  const hit=new THREE.Mesh(new THREE.BoxGeometry(.8,1.1,.8),
    new THREE.MeshBasicMaterial({visible:false}));
  hit.position.y=1.2;g.add(hit);
  makeInteractive(hit,{poke:.45,onPress:cityTake});
  CITY.root.add(g);
  CITY.device={group:g,gadget:gadget,sign:sg,hit:hit};
  cityRound(d.x,d.z,.35);
}
function cityTake(){
  if(CITY.translator)return;
  CITY.translator=true;
  PRIK.data.tr=true;prikSave();
  CITY.device.gadget.visible=false;CITY.device.sign.visible=false;CITY.device.hit.visible=false;
  Audio_.ok();setTimeout(()=>Audio_.ok(),220);
  log("OVERSÆTTER TAGET");
  showMsg("Du har fået oversætteren! Peg på en beboer og tryk, eller gå hen til en.",9);
  let best=0,bd=1e9;
  CITY.folk.forEach((a,i)=>{const d=Math.hypot(a.x-WALK.pos.x,a.z-WALK.pos.z);if(d<bd){bd=d;best=i;}});
  citySpeak(best,CITY_LINES.thanks[0]);
  /* and then the translator says who he is */
  PRIK.queue.length=0;PRIK.hold=4.2;prikSay(23);
}

/* ---------- speech ---------- */
function cityBubble(){
  const c=cvs(640,288);
  const m=new THREE.Mesh(new THREE.PlaneGeometry(2.0,.9),
    new THREE.MeshBasicMaterial({map:tex(c),transparent:true,depthWrite:false,depthTest:false,toneMapped:false}));
  m.renderOrder=60;m.visible=false;CITY.root.add(m);
  CITY.bubble={mesh:m,c:c,g:c.getContext("2d"),t:0,who:-1,text:""};
}
function cityDrawBubble(text,understood){
  const g=CITY.bubble.g,W=640,H=288;
  g.clearRect(0,0,W,H);
  g.fillStyle="rgba(24,16,58,.94)";g.strokeStyle=understood?"#6affd8":"#ffb45e";g.lineWidth=7;
  const x=8,y=8,w=W-16,h=H-56,r=34;
  g.beginPath();g.moveTo(x+r,y);g.arcTo(x+w,y,x+w,y+h,r);g.arcTo(x+w,y+h,x,y+h,r);
  g.lineTo(x+w*.55,y+h);g.lineTo(x+w*.49,y+h+40);g.lineTo(x+w*.43,y+h);
  g.arcTo(x,y+h,x,y,r);g.arcTo(x,y,x+w,y,r);g.closePath();g.fill();g.stroke();
  g.textAlign="center";g.textBaseline="middle";
  if(understood){
    g.font='600 22px "Chivo Mono", monospace';g.fillStyle="#6affd8";g.fillText("OVERSÆTTER",W/2,40);
    g.fillStyle="#fffaf0";g.font='600 42px "Chivo Mono", monospace';
    const lines=[];let line="";
    for(const wd of text.split(" ")){
      const t=line?line+" "+wd:wd;
      if(g.measureText(t).width>W-70&&line){lines.push(line);line=wd;}else line=t;
    }
    lines.push(line);
    const top=138-(lines.length-1)*26;
    lines.slice(0,3).forEach((l,i)=>g.fillText(l,W/2,top+i*52));
  }else{
    /* their own writing: rings, strokes and dots */
    const r2=mulberry32(text.length*97+text.charCodeAt(0));
    g.strokeStyle="#ffd978";g.fillStyle="#ffd978";g.lineWidth=5;
    for(let row=0;row<2;row++)for(let i=0;i<9;i++){
      const cx=80+i*60, cy=72+row*66;
      g.beginPath();g.arc(cx,cy,10+r2()*14,r2()*6,r2()*6+2+r2()*3);g.stroke();
      g.beginPath();g.moveTo(cx-16+r2()*32,cy-22);g.lineTo(cx-16+r2()*32,cy+22);g.stroke();
      if(r2()<.6){g.beginPath();g.arc(cx-10+r2()*20,cy-6+r2()*12,5,0,7);g.fill();}
    }
    g.font='600 24px "Chivo Mono", monospace';g.fillStyle="#ffb45e";
    g.fillText("hent oversætteren ved porten",W/2,204);
  }
  CITY.bubble.mesh.material.map.needsUpdate=true;
}
function citySpeak(i,forced){
  const a=CITY.folk[i], B=CITY.bubble;
  if(!a||!B)return;
  if(B.t>1.2&&B.who===i&&!forced)return;           // let him finish
  const pool=CITY_LINES[a.role]||CITY_LINES.walker;
  /* now and then a plain hello, otherwise what belongs to the job */
  const tale=forced?null:taleLine(a,i);       /* his turn in one of the stories (talk.js) */
  const n=tale?0:a.line++;
  const text=forced||(tale&&tale.text)||(n%4===3?CITY_LINES.hello[(n+i)%CITY_LINES.hello.length]:pool[n%pool.length]);
  B.who=i;B.t=Math.max(5,1.8+text.length*.07);B.text=text;a.talk=4;CITY.spoke++;
  cityDrawBubble(text,CITY.translator);B.mesh.visible=true;
  Audio_.alienVoice(0,.32,3);
  if(CITY.translator){cityVoice(text,a);if(!forced)prikHeard(i);}
  if(tale)tale.after();
}
/* The translator's voice: the device's own Danish voice if the browser
 * has one, otherwise the recorded clips in voice.js. */
const CITY_AUDIO={loading:false,buf:{},src:null};
/* The player's own recordings, made on indtal.html and kept in the
 * browser. Where there is one for a sentence it is used, and the machine
 * voice is left for the rest. */
function cityLoadOwn(){
  if(CITY_AUDIO.own)return;
  CITY_AUDIO.own={};
  try{
    const r=indexedDB.open("guldplaneten-stemmer",1);
    r.onupgradeneeded=()=>r.result.createObjectStore("clips");
    r.onsuccess=()=>{
      const c=r.result.transaction("clips").objectStore("clips").openCursor();
      c.onsuccess=()=>{const x=c.result;if(!x)return;
        const k=x.key;x.value.arrayBuffer().then(b=>{CITY_AUDIO.own[k]=b;});x.continue();};
    };
  }catch(e){}
}
function cityLoadVoice(){
  cityLoadOwn();
  if(CITY_AUDIO.loading||window.CITY_VOICE)return;
  CITY_AUDIO.loading=true;
  const s=document.createElement("script");s.src="voice.js?v=5";
  s.onerror=()=>{CITY_AUDIO.loading=false;};
  document.head.appendChild(s);
}
function cityVoice(text,a){
  talkHeard(text,a.role);
  const sy=window.speechSynthesis, own=CITY_AUDIO.own&&CITY_AUDIO.own[text];
  const da=sy&&sy.getVoices().find(v=>/^da([-_]|$)/i.test(v.lang));
  if(da&&!own&&!renderer.xr.isPresenting){
    sy.cancel();
    const u=new SpeechSynthesisUtterance(text);u.voice=da;u.lang=da.lang;
    u.pitch=(a.role==="child"||a.role==="prik")?1.7:1.3;u.rate=.95;
    setTimeout(()=>sy.speak(u),350);return;
  }
  CITY_AUDIO.want=text;
  const ctx=Audio_.ctx, b64=window.CITY_VOICE&&window.CITY_VOICE[text];
  if(!ctx||!(b64||own))return;
  const play=buf=>{
    if(CITY_AUDIO.want!==text)return;
    if(CITY_AUDIO.src){try{CITY_AUDIO.src.stop();}catch(e){}}
    const s=ctx.createBufferSource();s.buffer=buf;
    s.playbackRate.value=own?1:(a.role==="child"?1.12:(a.role==="mayor"?.94:1));   /* a real voice is left as it is */
    if(a.role==="prik"&&CITY.bubble){CITY.bubble.t=Math.min(CITY.bubble.t,.01);}
    const g=ctx.createGain();g.gain.value=1.25;s.connect(g);g.connect(Audio_.master);
    s.start(ctx.currentTime+.4);CITY_AUDIO.src=s;
  };
  if(CITY_AUDIO.buf[text]){play(CITY_AUDIO.buf[text]);return;}
  if(own){ctx.decodeAudioData(own.slice(0),buf=>{CITY_AUDIO.buf[text]=buf;play(buf);},()=>{});return;}
  const bin=atob(b64), bytes=new Uint8Array(bin.length);
  for(let i=0;i<bin.length;i++)bytes[i]=bin.charCodeAt(i);
  ctx.decodeAudioData(bytes.buffer,buf=>{CITY_AUDIO.buf[text]=buf;play(buf);},()=>{});
}

/* ---------- the sky ---------- */
function citySky(){
  const flat=c=>new THREE.MeshBasicMaterial({color:c,toneMapped:false,fog:false});
  const moon=new THREE.Mesh(new THREE.SphereGeometry(95,28,18),flat(0xf3d8f0));
  moon.position.set(-620,520,-1400);CITY.root.add(moon);
  const gold=new THREE.Mesh(new THREE.SphereGeometry(55,24,16),
    new THREE.MeshLambertMaterial({color:0xf0c050,emissive:0x3a2806}));
  gold.position.set(560,640,-1300);CITY.root.add(gold);
  const ring=new THREE.Mesh(new THREE.TorusGeometry(95,5,6,48),flat(0xffe6a8));
  ring.position.copy(gold.position);ring.rotation.set(1.25,.3,0);CITY.root.add(ring);
  /* saucers on their rounds, and water from the fountain */
  const hull=new THREE.InstancedMesh(new THREE.SphereGeometry(1,16,10),
    new THREE.MeshLambertMaterial({color:0xc9c0e8,emissive:0x201840}),5);
  const cup=new THREE.InstancedMesh(new THREE.SphereGeometry(1,12,8),flat(0x8affe0),5);
  hull.frustumCulled=cup.frustumCulled=false;CITY.root.add(hull);CITY.root.add(cup);
  CITY.saucers={hull:hull,cup:cup};
  const jets=new THREE.InstancedMesh(new THREE.SphereGeometry(1,6,5),flat(0xcff6ff),72);
  jets.frustumCulled=false;CITY.root.add(jets);CITY.jets=jets;
}
/* The planet as you see it from orbit: seas, green land, lit towns. */
function cityTexture(){
  const W=1024,H=512,c=cvs(W,H),g=c.getContext("2d"),img=g.createImageData(W,H),d=img.data;
  for(let y=0;y<H;y++)for(let x=0;x<W;x++){
    const lon=x/W*Math.PI*2, lat=(y/H-.5)*Math.PI, cl=Math.cos(lat);
    const px=Math.cos(lon)*cl*2.4, py=Math.sin(lat)*2.4, pz=Math.sin(lon)*cl*2.4;
    const v=noiseA(px+py*.7+9,pz-py*.4,5), w=noiseC(px*4+3,(pz+py)*4,3);
    const i=(y*W+x)*4;
    let col;
    if(v<.47)col=[44,78+w*30,150+w*40];
    else if(v<.50)col=[226,205,170];
    else col=[62+w*60,150+w*40,128-w*20];
    d[i]=col[0];d[i+1]=col[1];d[i+2]=col[2];d[i+3]=255;
  }
  g.putImageData(img,0,0);
  const r=mulberry32(99);
  for(let k=0;k<46;k++){
    const cx=r()*W, cy=H*.2+r()*H*.6;
    for(let j=0;j<40;j++){
      g.fillStyle=j%3?"#ffe9a0":"#ff9ad0";
      g.fillRect(cx+(r()-.5)*(r()*50),cy+(r()-.5)*(r()*30),2,2);
    }
  }
  return c;
}

/* ---------- build once, then only move what moves ---------- */
/* Take the town down again, to put the other one up in its place. */
function cityUnbuild(){
  const root=CITY.root;
  for(let i=pickables.length-1;i>=0;i--){
    let o=pickables[i],mine=false;
    for(;o;o=o.parent)if(o===root){mine=true;break;}
    if(mine)pickables.splice(i,1);
  }
  if(CITY.sun&&CITY.sun.shadow.map)CITY.sun.shadow.map.dispose();
  root.traverse(o=>{
    if(o.geometry)o.geometry.dispose();
    if(o.material){if(o.material.map&&o.material.map!==CITY_GRAIN)o.material.map.dispose();o.material.dispose();}
  });
  world.remove(root);
  CITY.root=null;CITY.walls=[];CITY.circles=[];CITY.houses=[];CITY.nodes=[];CITY.folk=[];
  CITY.parts=null;CITY.sun=null;CITY.smoke=null;CITY.flies=null;CITY.bubble=null;CITY.device=null;
  CITY.last=null;CITY.built=false;CITY.lite=false;CITY.flat=null;CITY_GRAIN_ON.value=1;
  sun.intensity=1.25;
  PRIK.pearls=null;PRIK.balloon=null;PRIK.fire=null;PRIK.fireN=0;
  UFO.list=[];RIDES.cur=null;RIDES.coaster=RIDES.race=null;
}
function cityBuild(){
  if(CITY.built&&CITY.builtSite===CITY.site){cityReset();return;}
  if(CITY.built)cityUnbuild();
  CITY.builtSite=CITY.site;
  _cyrnd=mulberry32(4242);CITY_WIN=0;
  CITY.root=new THREE.Group();world.add(CITY.root);
  for(const k in CITY_BUF)CITY_BUF[k]={p:[],n:[],c:[],d:[]};
  CITY.chimneys=[];CITY_KIND=0;
  CITY_FX.shade={p:[],u:[],t:[]};CITY_FX.pool={p:[],u:[],t:[]};CITY_FX.halo={p:[],c:[]};
  cityPlan();
  CITY.lit=cityMerge("lit",new THREE.MeshLambertMaterial({vertexColors:true,emissive:0x0c0816}));
  CITY.flat=cityMerge("flat",new THREE.MeshBasicMaterial({vertexColors:true,toneMapped:false}));
  cityMerge("glow",new THREE.MeshBasicMaterial({vertexColors:true,toneMapped:false}));
  CITY.lamp=cityMerge("lamp",new THREE.MeshBasicMaterial({vertexColors:true,toneMapped:false}));
  for(const k in CITY_BUF)CITY_BUF[k]=null;
  CITY.built=true;
  cityGraph();cityFolk();cityFxBuild();cityDevice();cityBubble();citySky();
  if(GFX==="high")cityFine();
  ufoBuild();ridesBuild();
  cityReset();
}
/* ---------- the finer town: evening sun, smoke, fireflies ---------- */
function cityFine(){
  /* A low sun that belongs to the town, not to the pilot's seat, and one
   * picture of the shadows, taken once: nothing that casts one moves. */
  const L=new THREE.DirectionalLight(0xffb27a,1.05);
  L.position.set(-150,118,125);L.target.position.set(0,0,-72);
  L.castShadow=true;
  L.shadow.mapSize.set(2048,2048);
  const c=L.shadow.camera;c.left=-105;c.right=105;c.top=105;c.bottom=-105;c.near=40;c.far=520;
  c.updateProjectionMatrix();
  L.shadow.bias=-.0012;L.shadow.normalBias=.06;
  CITY.root.add(L);CITY.root.add(L.target);CITY.sun=L;
  CITY.lit.castShadow=true;CITY.lit.receiveShadow=true;
  renderer.shadowMap.enabled=true;renderer.shadowMap.type=THREE.PCFShadowMap;
  renderer.shadowMap.autoUpdate=false;CITY.shadowDue=3;
  /* The whole world is carried round the player, so the shadow picture
   * has to be told each frame where the town now is. */
  if(!CITY.hooked){
    CITY.hooked=true;
    const prev=scene.onBeforeRender;
    scene.onBeforeRender=function(){
      if(prev)prev.apply(this,arguments);
      if(CITY.sun&&CITY.root&&CITY.root.visible)CITY.sun.shadow.updateMatrices(CITY.sun);
    };
  }
  /* smoke from the chimneys */
  const n=CITY.chimneys.length*6, g=new THREE.BufferGeometry();
  g.setAttribute("position",new THREE.BufferAttribute(new Float32Array(n*3),3));
  g.setAttribute("aA",new THREE.BufferAttribute(new Float32Array(n),1));
  g.setAttribute("aS",new THREE.BufferAttribute(new Float32Array(n),1));
  const d=cvs(64,64), g2=d.getContext("2d"), r2=g2.createRadialGradient(32,32,0,32,32,32);
  r2.addColorStop(0,"rgba(255,255,255,1)");r2.addColorStop(.5,"rgba(255,255,255,.55)");r2.addColorStop(1,"rgba(255,255,255,0)");
  g2.fillStyle=r2;g2.fillRect(0,0,64,64);
  const soft=tex(d);
  CITY.smoke=new THREE.Points(g,new THREE.ShaderMaterial({transparent:true,depthWrite:false,
    uniforms:{map:{value:soft},uH:{value:400}},
    vertexShader:"attribute float aA;attribute float aS;uniform float uH;varying float vA;void main(){vA=aA;"+
      "vec4 mv=modelViewMatrix*vec4(position,1.);gl_PointSize=aS*uH*projectionMatrix[1][1]/-mv.z;gl_Position=projectionMatrix*mv;}",
    fragmentShader:"uniform sampler2D map;varying float vA;void main(){"+
      "gl_FragColor=vec4(.86,.80,.92,texture2D(map,gl_PointCoord).a*vA);}"}));
  CITY.smoke.frustumCulled=false;CITY.smoke.renderOrder=2;CITY.root.add(CITY.smoke);
  /* fireflies over the grass and round the trees */
  const F=90, fg=new THREE.BufferGeometry(), R=mulberry32(31), home=new Float32Array(F*4);
  for(let i=0;i<F;i++){
    const a=R()*Math.PI*2, rr=18+R()*58;
    home[i*4]=Math.sin(a)*rr;home[i*4+1]=-70+Math.cos(a)*rr;home[i*4+2]=R()*6.28;home[i*4+3]=.5+R();
  }
  fg.setAttribute("position",new THREE.BufferAttribute(new Float32Array(F*3),3));
  CITY.flies=new THREE.Points(fg,new THREE.PointsMaterial({map:soft,size:.34,sizeAttenuation:true,color:0xfff2a0,
    transparent:true,depthWrite:false,blending:THREE.AdditiveBlending,toneMapped:false,fog:false}));
  CITY.flies.userData.home=home;CITY.flies.frustumCulled=false;CITY.root.add(CITY.flies);
}
function cityFineUpdate(){
  if(CITY.shadowDue>0&&--CITY.shadowDue===0)renderer.shadowMap.needsUpdate=true;
  const t=CITY.t, S=CITY.smoke.geometry.attributes, p=S.position.array;
  CITY.chimneys.forEach((c,k)=>{
    for(let j=0;j<6;j++){
      const i=k*6+j, u=(t*.16+j/6+k*.37)%1;
      p[i*3]=c.x+u*u*2.6+Math.sin(t*.8+j+k)*.18*u;p[i*3+1]=c.y+u*3.6;p[i*3+2]=c.z+u*u*1.2+Math.cos(t*.7+j)*.18*u;
      S.aS.array[i]=.45+1.5*u;S.aA.array[i]=.4*(1-u)*Math.min(1,u*7);
    }
  });
  S.position.needsUpdate=S.aS.needsUpdate=S.aA.needsUpdate=true;
  const s=renderer.xr.isPresenting&&renderer.xr.getSession().renderState.baseLayer;
  CITY.smoke.material.uniforms.uH.value=(s?s.framebufferHeight:renderer.domElement.height)*.5;
  const f=CITY.flies.geometry.attributes.position, q=f.array, h=CITY.flies.userData.home;
  for(let i=0;i<q.length/3;i++){
    const ph=h[i*4+2], sp=h[i*4+3];
    q[i*3]=h[i*4]+Math.sin(t*.5*sp+ph)*1.6;
    q[i*3+1]=1.0+Math.sin(t*.9*sp+ph*2)*.6+(Math.sin(t*2.3*sp+ph)>.3?0:-40);   /* they wink out */
    q[i*3+2]=h[i*4+1]+Math.cos(t*.4*sp+ph)*1.6;
  }
  f.needsUpdate=true;
}
/* Once you have the translator he stays with you; until then he waits on
 * his stand. */
/* Day and evening. The town has a day of seven minutes: bright afternoon,
 * then the light goes, the lamps and windows come on, and after a while it
 * is day again. Never night. ?tid=dag or ?tid=aften holds it still. */
const CITY_TID=(/[?&]tid=(\w+)/.exec(location.search)||[])[1];
const _cydA=new THREE.Color(),_cydB=new THREE.Color();
function cityEvening(){
  if(CITY_TID)return CITY_TID==="aften"?1:0;
  const u=(CITY.t/420)%1, s=x=>x*x*(3-2*x);
  return u<.18?0:u<.30?s((u-.18)/.12):u<.72?1:u<.84?1-s((u-.72)/.12):0;
}
function cityDusk(){
  const e=CITY.eve=cityEvening();
  skyUniforms.top.value.copy(_cydA.setHex(0x4a78dc)).lerp(_cydB.setHex(0x1f2468),e);
  skyUniforms.bottom.value.copy(_cydA.setHex(0xc4e2f6)).lerp(_cydB.setHex(0xf09ab8),e);
  /* everything the sun lights grows dimmer; whatever shines by itself
   * does not, which is what makes the lamps come out */
  renderer.toneMappingExposure=1.08*(1.1-.46*e);CITY.dimmed=true;
  CITY.lamp.material.color.setScalar(.3+.7*e);
  CITY.pool.material.uniforms.uK.value=e;
  CITY.halo.material.opacity=.12+.88*e;
  if(CITY.sun){
    CITY.sun.intensity=1.15-.55*e;
    CITY.sun.color.copy(_cydA.setHex(0xfff0d8)).lerp(_cydB.setHex(0xffa070),e);
    CITY.flies.material.opacity=e;
  }
}
function cityReset(){
  CITY.translator=PRIK.data.tr;
  CITY.device.gadget.visible=CITY.device.sign.visible=CITY.device.hit.visible=!CITY.translator;
  CITY.bubble.t=0;CITY.bubble.mesh.visible=false;
  CITY.last=null;
}

const _cyk={m:new THREE.Matrix4(),q:new THREE.Quaternion(),p:new THREE.Vector3(),s:new THREE.Vector3(),
  up:new THREE.Vector3(0,1,0),flat:new THREE.Quaternion().setFromAxisAngle(new THREE.Vector3(1,0,0),Math.PI/2)};
function updateCity(dt){
  if(!CITY.built)return;
  const here=terrainKey==="city";
  CITY.root.visible=here;
  if(CITY.sun)sun.intensity=here&&CITY.sun.visible?.5:1.25;    /* the seat's own sun steps back for the town's */
  if(!here){
    if(CITY.dimmed){CITY.dimmed=false;renderer.toneMappingExposure=1.08;}
    return;
  }
  CITY.t+=dt;CITY.cool-=dt;
  cityDusk();
  ufoUpdate(dt);ridesUpdate(dt);
  if(CITY.sun)cityFineUpdate();
  const vx=WALK.active?WALK.pos.x:SHIP.pos.x, vz=WALK.active?WALK.pos.z:SHIP.pos.z;
  const low=WALK.active&&!WALK.fly&&!WALK.air;
  if(!CITY.translator&&WALK.active){
    const d=CITY.devicePos;
    CITY.device.gadget.rotation.y+=dt*.9;
    CITY.device.gadget.position.y=1.2+Math.sin(CITY.t*2.2)*.05;
    markAt(d.x,2.55,d.z,"!",20,cityTake);
    if(low&&Math.hypot(vx-d.x,vz-d.z)<1.3)cityTake();
  }
  const P=CITY.parts, K=_cyk;
  const set=(mesh,i,x,y,z,sx,sy,sz,q)=>{K.m.compose(K.p.set(x,y,z),q||K.q,K.s.set(sx,sy,sz));mesh.setMatrixAt(i,K.m);};
  let near=-1,nd=2.6;
  CITY.folk.forEach((a,i)=>{
    const dx=vx-a.x, dz=vz-a.z, dist=Math.hypot(dx,dz);
    const bearing=Math.atan2(-dx,-dz);
    let want=a.yaw, v=0, hop=0;
    if(a.talk>0){a.talk-=dt;want=bearing;}
    else if(a.mode==="walk"){
      const T=CITY.nodes[a.goal], tx=T.x-a.x, tz=T.z-a.z, td=Math.hypot(tx,tz);
      if(a.think>0){a.think-=dt;if(dist<4)want=bearing;}
      else if(td<.2){
        const opt=CITY.nodes[a.node=a.goal].to;
        let pick=opt[(Math.random()*opt.length)|0];
        if(pick===a.prev&&opt.length>1)pick=opt[(opt.indexOf(pick)+1)%opt.length];
        a.prev=a.node;a.goal=pick;
        if(Math.random()<.18)a.think=1+Math.random()*3;
      }else{
        want=Math.atan2(-tx,-tz);
        /* step aside is not needed: he simply waits for you */
        v=(dist<1.1&&low)?0:Math.min(1.0+(i%4)*.18,td/Math.max(dt,.001));
        a.x+=tx/td*v*dt;a.z+=tz/td*v*dt;
      }
    }else if(a.mode==="play"){
      a.a+=dt*.55;
      const pl=citySite().play, x=pl.x+Math.sin(a.a)*pl.r, z=pl.z+Math.cos(a.a)*pl.r;
      want=Math.atan2(-(x-a.x),-(z-a.z));v=3;
      a.x=x;a.z=z;hop=Math.abs(Math.sin(CITY.t*5+i))*.35;
    }else{
      /* at home: looks about, and at you when you come in */
      a.think-=dt;
      if(dist<6&&cityClip(a.x,a.z,vx,vz)>=1)want=bearing;
      else if(a.think<=0){a.think=2+Math.random()*4;a.turnTo=a.yaw+(Math.random()-.5)*1.6;}
      else if(a.turnTo!==undefined)want=a.turnTo;
    }
    let d=want-a.yaw;
    while(d>Math.PI)d-=Math.PI*2;while(d<-Math.PI)d+=Math.PI*2;
    a.yaw+=d*Math.min(1,dt*4);
    a.lean+=(Math.min(v,1.6)*.09-a.lean)*Math.min(1,dt*3);
    if(low&&dist<nd&&cityClip(a.x,a.z,vx,vz)>=1){nd=dist;near=i;}

    const bR=.42*a.sc, hR=.22*a.sc, fx=-Math.sin(a.yaw), fz=-Math.cos(a.yaw);
    const bob=v>0?Math.abs(Math.sin(CITY.t*7+i))*.05:0, y=hop+bob;
    K.q.setFromAxisAngle(K.up,a.yaw);
    set(P.body,i,a.x,y+bR,a.z,bR,bR,bR);
    K.m.makeScale(bR*2.7,1,bR*2.7).setPosition(a.x,.1,a.z);CITY.shadows.setMatrixAt(i,K.m);
    const hx=a.x+fx*a.lean, hz=a.z+fz*a.lean, hy=y+bR*1.55+hR;
    set(P.head,i,hx,hy,hz,hR,hR,hR);
    a.hit.position.set(a.x,y+bR*1.4,a.z);
    K.m.compose(K.p.set(a.x+fx*a.lean*.5,y+bR*1.82,a.z+fz*a.lean*.5),
      K.q.clone().multiply(K.flat),K.s.set(hR*.9,hR*.9,hR*.9));
    P.scarf.setMatrixAt(i,K.m);
    const hh=[.65,.42,.28,.55][a.hat]*hR*1.0, hy2=hy+hR*.86+hh*(a.hat===2?1.1:.9);
    set(P.hats[a.hat],i,hx,hy2,hz,hR,hR,hR);
    a.blink-=dt;
    if(a.blink<=0){a.blink=2.5+Math.random()*6;a.blinkT=.16;}
    let open=1;
    if(a.blinkT>0){a.blinkT-=dt;open=.06+.94*Math.abs(Math.max(0,a.blinkT)/.16*2-1);}
    K.q.setFromAxisAngle(K.up,a.yaw+Math.PI);
    const sx=-fz, sz=fx, off=hR*.42, er=hR*.34, ey=hy+hR*.14;
    const e=hR*.97, pe=hR*1.02, pr=er*.52;
    for(const s of [1,-1]){
      set(s>0?P.eyeL:P.eyeR,i,hx+fx*e+sx*off*s,ey,hz+fz*e+sz*off*s,er,er*open,er);
      set(s>0?P.pupL:P.pupR,i,hx+fx*pe+sx*off*s,ey,hz+fz*pe+sz*off*s,pr,pr*open,pr);
    }
  });
  for(const k of ["body","head","eyeL","eyeR","pupL","pupR","scarf"])P[k].instanceMatrix.needsUpdate=true;
  P.hats.forEach(m=>m.instanceMatrix.needsUpdate=true);
  CITY.shadows.instanceMatrix.needsUpdate=true;
  /* walk up to someone and he says something */
  if(near>=0&&CITY.cool<=0&&CITY.bubble.t<=0){CITY.cool=8;citySpeak(near);}
  const B=CITY.bubble;
  if(B.t>0){
    B.t-=dt;
    const a=CITY.folk[B.who], dist=Math.hypot(vx-a.x,vz-a.z);
    const s=THREE.MathUtils.clamp(dist/3.4,.6,2.6);
    B.mesh.scale.setScalar(s);
    B.mesh.position.set(a.x,.95*a.sc+.25+.45*s,a.z);
    B.mesh.rotation.y=Math.atan2(vx-a.x,vz-a.z);
    if(B.t<=0||dist>20)B.mesh.visible=false;
  }
  /* saucers */
  for(let i=0;i<5;i++){
    const w=CITY.t*(.09+i*.015)*(i%2?1:-1)+i*1.9, rad=34+i*14;
    const x=Math.sin(w)*rad, z=-66+Math.cos(w)*rad, y=20+i*3+Math.sin(CITY.t*.8+i)*1.2;
    K.q.identity();
    set(CITY.saucers.hull,i,x,y,z,2.6,.55,2.6);
    set(CITY.saucers.cup,i,x,y+.4,z,1.0,.8,1.0);
  }
  CITY.saucers.hull.instanceMatrix.needsUpdate=CITY.saucers.cup.instanceMatrix.needsUpdate=true;
  for(let i=0;i<72;i++){
    const j=i%8, u=(CITY.t*.7+(i/8|0)/9)%1, a=j/8*Math.PI*2;
    const rr=1.3+u*2.0, y=2.7+u*1.6-u*u*3.6;
    K.q.identity();
    set(CITY.jets,i,citySite().heart.x+Math.sin(a)*rr,y,citySite().heart.z+Math.cos(a)*rr,.07,.11,.07);
  }
  CITY.jets.instanceMatrix.needsUpdate=true;
}
