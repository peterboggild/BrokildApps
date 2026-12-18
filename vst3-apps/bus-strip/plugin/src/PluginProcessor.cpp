#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "../../../shared/MixalotNames.h"

#include <brokild_paths.h>

namespace
{
    juce::var paramsToVar (const bs::Params& p)
    {
        auto* o = new juce::DynamicObject();
        for (int i = 0; i < bs::kNumParams; ++i)
        {
            const auto& s = bs::specs()[i];
            if (s.member == &bs::Params::bus) continue;
            o->setProperty (s.id, p.*(s.member));
        }
        return juce::var (o);
    }

    void varToParams (const juce::var& v, bs::Params& p)
    {
        if (auto* d = v.getDynamicObject())
            for (const auto& kv : d->getProperties())
                if (kv.name.toString() != "bus")
                    bs::setById (p, kv.name.toString().toRawUTF8(), (float) (double) kv.value);
    }

    int busByName (const juce::String& n)
    {
        for (int b = 0; b < bs::kNumBuses; ++b)
            if (n.equalsIgnoreCase (bs::bus (b).name)) return b;
        return -1;
    }
}

//==============================================================================
juce::String BusStripProcessor::valueText (int i, float v)
{
    const auto& s = bs::specs()[i];
    const juce::String u (s.unit);
    if (s.kind == bs::K_CHOICE)
        return juce::StringArray::fromTokens (s.choices, "|", "")[juce::jmax (0, juce::roundToInt (v))];
    if (s.kind == bs::K_BOOL) return v > 0.5f ? "ON" : "OFF";
    if (u == "Hz")
    {
        if (s.member == &bs::Params::csc && v <= 20.5f) return "OFF";
        return v >= 1000.0f ? juce::String (v / 1000.0f, v >= 10000.0f ? 1 : 2) + " kHz"
                            : juce::String (juce::roundToInt (v)) + " Hz";
    }
    if (u == "ms") return v >= 1000.0f ? juce::String (v / 1000.0f, 2) + " s"
                                       : (v < 10.0f ? juce::String (v, v < 1.0f ? 2 : 1) : juce::String (juce::roundToInt (v))) + " ms";
    if (u == "%")  return juce::String (juce::roundToInt (v * 100.0f)) + " %";
    if (u == "x")  return juce::String (v, v < 10.0f ? 1 : 0) + ":1";
    if (u == "Q")  return juce::String (v, 2);
    //  a KNEE, a DRIVE and a TARGET are amounts, not gains: no sign
    if (u == "dB" && (s.member == &bs::Params::cknee || s.member == &bs::Params::sdrive || s.member == &bs::Params::cgr
                    || s.member == &bs::Params::dsrng || s.member == &bs::Params::dsgr))
        return juce::String (v, 1) + " dB";
    if (u == "dB") return (v > 0.05f ? "+" : "") + juce::String (v, 1) + " dB";
    return juce::String (v, 2);
}

juce::String ListenReport::text() const
{
    if (! done) return {};
    if (! ok)
        return seconds < BusStripProcessor::kListenMinS
                   ? "LISTEN: too short - play at least " + juce::String (BusStripProcessor::kListenMinS, 1) + " s of the song"
                   : juce::String ("LISTEN: nothing heard - play the song while it listens");
    juce::String t = "LISTEN " + juce::String (seconds, 1) + " s: bus at " + juce::String (lufsRaw, 1) + " LUFS, INPUT "
                   + (inDelta >= 0 ? "+" : "") + juce::String (inDelta, 1) + " dB";
    if (clamped) t << " (at the end of its range)";
    if (compSet) t << ", threshold " << juce::String (threshold, 1) << " dB for " << juce::String (gr, 1)
                   << " dB on the hits, makeup " << (makeup >= 0 ? "+" : "") << juce::String (makeup, 1) << " dB";
    if (dsSet) t << ", esses at " << juce::String (dsHz / 1000.0f, 1) << " kHz cut " << juce::String (dsGr, 1) << " dB";
    if (std::abs (outDelta) >= 0.05f) t << ", OUT " << (outDelta >= 0 ? "+" : "") << juce::String (outDelta, 1) << " dB";
    return t;
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout BusStripProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int i = 0; i < bs::kNumParams; ++i)
    {
        const auto& s = bs::specs()[i];
        const juce::ParameterID pid { s.id, 1 };
        if (s.kind == bs::K_CHOICE)
            l.add (std::make_unique<juce::AudioParameterChoice> (
                pid, s.name, juce::StringArray::fromTokens (s.choices, "|", ""), (int) s.def,
                juce::AudioParameterChoiceAttributes().withAutomatable (s.automatable)));
        else if (s.kind == bs::K_BOOL)
            l.add (std::make_unique<juce::AudioParameterBool> (pid, s.name, s.def > 0.5f,
                juce::AudioParameterBoolAttributes().withAutomatable (s.automatable)));
        else
        {
            juce::NormalisableRange<float> r (s.lo, s.hi);
            if (s.centre > 0.0f) r.setSkewForCentre (s.centre);
            l.add (std::make_unique<juce::AudioParameterFloat> (
                pid, s.name, r, s.def,
                juce::AudioParameterFloatAttributes()
                    .withAutomatable (s.automatable)
                    .withStringFromValueFunction ([i] (float v, int) { return valueText (i, v); })));
        }
    }
    return l;
}

BusStripProcessor::BusStripProcessor() : BusStripProcessor (ProxyTag {})
{
    proxyMode = false;
    link.open();
    startTimerHz (15);
}

BusStripProcessor::BusStripProcessor (ProxyTag)
    : AudioProcessor (BusesProperties()
                        .withInput  ("In",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Out", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "BUSSTRIP", layout())
{
    for (int i = 0; i < bs::kNumParams; ++i)
        raw[(size_t) i] = apvts.getRawParameterValue (bs::specs()[i].id);
    //  a fresh instance is the DRUMS bus's STANDARD
    applyParams (bs::presetParams (bs::B_DRUMS, 0));
    proxyMode = true;          // the plain constructor turns this off and joins the link
}

BusStripProcessor::~BusStripProcessor()
{
    stopTimer();
    if (job.joinable()) job.join();
    if (cleanJob.joinable()) cleanJob.join();
    link.close();
}

bool BusStripProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    if (in != out) return false;
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void BusStripProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
    setLatencySamples (0);
}

bs::Params BusStripProcessor::currentParams() const
{
    bs::Params p;
    for (int i = 0; i < bs::kNumParams; ++i)
        p.*(bs::specs()[i].member) = raw[(size_t) i]->load();
    return p;
}

int BusStripProcessor::currentBus() const
{
    return juce::jlimit (0, bs::kNumBuses - 1, juce::roundToInt (raw[0]->load()));
}

void BusStripProcessor::applyParams (const bs::Params& p)
{
    for (int i = 0; i < bs::kNumParams; ++i)
        if (auto* prm = apvts.getParameter (bs::specs()[i].id))
        {
            const float n = prm->convertTo0to1 (p.*(bs::specs()[i].member));
            if (std::abs (prm->getValue() - n) > 1.0e-7f)
            {
                prm->beginChangeGesture();
                prm->setValueNotifyingHost (n);
                prm->endChangeGesture();
            }
        }
}

void BusStripProcessor::setParam (const char* id, float v)
{
    if (auto* prm = apvts.getParameter (id))
    {
        prm->beginChangeGesture();
        prm->setValueNotifyingHost (prm->convertTo0to1 (v));
        prm->endChangeGesture();
    }
}

//==============================================================================
void BusStripProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int nch = juce::jmin (2, buffer.getNumChannels(), getTotalNumInputChannels());
    if (nch <= 0 || n <= 0) return;
    bs::Params p = currentParams();
    //  EXPORT CLEAN: read from the link here, not on the timer, so it holds
    //  from the first block of a render
    const bool clean = link.exportClean();
    cleanOn.store (clean, std::memory_order_relaxed);
    if (clean) { p = cleanParams (p); p.out += cleanTrim.load (std::memory_order_relaxed); }
    float* ch[2] = { buffer.getWritePointer (0), nch > 1 ? buffer.getWritePointer (1) : nullptr };
    engine.process (p, ch, nch, n);
    for (int c = nch; c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, n);
}

//==============================================================================
bool BusStripProcessor::selectBus (int b)
{
    b = juce::jlimit (0, bs::kNumBuses - 1, b);
    if (! bs::bus (b).ready) return false;
    if (b == currentBus()) return true;
    applyParams (bs::presetParams (b, 0));
    presetName = bs::preset (b, 0).name;
    return true;
}

void BusStripProcessor::loadFactoryPreset (int i)
{
    const int b = currentBus();
    //  a preset is a sound, not a level: the INPUT LISTEN found stays. The
    //  preset's compressor says how hard to work (its TARGET GR); after a
    //  LISTEN, the threshold that gives that on this song is found again from
    //  the same capture, in the background
    const bs::Params now = currentParams();
    bs::Params p = bs::presetParams (b, i);
    p.in = now.in;
    applyParams (p);
    presetName = bs::preset (b, i).name;
    if (hasCapture() && ! analysing() && ! locked (mixlink::L_COMP)) startJob (true);
}

juce::File BusStripProcessor::presetFolder() const
{
   #if MIXALOT_BRAND
    const auto root = brokild::patchFolder ("Mixalot Bus", { "bus-strip" }, "*.json", { "Bus Strip" });
   #else
    const auto root = brokild::patchFolder ("Bus Strip", { "bus-strip" });
   #endif
    auto d = root.getChildFile (bs::bus (currentBus()).name);
    d.createDirectory();
    return d;
}

juce::Array<juce::File> BusStripProcessor::userPresets() const
{
    auto files = presetFolder().findChildFiles (juce::File::findFiles, false, "*.json");
    files.sort();
    return files;
}

bool BusStripProcessor::saveUserPreset (const juce::File& f, const juce::String& name)
{
    auto* o = new juce::DynamicObject();
    o->setProperty ("app", "bus-strip");
    o->setProperty ("type", "preset");
    o->setProperty ("build", BS_BUILD_ID);
    o->setProperty ("bus", bs::bus (currentBus()).name);
    o->setProperty ("name", name);
    o->setProperty ("params", paramsToVar (currentParams()));
    const bool ok = f.replaceWithText (juce::JSON::toString (juce::var (o), false));
    if (ok) presetName = name;
    return ok;
}

bool BusStripProcessor::loadUserPreset (const juce::File& f)
{
    const auto v = juce::JSON::parse (f.loadFileAsString());
    if (! v.isObject() || v["app"].toString() != "bus-strip") return false;
    //  a preset belongs to its bus; one saved for another bus would put drum
    //  settings on a vocal
    const int b = busByName (v["bus"].toString());
    if (b >= 0 && b != currentBus()) return false;
    //  this bus's STANDARD first, then whatever the file names: a preset from an
    //  older build lands every parameter it did not know at the standard
    bs::Params p = bs::presetParams (currentBus(), 0);
    varToParams (v["params"], p);
    applyParams (p);
    presetName = v["name"].toString().isNotEmpty() ? v["name"].toString() : f.getFileNameWithoutExtension();
    return true;
}

//==============================================================================
void BusStripProcessor::startListen()
{
    if (analysing() || proxyMode) return;
    masterListen = false;
    report = {};
    listenOn = true;
    engine.armListen (true);
}

void BusStripProcessor::stopListen()
{
    if (! listenOn) return;
    //  a retune is running: stop capturing NOW (the passage ends here, with the
    //  other buses'), analyse when the retune is done
    if (analysing()) { engine.armListen (false); stopDeferred = true; return; }
    stopDeferred = false;
    listenOn = false;
    engine.armListen (false);
    const int n = engine.listenLength();
    //  the capture is stable now: the audio thread has stopped writing it
    capL.assign (engine.listenL(), engine.listenL() + n);
    capR.assign (engine.listenR(), engine.listenR() + n);
    capFs = engine.sampleRate();
    ++capGen;
    startJob (false);
}

void BusStripProcessor::startJob (bool retune)
{
    if (job.joinable()) job.join();
    jobStart = currentParams();
    jobKeep = (masterListen ? masterKeep : keepLvl) && ! retune;
    jobRetune = retune;
    jobLocks = lockBits;
    jobDone = false;
    jobRunning = true;
    job = std::thread ([this]
    {
        //  capL/capR are only replaced by stopListen, which refuses while this runs
        jobResult = bs::listen (jobStart, capL.data(), capR.data(), (int) capL.size(), capFs, jobKeep, jobLocks);
        //  what the master balances on: this bus's own output over the passage,
        //  with what LISTEN just set
        jobHeardS = 0.0;
        jobLufsAfter = jobResult.ok ? bs::renderLoudness (jobResult.p, capL.data(), capR.data(), (int) capL.size(), capFs, &jobHeardS) : -200.0;
        jobDone = true;
        jobRunning = false;
    });
}

bool BusStripProcessor::waitForAnalysis (int ms)
{
    const auto t0 = juce::Time::getMillisecondCounter();
    while (jobRunning.load() && (int) (juce::Time::getMillisecondCounter() - t0) < ms) juce::Thread::sleep (5);
    timerCallback();
    return ! analysing();
}

void BusStripProcessor::timerCallback()
{
    //  the capture filled up (the engine stops writing by itself): analyse
    if (listenOn && (! engine.listenArmed() || listenSeconds() >= kListenMaxS - 0.01))
    {
        stopListen();
        if (masterListen) link.setListenState (mixlink::S_ANALYSING);
    }
    //  an analysis finished: apply it here, on the message thread
    if (jobDone.exchange (false))
    {
        if (job.joinable()) job.join();
        const auto& r = jobResult;
        if (jobRetune)
        {
            //  a preset change: only the compressor's threshold and makeup move
            if (r.ok && r.compSet) { setParam ("cthr", r.p.cthr); setParam ("cmake", r.p.cmake); }
            if (r.ok && r.dsSet) { setParam ("dsf", r.p.dsf); setParam ("dsthr", r.p.dsthr); }
            return;
        }
        report = {};
        report.done = true;
        report.ok = r.ok;
        report.seconds = r.seconds;
        report.lufsRaw = r.lufsRaw;
        if (r.ok)
        {
            report.inDelta = (float) r.inDelta;
            report.clamped = r.clamped;
            report.compSet = r.compSet;
            report.threshold = (float) r.threshold;
            report.makeup = (float) r.makeup;
            report.gr = (float) r.grAchieved;
            report.outDelta = (float) r.outDelta;
            report.dsSet = r.dsSet;
            report.dsHz = (float) r.dsHz;
            report.dsGr = (float) r.dsAchieved;
            //  only what LISTEN decides moves: INPUT, the threshold and makeup,
            //  and OUT with KEEP BUS LEVEL. A knob turned while it listened stays.
            setParam ("in", r.p.in);
            if (r.compSet) { setParam ("cthr", r.p.cthr); setParam ("cmake", r.p.cmake); }
            if (r.dsSet) { setParam ("dsf", r.p.dsf); setParam ("dsthr", r.p.dsthr); }
            if (jobKeep && std::abs (r.outDelta) >= 0.05) setParam ("out", r.p.out);
        }
        if (masterListen)
        {
            link.setListenResult ((float) r.seconds, (float) r.lufsRaw, (float) r.inDelta, (float) jobLufsAfter, (float) jobHeardS,
                                  report.text().toStdString());
            link.setListenState (r.ok ? mixlink::S_DONE : mixlink::S_FAILED);
            masterListen = false;
        }
    }
    if (stopDeferred && ! analysing()) stopListen();
    linkTick();
    cleanTick();
}

//==============================================================================
//  EXPORT CLEAN
bs::Params BusStripProcessor::cleanParams (bs::Params p)
{
    p.hpfs = 0; p.lpfs = 0; p.eq = 0; p.comp = 0; p.trans = 0; p.sat = 0; p.ds = 0;
    return p;
}

std::vector<float> BusStripProcessor::trimKey (const bs::Params& p) const
{
    //  everything but OUT, which both sides of the measurement share
    std::vector<float> k;
    for (int i = 0; i < bs::kNumParams; ++i)
        if (bs::specs()[i].member != &bs::Params::out) k.push_back (p.*(bs::specs()[i].member));
    return k;
}

//  settings equal within a host parameter's own rounding (they come back from
//  a project through normalised ranges)
static bool sameKey (const std::vector<float>& a, const std::vector<float>& b)
{
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) if (std::abs (a[i] - b[i]) > 1.0e-4f * (1.0f + std::abs (a[i]))) return false;
    return true;
}

BusStripProcessor::CleanLevel BusStripProcessor::cleanLevel() const
{
    if (cleanFor.empty()) return CL_NONE;
    return sameKey (cleanFor, trimKey (currentParams())) ? CL_MATCHED : CL_EARLIER;
}

bool BusStripProcessor::waitForCleanTrim (int ms)
{
    const double end = juce::Time::getMillisecondCounterHiRes() + ms;
    while (juce::Time::getMillisecondCounterHiRes() < end)
    {
        cleanTick();
        if (! cleanBusy.load() && sameKey (cleanFor, trimKey (currentParams())) && cleanCapGen == capGen) return true;
        juce::Thread::sleep (5);
    }
    return false;
}

//  the trim: loudness of the processed bus minus loudness of the clean bus, over
//  the kept LISTEN capture. Measured when the settings have settled, in the
//  background, one at a time; a capture that is being replaced is not read.
void BusStripProcessor::cleanTick()
{
    //  busy first: the job sets READY before it clears BUSY, so a job seen
    //  not busy has its result in place and joins at once
    if (cleanBusy.load()) return;
    //  an offline render: the level must not step on a wall-clock timer; what
    //  was measured before the render holds through it
    if (isNonRealtime()) return;
    if (cleanReady.exchange (false))
    {
        if (cleanJob.joinable()) cleanJob.join();
        cleanFor = cleanJobFor;
        cleanTrim.store (cleanJobTrim);
    }
    if (capL.empty() || capFs <= 0.0 || analysing()) return;
    const bs::Params p = currentParams();
    const auto key = trimKey (p);
    if (sameKey (key, cleanFor) && cleanCapGen == capGen) return;
    const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
    if (key != cleanPending) { cleanPending = key; cleanPendingSince = now; return; }
    if (now - cleanPendingSince < 0.4) return;

    if (cleanJob.joinable()) cleanJob.join();
    cleanBusy.store (true);
    cleanCapGen = capGen;
    cleanJobFor = key;
    bs::Params q = p; q.out = 0.0f;
    //  the job reads copies: the capture can be replaced while it runs
    cleanJob = std::thread ([this, q, L = capL, R = capR, fs = capFs]
    {
        const int n = (int) L.size();
        const double proc = bs::renderLoudness (q, L.data(), R.data(), n, fs);
        const double cln = bs::renderLoudness (cleanParams (q), L.data(), R.data(), n, fs);
        cleanJobTrim = proc > -70.0 && cln > -70.0 ? (float) juce::jlimit (-24.0, 24.0, proc - cln) : 0.0f;
        cleanReady.store (true);
        cleanBusy.store (false);
    });
}

//  the link, every tick: presence, the snapshot, LISTEN ALL, the balance
void BusStripProcessor::linkTick()
{
    if (! link.isOpen()) return;
    //  the slot first: a bus that lost its slot (a stall) claims a new one
    //  BEFORE reading commands, so it never takes another bus's command, and a
    //  new slot gets the full snapshot
    {
        const auto p0 = currentParams();
        link.beat (currentBus(), track.toStdString(), lockBits, engine.meterLufsM(), engine.meterLufsS(), p0.out);
        if (link.slotIndex() != lastSlot) { lastSlot = link.slotIndex(); lastPublished.clear(); lastPublishedName = {}; }
    }
    //  the SETTINGS command first: LOAD MIX, MASTER mode, UNDO LISTEN ALL
    bool gotSettings = false;
    {
        float v[mixlink::kVals]; int n = 0; std::string pn; bool hasLocks = false; uint32_t lk = 0;
        gotSettings = link.settingsCommand (v, n, pn, hasLocks, lk);
        if (gotSettings)
        {
            //  every value the master sent; a master from an older build sends
            //  fewer, and the rest stay as they are
            bs::Params q = currentParams();
            for (int i = 0; i < n && i < bs::kNumParams; ++i) q.*(bs::specs()[i].member) = v[i];
            if (! bs::bus ((int) std::lround (q.bus)).ready) q.bus = (float) currentBus();
            applyParams (q);
            if (! pn.empty()) presetName = juce::String (pn);
            if (hasLocks) setLocks (lk);
        }
    }

    const auto p = currentParams();
    link.beat (currentBus(), track.toStdString(), lockBits, engine.meterLufsM(), engine.meterLufsS(), p.out);

    //  the snapshot, when it changed
    std::vector<float> v ((size_t) bs::kNumParams);
    for (int i = 0; i < bs::kNumParams; ++i) v[(size_t) i] = p.*(bs::specs()[i].member);
    if (v != lastPublished || presetName != lastPublishedName)
    {
        link.publish (v.data(), (int) v.size(), presetName.toStdString());
        lastPublished = v; lastPublishedName = presetName;
    }
    if (gotSettings) link.answerSettings();

    //  LISTEN ALL: start, stop
    bool keep = false;
    if (link.listenRequested (keep))
    {
        if (listenOn) { engine.armListen (false); listenOn = false; }       // the master's passage, not a half-taken own one
        if (! analysing())
        {
            report = {};
            listenOn = true;
            masterListen = true;
            masterKeep = keep;
            engine.armListen (true);
            link.setListenState (mixlink::S_LISTENING);
        }
        else link.setListenState (mixlink::S_FAILED);
    }
    if (link.stopRequested() && masterListen && listenOn)
    {
        stopListen();                     // analyses; the answer goes out when the job is done
        link.setListenState (mixlink::S_ANALYSING);
    }

    //  the balance
    float outDb = 0.0f;
    if (link.outCommand (outDb))
    {
        const bool take = ! locked (mixlink::L_OUT);
        if (take) setParam ("out", outDb);
        link.answerOut (take);
    }
}

//==============================================================================
void BusStripProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("presetName", presetName, nullptr);
    state.setProperty ("keepLevel", keepLvl, nullptr);
    state.setProperty ("locks", (int) lockBits, nullptr);
    //  EXPORT CLEAN's trim and the settings it was measured for (the capture is
    //  not kept with the project; the trim is)
    if (! cleanFor.empty())
    {
        juce::StringArray k;
        for (float f : cleanFor) k.add (juce::String (f, 7));
        state.setProperty ("cleanTrim", cleanTrim.load(), nullptr);
        state.setProperty ("cleanFor", k.joinIntoString (","), nullptr);
    }
    state.setProperty ("build", BS_BUILD_ID, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, dest);
}

void BusStripProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        auto tree = juce::ValueTree::fromXml (*xml);
        if (! tree.isValid()) return;
        presetName = tree.getProperty ("presetName", "STANDARD").toString();
        keepLvl = (bool) tree.getProperty ("keepLevel", false);
        setLocks ((uint32_t) (int) tree.getProperty ("locks", 0));
        cleanFor.clear(); cleanTrim.store (0.0f);
        if (tree.hasProperty ("cleanFor"))
        {
            for (auto& s : juce::StringArray::fromTokens (tree.getProperty ("cleanFor").toString(), ",", ""))
                cleanFor.push_back (s.getFloatValue());
            cleanTrim.store ((float) (double) tree.getProperty ("cleanTrim", 0.0));
        }
        cleanCapGen = capGen;                      // a trim from the project counts for no capture of ours
        tree.removeProperty ("keepLevel", nullptr);
        tree.removeProperty ("locks", nullptr);
        tree.removeProperty ("cleanTrim", nullptr);
        tree.removeProperty ("cleanFor", nullptr);
        apvts.replaceState (tree);
    }
}

juce::AudioProcessorEditor* BusStripProcessor::createEditor() { return new BusStripEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new BusStripProcessor(); }
