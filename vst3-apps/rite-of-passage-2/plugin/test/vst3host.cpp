// RITE OF PASSAGE 2 — the INSTALLED .vst3 in a real VST3 host (the file a DAW opens), with a play head that loops
// bars 5 to 9 in 3/4 the way Tidespor's does (loop points, time signature, last bar start). Proves the loop crosses
// the VST3 boundary: the plugin's saved state names the transition it took.
//
//   rite2vst3 "<path to Rite of Passage 2.vst3>"

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_events/juce_events.h>
#include <functional>

static int failures = 0, checks = 0;
#define CHECK(cond, ...) do { ++checks; if (!(cond)) { ++failures; \
    std::printf ("FAIL @%d: ", __LINE__); std::printf (__VA_ARGS__); std::printf ("\n"); } } while (0)

struct Head : juce::AudioPlayHead
{
    double ppq = 13.0;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p;
        p.setBpm (120.0); p.setPpqPosition (ppq); p.setIsPlaying (true);
        p.setTimeSignature (TimeSignature { 3, 4 });
        p.setPpqPositionOfLastBarStart (12.0);
        p.setLoopPoints (LoopPoints { 12.0, 24.0 }); p.setIsLooping (true);
        return p;
    }
};

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc < 2) { std::printf ("usage: rite2vst3 <bundle>\n"); return 2; }
    juce::AudioPluginFormatManager fm;
    juce::addDefaultFormatsToManager (fm);
    juce::OwnedArray<juce::PluginDescription> found;
    juce::VST3PluginFormat vst3;
    vst3.findAllTypesForFile (found, juce::String::fromUTF8 (argv[1]));
    CHECK (found.size() == 1, "one plugin in the bundle (%d)", found.size());
    if (found.isEmpty()) return 1;
    CHECK (found[0]->name == "Rite of Passage 2", "named Rite of Passage 2 (%s)", found[0]->name.toRawUTF8());

    juce::String err;
    auto inst = fm.createPluginInstance (*found[0], 48000.0, 512, err);
    CHECK (inst != nullptr, "it loads (%s)", err.toRawUTF8());
    if (! inst) return 1;
    Head h;
    inst->setPlayHead (&h);
    inst->prepareToPlay (48000.0, 512);
    juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m;
    for (int k = 0; k < 4; ++k)
    {
        for (int i = 0; i < 512; ++i) { b.setSample (0, i, 0.2f); b.setSample (1, i, 0.2f); }
        inst->processBlock (b, m);
        h.ppq += 512 * 2.0 / 48000.0;
    }
    juce::MemoryBlock mb; inst->getStateInformation (mb);
    // a hosted VST3's state comes back wrapped: a small header ("VC2!" and a size), then an envelope
    // (VST3PluginState, the component's own bytes in base64), and in that the plugin's own XML. Peeled layer by layer.
    std::function<juce::String (const juce::MemoryBlock&, int)> peel = [&] (const juce::MemoryBlock& blk, int depth) -> juce::String
    {
        const char* p0 = (const char*) blk.getData(); size_t at = 0;
        while (at < blk.getSize() && p0[at] != '<') ++at;
        const auto text = juce::String::fromUTF8 (p0 + at, (int) (blk.getSize() - at)).upToLastOccurrenceOf (">", true, false);
        if (depth < 3)
            if (auto env = juce::parseXML (text))
                if (env->hasTagName ("VST3PluginState"))
                    if (auto* comp = env->getChildByName ("IComponent"))
                    {
                        juce::MemoryBlock inner; inner.fromBase64Encoding (comp->getAllSubText().trim());
                        return peel (inner, depth + 1);
                    }
        return text;
    };
    const auto raw = peel (mb, 0);
    const auto xml = juce::parseXML (raw);
    if (! xml) std::printf ("state: %s\n", raw.substring (0, 200).toRawUTF8());
    const auto* t = xml ? xml->getChildByName ("TRANSITION") : nullptr;
    CHECK (t != nullptr, "the state names a transition");
    if (t)
    {
        CHECK (t->getDoubleAttribute ("start") == 12.0 && t->getDoubleAttribute ("end") == 24.0, "the host's loop, 12 to 24 (%s)", t->toString().toRawUTF8());
        CHECK (t->getIntAttribute ("num") == 3 && t->getIntAttribute ("den") == 4, "in 3/4");
        CHECK (std::abs (t->getDoubleAttribute ("barPhase")) < 1e-9, "bar lines on 0, 3, 6 ... (so 12 is bar 5)");
    }
    // nothing switched on: the sound passes untouched
    bool same = true; for (int i = 0; i < 512; ++i) same = same && b.getSample (0, i) == 0.2f;
    CHECK (same, "with no effect on, the sound passes untouched");
    inst->releaseResources();
    inst.reset();
    std::printf ("%d checks, %d failed\n%s\n", checks, failures, failures ? "FAILURES" : "ALL CLEAR");
    return failures ? 1 : 0;
}
