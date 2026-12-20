/* The later stages (Start ved) and Let without the start sequence, flat and in an emulated Quest 3 (IWER).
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
 let s=await st(p);ok('opens as before',s.phase==='eva'&&s.walk&&s.fuel===0&&s.open==='moon,mars'&&!s.red&&s.seq===1,JSON.stringify(s));
 for(const [id,at,open_] of [['stageMoon','moon','moon,mars'],['stageMars','mars','moon,mars,gold'],['stageGold','gold','moon,mars,gold,earth']]){
  await p.click('#'+id);await p.waitForTimeout(1500);s=await st(p);
  ok(id+' orbit, tank, board',s.phase==='space'&&s.at===at&&s.fuel===3&&s.cores===0&&s.menu&&!s.walk&&!s.site&&s.limb===at&&s.open===open_&&s.cap===(at==='gold'),JSON.stringify(s));
 }
 await p.click('#stageStart');await p.waitForTimeout(800);s=await st(p);
 ok('back to the beginning',s.phase==='eva'&&s.walk&&s.fuel===0&&!s.map&&s.open==='moon,mars'&&s.seq===1&&!s.cap&&s.site&&!s.menu,JSON.stringify(s));
 await p.click('#stageMars');await p.click('#gameTest');await p.waitForTimeout(800);s=await st(p);
 ok('Test goes back to the pad',s.phase==='eva'&&s.fuel===3&&!s.menu&&await p.getAttribute('#stageStart','aria-pressed')==='true',JSON.stringify(s));
 await p.click('#gameExplorer');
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
 await p.close();
 // Let
 const q=await open(false);
 await q.click('#modeEasy');await q.waitForTimeout(400);s=await st(q);ok('Let: red live, no switches',s.red&&s.seq===0,JSON.stringify(s));
 await q.click('#modeAuto');s=await st(q);ok('Autopilot: sequence back',!s.red&&s.seq===1);
 await q.click('#modeHard');s=await st(q);ok('Svær: sequence',!s.red&&s.seq===1);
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
 await x.click('#stageMars');await x.click('#btnVR');
 await until(x,()=>renderer.xr.isPresenting&&pendingRecenter===0);
 await x.waitForTimeout(6000);
 let v=await st(x);ok('VR: seated in orbit over Mars, told what to do',v.phase==='space'&&v.menu&&!v.walk&&/Guldplaneten er åben/.test(v.msg),JSON.stringify(v));
 const r=await x.evaluate(()=>{const c=renderer.xr.getCamera(camera);const e=new THREE.Vector3().setFromMatrixPosition(c.matrixWorld);const w=o=>o.getWorldPosition(new THREE.Vector3()).distanceTo(e);
   return {seat:rig.position.x,red:w(bigBtn.cap),switches:controls.map(c=>+w(c.group).toFixed(2)),start:w(liftBtn.group),fuel:w(fuelBtn.group),cushion:pickables.filter(o=>o.userData.poke===.34).map(o=>+w(o).toFixed(2))};});
 console.log('distances from the eye (m)',JSON.stringify(r));
 await x.screenshot({path:out+'/gp_vr.png'});
 await x.evaluate(()=>renderer.xr.getSession().end());await until(x,()=>!renderer.xr.isPresenting);
 await x.evaluate(()=>{GAME.fuel=1;});await x.click('#btnVR');await until(x,()=>renderer.xr.isPresenting);
 v=await st(x);ok('leaving VR and back keeps the trip',v.fuel===1&&v.phase==='space');
 }
 ok('no errors',errs.length===0,errs.slice(0,4).join(' / '));
 console.log(fails?fails+' FAILED':'ALL CLEAR');await b.close();srv.close();process.exit(fails?1:0);
})().catch(e=>{console.log('CRASH',e.message);process.exit(2);});
