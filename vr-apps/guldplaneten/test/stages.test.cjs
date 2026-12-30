/* Fri leg and Historie, the later stages (Start ved), STOP MISSION, cards answered by the laser, and Let
 * without the start sequence, flat and in an emulated Quest 3 (IWER).
 *   PLAYWRIGHT=<dir>/playwright-core IWER=<dir>/iwer/build/iwer.min.js node vr-apps/guldplaneten/test/stages.test.cjs [flat|xr]
 * Screenshots go to SHOTS or the temp folder. */
const fs=require('fs'),path=require('path'),http=require('http');
const {chromium}=require(process.env.PLAYWRIGHT||'playwright-core');
const IWER=process.env.IWER||require.resolve('iwer/build/iwer.min.js');
const root=path.join(__dirname,'..')+path.sep;
const out=path.join(process.env.SHOTS||require('os').tmpdir(),'');
let fails=0;const ok=(n,c,i='')=>{console.log((c?'ok   ':'FAIL ')+n+'  '+i);if(!c)fails++;};
(async()=>{
 const srv=http.createServer((q,r)=>{r.setHeader('content-type','text/html; charset=utf-8');r.end(fs.readFileSync(root+'index.html'));}).listen(8791,'127.0.0.1');
 const b=await chromium.launch({channel:'chrome',args:['--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader','--ignore-gpu-blocklist','--autoplay-policy=no-user-gesture-required']});
 const errs=[];
 const open=async(xr)=>{
  const p=await b.newPage({viewport:{width:1100,height:760}});
  p.on('pageerror',e=>errs.push(e.message));
  p.on('console',m=>{if(m.type()==='error'&&!/favicon|404|ERR_/.test(m.text()))errs.push(m.text());});
  if(xr)await p.addInitScript({content:fs.readFileSync(IWER,'utf8')+';window.__dev=new IWER.XRDevice(IWER.metaQuest3);__dev.stereoEnabled=true;__dev.installRuntime({forceInstall:true});'});
  await p.goto('http://127.0.0.1:8791/');
  await p.waitForFunction(()=>typeof St!=='undefined'&&document.getElementById('stageHint').textContent.length>5,null,{timeout:120000});
  return p;};
 const st=p=>p.evaluate(()=>({phase:St.phase,dest:St.dest,at:GAME.at,fuel:GAME.fuel,cores:GAME.cores,map:GAME.mapDone,menu:menu.visible,walk:WALK.active,alt:St.alt,site:site.visible,limb:limbKey,cap:goldCap.visible,
   open:['moon','mars','gold','earth','world'].filter(k=>destOpen(k)).join(),red:bigBtn.armed,seq:controls.filter(c=>c.armed).length,seqing:St.seqing,msg:msgEl.textContent,obj:objectiveText()}));
 const until=(p,f,a)=>p.waitForFunction(f,a,{timeout:240000,polling:200});
 const only=process.argv[2];
 if(!only||only==='flat'){
 const p=await open(false);
 await p.screenshot({path:out+'/gp_start.png'});
 let s=await st(p);ok('opens in Fri leg, in orbit, all worlds open',s.phase==='space'&&!s.walk&&s.menu&&s.fuel===3&&s.open==='moon,mars,gold,earth,world'&&!s.red&&s.seq===1,JSON.stringify(s));
 ok('stages hidden in Fri leg',!(await p.isVisible('#stageMars')));
 await p.click('#gameStory');s=await st(p);ok('Historie: only the Moon and Mars, empty tank',s.open==='moon,mars'&&s.fuel===0);
 await p.screenshot({path:out+'/gp_start_story.png'});
 for(const [id,at,open_] of [['stageMoon','moon','moon,mars'],['stageMars','mars','moon,mars,gold'],['stageGold','gold','moon,mars,gold,earth']]){
  await p.click('#'+id);await p.waitForTimeout(1500);s=await st(p);
  ok(id+' orbit, tank, board',s.phase==='space'&&s.at===at&&s.fuel===3&&s.cores===0&&s.menu&&!s.walk&&!s.site&&s.limb===at&&s.open===open_&&s.cap===(at==='gold'),JSON.stringify(s));
 }
 await p.click('#stageStart');await p.waitForTimeout(800);s=await st(p);
 ok('back to the beginning',s.phase==='eva'&&s.walk&&s.fuel===0&&!s.map&&s.open==='moon,mars'&&s.seq===1&&!s.cap&&s.site&&!s.menu,JSON.stringify(s));
 await p.click('#stageMars');await p.click('#gameFree');await p.waitForTimeout(800);s=await st(p);
 ok('Fri leg starts in orbit',s.phase==='space'&&s.at==='earth'&&s.fuel===3&&s.menu&&!s.map,JSON.stringify(s));
 await p.click('#gameStory');
 // the whole leg: after Mars -> Guldplaneten, landed
 await p.click('#stageMars');await p.click('#btnFlat');await p.waitForTimeout(6000);
 await p.screenshot({path:out+'/gp_mars.png'});
 s=await st(p);ok('message after start',/Guldplaneten er åben/.test(s.msg),s.msg);
 await p.evaluate(()=>{chooseDest('gold');});await until(p,()=>overlay.state==='up');
 await p.evaluate(()=>overlay.yes.userData.onPress());await until(p,()=>St.phase==='course');
 await p.evaluate(()=>pressHyper());s=await st(p);ok('jump costs the tank',s.fuel===0&&s.phase==='hyperspace');
 await until(p,()=>{St.warpT=Math.max(St.warpT,16.5);return St.phase==='approach';});
 await p.evaluate(()=>pressLand());await until(p,()=>{if(St.alt>60&&SHIP.pos.y>400)SHIP.pos.y-=100;return St.phase==='landed';});
 s=await st(p);ok('landed, three quests out',s.at==='gold'&&await p.evaluate(()=>questRoot.visible&&Q.order.length===3&&!GAME.crowned),JSON.stringify(s));
 await p.waitForTimeout(1500);await p.screenshot({path:out+'/gp_landed.png'});
 // gold -> home with medal
 await p.evaluate(()=>{startStage('gold');chooseDest('earth');});await until(p,()=>overlay.state==='up');
 await p.evaluate(()=>overlay.yes.userData.onPress());await until(p,()=>St.phase==='course');
 await p.evaluate(()=>pressHyper());await until(p,()=>{St.warpT=Math.max(St.warpT,16.5);return St.phase==='approach';});
 await p.evaluate(()=>pressLand());await until(p,()=>{if(St.alt>60&&SHIP.pos.y>400)SHIP.pos.y-=100;return St.phase==='landed';});
 ok('home: the medal',await p.evaluate(()=>GAME.medal&&GAME.at==='earth'));
 // everything open: an empty tank and no map, to every world and away again
 const fly=async k=>{
  await p.evaluate(()=>{overlay.state='off';overlay.mesh.visible=false;});
  await p.evaluate(k=>chooseDest(k),k);await until(p,()=>overlay.state==='up');
  await p.evaluate(()=>overlay.yes.userData.onPress());await until(p,()=>St.phase==='course');
  await p.evaluate(()=>pressHyper());await until(p,()=>{St.warpT=Math.max(St.warpT,16.5);return St.phase==='approach';});
  await p.evaluate(()=>pressLand());await until(p,()=>{if(St.alt>60&&SHIP.pos.y>400)SHIP.pos.y-=100;return St.phase==='landed';});
 };
 await p.evaluate(()=>{setGameMode('free');stopMission();});s=await st(p);
 ok('stop mission: orbit round Jorden',s.phase==='space'&&s.at==='earth'&&s.dest===null&&s.limb==='earth'&&s.menu&&!s.walk&&!s.site&&s.alt===0||s.phase==='space'&&s.at==='earth'&&s.limb==='earth'&&s.menu,JSON.stringify(s));
 for(const k of ['gold','world','mars','moon','earth']){
  await fly(k);s=await st(p);ok('Fri leg: straight to '+k,s.at===k&&s.fuel===3);
  if(k==='gold'){
   ok('all five tasks, each giver with a spot',await p.evaluate(()=>Q.order.length===5&&Q.order.every(k=>aliens[GIVER[k]]&&Q.homes[GIVER[k]])));
   await p.evaluate(()=>{exitShip();});await until(p,()=>WALK.active&&fadeDir===0);
   for(const q of ['sand','food','lost','math','dig']){
    await p.evaluate(q=>{Q.done[q]=true;finishQuest(q);},q);await until(p,()=>overlay.state==='up');
    await p.evaluate(()=>closeOverlay());await until(p,()=>overlay.state==='off'||GAME.crowned);
    ok('  crowned only after all five: '+q,await p.evaluate(()=>GAME.crowned)===(q==='dig'));
   }
   await p.evaluate(()=>{PARTY.on=false;PARTY.then=null;overlay.state='off';overlay.mesh.visible=false;enterShip();});await until(p,()=>!WALK.active||(enterShip(),false));
  }
  if(k==='world')ok('the survey is there',await p.evaluate(()=>SURVEY.on));
  if(k==='mars')ok('the map is there',await p.evaluate(()=>MAPAT.live));
  await p.evaluate(()=>{overlay.state='off';overlay.mesh.visible=false;askStop();});await until(p,()=>overlay.state==='up');
  if(k==='gold'){await p.waitForTimeout(800);await p.screenshot({path:out+'/gp_stop.png'});}
  await p.evaluate(()=>overlay.yes.userData.onPress());await until(p,()=>St.phase==='space'&&fadeAmt<=0);
  s=await st(p);ok('  stopped from there',s.at==='earth'&&s.limb==='earth'&&s.menu&&s.open==='moon,mars,gold,earth,world');
 }
 // in the middle of a climb and of the jump
 await p.evaluate(()=>{chooseDest('gold');});await until(p,()=>overlay.state==='up');
 await p.evaluate(()=>overlay.yes.userData.onPress());await until(p,()=>St.phase==='course');
 await p.evaluate(()=>pressHyper());await p.waitForTimeout(1500);
 await p.evaluate(()=>stopMission());await p.waitForTimeout(2500);s=await st(p);
 ok('stopped in hyperspace',s.phase==='space'&&s.at==='earth'&&s.limb==='earth'&&await p.evaluate(()=>hyperBtn.group.visible===false));
 await p.screenshot({path:out+'/gp_earth.png'});
 await p.evaluate(()=>{startStage('mars');stopMission();});s=await st(p);
 ok('Historie: the stop keeps map and fuel',s.map&&s.fuel===3&&s.open==='moon,mars,gold');
 await p.evaluate(()=>setGameMode('story'));
 // the fault: the map found on Mars with cores still in the hold
 await p.evaluate(()=>{startStage('moon');GAME.fuel=0;GAME.cores=3;GAME.fuelDone=false;});await fly('mars');
 await p.evaluate(()=>exitShip());await until(p,()=>WALK.active&&fadeDir===0);
 await p.evaluate(()=>{takeMap();overlay.state='off';overlay.mesh.visible=false;enterShip();});await until(p,()=>!WALK.active);
 ok('map installed although cores are in the hold',await p.evaluate(()=>GAME.mapHeld&&GAME.mapDone));
 await p.close();
 // Let
 const q=await open(false);
 await q.click('#modeEasy');await q.waitForTimeout(400);s=await st(q);ok('Let: red live, no switches',s.red&&s.seq===0,JSON.stringify(s));
 await q.click('#modeAuto');s=await st(q);ok('Autopilot: sequence back',!s.red&&s.seq===1);
 ok('only Autopilot and Let',await q.evaluate(()=>Object.keys(MODES).join()==='auto,easy'&&Object.keys(modeBtns).length===2&&!/svær/i.test(document.getElementById('startPanel').innerText)));
 const sw=await q.evaluate(()=>{const h=pickables.find(o=>o.parent===modePlate.parent),k=[];for(let i=0;i<3;i++){h.userData.onPress();k.push(MODE.key);}return k.join();});
 ok('the switch in the cockpit goes between the two',sw==='easy,auto,easy',sw);
 // Let is flown by the wheel
 const tn=await q.evaluate(async()=>{startStage('mars');const y=()=>{axes();return Math.atan2(-FWD.x,-FWD.z);};const a=y();keys.KeyA=true;await new Promise(r=>setTimeout(r,4000));const b=y();keys.KeyA=false;startStage('start');return b-a;});
 ok('Let: the wheel to the left turns left',tn>.02,tn.toFixed(3));
 await q.click('#modeEasy');await q.click('#btnFlat');await q.evaluate(()=>enterShip());
 await until(q,()=>{if(St.phase==='eva'&&!fadePending&&fadeDir===0)enterShip();return St.phase==='preflight';});
 await q.waitForTimeout(800);s=await st(q);ok('aboard: told to press red',/røde/.test(s.msg)&&/RØDE/.test(s.obj),s.msg+' | '+s.obj);
 console.log('touchbar',await q.evaluate(()=>tbMain.innerText.replace(/\n/g,' | ')));
 await q.screenshot({path:out+'/gp_let.png'});
 await q.evaluate(()=>controls[2].group&&pressControl(controls[2]));s=await st(q);ok('a switch does no harm',s.red&&!/Ikke den/.test(s.msg),s.msg);
 await q.evaluate(()=>pressBig());s=await st(q);ok('red button launches',s.phase==='ignition');
 // take-off from a planet on Let
 await q.evaluate(()=>{startStage('moon');St.dest='moon';St.phase='approach';buildBody('moon');pressLand();});
 await until(q,()=>{throttle.value=0;return St.phase==='landed';});
 s=await st(q);ok('moon done: no cores again',await q.evaluate(()=>!CORES.live));
 await q.evaluate(()=>pressLift());s=await st(q);ok('planet START: red live at once',s.seqing&&s.red&&s.seq===0,s.msg);
 await q.evaluate(()=>pressBig());await until(q,()=>St.alt>30);ok('lifts off',true);
 await q.close();}
 if(!only||only==='xr'){
 const x=await open(true);
 await x.waitForSelector('#btnVR:not([disabled])');
 await x.click('#gameStory');await x.click('#stageMars');await x.click('#btnVR');
 await until(x,()=>renderer.xr.isPresenting&&pendingRecenter===0);
 await x.waitForTimeout(6000);
 let v=await st(x);ok('VR: seated in orbit over Mars, told what to do',v.phase==='space'&&v.menu&&!v.walk&&/Guldplaneten er åben/.test(v.msg),JSON.stringify(v));
 /* A hand on the wheel, the laser turned on to a target; then the real trigger. */
 await x.evaluate(()=>{
  const fr=()=>new Promise(r=>{let n=0;const t=setInterval(()=>{if(renderer.info.render.frame>=f0+2||++n>400){clearInterval(t);r();}},20);const f0=renderer.info.render.frame;});
  window.__fr=fr;
  window.__aim=async(target,at)=>{
   const c=controllers.find(c=>c.userData.handedness==='right'),d=__dev.controllers.right;
   const tgt=()=>target().getWorldPosition(new THREE.Vector3());
   const p=headYaw.worldToLocal(at.clone());d.position.set(p.x,p.y,p.z);await fr();
   for(let i=0;i<5;i++){
    const o=new THREE.Vector3().setFromMatrixPosition(c.matrixWorld);
    const q=new THREE.Quaternion().setFromRotationMatrix(new THREE.Matrix4().extractRotation(c.matrixWorld));
    const dir=new THREE.Vector3(0,0,-1).applyQuaternion(q);
    const hy=headYaw.getWorldQuaternion(new THREE.Quaternion()).invert();
    const a=dir.applyQuaternion(hy),b=tgt().sub(o).normalize().applyQuaternion(hy);
    const fix=new THREE.Quaternion().setFromUnitVectors(a,b);
    const g=new THREE.Quaternion(d.quaternion.x,d.quaternion.y,d.quaternion.z,d.quaternion.w).premultiply(fix);
    d.quaternion.set(g.x,g.y,g.z,g.w);await fr();
   }
   return c;};
  window.__trigger=async()=>{const d=__dev.controllers.right;d.updateButtonValue('trigger',1);await fr();await fr();d.updateButtonValue('trigger',0);await fr();await fr();};
  window.__wheel=()=>{const w=yokeGroup.getWorldPosition(new THREE.Vector3());w.x+=.12;w.y+=.06;w.z+=.10;return w;};
 });
 let r=await x.evaluate(async()=>{const c=await __aim(()=>MENU_HITS[2],__wheel());const near=new THREE.Vector3().setFromMatrixPosition(c.matrixWorld).distanceTo(yokeGroup.getWorldPosition(new THREE.Vector3()));
  const ray=c.userData.ray.visible,dot=cardDots.some(m=>m.visible);await __trigger();return {near,ray,dot,up:overlayUp(),grabs:grabs.size};});
 ok('board: laser from a hand at the wheel opens the question',r.near<.30&&r.ray&&r.dot&&r.up&&r.grabs===0,JSON.stringify(r));
 await until(x,()=>overlay.state==='up');
 await x.evaluate(()=>__aim(()=>overlay.yes,__wheel()));await x.waitForTimeout(500);await x.screenshot({path:out+'/gp_vr_card.png'});
 await x.evaluate(()=>__trigger());await until(x,()=>St.phase==='course');ok('JA by laser sets the course',await x.evaluate(()=>St.dest==='gold'&&grabs.size===0));
 // the refuelling question
 await until(x,()=>overlay.state==='off');
 await x.evaluate(()=>{GAME.fuel=0;GAME.cores=3;askRefuel();});await until(x,()=>overlay.state==='up');
 await x.evaluate(async()=>{await __aim(()=>overlay.yes,__wheel());await __trigger();});
 ok('BRÆNDSTOF: JA by laser',await x.evaluate(()=>GAME.fuel===3&&GAME.cores===0));
 await until(x,()=>overlay.state==='off');
 // an information card, anywhere on it
 await x.evaluate(()=>showOverlay(drawCrownCard,()=>{window.__after=1;},{delay:0}));await until(x,()=>overlay.state==='up');
 await x.evaluate(async()=>{await __aim(()=>overlay.mesh,__wheel());await __trigger();});await until(x,()=>overlay.state==='off');
 ok('a card with OK: laser anywhere on it',await x.evaluate(()=>window.__after===1));
 r=await x.evaluate(async()=>{await __aim(()=>yokeWheel,__wheel());const ray=controllers.some(c=>c.userData.ray.visible);const d=__dev.controllers.right;d.updateButtonValue('trigger',1);await __fr();await __fr();const g=grabs.size;d.updateButtonValue('trigger',0);await __fr();return {ray,g};});
 ok('no card: no laser, the trigger takes the wheel as before',!r.ray&&r.g===1,JSON.stringify(r));
 // GÅ UD for a child: from the left shoulder, some 20 cm below the eye
 const gu=await x.evaluate(()=>{const c=renderer.xr.getCamera(camera);const e=new THREE.Vector3().setFromMatrixPosition(c.matrixWorld);const sh=e.clone().add(new THREE.Vector3(-.12,-.20,.04));
   const P=o=>o.getWorldPosition(new THREE.Vector3());const w=[hatchBtn.group,stopBtn.group,modePlate.parent,againBtn.group];
   return {reach:+P(hatchBtn.group).distanceTo(sh).toFixed(2),below:+(e.y-P(hatchBtn.group).y).toFixed(2),gaps:w.slice(1).map(o=>+P(o).distanceTo(P(w[0])).toFixed(2))};});
 ok('GÅ UD: within 40 cm of a child\'s shoulder, below the eye, clear of its neighbours',gu.reach<.40&&gu.below>.12&&Math.min(...gu.gaps)>.2,JSON.stringify(gu));
 // STOP MISSION, by finger distance and by laser
 const dist=await x.evaluate(()=>{const c=renderer.xr.getCamera(camera);const e=new THREE.Vector3().setFromMatrixPosition(c.matrixWorld);const w=o=>+o.getWorldPosition(new THREE.Vector3()).distanceTo(e).toFixed(2);
   return {red:w(bigBtn.cap),start:w(liftBtn.group),stop:w(stopBtn.group),hatch:w(hatchBtn.group),switches:controls.map(c=>w(c.group))};});
 ok('STOP MISSION is nearer than the red button',dist.stop<dist.red,JSON.stringify(dist));
 await x.evaluate(async()=>{const h=stopBtn.group.getWorldPosition(new THREE.Vector3());h.x+=.5;h.y+=.1;h.z+=.25;await __aim(()=>stopBtn.group,h);await __trigger();});
 await until(x,()=>overlay.state==='up');ok('STOP MISSION by laser asks first',await x.evaluate(()=>overlay.yes.visible&&St.phase==='course'));
 await x.evaluate(async()=>{await __aim(()=>overlay.yes,__wheel());await __trigger();});await until(x,()=>St.phase==='space');
 v=await st(x);ok('and JA goes home to orbit',v.at==='earth'&&v.limb==='earth'&&v.menu&&v.map&&v.fuel===3,JSON.stringify(v));
 await x.evaluate(()=>{__dev.quaternion.set(0,.45,0,.893);});await x.waitForTimeout(2500);await x.screenshot({path:out+'/gp_vr_stop.png'});
 // on the ground, looking left: press GÅ UD with the fingertip
 await x.evaluate(()=>{startStage('moon');St.phase='approach';St.dest='moon';buildBody('moon');pressLand();SHIP.pos.y-=900;});
 await until(x,()=>{if(St.alt>60&&SHIP.pos.y>400)SHIP.pos.y-=100;return St.phase==='landed';});await x.waitForTimeout(1500);
 await x.screenshot({path:out+'/gp_vr_out.png'});
 await x.evaluate(async()=>{const c=controllers.find(c=>c.userData.handedness==='right'),d=__dev.controllers.right,tip=new THREE.Vector3();
  for(let i=0;i<4;i++){c.userData.hand.indexTip.getWorldPosition(tip);const g=hatchBtn.group.getWorldPosition(new THREE.Vector3());const v=headYaw.worldToLocal(g).sub(headYaw.worldToLocal(tip.clone()));d.position.set(d.position.x+v.x,d.position.y+v.y,d.position.z+v.z);await __fr();}});
 await until(x,()=>WALK.active);ok('GÅ UD by fingertip',true);
 await until(x,()=>fadeAmt<=0);await x.evaluate(()=>{__dev.controllers.right.position.set(.25,1.3,-.4);startStage('mars');});

 await x.evaluate(()=>renderer.xr.getSession().end());await until(x,()=>!renderer.xr.isPresenting);
 await x.evaluate(()=>{GAME.fuel=1;});await x.click('#btnVR');await until(x,()=>renderer.xr.isPresenting);
 v=await st(x);ok('leaving VR and back keeps the trip',v.fuel===1&&v.phase==='space');
 }
 ok('no errors',errs.length===0,errs.slice(0,4).join(' / '));
 console.log(fails?fails+' FAILED':'ALL CLEAR');await b.close();srv.close();process.exit(fails?1:0);
})().catch(e=>{console.log('CRASH',e.message);process.exit(2);});
