#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <brokild_paths.h>

namespace
{
    juce::String valueText (const at::PSpec& s, float v)
    {
        const juce::String u (s.unit);
        if (s.kind == at::K_CHOICE)
        {
            const auto items = juce::StringArray::fromTokens (s.choices, "|", "");
            return items[juce::jlimit (0, items.size() - 1, juce::roundToInt (v))];
        }
        if (juce::String (s.id) == "gate" && v < 0.5f) return "OFF";
        if (u == "Hz") return juce::String (juce::roundToInt (v)) + " Hz";
        if (u == "st") return juce::String (v, 1) + " st";
        if (u == "sst") return (v > 0.0f ? "+" : "") + juce::String (v, 1) + " st";
        if (u == "ms" && s.hi <= 20.0f) return juce::String (v, 1) + " ms";
        if (u == "ct") return juce::String (juce::roundToInt (v)) + " ct";
        if (u == "sct") { const int c = juce::roundToInt (v); return (c > 0 ? "+" : "") + juce::String (c) + " ct"; }
        if (u == "ms") return v >= 1000.0f ? juce::String (v / 1000.0f, 2) + " s" : juce::String (juce::roundToInt (v)) + " ms";
        if (u == "%")  return juce::String (juce::roundToInt (v * 100.0f)) + " %";
        if (u == "bi") { const int p = juce::roundToInt (v * 100.0f); return (p > 0 ? "+" : "") + juce::String (p) + " %"; }
        if (u == "dB") return (v > 0.0f ? "+" : "") + juce::String (v, 1) + " dB";
        return juce::String (v, 2);
    }
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout ATomProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int i = 0; i < at::kNumParams; ++i)
    {
        const auto& s = at::specs()[i];
        const juce::ParameterID pid { s.id, 1 };
        if (s.kind == at::K_CHOICE)
            l.add (std::make_unique<juce::AudioParameterChoice> (
                pid, s.name, juce::StringArray::fromTokens (s.choices, "|", ""), (int) s.def));
        else
        {
            juce::NormalisableRange<float> r (s.lo, s.hi);
            if (s.centre > 0.0f) r.setSkewForCentre (s.centre);
            const at::PSpec* sp = &s;
            l.add (std::make_unique<juce::AudioParameterFloat> (
                pid, s.name, r, s.def,
                juce::AudioParameterFloatAttributes().withStringFromValueFunction (
                    [sp] (float v, int) { return valueText (*sp, v); })));
        }
    }
    return l;
}

ATomProcessor::ATomProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Out", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ATOM", layout())
{
    for (int i = 0; i < at::kNumParams; ++i)
        raw[(size_t) i] = apvts.getRawParameterValue (at::specs()[i].id);
    //  a fresh instance IS the Init preset, level and all
    applyParams (at::presetParams (0));
    reference = at::presetParams (0);
    //  and opens in the view last chosen (SIMPLE the first time)
    advanced = rememberView && settings().getBoolValue ("advancedView", false);
}

juce::PropertiesFile& ATomProcessor::settings()
{
    static juce::PropertiesFile f ([]
    {
        juce::PropertiesFile::Options o;
        o.applicationName = "ATom"; o.folderName = "Brokild"; o.filenameSuffix = ".settings";
        o.osxLibrarySubFolder = "Application Support";
        return o;
    }());
    return f;
}

void ATomProcessor::setAdvancedView (bool a)
{
    advanced = a;
    if (! rememberView) return;
    settings().setValue ("advancedView", a);
    settings().saveIfNeeded();
}

int ATomProcessor::hiddenEdits() const
{
    const auto p = currentParams();
    int n = 0;
    for (int i = 0; i < at::kNumParams; ++i)
    {
        const auto& s = at::specs()[i];
        if (at::inSimpleView (s.id)) continue;
        const float span = std::max (1.0e-6f, s.hi - s.lo);
        if (std::abs (p.*(s.member) - reference.*(s.member)) > 1.0e-3f * span) ++n;
    }
    return n;
}

void ATomProcessor::resetHidden()
{
    beforeReset = currentParams();
    at::Params p = beforeReset;
    for (int i = 0; i < at::kNumParams; ++i)
        if (! at::inSimpleView (at::specs()[i].id)) p.*(at::specs()[i].member) = reference.*(at::specs()[i].member);
    applyParams (p);
    undoValid = true;
}

void ATomProcessor::undoReset()
{
    if (! undoValid) return;
    at::Params p = currentParams();
    for (int i = 0; i < at::kNumParams; ++i)
        if (! at::inSimpleView (at::specs()[i].id)) p.*(at::specs()[i].member) = beforeReset.*(at::specs()[i].member);
    applyParams (p);
    undoValid = false;
}

bool ATomProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void ATomProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
    scratch.setSize (1, juce::jmax (1, samplesPerBlock), false, false, true);
    setLatencySamples (engine.latencySamples());
}

at::Params ATomProcessor::currentParams() const
{
    at::Params p;
    for (int i = 0; i < at::kNumParams; ++i)
        p.*(at::specs()[i].member) = raw[(size_t) i]->load();
    return p;
}

void ATomProcessor::applyParams (const at::Params& p)
{
    for (int i = 0; i < at::kNumParams; ++i)
        if (auto* prm = apvts.getParameter (at::specs()[i].id))
            prm->setValueNotifyingHost (prm->convertTo0to1 (p.*(at::specs()[i].member)));
}

void ATomProcessor::setCurrentProgram (int index)
{
    currentPreset = juce::jlimit (0, at::numPresets() - 1, index);
    presetName = at::preset (currentPreset).name;
    applyParams (at::presetParams (currentPreset));
    reference = at::presetParams (currentPreset);
    undoValid = false;
}

//==============================================================================
void ATomProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const at::Params p = currentParams();

    //  the echo follows the host's tempo; on its own it runs at 120
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto b = pos->getBpm()) { bpm.store (*b); }
    engine.setTempo (bpm.load());

    if (const int v = uiHit.exchange (0); v > 0)
        engine.noteOnDrum (uiDrum.load(), uiArtic.load(), v / 127.0f);

    float* outL = buffer.getWritePointer (0);
    float* outR = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    if (outR == nullptr)
    {
        if (scratch.getNumSamples() < n) scratch.setSize (1, n, false, false, true);
        outR = scratch.getWritePointer (0);
    }

    int done = 0;
    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        if (! msg.isNoteOn()) continue;
        const int at = juce::jlimit (0, n, meta.samplePosition);
        if (at > done) { engine.process (p, outL + done, outR + done, at - done); done = at; }
        engine.noteOn (msg.getNoteNumber(), msg.getFloatVelocity());
    }
    if (done < n) engine.process (p, outL + done, outR + done, n - done);

    //  a mono bus gets the sum of the two sides
    if (buffer.getNumChannels() == 1)
        for (int i = 0; i < n; ++i) outL[i] = 0.5f * (outL[i] + outR[i]);
    for (int ch = 2; ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, n);
}

//==============================================================================
void ATomProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", currentPreset, nullptr);
    state.setProperty ("presetName", presetName, nullptr);
    state.setProperty ("view", advanced ? "advanced" : "simple", nullptr);
    juce::String ref;
    for (int i = 0; i < at::kNumParams; ++i)
        ref << at::specs()[i].id << "=" << juce::String (reference.*(at::specs()[i].member), 6) << ";";
    state.setProperty ("reference", ref, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, dest);
}

void ATomProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        auto tree = juce::ValueTree::fromXml (*xml);
        if (! tree.isValid()) return;
        currentPreset = (int) tree.getProperty ("preset", 0);
        presetName = tree.getProperty ("presetName", at::preset (currentPreset).name).toString();
        apvts.replaceState (tree);
        //  the view this project was left in (a project from before 261217.3: the view last chosen)
        if (tree.hasProperty ("view")) advanced = tree.getProperty ("view").toString() == "advanced";
        //  the sound as it was loaded; a project from before 261217.3 has none, so it is the sound as it is now
        reference = currentParams();
        const auto ref = juce::StringArray::fromTokens (tree.getProperty ("reference", "").toString(), ";", "");
        for (const auto& kv : ref)
            if (kv.contains ("="))
                at::setById (reference, kv.upToFirstOccurrenceOf ("=", false, false).toRawUTF8(), kv.fromFirstOccurrenceOf ("=", false, false).getFloatValue());
        undoValid = false;
    }
}

//==============================================================================
juce::File ATomProcessor::patchFolder() const
{
    return brokild::patchFolder ("ATom", { "atom" });
}

bool ATomProcessor::saveUserPatch (const juce::File& f, const juce::String& name)
{
    auto* obj = new juce::DynamicObject();
    obj->setProperty ("app", "atom");
    obj->setProperty ("build", AT_BUILD_ID);
    obj->setProperty ("name", name);
    auto* vals = new juce::DynamicObject();
    const auto p = currentParams();
    for (int i = 0; i < at::kNumParams; ++i)
        vals->setProperty (at::specs()[i].id, p.*(at::specs()[i].member));
    obj->setProperty ("params", juce::var (vals));
    const bool ok = f.replaceWithText (juce::JSON::toString (juce::var (obj), false));
    if (ok) { presetName = name; reference = p; undoValid = false; }
    return ok;
}

bool ATomProcessor::loadUserPatch (const juce::File& f)
{
    const auto v = juce::JSON::parse (f.loadFileAsString());
    if (! v.isObject() || v["app"].toString() != "atom") return false;
    //  defaults first, then whatever the file names: a patch from an older
    //  build lands every parameter it did not know about at its default
    at::Params p;
    for (int i = 0; i < at::kNumParams; ++i) p.*(at::specs()[i].member) = at::specs()[i].def;
    if (auto* d = v["params"].getDynamicObject())
        for (const auto& kv : d->getProperties())
            at::setById (p, kv.name.toString().toRawUTF8(), (float) (double) kv.value);
    applyParams (p);
    reference = p; undoValid = false;
    presetName = v["name"].toString().isNotEmpty() ? v["name"].toString() : f.getFileNameWithoutExtension();
    return true;
}

juce::AudioProcessorEditor* ATomProcessor::createEditor() { return new ATomEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ATomProcessor(); }
