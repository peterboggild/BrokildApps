// LEGION panel snapshot. Legion has no standalone and no web panel, so the
// only way to judge the editor is to render it and look at it — the house
// lesson, paid for several times over: a control can be working and still be
// invisible, and grep cannot see a layer that paints nothing.
//
// Renders the real LegionEditor twice, rack closed and rack open, and writes
// two PNGs. It also MEASURES the thing that went wrong once already: with the
// rack open, no control belonging to the main panel may still be visible
// underneath it. That check is the regression gate; the pictures are for eyes.
//
//   legionshot <out-dir>

#include <JuceHeader.h>

#include "../src/PluginProcessor.h"
#include "../src/PluginEditor.h"

static int failures = 0, checks = 0;
#define CHECK(cond, ...) do { ++checks; if (!(cond)) { ++failures; \
    std::printf ("FAIL @%d: ", __LINE__); std::printf (__VA_ARGS__); std::printf ("\n"); } } while (0)

namespace
{
    //  Every component that belongs to the main panel, i.e. everything the
    //  rack overlay is supposed to cover. Found by walking the editor's own
    //  children rather than by listing them, so a control added later is
    //  covered by this test without anyone remembering to add it.
    void collectMainPanel (juce::Component& editor, juce::Component* overlay,
                           std::vector<juce::Component*>& into)
    {
        for (auto* c : editor.getChildren())
            if (c != overlay)
                into.push_back (c);
    }

    juce::TextButton* findRackButton (juce::Component& editor)
    {
        for (auto* c : editor.getChildren())
            if (auto* b = dynamic_cast<juce::TextButton*> (c))
                if (b->getButtonText().containsIgnoreCase ("BWFX"))
                    return b;
        return nullptr;
    }

    void shoot (juce::Component& c, const juce::File& out)
    {
        const auto img = c.createComponentSnapshot (c.getLocalBounds(), false, 2.0f);
        out.deleteFile();
        juce::FileOutputStream os (out);
        juce::PNGImageFormat png;
        png.writeImageToStream (img, os);
    }
}

int main (int argc, char** argv)
{
    const juce::ScopedJuceInitialiser_GUI gui;

    const juce::File dir = argc > 1 ? juce::File (juce::String (argv[1]))
                                    : juce::File::getCurrentWorkingDirectory();
    dir.createDirectory();

    LegionProcessor proc;
    proc.prepareToPlay (48000.0, 256);

    std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
    CHECK (ed != nullptr, "no editor");
    if (ed == nullptr) return 1;

    ed->setBounds (0, 0, ed->getWidth(), ed->getHeight());
    std::printf ("  editor %d x %d\n", ed->getWidth(), ed->getHeight());

    auto* rackButton = findRackButton (*ed);
    CHECK (rackButton != nullptr, "no BWFX button on the panel");
    if (rackButton == nullptr) return 1;

    //  ---- closed ---------------------------------------------------------
    //  With somebody singing, three voices on and the leveller working, so the
    //  picture shows the panel in use. The song goes through the real engine.
    {
        auto set = [&] (const juce::String& id, float v) { auto* p = proc.apvts.getParameter (id); p->setValueNotifyingHost (p->convertTo0to1 (v)); };
        set (legion_ids::voice (1, "on"), 1.0f); set (legion_ids::voice (2, "on"), 1.0f); set (legion_ids::levOn, 1.0f);
        const float tune[] = { 220.0f, 246.9f, 261.6f, 293.7f, 246.9f, 196.0f, 220.0f, 0.0f, 261.6f, 220.0f };
        auto* le = dynamic_cast<LegionEditor*> (ed.get());
        juce::AudioBuffer<float> b (2, 256); juce::MidiBuffer m;
        double ph = 0.0, y1 = 0.0, y2 = 0.0; int n = 0; double next = 0.0;
        while (n < (int) (8.0 * 48000))
        {
            for (int i = 0; i < 256; ++i, ++n)
            {
                const double t = n / 48000.0; const float note = tune[(int) (t / 0.8) % 10];
                const double hz = note * std::pow (2.0, 0.35 / 12.0 * std::sin (2.0 * 3.14159265 * 5.3 * t));
                ph += hz / 48000.0; if (ph >= 1.0) ph -= 1.0;
                const double x = note > 0.0f ? (1.0 - 2.0 * ph) * 0.05 : 0.0, r = 0.985;
                const double y = x + 2.0 * r * std::cos (2.0 * 3.14159265 * 700.0 / 48000.0) * y1 - r * r * y2; y2 = y1; y1 = y;
                b.setSample (0, i, (float) (0.12 * y)); b.setSample (1, i, (float) (0.12 * y));
            }
            proc.processBlock (b, m);
            if (n / 48000.0 > next) { next += 1.0 / 30.0; if (le != nullptr) le->refresh(); }
        }
        CHECK (proc.detectedF0() > 200.0f && proc.detectedF0() < 240.0f, "the panel hears %.0f Hz where 220 is sung", proc.detectedF0());
    }
    //  nothing may lie outside the panel, and no two controls on each other
    {
        std::vector<juce::Component*> c;
        for (auto* k : ed->getChildren()) if (k->isVisible() && k->getWidth() > 0 && dynamic_cast<juce::TooltipWindow*> (k) == nullptr) c.push_back (k);
        for (size_t i = 0; i < c.size(); ++i)
        {
            CHECK (ed->getLocalBounds().contains (c[i]->getBounds()), "a control lies outside the panel (%s)", c[i]->getBounds().toString().toRawUTF8());
            for (size_t j = i + 1; j < c.size(); ++j)
                CHECK (! c[i]->getBounds().intersects (c[j]->getBounds()), "two controls overlap: %s and %s", c[i]->getBounds().toString().toRawUTF8(), c[j]->getBounds().toString().toRawUTF8());
        }
        std::printf ("  %d controls, none outside or overlapping\n", (int) c.size());
        for (auto* k : c)
            if (auto* sl = dynamic_cast<juce::Slider*> (k)) CHECK (sl->getTooltip().isNotEmpty(), "a knob has no explanation");
    }
    shoot (*ed, dir.getChildFile ("panel-rack-closed.png"));

    //  ---- open -----------------------------------------------------------
    rackButton->setToggleState (true, juce::sendNotificationSync);

    //  the overlay is whatever the editor put on top; take the last visible
    //  child, which is what JUCE paints last
    juce::Component* overlay = nullptr;
    for (auto* c : ed->getChildren())
        if (c->isVisible() && c != rackButton && dynamic_cast<juce::TooltipWindow*> (c) == nullptr)
            overlay = c;

    CHECK (overlay != nullptr, "nothing became visible when BWFX was pressed");
    shoot (*ed, dir.getChildFile ("panel-rack-open.png"));

    //  ---- the regression gate -------------------------------------------
    //  With the rack open, the main panel must be COVERED. Two independent
    //  ways for that to be true, and either is fine: the controls are hidden,
    //  or an opaque child of the editor is painted over them.
    std::vector<juce::Component*> main;
    collectMainPanel (*ed, overlay, main);

    int stillShowing = 0;
    for (auto* c : main)
        if (c->isVisible() && c != rackButton)
            ++stillShowing;

    const bool covers = overlay != nullptr
                        && overlay->isOpaque()
                        && overlay->getBounds().contains (ed->getLocalBounds());

    std::printf ("  rack open: overlay %s, %d main-panel control(s) still visible\n",
                 covers ? "opaque and full-bleed" : "NOT covering", stillShowing);

    CHECK (covers || stillShowing == 0,
           "the rack does not cover the panel: %d main controls show through",
           stillShowing);

    //  the rack must also actually be on top of the paint order
    if (overlay != nullptr)
    {
        //  the tooltip window lies above everything, and should
        int last = ed->getNumChildComponents() - 1;
        while (last > 0 && dynamic_cast<juce::TooltipWindow*> (ed->getChildComponent (last)) != nullptr) --last;
        CHECK (ed->getIndexOfChildComponent (overlay) == last,
               "the rack is not the last child, so the panel paints over it");
    }

    //  ---- and it must go away again --------------------------------------
    rackButton->setToggleState (false, juce::sendNotificationSync);
    CHECK (overlay == nullptr || ! overlay->isVisible(),
           "the rack is still visible after closing");
    shoot (*ed, dir.getChildFile ("panel-rack-closed-again.png"));

    //  ---- the standalone's panel, with a take open --------------------------
    {
        LegionProcessor alone; alone.alone = true; alone.prepareToPlay (48000.0, 256);
        const auto wav = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Lead vocal.wav");
        {
            const int n = 48000 * 40; juce::AudioBuffer<float> b (1, n); double ph = 0.0;
            for (int i = 0; i < n; ++i)
            {
                const double t = i / 48000.0, line = std::fmod (t, 5.0), e = line < 4.1 ? std::sin (3.14159265 * line / 4.1) * (0.55 + 0.45 * std::abs (std::sin (2.3 * t))) : 0.0;
                ph += (196.0 + 24.0 * std::floor (std::fmod (t * 1.3, 4.0))) / 48000.0; if (ph >= 1.0) ph -= 1.0;
                b.setSample (0, i, (float) (0.4 * e * (1.0 - 2.0 * ph)));
            }
            wav.deleteFile(); std::unique_ptr<juce::OutputStream> s = std::make_unique<juce::FileOutputStream> (wav);
            auto w = juce::WavAudioFormat().createWriterFor (s, juce::AudioFormatWriterOptions().withSampleRate (48000.0).withNumChannels (1).withBitsPerSample (16));
            w->writeFromAudioSampleBuffer (b, 0, n);
        }
        std::unique_ptr<juce::AudioProcessorEditor> e2 (alone.createEditor());
        auto* le = dynamic_cast<LegionEditor*> (e2.get());
        auto set = [&] (const juce::String& id, float v) { auto* p = alone.apvts.getParameter (id); p->setValueNotifyingHost (p->convertTo0to1 (v)); };
        for (int v = 1; v < 4; ++v) set (legion_ids::voice (v, "on"), 1.0f);
        set (legion_ids::voice (1, "mute"), 1.0f); set (legion_ids::voice (2, "solo"), 1.0f); set (legion_ids::voice (3, "solo"), 1.0f);
        CHECK (e2->getHeight() > ed->getHeight(), "the standalone has no strip for a take");
        CHECK (le != nullptr && le->isInterestedInFileDrag ({ wav.getFullPathName() }), "a file cannot be dropped on the standalone");
        if (le != nullptr) le->filesDropped ({ wav.getFullPathName() }, 0, 0);
        CHECK (alone.take.loaded(), "a dropped take does not open");
        alone.take.play (true);
        juce::AudioBuffer<float> b (2, 256); juce::MidiBuffer m;
        for (int i = 0; i < 48000 * 12 / 256; ++i) { alone.processBlock (b, m); if (le != nullptr && i % 6 == 0) le->refresh(); }
        shoot (*e2, dir.getChildFile ("panel-standalone.png"));
        e2.reset(); wav.deleteFile();

        const auto ic = hull::icon (512); const auto f = dir.getChildFile ("icon.png"); f.deleteFile();
        juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (ic, os);
    }

    std::printf ("\n%d checks — %s\n", checks,
                 failures == 0 ? "ALL CLEAR" : "FAILURES");
    std::printf ("  wrote %s\n", dir.getFullPathName().toRawUTF8());
    return failures == 0 ? 0 : 1;
}
