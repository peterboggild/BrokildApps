// MIXALOT: LOUD panel snapshot: the real editor to PNGs (empty, learned, both blocks off), and its layout measured: no
// control over another or outside the panel, no painted text cut.   mlshot <out-dir>
#include <JuceHeader.h>
#include "../src/PluginProcessor.h"
#include "../src/PluginEditor.h"

static int failures = 0, checks = 0;
#define CHECK(cond, ...) do { ++checks; if (!(cond)) { ++failures; std::printf ("FAIL @%d: ", __LINE__); std::printf (__VA_ARGS__); std::printf ("\n"); } } while (0)

static void play (LoudProcessor& p, bool pink, float gain, int blocks)
{
    juce::AudioBuffer<float> b (4, 512); juce::MidiBuffer midi; juce::Random r (7); float z = 0;
    for (int k = 0; k < blocks; ++k)
    {
        for (int i = 0; i < 512; ++i) { const float w = r.nextFloat() * 2 - 1; z += (pink ? 0.05f : 0.35f) * (w - z); const float x = gain * z * (pink ? 4.0f : 1.6f) * (0.6f + 0.4f * std::sin (0.0002f * (float) (k * 512 + i))); for (int c = 0; c < 4; ++c) b.setSample (c, i, c < 2 ? x : 0.7f * x); }
        p.processBlock (b, midi);
    }
}
static void shoot (LoudEditor& e, const juce::File& out)
{
    e.tick(); e.tick(); for (int i = 0; i < 6; ++i) e.tick();
    const auto img = e.createComponentSnapshot (e.getLocalBounds(), true, 1.5f);
    out.deleteFile(); juce::FileOutputStream s (out); juce::PNGImageFormat().writeImageToStream (img, s);
    std::printf ("  %s\n", out.getFileName().toRawUTF8());
}
int main (int argc, char** argv)
{
    std::setvbuf (stdout, nullptr, _IONBF, 0);
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File dir = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "."); dir.createDirectory();
    LoudProcessor p; p.setRateAndBufferSizeDetails (48000, 512); p.prepareToPlay (48000, 512);
    std::unique_ptr<LoudEditor> e (dynamic_cast<LoudEditor*> (p.createEditor()));
    shoot (*e, dir.getChildFile ("empty.png"));
    p.startLearning (LoudProcessor::SRC); play (p, true, 0.35f, 500); std::printf ("  %s\n", p.stopLearning (LoudProcessor::SRC).toRawUTF8());
    p.startLearning (LoudProcessor::REF); play (p, false, 0.6f, 500); std::printf ("  %s\n", p.stopLearning (LoudProcessor::REF).toRawUTF8());
    CHECK (p.learned (LoudProcessor::REF).valid() && p.learned (LoudProcessor::SRC).valid(), "both learned");
    p.setParam ("gain", 9.0f); p.setParam ("amount", 0.8f);
    juce::Thread::sleep (200); play (p, true, 0.6f, 400);
    shoot (*e, dir.getChildFile ("learned.png"));
    p.setParam ("eqon", 0); p.setParam ("maxon", 0); p.startLearning (LoudProcessor::SRC); play (p, true, 0.3f, 100);
    shoot (*e, dir.getChildFile ("off.png"));
    //  the layout
    juce::Array<juce::Component*> v; for (auto* c : e->getChildren()) if (c->isVisible() && dynamic_cast<juce::TooltipWindow*> (c) == nullptr) v.add (c);
    for (int i = 0; i < v.size(); ++i)
    {
        CHECK (e->getLocalBounds().contains (v[i]->getBounds()) && ! v[i]->getBounds().isEmpty(), "outside the panel: %s", v[i]->getBounds().toString().toRawUTF8());
        for (int k = i + 1; k < v.size(); ++k) { const auto x = v[i]->getBounds().getIntersection (v[k]->getBounds()); CHECK (x.isEmpty(), "two controls over each other: %s / %s", v[i]->getBounds().toString().toRawUTF8(), v[k]->getBounds().toString().toRawUTF8()); }
        if (auto* b = dynamic_cast<juce::TextButton*> (v[i])) CHECK (juce::GlyphArrangement::getStringWidth (e->getLookAndFeel().getTextButtonFont (*b, b->getHeight()), b->getButtonText()) <= (float) b->getWidth() - 6.0f, "caption cut: %s", b->getButtonText().toRawUTF8());
    }
    CHECK (e->misfits.isEmpty(), "painted text cut: %s", e->misfits.joinIntoString (" | ").toRawUTF8());
    if (failures) std::printf ("%d of %d checks FAILED\n", failures, checks); else std::printf ("ALL CLEAR (%d checks)\n", checks);
    return failures ? 1 : 0;
}
