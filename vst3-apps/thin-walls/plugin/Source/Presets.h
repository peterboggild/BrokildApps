#pragma once
//  THIN WALLS - the factory presets (the owner, 2026-12-12: "typical Room, Drum Booth, Hall etc. presets ... 20
//  presets, starting from the discrete and useful to the big, weird and dramatic"). Written in real units (metres,
//  degrees, dB, furniture by name) and turned into the host parameters' raw values here, so a preset is the same
//  thing in the plug-in and in the probe (test/presetprobe.cpp) that measures it. Plain C++, no JUCE.
#include "Specs.h"
#include <string>
#include <vector>

namespace tw {

int numFactory();
const char* factoryName (int i);
const char* factoryGroup (int i);
const char* factoryNote (int i);          // one line: what it is for
/** raw: the APVTS raw values in table order (a choice's raw value is its index), from the defaults with the
    preset's changes; furn: its furniture. Returns the ids it did not know (empty = all good). */
std::string factoryPreset (int i, std::vector<float>& raw, std::vector<FurnItem>& furn);

} // namespace tw
