#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "DemoRiff.h"
#include "BinaryData.h"
#include "bwfx_juce.h"
#include "brokild_paths.h"

using namespace sy;

namespace
{
    juce::String shown (int i, float v) { return juce::String (juce::CharPointer_UTF8 (formatValue (i, v).c_str())); }
    //  what is typed into a host's value field, in the units it is shown in; something that is no value leaves it where it was
    float typed (int i, const juce::String& text, float fallback) { float x = fallback; return parseValue (i, text.toRawUTF8(), x) ? x : fallback; }
    bool isLaneAmount (int i) { const juce::String id (spec (i).id); return id.endsWith ("_amt"); }

    /*  The order the host lists them in.  A control surface takes the first eight by itself, so the banks are chosen
        for playing.  Appending is safe; a project finds its automation by the id, not by the place.               */
    const char* const BANKS[] = {
        "cutoff", "reso", "envmod", "decay", "accent", "wave", "tune", "drive",
        "carry", "grudge", "reply", "drain", "after", "sub", "beyond", "room",
        "la_amt", "ls_amt", "lo_amt", "lp_amt", "lx_amt", "ld_amt", "lf_amt",
    };
    const char* const APP = "syre", * const APP_LANES = "syre-lanes";
}

//  In a host's list a lane's amount says that it is a lane: ACCENT is the knob, ACCENT LANE the lane.
juce::String SyreAudioProcessor::hostName (int i) { return isLaneAmount (i) ? juce::String (spec (i).name) + " LANE" : juce::String (spec (i).name); }

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout SyreAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    auto add = [&layout] (int i)
    {
        const Spec& s = spec (i);
        const auto name = hostName (i);
        const juce::ParameterID pid { s.id, 1 };
        const bool offered = (s.flags & F_STAGE) != 0;
        if (s.kind == K_CHOICE)
        {
            juce::StringArray names;
            names.addTokens (s.choices, "|", "");
            layout.add (std::make_unique<juce::AudioParameterChoice> (pid, name, names, (int) std::lround (s.def),
                        juce::AudioParameterChoiceAttributes().withAutomatable (offered)
                            .withValueFromStringFunction ([i] (const juce::String& t) { return (int) std::lround (typed (i, t, spec (i).def)); })));
        }
        else if (s.kind == K_INT || s.kind == K_SEMI)
            layout.add (std::make_unique<juce::AudioParameterInt> (pid, name, (int) s.lo, (int) s.hi, (int) std::lround (s.def),
                        juce::AudioParameterIntAttributes().withAutomatable (offered)
                            .withStringFromValueFunction ([i] (int v, int) { return shown (i, (float) v); })
                            .withValueFromStringFunction ([i] (const juce::String& t) { return (int) std::lround (typed (i, t, spec (i).def)); })));
        else
        {
            //  the engine's own law, so 0..1 means the same to the host, to the panel and to the engine
            juce::NormalisableRange<float> range (s.lo, s.hi,
                [i] (float, float, float n) { return normToValue (i, n); },
                [i] (float, float, float v) { return valueToNorm (i, v); });
            layout.add (std::make_unique<juce::AudioParameterFloat> (pid, name, range, s.def,
                        juce::AudioParameterFloatAttributes().withAutomatable (offered)
                            .withStringFromValueFunction ([i] (float v, int) { return shown (i, v); })
                            .withValueFromStringFunction ([i] (const juce::String& t) { return typed (i, t, spec (i).def); })));
        }
    };

    std::vector<bool> done ((size_t) NUM_PARAMS, false);
    for (auto* id : BANKS)
    {
        const int i = findParam (id);
        jassert (i >= 0 && (spec (i).flags & F_STAGE));
        if (i >= 0) { add (i); done[(size_t) i] = true; }
    }
    //  the rest of what the host is offered, the rack's five macros (its whole host surface), then what it is not
    for (int i = 0; i < NUM_PARAMS; ++i)
        if (! done[(size_t) i] && (spec (i).flags & F_STAGE)) { add (i); done[(size_t) i] = true; }
    juce::StringArray sounds { "YOUR OWN" };
    for (int i = 0; i < numSounds(); ++i) sounds.add (factorySound (i).name);
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "sound", 1 }, "SOUND", sounds, DEFAULT_SOUND + 1));
    bwfx_juce::addMacroParameters (layout);
    for (int i = 0; i < NUM_PARAMS; ++i)
        if (! done[(size_t) i]) add (i);
    return layout;
}

//==============================================================================
SyreAudioProcessor::SyreAudioProcessor()
    : juce::AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "SYRE", createParameterLayout())
{
    for (int i = 0; i < NUM_PARAMS; ++i)
    {
        ids.add (spec (i).id);
        raw.push_back (apvts.getRawParameterValue (spec (i).id));
    }
    lastSent.assign ((size_t) NUM_PARAMS, -1.0e9f);
    midiLearn.clear();
    midiLearn.freed[1] = true;                          // Syre has no use of its own for the mod wheel: it can be learnt
    midiLearn.tellRefused = true;                       // the pedal and the other reserved controllers: the panel says why
    work.ensureSize (4096);

    codec.prepare (48000.0);                            // for the lanes a new engine comes with, and their text
    defaultLanes = codec.getState();

    const auto dir = juce::SystemStats::getEnvironmentVariable ("SYRE_USER_DIR", {});
    if (dir.isNotEmpty()) patchFolderOverride = juce::File (dir).getChildFile ("patches");

    //  a new instance opens on a sound, not on a table of defaults
    fillChoice();
    applyValues (factoryValues (DEFAULT_SOUND));
    setSoundParam (DEFAULT_SOUND + 1);
    codec.setState (defaultLanes); codec.setState (factorySound (DEFAULT_SOUND).lanes);
    pushLanes();
    loadedLanes = codec.getState(); lanesEdited = false;
    setTrim (factorySound (DEFAULT_SOUND).trimDb);
    describeFactory (DEFAULT_SOUND);
    startTimerHz (30);
}

SyreAudioProcessor::~SyreAudioProcessor() { stopTimer(); }

void SyreAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    followSound();
    auto& engine = *live.load();
    { const juce::SpinLock::ScopedLockType l (morphLock); if (morphDirty.exchange (false)) morphPlays = morphNew; }
    morphNow = morphPlays.on ? raw[(size_t) p_morph]->load() : 0.f;
    rate = sampleRate;
    maxBlock = juce::jmax (16, samplesPerBlock);
    engine.prepare (sampleRate);                        // (it comes back with its own defaults)
    for (int i = 0; i < NUM_PARAMS; ++i) engine.setParamValue (i, morphed (morphPlays, i, raw[(size_t) i]->load(), morphNow));
    theirLanes = morphPlays.on && morphNow >= 0.5f;
    for (int l = 0; l < NUM_LANES; ++l) { ownLanes[l] = codec.lane (l); engine.lane (l) = theirLanes ? morphPlays.lanes[l] : ownLanes[l]; }
    laneDirty = false;
    auto* second = &engine == &two[0] ? &two[1] : &two[0];
    *second = engine; second->reset();
    choice.ceiling = true;
    choice.prepare (sampleRate, maxBlock, second);
    setLatencySamples (engine.latency());
    bwfxRack.prepare (sampleRate, maxBlock);
    uiMidi.reset (sampleRate);
    uiMidiReady = true;
    fade = 1.f; hush = 0;
    demoWas = false;
    if (change.load() == 2) change = 0;
}

bool SyreAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

//==============================================================================
void SyreAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();
    if (n == 0 || buffer.getNumChannels() < 2) return;
    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (1);

    /*  A new sound: fade out on the old one, take every value and the lanes over at once while silent, fade in.  Until
        then the engine keeps what it had, so nothing of the new sound is heard on the old one's tail.               */
    const int ch = change.load (std::memory_order_acquire);
    //  MORPH moves in about 15 ms whatever moves it, so a jump of the host's is not a step in the sound
    if (morphDirty.load (std::memory_order_acquire) && (ch == 0 || (ch == 2 && fade <= 0.f)))
    {
        const juce::SpinLock::ScopedTryLockType l (morphLock);
        if (l.isLocked()) { morphPlays = morphNew; morphFresh = true; morphDirty.store (false, std::memory_order_release); }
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
                playing = choice.change (playing, want - 1, raw, trimNow);
                live = playing;
                playing->takeHands (*choice.other);
                for (int i = 0; i < NUM_PARAMS; ++i) playing->setParamValue (i, morphed (morphPlays, i, choice.value (i, raw[(size_t) i]->load()), morphNow));
                const auto& r = readyLanes[(size_t) want - 1];
                { const juce::SpinLock::ScopedLockType ll (laneLock); laneDirty = false; }      // what waits belongs to the sound before
                for (int l = 0; l < NUM_LANES; ++l) { ownLanes[l] = r.l[l]; playing->lane (l) = theirLanes ? morphPlays.lanes[l] : ownLanes[l]; }
                trimGain = r.gain;
                playing->snap();
                choice.seen = want; jumped = true;
                change = 0;
            }
            choice.lock.exit();
        }
    }
    auto& engine = *playing;
    bool takeLanes = false;
    if (ch == 2 && fade <= 0.f)
    {
        choice.taken();
        for (int i = 0; i < NUM_PARAMS; ++i) engine.setParamValue (i, morphed (morphPlays, i, raw[(size_t) i]->load(), morphNow));
        takeLanes = true;
        engine.restartLanes();
        engine.snap();                                  // a new sound begins at its values: nothing glides in
        change = 0;
        hush = (int) (rate * 0.012);
    }
    else if (ch == 0)
    {
        if (! jumped) for (int i = 0; i < NUM_PARAMS; ++i) engine.setParamValue (i, morphed (morphPlays, i, choice.value (i, raw[(size_t) i]->load()), morphNow));
        takeLanes = true;
    }
    if (takeLanes && laneDirty.load (std::memory_order_acquire))
    {
        const juce::SpinLock::ScopedTryLockType lock (laneLock);
        if (lock.isLocked())
        {
            for (int l = 0; l < NUM_LANES; ++l) { ownLanes[l] = lanePending[l]; if (! theirLanes) engine.lane (l) = ownLanes[l]; }
            laneDirty.store (false, std::memory_order_release);
        }
    }
    //  the lanes cannot glide either: half way the other sound's take over, on the step where the notes are
    if (const bool theirs = morphPlays.on && morphNow >= 0.5f; takeLanes && (theirs != theirLanes || (theirs && morphFresh)))
    {
        theirLanes = theirs;
        for (int l = 0; l < NUM_LANES; ++l) engine.lane (l) = theirs ? morphPlays.lanes[l] : ownLanes[l];
    }
    if (takeLanes) morphFresh = false;

    auto* const old = choice.on ? choice.other : nullptr;
    if (old) old->setParamValue (p_volume, raw[(size_t) p_volume]->load());
    choice.begin (n);
    if (wantAllOff.exchange (false)) { engine.allNotesOff(); if (old) old->allNotesOff(); }

    double bpm = 120.0, ppq = 0.0; bool rolling = false, hostTempo = false;
    if (auto* ph = getPlayHead())
        if (auto p = ph->getPosition())
        {
            if (auto b = p->getBpm()) { bpm = *b; hostTempo = true; }
            if (auto q = p->getPpqPosition()) { ppq = *q; rolling = p->getIsPlaying(); }
        }

    work.clear();
    work.addEvents (midi, 0, n, 0);
    if (uiMidiReady) uiMidi.removeNextBlockOfMessages (work, n);

    /*  The demo riff.  It is the panel's own: it goes to the engine and nowhere else.  With a rolling host it keeps the
        host's tempo and position; otherwise it brings a tempo and a position of its own, so that RESTART and NOTE
        LENGTH have something to count.                                                                             */
    const bool dm = demo.load (std::memory_order_relaxed);
    if (dm && ! demoWas) { demoPos = 0; demoUntil = 0; demoIdx = 0; }
    if (! dm && demoWas)
    {
        for (auto& o : demoOff) if (o.note >= 0) { work.addEvent (juce::MidiMessage::noteOff (1, o.note), 0); o.note = -1; }
        demoStep.store (-1, std::memory_order_relaxed);
    }
    demoWas = dm;
    if (dm)
    {
        if (! hostTempo) bpm = DEMO_BPM;
        if (! rolling) { ppq = demoPos / rate * bpm / 60.0; }
        const double stepLen = 15.0 / bpm * rate;
        while (demoUntil < n)
        {
            const int at = juce::jlimit (0, n - 1, (int) demoUntil);
            const RiffStep& s = DEMO_RIFF[demoIdx % 16];
            if (s.note >= 0)
            {
                work.addEvent (juce::MidiMessage::noteOn (1, s.note, s.vel), at);
                for (auto& o : demoOff) if (o.note < 0) { o.note = s.note; o.remain = demoUntil + (s.slide ? DEMO_SLIDE_GATE : DEMO_GATE) * stepLen; break; }
            }
            demoStep.store (demoIdx % 16, std::memory_order_relaxed);
            demoUntil += stepLen; ++demoIdx;
        }
        demoUntil -= n;
        for (auto& o : demoOff)
            if (o.note >= 0)
            {
                if (o.remain < n) { work.addEvent (juce::MidiMessage::noteOff (1, o.note), juce::jlimit (0, n - 1, (int) o.remain)); o.note = -1; }
                else o.remain -= n;
            }
        demoPos += n;
        { engine.setTransport (bpm, ppq, true); if (old) old->setTransport (bpm, ppq, true); }
    }
    else
        { engine.setTransport (bpm, ppq, rolling); if (old) old->setTransport (bpm, ppq, rolling); }

    const float own = trimGain.load (std::memory_order_relaxed), trim = morphNow > 0.f ? own * std::pow (morphPlays.gain / own, morphNow) : own;
    const float trimWas = morphNow > 0.f && ch == 0 && ! jumped ? trimNow : trim, trimStep = (trim - trimWas) / (float) n;
    trimNow = trim;
    int pos = 0;
    auto render = [&] (int until)
    {
        choice.render (pos, until);
        if (until > pos) engine.process (L + pos, R + pos, until - pos);
        pos = juce::jmax (pos, until);
    };
    for (const auto meta : work)
    {
        render (juce::jlimit (0, n, meta.samplePosition));
        const auto m = meta.getMessage();
        if (m.isNoteOn())        { if (m.getNoteNumber() >= NUM_MARKERS) choice.noteOn(); engine.noteOn (m.getNoteNumber(), m.getFloatVelocity()); }
        else if (m.isNoteOff())  { engine.noteOff (m.getNoteNumber()); if (old && choice.newNote) old->noteOff (m.getNoteNumber()); }
        else if (m.isPitchWheel()) { const float b = juce::jlimit (-1.f, 1.f, ((float) m.getPitchWheelValue() - 8192.f) / 8191.f); engine.pitchBend (b); if (old) old->pitchBend (b); }
        else if (m.isAllNotesOff() || m.isAllSoundOff()) { engine.allNotesOff(); if (old) old->allNotesOff(); midiLearn.onCc (m.getControllerNumber(), ids.size()); }   // never bound; told to the panel if a learn waits
        else if (m.isController())
        {
            const int cc = m.getControllerNumber();
            const float v = (float) m.getControllerValue() / 127.f;
            const int pi = midiLearn.onCc (cc, ids.size());
            //  a control with its rest in the middle (TUNE): controller value 64 is exactly the middle, which 64/127 misses
            if (pi >= 0) { if (auto* prm = apvts.getParameter (ids[pi])) prm->setValueNotifyingHost (spec (pi).lo == -spec (pi).hi && m.getControllerValue() == 64 ? 0.5f : v); }
            else if (cc == 64) { const bool down = m.getControllerValue() >= 64; engine.sustain (down); if (old) old->sustain (down); }
        }
    }
    render (n);
    //  the sound's own level.  Above 0 dB the engine's ceiling (0.85, rounding to 1) is put behind it again.
    if (trim != 1.f || trimStep != 0.f)
        for (float* x : { L, R })
            for (int i = 0; i < n; ++i)
            {
                x[i] *= trimStep != 0.f ? trimWas + trimStep * (float) (i + 1) : trim;
                const float a = std::abs (x[i]);
                if (trim > 1.f && a > 0.85f) x[i] = (x[i] < 0 ? -1.f : 1.f) * (0.85f + 0.15f * std::tanh ((a - 0.85f) / 0.15f));
            }

    choice.add (L, R, n, rate, old ? juce::jmax (1.5, old->tailSeconds() - 3.0) : 1.5);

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
void SyreAudioProcessor::setParamById (const juce::String& id, float value, bool fromUi)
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

std::vector<float> SyreAudioProcessor::currentValues() const
{
    std::vector<float> v;
    for (auto* r : raw) v.push_back (r->load());
    return v;
}

std::vector<float> SyreAudioProcessor::factoryValues (int index) const
{
    std::vector<float> v;
    for (int i = 0; i < NUM_PARAMS; ++i) v.push_back ((spec (i).flags & F_NOSTORE) ? raw[(size_t) i]->load() : spec (i).def);
    for (const auto& sv : factorySound (index).values)
    {
        const int i = findParam (sv.id);
        jassert (i >= 0);
        if (i >= 0 && (spec (i).flags & F_NOSTORE) == 0) v[(size_t) i] = sv.value;
    }
    return v;
}

void SyreAudioProcessor::applyValues (const std::vector<float>& v)
{
    for (int i = 0; i < NUM_PARAMS; ++i)
        if (auto* p = apvts.getParameter (ids[i]))
            if (std::abs (raw[(size_t) i]->load() - v[(size_t) i]) > 1.0e-7f) p->setValueNotifyingHost (p->convertTo0to1 (v[(size_t) i]));
    loaded = currentValues();
}

//============================================================================== MORPH
float SyreAudioProcessor::morphed (const MorphTo& to, int i, float a, float t) const
{
    const auto& s = spec (i);
    if (! to.on || t <= 0.f || (s.flags & F_NOSTORE)) return a;
    const float b = to.v[(size_t) i];
    if (t >= 1.f || a == b) return b;
    if (s.kind == K_CHOICE || s.kind == K_INT || s.kind == K_SEMI) return t < soundmorph::turnAt (s.id) ? a : b;
    const float x = valueToNorm (i, a);
    return normToValue (i, x + (valueToNorm (i, b) - x) * t);
}

std::vector<float> SyreAudioProcessor::heardValues() const
{
    std::vector<float> v; const float t = raw[(size_t) p_morph]->load();
    for (int i = 0; i < NUM_PARAMS; ++i) v.push_back (morphed (morphTo, i, raw[(size_t) i]->load(), t));
    return v;
}

juce::var SyreAudioProcessor::factoryJson (int index) const
{
    auto* o = new juce::DynamicObject(); auto* pv = new juce::DynamicObject();
    const auto v = factoryValues (index);
    for (int i = 0; i < NUM_PARAMS; ++i) if ((spec (i).flags & F_NOSTORE) == 0) pv->setProperty (ids[i], v[(size_t) i]);
    o->setProperty ("params", juce::var (pv));
    o->setProperty ("lanes", juce::String (factorySound (index).lanes));
    o->setProperty ("trim", factorySound (index).trimDb);
    return juce::var (o);
}

void SyreAudioProcessor::setMorphTo (const juce::var& v, const juce::String& kind, int index, const juce::String& name, const juce::String& group, const juce::String& file)
{
    morphJson = v; morphTo.on = true;
    for (int i = 0; i < NUM_PARAMS; ++i) morphTo.v[(size_t) i] = spec (i).def;         // as a sound file is read: what it does not name is at its default
    if (auto* o = v.getProperty ("params", juce::var()).getDynamicObject())
        for (auto& kv : o->getProperties())
            if (const int i = ids.indexOf (kv.name.toString()); i >= 0 && std::isfinite ((double) kv.value)) morphTo.v[(size_t) i] = normToValue (i, valueToNorm (i, (float) (double) kv.value));
    {
        const auto now = codec.getState();
        codec.setState (defaultLanes); codec.setState (v.getProperty ("lanes", juce::var ("")).toString().toStdString());
        for (int l = 0; l < NUM_LANES; ++l) morphTo.lanes[l] = codec.lane (l);
        codec.setState (defaultLanes); codec.setState (now);
        const float db = (float) (double) v.getProperty ("trim", 0.0);
        morphTo.gain = std::pow (10.f, (std::isfinite (db) ? juce::jlimit (TRIM_LO, TRIM_HI, db) : 0.f) / 20.f);
    }
    rackMorph.setTarget (v.getProperty ("bwfx", juce::var ("")).toString());
    morphSound = {}; morphSound.kind = kind; morphSound.index = index; morphSound.name = name; morphSound.group = group; morphSound.file = file;
    handMorphTo(); emitMorph();
}

void SyreAudioProcessor::setMorphToFactory (int index)
{
    index = juce::jlimit (0, numSounds() - 1, index);
    setMorphTo (factoryJson (index), "factory", index, factorySound (index).name, factorySound (index).group, {});
}

bool SyreAudioProcessor::setMorphToUser (const juce::String& fileName)
{
    const auto f = patchFolder().getChildFile (juce::File::createLegalFileName (fileName));
    const auto v = juce::JSON::parse (f.loadFileAsString());
    if (! v.isObject() || v.getProperty ("app", "").toString() != APP) { notice ("That file is not a Syre sound"); return false; }
    setMorphTo (v, "user", 0, v.getProperty ("name", f.getFileNameWithoutExtension()).toString(), "YOURS", f.getFileName());
    return true;
}

void SyreAudioProcessor::clearMorphTo()
{
    morphTo.on = false; morphJson = juce::var(); morphSound = {}; morphSound.kind = "none";
    rackMorph.setTarget ({});
    handMorphTo(); emitMorph();
}

//  A new sound to go to is a jump while MORPH is up: through the same fade as a change of sound
void SyreAudioProcessor::handMorphTo()
{
    const bool heard = raw[(size_t) p_morph]->load() > 0.f;
    if (heard) beginChange();
    { const juce::SpinLock::ScopedLockType l (morphLock); morphNew = morphTo; morphDirty.store (true, std::memory_order_release); }
    if (heard) endChange();
}

//  the page draws where each knob is on the way, by the same rule
void SyreAudioProcessor::emitMorph()
{
    if (! emitToUi) return;
    auto* o = new juce::DynamicObject();
    o->setProperty ("on", morphTo.on); o->setProperty ("kind", morphSound.kind); o->setProperty ("index", morphSound.index);
    o->setProperty ("name", morphSound.name); o->setProperty ("group", morphSound.group); o->setProperty ("file", morphSound.file);
    auto* v = new juce::DynamicObject();
    if (morphTo.on) for (int i = 0; i < NUM_PARAMS; ++i) if ((spec (i).flags & F_NOSTORE) == 0) v->setProperty (ids[i], morphTo.v[(size_t) i]);
    o->setProperty ("v", juce::var (v));
    emitToUi ("morph", juce::var (o));
}

void SyreAudioProcessor::beginChange()
{
    for (;;)
    {
        int t = change.load();
        if (t == 1 || (t != 3 && change.compare_exchange_strong (t, 1))) break;
        juce::Thread::yield();                          // the audio thread is changing the sound just now
    }
    followSound();
}
void SyreAudioProcessor::endChange() { change.store (2, std::memory_order_release); }

//============================================================================== SOUND
void SyreAudioProcessor::setSoundParam (int value)
{
    choice.want = value;
    if (auto* p = apvts.getParameter ("sound"); choice.now() != value) p->setValueNotifyingHost (p->convertTo0to1 ((float) value));
}

void SyreAudioProcessor::followSound()
{
    if (choice.count.load() == choice.done) return;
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
    const int index = choice.index.load();
    codec.setState (defaultLanes); codec.setState (factorySound (index).lanes);
    pushLanes();                                        // the engine has them already; this is in place of anything older that waited
    loadedLanes = codec.getState(); lanesEdited = false;
    setTrim (factorySound (index).trimDb);
    emitSound(); emitLanes();
    updateHostDisplay (ChangeDetails().withProgramChanged (true));      // the host reads the values again
}

void SyreAudioProcessor::pushLanes()
{
    const juce::SpinLock::ScopedLockType lock (laneLock);
    for (int l = 0; l < NUM_LANES; ++l) lanePending[l] = codec.lane (l);
    laneDirty.store (true, std::memory_order_release);
}

void SyreAudioProcessor::setLanesText (const juce::String& text, bool fromUi)
{
    if (! codec.setState (text.toStdString())) return;
    pushLanes();
    lanesEdited = juce::String (codec.getState()) != loadedLanes;
    if (! fromUi) emitLanes();
}

void SyreAudioProcessor::setTrim (float db)
{
    trimDb = std::isfinite (db) ? juce::jlimit (TRIM_LO, TRIM_HI, db) : 0.f;
    trimGain = std::pow (10.f, trimDb / 20.f);
}

void SyreAudioProcessor::setDemo (bool on)
{
    demo = on;
    if (emitToUi) emitToUi ("demo", on);
}

void SyreAudioProcessor::describeFactory (int index)
{
    const auto& p = factorySound (index);
    sound.kind = "factory"; sound.index = index; sound.file = {};
    sound.name = p.name; sound.group = p.group; sound.about = p.about;
    laneSetName = {};
    wasEdited = false;
}

void SyreAudioProcessor::fillChoice()
{
    choice.param = apvts.getRawParameterValue ("sound");
    for (int i = 0; i < NUM_PARAMS; ++i) choice.players[(size_t) i] = (spec (i).flags & F_NOSTORE) != 0;
    for (int k = 0; k < numSounds(); ++k)
    {
        const auto v = factoryValues (k); std::array<float, NUM_PARAMS> r {};
        for (int i = 0; i < NUM_PARAMS; ++i)            // as the parameter can hold it: the same to the last digit from the panel and from the host
        { auto* p = apvts.getParameter (ids[i]); float x = v[(size_t) i]; for (int q = 0; q < 2; ++q) x = p->convertFrom0to1 (p->convertTo0to1 (x)); r[(size_t) i] = x; }
        choice.ready.push_back (r);
        Lanes l; codec.setState (defaultLanes); codec.setState (factorySound (k).lanes);
        for (int i = 0; i < NUM_LANES; ++i) l.l[i] = codec.lane (i);
        l.gain = std::pow (10.f, juce::jlimit (TRIM_LO, TRIM_HI, factorySound (k).trimDb) / 20.f);
        readyLanes.push_back (l);
    }
}

void SyreAudioProcessor::loadFactory (int index)
{
    index = juce::jlimit (0, numSounds() - 1, index);
    beginChange();
    applyValues (factoryValues (index));
    setSoundParam (index + 1);
    codec.setState (defaultLanes); codec.setState (factorySound (index).lanes);
    pushLanes();
    loadedLanes = codec.getState(); lanesEdited = false;
    setTrim (factorySound (index).trimDb);
    rackMorph.setOwn ("");                             // a sound brings its own rack; a factory sound has none
    endChange();
    describeFactory (index);
    emitSound();
    emitLanes();
    emitBwfx();
}

//==============================================================================
juce::PropertiesFile& SyreAudioProcessor::settings()
{
    if (props == nullptr)
    {
        juce::PropertiesFile::Options o;
        o.applicationName = "Syre"; o.filenameSuffix = "settings"; o.folderName = "Brokild"; o.osxLibrarySubFolder = "Application Support";
        props = patchFolderOverride != juce::File()
              ? std::make_unique<juce::PropertiesFile> (patchFolderOverride.getSiblingFile ("Syre.settings"), o)
              : std::make_unique<juce::PropertiesFile> (o);
    }
    return *props;
}

juce::File SyreAudioProcessor::patchFolder()
{
    if (patchFolderOverride != juce::File()) { patchFolderOverride.createDirectory(); return patchFolderOverride; }
    return brokild::housePatchFolder ("Syre");
}

juce::File SyreAudioProcessor::laneSetFolder()
{
    const auto f = patchFolder().getChildFile ("Lane sets");
    f.createDirectory();
    return f;
}

juce::var SyreAudioProcessor::soundJson (const juce::String& name)
{
    auto* o = new juce::DynamicObject();
    o->setProperty ("app", APP);
    o->setProperty ("build", SY_BUILD_ID);
    o->setProperty ("name", name);
    auto* pv = new juce::DynamicObject();
    for (int i = 0; i < NUM_PARAMS; ++i)
        if ((spec (i).flags & F_NOSTORE) == 0) pv->setProperty (ids[i], raw[(size_t) i]->load());
    o->setProperty ("params", juce::var (pv));
    o->setProperty ("lanes", juce::String (codec.getState()));
    o->setProperty ("trim", trimDb);
    o->setProperty ("bwfx", rackMorph.own());
    return juce::var (o);
}

void SyreAudioProcessor::applySoundJson (const juce::var& v, int soundParam)
{
    //  a sound written before a parameter existed leaves it at its default, not at whatever was there
    std::vector<float> d;
    for (int i = 0; i < NUM_PARAMS; ++i) d.push_back ((spec (i).flags & F_NOSTORE) ? raw[(size_t) i]->load() : spec (i).def);
    if (auto* o = v.getProperty ("params", juce::var()).getDynamicObject())
        for (auto& kv : o->getProperties())
        {
            const int i = ids.indexOf (kv.name.toString());
            const float x = (float) (double) kv.value;
            if (i >= 0 && (spec (i).flags & F_NOSTORE) == 0 && std::isfinite (x)) d[(size_t) i] = x;
        }
    beginChange();
    applyValues (d);
    setSoundParam (soundParam);
    codec.setState (defaultLanes); codec.setState (v.getProperty ("lanes", juce::var ("")).toString().toStdString());
    pushLanes();
    loadedLanes = codec.getState(); lanesEdited = false;
    setTrim ((float) (double) v.getProperty ("trim", 0.0));
    rackMorph.setOwn (v.getProperty ("bwfx", juce::var ("")).toString());
    endChange();
    laneSetName = {};
    emitLanes();
    emitBwfx();
}

juce::StringArray SyreAudioProcessor::userSoundFiles()
{
    juce::StringArray a;
    for (const auto& f : patchFolder().findChildFiles (juce::File::findFiles, false, "*.json")) a.add (f.getFileName());
    a.sortNatural();
    return a;
}

bool SyreAudioProcessor::saveUserSound (const juce::String& wanted)
{
    const auto name = wanted.trim().substring (0, 40);
    const auto legal = juce::File::createLegalFileName (name).trim();
    if (legal.isEmpty()) { notice ("Give the sound a name first"); return false; }
    //  two names can come to the same file name ("A/B" and "AB"): the second gets a file of its own and the first is kept
    auto f = patchFolder().getChildFile (legal + ".json");
    for (int k = 2; f.existsAsFile() && juce::JSON::parse (f).getProperty ("name", name).toString() != name && k < 100; ++k) f = patchFolder().getChildFile (legal + " " + juce::String (k) + ".json");
    if (! f.replaceWithText (juce::JSON::toString (soundJson (name), false))) { notice ("Could not write " + f.getFullPathName()); return false; }
    followSound(); setSoundParam (0);
    sound = {}; sound.kind = "user"; sound.name = name; sound.group = "YOURS"; sound.file = f.getFileName(); sound.about = "Your own sound.";
    loaded = currentValues(); loadedLanes = codec.getState(); lanesEdited = false; wasEdited = false;
    emitUserList(); emitSound();
    notice ("Saved " + name);
    return true;
}

bool SyreAudioProcessor::loadUserSound (const juce::String& fileName)
{
    const auto f = patchFolder().getChildFile (juce::File::createLegalFileName (fileName));
    const auto v = juce::JSON::parse (f.loadFileAsString());
    if (! v.isObject() || v.getProperty ("app", "").toString() != APP) { notice ("That file is not a Syre sound"); return false; }
    applySoundJson (v, 0);
    sound = {}; sound.kind = "user"; sound.name = v.getProperty ("name", f.getFileNameWithoutExtension()).toString();
    sound.group = "YOURS"; sound.file = f.getFileName(); sound.about = "Your own sound."; wasEdited = false;
    emitSound();
    return true;
}

//  a deleted sound goes into the Deleted folder, which the list does not look into
bool SyreAudioProcessor::deleteUserSound (const juce::String& fileName)
{
    const auto f = patchFolder().getChildFile (juce::File::createLegalFileName (fileName));
    if (! f.existsAsFile()) return false;
    const auto bin = patchFolder().getChildFile ("Deleted");
    bin.createDirectory();
    const bool ok = f.moveFileTo (bin.getNonexistentChildFile (f.getFileNameWithoutExtension(), ".json", false));
    const bool wasThis = ok && sound.kind == "user" && sound.file == f.getFileName();
    if (wasThis) sound.file = {};                       // what sounds is still here, but it is no longer a file
    notice (ok ? (wasThis ? "Moved to the Deleted folder. The sound itself is still here: SAVE SOUND keeps it again" : "Moved to the Deleted folder") : "Could not move the file");
    emitUserList();
    if (wasThis) emitSound();
    return ok;
}

//------------------------------------------------------------------------------ lane sets: the lanes only
juce::var SyreAudioProcessor::laneSetJson (const juce::String& name)
{
    auto* o = new juce::DynamicObject();
    o->setProperty ("app", APP_LANES);
    o->setProperty ("build", SY_BUILD_ID);
    o->setProperty ("name", name);
    o->setProperty ("lanes", juce::String (codec.getState()));
    auto* pv = new juce::DynamicObject();
    for (int i = 0; i < NUM_PARAMS; ++i)
        if (isLaneParam (spec (i).id)) pv->setProperty (ids[i], raw[(size_t) i]->load());
    o->setProperty ("params", juce::var (pv));
    return juce::var (o);
}

void SyreAudioProcessor::applyLaneSet (const juce::String& lanes, const std::vector<std::pair<juce::String, float>>& values)
{
    uint32_t seeds[NUM_LANES];
    for (int l = 0; l < NUM_LANES; ++l) seeds[l] = codec.lane (l).seed;
    for (const auto& kv : values)
    {
        const int i = ids.indexOf (kv.first);
        if (i >= 0 && isLaneParam (spec (i).id) && std::isfinite (kv.second)) setParamById (kv.first, kv.second, false);
    }
    codec.setState (defaultLanes); codec.setState (lanes.toStdString());
    for (int l = 0; l < NUM_LANES; ++l) if (laneLocks & (1 << l)) codec.lane (l).seed = seeds[l];      // a locked seed is kept
    pushLanes();
    lanesEdited = juce::String (codec.getState()) != loadedLanes;
    emitLanes();
}

void SyreAudioProcessor::loadFactoryLaneSet (int index)
{
    index = juce::jlimit (0, numLaneSets() - 1, index);
    const auto& s = factoryLaneSet (index);
    std::vector<std::pair<juce::String, float>> v;
    for (int i = 0; i < NUM_PARAMS; ++i) if (isLaneParam (spec (i).id)) v.push_back ({ spec (i).id, spec (i).def });
    for (const auto& sv : s.values) v.push_back ({ sv.id, sv.value });
    applyLaneSet (s.lanes, v);
    laneSetName = s.name;
    emitSound();
}

juce::StringArray SyreAudioProcessor::laneSetFiles()
{
    juce::StringArray a;
    for (const auto& f : laneSetFolder().findChildFiles (juce::File::findFiles, false, "*.json")) a.add (f.getFileName());
    a.sortNatural();
    return a;
}

bool SyreAudioProcessor::saveLaneSet (const juce::String& wanted)
{
    const auto name = wanted.trim().substring (0, 40);
    const auto legal = juce::File::createLegalFileName (name).trim();
    if (legal.isEmpty()) { notice ("Give the lane set a name first"); return false; }
    auto f = laneSetFolder().getChildFile (legal + ".json");
    for (int k = 2; f.existsAsFile() && juce::JSON::parse (f).getProperty ("name", name).toString() != name && k < 100; ++k) f = laneSetFolder().getChildFile (legal + " " + juce::String (k) + ".json");
    if (! f.replaceWithText (juce::JSON::toString (laneSetJson (name), false))) { notice ("Could not write " + f.getFullPathName()); return false; }
    laneSetName = name;
    emitUserList(); emitSound();
    notice ("Saved the lane set " + name);
    return true;
}

bool SyreAudioProcessor::loadLaneSet (const juce::String& fileName)
{
    const auto f = laneSetFolder().getChildFile (juce::File::createLegalFileName (fileName));
    const auto v = juce::JSON::parse (f.loadFileAsString());
    if (! v.isObject() || v.getProperty ("app", "").toString() != APP_LANES) { notice ("That file is not a Syre lane set"); return false; }
    std::vector<std::pair<juce::String, float>> vals;
    for (int i = 0; i < NUM_PARAMS; ++i) if (isLaneParam (spec (i).id)) vals.push_back ({ spec (i).id, spec (i).def });
    if (auto* o = v.getProperty ("params", juce::var()).getDynamicObject())
        for (auto& kv : o->getProperties()) vals.push_back ({ kv.name.toString(), (float) (double) kv.value });
    applyLaneSet (v.getProperty ("lanes", "").toString(), vals);
    laneSetName = v.getProperty ("name", f.getFileNameWithoutExtension()).toString();
    emitSound();
    return true;
}

bool SyreAudioProcessor::deleteLaneSet (const juce::String& fileName)
{
    const auto f = laneSetFolder().getChildFile (juce::File::createLegalFileName (fileName));
    if (! f.existsAsFile()) return false;
    const auto bin = patchFolder().getChildFile ("Deleted");
    bin.createDirectory();
    const bool ok = f.moveFileTo (bin.getNonexistentChildFile (f.getFileNameWithoutExtension() + " (lane set)", ".json", false));
    notice (ok ? "Moved to the Deleted folder" : "Could not move the file");
    emitUserList();
    return ok;
}

//==============================================================================
void SyreAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    followSound();
    if (auto xml = apvts.copyState().createXml())
    {
        xml->setAttribute ("lanes", juce::String (codec.getState()));
        xml->setAttribute ("laneLocks", laneLocks);
        xml->setAttribute ("laneSet", laneSetName);
        xml->setAttribute ("trim", (double) trimDb);
        xml->setAttribute ("bwfx", rackMorph.own());
        xml->setAttribute ("ccmap", midiLearn.toString (ids));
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
        xml->setAttribute ("build", SY_BUILD_ID);
        copyXmlToBinary (*xml, dest);
    }
}

void SyreAudioProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
    const auto rack = xml->getStringAttribute ("bwfx"), lanes = xml->getStringAttribute ("lanes");
    midiLearn.fromString (xml->getStringAttribute ("ccmap"), ids);
    const auto kind = xml->getStringAttribute ("soundKind", "factory"), name = xml->getStringAttribute ("soundName"), file = xml->getStringAttribute ("soundFile");
    int index = xml->getIntAttribute ("soundIndex", 0);
    const auto set = xml->getStringAttribute ("laneSet");
    const float trim = (float) xml->getDoubleAttribute ("trim", 0.0);
    laneLocks = xml->getIntAttribute ("laneLocks", 0);
    const auto mKind = xml->getStringAttribute ("morphKind"), mName = xml->getStringAttribute ("morphName"), mGroup = xml->getStringAttribute ("morphGroup"), mFile = xml->getStringAttribute ("morphFile");
    const auto mSound = juce::JSON::parse (xml->getStringAttribute ("morphSound")); const int mIndex = xml->getIntAttribute ("morphIndex", 0);
    for (auto* a : { "morphKind", "morphIndex", "morphName", "morphGroup", "morphFile", "morphSound" }) xml->removeAttribute (a);
    for (auto* a : { "lanes", "laneLocks", "laneSet", "trim", "bwfx", "ccmap", "soundKind", "soundIndex", "soundName", "soundFile", "build" }) xml->removeAttribute (a);

    //  a project from before a parameter existed gets its default, not whatever was there
    for (int i = 0; i < NUM_PARAMS; ++i)
        if (xml->getChildByAttribute ("id", ids[i]) == nullptr)
        {
            auto* c = xml->createNewChildElement ("PARAM");
            c->setAttribute ("id", ids[i]); c->setAttribute ("value", spec (i).def);
        }

    if (kind == "factory")
    {
        for (int i = 0; i < numSounds(); ++i) if (name == factorySound (i).name) index = i;     // found by name: the bank may have been re-ordered since
        index = juce::jlimit (0, numSounds() - 1, index);
    }
    auto* which = xml->getChildByAttribute ("id", "sound");
    if (which == nullptr) { which = xml->createNewChildElement ("PARAM"); which->setAttribute ("id", "sound"); }
    which->setAttribute ("value", kind == "factory" ? index + 1 : 0);

    beginChange();
    choice.want = kind == "factory" ? index + 1 : 0;
    apvts.replaceState (juce::ValueTree::fromXml (*xml));
    codec.setState (defaultLanes); codec.setState (lanes.toStdString());
    pushLanes();
    setTrim (trim);
    rackMorph.setOwn (rack);
    if (mSound.isObject()) setMorphTo (mSound, mKind, mIndex, mName, mGroup, mFile); else clearMorphTo();
    endChange();

    loaded = currentValues(); loadedLanes = codec.getState(); lanesEdited = false;
    if (kind == "factory")
    {
        //  found by name: the bank may have been re-ordered since
        for (int i = 0; i < numSounds(); ++i) if (name == factorySound (i).name) index = i;
        index = juce::jlimit (0, numSounds() - 1, index);
        describeFactory (index);
        loaded = factoryValues (index);
        const auto now = codec.getState();                 // what the factory sound's lanes are, as text
        codec.setState (defaultLanes); codec.setState (factorySound (index).lanes); loadedLanes = codec.getState(); lanesEdited = false;
        codec.setState (now);
    }
    else { sound = {}; sound.kind = "user"; sound.name = name; sound.file = file; sound.group = "YOURS"; sound.about = "Your own sound."; }
    laneSetName = set;
    lanesEdited = juce::String (codec.getState()) != loadedLanes;
    uiHasState = false;                                 // the panel is told everything again
}

juce::AudioProcessorEditor* SyreAudioProcessor::createEditor() { return new SyreAudioProcessorEditor (*this); }

//==============================================================================
void SyreAudioProcessor::notice (const juce::String& m) { if (emitToUi) emitToUi ("notice", m); }
void SyreAudioProcessor::emitBwfx() { if (emitToUi) rackMorph.edit ([this] { emitToUi ("bwfx", bwfx_juce::stateVar (bwfxRack)); }); }

void SyreAudioProcessor::emitLanes()
{
    if (! emitToUi) return;
    auto* o = new juce::DynamicObject();
    o->setProperty ("text", juce::String (codec.getState()));
    o->setProperty ("locks", laneLocks);
    emitToUi ("lanes", juce::var (o));
}

void SyreAudioProcessor::emitSound()
{
    if (! emitToUi) return;
    auto* o = new juce::DynamicObject();
    o->setProperty ("kind", sound.kind);   o->setProperty ("index", sound.index);
    o->setProperty ("name", sound.name);   o->setProperty ("group", sound.group);
    o->setProperty ("about", sound.about); o->setProperty ("file", sound.file);
    o->setProperty ("laneSet", laneSetName);
    o->setProperty ("edited", wasEdited);
    juce::Array<juce::var> a;
    for (auto v : loaded) a.add (v);
    o->setProperty ("loaded", a);
    emitToUi ("sound", juce::var (o));
}

void SyreAudioProcessor::emitUserList()
{
    if (! emitToUi) return;
    const auto list = [] (const juce::File& dir, const juce::StringArray& files, const char* app)
    {
        juce::Array<juce::var> a;
        for (const auto& file : files)
        {
            const auto v = juce::JSON::parse (dir.getChildFile (file).loadFileAsString());
            if (! v.isObject() || v.getProperty ("app", "").toString() != app) continue;
            auto* o = new juce::DynamicObject();
            o->setProperty ("file", file);
            o->setProperty ("name", v.getProperty ("name", file.upToLastOccurrenceOf (".", false, false)));
            a.add (juce::var (o));
        }
        return a;
    };
    emitToUi ("userSounds", list (patchFolder(), userSoundFiles(), APP));
    emitToUi ("userLaneSets", list (laneSetFolder(), laneSetFiles(), APP_LANES));
}

void SyreAudioProcessor::emitInitialState()
{
    if (! emitToUi) return;
    auto* o = new juce::DynamicObject();
    o->setProperty ("build", SY_BUILD_ID);
    o->setProperty ("prefs", settings().getValue ("prefs"));     // the player's own: hints, size; never in a sound or a project
    juce::Array<juce::var> ps;
    for (int i = 0; i < NUM_PARAMS; ++i)
    {
        const Spec& s = spec (i);
        auto* e = new juce::DynamicObject();
        e->setProperty ("id", s.id);   e->setProperty ("name", s.name); e->setProperty ("group", s.group);
        e->setProperty ("kind", (int) s.kind); e->setProperty ("lo", s.lo);   e->setProperty ("hi", s.hi);
        e->setProperty ("def", s.def); e->setProperty ("flags", s.flags); e->setProperty ("hint", s.hint);
        if (s.choices != nullptr) e->setProperty ("choices", s.choices);
        const float v = raw[(size_t) i]->load();
        e->setProperty ("v", v);
        lastSent[(size_t) i] = v;
        ps.add (juce::var (e));
    }
    o->setProperty ("params", ps);
    juce::Array<juce::var> fs, ls, ln;
    for (int i = 0; i < numSounds(); ++i)
    {
        auto* e = new juce::DynamicObject();
        e->setProperty ("name", factorySound (i).name); e->setProperty ("group", factorySound (i).group); e->setProperty ("about", factorySound (i).about);
        fs.add (juce::var (e));
    }
    for (int i = 0; i < numLaneSets(); ++i)
    {
        auto* e = new juce::DynamicObject();
        e->setProperty ("name", factoryLaneSet (i).name); e->setProperty ("about", factoryLaneSet (i).about);
        ls.add (juce::var (e));
    }
    for (int l = 0; l < NUM_LANES; ++l) ln.add (laneName (l));
    o->setProperty ("factory", fs);
    o->setProperty ("laneSets", ls);
    o->setProperty ("laneNames", ln);
    o->setProperty ("lanes", juce::String (codec.getState()));
    o->setProperty ("locks", laneLocks);
    o->setProperty ("demo", demo.load());
    //  the pictures that replace drawn parts of the panel (docs/PANEL-PARTS.md)
    juce::Array<juce::var> dec;
    for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
    {
        const juce::String f (BinaryData::originalFilenames[i]);
        if (f.endsWithIgnoreCase (".png")) dec.add (f.dropLastCharacters (4));
    }
    o->setProperty ("decals", dec);
    emitToUi ("initialState", juce::var (o));
    emitMorph();
    emitSound();
    emitBwfx();
    emitUserList();
    midiLearn.dirty = true;
    meterIdle = false;
}

//  a value the panel did not move itself - host, MIDI, a sound - still moves the control
void SyreAudioProcessor::emitParamEcho()
{
    if (auto u = midiLearn.takeUpdate (ids); u.isObject()) emitToUi ("ccmap", u);
    juce::DynamicObject::Ptr o = new juce::DynamicObject();
    int changed = 0; bool edited = false;
    for (int i = 0; i < NUM_PARAMS; ++i)
    {
        const float v = raw[(size_t) i]->load();
        if (std::abs (v - lastSent[(size_t) i]) > 1.0e-6f) { lastSent[(size_t) i] = v; o->setProperty (ids[i], v); ++changed; }
        if ((spec (i).flags & F_NOSTORE) == 0 && std::abs (valueToNorm (i, v) - valueToNorm (i, loaded[(size_t) i])) > 5.0e-4f) edited = true;
    }
    if (changed > 0) emitToUi ("hostParam", juce::var (o.get()));
    edited = edited || lanesEdited;
    if (edited != wasEdited) { wasEdited = edited; emitToUi ("edited", edited); }
}

void SyreAudioProcessor::emitMeter()
{
    const Meter& m = engine().meter();
    const float pk = outPeak.exchange (0.f);
    const bool idle = pk < 1.0e-5f && ! m.gate && m.replyAmp < 1.0e-4f && ! demo.load();
    if (idle && meterIdle) return;                      // silent and untouched: the panel has nothing to move
    meterIdle = idle;

    auto* o = new juce::DynamicObject();
    o->setProperty ("pk", pk);             o->setProperty ("env", m.env);     o->setProperty ("amp", m.amp);
    o->setProperty ("cap", m.accentCharge); o->setProperty ("cut", m.cutoffHz); o->setProperty ("pitch", m.pitch);
    o->setProperty ("note", m.gate ? m.note : -1); o->setProperty ("acc", m.accent); o->setProperty ("sl", m.sliding);
    o->setProperty ("count", (int) m.noteCount);
    o->setProperty ("px", m.placeX);       o->setProperty ("py", m.placeY);   o->setProperty ("anger", m.anger);
    o->setProperty ("rep", m.replyAmp);    o->setProperty ("eng", m.engine);  o->setProperty ("filt", m.filter);
    o->setProperty ("idle", idle);         o->setProperty ("demo", demoStep.load());
    juce::Array<juce::var> st, g;
    for (int l = 0; l < NUM_LANES; ++l) st.add (m.laneStep[l]);
    for (int k = 0; k < 12; ++k) g.add (std::round (m.grudge[k] * 100.f) / 100.f);
    o->setProperty ("steps", st); o->setProperty ("grudge", g);
    emitToUi ("meter", juce::var (o));
}

void SyreAudioProcessor::timerCallback()
{
    if (change.load() == 0) followSound();
    ++tickCount;
    if (! isNonRealtime()) { rackMorph.tick (morphTo.on ? raw[(size_t) p_morph]->load() : 0.f); if (tickCount % 2 == 0) bwfxRack.service(); }
    if (! emitToUi) return;
    if (! uiHasState.load()) { if (tickCount % 5 == 0) emitInitialState(); return; }
    emitParamEcho();
    emitMeter();
}

//==============================================================================
void SyreAudioProcessor::uiMidiMessage (juce::MidiMessage m)
{
    if (! uiMidiReady) return;
    m.setTimeStamp (juce::Time::getMillisecondCounterHiRes() * 0.001);
    uiMidi.addMessageToQueue (m);
}

void SyreAudioProcessor::uiClosed()
{
    for (int n : uiNotes) uiMidiMessage (juce::MidiMessage::noteOff (1, n));
    uiNotes.clear();
    demo = false;
    midiLearn.learnIdx = -1;
    uiHasState = false;
}

void SyreAudioProcessor::handleUiMessage (const juce::var& msg)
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
    if (midiLearn.handleMessage (k, *o, ids)) return;
    if (k == "g")                                       // a touch, so the host's automation and Configure see it
    {
        if (auto* p = apvts.getParameter (str ("id"))) { if ((bool) o->getProperty ("on")) p->beginChangeGesture(); else p->endChangeGesture(); }
        return;
    }
    if (k == "p") { setParamById (str ("id"), (float) num ("v", 0.0), true); return; }
    if (k == "n")
    {
        const int n = juce::jlimit (0, 127, (int) num ("n", 36));
        if ((bool) o->getProperty ("on")) { uiNotes.insert (n); uiMidiMessage (juce::MidiMessage::noteOn (1, n, (float) juce::jlimit (0.05, 1.0, num ("vel", 0.7)))); }
        else { uiNotes.erase (n); uiMidiMessage (juce::MidiMessage::noteOff (1, n)); }
        return;
    }
    if (k == "bend")  { uiMidiMessage (juce::MidiMessage::pitchWheel (1, juce::jlimit (0, 16383, (int) std::lround (8192.0 + 8191.0 * num ("v", 0.0))))); return; }
    if (k == "allOff") { demo = false; if (emitToUi) emitToUi ("demo", false); wantAllOff = true; uiNotes.clear(); return; }
    if (k == "demo")   { setDemo ((bool) o->getProperty ("on")); return; }
    if (k == "lanes")  { if (str ("text").length() < 20000) setLanesText (str ("text"), true); return; }
    if (k == "locks")  { laneLocks = (int) num ("v", 0) & ((1 << NUM_LANES) - 1); return; }
    //  another sound is chosen: it is heard as it is.  The one MORPH goes to stays
    if (k == "factory" || k == "userLoad") setParamById ("morph", 0.f, false);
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
    if (k == "laneSet")       { loadFactoryLaneSet ((int) num ("i", 0)); return; }
    if (k == "laneSetLoad")   { loadLaneSet (str ("file")); return; }
    if (k == "laneSetSave")   { saveLaneSet (str ("name")); return; }
    if (k == "laneSetDelete") { deleteLaneSet (str ("file")); return; }
    /*  Undo across a change of sound or lane set: the whole sound as it stood is kept here under a tag the panel names.  */
    if (k == "keep" || k == "restore")
    {
        auto now = soundJson (sound.name);
        auto* s = now.getDynamicObject();
        s->setProperty ("kind", sound.kind); s->setProperty ("index", sound.index); s->setProperty ("file", sound.file);
        s->setProperty ("group", sound.group); s->setProperty ("about", sound.about); s->setProperty ("laneSet", laneSetName);
        juce::Array<juce::var> was; for (auto v : loaded) was.add (v);
        s->setProperty ("loaded", was); s->setProperty ("loadedLanes", loadedLanes);
        const auto from = str ("from"), to = str ("to");
        if (to.isNotEmpty())           // the panel keeps 80 steps back, each with a sound before and after: the oldest go first, never all at once
        {
            if (undoSounds.find (to) == undoSounds.end()) undoOrder.push_back (to);
            undoSounds[to] = now;
            while (undoOrder.size() > 200) { undoSounds.erase (undoOrder.front()); undoOrder.pop_front(); }
        }
        if (k == "keep") return;
        const auto it = undoSounds.find (from);
        if (it == undoSounds.end()) { notice ("That step is no longer kept"); return; }
        const auto v = it->second;
        applySoundJson (v, v.getProperty ("kind", "").toString() == "factory" ? juce::jlimit (0, numSounds() - 1, (int) v.getProperty ("index", 0)) + 1 : 0);
        if (v.getProperty ("kind", "").toString() == "factory") describeFactory (juce::jlimit (0, numSounds() - 1, (int) v.getProperty ("index", 0)));
        else { sound = {}; sound.kind = "user"; sound.name = v.getProperty ("name", "").toString(); sound.file = v.getProperty ("file", "").toString(); sound.group = "YOURS"; sound.about = "Your own sound."; }
        laneSetName = v.getProperty ("laneSet", "").toString();
        if (auto* a = v.getProperty ("loaded", juce::var()).getArray())
            if (a->size() == NUM_PARAMS) for (int i = 0; i < NUM_PARAMS; ++i) loaded[(size_t) i] = (float) (double) (*a)[i];
        loadedLanes = v.getProperty ("loadedLanes", "").toString(); lanesEdited = juce::String (codec.getState()) != loadedLanes;
        emitSound();
        return;
    }
    if (k == "bwfx") { bool tell = false; rackMorph.edit ([&] { tell = bwfx_juce::handleMessage (bwfxRack, apvts, msg); }); if (tell) emitBwfx(); return; }
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SyreAudioProcessor(); }
