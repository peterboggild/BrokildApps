// LEGION review 2026-12-30 - the SHIPPED engine, measured.
//
//   legionreview <section>      steady | detail | formant | vibrato | transient |
//                               sibilant | rough | f0 | humanise | cpu | rates | all
//
// Asserts nothing: it prints numbers for REVIEW-2026-12-30.md.

#include "../../engine/legion_harmonizer.h"
#include "sections.h"

#include <chrono>
#include <cstring>

using namespace rv;

namespace
{

// the engine's own f0 estimate and what it does to the envelope order
void secF0 (double fs)
{
    std::printf ("\n== THE ENGINE'S F0 ESTIMATE (cepstral peak; sizes the envelope lifter) ==\n");
    std::printf ("vowel   f0  detail | median err | within 3 %% | octave low | octave high | other | fallback (voiced<0.15)\n");
    const double f0s[] = { 80, 110, 150, 220, 330, 440, 600, 800, 950 };
    for (int vi = 0; vi < 3; ++vi)
    {
        const Vowel v = vi == 0 ? vowelA() : (vi == 1 ? vowelI() : vowelU());
        for (double f0 : f0s)
            for (int d = 1; d < 2; ++d)
            {
                const int N = d == 0 ? 1024 : (d == 1 ? 2048 : 4096), hop = N / 8;
                const int n = (int) (1.5 * fs);
                std::vector<float> x;
                SingOpts o; o.breath = 0.01;
                sing (x, vibF0 (n, fs, f0, 5.5, 30), fs, v, o);
                legion::Fft fft; fft.prepare (4096);
                legion::Analyser an; an.prepare (4096, &fft);
                std::vector<float> fr ((size_t) N);
                std::vector<double> errs;
                int ok = 0, lo = 0, hi = 0, other = 0, fb = 0, tot = 0;
                for (int s = (int) (0.3 * fs); s + N < n; s += hop)
                {
                    for (int i = 0; i < N; ++i) fr[(size_t) i] = x[(size_t) (s + i)] * (float) (0.5 - 0.5 * std::cos (2 * kPi * i / N));
                    an.analyse (fr.data(), N, hop, fs);
                    const auto& f = an.frame();
                    ++tot;
                    if (! (f.f0 > 0 && f.voiced > 0.15f)) { ++fb; continue; }
                    const double r = f.f0 / f0;
                    errs.push_back (1200 * std::log2 (r));
                    if (std::abs (r - 1) < 0.04) ++ok;
                    else if (std::abs (r - 0.5) < 0.03 || std::abs (r - 1.0 / 3) < 0.02 || std::abs (r - 0.25) < 0.02) ++lo;
                    else if (std::abs (r - 2) < 0.1 || std::abs (r - 3) < 0.15) ++hi;
                    else ++other;
                }
                std::sort (errs.begin(), errs.end());
                const double med = errs.empty() ? 0 : errs[errs.size() / 2];
                std::printf ("  %c   %4.0f %-7s | %+8.0f ct | %5.1f %%    | %5.1f %%    | %5.1f %%     | %5.1f %% | %5.1f %%\n",
                             "aiu"[vi], f0, detailName (d), med, 100.0 * ok / tot, 100.0 * lo / tot, 100.0 * hi / tot, 100.0 * other / tot, 100.0 * fb / tot);
            }
    }
}

void secHumanise (double fs)
{
    std::printf ("\n== HUMANISE at 100 %% ==\n");
    //  (a) what one voice actually does: a 440 Hz sine in, unison out
    for (int d = 0; d < 3; ++d)
    {
        const int n = (int) (24.0 * fs);
        std::vector<float> in ((size_t) n), out;
        for (int i = 0; i < n; ++i) in[(size_t) i] = (float) (0.3 * std::sin (2 * kPi * 440.0 * i / fs));
        Shift s; s.humanize = 1.0; s.detail = d;
        runEngine<legion::Harmonizer, legion::Params> (in, s, fs, out);
        const int w = (int) (0.05 * fs);
        std::vector<double> ph, lv;
        for (int a = (int) (1.0 * fs); a + w <= n - (int) (0.5 * fs); a += w)
        {
            double re = 0, im = 0;
            for (int i = 0; i < w; ++i)
            {
                const double h = 0.5 - 0.5 * std::cos (2 * kPi * (i + 0.5) / w);
                const double t = 2 * kPi * 440.0 * (a + i) / fs;
                re += h * out[(size_t) (a + i)] * std::cos (t); im -= h * out[(size_t) (a + i)] * std::sin (t);
            }
            ph.push_back (std::atan2 (im, re));
            lv.push_back (dB (std::sqrt (re * re + im * im)));
        }
        double e = 0, mx = 0; int c = 0;
        std::vector<double> cents;
        for (size_t i = 1; i < ph.size(); ++i)
        {
            double dp = ph[i] - ph[i - 1];
            while (dp > kPi) dp -= 2 * kPi;
            while (dp < -kPi) dp += 2 * kPi;
            const double df = dp / (2 * kPi * 0.05);
            const double ct = 1200 * std::log2 (1 + df / 440.0);
            cents.push_back (ct); e += ct * ct; mx = std::max (mx, std::abs (ct)); ++c;
        }
        //  wander rate: zero crossings of the cents track
        int zc = 0; for (size_t i = 1; i < cents.size(); ++i) if ((cents[i] > 0) != (cents[i - 1] > 0)) ++zc;
        double lm = 0; for (double v : lv) lm += v; lm /= lv.size();
        double ls = 0, lmx = 0; for (double v : lv) { ls += (v - lm) * (v - lm); lmx = std::max (lmx, std::abs (v - lm)); }
        std::printf ("  %-7s: detune rms %4.2f ct, worst %4.1f ct (doc says +-14), about %.1f swings/s | level std %4.2f dB, worst %4.2f dB (doc says +-1.3)\n",
                     detailName (d), std::sqrt (e / c), mx, 0.5 * zc / (cents.size() * 0.05), std::sqrt (ls / lv.size()), lmx);
    }
    //  (b) two voices on the SAME interval, hard left and right: are they two singers?
    for (double hum : { 0.0, 0.5, 1.0 })
    {
        const int n = (int) (8.0 * fs);
        std::vector<float> in;
        sing (in, vibF0 (n, fs, 180, 5.3, 35), fs, vowelA());
        legion::Harmonizer h; h.setDetail (1); h.prepare (fs, 256);
        legion::Params p;
        for (int v = 0; v < 2; ++v) { p.v[v].on = true; p.v[v].semitones = 7; p.v[v].pan = v == 0 ? -1.0f : 1.0f; }
        p.humanize = (float) hum;
        std::vector<float> L ((size_t) n), R ((size_t) n), dl ((size_t) n), dr ((size_t) n);
        for (int i = 0; i < n; i += 256) { const int m = std::min (256, n - i); h.process (p, in.data() + i, in.data() + i, m, L.data() + i, R.data() + i, dl.data() + i, dr.data() + i); }
        const int a = (int) (2.0 * fs), len = (int) (5.0 * fs);
        double best = -2, c0 = 0; int bl = 0;
        for (int lag = -(int) (0.03 * fs); lag <= (int) (0.03 * fs); lag += 4)
        {
            double xy = 0, xx = 0, yy = 0;
            for (int i = a; i < a + len; i += 3) { const double x = L[(size_t) i], y = R[(size_t) (i + lag)]; xy += x * y; xx += x * x; yy += y * y; }
            const double c = xy / std::sqrt (xx * yy + 1e-30);
            if (lag == 0) c0 = c;
            if (c > best) { best = c; bl = lag; }
        }
        std::vector<float> sum ((size_t) n);
        for (int i = 0; i < n; ++i) sum[(size_t) i] = L[(size_t) i] + R[(size_t) i];
        std::printf ("  two voices at +7, HUMANISE %3.0f %%: L/R correlation %.3f at lag 0, best %.3f at %+.1f ms | mono sum level flutter %4.2f dB (one voice: %4.2f)\n",
                     hum * 100, c0, best, bl / fs * 1000.0, levelMod (sum.data() + a, len, fs, 180 * 1.498), levelMod (L.data() + a, len, fs, 180 * 1.498));
    }
}

void secCpu (double fs)
{
    std::printf ("\n== COST (one core, this machine) ==\n");
    const int n = (int) (10.0 * fs);
    std::vector<float> in;
    sing (in, vibF0 (n, fs, 180, 5.3, 35), fs, vowelA());
    for (int voices : { 1, 4 })
        for (int d = 0; d < 3; ++d)
        {
            legion::Harmonizer h; h.setDetail (d); h.prepare (fs, 256);
            legion::Params p;
            for (int v = 0; v < voices; ++v) { p.v[v].on = true; p.v[v].semitones = (float) (3 + 4 * v); }
            std::vector<float> L (256), R (256), dl (256), dr (256);
            const auto t0 = std::chrono::steady_clock::now();
            for (int i = 0; i + 256 <= n; i += 256) h.process (p, in.data() + i, in.data() + i, 256, L.data(), R.data(), dl.data(), dr.data());
            const double sec = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
            std::printf ("  %d voice(s), %-7s: %5.2f %% of a core, latency %5.1f ms\n", voices, detailName (d), 100.0 * sec / 10.0, 1000.0 * h.latencySamples() / fs);
        }
}

} // namespace

int main (int argc, char** argv)
{
    flushDenormals();
    const std::string sec = argc > 1 ? argv[1] : "all";
    const double fs = 48000.0;
    const ShiftFn fn = makeFn<legion::Harmonizer, legion::Params>();
    auto want = [&] (const char* s) { return sec == "all" || sec == s; };

    if (want ("steady"))    secSteady (fn, "shipped", fs);
    if (want ("detail"))    secDetail (fn, "shipped", fs);
    if (want ("formant"))   secFormant (fn, "shipped", fs);
    if (want ("vibrato"))   secVibrato (fn, "shipped", fs);
    if (want ("transient")) secTransient (fn, "shipped", fs);
    if (want ("sibilant"))  secSibilant (fn, "shipped", fs);
    if (want ("rough"))     secRough (fn, "shipped", fs);
    if (want ("f0"))        secF0 (fs);
    if (want ("humanise"))  secHumanise (fs);
    if (want ("cpu"))       secCpu (fs);
    if (want ("rates"))     { secSteady (fn, "shipped 44.1k", 44100.0, true); secSteady (fn, "shipped 96k", 96000.0, true); }
    std::printf ("\ndone: %s\n", sec.c_str());
    return 0;
}
