/*  syvst3 - the built Syre.vst3 inside a real VST3 host (JUCE's own hosting code): does a MIDI controller reach the
    plug-in's own MIDI map?  The VST3 format gives a plug-in no controllers as MIDI; the host turns them into parameter
    changes and the plug-in's wrapper turns them back.  The map is put in the way a project does it: by the saved state.

      syvst3 [Syre.vst3] [break]      break: the map is left out; the checks must then fail                              */
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"

static int checks = 0, fails = 0;
static void CHECK (bool ok, const juce::String& what) { ++checks; if (! ok) { ++fails; std::printf ("  FAIL  %s\n", what.toRawUTF8()); } }
static void pump (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }

int main (int argc, char** argv)
{
    juce::String path = "C:/Users/peter/b/_build/Syre/r2/plugin/Syre_artefacts/Release/VST3/Syre.vst3"; bool broken = false;
    for (int i = 1; i < argc; ++i) { if (juce::String (argv[i]) == "break") broken = true; else path = argv[i]; }
    const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getNonexistentChildFile ("syre-vst3", "");
    dir.createDirectory(); _putenv_s ("SYRE_USER_DIR", dir.getFullPathName().toRawUTF8());             // never the player's own folders
    juce::ScopedJuceInitialiser_GUI gui;
    {
    juce::VST3PluginFormat fmt; juce::OwnedArray<juce::PluginDescription> found; fmt.findAllTypesForFile (found, path);
    if (found.isEmpty()) { std::printf ("no plug-in in %s\n", path.toRawUTF8()); return 2; }
    juce::AudioPluginFormatManager fm; juce::addDefaultFormatsToManager (fm); juce::String err;
    auto inst = fm.createPluginInstance (*found[0], 48000.0, 256, err);
    if (inst == nullptr) { std::printf ("not loaded: %s\n", err.toRawUTF8()); return 2; }
    std::printf ("SYRE in a VST3 host%s\n     %s, %s, %s, from %s\n", broken ? " (with a fault put in)" : "", found[0]->name.toRawUTF8(), found[0]->manufacturerName.toRawUTF8(), found[0]->isInstrument ? "an instrument" : "an effect", path.toRawUTF8());
    inst->enableAllBuses(); inst->prepareToPlay (48000.0, 256); pump (300);

    //  the parameters a host is given, by name
    std::map<juce::String, juce::AudioProcessorParameter*> byName; int offered = 0, cc = 0, total = 0;
    for (auto* p : inst->getParameters()) { const auto n = p->getName (64); ++total; if (n.startsWith ("MIDI CC")) { ++cc; continue; } byName[n] = p; if (p->isAutomatable()) ++offered; }
    std::printf ("     %d parameters in all: %d the wrapper's own for controllers, %d of the plug-in's, of which %d offered for automation\n", total, cc, (int) byName.size(), offered);
    CHECK (found[0]->isInstrument && (int) byName.size() == sy::NUM_PARAMS + 6 && offered == 36, "the parameters a host sees: " + juce::String ((int) byName.size()) + ", " + juce::String (offered) + " offered");
    const auto nameOf = [] (int i) { const juce::String id = sy::spec (i).id; return juce::String (sy::spec (i).name) + (id.endsWith ("_amt") ? " LANE" : ""); };
    for (int i = 0; i < sy::NUM_PARAMS; ++i) CHECK (byName.count (nameOf (i)) == 1, "the host is not given " + nameOf (i));

    const auto block = [&] (std::vector<juce::MidiMessage> ev, int blocks = 1) { float pk = 0; for (int b = 0; b < blocks; ++b) { juce::AudioBuffer<float> buf (inst->getTotalNumOutputChannels(), 256); buf.clear(); juce::MidiBuffer mb; if (b == 0) for (size_t k = 0; k < ev.size(); ++k) mb.addEvent (ev[k], (int) k); inst->processBlock (buf, mb); pk = juce::jmax (pk, buf.getMagnitude (0, 256)); } return pk; };

    //  before there is a map: a controller moves nothing
    std::vector<int> free; for (int c = 0; c < 128; ++c) if (c == 1 || ! (c == 0 || c == 6 || c == 32 || c == 38 || c == 64 || (c >= 98 && c <= 101) || c >= 120)) free.push_back (c);
    { auto* p = byName[nameOf (sy::findParam ("cutoff"))]; const float was = p->getValue(); block ({ juce::MidiMessage::controllerEvent (1, free[(size_t) sy::findParam ("cutoff")], 127) }, 4); pump (150); CHECK (p->getValue() == was, "a controller moves CUTOFF with no map"); }

    //  the map, written into the saved state as a project holds it: every control on a controller of its own
    juce::String map; for (int i = 0; i < sy::NUM_PARAMS; ++i) map << (i ? "," : "") << free[(size_t) i] << "=" << sy::spec (i).id;
    juce::MemoryBlock state; inst->getStateInformation (state);
    auto outer = juce::AudioProcessor::getXmlFromBinary (state.getData(), (int) state.getSize()); bool put = false;
    if (outer != nullptr) if (auto* comp = outer->getChildByName ("IComponent"))
    {
        juce::MemoryBlock raw; raw.fromBase64Encoding (comp->getAllSubText());
        if (auto inner = juce::AudioProcessor::getXmlFromBinary (raw.getData(), (int) raw.getSize()))
        {
            const int used = 9 + (int) juce::ByteOrder::littleEndianInt (juce::addBytesToPointer (raw.getData(), 4));     // what the wrapper keeps behind the plug-in's own state stays
            std::printf ("     the saved state: <%s build=\"%s\">, %d bytes and %d of the wrapper's behind it\n", inner->getTagName().toRawUTF8(), inner->getStringAttribute ("build").toRawUTF8(), used, (int) raw.getSize() - used);
            if (! broken) inner->setAttribute ("ccmap", map);
            juce::MemoryBlock now; juce::AudioProcessor::copyXmlToBinary (*inner, now); if ((int) raw.getSize() > used) now.append (juce::addBytesToPointer (raw.getData(), used), raw.getSize() - (size_t) used);
            comp->deleteAllTextElements(); comp->addTextElement (now.toBase64Encoding());
            juce::MemoryBlock back; juce::AudioProcessor::copyXmlToBinary (*outer, back); inst->setStateInformation (back.getData(), (int) back.getSize()); put = true;
        }
    }
    CHECK (put, "the saved state could not be read"); pump (300); block ({}, 4);

    //  every control, from channel 1 and from channel 16
    int moved = 0, ends = 0;
    for (int i = 0; i < sy::NUM_PARAMS; ++i)
    {
        auto* p = byName[nameOf (i)]; if (p == nullptr) continue; bool ok = true, full = true;
        for (int ch : { 1, 16 }) for (int v : { 127, 0, 64, 127, 0 })
        {
            block ({ juce::MidiMessage::controllerEvent (ch, free[(size_t) i], v) }, 3); pump (25);
            const float got = p->getValue(), want = v == 64 && sy::spec (i).lo == -sy::spec (i).hi ? 0.5f : (float) v / 127.f;      // a control with its rest in the middle: 64 is the middle
            if (v == 0 && got > 1e-4f) full = false; if (v == 127 && got < 1.f - 1e-4f) full = false;
            if (v == 64 && ! p->isDiscrete() && sy::spec (i).kind != sy::K_INT && sy::spec (i).kind != sy::K_CHOICE && std::abs (got - want) > 2e-3f) ok = false;
            if (! full || ! ok) { CHECK (false, nameOf (i) + ": CC " + juce::String (free[(size_t) i]) + " = " + juce::String (v) + " on channel " + juce::String (ch) + " leaves it at " + juce::String (got)); break; }
        }
        moved += ok && full; ends += full;
    }
    std::printf ("     %d controls, each on its own controller, sent as MIDI on channels 1 and 16: %d reach both ends, %d follow at 0, 64 and 127\n", sy::NUM_PARAMS, ends, moved);
    CHECK (moved == sy::NUM_PARAMS, "controllers do not get through the VST3 format to the map");

    //  and it is heard: VOLUME by controller under a held note
    const int cv = free[(size_t) sy::findParam ("volume")];
    block ({ juce::MidiMessage::controllerEvent (1, free[(size_t) sy::findParam ("cutoff")], 90), juce::MidiMessage::controllerEvent (1, free[(size_t) sy::findParam ("decay")], 127), juce::MidiMessage::controllerEvent (1, free[(size_t) sy::findParam ("notelen")], 0) }, 4); pump (50);
    block ({ juce::MidiMessage::controllerEvent (16, cv, 0) }, 40); const float quiet = block ({ juce::MidiMessage::noteOn (1, 33, 0.8f) }, 60); block ({ juce::MidiMessage::noteOff (1, 33) }, 300);
    block ({ juce::MidiMessage::controllerEvent (16, cv, 127) }, 40); const float loud = block ({ juce::MidiMessage::noteOn (1, 33, 0.8f) }, 60); block ({ juce::MidiMessage::noteOff (1, 33) }, 300);
    std::printf ("     a note with VOLUME at 0 and at 127 by controller: peak %.4f and %.4f\n", quiet, loud); CHECK (loud > 0.02f && loud > 10 * quiet && loud <= 1.f, "VOLUME by controller is not heard through the host");

    //  what is typed into the host's value field, through the format: "50 %" is 50 %
    {   int bad = 0; juce::String which; struct T { int i; const char* text; float norm; };
        for (const T& t : { T { sy::findParam ("cutoff"), "50 %", 0.5f }, T { sy::findParam ("la_amt"), "10 %", 0.1f }, T { sy::findParam ("decay"), "2000 ms", 1.f }, T { sy::findParam ("decay"), "60 ms", 0.f }, T { sy::findParam ("tune"), "0 st", 0.5f }, T { sy::findParam ("volume"), "OFF", 0.f } })
        { auto* p = byName[nameOf (t.i)]; const float got = p ? p->getValueForText (t.text) : -1.f; if (std::abs (got - t.norm) > 2e-3f) { ++bad; which << " " << nameOf (t.i) << " \"" << t.text << "\" -> " << got; } }
        for (int m = 1; m <= 5; ++m) { auto* p = byName["BWFX MACRO " + juce::String (m)]; const float got = p ? p->getValueForText ("50 %") : -1.f; if (std::abs (got - 0.5f) > 2e-3f) { ++bad; which << " macro " << m << " -> " << got; } }
        CHECK (bad == 0, "typed into the host's value field:" + which); }
    CHECK (inst->getTailLengthSeconds() >= 4.0, "the tail told to the host: " + juce::String (inst->getTailLengthSeconds()));

    //  the pedal still holds a note, and the map comes back out of the host's saved state
    block ({ juce::MidiMessage::controllerEvent (1, 64, 127), juce::MidiMessage::noteOn (1, 36, 0.8f) }, 8); block ({ juce::MidiMessage::noteOff (1, 36) }, 60); const float held = block ({}, 20); block ({ juce::MidiMessage::controllerEvent (1, 64, 0) }, 400); const float let = block ({}, 20);
    CHECK (held > 0.005f && let < 1e-4f, "the pedal through the host: " + juce::String (held) + ", then " + juce::String (let));
    juce::MemoryBlock again; inst->getStateInformation (again); bool kept = false;
    if (auto o2 = juce::AudioProcessor::getXmlFromBinary (again.getData(), (int) again.getSize())) if (auto* c2 = o2->getChildByName ("IComponent")) { juce::MemoryBlock raw; raw.fromBase64Encoding (c2->getAllSubText()); if (auto in2 = juce::AudioProcessor::getXmlFromBinary (raw.getData(), (int) raw.getSize())) kept = juce::StringArray::fromTokens (in2->getStringAttribute ("ccmap"), ",", "").size() == sy::NUM_PARAMS; }
    CHECK (kept, "the host's saved state does not hold the map");
    inst->releaseResources(); inst.reset(); pump (200);
    }
    dir.deleteRecursively();
    std::printf ("\n%d checks, %d failed - %s\n", checks, fails, fails ? "FAILURES" : "ALL CLEAR");
    return fails ? 1 : 0;
}
