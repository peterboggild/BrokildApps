/*  sykeep - projects and sounds written by one version and opened by another.  It uses only what every version of the
    wrapper has, so the same file is built against an older version's sources (see HANDOVER.md, "Between versions").

      sykeep keep <folder>     this version writes: every factory sound and twelve edited ones as a host saves a project
                               (with lanes, rack and a MIDI map), the edited ones also as sounds of one's own, every value
                               as text, and two seconds of each as it sounds
      sykeep opened <folder>   this version opens them and compares: values, lanes, rack, map, name, and the sound itself  */
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "DemoRiff.h"

using Proc = SyreAudioProcessor;
static const double SR = 48000.0; static const int N = 96000;
static juce::File tmp;
static std::unique_ptr<Proc> make()
{
    auto p = std::make_unique<Proc>(); p->patchFolderOverride = tmp.getChildFile ("patches"); p->setPlayConfigDetails (0, 2, SR, 256); p->prepareToPlay (SR, 256); return p;
}
static juce::AudioBuffer<float> riff (Proc& p)
{
    juce::AudioBuffer<float> out (2, N), b (2, 256);
    for (int at = 0; at < N; at += 256)
    {
        juce::MidiBuffer mb;
        for (int i = 0; i < 12; ++i) { const auto& r = sy::DEMO_RIFF[i]; const int n = r.note < 0 ? 33 : r.note, a = 500 + i * 6000, o = a + (r.slide ? 6700 : 3000);
            if (a >= at && a < at + 256) mb.addEvent (juce::MidiMessage::noteOn (1, n, r.vel > 0 ? r.vel : 0.6f), a - at); if (o >= at && o < at + 256) mb.addEvent (juce::MidiMessage::noteOff (1, n), o - at); }
        b.clear(); p.processBlock (b, mb); for (int c = 0; c < 2; ++c) out.copyFrom (c, at, b, c, 0, 256);
    }
    return out;
}
static juce::String all (Proc& p)
{
    juce::String s; s << p.currentSoundName() << "\n" << p.lanesText() << "\n" << juce::String (p.bwfxRack.toJson()) << "\n" << p.midiLearn.toString (p.ids) << "\n" << juce::String (p.soundTrimDb(), 4) << "\n";
    for (int i = 0; i < sy::NUM_PARAMS; ++i) s << sy::spec (i).id << "=" << juce::String (p.apvts.getRawParameterValue (sy::spec (i).id)->load(), 6) << "\n";
    return s;
}
static void edit (Proc& p, int i)
{
    juce::Random r (100 + i); for (int k = 0; k < 9; ++k) { const int n = r.nextInt (sy::NUM_PARAMS); const juce::String id (sy::spec (n).id); if (id == "volume" || id == "phones" || id == "bendrange") continue; if (auto* q = p.apvts.getParameter (id)) q->setValueNotifyingHost (r.nextFloat()); }
    p.setLanesText ("syre-lanes 1\nOCTAVE 5 " + juce::String (7 + i) + " | 0 -1 0 1 0 | |\nACCENT 3 4 | 1 0 0 | |\n", true); p.bwfxRack.setEnabled (7, true); p.midiLearn.bind (20 + i, 2); p.midiLearn.bind (74, 5);
}
static float apart (const juce::AudioBuffer<float>& b, const juce::File& w)
{
    juce::MemoryBlock raw; w.loadFileAsData (raw); if (raw.getSize() != 2 * N * sizeof (float)) return 9; float d = 0;
    for (int c = 0; c < 2; ++c) for (int k = 0; k < N; ++k) d = juce::jmax (d, std::abs (static_cast<const float*> (raw.getData())[c * N + k] - b.getSample (c, k))); return d;
}
int main (int argc, char** argv)
{
    if (argc < 3) { std::printf ("sykeep keep|opened <folder>\n"); return 2; }
    juce::ScopedJuceInitialiser_GUI gui; const bool write = juce::String (argv[1]) == "keep"; const juce::File dir (argv[2]); dir.createDirectory(); tmp = dir.getChildFile (write ? "tmp-keep" : "tmp-opened"); tmp.deleteRecursively();
    if (write)
    {
        const int ns = sy::numSounds(); int n = 0;
        for (int i = 0; i < ns + 12; ++i, ++n)
        {
            auto p = make(); p->loadFactory (i < ns ? i : (i * 5) % ns); if (i >= ns) edit (*p, i - ns);
            juce::AudioBuffer<float> warm (2, 256); juce::MidiBuffer none; warm.clear(); p->processBlock (warm, none);
            const auto f = dir.getChildFile (juce::String (i)); juce::MemoryBlock mb; p->getStateInformation (mb); f.withFileExtension ("state").replaceWithData (mb.getData(), mb.getSize());
            if (i >= ns) { p->saveUserSound ("KEPT " + juce::String (i)); const auto files = p->userSoundFiles(); for (auto& u : files) if (u.contains (juce::String (i))) p->patchFolder().getChildFile (u).copyFileTo (f.withFileExtension ("json")); }
            auto q = make(); q->setStateInformation (mb.getData(), (int) mb.getSize()); q->processBlock (warm, none);
            f.withFileExtension ("txt").replaceWithText (all (*q), false, false, "\n"); const auto b = riff (*q); juce::MemoryBlock raw; for (int c = 0; c < 2; ++c) raw.append (b.getReadPointer (c), N * sizeof (float)); f.withFileExtension ("raw").replaceWithData (raw.getData(), raw.getSize());
        }
        dir.getChildFile ("count.txt").replaceWithText (juce::String (n) + " " + juce::String (ns) + " " + SY_BUILD_ID); tmp.deleteRecursively();
        std::printf ("%d projects written by %s (%d factory sounds, 12 edited and kept as sounds of one's own)\n", n, SY_BUILD_ID, ns); return 0;
    }
    const auto count = juce::StringArray::fromTokens (dir.getChildFile ("count.txt").loadFileAsString(), " ", ""); const int n = count[0].getIntValue(), ns = count[1].getIntValue(); int bad = 0, sounds = 0; float worst = 0, worstS = 0;
    for (int i = 0; i < n; ++i)
    {
        const auto f = dir.getChildFile (juce::String (i)); juce::MemoryBlock mb; f.withFileExtension ("state").loadFileAsData (mb); const auto want = f.withFileExtension ("txt").loadFileAsString();
        juce::AudioBuffer<float> warm (2, 256); juce::MidiBuffer none; warm.clear();
        auto q = make(); q->setStateInformation (mb.getData(), (int) mb.getSize()); q->processBlock (warm, none); const auto got = all (*q); const float d = apart (riff (*q), f.withFileExtension ("raw")); worst = juce::jmax (worst, d);
        if (got != want || d > 1e-5f) { ++bad; std::printf ("  FAIL  project %d (%s): %s, sound apart %g\n", i, q->currentSoundName().toRawUTF8(), got == want ? "values the same" : "VALUES DIFFER", d);
            if (got != want) { const auto a = juce::StringArray::fromLines (want), b = juce::StringArray::fromLines (got); for (int k = 0, shown = 0; k < juce::jmax (a.size(), b.size()) && shown < 3; ++k) if (a[k] != b[k]) { ++shown; std::printf ("          was: %s\n          now: %s\n", a[k].substring (0, 110).toRawUTF8(), b[k].substring (0, 110).toRawUTF8()); } } }
        if (i >= ns)        //  the same as a sound of one's own, loaded into a plug-in that was somewhere else
        {
            auto u = make(); u->loadFactory (1); u->patchFolder().createDirectory(); f.withFileExtension ("json").copyFileTo (u->patchFolder().getChildFile ("kept.json")); const bool ok = u->loadUserSound ("kept.json"); u->processBlock (warm, none);
            //  a sound holds no MIDI map and not the player's own three; the rest must be the project's
            auto a = juce::StringArray::fromLines (want), b = juce::StringArray::fromLines (all (*u)); bool same = ok && a.size() == b.size();
            for (int k = 0; same && k < a.size(); ++k) { if (k == 0 || juce::CharacterFunctions::isDigit (a[k][0]) || juce::CharacterFunctions::isDigit (b[k][0]) || a[k].startsWith ("volume=") || a[k].startsWith ("phones=") || a[k].startsWith ("bendrange=")) continue; if (a[k] != b[k]) { same = false; std::printf ("          sound %d was: %s\n                   now: %s\n", i, a[k].substring (0, 100).toRawUTF8(), b[k].substring (0, 100).toRawUTF8()); } }
            for (const char* id : { "volume", "phones", "bendrange" }) if (auto* pr = u->apvts.getParameter (id)) pr->setValueNotifyingHost (q->apvts.getParameter (id)->getValue());
            //  the change of sound fades through silence and the rack comes in: the project is given the same wait, and the two are compared
            auto q2 = make(); q2->setStateInformation (mb.getData(), (int) mb.getSize()); for (auto* x : { u.get(), q2.get() }) for (int w = 0; w < 400; ++w) { warm.clear(); x->processBlock (warm, none); }
            const auto bu = riff (*u), bq = riff (*q2); float ds = 0; for (int c = 0; c < 2; ++c) for (int k = 0; k < N; ++k) ds = juce::jmax (ds, std::abs (bu.getSample (c, k) - bq.getSample (c, k))); worstS = juce::jmax (worstS, ds); ++sounds;
            if (! same || ds > 1e-5f) { ++bad; std::printf ("  FAIL  sound of one's own %d: %s, sound apart %g\n", i, same ? "values the same" : "VALUES DIFFER", ds); }
        }
    }
    tmp.deleteRecursively();
    std::printf ("%d projects of %s opened by %s: %d not the same; they sound apart by %g at most.  %d sounds of one's own loaded: apart by %g at most\n", n, count[2].toRawUTF8(), SY_BUILD_ID, bad, worst, sounds, worstS);
    return bad ? 1 : 0;
}
