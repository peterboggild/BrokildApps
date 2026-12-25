// COPIED from Spor by its tools/sync-loud.mjs: change it there, not here.
#pragma once

// Spor stock effects: small things they share.
// Smoothing and crossfading follow DRUMEQ's engine (BrokildApps, vst3-apps/drumeq/plugin/engine/de_engine.*).

#include <algorithm>
#include <cmath>

namespace tidespor::dsp
{
    constexpr int kMaxCh = 2;
    constexpr int kSub = 16;                 // controls move once per 16 samples and ramp in between

    inline double dbToLin (double db) { return std::pow (10.0, db / 20.0); }
    inline double clamp01 (double v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }
    //  a crossfade along an S, not a line: a line's corners are kinks
    inline double scurve (double x) { return x * x * (3.0 - 2.0 * x); }

    //  a knob's value on its way to where it was set
    struct Smooth
    {
        double cur = 0, tgt = 0;
        void snap (double v) { cur = tgt = v; }
        bool step (double a)       // true while moving
        {
            if (cur == tgt) return false;
            cur = tgt + (cur - tgt) * a;
            if (std::fabs (cur - tgt) < 1e-7 * (1.0 + std::fabs (tgt))) cur = tgt;
            return true;
        }
    };

    //  a switch on its way: walks in a straight line to 0 or 1
    inline void walk (double& w, double target, double step)
    {
        if (w < target) w = std::min (target, w + step);
        else if (w > target) w = std::max (target, w - step);
    }
}
