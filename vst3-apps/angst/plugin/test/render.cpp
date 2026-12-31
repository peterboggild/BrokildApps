/*  anrender <folder> - the demo phrases, as WAV files, for judging by ear.

    Each is a short riff at a sensible tempo, several over a plain synthesised
    kick, with the host's transport running (so the tempo-locked parts lock).
    The bass is shifted by the engine's reported latency, as a host would.   */
#include "harness.h"
#include <cstdlib>
#include <string>

using namespace h;
using namespace an;

static const double SR = 48000.0;

struct Step { double beat, len; int note; float vel; };       // in beats (quarter notes)

struct Demo {
    std::string file;
    double bpm; int bars;
    std::vector<Ev> ev;             // times in seconds
    std::vector<double> kicks;      // beats
    float bassDb = -5.f, kickLevel = 0.62f;
};

static double bt (const Demo& d, double beat) { return beat * 60.0 / d.bpm; }

static void riff (Demo& d, double barStart, const std::vector<Step>& steps, int transpose = 0)
{
    for (const Step& s : steps) {
        d.ev.push_back (on (bt (d, barStart * 4 + s.beat), s.note + transpose, s.vel));
        d.ev.push_back (off (bt (d, barStart * 4 + s.beat + s.len), s.note + transpose));
    }
}
static void kickPattern (Demo& d, int bar0, int bar1, const std::vector<double>& beats)
{
    for (int b = bar0; b < bar1; ++b) for (double k : beats) d.kicks.push_back (b * 4 + k);
}
static void presetAt (Demo& d, double bar, int index) { d.ev.push_back ({ bt (d, bar * 4) - 0.004, PRESET, index, 0.f }); }
static void paramAt (Demo& d, double bar, int p, float v) { d.ev.push_back (par (bt (d, bar * 4), p, v)); }

static int findSound (const char* name)
{
    for (int i = 0; i < numPresets (); ++i) if (std::strcmp (preset (i).name, name) == 0) return i;
    std::printf ("no factory sound called %s\n", name);
    return 0;
}

//  a plain kick: a sine falling from about 200 Hz to 48, a short click, a little saturation
static void addKick (std::vector<float>& x, double t0, float level)
{
    const size_t s0 = (size_t) (t0 * SR);
    double ph = 0.0;
    uint32_t r = 22222;
    for (size_t i = 0; i < (size_t) (0.5 * SR) && s0 + i < x.size (); ++i) {
        const double t = (double) i / SR;
        const double f = 48.0 + 115.0 * std::exp (-t / 0.032) + 70.0 * std::exp (-t / 0.006);
        ph += f / SR;
        const double amp = std::exp (-t / 0.17) * (1.0 - std::exp (-t / 0.0007));
        r = r * 1664525u + 1013904223u;
        const double click = ((double) (int32_t) r / 2147483648.0) * std::exp (-t / 0.0015) * 0.25;
        x[s0 + i] += level * (float) (std::tanh (2.0 * std::sin (2.0 * PI * ph) * amp) * 0.85 + click);
    }
}

static void run (const Demo& d, const std::string& folder)
{
    Engine e; e.prepare (SR, 512);
    e.loadPreset (DEFAULT_PRESET);
    e.setParamValue (p_volume, d.bassDb);
    const double secs = d.bars * 4 * 60.0 / d.bpm + 1.5;
    Transport tr; tr.on = true; tr.bpm = d.bpm;
    //  the first preset change must land before the first note
    Audio a = render (e, SR, secs + 0.01, d.ev, 256, tr);
    const size_t lat = (size_t) e.latency ();
    Audio out; out.sr = SR; out.L.assign (a.L.size (), 0.f); out.R.assign (a.L.size (), 0.f);
    for (size_t i = 0; i + lat < a.L.size (); ++i) { out.L[i] = a.L[i + lat]; out.R[i] = a.R[i + lat]; }
    std::vector<float> k (a.L.size (), 0.f);
    for (double b : d.kicks) addKick (k, b * 60.0 / d.bpm, d.kickLevel);
    double pk = 0;
    for (size_t i = 0; i < out.L.size (); ++i) {
        float l = out.L[i] + k[i], r = out.R[i] + k[i];
        //  a soft ceiling on the sum, so the file itself never clips
        auto lim = [] (float x) { const float a = std::fabs (x); if (a <= 0.8f) return x; const float y = 0.8f + 0.19f * std::tanh ((a - 0.8f) / 0.19f); return x < 0 ? -y : y; };
        out.L[i] = lim (l); out.R[i] = lim (r);
        pk = std::max (pk, (double) std::max (std::fabs (out.L[i]), std::fabs (out.R[i])));
    }
    const std::string path = folder + "/" + d.file;
    const bool ok = writeWav (path.c_str (), out);
    std::printf ("%s  %-52s %5.1f s  peak %.2f  bass rms %.1f dB\n", ok ? "wrote" : "FAILED", d.file.c_str (), secs, pk, db (rms (a.mono (), 0, a.L.size ())));
}

int main (int argc, char** argv)
{
    flushDenormals ();
    const std::string folder = argc > 1 ? argv[1] : ".";
    const int A0 = 33, E1 = 40, G0 = 31, C1 = 36, D1 = 38, F0 = 29, A1 = 45;
    std::vector<Demo> demos;

    {   // 1. the default sound, techno
        Demo d; d.file = "01 KNUCKLE (default) - techno 132.wav"; d.bpm = 132; d.bars = 8;
        presetAt (d, 0, findSound ("KNUCKLE"));
        const std::vector<Step> a = { { 0.5, 0.2, A0, 1.f }, { 1.5, 0.2, A0, 0.8f }, { 2.25, 0.2, A0, 0.7f }, { 2.5, 0.2, C1, 0.9f }, { 3.5, 0.2, A0, 1.f }, { 3.75, 0.2, A1, 0.7f } };
        const std::vector<Step> b = { { 0.5, 0.2, A0, 1.f }, { 1.5, 0.2, A0, 0.8f }, { 2.25, 0.2, G0, 0.7f }, { 2.5, 0.45, G0, 0.9f }, { 3.25, 0.2, E1, 0.8f }, { 3.5, 0.45, D1, 1.f } };
        for (int bar = 0; bar < 8; ++bar) riff (d, bar, (bar % 4 == 3) ? b : a);
        kickPattern (d, 0, 8, { 0, 1, 2, 3 });
        demos.push_back (d);
    }
    {   // 2. sixteenths
        Demo d; d.file = "02 RIVET then JACKBOOT - body music 124.wav"; d.bpm = 124; d.bars = 8;
        presetAt (d, 0, findSound ("RIVET")); presetAt (d, 4, findSound ("JACKBOOT"));
        for (int bar = 0; bar < 8; ++bar) {
            std::vector<Step> s;
            for (int i = 0; i < 16; ++i) {
                int n = A0; if (i % 8 == 6) n = A1; if (i % 16 == 11) n = C1; if (bar % 2 == 1 && i >= 12) n = (i % 2) ? G0 : E1;
                s.push_back ({ i * 0.25, 0.16, n, (i % 4 == 0) ? 0.75f : ((i % 2) ? 0.9f : 1.f) });
            }
            riff (d, bar, s);
        }
        kickPattern (d, 0, 8, { 0, 1, 2, 3 });
        demos.push_back (d);
    }
    {   // 3. half-time growls
        Demo d; d.file = "03 GNASH, YOI, MAW, FERAL - half-time 140.wav"; d.bpm = 140; d.bars = 8;
        const char* names[4] = { "GNASH", "YOI", "MAW", "FERAL" };
        for (int k = 0; k < 4; ++k) {
            presetAt (d, k * 2, findSound (names[k]));
            riff (d, k * 2,     { { 0, 1.9, F0, 1.f }, { 2, 0.45, F0, 0.9f }, { 2.5, 0.45, F0 + 12, 0.9f }, { 3, 0.9, F0 + 3, 1.f } });
            riff (d, k * 2 + 1, { { 0, 0.9, F0, 1.f }, { 1, 0.45, F0, 0.8f }, { 1.5, 0.45, F0 + 1, 0.9f }, { 2, 1.9, F0, 1.f } });
        }
        kickPattern (d, 0, 8, { 0, 2.5 });
        demos.push_back (d);
    }
    {   // 4. reese
        Demo d; d.file = "04 UNDERTOW then BLACK ICE - reese 172.wav"; d.bpm = 172; d.bars = 8;
        presetAt (d, 0, findSound ("UNDERTOW")); presetAt (d, 4, findSound ("BLACK ICE"));
        for (int half = 0; half < 2; ++half) {
            riff (d, half * 4,     { { 0, 3.6, F0, 1.f } });
            riff (d, half * 4 + 1, { { 0, 2.4, F0, 1.f }, { 2.5, 1.2, F0 + 3, 0.9f } });
            riff (d, half * 4 + 2, { { 0, 3.6, F0 + 1, 1.f } });
            riff (d, half * 4 + 3, { { 0, 1.4, F0, 1.f }, { 1.5, 0.9, F0 + 7, 0.9f }, { 2.5, 1.2, F0 + 5, 0.9f } });
        }
        kickPattern (d, 0, 8, { 0, 2.5 });
        demos.push_back (d);
    }
    {   // 5. doom
        Demo d; d.file = "05 MONOLITH then SLUDGE - doom 66.wav"; d.bpm = 66; d.bars = 4;
        presetAt (d, 0, findSound ("MONOLITH")); presetAt (d, 2, findSound ("SLUDGE"));
        for (int half = 0; half < 2; ++half) {
            riff (d, half * 2,     { { 0, 1.9, 28, 1.f }, { 2, 0.9, 28, 0.9f }, { 3, 0.9, 31, 1.f } });
            riff (d, half * 2 + 1, { { 0, 1.4, 29, 1.f }, { 1.5, 0.45, 28, 0.9f }, { 2, 1.9, 28, 1.f } });
        }
        kickPattern (d, 0, 4, { 0, 2 });
        demos.push_back (d);
    }
    {   // 6. subs
        Demo d; d.file = "06 DEAD WEIGHT then LOW BLOW - sub 145.wav"; d.bpm = 145; d.bars = 8;
        presetAt (d, 0, findSound ("DEAD WEIGHT")); presetAt (d, 4, findSound ("LOW BLOW"));
        for (int bar = 0; bar < 8; ++bar) {
            if (bar % 2 == 0) riff (d, bar, { { 0, 1.4, F0 + 7, 1.f }, { 1.5, 0.9, F0 + 7, 0.9f }, { 2.75, 1.2, F0 + 5, 1.f } });
            else              riff (d, bar, { { 0, 0.7, F0 + 7, 1.f }, { 0.75, 0.8, F0 + 10, 0.9f }, { 1.5, 1.2, F0 + 7, 1.f }, { 3, 0.9, F0 + 2, 1.f } });
        }
        kickPattern (d, 0, 8, { 0, 2.75 });
        demos.push_back (d);
    }
    {   // 7. hard hits, one after the other
        Demo d; d.file = "07 HAMMERFALL, PISTON, BULKHEAD, DOWNTUNED - hard 138.wav"; d.bpm = 138; d.bars = 8;
        const char* names[4] = { "HAMMERFALL", "PISTON", "BULKHEAD", "DOWNTUNED" };
        for (int k = 0; k < 4; ++k) {
            presetAt (d, k * 2, findSound (names[k]));
            for (int bar = 0; bar < 2; ++bar)
                riff (d, k * 2 + bar, { { 0.5, 0.3, A0, 1.f }, { 1.25, 0.2, A0, 0.8f }, { 1.5, 0.3, A0, 1.f }, { 2.5, 0.3, bar ? C1 : A0, 1.f }, { 3.0, 0.2, A0, 0.7f }, { 3.5, 0.4, bar ? D1 : G0, 1.f } });
        }
        kickPattern (d, 0, 8, { 0, 1, 2, 3 });
        demos.push_back (d);
    }
    {   // 8. soundtrack, no kick
        Demo d; d.file = "08 CURFEW, VERDICT, HOLLOW CITY, DEEP STATE - soundtrack 80.wav"; d.bpm = 80; d.bars = 6; d.bassDb = -3.f;
        presetAt (d, 0, findSound ("CURFEW"));       riff (d, 0, { { 0, 3.2, 26, 1.f } }); riff (d, 1, { { 0, 1.8, 26, 1.f }, { 2, 1.6, 27, 1.f } });
        presetAt (d, 2, findSound ("VERDICT"));      riff (d, 2, { { 0, 3.6, 29, 1.f } });
        presetAt (d, 3, findSound ("HOLLOW CITY"));  riff (d, 3, { { 0, 3.6, 33, 1.f } });
        presetAt (d, 4, findSound ("DEEP STATE"));   riff (d, 4, { { 0, 7.0, 26, 1.f } });
        demos.push_back (d);
    }
    {   // 9. the ATTACK button
        Demo d; d.file = "09 ATTACK button on FULL ATTACK - calm 2 bars, held 2, let go 2, held 2 - 128.wav"; d.bpm = 128; d.bars = 8;
        presetAt (d, 0, findSound ("FULL ATTACK"));
        for (int bar = 0; bar < 8; ++bar)
            riff (d, bar, { { 0.5, 0.45, A0, 1.f }, { 1.0, 0.2, A0, 0.8f }, { 1.5, 0.9, A0, 1.f }, { 2.5, 0.45, C1, 0.9f }, { 3.0, 0.4, A0, 0.8f }, { 3.5, 0.45, bar % 2 ? E1 : G0, 1.f } });
        paramAt (d, 2, p_attack, 1.f); paramAt (d, 4, p_attack, 0.f); paramAt (d, 6, p_attack, 1.f);
        kickPattern (d, 0, 8, { 0, 1, 2, 3 });
        demos.push_back (d);
    }
    {   // 10. the nine knobs, one bar each after a clean bar
        Demo d; d.file = "10 PANIC knobs one by one on GRINDHOUSE - clean, FLINCH, CHOKE, THROAT, DISSOCIATE, TREMOR, INTRUSIVE, TUNNEL, SEIZURE, BLACKOUT - 120.wav"; d.bpm = 120; d.bars = 10;
        presetAt (d, 0, findSound ("GRINDHOUSE"));
        static const int ids[9] = { p_pa_flinch, p_pa_choke, p_pa_throat, p_pa_dissociate, p_pa_tremor, p_pa_intrusive, p_pa_tunnel, p_pa_seizure, p_pa_blackout };
        for (int bar = 0; bar < 10; ++bar) {
            riff (d, bar, { { 0, 0.45, A0, 1.f }, { 0.5, 0.45, A0, 0.9f }, { 1.0, 1.9, A0, 1.f }, { 3.0, 0.45, C1, 1.f }, { 3.5, 0.45, G0, 1.f } });
            if (bar >= 1) { if (bar >= 2) paramAt (d, bar, ids[bar - 2], 0.f); paramAt (d, bar, ids[bar - 1], 0.8f); }
        }
        demos.push_back (d);
    }
    {   // 11. the six drives on one riff
        Demo d; d.file = "11 six drive kinds on one riff - TUBE, CLIP, FOLD, RECTIFY, CRUSH, AMP - 126.wav"; d.bpm = 126; d.bars = 12;
        presetAt (d, 0, findSound ("KNUCKLE"));
        d.ev.push_back (par (0.0, p_dirt, 0.75f)); d.ev.push_back (par (0.0, p_cutoff, 700.f)); d.ev.push_back (par (0.0, p_drive_fb, 0.f));
        for (int k = 0; k < 6; ++k) {
            paramAt (d, k * 2, p_drive_kind, (float) k);
            for (int bar = 0; bar < 2; ++bar)
                riff (d, k * 2 + bar, { { 0.5, 0.45, A0, 1.f }, { 1.5, 0.45, A0, 0.9f }, { 2.0, 0.9, A0, 1.f }, { 3.0, 0.45, bar ? C1 : E1, 1.f }, { 3.5, 0.45, A0, 0.9f } });
        }
        kickPattern (d, 0, 12, { 0, 1, 2, 3 });
        demos.push_back (d);
    }
    {   // 12. talkers
        Demo d; d.file = "12 THROAT SINGER, LARYNX, CHAINSAW, TEETH - growl 150.wav"; d.bpm = 150; d.bars = 8;
        const char* names[4] = { "THROAT SINGER", "LARYNX", "CHAINSAW", "TEETH" };
        for (int k = 0; k < 4; ++k) {
            presetAt (d, k * 2, findSound (names[k]));
            riff (d, k * 2,     { { 0, 1.4, G0, 1.f }, { 1.5, 0.45, G0, 0.9f }, { 2, 1.9, G0 + 3, 1.f } });
            riff (d, k * 2 + 1, { { 0, 0.9, G0, 1.f }, { 1, 0.9, G0 - 2, 1.f }, { 2, 0.45, G0, 0.9f }, { 2.5, 1.4, G0 + 1, 1.f } });
        }
        kickPattern (d, 0, 8, { 0, 2.5 });
        demos.push_back (d);
    }
    {   // 13. the LFO at audio rate, stage by stage
        Demo d; d.file = "13 fast LFO on the filter - slow 6 Hz, then 60 Hz, 700 Hz, 5 kHz, then NOTE x3 on the level - 128.wav"; d.bpm = 128; d.bars = 10;
        presetAt (d, 0, findSound ("KNUCKLE"));
        d.ev.push_back (par (0.0, p_cutoff, 900.f)); d.ev.push_back (par (0.0, p_fenv_amt, 0.2f)); d.ev.push_back (par (0.0, p_amp_sustain, 0.9f));
        d.ev.push_back (par (0.0, p_lfo1_target, 1.f)); d.ev.push_back (par (0.0, p_lfo1_amt, 0.45f)); d.ev.push_back (par (0.0, p_lfo1_rate, 6.f));
        const float pos60 = normToValue (p_lfo1_rate, 0.477f), pos700 = normToValue (p_lfo1_rate, 0.544f), pos5k = normToValue (p_lfo1_rate, 0.569f);
        paramAt (d, 2, p_lfo1_range, 1.f); paramAt (d, 2, p_lfo1_rate, pos60);
        paramAt (d, 4, p_lfo1_range, 2.f); paramAt (d, 4, p_lfo1_rate, pos700);
        paramAt (d, 6, p_lfo1_range, 3.f); paramAt (d, 6, p_lfo1_rate, pos5k);
        paramAt (d, 8, p_lfo1_sync, 18.f); paramAt (d, 8, p_lfo1_target, 13.f); paramAt (d, 8, p_lfo1_amt, 0.85f);
        for (int bar = 0; bar < 10; ++bar)
            riff (d, bar, { { 0.5, 0.9, A0, 1.f }, { 1.5, 0.45, A0, 0.9f }, { 2.0, 0.9, bar % 2 ? C1 : A0, 1.f }, { 3.0, 0.45, G0, 0.9f }, { 3.5, 0.45, A0, 1.f } });
        kickPattern (d, 0, 10, { 0, 1, 2, 3 });
        demos.push_back (d);
    }
    {   // 14. oscillator B on the beat
        Demo d; d.file = "14 beat oscillator METRONOME - clicks at 1-8, 1-16, 1-32, then ratcheted up into a tone, then bent - 126.wav"; d.bpm = 126; d.bars = 10;
        presetAt (d, 0, findSound ("METRONOME"));
        d.ev.push_back (par (0.0, p_bend_range, 24.f));
        paramAt (d, 0, p_b_beat, 4.f); paramAt (d, 2, p_b_beat, 5.f); paramAt (d, 4, p_b_beat, 6.f);
        for (int q = 0; q < 8; ++q) paramAt (d, 6.0 + q * 0.25, p_b_pitch, (float) q);        // x1 .. x8
        paramAt (d, 8, p_b_pitch, 0.f);
        for (int i = 0; i <= 100; ++i) {
            const double bar = 8.0 + i * 0.02;
            const float v = i < 60 ? i / 60.f : (i < 90 ? 1.f : 1.f - (i - 90) / 10.f);
            d.ev.push_back ({ bt (d, bar * 4), BEND, 0, v * 0.5f });
        }
        for (int bar = 0; bar < 8; bar += 2) {
            riff (d, bar,     { { 0, 1.9, A0, 1.f }, { 2, 1.9, C1, 1.f } });
            riff (d, bar + 1, { { 0, 1.9, G0, 1.f }, { 2, 0.9, A0, 1.f }, { 3, 0.9, E1, 1.f } });
        }
        riff (d, 8, { { 0, 7.8, A0, 1.f } });
        kickPattern (d, 0, 8, { 0, 1, 2, 3 });
        demos.push_back (d);
    }
    const char* only = argc > 2 ? argv[2] : nullptr;
    for (const Demo& d : demos) if (only == nullptr || d.file.compare (0, std::strlen (only), only) == 0) run (d, folder);
    return 0;
}
