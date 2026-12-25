// COPIED from Spor by its tools/sync-loud.mjs: change it there, not here.
#pragma once

// Spor stock effects: the convolver under the reverb. Stereo, and with NO latency: what comes out is the input
// convolved with the impulse response, sample for sample, from the first sample on.
//
// How: the impulse response is cut in four stretches (after W. G. Gardner, "Efficient convolution without
// input-output delay", 1995).
//   - The first 64 samples are convolved directly, tap by tap.
//   - Samples 64 .. 1024 go through small transforms (hops of 64).
//   - Samples 1024 .. 8192 go through medium transforms (hops of 512). Their result is not needed until 512
//     samples after they start, so the work is spread over those 512 samples, an eighth at each hop of 64.
//   - Everything from sample 8192 on goes through large transforms (hops of 4096), spread in the same way over
//     the 4096 samples they have: one transform or one share of the multiplying at each hop of 64.
//   The load is therefore even: no burst now and then that could make a small buffer stutter. And a long space
//   costs little more than a short one, because the long part is done in few, large pieces.
// Each stretch is the uniformly partitioned convolution of World FX's `PartConv` (BrokildApps,
// BrokildWorldFX/modules/bwfx_conv.*), written again here; World FX's version is one stretch only and 512 late.
//
// A new impulse response is faded in over 4096 samples (85 ms at 48 kHz) while the old one fades out, both fed with
// the same sound, as in World FX. The fade starts at most 8192 samples after the new response is handed over. A kernel is built somewhere else than on the audio thread (`makeKernel`) and is
// never changed afterwards. Nothing here takes memory while running.

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <memory>
#include <vector>
#include "common.h"
#include "fft.h"

namespace tidespor::dsp
{
    struct ConvKernel
    {
        static constexpr int kHead = 64, kHopA = 64, kPartsA = 15, kBinsA = kHopA + 1;      // 64 + 15 * 64 = 1024
        static constexpr int kStages = 2;                                                   // the medium and the large stretch
        static constexpr int kHop[kStages] = { 512, 4096 };
        static constexpr int kFrom[kStages] = { 1024, 8192 };                               // twice the hop: one hop to gather, one to work
        static constexpr int kMost[kStages] = { 14, 1 << 20 };                              // 1024 + 14 * 512 = 8192
        int channels = 1;               // 1: the same response for left and right; 2: one each
        int frames = 0;                 // length of the impulse response in samples
        int partsA = 0, parts[kStages] = { 0, 0 };
        std::array<std::vector<float>, 2> head;                 // the first 64 samples, last first
        std::array<std::vector<float>, 2> specA;                // per part: the real halves of 65 bins, then the imaginary
        std::array<std::array<std::vector<float>, 2>, kStages> spec;        // per part: hop + 1 and hop + 1
    };

    /** Builds a kernel from an impulse response at the session's sample rate. `right` may be null (mono).
        Not for the audio thread. */
    inline std::shared_ptr<const ConvKernel> makeKernel (const float* left, const float* right, int frames)
    {
        auto k = std::make_shared<ConvKernel>();
        k->channels = right != nullptr ? 2 : 1;
        k->frames = std::max (0, frames);
        auto count = [&] (int from, int hop, int most) { return std::min (most, (std::max (0, k->frames - from) + hop - 1) / hop); };
        k->partsA = count (ConvKernel::kHead, ConvKernel::kHopA, ConvKernel::kPartsA);
        for (int s = 0; s < ConvKernel::kStages; ++s) k->parts[s] = count (ConvKernel::kFrom[s], ConvKernel::kHop[s], ConvKernel::kMost[s]);
        const int biggest = 2 * ConvKernel::kHop[ConvKernel::kStages - 1];
        std::vector<float> re (static_cast<size_t> (biggest), 0.0f), im (static_cast<size_t> (biggest), 0.0f);
        for (int c = 0; c < k->channels; ++c)
        {
            const float* h = c == 0 ? left : right;
            auto at = [&] (int i) { return i < k->frames ? h[i] : 0.0f; };
            k->head[size_t (c)].assign (size_t (ConvKernel::kHead), 0.0f);
            for (int i = 0; i < ConvKernel::kHead; ++i) k->head[size_t (c)][size_t (ConvKernel::kHead - 1 - i)] = at (i);
            auto parts = [&] (std::vector<float>& out, int n, int hop, int from)
            {
                const Fft f (2 * hop);
                const int bins = hop + 1;
                out.assign (size_t (n) * size_t (2 * bins), 0.0f);
                for (int p = 0; p < n; ++p)
                {
                    std::fill (re.begin(), re.begin() + 2 * hop, 0.0f);
                    std::fill (im.begin(), im.begin() + 2 * hop, 0.0f);
                    for (int i = 0; i < hop; ++i) re[size_t (i)] = at (from + p * hop + i);
                    f.forward (re.data(), im.data());
                    float* o = out.data() + size_t (p) * size_t (2 * bins);
                    std::copy (re.begin(), re.begin() + bins, o);
                    std::copy (im.begin(), im.begin() + bins, o + bins);
                }
            };
            parts (k->specA[size_t (c)], k->partsA, ConvKernel::kHopA, ConvKernel::kHead);
            for (int s = 0; s < ConvKernel::kStages; ++s) parts (k->spec[size_t (s)][size_t (c)], k->parts[s], ConvKernel::kHop[s], ConvKernel::kFrom[s]);
        }
        return k;
    }

    class Convolver
    {
    public:
        using Kernel = std::shared_ptr<const ConvKernel>;
        static constexpr int kFade = 4096;          // one large hop

        /** Makes room for impulse responses of up to this many samples. Not for the audio thread. */
        void prepare (int maxFrames)
        {
            for (int s = 0; s < kStages; ++s)
            {
                Stage& S = stage[size_t (s)];
                S.hop = ConvKernel::kHop[s]; S.bins = S.hop + 1; S.slices = S.hop / kHopA; S.spread = S.slices >= 16;
                S.slots = std::max (1, std::min (ConvKernel::kMost[s], (std::max (0, maxFrames - ConvKernel::kFrom[s]) + S.hop - 1) / S.hop));
                S.fft = std::make_unique<Fft> (2 * S.hop);
                for (auto& c : S.ch)
                {
                    c.prev.assign (size_t (S.hop), 0.0f); c.cur.assign (size_t (S.hop), 0.0f);
                    c.fdl.assign (size_t (S.slots) * size_t (2 * S.bins), 0.0f);
                    for (int j = 0; j < 2; ++j) { c.out[size_t (j)].assign (size_t (S.hop), 0.0f); c.job[size_t (j)].assign (size_t (S.hop), 0.0f); c.acc[size_t (j)].assign (size_t (4 * S.hop), 0.0f); }
                }
            }
            for (auto& c : ch) c.fdlA.assign (size_t (kPartsA) * size_t (2 * kBinsA), 0.0f);
            wr.assign (size_t (2 * ConvKernel::kHop[kStages - 1]), 0.0f);
            wi.assign (wr.size(), 0.0f);
            reset();
        }

        /** Forgets the sound inside. A kernel on its way in is in at once. */
        void reset()
        {
            if (pending) { retire (next); next = std::move (pending); }
            if (next) { retire (cur); cur = std::move (next); }
            fading = false; fadePos = 0;
            for (auto& c : ch)
            {
                c.ring.fill (0.0f); c.prevA.fill (0.0f); c.curA.fill (0.0f);
                for (auto& o : c.outA) o.fill (0.0f);
            }
            for (auto& S : stage)
            {
                for (auto& c : S.ch)
                {
                    std::fill (c.prev.begin(), c.prev.end(), 0.0f); std::fill (c.cur.begin(), c.cur.end(), 0.0f);
                    for (int j = 0; j < 2; ++j) { std::fill (c.out[size_t (j)].begin(), c.out[size_t (j)].end(), 0.0f); std::fill (c.job[size_t (j)].begin(), c.job[size_t (j)].end(), 0.0f); }
                }
                S.fill = S.pos = S.valid = 0; S.slice = S.slices; S.outHasNext = S.jobHasNext = false; S.jobK[0] = S.jobK[1] = nullptr;
            }
            ringPos = fillA = posA = validA = 0;
        }

        /** Gives the convolver a new impulse response. Call from the audio thread (it takes no memory).
            `now`: at once and from silence (for loading and for offline work); otherwise faded in. */
        void setKernel (Kernel k, bool now = false)
        {
            retire (pending);
            pending = std::move (k);
            if (now) { retire (cur); retire (next); cur = std::move (pending); reset(); }
        }

        /** A kernel that is no longer in use, or null. Call from the audio thread after `process` and let the
            kernel go somewhere else, so that its memory is never given back on the audio thread. */
        Kernel takeRetired()
        {
            for (auto& r : retired) if (r) return std::move (r);
            return nullptr;
        }

        const ConvKernel* kernel() const { return cur.get(); }
        bool changing() const { return fading || next || pending; }

        /** Convolves n samples. `inR`/`outR` may be null (mono). In and out may not be the same buffers. */
        void process (const float* inL, const float* inR, float* outL, float* outR, int n)
        {
            const int numCh = inR != nullptr && outR != nullptr ? 2 : 1;
            const float* in[2] = { inL, inR };
            float* out[2] = { outL, outR };
            int done = 0;
            while (done < n)
            {
                const int m = std::min (n - done, kHopA - fillA);
                const ConvKernel* k0 = cur.get(); const ConvKernel* k1 = fading ? next.get() : nullptr;
                for (int c = 0; c < numCh; ++c)
                {
                    Ch& C = ch[size_t (c)];
                    const float* x = in[c] + done;
                    const float* h0 = k0 ? k0->head[size_t (std::min (c, k0->channels - 1))].data() : nullptr;
                    const float* h1 = k1 ? k1->head[size_t (std::min (c, k1->channels - 1))].data() : nullptr;
                    float y0[kHopA], y1[kHopA];
                    int rp = ringPos;
                    for (int i = 0; i < m; ++i)
                    {
                        C.ring[size_t (rp)] = C.ring[size_t (rp + kHead)] = x[i];
                        const float* past = C.ring.data() + rp + 1;        // the last 64 samples, oldest first
                        rp = (rp + 1) & (kHead - 1);
                        y0[i] = C.outA[0][size_t (fillA + i)] + (h0 ? dot (h0, past) : 0.0f);
                        if (k1) y1[i] = C.outA[1][size_t (fillA + i)] + dot (h1, past);
                    }
                    std::copy (x, x + m, C.curA.data() + fillA);
                    for (auto& S : stage)
                    {
                        auto& SC = S.ch[size_t (c)];
                        std::copy (x, x + m, SC.cur.data() + S.fill);
                        const float* o0 = SC.out[0].data() + S.fill;
                        for (int i = 0; i < m; ++i) y0[i] += o0[i];
                        if (k1) { const float* o1 = SC.out[1].data() + S.fill; for (int i = 0; i < m; ++i) y1[i] += o1[i]; }
                    }
                    if (k1) for (int i = 0; i < m; ++i) y0[i] += (y1[i] - y0[i]) * float (scurve (double (fadePos + i) / kFade));
                    std::copy (y0, y0 + m, out[c] + done);
                }
                ringPos = (ringPos + m) & (kHead - 1);
                fillA += m; done += m;
                for (auto& S : stage) S.fill += m;
                if (fading) fadePos += m;
                if (fillA == kHopA) boundary (numCh);
            }
        }

    private:
        static constexpr int kHead = ConvKernel::kHead, kHopA = ConvKernel::kHopA, kPartsA = ConvKernel::kPartsA,
                             kBinsA = ConvKernel::kBinsA, kStages = ConvKernel::kStages;

        struct Ch
        {
            std::array<float, 2 * kHead> ring {};
            std::array<float, kHopA> prevA {}, curA {};
            std::array<std::array<float, kHopA>, 2> outA {};        // [0] the kernel in use, [1] the one fading in
            std::vector<float> fdlA;                                // the spectra of the last hops of input
        };
        struct Stage
        {
            struct SCh
            {
                std::vector<float> prev, cur, fdl;
                std::array<std::vector<float>, 2> out, job, acc;    // [0] the kernel in use, [1] the one fading in; acc: real, imaginary
            };
            int hop = 0, bins = 0, slots = 1, slices = 1;
            bool spread = false;                // a transform is work enough for one hop of 64: one at a time
            int fill = 0, pos = 0, valid = 0, slice = 0, jobValid = 0;
            bool outHasNext = false, jobHasNext = false;
            const ConvKernel* jobK[2] = { nullptr, nullptr };
            std::unique_ptr<Fft> fft;
            std::array<SCh, 2> ch;
        };

        //  (four sums side by side, so that the compiler can do four multiplications at a time)
        static inline float dot (const float* a, const float* b)
        {
            float s0 = 0.0f, s1 = 0.0f, s2 = 0.0f, s3 = 0.0f;
            for (int i = 0; i < kHead; i += 4) { s0 += a[i] * b[i]; s1 += a[i + 1] * b[i + 1]; s2 += a[i + 2] * b[i + 2]; s3 += a[i + 3] * b[i + 3]; }
            return (s0 + s1) + (s2 + s3);
        }

        //  acc += x * h, bin by bin (complex)
        //  (the arrays never overlap; saying so lets the compiler take several bins at a time)
        static inline void mac (float* __restrict accRe, float* __restrict accIm, const float* __restrict x, const float* __restrict h, int bins)
        {
            const float* __restrict xr = x; const float* __restrict xi = x + bins; const float* __restrict hr = h; const float* __restrict hi = h + bins;
            for (int i = 0; i < bins; ++i)
            {
                accRe[i] += xr[i] * hr[i] - xi[i] * hi[i];
                accIm[i] += xr[i] * hi[i] + xi[i] * hr[i];
            }
        }

        //  the spectrum of the last two hops into a slot of the history
        void analyse (const float* prev, const float* now, int hop, const Fft& f, float* slot)
        {
            std::copy (prev, prev + hop, wr.data());
            std::copy (now, now + hop, wr.data() + hop);
            std::fill (wi.begin(), wi.begin() + 2 * hop, 0.0f);
            f.forward (wr.data(), wi.data());
            std::copy (wr.data(), wr.data() + hop + 1, slot);
            std::copy (wi.data(), wi.data() + hop + 1, slot + hop + 1);
        }

        //  half a spectrum back to sound; the second half of the result is the part that is right
        static void synthesise (float* accRe, float* accIm, int hop, const Fft& f, float* out)
        {
            for (int i = 1; i < hop; ++i) { accRe[2 * hop - i] = accRe[i]; accIm[2 * hop - i] = -accIm[i]; }
            f.inverse (accRe, accIm);
            std::copy (accRe + hop, accRe + 2 * hop, out);
        }

        void retire (Kernel& k)
        {
            if (! k) return;
            for (auto& r : retired) if (! r) { r = std::move (k); return; }
            k.reset();          // nobody collected eight of them: let it go here rather than keep it for ever
        }

        //  One share of a stretch's work, done at a hop of 64.
        //  Medium (8 shares): transform in, an eighth of the multiplying each time, transform out.
        //  Large (64 shares): a transform is too much for one share, so each is done in four parts: left in (4), right
        //  in (4), 48 shares of multiplying, left out (4), right out (4).
        void work (int s, int numCh)
        {
            Stage& S = stage[size_t (s)];
            const int step = S.slice, n2 = 2 * S.hop;
            //  the four parts of a transform, about equally heavy: putting in order, then the rounds up to these lengths
            const int upTo[4] = { 0, 64, 1024, n2 };
            auto in = [&] (int c, int part)         // part -1: all of it
            {
                auto& C = S.ch[size_t (c)];
                float* re = C.acc[0].data(); float* im = re + n2;
                if (part <= 0)
                {
                    std::copy (C.prev.begin(), C.prev.end(), re);
                    std::copy (C.job[0].begin(), C.job[0].end(), re + S.hop);
                    std::fill (im, im + n2, 0.0f);
                    std::copy (C.job[0].begin(), C.job[0].end(), C.prev.begin());
                    S.fft->order (re, im);
                }
                if (part < 0) S.fft->rounds (re, im, -1.0f, 2, n2);
                else if (part > 0) S.fft->rounds (re, im, -1.0f, part == 1 ? 2 : 2 * upTo[part - 1], upTo[part]);
                if (part < 0 || part == 3)
                {
                    float* slot = C.fdl.data() + size_t (S.pos) * size_t (2 * S.bins);
                    std::copy (re, re + S.bins, slot);
                    std::copy (im, im + S.bins, slot + S.bins);
                    for (auto& a : C.acc) std::fill (a.begin(), a.end(), 0.0f);
                }
            };
            auto out = [&] (int c, int part)
            {
                auto& C = S.ch[size_t (c)];
                for (int j = 0; j < 2; ++j)
                {
                    if (! S.jobK[j]) { if (part < 0 || part == 3) std::fill (C.job[size_t (j)].begin(), C.job[size_t (j)].end(), 0.0f); continue; }
                    float* re = C.acc[size_t (j)].data(); float* im = re + n2;
                    if (part <= 0)
                    {
                        for (int i = 1; i < S.hop; ++i) { re[n2 - i] = re[i]; im[n2 - i] = -im[i]; }     // the other half of the spectrum mirrors the first
                        S.fft->order (re, im);
                    }
                    if (part < 0) S.fft->rounds (re, im, 1.0f, 2, n2);
                    else if (part > 0) S.fft->rounds (re, im, 1.0f, part == 1 ? 2 : 2 * upTo[part - 1], upTo[part]);
                    if (part < 0 || part == 3)
                    {
                        const float g = 1.0f / float (n2);
                        for (int i = 0; i < S.hop; ++i) C.job[size_t (j)][size_t (i)] = re[S.hop + i] * g;      // the second half is the part that is right
                    }
                }
            };
            const int first = S.spread ? 8 : 0, shares = S.spread ? S.slices - 16 : S.slices;
            if (S.spread) { if (step < 8 && step / 4 < numCh) in (step / 4, step % 4); }
            else if (step == 0) for (int c = 0; c < numCh; ++c) in (c, -1);
            if (step >= first && step < first + shares)
                for (int j = 0; j < 2; ++j)
                {
                    const ConvKernel* k = S.jobK[j];
                    if (! k) continue;
                    const int parts = std::min (std::min (k->parts[s], S.slots), S.jobValid), share = step - first;
                    const int from = int (int64_t (share) * parts / shares), to = int (int64_t (share + 1) * parts / shares);
                    for (int c = 0; c < numCh; ++c)
                    {
                        auto& C = S.ch[size_t (c)];
                        const float* h = k->spec[size_t (s)][size_t (std::min (c, k->channels - 1))].data();
                        float* accRe = C.acc[size_t (j)].data(); float* accIm = accRe + n2;
                        for (int p = from; p < to; ++p)
                            mac (accRe, accIm, C.fdl.data() + size_t ((S.pos - p + S.slots) % S.slots) * size_t (2 * S.bins), h + size_t (p) * size_t (2 * S.bins), S.bins);
                    }
                }
            if (S.spread) { const int t = step - (S.slices - 8); if (t >= 0 && t / 4 < numCh) out (t / 4, t % 4); }
            else if (step == S.slices - 1) for (int c = 0; c < numCh; ++c) out (c, -1);
            if (++S.slice == S.slices) { S.jobHasNext = S.jobK[1] != nullptr; S.jobK[0] = S.jobK[1] = nullptr; }
        }

        void boundary (int numCh)
        {
            fillA = 0;
            bool full[kStages];
            for (int s = 0; s < kStages; ++s)
            {
                Stage& S = stage[size_t (s)];
                full[s] = S.fill == S.hop;
                if (! full[s]) continue;
                S.fill = 0;
                for (int c = 0; c < numCh; ++c) std::swap (S.ch[size_t (c)].out, S.ch[size_t (c)].job);     // what was worked out is now what is heard
                S.outHasNext = S.jobHasNext;
            }
            if (full[kStages - 1])          // a change of impulse response moves on where the large stretch does
            {
                if (fading && fadePos >= kFade)
                {
                    retire (cur); cur = std::move (next); fading = false; fadePos = 0;
                    for (auto& S : stage)
                    {
                        for (int c = 0; c < numCh; ++c) std::swap (S.ch[size_t (c)].out[0], S.ch[size_t (c)].out[1]);
                        S.outHasNext = false;
                    }
                }
                if (! fading && next && stage[kStages - 1].outHasNext) { fading = true; fadePos = 0; }
                if (! fading && ! next && pending) next = std::move (pending);
            }
            for (int s = 0; s < kStages; ++s)
            {
                Stage& S = stage[size_t (s)];
                if (full[s])
                {
                    S.pos = (S.pos + 1) % S.slots;
                    //  the hop just gathered is put aside (in the place the result will go) for the transform to pick up
                    for (int c = 0; c < numCh; ++c) std::copy (S.ch[size_t (c)].cur.begin(), S.ch[size_t (c)].cur.end(), S.ch[size_t (c)].job[0].begin());
                    S.valid = std::min (S.slots, S.valid + 1);
                    S.jobK[0] = cur.get(); S.jobK[1] = next.get(); S.jobValid = S.valid; S.slice = 0;
                }
                if (S.slice < S.slices) work (s, numCh);
            }
            //  the small stretch: all of it now, it is needed for the very next sample
            posA = (posA + 1) % kPartsA;
            validA = std::min (int (kPartsA), validA + 1);
            const ConvKernel* ks[2] = { cur.get(), fading ? next.get() : nullptr };
            for (int c = 0; c < numCh; ++c)
            {
                Ch& C = ch[size_t (c)];
                analyse (C.prevA.data(), C.curA.data(), kHopA, fftA, C.fdlA.data() + size_t (posA) * size_t (2 * kBinsA));
                C.prevA = C.curA;
                for (int j = 0; j < 2; ++j)
                {
                    const ConvKernel* k = ks[j];
                    if (! k) { C.outA[size_t (j)].fill (0.0f); continue; }
                    float accRe[2 * kHopA] = {}, accIm[2 * kHopA] = {};
                    const float* h = k->specA[size_t (std::min (c, k->channels - 1))].data();
                    const int parts = std::min (k->partsA, validA);
                    for (int p = 0; p < parts; ++p)
                        mac (accRe, accIm, C.fdlA.data() + size_t ((posA - p + kPartsA) % kPartsA) * size_t (2 * kBinsA), h + size_t (p) * size_t (2 * kBinsA), kBinsA);
                    synthesise (accRe, accIm, kHopA, fftA, C.outA[size_t (j)].data());
                }
            }
        }

        Kernel cur, next, pending;
        std::array<Kernel, 8> retired;
        std::array<Ch, 2> ch;
        std::array<Stage, kStages> stage;
        Fft fftA { 2 * kHopA };
        std::vector<float> wr, wi;
        int ringPos = 0, fillA = 0, posA = 0, validA = 0, fadePos = 0;
        bool fading = false;
    };
}
