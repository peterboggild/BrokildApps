#pragma once
//  The parameter table and its mapping to the engine's real units. Plain C++ (no JUCE), so the
//  factory presets (Presets.cpp) and the probes use exactly the arithmetic the plug-in uses.
#include "Engine.h"
#include <string>
#include <vector>

/*  One row per host parameter. The APVTS layout, processBlock's read, the
    initial-state push and the panel are all walked from this ONE table (the
    Hairfryer pattern), so the read-order bug cannot be expressed. Built once at
    start-up because four sources repeat eight rows each. */
struct PSpec
{
    std::string id;
    std::string name;
    float       def;
    bool        stepped;        // a choice, not a continuous value
    int         steps;          // number of choices when stepped
    std::string choices;        // pipe separated names, or empty
};

const std::vector<PSpec>& twSpecs();

//  the level knobs: 0..1 -> -24 .. +6 dB
inline float twDbLaw (float v) { return -24.0f + v * 30.0f; }

//  raw = the APVTS raw values in table order (a choice's raw value is its index); real units out
void rawToParams (const float* raw, tw::Params& current);
