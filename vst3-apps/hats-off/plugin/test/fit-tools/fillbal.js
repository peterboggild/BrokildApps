// The FILL between the lines: per third-octave, the MEDIAN power of the FFT bins over the first T s (loud half of the
// hits), synth minus recorded, dB. A band's total energy can be full of one sharp line while the dense fill a crash
// carries (Peter's spectrograms, 2026-12-20) is missing; the median follows the fill, not the line.
// Also the "line excess": band peak bin minus band median, synth minus recorded. node fillbal.js <ab.wav> [hits=8] [T=1]
const fs = require('fs');
const [inp, nArg, tArg] = process.argv.slice(2); const N = +(nArg || 8), T = +(tArg || 1);
const b = fs.readFileSync(inp); let p = 12, fmt, data;
while (p < b.length - 8) { const id = b.toString('ascii', p, p + 4), sz = b.readUInt32LE(p + 4);
  if (id === 'fmt ') fmt = b.subarray(p + 8, p + 8 + sz); if (id === 'data') { data = b.subarray(p + 8, p + 8 + sz); break; } p += 8 + sz + (sz & 1); }
const ch = fmt.readUInt16LE(2), sr = fmt.readUInt32LE(4), bits = fmt.readUInt16LE(14), fl = fmt.readUInt16LE(0) === 3;
const n = data.length / (bits / 8) / ch, x = new Float64Array(n);
for (let i = 0; i < n; ++i) x[i] = bits === 32 ? (fl ? data.readFloatLE(4 * i * ch) : data.readInt32LE(4 * i * ch) / 2 ** 31) : data.readInt16LE(2 * i * ch) / 32768;
const seg = Math.floor(n / (2 * N)), NF = 4096;
function fft(re, im) { const n = re.length; for (let i = 1, j = 0; i < n; ++i) { let bit = n >> 1; for (; j & bit; bit >>= 1) j ^= bit; j ^= bit; if (i < j) { [re[i], re[j]] = [re[j], re[i]]; [im[i], im[j]] = [im[j], im[i]]; } }
  for (let len = 2; len <= n; len <<= 1) { const a = -2 * Math.PI / len, wr = Math.cos(a), wi = Math.sin(a);
    for (let i = 0; i < n; i += len) { let cr = 1, ci = 0; for (let k = 0; k < len / 2; ++k) { const ur = re[i + k], ui = im[i + k], vr = re[i + k + len / 2] * cr - im[i + k + len / 2] * ci, vi = re[i + k + len / 2] * ci + im[i + k + len / 2] * cr;
      re[i + k] = ur + vr; im[i + k] = ui + vi; re[i + k + len / 2] = ur - vr; im[i + k + len / 2] = ui - vi; const t = cr * wr - ci * wi; ci = cr * wi + ci * wr; cr = t; } } } }
function onset(s) { let pk = 0; for (const v of s) pk = Math.max(pk, Math.abs(v)); for (let i = 0; i < s.length; ++i) if (Math.abs(s[i]) > 0.1 * pk) return i; return 0; }
function spectrum(s) { const on = onset(s), P = new Float64Array(NF / 2); let fr = 0;
  for (let st = on; st + NF <= Math.min(s.length, on + T * sr); st += NF / 2, ++fr) { const re = new Float64Array(NF), im = new Float64Array(NF);
    for (let i = 0; i < NF; ++i) re[i] = s[st + i] * (0.5 - 0.5 * Math.cos(2 * Math.PI * i / NF)); fft(re, im); for (let k = 0; k < NF / 2; ++k) P[k] += re[k] * re[k] + im[k] * im[k]; }
  return P; }
const bands = []; for (let k = 0; k < 21; ++k) bands.push(160 * Math.pow(2, k / 3));
function stats(P) { const bh = sr / NF; return bands.map(f0 => { const lo = Math.ceil(f0 * Math.pow(2, -1 / 6) / bh), hi = Math.floor(f0 * Math.pow(2, 1 / 6) / bh), v = [];
  for (let k = lo; k <= hi; ++k) v.push(10 * Math.log10(P[k] + 1e-30)); v.sort((a, c) => a - c); return { med: v[Math.floor(v.length / 2)], pk: v[v.length - 1] }; }); }
const dMed = bands.map(() => 0), dLine = bands.map(() => 0); let H = 0;
for (let h = Math.floor(N / 2); h < N; ++h) { const r = stats(spectrum(x.subarray(2 * h * seg, (2 * h + 1) * seg))), s = stats(spectrum(x.subarray((2 * h + 1) * seg, (2 * h + 2) * seg)));
  bands.forEach((_, i) => { dMed[i] += s[i].med - r[i].med; dLine[i] += (s[i].pk - s[i].med) - (r[i].pk - r[i].med); }); ++H; }
const d = dMed.map(v => v / H), md = [...d].sort((a, c) => a - c)[10];
console.log('fill (band median, synth - recorded, offset ' + md.toFixed(1) + ' dB removed) | line excess (peak over median, synth - recorded), first ' + T + ' s');
bands.forEach((f, i) => { const v = d[i] - md, l = dLine[i] / H; console.log(String(Math.round(f)).padStart(6) + ' Hz ' + (v >= 0 ? '+' + v.toFixed(1) : v.toFixed(1)).padStart(6) + ' | ' + (l >= 0 ? '+' + l.toFixed(1) : l.toFixed(1)).padStart(6)); });
