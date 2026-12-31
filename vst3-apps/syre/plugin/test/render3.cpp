/*  syrender3 <folder>: the listening set of the fifty later factory sounds.  Each plays four bars of a riff that suits it
    (eight riffs, in different keys and at different tempos), at the level the plug-in gives it, with the room's tail.
    Writes one WAV for each sound and index.json (name, group, description, tempo, key, riff, file, levels).
    "all" as a second word renders the first twelve as well.                                                        */
#include "soundrender.h"
#include <cstring>
#include <cctype>

using namespace sr;

/*  A riff is two bars of sixteenths, played twice.  A step is a note name with its octave (c1 = 24, so a1 = 33),
    "-" for a rest;  "!" behind it an accent,  "~" a slide into the next note,  "_" a note held for the whole step.   */
struct Riff { const char* name; const char* key; double bpm; const char* about; const char* steps; };
static const Riff RIFFS[] = {
    { "STRAIGHT",  "E minor",  128, "driving sixteenths with the octave on the off-beats",
      "e1 e1 e2! e1 e1 g1~ e1 e1 e1 e2 e1 d2! e1 e1 b1~ e1   e1 e1 e2! e1 e1 g1 e1 a1~ e1 e2 e1 e1 d2! e1 g1~ f#1" },
    { "JUMPS",     "G minor",  120, "octave jumps and gaps, for electro",
      "g1! - g2 - g1 g1 - a#1~ g1 - g2! - f1 - f2 g1   g1! - g2 - g1 g1 - d2~ c2 - g2! - a#1 - a1~ g1" },
    { "DUB",       "D minor",  100, "few long notes with room between them",
      "d1_ - - d1 - - f1!_ - - - d1 - a1_~ g1 - -   d1_ - - d1 - - c2!_ - - - a1 - f1_~ d1 - -" },
    { "ROLLING",   "F minor",  136, "a rolling line full of slides",
      "f1 g#1~ f1 c2! f1 d#2~ c2 f1 f1 g#1 a#1~ c2 f1! f2 d#2~ c2   f1 g#1~ f1 c2! f1 d#2~ f2 f1 c#2! c2~ a#1 g#1 f1 f1 d#1~ f1" },
    { "SYNCOPE",   "C minor",  112, "a syncopated figure that leaves the beat empty",
      "- c2 - c2! d#2 - c2 - - g1 a#1~ c2 - c2! - g1   - c2 - c2! d#2 - f2~ d#2 - g1 a#1 - c2!_ - a#1~ g1" },
    { "SLOW IRON", "A minor",   92, "slow and heavy, long notes and hard accents",
      "a0!_ - a0 - - a0 c1!_ - a0_ - - a0 e1!~ d1 - a0   a0!_ - a0 - - a0 c1!_ - g0_ - - g0 a#0!~ a0 - -" },
    { "FAST HARD", "B minor",  140, "fast, one note mostly, accents moving against the bar",
      "b0 b0 b0! b0 b0 b0! b0 b0 b0! b0 b0 d1 b0! b0 b0 f#1~   b0 b0 b0! b0 b0 b0! b0 b0 a1! b0 b0 d1 b0! b0 e1~ d1" },
    { "QUESTIONS", "F# minor", 124, "short phrases with a gap after each, for something to answer in",
      "f#1! f#1 a1~ f#1 - - - - c#2! b1 a1~ f#1 - - - -   f#1! f#1 a1~ b1 - - - - e2! c#2~ b1 a1 f#1 - - -" } };
static const int NRIFF = (int) (sizeof RIFFS / sizeof RIFFS[0]);

static std::vector<Ev> events (const Riff& r, int times, long& len)
{
    struct St { int note; bool acc, slide, held; }; std::vector<St> st; const char* p = r.steps;
    while (*p) {
        while (*p == ' ') ++p; if (! *p) break;
        St s { -1, false, false, false };
        if (*p == '-') ++p;
        else { static const int SEMI[7] = { 9, 11, 0, 2, 4, 5, 7 }; int n = SEMI[*p - 'a']; ++p; if (*p == '#') { ++n; ++p; } s.note = 24 + 12 * (*p - '1') + n; ++p;
               for (; *p && *p != ' '; ++p) { if (*p == '!') s.acc = true; if (*p == '~') s.slide = true; if (*p == '_') s.held = true; } }
        st.push_back (s);
    }
    std::vector<Ev> ev; const double q = 15.0 / r.bpm * SR; const int n = (int) st.size();
    for (int t = 0; t < times; ++t) for (int i = 0; i < n; ++i) { const St& s = st[(size_t) i]; if (s.note < 0) continue; const long k = (long) t * n + i;
        ev.push_back ({ (long) (k * q), 0, s.note, s.acc ? 1.0f : 0.6f });
        ev.push_back ({ (long) ((k + (s.slide ? DEMO_SLIDE_GATE : s.held ? 1.9 : DEMO_GATE)) * q), 1, s.note, 0 }); }
    len = (long) (times * n * q);
    return ev;
}

//  which riff suits which sound: by what the sound is made for; the rest by their group, in turn
static int riffFor (const FactorySound& s, int inGroup)
{
    struct { const char* sound; const char* riff; } own[] = {
        { "LONG REIGN", "DUB" }, { "SUB REGENT", "SLOW IRON" }, { "HIGH COURT", "JUMPS" }, { "SINGING STEEL", "ROLLING" }, { "FLAT IRON", "FAST HARD" },
        { "BLACK POWDER", "SLOW IRON" }, { "RAZOR EDICT", "FAST HARD" }, { "SLOW CORROSION", "DUB" }, { "PICKLE BATH", "ROLLING" },
        { "DUNGEON DUB", "DUB" }, { "ANVIL", "FAST HARD" }, { "UNDERTOW", "ROLLING" }, { "IRON LUNG", "SLOW IRON" },
        { "CAROUSEL", "STRAIGHT" }, { "DEPARTURE", "DUB" }, { "PILGRIM", "SYNCOPE" },
        { "LOW BATTERY", "SLOW IRON" }, { "LAST WORDS", "DUB" }, { "MISRULE", "FAST HARD" } };
    const char* want = nullptr; for (auto& o : own) if (std::strcmp (o.sound, s.name) == 0) want = o.riff;
    if (! want) {
        const std::string g = s.group;
        static const char* P[] = { "STRAIGHT", "ROLLING", "JUMPS", "SYNCOPE" }, *D[] = { "FAST HARD", "STRAIGHT", "JUMPS", "ROLLING" }, *E[] = { "SLOW IRON", "DUB", "STRAIGHT", "SYNCOPE" },
                          *W[] = { "SYNCOPE", "STRAIGHT", "JUMPS", "ROLLING" }, *A[] = { "QUESTIONS", "JUMPS", "QUESTIONS", "DUB" }, *F[] = { "ROLLING", "SYNCOPE", "STRAIGHT", "JUMPS" };
        const char** L = g == "PLAIN" ? P : g == "DIRTY" ? D : g == "DEEP" ? E : g == "WANDERING" ? W : g == "ANSWERING" ? A : F;
        want = L[inGroup % 4];
    }
    for (int i = 0; i < NRIFF; ++i) if (std::strcmp (RIFFS[i].name, want) == 0) return i;
    return 0;
}
static std::string js (const char* s) { std::string o; for (; *s; ++s) { if (*s == '"' || *s == '\\') o += '\\'; o += *s; } return o; }

int main (int argc, char** argv)
{
    if (argc < 2) { std::printf ("syrender3 <folder> [all]\n"); return 2; }
    const std::string dir = argv[1]; const bool all = argc > 2 && std::strcmp (argv[2], "all") == 0;
    static const char* FIRST[12] = { "FIRST PRESSING", "HOLLOW CROWN", "ETCHED", "AQUA REGIA", "UNDERCROFT", "LEAD ROOF", "PROCESSION", "SEVEN AGAINST FIVE", "COURT ECHO", "HERALD", "TARNISH", "LAST CHARGE" };
    std::string idx = "{\n  \"what\": \"Syre: the fifty later factory sounds, each on a riff that suits it. Four bars, then the tail.\",\n  \"riffs\": [\n";
    for (int i = 0; i < NRIFF; ++i) { char b[900]; std::snprintf (b, sizeof b, "    { \"riff\": \"%s\", \"key\": \"%s\", \"tempo\": %.0f, \"about\": \"%s\", \"steps\": \"%s\" }%s\n", RIFFS[i].name, RIFFS[i].key, RIFFS[i].bpm, js (RIFFS[i].about).c_str(), RIFFS[i].steps, i + 1 < NRIFF ? "," : ""); idx += b; }
    idx += "  ],\n  \"sounds\": [\n";
    int count = 0, used[16] = { 0 }; std::string group; int inGroup = 0; double worstPeak = 0; bool first = true;
    for (int i = 0; i < numSounds(); ++i) {
        const FactorySound& s = factorySound (i); bool old = false; for (auto f : FIRST) if (std::strcmp (f, s.name) == 0) old = true;
        if (group != s.group) { group = s.group; inGroup = 0; }
        if (old && ! all) continue;
        const int ri = riffFor (s, inGroup++); const Riff& r = RIFFS[ri]; ++used[ri];
        auto e = std::make_unique<Engine>(); e->prepare (SR); applySound (*e, i);
        long len = 0; std::vector<Ev> ev = events (r, 2, len); const long n = len + (long) (2.5 * SR);
        std::vector<float> R, L = render (*e, ev, n, 64, r.bpm, nullptr, &R);
        const float g = (float) std::pow (10.0, s.trimDb / 20.0); double pk = 0;
        for (size_t k = 0; k < L.size(); ++k) { L[k] = trimmed (L[k], g); R[k] = trimmed (R[k], g); pk = std::max (pk, (double) std::max (std::fabs (L[k]), std::fabs (R[k]))); }
        for (long k = 0; k < 2400; ++k) { const float f = k / 2400.f; L[(size_t) (n - 1 - k)] *= f; R[(size_t) (n - 1 - k)] *= f; }       // the end of the tail fades out
        worstPeak = std::max (worstPeak, pk); ++count;
        char file[300]; std::snprintf (file, sizeof file, "%02d %s - %s %.0f.wav", count, s.name, r.name, r.bpm);
        writeWav ((dir + "/" + file).c_str(), L, R, (int) SR);
        const double loud = db (loudest (L, R));
        char b[1400]; std::snprintf (b, sizeof b, "%s    { \"n\": %d, \"name\": \"%s\", \"group\": \"%s\", \"description\": \"%s\", \"riff\": \"%s\", \"key\": \"%s\", \"tempo\": %.0f, \"file\": \"%s\", \"seconds\": %.1f, \"peak\": %.3f, \"loudest200msDb\": %.1f }",
                                     first ? "" : ",\n", count, js (s.name).c_str(), s.group, js (s.about).c_str(), r.name, r.key, r.bpm, js (file).c_str(), n / SR, pk, loud);
        idx += b; first = false;
        std::printf ("%-44s  peak %.3f  loudest 200 ms %.1f dB\n", file, pk, loud);
    }
    idx += "\n  ]\n}\n";
    FILE* f = std::fopen ((dir + "/index.json").c_str(), "wb"); if (! f) { std::printf ("cannot write to %s\n", dir.c_str()); return 1; } std::fwrite (idx.data(), 1, idx.size(), f); std::fclose (f);
    std::printf ("%d sounds, highest peak %.3f; riffs used:", count, worstPeak); for (int i = 0; i < NRIFF; ++i) std::printf (" %s %d", RIFFS[i].name, used[i]); std::printf ("\n");
    return worstPeak <= 1.0 ? 0 : 1;
}
