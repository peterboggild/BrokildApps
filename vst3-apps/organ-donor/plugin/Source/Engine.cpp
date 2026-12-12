// ORGAN DONOR - the engine. See Engine.h.
#include "Engine.h"
#include <cstring>

namespace od {

namespace {
const ParamSpec kSpecs[NUM_PARAMS] = {
#define OD_X(id, label, def, lo, hi, kind, choices) { #id, label, (float) (def), (float) (lo), (float) (hi), kind, choices },
    OD_PARAMS(OD_X)
#undef OD_X
};
constexpr float kChainGain = 1.0f;     // the generators' busses into the preamp (set by the bench's level checks)
}

const ParamSpec* paramSpecs() { return kSpecs; }

int firstPipeParam()
{
    for (int i = 0; i < NUM_PARAMS; ++i) if (std::strncmp (kSpecs[i].id, "pp_", 3) == 0) return i;
    return NUM_PARAMS;
}

Engine::Engine()
{
    for (int i = 0; i < NUM_PARAMS; ++i) vals[i] = kSpecs[i].def;
}

void Engine::prepare (double sampleRate, int block)
{
    fs = sampleRate;
    maxBlock = std::max (16, block);
    tw.prepare (fs, maxBlock);
    combo.prepare (fs, maxBlock);
    pipes.prepare (fs, maxBlock);
    scanner.prepare (fs);
    drive.prepare (fs);
    leslie.prepare (fs);
    spring.prepare (fs);
    for (auto* v : { &up, &lo, &pd, &mono, &tmpL, &tmpR }) v->assign ((size_t) maxBlock, 0.0f);
    exprSet = -1;
    dirty = true;
    applyParams();
    gainNow = (float) dbToGain (vals[P_volume]);
}

void Engine::reset()
{
    tw.reset(); combo.reset(); pipes.reset(); scanner.reset(); drive.reset(); leslie.reset(); spring.reset();
    std::memset (held, 0, sizeof (held));
    toneZ[0] = toneZ[1] = 0;
    exprLo.reset(); exprHi.reset();
}

void Engine::setParam (int idx, float v)
{
    if (idx < 0 || idx >= NUM_PARAMS) return;
    v = clampf (v, kSpecs[idx].lo, kSpecs[idx].hi);
    if (kSpecs[idx].kind == OD_KIND_CHOICE || kSpecs[idx].kind == OD_KIND_INT || kSpecs[idx].kind == OD_KIND_BAR)
        v = std::round (v);
    if (vals[idx] != v)
    {
        vals[idx] = v; dirty = true;
        //  a key held while TRANSPOSE turns moves with it, as the knob is turned, not only at the next key
        if (idx == P_transpose) retuneHeld();
    }
}

void Engine::retuneHeld()
{
    struct K { int ch, note; float vel; };
    std::vector<K> keys;
    for (int ch = 0; ch < 16; ++ch) for (int n = 0; n < 128; ++n) if (held[ch][n]) keys.push_back ({ ch, n, heldVel[ch][n] });
    for (auto& k : keys) noteOff (k.ch, k.note);
    for (auto& k : keys) noteOn (k.ch, k.note, k.vel > 0 ? k.vel : 0.8f);
}

int Engine::route (int ch, int note, int& manual) const
{
    manual = ch == 1 ? LOWER : (ch == 2 ? PEDAL : UPPER);
    const int split = (int) vals[P_split];
    if (manual == UPPER && split > 0 && note < (int) vals[P_split_key]) manual = split == 1 ? LOWER : PEDAL;
    return std::max (0, std::min (127, note + (int) vals[P_transpose]));
}

static void sendOn (Tonewheel& tw, Combo& combo, Pipes& pipes, int org, int m, int n, float vel)
{
    if (org == TONEWHEEL) tw.noteOn (m, n, vel);
    else if (org == PIPES) pipes.noteOn (m, n, vel);
    else combo.noteOn (m, n, vel);
}
static void sendOff (Tonewheel& tw, Combo& combo, Pipes& pipes, int org, int m, int n)
{
    if (org == TONEWHEEL) tw.noteOff (m, n);
    else if (org == PIPES) pipes.noteOff (m, n);
    else combo.noteOff (m, n);
}

void Engine::noteOn (int ch, int note, float vel)
{
    ch &= 15; note &= 127;
    if (vel <= 0) { noteOff (ch, note); return; }
    if (held[ch][note]) noteOff (ch, note);
    if (dirty) applyParams();
    int m; const int n = route (ch, note, m);
    reached.fetch_or (1 << m, std::memory_order_relaxed);
    sendOn (tw, combo, pipes, organ, m, n, vel);
    held[ch][note] = ((m << 8) | n) + 1;
    heldOrgan[ch][note] = organ;
    heldVel[ch][note] = vel;
}

void Engine::noteOff (int ch, int note)
{
    ch &= 15; note &= 127;
    const int h = held[ch][note];
    if (! h) return;
    held[ch][note] = 0;
    sendOff (tw, combo, pipes, heldOrgan[ch][note], (h - 1) >> 8, (h - 1) & 255);
}

void Engine::allNotesOff()
{
    std::memset (held, 0, sizeof (held));
    tw.allNotesOff(); combo.allNotesOff(); pipes.allNotesOff();
}

void Engine::controller (int ch, int cc, int value)
{
    (void) ch;
    if (cc == 1 && vals[P_leslie_wheel] > 0.5f)
    {
        const int w = value >= 64 ? 1 : 0;
        if (w != wheelSpeed) { wheelSpeed = w; dirty = true; }
    }
    else if (cc == 11) { expr = value / 127.0f; dirty = true; }
    else if (cc == 120 || cc == 123) allNotesOff();
}

void Engine::pitchBend (int, float v)
{
    bend = clampf (v, -1, 1);
    const double ratio = std::pow (2.0, bend * vals[P_bend_range] / 12.0);
    tw.setPitch (ratio);
    combo.setPitch (ratio);
}

void Engine::applyParams()
{
    dirty = false;
    const int newOrgan = (int) vals[P_organ];
    if (newOrgan != organ)
    {
        // held keys move to the new organ: the old one releases them, the new one takes them up
        const bool sameEngine = (newOrgan == FARFISA || newOrgan == VOX) && (organ == FARFISA || organ == VOX);
        for (int c = 0; c < 16; ++c)
            for (int k = 0; k < 128; ++k)
                if (held[c][k] && ! sameEngine)
                {
                    const int h = held[c][k] - 1;
                    sendOff (tw, combo, pipes, heldOrgan[c][k], h >> 8, h & 255);
                    sendOn (tw, combo, pipes, newOrgan, h >> 8, h & 255, 0.8f);
                    heldOrgan[c][k] = newOrgan;
                }
                else if (held[c][k]) heldOrgan[c][k] = newOrgan;
        organ = newOrgan;
    }

    ToneParams tp;
    for (int b = 0; b < 9; ++b) { tp.bars[UPPER][b] = vals[P_u1 + b]; tp.bars[LOWER][b] = vals[P_l1 + b]; }
    tp.bars[PEDAL][0] = vals[P_p16]; tp.bars[PEDAL][1] = vals[P_p8];
    tp.percOn = vals[P_perc] > 0.5f; tp.percSoft = vals[P_perc_vol] > 0.5f;
    tp.percFast = vals[P_perc_dec] < 0.5f; tp.perc3rd = vals[P_perc_harm] > 0.5f;
    tp.click = vals[P_click]; tp.leak = vals[P_leak]; tp.age = vals[P_age];
    tw.setParams (tp);

    ComboParams cp;
    cp.organ = organ == VOX ? 1 : 0;
    for (int t = 0; t < 9; ++t) cp.tabs[t] = vals[P_ff_t0 + t] > 0.5f;
    cp.bright = vals[P_ff_bright]; cp.ffVib = (int) vals[P_ff_vib]; cp.ffVibRate = vals[P_ff_vib_rate];
    for (int b = 0; b < 6; ++b) cp.vxBars[b] = vals[P_vx_16 + b];
    cp.vxVib = vals[P_vx_vib] > 0.5f;
    cp.keyPop = vals[P_keypop]; cp.lowerLevel = vals[P_c_lower]; cp.pedalLevel = vals[P_c_pedal];
    combo.setParams (cp);

#ifndef OD_NO_PIPES
    {
        float pv[NUM_PARAMS];
        const int f = firstPipeParam();
        for (int i = f; i < NUM_PARAMS; ++i) pv[i - f] = vals[i];
        pv[P_pp_swellbox - f] *= expr;      // on a pipe organ the swell pedal is the swell box
        pipes.setParams (pv);
    }
#endif

    scanner.setMode ((int) vals[P_vib_mode]);
    drive.setDrive (vals[P_drive]);

    const int sp = (int) vals[P_leslie_speed];
    if (sp != lastSpeedParam) { lastSpeedParam = sp; wheelSpeed = -1; }
    LeslieParams lp;
    lp.on = vals[P_leslie] > 0.5f && organ != PIPES;
    lp.speed = (vals[P_leslie_wheel] > 0.5f && wheelSpeed >= 0) ? wheelSpeed : sp;
    lp.balance = vals[P_leslie_bal];
    lp.spread = vals[P_leslie_mics];
    leslie.setParams (lp);
    spring.setParams (vals[P_spring_dwell], vals[P_spring_tone], organ == PIPES ? 0.0f : vals[P_spring]);

    toneA = (float) std::exp (-kTwoPi * 1800.0 * std::pow (20000.0 / 1800.0, (double) vals[P_tone]) / fs);
}

bool Engine::idle() const
{
    return tw.idle() && combo.idle() && pipes.idle();
}

void Engine::render (float* L, float* R, int n)
{
    if (dirty) applyParams();
    const float gainT = (float) dbToGain (vals[P_volume] + vals[P_trim]);   // the player's VOLUME + the patch's own level
    const float sm = (float) std::exp (-1.0 / (0.01 * fs));
    for (int off = 0; off < n;)
    {
        const int b = std::min (maxBlock, n - off);
        float* l = L + off; float* r = R + off;
        float* mo = mono.data();
        std::fill (mo, mo + b, 0.0f);
        bool any = false;

        if (organ == TONEWHEEL || ! tw.idle())
        {
            any = true;
            tw.render (up.data(), lo.data(), pd.data(), b);
            const bool vu = vals[P_vib_up] > 0.5f, vl = vals[P_vib_lo] > 0.5f;
            float* sc = tmpL.data();
            for (int i = 0; i < b; ++i)
            {
                sc[i] = (vu ? up[i] : 0.0f) + (vl ? lo[i] : 0.0f);
                mo[i] = (vu ? 0.0f : up[i]) + (vl ? 0.0f : lo[i]) + pd[i];
            }
            if (vu || vl) scanner.process (sc, b);
            // the B-3's expression pedal: quieter, and the bass and treble held up as it backs off
            const float e = clampf (vals[P_swell] * expr, 0, 1);
            if (std::fabs (e - exprSet) > 0.005f)
            {
                exprSet = e;
                exprLo.set (Biquad::LOSHELF, 180, 0.7, 8.0 * (1.0 - e), fs);
                exprHi.set (Biquad::HISHELF, 5000, 0.7, 3.0 * (1.0 - e), fs);
            }
            const float eg = 0.03f + 0.97f * std::pow (e, 1.7f);
            for (int i = 0; i < b; ++i)
            {
                exprNow = eg + sm * (exprNow - eg);
                mo[i] = exprNow * exprHi.tick (exprLo.tick (mo[i] + sc[i]));
            }
        }
        if (organ == FARFISA || organ == VOX || ! combo.idle())
        {
            any = true;
            combo.render (up.data(), lo.data(), pd.data(), b);
            const float e = clampf (vals[P_swell] * expr, 0, 1);
            for (int i = 0; i < b; ++i) mo[i] += e * (up[i] + lo[i] + pd[i]);
        }

        // the preamp and the Leslie (switched out for PIPES: then the Leslie crossfades to bypass on silence)
        for (int i = 0; i < b; ++i) mo[i] *= kChainGain;
        drive.process (mo, b);
        leslie.process (mo, l, r, b);
        for (int i = 0; i < b; ++i)
        {
            toneZ[0] = l[i] + toneA * (toneZ[0] - l[i]); l[i] = toneZ[0];
            toneZ[1] = r[i] + toneA * (toneZ[1] - r[i]); r[i] = toneZ[1];
        }
        spring.process (l, r, b);      // the amplifier's spring, after the Leslie's microphones
        (void) any;

        if (organ == PIPES || ! pipes.idle()) pipes.render (l, r, b);

        float pk = peak * 0.999f;
        //  the master ceiling: nothing below 0.8 (-1.9 dBFS) is touched; above it a soft knee that never reaches
        //  1.0. A pipe tutti peaks over full scale by itself (192 pipes sum like noise), and a hot drive can too.
        auto ceil = [] (float x) {
            const float a = std::fabs (x);
            if (a <= 0.8f) return x;
            const float y = 0.8f + 0.2f * std::tanh ((a - 0.8f) / 0.2f);
            return x < 0 ? -y : y;
        };
        for (int i = 0; i < b; ++i)
        {
            gainNow = gainT + sm * (gainNow - gainT);
            l[i] = ceil (l[i] * gainNow); r[i] = ceil (r[i] * gainNow);
            pk = std::max (pk, std::max (std::fabs (l[i]), std::fabs (r[i])));
        }
        peak = pk;
        off += b;
    }
    toneZ[0] = undenorm (toneZ[0]); toneZ[1] = undenorm (toneZ[1]);
}

} // namespace od
