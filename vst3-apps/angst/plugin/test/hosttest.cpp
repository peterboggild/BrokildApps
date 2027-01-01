/*  anhost - the real wrapper, as a DAW meets it: parameters, MIDI, state, sounds on disk.  No DAW, no audio device, no
    window, and never Peter's own patch folder: everything is written to a temporary one.

      anhost            the checks
      anhost break <n>  the same with a fault put in on purpose; it must then fail (0..19)
      anhost keep <folder> | opened <folder>    projects between two versions (below)
      anhost noweb <picture.png>                a machine without WebView2                                          */
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "bwfx_juce.h"

static int checks = 0, fails = 0, fault = -1;
static void CHECK (bool ok, const juce::String& what) { ++checks; if (! ok) { ++fails; std::printf ("  FAIL  %s\n", what.toRawUTF8()); } }
static void say (const char* s) { std::printf ("-- %s\n", s); }

using Proc = AngstAudioProcessor;
using Buf = juce::AudioBuffer<float>;
static const double SR = 48000.0;
static juce::File tmp;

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
static juce::MidiMessage on (int n, float v = 0.8f) { return juce::MidiMessage::noteOn (1, n, v); }
static juce::MidiMessage off (int n) { return juce::MidiMessage::noteOff (1, n); }
static juce::var msg (std::initializer_list<std::pair<const char*, juce::var>> l) { auto* o = new juce::DynamicObject(); for (auto& kv : l) o->setProperty (kv.first, kv.second); return juce::var (o); }
static bool sameSound (Proc& a, Proc& b, juce::String& which)
{
    for (int i = 0; i < an::NUM_PARAMS; ++i)
        if (std::abs (an::valueToNorm (i, val (a, an::SPECS[i].id)) - an::valueToNorm (i, val (b, an::SPECS[i].id))) > 1e-4f) { which = an::SPECS[i].id; return false; }
    return true;
}
#include <functional>
#include <thread>
static const int SH_N = an::numPresets(), SH_P = an::NUM_PARAMS;
static juce::String shName (int k) { return an::preset (k).name; }
static const char* shId (int i) { return an::SPECS[i].id; }
static float shHeard (Proc& p, int i) { return p.engine().getParamValue (i); }
#include "../../../shared/test/soundhost.h"

/*  anhost editor <file>: the real window opened, closed and opened again over one processor.  Run by tools/live.ps1
    -Editor on a desktop of its own, never directly: it opens a window.                                            */
struct Reopen : juce::Timer
{
    juce::File out; juce::String log; std::unique_ptr<Proc> p = make(); std::unique_ptr<juce::AudioProcessorEditor> ed; int round = 0, ticks = 0; std::vector<float> held;
    std::vector<float> now() { std::vector<float> v; for (int i = 0; i < an::NUM_PARAMS; ++i) v.push_back (val (*p, an::SPECS[i].id)); return v; }
    void open() { ticks = 0; ed.reset (p->createEditorAndMakeActive()); ed->addToDesktop (juce::ComponentPeer::windowHasTitleBar); ed->setVisible (true); }
    void start() { p->loadFactory (17); p->setParamById ("cutoff", 1111.f, false); held = now(); open(); startTimer (50); }
    void timerCallback() override
    {
        if (++ticks > 500) { log << "FAIL  the page did not answer in round " << round << "\n"; end(); return; }
        if (ticks == 12 && round == 0 && ! p->uiHasState.load())        // the opening picture, to look at
        { auto f = out.getSiblingFile ("opening.png"); juce::FileOutputStream s (f); juce::PNGImageFormat().writeImageToStream (ed->createComponentSnapshot (ed->getLocalBounds()), s); }
        if (! p->uiHasState.load() || ticks < 40) return;
        const bool same = now() == held; log << (same ? "ok    " : "FAIL  ") << "opened " << (round + 1) << ": the page answered after " << ticks * 50 << " ms, " << ed->getWidth() << " x " << ed->getHeight() << (same ? ", every value as it was" : ", VALUES CHANGED") << "\n";
        const int w = ed->getWidth(); p->editorBeingDeleted (ed.get()); ed.reset();
        if (++round == 1) wasW = w; if (round == 2 && w != 1050) log << "FAIL  the size was not remembered: " << w << "\n";
        if (round >= 12) { stopTimer(); three(); return; }
        if (round == 1) { p->settings().setValue ("width", 1050); p->setParamById ("cutoff", 2222.f, false); held = now(); }
        open();
    }
    void end() { stopTimer(); ed.reset(); out.replaceWithText (log); juce::MessageManager::getInstance()->stopDispatchLoop(); }
    int wasW = 0;
    //  three of them open at once, each with a sound of its own
    std::vector<std::unique_ptr<Proc>> ps; std::vector<std::unique_ptr<juce::AudioProcessorEditor>> eds;
    void three()
    {
        for (int i = 0; i < 3; ++i) { ps.push_back (make()); ps.back()->loadFactory (11 + 20 * i); eds.emplace_back (ps.back()->createEditorAndMakeActive()); eds.back()->addToDesktop (juce::ComponentPeer::windowHasTitleBar); eds.back()->setVisible (true); }
        look (0);
    }
    void look (int n)
    {
        bool all = true; for (auto& q : ps) all = all && q->uiHasState.load();
        if (! all && n < 200) { juce::Timer::callAfterDelay (100, [this, n] { look (n + 1); }); return; }
        bool same = all; for (int i = 0; i < 3; ++i) same = same && ps[(size_t) i]->currentSoundName() == juce::String (an::preset (11 + 20 * i).name);
        log << (same ? "ok    " : "FAIL  ") << "three windows at once: all answered after " << n * 100 << " ms, each with its own sound\n";
        for (int i = 0; i < 3; ++i) { ps[(size_t) i]->editorBeingDeleted (eds[(size_t) i].get()); eds[(size_t) i].reset(); }
        ps.clear(); log << "done\n"; end();
    }
};

/*  anhost keep <folder> / opened <folder>: projects and own sounds written by one version and opened by another.  Built
    against an older version's sources, "keep" writes the 63 sounds and 57 edited ones as a host saves them, and each as a
    sound of one's own, with every value and two seconds of sound; "opened" loads them here and compares.             */
static void allOffNow (Proc& p) { p.handleUiMessage (msg ({ { "k", "allOff" } })); }
#include "../../../shared/test/mutatehost.h"
static int projects (const juce::File& dir, bool write)
{
    dir.createDirectory(); int bad = 0, own = 0; float worst = 0; const int N = 120, F = an::numPresets();
    for (int i = 0; i < N; ++i)
    {
        const auto f = dir.getChildFile (juce::String (i)); juce::MemoryBlock mb; const juce::String name = "OWN " + juce::String (i).paddedLeft ('0', 3);
        if (write)
        {
            auto p = make(); p->loadFactory (i % F); play (*p, 4800, 256);
            if (i >= F) { juce::Random r (i); for (int k = 0; k < 9; ++k) { const int n = r.nextInt (an::NUM_PARAMS); if (juce::String (an::SPECS[n].id) != "attack") p->setParamById (an::SPECS[n].id, an::normToValue (n, r.nextFloat()), false); } p->bwfxRack.setEnabled (7, true); p->midiLearn.bind (20 + i % 40, i % an::NUM_PARAMS); }
            play (*p, 1200, 256); p->getStateInformation (mb); f.withFileExtension ("state").replaceWithData (mb.getData(), mb.getSize()); p->saveUserSound (name);
        }
        else f.withFileExtension ("state").loadFileAsData (mb);
        juce::String all; juce::MemoryBlock raw;
        for (int way = 0; way < 2; ++way)
        {
            auto q = make(); if (way == 0) q->setStateInformation (mb.getData(), (int) mb.getSize()); else own += q->loadUserSound (name + ".json");
            play (*q, 4800, 256); q->prepareToPlay (SR, 256); const Buf b = play (*q, 96000, 256, { { 0, on (33) }, { 60000, off (33) } });
            all << q->currentSoundName() << "\n" << q->bwfxRack.toJson() << "\n" << q->midiLearn.toString (q->ids) << "\n"; for (int n = 0; n < an::NUM_PARAMS; ++n) all << an::SPECS[n].id << "=" << val (*q, an::SPECS[n].id) << "\n";
            for (int c = 0; c < 2; ++c) raw.append (b.getReadPointer (c), 96000 * sizeof (float));
        }
        const auto t = f.withFileExtension ("txt"), w = f.withFileExtension ("raw");
        if (write) { t.replaceWithText (all, false, false, "\n"); w.replaceWithData (raw.getData(), raw.getSize()); continue; }
        juce::MemoryBlock was; w.loadFileAsData (was); float d = 9; if (was.getSize() == raw.getSize()) { d = 0; auto* x = static_cast<const float*> (was.getData()); auto* y = static_cast<const float*> (raw.getData()); for (int k = 0; k < 4 * 96000; ++k) d = juce::jmax (d, std::abs (x[k] - y[k])); }
        worst = juce::jmax (worst, d); if (t.loadFileAsString() != all || d > 1e-5f) { ++bad; std::printf ("  FAIL  project %d: %s, sound apart %g\n", i, t.loadFileAsString() == all ? "values the same" : "VALUES DIFFER", d); }
    }
    if (own != N) { ++bad; std::printf ("  FAIL  only %d own sounds opened\n", own); }
    if (write) std::printf ("%d projects and %d own sounds written\n", N, own); else std::printf ("%d projects and %d own sounds of the older version opened, %d not the same; sounds apart by %g at most\n", N, own, bad, worst);
    return bad ? 1 : 0;
}

int main (int argc, char** argv)
{
    if (argc > 1 && juce::String (argv[1]) == "sound")       // SOUND alone; with 40 or 41 a fault is put in, and it must then fail
    {
        juce::ScopedJuceInitialiser_GUI gui; if (argc > 2) fault = juce::String (argv[2]).getIntValue(); tmp = juce::File::getSpecialLocation (juce::File::tempDirectory).getNonexistentChildFile ("sound-test", ""); soundHostTest(); tmp.deleteRecursively();
        std::printf ("\n%d checks, %d failed - %s\n", checks, fails, fails ? "FAILURES" : "ALL CLEAR"); return fails ? 1 : 0;
    }
    if (argc > 1 && juce::String (argv[1]) == "mutate")
    {
        juce::ScopedJuceInitialiser_GUI gui; tmp = juce::File::getSpecialLocation (juce::File::tempDirectory).getNonexistentChildFile ("mutate-test", ""); mutateTest ({ 0, 17, 40 }, 33); tmp.deleteRecursively();
        std::printf ("\n%d checks, %d failed - %s\n", checks, fails, fails ? "FAILURES" : "ALL CLEAR"); return fails ? 1 : 0;
    }
    if (argc > 2 && (juce::String (argv[1]) == "keep" || juce::String (argv[1]) == "opened"))
    {
        juce::ScopedJuceInitialiser_GUI gui; const juce::File d (argv[2]); tmp = d.getChildFile ("tmp"); return projects (d, juce::String (argv[1]) == "keep");
    }
    if (argc > 2 && juce::String (argv[1]) == "noweb")               // the loader is pointed at a folder that has none
    {
        _putenv_s ("WEBVIEW2_BROWSER_EXECUTABLE_FOLDER", "C:\\none"); juce::ScopedJuceInitialiser_GUI gui; const juce::File f (argv[2]); tmp = f.getSiblingFile ("noweb-test");
        auto p = make(); std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditorAndMakeActive()); f.deleteFile(); { juce::FileOutputStream s (f); juce::PNGImageFormat().writeImageToStream (ed->createComponentSnapshot (ed->getLocalBounds()), s); }
        const bool empty = ed->getNumChildComponents() <= 1; p->editorBeingDeleted (ed.get()); ed.reset(); p.reset(); tmp.deleteRecursively(); std::printf (empty ? "no WebView2: the window says what is missing\n" : "FAIL  a browser was made\n"); return empty ? 0 : 1;
    }
    if (argc > 2 && juce::String (argv[1]) == "editor")
    {
        juce::ScopedJuceInitialiser_GUI gui; tmp = juce::File (argv[2]).getSiblingFile ("editor-test");
        { Reopen r; r.out = juce::File (argv[2]); r.start(); juce::MessageManager::getInstance()->runDispatchLoop(); }
        return 0;
    }
    //  anhost steps x: which single control, set from one sound's value to another's at once, bends the wave more than the sounds do
    if (argc > 2 && juce::String (argv[1]) == "steps")
    {
        juce::ScopedJuceInitialiser_GUI gui; tmp = juce::File::getSpecialLocation (juce::File::tempDirectory).getNonexistentChildFile ("angst-steps", "");
        auto sharp = [] (const Buf& x, int from, int n) { float m = 0; for (int i = from + 1; i < from + n - 1; ++i) m = juce::jmax (m, std::abs (x.getSample (0, i + 1) - 2 * x.getSample (0, i) + x.getSample (0, i - 1))); return m; };
        const int F = an::numPresets();
        for (int a = 2; a < F; a += 9)
        {
            const int b = (a * 3 + 17) % F; if (a == b) continue; auto q = make(); q->loadFactory (b); const Buf z = play (*q, 48000, 256, { { 0, on (33) } });
            auto run = [&] (int only) { auto p = make(); p->loadFactory (a); if (only < 0) p->setMorphToFactory (b); const Buf x = play (*p, 48000, 256, { { 0, on (33) } });
                if (only < 0) p->setParamById ("morph", 1.f, false); else p->setParamById (an::SPECS[only].id, val (*q, an::SPECS[only].id), false); const Buf y = play (*p, 24000, 256);
                return sharp (y, 0, 6000) / juce::jmax (1e-3f, juce::jmax (sharp (x, 0, 48000), juce::jmax (sharp (z, 0, 48000), sharp (y, 12000, 12000)))); };
            const float m = run (-1); std::printf ("%s -> %s: %.2f", an::preset (a).name, an::preset (b).name, m);
            if (m > 1.3f) for (int i = 0; i < an::NUM_PARAMS; ++i) if (i != an::p_morph && ! (an::SPECS[i].flags & an::F_NOSTORE)) if (const float g = run (i); g > 1.3f) std::printf ("   %s %.2f", an::SPECS[i].id, g);
            std::printf ("\n");
        }
        tmp.deleteRecursively(); return 0;
    }
    //  anhost morph <file.wav> <from> <to>: eight bars at 128, MORPH up over the middle four, to listen to
    if (argc > 4 && juce::String (argv[1]) == "morph")
    {
        juce::ScopedJuceInitialiser_GUI gui; tmp = juce::File::getSpecialLocation (juce::File::tempDirectory).getNonexistentChildFile ("angst-morph", "");
        auto find = [] (const char* w) { for (int k = 0; k < an::numPresets(); ++k) if (juce::String (an::preset (k).name) == w) return k; std::printf ("no sound %s\n", w); return 0; };
        {
            auto p = make(); p->setNonRealtime (true); Head h; h.bpm = 128; p->setPlayHead (&h); p->loadFactory (find (argv[3])); p->setMorphToFactory (find (argv[4])); const int n[16] = { 33, -1, -1, 33, -1, -1, 36, -1, 33, -1, -1, 31, -1, -1, 28, -1 };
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
    tmp = juce::File::getSpecialLocation (juce::File::tempDirectory).getNonexistentChildFile ("angst-host", "");
    tmp.createDirectory();
    const auto house = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Brokild patches").getChildFile ("Angst");
    const bool houseWas = house.exists();
    {
    std::printf ("ANGST host harness%s\n\n", fault >= 0 ? " (with a fault put in)" : "");

    say ("an instrument: MIDI in, stereo out, its latency told");
    {
        auto p = make();
        CHECK (p->acceptsMidi() && ! p->producesMidi() && p->getTotalNumOutputChannels() == 2 && p->hasEditor(), "it is not a stereo instrument with an editor");
        an::Engine e; e.prepare (SR, 256);
        CHECK (p->getLatencySamples() == e.latency() && e.latency() == 45, "latency told: " + juce::String (p->getLatencySamples()));
        p->prepareToPlay (96000.0, 256); e.prepare (96000.0, 256);
        CHECK (p->getLatencySamples() == e.latency(), "latency at 96 k");
    }

    say ("what a host is offered: 62 at most with Bypass, and the right ones");
    {
        auto p = make();
        juce::StringArray offered, all; int hidden = 0;
        for (auto* q : p->getParameters()) { all.add (q->getName (64)); if (q->isAutomatable()) offered.add (q->getName (64)); else ++hidden; }
        std::printf ("     %d offered + Bypass, %d kept to the plug-in\n", offered.size(), hidden);
        CHECK (offered.size() + 1 <= 62, "too many for Ableton Live");
        int stage = 0;
        for (int i = 0; i < an::NUM_PARAMS; ++i)
        {
            const bool want = (an::SPECS[i].flags & an::F_STAGE) != 0; stage += want;
            CHECK (offered.contains (an::SPECS[i].name) == want, juce::String (an::SPECS[i].name) + (want ? " is not offered" : " is offered"));
        }
        CHECK (offered.size() == stage + 6 && all.size() == an::NUM_PARAMS + 6 && offered.contains ("SOUND"), juce::String (offered.size()) + " offered for " + juce::String (stage) + " in the table, SOUND and 5 macros");
        for (int i = 1; i <= 5; ++i) CHECK (offered.contains ("BWFX MACRO " + juce::String (i)), "a rack macro is missing");
        const char* first[] = { "HIT", "WEIGHT", "BITE", "DIRT", "MENACE", "CUTOFF", "RESONANCE", "LENGTH", "ATTACK" };
        for (int i = 0; i < 9; ++i) CHECK (offered[i] == first[i], juce::String ("place ") + juce::String (i + 1) + " is " + offered[i]);
        for (int i = 0; i < offered.size(); ++i) CHECK (all[i] == offered[i], "a hidden parameter stands among the offered ones: " + all[i]);
        juce::StringArray u (all); u.removeDuplicates (false); CHECK (u.size() == all.size(), "two parameters share a name");
        auto* c = p->apvts.getParameter ("cutoff"); CHECK (c->getText (c->convertTo0to1 (440.f), 32) == "440 Hz", "CUTOFF reads " + c->getText (c->convertTo0to1 (440.f), 32));
        for (int i = 0; i < an::NUM_PARAMS; ++i) for (float n : { 0.f, 0.27f, 0.7f, 1.f })
        {
            auto* q = p->apvts.getParameter (an::SPECS[i].id); q->setValueNotifyingHost (n);
            const float want = an::normToValue (i, n), got = val (*p, an::SPECS[i].id);
            if (std::abs (want - got) > 1e-4f * juce::jmax (1.f, std::abs (want))) CHECK (false, juce::String (an::SPECS[i].id) + " at " + juce::String (n) + " is " + juce::String (got) + ", the engine says " + juce::String (want));
        }
    }

    say ("silent until played; opens on the default sound");
    {
        auto p = make();
        CHECK (peak (play (*p, 24000, 256), 0, 24000) == 0.f, "a new instance makes sound");
        an::Engine e; e.loadPreset (an::DEFAULT_PRESET); juce::String w;
        for (int i = 0; i < an::NUM_PARAMS; ++i) CHECK (std::abs (e.getParamValue (i) - val (*p, an::SPECS[i].id)) < 1e-3f * juce::jmax (1.f, std::abs (e.getParamValue (i))), juce::String (an::SPECS[i].id) + " of the default sound");
    }

    say ("the wrapper adds nothing to the engine's sound, and a note starts on its own sample");
    {
        std::vector<Ev> ev { { 1000, on (33) }, { 9777, off (33) }, { 12345, on (36, 0.6f) }, { 20001, on (40) }, { 26000, off (40) }, { 30000, off (36) } };
        if (fault == 0) ev[0].at = 1003;
        auto p = make(); const Buf a = play (*p, 48000, 333, ev);
        an::Engine e; for (int i = 0; i < an::NUM_PARAMS; ++i) e.setParamValue (i, val (*p, an::SPECS[i].id)); e.prepare (SR, 256);
        Buf b (2, 48000); int at = 0; auto to = [&] (int n) { e.process (b.getWritePointer (0) + at, b.getWritePointer (1) + at, n - at); at = n; };
        to (1000); e.noteOn (33, on (33).getFloatVelocity()); to (9777); e.noteOff (33); to (12345); e.noteOn (36, on (36, 0.6f).getFloatVelocity()); to (20001); e.noteOn (40, on (40).getFloatVelocity()); to (26000); e.noteOff (40); to (30000); e.noteOff (36); to (48000);
        float d = 0; for (int c = 0; c < 2; ++c) for (int i = 0; i < 48000; ++i) d = juce::jmax (d, std::abs (a.getSample (c, i) - b.getSample (c, i)));
        std::printf ("     greatest difference from the bare engine %.2e, peak %.3f\n", d, peak (a, 0, 48000));
        CHECK (d < 1e-6f, "the plug-in does not sound like the engine: " + juce::String (d));
        CHECK (peak (a, 0, 1000) == 0.f && peak (a, 1000, 400) > 0.01f, "the note did not start where it was put");
        CHECK (peak (a, 0, 48000) > 0.3f, "hardly any sound");
        auto q = make (64); const Buf c = play (*q, 48000, 4096, ev); float dd = 0; for (int i = 0; i < 48000; ++i) dd = juce::jmax (dd, std::abs (a.getSample (0, i) - c.getSample (0, i)));
        CHECK (dd < 1e-6f, "blocks of 333 and blocks 64 times the announced size sound different: " + juce::String (dd));
    }

    say ("every factory sound plays, stays finite and dies away");
    {
        auto p = make(); int quiet = 0; float top = 0;
        for (int i = 0; i < an::numPresets(); ++i)
        {
            p->loadFactory (i); play (*p, 4800, 256);
            const Buf a = play (*p, 24000, 256, { { 0, on (33) }, { 14400, off (33) } });
            const float k = peak (a, 0, 24000); top = juce::jmax (top, k); if (! (k > 0.1f)) { ++quiet; CHECK (false, juce::String (an::preset (i).name) + " peaks at " + juce::String (k)); }
            CHECK (std::isfinite (k) && k <= 1.0f, juce::String (an::preset (i).name) + " is over the ceiling");
            p->handleUiMessage (msg ({ { "k", "allOff" } }));
        }
        std::printf ("     %d sounds, loudest sample %.3f\n", an::numPresets(), top);
        p->loadFactory (0); play (*p, (int) SR * 9, 256); CHECK (peak (play (*p, 4800, 256), 0, 4800) == 0.f, "something still sounds 9 s after ALL OFF");
    }

    say ("changing the sound over a ringing note makes no step");
    {
        auto p = make(); p->loadFactory (20); play (*p, 9600, 256);
       
        const Buf a = play (*p, 24000, 256, { { 0, on (33) } }); if (fault != 1) p->loadFactory (5); else p->setParamById ("cutoff", 5000.f, false); const Buf b = play (*p, 24000, 256);
        //  quiet in between, and the way down is a slope
        float low = 1; for (int i = 0; i + 240 < 4800; i += 48) low = juce::jmin (low, peak (b, i, 240));
        CHECK (low < 1e-4f, "it does not pass through silence: " + juce::String (low));
        CHECK (peak (b, 9600, 14400) > 0.1f, "the held note does not go on with the new sound");
        juce::String w; auto q = make(); q->loadFactory (5); CHECK (sameSound (*p, *q, w), w + " differs after the change");
    }

    say ("the pedal, the wheels and ALL OFF");
    {
        auto p = make(); p->loadFactory (31); play (*p, 4800, 256);
        const Buf a = play (*p, 48000, 256, { { 0, juce::MidiMessage::controllerEvent (1, 64, 127) }, { 10, on (28) }, { 4800, off (28) } });
        CHECK (peak (a, 40000, 8000) > 0.02f, "the pedal does not hold the note");
        if (fault != 2) p->handleUiMessage (msg ({ { "k", "allOff" } }));
        play (*p, (int) SR * 7, 256); CHECK (peak (play (*p, 4800, 256), 0, 4800) == 0.f, "ALL OFF left the note sounding");
        play (*p, 9600, 256, { { 0, on (28) }, { 4800, off (28) } }); play (*p, (int) SR * 7, 256); CHECK (peak (play (*p, 4800, 256), 0, 4800) == 0.f, "ALL OFF kept the pedal down: the next note never ends");
        for (int cc : { 120, 123 }) { play (*p, 4800, 256, { { 0, juce::MidiMessage::controllerEvent (1, 64, 127) }, { 10, on (28) }, { 4000, juce::MidiMessage::controllerEvent (1, cc, 0) } }); play (*p, (int) SR * 7, 256); CHECK (peak (play (*p, 4800, 256), 0, 4800) == 0.f, "controller " + juce::String (cc) + " does not stop the note"); }
        play (*p, 2400, 256, { { 0, on (33) }, { 2, juce::MidiMessage::pitchWheel (1, 16383) }, { 4, juce::MidiMessage::controllerEvent (1, 1, 127) } }); const Buf bent = play (*p, 24000, 256), z = bent;
        auto crossings = [] (const Buf& b) { int n = 0; float lp = 0, was = 0; for (int i = 0; i < b.getNumSamples(); ++i) { lp += 0.006f * (b.getSample (0, i) - lp); if (was <= 0 && lp > 0) ++n; was = lp; } return n; };
        p->handleUiMessage (msg ({ { "k", "allOff" } })); play (*p, (int) SR * 7, 256); play (*p, 2400, 256, { { 0, on (33) } }); const Buf flat = play (*p, 24000, 256);
        std::printf ("     cycles in half a second: %d bent up, %d after ALL OFF\n", crossings (bent), crossings (flat)); CHECK (crossings (bent) > crossings (flat), "the pitch wheel does nothing, or ALL OFF leaves it bent");
    }

    say ("the state comes back: parameters, rack, MIDI map, name; a held ATTACK does not");
    {
        auto p = make(); p->loadFactory (12);
        juce::Random r (7); for (int i = 0; i < an::NUM_PARAMS; ++i) p->setParamById (an::SPECS[i].id, an::normToValue (i, r.nextFloat()), false);
        p->setParamById ("attack", 1.f, false); p->bwfxRack.setEnabled (7, true); p->bwfxRack.setParam (7, 1, 430.f); p->midiLearn.bind (21, p->ids.indexOf ("cutoff")); p->midiLearn.bind (74, p->ids.indexOf ("snap"));
        if (auto* m = p->apvts.getParameter ("bwfx_macro3")) m->setValueNotifyingHost (0.35f);
        juce::MemoryBlock mb; p->getStateInformation (mb);
        auto q = make(); play (*q, 4800, 256); if (fault != 3) q->setStateInformation (mb.getData(), (int) mb.getSize()); play (*q, 4800, 256);
        CHECK (val (*q, "attack") == 0.f, "ATTACK came back held"); p->setParamById ("attack", 0.f, false); juce::String w;
        CHECK (sameSound (*p, *q, w), w + " did not come back"); CHECK (p->bwfxRack.toJson() == q->bwfxRack.toJson(), "the rack did not come back"); CHECK (q->bwfxRack.getEnabled (7) && std::abs (q->bwfxRack.getParam (7, 1) - 430.f) < 0.01f, "the ECHO in the rack");
        CHECK (q->midiLearn.toString (q->ids) == "21=cutoff,74=snap", "the MIDI map: " + q->midiLearn.toString (q->ids)); CHECK (q->currentSoundName() == an::preset (12).name, "the name: " + q->currentSoundName());
        CHECK (std::abs (q->apvts.getRawParameterValue ("bwfx_macro3")->load() - 0.35f) < 1e-4f, "a macro did not come back");
        for (int i = 0; i < an::NUM_PARAMS; ++i) CHECK (std::abs (q->engine().getParamValue (i) - val (*q, an::SPECS[i].id)) < 1e-3f * juce::jmax (1.f, std::abs (val (*q, an::SPECS[i].id))), juce::String (an::SPECS[i].id) + " never reached the engine");
        q->setStateInformation ("nonsense", 8); CHECK (sameSound (*p, *q, w), "a broken state changed " + w);
    }

    say ("MIDI learn: the next controller binds, moves its parameter, and is kept from the wheel and the pedal");
    {
        auto p = make(); p->handleUiMessage (msg ({ { "k", "learn" }, { "id", "keyfollow" }, { "on", true } }));
        play (*p, 512, 256, { { 0, juce::MidiMessage::controllerEvent (1, 1, 90) }, { 20, juce::MidiMessage::controllerEvent (1, 30, 127) } }); CHECK (std::abs (val (*p, "keyfollow") - 1.f) < 1e-4f, "the controller did not move KEY FOLLOW");
        play (*p, 512, 256, { { 0, juce::MidiMessage::controllerEvent (1, 30, 0) } }); CHECK (val (*p, "keyfollow") == 0.f, "nor back"); CHECK (p->midiLearn.map[1].load() == -1, "the wheel was bound");
        p->handleUiMessage (msg ({ { "k", "unlearn" }, { "id", "keyfollow" } })); play (*p, 512, 256, { { 0, juce::MidiMessage::controllerEvent (1, 30, 127) } }); CHECK (val (*p, "keyfollow") == 0.f, "it was not forgotten");
    }

    say ("MIDI learn, every parameter and every macro: armed, bound, over its whole range, echoed, taken by the engine");
    {
        auto cc = [] (int n, int v, int ch = 1) { return juce::MidiMessage::controllerEvent (ch, n, v); };
        auto p = make(); p->loadFactory (4); play (*p, 4800, 256); p->handleUiMessage (msg ({ { "k", "ready" } })); std::map<juce::String, juce::var> got; p->emitToUi = [&] (const juce::String& k, const juce::var& v) { got[k] = v; };
        int learnt = 0, choices = 0, macros = 0; const auto& L = p->learnIds; CHECK (L.size() == an::NUM_PARAMS + 5, "what can be learnt: " + juce::String (L.size()));
        for (int i = 0; i < L.size(); ++i)
        {
            const auto id = L[i]; const bool mac = i >= an::NUM_PARAMS; int bad = 0; auto ok = [&] (bool c, const juce::String& w) { CHECK (c, id + ": " + w); bad += ! c; };
            auto* q = p->apvts.getParameter (id); p->timerCallback();
            if (fault != 9 || i != 40) p->handleUiMessage (msg ({ { "k", "learn" }, { "id", id }, { "on", true } }));
            p->timerCallback(); ok (got["ccmap"].getProperty ("learn", "").toString() == id, "the panel is not told that it waits");
            for (int v : { 0, 64, 127, 0, 127 })
            {
                got.erase ("hostParam"); got.erase ("macros"); const float was = q->isBoolean() ? std::round (q->getValue()) : q->getValue(); play (*p, 512, 256, { { 0, cc (30, v, 1 + (i + v) % 16) } }); p->timerCallback(); if (fault == 10 && i == 7) q->setValueNotifyingHost (0.3f);
                const bool sw = q->isBoolean(); const bool two = ! mac && an::SPECS[i].kind != an::K_CHOICE && an::SPECS[i].lo == -an::SPECS[i].hi; const float way = two ? (v <= 64 ? v / 128.f : .5f + (v - 64) / 126.f) : (float) v / 127.f; const float want = sw ? (v > 63 ? 1.f : 0.f) : q->convertTo0to1 (q->convertFrom0to1 (way)), now = sw ? std::round (q->getValue()) : q->getValue();   // a switch keeps the controller's place, and is on from 64
                ok (std::abs (now - want) < 1e-5f, "at " + juce::String (v) + " it stands at " + juce::String (now) + ", not " + juce::String (want));
                if (v != 64) ok (now == (v ? 1.f : 0.f), "it does not reach its end: " + juce::String (now));
                if (now != was) { const auto e = mac ? got["macros"][i - an::NUM_PARAMS] : got["hostParam"].getProperty (id, {}); ok (! e.isVoid() && std::abs ((float) e - q->convertFrom0to1 (now)) < 1e-3f * juce::jmax (1.f, std::abs ((float) e)), "the panel hears " + e.toString()); }
                if (mac) ok (std::abs (p->bwfxRack.getMacro (i - an::NUM_PARAMS) - now) < 1e-5f, "the rack does not follow");
                else ok (std::abs (p->engine().getParamValue (i) - val (*p, id.toRawUTF8())) < 1e-3f * juce::jmax (1.f, std::abs (val (*p, id.toRawUTF8()))), "the engine does not follow");
            }
            ok ((int) got["ccmap"].getProperty ("map", {}).getProperty (id, -1) == 30 && got["ccmap"].getProperty ("learn", "x").toString().isEmpty(), "the panel is not told its number");
            if (! mac && q->isDiscrete()) ++choices;
            p->handleUiMessage (msg ({ { "k", "unlearn" }, { "id", id } })); const float there = q->getValue(); play (*p, 256, 256, { { 0, cc (30, 0) } }); ok (q->getValue() == there && p->midiLearn.map[30].load() == -1, "it was not forgotten");
            q->setValueNotifyingHost (q->getDefaultValue()); if (! bad) { ++learnt; macros += mac; }
        }
        std::printf ("     %d of %d learnt, %d of them macros of the rack\n", learnt, L.size(), macros); CHECK (learnt == L.size(), "not all can be learnt");
        p->emitToUi = nullptr;
    }

    say ("MIDI learn: what is taken already is refused aloud; one number, one control; learnt again it moves over");
    {
        auto cc = [] (int n, int v) { return juce::MidiMessage::controllerEvent (1, n, v); };
        auto p = make(); p->handleUiMessage (msg ({ { "k", "ready" } })); juce::String no; int told = 0; juce::var map; p->emitToUi = [&] (const juce::String& k, const juce::var& v) { if (k == "learnNo") { no = v.toString(); ++told; } if (k == "ccmap") map = v; };
        auto arm = [&] (const char* id) { p->handleUiMessage (msg ({ { "k", "learn" }, { "id", id }, { "on", true } })); };
        std::vector<int> taken; for (int c = 0; c < 128; ++c) if (MidiLearn::reserved (c)) taken.push_back (c);
        for (int c : taken)
        {
            arm ("cutoff"); no = {}; play (*p, 256, 256, { { 0, cc (c, 5) } }); if (fault == 11) p->midiLearn.takeRefused(); p->timerCallback();
            CHECK (no.isNotEmpty(), "controller " + juce::String (c) + " is refused in silence"); CHECK (p->midiLearn.map[(size_t) c].load() == -1, juce::String (c) + " was bound"); CHECK (p->midiLearn.learnIdx.load() >= 0, "it stopped waiting after " + juce::String (c));
        }
        no = {}; play (*p, 256, 256, { { 0, juce::MidiMessage::pitchWheel (1, 9000) } }); p->timerCallback(); CHECK (no.containsIgnoreCase ("pitch"), "the pitch wheel: " + no);
        no = {}; play (*p, 256, 256, { { 0, juce::MidiMessage::channelPressureChange (1, 50) } }); p->timerCallback(); CHECK (no.isNotEmpty(), "pressure is refused in silence");
        play (*p, 256, 256, { { 0, cc (74, 64) } }); p->timerCallback(); CHECK (p->midiLearn.toString (p->ids) == "74=cutoff", "after all that: " + p->midiLearn.toString (p->ids));
        told = 0; for (int c : taken) play (*p, 256, 256, { { 0, cc (c, 5) } }); p->timerCallback(); CHECK (told == 0, "it complains when nothing is awaited");
        std::printf ("     %d controllers, the pitch wheel and pressure are refused, each with a word\n", (int) taken.size());
        arm ("snap"); play (*p, 256, 256, { { 0, cc (74, 127) } }); p->timerCallback(); CHECK (p->midiLearn.toString (p->ids) == "74=snap", "one number on two controls: " + p->midiLearn.toString (p->ids));
        arm ("snap"); play (*p, 256, 256, { { 0, cc (75, 0) } }); p->timerCallback(); CHECK (p->midiLearn.toString (p->ids) == "75=snap", "learnt again: " + p->midiLearn.toString (p->ids)); const float cut = val (*p, "cutoff"); play (*p, 256, 256, { { 0, cc (74, 3) } }); CHECK (val (*p, "cutoff") == cut, "the old number still moves something");
        arm ("cutoff"); p->handleUiMessage (msg ({ { "k", "learn" }, { "id", "cutoff" }, { "on", false } })); play (*p, 256, 256, { { 0, cc (80, 1) } }); CHECK (p->midiLearn.map[80].load() == -1, "called off, it learnt all the same");
        arm ("cutoff"); arm ("bite"); play (*p, 256, 256, { { 0, cc (81, 1) } }); CHECK (p->midiLearn.toString (p->ids) == "75=snap,81=bite", "the last one asked is not the one learnt: " + p->midiLearn.toString (p->ids));
        arm ("cutoff"); p->emitToUi = nullptr; p->uiClosed(); play (*p, 256, 256, { { 0, cc (82, 1) } }); CHECK (p->midiLearn.map[82].load() == -1, "with the window closed it goes on waiting");
        arm ("no_such"); play (*p, 256, 256, { { 0, cc (83, 1) } }); CHECK (p->midiLearn.map[83].load() == -1, "a control that is not there was learnt");
    }

    say ("the MIDI map stays: through sounds, own sounds, undo, the window closed and opened, the project saved and loaded");
    {
        auto p = make(); for (int i = 0; i < 40; ++i) p->midiLearn.bind (66 + i / 8 * 8 + i % 8 < 98 ? 66 + i : 200, i * 2); p->midiLearn.bind (21, an::NUM_PARAMS + 1); p->midiLearn.bind (22, an::NUM_PARAMS + 4);
        const auto was = p->midiLearn.toString (p->learnIds); auto same = [&] (Proc& x, const char* after) { CHECK (x.midiLearn.toString (x.learnIds) == was, juce::String ("the map changed after ") + after); }; CHECK (was.contains ("bwfx_macro5"), "no macro in the map: " + was);
        for (int i = 0; i < an::numPresets(); ++i) { p->handleUiMessage (msg ({ { "k", "factory" }, { "i", i } })); play (*p, 512, 256); if (fault == 12) p->midiLearn.clear(); } same (*p, "all factory sounds");
        p->handleUiMessage (msg ({ { "k", "keep" }, { "to", "a1" } })); p->saveUserSound ("MAPPED"); p->loadFactory (2); CHECK (p->loadUserSound ("MAPPED.json"), "the sound is not there"); same (*p, "a sound of one's own"); CHECK (! p->patchFolder().getChildFile ("MAPPED.json").loadFileAsString().contains ("ccmap"), "the map got into a sound"); p->patchFolder().getChildFile ("MAPPED.json").deleteFile();
        p->handleUiMessage (msg ({ { "k", "restore" }, { "from", "a1" }, { "to", "b1" } })); same (*p, "undo"); p->uiClosed(); juce::var st; p->emitToUi = [&] (const juce::String& k, const juce::var& v) { if (k == "initialState" || k == "ccmap") st = v; }; p->handleUiMessage (msg ({ { "k", "hello" } })); p->handleUiMessage (msg ({ { "k", "ready" } })); p->midiLearn.dirty = true; p->timerCallback(); CHECK ((int) st.getProperty ("map", {}).getProperty ("bwfx_macro2", -1) == 21, "a window opened again is not told the map"); p->emitToUi = nullptr; same (*p, "closing the window");
        p->prepareToPlay (44100, 128); same (*p, "a new sample rate"); juce::MemoryBlock mb; p->getStateInformation (mb); if (fault == 13) mb.reset(); auto q = make(); q->midiLearn.bind (109, 3); q->setStateInformation (mb.getData(), (int) mb.getSize()); same (*q, "the project");
        play (*q, 512, 256, { { 0, juce::MidiMessage::controllerEvent (16, 21, 127) } }); CHECK (q->apvts.getRawParameterValue ("bwfx_macro2")->load() == 1.f, "loaded, it moves nothing");
        std::printf ("     %d numbers kept through %d sounds and a project\n", juce::StringArray::fromTokens (was, ",", "").size(), an::numPresets());
    }

    say ("learning and turning while notes sound: exactly what the same move by the host sounds like, so no step of its own");
    {
        float worst = 0; juce::String where; int heard = 0;
        for (int i = 0; i < an::NUM_PARAMS + 5; ++i)
        {
            auto a = make(), b = make(); for (auto* x : { a.get(), b.get() }) { x->loadFactory (12); x->bwfxRack.setEnabled (7, true); play (*x, 4800, 256); play (*x, 9600, 256, { { 0, on (33) } }); }
            const auto id = a->learnIds[i]; const bool mac = i >= an::NUM_PARAMS; a->handleUiMessage (msg ({ { "k", "learn" }, { "id", id }, { "on", true } }));
            auto* q = b->apvts.getParameter (id); const float base = q->getValue(); juce::ignoreUnused (base);
            Buf x (2, 0), y (2, 0); float d = 0, moved = 0; const int vs[] = { 0, 127, 64, 10, 90 };
            for (int v : vs) for (int part = 0; part < 8; ++part)
            {   //  a controller at the head of a block counts from the next one on; the rack's macros at once
                std::vector<Ev> ev; if (part == 0) ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 74, v) });
                if (part == (mac ? 0 : 1)) q->setValueNotifyingHost (! mac && an::SPECS[i].kind != an::K_CHOICE && an::SPECS[i].lo == -an::SPECS[i].hi ? (v <= 64 ? v / 128.f : .5f + (v - 64) / 126.f) : (float) v / 127.f); if (fault == 14 && i == 5 && part == 4) q->setValueNotifyingHost (0.77f);
                x = play (*a, 256, 256, ev); y = play (*b, 256, 256);
                for (int c = 0; c < 2; ++c) for (int k = 0; k < 256; ++k) { d = juce::jmax (d, std::abs (x.getSample (c, k) - y.getSample (c, k))); moved = juce::jmax (moved, std::abs (x.getSample (c, k))); }
            }
            CHECK (std::isfinite (moved) && moved <= 1.5f, id + " by controller over a note: " + juce::String (moved)); if (d > worst) { worst = d; where = id; } CHECK (d < 1e-6f, id + " by controller sounds " + juce::String (d) + " different from the same move by the host"); heard += moved > 0.001f;
        }
        std::printf ("     %d controls, greatest difference %.2e %s; a note sounded in %d of them\n", an::NUM_PARAMS + 5, worst, where.toRawUTF8(), heard);
        auto p = make(); p->loadFactory (12); juce::Random r (5); bool fine = true; for (int k = 0; k < 4000 && fine; ++k)
        {
            if (r.nextInt (4) == 0) p->handleUiMessage (msg ({ { "k", r.nextInt (5) ? "learn" : "unlearn" }, { "id", p->learnIds[r.nextInt (p->learnIds.size())] }, { "on", r.nextInt (6) > 0 } }));
            std::vector<Ev> ev; for (int e = 0; e < 4; ++e) ev.push_back ({ r.nextInt (200), juce::MidiMessage::controllerEvent (1 + r.nextInt (16), r.nextInt (120), r.nextInt (128)) }); if (r.nextInt (5) == 0) ev.push_back ({ 0, on (24 + r.nextInt (24)) }); std::sort (ev.begin(), ev.end(), [] (const Ev& a, const Ev& b) { return a.at < b.at; });
            const float m = peak (play (*p, 200, 200, ev), 0, 200); fine = std::isfinite (m) && m <= 1.f; if (r.nextInt (200) == 0) p->loadFactory (r.nextInt (an::numPresets())); p->timerCallback();
        }
        CHECK (fine, "wild learning and turning went out of bounds");
    }

    say ("sounds of your own: save, load, the player's volume left alone, delete to a folder");
    {
        auto p = make(); p->loadFactory (3); p->setParamById ("dirt", 0.123f, false); p->setParamById ("volume", -9.f, false); p->bwfxRack.setEnabled (8, true);
        const auto rack = p->bwfxRack.toJson(); CHECK (p->saveUserSound ("My: first/one"), "it was not saved"); CHECK (! p->saveUserSound ("   "), "a sound without a name was saved");
        const auto files = p->userSoundFiles(); CHECK (files.size() == 1 && p->patchFolder() == tmp.getChildFile ("patches"), "the file is not where it should be: " + files.joinIntoString (","));
        auto q = make(); q->setParamById ("volume", -3.f, false); q->setParamById ("bend_range", 7.f, false); if (fault != 4) CHECK (q->loadUserSound (files[0]), "it was not loaded"); juce::String w;
        CHECK (std::abs (val (*q, "dirt") - 0.123f) < 1e-4f, "DIRT did not come back"); CHECK (std::abs (val (*q, "volume") + 3.f) < 1e-3f && val (*q, "bend_range") == 7.f, "a sound changed the player's own settings"); CHECK (q->bwfxRack.toJson() == rack, "the rack did not come back with the sound"); CHECK (q->currentSoundName() == "My: first/one", "the name: " + q->currentSoundName());
        q->loadFactory (0); CHECK (! q->bwfxRack.getEnabled (8), "a factory sound kept the rack of the one before"); CHECK (! q->loadUserSound ("..\\..\\secrets.json") && ! q->loadUserSound ("none.json"), "a file outside the folder was read");
        CHECK (p->deleteUserSound (files[0]) && p->userSoundFiles().isEmpty() && p->patchFolder().getChildFile ("Deleted").getNumberOfChildFiles (juce::File::findFiles) == 1, "deleting did not move it to Deleted");
    }

    say ("two names that Windows gives one file: the second never writes over the first; a name saved again replaces its own");
    {
        auto p = make(); auto names = [&] { juce::StringArray a; for (auto& f : p->userSoundFiles()) a.add (juce::JSON::parse (p->patchFolder().getChildFile (f).loadFileAsString()).getProperty ("name", "?").toString()); a.sort (false); return a.joinIntoString ("|"); };
        auto dirtOf = [&] (const juce::String& name) { for (auto& f : p->userSoundFiles()) { const auto v = juce::JSON::parse (p->patchFolder().getChildFile (f).loadFileAsString()); if (v.getProperty ("name", "").toString() == name) return (float) v.getProperty ("params", {}).getProperty ("dirt", -1); } return -1.f; };
        float d = .1f; for (const char* n : { "A/B", "AB", "A:B", "A?B" }) { p->setParamById ("dirt", d, false); CHECK (p->saveUserSound (n), juce::String (n) + " was not saved"); d += .1f; }
        CHECK (names() == "A/B|A:B|A?B|AB", "after four names: " + names()); CHECK (std::abs (dirtOf ("A/B") - .1f) < 1e-4f && std::abs (dirtOf ("AB") - .2f) < 1e-4f, "one holds the other's sound");
        p->setParamById ("dirt", .9f, false); p->saveUserSound ("A/B"); p->setParamById ("dirt", .8f, false); p->saveUserSound ("ab"); if (fault == 15) p->saveUserSound ("A B"); CHECK (p->userSoundFiles().size() == 4 && std::abs (dirtOf ("A/B") - .9f) < 1e-4f && std::abs (dirtOf ("ab") - .8f) < 1e-4f && std::abs (dirtOf ("A:B") - .3f) < 1e-4f, "saving again: " + names());
        p->patchFolder().getChildFile ("NOTES.json").replaceWithText ("{ not a sound"); p->saveUserSound ("NOTES"); CHECK (p->patchFolder().getChildFile ("NOTES.json").loadFileAsString() == "{ not a sound", "a strange file was written over");
        for (auto& f : p->userSoundFiles()) p->patchFolder().getChildFile (f).deleteFile();
    }

    say ("a deleted sound is no longer the one shown; an undo step or a project whose file is gone says so");
    {
        auto p = make(); juce::var s; p->emitToUi = [&] (const juce::String& k, const juce::var& v) { if (k == "sound") s = v; }; p->setParamById ("dirt", .37f, false); p->saveUserSound ("GOING"); CHECK (s.getProperty ("kind", "").toString() == "user" && ! (bool) s.getProperty ("edited", true), "saved, it is not the sound shown");
        p->handleUiMessage (msg ({ { "k", "keep" }, { "to", "a1" } })); juce::MemoryBlock pr; p->getStateInformation (pr); if (fault != 16) p->handleUiMessage (msg ({ { "k", "userDelete" }, { "file", "GOING.json" } }));
        CHECK (s.getProperty ("kind", "").toString() == "none" && s.getProperty ("name", "").toString() != "GOING" && s.getProperty ("file", "x").toString().isEmpty() && (bool) s.getProperty ("edited", false), "deleted, the panel still has " + s.getProperty ("name", "").toString() + " as " + s.getProperty ("kind", "").toString()); CHECK (std::abs (val (*p, "dirt") - .37f) < 1e-4f, "deleting changed what is heard");
        p->handleUiMessage (msg ({ { "k", "ready" } })); for (int i = 0; i < 4; ++i) p->timerCallback(); p->handleUiMessage (msg ({ { "k", "hello" } })); CHECK ((bool) s.getProperty ("edited", false), "a moment later it is no longer marked");
        p->handleUiMessage (msg ({ { "k", "factory" }, { "i", 3 } })); CHECK (s.getProperty ("kind", "").toString() == "factory" && ! (bool) s.getProperty ("edited", true), "the next sound is marked too"); p->handleUiMessage (msg ({ { "k", "restore" }, { "from", "a1" }, { "to", "b1" } })); CHECK (s.getProperty ("kind", "").toString() == "none" && std::abs (val (*p, "dirt") - .37f) < 1e-4f, "undo brings back a file that is not there"); p->emitToUi = nullptr;
        auto q = make(); q->setStateInformation (pr.getData(), (int) pr.getSize()); CHECK (q->currentSoundName() == "GOING" && std::abs (val (*q, "dirt") - .37f) < 1e-4f, "a project of a sound whose file is gone");
    }

    say ("undo: 60 changes of sound back, 60 forward, each as it was");
    {
        auto p = make(); int lost = 0; p->emitToUi = [&] (const juce::String& k, const juce::var& v) { if (k == "notice" && v.toString().contains ("no longer")) ++lost; }; const int N = 90, K = fault == 17 ? 70 : 60; std::vector<juce::String> at { p->currentSoundName() };
        for (int i = 1; i <= N; ++i) { p->handleUiMessage (msg ({ { "k", "keep" }, { "to", "a" + juce::String (i) } })); p->handleUiMessage (msg ({ { "k", "factory" }, { "i", i % an::numPresets() } })); at.push_back (p->currentSoundName()); }
        int wrong = 0; for (int go = 0; go < 2; ++go) { for (int i = N; i > N - K; --i) { p->handleUiMessage (msg ({ { "k", "restore" }, { "from", "a" + juce::String (i) }, { "to", "b" + juce::String (i) } })); wrong += p->currentSoundName() != at[(size_t) i - 1]; } for (int i = N - K + 1; i <= N; ++i) { p->handleUiMessage (msg ({ { "k", "restore" }, { "from", "b" + juce::String (i) }, { "to", "a" + juce::String (i) } })); wrong += p->currentSoundName() != at[(size_t) i]; } }
        std::printf ("     %d steps, %d wrong, %d forgotten\n", 4 * K, wrong, lost); CHECK (wrong == 0 && lost == 0, juce::String (lost) + " steps forgotten, " + juce::String (wrong) + " wrong"); p->emitToUi = nullptr;
    }

    say ("a value typed in the host's own list: every parameter reads its own text back, and what a player would write");
    {
        auto p = make(); int n = 0, off = 0; for (auto* q : p->getParameters())
        {
            ++n; bool good = true; const int S = q->getNumSteps(); for (int k = 0; k <= 40; ++k)
            {   //  as near as the printed text says it: the text that comes back must be the same
                const float v = S < 100 ? (float) (k % S) / (float) (S - 1) : (float) k / 40.f; const auto t = q->getText (v, 64), back = q->getText (q->getValueForText (t), 64);
                if (back != t) { if (good) CHECK (false, q->getName (64) + ": \"" + t + "\" is read as \"" + back + "\""); good = false; }
            }
            off += ! good;
        }
        struct T { const char* id; const char* text; float want; }; const T L[] = { { "hit", "50 %", .5f }, { "hit", "50", .5f }, { "hit", "12,5%", .125f }, { "hit", "400", 1.f }, { "cutoff", "3.64 kHz", 3640.f }, { "cutoff", "3,64k", 3640.f }, { "cutoff", "440", 440.f }, { "cutoff", "5", 30.f }, { "length", "600 ms", .6f }, { "length", "1.5 s", 1.5f }, { "length", "2s", 2.f }, { "length", "250", .25f }, { "length", "1.5", 1.5f },
            { "volume", "-12 dB", -12.f }, { "volume", "off", -36.f }, { "glide", "OFF", .005f }, { "glide", "30 ms", .03f }, { "b_pitch", "+7 st", 7.f }, { "b_pitch", "-12", -12.f }, { "filt_type", "COMB", 2.f }, { "filt_type", "thr", 3.f }, { "lfo1_sync", "NOTE", 16.f }, { "lfo1_sync", "1/8 T", 10.f }, { "b_beat", "1/1", 1.f }, { "b_beat", "1/16", 5.f }, { "lfo1_amt", "-30 %", -.3f }, { "b_fine", "-7 ct", -7.f }, { "snap", "7.5 st", 7.5f }, { "attack", "on", 1.f }, { "core_too", "OFF", 0.f }, { "octave", "-2 oct", -2.f }, { "uni_voices", "5", 5.f }, { "bwfx_macro1", "50 %", .5f }, { "bwfx_macro3", "12,5", .125f }, { "bwfx_macro5", "100", 1.f } };
        for (auto& t : L) { auto* q = p->apvts.getParameter (t.id); const float got = q->convertFrom0to1 (q->getValueForText (fault == 18 && t.want == .5f ? "51 %" : t.text)); CHECK (std::abs (got - t.want) < 2e-3f * juce::jmax (.1f, std::abs (t.want)), juce::String (t.id) + " \"" + t.text + "\" gives " + juce::String (got)); }
        std::printf ("     %d of %d parameters read their own text back\n", n - off, n);
    }

    say ("a controller on a control with two sides: 64 is exactly the middle, 0 and 127 the ends, every step still there");
    {
        auto p = make(); int two = 0; for (int i = 0; i < an::NUM_PARAMS; ++i) { const auto& s = an::SPECS[i]; if (s.kind == an::K_CHOICE || s.lo != -s.hi) continue; ++two; p->midiLearn.bind (30, i); std::set<float> seen; float was = -1e9f; bool up = true;
            for (int v = 0; v < 128; ++v) { play (*p, 16, 16, { { 0, juce::MidiMessage::controllerEvent (1, 30, v) } }); const float x = val (*p, s.id) + (fault == 19 ? .01f : 0.f); up = up && x >= was; was = x; seen.insert (x); if (v == 0) CHECK (x == s.lo, juce::String (s.id) + " at 0: " + juce::String (x)); if (v == 64) CHECK (x == 0.f, juce::String (s.id) + " at 64: " + juce::String (x)); if (v == 127) CHECK (x == s.hi, juce::String (s.id) + " at 127: " + juce::String (x)); }
            CHECK (up, juce::String (s.id) + " does not go one way"); if (s.kind == an::K_INT) CHECK ((int) seen.size() == (int) std::lround (s.hi - s.lo) + 1, juce::String (s.id) + " has only " + juce::String ((int) seen.size()) + " steps"); }
        std::printf ("     %d such controls\n", two); CHECK (two >= 6, "only " + juce::String (two));
    }

    say ("sounds and projects from before: a parameter that is gone is passed over, one that was not there yet is at its default");
    {
        auto p = make(); p->loadFactory (3); p->setParamById ("dirt", 0.321f, false); p->saveUserSound ("OLD"); const auto f = p->patchFolder().getChildFile ("OLD.json");
        auto v = juce::JSON::parse (f.loadFileAsString()); auto* o = v.getProperty ("params", {}).getDynamicObject(); CHECK (o != nullptr, "the file has no params");
        if (o != nullptr) { o->setProperty ("aux1_fine", 9.0); o->setProperty ("aux3_fine", -4.0); for (auto* gone : { "b_beat", "lfo1_range", "lfo2_range" }) o->removeProperty (gone); f.replaceWithText (juce::JSON::toString (v)); }
        auto q = make(); q->setParamById ("b_beat", 3.f, false); q->setParamById ("lfo1_range", 2.f, false); CHECK (q->loadUserSound ("OLD.json"), "an old sound is refused"); CHECK (std::abs (val (*q, "dirt") - 0.321f) < 1e-4f && val (*q, "b_beat") == 0.f && val (*q, "lfo1_range") == 0.f, "an old sound came back wrong"); const Buf a = play (*q, 12000, 256, { { 0, on (33) } }); CHECK (peak (a, 0, 12000) > 0.05f && peak (a, 0, 12000) <= 1.f, "an old sound does not play");
        juce::MemoryBlock m; p->getStateInformation (m); auto xml = juce::AudioProcessor::getXmlFromBinary (m.getData(), (int) m.getSize()); CHECK (xml != nullptr, "no state");
        for (auto* gone : { "b_beat", "lfo1_range", "lfo2_range" }) if (auto* c = xml->getChildByAttribute ("id", gone)) xml->removeChildElement (c, true);
        auto* e = xml->createNewChildElement ("PARAM"); e->setAttribute ("id", "aux2_fine"); e->setAttribute ("value", 7.0); juce::MemoryBlock m2; juce::AudioProcessor::copyXmlToBinary (*xml, m2);
        auto r = make(); r->setParamById ("b_beat", 3.f, false); r->setParamById ("lfo1_range", 2.f, false); r->setStateInformation (m2.getData(), (int) m2.getSize()); CHECK (std::abs (val (*r, "dirt") - 0.321f) < 1e-4f, "an old project came back wrong"); CHECK (val (*r, "b_beat") == 0.f && val (*r, "lfo1_range") == 0.f, "an old project kept values that were not in it"); CHECK (peak (play (*r, 12000, 256, { { 0, on (33) } }), 0, 12000) > 0.05f, "an old project does not play");
        f.deleteFile();
    }

    say ("the panel's side: told everything until it answers, echoes, touches, undo of a sound, closing lets go");
    {
        auto p = make(); std::map<juce::String, int> n; juce::var last, text; p->emitToUi = [&] (const juce::String& k, const juce::var& v) { ++n[k]; if (k == "hostParam") last = v; if (k == "texts") text = v; };
        for (int i = 0; i < 12; ++i) p->timerCallback(); CHECK (n["initialState"] >= 2, "it was told only " + juce::String (n["initialState"]) + " times"); CHECK (n["meter"] == 0, "the meter was sent to a panel that was not ready");
        p->handleUiMessage (msg ({ { "k", "ready" } })); n.clear(); p->timerCallback(); p->timerCallback(); CHECK (n["initialState"] == 0 && n["hostParam"] == 0, "it goes on repeating itself");
        n.clear(); for (int i = 0; i < 20; ++i) { play (*p, 1600, 256); p->timerCallback(); } CHECK (n["meter"] == 0, "the meter runs in silence");
        for (int i = 0; i < 8; ++i) p->timerCallback(); CHECK (n["still"] == 1, "the silent picture was made " + juce::String (n["still"]) + " times for one state of the knobs");
        { p->setParamById ("dirt", 0.05f, false); const auto t0 = juce::Time::getMillisecondCounterHiRes(); for (int i = 0; i < 4; ++i) p->timerCallback(); const double ms = juce::Time::getMillisecondCounterHiRes() - t0; std::printf ("     a new silent picture takes %.1f ms\n", ms); CHECK (n["still"] == 2 && ms < 60.0, "a move in silence does not give a new picture, or takes too long"); }
        p->setParamById ("cutoff", 1234.f, false); n["hostParam"] = 0; p->timerCallback(); CHECK (n["hostParam"] == 1 && std::abs ((float) last.getProperty ("cutoff", 0) - 1234.f) < 0.5f, "a move of the host does not reach the panel");
        n.clear(); if (fault != 5) p->handleUiMessage (msg ({ { "k", "p" }, { "id", "cutoff" }, { "v", 500.0 } })); else p->setParamById ("cutoff", 500.f, false); p->timerCallback(); CHECK (std::abs (val (*p, "cutoff") - 500.f) < 0.1f && n["hostParam"] == 0, "the panel's own move is sent back to it"); CHECK (text.getProperty ("cutoff", "").toString() == "500 Hz", "the engine's text for the panel's own move did not come: " + text.getProperty ("cutoff", "").toString());
        p->setParamById ("lfo1_range", 0.f, false); p->setParamById ("lfo1_sync", 0.f, false); p->setParamById ("lfo1_rate", 40.f, false); p->timerCallback(); p->setParamById ("lfo1_range", 3.f, false); p->timerCallback(); CHECK (text.getProperty ("lfo1_rate", "").toString() == "10.00 kHz", "RATE does not follow RANGE: " + text.getProperty ("lfo1_rate", "").toString()); p->setParamById ("b_beat", 4.f, false); p->setParamById ("b_pitch", -2.f, false); p->timerCallback(); CHECK (text.getProperty ("b_pitch", "").toString() == "/3", "B PITCH on the beat reads " + text.getProperty ("b_pitch", "").toString()); p->setParamById ("b_beat", 0.f, false); p->setParamById ("b_pitch", 0.f, false); p->setParamById ("lfo1_range", 0.f, false);
        p->handleUiMessage (msg ({ { "k", "p" }, { "id", "cutoff" }, { "v", std::numeric_limits<double>::quiet_NaN() } })); CHECK (std::abs (val (*p, "cutoff") - 500.f) < 0.1f, "a value that is no number was taken");
        p->handleUiMessage (msg ({ { "k", "keep" }, { "to", "a1" } })); p->handleUiMessage (msg ({ { "k", "factory" }, { "i", 9 } })); CHECK (p->currentSoundName() == an::preset (9).name, "the sound was not changed");
        p->handleUiMessage (msg ({ { "k", "restore" }, { "from", "a1" }, { "to", "b1" } })); CHECK (p->currentSoundName() == an::preset (0).name && std::abs (val (*p, "cutoff") - 500.f) < 0.1f, "undo did not bring the changed sound back"); p->handleUiMessage (msg ({ { "k", "restore" }, { "from", "b1" }, { "to", "a1" } })); CHECK (p->currentSoundName() == an::preset (9).name, "redo");
        p->handleUiMessage (msg ({ { "k", "n" }, { "n", 33 }, { "on", true }, { "vel", 0.9 } })); p->handleUiMessage (msg ({ { "k", "g" }, { "id", "attack" }, { "on", true } })); p->handleUiMessage (msg ({ { "k", "p" }, { "id", "attack" }, { "v", 1.0 } }));
        n.clear(); play (*p, 12000, 256); p->timerCallback(); CHECK (n["meter"] == 1, "a note from the panel does not reach the meter"); CHECK (p->engine().meter().attack > 0.2f, "ATTACK does not reach the engine");
        p->emitToUi = nullptr; if (fault != 6) p->uiClosed(); play (*p, 256, 256); CHECK (val (*p, "attack") == 0.f, "closing the panel left ATTACK on"); play (*p, (int) SR * 12, 256); CHECK (peak (play (*p, 4800, 256), 0, 4800) == 0.f, "closing the panel left a note sounding");
    }

    say ("skins and hints are the player's own: kept for the next window, in no sound and no project, and no host parameter");
    {
        auto p = make(); const juce::String mine = "{\"skin\":\"steel\",\"wander\":false,\"secs\":45}"; auto told = [] (Proc& x) { juce::String s = "nothing"; x.emitToUi = [&] (const juce::String& k, const juce::var& v) { if (k == "initialState") s = v.getProperty ("prefs", "none").toString(); }; for (int i = 0; i < 12; ++i) x.timerCallback(); x.emitToUi = nullptr; return s; };
        juce::MemoryBlock before, after; p->getStateInformation (before); const int np = p->getParameters().size(); int asked = 0; p->onUiWidth = [&] (int w) { asked = w; };
        if (fault != 8) p->handleUiMessage (msg ({ { "k", "prefs" }, { "v", mine } })); p->handleUiMessage (msg ({ { "k", "prefs" }, { "v", "no such thing" } })); p->handleUiMessage (msg ({ { "k", "size" }, { "w", 1750 } })); p->onUiWidth = nullptr; p->handleUiMessage (msg ({ { "k", "size" }, { "w", 900 } }));
        CHECK (asked == 1750, "the size asked for is not passed on"); p->getStateInformation (after); CHECK (before == after && p->getParameters().size() == np, "a skin got into the project"); CHECK (told (*p) == mine, "the window is told " + told (*p));
        p->saveUserSound ("SKINNED"); const auto f = p->patchFolder().getChildFile ("SKINNED.json"); CHECK (f.existsAsFile() && ! f.loadFileAsString().contains ("steel"), "a skin got into a sound"); f.deleteFile();
        p.reset(); auto q = make(); CHECK (told (*q) == mine, "opened again: " + told (*q));
    }

    say ("a wild hour: random parameters, notes, block sizes, rack - finite, under the ceiling, and silent afterwards");
    {
        auto p = make (512); Head h; p->setPlayHead (&h); juce::Random r (99); float top = 0; bool ok = true; double beats = 0;
        for (int k = 0; k < 1500 && ok; ++k)
        {
            const int n = 1 + r.nextInt (900); Buf b (2, n); juce::MidiBuffer m;
            for (int i = 0; i < 3; ++i) p->setParamById (an::SPECS[r.nextInt (an::NUM_PARAMS)].id, 0, false), p->apvts.getParameter (an::SPECS[r.nextInt (an::NUM_PARAMS)].id)->setValueNotifyingHost (r.nextFloat());
            if (r.nextInt (3) == 0) m.addEvent (r.nextBool() ? on (20 + r.nextInt (50), r.nextFloat()) : off (20 + r.nextInt (50)), r.nextInt (n)); if (r.nextInt (300) == 0) p->loadFactory (r.nextInt (an::numPresets()));
            if (r.nextInt (20) == 0) m.addEvent (juce::MidiMessage::pitchWheel (1, r.nextInt (16384)), 0); if (r.nextInt (20) == 0) m.addEvent (juce::MidiMessage::controllerEvent (1, r.nextInt (120), r.nextInt (128)), 0);
            h.ppq = beats; p->processBlock (b, m); beats += n / SR * h.bpm / 60.0; const float q = b.getMagnitude (0, n); ok = std::isfinite (q); top = juce::jmax (top, q); if (fault == 7 && k == 700) top = 1.5f;
        }
        std::printf ("     loudest sample %.3f\n", top); CHECK (ok && top <= 1.0f, "it went out of bounds: " + juce::String (top));
        p->handleUiMessage (msg ({ { "k", "allOff" } })); p->loadFactory (0); play (*p, (int) SR * 10, 512); CHECK (peak (play (*p, 4800, 512), 0, 4800) == 0.f, "it does not fall silent"); p->setPlayHead (nullptr);
    }

    soundHostTest();
    say ("MORPH: at 0 the sound itself to the last bit, at 100 % exactly the other one, in between every control on its way");
    {
        const int F = an::numPresets(); float worst0 = 0, worst1 = 0; int nothing = 0;
        for (int a = 0; a < F; a += 7)
        {
            const int b = (a * 5 + 11) % F; if (a == b) continue;
            auto p = make(), q = make(), r = make(); p->loadFactory (a); q->loadFactory (a); r->loadFactory (b);
            p->setMorphToFactory (b); for (auto* x : { p.get(), q.get(), r.get() }) x->prepareToPlay (SR, 256);
            const Buf A0 = play (*p, 48000, 256, { { 0, on (33) }, { 20000, off (33) }, { 24000, on (40) } }), A1 = play (*q, 48000, 256, { { 0, on (33) }, { 20000, off (33) }, { 24000, on (40) } }), B1 = play (*r, 48000, 256, { { 0, on (33) }, { 20000, off (33) }, { 24000, on (40) } });
            auto d = [] (const Buf& x, const Buf& y) { float m = 0; for (int c = 0; c < 2; ++c) for (int i = 0; i < x.getNumSamples(); ++i) m = juce::jmax (m, std::abs (x.getSample (c, i) - y.getSample (c, i))); return m; };
            worst0 = juce::jmax (worst0, d (A0, A1));
            auto s = make(); s->loadFactory (a); s->setMorphToFactory (b); s->setParamById ("morph", fault == 30 ? 0.97f : 1.f, false); s->prepareToPlay (SR, 256);
            const Buf M = play (*s, 48000, 256, { { 0, on (33) }, { 20000, off (33) }, { 24000, on (40) } }); worst1 = juce::jmax (worst1, d (M, B1));
            auto h = make(); h->loadFactory (a); h->setMorphToFactory (b); h->setParamById ("morph", 0.5f, false); h->prepareToPlay (SR, 256); const Buf H = play (*h, 48000, 256, { { 0, on (33) }, { 20000, off (33) }, { 24000, on (40) } });
            if (d (H, A1) < 0.001f || d (H, B1) < 0.001f) ++nothing;
            const auto v = h->heardValues();
            for (int i = 0; i < an::NUM_PARAMS; ++i)
            {
                if (an::SPECS[i].flags & an::F_NOSTORE) continue;
                const float x = val (*q, an::SPECS[i].id), y = val (*r, an::SPECS[i].id), g = v[(size_t) i];
                if (an::SPECS[i].kind == an::K_CHOICE || an::SPECS[i].kind == an::K_INT || an::SPECS[i].kind == an::K_ONOFF) CHECK (std::abs (g - x) < 1e-4f || std::abs (g - y) < 1e-4f, juce::String ("a choice between two: ") + an::SPECS[i].id);
                else CHECK (std::abs (2.f * an::valueToNorm (i, g) - an::valueToNorm (i, x) - an::valueToNorm (i, y)) < 2e-3f, juce::String ("not half way: ") + an::SPECS[i].id);
            }
        }
        std::printf ("     away from the sound itself at 0: %g, from the other at 100 %%: %g\n", worst0, worst1);
        CHECK (worst0 == 0.f, "a sound to go to changes the sound at 0"); CHECK (worst1 < 2e-4f, "at 100 % it is not the other sound"); CHECK (nothing == 0, juce::String (nothing) + " pairs sound like one end half way");
    }

    say ("MORPH: a jump of the host's makes no step; nothing chosen, nothing happens; another sound starts at 0; offline twice the same");
    {
        //  the sharpest bend of the wave: a step would stand out against what either sound does by itself
        auto sharp = [] (const Buf& x, int from, int n) { float m = 0; for (int i = from + 1; i < from + n - 1; ++i) m = juce::jmax (m, std::abs (x.getSample (0, i + 1) - 2 * x.getSample (0, i) + x.getSample (0, i - 1))); return m; };
        float worst = 0; const int F = an::numPresets();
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
        p->handleUiMessage (msg ({ { "k", "morphTo" }, { "kind", "factory" }, { "i", 9 } })); CHECK (p->morphToName() == an::preset (9).name, "the panel cannot choose"); p->handleUiMessage (msg ({ { "k", "factory" }, { "i", 3 } }));
        CHECK (val (*p, "morph") == 0.f && p->morphToName() == an::preset (9).name, "another sound does not start at 0, or the sound to go to is lost");
        p->handleUiMessage (msg ({ { "k", "morphTo" }, { "kind", "none" } })); CHECK (p->morphToName().isEmpty(), "NO SOUND does not take it away");
    }

    say ("MORPH: the other sound is saved whole with the project, its file may be gone; the rack goes along and the loaded sound's own is kept");
    {
        auto p = make(); p->loadFactory (4); p->setParamById ("cutoff", 777.f, false); p->bwfxRack.setEnabled (0, true); p->bwfxRack.setParam (0, 0, p->bwfxRack.getParam (0, 0)); p->saveUserSound ("MORPH GOAL"); const auto goal = p->heardValues();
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
        both[0]->setParamById ("morph", 1.f, false); const auto v = both[0]->heardValues(); for (int i = 0; i < an::NUM_PARAMS; ++i) if (! (an::SPECS[i].flags & an::F_NOSTORE)) CHECK (std::abs (v[(size_t) i] - goal[(size_t) i]) <= 1e-4f * juce::jmax (1.f, std::abs (goal[(size_t) i])), juce::String ("the saved goal differs: ") + an::SPECS[i].id);
        juce::MemoryBlock old; auto plain = make(); plain->getStateInformation (old); both[0]->setStateInformation (old.getData(), (int) old.getSize()); CHECK (both[0]->morphToName().isEmpty(), "a project without a goal keeps the one before");
    }

    mutateTest ({ 0, 17, 40 }, 33);
    say ("the rack is there and is heard");
    {
        auto p = make(), q = make(); p->bwfxRack.setEnabled (0, true); play (*p, 9600, 256); play (*q, 9600, 256); const Buf a = play (*p, 24000, 256, { { 0, on (33) } }), b = play (*q, 24000, 256, { { 0, on (33) } });
        double d = 0, s = 0; for (int i = 0; i < 24000; ++i) { d += std::pow (a.getSample (0, i) - b.getSample (0, i), 2); s += std::pow (b.getSample (0, i), 2); } CHECK (d > 0.001 * s, "TUBE in the rack changes nothing");
    }
    CHECK (house.exists() == houseWas, "the test touched the real patch folder");
    }
    tmp.deleteRecursively();
    std::printf ("\n%d checks, %d failed - %s\n", checks, fails, fails ? "FAILURES" : "ALL CLEAR");
    return fails ? 1 : 0;
}
