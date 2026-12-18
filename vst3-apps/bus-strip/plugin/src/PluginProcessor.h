#pragma once

// BUS STRIP - the wrapper: host parameters (generated from bs_params.h), stereo
// (or mono) in place, state, presets per bus, and LISTEN.
//
// LISTEN captures up to ten seconds of the raw bus, then works out its
// settings on a background thread by running the engine itself over the
// capture (bs_listen.h), and hands the answer to the message thread, which
// moves the host parameters (so the DAW's undo and automation see it).
//
// Stage 1 of the Mixalot Suite: the DRUMS bus. The other four buses are
// named in the BUS parameter already (so a saved project never moves) and
// refuse to be selected until they are built.

#include <JuceHeader.h>

#include "../engine/bs_engine.h"
#include "../engine/bs_buses.h"
#include "../engine/bs_listen.h"
#include "MixLink.h"

#include <thread>

//  what LISTEN did, for the panel's status line
struct ListenReport
{
    bool done = false;          // a report to show
    bool ok = false;            // something was heard
    double seconds = 0.0;
    double lufsRaw = -200.0;    // the bus as it arrived
    float inDelta = 0.0f;       // INPUT moved by this much
    bool clamped = false;       // and hit the end of its range
    bool compSet = false;
    float threshold = 0.0f, makeup = 0.0f, gr = 0.0f;
    float outDelta = 0.0f;      // KEEP BUS LEVEL
    bool dsSet = false;         // the de-esser was set (VOCAL, sibilance heard)
    float dsHz = 0.0f, dsGr = 0.0f;
    juce::String text() const;
};

class BusStripProcessor  : public juce::AudioProcessor,
                           private juce::Timer
{
public:
    BusStripProcessor();

    //  THE STAND-IN: the Mix Master holds one for MASTER mode - parameters,
    //  presets and locks only: no link, no timer, no LISTEN. The master copies
    //  its settings to and from the bus it edits.
    struct ProxyTag {};
    explicit BusStripProcessor (ProxyTag);
    bool isProxy() const { return proxyMode; }
    //  the bus being edited, for the panel's banner (the master sets it)
    juce::String proxyTarget;
    ~BusStripProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return presetName; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    bs::Engine& getEngine() { return engine; }

    //  ---- the controls ------------------------------------------------------------
    bs::Params currentParams() const;
    void applyParams (const bs::Params&);              // message thread; notifies the host
    int  currentBus() const;
    //  the BUS switch: false (and nothing changes) for a bus not built yet.
    //  A different bus loads that bus's STANDARD.
    bool selectBus (int b);

    //  ---- presets for this bus -------------------------------------------------------
    void loadFactoryPreset (int i);
    juce::String currentName() const { return presetName; }
    void setPresetName (const juce::String& n) { presetName = n; }
    juce::File presetFolder() const;                     // ...\Brokild patches\Bus Strip\<BUS>
    juce::Array<juce::File> userPresets() const;
    bool saveUserPreset (const juce::File&, const juce::String& name);
    bool loadUserPreset (const juce::File&);

    //  ---- LISTEN -----------------------------------------------------------------------
    //  start: capture the raw bus (up to 10 s; it stops by itself when full).
    //  stop:  analyse what was captured. Pressing LISTEN again stops early.
    void startListen();
    void stopListen();
    bool listening() const { return listenOn; }
    bool analysing() const { return jobRunning.load() || jobDone.load(); }    // a result not yet applied counts
    double listenSeconds() const { return engine.listenLength() / juce::jmax (1.0, engine.sampleRate()); }
    static constexpr double kListenMaxS = 10.0, kListenMinS = 1.5;
    ListenReport lastListen() const { return report; }
    //  KEEP BUS LEVEL: OUT gives back what LISTEN moved at INPUT, so the bus's
    //  place in the mix does not move
    bool keepLevel() const { return keepLvl; }
    bool hasCapture() const { return ! capL.empty(); }
    void setKeepLevel (bool on) { keepLvl = on; }
    //  for the host harness: run the timer's work now, and wait for an analysis
    void serviceNow() { timerCallback(); }
    bool waitForAnalysis (int ms);

    //  ---- LOCKS ----------------------------------------------------------------
    //  a set bit = LISTEN (its own and the master's LISTEN ALL) leaves that part
    //  alone; mixlink::LockBit. Plug-in state, not host parameters.
    uint32_t locks() const { return lockBits; }
    void setLocks (uint32_t bits) { lockBits = bits & mixlink::kAllLocks; }
    bool locked (uint32_t bit) const { return (lockBits & bit) != 0; }
    void setLocked (uint32_t bit, bool on) { setLocks (on ? (lockBits | bit) : (lockBits & ~bit)); }

    //  ---- EXPORT CLEAN (the master's switch) ---------------------------------------
    //  Every block but INPUT and OUT steps out (crossfaded, as any switch). OUT
    //  gains the trim that keeps the bus's loudness where the processed bus had
    //  it over the last LISTEN passage, so the balance survives the export. The
    //  trim is measured in the background whenever the settings settle, and
    //  kept with the project for the settings it was measured for.
    bool exportClean() const { return cleanOn.load(); }
    enum CleanLevel { CL_NONE, CL_MATCHED, CL_EARLIER };   // no passage / measured for these settings / for earlier ones
    CleanLevel cleanLevel() const;
    float cleanTrimDb() const { return cleanTrim.load(); }
    static bs::Params cleanParams (bs::Params p);
    bool waitForCleanTrim (int ms);                       // for the harness

    //  ---- THE MIXALOT LINK -----------------------------------------------------------
    bool linkOpen() const { return link.isOpen(); }
    bool masterPresent() const { return link.masterAlive(); }
    bool listeningForMaster() const { return masterListen; }      // this capture is a LISTEN ALL's
    juce::String trackName() const { return track; }
    void updateTrackProperties (const TrackProperties& tp) override { track = tp.name.has_value() ? *tp.name : juce::String(); }
    void setTrackNameForTests (const juce::String& n) { track = n; }

    static juce::String idOf (int i) { return bs::specs()[i].id; }
    static juce::String valueText (int specIndex, float v);

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void timerCallback() override;
    void setParam (const char* id, float v);           // with a gesture, so the host records it

    bs::Engine engine;
    std::array<std::atomic<float>*, bs::kNumParams> raw {};

    juce::String presetName { "STANDARD" };
    bool keepLvl = false;
    bool listenOn = false;          // LISTEN pressed; the engine disarms itself when its buffer fills
    bool proxyMode = false;
    uint32_t lockBits = 0;
    mixlink::BusLink link;
    juce::String track;
    bool masterListen = false;      // the running LISTEN was started by the master
    bool masterKeep = false;        // ...with KEEP BUS LEVEL
    bool stopDeferred = false;      // a stop that came while a retune ran
    std::vector<float> lastPublished;
    int lastSlot = -1;
    juce::String lastPublishedName;
    void linkTick();
    ListenReport report;

    //  EXPORT CLEAN's level
    std::atomic<bool> cleanOn { false };
    std::atomic<float> cleanTrim { 0.0f };
    std::vector<float> cleanFor;                   // the settings (OUT excluded) the trim was measured for
    std::vector<float> cleanPending;               // settings waiting to settle
    double cleanPendingSince = 0.0;
    int capGen = 0, cleanCapGen = -1;              // which capture the trim used
    std::thread cleanJob;
    std::atomic<bool> cleanBusy { false }, cleanReady { false };
    std::vector<float> cleanJobFor;
    float cleanJobTrim = 0.0f;
    void cleanTick();
    std::vector<float> trimKey (const bs::Params&) const;

    //  the analysis
    void startJob (bool retune);
    std::thread job;
    std::atomic<bool> jobRunning { false }, jobDone { false };
    bs::ListenResult jobResult;
    bs::Params jobStart;
    bool jobKeep = false, jobRetune = false;
    uint32_t jobLocks = 0;
    double jobLufsAfter = -200.0;      // the bus's output over the capture, after LISTEN
    double jobHeardS = 0.0;            // how much of it the bus was heard for
    //  the last capture, kept so a preset loaded afterwards gets its own
    //  threshold from the same music
    std::vector<float> capL, capR;
    double capFs = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BusStripProcessor)
};
