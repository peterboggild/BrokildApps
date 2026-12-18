#pragma once

// BUS STRIP - test material for every bus: two JUDGE pieces each, written to
// differ from the references the engine calibrates on (bs_engine.cpp), so a
// check cannot pass by being fitted to its own calibration. Synthetic, stereo,
// deterministic. They prove measurements, not taste.

#include <cmath>
#include <vector>

namespace bsmat
{
    constexpr double PI = 3.14159265358979323846;

    struct Stereo { std::vector<float> L, R; int n() const { return (int) L.size(); } };

    struct Rng { unsigned s; explicit Rng (unsigned v) : s (v) {} double next() { s = s * 1664525u + 1013904223u; return ((s >> 8) & 0xFFFFFF) / 8388608.0 - 1.0; } };

    inline double mtof (double m) { return 440.0 * std::pow (2.0, (m - 69.0) / 12.0); }

    //  a 2-pole resonator (unity gain at its peak), for formants and bodies
    struct Reson
    {
        double b0 = 0, a1 = 0, a2 = 0, y1 = 0, y2 = 0;
        void set (double f, double bw, double fs)
        {
            const double r = std::exp (-PI * bw / fs), w = 2 * PI * f / fs;
            a1 = -2 * r * std::cos (w); a2 = r * r; b0 = (1 - r * r) * 0.5;
        }
        double tick (double x) { const double y = b0 * x - a1 * y1 - a2 * y2; y2 = y1; y1 = y; return y; }
    };

    //  a band-limited sawtooth by summing harmonics (slow but exact; test only)
    inline double sawAt (double ph, double f0, double fs, double top = 16000.0)
    {
        double v = 0.0;
        for (int k = 1; k * f0 < std::min (top, 0.45 * fs); ++k) v += std::sin (2 * PI * k * ph) / k;
        return v * (2.0 / PI);
    }

    // ---- BASS --------------------------------------------------------------------
    //  A: rock eighths on A1/E1/D2, a pick, through a gentle amp clip
    //  B: a slow fingerstyle walking line down to B0, round and long
    inline Stereo bass (int variant, double fs, double seconds)
    {
        const int n = (int) (seconds * fs);
        Stereo s; s.L.assign ((size_t) n, 0.0f); s.R.assign ((size_t) n, 0.0f);
        Rng r (variant == 0 ? 811u : 1213u);
        const double step = variant == 0 ? 0.25 : 0.75;
        const int seqA[8] = { 33, 33, 33, 28, 28, 38, 38, 36 }, seqB[8] = { 23, 26, 28, 31, 33, 31, 28, 26 };
        for (int k = 0; k < (int) (seconds / step); ++k)
        {
            const double f0 = mtof (variant == 0 ? seqA[k % 8] : seqB[k % 8]);
            const int t0 = (int) (k * step * fs);
            double ph = 0.0;
            for (int i = 0; i < (int) (step * fs) && t0 + i < n; ++i)
            {
                const double t = i / fs;
                ph += f0 / fs; if (ph >= 1.0) ph -= 1.0;
                double v;
                if (variant == 0)
                {
                    v = 0.5 * sawAt (ph, f0, fs, 3000.0) * std::exp (-t / 0.5);
                    v = std::tanh (1.8 * v) / 1.8 + 0.12 * std::exp (-t / 0.003) * r.next();
                }
                else
                {
                    v = 0.6 * (std::sin (2 * PI * ph) + 0.35 * std::sin (4 * PI * ph) + 0.12 * std::sin (6 * PI * ph))
                        * std::exp (-t / 1.4) * std::min (1.0, t / 0.008);
                }
                s.L[(size_t) (t0 + i)] = (float) v; s.R[(size_t) (t0 + i)] = (float) v;
            }
        }
        return s;
    }

    // ---- GUITAR --------------------------------------------------------------------
    //  A: distorted power chords (two guitars, panned), palm mutes on the off beats
    //  B: a clean arpeggio, decaying notes 150 - 700 Hz, a little stereo
    inline Stereo guitar (int variant, double fs, double seconds)
    {
        const int n = (int) (seconds * fs);
        Stereo s; s.L.assign ((size_t) n, 0.0f); s.R.assign ((size_t) n, 0.0f);
        Rng r (variant == 0 ? 3301u : 4409u);
        if (variant == 0)
        {
            const double step = 0.25;
            const int roots[4] = { 40, 40, 43, 38 };
            Reson cab[2]; cab[0].set (2600.0, 2400.0, fs); cab[1].set (2400.0, 2600.0, fs);
            for (int k = 0; k < (int) (seconds / step); ++k)
            {
                const int root = roots[(k / 4) % 4];
                const bool mute = k % 2 == 1;
                const int t0 = (int) (k * step * fs);
                double ph[3] = { 0, 0, 0 };
                const double fr[3] = { mtof (root), mtof (root + 7), mtof (root + 12) };
                for (int i = 0; i < (int) (step * fs) && t0 + i < n; ++i)
                {
                    const double t = i / fs;
                    double v = 0.0;
                    for (int j = 0; j < 3; ++j) { ph[j] += fr[j] / fs; if (ph[j] >= 1.0) ph[j] -= 1.0; v += sawAt (ph[j], fr[j], fs, 6000.0); }
                    const double env = mute ? std::exp (-t / 0.05) : 1.0;
                    v = std::tanh (6.0 * v * env) * 0.3;
                    const double l = cab[0].tick (v), rr = cab[1].tick (v + 0.02 * r.next());
                    s.L[(size_t) (t0 + i)] = (float) (2.2 * l); s.R[(size_t) (t0 + i)] = (float) (2.2 * rr);
                }
            }
        }
        else
        {
            const double step = 0.2;
            const int notes[8] = { 52, 59, 64, 67, 71, 67, 64, 59 };
            for (int k = 0; k < (int) (seconds / step); ++k)
            {
                const double f0 = mtof (notes[k % 8]);
                const int t0 = (int) (k * step * fs);
                double ph = 0.0;
                for (int i = 0; i < (int) (1.6 * fs) && t0 + i < n; ++i)
                {
                    const double t = i / fs;
                    ph += f0 / fs; if (ph >= 1.0) ph -= 1.0;
                    double v = 0.0;
                    for (int h = 1; h < 12 && h * f0 < 9000.0; ++h) v += std::sin (2 * PI * h * ph) / (h * h) * std::exp (-t * h / 1.2);
                    v *= 0.25 * std::min (1.0, t / 0.002);
                    s.L[(size_t) (t0 + i)] += (float) (v * (k % 2 ? 0.8 : 1.2));
                    s.R[(size_t) (t0 + i)] += (float) (v * (k % 2 ? 1.2 : 0.8));
                }
            }
        }
        return s;
    }

    // ---- SYNTH --------------------------------------------------------------------
    //  A: a detuned-saw pad, minor chords, slow attack, low-passed
    //  B: a 16th-note square arp with a filter envelope, and chord stabs (no sub:
    //  synth bass belongs on the BASS bus)
    inline Stereo synth (int variant, double fs, double seconds)
    {
        const int n = (int) (seconds * fs);
        Stereo s; s.L.assign ((size_t) n, 0.0f); s.R.assign ((size_t) n, 0.0f);
        if (variant == 0)
        {
            const int chords[2][3] = { { 57, 60, 64 }, { 53, 57, 60 } };
            const double len = 2.0;
            double ph[3][2] = {};
            double lpL = 0, lpR = 0;
            const double a = 1.0 - std::exp (-2 * PI * 2500.0 / fs);
            for (int i = 0; i < n; ++i)
            {
                const double t = i / fs;
                const int c = (int) (t / len) % 2;
                const double tc = std::fmod (t, len);
                const double env = std::min (1.0, tc / 0.4) * std::min (1.0, (len - tc) / 0.3);
                double l = 0, rr = 0;
                for (int j = 0; j < 3; ++j)
                    for (int d = 0; d < 2; ++d)
                    {
                        const double f = mtof (chords[c][j]) * (d ? 1.006 : 0.994);
                        ph[j][d] += f / fs; if (ph[j][d] >= 1.0) ph[j][d] -= 1.0;
                        const double v = sawAt (ph[j][d], f, fs, 8000.0);
                        (d ? rr : l) += v;
                    }
                lpL += a * (l - lpL); lpR += a * (rr - lpR);
                s.L[(size_t) i] = (float) (0.12 * env * lpL); s.R[(size_t) i] = (float) (0.12 * env * lpR);
            }
        }
        else
        {
            const int arp[8] = { 69, 72, 76, 81, 76, 72, 69, 64 };
            const double step = 0.125;
            double sub = 0.0;
            for (int i = 0; i < n; ++i)
            {
                const double t = i / fs;
                const int k = (int) (t / step);
                const double tk = std::fmod (t, step);
                const double f0 = mtof (arp[k % 8]);
                const double ph = std::fmod (f0 * t, 1.0);
                //  a square, its upper harmonics opening with the filter envelope
                double v = 0.0;
                const double open = 1500.0 + 6000.0 * std::exp (-tk / 0.05);
                for (int h = 1; h * f0 < open; h += 2) v += std::sin (2 * PI * h * ph) / h;
                v *= 0.25 * std::exp (-tk / 0.09);
                //  a stab every bar: a minor triad an octave below the arp, decaying
                const double tb = std::fmod (t, 1.0);
                double sb = 0.0;
                for (int j : { 57, 60, 64 }) sb += std::sin (2 * PI * mtof (j) * tb) * 0.1 * std::exp (-tb / 0.25);
                (void) sub;
                s.L[(size_t) i] = (float) (v * 0.9 + sb); s.R[(size_t) i] = (float) (v * 1.1 + sb);
            }
        }
        return s;
    }

    // ---- VOCAL --------------------------------------------------------------------
    //  A singer: a glottal pulse train with vibrato through three formants that
    //  move from vowel to vowel, and "s" bursts between syllables (noise
    //  shaped 4.5 - 10 kHz). A: a male voice, f0 110-165 Hz; B: a female
    //  voice, f0 220-330 Hz, sibilance a little higher.
    struct Syllable { double f0; double F1, F2, F3; bool s; };
    inline Stereo vocal (int variant, double fs, double seconds, double sibilanceDb = 0.0)
    {
        const int n = (int) (seconds * fs);
        Stereo out; out.L.assign ((size_t) n, 0.0f); out.R.assign ((size_t) n, 0.0f);
        Rng r (variant == 0 ? 7001u : 9133u);
        const Syllable male[6] = {   { 110, 730, 1090, 2440, true }, { 123, 270, 2290, 3010, false }, { 147, 530, 1840, 2480, true },
                                     { 131, 660, 1720, 2410, false }, { 165, 300, 870, 2240, true }, { 147, 570, 840, 2410, false } };
        const Syllable female[6] = { { 220, 850, 1220, 2810, true }, { 247, 310, 2790, 3310, false }, { 294, 610, 2330, 2990, true },
                                     { 262, 860, 2050, 2850, false }, { 330, 370, 950, 2670, true }, { 294, 590, 920, 2710, false } };
        const Syllable* syl = variant == 0 ? male : female;
        const double sylLen = 0.42, sLen = 0.11;
        const double sGain = 0.22 * std::pow (10.0, sibilanceDb / 20.0);
        Reson f1, f2, f3, sb1, sb2;
        sb1.set (variant == 0 ? 6200.0 : 7400.0, 3000.0, fs);
        sb2.set (variant == 0 ? 8500.0 : 9800.0, 3500.0, fs);
        double ph = 0.0;
        for (int i = 0; i < n; ++i)
        {
            const double t = i / fs;
            const int k = (int) (t / sylLen);
            const double tk = std::fmod (t, sylLen);
            const auto& sy = syl[k % 6];
            const bool inS = sy.s && tk < sLen;
            //  the vowel: starts after the s, fades at the end of the syllable
            const double vStart = sy.s ? sLen : 0.0;
            const double venv = tk < vStart ? 0.0 : std::min (1.0, (tk - vStart) / 0.03) * std::min (1.0, (sylLen - tk) / 0.05);
            const double f0 = sy.f0 * (1.0 + 0.012 * std::sin (2 * PI * 5.5 * t));
            ph += f0 / fs; if (ph >= 1.0) ph -= 1.0;
            double src = 0.0;
            for (int h = 1; h * f0 < 9000.0; ++h) src += std::sin (2 * PI * h * ph) / (h * std::sqrt ((double) h));
            if (i % 64 == 0) { f1.set (sy.F1, 90, fs); f2.set (sy.F2, 110, fs); f3.set (sy.F3, 170, fs); }
            const double v = venv * (f1.tick (src) * 1.0 + f2.tick (src) * 0.6 + f3.tick (src) * 0.35);
            const double nz = r.next();
            const double senv = inS ? std::min (1.0, tk / 0.015) * std::min (1.0, (sLen - tk) / 0.02) : 0.0;
            const double sib = senv * sGain * (sb1.tick (nz) + 0.7 * sb2.tick (nz)) * 6.0;
            const double y = 0.9 * v + sib;
            out.L[(size_t) i] = (float) y; out.R[(size_t) i] = (float) y;
        }
        return out;
    }

}
