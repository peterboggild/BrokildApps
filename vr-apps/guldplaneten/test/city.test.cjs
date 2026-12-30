/* Byplaneten: the town flies you down to the pad (Autopilot and Let), the walls hold, the doorways let you
 * through, the townsfolk's paths are clear, the translator works, and Historie keeps the planet shut.
 *   PLAYWRIGHT=<dir>/playwright-core [THREE_JS=<three r128 build/three.min.js>] node vr-apps/guldplaneten/test/city.test.cjs
 * Screenshots go to SHOTS or the temp folder. */
const fs=require('fs'),path=require('path'),http=require('http');
const {chromium}=require(process.env.PLAYWRIGHT||'playwright-core');
const root=path.join(__dirname,'..')+path.sep;
const out=process.env.SHOTS||require('os').tmpdir();
const SITE=process.env.SITE||'lys';      /* which of the two towns: lys or so */
let fails=0;const ok=(n,c,i='')=>{console.log((c?'ok   ':'FAIL ')+n+'  '+i);if(!c)fails++;};
(async()=>{
 const srv=http.createServer((q,r)=>{
  const f=q.url.split('?')[0]==='/voice.js'?'voice.js':'index.html';
  r.setHeader('content-type',(f==='voice.js'?'application/javascript':'text/html')+'; charset=utf-8');
  r.end(fs.readFileSync(root+f));}).listen(8792,'127.0.0.1');
 const b=await chromium.launch({channel:process.env.CHANNEL,args:['--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader','--ignore-gpu-blocklist','--autoplay-policy=no-user-gesture-required']});
 const p=await b.newPage({viewport:{width:1100,height:760}});
 const errs=[];
 p.on('pageerror',e=>errs.push(e.message));
 p.on('console',m=>{if(m.type()==='error'&&!/favicon|404|ERR_/.test(m.text()))errs.push(m.text());});
 if(process.env.THREE_JS)await p.route('**/three.min.js',r=>r.fulfill({body:fs.readFileSync(process.env.THREE_JS),contentType:'application/javascript'}));
 await p.goto('http://127.0.0.1:8792/?by='+SITE);
 await p.waitForFunction(()=>typeof St!=='undefined'&&document.getElementById('stageHint').textContent.length>5,null,{timeout:120000});
 await p.click('#gameStory');
 ok('Historie: the town is shut',await p.evaluate(()=>!destOpen('city')&&/Fri leg/.test(lockedWhy('city'))));
 await p.click('#gameFree');await p.click('#btnFlat');await p.waitForTimeout(1500);
 ok('Fri leg begins in orbit with the board up',await p.evaluate(()=>St.phase==='space'&&GAME.at==='earth'&&menu.visible&&earthStart.visible&&!WALK.active));
 await p.evaluate(()=>startFromEarth());await p.waitForFunction(()=>WALK.active&&fadeAmt<=0,null,{timeout:240000,polling:200});
 ok('START FRA JORDEN: out on the apron',await p.evaluate(()=>St.phase==='eva'&&terrainKey==='earth'&&site.visible&&!menu.visible));
 ok('Fri leg: the town is on the board',await p.evaluate(()=>destOpen('city')&&!!DEST.city.plate));
 for(const mode of ['auto','easy']){
  const r=await p.evaluate(mode=>{
   setMode(mode);stopMission();commitDest('city');pressHyper();
   let n=0;while(St.phase!=='approach'&&n++<4000){St.t+=.05;updateFlight(.05);}
   pressLand();let i=0;while(St.phase!=='landed'&&i++<8000)updateFlight(.05);
   return {phase:St.phase,x:SHIP.pos.x,y:SHIP.pos.y,z:SHIP.pos.z,at:GAME.at};},mode);
  ok(mode+': lands dead centre on the pad',r.phase==='landed'&&r.at==='city'&&Math.hypot(r.x,r.z)<.01&&Math.abs(r.y-5)<.01,JSON.stringify(r));
 }
 const g=await p.evaluate(()=>{
  const bad=[];
  CITY.nodes.forEach((n,i)=>n.to.forEach(j=>{
   if(j<i)return;const m=CITY.nodes[j];
   if(cityClip(n.x,n.z,m.x,m.z)<1)bad.push(['wall',i,j]);
   for(const c of CITY.circles){const dx=m.x-n.x,dz=m.z-n.z,L=dx*dx+dz*dz;
    const t=Math.max(0,Math.min(1,((c.x-n.x)*dx+(c.z-n.z)*dz)/L));
    if(Math.hypot(n.x+dx*t-c.x,n.z+dz*t-c.z)<c.r+.1)bad.push(['thing',i,j,c.x,c.z,c.r]);}
  }));
  /* walk in through every front door, then try to walk out through the back */
  const stuck=[],leaks=[];
  CITY.houses.forEach((h,k)=>{
   const walk=(lz0,lz1)=>{const a=cityWorld(h.x,h.z,h.ry,0,lz0),q={x:a.x,z:a.z},z=cityWorld(h.x,h.z,h.ry,0,lz1);
    for(let s=0;s<300;s++){const dx=z.x-q.x,dz=z.z-q.z,d=Math.hypot(dx,dz);if(d<.06)break;q.x+=dx/d*.05;q.z+=dz/d*.05;cityResolve(q,.34);}
    return Math.hypot(z.x-q.x,z.z-q.z);};
   if(walk(h.front+2,.3)>.3)stuck.push([k,h.type]);
   if(walk(0,-h.front-2)<1)leaks.push([k,h.type]);
   const a=cityWorld(h.x,h.z,h.ry,0,h.front+2),back=cityWorld(h.x,h.z,h.ry,0,-h.front-2);
   if(cityClip(a.x,a.z,back.x,back.z)>=1)leaks.push([k,'blink']);
  });
  return {bad,stuck,leaks,houses:CITY.houses.length,folk:CITY.folk.length};
 });
 ok('townsfolk paths are clear',g.bad.length===0,JSON.stringify(g.bad.slice(0,8)));
 ok('every doorway lets you in',g.houses===(SITE==='so'?15:21)&&g.stuck.length===0,JSON.stringify(g));
 ok('walls hold',g.leaks.length===0,JSON.stringify(g.leaks));
 await p.evaluate(()=>exitShip());await p.waitForFunction(()=>WALK.active,null,{timeout:240000});
 let s=await p.evaluate(()=>{CITY.cool=0;citySpeak(0);return {tr:CITY.translator,walk:WALK.active,obj:objectiveText()};});
 ok('out of the ship, no translator yet',s.walk&&!s.tr&&/OVERSÆTTEREN/.test(s.obj),JSON.stringify(s));
 /* the player's own body against the walls: on foot, jumping, from the air */
 const body=await p.evaluate(()=>{
  const head=()=>{const o=cityHeadOff();return {x:WALK.pos.x+o.x,z:WALK.pos.z+o.z};};
  const feet=()=>WALK.pos.y-WALK.eye;
  const run=(n,f)=>{for(let i=0;i<n;i++){if(f)f(i);updateEVA(.02);}};
  const out={walked:[],jump:[],roof:[],off:[],door:[]};
  CITY.houses.forEach((h,k)=>{
   /* walk at the back wall, and at it from an angle, for eight seconds each */
   for(const side of [0,.9,-.9]){
    const a=cityWorld(h.x,h.z,h.ry,side*h.reach,-h.reach-3);
    WALK.pos.set(a.x,WALK.eye,a.z);WALK.air=false;WALK.fly=false;WALK.vy=0;CITY.last=null;
    WALK.yaw=Math.atan2(-(h.x-a.x),-(h.z-a.z));
    keys.ArrowUp=true;run(400);keys.ArrowUp=false;
    const q=head();if(cityHouseAt(q.x,q.z))out.walked.push([k,side]);
   }
   /* in by the door on foot, properly */
   const d=cityWorld(h.x,h.z,h.ry,.46,h.front+3);
   WALK.pos.set(d.x,WALK.eye,d.z);CITY.last=null;WALK.yaw=h.ry;
   keys.ArrowUp=true;run(Math.round((h.front+2.5)/3.4/.02));keys.ArrowUp=false;
   let q=head();if(cityHouseAt(q.x,q.z)!==h)out.door.push(k);
   /* jump indoors: the ceiling holds, and you come down where you were */
   let top=0;jumpWalker();run(300,()=>{top=Math.max(top,feet());});
   q=head();if(top>2.45||cityHouseAt(q.x,q.z)!==h||feet()>.05)out.jump.push([k,top,feet()]);
   /* the jet pack goes out indoors */
   toggleFly();run(100);if(WALK.fly||feet()>2.45)out.jump.push([k,'fly',feet()]);run(200);
   /* down from the sky: onto the roof, not through it */
   WALK.pos.set(h.x+.46*Math.cos(h.ry),WALK.eye+14,h.z-.46*Math.sin(h.ry));CITY.last=null;WALK.air=true;WALK.vy=0;
   run(500);if(Math.abs(feet()-cityRoofH(h,h.x,h.z))>.3)out.roof.push([k,feet()]);
   /* and off the edge: down outside */
   keys.ArrowUp=true;run(500);keys.ArrowUp=false;run(200);
   q=head();if(feet()>.05||cityHouseAt(q.x,q.z))out.off.push([k,feet()]);
  });
  /* something that moves you three metres in one frame does not get you in either */
  const h=CITY.houses[2], a=cityWorld(h.x,h.z,h.ry,0,-h.reach-1);
  WALK.pos.set(a.x,WALK.eye,a.z);CITY.last=null;WALK.air=false;run(2);
  WALK.pos.x+=(h.x-a.x)*.6;WALK.pos.z+=(h.z-a.z)*.6;run(2);
  const q=head();out.leap=!!cityHouseAt(q.x,q.z);
  return out;});
 ok('walking at a wall never gets you in',body.walked.length===0,JSON.stringify(body.walked));
 ok('walking in by the door does',body.door.length===0,JSON.stringify(body.door));
 ok('a jump or the jet pack indoors stops at the ceiling',body.jump.length===0,JSON.stringify(body.jump));
 ok('from the air you land on the roof',body.roof.length===0,JSON.stringify(body.roof));
 ok('and step off it to the ground outside',body.off.length===0,JSON.stringify(body.off));
 ok('a three-metre lurch does not get you in',!body.leap);
 await p.evaluate(()=>{WALK.pos.set(CITY.devicePos.x,1.15,CITY.devicePos.z+1);});
 await p.waitForFunction(()=>CITY.translator,null,{timeout:120000});
 s=await p.evaluate(()=>({text:CITY.bubble.text,voice:Object.keys(window.CITY_VOICE||{}).length,
   missing:[].concat(...Object.values(CITY_LINES)).filter(t=>!(window.CITY_VOICE||{})[t])}));
 ok('translator taken, every line has a voice',/Oversætteren virker/.test(s.text)&&s.missing.length===0,JSON.stringify(s));
 /* Prik: three residents, yes to friendship, three pearls, two houses, the balloon */
 const stage=()=>p.evaluate(()=>PRIK.data.stage);
 const at=(x,z)=>p.evaluate(([x,z])=>{WALK.pos.set(x,1.15,z);},[x,z]);
 await p.evaluate(()=>{CITY.cool=1e9;[3,4,5].forEach(i=>{CITY.bubble.t=0;citySpeak(i);});});
 await p.waitForFunction(()=>overlay.state==='up',null,{timeout:240000});
 await p.screenshot({path:out+'/prik_invite.png'});
 await p.evaluate(()=>overlay.yes.userData.onPress());
 ok('Prik asks to be friends after three residents',await stage()===1,await p.evaluate(()=>prikObjective()));
 for(let i=0;i<3;i++){
  const q=await p.evaluate(i=>({x:PRIK.pearls[i].position.x,z:PRIK.pearls[i].position.z}),i);
  const free=await p.evaluate(q=>{const c={x:q.x,z:q.z};cityResolve(c,.34);return Math.hypot(c.x-q.x,c.z-q.z);},q);
  ok('pearl '+i+' is not inside a wall',free<1,String(free));
  await at(q.x,q.z);await p.waitForFunction(i=>PRIK.data.pearls.indexOf(i)>=0,i,{timeout:240000});
 }
 ok('three pearls give the band',await stage()===2);
 for(const t of ['music','library']){
  const h=await p.evaluate(t=>{const h=CITY.houses.find(h=>h.type===t);return {x:h.x,z:h.z};},t);
  await at(h.x,h.z);await p.waitForFunction(t=>PRIK.data.seen.indexOf(t)>=0,t,{timeout:240000});
 }
 ok('two houses give the binoculars',await stage()===3&&await p.evaluate(()=>binoOwned()));
 await p.evaluate(()=>{msgTimer=0;msgEl.style.opacity=0;msgPlate.visible=false;PRIK.queue.length=0;PRIK.t=0;});
 await at(0,-45);
 const aim=()=>p.evaluate(()=>{const b=PRIK.balloon.position,dx=b.x-WALK.pos.x,dz=b.z-WALK.pos.z;
  WALK.yaw=Math.atan2(-dx,-dz);yaw=0;pitch=Math.atan2(b.y-WALK.pos.y,Math.hypot(dx,dz));});
 await aim();await p.waitForTimeout(3000);await p.screenshot({path:out+'/prik_naked_eye.png'});
 ok('looking without them does not find it',await stage()===3);
 await p.keyboard.press('KeyK');await aim();await p.waitForTimeout(3000);await p.screenshot({path:out+'/prik_binoculars.png'});
 await p.waitForFunction(()=>PRIK.data.stage===4,null,{timeout:240000});
 ok('the balloon is found with the binoculars',true);
 await p.keyboard.press('KeyK');await p.waitForTimeout(5000);await p.screenshot({path:out+'/prik_fireworks.png'});
 await p.reload();await p.waitForFunction(()=>typeof PRIK!=='undefined',null,{timeout:120000});
 ok('the friendship is remembered',await p.evaluate(()=>PRIK.data.stage===4&&PRIK.data.tr));
 /* the finer quality: the same town with grain, a shadow-casting evening sun, smoke and fireflies */
 await p.goto('http://127.0.0.1:8792/?gfx=flot&by='+SITE);
 await p.waitForFunction(()=>typeof St!=='undefined'&&document.getElementById('stageHint').textContent.length>5,null,{timeout:120000});
 await p.click('#btnFlat');
 await p.evaluate(()=>{setMode('auto');stopMission();commitDest('city');pressHyper();
  let n=0;while(St.phase!=='approach'&&n++<4000){St.t+=.05;updateFlight(.05);}
  pressLand();let i=0;while(St.phase!=='landed'&&i++<8000)updateFlight(.05);exitShip();});
 await p.waitForFunction(()=>WALK.active&&CITY.shadowDue===0,null,{timeout:240000});
 await p.waitForTimeout(4000);await p.screenshot({path:out+'/city_flot.png'});
 const hi=await p.evaluate(()=>({gfx:GFX,sun:!!CITY.sun,map:!!(CITY.sun&&CITY.sun.shadow.map),detail:!!CITY.lit.geometry.attributes.detail,
  smoke:CITY.chimneys.length,pressed:document.getElementById('gfxHigh').getAttribute('aria-pressed')}));
 ok('Flot: grain, evening sun with a shadow picture, smoke',hi.gfx==='high'&&hi.sun&&hi.map&&hi.detail&&hi.smoke>5&&hi.pressed==='true',JSON.stringify(hi));
 ok('no errors',errs.length===0,errs.slice(0,3).join(' | '));
 await b.close();srv.close();process.exit(fails?1:0);
})();
