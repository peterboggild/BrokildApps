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
C_REC, C_R1, C_R2, C_R3 = "#1f4e79", "#b9a28f", "#c8501e", "#3e8e7e"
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


def hi_peak_ms(x):
    """when the band above 1 kHz peaks, ms after the onset (0.25 ms bins; the round-3 contact time)"""
    m = np.abs(np.fft.rfft(x[:int(0.05 * SR)]))
    f = np.fft.rfftfreq(int(0.05 * SR), 1 / SR)
    spec = np.fft.rfft(x[:int(0.05 * SR)]); spec[f < 1000] = 0
    y = np.fft.irfft(spec, int(0.05 * SR))
    e = np.array([np.mean(y[i * 12:i * 12 + 12] ** 2) for i in range(80)])
    return (int(np.argmax(e)) + 0.5) * 0.25


def peak_hz(x, s, f_lo, f_hi, n=2400, nf=1 << 16):
    seg = x[s:s + n] * np.hanning(n)
    m = np.abs(np.fft.rfft(seg, nf)); f = np.fft.rfftfreq(nf, 1 / SR)
    i0, i1 = np.searchsorted(f, f_lo), np.searchsorted(f, f_hi)
    k = i0 + int(np.argmax(m[i0:i1]))
    a, b_, c = np.log(m[k - 1] + 1e-30), np.log(m[k] + 1e-30), np.log(m[k + 1] + 1e-30)
    return (k + 0.5 * (a - c) / (a - 2 * b_ + c)) * SR / nf


NUM = json.load(open(os.path.join(HERE, "numbers.json")))
NUM.setdefault("attack", {})
TOMS = [("TOM 1", "f1", "g1", "h1"), ("TOM 2", "f2", "g2", "h2"), ("TOM 3", "f3", "g3", "h3")]

fig, ax = plt.subplots(2, 3, figsize=(7.2, 4.6))
for ti, (name, r1, r2, r3) in enumerate(TOMS):
    H1, H2, H3 = hits(r1), hits(r2), hits(r3)
    A = {k: [] for k in ("rise_rec", "rise_r1", "rise_r2", "rise_r3", "flat_rec", "flat_r1", "flat_r2", "flat_r3", "hipk_rec", "hipk_r2", "hipk_r3")}
    for h in range(8):
        rec, a1 = H1[h]; _, a2 = H2[h]; _, a3 = H3[h]
        for k, y in (("rec", rec), ("r1", a1), ("r2", a2), ("r3", a3)):
            A["rise_" + k].append(round(rise_ms(y), 2)); A["flat_" + k].append(round(flatness(y), 4))
        for k, y in (("rec", rec), ("r2", a2), ("r3", a3)):
            A["hipk_" + k].append(round(hi_peak_ms(y), 2))
    t = np.arange(10) * 5
    for h, ls in [(1, ":"), (7, "-")]:
        rec, a1 = H1[h]; _, a2 = H2[h]; _, a3 = H3[h]
        lab = "fff" if h == 7 else "pp"
        ax[0, ti].plot(t, centroid_track(rec), ls, color=C_REC, label="recorded " + lab)
        ax[0, ti].plot(t, centroid_track(a2), ls, color=C_R2, label="round 2 " + lab)
        ax[0, ti].plot(t, centroid_track(a3), ls, color=C_R3, label="round 3 " + lab)
    ax[0, ti].set(xlabel="time after the hit (ms)", title=f"{name}: spectral centroid")
    ax[1, ti].plot(VELS, A["flat_rec"], "s-", color=C_REC, ms=3, label="recorded")
    ax[1, ti].plot(VELS, A["flat_r1"], "o--", color=C_R1, ms=3, label="round 1")
    ax[1, ti].plot(VELS, A["flat_r2"], "o-", color=C_R2, ms=3, label="round 2")
    ax[1, ti].plot(VELS, A["flat_r3"], "o-", color=C_R3, ms=3, label="round 3")
    ax[1, ti].set(xlabel="MIDI velocity", title=f"{name}: noisiness, first 20 ms", yscale="log")
    #  per-mode bend: the (1,1) mode's frequency over the fundamental's, hardest hit
    f0 = NUM["toms"][name]["f_settled"]; r11 = 1.0 + 0.5933 * 0.92
    rec, a1 = H1[7]; _, a2 = H2[7]; _, a3 = H3[7]
    tb = [0.02, 0.05, 0.1, 0.2, 0.4]
    def ratio(x):
        return [round(peak_hz(x, int(tt * SR), f0 * r11 * 0.9, f0 * r11 * 1.2) / peak_hz(x, int(tt * SR), f0 * 0.9, f0 * 1.35), 4) for tt in tb]
    A["ratio_t"] = tb; A["ratio_rec"] = ratio(rec); A["ratio_r2"] = ratio(a2); A["ratio_r3"] = ratio(a3)
    #  round 3's questions, measured on the recording: is the early 1-4 kHz lines or noise (its flatness, and
    #  whether its fine structure repeats between the two hardest hits), and does energy move into the (1,1)
    #  mode on harder hits (its level against the note's at 20 ms, by hit)
    def band14(y, a=0.003, b=0.023):
        seg = y[int(a * SR):int(b * SR)] * np.hanning(int((b - a) * SR))
        m = np.abs(np.fft.rfft(seg, 1 << 15)) ** 2; ff = np.fft.rfftfreq(1 << 15, 1 / SR)
        return m[(ff > 1000) & (ff < 4000)]
    v6, v7 = 10 * np.log10(band14(H1[6][0]) + 1e-30), 10 * np.log10(band14(H1[7][0]) + 1e-30)
    det = lambda v: v - np.convolve(v, np.ones(31) / 31, "same")
    lin = band14(H1[7][0])
    A["flat14_rec"] = round(float(np.exp(np.mean(np.log(lin + 1e-30))) / np.mean(lin)), 3)
    A["detail_corr"] = round(float(np.corrcoef(det(v6), det(v7))[0, 1]), 2)
    f0 = NUM["toms"][name]["f_settled"]
    m11 = []
    for h in range(8):
        y = H1[h][0]
        a_ = peak_hz(y, int(0.02 * SR), f0 * 0.93, f0 * 1.4)
        seg = y[int(0.02 * SR):int(0.02 * SR) + 2400] * np.hanning(2400)
        m = np.abs(np.fft.rfft(seg, 1 << 16)); ff = np.fft.rfftfreq(1 << 16, 1 / SR)
        l0 = m[(ff > a_ * 0.97) & (ff < a_ * 1.03)].max()
        #  against the note's pitch at that moment: a hard hit is up to half an octave high at 20 ms, and
        #  the overtone bends further still (1.48-1.9 x the note covers it on every hit)
        l1 = m[(ff > a_ * 1.48) & (ff < a_ * 1.9)].max()
        m11.append(round(float(20 * np.log10(l1 / l0)), 1))
    A["m11_rel_20ms_rec"] = m11
    NUM["attack"][name] = A
ax[0, 0].set_ylabel("centroid (Hz)"); ax[1, 0].set_ylabel("spectral flatness")
ax[0, 0].legend(frameon=False, fontsize=6.5); ax[1, 0].legend(frameon=False, fontsize=6.5)
fig.tight_layout(); fig.savefig(os.path.join(FIG, "fig_attack.png")); plt.close(fig)

#  the first 30 ms, hardest hit, as waveforms
fig, ax = plt.subplots(3, 1, figsize=(7.2, 6.0), sharex=True)
for ti, (name, r1, r2, r3) in enumerate(TOMS):
    rec, a1 = hits(r1)[7]; _, a2 = hits(r2)[7]; _, a3 = hits(r3)[7]
    n = int(0.03 * SR); t = np.arange(n) / SR * 1000
    g = np.abs(rec[:n]).max()
    ax[ti].plot(t, rec[:n] / g, color=C_REC, lw=0.7, label="recorded")
    ax[ti].plot(t, a2[:n] / np.abs(a2[:n]).max() - 2.2, color=C_R2, lw=0.7, label="ATom, round 2")
    ax[ti].plot(t, a3[:n] / np.abs(a3[:n]).max() - 4.4, color=C_R3, lw=0.7, label="ATom, round 3")
    ax[ti].set(yticks=[], title=f"{name}, hardest hit: the first 30 ms (each scaled to its own peak)")
ax[0].legend(frameon=False, loc="upper right"); ax[2].set_xlabel("time after the hit (ms)")
fig.tight_layout(); fig.savefig(os.path.join(FIG, "fig_attack_wave.png")); plt.close(fig)

rn = np.random.default_rng(1).standard_normal(int(0.02 * SR)) * np.hanning(int(0.02 * SR))
mw = np.abs(np.fft.rfft(rn, 1 << 15)) ** 2; fw = np.fft.rfftfreq(1 << 15, 1 / SR); mw = mw[(fw > 1000) & (fw < 4000)]
NUM["attack_white_flat14"] = round(float(np.exp(np.mean(np.log(mw))) / np.mean(mw)), 3)
json.dump(NUM, open(os.path.join(HERE, "numbers.json"), "w"), indent=1)
for name in NUM["attack"]:
    A = NUM["attack"][name]
    print(name, "rise rec/r2/r3 fff", A["rise_rec"][7], A["rise_r2"][7], A["rise_r3"][7],
          " flat rec/r2/r3 fff", A["flat_rec"][7], A["flat_r2"][7], A["flat_r3"][7],
          " hi-band peak ms rec/r2/r3 by hit", A["hipk_rec"], A["hipk_r2"], A["hipk_r3"])
