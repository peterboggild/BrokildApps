/* An area painted on the picture, for the effects that work on a part of it (Blow away, Into the wall).
   It is kept with the effect as { png, box }: a small black and white picture as text (white = the area), and the smallest
   box around the white, [left, top, right, bottom] in parts of the picture, counted from the top left corner. */
export const LONG = 384; // the longest side of the small picture, in points

const made = new Map(); // png -> canvas, or a promise while it is being read

/* The small picture of an area, or null while it is still being read; then() is called when it is there. */
export function pictureOf(png, then) {
  const c = made.get(png);
  if (c && c.getContext) return c;
  if (!c) made.set(png, read(png).then((x) => { made.set(png, x); return x; }, () => { made.delete(png); return null; }));
  if (then) made.get(png).then((x) => { if (x) then(); });
  return null;
}
function read(png) {
  return new Promise((ok, no) => {
    const i = new Image();
    i.onload = () => { const c = document.createElement('canvas'); c.width = i.naturalWidth; c.height = i.naturalHeight; c.getContext('2d').drawImage(i, 0, 0); ok(c); };
    i.onerror = no; i.src = png;
  });
}
/* Every area of a project read and at hand: before a render, which cannot wait in the middle. */
export async function ready(p) {
  const all = [];
  const look = (l) => { if (!l) return; for (const e of [l.colour, l.filter, ...(l.more || []), ...(l.fx || [])]) if (e && e.area && e.area.png) all.push(e.area.png); };
  look(p.look); for (const c of [...p.clips, ...p.over]) look(c.look);
  await Promise.all(all.map((png) => { pictureOf(png); return made.get(png); }));
}

/* A new, empty canvas to paint on, shaped as the video is. */
export function blank(W, H) {
  const k = LONG / Math.max(W, H), c = document.createElement('canvas'); c.width = Math.max(8, Math.round(W * k)); c.height = Math.max(8, Math.round(H * k));
  const g = c.getContext('2d'); g.fillStyle = '#000'; g.fillRect(0, 0, c.width, c.height); return c;
}
export function copyOf(c) { const o = document.createElement('canvas'); o.width = c.width; o.height = c.height; o.getContext('2d').drawImage(c, 0, 0); return o; }
/* One stroke of the brush from a to b (parts of the picture), r = its radius in parts of the short side. */
export function stroke(c, a, b, r, erase) {
  const g = c.getContext('2d'), R = Math.max(1, r * Math.min(c.width, c.height));
  g.strokeStyle = g.fillStyle = erase ? '#000' : '#fff'; g.lineWidth = 2 * R; g.lineCap = 'round';
  g.beginPath(); g.arc(b[0] * c.width, b[1] * c.height, R, 0, 7); g.fill();
  g.beginPath(); g.moveTo(a[0] * c.width, a[1] * c.height); g.lineTo(b[0] * c.width, b[1] * c.height); g.stroke();
}
/* What is kept with the effect, or null when nothing is painted. The canvas is remembered, so it is not read again. */
export function keep(c) {
  const d = c.getContext('2d').getImageData(0, 0, c.width, c.height).data; let x0 = c.width, y0 = c.height, x1 = -1, y1 = -1;
  for (let y = 0; y < c.height; y += 1) for (let x = 0; x < c.width; x += 1) if (d[(y * c.width + x) * 4] > 127) { if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y; }
  if (x1 < 0) return null;
  const png = c.toDataURL('image/png'); made.set(png, copyOf(c));
  return { png, box: [x0 / c.width, y0 / c.height, (x1 + 1) / c.width, (y1 + 1) / c.height].map((v) => Number(v.toFixed(4))) };
}
/* A kept area read from a file: only what is known, or nothing. */
export function clean(a) {
  if (!a || typeof a.png !== 'string' || !a.png.startsWith('data:image/png;base64,') || a.png.length > 400000 || !Array.isArray(a.box) || a.box.length !== 4 || !a.box.every((v) => Number.isFinite(v) && v >= 0 && v <= 1)) return null;
  return { png: a.png, box: a.box.slice() };
}
