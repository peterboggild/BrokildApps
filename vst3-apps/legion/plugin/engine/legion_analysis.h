#pragma once

// LEGION — the shared per-frame analysis.
//
// ONE analysis serves every harmony voice. That is the whole reason the
// engine is arranged this way: the expensive half (FFT, true envelope,
// f0, peak picking) depends only on the INPUT, so four voices cost four
// cheap spectral re-draws, not four analyses.
//
// What a frame carries, and why:
//
//   mag/phase      the plain polar spectrum.
//   omega          the TRUE frequency of each bin in rad/sample, from the
//                  phase advance since the last frame. A pitch shift is a
//                  scaling of these, not of the bin numbers.
//   ptPos/ptLog    the spectral envelope — the VOCAL TRACT — as one point per
//                  harmonic, joined by straight lines in dB. Until 2026-12 it
//                  was a cepstral true envelope; that one was too smooth to
//                  hold two close formants and changed from frame to frame.
//   cRe/cIm        the complex spectrum, with the sign of every odd bin
//                  flipped. That flip un-does the half-window time offset
//                  and makes each main lobe a SMOOTH complex function —
//                  without it, adjacent bins of one lobe alternate in sign
//                  and the sub-bin interpolation in legion_shifter would be
//                  interpolating across a zero crossing.
//   peaks/region   sinusoidal peaks and the bins each one owns, for the
//                  identity phase locking in legion_shifter.
//   transient      spectral flux said an attack landed: the shifter resets
//                  phase to the input's, which is what keeps a consonant a
//                  consonant instead of a smear.
//
// Plain C++17, no JUCE. prepare() allocates; analyse() does not.

#include <vector>

#include "legion_fft.h"

namespace legion
{

struct Frame
{
    int   N = 0;
    int   half = 0;              // N/2; arrays hold half+1 entries

    const float* mag   = nullptr;
    const float* cRe   = nullptr;   // complex spectrum, odd bins sign-flipped
    const float* cIm   = nullptr;   // (see above)

    const int*   peakBin   = nullptr;   // ascending
    const int*   peakLo    = nullptr;   // first and last bin each peak owns;
    const int*   peakHi    = nullptr;   // the regions tile [0, half] exactly
    const float* peakOmega = nullptr;
    const float* peakNoise = nullptr;   // 0 = a clean partial .. 1 = noise
    int   peakCount = 0;

    bool  transient = false;
    float f0 = 0.0f;             // Hz, 0 = no periodicity found
    float voiced = 0.0f;         // 0..1 strength of the cepstral peak
    float cepPeak = 0.0f;        // the raw height of that peak: unlike
                                 // `voiced` it is small on noise

    float pitched = 0.0f;        // 0..1, cepPeak against what noise gives,
                                 // evened out over about 50 ms
    float sib = 0.0f;            // 0..1: the frame is a sibilant
    int   sibBin = 0;            // bins from here up are the sibilant band

    //  The tract as one (bin position, log level) point per harmonic,
    //  joined by straight lines in dB.
    const float* ptPos = nullptr;
    const float* ptLog = nullptr;
    int   nPts = 0;
};

class Analyser
{
public:
    void prepare (int maxN, const Fft* fft);   // message thread
    void reset();                              // audio thread, no alloc

    //  audio thread. `windowed` holds N already-windowed samples.
    void analyse (const float* windowed, int N, int hop, double fs);

    const Frame& frame() const { return fr; }

private:
    void findPitch (int N, double fs);
    void raiseOctave (int N, double fs);
    void harmonicEnvelope (int N, double fs);
    void findPeaks (int N);

    const Fft* fft = nullptr;
    int maxN = 0;

    Frame fr;

    std::vector<float> spec;        // 2*maxN interleaved
    std::vector<float> cep;         // 2*maxN interleaved
    std::vector<float> magB, phaseB, omegaB, cReB, cImB;
    std::vector<float> logMag;
    std::vector<float> prevPhase, prevMag;
    std::vector<int>   peakBinB, peakLoB, peakHiB;
    std::vector<float> peakOmegaB, peakNoiseB;
    std::vector<float> ptPosB, ptLogB;
    bool  havePrev = false;
    float pitchedNow = 0.0f;
};

} // namespace legion
