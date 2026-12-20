"""Match EQ trial (Peter, GODAW entry 816): learn an EQ from the HARDEST hit only - the recorded spectrum over the
synth's, both smoothed to 1/3 octave (enough to ignore where single resonances sit), clamped to +-15 dB - apply it to
the synth's loudest hits as a linear-phase FIR, and write: for each hit, recorded, synth, synth + match EQ.

python matcheq.py <ab.wav> <out.wav> <plot.png> [hits=8] [show=5] [frac=1/3]
ab.wav from a fitter: hit h recorded at segment 2h, synth at 2h+1 (already level-matched by the fitter).
"""
import sys, struct, numpy as np, matplotlib
matplotlib.use('Agg'); import matplotlib.pyplot as plt
from scipy.signal import fftconvolve

def readwav(p):
    b = open(p, 'rb').read(); pos = 12; fmt = data = None
    while pos < len(b) - 8:
        cid = b[pos:pos+4]; sz = struct.unpack('<I', b[pos+4:pos+8])[0]
        if cid == b'fmt ': fmt = b[pos+8:pos+8+sz]
        if cid == b'data': data = b[pos+8:pos+8+sz]; break
        pos += 8 + sz + (sz & 1)
    tag, ch, sr = struct.unpack('<HHI', fmt[:8]); bits = struct.unpack('<H', fmt[14:16])[0]
    if bits == 32 and tag == 3: x = np.frombuffer(data, '<f4')
    elif bits == 32: x = np.frombuffer(data, '<i4') / 2**31
    else: x = np.frombuffer(data, '<i2') / 32768
    return x[::ch].astype(np.float64), sr

def writewav(p, x, sr):
    y = np.clip(x, -1, 1); y = (y * 32767).astype('<i2'); st = np.repeat(y, 2)
    d = st.tobytes()
    with open(p, 'wb') as f:
        f.write(b'RIFF' + struct.pack('<I', 36 + len(d)) + b'WAVEfmt ' + struct.pack('<IHHIIHH', 16, 1, 2, sr, sr * 4, 4, 16) + b'data' + struct.pack('<I', len(d)) + d)

def onset(s):
    pk = np.max(np.abs(s)); return int(np.argmax(np.abs(s) > 0.1 * pk))

NF = 16384
def power(s, sr, T=2.0):
    on = onset(s); P = np.zeros(NF // 2 + 1); w = np.hanning(NF); n = 0
    for st in range(on, min(len(s), on + int(T * sr)) - NF, NF // 4):
        P += np.abs(np.fft.rfft(s[st:st+NF] * w)) ** 2; n += 1
    return P / max(1, n)

def smooth(P, f, frac):
    o = np.empty_like(P)
    for i in range(len(P)):
        if f[i] <= 0: o[i] = P[i]; continue
        lo, hi = np.searchsorted(f, f[i] * 2**(-frac/2)), np.searchsorted(f, f[i] * 2**(frac/2)) + 1
        o[i] = P[lo:hi].mean()
    return o

ab, outw, plot = sys.argv[1:4]
N = int(sys.argv[4]) if len(sys.argv) > 4 else 8
show = int(sys.argv[5]) if len(sys.argv) > 5 else 5
frac = eval(sys.argv[6]) if len(sys.argv) > 6 else 1/3
x, sr = readwav(ab); seg = len(x) // (2 * N)
rec = [x[2*h*seg:(2*h+1)*seg] for h in range(N)]; syn = [x[(2*h+1)*seg:(2*h+2)*seg] for h in range(N)]
f = np.fft.rfftfreq(NF, 1 / sr)

# learn from the hardest hit (the last: hits run soft to hard)
R, S = smooth(power(rec[-1], sr), f, frac), smooth(power(syn[-1], sr), f, frac)
gdb = 10 * np.log10((R + 1e-30) / (S + 1e-30))
band = (f >= 60) & (f <= 18000)
gdb[f < 60] = gdb[band][0]; gdb[f > 18000] = gdb[band][-1]
gdb = np.clip(gdb, -15, 15)
# linear-phase FIR from the magnitude
H = 10 ** (gdb / 20); h = np.fft.irfft(H, NF); h = np.roll(h, NF // 2) * np.hanning(NF)

def meq(s): return fftconvolve(s, h)[NF // 2: NF // 2 + len(s)]

gap = np.zeros(int(0.4 * sr)); parts = []; L = int(min(seg, 5.0 * sr))
hits = list(range(N - show, N))
for k in hits:
    for s in (rec[k], syn[k], meq(syn[k])):
        on = onset(s); parts += [s[max(0, on - int(0.02 * sr)): max(0, on - int(0.02 * sr)) + L], gap]
y = np.concatenate(parts); y *= 0.89 / np.max(np.abs(y)); writewav(outw, y, sr)

# plot: the EQ, and the spectra of the hardest hit and of the softest shown (not learned from)
fig, axs = plt.subplots(3, 1, figsize=(11, 10))
axs[0].semilogx(f[1:], gdb[1:], color='#444'); axs[0].axhline(0, color='#bbb', lw=0.8)
axs[0].set_title('the match EQ, learned from the hardest hit (1/%d octave, +-15 dB)' % round(1 / frac), loc='left', fontsize=10); axs[0].set_ylabel('dB')
for ax, k, name in ((axs[1], N - 1, 'the hardest hit (learned from)'), (axs[2], N - show, 'hit %d of %d (not learned from)' % (N - show + 1, N))):
    Pr, Ps, Pm = (10 * np.log10(smooth(power(s, sr), f, 1/12) + 1e-30) for s in (rec[k], syn[k], meq(syn[k])))
    top = max(Pr[f > 100].max(), Ps[f > 100].max())
    ax.semilogx(f[1:], Pr[1:] - top, color='#1f4e9c', lw=1.3, label='recorded')
    ax.semilogx(f[1:], Ps[1:] - top, color='#d1495b', lw=1.1, label='Hats Off')
    ax.semilogx(f[1:], Pm[1:] - top, color='#2a9d5c', lw=1.1, label='Hats Off + match EQ')
    ax.set_ylim(-70, 5); ax.set_ylabel('dB'); ax.legend(loc='lower left', frameon=False, fontsize=9)
    ax.set_title(name + ': average spectrum, first 2 s', loc='left', fontsize=10)
for ax in axs:
    ax.set_xlim(60, 20000); ax.grid(True, which='both', color='#e6e6e6', lw=0.6)
    ax.set_xticks([100, 200, 500, 1000, 2000, 4000, 8000, 16000]); ax.set_xticklabels(['100', '200', '500', '1k', '2k', '4k', '8k', '16k'])
fig.tight_layout(); fig.savefig(plot, dpi=110)
print('hits', [k + 1 for k in hits], 'EQ range %.1f..%.1f dB' % (gdb[band].min(), gdb[band].max()))
