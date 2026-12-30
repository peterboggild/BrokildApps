/* ===================================================================
 * rides.js — the roller coaster in Søby and the racing track in Lysby.
 *
 * Inlined into index.html by inline.js, after ufo.js. Like the saucers,
 * a ride carries the game's "walker" along with it, so everything that
 * works on foot keeps working on board.
 *
 * The track of each is a closed curve through a handful of points; the
 * rails, the road, the supports and the kerbs are laid along it into the
 * town's merged meshes when the town is built.
 * =================================================================== */
function rideCurve(pts,n){
  const c=new THREE.CatmullRomCurve3(pts.map(p=>new THREE.Vector3(p[0],p[1],p[2])),true,"catmullrom",.5);
  const P=c.getSpacedPoints(n);P.pop();
  return {P:P,n:n,seg:c.getLength()/n};
}
/* a point part-way round, and which way the track runs there */
function rideAt(T,u,out){
  const n=T.n, f=((u%n)+n)%n, i=Math.floor(f), k=f-i, a=T.P[i], b=T.P[(i+1)%n];
  out.x=a.x+(b.x-a.x)*k;out.y=a.y+(b.y-a.y)*k;out.z=a.z+(b.z-a.z)*k;
  out.yaw=Math.atan2(-(b.x-a.x),-(b.z-a.z));
  out.pitch=Math.atan2(b.y-a.y,Math.hypot(b.x-a.x,b.z-a.z));
  return out;
}
function rideCarry(x,y,z,yaw){
  const c=Math.cos(yaw), si=Math.sin(yaw), o=UFO.off;
  WALK.pos.set(x-(o.x*c+o.z*si),y,z-(-o.x*si+o.z*c));WALK.yaw=yaw;
  WALK.air=false;WALK.fly=false;WALK.vy=0;WALK.hx=WALK.hz=0;
}
function rideFrameEnd(dt,alt,v){
  ensureChunks(terrainKey,WALK.pos.x,WALK.pos.z);
  enterMark.visible=false;tpMark.group.visible=false;
  updateLimb(dt,Math.max(0,alt),1);
  Audio_.engine(.02,0);Audio_.wind(.25+v*.03,12);
  vignette.material.opacity=0;vignette.visible=false;
  shaker.position.set(0,0,0);
  syncWorld();
}
/* The comfort tunnel: when you are turned or carried fast, the edge of
 * the picture goes dark and only the middle is left, which is what stops
 * the stomach noticing. It is a black sheet with a round hole in it, hung
 * a metre in front of the head and far wider than the view, so its own
 * edge can never be seen (the old vignette was smaller than the view,
 * and showed as a square). Headset only; ?tunnel shows it on a flat
 * screen for testing. */
const RIDE_TUNNEL={mesh:null,k:0,flat:/[?&]tunnel\b/.test(location.search)};
function rideTunnel(dt,want){
  const T=RIDE_TUNNEL;
  if(!renderer.xr.isPresenting&&!T.flat)want=0;
  if(!T.mesh){
    if(want<=0)return;
    T.mesh=new THREE.Mesh(new THREE.PlaneGeometry(14,14),new THREE.ShaderMaterial({transparent:true,depthTest:false,depthWrite:false,
      uniforms:{uR:{value:2}},
      vertexShader:"varying vec2 vP;void main(){vP=position.xy;gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}",
      fragmentShader:"uniform float uR;varying vec2 vP;void main(){gl_FragColor=vec4(0.,0.,0.,smoothstep(uR,uR+.24,length(vP))*.97);}"}));
    T.mesh.position.z=-1;T.mesh.renderOrder=940;T.mesh.frustumCulled=false;camera.add(T.mesh);
  }
  T.k+=(Math.min(1,Math.max(0,want))-T.k)*Math.min(1,dt*(want>T.k?7:2.2));
  T.mesh.visible=T.k>.015;
  /* the hole: from wider than the eye can see down to about 28 degrees each way */
  T.mesh.material.uniforms.uR.value=1.55-(1.55-.53)*T.k;
}
function rideBoard(done){
  blink(()=>{
    const hp=prikHead().world.pos;UFO.off.x=hp.x;UFO.off.z=hp.z;
    WALK.fly=false;WALK.air=false;WALK.vy=0;Audio_.jetStop();
    done();
  });
  Audio_.ok();
}
function rideStepOff(x,z){
  const p={x:x,z:z};cityResolve(p,.5,0);
  blink(()=>{RIDES.cur=null;WALK.pos.set(p.x,cityGroundH(p.x,p.z)+WALK.eye,p.z);CITY.last=null;});
  Audio_.click();
}
/* a button on a dashboard: a lettered face and something to press */
function rideButton(parent,x,y,z,w,tilt,fn){
  const face=new THREE.Mesh(new THREE.PlaneGeometry(w,.12),ufoLabel("…","#14603f","#d9ffe9"));
  face.position.set(x,y,z);face.rotation.x=tilt;parent.add(face);
  const hit=new THREE.Mesh(new THREE.BoxGeometry(w+.06,.18,.14),new THREE.MeshBasicMaterial({visible:false}));
  hit.position.set(x,y,z);hit.rotation.x=tilt;hit.userData.glow=[w+.03,.14];parent.add(hit);
  makeInteractive(hit,{poke:.13,onPress:fn});
  const b={face:face,hit:hit,key:""};
  b.set=(text,bg,ink,wide)=>{if(b.key===text+bg)return;b.key=text+bg;
    if(face.material.map)face.material.map.dispose();face.material.dispose();face.material=ufoLabel(text,bg,ink,wide);};
  return b;
}
function rideSign(text,w,y,fn,reach){
  const g=new THREE.Group();
  const s=new THREE.Mesh(new THREE.PlaneGeometry(w,w/3),
    new THREE.MeshBasicMaterial({map:tex(labelCanvas(text,{w:384,h:128,size:text.length>7?54:72,weight:800,bg:"#06131d",border:"#6affd8",color:"#8affd8"})),
      toneMapped:false,side:THREE.DoubleSide}));
  s.position.y=y;g.add(s);
  const hit=new THREE.Mesh(new THREE.SphereGeometry(reach||1.6,10,8),new THREE.MeshBasicMaterial({visible:false}));
  hit.position.y=1;g.add(hit);
  makeInteractive(hit,{poke:1.2,onPress:fn});
  g.userData={sign:s,hit:hit};
  return g;
}
function rideWheel(parent,x,y,z,tilt){
  const lam=c=>new THREE.MeshLambertMaterial({color:c});
  const w=new THREE.Group();w.position.set(x,y,z);w.rotation.x=tilt;parent.add(w);
  w.add(new THREE.Mesh(new THREE.TorusGeometry(.17,.026,8,24),lam(0x2a2440)));
  for(let k=0;k<3;k++){const sp=new THREE.Mesh(new THREE.BoxGeometry(.032,.17,.028),lam(0x2a2440));
    sp.rotation.z=k*2.094;sp.position.set(-Math.sin(k*2.094)*.085,Math.cos(k*2.094)*.085,0);w.add(sp);}
  w.add(new THREE.Mesh(new THREE.SphereGeometry(.045,10,8),new THREE.MeshBasicMaterial({color:0xffd34d,toneMapped:false})));
  return w;
}
/* a passenger: one of the townsfolk, simply */
function ridePal(parent,x,y,z,s,col){
  const gold=new THREE.MeshStandardMaterial({color:col||0xf0c050,roughness:.44,metalness:.3,emissive:0x3a2806});
  const b=new THREE.Mesh(new THREE.SphereGeometry(.3*s,14,10),gold);b.position.set(x,y+.3*s,z);parent.add(b);
  const h=new THREE.Mesh(new THREE.SphereGeometry(.2*s,12,9),gold);h.position.set(x,y+.72*s,z);parent.add(h);
  for(const e of [-1,1]){
    const w=new THREE.Mesh(new THREE.SphereGeometry(.07*s,8,6),new THREE.MeshBasicMaterial({color:0xf6eedd}));
    w.position.set(x+e*.08*s,y+.76*s,z-.17*s);parent.add(w);
    const p=new THREE.Mesh(new THREE.SphereGeometry(.035*s,6,5),new THREE.MeshBasicMaterial({color:0x5a1faa}));
    p.position.set(x+e*.08*s,y+.76*s,z-.23*s);parent.add(p);
  }
}
/* lay a box along each stretch of a track */
function rideLay(T,every,fn){
  const a={},b={};
  for(let i=0;i<T.n;i+=every){rideAt(T,i,a);rideAt(T,i+every,b);
    fn(i,(a.x+b.x)/2,(a.y+b.y)/2,(a.z+b.z)/2,Math.hypot(b.x-a.x,b.y-a.y,b.z-a.z),
       Math.atan2(b.x-a.x,b.z-a.z),-Math.atan2(b.y-a.y,Math.hypot(b.x-a.x,b.z-a.z)),a);}
}
function ridePath(pts,w,pave,edge){
  for(let i=1;i<pts.length;i++){
    const a=pts[i-1],b=pts[i],L=Math.hypot(b[0]-a[0],b[1]-a[1]),ry=Math.atan2(b[0]-a[0],b[1]-a[1]);
    cityFlat("quad",edge,(a[0]+b[0])/2,.024,(a[1]+b[1])/2,w+.5,L+w,ry);
    cityFlat("quad",pave,(a[0]+b[0])/2,.034,(a[1]+b[1])/2,w,L+w,ry);
  }
}

/* ===================================================================
 * THE ROLLER COASTER (Søby). A gentle one: a lift, a drop, two humps
 * and a long curve home. No loops, and the view stays level.
 * =================================================================== */
const COASTER_PTS=[[70,1.5,-66],[70,1.5,-92],[76,6,-114],[92,14.5,-126],[110,13,-118],[121,4,-98],
  [119,8.5,-76],[124,3,-54],[113,6.5,-36],[96,9,-30],[80,4.5,-38],[72,2,-52]];
function coasterArea(x,z){return x>58&&x<134&&z>-136&&z<-20;}
function coasterStatic(){
  const T=RIDES.coasterT=rideCurve(COASTER_PTS,270);
  const red=0xe04a4a, white=0xfaf6ee, tie=0x8a5a3c;
  rideLay(T,1,(i,x,y,z,L,yaw,pitch)=>{
    const c=Math.cos(yaw), s=Math.sin(yaw);
    for(const e of [-1,1])cityPut("lit","box",red,x+e*c*.55,y,z-e*s*.55,.1,.1,L+.04,pitch,yaw,0);
    if(i%2===0)cityPut("lit","box",tie,x,y-.07,z,1.5,.06,.18,pitch,yaw,0);
    if(i%7===0&&y>1.1){
      cityPut("lit","cyl",white,x,(y-.12)/2,z,.13,y-.12,.13);
      cityPut("lit","box",white,x,y-.16,z,1.4,.12,.3,0,yaw,0);
      if(y>6)for(const e of [-1,1])cityPut("lit","cyl",white,x+e*c*1.3,(y-.5)/2,z-e*s*1.3,.07,y+.4,.07,0,yaw,e*.28);
      cityFx("shade",x,.07,z,1.6,1.6,0,0x140a28,.5);
    }
  });
  /* the station: a platform, a roof, and a sign you can see from the quay */
  cityPut("lit","box",0xf2e2c0,67.2,.55,-72,3.6,1.1,15);
  cityPut("lit","box",0xe8d0a0,64.6,.27,-72,1.6,.55,6);                      // a step up
  for(const z of [-79,-65])for(const x of [65.8,72.2])cityPut("lit","cyl",white,x,2.6,z,.12,5.2,.12);
  CITY_KIND=3;cityPut("lit","box",red,69,5.3,-72,8.4,.25,16);CITY_KIND=0;
  cityPut("lit","box",0xffd978,69,5.5,-72,8.6,.12,16.2);
  for(const s of [-1,1]){cityPut("lit","cyl",white,62.5,3,-72+s*4.2,.16,6,.16);cityHalo(62.5,6.2,-72+s*4.2,0xffd978);
    cityPut("glow","ball",0xffd978,62.5,6.2,-72+s*4.2,.3,.3,.3);}
  cityPut("lit","box",0x3a2a66,62.5,5.2,-72,.3,1.2,8.6);
  citySign("RUTSJEBANE",62.3,5.2,-72,-Math.PI/2,7.6);
  cityFx("shade",68,.07,-72,10,18,0,0x140a28,.5,true);
  ridePath([[26,-69.5],[37,-66],[52,-68.5],[63.6,-72]],2.6,0xe8cfa0,0xfff2d6);
  cityLampPost(45,-64.6);cityLampPost(58,-67.5);
}
function coasterBuild(){
  const T=RIDES.coasterT, lam=(c,e)=>new THREE.MeshLambertMaterial({color:c,emissive:e||0});
  const C=RIDES.coaster={u:0,v:0,state:"station",cars:[],T:T,tmp:{}};
  for(let k=0;k<3;k++){
    const g=new THREE.Group();g.rotation.order="YXZ";
    const body=new THREE.Mesh(new THREE.BoxGeometry(1.3,.5,2.1),lam(k?0x2f6fd0:0xe04a4a,0x100808));body.position.y=.45;g.add(body);
    const nose=new THREE.Mesh(new THREE.BoxGeometry(1.3,.75,.25),lam(0xffd978));nose.position.set(0,.6,-1.05);g.add(nose);
    const seat=new THREE.Mesh(new THREE.BoxGeometry(1.1,.6,.2),lam(0x3a3460));seat.position.set(0,.8,.8);g.add(seat);
    for(const e of [-1,1])for(const z of [-.7,.7]){
      const w=new THREE.Mesh(new THREE.CylinderGeometry(.16,.16,.1,10),lam(0x2a2440));w.rotation.z=Math.PI/2;w.position.set(e*.6,.14,z);g.add(w);}
    if(k)ridePal(g,(k===1?-.28:.26),.7,.25,.95,k===1?0xf0c050:0xe8b060);
    CITY.root.add(g);C.cars.push(g);
  }
  const f=C.cars[0];
  C.go=rideButton(f,-.3,1.02,-.9,.42,-.5,()=>coasterGo());
  C.out=rideButton(f,.3,1.02,-.9,.42,-.5,()=>coasterLeave());
  C.sign=rideSign("GÅ IND",1.5,3.0,()=>coasterBoard(),1.7);CITY.root.add(C.sign);
  coasterPlace(C);
}
function coasterPlace(C){
  const q=C.tmp;
  C.cars.forEach((g,k)=>{rideAt(C.T,C.u-k*2.45/C.T.seg,q);
    g.position.set(q.x,q.y,q.z);g.rotation.set(q.pitch,q.yaw,0);});
}
function coasterBoard(){
  const C=RIDES.coaster;
  if(!C||aboard()||!WALK.active||C.state!=="station")return;
  if(Math.hypot(WALK.pos.x-C.cars[0].position.x,WALK.pos.z-C.cars[0].position.z)>REACH){showMsg("Gå hen til stationen.",3);return;}
  rideBoard(()=>{RIDES.cur=RIDES.coasterRide;});
  log("I RUTSJEBANEN");showMsg("Tryk KØR, og hold fast! Turen kører selv og stopper på stationen igen.",8);
}
function coasterGo(){
  const C=RIDES.coaster;if(!C||C.state!=="station"||RIDES.cur!==RIDES.coasterRide)return;
  C.state="run";C.v=3;Audio_.ok();log("RUTSJEBANEN KØRER");
}
function coasterLeave(){
  const C=RIDES.coaster;if(!C)return;
  if(C.state!=="station"){showMsg("Vent, til toget holder på stationen.",3);Audio_.bad();return;}
  rideStepOff(63.2,-72);
}
function coasterUpdate(dt){
  const C=RIDES.coaster;if(!C)return;
  if(C.state==="run"){
    const q=rideAt(C.T,C.u,C.tmp), left=(C.T.n-C.u)*C.T.seg;
    /* gravity along the rails; a chain on the way up; brakes into the station */
    C.v+=-7*Math.sin(q.pitch)*dt-.012*C.v*dt;
    if(q.pitch>.05)C.v=Math.max(C.v,4.2);
    C.v=THREE.MathUtils.clamp(C.v,3,15.5);
    if(left<16)C.v=Math.min(C.v,Math.max(1.2,left*.9));
    C.u+=C.v*dt/C.T.seg;
    if(C.u>=C.T.n){C.u=0;C.v=0;C.state="station";Audio_.ok();
      if(RIDES.cur===RIDES.coasterRide)showMsg("Tilbage på stationen. KØR igen, eller STÅ UD.",6);}
    coasterPlace(C);
  }
  const mine=RIDES.cur===RIDES.coasterRide;
  C.sign.visible=!mine&&!aboard()&&C.state==="station";
  if(C.sign.visible){const f=C.cars[0].position;C.sign.position.set(f.x,f.y,f.z);
    C.sign.userData.sign.rotation.y=Math.atan2(WALK.pos.x-f.x,WALK.pos.z-f.z);}
  C.go.hit.visible=C.out.hit.visible=mine;
  C.go.set(C.state==="station"?"KØR":"HOLD FAST",C.state==="station"?"#14603f":"#3a3a3a",C.state==="station"?"#d9ffe9":"#c8c8c8");
  C.out.set("STÅ UD",C.state==="station"?"#0b2434":"#20242c",C.state==="station"?"#8fd8ff":"#566070");
}
RIDES.coasterRide={
  ride(dt){
    const C=RIDES.coaster, f=C.cars[0];
    rideCarry(f.position.x,f.position.y+.42,f.position.z+0,f.rotation.y);
    rideTunnel(dt,(C.v-6)/8);
    rideFrameEnd(dt,f.position.y,C.v);
  },
  leave(){coasterLeave();},
  bar(add){
    const C=RIDES.coaster;
    if(C.state==="station"){add(mkBtn("KØR","lit",()=>coasterGo()));add(mkBtn("STÅ UD","",()=>coasterLeave()));}
    else add(mkBtn("HOLD FAST …","",()=>{}));
  },
  sig(){return "c"+RIDES.coaster.state;}
};

/* ===================================================================
 * THE RACING TRACK (Lysby). Four karts, three laps. Yours goes by
 * itself; you steer. Leave the road and the grass slows you down.
 * =================================================================== */
const RACE_PTS=[[-80,0,-52],[-80,0,-6],[-92,0,18],[-116,0,18],[-134,0,2],[-122,0,-20],[-136,0,-42],[-122,0,-64],[-96,0,-66]];
const RACE_LAPS=3, RACE_W=7.5;
function raceArea(x,z){return x<-66&&x>-150&&z>-80&&z<32;}
function raceStatic(){
  const T=RIDES.raceT=rideCurve(RACE_PTS,220);
  const road=0x4a4658, line=0xf4f0e6;
  CITY_KIND=4;
  rideLay(T,1,(i,x,y,z,L,yaw)=>{cityFlat("quad",cityVary(road,.03),x,.04,z,RACE_W,L+.5,yaw);});
  CITY_KIND=0;
  const a={},b={},c={};
  for(let i=0;i<T.n;i++){
    rideAt(T,i,a);rideAt(T,i+1,b);rideAt(T,i+6,c);
    const yaw=Math.atan2(b.x-a.x,b.z-a.z), co=Math.cos(yaw), si=Math.sin(yaw), L=Math.hypot(b.x-a.x,b.z-a.z);
    let bend=c.yaw-a.yaw;bend=Math.atan2(Math.sin(bend),Math.cos(bend));
    for(const e of [-1,1]){
      cityFlat("quad",line,a.x+e*co*(RACE_W/2-.25),.05,a.z-e*si*(RACE_W/2-.25),.16,L+.3,yaw);
      /* red and white kerbs through the bends, tyres outside them */
      if(Math.abs(bend)>.16)cityFlat("quad",i%2?0xe04a4a:line,a.x+e*co*(RACE_W/2+.45),.055,a.z-e*si*(RACE_W/2+.45),.9,L+.3,yaw);
      if(Math.abs(bend)>.3&&i%3===0&&e===(bend>0?-1:1)){
        const tx=a.x+e*co*(RACE_W/2+2.2), tz=a.z-e*si*(RACE_W/2+2.2);
        for(let k=0;k<2;k++)cityPut("lit","cyl",k?0xe04a4a:0x2a2438,tx,.2+k*.36,tz,.42,.34,.42);
        cityRound(tx,tz,.45,1);
      }
    }
    if(i%4===0&&i>8&&i<T.n-4)cityFlat("quad",line,a.x,.05,a.z,.14,L*1.6,yaw);        // the dashes down the middle
  }
  /* start and finish: a chequered line and a gantry with lamps */
  rideAt(T,RACE_START,a);
  for(let r=0;r<2;r++)for(let k=0;k<10;k++)
    cityFlat("quad",(r+k)%2?0x16141c:line,a.x-RACE_W/2+.375+k*.75,.056,a.z+.4-r*.8,.75,.8,0);
  for(const e of [-1,1]){cityPut("lit","cyl",0xf4f0e6,a.x+e*4.6,2.6,a.z,.16,5.2,.16);cityRound(a.x+e*4.6,a.z,.25,5);}
  cityPut("lit","box",0x2a2438,a.x,5.0,a.z,9.6,.9,.4);
  citySign("START  ·  MÅL",a.x,5.0,a.z-.22,Math.PI,6.4);
  citySign("RACERBANE",a.x,5.0,a.z+.22,0,6.4);
  /* a stand full of townsfolk */
  cityPut("lit","box",0xc9a8e8,-70.5,.5,-22,3,1,16);cityPut("lit","box",0xb898d8,-69.5,1.3,-22,1.6,.8,16);
  for(let k=0;k<10;k++){
    const z=-29+k*1.55, col=[0xf0c050,0xe8b060,0xf4d070][k%3];
    cityPut("lit","ball",col,-71.2,1.32,z,.3,.3,.3);cityPut("lit","ball",col,-71.2,1.74,z,.2,.2,.2);
    if(k%2){cityPut("lit","ball",col,-69.6,2.02,z+.7,.3,.3,.3);cityPut("lit","ball",col,-69.6,2.44,z+.7,.2,.2,.2);}
  }
  for(const z of [-30,-14])cityPut("lit","cyl",0xf4f0e6,-68.4,2.3,z,.1,4.6,.1);
  cityPut("lit","box",0xe04a4a,-70,4.6,-22,4.4,.14,17);
  cityRound(-70.3,-27,1.9,2);cityRound(-70.3,-22,1.9,2);cityRound(-70.3,-17,1.9,2);
  cityFx("shade",-70,.07,-22,7,20,0,0x140a28,.5,true);
  for(const p of [[-74,-45],[-74,-2],[-104,24],[-141,4],[-142,-44],[-108,-72],[-104,-22],[-110,-40]])cityLampPost(p[0],p[1]);
  cityBunting(-84.6,-30,-75.4,-30,4.6);
  ridePath([[-20.5,-12.5],[-45,-17],[-66,-27],[-75.6,-36]],2.6,0x9d8cc4,0xe8dcb0);
}
const RACE_START=28;                         /* which point of the curve the line is on */
function raceBuild(){
  const T=RIDES.raceT, lam=(c,e)=>new THREE.MeshLambertMaterial({color:c,emissive:e||0});
  const R=RIDES.race={T:T,karts:[],state:"grid",t:0,place:0,tmp:{},msg:""};
  const cols=[0x2f8fe0,0x40b868,0xf0a030,0xe04a4a];
  for(let k=0;k<4;k++){
    const g=new THREE.Group();
    const body=new THREE.Mesh(new THREE.BoxGeometry(1.0,.22,1.7),lam(cols[k],0x100808));body.position.y=.3;g.add(body);
    const nose=new THREE.Mesh(new THREE.BoxGeometry(.7,.16,.5),lam(cols[k]));nose.position.set(0,.3,-1.0);g.add(nose);
    const wing=new THREE.Mesh(new THREE.BoxGeometry(1.3,.06,.3),lam(0x2a2438));wing.position.set(0,.24,-1.3);g.add(wing);
    const back=new THREE.Mesh(new THREE.BoxGeometry(.8,.5,.14),lam(0x2a2438));back.position.set(0,.6,.72);g.add(back);
    for(const e of [-1,1])for(const z of [-.75,.7]){
      const w=new THREE.Mesh(new THREE.CylinderGeometry(.24,.24,.22,12),lam(0x16141c));w.rotation.z=Math.PI/2;w.position.set(e*.66,.24,z);g.add(w);}
    const num=new THREE.Mesh(new THREE.PlaneGeometry(.4,.4),
      new THREE.MeshBasicMaterial({map:tex(labelCanvas(String(k+1),{w:96,h:96,size:64,weight:800,bg:"#fffaf0",border:"#16141c",color:"#16141c"})),toneMapped:false}));
    num.rotation.x=-Math.PI/2;num.position.set(0,.42,-.9);g.add(num);
    if(k<3)ridePal(g,0,.38,.2,.8,[0xf0c050,0xe8b060,0xf4d070][k]);
    CITY.root.add(g);
    R.karts.push({g:g,i:k,ai:k<3,u:0,lat:0,v:0,yaw:0,x:0,z:0,lap:0,prog:0,done:0,
      top:[13.7,13.1,12.4,14.4][k],side:[1.7,-1.7,1.2,-1.4][k]});
  }
  const me=R.karts[3];R.me=me;
  me.wheel=rideWheel(me.g,0,.6,-.5,-.75);me.wheel.scale.setScalar(.85);
  const col=new THREE.Mesh(new THREE.CylinderGeometry(.025,.025,.5,8),lam(0x2a2438));col.rotation.x=.8;col.position.set(0,.52,-.6);me.g.add(col);
  R.go=rideButton(me.g,-.47,.52,-.66,.4,-.9,()=>raceStart());
  R.out=rideButton(me.g,.47,.52,-.66,.4,-.9,()=>raceLeave());
  const dc=cvs(256,96);
  R.dash=new THREE.Mesh(new THREE.PlaneGeometry(.5,.19),new THREE.MeshBasicMaterial({map:tex(dc),toneMapped:false}));
  R.dash.position.set(0,.8,-1.02);R.dash.rotation.x=-.35;me.g.add(R.dash);R.dashC=dc;
  R.sign=rideSign("GÅ IND",1.5,2.5,()=>raceBoard(),1.6);CITY.root.add(R.sign);
  raceGrid();
}
function raceGrid(){
  const R=RIDES.race, q=R.tmp;
  R.karts.forEach((k,j)=>{
    k.u=RACE_START-(4+j*3.2)/R.T.seg;k.lat=k.side;k.v=0;k.lap=0;k.done=0;k.prog=k.u;
    rideAt(R.T,k.u,q);
    k.yaw=q.yaw;k.x=q.x+Math.cos(q.yaw)*k.lat;k.z=q.z-Math.sin(q.yaw)*k.lat;
    k.g.position.set(k.x,0,k.z);k.g.rotation.y=k.yaw;
  });
  R.state="grid";R.place=0;raceDash();
}
function raceDash(){
  const R=RIDES.race, g=R.dashC.getContext("2d"), me=R.me;
  const text=R.state==="grid"?"KLAR":R.state==="count"?String(Math.max(1,Math.ceil(3-R.t))):
    R.state==="done"?"NR. "+R.place:"OMGANG "+Math.min(RACE_LAPS,me.lap+1)+"/"+RACE_LAPS+"  NR. "+racePlace();
  if(text===R.msg)return;R.msg=text;
  g.fillStyle="#06131d";g.fillRect(0,0,256,96);g.strokeStyle="#ffd34d";g.lineWidth=5;g.strokeRect(3,3,250,90);
  g.fillStyle="#ffd34d";g.font='800 '+(text.length>8?30:54)+'px "Chivo Mono", monospace';g.textAlign="center";g.textBaseline="middle";
  g.fillText(text,128,50);R.dash.material.map.needsUpdate=true;
}
function racePlace(){
  const R=RIDES.race;let p=1;
  for(const k of R.karts)if(k!==R.me&&(k.done?1e9-k.done:k.prog)>(R.me.done?1e9-R.me.done:R.me.prog))p++;
  return p;
}
function raceBoard(){
  const R=RIDES.race;
  if(!R||aboard()||!WALK.active)return;
  if(Math.hypot(WALK.pos.x-R.me.x,WALK.pos.z-R.me.z)>REACH){showMsg("Gå hen til den røde racerbil.",3);return;}
  rideBoard(()=>{RIDES.cur=RIDES.raceRide;});
  log("I RACERBILEN");showMsg("Tryk START LØB. Bilen kører selv – du styrer med rattet"+(renderer.xr.isPresenting?" eller pinden":" eller piletasterne")+". Tre omgange!",9);
}
function raceStart(){
  const R=RIDES.race;if(!R||RIDES.cur!==RIDES.raceRide)return;
  if(R.state==="count"||R.state==="race")return;
  raceGrid();R.state="count";R.t=0;R.beep=-1;log("LØBET STARTER");
}
function raceLeave(){
  const R=RIDES.race;if(!R)return;
  if(R.state==="count"||(R.state==="race"&&R.me.v>2)){
    /* stopping the race is allowed: the kart is put back on the grid */
    raceGrid();
  }
  const c=Math.cos(R.me.yaw), s=Math.sin(R.me.yaw);
  rideStepOff(R.me.x+c*1.8,R.me.z-s*1.8);
}
/* how far round a kart is: the nearest point of the curve to it */
function raceNearest(T,x,z,hint){
  let best=0,bd=1e9;
  for(let j=-12;j<=12;j++){
    const i=((Math.round(hint)+j)%T.n+T.n)%T.n, p=T.P[i], d=(p.x-x)*(p.x-x)+(p.z-z)*(p.z-z);
    if(d<bd){bd=d;best=i;}
  }
  return {i:best,d:Math.sqrt(bd)};
}
function raceUpdate(dt){
  const R=RIDES.race;if(!R)return;
  const T=R.T, q=R.tmp, mine=RIDES.cur===RIDES.raceRide, me=R.me;
  if(R.state==="count"){
    R.t+=dt;
    const b=Math.floor(R.t);
    if(b!==R.beep&&b<3){R.beep=b;Audio_.click();if(mine)showMsg(String(3-b),1);}
    if(R.t>=3){R.state="race";R.t=0;Audio_.ok();if(mine)showMsg("KØR!",1.5);}
  }
  if(R.state==="race"||R.state==="done"){
    R.t+=dt;
    for(const k of R.karts){
      if(k.ai){
        /* they keep to their own line, slow for the bends, and wait a little for whoever is behind */
        rideAt(T,k.u+7,q);const ahead=q.yaw;rideAt(T,k.u,q);
        let bend=ahead-q.yaw;bend=Math.abs(Math.atan2(Math.sin(bend),Math.cos(bend)));
        let top=k.top*(1-Math.min(.34,bend*.5));
        if(!k.done&&!me.done)top*=THREE.MathUtils.clamp(1-(k.prog-me.prog)*T.seg*.004,.86,1.1);
        if(k.done)top=Math.min(top,5);
        k.v+=(top-k.v)*Math.min(1,dt*1.6);
        k.u+=k.v*dt/T.seg;
        rideAt(T,k.u,q);
        k.yaw=q.yaw;k.x=q.x+Math.cos(q.yaw)*k.lat;k.z=q.z-Math.sin(q.yaw)*k.lat;
        k.prog=k.u;
      }else if(mine){
        const u=ufoSteerInput(k);UFO.stick=0;
        const near=raceNearest(T,k.x,k.z,k.u);
        const on=near.d<RACE_W/2+.3;
        let top=me.done?0:(on?k.top:6.5);
        k.v+=(top-k.v)*Math.min(1,dt*(top>k.v?1.3:2.6));
        k.yaw-=u*1.55*Math.min(1,k.v/7)*dt;
        k.turn=(k.turn||0)+(u-(k.turn||0))*Math.min(1,dt*8);
        k.x-=Math.sin(k.yaw)*k.v*dt;k.z-=Math.cos(k.yaw)*k.v*dt;
        /* a long way off the road it is turned gently back toward it */
        if(near.d>15){const p=T.P[near.i];k.x+=(p.x-k.x)*dt*.8;k.z+=(p.z-k.z)*dt*.8;}
        const p2={x:k.x,z:k.z};cityResolve(p2,.8,0);k.x=p2.x;k.z=p2.z;
        /* progress only counts forwards, a lap at a time */
        let d=near.i-(((Math.round(k.u)%T.n)+T.n)%T.n);
        if(d>T.n/2)d-=T.n;if(d<-T.n/2)d+=T.n;
        k.u+=d;k.prog=Math.max(k.prog,k.u);
      }
      const lap=Math.floor((k.prog-RACE_START)/T.n);
      if(lap>k.lap&&!k.done){
        k.lap=lap;
        if(lap>=RACE_LAPS){k.done=R.t;
          if(k===me){R.place=racePlace();R.state="done";Audio_.fanfare();
            showMsg(R.place===1?"DU VANDT! Nummer 1 af 4!":"I mål som nummer "+R.place+" af 4. Prøv igen med START LØB!",9);
            log("I MÅL: NR. "+R.place);}
        }else if(k===me){Audio_.ok();showMsg("Omgang "+(lap+1)+" af "+RACE_LAPS,2.5);}
      }
      k.g.position.set(k.x,0,k.z);k.g.rotation.y=k.yaw;
    }
    raceDash();
  }else raceDash();
  if(me.wheel)me.wheel.rotation.z=-(me.turn||0)*1.4;
  R.sign.visible=!mine&&!aboard();
  if(R.sign.visible){R.sign.position.set(me.x,0,me.z);
    R.sign.userData.sign.rotation.y=Math.atan2(WALK.pos.x-me.x,WALK.pos.z-me.z);}
  R.go.hit.visible=R.out.hit.visible=mine;
  const busy=R.state==="count"||R.state==="race";
  R.go.set(busy?"KØR!":"START LØB",busy?"#3a3a3a":"#14603f",busy?"#c8c8c8":"#d9ffe9");
  R.out.set("STÅ UD","#0b2434","#8fd8ff");
}
RIDES.raceRide={
  ride(dt){
    const k=RIDES.race.me;
    rideCarry(k.x,cityGroundH(k.x,k.z)-.12,k.z,k.yaw);
    /* narrow for a bend, and a little for speed alone */
    rideTunnel(dt,Math.max(Math.abs(k.turn||0)*Math.min(1,k.v/6)*1.1,(k.v-9)/11));
    rideFrameEnd(dt,0,k.v);
  },
  leave(){raceLeave();},
  bar(add){
    const R=RIDES.race, busy=R.state==="count"||R.state==="race";
    if(!busy)add(mkBtn("START LØB","lit",()=>raceStart()));
    add(mkHold("◀ DREJ","ArrowLeft"));add(mkHold("DREJ ▶","ArrowRight"));
    add(mkBtn("STÅ UD","",()=>raceLeave()));
  },
  sig(){return "r"+RIDES.race.state;}
};

/* ---------- both ---------- */
function ridesStatic(){
  RIDES.coaster=RIDES.race=null;
  if(CITY.site==="so")coasterStatic();else raceStatic();
}
function ridesBuild(){
  RIDES.cur=null;
  if(CITY.site==="so")coasterBuild();else raceBuild();
}
function ridesUpdate(dt){
  if(RIDES.coaster)coasterUpdate(dt);
  if(RIDES.race)raceUpdate(dt);
  if(!aboard())rideTunnel(dt,0);
  cityLite(!!RIDES.cur);              /* a race or a coaster run is drawn in the plain quality */
}
function ridesNear(){
  if(aboard()||!WALK.active)return null;
  const C=RIDES.coaster, R=RIDES.race;
  if(C&&C.state==="station"&&Math.hypot(WALK.pos.x-C.cars[0].position.x,WALK.pos.z-C.cars[0].position.z)<9)return "c";
  if(R&&Math.hypot(WALK.pos.x-R.me.x,WALK.pos.z-R.me.z)<9)return "r";
  return null;
}
