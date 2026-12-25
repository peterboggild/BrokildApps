#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    //  the Finaliser's parameters in its own order (engine/finaliser.h); its first is the plug-in's bypass
    const char* const kIds[12] = { "bypass", "amount", "smooth", "boost", "cut", "linear", "eqon", "maxon", "gain", "ceil", "char", "speed" };
    constexpr double kLeast = 1.0;          // seconds of sound a spectrum has to be made of
}

//==============================================================================
//  the reference from a file: read and learned in the background, a stretch at a time
class LoudProcessor::FileReader  : public juce::Thread
{
public:
    FileReader (LoudProcessor& o, juce::File f) : juce::Thread ("Loud: reference file"), owner (o), file (std::move (f)) {}
    ~FileReader() override { stopThread (10000); }
    void run() override
    {
        const auto said = work();
        if (threadShouldExit()) return;
        { const juce::ScopedLock l (owner.lock); owner.fileText = said; }
        owner.reading = false;
        ++owner.rev;
    }
private:
    juce::String work()
    {
        juce::AudioFormatManager fm; fm.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (file));
        if (r == nullptr || r->numChannels < 1 || r->sampleRate < 8000 || r->lengthInSamples < 1) return "This file could not be read as sound: " + file.getFileName();
        tidespor::dsp::SpectrumLearner learner; learner.prepare (r->sampleRate);
        constexpr int n = 32768;
        juce::AudioBuffer<float> b (2, n);
        for (juce::int64 at = 0; at < r->lengthInSamples; at += n)
        {
            if (threadShouldExit()) return {};
            const int len = (int) juce::jmin ((juce::int64) n, r->lengthInSamples - at);
            b.clear(); r->read (&b, 0, len, at, true, true);
            learner.add (b.getReadPointer (0), b.getReadPointer (1), len);
            owner.progress = (float) ((double) (at + len) / (double) r->lengthInSamples);
        }
        const auto s = learner.result();
        if (! s.valid() || s.seconds < kLeast) return "Too little sound in " + file.getFileName() + " to learn from";
        Spectrum out; out.db = s.db; out.seconds = s.seconds; out.loudness = s.loudness; out.from = file.getFileName();
        owner.setLearned (REF, std::move (out));
        return "Learned the reference from " + file.getFileName();
    }
    LoudProcessor& owner;
    juce::File file;
};

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout LoudProcessor::layout()
{
    using F = juce::AudioParameterFloat;
    using A = juce::AudioParameterFloatAttributes;
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    auto pid = [] (const char* id) { return juce::ParameterID (id, 1); };
    auto text = [] (auto f) { return A().withStringFromValueFunction ([f] (float v, int) { return juce::String (f (v)); }); };
    auto db = text ([] (float v) { return (v > 0.04f ? "+" : "") + juce::String (v, 1) + " dB"; });
    l.add (std::make_unique<juce::AudioParameterBool> (pid ("eqon"), "Match EQ", true));
    l.add (std::make_unique<F> (pid ("amount"), "Match amount", juce::NormalisableRange<float> (0, 1), 0.5f, text ([] (float v) { return juce::String (juce::roundToInt (v * 100)) + " %"; })));
    juce::NormalisableRange<float> oct (1.0f / 24.0f, 1.0f); oct.setSkewForCentre (0.25f);
    l.add (std::make_unique<F> (pid ("smooth"), "Match smoothing", oct, 0.5f, text ([] (float v) { return v > 0.95f ? juce::String ("1 oct") : "1/" + juce::String (juce::roundToInt (1.0f / v)) + " oct"; })));
    l.add (std::make_unique<F> (pid ("boost"), "Match max boost", juce::NormalisableRange<float> (0, 24, 0.1f), 6.0f, db));
    l.add (std::make_unique<F> (pid ("cut"), "Match max cut", juce::NormalisableRange<float> (0, 24, 0.1f), 6.0f, text ([] (float v) { return (v > 0.04f ? "-" : "") + juce::String (v, 1) + " dB"; })));
    l.add (std::make_unique<juce::AudioParameterBool> (pid ("linear"), "Match linear phase", false));
    l.add (std::make_unique<juce::AudioParameterBool> (pid ("maxon"), "Maximiser", true));
    l.add (std::make_unique<F> (pid ("gain"), "Gain", juce::NormalisableRange<float> (0, 24, 0.1f), 0.0f, db));
    l.add (std::make_unique<F> (pid ("ceil"), "Ceiling", juce::NormalisableRange<float> (-6, 0, 0.1f), -0.5f, text ([] (float v) { return juce::String (v, 1) + " dBTP"; })));
    l.add (std::make_unique<juce::AudioParameterChoice> (pid ("char"), "Character", juce::StringArray { "Clean", "Punch", "Loud" }, 1));
    l.add (std::make_unique<F> (pid ("speed"), "Speed", juce::NormalisableRange<float> (0, 1), 0.5f, text ([] (float v) { return juce::String (juce::roundToInt (v * 100)) + " %"; })));
    l.add (std::make_unique<juce::AudioParameterBool> (pid ("bypass"), "Bypass", false));
    return l;
}

LoudProcessor::LoudProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withInput ("Reference", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "MIXALOTLOUD", layout())
{
    for (int i = 0; i < 12; ++i) raw[i] = apvts.getRawParameterValue (kIds[i]);
}

LoudProcessor::~LoudProcessor() { reader.reset(); }

bool LoudProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto st = juce::AudioChannelSet::stereo(), mo = juce::AudioChannelSet::mono();
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    if (in != out || (in != st && in != mo)) return false;
    if (l.inputBuses.size() > 1) { const auto sc = l.inputBuses.getReference (1); return sc.isDisabled() || sc == st || sc == mo; }
    return true;
}

void LoudProcessor::values (double* v) const
{
    for (int i = 0; i < 12; ++i) v[i] = raw[i]->load();
    v[0] = v[0] >= 0.5 ? 0.0 : 1.0;
}

void LoudProcessor::prepareToPlay (double sampleRate, int)
{
    fx.setOffline (isNonRealtime());
    fx.prepare (sampleRate);
    double v[12]; values (v);
    setLatencySamples (fx.latency (v));
}

void LoudProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    auto main = getBusBuffer (buffer, true, 0);
    const int n = main.getNumSamples();
    if (main.getNumChannels() < 1 || n < 1) return;
    double v[12]; values (v);
    if (const int late = fx.latency (v); late != getLatencySamples()) setLatencySamples (late);       // (linear phase switched)

    //  the sidechain: only listened to, before the output is written (its channels may be the same memory as others)
    auto sc = getBusCount (true) > 1 && getBus (true, 1)->isEnabled() ? getBusBuffer (buffer, true, 1) : juce::AudioBuffer<float>();
    const float fall = std::exp (-(float) n / (0.3f * (float) getSampleRate()));
    if (sc.getNumChannels() > 0)
    {
        scPeak = juce::jmax (sc.getMagnitude (0, n), scPeak.load() * fall);
        if (learnRef.load()) fx.feed ("ref", sc.getReadPointer (0), sc.getReadPointer (sc.getNumChannels() > 1 ? 1 : 0), n);
    }
    else scPeak = 0.0f;

    inPeak = juce::jmax (main.getMagnitude (0, n), inPeak.load() * fall);
    float* l = main.getWritePointer (0);
    if (main.getNumChannels() > 1) fx.process (v, l, main.getWritePointer (1), n);
    else
    {   // mono: the same sound on both sides, a stretch at a time
        float r[512];
        for (int at = 0; at < n; at += 512) { const int len = juce::jmin (512, n - at); std::copy (l + at, l + at + len, r); fx.process (v, l + at, r, len); }
    }
    outPeak = juce::jmax (main.getMagnitude (0, n), outPeak.load() * fall);
}

//==============================================================================
LoudProcessor::Spectrum LoudProcessor::learned (Which w) const { const juce::ScopedLock l (lock); return spec[w]; }

void LoudProcessor::setLearned (Which w, Spectrum s)
{
    fx.setData (w == REF ? "ref" : "src", s.db);
    { const juce::ScopedLock l (lock); spec[w] = std::move (s); }
    ++rev;
}

bool LoudProcessor::learning (Which w) const { return (w == REF ? learnRef : learnSrc).load(); }

void LoudProcessor::startLearning (Which w)
{
    if (learning (REF)) stopLearning (REF);                // one at a time: they are of different moments
    if (learning (SRC)) stopLearning (SRC);
    { const juce::ScopedLock l (lock); fileText.clear(); }
    fx.learn (w == REF ? "ref" : "src", true);
    (w == REF ? learnRef : learnSrc) = true;
}

juce::var LoudProcessor::report() const { return juce::JSON::parse (juce::String (fx.report())); }

double LoudProcessor::heardSeconds() const { return (double) report().getProperty ("seconds", 0.0); }

juce::String LoudProcessor::stopLearning (Which w)
{
    if (! learning (w)) return {};
    (w == REF ? learnRef : learnSrc) = false;
    fx.learn (w == REF ? "ref" : "src", false);
    const auto last = report().getProperty ("last", {});
    const juce::String what = w == REF ? "the reference" : "the source";
    Spectrum s;
    if (auto* a = last.getProperty ("db", {}).getArray()) for (const auto& x : *a) s.db.push_back ((float) (double) x);
    s.seconds = (double) last.getProperty ("seconds", 0.0); s.loudness = (double) last.getProperty ("loudness", -200.0);
    if (! s.valid() || s.seconds < kLeast)
        return (double) last.getProperty ("heard", 0.0) < kLeast ? "Nothing learned: play the song while it learns" : w == REF ? "Nothing learned: no sound came in on the sidechain" : "Nothing learned: it was silent";
    s.from = w == REF ? "the sidechain" : "this track";
    const auto secs = juce::String (s.seconds, 1);
    setLearned (w, std::move (s));
    return "Learned " + what + " from " + secs + " s of sound";
}

void LoudProcessor::learnFile (const juce::File& f)
{
    if (learning (REF)) stopLearning (REF);
    reader.reset();
    { const juce::ScopedLock l (lock); fileText.clear(); }
    progress = 0.0f; reading = true;
    reader = std::make_unique<FileReader> (*this, f);
    reader->startThread (juce::Thread::Priority::low);
}

juce::String LoudProcessor::fileReport() const { const juce::ScopedLock l (lock); return fileText; }

bool LoudProcessor::sidechainConnected() const { return getBusCount (true) > 1 && getBus (true, 1)->isEnabled(); }

bool LoudProcessor::referenceLouder (double& db) const
{
    const juce::ScopedLock l (lock);
    if (! spec[REF].valid() || ! spec[SRC].valid() || spec[REF].loudness < -100 || spec[SRC].loudness < -100) return false;
    db = spec[REF].loudness - spec[SRC].loudness;
    return true;
}

void LoudProcessor::setParam (const char* id, float v)
{
    auto* p = apvts.getParameter (id);
    p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (v)); p->endChangeGesture();
}

const std::vector<LoudProcessor::Preset>& LoudProcessor::presets()
{
    static const std::vector<Preset> list {
        { "Only the ceiling", "no gain: it only catches peaks", 0, -0.5f, 0, 0.5f },
        { "Gentle", "a little louder, calm: quiet and acoustic songs", 2, -0.5f, 0, 0.3f },
        { "Balanced", "where to start: a few dB louder, the hits keep their snap", 4, -0.5f, 1, 0.5f },
        { "Punchy drums", "lets go quickly between the hits", 5, -0.5f, 1, 0.7f },
        { "Loud", "as loud as most modern rock; listen for what it costs", 7, -0.5f, 2, 0.6f },
        { "Streaming", "ceiling at -1 dB, which the streaming services ask for", 3, -1.0f, 0, 0.4f },
    };
    return list;
}

void LoudProcessor::loadPreset (const Preset& p) { setParam ("gain", p.gain); setParam ("ceil", p.ceiling); setParam ("char", (float) p.character); setParam ("speed", p.speed); setParam ("maxon", 1.0f); }

juce::String LoudProcessor::asLoudAsReference()
{
    double d = 0;
    if (! referenceLouder (d)) return "Learn the reference and the source first: their loudness is learned with them";
    const float g = (float) (std::round (juce::jlimit (0.0, 24.0, d) * 10.0) / 10.0);
    setParam ("gain", g);
    return d <= 0 ? "The source is as loud as the reference already: GAIN 0 dB" : "GAIN " + juce::String (g, 1) + " dB: as loud as the reference";
}

LoudProcessor::Meters LoudProcessor::meters() const
{
    Meters m; const auto r = report();
    auto db = [] (float x) { return juce::Decibels::gainToDecibels (x, -100.0f); };
    m.in = db (inPeak.load()); m.out = db (outPeak.load());
    m.gr = (float) (double) r.getProperty ("gr", 0.0); m.lufs = (float) (double) r.getProperty ("lufs", -100.0); m.lufsAll = (float) (double) r.getProperty ("lufsAll", -100.0);
    return m;
}

std::vector<float> LoudProcessor::curve() const
{
    std::vector<float> o; const auto r = report();
    if (auto* a = r.getProperty ("curve", {}).getArray()) for (const auto& x : *a) o.push_back ((float) (double) x);
    return o;
}

void LoudProcessor::restartLoudness() { fx.learn ("loudness", true); }

//==============================================================================
void LoudProcessor::getStateInformation (juce::MemoryBlock& out)
{
    auto tree = apvts.copyState();
    for (const auto w : { REF, SRC })
    {
        const auto s = learned (w); if (! s.valid()) continue;
        juce::ValueTree t (w == REF ? "REFERENCE" : "SOURCE");
        juce::StringArray n; for (float x : s.db) n.add (juce::String (x, 3));
        t.setProperty ("db", n.joinIntoString (" "), nullptr); t.setProperty ("seconds", s.seconds, nullptr);
        t.setProperty ("loudness", s.loudness, nullptr); t.setProperty ("from", s.from, nullptr);
        tree.appendChild (t, nullptr);
    }
    if (auto xml = tree.createXml()) copyXmlToBinary (*xml, out);
}

void LoudProcessor::setStateInformation (const void* data, int size)
{
    const auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
    auto tree = juce::ValueTree::fromXml (*xml);
    for (const auto w : { REF, SRC })
    {
        Spectrum s; auto t = tree.getChildWithName (w == REF ? "REFERENCE" : "SOURCE");
        if (t.isValid())
        {
            for (const auto& x : juce::StringArray::fromTokens (t["db"].toString(), " ", {})) s.db.push_back (x.getFloatValue());
            s.seconds = t["seconds"]; s.loudness = t["loudness"]; s.from = t["from"].toString();
            tree.removeChild (t, nullptr);
        }
        if (! s.valid()) s = {};
        setLearned (w, std::move (s));
    }
    apvts.replaceState (tree);
}

juce::AudioProcessorEditor* LoudProcessor::createEditor() { return new LoudEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new LoudProcessor(); }
