#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace dsp = tidespor::dsp;
namespace { const char* const kIds[] = { "input", "output", "attack", "release", "ratio", "colour", "lowcut", "lift", "british", "link", "mix", "bypass" }; }

juce::AudioProcessorValueTreeState::ParameterLayout KlemProcessor::layout()
{
    using F = juce::AudioParameterFloat;
    using A = juce::AudioParameterFloatAttributes;
    using R = juce::NormalisableRange<float>;
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    auto pid = [] (const char* id) { return juce::ParameterID (id, 1); };
    auto text = [] (auto f) { return A().withStringFromValueFunction ([f] (float v, int) { return juce::String (f (v)); }); };
    auto db = text ([] (float v) { return (v > 0.04f ? "+" : "") + juce::String (std::abs (v) < 0.05f ? 0.0f : v, 1) + " dB"; });
    l.add (std::make_unique<F> (pid ("input"), "Input", R (-12, 36, 0.1f), 0.0f, db));
    l.add (std::make_unique<F> (pid ("output"), "Output", R (-36, 24, 0.1f), 0.0f, db));
    R at (0.05f, 30.0f); at.setSkewForCentre (2.0f);
    l.add (std::make_unique<F> (pid ("attack"), "Attack", at, 5.0f, text ([] (float v) { return juce::String (v, v < 1 ? 2 : 1) + " ms"; })));
    R re (0.05f, 3.5f); re.setSkewForCentre (0.4f);
    l.add (std::make_unique<F> (pid ("release"), "Release", re, 0.3f, text ([] (float v) { return v < 0.9995f ? juce::String (juce::roundToInt (v * 1000)) + " ms" : juce::String (v, 2) + " s"; })));
    l.add (std::make_unique<juce::AudioParameterChoice> (pid ("ratio"), "Ratio", juce::StringArray { "1:1", "2:1", "3:1", "4:1", "6:1", "10:1 Opto", "20:1", "Nuke" }, 3));
    l.add (std::make_unique<juce::AudioParameterChoice> (pid ("colour"), "Colour", juce::StringArray { "Clean", "2nd harmonic", "3rd harmonic" }, 0));
    l.add (std::make_unique<juce::AudioParameterBool> (pid ("lowcut"), "Detector low cut", true));
    l.add (std::make_unique<juce::AudioParameterBool> (pid ("lift"), "Detector 6 kHz lift", false));
    l.add (std::make_unique<juce::AudioParameterBool> (pid ("british"), "British mode", false));
    l.add (std::make_unique<juce::AudioParameterBool> (pid ("link"), "Stereo link", true));
    l.add (std::make_unique<F> (pid ("mix"), "Mix", R (0, 1), 1.0f, text ([] (float v) { return juce::String (juce::roundToInt (v * 100)) + " %"; })));
    l.add (std::make_unique<juce::AudioParameterBool> (pid ("bypass"), "Bypass", false));
    return l;
}

KlemProcessor::KlemProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "KLEM", layout())
{
    for (int i = 0; i < NUM; ++i) raw[i] = apvts.getRawParameterValue (kIds[i]);
    setLatencySamples (dsp::Klem::latencySamples());
}

bool KlemProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet();
    return in == l.getMainOutputChannelSet() && (in == juce::AudioChannelSet::stereo() || in == juce::AudioChannelSet::mono());
}

dsp::KlemParams KlemProcessor::params() const
{
    auto v = [this] (int i) { return (double) raw[i]->load(); };
    dsp::KlemParams p;
    p.on = v (BYPASS) < 0.5; p.input = v (INPUT); p.output = v (OUTPUT); p.attack = v (ATTACK); p.release = v (RELEASE);
    p.ratio = (dsp::KlemRatio) juce::roundToInt (v (RATIO)); p.colour = (dsp::KlemColour) juce::roundToInt (v (COLOUR));
    p.lowCut = v (LOWCUT) > 0.5; p.lift = v (LIFT) > 0.5; p.british = v (BRITISH) > 0.5; p.link = v (LINK) > 0.5; p.mix = v (MIX);
    return p;
}

void KlemProcessor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate);
    setLatencySamples (dsp::Klem::latencySamples());
    {   // BS.1770's two filters, for any sample rate
        const double pi = 3.14159265358979, k = std::tan (pi * 1681.9744509555 / sampleRate), vh = std::pow (10.0, 3.999843853973 / 20), vb = std::pow (vh, 0.4996667741545), q = 0.7071752369554, a0 = 1 + k / q + k * k;
        shelf[0] = (vh + vb * k / q + k * k) / a0; shelf[1] = 2 * (k * k - vh) / a0; shelf[2] = (vh - vb * k / q + k * k) / a0; shelf[3] = 2 * (k * k - 1) / a0; shelf[4] = (1 - k / q + k * k) / a0;
        const double k2 = std::tan (pi * 38.13547087602 / sampleRate), q2 = 0.5003270373238, b0 = 1 + k2 / q2 + k2 * k2;
        high[0] = 1; high[1] = -2; high[2] = 1; high[3] = 2 * (k2 * k2 - 1) / b0; high[4] = (1 - k2 / q2 + k2 * k2) / b0;
    }
    for (auto* l : { &loudIn, &loudOut }) { for (auto& c : l->z) for (double& x : c) x = 0; l->mean = 0; }
    heard = 0; inPeak = outPeak = mostDown = 0.0f;
}

double KlemProcessor::weigh (Loud& l, const juce::AudioBuffer<float>& b, int n) const
{
    double sum = 0;
    for (int c = 0; c < juce::jmin (2, b.getNumChannels()); ++c)
    {
        const float* x = b.getReadPointer (c); double* z = l.z[c];
        for (int i = 0; i < n; ++i)
        {
            const double a = shelf[0] * x[i] + z[0]; z[0] = shelf[1] * x[i] - shelf[3] * a + z[1]; z[1] = shelf[2] * x[i] - shelf[4] * a;
            const double y = high[0] * a + z[2]; z[2] = high[1] * a - high[3] * y + z[3]; z[3] = high[2] * a - high[4] * y;
            sum += y * y;
        }
    }
    return sum / n;
}

void KlemProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples(), ch = juce::jmin (2, getMainBusNumInputChannels(), buffer.getNumChannels());
    if (n < 1 || ch < 1) return;
    auto most = [] (std::atomic<float>& a, float v) { float o = a.load(); while (v > o && ! a.compare_exchange_weak (o, v)) {} };
    most (inPeak, buffer.getMagnitude (0, n));
    const double in = weigh (loudIn, buffer, n);
    const auto p = params();
    //  in short stretches, so that the meter sees the most of each
    for (int at = 0; at < n; at += 64) { float* io[2] = { buffer.getWritePointer (0) + at, buffer.getWritePointer (ch - 1) + at }; engine.process (p, io, ch, juce::jmin (64, n - at)); most (mostDown, (float) engine.reductionDb()); }
    most (outPeak, buffer.getMagnitude (0, n));
    const double out = weigh (loudOut, buffer, n);
    if (in > 1.0e-7 && p.on)
    {
        const double secs = n / getSampleRate(), k = 1 - std::exp (-secs / juce::jlimit (0.05, 3.0, heard.load()));        // the first seconds count alike
        loudIn.mean = loudIn.mean + k * (in - loudIn.mean); loudOut.mean = loudOut.mean + k * (out - loudOut.mean); heard = heard + secs;
    }
}

KlemProcessor::Meters KlemProcessor::meters()
{
    auto db = [] (float x) { return juce::Decibels::gainToDecibels (x, -100.0f); };
    return { db (inPeak.exchange (0)), db (outPeak.exchange (0)), mostDown.exchange (0) };
}

void KlemProcessor::setParam (const char* id, float v)
{
    auto* p = apvts.getParameter (id);
    p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (v)); p->endChangeGesture();
}

const std::vector<KlemProcessor::Preset>& KlemProcessor::presets()
{
    using namespace dsp;
    static const std::vector<Preset> list {
        //  name, hint, input, attack ms, release s, ratio, colour, low cut, 6k lift, british, link, mix, how much louder than reckoned it came out (measured on a beat or a voice: klhost)
        { "Vocal, steady",        "a few dB on the loud words, nothing to hear",                    2, 5, 0.25f, Klem3, KlemClean, true, false, false, true, 1, 1.5f },
        { "Vocal, up front",      "held hard, with a little warmth; the esses held too",           16, 2, 0.15f, Klem6, KlemSecond, true, true, false, true, 1, 3.6f },
        { "Snare snap",           "the hit gets through, the ring comes up",                       12, 12, 0.12f, Klem6, KlemClean, true, false, false, true, 1, 9.5f },
        { "Snare, thick",         "quick, and the third harmonic fills it out",                    16, 1.5f, 0.1f, Klem4, KlemThird, true, false, false, true, 1, 7 },
        { "Kick, tight",          "a click in front, the boom held back",                          12, 10, 0.1f, Klem4, KlemSecond, false, false, false, true, 1, 6.5f },
        { "Room mics, Nuke",      "the room breathes between the hits",                            24, 0.3f, 0.2f, KlemNuke, KlemSecond, true, false, false, true, 1, 10 },
        { "Room mics, British",   "all the buttons in: pumping and dirty, mixed in under the room", 16, 0.6f, 0.12f, Klem20, KlemThird, true, false, true, true, 0.6f, 7 },
        { "Drum bus, glue",       "slow in, quick out, a dB or three",                              6, 25, 0.12f, Klem2, KlemClean, true, false, false, true, 1, 4 },
        { "Bass, even",           "the opto way: every note as loud as the next",                  14, 10, 0.4f, KlemOpto, KlemSecond, false, false, false, true, 1, 4.5f },
        { "Bass, growl",          "the third harmonic, for small speakers",                        20, 4, 0.2f, Klem6, KlemThird, false, false, false, true, 0.8f, 2 },
        { "Acoustic guitar",      "soft, low strings do not pull it down",                          8, 8, 0.4f, Klem3, KlemClean, true, false, false, true, 1, 2.5f },
        { "Electric guitar",      "sustain, thicker the harder it plays",                          16, 5, 0.3f, KlemOpto, KlemThird, true, false, false, true, 1, 2.5f },
        { "Only the colour",      "no compression: the second harmonic alone, INPUT drives it",    10, 5, 0.3f, Klem1, KlemSecond, true, false, false, true, 1, 0 },
    };
    return list;
}

void KlemProcessor::loadPreset (const Preset& p)
{
    //  a sound whose peaks lie at -12 dBFS
    const double out = juce::jlimit (-36.0, 24.0, tidespor::dsp::klem::down ((dsp::KlemRatio) p.ratio, p.british, -12.0 + p.input) - p.input - p.over);
    setParam ("input", p.input); setParam ("output", (float) (std::round (out * 10) / 10)); setParam ("attack", p.attack); setParam ("release", p.release);
    setParam ("ratio", (float) p.ratio); setParam ("colour", (float) p.colour); setParam ("lowcut", p.lowcut); setParam ("lift", p.lift); setParam ("british", p.british); setParam ("link", p.link); setParam ("mix", p.mix);
    setParam ("bypass", 0);
    heard = 0;
}

juce::String KlemProcessor::matchLevel()
{
    if (heard.load() < 1.0 || loudOut.mean.load() < 1.0e-9) return "Play a few seconds first: it is measured from what comes through";
    const double off = 10 * std::log10 (loudIn.mean.load() / loudOut.mean.load());
    const float was = value ("output"), to = (float) (std::round (juce::jlimit (-36.0, 24.0, was + off) * 10) / 10);
    setParam ("output", to); heard = 0;
    return "OUTPUT " + juce::String (to, 1) + " dB: as loud as what goes in";
}

void KlemProcessor::getStateInformation (juce::MemoryBlock& out) { if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, out); }
void KlemProcessor::setStateInformation (const void* data, int size)
{
    const auto xml = getXmlFromBinary (data, size);
    if (xml != nullptr && xml->hasTagName (apvts.state.getType())) apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* KlemProcessor::createEditor() { return new KlemEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new KlemProcessor(); }
