// COPIED from Spor by its tools/sync-loud.mjs: change it there, not here.
#pragma once

// Spor stock effects: a plain fast Fourier transform (power-of-two sizes, real and imaginary parts in
// separate arrays). Small and dependable rather than the fastest there is: in the convolver the time goes to
// multiplying spectra, not to transforming them.

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

namespace tidespor::dsp
{
    class Fft
    {
    public:
        explicit Fft (int size) : n (size), rev (size_t (size))
        {
            int bits = 0;
            while ((1 << bits) < n) ++bits;
            for (int i = 0; i < n; ++i)
            {
                int r = 0;
                for (int b = 0; b < bits; ++b) if (i & (1 << b)) r |= 1 << (bits - 1 - b);
                rev[size_t (i)] = r;
            }
            //  the turning factors of each round one after the other, so the inner loop reads straight through them
            for (int len = 2; len <= n; len <<= 1)
                for (int k = 0; k < len / 2; ++k)
                {
                    const double a = 6.283185307179586476925 * k / len;
                    cosT.push_back (float (std::cos (a)));
                    sinT.push_back (float (std::sin (a)));
                }
        }
        int size() const { return n; }
        void forward (float* re, float* im) const { order (re, im); rounds (re, im, -1.0f, 2, n); }
        void inverse (float* re, float* im) const { order (re, im); rounds (re, im, 1.0f, 2, n); scale (re, im); }

        //  The same in pieces, for doing a large transform a part at a time: `order` first, then `rounds` for
        //  lengths 2 up to the size (in as many calls as wanted; sign -1 forward, +1 back), and after a
        //  transform back `scale`.
        void order (float* re, float* im) const
        {
            for (int i = 0; i < n; ++i)
            {
                const int j = rev[size_t (i)];
                if (i < j) { std::swap (re[i], re[j]); std::swap (im[i], im[j]); }
            }
        }
        void scale (float* re, float* im) const
        {
            const float s = 1.0f / float (n);
            for (int i = 0; i < n; ++i) { re[i] *= s; im[i] *= s; }
        }
        void rounds (float* re, float* im, float sign, int firstLen, int lastLen) const
        {
            //  the first two rounds have no real multiplying in them and are written out: as plain loops they are
            //  several times faster than the general round, which is made for long stretches
            if (firstLen <= 2 && lastLen >= 2 && n >= 2)
            {
                for (int i = 0; i < n; i += 2)
                {
                    const float ar = re[i], ai = im[i], br = re[i + 1], bi = im[i + 1];
                    re[i] = ar + br; im[i] = ai + bi; re[i + 1] = ar - br; im[i + 1] = ai - bi;
                }
                firstLen = 4;
            }
            if (firstLen == 4 && lastLen >= 4 && n >= 4)
            {
                for (int i = 0; i < n; i += 4)
                {
                    const float ar = re[i], ai = im[i], br = re[i + 2], bi = im[i + 2];
                    re[i] = ar + br; im[i] = ai + bi; re[i + 2] = ar - br; im[i + 2] = ai - bi;
                    const float cr = re[i + 1], ci = im[i + 1], tr = -im[i + 3] * sign, ti = re[i + 3] * sign;     // times i or -i
                    re[i + 1] = cr + tr; im[i + 1] = ci + ti; re[i + 3] = cr - tr; im[i + 3] = ci - ti;
                }
                firstLen = 8;
            }
            const float* cs = cosT.data() + (firstLen / 2 - 1); const float* sn = sinT.data() + (firstLen / 2 - 1);
            for (int len = firstLen; len <= std::min (lastLen, n); len <<= 1)
            {
                const int half = len / 2;
                for (int i = 0; i < n; i += len)
                {
                    float* __restrict ar = re + i; float* __restrict ai = im + i; float* __restrict br = ar + half; float* __restrict bi = ai + half;
                    const float* __restrict wrp = cs; const float* __restrict wip = sn;
                    for (int k = 0; k < half; ++k)
                    {
                        const float wr = wrp[k], wi = sign * wip[k];
                        const float tr = br[k] * wr - bi[k] * wi, ti = br[k] * wi + bi[k] * wr;
                        br[k] = ar[k] - tr; bi[k] = ai[k] - ti;
                        ar[k] += tr; ai[k] += ti;
                    }
                }
                cs += half; sn += half;
            }
        }

    private:
        int n;
        std::vector<int> rev;
        std::vector<float> cosT, sinT;
    };
}
