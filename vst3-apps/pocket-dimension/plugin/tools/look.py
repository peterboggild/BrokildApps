"""Spectrograms and the measured toy signs of section 0 for every sound.
   python tools/look.py <folder with pdrender.exe> <out folder> [index ...]"""
import subprocess, sys, os, wave, numpy as np
import matplotlib; matplotlib.use("Agg"); import matplotlib.pyplot as plt
from scipy.signal import stft, butter, sosfiltfilt, hilbert
exe, out = sys.argv[1], sys.argv[2]; os.makedirs(out, exist_ok=True); only = [int(x) for x in sys.argv[3:]]
run = [exe + "/pdrender.exe"]
names = [l.split(";")[1] for l in subprocess.run(run + ["levels"], capture_output=True, text=True).stdout.splitlines() if l.count(";") == 3]
def read(f):
    w = wave.open(f); b = np.frombuffer(w.readframes(w.getnframes()), np.uint8).reshape(-1, 3)
    x = (b[:, 0].astype(np.int32) << 8 | b[:, 1].astype(np.int32) << 16 | b[:, 2].astype(np.int32) << 24) >> 8
    return x.reshape(-1, w.getnchannels()) / 8388608.0
def bands(x, sr=48000, hop=480, n=2048):
    f, t, Z = stft(x, sr, nperseg=n, noverlap=n - hop); P = np.abs(Z) ** 2; e = 2 ** np.arange(np.log2(90), np.log2(16000), 1 / 6)
    return t, np.array([P[(f >= a) & (f < b)].sum(0) if ((f >= a) & (f < b)).any() else P[np.argmin(abs(f - a))] for a, b in zip(e[:-1], e[1:])]) + 1e-14, e
print("%-16s %7s %7s %7s %7s %7s %7s %7s" % ("", "chg100", "chgmin", "moving", "vib4-8", "corrLR", "flat", "lines"))
for i, nm in enumerate(names):
    if only and i not in only: continue
    f = os.path.join(out, "%02d.wav" % (i + 1)); subprocess.run(run + ["one", str(i), f.replace("\\", "/"), "elev=0 slev=0"], capture_output=True)
    fw = f.replace(".wav", "w.wav"); subprocess.run(run + ["one", str(i), fw.replace("\\", "/")], capture_output=True)
    d, x = read(f), read(fw); m = d.mean(1); t, B, e = bands(m); en = B.sum(0); act = np.where(en > en.max() * 1e-3)[0]; a, b = act[0], act[-1]
    Bd = 10 * np.log10(B[:, a:b + 1] / en[a:b + 1] + 1e-5); step = 10
    seg = [Bd[:, k:k + step].mean(1) for k in range(0, max(step, Bd.shape[1] - step + 1), step)]
    ch = [np.abs(p - q)[np.maximum(p, q) > -30].mean() for p, q in zip(seg[:-1], seg[1:])] or [0]
    top = Bd.mean(1) > -32; mov = np.mean(Bd[top].std(1) > 3) if top.any() else 0
    # steady vibrato: a peak at 4-8 Hz in the movement of the spectral centre, against 1-20 Hz around it
    fc = np.log2(np.sqrt(e[:-1] * e[1:])); cen = (Bd.clip(-40) + 40).T @ fc / (Bd.clip(-40) + 40).sum(0); cen = cen - np.convolve(np.pad(cen, 25, "edge"), np.ones(51) / 51, "valid")[:len(cen)]
    if len(cen) > 80: S = np.abs(np.fft.rfft(cen * np.hanning(len(cen)), 4096)) ** 2; ff = np.fft.rfftfreq(4096, 0.01); g = (ff > 4) & (ff < 8); r = (ff > 1) & (ff < 20); vib = S[g].max() / S[r].sum() * (len(cen) / 100) * 40.96 / 4
    else: vib = 0
    c = np.corrcoef(d[:, 0], d[:, 1])[0, 1]; W = np.abs(np.fft.rfft(m * 1.0)) ** 2 + 1e-12; fr = np.fft.rfftfreq(len(m), 1 / 48000); q = (fr > 150) & (fr < 12000)
    flat = np.exp(np.log(W[q]).mean()) / W[q].mean()
    print("%-16s %7.1f %7.1f %7.2f %7.2f %7.2f %7.4f" % (nm, np.mean(ch), np.min(ch), mov, vib, c, flat))
    fig, ax = plt.subplots(3, 1, figsize=(13, 10), height_ratios=[5, 1, 4]); y = x.mean(1)
    for k, sig, tt in ((0, m, nm + " - dry"), (2, y, "with echo and room")):
        n = 4096 if len(m) > 48000 * 1.7 else 2048; ff, t2, Z = stft(sig, 48000, nperseg=n, noverlap=n - max(64, len(sig) // 1400)); D = 20 * np.log10(np.abs(Z) + 1e-7); mx = D.max()
        ax[k].pcolormesh(t2, ff, D, vmin=mx - 72, vmax=mx, cmap="magma", rasterized=True); ax[k].set_yscale("log"); ax[k].set_ylim(60, 18000); ax[k].set_title(tt, fontsize=10)
    ax[1].plot(np.arange(len(m)) / 48000, d, lw=.4); ax[1].set_xlim(0, len(m) / 48000); plt.tight_layout(); plt.savefig(os.path.join(out, "%02d.png" % (i + 1)), dpi=62); plt.close()
