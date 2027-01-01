/*  pdvst3 [path of Pocket Dimension.vst3] - the built plug-in in a real VST3 host (JUCE's hosting code, one process, no
    window, no audio device).  The MIDI map is put into a project the way a host keeps it; then controllers are sent as MIDI
    on channel 1 and on channel 16, and the host's own parameters must move.   pdvst3 break  sends the wrong number.     */
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <map>
#include "../../Source/Params.h"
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
//  by the number the VST3 format makes of a parameter's own id, since several controls share a name
static juce::AudioProcessorParameter* par (Plug& p, const juce::String& id)
{
    const auto want = juce::String ((juce::uint32) (id.hashCode() & 0x7fffffff));
    for (auto* q : p.getParameters()) if (auto* h = dynamic_cast<juce::AudioPluginInstance::HostedParameter*> (q)) if (h->getParameterID() == want) return q;
    return nullptr;
}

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
    const juce::String path = argc > 1 && juce::String (argv[1]) != "break" ? argv[1] : "C:/Users/peter/b/_build/PocketDimension/midi/PocketDimension_artefacts/Release/VST3/Pocket Dimension.vst3";
    const auto tmp = juce::File::getSpecialLocation (juce::File::tempDirectory).getNonexistentChildFile ("pocket-vst3", ""); tmp.createDirectory(); _putenv_s ("POCKET_USER_DIR", tmp.getFullPathName().toRawUTF8());   // never the player's own folders
    {
    juce::VST3PluginFormat f; juce::OwnedArray<juce::PluginDescription> found; f.findAllTypesForFile (found, path); if (found.isEmpty()) { std::printf ("the host finds no plug-in in %s\n", path.toRawUTF8()); return 2; }
    std::printf ("%s in a VST3 host, instrument: %s\n     %s\n", found[0]->name.toRawUTF8(), found[0]->isInstrument ? "yes" : "no", path.toRawUTF8()); CHECK (found[0]->isInstrument && found[0]->name == "Pocket Dimension", "it is not the instrument Pocket Dimension");
    auto make = [&] { juce::String err; auto fmt = std::make_unique<juce::VST3PluginFormat>(); auto p = fmt->createInstanceFromDescription (*found[0], 48000.0, 512, err); if (p == nullptr) std::printf ("%s\n", err.toRawUTF8()); else { p->enableAllBuses(); p->prepareToPlay (48000.0, 512); } return p; };
    auto p = make(); if (p == nullptr) return 2;
    int offered = 0; for (auto* q : p->getParameters()) if (q->isAutomatable() && ! q->getName (64).startsWith ("MIDI CC")) ++offered;
    std::printf ("     parameters the host may automate: %d\n", offered); CHECK (offered == 57, "the host may automate " + juce::String (offered));
    using M = juce::MidiMessage; CHECK (play (*p, 20) == 0.f, "it sounds before a note"); CHECK (play (*p, 60, { M::noteOn (1, 60, 0.8f) }) > 0.01f, "a note does not sound"); play (*p, 600, { M::noteOff (1, 60) });

    //  every control and the rack's five macros on a controller of its own: more than there are numbers, so in two projects
    std::vector<int> free; for (int c = 0; c < 128; ++c) if (! (c == 0 || c == 1 || c == 6 || c == 32 || c == 38 || c == 64 || (c >= 98 && c <= 101) || c >= 120)) free.push_back (c);
    juce::StringArray all; for (int i = 0; i < pd::NUM_PARAMS; ++i) all.add (pd::specs()[i].id); for (int i = 1; i < 6; ++i) all.add ("bwfx_macro" + juce::String (i));
    int good = 0; juce::StringArray dead;
    for (int from = 0; from < all.size(); from += 70)
    {
        const int to = juce::jmin (from + 70, all.size()); juce::String map; for (int i = from; i < to; ++i) map << (i > from ? "," : "") << free[(size_t) (i - from)] << "=" << all[i];
        CHECK (withMap (*p, map), "the project could not be opened up"); const int kept = juce::StringArray::fromTokens (mapOf (*p), ",", "").size(); CHECK (kept == to - from, "of " + juce::String (to - from) + " numbers the project keeps " + juce::String (kept));
        for (int i = from; i < to; ++i)
        {
            auto* q = par (*p, all[i]); if (q == nullptr) { CHECK (false, "the host has no " + all[i]); continue; } juce::String bad;
            const bool middle = i < pd::NUM_PARAMS && pd::specs()[i].kind != pd::Kind::Choice && (pd::specs()[i].lo == -pd::specs()[i].hi || juce::StringArray { "travel", "throwall", "vlev", "stone", "bsize" }.contains (all[i]));
            for (int ch : { 1, 16 }) for (int v : { 127, 0, 64, 127, 0 })
            {
                play (*p, 3, { M::controllerEvent (ch, free[(size_t) (i - from)] + (wrong ? 1 : 0), v) }); pump (20); const float got = q->getValue(), want = middle && v == 64 ? (all[i] == "bsize" ? 0.4f : 0.5f) : (float) v / 127.f;
                const bool steps = i < pd::NUM_PARAMS && (pd::specs()[i].kind == pd::Kind::Choice || pd::specs()[i].kind == pd::Kind::Int); const float off = v != 64 ? 1e-4f : steps ? 0.51f / juce::jmax (1.f, pd::specs()[i].hi - pd::specs()[i].lo) + 0.005f : middle ? 1e-5f : 2e-3f;
                if (bad.isEmpty() && std::abs (got - want) > off) bad << "controller at " << v << " on channel " << ch << " leaves it at " << got;
            }
            CHECK (bad.isEmpty(), all[i] + ": " + bad); if (bad.isEmpty()) ++good; else dead.add (all[i]);
        }
    }
    std::printf ("     %d of %d controls follow at 0, 64 and 127 on channels 1 and 16%s%s\n", good, all.size(), dead.isEmpty() ? "" : "; not: ", dead.joinIntoString (" ").substring (0, 300).toRawUTF8());

    //  that one now stands with every control at nought: a fresh one for the sound
    p->releaseResources(); p = make();
    //  and it is heard: the same note with the volume down and up
    const juce::String map = "20=volume,21=fcut,22=zip,119=land"; withMap (*p, map); auto loud = [&] (int v) { play (*p, 4, { M::controllerEvent (16, 20, v) }); const float k = play (*p, 60, { M::noteOn (1, 60, 0.8f) }); play (*p, 700, { M::noteOff (1, 60) }); return k; };
    const float quiet = loud (0), full = loud (127); std::printf ("     a note with VOLUME by controller at 0 and at 127: %.5f and %.3f\n", quiet, full); CHECK (full > 0.01f && full > 10 * quiet, "the sound does not follow");
    //  the pedal goes on working beside it
    play (*p, 4, { M::controllerEvent (1, 22, 64) }); auto hold = [&] (int pedal) { play (*p, 4, { M::controllerEvent (1, 64, pedal), M::noteOn (1, 60, 0.8f) }); play (*p, 4, { M::noteOff (1, 60) }); const float k = play (*p, 30); play (*p, 900, { M::controllerEvent (1, 64, 0) }); return k; }; CHECK (hold (127) > 0.001f, "with the pedal down nothing sounds");
    //  saved and opened in another instance; both at once
    play (*p, 2, { M::controllerEvent (1, 21, 100) }); pump (60); const auto kept = mapOf (*p); juce::MemoryBlock pr; p->getStateInformation (pr); auto q = make(); q->setStateInformation (pr.getData(), (int) pr.getSize()); pump (120); play (*q, 20); pump (60);
    CHECK (kept == map && mapOf (*q) == kept, "the project lost the map: " + mapOf (*q)); CHECK (std::abs (par (*q, "fcut")->getValue() - 100.f / 127.f) < 1e-3f, "the project lost what the controller set");
    play (*q, 4, { M::controllerEvent (16, 21, 127) }); pump (60); CHECK (par (*q, "fcut")->getValue() > 0.9999f, "opened again, the controller moves nothing"); play (*p, 4, { M::controllerEvent (1, 21, 0) }); pump (60); CHECK (par (*p, "fcut")->getValue() < 1e-4f && par (*q, "fcut")->getValue() > 0.9999f, "two instances share a map");
    q->releaseResources(); p->releaseResources(); q.reset(); p.reset(); pump (50);
    }
    tmp.deleteRecursively(); std::printf ("\n%d checks, %d failed - %s\n", checks, fails, fails ? "FAILURES" : "ALL CLEAR"); return fails ? 1 : 0;
}
