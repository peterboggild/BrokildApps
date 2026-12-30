#pragma once

// LEGION review prototypes - switches. With every switch at its default the
// prototype engine IS the shipped engine (probe_proto checks that the two
// agree sample for sample before any comparison is believed).

#include <functional>

namespace proto
{

struct Opt
{
    //  ENVELOPE (the vocal tract estimate)
    //   0  shipped: true envelope, lifter at 0.40 of the pitch period
    //   1  true envelope, lifter at envFactor of the pitch period
    //   2  harmonic-sampled: the level of each harmonic (parabolic peak),
    //      joined by straight lines in dB; no cepstral smoothing at all
    //   3  oracle: the tract is GIVEN (probe self-test, and the floor)
    int   envMode = 0;
    float envFactor = 0.40f;
    float envSmoothMs = 0.0f;      // one-pole across frames on the log envelope
    std::function<float (float hz)> oracle;

    //  VOICING. false = shipped (cepstral peak over 4x the mean, which reads
    //  ~1 on pure noise); true = absolute cepstral peak height
    bool  voicingAbs = false;

    //  UNVOICED frames (breath, s, t): 0 shipped (moved like everything
    //  else), 1 = left at their own frequencies (formant still applies),
    //  cross-faded by voicing; 2 = only SIBILANT frames (energy above 3.5 kHz
    //  dominates), and only their band above 3 kHz, left in place.
    //  unvoicedDb trims them in the harmony voice.
    int   unvoicedMode = 0;
    float unvoicedDb = 0.0f;

    //  HUMANISE: 0 shipped, 1 = rates in seconds (not frames), honest depths,
    //  a fixed per-voice character (detune, body size) and a wandering delay
    int   humanMode = 0;
};

Opt& opt();

} // namespace proto
