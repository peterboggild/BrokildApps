// ab.wav from a fitter: hits interleaved (recorded h at 2h, rendered at 2h+1), N hits.
// Writes the recorded ones first, then the rendered ones, with a 1 s gap between the halves.
const fs = require('fs');
const [inp, out, nArg] = process.argv.slice(2);
const N = +(nArg || 8);
const b = fs.readFileSync(inp);
let p = 12, fmt = null, data = null, dataOff = 0;
while (p < b.length - 8) {
  const id = b.toString('ascii', p, p + 4), sz = b.readUInt32LE(p + 4);
  if (id === 'fmt ') fmt = b.subarray(p + 8, p + 8 + sz);
  if (id === 'data') { dataOff = p + 8; data = b.subarray(p + 8, p + 8 + sz); break; }
  p += 8 + sz + (sz & 1);
}
const ch = fmt.readUInt16LE(2), rate = fmt.readUInt32LE(4), bits = fmt.readUInt16LE(14);
const frame = ch * bits / 8, frames = data.length / frame, seg = Math.floor(frames / (2 * N));
const parts = [];
for (let h = 0; h < N; ++h) parts.push(data.subarray(2 * h * seg * frame, (2 * h + 1) * seg * frame));
parts.push(Buffer.alloc(rate * frame));
for (let h = 0; h < N; ++h) parts.push(data.subarray((2 * h + 1) * seg * frame, (2 * h + 2) * seg * frame));
const raw = Buffer.concat(parts);
const fl = fmt.readUInt16LE(0) === 3 || (fmt.readUInt16LE(0) === 0xFFFE && bits === 32);
const n = raw.length / (bits / 8), x = new Float32Array(n);
for (let i = 0; i < n; ++i) x[i] = bits === 32 ? (fl ? raw.readFloatLE(4 * i) : raw.readInt32LE(4 * i) / 2147483648) : raw.readInt16LE(2 * i) / 32768;
let pk = 0; for (const v of x) pk = Math.max(pk, Math.abs(v));
const g = pk > 0 ? Math.pow(10, -1 / 20) / pk : 1;
const oc = 2, per = n / ch, body = Buffer.alloc(2 * oc * per);
for (let i = 0; i < per; ++i) for (let c = 0; c < oc; ++c) body.writeInt16LE(Math.max(-32767, Math.min(32767, Math.round(x[i * ch + Math.min(c, ch - 1)] * g * 32767))), 2 * (i * oc + c));
const hdr = Buffer.alloc(44);
hdr.write('RIFF', 0); hdr.writeUInt32LE(36 + body.length, 4); hdr.write('WAVE', 8);
hdr.write('fmt ', 12); hdr.writeUInt32LE(16, 16); hdr.writeUInt16LE(1, 20); hdr.writeUInt16LE(oc, 22);
hdr.writeUInt32LE(rate, 24); hdr.writeUInt32LE(rate * oc * 2, 28); hdr.writeUInt16LE(oc * 2, 32); hdr.writeUInt16LE(16, 34);
hdr.write('data', 36); hdr.writeUInt32LE(body.length, 40);
fs.writeFileSync(out, Buffer.concat([hdr, body]));
console.log(`${ch} ch ${rate} Hz, ${N} hits of ${(seg / rate).toFixed(2)} s, gain ${(20*Math.log10(g)).toFixed(1)} dB`);
