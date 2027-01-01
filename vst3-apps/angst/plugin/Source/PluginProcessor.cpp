#include "PluginProcessor.h"
#include "Breeder.h"
#include "PluginEditor.h"
#include "BinaryData.h"
#include "bwfx_juce.h"
#include "brokild_paths.h"

using namespace an;

namespace
{
    juce::String shown (int i, float v)
    {
        char b[48]; formatValue (i, v, b, (int) sizeof (b));
        return juce::String (juce::CharPointer_UTF8 (b));
    }

    //  typed in the host's own list; what is no value at all gives the default, for the host wants an answer
    float typed (int i, const juce::String& t)
    {
        float v = SPECS[i].def;
        return textToValue (i, t.toRawUTF8(), v) ? v : SPECS[i].def;
    }

    /*  A controller's 0..127 over the knob's way. 127 steps have no middle, so a knob with the same way to both sides of 0
        would never stand at 0: there 64 is the middle, and both halves reach their end.                                 */
    float fromController (int i, int cc)
    {
        if (i < NUM_PARAMS && SPECS[i].kind != K_CHOICE && SPECS[i].lo == -SPECS[i].hi)
            return cc <= 64 ? (float) cc / 128.f : 0.5f + (float) (cc - 64) / 126.f;
        return (float) cc / 127.f;
    }

    /*  The order the host lists them in.  A control surface takes the first eight by itself, so the banks are
        chosen for playing.  Appending is safe; a project finds its automation by the id, not by the place.     */
    const char* const BANKS[] = {
        "hit", "weight", "bite", "dirt", "menace", "cutoff", "res", "length",
        "attack", "pa_flinch", "pa_choke", "pa_throat", "pa_dissociate", "pa_tremor", "pa_intrusive", "pa_tunnel",
        "pa_seizure", "pa_blackout", "rise", "calm", "drive_fb", "fb_tone", "fenv_amt", "fenv_decay",
    };
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout AngstAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    auto add = [&layout] (int i)
    {
        const Spec& s = SPECS[i];
        const juce::ParameterID pid { s.id, 1 };
        const bool offered = (s.flags & F_STAGE) != 0;
        if (s.kind == K_CHOICE)
        {
            juce::StringArray names;
            names.addTokens (s.choices, "|", "");
            layout.add (std::make_unique<juce::AudioParameterChoice> (pid, s.name, names, (int) std::lround (s.def),
                        juce::AudioParameterChoiceAttributes().withAutomatable (offered)
                            .withValueFromStringFunction ([i] (const juce::String& t) { return (int) std::lround (typed (i, t)); })));
        }
        else if (s.kind == K_ONOFF)
            layout.add (std::make_unique<juce::AudioParameterBool> (pid, s.name, s.def >= 0.5f,
                        juce::AudioParameterBoolAttributes().withAutomatable (offered)
                            .withValueFromStringFunction ([i] (const juce::String& t) { return typed (i, t) >= 0.5f; })));
        else if (s.kind == K_INT)
            layout.add (std::make_unique<juce::AudioParameterInt> (pid, s.name, (int) s.lo, (int) s.hi, (int) std::lround (s.def),
                        juce::AudioParameterIntAttributes().withAutomatable (offered)
                            .withStringFromValueFunction ([i] (int v, int) { return shown (i, (float) v); })
                            .withValueFromStringFunction ([i] (const juce::String& t) { return (int) std::lround (typed (i, t)); })));
        else
        {
            //  the engine's own law, so 0..1 means the same to the host, to the panel and to the engine
            juce::NormalisableRange<float> range (s.lo, s.hi,
                [i] (float, float, float n) { return normToValue (i, n); },
                [i] (float, float, float v) { return valueToNorm (i, v); });
            layout.add (std::make_unique<juce::AudioParameterFloat> (pid, s.name, range, s.def,
                        juce::AudioParameterFloatAttributes().withAutomatable (offered)
                            .withStringFromValueFunction ([i] (float v, int) { return shown (i, v); })
                            .withValueFromStringFunction ([i] (const juce::String& t) { return typed (i, t); })));
        }
    };

    std::vector<bool> done ((size_t) NUM_PARAMS, false);
    for (auto* id : BANKS)
    {
        const int i = findParam (id);
        jassert (i >= 0);
        if (i >= 0) { add (i); done[(size_t) i] = true; }
    }
    //  the rest of what the host is offered, the rack's five macros (its whole host surface), then what it is not
    for (int i = 0; i < NUM_PARAMS; ++i)
        if (! done[(size_t) i] && (SPECS[i].flags & F_STAGE)) { add (i); done[(size_t) i] = true; }
    juce::StringArray sounds { "YOUR OWN" };
    for (int i = 0; i < numPresets(); ++i) sounds.add (preset (i).name);
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "sound", 1 }, "SOUND", sounds, DEFAULT_PRESET + 1));
    bwfx_juce::addMacroParameters (layout);
    for (int i = 0; i < NUM_PARAMS; ++i)
        if (! done[(size_t) i]) add (i);
    return layout;
}

//==============================================================================
AngstAudioProcessor::AngstAudioProcessor()
    : juce::AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ANGST", createParameterLayout())
{
    for (int i = 0; i < NUM_PARAMS; ++i)
    {
        ids.add (SPECS[i].id);
        raw.push_back (apvts.getRawParameterValue (SPECS[i].id));
    }
    learnIds = ids;
    for (int i = 0; i < bwfx::kMacros; ++i) learnIds.add (bwfx_juce::macroParamId (i));
    lastSent.assign ((size_t) NUM_PARAMS, -1.0e9f);
    lastText.resize ((size_t) NUM_PARAMS);
    for (auto& l : livePeak) l = 0.f;
    midiLearn.clear();

    const auto dir = juce::SystemStats::getEnvironmentVariable ("ANGST_USER_DIR", {});
    if (dir.isNotEmpty()) patchFolderOverride = juce::File (dir).getChildFile ("patches");

    //  a new instance opens on a sound, not on a table of defaults
    fillChoice();
    applyValues (factoryValues (DEFAULT_PRESET));
    setSoundParam (DEFAULT_PRESET + 1);
    describeFactory (DEFAULT_PRESET);
    setUpTree();
    startTimerHz (30);
}

AngstAudioProcessor::~AngstAudioProcessor() { stopTimer(); }

void AngstAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    followSound();
    auto& engine = *live.load();
    { const juce::SpinLock::ScopedLockType l (morphLock); if (morphDirty.exchange (false)) morphPlays = morphNew; }
    morphNow = morphPlays.on ? raw[(size_t) p_morph]->load() : 0.f;
    rate = sampleRate;
    maxBlock = juce::jmax (16, samplesPerBlock);
    for (int i = 0; i < NUM_PARAMS; ++i) engine.setParamValue (i, morphed (morphPlays, i, raw[(size_t) i]->load(), morphNow));
    engine.prepare (sampleRate, maxBlock);
    auto* second = &engine == &two[0] ? &two[1] : &two[0];
    second->prepareLike (engine);
    choice.prepare (sampleRate, maxBlock, second);
    setLatencySamples (engine.latency());
    bwfxRack.prepare (sampleRate, maxBlock);
    nerves.prepare (sampleRate);
    uiMidi.reset (sampleRate);
    uiMidiReady = true;
    fade = 1.f; hush = 0; pedal = false;
    if (change.load() == 2) change = 0;
}

bool AngstAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

//==============================================================================
void AngstAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();
    if (n == 0 || buffer.getNumChannels() < 2) return;
    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (1);

    /*  A new sound: fade out on the old one, take every value over at once while silent, fade in.  Until then the
        engine keeps the values it had, so nothing of the new sound is heard on the old one's tail.               */
    const int ch = change.load (std::memory_order_acquire);
    //  MORPH moves in about 15 ms whatever moves it, so a jump of the host's is not a step in the sound
    if (morphDirty.load (std::memory_order_acquire) && (ch == 0 || (ch == 2 && fade <= 0.f)))
    {
        const juce::SpinLock::ScopedTryLockType l (morphLock);
        if (l.isLocked()) { morphPlays = morphNew; morphDirty.store (false, std::memory_order_release); }
    }
    {
        const float to = morphPlays.on ? raw[(size_t) p_morph]->load() : 0.f;
        morphNow += (to - morphNow) * (ch != 0 ? 1.f : 1.f - std::exp (-(float) n / (float) (rate * 0.015)));
        if (std::abs (to - morphNow) < 2.0e-4f) morphNow = to;
    }
    if (isNonRealtime()) { rackMorph.tick (morphNow); bwfxRack.service(); }       // a file being made: in step with the sound, not with a clock on the wall
    //  SOUND moved by the host: another engine takes over here, before this block's notes; the sound before rings out in the one that played
    auto* playing = live.load(); bool jumped = false;
    if (const int want = choice.now(); ch == 0 && want != choice.seen)
    {
        if (want == 0) choice.seen = 0;
        else if (isNonRealtime() ? (choice.lock.enter(), true) : choice.lock.tryEnter())
        {
            if (int none = 0; change.compare_exchange_strong (none, 3))
            {
                playing = choice.change (playing, want - 1, raw, 1.f);
                live = playing;
                for (int i = 0; i < NUM_PARAMS; ++i) playing->setParamValue (i, morphed (morphPlays, i, choice.value (i, raw[(size_t) i]->load()), morphNow));
                playing->pitchBend (bendNow.load()); playing->modWheel (wheelNow.load()); playing->sustain (pedal);
                playing->snap();
                choice.seen = want; jumped = true;
                change = 0;
            }
            choice.lock.exit();
        }
    }
    auto& engine = *playing;
    if (ch == 2 && fade <= 0.f)
    {
        choice.taken();
        engine.loadPreset (DEFAULT_PRESET);             // its one use here: the next tick takes values without gliding
        for (int i = 0; i < NUM_PARAMS; ++i) engine.setParamValue (i, morphed (morphPlays, i, raw[(size_t) i]->load(), morphNow));
        change = 0;
        hush = (int) (rate * 0.012);
    }
    else if (ch == 0 && ! jumped)
        for (int i = 0; i < NUM_PARAMS; ++i) engine.setParamValue (i, morphed (morphPlays, i, choice.value (i, raw[(size_t) i]->load()), morphNow));
    auto* const old = choice.on ? choice.other : nullptr;
    if (old) old->setParamValue (p_volume, raw[(size_t) p_volume]->load());
    choice.begin (n);

    if (wantAllOff.exchange (false)) { if (old) old->allNotesOff(); pedal = false; engine.allNotesOff(); bendNow = 0.f; wheelNow = 0.f; }

    double bpm = 120.0, ppq = 0.0; bool rolling = false;
    if (auto* ph = getPlayHead())
        if (auto p = ph->getPosition())
        {
            if (auto b = p->getBpm()) bpm = *b;
            if (auto q = p->getPpqPosition()) { ppq = *q; rolling = p->getIsPlaying(); }
        }
    engine.setTransport (bpm, ppq, rolling);
    if (old) old->setTransport (bpm, ppq, rolling);

    if (uiMidiReady) uiMidi.removeNextBlockOfMessages (midi, n);

    int pos = 0;
    float clip = 0.f;
    auto render = [&] (int until)
    {
        choice.render (pos, until);
        while (pos < until)
        {
            const int m = juce::jmin (until - pos, 256);
            engine.process (L + pos, R + pos, m);
            nerves.push (L + pos, R + pos, m);
            const auto& mt = engine.meter();
            clip = juce::jmax (clip, mt.clip);
            for (int k = 0; k < NUM_PANIC; ++k)
                if (mt.panicLive[k] > livePeak[k].load (std::memory_order_relaxed)) livePeak[k].store (mt.panicLive[k], std::memory_order_relaxed);
            pos += m;
        }
    };
    for (const auto meta : midi)
    {
        render (juce::jlimit (0, n, meta.samplePosition));
        const auto m = meta.getMessage();
        if (m.isNoteOn())        choice.noteOn(), engine.noteOn (m.getNoteNumber(), m.getFloatVelocity());
        else if (m.isNoteOff())  { engine.noteOff (m.getNoteNumber()); if (old && choice.newNote) old->noteOff (m.getNoteNumber()); }
        else if (m.isPitchWheel()) { const float b = juce::jlimit (-1.f, 1.f, ((float) m.getPitchWheelValue() - 8192.f) / 8191.f); bendNow = b; engine.pitchBend (b); if (old) old->pitchBend (b); midiLearn.refuse (128); }
        else if (m.isAllNotesOff() || m.isAllSoundOff()) { if (old) old->allNotesOff(); pedal = false; engine.allNotesOff(); bendNow = 0.f; wheelNow = 0.f; midiLearn.refuse (m.getControllerNumber()); }
        else if (m.isController())
        {
            const int cc = m.getControllerNumber();
            const float v = (float) m.getControllerValue() / 127.f;
            const int pi = midiLearn.onCc (cc, learnIds.size());
            if (pi >= 0) { if (auto* prm = apvts.getParameter (learnIds[pi])) prm->setValueNotifyingHost (fromController (pi, m.getControllerValue())); }
            else if (cc == 1)  { wheelNow = v; engine.modWheel (v); if (old) old->modWheel (v); }
            else if (cc == 64) { pedal = m.getControllerValue() >= 64; engine.sustain (pedal); if (old) old->sustain (pedal); }
        }
        else if (m.isChannelPressure() || m.isAftertouch()) midiLearn.refuse (129);
    }
    render (n);
    choice.add (L, R, n, rate, 1.5);
    if (clip > clipPeak.load()) clipPeak = clip;

    //  the shared rack, after the instrument
    bwfx_juce::pushMacros (bwfxRack, apvts);
    for (int at = 0; at < n; at += maxBlock)
    {
        const int m = juce::jmin (maxBlock, n - at);
        bwfxRack.setTransport (bpm, rolling ? ppq + at / rate * bpm / 60.0 : -1.0, rolling);
        bwfxRack.process (L + at, R + at, m);
    }

    if (change.load() != 0 || fade < 1.f || hush > 0)
    {
        const float step = 1.f / (float) (rate * 0.008);
        for (int i = 0; i < n; ++i)
        {
            if (change.load (std::memory_order_relaxed) != 0) fade = juce::jmax (0.f, fade - step);
            else if (hush > 0) --hush;
            else fade = juce::jmin (1.f, fade + step);
            const float g = fade * fade * (3.f - 2.f * fade);
            L[i] *= g; R[i] *= g;
        }
    }

    float pk = 0.f;
    for (int i = 0; i < n; ++i) pk = juce::jmax (pk, std::abs (L[i]), std::abs (R[i]));
    if (! std::isfinite (pk) || pk > 1.0e4f)            // nothing that is not a sound may reach a loudspeaker
    {
        buffer.clear(); engine.reset(); choice.stop(); bwfxRack.prepare (rate, maxBlock); pk = 0.f;
    }
    if (pk > outPeak.load()) outPeak = pk;
}

//==============================================================================
void AngstAudioProcessor::setParamById (const juce::String& id, float value, bool fromUi)
{
    if (! std::isfinite (value)) return;
    if (auto* p = apvts.getParameter (id))
    {
        p->setValueNotifyingHost (p->convertTo0to1 (value));
        if (fromUi)
        {
            //  what was STORED (a choice is rounded on the way in), not what was asked for
            const int i = ids.indexOf (id);
            if (i >= 0) lastSent[(size_t) i] = raw[(size_t) i]->load();
        }
    }
}

std::vector<float> AngstAudioProcessor::currentValues() const
{
    std::vector<float> v;
    for (auto* r : raw) v.push_back (r->load());
    return v;
}

std::vector<float> AngstAudioProcessor::factoryValues (int index) const
{
    std::vector<float> v;
    for (int i = 0; i < NUM_PARAMS; ++i) v.push_back ((SPECS[i].flags & F_NOSTORE) ? raw[(size_t) i]->load() : SPECS[i].def);
    const Preset& p = preset (index);
    for (int k = 0; k < p.count; ++k) v[(size_t) p.values[k].param] = p.values[k].value;
    v[(size_t) p_trim] = p.trimDb;
    return v;
}

void AngstAudioProcessor::applyValues (const std::vector<float>& v)
{
    for (int i = 0; i < NUM_PARAMS; ++i)
        if (auto* p = apvts.getParameter (ids[i]))
            if (std::abs (raw[(size_t) i]->load() - v[(size_t) i]) > 1.0e-7f) p->setValueNotifyingHost (p->convertTo0to1 (v[(size_t) i]));
    loaded = currentValues();
}

//============================================================================== MORPH
float AngstAudioProcessor::morphed (const MorphTo& to, int i, float a, float t) const
{
    const auto& s = SPECS[i];
    if (! to.on || t <= 0.f || (s.flags & F_NOSTORE)) return a;
    const float b = to.v[(size_t) i];
    if (t >= 1.f || a == b) return b;
    if (s.kind == K_CHOICE || s.kind == K_INT || s.kind == K_ONOFF) return t < soundmorph::turnAt (s.id) ? a : b;
    const float x = valueToNorm (i, a);
    return normToValue (i, x + (valueToNorm (i, b) - x) * t);
}

std::vector<float> AngstAudioProcessor::heardValues() const
{
    std::vector<float> v; const float t = raw[(size_t) p_morph]->load();
    for (int i = 0; i < NUM_PARAMS; ++i) v.push_back (morphed (morphTo, i, raw[(size_t) i]->load(), t));
    return v;
}

juce::var AngstAudioProcessor::factoryJson (int index) const
{
    auto* o = new juce::DynamicObject(); auto* pv = new juce::DynamicObject();
    const auto v = factoryValues (index);
    for (int i = 0; i < NUM_PARAMS; ++i) if ((SPECS[i].flags & F_NOSTORE) == 0) pv->setProperty (ids[i], v[(size_t) i]);
    o->setProperty ("params", juce::var (pv));
    return juce::var (o);
}

void AngstAudioProcessor::setMorphTo (const juce::var& v, const juce::String& kind, int index, const juce::String& name, const juce::String& group, const juce::String& file)
{
    morphJson = v; morphTo.on = true;
    for (int i = 0; i < NUM_PARAMS; ++i) morphTo.v[(size_t) i] = SPECS[i].def;         // as a sound file is read: what it does not name is at its default
    if (auto* o = v.getProperty ("params", juce::var()).getDynamicObject())
        for (auto& kv : o->getProperties())
            if (const int i = ids.indexOf (kv.name.toString()); i >= 0 && std::isfinite ((double) kv.value)) morphTo.v[(size_t) i] = normToValue (i, valueToNorm (i, (float) (double) kv.value));
    rackMorph.setTarget (v.getProperty ("bwfx", juce::var ("")).toString());
    morphSound = {}; morphSound.kind = kind; morphSound.index = index; morphSound.name = name; morphSound.group = group; morphSound.file = file;
    handMorphTo(); emitMorph();
}

void AngstAudioProcessor::setMorphToFactory (int index)
{
    index = juce::jlimit (0, numPresets() - 1, index);
    setMorphTo (factoryJson (index), "factory", index, preset (index).name, preset (index).group, {});
}

bool AngstAudioProcessor::setMorphToUser (const juce::String& fileName)
{
    const auto f = patchFolder().getChildFile (juce::File::createLegalFileName (fileName));
    const auto v = juce::JSON::parse (f.loadFileAsString());
    if (! v.isObject() || v.getProperty ("app", "").toString() != "angst") { notice ("That file is not an Angst sound"); return false; }
    setMorphTo (v, "user", 0, v.getProperty ("name", f.getFileNameWithoutExtension()).toString(), "YOURS", f.getFileName());
    return true;
}

void AngstAudioProcessor::clearMorphTo()
{
    morphTo.on = false; morphJson = juce::var(); morphSound = {}; morphSound.kind = "none";
    rackMorph.setTarget ({});
    handMorphTo(); emitMorph();
}

//  A new sound to go to is a jump while MORPH is up: through the same fade as a change of sound
void AngstAudioProcessor::handMorphTo()
{
    const bool heard = raw[(size_t) p_morph]->load() > 0.f;
    if (heard) beginChange();
    { const juce::SpinLock::ScopedLockType l (morphLock); morphNew = morphTo; morphDirty.store (true, std::memory_order_release); }
    if (heard) endChange();
}

//  the page draws where each knob is on the way, by the same rule
void AngstAudioProcessor::emitMorph()
{
    if (! emitToUi) return;
    auto* o = new juce::DynamicObject();
    o->setProperty ("on", morphTo.on); o->setProperty ("kind", morphSound.kind); o->setProperty ("index", morphSound.index);
    o->setProperty ("name", morphSound.name); o->setProperty ("group", morphSound.group); o->setProperty ("file", morphSound.file);
    auto* v = new juce::DynamicObject();
    if (morphTo.on) for (int i = 0; i < NUM_PARAMS; ++i) if ((SPECS[i].flags & F_NOSTORE) == 0) v->setProperty (ids[i], morphTo.v[(size_t) i]);
    o->setProperty ("v", juce::var (v));
    emitToUi ("morph", juce::var (o));
}

void AngstAudioProcessor::beginChange()
{
    for (;;)
    {
        int t = change.load();
        if (t == 1 || (t != 3 && change.compare_exchange_strong (t, 1))) break;
        juce::Thread::yield();                          // the audio thread is changing the sound just now
    }
    followSound();
}
void AngstAudioProcessor::endChange() { change.store (2, std::memory_order_release); }

//============================================================================== SOUND
void AngstAudioProcessor::setSoundParam (int value)
{
    choice.want = value;
    if (auto* p = apvts.getParameter ("sound"); choice.now() != value) p->setValueNotifyingHost (p->convertTo0to1 ((float) value));
}

void AngstAudioProcessor::followSound()
{
    if (choice.count.load() == choice.done) return;
    tree.drop();
    {
        const juce::SpinLock::ScopedLockType sl (choice.lock);
        choice.done = choice.count.load();
        const int index = choice.index.load();
        describeFactory (index);
        choice.want = index + 1;
        const auto& r = choice.ready[(size_t) index];
        //  quietly: told to the host as touches, they would end its automation of these parameters
        for (int i = 0; i < NUM_PARAMS; ++i)
        {
            if (choice.players[(size_t) i]) continue;
            loaded[(size_t) i] = r[(size_t) i];
            if (! juce::exactlyEqual (raw[(size_t) i]->load(), choice.at[i].load())) continue;
            auto* p = apvts.getParameter (ids[i]);
            static_cast<juce::AudioProcessorParameter*> (p)->setValue (p->convertTo0to1 (r[(size_t) i]));
            raw[(size_t) i]->store (r[(size_t) i]);
            apvts.state.getChildWithProperty ("id", ids[i]).setProperty ("value", r[(size_t) i], nullptr);
        }
    }
    emitSound();
    updateHostDisplay (ChangeDetails().withProgramChanged (true));      // the host reads the values again
}

void AngstAudioProcessor::describeFactory (int index)
{
    const Preset& p = preset (index);
    sound.kind = "factory"; sound.index = index; sound.file = {};
    sound.name = p.name; sound.group = p.group; sound.about = p.about;
    wasEdited = false;
}

//  a sound of one's own, in a project or an undo step: its file may be gone by now
void AngstAudioProcessor::describeUser (const juce::String& name, const juce::String& file)
{
    const bool there = file.isNotEmpty() && patchFolder().getChildFile (juce::File::createLegalFileName (file)).existsAsFile();
    sound = {}; sound.kind = there ? "user" : "none"; sound.name = name; sound.file = there ? file : juce::String();
    sound.group = there ? "YOURS" : ""; sound.about = there ? "Your own sound." : "The file of this sound is not in your folder. What you hear is still here: SAVE keeps it.";
    wasEdited = ! there;
}

void AngstAudioProcessor::fillChoice()
{
    choice.param = apvts.getRawParameterValue ("sound");
    for (int i = 0; i < NUM_PARAMS; ++i) choice.players[(size_t) i] = (SPECS[i].flags & F_NOSTORE) != 0;
    for (int k = 0; k < numPresets(); ++k)
    {
        const auto v = factoryValues (k); std::array<float, NUM_PARAMS> r {};
        for (int i = 0; i < NUM_PARAMS; ++i)            // as the parameter can hold it: the same to the last digit from the panel and from the host
        { auto* p = apvts.getParameter (ids[i]); float x = v[(size_t) i]; for (int q = 0; q < 2; ++q) x = p->convertFrom0to1 (p->convertTo0to1 (x)); r[(size_t) i] = x; }
        choice.ready.push_back (r);
    }
}

void AngstAudioProcessor::loadFactory (int index)
{
    index = juce::jlimit (0, numPresets() - 1, index);
    beginChange();
    applyValues (factoryValues (index));
    setSoundParam (index + 1);
    rackMorph.setOwn ("");                             // a sound brings its own rack; a factory sound has none
    endChange();
    describeFactory (index);
    emitSound();
    emitBwfx();
}

//==============================================================================
juce::PropertiesFile& AngstAudioProcessor::settings()
{
    if (props == nullptr)
    {
        juce::PropertiesFile::Options o;
        o.applicationName = "Angst"; o.filenameSuffix = "settings"; o.folderName = "Brokild"; o.osxLibrarySubFolder = "Application Support";
        props = patchFolderOverride != juce::File()
              ? std::make_unique<juce::PropertiesFile> (patchFolderOverride.getSiblingFile ("Angst.settings"), o)
              : std::make_unique<juce::PropertiesFile> (o);
    }
    return *props;
}

juce::File AngstAudioProcessor::patchFolder()
{
    if (patchFolderOverride != juce::File()) { patchFolderOverride.createDirectory(); return patchFolderOverride; }
    return brokild::housePatchFolder ("Angst");
}

/*  MUTATE: the sound in the tree is a whole sound, as SAVE writes it, rack and all; the kids differ in its values  */
void AngstAudioProcessor::setUpTree()
{
    tree.breeder = std::make_shared<an::Breeder>();
    tree.take = [this] { return soundJson (sound.name); };
    tree.load = [this] (const juce::var& v) { applySoundJson (v, soundValue()); };
    tree.read = [this] (const juce::var& v)
    {
        mutate::Sound s; for (int i = 0; i < NUM_PARAMS; ++i) s.v.push_back (SPECS[i].def);
        if (auto* q = v.getProperty ("params", juce::var()).getDynamicObject()) for (auto& kv : q->getProperties()) if (const int i = ids.indexOf (kv.name.toString()); i >= 0) s.v[(size_t) i] = (float) (double) kv.value;
        return s;
    };
    tree.write = [this] (const mutate::Sound& s, const juce::var& parent)
    {
        auto v = parent.clone(); auto* pv = new juce::DynamicObject();
        for (int i = 0; i < NUM_PARAMS; ++i) if ((SPECS[i].flags & F_NOSTORE) == 0) pv->setProperty (ids[i], s.v[(size_t) i]);
        v.getDynamicObject()->setProperty ("params", juce::var (pv)); return v;
    };
    tree.emit = [this] (const juce::var& v) { if (emitToUi) emitToUi ("mutate", v); };
}

juce::var AngstAudioProcessor::soundJson (const juce::String& name)
{
    auto* o = new juce::DynamicObject();
    o->setProperty ("app", "angst");
    o->setProperty ("build", AN_BUILD_ID);
    o->setProperty ("name", name);
    auto* pv = new juce::DynamicObject();
    for (int i = 0; i < NUM_PARAMS; ++i)
        if ((SPECS[i].flags & F_NOSTORE) == 0) pv->setProperty (ids[i], raw[(size_t) i]->load());
    o->setProperty ("params", juce::var (pv));
    o->setProperty ("bwfx", rackMorph.own());
    return juce::var (o);
}

void AngstAudioProcessor::applySoundJson (const juce::var& v, int soundParam)
{
    //  a sound written before a parameter existed leaves it at its default, not at whatever was there
    std::vector<float> d;
    for (int i = 0; i < NUM_PARAMS; ++i) d.push_back ((SPECS[i].flags & F_NOSTORE) ? raw[(size_t) i]->load() : SPECS[i].def);
    if (auto* o = v.getProperty ("params", juce::var()).getDynamicObject())
        for (auto& kv : o->getProperties())
        {
            const int i = ids.indexOf (kv.name.toString());
            const float x = (float) (double) kv.value;
            if (i >= 0 && (SPECS[i].flags & F_NOSTORE) == 0 && std::isfinite (x)) d[(size_t) i] = x;
        }
    beginChange();
    applyValues (d);
    setSoundParam (soundParam);
    rackMorph.setOwn (v.getProperty ("bwfx", juce::var ("")).toString());
    endChange();
    emitBwfx();
}

juce::StringArray AngstAudioProcessor::userSoundFiles()
{
    juce::StringArray a;
    for (const auto& f : patchFolder().findChildFiles (juce::File::findFiles, false, "*.json")) a.add (f.getFileName());
    a.sortNatural();
    return a;
}

bool AngstAudioProcessor::saveUserSound (const juce::String& wanted)
{
    const auto name = wanted.trim().substring (0, 40);
    const auto legal = juce::File::createLegalFileName (name).trim();
    if (legal.isEmpty()) { notice ("Give the sound a name first"); return false; }
    //  the sound of that name is replaced, whatever its file is called; a file that holds ANOTHER name ("A/B" and "AB" both
    //  become AB.json) is never written over
    juce::File f;
    for (const auto& file : userSoundFiles())
    {
        const auto v = juce::JSON::parse (patchFolder().getChildFile (file).loadFileAsString());
        if (v.isObject() && v.getProperty ("app", "").toString() == "angst"
            && v.getProperty ("name", file.upToLastOccurrenceOf (".", false, false)).toString().equalsIgnoreCase (name)) { f = patchFolder().getChildFile (file); break; }
    }
    if (f == juce::File()) f = patchFolder().getNonexistentChildFile (legal, ".json", true);
    if (! f.replaceWithText (juce::JSON::toString (soundJson (name), false))) { notice ("Could not write " + f.getFullPathName()); return false; }
    followSound(); setSoundParam (0);
    sound = {}; sound.kind = "user"; sound.name = name; sound.group = "YOURS"; sound.file = f.getFileName(); sound.about = "Your own sound.";
    loaded = currentValues(); wasEdited = false;
    emitUserList(); emitSound();
    notice ("Saved " + name);
    return true;
}

bool AngstAudioProcessor::loadUserSound (const juce::String& fileName)
{
    const auto f = patchFolder().getChildFile (juce::File::createLegalFileName (fileName));
    const auto v = juce::JSON::parse (f.loadFileAsString());
    if (! v.isObject() || v.getProperty ("app", "").toString() != "angst") { notice ("That file is not an Angst sound"); return false; }
    applySoundJson (v, 0);
    sound = {}; sound.kind = "user"; sound.name = v.getProperty ("name", f.getFileNameWithoutExtension()).toString();
    sound.group = "YOURS"; sound.file = f.getFileName(); sound.about = "Your own sound."; wasEdited = false;
    emitSound();
    return true;
}

//  a deleted sound goes into the Deleted folder, which the list does not look into
bool AngstAudioProcessor::deleteUserSound (const juce::String& fileName)
{
    const auto f = patchFolder().getChildFile (juce::File::createLegalFileName (fileName));
    if (! f.existsAsFile()) return false;
    const auto bin = patchFolder().getChildFile ("Deleted");
    bin.createDirectory();
    const bool ok = f.moveFileTo (bin.getNonexistentChildFile (f.getFileNameWithoutExtension(), ".json", false));
    notice (ok ? "Moved to the Deleted folder" : "Could not move the file");
    if (ok && sound.kind == "user" && sound.file.equalsIgnoreCase (f.getFileName()))
    {   //  it goes on sounding, but it is no sound of the list any more
        sound = {}; sound.kind = "none"; sound.name = "NOT SAVED"; sound.about = "Its file was deleted. What you hear is still here: SAVE keeps it.";
        wasEdited = true; emitSound();
    }
    emitUserList();
    return ok;
}

//==============================================================================
void AngstAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    followSound();
    if (auto xml = apvts.copyState().createXml())
    {
        for (auto* c : xml->getChildIterator())         // a held button is not something to save
            if (c->getStringAttribute ("id") == "attack") c->setAttribute ("value", 0.0);
        xml->setAttribute ("bwfx", rackMorph.own());
        xml->setAttribute ("ccmap", midiLearn.toString (learnIds));
        if (morphTo.on)
        {
            xml->setAttribute ("morphKind", morphSound.kind); xml->setAttribute ("morphIndex", morphSound.index); xml->setAttribute ("morphName", morphSound.name);
            xml->setAttribute ("morphGroup", morphSound.group); xml->setAttribute ("morphFile", morphSound.file);
            xml->setAttribute ("morphSound", juce::JSON::toString (morphJson, true));       // whole: its file may be gone by then
        }
        xml->setAttribute ("soundKind", sound.kind);
        xml->setAttribute ("soundIndex", sound.index);
        xml->setAttribute ("soundName", sound.name);
        xml->setAttribute ("soundFile", sound.file);
        xml->setAttribute ("build", AN_BUILD_ID);
        copyXmlToBinary (*xml, dest);
    }
}

void AngstAudioProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
    tree.drop();
    const auto rack = xml->getStringAttribute ("bwfx");
    midiLearn.fromString (xml->getStringAttribute ("ccmap"), learnIds);
    const auto kind = xml->getStringAttribute ("soundKind", "factory"), name = xml->getStringAttribute ("soundName"), file = xml->getStringAttribute ("soundFile");
    int index = xml->getIntAttribute ("soundIndex", 0);
    const auto mKind = xml->getStringAttribute ("morphKind"), mName = xml->getStringAttribute ("morphName"), mGroup = xml->getStringAttribute ("morphGroup"), mFile = xml->getStringAttribute ("morphFile");
    const auto mSound = juce::JSON::parse (xml->getStringAttribute ("morphSound")); const int mIndex = xml->getIntAttribute ("morphIndex", 0);
    for (auto* a : { "morphKind", "morphIndex", "morphName", "morphGroup", "morphFile", "morphSound" }) xml->removeAttribute (a);
    for (auto* a : { "bwfx", "ccmap", "soundKind", "soundIndex", "soundName", "soundFile", "build" }) xml->removeAttribute (a);

    //  a project from before a parameter existed gets its default, not whatever was there
    for (int i = 0; i < NUM_PARAMS; ++i)
        if (xml->getChildByAttribute ("id", ids[i]) == nullptr)
        {
            auto* c = xml->createNewChildElement ("PARAM");
            c->setAttribute ("id", ids[i]); c->setAttribute ("value", SPECS[i].def);
        }

    if (kind == "factory")
    {
        for (int i = 0; i < numPresets(); ++i) if (name == preset (i).name) index = i;     // the bank may have been re-ordered since
        index = juce::jlimit (0, numPresets() - 1, index);
    }
    auto* which = xml->getChildByAttribute ("id", "sound");
    if (which == nullptr) { which = xml->createNewChildElement ("PARAM"); which->setAttribute ("id", "sound"); }
    which->setAttribute ("value", kind == "factory" ? index + 1 : 0);

    beginChange();
    choice.want = kind == "factory" ? index + 1 : 0;
    apvts.replaceState (juce::ValueTree::fromXml (*xml));
    setParamById ("attack", 0.f, false);
    rackMorph.setOwn (rack);
    if (mSound.isObject()) setMorphTo (mSound, mKind, mIndex, mName, mGroup, mFile); else clearMorphTo();
    endChange();

    loaded = currentValues();
    if (kind == "factory")
    {
        //  found by name: the bank may have been re-ordered since
        for (int i = 0; i < numPresets(); ++i) if (name == preset (i).name) index = i;
        index = juce::jlimit (0, numPresets() - 1, index);
        describeFactory (index);
        loaded = factoryValues (index);
    }
    else describeUser (name, file);
    uiHasState = false;                                 // the panel is told everything again
}

juce::AudioProcessorEditor* AngstAudioProcessor::createEditor() { return new AngstAudioProcessorEditor (*this); }

//==============================================================================
void AngstAudioProcessor::notice (const juce::String& m) { if (emitToUi) emitToUi ("notice", m); }
void AngstAudioProcessor::emitBwfx() { if (emitToUi) rackMorph.edit ([this] { emitToUi ("bwfx", bwfx_juce::stateVar (bwfxRack)); }); }

void AngstAudioProcessor::emitSound()
{
    if (! emitToUi) return;
    auto* o = new juce::DynamicObject();
    o->setProperty ("kind", sound.kind);   o->setProperty ("index", sound.index);
    o->setProperty ("name", sound.name);   o->setProperty ("group", sound.group);
    o->setProperty ("about", sound.about); o->setProperty ("file", sound.file);
    o->setProperty ("edited", wasEdited);
    juce::Array<juce::var> a;
    for (auto v : loaded) a.add (v);
    o->setProperty ("loaded", a);
    emitToUi ("sound", juce::var (o));
}

void AngstAudioProcessor::emitUserList()
{
    if (! emitToUi) return;
    juce::Array<juce::var> a;
    for (const auto& file : userSoundFiles())
    {
        const auto v = juce::JSON::parse (patchFolder().getChildFile (file).loadFileAsString());
        if (! v.isObject() || v.getProperty ("app", "").toString() != "angst") continue;
        auto* o = new juce::DynamicObject();
        o->setProperty ("file", file);
        o->setProperty ("name", v.getProperty ("name", file.upToLastOccurrenceOf (".", false, false)));
        a.add (juce::var (o));
    }
    emitToUi ("userSounds", juce::var (a));
}

//  Two readouts depend on a neighbour: RATE on a fast RANGE is a speed in that stage, and B PITCH multiplies the clicks
//  when B is on the beat (the engine: +1..+7 = x2..x8, below zero it divides).
juce::String AngstAudioProcessor::textNow (int i) const
{
    const float v = raw[(size_t) i]->load();
    const auto now = [this] (int k) { return (int) std::lround (raw[(size_t) k]->load()); };
    if (i == p_lfo1_rate && now (p_lfo1_sync) == 0) return shown (i, lfoHz (now (p_lfo1_range), v));
    if (i == p_lfo2_rate && now (p_lfo2_sync) == 0) return shown (i, lfoHz (now (p_lfo2_range), v));
    if (i == p_b_pitch && now (p_b_beat) > 0)
    {
        const int n = (int) std::lround (v);
        return n >= 0 ? "x" + juce::String (juce::jmin (1 + n, 8)) : "/" + juce::String (juce::jmin (1 - n, 8));
    }
    return shown (i, v);
}

void AngstAudioProcessor::emitInitialState()
{
    if (! emitToUi) return;
    auto* o = new juce::DynamicObject();
    o->setProperty ("build", AN_BUILD_ID);
    o->setProperty ("prefs", settings().getValue ("prefs"));     // the player's own: skins, hints; never in a sound or a project
    juce::Array<juce::var> ps;
    for (int i = 0; i < NUM_PARAMS; ++i)
    {
        const Spec& s = SPECS[i];
        auto* e = new juce::DynamicObject();
        e->setProperty ("id", s.id);   e->setProperty ("name", s.name); e->setProperty ("group", s.group);
        e->setProperty ("kind", s.kind); e->setProperty ("lo", s.lo);   e->setProperty ("hi", s.hi);
        e->setProperty ("def", s.def); e->setProperty ("flags", s.flags); e->setProperty ("hint", s.hint);
        if (s.choices != nullptr) e->setProperty ("choices", s.choices);
        const float v = raw[(size_t) i]->load();
        e->setProperty ("v", v);
        lastText[(size_t) i] = textNow (i);
        e->setProperty ("text", lastText[(size_t) i]);
        lastSent[(size_t) i] = v;
        ps.add (juce::var (e));
    }
    o->setProperty ("params", ps);
    //  the ends of each LFO RANGE, from the engine's own law; between them RATE goes evenly in octaves
    juce::Array<juce::var> st;
    for (int r = 0; r <= (int) SPECS[p_lfo1_range].hi; ++r) st.add (juce::Array<juce::var> { lfoHz (r, SPECS[p_lfo1_rate].lo), lfoHz (r, SPECS[p_lfo1_rate].hi) });
    o->setProperty ("stages", st);
    juce::Array<juce::var> fs;
    for (int i = 0; i < numPresets(); ++i)
    {
        auto* e = new juce::DynamicObject();
        e->setProperty ("name", preset (i).name); e->setProperty ("group", preset (i).group); e->setProperty ("about", preset (i).about);
        fs.add (juce::var (e));
    }
    o->setProperty ("factory", fs);
    //  the pictures that replace the drawn panel parts (docs/PANEL-PARTS.md)
    juce::Array<juce::var> dec;
    for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
    {
        const juce::String f (BinaryData::originalFilenames[i]);
        if (f.endsWithIgnoreCase (".png") && f != "name.png") dec.add (f.dropLastCharacters (4));
    }
    o->setProperty ("decals", dec);
    emitToUi ("initialState", juce::var (o));
    emitMorph();
    emitSound();
    emitBwfx();
    emitUserList();
    midiLearn.dirty = true;
    meterIdle = false;
    stillOf.clear();
}

//  a value the panel did not move itself - host, MIDI, a sound - still moves the control
void AngstAudioProcessor::emitParamEcho()
{
    if (auto u = midiLearn.takeUpdate (learnIds); u.isObject()) emitToUi ("ccmap", u);
    if (const int no = midiLearn.takeRefused(); no >= 0) emitToUi ("learnNo", MidiLearn::refusedName (no));
    //  a macro moved by the host or by a controller moves on the rack's page as well
    bool macros = false;
    for (int i = 0; i < bwfx::kMacros; ++i) { const float v = apvts.getRawParameterValue (bwfx_juce::macroParamId (i))->load(); if (std::abs (v - lastMacro[i]) > 1.0e-6f) { lastMacro[i] = v; macros = true; } }
    if (macros) { juce::Array<juce::var> a; for (float v : lastMacro) a.add (v); emitToUi ("macros", juce::var (a)); }
    juce::DynamicObject::Ptr o = new juce::DynamicObject();
    int changed = 0; bool edited = sound.kind == "none";
    for (int i = 0; i < NUM_PARAMS; ++i)
    {
        const float v = raw[(size_t) i]->load();
        if (std::abs (v - lastSent[(size_t) i]) > 1.0e-6f) { lastSent[(size_t) i] = v; o->setProperty (ids[i], v); ++changed; }
        if ((SPECS[i].flags & F_NOSTORE) == 0 && std::abs (valueToNorm (i, v) - valueToNorm (i, loaded[(size_t) i])) > 5.0e-4f) edited = true;
    }
    if (changed > 0) emitToUi ("hostParam", juce::var (o.get()));
    //  the printed values come from the engine for every move, the panel's own as well
    juce::DynamicObject::Ptr tx = new juce::DynamicObject();
    for (int i = 0; i < NUM_PARAMS; ++i)
    {
        const auto t = textNow (i);
        if (t != lastText[(size_t) i]) { lastText[(size_t) i] = t; tx->setProperty (ids[i], t); }
    }
    if (tx->getProperties().size() > 0) emitToUi ("texts", juce::var (tx.get()));
    if (edited != wasEdited) { wasEdited = edited; emitToUi ("edited", edited); }
}

void AngstAudioProcessor::emitMeter()
{
    const Meter& m = engine().meter();
    const float pk = outPeak.exchange (0.f), clip = clipPeak.exchange (0.f);
    float live[NUM_PANIC]; bool any = false;
    for (int k = 0; k < NUM_PANIC; ++k) { live[k] = livePeak[k].exchange (0.f); any = any || live[k] > 0.f; }
    if (m.note >= 0) lastNote = m.note;
    const bool idle = pk < 1.0e-5f && m.note < 0 && m.attack <= 0.f && ! any && std::abs (bendNow.load()) < 1e-4f && wheelNow.load() <= 0.f;
    if (idle && meterIdle) return;                      // silent and untouched: the panel has nothing to move
    meterIdle = idle;

    auto* o = new juce::DynamicObject();
    o->setProperty ("pk", pk);        o->setProperty ("core", m.core);  o->setProperty ("up", m.upper);
    o->setProperty ("drv", m.drive);  o->setProperty ("env", m.env);    o->setProperty ("fe", m.filterEnv);
    o->setProperty ("cut", m.cutoffHz); o->setProperty ("glue", m.glueDb); o->setProperty ("clip", clip);
    o->setProperty ("att", m.attack); o->setProperty ("note", m.note);
    o->setProperty ("bend", bendNow.load()); o->setProperty ("wheel", wheelNow.load());
    juce::Array<juce::var> p, l;
    for (int k = 0; k < NUM_PANIC; ++k) { p.add (m.panic[k]); l.add (live[k]); }
    o->setProperty ("panic", p); o->setProperty ("live", l);
    if (m.note >= 0 && pk > 1.0e-4f)
    {
        const float mt = raw[(size_t) p_morph]->load();
        const double semis = m.note + 12.0 * std::lround (morphed (morphTo, p_octave, raw[(size_t) p_octave]->load(), mt)) - 12.0 * std::lround (morphed (morphTo, p_core_oct, raw[(size_t) p_core_oct]->load(), mt))
                           + bendNow.load() * raw[p_bend_range]->load();
        nerves.analyse (440.0 * std::pow (2.0, (semis - 69.0) / 12.0), raw[p_glide]->load() > 0.00501f ? 12.0 : 1.0, frame);
        if (frame.ok)
        {
            o->setProperty ("hz", frame.hz); o->setProperty ("amp", frame.amp);
            juce::Array<juce::var> u; u.ensureStorageAllocated (NerveScope::POINTS);
            for (float x : frame.upper) u.add ((int) std::lround (juce::jlimit (-2.f, 2.f, x) * 1000.f));
            o->setProperty ("upper", u);
        }
    }
    else nerves.forget();
    emitToUi ("meter", juce::var (o));
}

//  silent: the shape the present settings would give, made once for each change of them
void AngstAudioProcessor::emitStill()
{
    if (! meterIdle || tickCount % 4 != 0) return;
    const auto now = heardValues();                     // (on the way to another sound: the shape it has there)
    if (now == stillOf && stillNote == lastNote) return;
    stillOf = now; stillNote = lastNote;
    still.make (now, lastNote, stillFrame);
    auto* o = new juce::DynamicObject();
    o->setProperty ("note", lastNote); o->setProperty ("hz", still.hz); o->setProperty ("amp", stillFrame.ok ? stillFrame.amp : 0.f);
    juce::Array<juce::var> u;
    for (float x : stillFrame.upper) u.add (stillFrame.ok ? (int) std::lround (juce::jlimit (-2.f, 2.f, x) * 1000.f) : 0);
    o->setProperty ("upper", u);
    emitToUi ("still", juce::var (o));
}

void AngstAudioProcessor::timerCallback()
{
    if (change.load() == 0) followSound();
    ++tickCount;
    if (! isNonRealtime()) { rackMorph.tick (morphTo.on ? raw[(size_t) p_morph]->load() : 0.f); if (tickCount % 2 == 0) bwfxRack.service(); }
    if (! emitToUi) return;
    if (! uiHasState.load()) { if (tickCount % 5 == 0) emitInitialState(); return; }
    tree.tick();
    emitParamEcho();
    emitMeter();
    emitStill();
}

//==============================================================================
void AngstAudioProcessor::uiMidiMessage (juce::MidiMessage m)
{
    if (! uiMidiReady) return;
    m.setTimeStamp (juce::Time::getMillisecondCounterHiRes() * 0.001);
    uiMidi.addMessageToQueue (m);
}

void AngstAudioProcessor::uiClosed()
{
    tree.cancel();                          // nothing was kept
    for (int n : uiNotes) uiMidiMessage (juce::MidiMessage::noteOff (1, n));
    uiNotes.clear();
    if (uiAttack) { setParamById ("attack", 0.f, false); if (auto* p = apvts.getParameter ("attack")) p->endChangeGesture(); }
    uiAttack = false;
    midiLearn.learnIdx = -1;
    uiHasState = false;
}

void AngstAudioProcessor::handleUiMessage (const juce::var& msg)
{
    auto* o = msg.getDynamicObject();
    if (o == nullptr) return;
    if (change.load() == 0) followSound();
    const auto k = o->getProperty ("k").toString();
    const auto num = [o] (const char* id, double d) { return o->hasProperty (id) ? (double) o->getProperty (id) : d; };
    const auto str = [o] (const char* id) { return o->getProperty (id).toString(); };

    if (k == "hello") { uiHasState = false; tickCount = 0; emitInitialState(); return; }
    if (k == "ready") { uiHasState = true; return; }
    if (k == "prefs") { if (const auto t = str ("v"); t.length() < 4000 && juce::JSON::parse (t).isObject()) { settings().setValue ("prefs", t); settings().saveIfNeeded(); } return; }
    if (k == "size")  { if (onUiWidth) onUiWidth ((int) num ("w", 0.0)); return; }
    if (midiLearn.handleMessage (k, *o, learnIds)) return;
    if (k == "g")                                       // a touch, so the host's automation and Configure see it
    {
        const auto id = str ("id"); const bool on = (bool) o->getProperty ("on");
        if (auto* p = apvts.getParameter (id)) { if (on) p->beginChangeGesture(); else p->endChangeGesture(); }
        if (id == "attack") uiAttack = on;
        return;
    }
    if (k == "p") { setParamById (str ("id"), (float) num ("v", 0.0), true); return; }
    if (k == "n")
    {
        const int n = juce::jlimit (0, 127, (int) num ("n", 36));
        if ((bool) o->getProperty ("on")) { uiNotes.insert (n); uiMidiMessage (juce::MidiMessage::noteOn (1, n, (float) juce::jlimit (0.05, 1.0, num ("vel", 0.8)))); }
        else { uiNotes.erase (n); uiMidiMessage (juce::MidiMessage::noteOff (1, n)); }
        return;
    }
    if (k == "bend")  { uiMidiMessage (juce::MidiMessage::pitchWheel (1, juce::jlimit (0, 16383, (int) std::lround (8192.0 + 8191.0 * num ("v", 0.0))))); return; }
    if (k == "wheel") { uiMidiMessage (juce::MidiMessage::controllerEvent (1, 1, juce::jlimit (0, 127, (int) std::lround (127.0 * num ("v", 0.0))))); return; }
    if (k == "allOff")
    {
        wantAllOff = true; uiNotes.clear();
        setParamById ("attack", 0.f, false);
        return;
    }
    //  another sound is chosen: it is heard as it is.  The one MORPH goes to stays
    if (k == "factory" || k == "userLoad") setParamById ("morph", 0.f, false);
    if (tree.handle (k, *o)) return;
    if (k == "factory" || k == "userLoad" || k == "restore") tree.drop();
    if (k == "morphTo")
    {
        if (str ("kind") == "factory") setMorphToFactory ((int) num ("i", 0)); else if (str ("kind") == "user") setMorphToUser (str ("file")); else clearMorphTo();
        return;
    }
    if (k == "factory") { loadFactory ((int) num ("i", 0)); return; }
    if (k == "userLoad")   { loadUserSound (str ("file")); return; }
    if (k == "userSave")   { saveUserSound (str ("name")); return; }
    if (k == "userDelete") { deleteUserSound (str ("file")); return; }
    if (k == "userScan")   { emitUserList(); return; }
    /*  Undo across a change of sound: the whole sound as it stood is kept here under a tag the panel names.  */
    if (k == "keep" || k == "restore")
    {
        auto now = soundJson (sound.name);
        auto* s = now.getDynamicObject();
        s->setProperty ("kind", sound.kind); s->setProperty ("index", sound.index); s->setProperty ("file", sound.file);
        juce::Array<juce::var> was; for (auto v : loaded) was.add (v);
        s->setProperty ("loaded", was);
        const auto from = str ("from"), to = str ("to");
        const auto find = [this] (const juce::String& tag) { return std::find_if (undoSounds.begin(), undoSounds.end(), [&] (const auto& e) { return e.first == tag; }); };
        juce::var v; const bool have = k == "restore" && find (from) != undoSounds.end(); if (have) v = find (from)->second;
        if (to.isNotEmpty())                            // the page keeps 60 steps, each with a sound before and one after: the oldest goes
        {
            if (const auto was = find (to); was != undoSounds.end()) undoSounds.erase (was);
            undoSounds.emplace_back (to, now);
            while (undoSounds.size() > 130) undoSounds.pop_front();
        }
        if (k == "keep") return;
        if (! have) { notice ("That step is no longer kept"); return; }
        applySoundJson (v, v.getProperty ("kind", "").toString() == "factory" ? juce::jlimit (0, numPresets() - 1, (int) v.getProperty ("index", 0)) + 1 : 0);
        if (v.getProperty ("kind", "").toString() == "factory") describeFactory (juce::jlimit (0, numPresets() - 1, (int) v.getProperty ("index", 0)));
        else describeUser (v.getProperty ("name", "").toString(), v.getProperty ("file", "").toString());
        if (auto* a = v.getProperty ("loaded", juce::var()).getArray())
            if (a->size() == NUM_PARAMS) for (int i = 0; i < NUM_PARAMS; ++i) loaded[(size_t) i] = (float) (double) (*a)[i];
        emitSound();
        return;
    }
    if (k == "bwfx" && str ("op") == "macro") { const int i = (int) num ("i", 0); if (i >= 0 && i < bwfx::kMacros) lastMacro[i] = juce::jlimit (0.f, 1.f, (float) num ("v", 0.0)); }      // its own move is not sent back
    if (k == "bwfx") { bool tell = false; rackMorph.edit ([&] { tell = bwfx_juce::handleMessage (bwfxRack, apvts, msg); }); if (tell) emitBwfx(); return; }
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new AngstAudioProcessor(); }
