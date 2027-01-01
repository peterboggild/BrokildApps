#pragma once

#include <JuceHeader.h>
#include <deque>
#include "Engine.h"
#include "NerveScope.h"
#include "StillShape.h"
#include "bwfx.h"
#include "../../../shared/MidiLearn.h"
#include "../../../shared/MutateTree.h"
#include "../../../shared/SoundMorph.h"
#include "../../../shared/SoundChoice.h"

/*  The processor owns the instrument; the page is a view onto it.

    Every parameter comes from the ONE table in Engine.h.  42 of them (F_STAGE) are offered to the host, with
    SOUND, the rack's five macros and JUCE's Bypass 49: Ableton Live shows nothing of a plug-in with more than 64.  The rest are
    saved, loaded and learnable by MIDI, but not automatable.                                                       */
class AngstAudioProcessor : public juce::AudioProcessor,
                            private juce::Timer
{
public:
    AngstAudioProcessor();
    ~AngstAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    const juce::String getName() const override  { return JucePlugin_Name; }
    bool acceptsMidi() const override            { return true; }
    bool producesMidi() const override           { return false; }
    bool isMidiEffect() const override           { return false; }
    double getTailLengthSeconds() const override { return 8.0; }

    int getNumPrograms() override                { return 1; }
    int getCurrentProgram() override             { return 0; }
    void setCurrentProgram (int) override        {}
    const juce::String getProgramName (int) override { return "Angst"; }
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

    //  Documents\Brokild patches\Angst, unless a test points elsewhere (here, or ANGST_USER_DIR)
    juce::File patchFolder();
    juce::File patchFolderOverride;
    juce::PropertiesFile& settings();

    an::Engine& engine() const { return *live.load(); }      // the one that holds the present sound
    juce::AudioProcessorValueTreeState apvts;
    bwfx::Rack bwfxRack;
    soundmorph::RackMorph rackMorph { bwfxRack };   // all that reads or writes the sound's own rack goes through this
    MidiLearn midiLearn;
    juce::StringArray ids;
    juce::StringArray learnIds;                     // the same, then the rack's five macros: all that MIDI can learn

    MutateTree tree;                                // MUTATE: the kids of the loaded sound

    //  MORPH: the sound it goes to.  It belongs to the project, not to a sound; empty: there is none, and MORPH does nothing
    void setMorphTo (const juce::var& soundJson, const juce::String& kind, int index, const juce::String& name, const juce::String& group, const juce::String& file);
    void setMorphToFactory (int index);
    bool setMorphToUser (const juce::String& fileName);
    void clearMorphTo();
    juce::String morphToName() const { return morphSound.name; }
    std::vector<float> heardValues() const;         // every value as it sounds now: the loaded sound's, on its way

    std::atomic<bool> uiHasState { false };
    std::function<void (const juce::String&, const juce::var&)> emitToUi;
    std::function<void (int)> onUiWidth;            // the settings window asks for another size

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    struct MorphTo { bool on = false; std::array<float, an::NUM_PARAMS> v {}; };
    float morphed (const MorphTo&, int i, float own, float t) const;       // one value on the way
    juce::var factoryJson (int index) const;
    void setUpTree();
    void handMorphTo();                 // the message thread's -> the audio thread
    void emitMorph();

    struct Sound { juce::String kind { "factory" }, name, group, about, file; int index = 0; };

    void beginChange();                 // a new sound is being written: the audio thread fades out and waits
    void endChange();                   // everything is in place: it takes the values over and fades in
    void applyValues (const std::vector<float>&);
    std::vector<float> currentValues() const;
    std::vector<float> factoryValues (int index) const;
    void describeFactory (int index);
    void describeUser (const juce::String& name, const juce::String& file);

    juce::var  soundJson (const juce::String& name);
    void       applySoundJson (const juce::var&, int soundParam);

    //  SOUND: 0 no factory sound (one of your own), then the factory's
    void setSoundParam (int value);     // the panel chose: the parameter follows, and nothing is loaded for it
    int  soundValue() const { return sound.kind == "factory" ? sound.index + 1 : 0; }
    void followSound();                 // message thread: parameters, name and panel follow what the audio thread did
    void fillChoice();
    SoundChoice<an::Engine, an::NUM_PARAMS> choice;
    an::Engine two[2];
    std::atomic<an::Engine*> live { &two[0] };
    void emitInitialState();
    void emitSound();
    void emitUserList();
    void emitBwfx();
    void emitMeter();
    void emitStill();
    juce::String textNow (int index) const;         // the value as it works now, seen with the others
    void emitParamEcho();
    void notice (const juce::String&);
    void uiMidiMessage (juce::MidiMessage);

    std::vector<std::atomic<float>*> raw;
    std::vector<float> lastSent, loaded;
    float lastMacro[bwfx::kMacros] = {};
    std::vector<juce::String> lastText;  // what the panel was told to print, in the engine's own words
    Sound sound, morphSound;
    juce::var morphJson;                // that sound whole, as a sound file holds it
    MorphTo morphTo, morphNew, morphPlays;          // the message thread's, handed over, the audio thread's
    juce::SpinLock morphLock;
    std::atomic<bool> morphDirty { false };
    float morphNow = 0.f;               // where the sound has it: MORPH itself, moved without a step
    bool  wasEdited = false;
    int   tickCount = 0;
    std::deque<std::pair<juce::String, juce::var>> undoSounds;     // by the page's tag, oldest first

    //  the change of a sound, between the two threads: 0 nothing, 1 being written, 2 written
    std::atomic<int> change { 0 };
    float fade = 1.f;
    int   hush = 0;
    double rate = 48000.0;
    int    maxBlock = 512;

    std::atomic<bool> wantAllOff { false };
    bool pedal = false;
    std::atomic<float> bendNow { 0.f }, wheelNow { 0.f }, outPeak { 0.f }, clipPeak { 0.f };
    std::atomic<float> livePeak[an::NUM_PANIC];

    an::NerveScope nerves;
    an::NerveScope::Frame frame;
    bool meterIdle = false;
    an::StillShape still;               // what the display shows in silence
    an::NerveScope::Frame stillFrame;
    std::vector<float> stillOf;         // the values it was made from
    int  lastNote = 33, stillNote = -1;

    juce::MidiMessageCollector uiMidi;
    bool uiMidiReady = false;
    std::set<int> uiNotes;
    bool uiAttack = false;

    std::unique_ptr<juce::PropertiesFile> props;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AngstAudioProcessor)
};
