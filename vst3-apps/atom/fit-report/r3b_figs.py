"""Round 3b (DRUMS-BUGLIST 10e, 10f): the hit's noise against velocity, and the (1,1) overtone against the note over
time, recorded vs round 3 (h runs) vs round 3b (i runs). Adds 'r3b' to numbers.json, writes figs/fig_r3b.png.

    python r3b_figs.py <fit runs folder>
"""
import json, os, sys
import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

FIT_DIR = sys.argv[1]
HERE = os.path.dirname(os.path.abspath(__file__))
SR = 48000
VELS = [15 + 16 * h for h in range(8)]
C_REC, C_R3, C_R3B = "#1f4e79", "#3e8e7e", "#c8501e"
WIN = [(0.05, 0.15), (0.15, 0.35), (0.35, 0.7), (0.7, 1.3)]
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


def bright(x):
    """5-20 kHz against 1-5 kHz in the first 10 ms (dB), as atfit measures it"""
    seg = x[:480] * np.hanning(480)
    m = np.abs(np.fft.rfft(seg, 4096)) ** 2; f = np.fft.rfftfreq(4096, 1 / SR)
    return float(10 * np.log10(m[(f >= 5000) & (f < 20000)].sum() / m[(f >= 1000) & (f < 5000)].sum()))


def ot(x, a, b):
    """the (1,1) mode against the note in [a, b) s, the note found in the window itself (it glides)"""
    seg = x[int(a * SR):int(b * SR)] * np.hanning(int((b - a) * SR))
    m = 20 * np.log10(np.abs(np.fft.rfft(seg, 1 << 15)) + 1e-12); f = np.fft.rfftfreq(1 << 15, 1 / SR)
    s0 = (f >= 40) & (f < 420); i0 = np.nonzero(s0)[0][np.argmax(m[s0])]; fn = f[i0]
    s1 = (f >= fn * 1.45) & (f < fn * 1.85)
    return float(max(-45.0, m[s1].max() - m[i0]))


NUM = json.load(open(os.path.join(HERE, "numbers.json")))
R = {}
fig, ax = plt.subplots(2, 3, figsize=(7.2, 4.8))
for ti, t in enumerate((1, 2, 3)):
    H3, H3b = hits(f"h{t}"), hits(f"i{t}")
    d = {"bright_rec": [], "bright_r3": [], "bright_r3b": [], "ot_rec": [], "ot_r3": [], "ot_r3b": []}
    for h in range(8):
        rec, a3 = H3[h]; _, a3b = H3b[h]
        d["bright_rec"].append(round(bright(rec), 1)); d["bright_r3"].append(round(bright(a3), 1)); d["bright_r3b"].append(round(bright(a3b), 1))
    for h in (7,):
        rec, a3 = H3[h]; _, a3b = H3b[h]
        d["ot_rec"] = [round(ot(rec, a, b), 1) for a, b in WIN]
        d["ot_r3"] = [round(ot(a3, a, b), 1) for a, b in WIN]
        d["ot_r3b"] = [round(ot(a3b, a, b), 1) for a, b in WIN]
    #  the mean over the eight hits of each window, too (one hit is noisy)
    for k, idx in (("ot_rec_mean", 0), ("ot_r3_mean", 1), ("ot_r3b_mean", 2)):
        d[k] = [round(float(np.mean([ot((H3[h][0], H3[h][1], H3b[h][1])[idx], a, b) for h in range(8)])), 1) for a, b in WIN]
    R[f"TOM {t}"] = d
    ax[0, ti].plot(VELS, d["bright_rec"], "s-", color=C_REC, ms=3, label="recorded")
    ax[0, ti].plot(VELS, d["bright_r3"], "o--", color=C_R3, ms=3, label="round 3")
    ax[0, ti].plot(VELS, d["bright_r3b"], "o-", color=C_R3B, ms=3, label="round 3b")
    ax[0, ti].set(xlabel="MIDI velocity", title=f"TOM {t}: the hit's noise")
    mid = [1000 * (a + b) / 2 for a, b in WIN]
    ax[1, ti].plot(mid, d["ot_rec_mean"], "s-", color=C_REC, ms=3, label="recorded")
    ax[1, ti].plot(mid, d["ot_r3_mean"], "o--", color=C_R3, ms=3, label="round 3")
    ax[1, ti].plot(mid, d["ot_r3b_mean"], "o-", color=C_R3B, ms=3, label="round 3b")
    ax[1, ti].set(xscale="log", xlabel="time after the hit (ms)", title=f"TOM {t}: (1,1) vs the note")
ax[0, 0].set_ylabel("5-20 kHz vs 1-5 kHz (dB)"); ax[1, 0].set_ylabel("level (dB), mean of 8 hits")
ax[0, 0].legend(frameon=False, fontsize=6.5); ax[1, 2].legend(frameon=False, fontsize=6.5, loc="lower left")
fig.tight_layout(); fig.savefig(os.path.join(HERE, "figs", "fig_r3b.png")); plt.close(fig)
NUM["r3b"] = R
json.dump(NUM, open(os.path.join(HERE, "numbers.json"), "w"), indent=1)
for k, v in R.items():
    print(k, "bright rec", v["bright_rec"], "\n      r3 ", v["bright_r3"], "\n      r3b", v["bright_r3b"],
          "\n  ot mean rec", v["ot_rec_mean"], "r3", v["ot_r3_mean"], "r3b", v["ot_r3b_mean"])
