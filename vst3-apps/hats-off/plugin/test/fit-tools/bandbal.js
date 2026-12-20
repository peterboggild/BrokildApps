// Spectral balance: third-octave energy over the first T s of each hit (loud half), synth minus recorded in dB,
// after a level offset (the median over bands 160 Hz-16 kHz). ab.wav from a fitter: recorded at 2h, synth at 2h+1.
// node bandbal.js <ab.wav> [hits=8] [T s=1.5]
const fs = require('fs');
const [inp, nArg, tArg] = process.argv.slice(2); const N = +(nArg || 8), T = +(tArg || 1.5);
const b = fs.readFileSync(inp); let p = 12, fmt, data;
while (p < b.length - 8) { const id = b.toString('ascii', p, p + 4), sz = b.readUInt32LE(p + 4);
  if (id === 'fmt ') fmt = b.subarray(p + 8, p + 8 + sz); if (id === 'data') { data = b.subarray(p + 8, p + 8 + sz); break; } p += 8 + sz + (sz & 1); }
const ch = fmt.readUInt16LE(2), sr = fmt.readUInt32LE(4), bits = fmt.readUInt16LE(14), fl = fmt.readUInt16LE(0) === 3;
const n = data.length / (bits / 8) / ch, x = new Float64Array(n);
for (let i = 0; i < n; ++i) x[i] = bits === 32 ? (fl ? data.readFloatLE(4 * i * ch) : data.readInt32LE(4 * i * ch) / 2 ** 31) : data.readInt16LE(2 * i * ch) / 32768;
const seg = Math.floor(n / (2 * N));
const bands = []; for (let k = 0; k < 21; ++k) bands.push(160 * Math.pow(2, k / 3));
function onset(s) { let pk = 0; for (const v of s) pk = Math.max(pk, Math.abs(v)); for (let i = 0; i < s.length; ++i) if (Math.abs(s[i]) > 0.1 * pk) return i; return 0; }
function levels(s) { const on = onset(s), L = Math.min(s.length - on, Math.floor(T * sr)), out = [];
  for (const f0 of bands) { const w = 2 * Math.PI * f0 / sr, al = Math.sin(w) / (2 * 4.3), a0 = 1 + al, c = Math.cos(w);
    const b0 = al / a0, b2 = -al / a0, a1 = -2 * c / a0, a2 = (1 - al) / a0; let x1 = 0, x2 = 0, y1 = 0, y2 = 0, e = 0;
    for (let i = on; i < on + L; ++i) { const v = b0 * s[i] + b2 * x2 - a1 * y1 - a2 * y2; x2 = x1; x1 = s[i]; y2 = y1; y1 = v; e += v * v; }
    out.push(10 * Math.log10(e / L + 1e-30)); } return out; }
const acc = bands.map(() => 0); let H = 0;
for (let h = Math.floor(N / 2); h < N; ++h) { const r = levels(x.subarray(2 * h * seg, (2 * h + 1) * seg)), s = levels(x.subarray((2 * h + 1) * seg, (2 * h + 2) * seg));
  r.forEach((v, i) => acc[i] += s[i] - v); ++H; }
const d = acc.map(v => v / H), med = [...d].sort((a, c) => a - c)[Math.floor(d.length / 2)];
console.log('synth minus recorded, dB, first ' + T + ' s, loud half of the hits (offset ' + med.toFixed(1) + ' dB removed)');
bands.forEach((f, i) => { const v = d[i] - med; console.log(String(Math.round(f)).padStart(6) + ' Hz ' + (v >= 0 ? '+' + v.toFixed(1) : v.toFixed(1)).padStart(6) + '  ' + (v < 0 ? '-'.repeat(Math.min(40, Math.round(-v))) : '+'.repeat(Math.min(40, Math.round(v))))); });
