/* ===================================================================
 * prik.js — PRIK, the translator who becomes a friend, and the
 * binoculars he gives away.
 *
 * Inlined into index.html by inline.js, after city.js.
 *
 * The friendship is remembered in the browser. Open the page with
 * ?nyven to forget it and start over.
 *
 *   stage 0  translator only; after three residents he says his name
 *   stage 1  find his three light pearls        -> a friendship band
 *   stage 2  show him the music house and library -> the binoculars
 *   stage 3  find his balloon with them          -> fireworks
 *   stage 4  best friends; press him for more fireworks
 * =================================================================== */
const PRIK_KEY="guldplaneten.prik.v1";
const PRIK={data:{tr:false,stage:0,chats:[],pearls:[],seen:[]},body:null,hit:null,bubble:null,
  queue:[],t:0,hold:0,wait:0,pos:new THREE.Vector3(),placed:false,cool:0,band:null,
  pearls:null,balloon:null,find:0,fire:null,fireT:0,fireN:0,nag:0};
(function(){
  try{
    if(/[?&]nyven\b/.test(location.search))localStorage.removeItem(PRIK_KEY);
    const s=JSON.parse(localStorage.getItem(PRIK_KEY)||"null");
    if(s&&typeof s.stage==="number")Object.assign(PRIK.data,s);
  }catch(e){}
})();
function prikSave(){try{localStorage.setItem(PRIK_KEY,JSON.stringify(PRIK.data));}catch(e){}}

/* ---------- talking ---------- */
function prikSay(){
  for(const k of arguments)PRIK.queue.push(CITY_LINES.prik[k]);
}
function prikSayText(t){PRIK.queue.push(t);}
function prikDraw(text){
  const B=PRIK.bubble,g=B.g,W=640,H=240,n=Math.min(3,Math.max(0,PRIK.data.stage-1));
  g.clearRect(0,0,W,H);
  g.fillStyle="rgba(12,48,52,.95)";g.strokeStyle="#6affd8";g.lineWidth=7;
  g.beginPath();g.rect(6,6,W-12,H-12);g.fill();g.stroke();
  g.textAlign="center";g.textBaseline="middle";
  g.font='700 26px "Chivo Mono", monospace';g.fillStyle="#ffb0d0";
  g.fillText(PRIK.data.stage?("PRIK  "+"♥".repeat(n)+"♡".repeat(3-n)):"PRIK",W/2,36);
  g.fillStyle="#fffaf0";g.font='600 38px "Chivo Mono", monospace';
  const lines=[];let line="";
  for(const w of text.split(" ")){
    const t=line?line+" "+w:w;
    if(g.measureText(t).width>W-60&&line){lines.push(line);line=w;}else line=t;
  }
  lines.push(line);
  lines.slice(0,3).forEach((l,i)=>g.fillText(l,W/2,132-(lines.length-1)*24+i*48));
  B.mesh.material.map.needsUpdate=true;
}

/* ---------- what he looks like ---------- */
function prikBuild(){
  const g=new THREE.Group();g.visible=false;g.scale.setScalar(.8);headYaw.add(g);
  const ball=(r,c,x,y,z)=>{const m=new THREE.Mesh(new THREE.SphereGeometry(r,18,14),
    new THREE.MeshBasicMaterial({color:c,toneMapped:false}));m.position.set(x,y,z);g.add(m);return m;};
  ball(.075,0x3fd8c0,0,0,0);
  ball(.036,0xffffff,0,.008,.057);
  PRIK.pupil=ball(.017,0x3a1a6a,0,.008,.089);
  ball(.006,0xffffff,.006,.016,.104);
  ball(.014,0xff8ab8,-.046,-.022,.052);ball(.014,0xff8ab8,.046,-.022,.052);
  ball(.006,0xd8c8ff,0,.095,0);ball(.018,0xffe070,0,.125,0);
  const hit=new THREE.Mesh(new THREE.SphereGeometry(.12,8,6),new THREE.MeshBasicMaterial({visible:false}));
  g.add(hit);makeInteractive(hit,{poke:.13,onPress:()=>prikPress()});
  PRIK.body=g;
  const c=cvs(640,240);
  const m=new THREE.Mesh(new THREE.PlaneGeometry(.52,.195),
    new THREE.MeshBasicMaterial({map:tex(c),transparent:true,depthTest:false,depthWrite:false,toneMapped:false}));
  m.renderOrder=61;m.visible=false;headYaw.add(m);
  PRIK.bubble={mesh:m,g:c.getContext("2d")};
}
/* Where your head is, in the space your hands live in. */
const _pkP=new THREE.Vector3(),_pkQ=new THREE.Quaternion(),_pkS=new THREE.Vector3(),_pkF=new THREE.Vector3();
function prikHead(){
  /* In a headset ask the XR camera: asking the ordinary one to update
   * itself applies the cockpit's offset a second time. */
  if(renderer.xr.isPresenting)renderer.xr.getCamera(camera).matrixWorld.decompose(_pkP,_pkQ,_pkS);
  else{camera.getWorldPosition(_pkP);camera.getWorldQuaternion(_pkQ);}
  const world_={pos:_pkP.clone(),quat:_pkQ.clone()};
  const inv=headYaw.getWorldQuaternion(new THREE.Quaternion()).invert();
  const pos=headYaw.worldToLocal(_pkP.clone()), quat=inv.multiply(_pkQ.clone());
  _pkF.set(0,0,-1).applyQuaternion(quat);
  return {pos:pos,quat:quat,yaw:Math.atan2(-_pkF.x,-_pkF.z),world:world_};
}
function prikBeside(h,x,y,z){
  return new THREE.Vector3(x,y,z).applyAxisAngle(new THREE.Vector3(0,1,0),h.yaw).add(h.pos);
}

/* ---------- the friendship ---------- */
function prikHeard(i){
  if(PRIK.data.stage!==0)return;
  if(PRIK.data.chats.indexOf(i)<0){PRIK.data.chats.push(i);prikSave();}
  if(PRIK.data.chats.length>=3&&PRIK.wait<=0)PRIK.wait=4;
}
function prikInviteCard(g,W,H){
  g.clearRect(0,0,W,H);
  g.fillStyle="#08262c";g.fillRect(0,0,W,H);
  g.strokeStyle="#6affd8";g.lineWidth=8;g.strokeRect(10,10,W-20,H-20);
  g.fillStyle="#3fd8c0";g.beginPath();g.arc(W/2,190,110,0,7);g.fill();
  g.fillStyle="#fff";g.beginPath();g.arc(W/2,180,52,0,7);g.fill();
  g.fillStyle="#3a1a6a";g.beginPath();g.arc(W/2,184,26,0,7);g.fill();
  g.textAlign="center";g.textBaseline="middle";
  g.fillStyle="#fffaf0";g.font="800 54px 'Bricolage Grotesque', sans-serif";
  g.fillText("VIL DU VÆRE VENNER",W/2,366);g.fillText("MED PRIK?",W/2,430);
  drawCardButton(g,352,522,"JA","#14603f","#3fe08a","#d9ffe9");
  drawCardButton(g,672,522,"NEJ","#3a1a1a","#c06a6a","#ffd9d9");
}
function prikInvite(){
  prikSay(24);
  showChoice(prikInviteCard,()=>{
    PRIK.data.stage=1;prikSave();PRIK.queue.length=0;
    prikSay(2,4);log("PRIK ER DIN VEN");
  },()=>{PRIK.queue.length=0;prikSay(3);PRIK.nag=45;});
  overlay.ask={text:CITY_LINES.prik[24],role:"prik"};
}
function prikGift(stage){
  PRIK.data.stage=stage;prikSave();Audio_.fanfare();
  log("GAVE FRA PRIK");
}
function prikPress(){
  if(PRIK.cool>0)return;
  PRIK.cool=1;PRIK.queue.length=0;PRIK.t=PRIK.hold=0;
  const s=PRIK.data.stage;
  if(terrainKey!=="city"){prikSay(s===0?20:(s<4?21:22));return;}
  const errand=taleGoalLine();                /* press him and he says what you were asked to do */
  if(errand){prikSayText(errand);return;}
  if(s===0){
    if(PRIK.data.chats.length>=3)prikInvite();else prikSay(5);
  }else if(s===1)prikSay(4);
  else if(s===2)prikSay(9);
  else if(s===3)prikSay(15,16);
  else{prikSay(19);prikFireworks();}
}
function prikObjective(){
  const errand=taleObjective();if(errand)return errand;
  const s=PRIK.data.stage;
  if(s===1)return "FIND PRIKS LYSPERLER  "+PRIK.data.pearls.length+"/3";
  if(s===2)return "VIS PRIK MUSIKHUSET OG BIBLIOTEKET  "+PRIK.data.seen.length+"/2";
  if(s===3)return "FIND BALLONEN MED KIKKERTEN";
  return null;
}

/* ---------- things that live in the town ---------- */
let _prikGlow=null;
function prikGlowTex(){
  if(_prikGlow)return _prikGlow;
  const c=cvs(128,128), g=c.getContext("2d"), r=g.createRadialGradient(64,64,0,64,64,64);
  r.addColorStop(0,"rgba(255,255,255,1)");r.addColorStop(.18,"rgba(255,255,255,.7)");
  r.addColorStop(.45,"rgba(255,255,255,.22)");r.addColorStop(1,"rgba(255,255,255,0)");
  g.fillStyle=r;g.fillRect(0,0,128,128);
  return _prikGlow=tex(c);
}
function prikTownBuild(){
  const lit=c=>new THREE.MeshBasicMaterial({color:c,toneMapped:false,fog:false});
  const at=(type,lx,lz)=>{const h=CITY.houses.find(h=>h.type===type);return cityWorld(h.x,h.z,h.ry,lx,lz(h));};
  const spots=[at("baker",0,h=>-h.front-1.6),{x:citySite().pearl.x,z:citySite().pearl.z},at("school",1.2,h=>.6)];
  PRIK.pearls=spots.map(p=>{
    cityResolve(p,.5);
    const g=new THREE.Group();g.position.set(p.x,0,p.z);
    const orb=new THREE.Mesh(new THREE.SphereGeometry(.24,18,14),lit(0xfff8c8));orb.position.y=1;g.add(orb);
    /* a pearl of light should look like one: a glow round it that you can
     * see from across the square, a fainter one that shows through walls,
     * and its light on the ground */
    const sp=(size,op,through)=>{
      const m=new THREE.Sprite(new THREE.SpriteMaterial({map:prikGlowTex(),color:0xffe890,transparent:true,opacity:op,
        depthWrite:false,depthTest:!through,blending:THREE.AdditiveBlending,toneMapped:false,fog:false}));
      m.scale.setScalar(size);m.userData.size=size;m.renderOrder=through?6:5;orb.add(m);return m;
    };
    const glow=[sp(2.6,.95,false),sp(1.2,1,false),sp(3.4,.3,true)];
    const pool=new THREE.Mesh(new THREE.CircleGeometry(2.6,24),new THREE.MeshBasicMaterial({map:prikGlowTex(),color:0xffe890,
      transparent:true,opacity:.6,depthWrite:false,blending:THREE.AdditiveBlending,toneMapped:false,fog:false,
      polygonOffset:true,polygonOffsetFactor:-4,polygonOffsetUnits:-4}));
    pool.rotation.x=-Math.PI/2;pool.position.y=.13;g.add(pool);
    /* A searchlight straight up from each pearl, tall enough to stand
     * over the rooftops, and a fainter copy that is drawn through walls
     * and roofs, so a pearl indoors still shows where it is. */
    const geo=new THREE.CylinderGeometry(.75,.14,48,12,1,true);
    const bm=(op,through)=>{
      const m=new THREE.Mesh(geo,new THREE.MeshBasicMaterial({color:0xfff2a0,transparent:true,opacity:op,
        depthWrite:false,depthTest:!through,blending:THREE.AdditiveBlending,side:THREE.DoubleSide,
        toneMapped:false,fog:false}));
      m.position.y=25;m.renderOrder=through?6:5;m.userData.op=op;g.add(m);return m;
    };
    const beam=bm(.42,false), ghost=bm(.17,true);
    const star=new THREE.Mesh(new THREE.SphereGeometry(.9,12,8),
      new THREE.MeshBasicMaterial({color:0xfff6c0,transparent:true,opacity:.9,depthTest:false,toneMapped:false,fog:false}));
    star.position.y=49.5;star.renderOrder=6;g.add(star);
    g.userData={orb:orb,beam:beam,ghost:ghost,star:star,glow:glow,pool:pool};
    g.visible=false;CITY.root.add(g);return g;
  });
  const b=new THREE.Group();b.position.set(170,150,-520);
  const skin=new THREE.Mesh(new THREE.SphereGeometry(3.2,20,16),lit(0xff5a6a));skin.scale.y=1.2;b.add(skin);
  const knot=new THREE.Mesh(new THREE.ConeGeometry(.6,1,8),lit(0xff5a6a));knot.position.y=-4.1;b.add(knot);
  const cord=new THREE.Mesh(new THREE.CylinderGeometry(.09,.09,7,5),lit(0xffffff));cord.position.y=-7.9;b.add(cord);
  /* a face on it, which you can only make out through the lenses */
  for(const s of [-1,1]){const e=new THREE.Mesh(new THREE.SphereGeometry(.38,10,8),lit(0x2a1040));e.position.set(s*1.0,.7,3.0);b.add(e);}
  const smile=new THREE.Mesh(new THREE.TorusGeometry(1.1,.16,6,20,Math.PI),lit(0x2a1040));
  smile.rotation.z=Math.PI;smile.position.set(0,-.5,3.05);b.add(smile);
  b.rotation.y=Math.atan2(-170,458);b.scale.setScalar(2.6);b.visible=false;CITY.root.add(b);PRIK.balloon=b;
  const n=360, pg=new THREE.BufferGeometry();
  pg.setAttribute("position",new THREE.BufferAttribute(new Float32Array(n*3),3));
  pg.setAttribute("color",new THREE.BufferAttribute(new Float32Array(n*3),3));
  const dot=cvs(32,32), d2=dot.getContext("2d");
  d2.fillStyle="#fff";d2.beginPath();d2.arc(16,16,15,0,7);d2.fill();
  const pts=new THREE.Points(pg,new THREE.PointsMaterial({size:1.0,map:tex(dot),alphaTest:.05,vertexColors:true,transparent:true,
    depthWrite:false,fog:false,toneMapped:false}));
  pts.visible=false;pts.frustumCulled=false;CITY.root.add(pts);
  PRIK.fire={mesh:pts,v:new Float32Array(n*3),n:n};
}
function prikFireworks(){
  if(terrainKey!=="city")return;
  PRIK.fireN=6;PRIK.fireT=0;
}
function prikBurst(){
  const F=PRIK.fire,p=F.mesh.geometry.attributes.position.array,c=F.mesh.geometry.attributes.color.array;
  const col=new THREE.Color();
  for(let k=0;k<3;k++){
    const cx=(Math.random()-.5)*50, cy=22+Math.random()*14, cz=citySite().heart.z+(Math.random()-.5)*40;
    col.setHSL(Math.random(),.95,.65);
    for(let i=k*120;i<k*120+120;i++){
      const u=Math.random()*2-1,a=Math.random()*Math.PI*2,s=Math.sqrt(1-u*u),v=7+Math.random()*3;
      p[i*3]=cx;p[i*3+1]=cy;p[i*3+2]=cz;
      F.v[i*3]=Math.cos(a)*s*v;F.v[i*3+1]=u*v;F.v[i*3+2]=Math.sin(a)*s*v;
      col.toArray(c,i*3);
    }
  }
  F.mesh.geometry.attributes.color.needsUpdate=true;
  F.mesh.material.opacity=1;F.mesh.visible=true;Audio_.ok();
}
function prikTown(dt){
  if(!PRIK.pearls)prikTownBuild();
  const s=PRIK.data.stage, x=WALK.pos.x, z=WALK.pos.z, onFoot=WALK.active&&!aboard();
  PRIK.pearls.forEach((g,i)=>{
    const want=s===1&&PRIK.data.pearls.indexOf(i)<0;
    g.visible=want;if(!want)return;
    g.userData.orb.position.y=1+Math.sin(CITY.t*2.5+i)*.12;
    const pulse=.75+.25*Math.sin(CITY.t*3+i*2);
    g.userData.beam.material.opacity=g.userData.beam.userData.op*pulse;
    g.userData.ghost.material.opacity=g.userData.ghost.userData.op*pulse;
    g.userData.star.scale.setScalar(.8+.3*pulse);
    g.userData.glow.forEach(m=>m.scale.setScalar(m.userData.size*(.85+.3*pulse)));
    g.userData.pool.material.opacity=.35+.35*pulse;
    if(onFoot&&!WALK.fly&&!WALK.air&&Math.hypot(x-g.position.x,z-g.position.z)<1.25){
      PRIK.data.pearls.push(i);prikSave();Audio_.ok();PRIK.queue.length=0;
      const n=PRIK.data.pearls.length;
      if(n<3)prikSay(5+n);
      else{prikGift(2);prikSay(8,9,10);showMsg("Gave fra Prik: et venskabsbånd på venstre håndled.",8);}
    }
  });
  if(s===2&&onFoot){
    CITY.houses.forEach(h=>{
      if((h.type!=="music"&&h.type!=="library")||PRIK.data.seen.indexOf(h.type)>=0)return;
      if(Math.hypot(x-h.x,z-h.z)>h.front-.5)return;
      PRIK.data.seen.push(h.type);prikSave();PRIK.queue.length=0;
      if(PRIK.data.seen.length<2)prikSay(h.type==="music"?11:12);
      else{prikGift(3);prikSay(13,14,15,16);
        showMsg(renderer.xr.isPresenting
          ?"Gave fra Prik: en kikkert. Den hænger på brystet. Hold grebet på den, og løft den til øjnene."
          :"Gave fra Prik: en kikkert. Tryk på KIKKERT (eller K) for at kigge.",12);}
    });
  }
  PRIK.balloon.visible=s>=3;
  if(PRIK.balloon.visible){
    PRIK.balloon.position.y=150+Math.sin(CITY.t*.5)*2.5;
    if(s===3&&BINO.looking){
      const h=prikHead(), to=PRIK.balloon.getWorldPosition(new THREE.Vector3()).sub(h.world.pos).normalize();
      const fwd=new THREE.Vector3(0,0,-1).applyQuaternion(h.world.quat);
      PRIK.find=fwd.angleTo(to)<.06?PRIK.find+dt:0;
      if(PRIK.find>1.2){prikGift(4);PRIK.queue.length=0;prikSay(17,18);prikFireworks();
        showMsg("Du fandt ballonen! Se op over byen.",8);}
    }
  }
  const F=PRIK.fire;
  if(PRIK.fireN>0){PRIK.fireT-=dt;if(PRIK.fireT<=0){PRIK.fireT=1.5;PRIK.fireN--;prikBurst();}}
  if(F.mesh.visible){
    const p=F.mesh.geometry.attributes.position.array;
    for(let i=0;i<F.n;i++){
      F.v[i*3+1]-=4*dt;
      for(let k=0;k<3;k++){p[i*3+k]+=F.v[i*3+k]*dt;F.v[i*3+k]*=1-dt*1.1;}
    }
    F.mesh.geometry.attributes.position.needsUpdate=true;
    F.mesh.material.opacity-=dt*.55;
    if(F.mesh.material.opacity<=0)F.mesh.visible=false;
  }
}

/* ===================================================================
 * THE BINOCULARS. They hang on your chest. Take them with the grip,
 * lift them to your eyes and you see four times as far; let go and they
 * drop back to your chest. On a flat screen it is a button.
 *
 * A headset will not let a page change its lenses, so the enlarged view
 * is rendered by a second, narrow camera and shown in two round windows.
 * =================================================================== */
const BINO={model:null,view:null,cam:null,rt:null,held:null,flat:false,looking:false,taken:false};
function binoOwned(){return PRIK.data.stage>=3;}
function binoBuild(){
  const g=new THREE.Group();g.visible=false;headYaw.add(g);
  const m=c=>new THREE.MeshLambertMaterial({color:c,emissive:0x141018});
  const cyl=(r,len,c,x,z)=>{const o=new THREE.Mesh(new THREE.CylinderGeometry(r,r,len,18),m(c));
    o.rotation.x=Math.PI/2;o.position.set(x,0,z);g.add(o);};
  for(const s of [-1,1]){
    cyl(.032,.09,0x4a2a8a,s*.038,0);cyl(.038,.03,0x2a1a50,s*.038,-.052);
    cyl(.022,.03,0x201830,s*.038,.056);cyl(.040,.008,0xffd34d,s*.038,-.036);
  }
  const bridge=new THREE.Mesh(new THREE.BoxGeometry(.05,.018,.03),m(0xffd34d));g.add(bridge);
  BINO.model=g;
  BINO.rt=new THREE.WebGLRenderTarget(1024,512);
  BINO.rt.texture.encoding=renderer.outputEncoding;
  BINO.cam=new THREE.PerspectiveCamera(8.9,2,2.5,5200);
  const v=new THREE.Mesh(new THREE.PlaneGeometry(1.86,.93),new THREE.ShaderMaterial({
    transparent:true,depthTest:false,depthWrite:false,uniforms:{map:{value:BINO.rt.texture}},
    vertexShader:"varying vec2 vU;void main(){vU=uv;gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}",
    fragmentShader:"uniform sampler2D map;varying vec2 vU;void main(){"+
      "vec2 p=vec2(vU.x*2.,vU.y);float d=min(distance(p,vec2(.66,.5)),distance(p,vec2(1.34,.5)));"+
      "if(d>.5)discard;gl_FragColor=d>.465?vec4(.03,.02,.06,1.):vec4(texture2D(map,vU).rgb,1.);}"}));
  v.renderOrder=990;v.visible=false;v.frustumCulled=false;headYaw.add(v);BINO.view=v;
}
function binoGrab(c){
  if(!BINO.model||!binoOwned()||!WALK.active)return false;
  const p=new THREE.Vector3().setFromMatrixPosition(c.matrixWorld);
  if(p.distanceTo(BINO.model.getWorldPosition(new THREE.Vector3()))>.28)return false;
  BINO.held=c;BINO.taken=true;haptic(c,.6,40);Audio_.click();return true;
}
function binoRelease(c){
  if(BINO.held===c){BINO.held=null;Audio_.click();}
}
function binoToggle(){
  if(!binoOwned()||!WALK.active||renderer.xr.isPresenting)return;
  BINO.flat=!BINO.flat;Audio_.click();
}
function updateBino(){
  if(!BINO.model){if(!binoOwned())return;binoBuild();}
  const xr=renderer.xr.isPresenting, on=binoOwned()&&WALK.active;
  if(!on){BINO.held=null;BINO.flat=false;}
  if(xr)BINO.flat=false;
  BINO.model.visible=on&&!BINO.flat;
  if(!on){BINO.view.visible=false;BINO.looking=false;return;}
  const h=prikHead();
  const level=new THREE.Quaternion().setFromAxisAngle(new THREE.Vector3(0,1,0),h.yaw);
  let look=BINO.flat;
  if(BINO.held){
    const w=new THREE.Vector3().setFromMatrixPosition(BINO.held.matrixWorld);
    const near=w.distanceTo(h.world.pos)<(BINO.looking?.36:.29);
    BINO.model.position.copy(headYaw.worldToLocal(w.clone()));
    BINO.model.quaternion.copy(near?h.quat:level);
    look=near;
    if(near)BINO.model.visible=false;
  }else{
    BINO.model.position.copy(prikBeside(h,0,-.43,-.17));
    BINO.model.quaternion.copy(level).multiply(new THREE.Quaternion().setFromAxisAngle(new THREE.Vector3(1,0,0),-1.1));
  }
  if(look&&!BINO.looking&&BINO.held)haptic(BINO.held,.3,25);
  BINO.looking=look;
  BINO.view.visible=look;
  if(!look)return;
  const fit=Math.min(1,camera.aspect*Math.tan(THREE.MathUtils.degToRad(35))*1.5*1.9/1.86);
  BINO.view.scale.setScalar(xr?1:fit);
  BINO.view.position.copy(new THREE.Vector3(0,0,-1.5).applyQuaternion(h.quat).add(h.pos));
  BINO.view.quaternion.copy(h.quat);
  BINO.cam.position.copy(h.world.pos);BINO.cam.quaternion.copy(h.world.quat);
  BINO.cam.updateMatrixWorld(true);
  const before=renderer.getRenderTarget(), was=renderer.xr.enabled;
  BINO.view.visible=false;
  renderer.xr.enabled=false;
  renderer.setRenderTarget(BINO.rt);renderer.clear();renderer.render(scene,BINO.cam);
  renderer.setRenderTarget(before);renderer.xr.enabled=was;
  BINO.view.visible=true;
}

/* ---------- every frame ---------- */
function updatePrik(dt){
  if(!PRIK.body)prikBuild();
  PRIK.cool-=dt;PRIK.nag-=dt;
  if(terrainKey==="city"&&CITY.built)prikTown(dt);
  const show=PRIK.data.tr&&WALK.active&&St.phase==="eva";
  PRIK.body.visible=show;
  if(!show){PRIK.bubble.mesh.visible=false;PRIK.placed=false;PRIK.queue.length=0;PRIK.t=PRIK.hold=0;return;}
  if(PRIK.data.tr)cityLoadVoice();
  const h=prikHead(), want=prikBeside(h,-.46,-.24,-.85);
  if(!PRIK.placed){PRIK.pos.copy(want);PRIK.placed=true;}
  PRIK.pos.lerp(want,Math.min(1,dt*2.5));
  const t=performance.now()*.001;
  PRIK.body.position.copy(PRIK.pos);PRIK.body.position.y+=Math.sin(t*2.3)*.018;
  PRIK.body.rotation.y=Math.atan2(h.pos.x-PRIK.pos.x,h.pos.z-PRIK.pos.z);
  PRIK.pupil.position.x=Math.sin(t*.7)*.006;
  if(PRIK.wait>0&&terrainKey==="city"&&PRIK.data.stage===0&&PRIK.nag<=0){
    PRIK.wait-=dt;if(PRIK.wait<=0&&!overlayUp()&&!TALK.pend&&!recUp())prikInvite();else if(PRIK.wait<=0)PRIK.wait=2;
  }
  PRIK.t-=dt;PRIK.hold-=dt;
  if(PRIK.t<=0&&PRIK.hold<=0&&PRIK.queue.length){
    const line=PRIK.queue.shift();
    PRIK.t=Math.max(3,1.2+line.length*.075);
    prikDraw(line);Audio_.alienVoice(0,.2,2);cityVoice(line,{role:"prik"});
  }
  const B=PRIK.bubble.mesh;
  B.visible=PRIK.t>0&&!BINO.looking;
  if(B.visible){
    B.position.copy(PRIK.body.position);B.position.y+=.26;
    B.rotation.y=PRIK.body.rotation.y;
  }
  /* the friendship band, on the left wrist */
  if(PRIK.data.stage>=2&&!PRIK.band){
    const c=controllers.find(c=>c.userData.handedness==="left");
    if(c&&c.userData.hand){
      const band=new THREE.Group();
      for(let i=0;i<16;i++){
        const bead=new THREE.Mesh(new THREE.SphereGeometry(.008,8,6),
          new THREE.MeshBasicMaterial({color:[0x3fd8c0,0xff8ab8,0xffe070,0xb090ff][i%4],toneMapped:false}));
        const a=i/16*Math.PI*2;bead.position.set(Math.cos(a)*.036,Math.sin(a)*.03,0);band.add(bead);
      }
      band.position.z=.015;c.userData.hand.group.add(band);PRIK.band=band;
    }
  }
}
