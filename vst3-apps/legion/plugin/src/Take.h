#pragma once

// LEGION, the program on its own — a recorded vocal played through it. A plug-in
// gets its sound from the DAW; the standalone has only the microphone, and
// Legion is mostly used on takes that are already recorded. So: open a file,
// listen while turning the knobs, save the result.

#include <JuceHeader.h>

class Take
{
public:
    Take() { formats.registerBasicFormats(); }

    //  message thread. Empty string = fine, otherwise what went wrong
    juce::String open (const juce::File&);
    void prepare (double deviceRate);                 // message thread: fits the take to the device

    //  audio thread: replaces the input while there is a take
    void fill (juce::AudioBuffer<float>&);

    bool loaded() const { return source.getNumSamples() > 0; }
    juce::String name() const { return file.getFileNameWithoutExtension(); }
    juce::File   where() const { return file; }
    const juce::AudioBuffer<float>& original() const { return source; }
    double originalRate() const { return sourceRate; }

    void play (bool p) { playing.store (p); }
    bool isPlaying() const { return playing.load(); }
    double position() const { const int n = length.load(); return n > 0 ? (double) pos.load() / n : 0.0; }
    void seek (double p) { pos.store ((int) (juce::jlimit (0.0, 1.0, p) * length.load())); }
    double seconds() const { return sourceRate > 0 ? source.getNumSamples() / sourceRate : 0.0; }

private:
    juce::AudioFormatManager formats;
    juce::File file;
    juce::AudioBuffer<float> source, fitted;
    double sourceRate = 0.0, rate = 0.0;
    juce::SpinLock lock;                              // held only while buffers are swapped
    std::atomic<int> pos { 0 }, length { 0 };
    std::atomic<bool> playing { false };
};
