"""Figures and numbers for the report "Physics and synthesis of tom drums" (ATom fitted to recordings).

    python make_figs.py <Trommesamples folder> <fit runs folder>

Reads the drummer's three stems and the saved fit runs (each run folder holds log.txt, params.txt and
ab.wav: every recorded hit followed by ATom's rendering of it, 2 s each, levels matched). Writes figs/*.png
and numbers.json; the report takes every number from numbers.json.
"""
import json, os, re, sys
import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from scipy import special

REC_DIR, FIT_DIR = sys.argv[1], sys.argv[2]
HERE = os.path.dirname(os.path.abspath(__file__))
FIG = os.path.join(HERE, "figs")
os.makedirs(FIG, exist_ok=True)
SR = 48000
VELS = [15 + 16 * h for h in range(8)]
TOMS = [("TOM 1", "g1", 4.0, 0, "10\""), ("TOM 2", "g2", 36.0, 1, "12\""), ("TOM 3", "g3", 68.0, 4, "16\" floor")]   # round 2
ROUND1 = {"TOM 1": "f1", "TOM 2": "f2", "TOM 3": "f3"}
ROUND3 = {"TOM 1": "h1", "TOM 2": "h2", "TOM 3": "h3"}
C_REC, C_ATOM, C_ALT = "#1f4e79", "#c8501e", "#7a7a7a"

plt.rcParams.update({"font.size": 9, "axes.titlesize": 9.5, "axes.labelsize": 9, "legend.fontsize": 8,
                     "figure.dpi": 100, "savefig.dpi": 200, "axes.spines.top": False, "axes.spines.right": False})


def read_wav(p):
    b = open(p, "rb").read()
    o, fmt, data = 12, None, None
    while o + 8 <= len(b):
        cid, sz = b[o:o + 4], int.from_bytes(b[o + 4:o + 8], "little")
        if cid == b"fmt ":
            tag, ch = int.from_bytes(b[o + 8:o + 10], "little"), int.from_bytes(b[o + 10:o + 12], "little")
            bits = int.from_bytes(b[o + 22:o + 24], "little")
            fmt = (tag, ch, bits)
        if cid == b"data":
            data = b[o + 8:o + 8 + sz]
        o += 8 + sz + (sz & 1)
    tag, ch, bits = fmt
    x = np.frombuffer(data, dtype=np.float32 if (tag == 3 and bits == 32) else np.int16).astype(np.float64)
    if tag != 3:
        x /= 32768.0
    return x.reshape(-1, ch)[:, 0]


def onset(x, a, b):
    seg = np.abs(x[a:b]); pk = seg.max()
    return a + int(np.argmax(seg > 0.02 * pk))


def peak_hz(x, s, n=4800, lo=40, hi=420, nf=1 << 16):
    seg = x[s:s + n] * np.hanning(n)
    m = np.abs(np.fft.rfft(seg, nf))
    f = np.fft.rfftfreq(nf, 1 / SR)
    i0, i1 = np.searchsorted(f, lo), np.searchsorted(f, hi)
    k = i0 + int(np.argmax(m[i0:i1]))
    a, b, c = np.log(m[k - 1] + 1e-30), np.log(m[k] + 1e-30), np.log(m[k + 1] + 1e-30)
    d = 0.5 * (a - c) / (a - 2 * b + c)
    return (k + d) * SR / nf


def track(x, s, times):
    return np.array([peak_hz(x, s + int(t * SR)) for t in times])


def spec_db(x, s, n, nf=1 << 17):
    seg = x[s:s + n] * np.hanning(n)
    m = np.abs(np.fft.rfft(seg, nf))
    return np.fft.rfftfreq(nf, 1 / SR), 20 * np.log10(m + 1e-12)


def band_env(x, s, lo, hi, dur=1.6, hop=0.01, win=1024):
    out = []
    for i in range(int(dur / hop)):
        a = s + int(i * hop * SR)
        seg = x[a:a + win] * np.hanning(win)
        m = np.abs(np.fft.rfft(seg)) ** 2
        f = np.fft.rfftfreq(win, 1 / SR)
        out.append(10 * np.log10(m[(f >= lo) & (f < hi)].sum() + 1e-20))
    return np.arange(len(out)) * hop, np.array(out)


def ab_hits(run):
    """(recorded, atom) pairs from a run's ab.wav: 8 x (2 s, 2 s)."""
    x = read_wav(os.path.join(FIT_DIR, run, "ab.wav"))
    return [(x[int(4 * h * SR):int((4 * h + 2) * SR)], x[int((4 * h + 2) * SR):int((4 * h + 4) * SR)]) for h in range(8)]


def parse_log(run):
    txt = open(os.path.join(FIT_DIR, run, "log.txt")).read()
    m = re.search(r"BEST total ([\d.]+)\s+band ([\d.]+) dB\s+late ([\d.]+) dB\s+early ([\d.]+) dB\s+pitch (\d+) cents", txt)
    gens = [(int(g), float(v)) for g, v in re.findall(r"gen\s+(\d+)\s+best ([\d.]+)", txt)]
    pm = re.search(r"peaks ([\d.]+) dB\s+attack ([\d.]+) dB", txt)
    fm = re.search(r"fine ([\d.]+) dB", txt)
    bm = re.search(r"bright ([\d.]+) dB\s+ottime ([\d.]+) dB", txt)
    params = dict(re.findall(r"(\w+)=([-\d.e]+)", re.search(r"params:(.*)", txt).group(1)))
    return {"total": float(m.group(1)), "band": float(m.group(2)), "late": float(m.group(3)), "early": float(m.group(4)),
            "cents": int(m.group(5)), "gens": gens, "params": {k: float(v) for k, v in params.items()},
            "peaks": float(pm.group(1)) if pm else None, "attack": float(pm.group(2)) if pm else None,
            "fine": float(fm.group(1)) if fm else None,
            "bright": float(bm.group(1)) if bm else None, "ottime": float(bm.group(2)) if bm else None}


NUM = {"toms": {}, "stages": {}}
TIMES = np.array([0.01, 0.03, 0.05, 0.1, 0.15, 0.2, 0.3, 0.4, 0.6, 0.8, 1.0])

# ---------------------------------------------------------------- 1. the recordings: level, pitch, ring
fig, ax = plt.subplots(1, 3, figsize=(7.2, 2.4))
for ti, (name, run, first, drum, size) in enumerate(TOMS):
    x = read_wav(os.path.join(REC_DIR, f"GGD OKW Metal Toms_stems_{name}.wav"))
    pk, f_on, f_end, t40 = [], [], [], []
    for h in range(8):
        a = int((first + 4 * h - 0.05) * SR)
        s = onset(x, a, a + int(0.2 * SR))
        seg = x[s:s + int(3.5 * SR)]
        p = np.abs(seg[:int(0.05 * SR)]).max()
        pk.append(20 * np.log10(p))
        f_on.append(peak_hz(x, s + int(0.01 * SR)))
        f_end.append(peak_hz(x, s + int(1.0 * SR)))
        env = np.array([np.abs(seg[i:i + 240]).max() for i in range(0, len(seg) - 240, 240)])
        below = np.nonzero(env < p * 0.01)[0]
        t40.append(below[0] * 0.005 if len(below) else 3.5)
    settled = float(np.median(f_end))
    NUM["toms"][name] = {"size": size, "drum": drum, "peak_db": [round(v, 1) for v in pk],
                         "f_settled": round(settled, 1), "f_onset": [round(v, 1) for v in f_on],
                         "glide_st": [round(12 * np.log2(v / settled), 2) for v in f_on], "t40": [round(v, 2) for v in t40]}
    ax[0].plot(VELS, pk, "o-", ms=3, label=f"{name}")
    ax[1].plot(VELS, [12 * np.log2(v / settled) for v in f_on], "o-", ms=3, label=f"{name}")
    ax[2].plot(VELS, t40, "o-", ms=3, label=f"{name}")
ax[0].set(xlabel="MIDI velocity", ylabel="peak level (dBFS)", title="(a) level")
ax[1].set(xlabel="MIDI velocity", ylabel="pitch at 10 ms above settled (st)", title="(b) how far a hit starts sharp")
ax[2].set(xlabel="MIDI velocity", ylabel="time to fall 40 dB (s)", title="(c) ring")
ax[0].legend(frameon=False)
fig.tight_layout(); fig.savefig(os.path.join(FIG, "fig_recordings.png")); plt.close(fig)

# ---------------------------------------------------------------- 2. one hit: waveform and spectrogram (TOM 2, fff)
x = read_wav(os.path.join(REC_DIR, "GGD OKW Metal Toms_stems_TOM 2.wav"))
s = onset(x, int(63.95 * SR), int(64.2 * SR))
seg = x[s - int(0.01 * SR):s + int(1.5 * SR)]
fig, ax = plt.subplots(2, 1, figsize=(7.2, 4.2), gridspec_kw={"height_ratios": [1, 2.2]}, sharex=True)
t = (np.arange(len(seg)) / SR) - 0.01
ax[0].plot(t, seg / np.abs(seg).max(), lw=0.4, color=C_REC)
ax[0].set(ylabel="pressure (norm.)", title="TOM 2, hardest hit (fff)")
nfft, hop = 4096, 256
frames = [np.abs(np.fft.rfft(seg[i:i + nfft] * np.hanning(nfft))) for i in range(0, len(seg) - nfft, hop)]
S = 20 * np.log10(np.array(frames).T + 1e-9); S -= S.max()
ff = np.fft.rfftfreq(nfft, 1 / SR); tt = np.arange(len(frames)) * hop / SR + nfft / 2 / SR - 0.01
ax[1].pcolormesh(tt, ff, S, vmin=-80, vmax=0, cmap="magma", shading="auto")
ax[1].set(ylim=(40, 2000), yscale="log", ylabel="frequency (Hz)", xlabel="time after the hit (s)")
f0 = NUM["toms"]["TOM 2"]["f_settled"]
for r, lab in [(1.0, "(0,1) pair"), (1.0 + 0.5933 * 0.92, "(1,1)"), (1.0 + 1.1355 * 0.92, "(2,1)"), (1.0 + 1.2954 * 0.92, "(0,2)")]:
    ax[1].axhline(f0 * r, color="white", lw=0.5, ls=":")
    ax[1].text(1.42, f0 * r * 1.03, lab, color="white", fontsize=7, ha="right")
fig.tight_layout(); fig.savefig(os.path.join(FIG, "fig_hit.png")); plt.close(fig)

# ---------------------------------------------------------------- 3. membrane modes
fig, ax = plt.subplots(1, 4, figsize=(7.2, 1.95), subplot_kw={"aspect": "equal"})
r, th = np.meshgrid(np.linspace(0, 1, 120), np.linspace(0, 2 * np.pi, 240))
j01 = special.jn_zeros(0, 1)[0]
for k, (m, n) in enumerate([(0, 1), (1, 1), (2, 1), (0, 2)]):
    j = special.jn_zeros(m, n)[-1]
    u = special.jv(m, j * r) * np.cos(m * th)
    ax[k].pcolormesh(r * np.cos(th), r * np.sin(th), u, cmap="RdBu_r", shading="auto", vmin=-abs(u).max(), vmax=abs(u).max())
    ax[k].set_title(f"({m},{n})  f/f$_{{01}}$ = {j / j01:.3f}", fontsize=8.5)
    ax[k].axis("off")
fig.tight_layout(); fig.savefig(os.path.join(FIG, "fig_modes.png")); plt.close(fig)

# ---------------------------------------------------------------- 4. two heads: normal modes against RESO
A, res = 0.18, np.linspace(-7, 7, 141)
lo, hi = [], []
for rs in res:
    rr = 2 ** (rs / 6)
    m_, d_ = 0.5 * (1 + rr) + A, 0.5 * (1 - rr)
    q = np.sqrt(d_ * d_ + A * A)
    lo.append(12 * np.log2(np.sqrt(m_ - q))); hi.append(12 * np.log2(np.sqrt(m_ + q)))
fig, ax = plt.subplots(figsize=(3.6, 2.5))
ax.plot(res, lo, color=C_REC, label="lower mode (heads in step)")
ax.plot(res, hi, color=C_ATOM, label="upper mode (heads breathing)")
ax.plot(res, res, color=C_ALT, lw=0.7, ls="--", label="resonant head alone")
ax.axhline(0, color=C_ALT, lw=0.7, ls=":")
ax.set(xlabel="RESO: resonant head vs batter (st)", ylabel="mode pitch vs batter (st)")
ax.legend(frameon=False, fontsize=7)
fig.tight_layout(); fig.savefig(os.path.join(FIG, "fig_pair.png")); plt.close(fig)

# ---------------------------------------------------------------- 5. pitch tracks: recorded vs ATom (final fits)
fig, ax = plt.subplots(1, 3, figsize=(7.2, 2.6), sharey=False)
for ti, (name, run, first, drum, size) in enumerate(TOMS):
    pairs = ab_hits(run)
    cols = plt.cm.viridis(np.linspace(0.05, 0.85, 8))
    errs = []
    for h, (rec, atom) in enumerate(pairs):
        if h % 2 == 0 and h != 6 or h == 7:
            tp = TIMES[:9]   # to 0.6 s: later, a soft floor tom's (1,1) mode outlasts its fundamental
            fr, fa = track(rec, 0, tp), track(atom, 0, tp)
            ax[ti].plot(tp * 1000, fr, "-", color=cols[h], lw=1.2)
            ax[ti].plot(tp * 1000, fa, "--", color=cols[h], lw=1.0)
        fr, fa = track(rec, 0, TIMES[:8]), track(atom, 0, TIMES[:8])
        errs.append(np.mean(np.abs(1200 * np.log2(fa / fr))))
    NUM["toms"][name]["track_err_cents"] = [round(float(e), 1) for e in errs]
    ax[ti].set(xscale="log", xlabel="time after the hit (ms)", title=f"{name} ({size})")
ax[0].set_ylabel("fundamental (Hz)")
ax[0].plot([], [], "k-", label="recorded"); ax[0].plot([], [], "k--", label="ATom")
ax[0].legend(frameon=False)
fig.tight_layout(); fig.savefig(os.path.join(FIG, "fig_tracks.png")); plt.close(fig)

# ---------------------------------------------------------------- 6. the glide law: TOM 1, three engines
fig, ax = plt.subplots(1, 2, figsize=(7.2, 2.6))
for run, lab, c, ls in [("t1-before-tension", "ATom 261215 (DROP only)", C_ALT, ":"), ("v1", "glide follows amplitude", "#6a8f3c", "--"),
                        ("f1", "TENSION: glide follows energy", C_ATOM, "-")]:
    pairs = ab_hits(run)
    g_rec, g_at = [], []
    for rec, atom in pairs:
        fr, fa = track(rec, 0, [0.01, 1.0]), track(atom, 0, [0.01, 1.0])
        g_rec.append(12 * np.log2(fr[0] / fr[1])); g_at.append(12 * np.log2(fa[0] / fa[1]))
    ax[0].plot(VELS, g_at, ls, color=c, marker="o", ms=3, label=lab)
    rec_hard, at_hard = track(pairs[7][0], 0, TIMES), track(pairs[7][1], 0, TIMES)
    ax[1].plot(TIMES * 1000, 12 * np.log2(at_hard / at_hard[-1]), ls, color=c, label=lab)
ax[0].plot(VELS, g_rec, "-", color=C_REC, marker="s", ms=3, lw=1.6, label="recorded")
ax[1].plot(TIMES * 1000, 12 * np.log2(rec_hard / rec_hard[-1]), "-", color=C_REC, lw=1.6, label="recorded")
ax[0].set(xlabel="MIDI velocity", ylabel="glide: pitch at 10 ms over 1 s (st)", title="(a) glide against velocity")
ax[1].set(xscale="log", xlabel="time after the hit (ms)", ylabel="pitch above settled (st)", title="(b) hardest hit, over time")
ax[0].legend(frameon=False, fontsize=7)
fig.tight_layout(); fig.savefig(os.path.join(FIG, "fig_glide.png")); plt.close(fig)

# ---------------------------------------------------------------- 7. settled spectra and band decay (final fits)
fig, ax = plt.subplots(2, 3, figsize=(7.2, 4.6))
for ti, (name, run, first, drum, size) in enumerate(TOMS):
    rec, atom = ab_hits(run)[7]
    f, a = spec_db(rec, int(0.15 * SR), SR); _, b = spec_db(atom, int(0.15 * SR), SR)
    top = a.max()
    ax[0, ti].plot(f, a - top, color=C_REC, lw=0.8, label="recorded")
    ax[0, ti].plot(f, b - top, color=C_ATOM, lw=0.8, alpha=0.85, label="ATom")
    ax[0, ti].set(xlim=(40, 1200), xscale="log", ylim=(-70, 5), title=f"{name}: ring 0.15-1.15 s (fff)", xlabel="frequency (Hz)")
    for lo_, hi_, c in [(40, 250, 1.0), (1000, 4000, 0.45)]:
        t1, e1 = band_env(rec, 0, lo_, hi_); t2, e2 = band_env(atom, 0, lo_, hi_)
        ax[1, ti].plot(t1, e1, color=C_REC, alpha=c, lw=1)
        ax[1, ti].plot(t2, e2, color=C_ATOM, alpha=c, lw=1, ls="--")
    ax[1, ti].set(xlabel="time (s)", title=f"{name}: 40-250 Hz and 1-4 kHz")
    #  the (1,1) mode against the fundamental, and the attack's brightness, recorded vs ATom
    f0 = NUM["toms"][name]["f_settled"]
    def pk(sp, lo_, hi_):
        return float(sp[(f >= lo_) & (f < hi_)].max())
    r11 = 1.0 + 0.5933 * 0.92
    NUM["toms"][name]["m11_rec_db"] = round(pk(a, f0 * r11 * 0.94, f0 * r11 * 1.06) - pk(a, f0 * 0.95, f0 * 1.05), 1)
    NUM["toms"][name]["m11_atom_db"] = round(pk(b, f0 * r11 * 0.94, f0 * r11 * 1.06) - pk(b, f0 * 0.95, f0 * 1.05), 1)
    _, eh_r = band_env(rec, 0, 1000, 4000, dur=0.05); _, eh_a = band_env(atom, 0, 1000, 4000, dur=0.05)
    _, el_r = band_env(rec, 0, 40, 250, dur=0.05); _, el_a = band_env(atom, 0, 40, 250, dur=0.05)
    NUM["toms"][name]["attack_hi_minus_lo_rec"] = round(float(eh_r.max() - el_r.max()), 1)
    NUM["toms"][name]["attack_hi_minus_lo_atom"] = round(float(eh_a.max() - el_a.max()), 1)
    #  the same two numbers for round 1
    _, b1 = spec_db(ab_hits(ROUND1[name])[7][1], int(0.15 * SR), SR)
    NUM["toms"][name]["m11_atom_r1_db"] = round(pk(b1, f0 * r11 * 0.94, f0 * r11 * 1.06) - pk(b1, f0 * 0.95, f0 * 1.05), 1)
    a1 = ab_hits(ROUND1[name])[7][1]
    _, eh1 = band_env(a1, 0, 1000, 4000, dur=0.05); _, el1 = band_env(a1, 0, 40, 250, dur=0.05)
    NUM["toms"][name]["attack_hi_minus_lo_r1"] = round(float(eh1.max() - el1.max()), 1)
ax[0, 0].set_ylabel("level (dB)"); ax[1, 0].set_ylabel("band energy (dB)")
ax[0, 0].legend(frameon=False)
fig.tight_layout(); fig.savefig(os.path.join(FIG, "fig_spectra.png")); plt.close(fig)

#  round 3 (the attack): the same two numbers, and the (1,1) mode measured as the doublet it is
for name, run3 in ROUND3.items():
    rec, a3 = ab_hits(run3)[7]
    f, a = spec_db(rec, int(0.15 * SR), SR); _, b3 = spec_db(a3, int(0.15 * SR), SR)
    f0 = NUM["toms"][name]["f_settled"]
    def pk3(sp, lo_, hi_):
        return float(sp[(f >= lo_) & (f < hi_)].max())
    r11 = 1.0 + 0.5933 * 0.92
    NUM["toms"][name]["m11_atom_r3_db"] = round(pk3(b3, f0 * r11 * 0.94, f0 * r11 * 1.06) - pk3(b3, f0 * 0.95, f0 * 1.05), 1)
    _, eh3 = band_env(a3, 0, 1000, 4000, dur=0.05); _, el3 = band_env(a3, 0, 40, 250, dur=0.05)
    NUM["toms"][name]["attack_hi_minus_lo_r3"] = round(float(eh3.max() - el3.max()), 1)
    t3 = []
    for h, (r_, at) in enumerate(ab_hits(run3)):
        fr, fa = track(r_, 0, TIMES[:8]), track(at, 0, TIMES[:8])
        t3.append(round(float(np.mean(np.abs(1200 * np.log2(fa / fr)))), 1))
    NUM["toms"][name]["track_err_cents_r3"] = t3
    #  the (1,1) mode in the recording, fff, 0.15-1.15 s: every peak within 6 dB of the strongest, 1.45-1.75 x the note
    sel = np.nonzero((f > f0 * 1.45) & (f < f0 * 1.75))[0]
    top11 = a[sel].max()
    pks = [i for i in sel if a[i] >= top11 - 6 and a[i] == a[max(0, i - 4):i + 5].max()]
    NUM["toms"][name]["m11_ratios_rec"] = [round(float(f[i] / f0), 3) for i in pks]


# ---------------------------------------------------------------- 7b. the same picture for round 1
fig, ax = plt.subplots(2, 3, figsize=(7.2, 4.6))
for ti, (name, run, first, drum, size) in enumerate(TOMS):
    rec, atom = ab_hits(ROUND1[name])[7]
    f, a = spec_db(rec, int(0.15 * SR), SR); _, b = spec_db(atom, int(0.15 * SR), SR)
    top = a.max()
    ax[0, ti].plot(f, a - top, color=C_REC, lw=0.8, label="recorded")
    ax[0, ti].plot(f, b - top, color=C_ATOM, lw=0.8, alpha=0.85, label="ATom")
    ax[0, ti].set(xlim=(40, 1200), xscale="log", ylim=(-70, 5), title=f"{name}: ring 0.15-1.15 s (fff)", xlabel="frequency (Hz)")
    for lo_, hi_, c in [(40, 250, 1.0), (1000, 4000, 0.45)]:
        t1, e1 = band_env(rec, 0, lo_, hi_); t2, e2 = band_env(atom, 0, lo_, hi_)
        ax[1, ti].plot(t1, e1, color=C_REC, alpha=c, lw=1)
        ax[1, ti].plot(t2, e2, color=C_ATOM, alpha=c, lw=1, ls="--")
    ax[1, ti].set(xlabel="time (s)", title=f"{name}: 40-250 Hz and 1-4 kHz")
ax[0, 0].set_ylabel("level (dB)"); ax[1, 0].set_ylabel("band energy (dB)")
ax[0, 0].legend(frameon=False)
fig.tight_layout(); fig.savefig(os.path.join(FIG, "fig_spectra_r1.png")); plt.close(fig)

# ---------------------------------------------------------------- 8. the search: convergence, and the stages
fig, ax = plt.subplots(figsize=(3.6, 2.5))
for (name, run, *_), c in zip(TOMS, ["#1f77b4", "#ff7f0e", "#2ca02c"]):
    g = parse_log(ROUND1[name])["gens"]   # round 1: the search from scratch
    ax.plot([a for a, _ in g], [b for _, b in g], color=c, label=name)
ax.set(xlabel="generation", ylabel="distance D (best so far)")
ax.legend(frameon=False)
fig.tight_layout(); fig.savefig(os.path.join(FIG, "fig_search.png")); plt.close(fig)

for run in ["t1-before-tension", "l1", "l2", "d1", "d2", "v1", "v2", "f1", "f2", "f3", "g1", "g2", "g3", "g1-narrow", "g2-narrow", "g3-narrow", "b1", "b2", "b3", "h1", "h2", "h3", "c2-1.0", "c2-2.0", "c2-3.0", "i1", "i2", "i3"]:
    L = parse_log(run)
    NUM["stages"][run] = {k: L[k] for k in ("total", "band", "late", "early", "cents", "peaks", "attack", "fine", "bright", "ottime")}
    NUM["stages"][run]["params"] = L["params"]
json.dump(NUM, open(os.path.join(HERE, "numbers.json"), "w"), indent=1)
print("figures:", sorted(os.listdir(FIG)))
for name in NUM["toms"]:
    t = NUM["toms"][name]
    print(name, t["f_settled"], "Hz  glide", t["glide_st"][0], "->", t["glide_st"][-1], "st  track err", t["track_err_cents"],
          " (1,1)", t["m11_rec_db"], t["m11_atom_db"], " attack hi-lo", t["attack_hi_minus_lo_rec"], t["attack_hi_minus_lo_atom"])
