//  node show.js <folder>: the sweeps as a table, one line per setting: what moved over each tenth of the travel
const fs=require('fs'),D=process.argv[2];const s=JSON.parse(fs.readFileSync(D+'/sweep.json')),f=(x,n)=>x.toFixed(n);
for(const j of s){const r=j.rows;console.log(`\n== ${j.id} [${j.ctx}] ends ${f(j.ends,1)}  steps ${r.slice(1).map(x=>f(x.d,1)).join(' ')}${j.same&&j.same.length?' SAME '+JSON.stringify(j.same):''}`);
 const c=(k,n,o)=>{const v=r.map(x=>x[k]);if(o||Math.max(...v)-Math.min(...v)>n)console.log('   '+k.padEnd(5)+v.map(x=>String(k==='t'?x:f(x,Math.abs(x)<10?2:0)).padStart(9)).join(''))};
 c('t',0,1);c('loud',.5);c('cen',5);c('sub',1);c('low',1);c('mid',1);c('hi',1);c('air',2);c('side',2);c('t90',.004);c('t20',.004);if(r.some(x=>x.dc>-60))c('dc',0,1);if(r.some(x=>x.peak>.95))c('peak',0,1);}
