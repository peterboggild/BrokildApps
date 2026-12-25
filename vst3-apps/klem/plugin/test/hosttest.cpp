// KLEM host harness: the real wrapper with no DAW: parameters and buses, late as it says and otherwise the input when it is
// bypassed, the presets (each near its level on a drum loop and on a sung tone), MATCH LEVEL, the state, mono, odd blocks.
#include <JuceHeader.h>
#include "../src/PluginProcessor.h"

static int failures = 0, checks = 0;
#define CHECK(cond, ...) do { ++checks; if (!(cond)) { ++failures; std::printf ("  FAIL @%d: ", __LINE__); std::printf (__VA_ARGS__); std::printf ("\n"); } } while (0)

using P = KlemProcessor;
using Buf = juce::AudioBuffer<float>;
constexpr double kFs = 48000;

static std::unique_ptr<P> make (int chans = 2, int block = 512)
{
    auto p = std::make_unique<P>(); P::BusesLayout l; const auto set = chans == 1 ? juce::AudioChannelSet::mono() : juce::AudioChannelSet::stereo();
    l.inputBuses.add (set); l.outputBuses.add (set); CHECK (p->setBusesLayout (l), "layout %d refused", chans);
    p->setRateAndBufferSizeDetails (kFs, block); p->prepareToPlay (kFs, block); return p;
}
static Buf run (P& p, const Buf& in, int block = 512)
{
    const int ch = p.getMainBusNumInputChannels(), n = in.getNumSamples(); Buf out (ch, n); juce::MidiBuffer midi;
    for (int c = 0; c < ch; ++c) out.copyFrom (c, 0, in, c, 0, n);
    for (int at = 0; at < n; at += block) { Buf b (out.getArrayOfWritePointers(), ch, at, juce::jmin (block, n - at)); p.processBlock (b, midi); }
    return out;
}
static float rmsDb (const Buf& b, int from) { return juce::Decibels::gainToDecibels (b.getRMSLevel (0, from, b.getNumSamples() - from)); }
//  a beat (noise bursts and a falling thump), its peaks at -12 dBFS; or a tone with a slow swell, the same
static Buf beat (int n)
{
    Buf b (2, n); juce::Random r (3); double ph = 0;
    for (int i = 0; i < n; ++i)
    {
        const double t = (i % 24000) / kFs, u = ((i + 12000) % 24000) / kFs; ph += juce::MathConstants<double>::twoPi * (50 + 90 * std::exp (-t * 40)) / kFs;
        const float x = 0.25f * (float) (0.9 * std::sin (ph) * std::exp (-t * 9) + 0.8 * (r.nextDouble() * 2 - 1) * std::exp (-u * 16)); b.setSample (0, i, x); b.setSample (1, i, x * 0.9f);
    }
    return b;
}
static Buf sung (int n) { Buf b (2, n); for (int i = 0; i < n; ++i) { const double t = i / kFs, x = 0.12 * (0.55 + 0.45 * std::sin (t * 2.6)) * (std::sin (1382 * t) + 0.6 * std::sin (2764 * t) + 0.3 * std::sin (4146 * t)); b.setSample (0, i, (float) x); b.setSample (1, i, (float) x); } return b; }

int main()
{
    std::setvbuf (stdout, nullptr, _IONBF, 0);
    juce::ScopedJuceInitialiser_GUI init;
    std::printf ("KLEM host harness (build %s)\n", KL_BUILD_ID);
    const int n = 48000 * 6; const auto drums = beat (n), voice = sung (n);
    {
        auto p = make(); CHECK (p->getParameters().size() == 12, "%d parameters", p->getParameters().size()); CHECK (p->getLatencySamples() == 4, "latency %d", p->getLatencySamples());
        p->setParam ("bypass", 1); p->setParam ("input", 20); const auto o = run (*p, drums); bool same = true; for (int i = 4; i < n; ++i) same &= o.getSample (0, i) == drums.getSample (0, i - 4); CHECK (same, "bypassed, it changed the sound");
    }
    {   // every preset: does something, near the level it got, nothing wild
        for (const auto& q : P::presets())
        {
            float off[2] {}; float down = 0, peak = 0; int i = 0;
            for (const auto* s : { &drums, &voice }) { auto p = make(); p->loadPreset (q); p->meters(); const auto o = run (*p, *s); down = juce::jmax (down, p->meters().down); peak = juce::jmax (peak, o.getMagnitude (0, n)); off[i++] = rmsDb (o, n / 3) - rmsDb (*s, n / 3); }
            std::printf ("  %-20s drums %+5.1f dB  voice %+5.1f dB  most down %4.1f dB  peak %.2f\n", q.name, off[0], off[1], down, peak);
            CHECK (std::abs (off[0]) < 9 && std::abs (off[1]) < 6, "%s: far from its level", q.name); CHECK (q.ratio == 0 ? down < 0.01f : down > 1.5f && down < 32, "%s: %.1f dB down", q.name, down); CHECK (peak < 1.4f, "%s: peak %.2f", q.name, peak);
        }
    }
    {   // MATCH LEVEL
        auto p = make(); p->loadPreset (P::presets()[5]); p->setParam ("output", 0); run (*p, drums); const auto said = p->matchLevel(); std::printf ("  %s\n", said.toRawUTF8());
        const auto o = run (*p, drums); CHECK (said.startsWith ("OUTPUT"), "said %s", said.toRawUTF8());
        run (*p, drums); p->matchLevel(); juce::ignoreUnused (o); const float a = p->value ("output"); run (*p, drums); p->matchLevel(); CHECK (std::abs (p->value ("output") - a) < 0.3f, "MATCH LEVEL does not settle: %.1f then %.1f", a, p->value ("output"));
        auto q = make(); CHECK (q->matchLevel().startsWith ("Play"), "matched with nothing heard");
    }
    {   // the state
        auto p = make(); p->loadPreset (P::presets()[6]); juce::MemoryBlock m; p->getStateInformation (m); auto q = make(); q->setStateInformation (m.getData(), (int) m.getSize());
        for (auto* a : p->getParameters()) for (auto* b : q->getParameters()) if (a->getName (99) == b->getName (99)) CHECK (std::abs (a->getValue() - b->getValue()) < 1.0e-5f, "%s was not kept", a->getName (99).toRawUTF8());
        const auto x = run (*p, drums), y = run (*q, drums, 77); float d = 0; for (int i = 48000; i < n; ++i) d = juce::jmax (d, std::abs (x.getSample (0, i) - y.getSample (0, i))); CHECK (d < 1.0e-4f, "not the same sound after loading: %g", d);
    }
    { auto p = make (1); p->loadPreset (P::presets()[0]); Buf m (1, n); m.copyFrom (0, 0, voice, 0, 0, n); const auto o = run (*p, m); CHECK (rmsDb (o, n / 2) > -60, "mono is silent"); }
    { auto p = make(); p->loadPreset (P::presets()[6]); const double t0 = juce::Time::getMillisecondCounterHiRes(); run (*p, drums); std::printf ("  %.2f %% of one core\n", (juce::Time::getMillisecondCounterHiRes() - t0) / (n / 48.0) * 100); }
    if (failures) std::printf ("%d of %d checks FAILED\n", failures, checks); else std::printf ("ALL CLEAR (%d checks)\n", checks);
    return failures ? 1 : 0;
}
