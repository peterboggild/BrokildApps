/* ===================================================================
 * ufo.js — flying saucers to borrow. Two stand by the landing pad in
 * each town. GÅ IND, press START and it lifts off by itself; the wheel
 * (or the right stick, or the arrow keys) turns it, and that is all
 * there is to flying it. Press the button again and it finds a clear
 * spot and lands itself. One more button flies it to the other town.
 *
 * Inlined into index.html by inline.js, after prik.js.
 *
 * While you ride, the game's own "walker" is simply carried along at the
 * saucer's seat, so everything that works on foot (Prik, the cards, the
 * binoculars) works on board.
 * =================================================================== */
/* What you are riding when it is not a saucer: the coaster or a kart. */
const RIDES={cur:null,coaster:null,race:null};
function aboard(){return UFO.in!==null||!!RIDES.cur;}
const UFO={off:{x:0,z:0},list:[],in:null,stick:0,tap:0,tapT:0,flash:null,warned:0,sig:""};
const UFO_SPOTS=[[-25.5,-7.5,-.5],[25.5,-7.5,.5]];
const UFO_ALT=14, UFO_SPEED=16, UFO_FLOOR=.55;

function ufoLabel(text,bg,ink,w){
  return new THREE.MeshBasicMaterial({map:tex(labelCanvas(text,{w:w||256,h:112,size:w?40:46,weight:800,
    bg:bg,border:ink,color:ink,glow:false})),toneMapped:false});
}
function ufoMake(i){
  const sp=UFO_SPOTS[i], g=new THREE.Group();
  const lam=(c,e)=>new THREE.MeshLambertMaterial({color:c,emissive:e||0x000000});
  const lit=c=>new THREE.MeshBasicMaterial({color:c,toneMapped:false});
  const add=(geo,mat,x,y,z)=>{const m=new THREE.Mesh(geo,mat);m.position.set(x||0,y||0,z||0);g.add(m);return m;};
  const col=i?0x8ad0ff:0xffb0e0;
  const hull=add(new THREE.SphereGeometry(2.5,30,12),lam(0xcfc8ee,0x1c1838),0,.72,0);hull.scale.y=.2;
  const belly=add(new THREE.SphereGeometry(1.5,20,8),lam(0x7a70a8,0x141028),0,.42,0);belly.scale.y=.3;
  const ring=add(new THREE.TorusGeometry(2.42,.07,6,36),lit(col),0,.74,0);ring.rotation.x=Math.PI/2;
  const lamps=[];
  for(let k=0;k<8;k++){
    const a=k/8*Math.PI*2;
    lamps.push(add(new THREE.SphereGeometry(.11,8,6),lit(k%2?0xfff0a0:0x8affe0),Math.sin(a)*2.05,.92,Math.cos(a)*2.05));
  }
  add(new THREE.CylinderGeometry(1.55,1.55,.06,24),lam(0x3a3460),0,UFO_FLOOR,0);          // the floor
  const wall=add(new THREE.CylinderGeometry(1.6,1.6,.55,24,1,true),
    new THREE.MeshLambertMaterial({color:0xe8e2ff,side:THREE.DoubleSide}),0,UFO_FLOOR+.28,0);
  const glass=add(new THREE.SphereGeometry(1.62,24,10,0,Math.PI*2,0,Math.PI/2),
    new THREE.MeshBasicMaterial({color:0xbff6ff,transparent:true,opacity:.14,side:THREE.DoubleSide,depthWrite:false}),0,UFO_FLOOR+.5,0);
  glass.scale.y=1.25;glass.renderOrder=3;
  add(new THREE.TorusGeometry(1.6,.05,6,30),lit(col),0,UFO_FLOOR+.56,0).rotation.x=Math.PI/2;
  for(let k=0;k<3;k++){                                                                    // legs
    const a=k/3*Math.PI*2+.5, leg=add(new THREE.CylinderGeometry(.06,.06,.9,8),lam(0x8a84b0),Math.sin(a)*1.5,.3,Math.cos(a)*1.5);
    leg.rotation.set(Math.cos(a)*.5,0,-Math.sin(a)*.5);
    add(new THREE.CylinderGeometry(.2,.2,.05,10),lam(0x8a84b0),Math.sin(a)*1.72,.03,Math.cos(a)*1.72);
  }
  add(new THREE.BoxGeometry(.7,.42,.5),lam(0x5cc8b8),0,UFO_FLOOR+.24,.75);                 // a seat behind you
  /* the desk: a wheel and three buttons, all within a child's reach */
  const Y=UFO_FLOOR+.60;
  const desk=add(new THREE.BoxGeometry(1.5,.07,.42),lam(0x4a4478),0,Y-.06,-.78);desk.rotation.x=.5;
  const wheel=new THREE.Group();wheel.position.set(0,Y+.1,-.62);wheel.rotation.x=-.55;g.add(wheel);
  wheel.add(new THREE.Mesh(new THREE.TorusGeometry(.19,.028,8,24),lam(0x2a2440)));
  for(let k=0;k<3;k++){const sp2=new THREE.Mesh(new THREE.BoxGeometry(.035,.19,.03),lam(0x2a2440));
    sp2.rotation.z=k*2.094;sp2.position.set(-Math.sin(k*2.094)*.095,Math.cos(k*2.094)*.095,0);wheel.add(sp2);}
  wheel.add(new THREE.Mesh(new THREE.SphereGeometry(.05,10,8),lit(0xffd34d)));
  add(new THREE.CylinderGeometry(.03,.03,.3,8),lam(0x2a2440),0,Y-.02,-.68).rotation.x=-.55+Math.PI/2;
  const btn=(x,y,z,w)=>{
    const m=add(new THREE.PlaneGeometry(w,.12),ufoLabel("…","#14603f","#d9ffe9"),x,y,z);m.rotation.x=-.55;
    const hit=add(new THREE.BoxGeometry(w+.06,.18,.14),new THREE.MeshBasicMaterial({visible:false}),x,y,z);
    hit.rotation.x=-.55;hit.userData.glow=[w+.03,.14];
    return {face:m,hit:hit,text:""};
  };
  const s={i:i,g:g,x:sp[0],y:0,z:sp[1],yaw:sp[2],v:0,vy:0,on:false,landing:false,spot:null,auto:null,
    wheel:wheel,turn:0,ring:ring,lamps:lamps,solid:{x:sp[0],z:sp[1],r:2.3,hi:2.4},
    start:btn(-.48,Y+.06,-.66,.3),leave:btn(.48,Y+.06,-.66,.3),hop:btn(0,Y+.33,-.86,.62)};
  makeInteractive(s.start.hit,{poke:.13,onPress:()=>ufoToggle()});
  makeInteractive(s.leave.hit,{poke:.13,onPress:()=>ufoLeave()});
  makeInteractive(s.hop.hit,{poke:.14,onPress:()=>ufoHop()});
  /* GÅ IND: a sign over it, and the whole saucer is the button */
  const sign=add(new THREE.PlaneGeometry(1.5,.5),
    new THREE.MeshBasicMaterial({map:tex(labelCanvas("GÅ IND",{w:384,h:128,size:72,weight:800,bg:"#06131d",border:"#6affd8",color:"#8affd8"})),
      toneMapped:false,side:THREE.DoubleSide}),0,3.15,0);
  const door=add(new THREE.SphereGeometry(2.7,10,8),new THREE.MeshBasicMaterial({visible:false}),0,1.1,0);
  makeInteractive(door,{poke:1.3,onPress:()=>ufoEnter(i)});
  s.sign=sign;s.door=door;
  CITY.circles.push(s.solid);
  CITY.root.add(g);
  return s;
}
function ufoBuild(){
  UFO.list=[ufoMake(0),ufoMake(1)];
  if(!UFO.flash){
    UFO.flash=new THREE.Mesh(new THREE.PlaneGeometry(6,6),new THREE.MeshBasicMaterial({color:0xffffff,transparent:true,
      opacity:0,depthTest:false,depthWrite:false,toneMapped:false,fog:false}));
    UFO.flash.position.z=-.3;UFO.flash.renderOrder=985;UFO.flash.visible=false;camera.add(UFO.flash);
  }
}
function ufoMine(){return UFO.in===null?null:UFO.list[UFO.in];}
function ufoLanded(s){return !s.on&&!s.landing&&!s.auto;}

/* ---------- getting in and out ---------- */
function ufoEnter(i){
  if(aboard()||!WALK.active)return;
  const s=UFO.list[i];if(!s)return;
  if(Math.hypot(WALK.pos.x-s.x,WALK.pos.z-s.z)>REACH){showMsg("Gå tættere på ufoen.",3);return;}
  blink(()=>{
    const hp=prikHead().world.pos;UFO.off.x=hp.x;UFO.off.z=hp.z;
    UFO.in=i;WALK.fly=false;WALK.air=false;WALK.vy=0;Audio_.jetStop();
    ufoCarry(s);
  });
  Audio_.ok();log("OM BORD PÅ UFOEN");
  showMsg("Tryk START, så letter ufoen selv. Drej med rattet"+(renderer.xr.isPresenting?" eller højre pind":" eller piletasterne")+".",9);
}
function ufoLeave(){
  const s=ufoMine();if(!s)return;
  if(!ufoLanded(s)){showMsg("Land først: tryk på LAND, så lander ufoen selv.",4);Audio_.bad();return;}
  const p={x:s.x+Math.cos(s.yaw)*3.4,z:s.z-Math.sin(s.yaw)*3.4};
  cityResolve(p,.5,0);
  blink(()=>{UFO.in=null;WALK.pos.set(p.x,cityGroundH(p.x,p.z)+WALK.eye,p.z);CITY.last=null;});
  Audio_.click();log("UDE AF UFOEN");
}
function ufoToggle(){
  const s=ufoMine();if(!s||s.auto)return;
  if(s.on||s.landing){if(s.on)ufoLand(s);return;}
  s.on=true;s.landing=false;s.solid.hi=0;
  Audio_.jetStart();Audio_.ok();log("UFOEN LETTER");
  showMsg("Ufoen letter. Drej, hvor du vil hen. Tryk LAND, når du vil ned.",6);
}
/* Down again, by itself, on the nearest clear ground: not on a roof, not
 * in the lake, not on top of the spaceship. */
function ufoLand(s,at){
  const p=at?{x:at[0],z:at[1]}:{x:s.x,z:s.z};
  for(let k=0;k<4;k++){
    const h=cityHouseAt(p.x,p.z);
    if(h){const dx=p.x-h.x,dz=p.z-h.z,L=Math.hypot(dx,dz)||1;p.x=h.x+dx/L*(h.reach+3.4);p.z=h.z+dz/L*(h.reach+3.4);}
    const d=Math.hypot(p.x,p.z);
    if(d<12.5){const k2=12.5/(d||1);p.x=(p.x||.1)*k2;p.z=(p.z||12.5)*(d?k2:1);}
    cityResolve(p,2.9,0);
  }
  s.on=false;s.landing=true;s.spot=p;
  log("UFOEN LANDER");showMsg("Ufoen lander selv.",4);
}
/* The other town, in one go. */
function ufoHop(){
  const s=ufoMine();if(!s||s.auto||s.landing)return;
  const to=CITY.site==="so"?"lys":"so";
  s.on=true;s.solid.hi=0;s.auto={t:0,to:to,phase:1};
  Audio_.jetStart();Audio_.whoosh();log("UFO TIL "+CITY_SITES[to].name.toUpperCase());
  showMsg("Hold fast! Ufoen flyver til "+CITY_SITES[to].name+".",5);
}

/* ---------- flying ---------- */
function ufoCarry(s){
  /* The game's eye is already a seated head's height above WALK.pos, so
   * the walker's own eye height is not added again: that put the pilot's
   * head out through the roof. */
  /* And the head is not over WALK.pos either (the pilot's seat is off to
   * one side of it), so the saucer is put under where the head was when
   * you got in; after that you may move about the cabin as you like. */
  const c=Math.cos(s.yaw), si=Math.sin(s.yaw), o=UFO.off;
  WALK.pos.set(s.x-(o.x*c+o.z*si),s.y+UFO_FLOOR+.1,s.z-(-o.x*si+o.z*c));WALK.yaw=s.yaw;
  WALK.air=false;WALK.fly=false;WALK.vy=0;WALK.hx=WALK.hz=0;
}
function ufoSteerInput(s){
  let u=0;
  if(keys.ArrowLeft||keys.KeyA)u-=1;
  if(keys.ArrowRight||keys.KeyD)u+=1;
  if(UFO.tapT>0)u+=UFO.tap;
  if(Math.abs(UFO.stick)>.15)u+=UFO.stick;
  /* the wheel itself: hold it with the grip and turn your hand round it */
  let held=false;
  for(const c of controllers){
    if(!c.userData.squeeze)continue;
    const p=s.wheel.worldToLocal(new THREE.Vector3().setFromMatrixPosition(c.matrixWorld));
    if(c.userData.ufoGrip===undefined){if(p.length()>.34)continue;c.userData.ufoGrip=Math.atan2(p.x,p.y);}
    let d=Math.atan2(p.x,p.y)-c.userData.ufoGrip;
    d=Math.atan2(Math.sin(d),Math.cos(d));
    u+=THREE.MathUtils.clamp(d*1.4,-1,1);held=true;
  }
  if(!held)for(const c of controllers)c.userData.ufoGrip=undefined;
  else for(const c of controllers)if(!c.userData.squeeze)c.userData.ufoGrip=undefined;
  return THREE.MathUtils.clamp(u,-1,1);
}
function ufoRide(dt){
  const s=ufoMine();
  if(!s){UFO.in=null;return;}
  UFO.tapT-=dt;
  let u=ufoSteerInput(s), speed=UFO_SPEED, alt=UFO_ALT, climb=5;
  UFO.stick=0;
  if(s.auto){
    const A=s.auto;A.t+=dt;u=0;
    if(A.phase===1){
      speed=46;alt=80;climb=24;
      UFO.flash.visible=true;UFO.flash.material.opacity=THREE.MathUtils.clamp((A.t-2.1)/1.0,0,1);
      if(A.t>=3.2){
        /* the white-out hides the old town being taken down and the new one put up */
        CITY.site=A.to;cityBuild();
        const n=UFO.list[UFO.in];
        n.x=-150;n.z=80;n.y=80;n.v=46;n.on=true;n.solid.hi=0;
        n.auto={t:0,to:A.to,phase:2};
        n.yaw=Math.atan2(-(n.solid.x-n.x),-(n.solid.z-n.z));
        ufoCarry(n);showMsg("Velkommen til "+citySite().name+"!",6);
        return;
      }
    }else{
      UFO.flash.material.opacity=THREE.MathUtils.clamp(1-A.t/1.2,0,1);UFO.flash.visible=UFO.flash.material.opacity>0;
      const home=UFO_SPOTS[s.i], dx=home[0]-s.x, dz=home[1]-s.z, d=Math.hypot(dx,dz);
      let want=Math.atan2(-dx,-dz)-s.yaw;want=Math.atan2(Math.sin(want),Math.cos(want));
      u=THREE.MathUtils.clamp(-want*2.2,-1,1);
      speed=d>70?44:Math.max(7,d*.45);alt=d>110?80:UFO_ALT;climb=20;
      if(d<3.5){s.auto=null;ufoLand(s,[home[0],home[1]]);}
    }
  }
  if(s.on){
    /* out past the edge of town it turns for home by itself */
    const far=Math.hypot(s.x,s.z+70);
    if(!s.auto&&far>290){
      let want=Math.atan2(s.x,s.z+70)-s.yaw;want=Math.atan2(Math.sin(want),Math.cos(want));
      u=THREE.MathUtils.clamp(-want*2,-1,1);
      if(performance.now()-UFO.warned>12000){UFO.warned=performance.now();
        showMsg("Ufoen vender om. Tryk på knappen for at flyve til den anden by.",5);}
    }
    s.v+=(speed-s.v)*Math.min(1,dt*(speed>s.v?.9:2.5));
    s.yaw-=u*.95*dt;
    s.vy+=((alt-s.y)*1.4-s.vy)*Math.min(1,dt*3);
    s.vy=THREE.MathUtils.clamp(s.vy,-climb,climb);
    s.y=Math.max(0,s.y+s.vy*dt);
  }else if(s.landing){
    /* over the spot first, then straight down */
    const dx=s.spot.x-s.x, dz=s.spot.z-s.z, d=Math.hypot(dx,dz);
    s.v=0;
    if(d>.15){const step=Math.min(d,9*dt);s.x+=dx/d*step;s.z+=dz/d*step;}
    else{
      s.y=Math.max(0,s.y-Math.min(5,2+s.y*.6)*dt);
      if(s.y<=0){s.landing=false;s.vy=0;s.solid.x=s.x;s.solid.z=s.z;s.solid.hi=2.4;
        Audio_.jetStop();Audio_.ok();log("UFOEN ER LANDET");
        showMsg("Landet. Tryk STÅ UD, eller START for at flyve igen.",6);}
    }
  }
  if(s.on&&s.v>0){
    s.x-=Math.sin(s.yaw)*s.v*dt;s.z-=Math.cos(s.yaw)*s.v*dt;
    const p={x:s.x,z:s.z};cityResolve(p,2.6,s.y);s.x=p.x;s.z=p.z;
  }
  s.turn+=(u-s.turn)*Math.min(1,dt*8);
  ufoCarry(s);
  rideTunnel(dt,Math.max(Math.abs(s.turn)*(s.on?1:0),(s.v-22)/24));
  /* what walking does at the end of every frame, done here for it */
  ensureChunks(terrainKey,s.x,s.z);
  enterMark.visible=false;tpMark.group.visible=false;
  updateLimb(dt,Math.max(0,s.y),1);
  Audio_.engine(.02,0);Audio_.wind(.25+s.v*.02,12);
  vignette.material.opacity=0;vignette.visible=false;
  shaker.position.set(0,0,0);
  syncWorld();
}
/* Every frame in town: where each saucer is, its lamps, its buttons. */
function ufoUpdate(dt){
  if(!UFO.list.length)return;
  const t=CITY.t, mine=ufoMine();
  UFO.list.forEach(s=>{
    const fly=s.y>0.01;
    s.g.position.set(s.x,s.y+(fly?Math.sin(t*2+s.i)*.06:0),s.z);
    s.g.rotation.set(0,s.yaw,fly?-s.turn*.12:0);
    s.wheel.rotation.z=-s.turn*1.3;
    s.lamps.forEach((m,k)=>{m.scale.setScalar((s.on||s.landing)?(.7+.6*((Math.floor(t*6)+k)%4===0?1:0)):.8);});
    const riding=s===mine;
    s.g.visible=riding||!CITY.lite;             /* parked saucers are not drawn during a race */
    s.sign.visible=!riding&&!aboard();s.door.visible=s.sign.visible;
    if(s.sign.visible)s.sign.rotation.y=Math.atan2(WALK.pos.x-s.x,WALK.pos.z-s.z)-s.yaw;
    for(const b of [s.start,s.leave,s.hop])b.hit.visible=riding;
    const set=(b,text,bg,ink,w)=>{if(b.text===text+bg)return;b.text=text+bg;
      if(b.face.material.map)b.face.material.map.dispose();b.face.material.dispose();b.face.material=ufoLabel(text,bg,ink,w);};
    set(s.start,s.on?"LAND":(s.landing?"LANDER":"START"),s.on?"#5a1a1a":(s.landing?"#3a3a3a":"#14603f"),s.on?"#ffd9d9":"#d9ffe9");
    set(s.leave,"STÅ UD",ufoLanded(s)?"#0b2434":"#20242c",ufoLanded(s)?"#8fd8ff":"#566070");
    set(s.hop,"FLYV TIL "+CITY_SITES[CITY.site==="so"?"lys":"so"].name.toUpperCase(),"#3a2466","#e8d8ff",512);
  });
  if(!mine&&UFO.flash&&UFO.flash.visible){UFO.flash.material.opacity-=dt;if(UFO.flash.material.opacity<=0)UFO.flash.visible=false;}
}
/* For the buttons on a flat screen. */
function ufoNear(){
  if(aboard()||!WALK.active)return -1;
  let best=-1,bd=8;
  UFO.list.forEach((s,i)=>{const d=Math.hypot(WALK.pos.x-s.x,WALK.pos.z-s.z);if(d<bd){bd=d;best=i;}});
  return best;
}
function ufoSig(){
  const s=ufoMine();
  return (terrainKey==="city"?1:0)+"u"+(s?UFO.in+(s.on?"f":s.landing?"l":s.auto?"a":"g"):"n"+ufoNear())+CITY.site+
    (RIDES.cur?RIDES.cur.sig():"n"+ridesNear());
}
function ufoTouchbar(add){
  if(terrainKey!=="city")return false;
  if(RIDES.cur){RIDES.cur.bar(add);return true;}
  const s=ufoMine();
  if(!s){
    const n=ufoNear(), r=ridesNear();
    if(n>=0)add(mkBtn("GÅ IND I UFOEN","lit",()=>ufoEnter(n)));
    if(r==="c")add(mkBtn("GÅ IND I RUTSJEBANEN","lit",()=>coasterBoard()));
    if(r==="r")add(mkBtn("GÅ IND I RACERBILEN","lit",()=>raceBoard()));
    return false;
  }
  add(mkBtn(s.on?"LAND":(s.landing?"LANDER …":"START"),"lit",()=>ufoToggle()));
  add(mkHold("◀ DREJ","ArrowLeft"));add(mkHold("DREJ ▶","ArrowRight"));
  add(mkBtn("FLYV TIL "+CITY_SITES[CITY.site==="so"?"lys":"so"].name.toUpperCase(),"",()=>ufoHop()));
  if(ufoLanded(s))add(mkBtn("STÅ UD","",()=>ufoLeave()));
  return true;
}
