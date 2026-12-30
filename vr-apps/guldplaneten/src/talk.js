/* ===================================================================
 * talk.js — things that make the town work for a child who cannot
 * read yet.
 *
 *   answering   a JA/NEJ card is answered by nodding or shaking your
 *               head in the headset, by J and N on a keyboard, and by
 *               saying "ja" or "nej" where the browser can listen
 *               (off until it is switched on at the start page)
 *   tales       four short stories told by the townsfolk, who remember
 *               what you answered and send you on to one another
 *   recording   a red button beside every spoken line opens a card
 *               where you record that line in your own voice; it is
 *               kept in the same store as indtal.html uses
 *
 * Inlined into index.html by inline.js, after rides.js.
 * =================================================================== */
const TALK={rest:{},pend:null,marks:null,root:null,line:null,btn:null,panel:null,
  nod:null,up:0,hinted:false,sr:null,srOn:false,listen:false,heard:"",
  speech:(function(){try{return localStorage.getItem("guldplaneten.tale")==="1";}catch(e){return false;}})()};
const TL=CITY_LINES.tale;
const TALES=[
  {id:"bolle",icon:"bun",goal:[null,"GIV BLOMSTERHANDLEREN STJERNEBOLLEN","GIV BAGEREN BLOMSTEN"],steps:[
    {role:"baker",ask:0,again:3,yes:1,no:2},
    {role:"flower",say:4},
    {role:"baker",say:5}]},
  {id:"sang",icon:"note",goal:[null,"LÆR BØRNENE I SKOLEN SANGEN","FORTÆL MUSIKEREN, AT DE KAN DEN"],steps:[
    {role:"music",ask:6,again:9,yes:7,no:8,fx:"tune"},
    {role:"school",say:10,fx:"tune"},
    {role:"music",say:11}]},
  {id:"bog",icon:"book",goal:[null,"HENT BOGEN PÅ CAFÉEN","GIV BIBLIOTEKAREN BOGEN"],steps:[
    {role:"library",ask:12,again:15,yes:13,no:14},
    {role:"cafe",say:16},
    {role:"library",ask:17,yes:18,no:19,end:true}]},
  {id:"hjul",icon:"gear",goal:[null,"HENT ET TANDHJUL I RÅDHUSET","GIV VÆRKSTEDET TANDHJULET"],steps:[
    {role:"workshop",ask:20,again:23,yes:21,no:22},
    {role:"mayor",say:24},
    {role:"workshop",ask:25,yes:26,no:27,end:true,fx:"spin"}]}];
const TALK_ROLE={hello:"PORTVAGTEN",walker:"EN BEBOER",baker:"BAGEREN",cafe:"CAFÉVÆRTEN",school:"LÆREREN",
  library:"BIBLIOTEKAREN",music:"MUSIKEREN",workshop:"VÆRKSTEDSMESTEREN",flower:"BLOMSTERHANDLEREN",
  home:"EN BEBOER",mayor:"BORGMESTEREN",child:"ET BARN",prik:"PRIK"};

/* ---------- the tales ---------- */
function taleData(){
  if(!PRIK.data.tales)PRIK.data.tales={};
  if(!PRIK.data.asked)PRIK.data.asked={};
  return PRIK.data.tales;
}
function taleFolk(role){return CITY.folk.findIndex(f=>f.role===role&&f.mode==="home");}
function talesDone(){const D=taleData();return TALES.filter(T=>(D[T.id]|0)>=T.steps.length).length;}
/* What this resident has to say in a tale, if it is his turn. */
function taleLine(a,i){
  if(!CITY.translator||TALK.pend||overlayUp()||recUp())return null;
  if(taleFolk(a.role)!==i)return null;
  const D=taleData(), now=performance.now();
  for(const T of TALES){
    const n=D[T.id]|0, s=T.steps[n];
    if(!s||s.role!==a.role||(TALK.rest[T.id]||0)>now)continue;
    if(s.say!==undefined)return {text:TL[s.say],after:()=>{taleFx(s.fx);taleAdvance(T);}};
    const text=TL[(s.again!==undefined&&PRIK.data.asked[T.id])?s.again:s.ask];
    return {text:text,after:()=>{TALK.pend={T:T,s:s,i:i,q:text,t:1.5+text.length*.065};}};
  }
  return null;
}
function taleAdvance(T){
  const D=taleData(), n=(D[T.id]|0)+1;
  D[T.id]=n;prikSave();
  if(n===1&&!PRIK.data.markHint){             /* the first errand: say what the mark means */
    PRIK.data.markHint=1;prikSave();
    PRIK.queue.length=0;PRIK.hold=6;prikSay(26);
  }
  if(n<T.steps.length){Audio_.ok();return;}
  Audio_.fanfare();log("FORTÆLLING FÆRDIG  "+talesDone()+"/"+TALES.length);
  PRIK.queue.length=0;PRIK.hold=6;
  if(talesDone()>=TALES.length){prikSay(29);setTimeout(()=>{try{prikFireworks();}catch(e){}},9000);}
  else prikSay(talesDone()%2?27:28);
}
function taleAnswer(yes){
  const P=TALK.pend;TALK.pend=null;
  if(!P)return;
  if(yes||P.s.end)taleAdvance(P.T);
  else{TALK.rest[P.T.id]=performance.now()+45000;PRIK.data.asked[P.T.id]=1;prikSave();}
  citySpeak(P.i,TL[yes?P.s.yes:P.s.no]);
  if(yes)taleFx(P.s.fx);
}
function taleObjective(){
  if(terrainKey!=="city"||!CITY.translator)return null;
  const D=taleData();
  for(const T of TALES){const n=D[T.id]|0;if(n>0&&n<T.steps.length&&T.goal[n])return T.goal[n];}
  return null;
}
function taleGoalLine(){
  if(terrainKey!=="city"||!CITY.translator)return null;
  const D=taleData();
  for(let k=0;k<TALES.length;k++){const n=D[TALES[k].id]|0;if(n>0&&n<3)return CITY_LINES.goal[k*2+n-1];}
  return null;
}
/* Prik reads the shop signs aloud, once a visit each, as you come near. */
const SIGNS=["baker","cafe","school","library","music","workshop","flower","mayor"];
function signTalk(dt){
  if(TALK.signRoot!==CITY.root){TALK.signRoot=CITY.root;TALK.signs={};}
  TALK.signT=(TALK.signT||0)-dt;
  if(TALK.signT>0)return;
  TALK.signT=.4;
  if(!CITY.translator||PRIK.t>0||PRIK.hold>0||PRIK.queue.length||CITY.bubble.t>0||TALK.pend||
    overlayUp()||recUp()||(typeof aboard==="function"&&aboard()))return;
  for(const h of CITY.houses){
    const k=SIGNS.indexOf(h.type);
    if(k<0||TALK.signs[h.type]||Math.hypot(h.x-WALK.pos.x,h.z-WALK.pos.z)>h.reach+3)continue;
    TALK.signs[h.type]=1;prikSayText(CITY_LINES.sign[k]);return;
  }
}
/* A little tune for the song, and the saucer's motor coming to life. */
function taleFx(kind){
  const ctx=Audio_.ctx;if(!kind||!ctx)return;
  const t0=ctx.currentTime+2.6;
  const tone=(f,at,len,type,vol)=>{
    const o=ctx.createOscillator(),g=ctx.createGain();o.type=type||"triangle";o.frequency.value=f;
    g.gain.setValueAtTime(0,t0+at);g.gain.linearRampToValueAtTime(vol||.16,t0+at+.03);
    g.gain.exponentialRampToValueAtTime(.001,t0+at+len);
    o.connect(g);g.connect(Audio_.master);o.start(t0+at);o.stop(t0+at+len+.05);return o;
  };
  if(kind==="tune")[523,587,659,523,659,784,784].forEach((f,i)=>tone(f,i*.3,.34));
  else{const o=tone(70,0,2.6,"sawtooth",.1);o.frequency.exponentialRampToValueAtTime(420,t0+2.4);}
}
function taleIcon(g,kind,x,y){
  g.save();g.translate(x,y);g.lineJoin="round";g.lineCap="round";
  if(kind==="bun"){
    g.fillStyle="#e0a05a";g.beginPath();g.arc(0,0,92,0,7);g.fill();
    g.fillStyle="#fff2b0";g.beginPath();
    for(let i=0;i<10;i++){const r=i%2?26:62,a=i/10*Math.PI*2-Math.PI/2;g.lineTo(Math.cos(a)*r,Math.sin(a)*r);}
    g.closePath();g.fill();
  }else if(kind==="note"){
    g.fillStyle=g.strokeStyle="#ffd978";g.lineWidth=16;
    g.beginPath();g.ellipse(-52,62,34,26,-.3,0,7);g.fill();g.beginPath();g.ellipse(48,42,34,26,-.3,0,7);g.fill();
    g.beginPath();g.moveTo(-22,58);g.lineTo(-22,-72);g.lineTo(78,-92);g.lineTo(78,38);g.stroke();
  }else if(kind==="book"){
    g.fillStyle="#4a8ad8";g.fillRect(-96,-70,192,140);
    g.fillStyle="#fffaf0";g.fillRect(-84,-58,80,116);g.fillRect(4,-58,80,116);
    g.fillStyle="#3fd8a0";g.beginPath();g.arc(44,-6,26,0,7);g.fill();
    g.strokeStyle="#9aa8c0";g.lineWidth=6;
    for(let i=0;i<4;i++){g.beginPath();g.moveTo(-72,-36+i*24);g.lineTo(-16,-36+i*24);g.stroke();}
  }else{
    g.fillStyle="#c8d0dc";
    for(let i=0;i<8;i++){g.save();g.rotate(i/8*Math.PI*2);g.fillRect(-18,-100,36,44);g.restore();}
    g.beginPath();g.arc(0,0,74,0,7);g.fill();
    g.fillStyle="#08262c";g.beginPath();g.arc(0,0,28,0,7);g.fill();
  }
  g.restore();
}
function taleCard(P){
  return (g,W,H)=>{
    g.clearRect(0,0,W,H);
    g.fillStyle="#08262c";g.fillRect(0,0,W,H);
    g.strokeStyle="#ffd978";g.lineWidth=8;g.strokeRect(10,10,W-20,H-20);
    taleIcon(g,P.T.icon,W/2,170);
    g.textAlign="center";g.textBaseline="middle";
    g.fillStyle="#ffd978";g.font='600 26px "Chivo Mono", monospace';
    g.fillText(TALK_ROLE[P.s.role]+" SPØRGER",W/2,306);
    g.fillStyle="#fffaf0";g.font="800 46px 'Bricolage Grotesque', sans-serif";
    const lines=[];let line="";
    for(const w of P.q.split(" ")){
      const t=line?line+" "+w:w;
      if(g.measureText(t).width>W-110&&line){lines.push(line);line=w;}else line=t;
    }
    lines.push(line);
    lines.slice(0,2).forEach((l,i)=>g.fillText(l,W/2,(lines.length>1?364:392)+i*56));
    drawCardButton(g,352,522,"JA","#14603f","#3fe08a","#d9ffe9");
    drawCardButton(g,672,522,"NEJ","#3a1a1a","#c06a6a","#ffd9d9");
  };
}
/* A gold mark over whoever has the next word in a tale: through walls,
 * so it can be followed from the street. */
function taleMarks(){
  if(TALK.root!==CITY.root){
    TALK.root=CITY.root;TALK.marks=[];
    const c=cvs(128,128),g=c.getContext("2d");
    g.fillStyle="rgba(8,10,14,.9)";g.beginPath();g.arc(64,64,58,0,7);g.fill();
    g.strokeStyle="#ffd34d";g.lineWidth=8;g.stroke();
    g.font="800 92px 'Chivo Mono', monospace";g.textAlign="center";g.textBaseline="middle";
    g.fillStyle="#ffd34d";g.fillText("!",64,70);
    const map=tex(c);
    for(let i=0;i<TALES.length;i++){
      const s=new THREE.Sprite(new THREE.SpriteMaterial({map:map,depthTest:false,depthWrite:false,
        transparent:true,toneMapped:false,fog:false}));
      s.renderOrder=58;s.visible=false;CITY.root.add(s);TALK.marks.push(s);
    }
  }
  const D=taleData(), now=performance.now(), on=CITY.translator&&!CITY.lite;
  TALES.forEach((T,k)=>{
    const m=TALK.marks[k], s=T.steps[D[T.id]|0];
    const i=on&&s&&!(TALK.rest[T.id]>now)?taleFolk(s.role):-1;
    m.visible=i>=0;
    if(i<0)return;
    const a=CITY.folk[i], d=Math.hypot(a.x-WALK.pos.x,a.z-WALK.pos.z);
    const sc=THREE.MathUtils.clamp(d*.07,.45,4.5);
    m.scale.set(sc,sc,1);
    m.position.set(a.x,2.0*a.sc+.35+sc*.5+Math.sin(now*.004+k)*.08,a.z);
  });
}

/* ---------- answering with your head or your voice ---------- */
function choiceUp(){
  const o=overlay;
  return !recUp()&&o.wantYes&&(o.state==="in"||o.state==="up")&&o.yes.visible;
}
function answer(yes){
  if(!choiceUp())return;
  Audio_.click();
  (yes?overlay.yes:overlay.no).userData.onPress();
}
const _tkP=new THREE.Vector3(),_tkQ=new THREE.Quaternion(),_tkF=new THREE.Vector3();
/* A turn counts when the head has come back the other way by more than
 * a few degrees. Two turns up and down within a second or so is a nod;
 * three from side to side is a shake, because one look to the side and
 * back is only looking. */
function zig(z,v,thr,now){
  if(z.dir>0&&v>z.ext)z.ext=v;
  if(z.dir<0&&v<z.ext)z.ext=v;
  if(z.dir>=0&&v<z.ext-thr){if(z.dir>0)z.at.push(now);z.dir=-1;z.ext=v;}
  else if(z.dir<=0&&v>z.ext+thr){if(z.dir<0)z.at.push(now);z.dir=1;z.ext=v;}
  while(z.at.length&&now-z.at[0]>1300)z.at.shift();
}
function updateAnswer(dt){
  if(!choiceUp()){TALK.up=0;TALK.nod=null;talkListen(false);return;}
  TALK.up+=dt;
  if(TALK.up<.5)return;
  talkListen(true);
  if(!renderer.xr.isPresenting)return;
  if(!TALK.hinted&&PRIK.data.tr&&PRIK.body&&PRIK.body.visible){   /* once a visit Prik says how */
    TALK.hinted=true;prikSay(25);
  }
  headPose(_tkP,_tkQ);_tkF.set(0,0,-1).applyQuaternion(_tkQ);
  const pitch=Math.asin(THREE.MathUtils.clamp(_tkF.y,-1,1)), now=performance.now();
  let yaw=Math.atan2(_tkF.x,-_tkF.z);
  if(!TALK.nod)TALK.nod={p:{dir:0,ext:pitch,at:[]},y:{dir:0,ext:yaw,at:[]},last:yaw,turn:0};
  const N=TALK.nod;
  let d=yaw-N.last;N.last=yaw;
  if(d>Math.PI)d-=Math.PI*2;if(d<-Math.PI)d+=Math.PI*2;
  N.turn+=d;
  zig(N.p,pitch,.085,now);zig(N.y,N.turn,.11,now);
  if(N.p.at.length>=2&&N.y.at.length<=1)answer(true);
  else if(N.y.at.length>=3&&N.p.at.length<=1)answer(false);
}
function talkSpeechOK(){return !!(window.SpeechRecognition||window.webkitSpeechRecognition);}
function talkListen(on){
  if(on===TALK.listen)return;
  TALK.listen=on;
  if(!on){if(TALK.sr){try{TALK.sr.abort();}catch(e){}}return;}
  if(!TALK.speech||!talkSpeechOK())return;
  try{
    if(!TALK.sr){
      const R=new (window.SpeechRecognition||window.webkitSpeechRecognition)();
      R.lang="da-DK";R.interimResults=true;R.maxAlternatives=3;R.continuous=false;
      R.onresult=e=>{
        let said="";
        for(const r of e.results)for(let k=0;k<r.length;k++)said+=" "+r[k].transcript.toLowerCase();
        TALK.heard=said;
        if(/(^|[^a-zæøå])(ja|jo|jep|jaja|yes)([^a-zæøå]|$)/.test(said))answer(true);
        else if(/(^|[^a-zæøå])(nej|næ|niks|no)([^a-zæøå]|$)/.test(said))answer(false);
      };
      R.onerror=e=>{if(e.error==="not-allowed"||e.error==="service-not-allowed"||e.error==="language-not-supported")TALK.srDead=true;};
      R.onend=()=>{TALK.srOn=false;if(TALK.listen&&!TALK.srDead)setTimeout(()=>{if(TALK.listen)talkStart();},250);};
      TALK.sr=R;
    }
    talkStart();
  }catch(e){TALK.srDead=true;}
}
function talkStart(){
  if(TALK.srOn||TALK.srDead)return;
  try{TALK.sr.start();TALK.srOn=true;}catch(e){}
}
window.addEventListener("keydown",e=>{
  if(e.repeat||!choiceUp())return;
  if(e.code==="KeyJ")answer(true);else if(e.code==="KeyN")answer(false);
});

/* ---------- recording a line in your own voice ---------- */
function recUp(){return !!(TALK.panel&&TALK.panel.up);}
/* Called whenever somebody says something: the red button belongs to
 * that line until a little after it has been said. */
function talkHeard(text,role){
  if(!text||recUp())return;
  TALK.line={text:text,role:role,until:performance.now()+Math.max(5,1.6+text.length*.07)*1000+5000};
}
function recBuild(){
  const spot=(cx,cy)=>[(cx/1024-.5)*.86,(.5-cy/640)*.5375];
  /* the little button that rides in the corner of the view */
  const c=cvs(128,128),g=c.getContext("2d");
  g.fillStyle="rgba(8,10,14,.85)";g.beginPath();g.arc(64,64,62,0,7);g.fill();
  g.fillStyle="#e23a3a";g.beginPath();g.arc(64,64,50,0,7);g.fill();
  recMic(g,64,60,1);
  const b=new THREE.Mesh(new THREE.PlaneGeometry(.062,.062),
    new THREE.MeshBasicMaterial({map:tex(c),transparent:true,depthTest:false,depthWrite:false,toneMapped:false}));
  b.position.set(.2,-.165,-.7);b.renderOrder=904;b.frustumCulled=false;b.visible=false;camera.add(b);
  makeInteractive(b,{glow:[.08,.08],onPress:()=>recOpen()});
  TALK.btn=b;
  /* the card */
  const pc=cvs(1024,640);
  const m=new THREE.Mesh(new THREE.PlaneGeometry(.86,.5375),
    new THREE.MeshBasicMaterial({map:tex(pc),transparent:true,depthTest:false,depthWrite:false,toneMapped:false}));
  m.position.z=-.70;m.renderOrder=905;m.frustumCulled=false;m.visible=false;camera.add(m);
  const P={mesh:m,g:pc.getContext("2d"),up:false,hits:[],text:"",role:"",state:"",msg:"",
    stream:null,rec:null,chunks:[],t0:0,held:0,gain:null};
  const pick=(cx,cy,fn)=>{
    const h=new THREE.Mesh(new THREE.PlaneGeometry(.2,.2),new THREE.MeshBasicMaterial({visible:false,depthTest:false}));
    const p=spot(cx,cy);h.position.set(p[0],p[1],-.685);h.frustumCulled=false;h.visible=false;camera.add(h);
    makeInteractive(h,{poke:.09,glow:[.16,.16],onPress:fn});P.hits.push(h);return h;
  };
  pick(202,490,()=>recPress());
  pick(422,490,()=>recPlay());
  pick(622,490,()=>recWipe());
  pick(832,490,()=>recClose());
  TALK.panel=P;
}
function recMic(g,x,y,s){
  g.save();g.translate(x,y);g.scale(s,s);
  g.fillStyle="#fff";g.strokeStyle="#fff";g.lineWidth=6;g.lineCap="round";
  g.beginPath();g.moveTo(-12,-28);g.arcTo(-12,-40,0,-40,12);g.arcTo(12,-40,12,-28,12);g.lineTo(12,0);
  g.arcTo(12,12,0,12,12);g.arcTo(-12,12,-12,0,12);g.closePath();g.fill();
  g.beginPath();g.arc(0,0,22,.15,Math.PI-.15);g.stroke();
  g.beginPath();g.moveTo(0,22);g.lineTo(0,36);g.moveTo(-12,36);g.lineTo(12,36);g.stroke();
  g.restore();
}
function recDraw(){
  const P=TALK.panel,g=P.g,W=1024,H=640,own=!!(CITY_AUDIO.own&&CITY_AUDIO.own[P.text]),on=!!P.rec;
  g.clearRect(0,0,W,H);
  g.fillStyle="#1a0f1c";g.fillRect(0,0,W,H);
  g.strokeStyle=on?"#ff5a5a":"#ff9a9a";g.lineWidth=8;g.strokeRect(10,10,W-20,H-20);
  g.textAlign="center";g.textBaseline="middle";
  g.fillStyle="#ff9a9a";g.font='600 26px "Chivo Mono", monospace';
  g.fillText("INDTAL SELV  ·  "+(TALK_ROLE[P.role]||"EN BEBOER")+" SIGER",W/2,58);
  g.fillStyle="#fffaf0";g.font="800 50px 'Bricolage Grotesque', sans-serif";
  const lines=[];let line="";
  for(const w of P.text.split(" ")){
    const t=line?line+" "+w:w;
    if(g.measureText(t).width>W-110&&line){lines.push(line);line=w;}else line=t;
  }
  lines.push(line);
  lines.slice(0,3).forEach((l,i)=>g.fillText(l,W/2,190-(Math.min(3,lines.length)-1)*30+i*60));
  g.fillStyle=on?"#ffd0d0":"#c8b8c8";g.font='600 28px "Chivo Mono", monospace';
  g.fillText(P.msg,W/2,340);
  const lab=(x,t)=>{g.fillStyle="#fffaf0";g.font="800 30px 'Bricolage Grotesque', sans-serif";g.fillText(t,x,590);};
  const disc=(x,col,r)=>{g.fillStyle=col;g.beginPath();g.arc(x,490,r,0,7);g.fill();};
  /* record */
  disc(202,on?"#ffffff":"#5a1414",78);disc(202,"#e23a3a",on?62+6*Math.sin(performance.now()*.01):68);
  if(on){g.fillStyle="#fff";g.fillRect(202-22,490-22,44,44);}else recMic(g,202,486,1.25);
  lab(202,on?"STOP":"OPTAG");
  /* listen */
  disc(422,"#14603f",62);g.fillStyle="#d9ffe9";
  g.beginPath();g.moveTo(404,460);g.lineTo(404,520);g.lineTo(452,490);g.closePath();g.fill();
  lab(422,"HØR");
  /* back to the machine's voice */
  disc(622,own?"#3a2a4a":"#241c2a",62);g.strokeStyle=own?"#e8d8ff":"#5a4a66";g.lineWidth=8;g.lineCap="round";
  g.beginPath();g.moveTo(600,468);g.lineTo(644,512);g.moveTo(644,468);g.lineTo(600,512);g.stroke();
  g.globalAlpha=own?1:.4;lab(622,"SLET");g.globalAlpha=1;
  /* done */
  disc(832,"#0b2434",62);g.strokeStyle="#8ef0ff";g.lineWidth=10;
  g.beginPath();g.moveTo(806,492);g.lineTo(824,512);g.lineTo(860,468);g.stroke();
  lab(832,"FÆRDIG");
  g.fillStyle=own?"#3fe08a":"#8a7a8a";g.font='600 22px "Chivo Mono", monospace';
  g.fillText(own?"DIN STEMME BRUGES TIL DENNE SÆTNING":"MASKINEN SIGER DENNE SÆTNING",W/2,396);
  P.mesh.material.map.needsUpdate=true;
}
function recOpen(text,role){
  const P=TALK.panel, L=(choiceUp()&&overlay.ask)||TALK.line;
  if(!P||P.up||(overlayUp()&&!choiceUp()))return;
  if(!text&&!L)return;
  P.text=text||L.text;P.role=role||L.role;P.up=true;
  P.msg=(navigator.mediaDevices&&window.MediaRecorder)?"Tryk på den røde knap, og sig sætningen."
    :"Denne browser kan ikke optage lyd.";
  P.mesh.visible=true;P.hits.forEach(h=>h.visible=true);
  P.under=overlay.yes.visible;                /* a question card may lie beneath: its buttons must not be poked through this one */
  if(P.under)overlay.yes.visible=overlay.no.visible=false;
  cityLoadOwn();recDraw();
}
function recClose(){
  const P=TALK.panel;if(!P||!P.up)return;
  if(P.rec){P.drop=true;try{P.rec.stop();}catch(e){}}
  if(P.stream){P.stream.getTracks().forEach(t=>t.stop());P.stream=null;}   /* the microphone is only open while the card is */
  P.up=false;P.mesh.visible=false;P.hits.forEach(h=>h.visible=false);
  if(P.under&&overlayUp())overlay.yes.visible=overlay.no.visible=true;
  P.under=false;
  if(TALK.line&&!overlayUp())TALK.line.until=0;
}
function recStore(fn){
  try{
    const r=indexedDB.open("guldplaneten-stemmer",1);
    r.onupgradeneeded=()=>r.result.createObjectStore("clips");
    r.onsuccess=()=>{const t=r.result.transaction("clips","readwrite");fn(t.objectStore("clips"));};
  }catch(e){}
}
function recQuiet(on){                          /* the game is not to be heard on the recording */
  const P=TALK.panel, m=Audio_.master;
  if(!m||!m.gain)return;
  if(on){P.gain=m.gain.value;m.gain.value=0;}
  else if(P.gain!==null){m.gain.value=P.gain;P.gain=null;}
}
function recPress(){
  const P=TALK.panel;
  if(P.rec){if(performance.now()-P.t0>350||P.rec.state==="recording")try{P.rec.stop();}catch(e){}return;}
  if(P.busy||!navigator.mediaDevices||!window.MediaRecorder)return;
  Audio_.init();Audio_.resume();
  const go=()=>{
    if(!P.up||P.rec)return;
    if(CITY_AUDIO.src){try{CITY_AUDIO.src.stop();}catch(e){}}
    P.chunks=[];P.drop=false;
    const R=new MediaRecorder(P.stream), text=P.text;
    R.ondataavailable=e=>{if(e.data.size)P.chunks.push(e.data);};
    R.onstop=()=>{
      const long=performance.now()-P.t0;P.rec=null;recQuiet(false);
      if(P.drop)return;
      if(long<350){P.msg="Det var for kort. Prøv igen.";recDraw();return;}
      const blob=new Blob(P.chunks,{type:R.mimeType||"audio/webm"});
      recStore(s=>s.put(blob,text));
      blob.arrayBuffer().then(b=>{
        if(!CITY_AUDIO.own)CITY_AUDIO.own={};
        CITY_AUDIO.own[text]=b;delete CITY_AUDIO.buf[text];
        P.msg="Gemt! Sådan lyder den.";recDraw();recPlay();
      });
    };
    P.t0=performance.now();P.held=P.t0;recQuiet(true);R.start();P.rec=R;
    P.msg="Optager …  tryk igen, når du er færdig.";recDraw();
  };
  if(P.stream)return go();
  P.busy=true;P.msg="Giv lov til at bruge mikrofonen …";recDraw();
  navigator.mediaDevices.getUserMedia({audio:{echoCancellation:true,noiseSuppression:true,autoGainControl:true}})
    .then(s=>{P.busy=false;if(!P.up){s.getTracks().forEach(t=>t.stop());return;}P.stream=s;go();})
    .catch(()=>{P.busy=false;P.msg="Jeg fik ikke lov til at bruge mikrofonen.";recDraw();});
}
/* Letting go of the trigger after holding it stops the recording, the
 * way the red button on the recording page works; a short press leaves
 * it running until the next press. */
function recRelease(){
  const P=TALK.panel;
  if(P&&P.rec&&performance.now()-P.held>700)try{P.rec.stop();}catch(e){}
}
function recPlay(){
  const P=TALK.panel;if(P.rec)return;
  Audio_.init();Audio_.resume();
  CITY_AUDIO.want=null;
  if(typeof cityLoadVoice==="function")cityLoadVoice();
  cityVoice(P.text,{role:P.role==="prik"?"prik-own":P.role});
}
function recWipe(){
  const P=TALK.panel;if(P.rec||!(CITY_AUDIO.own&&CITY_AUDIO.own[P.text]))return;
  const text=P.text;
  recStore(s=>s.delete(text));
  delete CITY_AUDIO.own[text];delete CITY_AUDIO.buf[text];
  P.msg="Slettet. Nu siger maskinen den igen.";recDraw();
}
/* What a laser can press: the card while it is up, otherwise the little
 * red button while a line is fresh. */
function recTargets(){
  if(recUp())return TALK.panel.hits;
  return TALK.btn&&TALK.btn.visible?[TALK.btn]:null;
}

function updateTalk(dt){
  if(!TALK.panel)recBuild();
  updateAnswer(dt);
  const town=terrainKey==="city"&&CITY.built&&WALK.active&&St.phase==="eva";
  if(town){taleMarks();signTalk(dt);}
  /* a question that is waiting for the resident to finish his sentence */
  const P=TALK.pend;
  if(P){
    const a=CITY.folk[P.i];
    if(!town||!a||Math.hypot(a.x-WALK.pos.x,a.z-WALK.pos.z)>16)TALK.pend=null;
    else if(!P.shown){
      P.t-=dt;
      if(P.t<=0&&!overlayUp()&&!recUp()){P.shown=true;showChoice(taleCard(P),()=>taleAnswer(true),()=>taleAnswer(false));overlay.ask={text:P.q,role:P.s.role};}
    }else if(overlay.state==="off")TALK.pend=null;
  }
  const L=TALK.line, R=TALK.panel;
  const ask=choiceUp()&&!!overlay.ask;        /* the question on the card, whatever has been said since */
  if(ask)TALK.btn.position.set(.345,.185,-.684);else TALK.btn.position.set(.2,-.165,-.7);
  TALK.btn.visible=(ask||(!!L&&performance.now()<L.until&&!overlayUp()))&&WALK.active&&St.phase==="eva"&&PRIK.data.tr&&
    !recUp()&&!BINO.looking&&!(typeof aboard==="function"&&aboard());
  if(R.up){
    if(!WALK.active||St.phase!=="eva")recClose();
    else if(R.rec){
      if(performance.now()-R.t0>12000)try{R.rec.stop();}catch(e){}
      else recDraw();
    }
  }
}
