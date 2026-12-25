// MIXALOT: LOUD host harness: the real wrapper with no DAW: late as it says and otherwise bit for bit at its start
// settings, the ceiling held (an independent 8x reading), GAIN and the presets, the reference from the sidechain and from a
// file, the EQ curve towards it, linear phase and bypass keep their latency, the state comes back, mono works.
#include <JuceHeader.h>
#include "../src/PluginProcessor.h"

static int failures = 0, checks = 0;
#define CHECK(cond, ...) do { ++checks; if (!(cond)) { ++failures; std::printf ("  FAIL @%d: ", __LINE__); std::printf (__VA_ARGS__); std::printf ("\n"); } } while (0)

using P = LoudProcessor;
using Buf = juce::AudioBuffer<float>;
constexpr double kFs = 48000; constexpr int kN = 512;

static std::unique_ptr<P> make (int chans = 2, bool offline = false)
{
    auto p = std::make_unique<P>();
    P::BusesLayout l; const auto set = chans == 1 ? juce::AudioChannelSet::mono() : juce::AudioChannelSet::stereo();
    l.inputBuses.add (set); l.inputBuses.add (juce::AudioChannelSet::stereo()); l.outputBuses.add (set);
    CHECK (p->setBusesLayout (l), "layout %d refused", chans);
    p->setNonRealtime (offline); p->setRateAndBufferSizeDetails (kFs, kN); p->prepareToPlay (kFs, kN); return p;
}
//  noise: dark (the song) or bright (the reference)
static Buf noise (int n, bool bright, float gain, int seed = 3)
{
    Buf b (2, n); juce::Random r (seed); float z[2] {};
    for (int i = 0; i < n; ++i) for (int c = 0; c < 2; ++c) { const float w = r.nextFloat() * 2 - 1; z[c] += (bright ? 0.5f : 0.08f) * (w - z[c]); b.setSample (c, i, gain * z[c] * (bright ? 1.2f : 4.0f)); }
    return b;
}
static Buf run (P& p, const Buf& in, const Buf* side = nullptr)
{
    const int ch = p.getMainBusNumInputChannels(), n = in.getNumSamples(); Buf out (ch, n), b (ch + 2, kN); juce::MidiBuffer midi;
    for (int at = 0; at + kN <= n; at += kN)
    {
        for (int c = 0; c < ch; ++c) b.copyFrom (c, 0, in, c, at, kN);
        for (int c = 0; c < 2; ++c) { if (side) b.copyFrom (ch + c, 0, *side, c, at, kN); else b.clear (ch + c, 0, kN); }
        p.processBlock (b, midi);
        for (int c = 0; c < ch; ++c) out.copyFrom (c, at, b, c, 0, kN);
    }
    return out;
}
static double rmsDb (const Buf& b, int from, int c = 0) { return 20 * std::log10 (b.getRMSLevel (c, from, b.getNumSamples() - from - kN) + 1e-9); }
static double truePeakDb (const Buf& b)
{
    //  8x, a windowed sinc of 48 samples: nothing to do with the plug-in's own detector
    double pk = 0; const auto* x = b.getReadPointer (0);
    for (int i = 24; i < b.getNumSamples() - 24; ++i) { if (std::abs (x[i]) < 0.5f && std::abs (x[i + 1]) < 0.5f) continue; for (int k = 0; k < 8; ++k) { double y = 0; const double t = k / 8.0; for (int j = -23; j <= 24; ++j) { const double d = j - t, w = 0.5 + 0.5 * std::cos (3.14159265358979 * d / 24.5); y += x[i + j] * (std::abs (d) < 1e-9 ? 1.0 : std::sin (3.14159265358979 * d) / (3.14159265358979 * d)) * w; } pk = std::max (pk, std::abs (y)); } }
    return 20 * std::log10 (pk + 1e-9);
}
int main()
{
    std::setvbuf (stdout, nullptr, _IONBF, 0);
    juce::ScopedJuceInitialiser_GUI init;
    std::printf ("MIXALOT: LOUD host harness (build %s)\n", ML_BUILD_ID);
    const int n = kN * 400; const auto song = noise (n, false, 0.25f);
    {   // as it starts: late as it says, else the input
        auto p = make(); const int late = p->getLatencySamples(); CHECK (late > 200 && late < 600, "latency %d", late);
        const auto o = run (*p, song); bool same = true;
        for (int c = 0; c < 2; ++c) for (int i = late; i < n; ++i) same &= o.getSample (c, i) == song.getSample (c, i - late);
        CHECK (same, "changed the sound before anything was asked of it"); std::printf ("  late %d samples (%.1f ms), otherwise untouched\n", late, late / 48.0);
        p->setParam ("linear", 1); run (*p, song); CHECK (p->getLatencySamples() == late + 4096, "linear phase latency %d", p->getLatencySamples());
        p->setParam ("linear", 0); p->setParam ("bypass", 1); p->setParam ("gain", 12); const auto by = run (*p, song); same = true;
        CHECK (p->getLatencySamples() == late, "latency moved with bypass"); for (int i = n / 2; i < n; ++i) same &= by.getSample (0, i) == song.getSample (0, i - late);
        CHECK (same, "bypass is not the input");
    }
    {   // louder, under the ceiling
        for (int ch = 0; ch < 3; ++ch)
        {
            auto p = make(); p->setParam ("gain", 12); p->setParam ("char", (float) ch); const auto o = run (*p, noise (n, false, 0.7f));
            const double tp = truePeakDb (o); CHECK (tp < -0.42, "character %d: true peak %.2f over -0.5", ch, tp); CHECK (p->meters().gr < -2, "no reduction");
            std::printf ("  character %d at +12 dB: true peak %.2f dBTP, %.1f LUFS\n", ch, tp, p->meters().lufs);
        }
        auto p = make(); p->setParam ("gain", 6); const auto o = run (*p, noise (n, false, 0.05f)); CHECK (std::abs (rmsDb (o, n / 2) - rmsDb (noise (n, false, 0.05f), n / 2) - 6) < 0.2, "gain is not 6 dB");
        for (const auto& x : P::presets()) { p->loadPreset (x); CHECK (std::abs (p->value ("gain") - x.gain) < 0.01 && std::abs (p->value ("ceil") - x.ceiling) < 0.01 && juce::roundToInt (p->value ("char")) == x.character && std::abs (p->value ("speed") - x.speed) < 0.01, "preset %s", x.name); }
    }
    {   // learning: too little, the sidechain, the source, the curve, the state
        auto p = make(); const auto ref = noise (n, true, 0.3f, 5);
        p->startLearning (P::REF); run (*p, song); CHECK (p->stopLearning (P::REF).contains ("sidechain") && ! p->learned (P::REF).valid(), "a silent sidechain was learned");
        p->startLearning (P::SRC); run (*p, song); std::printf ("  %s\n", p->stopLearning (P::SRC).toRawUTF8());
        p->startLearning (P::REF); run (*p, song, &ref); std::printf ("  %s\n", p->stopLearning (P::REF).toRawUTF8());
        CHECK (p->learned (P::REF).valid() && p->learned (P::SRC).valid(), "not learned");
        p->setParam ("amount", 1); p->setParam ("boost", 12); p->setParam ("cut", 12); p->setParam ("maxon", 0);
        juce::Thread::sleep (300); run (*p, song); juce::Thread::sleep (100); const auto c = p->curve();
        CHECK (c.size() == 241 && c[200] > 5 && c[60] < -1, "the curve does not go towards a brighter song (%s)", c.size() == 241 ? (juce::String (c[60]) + " / " + juce::String (c[200])).toRawUTF8() : "none");
        double d = 0; CHECK (p->referenceLouder (d), "no loudness"); p->setParam ("maxon", 1); p->asLoudAsReference(); CHECK (std::abs (p->value ("gain") - juce::jlimit (0.0, 24.0, d)) < 0.11, "gain %.1f for %.1f", p->value ("gain"), d);
        const auto before = p->curve(); juce::MemoryBlock mb; p->getStateInformation (mb);
        auto q = make(); q->setStateInformation (mb.getData(), (int) mb.getSize()); run (*q, song); juce::Thread::sleep (300); run (*q, song);
        const auto after = q->curve(); double far = 1e9; if (after.size() == before.size() && ! after.empty()) { far = 0; for (size_t i = 0; i < after.size(); ++i) far = std::max (far, (double) std::abs (after[i] - before[i])); }
        CHECK (far < 0.05, "the state brought back another curve (%.3f dB off)", far); CHECK (q->learned (P::REF).from == p->learned (P::REF).from && std::abs (q->value ("gain") - p->value ("gain")) < 0.01, "state");
        std::printf ("  state: %d KB, the curve the same within %.3f dB\n", (int) mb.getSize() / 1024, far);
        // a file, and one that is not sound
        const auto f = juce::File::createTempFile (".wav");
        { juce::WavAudioFormat w; auto* s = new juce::FileOutputStream (f); std::unique_ptr<juce::AudioFormatWriter> wr (w.createWriterFor (s, 48000, 2, 24, {}, 0)); wr->writeFromAudioSampleBuffer (ref, 0, n); }
        auto wait = [&] { for (int i = 0; i < 400 && q->readingFile(); ++i) juce::Thread::sleep (25); };
        const auto side = q->learned (P::REF).db; q->learnFile (f); wait(); const auto file = q->learned (P::REF); double off = 0; for (int i = 48; i < 230; ++i) off = std::max (off, (double) std::abs ((side[(size_t) i] - side[120]) - (file.db[(size_t) i] - file.db[120])));
        CHECK (q->fileReport().startsWith ("Learned") && off < 1.5, "the file: %s, %.2f dB from the sidechain's", q->fileReport().toRawUTF8(), off); f.deleteFile();
        const auto bad = juce::File::createTempFile (".wav"); bad.replaceWithText ("not sound"); q->learnFile (bad); wait(); CHECK (q->fileReport().contains ("could not be read") && q->learned (P::REF).from == file.from, "a bad file: %s", q->fileReport().toRawUTF8()); bad.deleteFile();
        q->setLearned (P::REF, {}); juce::Thread::sleep (200); run (*q, song); CHECK (q->curve().empty(), "cleared, but still a curve");
        const char junk[] = "rubbish"; q->setStateInformation (junk, 7);
    }
    {   auto p = make (1); p->setParam ("gain", 6); Buf m (1, n); m.copyFrom (0, 0, song, 0, 0, n); const auto o = run (*p, m); CHECK (rmsDb (o, n / 2) - rmsDb (m, n / 2) > 4, "mono"); }
    {   auto p = make(); const auto loud = noise (n, false, 0.7f); p->setParam ("gain", 9); const double t0 = juce::Time::getMillisecondCounterHiRes(); run (*p, loud);
        std::printf ("  %.1f %% of one core\n", (juce::Time::getMillisecondCounterHiRes() - t0) / (n / 48.0) * 100); }
    if (failures) std::printf ("%d of %d checks FAILED\n", failures, checks); else std::printf ("ALL CLEAR (%d checks)\n", checks);
    return failures ? 1 : 0;
}
