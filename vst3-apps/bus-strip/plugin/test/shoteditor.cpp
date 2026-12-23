// BUS STRIP panel snapshot. Renders the REAL editor to PNGs in several states
// and measures what a picture alone would only suggest: every parameter has a
// control on the panel, no control overlaps another or leaves the panel, no
// label, caption, value or painted text is cut off, the knobs are big enough to
// use, the EQ display drew a curve and a spectrum, a block that is off is
// drawn dimmed, the BUS row offers only the buses that are built, each built
// bus shows its own bands, presets and blocks, and LISTEN's
// report reaches the status line.
//
//   bsshot <out-dir>

#include <JuceHeader.h>

#include "../src/PluginProcessor.h"
#include "../src/PluginEditor.h"
#include "MachineArt.h"
#include "../../../shared/MixalotNames.h"
#include "../../../shared/MixalotTitle.h"

#include <map>
#include <set>

static int failures = 0, checks = 0;
#define CHECK(cond, ...) do { ++checks; if (!(cond)) { ++failures; \
    std::printf ("FAIL @%d: ", __LINE__); std::printf (__VA_ARGS__); std::printf ("\n"); } } while (0)

namespace
{
    constexpr double kFs = 48000.0, PI = 3.14159265358979323846;
    constexpr int kBlock = 256;

    void shoot (juce::Component& c, const juce::File& out, float scale = 1.0f)
    {
        BusStripEditor::resetPaintedTextMisfits();
        const auto img = c.createComponentSnapshot (c.getLocalBounds(), false, scale);
        out.deleteFile();
        juce::FileOutputStream os (out);
        juce::PNGImageFormat().writeImageToStream (img, os);
    }

    //  a stereo rock loop at 120 BPM: kick, snare, hats (the host harness's)
    juce::AudioBuffer<float> drums (double seconds, float gain)
    {
        const int n = (int) (seconds * kFs) / kBlock * kBlock;
        juce::AudioBuffer<float> b (2, n);
        b.clear();
        juce::Random r (99);
        const double beat = 0.5;
        for (int k = 0; k < (int) (seconds / beat); ++k)
        {
            const int t0 = (int) (k * beat * kFs);
            double ph = 0.0;
            for (int i = 0; i < (int) (0.45 * kFs) && t0 + i < n; ++i)
            {
                const double t = i / kFs;
                double v;
                if (k % 2 == 0) { ph += 2 * PI * (50.0 + 100.0 * std::exp (-t / 0.03)) / kFs; v = 0.55 * std::exp (-t / 0.18) * std::sin (ph); }
                else            { ph += 2 * PI * 190.0 / kFs; v = 0.3 * std::exp (-t / 0.06) * std::sin (ph) + 0.28 * std::exp (-t / 0.09) * (r.nextFloat() * 2 - 1); }
                const double hat = 0.08 * std::exp (-std::fmod (t, 0.25) / 0.02) * (r.nextFloat() * 2 - 1);
                b.addSample (0, t0 + i, (float) ((v + 0.6 * hat) * gain));
                b.addSample (1, t0 + i, (float) ((v + 1.3 * hat) * gain));
            }
        }
        return b;
    }

    void run (BusStripProcessor& p, const juce::AudioBuffer<float>& in)
    {
        juce::AudioBuffer<float> blk (in.getNumChannels(), kBlock);
        juce::MidiBuffer midi;
        for (int o = 0; o + kBlock <= in.getNumSamples(); o += kBlock)
        {
            for (int c = 0; c < in.getNumChannels(); ++c) blk.copyFrom (c, 0, in, c, o, kBlock);
            p.processBlock (blk, midi);
        }
    }

    void setP (BusStripProcessor& p, const char* id, float v)
    {
        if (auto* prm = p.apvts.getParameter (id)) prm->setValueNotifyingHost (prm->convertTo0to1 (v));
    }

    //  a switch's face, as drawn: the saturation of its mean colour (lit = the
    //  block's colour; unlit steel is grey)
    float faceSaturation (const juce::Image& im, juce::Rectangle<int> r)
    {
        r = r.reduced (4, 4);
        double R = 0, G = 0, B = 0; int n = 0;
        for (int y = r.getY(); y < r.getBottom(); ++y)
            for (int x = r.getX(); x < r.getRight(); ++x)
            {
                const auto c = im.getPixelAt (x, y);
                R += c.getRed(); G += c.getGreen(); B += c.getBlue(); ++n;
            }
        if (n == 0) return 0.0f;
        return juce::Colour ((juce::uint8) (R / n), (juce::uint8) (G / n), (juce::uint8) (B / n)).getSaturation();
    }

    double luminance (const juce::Image& im, juce::Rectangle<int> r)
    {
        double s = 0; int n = 0;
        for (int y = r.getY(); y < r.getBottom(); ++y)
            for (int x = r.getX(); x < r.getRight(); ++x)
            {
                const auto c = im.getPixelAt (x, y);
                s += 0.2126 * c.getRed() + 0.7152 * c.getGreen() + 0.0722 * c.getBlue();
                ++n;
            }
        return n > 0 ? s / n : 0.0;
    }

    //  the whole layout: on the panel, no overlaps, nothing cut, knobs big enough
    int layoutFaults (juce::Component& ed, const char* state)
    {
        std::vector<juce::Component*> kids;
        for (auto* k : ed.getChildren()) kids.push_back (k);
        const auto bounds = ed.getLocalBounds();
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
                const float tw = juce::GlyphArrangement::getStringWidth (tb->getLookAndFeel().getTextButtonFont (*tb, tb->getHeight()),
                                                                         tb->getButtonText());
                if (tw > (float) tb->getWidth() - 6.0f) { ++cut; std::printf ("  button cut: '%s' (%.0f in %d)\n", tb->getButtonText().toRawUTF8(), tw, tb->getWidth()); }
            }
            if (auto* cb = dynamic_cast<juce::ComboBox*> (a))
            {
                //  every item it can show must fit its text area (box width - 32)
                for (int k = 0; k < cb->getNumItems(); ++k)
                {
                    const float tw = juce::GlyphArrangement::getStringWidth (machineart::mono (14.0f), cb->getItemText (k));
                    if (tw > (float) cb->getWidth() - 32.0f) { ++cut; std::printf ("  menu item cut: '%s'\n", cb->getItemText (k).toRawUTF8()); }
                }
            }
            if (auto* s = dynamic_cast<juce::Slider*> (a))
            {
                juce::String widest;
                float wmax = 0.0f;
                for (double v : { s->getMinimum(), s->getMaximum(), (s->getMinimum() + s->getMaximum()) * 0.5, s->getValue() })
                {
                    const auto t = s->getTextFromValue (v);
                    const float tw = juce::GlyphArrangement::getStringWidth (machineart::mono (12.0f), t);
                    if (tw > wmax) { wmax = tw; widest = t; }
                }
                if (wmax > (float) juce::jmin (s->getTextBoxWidth(), s->getWidth()) - 2.0f)
                { ++cut; std::printf ("  value cut: %s in %d\n", widest.toRawUTF8(), s->getTextBoxWidth()); }
                if (s->isRotary() && s->getHeight() < 90) { ++cut; std::printf ("  knob too small: %d px\n", s->getHeight()); }
                if (! s->isRotary() && (s->getHeight() < 16 || s->getWidth() - s->getTextBoxWidth() < 90))
                { ++cut; std::printf ("  slim control too small: %d x %d\n", s->getWidth(), s->getHeight()); }
            }
        }
        const int painted = BusStripEditor::paintedTextMisfits();
        for (const auto& s : BusStripEditor::paintedTextMisfitList()) std::printf ("  painted text cut: '%s'\n", s.toRawUTF8());
        if (painted > 0) std::printf ("  %d painted texts do not fit their box\n", painted);
        std::printf ("  [%s] %d components: %d outside, %d overlapping, %d cut off or too small, %d painted misfits\n",
                     state, (int) kids.size(), outside, overlaps, cut, painted);
        return outside + overlaps + cut + painted;
    }
}

int main (int argc, char** argv)
{
    std::setvbuf (stdout, nullptr, _IONBF, 0);
    //  a private link: never appear as buses in a DAW's session
    mixlink::blockName() = L"Local\\BrokildMixalotTestShot" + std::to_wstring (GetCurrentProcessId());
    const juce::ScopedJuceInitialiser_GUI gui;
    const juce::File dir = argc > 1 ? juce::File (juce::String (argv[1])) : juce::File::getCurrentWorkingDirectory();
    dir.createDirectory();
    std::printf ("BUS STRIP panel snapshot (build %s)\n\n", BS_BUILD_ID);

    BusStripProcessor proc;
    {
        juce::AudioProcessor::BusesLayout l;
        l.inputBuses.add (juce::AudioChannelSet::stereo()); l.outputBuses.add (juce::AudioChannelSet::stereo());
        proc.setBusesLayout (l);
        proc.setPlayConfigDetails (2, 2, kFs, kBlock);
        proc.prepareToPlay (kFs, kBlock);
    }
    //  it ends inside a hit, so the spectrum and the meters have something to show
    //  (drums() writes whole beats only: cut a longer loop 120 ms into its sixth beat)
    juce::AudioBuffer<float> loop (2, (int) (2.62 * kFs) / kBlock * kBlock);
    {
        const auto full = drums (3.0, 0.5f);
        for (int c = 0; c < 2; ++c) loop.copyFrom (c, 0, full, c, 0, loop.getNumSamples());
    }
    run (proc, loop);
    CHECK (proc.getEngine().meterIn() > 0.01f, "the loop ends in silence (in %.4f)", proc.getEngine().meterIn());

    std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
    auto* be = dynamic_cast<BusStripEditor*> (ed.get());
    CHECK (be != nullptr, "no editor");
    if (be == nullptr) return 1;
    be->refreshNow();
    std::printf ("  editor %d x %d, %d knobs\n", ed->getWidth(), ed->getHeight(), be->numKnobs());
    CHECK (ed->getWidth() >= 1100 && ed->getWidth() <= 1400 && ed->getHeight() >= 700 && ed->getHeight() <= 860,
           "editor %d x %d is outside the family's size class", ed->getWidth(), ed->getHeight());

    // ---- every parameter has a control, visible on the panel of SOME bus ---------------
    //  (the de-esser's are on VOCAL's panel, the shaper's and saturation's on the others)
    {
        int continuous = 0, missing = 0;
        std::set<juce::String> seen;
        for (int b = 0; b < bs::kNumBuses; ++b)
        {
            be->busButton (b).onClick();
            be->refreshNow();
            for (int i = 0; i < bs::kNumParams; ++i)
            {
                const auto& s = bs::specs()[i];
                auto* c = be->controlFor (s.id);
                if (c != nullptr && c->isVisible() && c->getParentComponent() == ed.get() && ed->getLocalBounds().contains (c->getBounds()))
                    seen.insert (s.id);
            }
        }
        be->busButton (bs::B_DRUMS).onClick();
        be->refreshNow();
        for (int i = 0; i < bs::kNumParams; ++i)
        {
            const auto& s = bs::specs()[i];
            if (s.kind == bs::K_FLOAT) ++continuous;
            if (seen.count (s.id) == 0) { ++missing; std::printf ("  no control on any bus's panel for '%s'\n", s.id); }
        }
        CHECK (bs::kNumParams == 46, "the table has %d parameters (this harness was written for 46)", bs::kNumParams);
        CHECK (missing == 0, "%d of %d parameters have no control", missing, bs::kNumParams);
        CHECK (be->numKnobs() == continuous, "%d knobs for %d continuous parameters", be->numKnobs(), continuous);
        std::printf ("  %d parameters, every one with a control on some bus (%d knobs)\n", bs::kNumParams, be->numKnobs());
    }

    // ---- the default panel ----------------------------------------------------------------
    shoot (*ed, dir.getChildFile ("panel.png"));
    CHECK (layoutFaults (*ed, "default") == 0, "the default panel layout is broken");
    {
        //  the title at the top left: painted, fitting its space, short of the BUS row's label
        const auto painted = BusStripEditor::paintedTexts();
       #if MIXALOT_BRAND
        const auto t = mixalot::titleLayout (MX_TITLE_PREFIX, MX_BUS_TITLE_WORD, (float) BusStripEditor::kTitleW);
        std::printf ("  title '%s': prefix %.0f px at %.0f pt + word %.0f px at %.0f pt = %.0f of %d px\n", MX_BUS_TITLE,
                     t.prefixW, t.smallSize, t.wordW, t.bigSize, t.total(), BusStripEditor::kTitleW);
        CHECK (painted.contains (MX_TITLE_PREFIX) && painted.contains (MX_BUS_TITLE_WORD) && ! painted.contains ("BUS STRIP"),
               "the Mixalot title is not what is painted");
        CHECK (t.total() <= (float) BusStripEditor::kTitleW && t.bigSize >= 24.0f, "the title is %.0f px at %.0f pt", t.total(), t.bigSize);
       #else
        CHECK (painted.contains ("BUS STRIP"), "the first-name title is not painted");
       #endif
        CHECK (18 + BusStripEditor::kTitleW + 8 <= be->busButton (0).getX() - 40,
               "the title space runs into the BUS row's label");
    }
    CHECK (be->eqCurvePixels() > 400, "the curve has %d points", be->eqCurvePixels());

    //  the BUS row: DRUMS lit, all five selectable
    {
        int disabled = 0;
        for (int b = 0; b < bs::kNumBuses; ++b)
        {
            auto& btn = be->busButton (b);
            if (! btn.isEnabled()) ++disabled;
            CHECK (btn.isVisible(), "bus button %d is hidden", b);
            CHECK (btn.isEnabled() == bs::bus (b).ready, "bus %s: enabled %d, ready %d", bs::bus (b).name, (int) btn.isEnabled(), (int) bs::bus (b).ready);
            CHECK (btn.getTooltip().isNotEmpty() && ! btn.getTooltip().contains ("waits"), "bus %s tooltip: '%s'", bs::bus (b).name,
                   btn.getTooltip().toRawUTF8());
        }
        CHECK (disabled == 0, "%d disabled buses (want none)", disabled);
        CHECK (be->busButton (0).getToggleState(), "DRUMS is not lit");
        std::printf ("  BUS row: DRUMS lit, all %d buses selectable\n", bs::kNumBuses);
    }

    //  EQ AMOUNT: it scales the drawn curve exactly as the engine scales the bands
    {
        auto* amt = dynamic_cast<juce::Slider*> (be->controlFor ("eqamt"));
        CHECK (amt != nullptr && amt->isVisible() && amt->getTextFromValue (1.5) == "150 %", "no readable AMOUNT control ('%s')",
               amt ? amt->getTextFromValue (1.5).toRawUTF8() : "");
        auto curve = [&]
        {
            run (proc, loop);
            be->refreshNow();
            shoot (*ed, dir.getChildFile ("scratch.png"));
            return be->eqCurveDb();
        };
        const auto atFull = curve();
        setP (proc, "eqamt", 0.0f);
        const auto atZero = curve();
        const auto saved = proc.currentParams();
        setP (proc, "eqamt", 1.0f);
        for (const char* id : { "b1g", "b2g", "b3g", "b4g" }) setP (proc, id, 0.0f);
        const auto flat = curve();
        double dZero = 0, dFull = 0;
        for (size_t i = 0; i < flat.size() && i < atZero.size() && i < atFull.size(); ++i)
        {
            dZero = std::max (dZero, std::abs (atZero[i] - flat[i]));
            dFull = std::max (dFull, std::abs (atFull[i] - flat[i]));
        }
        std::printf ("  EQ AMOUNT: curve at 0 %% differs from all gains at 0 by %.4f dB; at 100 %% by %.2f dB\n", dZero, dFull);
        CHECK (! flat.empty() && flat.size() == atZero.size() && flat.size() == atFull.size(), "curve sizes differ");
        CHECK (dZero < 1e-6, "AMOUNT 0 %% does not draw the flat EQ (%.4f dB off)", dZero);
        CHECK (dFull > 1.0, "AMOUNT 100 %% draws no EQ (%.4f dB)", dFull);
        for (const char* id : { "b1g", "b2g", "b3g", "b4g" }) setP (proc, id, bs::getById (saved, id));
        be->refreshNow();
        dir.getChildFile ("scratch.png").deleteFile();
    }

    //  every control has a tooltip
    {
        int none = 0;
        for (auto* k : ed->getChildren())
            if (auto* tc = dynamic_cast<juce::SettableTooltipClient*> (k))
                if (k->isVisible() && (dynamic_cast<juce::Button*> (k) || dynamic_cast<juce::Slider*> (k) || dynamic_cast<juce::ComboBox*> (k))
                    && tc->getTooltip().isEmpty())
                { ++none; std::printf ("  no tooltip: %s %s\n", typeid (*k).name(), k->getBounds().toString().toRawUTF8()); }
        CHECK (none == 0, "%d controls without a tooltip", none);
    }

    //  the EQ display: the curve (near-white ink) and the lit spectrum (amber) were drawn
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
    {
        int ink = 0, amber = 0;
        count (ed->createComponentSnapshot ({ 16, 100, 990, 280 }, false, 1.0f), ink, amber);
        std::printf ("  the EQ display: %d curve pixels, %d spectrum pixels\n", ink, amber);
        CHECK (ink > 1000, "the curve was not drawn");
        CHECK (amber > 5000, "the spectrum was not drawn");
    }

    // ---- a block that is off is drawn dimmed: the compressor on vs off -------------------
    {
        const auto rc = be->sectionRect ("COMPRESSOR");
        CHECK (! rc.isEmpty(), "no COMPRESSOR section");
        setP (proc, "comp", 1.0f); be->refreshNow();
        const double on = luminance (ed->createComponentSnapshot (ed->getLocalBounds(), false, 1.0f), rc);
        setP (proc, "comp", 0.0f); be->refreshNow();
        const double off = luminance (ed->createComponentSnapshot (ed->getLocalBounds(), false, 1.0f), rc);
        std::printf ("  COMPRESSOR section brightness: on %.1f, off %.1f\n", on, off);
        CHECK (off < 0.8 * on, "the compressor section is not dimmed when off (%.1f vs %.1f)", off, on);
        auto* thr = dynamic_cast<juce::Slider*> (be->controlFor ("cthr"));
        CHECK (thr != nullptr && ! thr->isEnabled(), "THRESHOLD stays live with the compressor off");
        setP (proc, "comp", 1.0f); be->refreshNow();
        CHECK (thr != nullptr && thr->isEnabled(), "THRESHOLD stays dead with the compressor on");
    }

    std::map<juce::String, double> offLum;
    // ---- everything off --------------------------------------------------------------
    {
        for (const char* id : { "comp", "trans", "sat", "eq", "hpfs", "lpfs" }) setP (proc, id, 0.0f);
        run (proc, loop);
        be->refreshNow();
        shoot (*ed, dir.getChildFile ("panel-alloff.png"));
        CHECK (layoutFaults (*ed, "all off") == 0, "the all-off panel layout is broken");
        const auto full = ed->createComponentSnapshot (ed->getLocalBounds(), false, 1.0f);
        for (const char* t : { "EQ", "COMPRESSOR", "TRANSIENT", "SATURATION", "FILTERS" })
            offLum[t] = luminance (full, be->sectionRect (t));
    }

    // ---- everything on, QUALITY HIGH -----------------------------------------------------
    {
        proc.loadFactoryPreset (2);            // METAL PUNCH: comp + trans + sat, 24 dB high-pass
        setP (proc, "lpfs", 1.0f);
        setP (proc, "b4t", 1.0f);
        run (proc, loop);
        be->refreshNow();
        const auto q = proc.currentParams();
        CHECK (q.comp > 0.5f && q.trans > 0.5f && q.sat > 0.5f, "the preset does not switch every block on");
        {
            const auto full = ed->createComponentSnapshot (ed->getLocalBounds(), false, 1.0f);
            for (const auto& kv : offLum)
            {
                const double on = luminance (full, be->sectionRect (kv.first));
                std::printf ("  %-10s on %.1f, off %.1f\n", kv.first.toRawUTF8(), on, kv.second);
                CHECK (kv.second < 0.8 * on, "%s is not dimmed when its block is off", kv.first.toRawUTF8());
            }
        }
        shoot (*ed, dir.getChildFile ("panel-allon.png"));
        CHECK (layoutFaults (*ed, "all on") == 0, "the all-on panel layout is broken");

        setP (proc, "quality", 1.0f);
        run (proc, loop);
        be->refreshNow();
        auto* qn = dynamic_cast<juce::TextButton*> (be->controlFor ("quality"));
        CHECK (proc.currentParams().quality > 0.5f, "QUALITY did not go HIGH");
        CHECK (qn != nullptr && ! qn->getToggleState(), "NORMAL still lit with QUALITY HIGH");
        shoot (*ed, dir.getChildFile ("panel-high.png"));
        CHECK (layoutFaults (*ed, "quality high") == 0, "the quality-high panel layout is broken");
        setP (proc, "quality", 0.0f);
    }

    // ---- LISTEN: while it listens, then its report ----------------------------------------
    {
        proc.loadFactoryPreset (0);
        proc.startListen();
        run (proc, drums (3.0, 0.08f));
        be->refreshNow();
        CHECK (be->listenButton().getButtonText().startsWith ("LISTENING"), "the LISTEN button reads '%s' while listening",
               be->listenButton().getButtonText().toRawUTF8());
        shoot (*ed, dir.getChildFile ("panel-listening.png"));
        CHECK (layoutFaults (*ed, "listening") == 0, "the listening panel layout is broken");

        run (proc, drums (2.0, 0.08f));
        proc.serviceNow();
        if (proc.listening()) proc.stopListen();
        proc.waitForAnalysis (60000);
        run (proc, drums (2.0, 0.08f));
        be->refreshNow();
        const auto r = proc.lastListen();
        CHECK (r.done && r.ok, "LISTEN did not report (done %d ok %d)", (int) r.done, (int) r.ok);
        CHECK (be->status().getText() == r.text() && r.text().isNotEmpty(), "the status line reads '%s', the report '%s'",
               be->status().getText().toRawUTF8(), r.text().toRawUTF8());
        CHECK (be->listenButton().getButtonText() == "LISTEN", "the LISTEN button reads '%s' after",
               be->listenButton().getButtonText().toRawUTF8());
        std::printf ("  status after LISTEN: %s\n", be->status().getText().toRawUTF8());
        shoot (*ed, dir.getChildFile ("panel-listen.png"));
        CHECK (layoutFaults (*ed, "listen report") == 0, "the listen-report panel layout is broken");
    }

    // ---- every built bus: its own panel ----------------------------------------------
    {
        double refLum[2] = { 0, 0 };            // TRANSIENT, SATURATION on DRUMS, switched on
        const char* blockTitle[2] = { "TRANSIENT", "SATURATION" };
        const char* blockId[2] = { "trans", "sat" };
        const char* blockKnobs[2][2] = { { "tatk", "tsus" }, { "sdrive", "schar" } };
        for (int b : { (int) bs::B_DRUMS, (int) bs::B_BASS, (int) bs::B_GUITAR, (int) bs::B_SYNTH, (int) bs::B_VOCAL, (int) bs::B_NEUTRAL })
        {
            const auto& bd = bs::bus (b);
            const juce::String name (bd.name);
            be->busButton (b).onClick();                 // as a player picks it
            CHECK (proc.currentBus() == b, "%s was not selected", bd.name);
            run (proc, loop);
            be->refreshNow();
            const auto file = "panel-" + name.toLowerCase() + ".png";
            shoot (*ed, dir.getChildFile (file));
            CHECK (layoutFaults (*ed, bd.name) == 0, "the %s panel layout is broken", bd.name);
            const auto painted = BusStripEditor::paintedTexts();
            //  the DRUMS bus's LISTEN report does not describe another bus
            if (b != bs::B_DRUMS)
                CHECK (be->status().getText() != proc.lastListen().text(), "%s: the status line still shows the DRUMS LISTEN report", bd.name);

            //  the band names over the knobs and on the nodes are THIS bus's
            static const char* fids[4] = { "b1f", "b2f", "b3f", "b4f" };
            for (int i = 0; i < 4; ++i)
            {
                const juce::String head = juce::String (i + 1) + "  " + bd.band[i].label;
                CHECK (painted.contains (head), "%s: band heading '%s' not painted", bd.name, head.toRawUTF8());
                CHECK (painted.contains (bd.band[i].label), "%s: node label '%s' not painted", bd.name, bd.band[i].label);
                for (int ob = 0; ob < bs::kNumBuses; ++ob)
                {
                    const juce::String other = juce::String (i + 1) + "  " + bs::bus (ob).band[i].label;
                    if (other != head) CHECK (! painted.contains (other), "%s: another bus's band heading '%s' is painted", bd.name, other.toRawUTF8());
                }
                auto* fk = dynamic_cast<juce::Slider*> (be->controlFor (fids[i]));
                CHECK (fk != nullptr && juce::approximatelyEqual (fk->getMinimum(), (double) bd.band[i].lo)
                       && juce::approximatelyEqual (fk->getMaximum(), (double) bd.band[i].hi),
                       "%s: band %d knob range %.0f-%.0f, want %.0f-%.0f", bd.name, i + 1,
                       fk ? fk->getMinimum() : 0.0, fk ? fk->getMaximum() : 0.0, (double) bd.band[i].lo, (double) bd.band[i].hi);
                CHECK (fk != nullptr && fk->getTooltip().startsWith (bd.band[i].label), "%s: band %d tooltip '%s'", bd.name, i + 1,
                       fk ? fk->getTooltip().toRawUTF8() : "");
            }

            //  the presets are this bus's
            auto& combo = be->presetCombo();
            int found = 0;
            for (int i = 0; i < bs::numPresets (b); ++i)
                for (int k = 0; k < combo.getNumItems(); ++k)
                    if (combo.getItemText (k) == bs::preset (b, i).name && combo.getItemId (k) == i + 1) { ++found; break; }
            CHECK (found == bs::numPresets (b), "%s: %d of %d factory presets in the menu", bd.name, found, bs::numPresets (b));
            CHECK (combo.getText() == proc.currentName() && proc.currentName() == "STANDARD", "%s: the menu shows '%s'",
                   bd.name, combo.getText().toRawUTF8());

            //  the DE-ESSER is on the panel exactly when the bus has one, and then
            //  in place of TRANSIENT and SATURATION
            static const char* dsIds[5] = { "ds", "dsf", "dsthr", "dsrng", "dsgr" };
            const bool hasD = bd.hasDeesser;
            CHECK (be->sectionShown ("DE-ESSER") == hasD, "%s: DE-ESSER shown %d", bd.name, (int) be->sectionShown ("DE-ESSER"));
            for (const char* id : dsIds)
            {
                auto* c = be->controlFor (id);
                CHECK (c != nullptr && c->isVisible() == hasD, "%s: de-esser control %s visible %d, want %d", bd.name, id,
                       c ? (int) c->isVisible() : -1, (int) hasD);
            }
            for (int s = 0; s < 2; ++s)
            {
                CHECK (be->sectionShown (blockTitle[s]) == ! hasD, "%s: %s shown %d", bd.name, blockTitle[s], (int) be->sectionShown (blockTitle[s]));
                for (const char* id : { blockId[s], blockKnobs[s][0], blockKnobs[s][1] })
                {
                    auto* c = be->controlFor (id);
                    CHECK (c != nullptr && c->isVisible() == ! hasD, "%s: %s visible %d, want %d", bd.name, id, c ? (int) c->isVisible() : -1, (int) ! hasD);
                }
            }

            if (hasD)
            {
                //  the de-esser's five controls: live when it is on, dead and dimmed when off
                const auto rD = be->sectionRect ("DE-ESSER");
                const juce::Rectangle<int> span (be->sectionRect ("TRANSIENT").getX(), rD.getY(),
                                                 be->sectionRect ("SATURATION").getRight() - be->sectionRect ("TRANSIENT").getX(), rD.getHeight());
                CHECK (rD == span, "%s: the DE-ESSER is not exactly where TRANSIENT + SATURATION are", bd.name);
                double lum[2] = { 0, 0 };
                for (int on = 0; on < 2; ++on)
                {
                    setP (proc, "ds", (float) on);
                    be->refreshNow();
                    lum[on] = luminance (ed->createComponentSnapshot (ed->getLocalBounds(), false, 1.0f), rD);
                    for (const char* id : { "dsf", "dsthr", "dsrng", "dsgr" })
                        CHECK (be->controlFor (id)->isEnabled() == (on == 1), "%s: %s enabled %d with the de-esser %s", bd.name, id,
                               (int) be->controlFor (id)->isEnabled(), on ? "on" : "off");
                    CHECK (be->controlFor ("ds")->isEnabled(), "%s: the de-esser switch is dead", bd.name);
                }
                std::printf ("  %-6s DE-ESSER brightness on %.1f, off %.1f\n", bd.name, lum[1], lum[0]);
                CHECK (lum[0] < 0.8 * lum[1], "%s: the DE-ESSER is not dimmed when off", bd.name);
                setP (proc, "ds", bs::getById (bs::presetParams (b, 0), "ds"));
                be->refreshNow();
                CHECK (! painted.contains ("NO TRANSIENT") && ! painted.contains ("NO SATURATION"), "%s: a caption for a hidden section is painted", bd.name);
                continue;
            }

            //  blocks this bus does not have: dead and said so; the others: live
            const juce::String captionBus = "ON THE " + name + " BUS";
            bool anyMissing = false;
            for (int s = 0; s < 2; ++s)
            {
                const bool has = s == 0 ? bd.hasTransient : bd.hasSaturation;
                anyMissing |= ! has;
                CHECK (be->sectionAvailable (blockTitle[s]) == has, "%s: %s available %d, want %d", bd.name, blockTitle[s],
                       (int) be->sectionAvailable (blockTitle[s]), (int) has);
                auto* sw = be->controlFor (blockId[s]);
                CHECK (sw != nullptr && sw->isEnabled() == has, "%s: the %s switch enabled %d, want %d", bd.name, blockTitle[s],
                       sw ? (int) sw->isEnabled() : -1, (int) has);
                if (! has)
                    for (const char* kid : blockKnobs[s])
                        CHECK (be->controlFor (kid) != nullptr && ! be->controlFor (kid)->isEnabled(), "%s: %s live on a bus without %s",
                               bd.name, kid, blockTitle[s]);
                const juce::String head = juce::String ("NO ") + blockTitle[s];
                CHECK (painted.contains (head) == ! has, "%s: caption '%s' painted %d, want %d", bd.name, head.toRawUTF8(),
                       (int) painted.contains (head), (int) ! has);
            }
            CHECK (painted.contains (captionBus) == anyMissing, "%s: caption '%s' painted %d, want %d", bd.name, captionBus.toRawUTF8(),
                   (int) painted.contains (captionBus), (int) anyMissing);
            if (b == bs::B_BASS)
            {
                auto* sd = be->controlFor ("sdrive");
                CHECK (sd != nullptr && dynamic_cast<juce::Slider*> (sd)->getTooltip().contains ("200 Hz"), "BASS: the DRIVE tooltip does not say 200 Hz");
            }

            //  brightness, with both switches ON: a section this bus has is lit like
            //  DRUMS's, one it does not have is dimmed like an OFF block
            for (const char* id : blockId) setP (proc, id, 1.0f);
            be->refreshNow();
            const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), false, 1.0f);
            for (int s = 0; s < 2; ++s)
            {
                const double lum = luminance (img, be->sectionRect (blockTitle[s]));
                const bool has = s == 0 ? bd.hasTransient : bd.hasSaturation;
                if (b == bs::B_DRUMS) refLum[s] = lum;
                else if (has)  CHECK (lum > 0.85 * refLum[s], "%s: %s dimmed although the bus has it (%.1f vs %.1f)", bd.name, blockTitle[s], lum, refLum[s]);
                else           CHECK (lum < 0.80 * refLum[s], "%s: %s not dimmed although the bus lacks it (%.1f vs %.1f)", bd.name, blockTitle[s], lum, refLum[s]);
                std::printf ("  %-6s %-10s %s, brightness %.1f with its switch on\n", bd.name, blockTitle[s], has ? "here" : "NOT HERE", lum);
            }
            for (const char* id : blockId) setP (proc, id, 0.0f);
            be->refreshNow();
        }
        be->busButton (bs::B_DRUMS).onClick();
        be->refreshNow();
    }

    // ---- the padlocks ----------------------------------------------------------------
    {
        //  each lockable section carries its padlock exactly when the section is on the
        //  panel, at the right of its title row, clear of the title and the ON switch
        for (int b : { (int) bs::B_DRUMS, (int) bs::B_VOCAL, (int) bs::B_DRUMS })
        {
            be->busButton (b).onClick();
            be->refreshNow();
            for (int i = 0; i < BusStripEditor::kNumLocks; ++i)
            {
                const juce::String t (BusStripEditor::lockTitle (i));
                auto& lk = be->lockButton (i);
                CHECK (lk.isVisible() == be->sectionShown (t), "%s: padlock %s visible %d, section shown %d", bs::bus (b).name,
                       t.toRawUTF8(), (int) lk.isVisible(), (int) be->sectionShown (t));
                if (! lk.isVisible()) continue;
                const auto r = be->sectionRect (t);
                //  the title is painted at x + 12 in a box this wide (the editor's own rule)
                const int tw = t == "COMPRESSOR" || t == "SATURATION" ? 96 : (t == "TRANSIENT" || t == "DE-ESSER" ? 84 : 28);
                CHECK (r.contains (lk.getBounds()) && lk.getX() >= r.getX() + 12 + tw && lk.getBottom() <= r.getY() + 28,
                       "%s: padlock %s at %s in %s", bs::bus (b).name, t.toRawUTF8(), lk.getBounds().toString().toRawUTF8(), r.toString().toRawUTF8());
                CHECK (lk.getTooltip().startsWith ("LOCK: LISTEN"), "padlock %s tooltip", t.toRawUTF8());
            }
        }
        CHECK (be->lockButton (0).getTooltip().contains ("level the bus really has")
               && be->lockButton (2).getTooltip().contains ("does not lock INPUT")
               && be->lockButton (6).getTooltip().contains ("balance will not move it"), "the IN / COMPRESSOR / OUT lock tooltips miss their notes");

        //  clicking flips the processor's lock and the drawn lock; a locked section is NOT dimmed
        proc.setLocks (0); be->refreshNow();
        const auto rc = be->sectionRect ("COMPRESSOR");
        const double lumOpen = luminance (ed->createComponentSnapshot (ed->getLocalBounds(), false, 1.0f), rc);
        for (int i = 0; i < BusStripEditor::kNumLocks; ++i)
        {
            auto& lk = be->lockButton (i);
            if (! lk.isVisible()) continue;
            const uint32_t bit = BusStripEditor::lockBit (i);
            lk.onClick();
            CHECK (proc.locked (bit) && lk.getToggleState(), "padlock %s: locked %d, drawn %d", BusStripEditor::lockTitle (i),
                   (int) proc.locked (bit), (int) lk.getToggleState());
            lk.onClick();
            CHECK (! proc.locked (bit) && ! lk.getToggleState(), "padlock %s does not unlock", BusStripEditor::lockTitle (i));
        }
        be->lockButton (2).onClick();
        be->refreshNow();
        const double lumLocked = luminance (ed->createComponentSnapshot (ed->getLocalBounds(), false, 1.0f), rc);
        std::printf ("  COMPRESSOR brightness unlocked %.1f, locked %.1f\n", lumOpen, lumLocked);
        CHECK (lumLocked > 0.97 * lumOpen, "a locked section is dimmed (%.1f vs %.1f)", lumLocked, lumOpen);
        CHECK (dynamic_cast<juce::Slider*> (be->controlFor ("cthr"))->isEnabled(), "a locked compressor's knobs are dead");

        //  LOCK ALL sets all seven, then clears them
        be->lockAllButton().onClick();
        CHECK (proc.locks() == mixlink::kAllLocks && be->lockAllButton().getToggleState(), "LOCK ALL: locks 0x%x", (unsigned) proc.locks());
        int drawn = 0;
        for (int i = 0; i < BusStripEditor::kNumLocks; ++i) drawn += be->lockButton (i).getToggleState() ? 1 : 0;
        CHECK (drawn == BusStripEditor::kNumLocks, "LOCK ALL: %d of 7 padlocks drawn closed", drawn);
        be->lockAllButton().onClick();
        CHECK (proc.locks() == 0 && ! be->lockAllButton().getToggleState(), "LOCK ALL again: locks 0x%x", (unsigned) proc.locks());

        //  a few locked: the picture, the layout, and the state round trip
        proc.setLocks (mixlink::L_INPUT | mixlink::L_COMP | mixlink::L_OUT);
        be->refreshNow();
        shoot (*ed, dir.getChildFile ("panel-locks.png"));
        CHECK (layoutFaults (*ed, "locks") == 0, "the panel with locks is broken");
        juce::MemoryBlock mb;
        proc.getStateInformation (mb);
        {
            BusStripProcessor q;
            q.setStateInformation (mb.getData(), (int) mb.getSize());
            CHECK (q.locks() == proc.locks(), "locks after a state round trip: 0x%x, want 0x%x", (unsigned) q.locks(), (unsigned) proc.locks());
        }
        std::printf ("  padlocks: on every shown section, click and LOCK ALL work, locks 0x%x survive the state\n", (unsigned) proc.locks());
        proc.setLocks (0);
        be->refreshNow();
    }

    // ---- a Mix Master in the (private) session: the lamp, LISTENING FOR THE MASTER --------
    {
        CHECK (! be->masterLamp().lit, "the MIX MASTER lamp is lit with no master");
        mixlink::MasterLink ml;
        CHECK (ml.open(), "the private link does not open");
        ml.beat();
        proc.serviceNow();
        be->refreshNow();
        CHECK (be->masterLamp().lit, "the MIX MASTER lamp is dark with a master present");
        ml.startListen (false);
        proc.serviceNow();
        run (proc, drums (2.0, 0.1f));
        ml.beat();
        proc.serviceNow();
        be->refreshNow();
        CHECK (proc.listeningForMaster() && be->listenButton().getButtonText().startsWith ("LISTENING FOR THE MASTER"),
               "the LISTEN button reads '%s' during a LISTEN ALL", be->listenButton().getButtonText().toRawUTF8());
        shoot (*ed, dir.getChildFile ("panel-master.png"));
        CHECK (layoutFaults (*ed, "listening for the master") == 0, "the panel during a LISTEN ALL is broken");
        ml.stopListen();
        proc.serviceNow();
        proc.waitForAnalysis (60000);
        ml.close();
        be->refreshNow();
    }

    // ---- EXPORT CLEAN from the master: the CLEAN lamp, the banner, every block but IN and OUT out ----
    {
        auto prep = [] (BusStripProcessor& q)
        {
            juce::AudioProcessor::BusesLayout l;
            l.inputBuses.add (juce::AudioChannelSet::stereo()); l.outputBuses.add (juce::AudioChannelSet::stereo());
            q.setBusesLayout (l); q.setPlayConfigDetails (2, 2, kFs, kBlock); q.prepareToPlay (kFs, kBlock);
        };
        //  every block switch ON, so EXPORT CLEAN has lit switches to put out
        for (const char* id : { "comp", "trans", "sat", "eq" }) setP (proc, id, 1.0f);
        run (proc, drums (0.5, 0.1f));
        be->refreshNow();
        CHECK (! proc.exportClean() && ! be->cleanLampView().lit && be->cleanLampView().isVisible(), "the CLEAN lamp before EXPORT CLEAN: lit %d",
               (int) be->cleanLampView().lit);
        CHECK (const_cast<BsLamp&> (be->cleanLampView()).getTooltip().contains ("engineer"), "the CLEAN lamp has no tooltip");
        const auto before = ed->createComponentSnapshot (ed->getLocalBounds(), false, 1.0f);
        const double lumComp = luminance (before, be->sectionRect ("COMPRESSOR")), lumIn = luminance (before, be->sectionRect ("IN")),
                     lumOut = luminance (before, be->sectionRect ("OUT"));

        mixlink::MasterLink ml;
        CHECK (ml.open(), "the private link does not open");
        ml.beat();
        ml.setClean (true);
        run (proc, drums (0.5, 0.1f));
        CHECK (proc.exportClean(), "the bus does not hear the master's EXPORT CLEAN");
        CHECK (proc.hasCapture(), "no LISTEN capture to measure the clean level on");

        //  CL_MATCHED: the level measured for these settings
        const bool got = proc.waitForCleanTrim (30000);
        ml.beat();
        run (proc, drums (0.5, 0.1f));
        be->refreshNow();
        CHECK (got && proc.cleanLevel() == BusStripProcessor::CL_MATCHED, "no clean level measured (got %d, level %d)", (int) got, (int) proc.cleanLevel());
        const auto matched = BusStripEditor::cleanText (BusStripProcessor::CL_MATCHED, proc.cleanTrimDb());
        std::printf ("  EXPORT CLEAN, matched: %s\n", be->status().getText().toRawUTF8());
        CHECK (be->status().getText() == matched && matched.startsWith ("EXPORT CLEAN: every block out but INPUT and OUT; level kept (")
               && matched.endsWith (" dB)"), "the status line reads '%s'", be->status().getText().toRawUTF8());
        CHECK (be->cleanLampView().lit, "the CLEAN lamp is dark under EXPORT CLEAN");
        //  INPUT and OUT stay live; everything else is dead, keeping its value
        for (const char* id : { "in", "out" })
            CHECK (be->controlFor (id)->isEnabled(), "%s is dead under EXPORT CLEAN", id);
        int live = 0;
        for (const char* id : { "cthr", "crat", "b2g", "b1f", "hpf", "lpf", "tatk", "sdrive", "eqamt", "comp", "eq", "trans", "sat", "hpfs", "lpfs",
                                "cauto", "b1t", "b4t", "quality" })
            if (auto* c = be->controlFor (id); c != nullptr && c->isEnabled()) { ++live; std::printf ("  live under EXPORT CLEAN: %s\n", id); }
        CHECK (live == 0, "%d controls stay live under EXPORT CLEAN", live);
        auto* thr = dynamic_cast<juce::Slider*> (be->controlFor ("cthr"));
        CHECK (std::abs (thr->getValue() - proc.currentParams().cthr) < 0.01 && proc.currentParams().comp > 0.5f,
               "the compressor lost its settings (%.2f / %.2f)", thr->getValue(), proc.currentParams().cthr);
        shoot (*ed, dir.getChildFile ("panel-clean-matched.png"));
        //  the block switches that hold ON are drawn out - unlit grey steel, not their block's colour
        std::vector<std::pair<juce::String, juce::TextButton*>> held;
        {
            const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), false, 1.0f);
            for (const char* id : { "comp", "eq", "trans", "sat", "ds", "hpfs", "lpfs", "cauto", "quality" })
                if (auto* tb = dynamic_cast<juce::TextButton*> (be->controlFor (id)); tb != nullptr && tb->isVisible() && tb->getToggleState())
                {
                    const float s = faceSaturation (img, tb->getBounds());
                    std::printf ("  EXPORT CLEAN: switch %-7s holds ON, face saturation %.2f\n", id, s);
                    CHECK (s < 0.25f, "the %s switch is drawn lit under EXPORT CLEAN (saturation %.2f)", id, s);
                    held.push_back ({ id, tb });
                }
        }
        int blocks = 0;
        for (auto& h : held) blocks += (h.first == "comp" || h.first == "trans" || h.first == "sat" || h.first == "eq") ? 1 : 0;
        CHECK (held.size() >= 6 && blocks == 4, "only %d switches hold ON (%d of the 4 blocks) - the check means more", (int) held.size(), blocks);
        CHECK (layoutFaults (*ed, "EXPORT CLEAN, level matched") == 0, "the panel under EXPORT CLEAN is broken");
        CHECK (BusStripEditor::paintedTexts().contains ("EQ AND FILTERS OUT - EXPORT CLEAN") && BusStripEditor::paintedTexts().contains ("CLEAN"),
               "the EQ display or the lamp does not say the EQ is out");
        {
            const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), false, 1.0f);
            const double c = luminance (img, be->sectionRect ("COMPRESSOR")), i = luminance (img, be->sectionRect ("IN")),
                         o = luminance (img, be->sectionRect ("OUT"));
            std::printf ("  brightness, EXPORT CLEAN vs not: COMPRESSOR %.1f / %.1f, IN %.1f / %.1f, OUT %.1f / %.1f\n", c, lumComp, i, lumIn, o, lumOut);
            CHECK (c < 0.8 * lumComp, "the compressor is not dimmed under EXPORT CLEAN");
            CHECK (i > 0.9 * lumIn && o > 0.9 * lumOut, "IN or OUT is dimmed under EXPORT CLEAN");
        }

        //  CL_EARLIER: the settings moved since the level was measured
        setP (proc, "cthr", proc.currentParams().cthr - 3.0f);
        ml.beat();
        run (proc, drums (0.5, 0.1f));
        be->refreshNow();
        std::printf ("  EXPORT CLEAN, earlier: %s\n", be->status().getText().toRawUTF8());
        CHECK (proc.cleanLevel() == BusStripProcessor::CL_EARLIER
               && be->status().getText() == BusStripEditor::cleanText (BusStripProcessor::CL_EARLIER, proc.cleanTrimDb())
               && be->status().getText().endsWith ("level from earlier settings - LISTEN again to re-measure"),
               "level %d, the status line reads '%s'", (int) proc.cleanLevel(), be->status().getText().toRawUTF8());
        shoot (*ed, dir.getChildFile ("panel-clean-earlier.png"));
        CHECK (layoutFaults (*ed, "EXPORT CLEAN, earlier level") == 0, "the panel under EXPORT CLEAN (earlier level) is broken");

        //  CL_NONE: a bus that has never listened
        {
            BusStripProcessor q;
            prep (q);
            q.setTrackNameForTests ("Fresh Bus");
            q.selectBus (bs::B_VOCAL);          // the DE-ESSER's switch, out too
            ml.beat();
            run (q, drums (0.5, 0.1f));
            CHECK (q.exportClean() && q.cleanLevel() == BusStripProcessor::CL_NONE, "a fresh bus: clean %d, level %d", (int) q.exportClean(), (int) q.cleanLevel());
            std::unique_ptr<juce::AudioProcessorEditor> qe (q.createEditor());
            auto* qb = dynamic_cast<BusStripEditor*> (qe.get());
            qb->refreshNow();
            std::printf ("  EXPORT CLEAN, no level: %s\n", qb->status().getText().toRawUTF8());
            CHECK (qb->status().getText().endsWith ("level not matched - run LISTEN first") && qb->cleanLampView().lit,
                   "a bus that never listened reads '%s'", qb->status().getText().toRawUTF8());
            shoot (*qe, dir.getChildFile ("panel-clean-none.png"));
            {
                auto* ds = dynamic_cast<juce::TextButton*> (qb->controlFor ("ds"));
                const float s = faceSaturation (qe->createComponentSnapshot (qe->getLocalBounds(), false, 1.0f), ds->getBounds());
                std::printf ("  EXPORT CLEAN on VOCAL: the DE-ESSER switch holds %s, face saturation %.2f\n", ds->getToggleState() ? "ON" : "OFF", s);
                CHECK (ds->isVisible() && ds->getToggleState() && ! ds->isEnabled() && s < 0.25f, "the DE-ESSER switch is not drawn out (on %d, saturation %.2f)",
                       (int) ds->getToggleState(), s);
            }
            CHECK (layoutFaults (*qe, "EXPORT CLEAN, no level") == 0, "the panel under EXPORT CLEAN (no level) is broken");
        }

        //  off again: everything back, as it was
        ml.setClean (false);
        ml.beat();
        run (proc, drums (0.5, 0.1f));
        be->refreshNow();
        CHECK (! proc.exportClean() && ! be->cleanLampView().lit && thr->isEnabled() && ! be->status().getText().startsWith ("EXPORT CLEAN"),
               "EXPORT CLEAN does not let go: clean %d, lamp %d, '%s'", (int) proc.exportClean(), (int) be->cleanLampView().lit,
               be->status().getText().toRawUTF8());
        {
            //  and the switches light again, in their own colour
            const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), false, 1.0f);
            for (auto& [id, tb] : held)
            {
                const float s = faceSaturation (img, tb->getBounds());
                std::printf ("  EXPORT CLEAN off: switch %-7s saturation %.2f\n", id.toRawUTF8(), s);
                CHECK (tb->getToggleState() && s > 0.35f, "the %s switch does not light again (on %d, saturation %.2f)", id.toRawUTF8(),
                       (int) tb->getToggleState(), s);
            }
        }
        shoot (*ed, dir.getChildFile ("panel-clean-off.png"));
        ml.close();
        run (proc, drums (0.5, 0.1f));
        be->refreshNow();
    }

    // ---- the Mix Master's stand-in: the banner, no LISTEN, no signal --------------------------
    {
        BusStripProcessor px { BusStripProcessor::ProxyTag {} };
        CHECK (px.isProxy(), "the stand-in is not a stand-in");
        px.selectBus (bs::B_BASS);
        px.proxyTarget = "Bass Group - BASS bus";
        std::unique_ptr<juce::AudioProcessorEditor> pe (px.createEditor());
        auto* pb = dynamic_cast<BusStripEditor*> (pe.get());
        pb->refreshNow();
        shoot (*pe, dir.getChildFile ("panel-proxy.png"));
        CHECK (layoutFaults (*pe, "stand-in") == 0, "the stand-in panel layout is broken");
        const auto painted = BusStripEditor::paintedTexts();
        CHECK (pb->status().getText().startsWith ("EDITING Bass Group - BASS bus FROM THE MASTER"), "banner '%s'", pb->status().getText().toRawUTF8());
        CHECK (! pb->listenButton().isVisible() && ! pb->keepButton().isVisible() && ! pb->masterLamp().isVisible(),
               "LISTEN %d / KEEP %d / lamp %d offered on the stand-in", (int) pb->listenButton().isVisible(),
               (int) pb->keepButton().isVisible(), (int) pb->masterLamp().isVisible());
        CHECK (painted.contains ("1  WEIGHT") && painted.contains ("no sound here - this is the master's copy of the bus; the curve is the bus's EQ"),
               "the stand-in does not show the BASS bands and the no-signal note");
        CHECK (pb->eqCurvePixels() > 400, "the stand-in draws no EQ curve");
        int numbers = 0;
        for (const auto& s : painted) if (s.startsWith ("-") && s.length() > 1 && juce::CharacterFunctions::isDigit (s[1])) ++numbers;
        CHECK (numbers <= 4, "the stand-in's meters show %d numbers", numbers);       // the EQ grid's -18 -12 -6 only
        //  the knobs, presets and padlocks work on the stand-in
        auto* thr = dynamic_cast<juce::Slider*> (pb->controlFor ("cthr"));
        thr->setValue (-30.0, juce::sendNotificationSync);
        CHECK (std::abs (px.currentParams().cthr + 30.0f) < 0.05f, "a knob on the stand-in does not move its parameter");
        pb->lockButton (0).onClick();
        CHECK (px.locked (mixlink::L_INPUT), "a padlock on the stand-in does nothing");
        //  with onBack set, the LISTEN place is BACK TO THE MIX
        int backs = 0;
        pb->onBack = [&backs] { ++backs; };
        pb->refreshNow();
        CHECK (pb->listenButton().isVisible() && pb->listenButton().getButtonText() == "BACK TO THE MIX", "no BACK TO THE MIX ('%s')",
               pb->listenButton().getButtonText().toRawUTF8());
        pb->listenButton().onClick();
        CHECK (backs == 1 && ! px.listening(), "BACK TO THE MIX: %d calls, listening %d", backs, (int) px.listening());
        shoot (*pe, dir.getChildFile ("panel-proxy-back.png"));
        CHECK (layoutFaults (*pe, "stand-in with BACK") == 0, "the stand-in panel with BACK is broken");
        pe.reset();
    }

    shoot (*ed, dir.getChildFile ("panel-2x.png"), 2.0f);

    std::printf ("\n%d checks - %s\n  wrote %s\n", checks, failures == 0 ? "ALL CLEAR" : "FAILURES",
                 dir.getFullPathName().toRawUTF8());
    return failures == 0 ? 0 : 1;
}
