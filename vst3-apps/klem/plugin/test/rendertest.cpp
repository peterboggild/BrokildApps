// KLEM listening files: a stretch of a WAV through a preset, as loud as it went in (BS.1770), beside the untouched stretch.
//   klrender <in.wav> <start s> <seconds> <out folder> <name> <preset number, from 1> [more preset numbers]
#include <JuceHeader.h>
#include "../src/PluginProcessor.h"

static bool save (const juce::File& f, const juce::AudioBuffer<float>& b, double fs)
{
    f.deleteFile(); std::unique_ptr<juce::OutputStream> s (f.createOutputStream()); if (s == nullptr) return false;
    std::unique_ptr<juce::AudioFormatWriter> w (juce::WavAudioFormat().createWriterFor (s.get(), fs, 2, 24, {}, 0)); if (w == nullptr) return false;
    s.release(); return w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
}
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init; if (argc < 7) { std::printf ("klrender <in.wav> <start> <seconds> <folder> <name> <preset> ...\n"); return 2; }
    juce::AudioFormatManager fm; fm.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (juce::File (juce::String::fromUTF8 (argv[1]))));
    if (r == nullptr) { std::printf ("cannot read %s\n", argv[1]); return 1; }
    const double fs = r->sampleRate; const int n = (int) (std::atof (argv[3]) * fs); juce::AudioBuffer<float> in (2, n); in.clear(); r->read (&in, 0, n, (juce::int64) (std::atof (argv[2]) * fs), true, true);
    //  its loudest peak to -8 dBFS: the level a recorded track usually has
    if (const float pk = in.getMagnitude (0, n); pk > 1.0e-4f) in.applyGain (0.4f / pk);
    const juce::File dir (juce::String::fromUTF8 (argv[4])); dir.createDirectory(); const juce::String name = juce::String::fromUTF8 (argv[5]);
    juce::OwnedArray<juce::AudioBuffer<float>> outs; juce::StringArray names; float most = in.getMagnitude (0, n);
    outs.add (new juce::AudioBuffer<float> (in)); names.add ("0 as it was");
    for (int a = 6; a < argc; ++a)
    {
        const auto& q = KlemProcessor::presets()[(size_t) std::atoi (argv[a]) - 1]; KlemProcessor p; p.setRateAndBufferSizeDetails (fs, 512); juce::MidiBuffer m; auto* o = outs.add (new juce::AudioBuffer<float>()); float down = 0;
        for (int pass = 0; pass < 4; ++pass)
        {   // to a level that matches over the whole stretch
            p.prepareToPlay (fs, 512); const float was = pass ? p.value ("output") : 0; if (! pass) p.loadPreset (q); juce::ignoreUnused (was);
            *o = in; p.meters(); double sum = 0; int blocks = 0;
            for (int at = 0; at < n; at += 512) { juce::AudioBuffer<float> b (o->getArrayOfWritePointers(), 2, at, juce::jmin (512, n - at)); p.processBlock (b, m); const auto d = p.meters().down; sum += d; down = juce::jmax (down, d); ++blocks; }
            const double off = 10 * std::log10 (juce::jmax (1.0e-12, (double) in.getRMSLevel (0, 0, n) * in.getRMSLevel (0, 0, n))) - 10 * std::log10 (juce::jmax (1.0e-12, (double) o->getRMSLevel (0, 0, n) * o->getRMSLevel (0, 0, n)));
            if (pass < 3) { p.setParam ("output", p.value ("output") + (float) off); down = 0; } else std::printf ("  %-20s %-20s output %+5.1f dB, down %4.1f dB on average, %4.1f at most\n", name.toRawUTF8(), q.name, p.value ("output"), sum / blocks, down);
        }
        names.add (juce::String (a - 5) + " " + q.name); most = juce::jmax (most, o->getMagnitude (0, n));
    }
    for (int i = 0; i < outs.size(); ++i) { if (most > 0.98f) outs[i]->applyGain (0.98f / most); if (! save (dir.getChildFile (name + " - " + names[i] + ".wav"), *outs[i], fs)) return 1; }
    return 0;
}
