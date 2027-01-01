/*  anvst3 [path of Angst.vst3] - the built plug-in in a real VST3 host (JUCE's hosting code, one process, no window, no
    audio device).  The MIDI map is put into a project the way a host keeps it; then controllers are sent as MIDI on
    channel 1 and on channel 16, and the host's own parameters must move.   anvst3 break  sends the wrong number.     */
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <map>
static int checks = 0, fails = 0;
static void CHECK (bool ok, const juce::String& what) { ++checks; if (! ok) { ++fails; std::printf ("  FAIL  %s\n", what.toRawUTF8()); } }
using Plug = juce::AudioPluginInstance;

static void pump (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }
static float play (Plug& p, int blocks, std::vector<juce::MidiMessage> first = {})
{
    juce::AudioBuffer<float> b (juce::jmax (2, p.getTotalNumOutputChannels()), 512); float pk = 0;
    for (int i = 0; i < blocks; ++i) { juce::MidiBuffer m; if (i == 0) for (auto& e : first) m.addEvent (e, 0); b.clear(); p.processBlock (b, m); pk = juce::jmax (pk, b.getMagnitude (0, 512)); }
    return pk;
}
static juce::AudioProcessorParameter* par (Plug& p, const juce::String& name) { for (auto* q : p.getParameters()) if (q->getName (64) == name) return q; return nullptr; }

/*  A hosted VST3's state is XML round the plug-in's own bytes.  Take them out, set the map, put them back.           */
static bool ownState (Plug& p, juce::MemoryBlock& whole, std::unique_ptr<juce::XmlElement>& outer, std::unique_ptr<juce::XmlElement>& inner)
{
    whole.reset(); p.getStateInformation (whole); outer = juce::AudioProcessor::getXmlFromBinary (whole.getData(), (int) whole.getSize()); if (outer == nullptr) return false;
    auto* c = outer->getChildByName ("IComponent"); if (c == nullptr) return false;
    juce::MemoryBlock own; if (! own.fromBase64Encoding (c->getAllSubText())) return false; inner = juce::AudioProcessor::getXmlFromBinary (own.getData(), (int) own.getSize()); return inner != nullptr;
}
static bool withMap (Plug& p, const juce::String& map)
{
    juce::MemoryBlock w; std::unique_ptr<juce::XmlElement> o, i; if (! ownState (p, w, o, i)) return false;
    i->setAttribute ("ccmap", map); juce::MemoryBlock own; juce::AudioProcessor::copyXmlToBinary (*i, own); auto* c = o->getChildByName ("IComponent"); c->deleteAllChildElements(); c->addTextElement (own.toBase64Encoding());
    juce::MemoryBlock w2; juce::AudioProcessor::copyXmlToBinary (*o, w2); p.setStateInformation (w2.getData(), (int) w2.getSize()); pump (120); play (p, 20); pump (60); return true;
}
static juce::String mapOf (Plug& p) { juce::MemoryBlock w; std::unique_ptr<juce::XmlElement> o, i; return ownState (p, w, o, i) ? i->getStringAttribute ("ccmap") : juce::String ("no state"); }

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui; const bool wrong = argc > 1 && juce::String (argv[argc - 1]) == "break";
    const juce::String path = argc > 1 && juce::String (argv[1]) != "break" ? argv[1] : "C:/Users/peter/b/_build/Angst/plugin/Angst_artefacts/Release/VST3/Angst.vst3";
    const auto tmp = juce::File::getSpecialLocation (juce::File::tempDirectory).getNonexistentChildFile ("angst-vst3", ""); tmp.createDirectory(); _putenv_s ("ANGST_USER_DIR", tmp.getFullPathName().toRawUTF8());   // never the player's own folders
    {
    juce::VST3PluginFormat f; juce::OwnedArray<juce::PluginDescription> found; f.findAllTypesForFile (found, path); if (found.isEmpty()) { std::printf ("the host finds no plug-in in %s\n", path.toRawUTF8()); return 2; }
    std::printf ("%s %s, %s, instrument: %s\n", found[0]->name.toRawUTF8(), found[0]->version.toRawUTF8(), found[0]->category.toRawUTF8(), found[0]->isInstrument ? "yes" : "no"); CHECK (found[0]->isInstrument && found[0]->name == "Angst", "it is not the instrument Angst");
    auto make = [&] { juce::String err; auto fmt = std::make_unique<juce::VST3PluginFormat>(); auto p = fmt->createInstanceFromDescription (*found[0], 48000.0, 512, err); if (p == nullptr) std::printf ("%s\n", err.toRawUTF8()); else { p->enableAllBuses(); p->prepareToPlay (48000.0, 512); } return p; };
    auto p = make(); if (p == nullptr) return 2;
    int offered = 0; for (auto* q : p->getParameters()) if (q->isAutomatable() && ! q->getName (64).startsWith ("MIDI CC")) ++offered;
    std::printf ("parameters the host may automate: %d\n", offered); CHECK (offered == 47, "the host may automate " + juce::String (offered));

    //  a value typed in the host's own list
    { int bad = 0; for (auto* q : p->getParameters()) { if (! q->isAutomatable() || q->getName (64).startsWith ("MIDI CC") || q->getName (64) == "Bypass") continue; for (float v : { 0.f, .2f, .5f, .8f, 1.f }) { const auto t = q->getText (v, 64), b = q->getText (q->getValueForText (t), 64); if (b != t) { CHECK (false, q->getName (64) + " \"" + t + "\" is read as " + b); ++bad; break; } } }
      const float half = par (*p, "BWFX MACRO 1")->getValueForText ("50 %"), hz = par (*p, "CUTOFF")->getValueForText ("3.64 kHz"); std::printf ("typed in the host: %d of %d do not read their own text; \"50 %%\" on a macro gives %.2f, \"3.64 kHz\" gives %s\n", bad, offered, half, par (*p, "CUTOFF")->getText (hz, 64).toRawUTF8()); CHECK (std::abs (half - .5f) < 1e-4f && par (*p, "CUTOFF")->getText (hz, 64) == "3.64 kHz", "typed values are misread"); }
    CHECK (play (*p, 20) == 0.f, "it sounds before a note"); CHECK (play (*p, 40, { juce::MidiMessage::noteOn (1, 33, 0.8f) }) > 0.1f, "a note does not sound"); play (*p, 200, { juce::MidiMessage::noteOff (1, 33) });

    struct T { int cc; const char* id; const char* name; }; const T L[] = { { 74, "cutoff", "CUTOFF" }, { 71, "res", "RESONANCE" }, { 20, "hit", "HIT" }, { 21, "drive_kind", nullptr }, { 22, "attack", "ATTACK" }, { 23, "bwfx_macro2", "BWFX MACRO 2" }, { 119, "volume", "VOLUME" } };
    juce::String map; for (auto& t : L) map << (map.isEmpty() ? "" : ",") << t.cc << "=" << t.id;
    CHECK (withMap (*p, map), "the project could not be opened up"); const auto kept = mapOf (*p); CHECK (juce::StringArray::fromTokens (kept, ",", "").size() == (int) std::size (L), "the map in the project: " + kept);
    for (int ch : { 1, 16 }) for (auto& t : L)
    {
        auto* q = t.name ? par (*p, t.name) : nullptr; if (q == nullptr) for (auto* z : p->getParameters()) if (t.name == nullptr && (z->getName (64) == "DRIVE KIND")) q = z;
        if (q == nullptr) { CHECK (false, juce::String ("the host has no ") + (t.name ? t.name : t.id)); continue; }
        juce::String line; line << "  channel " << ch << ", CC " << t.cc << " -> " << q->getName (64) << ":";
        for (int v : { 0, 64, 127, 0 }) { play (*p, 4, { juce::MidiMessage::controllerEvent (ch, t.cc + (wrong ? 1 : 0), v) }); pump (60); const float got = q->getValue(), want = (float) v / 127.f; line << "  " << v << " = " << q->getCurrentValueAsText(); CHECK (v == 64 ? std::abs (got - want) < (t.name && juce::String (t.id) != "attack" ? 0.01f : 0.6f) : std::abs (got - want) < 1e-4f, juce::String (t.id) + " on channel " + juce::String (ch) + " at " + juce::String (v) + " stands at " + juce::String (got)); }
        std::printf ("%s\n", line.toRawUTF8());
    }
    play (*p, 20, { juce::MidiMessage::noteOn (1, 33, 0.8f) });   /* a knob turned in silence arrives during the next note, in about 50 ms */ play (*p, 300, { juce::MidiMessage::noteOff (1, 33) }); { const float left = play (*p, 20, { juce::MidiMessage::noteOn (1, 33, 0.8f) }); CHECK (left < 1e-5f, "VOLUME at its lowest place is not silent: " + juce::String (left, 8) + " at " + par (*p, "VOLUME")->getCurrentValueAsText()); } play (*p, 200, { juce::MidiMessage::noteOff (1, 33), juce::MidiMessage::controllerEvent (1, 119, 127) });
    //  the sound follows: the same note with the filter shut and open
    auto bright = [&] (int v) { play (*p, 200); play (*p, 4, { juce::MidiMessage::controllerEvent (1, 74, v) }); juce::AudioBuffer<float> b (juce::jmax (2, p->getTotalNumOutputChannels()), 512); double hi = 0, all = 0; float was = 0; for (int i = 0; i < 40; ++i) { juce::MidiBuffer m; if (i == 0) m.addEvent (juce::MidiMessage::noteOn (1, 33, 0.8f), 0); b.clear(); p->processBlock (b, m); for (int k = 0; k < 512; ++k) { const float x = b.getSample (0, k); hi += (x - was) * (x - was); all += x * x; was = x; } } play (*p, 4, { juce::MidiMessage::noteOff (1, 33) }); return hi / juce::jmax (1e-9, all); };
    const double shut = bright (0), open = bright (127); std::printf ("  brightness with CUTOFF by controller at 0 and at 127: %.4f and %.4f\n", shut, open); CHECK (open > shut * 1.5, "the sound does not follow the controller");
    //  the pedal and the wheel go on working beside it
    play (*p, 200, { juce::MidiMessage::controllerEvent (1, 119, 127) }); play (*p, 4, { juce::MidiMessage::controllerEvent (1, 64, 127), juce::MidiMessage::noteOn (1, 33, 0.8f) }); play (*p, 4, { juce::MidiMessage::noteOff (1, 33) }); CHECK (play (*p, 60) > 0.02f, "the pedal does not hold"); play (*p, 4, { juce::MidiMessage::controllerEvent (1, 64, 0) });
    //  the project saved and opened in another instance; both at once
    play (*p, 2, { juce::MidiMessage::controllerEvent (1, 71, 100) }); pump (60); juce::MemoryBlock pr; p->getStateInformation (pr); auto q = make(); q->setStateInformation (pr.getData(), (int) pr.getSize()); pump (120); play (*q, 20); pump (60);
    CHECK (mapOf (*q) == kept, "the project lost the map: " + mapOf (*q)); CHECK (std::abs (par (*q, "RESONANCE")->getValue() - 100.f / 127.f) < 1e-3f, "the project lost what the controller set");
    play (*q, 4, { juce::MidiMessage::controllerEvent (16, 74, 127) }); pump (60); CHECK (par (*q, "CUTOFF")->getValue() == 1.f, "opened again, the controller moves nothing"); play (*p, 4, { juce::MidiMessage::controllerEvent (1, 74, 0) }); pump (60); CHECK (par (*p, "CUTOFF")->getValue() == 0.f && par (*q, "CUTOFF")->getValue() == 1.f, "two instances share a map");
    std::printf ("  saved and opened in a second instance: map %s\n", mapOf (*q).toRawUTF8()); q->releaseResources(); p->releaseResources(); q.reset(); p.reset(); pump (50);
    }
    tmp.deleteRecursively(); std::printf ("\n%d checks, %d failed - %s\n", checks, fails, fails ? "FAILURES" : "ALL CLEAR"); return fails ? 1 : 0;
}
