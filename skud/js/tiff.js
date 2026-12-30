/* A TIFF, which the browser cannot write itself: what print shops and Photoshop ask for. 8 or 16 bits a colour;
   red-green-blue, grey, or the four printing inks (CMYK). Squeezed without loss (Deflate, with each value written as its
   difference from the one to its left), a band of rows at a time.

   The CMYK here is a plain separation worked out from the colours alone: black takes over where all three inks are heavy,
   and no point gets more than 300 % ink. It is not matched to a press or a paper (that takes the printer's colour profile),
   so send it only when CMYK is asked for and nothing more is said; otherwise the printer's own conversion from RGB is better. */
const clamp = (v) => (v < 0 ? 0 : v > 1 ? 1 : v);
/* One point as inks, 0..1 each. */
export function inks(r, g, b) {
  let c = 1 - clamp(r), m = 1 - clamp(g), y = 1 - clamp(b); const lo = Math.min(c, m, y), k = lo <= 0.2 ? 0 : Math.min(1, ((lo - 0.2) / 0.8) ** 1.25);
  if (k >= 1) return [0, 0, 0, 1];
  c = (c - k) / (1 - k); m = (m - k) / (1 - k); y = (y - k) / (1 - k);
  const over = c + m + y + k - 3; if (over > 0) { const f = Math.max(0, 1 - over / Math.max(c + m + y, 1e-6)); c *= f; m *= f; y *= f; }
  return [clamp(c), clamp(m), clamp(y), k];
}

/* o: { bits: 8 | 16, colour: 'rgb' | 'grey' | 'cmyk', ppi } */
export function tiffWriter(W, H, o) {
  const n = o.colour === 'cmyk' ? 4 : o.colour === 'grey' ? 1 : 3, wide = o.bits === 16, bytes = wide ? 2 : 1, strips = [], sizes = []; let perStrip = 0, queue = Promise.resolve();
  const squeeze = async (raw) => new Uint8Array(await new Response(new Blob([raw]).stream().pipeThrough(new CompressionStream('deflate'))).arrayBuffer());
  return {
    /* rows of RGBA, the lowest first: floats 0..1 or bytes */
    rows(count, data, float) {
      if (!perStrip) perStrip = count;
      const top = wide ? 65535 : 255, vals = wide ? new Uint16Array(count * W * n) : new Uint8Array(count * W * n), get = float ? (i) => clamp(data[i]) : (i) => data[i] / 255, px = new Array(n);
      for (let r = 0; r < count; r += 1) {
        const from = (count - 1 - r) * W * 4, to = r * W * n, prev = new Array(n).fill(0);
        for (let x = 0; x < W; x += 1) {
          const i = from + x * 4, R = get(i), G = get(i + 1), B = get(i + 2);
          if (n === 3) { px[0] = R; px[1] = G; px[2] = B; } else if (n === 1) px[0] = 0.2126 * R + 0.7152 * G + 0.0722 * B; else { const k = inks(R, G, B); px[0] = k[0]; px[1] = k[1]; px[2] = k[2]; px[3] = k[3]; }
          for (let s = 0; s < n; s += 1) { const v = Math.round(px[s] * top); vals[to + x * n + s] = v - prev[s]; prev[s] = v; } // the difference from the point to the left; the arrays wrap round as the format wants
        }
      }
      const raw = new Uint8Array(vals.buffer); queue = queue.then(async () => { const z = await squeeze(raw); strips.push(z); sizes.push(z.length); });
    },
    async done() {
      await queue;
      const tags = [], extra = []; let at = 8; const offsets = sizes.map((s) => { const o2 = at; at += s + (s & 1); return o2; }), body = strips.flatMap((z) => (z.length & 1 ? [z, new Uint8Array(1)] : [z]));
      const extraAt = () => at + extra.reduce((t, e) => t + e.length, 0);
      const put = (tag, type, count, values) => { // types: 3 = 16-bit, 4 = 32-bit, 5 = fraction
        const size = (type === 3 ? 2 : type === 4 ? 4 : 8) * count, e = { tag, type, count };
        if (size <= 4) e.inline = values; else { const b = new Uint8Array(size + (size & 1)), v = new DataView(b.buffer); values.forEach((x, i) => { if (type === 3) v.setUint16(i * 2, x, true); else v.setUint32(i * 4, x, true); }); e.offset = extraAt(); extra.push(b); }
        tags.push(e);
      };
      const ppi = Math.round(o.ppi || 300);
      put(256, 4, 1, [W]); put(257, 4, 1, [H]); put(258, 3, n, new Array(n).fill(wide ? 16 : 8)); put(259, 3, 1, [8]); put(262, 3, 1, [n === 4 ? 5 : n === 1 ? 1 : 2]);
      put(273, 4, offsets.length, offsets); put(277, 3, 1, [n]); put(278, 4, 1, [perStrip || H]); put(279, 4, sizes.length, sizes);
      put(282, 5, 1, [ppi, 1]); put(283, 5, 1, [ppi, 1]); put(284, 3, 1, [1]); put(296, 3, 1, [2]); put(317, 3, 1, [2]); if (n === 4) put(332, 3, 1, [1]);
      tags.sort((a, b) => a.tag - b.tag);
      const ifdAt = extraAt(), ifd = new Uint8Array(2 + tags.length * 12 + 4), v = new DataView(ifd.buffer); v.setUint16(0, tags.length, true);
      tags.forEach((e, i) => { const p = 2 + i * 12; v.setUint16(p, e.tag, true); v.setUint16(p + 2, e.type, true); v.setUint32(p + 4, e.count, true);
        if (e.offset !== undefined) v.setUint32(p + 8, e.offset, true); else e.inline.forEach((x, j) => { if (e.type === 3) v.setUint16(p + 8 + j * 2, x, true); else v.setUint32(p + 8 + j * 4, x, true); }); });
      const head = new Uint8Array(8), hv = new DataView(head.buffer); head[0] = head[1] = 0x49; hv.setUint16(2, 42, true); hv.setUint32(4, ifdAt, true);
      if (ifdAt > 0xfff00000) throw new Error('too large for a TIFF');
      return new Blob([head, ...body, ...extra, ifd], { type: 'image/tiff' });
    }
  };
}
