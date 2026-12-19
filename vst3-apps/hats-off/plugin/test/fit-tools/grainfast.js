// Graininess: how much the envelope flickers (fast vs smooth envelope), per band, recorded vs synth.
// ab.wav from a fitter: hit h recorded at segment 2h, rendered at 2h+1.
const fs = require('fs');
const [inp, nArg] = process.argv.slice(2); const N = +(nArg || 8);
const b = fs.readFileSync(inp); let p = 12, fmt, data;
while (p < b.length - 8) { const id = b.toString('ascii', p, p + 4), sz = b.readUInt32LE(p + 4);
  if (id === 'fmt ') fmt = b.subarray(p + 8, p + 8 + sz); if (id === 'data') { data = b.subarray(p + 8, p + 8 + sz); break; } p += 8 + sz + (sz & 1); }
const ch = fmt.readUInt16LE(2), sr = fmt.readUInt32LE(4), bits = fmt.readUInt16LE(14), fl = fmt.readUInt16LE(0) === 3;
const n = data.length / (bits / 8) / ch, x = new Float64Array(n);
for (let i = 0; i < n; ++i) x[i] = bits === 32 ? (fl ? data.readFloatLE(4 * i * ch) : data.readInt32LE(4 * i * ch) / 2 ** 31) : data.readInt16LE(2 * i * ch) / 32768;
const seg = Math.floor(n / (2 * N));
function bp(sig, f0) { // RBJ band-pass, Q 2
  const w = 2 * Math.PI * f0 / sr, al = Math.sin(w) / 4, a0 = 1 + al, c = Math.cos(w);
  const b0 = al / a0, b2 = -al / a0, a1 = -2 * c / a0, a2 = (1 - al) / a0; let x1 = 0, x2 = 0, y1 = 0, y2 = 0; const y = new Float64Array(sig.length);
  for (let i = 0; i < sig.length; ++i) { const v = b0 * sig[i] + b2 * x2 - a1 * y1 - a2 * y2; x2 = x1; x1 = sig[i]; y2 = y1; y1 = v; y[i] = v; } return y; }
function flicker(sig, f0) {
  const y = bp(sig, f0); const fast = Math.exp(-1 / (0.0003 * sr)), slow = Math.exp(-1 / (0.005 * sr));
  let ef = 0, es = 0, acc = 0, cnt = 0;
  for (let i = 0; i < y.length; ++i) { const e = y[i] * y[i]; ef = fast * ef + (1 - fast) * e; es = slow * es + (1 - slow) * e;
    if (i > 0.08 * sr && i < 0.6 * sr && es > 1e-14) { const d = 10 * Math.log10((ef + 1e-20) / es); acc += d * d; cnt++; } }
  return Math.sqrt(acc / cnt); }
const bands = [500, 800, 1300, 2000, 3200, 5000, 8000, 12000];
console.log('envelope flicker, dB rms (2 ms vs 30 ms), 80-600 ms, mean over hits; rec | synth');
for (const f of bands) { let r = 0, s = 0;
  for (let h = 0; h < N; ++h) { r += flicker(x.subarray(2 * h * seg, (2 * h + 1) * seg), f); s += flicker(x.subarray((2 * h + 1) * seg, (2 * h + 2) * seg), f); }
  console.log(String(f).padStart(6) + ' Hz  ' + (r / N).toFixed(2).padStart(6) + ' | ' + (s / N).toFixed(2).padStart(6)); }
