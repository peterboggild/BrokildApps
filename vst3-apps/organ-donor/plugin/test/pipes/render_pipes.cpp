/*  ORGAN DONOR / PIPES - demo renderer.   odpipesrender <output folder>
    Writes WAVs (24 bit, 48 kHz, peak -3 dBFS so the quiet registrations can be heard; levels.txt has the true
    levels) and, for each, a spectrogram (BMP, log frequency 30 Hz - 16 kHz, 90 dB of grey) to LOOK at.              */

#include "pipes_testkit.h"
#include <algorithm>
#include <xmmintrin.h>
#include <pmmintrin.h>

using namespace pk;

struct Ev { double t; int type; int a, b; float val; };     // type 0 key down, 1 key up, 2 parameter a = val
struct Score
{
    std::vector<Ev> ev;
    void on (double t, int m, int n)  { ev.push_back ({ t, 0, m, n, 0.8f }); }
    void off (double t, int m, int n) { ev.push_back ({ t, 1, m, n, 0 }); }
    void note (double t, double dur, int m, int n) { on (t, m, n); off (t + dur, m, n); }
    void par (double t, int id, float v) { ev.push_back ({ t, 2, id, 0, v }); }
    void ramp (double t0, double t1, int id, float a, float b) { for (int i = 0; i <= 40; ++i) par (t0 + (t1 - t0) * i / 40.0, id, a + (b - a) * i / 40.0f); }
};

static void play (Organ& o, Score& s, double total)
{
    std::stable_sort (s.ev.begin(), s.ev.end(), [] (const Ev& a, const Ev& b) { return a.t < b.t; });
    double t = 0;
    for (const Ev& e : s.ev)
    {
        if (e.t > t) { o.run (e.t - t); t = e.t; }
        if (e.type == 0) o.on (e.a, e.b, e.val); else if (e.type == 1) o.off (e.a, e.b); else o.set (e.a, e.val);
    }
    if (total > t) o.run (total - t);
}

/** A hymn-like progression: three parts on a manual, the bass on the pedals; common notes are tied. */
static double hymn (Score& s, double t0, int manual, double beat, bool pedal = true, int transpose = 0)
{
    static const int ch[8][4] = { { 72, 64, 55, 48 }, { 72, 65, 57, 41 }, { 74, 67, 59, 43 }, { 76, 67, 60, 48 },
                                  { 76, 69, 60, 45 }, { 77, 69, 60, 41 }, { 74, 65, 59, 43 }, { 72, 64, 55, 36 } };
    static const double len[8] = { 1, 1, 1, 1, 1, 1, 1, 2.6 };
    double t = t0;
    for (int c = 0; c < 8; ++c)
    {
        const double d = len[c] * beat;
        for (int k = 0; k < 4; ++k)
        {
            const int m = (k == 3) ? 2 : manual, n = ch[c][k] + transpose;
            if (k == 3 && ! pedal) continue;
            const bool tiedIn = c > 0 && ch[c - 1][k] == ch[c][k], tiedOut = c < 7 && ch[c + 1][k] == ch[c][k];
            if (! tiedIn) s.on (t + 0.004 * k, m, n);
            if (! tiedOut) s.off (t + d - 0.03, m, n);
        }
        if (c == 6) { s.on (t + 0.012, manual, 67 + transpose); s.off (t + d - 0.03, manual, 67 + transpose); }
        t += d;
    }
    return t;
}

static void writeSpectrogram (const std::string& path, const std::vector<float>& x, double fs)
{
    const size_t N = 4096, hop = 1024; const int H = 480;
    const int W = (int) std::min<size_t> (1600, x.size() / hop);
    if (W < 8) return;
    const size_t step = x.size() / (size_t) W;
    std::vector<unsigned char> img ((size_t) W * H * 3, 0);
    double ref = 1e-9;
    std::vector<std::vector<double>> cols ((size_t) W);
    for (int c = 0; c < W; ++c) { cols[(size_t) c] = spectrum (x, (size_t) c * step, N); for (double v : cols[(size_t) c]) ref = std::max (ref, v); }
    for (int c = 0; c < W; ++c)
        for (int r = 0; r < H; ++r)
        {
            const double f0 = 30.0 * std::pow (16000.0 / 30.0, (double) r / H), f1 = 30.0 * std::pow (16000.0 / 30.0, (double) (r + 1) / H);
            size_t a = (size_t) (f0 * N / fs), b = std::max (a + 1, (size_t) (f1 * N / fs));
            double m = 0; for (size_t k = a; k < b && k < N / 2; ++k) m = std::max (m, cols[(size_t) c][k]);
            const double d = db (m / ref);
            const int g = (int) std::max (0.0, std::min (255.0, 255.0 * (d + 90.0) / 90.0));
            unsigned char* p = img.data() + ((size_t) r * W + (size_t) c) * 3;     // BMP rows run bottom-up: low frequencies at the bottom
            p[0] = p[1] = p[2] = (unsigned char) g;
        }
    FILE* f = std::fopen (path.c_str(), "wb"); if (! f) return;
    const int rowBytes = (W * 3 + 3) & ~3; const uint32_t size = 54 + (uint32_t) rowBytes * H;
    unsigned char hd[54] = { 'B', 'M' };
    auto put = [&hd] (int o, uint32_t v) { hd[o] = v & 255; hd[o + 1] = (v >> 8) & 255; hd[o + 2] = (v >> 16) & 255; hd[o + 3] = (v >> 24) & 255; };
    put (2, size); put (10, 54); put (14, 40); put (18, (uint32_t) W); put (22, (uint32_t) H); hd[26] = 1; hd[28] = 24; put (34, (uint32_t) rowBytes * H);
    std::fwrite (hd, 1, 54, f);
    std::vector<unsigned char> row ((size_t) rowBytes, 0);
    for (int r = 0; r < H; ++r) { std::memcpy (row.data(), img.data() + (size_t) r * W * 3, (size_t) W * 3); std::fwrite (row.data(), 1, row.size(), f); }
    std::fclose (f);
}

static FILE* g_levels = nullptr;
static void finish (Organ& o, const std::string& dir, const char* name)
{
    double pk = 0; for (size_t i = 0; i < o.L.size(); ++i) pk = std::max<double> (pk, std::max (std::fabs (o.L[i]), std::fabs (o.R[i])));
    const double r = std::sqrt (0.5 * (std::pow (rms (o.L, 0, o.L.size()), 2) + std::pow (rms (o.R, 0, o.R.size()), 2)));
    const double g = pk > 0 ? 0.7079 / pk : 1.0;
    std::vector<float> L = o.L, R = o.R;
    for (auto& v : L) v = (float) (v * g);
    for (auto& v : R) v = (float) (v * g);
    writeWav (dir + "/" + name + ".wav", L, R, o.fs);
    writeSpectrogram (dir + "/" + name + ".bmp", o.L, o.fs);
    std::printf ("%-34s %5.1f s   true peak %6.1f dBFS, rms %6.1f dBFS (written %+.1f dB)\n", name, o.L.size() / o.fs, db (pk), db (r), db (g));
    if (g_levels) std::fprintf (g_levels, "%-34s true peak %6.1f dBFS, rms %6.1f dBFS, written %+.1f dB\n", name, db (pk), db (r), db (g));
}

int main (int argc, char** argv)
{
    _MM_SET_FLUSH_ZERO_MODE (_MM_FLUSH_ZERO_ON);
    _MM_SET_DENORMALS_ZERO_MODE (_MM_DENORMALS_ZERO_ON);
    const std::string dir = argc > 1 ? argv[1] : ".";
    g_levels = std::fopen ((dir + "/levels.txt").c_str(), "w");

    {   // 1 - the principal chorus
        Organ o; o.stopsOff(); Score s;
        for (int id : { pp_gt_princ8, pp_gt_octave4, pp_gt_twelfth, pp_gt_fifteenth, pp_gt_mixture, pp_pd_princ16, pp_pd_octave8, pp_cp_gt_pd }) o.set (id, 1);
        const double e = hymn (s, 0.3, 0, 1.5);
        play (o, s, e + 5.0); finish (o, dir, "01-principal-chorus");
    }
    {   // 2 - flutes
        Organ o; o.stopsOff(); Score s;
        for (int id : { pp_gt_flute8, pp_gt_flute4, pp_pd_subbass16 }) o.set (id, 1);
        const double e = hymn (s, 0.3, 0, 1.5);
        play (o, s, e + 5.0); finish (o, dir, "02-flutes-8-4");
    }
    {   // 3 - the full organ in the cathedral
        Organ o; o.allStops(); o.set (pp_cp_sw_gt, 1); o.set (pp_cp_gt_pd, 1); o.set (pp_room_size, 3); o.set (pp_room, 0.55f); Score s;
        const double e = hymn (s, 0.3, 0, 1.7);
        play (o, s, e + 9.0); finish (o, dir, "03-full-organ-cathedral");
    }
    {   // 4 - quiet swell strings: salicional + celeste, the box closing and opening; then gedackt + salicional with the tremulant
        Organ o; o.stopsOff(); Score s;
        for (int id : { pp_sw_salicional8, pp_sw_celeste8, pp_pd_subbass16 }) o.set (id, 1);
        double e = hymn (s, 0.3, 1, 1.9);
        s.ramp (2.0, 7.0, pp_swellbox, 1.0f, 0.15f); s.ramp (8.0, 14.0, pp_swellbox, 0.15f, 1.0f);
        s.par (e + 1.2, pp_sw_celeste8, 0); s.par (e + 1.2, pp_sw_gedackt8, 1); s.par (e + 1.2, pp_sw_trem, 1);
        e = hymn (s, e + 1.6, 1, 1.9);
        play (o, s, e + 5.0); finish (o, dir, "04-swell-strings-celeste-tremulant");
    }
    {   // 5 - the pedal: 16' + 32', then the principal, then the posaune
        Organ o; o.stopsOff(); Score s;
        for (int id : { pp_pd_subbass16, pp_pd_untersatz32, pp_sw_gedackt8, pp_sw_salicional8 }) o.set (id, 1);
        static const int line[10] = { 36, 43, 41, 38, 40, 36, 41, 43, 31 + 12, 36 };
        s.on (0.3, 1, 60); s.on (0.3, 1, 64); s.on (0.3, 1, 67); s.on (0.3, 1, 72);
        double t = 0.6;
        for (int i = 0; i < 10; ++i)
        {
            if (i == 4) s.par (t - 0.05, pp_pd_princ16, 1);
            if (i == 7) { s.par (t - 0.05, pp_pd_posaune16, 1); s.par (t - 0.05, pp_pd_octave8, 1); }
            const double d = (i == 9) ? 4.0 : 1.6;
            s.note (t, d - 0.05, 2, line[i]); t += d;
        }
        for (int n : { 60, 64, 67, 72 }) s.off (t, 1, n);
        play (o, s, t + 5.0); finish (o, dir, "05-pedal-32-16-posaune");
    }
    {   // 6 - a cornet solo over flutes, then the oboe with the tremulant
        Organ o; o.stopsOff(); Score s;
        for (int id : { pp_sw_gedackt8, pp_sw_nazard, pp_sw_flautino2, pp_sw_tierce, pp_sw_princ4, pp_gt_flute8, pp_pd_subbass16 }) o.set (id, 1);
        static const int mel[16] = { 72, 74, 76, 77, 79, 77, 76, 74, 76, 72, 74, 71, 72, 67, 69, 72 };
        static const int acc[4][3] = { { 48, 55, 64 }, { 53, 57, 65 }, { 55, 59, 62 }, { 48, 55, 64 } };
        static const int bass[4] = { 36, 41, 43, 36 };
        double t = 0.3;
        for (int rep = 0; rep < 2; ++rep)
        {
            if (rep == 1)
            {
                for (int id : { pp_sw_nazard, pp_sw_flautino2, pp_sw_tierce, pp_sw_princ4, pp_sw_gedackt8 }) s.par (t - 0.1, id, 0);
                s.par (t - 0.1, pp_sw_oboe8, 1); s.par (t - 0.1, pp_sw_trem, 1);
            }
            for (int b = 0; b < 4; ++b)
            {
                for (int k = 0; k < 3; ++k) s.note (t, 2.35, 0, acc[b][k]);
                s.note (t, 2.35, 2, bass[b]);
                for (int k = 0; k < 4; ++k) s.note (t + 0.6 * k, (k == 3 && b == 3) ? 1.6 : 0.56, 1, mel[b * 4 + k]);
                t += 2.4;
            }
            t += 1.2;
        }
        play (o, s, t + 4.5); finish (o, dir, "06-cornet-then-oboe-solo");
    }
    {   // 7 - dry, close: how the pipes speak
        Organ o; o.stopsOff(); o.set (pp_room, 0.0f); o.set (pp_chiff, 0.7f); Score s;
        double t = 0.2;
        auto scale = [&] (int stop, int manual, int base, double dur)
        {
            s.par (t - 0.05, stop, 1);
            static const int sc[8] = { 0, 2, 4, 5, 7, 9, 11, 12 };
            for (int k = 0; k < 8; ++k) { s.note (t, dur * 0.55, manual, base + sc[k]); t += dur; }
            s.note (t, 1.2, manual, base); t += 1.6;
            s.par (t - 0.1, stop, 0);
        };
        scale (pp_sw_gedackt8, 1, 60, 0.3);
        scale (pp_gt_princ8, 0, 48, 0.3);
        scale (pp_gt_flute4, 0, 60, 0.25);
        scale (pp_gt_gamba8, 0, 48, 0.35);
        scale (pp_gt_trumpet8, 0, 48, 0.3);
        scale (pp_sw_oboe8, 1, 60, 0.3);
        scale (pp_pd_subbass16, 2, 36, 0.5);
        scale (pp_pd_posaune16, 2, 36, 0.5);
        play (o, s, t + 0.5); finish (o, dir, "07-dry-speech-of-eight-stops");
    }
    {   // 8 - a baroque plenum in Werckmeister: a flourish, a held diminished chord, the cadence with reeds
        Organ o; o.stopsOff(); o.set (pp_temper, 1); o.set (pp_room_size, 2); o.set (pp_room, 0.5f); Score s;
        for (int id : { pp_gt_princ8, pp_gt_octave4, pp_gt_twelfth, pp_gt_fifteenth, pp_gt_mixture, pp_gt_bourdon16,
                        pp_pd_princ16, pp_pd_subbass16, pp_pd_octave8, pp_pd_posaune16, pp_cp_gt_pd }) o.set (id, 1);
        double t = 0.3;
        auto fl = [&] (std::initializer_list<int> ns, double d, double last) { size_t i = 0; for (int n : ns) { const bool end = ++i == ns.size(); s.note (t, end ? last : d * 0.9, 0, n); t += end ? last : d; } };
        s.note (t, 0.12, 0, 81); t += 0.13; s.note (t, 0.12, 0, 79); t += 0.13; s.note (t, 1.3, 0, 81); t += 1.7;
        fl ({ 79, 77, 76, 74, 73 }, 0.13, 0.5); s.note (t, 1.4, 0, 74); t += 2.0;
        s.note (t, 0.12, 0, 69); t += 0.13; s.note (t, 0.12, 0, 67); t += 0.13; s.note (t, 1.2, 0, 69); t += 1.6;
        fl ({ 64, 65, 61 }, 0.14, 0.4); s.note (t, 1.4, 0, 62); t += 2.0;
        // the diminished chord building up over a pedal D
        s.on (t, 2, 38);
        static const int dim[7] = { 49, 52, 55, 58, 61, 64, 67 };
        for (int k = 0; k < 7; ++k) s.on (t + 0.5 + 0.22 * k, 0, dim[k]);
        t += 4.2;
        for (int k = 0; k < 7; ++k) s.off (t, 0, dim[k]);
        s.par (t, pp_gt_trumpet8, 1);
        for (int n : { 50, 57, 62, 66, 69, 74 }) s.note (t + 0.02, 4.0, 0, n);          // D major
        s.off (t + 4.0, 2, 38);
        play (o, s, t + 9.0); finish (o, dir, "08-plenum-werckmeister");
    }
    if (g_levels) std::fclose (g_levels);
    return 0;
}
