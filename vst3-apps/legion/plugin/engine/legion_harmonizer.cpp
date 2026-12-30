#include "legion_harmonizer.h"

#include <algorithm>
#include <cmath>

namespace legion
{

namespace
{
    inline int nextPow2 (int v)
    {
        int p = 1;
        while (p < v) p <<= 1;
        return p;
    }

    inline float dbToGain (float db) { return db <= -59.9f ? 0.0f : std::pow (10.0f, db * 0.05f); }

    //  four-point Catmull-Rom, the house read (bwfx_dsp.h): linear smears
    //  the top octave on a moving tap, and a choir spread is a moving tap
    //  every time the delay knob is touched.
    inline float catmullRead (const std::vector<float>& buf, int mask, int writePos, float delaySamples)
    {
        const float ri = (float) writePos - delaySamples;
        const int   i0 = (int) std::floor (ri);
        const float t  = ri - (float) i0;
        const float ym1 = buf[(size_t) ((i0 - 1) & mask)], y0 = buf[(size_t) (i0 & mask)];
        const float y1  = buf[(size_t) ((i0 + 1) & mask)], y2 = buf[(size_t) ((i0 + 2) & mask)];
        const float c1 = 0.5f * (y1 - ym1);
        const float c2 = ym1 - 2.5f * y0 + 2.0f * y1 - 0.5f * y2;
        const float c3 = 0.5f * (y2 - ym1) + 1.5f * (y0 - y1);
        return ((c3 * t + c2) * t + c1) * t + y0;
    }

    //  SINGERS at 100 %: who each voice is. A choir does not line up, so each
    //  has its own lateness too (ms, prime-ish so they never beat against each
    //  other).
    constexpr float kOwnCents[kVoices]  = { -9.0f, 11.0f, -15.0f, 6.0f };
    constexpr float kOwnTract[kVoices]  = { 0.50f, -0.70f, 0.90f, -0.40f };   // semitones of body
    constexpr float kOwnLate [kVoices]  = { 0.0f, 13.0f, 23.0f, 7.0f };

    //  HUMANISE at 100 %: how far each voice wanders (rms)
    constexpr float kWanderSlow  = 5.0f;     // cents, over about a second
    constexpr float kWanderFast  = 1.5f;     // cents, over about 70 ms
    constexpr float kWanderBody  = 0.20f;    // semitones
    constexpr float kWanderLevel = 0.096f;   // about 0.8 dB
    constexpr float kWanderDelay = 1.5f;     // ms
}

// ---------------------------------------------------------------------------
void Harmonizer::prepare (double sampleRate, int maxBlockIn)
{
    fs = sampleRate > 1000.0 ? sampleRate : 48000.0;
    maxBlock = std::max (1, maxBlockIn);

    //  Window duration, not window samples, is what the ear cares about:
    //  NATURAL is ~43 ms everywhere, which holds three periods of an 80 Hz
    //  male fundamental — the floor for resolving a low voice's harmonics.
    baseN = fs > 128000.0 ? 8192 : (fs > 64000.0 ? 4096 : 2048);
    sizes[0] = baseN / 2;
    sizes[1] = baseN;
    sizes[2] = baseN * 2;
    maxN = sizes[2];

    fft.prepare (maxN);
    analyser.prepare (maxN, &fft);
    for (auto& s : shifter) s.prepare (maxN);

    for (int d = 0; d < kDetails; ++d)
    {
        const int n = sizes[d];
        window[d].resize ((size_t) n);
        for (int i = 0; i < n; ++i)
            window[d][(size_t) i] = 0.5f - 0.5f * (float) std::cos (2.0 * M_PI * (double) i / (double) n);
        /*  87.5 % overlap (hop N/8), and the sum of Hann^2 at that hop is
            3. The cheaper 75 % was built first: it puts the worst shifted-
            tone spur at -32 dB where this puts it at -39, for about 7 % more
            of a core on four voices. Seven decibels of artefact is the
            difference between a second voice you can bury and one you can
            solo, so the CPU is spent. */
        olaScale[d] = 1.0f / 3.0f;
    }

    ringSize = nextPow2 (2 * maxN + maxBlock + 8);
    ringMask = ringSize - 1;
    inRing.assign ((size_t) ringSize, 0.0f);
    dryRingL.assign ((size_t) ringSize, 0.0f);
    dryRingR.assign ((size_t) ringSize, 0.0f);
    for (auto& o : olaRing) o.assign ((size_t) ringSize, 0.0f);

    dlySize = nextPow2 ((int) (kMaxDelayMs * 0.001 * fs) + 8 + maxBlock);
    dlyMask = dlySize - 1;
    for (auto& d : dlyRing) d.assign ((size_t) dlySize, 0.0f);

    frameBuf.assign ((size_t) maxN, 0.0f);
    specBuf.assign ((size_t) (2 * maxN), 0.0f);

    activeDetail = std::max (0, std::min (kDetails - 1, pendingDetail.load()));
    N = sizes[activeDetail];
    hop = N / 8;

    for (int v = 0; v < kVoices; ++v) rngState[v] = 0x9E3779B9u * (uint32_t) (v + 1) + 12345u;

    reset();
}

int Harmonizer::windowFor (int d) const
{
    return sizes[std::max (0, std::min (kDetails - 1, d))];
}

void Harmonizer::setDetail (int d)
{
    pendingDetail.store (std::max (0, std::min (kDetails - 1, d)), std::memory_order_relaxed);
}

void Harmonizer::reset()
{
    std::fill (inRing.begin(),   inRing.end(),   0.0f);
    std::fill (dryRingL.begin(), dryRingL.end(), 0.0f);
    std::fill (dryRingR.begin(), dryRingR.end(), 0.0f);
    for (auto& o : olaRing) std::fill (o.begin(), o.end(), 0.0f);
    for (auto& d : dlyRing) std::fill (d.begin(), d.end(), 0.0f);
    analyser.reset();
    for (auto& s : shifter) s.reset();
    pos = 0; hopCount = 0; dlyPos = 0;
    idle = true;
    glideInit = false;
    lowScore = 0.0f; lowHold = 0; lowWait = 0;
    lowOut.store (false, std::memory_order_relaxed);
    for (int v = 0; v < kVoices; ++v)
    {
        gL[v] = gR[v] = 0.0f;
        dlyRead[v] = 0.0f;
        wSlow[v] = wFast[v] = wLevel[v] = wDelay[v] = wTract[v] = 0.0f;
    }
}

// ---------------------------------------------------------------------------
/*  Is the singer too low for the window? The frame itself cannot say: when the
    window is too short its own pitch estimate is the first thing to go. So this
    listens for itself, in the time domain, to the last 64 ms at about 8 kHz,
    every 20 ms. A doubled period (a rough voice) reads an octave low, which is
    right: that voice does need the longer window. */
void Harmonizer::listenForLow (int writePos)
{
    lowWait -= hop;
    if (lowWait > 0) return;
    const int every = (int) (0.020 * fs);
    lowWait = every;

    constexpr int kMax = 640;
    float x[kMax];
    const int dec = std::max (1, (int) (fs / 8000.0));
    const double r = fs / dec;
    const int n = std::min (kMax, (int) (0.064 * r));
    double e = 0.0;
    for (int i = 0; i < n; ++i)
    {
        float s = 0.0f;
        for (int k = 0; k < dec; ++k) s += inRing[(size_t) ((writePos - (n - i) * dec + k) & ringMask)];
        x[i] = s / (float) dec;
        e += (double) x[i] * x[i];
    }

    bool low = false;
    if (e / n > 1.0e-7)
    {
        const int lo = (int) (r / 600.0), hi = std::min (n * 3 / 4, (int) (r / 55.0));
        float c[kMax] {}; float best = 0.0f;
        for (int lag = lo; lag <= hi; ++lag)
        {
            double xy = 0.0, xx = 1.0e-12;
            for (int i = 0; i + lag < n; ++i) { xy += (double) x[i] * x[i + lag]; xx += (double) x[i] * x[i] + (double) x[i + lag] * x[i + lag]; }
            c[lag] = (float) (2.0 * xy / xx);
            best = std::max (best, c[lag]);
        }
        if (best > 0.6f)
            for (int lag = lo + 1; lag < hi; ++lag)
                if (c[lag] >= 0.9f * best && c[lag] >= c[lag - 1] && c[lag] >= c[lag + 1])
                {
                    low = r / lag < lowestFor (activeDetail);
                    break;
                }
    }
    lowScore += 0.2f * ((low ? 1.0f : 0.0f) - lowScore);
    if (lowScore > 0.6f) lowHold = (int) fs;
    else                 lowHold = std::max (0, lowHold - every);
    lowOut.store (lowHold > 0, std::memory_order_relaxed);
}

// ---------------------------------------------------------------------------
void Harmonizer::runFrame (const Params& p, int writePos)
{
    const float* win = window[activeDetail].data();

    //  the N most recent input samples, windowed
    const int start = (writePos - N) & ringMask;
    for (int i = 0; i < N; ++i)
        frameBuf[(size_t) i] = inRing[(size_t) ((start + i) & ringMask)] * win[i];

    analyser.analyse (frameBuf.data(), N, hop, fs);
    const Frame& f = analyser.frame();
    f0Out.store (f.pitched > 0.4f ? f.f0 : 0.0f, std::memory_order_relaxed);

    listenForLow (writePos);

    const float scale = olaScale[activeDetail];

    for (int v = 0; v < kVoices; ++v)
    {
        if (! p.v[v].on) { shifter[v].reset(); continue; }

        auto rnd = [&]() -> float
        {
            rngState[v] = 1664525u * rngState[v] + 1013904223u;
            return (float) (rngState[v] / 2147483648.0) - 1.0f;
        };
        //  Ornstein-Uhlenbeck: a singer's tuning drifts, it does not have an LFO
        const float dt = (float) hop / (float) fs;
        auto walk = [&] (float& x, float tau)
        {
            float g = 0.0f;
            for (int i = 0; i < 6; ++i) g += rnd();          // near enough Gaussian
            x += -x * dt / tau + std::sqrt (2.0f * dt / tau) * 0.7071f * g;
        };
        walk (wSlow[v], 0.9f);  walk (wFast[v], 0.07f);
        walk (wLevel[v], 0.5f); walk (wDelay[v], 1.3f); walk (wTract[v], 0.6f);

        const float cents = p.v[v].cents + p.singers * kOwnCents[v]
                          + p.humanize * (kWanderSlow * wSlow[v] + kWanderFast * wFast[v]);
        const float pitch = std::pow (2.0f, (p.v[v].semitones + cents * 0.01f) / 12.0f);

        //  the tract follows the pitch by FOLLOW, then the formant knob moves
        //  it on top. FOLLOW 0 keeps the body still; FOLLOW 1 is resampling.
        const float fSemis = p.v[v].formant + p.singers * kOwnTract[v] + p.humanize * kWanderBody * wTract[v];
        const float formant = std::pow (pitch, p.v[v].follow) * std::pow (2.0f, fSemis / 12.0f);

        shifter[v].render (f, hop, pitch, formant, specBuf.data(), p.sibilants, p.noiseStays);
        fft.inverse (specBuf.data(), N);

        auto& ola = olaRing[v];
        for (int i = 0; i < N; ++i)
            ola[(size_t) ((writePos + i) & ringMask)] += specBuf[(size_t) (2 * i)] * win[i] * scale;
    }
}

// ---------------------------------------------------------------------------
void Harmonizer::process (const Params& p,
                          const float* inL, const float* inR, int n,
                          float* harmL, float* harmR, float* dryL, float* dryR)
{
    const int want = pendingDetail.load (std::memory_order_relaxed);
    if (want != activeDetail)
    {
        activeDetail = want;
        N = sizes[activeDetail];
        hop = N / 8;
        reset();
    }

    bool any = false;
    for (int v = 0; v < kVoices; ++v) any = any || p.v[v].on;

    //  Waking from silence with a stale phase history would spend one frame
    //  computing nonsense frequencies. Start clean instead.
    if (any && idle) { analyser.reset(); for (auto& s : shifter) s.reset(); }
    idle = ! any;

    //  target gains and delays, recomputed per block; smoothed per sample
    float tgL[kVoices], tgR[kVoices], tgDly[kVoices];
    for (int v = 0; v < kVoices; ++v)
    {
        const float lvl = p.v[v].on && ! p.v[v].silent ? dbToGain (p.v[v].gainDb) : 0.0f;
        const float sh  = std::max (0.0f, 1.0f + p.humanize * kWanderLevel * wLevel[v]);
        const float th  = (p.v[v].pan + 1.0f) * 0.25f * (float) M_PI;   // equal power
        tgL[v] = lvl * sh * std::cos (th);
        tgR[v] = lvl * sh * std::sin (th);
        const float ms = std::min (kMaxDelayMs, std::max (0.0f,
                             p.v[v].delayMs + p.singers * kOwnLate[v] + p.humanize * kWanderDelay * wDelay[v]));
        //  kTapPad keeps the cubic read away from the write head at zero
        //  delay; the dry path carries the same two samples, so a voice at
        //  DELAY 0 lands exactly on the singer.
        tgDly[v] = (float) kTapPad + ms * 0.001f * (float) fs;
    }

    if (! glideInit)
    {
        for (int v = 0; v < kVoices; ++v) dlyRead[v] = tgDly[v];
        glideInit = true;
    }

    //  ~10 ms one-pole on gain, ~120 ms on the delay tap (a delay that jumps
    //  is a click; a delay that glides is a singer leaning in)
    const float aG = 1.0f - std::exp (-1.0f / (0.010f * (float) fs));
    const float aD = 1.0f - std::exp (-1.0f / (0.120f * (float) fs));
    const int   D  = N + kTapPad;

    for (int i = 0; i < n; ++i)
    {
        const float l = inL[i], r = inR[i];
        const float mono = 0.5f * (l + r);

        inRing[(size_t) pos]   = mono;
        dryRingL[(size_t) pos] = l;
        dryRingR[(size_t) pos] = r;

        const int rd = (pos - D) & ringMask;
        dryL[i] = dryRingL[(size_t) rd];
        dryR[i] = dryRingR[(size_t) rd];

        float sumL = 0.0f, sumR = 0.0f;
        for (int v = 0; v < kVoices; ++v)
        {
            const float y = olaRing[v][(size_t) pos];
            olaRing[v][(size_t) pos] = 0.0f;

            dlyRing[v][(size_t) dlyPos] = y;
            dlyRead[v] += aD * (tgDly[v] - dlyRead[v]);
            const float d = catmullRead (dlyRing[v], dlyMask, dlyPos, dlyRead[v]);

            gL[v] += aG * (tgL[v] - gL[v]);
            gR[v] += aG * (tgR[v] - gR[v]);
            sumL += d * gL[v];
            sumR += d * gR[v];
        }
        harmL[i] = sumL;
        harmR[i] = sumR;

        pos = (pos + 1) & ringMask;
        dlyPos = (dlyPos + 1) & dlyMask;

        if (++hopCount >= hop)
        {
            hopCount = 0;
            if (any) runFrame (p, pos);
        }
    }
}

} // namespace legion
