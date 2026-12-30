#include "Take.h"

juce::String Take::open (const juce::File& f)
{
    std::unique_ptr<juce::AudioFormatReader> r (formats.createReaderFor (f));
    if (r == nullptr) return "Legion cannot read " + f.getFileName() + ". It opens WAV, AIFF, FLAC, OGG and MP3.";
    if (r->lengthInSamples <= 0) return f.getFileName() + " is empty.";
    if (r->lengthInSamples > (juce::int64) (r->sampleRate * 60.0 * 30.0)) return f.getFileName() + " is longer than half an hour.";

    juce::AudioBuffer<float> b (2, (int) r->lengthInSamples);
    r->read (&b, 0, b.getNumSamples(), 0, true, true);
    if (r->numChannels == 1) b.copyFrom (1, 0, b, 0, 0, b.getNumSamples());
    playing.store (false);
    file = f; sourceRate = r->sampleRate; source = std::move (b);
    const double was = rate; rate = 0.0; prepare (was > 0.0 ? was : sourceRate);
    pos.store (0);
    return {};
}

void Take::prepare (double deviceRate)
{
    if (deviceRate <= 0.0 || (deviceRate == rate && fitted.getNumSamples() > 0)) { if (deviceRate > 0.0) rate = deviceRate; return; }
    const double at = position();
    rate = deviceRate;
    if (! loaded()) return;

    juce::AudioBuffer<float> f;
    if (std::abs (rate - sourceRate) < 0.5) f = source;
    else
    {
        const double ratio = sourceRate / rate;
        f.setSize (2, (int) (source.getNumSamples() / ratio)); f.clear();
        //  the interpolator reads ahead: give it silence to read into
        juce::AudioBuffer<float> in (1, source.getNumSamples() + 512);
        for (int ch = 0; ch < 2; ++ch)
        {
            in.clear(); in.copyFrom (0, 0, source, ch, 0, source.getNumSamples());
            juce::WindowedSincInterpolator w;
            w.process (ratio, in.getReadPointer (0), f.getWritePointer (ch), f.getNumSamples());
        }
    }
    const juce::SpinLock::ScopedLockType l (lock);
    std::swap (fitted, f);
    length.store (fitted.getNumSamples()); pos.store ((int) (at * fitted.getNumSamples()));
}

void Take::fill (juce::AudioBuffer<float>& b)
{
    const juce::SpinLock::ScopedTryLockType l (lock);
    if (! l.isLocked() || fitted.getNumSamples() == 0) return;
    b.clear();                                        // with a take open, the microphone is out
    if (! playing.load()) return;
    int p = pos.load(); const int n = fitted.getNumSamples(), m = b.getNumSamples();
    for (int i = 0; i < m; )
    {
        if (p >= n) p = 0;                            // round again
        const int k = juce::jmin (m - i, n - p);
        for (int ch = 0; ch < b.getNumChannels(); ++ch) b.copyFrom (ch, i, fitted, juce::jmin (ch, 1), p, k);
        i += k; p += k;
    }
    pos.store (p);
}
