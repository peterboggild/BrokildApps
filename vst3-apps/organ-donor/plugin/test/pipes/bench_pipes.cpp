/*  ORGAN DONOR / PIPES - the bench.  It measures the claims of ORGAN-DONOR-DESIGN.md section 5:
    the pitch and footage of every stop, pure mutations, the temperaments, how the pipes speak, the wind, the
    tremulant, where the pipes stand, the swell box, the building's decay, silence, bounds, level and cost.

    Build: plugin/test/pipes/CMakeLists.txt.   odpipestest [--quick]
    The main bench can include this file with OD_PIPES_BENCH_NO_MAIN defined and call runPipesBench().                */

#include "pipes_testkit.h"
#include <chrono>
#include <cstdarg>
#include <xmmintrin.h>
#include <pmmintrin.h>

namespace pb {
using namespace pk;

static int g_pass = 0, g_fail = 0;
static void check (bool ok, const char* fmt, ...)
{
    char buf[512];
    va_list ap; va_start (ap, fmt); std::vsnprintf (buf, sizeof (buf), fmt, ap); va_end (ap);
    std::printf ("  %s  %s\n", ok ? "ok  " : "FAIL", buf);
    if (ok) ++g_pass; else ++g_fail;
}

static double keyHz (int note) { return 440.0 * std::pow (2.0, (note - 69) / 12.0); }

struct StopExpect { int id; double harm; };   // harmonics of the 8' pitch; mixtures are checked apart
static const StopExpect kStops[] =
{
    { pp_gt_bourdon16, 0.5 }, { pp_gt_princ8, 1 }, { pp_gt_flute8, 1 }, { pp_gt_gamba8, 1 }, { pp_gt_octave4, 2 },
    { pp_gt_flute4, 2 }, { pp_gt_twelfth, 3 }, { pp_gt_fifteenth, 4 }, { pp_gt_trumpet8, 1 },
    { pp_sw_gedackt8, 1 }, { pp_sw_salicional8, 1 }, { pp_sw_princ4, 2 }, { pp_sw_nazard, 3 }, { pp_sw_flautino2, 4 },
    { pp_sw_tierce, 5 }, { pp_sw_oboe8, 1 }, { pp_sw_trompette8, 1 },
    { pp_pd_untersatz32, 0.25 }, { pp_pd_princ16, 0.5 }, { pp_pd_subbass16, 0.5 }, { pp_pd_octave8, 1 },
    { pp_pd_choral4, 2 }, { pp_pd_posaune16, 0.5 }, { pp_pd_trumpet8, 1 },
};

/** A steady note of one stop, dry, nothing random; returns the left channel after the pipe has settled. */
static std::vector<float> steady (int stop, int note, double fs = 48000.0, double seconds = 3.4)
{
    Organ o (fs);
    o.stopsOff(); o.lab(); o.set (pp_width, 0.0f); o.set (stop, 1);
    o.on (manualOfStop (stop), note);
    o.run (0.9);
    const size_t a = o.pos();
    o.run (seconds);
    return std::vector<float> (o.L.begin() + (long long) a, o.L.end());
}

/** The envelope of the component at f: |x * e^{-i 2 pi f t}| averaged over `per` periods, sampled every hop. */
static std::vector<double> track (const std::vector<float>& x, double fs, double f, int per, int hop)
{
    const int W = std::max (8, (int) std::lround (per * fs / f));
    std::vector<double> e;
    const double pi2 = 6.283185307179586;
    for (size_t s = 0; s + (size_t) W < x.size(); s += (size_t) hop)
    {
        double re = 0, im = 0;
        for (int i = 0; i < W; ++i)
        {
            const double w = 0.5 - 0.5 * std::cos (pi2 * i / W);
            const double ph = pi2 * f * (double) (s + (size_t) i) / fs;
            re += x[s + (size_t) i] * w * std::cos (ph); im -= x[s + (size_t) i] * w * std::sin (ph);
        }
        e.push_back (4.0 * std::sqrt (re * re + im * im) / W);
    }
    return e;
}

static double timeTo (const std::vector<double>& e, double frac, double hopSec)
{
    double fin = 0; const size_t n = e.size();
    for (size_t i = n - n / 8; i < n; ++i) fin += e[i];
    fin /= (double) (n / 8);
    for (size_t i = 0; i < n; ++i) if (e[i] >= frac * fin) return (double) i * hopSec;
    return -1.0;
}

// =====================================================================================================================
static void testTuning()
{
    std::printf ("\n[1] every stop: its pitch and footage (middle C, dry, tuning age 0)\n");
    const size_t N = 131072;
    double worst = 0;
    for (const auto& s : kStops)
    {
        const int m = manualOfStop (s.id), note = 60;
        const auto x = steady (s.id, note);
        const auto sp = spectrum (x, 0, N);
        const double want = keyHz (note) * s.harm;
        double lv = 0;
        const double f = peakFreq (sp, 48000.0, want * 0.97, want * 1.03, &lv);
        // nothing may sound below the stop's own pitch
        double below = 0; peakFreq (sp, 48000.0, 8.0, want * 0.9, &below);
        const double c = cents (f, want);
        worst = std::max (worst, std::fabs (c));
        check (std::fabs (c) < 0.5 && lv > 1e-4 && below < lv * 0.003,
               "%-18s %9.3f Hz, want %9.3f (%+.3f cents), level %6.1f dB, below it %6.1f dB", info (s.id).label, f, want, c, db (lv), db (below / lv));
        (void) m;
    }
    std::printf ("      worst %.3f cents\n", worst);

    // mutations are tuned pure to the unison, not tempered: the twelfth is 3.000 x, the tierce 5.000 x
    {
        const auto sp = spectrum (steady (pp_gt_twelfth, 60), 0, N);
        const double f = peakFreq (sp, 48000.0, 770, 800);
        check (std::fabs (cents (f, 3.0 * keyHz (60))) < 0.3 && std::fabs (cents (f, keyHz (79))) > 1.5,
               "TWELFTH is pure: %.3f Hz = %+.2f cents from 3 x C4, %+.2f cents from equal-tempered G5", f, cents (f, 3 * keyHz (60)), cents (f, keyHz (79)));
        const auto s2 = spectrum (steady (pp_sw_tierce, 60), 0, N);
        const double f2 = peakFreq (s2, 48000.0, 1290, 1330);
        check (std::fabs (cents (f2, 5.0 * keyHz (60))) < 0.3 && std::fabs (cents (f2, keyHz (88))) > 10.0,
               "TIERCE is pure: %.3f Hz = %+.2f cents from 5 x C4, %+.2f cents from equal-tempered E6", f2, cents (f2, 5 * keyHz (60)), cents (f2, keyHz (88)));
    }

    // the mixtures: four (three) ranks at the pitches of their break
    {
        const auto sp = spectrum (steady (pp_gt_mixture, 60), 0, N);
        static const double h[4] = { 3, 4, 6, 8 };
        bool ok = true; double w = 0;
        for (double k : h) { double lv; const double f = peakFreq (sp, 48000.0, keyHz (60) * k * 0.985, keyHz (60) * k * 1.015, &lv); w = std::max (w, std::fabs (cents (f, keyHz (60) * k))); ok = ok && lv > 3e-4; }
        check (ok && w < 0.5, "MIXTURE IV at C4 sounds 2 2/3, 2, 1 1/3, 1 (worst %.3f cents)", w);
        const auto lo = spectrum (steady (pp_gt_mixture, 36), 0, N);
        double lv6, lv3; peakFreq (lo, 48000.0, keyHz (36) * 6 * 0.99, keyHz (36) * 6 * 1.01, &lv6); peakFreq (lo, 48000.0, keyHz (36) * 3 * 0.99, keyHz (36) * 3 * 1.01, &lv3);
        check (lv6 > 3e-4 && lv3 < lv6 * 0.01, "MIXTURE IV breaks back: at C2 its lowest rank is 1 1/3 (%.1f dB), no 2 2/3 (%.1f dB)", db (lv6), db (lv3));
        const auto sc = spectrum (steady (pp_sw_scharf, 60), 0, N);
        static const double hs[3] = { 4, 6, 8 };
        ok = true; w = 0;
        for (double k : hs) { double lv; const double f = peakFreq (sc, 48000.0, keyHz (60) * k * 0.985, keyHz (60) * k * 1.015, &lv); w = std::max (w, std::fabs (cents (f, keyHz (60) * k))); ok = ok && lv > 2e-4; }
        check (ok && w < 0.5, "SCHARF III at C4 sounds 2, 1 1/3, 1 (worst %.3f cents)", w);
    }

    // a stopped pipe has almost no even harmonics; an open one has
    {
        const auto g = spectrum (steady (pp_sw_gedackt8, 60), 0, N);
        double h1, h2, h3; peakFreq (g, 48000.0, 255, 268, &h1); peakFreq (g, 48000.0, 515, 532, &h2); peakFreq (g, 48000.0, 775, 795, &h3);
        const auto pr = spectrum (steady (pp_gt_princ8, 60), 0, N);
        double p1, p2; peakFreq (pr, 48000.0, 255, 268, &p1); peakFreq (pr, 48000.0, 515, 532, &p2);
        check (db (h2 / h3) < -12.0 && db (p2 / p1) > -9.0, "GEDACKT: 2nd harmonic %.1f dB under the 3rd; PRINCIPAL: 2nd only %.1f dB under the 1st", -db (h2 / h3), -db (p2 / p1));
        const auto vc = spectrum (steady (pp_sw_celeste8, 60), 0, N);
        const double fc = peakFreq (vc, 48000.0, 255, 268);
        check (std::fabs (cents (fc, keyHz (60)) - 8.0) < 0.3, "VOIX CELESTE is tuned %.2f cents sharp (beats %.2f Hz against the salicional at C4)", cents (fc, keyHz (60)), fc - keyHz (60));
    }

    // temperaments, A stays at 440
    {
        static const char* nm[5] = { "EQUAL", "WERCKMEISTER", "KIRNBERGER", "VALLOTTI", "MEANTONE" };
        static const double wantC[5] = { 0, 11.730, 10.265, 5.865, 10.265 };       // C against equal temperament, A = 0
        static const double wantE[5] = { 0, 1.955, -3.421, -1.955, -3.421 };
        for (int t = 0; t < 5; ++t)
        {
            double got[3]; const int notes[3] = { 69, 60, 64 };
            for (int k = 0; k < 3; ++k)
            {
                Organ o; o.stopsOff(); o.lab(); o.set (pp_width, 0); o.set (pp_gt_princ8, 1); o.set (pp_temper, (float) t);
                o.on (0, notes[k]); o.run (0.9); const size_t a = o.pos(); o.run (3.0);
                const auto sp = spectrum (o.L, a, N);
                got[k] = cents (peakFreq (sp, 48000.0, keyHz (notes[k]) * 0.97, keyHz (notes[k]) * 1.03), keyHz (notes[k]));
            }
            check (std::fabs (got[0]) < 0.3 && std::fabs (got[1] - wantC[t]) < 0.3 && std::fabs (got[2] - wantE[t]) < 0.3,
                   "%-12s A %+.2f  C %+.2f (want %+.2f)  E %+.2f (want %+.2f) cents", nm[t], got[0], got[1], wantC[t], got[2], wantE[t]);
        }
    }

    // other sample rates
    for (double fs : { 44100.0, 96000.0 })
    {
        const auto x = steady (pp_gt_princ8, 69, fs);
        const auto sp = spectrum (x, 0, N);
        const double f = peakFreq (sp, fs, 430, 450);
        check (std::fabs (cents (f, 440.0)) < 0.3, "at %.0f Hz the PRINCIPAL's A is %.4f Hz (%+.3f cents)", fs, f, cents (f, 440.0));
    }
}

// =====================================================================================================================
static void speech (int stop, int note, float chiff, double& t90f, double& t90h, double harm, double* burstDb = nullptr)
{
    Organ o; o.stopsOff(); o.lab(); o.set (pp_width, 0); o.set (stop, 1); o.set (pp_chiff, chiff);
    o.on (manualOfStop (stop), note); o.run (1.6);
    const double f = keyHz (note) * harm;
    const int hop = 24; const double hs = hop / 48000.0;
    const int oddStep = (stop == pp_sw_gedackt8 || stop == pp_pd_subbass16 || stop == pp_gt_bourdon16) ? 3 : 2;
    t90f = timeTo (track (o.L, 48000.0, f, 4, hop), 0.9, hs);
    t90h = timeTo (track (o.L, 48000.0, f * oddStep, 4 * oddStep, hop), 0.9, hs);
    if (burstDb)
    {
        // what is in the first 60 ms that is NOT a harmonic of the note
        const size_t N = 4096; const auto sp = spectrum (o.L, 0, N);
        double inh = 0, all = 0;
        for (size_t k = 3; k < N / 2; ++k)
        {
            const double fr = k * 48000.0 / N, r = fr / f, d = std::fabs (r - std::round (r)) * f;
            all += sp[k] * sp[k];
            if (d > 2.5 * 48000.0 / N && fr < 6000) inh += sp[k] * sp[k];
        }
        *burstDb = 10.0 * std::log10 ((inh + 1e-30) / (all + 1e-30));
    }
}

static void testSpeech()
{
    std::printf ("\n[2] how the pipes speak (time to 90 %% of the settled level, from the key)\n");
    double f, h, f2, h2, b1, b0;
    speech (pp_gt_princ8, 60, 0.5f, f, h, 1);
    const double per = 1000.0 / keyHz (60);
    check (f > 0.050 && f < 0.160 && h > 0 && h < f - 0.020,
           "PRINCIPAL 8 C4: fundamental %.0f ms (%.0f periods), 2nd harmonic %.0f ms: the harmonics lead", f * 1e3, f * 1e3 / per, h * 1e3);
    const double fPrinc = f;
    speech (pp_sw_gedackt8, 72, 1.0f, f, h, 1, &b1);
    speech (pp_sw_gedackt8, 72, 0.0f, f2, h2, 1, &b0);
    speech (pp_sw_gedackt8, 60, 0.5f, f, h, 1);
    check (f > 0.030 && f < 0.120 && h < f, "GEDACKT 8 C4: fundamental %.0f ms, 3rd harmonic %.0f ms", f * 1e3, h * 1e3);
    check (b1 > b0 + 5.0 && b1 > -27.0, "chiff: in the first 85 ms the sound that is not a harmonic is %.1f dB of the whole at SPEECH 100 %%, %.1f dB at 0 %%", b1, b0);
    speech (pp_gt_trumpet8, 60, 0.5f, f, h, 1);
    check (f < fPrinc * 0.75 && f > 0.010, "TRUMPET 8 C4 speaks in %.0f ms, quicker than the principal (%.0f ms)", f * 1e3, fPrinc * 1e3);
    speech (pp_pd_subbass16, 36, 0.5f, f, h, 0.5);
    double ft, ht; speech (pp_gt_fifteenth, 72, 0.5f, ft, ht, 4);
    check (f > 0.150 && f < 0.450 && ft < 0.050, "big pipes are slow: SUBBASS 16 C1 %.0f ms, FIFTEENTH 2 at C5 %.0f ms", f * 1e3, ft * 1e3);

    // the first 60 ms of a GEDACKT, 5 ms at a time, against the settled tone
    for (float c : { 0.0f, 0.5f, 1.0f })
    {
        Organ o; o.stopsOff(); o.lab(); o.set (pp_width, 0); o.set (pp_sw_gedackt8, 1); o.set (pp_chiff, c);
        o.on (1, 60); o.run (1.5);
        const double st = rms (o.L, 48000, 72000);
        std::printf ("      SPEECH %3.0f %%:", c * 100.0);
        for (int k = 0; k < 12; ++k) std::printf (" %5.1f", db (rms (o.L, (size_t) k * 240, (size_t) (k + 1) * 240) / st));
        std::printf ("  dB\n");
    }

    // the release: the pipe rings down and its pitch falls as the wind leaves it
    {
        Organ o; o.stopsOff(); o.lab(); o.set (pp_width, 0); o.set (pp_gt_princ8, 1); o.set (pp_chiff, 0.5f);
        o.on (0, 48); o.run (1.0); const size_t a = o.pos(); o.off (0, 48); o.run (0.6);
        const auto e = track (std::vector<float> (o.L.begin() + (long long) a, o.L.end()), 48000.0, keyHz (48), 3, 24);
        double t20 = -1, t60 = -1;
        for (size_t i = 0; i < e.size(); ++i) { if (t20 < 0 && e[i] < 0.1 * e[0]) t20 = i * 24 / 48.0; if (t60 < 0 && e[i] < 0.001 * e[0]) t60 = i * 24 / 48.0; }
        // pitch 40-70 ms into the release against the held pitch
        const auto sp = spectrum (o.L, a + 1900, 2048);
        const auto sp0 = spectrum (o.L, a - 4096, 2048);
        const double fr = peakFreq (sp, 48000.0, 110, 150), f0 = peakFreq (sp0, 48000.0, 110, 150);
        check (t20 > 20 && t20 < 250 && t60 > t20 && t60 < 560, "release of PRINCIPAL 8 C3: -20 dB after %.0f ms, -60 dB after %.0f ms", t20, t60);
        check (cents (fr, f0) < -3.0 && cents (fr, f0) > -60.0, "and its pitch falls as it dies: %+.1f cents 40-80 ms after the key", cents (fr, f0));
    }

    // wind noise: between the harmonics of a held flute
    {
        double lvl[2];
        for (int k = 0; k < 2; ++k)
        {
            Organ o; o.stopsOff(); o.lab(); o.set (pp_width, 0); o.set (pp_sw_gedackt8, 1); o.set (pp_air, k ? 1.0f : 0.0f);
            o.on (1, 60); o.run (1.0); const size_t a = o.pos(); o.run (3.0);
            const size_t N = 65536; const auto sp = spectrum (o.L, a, N, true);
            double inh = 0, all = 0; const double f = keyHz (60);
            for (size_t i = 8; i < N / 2; ++i)
            {
                const double fr = i * 48000.0 / N, r = fr / f, d = std::fabs (r - std::round (r)) * f;
                all += sp[i] * sp[i]; if (d > 12.0) inh += sp[i] * sp[i];
            }
            lvl[k] = 10.0 * std::log10 ((inh + 1e-30) / all);
        }
        check (lvl[1] > -50.0 && lvl[1] < -26.0 && lvl[0] < -95.0, "wind noise of GEDACKT 8 C4: %.1f dB under the tone at WIND NOISE 100 %%, %.1f dB at 0 %%", -lvl[1], -lvl[0]);
    }
}

// =====================================================================================================================
static void testWind()
{
    std::printf ("\n[3] the wind\n");
    const size_t N = 65536;
    double drop[2], pmin[2], pend[2];
    for (int k = 0; k < 2; ++k)
    {
        Organ o; o.stopsOff(); o.lab(); o.set (pp_width, 0); o.set (pp_wind, k ? 1.0f : 0.0f);
        o.set (pp_gt_princ8, 1); o.set (pp_gt_octave4, 1); o.set (pp_gt_fifteenth, 1); o.set (pp_gt_bourdon16, 1);
        o.on (0, 90); o.run (1.2); const size_t a = o.pos(); o.run (1.5);
        const double f0 = peakFreq (spectrum (o.L, a, N), 48000.0, 1475, 1485);
        for (int n : { 36, 43, 48, 55 }) o.on (0, n);
        pmin[k] = 1.0;
        for (int i = 0; i < 40; ++i) { o.run (0.025); pmin[k] = std::min (pmin[k], o.p.windPressure (0)); }
        const size_t b = o.pos(); o.run (1.5);
        pend[k] = o.p.windPressure (0);
        const double f1 = peakFreq (spectrum (o.L, b, N), 48000.0, 1475, 1485);
        drop[k] = cents (f1, f0);
    }
    check (drop[1] < -1.0 && drop[1] > -14.0 && std::fabs (drop[0]) < 0.05,
           "a held F#6 goes %.2f cents flat when a low chord is added at WIND SAG 100 %% (%.3f cents at 0 %%)", drop[1], drop[0]);
    check (pend[1] < 0.995 && pmin[1] < pend[1] - 0.002 && pend[0] == 1.0,
           "the bellows: pressure settles at %.4f and dips to %.4f on the way (it bounces); %.4f with no sag", pend[1], pmin[1], pend[0]);

    // reeds hold their pitch when the wind sags, flues do not: the tutti of a weak-winded organ goes sour
    {
        Organ o; o.stopsOff(); o.lab(); o.set (pp_width, 0); o.set (pp_wind, 1.0f); o.set (pp_gt_trumpet8, 1); o.set (pp_gt_bourdon16, 1);
        o.on (0, 90); o.run (1.2); const size_t a = o.pos(); o.run (1.5);
        const double f0 = peakFreq (spectrum (o.L, a, N), 48000.0, 1475, 1485);
        for (int n : { 36, 43, 48, 55 }) o.on (0, n);
        o.run (1.0); const size_t b = o.pos(); o.run (1.5);
        const double f1 = peakFreq (spectrum (o.L, b, N), 48000.0, 1475, 1485);
        check (std::fabs (cents (f1, f0)) < std::fabs (drop[1]) * 0.25, "the TRUMPET moves only %.2f cents under the same load", cents (f1, f0));
    }

    // the tremulant: its rate, and that it moves pitch and level
    {
        Organ o; o.stopsOff(); o.lab(); o.set (pp_width, 0); o.set (pp_sw_gedackt8, 1); o.set (pp_sw_trem, 1); o.set (pp_trem_rate, 5.6f); o.set (pp_trem_depth, 0.5f);
        o.on (1, 72); o.run (1.5); const size_t a = o.pos(); o.run (6.0);
        std::vector<float> x (o.L.begin() + (long long) a, o.L.end());
        const auto e = track (x, 48000.0, keyHz (72), 6, 48);                  // 1 kHz envelope rate
        std::vector<float> ef (e.begin(), e.end()); double mean = 0; for (float q : ef) mean += q; mean /= ef.size();
        double mn = 1e9, mx = 0; for (float& q : ef) { mn = std::min<double> (mn, q); mx = std::max<double> (mx, q); q -= (float) mean; }
        const auto sp = spectrum (ef, 0, 4096);
        const double rate = peakFreq (sp, 1000.0, 2.0, 12.0);
        // the pitch swing: short spectra at the envelope's top and bottom
        double fmin = 1e9, fmax = 0;
        for (size_t s = 0; s + 2048 < x.size(); s += 960) { const double f = peakFreq (spectrum (x, s, 2048), 48000.0, 500, 545); fmin = std::min (fmin, f); fmax = std::max (fmax, f); }
        check (std::fabs (rate - 5.6) < 0.15, "tremulant rate %.2f Hz (set 5.6)", rate);
        check (db (mx / mn) > 0.5 && db (mx / mn) < 4.0 && cents (fmax, fmin) > 4.0 && cents (fmax, fmin) < 40.0,
               "at DEPTH 50 %% it moves the level %.2f dB and the pitch %.1f cents, peak to peak", db (mx / mn), cents (fmax, fmin));
    }
}

// =====================================================================================================================
static void testCase()
{
    std::printf ("\n[4] where the pipes stand, the swell box, couplers\n");
    double lr[3];
    int lag = 0;
    for (int k = 0; k < 3; ++k)
    {
        Organ o; o.stopsOff(); o.lab(); o.set (pp_gt_princ8, 1); o.set (pp_width, k == 2 ? 0.0f : 0.8f);
        o.on (0, k == 1 ? 37 : 36); o.run (0.8); const size_t a = o.pos(); o.run (1.0);
        lr[k] = db (rms (o.L, a, o.pos()) / rms (o.R, a, o.pos()));
        if (k == 0)
        {
            double best = -1e30;
            for (int d = -60; d <= 60; ++d)
            {
                double s = 0; for (size_t i = a + 100; i < a + 20000; ++i) s += (double) o.L[i] * o.R[(size_t) ((long long) i + d)];
                if (s > best) { best = s; lag = d; }
            }
        }
    }
    check (lr[0] > 6.0 && lr[1] < -6.0 && std::fabs (lr[2]) < 0.05,
           "C2 stands on the left (L/R %+.1f dB), C#2 on the right (%+.1f dB); at CASE WIDTH 0 they are central (%+.2f dB)", lr[0], lr[1], lr[2]);
    check (lag > 8 && lag < 30, "and the left pipe reaches the right microphone %.2f ms later", lag / 48.0);

    // the swell box
    {
        double lo[2], hi[2];
        for (int k = 0; k < 2; ++k)
        {
            Organ o; o.stopsOff(); o.lab(); o.set (pp_width, 0); o.set (pp_sw_trompette8, 1); o.set (pp_swellbox, k ? 0.0f : 1.0f);
            o.on (1, 60); o.run (1.0); const size_t a = o.pos(); o.run (1.5);
            const auto sp = spectrum (o.L, a, 65536);
            lo[k] = hi[k] = 0;
            for (size_t i = 10; i < sp.size(); ++i) { const double f = i * 48000.0 / 65536; if (f < 600) lo[k] += sp[i] * sp[i]; else if (f > 2500) hi[k] += sp[i] * sp[i]; }
        }
        const double dLo = 10 * std::log10 (lo[1] / lo[0]), dHi = 10 * std::log10 (hi[1] / hi[0]);
        check (dLo < -8.0 && dHi < dLo - 12.0, "the swell box shut takes the TROMPETTE down %.1f dB below 600 Hz and %.1f dB above 2.5 kHz", -dLo, -dHi);
    }

    // couplers
    {
        double r[4];
        for (int k = 0; k < 4; ++k)
        {
            Organ o; o.stopsOff(); o.lab();
            o.set (pp_sw_gedackt8, 1);
            if (k == 1) o.set (pp_cp_sw_gt, 1);
            if (k == 3) o.set (pp_cp_sw_pd, 1);
            o.on (k < 2 ? 0 : 2, 60); o.run (1.0);
            r[k] = rms (o.L, 24000, o.pos());
        }
        check (r[0] == 0.0 && r[1] > 1e-4 && r[2] == 0.0 && r[3] > 1e-4,
               "a swell stop is silent from the great (%.1e) and the pedals (%.1e) until SWELL TO GREAT (%.1e) / SWELL TO PEDAL (%.1e)", r[0], r[2], r[1], r[3]);
        // one pipe, two keys: coupled and played on both manuals it still sounds once
        Organ o; o.stopsOff(); o.lab(); o.set (pp_sw_gedackt8, 1); o.set (pp_cp_sw_gt, 1);
        o.on (1, 60); o.run (0.5); const int n1 = o.p.activePipes(); o.on (0, 60); o.run (0.2); const int n2 = o.p.activePipes();
        o.off (1, 60); o.run (0.5); const int n3 = o.p.activePipes(); o.off (0, 60); o.run (1.0);
        check (n1 == 1 && n2 == 1 && n3 == 1 && o.p.activePipes() == 0, "a pipe asked for by two keys sounds once and stays until both are up (%d %d %d %d)", n1, n2, n3, o.p.activePipes());
    }

    // drawing and retiring a stop under held keys
    {
        Organ o; o.stopsOff(); o.lab(); o.set (pp_gt_princ8, 1);
        o.on (0, 60); o.on (0, 64); o.run (0.5); const int a = o.p.activePipes();
        o.set (pp_gt_octave4, 1); o.run (0.5); const int b = o.p.activePipes();
        o.set (pp_gt_princ8, 0); o.run (1.0); const int c = o.p.activePipes();
        check (a == 2 && b == 4 && c == 2, "stops drawn and retired under held keys: %d, then %d, then %d pipes", a, b, c);
    }
}

// =====================================================================================================================
static double fullChordRms (Organ& o, double hold, double* peak = nullptr, int* pipesOut = nullptr)
{
    o.allStops(); o.set (pp_cp_sw_gt, 1);
    for (int n : { 48, 52, 55, 60, 64, 67, 72, 76 }) o.on (0, n);
    o.run (1.5); const size_t a = o.pos(); o.run (hold);
    if (pipesOut) *pipesOut = o.p.activePipes();
    double pk = 0; for (size_t i = a; i < o.pos(); ++i) pk = std::max<double> (pk, std::max (std::fabs (o.L[i]), std::fabs (o.R[i])));
    if (peak) *peak = pk;
    return std::sqrt (0.5 * (std::pow (rms (o.L, a, o.pos()), 2) + std::pow (rms (o.R, a, o.pos()), 2)));
}

static void testRoomLevelCost (bool quick)
{
    std::printf ("\n[5] the building\n");
    static const char* nm[4] = { "CHAMBER", "CHAPEL", "CHURCH", "CATHEDRAL" };
    for (int s = 0; s < 4; ++s)
    {
        Organ o; o.set (pp_room_size, (float) s); o.set (pp_room, 1.0f);
        o.stopsOff(); o.set (pp_gt_princ8, 1); o.set (pp_gt_octave4, 1); o.set (pp_gt_fifteenth, 1); o.set (pp_gt_mixture, 1);
        for (int n : { 48, 55, 60, 64, 72 }) o.on (0, n);
        o.run (0.5);
        for (int n : { 48, 55, 60, 64, 72 }) o.off (0, n);
        const size_t a = o.pos();
        const double rt = o.p.roomRt60();
        o.run (rt * 1.25 + 0.6);
        // the decay, in 50 ms steps, from 0.25 s after the keys; a line through -5 .. -35 dB
        const size_t hop = 2400; std::vector<double> e;
        for (size_t i = a + 12000; i + hop < o.pos(); i += hop) e.push_back (10 * std::log10 (std::pow (rms (o.L, i, i + hop), 2) + std::pow (rms (o.R, i, i + hop), 2) + 1e-30));
        double sx = 0, sy = 0, sxx = 0, sxy = 0; int cnt = 0; bool mono = true;
        for (size_t i = 0; i < e.size(); ++i)
        {
            const double d = e[i] - e[0];
            if (d <= -5.0 && d >= -35.0) { const double t = i * 0.05; sx += t; sy += d; sxx += t * t; sxy += t * d; ++cnt; }
            if (i >= 16 && e[i] > e[i - 10] + 1.0) mono = false;      // over half a second                      // a tail that ever grows is an oscillator
        }
        const double slope = (cnt * sxy - sx * sy) / (cnt * sxx - sx * sx), got = -60.0 / slope;
        check (std::fabs (got / rt - 1.0) < 0.2 && mono, "%-9s RT60 %.2f s (design %.2f s), the tail only ever falls", nm[s], got, rt);
    }
    {
        // the treble dies sooner than the middle (air and stone), measured on the CHURCH with a bright stop
        Organ o; o.set (pp_room, 1.0f); o.stopsOff(); o.set (pp_gt_trumpet8, 1); o.set (pp_gt_mixture, 1);
        for (int n : { 48, 60, 67 }) o.on (0, n);
        o.run (0.5); for (int n : { 48, 60, 67 }) o.off (0, n);
        const size_t a = o.pos() + 14400; o.run (3.0);
        auto band = [&] (size_t s, double f0, double f1) { const auto sp = spectrum (o.L, s, 16384); double e = 0; for (size_t i = 0; i < sp.size(); ++i) { const double f = i * 48000.0 / 16384; if (f >= f0 && f < f1) e += sp[i] * sp[i]; } return 10 * std::log10 (e + 1e-30); };
        const double dMid = band (a + 72000, 300, 1200) - band (a, 300, 1200), dHi = band (a + 72000, 5000, 10000) - band (a, 5000, 10000);
        check (dHi < dMid - 8.0, "CHURCH: in 1.5 s the band 300-1200 Hz falls %.1f dB, 5-10 kHz falls %.1f dB", -dMid, -dHi);
    }
    {
        // dry means dry
        Organ o; o.stopsOff(); o.set (pp_gt_princ8, 1); o.set (pp_room, 0.0f);
        o.on (0, 60); o.run (0.6); o.off (0, 60); const size_t a = o.pos(); o.run (1.0);
        const double tail = rms (o.L, a + 28800, o.pos()), held = rms (o.L, a - 9600, a);
        check (db (tail / held) < -90.0, "at DISTANCE 0 there is no building: %.0f dB, 0.6 s after the key", db (tail / (held + 1e-30)));
    }

    // the building alone, from a click: decay by band, how soon the echoes merge, how even the spectrum of the tail is
    for (int s = 0; s < 4; ++s)
    {
        Organ o; o.set (pp_room_size, (float) s); o.run (0.01);
        const double rt = o.p.roomRt60();
        const int n = (int) ((rt * 1.3 + 0.5) * 48000);
        std::vector<float> L ((size_t) n), R ((size_t) n);
        o.p.roomImpulse (L.data(), R.data(), n);
        auto bandRt = [&] (double f0, double f1)
        {
            std::vector<double> e;
            for (size_t st = 2400; st + 1024 < L.size(); st += 512)
            {
                const auto sp = spectrum (L, st, 1024); double q = 0;
                for (size_t i = 0; i < sp.size(); ++i) { const double f = i * 48000.0 / 1024; if (f >= f0 && f < f1) q += sp[i] * sp[i]; }
                e.push_back (10 * std::log10 (q + 1e-30));
            }
            double sx = 0, sy = 0, sxx = 0, sxy = 0; int c = 0;
            for (size_t i = 0; i < e.size(); ++i) { const double dd = e[i] - e[0]; if (dd <= -3 && dd >= -30) { const double t = i * 512 / 48000.0; sx += t; sy += dd; sxx += t * t; sxy += t * dd; ++c; } }
            return c > 2 ? -60.0 / ((c * sxy - sx * sy) / (c * sxx - sx * sx)) : 0.0;
        };
        auto density = [&] (double t)
        {
            const size_t a = (size_t) (t * 48000), w = 1200; double sq = 0;
            for (size_t i = a; i < a + w; ++i) sq += (double) L[i] * L[i];
            const double sd = std::sqrt (sq / w); int out = 0;
            for (size_t i = a; i < a + w; ++i) if (std::fabs (L[i]) > sd) ++out;
            return (out / (double) w) / 0.3173;
        };
        // the tail's spectrum with the decay divided back out: a diffuse field's level scatters by 5.57 dB
        // (over a stretch short against the decay, or the treble's faster fall reads as unevenness)
        size_t segN = 4096; while (segN * 2 <= (size_t) (0.4 * rt * 48000)) segN *= 2;
        std::vector<float> seg (segN);
        const size_t s0 = (size_t) (0.12 * rt * 48000);
        for (size_t i = 0; i < seg.size() && s0 + i < L.size(); ++i) seg[i] = (float) (L[s0 + i] * std::exp (6.908 * (double) i / (rt * 48000.0)));
        const auto sp = spectrum (seg, 0, segN);
        double m = 0, m2 = 0; int c = 0;
        for (size_t i = 0; i < sp.size(); ++i) { const double f = i * 48000.0 / (double) segN; if (f > 200 && f < 1200) { const double d = db (sp[i]); m += d; m2 += d * d; ++c; } }
        const double ripple = std::sqrt (m2 / c - (m / c) * (m / c));
        const double r500 = bandRt (350, 700), r2k = bandRt (1400, 2800), r6k = bandRt (4500, 9000);
        const double d50 = density (0.05), d150 = density (0.15), d400 = density (0.4);
        check (std::fabs (r500 / rt - 1.0) < 0.15 && r2k < r500 && r6k < 0.6 * r500 && d400 > 0.75 && ripple > 4.5 && ripple < 7.0,
               "%-9s click: RT60 %.2f s at 500 Hz, %.2f at 2 kHz, %.2f at 6 kHz; echo density %.2f / %.2f / %.2f at 50 / 150 / 400 ms; ripple %.2f dB (5.57 is diffuse)",
               nm[s], r500, r2k, r6k, d50, d150, d400, ripple);
    }

    std::printf ("\n[6] silence, bounds, panic, the same twice\n");
    {
        Organ o; o.allStops(); o.run (1.0);
        double mx = 0; for (float x : o.L) mx = std::max<double> (mx, std::fabs (x));
        check (mx == 0.0 && o.p.idle(), "every stop drawn, no key: exactly silent (%g), idle", mx);
        o.on (0, 60); o.on (2, 36); o.run (1.0); const bool busy = ! o.p.idle();
        o.off (0, 60); o.off (2, 36);
        const double rt = o.p.roomRt60(); o.run (rt * 1.8 + 3.0);
        const bool idle = o.p.idle(); const size_t a = o.pos(); o.run (0.5);
        mx = 0; for (size_t i = a; i < o.pos(); ++i) mx = std::max<double> (mx, std::fabs (o.L[i]) + std::fabs (o.R[i]));
        check (busy && idle && mx == 0.0, "after the keys and the building's tail (%.1f s) it is idle and exactly silent again (%g)", rt * 1.8 + 3.0, mx);
    }
    {
        double fpk = 0; int pipes = 0;
        Organ o; const double r = fullChordRms (o, 3.0, &fpk, &pipes);
        o.p.allNotesOff(); const size_t a = o.pos(); o.run (0.5);
        double step = 0; for (size_t i = a; i + 1 < o.pos(); ++i) step = std::max<double> (step, std::fabs (o.L[i + 1] - o.L[i]));
        double before = 0; for (size_t i = a - 24000; i + 1 < a; ++i) before = std::max<double> (before, std::fabs (o.L[i + 1] - o.L[i]));
        const double after = rms (o.L, a + 4800, o.pos());
        check (after == 0.0 && step <= before * 1.2 && o.p.idle(),
               "panic from the full organ (%.1f dB): silent after 100 ms (%g), no step larger than the music's own (%.3f against %.3f)", db (r), after, step, before);
    }
    {
        od::Rng rg (77);
        double worst = 0; bool finite = true; int maxPipes = 0;
        const int rounds = quick ? 12 : 60;
        Organ o;
        for (int it = 0; it < rounds; ++it)
        {
            for (int i = 0; i < N_PARAMS; ++i)
            {
                const Info& in = info (i);
                o.v[i] = (in.kind == OD_KIND_CHOICE) ? (float) (int) (rg.uni() * (in.hi - in.lo + 0.999f) + in.lo) : in.lo + (float) rg.uni() * (in.hi - in.lo);
            }
            o.p.setParams (o.v);
            const int nn = 4 + (int) (rg.uni() * 9);
            int ks[16][2];
            for (int k = 0; k < nn; ++k) { ks[k][0] = (int) (rg.uni() * 3); ks[k][1] = 24 + (int) (rg.uni() * 80); o.on (ks[k][0], ks[k][1], (float) rg.uni()); }
            const size_t a = o.pos(); o.run (0.8);
            maxPipes = std::max (maxPipes, o.p.activePipes());
            for (int k = 0; k < nn; ++k) if (rg.uni() < 0.8) o.off (ks[k][0], ks[k][1]);
            o.run (0.3);
            for (size_t i = a; i < o.pos(); ++i) { const double x = std::fabs (o.L[i]) + std::fabs (o.R[i]); if (! std::isfinite (x)) finite = false; worst = std::max (worst, x * 0.5); }
            if (it % 7 == 6) o.p.allNotesOff();
            o.L.clear(); o.R.clear();
        }
        check (finite && worst < 4.0, "%d random organs and chords: finite, the largest sample %.2f, up to %d pipes at once", rounds, worst, maxPipes);
    }
    {
        std::vector<float> first;
        bool same = true;
        for (int k = 0; k < 2; ++k)
        {
            Organ o; o.allStops(); o.set (pp_sw_trem, 1);
            o.on (0, 60); o.on (1, 67); o.on (2, 36); o.run (1.0); o.off (0, 60); o.run (0.5);
            if (k == 0) first = o.L; else same = first.size() == o.L.size() && std::memcmp (first.data(), o.L.data(), first.size() * sizeof (float)) == 0;
        }
        check (same, "the same organ, the same keys: the same samples, bit for bit");
    }
    {
        // nothing that is not a harmonic: the top of the keyboard and a low reed, steady, no wind noise
        struct A { int stop, note; double harm; } cases[] = { { pp_gt_fifteenth, 96, 4 }, { pp_gt_mixture, 91, 2 }, { pp_gt_trumpet8, 84, 1 }, { pp_pd_posaune16, 36, 0.5 }, { pp_gt_gamba8, 40, 1 } };
        double worst = -200;
        for (const auto& c : cases)
        {
            const auto x = steady (c.stop, c.note);
            const size_t N = 131072; const auto sp = spectrum (x, 0, N, true);
            double f = keyHz (c.note) * c.harm; while (f > 9000) f *= 0.5;
            if (c.stop == pp_gt_mixture) f = keyHz (c.note);          // its ranks are harmonics of the key
            double top = 0, stray = 0;
            for (size_t i = 4; i < N / 2; ++i)
            {
                const double fr = i * 48000.0 / N, r = fr / f, d = std::fabs (r - std::round (r)) * f;
                top = std::max (top, sp[i]); if (d > 6.0 && std::round (r) >= 0) stray = std::max (stray, sp[i]);
            }
            worst = std::max (worst, db (stray / top));
            std::printf ("      %-18s key %3d: %.1f dB\n", info (c.stop).label, c.note, db (stray / top));
        }
        check (worst < -95.0, "aliasing and interpolation: the strongest thing that is not a harmonic is %.1f dB under the tone (5 hard cases)", worst);
    }

    std::printf ("\n[7] level and cost\n");
    {
        double pk = 0; int pipes = 0;
        Organ o; const double r = fullChordRms (o, 4.0, &pk, &pipes);
        check (std::fabs (db (r) + 12.0) < 1.0, "the full organ on an eight-note C major chord: %.2f dBFS RMS (target -12), peak %.2f dBFS, %d pipes", db (r), db (pk), pipes);
        Organ q; q.stopsOff(); q.set (pp_sw_gedackt8, 1); for (int n : { 60, 64, 67, 72 }) q.on (1, n); q.run (1.5); const size_t a = q.pos(); q.run (2.0);
        const double rq = std::sqrt (0.5 * (std::pow (rms (q.L, a, q.pos()), 2) + std::pow (rms (q.R, a, q.pos()), 2)));
        std::printf ("      one soft stop (GEDACKT 8, four notes): %.1f dBFS RMS: the organ's own range, half of it given back\n", db (rq));
        for (double fs : { 44100.0, 96000.0 })
        {
            Organ o2 (fs); const double r2 = fullChordRms (o2, 2.0);
            check (std::fabs (db (r2 / r)) < 1.0, "at %.0f Hz the same chord is %.2f dBFS", fs, db (r2));
        }
    }
    {
        Organ o (48000.0, 512);
        o.allStops(); o.set (pp_cp_sw_gt, 1);
        for (int n : { 48, 52, 55, 60, 64, 67, 72, 76 }) o.on (0, n);
        o.run (2.0); o.L.clear(); o.R.clear();
        const int pipes = o.p.activePipes();
        std::vector<float> l (512), r (512);
        const double secs = quick ? 4.0 : 12.0; const int blocks = (int) (secs * 48000 / 512);
        const auto t0 = std::chrono::steady_clock::now();
        for (int b = 0; b < blocks; ++b) { std::fill (l.begin(), l.end(), 0.0f); std::fill (r.begin(), r.end(), 0.0f); o.p.render (l.data(), r.data(), 512); }
        const double el = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
        const double pct = 100.0 * el / (blocks * 512 / 48000.0);
        check (pct < 12.0, "cost: the full organ, eight notes (%d pipes), 48 kHz: %.1f %% of one core", pipes, pct);
        Organ s (48000.0, 512); for (int n : { 60, 64, 67 }) s.on (0, n); s.on (2, 36); s.run (2.0);
        const int sp = s.p.activePipes();
        const auto t1 = std::chrono::steady_clock::now();
        for (int b = 0; b < blocks; ++b) { std::fill (l.begin(), l.end(), 0.0f); std::fill (r.begin(), r.end(), 0.0f); s.p.render (l.data(), r.data(), 512); }
        const double e2 = std::chrono::duration<double> (std::chrono::steady_clock::now() - t1).count();
        std::printf ("      the default registration, four keys (%d pipes): %.1f %% of one core; waveforms %.1f MB\n", sp, 100.0 * e2 / (blocks * 512 / 48000.0), o.p.tableBytes() / 1048576.0);
        const auto t2 = std::chrono::steady_clock::now(); { Organ p2; (void) p2; }
        std::printf ("      prepare() builds the organ in %.0f ms\n", 1000.0 * std::chrono::duration<double> (std::chrono::steady_clock::now() - t2).count());
    }
}

static void levelTable()
{
    std::printf ("\n[8] the stops, each alone at middle C (dry): level and spectral centroid\n");
    for (int id = FIRST_STOP; id <= LAST_STOP; ++id)
    {
        const auto x = steady (id, 60, 48000.0, 1.5);
        const auto sp = spectrum (x, 0, 65536);
        double num = 0, den = 0; for (size_t i = 4; i < sp.size(); ++i) { num += sp[i] * sp[i] * (i * 48000.0 / 65536); den += sp[i] * sp[i]; }
        double pk = 0; for (float q : x) pk = std::max<double> (pk, std::fabs (q));
        const auto lo = steady (id, 36, 48000.0, 1.5);
        double pkl = 0; for (float q : lo) pkl = std::max<double> (pkl, std::fabs (q));
        std::printf ("      %-18s %6.1f dBFS   centroid %6.0f Hz   crest %4.1f dB   at C2: %6.1f dBFS, crest %4.1f dB\n", info (id).label, db (rms (x, 0, x.size())), num / (den + 1e-30),
                     db (pk / rms (x, 0, x.size())), db (rms (lo, 0, lo.size())), db (pkl / rms (lo, 0, lo.size())));
    }
}

int runPipesBench (bool quick)
{
    _MM_SET_FLUSH_ZERO_MODE (_MM_FLUSH_ZERO_ON);
    _MM_SET_DENORMALS_ZERO_MODE (_MM_DENORMALS_ZERO_ON);
    std::printf ("ORGAN DONOR / PIPES bench: %d parameters\n", (int) N_PARAMS);
    testTuning();
    testSpeech();
    testWind();
    testCase();
    testRoomLevelCost (quick);
    if (! quick) levelTable();
    std::printf ("\n%d checks, %d failed: %s\n", g_pass + g_fail, g_fail, g_fail ? "FAILURES" : "ALL CLEAR");
    return g_fail;
}

} // namespace pb

#ifndef OD_PIPES_BENCH_NO_MAIN
int main (int argc, char** argv)
{
    bool quick = false;
    for (int i = 1; i < argc; ++i) if (std::strcmp (argv[i], "--quick") == 0) quick = true;
    return pb::runPipesBench (quick) ? 1 : 0;
}
#endif
