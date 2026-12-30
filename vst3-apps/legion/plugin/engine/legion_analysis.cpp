#include "legion_analysis.h"

#include <algorithm>
#include <cmath>

namespace legion
{

namespace
{
    constexpr float kEps       = 1.0e-9f;
    constexpr float kPartialSpread = 0.15f;   // bins: at or below, a partial
    constexpr float kNoiseSpread   = 0.45f;   // bins: at or above, noise

    inline float wrapPi (float x)
    {
        //  no fmod: the argument is always within a few turns of zero here
        while (x >  (float) M_PI) x -= (float) (2.0 * M_PI);
        while (x < -(float) M_PI) x += (float) (2.0 * M_PI);
        return x;
    }
}

void Analyser::prepare (int maxN_, const Fft* f)
{
    fft  = f;
    maxN = maxN_;
    const size_t h1 = (size_t) (maxN / 2 + 1);

    spec.assign ((size_t) (2 * maxN), 0.0f);
    cep .assign ((size_t) (2 * maxN), 0.0f);

    magB.assign (h1, 0.0f);  phaseB.assign (h1, 0.0f);  omegaB.assign (h1, 0.0f);
    cReB.assign (h1, 0.0f);  cImB.assign (h1, 0.0f);
    logMag.assign (h1, 0.0f);
    prevPhase.assign (h1, 0.0f); prevMag.assign (h1, 0.0f);
    peakBinB.assign (h1, 0);
    peakLoB.assign (h1, 0);
    peakHiB.assign (h1, 0);
    peakOmegaB.assign (h1, 0.0f);
    peakNoiseB.assign (h1, 0.0f);
    ptPosB.assign (h1, 0.0f); ptLogB.assign (h1, 0.0f);

    reset();
}

void Analyser::reset()
{
    std::fill (prevPhase.begin(), prevPhase.end(), 0.0f);
    std::fill (prevMag.begin(),   prevMag.end(),   0.0f);
    havePrev = false;
    pitchedNow = 0.0f;
    fr = Frame();
}

// ---------------------------------------------------------------------------
void Analyser::analyse (const float* windowed, int N, int hop, double fs)
{
    const int half = N / 2;

    for (int i = 0; i < N; ++i) { spec[(size_t) (2 * i)] = windowed[i]; spec[(size_t) (2 * i + 1)] = 0.0f; }
    fft->forward (spec.data(), N);

    const float expected = (float) (2.0 * M_PI * (double) hop / (double) N);
    float maxMag = 0.0f;
    double energy = 0.0;
    float flux = 0.0f, fluxRef = 0.0f;

    for (int k = 0; k <= half; ++k)
    {
        const float re = spec[(size_t) (2 * k)];
        const float im = spec[(size_t) (2 * k + 1)];
        const float m  = std::sqrt (re * re + im * im);
        const float p  = std::atan2 (im, re);

        magB[(size_t) k]   = m;
        phaseB[(size_t) k] = p;
        maxMag = std::max (maxMag, m);
        energy += (double) m * m;

        //  true frequency: bin centre plus the phase advance the last hop did
        //  not account for
        const float dev = havePrev ? wrapPi (p - prevPhase[(size_t) k] - expected * (float) k)
                                   : 0.0f;
        omegaB[(size_t) k] = (float) (2.0 * M_PI * (double) k / (double) N) + dev / (float) hop;

        flux    += std::max (0.0f, m - prevMag[(size_t) k]);
        fluxRef += prevMag[(size_t) k];

        prevPhase[(size_t) k] = p;
    }

    fr.N = N; fr.half = half;
    fr.sib = 0.0f; fr.sibBin = half + 1; fr.cepPeak = 0.0f;
    fr.ptPos = ptPosB.data(); fr.ptLog = ptLogB.data();
    fr.mag = magB.data();
    fr.cRe = cReB.data(); fr.cIm = cImB.data();
    fr.peakBin = peakBinB.data();
    fr.peakLo = peakLoB.data(); fr.peakHi = peakHiB.data();
    fr.peakOmega = peakOmegaB.data(); fr.peakNoise = peakNoiseB.data();

    //  A frame with nothing in it: hand back a defined, silent frame rather
    //  than dividing by an envelope estimated from the noise floor.
    if (energy < 1.0e-20)
    {
        ptPosB[0] = 0.0f; ptLogB[0] = 0.0f; fr.nPts = 1;
        std::fill (cReB.begin(), cReB.begin() + half + 1, 0.0f);
        std::fill (cImB.begin(), cImB.begin() + half + 1, 0.0f);
        std::fill (prevMag.begin(), prevMag.begin() + half + 1, 0.0f);
        peakBinB[0] = 0; peakOmegaB[0] = 0.0f; peakNoiseB[0] = 0.0f;
        peakLoB[0] = 0; peakHiB[0] = half;
        fr.peakCount = 1; fr.transient = false; fr.f0 = 0.0f; fr.voiced = 0.0f;
        havePrev = true;
        return;
    }

    //  TRANSIENT. Flux relative to the previous frame's own size, so it fires
    //  on an attack at any level and not merely on a loud passage.
    fr.transient = havePrev && (flux > 0.55f * (fluxRef + 1.0e-6f));

    for (int k = 0; k <= half; ++k)
    {
        prevMag[(size_t) k] = magB[(size_t) k];
        logMag[(size_t) k]  = std::log (std::max (magB[(size_t) k], maxMag * 1.0e-7f + kEps));
    }

    {
        /*  SIBILANCE, the de-esser's way: how much of the frame's energy lies
            above 3.5 kHz. A sung vowel sits far below 0.3; s, sh, t, k, f sit
            far above 0.6. Nothing about pitch is asked, on purpose: deciding
            by voicing was built and lets the unshifted voice leak through on
            glides and rough notes (REVIEW-2026-12-30.md, finding 3). */
        const int kc = std::min (half, (int) (3500.0 * N / fs));
        double lo = 0.0, hi = 0.0;
        for (int k = 2; k <= half; ++k)
            (k < kc ? lo : hi) += (double) magB[(size_t) k] * magB[(size_t) k];
        float w = (float) ((hi / (lo + hi + 1.0e-30) - 0.35) / 0.25);
        w = std::max (0.0f, std::min (1.0f, w));
        fr.sib    = w * w * (3.0f - 2.0f * w);
        fr.sibBin = (int) (3000.0 * N / fs);
    }

    findPitch (N, fs);
    {
        float w = (fr.cepPeak * std::sqrt ((float) N / 2048.0f) - 0.075f) / 0.075f;
        w = std::max (0.0f, std::min (1.0f, w));
        //  an onset is believed at once, so a note does not start too quiet
        pitchedNow += (w > pitchedNow && fr.transient ? 1.0f : 1.0f - std::exp (-(float) hop / (0.05f * (float) fs))) * (w - pitchedNow);
        fr.pitched = pitchedNow;
    }
    harmonicEnvelope (N, fs);

    for (int k = 0; k <= half; ++k)
    {
        const float g = (k & 1) ? -1.0f : 1.0f;
        cReB[(size_t) k] = spec[(size_t) (2 * k)]     * g;
        cImB[(size_t) k] = spec[(size_t) (2 * k + 1)] * g;
    }

    findPeaks (N);
    havePrev = true;
}

// ---------------------------------------------------------------------------
// f0, from the cepstrum of the frame. It decides where the harmonics are
// looked for when the tract is read (harmonicEnvelope), and nothing else.
void Analyser::findPitch (int N, double fs)
{
    const int half = N / 2;

    for (int k = 0; k <= half; ++k)
    {
        cep[(size_t) (2 * k)] = logMag[(size_t) k];
        cep[(size_t) (2 * k + 1)] = 0.0f;
    }
    for (int k = 1; k < half; ++k)
    {
        cep[(size_t) (2 * (N - k))] = logMag[(size_t) k];
        cep[(size_t) (2 * (N - k) + 1)] = 0.0f;
    }
    fft->inverse (cep.data(), N);

    //  f0 from the cepstral peak, 60 Hz .. 1000 Hz
    const int qmin = std::max (2, (int) (fs / 1000.0));
    const int qmax = std::min (half - 2, (int) (fs / 60.0));
    int   qBest = 0;
    float vBest = 0.0f;
    double qMean = 0.0;
    for (int q = qmin; q <= qmax; ++q)
    {
        const float v = cep[(size_t) (2 * q)];
        qMean += std::abs (v);
        if (v > vBest) { vBest = v; qBest = q; }
    }
    qMean /= (double) std::max (1, qmax - qmin + 1);

    fr.f0 = 0.0f; fr.voiced = 0.0f;
    if (qBest > qmin && qBest < qmax)
    {
        //  parabolic refinement on the cepstral peak
        const float ym = cep[(size_t) (2 * (qBest - 1))];
        const float y0 = cep[(size_t) (2 * qBest)];
        const float yp = cep[(size_t) (2 * (qBest + 1))];
        const float den = ym - 2.0f * y0 + yp;
        const float d = (std::abs (den) > 1.0e-12f) ? 0.5f * (ym - yp) / den : 0.0f;
        fr.f0 = (float) (fs / ((double) qBest + (double) std::max (-0.5f, std::min (0.5f, d))));
        fr.voiced = (float) std::min (1.0, (double) vBest / (4.0 * qMean + 1.0e-9));
    }

    //  The raw peak of a noise cepstrum is small (0.04 to 0.065 at 2048) and
    //  scales as 1/sqrt(N); a voiced one does not. Below that, the "pitch" is
    //  a random number and must not size anything.
    fr.cepPeak = vBest;
    if (vBest * std::sqrt ((float) N / 2048.0f) <= 0.075f) fr.voiced = 0.0f;
    if (fr.f0 > 0.0f && fr.voiced > 0.15f) raiseOctave (N, fs);
}

// A rough voice carries faint partials between its harmonics (every second or
// third pulse a little different), and the cepstrum then likes the pitch an
// octave or a twelfth too low. Every second point of the tract would be read
// from those faint partials, and the harmonics thrown into the holes between:
// 14 dB of error at 330 Hz. So: if the partials that are NOT multiples of 2 (or
// 3) lie well under their neighbours that are, the pitch is 2 (or 3) times
// higher. When they are nearly as loud they are part of the voice, and stay.
void Analyser::raiseOctave (int N, double fs)
{
    const int half = N / 2;
    constexpr float kHole = 10.0f * 0.11513f;      // 10 dB, natural log
    for (int pass = 0; pass < 3; ++pass)
    {
        const double S = (double) fr.f0 * N / fs;
        if (S < 5.0) return;                       // lobes too close to tell apart
        const int nh = std::min (24, (int) (std::min (0.45 * fs, 5000.0) / fr.f0));
        if (nh < 5) return;

        float lv[26];
        for (int h = 1; h <= nh; ++h)
        {
            const int c = (int) std::lround (h * S), w = std::max (1, (int) (0.2 * S));
            float m = -1.0e9f;
            for (int k = std::max (1, c - w); k <= std::min (half, c + w); ++k) m = std::max (m, logMag[(size_t) k]);
            lv[h] = m;
        }

        int up = 0;
        for (int m = 2; m <= 3 && up == 0; ++m)
        {
            float hole[26]; int n = 0;
            for (int h = 1; h <= nh; ++h)
            {
                if (h % m == 0) continue;
                const int a = h - h % m, b = a + m;
                if (b > nh) break;
                const float t = (float) (h - a) / (float) m;
                hole[n++] = (a == 0 ? lv[b] : lv[a] + t * (lv[b] - lv[a])) - lv[h];
            }
            if (n < 2) continue;
            std::sort (hole, hole + n);
            if (hole[n / 2] > kHole && hole[n / 4] > 0.4f * kHole) up = m;
        }
        if (up == 0 || fr.f0 * (float) up > 1100.0f) return;
        fr.f0 *= (float) up;
    }
}

// ---------------------------------------------------------------------------
// The tract as the level of each harmonic, joined by straight
// lines in dB. One point per harmonic slot — the strongest bin within half a
// harmonic spacing of where the harmonic should be — with its height refined
// by a parabola through the log magnitudes. Frames with no pitch use 220 Hz
// slots. Against the cepstral true envelope this replaced: formant level error 7.4 -> 2.6 dB,
// roughness under a held note -32 -> -61 dB, and six transform pairs a frame
// saved (REVIEW-2026-12-30.md, finding 1).
void Analyser::harmonicEnvelope (int N, double fs)
{
    const int half = N / 2;
    const bool v = fr.f0 > 0.0f && fr.voiced > 0.15f;
    double S = (v ? (double) fr.f0 : 220.0) * (double) N / fs;
    S = std::max (S, 3.0);

    int n = 0;
    for (int h = 1; ; ++h)
    {
        int lo = (int) std::ceil (((double) h - 0.5) * S);
        int hi = std::min (half - 1, (int) std::ceil (((double) h + 0.5) * S) - 1);
        if (lo > half - 1) break;
        lo = std::max (lo, 1);
        if (hi < lo) continue;
        int km = lo;
        for (int k = lo; k <= hi; ++k) if (magB[(size_t) k] > magB[(size_t) km]) km = k;
        float pos = (float) km, la = logMag[(size_t) km];
        if (km > 0 && km < half && magB[(size_t) km] >= magB[(size_t) (km - 1)] && magB[(size_t) km] >= magB[(size_t) (km + 1)])
        {
            const float a = logMag[(size_t) (km - 1)], b = logMag[(size_t) km], c = logMag[(size_t) (km + 1)];
            const float den = a - 2.0f * b + c;
            if (den < -1.0e-9f)
            {
                const float d = std::max (-0.5f, std::min (0.5f, 0.5f * (a - c) / den));
                pos += d;
                la = b - 0.25f * (a - c) * d;
            }
        }
        if (n > 0 && pos <= ptPosB[(size_t) (n - 1)] + 0.5f) continue;
        ptPosB[(size_t) n] = pos; ptLogB[(size_t) n] = la; ++n;
    }
    if (n == 0) { ptPosB[0] = 0.0f; ptLogB[0] = logMag[0]; n = 1; }

    fr.ptPos = ptPosB.data(); fr.ptLog = ptLogB.data(); fr.nPts = n;
}

// ---------------------------------------------------------------------------
// Sinusoidal peaks and their regions of influence. The regions are what the
// shifter locks phase across: every bin around a peak keeps its ORIGINAL
// phase relationship to that peak, which is the difference between a
// harmonizer and a flanged whisper.
void Analyser::findPeaks (int N)
{
    const int half = N / 2;
    int n = 0;

    for (int k = 2; k <= half - 2; ++k)
    {
        const float m = magB[(size_t) k];
        if (m > magB[(size_t) (k - 1)] && m >= magB[(size_t) (k + 1)]
            && m > magB[(size_t) (k - 2)] && m >= magB[(size_t) (k + 2)])
        {
            peakBinB[(size_t) n] = k;
            peakOmegaB[(size_t) n] = omegaB[(size_t) k];

            /*  Partial or noise? The three bins across a steady partial's lobe
                all report the partial's own frequency; across a noise "peak"
                they disagree. The spread, in bins, is the measure. */
            const float bin = (float) N / (float) (2.0 * M_PI);
            const float sp = bin * std::max (std::abs (omegaB[(size_t) (k - 1)] - omegaB[(size_t) k]),
                                             std::abs (omegaB[(size_t) (k + 1)] - omegaB[(size_t) k]));
            const float w = std::max (0.0f, std::min (1.0f, (sp - kPartialSpread) / (kNoiseSpread - kPartialSpread)));
            peakNoiseB[(size_t) n] = w * w * (3.0f - 2.0f * w);
            ++n;
        }
    }

    if (n == 0)   // no structure at all — one region covering everything
    {
        int kMax = 0;
        for (int k = 0; k <= half; ++k) if (magB[(size_t) k] > magB[(size_t) kMax]) kMax = k;
        peakBinB[0] = kMax;
        peakOmegaB[0] = omegaB[(size_t) kMax];
        peakNoiseB[0] = 1.0f;
        n = 1;
    }

    fr.peakCount = n;

    //  boundary between two peaks = the quietest bin between them
    int k = 0;
    for (int i = 0; i < n; ++i)
    {
        int end;
        if (i == n - 1) end = half;
        else
        {
            const int lo = peakBinB[(size_t) i], hi = peakBinB[(size_t) (i + 1)];
            int argmin = lo;
            for (int j = lo + 1; j <= hi; ++j)
                if (magB[(size_t) j] < magB[(size_t) argmin]) argmin = j;
            end = argmin;
        }
        peakLoB[(size_t) i] = k;
        peakHiB[(size_t) i] = end;
        k = end + 1;
    }
    peakHiB[(size_t) (n - 1)] = half;
}

} // namespace legion
