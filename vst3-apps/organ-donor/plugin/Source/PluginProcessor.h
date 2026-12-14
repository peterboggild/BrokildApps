#pragma once

#include <JuceHeader.h>
#include "Engine.h"
#include "Presets.h"
#include "bwfx.h"
#include "../../../shared/MidiLearn.h"

/*  The processor owns the instrument; the page is a view onto it.

    Everything the host can automate comes from the ONE parameter table in Engine.h (Fable's PIPES table spliced in),
    walked by a macro in the places that cannot disagree: the APVTS layout, the per-block read, and the list the page
    is told about. What lives here and nowhere else: the BWFX rack blob, the patch files, the parameter echo.          */
class OrganDonorAudioProcessor : public juce::AudioProcessor,
                                 private juce::Timer
{
public:
    OrganDonorAudioProcessor();
    ~OrganDonorAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    const juce::String getName() const override  { return JucePlugin_Name; }
    bool acceptsMidi() const override            { return true; }
    bool producesMidi() const override           { return false; }
    bool isMidiEffect() const override           { return false; }
    double getTailLengthSeconds() const override { return 8.0; }

    int getNumPrograms() override                { return od::numFactory(); }
    int getCurrentProgram() override             { return currentProgram; }
    void setCurrentProgram (int i) override;
    const juce::String getProgramName (int i) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;

    //==========================================================================
    void handleUiMessage (const juce::var& payload);
    void timerCallback() override;
    void setParamById (const juce::String& id, float value, bool fromUi);

    od::Engine engine;
    juce::AudioProcessorValueTreeState apvts;
    bwfx::Rack bwfxRack;

    std::atomic<bool> uiHasState { false };
    std::function<void (const juce::String&, const juce::var&)> emitToUi;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    void emitInitialState();
    void emitBwfx();
    void emitScope();
    void emitParamEcho();
    void notice (const juce::String& msg);
    void applyFactory (int i);

    juce::File presetFolderOrDefault();
    void presetScan();
    void presetSave (const juce::String& name, int slot);
    void presetLoad (const juce::String& path);
    void presetDelete (int slot);
    juce::String patchJson (const juce::String& name);
    void applyPatchJson (const juce::String& json, const juce::String& name);

    juce::StringArray ids;
    std::vector<std::atomic<float>*> raw;
    std::vector<float> lastSent;

    juce::String patchName { "888 TRIO" };
    int   patchSlot = -1;
    int   currentProgram = 0;
    int   tickCount = 0;
    std::atomic<bool> wantPanic { false };

    //  notes played on the panel's own keyboard, handed to the audio thread
    juce::MidiMessageCollector uiMidi;
    bool  uiMidiReady = false;

    MidiLearn midiLearn;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OrganDonorAudioProcessor)
};
