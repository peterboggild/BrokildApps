//  auhost <Angst.vst3>: the built plug-in in a VST3 host: what the host is offered, and whether a value typed in the host's own list is understood.
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui; if (argc < 2) return 2;
    const auto tmp = juce::File::getSpecialLocation (juce::File::tempDirectory).getNonexistentChildFile ("angst-audit-host", ""); tmp.createDirectory(); _putenv_s ("ANGST_USER_DIR", tmp.getFullPathName().toRawUTF8());
    { juce::VST3PluginFormat f; juce::OwnedArray<juce::PluginDescription> d; f.findAllTypesForFile (d, argv[1]); if (d.isEmpty()) { std::printf ("no plug-in\n"); return 2; }
      juce::String err; auto p = f.createInstanceFromDescription (*d[0], 48000, 512, err); if (! p) { std::printf ("%s\n", err.toRawUTF8()); return 2; }
      p->prepareToPlay (48000, 512); std::printf ("%s %s, latency %d\n", d[0]->name.toRawUTF8(), d[0]->version.toRawUTF8(), p->getLatencySamples());
      int n = 0, bad = 0; for (auto* q : p->getParameters()) { if (! q->isAutomatable() || q->getName (64).startsWith ("MIDI CC")) continue; ++n; juce::String line; line << q->getName (64).paddedRight (' ', 22); double worst = 0; for (float v : { 0.f, .25f, .5f, .75f, 1.f }) { const auto t = q->getText (v, 64); const float back = q->getValueForText (t); const float want = q->getNumSteps() < 1000 ? q->getValueForText (t) : v; worst = juce::jmax (worst, (double) std::abs (back - v)); juce::ignoreUnused (want); line << "  " << t << " -> " << juce::String (back, 2) << " (" << juce::String (v, 2) << ")"; } if (worst > .02) ++bad; std::printf ("%s%s\n", worst > .02 ? "x " : "  ", line.toRawUTF8()); }
      std::printf ("%d offered; %d of them do not read their own text back\n", n, bad); p->releaseResources(); p.reset(); }
    tmp.deleteRecursively(); return 0;
}
