// The Mix page's decoder, in a worker. It holds some of the stems as MP3 and gives back any block of samples: it starts
// a few frames before the block (an MP3 frame leans on the ones before it), decodes, and drops what lies outside.
// A block decoded alone is the same, bit for bit, as the same samples decoded from the start (test.mjs).
const PRE = 12, SPF = 1152, stems = new Map();
let X = null, IN = 0, OUT = 0;
// where each frame starts: MPEG-1 Layer III headers, one after the other
const KBPS = [0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320], HZ = [44100, 48000, 32000];
function frames(u) {
  const at = [];
  for (let o = 0; o + 4 <= u.length;) {
    if (u[o] !== 0xff || (u[o + 1] & 0xfe) !== 0xfa) { o++; continue; }
    const n = Math.floor(144000 * KBPS[u[o + 2] >> 4] / HZ[(u[o + 2] >> 2) & 3]) + ((u[o + 2] >> 1) & 1);
    if (!(n > 4)) { o++; continue; }
    at.push(o); o += n;
  }
  at.push(u.length); return Uint32Array.from(at);
}
function block(s, from, n, len) { // n samples from `from`, in arrays of `len`
  const L = new Float32Array(len), R = s.ch === 2 ? new Float32Array(len) : null;
  const a = from + s.delay, first = Math.floor(a / SPF), start = Math.max(0, first - PRE), end = Math.min(s.at.length - 2, Math.floor((a + n - 1) / SPF));
  X.mp_reset();
  for (let f = start; f <= end; f++) {
    const u = s.u.subarray(s.at[f], s.at[f + 1]);
    new Uint8Array(X.memory.buffer, IN, u.length).set(u);
    const got = X.mp_frame(u.length); if (f < first || !got) continue;
    const o = new Float32Array(X.memory.buffer, OUT, got * s.ch), to = f * SPF - a, i0 = Math.max(0, -to), i1 = Math.min(got, n - to);
    if (R) for (let i = i0; i < i1; i++) { L[to + i] = o[i * 2]; R[to + i] = o[i * 2 + 1]; }
    else for (let i = i0; i < i1; i++) L[to + i] = o[i];
  }
  return R ? [L, R] : [L];                        // mono once: half the memory
}
onmessage = (e) => {
  const m = e.data;
  if (m.t === 'wasm') { X = new WebAssembly.Instance(new WebAssembly.Module(m.bytes)).exports; X._initialize && X._initialize(); IN = X.mp_in(); OUT = X.mp_out(); return; }
  if (m.t === 'stem') { stems.set(m.k, { u: m.u, ch: m.ch, delay: m.delay, at: frames(m.u) }); return; }
  try { const d = block(stems.get(m.k), m.from, m.n, m.len); postMessage({ id: m.id, d }, d.map((x) => x.buffer)); }
  catch (err) { postMessage({ id: m.id, err: String(err && err.message || err) }); }
};
