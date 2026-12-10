#include "rite2.h"

#include <algorithm>
#include <cmath>

namespace rite2
{

const char* const kFxIds[kNumFx] = {
    "climb", "dust", "mangle", "chop", "gap", "stutter", "reverse", "grain", "freeze",
    "brake", "dive", "swarm", "chant", "orbit", "tape", "swirl", "bloom", "riser"
};

namespace
{
    // a soft ceiling on the wet path only (the dry path is never touched): -1 dBFS and up is a shape, not a limiter
    inline float softClip (float x)
    {
        constexpr float t = 0.891f;
        if (x >  t) return t + (1.0f - t) * std::tanh ((x - t) / (1.0f - t));
        if (x < -t) return -t - (1.0f - t) * std::tanh ((-x - t) / (1.0f - t));
        return x;
    }
    inline float quantiseTo (float v, float step, float lo, float hi)
    {
        if (step <= 0.0f) return rop::clampf (v, lo, hi);
        return rop::clampf (lo + std::round ((v - lo) / step) * step, lo, hi);
    }
}

double Interval::barAt (double q) const
{
    return 1.0 + (q - barPhase) / barLen();
}

Engine::Engine()
{
    for (int i = 0; i < kNumFx; ++i)
    {
        types[(size_t) i] = rop::effectTypeByName (kFxIds[i]);
        setDefaults (i);
    }
}
Engine::~Engine() = default;

const rop::EffectDesc& Engine::desc (int i) const { return rop::effectDescriptor (types[(size_t) i]); }

void Engine::setDefaults (int i)
{
    const auto& d = desc (i);
    auto& f = fx[(size_t) i];
    for (int p = 0; p < d.numParams; ++p) f.A[p] = f.B[p] = d.params[p].def;
}

void Engine::prepare (double sampleRate, int block)
{
    sr = sampleRate > 1000.0 ? sampleRate : 48000.0;
    maxBlock = std::max (1, block);
    for (int i = 0; i < kNumFx; ++i)
    {
        if (! fxs[(size_t) i]) fxs[(size_t) i].reset (rop::createEffect (types[(size_t) i]));
        if (fxs[(size_t) i]) fxs[(size_t) i]->prepare (sr, kSub);
        gates[(size_t) i].setTau (sr, 0.005);
    }
    wet.setTau (sr, 0.003);
    dryL.assign ((size_t) maxBlock, 0.0f); dryR.assign ((size_t) maxBlock, 0.0f);
    tL.assign ((size_t) kSub, 0.0f); tR.assign ((size_t) kSub, 0.0f);
    prepared = true;
    reset();
}

void Engine::reset()
{
    for (int i = 0; i < kNumFx; ++i)
    {
        if (fxs[(size_t) i]) fxs[(size_t) i]->reset();
        gates[(size_t) i].snap (0.0f);
        armed[(size_t) i] = false;
        heldValid[(size_t) i] = false;
    }
    wet.snap (0.0f);
}

// ---------------------------------------------------------------------------------------------------------------
Interval Engine::interval() const
{
    Interval iv;
    iv.start = ivStart.load(); iv.end = ivEnd.load(); iv.barPhase = ivPhase.load();
    iv.num = ivNum.load(); iv.den = ivDen.load();
    return iv;
}

void Engine::setInterval (const Interval& iv)
{
    ivNum.store (std::max (1, iv.num)); ivDen.store (std::max (1, iv.den));
    ivPhase.store (iv.barPhase);
    ivStart.store (iv.start); ivEnd.store (iv.end);
}

bool Engine::offerLoop (double s, double e, int num, int den, double lastBarStart, bool haveBar)
{
    if (! follow.load (std::memory_order_relaxed) || ! (e > s + 1.0e-6)) return false;
    if (std::abs (s - ivStart.load()) < 1.0e-6 && std::abs (e - ivEnd.load()) < 1.0e-6) return false;
    Interval iv;
    iv.start = s; iv.end = e;
    iv.num = num > 0 ? num : 4; iv.den = den > 0 ? den : 4;
    const double bl = iv.barLen();
    iv.barPhase = haveBar ? lastBarStart - std::floor (lastBarStart / bl) * bl : 0.0;
    setInterval (iv);
    return true;
}

double Engine::fxFrom (int i) const
{
    const auto iv = interval();
    const auto& f = fx[(size_t) i];
    if (! (f.to > f.from)) return 0.0;
    return std::clamp (f.from, 0.0, std::max (0.0, iv.end - iv.start));
}

double Engine::fxTo (int i) const
{
    const auto iv = interval();
    const double len = std::max (0.0, iv.end - iv.start);
    const auto& f = fx[(size_t) i];
    if (! (f.to > f.from)) return len;
    return std::clamp (f.to, 0.0, len);
}

void Engine::resolve (int i, double rel, float* out) const
{
    const auto& d = desc (i);
    const auto& f = fx[(size_t) i];
    const double a = fxFrom (i), b = fxTo (i);
    const float u = b > a + 1.0e-9 ? (float) std::clamp ((rel - a) / (b - a), 0.0, 1.0) : 0.0f;
    for (int p = 0; p < d.numParams; ++p)
    {
        const auto& pd = d.params[p];
        float v;
        if (pd.warp == rop::Warp::Log && f.A[p] > 1.0e-6f && f.B[p] > 1.0e-6f)
            v = f.A[p] * std::pow (f.B[p] / f.A[p], u);
        else
            v = rop::lerpf (f.A[p], f.B[p], u);
        out[p] = rop::clampf (v, std::min (pd.lo, pd.hi), std::max (pd.lo, pd.hi));
    }
}

float Engine::wetTarget (double q) const
{
    const auto iv = interval();
    if (! iv.valid() || q < iv.start || q >= iv.end) return 0.0f;
    const double len = iv.end - iv.start;
    double fl = iv.unit();
    switch ((FadeLen) fadeLen.load (std::memory_order_relaxed))
    {
        case FadeLen::Bar:  fl = iv.barLen(); break;
        case FadeLen::Half: fl = 0.5 * len; break;
        case FadeLen::All:  fl = len; break;
        default: break;
    }
    fl = std::min (std::max (fl, 1.0e-6), len);
    double w = 1.0;
    if (fadeIn.load (std::memory_order_relaxed))  w *= std::clamp ((q - iv.start) / fl, 0.0, 1.0);
    if (fadeOut.load (std::memory_order_relaxed)) w *= std::clamp ((iv.end - q) / fl, 0.0, 1.0);
    return (float) w;
}

// ---------------------------------------------------------------------------------------------------------------
void Engine::setTransport (bool clockOk, double p, double b, bool play)
{
    haveClock = clockOk;
    bpm = (b > 1.0 && b < 999.0) ? b : 120.0;
    playing = play;
    ppq = p;
    pps = playing ? bpm / (60.0 * sr) : 0.0;
    if (clockOk) { lastPpq.store (p, std::memory_order_relaxed); haveClockSeen.store (true, std::memory_order_relaxed); }
}

void Engine::process (float* L, float* R, int n)
{
    if (n <= 0 || ! prepared) return;

    bool busy = wet.v > 1.0e-7f || wet.target > 0.0f;
    for (const auto& g : gates) busy = busy || g.v > 1.0e-7f;
    const auto iv = interval();
    const bool inSight = haveClock && iv.valid()
                      && ppq + n * pps >= iv.start && ppq < iv.end;
    if (! busy && ! inSight) return;              // outside the transition: bit-transparent

    if ((int) dryL.size() < n) { dryL.assign ((size_t) n, 0.0f); dryR.assign ((size_t) n, 0.0f); }
    std::copy (L, L + n, dryL.begin());
    std::copy (R, R + n, dryR.begin());

    int done = 0;
    while (done < n)
    {
        const int m = std::min (kSub, n - done);
        runSub (L + done, R + done, m, ppq + done * pps);
        done += m;
    }

    // the dry/wet, per sample from where each sample is in the song
    for (int k = 0; k < n; ++k)
    {
        const double q = ppq + k * pps;
        wet.target = haveClock ? wetTarget (q) : 0.0f;
        const float w = wet.step();
        L[k] = dryL[(size_t) k] + w * (softClip (L[k]) - dryL[(size_t) k]);
        R[k] = dryR[(size_t) k] + w * (softClip (R[k]) - dryR[(size_t) k]);
    }
    if (wet.v < 1.0e-7f && wet.target == 0.0f) wet.v = 0.0f;
    ppq += n * pps;
}

void Engine::runSub (float* L, float* R, int n, double q0)
{
    const auto iv = interval();
    const bool inside = haveClock && iv.valid() && q0 >= iv.start && q0 < iv.end;
    const double rel = q0 - iv.start;
    const double unit = iv.unit();

    for (int i = 0; i < kNumFx; ++i)
    {
        auto* e = fxs[(size_t) i].get();
        if (! e) continue;
        const auto& f = fx[(size_t) i];
        auto& g = gates[(size_t) i];

        const double a = fxFrom (i), b = fxTo (i);
        const bool in = inside && f.on && rel >= a && rel < b;
        g.target = in ? 1.0f : 0.0f;
        if (! in && g.v < 1.0e-6f)
        {
            if (armed[(size_t) i]) { e->release (rop::Tail::Bypass); armed[(size_t) i] = false; }
            g.v = 0.0f;
            continue;
        }
        if (in && ! armed[(size_t) i])
        {
            // entering its range: a clean start (no buffer from last time round the loop) and a fresh capture
            if (g.v < 1.0e-6f) e->reset();
            e->arm();
            armed[(size_t) i] = true;
            heldValid[(size_t) i] = false;
        }

        float pL[kMaxParams];
        resolve (i, rel, pL);
        // a stepped setting (a mode, a division) changes only on a beat line: off the beat it sounds broken
        const auto& d = e->desc();
        const double beatNo = std::floor ((q0 - iv.start) / unit + 1.0e-9);
        const bool crossed = ! heldValid[(size_t) i] || beatNo != heldBeat[(size_t) i];
        for (int p = 0; p < d.numParams; ++p)
        {
            const auto& pd = d.params[p];
            if (pd.step <= 0.0f) continue;
            if (crossed) held[(size_t) i][(size_t) p] = quantiseTo (pL[p], pd.step, pd.lo, pd.hi);
            pL[p] = held[(size_t) i][(size_t) p];
        }
        heldValid[(size_t) i] = true; heldBeat[(size_t) i] = beatNo;

        rop::Ctx c;
        c.fs = sr; c.bpm = bpm; c.ppq = q0; c.ppqPerSample = pps; c.playing = playing;
        c.t = iv.valid() ? (float) std::clamp (rel / (iv.end - iv.start), 0.0, 1.0) : 0.0f;
        c.u = b > a ? (float) std::clamp ((rel - a) / (b - a), 0.0, 1.0) : 0.0f;
        c.inLane = in;

        std::copy (L, L + n, tL.begin());
        std::copy (R, R + n, tR.begin());
        e->process (tL.data(), tR.data(), n, pL, pL, c);
        for (int k = 0; k < n; ++k)
        {
            const float gv = g.step();
            L[k] += gv * (tL[(size_t) k] - L[k]);
            R[k] += gv * (tR[(size_t) k] - R[k]);
        }
    }
}

} // namespace rite2
