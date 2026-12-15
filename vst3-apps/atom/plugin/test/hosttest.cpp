// ATOM host harness. The bench proves the engine; this proves the WRAPPER,
// the part a DAW touches: the parameter table, MIDI timing and the GM tom
// notes, the latency report, the host tempo reaching the echo, programs,
// state and user patches. No DAW, no audio device, no window.

#include <JuceHeader.h>

#include "../src/PluginProcessor.h"

static int failures = 0, checks = 0;
#define CHECK(cond, ...) do { ++checks; if (!(cond)) { ++failures; \
    std::printf ("FAIL @%d: ", __LINE__); std::printf (__VA_ARGS__); std::printf ("\n"); } } while (0)

namespace
{
    constexpr double kFs = 48000.0;
    constexpr int kBlock = 256;

    struct FakeHead : juce::AudioPlayHead
    {
        double bpm = 120.0;
        juce::Optional<PositionInfo> getPosition() const override
        {
            PositionInfo p; p.setBpm (bpm); p.setIsPlaying (true); return p;
        }
    };

    juce::AudioBuffer<float> run (ATomProcessor& p, int blocks, int noteAt = -1, int note = 48, int vel = 127)
    {
        juce::AudioBuffer<float> all (2, blocks * kBlock), blk (2, kBlock);
        for (int b = 0; b < blocks; ++b)
        {
            juce::MidiBuffer midi;
            if (noteAt >= b * kBlock && noteAt < (b + 1) * kBlock)
                midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) vel), noteAt - b * kBlock);
            blk.clear();
            p.processBlock (blk, midi);
            for (int ch = 0; ch < 2; ++ch) all.copyFrom (ch, b * kBlock, blk, ch, 0, kBlock);
        }
        return all;
    }
    float peak (const juce::AudioBuffer<float>& b, int ch = 0, int a = 0, int n = -1)
    {
        if (n < 0) n = b.getNumSamples() - a;
        return b.getMagnitude (ch, a, n);
    }
    void setP (ATomProcessor& proc, const char* id, float v)
    {
        if (auto* p = proc.apvts.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 (v));
    }
    //  the pitch of the strongest line near f (Goertzel scan, +-150 cents)
    double pitchNear (const juce::AudioBuffer<float>& b, int a, int n, double f)
    {
        double best = -1, bf = f;
        for (int c = -150; c <= 150; ++c)
        {
            const double ff = f * std::pow (2.0, c / 1200.0);
            double re = 0, im = 0;
            for (int i = 0; i < n; ++i)
            {
                const double w = 0.5 - 0.5 * std::cos (2.0 * juce::MathConstants<double>::pi * i / n);
                const double ph = 2.0 * juce::MathConstants<double>::pi * ff * (a + i) / kFs;
                re += w * b.getSample (0, a + i) * std::cos (ph);
                im -= w * b.getSample (0, a + i) * std::sin (ph);
            }
            const double m = re * re + im * im;
            if (m > best) { best = m; bf = ff; }
        }
        return bf;
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    std::printf ("ATOM host harness\n\n");

    ATomProcessor proc;
    proc.setPlayConfigDetails (0, 2, kFs, kBlock);
    proc.prepareToPlay (kFs, kBlock);

    // -- the parameter table ------------------------------------------------
    {
        juce::StringArray ids;
        for (auto* p : proc.getParameters())
            if (auto* wp = dynamic_cast<juce::AudioProcessorParameterWithID*> (p)) ids.add (wp->paramID);
        const int before = ids.size();
        ids.removeDuplicates (false);
        CHECK (ids.size() == before, "a parameter id is declared twice");
        CHECK (before == at::kNumParams, "%d host parameters, the table has %d", before, at::kNumParams);
        std::printf ("  %d host parameters, uniquely named\n", before);
        CHECK (proc.acceptsMidi() && proc.getTotalNumInputChannels() == 0, "not an instrument that takes MIDI");
        auto* gate = proc.apvts.getParameter ("gate");
        CHECK (gate != nullptr && gate->getText (0.0f, 32) == "OFF", "GATE at 0 does not say OFF");
        auto* reso = proc.apvts.getParameter ("reso");
        CHECK (reso != nullptr && reso->getText (reso->convertTo0to1 (2.0f), 32) == "+2.0 st", "RESO does not read +2.0 st");
        auto* tom = proc.apvts.getParameter ("tom");
        CHECK (tom != nullptr && tom->getText (1.0f, 32).contains ("18"), "TOM does not name the 18-inch floor tom");
    }

    // -- silence, then a note -------------------------------------------------
    {
        const auto s = run (proc, 40);
        CHECK (peak (s) == 0.0f, "no MIDI, and yet sound (%.3g)", peak (s));

        proc.setCurrentProgram (at::presetByName ("Studio Toms"));
        proc.prepareToPlay (kFs, kBlock);
        const auto a = run (proc, 100, 1000);
        const float pk = peak (a);
        float lr = 0;
        for (int i = 0; i < a.getNumSamples(); ++i) lr = std::max (lr, std::abs (a.getSample (0, i) - a.getSample (1, i)));
        std::printf ("  Studio Toms on MIDI note 48: peak %.3f, left/right differ by %.3g\n", pk, lr);
        CHECK (pk > 0.2f && pk <= 1.0f, "a note plays at %.3f", pk);
        CHECK (lr == 0.0f, "with no echo a tom is mono, both sides identical");

        const int lat = proc.getLatencySamples();
        int onset = -1;
        for (int i = 0; i < a.getNumSamples(); ++i) if (std::abs (a.getSample (0, i)) > 0.01f) { onset = i; break; }
        std::printf ("  latency reported %d; a note at sample 1000 is heard from sample %d\n", lat, onset);
        CHECK (lat == 23 + 72, "latency %d", lat);
        CHECK (onset >= 1000 + lat - 8 && onset <= 1000 + lat + 30, "the note lands at %d", onset);
    }

    // -- the GM tom notes through the host: six drums, high to low ----------------
    {
        proc.setCurrentProgram (at::presetByName ("808 Toms"));
        setP (proc, "keys", (float) at::KEYS_GM);
        const auto p = proc.currentParams();
        double worst = 0;
        for (int d = 0; d < at::kNumDrums; ++d)
        {
            proc.prepareToPlay (kFs, kBlock);
            const auto x = run (proc, 80, 10, at::kDrumGm[d]);
            const double want = at::Engine::drumHz (p, d);
            const double got = pitchNear (x, 4800, 9600, want);
            worst = std::max (worst, std::abs (1200.0 * std::log2 (got / want)));
        }
        std::printf ("  GM KIT through the host: notes 50 48 47 45 43 41 play the six drums, worst %.1f cents\n", worst);
        CHECK (worst < 5.0, "a GM tom note plays the wrong drum (%.1f cents)", worst);

        //  a note GM leaves undefined plays the selected TOM - what Beetmachine sends
        setP (proc, "tom", 4.0f);
        proc.prepareToPlay (kFs, kBlock);
        const auto x = run (proc, 80, 10, 60);
        const double want = at::Engine::drumHz (proc.currentParams(), 4);
        const double got = pitchNear (x, 4800, 9600, want);
        std::printf ("  note 60 under GM KIT plays TOM (16\" floor): %.1f Hz (%.1f)\n", got, want);
        CHECK (std::abs (1200.0 * std::log2 (got / want)) < 5.0, "an undefined note does not play TOM");
    }

    // -- the host's tempo reaches the echo -------------------------------------
    {
        FakeHead head; head.bpm = 90.0;
        proc.setPlayHead (&head);
        proc.setCurrentProgram (at::presetByName ("Dub Toms"));     // a dotted-eighth echo
        setP (proc, "time", 4.0f);                                  // make it a quarter
        proc.prepareToPlay (kFs, kBlock);
        const auto a = run (proc, 200, 10);
        const int lat = proc.getLatencySamples();
        const int at = 10 + lat + (int) std::lround (60.0 / 90.0 * kFs);
        const float rep = peak (a, 0, at - 200, 2400), before = peak (a, 0, at - 9600, 2400);
        float lr = 0;
        for (int i = 0; i < a.getNumSamples(); ++i) lr = std::max (lr, std::abs (a.getSample (0, i) - a.getSample (1, i)));
        std::printf ("  host at 90 BPM: panel reads %.1f; a quarter-note repeat at 667 ms %.3f (before it %.3f); L/R differ %.3f\n",
                     proc.hostBpm(), rep, before, lr);
        CHECK (std::abs (proc.hostBpm() - 90.0) < 1e-9, "the host tempo is not read");
        CHECK (rep > 1.5f * before && rep > 0.02f, "the echo does not land on the host's quarter note");
        CHECK (lr > 0.01f, "the echo is not stereo");
        proc.setPlayHead (nullptr);
    }

    // -- programs: every factory preset loads exactly and plays bounded ------
    {
        float worst = 0; bool exact = true;
        for (int i = 0; i < proc.getNumPrograms(); ++i)
        {
            proc.setCurrentProgram (i);
            const auto want = at::presetParams (i), got = proc.currentParams();
            for (int k = 0; k < at::kNumParams; ++k)
            {
                const auto& s = at::specs()[k];
                const float tol = 1.0e-4f * (s.hi - s.lo);
                if (std::abs (want.*(s.member) - got.*(s.member)) > tol)
                { exact = false; std::printf ("  %s: %s %g != %g\n", at::preset (i).name, s.id, got.*(s.member), want.*(s.member)); }
            }
            proc.prepareToPlay (kFs, kBlock);
            const auto x = run (proc, 60, 10, 45);
            worst = std::max ({ worst, peak (x, 0), peak (x, 1) });
            CHECK (peak (x) > 0.05f, "%s is silent in the host", at::preset (i).name);
        }
        std::printf ("  %d programs load exactly; loudest peak %.3f\n", proc.getNumPrograms(), worst);
        CHECK (exact, "a program does not load its own values");
        CHECK (worst <= 1.0f, "a program leaves full scale");
    }

    // -- the pad, the rim shot and the six drum buttons -------------------------
    {
        proc.setCurrentProgram (1);
        for (int a = 0; a < at::NUM_ARTICS; ++a)
        {
            proc.prepareToPlay (kFs, kBlock);
            const int before = proc.hitCount();
            proc.triggerFromUI (1.0f, a);
            const auto x = run (proc, 40);
            CHECK (proc.hitCount() == before + 1 && peak (x) > 0.02f, "the panel's articulation %d does not hit", a);
        }
        for (int d = 0; d < at::kNumDrums; ++d)
        {
            proc.prepareToPlay (kFs, kBlock);
            proc.triggerFromUI (1.0f, at::ART_TOM, d);
            const auto x = run (proc, 40);
            CHECK (proc.lastDrum() == d && peak (x) > 0.02f, "the panel's drum %d does not play", d);
        }
        std::printf ("  the pad plays the tom and the rim shot; the six buttons play the six drums\n");
    }

    // -- a mono bus ---------------------------------------------------------------
    {
        ATomProcessor m;
        juce::AudioProcessor::BusesLayout lay;
        lay.outputBuses.add (juce::AudioChannelSet::mono());
        CHECK (m.setBusesLayout (lay), "a mono output is refused");
        m.setCurrentProgram (at::presetByName ("Dub Toms"));
        m.prepareToPlay (kFs, kBlock);
        juce::AudioBuffer<float> b (1, kBlock);
        float pk = 0;
        for (int i = 0; i < 100; ++i)
        {
            juce::MidiBuffer midi;
            if (i == 0) midi.addEvent (juce::MidiMessage::noteOn (1, 48, (juce::uint8) 127), 0);
            b.clear(); m.processBlock (b, midi);
            pk = std::max (pk, b.getMagnitude (0, 0, kBlock));
        }
        CHECK (pk > 0.05f && pk <= 1.0f, "a mono bus plays at %.3f", pk);
    }

    // -- state and user patches ---------------------------------------------------
    {
        const int fl = at::presetByName ("Floor Thunder");
        proc.setCurrentProgram (fl);
        setP (proc, "decay", 1777.0f);
        setP (proc, "tom", 3.0f);
        juce::MemoryBlock mb;
        proc.getStateInformation (mb);
        ATomProcessor fresh;
        fresh.setStateInformation (mb.getData(), (int) mb.getSize());
        const auto a = proc.currentParams(), b = fresh.currentParams();
        bool same = true;
        for (int k = 0; k < at::kNumParams; ++k)
            same = same && std::abs (a.*(at::specs()[k].member) - b.*(at::specs()[k].member)) < 1.0e-3f;
        CHECK (same, "the state round trip changed a parameter");
        CHECK (fresh.getCurrentProgram() == fl && fresh.currentName() == "Floor Thunder", "the preset name did not survive");

        const auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("atom-test.json");
        CHECK (proc.saveUserPatch (f, "My Test Toms"), "saving a patch failed");
        ATomProcessor other;
        CHECK (other.loadUserPatch (f), "loading a patch failed");
        const auto c = other.currentParams();
        bool same2 = true;
        for (int k = 0; k < at::kNumParams; ++k)
            same2 = same2 && std::abs (a.*(at::specs()[k].member) - c.*(at::specs()[k].member)) < 1.0e-3f;
        CHECK (same2 && other.currentName() == "My Test Toms", "a user patch did not round-trip");
        f.deleteFile();
        std::printf ("  state and user patches round-trip; DECAY 1777 ms came back %.1f, TOM %.0f\n", c.decay, c.tom);
        CHECK (proc.patchFolder().getFileName() == "ATom", "the patch folder is not named ATom");
    }

    std::printf ("\n%d checks", checks);
    if (failures == 0) std::printf (" - ALL CLEAR\n");
    else               std::printf (" - %d FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
