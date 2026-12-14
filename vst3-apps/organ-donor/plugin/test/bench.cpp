/*  ORGAN DONOR - the bench (odtest). Plain C++, the same engine code the plug-in runs, no JUCE.
    It MEASURES the claims of the design (BrokildApps/ORGAN-DONOR-DESIGN.md section 7) rather than bounding them:
    a check that only says "the output stayed finite" would pass a drawbar wired to nothing.                        */
#include "../Source/Engine.h"
#include "../Source/Presets.h"
#include <cstdio>
#include <chrono>
#include <vector>
#include <string>
#include <functional>
#include <algorithm>

// Fable's PIPES bench (test/pipes/bench_pipes.cpp), joined here; it keeps its own namespaces (pk, pb)
#ifndef OD_NO_PIPES
 #define OD_PIPES_BENCH_NO_MAIN
 #include "pipes/bench_pipes.cpp"
#endif

using namespace od;

static int nChecks = 0, nFails = 0;
static void check (bool ok, const char* what, double got = 0, double want = 0)
{
    ++nChecks;
    if (! ok) { ++nFails; std::printf ("  FAIL  %s  (got %.6g, want %.6g)\n", what, got, want); }
}
static void head (const char* s) { std::printf ("-- %s\n", s); }

static constexpr double FS = 48000;
static constexpr int B = 256;

// amplitude of the partial at f (Hann-windowed DFT at one frequency)
static double amp (const std::vector<float>& x, size_t a, size_t n, double f)
{
    double re = 0, im = 0;
    for (size_t i = 0; i < n; ++i)
    {
        const double w = 0.5 - 0.5 * std::cos (kTwoPi * (double) i / (double) n);
        const double ph = kTwoPi * f * (double) i / FS;
        re += x[a + i] * w * std::cos (ph); im -= x[a + i] * w * std::sin (ph);
    }
    return 2.0 * std::sqrt (re * re + im * im) / (0.5 * (double) n);
}
static double phaseAt (const std::vector<float>& x, size_t a, size_t n, double f)
{
    double re = 0, im = 0;
    for (size_t i = 0; i < n; ++i)
    {
        const double w = 0.5 - 0.5 * std::cos (kTwoPi * (double) i / (double) n);
        const double ph = kTwoPi * f * (double) (a + i) / FS;     // absolute time, so phases compare across windows
        re += x[a + i] * w * std::cos (ph); im -= x[a + i] * w * std::sin (ph);
    }
    return std::atan2 (im, re);
}
static double db (double x) { return 20 * std::log10 (x + 1e-30); }
static double rms (const std::vector<float>& x, size_t a, size_t n)
{ double s = 0; for (size_t i = a; i < a + n && i < x.size(); ++i) s += x[i] * x[i]; return std::sqrt (s / (double) n); }

// render the engine for sec seconds; events at given times; returns mono (L+R)/2
struct Ev { double t; std::function<void (Engine&)> f; };
static std::vector<float> renderMono (Engine& e, double sec, std::vector<Ev> ev = {}, std::vector<float>* right = nullptr)
{
    const size_t N = (size_t) (sec * FS);
    std::vector<float> L (N), R (N), M (N);
    size_t k = 0;
    for (size_t i = 0; i < N; i += B)
    {
        while (k < ev.size() && ev[k].t * FS <= (double) i) ev[k++].f (e);
        const int n = (int) std::min ((size_t) B, N - i);
        e.render (&L[i], &R[i], n);
    }
    for (size_t i = 0; i < N; ++i) M[i] = 0.5f * (L[i] + R[i]);
    if (right) *right = R;
    return M;
}
static Engine& fresh (Engine& e, std::vector<std::pair<int, float>> ps = {})
{
    e.prepare (FS, B);
    for (auto& p : ps) e.setParam (p.first, p.second);
    return e;
}
// a clean tonewheel: no Leslie, no vibrato, no drive, no leakage/age/click, unless asked
static std::vector<std::pair<int, float>> cleanTW (std::vector<std::pair<int, float>> extra = {})
{
    std::vector<std::pair<int, float>> v = { { P_organ, TONEWHEEL }, { P_leslie, 0 }, { P_vib_up, 0 }, { P_vib_lo, 0 }, { P_drive, 0 },
        { P_leak, 0 }, { P_age, 0 }, { P_click, 0 }, { P_tone, 1 } };
    for (int b = 0; b < 9; ++b) v.push_back ({ P_u1 + b, 0 });
    v.insert (v.end(), extra.begin(), extra.end());
    return v;
}

int main()
{
    std::printf ("ORGAN DONOR bench (%d parameters, %d of them PIPES)\n\n", NUM_PARAMS, NUM_PARAMS - firstPipeParam());

    head ("the gearing: wheel frequencies are the formula, a hair off equal temperament");
    {
        static const double ratio[12] = { 85.0/104, 71.0/82, 67.0/73, 105.0/108, 103.0/100, 84.0/77, 74.0/64, 98.0/80, 96.0/74, 88.0/64, 67.0/46, 108.0/70 };
        double worstFormula = 0, worstCents = 0;
        for (int w = 1; w <= 91; ++w)
        {
            const double f = Tonewheel::wheelHz (w);
            const double want = w <= 84 ? 20.0 * ratio[(w - 1) % 12] * (double) (2 << ((w - 1) / 12)) : 20.0 * ratio[5 + w - 85] * 192.0;
            worstFormula = std::max (worstFormula, std::fabs (f / want - 1));
            const double et = mtof (24 + w - 1);     // wheel 1 is C1
            worstCents = std::max (worstCents, std::fabs (1200 * std::log2 (f / et)));
        }
        std::printf ("     wheels match the gearing to %.1e; furthest from 12-TET %.2f cents\n", worstFormula, worstCents);
        check (worstFormula < 1e-12, "wheel frequencies are not the gearing formula", worstFormula, 0);
        check (worstCents > 0.1 && worstCents < 3.0, "the temperament is not the Hammond's slight stretch", worstCents, 1.5);
        check (std::fabs (Tonewheel::wheelHz (46) - 440.0) < 1e-9, "wheel 46 (A4) is not 440 Hz", Tonewheel::wheelHz (46), 440);
    }

    head ("drawbar footages: each bar alone sounds its partial, foldback keeps to the wheels");
    {
        static const int off[9] = { -12, 7, 0, 12, 19, 24, 28, 31, 36 };
        int bad = 0;
        for (int b = 0; b < 9; ++b)
        {
            Engine e; fresh (e, cleanTW ({ { P_u1 + b, 8 } }));
            auto x = renderMono (e, 1.0, { { 0.0, [] (Engine& en) { en.noteOn (0, 60, 0.8f); } } });
            const double want = Tonewheel::wheelHz (Tonewheel::wheelFor (UPPER, 60, b));
            const double a = amp (x, 12000, 24000, want);
            const double et = mtof (60 + off[b]);
            const double other = amp (x, 12000, 24000, mtof (60 + off[(b + 1) % 9]));
            if (a < 0.01 || other > 0.05 * a || std::fabs (1200 * std::log2 (want / et)) > 3) ++bad;
        }
        check (bad == 0, "a drawbar does not sound its own footage", bad, 0);
        // 3 dB a step
        Engine e8, e5; fresh (e8, cleanTW ({ { P_u3, 8 } })); fresh (e5, cleanTW ({ { P_u3, 5 } }));
        auto x8 = renderMono (e8, 0.8, { { 0.0, [] (Engine& en) { en.noteOn (0, 69, 0.8f); } } });
        auto x5 = renderMono (e5, 0.8, { { 0.0, [] (Engine& en) { en.noteOn (0, 69, 0.8f); } } });
        const double step = (db (amp (x8, 12000, 24000, 440)) - db (amp (x5, 12000, 24000, 440))) / 3.0;
        std::printf ("     drawbar step %.2f dB\n", step);
        check (std::fabs (step - 3.0) < 0.2, "a drawbar step is not about 3 dB", step, 3);
        bool folds = true;
        for (int n = 36; n <= 96; ++n) for (int b = 0; b < 9; ++b)
        { const int w = Tonewheel::wheelFor (UPPER, n, b); if (w < 13 || w > 91) folds = false; }
        check (folds, "a manual key reaches outside wheels 13-91 (foldback)");
        check (Tonewheel::wheelFor (UPPER, 36, 0) == 13, "the lowest manual 16' does not fold back to wheel 13", Tonewheel::wheelFor (UPPER, 36, 0), 13);
        check (Tonewheel::wheelFor (PEDAL, 36, 0) == 1, "the low pedal C 16' is not wheel 1 (32.7 Hz)", Tonewheel::wheelFor (PEDAL, 36, 0), 1);
    }

    head ("the key click is the contacts: CLICK makes the onset broadband, velocity makes it quicker");
    {
        auto onsetHF = [] (float click, float vel) {
            Engine e; fresh (e, cleanTW ({ { P_u3, 8 }, { P_u4, 8 }, { P_click, click } }));
            auto x = renderMono (e, 0.3, { { 0.05, [vel] (Engine& en) { en.noteOn (0, 60, vel); } } });
            // energy above 5 kHz in the 25 ms after the key (the note itself, 8' + 4' at C4, has none there)
            Biquad h1, h2; h1.set (Biquad::HP, 5000, 0.707, 0, FS); h2 = h1;
            double hf = 0;
            for (size_t i = 0; i < 2400 + 1200; ++i) { const float h = h2.tick (h1.tick (x[i])); if (i >= 2400) hf += h * h; }
            return 10 * std::log10 (hf + 1e-30);
        };
        const double c0 = onsetHF (0.0f, 0.8f), c1 = onsetHF (1.0f, 0.8f);
        std::printf ("     onset high band: CLICK 0 %.1f dB, CLICK 1 %.1f dB\n", c0, c1);
        check (c1 - c0 > 10, "CLICK does not make the key click", c1 - c0, 10);
        // the contacts close over a few ms: 10-90 % rise of the note's envelope
        auto rise = [] (float vel) {
            Engine e; fresh (e, cleanTW ({ { P_u1, 8 }, { P_u2, 8 }, { P_u3, 8 }, { P_u4, 8 }, { P_u5, 8 }, { P_u6, 8 }, { P_u7, 8 }, { P_u8, 8 }, { P_click, 0.3f } }));
            auto x = renderMono (e, 0.2, { { 0.02, [vel] (Engine& en) { en.noteOn (0, 72, vel); } } });
            std::vector<double> env; for (size_t i = 960; i < x.size(); i += 48) env.push_back (rms (x, i, 96));
            const double top = env.back(); int a = -1, b = -1;
            for (size_t i = 0; i < env.size(); ++i) { if (a < 0 && env[i] > 0.1 * top) a = (int) i; if (b < 0 && env[i] > 0.9 * top) b = (int) i; }
            return (b - a) * 1.0;   // ms
        };
        const double soft = rise (0.1f), hard = rise (1.0f);
        std::printf ("     contacts close over %.0f ms (soft key) / %.0f ms (hard key)\n", soft, hard);
        check (soft >= hard && hard <= 4 && soft >= 1, "the contact spread does not follow velocity", soft, hard);
    }

    head ("percussion: single-triggered, its own decay, the 3rd harmonic");
    {
        // with only the 8' up, percussion shows as the 2 2/3' partial
        Engine e; fresh (e, cleanTW ({ { P_u3, 8 }, { P_perc, 1 }, { P_perc_harm, 1 }, { P_perc_dec, 0 } }));
        const double f3 = Tonewheel::wheelHz (Tonewheel::wheelFor (UPPER, 60, 4));
        auto x = renderMono (e, 4.0, { { 0.0, [] (Engine& en) { en.noteOn (0, 60, 0.8f); } },
                                       { 1.0, [] (Engine& en) { en.noteOn (0, 64, 0.8f); } },    // legato: no retrigger
                                       { 2.0, [] (Engine& en) { en.noteOff (0, 60); en.noteOff (0, 64); } },
                                       { 2.5, [] (Engine& en) { en.noteOn (0, 60, 0.8f); } } }); // detached: retriggers
        const double a1 = amp (x, 2400, 4800, f3), a2 = amp (x, 4800 + 9600, 4800, f3);
        const double slope = (db (a2) - db (a1)) / 0.25;           // dB per second: windows centred on 0.10 and 0.35 s
        const double legato = amp (x, (size_t) (1.02 * FS), 4800, f3), retrig = amp (x, (size_t) (2.52 * FS), 4800, f3);
        std::printf ("     decay %.1f dB/s (T60 %.2f s); after a legato key %.1f dB, after a detached key %.1f dB\n",
                     slope, -60 / slope, db (legato), db (retrig));
        check (std::fabs (-60 / slope - 1.2) < 0.1, "the fast percussion decay is not 1.2 s T60", -60 / slope, 1.2);
        check (db (retrig) - db (legato) > 12, "percussion is not single-triggered", db (retrig) - db (legato), 12);
        // NORM lowers the drawbars by 3 dB
        Engine e0, e1; fresh (e0, cleanTW ({ { P_u3, 8 } })); fresh (e1, cleanTW ({ { P_u3, 8 }, { P_perc, 1 }, { P_perc_harm, 1 } }));
        auto y0 = renderMono (e0, 4.0, { { 0.0, [] (Engine& en) { en.noteOn (0, 69, 0.8f); } } });
        auto y1 = renderMono (e1, 4.0, { { 0.0, [] (Engine& en) { en.noteOn (0, 69, 0.8f); } } });
        const double drop = db (amp (y0, 3 * 48000, 24000, 440)) - db (amp (y1, 3 * 48000, 24000, 440));
        std::printf ("     percussion NORM lowers the drawbars %.2f dB\n", drop);
        check (std::fabs (drop - 3.0) < 0.4, "percussion NORM does not lower the drawbars 3 dB", drop, 3);
    }

    head ("the scanner turns at 6.87 Hz; V1 < V2 < V3 in depth");
    {
        double dev[3];
        for (int v = 0; v < 3; ++v)
        {
            Scanner s; s.prepare (FS); s.setMode (v);
            const int N = (int) (3 * FS);
            std::vector<float> x (N), pos (N);
            for (int i = 0; i < N; ++i) x[i] = (float) std::sin (kTwoPi * 1000.0 * i / FS);
            for (int i = 0; i < N; i += B) { s.process (&x[i], std::min (B, N - i)); pos[i] = s.position(); }
            // pitch: zero-crossing periods of the scanned 1 kHz tone
            std::vector<double> zc;
            for (int i = (int) FS; i < N - 1; ++i) if (x[i] <= 0 && x[i + 1] > 0) zc.push_back (i + x[i] / (x[i] - x[i + 1]));
            double lo = 1e9, hi = -1e9;
            for (size_t k = 1; k < zc.size(); ++k) { const double f = FS / (zc[k] - zc[k - 1]); lo = std::min (lo, f); hi = std::max (hi, f); }
            dev[v] = 1200 * std::log2 (hi / lo) / 2;
            if (v == 2)
            {
                // the rate: the scanner's own rotor, sampled at block starts
                std::vector<int> ups; float prev = 0;
                for (int i = ((int) FS / B) * B; i < N; i += B) { if (prev < 0.5f && pos[i] >= 0.5f) ups.push_back (i); prev = pos[i]; }
                const double rate = ups.size() > 2 ? FS * (ups.size() - 1) / (double) (ups.back() - ups.front()) : 0;
                std::printf ("     rotor %.3f Hz\n", rate);
                check (std::fabs (rate - 6.87) < 0.1, "the scanner does not turn at 6.87 Hz", rate, 6.87);
            }
        }
        std::printf ("     vibrato depth V1 %.1f  V2 %.1f  V3 %.1f cents (peak)\n", dev[0], dev[1], dev[2]);
        check (dev[0] < dev[1] && dev[1] < dev[2] && dev[0] > 3 && dev[2] < 90, "the vibrato depths are not V1 < V2 < V3", dev[2], 40);
    }

    head ("the combo organs: every octave of a pitch class is phase-locked to one master");
    {
        Engine e; fresh (e, { { P_organ, FARFISA }, { P_leslie, 0 }, { P_drive, 0 }, { P_ff_t2, 1 }, { P_ff_t6, 0 } });
        auto x = renderMono (e, 2.0, { { 0.0, [] (Engine& en) { en.noteOn (0, 60, 0.8f); en.noteOn (0, 72, 0.8f); } } });
        const double f1 = mtof (60), f2 = mtof (72);
        // the master's own detune is common to both: measure f1 from the signal
        double best = f1, ba = 0;
        for (double f = f1 * 0.997; f < f1 * 1.003; f += 0.01) { const double a = amp (x, 24000, 48000, f); if (a > ba) { ba = a; best = f; } }
        auto rel = [&] (size_t a) { return phaseAt (x, a, 9600, 2 * best) - 2 * phaseAt (x, a, 9600, best); };
        double d = rel ((size_t) (1.5 * FS)) - rel ((size_t) (0.5 * FS));
        while (d > kPi) d -= kTwoPi; while (d < -kPi) d += kTwoPi;
        std::printf ("     octave phase drift over 1 s: %.4f rad\n", d);
        check (std::fabs (d) < 0.05, "two keys an octave apart are not phase-locked", d, 0);
        (void) f2;
    }

    head ("the voicings differ: Farfisa flute < oboe < strings in brightness, Vox sine < square");
    {
        auto hfShare = [] (std::vector<std::pair<int, float>> ps) {     // dB of energy above 1 kHz against the whole
            Engine e; fresh (e, ps);
            auto x = renderMono (e, 1.0, { { 0.0, [] (Engine& en) { en.noteOn (0, 57, 0.8f); } } });
            double hi = 0, all = 0;
            for (double f = 110; f < 16000; f *= 1.01) { const double a = amp (x, 12000, 24000, f); all += a * a; if (f > 1000) hi += a * a; }
            return 10 * std::log10 (hi / all);
        };
        auto centroid = [] (std::vector<std::pair<int, float>> ps) {
            Engine e; fresh (e, ps);
            auto x = renderMono (e, 1.0, { { 0.0, [] (Engine& en) { en.noteOn (0, 57, 0.8f); } } });
            double num = 0, den = 0;
            for (double f = 110; f < 16000; f *= 1.02) { const double a = amp (x, 12000, 24000, f); num += f * a * a; den += a * a; }
            return num / den;
        };
        auto ff = [] (int tab) { std::vector<std::pair<int, float>> v = { { P_organ, FARFISA }, { P_leslie, 0 }, { P_drive, 0 } };
                                 for (int t = 0; t < 9; ++t) v.push_back ({ P_ff_t0 + t, t == tab ? 1.0f : 0.0f }); return v; };
        const double fl = centroid (ff (2)), ob = centroid (ff (3)), st = centroid (ff (5));
        const double vs = hfShare ({ { P_organ, VOX }, { P_leslie, 0 }, { P_drive, 0 }, { P_vx_square, 0 }, { P_vx_sine, 8 } });
        const double vq = hfShare ({ { P_organ, VOX }, { P_leslie, 0 }, { P_drive, 0 } });
        std::printf ("     centroids: flute %.0f  oboe %.0f  strings %.0f Hz  |  Vox above 1 kHz: sine %.1f dB  square %.1f dB\n", fl, ob, st, vs, vq);
        check (fl < ob && ob < st, "the Farfisa tabs are not voiced differently", st, ob);
        check (vq - vs > 12, "the Vox sine and square drawbars do not differ", vq - vs, 12);
    }

    head ("the Leslie: horn quick, drum slow, doppler from the horn");
    {
        Engine e; fresh (e, { { P_organ, TONEWHEEL }, { P_leslie_speed, 0 } });
        renderMono (e, 0.5);
        e.setParam (P_leslie_speed, 1);                 // the half-moon to FAST
        renderMono (e, 1.0);
        const double h1 = e.leslieState().hornHz(), d1 = e.leslieState().drumHz();
        renderMono (e, 5.0);
        const double h6 = e.leslieState().hornHz(), d6 = e.leslieState().drumHz();
        std::printf ("     fast: after 1 s horn %.2f Hz drum %.2f Hz; after 6 s horn %.2f drum %.2f\n", h1, d1, h6, d6);
        const double hfrac = (h1 - 0.83) / (6.75 - 0.83), dfrac = (d1 - 0.67) / (5.80 - 0.67);
        check (hfrac > 0.8 && dfrac < 0.6, "the horn is not quicker than the drum", hfrac, dfrac);
        check (std::fabs (h6 - 6.75) < 0.05 && std::fabs (d6 - 5.80) < 0.25, "the rotors do not reach their fast speeds", d6, 5.8);
        // doppler: a 3 kHz tone through the fast horn
        Leslie les; les.prepare (FS); LeslieParams lp; lp.speed = 1; lp.balance = 1; les.setParams (lp);
        const int N = (int) (4 * FS);
        std::vector<float> in (N), L (N), R (N);
        for (int i = 0; i < N; ++i) in[i] = (float) std::sin (kTwoPi * 3000.0 * i / FS);
        for (int i = 0; i < N; i += B) les.process (&in[i], &L[i], &R[i], std::min (B, N - i));
        std::vector<double> zc;
        for (int i = 3 * (int) FS; i < N - 1; ++i) if (L[i] <= 0 && L[i + 1] > 0) zc.push_back (i + L[i] / (L[i] - L[i + 1]));
        // periods averaged over 8 cycles, so the cabinet reflections do not read as pitch
        // periods over 8 cycles; the 10th and 90th percentiles, so the cabinet reflection beating against the direct
        // sound (a real part of the Leslie) does not read as the horn's own doppler
        std::vector<double> fq;
        for (size_t k = 8; k < zc.size(); ++k) fq.push_back (8 * FS / (zc[k] - zc[k - 8]));
        std::sort (fq.begin(), fq.end());
        const double lo = fq[fq.size() / 10], hi = fq[fq.size() * 9 / 10];
        const double cents = 1200 * std::log2 (hi / lo) / 2;
        double amLo = 1e9, amHi = 0;
        for (int i = 3 * (int) FS; i + 480 < N; i += 240) { const double r = rms (L, (size_t) i, 480); amLo = std::min (amLo, r); amHi = std::max (amHi, r); }
        std::printf ("     horn at 6.75 Hz: doppler +-%.1f cents, tremolo %.1f dB\n", cents, db (amHi / amLo));
        check (cents > 10 && cents < 60, "the horn's doppler is out of range", cents, 30);
        check (db (amHi / amLo) > 4 && db (amHi / amLo) < 20, "the horn's tremolo is out of range", db (amHi / amLo), 8);
    }

    head ("the keyboards: channels, split, a note follows its organ");
    {
        Engine e; fresh (e, cleanTW ({ { P_u3, 0 }, { P_l3, 8 }, { P_l4, 0 }, { P_split, 1 }, { P_split_key, 60 } }));
        // upper has no drawbars: a key below the split must sound (from the lower manual), one above must not
        auto x = renderMono (e, 1.2, { { 0.0, [] (Engine& en) { en.noteOn (0, 48, 0.8f); } }, { 0.5, [] (Engine& en) { en.noteOff (0, 48); en.noteOn (0, 72, 0.8f); } } });
        const double below = rms (x, 12000, 9600), above = rms (x, (size_t) (0.8 * FS), 9600);
        std::printf ("     split: below %.4f above %.6f\n", below, above);
        check (below > 1e-3 && above < 1e-4, "SPLIT does not send the low keys to the lower manual", above, 0);
        // a held note survives an organ change and is released by its key
        Engine f; fresh (f, { { P_leslie, 0 } });
        auto y = renderMono (f, 2.0, { { 0.0, [] (Engine& en) { en.noteOn (0, 60, 0.8f); } },
                                       { 0.5, [] (Engine& en) { en.setParam (P_organ, FARFISA); } },
                                       { 1.0, [] (Engine& en) { en.noteOff (0, 60); } } });
        const double during = rms (y, (size_t) (0.8 * FS), 4800), after = rms (y, (size_t) (1.6 * FS), 4800);
        std::printf ("     organ change with a key held: during %.4f, after release %.7f\n", during, after);
        check (during > 1e-3 && after < 1e-5, "a held key is lost or stuck across an organ change", after, 0);
    }

    head ("silence in, silence out; no denormals after a note");
    {
        Engine e; fresh (e);
        auto x = renderMono (e, 1.0);
        double mx = 0; for (float v : x) mx = std::max (mx, (double) std::fabs (v));
        check (mx == 0.0, "a fresh organ is not silent", mx, 0);
        Engine f; fresh (f);
        auto t0 = std::chrono::steady_clock::now();
        auto y = renderMono (f, 12.0, { { 0.0, [] (Engine& en) { en.noteOn (0, 60, 0.8f); } }, { 0.5, [] (Engine& en) { en.noteOff (0, 60); } } });
        double tail = 0; for (size_t i = (size_t) (10 * FS); i < y.size(); ++i) tail = std::max (tail, (double) std::fabs (y[i]));
        const double secs = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
        std::printf ("     tail 10-12 s after the key %.2e, 12 s rendered in %.2f s\n", tail, secs);
        check (tail < 1e-6, "the organ does not fall silent after a key", tail, 0);
    }

    head ("bounded over random registrations");
    {
        Rng r (1234);
        double worst = 0; bool finite = true;
        for (int t = 0; t < 60; ++t)
        {
            Engine e; e.prepare (FS, B);
            for (int i = 0; i < firstPipeParam(); ++i)
            {
                const ParamSpec& s = paramSpecs()[i];
                if (i == P_volume || i == P_transpose || i == P_split || i == P_bend_range || i == P_swell) continue;
                e.setParam (i, s.lo + (float) r.uni() * (s.hi - s.lo));
            }
            e.setParam (P_organ, (float) (t % 3));
            auto x = renderMono (e, 1.0, { { 0.0, [] (Engine& en) { for (int n : { 36, 48, 55, 60, 64, 67, 72, 76, 79, 84 }) en.noteOn (0, n, 1.0f); en.noteOn (1, 52, 1); en.noteOn (2, 36, 1); } } });
            for (float v : x) { if (! std::isfinite (v)) finite = false; worst = std::max (worst, (double) std::fabs (v)); }
        }
        std::printf ("     worst peak over 60 random organs, ten-key chords: %.2f dBFS\n", db (worst));
        check (finite, "a random registration produced a non-finite sample");
        check (worst < 2.0, "a random registration ran away", worst, 1);
    }

    head ("the factory patches name only real parameters");
    {
        int unknown = 0;
        std::vector<float> v (NUM_PARAMS);
        for (int i = 0; i < numFactory(); ++i)
        {
            const int u = applyFactory (i, v.data());
#ifdef OD_NO_PIPES
            if (std::string (factoryGroup (i)) == "PIPES") continue;
#endif
            if (u) { std::printf ("     %s names %d unknown parameters\n", factoryName (i), u); unknown += u; }
        }
        check (unknown == 0, "a factory patch names a parameter that does not exist", unknown, 0);
    }

    head ("gain neutral: DRIVE and the LESLIE change the colour, not the loudness (the owner, 2026-12-11)");
    {
        auto lvl = [] (std::vector<std::pair<int, float>> ps, std::vector<int> notes) {
            Engine e; fresh (e, ps);
            std::vector<float> R;
            auto M = renderMono (e, 2.5, { { 0.0, [notes] (Engine& en) { for (int n : notes) en.noteOn (0, n, 0.8f); } } }, &R);
            // loudness as heard (BS.1770): each channel K-weighted (a +4 dB shelf above 1.7 kHz, a high-pass at 38 Hz),
            // the channels' powers added - not the mono sum, where the Leslie's two microphones partly cancel
            double ss = 0;
            for (int c = 0; c < 2; ++c)
            {
                Biquad hs, hp; hs.set (Biquad::HISHELF, 1681, 0.7071, 4.0, FS); hp.set (Biquad::HP, 38, 0.5, 0, FS);
                for (size_t i = 0; i < M.size(); ++i)
                {
                    const float v = c ? R[i] : 2 * M[i] - R[i];
                    const double k = hp.tick (hs.tick (v));
                    if (i >= (size_t) FS) ss += 0.5 * k * k;
                }
            }
            return 10 * std::log10 (ss / (double) (M.size() - (size_t) FS) + 1e-30);
        };
        double worst = 0;
        struct C { std::vector<std::pair<int, float>> p; std::vector<int> notes; };
        const std::vector<C> cs = {
            { { { P_leslie, 0 } }, { 60 } },
            { { { P_leslie, 0 } }, { 48, 52, 55, 60 } },
            { { { P_leslie, 0 }, { P_u4, 8 }, { P_u5, 8 }, { P_u6, 8 }, { P_u7, 8 }, { P_u8, 8 }, { P_u9, 8 } }, { 48, 52, 55, 60, 64 } },
            { { { P_leslie, 0 }, { P_swell, 0.4f } }, { 48, 52, 55, 60 } },
            { { { P_leslie, 0 }, { P_organ, FARFISA } }, { 48, 52, 55, 60 } },
            { { { P_leslie, 0 }, { P_organ, VOX } }, { 48, 52, 55, 60 } } };
        for (auto& c : cs)
            for (float d : { 0.3f, 0.6f, 1.0f })
            {
                auto p0 = c.p; p0.push_back ({ P_drive, 0 }); auto p1 = c.p; p1.push_back ({ P_drive, d });
                worst = std::max (worst, std::fabs (lvl (p1, c.notes) - lvl (p0, c.notes)));
            }
        std::printf ("     DRIVE 0.3 / 0.6 / 1 against 0, six registrations and levels: worst %.2f dB\n", worst);
        check (worst < 1.0, "DRIVE changes the loudness", worst, 1);
        double lw = 0;
        for (int organ : { TONEWHEEL, FARFISA, VOX })
        {
            const double off = lvl ({ { P_organ, (float) organ }, { P_leslie, 0 } }, { 48, 55, 60, 64, 67 });
            const double on  = lvl ({ { P_organ, (float) organ }, { P_leslie, 1 } }, { 48, 55, 60, 64, 67 });
            std::printf ("     organ %d: LESLIE on - off %+.2f dB\n", organ, on - off);
            lw = std::max (lw, std::fabs (on - off));
        }
        check (lw < 1.5, "switching the LESLIE on changes the loudness", lw, 1.5);
    }

    head ("the spring: it rings after the key, it is not there at 0, and it cannot run away");
    {
        auto tail = [] (float mix, float dwell, double sec, double* peak) {
            Engine e; fresh (e, { { P_organ, VOX }, { P_leslie, 0 }, { P_drive, 0 }, { P_spring, mix }, { P_spring_dwell, dwell } });
            auto x = renderMono (e, sec, { { 0.0, [] (Engine& en) { for (int n : { 48, 52, 55, 60 }) en.noteOn (0, n, 1.0f); } },
                                           { 0.5, [] (Engine& en) { for (int n : { 48, 52, 55, 60 }) en.noteOff (0, n); } } });
            if (peak) { *peak = 0; for (float v : x) *peak = std::max (*peak, (double) std::fabs (v)); }
            return db (rms (x, (size_t) (0.75 * FS), (size_t) (0.5 * FS)));
        };
        const double off = tail (0, 0.5f, 1.5, nullptr), on = tail (0.6f, 0.5f, 1.5, nullptr);
        double pk = 0; tail (1.0f, 1.0f, 12.0, &pk);
        std::printf ("     after the chord: spring 0 %.1f dB, spring 0.6 %.1f dB; full spring and dwell for 12 s peak %.2f\n", off, on, pk);
        check (off < -100, "with SPRING at 0 the organ still rings after the key", off, -100);
        check (on > -50, "the spring does not ring after the key", on, -50);
        check (pk < 1.0 && std::isfinite (pk), "the spring runs away at full dwell", pk, 1);
    }

    head ("cost (48 kHz, 256-sample blocks)");
    {
        auto cost = [] (std::vector<std::pair<int, float>> ps, std::vector<int> notes) {
            Engine e; fresh (e, ps);
            renderMono (e, 0.2, { { 0.0, [notes] (Engine& en) { for (int n : notes) en.noteOn (0, n, 0.8f); en.noteOn (1, 48, 0.8f); en.noteOn (2, 36, 0.8f); } } });
            auto t0 = std::chrono::steady_clock::now();
            renderMono (e, 4.0);
            return 100 * std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / 4.0;
        };
        const std::vector<int> chord = { 48, 52, 55, 60, 64, 67, 72, 76, 79, 84 };
        const double tw = cost ({ { P_u4, 8 }, { P_u5, 8 }, { P_u6, 8 }, { P_u7, 8 }, { P_u8, 8 }, { P_u9, 8 }, { P_perc, 1 }, { P_leak, 1 }, { P_age, 1 }, { P_drive, 0.5f } }, chord);
        const double ff = cost ({ { P_organ, FARFISA }, { P_ff_t0, 1 }, { P_ff_t1, 1 }, { P_ff_t2, 1 }, { P_ff_t3, 1 }, { P_ff_t4, 1 }, { P_ff_t5, 1 }, { P_ff_t6, 1 }, { P_ff_t7, 1 }, { P_ff_t8, 1 }, { P_ff_vib, 2 } }, chord);
        const double vx = cost ({ { P_organ, VOX }, { P_vx_16, 8 }, { P_vx_iv, 8 }, { P_vx_sine, 8 } }, chord);
        std::printf ("     ten keys + lower + pedal, everything on: tonewheel %.1f %%  Farfisa %.1f %%  Vox %.1f %% of one core\n", tw, ff, vx);
        check (tw < 15 && ff < 15 && vx < 15, "an organ costs more than 15 % of a core", std::max (tw, std::max (ff, vx)), 15);
    }

    head ("the master ceiling: transparent below -2 dBFS, and the loudest organ stays under full scale");
    {
        // a pipe tutti peaks above full scale by itself (192 pipes sum like noise); the master holds it
        std::vector<float> v (NUM_PARAMS);
        int full = -1; for (int i = 0; i < numFactory(); ++i) if (std::string (factoryName (i)) == "FULL ORGAN") full = i;
        Engine e; e.prepare (FS, B);
        applyFactory (full, v.data());
        for (int i = 0; i < NUM_PARAMS; ++i) e.setParam (i, v[i]);
        e.setParam (P_volume, 6);                       // the hottest the panel allows
        auto x = renderMono (e, 3.0, { { 0.0, [] (Engine& en) { for (int n : { 48, 52, 55, 60, 64, 67, 72, 76 }) en.noteOn (0, n, 1.0f);
                                                                for (int n : { 36, 43 }) en.noteOn (2, n, 1.0f); } } });
        double pk = 0; for (float s : x) pk = std::max (pk, (double) std::fabs (s));
        std::printf ("     FULL ORGAN, eight keys and two pedals at VOLUME +6 dB: peak %.2f dBFS\n", db (pk));
        check (pk <= 1.0, "the master ceiling lets the full organ past full scale", pk, 1);
        // below the knee it is not there at all
        Engine q; fresh (q, cleanTW ({ { P_u3, 8 } }));
        q.setParam (P_volume, 0);
        auto y = renderMono (q, 1.0, { { 0.0, [] (Engine& en) { en.noteOn (0, 69, 0.8f); } } });
        double py = 0; for (float s : y) py = std::max (py, (double) std::fabs (s));
        std::printf ("     one sine at %.1f dBFS passes the ceiling untouched\n", db (py));
        check (py < 0.79, "the probe tone is above the ceiling's knee", py, 0.79);
    }

    head ("TRANSPOSE moves a held key at once (owner, 2026-12-12: it waited for the next key)");
    {
        Engine e; fresh (e, cleanTW ({ { P_u3, 8 } }));
        auto y = renderMono (e, 1.6, { { 0.0, [] (Engine& en) { en.noteOn (0, 57, 0.8f); } },
                                       { 0.8, [] (Engine& en) { en.setParam (P_transpose, 12); } } });
        const size_t n = (size_t) (0.4 * FS), a0 = (size_t) (0.3 * FS), a1 = (size_t) (1.15 * FS);
        const double before = amp (y, a0, n, 220) / (amp (y, a0, n, 440) + 1e-12), after = amp (y, a1, n, 440) / (amp (y, a1, n, 220) + 1e-12);
        std::printf ("     a held A3: 220 Hz over 440 Hz before %.1f dB, 440 over 220 after TRANSPOSE +12 %.1f dB\n", db (before), db (after));
        check (before > 10 && after > 10, "a held key did not move with TRANSPOSE", db (after), 10);
    }

#ifndef OD_NO_PIPES
    head ("PIPES (Fable's bench, the quick run)");
    {
        const int f = pb::runPipesBench (true);
        ++nChecks; if (f) { ++nFails; std::printf ("  FAIL  the PIPES bench reports %d failures\n", f); }
    }
#endif

    std::printf ("\n%d checks, %d failed - %s\n", nChecks, nFails, nFails ? "FAILURES" : "ALL CLEAR");
    return nFails ? 1 : 0;
}
