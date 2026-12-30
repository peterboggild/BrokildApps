// LEGION review 2026-12-30 - PROTOTYPES against the shipped engine.
//
//   legionproto <section>     ident | floor | calib | env | envfull | vib | unvoiced | human | render <dir>
//
// The prototype engine is a copy of the shipped one in namespace proto with
// switches (proto/proto_opt.h). Nothing here touches the shipped engine.

#include "../../engine/legion_harmonizer.h"
#include "proto/proto_harmonizer.h"
#include "sections.h"

#include <chrono>
#include <cstring>

using namespace rv;

namespace
{

const ShiftFn shipFn  = makeFn<legion::Harmonizer, legion::Params>();
const ShiftFn protoFn = makeFn<proto::Harmonizer, proto::Params>();

void resetOpt() { proto::opt() = proto::Opt(); caseHook() = nullptr; }

void useOracle()
{
    proto::opt().envMode = 3;
    caseHook() = [] (const Vowel& v)
    {
        const Vowel vv = v;
        proto::opt().oracle = [vv] (float hz) -> float
        { return (float) (tractMag (vv, 1.0, hz, 48000.0) / std::max (50.0, (double) hz)); };
    };
}

// ---------------------------------------------------------------------------
void secIdent (double fs)
{
    std::printf ("\n== PROTOTYPE WITH EVERY SWITCH OFF vs SHIPPED ==\n");
    resetOpt();
    const int n = (int) (2.0 * fs);
    std::vector<float> in, a, b;
    SingOpts o; o.breath = 0.03;
    sing (in, vibF0 (n, fs, 200, 5.5, 40), fs, vowelA(), o);
    for (double st : { 7.0, -12.0 })
    {
        Shift s; s.semis = st; s.formant = 2; s.humanize = 0.7;
        shipFn (in, s, fs, a); protoFn (in, s, fs, b);
        double mx = 0; for (int i = 0; i < n; ++i) mx = std::max (mx, (double) std::abs (a[(size_t) i] - b[(size_t) i]));
        std::printf ("  %+3.0f st: largest sample difference %.3g (%s)\n", st, mx, mx == 0.0 ? "identical" : "DIFFERENT");
    }
}

// what ANY estimator could know: the tract sampled exactly at the harmonics,
// joined by straight lines in dB, read at the new harmonic positions
void secFloor (double fs)
{
    std::printf ("\n== THE SAMPLING LIMIT: exact harmonic levels, straight lines in dB between them ==\n");
    std::printf ("  (no window, no noise, no estimator: what is knowable from one frame)\n");
    for (int vi = 0; vi < 2; ++vi)
    {
        const Vowel v = vi == 0 ? vowelA() : vowelI();
        for (double f0 : { 90.0, 130.0, 180.0, 260.0, 370.0, 520.0, 740.0 })
        {
            std::printf ("  %c %4.0f Hz:", vi == 0 ? 'a' : 'i', f0);
            for (double st : { 7.0, 12.0, -5.0, -12.0 })
            {
                const double p = std::pow (2.0, st / 12.0);
                auto envTrue = [&] (double f) { return 20 * std::log10 (tractMag (v, 1.0, f, fs) / f); };
                auto envEst = [&] (double f)
                {
                    const double h = f / f0;
                    const int K = (int) (0.45 * fs / f0);
                    if (h <= 1) return envTrue (f0);
                    if (h >= K) return envTrue (K * f0);
                    const int j = (int) h; const double t = h - j;
                    return (1 - t) * envTrue (j * f0) + t * envTrue ((j + 1) * f0);
                };
                std::vector<double> d; double mx = -1e9;
                for (int k = 1; k * f0 * p < 5000; ++k) mx = std::max (mx, envTrue (k * f0 * p) + 20 * std::log10 (k * f0 * p) - 20 * std::log10 ((double) k));
                double sum = 0;
                for (int k = 1; k * f0 * p < 5000; ++k)
                {
                    const double f = k * f0 * p;
                    const double lvl = envTrue (f) + 20 * std::log10 (f) - 20 * std::log10 ((double) k);
                    if (lvl < mx - 40) continue;
                    d.push_back (envEst (f) - envTrue (f)); sum += d.back();
                }
                const double mean = sum / d.size();
                double e = 0; for (double x : d) e += (x - mean) * (x - mean);
                std::printf ("  %+3.0f st %5.2f dB", st, std::sqrt (e / d.size()));
            }
            std::printf ("\n");
        }
    }
}

// what the cepstral peak reads on voiced and unvoiced material
void secCalib (double fs)
{
    std::printf ("\n== VOICING: the shipped measure and the raw cepstral peak ==\n");
    resetOpt();
    auto run = [&] (const char* name, const std::vector<float>& x, int N)
    {
        legion::Fft fft; fft.prepare (4096);
        proto::Analyser an; an.prepare (4096, &fft);
        std::vector<float> fr ((size_t) N);
        std::vector<double> pk, vo, f0s;
        const int hop = N / 8;
        for (int s = (int) (0.3 * fs); s + N < (int) x.size(); s += hop)
        {
            for (int i = 0; i < N; ++i) fr[(size_t) i] = x[(size_t) (s + i)] * (float) (0.5 - 0.5 * std::cos (2 * kPi * i / N));
            an.analyse (fr.data(), N, hop, fs);
            pk.push_back (an.frame().cepPeak * std::sqrt (N / 2048.0)); vo.push_back (an.frame().voiced); f0s.push_back (an.frame().f0);
        }
        std::sort (pk.begin(), pk.end()); std::sort (vo.begin(), vo.end()); std::sort (f0s.begin(), f0s.end());
        std::printf ("  %-34s N=%4d: shipped 'voiced' 5%%..median..95%% %.2f %.2f %.2f | cep peak %.3f %.3f %.3f | f0 estimate %4.0f..%4.0f Hz\n",
                     name, N, vo[vo.size() / 20], vo[vo.size() / 2], vo[vo.size() * 19 / 20],
                     pk[pk.size() / 20], pk[pk.size() / 2], pk[pk.size() * 19 / 20], f0s[f0s.size() / 20], f0s[f0s.size() * 19 / 20]);
    };
    const int n = (int) (1.5 * fs);
    std::vector<float> x;
    for (int N : { 1024, 2048, 4096 })
    {
        bandNoise (x, n, fs, 6500, 3000, 0.25, 5);            run ("'s' noise", x, N);
        bandNoise (x, n, fs, 1500, 4000, 0.25, 9);            run ("breath (wide noise)", x, N);
    }
    for (double f0 : { 90.0, 150.0, 300.0, 600.0, 900.0 })
    {
        char nm[64];
        sing (x, vibF0 (n, fs, f0, 5.5, 40), fs, vowelA());
        std::snprintf (nm, sizeof nm, "vowel a %3.0f Hz, vibrato", f0); run (nm, x, 2048);
        SingOpts o; o.breath = 0.15;
        sing (x, vibF0 (n, fs, f0, 5.5, 40), fs, vowelI(), o);
        std::snprintf (nm, sizeof nm, "vowel i %3.0f Hz, very breathy", f0); run (nm, x, 2048);
    }
    {
        SingOpts o; o.subharm = 0.6; o.breath = 0.1;
        std::vector<double> f ((size_t) n); Rng r (4);
        double cur = 230; int left = 0;
        for (int i = 0; i < n; ++i) { if (left-- <= 0) { cur = 230 * (1 + 0.06 * r.pm()); left = (int) (fs / cur); } f[(size_t) i] = cur; }
        sing (x, f, fs, vowelA(), o);
        for (float& v : x) v = std::tanh (40.0f * v);
        run ("scream: 6 % jitter, subharm, clipped", x, 2048);
    }
}

struct Cfg { const char* name; std::function<void()> set; };

std::vector<Cfg> envCfgs()
{
    return {
        { "shipped (true env 0.40)",        [] { resetOpt(); } },
        { "oracle tract (probe self-test)", [] { resetOpt(); useOracle(); } },
        { "true env 0.50",                  [] { resetOpt(); proto::opt().envMode = 1; proto::opt().envFactor = 0.50f; } },
        { "true env 0.60",                  [] { resetOpt(); proto::opt().envMode = 1; proto::opt().envFactor = 0.60f; } },
        { "harmonic points",                [] { resetOpt(); proto::opt().envMode = 2; } },
        { "harmonic points + 40 ms smooth", [] { resetOpt(); proto::opt().envMode = 2; proto::opt().envSmoothMs = 40.0f; } },
        { "shipped + 40 ms smooth",         [] { resetOpt(); proto::opt().envSmoothMs = 40.0f; } },
    };
}

void secEnv (double fs, bool full)
{
    for (auto& c : envCfgs())
    {
        c.set();
        if (full) secSteady (protoFn, c.name, fs);
        else
        {
            //  summary only
            std::fflush (stdout);
            secSteady (protoFn, c.name, fs, false);
        }
    }
    resetOpt();
}

void secVib (double fs)
{
    for (auto& c : envCfgs())
    {
        if (std::strstr (c.name, "oracle") || std::strstr (c.name, "0.60")) continue;
        c.set();
        secVibrato (protoFn, c.name, fs);
        secFormant (protoFn, c.name, fs);
        secRough (protoFn, c.name, fs);
    }
    resetOpt();
}

void secUnvoiced (double fs)
{
    resetOpt();
    secSibilant (protoFn, "shipped", fs);
    secTransient (protoFn, "shipped", fs);
    proto::opt().voicingAbs = true; proto::opt().unvoicedMode = 1;
    secSibilant (protoFn, "unvoiced frames left in place", fs);
    secTransient (protoFn, "unvoiced frames left in place", fs);
    //  and it must not touch a sung vowel: steady numbers with the switch on
    secSteady (protoFn, "unvoiced-in-place, on vowels (must equal shipped)", fs, true);
    secVibrato (protoFn, "unvoiced-in-place", fs);
    secRough (protoFn, "unvoiced-in-place", fs);
    resetOpt();
    proto::opt().unvoicedMode = 2;
    secSibilant (protoFn, "sibilant band left in place", fs);
    secTransient (protoFn, "sibilant band left in place", fs);
    secSteady (protoFn, "sibilant-in-place, on vowels (must equal shipped)", fs, true);
    secVibrato (protoFn, "sibilant-in-place", fs);
    secRough (protoFn, "sibilant-in-place", fs);
    {
        //  does a bright scream trip the detector? (it must not)
        const int n = (int) (2.6 * fs);
        SingOpts o; o.subharm = 0.6; o.breath = 0.1;
        std::vector<float> x, a, b;
        sing (x, vibF0 (n, fs, 330, 5.5, 40), fs, vowelA(), o);
        for (float& v : x) v = std::tanh (40.0f * v) * 0.3f;
        Shift s; s.semis = 7;
        shipFn (x, s, fs, a); protoFn (x, s, fs, b);
        double e = 0, r = 0;
        for (int i = (int) fs; i < 2 * (int) fs; ++i) { const double d = a[(size_t) i] - b[(size_t) i]; e += d * d; r += (double) a[(size_t) i] * a[(size_t) i]; }
        std::printf ("\n  clipped scream (330 Hz, subharmonic, breath): sibilant switch changes the output by %.1f dB re the output\n", 10 * std::log10 (e / r + 1e-30));
    }
    resetOpt();
}

template <class Harm, class Par>
void twoVoices (double fs, double hum, const char* label)
{
    const int n = (int) (14.0 * fs);
    std::vector<float> in;
    sing (in, constF0 (n, 180), fs, vowelA());     // steady: a time offset between two vibratos would read as detune
    Harm h; h.setDetail (1); h.prepare (fs, 256);
    Par p;
    for (int v = 0; v < 2; ++v) { p.v[v].on = true; p.v[v].semitones = 7; p.v[v].pan = v == 0 ? -1.0f : 1.0f; }
    p.humanize = (float) hum;
    std::vector<float> L ((size_t) n), R ((size_t) n), dl ((size_t) n), dr ((size_t) n);
    for (int i = 0; i < n; i += 256) { const int m = std::min (256, n - i); h.process (p, in.data() + i, in.data() + i, m, L.data() + i, R.data() + i, dl.data() + i, dr.data() + i); }
    const int a = (int) (2.0 * fs), len = (int) (11.0 * fs);
    double best = -2; int bl = 0;
    for (int lag = -(int) (0.04 * fs); lag <= (int) (0.04 * fs); lag += 3)
    {
        double xy = 0, xx = 0, yy = 0;
        for (int i = a; i < a + len; i += 3) { const double x = L[(size_t) i], y = R[(size_t) (i + lag)]; xy += x * y; xx += x * x; yy += y * y; }
        const double c = xy / std::sqrt (xx * yy + 1e-30);
        if (c > best) { best = c; bl = lag; }
    }
    //  pitch difference between the two voices over time
    const double fo = 180 * std::pow (2.0, 7.0 / 12.0);
    const auto c1 = centsContour (L, fs, fo * 0.7, fo * 1.5, fo, a, a + len);
    const auto c2 = centsContour (R, fs, fo * 0.7, fo * 1.5, fo, a, a + len);
    double e = 0, mx = 0, mean = 0;
    for (size_t i = 0; i < c1.size(); ++i) mean += c1[i] - c2[i];
    mean /= c1.size();
    for (size_t i = 0; i < c1.size(); ++i) { const double d = c1[i] - c2[i]; e += (d - mean) * (d - mean); mx = std::max (mx, std::abs (d)); }
    std::vector<float> sum ((size_t) n);
    for (int i = 0; i < n; ++i) sum[(size_t) i] = L[(size_t) i] + R[(size_t) i];
    std::printf ("  %-10s HUMANISE %3.0f %%: best L/R correlation %.3f (at %+5.1f ms) | pitch apart: mean %+5.1f ct, moving %4.1f ct rms, worst %4.1f ct | level of each %+4.2f dB flutter\n",
                 label, hum * 100, best, bl / fs * 1000.0, mean, std::sqrt (e / c1.size()), mx, levelMod (L.data() + a, len, fs, fo));
}

void secHuman (double fs)
{
    std::printf ("\n== HUMANISE: two voices on the same interval, hard left / right ==\n");
    resetOpt();
    for (double h : { 0.0, 0.5, 1.0 }) twoVoices<legion::Harmonizer, legion::Params> (fs, h, "shipped");
    proto::opt().humanMode = 1;
    for (double h : { 0.5, 1.0 }) twoVoices<proto::Harmonizer, proto::Params> (fs, h, "prototype");
    resetOpt();
}

} // namespace

void renderAll (const std::string& dir, double fs);   // render.cpp

static void setProposed()
{
    resetOpt();
    proto::opt().envMode = 2; proto::opt().voicingAbs = true; proto::opt().unvoicedMode = 2; proto::opt().humanMode = 1;
}

//  everything proposed, switched on together, through every section
static void secAfter (double fs)
{
    setProposed();
    const char* nm = "PROPOSED (harmonic points + sibilant band + voicing)";
    secSteady (protoFn, nm, fs);
    secDetail (protoFn, nm, fs);
    secFormant (protoFn, nm, fs);
    secVibrato (protoFn, nm, fs);
    secTransient (protoFn, nm, fs);
    secSibilant (protoFn, nm, fs);
    secRough (protoFn, nm, fs);
    resetOpt();
}

static void secCost (double fs)
{
    std::printf ("\n== COST, 4 voices, NATURAL ==\n");
    const int n = (int) (10.0 * fs);
    std::vector<float> in;
    sing (in, vibF0 (n, fs, 180, 5.3, 35), fs, vowelA());
    for (int cfg = 0; cfg < 2; ++cfg)
    {
        if (cfg) setProposed(); else resetOpt();
        double best = 1e9;
        for (int rep = 0; rep < 3; ++rep)
        {
            proto::Harmonizer h; h.setDetail (1); h.prepare (fs, 256);
            proto::Params p;
            for (int v = 0; v < 4; ++v) { p.v[v].on = true; p.v[v].semitones = (float) (3 + 4 * v); }
            std::vector<float> L (256), R (256), dl (256), dr (256);
            const auto t0 = std::chrono::steady_clock::now();
            for (int i = 0; i + 256 <= n; i += 256) h.process (p, in.data() + i, in.data() + i, 256, L.data(), R.data(), dl.data(), dr.data());
            best = std::min (best, std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count());
        }
        std::printf ("  %-9s: %5.2f %% of a core\n", cfg ? "proposed" : "shipped", 100.0 * best / 10.0);
    }
    resetOpt();
}

static void secDbg (double fs)
{
    const int n = (int) (3.0 * fs);
    for (double cents : { 0.0, 80.0 })
    {
        std::vector<float> in, ref, out;
        sing (in, vibF0 (n, fs, 660, 6.0, cents), fs, vowelA());
        sing (ref, vibF0 (n, fs, 330, 6.0, cents), fs, vowelA());
        Shift s; s.semis = -12;
        shipFn (in, s, fs, out);
        std::printf ("vib %.0f ct: ", cents);
        for (int k = 1; k <= 8; ++k) std::printf (" h%d %.1f/%.1f", k, dB (toneAmp (out.data() + (int) fs, (int) fs, 165.0 * k, fs)), dB (toneAmp (ref.data() + (int) fs, (int) fs, 165.0 * k, fs)));
        std::printf ("\n   contour out:");
        const auto c = centsContour (out, fs, 198, 561, 330, (int) fs, (int) (1.3 * fs));
        for (size_t i = 0; i < c.size(); i += 4) std::printf (" %.0f", c[i]);
        const auto c2 = centsContour (ref, fs, 198, 561, 330, (int) fs, (int) (1.3 * fs));
        std::printf ("\n   contour ref:");
        for (size_t i = 0; i < c2.size(); i += 4) std::printf (" %.0f", c2[i]);
        std::printf ("\n");
    }
}

int main (int argc, char** argv)
{
    flushDenormals();
    const std::string sec = argc > 1 ? argv[1] : "ident";
    const double fs = 48000.0;
    if (sec == "ident")    secIdent (fs);
    if (sec == "dbg")      secDbg (fs);
    if (sec == "floor")    secFloor (fs);
    if (sec == "calib")    secCalib (fs);
    if (sec == "env")      secEnv (fs, true);
    if (sec == "vib")      secVib (fs);
    if (sec == "unvoiced") secUnvoiced (fs);
    if (sec == "human")    secHuman (fs);
    if (sec == "after")    secAfter (fs);
    if (sec == "cost")     secCost (fs);
    if (sec == "render")   renderAll (argc > 2 ? argv[2] : ".", fs);
    std::printf ("\ndone: %s\n", sec.c_str());
    return 0;
}
