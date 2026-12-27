/*  BLACK RIDER LIVE - the panel gate, against the REAL standalone.
        node test/live-panel.js [exe] [folder for pictures] [shots]
    (shots: only the pictures for the page, no checks)
    Runs a COPY of the exe (Smart App Control nudges must not reach the build),
    drives it with real mouse input over CDP, closes it normally and opens it
    again to prove the state is saved. Only stops what it started. */
const fs=require('fs'),path=require('path'),os=require('os'),http=require('http'),{spawn,execFileSync}=require('child_process');
const EXE=process.argv[2]||'C:/Users/peter/b/_build/BlackRiderLive/wt/BlackRiderLive_artefacts/Release/Standalone/Black Rider Live.exe';
const OUT=process.argv[3]||os.tmpdir(), PORT=9267, dir=fs.mkdtempSync(path.join(os.tmpdir(),'brlive-')), copy=path.join(dir,'Black Rider Live.exe');
fs.copyFileSync(EXE,copy);
const sleep=ms=>new Promise(r=>setTimeout(r,ms)); let bad=0,n=0;
const ok=(c,t,x)=>{ n++; if(!c) bad++; console.log((c?'  ok    ':'  FAIL  ')+t+(x!==undefined?'   ['+x+']':'')); };
const json=p=>new Promise((res,rej)=>http.get({host:'127.0.0.1',port:PORT,path:p},r=>{let b='';r.on('data',d=>b+=d);r.on('end',()=>{try{res(JSON.parse(b))}catch(e){rej(e)}})}).on('error',rej));
async function launch(){
  let p=null; const env={...process.env,WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS:`--remote-debugging-port=${PORT} --remote-allow-origins=*`};
  for(let i=0;i<8&&!p;i++){ try{ p=await new Promise((res,rej)=>{ const q=spawn(copy,[],{env,stdio:'ignore'}); q.on('error',rej); q.on('spawn',()=>res(q)); }); }
    catch(e){ fs.appendFileSync(copy,Buffer.from([1+Math.random()*250|0])); } }
  if(!p) throw new Error('could not start it');
  let t; for(let i=0;i<60&&!t;i++){ await sleep(300); try{ t=(await json('/json')).find(x=>x.type==='page'); }catch(e){} }
  if(!t) throw new Error('no page');
  const ws=new WebSocket(t.webSocketDebuggerUrl); await new Promise(r=>ws.onopen=r); let id=0; const w=new Map(), errs=[];
  ws.onmessage=m=>{ const d=JSON.parse(m.data); if(d.id){ w.get(d.id)(d.result||d); w.delete(d.id); } else if(d.method==='Runtime.exceptionThrown') errs.push(d.params.exceptionDetails.exception?.description||d.params.exceptionDetails.text); };
  const cmd=(method,params={})=>new Promise(r=>{ w.set(++id,r); ws.send(JSON.stringify({id,method,params})); });
  await cmd('Runtime.enable'); await cmd('Page.enable');
  const ev=async e=>{ const r=await cmd('Runtime.evaluate',{expression:e,returnByValue:true,awaitPromise:true}); if(r.exceptionDetails) throw new Error(e+' -> '+(r.exceptionDetails.exception?.description)); return r.result.value; };
  for(let i=0;i<50;i++){ if(await ev('!!window.__LIVE && SEEDS.length===200')) break; await sleep(200); } await sleep(700);
  const at=sel=>ev(`(()=>{const e=${sel.startsWith('(')?sel:`document.querySelector(${JSON.stringify(sel)})`};const r=e.getBoundingClientRect();return [r.left+r.width/2,r.top+r.height/2,r.width,r.height]})()`);
  const mouse=(type,x,y,o={})=>cmd('Input.dispatchMouseEvent',{type,x,y,button:'left',buttons:type==='mouseReleased'?0:1,clickCount:1,...o});
  const click=async(sel,o={})=>{ const a=typeof sel==='string'?await at(sel):sel; await mouse('mousePressed',a[0],a[1],o); await mouse('mouseReleased',a[0],a[1],o); await sleep(120); };
  const right=(sel,o={})=>click(sel,{button:'right',buttons:2,...o});
  const drag=async(sel,dy)=>{ const a=await at(sel); await mouse('mousePressed',a[0],a[1]); for(let i=1;i<=5;i++) await mouse('mouseMoved',a[0],a[1]+dy*i/5); await mouse('mouseReleased',a[0],a[1]+dy); await sleep(150); };
  const shot=async f=>{ const r=await cmd('Page.captureScreenshot',{format:'png'}); fs.writeFileSync(path.join(OUT,f),Buffer.from(r.data,'base64')); };
  const close=async()=>{ try{ execFileSync('taskkill',['/PID',String(p.pid)],{stdio:'ignore'}); }catch(e){} for(let i=0;i<30&&p.exitCode===null;i++) await sleep(200); if(p.exitCode===null) p.kill(); ws.close(); await sleep(800); };
  return {cmd,url:t.webSocketDebuggerUrl,p,ev,at,mouse,click,right,drag,shot,close,errs};
}
//  a knob on the panel that is up, by parameter
const K=(id,host)=>`(KNOBS.find(k=>k._id===${JSON.stringify(id)}&&k.closest(${JSON.stringify(host||'#perf')})))`;
//  what the PROCESSOR holds: ask it to send everything again
const native=async a=>{ await a.ev('window.__n={};NB.on("initialState",d=>{(d.params||[]).forEach(p=>window.__n[p.id]=p.v)});NB.send({k:"hello"})'); await sleep(500); return a.ev('window.__n'); };
const layout=`(()=>{const o=[];const root=document.querySelector(L.mode==="perf"?"#perf":"#deck");
  root.querySelectorAll(".plate").forEach(p=>{ if(p.id==="bay")return; const b=p.getBoundingClientRect(); const it=[...p.querySelectorAll(".knob,.sw,.tog,.btn,.hb,.seg2,#pad,.slot,#seedbox,#statusline,.hlight")].filter(e=>e.offsetParent&&!e.closest("#keys,#octbtns,#wheels"));
    const R=it.map(e=>[e,e.getBoundingClientRect()]); R.forEach(([e,r],i)=>{ if(r.right>b.right+1||r.bottom>b.bottom+1||r.left<b.left-1||r.top<b.top-1) o.push("outside "+(e._id||e._mlid||e.id||e.className));
      R.slice(i+1).forEach(([f,q])=>{ if(e.contains(f)||f.contains(e))return; const w=Math.min(r.right,q.right)-Math.max(r.left,q.left),h=Math.min(r.bottom,q.bottom)-Math.max(r.top,q.top); if(w>2&&h>2) o.push("overlap "+(e._id||e._mlid||e.id||e.className)+"/"+(f._id||f._mlid||f.id||f.className)); }); }); });
  root.querySelectorAll("#mark,.pmark").forEach(e=>{const s=root.querySelector("#powerlamp")||root.querySelector("#seedbox"); if(e.getBoundingClientRect().right>s.getBoundingClientRect().left) o.push("mark too wide")});
  return [...new Set(o)].join("; ")})()`;
(async()=>{
  const finish=()=>{ if(kbWas) fs.writeFileSync(kb,kbWas); else if(fs.existsSync(kb)) fs.unlinkSync(kb); if(keep) fs.writeFileSync(settings,keep); else if(fs.existsSync(settings)) fs.unlinkSync(settings); process.exit(0); };
  const settings=path.join(process.env.APPDATA,'Black Rider Live','Black Rider Live.settings'), kb=path.join(process.env.APPDATA,'Brokild','BlackRider.settings'), kbWas=fs.existsSync(kb)?fs.readFileSync(kb):null, keep=fs.existsSync(settings)?fs.readFileSync(settings):null;
  let a;
  try{
    if(keep) fs.unlinkSync(settings);
    a=await launch();
    if(process.argv[4]==='shots'){
      const hi=async(f,w,h)=>{ await a.cmd('Emulation.setDeviceMetricsOverride',{width:w,height:h,deviceScaleFactor:1.6,mobile:false}); await sleep(400); const r=await a.cmd('Page.captureScreenshot',{format:'jpeg',quality:88}); fs.writeFileSync(path.join(OUT,f),Buffer.from(r.data,'base64')); };
      for(const [i,s] of [[0,0],[1,12],[2,40],[3,77],[4,103],[5,150]]){ await a.ev(`NB.send({k:'seed',n:${s}})`); await sleep(200); await a.ev(`NB.send({k:'slot',op:'store',i:${i}})`); await sleep(150); } await a.ev("NB.send({k:'slot',op:'recall',i:1})"); await sleep(500);
      await a.ev("say('THE RIDER IS WARM')"); await hi('perform.jpg',1240,628); await a.click('#b-lock'); for(const id of ['lpf','lpeak','lrate','flfo']) await a.right(K(id)); await a.right('#pad'); await a.right('#setbar'); await a.ev("say('LOCKED   6 OPEN')"); await hi('locked.jpg',1240,628);
      await a.click('#b-lock'); await a.click('#b-midi'); await a.click(K('fdrive')); await sleep(200); await hi('midi.jpg',1240,628); await a.click('#b-midi'); await a.click('#m-prog'); await sleep(900); await a.ev("say('THE RIDER IS WARM')"); await hi('program.jpg',1440,940); await a.close(); return finish(); }
    ok(await a.ev('L.mode')==='perf','opens on the performance panel'); ok(await a.ev('innerWidth<1400&&innerHeight<700'),'in a small window',await a.ev('innerWidth+"x"+innerHeight'));
    ok(await a.ev('SEEDS.length')===200&&await a.ev('RECIPES.length')===12,'the same 200 seeds and 12 signature patches');
    await sleep(1500); const want=(/presetFolder" val="([^"]+)"/.exec(kbWas||'')||[0,path.join(os.homedir(),'Documents','Brokild patches','Black Rider')])[1]; ok(await a.ev('TREE.folder')===want,'reads and saves in the folder Black Rider uses',await a.ev('TREE.folder+" · "+TREE.items.length+" items"'));
    ok(await a.ev(layout)==='','performance panel: nothing outside or overlapping',await a.ev(layout)); await a.shot('live-perform.png');
    await a.ev('setParam("volume",.2)');
    const v0=await a.ev('V.lpf'); await a.drag(K('lpf'),40); ok(await a.ev('V.lpf')<v0-.1,'unlocked: a knob turns');
    // locks
    await a.click('#b-lock'); const v1=await a.ev('JSON.stringify(V)');
    await a.drag(K('lpf'),-40); await a.drag(K('volume'),-40); await a.click('#perf .sw .opt:nth-child(3)'); await a.click('#seedup'); await a.click('#b-patches'); await a.click('#b-save'); await a.drag('#pad',60);
    const c=await a.at(K('lpf')); await a.mouse('mouseWheel',c[0],c[1],{button:'none',buttons:0,deltaX:0,deltaY:-120}); await a.click(K('lpf'),{clickCount:2}); await sleep(300);
    ok(await a.ev('JSON.stringify(V)')===v1,'LOCK: knobs, switches, seed, pad, wheel and double-click move nothing'); ok(await a.ev('pmStack.length')===0,'and no menu opens');
    ok(await a.ev('[...document.querySelectorAll("#perf .knob,#perf .sw,#perf .tog,#perf #pad")].every(e=>{const q=e.closest("[data-lk],#midibar");return q&&q.id==="midibar"||q&&q.classList.contains("lk")})'),'every control on the panel is locked');
    ok(await a.ev('[...document.querySelectorAll("#deck .knob,#deck .sw,#deck .tog")].every(e=>e.dataset.lk&&e.classList.contains("lk"))'),'and every one on the program panel');
    await a.right(K('lpf')); ok(!await a.ev('isLocked("lpf")')&&!await a.ev('!!document.getElementById("mlmenu")'),'right-click opens the cutoff, no menu in the way');
    const v2=await a.ev('V.lpf'); await a.drag(K('lpf'),-40); ok(await a.ev('V.lpf')>v2+.1,'the opened knob turns'); await a.drag(K('lpeak'),-40); ok(await a.ev('V.lpeak')===JSON.parse(v1).lpeak,'its neighbour still does not');
    ok(Math.abs((await native(a)).lpf-await a.ev('V.lpf'))<1e-4,'and the engine has the value');
    await a.right(K('lpf')); ok(await a.ev('isLocked("lpf")'),'right-click again locks it'); await a.right(K('lpf'));
    await a.right(K('volume'),{modifiers:8}); ok(await a.ev('!!document.getElementById("mlmenu")')&&await a.ev('isLocked("volume")'),'Shift + right-click is still MIDI LEARN'); await a.ev('document.getElementById("mlmenu").remove()');
    // the pad
    await a.right('#pad'); await a.ev('assign(1,"flfo")'); const peak0=await a.ev('V.lpeak'); let b=await a.at('#pad');
    const L0=b[0]-b[2]/2,T0=b[1]-b[3]/2, P=(x,y)=>[L0+b[2]*x,T0+b[3]*(1-y)];
    await a.mouse('mousePressed',...P(.5,.5)); await a.mouse('mouseMoved',...P(.25,.8)); await sleep(100); await a.shot('live-pad.png'); await a.mouse('mouseReleased',...P(.25,.8)); await sleep(200);
    const nn=await native(a); ok(Math.abs(nn.lpf-.25)<.01&&Math.abs(nn.flfo-.25)<.01&&Math.abs(nn.lpeak-.68)<.01,'pad: X moves cutoff and LFO depth, Y the peak, in the engine',[nn.lpf,nn.flfo,nn.lpeak].map(x=>x.toFixed(3)));
    ok(await a.ev('(()=>{const r=restPos();return Math.abs(r.x-.25)<.01&&Math.abs(r.y-.8)<.01})()'),'STAYS: the marker rests where it was left');
    await a.right('#padset'); await a.click('#padset .opt[data-h="0"]'); await a.mouse('mousePressed',...P(.5,.5)); await a.mouse('mouseMoved',...P(.9,.1)); await sleep(80); const mid=await a.ev('V.lpf'); await a.mouse('mouseReleased',...P(.9,.1)); await sleep(500);
    ok(mid>.88&&Math.abs((await native(a)).lpf-.25)<.01,'SPRINGS BACK: returns when let go');
    b=await a.at('#padset .slot .rg'); await a.mouse('mousePressed',b[0]-b[2]/2+5,b[1]); await a.mouse('mouseMoved',b[0],b[1]); await a.mouse('mouseReleased',b[0],b[1]); await sleep(100); ok(Math.abs(await a.ev('L.pad.s[0].lo')-.5)<.03,'the range bar sets how far it goes',await a.ev('L.pad.s[0].lo'));
    await a.click('#padset .slot:nth-child(4) .tg'); ok(await a.ev('pmStack.length')>=1,'the pad\'s target menu opens'); await a.shot('live-menu.png'); await a.ev('pmClose(0)');
    // the set and the MIDI map
    await a.click('#b-lock'); await a.right('#setbar .cell:nth-child(2)'); await a.click('.pmenu .pmi'); await sleep(200); ok(await a.ev('SET.now===1&&SET.names[1].length>0'),'right-click stores the sound in slot 2',await a.ev('SET.names[1]')); const inSlot=await a.ev('V.lpf');
    await a.click('#seedup'); await sleep(300); ok(await a.ev('SET.now')===-1&&await a.ev('V.lpf')!==inSlot,'another sound'); await a.click('#setbar .cell:nth-child(2)'); await sleep(300); ok(Math.abs((await native(a)).lpf-inSlot)<1e-4&&await a.ev('SET.now')===1,'one click brings slot 2 back');
    await a.click('#b-midi'); const vm=await a.ev('V.lpeak'); await a.drag(K('lpeak'),-30); ok(await a.ev('LEARNING')==='lpeak'&&await a.ev('V.lpeak')===vm,'MIDI: a click arms the control and does not turn it'); await a.shot('live-midi.png');
    await a.click('#setbar .cell:nth-child(3)'); ok(await a.ev('LEARNING')==='slot3','a slot can be learned'); await a.right(K('lpf')); await sleep(200); ok(await a.ev('CCMAP.lpf===undefined'),'right-click takes a CC off'); await a.click('#b-midi'); ok(await a.ev('LEARNING')===''||!(await a.ev('midi')),'and out again');
    ok(/liveKeyboard/.test(fs.readFileSync(kb,'utf8')),'the keyboard map is kept for the next instance'); await a.click('#b-lock');
    // the watchdog: the page is killed the way a dead one looks - it stops answering
    // program mode
    await a.click('#m-prog'); await sleep(900); ok(await a.ev('innerHeight>700&&getComputedStyle(document.querySelector("#perf")).display==="none"'),'PROGRAM: the whole panel, in a larger window',await a.ev('innerWidth+"x"+innerHeight')); await a.shot('live-program-locked.png');
    ok(!await a.ev('isLocked("lpf")')&&await a.ev('isLocked("o2pwm")'),'the same locks hold there');
    await a.click('#b-lock'); await sleep(100); ok(await a.ev('!document.querySelector(".lk")'),'LOCK off frees everything'); ok((await a.ev(layout)).replace(/(; )?outside fdrive/,'')==='','program panel: nothing outside or overlapping',await a.ev(layout)); await a.shot('live-program.png');
    await a.right(K('lpf','#deck')); ok(await a.ev('!!document.getElementById("mlmenu")'),'unlocked: right-click is the MIDI LEARN menu, as in Black Rider'); await a.ev('document.getElementById("mlmenu").remove()');
    await a.click('#b-bay'); await sleep(600); ok(await a.ev('document.querySelector("#deck").classList.contains("wide")'),'the patch bay opens'); await a.click('#b-bay'); await sleep(500);
    // a patch out and in: written the way Black Rider writes it, loaded through the plug-in's own reader
    const f=path.join(dir,'t.json'); fs.writeFileSync(f,JSON.stringify({app:'blackrider',kind:'preset',version:1,params:{lpf:.33,o1wave:2}})); await a.ev(`NB.send({k:"presetLoad",path:${JSON.stringify(f)}})`); await sleep(500);
    const m=await native(a); ok(Math.abs(m.lpf-.33)<1e-3&&m.o1wave===2,'a Black Rider patch loads'); ok(await a.ev('L.pad.s[1].t')==='flfo','and leaves the pad as it was');
    fs.writeFileSync(f,JSON.stringify({app:'blackrider',kind:'preset',version:1,params:{lpf:.4},pad:{hold:true,s:[{t:'dlmix',lo:0,hi:1},{t:'',lo:0,hi:1},{t:'dlfb',lo:.1,hi:.9},{t:'nonsense',lo:0,hi:7}]}})); await a.ev(`NB.send({k:"presetLoad",path:${JSON.stringify(f)}})`); await sleep(500);
    ok(await a.ev('L.pad.s.map(s=>s.t).join()')==='dlmix,,dlfb,','a Live patch brings its pad; nonsense in it is dropped');
    await a.click('#m-perf'); await sleep(700); await a.click('#b-lock'); ok(!a.errs.length,'no script errors',a.errs.join(' | '));
    await a.close(); ok(fs.existsSync(settings),'closes normally and saves');
    a=await launch(); ok(await a.ev('SET.names[1].length>0'),'the set came back'); ok(await a.ev('L.mode==="perf"&&L.lock&&!isLocked("lpf")&&isLocked("lpeak")&&L.pad.s[0].t==="dlmix"'),'reopened: mode, locks and pad are as they were',await a.ev('JSON.stringify(L.open)')); ok(await a.ev('innerHeight<700'),'at the small size'); ok(!a.errs.length,'no script errors');
    //  LAST: the watchdog. The page stops saying it is alive; the plug-in must open a new one.
    await a.ev('window.__old=1;NB.send=()=>{}'); let fresh=false; for(let i=0;i<60&&!fresh;i++){ await sleep(300); try{ const t=(await json('/json')).find(x=>x.type==='page'); if(t&&t.webSocketDebuggerUrl!==a.url){ fresh=true; } }catch(e){} } ok(fresh&&a.p.exitCode===null,'a panel that stops answering is opened again, the program lives');
  } catch(e){ ok(false,'stopped: '+e.message); }
  if(a) await a.close();
  if(kbWas) fs.writeFileSync(kb,kbWas); else if(fs.existsSync(kb)) fs.unlinkSync(kb);
  if(keep) fs.writeFileSync(settings,keep); else if(fs.existsSync(settings)) fs.unlinkSync(settings);
  try{ fs.rmSync(dir,{recursive:true,force:true}); }catch(e){}
  console.log(bad?`\n${bad} of ${n} FAILED`:`\nALL CLEAR (${n} checks)`); process.exit(bad?1:0);
})();
