#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "../../../shared/MixalotNames.h"

#include <brokild_paths.h>

namespace
{
    double nowS() { return juce::Time::getMillisecondCounterHiRes() * 0.001; }

    //  two parameter sets equal within a host parameter's own rounding (values
    //  pass through normalised ranges on both sides)
    bool nearlySame (const std::vector<float>& a, const std::vector<float>& b)
    {
        if (a.size() != b.size()) return false;
        for (size_t i = 0; i < a.size(); ++i) if (std::abs (a[i] - b[i]) > 1.0e-4f * (1.0f + std::abs (a[i]))) return false;
        return true;
    }

    //  the master's own defaults where they differ from a bus's: everything
    //  OFF (bit for bit), a glue compressor's ratio, attack and key filter, a
    //  sub-sonic filter's corner
    struct ChainDef { const char* id; float def; };
    const ChainDef kChain[] = {
        { "hpf", 20 }, { "hpfs", 0 },
        { "eq", 0 },
        { "b1t", 0 }, { "b1f", 60 }, { "b1g", 0 }, { "b1q", 0.7f },
        { "b2f", 300 }, { "b2g", 0 }, { "b2q", 0.8f },
        { "b3f", 3000 }, { "b3g", 0 }, { "b3q", 0.8f },
        { "b4t", 0 }, { "b4f", 12000 }, { "b4g", 0 }, { "b4q", 0.7f },
        { "comp", 0 }, { "cthr", -14 }, { "crat", 2 }, { "catk", 30 }, { "crel", 300 }, { "cknee", 6 },
        { "cmake", 0 }, { "cmix", 1 }, { "csc", 100 }, { "cauto", 1 },
    };

    juce::StringArray presetNames()
    {
        juce::StringArray a;
        for (int i = 0; i < mm::numPresets(); ++i) a.add (mm::preset (i).name);
        return a;
    }
}

//==============================================================================
const std::vector<const char*>& MixMasterProcessor::chainIds()
{
    static const std::vector<const char*> ids = [] { std::vector<const char*> v; for (const auto& d : kChain) v.push_back (d.id); return v; }();
    return ids;
}

juce::AudioProcessorValueTreeState::ParameterLayout MixMasterProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "out", 1 }, "Output",
            juce::NormalisableRange<float> (-24.0f, 12.0f), 0.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
                { return (v > 0.05f ? "+" : "") + juce::String (v, 1) + " dB"; })));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "mix", 1 }, "Mix preset", presetNames(), 0,
            juce::AudioParameterChoiceAttributes().withAutomatable (false)));
    l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "passage", 1 }, "Listen passage",
            juce::NormalisableRange<float> (6.0f, 10.0f, 0.5f), 8.0f,
            juce::AudioParameterFloatAttributes().withAutomatable (false).withStringFromValueFunction ([] (float v, int)
                { return juce::String (v, 1) + " s"; })));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "balance", 1 }, "Balance", true,
            juce::AudioParameterBoolAttributes().withAutomatable (false)));
    //  the limiter
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "lim", 1 }, "Limiter", false));
    l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "ceil", 1 }, "Ceiling",
            juce::NormalisableRange<float> (-6.0f, 0.0f, 0.1f), -1.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1) + " dBTP"; })));
    l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "lgain", 1 }, "Limiter gain",
            juce::NormalisableRange<float> (0.0f, 12.0f, 0.1f), 0.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return "+" + juce::String (v, 1) + " dB"; })));
    l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "lrel", 1 }, "Limiter release",
            juce::NormalisableRange<float> (20.0f, 1000.0f, 1.0f, 0.5f), 100.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v)) + " ms"; })));
    //  EXPORT CLEAN: automatable, saved with the project, never with a MIX file
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "clean", 1 }, "Export clean", false));
    //  the chain: the Bus Strip's own table entries (ranges, units, texts)
    for (const auto& d : kChain)
    {
        const int i = bs::indexOf (d.id);
        jassert (i >= 0);
        const auto& s = bs::specs()[i];
        const juce::ParameterID pid { MixMasterProcessor::chainParamId (d.id), 1 };
        const juce::String name = juce::String ("Master ") + s.name;
        if (s.kind == bs::K_CHOICE)
            l.add (std::make_unique<juce::AudioParameterChoice> (pid, name, juce::StringArray::fromTokens (s.choices, "|", ""), (int) d.def));
        else if (s.kind == bs::K_BOOL)
            l.add (std::make_unique<juce::AudioParameterBool> (pid, name, d.def > 0.5f));
        else
        {
            juce::NormalisableRange<float> r (s.lo, s.hi);
            if (s.centre > 0.0f) r.setSkewForCentre (s.centre);
            l.add (std::make_unique<juce::AudioParameterFloat> (pid, name, r, d.def,
                juce::AudioParameterFloatAttributes().withStringFromValueFunction ([i] (float v, int) { return BusStripProcessor::valueText (i, v); })));
        }
    }
    return l;
}

MixMasterProcessor::MixMasterProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("In",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Out", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "MIXMASTER", layout())
{
    pOut = apvts.getRawParameterValue ("out");
    pLimOn = apvts.getRawParameterValue ("lim"); pCeil = apvts.getRawParameterValue ("ceil");
    pLimGain = apvts.getRawParameterValue ("lgain"); pRel = apvts.getRawParameterValue ("lrel");
    pClean = apvts.getRawParameterValue ("clean");
    for (const auto& d : kChain)
        chainRaw.push_back ({ bs::specs()[bs::indexOf (d.id)].member, apvts.getRawParameterValue (chainParamId (d.id)) });
    link.open();
    startTimerHz (15);
}

MixMasterProcessor::~MixMasterProcessor()
{
    stopTimer();
    link.close();
}

bool MixMasterProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    return in == out && (out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono());
}

void MixMasterProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    meterEngine.prepare (sampleRate, samplesPerBlock);
    outMeter.prepare (sampleRate, samplesPerBlock);
    limiter.prepare (sampleRate);
    setLatencySamples (limiter.latency());            // constant: on, off, or untouched
}

void MixMasterProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int nch = juce::jmin (2, buffer.getNumChannels(), getTotalNumInputChannels());
    if (nch <= 0 || n <= 0) return;
    //  EXPORT CLEAN goes out to the buses from here as well as from the timer,
    //  so an automated switch holds from the block it lands in
    const bool clean = pClean->load() > 0.5f;
    if (masterNow.load (std::memory_order_relaxed)) { link.setClean (clean); link.audioBeat(); }

    //  the chain: the Bus Strip engine with the master's blocks (SYNTH's
    //  detector hold, 40 ms: a full mix's lowest notes); the blocks a bus type
    //  adds (transient, saturation, de-esser) stay out
    bs::Params p;
    p.bus = (float) bs::B_SYNTH;
    p.eq = 0; p.comp = 0;
    for (const auto& r : chainRaw) p.*(r.first) = r.second->load();
    p.trans = 0; p.sat = 0; p.ds = 0; p.lpfs = 0; p.eqamt = 1; p.in = 0;
    if (clean) { p.hpfs = 0; p.eq = 0; p.comp = 0; }
    p.out = pOut->load();
    float* ch[2] = { buffer.getWritePointer (0), nch > 1 ? buffer.getWritePointer (1) : nullptr };
    //  the limiter LAST, after OUT: the ceiling is a ceiling on what leaves
    meterEngine.process (p, ch, nch, n);
    limiter.process (ch, nch, n, ! clean && pLimOn->load() > 0.5f, pCeil->load(), pLimGain->load(), pRel->load());
    //  the output meters read what leaves: a neutral engine (bit for bit) after the limiter
    { bs::Params q; q.eq = 0; outMeter.process (q, ch, nch, n); }
    mLimGr.store ((float) limiter.gainReductionDb());
    mTpOut.store ((float) (20.0 * std::log10 (std::max (1.0e-6, limiter.truePeakOut()))));
    for (int c = nch; c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, n);
}

int MixMasterProcessor::presetIndex() const
{
    return juce::jlimit (0, mm::numPresets() - 1, juce::roundToInt (apvts.getRawParameterValue ("mix")->load()));
}

bool MixMasterProcessor::exportClean() const { return pClean->load() > 0.5f; }

double MixMasterProcessor::passageSeconds() const { return apvts.getRawParameterValue ("passage")->load(); }
double MixMasterProcessor::listenSeconds() const { return ph == P_LISTENING ? nowS() - phaseStart : 0.0; }

//==============================================================================
void MixMasterProcessor::listenAll()
{
    if (! master) return;
    //  LISTEN ALL would set up buses that EXPORT CLEAN keeps out
    if (exportClean() && ph != P_LISTENING) return;
    if (ph == P_LISTENING)
    {
        //  pressed again: stop early, if the passage is long enough to measure
        if (nowS() - phaseStart >= kMinS) { link.stopListen(); ph = P_ANALYSING; phaseStart = nowS(); }
        return;
    }
    if (ph == P_ANALYSING || ph == P_BALANCING) return;
    report = {};
    listeningSlots.clear();
    //  what UNDO sends back: every bus as it is now
    undoSet.clear();
    for (const auto& b : seen) { BusSnap s; if (snapBus (b, s)) undoSet.push_back (std::move (s)); }
    link.startListen (false);
    ph = P_LISTENING;
    phaseStart = nowS();
}

void MixMasterProcessor::timerCallback()
{
    master = link.beat();
    masterNow.store (master);
    if (master) link.setClean (exportClean());
    mixlink::BusView v[mixlink::kBuses];
    const int n = link.buses (v, mixlink::kBuses);
    seen.assign (v, v + n);
    if (! master) return;
    syncProxy();

    switch (ph)
    {
        case P_LISTENING:
        {
            for (const auto& b : seen)
                if (b.answered && std::find (listeningSlots.begin(), listeningSlots.end(), b.slot) == listeningSlots.end())
                    listeningSlots.push_back (b.slot);
            if (nowS() - phaseStart >= passageSeconds()) { link.stopListen(); ph = P_ANALYSING; phaseStart = nowS(); }
            break;
        }
        case P_ANALYSING:
        {
            //  every bus that took part has answered (or gone), or the time is up
            bool waiting = false;
            for (int s : listeningSlots)
                for (const auto& b : seen)
                    if (b.slot == s && b.answered && (b.listenState == mixlink::S_LISTENING || b.listenState == mixlink::S_ANALYSING))
                        waiting = true;
            if (! waiting || nowS() - phaseStart > kAnalyseTimeoutS) finishBalance();
            break;
        }
        case P_BALANCING:
        {
            bool pending = false;
            for (const auto& b : seen)
                if (std::find (balSlots.begin(), balSlots.end(), b.slot) != balSlots.end() && b.outPending) pending = true;
            if (! pending || nowS() - phaseStart > kOutTimeoutS)
            {
                //  the final report: what each bus did, read back from the buses
                //  (report.bus and balSlots are in the same order)
                for (size_t k = 0; k < report.bus.size() && k < balSlots.size(); ++k)
                    for (const auto& b : seen)
                        if (b.slot == balSlots[k] && report.bus[k].outMoved && ! b.outPending && ! b.outTaken)
                        { report.bus[k].outMoved = false; report.bus[k].why = "OUT locked"; }
                report.done = true;
                ph = P_DONE;
            }
            break;
        }
        case P_IDLE: case P_DONE: default: break;
    }
}

void MixMasterProcessor::finishBalance()
{
    const auto& pr = mm::preset (presetIndex());
    report = {};
    report.presetName = pr.name;
    balIn.clear(); balSlots.clear();
    std::vector<const mixlink::BusView*> part;
    for (int s : listeningSlots)
        for (const auto& b : seen)
            if (b.slot == s) part.push_back (&b);

    for (const auto* b : part)
    {
        mm::BusIn x;
        x.busType = b->busType;
        x.out = b->out;
        x.lufsAfter = b->lufsAfter;
        x.heardS = b->heardS;
        x.outLocked = (b->locks & mixlink::L_OUT) != 0;
        x.valid = b->answered && b->listenState == mixlink::S_DONE;
        balIn.push_back (x);
        balSlots.push_back (b->slot);
    }

    const bool doBalance = apvts.getRawParameterValue ("balance")->load() > 0.5f;
    if (doBalance) bal = mm::balance (balIn, pr);
    int heard = 0, moved = 0;
    for (size_t k = 0; k < part.size(); ++k)
    {
        const auto* b = part[k];
        BusReport r;
        r.name = b->name.empty() ? juce::String ("(unnamed)") : juce::String (b->name);
        r.bus = busName (b->busType);
        r.heard = balIn[k].valid;
        r.inDelta = b->inDelta;
        r.lufsAfter = b->lufsAfter;
        r.busReport = b->report;
        if (! r.heard) r.why = b->listenState == mixlink::S_FAILED ? "nothing heard" : "no answer";
        if (doBalance && bal.ok && k < bal.bus.size())
        {
            const auto& o = bal.bus[k];
            if (o.moved) { link.sendOut (b->slot, o.newOut); r.outMoved = true; r.outDelta = o.delta; ++moved; }
            else if (r.why.isEmpty()) r.why = o.why.empty() ? juce::String ("already in place") : juce::String (o.why);
            if (o.clamped) r.why = "OUT at the end of its range";
        }
        heard += r.heard ? 1 : 0;
        report.bus.push_back (r);
    }
    report.summary = juce::String (heard) + " of " + juce::String ((int) part.size()) + " buses heard"
                   + (doBalance ? (bal.ok ? ", " + juce::String (moved) + " balanced to " + pr.name : juce::String (", no balance: ") + bal.note)
                                : juce::String (", balance off"));
    if (part.empty()) report.summary = "no bus answered - is the song playing, and is " MX_BUS_NAME " on your group buses?";
    ph = P_BALANCING;
    phaseStart = nowS();
}

//==============================================================================
bool MixMasterProcessor::snapBus (const mixlink::BusView& b, BusSnap& s) const
{
    float v[mixlink::kVals]; int n = 0; std::string pn;
    if (! link.readSettings (b.slot, v, n, pn)) return false;
    s.slot = b.slot; s.name = b.name; s.type = b.busType;
    s.v.assign (v, v + n); s.preset = pn; s.locks = b.locks;
    return true;
}

void MixMasterProcessor::sendSnap (const BusSnap& s, bool withLocks)
{
    link.sendSettings (s.slot, s.v.data(), (int) s.v.size(), s.preset, withLocks, s.locks);
}

int MixMasterProcessor::undoListenAll()
{
    if (! canUndo() || ! master) return 0;
    int sent = 0;
    for (const auto& s : undoSet)
        for (const auto& b : seen)
            if (b.slot == s.slot && b.name == s.name && b.busType == s.type) { sendSnap (s, false); ++sent; }
    undoSet.clear();
    report = {};
    report.done = true;
    report.summary = "LISTEN ALL undone: " + juce::String (sent) + (sent == 1 ? " bus back as it was" : " buses back as they were");
    ph = P_IDLE;
    return sent;
}

//==============================================================================
juce::File MixMasterProcessor::mixFolder() const
{
   #if MIXALOT_BRAND
    return brokild::patchFolder ("Mixalot Mix Master", { "mix-master" }, "*.mixalot", { "Mixalot Master", "Mix Master" });
   #else
    return brokild::patchFolder ("Mix Master", { "mix-master" }, "*.mixalot");
   #endif
}

juce::Array<juce::File> MixMasterProcessor::mixFiles() const
{
    auto files = mixFolder().findChildFiles (juce::File::findFiles, false, "*.mixalot");
    files.sort();
    return files;
}

bool MixMasterProcessor::saveMix (const juce::File& f, const juce::String& name, juce::String& rep)
{
    juce::Array<juce::var> list;
    juce::StringArray named;
    for (const auto& b : seen)
    {
        BusSnap s;
        if (! snapBus (b, s)) continue;
        auto* o = new juce::DynamicObject();
        o->setProperty ("track", juce::String (s.name));
        o->setProperty ("bus", busName (s.type));
        o->setProperty ("preset", juce::String (s.preset));
        o->setProperty ("locks", (int) s.locks);
        auto* pv = new juce::DynamicObject();
        for (int i = 0; i < (int) s.v.size() && i < bs::kNumParams; ++i)
            if (bs::specs()[i].member != &bs::Params::bus) pv->setProperty (bs::specs()[i].id, s.v[(size_t) i]);
        o->setProperty ("params", juce::var (pv));
        list.add (juce::var (o));
        named.add ((s.name.empty() ? juce::String ("(unnamed)") : juce::String (s.name)) + " (" + busName (s.type) + ")");
    }
    auto* m = new juce::DynamicObject();
    //  every master setting but EXPORT CLEAN (a session state, not a mix's)
    for (auto* prm : getParameters())
        if (auto* wid = dynamic_cast<juce::AudioProcessorParameterWithID*> (prm); wid != nullptr && wid->paramID != "clean")
            m->setProperty (wid->paramID, apvts.getRawParameterValue (wid->paramID)->load());
    auto* o = new juce::DynamicObject();
    o->setProperty ("app", "mix-master");
    o->setProperty ("type", "mix");
    o->setProperty ("build", MM_BUILD_ID);
    o->setProperty ("name", name);
    o->setProperty ("master", juce::var (m));
    o->setProperty ("buses", list);
    if (! f.replaceWithText (juce::JSON::toString (juce::var (o), false))) { rep = "could not write " + f.getFullPathName(); return false; }
    mixLabel = name;
    rep = "saved " + juce::String (named.size()) + (named.size() == 1 ? " bus: " : " buses: ") + named.joinIntoString (", ");
    return true;
}

bool MixMasterProcessor::loadMix (const juce::File& f, juce::String& rep)
{
    const auto v = juce::JSON::parse (f.loadFileAsString());
    if (! v.isObject() || v["app"].toString() != "mix-master" || v["type"].toString() != "mix")
    { rep = f.getFileName() + " is not a MIX file"; return false; }
    if (! master) { rep = "another master holds the role"; return false; }

    //  the master's own settings
    if (auto* mo = v["master"].getDynamicObject())
        for (const auto& kv : mo->getProperties())
            if (auto* prm = apvts.getParameter (kv.name.toString()); prm != nullptr && kv.name.toString() != "clean")
                prm->setValueNotifyingHost (prm->convertTo0to1 ((float) (double) kv.value));

    std::vector<bool> used (seen.size(), false);
    juce::StringArray placed, missing, untouched;
    if (auto* arr = v["buses"].getArray())
    {
        //  two passes: every exact track name first, then the rest by bus type
        std::vector<int> target ((size_t) arr->size(), -1);
        for (int pass = 0; pass < 2; ++pass)
            for (int k = 0; k < arr->size(); ++k)
            {
                if (target[(size_t) k] >= 0) continue;
                const auto& e = arr->getReference (k);
                const juce::String track = e["track"].toString(), busT = e["bus"].toString();
                for (size_t j = 0; j < seen.size(); ++j)
                {
                    if (used[j]) continue;
                    const bool hit = pass == 0 ? (track.isNotEmpty() && track.equalsIgnoreCase (juce::String (seen[j].name)))
                                               : busT.equalsIgnoreCase (busName (seen[j].busType));
                    if (hit) { target[(size_t) k] = (int) j; used[j] = true; break; }
                }
            }
        for (int k = 0; k < arr->size(); ++k)
        {
            const auto& e = arr->getReference (k);
            const juce::String label = e["track"].toString().isNotEmpty() ? e["track"].toString() : e["bus"].toString();
            if (target[(size_t) k] < 0) { missing.add (label); continue; }
            const auto& b = seen[(size_t) target[(size_t) k]];
            //  start from the bus as it is (a value the file does not name stays),
            //  then every value the file names; the bus TYPE comes from the file
            BusSnap s;
            if (! snapBus (b, s)) { missing.add (label); continue; }
            s.v.resize ((size_t) bs::kNumParams, 0.0f);
            bs::Params p;
            for (int i = 0; i < bs::kNumParams; ++i) p.*(bs::specs()[i].member) = s.v[(size_t) i];
            if (auto* pv = e["params"].getDynamicObject())
                for (const auto& kv : pv->getProperties()) bs::setById (p, kv.name.toString().toRawUTF8(), (float) (double) kv.value);
            for (int t = 0; t < bs::kNumBuses; ++t) if (e["bus"].toString().equalsIgnoreCase (bs::bus (t).name)) p.bus = (float) t;
            for (int i = 0; i < bs::kNumParams; ++i) s.v[(size_t) i] = p.*(bs::specs()[i].member);
            s.preset = e["preset"].toString().toStdString();
            s.locks = (uint32_t) (int) e["locks"];
            sendSnap (s, true);
            placed.add (label + (juce::String (b.name).equalsIgnoreCase (label) ? juce::String() : " -> " + juce::String (b.name)));
        }
    }
    for (size_t j = 0; j < seen.size(); ++j) if (! used[j]) untouched.add (seen[j].name.empty() ? juce::String ("(unnamed)") : juce::String (seen[j].name));
    mixLabel = v["name"].toString().isNotEmpty() ? v["name"].toString() : f.getFileNameWithoutExtension();
    rep = "loaded " + mixLabel + ": " + juce::String (placed.size()) + (placed.size() == 1 ? " bus" : " buses")
        + (placed.isEmpty() ? juce::String() : " (" + placed.joinIntoString (", ") + ")");
    if (! missing.isEmpty()) rep << "; no bus here for " << missing.joinIntoString (", ");
    if (! untouched.isEmpty()) rep << "; left as they are: " << untouched.joinIntoString (", ");
    return true;
}

//==============================================================================
std::vector<float> MixMasterProcessor::proxyValues() const
{
    std::vector<float> v ((size_t) bs::kNumParams);
    const auto p = proxy->currentParams();
    for (int i = 0; i < bs::kNumParams; ++i) v[(size_t) i] = p.*(bs::specs()[i].member);
    return v;
}

bool MixMasterProcessor::editBus (int slot)
{
    const mixlink::BusView* b = nullptr;
    for (const auto& x : seen) if (x.slot == slot) b = &x;
    BusSnap s;
    if (b == nullptr || ! snapBus (*b, s)) return false;
    if (proxy == nullptr) proxy = std::make_unique<BusStripProcessor> (BusStripProcessor::ProxyTag {});
    s.v.resize ((size_t) bs::kNumParams, 0.0f);
    bs::Params p;
    for (int i = 0; i < bs::kNumParams; ++i) p.*(bs::specs()[i].member) = s.v[(size_t) i];
    proxy->applyParams (p);
    proxy->setPresetName (juce::String (s.preset));
    proxy->setLocks (s.locks);
    proxy->proxyTarget = (b->name.empty() ? juce::String ("(unnamed)") : juce::String (b->name)) + " - " + busName (b->busType) + " bus";
    editSlot = slot;
    editName = b->name;
    lastSynced = proxyValues();
    lastLocks = proxy->locks();
    lastPreset = proxy->currentName().toStdString();
    return true;
}

void MixMasterProcessor::stopEditing() { editSlot = -1; editName.clear(); }

void MixMasterProcessor::syncProxy()
{
    if (proxy == nullptr || editSlot < 0) return;
    const mixlink::BusView* b = nullptr;
    for (const auto& x : seen) if (x.slot == editSlot && x.name == editName) b = &x;
    if (b == nullptr) { stopEditing(); return; }             // the bus is gone (or its slot reused)

    const auto pv = proxyValues();
    const uint32_t pl = proxy->locks();
    const std::string pp = proxy->currentName().toStdString();
    if (! nearlySame (pv, lastSynced) || pl != lastLocks || pp != lastPreset)
    {
        //  edited here: to the bus
        link.sendSettings (editSlot, pv.data(), (int) pv.size(), pp, true, pl);
        lastSynced = pv; lastLocks = pl; lastPreset = pp;
        return;
    }
    if (b->setPending) return;                               // our edit is on its way
    float v[mixlink::kVals]; int n = 0; std::string pn;
    if (! link.readSettings (editSlot, v, n, pn)) return;
    std::vector<float> bv (v, v + n);
    bv.resize ((size_t) bs::kNumParams, 0.0f);
    if (! nearlySame (bv, lastSynced) || b->locks != lastLocks || pn != lastPreset)
    {
        //  changed on the bus: to the stand-in
        bs::Params p;
        for (int i = 0; i < bs::kNumParams; ++i) p.*(bs::specs()[i].member) = bv[(size_t) i];
        proxy->applyParams (p);
        proxy->setPresetName (juce::String (pn));
        proxy->setLocks (b->locks);
        lastSynced = proxyValues(); lastLocks = proxy->locks(); lastPreset = proxy->currentName().toStdString();
    }
}

//==============================================================================
void MixMasterProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("build", MM_BUILD_ID, nullptr);
    state.setProperty ("mixName", mixLabel, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void MixMasterProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        auto tree = juce::ValueTree::fromXml (*xml);
        if (! tree.isValid()) return;
        mixLabel = tree.getProperty ("mixName", "").toString();
        tree.removeProperty ("mixName", nullptr);
        apvts.replaceState (tree);
    }
}

juce::AudioProcessorEditor* MixMasterProcessor::createEditor() { return new MixMasterEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MixMasterProcessor(); }
