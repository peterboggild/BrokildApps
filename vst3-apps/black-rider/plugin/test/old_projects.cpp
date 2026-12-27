/*  Two builds of a VST3 and the states of real projects: does the new build
    open each one with the same settings and the same sound?
        bkold <old.vst3> <new.vst3> <folder of *.bin, the raw component states> */
#include <JuceHeader.h>
#include <map>
using P = std::unique_ptr<juce::AudioPluginInstance>;
static P open (juce::VST3PluginFormat& f, const juce::String& path)
{
    juce::OwnedArray<juce::PluginDescription> d; f.findAllTypesForFile (d, path); if (d.isEmpty()) return {};
    juce::String e; auto p = f.createInstanceFromDescription (*d[0], 48000, 256, e); if (p != nullptr) std::printf ("%s  uid %x  %s\n", path.toRawUTF8(), d[0]->uniqueId, e.toRawUTF8()); return p;
}
using M = std::map<juce::String, std::pair<juce::String, float>>;
static M values (juce::AudioPluginInstance& p)
{
    M m; for (auto* q0 : p.getParameters()) if (auto* q = dynamic_cast<juce::HostedAudioProcessorParameter*> (q0)) m[q->getParameterID()] = { q->getName (60), q->getValue() }; return m;
}
static std::vector<float> sound (juce::AudioPluginInstance& p)
{
    std::vector<float> v; juce::AudioBuffer<float> b (2, 256); juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (1, 45, 0.8f), 0);
    for (int i = 0; i < 375; ++i) { if (i == 280) m.addEvent (juce::MidiMessage::noteOff (1, 45), 0); b.clear(); p.processBlock (b, m); m.clear(); v.insert (v.end(), b.getReadPointer (0), b.getReadPointer (0) + 256); }
    return v;
}
int main (int argc, char** argv)
{
    if (argc < 4) return 2; juce::ScopedJuceInitialiser_GUI gui; juce::VST3PluginFormat f; int bad = 0, n = 0;
    for (const auto& file : juce::File (argv[3]).findChildFiles (juce::File::findFiles, false, "*.bin"))
    {
        P one = open (f, argv[1]), two = open (f, argv[2]); if (one == nullptr || two == nullptr) { std::printf ("cannot open a build\n"); return 1; }
        juce::MemoryBlock raw, st; file.loadFileAsData (raw); juce::XmlElement x ("VST3PluginState"); x.createNewChildElement ("IComponent")->addTextElement (raw.toBase64Encoding());
        juce::AudioProcessor::copyXmlToBinary (x, st);
        std::vector<float> s[2]; M m[2]; int k = 0;
        for (auto* p : { one.get(), two.get() }) { p->enableAllBuses(); p->prepareToPlay (48000, 256); p->setStateInformation (st.getData(), (int) st.getSize()); m[k] = values (*p); s[k] = sound (*p); ++k; }
        int gone = 0, moved = 0; for (auto& kv : m[0]) { auto it = m[1].find (kv.first); if (it == m[1].end()) ++gone; else if (std::abs (it->second.second - kv.second.second) > 1e-6f || it->second.first != kv.second.first) { ++moved; std::printf ("   %s %f -> %f\n", kv.second.first.toRawUTF8(), kv.second.second, it->second.second); } }
        double e = 0, d = 0; for (size_t i = 0; i < s[0].size(); ++i) { e += s[0][i] * s[0][i]; d += (s[0][i] - s[1][i]) * (s[0][i] - s[1][i]); }
        const bool ok = gone == 0 && moved == 0 && d <= e * 1e-8; if (! ok) ++bad; ++n;
        std::printf ("%s  %s: %d parameters, %d gone, %d changed; sound rms %.4f, difference %.1f dB\n", ok ? "ok  " : "FAIL", file.getFileName().toRawUTF8(), (int) m[0].size(), gone, moved, std::sqrt (e / s[0].size()), 10 * std::log10 ((d + 1e-30) / (e + 1e-30)));
    }
    std::printf (bad ? "%d of %d FAILED\n" : "ALL CLEAR (%d states)\n", bad ? bad : n, n); return bad || n == 0;
}
