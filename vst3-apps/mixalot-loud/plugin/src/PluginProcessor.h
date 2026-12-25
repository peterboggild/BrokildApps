#pragma once

// MIXALOT: LOUD - Spor's Finaliser as a plug-in, last on the master: Match EQ (a reference's colour), then a true-peak
// maximiser, each with a switch of its own. The sound is Spor's code (engine/), called as Spor calls it.
//
// THE REFERENCE is learned from the sidechain input while the song plays, or from an audio file (opened, or dropped on
// the panel; read on a thread of its own). THE SOURCE is what comes into the plug-in, learned while the song plays.
// Only the learned spectra (241 numbers each) and their loudness are kept, in the project; never the sound.
//
// Always as late as it says (about 7 ms; 85 more in linear phase), switched off and bypassed too.

#include <JuceHeader.h>
#include "finaliser.h"
#include <atomic>
#include <mutex>

class LoudProcessor  : public juce::AudioProcessor
{
public:
    LoudProcessor();
    ~LoudProcessor() override;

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

    //  ---- learning -----------------------------------------------------------------
    struct Spectrum
    {
        std::vector<float> db;                  // 241 values; empty: nothing learned
        double seconds = 0.0, loudness = -200.0;
        juce::String from;
        bool valid() const { return db.size() == (size_t) tidespor::dsp::kMatchPoints; }
    };
    enum Which { REF, SRC };
    Spectrum learned (Which) const;
    void setLearned (Which, Spectrum);           // an empty one: forgotten
    bool learning (Which) const;
    void startLearning (Which);                  // the reference: from the sidechain input
    //  what to tell the player; what was learned is kept when there was enough sound
    juce::String stopLearning (Which);
    double heardSeconds() const;                 // while learning
    //  the reference from an audio file, on a thread of its own; its end is told by fileReport()
    void learnFile (const juce::File&);
    bool readingFile() const { return reading.load(); }
    float fileProgress() const { return progress.load(); }
    juce::String fileReport() const;             // the last file's, "" while there is none
    bool sidechainHeard() const { return scPeak.load() > 1.0e-4f; }
    bool sidechainConnected() const;

    //  how much louder the reference is than the source, dB; false: one of them is not learned
    bool referenceLouder (double& db) const;
    //  the maximiser's presets (Match EQ stays as it is); Spor's Finaliser has the same (its ui/src/lib/factory-presets.ts)
    struct Preset { const char* name; const char* hint; float gain, ceiling; int character; float speed; };
    static const std::vector<Preset>& presets();
    void loadPreset (const Preset&);
    juce::String asLoudAsReference();            // sets GAIN; what to tell the player

    //  ---- what the panel shows --------------------------------------------------------
    struct Meters { float in = -100, out = -100, gr = 0, lufs = -100, lufsAll = -100; };
    Meters meters() const;
    std::vector<float> curve() const;            // the EQ curve in use, 241 values, or empty
    void restartLoudness();
    void setParam (const char* id, float value);
    float value (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    int latencyNow() const { return getLatencySamples(); }

    int revision() const { return rev.load(); }  // goes up when something learned has changed

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void values (double* v) const;               // in the Finaliser's order
    juce::var report() const;

    tidespor::render::FinaliserEffect fx;
    std::atomic<float>* raw[12] {};
    std::atomic<bool> learnRef { false }, learnSrc { false };
    std::atomic<float> inPeak { 0 }, outPeak { 0 }, scPeak { 0 };
    std::atomic<int> rev { 0 };

    mutable juce::CriticalSection lock;
    Spectrum spec[2];
    juce::String fileText;
    std::atomic<bool> reading { false };
    std::atomic<float> progress { 0 };
    class FileReader;
    std::unique_ptr<FileReader> reader;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LoudProcessor)
};
