#include "mm_balance.h"

#include <algorithm>
#include <cmath>

namespace mm
{
    namespace
    {
        //  DRUMS, BASS, GUITAR, SYNTH, VOCAL, NEUTRAL. Starting points, to be tuned by ear
        //  (Q3). Sources: the design note's ROCK example; De Man et al. (ISMIR
        //  2014, 8 songs x 8 engineers): the lead vocal about 2.7 LU under the
        //  whole mix, the bass about 9.5 LU under - i.e. the vocal clearly the
        //  loudest single element, the bass a few LU under the drums.
        const MixPreset kPresets[] = {
            { "ROCK",        {  0.0f, -2.0f, -1.0f, -4.0f,  1.0f, -5.0f }, "drums and guitars carry it; the vocal just on top" },
            { "POP",         {  0.0f, -1.5f, -3.0f, -2.0f,  2.5f, -5.0f }, "the vocal clearly in front" },
            { "METAL",       {  0.0f, -2.5f,  0.0f, -5.0f,  0.0f, -6.0f }, "guitars level with the drums; the vocal inside the wall" },
            { "ELECTRONIC",  {  0.0f,  0.0f, -4.0f, -1.0f,  1.0f, -4.0f }, "the low end and the synths carry it" },
            { "SINGER",      { -3.0f, -3.0f,  0.0f, -4.0f,  3.0f, -6.0f }, "voice and guitar first; the band behind them" },
        };
    }

    int numPresets() { return (int) (sizeof (kPresets) / sizeof (kPresets[0])); }
    const MixPreset& preset (int i) { return kPresets[std::clamp (i, 0, numPresets() - 1)]; }

    Balance balance (const std::vector<BusIn>& in, const MixPreset& p, float outLo, float outHi)
    {
        Balance b;
        b.bus.resize (in.size());

        //  who can be balanced: answered, and heard (a bus silent over the
        //  passage has no loudness to stand anywhere)
        auto heardEnough = [&] (const BusIn& x) { return x.heardS >= kMinHeardS; };
        auto usable = [&] (const BusIn& x) { return x.valid && x.lufsAfter > -70.0 && heardEnough (x) && x.busType >= 0 && x.busType < kBusTypes; };
        double sumAll = 0.0, sumLocked = 0.0;
        int nAll = 0, nLocked = 0;
        for (const auto& x : in)
        {
            if (! usable (x)) continue;
            const double a = x.lufsAfter - p.offset[x.busType];     // the anchor this bus implies
            sumAll += a; ++nAll;
            if (x.outLocked) { sumLocked += a; ++nLocked; }
        }
        if (nAll == 0) { b.note = "no bus was heard"; return b; }
        b.anchor = nLocked > 0 ? sumLocked / nLocked : sumAll / nAll;
        b.ok = true;
        if (nLocked > 1) b.note = "several OUTs locked: the others stand around their average";

        for (size_t k = 0; k < in.size(); ++k)
        {
            const auto& x = in[k];
            auto& o = b.bus[k];
            o.newOut = x.out;
            if (! x.valid) { o.why = "no answer"; continue; }
            if (! usable (x)) { o.why = x.lufsAfter > -70.0 && ! heardEnough (x) ? "heard too briefly to balance" : "silent over the passage"; continue; }
            o.target = b.anchor + p.offset[x.busType];
            if (x.outLocked) { o.why = "OUT locked"; continue; }
            const double want = x.out + (o.target - x.lufsAfter);
            const double got = std::clamp (want, (double) outLo, (double) outHi);
            o.clamped = std::fabs (got - want) > 0.05;
            o.newOut = (float) got;
            o.delta = (float) (got - x.out);
            o.moved = std::fabs (o.delta) >= 0.05f;
        }
        return b;
    }
}
