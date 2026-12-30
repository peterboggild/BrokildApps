/* The judge of nods and head shakes (zig in src/talk.js) on made-up head movements at 72 frames a second.
 *   node vr-apps/guldplaneten/test/nod.test.cjs */
let fails=0;
const s=require('fs').readFileSync(__dirname+'/../src/talk.js','utf8');const i=s.indexOf('function zig'),j=s.indexOf('function updateAnswer');eval(s.slice(i,j)+';globalThis.zig=zig');
const D=Math.PI/180;
const run=(name,fn,secs,want='-')=>{const res={};for(let k=0;k<200;k++){let N=null,now=0,r='-';for(let t=0;t<secs;t+=1/72){now+=1000/72;const a=fn(t),P=a[0]+(Math.random()-.5)*.01,Y=a[1]+(Math.random()-.5)*.01;
 if(!N)N={p:{dir:0,ext:P,at:[]},y:{dir:0,ext:Y,at:[]}};zig(N.p,P,.085,now);zig(N.y,Y,.11,now);
 if(N.p.at.length>=2&&N.y.at.length<=1){r='JA';break;}if(N.y.at.length>=3&&N.p.at.length<=1){r='NEJ';break;}}res[r]=(res[r]||0)+1;}const ok=res[want]===200;if(!ok)fails++;console.log((ok?'ok   ':'FAIL ')+name+'  '+JSON.stringify(res));};
const s_=Math.sin,m=Math.max;
run('nod',t=>[-14*D*m(0,s_(t*7)),2*D*s_(t*3)],3,'JA');run('small nod',t=>[-9*D*m(0,s_(t*8)),0],3,'JA');run('slow nod',t=>[-20*D*m(0,s_(t*4.5)),0],4,'JA');
run('one nod',t=>[t<.6?-15*D*s_(t*5.2):0,0],4);
run('shake',t=>[2*D*s_(t*4),16*D*s_(t*8)],3,'NEJ');run('small shake',t=>[0,9*D*s_(t*9)],3,'NEJ');run('still',t=>[0,0],9);run('read',t=>[3*D*s_(t*2),6*D*s_(t*1.5)],8);
run('down+up once',t=>[t<2?-30*D*s_(t*1.57):0,0],5);run('to button',t=>[-Math.min(12,t*20)*D,Math.min(8,t*12)*D],5);run('aside+back',t=>[0,t<1.6?40*D*s_(t*1.96):0],5);
run('left, right, back',t=>[0,t<3.2?35*D*s_(t*1.96):0],5);run('turn',t=>[0,t*1.5],5);
run('glance at button and back',t=>[t<1?-12*D*t:-12*D+Math.min(1,t-1)*12*D,0],4);
process.exit(fails?1:0);
