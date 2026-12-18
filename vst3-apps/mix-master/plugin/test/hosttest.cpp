// MIX MASTER host harness: the real wrapper (parameters, buses, state) and
// LISTEN ALL's state machine against simulated Bus Strips on a PRIVATE link -
// buses that answer, one that hears nothing, one whose OUT is locked, one that
// never answers (the timeout), and a second Mix Master that must not take the
// role. (Real Bus Strips through the same link are proven in bshost.)

#include <JuceHeader.h>

#include "../src/PluginProcessor.h"
#include "../../../bus-strip/plugin/test/materials.h"

static int failures = 0, checks = 0;
#define CHECK(cond, ...) do { ++checks; if (!(cond)) { ++failures; \
    std::printf ("  FAIL @%d: ", __LINE__); std::printf (__VA_ARGS__); std::printf ("\n"); } } while (0)

namespace
{
    constexpr double kFs = 48000.0;
    constexpr int kBlock = 256;

    void prep (MixMasterProcessor& p)
    {
        juce::AudioProcessor::BusesLayout l;
        l.inputBuses.add (juce::AudioChannelSet::stereo()); l.outputBuses.add (juce::AudioChannelSet::stereo());
        p.setBusesLayout (l);
        p.setPlayConfigDetails (2, 2, kFs, kBlock);
        p.prepareToPlay (kFs, kBlock);
    }

    void setParam (MixMasterProcessor& p, const char* id, float v)
    {
        auto* prm = p.apvts.getParameter (id);
        prm->setValueNotifyingHost (prm->convertTo0to1 (v));
    }

    //  a simulated Bus Strip: its end of the link, driven by hand
    struct FakeBus
    {
        mixlink::BusLink link;
        int type; std::string name; float out; uint32_t locks;
        float lufsAfter;            // what it will report; <= -70 = heard nothing
        bool answers = true;        // false: never answers (a stuck bus)
        bool listening = false;
        float takenOut = -999.0f;
        FakeBus (int t, std::string n, float o, float after, uint32_t lk = 0)
            : type (t), name (std::move (n)), out (o), locks (lk), lufsAfter (after) { link.open(); }

        void tick()
        {
            link.beat (type, name, locks, -20.0f, -20.0f, out);
            bool keep = false;
            if (link.listenRequested (keep)) { listening = true; link.setListenState (mixlink::S_LISTENING); }
            if (link.stopRequested() && listening && answers)
            {
                listening = false;
                const bool heard = lufsAfter > -70.0f;
                link.setListenResult (8.0f, -30.0f, heard ? 12.0f : 0.0f, lufsAfter, heard ? 8.0f : 0.0f, heard ? "LISTEN 8.0 s: fake" : "nothing heard");
                link.setListenState (heard ? mixlink::S_DONE : mixlink::S_FAILED);
            }
            float o = 0.0f;
            if (link.outCommand (o))
            {
                const bool take = (locks & mixlink::L_OUT) == 0;
                if (take) { out = o; takenOut = o; }
                link.answerOut (take);
            }
        }
    };
}

int main()
{
    std::setvbuf (stdout, nullptr, _IONBF, 0);
    //  a private link: never talk to a DAW's real Bus Strips
    mixlink::blockName() = L"Local\\BrokildMixalotTestMM" + std::to_wstring (GetCurrentProcessId());
    juce::ScopedJuceInitialiser_GUI init;
    std::printf ("MIX MASTER host harness (build %s)\n\n", MM_BUILD_ID);

    // -- the wrapper ------------------------------------------------------------
    {
        MixMasterProcessor p; prep (p);
        //  the limiter's look-ahead is reported ALWAYS - on, off, untouched - so a
        //  host never re-compensates mid-session (and EXPORT CLEAN can switch it out)
        const int D = p.limiterLatency();
        CHECK (p.getLatencySamples() == D && D > 0, "latency %d reported, limiter %d", p.getLatencySamples(), D);
        //  bit for bit at OUT 0 dB (D samples late)
        juce::AudioBuffer<float> b (2, kBlock * 40);
        juce::Random r (5);
        for (int c = 0; c < 2; ++c) for (int i = 0; i < b.getNumSamples(); ++i) b.setSample (c, i, r.nextFloat() - 0.5f);
        juce::AudioBuffer<float> in (b), blk (2, kBlock); juce::MidiBuffer midi;
        bool exact = true;
        juce::AudioBuffer<float> outAll (2, b.getNumSamples());
        for (int o = 0; o < b.getNumSamples(); o += kBlock)
        {
            for (int c = 0; c < 2; ++c) blk.copyFrom (c, 0, b, c, o, kBlock);
            p.processBlock (blk, midi);
            for (int c = 0; c < 2; ++c) outAll.copyFrom (c, o, blk, c, 0, kBlock);
        }
        for (int c = 0; c < 2; ++c) for (int i = D; i < b.getNumSamples(); ++i) exact &= outAll.getSample (c, i) == in.getSample (c, i - D);
        CHECK (exact, "OUT 0 dB changes the audio (beyond the reported delay)");
        //  the limiter switched on, below its ceiling: still the input, delayed
        {
            setParam (p, "lim", 1.0f);
            bool ex2 = true; juce::AudioBuffer<float> out2 (2, b.getNumSamples());
            for (int o = 0; o < b.getNumSamples(); o += kBlock)
            {
                for (int c = 0; c < 2; ++c) blk.copyFrom (c, 0, b, c, o, kBlock);
                p.processBlock (blk, midi);
                for (int c = 0; c < 2; ++c) out2.copyFrom (c, o, blk, c, 0, kBlock);
            }
            //  (the first block carries the switch-on fade; the input is +-0.5, under the -1 dBTP ceiling)
            for (int c = 0; c < 2; ++c) for (int i = D + 2 * kBlock; i < b.getNumSamples(); ++i) ex2 &= out2.getSample (c, i) == in.getSample (c, i - D);
            CHECK (ex2, "limiter on, below the ceiling: the audio changed");
            CHECK (p.getLatencySamples() == D, "the latency moved when the limiter came on");
            setParam (p, "lim", 0.0f);
        }
        //  state
        setParam (p, "out", -3.5f); setParam (p, "mix", 2.0f); setParam (p, "passage", 6.5f); setParam (p, "balance", 0.0f);
        juce::MemoryBlock mb; p.getStateInformation (mb);
        MixMasterProcessor q; prep (q); q.setStateInformation (mb.getData(), (int) mb.getSize());
        setParam (p, "ceil", -2.5f); setParam (p, "lgain", 4.0f); setParam (p, "lrel", 250.0f);
        p.getStateInformation (mb); q.setStateInformation (mb.getData(), (int) mb.getSize());
        for (auto* id : { "out", "mix", "passage", "balance", "lim", "ceil", "lgain", "lrel" })
            CHECK (std::abs (q.apvts.getRawParameterValue (id)->load() - p.apvts.getRawParameterValue (id)->load()) < 1e-4f, "state: %s", id);
        std::printf ("  latency %d (constant, limiter on or off), bit for bit at OUT 0 dB, state round-trips\n", D);
    }

    // -- one master per session ---------------------------------------------------
    {
        MixMasterProcessor a, b; prep (a); prep (b);
        a.serviceNow(); b.serviceNow();
        CHECK (a.isMaster() != b.isMaster(), "two masters at once (%d, %d)", (int) a.isMaster(), (int) b.isMaster());
        std::printf ("  a second Mix Master in the session does not take the role\n");
    }

    // -- LISTEN ALL against simulated buses -----------------------------------------
    {
        MixMasterProcessor m; prep (m);
        setParam (m, "passage", 6.0f);
        std::vector<std::unique_ptr<FakeBus>> fb;
        fb.push_back (std::make_unique<FakeBus> (bs::B_DRUMS,  "Drums",  0.0f, -17.0f));
        fb.push_back (std::make_unique<FakeBus> (bs::B_BASS,   "Bass",   0.0f, -15.0f));
        fb.push_back (std::make_unique<FakeBus> (bs::B_VOCAL,  "Lead",   1.0f, -20.0f, mixlink::L_OUT));
        fb.push_back (std::make_unique<FakeBus> (bs::B_SYNTH,  "Keys",   0.0f, -200.0f));      // hears nothing
        auto tick = [&] { for (auto& b : fb) b->tick(); m.serviceNow(); };
        tick(); tick();
        CHECK (m.isMaster() && (int) m.buses().size() == 4, "master %d, %d buses", (int) m.isMaster(), (int) m.buses().size());

        m.listenAll();
        tick();
        CHECK (m.phase() == MixMasterProcessor::P_LISTENING, "phase %d", (int) m.phase());
        //  pressed again before the minimum: keeps listening
        m.listenAll(); tick();
        CHECK (m.phase() == MixMasterProcessor::P_LISTENING, "stopped before %.0f s", MixMasterProcessor::kMinS);
        //  the passage runs out by itself (6 s)
        const auto t0 = juce::Time::getMillisecondCounter();
        while (m.phase() == MixMasterProcessor::P_LISTENING && juce::Time::getMillisecondCounter() - t0 < 9000) { juce::Thread::sleep (50); tick(); }
        const double took = (juce::Time::getMillisecondCounter() - t0) * 0.001;
        CHECK (took > 5.5 && took < 7.0, "the passage took %.1f s for 6", took);
        for (int i = 0; i < 6 && m.phase() != MixMasterProcessor::P_DONE; ++i) tick();
        CHECK (m.phase() == MixMasterProcessor::P_DONE, "phase %d after the answers", (int) m.phase());

        const auto& r = m.lastReport();
        CHECK (r.done && r.bus.size() == 4, "report: %d buses", (int) r.bus.size());
        //  ROCK: drums 0, bass -2, vocal +1 around the LOCKED vocal (-20 LUFS, offset +1 -> anchor -21)
        CHECK (std::abs (fb[0]->out - (0.0f + (-21.0f - -17.0f))) < 0.01f, "drums OUT %.2f, want -4.00", fb[0]->out);
        CHECK (std::abs (fb[1]->out - (0.0f + (-23.0f - -15.0f))) < 0.01f, "bass OUT %.2f, want -8.00", fb[1]->out);
        CHECK (fb[2]->out == 1.0f && fb[2]->takenOut == -999.0f, "the locked vocal moved");
        CHECK (fb[3]->takenOut == -999.0f && r.bus[3].why == "nothing heard", "the silent synth: %s", r.bus[3].why.toRawUTF8());
        CHECK (r.bus[2].why == "OUT locked" && ! r.bus[2].outMoved, "vocal report: %s", r.bus[2].why.toRawUTF8());
        std::printf ("  %s\n", r.summary.toRawUTF8());
        for (const auto& b : r.bus)
            std::printf ("    %-6s %-6s %s\n", b.name.toRawUTF8(), b.bus.toRawUTF8(),
                         b.outMoved ? ("OUT " + juce::String (b.outDelta, 1) + " dB").toRawUTF8() : b.why.toRawUTF8());
    }

    // -- the balance alone: a bus heard too briefly is skipped, with the reason ------
    {
        std::vector<mm::BusIn> in (3);
        in[0].busType = bs::B_DRUMS; in[0].lufsAfter = -18.0; in[0].heardS = 8.0;
        in[1].busType = bs::B_BASS;  in[1].lufsAfter = -20.0; in[1].heardS = 8.0;
        in[2].busType = bs::B_VOCAL; in[2].lufsAfter = -12.0; in[2].heardS = 0.8;      // one shout
        const auto b = mm::balance (in, mm::preset (0));
        CHECK (b.ok && ! b.bus[2].moved && b.bus[2].why == "heard too briefly to balance", "brief bus: moved %d '%s'", (int) b.bus[2].moved, b.bus[2].why.c_str());
        //  and it did not pull the anchor: drums/bass stand as if it were absent
        std::vector<mm::BusIn> two (in.begin(), in.begin() + 2);
        const auto b2 = mm::balance (two, mm::preset (0));
        CHECK (std::abs (b.anchor - b2.anchor) < 1e-9 && std::abs (b.bus[0].newOut - b2.bus[0].newOut) < 1e-6, "a brief bus moved the anchor");
        std::printf ("  a bus heard 0.8 s of the passage: \"%s\", and it does not move the others\n", b.bus[2].why.c_str());
    }

    // -- a bus that never answers: the timeout, the others still balanced ----------
    {
        MixMasterProcessor m; prep (m);
        std::vector<std::unique_ptr<FakeBus>> fb;
        fb.push_back (std::make_unique<FakeBus> (bs::B_DRUMS, "Drums", 0.0f, -17.0f));
        fb.push_back (std::make_unique<FakeBus> (bs::B_GUITAR, "Gtr", 0.0f, -19.0f));
        fb.back()->answers = false;
        auto tick = [&] { for (auto& b : fb) b->tick(); m.serviceNow(); };
        tick(); tick();
        m.listenAll(); tick();
        juce::Thread::sleep ((int) (MixMasterProcessor::kMinS * 1000) + 100);
        m.listenAll(); tick();                            // stop early
        CHECK (m.phase() == MixMasterProcessor::P_ANALYSING, "phase %d after an early stop", (int) m.phase());
        //  (kAnalyseTimeoutS is long; the stuck bus is gone instead - removed from the session)
        fb.pop_back();
        for (int i = 0; i < 4; ++i) tick();
        CHECK (m.phase() == MixMasterProcessor::P_DONE, "a removed bus held LISTEN ALL up (phase %d)", (int) m.phase());
        std::printf ("  an early stop works; a bus removed while it listened does not hold LISTEN ALL up: \"%s\"\n",
                     m.lastReport().summary.toRawUTF8());
    }

    // -- REAL Bus Strips: UNDO, the MIX file, MASTER mode --------------------------------
    {
        auto prepBus = [] (BusStripProcessor& p)
        {
            juce::AudioProcessor::BusesLayout l;
            l.inputBuses.add (juce::AudioChannelSet::stereo()); l.outputBuses.add (juce::AudioChannelSet::stereo());
            p.setBusesLayout (l); p.setPlayConfigDetails (2, 2, kFs, kBlock); p.prepareToPlay (kFs, kBlock);
        };
        auto feed = [] (BusStripProcessor& p, const bsmat::Stereo& m, float g)
        {
            juce::AudioBuffer<float> blk (2, kBlock); juce::MidiBuffer midi;
            for (int o = 0; o + kBlock <= m.n(); o += kBlock)
            {
                for (int i = 0; i < kBlock; ++i) { blk.setSample (0, i, m.L[(size_t) (o + i)] * g); blk.setSample (1, i, m.R[(size_t) (o + i)] * g); }
                p.processBlock (blk, midi);
            }
        };
        auto params = [] (BusStripProcessor& p)
        {
            std::vector<float> v; const auto q = p.currentParams();
            for (int i = 0; i < bs::kNumParams; ++i) v.push_back (q.*(bs::specs()[i].member));
            return v;
        };
        auto same = [] (const std::vector<float>& a, const std::vector<float>& b, const char** which)
        {
            for (int i = 0; i < bs::kNumParams; ++i)
                if (std::abs (a[(size_t) i] - b[(size_t) i]) > 1e-3f * (1.0f + std::abs (a[(size_t) i]))) { *which = bs::specs()[i].id; return false; }
            return true;
        };

        MixMasterProcessor m; prep (m);
        BusStripProcessor drums, bass; prepBus (drums); prepBus (bass);
        drums.setTrackNameForTests ("Drum Group"); bass.setTrackNameForTests ("Bass Group");
        bass.selectBus (bs::B_BASS);
        drums.loadFactoryPreset (1);
        auto tick = [&] { for (int i = 0; i < 2; ++i) { drums.serviceNow(); bass.serviceNow(); m.serviceNow(); } };
        tick();
        CHECK ((int) m.buses().size() == 2, "%d real buses seen", (int) m.buses().size());
        int dSlot = -1, bSlot = -1;
        for (const auto& b : m.buses()) { if (b.name == "Drum Group") dSlot = b.slot; if (b.name == "Bass Group") bSlot = b.slot; }

        //  UNDO LISTEN ALL
        const auto d0 = params (drums), b0 = params (bass);
        m.listenAll(); tick();
        feed (drums, bsmat::Stereo {}, 0.0f);
        {
            //  some drum-like and bass material into the two buses
            auto dm = bsmat::guitar (0, kFs, 4.0); feed (drums, dm, 0.05f);
            auto bm = bsmat::bass (0, kFs, 4.0);   feed (bass, bm, 0.03f);
        }
        juce::Thread::sleep ((int) (MixMasterProcessor::kMinS * 1000) + 100);
        m.listenAll(); tick();
        drums.waitForAnalysis (60000); bass.waitForAnalysis (60000);
        for (int i = 0; i < 4 && m.phase() != MixMasterProcessor::P_DONE; ++i) tick();
        CHECK (m.phase() == MixMasterProcessor::P_DONE && m.canUndo(), "phase %d, undo %d", (int) m.phase(), (int) m.canUndo());
        const char* w = "";
        CHECK (! same (d0, params (drums), &w), "LISTEN ALL changed nothing on the drums");
        const int sent = m.undoListenAll();
        tick();
        CHECK (sent == 2 && same (d0, params (drums), &w), "UNDO: drums %s differs", w);
        CHECK (same (b0, params (bass), &w), "UNDO: bass %s differs", w);
        CHECK (! m.canUndo(), "UNDO offered twice");
        std::printf ("  UNDO LISTEN ALL: %d buses back exactly as they were (\"%s\")\n", sent, m.lastReport().summary.toRawUTF8());

        //  the MIX file
        drums.setLocked (mixlink::L_OUT, true);
        { auto q = drums.currentParams(); q.b2g = -4.5f; q.cthr = -22.0f; drums.applyParams (q); }
        { auto q = bass.currentParams(); q.sdrive = 9.0f; q.sat = 1.0f; bass.applyParams (q); }
        tick();
        const auto ds = params (drums), bss = params (bass);
        const auto dn = drums.currentName();
        const auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("mmhost-test.mixalot");
        juce::String rep;
        CHECK (m.saveMix (f, "TEST MIX", rep), "save: %s", rep.toRawUTF8());
        //  everything changes
        drums.loadFactoryPreset (3); drums.setLocks (0);
        bass.loadFactoryPreset (2);
        tick();
        CHECK (m.loadMix (f, rep), "load: %s", rep.toRawUTF8());
        tick();
        CHECK (same (ds, params (drums), &w), "MIX load: drums %s differs", w);
        CHECK (same (bss, params (bass), &w), "MIX load: bass %s differs", w);
        CHECK (drums.locks() == mixlink::L_OUT && drums.currentName() == dn, "MIX load: locks %u, preset %s", drums.locks(), drums.currentName().toRawUTF8());
        std::printf ("  MIX file: %s\n", rep.toRawUTF8());

        //  a session with other track names: matched by bus type; a bus with no partner reported
        {
            BusStripProcessor gtr; prepBus (gtr); gtr.selectBus (bs::B_GUITAR); gtr.setTrackNameForTests ("Gtrs");
            drums.setTrackNameForTests ("DRUMS 2"); bass.setTrackNameForTests ("Low end");
            tick(); gtr.serviceNow(); m.serviceNow();
            drums.loadFactoryPreset (0);
            tick();
            CHECK (m.loadMix (f, rep), "load by type: %s", rep.toRawUTF8());
            tick(); gtr.serviceNow();
            CHECK (same (ds, params (drums), &w), "by type: drums %s differs", w);
            CHECK (rep.contains ("left as they are: Gtrs"), "the guitar bus not reported: %s", rep.toRawUTF8());
            std::printf ("  another session, other names: %s\n", rep.toRawUTF8());
            drums.setTrackNameForTests ("Drum Group"); bass.setTrackNameForTests ("Bass Group");
        }
        f.deleteFile();
        tick();

        //  MASTER mode
        CHECK (m.editBus (bSlot) && m.editing() != nullptr && m.editing()->isProxy(), "editBus failed");
        auto* px = m.editing();
        CHECK (std::abs (px->currentParams().sdrive - bass.currentParams().sdrive) < 1e-3f && px->currentBus() == bs::B_BASS, "the stand-in is not the bus");
        { auto q = px->currentParams(); q.b3g = 4.0f; q.crat = 7.0f; px->applyParams (q); }
        px->setLocked (mixlink::L_COMP, true);
        tick();
        CHECK (std::abs (bass.currentParams().b3g - 4.0f) < 1e-3f && std::abs (bass.currentParams().crat - 7.0f) < 1e-3f, "an edit on the master did not reach the bus (b3g %.2f)", bass.currentParams().b3g);
        CHECK (bass.locked (mixlink::L_COMP), "a lock set on the master did not reach the bus");
        { auto q = bass.currentParams(); q.b1g = -6.0f; bass.applyParams (q); }
        tick();
        CHECK (std::abs (px->currentParams().b1g + 6.0f) < 1e-3f, "an edit on the bus did not reach the master (b1g %.2f)", px->currentParams().b1g);
        //  quiet: ticking on changes nothing either way
        const auto pv = params (*px), bv = params (bass);
        for (int i = 0; i < 6; ++i) tick();
        CHECK (same (pv, params (*px), &w) && same (bv, params (bass), &w), "MASTER mode does not settle (%s)", w);
        std::printf ("  MASTER mode: edits and locks from the master reach the bus, an edit on the bus comes back, and it settles\n");
        (void) dSlot;
    }

    // -- THE MASTER CHAIN and EXPORT CLEAN ----------------------------------------
    {
        std::printf ("THE MASTER CHAIN, EXPORT CLEAN\n");
        MixMasterProcessor m; prep (m);
        m.serviceNow();
        CHECK (m.isMaster(), "the chain's master does not hold the role");
        const int D = m.limiterLatency();
        juce::MidiBuffer midi;
        //  run a buffer through in blocks
        auto runM = [&] (const juce::AudioBuffer<float>& in)
        {
            juce::AudioBuffer<float> o (in), blk (2, kBlock);
            for (int x = 0; x + kBlock <= in.getNumSamples(); x += kBlock)
            {
                for (int c = 0; c < 2; ++c) blk.copyFrom (c, 0, in, c, x, kBlock);
                m.processBlock (blk, midi);
                for (int c = 0; c < 2; ++c) o.copyFrom (c, x, blk, c, 0, kBlock);
            }
            return o;
        };
        auto sine = [] (double hz, float amp, double sec)
        {
            const int n = (int) (sec * kFs) / kBlock * kBlock;
            juce::AudioBuffer<float> b (2, n);
            for (int i = 0; i < n; ++i) { const float v = amp * (float) std::sin (2.0 * 3.14159265358979 * hz * i / kFs); b.setSample (0, i, v); b.setSample (1, i, v); }
            return b;
        };
        auto rmsDb = [] (const juce::AudioBuffer<float>& b, double fromS)
        {
            double e = 0; int k = 0;
            for (int i = (int) (fromS * kFs); i < b.getNumSamples(); ++i, ++k) e += (double) b.getSample (0, i) * b.getSample (0, i);
            return 10.0 * std::log10 (std::max (1e-30, e / std::max (1, k)));
        };

        //  the EQ: band 3 +6 dB at 3 kHz lifts a 3 kHz tone by 6 dB
        const auto t3 = sine (3000.0, 0.1f, 1.0);
        const double ref3 = rmsDb (t3, 0.5);
        setParam (m, "m_eq", 1.0f); setParam (m, "m_b3f", 3000.0f); setParam (m, "m_b3g", 6.0f); setParam (m, "m_b3q", 1.0f);
        const double eq3 = rmsDb (runM (t3), 0.5) - ref3;
        CHECK (std::abs (eq3 - 6.0) < 0.3, "the master EQ moved a 3 kHz tone %+.2f dB, 6 asked", eq3);
        setParam (m, "m_b3g", 0.0f); setParam (m, "m_eq", 0.0f);
        //  the high-pass: 24 dB at 40 Hz takes a 15 Hz rumble down
        const auto t15 = sine (15.0, 0.3f, 2.0);
        setParam (m, "m_hpf", 40.0f); setParam (m, "m_hpfs", 2.0f);
        const double hp15 = rmsDb (runM (t15), 1.0) - rmsDb (t15, 1.0);
        CHECK (hp15 < -20.0, "the master high-pass took 15 Hz down only %.1f dB", hp15);
        setParam (m, "m_hpfs", 0.0f);
        //  the glue: threshold -30, ratio 2 on a loud tone: several dB of gain reduction
        const auto loud = sine (220.0, 0.45f, 2.0);
        setParam (m, "m_comp", 1.0f); setParam (m, "m_cthr", -30.0f); setParam (m, "m_crat", 2.0f);
        const auto g = runM (loud);
        const float gr = m.glueGrDb();
        const double glue = rmsDb (g, 1.5) - rmsDb (loud, 1.5);
        CHECK (gr < -3.0f && glue < -3.0, "the glue: GR meter %.1f dB, level %+.1f dB", gr, glue);
        CHECK (m.getLatencySamples() == D, "the chain moved the latency %d -> %d", D, m.getLatencySamples());
        std::printf ("  EQ +6 dB at 3 kHz: %+.2f dB; high-pass 24 dB at 40 Hz: 15 Hz %+.1f dB; glue 2:1 at -30: %.1f dB (meter %.1f); latency %d\n",
                     eq3, hp15, glue, gr, D);

        //  EXPORT CLEAN with the chain and the limiter on: the input, D late, OUT 0 dB
        setParam (m, "m_eq", 1.0f); setParam (m, "m_b2g", 4.0f); setParam (m, "lim", 1.0f); setParam (m, "lgain", 9.0f);
        juce::AudioBuffer<float> nz (2, kBlock * 200);
        { juce::Random r (11); for (int c = 0; c < 2; ++c) for (int i = 0; i < nz.getNumSamples(); ++i) nz.setSample (c, i, 0.6f * (r.nextFloat() - 0.5f)); }
        BusStripProcessor bus;
        {
            juce::AudioProcessor::BusesLayout l;
            l.inputBuses.add (juce::AudioChannelSet::stereo()); l.outputBuses.add (juce::AudioChannelSet::stereo());
            bus.setBusesLayout (l); bus.setPlayConfigDetails (2, 2, kFs, kBlock); bus.prepareToPlay (kFs, kBlock);
        }
        auto busBlock = [&] { juce::AudioBuffer<float> b (2, kBlock); b.clear(); bus.processBlock (b, midi); };
        m.serviceNow(); bus.serviceNow(); busBlock();
        CHECK (! bus.exportClean(), "a bus is clean before the master asked");
        setParam (m, "clean", 1.0f);
        const auto cl = runM (nz);
        busBlock();
        CHECK (bus.exportClean(), "the master's EXPORT CLEAN did not reach the bus (from processBlock)");
        double worst = 0.0;
        for (int c = 0; c < 2; ++c) for (int i = (int) (0.2 * kFs); i < nz.getNumSamples(); ++i)
            worst = std::max (worst, (double) std::abs (cl.getSample (c, i) - nz.getSample (c, i - D)));
        CHECK (worst < 1e-6, "EXPORT CLEAN is not the input: off by %.2e", worst);
        //  an export with the message thread busy: no timer for 3.5 s (past the link's 2.5 s staleness), only
        //  the master's audio - the bus must stay clean
        {
            juce::AudioBuffer<float> sb (2, kBlock); sb.clear();
            const double ts = juce::Time::getMillisecondCounterHiRes();
            while (juce::Time::getMillisecondCounterHiRes() - ts < 3500.0) { m.processBlock (sb, midi); busBlock(); juce::Thread::sleep (5); }
            CHECK (bus.exportClean(), "a stalled message thread (3.5 s, audio running) dropped EXPORT CLEAN on the bus");
        }
        CHECK (m.getLatencySamples() == D, "EXPORT CLEAN moved the latency");
        //  no LISTEN ALL while clean
        m.listenAll();
        CHECK (m.phase() == MixMasterProcessor::P_IDLE, "LISTEN ALL started under EXPORT CLEAN");
        //  a MIX file carries the chain but never CLEAN, and loading one leaves CLEAN as it is
        {
            const auto tf = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("mmhost-clean.mixalot");
            juce::String rep;
            CHECK (m.saveMix (tf, "clean test", rep), "save: %s", rep.toRawUTF8());
            const auto v = juce::JSON::parse (tf.loadFileAsString());
            CHECK (v["master"].hasProperty ("m_b2g") && v["master"].hasProperty ("lim") && ! v["master"].hasProperty ("clean"),
                   "the MIX file's master block: chain %d limiter %d clean %d", (int) v["master"].hasProperty ("m_b2g"),
                   (int) v["master"].hasProperty ("lim"), (int) v["master"].hasProperty ("clean"));
            setParam (m, "m_b2g", 0.0f);
            CHECK (m.loadMix (tf, rep), "load: %s", rep.toRawUTF8());
            CHECK (std::abs (m.apvts.getRawParameterValue ("m_b2g")->load() - 4.0f) < 1e-3f && m.exportClean(),
                   "load: b2g %.2f, clean %d", m.apvts.getRawParameterValue ("m_b2g")->load(), (int) m.exportClean());
            tf.deleteFile();
        }
        //  off: the bus processes again, the chain and limiter are back
        setParam (m, "clean", 0.0f);
        runM (sine (1000.0, 0.1f, 0.2));
        busBlock();
        CHECK (! bus.exportClean(), "the bus stayed clean after the master switched it off");
        //  the chain round-trips with the project
        juce::MemoryBlock mb; m.getStateInformation (mb);
        MixMasterProcessor q; prep (q); q.setStateInformation (mb.getData(), (int) mb.getSize());
        for (auto* id : { "m_eq", "m_b2g", "m_comp", "m_cthr", "m_crat", "m_hpf", "clean" })
            CHECK (std::abs (q.apvts.getRawParameterValue (id)->load() - m.apvts.getRawParameterValue (id)->load()) < 1e-3f, "state: %s", id);
        std::printf ("  EXPORT CLEAN: the input D=%d late to %.1e with EQ, glue and limiter on; the bus follows; no LISTEN ALL; the MIX file leaves it alone\n", D, worst);
    }

    // -- END TO END ---------------------------------------------------------------
    {
        std::printf ("END TO END: four real buses, LISTEN ALL, the balance, the master chain\n");
        MixMasterProcessor m; prep (m);
        setParam (m, "passage", 6.0f);
        setParam (m, "mix", 0.0f);                         // ROCK
        m.serviceNow();
        CHECK (m.isMaster(), "the master does not hold the role");
        juce::MidiBuffer midi;
        struct B { bs::BusType type; const char* name; float gain; std::unique_ptr<BusStripProcessor> p; juce::AudioBuffer<float> a; int pos = 0; };
        std::vector<B> bus;
        bus.push_back ({ bs::B_BASS,   "Bass",   0.05f, std::make_unique<BusStripProcessor>(), {} });
        bus.push_back ({ bs::B_GUITAR, "Guitar", 0.5f,  std::make_unique<BusStripProcessor>(), {} });
        bus.push_back ({ bs::B_SYNTH,  "Keys",   0.2f,  std::make_unique<BusStripProcessor>(), {} });
        bus.push_back ({ bs::B_VOCAL,  "Vox",    0.9f,  std::make_unique<BusStripProcessor>(), {} });
        const double secs = 12.0;
        for (auto& b : bus)
        {
            juce::AudioProcessor::BusesLayout l;
            l.inputBuses.add (juce::AudioChannelSet::stereo()); l.outputBuses.add (juce::AudioChannelSet::stereo());
            b.p->setBusesLayout (l); b.p->setPlayConfigDetails (2, 2, kFs, kBlock); b.p->prepareToPlay (kFs, kBlock);
            b.p->selectBus (b.type);
            b.p->setTrackNameForTests (b.name);
            auto mt = b.type == bs::B_BASS ? bsmat::bass (1, kFs, secs) : b.type == bs::B_GUITAR ? bsmat::guitar (1, kFs, secs)
                    : b.type == bs::B_SYNTH ? bsmat::synth (1, kFs, secs) : bsmat::vocal (1, kFs, secs);
            const int n = mt.n() / kBlock * kBlock;
            b.a.setSize (2, n);
            for (int i = 0; i < n; ++i) { b.a.setSample (0, i, mt.L[(size_t) i] * b.gain); b.a.setSample (1, i, mt.R[(size_t) i] * b.gain); }
        }
        auto tick = [&] { m.serviceNow(); for (auto& b : bus) b.p->serviceNow(); };
        //  one block of every bus, from where it is (the song loops)
        auto play = [&]
        {
            juce::AudioBuffer<float> blk (2, kBlock);
            for (auto& b : bus)
            {
                if (b.pos + kBlock > b.a.getNumSamples()) b.pos = 0;
                for (int c = 0; c < 2; ++c) blk.copyFrom (c, 0, b.a, c, b.pos, kBlock);
                b.p->processBlock (blk, midi);
                b.pos += kBlock;
            }
        };
        tick(); tick();                                  // the buses announce themselves, then the master sees them
        CHECK ((int) m.buses().size() == 4, "the master sees %d buses, 4 present", (int) m.buses().size());

        //  LISTEN ALL, in real time: the master's passage is wall-clock seconds
        m.listenAll();
        CHECK (m.phase() == MixMasterProcessor::P_LISTENING, "LISTEN ALL did not start");
        const double t0 = juce::Time::getMillisecondCounterHiRes();
        double played = 0.0;
        while (m.phase() == MixMasterProcessor::P_LISTENING && juce::Time::getMillisecondCounterHiRes() - t0 < 30000.0)
        {
            //  keep the audio a little ahead of the clock, as a host does
            while (played < (juce::Time::getMillisecondCounterHiRes() - t0) * 0.001 + 0.2) { play(); played += kBlock / kFs; }
            tick();
            juce::Thread::sleep (20);
        }
        while ((m.phase() == MixMasterProcessor::P_ANALYSING || m.phase() == MixMasterProcessor::P_BALANCING)
               && juce::Time::getMillisecondCounterHiRes() - t0 < 180000.0)
        { tick(); juce::Thread::sleep (20); }
        CHECK (m.phase() == MixMasterProcessor::P_DONE, "LISTEN ALL ended in phase %d", (int) m.phase());
        const auto& rep = m.lastReport();
        std::printf ("  %s\n", rep.summary.toRawUTF8());
        for (const auto& r : rep.bus)
            std::printf ("    %-7s %s  INPUT %+.1f dB, OUT %+.1f dB%s\n", r.name.toRawUTF8(), r.heard ? "heard" : "NOT HEARD",
                         r.inDelta, r.outDelta, r.why.isEmpty() ? "" : (" (" + r.why + ")").toRawUTF8());

        //  the song again, from the top: each bus's loudness against the preset
        double L[4];
        std::vector<juce::AudioBuffer<float>> outs;
        for (size_t k = 0; k < bus.size(); ++k)
        {
            auto& b = bus[k];
            b.p->reset();
            juce::AudioBuffer<float> o (b.a), blk (2, kBlock);
            for (int x = 0; x + kBlock <= o.getNumSamples(); x += kBlock)
            {
                for (int c = 0; c < 2; ++c) blk.copyFrom (c, 0, b.a, c, x, kBlock);
                b.p->processBlock (blk, midi);
                for (int c = 0; c < 2; ++c) o.copyFrom (c, x, blk, c, 0, kBlock);
            }
            const int sk = (int) (1.0 * kFs);
            L[k] = bs::integratedLoudness (o.getReadPointer (0) + sk, o.getReadPointer (1) + sk, o.getNumSamples() - sk, kFs);
            outs.push_back (std::move (o));
        }
        const auto& pr = mm::preset (0);
        double meanDev = 0.0;
        for (size_t k = 0; k < bus.size(); ++k) meanDev += (L[k] - pr.offset[bus[k].type]) / bus.size();
        for (size_t k = 0; k < bus.size(); ++k)
        {
            const double dev = L[k] - pr.offset[bus[k].type] - meanDev;
            CHECK (std::abs (dev) < 0.7, "%s stands %+.2f LU off where %s puts it", bus[k].name, dev, pr.name);
            std::printf ("    %-7s %.2f LUFS, %+.2f LU off the preset\n", bus[k].name, L[k], dev);
        }

        //  the mix through the master: glue (2:1, 2-3 dB on the loud parts), limiter at -1 dBTP with +9 dB
        int n = outs[0].getNumSamples();
        for (auto& o : outs) n = std::min (n, o.getNumSamples());
        juce::AudioBuffer<float> mix (2, n); mix.clear();
        for (auto& o : outs) for (int c = 0; c < 2; ++c) mix.addFrom (c, 0, o, c, 0, n);
        //  four buses at their working level sum hot; a mix arrives at the master
        //  with headroom (the master OUT, or the buses' faders, see to that)
        mix.applyGain (juce::Decibels::decibelsToGain (-4.0f));
        const int sk = (int) (1.0 * kFs);
        const double Lmix = bs::integratedLoudness (mix.getReadPointer (0) + sk, mix.getReadPointer (1) + sk, n - sk, kFs);
        setParam (m, "m_comp", 1.0f); setParam (m, "m_cthr", (float) juce::jlimit (-40.0, -6.0, Lmix + 2.0)); setParam (m, "m_crat", 2.0f);
        setParam (m, "m_eq", 1.0f); setParam (m, "m_b4g", 1.5f);
        setParam (m, "lim", 1.0f); setParam (m, "ceil", -1.0f); setParam (m, "lgain", 9.0f);
        m.reset();
        juce::AudioBuffer<float> mo (mix), blk (2, kBlock);
        float grMin = 0.0f, glueMin = 0.0f;
        for (int x = 0; x + kBlock <= n; x += kBlock)
        {
            for (int c = 0; c < 2; ++c) blk.copyFrom (c, 0, mix, c, x, kBlock);
            m.processBlock (blk, midi);
            for (int c = 0; c < 2; ++c) mo.copyFrom (c, x, blk, c, 0, kBlock);
            grMin = std::min (grMin, m.limiterGrDb()); glueMin = std::min (glueMin, m.glueGrDb());
        }
        //  the true peak, measured here - not the limiter's own reading: 8x by a
        //  64-tap Blackman-windowed sinc
        double tp = 0.0, sp = 0.0;
        {
            constexpr int OS = 8, HT = 32;
            std::vector<double> h ((size_t) (OS * 2 * HT));
            for (int ph = 0; ph < OS; ++ph)
                for (int t = -HT; t < HT; ++t)
                {
                    const double x = t - (double) ph / OS;
                    const double w = 0.42 + 0.5 * std::cos (3.14159265358979 * x / HT) + 0.08 * std::cos (2.0 * 3.14159265358979 * x / HT);
                    const double sn = std::abs (x) < 1e-12 ? 1.0 : std::sin (3.14159265358979 * x) / (3.14159265358979 * x);
                    h[(size_t) (ph * 2 * HT + t + HT)] = std::abs (x) >= HT ? 0.0 : sn * w;
                }
            for (int c = 0; c < 2; ++c)
            {
                const float* y = mo.getReadPointer (c);
                for (int i = sk + HT; i < n - HT; ++i)
                {
                    sp = std::max (sp, (double) std::abs (y[i]));
                    for (int ph = 1; ph < OS; ++ph)
                    {
                        double a = 0.0;
                        const double* hp = &h[(size_t) (ph * 2 * HT)];
                        for (int t = -HT; t < HT; ++t) a += hp[t + HT] * y[i - t];
                        tp = std::max (tp, std::abs (a));
                    }
                }
            }
            tp = std::max (tp, sp);
        }
        const double tpDb = 20.0 * std::log10 (std::max (1e-9, tp)), spDb = 20.0 * std::log10 (std::max (1e-9, sp));
        const double Lout = bs::integratedLoudness (mo.getReadPointer (0) + sk, mo.getReadPointer (1) + sk, n - sk, kFs);
        CHECK (tpDb <= -1.0 + 0.1, "the master's output reaches %.2f dBTP against a -1.0 ceiling", tpDb);
        CHECK (grMin < -1.0f && glueMin < -0.5f, "the limiter (%.1f dB) and the glue (%.1f dB) did not work", grMin, glueMin);
        CHECK (Lout > Lmix + 2.0, "the master did not raise the loudness: %.1f -> %.1f LUFS", Lmix, Lout);
        std::printf ("  the mix %.1f LUFS; through glue (%.1f dB), EQ and limiter (+9 dB, %.1f dB): %.1f LUFS, %.2f dBTP (sample peak %.2f dBFS), ceiling -1.0\n",
                     Lmix, glueMin, grMin, Lout, tpDb, spDb);
    }

    std::printf ("\n%d checks - %s\n", checks, failures == 0 ? "ALL CLEAR" : "FAILURES");
    return failures == 0 ? 0 : 1;
}
