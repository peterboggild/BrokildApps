#pragma once

// BUS STRIP - the buses. Each bus names and ranges its four EQ bands, says
// which blocks it has, how loud LISTEN sets it, and carries its presets.
// Stage 1 builds DRUMS; the other four are declared (their names are already
// part of the BUS parameter) and marked not ready.

#include "bs_params.h"
#include <string>

namespace bs
{
    struct BandDef { const char* label; float lo, hi; };

    struct Preset
    {
        const char* name;
        const char* values;        // "id=value id=value ..." over the bus's STANDARD
    };

    struct BusDef
    {
        const char* name;          // DRUMS
        bool ready;                // built in this version
        BandDef band[4];
        bool hasTransient, hasSaturation, hasDeesser;
        float listenLufs;          // the loudness LISTEN sets the bus to (integrated)
        const char* standard;      // the bus's STANDARD settings, over the table defaults
        const Preset* presets;
        int numPresets;
        //  the compressor's detector holds one period of the bus's lowest note
        //  (ms), so its gain cannot follow a bass waveform. Kept LAST so a row
        //  that omits it cannot shift the others.
        float holdMs = 20.0f;
    };

    const BusDef& bus (int b);
    int  numPresets (int b);
    const Preset& preset (int b, int i);

    //  "id=value ..." onto p; false (and *err) on an unknown id or a bad value
    bool applyText (Params& p, const char* text, std::string* err = nullptr);
    //  the table defaults, then the bus's STANDARD, then preset i
    Params presetParams (int b, int i);
}
