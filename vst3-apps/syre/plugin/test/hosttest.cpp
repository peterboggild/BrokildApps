/*  syhost - the real wrapper, as a DAW meets it: parameters, MIDI, state, sounds and lane sets on disk.  No DAW, no audio
    device, no window, and never Peter's own patch folder: everything is written to a temporary one.

      syhost            the checks
      syhost break <n>  the same with a fault put in on purpose; it must then fail (0..16)
      syhost noweb <picture.png>   a machine without WebView2: the window must say what is missing
      syhost editor <file>   the real window opened three times over one processor (run by tools/live.ps1 -Editor only)  */
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "DemoRiff.h"
#include "bwfx_juce.h"
#include <windows.h>
#include <psapi.h>
static double privateMb() { PROCESS_MEMORY_COUNTERS_EX c {}; GetProcessMemoryInfo (GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS*) &c, sizeof c); return (double) c.PrivateUsage / 1048576.0; }

static int checks = 0, fails = 0, fault = -1;
static void CHECK (bool ok, const juce::String& what) { ++checks; if (! ok) { ++fails; std::printf ("  FAIL  %s\n", what.toRawUTF8()); } }
static void say (const char* s) { std::printf ("-- %s\n", s); }

using Proc = SyreAudioProcessor;
using Buf = juce::AudioBuffer<float>;
static const double SR = 48000.0;
static juce::File tmp;
//  the first twelve sounds by the numbers they had when there were only twelve
static int OLD (int i)
{
    static const char* N[12] = { "FIRST PRESSING", "HOLLOW CROWN", "ETCHED", "AQUA REGIA", "UNDERCROFT", "LEAD ROOF", "PROCESSION", "SEVEN AGAINST FIVE", "COURT ECHO", "HERALD", "TARNISH", "LAST CHARGE" };
    for (int k = 0; k < sy::numSounds(); ++k) if (juce::String (sy::factorySound (k).name) == N[i]) return k;
    return 0;
}

struct Head : juce::AudioPlayHead
{
    double bpm = 120, ppq = 0; bool rolling = true;
    juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setBpm (bpm); p.setPpqPosition (ppq); p.setIsPlaying (rolling); return p; }
};

static std::unique_ptr<Proc> make (int bs = 256)
{
    auto p = std::make_unique<Proc>();
    p->patchFolderOverride = tmp.getChildFile ("patches");
    p->setPlayConfigDetails (0, 2, SR, bs);
    p->prepareToPlay (SR, bs);
    return p;
}
struct Ev { int at; juce::MidiMessage m; };
static Buf play (Proc& p, int total, int bs, std::vector<Ev> ev = {})
{
    Buf out (2, total), b (2, bs);
    for (int at = 0; at < total; at += bs)
    {
        const int n = juce::jmin (bs, total - at);
        b.setSize (2, n, false, false, true);
        juce::MidiBuffer mb;
        for (auto& e : ev) if (e.at >= at && e.at < at + n) mb.addEvent (e.m, e.at - at);
        p.processBlock (b, mb);
        for (int c = 0; c < 2; ++c) out.copyFrom (c, at, b, c, 0, n);
    }
    return out;
}
static float peak (const Buf& b, int from, int n) { return b.getMagnitude (from, n); }
static float val (Proc& p, const char* id) { return p.apvts.getRawParameterValue (id)->load(); }
static juce::MidiMessage on (int n, float v = 0.6f) { return juce::MidiMessage::noteOn (1, n, v); }
static juce::MidiMessage off (int n) { return juce::MidiMessage::noteOff (1, n); }
static juce::var msg (std::initializer_list<std::pair<const char*, juce::var>> l) { auto* o = new juce::DynamicObject(); for (auto& kv : l) o->setProperty (kv.first, kv.second); return juce::var (o); }
static bool sameSound (Proc& a, Proc& b, juce::String& which)
{
    for (int i = 0; i < sy::NUM_PARAMS; ++i)
        if (std::abs (sy::valueToNorm (i, val (a, sy::spec (i).id)) - sy::valueToNorm (i, val (b, sy::spec (i).id))) > 1e-4f) { which = sy::spec (i).id; return false; }
    if (a.lanesText() != b.lanesText()) { which = "the lanes"; return false; }
    return true;
}
#include <functional>
#include <thread>
static const int SH_N = sy::numSounds(), SH_P = sy::NUM_PARAMS;
static juce::String shName (int k) { return sy::factorySound (k).name; }
static const char* shId (int i) { return sy::spec (i).id; }
static float shHeard (Proc& p, int i) { return p.engine().paramValue (i); }
#include "../../../shared/test/soundhost.h"
//  a line of sixteenths with marker keys under some of them
static std::vector<Ev> line (int count, int step = 6000)
{
    std::vector<Ev> ev;
    for (int i = 0; i < count; ++i) { const int n = sy::DEMO_RIFF[i % 16].note < 0 ? 33 : sy::DEMO_RIFF[i % 16].note; ev.push_back ({ 500 + i * step, on (n, sy::DEMO_RIFF[i % 16].vel > 0 ? sy::DEMO_RIFF[i % 16].vel : 0.6f) }); ev.push_back ({ 500 + i * step + step / 2, off (n) }); }
    return ev;
}
//  the bare engine on the same events, with the wrapper's own order of calls
static Buf bare (Proc& p, int total, std::vector<Ev> ev, float trimDb)
{
    auto e = std::make_unique<sy::Engine>(); e->prepare (SR);
    for (int i = 0; i < sy::NUM_PARAMS; ++i) e->setParamValue (i, val (p, sy::spec (i).id));
    e->setState (p.lanesText().toStdString());
    Buf b (2, total); b.clear(); int at = 0;
    std::stable_sort (ev.begin(), ev.end(), [] (const Ev& x, const Ev& y) { return x.at < y.at; });
    e->setTransport (120.0, 0.0, false);
    for (auto& x : ev) { if (x.at > at) { e->process (b.getWritePointer (0) + at, b.getWritePointer (1) + at, x.at - at); at = x.at; }
        if (x.m.isNoteOn()) e->noteOn (x.m.getNoteNumber(), x.m.getFloatVelocity()); else if (x.m.isNoteOff()) e->noteOff (x.m.getNoteNumber()); }
    if (total > at) e->process (b.getWritePointer (0) + at, b.getWritePointer (1) + at, total - at);
    const float g = std::pow (10.f, trimDb / 20.f); if (g != 1.f) b.applyGain (g);
    return b;
}
static float diff (const Buf& a, const Buf& b) { float d = 0; for (int c = 0; c < 2; ++c) for (int i = 0; i < a.getNumSamples(); ++i) d = juce::jmax (d, std::abs (a.getSample (c, i) - b.getSample (c, i))); return d; }

struct Reopen : juce::Timer
{
    juce::File out; juce::String log; std::unique_ptr<Proc> p = make(); std::unique_ptr<juce::AudioProcessorEditor> ed; int round = 0, ticks = 0; std::vector<float> held; juce::String lanes;
    std::vector<float> now() { std::vector<float> v; for (int i = 0; i < sy::NUM_PARAMS; ++i) v.push_back (val (*p, sy::spec (i).id)); return v; }
    void open() { ticks = 0; ed.reset (p->createEditorIfNeeded()); ed->addToDesktop (juce::ComponentPeer::windowHasTitleBar); ed->setVisible (true); }
    void start() { p->loadFactory (OLD (7)); p->setParamById ("cutoff", 0.611f, false); held = now(); lanes = p->lanesText(); open(); startTimer (50); }
    void timerCallback() override
    {
        if (++ticks > 500) { log << "FAIL  the page did not answer in round " << round << "\n"; end(); return; }
        if (ticks == 12 && round == 0 && ! p->uiHasState.load())        // the opening picture, to look at
        { auto f = out.getSiblingFile ("opening.png"); juce::FileOutputStream s (f); juce::PNGImageFormat().writeImageToStream (ed->createComponentSnapshot (ed->getLocalBounds()), s); }
        if (! p->uiHasState.load() || ticks < 40) return;
        const bool same = now() == held && p->lanesText() == lanes; log << (same ? "ok    " : "FAIL  ") << "opened " << (round + 1) << ": the page answered after " << ticks * 50 << " ms, " << ed->getWidth() << " x " << ed->getHeight() << (same ? ", every value and lane as it was" : ", VALUES CHANGED") << "\n";
        const int w = ed->getWidth(); p->editorBeingDeleted (ed.get()); ed.reset();
        ++round; if (round == 2 && w != 1050) log << "FAIL  the size was not remembered: " << w << "\n";
        if (round >= 3) { stopTimer(); three(); return; }
        if (round == 1) { p->settings().setValue ("width", 1050); p->setParamById ("cutoff", 0.222f, false); held = now(); }
        open();
    }
    //  three of them open at once, each with a sound of its own
    std::vector<std::unique_ptr<Proc>> ps; std::vector<std::unique_ptr<juce::AudioProcessorEditor>> eds;
    void three()
    {
        for (int i = 0; i < 3; ++i) { ps.push_back (make()); ps.back()->loadFactory (5 + 20 * i); eds.emplace_back (ps.back()->createEditorIfNeeded()); eds.back()->addToDesktop (juce::ComponentPeer::windowHasTitleBar); eds.back()->setVisible (true); }
        look (0);
    }
    void look (int n)
    {
        bool all = true; for (auto& q : ps) all = all && q->uiHasState.load();
        if (! all && n < 200) { juce::Timer::callAfterDelay (100, [this, n] { look (n + 1); }); return; }
        bool same = all; for (int i = 0; i < 3; ++i) same = same && ps[(size_t) i]->currentSoundName() == juce::String (sy::factorySound (5 + 20 * i).name);
        log << (same ? "ok    " : "FAIL  ") << "three windows at once: all answered after " << n * 100 << " ms, each with its own sound\n";
        for (int i = 0; i < 3; ++i) { ps[(size_t) i]->editorBeingDeleted (eds[(size_t) i].get()); eds[(size_t) i].reset(); }
        ps.clear(); log << "done\n"; end();
    }
    void end() { stopTimer(); ed.reset(); out.replaceWithText (log); juce::MessageManager::getInstance()->stopDispatchLoop(); }
};

int main (int argc, char** argv)
{
    if (argc > 1 && juce::String (argv[1]) == "sound")       // SOUND alone; with 40 or 41 a fault is put in, and it must then fail
    {
        juce::ScopedJuceInitialiser_GUI gui; if (argc > 2) fault = juce::String (argv[2]).getIntValue(); tmp = juce::File::getSpecialLocation (juce::File::tempDirectory).getNonexistentChildFile ("sound-test", ""); soundHostTest(); tmp.deleteRecursively();
        std::printf ("\n%d checks, %d failed - %s\n", checks, fails, fails ? "FAILURES" : "ALL CLEAR"); return fails ? 1 : 0;
    }
    if (argc > 2 && juce::String (argv[1]) == "editor")
    {
        juce::ScopedJuceInitialiser_GUI gui; tmp = juce::File (argv[2]).getSiblingFile ("editor-test");
        { Reopen r; r.out = juce::File (argv[2]); r.start(); juce::MessageManager::getInstance()->runDispatchLoop(); }
        return 0;
    }
    //  syhost noweb <picture.png>: a machine without WebView2 (the loader is pointed at a folder that has none)
    if (argc > 2 && juce::String (argv[1]) == "noweb")
    {
        _putenv_s ("WEBVIEW2_BROWSER_EXECUTABLE_FOLDER", "C:\\none"); juce::ScopedJuceInitialiser_GUI gui; tmp = juce::File (argv[2]).getSiblingFile ("noweb-test");
        auto p = make(); std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditorIfNeeded()); juce::File (argv[2]).deleteFile(); { juce::FileOutputStream s { juce::File (argv[2]) }; juce::PNGImageFormat().writeImageToStream (ed->createComponentSnapshot (ed->getLocalBounds()), s); }
        const bool empty = ed->getNumChildComponents() <= 1; p->editorBeingDeleted (ed.get()); ed.reset(); tmp.deleteRecursively(); std::printf (empty ? "no WebView2: the window says what is missing\n" : "FAIL  a browser was made\n"); return empty ? 0 : 1;
    }
    //  syhost morph <file.wav> <from> <to>: eight bars at 128, MORPH up over the middle four, to listen to
    if (argc > 4 && juce::String (argv[1]) == "morph")
    {
        juce::ScopedJuceInitialiser_GUI gui; tmp = juce::File::getSpecialLocation (juce::File::tempDirectory).getNonexistentChildFile ("syre-morph", "");
        auto find = [] (const char* w) { for (int k = 0; k < sy::numSounds(); ++k) if (juce::String (sy::factorySound (k).name) == w) return k; std::printf ("no sound %s\n", w); return 0; };
        {
            auto p = make(); p->setNonRealtime (true); Head h; h.bpm = 128; p->setPlayHead (&h); p->loadFactory (find (argv[3])); p->setMorphToFactory (find (argv[4])); int n[16]; for (int i = 0; i < 16; ++i) n[i] = sy::DEMO_RIFF[i].note;
            const int st = (int) (SR * 60 / 128 / 4), total = st * 16 * 8; Buf out (2, total + 48000), b (2, 256); out.clear();
            for (int at = 0; at < total + 48000; at += 256)
            {
                const int len = juce::jmin (256, total + 48000 - at); b.setSize (2, len, false, false, true); juce::MidiBuffer mb;
                for (int i = 0; i < len; ++i) { const int k = at + i, s = k / st; if (k >= total) continue; const int key = n[s % 16]; if (key < 0) continue; if (k % st == 0) mb.addEvent (on (key, s % 4 == 0 ? 0.95f : 0.65f), i); if (k % st == st * 9 / 10) mb.addEvent (off (key), i); }
                p->setParamById ("morph", juce::jlimit (0.f, 1.f, ((float) at / total - 0.25f) * 2.f), false); h.ppq = at / SR * 128 / 60; p->processBlock (b, mb); for (int c = 0; c < 2; ++c) out.copyFrom (c, at, b, c, 0, len);
            }
            p->setPlayHead (nullptr); juce::File f (argv[2]); f.deleteFile(); juce::WavAudioFormat w; std::unique_ptr<juce::AudioFormatWriter> wr (w.createWriterFor (new juce::FileOutputStream (f), SR, 2, 24, {}, 0)); wr->writeFromAudioSampleBuffer (out, 0, out.getNumSamples());
            std::printf ("%s -> %s: peak %.2f\n", argv[3], argv[4], out.getMagnitude (0, out.getNumSamples()));
        }
        tmp.deleteRecursively(); return 0;
    }
    if (argc > 2 && juce::String (argv[1]) == "break") fault = juce::String (argv[2]).getIntValue();
    juce::ScopedJuceInitialiser_GUI gui;
    tmp = juce::File::getSpecialLocation (juce::File::tempDirectory).getNonexistentChildFile ("syre-host", "");
    tmp.createDirectory();
    const auto house = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Brokild patches").getChildFile ("Syre");
    const bool houseWas = house.exists();
    {
    std::printf ("SYRE host harness%s\n\n", fault >= 0 ? " (with a fault put in)" : "");

    say ("an instrument: MIDI in, stereo out, its latency told");
    {
        auto p = make();
        CHECK (p->acceptsMidi() && ! p->producesMidi() && p->getTotalNumOutputChannels() == 2 && p->hasEditor(), "it is not a stereo instrument with an editor");
        auto e = std::make_unique<sy::Engine>(); e->prepare (SR);
        CHECK (p->getLatencySamples() == e->latency() && e->latency() == 16, "latency told: " + juce::String (p->getLatencySamples()));
        p->prepareToPlay (96000.0, 256); e->prepare (96000.0);
        CHECK (p->getLatencySamples() == e->latency(), "latency at 96 k");
        //  an impulse-like start: the first sound of a note comes `latency` samples after the note
        auto q = make(); const Buf a = play (*q, 4800, 256, { { 1000, on (45, 1.f) } }); int first = -1; for (int i = 0; i < 4800 && first < 0; ++i) if (std::abs (a.getSample (0, i)) > 1e-6f) first = i;
        CHECK (first >= 1000 && first <= 1000 + q->getLatencySamples() + 16, "the first sample of a note at 1000 is at " + juce::String (first));
    }

    say ("what a host is offered: 62 at most with Bypass, and the right ones");
    {
        auto p = make();
        juce::StringArray offered, all; int hidden = 0;
        for (auto* q : p->getParameters()) { all.add (q->getName (64)); if (q->isAutomatable()) offered.add (q->getName (64)); else ++hidden; }
        std::printf ("     %d offered + Bypass, %d kept to the plug-in\n", offered.size(), hidden);
        CHECK (offered.size() + 1 <= 62, "too many for Ableton Live");
        int stage = 0;
        for (int i = 0; i < sy::NUM_PARAMS; ++i)
        {
            const bool want = (sy::spec (i).flags & sy::F_STAGE) != 0; stage += want;
            CHECK (offered.contains (Proc::hostName (i)) == (fault == 0 && i == 3 ? ! want : want), juce::String (sy::spec (i).name) + (want ? " is not offered" : " is offered"));
        }
        CHECK (offered.size() == stage + 6 && all.size() == sy::NUM_PARAMS + 6 && offered.contains ("SOUND"), juce::String (offered.size()) + " offered for " + juce::String (stage) + " in the table, SOUND and 5 macros");
        for (int i = 1; i <= 5; ++i) CHECK (offered.contains ("BWFX MACRO " + juce::String (i)), "a rack macro is missing");
        const char* first[] = { "CUTOFF", "RESONANCE", "ENV MOD", "DECAY", "ACCENT", "WAVE", "TUNE", "DIRT" };
        CHECK (offered.contains ("ACCENT LANE") && offered.contains ("DISTANCE LANE") && offered.contains ("DISTANCE WILD"), "the lanes are not told from the knobs of the same name");
        for (int i = 0; i < 8; ++i) CHECK (offered[i] == first[i], juce::String ("place ") + juce::String (i + 1) + " is " + offered[i]);
        for (int i = 0; i < offered.size(); ++i) CHECK (all[i] == offered[i], "a hidden parameter stands among the offered ones: " + all[i]);
        juce::StringArray u (all); u.removeDuplicates (false); CHECK (u.size() == all.size(), "two parameters share a name");
        for (auto& nm : all) CHECK (! nm.contains ("303"), "a name that must not be there: " + nm);
        auto* c = p->apvts.getParameter ("slidet"); CHECK (c->getText (c->convertTo0to1 (60.f), 32) == "60 ms", "SLIDE TIME reads " + c->getText (c->convertTo0to1 (60.f), 32));
        auto* d = p->apvts.getParameter ("engine"); CHECK (d->getText (d->convertTo0to1 (8.f), 32) == "SUPERNOVA", "DIRT ENGINE reads " + d->getText (d->convertTo0to1 (8.f), 32));
        for (int i = 0; i < sy::NUM_PARAMS; ++i) for (float n : { 0.f, 0.27f, 0.7f, 1.f })
        {
            auto* q = p->apvts.getParameter (sy::spec (i).id); q->setValueNotifyingHost (n);
            const float want = sy::normToValue (i, n), got = val (*p, sy::spec (i).id);
            if (std::abs (want - got) > 1e-4f * juce::jmax (1.f, std::abs (want))) CHECK (false, juce::String (sy::spec (i).id) + " at " + juce::String (n) + " is " + juce::String (got) + ", the engine says " + juce::String (want));
        }
    }

    say ("silent until played; opens on a PLAIN sound");
    {
        auto p = make();
        CHECK (peak (play (*p, 24000, 256), 0, 24000) == 0.f, "a new instance makes sound");
        const auto& s = sy::factorySound (sy::DEFAULT_SOUND);
        CHECK (juce::String (s.group) == "PLAIN" && p->currentSoundName() == s.name, "it opens on " + p->currentSoundName());
        for (auto& sv : s.values) CHECK (std::abs (val (*p, sv.id) - sv.value) < 1e-5f, juce::String (sv.id) + " of the default sound");
        CHECK (p->soundTrimDb() == s.trimDb, "the default sound's level");
    }

    say ("the wrapper adds nothing to the engine's sound; notes and marker keys act on their own sample");
    {
        auto p = make(); p->loadFactory (OLD (7)); play (*p, 4800, 256);
        std::vector<Ev> ev = line (12);
        //  marker keys: ACCENT under note 2 (a little before it), SLIDE with note 4 at the same instant, OCTAVE DOWN under 6, HOLD LANES under 8-9
        ev.push_back ({ 500 + 2 * 6000 - 40, on (sy::M_ACCENT, 1.f) }); ev.push_back ({ 500 + 2 * 6000 + 900, off (sy::M_ACCENT) });
        ev.push_back ({ 500 + 4 * 6000, on (sy::M_SLIDE, 1.f) });       ev.push_back ({ 500 + 4 * 6000 + 900, off (sy::M_SLIDE) });
        ev.push_back ({ 500 + 6 * 6000 - 3, on (sy::M_OCTDOWN, 1.f) }); ev.push_back ({ 500 + 6 * 6000 + 900, off (sy::M_OCTDOWN) });
        ev.push_back ({ 500 + 8 * 6000 - 3, on (sy::M_HOLD, 1.f) });    ev.push_back ({ 500 + 9 * 6000 + 900, off (sy::M_HOLD) });
        std::stable_sort (ev.begin(), ev.end(), [] (const Ev& x, const Ev& y) { return x.at < y.at; });
        const int N = 500 + 13 * 6000;
        auto ev2 = ev; if (fault == 1) for (auto& e : ev2) if (e.m.isNoteOn() && e.m.getNoteNumber() >= 12) { e.at += 3; break; }
        const Buf a = play (*p, N, 333, ev2), b = bare (*p, N, ev, p->soundTrimDb());
        const float d = diff (a, b);
        std::printf ("     greatest difference from the bare engine %.2e, peak %.3f, %ld lane steps for 12 notes (2 under HOLD)\n", d, peak (a, 0, N), (long) p->engine().meter().noteCount);
        CHECK (d < 1e-6f, "the plug-in does not sound like the engine: " + juce::String (d));
        CHECK (peak (a, 0, 500) == 0.f && peak (a, 500, 400) > 0.005f, "the first note did not start where it was put");
        CHECK (peak (a, 0, N) > 0.2f, "hardly any sound");
        CHECK (p->engine().meter().noteCount == 10, "the marker keys moved the lanes, or HOLD LANES did not hold them: " + juce::String ((int) p->engine().meter().noteCount));
        auto q = make (64); q->loadFactory (OLD (7)); play (*q, 4800, 256); const Buf c = play (*q, N, 4096, ev);
        CHECK (diff (a, c) < 1e-6f || fault == 1, "blocks of 333 and blocks 64 times the announced size sound different: " + juce::String (diff (a, c)));
        //  and without the markers it is another sound: they did something
        auto r = make(); r->loadFactory (OLD (7)); play (*r, 4800, 256); const Buf plain = play (*r, N, 333, line (12)); CHECK (diff (a, plain) > 0.05f, "the marker keys changed nothing");
    }

    say ("the 62 factory sounds: each loads exactly, plays, stays under the ceiling and dies away");
    {
        auto p = make(); float top = 0; juce::StringArray groups;
        CHECK (sy::numSounds() == 62 && sy::numLaneSets() == 8, juce::String (sy::numSounds()) + " sounds and " + juce::String (sy::numLaneSets()) + " lane sets");
        for (int i = 0; i < sy::numSounds(); ++i)
        {
            const auto& s = sy::factorySound (i); groups.addIfNotAlreadyThere (s.group);
            p->setParamById ("volume", -4.f, false); p->loadFactory (fault == 2 && i == 5 ? 4 : i); play (*p, 4800, 256);
            std::vector<bool> named ((size_t) sy::NUM_PARAMS, false);
            for (auto& sv : s.values) { const int k = sy::findParam (sv.id); CHECK (k >= 0, juce::String (s.name) + " names an unknown parameter " + sv.id); if (k < 0) continue; named[(size_t) k] = true;
                CHECK (std::abs (val (*p, sv.id) - sv.value) < juce::jmax (1e-5f, 2e-6f * std::abs (sv.value)), juce::String (s.name) + ": " + sv.id + " is " + juce::String (val (*p, sv.id))); }
            for (int k = 0; k < sy::NUM_PARAMS; ++k) if (! named[(size_t) k] && ! (sy::spec (k).flags & sy::F_NOSTORE)) CHECK (val (*p, sy::spec (k).id) == sy::spec (k).def, juce::String (s.name) + ": " + sy::spec (k).id + " is not at its default");
            CHECK (val (*p, "volume") == -4.f, "a factory sound moved the player's VOLUME");
            auto e = std::make_unique<sy::Engine>(); e->prepare (SR); e->setState (s.lanes); CHECK (p->lanesText() == juce::String (e->getState()), juce::String (s.name) + ": the lanes are not the sound's");
            CHECK (p->soundTrimDb() == s.trimDb && s.trimDb <= sy::TRIM_HI, juce::String (s.name) + ": its level trim");
            CHECK (p->currentSoundName() == s.name, "the name: " + p->currentSoundName());
            p->setParamById ("volume", 0.f, false);
            const Buf a = play (*p, 96000, 256, line (16)); const float k = peak (a, 0, 96000); top = juce::jmax (top, k);
            CHECK (k > 0.1f, juce::String (s.name) + " peaks at " + juce::String (k)); CHECK (std::isfinite (k) && k <= 1.0f, juce::String (s.name) + " is over the ceiling: " + juce::String (k));
            p->handleUiMessage (msg ({ { "k", "allOff" } }));
        }
        std::printf ("     %d sounds in %d groups, loudest sample %.3f\n", sy::numSounds(), groups.size(), top);
        CHECK (groups.size() == 6 && OLD (6) > 20 && OLD (0) == 0 && OLD (1) == 1, "not six groups with the first twelve at their head");
        play (*p, (int) SR * 6, 256); CHECK (peak (play (*p, 4800, 256), 0, 4800) == 0.f, "something still sounds 6 s after ALL OFF");
    }

    say ("changing the sound over a ringing note makes no step");
    {
        auto p = make(); p->loadFactory (OLD (4)); play (*p, 9600, 256);
        play (*p, 12000, 256, { { 0, on (33) } }); if (fault != 3) p->loadFactory (OLD (2)); else p->setParamById ("cutoff", 0.9f, false); const Buf b = play (*p, 24000, 256);
        float low = 1; for (int i = 0; i + 240 < 4800; i += 48) low = juce::jmin (low, peak (b, i, 240));
        CHECK (low < 1e-4f, "it does not pass through silence: " + juce::String (low));
        CHECK (peak (b, 9600, 14400) > 0.02f, "the held note does not go on with the new sound");
        juce::String w; auto q = make(); q->loadFactory (OLD (2)); play (*q, 2400, 256); CHECK (sameSound (*p, *q, w), w + " differs after the change");
        for (int i = 0; i < sy::NUM_PARAMS; ++i) CHECK (std::abs (p->engine().paramValue (i) - val (*p, sy::spec (i).id)) < 1e-5f, juce::String (sy::spec (i).id) + " never reached the engine");
        for (int l = 0; l < sy::NUM_LANES; ++l) CHECK (p->engine().lane (l).len == q->engine().lane (l).len && p->engine().lane (l).seed == q->engine().lane (l).seed, "a lane never reached the engine");
        //  and so for every one of the sounds, each changed to the next over a ringing note
        float worst = 0; juce::String at;
        for (int i = 0; i < sy::numSounds(); ++i) {
            auto r = make(); r->loadFactory (i); play (*r, 4800, 256); play (*r, 12000, 256, { { 0, on (33) } }); r->loadFactory ((i + 1) % sy::numSounds()); const Buf c = play (*r, 9600, 256);
            float lo = 1; for (int k = 0; k + 240 < 4800; k += 48) lo = juce::jmin (lo, peak (c, k, 240)); if (lo > worst) { worst = lo; at = sy::factorySound (i).name; }
        }
        std::printf ("     all %d changes: the quietest 5 ms after a change is at most %.6f (%s)\n", sy::numSounds(), worst, at.toRawUTF8());
        CHECK (worst < 1e-4f, "a change of sound does not pass through silence after " + at + ": " + juce::String (worst));
    }

    say ("the pedal, the wheel and ALL OFF");
    {
        auto p = make(); p->loadFactory (OLD (0)); play (*p, 4800, 256);
        const Buf a = play (*p, 48000, 256, { { 0, juce::MidiMessage::controllerEvent (1, 64, 127) }, { 10, on (40) }, { 4800, off (40) } });
        CHECK (peak (a, 30000, 8000) > 0.005f, "the pedal does not hold the note");
        if (fault != 4) p->handleUiMessage (msg ({ { "k", "allOff" } }));
        play (*p, (int) SR * 4, 256); CHECK (peak (play (*p, 4800, 256), 0, 4800) == 0.f, "ALL OFF left the note sounding");
        play (*p, 9600, 256, { { 0, on (40) }, { 4800, off (40) } }); play (*p, (int) SR * 4, 256); CHECK (peak (play (*p, 4800, 256), 0, 4800) == 0.f, "ALL OFF kept the pedal down: the next note never ends");
        for (int cc : { 120, 123 }) { play (*p, 4800, 256, { { 0, juce::MidiMessage::controllerEvent (1, 64, 127) }, { 10, on (40) }, { 4000, juce::MidiMessage::controllerEvent (1, cc, 0) } }); play (*p, (int) SR * 4, 256); CHECK (peak (play (*p, 4800, 256), 0, 4800) == 0.f, "controller " + juce::String (cc) + " does not stop the note"); }
        auto crossings = [] (const Buf& b) { int n = 0; float lp = 0, was = 0; for (int i = 0; i < b.getNumSamples(); ++i) { lp += 0.02f * (b.getSample (0, i) - lp); if (was <= 0 && lp > 0) ++n; was = lp; } return n; };
        p->setParamById ("reso", 0.f, false); p->setParamById ("cutoff", 0.f, false); p->setParamById ("envmod", 0.f, false);
        play (*p, 2400, 256, { { 0, on (45) }, { 2, juce::MidiMessage::pitchWheel (1, 16383) } }); const Buf bent = play (*p, 24000, 256);
        p->handleUiMessage (msg ({ { "k", "allOff" } })); play (*p, (int) SR * 3, 256); play (*p, 2400, 256, { { 0, on (45) } }); const Buf flat = play (*p, 24000, 256);
        std::printf ("     cycles in half a second: %d bent up, %d after ALL OFF\n", crossings (bent), crossings (flat)); CHECK (crossings (bent) > crossings (flat) + 3, "the pitch wheel does nothing, or ALL OFF leaves it bent");
    }

    say ("the state comes back: parameters, lanes, locks, rack, MIDI map, names");
    {
        auto p = make(); p->loadFactory (OLD (8));
        juce::Random r (7); for (int i = 0; i < sy::NUM_PARAMS; ++i) p->setParamById (sy::spec (i).id, sy::normToValue (i, r.nextFloat()), false);
        const juce::String lanes = "syre-lanes 1\nACCENT 5 77 | 1 0 0 1 0 | |\nPLACE 3 9 | -1 0.25 1 | 0.5 -0.75 1 |\nDISTANCE 9 4 | 0 0.1 0.2 0.3 0.4 0.5 0.6 0.7 1 | |\nFILTER 2 3 | 2 4 | 0.5 -0.5 | 0.25 -1\n";
        p->setLanesText (lanes, true); p->laneLocks = 0x45;
        p->bwfxRack.setEnabled (7, true); p->bwfxRack.setParam (7, 1, 430.f); p->midiLearn.bind (21, p->ids.indexOf ("cutoff")); p->midiLearn.bind (74, p->ids.indexOf ("soft"));
        if (auto* m = p->apvts.getParameter ("bwfx_macro3")) m->setValueNotifyingHost (0.35f);
        juce::MemoryBlock mb; p->getStateInformation (mb);
        auto q = make(); play (*q, 4800, 256); if (fault != 5) q->setStateInformation (mb.getData(), (int) mb.getSize()); play (*q, 4800, 256); juce::String w;
        CHECK (sameSound (*p, *q, w), w + " did not come back"); CHECK (q->lanesText().contains ("ACCENT 5 77 | 1 0 0 1 0") && q->lanesText().contains ("DISTANCE 9 4 | 0 0.1 0.2 0.3 0.4 0.5 0.6 0.7 1") && q->lanesText().contains ("FILTER 2 3 | 2 4 | 0.5 -0.5 | 0.25 -1"), "the lanes came back as\n" + q->lanesText());
        CHECK (q->laneLocks == 0x45, "the locks of the seeds"); CHECK (q->engine().lane (sy::L_DIST).len == 9 && q->engine().lane (sy::L_ACCENT).seed == 77 && q->engine().lane (sy::L_FILTER).c[1] == -1.f, "the lanes that came back never reached the engine");
        CHECK (p->bwfxRack.toJson() == q->bwfxRack.toJson(), "the rack did not come back"); CHECK (q->bwfxRack.getEnabled (7) && std::abs (q->bwfxRack.getParam (7, 1) - 430.f) < 0.01f, "the ECHO in the rack");
        CHECK (q->midiLearn.toString (q->ids) == "21=cutoff,74=soft", "the MIDI map: " + q->midiLearn.toString (q->ids)); CHECK (q->currentSoundName() == sy::factorySound (OLD (8)).name, "the name: " + q->currentSoundName());
        CHECK (std::abs (q->apvts.getRawParameterValue ("bwfx_macro3")->load() - 0.35f) < 1e-4f, "a macro did not come back"); CHECK (q->soundTrimDb() == p->soundTrimDb(), "the sound's level");
        for (int i = 0; i < sy::NUM_PARAMS; ++i) CHECK (std::abs (q->engine().paramValue (i) - val (*q, sy::spec (i).id)) < 1e-5f, juce::String (sy::spec (i).id) + " never reached the engine");
        q->setStateInformation ("nonsense", 8); CHECK (sameSound (*p, *q, w), "a broken state changed " + w);
        //  the state is taken before the engine is prepared, as some hosts do
        auto z = std::make_unique<Proc>(); z->patchFolderOverride = tmp.getChildFile ("patches"); z->setStateInformation (mb.getData(), (int) mb.getSize()); z->setPlayConfigDetails (0, 2, SR, 256); z->prepareToPlay (SR, 256); play (*z, 512, 256);
        CHECK (sameSound (*p, *z, w) && z->engine().lane (sy::L_DIST).len == 9, "a state given before prepareToPlay is lost: " + w);
    }

    say ("MIDI learn: the next controller binds, moves its parameter, and is kept from the pedal");
    {
        auto p = make(); p->handleUiMessage (msg ({ { "k", "learn" }, { "id", "soft" }, { "on", true } }));
        play (*p, 512, 256, { { 0, juce::MidiMessage::controllerEvent (1, 64, 90) }, { 20, juce::MidiMessage::controllerEvent (1, 30, 127) } }); CHECK (std::abs (val (*p, "soft") - 1.f) < 1e-4f, "the controller did not move SOFT START");
        play (*p, 512, 256, { { 0, juce::MidiMessage::controllerEvent (1, 30, 0) } }); CHECK (val (*p, "soft") == 0.f, "nor back"); CHECK (p->midiLearn.map[64].load() == -1, "the pedal was bound");
        p->handleUiMessage (msg ({ { "k", "unlearn" }, { "id", "soft" } })); play (*p, 512, 256, { { 0, juce::MidiMessage::controllerEvent (1, 30, 127) } }); CHECK (val (*p, "soft") == 0.f, "it was not forgotten");
    }

    const auto cc = [] (int ch, int c, int v) { return juce::MidiMessage::controllerEvent (ch, c, v); };
    const auto learn = [] (Proc& p, const char* id, bool on = true) { p.handleUiMessage (msg ({ { "k", "learn" }, { "id", id }, { "on", on } })); };

    say ("MIDI learn, every control: armed, the next controller binds, the value follows over its whole range, engine and panel with it");
    {
        auto p = make(); std::map<juce::String, int> n; juce::var told, echo; p->emitToUi = [&] (const juce::String& k, const juce::var& v) { ++n[k]; if (k == "ccmap") told = v; if (k == "hostParam") echo = v; };
        p->handleUiMessage (msg ({ { "k", "ready" } })); p->timerCallback();
        std::vector<int> free; for (int c = 0; c < 128; ++c) if (! p->midiLearn.taken (c)) free.push_back (c);
        CHECK ((int) free.size() >= sy::NUM_PARAMS && free[0] == 1, "not enough controllers left to learn, or the wheel is not among them: " + juce::String ((int) free.size()));
        int bound = 0, ranged = 0, engineOk = 0, echoed = 0, waiting = 0;
        for (int i = 0; i < sy::NUM_PARAMS; ++i)
        {
            const char* id = sy::spec (i).id; const int c = free[(size_t) i], ch = 1 + (i * 5) % 16; auto* prm = p->apvts.getParameter (id);
            learn (*p, id); p->timerCallback(); const bool w = told.getProperty ("learn", "").toString() == id; waiting += w; CHECK (w, juce::String (id) + ": the panel is not told that it waits");
            bool all = true, eng = true, ech = true;
            for (int v : { 127, 0, 64, 127, 0 })
            {
                const float before = val (*p, id); echo = juce::var(); play (*p, 512, 256, { { 3, cc (ch, fault == 9 && i == 17 ? c + 1 : c, v) } }); p->timerCallback();
                const float want = prm->convertFrom0to1 (v == 64 && sy::spec (i).lo == -sy::spec (i).hi ? 0.5f : (float) v / 127.f), got = val (*p, id), tol = juce::jmax (1e-5f, 2e-6f * std::abs (want));
                if (std::abs (got - want) > tol || (v == 0 && std::abs (got - sy::spec (i).lo) > tol) || (v == 127 && std::abs (got - sy::spec (i).hi) > tol)) { all = false; CHECK (false, juce::String (id) + ": controller at " + juce::String (v) + " gives " + juce::String (got) + ", not " + juce::String (want)); }
                if (std::abs (p->engine().paramValue (i) - got) > tol) eng = false;
                if (got != before && (! echo.hasProperty (id) || std::abs ((float) echo.getProperty (id, -99) - got) > juce::jmax (1e-4f, 1e-5f * std::abs (got)))) ech = false;
            }
            const bool b = p->midiLearn.map[(size_t) c].load() == i && (int) told.getProperty ("map", juce::var()).getProperty (id, -1) == c && told.getProperty ("learn", "x").toString().isEmpty();
            bound += b; ranged += all; engineOk += eng; echoed += ech;
            CHECK (b, juce::String (id) + ": not bound to CC " + juce::String (c) + ", or the panel is not told"); CHECK (eng, juce::String (id) + ": the engine does not follow the controller"); CHECK (ech, juce::String (id) + ": the panel gets no echo of the controller's move");
        }
        std::printf ("     %d parameters: %d waited visibly, %d bound, %d over the whole range (0, 64, 127; first and last choice), %d followed by the engine, %d echoed to the panel\n", sy::NUM_PARAMS, waiting, bound, ranged, engineOk, echoed);
        CHECK (juce::StringArray::fromTokens (p->midiLearn.toString (p->ids), ",", "").size() == sy::NUM_PARAMS, "all of them are not bound at once");
        //  the sound follows: the same note with the controller at both ends
        auto q = make(); q->midiLearn.bind (20, q->ids.indexOf ("cutoff")); q->midiLearn.bind (21, q->ids.indexOf ("volume"));
        play (*q, 4800, 256, { { 0, cc (1, 20, 0) } }); const Buf lo = play (*q, 24000, 256, { { 0, on (33) }, { 12000, off (33) } }); play (*q, 48000, 256);
        play (*q, 4800, 256, { { 0, cc (16, 20, 127) } }); const Buf hi = play (*q, 24000, 256, { { 0, on (33) }, { 12000, off (33) } }); play (*q, 48000, 256);
        double hl = 0, hh = 0; for (int k = 1; k < 24000; ++k) { hl += std::pow (lo.getSample (0, k) - lo.getSample (0, k - 1), 2); hh += std::pow (hi.getSample (0, k) - hi.getSample (0, k - 1), 2); }
        CHECK (hh > 4 * hl && hl > 0, "CUTOFF by controller is not heard: " + juce::String (hh / juce::jmax (1e-12, hl)));
        play (*q, 4800, 256, { { 0, cc (1, 21, 0) } }); const float quiet = peak (play (*q, 24000, 256, { { 0, on (33) }, { 12000, off (33) } }), 0, 24000); play (*q, 48000, 256);
        play (*q, 4800, 256, { { 0, cc (1, 21, 127) } }); const float loud = peak (play (*q, 24000, 256, { { 0, on (33) }, { 12000, off (33) } }), 0, 24000);
        std::printf ("     CUTOFF by controller: %.1f times the high end; VOLUME by controller: peak %.4f against %.4f\n", hh / juce::jmax (1e-12, hl), quiet, loud); CHECK (loud > 10 * quiet, "VOLUME by controller is not heard");
    }

    say ("the MIDI map survives: other sounds, lane sets, your own sounds, undo, the window closed and opened, the project saved and loaded");
    {
        auto p = make(); p->emitToUi = [] (const juce::String&, const juce::var&) {}; p->handleUiMessage (msg ({ { "k", "ready" } }));
        p->midiLearn.bind (20, p->ids.indexOf ("cutoff")); p->midiLearn.bind (1, p->ids.indexOf ("reso")); p->midiLearn.bind (75, p->ids.indexOf ("la_amt")); const auto map = p->midiLearn.toString (p->ids);
        CHECK (map == "1=reso,20=cutoff,75=la_amt", "the map: " + map);
        const auto still = [&] (Proc& x, const char* after) { const bool same = x.midiLearn.toString (x.ids) == map; play (x, 512, 256, { { 0, cc (2, 20, 127) }, { 1, cc (2, 1, 0) } }); const bool a = std::abs (val (x, "cutoff") - 1.f) < 1e-5f && val (x, "reso") < 1e-5f; play (x, 512, 256, { { 0, cc (2, 20, 0) }, { 1, cc (2, 1, 127) } }); const bool b = val (x, "cutoff") < 1e-5f && std::abs (val (x, "reso") - 1.f) < 1e-5f;
                                                            CHECK (same && a && b, juce::String ("the map is lost or dead after ") + after + ": " + x.midiLearn.toString (x.ids)); };
        still (*p, "nothing");
        for (int i = 0; i < sy::numSounds(); ++i) { p->loadFactory (i); if (fault == 10 && i == 30) p->midiLearn.clear(); } still (*p, "all 62 factory sounds");
        p->handleUiMessage (msg ({ { "k", "factory" }, { "i", OLD (6) } })); still (*p, "a sound chosen on the panel");
        for (int i = 0; i < sy::numLaneSets(); ++i) p->loadFactoryLaneSet (i); still (*p, "the lane sets");
        p->saveUserSound ("MAPPED"); p->loadFactory (0); CHECK (p->loadUserSound (p->userSoundFiles()[0]), "the sound of one's own"); still (*p, "a sound of one's own"); CHECK (! p->patchFolder().getChildFile (p->userSoundFiles()[0]).loadFileAsString().contains ("ccmap"), "a sound file carries a MIDI map");
        p->handleUiMessage (msg ({ { "k", "keep" }, { "to", "m1" } })); p->loadFactory (OLD (3)); p->handleUiMessage (msg ({ { "k", "restore" }, { "from", "m1" }, { "to", "m2" } })); CHECK (p->currentSoundName() == "MAPPED", "undo: " + p->currentSoundName()); still (*p, "undo");
        p->emitToUi = nullptr; p->uiClosed(); still (*p, "closing the window"); juce::var told; p->emitToUi = [&] (const juce::String& k, const juce::var& v) { if (k == "ccmap") told = v; }; p->handleUiMessage (msg ({ { "k", "hello" } })); p->handleUiMessage (msg ({ { "k", "ready" } })); p->timerCallback(); p->timerCallback();
        CHECK ((int) told.getProperty ("map", juce::var()).getProperty ("cutoff", -1) == 20 && (int) told.getProperty ("map", juce::var()).getProperty ("reso", -1) == 1, "a window opened again is not told the map"); still (*p, "opening the window again");
        juce::MemoryBlock mb; p->getStateInformation (mb); auto q = make(); q->setStateInformation (mb.getData(), (int) mb.getSize()); still (*q, "saving and loading the project");
        q->loadFactory (OLD (9)); juce::MemoryBlock m2; q->getStateInformation (m2); auto r = make(); r->midiLearn.bind (50, 3); r->setStateInformation (m2.getData(), (int) m2.getSize()); still (*r, "a second project");
    }

    say ("controllers that cannot be learnt: the panel is told which and why, and goes on waiting; the wheel can be learnt");
    {
        auto p = make(); juce::var told; int tellings = 0; p->emitToUi = [&] (const juce::String& k, const juce::var& v) { if (k == "ccmap") { told = v; ++tellings; } }; p->handleUiMessage (msg ({ { "k", "ready" } })); p->timerCallback();
        if (fault == 11) p->midiLearn.tellRefused = false;
        learn (*p, "decay"); p->timerCallback(); int refusedOk = 0, total = 0;
        for (int c = 0; c < 128; ++c) if (p->midiLearn.taken (c))
        {
            ++total; told = juce::var(); play (*p, 256, 256, { { 0, cc (1, c, 100) } }); p->timerCallback();
            const bool ok = (int) told.getProperty ("refused", -1) == c && told.getProperty ("learn", "").toString() == "decay" && p->midiLearn.map[(size_t) c].load() == -1; refusedOk += ok;
            if (! ok) CHECK (false, "CC " + juce::String (c) + " while armed: the panel is not told, or the learn was dropped");
        }
        std::printf ("     %d reserved controllers (pedal 64, bank 0 and 32, 6, 38, 98-101, 120-127): %d refused aloud with the learn still armed\n", total, refusedOk); CHECK (total == 17 && refusedOk == total, "reserved controllers");
        told = juce::var(); p->timerCallback(); CHECK (! told.hasProperty ("refused"), "the refusal is told more than once");
        play (*p, 256, 256, { { 0, cc (1, 1, 127) } }); p->timerCallback(); CHECK (p->midiLearn.map[1].load() == p->ids.indexOf ("decay") && std::abs (val (*p, "decay") - 2000.f) < 1e-2f, "the mod wheel (CC 1), which Syre has no other use for, cannot be learnt");
        //  not armed: a reserved controller says nothing, and the pedal is still the pedal
        told = juce::var(); play (*p, 256, 256, { { 0, cc (1, 64, 127) } }); p->timerCallback(); CHECK (! told.hasProperty ("refused"), "a pedal with nothing armed is reported");
        auto q = make(); learn (*q, "cutoff"); play (*q, 4800, 256, { { 0, cc (1, 64, 127) }, { 100, on (33) }, { 2400, off (33) } }); const float held = peak (play (*q, 24000, 256), 12000, 12000); play (*q, 256, 256, { { 0, cc (1, 64, 0) } }); const float let = peak (play (*q, 48000, 256), 36000, 12000);
        CHECK (held > 0.01f && let < 1e-4f, "the pedal does not hold while a learn is armed: " + juce::String (held) + ", " + juce::String (let));
        //  the shared header as other plug-ins have it: nothing freed, nothing told
        MidiLearn old; old.learnIdx = 3; CHECK (old.onCc (1, 46) == -1 && old.onCc (64, 46) == -1 && old.learnIdx.load() == 3 && old.refused.load() == -1 && old.map[1].load() == -1, "the header's old behaviour is not its default");
        juce::StringArray two { "a", "b" }; old.dirty = true; CHECK (! old.takeUpdate (two).hasProperty ("refused") && old.onCc (20, 46) == 3, "the header's old behaviour");
    }

    say ("two controls on one controller, learning again, learning while notes sound, a storm of controllers");
    {
        auto p = make(); learn (*p, "cutoff"); play (*p, 256, 256, { { 0, cc (1, 30, 64) } }); learn (*p, "reso"); play (*p, 256, 256, { { 0, cc (1, 30, 127) } });
        CHECK (p->midiLearn.toString (p->ids) == "30=reso" && std::abs (val (*p, "reso") - 1.f) < 1e-5f && std::abs (val (*p, "cutoff") - 64.f / 127.f) < 1e-5f, "a controller taken by a second control: " + p->midiLearn.toString (p->ids));
        learn (*p, "reso"); play (*p, 256, 256, { { 0, cc (1, 31, 10) } }); CHECK (p->midiLearn.toString (p->ids) == "31=reso", "learning again does not move it: " + p->midiLearn.toString (p->ids));
        play (*p, 256, 256, { { 0, cc (1, 30, 0) } }); CHECK (std::abs (val (*p, "reso") - 10.f / 127.f) < 1e-5f, "the old controller still moves it");
        learn (*p, "reso"); learn (*p, "reso", false); play (*p, 256, 256, { { 0, cc (1, 40, 127) } }); CHECK (p->midiLearn.map[40].load() == -1, "a cancelled learn still binds");
        //  while a note sounds: the same as the host moving the parameter, sample for sample, and no step beyond the note's own
        float worst = 0, own = 0, apart = 0;
        for (const char* id : { "cutoff", "volume", "reso", "drive", "envmod", "tune" })
        {
            auto a = make(), b = make(), c = make(); for (auto* x : { a.get(), b.get(), c.get() }) { x->loadFactory (OLD (0)); x->setParamById (id, x == c.get() ? sy::spec (a->ids.indexOf (id)).hi : sy::spec (a->ids.indexOf (id)).lo, false); play (*x, 2400, 256); play (*x, 12032, 256, { { 0, on (33) } }); }
            const Buf C = play (*c, 4096 + 256 + 8192, 256);
            learn (*a, id); auto* prm = b->apvts.getParameter (id);
            const Buf before = play (*a, 4096, 256); play (*b, 4096, 256);
            Buf A = play (*a, 256, 256, { { 0, cc (1, 44, 127) } }), B = play (*b, 256, 256); if (fault != 12) prm->setValueNotifyingHost (1.f);
            const Buf A2 = play (*a, 8192, 256), B2 = play (*b, 8192, 256); apart = juce::jmax (apart, diff (A, B), diff (A2, B2));
            float st = 0, was = 0; for (int k = 1; k < 8192; ++k) st = juce::jmax (st, std::abs (A2.getSample (0, k) - A2.getSample (0, k - 1))); for (int k = 1; k < 4096; ++k) was = juce::jmax (was, std::abs (before.getSample (0, k) - before.getSample (0, k - 1))); for (int k = 1; k < C.getNumSamples(); ++k) was = juce::jmax (was, std::abs (C.getSample (0, k) - C.getSample (0, k - 1)));
            std::printf ("       %-7s largest step %.4f; the note's own before and with the control already there %.4f\n", id, st, was); worst = juce::jmax (worst, st / juce::jmax (1e-6f, was)); own = juce::jmax (own, was);
            CHECK (std::isfinite (st) && peak (A2, 0, 8192) <= 1.f, juce::String (id) + " learnt in a note: out of bounds");
        }
        std::printf ("     learnt in a sounding note, six controls thrown from one end to the other: %.2g apart from the host making the same move; largest step %.2f times the note's own (before the move, or held with the control already at its end)\n", apart, worst);
        CHECK (apart < 1e-6f, "a controller's move is not the host's move: " + juce::String (apart)); CHECK (worst < 20.f, "a step " + juce::String (worst) + " times the note's own");      // the step is the engine's own answer to the move (RESONANCE thrown open rings up); what is checked is that a controller adds nothing to it
        //  a storm
        auto s = make(); s->loadFactory (OLD (7)); juce::Random r (9); float top = 0; bool fin = true;
        for (int b = 0; b < 1500; ++b)
        {
            std::vector<Ev> ev; for (int k = r.nextInt (5); --k >= 0;) ev.push_back ({ r.nextInt (256), cc (1 + r.nextInt (16), r.nextInt (128), r.nextInt (128)) }); if (b % 40 == 0) ev.push_back ({ 0, on (30 + r.nextInt (20)) }); if (b % 40 == 25) ev.push_back ({ 0, juce::MidiMessage::allNotesOff (1) });
            if (r.nextInt (6) == 0) learn (*s, sy::spec (r.nextInt (sy::NUM_PARAMS)).id, r.nextBool()); if (r.nextInt (50) == 0) s->handleUiMessage (msg ({ { "k", "unlearn" }, { "id", sy::spec (r.nextInt (sy::NUM_PARAMS)).id } })); if (b % 100 == 0) s->timerCallback();
            const Buf o = play (*s, 256, 256, ev); const float k = peak (o, 0, 256); top = juce::jmax (top, k); fin = fin && std::isfinite (k);
        }
        int n = 0; for (int c = 0; c < 128; ++c) { const int i = s->midiLearn.map[(size_t) c].load(); if (i >= 0) { ++n; for (int d = c + 1; d < 128; ++d) CHECK (s->midiLearn.map[(size_t) d].load() != i, "one control on two controllers after the storm"); CHECK (! s->midiLearn.taken (c), "a reserved controller was bound"); } }
        std::printf ("     a storm of 1500 blocks: %d controls bound at the end, loudest sample %.3f\n", n, top); CHECK (fin && top <= 1.f && n > 5, "the storm: " + juce::String (top));
    }

    say ("a stranger's PC: the first start with empty folders, four at once, and memory over 3000 changes of sound");
    {
        const auto was = tmp.getChildFile ("patches"); was.deleteRecursively(); tmp.getChildFile ("Syre.settings").deleteFile();
        auto p = make(); juce::var init; p->emitToUi = [&] (const juce::String& k, const juce::var& v) { if (k == "initialState") init = v; }; for (int i = 0; i < 6; ++i) p->timerCallback();
        CHECK (init.isObject() && init.getProperty ("build", "").toString() == SY_BUILD_ID && p->userSoundFiles().isEmpty() && p->currentSoundName() == "FIRST PRESSING", "the first start: " + p->currentSoundName());
        CHECK (peak (play (*p, 24000, 256, { { 0, on (33) } }), 0, 24000) > 0.05f, "the first start is silent"); CHECK (! p->loadUserSound ("x.json") && p->saveUserSound ("FIRST") && p->userSoundFiles().size() == 1, "saving into a folder that was not there");
        std::vector<std::unique_ptr<Proc>> four; for (int i = 0; i < 4; ++i) { four.push_back (make()); four.back()->loadFactory (i * 15 + 2); four.back()->midiLearn.bind (20 + i, i); } bool own = true;
        for (int i = 0; i < 4; ++i) { const float k = peak (play (*four[(size_t) i], 24000, 256, line (4)), 0, 24000); own = own && k > 0.05f && k <= 1.f && four[(size_t) i]->currentSoundName() == sy::factorySound (i * 15 + 2).name && four[(size_t) i]->midiLearn.toString (p->ids).startsWith (juce::String (20 + i) + "="); }
        CHECK (own, "four at once do not keep to themselves");
        auto m = make(); juce::Random r (3); std::vector<juce::MemoryBlock> leak; double at500 = 0;
        for (int i = 0; i < 3000; ++i) { m->loadFactory (r.nextInt (sy::numSounds())); if (i % 7 == 0) m->loadFactoryLaneSet (r.nextInt (sy::numLaneSets())); if (i % 11 == 0) { juce::MemoryBlock mb; m->getStateInformation (mb); m->setStateInformation (mb.getData(), (int) mb.getSize()); } if (i % 5 == 0) play (*m, 512, 256, { { 0, on (33) }, { 300, off (33) } });
            if (fault == 13 && i > 500) leak.emplace_back (4096, true); if (i == 500) at500 = privateMb(); }
        const double end = privateMb(); std::printf ("     memory after 500 changes of sound %.1f MB, after 3000 %.1f MB\n", at500, end); CHECK (end - at500 < 4.0, "memory grows with changes of sound: " + juce::String (end - at500) + " MB");
        was.deleteRecursively(); tmp.getChildFile ("Syre.settings").deleteFile();
    }

    say ("after the check of 261231.3: typed values in the host, the tail, a controller's middle, undo far back, names that share a file, a deleted sound");
    {
        auto p = make(); const auto typed = [&] (const char* id, const char* text) { auto* q = p->apvts.getParameter (id); return q->convertFrom0to1 (q->getValueForText (text)); };
        struct T { const char* id; const char* text; float want; }; int bad = 0; juce::String which;
        for (const T& t : { T { "cutoff", "50 %", .5f }, T { "cutoff", "50", .5f }, T { "decay", "25 %", -1 }, T { "decay", "250 ms", 250 }, T { "decay", "1.2 s", 1200 }, T { "la_amt", "10 %", .1f }, T { "tune", "+7 st", 7 }, T { "tune", "-0.5 st", -.5f }, T { "volume", "-3 dB", -3 }, T { "volume", "OFF", -36 },
                            T { "accvel", "OFF", 128 }, T { "accvel", "90", 90 }, T { "bendrange", "12 st", 12 }, T { "engine", "ION DRIVE", 2 }, T { "restart", "4 BARS", 4 }, T { "notelen", "AS PLAYED", 0 }, T { "slidet", "120 ms", 120 }, T { "replies", "3", 3 } })
        {
            const float got = typed (t.id, fault == 14 && juce::String (t.id) == "cutoff" ? "5000" : t.text), want = t.want < 0 && juce::String (t.id) == "decay" ? p->apvts.getParameter (t.id)->convertFrom0to1 (p->apvts.getParameter (t.id)->getDefaultValue()) : t.want;      // "25 %" is no time: it stays where it was (the default)
            if (std::abs (got - want) > 1e-3f * juce::jmax (1.f, std::abs (want))) { ++bad; which << " " << t.id << " \"" << t.text << "\" gives " << got; }
        }
        CHECK (bad == 0, "typed into the host's value field:" + which);
        //  every parameter, what it shows is read back as itself
        int back = 0; for (int i = 0; i < sy::NUM_PARAMS; ++i) { auto* q = p->apvts.getParameter (sy::spec (i).id); for (float n : { 0.f, 0.25f, 0.5f, 0.77f, 1.f }) { const auto t = q->getText (n, 64); if (q->getText (q->getValueForText (t), 64) != t) { ++back; if (back < 4) which << " " << sy::spec (i).id << " " << t; } } }
        CHECK (back == 0, "what a parameter shows is not read back as the same:" + which);
        for (int m = 1; m <= 5; ++m) if (auto* q = p->apvts.getParameter (bwfx_juce::macroParamId (m - 1))) CHECK (std::abs (q->getValueForText ("50 %") - 0.5f) < 1e-4f, "a rack macro typed as 50 %: " + juce::String (q->getValueForText ("50 %")));
        //  the tail a host is told
        const double t0 = p->getTailLengthSeconds(); p->setParamById ("reply", 1.f, false); p->setParamById ("replytime", 5.f, false); p->setParamById ("replies", 4.f, false); play (*p, 512, 256); const double t1 = p->getTailLengthSeconds();
        CHECK (t0 == 4.0 && t1 >= (fault == 15 ? 99.0 : 12.0), "the tail told to the host: " + juce::String (t0) + " s, and with four replies a bar apart " + juce::String (t1) + " s");
        //  a controller at 64 on TUNE is the middle exactly
        auto q = make(); q->midiLearn.bind (20, q->ids.indexOf ("tune")); q->midiLearn.bind (21, q->ids.indexOf ("cutoff")); play (*q, 256, 256, { { 0, cc (1, 20, 100) } }); play (*q, 256, 256, { { 0, cc (1, 20, 64) }, { 1, cc (1, 21, 64) } });
        CHECK (val (*q, "tune") == 0.f && std::abs (val (*q, "cutoff") - 64.f / 127.f) < 1e-6f, "controller value 64 on TUNE gives " + juce::String (val (*q, "tune"), 4) + " st (0 wanted), on CUTOFF " + juce::String (val (*q, "cutoff"), 4));
        play (*q, 256, 256, { { 0, cc (1, 20, 0) } }); const float lo = val (*q, "tune"); play (*q, 256, 256, { { 0, cc (1, 20, 127) } }); CHECK (lo == -12.f && val (*q, "tune") == 12.f, "TUNE by controller does not reach its ends");
        //  undo over more than 60 (and more than 80) changes of sound: the last 80 steps are all still there
        auto u = make(); u->emitToUi = [] (const juce::String&, const juce::var&) {}; u->handleUiMessage (msg ({ { "k", "ready" } })); std::vector<juce::String> names; int lost = 0;
        for (int i = 0; i < 120; ++i) { names.push_back (u->currentSoundName()); u->handleUiMessage (msg ({ { "k", "keep" }, { "to", "a" + juce::String (i) } })); u->handleUiMessage (msg ({ { "k", "factory" }, { "i", (i * 7 + 1) % sy::numSounds() } })); }
        for (int i = 119; i >= (fault == 16 ? 0 : 40); --i) { u->handleUiMessage (msg ({ { "k", "restore" }, { "from", "a" + juce::String (i) }, { "to", "b" + juce::String (i) } })); if (u->currentSoundName() != names[(size_t) i]) ++lost; }
        CHECK (lost == 0, juce::String (lost) + " of the last 80 steps of undo are no longer kept after 120 changes of sound");
        //  two names that come to one file name
        auto s = make(); s->setParamById ("cutoff", 0.11f, false); CHECK (s->saveUserSound ("A/B"), "A/B is not saved"); s->setParamById ("cutoff", 0.77f, false); CHECK (s->saveUserSound ("AB"), "AB is not saved");
        const auto files = s->userSoundFiles(); CHECK (files.size() == 2, "saving AB after A/B leaves " + juce::String (files.size()) + " files: " + files.joinIntoString (","));
        bool both = files.size() == 2; for (auto& fl : files) { auto r = make(); r->loadUserSound (fl); const bool ab = r->currentSoundName() == "A/B"; both = both && std::abs (val (*r, "cutoff") - (ab ? 0.11f : 0.77f)) < 1e-4f; } CHECK (both, "one of A/B and AB was written over the other");
        s->setParamById ("cutoff", 0.5f, false); CHECK (s->saveUserSound ("AB") && s->userSoundFiles().size() == 2, "saving AB again makes a third file");
        //  the sound that is loaded is deleted: what sounds stays, and is no longer called a file
        juce::var snd; s->emitToUi = [&] (const juce::String& k, const juce::var& v) { if (k == "sound") snd = v; }; const auto mine = s->userSoundFiles(); s->loadUserSound (mine[0]); const auto nm = s->currentSoundName(); const float cv = val (*s, "cutoff");
        CHECK (s->deleteUserSound (mine[0]) && s->userSoundFiles().size() == 1 && s->currentSoundName() == nm && val (*s, "cutoff") == cv && snd.getProperty ("file", "x").toString().isEmpty(), "after DELETE of the loaded sound the panel is told of a file that is gone: " + snd.getProperty ("file", "?").toString());
        for (auto& fl : s->userSoundFiles()) s->deleteUserSound (fl); s->patchFolder().getChildFile ("Deleted").deleteRecursively();
        //  the first note after a start or a change of sound begins where it is: no glide in from anywhere
        auto g = make(); g->loadFactory (OLD (0)); g->setParamById ("cutoff", 0.9f, false); g->setParamById ("volume", -20.f, false); g->loadFactory (OLD (5)); play (*g, 2400, 256); play (*g, 256, 256, { { 0, on (45) } });
        CHECK (std::abs (g->engine().meter().pitch - 45.f) < 0.01f, "the first note glides in from " + juce::String (g->engine().meter().pitch, 2)); g->handleUiMessage (msg ({ { "k", "allOff" } }));
    }

    say ("sounds of your own: parameters AND lanes; save, load, the player's volume left alone, delete to a folder");
    {
        auto p = make(); p->loadFactory (OLD (3)); p->setParamById ("drive", 0.123f, false); p->setParamById ("volume", -9.f, false); p->bwfxRack.setEnabled (8, true);
        p->setLanesText ("syre-lanes 1\nOCTAVE 4 31 | 0 -1 0 -2 | |\n", true);
        const auto rack = p->bwfxRack.toJson(); const auto lanes = p->lanesText(); CHECK (p->saveUserSound ("My: first/one"), "it was not saved"); CHECK (! p->saveUserSound ("   "), "a sound without a name was saved");
        const auto files = p->userSoundFiles(); CHECK (files.size() == 1 && p->patchFolder() == tmp.getChildFile ("patches"), "the file is not where it should be: " + files.joinIntoString (","));
        auto q = make(); q->setParamById ("volume", -3.f, false); q->setParamById ("bendrange", 7.f, false); if (fault != 6) CHECK (q->loadUserSound (files[0]), "it was not loaded"); juce::String w;
        CHECK (std::abs (val (*q, "drive") - 0.123f) < 1e-4f, "DIRT did not come back"); CHECK (q->lanesText() == lanes && lanes.contains ("OCTAVE 4 31 | 0 -1 0 -2"), "the lanes did not come back with the sound");
        CHECK (std::abs (val (*q, "volume") + 3.f) < 1e-3f && val (*q, "bendrange") == 7.f, "a sound changed the player's own settings"); CHECK (q->bwfxRack.toJson() == rack, "the rack did not come back with the sound"); CHECK (q->currentSoundName() == "My: first/one", "the name: " + q->currentSoundName());
        CHECK (q->soundTrimDb() == sy::factorySound (OLD (3)).trimDb, "the level it was made at");
        q->loadFactory (OLD (0)); CHECK (! q->bwfxRack.getEnabled (8), "a factory sound kept the rack of the one before"); CHECK (! q->loadUserSound ("..\\..\\secrets.json") && ! q->loadUserSound ("none.json"), "a file outside the folder was read");
        CHECK (p->deleteUserSound (files[0]) && p->userSoundFiles().isEmpty() && p->patchFolder().getChildFile ("Deleted").getNumberOfChildFiles (juce::File::findFiles) == 1, "deleting did not move it to Deleted");
    }

    say ("lane sets: only the lanes; the eight load; a locked seed is kept; files of your own");
    {
        auto p = make(); p->loadFactory (OLD (3)); const float cutoff = val (*p, "cutoff"), drive = val (*p, "drive"); const auto name = p->currentSoundName();
        for (int i = 0; i < sy::numLaneSets(); ++i)
        {
            const auto& s = sy::factoryLaneSet (i); p->loadFactoryLaneSet (i);
            for (auto& sv : s.values) { CHECK (sy::isLaneParam (sv.id), juce::String (s.name) + " sets something that is not a lane's: " + sv.id); CHECK (std::abs (val (*p, sv.id) - sv.value) < 1e-5f, juce::String (s.name) + ": " + sv.id); }
            auto e = std::make_unique<sy::Engine>(); e->prepare (SR); e->setState (s.lanes); CHECK (p->lanesText() == juce::String (e->getState()), juce::String (s.name) + ": the lanes are not the set's");
            CHECK (p->currentLaneSetName() == s.name, "the set's name");
            float any = 0; for (int l = 0; l < sy::NUM_LANES; ++l) { char id[16]; std::snprintf (id, sizeof id, "l%c_amt", "asopdfx"[l]); any += val (*p, id); } CHECK (any > 0.5f, juce::String (s.name) + " switches no lane on");
            const Buf a = play (*p, 96000, 256, line (16)); CHECK (peak (a, 0, 96000) > 0.1f && peak (a, 0, 96000) <= 1.f, juce::String (s.name) + " does not play"); p->handleUiMessage (msg ({ { "k", "allOff" } })); play (*p, 9600, 256);
        }
        CHECK (val (*p, "cutoff") == cutoff && val (*p, "drive") == drive && p->currentSoundName() == name, "a lane set changed the sound itself");
        p->loadFactoryLaneSet (0); p->laneLocks = 1 << sy::L_PLACE; p->setLanesText (p->lanesText().replace ("PLACE 6 14", "PLACE 6 4242"), true); p->loadFactoryLaneSet (2);
        CHECK (p->lanesText().contains ("PLACE 8 4242") && p->lanesText().contains ("DISTANCE 3 17"), "a locked seed was not kept, or an unlocked one was:\n" + p->lanesText()); p->laneLocks = 0;
        p->setParamById ("lx_amt", 0.37f, false); const auto lanes = p->lanesText(); CHECK (p->saveLaneSet ("Round & round"), "the lane set was not saved"); const auto files = p->laneSetFiles(); CHECK (files.size() == 1 && p->userSoundFiles().isEmpty(), "the lane set is not in its own folder");
        const auto v = juce::JSON::parse (p->laneSetFolder().getChildFile (files[0]).loadFileAsString()); auto* o = v.getProperty ("params", {}).getDynamicObject();
        CHECK (o != nullptr && o->getProperties().size() == 15 && ! o->hasProperty ("cutoff"), "a lane set file holds more than the lanes"); CHECK (! p->loadUserSound (files[0]), "a lane set was taken for a sound");
        auto q = make(); q->loadFactory (OLD (4)); const float c4 = val (*q, "cutoff"); q->patchFolderOverride = p->patchFolderOverride; if (fault != 7) CHECK (q->loadLaneSet (files[0]), "the lane set was not loaded");
        CHECK (q->lanesText() == lanes && std::abs (val (*q, "lx_amt") - 0.37f) < 1e-5f && val (*q, "cutoff") == c4 && q->currentSoundName() == sy::factorySound (OLD (4)).name, "the lane set did not come back, or brought more than lanes");
        CHECK (p->deleteLaneSet (files[0]) && p->laneSetFiles().isEmpty(), "deleting a lane set");
    }

    say ("sounds and projects from before: a parameter that is gone is passed over, one that was not there yet is at its default");
    {
        auto p = make(); p->loadFactory (OLD (3)); p->setParamById ("drive", 0.321f, false); p->saveUserSound ("OLD"); const auto f = p->patchFolder().getChildFile ("OLD.json");
        auto v = juce::JSON::parse (f.loadFileAsString()); auto* o = v.getProperty ("params", {}).getDynamicObject(); CHECK (o != nullptr, "the file has no params");
        if (o != nullptr) { o->setProperty ("gone_knob", 9.0); for (auto* gone : { "lx_amt", "after" }) o->removeProperty (gone); v.getDynamicObject()->removeProperty ("lanes"); f.replaceWithText (juce::JSON::toString (v)); }
        auto q = make(); q->setParamById ("lx_amt", 0.8f, false); q->setParamById ("after", 0.9f, false); q->setLanesText ("syre-lanes 1\nACCENT 2 5 | 1 1 | |\n", true);
        CHECK (q->loadUserSound ("OLD.json"), "an old sound is refused"); CHECK (std::abs (val (*q, "drive") - 0.321f) < 1e-4f && val (*q, "lx_amt") == 0.f && val (*q, "after") == 0.f, "an old sound came back wrong");
        { auto e = std::make_unique<sy::Engine>(); e->prepare (SR); CHECK (q->lanesText() == juce::String (e->getState()), "an old sound without lanes does not get the lanes a new instance has"); }
        juce::MemoryBlock m; p->getStateInformation (m); auto xml = juce::AudioProcessor::getXmlFromBinary (m.getData(), (int) m.getSize()); CHECK (xml != nullptr, "no state");
        for (auto* gone : { "lx_amt", "after" }) if (auto* c = xml->getChildByAttribute ("id", gone)) xml->removeChildElement (c, true);
        auto* e = xml->createNewChildElement ("PARAM"); e->setAttribute ("id", "gone_knob"); e->setAttribute ("value", 7.0); xml->removeAttribute ("lanes"); juce::MemoryBlock m2; juce::AudioProcessor::copyXmlToBinary (*xml, m2);
        auto r = make(); r->setParamById ("lx_amt", 0.8f, false); r->setStateInformation (m2.getData(), (int) m2.getSize()); CHECK (std::abs (val (*r, "drive") - 0.321f) < 1e-4f && val (*r, "lx_amt") == 0.f, "an old project came back wrong"); CHECK (peak (play (*r, 12000, 256, { { 0, on (33) } }), 0, 12000) > 0.05f, "an old project does not play");
        f.deleteFile();
    }

    say ("the panel's side: told everything until it answers, echoes, lanes, undo of a sound, the demo riff, closing lets go");
    {
        auto p = make(); std::map<juce::String, int> n; juce::var last, lanesEv, meter; p->emitToUi = [&] (const juce::String& k, const juce::var& v) { ++n[k]; if (k == "hostParam") last = v; if (k == "lanes") lanesEv = v; if (k == "meter") meter = v; };
        for (int i = 0; i < 12; ++i) p->timerCallback(); CHECK (n["initialState"] >= 2, "it was told only " + juce::String (n["initialState"]) + " times"); CHECK (n["meter"] == 0, "the meter was sent to a panel that was not ready");
        p->handleUiMessage (msg ({ { "k", "ready" } })); n.clear(); p->timerCallback(); p->timerCallback(); CHECK (n["initialState"] == 0 && n["hostParam"] == 0, "it goes on repeating itself");
        n.clear(); for (int i = 0; i < 20; ++i) { play (*p, 1600, 256); p->timerCallback(); } CHECK (n["meter"] <= 1, "the meter runs in silence: " + juce::String (n["meter"]));
        p->setParamById ("cutoff", 0.77f, false); n["hostParam"] = 0; p->timerCallback(); CHECK (n["hostParam"] == 1 && std::abs ((float) last.getProperty ("cutoff", 0) - 0.77f) < 1e-4f, "a move of the host does not reach the panel"); CHECK (n["edited"] == 1, "a changed sound is not marked");
        n.clear(); if (fault != 8) p->handleUiMessage (msg ({ { "k", "p" }, { "id", "cutoff" }, { "v", 0.5 } })); else p->setParamById ("cutoff", 0.5f, false); p->timerCallback(); CHECK (std::abs (val (*p, "cutoff") - 0.5f) < 1e-5f && n["hostParam"] == 0, "the panel's own move is sent back to it");
        p->handleUiMessage (msg ({ { "k", "p" }, { "id", "cutoff" }, { "v", std::numeric_limits<double>::quiet_NaN() } })); CHECK (std::abs (val (*p, "cutoff") - 0.5f) < 1e-5f, "a value that is no number was taken");
        //  the lanes from the panel: taken, not echoed; from a sound: told
        n.clear(); p->handleUiMessage (msg ({ { "k", "lanes" }, { "text", "syre-lanes 1\nSLIDE 3 8 | 1 0 1 | |\n" } })); CHECK (p->lanesText().contains ("SLIDE 3 8 | 1 0 1") && n["lanes"] == 0, "the panel's lanes were not taken, or were sent back to it");
        play (*p, 512, 256); CHECK (p->engine().lane (sy::L_SLIDE).len == 3 && p->engine().lane (sy::L_SLIDE).a[2] == 1.f, "the panel's lanes never reached the engine");
        p->handleUiMessage (msg ({ { "k", "lanes" }, { "text", "rubbish" } })); CHECK (p->lanesText().contains ("SLIDE 3 8"), "rubbish was taken for lanes");
        p->handleUiMessage (msg ({ { "k", "keep" }, { "to", "a1" } })); p->handleUiMessage (msg ({ { "k", "factory" }, { "i", OLD (9) } })); CHECK (p->currentSoundName() == sy::factorySound (OLD (9)).name && n["lanes"] == 1 && lanesEv.getProperty ("text", "").toString() == p->lanesText(), "the sound was not changed, or its lanes not told");
        p->handleUiMessage (msg ({ { "k", "restore" }, { "from", "a1" }, { "to", "b1" } })); CHECK (p->currentSoundName() == sy::factorySound (OLD (0)).name && std::abs (val (*p, "cutoff") - 0.5f) < 1e-5f && p->lanesText().contains ("SLIDE 3 8 | 1 0 1"), "undo did not bring the changed sound and its lanes back"); p->handleUiMessage (msg ({ { "k", "restore" }, { "from", "b1" }, { "to", "a1" } })); CHECK (p->currentSoundName() == sy::factorySound (OLD (9)).name, "redo");
        p->handleUiMessage (msg ({ { "k", "laneSet" }, { "i", 2 } })); CHECK (p->currentLaneSetName() == sy::factoryLaneSet (2).name, "the lane set from the panel");
        p->handleUiMessage (msg ({ { "k", "factory" }, { "i", OLD (0) } })); play (*p, 9600, 256);
        p->handleUiMessage (msg ({ { "k", "n" }, { "n", 33 }, { "on", true }, { "vel", 0.9 } })); n.clear(); play (*p, 12000, 256); p->timerCallback(); CHECK (n["meter"] == 1 && (int) meter.getProperty ("note", -1) == 33, "a note from the panel does not reach the meter");
        p->handleUiMessage (msg ({ { "k", "n" }, { "n", 33 }, { "on", false } })); play (*p, 48000, 256);
        //  the demo riff: heard, the host's MIDI untouched, and gone when it stops
        p->handleUiMessage (msg ({ { "k", "demo" }, { "on", true } })); Buf b (2, 512); juce::MidiBuffer mb; float pk = 0; int evs = 0; long steps0 = p->engine().meter().noteCount;
        for (int i = 0; i < 200; ++i) { mb.clear(); p->processBlock (b, mb); pk = juce::jmax (pk, b.getMagnitude (0, 512)); evs += mb.getNumEvents(); }
        CHECK (pk > 0.1f && evs == 0, "the demo riff: peak " + juce::String (pk) + ", " + juce::String (evs) + " events handed to the host"); CHECK (p->engine().meter().noteCount > steps0 || p->engine().meter().noteCount > 10, "the demo riff plays no notes"); CHECK (p->demoPlaying(), "the demo is not running");
        p->emitToUi = nullptr; p->uiClosed(); play (*p, (int) SR * 4, 256); CHECK (! p->demoPlaying() && peak (play (*p, 4800, 256), 0, 4800) == 0.f, "closing the panel left the demo or a note sounding");
    }

    say ("a wild hour: random parameters, notes, markers, lanes, block sizes, rack - finite, under the ceiling, and silent afterwards");
    {
        auto p = make (512); Head h; p->setPlayHead (&h); juce::Random r (99); float top = 0; bool ok = true; double beats = 0;
        for (int k = 0; k < 1500 && ok; ++k)
        {
            const int n = 1 + r.nextInt (900); Buf b (2, n); juce::MidiBuffer m;
            for (int i = 0; i < 3; ++i) p->apvts.getParameter (sy::spec (r.nextInt (sy::NUM_PARAMS)).id)->setValueNotifyingHost (r.nextFloat());
            if (r.nextInt (40) == 0) p->setParamById ("volume", 0.f, false);
            if (r.nextInt (3) == 0) m.addEvent (r.nextBool() ? on (r.nextInt (4) == 0 ? r.nextInt (12) : 20 + r.nextInt (50), r.nextFloat()) : off (r.nextInt (4) == 0 ? r.nextInt (12) : 20 + r.nextInt (50)), r.nextInt (n));
            if (r.nextInt (300) == 0) p->loadFactory (r.nextInt (sy::numSounds())); if (r.nextInt (200) == 0) p->loadFactoryLaneSet (r.nextInt (sy::numLaneSets()));
            if (r.nextInt (50) == 0) { juce::String t = "syre-lanes 1\n"; for (int l = 0; l < sy::NUM_LANES; ++l) { const int len = 1 + r.nextInt (32); t << sy::laneName (l) << " " << len << " " << r.nextInt (9999); for (int a = 0; a < 3; ++a) { t << " |"; for (int i = 0; i < len; ++i) t << " " << juce::String (r.nextFloat() * 12.f - 4.f, 3); } t << "\n"; } p->setLanesText (t, true); }
            if (r.nextInt (20) == 0) m.addEvent (juce::MidiMessage::pitchWheel (1, r.nextInt (16384)), 0); if (r.nextInt (20) == 0) m.addEvent (juce::MidiMessage::controllerEvent (1, r.nextInt (120), r.nextInt (128)), 0);
            h.ppq = beats; h.rolling = (k / 100) % 3 != 2; p->processBlock (b, m); beats += n / SR * h.bpm / 60.0; const float q = b.getMagnitude (0, n); ok = std::isfinite (q); top = juce::jmax (top, q);
        }
        std::printf ("     loudest sample %.3f\n", top); CHECK (ok && top <= 1.0f, "it went out of bounds: " + juce::String (top));
        p->handleUiMessage (msg ({ { "k", "allOff" } })); p->loadFactory (OLD (0)); play (*p, (int) SR * 8, 512); CHECK (peak (play (*p, 4800, 512), 0, 4800) == 0.f, "it does not fall silent"); p->setPlayHead (nullptr);
    }

    soundHostTest();
    say ("MORPH: at 0 the sound itself to the last bit, at 100 % exactly the other one, in between every control on its way");
    {
        const int F = sy::numSounds(); float worst0 = 0, worst1 = 0; int nothing = 0;
        for (int a = 0; a < F; a += 7)
        {
            const int b = (a * 5 + 11) % F; if (a == b) continue;
            auto p = make(), q = make(), r = make(); p->loadFactory (a); q->loadFactory (a); r->loadFactory (b);
            p->setMorphToFactory (b); for (auto* x : { p.get(), q.get(), r.get() }) x->prepareToPlay (SR, 256);
            const Buf A0 = play (*p, 48000, 256, line (8)), A1 = play (*q, 48000, 256, line (8)), B1 = play (*r, 48000, 256, line (8));
            auto d = [] (const Buf& x, const Buf& y) { float m = 0; for (int c = 0; c < 2; ++c) for (int i = 0; i < x.getNumSamples(); ++i) m = juce::jmax (m, std::abs (x.getSample (c, i) - y.getSample (c, i))); return m; };
            worst0 = juce::jmax (worst0, d (A0, A1));
            auto s = make(); s->loadFactory (a); s->setMorphToFactory (b); s->setParamById ("morph", fault == 30 ? 0.97f : 1.f, false); s->prepareToPlay (SR, 256);
            const Buf M = play (*s, 48000, 256, line (8)); worst1 = juce::jmax (worst1, d (M, B1));
            auto h = make(); h->loadFactory (a); h->setMorphToFactory (b); h->setParamById ("morph", 0.5f, false); h->prepareToPlay (SR, 256); const Buf H = play (*h, 48000, 256, line (8));
            if (d (H, A1) < 0.001f || d (H, B1) < 0.001f) ++nothing;
            const auto v = h->heardValues();
            for (int i = 0; i < sy::NUM_PARAMS; ++i)
            {
                if (sy::spec (i).flags & sy::F_NOSTORE) continue;
                const float x = val (*q, sy::spec (i).id), y = val (*r, sy::spec (i).id), g = v[(size_t) i];
                if (sy::spec (i).kind == sy::K_CHOICE || sy::spec (i).kind == sy::K_INT || sy::spec (i).kind == sy::K_SEMI) CHECK (std::abs (g - x) < 1e-4f || std::abs (g - y) < 1e-4f, juce::String ("a choice between two: ") + sy::spec (i).id);
                else CHECK (std::abs (2.f * sy::valueToNorm (i, g) - sy::valueToNorm (i, x) - sy::valueToNorm (i, y)) < 2e-3f, juce::String ("not half way: ") + sy::spec (i).id);
            }
        }
        std::printf ("     away from the sound itself at 0: %g, from the other at 100 %%: %g\n", worst0, worst1);
        CHECK (worst0 == 0.f, "a sound to go to changes the sound at 0"); CHECK (worst1 < 2e-4f, "at 100 % it is not the other sound"); CHECK (nothing == 0, juce::String (nothing) + " pairs sound like one end half way");
    }

    say ("MORPH: a jump of the host's makes no step; nothing chosen, nothing happens; another sound starts at 0; offline twice the same");
    {
        //  the sharpest bend of the wave: a step would stand out against what either sound does by itself
        auto sharp = [] (const Buf& x, int from, int n) { float m = 0; for (int i = from + 1; i < from + n - 1; ++i) m = juce::jmax (m, std::abs (x.getSample (0, i + 1) - 2 * x.getSample (0, i) + x.getSample (0, i - 1))); return m; };
        float worst = 0; const int F = sy::numSounds();
        for (int a = 2; a < F; a += 9)
        {
            const int b = (a * 3 + 17) % F; if (a == b) continue; auto p = make(); p->loadFactory (a); p->setMorphToFactory (b);
            const Buf x = play (*p, 48000, 256, { { 0, on (33) } }); p->setParamById ("morph", 1.f, false); const Buf y = play (*p, 48000, 256);
            auto q = make(); q->loadFactory (b); const Buf z = play (*q, 48000, 256, { { 0, on (33) } });
            const float own = juce::jmax (sharp (x, 0, 48000), juce::jmax (sharp (z, 0, 48000), sharp (y, 12000, 36000))), at = sharp (y, 0, 6000); worst = juce::jmax (worst, at / juce::jmax (own, 1e-3f));
        }
        std::printf ("     sharpest bend at a jump from 0 to 100 %%: %.2f of what the sounds have themselves\n", worst); CHECK (worst < 1.6f, "a jump of MORPH is a step: " + juce::String (worst));
        auto p = make(), q = make(); p->loadFactory (5); q->loadFactory (5); p->setParamById ("morph", 0.8f, false); p->prepareToPlay (SR, 256); q->prepareToPlay (SR, 256);
        const Buf x = play (*p, 24000, 256, { { 0, on (33) } }), y = play (*q, 24000, 256, { { 0, on (33) } }); float d = 0; for (int i = 0; i < 24000; ++i) d = juce::jmax (d, std::abs (x.getSample (0, i) - y.getSample (0, i))); CHECK (d == 0.f, "MORPH without a sound to go to does something");
        p->handleUiMessage (msg ({ { "k", "morphTo" }, { "kind", "factory" }, { "i", 9 } })); CHECK (p->morphToName() == sy::factorySound (9).name, "the panel cannot choose"); p->handleUiMessage (msg ({ { "k", "factory" }, { "i", 3 } }));
        CHECK (val (*p, "morph") == 0.f && p->morphToName() == sy::factorySound (9).name, "another sound does not start at 0, or the sound to go to is lost");
        p->handleUiMessage (msg ({ { "k", "morphTo" }, { "kind", "none" } })); CHECK (p->morphToName().isEmpty(), "NO SOUND does not take it away");
    }

    say ("MORPH: the other sound is saved whole with the project, its file may be gone; the rack goes along and the loaded sound's own is kept");
    {
        auto p = make(); p->loadFactory (4); p->setParamById ("cutoff", 0.777f, false); p->bwfxRack.setEnabled (0, true); p->bwfxRack.setParam (0, 0, p->bwfxRack.getParam (0, 0)); p->saveUserSound ("MORPH GOAL"); const auto goal = p->heardValues();
        juce::MemoryBlock mb;
        {
            auto q = make(); q->loadFactory (1); q->bwfxRack.setEnabled (1, true); const auto own = juce::String (q->bwfxRack.toJson()); CHECK (q->setMorphToUser ("MORPH GOAL.json"), "a sound of one's own cannot be chosen");
            q->setNonRealtime (true); q->prepareToPlay (SR, 256); q->setParamById ("morph", 1.f, false); q->prepareToPlay (SR, 256); play (*q, 9600, 256);
            CHECK (q->bwfxRack.getEnabled (0) && ! q->bwfxRack.getEnabled (1), "at 100 % the rack is not the other sound's");
            q->setParamById ("morph", 0.5f, false); play (*q, 9600, 256); CHECK (q->bwfxRack.getEnabled (0) && q->bwfxRack.getEnabled (1), "half way the racks are not both there");
            q->getStateInformation (mb); q->setParamById ("morph", 0.f, false); play (*q, 9600, 256); CHECK (juce::String (q->bwfxRack.toJson()) == own, "back at 0 the rack is not the sound's own again");
        }
        p->deleteUserSound ("MORPH GOAL.json");
        std::unique_ptr<Proc> both[2]; Buf out[2];
        for (int k = 0; k < 2; ++k) { auto& q = both[k]; q = make(); q->setNonRealtime (true); q->setStateInformation (mb.getData(), (int) mb.getSize()); q->prepareToPlay (SR, 256); CHECK (q->morphToName() == "MORPH GOAL" && std::abs (val (*q, "morph") - 0.5f) < 1e-5f, "the project lost where MORPH goes"); 
            out[k] = play (*q, 48000, 256, { { 0, on (33) } }); CHECK (peak (out[k], 0, 48000) > 0.001f, "nothing is heard"); }
        float d = 0; for (int i = 0; i < 48000; ++i) d = juce::jmax (d, std::abs (out[0].getSample (0, i) - out[1].getSample (0, i))); CHECK (d < 1e-5f, "offline twice is not the same: " + juce::String (d));
        both[0]->setParamById ("morph", 1.f, false); const auto v = both[0]->heardValues(); for (int i = 0; i < sy::NUM_PARAMS; ++i) if (! (sy::spec (i).flags & sy::F_NOSTORE)) CHECK (std::abs (v[(size_t) i] - goal[(size_t) i]) <= 1e-4f * juce::jmax (1.f, std::abs (goal[(size_t) i])), juce::String ("the saved goal differs: ") + sy::spec (i).id);
        juce::MemoryBlock old; auto plain = make(); plain->getStateInformation (old); both[0]->setStateInformation (old.getData(), (int) old.getSize()); CHECK (both[0]->morphToName().isEmpty(), "a project without a goal keeps the one before");
    }

    say ("the rack is there and is heard, and RESTART follows the host's bars");
    {
        auto p = make(), q = make(); p->bwfxRack.setEnabled (0, true); play (*p, 9600, 256); play (*q, 9600, 256); const Buf a = play (*p, 24000, 256, { { 0, on (33) } }), b = play (*q, 24000, 256, { { 0, on (33) } });
        double d = 0, s = 0; for (int i = 0; i < 24000; ++i) { d += std::pow (a.getSample (0, i) - b.getSample (0, i), 2); s += std::pow (b.getSample (0, i), 2); } CHECK (d > 0.001 * s, "TUBE in the rack changes nothing");
        auto r = make(); Head h; r->setPlayHead (&h); r->setParamById ("restart", 2.f, false); r->setParamById ("la_amt", 1.f, false); long before = -1, after = -1; const int st = 6000;      // 120: a sixteenth is 6000 samples
        for (int i = 0; i < 20; ++i) { Buf bb (2, st); juce::MidiBuffer m; m.addEvent (on (36), 0); m.addEvent (off (36), 3000); h.ppq = i * 0.25; r->processBlock (bb, m); if (i == 15) before = r->engine().meter().noteCount; if (i == 16) after = r->engine().meter().noteCount; }
        CHECK (before == 16 && after == 1, "RESTART every bar with the host: " + juce::String ((int) before) + " steps, then " + juce::String ((int) after)); r->setPlayHead (nullptr);
    }
    CHECK (house.exists() == houseWas, "the test touched the real patch folder");
    }
    tmp.deleteRecursively();
    std::printf ("\n%d checks, %d failed - %s\n", checks, fails, fails ? "FAILURES" : "ALL CLEAR");
    return fails ? 1 : 0;
}
