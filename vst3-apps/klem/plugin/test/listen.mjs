// One HTML page from klrender's files: for each sound a row of buttons (as it was, and each preset), switched while it plays,
// all at the same place.   node listen.mjs <folder of WAVs> <out.html> <title>       (needs ffmpeg)
import { readdirSync, writeFileSync } from 'node:fs';
import { execFileSync } from 'node:child_process';
import path from 'node:path';
const [dir, out, title] = process.argv.slice(2), sounds = new Map();
for (const f of readdirSync(dir).filter(f => f.endsWith('.wav')).sort()) {
  const [name, rest] = f.slice(0, -4).split(' - '); const label = rest.replace(/^\d+ /, '');
  const mp3 = execFileSync('ffmpeg', ['-v', 'error', '-i', path.join(dir, f), '-c:a', 'libmp3lame', '-q:a', '0', '-f', 'mp3', '-'], { maxBuffer: 1e9 });
  if (!sounds.has(name)) sounds.set(name, []); sounds.get(name).push({ label: label === 'as it was' ? 'Before' : label, mp3: mp3.toString('base64') });
}
const data = JSON.stringify([...sounds].map(([name, takes]) => ({ name, takes })));
writeFileSync(out, `<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>${title}</title>
<style>:root{color-scheme:dark}body{margin:0 auto;max-width:720px;padding:20px 16px 60px;background:#121316;color:#ece8df;font:16px/1.5 system-ui,sans-serif}h1{font-size:24px;color:#e8a13a;margin:8px 0}p{color:#a9adb5}
section{background:#1c1f24;border:1px solid #30343b;border-radius:10px;padding:14px;margin:14px 0}h2{font-size:17px;margin:0 0 10px}.row{display:flex;flex-wrap:wrap;gap:8px}button{font:inherit;font-size:15px;color:inherit;background:#2b3037;border:1px solid #454b55;border-radius:8px;padding:10px 14px;min-height:44px;cursor:pointer}
button.on{background:#e8a13a;color:#111;border-color:#e8a13a}.bar{height:8px;background:#0c0d0f;border-radius:4px;margin-top:12px;cursor:pointer}.bar i{display:block;height:100%;width:0;background:#e8a13a;border-radius:4px}#stop{position:sticky;top:8px}</style>
<h1>${title}</h1><p>Press a button to hear it, press another to switch while it plays. All are equally loud, so you judge the sound and not the volume. A press on the bar moves in it.</p><button id="stop">Stop</button><main></main>
<script>
const D=${data};let ctx,now=null;const M=document.querySelector('main'),dec=new Map();
const buf=async s=>{if(!dec.has(s)){const b=Uint8Array.from(atob(s.mp3),c=>c.charCodeAt(0));dec.set(s,ctx.decodeAudioData(b.buffer))}return dec.get(s)};
function stop(){if(now){now.src.stop();now=null}paint()}
const at=()=>now?(now.from+ctx.currentTime-now.t0)%now.len:0;
async function play(d,i,where){ctx??=new AudioContext();ctx.resume();const all=await Promise.all(d.takes.map(buf)),b=all[i];const p=where??(now&&now.d===d?at():0);if(now){const g=now.g,s=now.src;g.gain.setTargetAtTime(0,ctx.currentTime,.006);setTimeout(()=>s.stop(),60)}
 const src=ctx.createBufferSource(),g=ctx.createGain();src.buffer=b;src.loop=true;g.gain.setValueAtTime(0,ctx.currentTime);g.gain.setTargetAtTime(1,ctx.currentTime,.006);src.connect(g).connect(ctx.destination);src.start(0,p%b.duration);now={d,i,src,g,from:p,t0:ctx.currentTime,len:b.duration};paint()}
D.forEach(d=>{const s=document.createElement('section');s.innerHTML='<h2></h2><div class="row"></div><div class="bar"><i></i></div>';s.firstChild.textContent=d.name;d.takes.forEach((t,i)=>{const b=document.createElement('button');b.textContent=t.label;b.onclick=()=>now&&now.d===d&&now.i===i?stop():play(d,i);s.children[1].append(b)});
 s.lastChild.onclick=e=>{const r=s.lastChild.getBoundingClientRect();if(now&&now.d===d)play(d,now.i,(e.clientX-r.left)/r.width*now.len)};d.el=s;M.append(s)});
function paint(){for(const d of D)[...d.el.children[1].children].forEach((b,i)=>b.classList.toggle('on',!!now&&now.d===d&&now.i===i))}
document.getElementById('stop').onclick=stop;(function tick(){for(const d of D)d.el.lastChild.firstChild.style.width=now&&now.d===d?at()/now.len*100+'%':'0';requestAnimationFrame(tick)})();
</script></html>`);
console.log(out);
