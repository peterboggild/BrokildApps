"""Energy off the harmonic series of the strongest partial (aliasing + noise), in dB relative to the harmonics.
usage: python alias.py in.wav t0 t1 [fmin]"""
import sys, numpy as np
sys.path.insert(0, __file__.rsplit('\\', 1)[0].rsplit('/', 1)[0])
from spectro_io import read_wav
x, fs = read_wav(sys.argv[1]); m = x.mean(axis=1)[int(float(sys.argv[2]) * fs):int(float(sys.argv[3]) * fs)]
fmin = float(sys.argv[4]) if len(sys.argv) > 4 else 50
w = np.blackman(len(m)); S = np.abs(np.fft.rfft(m * w)) ** 2; f = np.fft.rfftfreq(len(m), 1 / fs)
band = (f > fmin) & (f < 20000)
k0 = np.argmax(S * band); f0 = f[k0]
# refine f0 by parabolic interpolation
a, b, c = np.log(S[k0 - 1:k0 + 2] + 1e-30); f0 = f0 + (0.5 * (a - c) / (a - 2 * b + c)) * (f[1] - f[0])
harm = np.zeros_like(band)
for h in range(1, int(20000 / f0) + 1):
    harm |= np.abs(f - h * f0) < 6 * (f[1] - f[0])
ph, pa = S[band & harm].sum(), S[band & ~harm].sum()
print('%s: f0 %.1f Hz, off-harmonic energy %.1f dB' % (sys.argv[1], f0, 10 * np.log10(pa / ph)))
