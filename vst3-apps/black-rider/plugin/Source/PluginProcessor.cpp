#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "bwfx_juce.h"
#include "brokild_paths.h"

namespace
{
    const juce::String DOT = juce::String (juce::CharPointer_UTF8 ("\xc2\xb7"));

    juce::String fmtValue (const bk::PSpec& s, float v)
    {
        using namespace bk;
        switch (s.kind)
        {
            case KP_SW:    return v >= 0.5f ? "ON" : "OFF";
            case KP_HZ:
            {
                const float f = xmap (v, s.lo, s.hi);
                return f < 100.0f ? juce::String (f, 2) + " Hz"
                     : f < 1000.0f ? juce::String (f, 0) + " Hz" : juce::String (f / 1000.0f, 2) + " kHz";
            }
            case KP_MS:
            {
                const float ms = xmap (v, s.lo, s.hi);
                return ms < 100.0f ? juce::String (ms, 1) + " ms"
                     : ms < 1000.0f ? juce::String (ms, 0) + " ms" : juce::String (ms / 1000.0f, 2) + " s";
            }
            case KP_GLIDE:
            {
                const float ms = glideMs (v);
                return ms <= 0.0f ? "OFF" : (ms < 1000.0f ? juce::String (ms, 0) + " ms" : juce::String (ms / 1000.0f, 2) + " s");
            }
            case KP_LIST:
            {
                int n = 0; auto names = listNames (s.id, n);
                const int i = juce::jlimit (0, std::max (0, n - 1), (int) std::round (v));
                return names != nullptr && n > 0 ? juce::String (names[i]) : juce::String (i);
            }
            case KP_INT:
            {
                const int i = (int) std::round (v);
                if (juce::String (s.id).endsWith ("src")) return juce::String (sourceName (i));
                if (juce::String (s.id).endsWith ("dst")) return juce::String (destName (i));
                return juce::String (i) + (juce::String (s.id) == "bend" ? " semi" : "");
            }
            case KP_SEMI:  { const int st = (int) std::round ((v - 0.5f) * 24.0f); return (st > 0 ? "+" : "") + juce::String (st) + " semi"; }
            case KP_CENT:  { const float c = (v - 0.5f) * s.lo; return (c >= 0 ? "+" : "") + juce::String (c, 0) + " cents"; }
            case KP_CENTU: return juce::String (v * s.lo, 0) + " cents";
            case KP_BIPOL: { const float c = (v - 0.5f) * 200.0f; return (c >= 0 ? "+" : "") + juce::String (c, 0) + " %"; }
            case KP_VOL:   { const float g = v < 0.005f ? 0.0f : 2.0f * v * v; return g <= 0.0f ? "-inf dB" : juce::String (20.0f * std::log10 (g), 1) + " dB"; }
            case KP_PW:    return juce::String (50.0f + v * 45.0f, 0) + " %";
            default:       return juce::String ((int) std::round (v * 100.0f)) + " %";
        }
    }
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout BlackRiderAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

   #if BK_LIVE
    /*  WHAT THE HOST IS OFFERED, and it is the point of this table. Ableton
        Live fills its device panel by itself only when a plug-in has 64
        parameters or fewer; Black Rider has over a hundred, so its panel opens
        EMPTY and no keyboard knob can be mapped until each parameter has been
        dug out with Configure. Here the stage controls come first, in banks of
        eight (a control surface takes the first eight by itself), and the
        rest are still parameters - saved, learnable by CC on the panel - but
        not offered. Keep automatable + 5 macros + JUCE's Bypass <= 64;
        test/live_host.cpp counts. Never reorder: appending is safe. */
    static const char* const STAGE[] = {
        "lpf", "lpeak", "fenv", "e1d", "lrate", "flfo", "drv", "volume",
        "hpf", "hpeak", "e2a", "e2r", "glide", "dlmix", "dlfb", "spmix",
        "o1lvl", "o2lvl", "o2fine", "sublvl", "nzlvl", "o2fm", "fdrive", "chmix",
        "#set", "fkey", "lpitch", "lwheel", "lwave", "lsync", "fmodel", "udet",
        "o1wave", "o1oct", "o1pw", "o1pwm", "o2wave", "o2oct", "o2pw", "o2pwm",
        "o2sync", "ringlvl", "e1a", "e1s", "e1r", "e2d", "e2s", "mode",
        "dltime", "dltone", "dlwow", "dlsync", "chrate", "chdepth", "drvtone", "spdwell" };
    const auto add = [&layout] (int i, bool offered)
    {
        const auto& s = bk::paramSpec (i);
        const bool stepped = s.kind == bk::KP_LIST || s.kind == bk::KP_INT || s.kind == bk::KP_SW;
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { s.id, 1 }, s.name,
            juce::NormalisableRange<float> (0.0f, bk::paramMax (s), stepped ? 1.0f : 0.0f), s.def,
            juce::AudioParameterFloatAttributes().withAutomatable (offered)
                .withStringFromValueFunction ([i] (float v, int) { return fmtValue (bk::paramSpec (i), v); })));
    };
    std::vector<bool> done ((size_t) bk::numParams(), false);
    for (const auto* id : STAGE)
    {
        if (juce::String (id) == "#set")
        {
            layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "setslot", 1 }, "SET", 1, 8, 1));
            continue;
        }
        for (int i = 0; i < bk::numParams(); ++i)
            if (juce::String (id) == bk::paramSpec (i).id && ! done[(size_t) i]) { add (i, true); done[(size_t) i] = true; }
    }
    bwfx_juce::addMacroParameters (layout);
    for (int i = 0; i < bk::numParams(); ++i) if (! done[(size_t) i]) add (i, false);
    return layout;
   #endif

    for (int i = 0; i < bk::numParams(); ++i)
    {
        const auto& s = bk::paramSpec (i);
        const float hi = bk::paramMax (s);
        const bool stepped = s.kind == bk::KP_LIST || s.kind == bk::KP_INT || s.kind == bk::KP_SW;
        const juce::String sid (s.id);
        const bool automatable = ! (sid == "os" || sid == "seed");   // selectors, not lanes

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { s.id, 1 }, s.name,
            juce::NormalisableRange<float> (0.0f, hi, stepped ? 1.0f : 0.0f),
            s.def,
            juce::AudioParameterFloatAttributes()
                .withAutomatable (automatable)
                .withStringFromValueFunction ([i] (float v, int) { return fmtValue (bk::paramSpec (i), v); })));
    }
    //  the rack's five automatable macros, declared by shared code so
    //  every synth carries the identical five (see bwfx_juce.h)
    bwfx_juce::addMacroParameters (layout);
    return layout;
}

//==============================================================================
BlackRiderAudioProcessor::BlackRiderAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Out", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "BLACKRIDER", createParameterLayout())
{
    for (int i = 0; i < bk::numParams(); ++i) ids.add (bk::paramSpec (i).id);
    raw.reserve ((size_t) ids.size());
    for (const auto& id : ids) raw.push_back (apvts.getRawParameterValue (id));
    lastSent.assign ((size_t) ids.size(), -999.0f);
    for (auto& h : midiHeld) h = false;
    defaultCcMap();
   #if BK_LIVE
    heard.fill (-1); wrote.fill (-1.0f);
    loadKeyboard();                          // the player's own keyboard, learned once
   #endif

    /*  A fresh instance opens on seed 0 so the LED and the sound agree from the
        first frame; a project load calls setStateInformation and replaces it. */
    applySeed (0);

    startTimerHz (BK_LIVE ? 60 : 15);        // bwfxRack.service() — editor open or not; Live recalls its set here too
    bwfxRack.setWorldModConsumed (true);   // this engine maps the SPECTRA bus
}

BlackRiderAudioProcessor::~BlackRiderAudioProcessor()
{
   #if BK_LIVE
    stopTimer();
    masterReference.clear();                 // before the pool: its last job may be about to call back
    scanStop = true;
    scanPool.removeAllJobs (true, 10000);    // never leave a thread running in a DLL that is going away
   #endif
}

bool BlackRiderAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void BlackRiderAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    for (int i = 0; i < bk::numParams(); ++i)
        bk::paramSpec (i).get (engine.p) = raw[(size_t) i]->load();
    engine.prepare (sampleRate, samplesPerBlock);
    bwfxRack.prepare (sampleRate, juce::jmax (64, samplesPerBlock));
   #if BK_LIVE
    preparedBlock = juce::jmax (64, samplesPerBlock);
    poisoned = false;
   #endif
}

void BlackRiderAudioProcessor::pushEvent (const UiEvent& e)
{
    const int w = evWrite.load();
    const int next = (w + 1) % EVQ;
    if (next == evRead.load()) return;          // full: drop, never block
    evq[(size_t) w] = e;
    evWrite.store (next);
}

//==============================================================================
void BlackRiderAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    const int n = buffer.getNumSamples();
    const int nch = buffer.getNumChannels();
    if (n <= 0 || nch <= 0) return;
    buffer.clear();

    if (wantPanic.exchange (false))
    {
        engine.reset(); for (auto& h : midiHeld) h = false;
       #if BK_LIVE
        /*  reset() is about notes; a wheel left up, a bend, a pressure or a
            pedal outlives it. PANIC means everything. */
        engine.allNotesOff(); engine.setWheel (0.0f); engine.setBend (0.0f); engine.setAftertouch (0.0f);
        hostWheel = 0.0f; hostBend = 0.0f; hostAt = 0.0f;
       #endif
    }

   #if BK_LIVE
    takeParams();
   #else
    for (int i = 0; i < bk::numParams(); ++i)
        bk::paramSpec (i).get (engine.p) = raw[(size_t) i]->load();
   #endif

    // host tempo, for the LFO and delay sync (bpm is not a table param)
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto bpm = pos->getBpm())
                if (*bpm > 20.0 && *bpm < 999.0)
                {
                    engine.p.bpm = *bpm;
                    bwfxRack.setBpm (*bpm);   // the world rack syncs too
                }

    // SPECTRA world-mod bus: the rack's characters possess the engine.
    // One block of modulation latency; a neutral bus is bit-identical.
    {
        const bwfx::WorldMod wm = bwfxRack.worldMod();
        engine.setWorldMod (wm.detuneCents, wm.panSpread, wm.tremDepth,
                            wm.tremRate, wm.pitchSag, wm.filterMul);
    }

    // the page's keyboard and wheels
    while (evRead.load() != evWrite.load())
    {
        const auto e = evq[(size_t) evRead.load()];
        evRead.store ((evRead.load() + 1) % EVQ);
        switch (e.kind)
        {
            case 1: engine.noteOn (e.note, e.v); midiHeld[(size_t) juce::jlimit (0, 127, e.note)] = true; break;
            case 2: engine.noteOff (e.note); midiHeld[(size_t) juce::jlimit (0, 127, e.note)] = false; break;
            case 3: engine.setBend (e.v); hostBend = e.v; break;
            case 4: engine.setWheel (e.v); hostWheel = e.v; break;
            case 5: engine.allNotesOff(); for (auto& h : midiHeld) h = false; break;
            default: break;
        }
    }

    auto* L = buffer.getWritePointer (0);
    auto* R = nch >= 2 ? buffer.getWritePointer (1) : nullptr;
    std::vector<float> monoR;
    if (R == nullptr) { monoR.assign ((size_t) n, 0.0f); R = monoR.data(); }

    // render between MIDI events so a note lands where it was played
    int last = 0;
    for (const auto meta : midi)
    {
        const int pos = juce::jlimit (0, n, meta.samplePosition);
        if (pos > last) { engine.process (L + last, R + last, pos - last); last = pos; }

        const auto m = meta.getMessage();
        if      (m.isNoteOn())        { engine.noteOn (m.getNoteNumber(), m.getFloatVelocity()); midiHeld[(size_t) m.getNoteNumber()] = true; }
        else if (m.isNoteOff())       { engine.noteOff (m.getNoteNumber()); midiHeld[(size_t) m.getNoteNumber()] = false; }
        else if (m.isPitchWheel())    { const float b = (m.getPitchWheelValue() - 8192) / 8192.0f; engine.setBend (b); hostBend = b; }
        else if (m.isController())
        {
            const int cc = m.getControllerNumber(), v = m.getControllerValue();
           #if BK_LIVE
            if (cc == 1 && v <= 2) { engine.setWheel (0.0f); hostWheel = 0.0f; }   // a worn wheel does not quite come home
            else
           #endif
            if (cc == 1)       { engine.setWheel (v / 127.0f); hostWheel = v / 127.0f; }
            else if (cc == 64) engine.setSustain (v >= 64);
            else if (cc == 120 || cc == 123) { engine.allNotesOff(); for (auto& h : midiHeld) h = false; }
            else if (! ccReserved (cc))
            {
                // MIDI learn: the next free CC binds to the armed knob...
                const int armed = learnIdx.exchange (-1);
                if (armed >= 0 && armed < numCcTargets()) bindCc (cc, armed);

               #if BK_LIVE
                if (armed >= 0) keyboardEdited = true;
                ccArrived (cc, v);
                continue;
               #endif

                // ...and a bound CC moves its parameter (0..127 -> full range)
                const int pi = ccMap[(size_t) cc].load();
                if (pi >= 0 && pi < ids.size())
                    if (auto* prm = apvts.getParameter (ids[pi]))
                        prm->setValueNotifyingHost (v / 127.0f);
            }
        }
       #if BK_LIVE
        else if (m.isProgramChange())   { if (m.getProgramChangeNumber() < SLOTS) wantSlot = m.getProgramChangeNumber(); }
       #endif
        else if (m.isChannelPressure()) { engine.setAftertouch (m.getChannelPressureValue() / 127.0f); hostAt = m.getChannelPressureValue() / 127.0f; }
        else if (m.isAftertouch())      { engine.setAftertouch (m.getAfterTouchValue() / 127.0f); hostAt = m.getAfterTouchValue() / 127.0f; }
        else if (m.isAllNotesOff() || m.isAllSoundOff()) { engine.allNotesOff(); for (auto& h : midiHeld) h = false; }
    }
    if (n > last) engine.process (L + last, R + last, n - last);

    // The world rack: one extra stage after the engine. Empty = returns
    // without touching the buffers (bit-identical, the additive contract).
    bwfx_juce::pushMacros (bwfxRack, apvts);   // the five host macros
   #if BK_LIVE
    for (int at = 0; at < n; at += preparedBlock)        // a host may send more than it announced
        bwfxRack.process (L + at, R + at, juce::jmin (preparedBlock, n - at));

    /*  The last gate. The engine cleans itself; a rack with feedback in it can
        only be cured by building it anew, which the timer does. Until then:
        silence, never noise. */
    bool sick = poisoned.load() || engine.badSamples > 0;
    for (int i = 0; i < n; ++i)
    {
        const float a = std::abs (L[i]) + std::abs (R[i]);
        if (! (a < 64.0f)) sick = true;                  // written so that NaN lands here too
    }
    if (sick)
    {
        juce::FloatVectorOperations::clear (L, n); juce::FloatVectorOperations::clear (R, n);
        poisoned = true;
    }
   #else
    bwfxRack.process (L, R, n);
   #endif

    if (nch == 1)
        for (int i = 0; i < n; ++i) L[i] = 0.5f * (L[i] + R[i]);
}

//==============================================================================
void BlackRiderAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
    {
        // the world rack rides as one attribute; old builds simply ignore it
        xml->setAttribute ("bwfx", juce::String (bwfxRack.toJson()));
        xml->setAttribute ("ccmap", ccMapToString());
       #if BK_LIVE
        xml->setAttribute ("live", getLive());
        {
            const juce::ScopedLock sl (liveLock);
            for (int i = 0; i < SLOTS; ++i) xml->setAttribute ("slot" + juce::String (i + 1), slots[(size_t) i]);
            xml->setAttribute ("liveName", liveName);
            xml->setAttribute ("slotNow", slotNow);
        }
        xml->setAttribute ("liveZoomSmall", (double) liveScale[0].load());
        xml->setAttribute ("liveZoomBig",   (double) liveScale[1].load());
       #endif
        copyXmlToBinary (*xml, dest);
    }
}

void BlackRiderAudioProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
           #if BK_LIVE
            const PatchGuard whole (*this);
           #endif
            // pre-BWFX projects have no attribute -> the default empty rack
            bwfxRack.fromJson (xml->getStringAttribute ("bwfx").toStdString());
            emitBwfx();
            xml->removeAttribute ("bwfx");
            // older projects have no map -> the shipped defaults
            if (xml->hasAttribute ("ccmap")) ccMapFromString (xml->getStringAttribute ("ccmap"));
            else defaultCcMap();
            xml->removeAttribute ("ccmap");
           #if BK_LIVE
            setLive (xml->getStringAttribute ("live"));
            liveScale[0] = juce::jlimit (0.4f, 3.0f, (float) xml->getDoubleAttribute ("liveZoomSmall", 1.0));
            liveScale[1] = juce::jlimit (0.4f, 3.0f, (float) xml->getDoubleAttribute ("liveZoomBig", 1.0));
            {
                const juce::ScopedLock sl (liveLock);
                for (int i = 0; i < SLOTS; ++i)
                {
                    const auto a = "slot" + juce::String (i + 1);
                    slots[(size_t) i] = xml->getStringAttribute (a);
                    xml->removeAttribute (a);
                }
                liveName = xml->getStringAttribute ("liveName", liveName);
                slotNow = xml->getIntAttribute ("slotNow", -1);
            }
            for (auto* a : { "live", "liveZoomSmall", "liveZoomBig", "liveName", "slotNow" }) xml->removeAttribute (a);
            restoring = true;            // the SET parameter coming back is not somebody choosing a slot
           #endif
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
           #if BK_LIVE
            slotParamSeen = juce::roundToInt (apvts.getRawParameterValue ("setslot")->load());
            wantSlot = -1;
            restoring = false;
           #endif
            uiHasState = false;
            lastSent.assign ((size_t) ids.size(), -999.0f);
        }
}

juce::AudioProcessorEditor* BlackRiderAudioProcessor::createEditor()
{
    return new BlackRiderAudioProcessorEditor (*this);
}

//==============================================================================
void BlackRiderAudioProcessor::setParamById (const juce::String& id, float value, bool fromUi)
{
    if (auto* prm = apvts.getParameter (id))
    {
        if (! std::isfinite (value)) return;             // a damaged file must not reach the sound
        prm->setValueNotifyingHost (prm->convertTo0to1 (value));
        const int idx = ids.indexOf (id);
        if (idx >= 0) lastSent[(size_t) idx] = fromUi ? value : -999.0f;
    }
}

//==============================================================================
void BlackRiderAudioProcessor::bindCc (int cc, int paramIdx)
{
    if (cc < 0 || cc > 127) return;
    unbindParam (paramIdx);                  // one CC per knob
    ccMap[(size_t) cc] = paramIdx;
    ccMapDirty = true;
}

void BlackRiderAudioProcessor::unbindParam (int paramIdx)
{
    for (auto& m : ccMap) if (m.load() == paramIdx) m = -1;
    ccMapDirty = true;
}

void BlackRiderAudioProcessor::defaultCcMap()
{
    for (auto& m : ccMap) m = -1;
    const int cut = ids.indexOf ("lpf"), res = ids.indexOf ("lpeak");
    if (cut >= 0) ccMap[74] = cut;           // the General MIDI "brightness" knob
    if (res >= 0) ccMap[71] = res;           // ...and "resonance"
    ccMapDirty = true;
}

juce::String BlackRiderAudioProcessor::ccMapToString() const
{
    juce::StringArray parts;
    for (int cc = 0; cc < 128; ++cc)
    {
        const int pi = ccMap[(size_t) cc].load();
        if (pi >= 0 && pi < numCcTargets()) parts.add (juce::String (cc) + "=" + ccTargetName (pi));
    }
    return parts.joinIntoString (",");
}

void BlackRiderAudioProcessor::ccMapFromString (const juce::String& s)
{
    for (auto& m : ccMap) m = -1;
    for (const auto& part : juce::StringArray::fromTokens (s, ",", ""))
    {
        const int cc = part.upToFirstOccurrenceOf ("=", false, false).getIntValue();
        const int pi = ccTarget (part.fromFirstOccurrenceOf ("=", false, false));
        if (cc >= 0 && cc < 128 && pi >= 0 && ! ccReserved (cc)) ccMap[(size_t) cc] = pi;
    }
    ccMapDirty = true;
}

int BlackRiderAudioProcessor::numCcTargets() const { return ids.size() + (BK_LIVE ? 8 : 0); }

int BlackRiderAudioProcessor::ccTarget (const juce::String& name) const
{
    if (BK_LIVE && name.startsWith ("slot"))
    {
        const int n = name.substring (4).getIntValue();
        return n >= 1 && n <= 8 ? ids.size() + n - 1 : -1;
    }
    return ids.indexOf (name);
}

juce::String BlackRiderAudioProcessor::ccTargetName (int i) const
{
    return i < ids.size() ? ids[i] : "slot" + juce::String (i - ids.size() + 1);
}

#if BK_LIVE
//==============================================================================
/*  A keyboard's knob after a change of patch stands somewhere else than the
    parameter does. With PICK UP on it is ignored until it passes the value the
    sound has (or comes within a hair of it), and from there it has it, until
    something else moves the parameter. Switches and lists always obey: they
    are sent by buttons, and a button has nowhere to pick up from. */
void BlackRiderAudioProcessor::takeParams()
{
    const int s = patchSeq.load (std::memory_order_acquire);
    if (s & 1) return;
    bk::Params q = engine.p;
    for (int i = 0; i < bk::numParams(); ++i)
        bk::paramSpec (i).get (q) = raw[(size_t) i]->load();
    if (patchSeq.load (std::memory_order_acquire) == s) engine.p = q;
}

/*  The macros are the host's, so no patch used to own them and one turned up
    in the last song bent the next. A Live patch saves its own; one that says
    nothing means zero. */
void BlackRiderAudioProcessor::clearMacros()
{
    for (int i = 0; i < bwfx::kMacros; ++i) setParamById (bwfx_juce::macroParamId (i), 0.0f);
}

void BlackRiderAudioProcessor::ccArrived (int cc, int value)
{
    const int prev = heard[(size_t) cc];
    heard[(size_t) cc] = value;
    monCc = cc; monVal = value; ++monCount;

    const int pi = ccMap[(size_t) cc].load();
    if (pi < 0 || pi >= numCcTargets()) return;

    if (pi >= ids.size())          // a slot of the set: a press, however the pad spells it
    {
        if (value >= 64 && (prev < 64 || prev == value)) wantSlot = pi - ids.size();
        return;
    }

    auto* prm = apvts.getParameter (ids[pi]);
    if (prm == nullptr) return;
    const auto kind = bk::paramSpec (pi).kind;
    const bool stepped = kind == bk::KP_LIST || kind == bk::KP_INT || kind == bk::KP_SW;
    const float now = (float) value / 127.0f, cur = prm->getValue();

    if (pickup.load() && ! stepped && std::abs (cur - wrote[(size_t) cc]) > 0.002f)
    {
        const bool crossed = prev >= 0 && ((float) prev / 127.0f - cur) * (now - cur) <= 0.0f;
        if (! crossed && std::abs (now - cur) > 0.03f) { waitTarget = pi; ++waitCount; return; }
    }
    prm->setValueNotifyingHost (now);
    wrote[(size_t) cc] = prm->getValue();
}

void BlackRiderAudioProcessor::saveKeyboard()
{
    auto& s = userSettings();
    s.reload();                              // another instance may have written since
    s.setValue ("liveKeyboard", ccMapToString());
    s.saveIfNeeded();
}

bool BlackRiderAudioProcessor::loadKeyboard()
{
    auto& s = userSettings();
    s.reload();
    if (! s.containsKey ("liveKeyboard")) return false;
    ccMapFromString (s.getValue ("liveKeyboard"));
    return true;
}

//==============================================================================
void BlackRiderAudioProcessor::storeSlot (int i)
{
    if (i < 0 || i >= SLOTS) return;
    const auto json = patchJson (liveName);
    { const juce::ScopedLock sl (liveLock); slots[(size_t) i] = json; slotNow = i; }
    emitSet();
    notice ("SET " + juce::String (i + 1) + " STORED");
}

void BlackRiderAudioProcessor::recallSlot (int i)
{
    if (i < 0 || i >= SLOTS) return;
    juce::String json;
    { const juce::ScopedLock sl (liveLock); json = slots[(size_t) i]; }
    if (json.isEmpty()) { notice ("SET " + juce::String (i + 1) + " IS EMPTY"); return; }
    applyPatchJson (json, juce::JSON::parse (json).getProperty ("name", "").toString());
    slotNow = i;
    slotParamSeen = i + 1;                   // before the parameter: its echo is not a new choice
    setParamById ("setslot", (float) (i + 1));
    emitSet();
    notice ("SET " + juce::String (i + 1) + "   " + liveName.toUpperCase());
}

void BlackRiderAudioProcessor::emitSet()
{
    if (! emitToUi) return;
    juce::Array<juce::var> names;
    {
        const juce::ScopedLock sl (liveLock);
        for (const auto& s : slots) names.add (s.isEmpty() ? juce::String() : juce::JSON::parse (s).getProperty ("name", "PATCH").toString());
    }
    auto* o = new juce::DynamicObject();
    o->setProperty ("names", names);
    o->setProperty ("now", slotNow);
    o->setProperty ("name", liveName);
    emitToUi ("set", juce::var (o));
}

void BlackRiderAudioProcessor::liveTimer()
{
    if (keyboardEdited.exchange (false)) saveKeyboard();
    if (poisoned.load())
    {
        suspendProcessing (true);
        engine.reset();
        bwfxRack.prepare (getSampleRate() > 0 ? getSampleRate() : 48000.0, preparedBlock);
        poisoned = false;
        suspendProcessing (false);
        ++rescues;
        notice ("SOUND RESTARTED");
    }
    if (restoring.load()) return;
    const int want = wantSlot.exchange (-1);
    if (want >= 0) recallSlot (want);
    const int sp = juce::roundToInt (apvts.getRawParameterValue ("setslot")->load());
    if (sp != slotParamSeen.load()) { slotParamSeen = sp; recallSlot (sp - 1); }
}
#endif

void BlackRiderAudioProcessor::emitCcMap()
{
    if (! emitToUi) return;
    auto* m = new juce::DynamicObject();
    for (int cc = 0; cc < 128; ++cc)
    {
        const int pi = ccMap[(size_t) cc].load();
        if (pi >= 0 && pi < numCcTargets()) m->setProperty (ccTargetName (pi), cc);
    }
    auto* o = new juce::DynamicObject();
    o->setProperty ("map", juce::var (m));
    o->setProperty ("learn", learnIdx.load() >= 0 ? ccTargetName (learnIdx.load()) : juce::String());
    emitToUi ("ccmap", juce::var (o));
}

void BlackRiderAudioProcessor::notice (const juce::String& msg)
{
    if (! emitToUi) return;
    auto* o = new juce::DynamicObject();
    o->setProperty ("msg", msg);
    emitToUi ("notice", juce::var (o));
}

void BlackRiderAudioProcessor::applyParamsStruct (const bk::Params& q)
{
    bk::Params copy = q;
    for (int i = 0; i < bk::numParams(); ++i)
    {
        const auto& s = bk::paramSpec (i);
        const juce::String id (s.id);
        if (id == "os" || id == "volume" || id == "seed") continue;   // selectors / master, not a patch's character
        setParamById (s.id, s.get (copy));
    }
}

/*  Dial a seed: the whole two-hundred-patch library is deterministic, so this
    generates the patch, pushes every value through setParamById (the cables
    included), stamps the seed on the dial, and tells the panel its name. */
void BlackRiderAudioProcessor::applySeed (int seed)
{
    seed = juce::jlimit (0, bk::NUM_SEEDS - 1, seed);
   #if BK_LIVE
    const PatchGuard whole (*this);
   #endif
    bk::Params q;
    bk::seedPatch (seed, q);
    applyParamsStruct (q);
    bwfxRack.clearState();                   // a patch stores its own rack; seeds carry none
    emitBwfx();
    setParamById ("seed", (float) seed);
   #if BK_LIVE
    clearMacros();
    setLiveName (bk::seedName (seed), -1); emitSet();
   #endif
    lastSeedSent = -1;                       // force a fresh seedinfo on the next tick
    emitSeedInfo (seed);
    notice (juce::String ("SEED ") + juce::String (seed).paddedLeft ('0', 3) + " "
            + DOT + " " + juce::String (bk::seedName (seed)).toUpperCase() + " " + DOT + " " + bk::seedCategoryName (seedCatOf (seed)));
}

int BlackRiderAudioProcessor::seedCatOf (int seed)
{
    int c = 0, rank = 0; bk::seedInfo (seed, c, rank); return c;
}

void BlackRiderAudioProcessor::emitSeedInfo (int seed)
{
    if (! emitToUi) return;
    auto* o = new juce::DynamicObject();
    o->setProperty ("n", seed);
    o->setProperty ("name", juce::String (bk::seedName (seed)));
    o->setProperty ("cat", juce::String (bk::seedCategoryName (seedCatOf (seed))));
    emitToUi ("seedinfo", juce::var (o));
    lastSeedSent = seed;
}

/*  Random makes a playable instrument, not a random number field: the
    envelopes, the filter and the oscillators are rolled inside musical
    ranges, the performance controls and the master are left alone, and at
    most two cables go in. */
void BlackRiderAudioProcessor::randomiseAll()
{
    juce::Random r (juce::Time::getHighResolutionTicks());
    auto set  = [this] (const char* id, float v) { setParamById (id, v); };
    auto roll = [&r] (float lo, float hi) { return lo + r.nextFloat() * (hi - lo); };
    auto pick = [&r] (int n) { return (float) r.nextInt (n); };

    set ("mode", pick (3)); set ("udet", roll (0.1f, 0.6f)); set ("spread", roll (0.4f, 1.0f));
    set ("glide", r.nextFloat() < 0.35f ? roll (0.15f, 0.45f) : 0.0f);
    set ("o1wave", pick (4)); set ("o1oct", 1 + pick (2)); set ("o1semi", 0.5f); set ("o1fine", roll (0.47f, 0.53f));
    set ("o1pw", roll (0.0f, 0.8f)); set ("o1pwm", r.nextFloat() < 0.4f ? roll (0.2f, 0.7f) : 0.0f); set ("o1lvl", roll (0.5f, 0.9f));
    set ("o2wave", pick (4)); set ("o2oct", pick (4));
    static const float semis[] = { 0.5f, 0.5f, 0.5f, 0.5f + 7.0f / 24.0f, 0.5f + 5.0f / 24.0f, 0.5f + 12.0f / 24.0f, 0.5f - 12.0f / 24.0f, 0.5f + 3.0f / 24.0f };
    set ("o2semi", semis[r.nextInt (8)]); set ("o2fine", roll (0.4f, 0.6f));
    set ("o2pw", roll (0.0f, 0.8f)); set ("o2pwm", r.nextFloat() < 0.3f ? roll (0.2f, 0.7f) : 0.0f); set ("o2lvl", roll (0.0f, 0.9f));
    set ("o2sync", r.nextFloat() < 0.2f ? 1.0f : 0.0f); set ("o2fm", r.nextFloat() < 0.2f ? roll (0.1f, 0.6f) : 0.0f); set ("o2kbd", 1.0f);
    set ("suboct", pick (2)); set ("sublvl", r.nextFloat() < 0.5f ? roll (0.1f, 0.6f) : 0.0f);
    set ("nzcol", pick (2)); set ("nzlvl", r.nextFloat() < 0.3f ? roll (0.05f, 0.3f) : 0.0f);
    set ("ringlvl", r.nextFloat() < 0.15f ? roll (0.2f, 0.7f) : 0.0f); set ("fdrive", roll (0.0f, 0.6f));
    set ("fmodel", pick (3)); set ("hpf", r.nextFloat() < 0.3f ? roll (0.0f, 0.45f) : 0.0f); set ("hpeak", r.nextFloat() < 0.3f ? roll (0.0f, 0.6f) : 0.0f);
    set ("lpf", roll (0.25f, 0.8f)); set ("lpeak", roll (0.0f, 0.9f)); set ("fenv", roll (0.4f, 0.9f)); set ("fkey", roll (0.0f, 1.0f)); set ("flfo", r.nextFloat() < 0.3f ? roll (0.05f, 0.4f) : 0.0f);
    set ("e1a", roll (0.0f, 0.45f)); set ("e1d", roll (0.2f, 0.65f)); set ("e1s", roll (0.0f, 0.8f)); set ("e1r", roll (0.15f, 0.6f)); set ("e1vel", roll (0.0f, 0.8f));
    set ("e2a", roll (0.0f, 0.4f)); set ("e2d", roll (0.2f, 0.6f)); set ("e2s", roll (0.2f, 1.0f)); set ("e2r", roll (0.15f, 0.6f)); set ("e2vel", roll (0.2f, 0.8f));
    set ("lwave", pick (6)); set ("lrate", roll (0.25f, 0.6f)); set ("lpitch", r.nextFloat() < 0.25f ? roll (0.02f, 0.15f) : 0.0f);
    set ("lsync", 0.0f); set ("lfeel", 0.0f); set ("dlsync", 0.0f); set ("dlfeel", 0.0f);
    set ("vcamode", r.nextFloat() < 0.1f ? 2.0f : 0.0f);
    set ("drv", r.nextFloat() < 0.4f ? roll (0.05f, 0.5f) : 0.0f); set ("drvtone", roll (0.3f, 0.9f));
    set ("chmix", r.nextFloat() < 0.4f ? roll (0.2f, 0.6f) : 0.0f); set ("chdepth", roll (0.3f, 0.8f)); set ("chrate", roll (0.2f, 0.6f));
    set ("dlmix", r.nextFloat() < 0.4f ? roll (0.1f, 0.4f) : 0.0f); set ("dlfb", roll (0.2f, 0.6f)); set ("dltime", roll (0.4f, 0.75f)); set ("dlwow", roll (0.1f, 0.6f));
    set ("spmix", r.nextFloat() < 0.4f ? roll (0.1f, 0.45f) : 0.0f); set ("spdwell", roll (0.3f, 0.8f));
    for (int c = 1; c <= bk::NUM_CABLES; ++c)
    {
        const juce::String cs = "c" + juce::String (c);
        const bool patch = c <= 2 && r.nextFloat() < 0.45f;
        static const int srcs[] = { bk::S_EG1, bk::S_LFO, bk::S_SH, bk::S_VCO2, bk::S_KEY, bk::S_VEL, bk::S_NOISE };
        static const int dsts[] = { bk::D_P2, bk::D_PW1, bk::D_PW2, bk::D_LPF, bk::D_LPEAK, bk::D_PAN, bk::D_HPF, bk::D_FM2, bk::D_DRIVE, bk::D_DLYT };
        setParamById (cs + "src", patch ? (float) srcs[r.nextInt (7)] : 0.0f);
        setParamById (cs + "dst", patch ? (float) dsts[r.nextInt (10)] : 0.0f);
        setParamById (cs + "amt", patch ? roll (0.15f, 0.85f) : 0.5f);
    }
    notice ("A NEW MACHINE " + DOT + " RANDOM DIALLED");
}

//==============================================================================
void BlackRiderAudioProcessor::handleUiMessage (const juce::var& payload)
{
    if (auto* o = payload.getDynamicObject())
    {
        const auto batch = o->getProperty ("b");
        if (auto* arr = batch.getArray())
        {
            for (const auto& m : *arr) handleOne (m);
            return;
        }
    }
    handleOne (payload);
}

void BlackRiderAudioProcessor::handleOne (const juce::var& m)
{
    auto* o = m.getDynamicObject();
    if (o == nullptr) return;
    const juce::String k = o->getProperty ("k").toString();

    if (k == "p")
    {
        setParamById (o->getProperty ("id").toString(), (float) (double) o->getProperty ("v"), true);
    }
    else if (k == "g")      // knob grab/release -> host touch, so automation writes and Configure work
    {
        if (auto* prm = apvts.getParameter (o->getProperty ("id").toString()))
        {
            if ((bool) o->getProperty ("on")) prm->beginChangeGesture(); else prm->endChangeGesture();
        }
    }
    else if (k == "learn")
    {
        const int idx = ccTarget (o->getProperty ("id").toString());
        learnIdx = (idx >= 0 && (bool) o->getProperty ("on")) ? idx : -1;
        ccMapDirty = true;
    }
    else if (k == "unlearn")
    {
        const int idx = ccTarget (o->getProperty ("id").toString());
        if (idx >= 0) unbindParam (idx);
        learnIdx = -1;
       #if BK_LIVE
        keyboardEdited = true;
       #endif
    }
    else if (k == "ack")    { uiHasState = true; }
    else if (k == "ready")  { uiReady = true; }
    else if (k == "hello")  { uiHasState = false; }
    else if (k == "random") { juce::Random r (juce::Time::getHighResolutionTicks()); applySeed (r.nextInt (bk::NUM_SEEDS)); }
    else if (k == "seed")   { applySeed ((int) o->getProperty ("n")); }
    else if (k == "wildcard") { randomiseAll(); }   // the free, uncategorised roll, kept for the curious
    else if (k == "panic")  { wantPanic = true; notice ("ALL NOTES OFF " + DOT + " RESET"); }
    else if (k == "note")
    {
        UiEvent e; e.kind = (bool) o->getProperty ("on") ? 1 : 2; e.note = (int) o->getProperty ("n");
        e.v = o->hasProperty ("v") ? (float) (double) o->getProperty ("v") : 0.8f;
        pushEvent (e);
    }
    else if (k == "bend")   { UiEvent e; e.kind = 3; e.v = (float) (double) o->getProperty ("v"); pushEvent (e); }
    else if (k == "wheel")  { UiEvent e; e.kind = 4; e.v = (float) (double) o->getProperty ("v"); pushEvent (e); }
    else if (k == "alloff") { UiEvent e; e.kind = 5; pushEvent (e); }
    else if (k == "wide")   { const bool on = (bool) o->getProperty ("on"); uiWide = on; if (onWide) onWide (on); }
    else if (k == "recipe")
    {
        const int i = (int) o->getProperty ("i");
       #if BK_LIVE
        const PatchGuard whole (*this);
        bwfxRack.clearState(); emitBwfx();   // Black Rider leaves the last sound's rack on here
        clearMacros();
       #endif
        bk::Params q;
        bk::applyRecipe (i, q);
        applyParamsStruct (q);
       #if BK_LIVE
        setLiveName (bk::recipeName (i), -1); emitSet();
       #endif
        notice (juce::String ("PATCH ") + bk::recipeName (i) + " " + DOT + " " + juce::String (bk::recipeBlurb (i)).toUpperCase());
    }
   #if BK_LIVE
    else if (k == "live")
    {
        setLive (o->getProperty ("s").toString());
        const auto d = liveDeck();
        if (onDeck) onDeck (d.x, d.y);
    }
    else if (k == "slot")
    {
        const int i = (int) o->getProperty ("i");
        const auto op = o->getProperty ("op").toString();
        if      (op == "recall") recallSlot (i);
        else if (op == "store")  storeSlot (i);
        else if (op == "clear" && i >= 0 && i < SLOTS)
        {
            { const juce::ScopedLock sl (liveLock); slots[(size_t) i] = {}; }
            if (slotNow == i) slotNow = -1;
            emitSet();
        }
    }
    else if (k == "beat") { lastBeat = juce::Time::getMillisecondCounter(); pageHidden = (bool) o->getProperty ("hidden"); }
    else if (k == "mykeyboard") { if (loadKeyboard()) notice ("YOUR KEYBOARD"); else { defaultCcMap(); notice ("STANDARD CCS"); } }
    else if (k == "clearcc")    { for (auto& c : ccMap) c = -1; ccMapDirty = true; }
   #endif
    else if (k == "bwfx")   { if (bwfx_juce::handleMessage (bwfxRack, apvts, m)) emitBwfx(); }
    else if (k == "save")   { presetSaveAs(); }
    else if (k == "open")   { presetOpenDialog(); }
    else if (k == "presetScan")   { presetScan(); }
    else if (k == "presetFolder") { presetPickFolder(); }
    else if (k == "presetLoad")   { presetLoad (o->getProperty ("path").toString()); }
}

//==============================================================================
void BlackRiderAudioProcessor::emitInitialState()
{
    if (! emitToUi) return;

    juce::Array<juce::var> ps;
    for (int i = 0; i < ids.size(); ++i)
    {
        const auto& s = bk::paramSpec (i);
        auto* e = new juce::DynamicObject();
        e->setProperty ("id", ids[i]);
        e->setProperty ("v", (double) raw[(size_t) i]->load());
        e->setProperty ("hi", (double) bk::paramMax (s));
        e->setProperty ("n", juce::String (s.name));
        e->setProperty ("kind", s.kind);
        e->setProperty ("def", (double) s.def);
        e->setProperty ("lo", (double) s.lo);
        e->setProperty ("fhi", (double) s.hi);
        int nn = 0; auto names = bk::listNames (s.id, nn);
        if (names != nullptr && nn > 0)
        {
            juce::Array<juce::var> list;
            for (int j = 0; j < nn; ++j) list.add (juce::String (names[j]));
            e->setProperty ("names", list);
        }
        ps.add (juce::var (e));
        lastSent[(size_t) i] = raw[(size_t) i]->load();
    }

    juce::Array<juce::var> recipes, blurbs, srcs, dsts, cats, seeds;
    for (int i = 0; i < bk::NUM_RECIPES; ++i) { recipes.add (juce::String (bk::recipeName (i))); blurbs.add (juce::String (bk::recipeBlurb (i))); }
    for (int i = 0; i < bk::NUM_SOURCES; ++i) srcs.add (juce::String (bk::sourceName (i)));
    for (int i = 0; i < bk::NUM_DESTS; ++i)   dsts.add (juce::String (bk::destName (i)));
    for (int i = 0; i < bk::seedNumCategories(); ++i) cats.add (juce::String (bk::seedCategoryName (i)));
    for (int i = 0; i < bk::NUM_SEEDS; ++i)
    {
        int c = 0, rank = 0; bk::seedInfo (i, c, rank);
        auto* e = new juce::DynamicObject();
        e->setProperty ("n", i);
        e->setProperty ("name", juce::String (bk::seedName (i)));
        e->setProperty ("c", c);
        seeds.add (juce::var (e));
    }

    auto* obj = new juce::DynamicObject();
    obj->setProperty ("params", ps);
    obj->setProperty ("recipes", recipes);
    obj->setProperty ("blurbs", blurbs);
    obj->setProperty ("srcs", srcs);
    obj->setProperty ("dsts", dsts);
    obj->setProperty ("cats", cats);
    obj->setProperty ("seeds", seeds);
    obj->setProperty ("cables", bk::NUM_CABLES);
   #ifdef BK_BUILD_ID
    obj->setProperty ("build", juce::String (BK_BUILD_ID));
   #else
    obj->setProperty ("build", juce::String ("dev"));
   #endif
    emitToUi ("initialState", juce::var (obj));
   #if BK_LIVE
    emitLive();
    emitSet();
   #endif
    emitBwfx();
    ccMapDirty = true;
}

#if BK_LIVE
void BlackRiderAudioProcessor::emitLive()
{
    if (! emitToUi) return;
    auto* o = new juce::DynamicObject();
    o->setProperty ("s", getLive());
    emitToUi ("live", juce::var (o));
}

juce::Point<int> BlackRiderAudioProcessor::liveDeck() const
{
    const auto v = juce::JSON::parse (getLive());
    return { juce::jlimit (400, 2400, (int) v.getProperty ("w", 1240)),
             juce::jlimit (200, 1400, (int) v.getProperty ("h", 628)) };
}
#endif

void BlackRiderAudioProcessor::emitBwfx()
{
    if (emitToUi)
        emitToUi ("bwfx", bwfx_juce::stateVar (bwfxRack));
}

//==============================================================================
void BlackRiderAudioProcessor::timerService()
{
    if (! emitToUi) return;

    if (! uiHasState.load())
    {
        if (++statePushTick >= 3) { statePushTick = 0; emitInitialState(); }
        return;
    }

    {
        juce::Array<juce::var> changed;
        for (int i = 0; i < ids.size(); ++i)
        {
            const float v = raw[(size_t) i]->load();
            if (std::abs (v - lastSent[(size_t) i]) > 1.0e-5f)
            {
                lastSent[(size_t) i] = v;
                auto* e = new juce::DynamicObject();
                e->setProperty ("id", ids[i]);
                e->setProperty ("v", (double) v);
                changed.add (juce::var (e));
            }
        }
        if (! changed.isEmpty())
        {
            auto* obj = new juce::DynamicObject();
            obj->setProperty ("p", changed);
            emitToUi ("hostParam", juce::var (obj));
        }
    }

    // ---- MIDI learn state (bindings changed, or learn armed/finished) -----
    if (ccMapDirty.exchange (false)) emitCcMap();

    // ---- meters -----------------------------------------------------------
    {
        auto* obj = new juce::DynamicObject();
        obj->setProperty ("out",  (double) std::sqrt (std::max (0.0f, engine.outRms)));
        obj->setProperty ("peak", (double) engine.outPeak);
        obj->setProperty ("e1",   (double) engine.uiEnv1);
        obj->setProperty ("e2",   (double) engine.uiEnv2);
        obj->setProperty ("lfo",  (double) engine.uiLfo);
        obj->setProperty ("cut",  (double) engine.uiCut);
        obj->setProperty ("lock", engine.locked);
        obj->setProperty ("bend", (double) hostBend.load());
        obj->setProperty ("wheel",(double) hostWheel.load());
        obj->setProperty ("at",   (double) hostAt.load());

        juce::Array<juce::var> notes, pans, held, scope;
        for (int i = 0; i < bk::MAX_VOICES; ++i) { notes.add (engine.uiNotes[(size_t) i]); pans.add ((double) engine.uiPan[(size_t) i]); }
        for (int n = 0; n < 128; ++n) if (midiHeld[(size_t) n]) held.add (n);
        // the last 1024 samples of the output, oldest first; the page triggers it
        const int w = engine.scopeWrite;
        for (int i = 0; i < 1024; ++i)
            scope.add ((double) engine.scope[(size_t) ((w - 1024 + i) & (bk::SCOPE_N - 1))]);
        obj->setProperty ("notes", notes);
        obj->setProperty ("pans", pans);
        obj->setProperty ("held", held);
        obj->setProperty ("scope", scope);
       #if BK_LIVE
        obj->setProperty ("cc", monCc.load());       obj->setProperty ("ccv", monVal.load());
        obj->setProperty ("ccn", monCount.load());   obj->setProperty ("wn",  waitCount.load());
        obj->setProperty ("wait", waitTarget.load() >= 0 ? ids[waitTarget.load()] : juce::String());
       #endif
        emitToUi ("meter", juce::var (obj));
    }
}

//==============================================================================
// Patches on disk — the same shape as the other Brokild plugins.
namespace
{
    bool canWriteInto (const juce::File& dir)
    {
        if (! dir.isDirectory()) return false;
        const auto probe = dir.getChildFile (".blackrider-write-test.tmp");
        if (! probe.replaceWithText ("x")) return false;
        probe.deleteFile();
        return true;
    }
}

juce::PropertiesFile& BlackRiderAudioProcessor::userSettings()
{
    if (settings == nullptr)
    {
        juce::PropertiesFile::Options o;
        o.applicationName     = "BlackRider";     // Live too: one patch folder for both, wherever it is
        o.filenameSuffix      = "settings";
        o.folderName          = "Brokild";
        o.osxLibrarySubFolder = "Application Support";
        settings = std::make_unique<juce::PropertiesFile> (o);
    }
    return *settings;
}

juce::File BlackRiderAudioProcessor::installedPresetFolder()
{
    /*  Documents/Brokild patches/Black Rider/ — see brokild_paths.h.
        It used to be a folder beside the installed bundle, shared with
        every other Brokild plugin; the old contents are migrated once,
        by copying, so nothing there is disturbed. */
    return brokild::patchFolder ("Black Rider", { "\"blackrider\"" });
}

juce::File BlackRiderAudioProcessor::presetFolderOrDefault()
{
    if (presetFolder == juce::File{})
    {
        const auto saved = userSettings().getValue ("presetFolder", {});
        //  ...unless it is one the plugin wrote down for itself, in a
        //  place an installer replaces. See brokild_paths.h.
        if (saved.isNotEmpty() && juce::File::isAbsolutePath (saved)
            && ! brokild::isUnsafePatchFolder (juce::File (saved)))
            presetFolder = juce::File (saved);
        else
        {
            presetFolder = installedPresetFolder();
            if (presetFolder == juce::File{})
                presetFolder = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                                   .getChildFile ("Black Rider Presets");
        }
    }
    return presetFolder;
}

void BlackRiderAudioProcessor::rememberPresetFolder (const juce::File& dir)
{
    if (! dir.isDirectory()) return;
    presetFolder = dir;
    userSettings().setValue ("presetFolder", dir.getFullPathName());
    userSettings().saveIfNeeded();
}

juce::var BlackRiderAudioProcessor::presetScanDir (const juce::File& dir, int depth, const std::atomic<bool>* stop)
{
    juce::Array<juce::var> items;
    for (const auto& e : juce::RangedDirectoryIterator (dir, false, "*", juce::File::findFilesAndDirectories))
    {
        if (stop != nullptr && stop->load()) break;
        const auto f = e.getFile();
        if (f.isHidden()) continue;
        if (f.isDirectory())
        {
            if (depth >= 2) continue;
            auto kids = presetScanDir (f, depth + 1, stop);
            if (kids.size() == 0) continue;
            auto* o = new juce::DynamicObject();
            o->setProperty ("n", f.getFileName());
            o->setProperty ("d", true);
            o->setProperty ("i", kids);
            items.add (juce::var (o));
        }
        else if (f.hasFileExtension ("json"))
        {
            auto* o = new juce::DynamicObject();
            o->setProperty ("n", f.getFileNameWithoutExtension());
            o->setProperty ("p", f.getFullPathName());
            items.add (juce::var (o));
        }
    }
    struct Sorter
    {
        static int compareElements (const juce::var& a, const juce::var& b)
        {
            const bool da = (bool) a.getProperty ("d", false);
            const bool db = (bool) b.getProperty ("d", false);
            if (da != db) return da ? -1 : 1;
            return a.getProperty ("n", "").toString().compareNatural (b.getProperty ("n", "").toString());
        }
    };
    Sorter sorter;
    items.sort (sorter);
    return juce::var (items);
}

void BlackRiderAudioProcessor::presetScan()
{
    if (! emitToUi) return;
    const auto dir = presetFolderOrDefault();
   #if BK_LIVE
    /*  Off the message thread: the folder may be a large one on a slow or
        syncing disk, and the DAW's whole window would wait for it. */
    juce::WeakReference<BlackRiderAudioProcessor> me (this);
    scanPool.addJob ([this, me, dir]
    {
        const bool there = dir.isDirectory();
        const auto items = there ? presetScanDir (dir, 0, &scanStop) : juce::var (juce::Array<juce::var>());
        if (scanStop.load()) return;
        juce::MessageManager::callAsync ([me, items, there, folder = dir.getFullPathName()]
        {
            if (me == nullptr || ! me->emitToUi) return;
            auto* o = new juce::DynamicObject();
            o->setProperty ("folder", folder);
            o->setProperty ("exists", there);
            o->setProperty ("items", items);
            me->emitToUi ("presetTree", juce::var (o));
        });
    });
    return;
   #endif
    const bool there = dir.isDirectory();
    auto* o = new juce::DynamicObject();
    o->setProperty ("folder", dir.getFullPathName());
    o->setProperty ("exists", there);
    o->setProperty ("items", there ? presetScanDir (dir, 0) : juce::var (juce::Array<juce::var>()));
    emitToUi ("presetTree", juce::var (o));
}

void BlackRiderAudioProcessor::presetPickFolder()
{
    auto start = presetFolderOrDefault();
    if (! start.isDirectory())
        start = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory);

    activeChooser = std::make_unique<juce::FileChooser> ("Where the patches live", start);
    activeChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
        [this] (const juce::FileChooser& fc)
        {
            const auto dir = fc.getResult();
            if (dir == juce::File{} || ! dir.isDirectory()) return;
            rememberPresetFolder (dir);
            presetScan();
        });
}

juce::String BlackRiderAudioProcessor::patchJson (const juce::String& name)
{
    auto* pv = new juce::DynamicObject();
    for (int i = 0; i < ids.size(); ++i)
        pv->setProperty (ids[i], (double) raw[(size_t) i]->load());

    auto* o = new juce::DynamicObject();
    o->setProperty ("app", "blackrider");
    o->setProperty ("kind", "preset");
    o->setProperty ("version", 1);
    o->setProperty ("name", name);
   #ifdef BK_BUILD_ID
    o->setProperty ("build", juce::String (BK_BUILD_ID));
   #endif
    o->setProperty ("params", juce::var (pv));
    o->setProperty ("bwfx", juce::String (bwfxRack.toJson()));   // a patch stores its own rack
   #if BK_LIVE
    const auto pad = juce::JSON::parse (getLive()).getProperty ("pad", {});
    if (pad.isObject()) o->setProperty ("pad", pad);             // and what the pad moves; Black Rider ignores it
    juce::Array<juce::var> mv;
    for (int i = 0; i < bwfx::kMacros; ++i) mv.add ((double) apvts.getRawParameterValue (bwfx_juce::macroParamId (i))->load());
    o->setProperty ("macros", mv);
   #endif
    return juce::JSON::toString (juce::var (o), false);
}

void BlackRiderAudioProcessor::applyPatchJson (const juce::String& json, const juce::String& name)
{
    juce::var v;
    if (juce::JSON::parse (json, v).failed() || ! v.isObject())
    { notice ("THAT FILE IS NOT A PATCH"); return; }
    if (v.getProperty ("app", "").toString() != "blackrider")
    { notice ("THAT IS NOT A BLACK RIDER PATCH"); return; }

    int applied = 0;
   #if BK_LIVE
    /*  A file from an older build does not name every parameter, and what it
        does not name would keep the last sound's value. So: defaults first.
        (os is the machine's setting and seed only a label.) */
    const PatchGuard whole (*this);
    {
        const auto given = v.getProperty ("params", juce::var());
        for (int i = 0; i < bk::numParams(); ++i)
        {
            const juce::String id (bk::paramSpec (i).id);
            if (id != "os" && id != "volume" && id != "seed" && ! given.hasProperty (id)) setParamById (id, bk::paramSpec (i).def);
        }
        clearMacros();
        if (auto* mv = v.getProperty ("macros", juce::var()).getArray())
            for (int i = 0; i < juce::jmin (mv->size(), (int) bwfx::kMacros); ++i)
                setParamById (bwfx_juce::macroParamId (i), (float) (double) (*mv)[i]);
    }
   #endif
    if (auto* o = v.getProperty ("params", juce::var()).getDynamicObject())
        for (const auto& kv : o->getProperties())
            if (apvts.getParameter (kv.name.toString()) != nullptr)
            { setParamById (kv.name.toString(), (float) (double) kv.value); ++applied; }

    // a patch stores its own rack; pre-BWFX patches come rack-empty
    bwfxRack.fromJson (v.getProperty ("bwfx", juce::var ("")).toString().toStdString());
    emitBwfx();

   #if BK_LIVE
    if (const auto pad = v.getProperty ("pad", {}); pad.isObject())
    {
        auto live = juce::JSON::parse (getLive());
        if (! live.isObject()) live = juce::var (new juce::DynamicObject());
        live.getDynamicObject()->setProperty ("pad", pad);
        setLive (juce::JSON::toString (live, true));
        emitLive();
    }
    setLiveName (name, -1); emitSet();
   #endif

    lastSent.assign ((size_t) ids.size(), -999.0f);
    notice ("LOADED \"" + name.toUpperCase() + "\" " + DOT + " " + juce::String (applied) + " VALUES");
}

void BlackRiderAudioProcessor::presetSaveAs()
{
    auto dir = presetFolderOrDefault();
    dir.createDirectory();
    if (! dir.isDirectory())
        dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory);

    const auto suggested = dir.getChildFile ("Ride.json");

    activeChooser = std::make_unique<juce::FileChooser> ("Save this patch", suggested, "*.json");
    activeChooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
        [this] (const juce::FileChooser& fc)
        {
            auto file = fc.getResult();
            if (file == juce::File{}) return;
            if (! file.hasFileExtension ("json")) file = file.withFileExtension ("json");
            file.getParentDirectory().createDirectory();

            const auto name = file.getFileNameWithoutExtension();
            const bool ok = file.replaceWithText (patchJson (name));
           #if BK_LIVE
            if (ok) { setLiveName (name, slotNow); emitSet(); }
           #endif
            if (ok)
            {
                const auto chosen = file.getParentDirectory();
                const auto root = presetFolderOrDefault();
                if (chosen != root && ! chosen.isAChildOf (root)) rememberPresetFolder (chosen);
            }
            notice (ok ? "SAVED \"" + name.toUpperCase() + "\"" : "COULD NOT WRITE " + file.getFullPathName().toUpperCase());
            presetScan();
        });
}

void BlackRiderAudioProcessor::presetOpenDialog()
{
    auto dir = presetFolderOrDefault();
    if (! dir.isDirectory())
        dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory);

    activeChooser = std::make_unique<juce::FileChooser> ("Open a patch", dir, "*.json");
    activeChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this] (const juce::FileChooser& fc)
        {
            const auto f = fc.getResult();
            if (f == juce::File{} || ! f.existsAsFile()) return;
            presetLoad (f.getFullPathName());
        });
}

void BlackRiderAudioProcessor::presetLoad (const juce::String& path)
{
    const juce::File f (path);
    if (! f.existsAsFile()) { notice ("THAT PATCH IS NO LONGER THERE"); presetScan(); return; }
    applyPatchJson (f.loadFileAsString(), f.getFileNameWithoutExtension());
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BlackRiderAudioProcessor();
}
