// Ring time per third-octave band: time from the band's peak until it has fallen 30 dB (or the window ends),
// recorded vs synth, mean over the loudest hits. ab.wav from a fitter: recorded at 2h, synth at 2h+1.
const fs = require('fs');
const [inp, nArg, fromArg] = process.argv.slice(2); const N = +(nArg || 8), FROM = +(fromArg || 4);
const b = fs.readFileSync(inp); let p = 12, fmt, data;
while (p < b.length - 8) { const id = b.toString('ascii', p, p + 4), sz = b.readUInt32LE(p + 4);
  if (id === 'fmt ') fmt = b.subarray(p + 8, p + 8 + sz); if (id === 'data') { data = b.subarray(p + 8, p + 8 + sz); break; } p += 8 + sz + (sz & 1); }
const ch = fmt.readUInt16LE(2), sr = fmt.readUInt32LE(4), bits = fmt.readUInt16LE(14), fl = fmt.readUInt16LE(0) === 3;
const n = data.length / (bits / 8) / ch, x = new Float64Array(n);
for (let i = 0; i < n; ++i) x[i] = bits === 32 ? (fl ? data.readFloatLE(4 * i * ch) : data.readInt32LE(4 * i * ch) / 2 ** 31) : data.readInt16LE(2 * i * ch) / 32768;
const seg = Math.floor(n / (2 * N));
function bpEnv(sig, f0) {
  const w = 2 * Math.PI * f0 / sr, al = Math.sin(w) / (2 * 4.3), a0 = 1 + al, c = Math.cos(w);   // ~1/3 octave
  const b0 = al / a0, b2 = -al / a0, a1 = -2 * c / a0, a2 = (1 - al) / a0; let x1 = 0, x2 = 0, y1 = 0, y2 = 0;
  const fr = Math.floor(0.02 * sr), out = []; let acc = 0, k = 0;
  for (let i = 0; i < sig.length; ++i) { const v = b0 * sig[i] + b2 * x2 - a1 * y1 - a2 * y2; x2 = x1; x1 = sig[i]; y2 = y1; y1 = v; acc += v * v; if (++k === fr) { out.push(10 * Math.log10(acc / fr + 1e-20)); acc = 0; k = 0; } }
  return out; }
function ring(env) { let pk = -1e9, pi = 0; env.forEach((v, i) => { if (v > pk) { pk = v; pi = i; } });
  for (let i = pi; i < env.length; ++i) if (env[i] < pk - 30) return (i - pi) * 0.02; return (env.length - pi) * 0.02; }
const bands = []; for (let f = 250; f <= 16000; f *= Math.pow(2, 1 / 3)) bands.push(f);
console.log('time to fall 30 dB (s), hits ' + FROM + '-' + (N - 1) + '; recorded | synth');
for (const f of bands) { let r = 0, s = 0, m = 0;
  for (let h = FROM; h < N; ++h, ++m) { r += ring(bpEnv(x.subarray(2 * h * seg, (2 * h + 1) * seg), f)); s += ring(bpEnv(x.subarray((2 * h + 1) * seg, (2 * h + 2) * seg), f)); }
  console.log(String(Math.round(f)).padStart(6) + ' Hz  ' + (r / m).toFixed(2).padStart(5) + ' | ' + (s / m).toFixed(2).padStart(5) + '  ' + '#'.repeat(Math.round(r / m * 8)).padEnd(44) + '|' + '*'.repeat(Math.round(s / m * 8))); }
