#pragma once
#include "Engine.h"
#include "NerveScope.h"
#include <memory>
#include <vector>

/*  The picture of a silent instrument: one note played with the present settings on an engine of its own, out of
    hearing, and looked at the way a sounding note is.  Message thread only.                                      */
namespace an {

class StillShape
{
public:
    void make (const std::vector<float>& values, int note, NerveScope::Frame& f)
    {
        if (e == nullptr) { e = std::make_unique<Engine> (); e->prepare (48000.0, 256); }
        e->loadPreset (DEFAULT_PRESET);
        for (int i = 0; i < NUM_PARAMS; ++i) e->setParamValue (i, values[(size_t) i]);
        e->setParamValue (p_attack, 0.f);
        e->setParamValue (p_volume, 0.f);
        e->reset ();
        scope.prepare (48000.0);
        e->noteOn (note, 0.8f);
        const float at = std::min (0.7f, 0.13f + values[p_amp_attack]);      // past the front of the note, before it has died
        float L[256], R[256];
        for (int n = (int) (at * 48000.f) / 256; --n >= 0;) { e->process (L, R, 256); scope.push (L, R, 256); }
        hz = 440.0 * std::pow (2.0, (note + 12.0 * std::lround (values[p_octave]) - 12.0 * std::lround (values[p_core_oct]) - 69.0) / 12.0);
        scope.analyse (hz, 1.0, f);
    }
    double hz = 55.0;
private:
    std::unique_ptr<Engine> e;
    NerveScope scope;
};

} // namespace an
