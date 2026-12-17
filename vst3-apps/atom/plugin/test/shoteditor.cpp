// ATOM panel snapshot. Renders the REAL editor to PNGs for a handful of
// presets and drums, and measures what a picture alone would only suggest:
// every control is on the panel, none overlaps another, no label or value is
// cut off, and the hit display actually drew both the heads and the rest.
//
//   atshot <out-dir>

#include <JuceHeader.h>

#include "../src/PluginProcessor.h"
#include "../src/PluginEditor.h"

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
}

int main (int argc, char** argv)
{
    const juce::ScopedJuceInitialiser_GUI gui;
    const juce::File dir = argc > 1 ? juce::File (juce::String (argv[1])) : juce::File::getCurrentWorkingDirectory();
    dir.createDirectory();

    ATomProcessor::rememberView = false;      // never touch the user's own default view
    ATomProcessor proc;
    proc.prepareToPlay (48000.0, 256);
    std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
    auto* se = dynamic_cast<ATomEditor*> (ed.get());
    CHECK (se != nullptr, "no editor");
    if (se == nullptr) return 1;
    ed->setBounds (0, 0, ed->getWidth(), ed->getHeight());
    int continuous = 0;
    for (int i = 0; i < at::kNumParams; ++i) if (at::specs()[i].kind == at::K_FLOAT) ++continuous;
    std::printf ("  editor %d x %d, %d knobs\n", ed->getWidth(), ed->getHeight(), se->numKnobs());
    CHECK (se->numKnobs() == continuous, "%d knobs for %d continuous parameters", se->numKnobs(), continuous);

    auto geometry = [&] (const char* view)
    {
        std::printf ("  %s view:\n", view);
        std::vector<juce::Component*> kids;
        for (auto* k : ed->getChildren()) kids.push_back (k);
        const auto bounds = ed->getLocalBounds();
        int outside = 0, overlaps = 0, cut = 0;
        for (size_t i = 0; i < kids.size(); ++i)
        {
            auto* a = kids[i];
            if (! a->isVisible() || a->getWidth() == 0) continue;
            if (! bounds.contains (a->getBounds())) { ++outside; std::printf ("  outside: %s %s\n", typeid (*a).name(), a->getBounds().toString().toRawUTF8()); }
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
                juce::String widest;
                for (double v : { s->getMinimum(), s->getMaximum(), (s->getMinimum() + s->getMaximum()) * 0.5, s->getMaximum() * 0.99 })
                {
                    const auto t = s->getTextFromValue (v);
                    if (t.length() > widest.length()) widest = t;
                }
                const float tw = juce::GlyphArrangement::getStringWidth (juce::Font (juce::FontOptions (15.0f)), widest);
                if (tw > (float) juce::jmin (s->getTextBoxWidth(), s->getWidth()) - 4.0f)
                { ++cut; std::printf ("  value cut: %s in %d\n", widest.toRawUTF8(), s->getWidth()); }
                if (s->getHeight() < 80) { ++cut; std::printf ("  knob too small: %d px\n", s->getHeight()); }
            }
            if (auto* c = dynamic_cast<juce::ComboBox*> (a))
            {
                //  every item must fit its box, not only the one showing
                const auto f = juce::Font (juce::FontOptions ((float) (c->getHeight() > 30 ? 17.0f : 14.0f), juce::Font::bold));
                for (int k = 0; k < c->getNumItems(); ++k)
                {
                    const float tw = juce::GlyphArrangement::getStringWidth (f, c->getItemText (k));
                    if (tw > (float) c->getWidth() - 30.0f) { ++cut; std::printf ("  menu item cut: %s in %d\n", c->getItemText (k).toRawUTF8(), c->getWidth()); }
                }
            }
            if (auto* b = dynamic_cast<juce::TextButton*> (a))
            {
                const float tw = juce::GlyphArrangement::getStringWidth (juce::Font (juce::FontOptions (juce::jmin (15.0f, b->getHeight() * 0.6f))), b->getButtonText());
                if (tw > (float) b->getWidth() - 4.0f) { ++cut; std::printf ("  button text cut: %s in %d\n", b->getButtonText().toRawUTF8(), b->getWidth()); }
            }
        }
        std::printf ("  %d components: %d outside, %d overlapping, %d cut off or too small\n",
                     (int) kids.size(), outside, overlaps, cut);
        CHECK (outside == 0 && overlaps == 0 && cut == 0, "the panel layout is broken");
    };
    se->setView (true);
    geometry ("ADVANCED");
    se->setView (false);
    geometry ("SIMPLE");

    // ---- the view: SIMPLE hides, never changes; hidden edits are counted, put back, and undone ----
    {
        int simpleFloats = 0;
        for (int i = 0; i < at::kNumParams; ++i) if (at::specs()[i].kind == at::K_FLOAT && at::inSimpleView (at::specs()[i].id)) ++simpleFloats;
        proc.setCurrentProgram (at::presetByName ("TAMA SCB"));
        se->setView (true);
        const auto before = proc.currentParams();
        const int advKnobs = se->visibleKnobs();
        se->setView (false);
        const int simKnobs = se->visibleKnobs();
        const auto after = proc.currentParams();
        bool same = true;
        for (int i = 0; i < at::kNumParams; ++i) same = same && before.*(at::specs()[i].member) == after.*(at::specs()[i].member);
        std::printf ("  view: ADVANCED shows %d knobs, SIMPLE %d (of %d simple controls); switching changed %s\n", advKnobs, simKnobs, simpleFloats, same ? "nothing" : "THE SOUND");
        CHECK (advKnobs == continuous && simKnobs == simpleFloats && same, "the view does not just hide controls");
        se->refreshEditsNow();
        const auto t0 = se->editsText();
        auto* ten = proc.apvts.getParameter ("tension");
        const float tLoaded = proc.currentParams().tension;
        ten->setValueNotifyingHost (ten->convertTo0to1 (9.0f));
        se->refreshEditsNow();
        const auto t1 = se->editsText();
        se->clickEdits();
        const float tReset = proc.currentParams().tension;
        const auto t2 = se->editsText();
        se->clickEdits();
        const float tUndo = proc.currentParams().tension;
        std::printf ("  hidden edits: loaded '%s'; TENSION moved: '%s'; reset: TENSION %.2f -> %.2f, '%s'; undo: TENSION %.2f\n",
                     t0.toRawUTF8(), t1.toRawUTF8(), 9.0, tReset, t2.toRawUTF8(), tUndo);
        CHECK (t0 == "NO HIDDEN EDITS" && t1 == "1 HIDDEN EDIT" && std::abs (tReset - tLoaded) < 0.01f && t2 == "UNDO RESET" && std::abs (tUndo - 9.0f) < 0.01f,
               "the hidden-edit lamp does not count, reset and undo");
        //  the view and the sound as loaded travel with the project
        juce::MemoryBlock mb; proc.getStateInformation (mb);
        ATomProcessor p2; p2.setStateInformation (mb.getData(), (int) mb.getSize());
        std::printf ("  a project restores the view (%s) and the sound as loaded (%d hidden edits)\n", p2.advancedView() ? "ADVANCED" : "SIMPLE", p2.hiddenEdits());
        CHECK (! p2.advancedView() && p2.hiddenEdits() == 1, "the view or the sound as loaded is not saved with the project");
        se->setView (false);
        proc.setCurrentProgram (at::presetByName ("TAMA SCB"));
        se->refreshDisplayNow(); se->refreshEditsNow();
        shoot (*ed, dir.getChildFile ("panel-simple.png"));
        shoot (*ed, dir.getChildFile ("panel-simple-2x.png"), 2.0f);
        se->setView (true);
    }

    // ---- pictures, and the display actually draws the snare ---------------------
    const char* shots[] = { "Studio Toms", "Rock Toms", "Floor Thunder", "Gated Eighties", "Simmons SDS-V", "808 Toms", "Dub Toms", "Seventies Dead" };
    const char* names[] = { "studio", "rock", "floor", "eighties", "simmons", "808", "dub", "dead" };
    const int drums[] = { 1, 0, 5, 3, 2, 4, 1, 2 };
    for (int i = 0; i < 8; ++i)
    {
        const int idx = at::presetByName (shots[i]);
        CHECK (idx >= 0, "no preset %s", shots[i]);
        proc.setCurrentProgram (idx);
        if (auto* t = proc.apvts.getParameter ("tom")) t->setValueNotifyingHost (t->convertTo0to1 ((float) drums[i]));
        se->refreshDisplayNow();
        shoot (*ed, dir.getChildFile (juce::String ("panel-") + names[i] + ".png"));
        //  and the display alone, for the landing page's gallery
        {
            const auto d = ed->createComponentSnapshot (se->displayBounds(), false, 2.0f);
            const auto out = dir.getChildFile (juce::String ("hit-") + names[i] + ".png");
            out.deleteFile();
            juce::FileOutputStream os (out);
            juce::PNGImageFormat().writeImageToStream (d, os);
        }
    }
    //  the heads show as warm pixels and the stick, shell and room as steel ones
    proc.setCurrentProgram (at::presetByName ("Rock Toms"));
    se->refreshDisplayNow();
    const auto img = ed->createComponentSnapshot (se->displayBounds(), false, 1.0f);
    int warm = 0, steel = 0;
    for (int y = 40; y < img.getHeight() - 20; ++y)
        for (int x = 0; x < img.getWidth() - 40; ++x)
        {
            const auto c = img.getPixelAt (x, y);
            if (c.getRed() > 170 && c.getGreen() < 140 && c.getBlue() < 90) ++warm;
            if (c.getBlue() > 150 && c.getRed() < 140) ++steel;
        }
    std::printf ("  the hit display: %d head pixels, %d stick/shell/room pixels\n", warm, steel);
    //  a missing layer is zero
    CHECK (warm > 1200 && steel > 300, "the display did not draw both layers");

    shoot (*ed, dir.getChildFile ("panel-2x.png"), 2.0f);
    std::printf ("\n%d checks - %s\n  wrote %s\n", checks, failures == 0 ? "ALL CLEAR" : "FAILURES",
                 dir.getFullPathName().toRawUTF8());
    return failures == 0 ? 0 : 1;
}
