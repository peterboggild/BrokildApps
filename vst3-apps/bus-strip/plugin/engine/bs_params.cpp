#include "bs_params.h"

#include <cstring>
#include <algorithm>

namespace bs
{
    namespace
    {
        using P = Params;
        const PSpec kSpecs[kNumParams] =
        {
            { "bus",     "Bus",              K_CHOICE, 0, 5, 0, 0, "", "DRUMS|BASS|GUITAR|SYNTH|VOCAL|NEUTRAL", &P::bus, false },
            { "quality", "Quality",          K_CHOICE, 0, 1, 0, 0, "", "NORMAL|HIGH", &P::quality, true },

            { "in",      "Input",            K_FLOAT, -24, 36, 0, 0, "dB", "", &P::in, true },

            { "hpf",     "High-pass",        K_FLOAT, 10, 1000, 30, 100, "Hz", "", &P::hpf, true },
            { "hpfs",    "High-pass slope",  K_CHOICE, 0, 2, 0, 0, "", "OFF|12 dB|24 dB", &P::hpfs, true },
            { "lpf",     "Low-pass",         K_FLOAT, 1000, 22000, 18000, 6000, "Hz", "", &P::lpf, true },
            { "lpfs",    "Low-pass slope",   K_CHOICE, 0, 2, 0, 0, "", "OFF|12 dB|24 dB", &P::lpfs, true },

            { "eq",      "EQ in",            K_BOOL,  0, 1, 1, 0, "", "", &P::eq, true },
            { "b1t",     "Band 1 type",      K_CHOICE, 0, 1, 0, 0, "", "SHELF|BELL", &P::b1t, true },
            { "b1f",     "Band 1 freq",      K_FLOAT, 20, 20000, 80, 1000, "Hz", "", &P::b1f, true },
            { "b1g",     "Band 1 gain",      K_FLOAT, -18, 18, 0, 0, "dB", "", &P::b1g, true },
            { "b1q",     "Band 1 Q",         K_FLOAT, 0.3f, 8, 0.7f, 1.2f, "Q", "", &P::b1q, true },
            { "b2f",     "Band 2 freq",      K_FLOAT, 20, 20000, 400, 1000, "Hz", "", &P::b2f, true },
            { "b2g",     "Band 2 gain",      K_FLOAT, -18, 18, 0, 0, "dB", "", &P::b2g, true },
            { "b2q",     "Band 2 Q",         K_FLOAT, 0.3f, 8, 1.0f, 1.2f, "Q", "", &P::b2q, true },
            { "b3f",     "Band 3 freq",      K_FLOAT, 20, 20000, 3500, 1000, "Hz", "", &P::b3f, true },
            { "b3g",     "Band 3 gain",      K_FLOAT, -18, 18, 0, 0, "dB", "", &P::b3g, true },
            { "b3q",     "Band 3 Q",         K_FLOAT, 0.3f, 8, 1.0f, 1.2f, "Q", "", &P::b3q, true },
            { "b4t",     "Band 4 type",      K_CHOICE, 0, 1, 0, 0, "", "SHELF|BELL", &P::b4t, true },
            { "b4f",     "Band 4 freq",      K_FLOAT, 20, 20000, 12000, 1000, "Hz", "", &P::b4f, true },
            { "b4g",     "Band 4 gain",      K_FLOAT, -18, 18, 0, 0, "dB", "", &P::b4g, true },
            { "b4q",     "Band 4 Q",         K_FLOAT, 0.3f, 8, 0.7f, 1.2f, "Q", "", &P::b4q, true },
            { "eqamt",   "EQ amount",        K_FLOAT, 0, 1.5f, 1, 0, "%", "", &P::eqamt, true },

            { "comp",    "Compressor",       K_BOOL,  0, 1, 0, 0, "", "", &P::comp, true },
            { "cthr",    "Comp threshold",   K_FLOAT, -60, 0, -18, 0, "dB", "", &P::cthr, true },
            { "crat",    "Comp ratio",       K_FLOAT, 1, 20, 4, 4, "x", "", &P::crat, true },
            { "catk",    "Comp attack",      K_FLOAT, 0.1f, 100, 10, 5, "ms", "", &P::catk, true },
            { "crel",    "Comp release",     K_FLOAT, 20, 2000, 150, 150, "ms", "", &P::crel, true },
            { "cknee",   "Comp knee",        K_FLOAT, 0, 24, 6, 0, "dB", "", &P::cknee, true },
            { "cmake",   "Comp makeup",      K_FLOAT, -12, 24, 0, 0, "dB", "", &P::cmake, true },
            { "cmix",    "Comp mix",         K_FLOAT, 0, 1, 1, 0, "%", "", &P::cmix, true },
            { "csc",     "Comp key HPF",     K_FLOAT, 20, 500, 60, 100, "Hz", "", &P::csc, true },
            { "cauto",   "Comp auto release",K_BOOL,  0, 1, 1, 0, "", "", &P::cauto, true },
            { "cgr",     "Listen target GR", K_FLOAT, 0, 12, 3, 0, "dB", "", &P::cgr, true },

            { "ds",      "De-esser",         K_BOOL,  0, 1, 0, 0, "", "", &P::ds, true },
            { "dsf",     "De-ess frequency", K_FLOAT, 3000, 12000, 6500, 6000, "Hz", "", &P::dsf, true },
            { "dsthr",   "De-ess threshold", K_FLOAT, -40, 0, -12, 0, "dB", "", &P::dsthr, true },
            { "dsrng",   "De-ess range",     K_FLOAT, 0, 18, 6, 0, "dB", "", &P::dsrng, true },
            { "dsgr",    "Listen target de-ess", K_FLOAT, 0, 12, 4, 0, "dB", "", &P::dsgr, true },

            { "trans",   "Transient",        K_BOOL,  0, 1, 0, 0, "", "", &P::trans, true },
            { "tatk",    "Transient attack", K_FLOAT, -12, 12, 0, 0, "dB", "", &P::tatk, true },
            { "tsus",    "Transient sustain",K_FLOAT, -12, 12, 0, 0, "dB", "", &P::tsus, true },

            { "sat",     "Saturation",       K_BOOL,  0, 1, 0, 0, "", "", &P::sat, true },
            { "sdrive",  "Sat drive",        K_FLOAT, 0, 24, 6, 0, "dB", "", &P::sdrive, true },
            { "schar",   "Sat character",    K_FLOAT, 0, 1, 0, 0, "%", "", &P::schar, true },

            { "out",     "Output",           K_FLOAT, -36, 24, 0, 0, "dB", "", &P::out, true },
        };
    }

    const PSpec* specs() { return kSpecs; }

    int indexOf (const char* id)
    {
        for (int i = 0; i < kNumParams; ++i)
            if (std::strcmp (kSpecs[i].id, id) == 0) return i;
        return -1;
    }

    bool setById (Params& p, const char* id, float v)
    {
        const int i = indexOf (id);
        if (i < 0) return false;
        const auto& s = kSpecs[i];
        v = std::min (s.hi, std::max (s.lo, v));
        if (s.kind != K_FLOAT) v = (float) (int) (v + 0.5f);
        p.*(s.member) = v;
        return true;
    }

    float getById (const Params& p, const char* id)
    {
        const int i = indexOf (id);
        return i < 0 ? 0.0f : p.*(kSpecs[i].member);
    }
}
