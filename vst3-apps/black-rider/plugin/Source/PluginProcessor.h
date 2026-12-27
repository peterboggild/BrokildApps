#pragma once

#include <JuceHeader.h>
#include "Engine.h"
#include "bwfx.h"

/*  One source, two products: BK_LIVE 1 is "Black Rider Live" (the locks, the
    small performance panel and the pad, see Source/ui-live/live.js). With 0
    nothing below is compiled and Black Rider is what it always was. */
#ifndef BK_LIVE
 #define BK_LIVE 0
#endif

/*  The processor owns every value; the panel is a view. Same architecture as
    The Mars Wars, Blade Ruiner and Hairfryer: the APVTS layout, the engine
    copy in processBlock, the recipes, the randomiser and the page's
    parameter list all walk bk::paramSpec(), the one table in Engine.cpp.

    MIDI from the host and notes/wheels from the on-screen keyboard both end
    up in the engine, but never from the message thread: the page's events go
    through a lock-free queue that processBlock drains. */
class BlackRiderAudioProcessor : public juce::AudioProcessor,
                                 private juce::Timer
{
public:
    BlackRiderAudioProcessor();
    ~BlackRiderAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    const juce::String getName() const override  { return JucePlugin_Name; }
    bool acceptsMidi() const override            { return true; }
    bool producesMidi() const override           { return false; }
    bool isMidiEffect() const override           { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override                { return 1; }
    int getCurrentProgram() override             { return 0; }
    void setCurrentProgram (int) override        {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;

    //==========================================================================
    void handleUiMessage (const juce::var& payload);   // message thread
    void timerService();                               // driven by the editor

    bk::Engine engine;
    juce::AudioProcessorValueTreeState apvts;

    // Brokild World FX — the shared rack, one extra stage after the engine.
    // Additive and default empty (bit-transparent); state is an opaque blob.
    bwfx::Rack bwfxRack;

    std::atomic<bool> uiHasState { false };
    std::atomic<bool> uiReady    { false };

    std::function<void (const juce::String&, const juce::var&)> emitToUi;
    std::function<void (bool)> onWide;          // the page opened/closed the patch-bay wing
    std::atomic<bool> uiWide { false };

   #if BK_LIVE
    /*  The page's own state (mode, locks, pad) is one JSON string that this
        side only keeps, and saves with the project. */
    std::function<void (int, int)> onDeck;               // the page changed panel: its size
    juce::Point<int> liveDeck() const;                   // the size of the panel that is up
    static int liveSlot (juce::Point<int> deck)          { return deck.y < 700 ? 0 : 1; }
    std::array<std::atomic<float>, 2> liveScale { 1.0f, 1.0f };   // window zoom, small panel / big panel
   #endif

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // The rack's message-thread work (reverb IR builds) must run with the
    // editor closed too — a project restore can enable the reverb first.
    void timerCallback() override
    {
        bwfxRack.service();
        rescue();
       #if BK_LIVE
        liveTimer();
       #endif
    }
    void emitBwfx();

    // ---- safeguards -------------------------------------------------------
    /*  A patch is a hundred parameters set one after another. While one is
        going in the count is odd, and the audio thread plays on with the last
        COMPLETE set instead of something half way between two patches. */
    std::atomic<int> patchSeq { 0 };
    int patchDepth = 0;                                  // message thread
    struct PatchGuard
    {
        BlackRiderAudioProcessor& p;
        explicit PatchGuard (BlackRiderAudioProcessor& q) : p (q) { if (p.patchDepth++ == 0) ++p.patchSeq; }
        ~PatchGuard()                                             { if (--p.patchDepth == 0) ++p.patchSeq; }
    };
    void takeParams();                                   // audio thread
    void clearMacros();
    void rescue();
    int  preparedBlock = 512;
    std::atomic<bool> poisoned { false };                // a sample that is not a number got out: silence, then rebuild
public:
    std::atomic<int>  rescues { 0 };                     // how often the above happened
private:

   #if BK_LIVE
    juce::CriticalSection liveLock;                      // a host may ask for the state off the message thread
    juce::String liveState;
    juce::String getLive() const { const juce::ScopedLock sl (liveLock); return liveState; }
    void setLive (const juce::String& s)
    {
        pickup = (bool) juce::JSON::parse (s).getProperty ("pickup", true);
        const juce::ScopedLock sl (liveLock); liveState = s;
    }
    void emitLive();

    // ---- the set: eight whole patches kept in the project -----------------
    //  Recalled from the panel, by a learned CC, by the host parameter "SET"
    //  or by Program Change. The last three arrive on the audio thread, so
    //  they only leave a request that the timer answers.
    static constexpr int SLOTS = 8;
    std::array<juce::String, SLOTS> slots;               // patch JSON, under liveLock
    juce::String liveName { "SEED 000" };                // what the sound is called now
    int slotNow = -1;
    std::atomic<int>  wantSlot { -1 };
    std::atomic<int>  slotParamSeen { 1 };
    std::atomic<bool> restoring { false };
    void storeSlot (int i);
    void recallSlot (int i);
    void emitSet();
    void liveTimer();

    // ---- the keyboard's own knobs -----------------------------------------
    void ccArrived (int cc, int value);                  // audio thread
    std::array<int, 128>   heard;                        // last value of each CC, -1 = never
    std::array<float, 128> wrote;                        // what that CC last set its parameter to
    std::atomic<bool> pickup { true };
    std::atomic<int>  monCc { -1 }, monVal { 0 }, monCount { 0 }, waitTarget { -1 }, waitCount { 0 };
    std::atomic<bool> keyboardEdited { false };

    void setLiveName (const juce::String& s, int slot) { const juce::ScopedLock sl (liveLock); liveName = s; slotNow = slot; }
    std::atomic<bool> scanStop { false };
    juce::ThreadPool  scanPool { juce::ThreadPoolOptions{}.withNumberOfThreads (1) };
public:
    std::atomic<juce::uint32> lastBeat { 0 };            // the page says it is alive
    std::atomic<bool> pageHidden { false };
private:
    void saveKeyboard();
    bool loadKeyboard();
   #endif

    //  What a CC can be bound to: every parameter, and in Live the eight slots.
    int numCcTargets() const;
    int ccTarget (const juce::String& name) const;
    juce::String ccTargetName (int i) const;

    void handleOne (const juce::var& m);
    void emitInitialState();
    void notice (const juce::String& msg);
    void applyParamsStruct (const bk::Params& q);
    void applySeed (int seed);
    void emitSeedInfo (int seed);
    static int seedCatOf (int seed);
    void randomiseAll();
    void setParamById (const juce::String& id, float value, bool fromUi = false);
    int lastSeedSent = -1;

    // ---- MIDI CC -> parameter map (host-independent MIDI learn) ----------
    //  ccMap[cc] = parameter index or -1. Written on the message thread and in
    //  processBlock (learn); both are plain atomics. learnIdx >= 0 arms learn.
    std::array<std::atomic<int>, 128> ccMap;
    std::atomic<int>  learnIdx { -1 };
    std::atomic<bool> ccMapDirty { true };
    static bool ccReserved (int cc) { return cc == 0 || cc == 1 || cc == 6 || cc == 32 || cc == 38 || cc == 64 || (cc >= 98 && cc <= 101) || cc >= 120; }
    void bindCc (int cc, int paramIdx);
    void unbindParam (int paramIdx);
    void defaultCcMap();
    juce::String ccMapToString() const;
    void ccMapFromString (const juce::String&);
    void emitCcMap();

    // ---- the page's performance events, audio-thread bound ---------------
    struct UiEvent { int kind = 0; int note = 0; float v = 0.0f; };   // kind: 1 note on, 2 note off, 3 bend, 4 wheel, 5 all off
    static constexpr int EVQ = 256;
    std::array<UiEvent, EVQ> evq;
    std::atomic<int> evWrite { 0 }, evRead { 0 };
    void pushEvent (const UiEvent& e);

    // ---- patches on disk --------------------------------------------------
    juce::PropertiesFile& userSettings();
    juce::File presetFolderOrDefault();
    static juce::File installedPresetFolder();
    void rememberPresetFolder (const juce::File& dir);
    juce::var presetScanDir (const juce::File& dir, int depth, const std::atomic<bool>* stop = nullptr);
    void presetScan();
    void presetPickFolder();
    void presetSaveAs();
    void presetOpenDialog();
    void presetLoad (const juce::String& path);
    juce::String patchJson (const juce::String& name);
    void applyPatchJson (const juce::String& json, const juce::String& name);

    std::unique_ptr<juce::PropertiesFile> settings;
    std::unique_ptr<juce::FileChooser> activeChooser;
    juce::File presetFolder;

    // ---- parameter cache --------------------------------------------------
    std::vector<std::atomic<float>*> raw;
    std::vector<float> lastSent;
    juce::StringArray ids;
    int statePushTick = 0;

    std::atomic<bool> wantPanic { false };
    std::atomic<float> hostBend { 0.0f }, hostWheel { 0.0f }, hostAt { 0.0f };   // for the panel's wheels
    std::array<std::atomic<bool>, 128> midiHeld;

   #if BK_LIVE
    JUCE_DECLARE_WEAK_REFERENCEABLE (BlackRiderAudioProcessor)
   #endif
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BlackRiderAudioProcessor)
};
