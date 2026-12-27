/*  BLACK RIDER (the original) - does anything of the last sound survive a
    change of patch?  Prints, does not judge: see BUGLIST.md. */
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "bwfx_juce.h"
static void msg (BlackRiderAudioProcessor& p, const juce::String& j) { p.handleUiMessage (juce::JSON::parse (j)); }
static juce::String diff (BlackRiderAudioProcessor& a, BlackRiderAudioProcessor& b)
{
    juce::StringArray d; const auto v = [] (BlackRiderAudioProcessor& p, const char* id) { return p.apvts.getRawParameterValue (id)->load(); };
    for (int i = 0; i < bk::numParams(); ++i) if (std::abs (v (a, bk::paramSpec (i).id) - v (b, bk::paramSpec (i).id)) > 1e-4f) d.add (bk::paramSpec (i).id);
    for (int i = 0; i < 5; ++i) if (std::abs (v (a, bwfx_juce::macroParamId (i)) - v (b, bwfx_juce::macroParamId (i))) > 1e-4f) { d.add ("macros"); break; }
    if (a.bwfxRack.toJson() != b.bwfxRack.toJson()) d.add ("THE EFFECTS RACK");
    return d.isEmpty() ? "nothing" : d.joinIntoString (", ");
}
int main()
{
    juce::ScopedJuceInitialiser_GUI gui; auto pa = std::make_unique<BlackRiderAudioProcessor>(), pb = std::make_unique<BlackRiderAudioProcessor>(); auto& a = *pa; auto& b = *pb; juce::Random r (7);   // too big for the stack
    const auto dirty = [&] { for (int i = 0; i < bk::numParams(); ++i) a.apvts.getParameter (bk::paramSpec (i).id)->setValueNotifyingHost (r.nextFloat());
        for (int i = 0; i < 5; ++i) a.apvts.getParameter (bwfx_juce::macroParamId (i))->setValueNotifyingHost (0.7f); a.bwfxRack.setEnabled (3, true); a.bwfxRack.setCharArmed (4, true); };
    juce::StringArray seen; for (int s = 0; s < 200; ++s) { dirty(); const auto m = "{\"k\":\"seed\",\"n\":" + juce::String (s) + "}"; msg (a, m); msg (b, m); seen.addIfNotAlreadyThere (diff (a, b)); }
    std::printf ("seeds:             %s\n", seen.joinIntoString (" | ").toRawUTF8());
    dirty(); msg (a, "{\"k\":\"recipe\",\"i\":1}"); msg (b, "{\"k\":\"recipe\",\"i\":1}"); std::printf ("signature patches: %s\n", diff (a, b).toRawUTF8());
    const auto t = juce::File::createTempFile (".json"); t.replaceWithText ("{\"app\":\"blackrider\",\"params\":{\"lpf\":0.4}}"); auto* o = new juce::DynamicObject(); o->setProperty ("k", "presetLoad"); o->setProperty ("path", t.getFullPathName());
    const juce::var load (o); dirty(); a.handleUiMessage (load); b.handleUiMessage (load); std::printf ("a file that names one parameter: %s\n", diff (a, b).toRawUTF8()); t.deleteFile(); return 0;
}
