"""Spectrogram of a 24-bit stereo WAV as a PNG (numpy only), log frequency 30 Hz..20 kHz, 80 dB range.
usage: python spectro.py in.wav out.png [t0 t1]"""
import sys, struct, zlib, numpy as np

def read_wav(p):
    b = open(p, 'rb').read()
    i = 12; fmt = None; data = None
    while i < len(b):
        cid = b[i:i+4]; sz = struct.unpack('<I', b[i+4:i+8])[0]
        if cid == b'fmt ': fmt = struct.unpack('<HHIIHH', b[i+8:i+24])
        if cid == b'data': data = b[i+8:i+8+sz]
        i += 8 + sz + (sz & 1)
    ch, fs, bits = fmt[1], fmt[2], fmt[5]
    a = np.frombuffer(data, dtype=np.uint8).reshape(-1, 3).astype(np.int32)
    v = a[:, 0] | (a[:, 1] << 8) | (a[:, 2] << 16)
    v = np.where(v >= 1 << 23, v - (1 << 24), v) / 8388608.0
    return v.reshape(-1, ch), fs

def png(path, img):
    h, w, _ = img.shape
    raw = b''.join(b'\x00' + img[y].astype(np.uint8).tobytes() for y in range(h))
    def chunk(t, d): return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d) & 0xffffffff)
    open(path, 'wb').write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0))
                           + chunk(b'IDAT', zlib.compress(raw, 6)) + chunk(b'IEND', b''))

x, fs = read_wav(sys.argv[1])
m = x.mean(axis=1)
if len(sys.argv) > 4: m = m[int(float(sys.argv[3]) * fs):int(float(sys.argv[4]) * fs)]
N = 8192; hop = 256; win = np.hanning(N)
frames = [m[i:i+N] * win for i in range(0, len(m) - N, hop)]
S = np.abs(np.fft.rfft(np.array(frames), axis=1)) + 1e-12
db = 20 * np.log10(S / S.max())
H = 500
freqs = np.fft.rfftfreq(N, 1 / fs)
fl = np.geomspace(30, 20000, H)
idx = np.clip(np.searchsorted(freqs, fl), 0, len(freqs) - 1)
img = db[:, idx].T[::-1]                       # rows: high freq at top
v = np.clip((img + 80) / 80, 0, 1)
rgb = np.stack([np.clip(3 * v - 1.5, 0, 1), np.clip(3 * v - 0.6, 0, 1) * (v < 0.95) + (v >= 0.95), np.clip(2 * v, 0, 1) * (1 - v) * 2], -1)
rgb = (rgb * 255).astype(np.uint8)
for f in (100, 1000, 10000):                   # grid lines at 100 Hz, 1 kHz, 10 kHz
    r = H - 1 - np.searchsorted(fl, f); rgb[r, :, :] = 90
png(sys.argv[2], rgb)
print('%s: %d frames, centroid %.0f Hz' % (sys.argv[1], len(frames), (S.mean(0) * freqs).sum() / S.mean(0).sum()))
