/*  BLACK RIDER (the original) - the wrapper, without a DAW: what a host is
    offered, that nothing of the last sound survives a change of patch, PANIC,
    and the rescue from a bad sample. Live's fuller gate is live_host.cpp. */
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "bwfx_juce.h"
#include <set>
#define NOMINMAX
#include <windows.h>
static int checks = 0, fails = 0;
static void CHECK (bool ok, const juce::String& what) { ++checks; if (! ok) ++fails; std::printf ("  %s  %s\n", ok ? "ok  " : "FAIL", what.toRawUTF8()); }
static void msg (BlackRiderAudioProcessor& p, const juce::String& j) { p.handleUiMessage (juce::JSON::parse (j)); }
static float val (BlackRiderAudioProcessor& p, const juce::String& id) { return p.apvts.getRawParameterValue (id)->load(); }
static void pump (int ms)
{
    const auto end = juce::Time::getMillisecondCounter() + (juce::uint32) ms; MSG m;
    while (juce::Time::getMillisecondCounter() < end) { while (PeekMessageW (&m, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage (&m); DispatchMessageW (&m); } Sleep (1); }
}
static juce::String diff (BlackRiderAudioProcessor& a, BlackRiderAudioProcessor& b)
{
    juce::StringArray d;
    for (int i = 0; i < bk::numParams(); ++i)
    {
        const juce::String id (bk::paramSpec (i).id);
        if (id == "os" || id == "volume" || id == "seed") continue;      // the machine's, not the patch's
        if (std::abs (val (a, id) - val (b, id)) > 1e-4f) d.add (id);
    }
    for (int i = 0; i < 5; ++i) if (std::abs (val (a, bwfx_juce::macroParamId (i)) - val (b, bwfx_juce::macroParamId (i))) > 1e-4f) { d.add ("macros"); break; }
    if (a.bwfxRack.toJson() != b.bwfxRack.toJson()) d.add ("THE EFFECTS RACK");
    return d.joinIntoString (", ");
}
int main()
{
    juce::ScopedJuceInitialiser_GUI gui; juce::Random r (7);
    auto pa = std::make_unique<BlackRiderAudioProcessor>(), pb = std::make_unique<BlackRiderAudioProcessor>(); auto& a = *pa; auto& b = *pb;
    a.setPlayConfigDetails (0, 2, 48000, 128); a.prepareToPlay (48000, 128); b.prepareToPlay (48000, 128);

    int offered = 0; juce::StringArray first; std::set<juce::String> names, seen;
    for (auto* q : a.getParameters()) if (q->isAutomatable()) { ++offered; names.insert (q->getName (40)); if (first.size() < 8) first.add (q->getName (40)); }
    CHECK (offered + 1 <= 64, "a host is offered " + juce::String (offered) + " + Bypass (Ableton Live's limit is 64)");
    CHECK (first[0] == "LPF CUTOFF" && first[7] == "VOLUME", "first bank: " + first.joinIntoString (", "));
    CHECK (a.getParameters().size() == bk::numParams() + 5, "and every parameter still exists, " + juce::String (a.getParameters().size()));
    for (const char* n : { "EG2 DECAY", "DRIVE", "LPF CUTOFF", "HPF CUTOFF", "SPRING MIX", "DELAY MIX", "CHORUS MIX", "LPF PEAK", "HPF PEAK" })
        if (! names.count (n)) { CHECK (false, juce::String (n) + " is automated in real projects and is not offered"); }

    const auto dirty = [&]
    {
        for (int i = 0; i < bk::numParams(); ++i) a.apvts.getParameter (bk::paramSpec (i).id)->setValueNotifyingHost (r.nextFloat());
        for (int i = 0; i < 5; ++i) a.apvts.getParameter (bwfx_juce::macroParamId (i))->setValueNotifyingHost (0.7f);
        a.bwfxRack.setEnabled (3, true); a.bwfxRack.setCharArmed (4, true);
    };
    juce::StringArray left;
    for (int s = 0; s < 200; ++s) { dirty(); const auto m = "{\"k\":\"seed\",\"n\":" + juce::String (s) + "}"; msg (a, m); msg (b, m); left.addIfNotAlreadyThere (diff (a, b)); }
    CHECK (left.joinIntoString ("").isEmpty(), "200 seeds leave nothing of the last sound " + left.joinIntoString (" | "));
    left.clear();
    for (int i = 0; i < bk::NUM_RECIPES; ++i) { dirty(); const auto m = "{\"k\":\"recipe\",\"i\":" + juce::String (i) + "}"; msg (a, m); msg (b, m); left.addIfNotAlreadyThere (diff (a, b)); }
    CHECK (left.joinIntoString ("").isEmpty(), "12 signature patches likewise " + left.joinIntoString (" | "));
    {
        const auto t = juce::File::createTempFile (".json"); t.replaceWithText ("{\"app\":\"blackrider\",\"params\":{\"lpf\":0.4},\"macros\":[0.25]}");
        auto* o = new juce::DynamicObject(); o->setProperty ("k", "presetLoad"); o->setProperty ("path", t.getFullPathName()); const juce::var load (o);
        dirty(); a.handleUiMessage (load); b.handleUiMessage (load); t.deleteFile();
        CHECK (diff (a, b).isEmpty() && std::abs (val (a, "lpf") - 0.4f) < 1e-4f, "a file that names one parameter likewise " + diff (a, b));
        CHECK (std::abs (val (a, bwfx_juce::macroParamId (0)) - 0.25f) < 1e-3f, "a patch brings its own macros");
    }
    const auto ctl = [&] (int cc, int v) { juce::AudioBuffer<float> x (2, 128); juce::MidiBuffer m; m.addEvent (juce::MidiMessage::controllerEvent (1, cc, v), 0); a.processBlock (x, m); return a.engine.uiWheel(); };
    CHECK (ctl (1, 2) == 0.0f, "a wheel that rests at 2 of 127 counts as home"); CHECK (ctl (1, 64) > 0.4f, "a wheel that is up counts");
    msg (a, "{\"k\":\"panic\"}"); { juce::AudioBuffer<float> x (2, 128); juce::MidiBuffer m; a.processBlock (x, m); } CHECK (a.engine.uiWheel() == 0.0f, "PANIC brings the wheel home");
    ctl (74, 127); CHECK (val (a, "lpf") > 0.99f, "CC 74 still moves the cutoff at once");

    msg (a, "{\"k\":\"seed\",\"n\":0}"); msg (a, "{\"k\":\"p\",\"id\":\"dlmix\",\"v\":0.5}"); a.engine.poisonForTest(); bool clean = true;
    const auto play = [&] { juce::AudioBuffer<float> x (2, 128); juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (1, 50, 0.9f), 0); float pk = 0;
        for (int i = 0; i < 100; ++i) { if (! a.isSuspended()) a.processBlock (x, m); m.clear(); for (int k = 0; k < 128; ++k) clean = clean && std::isfinite (x.getSample (0, k)); pk = juce::jmax (pk, x.getMagnitude (0, 128)); } return pk; };
    play(); pump (400); const float after = play();
    CHECK (clean && after > 0.01f && a.rescues == 1, "a NaN in the echo never gets out, and the next note sounds, peak " + juce::String (after, 3));
    std::printf (fails ? "\n%d of %d FAILED\n" : "\nALL CLEAR (%d checks)\n", fails ? fails : checks, checks); return fails ? 1 : 0;
}
