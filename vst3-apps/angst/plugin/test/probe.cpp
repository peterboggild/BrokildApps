/*  anprobe - looks inside; asserts nothing.

      anprobe spec                         the parameter table
      anprobe patch out.wav id=v id=v ...  the default sound with changes (real units), the standard phrase
      anprobe wav <preset> out.wav         one factory sound, the standard phrase
      anprobe stats [dir]                  every factory sound: level, crest, bands, mono, onset, cost (+ wavs into dir)
      anprobe level <PresetTrims.inc>      match the factory sounds' loudness and write the trims
*/
#include "harness.h"
#include <cstdlib>

using namespace h;
static const double SR = 48000.0;
static const double TARGET_DB = anl::TARGET_DB;

static std::vector<Ev> phrase ()
{
    return { on (0.00, 33), off (0.40, 33), on (0.50, 33), off (0.68, 33), on (0.75, 36), off (0.93, 36),
             on (1.00, 31), off (1.60, 31), on (1.75, 45), off (1.93, 45), on (2.00, 33), off (3.00, 33) };
}
static const double PHRASE_SECS = 3.8;

struct Stats { double loud, pk, crest, band[5], monoLoss, onsetMs, cost, fund; std::vector<double> feat; };

static Stats analyse (const Audio& a, double cost)
{
    Stats s{};
    const auto m = a.mono ();
    s.loud = anl::db (anl::loudness (m, a.sr));
    s.pk = db (std::max (peak (a.L), peak (a.R)));
    s.crest = s.pk - db (rms (m, 0, (size_t) (3.1 * a.sr)));
    //  bands where the sound is loudest (a pluck is over long before the phrase's long note has settled)
    const size_t N = 16384;
    size_t st = 0;
    {
        const size_t win = (size_t) (0.2 * a.sr); double sum = 0, best = -1;
        for (size_t i = 0; i < m.size (); ++i) {
            sum += (double) m[i] * m[i];
            if (i >= win) sum -= (double) m[i - win] * m[i - win];
            if (i >= win && sum > best) { best = sum; st = i - win; }
        }
        st = st > (N - win) / 2 ? st - (N - win) / 2 : 0;
    }
    const auto sp = spectrum (m, st, N);
    const double edges[6] = { 20, 80, 300, 1000, 4000, 20000 };
    double tot = 0.0;
    for (int i = 0; i < 5; ++i) { s.band[i] = bandRms (sp, a.sr, N, edges[i], edges[i + 1]); tot += s.band[i] * s.band[i]; }
    tot = std::sqrt (tot);
    for (int i = 0; i < 5; ++i) s.band[i] = db (s.band[i] / std::max (tot, 1e-12));
    s.fund = db (toneAmp (m, a.sr, noteHz (33), (size_t) (2.15 * a.sr), (size_t) (2.85 * a.sr)));
    //  mono: the sum against the two sides
    double pm = 0, ps = 0;
    for (size_t i = 0; i < m.size(); ++i) { pm += (double) m[i] * m[i]; ps += 0.5 * ((double) a.L[i] * a.L[i] + (double) a.R[i] * a.R[i]); }
    s.monoLoss = 10.0 * std::log10 (std::max (pm, 1e-20) / std::max (ps, 1e-20));
    //  onset: from the first sample that moves to half the first note's peak
    {
        size_t first = 0; while (first < m.size() && std::fabs (m[first]) < 1e-4f) ++first;
        const double pk1 = peak (m, first, first + (size_t) (0.1 * a.sr));
        size_t i = first; while (i < m.size() && std::fabs (m[i]) < 0.5 * pk1) ++i;
        s.onsetMs = (double) (i - first) / a.sr * 1000.0;
    }
    s.cost = cost;
    //  a fingerprint for telling sounds apart: third-octave-ish levels of the long note, and of the first 60 ms
    for (int pass = 0; pass < 2; ++pass) {
        const size_t N2 = pass == 0 ? 16384 : 4096, st2 = pass == 0 ? st : (size_t) (0.003 * a.sr);
        const auto sp2 = spectrum (m, st2, N2);
        double tot2 = bandRms (sp2, a.sr, N2, 20, 20000);
        for (int b = 0; b < 16; ++b) {
            const double lo = 40.0 * std::pow (2.0, b * 0.55), hi = lo * std::pow (2.0, 0.55);
            s.feat.push_back (std::max (-60.0, db (bandRms (sp2, a.sr, N2, lo, hi) / std::max (tot2, 1e-12))));
        }
    }
    return s;
}

static Audio renderPreset (int i, double* cost = nullptr, float trimOverride = 1e9f)
{
    an::Engine e;
    e.prepare (SR, 512);
    e.loadPreset (i);
    if (trimOverride < 1e8f) e.setParamValue (an::p_trim, trimOverride);
    Timer t;
    Audio a = render (e, SR, PHRASE_SECS, phrase ());
    if (cost) *cost = t.secs () / PHRASE_SECS * 100.0;
    return a;
}

static int findPreset (const char* s)
{
    char* end = nullptr;
    long k = std::strtol (s, &end, 10);
    if (end && *end == 0) return (int) k;
    for (int i = 0; i < an::numPresets (); ++i) if (std::strcmp (an::preset (i).name, s) == 0) return i;
    return 0;
}

int main (int argc, char** argv)
{
    flushDenormals ();
    const std::string cmd = argc > 1 ? argv[1] : "spec";

    if (cmd == "spec") {
        int stage = 0;
        for (int i = 0; i < an::NUM_PARAMS; ++i) {
            const an::Spec& s = an::SPECS[i];
            char buf[64]; an::formatValue (i, s.def, buf, 64);
            std::printf ("%3d %-16s %-22s %-8s %10.4g %10.4g  def %-12s %s\n", i, s.id, s.name, s.group, s.lo, s.hi, buf, (s.flags & an::F_STAGE) ? "STAGE" : "");
            if (s.flags & an::F_STAGE) ++stage;
        }
        std::printf ("%d parameters, %d offered to the host first, %d factory sounds\n", an::NUM_PARAMS, stage, an::numPresets ());
        return 0;
    }
    if (cmd == "patch" && argc >= 3) {
        an::Engine e; e.prepare (SR, 512); e.loadPreset (0);
        e.setParamValue (an::p_trim, 0.f);
        std::vector<Ev> ev = phrase ();
        for (int i = 3; i < argc; ++i) {
            std::string kv = argv[i];
            const size_t eq = kv.find ('=');
            if (eq == std::string::npos) continue;
            const std::string key = kv.substr (0, eq);
            if (key == "preset") { e.loadPreset (findPreset (kv.substr (eq + 1).c_str ())); continue; }
            const int p = an::findParam (key.c_str ());
            if (p < 0) { std::printf ("unknown parameter %s\n", kv.c_str ()); return 1; }
            e.setParamValue (p, (float) std::atof (kv.substr (eq + 1).c_str ()));
        }
        Timer t;
        Audio a = render (e, SR, PHRASE_SECS, ev);
        const double cost = t.secs () / PHRASE_SECS * 100.0;
        writeWav (argv[2], a);
        Stats s = analyse (a, cost);
        std::printf ("loud %.1f dB  peak %.1f  crest %.1f  fund %.1f | sub %.1f low %.1f mid %.1f himid %.1f top %.1f | mono %.2f dB  onset %.2f ms  cost %.1f %%\n",
                     s.loud, s.pk, s.crest, s.fund, s.band[0], s.band[1], s.band[2], s.band[3], s.band[4], s.monoLoss, s.onsetMs, s.cost);
        return 0;
    }
    if (cmd == "wav" && argc >= 4) {
        Audio a = renderPreset (findPreset (argv[2]));
        writeWav (argv[3], a);
        return 0;
    }
    if (cmd == "stats") {
        std::vector<Stats> all;
        std::printf ("%-3s %-22s %-10s  loud  peak crest  fund |  sub   low   mid himid   top | mono  onset  cost\n", "#", "name", "group");
        for (int i = 0; i < an::numPresets (); ++i) {
            double cost = 0;
            Audio a = renderPreset (i, &cost);
            if (argc > 2) { char path[512]; std::snprintf (path, 512, "%s/%02d.wav", argv[2], i); writeWav (path, a); }
            Stats s = analyse (a, cost);
            all.push_back (s);
            std::printf ("%-3d %-22s %-10s %5.1f %5.1f %5.1f %5.1f | %5.1f %5.1f %5.1f %5.1f %5.1f | %4.1f %6.2f %5.1f\n", i, an::preset (i).name, an::preset (i).group,
                         s.loud, s.pk, s.crest, s.fund, s.band[0], s.band[1], s.band[2], s.band[3], s.band[4], s.monoLoss, s.onsetMs, s.cost);
        }
        //  who sounds like whom
        std::printf ("\nnearest neighbours (rms difference of the fingerprints, dB):\n");
        for (size_t i = 0; i < all.size (); ++i) {
            double best = 1e9; size_t bj = i;
            for (size_t j = 0; j < all.size (); ++j) if (j != i) {
                double d = 0; for (size_t k = 0; k < all[i].feat.size (); ++k) { const double x = all[i].feat[k] - all[j].feat[k]; d += x * x; }
                d = std::sqrt (d / (double) all[i].feat.size ());
                if (d < best) { best = d; bj = j; }
            }
            std::printf ("  %-22s <-> %-22s %5.1f%s\n", an::preset ((int) i).name, an::preset ((int) bj).name, best, best < 4.0 ? "   CLOSE" : "");
        }
        return 0;
    }
    if (cmd == "level" && argc >= 3) {
        const int n = an::numPresets ();
        std::vector<float> trim ((size_t) n, 0.f);
        for (int pass = 0; pass < 8; ++pass) {
            double worst = 0;
            for (int i = 0; i < n; ++i) {
                Audio a = renderPreset (i, nullptr, trim[(size_t) i]);
                const double l = anl::db (anl::loudness (a.mono (), SR));
                const double err = TARGET_DB - l;
                worst = std::max (worst, std::fabs (err));
                trim[(size_t) i] = std::max (-24.f, std::min (12.f, trim[(size_t) i] + (float) err * (pass < 2 ? 1.f : 1.4f)));
            }
            std::printf ("pass %d: worst error %.2f dB\n", pass, worst);
            if (worst < 0.15) break;
        }
        FILE* f = std::fopen (argv[2], "w");
        if (! f) { std::printf ("cannot write %s\n", argv[2]); return 1; }
        std::fprintf (f, "// written by: anprobe level   (do not edit by hand)\nstatic const float PRESET_TRIMS[] = {");
        for (int i = 0; i < n; ++i) std::fprintf (f, "%s%s%.2ff", i ? "," : "", (i % 8) ? " " : "\n    ", trim[(size_t) i]);
        std::fprintf (f, "\n};\n");
        std::fclose (f);
        return 0;
    }
    if (cmd == "hash") {       // a fingerprint of every factory sound's samples: to prove a change left the old ones alone
        const int n = argc > 2 ? std::atoi (argv[2]) : an::numPresets ();
        for (int i = 0; i < n; ++i) {
            Audio a = renderPreset (i);
            uint64_t h = 1469598103934665603ull;
            for (size_t k = 0; k < a.L.size (); ++k) {
                uint32_t u[2]; std::memcpy (&u[0], &a.L[k], 4); std::memcpy (&u[1], &a.R[k], 4);
                h = (h ^ u[0]) * 1099511628211ull; h = (h ^ u[1]) * 1099511628211ull;
            }
            std::printf ("0x%016llxull, // %s\n", (unsigned long long) h, an::preset (i).name);
        }
        return 0;
    }
    std::printf ("see the top of probe.cpp\n");
    return 1;
}
