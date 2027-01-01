//  sytest - the bench of Syre's engine.  Every number printed is measured here.
#include "harness.h"
#include <chrono>
#include <cstdarg>
#include <cstring>
#include <set>
#include <string>
using namespace th; using namespace sy;

static int nChecks = 0, nFail = 0;
void check (bool ok, const char* fmt, ...)
{
    char b[400]; va_list ap; va_start (ap, fmt); std::vsnprintf (b, sizeof b, fmt, ap); va_end (ap);
    ++nChecks; if (! ok) ++nFail; std::printf ("  %s  %s\n", ok ? "ok  " : "FAIL", b); std::fflush (stdout);
}
static const double SR = 48000;
static Engine* fresh (double sr = SR) { Engine* e = new Engine; e->prepare (sr); return e; }
static long S (double sec, double sr = SR) { return (long) std::lrint (sec * sr); }

//  The phrase used where "a bit of everything" is needed: accents, an overlap (slide), a bend.
static std::vector<Ev> phrase (double sr = SR, double bpm = 130)
{
    std::vector<Ev> ev; const double st = 15.0 / bpm; const int notes[8] = { 33, 33, 45, 33, 36, 33, 40, 31 };
    for (int i = 0; i < 8; ++i) {
        const bool acc = i == 2 || i == 3 || i == 6, slide = i == 4;
        ev.push_back ({ S (i * st, sr), 0, notes[i], acc ? 1.0f : 0.6f });
        ev.push_back ({ S ((i + (slide ? 1.1 : 0.55)) * st, sr), 1, notes[i], 0 });
    }
    ev.push_back ({ S (6.3 * st, sr), 3, 0, 0.5f }); ev.push_back ({ S (7.0 * st, sr), 3, 0, 0.0f });
    return ev;
}

static void filterChecks()
{
    std::printf ("\n== 1. the filter on its own (ticked at 384 kHz)\n");
    const double fs = 384000, kc = DiodeLadder::kCrit();
    std::printf ("        rings at %.4f of the stage frequency; oscillates from k = %.3f\n", DiodeLadder::peakRatio(), kc);
    for (double fc : { 300.0, 1000.0, 3000.0 }) {                 // where it rings, measured with weak noise
        DiodeLadder f; f.prepare (fs); f.set (fc, 0.93 * kc);
        const long n = 1 << 18; std::vector<float> y ((size_t) n); uint32_t r = 7;
        for (long i = 0; i < n + 40000; ++i) { r = r * 1664525u + 1013904223u; const double v = f.tick (0.002 * ((int32_t) r / 2147483648.0)); if (i >= 40000) y[(size_t) (i - 40000)] = (float) v; }
        double best = 0, bv = 0; for (double c = -400; c <= 400; c += 10) { const double q = fc * std::pow (2.0, c / 1200); const double a = tone (y.data(), n, q, fs); if (a > bv) { bv = a; best = q; } }
        check (std::fabs (1200 * std::log2 (best / fc)) < 60, "set to ring at %.0f Hz, it rings at %.0f Hz (%+.0f cents)", fc, best, 1200 * std::log2 (best / fc));
    }
    {   //  without resonance: unity at the bottom, four poles at the top
        auto gain = [&] (double fc, double f) { DiodeLadder d; d.prepare (fs); d.set (fc, 0); const long n = 1 << 17; std::vector<float> y ((size_t) n);
            for (long i = 0; i < n + 60000; ++i) { const double v = d.tick (0.001 * std::sin (2 * PI * f * i / fs)); if (i >= 60000) y[(size_t) (i - 60000)] = (float) v; }
            return db (tone (y.data(), n, f, fs) / 0.001); };
        const double g0 = gain (3000, 10), g8 = gain (500, 4000), g16 = gain (500, 8000);
        check (std::fabs (g0) < 0.3, "no resonance: a 10 Hz tone passes at %+.2f dB", g0);
        check (g8 - g16 > 20 && g8 - g16 < 25, "far above the cutoff it falls by %.1f dB per octave (four poles)", g8 - g16);
    }
    for (double fc : { 150.0, 400.0, 1500.0, 6000.0 }) {                         // beyond the limit it is a note, in tune, and bounded
        DiodeLadder d; d.prepare (fs); d.set (fc, 1.25 * DiodeLadder::kSing (fc), 1.0); const long n = 1 << 18; std::vector<float> y ((size_t) n); double pk = 0;
        for (long i = 0; i < n + 200000; ++i) { const double v = d.tick (i < 50 ? 0.01 : 0.0); if (i >= 200000) { y[(size_t) (i - 200000)] = (float) v; pk = std::max (pk, std::fabs (v)); } }
        const double f = peakNear (y.data(), n, fc, fs, 200);
        check (pk > 0.01 && pk < 2.0 && std::fabs (1200 * std::log2 (f / fc)) < 40, "past the limit at %.0f Hz it sings alone at %.0f Hz (%+.0f cents), peak %.2f", fc, f, 1200 * std::log2 (f / fc), pk);
    }
}

static double noteFreq (int n) { return 440.0 * std::pow (2.0, (n - 69) / 12.0); }

static void tuningChecks()
{
    std::printf ("\n== 2. tuning, sample rates, block sizes\n");
    double worst = 0;
    for (int note : { 24, 33, 45, 57, 69 }) {
        Engine* e = fresh(); e->setParamValue (p_cutoff, 1); e->setParamValue (p_reso, 0); e->setParamValue (p_envmod, 0);
        auto y = render (*e, { { 0, 0, note, 0.6f } }, S (1.6)); delete e;
        const double f = peakNear (y.data() + S (0.3), S (1.2), noteFreq (note), SR, 60);
        worst = std::max (worst, std::fabs (1200 * std::log2 (f / noteFreq (note))));
    }
    check (worst < 1.5, "C1 to A4 in tune: worst %.2f cents", worst);
    double lv[3], ct[3]; int k = 0;
    for (double sr : { 44100.0, 48000.0, 96000.0 }) {
        Engine* e = fresh (sr); auto y = render (*e, phrase (sr), S (1.2, sr), 64, 130); lv[k] = db (rms (y));
        Engine* t = fresh (sr); t->setParamValue (p_cutoff, 1); t->setParamValue (p_reso, 0); t->setParamValue (p_envmod, 0);
        auto z = render (*t, { { 0, 0, 45, 0.6f } }, S (1.4, sr)); ct[k] = 1200 * std::log2 (peakNear (z.data() + S (0.3, sr), S (1.0, sr), 110.0, sr, 60) / 110.0);
        delete e; delete t; ++k;
    }
    check (std::fabs (lv[0] - lv[1]) < 0.5 && std::fabs (lv[2] - lv[1]) < 0.5, "the phrase at 44.1 / 48 / 96 kHz: %.2f %.2f %.2f dB", lv[0], lv[1], lv[2]);
    check (std::fabs (ct[0]) < 2 && std::fabs (ct[1]) < 2 && std::fabs (ct[2]) < 2, "A2 at each rate: %+.2f %+.2f %+.2f cents", ct[0], ct[1], ct[2]);
    std::vector<float> ref; bool same = true;
    for (int bs : { 64, 1, 7, 333, 1024 }) { Engine* e = fresh(); auto y = render (*e, phrase(), S (1.2), bs, 130); delete e; if (ref.empty()) ref = y; else same = same && std::memcmp (ref.data(), y.data(), ref.size() * 4) == 0; }
    check (same, "blocks of 1, 7, 64, 333 and 1024 samples give the same output, bit for bit");
    { Engine* e = fresh(); check (e->latency() == 16, "reported latency %d samples", e->latency());
      auto y = render (*e, { { 0, 0, 45, 1.0f } }, 400); long first = -1; for (long i = 0; i < 400; ++i) if (std::fabs (y[(size_t) i]) > 1e-4) { first = i; break; }
      check (first >= 14 && first <= 30, "the sound arrives %ld samples after the key", first); delete e; }
}

static void behaviourChecks()
{
    std::printf ("\n== 3. the behaviours of the plain instrument\n");
    const double st = 15.0 / 130;
    auto peaks = [&] (int brk, bool accented, std::vector<double>& p, double& restC) {
        Engine::benchBreak = brk; Engine* e = fresh(); e->setParamValue (p_reso, 0.8f);
        std::vector<Ev> ev; for (int i = 0; i < 5; ++i) { ev.push_back ({ S (i * st), 0, 33, accented ? 1.f : 0.6f }); ev.push_back ({ S ((i + 0.5) * st), 1, 33, 0 }); }
        ev.push_back ({ S (5 * st + 2.5), 0, 33, accented ? 1.f : 0.6f });
        p.assign (6, 0.0); restC = 0; double sum0 = 0; long n0 = 0;
        render (*e, ev, S (5 * st + 3.2), 16, 130, [&] (long pos, Engine& en) { const double c = en.meter().cutoffHz; if (pos < S (0.1) && c > 0) { sum0 += std::log2 (c); ++n0; } if (pos < S (5 * st)) { int i = (int) (pos / S (st)); p[(size_t) i] = std::max (p[(size_t) i], c); }
            else if (pos > S (5 * st + 2.5)) p[5] = std::max (p[5], c); else if (pos > S (5 * st + 2.3)) restC = c; });
        delete e; Engine::benchBreak = 0; restC = std::pow (2.0, sum0 / n0); };
    std::vector<double> a, nrm, br; double rest, r2, r3;
    peaks (0, true, a, rest); peaks (0, false, nrm, r2); peaks (1, true, br, r3);
    check (a[1] > a[0] * 1.04 && a[2] > a[1] * 1.01 && a[3] >= a[2], "accents in a row push the filter higher each time: peaks %.0f, %.0f, %.0f, %.0f, %.0f Hz", a[0], a[1], a[2], a[3], a[4]);
    check (std::fabs (a[5] / a[0] - 1) < 0.02, "after a pause it has fallen back: a single accent peaks at %.0f Hz again (first was %.0f)", a[5], a[0]);
    check (rest > r2 * 1.1, "an accented note holds the filter further open than a normal one: on average %.0f against %.0f Hz over its first 100 ms", rest, r2);
    check (std::fabs (nrm[3] / nrm[0] - 1) < 0.03, "normal notes do not build up: %.0f then %.0f Hz", nrm[0], nrm[3]);
    check (! (br[1] > br[0] * 1.04), "(broken on purpose: the charge forgets between notes) the build-up check fails: %.0f, %.0f Hz", br[0], br[1]);

    auto slideT = [&] (int interval, double ms) { Engine* e = fresh(); e->setParamValue (p_slidet, (float) ms); double t63 = -1;
        render (*e, { { 0, 0, 36, 0.6f }, { S (0.3), 0, 36 + interval, 0.6f } }, S (1.3), 8, 120, [&] (long pos, Engine& en) { if (t63 < 0 && pos > S (0.3) && en.meter().pitch >= 36 + interval * 0.632) t63 = (pos - S (0.3)) / SR; });
        delete e; return t63 * 1000; };
    const double s2 = slideT (2, 60), s12 = slideT (12, 60), s12b = slideT (12, 200);
    check (std::fabs (s2 - 60) < 4 && std::fabs (s12 - 60) < 4, "a slide takes the same time whatever the interval: %.1f ms for 2 semitones, %.1f ms for 12 (set to 60)", s2, s12);
    check (std::fabs (s12b - 200) < 10, "SLIDE TIME 200 ms gives %.1f ms", s12b);
    { Engine* e = fresh(); double env2 = 0; render (*e, { { 0, 0, 36, 0.6f }, { S (0.3), 0, 43, 0.6f } }, S (0.4), 8, 120, [&] (long pos, Engine& en) { if (pos == S (0.3) + 480) env2 = en.meter().env; });
      Engine* d = fresh(); double env3 = 0; render (*d, { { 0, 0, 36, 0.6f }, { S (0.29), 1, 36, 0 }, { S (0.3), 0, 43, 0.6f } }, S (0.4), 8, 120, [&] (long pos, Engine& en) { if (pos == S (0.3) + 480) env3 = en.meter().env; });
      check (env2 < 0.6 && env3 > 0.8, "a slid note gets no new sweep (envelope %.2f), a detached one does (%.2f)", env2, env3); delete e; delete d; }

    auto fund = [&] (float reso) { Engine* e = fresh(); e->setParamValue (p_reso, reso); e->setParamValue (p_envmod, 0); e->setParamValue (p_cutoff, 0.6f);
        auto y = render (*e, { { 0, 0, 33, 0.6f } }, S (1.0)); delete e; return db (tone (y.data() + S (0.2), S (0.6), 55.0, SR)); };
    const double f0 = fund (0), f1 = fund (1);
    check (f0 - f1 > 1.0 && f0 - f1 < 12.0, "resonance thins the bass, but does not remove it: the 55 Hz fundamental falls %.1f dB from none to full", f0 - f1);

    { Engine* e = fresh(); e->setParamValue (p_notelen, 2); auto y = render (*e, { { 0, 0, 36, 0.6f }, { S (0.5), 1, 36, 0 } }, S (0.6), 64, 120);
      const double on = rms (y, S (0.03), S (0.05)), off = rms (y, S (0.09), S (0.12));
      check (on > 0.02 && off < on * 0.01, "NOTE LENGTH 50 %% at 120: a held key sounds for half a sixteenth (62 ms), then is silent (%.4f, then %.6f)", on, off); delete e; }
    { Engine* e = fresh(); auto y = render (*e, { { 0, 0, M_ACCENT, 1.f }, { 0, 0, 36, 0.5f }, { S (0.2), 1, 36, 0 }, { S (0.2), 1, M_ACCENT, 0 } }, S (0.3));
      Engine* d = fresh(); auto z = render (*d, { { 0, 0, 36, 0.5f }, { 0, 0, M_ACCENT, 1.f }, { S (0.2), 1, 36, 0 } }, S (0.3));
      Engine* p = fresh(); auto q = render (*p, { { 0, 0, 36, 0.5f }, { S (0.2), 1, 36, 0 } }, S (0.3));
      check (rms (y) > rms (q) * 1.2 && std::memcmp (y.data(), z.data(), y.size() * 4) == 0, "the ACCENT key marks a soft note, in either order at the same instant (%.3f against %.3f plain); the key itself makes no sound", rms (y), rms (q));
      delete e; delete d; delete p; }
    { Engine* e = fresh(); double pitchLate = 0; bool gateMid = false;
      render (*e, { { 0, 0, M_SLIDE, 1.f }, { 0, 0, 36, 0.6f }, { S (0.05), 1, M_SLIDE, 0 }, { S (0.10), 1, 36, 0 }, { S (0.125), 0, 48, 0.6f }, { S (0.2), 1, 48, 0 } }, S (0.3), 8, 120,
              [&] (long pos, Engine& en) { if (pos == S (0.115)) gateMid = en.meter().gate; if (pos == S (0.135)) pitchLate = en.meter().pitch; });
      check (gateMid && pitchLate > 36.5 && pitchLate < 47.5, "the SLIDE key holds its note into the next and glides there (still sounding in the gap; pitch %.1f on the way)", pitchLate); delete e; }
}

static void cleanChecks()
{
    std::printf ("\n== 4. clicks, tails, silence\n");
    auto rough = [&] (int brk) { Engine::benchBreak = brk; Engine* e = fresh(); e->setParamValue (p_soft, 0.5f); e->setParamValue (p_cutoff, 0.1f); e->setParamValue (p_envmod, 0.1f); e->setParamValue (p_reso, 0.2f);
        std::vector<Ev> ev; for (int i = 0; i < 24; ++i) { ev.push_back ({ S (i * 0.09), 0, 31 + (i * 5) % 9, 0.6f }); ev.push_back ({ S (i * 0.09 + (i % 3 == 0 ? 0.10 : 0.05)), 1, 31 + (i * 5) % 9, 0 }); }
        auto y = render (*e, ev, S (2.4)); delete e; Engine::benchBreak = 0;
        double hf = 0; for (size_t i = 2; i < y.size(); ++i) hf = std::max (hf, (double) std::fabs (y[i] - 2 * y[i - 1] + y[i - 2])); return hf; };
    const double r0 = rough (0), r2 = rough (2);
    check (r0 < 0.02, "24 dark notes, detached, repeated and overlapping: the sharpest corner in the sound is %.4f", r0);
    check (r2 > r0 * 3, "(broken on purpose: no soft start) the same measure reads %.4f", r2);
    { Engine* e = fresh(); std::vector<float> a (512), b (512); e->process (a.data(), b.data(), 512); double pk = 0; for (float x : a) pk = std::max (pk, (double) std::fabs (x));
      check (pk == 0, "a fresh instance is exactly silent"); delete e; }
    for (float beyond : { 0.f, 1.f }) { Engine* e = fresh(); e->setParamValue (p_beyond, beyond); e->setParamValue (p_reso, 1);
      auto y = render (*e, { { 0, 0, 40, 1.f }, { S (0.5), 1, 40, 0 } }, S (2.0)); double pk = 0, tail = 0; for (long i = 0; i < S (0.5); ++i) pk = std::max (pk, (double) std::fabs (y[(size_t) i]));
      for (long i = S (1.2); i < S (2.0); ++i) tail = std::max (tail, (double) std::fabs (y[(size_t) i]));
      check (pk > 0.05 && pk <= 1.0 && tail == 0, "BEYOND %.0f %%: sounded (peak %.2f), and is exactly silent 0.7 s after the key", beyond * 100, pk); delete e; }
    { Engine* e = fresh(); auto y = render (*e, { { 0, 5, 1, 0 }, { 10, 0, 40, 0.6f }, { S (0.1), 1, 40, 0 }, { S (0.3), 4, 0, 0 }, { S (0.5), 0, 43, 0.6f }, { S (0.6), 1, 43, 0 } }, S (1.6));
      check (rms (y, S (0.2), S (0.3)) > 0.01 && rms (y, S (1.3), S (1.6)) == 0, "the pedal holds a note; ALL OFF ends it and lets go of the pedal (the next note ends with its key)"); delete e; }
}

static void aliasCheck()
{
    std::printf ("\n== 5. aliasing on steady notes (strongest component that is not a harmonic, below 20 kHz, against the strongest harmonic)\n");
    for (int c = 0; c < 3; ++c) {
        Engine* e = fresh(); const int note = c == 2 ? 60 : 84; const double f0 = noteFreq (note);
        e->setParamValue (p_wave, c == 0 ? 0.f : 1.f); e->setParamValue (p_cutoff, 1); e->setParamValue (p_envmod, 1); e->setParamValue (p_reso, c == 2 ? 1.f : 0.3f);
        e->setParamValue (p_decay, 2000); Engine::benchBreak = 4;
        const size_t N = 1 << 16; auto y = render (*e, { { 0, 0, note, 1.f } }, S (0.2) + (long) N); delete e; Engine::benchBreak = 0;
        std::vector<std::complex<double>> a (N); for (size_t i = 0; i < N; ++i) { const double w = 0.35875 - 0.48829 * std::cos (2 * PI * i / N) + 0.14128 * std::cos (4 * PI * i / N) - 0.01168 * std::cos (6 * PI * i / N); a[i] = y[(size_t) S (0.2) + i] * w; }
        fft (a); const double f = peakNear (y.data() + S (0.2), 16384, f0, SR, 30); double har = 0, other = 0, at = 0;
        for (size_t b = 8; b < N / 2; ++b) { const double hz = b * SR / N; if (hz > 20000) break; const double mag = std::abs (a[b]), q = hz / f, d = std::fabs (q - std::round (q)) * f * N / SR;
            if (d <= 8) har = std::max (har, mag); else if (mag > other) { other = mag; at = hz; } }
        check (db (other / har) < -60, "%s: %.1f dB (at %.0f Hz)", c == 0 ? "saw, C6, open" : c == 1 ? "square, C6, open" : "square, C4, full resonance", db (other / har), at);
    }
}

static void controlChecks()
{
    std::printf ("\n== 6. every control makes a difference (lowest against highest setting, on the phrase)\n");
    double least = 0; std::string which; int nHost = 0; std::set<std::string> ids; bool tableOk = true;
    for (int i = 0; i < NUM_PARAMS; ++i) {
        const Spec& s = spec (i); if (s.flags & F_STAGE) ++nHost; tableOk = tableOk && ids.insert (s.id).second && s.hint && std::strlen (s.hint) > 10 && s.def >= s.lo && s.def <= s.hi && ! formatValue (i, s.def).empty();
        if (i == p_morph) continue;                  // (the wrapper's: syhost)
        std::vector<float> y[2];
        for (int h = 0; h < 2; ++h) { Engine* e = fresh(); if (i == p_accdecay || i == p_accent) e->setParamValue (p_decay, 317.f);
            //  a busy setting, so that every control has something to act on
            for (int q : { p_la_amt, p_ls_amt, p_lo_amt, p_lp_amt, p_ld_amt, p_lf_amt, p_lx_amt }) e->setParamValue (q, 0.8f);
            e->setParamValue (p_engine, 5); e->setParamValue (p_room, 0.3f); e->setParamValue (p_reply, 0.6f); e->setParamValue (p_grudge, 0.6f); e->setParamValue (p_after, 0.6f); e->setParamValue (p_carry, 0.5f); e->setParamValue (p_drain, 0.1f);
            float val = h ? s.hi : s.lo; if (i == p_accvel) val = h ? 128.f : 1.f; if (i == p_volume) val = h ? 0.f : -12.f; if (i == p_restart) val = h ? 2.f : 0.f;
            e->setParamValue (i, val); std::vector<Ev> ev; for (int k = 0; k < 3; ++k) for (auto x : phrase()) { x.at += S (k * 8 * 15.0 / 130); ev.push_back (x); }
            std::vector<float> rr; y[h] = render (*e, ev, S (3.4), 64, 130, nullptr, &rr); for (size_t k = 0; k < rr.size(); ++k) y[h].push_back (rr[k]); delete e; }
        std::vector<float> d (y[0].size()); for (size_t k = 0; k < d.size(); ++k) d[k] = y[0][k] - y[1][k];
        const double rel = db (rms (d) / std::max (rms (y[0]), rms (y[1])));
        if (which.empty() || rel < least) { least = rel; which = s.name; }
    }
    check (least > -36, "all %d controls change the phrase by more than -30 dB of its level (the least: %s, %.1f dB)", NUM_PARAMS, which.c_str(), least);
    check (tableOk && nHost <= 55, "the table: %d parameters, ids unique, hints, defaults in range; %d offered to the host", NUM_PARAMS, nHost);
}

void extrasChecks();
void soundsChecks();
void auditChecks();
void sameChecks();
void check (bool ok, const char* fmt, ...);
static void costCheck()
{
    std::printf ("\n== 7. cost\n");
    double best = 1e9;
    for (int r = 0; r < 3; ++r) { Engine* e = fresh(); std::vector<Ev> ev; for (int k = 0; k < 8; ++k) for (auto x : phrase()) { x.at += S (k * 8 * 15.0 / 130); ev.push_back (x); }
        const auto t0 = std::chrono::steady_clock::now(); render (*e, ev, S (8.0), 256, 130); best = std::min (best, std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / 8.0); delete e; }
    check (best < 0.08, "the phrase costs %.1f %% of one core at 48 kHz", best * 100);
}

int main (int argc, char** argv)
{
    const std::string only = argc > 1 ? argv[1] : "";
    auto want = [&] (const char* n) { return only.empty() || only == n; };
    if (want ("filter")) filterChecks();
    if (want ("tuning")) tuningChecks();
    if (want ("behaviour")) behaviourChecks();
    if (want ("clean")) cleanChecks();
    if (want ("alias")) aliasCheck();
    if (want ("controls")) controlChecks();
    if (want ("cost")) costCheck();
    if (want ("extras")) extrasChecks();
    if (want ("sounds")) soundsChecks();
    if (want ("audit")) auditChecks();
    if (want ("same")) sameChecks();
    std::printf ("\n%d checks, %d failed\n%s\n", nChecks, nFail, nFail ? "FAILURES" : "ALL CLEAR");
    return nFail ? 1 : 0;
}
