"""Two explanatory figures for the report, both drawn from data where there is data:

  fig_bigbang.png  the life of one hit, from the stick's first touch to the ring-out, on a log time axis
                   (in the manner of a 'history of the universe' chart). The levels and pitches are measured
                   on the recorded TOM 2, hardest hit; the epochs above them are what the physics says is
                   happening, each with the ATom controls that model it.
  fig_flow.png     the fitting method, step by step.

    python story_figs.py
Adds 'story' to numbers.json (the measured marks the text quotes).
"""
import json, os
import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import FancyBboxPatch, FancyArrowPatch

HERE = os.path.dirname(os.path.abspath(__file__))
FIG = os.path.join(HERE, "figs")
REC = r"C:\Users\peter\Dropbox\MUSIC TIDEJORD\Trommesamples\GGD OKW Metal Toms_stems_TOM 2.wav"
SR = 48000
INK, MUTED, GRID = "#1d1d1f", "#6b6b70", "#d9d9de"
C_ALL, C_HI, C_F0, C_11 = "#1f4e79", "#c8501e", "#1f4e79", "#7a4fa0"
plt.rcParams.update({"font.size": 8.5, "axes.titlesize": 9, "axes.labelsize": 8.5, "savefig.dpi": 220,
                     "axes.spines.top": False, "axes.spines.right": False, "axes.edgecolor": MUTED,
                     "xtick.color": MUTED, "ytick.color": MUTED, "axes.labelcolor": INK})


def read_wav(p):
    b = open(p, "rb").read(); o = 12
    while o < len(b):
        cid, sz = b[o:o + 4], int.from_bytes(b[o + 4:o + 8], "little")
        if cid == b"data":
            return np.frombuffer(b[o + 8:o + 8 + sz], dtype=np.float32).astype(float)
        o += 8 + sz + (sz & 1)


def hp_lp(x, fc, high):
    """4th-order Butterworth-like (two RBJ biquads), forward."""
    w = 2 * np.pi * fc / SR; c, al = np.cos(w), np.sin(w) / (2 * 0.7071); a0 = 1 + al
    if high: b = [(1 + c) / 2 / a0, -(1 + c) / a0, (1 + c) / 2 / a0]
    else:    b = [(1 - c) / 2 / a0, (1 - c) / a0, (1 - c) / 2 / a0]
    a = [-2 * c / a0, (1 - al) / a0]
    for _ in range(2):
        y = np.zeros_like(x); z1 = z2 = 0.0
        for i, v in enumerate(x):
            o = b[0] * v + z1; z1 = b[1] * v - a[0] * o + z2; z2 = b[2] * v - a[1] * o; y[i] = o
        x = y
    return x


def peak(x, s, n, lo, hi, nf=1 << 17):
    seg = x[s:s + n] * np.hanning(n)
    m = np.abs(np.fft.rfft(seg, nf)); f = np.fft.rfftfreq(nf, 1 / SR)
    i0, i1 = np.searchsorted(f, lo), np.searchsorted(f, hi)
    k = i0 + int(np.argmax(m[i0:i1]))
    a, b_, c = np.log(m[k - 1] + 1e-30), np.log(m[k] + 1e-30), np.log(m[k + 1] + 1e-30)
    return (k + 0.5 * (a - c) / (a - 2 * b_ + c)) * SR / nf


# ------------------------------------------------------------------ the recorded hit (TOM 2, hardest)
x = read_wav(REC)
s0 = int((36.0 + 4 * 7 - 0.05) * SR)
seg = x[s0:s0 + int(0.3 * SR)]
on = s0 + int(np.argmax(np.abs(seg) > 0.02 * np.abs(seg).max()))
pre = int(0.002 * SR)
y = x[on - pre:on + int(4.0 * SR)]
yh = hp_lp(y[:int(0.4 * SR)].copy(), 1000.0, True)

# envelopes on log-spaced windows: short early, long late
edges = np.unique(np.round(np.geomspace(0.05e-3, 4.0, 160) * SR).astype(int))
def env_db(sig, ref):
    t, v = [], []
    for a, b in zip(edges[:-1], edges[1:]):
        w = max(b - a, 12); c = (a + b) // 2
        lo, hi = pre + c - w // 2, pre + c + w // 2
        if hi >= len(sig): break
        t.append(c / SR); v.append(10 * np.log10(np.mean(sig[lo:hi] ** 2) + 1e-20))
    return np.array(t), np.array(v) - ref
ref = 10 * np.log10(np.max([np.mean(y[i:i + 24] ** 2) for i in range(0, int(0.05 * SR), 6)]))
tA, eA = env_db(y, ref)
tH, eH = env_db(yh, ref)
# the high band's peak and its -20 dB point, from 0.25 ms bins
bins = np.array([np.mean(yh[pre + i * 12:pre + i * 12 + 12] ** 2) for i in range(160)])
kpk = int(np.argmax(bins)); hi_peak_ms = (kpk + 0.5) * 0.25
k20 = kpk + int(np.argmax(bins[kpk:] < bins[kpk] * 0.01)); hi_20_ms = (k20 + 0.5) * 0.25
# ring-out: where the whole sound falls 60 dB under its peak
t60 = float(tA[np.argmax((tA > 0.05) & (eA < -60))]) if ((tA > 0.05) & (eA < -60)).any() else float("nan")

# pitch of the note and of the (1,1) mode, cents against their settled values
f, = [peak(y, pre + int(1.0 * SR), SR, 40, 420)]
tp = np.geomspace(0.02, 1.2, 14)
c0, c11 = [], []
r11 = None
for tt in tp:
    s = pre + int(tt * SR); n = int(0.06 * SR)
    a = peak(y, s, n, f * 0.93, f * 1.45)
    b = peak(y, s, n, a * 1.45, a * 1.85)
    c0.append(1200 * np.log2(a / f)); c11.append(b / a)
r11_settled = float(np.median(c11[-4:]))
#  the (1,1) mode's own pitch: (its ratio to the note) x (the note's pitch), against its settled value
c11 = [1200 * np.log2((r * (2 ** (c / 1200))) / r11_settled) for r, c in zip(c11, c0)]
c0 = np.array(c0); c11 = np.array(c11)

NUM = json.load(open(os.path.join(HERE, "numbers.json")))
NUM["story"] = {"f_settled": round(f, 1), "hi_peak_ms": hi_peak_ms, "hi_20_ms": hi_20_ms, "t60_s": round(t60, 2),
                "cents_20ms": round(float(c0[0]), 0), "cents_100ms": round(float(np.interp(0.1, tp, c0)), 0),
                "cents_400ms": round(float(np.interp(0.4, tp, c0)), 0), "r11": round(r11_settled, 3),
                "c11_100ms": round(float(np.interp(0.1, tp, c11)), 0)}
NUM["story"]["c11_over_c0_100ms"] = round(NUM["story"]["c11_100ms"] / NUM["story"]["cents_100ms"], 2)
json.dump(NUM, open(os.path.join(HERE, "numbers.json"), "w"), indent=1)

# ------------------------------------------------------------------ figure 1: the big bang of a tom
fig = plt.figure(figsize=(7.4, 7.8))
gs = fig.add_gridspec(3, 1, height_ratios=[3.1, 1.15, 0.9], hspace=0.12)
axE, axL, axP = fig.add_subplot(gs[0]), fig.add_subplot(gs[1]), fig.add_subplot(gs[2])
XL = (0.05e-3, 4.0)
for ax in (axE, axL, axP):
    ax.set_xscale("log"); ax.set_xlim(*XL)
    ax.grid(axis="x", color=GRID, lw=0.6)
    ax.set_axisbelow(True)

# the epochs: what is happening, when, and which controls model it (order = when it begins)
EP = [
    (0.0, 2.0e-3,   "#c8501e", "Contact",          "the stick pushes the head in",                     "CONTACT"),
    (0.3e-3, 8e-3,  "#e08a2b", "Click",            "the contact's noise burst",                        "STICK, CONTACT"),
    (1e-3, 60e-3,   "#c9a63a", "Highs",            "hundreds of upper modes, too dense to hear apart", "HIGHS"),
    (2e-3, 0.5,     "#3e8e7e", "Glide",            "the stretched head relaxes; the note falls",       "TENSION, OT BEND"),
    (2e-3, 0.25,    "#5a8fc4", "Breathing mode",   "both heads in and out together; radiates, dies",   "RESO, BLOOM"),
    (5e-3, 2.5,     "#7a4fa0", "Overtone",         "the (1,1) mode, two halves that beat",             "OVERTONE, SPLIT, OT TUNE"),
    (5e-3, 3.5,     "#1f4e79", "Ring",             "the two heads together, swinging the same way",    "DECAY, RING"),
]
n = len(EP)
for i, (a, b, c, name, what, ctl) in enumerate(EP):
    yy = n - 1 - i
    a = max(a, XL[0])
    axE.barh(yy - 0.23, b - a, left=a, height=0.30, color=c, edgecolor="none")
    #  the words sit on top of the bar: left-aligned under the early events, right-aligned under the late
    #  ones (their bars reach the right edge, so the line ends where the bar does)
    #  the name above its bar, what happens and the controls beside the name
    axE.text(a, yy + 0.02, name, ha="left", va="bottom", color=INK, fontsize=8.3, weight="bold")
    axE.text(a, yy - 0.44, f"{what}  ·  {ctl}", ha="left", va="top", color=MUTED, fontsize=7.0)
axE.set_ylim(-0.75, n - 0.25); axE.set_yticks([]); axE.spines["left"].set_visible(False)
axE.tick_params(axis="x", labelbottom=False)
axE.set_title("The life of one hit: what happens, when, and the ATom controls that model it", loc="left", color=INK)

axL.plot(tA, eA, color=C_ALL, lw=1.6, label="the whole sound")
axL.plot(tH, eH, color=C_HI, lw=1.6, label="above 1 kHz")
axL.set_ylim(-75, 5); axL.set_ylabel("level (dB)")
axL.axhline(-60, color=GRID, lw=0.8, ls="--")
hpk = float(np.max(eH[tH < 0.005]))
axL.annotate(f"the high band peaks\nat {hi_peak_ms:.1f} ms", xy=(hi_peak_ms / 1000, hpk), xytext=(0.07e-3, -58),
             fontsize=7.2, color=INK, arrowprops=dict(arrowstyle="-", color=MUTED, lw=0.7))
axL.annotate(f"and is 20 dB down\nat {hi_20_ms:.1f} ms", xy=(hi_20_ms / 1000, hpk - 20), xytext=(1.2e-3, -58),
             fontsize=7.2, color=INK, arrowprops=dict(arrowstyle="-", color=MUTED, lw=0.7))
if np.isfinite(t60):
    axL.annotate(f"−60 dB at {t60:.1f} s", xy=(t60, -60), xytext=(0.5, -72),
                 fontsize=7.2, color=INK, arrowprops=dict(arrowstyle="-", color=MUTED, lw=0.7))
axL.legend(frameon=False, loc="upper right", fontsize=7.4)
axL.tick_params(axis="x", labelbottom=False)

late = tp >= 0.05     # before 50 ms the 60 ms window cannot hold the (1,1) mode apart from its neighbours
axP.plot(tp[late], c11[late], "o-", color=C_11, lw=1.6, ms=3.5, label="the (1,1) overtone (from 50 ms)")
axP.plot(tp, c0, "o-", color=C_F0, lw=1.6, ms=3.5, label="the note")
axP.axhline(0, color=GRID, lw=0.8)
axP.set_ylabel("pitch (cents\nabove settled)")
axP.legend(frameon=False, loc="lower left", fontsize=7.4)
ticks = [0.1e-3, 1e-3, 10e-3, 0.1, 1.0]
axP.set_xticks(ticks); axP.set_xticklabels(["0.1 ms", "1 ms", "10 ms", "100 ms", "1 s"])
axP.set_xlabel("time after the stick touches the head (log scale)")
fig.text(0.01, 0.005, "Levels and pitches: the recorded TOM 2 (12\"), hardest hit. Pitch: 60 ms windows, so the note "
         "from 20 ms and the overtone from 50 ms.", fontsize=6.8, color=MUTED)
fig.savefig(os.path.join(FIG, "fig_bigbang.png"), bbox_inches="tight"); plt.close(fig)

# ------------------------------------------------------------------ figure 2: the fitting method
fig, ax = plt.subplots(figsize=(7.4, 5.2))
ax.set_xlim(0, 100); ax.set_ylim(-1, 68); ax.axis("off")

def box(x, y, w, h, title, body, fc, num=None):
    ax.add_patch(FancyBboxPatch((x, y), w, h, boxstyle="round,pad=0.4,rounding_size=1.6", fc=fc, ec="none"))
    if num is not None:
        ax.add_patch(plt.Circle((x + 2.3, y + h - 2.4), 1.9, color=INK))
        ax.text(x + 2.3, y + h - 2.45, str(num), ha="center", va="center", color="white", fontsize=7.6, weight="bold")
    ax.text(x + 5.2 if num is not None else x + 1.5, y + h - 2.5, title, ha="left", va="center", color=INK, fontsize=8.4, weight="bold")
    ax.text(x + 1.5, y + h - 5.4, body, ha="left", va="top", color=INK, fontsize=7.1, linespacing=1.35)

def arrow(p, q, label=None, rad=0.0, lx=0, ly=0):
    ax.add_patch(FancyArrowPatch(p, q, arrowstyle="-|>", mutation_scale=10, color=MUTED, lw=1.1,
                                 connectionstyle=f"arc3,rad={rad}", shrinkA=2, shrinkB=2))
    if label:
        ax.text((p[0] + q[0]) / 2 + lx, (p[1] + q[1]) / 2 + ly, label, ha="center", va="center", fontsize=6.8, color=MUTED)

REC_C, ATM_C, CMP_C, SRC_C, OUT_C = "#dbe7f3", "#f6dfd2", "#ece3f3", "#e2efe9", "#f3ecd4"
#  the recording's side (left), the loop (right): candidate -> render -> measure -> distance -> search -> candidate
box(2, 55, 34, 12, "The recording", "one stem per tom, 8 hits,\nppp to fff, 4 s apart", REC_C, 1)
box(2, 2, 34, 48, "Line up and measure",
    "each hit starts where it first reaches\n2 % of its peak. Then, for each hit:\n\n"
    "· band spectrogram: 1/3 octaves,\n   10 ms frames, 1.5 s\n"
    "· late ring: spectrum, 0.15–1.15 s\n"
    "· early ring: spectrum, 10–110 ms\n"
    "· the note's pitch, 10 to 400 ms\n"
    "· the 4 strongest overtones (round 2)\n"
    "· highs against lows, 50 ms (round 2)\n"
    "· first 15 ms, 0.5 ms steps (round 3)", REC_C, 2)
box(44, 55, 24, 12, "Candidate settings", "a value for each of\nATom's controls (24)", SRC_C, 3)
box(75, 55, 23, 12, "ATom renders", "the same 8 hits at\nthe same velocities", ATM_C, 4)
box(75, 30, 23, 15, "Same measures", "lined up and measured\nexactly as in step 2", ATM_C, 5)
box(75, 1, 23, 21, "One distance", "mean dB difference per\nmeasure, weighted, after\none level offset per tom", CMP_C, 6)
box(44, 30, 24, 15, "Search", "24 candidates around\nthe mean; the best 6\nmake the next mean", SRC_C, 7)
box(44, 9, 24, 11, "The fit", "the best settings: a preset,\na kit, a listening file", OUT_C, 8)
arrow((19, 55), (19, 50.6))
arrow((68.4, 61), (74.6, 61))
arrow((86.5, 55), (86.5, 45.6))
arrow((86.5, 30), (86.5, 22.6), "ATom's\nmeasures", lx=-6.5)
arrow((36.4, 4), (74.6, 4), "the recording's measures", ly=-2.0)
arrow((74.6, 18), (68.4, 33), rad=0.2)
arrow((56, 45.4), (56, 54.6), "repeat", lx=5)
arrow((56, 29.6), (56, 20.6), "then", lx=4)
fig.savefig(os.path.join(FIG, "fig_flow.png"), bbox_inches="tight"); plt.close(fig)
print(json.dumps(NUM["story"]))
