// ORGAN DONOR - TONEWHEEL.  See od_tonewheel.h for what is modelled and why.
#include "od_tonewheel.h"
#include <cstring>

namespace od {

namespace {
// The twelve gear pairs, C..B (driving / driven teeth): the B-3's own temperament.
constexpr double kRatio[12] = { 85.0/104, 71.0/82, 67.0/73, 105.0/108, 103.0/100, 84.0/77,
                                74.0/64,  98.0/80, 96.0/74, 88.0/64,   67.0/46,   108.0/70 };
constexpr int kBarOffset[9] = { -12, 7, 0, 12, 19, 24, 28, 31, 36 };   // 16' 5 1/3' 8' 4' 2 2/3' 2' 1 3/5' 1 1/3' 1'
constexpr int kStride = Tonewheel::NWHEELS + 1;

// One busbar connection waiting to be summed this sample.
struct Touch { int bar, wheel; };
}

double Tonewheel::wheelHz (int w)
{
    if (w < 1) w = 1;
    if (w > NWHEELS) w = NWHEELS;
    if (w <= 84)
    {
        const int o = (w - 1) / 12, n = (w - 1) % 12;
        return 20.0 * kRatio[n] * double (2 << o);        // 2, 4, ... 128 teeth
    }
    // the top seven wheels have 192 teeth and ride on the F..B gears (C8..F#8)
    return 20.0 * kRatio[5 + (w - 85)] * 192.0;
}

int Tonewheel::wheelFor (int manual, int note, int bar)
{
    int w;
    if (manual == PEDAL)
    {
        static constexpr int pedOff[9] = { 0, 12, 19, 24, 0, 0, 0, 0, 0 };   // the pedal's composite partials
        w = note - 36 + 1 + pedOff[bar];     // the 16' sounds an octave below the key
        while (w < 1) w += 12;
        while (w > NWHEELS) w -= 12;
        return w;
    }
    w = note - 36 + 13 + kBarOffset[bar];
    while (w < 13) w += 12;                 // the manuals never reach the pedal's complex wheels 1-12 (foldback)
    while (w > NWHEELS) w -= 12;            // and fold back at the top
    return w;
}

void Tonewheel::prepare (double sampleRate, int)
{
    fs = sampleRate;
    sine.resize (SINE_N + 1);
    for (int i = 0; i <= SINE_N; ++i) sine[i] = (float) std::sin (kTwoPi * i / SINE_N);

    Rng r (0x0A1B2C3Du);
    for (int w = 1; w <= NWHEELS; ++w)
    {
        inc[w] = wheelHz (w) / fs;
        phase[w] = r.uni();
        // tooth shape: the lowest octave's wheels are complex (odd harmonics, for the pedals' presence);
        // every wheel carries a trace of 2nd harmonic from tooth eccentricity
        a3[w] = w <= 12 ? 0.18f : (w <= 24 ? 0.025f : 0.008f);
        a2[w] = 0.012f + 0.006f * (float) r.uni();
        // the resistor taper: a little down at the bottom, more down towards the top (the generator's filters)
        const float x = (w - 46.0f) / 45.0f;
        float tdb = -1.5f * x * x - (x > 0 ? 4.5f * x * x : 0.0f);
        taper[w] = (float) dbToGain (tdb);
        scatter[w] = (float) r.bip();       // scaled by AGE in setParams
        leakGain[w] = (float) (0.5 + r.uni());
    }
    for (int m = 0; m < NUM_MANUALS; ++m)
        for (int k = 0; k < NKEYS; ++k)
            for (int b = 0; b < 9; ++b) wmap[m][k][b] = wheelFor (m, k, b);
    busLpA = (float) std::exp (-kTwoPi * 9000.0 / fs);
    reset();
    setParams (P);
}

void Tonewheel::reset()
{
    for (int m = 0; m < NUM_MANUALS; ++m)
    {
        for (int k = 0; k < NKEYS; ++k) keys[m][k] = Key();
        for (int b = 0; b < 9; ++b) barNow[m][b] = barGain[m][b];
        busLp[m] = 0;
    }
    std::memset (gs, 0, sizeof (gs));
    percEnv = 0; percGainNow = percGain; upperDown = 0; noiseLp = 0;
    for (auto& v : active) v.clear();
    leakEnv = 0;
}

void Tonewheel::setParams (const ToneParams& p)
{
    P = p;
    auto bar = [] (float n) { n = clampf (n, 0, 8); return n < 0.5f ? 0.0f : (float) dbToGain (-3.0 * (8.0 - n)); };
    for (int m = 0; m < 2; ++m)
        for (int b = 0; b < 9; ++b) barGain[m][b] = bar (P.bars[m][b]);
    // percussion: the 1' busbar is its trigger, so the 1' drawbar goes silent; NORM volume drops the manual 3 dB
    if (P.percOn)
    {
        barGain[UPPER][8] = 0;
        if (! P.percSoft) for (int b = 0; b < 8; ++b) barGain[UPPER][b] *= 0.708f;
    }
    // pedal: 16' and 8' drawbars, each a composite of partials
    const float l16 = bar (P.bars[PEDAL][0]), l8 = bar (P.bars[PEDAL][1]);
    for (int b = 0; b < 9; ++b) barGain[PEDAL][b] = 0;
    barGain[PEDAL][0] = l16;
    barGain[PEDAL][1] = 0.30f * l16 + l8;
    barGain[PEDAL][2] = 0.12f * l16 + 0.15f * l8;
    barGain[PEDAL][3] = 0.30f * l8;

    percGain = P.percOn ? (P.percSoft ? 0.78f : 1.77f) : 0.0f;   // a notch up (+3 dB) on the owner's ear, 2026-12-11
    const double t60 = P.percFast ? 1.2 : 3.6;
    percDecay = (float) std::exp (std::log (0.001) / (t60 * fs));

    // contact behaviour from CLICK: the ramp of one closing contact, 0.03 ms (a hard click) .. 4 ms (smooth)
    const double rampMs = 0.03 * std::pow (4.0 / 0.03, 1.0 - clampd (P.click, 0, 1));
    rampStep = (float) (1.0 / std::max (1.0, rampMs * 1e-3 * fs));
    pedalRampStep = std::min (rampStep, (float) (1.0 / std::max (1.0, 0.8e-3 * fs)));
    ageNow = clampf (P.age, 0, 1);
    //  a dirty contact crackles while it moves: worn contacts (AGE), heard only as much as the contacts are heard
    //  (KEY CLICK) - at KEY CLICK 0 the keys are silent whatever the wear (the owner, 2026-12-12: clicks at 0)
    crackle = ageNow * clampf (P.click, 0, 1);
    for (int w = 1; w <= NWHEELS; ++w) levelNow[w] = taper[w] * (float) dbToGain (2.5 * ageNow * scatter[w]);
    const float lk = clampf (P.leak, 0, 1);
    xtPartner = 0.012f * lk;              // compartment partner, -38 dB at full LEAK
    xtNeighbour = 0.004f * lk;            // a keyed busbar picks up the wheels beside it
    bgLeak = 0.0009f * lk;                // every wheel into the output, faint
}

void Tonewheel::schedule (Key& k, int manual, bool closing, float vel)
{
    const double ms = fs * 1e-3;
    const float click = clampf (P.click, 0, 1);
    // contacts close over a few ms, faster when the key is struck harder; they open faster still
    const double spread = closing ? (0.7 + 3.5 * (1.0 - clampd (vel, 0, 1))) : 0.9;
    for (int b = 0; b < 9; ++b)
    {
        Contact& c = k.c[b];
        c.n = 0; c.idx = 0; c.t = 0;
        auto add = [&] (double tMs, float tgt) { if (c.n < 8) { c.ev[c.n].t = (int) (tMs * ms); c.ev[c.n].tgt = tgt; ++c.n; } };
        double t = rng.uni() * spread;
        add (t, closing ? 1.f : 0.f);
        if (manual == PEDAL) continue;     // the pedal contacts are heavier and do not chatter
        // bounce: make-break-make within a fraction of a millisecond, more with CLICK, fewer on release
        const int nb = (int) std::floor (click * (closing ? 3.2 : 1.4) * rng.uni());
        for (int i = 0; i < nb; ++i)
        {
            t += 0.05 + 0.35 * rng.uni();          // stays made (or open)
            add (t, closing ? 0.f : 1.f);
            t += 0.02 + 0.13 * rng.uni();          // the bounce
            add (t, closing ? 1.f : 0.f);
        }
    }
}

void Tonewheel::noteOn (int manual, int note, float vel)
{
    if (manual < 0 || manual >= NUM_MANUALS || note < 0 || note >= NKEYS) return;
    Key& k = keys[manual][note];
    if (manual == UPPER && ! k.down)
    {
        // single trigger: only a key struck with no other upper key held restarts the percussion
        if (upperDown == 0) percEnv = 1.0f;
        ++upperDown;
    }
    k.down = true;
    schedule (k, manual, true, vel);
    if (! k.listed) { k.listed = true; active[manual].push_back (note); }
}

void Tonewheel::noteOff (int manual, int note)
{
    if (manual < 0 || manual >= NUM_MANUALS || note < 0 || note >= NKEYS) return;
    Key& k = keys[manual][note];
    if (! k.down) return;
    k.down = false;
    if (manual == UPPER && upperDown > 0) --upperDown;
    schedule (k, manual, false, 0.5f);
}

void Tonewheel::allNotesOff()
{
    for (int m = 0; m < NUM_MANUALS; ++m)
        for (int n : active[m]) noteOff (m, n);
}

bool Tonewheel::idle() const
{
    return active[0].empty() && active[1].empty() && active[2].empty() && leakEnv < 1e-5f;
}

void Tonewheel::render (float* upper, float* lower, float* pedal, int n)
{
    float* outs[NUM_MANUALS] = { upper, lower, pedal };
    float wheel[kStride];
    float raw[kStride];
    Touch touched[9 * 64];
    const float smooth = (float) std::exp (-1.0 / (0.004 * fs));
    const float leakSm = (float) std::exp (-1.0 / (0.6 * fs));
    const bool anyKey = ! (active[0].empty() && active[1].empty() && active[2].empty());

    for (int i = 0; i < n; ++i)
    {
        // 1. the shaft turns: every wheel, always
        for (int w = 1; w <= NWHEELS; ++w)
        {
            double ph = phase[w] + inc[w] * pitch;
            if (ph >= 1.0) ph -= 1.0;
            phase[w] = ph;
            const double x = ph * SINE_N;
            const int j = (int) x; const float f = (float) (x - j);
            float s = sine[j] + f * (sine[j + 1] - sine[j]);
            auto lookup = [&] (double p) { p -= std::floor (p); const double y = p * SINE_N; const int q = (int) y;
                                           return sine[q] + (float) (y - q) * (sine[q + 1] - sine[q]); };
            s += a2[w] * lookup (2.0 * ph + 0.25) + a3[w] * lookup (3.0 * ph);
            raw[w] = s * levelNow[w];
        }
        for (int w = 1; w <= NWHEELS; ++w)
        {
            const int p = w <= 43 ? w + 48 : (w >= 49 ? w - 48 : 0);
            wheel[w] = raw[w] + (p ? xtPartner * raw[p] : 0.0f);
        }
        wheel[0] = 0;

        // 2. each manual: contacts move, connections land on the busbars (in parallel: the strongest, not the sum)
        for (int m = 0; m < NUM_MANUALS; ++m)
        {
            float bus[9] = {};
            int nt = 0;
            const float step = m == PEDAL ? pedalRampStep : rampStep;
            float percSum = 0;
            for (int note : active[m])
            {
                Key& k = keys[m][note];
                for (int b = 0; b < 9; ++b)
                {
                    Contact& c = k.c[b];
                    while (c.idx < c.n && c.t >= c.ev[c.idx].t) c.target = c.ev[c.idx++].tgt;
                    ++c.t;
                    if (c.gate < c.target) c.gate = std::min (c.target, c.gate + step);
                    else if (c.gate > c.target) c.gate = std::max (c.target, c.gate - step);
                    float g = c.gate;
                    if (g <= 0) continue;
                    if (g < 1 && crackle > 0)    // a dirty contact crackles while it moves
                        g = clampf (g + crackle * 0.25f * (float) rng.bip() * g * (1 - g) * 4, 0, 1);
                    if (m == UPPER && b == 8)    // the 1' contact keys the percussion
                        percSum += g * wheel[wmap[UPPER][note][P.perc3rd ? 4 : 3]];
                    const int w = wmap[m][note][b];
                    float& slot = gs[m][b][w];
                    if (slot == 0 && nt < 9 * 64) touched[nt++] = { b, w };
                    if (g > slot) slot = g;
                }
            }
            for (int t = 0; t < nt; ++t)
            {
                const int b = touched[t].bar, w = touched[t].wheel;
                float& slot = gs[m][b][w];
                const float wn = (w > 1 ? wheel[w - 1] : 0.0f) + (w < NWHEELS ? wheel[w + 1] : 0.0f);
                bus[b] += slot * (wheel[w] + xtNeighbour * wn);
                slot = 0;
            }
            // the busbars load the generator: a full chord is not nine times one note
            const float loadT = 1.0f / std::sqrt (1.0f + 0.012f * (float) nt);
            load[m] = loadT + smooth * (load[m] - loadT);
            float s = 0;
            for (int b = 0; b < 9; ++b)
            {
                barNow[m][b] = barGain[m][b] + smooth * (barNow[m][b] - barGain[m][b]);
                s += barNow[m][b] * bus[b];
            }
            s *= load[m];
            if (m == UPPER)
            {
                percGainNow = percGain + smooth * (percGainNow - percGain);
                s += percGainNow * percEnv * percSum;
                percEnv *= percDecay;
            }
            outs[m][i] = s;
        }

        // 3. leakage: the whole generator, faintly, behind whatever is played
        leakEnv = (anyKey ? 1.0f : 0.0f) + leakSm * (leakEnv - (anyKey ? 1.0f : 0.0f));
        if (bgLeak > 0 && leakEnv > 1e-5f)
        {
            float l = 0;
            for (int w = 13; w <= NWHEELS; ++w) l += leakGain[w] * wheel[w];
            upper[i] += bgLeak * leakEnv * l;
        }
    }

    // a gentle roll-off: the busbars, the matching transformer
    for (int m = 0; m < NUM_MANUALS; ++m)
    {
        float z = busLp[m];
        for (int i = 0; i < n; ++i) { z = outs[m][i] + busLpA * (z - outs[m][i]); outs[m][i] = z * kOutScale; }
        busLp[m] = undenorm (z);
    }

    // keys whose contacts have all opened leave the active list
    for (int m = 0; m < NUM_MANUALS; ++m)
    {
        auto& v = active[m];
        for (size_t j = 0; j < v.size();)
        {
            Key& k = keys[m][v[j]];
            if (k.active()) { ++j; continue; }
            k.listed = false;
            v[j] = v.back(); v.pop_back();
        }
    }
}

} // namespace od
