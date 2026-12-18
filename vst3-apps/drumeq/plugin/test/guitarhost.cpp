// MIXALOT: GUITAR host harness (DE_FAMILY 1). The real wrapper and the shared
// block, several instances in one process as tracks in a DAW: the parameter
// table, every sound and preset on a synthetic part of its own kind, SET LEVEL,
// SHARE (a knob moves every SHARE track on that sound, levels stay each track's,
// joining takes the group's sound), and LISTEN ALL / UNDO ALL on guitar tracks.
//
//   ghost

#include <JuceHeader.h>

#include "../src/PluginProcessor.h"

#if DE_FAMILY != 1
 #error "ghost is the guitar build's harness"
#endif

static int failures = 0, checks = 0;
#define CHECK(cond, ...) do { ++checks; if (!(cond)) { ++failures; \
    std::printf ("  FAIL @%d: ", __LINE__); std::printf (__VA_ARGS__); std::printf ("\n"); } } while (0)

namespace
{
    constexpr double kFs = 48000.0;
    constexpr int kBlock = 256;
    constexpr double kPi = 3.14159265358979323846;

    void prep (DrumEQProcessor& p)
    {
        juce::AudioProcessor::BusesLayout l;
        l.inputBuses.add (juce::AudioChannelSet::mono()); l.outputBuses.add (juce::AudioChannelSet::mono());
        p.setBusesLayout (l);
        p.setPlayConfigDetails (1, 1, kFs, kBlock);
        p.prepareToPlay (kFs, kBlock);
    }

    juce::AudioBuffer<float> run (DrumEQProcessor& p, const juce::AudioBuffer<float>& in)
    {
        juce::AudioBuffer<float> all (in), blk (1, kBlock);
        juce::MidiBuffer midi;
        for (int o = 0; o + kBlock <= in.getNumSamples(); o += kBlock)
        {
            blk.copyFrom (0, 0, in, 0, o, kBlock);
            p.processBlock (blk, midi);
            all.copyFrom (0, o, blk, 0, 0, kBlock);
        }
        return all;
    }

    void setP (DrumEQProcessor& p, const char* id, float v)
    {
        if (auto* prm = p.apvts.getParameter (id)) prm->setValueNotifyingHost (prm->convertTo0to1 (v));
    }

    double peakDb (const juce::AudioBuffer<float>& b, int from = 0)
    {
        float m = 0; for (int i = from; i < b.getNumSamples(); ++i) m = std::max (m, std::abs (b.getSample (0, i)));
        return 20.0 * std::log10 (std::max (1.0e-9f, m));
    }
    double rmsDb (const juce::AudioBuffer<float>& b, int from = 0)
    {
        double s = 0; for (int i = from; i < b.getNumSamples(); ++i) s += (double) b.getSample (0, i) * b.getSample (0, i);
        return 10.0 * std::log10 (std::max (1.0e-30, s / std::max (1, b.getNumSamples() - from)));
    }

    //  a part of each kind, 7 s, peak 1. Strings are partial sums with a pluck
    //  envelope; the amped ones go through a curve and a speaker-ish low-pass.
    juce::AudioBuffer<float> part (int src, uint32_t seed = 1)
    {
        const int n = (int) (7.0 * kFs);
        std::vector<double> x ((size_t) n, 0.0);
        juce::Random rnd ((juce::int64) seed);
        auto pluck = [&] (double at, double f, double amp, double tau, double tilt, int harm)
        {
            const int a = (int) (at * kFs);
            const int len = std::min (n - a, (int) (tau * 6.0 * kFs));
            for (int h = 1; h <= harm; ++h)
            {
                if (f * h > 0.45 * kFs) break;
                const double ph0 = rnd.nextDouble() * 2.0 * kPi, ah = amp / std::pow ((double) h, tilt);
                const double tauh = tau / (1.0 + 0.15 * h);
                for (int i = 0; i < len; ++i)
                {
                    const double t = i / kFs;
                    x[(size_t) (a + i)] += ah * std::exp (-t / tauh) * std::sin (ph0 + 2.0 * kPi * f * h * t);
                }
            }
        };
        const double E[6] = { 82.41, 123.47, 164.81, 207.65, 246.94, 329.63 };
        const double POWER[3] = { 82.41, 123.47, 164.81 };
        const double BASS[4] = { 41.20, 55.00, 61.74, 73.42 };
        double drive = 0.0, lp = 0.0;
        switch (src)
        {
            case de::G_CLEAN: case de::G_CRUNCH:
                for (int k = 0; k < 7; ++k) for (int s = 0; s < 6; ++s) pluck (k * 1.0 + s * 0.008, E[s], 0.3, 1.2, 1.2, 24);
                if (src == de::G_CRUNCH) { drive = 4.0; lp = 5500.0; }
                break;
            case de::G_GAIN:
                for (int k = 0; k < 34; ++k) for (int s = 0; s < 3; ++s) pluck (k * 0.2 + s * 0.004, POWER[s], 0.35, k % 8 == 7 ? 0.6 : 0.08, 1.0, 30);
                drive = 20.0; lp = 5000.0;
                break;
            case de::G_FUZZ:
                for (int k = 0; k < 4; ++k) pluck (k * 1.75, 2.0 * E[k % 3 + 1], 0.5, 2.5, 1.0, 30);
                drive = 30.0; lp = 4000.0;
                break;
            case de::G_ACOUSTIC:
                for (int k = 0; k < 7; ++k)
                {
                    for (int s = 0; s < 6; ++s) pluck (k * 1.0 + s * 0.010, E[s], 0.3, 0.8, 0.9, 40);
                    const int a = (int) (k * 1.0 * kFs);
                    for (int i = 0; i < (int) (0.006 * kFs); ++i) x[(size_t) (a + i)] += 0.4 * (rnd.nextDouble() * 2.0 - 1.0) * std::exp (-i / (0.0015 * kFs));
                }
                break;
            default:   // the basses
                for (int k = 0; k < 14; ++k) pluck (k * 0.5, BASS[k % 4], 0.6, 0.6, 1.5, 15);
                if (src == de::G_BASS_DRIVE) { drive = 3.0; lp = 6000.0; }
                if (src == de::G_BASS_DIST)  { drive = 12.0; lp = 5000.0; }
                break;
        }
        if (drive > 0.0)
        {
            double m = 0; for (double v : x) m = std::max (m, std::abs (v));
            for (auto& v : x) v = std::tanh (drive * v / m) / std::tanh (drive);
        }
        if (lp > 0.0)
        {
            //  two one-poles: a speaker's roll-off, roughly
            const double a = std::exp (-2.0 * kPi * lp / kFs);
            double y1 = 0, y2 = 0;
            for (auto& v : x) { y1 = v + (y1 - v) * a; y2 = y1 + (y2 - y1) * a; v = y2; }
        }
        juce::AudioBuffer<float> b (1, n);
        double m = 0; for (double v : x) m = std::max (m, std::abs (v));
        for (int i = 0; i < n; ++i) b.setSample (0, i, (float) (x[(size_t) i] / std::max (1e-9, m)));
        return b;
    }
    juce::AudioBuffer<float> scaled (juce::AudioBuffer<float> b, double s) { b.applyGain ((float) s); return b; }
}

int main()
{
    drumkit::blockName() = L"Local\\BrokildMixalotGuitarTestHost" + std::to_wstring (GetCurrentProcessId());
    mixlink::blockName() = L"Local\\BrokildMixalotTestGuitarHost" + std::to_wstring (GetCurrentProcessId());
    const juce::ScopedJuceInitialiser_GUI gui;
    std::printf ("MIXALOT: GUITAR host harness\n");

    // -- the table, the sounds, a fresh instance -------------------------------------
    {
        DrumEQProcessor p; prep (p);
        int n = 0; for (auto* prm : p.getParameters()) { (void) prm; ++n; }
        CHECK (n == de::kNumParams, "%d host parameters for a table of %d", n, de::kNumParams);
        CHECK (de::kNumSources == 8 && juce::String (de::source (de::G_BASS_DIST).name) == "BASS DISTORTION", "the eight sounds");
        CHECK (! p.linked(), "a fresh instance has SHARE on - it must stand alone");
        CHECK (p.currentSource() == de::G_CLEAN && p.currentName() == "STANDARD", "a fresh instance is %d / %s", p.currentSource(), p.currentName().toRawUTF8());
        if (auto* src = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter ("source")))
            CHECK (src->choices.size() == 8 && src->choices[7] == "BASS DISTORTION", "the SOURCE parameter lists %d", src->choices.size());
        std::printf ("  %d host parameters; eight sounds, CLEAN to BASS DISTORTION; a fresh instance is CLEAN / STANDARD, SHARE off\n", n);
    }

    // -- every preset: readable, in its knobs' ranges, bounded on its own kind of part -------
    {
        int bad = 0, outOfRange = 0, flat = 0, total = 0;
        double lo = 1e9, hi = -1e9;
        for (int s = 0; s < de::kNumSources; ++s)
        {
            const auto x = scaled (part (s), 0.25);          // the level SET LEVEL leaves a part at (-12 dBFS)
            const auto std0 = de::presetParams (s, 0);
            double l0 = 0;
            for (int i = 0; i < de::numPresets (s); ++i)
            {
                ++total;
                de::Params q; std::string err;
                q = std0;
                if (! de::applyText (q, de::preset (s, i).values, &err)) { ++bad; std::printf ("  %s / %s: %s\n", de::source (s).name, de::preset (s, i).name, err.c_str()); }
                const auto p = de::presetParams (s, i);
                if (i > 0 && std::memcmp (&p, &std0, sizeof (p)) == 0) ++flat;
                const float fq[4] = { p.b1f, p.b2f, p.b3f, p.b4f };
                for (int b = 0; b < 4; ++b)
                    if (fq[b] < de::source (s).band[b].lo || fq[b] > de::source (s).band[b].hi)
                    { ++outOfRange; std::printf ("  %s / %s: band %d at %.0f Hz outside %s\n", de::source (s).name, de::preset (s, i).name, b + 1, fq[b], de::source (s).band[b].label); }
                DrumEQProcessor pr; prep (pr);
                pr.selectSource (s);
                pr.loadFactoryPreset (i);
                const auto y = run (pr, x);
                bool finite = true; for (int k = 0; k < y.getNumSamples(); ++k) if (! std::isfinite (y.getSample (0, k))) finite = false;
                const double l = rmsDb (y, (int) (1.0 * kFs));
                if (i == 0) l0 = l;
                CHECK (finite && peakDb (y) < 6.0, "%s / %s: peak %.1f dBFS", de::source (s).name, de::preset (s, i).name, peakDb (y));
                if (i > 0) { lo = std::min (lo, l - l0); hi = std::max (hi, l - l0); }
                std::printf ("    %-15s %-14s level %+5.1f dB against STANDARD, peak %5.1f dBFS\n", de::source (s).name, de::preset (s, i).name, l - l0, peakDb (y));
            }
        }
        std::printf ("  %d presets over 8 sounds: %d unreadable, %d identical to STANDARD, %d band outside its knob; levels %+.1f to %+.1f dB against STANDARD\n",
                     total, bad, flat, outOfRange, lo, hi);
        CHECK (bad == 0 && flat == 0 && outOfRange == 0, "the preset table");
        CHECK (lo > -1.2 && hi < 1.2, "a preset moves the level %+.1f / %+.1f dB against its STANDARD", lo, hi);
        int rigBad = 0;
        for (int k = 0; k < de::numKits(); ++k) for (int s = 0; s < de::kNumSources; ++s)
            if (de::kit (k).pick[s] < 0 || de::kit (k).pick[s] >= de::numPresets (s)) ++rigBad;
        CHECK (rigBad == 0, "a factory rig picks a preset that does not exist");
        std::printf ("  %d factory rigs, every pick a real preset\n", de::numKits());
    }

    // -- SET LEVEL on every kind of part, recorded quiet: the part arrives at -12 dBFS ---------
    {
        double worst = 0;
        for (int s = 0; s < de::kNumSources; ++s)
        {
            DrumEQProcessor p; prep (p);
            p.selectSource (s);
            const auto x = scaled (part (s, 3), 0.02);         // -34 dBFS: a quiet take
            p.startFind();
            run (p, x);
            const auto r = p.finishFind();
            const auto y = run (p, x);
            //  the level that was set: the input peak after the trim (the presets' thresholds meet that)
            const double inPk = peakDb (x) + p.currentParams().in;
            worst = std::max (worst, std::abs (inPk - DrumEQProcessor::kTargetPeakDb));
            std::printf ("    %-15s SET LEVEL: %2d hits, IN %+5.1f dB -> the part peaks at %5.1f dBFS into the chain\n",
                         de::source (s).name, r.hits, p.currentParams().in, inPk);
            CHECK (r.hits > 0, "%s: SET LEVEL heard nothing", de::source (s).name);
        }
        std::printf ("  SET LEVEL on all eight kinds of part: within %.1f dB of the -12 dBFS the presets are written for\n", worst);
        CHECK (worst < 3.0, "SET LEVEL misses by %.1f dB", worst);
    }

    // -- SHARE -------------------------------------------------------------------------------------
    {
        DrumEQProcessor a, b, c; for (auto* p : { &a, &b, &c }) { prep (*p); p->selectSource (de::G_GAIN); }
        a.setTrackNameForTests ("Rhythm L"); b.setTrackNameForTests ("Rhythm R"); c.setTrackNameForTests ("Lead");
        auto tick = [&] { for (auto* p : { &a, &b, &c }) p->kitTick(); };
        tick();
        setP (a, "in", 6.0f); setP (b, "in", 11.0f); setP (c, "in", 3.0f);
        a.setLinked (true); tick();
        b.setLinked (true); tick();
        CHECK (std::abs (b.currentParams().in - 11.0f) < 0.05f, "joining took another track's INPUT (%.1f)", b.currentParams().in);
        //  a knob on Rhythm L moves Rhythm R; Lead (SHARE off) stays
        const float cBefore = c.currentParams().b3g;
        setP (a, "b3g", 4.5f);
        tick(); tick();
        CHECK (std::abs (b.currentParams().b3g - 4.5f) < 0.05f, "a SHARE track did not follow (%.2f)", b.currentParams().b3g);
        CHECK (std::abs (c.currentParams().b3g - cBefore) < 0.01f, "a track with SHARE off followed");
        CHECK (std::abs (a.currentParams().in - 6.0f) < 0.05f && std::abs (b.currentParams().in - 11.0f) < 0.05f,
               "the INPUTs moved: %.1f / %.1f", a.currentParams().in, b.currentParams().in);
        //  and the other way: Rhythm R moves the low-pass, Rhythm L follows
        setP (b, "lpf", 8000.0f);
        tick(); tick();
        CHECK (std::abs (a.currentParams().lpf - 8000.0f) < 1.0f, "Rhythm L did not follow Rhythm R (%.0f)", a.currentParams().lpf);
        //  an INPUT change is the track's own
        setP (b, "in", 14.0f);
        tick(); tick();
        CHECK (std::abs (a.currentParams().in - 6.0f) < 0.05f, "a SHARE track took another's INPUT (%.1f)", a.currentParams().in);
        std::printf ("  SHARE: a knob on Rhythm L moves Rhythm R and back; each keeps its own INPUT; Lead (SHARE off) is left alone\n");
        //  Lead joins: it takes the group's sound, keeps its level, and says so
        c.setLinked (true);
        tick();
        const auto note = c.takeJoinNote();
        CHECK (std::abs (c.currentParams().b3g - 4.5f) < 0.05f && std::abs (c.currentParams().lpf - 8000.0f) < 1.0f, "joining did not take the group's sound");
        CHECK (std::abs (c.currentParams().in - 3.0f) < 0.05f, "joining took the group's INPUT (%.1f)", c.currentParams().in);
        CHECK (note.contains ("took the GAIN sound from 2 tracks"), "the join note: %s", note.toRawUTF8());
        std::printf ("  Lead switches SHARE on: '%s'\n", note.toRawUTF8());
        //  SHARE is per SOUND: a CRUNCH track with SHARE on does not take GAIN's changes
        DrumEQProcessor d; prep (d); d.selectSource (de::G_CRUNCH); d.setLinked (true);
        d.kitTick(); tick(); d.kitTick();
        const float dBefore = d.currentParams().b3g;
        setP (a, "b3g", -2.0f);
        tick(); d.kitTick(); tick(); d.kitTick();
        CHECK (std::abs (d.currentParams().b3g - dBefore) < 0.01f, "a CRUNCH track followed the GAIN group");
        CHECK (std::abs (b.currentParams().b3g + 2.0f) < 0.05f && std::abs (c.currentParams().b3g + 2.0f) < 0.05f, "the GAIN group did not follow");
    }


    // -- EXPORT CLEAN: the master's switch makes this track a plain gain, as loud as it was ----
    {
        mixlink::MasterLink master;
        CHECK (master.open() && master.beat() && master.isMaster(), "the test master could not take the link");
        DrumEQProcessor t; prep (t); t.selectSource (de::G_GAIN); t.loadFactoryPreset (1);
        const auto x = scaled (part (de::G_GAIN, 11), 0.25);
        //  play it processed for a while: the track learns how loud it is against its clean self
        juce::AudioBuffer<float> y0;
        for (int k = 0; k < 4; ++k) { master.beat(); y0 = run (t, x); }
        CHECK (t.cleanTrimKnown() && ! t.exportClean(), "the level was not measured, or clean before it was asked");
        auto loud = [] (const juce::AudioBuffer<float>& b)
        {
            //  K-weighted would be fairer; the same BS.1770 filters the plug-in uses are in bs_dsp
            double s = 0; int c = 0;
            for (int i = b.getNumSamples() / 4; i < b.getNumSamples(); ++i) { s += (double) b.getSample (0, i) * b.getSample (0, i); ++c; }
            return 10.0 * std::log10 (std::max (1e-30, s / c));
        };
        master.setClean (true); master.beat();
        const auto y1 = run (t, x);
        CHECK (t.exportClean(), "the track did not take EXPORT CLEAN");
        const auto cp = t.currentParams();
        const double g = std::pow (10.0, (cp.in + cp.out + t.cleanTrimDb()) / 20.0) * (cp.pol > 0.5f ? -1.0 : 1.0);
        double worst = 0, peak = 0;
        //  (run() processes whole blocks; the tail past the last one is left as it came)
        for (int i = (int) (0.4 * kFs); i < x.getNumSamples() / kBlock * kBlock; ++i)     // after the 20 ms knob glide
        {
            worst = std::max (worst, std::abs ((double) y1.getSample (0, i) - g * x.getSample (0, i)));
            peak = std::max (peak, std::abs (g * x.getSample (0, i)));
        }
        {
            //  the gain actually applied, from the loudest stretch
            double sx = 0, sxy = 0;
            for (int i = x.getNumSamples() / 2; i < x.getNumSamples(); ++i) { sx += (double) x.getSample (0, i) * x.getSample (0, i); sxy += (double) x.getSample (0, i) * y1.getSample (0, i); }
            std::printf ("    clean gain %+.3f dB applied, %+.3f dB expected (IN %+.2f OUT %+.2f trim %+.2f)\n", 20.0 * std::log10 (std::abs (sxy / sx)), 20.0 * std::log10 (std::abs (g)), cp.in, cp.out, t.cleanTrimDb());
        }
        CHECK (worst < 1e-5 * peak, "clean is not a plain gain: off by %.2e of the peak", worst / peak);
        //  the same loudness (the K-weighted measure the plug-in matches by; this plain RMS shows it too)
        const double dl = loud (y1) - loud (y0);
        CHECK (std::abs (dl) < 1.5, "clean is %+.2f dB against processed", dl);
        //  off again: processed as before
        master.setClean (false); master.beat();
        const auto y2 = run (t, x);
        CHECK (! t.exportClean() && std::abs (loud (y2) - loud (y0)) < 0.05, "back: %.2f against %.2f", loud (y2), loud (y0));
        //  a master that goes leaves no track clean
        master.setClean (true); master.beat(); run (t, x);
        CHECK (t.exportClean(), "clean did not come back");
        master.close(); run (t, x);
        CHECK (! t.exportClean(), "the master went and the track stayed clean");
        std::printf ("  EXPORT CLEAN on a GAIN / MODERN METAL track: a plain gain (%.1e of the peak), trim %+.2f dB, %+.2f dB against processed (RMS); off again, and gone with the master\n",
                     worst / peak, t.cleanTrimDb(), dl);
    }

    // -- LISTEN ALL on guitar tracks: every track sets its own level, SHARE on or off -------------
    {
        auto m = std::make_unique<DrumEQProcessor>();
        DrumEQProcessor r1, r2, lead, bass;
        std::vector<DrumEQProcessor*> all { m.get(), &r1, &r2, &lead, &bass };
        for (auto* p : all) prep (*p);
        m->selectSource (de::G_CLEAN);    m->setTrackNameForTests ("Clean arp");
        r1.selectSource (de::G_GAIN);     r1.setTrackNameForTests ("Rhythm L");
        r2.selectSource (de::G_GAIN);     r2.setTrackNameForTests ("Rhythm R");
        lead.selectSource (de::G_FUZZ);   lead.setTrackNameForTests ("Fuzz lead");
        bass.selectSource (de::G_BASS_DRIVE); bass.setTrackNameForTests ("Bass");
        m->setLinked (true); r1.setLinked (true); r2.setLinked (true);       // lead and bass: SHARE off
        auto tick = [&] { for (auto* p : all) if (p != nullptr) p->kitTick(); };
        tick(); tick();
        CHECK (m->setMaster (true), "the clean track could not become the master");
        //  the takes first (making them is slow; a DAW's tracks beat while it plays)
        const auto tm = scaled (part (de::G_CLEAN, 5), 0.05), t1 = scaled (part (de::G_GAIN, 6), 0.03),
                   t2 = scaled (part (de::G_GAIN, 7), 0.12), tl = scaled (part (de::G_FUZZ, 8), 0.2),
                   tb = scaled (part (de::G_BASS_DRIVE, 9), 0.08);   // the double t2 recorded 12 dB hotter than t1
        tick();
        de::Params before[5];
        for (size_t i = 0; i < all.size(); ++i) before[i] = all[i]->currentParams();
        CHECK (m->startListenAll (false), "LISTEN ALL did not start");
        tick();
        CHECK (r1.remoteFindActive() && r2.remoteFindActive() && lead.remoteFindActive() && bass.remoteFindActive(),
               "not every guitar track listens (SHARE off ones too)");
        run (*m, tm); tick();
        run (r1, t1); tick();
        run (r2, t2); tick();
        run (lead, tl); tick();
        run (bass, tb);
        tick(); tick(); tick();
        CHECK (! m->listenAllActive(), "LISTEN ALL did not finish");
        int set = 0;
        for (const auto& r : m->listenAllRows())
        {
            std::printf ("    %-9s %-10s state %d  IN %+5.1f dB  gate %4.0f dB  %d hits\n", de::source (r.src).chip, r.track.toRawUTF8(),
                         r.state, r.inDelta, r.gthr, r.hits);
            if (r.state == 2) ++set;
        }
        CHECK (set == 5, "%d of 5 tracks set", set);
        const float d12 = r1.currentParams().in - r2.currentParams().in;
        CHECK (std::abs (d12 - 12.04f) < 1.0f, "the doubled GAIN tracks' INPUTs differ by %.1f dB (12 recorded)", d12);
        std::printf ("  LISTEN ALL: five tracks (two SHARE, two not, the master) set at once; the doubled rhythm tracks' INPUTs %.1f dB apart, as recorded\n", d12);
        //  UNDO ALL
        CHECK (m->undoListenAll(), "UNDO ALL refused");
        tick(); tick();
        bool back = true;
        for (size_t i = 0; i < all.size(); ++i)
            if (std::abs (all[i]->currentParams().in - before[i].in) > 0.05f || std::abs (all[i]->currentParams().gthr - before[i].gthr) > 0.05f) back = false;
        CHECK (back, "UNDO ALL did not put every guitar track back");
        std::printf ("  UNDO ALL: every guitar track's INPUT and gate back\n");
    }

    std::printf ("\n%d checks - %s\n", checks, failures == 0 ? "ALL CLEAR" : "FAILURES");
    return failures == 0 ? 0 : 1;
}
