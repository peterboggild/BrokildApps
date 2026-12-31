// KICKSTART panel snapshot. Renders the REAL editor to PNGs for a handful of
// presets, and measures what a picture alone would only suggest: every
// control is on the panel, none overlaps another, no label or value is cut
// off, and the hit display actually drew a kick.
//
//   ksshot <out-dir>

#include <JuceHeader.h>

#include "../src/PluginProcessor.h"
#include "../src/PluginEditor.h"
#include "../src/Dansk.h"

static int failures = 0, checks = 0;
#define CHECK(cond, ...) do { ++checks; if (!(cond)) { ++failures; \
    std::printf ("FAIL @%d: ", __LINE__); std::printf (__VA_ARGS__); std::printf ("\n"); } } while (0)

namespace
{
    void shoot (juce::Component& c, const juce::File& out, float scale = 1.0f)
    {
        const auto img = c.createComponentSnapshot (c.getLocalBounds(), false, scale);
        out.deleteFile();
        juce::FileOutputStream os (out);
        juce::PNGImageFormat().writeImageToStream (img, os);
    }

    void walk (juce::Component& c, std::vector<juce::Component*>& into)
    {
        for (auto* k : c.getChildren()) { into.push_back (k); }
    }
}

int main (int argc, char** argv)
{
    const juce::ScopedJuceInitialiser_GUI gui;
    const juce::File dir = argc > 1 ? juce::File (juce::String (argv[1])) : juce::File::getCurrentWorkingDirectory();
    dir.createDirectory();

    KickstartProcessor::rememberView = false;      // never touch the user's own default view
    KickstartProcessor proc;
    proc.prepareToPlay (48000.0, 256);
    std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
    auto* ke = dynamic_cast<KickstartEditor*> (ed.get());
    CHECK (ke != nullptr, "no editor");
    if (ke == nullptr) return 1;
    ed->setBounds (0, 0, ed->getWidth(), ed->getHeight());
    std::printf ("  editor %d x %d, %d knobs\n", ed->getWidth(), ed->getHeight(), ke->numKnobs());
    CHECK (ke->numKnobs() == ks::kNumParams - 2, "%d knobs for %d continuous parameters", ke->numKnobs(), ks::kNumParams - 2);

    // ---- geometry: on the panel, no overlaps, nothing cut off, in both views ---------------
    auto geometry = [&] (const char* view)
    {
    std::printf ("  %s view:\n", view);
    std::vector<juce::Component*> kids;
    walk (*ed, kids);
    const auto bounds = ed->getLocalBounds();
    int outside = 0, overlaps = 0, cut = 0;
    for (size_t i = 0; i < kids.size(); ++i)
    {
        auto* a = kids[i];
        if (! a->isVisible() || a->getWidth() == 0) continue;
        if (! bounds.contains (a->getBounds())) { ++outside; std::printf ("  outside: %s\n", a->getName().toRawUTF8()); }
        for (size_t j = i + 1; j < kids.size(); ++j)
        {
            auto* b = kids[j];
            if (! b->isVisible() || b->getWidth() == 0) continue;
            if (a->getBounds().intersects (b->getBounds()))
            {
                ++overlaps;
                std::printf ("  overlap: %s %s / %s %s\n", typeid (*a).name(), a->getBounds().toString().toRawUTF8(),
                             typeid (*b).name(), b->getBounds().toString().toRawUTF8());
            }
        }
        if (auto* l = dynamic_cast<juce::Label*> (a))
        {
            const float tw = juce::GlyphArrangement::getStringWidth (l->getFont(), l->getText());
            if (tw > (float) l->getWidth() - 2.0f) { ++cut; std::printf ("  label cut: %s\n", l->getText().toRawUTF8()); }
        }
        if (auto* s = dynamic_cast<juce::Slider*> (a))
        {
            //  the widest value this knob can show must fit its text box
            juce::String widest;
            for (double v : { s->getMinimum(), s->getMaximum(), (s->getMinimum() + s->getMaximum()) * 0.5 })
            {
                const auto t = s->getTextFromValue (v);
                if (t.length() > widest.length()) widest = t;
            }
            const float tw = juce::GlyphArrangement::getStringWidth (juce::Font (juce::FontOptions (15.0f)), widest);
            if (tw > (float) juce::jmin (s->getTextBoxWidth(), s->getWidth()) - 4.0f)
            { ++cut; std::printf ("  value cut: %s in %d\n", widest.toRawUTF8(), s->getWidth()); }
            if (s->getHeight() < 80) { ++cut; std::printf ("  knob too small: %d px\n", s->getHeight()); }
        }
    }
    std::printf ("  %d components: %d outside, %d overlapping, %d cut off or too small\n",
                 (int) kids.size(), outside, overlaps, cut);
    CHECK (outside == 0 && overlaps == 0 && cut == 0, "the panel layout is broken");
    };
    ke->setView (true);
    geometry ("ADVANCED");
    ke->setView (false);
    geometry ("SIMPLE");

    // ---- the view: SIMPLE hides, never changes; hidden edits are counted, put back, and undone ----
    {
        int simpleFloats = 0;
        for (int i = 0; i < ks::kNumParams; ++i) if (ks::specs()[i].kind == ks::K_FLOAT && ks::inSimpleView (ks::specs()[i].id)) ++simpleFloats;
        proc.setCurrentProgram (1);
        ke->setView (true);
        const auto before = proc.currentParams();
        const int advKnobs = ke->visibleKnobs();
        ke->setView (false);
        const int simKnobs = ke->visibleKnobs();
        const auto after = proc.currentParams();
        bool same = true;
        for (int i = 0; i < ks::kNumParams; ++i) same = same && before.*(ks::specs()[i].member) == after.*(ks::specs()[i].member);
        std::printf ("  view: ADVANCED shows %d knobs, SIMPLE %d (of %d simple controls); switching changed %s\n", advKnobs, simKnobs, simpleFloats, same ? "nothing" : "THE SOUND");
        CHECK (advKnobs == ke->numKnobs() && simKnobs == simpleFloats && same, "the view does not just hide controls");
        ke->refreshEditsNow();
        const auto t0 = ke->editsText();
        auto* sh = proc.apvts.getParameter ("shell");
        const float sLoaded = proc.currentParams().shell;
        sh->setValueNotifyingHost (sh->convertTo0to1 (0.6f));
        ke->refreshEditsNow();
        const auto t1 = ke->editsText();
        ke->clickEdits();
        const float sReset = proc.currentParams().shell;
        const auto t2 = ke->editsText();
        ke->clickEdits();
        const float sUndo = proc.currentParams().shell;
        std::printf ("  hidden edits: loaded '%s'; SHELL moved: '%s'; reset: SHELL %.2f -> %.2f, '%s'; undo: SHELL %.2f\n",
                     t0.toRawUTF8(), t1.toRawUTF8(), 0.6, sReset, t2.toRawUTF8(), sUndo);
        CHECK (t0 == "NO HIDDEN EDITS" && t1 == "1 HIDDEN EDIT" && std::abs (sReset - sLoaded) < 0.01f && t2 == "UNDO RESET" && std::abs (sUndo - 0.6f) < 0.01f,
               "the hidden-edit lamp does not count, reset and undo");
        juce::MemoryBlock mb; proc.getStateInformation (mb);
        KickstartProcessor p2; p2.setStateInformation (mb.getData(), (int) mb.getSize());
        std::printf ("  a project restores the view (%s) and the sound as loaded (%d hidden edits)\n", p2.advancedView() ? "ADVANCED" : "SIMPLE", p2.hiddenEdits());
        CHECK (! p2.advancedView() && p2.hiddenEdits() == 1, "the view or the sound as loaded is not saved with the project");
        proc.setCurrentProgram (1);
        ke->refreshDisplayNow(); ke->refreshEditsNow();
        shoot (*ed, dir.getChildFile ("panel-simple.png"));
        ke->setView (true);
    }

    // ---- Danish: everything has a word, it fits, and only the panel changes ------------------
    {
        proc.setCurrentProgram (1); ke->setView (true); ke->refreshDisplayNow();
        const auto before = proc.currentParams();
        auto pixels = [&] { return ed->createComponentSnapshot (ed->getLocalBounds(), false, 1.0f); };
        auto differ = [] (const juce::Image& a, const juce::Image& b)
        { int n = 0; for (int y = 0; y < a.getHeight(); ++y) for (int x = 0; x < a.getWidth(); ++x) if (a.getPixelAt (x, y) != b.getPixelAt (x, y)) ++n; return n; };
        juce::StringArray names, hostText; for (auto* p : proc.getParameters()) { names.add (p->getName (64)); hostText.add (p->getCurrentValueAsText()); }
        const auto en = pixels();
        dansk::missing.clear();
        ke->setDansk (true);
        geometry ("ADVANCED, Danish");
        shoot (*ed, dir.getChildFile ("panel-dansk.png"));
        const auto da = pixels();
        ke->setView (false);
        geometry ("SIMPLE, Danish");
        CHECK (ke->editsText() == dansk::u ("INGEN SKJULTE ÆNDRINGER"), "the lamp says '%s'", ke->editsText().toRawUTF8());
        auto* sh = proc.apvts.getParameter ("shell");
        const float was = sh->getValue();
        sh->setValueNotifyingHost (0.6f); ke->refreshEditsNow();
        CHECK (ke->editsText() == dansk::u ("1 SKJULT ÆNDRING"), "the lamp says '%s'", ke->editsText().toRawUTF8());
        shoot (*ed, dir.getChildFile ("panel-dansk-enkel.png"));
        sh->setValueNotifyingHost (was);
        for (const auto& m : dansk::missing) std::printf ("  no Danish for: %s\n", m.toRawUTF8());
        CHECK (dansk::missing.empty(), "%d texts have no Danish", (int) dansk::missing.size());
        int longHints = 0;
        for (const auto& k : dansk::knobs)
        {
            bool known = false; for (int i = 0; i < ks::kNumParams; ++i) known = known || std::strcmp (ks::specs()[i].id, k.id) == 0;
            CHECK (known, "Danish for a control that does not exist: %s", k.id);
            if (dansk::u (k.hint).length() > 176) { ++longHints; std::printf ("  long hint: %s\n", k.id); }
        }
        CHECK (longHints == 0, "%d hints do not fit their box", longHints);
        juce::StringArray names2, hostText2; for (auto* p : proc.getParameters()) { names2.add (p->getName (64)); hostText2.add (p->getCurrentValueAsText()); }
        CHECK (names == names2 && hostText == hostText2, "the host sees other names or values in Danish");
        const auto after = proc.currentParams();
        bool same = true;
        for (int i = 0; i < ks::kNumParams; ++i) same = same && std::abs (before.*(ks::specs()[i].member) - after.*(ks::specs()[i].member)) < 1.0e-5f * (1.0f + std::abs (before.*(ks::specs()[i].member)));
        CHECK (same, "the language changed the sound");
        ke->setDansk (false); ke->setView (true); ke->refreshDisplayNow();
        const int back = differ (en, pixels()), changed = differ (en, da);
        std::printf ("  Danish changes %d pixels; back in English %d differ\n", changed, back);
        CHECK (changed > 2000 && back == 0, "switching back does not give the English panel");
    }

    // ---- pictures, and the display actually draws the kick ---------------------
    const int shots[] = { 9, 7, 1, 21, 20, 24 };
    const char* names[] = { "909", "808", "studio", "gabber", "rumble", "trap" };
    for (int i = 0; i < 6; ++i)
    {
        proc.setCurrentProgram (shots[i]);
        ke->refreshDisplayNow();
        shoot (*ed, dir.getChildFile (juce::String ("panel-") + names[i] + ".png"));
    }
    //  the kick shows as hot-orange pixels in the display area
    proc.setCurrentProgram (9);
    ke->refreshDisplayNow();
    const auto img = ed->createComponentSnapshot ({ 16, 76, 1240, 262 }, false, 1.0f);
    int hot = 0;
    for (int y = 0; y < img.getHeight(); ++y)
        for (int x = 0; x < img.getWidth(); ++x)
        {
            const auto c = img.getPixelAt (x, y);
            if (c.getRed() > 180 && c.getGreen() < 140 && c.getBlue() < 90) ++hot;
        }
    std::printf ("  the hit display: %d kick-coloured pixels\n", hot);
    CHECK (hot > 4000, "the display did not draw the kick");

    shoot (*ed, dir.getChildFile ("panel-2x.png"), 2.0f);
    std::printf ("\n%d checks - %s\n  wrote %s\n", checks, failures == 0 ? "ALL CLEAR" : "FAILURES",
                 dir.getFullPathName().toRawUTF8());
    return failures == 0 ? 0 : 1;
}
