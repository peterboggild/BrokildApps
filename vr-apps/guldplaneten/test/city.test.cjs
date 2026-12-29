/* Byplaneten: the town flies you down to the pad (Autopilot and Let), the walls hold, the doorways let you
 * through, the townsfolk's paths are clear, the translator works, and Historie keeps the planet shut.
 *   PLAYWRIGHT=<dir>/playwright-core [THREE_JS=<three r128 build/three.min.js>] node vr-apps/guldplaneten/test/city.test.cjs
 * Screenshots go to SHOTS or the temp folder. */
const fs=require('fs'),path=require('path'),http=require('http');
const {chromium}=require(process.env.PLAYWRIGHT||'playwright-core');
const root=path.join(__dirname,'..')+path.sep;
const out=process.env.SHOTS||require('os').tmpdir();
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
 await p.goto('http://127.0.0.1:8792/');
 await p.waitForFunction(()=>typeof St!=='undefined'&&document.getElementById('stageHint').textContent.length>5,null,{timeout:120000});
 await p.click('#gameStory');
 ok('Historie: the town is shut',await p.evaluate(()=>!destOpen('city')&&/Fri leg/.test(lockedWhy('city'))));
 await p.click('#gameFree');await p.click('#btnFlat');await p.waitForTimeout(1500);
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
 ok('every doorway lets you in',g.houses===21&&g.stuck.length===0,JSON.stringify(g));
 ok('walls hold',g.leaks.length===0,JSON.stringify(g.leaks));
 await p.evaluate(()=>exitShip());await p.waitForTimeout(3000);
 let s=await p.evaluate(()=>{CITY.cool=0;citySpeak(0);return {tr:CITY.translator,walk:WALK.active,obj:objectiveText()};});
 ok('out of the ship, no translator yet',s.walk&&!s.tr&&/OVERSÆTTEREN/.test(s.obj),JSON.stringify(s));
 await p.evaluate(()=>{WALK.pos.set(CITY.devicePos.x,1.15,CITY.devicePos.z+1);});
 await p.waitForFunction(()=>CITY.translator,null,{timeout:120000});
 s=await p.evaluate(()=>({text:CITY.bubble.text,voice:Object.keys(window.CITY_VOICE||{}).length,
   missing:[].concat(...Object.values(CITY_LINES)).filter(t=>!(window.CITY_VOICE||{})[t])}));
 ok('translator taken, every line has a voice',/Oversætteren virker/.test(s.text)&&s.missing.length===0,JSON.stringify(s));
 ok('no errors',errs.length===0,errs.slice(0,3).join(' | '));
 await b.close();srv.close();process.exit(fails?1:0);
})();
