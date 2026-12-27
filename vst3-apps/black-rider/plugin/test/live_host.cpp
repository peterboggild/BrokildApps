/*  BLACK RIDER LIVE - the wrapper, without a DAW: what a host is offered, the
    keyboard's knobs, pickup, the set, and the state. The player's own settings
    file is put back as it was. */
#include <JuceHeader.h>
#include <thread>
#define NOMINMAX
#include <windows.h>
#include "PluginProcessor.h"
#include "bwfx_juce.h"
static int checks = 0, fails = 0;
static void CHECK (bool ok, const juce::String& what) { ++checks; if (! ok) ++fails; std::printf ("  %s  %s\n", ok ? "ok  " : "FAIL", what.toRawUTF8()); }
static float val0 (BlackRiderAudioProcessor& p, const juce::String& id) { return p.apvts.getRawParameterValue (id)->load(); }
static void msg (BlackRiderAudioProcessor& p, const juce::String& json) { p.handleUiMessage (juce::JSON::parse (json)); }
static void pump (int ms) { 
    const auto end = juce::Time::getMillisecondCounter() + (juce::uint32) ms; MSG m;
    while (juce::Time::getMillisecondCounter() < end) { while (PeekMessageW (&m, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage (&m); DispatchMessageW (&m); } Sleep (1); }
}
//  everything a patch owns, plus the rack: what must not depend on what came before
static juce::String whole (BlackRiderAudioProcessor& p)
{
    juce::String s; for (int i = 0; i < bk::numParams(); ++i) { const juce::String id (bk::paramSpec (i).id); if (id != "os" && id != "volume") s << id << "=" << juce::String (val0 (p, id), 5) << ";"; }
    for (int i = 0; i < 5; ++i) s << juce::String (val0 (p, bwfx_juce::macroParamId (i)), 4) << ";";
    return s + juce::String (p.bwfxRack.toJson());
}
static void dirty (BlackRiderAudioProcessor& p, juce::Random& r)
{
    for (int i = 0; i < bk::numParams(); ++i) { auto* q = p.apvts.getParameter (bk::paramSpec (i).id); q->setValueNotifyingHost (r.nextFloat()); }
    for (int i = 0; i < 5; ++i) p.apvts.getParameter (bwfx_juce::macroParamId (i))->setValueNotifyingHost (r.nextFloat());
    for (int t = 0; t < 12; ++t) p.bwfxRack.setEnabled (t, r.nextBool());
    for (int c = 0; c < bwfx::numCharacters(); ++c) p.bwfxRack.setCharArmed (c, true);
}
static float val (BlackRiderAudioProcessor& p, const char* id) { return p.apvts.getRawParameterValue (id)->load(); }
static void cc (BlackRiderAudioProcessor& p, int n, std::initializer_list<int> vals)
{
    for (int v : vals)
    { juce::AudioBuffer<float> b (2, 128); juce::MidiBuffer m; m.addEvent (juce::MidiMessage::controllerEvent (1, n, v), 0); p.processBlock (b, m); }
}
int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    const auto file = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Brokild/BlackRider.settings");
    const bool had = file.existsAsFile(); const auto was = file.loadFileAsString();
    juce::MemoryBlock state;
    {
        BlackRiderAudioProcessor p; p.setPlayConfigDetails (0, 2, 48000, 128); p.prepareToPlay (48000, 128);
        int offered = 0; juce::StringArray first;
        for (auto* q : p.getParameters()) if (q->isAutomatable()) { ++offered; if (first.size() < 8) first.add (q->getName (40)); }
        CHECK (offered + 1 <= 64, "a host is offered " + juce::String (offered) + " + Bypass (Ableton Live's limit is 64)");
        CHECK (first[0] == "LPF CUTOFF" && first[1] == "LPF PEAK" && first[7] == "VOLUME", "first bank: " + first.joinIntoString (", "));
        CHECK (p.getParameters().size() == bk::numParams() + 5 + 1, "and every parameter still exists, " + juce::String (p.getParameters().size()));

        msg (p, "{\"k\":\"clearcc\"}");
        msg (p, "{\"k\":\"learn\",\"id\":\"hpf\",\"on\":true}"); cc (p, 21, { 1 }); cc (p, 21, { 40 });
        CHECK (std::abs (val (p, "hpf") - 40 / 127.0f) < 0.01f, "learn: CC 21 turns the high pass");
        msg (p, "{\"k\":\"p\",\"id\":\"hpf\",\"v\":0.8}"); cc (p, 21, { 45, 50 });
        CHECK (std::abs (val (p, "hpf") - 0.8f) < 1e-4f, "pickup: after the sound moved, the knob waits");
        cc (p, 21, { 90, 110 }); CHECK (std::abs (val (p, "hpf") - 110 / 127.0f) < 0.01f, "...until it passes the value, then has it");
        cc (p, 21, { 20 });      CHECK (std::abs (val (p, "hpf") - 20 / 127.0f) < 0.01f, "...and keeps it, however fast it turns");
        msg (p, "{\"k\":\"live\",\"s\":\"{\\\"pickup\\\":false}\"}"); msg (p, "{\"k\":\"p\",\"id\":\"hpf\",\"v\":0.8}"); cc (p, 21, { 10 });
        CHECK (std::abs (val (p, "hpf") - 10 / 127.0f) < 0.01f, "JUMP: obeys at once"); msg (p, "{\"k\":\"live\",\"s\":\"{\\\"pickup\\\":true}\"}");
        msg (p, "{\"k\":\"learn\",\"id\":\"o2sync\",\"on\":true}"); cc (p, 22, { 127 }); CHECK (val (p, "o2sync") == 1.0f, "a switch obeys a button at once"); cc (p, 22, { 0 });

        // the set
        msg (p, "{\"k\":\"seed\",\"n\":12}"); msg (p, "{\"k\":\"p\",\"id\":\"lpf\",\"v\":0.31}"); msg (p, "{\"k\":\"slot\",\"op\":\"store\",\"i\":0}");
        msg (p, "{\"k\":\"seed\",\"n\":150}"); msg (p, "{\"k\":\"p\",\"id\":\"lpf\",\"v\":0.72}"); msg (p, "{\"k\":\"slot\",\"op\":\"store\",\"i\":3}");
        msg (p, "{\"k\":\"slot\",\"op\":\"recall\",\"i\":0}"); CHECK (std::abs (val (p, "lpf") - 0.31f) < 1e-4f && val (p, "seed") == 12, "a slot brings the whole patch back");
        msg (p, "{\"k\":\"learn\",\"id\":\"slot4\",\"on\":true}"); cc (p, 40, { 127 }); pump (150);
        CHECK (std::abs (val (p, "lpf") - 0.72f) < 1e-4f && val (p, "setslot") == 4, "a pad on the keyboard recalls slot 4, and the host sees it");
        p.apvts.getParameter ("setslot")->setValueNotifyingHost (0.0f); pump (150); CHECK (std::abs (val (p, "lpf") - 0.31f) < 1e-4f, "the host's SET parameter recalls slot 1");
        { juce::AudioBuffer<float> b (2, 128); juce::MidiBuffer m; m.addEvent (juce::MidiMessage::programChange (1, 3), 0); p.processBlock (b, m); } pump (150);
        CHECK (std::abs (val (p, "lpf") - 0.72f) < 1e-4f, "Program Change 4 recalls slot 4");
        msg (p, "{\"k\":\"slot\",\"op\":\"recall\",\"i\":6}"); CHECK (std::abs (val (p, "lpf") - 0.72f) < 1e-4f, "an empty slot changes nothing");
        msg (p, "{\"k\":\"p\",\"id\":\"lpf\",\"v\":0.55}"); pump (60); p.getStateInformation (state);

        // it still is an instrument, and the same one
        float peak = 0; { juce::AudioBuffer<float> b (2, 128); juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (1, 48, 0.9f), 0);
          for (int i = 0; i < 200; ++i) { p.processBlock (b, m); m.clear(); peak = juce::jmax (peak, b.getMagnitude (0, 128)); } }
        CHECK (peak > 0.01f && peak < 4.0f, "a note sounds, peak " + juce::String (peak, 3));
    }
    {
        BlackRiderAudioProcessor q; q.prepareToPlay (48000, 128); cc (q, 21, { 60, 1, 126 });
        CHECK (val (q, "hpf") > 0.9f, "a NEW instance already knows the keyboard");
        q.setStateInformation (state.getData(), (int) state.getSize()); pump (150);
        CHECK (std::abs (val (q, "lpf") - 0.55f) < 1e-4f, "a reopened project keeps the edit (the set does not recall itself)");
        msg (q, "{\"k\":\"slot\",\"op\":\"recall\",\"i\":0}"); CHECK (std::abs (val (q, "lpf") - 0.31f) < 1e-4f, "and has its set");
    }
    {
        std::printf ("-- does anything linger from the last sound?\n");
        BlackRiderAudioProcessor a, b; a.prepareToPlay (48000, 128); b.prepareToPlay (48000, 128); juce::Random r (7);
        int bad = 0; for (int s = 0; s < 200; ++s) { const auto m = "{\"k\":\"seed\",\"n\":" + juce::String (s) + "}"; dirty (a, r); msg (a, m); msg (b, m); if (whole (a) != whole (b)) ++bad; }
        CHECK (bad == 0, "200 seeds after a random mess = the same seeds after nothing, " + juce::String (bad) + " differ");
        bad = 0; for (int i = 0; i < bk::NUM_RECIPES; ++i) { const auto m = "{\"k\":\"recipe\",\"i\":" + juce::String (i) + "}"; msg (a, "{\"k\":\"seed\",\"n\":0}"); dirty (a, r); msg (a, "{\"k\":\"p\",\"id\":\"seed\",\"v\":0}"); msg (b, "{\"k\":\"seed\",\"n\":0}"); msg (a, m); msg (b, m); if (whole (a) != whole (b)) ++bad; }
        CHECK (bad == 0, "12 signature patches likewise, " + juce::String (bad) + " differ");
        const auto t = juce::File::createTempFile (".json"); t.replaceWithText ("{\"app\":\"blackrider\",\"params\":{\"lpf\":0.4,\"seed\":0}}");
        auto* o = new juce::DynamicObject(); o->setProperty ("k", "presetLoad"); o->setProperty ("path", t.getFullPathName()); const juce::var load (o);
        dirty (a, r); a.handleUiMessage (load); b.handleUiMessage (load); CHECK (whole (a) == whole (b), "a patch file that names one parameter leaves nothing of the last sound"); t.deleteFile();

        std::printf ("-- the vibrato\n");
        int on = 0; for (int s = 0; s < 200; ++s) { bk::Params q; bk::seedPatch (s, q); if (q.lwheel > 0.01f) ++on; } std::printf ("     %d of 200 seeds have WHEEL > VIBRATO above zero\n", on);
        const auto wobble = [&] (int wheel) { msg (b, "{\"k\":\"panic\"}"); msg (b, "{\"k\":\"seed\",\"n\":0}"); b.apvts.getParameter ("lpitch")->setValueNotifyingHost (0); cc (b, 1, { wheel });
            juce::AudioBuffer<float> x (2, 128); juce::MidiBuffer m; b.processBlock (x, m); return b.engine.uiWheel(); };
        CHECK (wobble (2) == 0.0f, "a wheel that rests at 2 of 127 counts as home"); CHECK (wobble (64) > 0.4f, "a wheel that is up counts");
        { msg (b, "{\"k\":\"panic\"}"); juce::AudioBuffer<float> x (2, 128); juce::MidiBuffer m; b.processBlock (x, m); } CHECK (b.engine.uiWheel() == 0.0f, "PANIC brings the wheel home");
    }
    {
        std::printf ("-- abuse\n");
        BlackRiderAudioProcessor p; p.prepareToPlay (48000, 128); juce::Random r (3);
        { juce::AudioBuffer<float> b (2, 8192); juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (1, 48, 0.9f), 0); p.bwfxRack.setEnabled (4, true); p.processBlock (b, m); CHECK (b.getMagnitude (0, 8192) < 4.0f, "a block 64 times the announced size"); }
        for (const char* j : { "null", "[]", "{}", "{\"k\":\"p\"}", "{\"k\":\"p\",\"id\":\"lpf\",\"v\":1e999}", "{\"k\":\"p\",\"id\":\"lpf\",\"v\":-7}", "{\"k\":\"note\",\"n\":9999,\"on\":true}", "{\"k\":\"note\",\"n\":-5,\"on\":true}", "{\"k\":\"seed\",\"n\":-4}", "{\"k\":\"recipe\",\"i\":999}", "{\"k\":\"recipe\",\"i\":-1}", "{\"k\":\"slot\",\"op\":\"recall\",\"i\":99}", "{\"k\":\"slot\",\"op\":\"store\",\"i\":-1}", "{\"k\":\"live\",\"s\":\"nonsense{\"}", "{\"k\":\"learn\",\"id\":\"slot77\",\"on\":true}", "{\"k\":\"presetLoad\",\"path\":\"\"}" }) msg (p, j);
        CHECK (std::isfinite (val (p, "lpf")), "sixteen damaged messages");
        for (int i = 0; i < 200; ++i) { juce::MemoryBlock mb = state; for (int k = 0; k < 12; ++k) mb[(size_t) r.nextInt ((int) mb.getSize())] = (char) r.nextInt (256); if (i % 3 == 0) mb.setSize ((size_t) r.nextInt ((int) state.getSize())); p.setStateInformation (mb.getData(), (int) mb.getSize()); }
        CHECK (true, "two hundred damaged projects");
        p.setStateInformation (state.getData(), (int) state.getSize());

        // twelve seconds of a player who never stops: one thread plays, the other changes everything
        std::atomic<bool> stop { false }; std::atomic<int> blocks { 0 }; std::atomic<int> notNumbers { 0 }; std::atomic<float> top { 0 }, worst { 0 };
        std::thread audio ([&] { juce::Random q (11); juce::AudioBuffer<float> b (2, 128); while (! stop) { juce::MidiBuffer m; if (q.nextInt (20) == 0) m.addEvent (juce::MidiMessage::noteOn (1, 30 + q.nextInt (60), 0.9f), 3); if (q.nextInt (20) == 0) m.addEvent (juce::MidiMessage::noteOff (1, 30 + q.nextInt (60)), 9);
            if (q.nextInt (6) == 0) m.addEvent (juce::MidiMessage::controllerEvent (1, q.nextInt (128), q.nextInt (128)), 20); if (q.nextInt (300) == 0) m.addEvent (juce::MidiMessage::programChange (1, q.nextInt (8)), 0);
            const auto t0 = juce::Time::getMillisecondCounterHiRes(); { const juce::ScopedLock sl (p.getCallbackLock()); if (! p.isSuspended()) p.processBlock (b, m); } worst = juce::jmax (worst.load(), (float) (juce::Time::getMillisecondCounterHiRes() - t0));
            for (int c = 0; c < 2; ++c) for (int i = 0; i < 128; ++i) if (! std::isfinite (b.getSample (c, i))) ++notNumbers; top = juce::jmax (top.load(), b.getMagnitude (0, 128)); ++blocks; } });
        const auto end = juce::Time::getMillisecondCounter() + 12000; int changes = 0;
        while (juce::Time::getMillisecondCounter() < end)
        {
            switch (r.nextInt (7)) { case 0: msg (p, "{\"k\":\"seed\",\"n\":" + juce::String (r.nextInt (200)) + "}"); break; case 1: msg (p, "{\"k\":\"recipe\",\"i\":" + juce::String (r.nextInt (12)) + "}"); break; case 2: msg (p, "{\"k\":\"slot\",\"op\":\"" + juce::String (r.nextBool() ? "store" : "recall") + "\",\"i\":" + juce::String (r.nextInt (8)) + "}"); break;
                case 3: { juce::MemoryBlock mb; p.getStateInformation (mb); if (r.nextInt (4) == 0) p.setStateInformation (mb.getData(), (int) mb.getSize()); break; } case 4: dirty (p, r); break; case 5: if (r.nextInt (6) == 0) msg (p, "{\"k\":\"panic\"}"); break; default: msg (p, "{\"k\":\"wildcard\"}"); }
            ++changes; pump (4);
        }
        stop = true; audio.join();
        CHECK (notNumbers == 0 && blocks > 500, "12 s, " + juce::String (changes) + " changes of patch while playing " + juce::String (blocks.load()) + " blocks: no bad sample, peak " + juce::String (top.load(), 2) + ", slowest block " + juce::String (worst.load(), 2) + " ms, " + juce::String (p.rescues.load()) + " rescues");

        // a sample that is not a number, put in on purpose
        p.engine.poisonForTest();
        juce::AudioBuffer<float> b (2, 128); bool clean = true; const auto play = [&] { juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (1, 50, 0.9f), 0); float pk = 0; for (int i = 0; i < 100; ++i) { const juce::ScopedLock sl (p.getCallbackLock()); if (! p.isSuspended()) p.processBlock (b, m); m.clear(); for (int k = 0; k < 128; ++k) clean = clean && std::isfinite (b.getSample (0, k)); pk = juce::jmax (pk, b.getMagnitude (0, 128)); } return pk; };
        msg (p, "{\"k\":\"seed\",\"n\":0}"); msg (p, "{\"k\":\"p\",\"id\":\"dlmix\",\"v\":0.5}"); const int before = p.rescues; for (int k = 0; k < 10; ++k) play();   /* 2.7 s: the echo reads it back only after its own delay */ pump (200); const float after = play(); CHECK (clean && after > 0.01f && p.rescues == before + 1, "a NaN in the echo never gets out, and the next note sounds, peak " + juce::String (after, 3) + (clean ? ", clean" : ", NOT CLEAN") + ", rescues " + juce::String (p.rescues - before));
    }
    if (had) file.replaceWithText (was, false, false, "\r\n"); else file.deleteFile();
    std::printf (fails ? "\n%d of %d FAILED\n" : "\nALL CLEAR (%d checks)\n", fails ? fails : checks, checks);
    return fails ? 1 : 0;
}
