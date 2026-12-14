#include "Processor.h"
#include "Editor.h"

Rite2Processor::Rite2Processor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
}

Rite2Processor::~Rite2Processor() = default;

bool Rite2Processor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono()) return false;
    return l.getMainInputChannelSet() == out;
}

void Rite2Processor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
    monoR.assign ((size_t) juce::jmax (1, samplesPerBlock), 0.0f);
}

void Rite2Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    for (int c = getTotalNumInputChannels(); c < getTotalNumOutputChannels(); ++c) buffer.clear (c, 0, n);

    bool clock = false; double ppq = 0.0, bpm = 120.0; bool playing = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto q = pos->getPpqPosition()) { clock = true; ppq = *q; }
            if (auto b = pos->getBpm()) bpm = *b;
            playing = pos->getIsPlaying();
            if (auto lp = pos->getLoopPoints())
            {
                const auto sig = pos->getTimeSignature();
                const auto bar = pos->getPpqPositionOfLastBarStart();
                hostLoopSeen.store (true, std::memory_order_relaxed);
                engine.offerLoop (lp->ppqStart, lp->ppqEnd,
                                  sig ? sig->numerator : 4, sig ? sig->denominator : 4,
                                  bar ? *bar : 0.0, bar.hasValue());
            }
        }
    hostPlaying.store (playing, std::memory_order_relaxed);
    engine.setTransport (clock, ppq, bpm, playing);

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : L;
    if (R == L)
    {
        // mono: run the engine in stereo on a copy and take the mean back
        if ((int) monoR.size() < n) return;      // a block larger than promised: left as it came
        std::copy (L, L + n, monoR.begin());
        engine.process (L, monoR.data(), n);
        for (int i = 0; i < n; ++i) L[i] = 0.5f * (L[i] + monoR[(size_t) i]);
    }
    else engine.process (L, R, n);
}

juce::AudioProcessorEditor* Rite2Processor::createEditor() { return new Rite2Editor (*this); }

// ---- state ---------------------------------------------------------------------------------------------------------
juce::String Rite2Processor::stateXml() const
{
    juce::XmlElement x ("RITE2");
    x.setAttribute ("version", 1);
    x.setAttribute ("follow", engine.follow.load() ? 1 : 0);
    x.setAttribute ("fadeIn", engine.fadeIn.load() ? 1 : 0);
    x.setAttribute ("fadeOut", engine.fadeOut.load() ? 1 : 0);
    x.setAttribute ("fadeLen", engine.fadeLen.load());
    const auto iv = engine.interval();
    auto* t = x.createNewChildElement ("TRANSITION");
    t->setAttribute ("start", iv.start); t->setAttribute ("end", iv.end);
    t->setAttribute ("num", iv.num); t->setAttribute ("den", iv.den); t->setAttribute ("barPhase", iv.barPhase);
    for (int i = 0; i < rite2::kNumFx; ++i)
    {
        const auto& f = engine.fx[(size_t) i];
        const auto& d = engine.desc (i);
        auto* e = x.createNewChildElement ("FX");
        e->setAttribute ("id", rite2::kFxIds[i]);
        e->setAttribute ("on", f.on ? 1 : 0);
        e->setAttribute ("from", f.from); e->setAttribute ("to", f.to);
        for (int p = 0; p < d.numParams; ++p)
        {
            e->setAttribute (juce::String ("start_") + d.params[p].id, f.A[p]);
            e->setAttribute (juce::String ("end_") + d.params[p].id, f.B[p]);
        }
    }
    return x.toString();
}

void Rite2Processor::applyXml (const juce::String& s)
{
    auto x = juce::parseXML (s);
    if (x == nullptr || ! x->hasTagName ("RITE2")) return;
    engine.follow = x->getIntAttribute ("follow", 1) != 0;
    engine.fadeIn = x->getIntAttribute ("fadeIn", 1) != 0;
    engine.fadeOut = x->getIntAttribute ("fadeOut", 1) != 0;
    engine.fadeLen = juce::jlimit (0, 3, x->getIntAttribute ("fadeLen", 0));
    if (auto* t = x->getChildByName ("TRANSITION"))
    {
        rite2::Interval iv;
        iv.start = t->getDoubleAttribute ("start"); iv.end = t->getDoubleAttribute ("end");
        iv.num = t->getIntAttribute ("num", 4); iv.den = t->getIntAttribute ("den", 4);
        iv.barPhase = t->getDoubleAttribute ("barPhase");
        engine.setInterval (iv);
    }
    for (auto* e : x->getChildWithTagNameIterator ("FX"))
    {
        // by name, never by row: a saved transition keeps its meaning if the rows are ever reordered
        const auto id = e->getStringAttribute ("id");
        for (int i = 0; i < rite2::kNumFx; ++i)
        {
            if (id != rite2::kFxIds[i]) continue;
            auto& f = engine.fx[(size_t) i];
            const auto& d = engine.desc (i);
            engine.setDefaults (i);
            f.on = e->getIntAttribute ("on") != 0;
            f.from = e->getDoubleAttribute ("from"); f.to = e->getDoubleAttribute ("to");
            for (int p = 0; p < d.numParams; ++p)
            {
                f.A[p] = (float) e->getDoubleAttribute (juce::String ("start_") + d.params[p].id, d.params[p].def);
                f.B[p] = (float) e->getDoubleAttribute (juce::String ("end_") + d.params[p].id, d.params[p].def);
            }
        }
    }
}

void Rite2Processor::getStateInformation (juce::MemoryBlock& dest)
{
    const auto s = stateXml();
    dest.replaceAll (s.toRawUTF8(), s.getNumBytesAsUTF8());
}

void Rite2Processor::setStateInformation (const void* data, int size)
{
    applyXml (juce::String::fromUTF8 (static_cast<const char*> (data), size));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Rite2Processor(); }
