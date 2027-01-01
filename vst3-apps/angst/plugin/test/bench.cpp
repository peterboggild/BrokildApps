/*  antest - the gate for the Angst engine (section 6 of ANGST-DESIGN.md).

    Every important check is also run once with the code broken on purpose
    (the engine's bench flags), and must then FAIL: a check that cannot fail
    proves nothing.  Those lines are marked "(broken on purpose)".

      antest            everything
      antest quick      skips the slow sections (every-parameter, random patches)
      antest <section>  tuning | alias | fund | mono | clicks | ring | params | panic | levels | rates | random | contract | fast | beat | golden
*/
#include "harness.h"
#include <cstdlib>
#include <cstdarg>

using namespace h;
using namespace an;

static int g_fail = 0, g_total = 0;
static void check (bool ok, const char* fmt, ...)
{
    char buf[512];
    va_list ap; va_start (ap, fmt); std::vsnprintf (buf, sizeof (buf), fmt, ap); va_end (ap);
    ++g_total;
    if (! ok) ++g_fail;
    std::printf ("  %s  %s\n", ok ? "ok  " : "FAIL", buf);
    std::fflush (stdout);
}
static void section (const char* s) { std::printf ("\n== %s\n", s); std::fflush (stdout); }

static const double SR = 48000.0;
static const double TARGET_DB = anl::TARGET_DB;

//  a plain, steady patch: one saw, no movement, nothing random
static void plain (Engine& e)
{
    e.setDefaults ();
    e.setParamValue (p_trim, 0.f);
    e.setParamValue (p_hit, 0.f); e.setParamValue (p_bite, 0.f); e.setParamValue (p_menace, 0.f);
    e.setParamValue (p_dirt, 0.f); e.setParamValue (p_glue, 0.f);
    e.setParamValue (p_cutoff, 18000.f); e.setParamValue (p_res, 0.f); e.setParamValue (p_fenv_amt, 0.f); e.setParamValue (p_keyfollow, 0.f);
    e.setParamValue (p_amp_sustain, 1.f); e.setParamValue (p_velocity, 0.f);
    e.setParamValue (p_lfo1_target, 0.f); e.setParamValue (p_lfo2_target, 0.f);
    e.setParamValue (p_uni_voices, 1.f); e.setParamValue (p_b_level, 0.f);
    e.setParamValue (p_wheel, 0.f);
}

static std::vector<Ev> phrase ()
{
    return { on (0.00, 33), off (0.40, 33), on (0.50, 33), off (0.68, 33), on (0.75, 36), off (0.93, 36),
             on (1.00, 31), off (1.60, 31), on (1.75, 45), off (1.93, 45), on (2.00, 33), off (3.00, 33) };
}

static double diffDb (const Audio& a, const Audio& b)
{
    double d = 0, s = 0;
    const size_t n = std::min (a.L.size (), b.L.size ());
    for (size_t i = 0; i < n; ++i) {
        const double x = a.L[i] - b.L[i], y = a.R[i] - b.R[i];
        d += x * x + y * y; s += (double) a.L[i] * a.L[i] + (double) a.R[i] * a.R[i];
    }
    if (s <= 0.0) return d > 0 ? 0.0 : -200.0;
    return 10.0 * std::log10 (std::max (d, 1e-30) / s);
}
//  for things that happen in a moment (a crack, a snap): the largest difference in any 20 ms, against the loudest 20 ms of the sound
static double diffPeakDb (const Audio& a, const Audio& b)
{
    const size_t n = std::min (a.L.size (), b.L.size ()), w = 960;
    double dmax = 0, smax = 0;
    for (size_t i = 0; i + w <= n; i += w / 2) {
        double d = 0, s = 0;
        for (size_t k = i; k < i + w; ++k) { const double x = a.L[k] - b.L[k], y = a.R[k] - b.R[k]; d += x * x + y * y; s += (double) a.L[k] * a.L[k] + (double) a.R[k] * a.R[k]; }
        dmax = std::max (dmax, d); smax = std::max (smax, s);
    }
    if (smax <= 0.0) return dmax > 0 ? 0.0 : -200.0;
    return 10.0 * std::log10 (std::max (dmax, 1e-30) / smax);
}
static bool same (const Audio& a, const Audio& b)
{
    return a.L.size () == b.L.size () && std::memcmp (a.L.data (), b.L.data (), a.L.size () * sizeof (float)) == 0
        && std::memcmp (a.R.data (), b.R.data (), a.R.size () * sizeof (float)) == 0;
}

// ------------------------------------------------------------------ 1. tuning
static void testTuning ()
{
    section ("1. tuning");
    const int notes[] = { 24, 33, 45, 57 };
    double worstCore = 0, worstUp = 0;
    for (int n : notes) {
        {   //  the core alone
            Engine e; e.prepare (SR, 512); plain (e);
            e.setParamValue (p_a_level, 0.f);
            Audio a = render (e, SR, 4.0, { on (0.0, n) });
            const double f = peakFreq (a.mono (), SR, noteHz (n), (size_t) (0.5 * SR), 131072);
            worstCore = std::max (worstCore, std::fabs (cents (f, noteHz (n))));
        }
        {   //  the upper path alone: its 8th harmonic
            Engine e; e.prepare (SR, 512); plain (e);
            e.setParamValue (p_weight, 0.f);
            Audio a = render (e, SR, 4.0, { on (0.0, n) });
            const double f = peakFreq (a.mono (), SR, 8.0 * noteHz (n), (size_t) (0.5 * SR), 131072);
            worstUp = std::max (worstUp, std::fabs (cents (f, 8.0 * noteHz (n))));
        }
    }
    check (worstCore < 0.5, "core in tune over C0..A2: worst %.3f cents", worstCore);
    check (worstUp < 0.5, "upper path in tune (8th harmonic): worst %.3f cents", worstUp);

    {   //  pitch wheel
        Engine e; e.prepare (SR, 512); plain (e); e.setParamValue (p_a_level, 0.f);
        Audio a = render (e, SR, 4.0, { on (0.0, 45), { 0.0, BEND, 0, 1.f } });
        const double f = peakFreq (a.mono (), SR, noteHz (47), (size_t) (0.5 * SR), 131072);
        check (std::fabs (cents (f, noteHz (47))) < 1.0, "full pitch wheel at range 2 = two semitones: %.2f cents off", cents (f, noteHz (47)));
    }
    {   //  the note stack: letting go of the top note returns to the one still held
        Engine e; e.prepare (SR, 512); plain (e); e.setParamValue (p_a_level, 0.f);
        Audio a = render (e, SR, 4.0, { on (0.0, 40), on (0.3, 47), off (0.6, 47) });
        const double f = peakFreq (a.mono (), SR, noteHz (40), (size_t) (1.0 * SR), 131072);
        check (std::fabs (cents (f, noteHz (40))) < 1.0, "releasing the top note falls back to the held one: %.2f cents", cents (f, noteHz (40)));
    }
}

// ------------------------------------------------------------------ 2. aliasing
//  A steady tone placed exactly on an FFT bin with a prime index: folded partials cannot land on harmonics.
static double aliasDb (int kind, int pos, int bin, int flags, float trim = -6.f, int filt = 0, float res = 0.f, int wave = 0, double* worstHz = nullptr)
{
    const size_t N = 65536;
    const double f0 = (double) bin * SR / (double) N;
    Engine e; e.prepare (SR, 512); plain (e);
    e.setBenchFlags (flags);
    e.setParamValue (p_drive_kind, (float) std::max (0, kind)); e.setParamValue (p_drive_pos, (float) pos);
    e.setParamValue (p_dirt, kind < 0 ? 0.f : 1.f);
    e.setParamValue (p_trim, trim);
    e.setParamValue (p_filt_type, (float) filt); e.setParamValue (p_res, res);
    e.setParamValue (p_a_wave, (float) wave);
    if (res > 0) e.setParamValue (p_cutoff, 2500.f);
    const double exact = 69.0 + 12.0 * std::log2 (f0 / 440.0);
    const int note = (int) std::floor (exact);
    e.setBenchTune (exact - note);
    Audio a = render (e, SR, 3.2, { on (0.0, note) });
    const auto m = spectrum (a.mono (), (size_t) (1.5 * SR), N);
    double top = 0, worst = 0; size_t wi = 0;
    const size_t lim = (size_t) (20000.0 / SR * N);
    for (size_t i = 8; i < lim; ++i) {
        const size_t r = i % (size_t) bin;
        const bool harm = (r <= 6 || r >= (size_t) bin - 6);
        if (harm) top = std::max (top, m[i]);
        else if (m[i] > worst) { worst = m[i]; wi = i; }
    }
    if (worstHz) *worstHz = (double) wi * SR / (double) N;
    return db (worst / std::max (top, 1e-12));
}

static void testAliasing ()
{
    section ("2. aliasing on steady notes (worst non-harmonic component below 20 kHz, against the strongest harmonic)");
    static const char* KN[6] = { "TUBE", "CLIP", "FOLD", "RECTIFY", "CRUSH", "AMP" };
    const int bins[2] = { 137, 541 };     // 100.3 Hz and 396.2 Hz
    { const double d = aliasDb (-1, 1, 137, 0); check (d < -80.0, "no drive, 100 Hz: %.1f dB", d); }
    { const double d = aliasDb (-1, 1, 541, 0); check (d < -75.0, "no drive, 396 Hz: %.1f dB", d); }
    for (int k = 0; k < 6; ++k) {
        double worst = -300; double hz = 0, whz = 0;
        for (int b : bins) for (int pos = 0; pos < 3; ++pos) { const double d = aliasDb (k, pos, b, 0, -6.f, 0, 0.f, 0, &hz); if (d > worst) { worst = d; whz = hz; } }
        check (worst < -60.0, "%-8s at full DIRT, all three places, 100 and 396 Hz: worst %.1f dB (at %.0f Hz)", KN[k], worst, whz);
    }
    for (int w = 1; w < 4; ++w) {
        static const char* WN[4] = { "SAW", "PULSE", "FOLD", "VOX" };
        const double d = std::max (aliasDb (0, 1, 137, 0, -6.f, 0, 0.f, w), aliasDb (-1, 1, 541, 0, -6.f, 0, 0.f, w));
        check (d < -60.0, "wave %-5s (clean at 396 Hz, TUBE at 100 Hz): worst %.1f dB", WN[w], d);
    }
    {
        const double d = aliasDb (1, 1, 137, 0, 12.f);
        check (d < -60.0, "the clipper pushed 12 dB hard, on top of CLIP: %.1f dB", d);
    }
    {
        const double d = std::max (aliasDb (0, 1, 137, 0, -6.f, 0, 0.9f), aliasDb (0, 1, 137, 0, -6.f, 1, 0.8f));
        check (d < -60.0, "resonant LADDER and SCREAM into TUBE: worst %.1f dB", d);
    }
    {
        const double d = aliasDb (-1, 1, 541, Engine::B_NO_BLEP);
        check (d > -60.0, "(broken on purpose: oscillators without band-limiting) the check fails: %.1f dB", d);
    }
}

// ------------------------------------------------------------------ 3. the sub never breaks
static double fundDb (Engine& e, int note, double secs, Transport tr = Transport ())
{
    Audio a = render (e, SR, secs, { on (0.0, note) }, 256, tr);
    return db (toneAmp (a.mono (), SR, noteHz (note), (size_t) (0.6 * SR), (size_t) ((secs - 0.1) * SR)));
}
static const int PANIC_IDS[9] = { p_pa_flinch, p_pa_choke, p_pa_throat, p_pa_dissociate, p_pa_tremor, p_pa_intrusive, p_pa_tunnel, p_pa_seizure, p_pa_blackout };
static void setPanic (Engine& e, float v) { for (int id : PANIC_IDS) e.setParamValue (id, v); }

static void steady (Engine& e)
{
    e.setDefaults ();
    e.setParamValue (p_hit, 0.f); e.setParamValue (p_amp_sustain, 1.f); e.setParamValue (p_fenv_amt, 0.f); e.setParamValue (p_lfo1_target, 0.f);
}

static void testFundamental ()
{
    section ("3. the fundamental holds (A0 = 55 Hz, amplitude of the fundamental in the output)");
    static const char* KN[6] = { "TUBE", "CLIP", "FOLD", "RECTIFY", "CRUSH", "AMP" };
    for (int flags : { 0, (int) Engine::B_NO_CROSSOVER }) {
        double worstSpread = 0; int worstKind = 0;
        for (int k = 0; k < 6; ++k) {
            double lo = 1e9, hi = -1e9;
            for (int pos = 0; pos < 3; ++pos)
                for (float d : { 0.f, 0.2f, 0.4f, 0.6f, 0.8f, 1.f }) {
                    Engine e; e.prepare (SR, 512); steady (e);
                    e.setBenchFlags (flags);
                    e.setParamValue (p_cutoff, 3000.f);
                    e.setParamValue (p_drive_kind, (float) k); e.setParamValue (p_drive_pos, (float) pos); e.setParamValue (p_dirt, d);
                    const double f = fundDb (e, 33, 2.0);
                    lo = std::min (lo, f); hi = std::max (hi, f);
                }
            if (flags == 0) check (hi - lo < 1.5, "%-8s DIRT 0..100 %%, three places: fundamental moves %.2f dB", KN[k], hi - lo);
            if (hi - lo > worstSpread) { worstSpread = hi - lo; worstKind = k; }
        }
        if (flags != 0) check (worstSpread > 1.5, "(broken on purpose: no crossover) the check fails: %s moves %.2f dB", KN[worstKind], worstSpread);
    }
    {   //  feedback at full, too
        double lo = 1e9, hi = -1e9;
        for (int k = 0; k < 6; ++k) for (float fb : { 0.f, 1.f }) {
            Engine e; e.prepare (SR, 512); steady (e);
            e.setParamValue (p_drive_kind, (float) k); e.setParamValue (p_dirt, 0.8f); e.setParamValue (p_drive_fb, fb);
            const double f = fundDb (e, 33, 2.0);
            lo = std::min (lo, f); hi = std::max (hi, f);
        }
        check (hi - lo < 1.5, "FEEDBACK 0 and 100 %% on every kind at DIRT 80 %%: fundamental moves %.2f dB", hi - lo);
    }
    {   //  every PANIC knob up (the core is not theirs to touch)
        Transport tr; tr.on = true; tr.bpm = 128.0;
        Engine a; a.prepare (SR, 512); steady (a);
        Engine b; b.prepare (SR, 512); steady (b);
        setPanic (b, 1.f);
        const double fa = fundDb (a, 33, 6.0, tr), fb = fundDb (b, 33, 6.0, tr);
        check (std::fabs (fa - fb) < 1.5, "all nine PANIC knobs at 100 %%: fundamental %.2f dB against %.2f dB without (moves %.2f)", fb, fa, fb - fa);
        Engine c; c.prepare (SR, 512); steady (c);
        setPanic (c, 1.f); c.setParamValue (p_core_too, 1.f);
        const double fc = fundDb (c, 33, 6.0, tr);
        check (std::fabs (fa - fc) > 1.5, "CORE TOO on: the same knobs now do reach the core (moves %.2f dB)", fc - fa);
    }
    {   //  across the keyboard the core is the same size
        double lo = 1e9, hi = -1e9;
        for (int n : { 24, 28, 33, 40, 45, 52 }) {
            Engine e; e.prepare (SR, 512); steady (e);
            const double f = fundDb (e, n, 2.0);
            lo = std::min (lo, f); hi = std::max (hi, f);
        }
        check (hi - lo < 2.0, "fundamental from C0 to E2 on the default settings: within %.2f dB", hi - lo);
    }
}

// ------------------------------------------------------------------ 4. mono
static void testMono ()
{
    section ("4. mono sum");
    {
        Engine e; e.prepare (SR, 512); e.setDefaults ();
        e.setParamValue (p_uni_voices, 7.f); e.setParamValue (p_width, 1.f); e.setParamValue (p_uni_detune, 0.6f); e.setParamValue (p_b_level, 0.8f);
        e.setParamValue (p_amp_sustain, 1.f);
        Audio a = render (e, SR, 4.0, { on (0.0, 33) });
        const auto m = a.mono ();
        double pm = 0, ps = 0, lr = 0;
        for (size_t i = (size_t) (0.3 * SR); i < m.size (); ++i) { pm += (double) m[i] * m[i]; ps += 0.5 * ((double) a.L[i] * a.L[i] + (double) a.R[i] * a.R[i]); lr += std::fabs (a.L[i] - a.R[i]); }
        const double loss = 10.0 * std::log10 (pm / ps);
        check (lr > 1.0, "seven voices at full WIDTH are really stereo");
        check (loss > -3.0, "their mono sum keeps the level: %.2f dB against the stereo power", loss);
        const size_t N = 65536;
        std::vector<float> side (m.size ());
        for (size_t i = 0; i < m.size (); ++i) side[i] = 0.5f * (a.L[i] - a.R[i]);
        const auto sm = spectrum (m, (size_t) (1.0 * SR), N), ss = spectrum (side, (size_t) (1.0 * SR), N);
        const double r = db (bandRms (ss, SR, N, 20, 70) / bandRms (sm, SR, N, 20, 70));
        check (r < -24.0, "below 70 Hz the side signal is %.1f dB under the middle", r);
    }
    {
        Engine e; e.prepare (SR, 512); e.setDefaults (); e.setParamValue (p_a_level, 0.f); e.setParamValue (p_crack, 0.f);
        e.setParamValue (p_uni_voices, 7.f); e.setParamValue (p_width, 1.f);
        Audio a = render (e, SR, 1.0, { on (0.0, 33) });
        check (std::memcmp (a.L.data (), a.R.data (), a.L.size () * sizeof (float)) == 0 && peak (a.L) > 0.05, "the core alone is the same sample on both sides");
    }
}

// ------------------------------------------------------------------ 5. clicks between notes
//  The roughest moment (largest second difference) around each note change, against the roughest moment of the
//  first note's own start and of the settled sound.
static double rough (const std::vector<float>& x, size_t a, size_t b)
{
    b = std::min (b, x.size () - 1);
    double m = 0;
    for (size_t i = std::max<size_t> (a, 1); i < b; ++i) m = std::max (m, (double) std::fabs (x[i + 1] - 2.f * x[i] + x[i - 1]));
    return m;
}
static double clickRatio (int flags, float hit, const std::vector<Ev>& ev, const std::vector<double>& changes, double secs, double* worstAt = nullptr, int filt = 0)
{
    Engine e; e.prepare (SR, 512); e.setDefaults ();
    e.setBenchFlags (flags);
    //  a soft, dark patch: its own note starts are gentle, so a splice has nowhere to hide.  With HIT up the
    //  oscillators restart (a new voice, the old one faded); the snap and the crack are left out of it.
    e.setParamValue (p_hit, hit); e.setParamValue (p_crack, 0.f); e.setParamValue (p_snap, 0.f); e.setParamValue (p_amp_attack, 0.006f);
    e.setParamValue (p_amp_sustain, 0.9f); e.setParamValue (p_amp_release, 0.5f); e.setParamValue (p_lfo1_target, 0.f);
    e.setParamValue (p_filt_type, (float) filt); e.setParamValue (p_bite, 0.f);
    e.setParamValue (p_cutoff, filt == 3 ? 200.f : 320.f); e.setParamValue (p_fenv_amt, 0.f); e.setParamValue (p_keyfollow, 0.f);
    Audio a = render (e, SR, secs, ev);
    const auto m = a.mono ();
    const double lat = e.latency () / SR;
    //  reference: the roughest settled moment anywhere (well after one change, before the next), and the first start
    double ref = rough (m, (size_t) (lat * SR), (size_t) ((lat + 0.03) * SR));
    for (size_t i = 0; i < changes.size (); ++i) {
        const double a0 = changes[i] + lat + 0.016, a1 = (i + 1 < changes.size () ? changes[i + 1] : secs - 0.1) + lat - 0.003;
        if (a1 > a0) ref = std::max (ref, rough (m, (size_t) (a0 * SR), (size_t) (a1 * SR)));
    }
    double worst = 0;
    for (double c : changes) {
        const double r = rough (m, (size_t) ((c + lat - 0.002) * SR), (size_t) ((c + lat + 0.014) * SR));
        if (r > worst) { worst = r; if (worstAt) *worstAt = c; }
    }
    return worst / std::max (ref, 1e-9);
}

static void testClicks ()
{
    section ("5. note-to-note clicks (roughest moment at a note change / roughest moment of the sound itself)");
    std::vector<Ev> tails; std::vector<double> tc;
    { double t = 0; int n = 0; const int notes[] = { 33, 36, 31, 40, 33, 45, 29, 33 };
      for (int i = 0; i < 24; ++i) { tails.push_back (on (t, notes[n % 8])); if (i) tc.push_back (t); tails.push_back (off (t + 0.11 + 0.013 * (i % 5), notes[n % 8])); ++n; t += 0.171 + 0.0137 * (i % 7); } }
    std::vector<Ev> over; std::vector<double> oc;
    { double t = 0; const int notes[] = { 33, 38, 31, 36, 43, 33 };
      for (int i = 0; i < 18; ++i) { over.push_back (on (t, notes[i % 6])); if (i) oc.push_back (t); over.push_back (off (t + 0.27, notes[i % 6])); t += 0.153 + 0.011 * (i % 3); } }
    std::vector<Ev> fast; std::vector<double> fc;
    { double t = 0; for (int i = 0; i < 30; ++i) { fast.push_back (on (t, 33)); if (i) fc.push_back (t); fast.push_back (off (t + 0.02, 33)); t += 0.031 + 0.0007 * i; }
      for (int i = 0; i < 6; ++i) { const double b = 1.3 + 0.3 * i; fast.push_back (on (b, 33)); fast.push_back (on (b + 0.0013, 40)); fast.push_back (on (b + 0.0031, 45)); fc.push_back (b); fc.push_back (b + 0.0013); fc.push_back (b + 0.0031);
                                    fast.push_back (off (b + 0.2, 33)); fast.push_back (off (b + 0.2, 40)); fast.push_back (off (b + 0.2, 45)); } }
    double at = 0;
    for (float hit : { 0.f, 0.6f }) {
        double r = clickRatio (0, hit, tails, tc, 5.5, &at);
        check (r < 3.0, "HIT %3.0f %%: 23 notes in release tails: %.2f x (worst at %.3f s)", hit * 100, r, at);
        r = clickRatio (0, hit, over, oc, 4.0, &at);
        check (r < 3.0, "HIT %3.0f %%: 17 overlapping notes: %.2f x (worst at %.3f s)", hit * 100, r, at);
        r = clickRatio (0, hit, fast, fc, 3.6, &at);
        check (r < 3.0, "HIT %3.0f %%: 30 ms repeats and three-key flams: %.2f x (worst at %.3f s)", hit * 100, r, at);
    }
    for (int f = 1; f < 4; ++f) {
        const double r = clickRatio (0, 0.6f, tails, tc, 5.5, &at, f);
        check (r < 3.0, "filter %d, HIT 60 %%: notes in release tails: %.2f x", f, r);
    }
    {
        const double r = clickRatio (Engine::B_HARD_STEAL, 0.6f, over, oc, 4.0, &at);
        check (r > 3.0, "(broken on purpose: the old note is cut, not faded) the check fails: %.2f x", r);
    }
    {   //  LEGATO: no new front, the pitch just moves
        Engine e; e.prepare (SR, 512); e.setDefaults (); e.setParamValue (p_mode, 1.f); e.setParamValue (p_hit, 1.f);
        Engine g; g.prepare (SR, 512); g.setDefaults (); g.setParamValue (p_mode, 0.f); g.setParamValue (p_hit, 1.f);
        const std::vector<Ev> ev = { on (0.0, 33), on (0.5, 40), off (0.55, 33), off (1.0, 40) };
        Audio a = render (e, SR, 1.2, ev), b = render (g, SR, 1.2, ev);
        const size_t s0 = (size_t) (0.5 * SR) + (size_t) e.latency (), s1 = s0 + (size_t) (0.02 * SR);
        check (peak (a.L, s0, s1) < 0.8 * peak (b.L, s0, s1), "LEGATO gives an overlapping note no new front (peak %.2f against %.2f retriggered)", peak (a.L, s0, s1), peak (b.L, s0, s1));
    }
}

// ------------------------------------------------------------------ 6. ring-out
static void testRingOut ()
{
    section ("6. ring-out: the tail after the keys are let go");
    struct Case { const char* name; int filt; float res, fb, dirt; bool panic; };
    const Case cases[] = {
        { "default", 0, 0.25f, 0.f, 0.45f, false },
        { "LADDER resonance full, FEEDBACK full", 0, 1.f, 1.f, 1.f, false },
        { "SCREAM resonance full", 1, 1.f, 0.5f, 0.8f, false },
        { "COMB resonance full", 2, 1.f, 1.f, 0.7f, false },
        { "THROAT resonance full", 3, 1.f, 1.f, 0.7f, false },
        { "every PANIC knob full", 0, 0.5f, 0.7f, 0.7f, true },
    };
    for (const Case& c : cases) {
        Engine e; e.prepare (SR, 512); e.setDefaults ();
        e.setParamValue (p_filt_type, (float) c.filt); e.setParamValue (p_res, c.res); e.setParamValue (p_drive_fb, c.fb); e.setParamValue (p_dirt, c.dirt);
        e.setParamValue (p_amp_release, 0.3f);
        if (c.panic) setPanic (e, 1.f);
        Transport tr; tr.on = true; tr.bpm = 100;
        std::vector<Ev> ev;
        for (int i = 0; i < 8; ++i) { ev.push_back (on (i * 0.25, 33 + (i % 3) * 7)); ev.push_back (off (i * 0.25 + 0.2, 33 + (i % 3) * 7)); }
        Audio a = render (e, SR, 8.0, ev, 256, tr);
        const double early = std::max (peak (a.L, 0, (size_t) (2.0 * SR)), peak (a.R, 0, (size_t) (2.0 * SR)));
        const double late = std::max (peak (a.L, (size_t) (5.0 * SR)), peak (a.R, (size_t) (5.0 * SR)));
        check (early > 0.05 && late == 0.0, "%s: sounded (peak %.2f), then exactly silent from 3 s after the last key (peak %.2g)", c.name, early, late);
    }
    {
        bool silent = true;
        for (int p = 0; p < numPresets (); ++p) {
            Engine e; e.prepare (SR, 512); e.loadPreset (p); setPanic (e, 0.7f); e.setParamValue (p_attack, 1.f);
            Audio a = render (e, SR, 1.0, {});
            if (peak (a.L) != 0.0 || peak (a.R) != 0.0) silent = false;
        }
        check (silent, "a fresh instance of every factory sound is exactly silent until a key is pressed");
    }
}

// ------------------------------------------------------------------ 7. every parameter matters
static void context (Engine& e)
{
    e.setDefaults ();
    e.setParamValue (p_b_level, 0.7f); e.setParamValue (p_b_fine, 9.f); e.setParamValue (p_uni_voices, 3.f);
    e.setParamValue (p_aux1_level, 0.5f); e.setParamValue (p_aux2_level, 0.5f); e.setParamValue (p_aux3_level, 0.4f);
    e.setParamValue (p_aux1_role, 1.f); e.setParamValue (p_aux2_role, 2.f); e.setParamValue (p_aux3_role, 0.f);
    e.setParamValue (p_lfo1_target, 1.f); e.setParamValue (p_lfo1_amt, 0.5f); e.setParamValue (p_lfo1_rate, 5.f);
    e.setParamValue (p_lfo2_target, 3.f); e.setParamValue (p_lfo2_amt, 0.4f); e.setParamValue (p_lfo2_rate, 3.f);
    e.setParamValue (p_menv_target, 6.f); e.setParamValue (p_menv_amt, 0.6f);
    e.setParamValue (p_menace, 0.4f); e.setParamValue (p_hit, 0.6f); e.setParamValue (p_glide, 0.06f); e.setParamValue (p_velocity, 0.5f);
    e.setParamValue (p_drive_fb, 0.4f); e.setParamValue (p_fenv_sustain, 0.2f); e.setParamValue (p_res, 0.4f); e.setParamValue (p_core_shape, 0.2f);
    e.setParamValue (p_wheel, 1.f);
    setPanic (e, 0.35f);
}
static std::vector<Ev> ctxPhrase ()
{
    return { on (0.00, 33, 0.9f), off (0.30, 33), on (0.40, 40, 0.5f), on (0.62, 45, 1.f), off (0.70, 40), off (0.9, 45),
             on (1.00, 31, 0.7f), { 1.1, BEND, 0, 0.6f }, { 1.2, WHEEL, 0, 0.7f }, off (1.60, 31), { 1.65, BEND, 0, 0.f }, on (1.75, 36, 0.8f), off (2.4, 36) };
}

//  the panel darkens a control that cannot be heard because another one is off (IDLE in ui.html): that must be the truth,
//  and the control must be heard again as soon as the other one is on
static void testIdle ()
{
    section ("7a. idle: what the panel darkens is not heard, and is heard once the other control is on");
    struct Rule { int gate; float off, on; std::vector<int> what; };
    std::vector<Rule> R = { { p_menv_target, 0, 6, { p_menv_amt } }, { p_a_level, 0, .8f, { p_a_wave, p_a_shape, p_a_pitch } }, { p_b_level, 0, .8f, { p_b_wave, p_b_shape, p_b_pitch, p_b_fine } },
        { p_aux1_level, 0, .6f, { p_aux1_wave, p_aux1_int } }, { p_aux2_level, 0, .6f, { p_aux2_wave, p_aux2_int } }, { p_aux3_level, 0, .6f, { p_aux3_wave, p_aux3_int } },
        { p_uni_voices, 1, 5, { p_uni_detune, p_width } }, { p_hit, 0, .8f, { p_crack } }, { p_fenv_amt, 0, .6f, { p_fenv_attack, p_fenv_decay, p_fenv_sustain, p_fenv_curve } }, { p_snap, 0, .6f, { p_snap_time } }, { p_drive_fb, 0, .5f, { p_fb_tone } } };
    for (int l = 0; l < 2; ++l) { const int r = l ? p_lfo2_rate : p_lfo1_rate; R.push_back ({ r + 3, 0, 1, { r, r + 1, r + 2, r + 4, r + 5 } }); R.push_back ({ r + 4, 0, .6f, { r, r + 1, r + 2, r + 3, r + 5 } }); R.push_back ({ r + 1, 5, 0, { r, r + 5 } }); }
    Transport tr; tr.on = true; tr.bpm = 126;
    //  at level 0 and heard all the same: lifted by an LFO or by MOD ENV, or on SYNC - the panel must not darken these
    struct Lift { const char* what; std::vector<std::pair<int, float>> with; int p; };
    for (const Lift& l : std::vector<Lift> { { "AUX 1 INT, LFO 1 on its level", { { p_aux1_level, 0.f }, { p_lfo1_target, 9.f }, { p_lfo1_amt, .8f } }, p_aux1_int }, { "AUX 3 INT, MOD ENV on its level", { { p_aux3_level, 0.f }, { p_menv_target, 11.f }, { p_menv_amt, .8f } }, p_aux3_int },
         { "FB TONE, LFO 2 on FEEDBACK", { { p_drive_fb, 0.f }, { p_lfo2_target, 4.f }, { p_lfo2_amt, .8f } }, p_fb_tone }, { "AUX 2 INT on SYNC", { { p_aux2_level, 0.f }, { p_aux2_role, 3.f } }, p_aux2_int } }) {
        Audio a[2]; for (int k = 0; k < 2; ++k) { Engine e; e.prepare (SR, 256); context (e); for (auto [q, v] : l.with) e.setParamValue (q, v); e.setParamValue (l.p, k ? SPECS[l.p].hi : SPECS[l.p].lo); a[k] = render (e, SR, 1.0, ctxPhrase (), 256, tr); }
        double most = 0; for (size_t i = 0; i < a[0].L.size (); ++i) most = std::max (most, (double) std::fabs (a[0].L[i] - a[1].L[i])); check (most > 1e-3, "%s is heard with the level at 0 (%.2g)", l.what, most);
    }
    for (const Rule& r : R) for (int p : r.what) for (int open = 0; open < 2; ++open) {
        const int n = std::max (2, numChoices (p)); Audio first; double most = 0;
        for (int k = 0; k < n; ++k) {
            Engine e; e.prepare (SR, 256); context (e); e.setParamValue (p_snap, .5f); if (r.gate == p_fenv_amt) e.setParamValue (p_menv_target, 0.f); e.setParamValue (r.gate, open ? r.on : r.off);
            e.setParamValue (p, numChoices (p) ? (float) k : k ? SPECS[p].hi : SPECS[p].lo); Audio a = render (e, SR, 1.0, ctxPhrase (), 256, tr);
            if (! k) { first = a; continue; } for (size_t i = 0; i < a.L.size (); ++i) most = std::max (most, (double) std::max (std::fabs (a.L[i] - first.L[i]), std::fabs (a.R[i] - first.R[i])));
        }
        check (open ? most > 1e-3 : most < 1e-6, "%s with %s at %g: %s (%.2g)", SPECS[p].name, SPECS[r.gate].name, (double) (open ? r.on : r.off), open ? "heard" : "not heard", most);
    }
}

static void testEveryParam ()
{
    section ("7. every parameter makes a measurable difference (lowest against highest setting, in a patch where it should matter;\n      the difference over the whole phrase or in its most different 20 ms, whichever is larger, against the sound itself)");
    Transport tr; tr.on = true; tr.bpm = 126;
    struct Row { int p; double d; };
    std::vector<Row> rows;
    for (int p = 0; p < NUM_PARAMS; ++p) { if (p == p_morph) continue;         // (the wrapper's: anhost)
        const Spec& s = SPECS[p];
        Audio out[2];
        for (int side = 0; side < 2; ++side) {
            Engine e; e.prepare (SR, 512); context (e);
            std::vector<Ev> ev = ctxPhrase ();
            float v = side == 0 ? s.lo : s.hi;
            if (s.kind == K_SEC) v = side == 0 ? s.lo : std::min (s.hi, 1.0f);
            if (s.flags & F_DEPTH) e.setParamValue (p_attack, 1.f);
            if (p == p_rise || p == p_calm) {
                for (int id : PANIC_IDS) e.setParamValue (id + 1, 0.9f);
                ev.push_back (par (0.3, p_attack, 1.f)); ev.push_back (par (1.0, p_attack, 0.f));
                v = side == 0 ? 0.005f : (p == p_rise ? 0.6f : 1.0f);
            }
            if (p == p_attack) for (int id : PANIC_IDS) e.setParamValue (id + 1, 0.9f);
            if (p == p_lfo1_sync || p == p_lfo2_sync) v = side == 0 ? 0.f : 6.f;
            if (p == p_lfo1_rate || p == p_lfo2_rate) v = side == 0 ? 0.7f : 9.f;
            if (p == p_snap_time) v = side == 0 ? 0.004f : 0.2f;
            if (p == p_length) { e.setParamValue (p_amp_sustain, 0.3f); v = side == 0 ? 0.03f : 2.f; }
            if (p == p_fenv_decay) v = side == 0 ? 0.01f : 1.f;
            if (p == p_core_oct || p == p_core_shape) e.setParamValue (p_weight, 0.9f);
            if (p == p_menv_target) v = side == 0 ? 0.f : 1.f;
            if (p == p_aux1_wave || p == p_aux2_wave || p == p_aux3_wave) v = side == 0 ? 0.f : 1.f;
            e.setParamValue (p, v);
            out[side] = render (e, SR, 2.8, ev, 256, tr);
        }
        rows.push_back ({ p, std::max (diffDb (out[0], out[1]), diffPeakDb (out[0], out[1])) });
    }
    int weak = 0; double weakest = 0; int wp = 0;
    for (const Row& r : rows) { if (r.d < -30.0) { ++weak; std::printf ("        weak: %-22s %.1f dB\n", SPECS[r.p].name, r.d); } if (r.d < weakest) { weakest = r.d; wp = r.p; } }
    std::sort (rows.begin (), rows.end (), [] (const Row& a, const Row& b) { return a.d < b.d; });
    std::printf ("        the five smallest: ");
    for (int i = 0; i < 5; ++i) std::printf ("%s %.1f dB%s", SPECS[rows[(size_t) i].p].name, rows[(size_t) i].d, i < 4 ? ", " : "\n");
    check (weak == 0, "all %d parameters change the sound by more than -30 dB of its own level (smallest: %s, %.1f dB)", NUM_PARAMS, SPECS[wp].name, weakest);

    const int lists[] = { p_a_wave, p_b_wave, p_filt_type, p_drive_kind, p_drive_pos, p_aux1_wave, p_aux1_role, p_lfo1_shape, p_lfo1_target, p_wheel, p_lfo1_sync };
    for (int p : lists) {
        const int n = numChoices (p);
        std::vector<Audio> a ((size_t) n);
        for (int c = 0; c < n; ++c) {
            Engine e; e.prepare (SR, 512); context (e);
            if (p == p_b_wave) e.setParamValue (p_a_level, 0.f);
            if (p == p_aux1_wave) { e.setParamValue (p_aux1_role, 0.f); e.setParamValue (p_aux1_level, 0.9f); }
            e.setParamValue (p, (float) c);
            a[(size_t) c] = render (e, SR, 2.8, ctxPhrase (), 256, tr);
        }
        double closest = 0; int ci = 0, cj = 0;
        for (int i = 0; i < n; ++i) for (int j = i + 1; j < n; ++j) { const double d = diffDb (a[(size_t) i], a[(size_t) j]); if (d < closest) { closest = d; ci = i; cj = j; } }
        char n1[48], n2[48]; formatValue (p, (float) ci, n1, 48); formatValue (p, (float) cj, n2, 48);
        check (closest > -26.0, "%-14s %2d entries, the two most alike (%s, %s) differ by %.1f dB", SPECS[p].name, n, n1, n2, closest);
    }
}

// ------------------------------------------------------------------ 8. PANIC knobs are absent at zero
static void testPanicAbsent ()
{
    section ("8. PANIC ATTACK: absent at zero, present above it");
    Transport tr; tr.on = true; tr.bpm = 126;
    auto base = [&] (int flags, std::vector<Ev> extra = {}) {
        Engine e; e.prepare (SR, 512); e.setDefaults (); e.setBenchFlags (flags);
        std::vector<Ev> ev = phrase ();
        for (Ev& v : ev) v.t += 1.0;
        for (const Ev& v : extra) ev.push_back (v);
        return render (e, SR, 4.8, ev, 256, tr);
    };
    const Audio ref = base (0), stripped = base (Engine::B_NO_PANIC);
    check (same (ref, stripped) && peak (ref.L) > 0.1, "all nine at zero: bit-identical to the engine with the PANIC code switched out");
    {
        const Audio a = base (0, { par (0.0, p_attack, 1.f), par (2.0, p_attack, 0.f) });
        check (same (ref, a), "holding ATTACK with every depth at zero changes nothing, bit for bit");
    }
    {
        std::vector<Ev> ex;
        for (int id : PANIC_IDS) { ex.push_back (par (0.0, id, 1.f)); ex.push_back (par (0.3, id, 0.f)); }
        const Audio a = base (0, ex);
        check (same (ref, a), "knobs turned up and back to zero before playing leave nothing behind, bit for bit");
    }
    for (int k = 0; k < 9; ++k) {
        const Audio a = base (0, { par (0.0, PANIC_IDS[k], 1.f) });
        const Audio hf = base (0, { par (0.0, PANIC_IDS[k], 0.5f) });
        const Audio t = base (0, { par (0.0, PANIC_IDS[k], 0.02f) });
        const Audio viaAttack = base (0, { par (0.0, PANIC_IDS[k] + 1, 1.f), par (0.0, p_attack, 1.f), par (0.0, p_rise, 0.005f) });
        const double d1 = diffDb (ref, a), dh = diffDb (ref, hf), da = diffDb (ref, viaAttack);
        //  the three tempo-locked ones act by chance per sixteenth: at 2 % nothing may happen in four seconds, and that is right
        const bool byChance = (k == 5 || k == 7 || k == 8);
        check (d1 > -20.0 && dh > -26.0 && (byChance || ! same (ref, t)) && da > -20.0,
               "%-18s at 100 %%: %.1f dB of change; at 50 %%: %.1f dB; through ATTACK: %.1f dB%s", SPECS[PANIC_IDS[k]].name, d1, dh, da, byChance ? "" : "; at 2 % no longer bit-identical");
    }
    {   //  the ramp: RISE and CALM are times
        Engine e; e.prepare (SR, 512); e.setDefaults ();
        e.setParamValue (p_rise, 0.5f); e.setParamValue (p_calm, 1.0f);
        std::vector<float> L (480), R (480);
        e.setParamValue (p_attack, 1.f);
        int nUp = 0; while (e.meter ().attack < 0.999f && nUp < 2000) { e.process (L.data (), R.data (), 480); ++nUp; }
        e.setParamValue (p_attack, 0.f);
        int nDown = 0; while (e.meter ().attack > 0.001f && nDown < 2000) { e.process (L.data (), R.data (), 480); ++nDown; }
        check (std::abs (nUp - 50) <= 3 && std::abs (nDown - 100) <= 3, "the ATTACK ramp takes RISE to come (%.2f s for 0.50) and CALM to go (%.2f s for 1.00)", nUp * 0.01, nDown * 0.01);
    }
    {   //  the wheel as the button
        Engine e; e.prepare (SR, 512); e.setDefaults (); e.setParamValue (p_wheel, 4.f); e.setParamValue (p_pd_tremor, 1.f);
        std::vector<float> L (4800), R (4800);
        e.modWheel (0.5f);
        for (int i = 0; i < 30; ++i) e.process (L.data (), R.data (), 4800);
        check (std::fabs (e.meter ().attack - 0.5f) < 0.01f && std::fabs (e.meter ().panic[4] - 0.5f) < 0.01f, "mod wheel at half, set to ATTACK: the ramp sits at %.2f and TREMOR at %.2f", e.meter ().attack, e.meter ().panic[4]);
    }
}

// ------------------------------------------------------------------ 9. levels and 10. cost
static void testLevelsAndCost ()
{
    section ("9. levels of the factory sounds (loudest 200 ms of the standard phrase)");
    double lo = 1e9, hi = -1e9, pk = 0, costMax = 0; int costWho = 0;
    for (int p = 0; p < numPresets (); ++p) {
        Engine e; e.prepare (SR, 512); e.loadPreset (p);
        Timer t;
        Audio a = render (e, SR, 3.8, phrase ());
        const double cost = t.secs () / 3.8 * 100.0;
        const double l = anl::db (anl::loudness (a.mono (), SR));
        lo = std::min (lo, l); hi = std::max (hi, l);
        pk = std::max (pk, std::max (peak (a.L), peak (a.R)));
        if (cost > costMax) { costMax = cost; costWho = p; }
    }
    check (numPresets () >= 40, "%d factory sounds", numPresets ());
    check (lo > TARGET_DB - 0.75 && hi < TARGET_DB + 0.75, "all within %.2f .. %.2f dB (target %.1f)", lo, hi, TARGET_DB);
    check (pk <= 0.9851, "no sample above the ceiling: highest %.4f", pk);

    section ("10. cost (share of one core at 48 kHz, standard phrase; best of three)");
    auto timeIt = [] (int p, bool heavy) {
        double best = 1e9;
        for (int r = 0; r < 3; ++r) {
            Engine e; e.prepare (SR, 512);
            if (p >= 0) e.loadPreset (p);
            if (heavy) {
                e.setDefaults ();
                e.setParamValue (p_uni_voices, 7.f); e.setParamValue (p_width, 1.f); e.setParamValue (p_b_level, 1.f); e.setParamValue (p_a_wave, 0.f); e.setParamValue (p_b_wave, 1.f);
                e.setParamValue (p_aux1_level, 0.5f); e.setParamValue (p_aux2_level, 0.5f); e.setParamValue (p_aux3_level, 0.5f); e.setParamValue (p_aux3_wave, 4.f);
                e.setParamValue (p_aux1_role, 3.f); e.setParamValue (p_aux2_role, 1.f);
                e.setParamValue (p_drive_kind, 5.f); e.setParamValue (p_drive_pos, 2.f); e.setParamValue (p_dirt, 0.9f); e.setParamValue (p_drive_fb, 0.6f);
                e.setParamValue (p_filt_type, 3.f); e.setParamValue (p_menace, 0.8f); e.setParamValue (p_bite, 0.7f);
                setPanic (e, 0.6f);
            }
            Timer t;
            Audio a = render (e, SR, 3.8, phrase ());
            best = std::min (best, t.secs () / 3.8 * 100.0);
        }
        return best;
    };
    const double costDef = timeIt (DEFAULT_PRESET, false);
    costMax = timeIt (costWho, false);
    check (costDef < 8.0, "the default sound: %.1f %%", costDef);
    check (costMax < 15.0, "the most expensive factory sound (%s): %.1f %%", preset (costWho).name, costMax);
    const double heavy = timeIt (-1, true);
    check (heavy < 15.0, "everything switched on (7 voices stereo, three auxiliaries, AMP in both places, THROAT, all PANIC): %.1f %%", heavy);
}

// ------------------------------------------------------------------ 11. rates and block sizes
static void testRatesBlocks ()
{
    section ("11. sample rates and block sizes");
    double l[4], f[4]; int lat[4];
    const double rates[4] = { 44100.0, 48000.0, 88200.0, 96000.0 };
    bool bounded = true;
    for (int r = 0; r < 4; ++r) {
        Engine e; e.prepare (rates[r], 512); e.loadPreset (DEFAULT_PRESET);
        Audio a = render (e, rates[r], 3.8, phrase (), 333);
        l[r] = anl::db (anl::loudness (a.mono (), rates[r]));
        lat[r] = e.latency ();
        if (peak (a.L) > 0.9851) bounded = false;
        Engine t; t.prepare (rates[r], 512); plain (t); t.setParamValue (p_a_level, 0.f);
        Audio b = render (t, rates[r], 3.5, { on (0.0, 33) });
        f[r] = cents (peakFreq (b.mono (), rates[r], 55.0, (size_t) (0.5 * rates[r]), 131072), 55.0);
    }
    const double spread = *std::max_element (l, l + 4) - *std::min_element (l, l + 4);
    check (spread < 1.0 && bounded, "default sound at 44.1 / 48 / 88.2 / 96 kHz: %.2f %.2f %.2f %.2f dB (within %.2f)", l[0], l[1], l[2], l[3], spread);
    check (std::fabs (f[0]) < 0.5 && std::fabs (f[1]) < 0.5 && std::fabs (f[2]) < 0.5 && std::fabs (f[3]) < 0.5, "tuning at each rate: %.3f %.3f %.3f %.3f cents", f[0], f[1], f[2], f[3]);
    std::printf ("        latency: %d %d %d %d samples\n", lat[0], lat[1], lat[2], lat[3]);
    for (double rate : { 48000.0, 96000.0 }) {
        //  the core's sine starts at zero phase at the key, so its phase tells when the key arrived
        Engine e; e.prepare (rate, 512); plain (e); e.setParamValue (p_a_level, 0.f); e.setParamValue (p_amp_attack, 0.0005f);
        const double f0 = noteHz (45);
        Audio a = render (e, rate, 1.0, { on (0.0, 45) });
        const auto m = a.mono ();
        double re = 0, im = 0; const size_t s0 = (size_t) (0.2 * rate), s1 = (size_t) (0.8 * rate);
        for (size_t i = s0; i < s1; ++i) { const double w = 2 * PI * f0 * (double) i / rate; re += m[i] * std::sin (w); im += m[i] * std::cos (w); }
        double delay = -std::atan2 (im, re) / (2 * PI * f0) * rate;
        const double period = rate / f0;
        while (delay < e.latency () - period / 2) delay += period;
        while (delay > e.latency () + period / 2) delay -= period;
        check (std::fabs (delay - e.latency ()) < 1.5, "at %.0f Hz the sound arrives %.2f samples after the key; reported latency %d", rate, delay, e.latency ());
    }
    {
        std::vector<Audio> a;
        for (int block : { 1, 7, 64, 333, 1024 }) {
            Engine e; e.prepare (SR, 1024); context (e); setPanic (e, 0.5f);
            a.push_back (render (e, SR, 2.6, ctxPhrase (), block));
        }
        bool all = true;
        for (size_t i = 1; i < a.size (); ++i) if (! same (a[0], a[i])) all = false;
        check (all && peak (a[0].L) > 0.1, "blocks of 1, 7, 64, 333 and 1024 samples give the same output, bit for bit (busy patch, PANIC at 50 %%)");
    }
    {
        Engine e; e.prepare (SR, 512); context (e);
        Audio a = render (e, SR, 2.6, ctxPhrase ());
        e.reset ();
        Audio b = render (e, SR, 2.6, ctxPhrase ());
        Engine g; g.prepare (SR, 512); context (g);
        Audio c = render (g, SR, 2.6, ctxPhrase ());
        check (same (a, b) && same (a, c), "the same notes give the same samples: again after reset(), and in a second engine");
    }
}

// ------------------------------------------------------------------ 12. random patches
static void testRandom ()
{
    section ("12. 300 random patches");
    uint32_t seed = 12345;
    auto rnd = [&] () { seed = seed * 1664525u + 1013904223u; return (float) (seed >> 8) / 16777216.f; };
    int bad = 0, quiet = 0, tails = 0; double hi = 0;
    for (int k = 0; k < 300; ++k) {
        Engine e; e.prepare (SR, 512);
        for (int p = 0; p < NUM_PARAMS; ++p) e.setParam (p, rnd ());
        e.setParamValue (p_volume, 0.f);
        e.setParamValue (p_trim, 12.f * rnd ());
        Transport tr; tr.on = true; tr.bpm = 80 + 100 * rnd ();
        std::vector<Ev> ev;
        double t = 0;
        for (int i = 0; i < 6; ++i) { const int n = 24 + (int) (rnd () * 30); ev.push_back (on (t, n, 0.3f + 0.7f * rnd ())); ev.push_back (off (t + 0.05 + 0.2 * rnd (), n)); t += 0.1 + 0.15 * rnd (); }
        ev.push_back ({ 0.2, WHEEL, 0, rnd () }); ev.push_back ({ 0.4, BEND, 0, rnd () * 2 - 1 });
        ev.push_back ({ 1.4, ALLOFF, 0, 0 });
        ev.push_back (par (1.4, p_amp_release, 0.05f)); ev.push_back (par (1.4, p_length, 0.6f));
        Audio a = render (e, SR, 4.4, ev, 256, tr);
        bool ok = true;
        for (size_t i = 0; i < a.L.size (); ++i) if (! std::isfinite (a.L[i]) || ! std::isfinite (a.R[i])) { ok = false; break; }
        const double pk = std::max (peak (a.L), peak (a.R));
        hi = std::max (hi, pk);
        if (! ok || pk > 0.9851) ++bad;
        if (pk < 1e-4) ++quiet;
        if (std::max (peak (a.L, (size_t) (3.9 * SR)), peak (a.R, (size_t) (3.9 * SR))) != 0.0) ++tails;
    }
    check (bad == 0, "all finite and under the ceiling (highest sample %.4f)", hi);
    check (tails == 0, "all exactly silent 2.5 s after ALL OFF (%d were not)", tails);
    std::printf ("        (%d of the 300 made no sound at all: random levels at zero)\n", quiet);
}

// ------------------------------------------------------------------ 13. the rest of the contract
static void testContract ()
{
    section ("13. pedal, ALL OFF, the front of the note, drive levels, meters, the table");
    {
        Engine a; a.prepare (SR, 512); a.setDefaults (); a.setParamValue (p_amp_sustain, 1.f);
        Audio x = render (a, SR, 3.0, { { 0.0, SUS, 0, 1.f }, on (0.1, 33), off (0.3, 33), { 0.6, ALLOFF, 0, 0 }, on (1.0, 36), off (1.3, 36) });
        const double held = rms (x.L, (size_t) (0.4 * SR), (size_t) (0.55 * SR));
        const double tail = peak (x.L, (size_t) (2.5 * SR));
        check (held > 0.01 && tail == 0.0, "the pedal holds a note (rms %.3f); ALL OFF ends it and lets go of the pedal: the next note ends with its key (tail %.2g)", held, tail);
        Engine b; b.prepare (SR, 512); plain (b); b.setParamValue (p_a_level, 0.f);
        Audio y = render (b, SR, 4.0, { { 0.0, BEND, 0, 1.f }, { 0.2, ALLOFF, 0, 0 }, on (0.5, 45) });
        const double f = peakFreq (y.mono (), SR, noteHz (45), (size_t) (1.0 * SR), 131072);
        check (std::fabs (cents (f, noteHz (45))) < 1.0, "ALL OFF also centres the pitch wheel (%.2f cents)", cents (f, noteHz (45)));
    }
    {
        Engine e; e.prepare (SR, 512); e.setDefaults (); e.setParamValue (p_hit, 0.8f); e.setParamValue (p_lfo1_target, 0.f); e.setParamValue (p_amp_release, 0.05f);
        e.setParamValue (p_uni_voices, 5.f); e.setParamValue (p_b_level, 0.7f);
        Audio a = render (e, SR, 2.0, { on (0.0, 33), off (0.3, 33), on (1.0, 33), off (1.3, 33) });
        double d = 0, s = 0; const size_t n = (size_t) (0.25 * SR), o2 = (size_t) (1.0 * SR);
        for (size_t i = 0; i < n; ++i) { const double x = a.L[i] - a.L[i + o2]; d += x * x; s += (double) a.L[i] * a.L[i]; }
        const double dd = 10 * std::log10 (std::max (d, 1e-30) / s);
        check (dd < -60.0, "with HIT up, two notes a second apart are the same samples for 250 ms (difference %.0f dB)", dd);
        double pk[2], body[2];
        for (int i = 0; i < 2; ++i) {
            Engine g; g.prepare (SR, 512); g.setDefaults (); g.setParamValue (p_hit, i ? 1.f : 0.f); g.setParamValue (p_glue, 0.f); g.setParamValue (p_trim, -8.f);
            g.setParamValue (p_lfo1_target, 0.f); g.setParamValue (p_amp_sustain, 1.f);
            Audio b = render (g, SR, 1.0, { on (0.0, 33) });
            pk[i] = peak (b.L, 0, (size_t) (0.03 * SR)); body[i] = rms (b.L, (size_t) (0.5 * SR), (size_t) (0.9 * SR));
        }
        check (db (pk[1] / body[1]) - db (pk[0] / body[0]) > 4.0, "HIT 100 %% lifts the first 30 ms over the body by %.1f dB more than HIT 0", db (pk[1] / body[1]) - db (pk[0] / body[0]));
    }
    {
        static const char* KN[6] = { "TUBE", "CLIP", "FOLD", "RECTIFY", "CRUSH", "AMP" };
        //  the upper path alone, one saw and then a saw with a detuned pulse: the two ends of what the table was measured for
        for (int src = 0; src < 2; ++src) {
            double all[6][5]; double worst = 0; int wk = 0;
            for (int k = 0; k < 6; ++k) {
                double lo = 1e9, hi = -1e9; int j = 0;
                for (float d : { 0.15f, 0.35f, 0.55f, 0.8f, 1.f }) {
                    Engine e; e.prepare (SR, 512); plain (e); e.setParamValue (p_weight, 0.f); e.setParamValue (p_cutoff, 4000.f);
                    e.setParamValue (p_drive_kind, (float) k); e.setParamValue (p_dirt, d);
                    if (src == 1) { e.setParamValue (p_b_level, 0.6f); e.setParamValue (p_b_fine, 7.f); }
                    Audio a = render (e, SR, 2.5, { on (0.0, 33) });
                    const double l = db (rms (a.L, (size_t) (0.3 * SR), (size_t) (2.4 * SR)));
                    all[k][j++] = l; lo = std::min (lo, l); hi = std::max (hi, l);
                }
                if (hi - lo > worst) { worst = hi - lo; wk = k; }
            }
            double klo = 1e9, khi = -1e9;
            for (int k = 0; k < 6; ++k) { klo = std::min (klo, all[k][2]); khi = std::max (khi, all[k][2]); }
            check (worst < 5.0, "%s: each kind keeps its level from DIRT 15 to 100 %%: the worst (%s) moves %.1f dB", src ? "saw + detuned pulse" : "one saw", KN[wk], worst);
            check (khi - klo < 7.0, "%s: the six kinds at DIRT 55 %% sit within %.1f dB of each other", src ? "saw + detuned pulse" : "one saw", khi - klo);
            std::printf ("        dB at DIRT 15/35/55/80/100:");
            for (int k = 0; k < 6; ++k) std::printf (" %s %.1f %.1f %.1f %.1f %.1f;", KN[k], all[k][0], all[k][1], all[k][2], all[k][3], all[k][4]);
            std::printf ("\n");
        }
    }
    {
        double share[2];
        for (int i = 0; i < 2; ++i) {
            Engine e; e.prepare (SR, 512); plain (e); e.setParamValue (p_cutoff, 1200.f); e.setParamValue (p_dirt, i ? 0.9f : 0.f);
            Audio a = render (e, SR, 2.0, { on (0.0, 33) });
            const auto m = spectrum (a.mono (), (size_t) (0.5 * SR), 65536);
            share[i] = db (bandRms (m, SR, 65536, 2000, 12000) / bandRms (m, SR, 65536, 20, 20000));
        }
        check (share[1] - share[0] > 10.0, "DIRT 90 %% behind a 1.2 kHz filter puts %.1f dB more of the sound above 2 kHz", share[1] - share[0]);
    }
    {
        Engine e; e.prepare (SR, 512); e.setDefaults (); e.setParamValue (p_pa_tremor, 0.7f); e.setParamValue (p_amp_sustain, 1.f); e.setParamValue (p_cutoff, 3000.f);
        std::vector<float> L (4800), R (4800);
        e.noteOn (33, 1.f);
        for (int i = 0; i < 5; ++i) e.process (L.data (), R.data (), 4800);
        const Meter& m = e.meter ();
        bool scope = false; for (float v : m.scope) if (v != 0.f) scope = true;
        check (m.outPeak > 0.05f && m.core > 0.01f && m.upper > 0.01f && m.env > 0.1f && m.note == 33 && scope && std::fabs (m.panic[4] - 0.7f) < 0.01f && m.cutoffHz > 20.f,
               "meters: out %.2f core %.2f upper %.2f env %.2f note %d cutoff %.0f Hz TREMOR %.2f, scope filled", m.outPeak, m.core, m.upper, m.env, m.note, m.cutoffHz, m.panic[4]);
    }
    {
        bool ok = true; int stage = 0;
        for (int i = 0; i < NUM_PARAMS; ++i) {
            const Spec& s = SPECS[i];
            if (! s.hint || std::strlen (s.hint) < 12 || s.def < s.lo || s.def > s.hi || findParam (s.id) != i) ok = false;
            if (s.kind == K_CHOICE && numChoices (i) != (int) (s.hi - s.lo) + 1) ok = false;
            if (std::fabs (normToValue (i, valueToNorm (i, s.def)) - s.def) > 1e-3f * std::max (1.f, std::fabs (s.def))) ok = false;
            char b[64]; formatValue (i, s.def, b, 64); if (b[0] == 0) ok = false;
            if (s.flags & F_STAGE) ++stage;
        }
        check (ok, "the table: %d parameters, unique ids, hints, defaults in range, lists counted, values printable", NUM_PARAMS);
        //  Live shows no parameters at all above 64: the host list is 55 at most (the wrapper adds 5 macros and Bypass)
        bool must = true;
        const int need[] = { p_hit, p_weight, p_bite, p_dirt, p_menace, p_cutoff, p_res, p_length, p_attack, p_rise, p_calm, p_b_beat, p_lfo1_rate, p_lfo2_rate,
                             p_pa_flinch, p_pa_choke, p_pa_throat, p_pa_dissociate, p_pa_tremor, p_pa_intrusive, p_pa_tunnel, p_pa_seizure, p_pa_blackout };
        for (int id : need) if ((SPECS[id].flags & F_STAGE) == 0) must = false;
        check (stage <= 55 && must, "%d parameters are offered to the host (55 at most), among them the eight main controls, the nine PANIC knobs, ATTACK, RISE, CALM, B BEAT and both LFO RATEs", stage);
    }
}


// ------------------------------------------------------------------ 14. LFOs at audio rate
static float rateFor (int range, double hz)
{
    static const double LO[4] = { 0, 20, 200, 2000 }, HI[4] = { 0, 200, 2000, 10000 };
    return normToValue (p_lfo1_rate, (float) (std::log (hz / LO[range]) / std::log (HI[range] / LO[range])));
}
//  a steady carrier an octave above the played note (so the split's notch leaves it alone), nearly a sine
static void carrier (Engine& e)
{
    plain (e); e.setParamValue (p_weight, 0.f); e.setParamValue (p_a_wave, 2.f); e.setParamValue (p_a_shape, 0.f); e.setParamValue (p_a_pitch, 12.f);
}
static double fastAliasDb (int target, int sync, int bin, int shape, float amt, int flags, int wave = 0)
{
    const size_t N = 65536;
    const double f0 = (double) bin * SR / (double) N;
    Engine e; e.prepare (SR, 512); plain (e);
    e.setBenchFlags (flags);
    e.setParamValue (p_a_wave, (float) wave); e.setParamValue (p_cutoff, target == 1 ? 2000.f : 18000.f);
    e.setParamValue (p_dirt, target == 3 ? 0.4f : 0.f);
    e.setParamValue (p_lfo1_target, (float) target); e.setParamValue (p_lfo1_sync, (float) sync); e.setParamValue (p_lfo1_shape, (float) shape); e.setParamValue (p_lfo1_amt, amt);
    const double exact = 69.0 + 12.0 * std::log2 (f0 / 440.0);
    const int note = (int) std::floor (exact);
    e.setBenchTune (exact - note);
    Audio a = render (e, SR, 3.2, { on (0.0, note) });
    const auto m = spectrum (a.mono (), (size_t) (1.5 * SR), N);
    double top = 0, worst = 0;
    const size_t lim = (size_t) (20000.0 / SR * N);
    for (size_t i = 8; i < lim; ++i) {
        const size_t r = i % (size_t) bin;
        if (r <= 6 || r >= (size_t) bin - 6) top = std::max (top, m[i]); else worst = std::max (worst, m[i]);
    }
    return db (worst / std::max (top, 1e-12));
}

static void testFastLfo ()
{
    section ("14. LFOs at audio rate");
    {   //  rate and depth: amplitude modulation at 50 % puts two sidebands 12 dB under the carrier, at exactly the LFO's distance
        const double want[3] = { 100.0, 1000.0, 8000.0 }; const int range[3] = { 1, 2, 3 };
        for (int k = 0; k < 3; ++k) {
            Engine e; e.prepare (SR, 512); carrier (e);
            e.setParamValue (p_lfo1_target, 13.f); e.setParamValue (p_lfo1_range, (float) range[k]); e.setParamValue (p_lfo1_rate, rateFor (range[k], want[k])); e.setParamValue (p_lfo1_amt, 0.5f);
            Audio a = render (e, SR, 3.5, { on (0.0, 45) });
            const auto m = a.mono ();
            const double fc = 2.0 * noteHz (45);
            const double fs = peakFreq (m, SR, fc + want[k], (size_t) (0.6 * SR), 131072);
            const double ac = toneAmp (m, SR, fc, (size_t) (0.6 * SR), (size_t) (3.3 * SR)), as = toneAmp (m, SR, fs, (size_t) (0.6 * SR), (size_t) (3.3 * SR));
            const double got = fs - fc;
            check (std::fabs (got / want[k] - 1.0) < 0.002 && std::fabs (db (as / ac) + 12.04) < 1.5, "asked for %.0f Hz: the sideband sits %.2f Hz from the carrier, %.1f dB under it (-12.0 expected)", want[k], got, db (as / ac));
        }
        check (std::fabs (lfoHz (1, normToValue (p_lfo1_rate, 1.f)) - lfoHz (2, normToValue (p_lfo1_rate, 0.f))) < 0.01f && std::fabs (lfoHz (2, normToValue (p_lfo1_rate, 1.f)) - lfoHz (3, normToValue (p_lfo1_rate, 0.f))) < 0.1f
               && std::fabs (lfoHz (3, normToValue (p_lfo1_rate, 1.f)) - 10000.f) < 1.f,
               "the stages meet: 20-200 Hz, 200 Hz-2 kHz, 2-10 kHz (top of one = bottom of the next)");
    }
    {   //  SYNC on NOTE: the LFO is a multiple of the note, whatever the note
        Engine e; e.prepare (SR, 512); carrier (e);
        e.setParamValue (p_lfo1_target, 13.f); e.setParamValue (p_lfo1_sync, 18.f); e.setParamValue (p_lfo1_amt, 0.5f);
        Audio a = render (e, SR, 3.5, { on (0.0, 40) });
        const double fc = 2.0 * noteHz (40);
        const double fs = peakFreq (a.mono (), SR, fc + 3.0 * noteHz (40), (size_t) (0.6 * SR), 131072);
        check (std::fabs (cents (fs, 5.0 * noteHz (40))) < 0.5, "NOTE x3 on E1: the sideband is the 5th harmonic, %.3f cents off", cents (fs, 5.0 * noteHz (40)));
    }
    {   //  aliasing: the LFO on a multiple of the note, so everything real is a harmonic and anything else is folded
        static const char* TN[15] = { "", "CUTOFF", "RESONANCE", "DIRT", "FEEDBACK", "FB TONE", "A SHAPE", "", "PITCH", "", "", "", "BITE", "UPPER LEVEL", "" };
        for (int t : { 13, 1, 8, 6, 3 }) {
            const double a1 = fastAliasDb (t, 17, 137, 0, 0.5f, 0);      // 100 Hz note, LFO 201 Hz
            const double a2 = fastAliasDb (t, 20, 541, 0, 0.5f, 0);      // 396 Hz note, LFO 2.8 kHz
            const double a3 = fastAliasDb (t, 20, 1361, 0, 0.5f, 0);     // 997 Hz note, LFO 7.0 kHz
            const double lim = (t == 8) ? -40.0 : -55.0;
            check (std::max (a1, std::max (a2, a3)) < lim, "%-11s sine at 50 %%: LFO 0.2 kHz %.1f dB, 2.8 kHz %.1f dB, 7.0 kHz %.1f dB", TN[t], a1, a2, a3);
        }
        {
            const double a1 = fastAliasDb (8, 17, 137, 0, 0.2f, 0), a2 = fastAliasDb (8, 20, 541, 0, 0.2f, 0);
            check (std::max (a1, a2) < -55.0, "PITCH       sine at 20 %% (a semitone each way): LFO 0.2 kHz %.1f dB, 2.8 kHz %.1f dB", a1, a2);
        }
        const double sq = std::max (fastAliasDb (13, 20, 541, 4, 0.5f, 0), fastAliasDb (13, 20, 1361, 4, 0.5f, 0));
        const double rp = std::max (fastAliasDb (13, 20, 541, 2, 0.5f, 0), fastAliasDb (1, 20, 541, 3, 0.4f, 0));
        check (sq < -50.0 && rp < -50.0, "square and ramps on UPPER LEVEL and CUTOFF at 2.8 and 7.0 kHz: %.1f and %.1f dB", sq, rp);
        const double broken = fastAliasDb (13, 20, 1361, 4, 0.5f, Engine::B_NO_BLEP, 2);
        const double whole  = fastAliasDb (13, 20, 1361, 4, 0.5f, 0, 2);
        check (broken > -50.0 && whole < -50.0, "(broken on purpose: the LFO's square without band-limiting) the check fails: %.1f dB against %.1f dB", broken, whole);
    }
    {   //  sweeping RATE: no steps.  The roughest moment of a slow sweep across a whole stage is no rougher than the top of the stage held.
        auto run = [] (bool sweep) {
            Engine e; e.prepare (SR, 512); carrier (e);
            e.setParamValue (p_lfo1_target, 13.f); e.setParamValue (p_lfo1_range, 2.f); e.setParamValue (p_lfo1_amt, 0.5f);
            e.setParamValue (p_lfo1_rate, normToValue (p_lfo1_rate, sweep ? 0.f : 1.f));
            std::vector<Ev> ev = { on (0.0, 45) };
            if (sweep) for (int i = 0; i <= 150; ++i) ev.push_back (par (0.3 + i * 0.01, p_lfo1_rate, normToValue (p_lfo1_rate, i / 150.f)));
            Audio a = render (e, SR, 2.2, ev);
            const auto m = a.mono ();
            double r = 0;
            for (size_t i = (size_t) (0.25 * SR); i + 1 < (size_t) (2.0 * SR); ++i) r = std::max (r, (double) std::fabs (m[i + 1] - 2.f * m[i] + m[i - 1]));
            return r;
        };
        const double s = run (true), h = run (false);
        check (s < 1.25 * h, "RATE swept across the 200 Hz-2 kHz stage in 150 steps: roughest moment %.2f x that of the top rate held", s / h);
    }
    {   //  the core is not the LFO's to touch
        double f[2], l[2];
        for (int i = 0; i < 2; ++i) {
            Engine e; e.prepare (SR, 512); steady (e);
            e.setParamValue (p_lfo1_target, 8.f); e.setParamValue (p_lfo1_sync, 17.f); e.setParamValue (p_lfo1_shape, 2.f); e.setParamValue (p_lfo1_amt, i ? 1.f : 0.f);
            e.setParamValue (p_lfo2_target, 13.f); e.setParamValue (p_lfo2_range, 3.f); e.setParamValue (p_lfo2_amt, i ? 1.f : 0.f);
            Audio a = render (e, SR, 4.0, { on (0.0, 33) });
            f[i] = cents (peakFreq (a.mono (), SR, 55.0, (size_t) (0.6 * SR), 131072), 55.0);
            l[i] = db (toneAmp (a.mono (), SR, 55.0, (size_t) (0.6 * SR), (size_t) (3.8 * SR)));
        }
        check (std::fabs (f[1]) < 0.5 && std::fabs (l[1] - l[0]) < 1.5, "PITCH at full on NOTE x2 and UPPER LEVEL at full at 2-10 kHz: the fundamental stays in tune (%.3f cents) and at its level (moves %.2f dB)", f[1], l[1] - l[0]);
    }
}

// ------------------------------------------------------------------ 15. oscillator B on the beat
struct BeatRun { Audio a; std::vector<long long> grid; int lat = 0; };
//  A host by hand: tempo may change, the song may start anywhere, blocks of any size.  'grid' lists the samples where a
//  cycle of 'beats' quarter notes begins.
static BeatRun beatRun (Engine& e, double secs, double bpm0, double bpm1, double changeAt, double startPpq, double beats, int block, double noteAt, int note = 33, bool playing = true)
{
    BeatRun r; r.a.sr = SR;
    const long long N = (long long) (secs * SR);
    r.a.L.assign ((size_t) N, 0.f); r.a.R.assign ((size_t) N, 0.f);
    double ppq = startPpq; long long pos = 0; bool played = false;
    const long long noteS = (long long) (noteAt * SR);
    while (pos < N) {
        const double bpm = (double) pos / SR < changeAt ? bpm0 : bpm1;
        long long n = std::min<long long> (block, N - pos);
        if (! played && noteS >= pos && noteS < pos + n && noteS > pos) n = noteS - pos;
        if (! played && noteS <= pos) { e.noteOn (note, 0.9f); played = true; }
        e.setTransport (bpm, ppq, playing);
        e.process (r.a.L.data () + pos, r.a.R.data () + pos, (int) n);
        for (long long k = 0; k < n; ++k) {
            const double a0 = (ppq + (double) k * bpm / 60.0 / SR) / beats, a1 = (ppq + (double) (k + 1) * bpm / 60.0 / SR) / beats;
            if (std::floor (a1) > std::floor (a0)) r.grid.push_back (pos + k + 1);
        }
        ppq += (double) n * bpm / 60.0 / SR;
        pos += n;
    }
    r.lat = e.latency ();
    return r;
}
static void clickPatch (Engine& e, int beat)
{
    plain (e); e.setParamValue (p_weight, 0.f); e.setParamValue (p_a_level, 0.f);
    e.setParamValue (p_b_wave, 0.f); e.setParamValue (p_b_level, 1.f); e.setParamValue (p_b_beat, (float) beat); e.setParamValue (p_b_shape, 0.f);
}
//  the largest distance, in samples, between a grid line and the steepest moment of the click that belongs to it
static double edgeError (const BeatRun& r, double from, int* count = nullptr)
{
    const auto m = r.a.mono ();
    double worst = 0; int n = 0;
    for (long long g : r.grid) {
        const long long c = g + r.lat;
        if ((double) c / SR < from || c + 200 >= (long long) m.size ()) continue;
        long long best = c - 150; double bv = 0;
        for (long long i = c - 150; i < c + 150; ++i) { const double d = std::fabs (m[(size_t) i + 1] - m[(size_t) i]); if (d > bv) { bv = d; best = i; } }
        if (bv < 0.01) { worst = std::max (worst, 999.0); continue; }
        worst = std::max (worst, std::fabs ((double) (best - c)));
        ++n;
    }
    if (count) *count = n;
    return worst;
}

static void testBeat ()
{
    section ("15. oscillator B on the beat");
    {
        double worst = 0; int total = 0, n = 0;
        for (double bpm : { 97.0, 120.0, 174.3 })
            for (int block : { 64, 333 })
                for (double start : { 0.0, 13.37 })
                    for (double noteAt : { 0.013, 0.231 }) {
                        Engine e; e.prepare (SR, 512); clickPatch (e, 5);
                        BeatRun r = beatRun (e, 3.0, bpm, bpm, 99.0, start, 0.25, block, noteAt);
                        worst = std::max (worst, edgeError (r, noteAt + 0.05, &n)); total += n;
                    }
        check (worst <= 1.0 && total > 300, "1/16 at 97, 120 and 174.3 BPM, blocks of 64 and 333, two song positions, two key times: %d clicks, the worst %.0f sample from its grid line", total, worst);
        {
            Engine e; e.prepare (SR, 512); clickPatch (e, 5);
            BeatRun r = beatRun (e, 5.0, 120.0, 151.0, 2.2, 3.0, 0.25, 256, 0.1);
            const double w = edgeError (r, 0.2, &n);
            check (w <= 1.0 && n > 40, "through a tempo change from 120 to 151 BPM: %d clicks, the worst %.0f sample off", n, w);
        }
        {
            Engine e; e.prepare (SR, 512); clickPatch (e, 11); e.setParamValue (p_b_pitch, 2.f);     // 1/16 T, three times as fast
            BeatRun r = beatRun (e, 3.0, 128.0, 128.0, 99.0, 0.0, 1.0 / 18.0, 256, 0.05);
            const double w = edgeError (r, 0.2, &n);
            check (w <= 1.0 && n > 50, "1/16 triplets with B PITCH +2 (x3): %d clicks, the worst %.0f sample off", n, w);
        }
        {
            Engine e; e.prepare (SR, 512); clickPatch (e, 5);
            BeatRun r = beatRun (e, 3.0, 120.0, 120.0, 99.0, 0.0, 0.25, 256, 0.05, 33, false);
            const double w = edgeError (r, 0.2, &n);
            check (w <= 1.0 && n > 15, "transport stopped: it runs at the host's tempo all the same (%d clicks, %.0f sample off its own grid)", n, w);
        }
        {
            Engine e; e.prepare (SR, 512); clickPatch (e, 5); e.setParamValue (p_b_fine, 25.f);
            BeatRun r = beatRun (e, 3.0, 120.0, 120.0, 99.0, 0.0, 0.25, 256, 0.05);
            const double w = edgeError (r, 0.2, &n);
            check (w > 1.0, "(broken on purpose: B FINE at +25 shifts the click a quarter cycle) the check fails: %.0f samples off", w);
        }
    }
    {   //  nothing under 20 Hz, no DC: a held note on each of the three BEAT sounds, and the worst I could build
        struct Case { const char* name; int presetIx; };
        int ix[3] = { 0, 0, 0 };
        for (int p = 0; p < numPresets (); ++p) { if (! std::strcmp (preset (p).name, "METRONOME")) ix[0] = p; if (! std::strcmp (preset (p).name, "GEIGER")) ix[1] = p; if (! std::strcmp (preset (p).name, "FLATLINE")) ix[2] = p; }
        for (int flags : { 0, (int) Engine::B_NO_GUARD }) {
            double worstSub = -300, worstDc = -300;
            for (int k = 0; k < 4; ++k) {
                Engine e; e.prepare (SR, 512);
                if (k < 3) e.loadPreset (ix[k]);
                else { e.loadPreset (ix[0]); e.setParamValue (p_b_beat, 4.f); e.setParamValue (p_b_shape, 1.f); e.setParamValue (p_dirt, 1.f); e.setParamValue (p_drive_kind, 3.f); e.setParamValue (p_trim, 12.f); e.setParamValue (p_glue, 1.f); }
                e.setBenchFlags (flags);
                BeatRun r = beatRun (e, 9.0, 120.0, 120.0, 99.0, 0.0, 0.25, 256, 0.05);
                const auto m = r.a.mono ();
                const size_t N = 262144;
                const auto sp = spectrum (m, (size_t) (2.0 * SR), N);
                double top = 0, sub = 0;
                for (size_t i = 1; i < sp.size (); ++i) { top = std::max (top, sp[i]); if ((double) i * SR / N < 20.0) sub = std::max (sub, sp[i]); }
                double mean = 0; for (size_t i = (size_t) (2.0 * SR); i < m.size (); ++i) mean += m[i];
                mean /= (double) (m.size () - (size_t) (2.0 * SR));
                worstSub = std::max (worstSub, db (sub / top)); worstDc = std::max (worstDc, db (std::fabs (mean) / peak (m)));
            }
            if (flags == 0) check (worstSub < -60.0 && worstDc < -60.0, "held notes on METRONOME, GEIGER, FLATLINE and a rectified, clipped worst case: strongest component under 20 Hz %.1f dB below the strongest of all; DC %.1f dB below the peak", worstSub, worstDc);
            else            std::printf ("        (without the 25 Hz guard at the output: %.1f dB and %.1f dB)\n", worstSub, worstDc);
            if (flags != 0) check (worstSub > -60.0, "(broken on purpose: no guard) the check fails: %.1f dB", worstSub);
        }
    }
    {   //  the core stays as it is
        double l[2];
        for (int i = 0; i < 2; ++i) {
            Engine e; e.prepare (SR, 512); steady (e);
            e.setParamValue (p_b_beat, 5.f); e.setParamValue (p_b_level, i ? 1.f : 0.f); e.setParamValue (p_res, 0.8f); e.setParamValue (p_dirt, 0.8f);
            BeatRun r = beatRun (e, 5.0, 120.0, 120.0, 99.0, 0.0, 0.25, 256, 0.0);
            l[i] = db (toneAmp (r.a.mono (), SR, 55.0, (size_t) (0.6 * SR), (size_t) (4.8 * SR)));
        }
        check (std::fabs (l[1] - l[0]) < 0.5, "clicks at full level into a ringing filter and DIRT 80 %%: the fundamental moves %.2f dB", l[1] - l[0]);
    }
    {   //  from beat speed into pitch and back: the wheel runs it up without a break, and at rest it is on the grid again
        Engine e; e.prepare (SR, 512); clickPatch (e, 6); e.setParamValue (p_bend_range, 24.f);
        const long long N = (long long) (7.0 * SR);
        Audio a; a.L.assign ((size_t) N, 0.f); a.R.assign ((size_t) N, 0.f);
        std::vector<long long> grid;
        e.noteOn (33, 0.9f);
        double ppq = 0;
        for (long long pos = 0; pos < N; pos += 64) {
            const double t = (double) pos / SR;
            e.pitchBend ((float) (t < 1.0 ? 0.0 : (t < 3.0 ? (t - 1.0) / 2.0 : (t < 4.0 ? 1.0 - (t - 3.0) : 0.0))));
            e.setTransport (120.0, ppq, true);
            e.process (a.L.data () + pos, a.R.data () + pos, 64);
            for (int k = 0; k < 64; ++k) { const double a0 = (ppq + k * 2.0 / SR) / 0.125, a1 = (ppq + (k + 1) * 2.0 / SR) / 0.125; if (std::floor (a1) > std::floor (a0)) grid.push_back (pos + k + 1); }
            ppq += 64 * 2.0 / SR;
        }
        auto clicks = [&] (double t0, double t1) { int c = 0; const float thr = 0.05f; for (size_t i = (size_t) (t0 * SR); i < (size_t) (t1 * SR); ++i) if (std::fabs (a.L[i + 1] - a.L[i]) > thr && std::fabs (a.L[i] - a.L[i - 1]) <= thr) ++c; return c; };
        const int slow = clicks (0.2, 1.0), fastC = clicks (2.8, 3.0);
        BeatRun r; r.a = a; r.a.sr = SR; r.grid = grid; r.lat = e.latency ();
        int n = 0; const double w = edgeError (r, 5.5, &n);
        check (fastC * 4 > slow * 3 && w <= 1.0 && n > 15, "1/32 at 120 BPM (16 a second) bent up two octaves: %d edges in 0.8 s at rest, %d in 0.2 s at the top (64 a second: a tone); 1.5 s after the wheel is let go, %.0f sample off the grid", slow, fastC, w);
    }
}

// ------------------------------------------------------------------ 16. the sounds made before these additions are untouched
static void testGolden ()
{
    section ("16. the 55 earlier factory sounds, sample for sample");
    //  270101.1 writes RESONANCE on THROAT and TUNNEL by new laws: THROAT SINGER, YOI, SURVEILLANCE, HOLLOW CITY and TUNNEL
    //  VISION have converted values (four places) and hashes of their own, each more than 60 dB from the sound before
    //  (test/audit/dump.cpp, same.js)
    static const uint64_t GOLD[55] = { 0xe45db3281f846fb3ull, 0x528616c59978a5bbull, 0x0f052c1b8b643093ull, 0xa9686aa790dbb9adull, 0x3ae542d5f437fad0ull, 0x2f1aab7ea4d61fdaull, 0xfb9c88ecf2b9026bull, 0x15dc464de6d6f035ull, 0x9b670d00bec92d33ull, 0x11a84179a55d00b9ull, 0x49768ebc641f2863ull, 0xdce7a96901aca4d9ull, 0xfecb4151d039187dull, 0x12eed64ba33cac3cull, 0x435413b9e5e78cc1ull, 0xc2d5958d3b705259ull, 0xf94ac72fcfc1c556ull, 0x9eb680edca1ff77dull, 0x2e7d7434dc337327ull, 0x26fe19773d043c09ull, 0xa5289b0a215d11a5ull, 0xc082969c62a0747cull, 0xc222f7d896e37d72ull, 0xce76e81fe29b52d6ull, 0x3ae5f920c5339852ull, 0x79231af7ffe84148ull, 0x75ca9144e2c2797full, 0xbbf201894c2c39c1ull, 0xcb6f6b29fa625479ull, 0xb8458e59436861a1ull, 0x62a0a20d4d2fce15ull, 0xf9b24f8ae4b29777ull, 0x553689b71ac52116ull, 0xccbace538a237931ull, 0x0c095b7173de43dfull, 0xe772fa5aa9b50e1dull, 0x0de7d434c2dc293dull, 0x17e82e2ee5a5ec63ull, 0xdb40a7c4c8f21620ull, 0xb0182cc73d6f8733ull, 0x85c6cef164393876ull, 0xac65eafa279819b5ull, 0xd36329ba733534b5ull, 0xe01642751480e6c1ull, 0x691634c32feee4beull, 0xa415527b4d908a87ull, 0x4cbd465457861ffdull, 0x57ff9109eb0a5e25ull, 0x6825afb8d721d83dull, 0x65395f77483a5525ull, 0xdb7cf1ec210ae4fdull, 0xd123c9434209b66aull, 0xb536b52fb38b8d1dull, 0x8b4e810221c810bdull, 0x27ecb1b1a9a46fa1ull };
    int same = 0; std::string moved;
    for (int p = 0; p < 55; ++p) {
        Engine e; e.prepare (SR, 512); e.loadPreset (p);
        Audio a = render (e, SR, 3.8, phrase ());
        uint64_t hsh = 1469598103934665603ull;
        for (size_t k = 0; k < a.L.size (); ++k) { uint32_t u[2]; std::memcpy (&u[0], &a.L[k], 4); std::memcpy (&u[1], &a.R[k], 4); hsh = (hsh ^ u[0]) * 1099511628211ull; hsh = (hsh ^ u[1]) * 1099511628211ull; }
        if (hsh == GOLD[p]) ++same; else { moved += preset (p).name; moved += " "; std::printf ("        %s is now 0x%016llxull\n", preset (p).name, (unsigned long long) hsh); }
    }
    check (same == 53 && moved == "MAW CHAINS ", "%d of 55 are bit-identical to the engine before audio-rate LFOs and BEAT; changed: %s(their AUX FINE of 4 and 9 cents went with the control)", same, moved.c_str ());
}

int main (int argc, char** argv)
{
    flushDenormals ();
    const bool quick = argc > 1 && std::strcmp (argv[1], "quick") == 0;
    const char* only = (argc > 1 && ! quick) ? argv[1] : nullptr;
    auto want = [&] (const char* n) { return only == nullptr || std::strcmp (only, n) == 0; };
    Timer t;
    if (want ("tuning"))   testTuning ();
    if (want ("alias"))    testAliasing ();
    if (want ("fund"))     testFundamental ();
    if (want ("mono"))     testMono ();
    if (want ("clicks"))   testClicks ();
    if (want ("ring"))     testRingOut ();
    if (want ("idle")) testIdle ();
    if (want ("params") && ! quick) testEveryParam ();
    if (want ("panic"))    testPanicAbsent ();
    if (want ("levels"))   testLevelsAndCost ();
    if (want ("rates"))    testRatesBlocks ();
    if (want ("random") && ! quick) testRandom ();
    if (want ("contract")) testContract ();
    if (want ("fast"))     testFastLfo ();
    if (want ("beat"))     testBeat ();
    if (want ("golden"))   testGolden ();
    std::printf ("\n%d checks, %d failed  (%.0f s)\n%s\n", g_total, g_fail, t.secs (), g_fail == 0 ? "ALL CLEAR" : "FAILURES");
    return g_fail == 0 ? 0 : 1;
}
