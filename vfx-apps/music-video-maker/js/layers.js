/* What lies over the main clips: how large it is, and the pictures of photos and texts. */
export const BLENDS = [['normal', 'Normal'], ['screen', 'Screen'], ['add', 'Add light'], ['multiply', 'Multiply'], ['overlay', 'Overlay'], ['soft', 'Soft light'], ['lighten', 'Lighten'], ['darken', 'Darken'], ['difference', 'Difference']];
export const FONTS = {
  clean: ['Clean', '800', '-apple-system, "Segoe UI", Roboto, sans-serif'],
  narrow: ['Narrow', '700', '"Avenir Next Condensed", "Arial Narrow", "Roboto Condensed", Impact, sans-serif'],
  heavy: ['Heavy', '900', 'Impact, "Arial Black", "Avenir Next", sans-serif'],
  serif: ['Serif', '600', 'Didot, Georgia, "Times New Roman", serif'],
  type: ['Typewriter', '700', '"American Typewriter", "Courier New", monospace'],
  hand: ['Handwritten', '700', '"Snell Roundhand", "Segoe Script", "Bradley Hand", cursive']
};
const FONT_PX = 150, BASE = 1080; // letters are measured against a short side of 1080

/* A photo as a layer's material. Anything larger than 2048 is made smaller, or a phone runs out of memory. */
export async function openPhoto(file, id) {
  let bmp;
  try { bmp = await createImageBitmap(file); } catch { throw new Error('this browser cannot read the picture'); }
  const s = Math.min(1, 2048 / Math.max(bmp.width, bmp.height)), c = document.createElement('canvas');
  c.width = Math.max(1, Math.round(bmp.width * s)); c.height = Math.max(1, Math.round(bmp.height * s));
  c.getContext('2d').drawImage(bmp, 0, 0, c.width, c.height); bmp.close();
  const thumb = document.createElement('canvas'), k = Math.max(128 / c.width, 128 / c.height); thumb.width = thumb.height = 128;
  thumb.getContext('2d').drawImage(c, (128 - c.width * k) / 2, (128 - c.height * k) / 2, c.width * k, c.height * k);
  return { id, name: file.name || 'photo', photo: c, w: c.width, h: c.height, thumb, first: 0, duration: 1e6, size: file.size, codec: 'photo' };
}

/* A text as a picture, sharper the larger it is shown. */
const made = new Map();
function textPicture(item) {
  const { say, font, colour, outline, box } = item.text, k = item.scale > 2.4 ? 3 : item.scale > 1.2 ? 2 : 1;
  const key = JSON.stringify([say, font, colour, outline, box, k]);
  if (made.has(key)) return made.get(key);
  const c = document.createElement('canvas'), g = c.getContext('2d'), rows = (say || ' ').split('\n'), f = FONTS[font] || FONTS.clean;
  let px = FONT_PX * k;
  const set = () => { g.font = `${f[1]} ${px}px ${f[2]}`; g.textAlign = 'center'; g.textBaseline = 'middle'; g.lineJoin = 'round'; };
  set();
  const wide = () => Math.max(...rows.map((r) => g.measureText(r).width)) + px * 0.7;
  let dense = k; const w0 = wide(), h0 = rows.length * px * 1.15 + px * 0.5, s = Math.min(1, 4096 / Math.max(w0, h0));
  if (s < 1) { px *= s; dense *= s; }
  c.width = Math.ceil(w0 * s); c.height = Math.ceil(h0 * s); set();
  if (box) { g.fillStyle = box; g.beginPath(); g.roundRect(0, 0, c.width, c.height, px * 0.2); g.fill(); }
  rows.forEach((r, i) => {
    const x = c.width / 2, y = px * 0.25 + (i + 0.54) * px * 1.15;
    if (outline) { g.strokeStyle = '#000'; g.lineWidth = px * 0.14; g.strokeText(r, x, y); }
    g.fillStyle = colour; g.fillText(r, x, y);
  });
  if (made.size > 30) made.delete(made.keys().next().value);
  const out = { canvas: c, key, k: dense };
  made.set(key, out);
  return out;
}
/* The picture of a layer that does not move by itself, or null for a video. */
export const stillPicture = (item, assets) => (item.kind === 'text' ? textPicture(item) : item.kind === 'photo' ? { canvas: assets[item.asset].photo, key: item.asset, k: 1 } : null);

/* Its size on a W x H canvas at scale 1: a video or photo just fits inside, letters have a size of their own. */
export function baseSize(kind, w, h, k, W, H) {
  const s = kind === 'text' ? Math.min(W, H) / BASE / k : Math.min(W / w, H / h);
  return [w * s, h * s];
}
export function sizeOf(item, assets, W, H) {
  if (item.kind === 'fx' || item.fractal) return [W, H];
  const p = stillPicture(item, assets), a = assets[item.asset];
  return p ? baseSize(item.kind, p.canvas.width, p.canvas.height, p.k, W, H) : baseSize('video', a.w, a.h, 1, W, H);
}
