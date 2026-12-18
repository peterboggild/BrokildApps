#pragma once

// MIX MASTER - the Mixalot Suite's master: it sits on the master track, sees
// every Bus Strip in the session through the link (MixLink.h), and LISTEN ALL
// sets them all up from one passage of the song, then balances them against
// each other by a MIX PRESET.
//
// Audio: THE MASTER CHAIN - a high-pass, a four-band EQ and a glue compressor
// (the Bus Strip engine itself, its blocks addressed as "m_<id>"), OUT, then
// the true-peak limiter (mm_limiter.h). Everything off is bit for bit the
// input but for OUT. The latency is the limiter's, reported whether it is on
// or not.
//
// EXPORT CLEAN ("clean"): the master's chain and limiter step out, and every
// Bus Strip in the session does the same but for INPUT and OUT (with the trim
// that keeps its loudness) - tracks for a mix or mastering engineer. Nothing
// moves in time: the latency stays.
//
// Everything with the link runs on a processor-side timer (message thread),
// so LISTEN ALL works with the panel closed.

#include <JuceHeader.h>

#include "../../../bus-strip/plugin/engine/bs_engine.h"
#include "../../../bus-strip/plugin/engine/bs_buses.h"
#include "../../../bus-strip/plugin/src/MixLink.h"
#include "../engine/mm_balance.h"
#include "../engine/mm_limiter.h"
#include "../../../bus-strip/plugin/src/PluginProcessor.h"

#include <vector>

class MixMasterProcessor  : public juce::AudioProcessor,
                            private juce::Timer
{
public:
    MixMasterProcessor();
    ~MixMasterProcessor() override;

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
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    bs::Engine& getEngine() { return meterEngine; }               // the chain: input meter, glue
    //  what LEAVES the master (after the limiter): peak and loudness
    bs::Engine& outputMeter() { return outMeter; }
    float limiterGrDb() const { return mLimGr.load(); }         // this block's deepest, <= 0
    float truePeakOutDb() const { return mTpOut.load(); }        // the output's true peak, dBTP
    int   limiterLatency() const { return limiter.latency(); }

    //  ---- THE MASTER CHAIN --------------------------------------------------------
    //  the Bus Strip parameters the chain uses; the host parameter is "m_" + id
    static const std::vector<const char*>& chainIds();
    static juce::String chainParamId (const char* busId) { return juce::String ("m_") + busId; }
    float glueGrDb() const { return meterEngine.meterGrDb(); }

    //  ---- EXPORT CLEAN --------------------------------------------------------------
    bool exportClean() const;

    //  ---- the link ---------------------------------------------------------------
    bool linkOpen() const { return link.isOpen(); }
    //  false: another Mix Master in the session holds the role (one per session)
    bool isMaster() const { return master; }
    //  the buses present now (refreshed every tick)
    const std::vector<mixlink::BusView>& buses() const { return seen; }

    //  ---- LISTEN ALL ----------------------------------------------------------------
    enum Phase { P_IDLE, P_LISTENING, P_ANALYSING, P_BALANCING, P_DONE };
    Phase phase() const { return ph; }
    //  start; pressing again while listening stops early (at least kMinS)
    void listenAll();
    double listenSeconds() const;                     // into the passage
    double passageSeconds() const;                    // the PASSAGE parameter
    static constexpr double kMinS = 3.0, kAnalyseTimeoutS = 120.0, kOutTimeoutS = 5.0;

    struct BusReport
    {
        juce::String name, bus;
        bool heard = false;
        float inDelta = 0, lufsAfter = -200, outDelta = 0;
        bool outMoved = false;
        juce::String why;                             // not moved: why
        juce::String busReport;                       // the bus's own LISTEN line
    };
    struct Report
    {
        bool done = false;
        juce::String presetName, summary;
        std::vector<BusReport> bus;
    };
    const Report& lastReport() const { return report; }

    int presetIndex() const;
    static juce::String busName (int type) { return bs::bus (type).name; }

    //  ---- UNDO LISTEN ALL ----------------------------------------------------------
    //  Before LISTEN ALL every bus's settings are kept; UNDO sends them back - to
    //  the same bus only (same slot, name and type), never to one that reused
    //  its slot. One step for the whole setup.
    bool canUndo() const { return ! undoSet.empty() && (ph == P_DONE || ph == P_IDLE); }
    int  undoListenAll();                              // the number of buses sent back

    //  ---- THE MIX FILE (.mixalot) ---------------------------------------------------
    //  every bus's settings by parameter NAME (a file stays readable as the table
    //  grows), its locks, preset and track name; the master's own settings.
    juce::File mixFolder() const;                      // Documents\Brokild patches\Mix Master
    juce::Array<juce::File> mixFiles() const;
    bool saveMix (const juce::File&, const juce::String& name, juce::String& report);
    //  each bus in the file goes to the bus with the same TRACK NAME, else to
    //  the first unused bus of the same BUS TYPE; the report lists what found
    //  no bus and which buses were left as they are
    bool loadMix (const juce::File&, juce::String& report);
    juce::String mixName() const { return mixLabel; }

    //  ---- MASTER MODE: edit a bus from here -------------------------------------------
    //  The master holds a stand-in Bus Strip (parameters, presets, locks); the
    //  panel shows its editor. Every change goes to the bus; a change made on
    //  the bus comes back - but not while the master's own last edit is on its way.
    bool editBus (int slot);                           // false: no such bus
    void stopEditing();
    BusStripProcessor* editing() { return proxy != nullptr && editSlot >= 0 ? proxy.get() : nullptr; }
    int editingSlot() const { return editSlot; }

    //  for the host harness: run the timer's work now
    void serviceNow() { timerCallback(); }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void timerCallback() override;
    void finishBalance();

    bs::Engine meterEngine;                           // the chain: filters, EQ, glue, OUT, the meters
    bs::Engine outMeter;                              // neutral (bit for bit), after the limiter: the output meters
    std::atomic<float>* pOut = nullptr;
    std::atomic<float>* pClean = nullptr;
    std::vector<std::pair<float bs::Params::*, std::atomic<float>*>> chainRaw;
    std::atomic<bool> masterNow { false };            // holds the role (for the audio thread)
    //  THE LIMITER (mm_limiter.h): true peak, look-ahead; its latency is reported
    //  whether it is on or off (so a host never re-compensates, and EXPORT CLEAN
    //  can switch it out without moving anything)
    mm::Limiter limiter;
    std::atomic<float>* pLimOn = nullptr; std::atomic<float>* pCeil = nullptr; std::atomic<float>* pLimGain = nullptr; std::atomic<float>* pRel = nullptr;
    std::atomic<float> mLimGr { 0 }, mTpOut { 0 };

    mixlink::MasterLink link;
    bool master = false;
    std::vector<mixlink::BusView> seen;

    Phase ph = P_IDLE;
    double phaseStart = 0.0;
    std::vector<int> listeningSlots;                  // who answered this LISTEN ALL
    std::vector<mm::BusIn> balIn;
    std::vector<int> balSlots;
    mm::Balance bal;
    Report report;

    struct BusSnap { int slot = -1; std::string name; int type = 0; std::vector<float> v; std::string preset; uint32_t locks = 0; };
    std::vector<BusSnap> undoSet;
    bool snapBus (const mixlink::BusView&, BusSnap&) const;
    void sendSnap (const BusSnap&, bool withLocks);
    juce::String mixLabel;

    std::unique_ptr<BusStripProcessor> proxy;
    int editSlot = -1;
    std::string editName;
    std::vector<float> lastSynced;
    uint32_t lastLocks = 0;
    std::string lastPreset;
    std::vector<float> proxyValues() const;
    void syncProxy();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MixMasterProcessor)
};
