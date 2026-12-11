// ORGAN DONOR - COMBO (Farfisa, Vox Continental). See od_combo.h.
#include "od_combo.h"

namespace od {

constexpr int Combo::kFootSemi[];

namespace {
constexpr double kWrap = 4096.0;          // top-master cycles before wrapping: 2^12, so every divider stays in phase
constexpr int kTopNote = 108;             // C8: the top octave the masters run at
constexpr float kOut = 0.16f;

inline double polyBlep (double t, double dt)
{
    if (t < dt) { t /= dt; return t + t - t * t - 1.0; }
    if (t > 1.0 - dt) { t = (t - 1.0) / dt; return t * t + t + t + 1.0; }
    return 0.0;
}
// the Farfisa's tabs: which busbar each voices
constexpr int kTabFoot[9] = { 0 /*F16*/, 0, 1, 1, 1, 1, 2, 2, 3 /*F223 + F2*/ };
// balanced by the probe: flutes about -24 dBFS RMS on a triad, reeds 3-4 dB and strings 5 dB under them (bright, so
// they sound as loud), as a Farfisa's tabs sit together
constexpr float kTabGain[9] = { 1.7f, 2.8f, 1.65f, 1.25f, 0.92f, 3.0f, 1.64f, 3.5f, 0.69f };
}

inline float Combo::square (int k, int j) const
{
    const double div = (double) (1 << j);
    double p = cyc[(size_t) k] / div;
    p -= std::floor (p);
    const double dt = dtTop[(size_t) k] / div;
    double y = p < 0.5 ? 1.0 : -1.0;
    double q = p + 0.5; if (q >= 1.0) q -= 1.0;
    y += polyBlep (p, dt) - polyBlep (q, dt);
    return (float) y;
}

void Combo::prepare (double sampleRate, int)
{
    baseFs = sampleRate;
    fs = 2.0 * sampleRate;
    for (int m = 0; m < NUM_MANUALS; ++m) { dec[m].design(); outLp[m].set (Biquad::LP, 12000, 0.707, 0, baseFs); }
    // the top-octave masters: equal-tempered, each a hair off (no two oscillators of the period were identical)
    Rng r (0xFA2F15A0u);
    for (int k = 0; k < 12; ++k)
    {
        topHz[(size_t) k] = mtof (kTopNote + k) * std::pow (2.0, r.bip() * 1.2 / 1200.0);
        cyc[(size_t) k] = r.uni() * kWrap;
        dtTop[(size_t) k] = topHz[(size_t) k] / fs;
    }
    atk = (float) (1.0 / (0.0015 * fs));
    rel = (float) (1.0 / (0.006 * fs));
    popDecay = (float) std::exp (-1.0 / (0.0025 * fs));

    auto S = [&] (Biquad& b, Biquad::Type t, double f, double q, double g) { b.set (t, f, q, g, fs); };
    // Farfisa voicing: flutes close to a sine, strings thin and bright, oboe and trumpet through reed formants
    S (ffF[0][0], Biquad::LP, 700, 0.707, 0);  S (ffF[0][1], Biquad::LP, 900, 0.6, 0);   S (ffF[0][2], Biquad::PEAK, 100, 1, 0);
    S (ffF[1][0], Biquad::HP, 1000, 0.7, 0);   S (ffF[1][1], Biquad::PEAK, 3200, 1, 4);  S (ffF[1][2], Biquad::PEAK, 100, 1, 0);
    S (ffF[2][0], Biquad::LP, 1400, 0.707, 0); S (ffF[2][1], Biquad::LP, 1800, 0.6, 0);  S (ffF[2][2], Biquad::PEAK, 100, 1, 0);
    S (ffF[3][0], Biquad::HP, 450, 0.7, 0);    S (ffF[3][1], Biquad::PEAK, 1400, 2.5, 9); S (ffF[3][2], Biquad::PEAK, 3200, 3, 6);
    S (ffF[4][0], Biquad::HP, 250, 0.7, 0);    S (ffF[4][1], Biquad::PEAK, 1100, 1.4, 8); S (ffF[4][2], Biquad::PEAK, 2400, 2, 6);
    S (ffF[5][0], Biquad::HP, 2000, 0.7, 0);   S (ffF[5][1], Biquad::PEAK, 5000, 1, 4);  S (ffF[5][2], Biquad::PEAK, 100, 1, 0);
    S (ffF[6][0], Biquad::LP, 2800, 0.707, 0); S (ffF[6][1], Biquad::LP, 3600, 0.6, 0);  S (ffF[6][2], Biquad::PEAK, 100, 1, 0);
    S (ffF[7][0], Biquad::HP, 4000, 0.7, 0);   S (ffF[7][1], Biquad::PEAK, 8000, 1, 3);  S (ffF[7][2], Biquad::PEAK, 100, 1, 0);
    S (ffF[8][0], Biquad::LP, 9000, 0.707, 0); S (ffF[8][1], Biquad::PEAK, 100, 1, 0);   S (ffF[8][2], Biquad::PEAK, 100, 1, 0);
    S (tiltLp, Biquad::LP, 2500, 0.707, 0);
    // Vox: the SINE drawbar a round flute, the SQUARE drawbar the hollow, reedy Vox tone
    S (vxSine[0], Biquad::LP, 800, 0.6, 0);    S (vxSine[1], Biquad::LP, 1100, 0.6, 0);
    S (vxSq[0], Biquad::HP, 120, 0.707, 0);    S (vxSq[1], Biquad::PEAK, 1600, 1.2, 6);
    S (vxSq[2], Biquad::PEAK, 3600, 1.5, 3);   S (vxSq[3], Biquad::LP, 8500, 0.707, 0);
    // the lower manual's mellow flute, the pedal's flute bass
    S (lowF[0], Biquad::LP, 1500, 0.707, 0);   S (lowF[1], Biquad::LP, 2000, 0.6, 0);
    S (pedF[0], Biquad::LP, 400, 0.707, 0);    S (pedF[1], Biquad::LP, 600, 0.6, 0);
    reset();
    setParams (P);
}

void Combo::reset()
{
    for (int m = 0; m < NUM_MANUALS; ++m) { for (auto& k : keys[m]) k = Key(); active[m].clear(); pop[m] = 0; }
    for (auto& t : ffF) for (auto& b : t) b.reset();
    for (auto& b : vxSine) b.reset();
    for (auto& b : vxSq) b.reset();
    for (auto& b : lowF) b.reset();
    for (auto& b : pedF) b.reset();
    for (int m = 0; m < NUM_MANUALS; ++m) { dec[m].clear(); outLp[m].reset(); }
    tiltLp.reset(); tiltHs.reset();
    vibPhase = 0;
}

void Combo::setParams (const ComboParams& p)
{
    P = p;
    for (int f = 0; f < NFOOT; ++f) footUsed[UPPER][f] = footUsed[LOWER][f] = footUsed[PEDAL][f] = false;
    if (P.organ == 0)
    {
        for (int t = 0; t < 9; ++t)
            if (P.tabs[t]) { if (t == 8) footUsed[UPPER][F223] = footUsed[UPPER][F2] = true; else footUsed[UPPER][kTabFoot[t]] = true; }
    }
    else
    {
        auto lvl = [] (float n) { n = clampf (n, 0, 8); return n < 0.5f ? 0.0f : (float) dbToGain (-3.0 * (8.0 - n)); };
        for (int b = 0; b < 6; ++b) barLvl[b] = lvl (P.vxBars[b]);
        footUsed[UPPER][F16] = barLvl[0] > 0; footUsed[UPPER][F8] = barLvl[1] > 0; footUsed[UPPER][F4] = barLvl[2] > 0;
        if (barLvl[3] > 0) footUsed[UPPER][F223] = footUsed[UPPER][F2] = footUsed[UPPER][F135] = footUsed[UPPER][F1] = true;
    }
    footUsed[LOWER][F8] = footUsed[LOWER][F4] = true;
    footUsed[PEDAL][F16] = footUsed[PEDAL][F8] = true;
    const float b = clampf (P.bright, 0, 1);
    tiltHs.set (Biquad::HISHELF, 2500, 0.707, b > 0.5f ? (b - 0.5f) * 10.0f : 0.0f, fs);
}

void Combo::noteOn (int manual, int note, float)
{
    if (manual < 0 || manual >= NUM_MANUALS || note < 0 || note >= NKEYS) return;
    Key& k = keys[manual][note];
    if (! k.down) pop[manual] += P.keyPop * 0.6f;
    k.down = true;
    if (! k.listed) { k.listed = true; active[manual].push_back (note); }
}

void Combo::noteOff (int manual, int note)
{
    if (manual < 0 || manual >= NUM_MANUALS || note < 0 || note >= NKEYS) return;
    keys[manual][note].down = false;
}

void Combo::allNotesOff()
{
    for (int m = 0; m < NUM_MANUALS; ++m) for (int n : active[m]) keys[m][n].down = false;
}

bool Combo::idle() const
{
    for (int m = 0; m < NUM_MANUALS; ++m) if (! active[m].empty() || std::fabs (pop[m]) > 1e-5f) return false;
    return true;
}

void Combo::render (float* upper, float* lower, float* pedal, int n)
{
    float* outs[NUM_MANUALS] = { upper, lower, pedal };
    // the organ's vibrato moves the masters themselves
    double vibCents = 0, vibHz = 0;
    if (P.organ == 0 && P.ffVib > 0) { vibCents = P.ffVib == 1 ? 12.0 : 28.0; vibHz = clampd (P.ffVibRate, 3.0, 9.0); }
    if (P.organ == 1 && P.vxVib) { vibCents = 16.0; vibHz = 5.6; }
    const float sm = (float) std::exp (-1.0 / (0.005 * fs));
    const bool vox = P.organ == 1;

    for (int i = 0; i < n; ++i)
    {
      float two[NUM_MANUALS][2];
      for (int j = 0; j < 2; ++j)
      {
        double ratio = pitch;
        if (vibCents > 0)
        {
            vibPhase += vibHz / fs; if (vibPhase >= 1) vibPhase -= 1;
            ratio *= std::pow (2.0, vibCents / 1200.0 * std::sin (kTwoPi * vibPhase));
        }
        for (int k = 0; k < 12; ++k)
        {
            dtTop[(size_t) k] = topHz[(size_t) k] * ratio / fs;
            double c = cyc[(size_t) k] + dtTop[(size_t) k];
            if (c >= kWrap) c -= kWrap;
            cyc[(size_t) k] = c;
        }

        for (int m = 0; m < NUM_MANUALS; ++m)
        {
            float bus[NFOOT] = {};
            for (int note : active[m])
            {
                Key& k = keys[m][note];
                if (k.down) k.env = std::min (1.0f, k.env + atk);
                else        k.env = std::max (0.0f, k.env - rel);
                if (k.env <= 0) continue;
                for (int f = 0; f < NFOOT; ++f)
                {
                    if (! footUsed[m][f]) continue;
                    const int N = note + kFootSemi[f];
                    const int pc = ((N % 12) + 12) % 12;
                    int j = (kTopNote + pc - N) / 12;          // octaves below the top master
                    if (j < 0) j = 0;                          // above the top octave: folds back
                    if (j > 11) j = 11;
                    bus[f] += k.env * square (pc, j);
                }
            }
            bus[F8] += pop[m];                                 // the keying thump, voiced like the note
            pop[m] *= popDecay;

            float y = 0;
            if (m == UPPER && ! vox)
            {
                for (int t = 0; t < 9; ++t)
                {
                    const float tg = P.tabs[t] ? 1.0f : 0.0f;
                    tabNow[t] = tg + sm * (tabNow[t] - tg);
                    if (tabNow[t] < 1e-5f && ! P.tabs[t]) continue;
                    float x = t == 8 ? bus[F223] + 0.8f * bus[F2] : bus[kTabFoot[t]];
                    for (auto& b : ffF[t]) x = b.tick (x);
                    y += tabNow[t] * kTabGain[t] * 0.3f * x;
                }
                // the balance lever: mellow rolls the top off, bright lifts it
                const float bt = clampf (P.bright, 0, 1);
                brightNow = bt + sm * (brightNow - bt);
                const float mel = std::max (0.0f, 1.0f - 2.0f * brightNow);
                const float lpY = tiltLp.tick (y);
                y = tiltHs.tick ((1 - mel) * y + mel * lpY);
            }
            else if (m == UPPER)
            {
                for (int b = 0; b < 6; ++b) vxNow[b] = barLvl[b] + sm * (vxNow[b] - barLvl[b]);
                const float mix = vxNow[0] * bus[F16] + vxNow[1] * bus[F8] + vxNow[2] * bus[F4]
                                + vxNow[3] * 0.6f * (bus[F223] + 0.8f * bus[F2] + 0.7f * bus[F135] + 0.6f * bus[F1]);
                float s = mix; for (auto& b : vxSine) s = b.tick (s);
                float q = mix; for (auto& b : vxSq) q = b.tick (q);
                y = 0.35f * (vxNow[4] * 1.6f * s + vxNow[5] * 0.83f * q);
            }
            else if (m == LOWER)
            {
                float x = bus[F8] + 0.7f * bus[F4];
                for (auto& b : lowF) x = b.tick (x);
                y = 0.45f * P.lowerLevel * x;
            }
            else
            {
                float x = bus[F16] + 0.6f * bus[F8];
                for (auto& b : pedF) x = b.tick (x);
                y = 0.7f * P.pedalLevel * x;
            }
            two[m][j] = y * kOut;
        }
      }
      for (int m = 0; m < NUM_MANUALS; ++m) outs[m][i] = outLp[m].tick (dec[m].down (two[m][0], two[m][1]));
    }

    for (int m = 0; m < NUM_MANUALS; ++m)
    {
        auto& v = active[m];
        for (size_t j = 0; j < v.size();)
        {
            Key& k = keys[m][v[j]];
            if (k.down || k.env > 0) { ++j; continue; }
            k.listed = false; v[j] = v.back(); v.pop_back();
        }
        pop[m] = undenorm (pop[m]);
    }
}

} // namespace od
