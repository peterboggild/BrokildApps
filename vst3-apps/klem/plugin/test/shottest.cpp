// KLEM panel snapshot: the real editor to PNGs, and its layout measured: no control over another or outside the panel, no
// painted text cut.   klshot <out-dir>
#include <JuceHeader.h>
#include "../src/PluginProcessor.h"
#include "../src/PluginEditor.h"

static int failures = 0, checks = 0;
#define CHECK(cond, ...) do { ++checks; if (!(cond)) { ++failures; std::printf ("FAIL @%d: ", __LINE__); std::printf (__VA_ARGS__); std::printf ("\n"); } } while (0)

static void play (KlemProcessor& p, float gain, int blocks)
{
    juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer midi; juce::Random r (7);
    for (int k = 0; k < blocks; ++k) { for (int i = 0; i < 512; ++i) { const float x = gain * (r.nextFloat() * 2 - 1); b.setSample (0, i, x); b.setSample (1, i, x); } p.processBlock (b, midi); }
}
static void shoot (KlemProcessor& p, KlemEditor& e, float gain, const juce::File& out)
{
    for (int i = 0; i < 6; ++i) { play (p, gain, 12); e.tick(); }
    const auto img = e.createComponentSnapshot (e.getLocalBounds(), true, 1.5f);
    out.deleteFile(); juce::FileOutputStream s (out); juce::PNGImageFormat().writeImageToStream (img, s); std::printf ("  %s\n", out.getFileName().toRawUTF8());
}
int main (int argc, char** argv)
{
    std::setvbuf (stdout, nullptr, _IONBF, 0);
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File dir = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "."); dir.createDirectory();
    KlemProcessor p; p.setRateAndBufferSizeDetails (48000, 512); p.prepareToPlay (48000, 512);
    std::unique_ptr<KlemEditor> e (dynamic_cast<KlemEditor*> (p.createEditor()));
    shoot (p, *e, 0.0f, dir.getChildFile ("empty.png"));
    p.loadPreset (KlemProcessor::presets()[1]); shoot (p, *e, 0.2f, dir.getChildFile ("vocal.png"));
    p.loadPreset (KlemProcessor::presets()[6]); shoot (p, *e, 0.35f, dir.getChildFile ("british.png"));
    p.loadPreset (KlemProcessor::presets()[12]); shoot (p, *e, 0.2f, dir.getChildFile ("colour.png"));
    juce::Array<juce::Component*> v; for (auto* c : e->getChildren()) if (c->isVisible() && dynamic_cast<juce::TooltipWindow*> (c) == nullptr) v.add (c);
    for (int i = 0; i < v.size(); ++i)
    {
        CHECK (e->getLocalBounds().contains (v[i]->getBounds()) && ! v[i]->getBounds().isEmpty(), "outside the panel: %s", v[i]->getBounds().toString().toRawUTF8());
        for (int k = i + 1; k < v.size(); ++k) CHECK (v[i]->getBounds().getIntersection (v[k]->getBounds()).isEmpty(), "two controls over each other: %s / %s", v[i]->getBounds().toString().toRawUTF8(), v[k]->getBounds().toString().toRawUTF8());
        if (auto* b = dynamic_cast<juce::TextButton*> (v[i])) CHECK (juce::GlyphArrangement::getStringWidth (e->getLookAndFeel().getTextButtonFont (*b, b->getHeight()), b->getButtonText()) <= (float) b->getWidth() - 6.0f, "caption cut: %s", b->getButtonText().toRawUTF8());
    }
    CHECK (e->misfits.isEmpty(), "painted text cut: %s", e->misfits.joinIntoString (" | ").toRawUTF8());
    if (failures) std::printf ("%d of %d checks FAILED\n", failures, checks); else std::printf ("ALL CLEAR (%d checks)\n", checks);
    return failures ? 1 : 0;
}
