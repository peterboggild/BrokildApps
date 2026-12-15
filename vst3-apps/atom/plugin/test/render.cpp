// ATOM demo renderer: grooves and fills played by the REAL engines of the
// whole family - Kickstart, Snare Tactics, Hats Off and ATom - with their
// factory presets, written to 16-bit stereo WAV (tools/wav2mp3.js makes mp3).
// Each tom is its own ATom engine, so each can sit where it sits on a kit:
// panned from the drummer's seat, high tom left, floor tom right.
//
//   atrender <outdir>

#include "../engine/at_engine.h"
#include "../engine/at_presets.h"
#include "../../../kickstart/plugin/engine/ks_engine.h"
#include "../../../kickstart/plugin/engine/ks_presets.h"
#include "../../../snare-tactics/plugin/engine/st_engine.h"
#include "../../../snare-tactics/plugin/engine/st_presets.h"
#include "../../../hats-off/plugin/engine/ho_engine.h"
#include "../../../hats-off/plugin/engine/ho_presets.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#if defined(_M_X64) || defined(__SSE2__)
 #include <xmmintrin.h>
#endif

namespace
{
constexpr double FS = 48000.0;
constexpr int BLOCK = 256;

//  what plays: K kick, S snare, H closed hat, O open hat, C crash (a Hats Off
//  preset of its own), and T0..T5 the six toms
enum Part { K, S, H, O, C, T0, T1, T2, T3, T4, T5 };
struct Hit { double beat; int part; float vel; };

struct Demo
{
    const char* file;
    double bpm;
    const char* kick; const char* snare; const char* hats; const char* crash; const char* toms;
    std::vector<Hit> hits;
    double beats;
};

void writeWav (const std::string& file, const std::vector<float>& L, const std::vector<float>& R)
{
    FILE* f = std::fopen (file.c_str(), "wb");
    if (! f) { std::printf ("cannot write %s\n", file.c_str()); return; }
    const unsigned n = (unsigned) L.size(), data = n * 4, rate = (unsigned) FS;
    auto w32 = [&] (unsigned v) { std::fwrite (&v, 4, 1, f); };
    auto w16 = [&] (unsigned short v) { std::fwrite (&v, 2, 1, f); };
    std::fwrite ("RIFF", 1, 4, f); w32 (36 + data); std::fwrite ("WAVEfmt ", 1, 8, f);
    w32 (16); w16 (1); w16 (2); w32 (rate); w32 (rate * 4); w16 (4); w16 (16);
    std::fwrite ("data", 1, 4, f); w32 (data);
    for (unsigned i = 0; i < n; ++i)
    {
        const short l = (short) std::lround (std::max (-1.0f, std::min (1.0f, L[i])) * 32767.0f);
        const short r = (short) std::lround (std::max (-1.0f, std::min (1.0f, R[i])) * 32767.0f);
        std::fwrite (&l, 2, 1, f); std::fwrite (&r, 2, 1, f);
    }
    std::fclose (f);
}

template <class F> int byName (int count, F nameOf, const char* n, const char* what)
{
    for (int i = 0; i < count; ++i) if (std::strcmp (nameOf (i), n) == 0) return i;
    std::printf ("no %s preset %s\n", what, n); return 0;
}

//  a part rendered on its own into mono or stereo
std::vector<float> renderPart (const Demo& d, int part, std::vector<float>& right, int n)
{
    std::vector<float> L ((size_t) n, 0.0f);
    right.assign ((size_t) n, 0.0f);
    std::vector<Hit> mine;
    for (const auto& h : d.hits)
        if (h.part == part || (part == H && h.part == O)) mine.push_back (h);
    if (mine.empty()) return L;
    const double spb = 60.0 / d.bpm;
    auto at = [&] (const Hit& h) { return (int) std::lround (h.beat * spb * FS); };

    if (part == K)
    {
        const auto kp = ks::presetParams (byName (ks::numPresets(), [] (int i) { return ks::preset (i).name; }, d.kick, "Kickstart"));
        ks::Engine e; e.prepare (FS, BLOCK);
        size_t h = 0;
        for (int i = 0; i < n; )
        {
            while (h < mine.size() && at (mine[h]) <= i) { e.noteOn (36, mine[h].vel); ++h; }
            int m = std::min (BLOCK, n - i);
            if (h < mine.size()) m = std::min (m, at (mine[h]) - i);
            e.process (kp, L.data() + i, m);
            i += m;
        }
        right = L;
        return L;
    }
    if (part == S)
    {
        const auto sp = st::presetParams (byName (st::numPresets(), [] (int i) { return st::preset (i).name; }, d.snare, "Snare Tactics"));
        st::Engine e; e.prepare (FS, BLOCK); e.setTempo (d.bpm);
        size_t h = 0;
        for (int i = 0; i < n; )
        {
            while (h < mine.size() && at (mine[h]) <= i) { e.noteOn (38, mine[h].vel); ++h; }
            int m = std::min (BLOCK, n - i);
            if (h < mine.size()) m = std::min (m, at (mine[h]) - i);
            e.process (sp, L.data() + i, right.data() + i, m);
            i += m;
        }
        return L;
    }
    if (part == H || part == C)
    {
        const char* name = part == H ? d.hats : d.crash;
        auto hp = ho::presetParams (byName (ho::numPresets(), [] (int i) { return ho::preset (i).name; }, name, "Hats Off"));
        hp.keys = 1.0f;                                              // GM: 42 closed, 46 open
        ho::Engine e; e.prepare (FS, BLOCK); e.setTempo (d.bpm);
        size_t h = 0;
        for (int i = 0; i < n; )
        {
            while (h < mine.size() && at (mine[h]) <= i)
            {
                e.noteOn (part == C ? 60 : (mine[h].part == O ? 46 : 42), mine[h].vel);
                ++h;
            }
            int m = std::min (BLOCK, n - i);
            if (h < mine.size()) m = std::min (m, at (mine[h]) - i);
            e.process (hp, L.data() + i, right.data() + i, m);
            i += m;
        }
        return L;
    }
    //  a tom: its own ATom engine
    const auto tp = at::presetParams (byName (at::numPresets(), [] (int i) { return at::preset (i).name; }, d.toms, "ATom"));
    at::Engine e; e.prepare (FS, BLOCK); e.setTempo (d.bpm);
    size_t h = 0;
    for (int i = 0; i < n; )
    {
        while (h < mine.size() && at (mine[h]) <= i) { e.noteOn (at::kDrumGm[part - T0], mine[h].vel); ++h; }
        int m = std::min (BLOCK, n - i);
        if (h < mine.size()) m = std::min (m, at (mine[h]) - i);
        e.process (tp, L.data() + i, right.data() + i, m);
        i += m;
    }
    return L;
}

void renderDemo (const std::string& dir, const Demo& d)
{
    const double spb = 60.0 / d.bpm;
    const int n = (int) ((d.beats + 4.0) * spb * FS);
    std::vector<float> L ((size_t) n, 0.0f), R ((size_t) n, 0.0f);
    //  level and pan of each part, from the drummer's seat
    const float gain[] = { 0.85f, 0.70f, 0.40f, 0.40f, 0.35f, 0.75f, 0.75f, 0.75f, 0.75f, 0.80f, 0.80f };
    const float pan[]  = { 0.0f,  0.0f, -0.30f, -0.30f, -0.35f, -0.35f, -0.15f, 0.0f, 0.15f, 0.35f, 0.45f };
    for (int part = K; part <= T5; ++part)
    {
        std::vector<float> r;
        const auto l = renderPart (d, part, r, n);
        const float gl = gain[part] * std::cos ((pan[part] + 1.0f) * 0.25f * 3.14159265f) * 1.41421356f;
        const float gr = gain[part] * std::sin ((pan[part] + 1.0f) * 0.25f * 3.14159265f) * 1.41421356f;
        for (int i = 0; i < n; ++i) { L[(size_t) i] += gl * l[(size_t) i]; R[(size_t) i] += gr * r[(size_t) i]; }
    }
    float pk = 0.0f;
    for (int i = 0; i < n; ++i) pk = std::max ({ pk, std::abs (L[(size_t) i]), std::abs (R[(size_t) i]) });
    const float norm = pk > 0.0f ? 0.891f / pk : 1.0f;                // -1 dBFS
    for (int i = 0; i < n; ++i) { L[(size_t) i] *= norm; R[(size_t) i] *= norm; }
    writeWav (dir + "/" + d.file, L, R);
    std::printf ("  %-26s %5.1f s, peak normalised by %+.1f dB\n", d.file, n / FS, 20.0 * std::log10 (norm));
}

//  a bar of rock: kick 1 and 3 (and the "and" of 3), snare 2 and 4, eighth hats
void groove (std::vector<Hit>& h, double bar, bool openLast = false)
{
    const double b = bar * 4.0;
    h.push_back ({ b + 0.0, K, 1.0f }); h.push_back ({ b + 2.0, K, 0.95f }); h.push_back ({ b + 2.5, K, 0.8f });
    h.push_back ({ b + 1.0, S, 1.0f }); h.push_back ({ b + 3.0, S, 1.0f });
    for (int e = 0; e < 8; ++e)
        h.push_back ({ b + e * 0.5, (openLast && e == 7) ? O : H, e % 2 == 0 ? 0.9f : 0.6f });
}

//  a fill down the kit: 16ths from the high tom to the floor tom over `beats`
void fillDown (std::vector<Hit>& h, double from, int beats, std::initializer_list<int> drums)
{
    std::vector<int> d (drums);
    const int n = beats * 4;
    for (int i = 0; i < n; ++i)
    {
        const int k = d[(size_t) (i * (int) d.size() / n)];
        h.push_back ({ from + i * 0.25, k, i % 4 == 0 ? 1.0f : 0.82f });
    }
}
} // namespace

int main (int argc, char** argv)
{
   #if defined(_M_X64) || defined(__SSE2__)
    _mm_setcsr (_mm_getcsr() | 0x8040);
   #endif
    const std::string dir = argc > 1 ? argv[1] : ".";
    std::vector<Demo> demos;

    // 1. studio: two bars, a fill round the kit, the crash on the one
    {
        Demo d { "ATom-Studio-Fill.wav", 100, "Studio Kick", "Studio Snare", "Studio Hi-Hat 14", "Crash 16", "Studio Toms", {}, 12 };
        groove (d.hits, 0); groove (d.hits, 1);
        groove (d.hits, 2); d.hits.erase (std::remove_if (d.hits.begin(), d.hits.end(), [] (const Hit& x) { return x.beat >= 10.0; }), d.hits.end());
        fillDown (d.hits, 10.0, 2, { T0, T1, T2, T4 });
        d.hits.push_back ({ 12.0, K, 1.0f }); d.hits.push_back ({ 12.0, C, 1.0f }); d.hits.push_back ({ 12.0, T4, 0.9f });
        demos.push_back (d);
    }
    // 2. rock: the toms down to the 18" floor, hard
    {
        Demo d { "ATom-Rock-Toms.wav", 120, "Rock Kick", "Rock Rim Shot", "Studio Hi-Hat 14", "Crash 18", "Rock Toms", {}, 12 };
        groove (d.hits, 0); groove (d.hits, 1, true);
        fillDown (d.hits, 8.0, 4, { T0, T0, T1, T2, T3, T4, T5, T5 });
        for (int b = 0; b < 4; ++b) d.hits.push_back ({ 8.0 + b, K, 1.0f });
        d.hits.push_back ({ 12.0, K, 1.0f }); d.hits.push_back ({ 12.0, C, 1.0f });
        demos.push_back (d);
    }
    // 3. floor thunder: a tribal pattern on the floor toms and the low rack tom
    {
        Demo d { "ATom-Floor-Thunder.wav", 92, "Studio Kick", "Studio Snare", "Studio Hi-Hat 14", "Crash 18", "Floor Thunder", {}, 16 };
        for (int bar = 0; bar < 4; ++bar)
        {
            const double b = bar * 4.0;
            for (double x : { 0.0, 0.75, 1.5, 2.0, 2.75, 3.5 }) d.hits.push_back ({ b + x, T5, x == 0.0 ? 1.0f : 0.8f });
            for (double x : { 1.0, 3.0 })                     d.hits.push_back ({ b + x, T4, 0.9f });
            if (bar % 2 == 1) for (double x : { 3.25, 3.5, 3.75 }) d.hits.push_back ({ b + x, T3, 0.75f });
            d.hits.push_back ({ b, K, 0.9f });
        }
        demos.push_back (d);
    }
    // 4. gated eighties: the room slammed shut after every tom
    {
        Demo d { "ATom-Gated-Eighties.wav", 96, "LinnDrum", "Big Eighties", "Studio Hi-Hat 14", "Crash 18", "Gated Eighties", {}, 8 };
        groove (d.hits, 0);
        for (int i = 0; i < 8; ++i) d.hits.push_back ({ 4.0 + i * 0.5, i < 4 ? (i < 2 ? T1 : T2) : (i < 6 ? T3 : T4), 1.0f });
        d.hits.push_back ({ 8.0, K, 1.0f }); d.hits.push_back ({ 8.0, C, 1.0f });
        demos.push_back (d);
    }
    // 5. Simmons: the hexagonal pads, swept down
    {
        Demo d { "ATom-Simmons.wav", 112, "LinnDrum", "Simmons SDS-V", "909 Closed Hat", "909 Crash", "Simmons SDS-V", {}, 12 };
        groove (d.hits, 0); groove (d.hits, 1);
        fillDown (d.hits, 8.0, 4, { T0, T1, T2, T3, T4, T5 });
        d.hits.push_back ({ 12.0, K, 1.0f }); d.hits.push_back ({ 12.0, C, 1.0f });
        demos.push_back (d);
    }
    // 6. 808: the tom fill everybody knows the shape of
    {
        Demo d { "ATom-808-Toms.wav", 118, "808 Boom", "808 Snare", "808 Closed Hat", "808 Cymbal", "808 Toms", {}, 12 };
        groove (d.hits, 0); groove (d.hits, 1);
        for (int i = 0; i < 12; ++i) d.hits.push_back ({ 8.0 + i * (4.0 / 12.0), i < 4 ? T0 : (i < 8 ? T2 : T4), 0.9f });
        d.hits.push_back ({ 12.0, K, 1.0f }); d.hits.push_back ({ 12.0, C, 1.0f });
        demos.push_back (d);
    }
    // 7. dub: toms into the tape echo
    {
        Demo d { "ATom-Dub-Toms.wav", 76, "Studio Kick", "Roots Rim Shot", "Studio Hi-Hat 14", "Crash 16", "Dub Toms", {}, 8 };
        for (int bar = 0; bar < 2; ++bar)
        {
            const double b = bar * 4.0;
            d.hits.push_back ({ b + 0.0, K, 1.0f }); d.hits.push_back ({ b + 2.0, S, 1.0f });
            for (int e = 0; e < 8; ++e) d.hits.push_back ({ b + e * 0.5, H, e % 2 ? 0.7f : 0.5f });
        }
        d.hits.push_back ({ 3.5, T1, 1.0f }); d.hits.push_back ({ 7.0, T3, 1.0f }); d.hits.push_back ({ 7.5, T5, 1.0f });
        demos.push_back (d);
    }

    // 8. the six drums alone, high to low, one a second, each left to ring out
    for (const char* toms : { "Studio Toms", "Floor Thunder", "Seventies Dead", "808 Toms" })
    {
        static std::vector<std::string> names;
        names.push_back (std::string ("ATom-Six-Drums-") + toms + ".wav");
        for (auto& ch : names.back()) if (ch == ' ') ch = '-';
        Demo d { names.back().c_str(), 60, "Studio Kick", "Studio Snare", "Studio Hi-Hat 14", "Crash 16", toms, {}, 6 };
        for (int k = 0; k < at::kNumDrums; ++k) d.hits.push_back ({ (double) k, T0 + k, 1.0f });
        demos.push_back (d);
    }

    for (const auto& d : demos) renderDemo (dir, d);
    return 0;
}
