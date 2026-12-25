#pragma once

// KLEM - the compressor's plug-in wrapper. The sound is engine/ (copied from Spor). Always 4 samples late, switched off too.

#include <JuceHeader.h>
#include "tidespor/dsp/klem.h"
#include <atomic>

class KlemProcessor  : public juce::AudioProcessor
{
public:
    KlemProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    juce::AudioProcessorParameter* getBypassParameter() const override { return apvts.getParameter ("bypass"); }

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;

    //  the settings to start from. OUTPUT is worked out from the others, so a sound of usual level comes out as loud as it went in
    struct Preset { const char* name; const char* hint; float input, attack, release; int ratio, colour; bool lowcut, lift, british, link; float mix, over; };
    static const std::vector<Preset>& presets();
    void loadPreset (const Preset&);
    //  OUTPUT so that what came out over the last seconds would have been as loud as what went in. What to tell the player
    juce::String matchLevel();

    struct Meters { float in = -100, out = -100, down = 0; };      // peaks, dB
    Meters meters();                                                // the most since it was last asked
    tidespor::dsp::KlemParams params() const;

    void setParam (const char* id, float value);
    float value (const char* id) const { return apvts.getRawParameterValue (id)->load(); }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();

    tidespor::dsp::Klem engine;
    enum { INPUT, OUTPUT, ATTACK, RELEASE, RATIO, COLOUR, LOWCUT, LIFT, BRITISH, LINK, MIX, BYPASS, NUM };
    std::atomic<float>* raw[NUM] {};
    std::atomic<float> inPeak { 0 }, outPeak { 0 }, mostDown { 0 };

    //  how loud, in and out: the BS.1770 weighting, faded over 3 s, silence left out
    struct Loud { double z[2][4] {}; std::atomic<double> mean { 0 }; };
    Loud loudIn, loudOut;
    std::atomic<double> heard { 0 };
    double shelf[5] {}, high[5] {};
    double weigh (Loud&, const juce::AudioBuffer<float>&, int n) const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KlemProcessor)
};
