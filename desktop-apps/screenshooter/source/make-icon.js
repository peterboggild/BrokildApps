// Writes app/icon.ico: white corner brackets around a red dot on a dark
// rounded square (the tray icon's design, with a background so it shows on
// any wallpaper). Run: node make-icon.js
const fs = require('fs');
const path = require('path');
const zlib = require('zlib');

function render(N) {
  const S = 4, M = N * S;                       // 4x4 supersampling
  const out = Buffer.alloc(N * N * 4);
  const u = (v) => v * M / 256;                 // design units are 0..256
  const R = u(46), pad = u(8);
  const inRounded = (x, y) => {
    const l = pad, t = pad, r = M - pad, b = M - pad;
    if (x < l || x > r || y < t || y > b) return false;
    const cx = Math.min(Math.max(x, l + R), r - R), cy = Math.min(Math.max(y, t + R), b - R);
    return Math.hypot(x - cx, y - cy) <= R;
  };
  const th = u(16), len = u(62), o = u(44);      // bracket thickness, arm length, inset
  const inBracket = (x, y) => {
    for (const [cx, sx] of [[o, 1], [M - o, -1]]) for (const [cy, sy] of [[o, 1], [M - o, -1]]) {
      const dx = (x - cx) * sx, dy = (y - cy) * sy;
      if ((dx >= 0 && dx <= len && dy >= 0 && dy <= th) || (dy >= 0 && dy <= len && dx >= 0 && dx <= th)) return true;
    }
    return false;
  };
  const dotR = u(30);
  for (let py = 0; py < N; py++) for (let px = 0; px < N; px++) {
    let r = 0, g = 0, b = 0, a = 0;
    for (let sy = 0; sy < S; sy++) for (let sx = 0; sx < S; sx++) {
      const x = px * S + sx + 0.5, y = py * S + sy + 0.5;
      if (!inRounded(x, y)) continue;
      let c = [32, 33, 36];
      if (inBracket(x, y)) c = [255, 255, 255];
      if (Math.hypot(x - M / 2, y - M / 2) <= dotR) c = [230, 40, 40];
      r += c[0]; g += c[1]; b += c[2]; a++;
    }
    const i = (py * N + px) * 4, n = S * S;
    if (a) { out[i] = r / a; out[i + 1] = g / a; out[i + 2] = b / a; }
    out[i + 3] = Math.round(255 * a / n);
  }
  return out;
}

function crc32(buf) {
  let c, crc = 0xffffffff;
  for (let n = 0; n < buf.length; n++) {
    c = (crc ^ buf[n]) & 0xff;
    for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1;
    crc = (crc >>> 8) ^ c;
  }
  return (crc ^ 0xffffffff) >>> 0;
}
function chunk(type, data) {
  const len = Buffer.alloc(4); len.writeUInt32BE(data.length);
  const td = Buffer.concat([Buffer.from(type), data]);
  const crc = Buffer.alloc(4); crc.writeUInt32BE(crc32(td));
  return Buffer.concat([len, td, crc]);
}
function png(N, rgba) {
  const raw = Buffer.alloc(N * (N * 4 + 1));
  for (let y = 0; y < N; y++) { raw[y * (N * 4 + 1)] = 0; rgba.copy(raw, y * (N * 4 + 1) + 1, y * N * 4, (y + 1) * N * 4); }
  const ihdr = Buffer.alloc(13);
  ihdr.writeUInt32BE(N, 0); ihdr.writeUInt32BE(N, 4); ihdr[8] = 8; ihdr[9] = 6;
  return Buffer.concat([Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]), chunk('IHDR', ihdr),
    chunk('IDAT', zlib.deflateSync(raw, { level: 9 })), chunk('IEND', Buffer.alloc(0))]);
}

const sizes = [16, 24, 32, 48, 64, 128, 256];
const pngs = sizes.map(n => png(n, render(n)));
const head = Buffer.alloc(6); head.writeUInt16LE(0, 0); head.writeUInt16LE(1, 2); head.writeUInt16LE(sizes.length, 4);
let offset = 6 + 16 * sizes.length;
const dir = sizes.map((n, i) => {
  const e = Buffer.alloc(16);
  e[0] = n >= 256 ? 0 : n; e[1] = n >= 256 ? 0 : n; e.writeUInt16LE(1, 4); e.writeUInt16LE(32, 6);
  e.writeUInt32LE(pngs[i].length, 8); e.writeUInt32LE(offset, 12); offset += pngs[i].length;
  return e;
});
fs.writeFileSync(path.join(__dirname, 'app', 'icon.ico'), Buffer.concat([head, ...dir, ...pngs]));
fs.writeFileSync(path.join(__dirname, 'icon-256.png'), pngs[pngs.length - 1]);
console.log('wrote app/icon.ico (' + sizes.join(', ') + ') and icon-256.png');
