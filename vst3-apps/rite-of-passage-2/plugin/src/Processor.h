#pragma once

#include <JuceHeader.h>

#include "../engine/rite2.h"

// RITE OF PASSAGE 2 — the processor. No host parameters: the transition is driven by where the song is, and its
// settings live in the plugin's state (saved with the song).
class Rite2Processor : public juce::AudioProcessor, private juce::Timer
{
public:
    Rite2Processor();
    ~Rite2Processor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Rite of Passage 2"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    rite2::Engine engine;
    std::atomic<bool> hostLoopSeen { false };    // the host has told us of a loop at least once
    std::atomic<bool> hostPlaying { false };
    std::vector<float> monoR;                    // a mono host: the engine runs in stereo on a copy (made in prepare)

    juce::String stateXml() const;               // what is saved (also used by the tests)
    void applyXml (const juce::String&);

private:
    void timerCallback() override {}
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Rite2Processor)
};
