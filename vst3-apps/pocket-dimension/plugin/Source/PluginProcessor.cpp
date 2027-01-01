#include "PluginProcessor.h"
#include "Breeder.h"
#include "PluginEditor.h"
#include "BinaryData.h"
#include "bwfx_juce.h"
#include "brokild_paths.h"

using namespace pd;

namespace
{
    juce::String shown (int i, float v) { return juce::String (juce::CharPointer_UTF8 (formatParam (i, v).c_str())); }

    /*  The order the host lists them in.  A control surface takes the first eight by itself, so the banks are chosen for
        playing.  Appending is safe; a project finds its automation by the id, not by the place.                      */
    const char* const BANKS[] = {
        "zip", "travel", "strange", "density", "throwall", "kinship", "len", "land",
        "pamt", "camt", "famt", "lamt", "fcut", "fres", "heat", "stretch",
        "shape1", "spread1", "shape2", "ratio2", "pm12", "fold", "glev", "gdens",
        "bmix", "bsize", "life", "loose", "cling", "rift", "elev", "slev",
    };
    const char* const APP = "pocket-dimension";

    //  what a parameter holds after it was given this value: there and back in a host's 0..1, twice, costs the last digit
    float held (const juce::RangedAudioParameter& p, float v) { for (int k = 0; k < 2; ++k) v = p.convertFrom0to1 (p.convertTo0to1 (v)); return v; }

    //  what is typed in the host's own list is read as it is typed on the panel
    struct Typed : juce::AudioParameterFloat
    {
        Typed (int index, const juce::ParameterID& pid, const juce::String& name, juce::NormalisableRange<float> r, float def, const juce::AudioParameterFloatAttributes& a)
            : juce::AudioParameterFloat (pid, name, r, def, a), i (index) {}
        float getValueForText (const juce::String& t) const override { float v = get(); return readParam (i, t.toRawUTF8(), v, v) ? toNorm (i, v) : toNorm (i, get()); }
        int i;
    };
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout PocketAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    auto add = [&layout] (int i)
    {
        const Spec& s = specs()[i];
        const juce::ParameterID pid { s.id, 1 };
        if (s.kind == Kind::Choice)
        {
            juce::StringArray names;
            names.addTokens (s.choices, "|", "");
            layout.add (std::make_unique<juce::AudioParameterChoice> (pid, s.name, names, (int) std::lround (s.def),
                        juce::AudioParameterChoiceAttributes().withAutomatable (s.stage)));
        }
        else if (s.kind == Kind::Int)
            layout.add (std::make_unique<juce::AudioParameterInt> (pid, s.name, (int) s.lo, (int) s.hi, (int) std::lround (s.def),
                        juce::AudioParameterIntAttributes().withAutomatable (s.stage)
                            .withStringFromValueFunction ([i] (int v, int) { return shown (i, (float) v); })));
        else
        {
            //  the engine's own law, so 0..1 means the same to the host, to the panel and to the engine
            juce::NormalisableRange<float> range (s.lo, s.hi,
                [i] (float, float, float n) { return fromNorm (i, n); },
                [i] (float, float, float v) { return toNorm (i, v); });
            layout.add (std::make_unique<Typed> (i, pid, s.name, range, s.def,
                        juce::AudioParameterFloatAttributes().withAutomatable (s.stage)
                            .withStringFromValueFunction ([i] (float v, int) { return shown (i, v); })));
        }
    };

    std::vector<bool> done ((size_t) NUM_PARAMS, false);
    for (auto* id : BANKS)
    {
        const int i = findParam (id);
        jassert (i >= 0 && specs()[i].stage);
        if (i >= 0) { add (i); done[(size_t) i] = true; }
    }
    //  the rest of what the host is offered, the rack's five macros (its whole host surface), then what it is not
    for (int i = 0; i < NUM_PARAMS; ++i)
        if (! done[(size_t) i] && specs()[i].stage) { add (i); done[(size_t) i] = true; }
    juce::StringArray names { "YOUR OWN" };
    for (const auto& s : sounds()) names.add (s.name);
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "sound", 1 }, "SOUND", names, 1));
    bwfx_juce::addMacroParameters (layout);
    for (int i = 0; i < NUM_PARAMS; ++i)
        if (! done[(size_t) i]) add (i);
    return layout;
}

//==============================================================================
PocketAudioProcessor::PocketAudioProcessor()
    : juce::AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "POCKET", createParameterLayout())
{
    for (int i = 0; i < NUM_PARAMS; ++i)
    {
        ids.add (specs()[i].id);
        raw.push_back (apvts.getRawParameterValue (specs()[i].id));
    }
    soundRaw = apvts.getRawParameterValue ("sound");
    readyHere(); forget();
    learnIds = ids;
    for (int i = 0; i < bwfx::kMacros; ++i) learnIds.add (bwfx_juce::macroParamId (i));
    lastSent.assign ((size_t) NUM_PARAMS, -1.0e9f);
    lastText.resize ((size_t) NUM_PARAMS);
    midiLearn.clear();

    const auto dir = juce::SystemStats::getEnvironmentVariable ("POCKET_USER_DIR", {});
    if (dir.isNotEmpty()) patchFolderOverride = juce::File (dir).getChildFile ("patches");

    applyFactory (0);                                   // a new instance opens on a sound, not on a table of defaults
    heard.push_back (soundJson (sound.name));
    setUpTree();
    startTimerHz (30);
}

PocketAudioProcessor::~PocketAudioProcessor() { stopTimer(); }

void PocketAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    rate = sampleRate;
    maxBlock = juce::jmax (16, samplesPerBlock);
    { const juce::SpinLock::ScopedLockType sl (tailLock); tail = nullptr; tailing = tailGo = false; tailFade = 1.f; }
    under.setSize (2, maxBlock); ghost.setSize (2, (int) (sampleRate * 0.008) + 1); ghostAt = ghostLen = 0; otherClean = true;
    syncSound();
    if (turn.load() == 2) { live = mine; soundSeen = soundWant.load(); forget(); turn = 0; }
    giveValuesTo (*mine);
    for (auto& e : two) e.prepare (sampleRate, maxBlock);
    setLatencySamples (mine->latency());
    bwfxRack.prepare (sampleRate, maxBlock);
    uiMidi.reset (sampleRate);
    uiMidiReady = true;
    fade = 1.f; pedal = false;
}

bool PocketAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

//==============================================================================
void PocketAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();
    if (n == 0 || buffer.getNumChannels() < 2) return;
    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (1);

    if (int ready = 2; fade <= 0.f && turn.compare_exchange_strong (ready, 3))
    {
        auto* next = live.load() == &two[0] ? &two[1] : &two[0];
        next->sustain (pedal);
        live.store (next);
        forget(); soundSeen = soundWant.load(); otherClean = false;
        turn.store (0);
    }
    //  while the message thread wants the other engine for itself, nothing rings in it
    if (isNonRealtime()) tailLock.enter();
    const bool mayTail = isNonRealtime() || tailLock.tryEnter();
    struct Leave { juce::SpinLock& l; bool on; ~Leave() { if (on) l.exit(); } } leaveLock { tailLock, mayTail };
    if (const int want = (int) std::lround (soundRaw->load()); mayTail && want != soundSeen && turn.load (std::memory_order_acquire) == 0)
    {
        if (want == 0) soundSeen = 0;
        else if (isNonRealtime() ? (swapLock.enter(), true) : swapLock.tryEnter())
        {
            if (int none = 0; turn.compare_exchange_strong (none, 4)) { changeSound (want - 1); soundSeen = want; turn.store (0); }
            swapLock.exit();
        }
    }
    Engine& e = *live.load();
    Engine* const old = mayTail ? tail : nullptr;
    if (turn.load (std::memory_order_acquire) == 0) giveHeard (e);

    if (wantAllOff.exchange (false)) { if (old) old->allNotesOff(); e.allNotesOff(); bendNow = 0.f; wheelNow = 0.f; pedal = false; }

    Transport tr; double ppq = 0.0;
    if (auto* ph = getPlayHead())
        if (auto p = ph->getPosition())
        {
            if (auto b = p->getBpm()) tr.bpm = *b;
            if (auto q = p->getPpqPosition()) { ppq = *q; tr.playing = p->getIsPlaying(); }
            if (auto s = p->getTimeSignature()) tr.beatsPerBar = juce::jlimit (0.25, 64.0, 4.0 * s->numerator / juce::jmax (1, s->denominator));
            //  after a change of signature the bars no longer count from the start of the song
            if (auto b = p->getPpqPositionOfLastBarStart()) if (ppq - *b > -0.01 && ppq - *b < tr.beatsPerBar + 0.01) tr.barAt = *b;
        }
    tr.ppq = ppq;
    e.setTransport (tr);                                // before the notes: a note asks where the line is when it starts
    songBpm = tr.bpm; songRolls = tr.playing; songBar = tr.beatsPerBar; songBarAt = tr.barAt;
    e.bend (bendNow.load() * bendRange.load());
    e.wheel (wheelNow.load());
    if (old) { old->setTransport (tr); old->bend (bendNow.load() * bendRange.load()); old->wheel (wheelNow.load()); }

    if (uiMidiReady) uiMidi.removeNextBlockOfMessages (midi, n);

    int pos = 0;
    auto render = [&] (int until)
    {
        if (until > pos) e.process (L + pos, R + pos, until - pos);
        for (; pos < until;)
        {
            const int m = juce::jmin (until - pos, under.getNumSamples());
            if (old)
            {
                old->process (under.getWritePointer (0), under.getWritePointer (1), m);
                const float step = 1.f / (float) (rate * 0.008); const bool away = tailGo.load();
                for (int i = 0; i < m; ++i) { if (away) tailFade = juce::jmax (0.f, tailFade - step); const float g = tailFade * tailFade * (3.f - 2.f * tailFade); L[pos + i] += under.getSample (0, i) * g; R[pos + i] += under.getSample (1, i) * g; }
            }
            pos += m;
        }
    };
    for (const auto meta : midi)
    {
        render (juce::jlimit (0, n, meta.samplePosition));
        const auto m = meta.getMessage();
        if (m.isNoteOn())        e.noteOn (m.getNoteNumber(), m.getFloatVelocity());
        else if (m.isNoteOff())  { e.noteOff (m.getNoteNumber()); if (old) old->noteOff (m.getNoteNumber()); }
        else if (m.isPitchWheel()) { const float b = juce::jlimit (-1.f, 1.f, ((float) m.getPitchWheelValue() - 8192.f) / 8191.f); bendNow = b; e.bend (b * bendRange.load()); if (old) old->bend (b * bendRange.load()); midiLearn.refuse (128); }
        else if (m.isAllNotesOff() || m.isAllSoundOff()) { if (old) old->allNotesOff(); e.allNotesOff(); pedal = false; bendNow = 0.f; wheelNow = 0.f; e.bend (0.f); e.wheel (0.f); midiLearn.refuse (m.getControllerNumber()); }
        else if (m.isController())
        {
            const int cc = m.getControllerNumber();
            const float v = (float) m.getControllerValue() / 127.f;
            const int pi = midiLearn.onCc (cc, learnIds.size());
            if (pi >= 0) { if (auto* prm = apvts.getParameter (learnIds[pi])) prm->setValueNotifyingHost (pi < NUM_PARAMS ? fromCc (pi, m.getControllerValue()) : v); }
            else if (cc == 1)  { wheelNow = v; e.wheel (v); if (old) old->wheel (v); }
            else if (cc == 64) { pedal = m.getControllerValue() >= 64; e.sustain (pedal); if (old) old->sustain (pedal); }
        }
        else if (m.isChannelPressure() || m.isAftertouch()) midiLearn.refuse (129);
    }
    render (n);
    for (int i = 0; ghostAt < ghostLen && i < n; ++i, ++ghostAt) { L[i] += ghost.getSample (0, ghostAt); R[i] += ghost.getSample (1, ghostAt); }
    if (old && (tailFade <= 0.f || old->silent())) { old->reset(); otherClean = true; tail = nullptr; tailFade = 1.f; tailGo = false; tailing = false; }

    //  the shared rack, after the instrument
    bwfx_juce::pushMacros (bwfxRack, apvts);
    for (int at = 0; at < n; at += maxBlock)
    {
        const int m = juce::jmin (maxBlock, n - at);
        bwfxRack.setTransport (tr.bpm, tr.playing ? ppq + at / rate * tr.bpm / 60.0 : -1.0, tr.playing);
        bwfxRack.process (L + at, R + at, m);
    }

    if (turn.load() != 0 || fade < 1.f)
    {
        const float step = 1.f / (float) (rate * 0.008);
        const bool away = turn.load() != 0;
        for (int i = 0; i < n; ++i)
        {
            fade = away ? juce::jmax (0.f, fade - step) : juce::jmin (1.f, fade + step);
            const float g = fade * fade * (3.f - 2.f * fade);
            L[i] *= g; R[i] *= g;
        }
    }

    float pk = 0.f;
    for (int i = 0; i < n; ++i) pk = juce::jmax (pk, std::abs (L[i]), std::abs (R[i]));
    if (! std::isfinite (pk) || pk > 1.0e4f)            // nothing that is not a sound may reach a loudspeaker
    {
        buffer.clear(); e.reset(); if (old) old->reset(); bwfxRack.prepare (rate, maxBlock); pk = 0.f;
    }
    if (pk > outPeak.load()) outPeak = pk;
}

//==============================================================================
void PocketAudioProcessor::setParamById (const juce::String& id, float value, bool fromUi)
{
    if (! std::isfinite (value)) return;
    if (auto* p = apvts.getParameter (id))
    {
        p->setValueNotifyingHost (p->convertTo0to1 (value));
        const int i = ids.indexOf (id);
        if (fromUi && i >= 0) lastSent[(size_t) i] = raw[(size_t) i]->load();       // what was STORED, not what was asked for
    }
}

void PocketAudioProcessor::giveValuesTo (Engine& e) const { for (int i = 0; i < NUM_PARAMS; ++i) e.setParam (i, raw[(size_t) i]->load (std::memory_order_relaxed)); }

void PocketAudioProcessor::takeValuesFrom (Engine& e)
{
    for (int i = 0; i < NUM_PARAMS; ++i)
        if (auto* p = apvts.getParameter (ids[i]); p != nullptr && ! juce::exactlyEqual (raw[(size_t) i]->load(), held (*p, e.getParam (i))))
            p->setValueNotifyingHost (p->convertTo0to1 (e.getParam (i)));
    giveValuesTo (e);
}

//==============================================================================
//  the values the sound brought count until somebody moves that parameter; once moved, the parameter counts for good
void PocketAudioProcessor::giveHeard (Engine& e)
{
    for (int i = 0; i < NUM_PARAMS; ++i)
    {
        const float r = raw[(size_t) i]->load (std::memory_order_relaxed);
        const bool still = juce::exactlyEqual (r, rawAt[i].load (std::memory_order_relaxed));
        if (! still) rawAt[i].store (NAN, std::memory_order_relaxed);
        e.setParam (i, still ? given[i].load (std::memory_order_relaxed) : r);
    }
}

//  the sounds as the parameters can hold them: loaded from the panel or by the host, a sound is the same to the last digit
const std::vector<Engine::Ready>& PocketAudioProcessor::readyHere()
{
    static const std::vector<Engine::Ready> all = [this] {
        auto a = readySounds();
        for (auto& r : a) for (int i = 0; i < NUM_PARAMS; ++i) r.v[i] = held (*apvts.getParameter (ids[i]), r.v[i]);
        return a; }();
    return all;
}

void PocketAudioProcessor::changeSound (int index)
{
    auto* was = live.load(); auto* next = was == &two[0] ? &two[1] : &two[0];
    if (tail != nullptr)                                // it still rings from the change before: its last 8 ms are worked out now
    {
        const int len = ghost.getNumSamples();
        next->process (ghost.getWritePointer (0), ghost.getWritePointer (1), len);
        for (int c = 0; c < 2; ++c) for (int i = 0; i < len; ++i) { const float x = tailFade * (1.f - (float) i / (float) len); ghost.setSample (c, i, ghost.getSample (c, i) * x * x * (3.f - 2.f * x)); }
        ghostAt = 0; ghostLen = len; otherClean = false;
    }
    if (! otherClean) next->reset();
    const auto& r = readyHere()[(size_t) index];
    next->take (r);
    for (int i = 0; i < NUM_PARAMS; ++i) { given[i].store (r.v[i]); rawAt[i].store (i == P_volume ? NAN : raw[(size_t) i]->load()); }
    next->sustain (pedal);
    tail = was; tailFade = 1.f; tailGo = false; tailing = true; otherClean = false;
    live.store (next);
    autoIndex = index; ++autoCount;
}

void PocketAudioProcessor::syncSound()
{
    if (autoCount.load() == autoDone || turn.load() == 1 || turn.load() == 2) return;
    tree.drop();                                        // the host chose another sound
    if (! autoRun) leave();                             // mine is still the engine of the sound before
    {
        const juce::SpinLock::ScopedLockType sl (swapLock);
        autoDone = autoCount.load();
        mine = live.load();
        describeFactory (autoIndex.load());
        const auto& r = readyHere()[(size_t) sound.index];
        //  quietly: told to the host as touches, they would end its automation of these parameters
        for (int i = 0; i < NUM_PARAMS; ++i)
        {
            const float v = r.v[i];
            if (i == P_volume || ! juce::exactlyEqual (raw[(size_t) i]->load(), rawAt[i].load())) continue;
            auto* p = apvts.getParameter (ids[i]);
            static_cast<juce::AudioProcessorParameter*> (p)->setValue (p->convertTo0to1 (v));
            raw[(size_t) i]->store (v);
            apvts.state.getChildWithProperty ("id", ids[i]).setProperty ("value", v, nullptr);
        }
    }
    markLoaded();
    for (int i = 0; i < NUM_PARAMS; ++i) if (i != P_volume) loaded[(size_t) i] = readyHere()[(size_t) sound.index].v[i];
    waysMoved = true;
    if (! autoRun) { autoRun = true; arrive(); } else heard[(size_t) heardAt] = soundJson (sound.name);
    emitSound();
    updateHostDisplay (ChangeDetails().withProgramChanged (true));      // the host reads the values again
}

void PocketAudioProcessor::setSoundParam (int value)
{
    soundWant = value;
    if (auto* p = apvts.getParameter ("sound"); (int) std::lround (soundRaw->load()) != value) p->setValueNotifyingHost (p->convertTo0to1 ((float) value));
}

void PocketAudioProcessor::dropTail()
{
    tailGo = true;
    for (int i = 0; i < 40 && tailing.load(); ++i) juce::Thread::sleep (1);
    if (! tailing.load()) { tailGo = false; return; }
    const juce::SpinLock::ScopedLockType sl (tailLock);                 // nobody plays: it goes as it is
    tail = nullptr; tailing = tailGo = false; tailFade = 1.f; otherClean = false;
}

Engine& PocketAudioProcessor::beginChange()
{
    syncSound();
    for (;;)
    {
        int t = turn.load();
        if (t == 2 || t == 0) { if (turn.compare_exchange_strong (t, 1)) break; }        // 2: the last one was never heard, write over it
        else juce::Thread::yield();                                             // the audio thread is changing over just now
    }
    mine = live.load() == &two[0] ? &two[1] : &two[0];
    autoDone = autoCount.load(); autoRun = false;
    dropTail();
    mine->reset();
    return *mine;
}
void PocketAudioProcessor::endChange() { turn.store (2, std::memory_order_release); waysMoved = true; }

juce::String PocketAudioProcessor::extras (const std::string& s)
{
    juce::StringArray keep;
    for (const auto& w : juce::StringArray::fromTokens (juce::String (s), " ", ""))
        for (auto* k : { "seed=", "blood=", "keep=", "pcurve=", "ccurve=", "fcurve=", "lcurve=" }) if (w.startsWith (k)) keep.add (w);
    return keep.joinIntoString (" ");
}

void PocketAudioProcessor::markLoaded()
{
    loaded.clear();
    for (auto* r : raw) loaded.push_back (r->load());
    loadedExtras = extras (mine->saveState());
    wasEdited = extrasMoved = false;
}

void PocketAudioProcessor::describeFactory (int index)
{
    const Sound& s = sounds()[(size_t) index];
    sound = {}; sound.index = index; sound.name = s.name; sound.group = sound.look = s.group; sound.about = s.text;
}

void PocketAudioProcessor::applyFactory (int index)
{
    auto& e = beginChange();
    e.loadSound (index);
    e.setParam (P_volume, raw[P_volume]->load());       // the player's own level; no sound changes it
    takeValuesFrom (e);
    bwfxRack.fromJson ("");                             // a sound brings its own rack; a factory sound has none
    setSoundParam (index + 1);
    endChange();
    describeFactory (index);
    markLoaded();
}

void PocketAudioProcessor::loadFactory (int index)
{
    syncSound(); leave();
    applyFactory (juce::jlimit (0, (int) sounds().size() - 1, index));
    arrive();
    emitSound(); emitBwfx();
}

//==============================================================================
//  what was heard, in order: a sound is written down again as it is left, so its changes are not lost
void PocketAudioProcessor::leave() { if (! heard.empty()) heard[(size_t) heardAt] = soundJson (sound.name); }
void PocketAudioProcessor::arrive()
{
    heard.push_back (soundJson (sound.name));
    if (heard.size() > 400) { heard.erase (heard.begin()); ++heardFrom; }
    heardAt = (int) heard.size() - 1;
    emitHeard();
}
bool PocketAudioProcessor::goTo (int place)
{
    syncSound();
    const int i = place - heardFrom;
    if (i < 0 || i >= (int) heard.size() || i == heardAt) { emitHeard(); return false; }
    leave();
    heardAt = i;
    applySoundJson (heard[(size_t) i]);
    emitHeard(); emitSound();
    return true;
}
void PocketAudioProcessor::emitHeard()
{
    if (! emitToUi) return;
    auto* o = new juce::DynamicObject();
    o->setProperty ("at", heardAt + heardFrom); o->setProperty ("from", heardFrom); o->setProperty ("n", (int) heard.size());
    o->setProperty ("before", heardAt > 0 ? heard[(size_t) heardAt - 1].getProperty ("name", "") : juce::var (""));
    o->setProperty ("after", heardAt + 1 < (int) heard.size() ? heard[(size_t) heardAt + 1].getProperty ("name", "") : juce::var (""));
    emitToUi ("heard", juce::var (o));
}

//==============================================================================
juce::PropertiesFile& PocketAudioProcessor::settings()
{
    if (props == nullptr)
    {
        juce::PropertiesFile::Options o;
        o.applicationName = "Pocket Dimension"; o.filenameSuffix = "settings"; o.folderName = "Brokild"; o.osxLibrarySubFolder = "Application Support";
        props = patchFolderOverride != juce::File()
              ? std::make_unique<juce::PropertiesFile> (patchFolderOverride.getSiblingFile ("Pocket Dimension.settings"), o)
              : std::make_unique<juce::PropertiesFile> (o);
    }
    return *props;
}

//  one file for every window that is open: what the others have written since is read before anything is written back
void PocketAudioProcessor::keepSetting (const juce::String& name, const juce::var& value)
{
    settings().reload();
    settings().setValue (name, value);
    settings().saveIfNeeded();
}

juce::File PocketAudioProcessor::patchFolder()
{
    if (patchFolderOverride != juce::File()) { patchFolderOverride.createDirectory(); return patchFolderOverride; }
    return brokild::housePatchFolder ("Pocket Dimension");
}

/*  MUTATE: a sound of the tree is a whole sound, as the list of those heard has it; the kids differ in its values, its drawn
    curves and its insides.  One that is kept gets a place among those heard, so UNDO goes back to the one before.    */
void PocketAudioProcessor::setUpTree()
{
    tree.breeder = std::make_shared<pd::Breeder>();
    tree.take = [this] { syncSound(); return soundJson (sound.name); };
    tree.load = [this] (const juce::var& v) { syncSound(); applySoundJson (v); emitSound(); };
    tree.read = [] (const juce::var& v) { auto e = std::make_unique<pd::Engine>(); e->loadState (v.getProperty ("sound", juce::var ("PkDm1")).toString().toStdString()); return pd::Breeder::sound (*e); };
    tree.write = [] (const mutate::Sound& s, const juce::var& parent)
    {
        auto words = juce::StringArray::fromTokens (juce::String (pd::Breeder::state (s)), " ", "");
        for (int i = words.size(); --i >= 0;) if (words[i].startsWith ("volume=")) words.remove (i);
        auto v = parent.clone(); v.getDynamicObject()->setProperty ("sound", words.joinIntoString (" ")); return v;
    };
    tree.kept = [this] (const juce::var& before, const juce::var&) { if (! heard.empty()) heard[(size_t) heardAt] = before; arrive(); emitSound(); };
    tree.emit = [this] (const juce::var& v) { if (emitToUi) emitToUi ("mutate", v); };
}

juce::String PocketAudioProcessor::engineText()
{
    if (turn.load() == 1 || turn.load() == 2 || live.load() == mine) giveValuesTo (*mine);
    return juce::String (mine->saveState());
}

juce::var PocketAudioProcessor::soundJson (const juce::String& name)
{
    juce::StringArray words = juce::StringArray::fromTokens (engineText(), " ", "");
    for (int i = words.size(); --i >= 0;) if (words[i].startsWith ("volume=")) words.remove (i);
    auto* o = new juce::DynamicObject();
    o->setProperty ("app", APP);
    o->setProperty ("build", PD_BUILD_ID);
    o->setProperty ("name", name);
    o->setProperty ("kind", sound.kind);   o->setProperty ("index", sound.index); o->setProperty ("file", sound.file); o->setProperty ("from", sound.look);
    o->setProperty ("sound", words.joinIntoString (" "));
    o->setProperty ("bwfx", juce::String (bwfxRack.toJson()));
    juce::Array<juce::var> was; for (auto v : loaded) was.add (v);
    o->setProperty ("loaded", was); o->setProperty ("loadedExtras", loadedExtras);
    return juce::var (o);
}

void PocketAudioProcessor::applySoundJson (const juce::var& v)
{
    auto& e = beginChange();
    e.loadState (v.getProperty ("sound", juce::var ("PkDm1")).toString().toStdString());        // what it does not name is at its default
    e.setParam (P_volume, raw[P_volume]->load());
    takeValuesFrom (e);
    bwfxRack.fromJson (v.getProperty ("bwfx", juce::var ("")).toString().toStdString());
    const int i = (int) v.getProperty ("index", 0);
    const bool house = v.getProperty ("kind", "user").toString() == "factory" && juce::isPositiveAndBelow (i, (int) sounds().size());
    setSoundParam (house ? i + 1 : 0);
    endChange();
    if (house) describeFactory (i);
    else { sound = {}; sound.kind = "user"; sound.name = v.getProperty ("name", "").toString(); sound.file = v.getProperty ("file", "").toString(); sound.look = v.getProperty ("from", "").toString(); sound.group = "YOURS"; sound.about = "Your own sound."; }
    markLoaded();
    if (auto* a = v.getProperty ("loaded", juce::var()).getArray(); a != nullptr && a->size() == NUM_PARAMS)
    {
        for (int k = 0; k < NUM_PARAMS; ++k) loaded[(size_t) k] = (float) (double) (*a)[k];
        loaded[P_volume] = raw[P_volume]->load();
        loadedExtras = v.getProperty ("loadedExtras", loadedExtras).toString(); extrasMoved = true;
    }
    emitBwfx();
}

juce::StringArray PocketAudioProcessor::userSoundFiles()
{
    juce::StringArray a;
    for (const auto& f : patchFolder().findChildFiles (juce::File::findFiles, false, "*.json")) a.add (f.getFileName());
    a.sortNatural();
    return a;
}

bool PocketAudioProcessor::saveUserSound (const juce::String& wanted)
{
    const auto name = wanted.trim().substring (0, 40);
    if (name.isEmpty()) { notice ("Give the sound a name first"); return false; }
    //  a file name cannot hold every sign, so two names may ask for the same one: only the sound of this very name is replaced
    syncSound();
    const auto nameIn = [] (const juce::File& q) { const auto v = juce::JSON::parse (q.loadFileAsString()); return v.isObject() && v.getProperty ("app", "").toString() == APP ? v.getProperty ("name", q.getFileNameWithoutExtension()).toString() : juce::String(); };
    juce::File f;
    for (const auto& q : userSoundFiles()) if (const auto g = patchFolder().getChildFile (q); nameIn (g).trim().equalsIgnoreCase (name)) { f = g; break; }
    if (f == juce::File())
    {
        auto legal = juce::File::createLegalFileName (name).trim().trimCharactersAtEnd (". ");
        if (legal.isEmpty()) legal = "Sound";
        f = patchFolder().getChildFile (legal + ".json");
        for (int k = 2; f.exists(); ++k) f = patchFolder().getChildFile (legal + " (" + juce::String (k) + ").json");
    }
    SoundInfo s; s.kind = "user"; s.name = name; s.group = "YOURS"; s.look = sound.look; s.file = f.getFileName(); s.about = "Your own sound.";
    setSoundParam (0);
    std::swap (s, sound);
    auto v = soundJson (name);
    if (auto* o = v.getDynamicObject()) { o->removeProperty ("loaded"); o->removeProperty ("loadedExtras"); }
    if (! f.replaceWithText (juce::JSON::toString (v, false))) { std::swap (s, sound); notice ("Could not write " + f.getFullPathName()); return false; }
    markLoaded();
    leave();
    emitUserList(); emitSound(); emitHeard();
    notice ("Saved " + name);
    return true;
}

bool PocketAudioProcessor::loadUserSound (const juce::String& fileName)
{
    const auto f = patchFolder().getChildFile (juce::File::createLegalFileName (fileName));
    auto v = juce::JSON::parse (f.loadFileAsString());
    if (! v.isObject() || v.getProperty ("app", "").toString() != APP) { notice ("That file is not a Pocket Dimension sound"); return false; }
    auto* o = v.getDynamicObject();
    o->setProperty ("kind", "user"); o->setProperty ("file", f.getFileName()); o->removeProperty ("loaded");
    if (! o->hasProperty ("name")) o->setProperty ("name", f.getFileNameWithoutExtension());
    syncSound(); leave();
    applySoundJson (v);
    arrive();
    emitSound();
    return true;
}

//  a deleted sound goes into the Deleted folder, which the list does not look into
bool PocketAudioProcessor::deleteUserSound (const juce::String& fileName)
{
    const auto f = patchFolder().getChildFile (juce::File::createLegalFileName (fileName));
    if (! f.existsAsFile()) return false;
    const auto bin = patchFolder().getChildFile ("Deleted");
    bin.createDirectory();
    const bool ok = f.moveFileTo (bin.getNonexistentChildFile (f.getFileNameWithoutExtension(), ".json", false));
    notice (ok ? "Moved to the Deleted folder" : "Could not move the file");
    emitUserList();
    return ok;
}

//==============================================================================
void PocketAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    syncSound();
    if (auto xml = apvts.copyState().createXml())
    {
        xml->setAttribute ("engine", extras (engineText().toStdString()));
        xml->setAttribute ("bwfx", juce::String (bwfxRack.toJson()));
        xml->setAttribute ("ccmap", midiLearn.toString (learnIds));
        xml->setAttribute ("bend", (double) bendRange.load());
        xml->setAttribute ("soundKind", sound.kind);
        xml->setAttribute ("soundIndex", sound.index);
        xml->setAttribute ("soundName", sound.name);
        xml->setAttribute ("soundFile", sound.file);
        xml->setAttribute ("soundFrom", sound.look);
        xml->setAttribute ("build", PD_BUILD_ID);
        copyXmlToBinary (*xml, dest);
    }
}

void PocketAudioProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
    tree.drop();
    const auto rack = xml->getStringAttribute ("bwfx"), own = xml->getStringAttribute ("engine");
    midiLearn.fromString (xml->getStringAttribute ("ccmap"), learnIds);
    bendRange = juce::jlimit (0.f, 48.f, (float) xml->getDoubleAttribute ("bend", 12.0));
    const auto kind = xml->getStringAttribute ("soundKind", "factory"), name = xml->getStringAttribute ("soundName"), file = xml->getStringAttribute ("soundFile"), from = xml->getStringAttribute ("soundFrom");
    int index = xml->getIntAttribute ("soundIndex", 0);
    for (auto* a : { "engine", "bwfx", "ccmap", "bend", "soundKind", "soundIndex", "soundName", "soundFile", "soundFrom", "build" }) xml->removeAttribute (a);

    //  a project from before a parameter existed gets its default, not whatever was there
    for (int i = 0; i < NUM_PARAMS; ++i)
        if (xml->getChildByAttribute ("id", ids[i]) == nullptr)
        {
            auto* c = xml->createNewChildElement ("PARAM");
            c->setAttribute ("id", ids[i]); c->setAttribute ("value", specs()[i].def);
        }

    if (kind == "factory") for (int i = 0; i < (int) sounds().size(); ++i) if (name == sounds()[(size_t) i].name) index = i;        // the bank may have been re-ordered since
    index = juce::jlimit (0, (int) sounds().size() - 1, index);
    auto* choice = xml->getChildByAttribute ("id", "sound");
    if (choice == nullptr) { choice = xml->createNewChildElement ("PARAM"); choice->setAttribute ("id", "sound"); }
    choice->setAttribute ("value", kind == "factory" ? index + 1 : 0);

    auto& e = beginChange();
    soundWant = kind == "factory" ? index + 1 : 0;
    apvts.replaceState (juce::ValueTree::fromXml (*xml));
    e.loadState (("PkDm1 " + own).toStdString());
    giveValuesTo (e);
    bwfxRack.fromJson (rack.toStdString());
    endChange();

    markLoaded();
    if (kind == "factory")
    {
        //  whether it was changed is asked of the sound itself
        describeFactory (index);
        auto ref = std::make_unique<Engine>(); ref->loadSound (index);
        for (int i = 0; i < NUM_PARAMS; ++i) if (i != P_volume) loaded[(size_t) i] = ref->getParam (i);
    }
    else { sound = {}; sound.kind = "user"; sound.name = name; sound.file = file; sound.look = from; sound.group = "YOURS"; sound.about = "Your own sound."; }
    heard.assign (1, soundJson (sound.name)); heardAt = heardFrom = 0;
    uiHasState = false;                                 // the panel is told everything again
}

juce::AudioProcessorEditor* PocketAudioProcessor::createEditor() { return new PocketAudioProcessorEditor (*this); }

//==============================================================================
void PocketAudioProcessor::notice (const juce::String& m) { if (emitToUi) emitToUi ("notice", m); }
void PocketAudioProcessor::emitBwfx() { if (emitToUi) emitToUi ("bwfx", bwfx_juce::stateVar (bwfxRack)); }

void PocketAudioProcessor::emitSound()
{
    if (! emitToUi) return;
    auto* o = new juce::DynamicObject();
    o->setProperty ("kind", sound.kind);   o->setProperty ("index", sound.index);
    o->setProperty ("name", sound.name);   o->setProperty ("group", sound.group);
    o->setProperty ("about", sound.about); o->setProperty ("file", sound.file); o->setProperty ("look", sound.look);
    o->setProperty ("edited", wasEdited);
    juce::Array<juce::var> a;
    for (auto v : loaded) a.add (v);
    o->setProperty ("loaded", a);
    emitToUi ("sound", juce::var (o));
}

void PocketAudioProcessor::emitUserList()
{
    if (! emitToUi) return;
    juce::Array<juce::var> a;
    for (const auto& file : userSoundFiles())
    {
        const auto v = juce::JSON::parse (patchFolder().getChildFile (file).loadFileAsString());
        if (! v.isObject() || v.getProperty ("app", "").toString() != APP) continue;
        auto* o = new juce::DynamicObject();
        o->setProperty ("file", file);
        o->setProperty ("name", v.getProperty ("name", file.upToLastOccurrenceOf (".", false, false)));
        a.add (juce::var (o));
    }
    emitToUi ("userSounds", juce::var (a));
}

void PocketAudioProcessor::emitInitialState()
{
    if (! emitToUi) return;
    auto* o = new juce::DynamicObject();
    o->setProperty ("build", PD_BUILD_ID);
    settings().reload();
    o->setProperty ("prefs", settings().getValue ("prefs"));     // the player's own: hints; never in a sound or a project
    o->setProperty ("bend", bendRange.load());
    juce::Array<juce::var> ps;
    for (int i = 0; i < NUM_PARAMS; ++i)
    {
        const Spec& s = specs()[i];
        auto* e = new juce::DynamicObject();
        e->setProperty ("id", s.id);   e->setProperty ("name", s.name); e->setProperty ("group", s.group);
        e->setProperty ("kind", (int) s.kind); e->setProperty ("lo", s.lo); e->setProperty ("hi", s.hi);
        e->setProperty ("def", s.def); e->setProperty ("unit", s.unit); e->setProperty ("hint", s.hint);
        if (s.choices[0] != 0) e->setProperty ("choices", s.choices);
        const float v = raw[(size_t) i]->load();
        e->setProperty ("v", v);
        lastText[(size_t) i] = shown (i, v);
        e->setProperty ("text", lastText[(size_t) i]);
        lastSent[(size_t) i] = v;
        ps.add (juce::var (e));
    }
    o->setProperty ("params", ps);
    juce::Array<juce::var> fs;
    for (const auto& s : sounds())
    {
        auto* e = new juce::DynamicObject();
        e->setProperty ("name", s.name); e->setProperty ("group", s.group); e->setProperty ("about", s.text);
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
    emitSound();
    waysMoved = true; emitWays();
    emitHeard();
    emitBwfx();
    emitUserList();
    midiLearn.dirty = true;
    meterIdle = false;
}

//  a value the panel did not move itself - host, MIDI, a sound - still moves the control
void PocketAudioProcessor::emitParamEcho()
{
    if (auto u = midiLearn.takeUpdate (learnIds); u.isObject()) emitToUi ("ccmap", u);
    if (const int no = midiLearn.takeRefused(); no >= 0) emitToUi ("learnNo", MidiLearn::refusedName (no));
    bool macros = false;
    for (int i = 0; i < bwfx::kMacros; ++i) { const float v = apvts.getRawParameterValue (bwfx_juce::macroParamId (i))->load(); if (std::abs (v - lastMacro[i]) > 1.0e-6f) { lastMacro[i] = v; macros = true; } }
    if (macros) { juce::Array<juce::var> a; for (float v : lastMacro) a.add (v); emitToUi ("macros", juce::var (a)); }
    juce::DynamicObject::Ptr o = new juce::DynamicObject(), tx = new juce::DynamicObject();
    int changed = 0; bool edited = false;
    for (int i = 0; i < NUM_PARAMS; ++i)
    {
        const float v = raw[(size_t) i]->load();
        if (std::abs (v - lastSent[(size_t) i]) > 1.0e-6f) { lastSent[(size_t) i] = v; o->setProperty (ids[i], v); ++changed; }
        if (i != P_volume && std::abs (toNorm (i, v) - toNorm (i, loaded[(size_t) i])) > 5.0e-4f) edited = true;
        //  the printed values come from the engine for every move, the panel's own as well
        const auto t = shown (i, v);
        if (t != lastText[(size_t) i]) { lastText[(size_t) i] = t; tx->setProperty (ids[i], t); }
    }
    if (changed > 0) emitToUi ("hostParam", juce::var (o.get()));
    if (tx->getProperties().size() > 0) emitToUi ("texts", juce::var (tx.get()));
    if (extrasMoved && ! edited) edited = extras (mine->saveState()) != loadedExtras;
    if (edited != wasEdited) { wasEdited = edited; emitToUi ("edited", edited); }
}

//  the four ways as the engine has them, and the keys that are kept; sent when one of them moved
void PocketAudioProcessor::emitWays()
{
    static const int OF[] = { P_pshp, P_pbend, P_cshp, P_cbend, P_fshp, P_fbend, P_lshp };
    std::vector<float> now; for (int i : OF) now.push_back (raw[(size_t) i]->load());
    if (! waysMoved && now == waysOf) return;
    waysMoved = false; waysOf = now;
    if (turn.load() == 1 || turn.load() == 2 || live.load() == mine) giveValuesTo (*mine);
    auto* o = new juce::DynamicObject();
    juce::Array<juce::var> ways, kept;
    for (int c = 0; c < NUM_CURVES; ++c)
    {
        auto* w = new juce::DynamicObject();
        juce::Array<juce::var> pts, tab;
        CurvePoint pt[MAX_POINTS]; const int n = mine->getCurve (c, pt);
        for (int i = 0; i < n; ++i) pts.add (juce::Array<juce::var> { pt[i].t, pt[i].v });
        for (int i = 0; i <= 128; ++i) tab.add (std::round (mine->curveAt (c, (float) i / 128.f) * 1000.f) / 1000.f);
        w->setProperty ("pts", pts); w->setProperty ("tab", tab);
        ways.add (juce::var (w));
    }
    for (int k = 0; k < 128; ++k) if (mine->kept (k)) kept.add (k);
    o->setProperty ("ways", ways); o->setProperty ("kept", kept); o->setProperty ("family", juce::String (mine->family()));
    emitToUi ("ways", juce::var (o));
}

void PocketAudioProcessor::emitMeter()
{
    Engine& e = *live.load();
    Meter m; e.meter (m);
    const float pk = outPeak.exchange (0.f);
    const bool idle = pk < 1.0e-5f && m.numEvents == 0 && std::abs (bendNow.load()) < 1e-4f && wheelNow.load() <= 0.f;
    if (idle && meterIdle) return;                      // silent and untouched: the panel has nothing to move
    meterIdle = idle;

    //  where each event will land: it goes evenly through the song, so two looks at it tell when it arrives, and the line
    //  it was aimed at is the one nearest to that
    const double beat = e.beatNow(); const int land = (int) std::lround (raw[P_land]->load());
    static const double BARS[] = { 0, 0, 1, 2, 4, 8 };
    const double bar = songBar.load(), grid = land == 1 ? 1.0 : BARS[land] * bar;
    double first = land > 1 ? songBarAt.load() - std::floor (songBarAt.load() / bar + 1e-4) * bar : 0.0; if (first < 1e-3) first = 0.0;
    const bool aims = land > 0 && songRolls.load();
    std::vector<Seen> now;
    juce::Array<juce::var> ev;
    for (int i = 0; i < m.numEvents; ++i)
    {
        const EventView& v = m.ev[i];
        Seen s; s.id = v.id; s.beat = beat; s.t = v.t;
        for (const auto& q : seen) if (q.id == v.id)
        {
            s.end = q.end; s.sure = q.sure;
            if (v.t > q.t + 1e-5f && beat > q.beat + 1e-6 && v.t < 0.999f)
            {
                const double end = beat + (1.0 - v.t) * (beat - q.beat) / (v.t - q.t), line = grid > 0 ? first + std::round ((end - first) / grid) * grid : end;
                const bool on = std::abs (end - line) < 0.05 + 0.15 * (end - beat);
                s.sure = on ? (std::abs (line - q.end) < 1e-6 ? q.sure + 1 : 1) : 0; s.end = line;
            }
        }
        now.push_back (s);
        const double left = aims && s.sure > 0 ? juce::jmax (0.0, s.end - beat) : -1.0;
        const auto r3 = [] (double x) { return std::round (x * 1000.0) / 1000.0; };
        ev.add (juce::Array<juce::var> { v.id, v.note, v.held ? 1 : 0, r3 (v.t), r3 (v.pitch), r3 (v.colour), r3 (v.place), r3 (v.away), std::round (v.level * 1e5) / 1e5, r3 (v.thrown), r3 (left) });
    }
    seen.swap (now);

    auto* o = new juce::DynamicObject();
    o->setProperty ("pk", pk);        o->setProperty ("dry", m.dry);  o->setProperty ("echo", m.echo);
    o->setProperty ("space", m.space); o->setProperty ("ev", ev);
    o->setProperty ("bend", bendNow.load()); o->setProperty ("wheel", wheelNow.load());
    o->setProperty ("roll", songRolls.load()); o->setProperty ("bpm", songBpm.load()); o->setProperty ("beat", beat); o->setProperty ("bar", songBar.load());
    emitToUi ("meter", juce::var (o));
}

void PocketAudioProcessor::timerCallback()
{
    ++tickCount;
    syncSound();
    if (tickCount % 2 == 0) bwfxRack.service();
    if (! emitToUi) return;
    if (! uiHasState.load()) { if (tickCount % 5 == 0) emitInitialState(); return; }
    tree.tick();
    emitParamEcho();
    emitWays();
    emitMeter();
}

//==============================================================================
void PocketAudioProcessor::uiMidiMessage (juce::MidiMessage m)
{
    if (! uiMidiReady) return;
    m.setTimeStamp (juce::Time::getMillisecondCounterHiRes() * 0.001);
    uiMidi.addMessageToQueue (m);
}

void PocketAudioProcessor::uiClosed()
{
    tree.cancel();                          // nothing was kept
    for (int n : uiNotes) uiMidiMessage (juce::MidiMessage::noteOff (1, n));
    uiNotes.clear();
    midiLearn.learnIdx = -1;
    uiHasState = false;
}

void PocketAudioProcessor::handleUiMessage (const juce::var& msg)
{
    auto* o = msg.getDynamicObject();
    if (o == nullptr) return;
    syncSound();
    const auto k = o->getProperty ("k").toString();
    const auto num = [o] (const char* id, double d) { return o->hasProperty (id) ? (double) o->getProperty (id) : d; };
    const auto str = [o] (const char* id) { return o->getProperty (id).toString(); };

    if (k == "hello") { uiHasState = false; tickCount = 0; emitInitialState(); return; }
    if (k == "ready") { uiHasState = true; return; }
    if (k == "prefs") { if (const auto t = str ("v"); t.length() < 4000 && juce::JSON::parse (t).isObject()) keepSetting ("prefs", t); return; }
    if (k == "size")  { if (onUiWidth) onUiWidth ((int) num ("w", 0.0)); return; }
    if (k == "bendRange") { bendRange = juce::jlimit (0.f, 48.f, (float) num ("v", 12.0)); return; }
    if (midiLearn.handleMessage (k, *o, learnIds)) return;
    if (k == "g")                                       // a touch, so the host's automation and Configure see it
    {
        if (auto* p = apvts.getParameter (str ("id"))) { if ((bool) o->getProperty ("on")) p->beginChangeGesture(); else p->endChangeGesture(); }
        return;
    }
    if (k == "p") { setParamById (str ("id"), (float) num ("v", 0.0), true); return; }
    if (k == "n")
    {
        const int n = juce::jlimit (0, 127, (int) num ("n", 60));
        if ((bool) o->getProperty ("on")) { uiNotes.insert (n); uiMidiMessage (juce::MidiMessage::noteOn (1, n, (float) juce::jlimit (0.05, 1.0, num ("vel", 0.8)))); }
        else { uiNotes.erase (n); uiMidiMessage (juce::MidiMessage::noteOff (1, n)); }
        return;
    }
    if (k == "bend")  { uiMidiMessage (juce::MidiMessage::pitchWheel (1, juce::jlimit (0, 16383, (int) std::lround (8192.0 + 8191.0 * num ("v", 0.0))))); return; }
    if (k == "wheel") { uiMidiMessage (juce::MidiMessage::controllerEvent (1, 1, juce::jlimit (0, 127, (int) std::lround (127.0 * num ("v", 0.0))))); return; }
    if (k == "allOff") { wantAllOff = true; uiNotes.clear(); return; }

    if (k == "curve")                                   // a way drawn by hand: which one, and its points
    {
        const int c = (int) num ("c", -1);
        CurvePoint pt[MAX_POINTS]; int n = 0;
        if (auto* a = o->getProperty ("pts").getArray())
            for (const auto& q : *a) if (auto* xy = q.getArray(); xy != nullptr && xy->size() == 2 && n < MAX_POINTS)
            {
                const float t = (float) (double) (*xy)[0], v = (float) (double) (*xy)[1];
                if (std::isfinite (t) && std::isfinite (v)) pt[n++] = { t, v };
            }
        if (juce::isPositiveAndBelow (c, (int) NUM_CURVES) && n >= 2) { mine->setCurve (c, pt, n); waysMoved = extrasMoved = true; }
        return;
    }
    if (k == "keep")     { mine->keep (juce::jlimit (0, 127, (int) num ("n", 60)), (bool) o->getProperty ("on")); waysMoved = extrasMoved = true; return; }
    if (k == "newBlood") { mine->newBlood(); waysMoved = extrasMoved = true; notice ("New relatives on every key that is not kept"); return; }

    if (k == "family")   { mine->setFamily (str ("v").toStdString()); waysMoved = extrasMoved = true; return; }           // UNDO of the two above

    if (tree.handle (k, *o)) return;
    if (k == "goTo" || k == "factory" || k == "userLoad") tree.drop();
    if (k == "factory") { loadFactory ((int) num ("i", 0)); return; }
    if (k == "userLoad")   { loadUserSound (str ("file")); return; }
    if (k == "userSave")   { saveUserSound (str ("name")); return; }
    if (k == "userDelete") { deleteUserSound (str ("file")); return; }
    if (k == "userScan")   { emitUserList(); return; }
    if (k == "goTo")       { goTo ((int) num ("i", -1)); return; }
    if (k == "bwfx" && str ("op") == "macro") { const int i = (int) num ("i", 0); if (i >= 0 && i < bwfx::kMacros) lastMacro[i] = juce::jlimit (0.f, 1.f, (float) num ("v", 0.0)); }      // its own move is not sent back
    if (k == "bwfx") { if (bwfx_juce::handleMessage (bwfxRack, apvts, msg)) emitBwfx(); return; }
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PocketAudioProcessor(); }
