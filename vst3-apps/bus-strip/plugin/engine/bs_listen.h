#pragma once

// BUS STRIP - LISTEN. From a stereo capture of the raw bus (before INPUT):
//
//   1. INPUT so the bus arrives at the bus type's reference loudness
//      (BS.1770 integrated, gated), whatever level it was recorded and mixed at;
//   2. the compressor's THRESHOLD so it works by the preset's target on the
//      hits: the 95th percentile of its gain reduction equals TARGET GR. Found
//      by running THE ENGINE ITSELF over the capture (filters, EQ, the held
//      detector, attack, release) - not by a model of it;
//   3. MAKEUP so switching the compressor in does not change the loudness
//      (measured, compressor in against compressor out, mix included);
//   4. with KEEP BUS LEVEL, OUTPUT gives back what INPUT took.
//
//   5. on a bus with a DE-ESSER, switched on: its FREQUENCY goes where this
//      voice's esses are, and its THRESHOLD where the typical "s" is cut by
//      the preset's target. No sibilance heard: it is left alone.
//
// Nothing else moves: EQ, transient shaper and saturation stay as set.

#include "bs_params.h"
#include <vector>

namespace bs
{
    struct ListenResult
    {
        bool ok = false;               // something was heard
        double seconds = 0.0;
        double lufsRaw = -200.0;       // the bus as it came in
        double inDelta = 0.0;          // INPUT moved by this much
        bool clamped = false;          // and hit the end of its range
        bool compSet = false;
        double threshold = 0.0, makeup = 0.0, grAchieved = 0.0;
        double outDelta = 0.0;         // KEEP BUS LEVEL
        bool dsSet = false;            // the de-esser was set (sibilance heard)
        double dsHz = 0.0;             // where the esses sit
        double dsThreshold = 0.0, dsAchieved = 0.0;
        Params p;                      // the new settings
    };

    //  the sibilant 10 ms frames of a capture (at least half their energy above
    //  4 kHz) and the log-centre of their energy; frames empty = none heard
    struct Sibilance { std::vector<int> frames; int frame = 480; double hz = 0.0; };
    Sibilance findSibilance (const float* L, const float* R, int n, double fs);
    //  the median cut (dB) the de-esser makes on those frames, for p
    double dsStatistic (const Params&, const Sibilance&, const float* L, const float* R, int n, double fs);

    //  LOCKS: a set bit = LISTEN leaves that part alone (the same bits as
    //  mixlink::LockBit). With INPUT locked the compressor is set at the level
    //  the bus really has; a locked compressor does not lock INPUT.
    enum : unsigned { kLockInput = 1u << 0, kLockEq = 1u << 1, kLockComp = 1u << 2, kLockTrans = 1u << 3,
                      kLockSat = 1u << 4, kLockDs = 1u << 5, kLockOut = 1u << 6 };

    ListenResult listen (const Params& start, const float* L, const float* R, int n, double fs, bool keepLevel,
                         unsigned locks = 0);

    //  for the bench: the compressor's gain-reduction statistic LISTEN aims at
    double grStatistic (const Params&, const float* L, const float* R, int n, double fs);
    //  for the bench: the integrated loudness of the engine's output for p
    double renderLoudness (const Params&, const float* L, const float* R, int n, double fs, double* heardSeconds = nullptr);
}
