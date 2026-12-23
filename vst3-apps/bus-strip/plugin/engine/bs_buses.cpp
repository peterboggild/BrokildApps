#include "bs_buses.h"

#include <cstdlib>
#include <cstring>

namespace bs
{
    namespace
    {
        //  ---- DRUMS ------------------------------------------------------------
        //  Written from common drum-bus practice: a little low shelf for weight,
        //  a dip where the kit's boxiness collects, presence for the stick, air
        //  for the cymbals, and a glue compressor whose attack lets the hits
        //  through. Thresholds are set by LISTEN; the presets say how hard it
        //  works (cgr, the target gain reduction on the hits), and every OUT is
        //  measured so flicking through them compares sounds, not levels.
        const Preset kDrums[] = {
            { "STANDARD", "out=-0.3" },
            { "ROCK GLUE",
              "b3f=4500 b3g=2 cgr=3 crat=4 catk=30 crel=100 trans=1 tatk=2 sat=1 sdrive=4 schar=0.3 out=-1.4" },
            { "METAL PUNCH",
              "hpf=35 hpfs=2 b1f=70 b1g=2 b2f=400 b2g=-4 b2q=1.4 b3f=3500 b3g=3 b4f=10000 b4g=2 "
              "crat=6 catk=10 crel=80 cgr=4 trans=1 tatk=4 tsus=-2 sat=1 sdrive=6 schar=0.2 out=-2.2" },
            { "POP CLEAN",
              "b2g=-1 b4g=2 crat=2 catk=30 crel=200 cknee=10 cgr=2 out=-0.5" },
            { "PARALLEL SMASH",
              "b2g=-2 crat=10 catk=3 crel=60 cgr=9 cmix=0.4 trans=1 tsus=2 sat=1 sdrive=10 schar=0.5 out=-1.3" },
        };

        //  The other four buses, written from MIXALOT-EQ-RESEARCH.md (SOS: Senior,
        //  Lockwood, White, Robjohns, Walden, Houghton; iZotope; FabFilter; De Man
        //  et al.). The research's three rules: BUS compression is gentle (2:1-4:1,
        //  1-5 dB on the peaks); factory EQ moves stay mild and wide (engineers'
        //  average EQ per instrument is not significantly different from zero -
        //  EQ is source-dependent); and no deep default cuts (Lockwood's -8 dB at
        //  500 Hz on bass is for a woolly DI, and 250 Hz-1 kHz is what makes a
        //  bass audible on small speakers - White). OUT levels are measured.

        //  ---- BASS: weight 100 Hz, mud 250-400, growl ~1 kHz, top shelf down from
        //  3-4 kHz; 3:1-4:1, 10-20 ms, ~100 ms or auto, 3-5 dB; the key filter
        //  OFF - on a bass bus it would defeat the compressor's purpose
        const Preset kBass[] = {
            { "STANDARD", "out=-0.8" },
            { "ROCK PICK",
              "b3f=1200 b3g=2 b4t=1 b4f=4500 b4g=2 b4q=0.7 crat=4 catk=10 cgr=4 sat=1 sdrive=4 schar=0.2 out=-0.7" },
            { "FINGERS ROUND",
              "b1f=110 b1g=3 b3g=0 b4f=3000 b4g=-3 crat=3 catk=20 crel=150 cgr=3 out=-1.4" },
            { "METAL GRIND",
              "hpf=35 hpfs=2 b2f=500 b2g=-3 b2q=0.8 b3f=1500 b3g=3 b3q=0.9 crat=5 catk=8 crel=100 cgr=5 sat=1 sdrive=12 schar=0.3 out=-0.5" },
            { "SYNTH BASS",
              "hpf=28 b1g=1 b2g=-1 b3g=0 b4g=0 crat=2 catk=25 cgr=2 out=-0.2" },
        };

        //  ---- GUITAR: steep HPF 80-100 Hz, mud 250-350 Hz, a dip for the vocal at
        //  3-4 kHz, a gentle shelf off the fizz from 8-10 kHz; distorted guitars
        //  barely need compression (Senior): 2:1, 1-2 dB of glue
        const Preset kGuitar[] = {
            { "STANDARD", "out=1.1" },
            { "HIGH GAIN",
              "hpf=100 b2f=350 b2g=-3 b3g=-2 b4f=9000 b4g=-2.5 lpf=12000 lpfs=1 cgr=1 out=1.7" },
            { "CLEAN",
              "hpf=70 hpfs=1 b1f=220 b1g=-2 b1q=1 b2f=600 b2g=0 b3f=2800 b3g=-1 b3q=1 b4f=8000 b4g=1.5 "
              "catk=20 crel=150 cgr=2.5 out=1.2" },
            { "LEAD",
              "hpf=100 b2f=400 b2g=-1.5 b3f=1800 b3g=1.5 b3q=1 b4f=8000 b4g=-1 crat=2.5 cgr=2 out=0.8" },
            { "FUZZ",
              "b1f=100 b1g=1 b1q=0.7 b2f=250 b2g=-2.5 b4f=6500 b4g=-3 lpf=10000 lpfs=2 cgr=1.5 out=0.9" },
        };

        //  ---- SYNTH: confine the band (HPF 150-250 Hz on pads and leads, LPF 12-14
        //  kHz), carve mud 250-500, a little out of 2.5 kHz for the vocal, light
        //  glue. The weakest-sourced bus: practitioner heuristics, kept mild
        const Preset kSynth[] = {
            { "STANDARD", "out=1.8" },
            { "PAD BED",
              "hpf=250 lpf=10000 b3g=-1.5 b4g=0 cgr=1 out=2.8" },
            { "LEAD ARP",
              "hpf=120 b3f=1500 b3g=1.5 b4g=1 cgr=2 out=1.2" },
            { "FULL RANGE",
              "hpf=30 hpfs=1 lpfs=0 b1t=0 b1f=80 b1g=0 b2g=-1 b3g=0 b4g=0.5 cgr=1.5 out=0.6" },
            { "BRIGHT POP",
              "hpf=180 b2g=-2 b3f=3000 b3g=1 b4f=12000 b4g=2 cgr=2 out=1.9" },
        };

        //  ---- VOCAL: HPF ~95 Hz steep, mud 250 Hz and box 650 Hz down 1.5-2 dB,
        //  presence +1.5 dB at 4 kHz, an air shelf +2 dB from 11 kHz; 3:1, 5-10 ms,
        //  ~150 ms, 3-6 dB. The de-esser follows the compressor (Senior), on by
        //  default: LISTEN puts it where this voice's esses are, 4 dB on the typical s
        const Preset kVocal[] = {
            { "STANDARD", "out=1.7" },
            { "POP UP FRONT",
              "b3g=1.5 b4f=12000 b4g=3 crat=4 catk=5 crel=120 cgr=6 dsgr=5 out=1.7" },
            { "ROCK",
              "b3f=3000 b3g=2 b4g=1 crat=3 catk=15 cgr=4 out=1.7" },
            { "NATURAL",
              "b1g=-1 b2g=0 b3g=0.5 b4g=1 crat=3 catk=10 crel=160 cgr=3 dsgr=3 out=0.8" },
            { "AIRY BALLAD",
              "hpf=110 b3g=0.5 b4f=14000 b4g=3 crel=200 cgr=4 out=1.9" },
        };

        //  ---- NEUTRAL: for whatever is none of the others - effects, percussion,
        //  ambience, a mixed sub-group (Peter, 2026-12-23: "a neutral bus, with generic
        //  presets, mild compression, squashed, remove bass, mid focus etc"). STANDARD
        //  changes nothing but the level LISTEN sets; every preset does one plain thing,
        //  and all the blocks but the de-esser are there
        const Preset kNeutral[] = {
            { "STANDARD", "out=0" },
            { "MILD COMP",   "comp=1 crat=2 catk=25 crel=150 cknee=10 cgr=2 out=0" },
            { "SQUASHED",    "comp=1 crat=10 catk=3 crel=80 cknee=4 cgr=9 out=0" },
            { "PARALLEL",    "comp=1 crat=10 catk=3 crel=60 cknee=4 cgr=10 cmix=0.4 out=0.1" },
            { "PUNCH",       "comp=1 crat=4 catk=30 crel=100 cgr=3 trans=1 tatk=3 out=-0.4" },
            { "BASS OUT",    "hpf=180 hpfs=2 out=1.5" },
            { "MID FOCUS",   "hpf=120 hpfs=1 b1f=200 b1g=-3 b3f=1500 b3g=3 b3q=0.6 b4f=7000 b4g=-3 out=0.9" },
            { "MID SCOOP",   "b1f=100 b1g=1.5 b2f=650 b2g=-4 b2q=0.6 b4g=1.5 out=1.1" },
            { "WARM",        "b1f=130 b1g=2 b4f=6000 b4g=-2.5 sat=1 sdrive=5 schar=0.6 out=-0.5" },
            { "BRIGHT",      "b2f=350 b2g=-1 b3f=4000 b3g=1.5 b4f=9000 b4g=3 out=0.3" },
            { "TELEPHONE",   "hpf=400 hpfs=2 lpf=3400 lpfs=2 b3f=1800 b3g=4 b3q=0.8 out=4.4" },
            { "GRIT",        "sat=1 sdrive=14 schar=0.4 comp=1 crat=3 catk=15 cgr=2 out=-0.9" },
        };

        const BusDef kBuses[kNumBuses] =
        {
            { "DRUMS", true,
              { { "LOW", 25, 250 }, { "BOX", 150, 1200 }, { "PUNCH", 1500, 9000 }, { "AIR", 5000, 18000 } },
              true, true, false, -18.0f,
              "hpf=25 hpfs=1 b1t=0 b1f=60 b1g=1 b1q=0.7 b2f=400 b2g=-2 b2q=1.2 b3f=4000 b3g=1.5 b3q=1.0 "
              "b4t=0 b4f=12000 b4g=1.5 b4q=0.7 comp=1 cthr=-18 crat=4 catk=30 crel=120 cknee=6 csc=80 cauto=1 cgr=2.5",
              kDrums, (int) (sizeof (kDrums) / sizeof (kDrums[0])), 20.0f },     // 50 Hz

            { "BASS", true,
              { { "WEIGHT", 30, 250 }, { "MUD", 150, 800 }, { "GROWL", 500, 3000 }, { "STRING", 2000, 9000 } },
              false, true, false, -18.0f,
              "hpf=30 hpfs=1 lpfs=0 b1t=1 b1f=100 b1g=2 b1q=0.4 b2f=300 b2g=-2 b2q=1.0 b3f=1000 b3g=1.5 b3q=1.0 "
              "b4t=0 b4f=3500 b4g=-2 b4q=0.7 comp=1 crat=3 catk=15 crel=120 cknee=6 csc=20 cauto=1 cgr=4",
              kBass, (int) (sizeof (kBass) / sizeof (kBass[0])), 33.0f },        // a 5-string's low B, 31 Hz

            { "GUITAR", true,
              { { "BODY", 60, 400 }, { "MUD", 150, 900 }, { "BITE", 1000, 5000 }, { "FIZZ", 4000, 14000 } },
              false, false, false, -18.0f,
              "hpf=85 hpfs=2 lpf=12000 lpfs=0 b1t=1 b1f=150 b1g=0 b1q=0.7 b2f=300 b2g=-2 b2q=1.5 b3f=3500 b3g=-1.5 b3q=1.5 "
              "b4t=0 b4f=9000 b4g=-1.5 b4q=0.7 comp=1 crat=2 catk=25 crel=150 cknee=6 csc=100 cauto=1 cgr=1.5",
              kGuitar, (int) (sizeof (kGuitar) / sizeof (kGuitar[0])), 25.0f }, // an 8-string's low F#, 46 Hz

            { "SYNTH", true,
              { { "LOW", 30, 400 }, { "MUD", 150, 1000 }, { "PRESENCE", 1000, 6000 }, { "AIR", 5000, 18000 } },
              false, false, false, -18.0f,
              "hpf=150 hpfs=2 lpf=14000 lpfs=2 b1t=1 b1f=250 b1g=-1.5 b1q=1 b2f=500 b2g=-1.5 b2q=0.7 b3f=2500 b3g=-1 b3q=1 "
              "b4t=0 b4f=10000 b4g=1 b4q=0.7 comp=1 crat=2 catk=30 crel=150 cknee=6 csc=80 cauto=1 cgr=1.5",
              kSynth, (int) (sizeof (kSynth) / sizeof (kSynth[0])), 40.0f },    // a sub bass down to 25 Hz

            { "VOCAL", true,
              { { "MUD", 100, 500 }, { "BOX", 300, 1500 }, { "PRESENCE", 1500, 7000 }, { "AIR", 6000, 18000 } },
              false, false, true, -18.0f,
              "hpf=95 hpfs=2 lpfs=0 b1t=1 b1f=250 b1g=-2 b1q=1 b2f=650 b2g=-1.5 b2q=1.5 b3f=4000 b3g=1.5 b3q=1 "
              "b4t=0 b4f=11000 b4g=2 b4q=0.7 comp=1 crat=3 catk=8 crel=150 cknee=6 csc=100 cauto=1 cgr=4 "
              "ds=1 dsf=5500 dsthr=-12 dsrng=8 dsgr=4",
              kVocal, (int) (sizeof (kVocal) / sizeof (kVocal[0])), 15.0f },    // a low male voice, 70 Hz

            { "NEUTRAL", true,
              { { "LOW", 30, 400 }, { "LOW MID", 120, 1200 }, { "HIGH MID", 800, 8000 }, { "HIGH", 3000, 18000 } },
              true, true, false, -18.0f,
              "hpf=30 hpfs=0 lpf=18000 lpfs=0 b1t=0 b1f=100 b1g=0 b1q=0.7 b2f=400 b2g=0 b2q=1 b3f=2500 b3g=0 b3q=1 "
              "b4t=0 b4f=8000 b4g=0 b4q=0.7 comp=0 cthr=-18 crat=2 catk=25 crel=150 cknee=10 csc=60 cauto=1 cgr=2",
              kNeutral, (int) (sizeof (kNeutral) / sizeof (kNeutral[0])), 40.0f },   // it may be anything: down to 25 Hz
        };
    }

    const BusDef& bus (int b) { return kBuses[b < 0 ? 0 : (b >= kNumBuses ? kNumBuses - 1 : b)]; }
    int numPresets (int b) { return bus (b).numPresets; }
    const Preset& preset (int b, int i)
    {
        const auto& d = bus (b);
        return d.presets[i < 0 ? 0 : (i >= d.numPresets ? d.numPresets - 1 : i)];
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

    Params presetParams (int b, int i)
    {
        Params p;
        p.bus = (float) (b < 0 ? 0 : (b >= kNumBuses ? kNumBuses - 1 : b));
        applyText (p, bus (b).standard);
        applyText (p, preset (b, i).values);
        return p;
    }
}
