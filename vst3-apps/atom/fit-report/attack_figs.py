"""The attack: the first 50 ms of each hit, recorded vs ATom (round 1 and round 2). Adds to numbers.json.

    python attack_figs.py <fit runs folder>

Measures, for every hit: the rise time (10 % to 90 % of the envelope's first peak), the spectral centroid
in 5 ms frames over the first 50 ms, the spectral flatness of the first 20 ms (1 for noise, near 0 for a few
pure tones), and for the hardest hits how the (1,1) mode's frequency moves against the fundamental's.
"""
import json, os, sys
import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

FIT_DIR = sys.argv[1]
HERE = os.path.dirname(os.path.abspath(__file__))
FIG = os.path.join(HERE, "figs")
SR = 48000
VELS = [15 + 16 * h for h in range(8)]
C_REC, C_R1, C_R2 = "#1f4e79", "#b9a28f", "#c8501e"
plt.rcParams.update({"font.size": 9, "axes.titlesize": 9.5, "axes.labelsize": 9, "legend.fontsize": 7.5,
                     "savefig.dpi": 200, "axes.spines.top": False, "axes.spines.right": False})


def read_wav(p):
    b = open(p, "rb").read(); o = 12
    while o < len(b):
        cid, sz = b[o:o + 4], int.from_bytes(b[o + 4:o + 8], "little")
        if cid == b"data":
            return np.frombuffer(b[o + 8:o + 8 + sz], dtype=np.float32).astype(float)
        o += 8 + sz + (sz & 1)


def hits(run):
    x = read_wav(os.path.join(FIT_DIR, run, "ab.wav"))
    return [(x[int(4 * h * SR):int((4 * h + 2) * SR)], x[int((4 * h + 2) * SR):int((4 * h + 4) * SR)]) for h in range(8)]


def rise_ms(x):
    env = np.abs(x[:int(0.03 * SR)])
    k = 48                                     # 1 ms running max
    e = np.array([env[i:i + k].max() for i in range(0, len(env) - k)])
    pk = e.max()
    return (np.argmax(e >= 0.9 * pk) - np.argmax(e >= 0.1 * pk)) / SR * 1000


def centroid_track(x, frames=10, n=240):
    out = []
    for i in range(frames):
        seg = x[i * n:i * n + 1024] * np.hanning(1024)
        m = np.abs(np.fft.rfft(seg)) ** 2; f = np.fft.rfftfreq(1024, 1 / SR)
        sel = (f > 40) & (f < 16000)
        out.append(float((m[sel] * f[sel]).sum() / (m[sel].sum() + 1e-30)))
    return np.array(out)


def flatness(x, a=0.0, b=0.02, lo=200, hi=8000):
    seg = x[int(a * SR):int(b * SR)]; seg = seg * np.hanning(len(seg))
    m = np.abs(np.fft.rfft(seg, 4096)) ** 2; f = np.fft.rfftfreq(4096, 1 / SR)
    v = m[(f > lo) & (f < hi)] + 1e-30
    return float(np.exp(np.mean(np.log(v))) / np.mean(v))


def peak_hz(x, s, f_lo, f_hi, n=2400, nf=1 << 16):
    seg = x[s:s + n] * np.hanning(n)
    m = np.abs(np.fft.rfft(seg, nf)); f = np.fft.rfftfreq(nf, 1 / SR)
    i0, i1 = np.searchsorted(f, f_lo), np.searchsorted(f, f_hi)
    k = i0 + int(np.argmax(m[i0:i1]))
    a, b_, c = np.log(m[k - 1] + 1e-30), np.log(m[k] + 1e-30), np.log(m[k + 1] + 1e-30)
    return (k + 0.5 * (a - c) / (a - 2 * b_ + c)) * SR / nf


NUM = json.load(open(os.path.join(HERE, "numbers.json")))
NUM.setdefault("attack", {})
TOMS = [("TOM 1", "f1", "g1"), ("TOM 2", "f2", "g2"), ("TOM 3", "f3", "g3")]

fig, ax = plt.subplots(2, 3, figsize=(7.2, 4.6))
for ti, (name, r1, r2) in enumerate(TOMS):
    H1, H2 = hits(r1), hits(r2)
    A = {"rise_rec": [], "rise_r1": [], "rise_r2": [], "flat_rec": [], "flat_r1": [], "flat_r2": []}
    for h in range(8):
        rec, a1 = H1[h]; _, a2 = H2[h]
        A["rise_rec"].append(round(rise_ms(rec), 2)); A["rise_r1"].append(round(rise_ms(a1), 2)); A["rise_r2"].append(round(rise_ms(a2), 2))
        A["flat_rec"].append(round(flatness(rec), 4)); A["flat_r1"].append(round(flatness(a1), 4)); A["flat_r2"].append(round(flatness(a2), 4))
    t = np.arange(10) * 5
    for h, ls in [(1, ":"), (7, "-")]:
        rec, a1 = H1[h]; _, a2 = H2[h]
        lab = "fff" if h == 7 else "pp"
        ax[0, ti].plot(t, centroid_track(rec), ls, color=C_REC, label="recorded " + lab)
        ax[0, ti].plot(t, centroid_track(a1), ls, color=C_R1, label="round 1 " + lab)
        ax[0, ti].plot(t, centroid_track(a2), ls, color=C_R2, label="round 2 " + lab)
    ax[0, ti].set(xlabel="time after the hit (ms)", title=f"{name}: spectral centroid")
    ax[1, ti].plot(VELS, A["flat_rec"], "s-", color=C_REC, ms=3, label="recorded")
    ax[1, ti].plot(VELS, A["flat_r1"], "o--", color=C_R1, ms=3, label="round 1")
    ax[1, ti].plot(VELS, A["flat_r2"], "o-", color=C_R2, ms=3, label="round 2")
    ax[1, ti].set(xlabel="MIDI velocity", title=f"{name}: noisiness, first 20 ms", yscale="log")
    #  per-mode bend: the (1,1) mode's frequency over the fundamental's, hardest hit
    f0 = NUM["toms"][name]["f_settled"]; r11 = 1.0 + 0.5933 * 0.92
    rec, a1 = H1[7]; _, a2 = H2[7]
    tb = [0.02, 0.05, 0.1, 0.2, 0.4]
    def ratio(x):
        return [round(peak_hz(x, int(tt * SR), f0 * r11 * 0.9, f0 * r11 * 1.2) / peak_hz(x, int(tt * SR), f0 * 0.9, f0 * 1.35), 4) for tt in tb]
    A["ratio_t"] = tb; A["ratio_rec"] = ratio(rec); A["ratio_r2"] = ratio(a2)
    NUM["attack"][name] = A
ax[0, 0].set_ylabel("centroid (Hz)"); ax[1, 0].set_ylabel("spectral flatness")
ax[0, 0].legend(frameon=False, fontsize=6.5); ax[1, 0].legend(frameon=False, fontsize=6.5)
fig.tight_layout(); fig.savefig(os.path.join(FIG, "fig_attack.png")); plt.close(fig)

#  the first 30 ms, hardest hit, as waveforms
fig, ax = plt.subplots(3, 1, figsize=(7.2, 4.4), sharex=True)
for ti, (name, r1, r2) in enumerate(TOMS):
    rec, a1 = hits(r1)[7]; _, a2 = hits(r2)[7]
    n = int(0.03 * SR); t = np.arange(n) / SR * 1000
    g = np.abs(rec[:n]).max()
    ax[ti].plot(t, rec[:n] / g, color=C_REC, lw=0.7, label="recorded")
    ax[ti].plot(t, a2[:n] / np.abs(a2[:n]).max() - 2.2, color=C_R2, lw=0.7, label="ATom, round 2")
    ax[ti].set(yticks=[], title=f"{name}, hardest hit: the first 30 ms (ATom below; each scaled to its own peak)")
ax[0].legend(frameon=False, loc="upper right"); ax[2].set_xlabel("time after the hit (ms)")
fig.tight_layout(); fig.savefig(os.path.join(FIG, "fig_attack_wave.png")); plt.close(fig)

json.dump(NUM, open(os.path.join(HERE, "numbers.json"), "w"), indent=1)
for name in NUM["attack"]:
    A = NUM["attack"][name]
    print(name, "rise rec/r1/r2 fff", A["rise_rec"][7], A["rise_r1"][7], A["rise_r2"][7],
          " flat rec/r1/r2 fff", A["flat_rec"][7], A["flat_r1"][7], A["flat_r2"][7], " ratio rec", A["ratio_rec"], "r2", A["ratio_r2"])
