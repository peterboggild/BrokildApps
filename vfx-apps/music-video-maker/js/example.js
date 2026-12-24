/* Example material made on the spot, so the test can be tried without any files. */
import { Output, Mp4OutputFormat, BufferTarget, CanvasSource, getFirstEncodableVideoCodec } from '../vendor/mediabunny.min.js';

export async function exampleClip(kind, seconds, onProgress) {
  const tall = kind === 'night', w = tall ? 720 : 1280, h = tall ? 1280 : 720, fps = 30;
  const c = document.createElement('canvas'); c.width = w; c.height = h;
  const g = c.getContext('2d');
  const codec = await getFirstEncodableVideoCodec(['avc', 'vp9', 'av1'], { width: w, height: h });
  if (!codec) throw new Error('this browser cannot make video');
  const out = new Output({ format: new Mp4OutputFormat({ fastStart: 'in-memory' }), target: new BufferTarget() });
  const src = new CanvasSource(c, { codec, bitrate: 5e6, keyFrameInterval: 1 });
  out.addVideoTrack(src, { frameRate: fps });
  await out.start();
  for (let f = 0; f < seconds * fps; f += 1) {
    (tall ? night : sunset)(g, w, h, f / fps);
    await src.add(f / fps, 1 / fps);
    if (f % 15 === 0) onProgress(f / seconds / fps);
  }
  await out.finalize();
  return new File([out.target.buffer], tall ? 'example night drive.mp4' : 'example sunset.mp4', { type: 'video/mp4' });
}

function sunset(g, w, h, t) {
  const sky = g.createLinearGradient(0, 0, 0, h);
  sky.addColorStop(0, '#1b1440'); sky.addColorStop(0.45, '#b5376b'); sky.addColorStop(0.62, '#ff9a3c'); sky.addColorStop(0.63, '#1a2a55'); sky.addColorStop(1, '#070b1c');
  g.fillStyle = sky; g.fillRect(0, 0, w, h);
  g.fillStyle = '#ffe08a'; g.beginPath(); g.arc(w * (0.35 + t * 0.02), h * 0.47, h * 0.13, 0, 7); g.fill();
  g.fillStyle = '#1a2a55'; g.fillRect(0, h * 0.63, w, 3);
  for (let i = 0; i < 26; i += 1) {
    const y = h * (0.65 + 0.35 * (i / 26) ** 1.5), len = w * (0.04 + 0.12 * (i / 26)), x = w * (0.35 + t * 0.02) + Math.sin(i * 2.1 + t * 2) * len;
    g.fillStyle = `rgba(255,190,110,${0.7 - i * 0.02})`; g.fillRect(x - len / 2, y, len, 3 + i * 0.25);
  }
  g.fillStyle = '#0a0a18';
  for (let i = 0; i < 5; i += 1) { const x = ((i * 0.27 + t * 0.045) % 1.3 - 0.15) * w, y = h * (0.2 + 0.05 * i), k = h * 0.02; const a = Math.sin(t * 7 + i) * k; g.beginPath(); g.moveTo(x - k * 2, y - a); g.quadraticCurveTo(x - k, y - k, x, y); g.quadraticCurveTo(x + k, y - k, x + k * 2, y - a); g.lineTo(x, y + k * 0.35); g.fill(); }
}

function night(g, w, h, t) {
  g.fillStyle = '#060714'; g.fillRect(0, 0, w, h);
  const hz = h * 0.45;
  for (let i = 0; i < 22; i += 1) { const x = i * w / 20 - 20, b = h * (0.06 + 0.16 * Math.abs(Math.sin(i * 12.9))); g.fillStyle = '#12163a'; g.fillRect(x, hz - b, w / 24, b); g.fillStyle = i % 3 ? '#ffcf6b' : '#5ef0da'; for (let k = 0; k < 5; k += 1) if (Math.sin(i * 7 + k * 3) > 0) g.fillRect(x + 6, hz - b + 10 + k * 22, 8, 8); }
  g.fillStyle = '#0d0d1c'; g.fillRect(0, hz, w, h - hz);
  for (let i = 0; i < 12; i += 1) {
    const z = 1 - ((i / 12 + t * 0.6) % 1), s = 1 / (z * 6 + 0.35), y = hz + (h - hz) * s * 0.42;
    g.fillStyle = '#f5f0d8'; g.fillRect(w / 2 - 7 * s, y, 14 * s, 46 * s);
    for (const side of [-1, 1]) { const x = w / 2 + side * w * 0.36 * s; g.fillStyle = side < 0 ? '#ff3d7f' : '#3dc8ff'; g.fillRect(x - 5 * s, y - 210 * s, 10 * s, 210 * s); g.beginPath(); g.arc(x, y - 210 * s, 18 * s, 0, 7); g.fill(); }
  }
}

/* 16 bars at 112 BPM that begin a little way in, so finding the beat has something to do. */
export async function exampleSong() {
  const bpm = 112, T = 60 / bpm, lead = 0.4, len = lead + 64 * T + 1, sr = 44100, ctx = new OfflineAudioContext(2, Math.ceil(len * sr), sr);
  const master = ctx.createGain(); master.gain.value = 0.7; master.connect(ctx.destination);
  const noise = ctx.createBuffer(1, sr, sr); { const d = noise.getChannelData(0); for (let i = 0; i < sr; i += 1) d[i] = Math.random() * 2 - 1; }
  const tone = (t, f, dur, type, vol, f2) => { const o = ctx.createOscillator(), g = ctx.createGain(); o.type = type; o.frequency.setValueAtTime(f, t); if (f2) o.frequency.exponentialRampToValueAtTime(f2, t + 0.09); g.gain.setValueAtTime(vol, t); g.gain.exponentialRampToValueAtTime(0.001, t + dur); o.connect(g).connect(master); o.start(t); o.stop(t + dur); };
  const hiss = (t, dur, hz, vol) => { const s = ctx.createBufferSource(), f = ctx.createBiquadFilter(), g = ctx.createGain(); s.buffer = noise; f.type = 'highpass'; f.frequency.value = hz; g.gain.setValueAtTime(vol, t); g.gain.exponentialRampToValueAtTime(0.001, t + dur); s.connect(f).connect(g).connect(master); s.start(t, Math.random() * 0.5, dur); };
  const roots = [55, 43.65, 65.41, 49];
  for (let k = 0; k < 64; k += 1) {
    const t = lead + k * T, bar = Math.floor(k / 4), root = roots[bar % 4];
    if (k % 4 === 0 || k % 4 === 2) tone(t, 150, 0.3, 'sine', 0.9, 45);
    if (k % 4 === 1 || k % 4 === 3) { hiss(t, 0.18, 1500, 0.5); tone(t, 190, 0.1, 'triangle', 0.4); }
    hiss(t, 0.05, 7000, 0.16); hiss(t + T / 2, 0.05, 7000, 0.22);
    if (k % 4 === 0) { tone(t, root, T * 1.8, 'sawtooth', 0.22); [2, 2.4, 3].forEach((m) => tone(t, root * 2 * m, T * 3.8, 'triangle', 0.09)); }
    if (k % 4 === 3) tone(t - T / 2, root, T * 0.6, 'sawtooth', 0.16);
    if (bar >= 4) tone(t + T / 2, root * [8, 9.6, 12, 9.6][k % 4], T * 0.45, 'square', 0.05);
  }
  return ctx.startRendering();
}

/* Sound as a file, so that the example song can be saved with a project like any other. */
export function wavFile(name, buffer) {
  const ch = buffer.numberOfChannels, n = buffer.length, v = new DataView(new ArrayBuffer(44 + n * ch * 2)), str = (at, s) => { for (let i = 0; i < s.length; i += 1) v.setUint8(at + i, s.charCodeAt(i)); };
  str(0, 'RIFF'); v.setUint32(4, 36 + n * ch * 2, true); str(8, 'WAVEfmt '); v.setUint32(16, 16, true); v.setUint16(20, 1, true); v.setUint16(22, ch, true);
  v.setUint32(24, buffer.sampleRate, true); v.setUint32(28, buffer.sampleRate * ch * 2, true); v.setUint16(32, ch * 2, true); v.setUint16(34, 16, true); str(36, 'data'); v.setUint32(40, n * ch * 2, true);
  for (let c = 0; c < ch; c += 1) { const d = buffer.getChannelData(c); for (let i = 0; i < n; i += 1) v.setInt16(44 + (i * ch + c) * 2, Math.max(-1, Math.min(1, d[i])) * 32767, true); }
  return new File([v.buffer], name, { type: 'audio/wav' });
}
