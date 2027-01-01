#pragma once

#include <JuceHeader.h>
#pragma warning (push)
#pragma warning (disable : 4324 4458)      // the engine pads what it aligns
#include "Engine.h"
#pragma warning (pop)
#include "bwfx.h"
#include "../../../shared/MidiLearn.h"
#include "../../../shared/MutateTree.h"

/*  The processor owns the instrument; the page is a view onto it.

    Every parameter comes from the ONE table in Params.h.  51 of them (stage) are offered to the host, with SOUND, the
    rack's five macros and Bypass 58: Ableton Live shows nothing of a plug-in with more than 64.  The rest are saved, loaded and
    learnable by MIDI, but not automatable.  Curves, seeds and kept keys are the engine's own state.

    Two engines take turns.  A new sound is written into the one that is not heard; the audio thread fades the other out,
    changes over in silence and fades in, so nothing of the new sound is heard on the old one and neither thread waits.

    SOUND is the choice of the factory sound, for the host's automation.  The audio thread changes over by itself, in the
    block where the host moves it, so that a rendered file is the same every time: new notes play the new sound, and the
    old one rings out under it in the other engine.  The values of the new sound count until something else moves a
    parameter; the timer then writes them into the parameters.  The rack stays as it is.                             */
class PocketAudioProcessor : public juce::AudioProcessor,
                             private juce::Timer
{
public:
    PocketAudioProcessor();
    ~PocketAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    const juce::String getName() const override  { return JucePlugin_Name; }
    bool acceptsMidi() const override            { return true; }
    bool producesMidi() const override           { return false; }
    bool isMidiEffect() const override           { return false; }
    double getTailLengthSeconds() const override { return 20.0; }

    int getNumPrograms() override                { return 1; }
    int getCurrentProgram() override             { return 0; }
    void setCurrentProgram (int) override        {}
    const juce::String getProgramName (int) override { return "Pocket Dimension"; }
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
    void loadFactory (int index);
    bool saveUserSound (const juce::String& name);
    bool loadUserSound (const juce::String& fileName);
    bool deleteUserSound (const juce::String& fileName);
    juce::StringArray userSoundFiles();
    juce::String currentSoundName() const { return sound.name; }
    void uiClosed();                    // the editor is going: nothing it held may keep sounding

    //  Documents\Brokild patches\Pocket Dimension, unless a test points elsewhere (here, or POCKET_USER_DIR)
    juce::File patchFolder();
    juce::File patchFolderOverride;
    juce::PropertiesFile& settings();
    void keepSetting (const juce::String& name, const juce::var& value);

    //  the engine that holds the present sound; it may still be waiting for the audio thread to take it
    pd::Engine& engine() const { return *mine; }

    juce::AudioProcessorValueTreeState apvts;
    bwfx::Rack bwfxRack;
    MidiLearn midiLearn;
    MutateTree tree;                                // MUTATE: the kids of the present sound
    juce::StringArray ids;
    juce::StringArray learnIds;                     // the same, then the rack's five macros: all that MIDI can learn

    std::atomic<bool> uiHasState { false };
    std::function<void (const juce::String&, const juce::var&)> emitToUi;
    std::function<void (int)> onUiWidth;            // the settings window asks for another size
    std::atomic<float> bendRange { 12.f };          // semitones; belongs to the project

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    struct SoundInfo { juce::String kind { "factory" }, name, group, about, file, look; int index = 0; };      // look: the group it comes from

    pd::Engine& beginChange();          // the engine to write the new sound into
    void endChange();                   // it is complete: the audio thread may change over to it
    void takeValuesFrom (pd::Engine&);  // the parameters follow what the engine was given
    void giveValuesTo (pd::Engine&) const;
    void applyFactory (int index);
    void describeFactory (int index);

    void setUpTree();
    juce::String engineText();          // everything the present sound is, in the engine's own line
    juce::var  soundJson (const juce::String& name);
    void       applySoundJson (const juce::var&);
    void leave();                       // the sound now heard is written into its place among those heard
    void arrive();                      // and the new one gets a place of its own
    bool goTo (int place);

    //  SOUND: 0 no factory sound (one of your own), then the hundred
    void setSoundParam (int value);     // the panel chose: the parameter follows, and nothing is loaded for it
    const std::vector<pd::Engine::Ready>& readyHere();
    void changeSound (int index);       // audio thread
    void syncSound();                   // message thread: parameters, name and panel follow what the audio thread did
    void dropTail();                    // message thread: the other engine is wanted
    void giveHeard (pd::Engine&);       // audio thread: the values that count now
    void forget() { for (auto& q : rawAt) q.store (NAN); }
    std::atomic<float>* soundRaw = nullptr;
    int soundSeen = 0;                           // audio thread: the value it acted on last
    std::atomic<int> soundWant { 0 };            // what it is once the panel's change is taken over
    std::atomic<int> autoCount { 0 }, autoIndex { 0 }; int autoDone = 0; bool autoRun = false;
    std::atomic<float> rawAt[pd::NUM_PARAMS], given[pd::NUM_PARAMS];      // a parameter still where it was at the change: the sound's value counts
    juce::SpinLock swapLock, tailLock;
    pd::Engine* tail = nullptr;                  // the sound before, ringing out (audio thread, under tailLock)
    std::atomic<bool> tailing { false }, tailGo { false };
    float tailFade = 1.f; bool otherClean = true;
    juce::AudioBuffer<float> under, ghost; int ghostAt = 0, ghostLen = 0;     // the last 8 ms of one that had to go at once

    void emitInitialState();
    void emitSound();
    void emitUserList();
    void emitBwfx();
    void emitMeter();
    void emitWays();
    void emitHeard();
    void emitParamEcho();
    void notice (const juce::String&);
    void uiMidiMessage (juce::MidiMessage);
    void markLoaded();
    static juce::String extras (const std::string& state);      // curves, seeds and kept keys only

    pd::Engine two[2];
    pd::Engine* mine = &two[0];                  // message thread
    std::atomic<pd::Engine*> live { &two[0] };   // audio thread
    std::atomic<int> turn { 0 };                 // 0 one engine, 1 the other is being written, 2 it is ready, 3 changing over

    std::vector<std::atomic<float>*> raw;
    std::vector<float> lastSent, loaded;
    float lastMacro[bwfx::kMacros] = {};
    std::vector<juce::String> lastText;          // what the panel was told to print, in the engine's own words
    juce::String loadedExtras; bool extrasMoved = false;
    SoundInfo sound;
    bool  wasEdited = false;
    int   tickCount = 0;

    std::vector<juce::var> heard; int heardAt = 0, heardFrom = 0;     // the sounds in the order they were heard; the first has number heardFrom

    float fade = 1.f;
    double rate = 48000.0;
    int    maxBlock = 512;

    std::atomic<bool> wantAllOff { false };
    std::atomic<float> bendNow { 0.f }, wheelNow { 0.f }, outPeak { 0.f };
    bool pedal = false;
    std::atomic<double> songBpm { 120.0 }; std::atomic<bool> songRolls { false }; std::atomic<double> songBar { 4.0 }, songBarAt { 0.0 };

    bool meterIdle = false;
    struct Seen { int id = 0; double beat = 0; float t = 0; double end = 0; int sure = 0; };
    std::vector<Seen> seen;                      // where each event was at the last look: its line follows from its speed
    std::vector<float> waysOf; juce::String waysExtras; bool waysMoved = true;

    juce::MidiMessageCollector uiMidi;
    bool uiMidiReady = false;
    std::set<int> uiNotes;

    std::unique_ptr<juce::PropertiesFile> props;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PocketAudioProcessor)
};
