// MIXALOT: GUITAR - the sources (DE_FAMILY 1). Peter's list, in his order and
// never grown in the middle (a choice's stored value is a fraction of its
// list): CLEAN, CRUNCH, GAIN, FUZZ, ACOUSTIC, BASS CLEAN, BASS DRIVE, BASS
// DISTORTION. The same tables as the drums' (de_sources.cpp): four named bands
// with the ranges that make sense on THAT sound, a STANDARD and four presets,
// and factory RIGS (one preset per source). No pitch search (chords): FIND is
// SET LEVEL here.
//
// The moves are the common mixing advice for amped guitars and basses: a
// high-pass under the instrument, the mud at 200-500 Hz taken down, presence
// at 2-4 kHz, the fizz of an amp's distortion at 5-9 kHz cut narrow (or the
// low-pass), a fuzz's low bloom held back; on bass the fundamental, a growl at
// 600 Hz-1.2 kHz and the string click at 2-5 kHz. STARTING POINTS - every rig
// sounds different.

#include "de_sources.h"

#if DE_FAMILY == 1

#include <cstdlib>
#include <cstring>

namespace de
{
    namespace
    {
        //  every STANDARD carries the whole compressor and gate, so a preset
        //  only has to say what it changes
        const SourceDef kSources[kNumSources] =
        {
            { "CLEAN", "CLEAN",
              { { "LOW", 60, 300 }, { "MUD", 200, 900 }, { "PRESENCE", 1500, 6000 }, { "SPARKLE", 5000, 16000 } },
              0, 0, 0,
              "hpf=80 hpfs=1 b1t=1 b1f=150 b1g=0 b1q=1.0 b2f=350 b2g=-2 b2q=1.2 b3f=3000 b3g=1.5 b3q=1.0 "
              "b4t=0 b4f=9000 b4g=2 b4q=0.7 comp=1 cthr=-20 crat=2.5 catk=15 crel=150 cknee=8 cmake=1 csc=80 cauto=1 "
              "gthr=-55 grange=12 gatk=1 ghold=80 grel=250 gkeylo=100 gkeyhi=8000" },

            { "CRUNCH", "CRUNCH",
              { { "LOW", 70, 300 }, { "MUD", 200, 900 }, { "BITE", 1200, 5000 }, { "FIZZ", 4000, 12000 } },
              0, 0, 0,
              "hpf=90 hpfs=1 lpf=13000 lpfs=1 b1t=1 b1f=120 b1g=0 b1q=1.0 b2f=450 b2g=-2.5 b2q=1.4 b3f=2500 b3g=1.5 b3q=1.2 "
              "b4t=1 b4f=7000 b4g=-2 b4q=2.0 comp=1 cthr=-20 crat=2.5 catk=20 crel=150 cknee=8 cmake=1 csc=100 cauto=1 "
              "gthr=-55 grange=15 gatk=1 ghold=60 grel=200 gkeylo=120 gkeyhi=6000" },

            { "GAIN", "GAIN",
              { { "CHUG", 70, 250 }, { "MUD", 200, 800 }, { "PRESENCE", 1500, 5000 }, { "FIZZ", 5000, 12000 } },
              0, 0, 0,
              "hpf=100 hpfs=2 lpf=11000 lpfs=1 b1t=1 b1f=110 b1g=0 b1q=1.2 b2f=400 b2g=-3 b2q=1.4 b3f=3000 b3g=1.5 b3q=1.2 "
              "b4t=1 b4f=7500 b4g=-3 b4q=2.5 comp=1 cthr=-16 crat=2 catk=25 crel=150 cknee=10 cmake=0.5 csc=150 cauto=1 "
              "gate=1 gthr=-50 grange=20 gatk=0.5 ghold=40 grel=120 gkeylo=150 gkeyhi=5000" },

            { "FUZZ", "FUZZ",
              { { "BLOOM", 60, 300 }, { "MUD", 200, 900 }, { "BITE", 1000, 4500 }, { "FIZZ", 3500, 10000 } },
              0, 0, 0,
              "hpf=70 hpfs=1 lpf=10000 lpfs=1 b1t=1 b1f=150 b1g=-1.5 b1q=1.0 b2f=500 b2g=-1.5 b2q=1.2 b3f=2000 b3g=1.5 b3q=1.0 "
              "b4t=1 b4f=6000 b4g=-3 b4q=1.8 comp=1 cthr=-18 crat=2 catk=30 crel=200 cknee=10 cmake=0.5 csc=100 cauto=1 "
              "gthr=-50 grange=12 gatk=1 ghold=80 grel=250 gkeylo=100 gkeyhi=5000" },

            { "ACOUSTIC", "ACOUSTIC",
              { { "BOOM", 70, 300 }, { "BOX", 250, 1200 }, { "STRING", 2000, 7000 }, { "AIR", 6000, 16000 } },
              0, 0, 0,
              "hpf=80 hpfs=1 b1t=1 b1f=180 b1g=-2.5 b1q=1.6 b2f=600 b2g=-2 b2q=1.6 b3f=4000 b3g=1 b3q=1.0 "
              "b4t=0 b4f=10000 b4g=2.5 b4q=0.7 comp=1 cthr=-22 crat=3 catk=10 crel=120 cknee=8 cmake=2 csc=100 cauto=1 "
              "gthr=-60 grange=10 gatk=1 ghold=100 grel=300 gkeylo=100 gkeyhi=10000" },

            { "BASS CLEAN", "BASS CLN",
              { { "SUB", 30, 100 }, { "MUD", 120, 500 }, { "GROWL", 500, 1500 }, { "CLICK", 1800, 6000 } },
              0, 0, 0,
              "hpf=30 hpfs=1 lpf=10000 lpfs=1 b1t=0 b1f=70 b1g=1 b1q=0.7 b2f=250 b2g=-2 b2q=1.2 b3f=800 b3g=1 b3q=1.2 "
              "b4t=1 b4f=2800 b4g=1 b4q=1.2 comp=1 cthr=-22 crat=4 catk=20 crel=120 cknee=6 cmake=3 csc=40 cauto=1 "
              "gthr=-60 grange=10 gatk=1 ghold=100 grel=300 gkeylo=40 gkeyhi=4000" },

            { "BASS DRIVE", "BASS DRV",
              { { "SUB", 30, 100 }, { "MUD", 120, 500 }, { "GROWL", 500, 1500 }, { "FIZZ", 2500, 8000 } },
              0, 0, 0,
              "hpf=35 hpfs=1 lpf=8000 lpfs=1 b1t=0 b1f=80 b1g=1 b1q=0.7 b2f=300 b2g=-2.5 b2q=1.2 b3f=900 b3g=1.5 b3q=1.2 "
              "b4t=1 b4f=4500 b4g=-2 b4q=1.5 comp=1 cthr=-20 crat=4 catk=20 crel=120 cknee=6 cmake=2.5 csc=40 cauto=1 "
              "gthr=-55 grange=12 gatk=1 ghold=80 grel=250 gkeylo=40 gkeyhi=4000" },

            { "BASS DISTORTION", "BASS DST",
              { { "SUB", 30, 100 }, { "MUD", 150, 600 }, { "GROWL", 500, 1800 }, { "FIZZ", 2500, 9000 } },
              0, 0, 0,
              "hpf=35 hpfs=2 lpf=7000 lpfs=2 b1t=0 b1f=80 b1g=1.5 b1q=0.7 b2f=350 b2g=-3 b2q=1.4 b3f=1000 b3g=1.5 b3q=1.2 "
              "b4t=1 b4f=5000 b4g=-4 b4q=2.0 comp=1 cthr=-18 crat=3 catk=25 crel=150 cknee=8 cmake=1.5 csc=40 cauto=1 "
              "gate=1 gthr=-50 grange=15 gatk=0.5 ghold=60 grel=150 gkeylo=40 gkeyhi=4000" },
        };

        //  ---- the presets; the first is always STANDARD ---------
        const Preset kClean[] = {
            { "STANDARD", "" },
            { "SPARKLE", "hpf=100 b3f=3500 b3g=2.5 b4f=10000 b4g=4" },
            { "WARM", "b1f=180 b1g=2 b3g=-1 b4g=-2 lpf=9000 lpfs=1 cmake=-0.1" },
            { "FUNK", "hpf=120 b2f=400 b2g=-4 b3f=2500 b3g=3 cthr=-26 crat=4 catk=5 crel=80 cmake=4 tran=1 tatk=0.3" },
            { "AMBIENT", "b3g=-1 b4g=1 cthr=-24 crat=3 catk=30 crel=300 cmake=2 tran=1 tatk=-0.4 tsus=0.3" },
        };
        const Preset kCrunch[] = {
            { "STANDARD", "" },
            { "CLASSIC ROCK", "b1f=150 b1g=1 b2f=500 b2g=-2 b3f=2000 b3g=2.5 b4g=-1" },
            { "TIGHT", "hpf=120 hpfs=2 b1g=-1 b2f=400 b2g=-4 b3f=3000 b3g=2 gate=1" },
            { "VINTAGE", "hpf=80 lpf=9000 lpfs=2 b1f=200 b1g=1.5 b3f=1800 b3g=1 b4g=-3 crat=2 catk=30 cmake=-0.4" },
            { "INDIE", "hpf=110 b1g=-2 b2f=600 b2g=-1 b3f=3500 b3g=2.5 b4f=9000 b4g=0" },
        };
        const Preset kGain[] = {
            { "STANDARD", "" },
            { "MODERN METAL", "hpf=120 b1f=90 b1g=1.5 b2f=500 b2g=-4 b2q=1.8 b3f=3500 b3g=2 b4f=7000 b4g=-4 b4q=3 gthr=-45 grange=30" },
            { "TIGHT RHYTHM", "hpf=130 b1g=-1 b2f=350 b2g=-4 b3f=2500 b3g=2 tran=1 tatk=0.25 tsus=-0.2 cmake=2.2" },
            { "THICK", "hpf=85 b1f=140 b1g=2 b2g=-2 b3f=2200 b3g=1 b4g=-2 cmake=-1" },
            { "LEAD", "hpf=110 b1g=-2 b2f=600 b2g=-1 b3f=1800 b3g=2.5 b3q=0.9 b4f=8000 b4g=-2 gate=0 cthr=-22 crat=3 catk=15 crel=200 cmake=5.4" },
        };
        const Preset kFuzz[] = {
            { "STANDARD", "" },
            { "STONER", "hpf=50 b1f=100 b1g=1 b2f=700 b2g=1 b3g=0 b4f=5000 b4g=-4 lpf=8000" },
            { "VINTAGE", "hpf=90 b1g=-2 b2f=800 b2g=1.5 b3f=1500 b3g=1 lpf=7500 lpfs=2" },
            { "TAMED FIZZ", "b4f=5000 b4g=-6 b4q=1.2 lpf=8000 lpfs=2" },
            { "SPLATTER", "hpf=100 b1g=-3 b3f=2800 b3g=3 b4g=-1 gate=1 gthr=-42 grange=24" },
        };
        const Preset kAcoustic[] = {
            { "STANDARD", "" },
            { "STRUMMED", "hpf=100 b1f=200 b1g=-3.5 b2f=500 b2g=-3 b3f=5000 b3g=2 b4g=3 cthr=-26 crat=4 catk=8 cmake=4" },
            { "FINGERPICKED", "hpf=70 b1g=-1.5 b2g=-1 b3f=3000 b3g=1.5 b4g=2 crat=2.5 catk=15 tran=1 tatk=0.2" },
            { "BRIGHT POP", "hpf=120 hpfs=2 b1f=200 b1g=-4 b2f=700 b2g=-3 b3f=5000 b3g=3 b4f=12000 b4g=4 cthr=-26 crat=4 catk=10 cmake=4" },
            { "NATURAL", "hpf=60 b1g=-1 b2g=-1 b3g=0 b4g=1 cthr=-18 crat=2 catk=20 crel=200 cmake=1" },
        };
        const Preset kBassClean[] = {
            { "STANDARD", "" },
            { "ROUND", "b1g=2 b3g=-1 b4g=-2 lpf=5000" },
            { "PICK", "b2g=-3 b3f=900 b3g=2 b4f=3000 b4g=3 tran=1 tatk=0.25" },
            { "MOTOWN", "b1t=1 b1f=90 b1g=2 b1q=1.0 b3g=0 b4g=-3 lpf=4000 lpfs=2 crat=3 catk=30" },
            { "MODERN", "hpf=35 hpfs=2 b1f=55 b1g=2 b2f=300 b2g=-3 b3f=1000 b3g=1.5 b4f=4000 b4g=2 cthr=-26 crat=6 catk=15 cmake=5" },
        };
        const Preset kBassDrive[] = {
            { "STANDARD", "" },
            { "ROCK", "b2f=350 b3f=800 b3g=2 b4g=-1" },
            { "GROWL", "b3f=700 b3g=3 b3q=1.0 b4g=-3" },
            { "TIGHT", "hpf=45 hpfs=2 b1g=0 b2g=-4 b3g=1 lpf=6000 tran=1 tatk=0.2 tsus=-0.2" },
            { "VINTAGE", "b1t=1 b1f=90 b1g=2 b1q=1.0 b3g=1 b4g=-4 lpf=5000 lpfs=2 crat=3 catk=30" },
        };
        const Preset kBassDist[] = {
            { "STANDARD", "" },
            { "METAL", "b1g=2 b2f=400 b2g=-4 b3f=1200 b3g=2 b4f=6000 b4g=-5" },
            { "FUZZ", "b1g=1 b3f=800 b3g=2.5 b4f=4000 b4g=-5 lpf=6000" },
            { "TIGHT", "hpf=45 b1g=1 b2g=-5 b3g=1 tran=1 tatk=0.2 tsus=-0.3" },
            { "DIRTY", "b2g=-1 b3f=1500 b3g=3 b4g=-2 lpf=9000" },
        };

        struct List { const Preset* p; int n; };
        #define DE_LIST(a) { a, (int) (sizeof (a) / sizeof (a[0])) }
        const List kLists[kNumSources] = {
            DE_LIST (kClean), DE_LIST (kCrunch), DE_LIST (kGain), DE_LIST (kFuzz),
            DE_LIST (kAcoustic), DE_LIST (kBassClean), DE_LIST (kBassDrive), DE_LIST (kBassDist),
        };
        #undef DE_LIST

        //  ---- the factory RIGS: one preset per source ------------------------
        //  order: CLEAN, CRUNCH, GAIN, FUZZ, ACOUSTIC, BASS CLEAN, BASS DRIVE, BASS DISTORTION
        const Kit kKits[] = {
            { "STANDARD", { "STANDARD", "STANDARD", "STANDARD", "STANDARD", "STANDARD", "STANDARD", "STANDARD", "STANDARD" } },
            { "CLASSIC ROCK", { "WARM", "CLASSIC ROCK", "THICK", "VINTAGE", "STRUMMED", "ROUND", "ROCK", "DIRTY" } },
            { "MODERN METAL", { "SPARKLE", "TIGHT", "MODERN METAL", "TAMED FIZZ", "BRIGHT POP", "MODERN", "TIGHT", "METAL" } },
            { "STONER", { "WARM", "VINTAGE", "THICK", "STONER", "NATURAL", "ROUND", "GROWL", "FUZZ" } },
            { "INDIE", { "SPARKLE", "INDIE", "TIGHT RHYTHM", "SPLATTER", "FINGERPICKED", "PICK", "VINTAGE", "TIGHT" } },
        };
    }

    const SourceDef& source (int s) { return kSources[s < 0 ? 0 : (s >= kNumSources ? kNumSources - 1 : s)]; }

    int numPresets (int s) { return kLists[s < 0 || s >= kNumSources ? 0 : s].n; }
    const Preset& preset (int s, int i)
    {
        const auto& l = kLists[s < 0 || s >= kNumSources ? 0 : s];
        return l.p[i < 0 ? 0 : (i >= l.n ? l.n - 1 : i)];
    }

    bool applyText (Params& p, const char* text, std::string* err)
    {
        const char* c = text;
        while (*c)
        {
            while (*c == ' ') ++c;
            if (! *c) break;
            const char* eq = std::strchr (c, '=');
            if (eq == nullptr) { if (err) *err = std::string ("no '=' in: ") + c; return false; }
            const std::string id (c, (size_t) (eq - c));
            char* end = nullptr;
            const float v = std::strtof (eq + 1, &end);
            if (end == eq + 1) { if (err) *err = "no value for " + id; return false; }
            if (! setById (p, id.c_str(), v)) { if (err) *err = "unknown parameter " + id; return false; }
            c = end;
        }
        return true;
    }

    Params presetParams (int s, int i)
    {
        Params p;
        p.source = (float) (s < 0 ? 0 : (s >= kNumSources ? kNumSources - 1 : s));
        applyText (p, source (s).standard);
        applyText (p, preset (s, i).values);
        return p;
    }

    int presetIndex (int s, const char* name)
    {
        for (int i = 0; i < numPresets (s); ++i) if (std::strcmp (preset (s, i).name, name) == 0) return i;
        return -1;
    }

    int numKits() { return (int) (sizeof (kKits) / sizeof (kKits[0])); }
    const Kit& kit (int i) { return kKits[i < 0 ? 0 : (i >= numKits() ? numKits() - 1 : i)]; }
}

#endif
