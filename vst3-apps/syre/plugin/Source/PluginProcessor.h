#pragma once
#include <deque>

#include <JuceHeader.h>
#include "Engine.h"
#include "Sounds.h"
#include "bwfx.h"
#include "../../../shared/MidiLearn.h"
#include "../../../shared/SoundMorph.h"
#include "../../../shared/SoundChoice.h"

/*  The processor owns the instrument; the page is a view onto it.

    Every parameter comes from the ONE table in Engine.h.  Those marked F_STAGE are offered to the host, with SOUND, the rack's
    five macros and JUCE's Bypass: Ableton Live shows nothing of a plug-in with more than 64.  The rest are saved,
    loaded and learnable by MIDI, but not automatable.

    The lanes are saved state, not parameters.  The message thread keeps them (in `codec`, an engine that never plays and
    is used for its lanes and their text form); the audio thread takes a copy over at the start of a block.

    Nothing here assumes a clip or a running host: notes come from MIDI, from the panel's keys or from the panel's own
    demo riff, and the engine is told the host's position only when there is one.                                    */
class SyreAudioProcessor : public juce::AudioProcessor,
                           private juce::Timer
{
public:
    SyreAudioProcessor();
    ~SyreAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    const juce::String getName() const override  { return JucePlugin_Name; }
    bool acceptsMidi() const override            { return true; }
    bool producesMidi() const override           { return false; }
    bool isMidiEffect() const override           { return false; }
    double getTailLengthSeconds() const override { return engine().tailSeconds(); }     // a note and its room, and the replies still to come

    int getNumPrograms() override                { return 1; }
    int getCurrentProgram() override             { return 0; }
    void setCurrentProgram (int) override        {}
    const juce::String getProgramName (int) override { return "Syre"; }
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
    void loadFactoryLaneSet (int index);
    bool saveLaneSet (const juce::String& name);
    bool loadLaneSet (const juce::String& fileName);
    bool deleteLaneSet (const juce::String& fileName);
    juce::StringArray laneSetFiles();
    juce::String currentSoundName() const { return sound.name; }
    juce::String currentLaneSetName() const { return laneSetName; }
    juce::String lanesText() const { return codec.getState(); }
    void setLanesText (const juce::String& text, bool fromUi);
    void setDemo (bool on);
    bool demoPlaying() const { return demo.load(); }
    float soundTrimDb() const { return trimDb; }
    void uiClosed();                    // the editor is going: nothing it held may keep sounding

    //  Documents\Brokild patches\Syre, unless a test points elsewhere (here, or SYRE_USER_DIR)
    juce::File patchFolder();
    juce::File laneSetFolder();
    juce::File patchFolderOverride;
    juce::PropertiesFile& settings();

    sy::Engine& engine() const { return *live.load(); }      // the one that holds the present sound
    juce::AudioProcessorValueTreeState apvts;
    bwfx::Rack bwfxRack;
    soundmorph::RackMorph rackMorph { bwfxRack };   // all that reads or writes the sound's own rack goes through this
    MidiLearn midiLearn;
    juce::StringArray ids;
    int laneLocks = 0;                  // a bit per lane: its seed is kept by the die and by lane sets

    //  MORPH: the sound it goes to.  It belongs to the project, not to a sound; empty: there is none, and MORPH does nothing
    void setMorphTo (const juce::var& soundJson, const juce::String& kind, int index, const juce::String& name, const juce::String& group, const juce::String& file);
    void setMorphToFactory (int index);
    bool setMorphToUser (const juce::String& fileName);
    void clearMorphTo();
    juce::String morphToName() const { return morphSound.name; }
    std::vector<float> heardValues() const;         // every value as it sounds now: the loaded sound's, on its way

    std::atomic<bool> uiHasState { false };
    std::function<void (const juce::String&, const juce::var&)> emitToUi;
    std::function<void (int)> onUiWidth;            // the settings ask for another size

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    static juce::String hostName (int paramIndex);

private:
    struct MorphTo { bool on = false; std::array<float, sy::NUM_PARAMS> v {}; float gain = 1.f; sy::LaneData lanes[sy::NUM_LANES]; };
    float morphed (const MorphTo&, int i, float own, float t) const;       // one value on the way
    juce::var factoryJson (int index) const;
    void handMorphTo();                 // the message thread's -> the audio thread
    void emitMorph();

    struct Sound { juce::String kind { "factory" }, name, group, about, file; int index = 0; };

    void beginChange();                 // a new sound is being written: the audio thread fades out and waits
    void endChange();                   // everything is in place: it takes the values over and fades in
    void applyValues (const std::vector<float>&);
    std::vector<float> currentValues() const;
    std::vector<float> factoryValues (int index) const;
    void describeFactory (int index);
    void pushLanes();                   // codec -> the audio thread
    void setTrim (float db);

    juce::var  soundJson (const juce::String& name);
    void       applySoundJson (const juce::var&, int soundParam);

    //  SOUND: 0 no factory sound (one of your own), then the factory's
    void setSoundParam (int value);     // the panel chose: the parameter follows, and nothing is loaded for it
    int  soundValue() const { return sound.kind == "factory" ? sound.index + 1 : 0; }
    void followSound();                 // message thread: parameters, name and panel follow what the audio thread did
    void fillChoice();
    SoundChoice<sy::Engine, sy::NUM_PARAMS> choice;
    sy::Engine two[2];
    std::atomic<sy::Engine*> live { &two[0] };
    struct Lanes { sy::LaneData l[sy::NUM_LANES]; float gain = 1.f; };
    std::vector<Lanes> readyLanes;
    juce::var  laneSetJson (const juce::String& name);
    void       applyLaneSet (const juce::String& lanes, const std::vector<std::pair<juce::String, float>>& values);
    void emitInitialState();
    void emitSound();
    void emitLanes();
    void emitUserList();
    void emitBwfx();
    void emitMeter();
    void emitParamEcho();
    void notice (const juce::String&);
    void uiMidiMessage (juce::MidiMessage);

    sy::Engine codec;                   // message thread only
    std::string defaultLanes;
    juce::SpinLock laneLock;
    sy::LaneData lanePending[sy::NUM_LANES];
    std::atomic<bool> laneDirty { false };

    std::vector<std::atomic<float>*> raw;
    std::vector<float> lastSent, loaded;
    juce::String loadedLanes;
    Sound sound, morphSound;
    juce::var morphJson;                // that sound whole, as a sound file holds it
    MorphTo morphTo, morphNew, morphPlays;          // the message thread's, handed over, the audio thread's
    juce::SpinLock morphLock;
    std::atomic<bool> morphDirty { false };
    float morphNow = 0.f;               // where the sound has it: MORPH itself, moved without a step
    sy::LaneData ownLanes[sy::NUM_LANES]; bool theirLanes = false, morphFresh = false; float trimNow = 1.f;      // the audio thread's
    juce::String laneSetName;
    float trimDb = 0.f;
    std::atomic<float> trimGain { 1.f };
    bool  wasEdited = false, lanesEdited = false;
    int   tickCount = 0;
    std::map<juce::String, juce::var> undoSounds; std::deque<juce::String> undoOrder;

    //  the change of a sound, between the two threads: 0 nothing, 1 being written, 2 written
    std::atomic<int> change { 0 };
    float fade = 1.f;
    int   hush = 0;
    double rate = 48000.0;
    int    maxBlock = 512;

    std::atomic<bool> wantAllOff { false };
    std::atomic<float> outPeak { 0.f };
    bool meterIdle = false;

    //  the demo riff: the panel's own, never the host's
    std::atomic<bool> demo { false };
    bool   demoWas = false;
    double demoPos = 0;                 // samples since it started
    double demoUntil = 0; int demoIdx = 0;
    struct DemoOff { int note = -1; double remain = 0; } demoOff[4];
    std::atomic<int> demoStep { -1 };

    juce::MidiBuffer work;
    juce::MidiMessageCollector uiMidi;
    bool uiMidiReady = false;
    std::set<int> uiNotes;

    std::unique_ptr<juce::PropertiesFile> props;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SyreAudioProcessor)
};
