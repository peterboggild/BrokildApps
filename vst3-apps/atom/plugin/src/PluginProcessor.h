#pragma once

// ATOM - the wrapper: host parameters (generated from at_params.h),
// MIDI, the host tempo for the echo, state, factory presets as host programs,
// and user patches on disk in the house folder
// (Documents\Brokild patches\ATom).

#include <JuceHeader.h>

#include "../engine/at_engine.h"
#include "../engine/at_presets.h"

class ATomProcessor  : public juce::AudioProcessor
{
public:
    ATomProcessor();
    ~ATomProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }     // a floor tom, and the echo

    int getNumPrograms() override { return at::numPresets(); }
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override { return at::preset (index).name; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;

    at::Params currentParams() const;
    void applyParams (const at::Params&);            // message thread

    //  a hit from the panel; lands at the start of the next block. drum -1 is
    //  the TOM the panel has selected.
    void triggerFromUI (float velocity01, int artic = at::ART_TOM, int drum = -1)
    {
        uiArtic.store (juce::jlimit (0, at::NUM_ARTICS - 1, artic));
        uiDrum.store (juce::jlimit (-1, at::kNumDrums - 1, drum));
        uiHit.store (juce::jlimit (1, 127, juce::roundToInt (velocity01 * 127.0f)));
    }
    int   lastDrum() const    { return engine.lastDrum(); }

    int   hitCount() const    { return engine.hitCount(); }
    float meterPeak() const   { return engine.meterPeak(); }
    float meterGrDb() const   { return engine.meterGrDb(); }
    double hostBpm() const    { return bpm.load(); }

    //  user patches
    juce::File patchFolder() const;
    bool saveUserPatch (const juce::File&, const juce::String& name);
    bool loadUserPatch (const juce::File&);
    juce::String currentName() const { return presetName; }

    //  the SIMPLE / ADVANCED view (261217.3). The view hides controls, it never changes them. The REFERENCE is the
    //  sound as last loaded or saved (a preset, a patch, a project): in the SIMPLE view the panel counts the hidden
    //  controls that differ from it, and can put them back (with one undo).
    bool advancedView() const { return advanced; }
    void setAdvancedView (bool);                     // message thread; also the default for new instances
    static inline bool rememberView = true;          // the test harnesses turn it off: they must not change the user's default
    int  hiddenEdits() const;
    void resetHidden();
    bool canUndoReset() const { return undoValid; }
    void undoReset();

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();

    at::Engine engine;
    std::array<std::atomic<float>*, at::kNumParams> raw {};
    std::atomic<int> uiHit { 0 }, uiArtic { 0 }, uiDrum { -1 };
    std::atomic<double> bpm { 120.0 };
    int currentPreset = 0;
    juce::String presetName { "Init" };
    at::Params reference;
    at::Params beforeReset;
    bool undoValid = false;
    bool advanced = false;
    static juce::PropertiesFile& settings();
    juce::AudioBuffer<float> scratch;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ATomProcessor)
};
