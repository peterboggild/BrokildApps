// BUS STRIP host harness. The bench proves the engine; this proves the WRAPPER:
// the parameter table, the buses, the latency, state, presets on disk, and
// LISTEN end to end (capture through processBlock, the background analysis,
// the parameters it moves). No DAW, no audio device, no window.

#include <JuceHeader.h>

#include "../src/PluginProcessor.h"
#include "materials.h"
#include "../../../mix-master/plugin/engine/mm_balance.h"

static int failures = 0, checks = 0;
#define CHECK(cond, ...) do { ++checks; if (!(cond)) { ++failures; \
    std::printf ("  FAIL @%d: ", __LINE__); std::printf (__VA_ARGS__); std::printf ("\n"); } } while (0)

namespace
{
    constexpr double kFs = 48000.0;
    constexpr int kBlock = 256;
    constexpr double PI = 3.14159265358979323846;

    void prep (BusStripProcessor& p, int ch)
    {
        juce::AudioProcessor::BusesLayout l;
        const auto set = ch == 2 ? juce::AudioChannelSet::stereo() : juce::AudioChannelSet::mono();
        l.inputBuses.add (set); l.outputBuses.add (set);
        p.setBusesLayout (l);
        p.setPlayConfigDetails (ch, ch, kFs, kBlock);
        p.prepareToPlay (kFs, kBlock);
    }

    juce::AudioBuffer<float> run (BusStripProcessor& p, const juce::AudioBuffer<float>& in)
    {
        juce::AudioBuffer<float> all (in), blk (in.getNumChannels(), kBlock);
        juce::MidiBuffer midi;
        for (int o = 0; o + kBlock <= in.getNumSamples(); o += kBlock)
        {
            for (int c = 0; c < in.getNumChannels(); ++c) blk.copyFrom (c, 0, in, c, o, kBlock);
            p.processBlock (blk, midi);
            for (int c = 0; c < in.getNumChannels(); ++c) all.copyFrom (c, o, blk, c, 0, kBlock);
        }
        return all;
    }

    //  a stereo rock loop at 120 BPM: kick, snare, hats
    juce::AudioBuffer<float> drums (double seconds, float gain)
    {
        const int n = (int) (seconds * kFs) / kBlock * kBlock;
        juce::AudioBuffer<float> b (2, n);
        b.clear();
        juce::Random r (99);
        const double beat = 0.5;
        for (int k = 0; k < (int) (seconds / beat); ++k)
        {
            const int t0 = (int) (k * beat * kFs);
            double ph = 0.0;
            for (int i = 0; i < (int) (0.45 * kFs) && t0 + i < n; ++i)
            {
                const double t = i / kFs;
                double v;
                if (k % 2 == 0) { ph += 2 * PI * (50.0 + 100.0 * std::exp (-t / 0.03)) / kFs; v = 0.55 * std::exp (-t / 0.18) * std::sin (ph); }
                else            { ph += 2 * PI * 190.0 / kFs; v = 0.3 * std::exp (-t / 0.06) * std::sin (ph) + 0.28 * std::exp (-t / 0.09) * (r.nextFloat() * 2 - 1); }
                const double hat = 0.08 * std::exp (-std::fmod (t, 0.25) / 0.02) * (r.nextFloat() * 2 - 1);
                b.addSample (0, t0 + i, (float) ((v + 0.6 * hat) * gain));
                b.addSample (1, t0 + i, (float) ((v + 1.3 * hat) * gain));
            }
        }
        return b;
    }

    double lufs (const juce::AudioBuffer<float>& b, double skipS = 1.0)
    {
        const int s = (int) (skipS * kFs);
        return bs::integratedLoudness (b.getReadPointer (0) + s, b.getReadPointer (1) + s, b.getNumSamples() - s, kFs);
    }

    bool same (const bs::Params& a, const bs::Params& b, float tol = 1e-3f, const char** which = nullptr)
    {
        for (int i = 0; i < bs::kNumParams; ++i)
        {
            const auto& s = bs::specs()[i];
            const float x = a.*(s.member), y = b.*(s.member);
            if (std::abs (x - y) > tol * (1.0f + std::abs (x))) { if (which) *which = s.id; return false; }
        }
        return true;
    }

    //  feed audio through processBlock while LISTEN captures, as a DAW would
    void listenTo (BusStripProcessor& p, const juce::AudioBuffer<float>& in, bool stopAtEnd = true)
    {
        p.startListen();
        run (p, in);
        p.serviceNow();
        if (stopAtEnd && p.listening()) p.stopListen();
        p.waitForAnalysis (60000);
    }
}

//  LISTEN ALL end to end: real Bus Strips, the master's end of the link, the
//  balance. The vocal bus's OUT is locked; the bass arrives 20 dB too quiet.
static void testListenAll()
{
    std::printf ("LISTEN ALL\n");
    mixlink::MasterLink master;
    CHECK (master.open() && master.beat() && master.isMaster(), "the master could not take the link");

    struct B { bs::BusType type; const char* name; float gain; std::unique_ptr<BusStripProcessor> p; juce::AudioBuffer<float> audio; };
    std::vector<B> buses;
    buses.push_back ({ bs::B_DRUMS, "Drum bus", 0.6f, std::make_unique<BusStripProcessor>(), {} });
    buses.push_back ({ bs::B_BASS,  "Bass bus", 0.06f, std::make_unique<BusStripProcessor>(), {} });
    buses.push_back ({ bs::B_VOCAL, "Vox bus",  0.3f, std::make_unique<BusStripProcessor>(), {} });
    for (auto& b : buses)
    {
        prep (*b.p, 2);
        b.p->selectBus (b.type);
        b.p->setTrackNameForTests (b.name);
        bsmat::Stereo m = b.type == bs::B_BASS ? bsmat::bass (0, kFs, 8.0) : b.type == bs::B_VOCAL ? bsmat::vocal (0, kFs, 8.0) : bsmat::Stereo {};
        if (b.type == bs::B_DRUMS) b.audio = drums (8.0, b.gain);
        else
        {
            const int n = m.n() / kBlock * kBlock;
            b.audio.setSize (2, n);
            for (int i = 0; i < n; ++i) { b.audio.setSample (0, i, m.L[(size_t) i] * b.gain); b.audio.setSample (1, i, m.R[(size_t) i] * b.gain); }
        }
    }
    buses[2].p->setLocked (mixlink::L_OUT, true);
    auto tick = [&] { master.beat(); for (auto& b : buses) b.p->serviceNow(); };
    tick();

    mixlink::BusView views[mixlink::kBuses];
    int n = master.buses (views, mixlink::kBuses);
    CHECK (n == 3, "%d buses seen, 3 present", n);
    for (int k = 0; k < n; ++k)
        CHECK (views[k].name == buses[(size_t) k].name && views[k].busType == buses[(size_t) k].type,
               "bus %d seen as %s / %d", k, views[k].name.c_str(), views[k].busType);
    CHECK (buses[0].p->masterPresent(), "a bus does not see the master");
    std::printf ("  the master sees %d buses with their names and types; the buses see the master\n", n);

    //  1. start: every bus listens to the same passage
    master.startListen (false);
    tick();
    n = master.buses (views, mixlink::kBuses);
    bool all = n == 3;
    for (int k = 0; k < n; ++k) all &= views[k].answered && views[k].listenState == mixlink::S_LISTENING;
    CHECK (all, "not every bus is listening");
    for (auto& b : buses) run (*b.p, b.audio);
    //  2. stop: each analyses its own capture
    master.stopListen();
    tick();
    for (auto& b : buses) b.p->waitForAnalysis (60000);
    tick();
    n = master.buses (views, mixlink::kBuses);
    std::vector<mm::BusIn> in;
    for (int k = 0; k < n; ++k)
    {
        CHECK (views[k].listenState == mixlink::S_DONE, "bus %s: state %d", views[k].name.c_str(), views[k].listenState);
        CHECK (std::abs (views[k].sec - 8.0f) < 0.1f && views[k].lufsAfter > -30.0f, "bus %s: %.1f s, after %.1f LUFS", views[k].name.c_str(), views[k].sec, views[k].lufsAfter);
        mm::BusIn x; x.busType = views[k].busType; x.out = views[k].out; x.lufsAfter = views[k].lufsAfter; x.heardS = views[k].heardS;
        CHECK (views[k].heardS > 7.0f, "bus %s heard %.1f s of 8", views[k].name.c_str(), views[k].heardS);
        x.outLocked = (views[k].locks & mixlink::L_OUT) != 0; x.valid = views[k].listenState == mixlink::S_DONE;
        in.push_back (x);
        std::printf ("  %-9s heard %.1f s at %.1f LUFS, INPUT %+.1f dB, its output now %.2f LUFS\n",
                     views[k].name.c_str(), views[k].sec, views[k].lufsRaw, views[k].inDelta, views[k].lufsAfter);
    }

    //  3. the balance (ROCK), sent and taken
    const auto& pr = mm::preset (0);
    const auto bal = mm::balance (in, pr);
    CHECK (bal.ok, "balance: %s", bal.note.c_str());
    for (int k = 0; k < n; ++k) if (bal.bus[(size_t) k].moved) master.sendOut (views[k].slot, bal.bus[(size_t) k].newOut);
    master.sendOut (views[2].slot, 5.0f);                  // the locked bus is asked anyway: it must refuse
    tick();
    n = master.buses (views, mixlink::kBuses);
    for (int k = 0; k < n; ++k) CHECK (! views[k].outPending, "bus %s did not answer its OUT", views[k].name.c_str());
    CHECK (! views[2].outTaken, "the vocal bus took an OUT although OUT is locked");
    CHECK (std::abs (buses[2].p->currentParams().out - in[2].out) < 1e-4f, "the locked OUT moved");

    //  4. measured: the buses now stand as the preset says, around the locked vocal
    double L[3];
    for (int k = 0; k < 3; ++k) L[k] = lufs (run (*buses[(size_t) k].p, buses[(size_t) k].audio));
    for (int k = 0; k < 2; ++k)
    {
        const double want = pr.offset[buses[(size_t) k].type] - pr.offset[bs::B_VOCAL], got = L[k] - L[2];
        CHECK (std::abs (got - want) < 0.5, "%s against the vocal: %+.2f LU, the preset says %+.2f", buses[(size_t) k].name, got, want);
        std::printf ("  after the balance (%s): %s %+.2f LU against the vocal (preset %+.2f); OUT %+.1f dB\n",
                     pr.name, buses[(size_t) k].name, got, want, buses[(size_t) k].p->currentParams().out);
    }
    std::printf ("  the vocal's OUT was locked: asked for +5.0 dB, it stayed at %+.1f dB\n", buses[2].p->currentParams().out);

    //  a removed bus leaves the master's list at once
    buses.pop_back();
    tick();
    CHECK (master.buses (views, mixlink::kBuses) == 2, "a removed bus is still listed");
}

//  EXPORT CLEAN: the master's switch takes every block out of a real Bus
//  Strip but INPUT and OUT, keeps the bus's loudness, moves nothing in time,
//  and goes away with the master.
static void testExportClean()
{
    std::printf ("EXPORT CLEAN\n");
    mixlink::MasterLink master;
    CHECK (master.open() && master.beat() && master.isMaster(), "the master could not take the link");
    BusStripProcessor p;
    prep (p, 2);
    p.setTrackNameForTests ("Drum bus");
    auto q = p.currentParams();
    q.comp = 1; q.sat = 1; q.trans = 1; q.tatk = 4; q.b3g = 4; q.hpfs = 2; q.hpf = 60;
    p.applyParams (q);
    const auto audio = drums (8.0, 0.4f);
    listenTo (p, audio);
    CHECK (p.lastListen().ok, "LISTEN failed");
    CHECK (p.waitForCleanTrim (60000), "the trim was not measured");
    CHECK (p.cleanLevel() == BusStripProcessor::CL_MATCHED, "level %d, not matched", (int) p.cleanLevel());
    const int lat0 = p.getLatencySamples();
    master.beat(); p.serviceNow();
    const double Lp = lufs (run (p, audio));
    CHECK (! p.exportClean(), "clean before it was asked");

    master.setClean (true); master.beat(); p.serviceNow();
    const auto y = run (p, audio);
    CHECK (p.exportClean(), "the bus did not take EXPORT CLEAN");
    const double Lc = lufs (y);
    CHECK (std::abs (Lc - Lp) < 0.3, "clean %.2f LUFS against processed %.2f", Lc, Lp);
    //  every block out: after the 10 ms crossfades the output is the input times
    //  INPUT + OUT + the trim, sample for sample
    const auto cp = p.currentParams();
    const double g = std::pow (10.0, (cp.in + cp.out + p.cleanTrimDb()) / 20.0);
    double worst = 0.0, peak = 0.0;
    for (int c = 0; c < 2; ++c)
        for (int i = (int) (0.5 * kFs); i < audio.getNumSamples(); ++i)
        {
            worst = std::max (worst, std::abs ((double) y.getSample (c, i) - g * audio.getSample (c, i)));
            peak = std::max (peak, std::abs (g * audio.getSample (c, i)));
        }
    CHECK (worst < 1e-5 * peak, "clean is not a plain gain: off by %.2e of the peak", worst / peak);
    CHECK (p.getLatencySamples() == lat0, "latency moved %d -> %d", lat0, p.getLatencySamples());
    std::printf ("  processed %.2f LUFS, clean %.2f LUFS (trim %+.2f dB); clean = the input times %.2f dB to %.1e; latency %d both ways\n",
                 Lp, Lc, p.cleanTrimDb(), 20.0 * std::log10 (g), worst / peak, lat0);

    //  the project keeps the trim for these settings
    juce::MemoryBlock mb; p.getStateInformation (mb);
    {
        BusStripProcessor r; prep (r, 2);
        r.setStateInformation (mb.getData(), (int) mb.getSize());
        CHECK (r.cleanLevel() == BusStripProcessor::CL_MATCHED && std::abs (r.cleanTrimDb() - p.cleanTrimDb()) < 1e-4f,
               "restored: level %d trim %.3f (was %.3f)", (int) r.cleanLevel(), r.cleanTrimDb(), p.cleanTrimDb());
        auto rq = r.currentParams(); rq.b3g = 0; r.applyParams (rq);
        CHECK (r.cleanLevel() == BusStripProcessor::CL_EARLIER, "a changed bus still claims its trim");
    }

    //  off again: the processed bus, as before
    master.setClean (false); master.beat(); p.serviceNow();
    const double Lb = lufs (run (p, audio));
    CHECK (! p.exportClean() && std::abs (Lb - Lp) < 0.05, "back: clean %d, %.2f LUFS against %.2f", (int) p.exportClean(), Lb, Lp);

    //  a master that goes leaves no bus clean
    master.setClean (true); master.beat();
    run (p, audio);
    CHECK (p.exportClean(), "clean did not come back");
    master.close();
    run (p, audio);
    CHECK (! p.exportClean(), "the master went and the bus stayed clean");
    std::printf ("  off again: %.2f LUFS; with the master gone the bus processes again\n", Lb);
}

int main()
{
    std::setvbuf (stdout, nullptr, _IONBF, 0);
    //  a private link: the tests must never send LISTEN ALL to a DAW's buses
    mixlink::blockName() = L"Local\\BrokildMixalotTestHost" + std::to_wstring (GetCurrentProcessId());
    juce::ScopedJuceInitialiser_GUI init;
    std::printf ("BUS STRIP host harness (build %s)\n\n", BS_BUILD_ID);

    // -- the parameter table, the buses, the latency -------------------------
    {
        BusStripProcessor p;
        juce::StringArray ids;
        for (auto* prm : p.getParameters())
            if (auto* wp = dynamic_cast<juce::AudioProcessorParameterWithID*> (prm)) ids.add (wp->paramID);
        const int before = ids.size();
        ids.removeDuplicates (false);
        CHECK (ids.size() == before && before == bs::kNumParams, "%d host parameters (%d unique) for a table of %d", before, ids.size(), bs::kNumParams);
        std::printf ("  %d host parameters, uniquely named\n", before);

        juce::AudioProcessor::BusesLayout mono, stereo, mixed;
        mono.inputBuses.add (juce::AudioChannelSet::mono());   mono.outputBuses.add (juce::AudioChannelSet::mono());
        stereo.inputBuses.add (juce::AudioChannelSet::stereo()); stereo.outputBuses.add (juce::AudioChannelSet::stereo());
        mixed.inputBuses.add (juce::AudioChannelSet::mono());  mixed.outputBuses.add (juce::AudioChannelSet::stereo());
        CHECK (p.checkBusesLayoutSupported (mono) && p.checkBusesLayoutSupported (stereo), "mono and stereo buses");
        CHECK (! p.checkBusesLayoutSupported (mixed), "mono in, stereo out should be refused");
        prep (p, 2);
        CHECK (p.getLatencySamples() == 0, "latency %d", p.getLatencySamples());
        std::printf ("  mono and stereo accepted, mixed refused, latency 0\n");

        //  a fresh instance is the DRUMS STANDARD
        CHECK (same (p.currentParams(), bs::presetParams (bs::B_DRUMS, 0)), "a fresh instance is not DRUMS STANDARD");
        CHECK (p.currentName() == "STANDARD", "fresh name %s", p.currentName().toRawUTF8());

        //  the table defaults are neutral, through the wrapper too
        p.applyParams (bs::Params {});
        const auto in = drums (2.0, 0.5f);
        const auto out = run (p, in);
        bool exact = true;
        for (int c = 0; c < 2; ++c) for (int i = 0; i < in.getNumSamples(); ++i) exact &= in.getSample (c, i) == out.getSample (c, i);
        CHECK (exact, "the neutral table changes the audio through the wrapper");
        std::printf ("  a fresh instance is DRUMS STANDARD; the table's defaults pass audio bit for bit\n");
    }

    // -- the BUS switch -------------------------------------------------------
    {
        BusStripProcessor p; prep (p, 2);
        juce::StringArray took, refused;
        for (int b = 0; b < bs::kNumBuses; ++b)
        {
            const bool ok = p.selectBus (b);
            CHECK (ok == bs::bus (b).ready, "bus %s: selectBus %d but ready %d", bs::bus (b).name, (int) ok, (int) bs::bus (b).ready);
            if (ok)
            {
                took.add (bs::bus (b).name);
                //  a bus selected is that bus's STANDARD, its name included
                const char* w = "";
                CHECK (p.currentBus() == b && same (p.currentParams(), bs::presetParams (b, 0), 1e-3f, &w),
                       "bus %s: not its STANDARD (%s)", bs::bus (b).name, w);
            }
            else
            {
                refused.add (bs::bus (b).name);
                CHECK (p.currentBus() != b, "bus %s refused but selected", bs::bus (b).name);
            }
        }
        CHECK (refused.isEmpty(), "refused: %s", refused.joinIntoString (",").toRawUTF8());
        //  a user preset belongs to its bus: saved on BASS, refused on GUITAR
        {
            const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("bshost-bus");
            dir.deleteRecursively(); dir.createDirectory();
            p.selectBus (bs::B_BASS);
            const auto f = dir.getChildFile ("b.json");
            CHECK (p.saveUserPreset (f, "B"), "save on BASS");
            p.selectBus (bs::B_GUITAR);
            CHECK (! p.loadUserPreset (f), "a BASS preset loaded onto GUITAR");
            p.selectBus (bs::B_BASS);
            CHECK (p.loadUserPreset (f), "a BASS preset refused on BASS");
            dir.deleteRecursively();
        }
        std::printf ("  %s select (each loads its STANDARD); presets stay on their bus\n", took.joinIntoString (" / ").toRawUTF8());
    }

    // -- presets ----------------------------------------------------------------
    {
        BusStripProcessor p; prep (p, 2);
        auto q = p.currentParams(); q.in = 7.5f; p.applyParams (q);
        for (int i = 0; i < bs::numPresets (bs::B_DRUMS); ++i)
        {
            p.loadFactoryPreset (i);
            auto want = bs::presetParams (bs::B_DRUMS, i); want.in = 7.5f;
            const char* w = "";
            CHECK (same (p.currentParams(), want, 1e-3f, &w), "preset %s: %s differs", bs::preset (bs::B_DRUMS, i).name, w);
            CHECK (p.currentName() == bs::preset (bs::B_DRUMS, i).name, "preset name %s", p.currentName().toRawUTF8());
        }
        std::printf ("  %d factory presets load exactly, and keep the INPUT\n", bs::numPresets (bs::B_DRUMS));

        const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("bshost-presets");
        dir.deleteRecursively(); dir.createDirectory();
        p.loadFactoryPreset (2);
        auto custom = p.currentParams(); custom.b2g = -5.5f; custom.crat = 7.0f; custom.sdrive = 11.0f; p.applyParams (custom);
        const auto f = dir.getChildFile ("mine.json");
        CHECK (p.saveUserPreset (f, "MINE"), "save failed");
        p.loadFactoryPreset (0);
        CHECK (p.loadUserPreset (f), "load failed");
        const char* w = "";
        CHECK (same (p.currentParams(), custom, 1e-3f, &w) && p.currentName() == "MINE", "user preset round trip: %s", w);
        //  one saved for another bus is refused
        const auto g = dir.getChildFile ("vocal.json");
        {
            auto v = juce::JSON::parse (f.loadFileAsString());
            v.getDynamicObject()->setProperty ("bus", "VOCAL");
            g.replaceWithText (juce::JSON::toString (v));
        }
        CHECK (juce::JSON::parse (g.loadFileAsString())["bus"].toString() == "VOCAL" && ! p.loadUserPreset (g), "a VOCAL preset loaded onto DRUMS");
        std::printf ("  a user preset round-trips; one saved for another bus is refused\n");
        dir.deleteRecursively();
    }

    // -- state ----------------------------------------------------------------------
    {
        BusStripProcessor a; prep (a, 2);
        a.loadFactoryPreset (4);
        auto q = a.currentParams(); q.in = 11.0f; q.cthr = -27.3f; q.quality = 1; a.applyParams (q);
        a.setKeepLevel (true);
        juce::MemoryBlock mb; a.getStateInformation (mb);
        BusStripProcessor b; prep (b, 2);
        b.setStateInformation (mb.getData(), (int) mb.getSize());
        const char* w = "";
        CHECK (same (a.currentParams(), b.currentParams(), 1e-4f, &w), "state: %s differs", w);
        CHECK (b.keepLevel() && b.currentName() == a.currentName(), "state: keep %d name %s", (int) b.keepLevel(), b.currentName().toRawUTF8());
        std::printf ("  state round-trips (every parameter, preset name, KEEP BUS LEVEL)\n");
    }

    // -- LISTEN ------------------------------------------------------------------------
    {
        const auto quiet = drums (6.0, 0.03f), loud = drums (6.0, 0.9f);
        double outL[2]; float ins[2];
        for (int k = 0; k < 2; ++k)
        {
            BusStripProcessor p; prep (p, 2);
            const auto& in = k == 0 ? quiet : loud;
            listenTo (p, in);
            const auto r = p.lastListen();
            CHECK (r.done && r.ok && r.compSet, "LISTEN %d: done %d ok %d comp %d", k, (int) r.done, (int) r.ok, (int) r.compSet);
            ins[k] = p.currentParams().in;
            CHECK (std::abs (p.currentParams().in - (r.inDelta)) < 0.05f, "INPUT %.2f vs reported delta %.2f", p.currentParams().in, r.inDelta);
            CHECK (std::abs (p.currentParams().cthr - r.threshold) < 0.05f, "threshold not applied");
            outL[k] = lufs (run (p, in));
            if (k == 1) std::printf ("  report: %s\n", r.text().toRawUTF8());
        }
        CHECK (std::abs (outL[0] - outL[1]) < 0.3, "30 dB apart in, %.2f vs %.2f LUFS out", outL[0], outL[1]);
        CHECK (std::abs (outL[1] + 18.0) < 0.7, "the bus out at %.2f LUFS (STANDARD aims at -18)", outL[1]);
        std::printf ("  LISTEN through processBlock: INPUT %+.1f / %+.1f dB -> %.2f / %.2f LUFS out\n", ins[0], ins[1], outL[0], outL[1]);
    }
    {
        //  KEEP BUS LEVEL: OUT gives back what INPUT took
        BusStripProcessor p; prep (p, 2);
        p.setKeepLevel (true);
        listenTo (p, drums (4.0, 0.05f));
        const auto q = p.currentParams();
        CHECK (std::abs (q.out - (bs::presetParams (0, 0).out - q.in)) < 0.05f, "KEEP: in %+.2f out %+.2f", q.in, q.out);
        std::printf ("  KEEP BUS LEVEL: INPUT %+.1f, OUT %+.1f\n", q.in, q.out);
    }
    {
        //  it stops by itself when the capture is full
        BusStripProcessor p; prep (p, 2);
        p.startListen();
        const auto in = drums (11.0, 0.3f);
        juce::AudioBuffer<float> blk (2, kBlock); juce::MidiBuffer midi;
        for (int o = 0; o + kBlock <= in.getNumSamples(); o += kBlock)
        {
            for (int c = 0; c < 2; ++c) blk.copyFrom (c, 0, in, c, o, kBlock);
            p.processBlock (blk, midi);
            if (o % (kBlock * 40) == 0) p.serviceNow();         // the timer, about every 0.2 s
        }
        p.serviceNow();
        CHECK (! p.listening(), "still listening after 11 s");
        p.waitForAnalysis (60000);
        const auto r = p.lastListen();
        CHECK (r.done && r.ok && std::abs (r.seconds - BusStripProcessor::kListenMaxS) < 0.3, "auto stop: %.2f s", r.seconds);
        std::printf ("  a capture stops by itself at %.1f s\n", r.seconds);
    }
    {
        //  too short, and silence: a report, and nothing moves
        BusStripProcessor p; prep (p, 2);
        const auto before = p.currentParams();
        listenTo (p, drums (0.6, 0.5f));
        auto r = p.lastListen();
        CHECK (r.done && ! r.ok && r.text().contains ("too short"), "short: %s", r.text().toRawUTF8());
        juce::AudioBuffer<float> z (2, (int) (3 * kFs) / kBlock * kBlock); z.clear();
        listenTo (p, z);
        r = p.lastListen();
        CHECK (r.done && ! r.ok && r.text().contains ("nothing heard"), "silence: %s", r.text().toRawUTF8());
        CHECK (same (before, p.currentParams()), "a failed LISTEN moved a parameter");
        std::printf ("  too short / silence: \"%s\", nothing moves\n", r.text().toRawUTF8());
    }
    {
        //  after LISTEN, a preset gets ITS threshold from the same capture
        BusStripProcessor p; prep (p, 2);
        const auto in = drums (6.0, 0.2f);
        listenTo (p, in);
        const float in0 = p.currentParams().in;
        const int smash = bs::numPresets (bs::B_DRUMS) - 1;
        p.loadFactoryPreset (smash);
        CHECK (p.analysing() || p.currentParams().cthr != bs::presetParams (0, smash).cthr, "no retune started");
        p.waitForAnalysis (60000);
        const auto q = p.currentParams();
        CHECK (std::abs (q.in - in0) < 1e-4f, "retune moved INPUT %.2f -> %.2f", in0, q.in);
        CHECK (std::abs (q.cthr - bs::presetParams (0, smash).cthr) > 0.5f, "PARALLEL SMASH kept the default threshold %.2f", q.cthr);
        //  and the compressor works by that preset's target on this music
        const double gr = bs::grStatistic (q, in.getReadPointer (0), in.getReadPointer (1), in.getNumSamples(), kFs);
        CHECK (std::abs (gr - q.cgr) < 0.3, "retuned GR %.2f for target %.2f", gr, q.cgr);
        std::printf ("  a preset loaded after LISTEN: threshold %.1f dB for its %.0f dB target (measured %.2f), INPUT kept\n", q.cthr, q.cgr, gr);
    }

    {
        //  VOCAL: LISTEN also places the de-esser on this voice's esses
        BusStripProcessor p; prep (p, 2);
        p.selectBus (bs::B_VOCAL);
        const auto m = bsmat::vocal (0, kFs, 8.0);
        const int n = m.n() / kBlock * kBlock;
        juce::AudioBuffer<float> in (2, n);
        for (int i = 0; i < n; ++i) { in.setSample (0, i, m.L[(size_t) i] * 0.2f); in.setSample (1, i, m.R[(size_t) i] * 0.2f); }
        const float f0 = p.currentParams().dsf;
        listenTo (p, in);
        const auto r = p.lastListen();
        const auto q = p.currentParams();
        CHECK (r.ok && r.dsSet && r.dsHz > 5800.0f && r.dsHz < 8800.0f, "VOCAL LISTEN: ds %d at %.0f Hz", (int) r.dsSet, r.dsHz);
        CHECK (q.dsf != f0 && std::abs (r.dsGr - q.dsgr) < 0.4f, "VOCAL: FREQUENCY %.0f (was %.0f), esses cut %.2f for %.1f", q.dsf, f0, r.dsGr, q.dsgr);
        std::printf ("  VOCAL: %s\n", r.text().toRawUTF8());
    }

    testListenAll();
    testExportClean();

    std::printf ("\n%d checks - %s\n", checks, failures == 0 ? "ALL CLEAR" : "FAILURES");
    return failures == 0 ? 0 : 1;
}
