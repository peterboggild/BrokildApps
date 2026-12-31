"""spectro.py in.wav out.png [t0 t1]  -  waveform and log-frequency spectrogram of a WAV, for looking at a sound.
   spectro.py --sheet out.png a.wav b.wav ...   several small spectrograms on one sheet."""
import sys, wave
import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from scipy import signal


def load(path):
    w = wave.open(path, "rb")
    sr, n, ch = w.getframerate(), w.getnframes(), w.getnchannels()
    x = np.frombuffer(w.readframes(n), dtype=np.int16).astype(np.float64) / 32768.0
    x = x.reshape(-1, ch)
    return sr, x


def spec(ax, sr, m, title=None, fmax=20000):
    f, t, S = signal.spectrogram(m, sr, window="blackmanharris", nperseg=4096, noverlap=4096 - 256, mode="magnitude")
    S = 20 * np.log10(S * 2.8 + 1e-9)
    top = S.max()
    ax.pcolormesh(t, f[1:], S[1:], vmin=top - 90, vmax=top, cmap="magma", shading="auto", rasterized=True)
    ax.set_yscale("log")
    ax.set_ylim(25, fmax)
    if title:
        ax.set_title(title, fontsize=8)


def main():
    a = sys.argv[1:]
    if a[0] == "--sheet":
        out, files = a[1], a[2:]
        cols = 4
        rows = (len(files) + cols - 1) // cols
        fig, axs = plt.subplots(rows, cols, figsize=(cols * 4.2, rows * 2.6), squeeze=False)
        for i, p in enumerate(files):
            sr, x = load(p)
            spec(axs[i // cols][i % cols], sr, x.mean(axis=1), p.replace("\\", "/").split("/")[-1])
        for j in range(len(files), rows * cols):
            axs[j // cols][j % cols].axis("off")
        fig.tight_layout()
        fig.savefig(out, dpi=80)
        return
    sr, x = load(a[0])
    if len(a) >= 4:
        x = x[int(float(a[2]) * sr):int(float(a[3]) * sr)]
    m = x.mean(axis=1)
    fig, axs = plt.subplots(2, 1, figsize=(13, 7.5), gridspec_kw={"height_ratios": [1, 3]})
    tt = np.arange(len(m)) / sr
    axs[0].plot(tt, x[:, 0], lw=0.4, color="#2a78d6")
    axs[0].plot(tt, x[:, 1], lw=0.4, color="#d6542a", alpha=0.6)
    axs[0].set_xlim(0, tt[-1]); axs[0].set_ylim(-1.02, 1.02); axs[0].grid(alpha=0.3)
    spec(axs[1], sr, m)
    axs[1].set_xlim(0, tt[-1])
    fig.tight_layout()
    fig.savefig(a[1], dpi=75)


main()
