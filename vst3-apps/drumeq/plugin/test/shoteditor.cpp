// DRUMEQ panel snapshot. Renders the REAL editor to PNGs for several drums and
// measures what a picture alone would only suggest: every control is on the
// panel, none overlaps another, no label or value is cut off, the knobs are big
// enough to use, and the EQ display drew a curve and a spectrum.
//
//   deshot <out-dir>

#include <JuceHeader.h>

#include "../src/PluginProcessor.h"
#include "../src/PluginEditor.h"
#include "MachineArt.h"
#include "../../../shared/MixalotNames.h"
#include "../../../shared/MixalotTitle.h"

#if DE_FAMILY == 1
//  the guitar build: the drum harness's roles, played by the guitar sounds
namespace de
{
    constexpr int S_KICK_IN = G_GAIN, S_SNARE_TOP = G_CRUNCH, S_TOM3 = G_FUZZ, S_HAT = G_CLEAN, S_OH = G_ACOUSTIC,
                  S_ROOM = G_BASS_CLEAN;
}
#endif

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
    //  a private kit: never load a kit onto a DAW's drum tracks
    drumkit::blockName() = L"Local\\BrokildDrumEQKitTestShot" + std::to_wstring (GetCurrentProcessId());
    mixlink::blockName() = L"Local\\BrokildMixalotTestShot" + std::to_wstring (GetCurrentProcessId());
    const juce::ScopedJuceInitialiser_GUI gui;
    const juce::File dir = argc > 1 ? juce::File (juce::String (argv[1])) : juce::File::getCurrentWorkingDirectory();
    dir.createDirectory();

    DrumEQProcessor proc;
    proc.setPlayConfigDetails (1, 1, 48000.0, 256);
    proc.prepareToPlay (48000.0, 256);
    proc.setLinked (false);

    //  something on the input, so the spectrum has a drum to show
    {
        juce::AudioBuffer<float> b (1, 256);
        juce::MidiBuffer m;
        juce::Random r (5);
        for (int k = 0; k < 64; ++k)
        {
            for (int i = 0; i < 256; ++i)
            {
                const int n = k * 256 + i;
                const double t = n / 48000.0;
                b.setSample (0, i, (float) (0.4 * std::exp (-std::fmod (t, 0.25) / 0.08) * std::sin (2.0 * 3.14159 * 60.0 * t)
                                         + 0.05 * (r.nextFloat() - 0.5f)));
            }
            proc.processBlock (b, m);
        }
    }

    std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
    auto* de = dynamic_cast<DrumEQEditor*> (ed.get());
    CHECK (de != nullptr, "no editor");
    if (de == nullptr) return 1;
    std::printf ("  editor %d x %d, %d knobs\n", ed->getWidth(), ed->getHeight(), de->numKnobs());
    //  every continuous parameter but SOURCE has a knob
    int continuous = 0;
    for (int i = 0; i < de::kNumParams; ++i) if (de::specs()[i].kind == de::K_FLOAT) ++continuous;
    CHECK (de->numKnobs() == continuous, "%d knobs for %d continuous parameters", de->numKnobs(), continuous);

    // ---- geometry: on the panel, no overlaps, nothing cut off -------------------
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
            if (tw > (float) l->getWidth() - 2.0f) { ++cut; std::printf ("  label cut: '%s' (%.0f in %d)\n", l->getText().toRawUTF8(), tw, l->getWidth()); }
        }
        if (auto* tb = dynamic_cast<juce::TextButton*> (a))
        {
            //  the caption, in the face the look draws it in, must fit the button
            const float tw = juce::GlyphArrangement::getStringWidth (machineart::mono (juce::jmin ((float) tb->getHeight() * 0.55f, 12.5f)),
                                                                     tb->getButtonText());
            if (tw > (float) tb->getWidth() - 6.0f) { ++cut; std::printf ("  button cut: '%s' (%.0f in %d)\n", tb->getButtonText().toRawUTF8(), tw, tb->getWidth()); }
        }
        if (auto* s = dynamic_cast<juce::Slider*> (a))
        {
            juce::String widest;
            for (double v : { s->getMinimum(), s->getMaximum(), (s->getMinimum() + s->getMaximum()) * 0.5 })
            {
                const auto t = s->getTextFromValue (v);
                if (t.length() > widest.length()) widest = t;
            }
            const float tw = juce::GlyphArrangement::getStringWidth (juce::Font (juce::FontOptions (13.0f)), widest);
            if (tw > (float) juce::jmin (s->getTextBoxWidth(), s->getWidth()) - 2.0f)
            { ++cut; std::printf ("  value cut: %s in %d\n", widest.toRawUTF8(), s->getTextBoxWidth()); }
            if (s->getHeight() < 90) { ++cut; std::printf ("  knob too small: %d px\n", s->getHeight()); }
        }
    }
    std::printf ("  %d components: %d outside, %d overlapping, %d cut off or too small\n", (int) kids.size(), outside, overlaps, cut);
    CHECK (outside == 0 && overlaps == 0 && cut == 0, "the panel layout is broken");

    // ---- one picture per drum, each with a curve on it ------------------------------
    const int shots[][2] = { { de::S_KICK_IN, 2 }, { de::S_SNARE_TOP, 2 }, { de::S_TOM3, 1 }, { de::S_HAT, 2 }, { de::S_OH, 1 }, { de::S_ROOM, 1 } };
   #if DE_FAMILY == 1
    const char* names[] = { "gain", "crunch", "fuzz", "clean", "acoustic", "bass-clean" };
   #else
    const char* names[] = { "kick-in", "snare-top", "tom3", "hihat", "overheads", "room" };
   #endif
    for (int i = 0; i < 6; ++i)
    {
        proc.selectSource (shots[i][0]);
        proc.loadFactoryPreset (shots[i][1]);
        de->refreshNow();
        shoot (*ed, dir.getChildFile (juce::String ("panel-") + names[i] + ".png"));
        CHECK (de->eqCurvePixels() > 400, "%s: the curve has %d points", names[i], de->eqCurvePixels());
    }

    //  the display shows the curve: bright ink pixels in the EQ area, and the lit spectrum
    proc.selectSource (de::S_KICK_IN);
    proc.loadFactoryPreset (2);
    de->refreshNow();
    const auto img = ed->createComponentSnapshot ({ 16, 100, 990, 286 }, false, 1.0f);
    //  the curve is near-white ink; the lit spectrum is amber-brown in the
    //  lower part of the plot (measured against the same panel with no sound)
    auto count = [] (const juce::Image& im, int& ink, int& amber)
    {
        ink = amber = 0;
        for (int y = 0; y < im.getHeight(); ++y)
            for (int x = 0; x < im.getWidth(); ++x)
            {
                const auto c = im.getPixelAt (x, y);
                if (c.getRed() > 220 && c.getGreen() > 210 && c.getBlue() > 190) ++ink;
                if (y > im.getHeight() / 2 && c.getRed() - c.getBlue() > 35 && c.getRed() > 55) ++amber;
            }
    };
    int ink = 0, amber = 0;
    count (img, ink, amber);
    std::printf ("  the EQ display: %d curve pixels, %d spectrum pixels\n", ink, amber);
    CHECK (ink > 1000, "the curve was not drawn");
    CHECK (amber > 10000, "the spectrum was not drawn");

    shoot (*ed, dir.getChildFile ("panel-2x.png"), 2.0f);

    // ---- the title at the top left fits its space, short of the source row ----------------
    {
       #if MIXALOT_BRAND
        const auto& t = de->titleDrawn();
        std::printf ("  title '%s': prefix %.0f px at %.0f pt + word %.0f px at %.0f pt = %.0f of %d px\n", MX_DRUM_TITLE,
                     t.prefixW, t.smallSize, t.wordW, t.bigSize, t.total(), DrumEQEditor::kTitleW);
        CHECK (t.total() > 0.0f && t.total() <= (float) DrumEQEditor::kTitleW, "the title is %.0f px for %d", t.total(), DrumEQEditor::kTitleW);
        CHECK (t.bigSize >= 24.0f, "the title word shrank to %.0f pt", t.bigSize);
       #else
        //  the first-name title, as drawn since the start: in its 170 px box
        const float tw = juce::GlyphArrangement::getStringWidth (machineart::stencil (32.0f), MX_DRUM_TITLE);
        std::printf ("  title '%s': %.0f px of 170\n", MX_DRUM_TITLE, tw);
        CHECK (tw <= 170.0f, "the title is %.0f px for 170", tw);
       #endif
        CHECK (18 + DrumEQEditor::kTitleW + 8 <= de->sourceButton (0).getX(), "the title space runs into the source row (x %d)",
               de->sourceButton (0).getX());
    }

    // ---- MASTER: a second track on the snare, this panel made master, editing the snare --
    {
        DrumEQProcessor snare;
        snare.setPlayConfigDetails (1, 1, 48000.0, 256);
        snare.prepareToPlay (48000.0, 256);
        snare.selectSource (de::S_SNARE_TOP);
        snare.setLinked (true);      // (the guitar build: SHARE is off by default; the master edits SHARE tracks)
        {
            juce::AudioBuffer<float> b (1, 256);
            juce::MidiBuffer m;
            juce::Random r (9);
            for (int k = 0; k < 64; ++k)
            {
                for (int i = 0; i < 256; ++i)
                {
                    const double t = (k * 256 + i) / 48000.0;
                    b.setSample (0, i, (float) (0.4 * std::exp (-std::fmod (t, 0.3) / 0.06) * std::sin (2.0 * 3.14159 * 196.0 * t)
                                             + 0.04 * (r.nextFloat() - 0.5f)));
                }
                snare.processBlock (b, m);
            }
        }
        proc.selectSource (de::S_KICK_IN);
        proc.setLinked (true);
        proc.kitTick(); snare.kitTick();
        de->refreshNow();
        de->clickMaster();
        de->clickSource (de::S_SNARE_TOP);
        proc.kitTick(); snare.kitTick(); proc.kitTick();
        de->refreshNow();
        CHECK (de->showsMaster() && proc.editingRemote(), "the panel is not a master editing the snare");
        shoot (*ed, dir.getChildFile ("panel-master.png"));

        //  blue, the snare's own bands on the knobs, and the snare's sound on the display
        const auto im = ed->createComponentSnapshot (ed->getLocalBounds(), false, 1.0f);
        const auto edge = im.getPixelAt (1, 300);
        CHECK (edge.getBlue() > 200 && edge.getRed() < 120, "the master frame is not blue (%d %d %d)", edge.getRed(), edge.getGreen(), edge.getBlue());
        int ink2 = 0, amber2 = 0;
        count (ed->createComponentSnapshot ({ 16, 100, 990, 286 }, false, 1.0f), ink2, amber2);
        std::printf ("  MASTER editing the snare: frame %d/%d/%d, curve %d pixels, the snare track's spectrum %d pixels\n",
                     edge.getRed(), edge.getGreen(), edge.getBlue(), ink2, amber2);
        CHECK (ink2 > 1000 && amber2 > 5000, "the master's display does not show the snare track");

        //  the layout in master mode: nothing overlapping, nothing cut
        int cutM = 0;
        for (auto* k : ed->getChildren())
            if (auto* l = dynamic_cast<juce::Label*> (k))
            {
                const float tw = juce::GlyphArrangement::getStringWidth (l->getFont(), l->getText());
                if (l->isVisible() && tw > (float) l->getWidth() - 2.0f) { ++cutM; std::printf ("  label cut: '%s' (%.0f in %d)\n", l->getText().toRawUTF8(), tw, l->getWidth()); }
            }
        CHECK (cutM == 0, "a label is cut off in master mode");

        //  LISTEN ALL's table on the display: Peter's session (four ROOM mics, the kick rooms recorded apart)
        {
            using R = DrumEQProcessor::AllRow;
            std::vector<R> rows;
            auto row = [&] (int s, const char* t, int st, float hz, float din, float g, int hits, bool own = false)
            { R r; r.src = s; r.track = t; r.state = st; r.hz = hz; r.inDelta = din; r.gthr = g; r.hits = hits; r.own = own; rows.push_back (r); };
           #if DE_FAMILY == 1
            row (de::G_GAIN, "Rhythm L", 2, 0, 9.1f, -44, 16, true);
            row (de::G_GAIN, "Rhythm R", 2, 0, 11.4f, -45, 16);
            row (de::G_GAIN, "Rhythm L dbl (long name)", 2, 0, 7.9f, -43, 16);
            row (de::G_CRUNCH, "Crunch", 3, 0, 0, 0, 0);
            row (de::G_CLEAN, "Clean arp", 2, 0, 14.2f, -52, 22);
            row (de::G_FUZZ, "Fuzz lead", 4, 0, 0, 0, 0);
            row (de::G_ACOUSTIC, "Acoustic", 2, 0, 18.6f, -55, 31);
            row (de::G_BASS_DRIVE, "Bass DI", 2, 0, 6.3f, -50, 24);
            row (de::G_BASS_DIST, "Bass amp", 2, 0, 2.1f, -47, 24);
           #else
            row (de::S_KICK_IN, "Kick In", 2, 52.4f, 6.1f, -31, 24, true);
            row (de::S_KICK_OUT, "Kick Out", 2, 51.9f, 9.8f, -34, 24);
            row (de::S_SNARE_TOP, "Snare Top (long name here)", 2, 196.2f, 14.2f, -29, 31);
            row (de::S_SNARE_BOT, "Snare Bottom", 3, 0, 0, 0, 0);
            row (de::S_TOM1, "Tom 1", 2, 147.1f, 18.4f, -38, 4);
            row (de::S_TOM2, "Tom 2", 4, 0, 0, 0, 0);
            row (de::S_TOM3, "Floor Tom", 2, 82.2f, 16.9f, -36, 6);
            row (de::S_HAT, "Hi-hat", 5, 0, 0, 0, 0);
            row (de::S_RIDE, "Ride", 2, 0, 11.5f, -40, 12);
            row (de::S_ROOM, "Kick Room L", 2, 0, 22.6f, -31, 24);
            row (de::S_ROOM, "Kick Room R", 2, 0, 14.7f, -31, 24);
            row (de::S_ROOM, "Room L", 2, 0, 8.7f, -30, 30);
            row (de::S_ROOM, "Room R", 2, 0, -0.9f, -30, 30);
            row (de::S_OH, "OH L", 2, 0, 3.2f, -42, 41);
            row (de::S_OH, "OH R", 2, 0, 2.8f, -42, 41);
           #endif
            proc.setListenAllForTests (rows, {});
            de->refreshNow();
            CHECK (de->showsAllReport(), "LISTEN ALL's table is not shown");
            shoot (*ed, dir.getChildFile ("panel-listen-all.png"));
            std::printf ("  LISTEN ALL's table, 15 tracks: %d texts cut\n", de->allReportCut());
            CHECK (de->allReportCut() == 0, "%d texts in LISTEN ALL's table are cut", de->allReportCut());
        }

        de->clickSource (de::S_KICK_IN);      // HOME
        de->refreshNow();
        CHECK (! proc.editingRemote(), "HOME did not return");
        de->clickMaster();
        de->refreshNow();
        CHECK (! de->showsMaster(), "the master look stayed on");
        snare.setStateInformation (nullptr, 0);
    }
    std::printf ("\n%d checks - %s\n  wrote %s\n", checks, failures == 0 ? "ALL CLEAR" : "FAILURES",
                 dir.getFullPathName().toRawUTF8());
    return failures == 0 ? 0 : 1;
}
