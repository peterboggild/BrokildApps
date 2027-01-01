//  syrender <folder> - the demo clips of stage 1: ten riffs on the plain instrument.
#include "harness.h"
#include <string>
#include <sstream>
using namespace th; using namespace sy;

struct Riff { const char* name; double bpm; const char* pat; int bars; bool kick;
              float wave, cut0, cut1, res0, res1, env0, env1, dec0, dec1, accent; };

//  A step: note name + octave (C2 = MIDI 36), then a = accent, s = slide into the next step; "." = rest.
static const Riff RIFFS[] = {
 { "the plain line, cutoff opening",        128, "A1 A1a A2 A1 . A1s A2a A1 G1 A1a . A2s A1 A1 C2a A1",        8, false, 0.0f, 0.12f, 0.75f, 0.80f, 0.80f, 0.50f, 0.50f, 0.30f, 0.30f, 0.7f },
 { "the square, decay growing",             124, "E1 E2 E1a E1 G1s A1 E1 E2a . E1 D2s E2 E1a E1 B1 D2",        8, false, 1.0f, 0.30f, 0.30f, 0.70f, 0.70f, 0.70f, 0.70f, 0.05f, 0.85f, 0.7f },
 { "accents in rows",                       135, "C2 C2a C2a C2a C2 . D#2a D#2a C2 C2 G1a G1a G1a A#1 C2 .",   8, false, 0.0f, 0.22f, 0.30f, 0.90f, 0.90f, 0.40f, 0.40f, 0.20f, 0.20f, 1.0f },
 { "slides and octaves",                    122, "D1s D2s D1 D1 F1s F2 D1s C2s D2 D1 A1s A2s G2 D1 C2s D2",    8, false, 0.3f, 0.35f, 0.45f, 0.65f, 0.65f, 0.55f, 0.55f, 0.35f, 0.35f, 0.6f },
 { "resonance from none to full",           130, "A1 A1 A2a A1 C2 A1s G2 A1 A1a A1 E2 A1 G1s A1 A2a A1",       8, false, 0.0f, 0.40f, 0.40f, 0.00f, 1.00f, 0.50f, 0.50f, 0.25f, 0.25f, 0.7f },
 { "env mod from none to full",             140, "F1 F1a . F1 G#1 F1 F2a F1s D#2 F1 . F1a C2 F1 F2s D#2",      8, false, 0.0f, 0.30f, 0.30f, 0.80f, 0.80f, 0.00f, 1.00f, 0.12f, 0.12f, 0.8f },
 { "dark and low",                          118, "C1 . C1a C1 C2s C1 . C1 D#1a C1 . C1s G1 C1 A#0a C1",        8, false, 0.7f, 0.04f, 0.30f, 0.85f, 0.85f, 0.45f, 0.45f, 0.40f, 0.40f, 0.8f },
 { "wide open, screaming",                  145, "A1a A1 A2a A1s C3 A1a A1 G2a A1 A1a A2s E2 A1a A1 C2a D2",   8, false, 0.0f, 0.55f, 1.00f, 1.00f, 1.00f, 0.90f, 0.90f, 0.20f, 0.20f, 1.0f },
 { "with a kick, cutoff rising and falling", 132, ". A1 A1a A1 . A1s C2 A1a . G1 A1a A1 . A1s E2a D2",          16, true,  0.0f, 0.15f, 0.80f, 0.82f, 0.82f, 0.55f, 0.55f, 0.25f, 0.25f, 0.8f },
 { "with a kick, squelch",                  138, ". D1 D2a D1 . D1a D1s F1 . D1 C2a D2s . D1a A1a D1",         16, true,  1.0f, 0.20f, 0.60f, 0.95f, 0.95f, 0.75f, 0.75f, 0.10f, 0.35f, 1.0f },
};

static int parseNote (const std::string& t, bool& acc, bool& slide)
{
    static const int base[7] = { 9, 11, 0, 2, 4, 5, 7 };                 // A B C D E F G
    acc = slide = false; if (t == ".") return -1;
    size_t i = 0; int pc = base[t[i++] - 'A']; if (i < t.size() && t[i] == '#') { ++pc; ++i; }
    const int oct = t[i++] - '0'; for (; i < t.size(); ++i) { if (t[i] == 'a') acc = true; if (t[i] == 's') slide = true; }
    return 12 * (oct + 1) + pc;
}

int main (int argc, char** argv)
{
    const std::string dir = argc > 1 ? argv[1] : "."; const double SR = 48000; int idx = 0;
    for (const Riff& r : RIFFS) {
        ++idx;
        std::vector<std::string> steps; { std::istringstream is (r.pat); std::string t; while (is >> t) steps.push_back (t); }
        const double st = 15.0 / r.bpm; const int nSteps = r.bars * 16; const long n = (long) ((nSteps * st + 1.5) * SR);
        std::vector<Ev> ev;
        for (int s = 0; s < nSteps; ++s) {
            bool a, sl; const int note = parseNote (steps[(size_t) s % steps.size()], a, sl); if (note < 0) continue;
            ev.push_back ({ (long) (s * st * SR), 0, note, a ? 1.0f : 0.6f });
            ev.push_back ({ (long) ((s + (sl ? 1.12 : 0.5)) * st * SR), 1, note, 0 });
        }
        Engine e; e.prepare (SR); e.setParamValue (p_wave, r.wave); e.setParamValue (p_accent, r.accent);
        const bool arch = r.kick;                                        // with a kick: up and down again; otherwise one way
        auto y = render (e, ev, n, 64, r.bpm, [&] (long pos, Engine& en) {
            double t = std::min (1.0, pos / (nSteps * st * SR)); if (arch) t = 0.5 - 0.5 * std::cos (2 * PI * t);
            en.setParamValue (p_cutoff, (float) (r.cut0 + (r.cut1 - r.cut0) * t)); en.setParamValue (p_reso, (float) (r.res0 + (r.res1 - r.res0) * t));
            en.setParamValue (p_envmod, (float) (r.env0 + (r.env1 - r.env0) * t)); en.setParamValue (p_decay, 200.f * std::pow (10.f, (float) (r.dec0 + (r.dec1 - r.dec0) * t)));   /* the riffs give DECAY as it was before 270101, 0..1 */ });
        std::vector<float> L (y.size()), R (y.size());
        for (size_t i = 0; i < y.size(); ++i) L[i] = R[i] = 1.6f * y[i];
        if (r.kick) for (int s = 0; s < nSteps; s += 4) {                // a plain kick, so that the line is heard in its place
            const long at = (long) (s * st * SR); double ph = 0;
            for (long i = 0; i < (long) (0.32 * SR) && at + i < (long) L.size(); ++i) { const double t = i / SR; ph += (45 + 150 * std::exp (-t / 0.022)) / SR;
                const float k = (float) (0.62 * std::sin (2 * PI * ph) * std::exp (-t / 0.11) + 0.12 * std::exp (-t / 0.002) * ((i * 7919) % 13 - 6) / 6.0); L[(size_t) (at + i)] += k; R[(size_t) (at + i)] += k; }
        }
        double pk = 0; for (float x : L) pk = std::max (pk, (double) std::fabs (x)); if (pk > 0.97) for (size_t i = 0; i < L.size(); ++i) { L[i] = (float) (L[i] * 0.97 / pk); R[i] = L[i]; }
        char path[600]; std::snprintf (path, sizeof path, "%s/1-%02d %s - %.0f.wav", dir.c_str(), idx, r.name, r.bpm);
        writeWav (path, L, R, (int) SR); std::printf ("%s  peak %.2f rms %.1f dB\n", path, pk, db (rms (L)));
    }
    return 0;
}
