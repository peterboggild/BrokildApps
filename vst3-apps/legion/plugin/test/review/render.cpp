// LEGION review 2026-12-30 - before/after WAVs for listening.
//
// A synthetic singer (voice.h) sings short phrases with vowel changes,
// vibrato, jitter, breath and consonants; each is put through the SHIPPED
// engine ("BEFORE") and through the prototype with the proposed changes
// ("AFTER": harmonic-point envelope, sibilant band left in place, humanise
// rebuilt). Synthetic on purpose: no recording of the owner's was touched.

#include "../../engine/legion_harmonizer.h"
#include "proto/proto_harmonizer.h"
#include "voice.h"

#include <string>

using namespace rv;

namespace
{

struct Note { double t, dur, f0; int vowel; bool s; bool tt; };   // s / t = consonant before the note

Vowel vowelOf (int i) { return i == 0 ? vowelA() : (i == 1 ? vowelI() : (i == 2 ? vowelU() : vowelE())); }

struct PhraseOpts { double breath = 0.025; double subharm = 0; double clip = 0; double vibCents = 35; double formantQ = 1.0; uint32_t seed = 3; };

void singPhrase (std::vector<float>& out, const std::vector<Note>& notes, double total, double fs, const PhraseOpts& po)
{
    const int n = (int) (total * fs);
    std::vector<double> f0 ((size_t) n, 0.0), F[5], B[5], gate ((size_t) n, 0.0);
    for (auto& v : F) v.assign ((size_t) n, 0.0);
    for (auto& v : B) v.assign ((size_t) n, 0.0);
    Rng rng (po.seed);

    //  formant tracks: hold each note's vowel, glide 70 ms into the next
    {
        int cur = notes.empty() ? 0 : notes[0].vowel;
        Vowel a = vowelOf (cur), b = a; double tChange = -1;
        size_t ni = 0;
        for (int i = 0; i < n; ++i)
        {
            const double t = i / fs;
            while (ni < notes.size() && t >= notes[ni].t - 0.03) { a = b; b = vowelOf (notes[ni].vowel); tChange = t; ++ni; }
            const double u = tChange < 0 ? 1.0 : std::min (1.0, (t - tChange) / 0.07);
            const double w = u * u * (3 - 2 * u);
            for (int j = 0; j < 5; ++j) { F[j][(size_t) i] = (a.F[j] + w * (b.F[j] - a.F[j])) * po.formantQ; B[j][(size_t) i] = (a.B[j] + w * (b.B[j] - a.B[j])) * po.formantQ; }
        }
    }
    //  pitch: scoop up into each note, vibrato arriving after 180 ms, jitter per cycle
    for (const Note& nt : notes)
    {
        const int a = (int) (nt.t * fs), b = std::min (n, (int) ((nt.t + nt.dur) * fs));
        const double rate = 5.2 + 0.6 * rng.u01();
        for (int i = a; i < b; ++i)
        {
            const double t = (i - a) / fs;
            const double scoop = -45.0 * std::exp (-t / 0.035);
            const double vd = std::min (1.0, std::max (0.0, (t - 0.18) / 0.25));
            const double vib = po.vibCents * vd * std::sin (2 * kPi * rate * t);
            f0[(size_t) i] = nt.f0 * std::pow (2.0, (scoop + vib) / 1200.0);
            const double e = std::min (1.0, std::min (t / 0.025, (nt.dur - t) / 0.06));
            gate[(size_t) i] = std::max (0.0, e);
        }
    }
    //  jitter: a slow random walk plus per-cycle noise
    {
        double walk = 0, cyc = 0; int left = 0;
        for (int i = 0; i < n; ++i)
        {
            if (f0[(size_t) i] <= 0) continue;
            if (left-- <= 0) { cyc = 0.004 * rng.gauss(); left = (int) (fs / f0[(size_t) i]); }
            walk += 0.0005 * rng.gauss() - 0.002 * walk;
            f0[(size_t) i] *= 1.0 + cyc + 0.01 * walk;
        }
    }

    //  source
    std::vector<double> src ((size_t) n, 0.0);
    double ph = 0;
    for (int i = 0; i < n; ++i)
    {
        const double f = f0[(size_t) i];
        if (f <= 0) continue;
        ph += 2 * kPi * f / fs;
        if (ph > 2 * kPi * 64) ph -= 2 * kPi * 64;
        const int K = std::max (1, (int) (0.45 * fs / f));
        const double c1 = std::cos (ph), s1 = std::sin (ph);
        double ck = 1, sk = 0, acc = 0;
        for (int k = 1; k <= K; ++k)
        {
            const double cn = ck * c1 - sk * s1; sk = sk * c1 + ck * s1; ck = cn;
            const double edge = std::min (1.0, (double) (K - k + 1) / (0.1 * K + 1.0));
            acc += edge * ck / k;
        }
        double x = acc;
        if (po.subharm > 0) x *= 1.0 + po.subharm * std::cos (0.5 * ph);
        x += po.breath * 3.0 * rng.gauss() * (0.6 + 0.4 * std::cos (ph));
        src[(size_t) i] = x * gate[(size_t) i];
    }
    //  tract, coefficients refreshed every 32 samples
    Reson r[5];
    out.assign ((size_t) n, 0.0f);
    for (int i = 0; i < n; ++i)
    {
        if ((i & 31) == 0)
            for (int j = 0; j < 5; ++j)
            {
                const double y1 = r[j].y1, y2 = r[j].y2;
                r[j].set (F[j][(size_t) i], B[j][(size_t) i], fs);
                r[j].y1 = y1; r[j].y2 = y2;
            }
        double y = src[(size_t) i];
        for (int j = 0; j < 5; ++j) y = r[j].tick (y);
        out[(size_t) i] = (float) y;
    }
    if (po.clip > 0)
    {
        double pkc = 1e-12; for (float v : out) pkc = std::max (pkc, (double) std::abs (v));
        for (float& v : out) v = (float) (pkc * std::tanh (po.clip * v / pkc));
    }

    //  consonants
    double pk0 = 1e-12; for (float v : out) pk0 = std::max (pk0, (double) std::abs (v));
    for (const Note& nt : notes)
    {
        if (nt.s)
        {
            const int d = (int) (0.11 * fs), a = (int) (nt.t * fs) - d + (int) (0.015 * fs);
            std::vector<float> s; bandNoise (s, d, fs, 6800, 3200, 1.0, (uint32_t) (a + 1));
            for (int i = 0; i < d; ++i)
                if (a + i >= 0 && a + i < n)
                {
                    const double e = std::min (1.0, std::min (i / (0.02 * fs), (d - i) / (0.02 * fs)));
                    out[(size_t) (a + i)] += (float) (0.30 * pk0 * e * s[(size_t) i]);
                }
        }
        if (nt.tt)
        {
            const int d = (int) (0.012 * fs), a = (int) (nt.t * fs) - (int) (0.03 * fs);
            std::vector<float> s; bandNoise (s, d, fs, 5000, 5000, 1.0, (uint32_t) (a + 7));
            for (int i = 0; i < d; ++i)
                if (a + i >= 0 && a + i < n)
                    out[(size_t) (a + i)] += (float) (0.6 * pk0 * std::exp (-i / (0.003 * fs)) * s[(size_t) i]);
        }
    }
    //  normalise to -12 dBFS peak
    double pk = 1e-12; for (float v : out) pk = std::max (pk, (double) std::abs (v));
    for (float& v : out) v = (float) (v * 0.25 / pk);
}

struct VoiceSet { int count; double semis[4]; double pan[4]; double formant[4]; };

template <class Harm, class Par>
void harmonise (const std::vector<float>& in, double fs, const VoiceSet& vs, double humanize, int detail,
                std::vector<float>& hl, std::vector<float>& hr, std::vector<float>& dry)
{
    Harm h; h.setDetail (detail); h.prepare (fs, 256);
    Par p;
    for (int v = 0; v < vs.count; ++v)
    {
        p.v[v].on = true; p.v[v].semitones = (float) vs.semis[v]; p.v[v].pan = (float) vs.pan[v];
        p.v[v].formant = (float) vs.formant[v];
    }
    p.humanize = (float) humanize;
    const int n = (int) in.size(), lat = h.latencySamples(), total = n + lat + 256;
    std::vector<float> x ((size_t) total, 0.0f), L ((size_t) total), R ((size_t) total), dl ((size_t) total), dr ((size_t) total);
    std::copy (in.begin(), in.end(), x.begin());
    for (int i = 0; i < total; i += 256)
    {
        const int m = std::min (256, total - i);
        h.process (p, x.data() + i, x.data() + i, m, L.data() + i, R.data() + i, dl.data() + i, dr.data() + i);
    }
    hl.assign (L.begin() + lat, L.begin() + lat + n);
    hr.assign (R.begin() + lat, R.begin() + lat + n);
    dry = in;
}

void setProposed (bool on)
{
    proto::opt() = proto::Opt();
    if (on)
    {
        proto::opt().envMode = 2;
        proto::opt().voicingAbs = true;
        proto::opt().unvoicedMode = 2;
        proto::opt().humanMode = 1;
    }
}

void pair (const std::string& dir, const std::string& name, const std::vector<float>& lead, double fs,
           const VoiceSet& vs, double hum, double leadGain, double harmGain, int detail = 1)
{
    for (int after = 0; after < 2; ++after)
    {
        std::vector<float> hl, hr, dry;
        if (after) { setProposed (true); harmonise<proto::Harmonizer, proto::Params> (lead, fs, vs, hum, detail, hl, hr, dry); }
        else       harmonise<legion::Harmonizer, legion::Params> (lead, fs, vs, hum, detail, hl, hr, dry);
        std::vector<float> L (lead.size()), R (lead.size());
        for (size_t i = 0; i < lead.size(); ++i)
        {
            L[i] = (float) (leadGain * dry[i] + harmGain * hl[i]);
            R[i] = (float) (leadGain * dry[i] + harmGain * hr[i]);
        }
        writeWav (dir + "/" + name + (after ? " AFTER.wav" : " BEFORE.wav"), L, R, (int) fs);
    }
    setProposed (false);
}

} // namespace

void renderAll (const std::string& dir, double fs)
{
    //  1. a male phrase
    const std::vector<Note> male = {
        { 0.30, 0.70, 110.0, 0, false, false }, { 1.05, 0.55, 123.5, 3, false, true }, { 1.65, 0.60, 130.8, 1, true, false },
        { 2.35, 0.50, 146.8, 0, false, true },  { 2.90, 1.30, 164.8, 2, false, false }, { 4.35, 1.40, 130.8, 0, true, false } };
    std::vector<float> m;
    singPhrase (m, male, 6.2, fs, PhraseOpts());
    writeWav (dir + "/1 male lead (synthetic).wav", m, m, (int) fs);
    pair (dir, "1a male, one voice +7 st, harmony solo", m, fs, { 1, { 7 }, { 0 }, { 0 } }, 0.0, 0.0, 1.4);
    pair (dir, "1b male, one voice +12 st, harmony solo", m, fs, { 1, { 12 }, { 0 }, { 0 } }, 0.0, 0.0, 1.4);
    pair (dir, "1c male, one voice -12 st, harmony solo (SMOOTH)", m, fs, { 1, { -12 }, { 0 }, { 0 } }, 0.0, 0.0, 1.4, 2);
    pair (dir, "1d male, FORMANT -4 st only (bigger body), solo", m, fs, { 1, { 0 }, { 0 }, { -4 } }, 0.0, 0.0, 1.4);
    pair (dir, "1e male, lead + four voices (-12 +4 +7 +12), HUMANISE 60", m, fs,
          { 4, { -12, 4, 7, 12 }, { -0.5, 0.4, -0.3, 0.6 }, { 0, 0, 0, 0 } }, 0.6, 0.8, 0.55);
    pair (dir, "1f male, lead + two unison doubles hard L-R, HUMANISE 100", m, fs,
          { 2, { 0, 0 }, { -1, 1 }, { 0, 0 } }, 1.0, 0.7, 0.7);

    //  2. a female phrase
    const std::vector<Note> fem = {
        { 0.30, 0.65, 329.6, 0, false, false }, { 1.00, 0.55, 392.0, 1, true, false }, { 1.60, 0.60, 440.0, 3, false, true },
        { 2.30, 1.30, 523.3, 0, false, false }, { 3.75, 1.40, 392.0, 2, true, false } };
    std::vector<float> f;
    PhraseOpts fo; fo.formantQ = 1.17; fo.vibCents = 45; fo.seed = 9;
    singPhrase (f, fem, 5.6, fs, fo);
    writeWav (dir + "/2 female lead (synthetic).wav", f, f, (int) fs);
    pair (dir, "2a female, one voice +4 st, harmony solo", f, fs, { 1, { 4 }, { 0 }, { 0 } }, 0.0, 0.0, 1.4);
    pair (dir, "2b female, one voice -5 st, harmony solo", f, fs, { 1, { -5 }, { 0 }, { 0 } }, 0.0, 0.0, 1.4);
    pair (dir, "2c female, one voice -12 st, harmony solo", f, fs, { 1, { -12 }, { 0 }, { 0 } }, 0.0, 0.0, 1.4);
    pair (dir, "2d female, lead + three voices (-5 +4 +7), HUMANISE 60", f, fs,
          { 3, { -5, 4, 7 }, { -0.5, 0.5, 0.0 }, { 0, 0, 0 } }, 0.6, 0.8, 0.6);

    //  3. sibilants and stops: "sa ta si su"
    const std::vector<Note> sib = {
        { 0.40, 0.45, 196.0, 0, true, false }, { 1.00, 0.40, 196.0, 0, false, true }, { 1.60, 0.45, 220.0, 1, true, false },
        { 2.25, 0.45, 246.9, 2, true, false }, { 2.90, 0.40, 220.0, 3, false, true }, { 3.50, 0.80, 196.0, 0, true, false } };
    std::vector<float> s;
    PhraseOpts so; so.seed = 5;
    singPhrase (s, sib, 4.7, fs, so);
    writeWav (dir + "/3 consonants lead (synthetic).wav", s, s, (int) fs);
    pair (dir, "3a consonants, one voice +7 st, harmony solo", s, fs, { 1, { 7 }, { 0 }, { 0 } }, 0.0, 0.0, 1.4);
    pair (dir, "3b consonants, one voice +12 st, harmony solo", s, fs, { 1, { 12 }, { 0 }, { 0 } }, 0.0, 0.0, 1.4);

    //  4. a rough, clipped voice
    const std::vector<Note> scr = { { 0.30, 1.20, 246.9, 0, false, false }, { 1.65, 1.40, 293.7, 3, false, false }, { 3.20, 1.50, 220.0, 0, false, false } };
    std::vector<float> c;
    PhraseOpts co; co.subharm = 0.55; co.breath = 0.08; co.clip = 4.0; co.vibCents = 15; co.seed = 13;
    singPhrase (c, scr, 5.0, fs, co);
    writeWav (dir + "/4 rough voice lead (synthetic).wav", c, c, (int) fs);
    pair (dir, "4a rough voice, one voice +7 st, harmony solo", c, fs, { 1, { 7 }, { 0 }, { 0 } }, 0.0, 0.0, 1.4);
    pair (dir, "4b rough voice, one voice -5 st, harmony solo", c, fs, { 1, { -5 }, { 0 }, { 0 } }, 0.0, 0.0, 1.4);
    std::printf ("wrote WAVs to %s\n", dir.c_str());
}
