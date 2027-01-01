/*  pdhost - the real wrapper, as a DAW meets it: parameters, MIDI, state, sounds on disk.  No DAW, no audio device, no
    window, and never the house patch folder: everything is written to a temporary one.

      pdhost            the checks
      pdhost break <n>  the same with a fault put in on purpose; it must then fail (0..9)                          */
#include <JuceHeader.h>
#include <thread>
#include "PluginProcessor.h"
#include "bwfx_juce.h"

static int checks = 0, fails = 0, fault = -1;
static void CHECK (bool ok, const juce::String& what) { ++checks; if (! ok) { ++fails; std::printf ("  FAIL  %s\n", what.toRawUTF8()); } }
static void say (const char* s) { std::printf ("-- %s\n", s); }

using Proc = PocketAudioProcessor;
using Buf = juce::AudioBuffer<float>;
static const double SR = 48000.0;
static juce::File tmp;
static const int NP = pd::NUM_PARAMS;
static const char* ID (int i) { return pd::specs()[i].id; }

struct Head : juce::AudioPlayHead
{
    double bpm = 120, ppq = 0; bool rolling = true; int num = 4, den = 4;
    juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setBpm (bpm); p.setPpqPosition (ppq); p.setIsPlaying (rolling); p.setTimeSignature (TimeSignature { num, den }); const double bar = 4.0 * num / den; p.setPpqPositionOfLastBarStart (std::floor (ppq / bar) * bar); return p; }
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
static Buf play (Proc& p, int total, int bs, std::vector<Ev> ev = {}, Head* h = nullptr)
{
    Buf out (2, total), b (2, bs);
    for (int at = 0; at < total; at += bs)
    {
        const int n = juce::jmin (bs, total - at);
        b.setSize (2, n, false, false, true);
        juce::MidiBuffer mb;
        for (auto& e : ev) if (e.at >= at && e.at < at + n) mb.addEvent (e.m, e.at - at);
        p.processBlock (b, mb);
        if (h) h->ppq += n / SR * h->bpm / 60.0;
        for (int c = 0; c < 2; ++c) out.copyFrom (c, at, b, c, 0, n);
    }
    return out;
}
static float peak (const Buf& b, int from, int n) { return b.getMagnitude (from, n); }
static float val (Proc& p, const char* id) { return p.apvts.getRawParameterValue (id)->load(); }
static juce::MidiMessage on (int n, float v = 0.8f) { return juce::MidiMessage::noteOn (1, n, v); }
static juce::MidiMessage off (int n) { return juce::MidiMessage::noteOff (1, n); }
static juce::MidiMessage cc (int c, int v) { return juce::MidiMessage::controllerEvent (1, c, v); }
static juce::var msg (std::initializer_list<std::pair<const char*, juce::var>> l) { auto* o = new juce::DynamicObject(); for (auto& kv : l) o->setProperty (kv.first, kv.second); return juce::var (o); }
static bool sameSound (Proc& a, Proc& b, juce::String& which)
{
    for (int i = 0; i < NP; ++i) if (std::abs (pd::toNorm (i, val (a, ID (i))) - pd::toNorm (i, val (b, ID (i)))) > 1e-4f) { which = ID (i); return false; }
    return true;
}
//  curves, seeds and kept keys, without the values
static juce::String inside (Proc& p) { juce::StringArray k; for (auto& w : juce::StringArray::fromTokens (juce::String (p.engine().saveState()), " ", "")) if (w.contains ("curve=") || w.startsWith ("seed=") || w.startsWith ("blood=") || w.startsWith ("keep=")) k.add (w); return k.joinIntoString (" "); }
//  where a controller at v puts a control: 64 is the middle of one with two sides, written down here by hand
static float placeOf (const juce::String& id, int v)
{
    const int i = pd::findParam (id.toRawUTF8()); float mid = -1;
    if (i >= 0 && pd::specs()[i].kind != pd::Kind::Choice && pd::specs()[i].lo == -pd::specs()[i].hi) mid = 0.5f;
    for (auto* q : { "travel", "throwall", "vlev", "stone" }) if (id == q) mid = 0.5f;
    if (id == "bsize") mid = 0.4f;
    return mid < 0 ? (float) v / 127.f : v <= 64 ? mid * (float) v / 64.f : mid + (1 - mid) * (float) (v - 64) / 63.f;
}
static void allOff (Proc& p) { p.handleUiMessage (msg ({ { "k", "allOff" } })); }
static float apart (const Buf& a, const Buf& b) { float d = 0; for (int c = 0; c < 2; ++c) for (int i = 0; i < juce::jmin (a.getNumSamples(), b.getNumSamples()); ++i) d = juce::jmax (d, std::abs (a.getSample (c, i) - b.getSample (c, i))); return d; }

/*  pdhost editor <file>: the real window opened, closed and opened again over one processor.  Run by tools/live.ps1
    -Editor on a desktop of its own, never directly: it opens a window.                                            */
struct Reopen : juce::Timer
{
    juce::File out; juce::String log; std::unique_ptr<Proc> p = make(); std::unique_ptr<juce::AudioProcessorEditor> ed; int round = 0, ticks = 0; std::vector<float> held; juce::String in;
    std::vector<float> now() { std::vector<float> v; for (int i = 0; i < NP; ++i) v.push_back (val (*p, ID (i))); return v; }
    void open() { ticks = 0; ed.reset (p->createEditorAndMakeActive()); ed->addToDesktop (juce::ComponentPeer::windowHasTitleBar); ed->setVisible (true); }
    void start() { p->loadFactory (17); p->setParamById ("fcut", 1111.f, false); p->handleUiMessage (msg ({ { "k", "keep" }, { "n", 64 }, { "on", true } })); held = now(); in = inside (*p); open(); startTimer (50); }
    void timerCallback() override
    {
        if (++ticks > 500) { log << "FAIL  the page did not answer in round " << round << "\n"; end(); return; }
        if (ticks == 12 && round == 0 && ! p->uiHasState.load())        // the opening picture, to look at
        { auto f = out.getSiblingFile ("opening.png"); juce::FileOutputStream s (f); juce::PNGImageFormat().writeImageToStream (ed->createComponentSnapshot (ed->getLocalBounds()), s); }
        if (! p->uiHasState.load() || ticks < 40) return;
        const bool same = now() == held && inside (*p) == in; log << (same ? "ok    " : "FAIL  ") << "opened " << (round + 1) << ": the page answered after " << ticks * 50 << " ms, " << ed->getWidth() << " x " << ed->getHeight() << (same ? ", every value as it was" : ", VALUES CHANGED") << "\n";
        const int w = ed->getWidth(); p->editorBeingDeleted (ed.get()); ed.reset();
        if (++round == 2 && w != 1050) log << "FAIL  the size was not remembered: " << w << "\n";
        if (round >= 12) { stopTimer(); three(); return; }
        if (round == 1) { p->keepSetting ("width", 1050); p->setParamById ("fcut", 2222.f, false); held = now(); }
        open();
    }
    //  three of them open at once, each with a sound of its own
    std::vector<std::unique_ptr<Proc>> ps; std::vector<std::unique_ptr<juce::AudioProcessorEditor>> eds;
    void three()
    {
        for (int i = 0; i < 3; ++i) { ps.push_back (make()); ps.back()->loadFactory (11 + 30 * i); eds.emplace_back (ps.back()->createEditorAndMakeActive()); eds.back()->addToDesktop (juce::ComponentPeer::windowHasTitleBar); eds.back()->setVisible (true); }
        look (0);
    }
    void look (int n)
    {
        bool all = true; for (auto& q : ps) all = all && q->uiHasState.load();
        if (! all && n < 200) { juce::Timer::callAfterDelay (100, [this, n] { look (n + 1); }); return; }
        bool same = all; for (int i = 0; i < 3; ++i) same = same && ps[(size_t) i]->currentSoundName() == juce::String (pd::sounds()[(size_t) (11 + 30 * i)].name);
        log << (same ? "ok    " : "FAIL  ") << "three windows at once: all answered after " << n * 100 << " ms, each with its own sound\n";
        for (int i = 0; i < 3; ++i) { ps[(size_t) i]->editorBeingDeleted (eds[(size_t) i].get()); eds[(size_t) i].reset(); }
        ps.clear(); log << "done\n"; end();
    }
    void end() { stopTimer(); ed.reset(); out.replaceWithText (log); juce::MessageManager::getInstance()->stopDispatchLoop(); }
};

/*  pdhost keep <folder> / opened <folder>: projects written by one version and opened by another.  Built against an older
    version's sources, "keep" writes the 100 sounds and 20 edited ones as a host saves them, with every value and two seconds
    of sound; "opened" loads them here and compares.                                                                */
static void allOffNow (Proc& p) { p.handleUiMessage (msg ({ { "k", "allOff" } })); }
#include "../../../shared/test/mutatehost.h"
static int projects (const juce::File& dir, bool write)
{
    dir.createDirectory(); int bad = 0; float worst = 0;
    for (int i = 0; i < 120; ++i)
    {
        const auto f = dir.getChildFile (juce::String (i)); juce::MemoryBlock mb;
        if (write)
        {
            auto p = make(); p->loadFactory (i % 100); play (*p, 4800, 256);
            if (i >= 100) { juce::Random r (i); for (int k = 0; k < 9; ++k) { const int n = r.nextInt (NP); p->setParamById (ID (n), pd::fromNorm (n, r.nextFloat()), false); } p->handleUiMessage (msg ({ { "k", "newBlood" } })); p->handleUiMessage (msg ({ { "k", "keep" }, { "n", 61 }, { "on", true } })); p->bwfxRack.setEnabled (7, true); }
            p->setParamById ("vary", 0, false); play (*p, 1200, 256); p->getStateInformation (mb); f.withFileExtension ("state").replaceWithData (mb.getData(), mb.getSize());
        }
        else f.withFileExtension ("state").loadFileAsData (mb);
        auto q = make(); q->setStateInformation (mb.getData(), (int) mb.getSize()); play (*q, 4800, 256); q->prepareToPlay (SR, 256); const Buf b = play (*q, 96000, 256, { { 0, on (61) }, { 60000, off (61) } });
        juce::String all; all << q->currentSoundName() << "\n" << inside (*q) << "\n" << q->bwfxRack.toJson() << "\n"; for (int n = 0; n < NP; ++n) all << ID (n) << "=" << val (*q, ID (n)) << "\n";
        const auto t = f.withFileExtension ("txt"), w = f.withFileExtension ("raw");
        if (write) { t.replaceWithText (all, false, false, "\n"); juce::MemoryBlock raw; for (int c = 0; c < 2; ++c) raw.append (b.getReadPointer (c), 96000 * sizeof (float)); w.replaceWithData (raw.getData(), raw.getSize()); continue; }
        juce::MemoryBlock raw; w.loadFileAsData (raw); float d = 9; if (raw.getSize() == 2 * 96000 * sizeof (float)) { d = 0; for (int c = 0; c < 2; ++c) for (int k = 0; k < 96000; ++k) d = juce::jmax (d, std::abs (static_cast<const float*> (raw.getData())[c * 96000 + k] - b.getSample (c, k))); }
        worst = juce::jmax (worst, d); if (t.loadFileAsString() != all || d > 1e-5f) { ++bad; std::printf ("  FAIL  project %d (%s): %s, sound apart %g\n", i, q->currentSoundName().toRawUTF8(), t.loadFileAsString() == all ? "values the same" : "VALUES DIFFER", d); }
    }
    std::printf (write ? "120 projects written\n" : "120 projects of the older version opened, %d not the same; sounds apart by %g at most\n", bad, worst); return bad ? 1 : 0;
}

int main (int argc, char** argv)
{
    if (argc > 1 && juce::String (argv[1]) == "mutate")
    {
        juce::ScopedJuceInitialiser_GUI gui; tmp = juce::File::getSpecialLocation (juce::File::tempDirectory).getNonexistentChildFile ("mutate-test", ""); mutateTest ({ 0, 33, 71 }, 60); tmp.deleteRecursively();
        std::printf ("\n%d checks, %d failed - %s\n", checks, fails, fails ? "FAILURES" : "ALL CLEAR"); return fails ? 1 : 0;
    }
    if (argc > 2 && (juce::String (argv[1]) == "keep" || juce::String (argv[1]) == "opened"))
    {
        juce::ScopedJuceInitialiser_GUI gui; const juce::File d (argv[2]); tmp = d.getChildFile ("tmp"); return projects (d, juce::String (argv[1]) == "keep");
    }
    //  pdhost noweb <picture.png>: a machine without WebView2 (the loader is pointed at a folder that has none)
    if (argc > 2 && juce::String (argv[1]) == "noweb")
    {
        _putenv_s ("WEBVIEW2_BROWSER_EXECUTABLE_FOLDER", "C:\\none"); juce::ScopedJuceInitialiser_GUI gui; tmp = juce::File (argv[2]).getSiblingFile ("noweb-test");
        auto p = make(); std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditorAndMakeActive()); juce::File (argv[2]).deleteFile(); juce::FileOutputStream s { juce::File (argv[2]) }; juce::PNGImageFormat().writeImageToStream (ed->createComponentSnapshot (ed->getLocalBounds()), s);
        const bool empty = ed->getNumChildComponents() <= 1; p->editorBeingDeleted (ed.get()); std::printf (empty ? "no WebView2: the window says what is missing\n" : "FAIL  a browser was made\n"); return empty ? 0 : 1;
    }
    if (argc > 2 && juce::String (argv[1]) == "editor")
    {
        juce::ScopedJuceInitialiser_GUI gui; tmp = juce::File (argv[2]).getSiblingFile ("editor-test");
        { Reopen r; r.out = juce::File (argv[2]); r.start(); juce::MessageManager::getInstance()->runDispatchLoop(); }
        return 0;
    }
    if (argc > 2 && juce::String (argv[1]) == "break") fault = juce::String (argv[2]).getIntValue();
    juce::ScopedJuceInitialiser_GUI gui;
    tmp = juce::File::getSpecialLocation (juce::File::tempDirectory).getNonexistentChildFile ("pocket-host", "");
    tmp.createDirectory();
    const auto house = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Brokild patches").getChildFile ("Pocket Dimension");
    const bool houseWas = house.exists();
    const auto& bank = pd::sounds();
    {
    std::printf ("POCKET DIMENSION host harness%s\n\n", fault >= 0 ? " (with a fault put in)" : "");

    say ("an instrument: MIDI in, stereo out, its latency told");
    {
        auto p = make();
        CHECK (p->acceptsMidi() && ! p->producesMidi() && p->getTotalNumOutputChannels() == 2 && p->hasEditor(), "it is not a stereo instrument with an editor");
        CHECK (p->getLatencySamples() == 15, "latency told: " + juce::String (p->getLatencySamples()));
        p->prepareToPlay (96000.0, 256); CHECK (p->getLatencySamples() == 0, "latency at 96 k");
    }

    say ("what a host is offered: 62 at most with Bypass, and the right ones");
    {
        auto p = make();
        juce::StringArray offered, all; int hidden = 0;
        for (auto* q : p->getParameters()) { all.add (q->getName (64)); if (q->isAutomatable()) offered.add (q->getName (64)); else ++hidden; }
        std::printf ("     %d offered + Bypass, %d kept to the plug-in\n", offered.size(), hidden);
        CHECK (offered.size() + 1 <= 62, "too many for Ableton Live");
        int stage = 0;
        for (int i = 0; i < NP; ++i)
        {
            const bool want = pd::specs()[i].stage; stage += want;
            CHECK (offered.contains (pd::specs()[i].name) == want, juce::String (pd::specs()[i].name) + (want ? " is not offered" : " is offered"));
        }
        CHECK (offered.size() == stage + 6 && all.size() == NP + 6 && stage == 51 && offered.contains ("SOUND"), juce::String (offered.size()) + " offered for " + juce::String (stage) + " in the table, SOUND and 5 macros");
        for (int i = 1; i <= 5; ++i) CHECK (offered.contains ("BWFX MACRO " + juce::String (i)), "a rack macro is missing");
        const char* first[] = { "ZIP", "TRAVEL", "STRANGE", "DENSITY", "THROW", "KINSHIP", "LENGTH", "LAND" };
        for (int i = 0; i < 8; ++i) CHECK (offered[i] == first[i], juce::String ("place ") + juce::String (i + 1) + " is " + offered[i]);
        for (int i = 0; i < offered.size(); ++i) CHECK (all[i] == offered[i], "a hidden parameter stands among the offered ones: " + all[i]);
        juce::StringArray u (all); u.removeDuplicates (false); CHECK (u.size() == all.size(), "two parameters share a name");
        auto* c = p->apvts.getParameter ("fcut"); CHECK (c->getText (c->convertTo0to1 (440.f), 32) == "440 Hz", "FREQUENCY reads " + c->getText (c->convertTo0to1 (440.f), 32));
        for (int i = 0; i < NP; ++i) for (float n : { 0.f, 0.27f, 0.7f, 1.f })
        {
            auto* q = p->apvts.getParameter (ID (i)); q->setValueNotifyingHost (n);
            const float want = pd::fromNorm (i, n), got = val (*p, ID (i));
            if (std::abs (want - got) > 1e-4f * juce::jmax (1.f, std::abs (want))) CHECK (false, juce::String (ID (i)) + " at " + juce::String (n) + " is " + juce::String (got) + ", the engine says " + juce::String (want));
        }
    }

    say ("silent until played; opens on the first sound");
    {
        auto p = make();
        CHECK (peak (play (*p, 24000, 256), 0, 24000) == 0.f, "a new instance makes sound");
        pd::Engine e; e.loadSound (0);
        for (int i = 0; i < NP; ++i) CHECK (std::abs (e.getParam (i) - val (*p, ID (i))) < 1e-3f * juce::jmax (1.f, std::abs (e.getParam (i))), juce::String (ID (i)) + " of the first sound");
        CHECK (p->currentSoundName() == bank[0].name, "the name");
    }

    say ("the wrapper adds nothing to the engine's sound, a note starts on its own sample, and the song comes before the notes");
    {
        std::vector<Ev> ev { { 1000, on (60) }, { 9777, off (60) }, { 12345, on (67, 0.6f) }, { 20001, on (53) }, { 26000, off (53) }, { 30000, off (67) } };
        const auto evIn = ev; if (fault == 0) ev[0].at = 1003;
        const int which = 65;       // one that lands on the line
        auto p = make(); Head h; h.bpm = 126; p->setPlayHead (&h); p->loadFactory (which); p->setParamById ("land", 1, false); play (*p, 4800, 256); h.ppq = 0; const Buf a = play (*p, 96000, 333, ev, &h);
        auto e = std::make_unique<pd::Engine>(); e->loadSound (which); for (int i = 0; i < NP; ++i) e->setParam (i, val (*p, ID (i))); e->prepare (SR, 256);
        Buf b (2, 96000); int at = 0;
        for (int blk = 0; blk < 96000; blk += 333)
        {
            const int n = juce::jmin (333, 96000 - blk); e->setTransport ({ 126, blk / SR * 126 / 60.0, true, 4 });
            auto to = [&] (int x) { if (x > at) { e->process (b.getWritePointer (0) + at, b.getWritePointer (1) + at, x - at); at = x; } };
            for (auto& q : evIn) if (q.at >= blk && q.at < blk + n) { to (q.at); if (q.m.isNoteOn()) e->noteOn (q.m.getNoteNumber(), q.m.getFloatVelocity()); else e->noteOff (q.m.getNoteNumber()); }
            to (blk + n);
        }
        const float d = apart (a, b);
        std::printf ("     greatest difference from the bare engine %.2e, peak %.3f\n", d, peak (a, 0, 96000));
        CHECK (d < 1e-6f, "the plug-in does not sound like the engine: " + juce::String (d));
        CHECK (peak (a, 0, 1000) == 0.f && peak (a, 1000, 2400) > 0.001f, "the note did not start where it was put");
        CHECK (peak (a, 0, 96000) > 0.05f, "hardly any sound"); p->setPlayHead (nullptr);
        auto q = make (64), r = make (333); const Buf x = play (*q, 48000, 4096, evIn), y = play (*r, 48000, 333, evIn); CHECK (apart (x, y) < 1e-6f, "blocks 64 times the announced size sound different: " + juce::String (apart (x, y)));
    }

    say ("every factory sound loads exactly, plays, stays finite and dies away");
    {
        auto p = make(); float top = 0; auto e = std::make_unique<pd::Engine>(); juce::StringArray groups;
        for (int i = 0; i < (int) bank.size(); ++i)
        {
            p->loadFactory (i); e->loadSound (i); if (fault == 1 && i == 40) p->setParamById ("shape1", 3.f, false);
            juce::String w; for (int k = 0; k < NP; ++k) if (std::abs (pd::toNorm (k, e->getParam (k)) - pd::toNorm (k, val (*p, ID (k)))) > 1e-4f) w << ID (k) << " ";
            CHECK (w.isEmpty(), juce::String (bank[(size_t) i].name) + " differs in " + w);
            CHECK (inside (*p).contains ("seed=" + juce::String (bank[(size_t) i].seed) + " "), juce::String (bank[(size_t) i].name) + " has another inside");
            for (int c = 0; c < 4; ++c) for (int k = 0; k <= 10; ++k) if (std::abs (p->engine().curveAt (c, k / 10.f) - e->curveAt (c, k / 10.f)) > 1e-5f) { CHECK (false, juce::String (bank[(size_t) i].name) + " has another way"); k = 99; }
            play (*p, 1200, 256);
            const Buf a = play (*p, 240000, 512, { { 0, on (60) }, { 220000, off (60) } });
            const float k = peak (a, 0, 240000); top = juce::jmax (top, k); CHECK (k > 0.02f, juce::String (bank[(size_t) i].name) + " peaks at " + juce::String (k));
            CHECK (std::isfinite (k) && k <= 1.5f, juce::String (bank[(size_t) i].name) + " is out of bounds: " + juce::String (k));
            allOff (*p); groups.addIfNotAlreadyThere (bank[(size_t) i].group);
        }
        std::printf ("     %d sounds in %d groups, loudest sample %.3f\n", (int) bank.size(), groups.size(), top); CHECK (bank.size() == 100 && groups.size() == 10, "the bank is not ten times ten");
        p->loadFactory (0); play (*p, (int) SR * 12, 256); CHECK (peak (play (*p, 4800, 256), 0, 4800) < 1e-5f, "something still sounds 12 s after ALL OFF");
    }

    say ("changing the sound over a ringing one makes no step, and nothing of the new one is heard on the old");
    {
        auto p = make(), z = make(); for (auto* q : { p.get(), z.get() }) { q->loadFactory (80); play (*q, 2400, 256); play (*q, 48000, 256, { { 0, on (60) } }); }
        p->loadFactory (5); const Buf b = play (*p, 24000, 64), was = play (*z, 24000, 64);
        float gone = 0, low = 1; for (int i = 0; i < 384; ++i) { const float g = juce::jmax (0.f, 1.f - (i + 1) / 384.f), w = g * g * (3 - 2 * g); gone = juce::jmax (gone, std::abs (b.getSample (0, i) - w * was.getSample (0, i))); }
        for (int i = 384; i < 2400; i += 64) low = juce::jmin (low, peak (b, i, 64));
        std::printf ("     away from the old sound's own fade by %.1e at most\n", gone); CHECK (peak (was, 0, 384) > 0.01f, "nothing was ringing"); CHECK (gone < 2e-4f, "the way out is not the old sound fading: " + juce::String (gone)); CHECK (low < 1e-5f, "it does not pass through silence");
        if (fault == 2) p->setParamById ("tune", 5, false); juce::String w; auto q = make(); q->loadFactory (5); CHECK (sameSound (*p, *q, w), w + " differs after the change"); CHECK (inside (*p) == inside (*q), "its inside differs after the change");
        const Buf x = play (*p, 24000, 256, { { 0, on (60) } }); CHECK (peak (x, 0, 24000) > 0.02f, "the new sound does not play");
        for (int i = 0; i < 30; ++i) p->loadFactory (i); play (*p, 2400, 256); q->loadFactory (29); play (*q, 2400, 256); CHECK (sameSound (*p, *q, w) && inside (*p) == inside (*q), "thirty changes without a block between them end in the wrong sound"); CHECK (apart (play (*p, 24000, 256, { { 0, on (64) } }), play (*q, 24000, 256, { { 0, on (64) } })) < 1e-6f, "and it sounds different");
    }

    say ("sounds changed from one thread while another plays");
    {
        auto p = make(); std::atomic<bool> stop { false }, bad { false }; std::atomic<int> blocks { 0 };
        std::thread t ([&] { Buf b (2, 256); juce::Random r (3); while (! stop) { juce::MidiBuffer m; if (r.nextInt (6) == 0) m.addEvent (on (40 + r.nextInt (40)), r.nextInt (256)); p->processBlock (b, m); if (! std::isfinite (b.getMagnitude (0, 256)) || b.getMagnitude (0, 256) > 1.5f) bad = true; ++blocks; } });
        juce::Random r (5); for (int i = 0; i < 400; ++i) { p->loadFactory (r.nextInt (100)); p->handleUiMessage (msg ({ { "k", "keep" }, { "n", r.nextInt (128) }, { "on", true } })); juce::MemoryBlock mb; if (i % 9 == 0) { p->getStateInformation (mb); p->setStateInformation (mb.getData(), (int) mb.getSize()); } if (i % 3 == 0) juce::Thread::sleep (4); }
        stop = true; t.join(); std::printf ("     400 changes over %d blocks\n", blocks.load()); CHECK (! bad && blocks > 50, "it went out of bounds");
        p->loadFactory (7); play (*p, 4800, 256); auto q = make(); q->loadFactory (7); juce::String w; CHECK (sameSound (*p, *q, w), w + " differs afterwards");
    }

    say ("the pedal, the wheels and ALL OFF");
    {
        auto p = make(); p->loadFactory (0); p->setParamById ("hold", 2, false); p->setParamById ("len", 8, false); p->setParamById ("land", 0, false); p->setParamById ("end", .01f, false); p->setParamById ("contour", 0, false); p->setParamById ("throwall", 0, false); p->setParamById ("sdecay", .2f, false); play (*p, 4800, 256);
        const Buf a = play (*p, 48000, 256, { { 0, cc (64, 127) }, { 10, on (60) }, { 4800, off (60) } });
        CHECK (peak (a, 40000, 8000) > 0.01f, "the pedal does not hold the note");
        if (fault != 3) allOff (*p);
        play (*p, (int) SR * 3, 256); CHECK (peak (play (*p, 4800, 256), 0, 4800) < 1e-5f, "ALL OFF left the note sounding");
        play (*p, 9600, 256, { { 0, on (60) }, { 4800, off (60) } }); play (*p, (int) SR * 3, 256); CHECK (peak (play (*p, 4800, 256), 0, 4800) < 1e-5f, "ALL OFF kept the pedal down: the next note never ends");
        for (int c : { 120, 123 }) { play (*p, 4800, 256, { { 0, cc (64, 127) }, { 10, on (60) }, { 4000, cc (c, 0) } }); play (*p, (int) SR * 3, 256); CHECK (peak (play (*p, 4800, 256), 0, 4800) < 1e-5f, "controller " + juce::String (c) + " does not stop the note"); }
        //  bend: as far as the engine bends when it is told the same number of semitones
        for (const float range : { 12.f, 2.f })
        {
            p->bendRange = range; auto e = std::make_unique<pd::Engine>(); e->loadSound (0); for (int i = 0; i < NP; ++i) e->setParam (i, val (*p, ID (i))); e->prepare (SR, 256); p->prepareToPlay (SR, 256);
            const Buf a1 = play (*p, 24000, 240, { { 0, juce::MidiMessage::pitchWheel (1, 16383) }, { 0, on (60) } }); Buf b (2, 24000), flat (2, 24000); e->bend (range); e->noteOn (60, on (60).getFloatVelocity()); e->process (b.getWritePointer (0), b.getWritePointer (1), 24000); e->reset(); e->bend (0); e->reset(); e->noteOn (60, on (60).getFloatVelocity()); e->process (flat.getWritePointer (0), flat.getWritePointer (1), 24000);
            CHECK (apart (a1, b) < 1e-5f && apart (a1, flat) > 0.01f, "the pitch wheel does not bend by its range of " + juce::String (range) + ": " + juce::String (apart (a1, b)) + " " + juce::String (apart (a1, flat))); allOff (*p); play (*p, 4800, 256);
        }
    }

    say ("the state comes back: parameters, curves, seeds, kept keys, rack, MIDI map, bend range, name");
    {
        auto p = make(); p->loadFactory (12);
        juce::Random r (7); for (int i = 0; i < NP; ++i) p->setParamById (ID (i), pd::fromNorm (i, r.nextFloat()), false);
        p->handleUiMessage (msg ({ { "k", "newBlood" } })); for (int k : { 48, 61, 90 }) p->handleUiMessage (msg ({ { "k", "keep" }, { "n", k }, { "on", true } })); p->handleUiMessage (msg ({ { "k", "newBlood" } })); p->bendRange = 7;
        juce::Array<juce::var> pts; for (auto q : { std::pair<double, double> { 0, .5 }, { .3, -.7 }, { 1, 0 } }) pts.add (juce::Array<juce::var> { q.first, q.second }); p->handleUiMessage (msg ({ { "k", "curve" }, { "c", 2 }, { "pts", pts } })); p->setParamById ("fshp", 7, false); p->setParamById ("fbend", 0, false);
        p->bwfxRack.setEnabled (7, true); p->bwfxRack.setParam (7, 1, 430.f); p->midiLearn.bind (21, p->ids.indexOf ("fcut")); p->midiLearn.bind (74, p->ids.indexOf ("gwand"));
        if (auto* m = p->apvts.getParameter ("bwfx_macro3")) m->setValueNotifyingHost (0.35f);
        juce::MemoryBlock mb; p->getStateInformation (mb);
        auto q = make(); play (*q, 4800, 256); if (fault != 4) q->setStateInformation (mb.getData(), (int) mb.getSize()); play (*q, 4800, 256); play (*p, 4800, 256);
        juce::String w; CHECK (sameSound (*p, *q, w), w + " did not come back"); CHECK (inside (*p) == inside (*q), "curves, seeds or kept keys did not come back:\n" + inside (*p) + "\n" + inside (*q)); CHECK (q->engine().kept (61) && ! q->engine().kept (62) && std::abs (q->engine().curveAt (2, .3f) + .7f) < .02f, "a kept key or a drawn way is not there");
        CHECK (p->bwfxRack.toJson() == q->bwfxRack.toJson() && q->bwfxRack.getEnabled (7) && std::abs (q->bwfxRack.getParam (7, 1) - 430.f) < 0.01f, "the rack did not come back"); CHECK (q->bendRange.load() == 7.f, "the bend range");
        CHECK (q->midiLearn.toString (q->ids) == "21=fcut,74=gwand", "the MIDI map: " + q->midiLearn.toString (q->ids)); CHECK (q->currentSoundName() == bank[12].name, "the name: " + q->currentSoundName());
        CHECK (std::abs (q->apvts.getRawParameterValue ("bwfx_macro3")->load() - 0.35f) < 1e-4f, "a macro did not come back");
        for (int i = 0; i < NP; ++i) CHECK (std::abs (q->engine().getParam (i) - val (*q, ID (i))) < 1e-3f * juce::jmax (1.f, std::abs (val (*q, ID (i)))), juce::String (ID (i)) + " never reached the engine");
        p->bwfxRack.fromJson (""); q->bwfxRack.fromJson (""); p->setParamById ("vary", 0, false); q->setParamById ("vary", 0, false); play (*p, 1200, 256); play (*q, 1200, 256); p->prepareToPlay (SR, 256); q->prepareToPlay (SR, 256); const Buf a = play (*p, 24000, 256, { { 0, on (61) } }), b = play (*q, 24000, 256, { { 0, on (61) } }); CHECK (apart (a, b) < 1e-5f, "a kept key does not sound the same in the project opened again: " + juce::String (apart (a, b)));
        q->setStateInformation ("nonsense", 8); CHECK (sameSound (*p, *q, w), "a broken state changed " + w);
        //  before anything has been prepared, as some hosts do it
        Proc bare; bare.setStateInformation (mb.getData(), (int) mb.getSize()); CHECK (bare.engine().kept (61), "a state given before the first prepare was lost"); juce::MemoryBlock m3; bare.getStateInformation (m3); bare.prepareToPlay (SR, 256); CHECK (bare.engine().kept (61) && bare.currentSoundName() == bank[12].name, "and preparing it lost it");
    }

    say ("two of them open: what one has set is not undone when the other closes");
    {
        auto p = make(), q = make(); p->settings(); q->settings(); p->handleUiMessage (msg ({ { "k", "prefs" }, { "v", "{\"film\":false}" } })); q->keepSetting ("width", 1111); auto r = make();
        CHECK (r->settings().getValue ("prefs") == "{\"film\":false}" && r->settings().getIntValue ("width") == 1111, "kept: " + r->settings().getValue ("prefs") + ", " + r->settings().getValue ("width"));
        p->handleUiMessage (msg ({ { "k", "prefs" }, { "v", "{}" } }));
    }

    say ("MIDI learn: the next controller binds, moves its parameter, and is kept from the wheel and the pedal");
    {
        auto p = make(); p->handleUiMessage (msg ({ { "k", "learn" }, { "id", "gwand" }, { "on", true } }));
        play (*p, 512, 256, { { 0, cc (1, 90) }, { 20, cc (30, 127) } }); CHECK (std::abs (val (*p, "gwand") - 100.f) < 1e-3f, "the controller did not move GRAIN SPREAD");
        play (*p, 512, 256, { { 0, cc (30, 0) } }); CHECK (val (*p, "gwand") == 0.f, "nor back"); CHECK (p->midiLearn.map[1].load() == -1, "the wheel was bound");
        p->handleUiMessage (msg ({ { "k", "unlearn" }, { "id", "gwand" } })); play (*p, 512, 256, { { 0, cc (30, 127) } }); CHECK (val (*p, "gwand") == 0.f, "it was not forgotten");
    }

    const auto learnable = [] (Proc&) { juce::StringArray a; for (int i = 0; i < NP; ++i) a.add (ID (i)); for (int i = 1; i < 6; ++i) a.add ("bwfx_macro" + juce::String (i)); return a; };
    say ("MIDI learn, every parameter and every macro: armed, bound, over its whole range, echoed, taken by the engine");
    {
        auto cc = [] (int n, int v, int ch = 1) { return juce::MidiMessage::controllerEvent (ch, n, v); };
        auto p = make(); p->loadFactory (4); play (*p, 4800, 256); p->handleUiMessage (msg ({ { "k", "ready" } })); std::map<juce::String, juce::var> got; p->emitToUi = [&] (const juce::String& k, const juce::var& v) { got[k] = v; };
        int learnt = 0, choices = 0, macros = 0; const auto L = learnable (*p);
        for (int i = 0; i < L.size(); ++i)
        {
            const auto id = L[i]; const bool mac = i >= NP; int bad = 0; auto ok = [&] (bool c, const juce::String& w) { CHECK (c, id + ": " + w); bad += ! c; };
            auto* q = p->apvts.getParameter (id); p->timerCallback();
            if (fault != 10 || i != 40) p->handleUiMessage (msg ({ { "k", "learn" }, { "id", id }, { "on", true } }));
            p->timerCallback(); ok (got["ccmap"].getProperty ("learn", "").toString() == id, "the panel is not told that it waits");
            for (int v : { 0, 64, 127, 0, 127 })
            {
                got.erase ("hostParam"); got.erase ("macros"); const float was = q->isBoolean() ? std::round (q->getValue()) : q->getValue(); play (*p, 512, 256, { { 0, cc (30, v, 1 + (i + v) % 16) } }); p->timerCallback(); if (fault == 11 && i == 7) q->setValueNotifyingHost (0.3f);
                const bool sw = q->isBoolean(); const float want = sw ? (v > 63 ? 1.f : 0.f) : q->convertTo0to1 (q->convertFrom0to1 (placeOf (id, v))), now = sw ? std::round (q->getValue()) : q->getValue();   // a switch keeps the controller's place, and is on from 64
                ok (std::abs (now - want) < 1e-5f, "at " + juce::String (v) + " it stands at " + juce::String (now) + ", not " + juce::String (want));
                if (v != 64) ok (now == (v ? 1.f : 0.f), "it does not reach its end: " + juce::String (now));
                if (now != was) { const auto e = mac ? got["macros"][i - NP] : got["hostParam"].getProperty (id, {}); ok (! e.isVoid() && std::abs ((float) e - q->convertFrom0to1 (now)) < 1e-3f * juce::jmax (1.f, std::abs ((float) e)), "the panel hears " + e.toString()); }
                if (mac) ok (std::abs (p->bwfxRack.getMacro (i - NP) - now) < 1e-5f, "the rack does not follow");
                else ok (std::abs (p->engine().getParam (i) - val (*p, id.toRawUTF8())) < 1e-3f * juce::jmax (1.f, std::abs (val (*p, id.toRawUTF8()))), "the engine does not follow");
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
        auto p = make(); p->handleUiMessage (msg ({ { "k", "ready" } })); juce::String no; int told = 0; juce::var map; p->emitToUi = [&] (const juce::String& k, const juce::var& v) { if (k == "learnNo") { no = v.toString(); ++told; } if (k == "ccmap") map = v; };
        auto arm = [&] (const char* id) { p->handleUiMessage (msg ({ { "k", "learn" }, { "id", id }, { "on", true } })); };
        std::vector<int> taken; for (int c = 0; c < 128; ++c) if (MidiLearn::reserved (c)) taken.push_back (c);
        for (int c : taken)
        {
            arm ("fcut"); no = {}; play (*p, 256, 256, { { 0, cc (c, 5) } }); if (fault == 12) p->midiLearn.takeRefused(); p->timerCallback();
            CHECK (no.isNotEmpty(), "controller " + juce::String (c) + " is refused in silence"); CHECK (p->midiLearn.map[(size_t) c].load() == -1, juce::String (c) + " was bound"); CHECK (p->midiLearn.learnIdx.load() >= 0, "it stopped waiting after " + juce::String (c));
        }
        no = {}; play (*p, 256, 256, { { 0, juce::MidiMessage::pitchWheel (1, 9000) } }); p->timerCallback(); CHECK (no.containsIgnoreCase ("pitch"), "the pitch wheel: " + no);
        no = {}; play (*p, 256, 256, { { 0, juce::MidiMessage::channelPressureChange (1, 50) } }); p->timerCallback(); CHECK (no.isNotEmpty(), "pressure is refused in silence");
        play (*p, 256, 256, { { 0, cc (74, 64) } }); p->timerCallback(); CHECK (p->midiLearn.toString (p->ids) == "74=fcut", "after all that: " + p->midiLearn.toString (p->ids));
        told = 0; for (int c : taken) play (*p, 256, 256, { { 0, cc (c, 5) } }); p->timerCallback(); CHECK (told == 0, "it complains when nothing is awaited");
        std::printf ("     %d controllers, the pitch wheel and pressure are refused, each with a word\n", (int) taken.size());
        arm ("gwand"); play (*p, 256, 256, { { 0, cc (74, 127) } }); p->timerCallback(); CHECK (p->midiLearn.toString (p->ids) == "74=gwand", "one number on two controls: " + p->midiLearn.toString (p->ids));
        arm ("gwand"); play (*p, 256, 256, { { 0, cc (75, 0) } }); p->timerCallback(); CHECK (p->midiLearn.toString (p->ids) == "75=gwand", "learnt again: " + p->midiLearn.toString (p->ids)); const float cut = val (*p, "fcut"); play (*p, 256, 256, { { 0, cc (74, 3) } }); CHECK (val (*p, "fcut") == cut, "the old number still moves something");
        arm ("fcut"); p->handleUiMessage (msg ({ { "k", "learn" }, { "id", "fcut" }, { "on", false } })); play (*p, 256, 256, { { 0, cc (80, 1) } }); CHECK (p->midiLearn.map[80].load() == -1, "called off, it learnt all the same");
        arm ("fcut"); arm ("travel"); play (*p, 256, 256, { { 0, cc (81, 1) } }); CHECK (p->midiLearn.toString (p->ids) == "75=gwand,81=travel", "the last one asked is not the one learnt: " + p->midiLearn.toString (p->ids));
        arm ("fcut"); p->emitToUi = nullptr; p->uiClosed(); play (*p, 256, 256, { { 0, cc (82, 1) } }); CHECK (p->midiLearn.map[82].load() == -1, "with the window closed it goes on waiting");
        arm ("no_such"); play (*p, 256, 256, { { 0, cc (83, 1) } }); CHECK (p->midiLearn.map[83].load() == -1, "a control that is not there was learnt");
    }

    say ("the MIDI map stays: through sounds, own sounds, undo, the window closed and opened, the project saved and loaded");
    {
        auto p = make(); for (int i = 0; i < 40; ++i) p->midiLearn.bind (66 + i / 8 * 8 + i % 8 < 98 ? 66 + i : 200, i * 2); p->midiLearn.bind (21, NP + 1); p->midiLearn.bind (22, NP + 4);
        const auto was = p->midiLearn.toString (learnable (*p)); auto same = [&] (Proc& x, const char* after) { CHECK (x.midiLearn.toString (learnable (x)) == was, juce::String ("the map changed after ") + after); }; CHECK (was.contains ("bwfx_macro5"), "no macro in the map: " + was);
        for (int i = 0; i < (int) bank.size(); ++i) { p->handleUiMessage (msg ({ { "k", "factory" }, { "i", i } })); play (*p, 512, 256); if (fault == 13) p->midiLearn.clear(); } same (*p, "all factory sounds");
        p->saveUserSound ("MAPPED"); p->loadFactory (2); CHECK (p->loadUserSound ("MAPPED.json"), "the sound is not there"); same (*p, "a sound of one's own"); CHECK (! p->patchFolder().getChildFile ("MAPPED.json").loadFileAsString().contains ("ccmap"), "the map got into a sound"); p->patchFolder().getChildFile ("MAPPED.json").deleteFile();
        for (int k : { 95, 96, 40 }) { p->handleUiMessage (msg ({ { "k", "goTo" }, { "i", k } })); play (*p, 2048, 256); } same (*p, "BACK and FORWARD"); p->handleUiMessage (msg ({ { "k", "p" }, { "id", "travel" }, { "v", 33.0 } })); p->handleUiMessage (msg ({ { "k", "newBlood" } })); p->handleUiMessage (msg ({ { "k", "bwfx" }, { "op", "enable" }, { "id", 7 }, { "on", true } })); same (*p, "undo, NEW BLOOD and the rack"); p->uiClosed(); juce::var st; p->emitToUi = [&] (const juce::String& k, const juce::var& v) { if (k == "initialState" || k == "ccmap") st = v; }; p->handleUiMessage (msg ({ { "k", "hello" } })); p->handleUiMessage (msg ({ { "k", "ready" } })); p->midiLearn.dirty = true; p->timerCallback(); CHECK ((int) st.getProperty ("map", {}).getProperty ("bwfx_macro2", -1) == 21, "a window opened again is not told the map"); p->emitToUi = nullptr; same (*p, "closing the window");
        p->prepareToPlay (44100, 128); same (*p, "a new sample rate"); juce::MemoryBlock mb; p->getStateInformation (mb); if (fault == 14) mb.reset(); auto q = make(); q->midiLearn.bind (109, 3); q->setStateInformation (mb.getData(), (int) mb.getSize()); same (*q, "the project");
        play (*q, 512, 256, { { 0, juce::MidiMessage::controllerEvent (16, 21, 127) } }); CHECK (q->apvts.getRawParameterValue ("bwfx_macro2")->load() == 1.f, "loaded, it moves nothing");
        std::printf ("     %d numbers kept through %d sounds and a project\n", juce::StringArray::fromTokens (was, ",", "").size(), (int) bank.size());
    }

    say ("a controller just before, during and after a change of sound: the two engines that take turns both follow");
    {
        auto p = make(); p->midiLearn.bind (74, learnable (*p).indexOf ("fcut")); p->midiLearn.bind (75, learnable (*p).indexOf ("keys")); p->midiLearn.bind (76, learnable (*p).indexOf ("volume")); int seenAt[40] = {}; juce::Random r (3);
        auto stands = [&] (const char* when) { for (int i = 0; i < NP; ++i) if (std::abs (p->engine().getParam (i) - val (*p, ID (i))) > 1e-3f * juce::jmax (1.f, std::abs (val (*p, ID (i))))) { CHECK (false, juce::String (ID (i)) + " of the engine stands apart after a controller " + when); return; } CHECK (true, ""); };
        for (int k = 0; k < 40; ++k)
        {
            const int s = (k * 37 + 5) % 100; auto ref = make(); ref->loadFactory (s); const float own = val (*ref, "fcut"); play (*p, 256, 256, { { 0, on (60) } });
            //  before: the new sound wins
            play (*p, 256, 256, { { 9, cc (74, 11) }, { 20, cc (75, 127) } }); p->loadFactory (s); CHECK (val (*p, "fcut") == own && val (*p, "keys") == val (*ref, "keys"), "a controller before the change is left in the new sound"); play (*p, 2048, 64); stands ("before");
            //  during: k blocks of 16 after it was asked for, inside the 8 ms of the fade, and while the other engine comes in
            p->loadFactory ((s + 1) % 100); for (int b = 0; b < k; ++b) play (*p, 16, 16); play (*p, 16, 16, { { 3, cc (74, 90) }, { 5, cc (76, 100) } }); if (fault == 16 && k == 20) p->engine().setParam (pd::P_fcut, 99.f); if (fault != 16 || k != 20) play (*p, 2048, 64); const float want = pd::fromNorm (pd::P_fcut, 90.f / 127.f); CHECK (std::abs (val (*p, "fcut") - want) < 1e-3f * want, "a controller " + juce::String (k * 16) + " samples into the change is lost: " + juce::String (val (*p, "fcut"))); stands ("during"); ++seenAt[k];
            //  two changes at once, the controller between them
            p->loadFactory (s); play (*p, 16, 16, { { 0, cc (74, 30) } }); p->loadFactory ((s + 2) % 100); play (*p, 2048, 64, { { 2047 - 64, cc (74, 64) } }); play (*p, 256, 64); CHECK (std::abs (val (*p, "fcut") - pd::fromNorm (pd::P_fcut, 64.f / 127.f)) < 2.f, "after two changes the controller is lost"); stands ("after");
        }
        //  and with the sound thread and the window's thread really side by side
        std::atomic<bool> stop { false }; std::atomic<int> blocks { 0 }; bool fine = true; std::thread audio ([&] { juce::Random q (9); juce::AudioBuffer<float> b (2, 128); while (! stop) { juce::MidiBuffer m; m.addEvent (cc (74, q.nextInt (128)), q.nextInt (128)); m.addEvent (cc (75, q.nextInt (128)), 127); if (q.nextInt (20) == 0) m.addEvent (on (40 + q.nextInt (40)), 0); p->processBlock (b, m); ++blocks; fine = fine && std::isfinite (b.getMagnitude (0, 128)) && b.getMagnitude (0, 128) <= 1.01f; } });
        for (int k = 0; k < 400; ++k) { p->loadFactory (r.nextInt (100)); p->timerCallback(); p->handleUiMessage (msg ({ { "k", "learn" }, { "id", r.nextBool() ? "fcut" : "gwand" }, { "on", r.nextBool() } })); juce::Thread::sleep (2); } p->handleUiMessage (msg ({ { "k", "learn" }, { "id", "fcut" }, { "on", false } })); stop = true; audio.join(); CHECK (fine, "side by side it goes out of bounds"); play (*p, 9600, 128); stands ("from another thread"); std::printf ("     40 places within a change; 400 changes beside %d blocks with controllers\n", blocks.load());
    }

    say ("learning and turning while notes sound: exactly what the same move by the host sounds like, so no step of its own");
    {
        float worst = 0; juce::String where; int heard = 0;
        for (int i = 0; i < NP + 5; ++i)
        {
            auto a = make(), b = make(); for (auto* x : { a.get(), b.get() }) { x->loadFactory (25); x->bwfxRack.setEnabled (7, true); play (*x, 4800, 256); play (*x, 9600, 256, { { 0, on (60) } }); }
            const auto id = learnable (*a)[i]; const bool mac = i >= NP; a->handleUiMessage (msg ({ { "k", "learn" }, { "id", id }, { "on", true } }));
            auto* q = b->apvts.getParameter (id); const float base = q->getValue(); juce::ignoreUnused (base);
            Buf x (2, 0), y (2, 0); float d = 0, moved = 0; const int vs[] = { 0, 127, 64, 10, 90 };
            for (int v : vs) for (int part = 0; part < 8; ++part)
            {   //  a controller at the head of a block counts from the next one on; the rack's macros at once
                std::vector<Ev> ev; if (part == 0) ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 74, v) });
                if (part == (mac ? 0 : 1)) q->setValueNotifyingHost (placeOf (id, v)); if (fault == 15 && id == "volume" && part == 4) q->setValueNotifyingHost (0.77f);
                x = play (*a, 256, 256, ev); y = play (*b, 256, 256);
                for (int c = 0; c < 2; ++c) for (int k = 0; k < 256; ++k) { d = juce::jmax (d, std::abs (x.getSample (c, k) - y.getSample (c, k))); moved = juce::jmax (moved, std::abs (x.getSample (c, k))); }
            }
            CHECK (std::isfinite (moved) && moved <= 1.5f, id + " by controller over a note: " + juce::String (moved)); if (d > worst) { worst = d; where = id; } CHECK (d < 1e-6f, id + " by controller sounds " + juce::String (d) + " different from the same move by the host"); heard += moved > 0.001f;
        }
        std::printf ("     %d controls, greatest difference %.2e %s; a note sounded in %d of them\n", NP + 5, worst, where.toRawUTF8(), heard);
        auto p = make(); p->loadFactory (12); juce::Random r (5); bool fine = true; for (int k = 0; k < 4000 && fine; ++k)
        {
            if (r.nextInt (4) == 0) p->handleUiMessage (msg ({ { "k", r.nextInt (5) ? "learn" : "unlearn" }, { "id", learnable (*p)[r.nextInt (learnable (*p).size())] }, { "on", r.nextInt (6) > 0 } }));
            std::vector<Ev> ev; for (int e = 0; e < 4; ++e) ev.push_back ({ r.nextInt (200), juce::MidiMessage::controllerEvent (1 + r.nextInt (16), r.nextInt (120), r.nextInt (128)) }); if (r.nextInt (5) == 0) ev.push_back ({ 0, on (24 + r.nextInt (24)) }); std::sort (ev.begin(), ev.end(), [] (const Ev& a, const Ev& b) { return a.at < b.at; });
            const float m = peak (play (*p, 200, 200, ev), 0, 200); fine = std::isfinite (m) && m <= 1.f; if (r.nextInt (200) == 0) p->loadFactory (r.nextInt ((int) bank.size())); p->timerCallback();
        }
        CHECK (fine, "wild learning and turning went out of bounds");
    }

    say ("what the check of 270101.1 found: typed in the host's list, names on disk, signatures, the family taken back");
    {
        auto p = make(); int bad = 0, n = 0;
        for (int i = 0; i < NP; ++i)
        {
            auto* q = p->apvts.getParameter (ID (i)); if (q->isBoolean()) continue;
            for (float a : { 0.f, 0.11f, 0.4f, 0.64f, 0.9f, 1.f }) for (float now : { 0.f, 1.f })
            { const float v = q->convertTo0to1 (q->convertFrom0to1 (a)); const auto t = q->getText (v, 64); q->setValueNotifyingHost (now); const auto back = q->getText (q->getValueForText (t), 64); ++n; if (back != t && ++bad < 6) std::printf ("     %s: '%s' typed back gives '%s'\n", ID (i), t.toRawUTF8(), back.toRawUTF8()); }
        }
        CHECK (bad == 0, juce::String (bad) + " of " + juce::String (n) + " texts are misread in the host's list");
        struct T { const char* id; const char* t; const char* want; } ts[] = { { "travel", "50 %", "50 %" }, { "travel", "50", "50 %" }, { "fcut", "1.2 kHz", "1.20 kHz" }, { "len", "250 ms", "250 ms" }, { "len", "1,5 s", "1.50 s" }, { "stretch", "x4", "x4.0" }, { "pamt", "-7", "-7.0 st" }, { "volume", "off", "OFF" }, { "bwfx_macro1", "50 %", "50 %" }, { "bwfx_macro4", "25", "25 %" }, { "land", "2 BARS", "2 BARS" }, { "voices", "3", "3" } };
        for (auto& t : ts) { auto* q = p->apvts.getParameter (t.id); const auto g = q->getText (q->getValueForText (t.t), 64); CHECK (g == t.want, juce::String (t.id) + ": '" + t.t + "' typed in the host gives " + g); }
    }
    {
        auto p = make(); p->patchFolderOverride = tmp.getChildFile ("names"); p->patchFolder(); auto names = [&] { juce::StringArray a; for (auto& f : p->userSoundFiles()) a.add (juce::JSON::parse (p->patchFolder().getChildFile (f).loadFileAsString())["name"].toString()); a.sort (true); return a.joinIntoString (","); };
        p->loadFactory (3); CHECK (p->saveUserSound ("Dust 1"), "not saved"); p->loadFactory (4); CHECK (p->saveUserSound ("Dust #1"), "not saved"); CHECK (names() == "Dust #1,Dust 1", "two names that ask for one file: " + names());
        p->loadFactory (5); p->saveUserSound ("Dust #1"); p->saveUserSound ("dust 1"); CHECK (p->userSoundFiles().size() == 2 && names() == "Dust #1,dust 1", "replacing by name: " + names()); CHECK (p->saveUserSound ("#/?") && p->userSoundFiles().size() == 3, "a name of signs only is not kept");
        p->patchFolder().getChildFile ("Mine.json").replaceWithText ("not a sound"); p->saveUserSound ("Mine"); CHECK (p->patchFolder().getChildFile ("Mine.json").loadFileAsString() == "not a sound" && p->userSoundFiles().size() == 5, "a file that is not ours was written over");
        juce::String file; for (auto& f : p->userSoundFiles()) if (juce::JSON::parse (p->patchFolder().getChildFile (f).loadFileAsString())["name"].toString() == "Dust #1") file = f; CHECK (p->loadUserSound (file) && p->currentSoundName() == "Dust #1", "the right one is not loaded back");
    }
    {
        for (auto sig : { std::pair<int, int> { 7, 8 }, { 5, 8 }, { 9, 8 }, { 6, 8 }, { 4, 4 }, { 3, 4 } }) for (double at : { 0.4, 1.6 })
        {
            auto p = make(); Head h; h.num = sig.first; h.den = sig.second; h.ppq = at; p->setPlayHead (&h); p->loadFactory (0); for (auto& kv : { std::pair<const char*, float> { "land", 2.f }, { "hold", 0.f }, { "lensync", 0.f }, { "len", 0.1f }, { "stretch", 1.f }, { "end", 0.002f }, { "rift", 0.f } }) p->setParamById (kv.first, kv.second, false);
            p->setParamById ("keys", 1, false); play (*p, 1024, 64, {}, &h); h.ppq = at; double end = 0; play (*p, 64, 64, { { 0, on (60) } }, &h); for (int k = 0; k < 9000 && (k < 4 || p->engine().activeVoices()); ++k) { play (*p, 32, 32, {}, &h); end = h.ppq; }
            const double bar = 4.0 * sig.first / sig.second; CHECK (std::abs (end - bar) < 0.01, juce::String (sig.first) + "/" + juce::String (sig.second) + " from " + juce::String (at) + ": LAND BAR ends at " + juce::String (end, 3) + ", the bar at " + juce::String (bar)); p->setPlayHead (nullptr);
        }
    }
    {
        auto p = make(); std::map<juce::String, juce::var> last; p->emitToUi = [&] (const juce::String& k, const juce::var& v) { last[k] = v; }; p->handleUiMessage (msg ({ { "k", "ready" } })); p->handleUiMessage (msg ({ { "k", "keep" }, { "n", 64 }, { "on", true } })); p->timerCallback();
        const auto was = last["ways"]["family"].toString(), in = inside (*p); p->handleUiMessage (msg ({ { "k", "newBlood" } })); p->handleUiMessage (msg ({ { "k", "keep" }, { "n", 64 }, { "on", false } })); p->handleUiMessage (msg ({ { "k", "keep" }, { "n", 70 }, { "on", true } })); p->timerCallback(); CHECK (inside (*p) != in && last["ways"]["family"].toString() != was, "a new family is not told");
        p->handleUiMessage (msg ({ { "k", "family" }, { "v", was } })); p->timerCallback(); CHECK (inside (*p) == in && was.isNotEmpty() && last["ways"]["family"].toString() == was && last["ways"]["kept"].size() == 1, "NEW BLOOD and KEEP cannot be taken back");
        //  ninety changes of sound, and all the way back
        for (int i = 0; i < 90; ++i) { p->handleUiMessage (msg ({ { "k", "factory" }, { "i", 1 + i } })); p->setParamById ("shape1", (float) i, false); } const int end = (int) last["heard"]["at"]; bool all = end == 90; for (int i = 89; i > 0; --i) { p->handleUiMessage (msg ({ { "k", "goTo" }, { "i", i } })); all = all && p->currentSoundName() == bank[(size_t) i].name && std::abs (val (*p, "shape1") - (float) (i - 1)) < 1e-3f; } CHECK (all, "ninety changes of sound do not all come back");
        last.erase ("heard"); p->handleUiMessage (msg ({ { "k", "goTo" }, { "i", -5 } })); CHECK (! last["heard"].isVoid(), "a place that does not exist gets no answer"); p->emitToUi = nullptr;
    }

    say ("sounds of your own: save, load, the player's volume left alone, delete to a folder");
    {
        auto p = make(); p->loadFactory (3); p->setParamById ("shape1", 12.3f, false); p->setParamById ("volume", -9.f, false); p->bwfxRack.setEnabled (8, true); p->handleUiMessage (msg ({ { "k", "newBlood" } })); p->handleUiMessage (msg ({ { "k", "keep" }, { "n", 65 }, { "on", true } }));
        const auto rack = p->bwfxRack.toJson(), in = inside (*p).toStdString(); CHECK (p->saveUserSound ("My: first/one"), "it was not saved"); CHECK (! p->saveUserSound ("   "), "a sound without a name was saved");
        juce::var told; p->emitToUi = [&] (const juce::String& k, const juce::var& v) { if (k == "sound") told = v; }; p->saveUserSound ("My: first/one"); CHECK (told["group"].toString() == "YOURS" && told["look"].toString() == bank[3].group, "a sound of one's own forgets the group it comes from: " + told["look"].toString()); p->emitToUi = nullptr;
        const auto files = p->userSoundFiles(); CHECK (files.size() == 1 && p->patchFolder() == tmp.getChildFile ("patches"), "the file is not where it should be: " + files.joinIntoString (","));
        auto q = make(); q->setParamById ("volume", -3.f, false); if (fault != 5) CHECK (q->loadUserSound (files[0]), "it was not loaded");
        CHECK (std::abs (val (*q, "shape1") - 12.3f) < 1e-3f, "SHAPE 1 did not come back"); CHECK (std::abs (val (*q, "volume") + 3.f) < 1e-3f, "a sound changed the player's own level"); CHECK (q->bwfxRack.toJson() == rack && inside (*q).toStdString() == in, "the rack, a kept key or the seeds did not come back with the sound"); CHECK (q->currentSoundName() == "My: first/one", "the name: " + q->currentSoundName());
        { juce::MemoryBlock mb; q->getStateInformation (mb); auto r = make(); r->setStateInformation (mb.getData(), (int) mb.getSize()); juce::var t2; r->emitToUi = [&] (const juce::String& k, const juce::var& v) { if (k == "sound") t2 = v; }; for (int i = 0; i < 6; ++i) r->timerCallback(); CHECK (t2["look"].toString() == bank[3].group, "the group it comes from is lost with the project"); r->emitToUi = nullptr; }
        q->loadFactory (0); CHECK (! q->bwfxRack.getEnabled (8), "a factory sound kept the rack of the one before"); CHECK (! q->loadUserSound ("..\\..\\secrets.json") && ! q->loadUserSound ("none.json"), "a file outside the folder was read");
        //  an older file: a value it does not name is at its default, one nobody knows is passed over
        const auto f = p->patchFolder().getChildFile (files[0]); auto v = juce::JSON::parse (f.loadFileAsString()); auto words = juce::StringArray::fromTokens (v.getProperty ("sound", "").toString(), " ", ""); for (int i = words.size(); --i >= 0;) if (words[i].startsWith ("cling=") || words[i].startsWith ("rift=")) words.remove (i); words.add ("later_thing=5"); v.getDynamicObject()->setProperty ("sound", words.joinIntoString (" ")); p->patchFolder().getChildFile ("OLD.json").replaceWithText (juce::JSON::toString (v)); q->setParamById ("cling", 44, false); CHECK (q->loadUserSound ("OLD.json") && val (*q, "cling") == 0.f && std::abs (val (*q, "shape1") - 12.3f) < 1e-3f, "an older sound comes back wrong"); p->deleteUserSound ("OLD.json");
        CHECK (p->deleteUserSound (files[0]) && p->userSoundFiles().isEmpty() && p->patchFolder().getChildFile ("Deleted").getNumberOfChildFiles (juce::File::findFiles) == 2, "deleting did not move it to Deleted");
    }

    say ("the panel's side: told everything until it answers, echoes, touches, ways, back through what was heard, closing lets go");
    {
        auto p = make(); std::map<juce::String, int> n; std::map<juce::String, juce::var> last; p->emitToUi = [&] (const juce::String& k, const juce::var& v) { ++n[k]; last[k] = v; };
        for (int i = 0; i < 12; ++i) p->timerCallback(); CHECK (n["initialState"] >= 2 && n["ways"] >= 2 && n["heard"] >= 2, "it was told only " + juce::String (n["initialState"]) + " times"); CHECK (n["meter"] == 0, "the meter was sent to a panel that was not ready");
        p->handleUiMessage (msg ({ { "k", "ready" } })); for (int i = 0; i < 3; ++i) p->timerCallback(); n.clear(); p->timerCallback(); p->timerCallback(); CHECK (n["initialState"] == 0 && n["hostParam"] == 0 && n["ways"] == 0 && n["texts"] == 0, "it goes on repeating itself");
        n.clear(); for (int i = 0; i < 20; ++i) { play (*p, 1600, 256); p->timerCallback(); } CHECK (n["meter"] == 0, "the meter runs in silence");
        p->setParamById ("fcut", 1234.f, false); p->timerCallback(); CHECK (n["hostParam"] == 1 && std::abs ((float) last["hostParam"].getProperty ("fcut", 0) - 1234.f) < 0.5f, "a move of the host does not reach the panel"); CHECK (n["edited"] == 1 && (bool) last["edited"], "it does not say that the sound was changed");
        n.clear(); if (fault != 6) p->handleUiMessage (msg ({ { "k", "p" }, { "id", "fcut" }, { "v", 500.0 } })); else p->setParamById ("fcut", 500.f, false); p->timerCallback(); CHECK (std::abs (val (*p, "fcut") - 500.f) < 0.1f && n["hostParam"] == 0, "the panel's own move is sent back to it"); CHECK (last["texts"].getProperty ("fcut", "").toString() == "500 Hz", "the engine's text for the panel's own move did not come");
        p->handleUiMessage (msg ({ { "k", "p" }, { "id", "fcut" }, { "v", std::numeric_limits<double>::quiet_NaN() } })); CHECK (std::abs (val (*p, "fcut") - 500.f) < 0.1f, "a value that is no number was taken");
        n.clear(); p->setParamById ("pshp", 3, false); p->timerCallback(); CHECK (n["ways"] == 1, "a new shape is not shown"); const float at = (float) (double) (*(*last["ways"]["ways"].getArray())[0]["tab"].getArray())[20]; CHECK (std::abs (at - p->engine().curveAt (0, 20 / 128.f)) < 0.002f, "the way shown is not the way played");
        n.clear(); p->handleUiMessage (msg ({ { "k", "keep" }, { "n", 64 }, { "on", true } })); p->timerCallback(); CHECK (last["ways"]["kept"].size() == 1 && (int) last["ways"]["kept"][0] == 64, "a kept key is not shown");
        //  back and forward: nothing that was heard is lost, changes included
        p->handleUiMessage (msg ({ { "k", "factory" }, { "i", 9 } })); p->handleUiMessage (msg ({ { "k", "factory" }, { "i", 33 } })); CHECK (p->currentSoundName() == bank[33].name && last["heard"]["before"].toString() == bank[9].name, "the sound was not changed");
        const int here = (int) last["heard"]["at"]; if (fault != 7) p->handleUiMessage (msg ({ { "k", "goTo" }, { "i", here - 2 } })); CHECK (p->currentSoundName() == bank[0].name && std::abs (val (*p, "fcut") - 500.f) < 0.1f && val (*p, "pshp") == 3.f && p->engine().kept (64), "going back does not bring the changed sound back"); CHECK ((bool) last["sound"]["edited"] || (p->timerCallback(), (bool) last["edited"]), "and does not say that it was changed");
        p->handleUiMessage (msg ({ { "k", "goTo" }, { "i", here } })); CHECK (p->currentSoundName() == bank[33].name && ! p->engine().kept (64), "going forward"); p->handleUiMessage (msg ({ { "k", "goTo" }, { "i", 999 } })); CHECK (p->currentSoundName() == bank[33].name, "a place that does not exist");
        //  a note from the panel, its line, and closing
        Head h; h.bpm = 120; p->setPlayHead (&h); p->setParamById ("land", 2, false); p->setParamById ("hold", 0, false); p->setParamById ("lensync", 0, false); p->setParamById ("len", 1, false); p->setParamById ("stretch", 1, false); play (*p, 2400, 256, {}, &h);
        p->handleUiMessage (msg ({ { "k", "n" }, { "n", 60 }, { "on", true }, { "vel", 0.9 } })); n.clear(); bool lands = false; for (int i = 0; i < 8; ++i) { play (*p, 1600, 256, {}, &h); p->timerCallback(); if (auto* a = last["meter"]["ev"].getArray(); a != nullptr && a->size() == 1) { const double left = (double) (*a)[0][10], line = (double) last["meter"]["beat"] + left; lands = left > 0 && std::abs (line / 4 - std::round (line / 4)) < 0.001; } }
        CHECK (n["meter"] == 8, "a note from the panel does not reach the meter"); CHECK (lands, "the line it lands on is not told");
        p->setPlayHead (nullptr); p->setParamById ("hold", 1, false); play (*p, 256, 256); p->handleUiMessage (msg ({ { "k", "n" }, { "n", 65 }, { "on", true }, { "vel", 0.9 } })); play (*p, 24000, 256); p->emitToUi = nullptr; if (fault != 8) p->uiClosed(); play (*p, (int) SR * 25, 256); CHECK (p->engine().activeVoices() == 0, "closing the panel left a note sounding");
    }

    say ("a wild run: random parameters, notes, block sizes, sounds, rack - finite, bounded, and silent afterwards");
    {
        auto p = make (512); Head h; p->setPlayHead (&h); juce::Random r (99); float top = 0; bool ok = true;
        for (int k = 0; k < 1500 && ok; ++k)
        {
            const int n = 1 + r.nextInt (900); Buf b (2, n); juce::MidiBuffer m;
            for (int i = 0; i < 3; ++i) { const int q = r.nextInt (NP); if (q != pd::P_trim && q != pd::P_volume) p->apvts.getParameter (ID (q))->setValueNotifyingHost (r.nextFloat()); }
            if (r.nextInt (3) == 0) m.addEvent (r.nextBool() ? on (20 + r.nextInt (80), r.nextFloat()) : off (20 + r.nextInt (80)), r.nextInt (n)); if (r.nextInt (120) == 0) p->loadFactory (r.nextInt (100));
            if (r.nextInt (20) == 0) m.addEvent (juce::MidiMessage::pitchWheel (1, r.nextInt (16384)), 0); if (r.nextInt (20) == 0) m.addEvent (cc (r.nextInt (120), r.nextInt (128)), 0); if (r.nextInt (400) == 0) h.ppq = r.nextInt (64); h.rolling = k % 500 < 400;
            p->processBlock (b, m); if (h.rolling) h.ppq += n / SR * h.bpm / 60.0; const float q = b.getMagnitude (0, n); ok = std::isfinite (q); top = juce::jmax (top, q); if (fault == 9 && k == 700) top = 9;
        }
        std::printf ("     loudest sample %.3f\n", top); CHECK (ok && top <= 4.0f, "it went out of bounds: " + juce::String (top));
        allOff (*p); p->loadFactory (0); play (*p, (int) SR * 12, 512); CHECK (peak (play (*p, 4800, 512), 0, 4800) < 1e-5f, "it does not fall silent"); p->setPlayHead (nullptr);
    }

    say ("SOUND, the host's own choice of the sound: changed in the block it is moved, the same every time, and the old one rings out");
    {
        const int N = (int) pd::sounds().size(), bs = 256, at = 120 * bs, len = 340 * bs;
        const auto host = [] (Proc& q, int v) { auto* pr = q.apvts.getParameter ("sound"); static_cast<juce::AudioProcessorParameter*> (pr)->setValueNotifyingHost (pr->convertTo0to1 ((float) v)); };
        const auto two = [&] (Proc& q, int first, int second, bool ticks, int note2) { Buf out (2, len); host (q, first + 1);
            auto a = play (q, at, bs, { { 0, on (48) }, { 200 * 100, off (48) } }); host (q, second + 1); if (ticks) q.timerCallback();
            for (int c = 0; c < 2; ++c) out.copyFrom (c, 0, a, c, 0, at);
            int pos = at; std::vector<Ev> ev; if (note2) ev = { { 0, on (note2) }, { 20000, off (note2) } };
            while (pos < len) { std::vector<Ev> now; for (auto& e : ev) if (e.at >= pos - at && e.at < pos - at + bs) now.push_back ({ e.at - (pos - at), e.m }); auto b = play (q, bs, bs, now); if (ticks) q.timerCallback(); for (int c = 0; c < 2; ++c) out.copyFrom (c, pos, b, c, 0, bs); pos += bs; }
            return out; };
        float worst = 0, twice = 0, alone = 0; juce::String who;
        for (int i = 0; i < N; i += 7)
        {
            const int j = (i * 37 + 11) % N;
            auto p = make (bs), r = make (bs), o = make (bs); for (auto* q : { p.get(), r.get(), o.get() }) { q->setNonRealtime (true); play (*q, 9600, bs); }
            const auto got = two (*p, i, j, false, 55), again = two (*r, i, j, true, 55);
            twice = juce::jmax (twice, apart (got, again));
            //  the same by two instruments: one that never changes, and a fresh one with the new sound
            host (*o, i + 1); auto old = play (*o, len, bs, { { 0, on (48) }, { 20000, off (48) } });
            auto f = make (bs); f->setNonRealtime (true); f->loadFactory (j); play (*f, 9600, bs); auto fresh = play (*f, len - at, bs, { { 0, on (55) }, { 20000, off (55) } });
            for (int c = 0; c < 2; ++c) old.addFrom (c, at, fresh, c, 0, len - at);
            const float d = apart (got, old); if (d > worst) { worst = d; who = pd::sounds()[(size_t) i].name + juce::String (" -> ") + pd::sounds()[(size_t) j].name; }
            alone = juce::jmax (alone, got.getMagnitude (at, len - at));
            juce::String w; r->timerCallback(); p->timerCallback();
            auto want = make (bs); want->loadFactory (j);
            CHECK (sameSound (*p, *want, w) && sameSound (*r, *want, w) && inside (*p) == inside (*want) && p->currentSoundName() == pd::sounds()[(size_t) j].name, "SOUND: values, curves and name follow: " + w);
        }
        std::printf ("     two instruments against one that changes: %.2e apart at the most (%s); twice the same: %.2e; loudest %.2f\n", worst, who.toRawUTF8(), twice, alone);
        CHECK (worst < 2e-4f, "SOUND: new notes are the new sound's own, and the old one rings out as if nothing had happened");
        CHECK (twice < 1e-6f, "SOUND: the same with and without the message thread");
    }
    {
        //  every one of them, in a song that plays, the message thread awake or not: as an instrument that was loaded with it
        int off1 = 0; juce::String who; float worst = 0; const int bs = 256, len = 180 * bs;
        for (int j = 0; j < (int) pd::sounds().size(); ++j)
        {
            Buf r[2]; for (int way = 0; way < 2; ++way)
            {
                auto p = make (bs); Head h; h.bpm = 144; h.ppq = 100 - 40 * bs / SR * 144 / 60; p->setPlayHead (&h); if (way == 0) p->loadFactory (j); play (*p, 20 * bs, bs, {}, &h);
                if (way == 1) { auto* pr = p->apvts.getParameter ("sound"); static_cast<juce::AudioProcessorParameter*> (pr)->setValueNotifyingHost (pr->convertTo0to1 ((float) ((j * 31 + 5) % 100 + 1))); play (*p, 10 * bs, bs, { { 0, on (43) }, { 2000, off (43) } }, &h); if (j % 2) p->timerCallback(); p->handleUiMessage (msg ({ { "k", "x" } }));
                    Buf skip = play (*p, 10 * bs, bs, {}, &h); static_cast<juce::AudioProcessorParameter*> (pr)->setValueNotifyingHost (pr->convertTo0to1 ((float) (j + 1))); }
                else play (*p, 20 * bs, bs, {}, &h);
                r[way] = play (*p, len, bs, { { 0, on (55) }, { 30000, off (55) } }, &h); p->setPlayHead (nullptr);
            }
            auto* q = &r[1]; { auto p = make (bs); Head h; h.bpm = 144; h.ppq = 100 - 40 * bs / SR * 144 / 60; p->setPlayHead (&h); play (*p, 20 * bs, bs, {}, &h); auto* pr = p->apvts.getParameter ("sound"); static_cast<juce::AudioProcessorParameter*> (pr)->setValueNotifyingHost (pr->convertTo0to1 ((float) ((j * 31 + 5) % 100 + 1)));
                play (*p, 10 * bs, bs, { { 0, on (43) }, { 2000, off (43) } }, &h); play (*p, 10 * bs, bs, {}, &h); auto rest = play (*p, len, bs, {}, &h); p->setPlayHead (nullptr); for (int c = 0; c < 2; ++c) q->addFrom (c, 0, rest, c, 0, len, -1.f); }
            const float d = apart (r[0], r[1]); if (d > 1e-5f) { ++off1; who << pd::sounds()[(size_t) j].name << " " << juce::String (d, 4) << ", "; } worst = juce::jmax (worst, d);
        }
        std::printf ("     all hundred in a song: %d differ, %.2e at the most\n", off1, worst);
        CHECK (off1 == 0, "SOUND: " + who);
    }
    {
        struct Ear : juce::AudioProcessorListener { int touches = 0, all = 0; void audioProcessorParameterChanged (juce::AudioProcessor* q, int i, float) override { if (q->getParameters()[i]->getName (20) != "SOUND") ++touches; } void audioProcessorChanged (juce::AudioProcessor*, const ChangeDetails&) override { ++all; } } ear;
        auto p = make(); play (*p, 4800, 256); auto* pr = p->apvts.getParameter ("sound"); p->addListener (&ear);
        const auto host = [&] (int v) { static_cast<juce::AudioProcessorParameter*> (pr)->setValueNotifyingHost (pr->convertTo0to1 ((float) v)); };
        host (31); play (*p, 512, 256); p->timerCallback();
        CHECK (ear.touches == 0 && ear.all >= 1, "SOUND: the other parameters are not reported as touched, the host is told to read them again");
        p->setParamById ("fcut", 777.f, false); play (*p, 512, 256);
        CHECK (std::abs (p->engine().getParam (pd::P_fcut) - 777.f) < 1.f, "SOUND: a control moved afterwards counts");
        juce::MemoryBlock mb; p->getStateInformation (mb); auto q = make(); q->setStateInformation (mb.getData(), (int) mb.getSize()); play (*q, 4800, 256); q->timerCallback();
        juce::String w; CHECK (sameSound (*p, *q, w) && q->currentSoundName() == p->currentSoundName() && (int) val (*q, "sound") == 31, "SOUND: a project with a changed sound comes back changed, nothing is loaded over it: " + w);
        host (32); p->setParamById ("heat", 41.f, false); play (*p, 512, 256); p->getStateInformation (mb); auto q2 = make(); q2->setStateInformation (mb.getData(), (int) mb.getSize());
        CHECK (q2->currentSoundName() == pd::sounds()[31].name, "SOUND: saved before the panel has heard of it, the project has the new sound");
        p->handleUiMessage (msg ({ { "k", "factory" }, { "i", 5 } })); play (*p, 4800, 256); p->timerCallback();
        CHECK ((int) val (*p, "sound") == 6 && p->currentSoundName() == pd::sounds()[5].name, "SOUND follows the panel, and loads nothing twice");
        p->setParamById ("fcut", 555.f, false); play (*p, 4800, 256); p->timerCallback(); CHECK (std::abs (val (*p, "fcut") - 555.f) < 1.f, "SOUND: and leaves the player's changes alone");
        p->saveUserSound ("MINE"); play (*p, 4800, 256); p->timerCallback(); CHECK ((int) val (*p, "sound") == 0 && std::abs (val (*p, "fcut") - 555.f) < 1.f, "SOUND says YOUR OWN for a sound of one's own");
        host (6); play (*p, 4800, 256); p->timerCallback(); CHECK (p->currentSoundName() == pd::sounds()[5].name && std::abs (val (*p, "fcut") - 555.f) > 1.f, "SOUND: from one's own to a factory sound");
        p->removeListener (&ear);
    }
    {
        //  faster than anything rings out, with the panel changing sounds from its own thread meanwhile
        auto p = make (128); auto* pr = p->apvts.getParameter ("sound"); float step = 0, last = 0, pk = 0; double dear = 0, usual = 0; int n = 0;
        for (int i = 0; i < 1500; ++i)
        {
            if (i % 9 == 0) static_cast<juce::AudioProcessorParameter*> (pr)->setValue (pr->convertTo0to1 ((float) (1 + (i * 13) % 100)));
            const auto t0 = juce::Time::getMillisecondCounterHiRes(); auto b = play (*p, 128, 128, i % 9 == 0 ? std::vector<Ev> { { 0, on (40 + i % 24) }, { 100, off (40 + i % 24) } } : std::vector<Ev>()); const auto t = juce::Time::getMillisecondCounterHiRes() - t0;
            if (i % 9 == 0) { dear = juce::jmax (dear, t); ++n; } else usual += t;
            for (int k = 0; k < 128; ++k) { const float x = b.getSample (0, k); step = juce::jmax (step, std::abs (x - last)); last = x; pk = juce::jmax (pk, std::abs (x)); }
            if (i % 11 == 0) p->timerCallback();
        }
        std::printf ("     a change every 24 ms: peak %.2f, largest step %.2f; the block of a change at most %.2f ms, the others %.2f ms on average\n", pk, step, dear, usual / (1500 - n));
        CHECK (std::isfinite (pk) && pk < 8.f, "SOUND: many changes stay finite");
        std::atomic<bool> go { true }; std::thread th ([&] { int i = 0; while (go) { static_cast<juce::AudioProcessorParameter*> (pr)->setValue (pr->convertTo0to1 ((float) (1 + (++i * 7) % 100))); auto b = play (*p, 128, 128, { { 0, on (50) }, { 90, off (50) } }); if (! std::isfinite (b.getMagnitude (0, 128))) { go = false; return; } std::this_thread::sleep_for (std::chrono::milliseconds (1)); } });
        for (int i = 0; i < 150; ++i) { p->loadFactory ((i * 31) % 100); p->timerCallback(); juce::MemoryBlock mb; p->getStateInformation (mb); if (i % 5 == 0) p->setStateInformation (mb.getData(), (int) mb.getSize()); }
        CHECK (go.load(), "SOUND: the panel and the host change sounds at the same time, and nothing breaks"); go = false; th.join();
        p->loadFactory (9); play (*p, 4800, 128); p->timerCallback(); auto w = make(); w->loadFactory (9); juce::String x; CHECK (sameSound (*p, *w, x), "SOUND: and afterwards it is right: " + x);
    }
    mutateTest ({ 0, 33, 71 }, 60);
    say ("the rack is there and is heard");
    {
        auto p = make(), q = make(); p->bwfxRack.setEnabled (0, true); play (*p, 9600, 256); play (*q, 9600, 256); const Buf a = play (*p, 24000, 256, { { 0, on (60) } }), b = play (*q, 24000, 256, { { 0, on (60) } });
        double d = 0, s = 0; for (int i = 0; i < 24000; ++i) { d += std::pow (a.getSample (0, i) - b.getSample (0, i), 2); s += std::pow (b.getSample (0, i), 2); } CHECK (d > 0.001 * s, "TUBE in the rack changes nothing");
    }
    CHECK (house.exists() == houseWas, "the test touched the real patch folder");
    }
    tmp.deleteRecursively();
    std::printf ("\n%d checks, %d failed - %s\n", checks, fails, fails ? "FAILURES" : "ALL CLEAR");
    return fails ? 1 : 0;
}
