#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "bwfx_juce.h"
#include "brokild_paths.h"

using namespace od;

//==============================================================================
/*  The layout is walked out of the ONE table in Engine.h, so the host's parameter list, the per-block read and the
    page's id list cannot drift apart. Every value is stored in its own units (a choice by its index, a drawbar 0..8). */
juce::AudioProcessorValueTreeState::ParameterLayout OrganDonorAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    const ParamSpec* specs = paramSpecs();

    for (int i = 0; i < NUM_PARAMS; ++i)
    {
        const ParamSpec& s = specs[i];
        const juce::ParameterID pid { s.id, 1 };
        if (s.kind == OD_KIND_CHOICE)
        {
            juce::StringArray choices;
            choices.addTokens (juce::String (s.choices != nullptr ? s.choices : "OFF|ON"), "|", "");
            const int n = juce::jmax (2, choices.size());
            layout.add (std::make_unique<juce::AudioParameterChoice> (
                pid, s.label, choices, (int) juce::jlimit (0.0f, (float) n - 1.0f, s.def)));
        }
        else if (s.kind == OD_KIND_INT || s.kind == OD_KIND_BAR)
        {
            layout.add (std::make_unique<juce::AudioParameterInt> (pid, s.label, (int) s.lo, (int) s.hi, (int) s.def));
        }
        else
        {
            auto text = [k = s.kind] (float v, int) -> juce::String
            {
                switch (k)
                {
                    case OD_KIND_PCT:   return juce::String ((int) std::lround (v * 100.0f)) + " %";
                    case OD_KIND_DB:    return juce::String (v, 1) + " dB";
                    case OD_KIND_HZ:    return juce::String (v, 2) + " Hz";
                    case OD_KIND_SEC:   return v < 1.0f ? juce::String ((int) std::lround (v * 1000.0f)) + " ms" : juce::String (v, 2) + " s";
                    case OD_KIND_BIPOL: return (v > 0.0f ? "+" : "") + juce::String ((int) std::lround (v * 100.0f)) + " %";
                    default:            return juce::String (v, 3);
                }
            };
            layout.add (std::make_unique<juce::AudioParameterFloat> (
                pid, s.label, juce::NormalisableRange<float> (s.lo, s.hi), s.def,
                juce::AudioParameterFloatAttributes().withStringFromValueFunction (text)));
        }
    }
    //  BWFX MACRO 1..5 - the rack's entire host surface, frozen at five.
    bwfx_juce::addMacroParameters (layout);
    return layout;
}

//==============================================================================
OrganDonorAudioProcessor::OrganDonorAudioProcessor()
    : juce::AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ORGANDONOR", createParameterLayout())
{
    for (int i = 0; i < NUM_PARAMS; ++i)
    {
        ids.add (paramSpecs()[i].id);
        raw.push_back (apvts.getRawParameterValue (paramSpecs()[i].id));
    }
    lastSent.assign ((size_t) NUM_PARAMS, -999.0f);
    midiLearn.clear();
    startTimerHz (20);
}

OrganDonorAudioProcessor::~OrganDonorAudioProcessor() { stopTimer(); }

void OrganDonorAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    for (int i = 0; i < NUM_PARAMS; ++i) engine.setParam (i, raw[(size_t) i]->load());
    engine.prepare (sampleRate, samplesPerBlock);
    bwfxRack.prepare (sampleRate, samplesPerBlock);
    uiMidi.reset (sampleRate);
    uiMidiReady = true;
}

bool OrganDonorAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

//==============================================================================
void OrganDonorAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();

    for (int i = 0; i < NUM_PARAMS; ++i) engine.setParam (i, raw[(size_t) i]->load());
    if (wantPanic.exchange (false)) engine.allNotesOff();

    if (uiMidiReady) uiMidi.removeNextBlockOfMessages (midi, n);

    //  MIDI is applied at its own sample position: the block is rendered in pieces between events
    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (1);
    int pos = 0;
    for (const auto meta : midi)
    {
        const int at = juce::jlimit (0, n, meta.samplePosition);
        if (at > pos) { engine.render (L + pos, R + pos, at - pos); pos = at; }
        const auto m = meta.getMessage();
        const int ch = m.getChannel() - 1;
        if (m.isNoteOn())       engine.noteOn (ch, m.getNoteNumber(), m.getFloatVelocity());
        else if (m.isNoteOff()) engine.noteOff (ch, m.getNoteNumber());
        else if (m.isPitchWheel()) engine.pitchBend (ch, ((float) m.getPitchWheelValue() - 8192.0f) / 8192.0f);
        else if (m.isController())
        {
            const int pi = midiLearn.onCc (m.getControllerNumber(), ids.size());
            if (pi >= 0)
            {
                if (auto* prm = apvts.getParameter (ids[pi]))
                    prm->setValueNotifyingHost (m.getControllerValue() / 127.0f);
            }
            else engine.controller (ch, m.getControllerNumber(), m.getControllerValue());
        }
    }
    if (pos < n) engine.render (L + pos, R + pos, n - pos);

    //  the shared rack, after the instrument
    bwfx_juce::pushMacros (bwfxRack, apvts);
    //  the whole transport, so a pattern (the KIERANATOR) locks to the bar while the host plays; 120 BPM without one
    double bpm = 120.0, ppq = -1.0; bool rolling = false;
    if (auto* ph = getPlayHead())
        if (auto p = ph->getPosition())
        {
            if (auto b = p->getBpm()) bpm = *b;
            if (auto q = p->getPpqPosition()) ppq = *q;
            rolling = p->getIsPlaying();
        }
    bwfxRack.setTransport (bpm, ppq, rolling && ppq >= 0.0);
    bwfxRack.process (L, R, n);
}

//==============================================================================
void OrganDonorAudioProcessor::setParamById (const juce::String& id, float value, bool fromUi)
{
    if (auto* p = apvts.getParameter (id))
    {
        const auto norm = p->convertTo0to1 (value);
        p->beginChangeGesture();
        p->setValueNotifyingHost (norm);
        p->endChangeGesture();
        if (fromUi)
        {
            //  record what the plug-in STORED (a choice or a drawbar is rounded on the way in), not what was asked
            const int i = ids.indexOf (id);
            if (i >= 0) lastSent[(size_t) i] = raw[(size_t) i]->load();
        }
    }
}

void OrganDonorAudioProcessor::applyFactory (int i)
{
    i = juce::jlimit (0, numFactory() - 1, i);
    std::vector<float> v ((size_t) NUM_PARAMS);
    od::applyFactory (i, v.data());
    for (int k = 0; k < NUM_PARAMS; ++k) setParamById (ids[k], v[(size_t) k], false);
    //  a patch load sets the rack: its own (the WILD, GRITTY and ATMOSPHERIC patches) or an empty one - the fleet rule
    bwfxRack.fromJson (od::factoryRack (i));
    patchName = factoryName (i);
    patchSlot = -1;
    currentProgram = i;
    emitBwfx();
}

void OrganDonorAudioProcessor::setCurrentProgram (int i) { applyFactory (i); }

const juce::String OrganDonorAudioProcessor::getProgramName (int i)
{
    return (i >= 0 && i < numFactory()) ? juce::String (factoryName (i)) : juce::String();
}

//==============================================================================
void OrganDonorAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml())
    {
        xml->setAttribute ("bwfx", juce::String (bwfxRack.toJson()));
        xml->setAttribute ("ccmap", midiLearn.toString (ids));
        xml->setAttribute ("patch", patchName);
        xml->setAttribute ("patchSlot", patchSlot);
        xml->setAttribute ("build", OD_BUILD_ID);
        copyXmlToBinary (*xml, dest);
    }
}

void OrganDonorAudioProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
    const juce::String rack = xml->getStringAttribute ("bwfx");
    patchName = xml->getStringAttribute ("patch", patchName);
    patchSlot = xml->getIntAttribute ("patchSlot", -1);
    if (xml->hasAttribute ("ccmap")) midiLearn.fromString (xml->getStringAttribute ("ccmap"), ids); else midiLearn.clear();
    for (auto* a : { "bwfx", "ccmap", "patch", "patchSlot", "build" }) xml->removeAttribute (a);
    apvts.replaceState (juce::ValueTree::fromXml (*xml));
    //  an empty blob is the default empty rack, so an old project is untouched
    bwfxRack.fromJson (rack.toStdString());
    uiHasState = false;
}

juce::AudioProcessorEditor* OrganDonorAudioProcessor::createEditor()
{
    return new OrganDonorAudioProcessorEditor (*this);
}

//==============================================================================
juce::File OrganDonorAudioProcessor::presetFolderOrDefault()
{
    return brokild::patchFolder ("Organ Donor", { "organ-donor" });
}

juce::String OrganDonorAudioProcessor::patchJson (const juce::String& name)
{
    auto* o = new juce::DynamicObject();
    o->setProperty ("app", "organ-donor");
    o->setProperty ("build", OD_BUILD_ID);
    o->setProperty ("name", name);
    auto* pv = new juce::DynamicObject();
    for (int i = 0; i < NUM_PARAMS; ++i) pv->setProperty (ids[i], raw[(size_t) i]->load());
    o->setProperty ("params", juce::var (pv));
    o->setProperty ("bwfx", juce::String (bwfxRack.toJson()));
    return juce::JSON::toString (juce::var (o), false);
}

void OrganDonorAudioProcessor::applyPatchJson (const juce::String& json, const juce::String& name)
{
    auto v = juce::JSON::parse (json);
    if (! v.isObject()) return;
    //  a patch written before a parameter existed leaves it at its default, not at whatever was there
    std::vector<float> d ((size_t) NUM_PARAMS);
    od::applyFactory (-1, d.data());
    for (int k = 0; k < NUM_PARAMS; ++k) setParamById (ids[k], d[(size_t) k], false);
    if (auto* o = v.getProperty ("params", juce::var()).getDynamicObject())
        for (auto& kv : o->getProperties())
            setParamById (kv.name.toString(), (float) (double) kv.value, false);
    bwfxRack.fromJson (v.getProperty ("bwfx", juce::var ("")).toString().toStdString());
    patchName = name;
    emitBwfx();
}

//  the factory has slots 00-55 and room to grow; yours start at 64 (they started at 32 before the 56 factory patches)
static constexpr int kFirstUserSlot = 64;

static int slotOfFile (const juce::File& f)
{
    const auto v = juce::JSON::parse (f.loadFileAsString());
    if (auto* o = v.getDynamicObject())
        if (o->hasProperty ("slot")) return (int) o->getProperty ("slot");
    const auto nm = f.getFileNameWithoutExtension();
    if (nm.length() > 3 && nm.substring (0, 3).containsOnly ("0123456789") && nm[3] == ' ')
        return nm.substring (0, 3).getIntValue();
    return -1;
}

void OrganDonorAudioProcessor::presetSave (const juce::String& name, int slot)
{
    if (slot < kFirstUserSlot || slot > 199) { notice ("choose a slot from " + juce::String (kFirstUserSlot) + " to 199"); return; }
    auto dir = presetFolderOrDefault();
    dir.createDirectory();
    for (const auto& e : juce::RangedDirectoryIterator (dir, false, "*.json"))
        if (slotOfFile (e.getFile()) == slot) e.getFile().deleteFile();
    auto f = dir.getChildFile (juce::String (slot).paddedLeft ('0', 3) + " " + juce::File::createLegalFileName (name) + ".json");
    juce::var v = juce::JSON::parse (patchJson (name));
    if (auto* o = v.getDynamicObject()) o->setProperty ("slot", slot);
    if (f.replaceWithText (juce::JSON::toString (v, false))) { patchName = name; patchSlot = slot; notice ("saved " + name + " in slot " + juce::String (slot)); }
    else notice ("could not write " + f.getFullPathName());
    presetScan();
}

//  Clearing a slot never destroys a patch: its file goes into a "Deleted" folder the scan does not look into.
void OrganDonorAudioProcessor::presetDelete (int slot)
{
    if (slot < kFirstUserSlot || slot > 199) return;
    auto dir = presetFolderOrDefault();
    int moved = 0;
    for (const auto& e : juce::RangedDirectoryIterator (dir, false, "*.json"))
        if (slotOfFile (e.getFile()) == slot)
        {
            auto bin = dir.getChildFile ("Deleted");
            bin.createDirectory();
            if (e.getFile().moveFileTo (bin.getNonexistentChildFile (e.getFile().getFileNameWithoutExtension(), ".json", false))) ++moved;
        }
    if (patchSlot == slot) patchSlot = -1;
    notice (moved ? "cleared slot " + juce::String (slot) + " - kept in the Deleted folder"
                  : "slot " + juce::String (slot) + " was already empty");
    presetScan();
}

void OrganDonorAudioProcessor::presetLoad (const juce::String& path)
{
    juce::File f (path);
    if (! f.existsAsFile()) { notice ("no such patch"); return; }
    const auto text = f.loadFileAsString();
    const auto v = juce::JSON::parse (text);
    juce::String nm = f.getFileNameWithoutExtension();
    if (auto* o = v.getDynamicObject()) if (o->hasProperty ("name")) nm = o->getProperty ("name").toString();
    applyPatchJson (text, nm);
    patchSlot = slotOfFile (f);
    notice ("loaded " + patchName);
}

void OrganDonorAudioProcessor::presetScan()
{
    if (! emitToUi) return;
    juce::Array<juce::var> a;
    auto dir = presetFolderOrDefault();
    if (dir.isDirectory())
        for (const auto& e : juce::RangedDirectoryIterator (dir, false, "*.json"))
        {
            auto* o = new juce::DynamicObject();
            const auto v = juce::JSON::parse (e.getFile().loadFileAsString());
            juce::String nm = e.getFile().getFileNameWithoutExtension();
            if (auto* po = v.getDynamicObject()) if (po->hasProperty ("name")) nm = po->getProperty ("name").toString();
            o->setProperty ("name", nm);
            o->setProperty ("slot", slotOfFile (e.getFile()));
            o->setProperty ("path", e.getFile().getFullPathName());
            a.add (juce::var (o));
        }
    emitToUi ("patchTree", juce::var (a));
}

//==============================================================================
void OrganDonorAudioProcessor::notice (const juce::String& msg) { if (emitToUi) emitToUi ("notice", msg); }
void OrganDonorAudioProcessor::emitBwfx() { if (emitToUi) emitToUi ("bwfx", bwfx_juce::stateVar (bwfxRack)); }

void OrganDonorAudioProcessor::emitInitialState()
{
    if (! emitToUi) return;
    auto* o = new juce::DynamicObject();
    o->setProperty ("build", OD_BUILD_ID);
    o->setProperty ("patch", patchName);
    o->setProperty ("patchSlot", patchSlot);
    juce::Array<juce::var> ps;
    for (int i = 0; i < NUM_PARAMS; ++i)
    {
        const ParamSpec& s = paramSpecs()[i];
        auto* e = new juce::DynamicObject();
        e->setProperty ("id", s.id);
        e->setProperty ("name", s.label);
        e->setProperty ("def", s.def);
        e->setProperty ("lo", s.lo);
        e->setProperty ("hi", s.hi);
        e->setProperty ("kind", s.kind);
        if (s.choices != nullptr) e->setProperty ("choices", s.choices);
        e->setProperty ("v", raw[(size_t) i]->load());
        ps.add (juce::var (e));
    }
    o->setProperty ("params", juce::var (ps));
    juce::Array<juce::var> fac;
    for (int i = 0; i < numFactory(); ++i)
    {
        auto* e = new juce::DynamicObject();
        e->setProperty ("i", i);
        e->setProperty ("name", factoryName (i));
        e->setProperty ("group", factoryGroup (i));
        fac.add (juce::var (e));
    }
    o->setProperty ("factory", juce::var (fac));
    emitToUi ("initialState", juce::var (o));
    emitBwfx();
    presetScan();
}

/*  A value the page did not move itself must still reach the control - the host, a MIDI-learned knob or a patch can
    move one. A control that is working and looks dead is the fleet's most-repeated bug.                          */
void OrganDonorAudioProcessor::emitParamEcho()
{
    if (! emitToUi) return;
    if (! uiHasState.load()) midiLearn.dirty = true;
    else { auto u = midiLearn.takeUpdate (ids); if (u.isObject()) emitToUi ("ccmap", u); }
    auto* o = new juce::DynamicObject();
    int changed = 0;
    for (int i = 0; i < NUM_PARAMS; ++i)
    {
        const float v = raw[(size_t) i]->load();
        if (std::abs (v - lastSent[(size_t) i]) > 1.0e-6f) { lastSent[(size_t) i] = v; o->setProperty (ids[i], v); ++changed; }
    }
    if (changed > 0) emitToUi ("hostParam", juce::var (o));
    else delete o;
}

//  what the panel animates: the Leslie's two rotors and the scanner, from the engine's own state
void OrganDonorAudioProcessor::emitScope()
{
    if (! emitToUi) return;
    auto* o = new juce::DynamicObject();
    const auto& les = engine.leslieState();
    o->setProperty ("horn", les.hornAngle());
    o->setProperty ("drum", les.drumAngle());
    o->setProperty ("hornHz", les.hornHz());
    o->setProperty ("drumHz", les.drumHz());
    o->setProperty ("scan", engine.scannerState().position());
    o->setProperty ("peak", engine.outputPeak());
    o->setProperty ("reached", engine.manualsReached());
    emitToUi ("scope", juce::var (o));
}

void OrganDonorAudioProcessor::timerCallback()
{
    bwfxRack.service();
    if (! uiHasState.load())
    {
        if (++tickCount % 2 == 0) emitInitialState();
        return;
    }
    emitParamEcho();
    emitScope();
}

//==============================================================================
void OrganDonorAudioProcessor::handleUiMessage (const juce::var& payload)
{
    const juce::String k = payload.getProperty ("k", juce::var()).toString();
    if (k == "hello") { uiHasState = false; tickCount = 0; return; }
    if (k == "ready") { uiHasState = true; return; }

    if (auto* mo = payload.getDynamicObject())
    {
        if (midiLearn.handleMessage (k, *mo, ids)) return;
        if (k == "g")
        {
            if (auto* prm = apvts.getParameter (mo->getProperty ("id").toString()))
            { if ((bool) mo->getProperty ("on")) prm->beginChangeGesture(); else prm->endChangeGesture(); }
            return;
        }
    }
    if (k == "p")
    {
        setParamById (payload.getProperty ("id", juce::var()).toString(),
                      (float) (double) payload.getProperty ("v", juce::var (0.0)), true);
        return;
    }
    if (k == "n")       //  the panel's keyboard: into the audio thread through the collector
    {
        if (! uiMidiReady) return;
        const int note = juce::jlimit (0, 127, (int) payload.getProperty ("n", juce::var (60)));
        const int ch   = juce::jlimit (1, 16, (int) payload.getProperty ("ch", juce::var (1)));
        const bool on  = (bool) payload.getProperty ("on", juce::var (true));
        auto m = on ? juce::MidiMessage::noteOn (ch, note, (juce::uint8) 100) : juce::MidiMessage::noteOff (ch, note);
        m.setTimeStamp (juce::Time::getMillisecondCounterHiRes() * 0.001);
        uiMidi.addMessageToQueue (m);
        return;
    }
    if (k == "wheel")   //  the panel's half-moon switch (the same path as the mod wheel)
    {
        if (! uiMidiReady) return;
        auto m = juce::MidiMessage::controllerEvent (1, 1, (bool) payload.getProperty ("fast", juce::var (false)) ? 127 : 0);
        m.setTimeStamp (juce::Time::getMillisecondCounterHiRes() * 0.001);
        uiMidi.addMessageToQueue (m);
        return;
    }
    if (k == "panic")       { wantPanic = true; return; }
    if (k == "factory")     { applyFactory ((int) payload.getProperty ("i", juce::var (0))); return; }
    if (k == "bwfx")        { if (bwfx_juce::handleMessage (bwfxRack, apvts, payload)) emitBwfx(); return; }
    if (k == "patchSave")   { presetSave (payload.getProperty ("name", juce::var ("USER")).toString(), (int) payload.getProperty ("slot", juce::var (-1))); return; }
    if (k == "patchLoad")   { presetLoad (payload.getProperty ("path", juce::var ("")).toString()); return; }
    if (k == "patchDelete") { presetDelete ((int) payload.getProperty ("slot", juce::var (-1))); return; }
    if (k == "patchScan")   { presetScan(); return; }
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new OrganDonorAudioProcessor();
}
