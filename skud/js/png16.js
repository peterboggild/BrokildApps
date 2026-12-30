/* A PNG with 16 bits a colour, which the browser cannot write itself: for work that goes on in another program.
   Rows are handed over a band at a time and squeezed as they come, so the whole picture never lies here unsqueezed. */
const TABLE = (() => { const t = new Uint32Array(256); for (let n = 0; n < 256; n += 1) { let c = n; for (let k = 0; k < 8; k += 1) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1; t[n] = c >>> 0; } return t; })();
function crc(bytes, start = 0xffffffff) { let c = start; for (let i = 0; i < bytes.length; i += 1) c = TABLE[(c ^ bytes[i]) & 255] ^ (c >>> 8); return c; }
function chunk(type, data) {
  const out = new Uint8Array(12 + data.length), v = new DataView(out.buffer), name = [...type].map((ch) => ch.charCodeAt(0));
  v.setUint32(0, data.length); out.set(name, 4); out.set(data, 8); v.setUint32(8 + data.length, (crc(data, crc(name)) ^ 0xffffffff) >>> 0);
  return out;
}

const inch = (ppi) => { const d = new Uint8Array(9), v = new DataView(d.buffer), ppm = Math.round((ppi || 300) / 0.0254); v.setUint32(0, ppm); v.setUint32(4, ppm); d[8] = 1; return chunk('pHYs', d); };
/* A JPEG or PNG the browser made, told how many pixels go to an inch on paper. Nothing in the picture changes. */
export async function withPpi(blob, ppi) {
  const b = new Uint8Array(await blob.arrayBuffer()), v = new DataView(b.buffer);
  if (blob.type === 'image/jpeg' && b[2] === 0xff && b[3] === 0xe0 && b[6] === 0x4a && b[7] === 0x46) { b[13] = 1; v.setUint16(14, ppi); v.setUint16(16, ppi); return new Blob([b], { type: blob.type }); }
  if (blob.type === 'image/png' && b[0] === 137 && b[12] === 0x49) return new Blob([b.subarray(0, 33), inch(ppi), b.subarray(33)], { type: blob.type });
  return blob;
}

export function pngWriter(W, H, ppi) {
  const head = new Uint8Array(13), hv = new DataView(head.buffer); hv.setUint32(0, W); hv.setUint32(4, H); head[8] = 16; head[9] = 2;
  const parts = [new Uint8Array([137, 80, 78, 71, 13, 10, 26, 10]), chunk('IHDR', head), chunk('sRGB', new Uint8Array([0])), inch(ppi)];
  const squeeze = new CompressionStream('deflate'), writer = squeeze.writable.getWriter(), reader = squeeze.readable.getReader();
  const reading = (async () => { for (;;) { const { done, value } = await reader.read(); if (done) break; parts.push(chunk('IDAT', value)); } })();
  let queue = Promise.resolve();
  return {
    /* n rows of floats 0..1 (RGBA, the lowest row first, as the graphics chip gives them) */
    rows(n, data) {
      const line = 1 + W * 6, out = new Uint8Array(n * line);
      for (let r = 0; r < n; r += 1) {
        const from = (n - 1 - r) * W * 4, to = r * line; out[to] = 1; // each byte written as its difference from the same colour one point to the left
        let pr = 0, pg = 0, pb = 0;
        for (let x = 0; x < W; x += 1) {
          const i = from + x * 4, o = to + 1 + x * 6;
          const R = Math.round(Math.min(1, Math.max(0, data[i])) * 65535), G = Math.round(Math.min(1, Math.max(0, data[i + 1])) * 65535), B = Math.round(Math.min(1, Math.max(0, data[i + 2])) * 65535);
          out[o] = (R >> 8) - (pr >> 8); out[o + 1] = (R & 255) - (pr & 255); out[o + 2] = (G >> 8) - (pg >> 8); out[o + 3] = (G & 255) - (pg & 255); out[o + 4] = (B >> 8) - (pb >> 8); out[o + 5] = (B & 255) - (pb & 255);
          pr = R; pg = G; pb = B;
        }
      }
      queue = queue.then(() => writer.write(out));
    },
    async done() { await queue; await writer.close(); await reading; parts.push(chunk('IEND', new Uint8Array(0))); return new Blob(parts, { type: 'image/png' }); }
  };
}
