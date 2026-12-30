#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    juce::String pctText (float v, int)   { return juce::String ((int) std::lround (v)) + " %"; }
    juce::String dbText  (float v, int)   { return v <= -59.5f ? juce::String ("-inf")
                                                               : juce::String (v, 1) + " dB"; }
    juce::String panText (float v, int)
    {
        const int p = (int) std::lround (v);
        if (p == 0) return "C";
        return (p < 0 ? "L" : "R") + juce::String (std::abs (p));
    }
}

// ---------------------------------------------------------------------------
juce::AudioProcessorValueTreeState::ParameterLayout LegionProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;

    l.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { legion_ids::mix, 1 }, "MIX",
        juce::NormalisableRange<float> (0.0f, 100.0f), 50.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (pctText)));

    l.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { legion_ids::output, 1 }, "OUTPUT",
        juce::NormalisableRange<float> (-24.0f, 12.0f), 0.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (dbText)));

    l.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { legion_ids::humanize, 1 }, "HUMANISE",
        juce::NormalisableRange<float> (0.0f, 100.0f), 35.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (pctText)));

    l.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { legion_ids::detail, 1 }, "DETAIL",
        juce::StringArray { "FAST", "NORMAL", "BEST" }, 2));

    l.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { legion_ids::rackPos, 1 }, "BWFX ON",
        juce::StringArray { "HARMONY", "MASTER" }, 0));

    // ---- the LEVELLER: off by default, so no existing project changes ----
    {
        auto levDb = [] (float v, int) { return juce::String (v, 1) + " dB"; };
        l.add (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { legion_ids::levOn, 1 }, "LEVELLER", false));
        l.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { legion_ids::levTop, 1 }, "LEV TOP",
            juce::NormalisableRange<float> (-40.0f, 0.0f), -20.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (levDb)));
        l.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { legion_ids::levRatio, 1 }, "LEV RATIO",
            juce::NormalisableRange<float> (1.0f, 10.0f, 0.0f, 0.45f), 3.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (
                [] (float v, int) { return juce::String (v, 1) + ":1"; })));
        l.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { legion_ids::levLift, 1 }, "LEV LIFT",
            juce::NormalisableRange<float> (0.0f, 18.0f), 6.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (levDb)));
        l.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { legion_ids::levFloor, 1 }, "LEV FLOOR",
            juce::NormalisableRange<float> (-80.0f, -30.0f), -50.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (levDb)));
        l.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { legion_ids::levSpeed, 1 }, "LEV SPEED",
            juce::NormalisableRange<float> (0.0f, 100.0f), 50.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (pctText)));
    }

    for (int v = 0; v < legion::kVoices; ++v)
    {
        l.add (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { legion_ids::voice (v, "on"), 1 },
            "VOICE " + juce::String (v + 1), v == 0));

        for (int s = 0; s < kNumVoiceSpecs; ++s)
        {
            const auto& sp = kVoiceSpecs[s];
            float def = sp.def;
            if (juce::String (sp.id) == "pitch") def = kDefaultPitch[v];
            if (juce::String (sp.id) == "pan")   def = kDefaultPan[v];

            const juce::String unit (sp.unit);
            auto attrs = juce::AudioParameterFloatAttributes().withStringFromValueFunction (
                juce::String (sp.id) == "pan"   ? std::function<juce::String(float,int)> (panText)
              : unit == " dB"                   ? std::function<juce::String(float,int)> (dbText)
              : [unit, whole = sp.step == 1.0f || juce::String (sp.id) != "form", sign = sp.lo < 0.0f] (float x, int)
                {
                    const auto n = whole ? juce::String (juce::roundToInt (x)) : juce::String (x, 1);
                    return (sign && n.getFloatValue() > 0.0f ? "+" : "") + (n == "-0.0" ? juce::String ("0.0") : n) + unit;
                });

            l.add (std::make_unique<juce::AudioParameterFloat> (
                juce::ParameterID { legion_ids::voice (v, sp.id), 1 },
                "V" + juce::String (v + 1) + " " + sp.name,
                juce::NormalisableRange<float> (sp.lo, sp.hi, sp.step), def, attrs));
        }
    }

    bwfx_juce::addMacroParameters (l);

    //  the redesign's three, after everything a host has already seen
    for (auto& k : { std::make_tuple (legion_ids::singers,   "SINGERS",     50.0f),
                     std::make_tuple (legion_ids::sibilants, "SIBILANTS",   60.0f),
                     std::make_tuple (legion_ids::noise,     "NOISE STAYS",  0.0f) })
        l.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { std::get<0> (k), 1 }, std::get<1> (k),
            juce::NormalisableRange<float> (0.0f, 100.0f), std::get<2> (k),
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (pctText)));

    for (int v = 0; v < legion::kVoices; ++v)
        for (auto* w : { "mute", "solo" })
            l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { legion_ids::voice (v, w), 1 },
                "V" + juce::String (v + 1) + " " + juce::String (w).toUpperCase(), false));
    return l;
}

// ---------------------------------------------------------------------------
LegionProcessor::LegionProcessor()
    : AudioProcessor (BusesProperties()
          .withInput  ("In",  juce::AudioChannelSet::stereo(), true)
          .withOutput ("Out", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "LEGION", layout())
{
    pMix      = apvts.getRawParameterValue (legion_ids::mix);
    pOutput   = apvts.getRawParameterValue (legion_ids::output);
    pHumanize = apvts.getRawParameterValue (legion_ids::humanize);
    pSingers   = apvts.getRawParameterValue (legion_ids::singers);
    pSibilants = apvts.getRawParameterValue (legion_ids::sibilants);
    pNoise     = apvts.getRawParameterValue (legion_ids::noise);
    pDetail   = apvts.getRawParameterValue (legion_ids::detail);
    pRackPos  = apvts.getRawParameterValue (legion_ids::rackPos);
    pLevOn    = apvts.getRawParameterValue (legion_ids::levOn);
    pLevTop   = apvts.getRawParameterValue (legion_ids::levTop);
    pLevRatio = apvts.getRawParameterValue (legion_ids::levRatio);
    pLevLift  = apvts.getRawParameterValue (legion_ids::levLift);
    pLevFloor = apvts.getRawParameterValue (legion_ids::levFloor);
    pLevSpeed = apvts.getRawParameterValue (legion_ids::levSpeed);

    for (int v = 0; v < legion::kVoices; ++v)
    {
        pVoiceOn[v] = apvts.getRawParameterValue (legion_ids::voice (v, "on"));
        pMute[v]    = apvts.getRawParameterValue (legion_ids::voice (v, "mute"));
        pSolo[v]    = apvts.getRawParameterValue (legion_ids::voice (v, "solo"));
        for (int s = 0; s < kNumVoiceSpecs; ++s)
            pVoice[v][s] = apvts.getRawParameterValue (legion_ids::voice (v, kVoiceSpecs[s].id));
    }

    alone = wrapperType == wrapperType_Standalone;
    apvts.addParameterListener (legion_ids::detail, this);

    //  the rack's IR builds and other message-thread work must keep happening
    //  with the editor CLOSED — a project restore can enable the reverb long
    //  before the window opens (BWFX-DESIGN.md, the hard-won rules)
    startTimerHz (15);
}

LegionProcessor::~LegionProcessor()
{
    stopTimer();
    apvts.removeParameterListener (legion_ids::detail, this);
}

void LegionProcessor::timerCallback()
{
    bwfxRack.service();

    //  DETAIL changed the window, so the reported latency changed with it.
    //  Renegotiating latency is a message-thread job; the audio thread only
    //  ever sets the flag.
    if (latencyDirty.exchange (false))
        setLatencySamples (engine.latencySamples());
}

void LegionProcessor::parameterChanged (const juce::String& id, float)
{
    if (id == legion_ids::detail)
    {
        engine.setDetail ((int) pDetail->load());
        latencyDirty.store (true);
    }
}

//  Solo counts only on a voice that is on: a switch left behind on one that is
//  off must not silence the song.
bool LegionProcessor::anySolo() const
{
    for (int v = 0; v < legion::kVoices; ++v)
        if (pVoiceOn[v]->load() > 0.5f && pSolo[v]->load() > 0.5f) return true;
    return false;
}

bool LegionProcessor::audible (int v) const
{
    return pVoiceOn[v]->load() > 0.5f && pMute[v]->load() < 0.5f && (! anySolo() || pSolo[v]->load() > 0.5f);
}

juce::String LegionProcessor::render (LegionProcessor& p, const juce::AudioBuffer<float>& in, double rate,
                                      const juce::File& to, std::function<bool (double)> go)
{
    constexpr int kBlock = 512;
    p.setNonRealtime (true);
    p.setPlayConfigDetails (2, 2, rate, kBlock);
    p.prepareToPlay (rate, kBlock);
    for (int i = 0; i < 4; ++i) p.serviceNow();

    const int lat = p.getLatencySamples(), n = in.getNumSamples() + (int) (2.0 * rate);   // and room for what rings on
    juce::AudioBuffer<float> out (2, n), b (2, kBlock); juce::MidiBuffer midi;
    out.clear();
    for (int at = 0; at < n + lat; at += kBlock)
    {
        b.clear();
        const int k = juce::jlimit (0, kBlock, in.getNumSamples() - at);
        if (k > 0) for (int ch = 0; ch < 2; ++ch) b.copyFrom (ch, 0, in, ch, at, k);
        p.processBlock (b, midi);
        const int from = juce::jmax (0, lat - at), dst = at + from - lat, m = juce::jmin (kBlock - from, n - dst);
        if (from < kBlock && m > 0) for (int ch = 0; ch < 2; ++ch) out.copyFrom (ch, dst, b, ch, from, m);
        if ((at / kBlock) % 32 == 0) { p.serviceNow(); if (go && ! go ((double) at / (n + lat))) return "stopped"; }
    }
    const float peak = out.getMagnitude (0, n);
    if (peak > 0.999f) out.applyGain (0.999f / peak);       // a file cannot hold more than full scale

    const juce::File tmp = to.getSiblingFile (to.getFileNameWithoutExtension() + ".part");
    tmp.deleteFile();
    {
        auto file = std::make_unique<juce::FileOutputStream> (tmp);
        if (! file->openedOk()) return "Legion cannot write in " + to.getParentDirectory().getFullPathName();
        std::unique_ptr<juce::OutputStream> s (std::move (file));
        auto w = juce::WavAudioFormat().createWriterFor (s, juce::AudioFormatWriterOptions().withSampleRate (rate).withNumChannels (2).withBitsPerSample (24));
        if (w == nullptr) return "Legion cannot write this file.";
        if (! w->writeFromAudioSampleBuffer (out, 0, n)) return "The disk is full, or the file could not be written.";
    }
    return tmp.moveFileTo (to) ? juce::String() : "Legion cannot write " + to.getFileName();
}

// ---------------------------------------------------------------------------
bool LegionProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in  = l.getMainInputChannelSet();
    const auto out = l.getMainOutputChannelSet();

    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    if (in != juce::AudioChannelSet::mono() && in != juce::AudioChannelSet::stereo())
        return false;

    //  mono in / stereo out is the normal way to use this: one singer, a
    //  choir spread across the image
    return out.size() >= in.size();
}

void LegionProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    if (alone) take.prepare (sampleRate);
    engine.setDetail ((int) pDetail->load());
    engine.prepare (sampleRate, samplesPerBlock);
    bwfxRack.prepare (sampleRate, samplesPerBlock);
    //  sized for the longest window, so a DETAIL switch never reallocates
    leveller.prepare (sampleRate, engine.latencyFor (legion::kDetails - 1));

    harmBuf.setSize (2, samplesPerBlock, false, false, true);
    dryBuf .setSize (2, samplesPerBlock, false, false, true);

    for (auto* g : { &dryGain, &wetGain, &outGain }) g->reset (sampleRate, 0.02);

    setLatencySamples (engine.latencySamples());
}

// ---------------------------------------------------------------------------
void LegionProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int n = buffer.getNumSamples();
    const int numIn  = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();

    for (int ch = numIn; ch < numOut; ++ch) buffer.clear (ch, 0, n);
    if (n == 0) return;
    if (alone) take.fill (buffer);

    if (harmBuf.getNumSamples() < n) { harmBuf.setSize (2, n, false, false, true);
                                       dryBuf .setSize (2, n, false, false, true); }

    // ---- gather the controls ----------------------------------------------
    params.humanize   = pHumanize->load() * 0.01f;
    params.singers    = pSingers->load() * 0.01f;
    params.sibilants  = pSibilants->load() * 0.01f;
    params.noiseStays = pNoise->load() * 0.01f;
    for (int v = 0; v < legion::kVoices; ++v)
    {
        auto& vp = params.v[v];
        vp.on        = pVoiceOn[v]->load() > 0.5f;
        vp.silent    = vp.on && ! audible (v);
        vp.semitones = pVoice[v][0]->load();
        vp.cents     = pVoice[v][1]->load();
        vp.formant   = pVoice[v][2]->load();
        vp.follow    = pVoice[v][3]->load() * 0.01f;
        vp.gainDb    = pVoice[v][4]->load();
        vp.pan       = pVoice[v][5]->load() * 0.01f;
        vp.delayMs   = pVoice[v][6]->load();
    }

    // ---- the engine --------------------------------------------------------
    const float* inL = buffer.getReadPointer (0);
    const float* inR = buffer.getReadPointer (numIn > 1 ? 1 : 0);

    engine.process (params, inL, inR, n,
                    harmBuf.getWritePointer (0), harmBuf.getWritePointer (1),
                    dryBuf .getWritePointer (0), dryBuf .getWritePointer (1));

    // ---- the LEVELLER --------------------------------------------------------
    /*  Listens to the input as it arrives (inL/inR are still untouched: the
        engine wrote to its own buses) and turns down/up the DELAYED buses, so
        it looks ahead by exactly the latency Legion already has. Before the
        rack, like a channel strip: the harmony's pedals get a levelled voice.
        Both buses get the same gain, so singer and choir stay in proportion. */
    levParams.on      = pLevOn->load() > 0.5f;
    levParams.topDb   = pLevTop->load();
    levParams.ratio   = pLevRatio->load();
    levParams.liftDb  = pLevLift->load();
    levParams.floorDb = pLevFloor->load();
    levParams.speed   = pLevSpeed->load() * 0.01f;
    {
        float* bufs[4] = { dryBuf.getWritePointer (0), dryBuf.getWritePointer (1),
                           harmBuf.getWritePointer (0), harmBuf.getWritePointer (1) };
        leveller.process (levParams, inL, inR, n, engine.activeLatency(), bufs, 4);
    }

    // ---- BWFX --------------------------------------------------------------
    double bpm = 0.0, ppq = -1.0;
    bool playing = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            bpm = pos->getBpm().orFallback (0.0);
            ppq = pos->getPpqPosition().orFallback (-1.0);
            playing = pos->getIsPlaying();
        }
    bwfxRack.setTransport (bpm, ppq, playing);
    bwfx_juce::pushMacros (bwfxRack, apvts);

    const bool rackOnHarmony = pRackPos->load() < 0.5f;
    if (rackOnHarmony)
        bwfxRack.process (harmBuf.getWritePointer (0), harmBuf.getWritePointer (1), n);

    // ---- the mix -----------------------------------------------------------
    /*  Equal power, so the loudness does not dip in the middle of the knob's
        travel. MIX 0 is the singer alone and bit-identical to the input up
        to the output trim (the dry path is a delay line and nothing else);
        MIX 100 is the choir alone. */
    /*  With EVERY voice off there is no choir to mix against, so MIX steps
        aside: the singer passes at unity and the harmony bus is multiplied by
        exactly zero. Without this, MIX 50 turned a plain vocal down 3 dB. */
    bool anyVoice = false;
    for (int v = 0; v < legion::kVoices; ++v) anyVoice = anyVoice || params.v[v].on;

    const float m = juce::jlimit (0.0f, 1.0f, pMix->load() * 0.01f);
    //  a solo is the voice by itself, so the lead goes too
    dryGain.setTargetValue (anySolo() ? 0.0f : anyVoice ? std::cos (m * 0.5f * juce::MathConstants<float>::pi) : 1.0f);
    wetGain.setTargetValue (anyVoice ? std::sin (m * 0.5f * juce::MathConstants<float>::pi) : 0.0f);
    outGain.setTargetValue (juce::Decibels::decibelsToGain (pOutput->load(), -24.0f));

    float* outL = buffer.getWritePointer (0);
    float* outR = buffer.getWritePointer (numOut > 1 ? 1 : 0);
    const float* hL = harmBuf.getReadPointer (0);
    const float* hR = harmBuf.getReadPointer (1);
    const float* dL = dryBuf .getReadPointer (0);
    const float* dR = dryBuf .getReadPointer (1);

    if (numOut > 1)
    {
        for (int i = 0; i < n; ++i)
        {
            const float d = dryGain.getNextValue(), w = wetGain.getNextValue(), o = outGain.getNextValue();
            outL[i] = (dL[i] * d + hL[i] * w) * o;
            outR[i] = (dR[i] * d + hR[i] * w) * o;
        }
    }
    else
    {
        for (int i = 0; i < n; ++i)
        {
            const float d = dryGain.getNextValue(), w = wetGain.getNextValue(), o = outGain.getNextValue();
            outL[i] = (dL[i] * d + 0.5f * (hL[i] + hR[i]) * w) * o;
        }
    }

    if (! rackOnHarmony)
    {
        if (numOut > 1)
        {
            bwfxRack.process (outL, outR, n);
        }
        else
        {
            //  the rack is a stereo processor and must never be handed the
            //  same pointer twice; dryBuf has been consumed by now, so its
            //  right channel is the scratch side
            float* scratch = dryBuf.getWritePointer (1);
            std::memcpy (scratch, outL, sizeof (float) * (size_t) n);
            bwfxRack.process (outL, scratch, n);
        }
    }
}

// ---------------------------------------------------------------------------
void LegionProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    //  the rack rides inside the host's own state as ONE opaque string, the
    //  BWFX contract: unknown keys are ignored, missing modules get defaults,
    //  so a rack from a newer build round-trips through an older one
    state.setProperty ("bwfx", juce::String (bwfxRack.toJson()), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, dest);
}

void LegionProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        auto tree = juce::ValueTree::fromXml (*xml);
        if (! tree.isValid()) return;

        const juce::String blob = tree.getProperty ("bwfx", juce::String()).toString();
        apvts.replaceState (tree);
        bwfxRack.fromJson (blob.toStdString());      // "" = the default empty rack

        engine.setDetail ((int) pDetail->load());
        latencyDirty.store (true);
    }
}

juce::AudioProcessorEditor* LegionProcessor::createEditor()
{
    return new LegionEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new LegionProcessor();
}
