// LEGION on real takes. No ground truth here, so it only does two things:
// reports what the analyser believes about a take, and writes BEFORE / AFTER
// files to listen to. BEFORE is the engine as it was until 260926.1 (the
// proto/ copy with every switch off); AFTER is the engine in ../../engine.
//
//   legionvocals scan   <in.wav>
//   legionvocals render <in.wav> <start s> <length s> <out folder> <name>
//
// The take is only read. Nothing is written beside it.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

#include "../../engine/legion_harmonizer.h"
#include "proto/proto_harmonizer.h"

static bool readWav (const std::string& path, std::vector<float>& mono, double& fs, double from = 0, double len = 1e9)
{
    std::ifstream f (path, std::ios::binary);
    if (! f) return false;
    char id[4]; uint32_t sz = 0;
    f.read (id, 4); f.read ((char*) &sz, 4); f.read (id, 4);
    uint16_t fmt = 0, ch = 0, bits = 0; uint32_t rate = 0;
    while (f.read (id, 4) && f.read ((char*) &sz, 4))
    {
        const auto here = f.tellg();
        if (! std::memcmp (id, "fmt ", 4))
        {
            std::vector<char> b (sz); f.read (b.data(), sz);
            std::memcpy (&fmt, &b[0], 2); std::memcpy (&ch, &b[2], 2);
            std::memcpy (&rate, &b[4], 4); std::memcpy (&bits, &b[14], 2);
            if (fmt == 0xFFFE && sz >= 26) std::memcpy (&fmt, &b[24], 2);
        }
        else if (! std::memcmp (id, "data", 4))
        {
            fs = rate;
            const int by = bits / 8, fr = by * ch;
            const int64_t total = sz / fr;
            const int64_t a = std::min (total, (int64_t) (from * fs)), n = std::min (total - a, (int64_t) (len * fs));
            f.seekg ((std::streamoff) here + a * fr);
            std::vector<unsigned char> b ((size_t) (n * fr)); f.read ((char*) b.data(), (std::streamsize) b.size());
            mono.assign ((size_t) n, 0.0f);
            for (int64_t i = 0; i < n; ++i)
                for (int c = 0; c < ch; ++c)
                {
                    const unsigned char* p = &b[(size_t) (i * fr + c * by)];
                    float v = 0;
                    if (fmt == 3 && by == 4) std::memcpy (&v, p, 4);
                    else if (by == 2) v = (float) (int16_t) (p[0] | p[1] << 8) / 32768.0f;
                    else if (by == 3) v = (float) ((int32_t) ((uint32_t) p[0] << 8 | (uint32_t) p[1] << 16 | (uint32_t) p[2] << 24) >> 8) / 8388608.0f;
                    else if (by == 4) { int32_t q; std::memcpy (&q, p, 4); v = (float) (q / 2147483648.0); }
                    mono[(size_t) i] += v / (float) ch;
                }
            return true;
        }
        f.seekg ((std::streamoff) here + sz + (sz & 1));
    }
    return false;
}

static void writeWav (const std::string& path, const std::vector<float>& L, const std::vector<float>& R, double fs)
{
    std::ofstream f (path, std::ios::binary);
    const uint32_t n = (uint32_t) L.size(), data = n * 6, rate = (uint32_t) fs, br = rate * 6, riff = 36 + data, sixteen = 16;
    const uint16_t pcm = 1, ch = 2, al = 6, bits = 24;
    f.write ("RIFF", 4); f.write ((const char*) &riff, 4); f.write ("WAVEfmt ", 8); f.write ((const char*) &sixteen, 4);
    f.write ((const char*) &pcm, 2); f.write ((const char*) &ch, 2); f.write ((const char*) &rate, 4); f.write ((const char*) &br, 4);
    f.write ((const char*) &al, 2); f.write ((const char*) &bits, 2); f.write ("data", 4); f.write ((const char*) &data, 4);
    std::vector<char> b; b.reserve (data);
    for (uint32_t i = 0; i < n; ++i)
        for (float v : { L[i], R[i] })
        {
            const int32_t q = (int32_t) std::lround (std::max (-1.0f, std::min (1.0f, v)) * 8388607.0f);
            b.push_back ((char) (q & 255)); b.push_back ((char) ((q >> 8) & 255)); b.push_back ((char) ((q >> 16) & 255));
        }
    f.write (b.data(), (std::streamsize) b.size());
}

static void scan (const std::vector<float>& x, double fs)
{
    std::printf ("  per 5 s: rms | f0 5%%..median..95%% of pitched frames | pitched | sibilant | noise in the peaks (energy share)\n");
    const int N = fs > 64000 ? 4096 : 2048;
    legion::Fft fft; fft.prepare (N);
    legion::Analyser an; an.prepare (N, &fft);
    std::vector<float> fr ((size_t) N);
    const int hop = N / 8, sec = (int) (5 * fs);
    for (int a = 0; a + N < (int) x.size(); a += sec)
    {
        double e = 0; int n = 0, sib = 0; std::vector<float> f0; double ns = 0, nt = 0;
        an.reset();
        for (int s = a; s < a + sec && s + N < (int) x.size(); s += hop)
        {
            double fe = 0;
            for (int i = 0; i < N; ++i) { fe += x[(size_t) (s + i)] * (double) x[(size_t) (s + i)]; fr[(size_t) i] = x[(size_t) (s + i)] * (float) (0.5 - 0.5 * std::cos (6.283185307 * i / N)); }
            e += fe / N;
            an.analyse (fr.data(), N, hop, fs);
            if (fe / N < 1e-5) { ++n; continue; }
            const auto& f = an.frame(); ++n;
            if (f.cepPeak * std::sqrt (N / 2048.0f) > 0.075f) f0.push_back (f.f0);
            if (f.sib > 0.5f) ++sib;
            for (int i = 0; i < f.peakCount; ++i) { const double m = f.mag[f.peakBin[i]]; nt += m * m; ns += m * m * f.peakNoise[i]; }
        }
        const double db = 10 * std::log10 (e / std::max (1, n) + 1e-12);
        if (db < -50) continue;
        std::sort (f0.begin(), f0.end());
        auto q = [&] (double p) { return f0.empty() ? 0.0f : f0[(size_t) (p * (f0.size() - 1))]; };
        std::printf ("  %5.0f s: %6.1f dB | %4.0f %4.0f %4.0f Hz | %3.0f %% | %3.0f %% | %3.0f %%\n", a / fs, db, q (.05), q (.5), q (.95),
                     100.0 * f0.size() / n, 100.0 * sib / n, 100 * ns / (nt + 1e-20));
    }
}

template <class H, class P>
static void go (H& h, const P& p, const std::vector<float>& x, double fs, std::vector<float>& L, std::vector<float>& R, float dry)
{
    h.prepare (fs, 256);
    const int lat = h.latencySamples(), n = (int) x.size(), tot = n + lat + 256;
    std::vector<float> in ((size_t) tot, 0.0f), a (256), b (256), c (256), d (256);
    std::copy (x.begin(), x.end(), in.begin());
    L.assign ((size_t) n, 0.0f); R = L;
    for (int i = 0; i + 256 <= tot; i += 256)
    {
        h.process (p, &in[(size_t) i], &in[(size_t) i], 256, a.data(), b.data(), c.data(), d.data());
        for (int k = 0; k < 256; ++k) { const int o = i + k - lat; if (o >= 0 && o < n) { L[(size_t) o] = a[(size_t) k] + dry * c[(size_t) k]; R[(size_t) o] = b[(size_t) k] + dry * d[(size_t) k]; } }
    }
}

struct Set { const char* name; float st[4]; float pan[4]; float dry; float human, singers, sib, noise; float formant; int detail; };

int main (int argc, char** argv)
{
    if (argc < 3) return 1;
    std::vector<float> x; double fs = 0;
    if (! std::strcmp (argv[1], "scan")) { if (! readWav (argv[2], x, fs)) return 2; std::printf ("%s: %.0f Hz, %.1f s\n", argv[2], fs, x.size() / fs); scan (x, fs); return 0; }
    if (argc < 7 || ! readWav (argv[2], x, fs, std::atof (argv[3]), std::atof (argv[4]))) return 2;
    const std::string base = std::string (argv[5]) + "/" + argv[6] + " ";
    double pk = 0; for (float v : x) pk = std::max (pk, (double) std::abs (v));
    for (float& v : x) v *= (float) (0.5 / (pk + 1e-9));
    writeWav (base + "0 the take.wav", x, x, fs);
    const float no = 99;
    const Set sets[] = {
        { "1 one voice +7",            { 7, no, no, no },   { 0, 0, 0, 0 }, 0, 0, 0, 1, 0, 0, 2 },
        { "2 one voice -12",           { -12, no, no, no }, { 0, 0, 0, 0 }, 0, 0, 0, 1, 0, 0, 2 },
        { "3 same note, doubled L-R",  { 0, 0, no, no },    { -1, 1, 0, 0 }, 0.7f, 1, 1, 0.6f, 0, 0, 2 },
        { "4 choir -12 +3 +7 +12",     { -12, 3, 7, 12 },   { -0.4f, 0.25f, -0.25f, 0.4f }, 0.7f, 0.5f, 0.5f, 0.6f, 0, 0, 2 },
        { "5 one voice +7, NOISE STAYS 100", { 7, no, no, no }, { 0, 0, 0, 0 }, 0, 0, 0, 1, 1, 0, 2 },
        { "6 one voice -5, NOISE STAYS 100", { -5, no, no, no }, { 0, 0, 0, 0 }, 0, 0, 0, 1, 1, 0, 2 },
    };
    for (const auto& s : sets)
        for (int now = 0; now < 2; ++now)
        {
            if (! now && s.noise > 0) continue;
            std::vector<float> L, R;
            auto fill = [&] (auto& p) { for (int v = 0; v < 4; ++v) if (s.st[v] < 90) { p.v[v].on = true; p.v[v].semitones = s.st[v]; p.v[v].pan = s.pan[v]; p.v[v].gainDb = s.dry > 0 ? -4.0f : 0.0f; p.v[v].formant = s.formant; } p.humanize = s.human; };
            if (now) { legion::Harmonizer h; h.setDetail (s.detail); legion::Params p; fill (p); p.singers = s.singers; p.sibilants = s.sib; p.noiseStays = s.noise; go (h, p, x, fs, L, R, s.dry); }
            else     { proto::Harmonizer h;  h.setDetail (s.detail); proto::Params p;  fill (p); go (h, p, x, fs, L, R, s.dry); }
            double e = 0, m = 0; for (size_t i = 0; i < L.size(); ++i) { e += L[i] * (double) L[i] + R[i] * (double) R[i]; m = std::max (m, (double) std::max (std::abs (L[i]), std::abs (R[i]))); }
            if (m > 0.98) { const float g = (float) (0.98 / m); for (auto& v : L) v *= g; for (auto& v : R) v *= g; }
            std::printf ("  %-34s %-6s %6.1f dB rms, peak %.2f\n", s.name, now ? "AFTER" : "BEFORE", 10 * std::log10 (e / (2.0 * L.size()) + 1e-20), m);
            writeWav (base + s.name + (s.noise > 0 ? "" : now ? " AFTER" : " BEFORE") + ".wav", L, R, fs);
        }
    return 0;
}
