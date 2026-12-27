"use strict";
/* ═════════════════════════════════════════════════════════════════════════
   BLACK RIDER LIVE
   Runs after the Black Rider page, in the same scope, and adds these things:

     LOCK      one switch freezes every control. Right-click a control to open
               it; right-click again to shut it. Locks guard the PANEL (mouse
               and touch): MIDI knobs and host automation still get through,
               because those were bound on purpose.
     PERFORM   a small panel with what a hand reaches for on stage. The same
               knobs, drawn by the same makeKnob, on the same parameters.
     THE SET   eight whole patches in the project, one press away, from the panel,
               a pad on the keyboard, the host or Program Change.
     MIDI      click a control, turn a knob on the keyboard. The keyboard is
               remembered for every new instance.
     THE PAD   an X/Y pad; each axis drives up to two parameters of choice.

   ui.html is NOT edited for any of this, so Black Rider itself cannot change.
   The state below belongs to the project (native side keeps it as one string);
   a saved patch carries the pad's assignments and nothing else of it.
   ═════════════════════════════════════════════════════════════════════════ */
const PERF_W=1240, PERF_H=628, PROG_W=1440, WIDE_W=2000, PROG_H=940;
const PAD_W=352, PAD_H=300;
const AXES=["X","X+","Y","Y+"];
const PAD_DEFAULT=()=>({ hold:true, s:[{t:"lpf",lo:0,hi:1},{t:"",lo:0,hi:1},{t:"lpeak",lo:0,hi:.85},{t:"",lo:0,hi:1}] });
let midi=false;                                  // the MIDI map is open; never saved
const L={ mode:"perf", lock:false, pickup:true, open:[], pad:PAD_DEFAULT(), w:PERF_W, h:PERF_H };

const TARGETS=[
  ["FILTER",["lpf","lpeak","hpf","hpeak","fdrive","fenv","fkey","flfo"]],
  ["OSCILLATORS",["o1lvl","o1fine","o1semi","o1pw","o1pwm","o2lvl","o2fine","o2semi","o2pw","o2pwm","o2fm","sublvl","nzlvl","ringlvl"]],
  ["LFO",["lrate","lpitch","lwheel"]],
  ["ENVELOPES",["e1a","e1d","e1s","e1r","e2a","e2d","e2s","e2r"]],
  ["VOICE",["glide","udet","spread","tune","vintage","volume"]],
  ["EFFECTS",["drv","drvtone","chrate","chdepth","chmix","dltime","dlfb","dltone","dlwow","dlmix","spdwell","sptone","spmix"]],
  ["PLAYING",["@wheel","@bend"]]];
const TARGET_IDS=TARGETS.reduce((a,g)=>a.concat(g[1]),[]);
const LKNAME={"@wheel":"MOD WHEEL","@bend":"PITCH BEND","@pad":"THE PAD","@padset":"PAD SETTINGS","@patches":"PATCHES","@load":"LOAD","@save":"SAVE",
  "@random":"RANDOM","@bwfx":"BWFX","@bay":"PATCH CABLES","@set":"THE SET","@midi":"MIDI MAP","seed":"SEED"};
const nameOf=id=>LKNAME[id]||PNAME[id]||id.toUpperCase();

/* ── state in and out ─────────────────────────────────────────────────── */
function normalise(d){
  d = d&&typeof d==="object" ? d : {};
  L.mode = d.mode==="prog" ? "prog" : "perf";
  L.lock = !!d.lock; L.pickup = d.pickup!==false;
  L.open = Array.isArray(d.open) ? d.open.filter(x=>typeof x==="string") : [];
  const p=PAD_DEFAULT(), q=d.pad;
  if(q&&Array.isArray(q.s)){
    p.hold = q.hold!==false;
    const num=(v,f)=> typeof v==="number"&&isFinite(v) ? clamp(v,0,1) : f;
    p.s = p.s.map((def,i)=>{ const s=q.s[i]; if(!s) return def;
      return { t:TARGET_IDS.indexOf(s.t)>=0?s.t:"", lo:num(s.lo,0), hi:num(s.hi,1) }; });
  }
  L.pad=p;
}
let lastSentState="";
function commit(){
  const wide=$("#deck").classList.contains("wide");
  L.w = L.mode==="perf"?PERF_W:(wide?WIDE_W:PROG_W); L.h = L.mode==="perf"?PERF_H:PROG_H;
  const s=JSON.stringify(L);
  if(s===lastSentState) return;
  lastSentState=s; NB.send({k:"live",s});
}

/* ── the locks ────────────────────────────────────────────────────────── */
function isLocked(id){ return L.lock && L.open.indexOf(id)<0; }
function lkOf(t){ return t&&t.closest ? t.closest("[data-lk]") : null; }
function tag(e,id){ if(e) e.dataset.lk=id; }
function tagAll(){
  KNOBS.forEach(k=>{ tag(k,k._id); k.dataset.ml=k._id; }); MLEL.forEach(k=>{ k.dataset.ml=k._mlid; if(!/^slot/.test(k._mlid)) tag(k,k._mlid); });
  tag($("#b-midi"),"@midi"); tag($("#setbar"),"@set");
  tag($("#seedbox"),"seed"); tag($("#b-patches"),"@patches"); tag($("#b-load"),"@load"); tag($("#b-save"),"@save");
  tag($("#b-random"),"@random"); tag($("#b-bwfx"),"@bwfx"); tag($("#bay"),"@bay");
}
function paintLocks(){
  document.querySelectorAll("[data-lk]").forEach(e=>{ const id=e.dataset.lk;
    e.classList.toggle("lk", isLocked(id)); e.classList.toggle("lkopen", L.lock&&!isLocked(id)); });
  $("#b-lock").classList.toggle("on",L.lock);
  $("#b-lock path").setAttribute("d", L.lock?"M3.5 6V4a2.5 2.5 0 0 1 5 0v2":"M3.5 6V4a2.5 2.5 0 0 1 4.8-1");
}
function setLock(on){ L.lock=on; if(on) setMidi(false); paintLocks(); commit(); pmClose(0);
  say(!on?"ALL CONTROLS FREE":L.open.length?"LOCKED   "+L.open.length+" OPEN":"RIGHT-CLICK OPENS A KNOB"); }
function toggleOpen(id){
  const i=L.open.indexOf(id); if(i<0) L.open.push(id); else L.open.splice(i,1);
  paintLocks(); commit(); say(nameOf(id)+(i<0?"   OPEN":"   LOCKED")); }
/*  Caught on the window, before any control hears of it: one place that says
    no, instead of a test inside every control. */
const guard=e=>{
  if(midi){ const m=e.target.closest&&e.target.closest("[data-ml]"); if(m){ e.stopImmediatePropagation(); if(e.cancelable) e.preventDefault();
      if(e.type==="pointerdown"&&e.button===0){ const id=m.dataset.ml; NB.send({k:"learn",id,on:LEARNING!==id}); } return; } }
  if(!L.lock) return; const t=lkOf(e.target); if(!t) return;
  const right=e.type==="pointerdown"&&e.button===2;
  if(!right && !isLocked(t.dataset.lk)) return;
  e.stopImmediatePropagation(); if(e.cancelable&&!right) e.preventDefault();
  if(e.type==="pointerdown"&&!right){ pmClose(0); say(nameOf(t.dataset.lk)+" IS LOCKED"); }
};
["pointerdown","click","dblclick","wheel"].forEach(n=>addEventListener(n,guard,{capture:true,passive:false}));
addEventListener("contextmenu",e=>{
  if(midi){ const m=e.target.closest&&e.target.closest("[data-ml]"); if(m){ e.preventDefault(); e.stopImmediatePropagation(); NB.send({k:"unlearn",id:m.dataset.ml}); } return; }
  if(!L.lock||e.shiftKey) return;               // unlocked, or shift: the MIDI LEARN menu as before
  const t=lkOf(e.target); if(!t) return;
  e.preventDefault(); e.stopImmediatePropagation(); toggleOpen(t.dataset.lk);
},{capture:true});

/* ── the two panels ───────────────────────────────────────────────────── */
function place(){
  const pf=L.mode==="perf", d=pf?$("#perf"):$("#deck"), W=pf?PERF_W:deckWidth(), H=pf?PERF_H:PROG_H;
  const s=Math.min(innerWidth/W, innerHeight/H);
  d.style.transform="translate("+((innerWidth-W*s)/2)+"px,"+((innerHeight-H*s)/2)+"px) scale("+s+")";
}
fitDeck=place;                                  // the page's own calls...
addEventListener("resize",place);               // ...and after its listener, which kept the old one
setWide=function(open,ask){
  $("#deck").classList.toggle("wide",open); $("#b-bay").classList.toggle("on",open); place();
  try{ localStorage.setItem("blackRider.wide", open?"1":"0"); }catch(e){}
  if(L.mode==="prog"&&ask) { commit(); say(open?"PATCH BAY OPEN":"CABLES STAY IN"); }
};
/*  The seed dial, the status line and the patch menus exist once and move to
    whichever panel is up; a moved node keeps its listeners. */
function setMode(m){
  L.mode=m; const pf=m==="perf"; pmClose(0);
  $("#fit").classList.toggle("perf",pf);
  $(pf?"#phdr":"#hdr").append($("#seedbox"),$("#statusline"),$("#build"),$("#midibar"));
  if(pf) $("#phdrbtns").append($("#b-patches"),$("#b-save"),$("#b-load"),$("#livebtns"));
  else { const h=$("#hdrbtns"); ["#b-patches","#b-save","#b-load"].forEach(q=>h.insertBefore($(q),$("#b-random"))); h.append($("#livebtns")); }
  $("#m-prog").classList.toggle("on",!pf); $("#m-perf").classList.toggle("on",pf);
  place();
}

function buildLiveHeader(){
  const lv=document.createElement("span"); lv.className="livetag"; lv.textContent="LIVE"; $("#mark").append(" ",lv);
  $("#submark").style.display="none"; document.title="BLACK RIDER LIVE";
  const ab=$("#aboutBox > div > div"); ab.textContent="BLACK RIDER LIVE";
  $("#aboutBox p").insertAdjacentHTML("beforebegin",'<p style="font-size:13px;line-height:1.65;color:#ffd9a0;margin:.6em 0;font-family:Arial,sans-serif">'
    +'The stage version. LOCK freezes the panel and a right-click opens the controls you need. PERFORM is the small panel with the pad. '
    +'With LOCK on, Shift and right-click is MIDI LEARN.</p>');
  const b=el("div","",$("#hdrbtns")); b.id="livebtns";
  const k=el("div","hb",b); k.id="b-lock"; k.title="Lock every control. Then right-click the ones you need to open them. Right-click LOCK itself to shut them all again.";
  k.innerHTML='<svg width="12" height="13" viewBox="0 0 12 13"><path fill="none" stroke="currentColor" stroke-width="1.6"/><rect x="1.5" y="6" width="9" height="6.5" rx="1" fill="currentColor"/></svg>LOCK';
  const md=el("div","hb",b); md.id="b-midi"; md.textContent="MIDI"; md.title="The MIDI map: click a control, turn a knob on the keyboard. Remembered for every new Black Rider Live."; md.addEventListener("click",()=>setMidi(!midi));
  k.addEventListener("click",()=>setLock(!L.lock));
  k.addEventListener("contextmenu",e=>{ e.preventDefault(); L.open=[]; paintLocks(); commit(); say("NONE LEFT OPEN"); });
  const sg=el("div","seg2",b);
  [["m-prog","PROGRAM","prog","The whole machine"],["m-perf","PERFORM","perf","The small panel for playing live"]].forEach(a=>{
    const d=el("div","",sg); d.id=a[0]; d.textContent=a[1]; d.title=a[3]; d.addEventListener("click",()=>{ setMode(a[2]); commit(); }); });
}
function plate(x,y,w,h,name,small){ const p=el("div","plate",$("#perf"));
  p.style.cssText="left:"+x+"px;top:"+y+"px;width:"+w+"px;height:"+h+"px"; const n=el("div","pname",p); n.textContent=name;
  if(small){ const s=el("small","",n); s.textContent=small; } screws(p,w,h); return p; }
/* ── the MIDI map ─────────────────────────────────────────────────────── */
function setMidi(on){ midi=on; if(!on&&LEARNING) NB.send({k:"learn",id:LEARNING,on:false}); document.body.classList.toggle("midimap",on); $("#b-midi").classList.toggle("on",on); $("#midibar").style.display=on?"block":"none"; pmClose(0); paintMidi(); }
function paintMidi(){ $("#mb-pick").classList.toggle("on",L.pickup); $("#mb-jump").classList.toggle("on",!L.pickup);
  $("#mb-say").textContent=LEARNING?"NOW TURN A KNOB ON THE KEYBOARD":"CLICK A CONTROL ON THE PANEL"; }
function buildMidiBar(){ const b=el("div","",$("#hdr")); b.id="midibar";
  b.innerHTML='<div id="mb-say"></div><div id="mb-heard"><i class="lamp"></i><span>NOTHING HEARD YET</span></div><div class="sw" style="left:8px;top:25px"><div class="opt" id="mb-pick">PICK UP</div><div class="opt" id="mb-jump">JUMP</div><div class="opt" id="mb-mine">MY KEYBOARD</div><div class="opt" id="mb-clear">CLEAR ALL</div></div>';
  $("#mb-heard").title="What arrives from the keyboard. If this stays dark when you turn a knob, the host keeps the knob to itself: in Ableton Live arm the track, or set the keyboard\u2019s Control Surface to None, or map the knob in Live\u2019s own MIDI map - every stage control is already on the device.";
  $("#mb-pick").title="A knob waits until it passes the value the sound has. No jumps after a change of patch."; $("#mb-jump").title="A knob always takes over at once.";
  $("#mb-mine").title="Back to the map you made last, in any project.";
  $("#mb-pick").onclick=()=>{ L.pickup=true; paintMidi(); commit(); }; $("#mb-jump").onclick=()=>{ L.pickup=false; paintMidi(); commit(); };
  $("#mb-mine").onclick=()=>NB.send({k:"mykeyboard"}); $("#mb-clear").onclick=()=>NB.send({k:"clearcc"}); }
/* ── the set ──────────────────────────────────────────────────────────── */
let SET={names:["","","","","","","",""],now:-1,name:""};
function paintSet(){ document.querySelectorAll("#setbar .cell").forEach((c,i)=>{ const n=SET.names[i]||""; c.querySelector("b").textContent=n?n.toUpperCase():"EMPTY"; c.classList.toggle("none",!n); c.classList.toggle("now",i===SET.now); }); }
function slotMenu(i,c){ pmClose(0); const m=el("div","pmenu",document.body); pmStack[0]=m; pmStack.length=1;
  const item=(t,f)=>pmRow(m,t).addEventListener("click",e=>{ e.stopPropagation(); pmClose(0); f(); });
  item("STORE \u201c"+(SET.name||"THIS SOUND").toUpperCase()+"\u201d IN "+(i+1),()=>NB.send({k:"slot",op:"store",i}));
  if(SET.names[i]) item("EMPTY SLOT "+(i+1),()=>NB.send({k:"slot",op:"clear",i}));
  pmPlace(m,c.getBoundingClientRect(),"below"); }
function buildSet(){ const p=el("div","plate",$("#perf")); p.style.cssText="left:34px;top:80px;width:1172px;height:40px"; const n=el("div","pname",p); n.textContent="SET"; n.style.top="12px";
  const b=el("div","",p); b.id="setbar"; b.title="Click: play it. Right-click: store the sound you have now. Click MIDI and then a slot to put it on a pad.";
  for(let i=0;i<8;i++){ const c=el("div","cell none",b); el("span","",c).textContent=i+1; el("b","",c); c._mlid="slot"+(i+1); PNAME[c._mlid]="SET "+(i+1); MLEL.push(c);
    c.addEventListener("click",()=>SET.names[i]?NB.send({k:"slot",op:"recall",i}):slotMenu(i,c));
    c.addEventListener("contextmenu",e=>{ e.preventDefault(); slotMenu(i,c); }); } }
function buildPerf(){
  const pf=el("div","",$("#fit")); pf.id="perf";
  ["l","r"].forEach(s=>{ const c=el("div","cheek "+s,pf); [14,602].forEach(y=>{ el("i","",c).style.top=y+"px"; }); });
  [0,622].forEach(y=>{ el("div","rail",pf).style.top=y+"px"; });
  const h=el("div","plate",pf); h.id="phdr"; screws(h,1172,62);
  const m=el("div","pmark",h); m.innerHTML='BLACK RIDER <span class="livetag">LIVE</span>'; el("div","",h).id="phdrbtns";

  buildSet();
  let p=plate(34,126,380,274,"VCO 1");
  const n2=el("div","pname",p); n2.textContent="VCO 2"; n2.style.left="200px";
  const vl=el("div","vline",p); vl.style.cssText="left:188px;top:14px;height:246px";
  makeSwitch(p,"o1wave",14,46,"WAVE",{icons:true}); makeSwitch(p,"o1oct",14,88,"RANGE",{width:34});
  makeKnob(p,"o1lvl",14,120,70,"LEVEL"); makeKnob(p,"o1pw",106,128,56,"WIDTH");
  makeKnob(p,"sublvl",22,204,50,"SUB"); makeKnob(p,"nzlvl",109,204,50,"NOISE");
  makeSwitch(p,"o2wave",202,46,"WAVE",{icons:true}); makeSwitch(p,"o2oct",202,88,"RANGE",{width:34});
  makeKnob(p,"o2lvl",202,120,70,"LEVEL"); makeKnob(p,"o2fine",294,128,56,"FINE",{bipolar:true});
  makeToggle(p,"o2sync",215,216,"SYNC",true); makeKnob(p,"o2fm",297,204,50,"FM");

  p=plate(420,126,400,274,"FILTER");
  makeSwitch(p,"fmodel",222,8,"",{width:52});
  label(p,14,40,"HIGH PASS",150); label(p,186,40,"LOW PASS",200);
  makeKnob(p,"hpf",14,72,80,"CUTOFF"); makeKnob(p,"hpeak",108,86,56,"PEAK");
  makeKnob(p,"lpf",184,50,118,"CUTOFF"); makeKnob(p,"lpeak",312,76,76,"PEAK");
  makeKnob(p,"fenv",22,196,54,"EG 1",{bipolar:true}); makeKnob(p,"e1d",118,196,54,"DECAY"); makeKnob(p,"fkey",218,196,54,"KEY"); makeKnob(p,"fdrive",323,196,54,"DRIVE");

  p=plate(34,408,258,206,"LFO");
  makeSwitch(p,"lwave",14,38,"",{icons:true});
  makeKnob(p,"lrate",10,76,70,"RATE"); makeKnob(p,"flfo",88,88,50,"CUTOFF"); makeKnob(p,"lpitch",145,88,50,"PITCH");
  makeKnob(p,"lwheel",202,88,50,"WHEEL").title="How much vibrato the mod wheel brings in. At zero the wheel does nothing to the pitch.";
  const wl=el("div","",p); wl.id="wheelread"; wl.title="Where the mod wheel stands. If a vibrato will not go away, look here: PANIC brings it home.";
  makeSyncRow(p,"lsync","lfeel",11,174);
  p=plate(298,408,142,206,"SHAPE");
  makeKnob(p,"e2a",14,38,52,"ATTACK"); makeKnob(p,"e2r",78,38,52,"RELEASE"); makeKnob(p,"e2s",14,122,52,"SUSTAIN"); makeKnob(p,"glide",78,122,52,"GLIDE");
  p=plate(446,408,236,206,"EFFECTS");
  makeKnob(p,"drv",16,38,54,"DRIVE"); makeKnob(p,"chmix",92,38,54,"CHORUS"); makeKnob(p,"spmix",168,38,54,"SPRING");
  makeKnob(p,"dlmix",16,122,54,"DELAY"); makeKnob(p,"dltime",92,122,54,"TIME"); makeKnob(p,"dlfb",168,122,54,"FEEDBACK");
  p=plate(688,408,132,206,"OUTPUT");
  makeKnob(p,"volume",23,36,86,"VOLUME");
  const pb=el("div","btn",p); pb.textContent="PANIC"; pb.style.cssText="left:16px;top:146px;width:100px"; pb.title="All notes off. Never locked.";
  pb.addEventListener("click",()=>{ NB.send({k:"panic"}); say("ALL NOTES OFF"); });
  const cl=el("div","lamp",p); cl.id="pclamp"; cl.style.cssText="left:22px;top:180px"; label(p,40,181,"CEILING").style.textAlign="left";

  p=plate(826,126,380,488,"PAD");
  const pad=el("div","",p); pad.id="pad"; tag(pad,"@pad"); const cv=el("canvas","",pad); cv.width=PAD_W*2; cv.height=PAD_H*2;
  const st=el("div","",p); st.id="padset"; tag(st,"@padset"); st.style.height="136px";
  AXES.forEach((ax,i)=>{ const r=el("div","slot",st); r.style.top=(i*27)+"px"; el("div","ax",r).textContent=ax;
    const tg=el("div","tg",r); tg.title="What this axis moves"; tg.addEventListener("click",e=>{ e.stopPropagation(); openTargets(i,tg); });
    const rg=el("div","rg",r); rg.title="How far it moves: grey is one edge of the pad, amber the other. Cross them to turn it round. Double-click for the full range.";
    el("u","",rg); el("i","lo",rg); el("i","hi",rg); bindRange(rg,i); });
  const hw=el("div","sw",st); hw.style.cssText="left:28px;top:112px";
  [["STAYS",true,"Lift the finger and the sound stays there"],["SPRINGS BACK",false,"Lift the finger and the sound returns to where it was"]].forEach(a=>{
    const o=el("div","opt",hw); o.textContent=a[0]; o.title=a[2]; o.dataset.h=a[1]?1:0; o.addEventListener("click",()=>{ L.pad.hold=a[1]; paintSlots(); commit(); say("PAD   "+a[0]); }); });
  bindPad(pad);
}

/* ── the pad ──────────────────────────────────────────────────────────── */
/*  The wheels are not parameters, so they get the two words every target
    needs: read and write, both 0..1. */
function tGet(id){ return id==="@wheel"?clamp(M.wheel||0,0,1):id==="@bend"?clamp(((M.bend||0)+1)/2,0,1):V[id]; }
function tSet(id,v){ if(id==="@wheel"){ M.wheel=v; NB.send({k:"wheel",v}); } else if(id==="@bend"){ M.bend=v*2-1; NB.send({k:"bend",v:v*2-1}); } else setParam(id,v); }
function tFmt(id){ return id==="@wheel"?Math.round(tGet(id)*100)+" %":id==="@bend"?Math.round((tGet(id)*2-1)*100)+" %":fmtVal(id,V[id]); }
function tTouch(id,on){ if(id&&id[0]!=="@") NB.send({k:"g",id,on}); }
const active=()=>L.pad.s.filter(s=>s.t);
let padDown=false, glide=null; const trail=[]; let padPos={x:.5,y:.5};
function endGlide(jump){ if(!glide) return; glide.forEach(g=>{ if(jump) tSet(g.t,g.to); tTouch(g.t,false); }); glide=null; }
function bindPad(pad){
  let base=[];
  const move=e=>{ const r=pad.getBoundingClientRect(); const x=clamp((e.clientX-r.left)/r.width,0,1), y=clamp(1-(e.clientY-r.top)/r.height,0,1);
    padPos={x,y}; trail.push({x,y,t:performance.now()}); if(trail.length>90) trail.shift();
    L.pad.s.forEach((s,i)=>{ if(s.t) tSet(s.t, s.lo+(s.hi-s.lo)*(i<2?x:y)); }); };
  pad.addEventListener("pointerdown",e=>{ if(e.button!==0||padDown) return; e.preventDefault();
    if(!active().length){ say("PICK WHAT THE PAD MOVES"); return; }
    //  caught while still springing back: home is where it was going, not where it is
    const home={}; if(glide) glide.forEach(g=>home[g.t]=g.to);
    base=active().map(s=>({t:s.t, to:home[s.t]!==undefined?home[s.t]:tGet(s.t)})); 
    if(glide){ glide.forEach(g=>tTouch(g.t,false)); glide=null; }
    padDown=true; base.forEach(b=>tTouch(b.t,true)); try{ pad.setPointerCapture(e.pointerId); }catch(x){} move(e); });
  pad.addEventListener("pointermove",e=>{ if(padDown) move(e); });
  const up=e=>{ if(!padDown) return; padDown=false; try{ pad.releasePointerCapture(e.pointerId); }catch(x){}
    const now=performance.now(), back=base.filter(b=>!L.pad.hold||b.t==="@bend");   // a bend always comes home
    base.filter(b=>back.indexOf(b)<0).forEach(b=>tTouch(b.t,false));
    glide=back.length?back.map(b=>({t:b.t,from:tGet(b.t),to:b.t==="@bend"?.5:b.to,t0:now})):null; };
  pad.addEventListener("pointerup",up); pad.addEventListener("pointercancel",up); pad.addEventListener("lostpointercapture",up);
}
function stepGlide(now){ if(!glide) return; const k=Math.min(1,(now-glide[0].t0)/160), e=1-Math.pow(1-k,3);
  glide.forEach(g=>tSet(g.t,g.from+(g.to-g.from)*e)); if(k>=1) endGlide(true); }
/*  At rest the marker shows where the first parameter of each axis IS, so it
    follows the knobs, a new patch and the host. */
function restPos(){ const f=(s,s2)=>{ const q=s.t?s:s2; if(!q.t) return .5; const d=q.hi-q.lo; return Math.abs(d)<1e-4?.5:clamp((tGet(q.t)-q.lo)/d,0,1); };
  const s=L.pad.s; return { x:f(s[0],s[1]), y:f(s[2],s[3]) }; }
function drawPad(now){
  const g=$("#pad canvas").getContext("2d"), W=PAD_W, H=PAD_H; g.setTransform(2,0,0,2,0,0);
  g.fillStyle="#070604"; g.fillRect(0,0,W,H);
  const p=padDown?padPos:restPos(), px=8+p.x*(W-16), py=H-8-p.y*(H-16);
  const gl=g.createRadialGradient(px,py,4,px,py,padDown?210:130); gl.addColorStop(0,padDown?"rgba(255,110,40,.42)":"rgba(255,179,71,.16)"); gl.addColorStop(1,"rgba(255,90,30,0)");
  g.fillStyle=gl; g.fillRect(0,0,W,H);
  g.strokeStyle="rgba(255,210,160,.08)"; g.lineWidth=1;
  for(let i=1;i<8;i++){ g.beginPath(); g.moveTo(i*W/8,0); g.lineTo(i*W/8,H); g.moveTo(0,i*H/8); g.lineTo(W,i*H/8); g.stroke(); }
  const s=M.scope;                                            // the sound itself, behind the finger
  if(s&&s.length>=600){ let t0=0; for(let i=1;i<s.length/2;i++) if(s[i-1]<=0&&s[i]>0){ t0=i; break; }
    g.strokeStyle="rgba(255,217,160,.34)"; g.lineWidth=1.4; g.beginPath(); const N=Math.min(512,s.length-t0);
    for(let i=0;i<N;i++){ const x=i/N*W, y=H/2-clamp(s[t0+i],-1,1)*H*.4; if(i) g.lineTo(x,y); else g.moveTo(x,y); } g.stroke(); }
  while(trail.length&&now-trail[0].t>450) trail.shift();
  g.lineCap="round"; for(let i=1;i<trail.length;i++){ const a=trail[i-1], b=trail[i], f=1-(now-b.t)/450;
    g.strokeStyle="rgba(255,120,50,"+(f*.8).toFixed(3)+")"; g.lineWidth=1+f*7; g.beginPath(); g.moveTo(8+a.x*(W-16),H-8-a.y*(H-16)); g.lineTo(8+b.x*(W-16),H-8-b.y*(H-16)); g.stroke(); }
  g.strokeStyle=padDown?"rgba(255,150,80,.75)":"rgba(255,217,160,.3)"; g.lineWidth=1; g.beginPath(); g.moveTo(px,0); g.lineTo(px,H); g.moveTo(0,py); g.lineTo(W,py); g.stroke();
  g.beginPath(); g.arc(px,py,padDown?13:9,0,7); g.fillStyle=padDown?"#ff7a3a":"#ffb347"; g.shadowColor="#ff7a3a"; g.shadowBlur=padDown?26:10; g.fill(); g.shadowBlur=0;
  g.font="700 10px Consolas,monospace"; g.fillStyle="#d8c4a0";
  const txt=(i)=>L.pad.s.slice(i,i+2).filter(q=>q.t).map(q=>nameOf(q.t)+" "+tFmt(q.t)).join("   ");
  g.textAlign="right"; g.fillText(txt(0),W-9,H-9); g.save(); g.translate(15,9); g.rotate(-Math.PI/2); g.fillText(txt(2),0,0); g.restore();
}
function paintSlots(){
  document.querySelectorAll("#padset .slot").forEach((r,i)=>{ const s=L.pad.s[i]; const tg=r.querySelector(".tg");
    tg.textContent=s.t?nameOf(s.t):"NOTHING"; tg.classList.toggle("none",!s.t); r.classList.toggle("off",!s.t);
    const a=Math.min(s.lo,s.hi), b=Math.max(s.lo,s.hi), W=143, u=r.querySelector("u"); u.style.left=(4.5+a*W)+"px"; u.style.width=((b-a)*W)+"px"; u.classList.toggle("inv",s.lo>s.hi);
    r.querySelector(".lo").style.left=(4.5+s.lo*W)+"px"; r.querySelector(".hi").style.left=(4.5+s.hi*W)+"px"; });
  document.querySelectorAll("#padset .opt").forEach(o=>o.classList.toggle("on",(o.dataset.h==="1")===L.pad.hold));
}
function bindRange(rg,i){ let which=null;
  const at=e=>{ const r=rg.getBoundingClientRect(); return clamp(((e.clientX-r.left)/r.width*152-4.5)/143,0,1); };
  const tell=()=>{ const s=L.pad.s[i], v=s[which]; say((which==="lo"?"FROM   ":"TO   ")+(s.t[0]==="@"?Math.round(v*100)+" %":fmtVal(s.t,v))); };
  const move=e=>{ L.pad.s[i][which]=Math.round(at(e)*200)/200; paintSlots(); tell(); };
  rg.addEventListener("pointerdown",e=>{ if(e.button!==0) return; const s=L.pad.s[i], v=at(e), a=Math.abs(v-s.lo), b=Math.abs(v-s.hi); which=a<b?"lo":a>b?"hi":(v<s.lo?"lo":"hi");
    try{ rg.setPointerCapture(e.pointerId); }catch(x){} e.preventDefault(); move(e); });
  rg.addEventListener("pointermove",e=>{ if(which) move(e); });
  const up=()=>{ if(which){ which=null; commit(); } }; rg.addEventListener("pointerup",up); rg.addEventListener("pointercancel",up);
  rg.addEventListener("dblclick",()=>{ L.pad.s[i].lo=0; L.pad.s[i].hi=1; paintSlots(); commit(); });
}
function assign(i,id){ endGlide(true);
  L.pad.s.forEach((s,j)=>{ if(id&&j!==i&&s.t===id) s.t=""; });   // one owner per parameter
  L.pad.s[i].t=id; paintSlots(); commit(); say("PAD "+AXES[i]+"   "+(id?nameOf(id):"NOTHING")); }
function openTargets(i,anchor){ pmClose(0);
  const m=el("div","pmenu",document.body); pmStack[0]=m; pmStack.length=1;
  pmRow(m,"NOTHING",L.pad.s[i].t?"":"sel").addEventListener("click",e=>{ e.stopPropagation(); pmClose(0); assign(i,""); });
  TARGETS.forEach(gr=>{ const r=pmRow(m,gr[0],"pmfolder"); const open=()=>{ pmClose(1); const q=el("div","pmenu",document.body); pmStack[1]=q; pmStack.length=2;
      gr[1].forEach(id=>pmRow(q,nameOf(id),L.pad.s[i].t===id?"sel":"").addEventListener("click",e=>{ e.stopPropagation(); pmClose(0); assign(i,id); }));
      pmPlace(q,r.getBoundingClientRect(),"right"); };
    r.addEventListener("pointerenter",open); r.addEventListener("click",e=>{ e.stopPropagation(); open(); }); });
  pmPlace(m,anchor.getBoundingClientRect(),"below"); }

/* ── boot ─────────────────────────────────────────────────────────────── */
function applyState(){ setMode(L.mode); paintSlots(); paintLocks(); paintMidi(); }
buildLiveHeader(); buildMidiBar(); buildPerf(); paintSet(); setMidi(false); tagAll(); applyState();
NB.on("live",d=>{ let o={}; try{ o=JSON.parse(d.s||"{}"); }catch(e){} endGlide(false); normalise(o); applyState(); lastSentState=""; commit(); });
NB.on("set",d=>{ SET={names:d.names||[],now:d.now,name:d.name||""}; paintSet(); });
NB.on("ccmap",()=>paintMidi());
let ccSeen=0, waitSeen=0, heardAt=0;
NB.on("meter",d=>{
  if(d.ccn!==undefined&&d.ccn!==ccSeen){ ccSeen=d.ccn; heardAt=performance.now(); $("#mb-heard span").textContent="CC "+d.cc+"   "+d.ccv; }
  if(d.wn!==undefined&&d.wn!==waitSeen){ waitSeen=d.wn; if(d.wait) say(nameOf(d.wait)+" WAITS AT "+Math.round(V[d.wait]*100)+" %"); }
  $("#mb-heard i").classList.toggle("on",performance.now()-heardAt<250);
  const w=Math.round((d.wheel||0)*100), r=$("#wheelread"); r.textContent=w>0?"WHEEL UP "+w+" %":""; });
/*  Alive. The native side opens the page again when this stops (PluginEditor). */
const beat=()=>NB.send({k:"beat",hidden:document.hidden}); setInterval(beat,1000); document.addEventListener("visibilitychange",beat); beat();
(function tick(){ const now=performance.now(); stepGlide(now);
  if(L.mode==="perf"){ drawPad(now); $("#pclamp").classList.toggle("on",M.peak>.95); } requestAnimationFrame(tick); })();
NB.send({k:"hello"});          // the first hello went out before this file was here
window.__LIVE={ L, V, setMode, setLock, toggleOpen, assign, isLocked, M:()=>M };
