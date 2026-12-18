// MIX MASTER panel snapshot. Renders the REAL editor to PNGs and measures it:
// every control fits and none overlaps, every row's text fits its column (the
// editor counts painted text that does not fit), the empty session says so,
// the bus list shows every bus with its state, the report rows after a LISTEN
// ALL match the buses, the preset note is shown, and a second Mix Master
// cannot run LISTEN ALL. Simulated Bus Strips on a PRIVATE link (never a DAW's).
//
//   mmshot <out-dir>

#include <JuceHeader.h>

#include "../src/PluginProcessor.h"
#include "../src/PluginEditor.h"
#include "../../../shared/MixalotNames.h"
#include "MachineArt.h"
#include "../../../shared/MixalotNames.h"
#include "../../../shared/MixalotTitle.h"

static int failures = 0, checks = 0;
#define CHECK(cond, ...) do { ++checks; if (!(cond)) { ++failures; \
    std::printf ("FAIL @%d: ", __LINE__); std::printf (__VA_ARGS__); std::printf ("\n"); } } while (0)

namespace
{
    constexpr double kFs = 48000.0;
    constexpr int kBlock = 256;

    void prep (MixMasterProcessor& p)
    {
        juce::AudioProcessor::BusesLayout l;
        l.inputBuses.add (juce::AudioChannelSet::stereo()); l.outputBuses.add (juce::AudioChannelSet::stereo());
        p.setBusesLayout (l);
        p.setPlayConfigDetails (2, 2, kFs, kBlock);
        p.prepareToPlay (kFs, kBlock);
    }

    void setParam (MixMasterProcessor& p, const char* id, float v)
    {
        auto* prm = p.apvts.getParameter (id);
        prm->setValueNotifyingHost (prm->convertTo0to1 (v));
    }

    //  some program through the master, so its meters move
    void play (MixMasterProcessor& p, float gain)
    {
        juce::AudioBuffer<float> b (2, kBlock);
        juce::MidiBuffer midi;
        juce::Random r (7);
        for (int k = 0; k < 120; ++k)
        {
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < kBlock; ++i)
                    b.setSample (c, i, gain * (0.6f * std::sin (0.02f * (float) (k * kBlock + i)) + 0.4f * (r.nextFloat() - 0.5f)));
            p.processBlock (b, midi);
        }
    }

    //  a simulated Bus Strip (as in hosttest.cpp): its end of the link, by hand
    struct FakeBus
    {
        mixlink::BusLink link;
        int type; std::string name; float out; uint32_t locks; float lufsS;
        float lufsAfter;            // <= -70: hears nothing
        bool listening = false;
        FakeBus (int t, std::string n, float o, float s, float after, uint32_t lk = 0)
            : type (t), name (std::move (n)), out (o), locks (lk), lufsS (s), lufsAfter (after) { link.open(); }
        void tick()
        {
            link.beat (type, name, locks, lufsS + 1.0f, lufsS, out);
            bool keep = false;
            if (link.listenRequested (keep)) { listening = true; link.setListenState (mixlink::S_LISTENING); }
            if (link.stopRequested() && listening)
            {
                listening = false;
                const bool heard = lufsAfter > -70.0f;
                link.setListenResult (3.2f, -30.0f, heard ? 8.5f : 0.0f, lufsAfter, heard ? 3.2f : 0.0f, heard ? "LISTEN 3.2 s: simulated" : "nothing heard");
                link.setListenState (heard ? mixlink::S_DONE : mixlink::S_FAILED);
            }
            float o = 0.0f;
            if (link.outCommand (o))
            {
                const bool take = (locks & mixlink::L_OUT) == 0;
                if (take) out = o;
                link.answerOut (take);
            }
        }
    };

    void shoot (juce::Component& c, const juce::File& out, float scale = 1.0f)
    {
        MixMasterEditor::resetPaintedTextMisfits();
        BusStripEditor::resetPaintedTextMisfits();
        const auto img = c.createComponentSnapshot (c.getLocalBounds(), false, scale);
        out.deleteFile();
        juce::FileOutputStream os (out);
        juce::PNGImageFormat().writeImageToStream (img, os);
    }

    //  the whole layout: on the panel, no overlaps, nothing cut (call after shoot)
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
                //  line by line (the summary wraps), and no more lines than the label holds
                const auto lines = juce::StringArray::fromLines (l->getText());
                for (const auto& line : lines)
                {
                    const float tw = juce::GlyphArrangement::getStringWidth (l->getFont(), line);
                    if (tw > (float) l->getWidth() - 2.0f) { ++cut; std::printf ("  label cut: '%s' (%.0f in %d)\n", line.toRawUTF8(), tw, l->getWidth()); }
                }
                if ((float) lines.size() * l->getFont().getHeight() > (float) l->getHeight() + 1.0f)
                { ++cut; std::printf ("  label too short for %d lines: '%s'\n", lines.size(), l->getText().toRawUTF8()); }
            }
            if (auto* tb = dynamic_cast<juce::TextButton*> (a))
            {
                const float tw = juce::GlyphArrangement::getStringWidth (tb->getLookAndFeel().getTextButtonFont (*tb, tb->getHeight()), tb->getButtonText());
                if (tw > (float) tb->getWidth() - 6.0f) { ++cut; std::printf ("  button cut: '%s' (%.0f in %d)\n", tb->getButtonText().toRawUTF8(), tw, tb->getWidth()); }
            }
            if (auto* cb = dynamic_cast<juce::ComboBox*> (a))
                for (int k = 0; k < cb->getNumItems(); ++k)
                {
                    const float tw = juce::GlyphArrangement::getStringWidth (machineart::mono (14.0f), cb->getItemText (k));
                    if (tw > (float) cb->getWidth() - 32.0f) { ++cut; std::printf ("  menu item cut: '%s'\n", cb->getItemText (k).toRawUTF8()); }
                }
            if (auto* s = dynamic_cast<juce::Slider*> (a))
            {
                float wmax = 0.0f;
                for (double v : { s->getMinimum(), s->getMaximum(), s->getValue() })
                    wmax = juce::jmax (wmax, juce::GlyphArrangement::getStringWidth (machineart::mono (12.0f), s->getTextFromValue (v)));
                if (wmax > (float) juce::jmin (s->getTextBoxWidth(), s->getWidth()) - 2.0f) { ++cut; std::printf ("  value cut in a slider\n"); }
                if (s->isRotary() && s->getHeight() < 90) { ++cut; std::printf ("  knob too small\n"); }
                if (! s->isRotary() && (s->getHeight() < 16 || s->getWidth() - s->getTextBoxWidth() < 90)) { ++cut; std::printf ("  slim control too small\n"); }
            }
        }
        const int painted = MixMasterEditor::paintedTextMisfits() + BusStripEditor::paintedTextMisfits();
        for (const auto& t : MixMasterEditor::paintedTextMisfitList()) std::printf ("  painted text cut: '%s'\n", t.toRawUTF8());
        for (const auto& t : BusStripEditor::paintedTextMisfitList()) std::printf ("  painted text cut (Bus Strip panel): '%s'\n", t.toRawUTF8());
        std::printf ("  [%s] %d components: %d outside, %d overlapping, %d cut, %d painted misfits\n",
                     state, (int) kids.size(), outside, overlaps, cut, painted);
        return outside + overlaps + cut + painted;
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

    int tooltipless (juce::Component& ed)
    {
        int none = 0;
        for (auto* k : ed.getChildren())
            if (auto* tc = dynamic_cast<juce::SettableTooltipClient*> (k))
                if (k->isVisible() && tc->getTooltip().isEmpty()
                    && (dynamic_cast<juce::Button*> (k) || dynamic_cast<juce::Slider*> (k) || dynamic_cast<juce::ComboBox*> (k)))
                { ++none; std::printf ("  no tooltip: %s\n", typeid (*k).name()); }
        return none;
    }
}

int main (int argc, char** argv)
{
    std::setvbuf (stdout, nullptr, _IONBF, 0);
    //  a PRIVATE link: never talk to the Bus Strips in a DAW that happens to be open
    mixlink::blockName() = L"Local\\BrokildMixalotTestMMShot" + std::to_wstring (GetCurrentProcessId());
    const juce::ScopedJuceInitialiser_GUI gui;
    const juce::File dir = argc > 1 ? juce::File (juce::String (argv[1])) : juce::File::getCurrentWorkingDirectory();
    dir.createDirectory();
    std::printf ("MIX MASTER panel snapshot (build %s)\n\n", MM_BUILD_ID);

    MixMasterProcessor proc;
    prep (proc);
    proc.serviceNow();
    play (proc, 0.3f);
    std::unique_ptr<juce::AudioProcessorEditor> edp (proc.createEditor());
    auto* ed = dynamic_cast<MixMasterEditor*> (edp.get());
    CHECK (ed != nullptr, "no editor");
    if (ed == nullptr) return 1;
    std::printf ("  editor %d x %d\n", ed->getWidth(), ed->getHeight());
    CHECK (ed->getWidth() >= 1100 && ed->getWidth() <= 1400 && ed->getHeight() >= 700 && ed->getHeight() <= 860, "size class");

    // ---- an empty session -------------------------------------------------------------
    proc.serviceNow();
    ed->refreshNow();
    CHECK (proc.isMaster(), "the only Mix Master is not the master");
    shoot (*ed, dir.getChildFile ("panel-empty.png"));
    CHECK (layoutFaults (*ed, "empty") == 0, "the empty panel layout is broken");
    {
        //  the title at the top left: painted, fitting its space, short of the role lamp
        const auto painted = MixMasterEditor::paintedTexts();
       #if MIXALOT_BRAND
        const auto t = mixalot::titleLayout (MX_TITLE_PREFIX, MX_MASTER_TITLE_WORD, (float) MixMasterEditor::kTitleW);
        std::printf ("  title '%s': prefix %.0f px at %.0f pt + word %.0f px at %.0f pt = %.0f of %d px\n", MX_MASTER_TITLE,
                     t.prefixW, t.smallSize, t.wordW, t.bigSize, t.total(), MixMasterEditor::kTitleW);
        CHECK (painted.contains (MX_TITLE_PREFIX) && painted.contains (MX_MASTER_TITLE_WORD) && ! painted.contains ("MIX MASTER"),
               "the Mixalot title is not what is painted");
        CHECK (t.total() <= (float) MixMasterEditor::kTitleW && t.bigSize >= 24.0f, "the title is %.0f px at %.0f pt", t.total(), t.bigSize);
       #else
        CHECK (painted.contains ("MIX MASTER"), "the first-name title is not painted");
       #endif
        CHECK (18 + MixMasterEditor::kTitleW + 8 <= ed->roleLamp().getX(), "the title space runs into the role lamp");
    }
    CHECK (MixMasterEditor::paintedTexts().contains ("No bus in this session - put " MX_BUS_NAME " on your group buses"), "no empty-session line");
    CHECK (ed->roleLamp().label == "THE MASTER" && ed->listenAllButton().isEnabled(), "role '%s', LISTEN ALL enabled %d",
           ed->roleLamp().label.toRawUTF8(), (int) ed->listenAllButton().isEnabled());
    CHECK (tooltipless (*ed) == 0, "controls without a tooltip");
    CHECK (ed->listView().getViewedComponent() == &ed->rows(), "the list is not in its scroller");
    CHECK (ed->loadButton().isVisible() && ed->saveButton().isVisible() && ed->undoButton().isVisible(), "SAVE / LOAD / UNDO missing");
    CHECK (! ed->undoButton().isEnabled() && ! proc.canUndo(), "UNDO LISTEN ALL offered before any LISTEN ALL");
    CHECK (ed->undoButton().getTooltip().startsWith ("Puts every bus back as it was before the last LISTEN ALL"), "UNDO tooltip");
    //  SAVE refuses an empty name, and writes nothing
    CHECK (! ed->doSave ("   ", false) && ed->summaryFull().startsWith ("A mix needs a name"), "an empty name: '%s'", ed->summaryFull().toRawUTF8());
    //  the summary line: a long report wraps to two lines and ends in "..." - never cut mid-word in silence
    {
        juce::String longText;
        for (int i = 0; i < 40; ++i) longText << "Group" << i << " found no bus; ";
        ed->showReport (longText.trim(), false);
        const auto shown = ed->summaryLabel().getText();
        const auto lines = juce::StringArray::fromLines (shown);
        CHECK (lines.size() == 2 && shown.endsWith (" ...") && ed->summaryFull() == longText.trim(), "long report shown as '%s'", shown.toRawUTF8());
        //  what is shown is the report's start, word for word
        const auto flat = shown.replace ("\n", " ").dropLastCharacters (4);
        CHECK (longText.startsWith (flat) && (longText[flat.length()] == ' '), "the summary is not the report's start on a word boundary");
        ed->showReport ("short report", true);
        CHECK (ed->summaryLabel().getText() == "short report", "a short report is changed: '%s'", ed->summaryLabel().getText().toRawUTF8());
    }

    //  the preset note follows the preset, and the tooltip carries the offsets
    for (int i = 0; i < mm::numPresets(); ++i)
    {
        setParam (proc, "mix", (float) i);
        ed->refreshNow();
        CHECK (ed->noteLabel().getText() == mm::preset (i).note, "preset %d: note '%s'", i, ed->noteLabel().getText().toRawUTF8());
        CHECK (ed->presetCombo().getTooltip().contains ("starting points - tune by ear") && ed->presetCombo().getTooltip().contains ("VOCAL"),
               "preset %d tooltip", i);
        CHECK (ed->presetCombo().getText() == mm::preset (i).name, "the menu shows '%s'", ed->presetCombo().getText().toRawUTF8());
    }
    setParam (proc, "mix", 0.0f);

    // ---- five buses: all types, names, locks, one silent --------------------------------
    std::vector<std::unique_ptr<FakeBus>> fb;
    fb.push_back (std::make_unique<FakeBus> (bs::B_DRUMS,  "Drums Bus",   0.0f, -17.2f, -17.0f, mixlink::L_INPUT));
    fb.push_back (std::make_unique<FakeBus> (bs::B_BASS,   "Bass",        0.0f, -15.4f, -15.0f));
    fb.push_back (std::make_unique<FakeBus> (bs::B_GUITAR, "Guitars",    -1.5f, -19.8f, -19.0f, mixlink::L_OUT | mixlink::L_EQ));
    fb.push_back (std::make_unique<FakeBus> (bs::B_SYNTH,  "Keys",        0.0f, -70.0f, -200.0f));       // silent
    fb.push_back (std::make_unique<FakeBus> (bs::B_VOCAL,  "Lead Vocal",  1.0f, -21.0f, -20.0f, mixlink::kAllLocks & ~mixlink::L_OUT));
    //  and one REAL Bus Strip on the same private link (UNDO, the MIX file and
    //  MASTER mode need a bus that publishes its settings)
    auto real = std::make_unique<BusStripProcessor>();
    {
        juce::AudioProcessor::BusesLayout l;
        l.inputBuses.add (juce::AudioChannelSet::stereo()); l.outputBuses.add (juce::AudioChannelSet::stereo());
        real->setBusesLayout (l); real->setPlayConfigDetails (2, 2, kFs, kBlock); real->prepareToPlay (kFs, kBlock);
        real->setTrackNameForTests ("Drum Group");
    }
    auto tick = [&] { for (auto& b : fb) b->tick(); if (real) real->serviceNow(); proc.serviceNow(); if (real) real->serviceNow(); };
    tick(); tick();
    play (proc, 0.3f);
    ed->refreshNow();
    CHECK ((int) proc.buses().size() == 6, "%d buses seen", (int) proc.buses().size());
    CHECK (ed->rows().getHeight() == 6 * MmBusRows::kRowH, "rows %d px for 6 buses", ed->rows().getHeight());
    int realSlot = -1;
    for (const auto& b : proc.buses()) if (b.name == "Drum Group") realSlot = b.slot;
    CHECK (realSlot >= 0, "the real Bus Strip is not in the list");
    CHECK (ed->rows().editButtonFor (realSlot) != nullptr && ed->rows().editButtonFor (realSlot)->isEnabled(), "no EDIT on the real bus's row");
    for (const auto& b : proc.buses())
    {
        auto* eb = ed->rows().editButtonFor (b.slot);
        const bool ok = eb != nullptr && eb->getButtonText() == "EDIT"
                        && juce::GlyphArrangement::getStringWidth (eb->getLookAndFeel().getTextButtonFont (*eb, eb->getHeight()), "EDIT")
                               <= (float) eb->getWidth() - 6.0f
                        && eb->getRight() <= MmBusRows::cols()[0].x && eb->getTooltip().isNotEmpty();
        CHECK (ok, "row '%s': the EDIT button is missing, unlabelled, cut or over the track name", b.name.c_str());
    }
    shoot (*ed, dir.getChildFile ("panel-buses.png"));
    CHECK (layoutFaults (*ed, "buses") == 0, "the bus list layout is broken");
    {
        const auto p = MixMasterEditor::paintedTexts();
        for (const auto& b : fb)
        {
            CHECK (p.contains (juce::String (b->name)), "row '%s' not painted", b->name.c_str());
            CHECK (p.contains (bs::bus (b->type).name), "bus type %s not painted", bs::bus (b->type).name);
        }
        CHECK (p.contains ("IN") && p.contains ("EQ OUT") && p.contains ("IN EQ CP TR ST DS"), "the lock codes are not shown");
        CHECK (! p.contains ("No bus in this session - put " MX_BUS_NAME " on your group buses"), "the empty line shows with buses present");
    }

    // ---- LISTEN ALL: listening, then the report ---------------------------------------------
    setParam (proc, "passage", 6.0f);
    ed->listenAllButton().onClick();
    tick();
    juce::Thread::sleep (600);
    tick();
    ed->refreshNow();
    CHECK (proc.phase() == MixMasterProcessor::P_LISTENING, "phase %d after LISTEN ALL", (int) proc.phase());
    CHECK (ed->listenAllButton().getButtonText().startsWith ("LISTENING") && ed->listenAllButton().getButtonText().endsWith ("/ 6.0 s"),
           "the button reads '%s'", ed->listenAllButton().getButtonText().toRawUTF8());
    shoot (*ed, dir.getChildFile ("panel-listening.png"));
    CHECK (layoutFaults (*ed, "listening") == 0, "the listening layout is broken");
    CHECK (MixMasterEditor::paintedTexts().contains ("LISTENING"), "no row shows LISTENING");

    //  stop early once past the minimum, then let the buses answer
    juce::Thread::sleep ((int) (MixMasterProcessor::kMinS * 1000) + 100);
    tick();
    ed->listenAllButton().onClick();
    for (int i = 0; i < 200 && proc.phase() != MixMasterProcessor::P_DONE; ++i) { juce::Thread::sleep (30); tick(); }
    play (proc, 0.3f);
    ed->refreshNow();
    const auto& rep = proc.lastReport();
    CHECK (proc.phase() == MixMasterProcessor::P_DONE && rep.done && rep.bus.size() == 6, "phase %d, report %d buses",
           (int) proc.phase(), (int) rep.bus.size());
    CHECK (ed->undoButton().isEnabled() && proc.canUndo(), "UNDO LISTEN ALL not offered after one (canUndo %d)", (int) proc.canUndo());
    shoot (*ed, dir.getChildFile ("panel-report.png"));
    CHECK (layoutFaults (*ed, "report") == 0, "the report layout is broken");
    {
        const auto p = MixMasterEditor::paintedTexts();
        //  each report entry's lines are on the row of the bus with that name
        int matched = 0;
        for (const auto& r : rep.bus)
        {
            bool row = false;
            for (const auto& b : proc.buses()) row |= juce::String (b.name) == r.name;
            const juce::String l1 = r.heard ? "IN " + juce::String ((r.inDelta > 0.05f ? "+" : "")) + juce::String (r.inDelta, 1) : juce::String ("NOT HEARD");
            const juce::String l2 = r.outMoved ? "OUT " + juce::String ((r.outDelta > 0.05f ? "+" : "")) + juce::String (r.outDelta, 1) + " dB" : "OUT: " + r.why;
            bool l1Shown = false;
            for (const auto& s : p) l1Shown |= s.startsWith (l1);
            CHECK (row && l1Shown && p.contains (l2), "report for '%s': row %d, '%s' %d, '%s' %d", r.name.toRawUTF8(), (int) row,
                   l1.toRawUTF8(), (int) l1Shown, l2.toRawUTF8(), (int) p.contains (l2));
            matched += row ? 1 : 0;
            std::printf ("    %-11s %-6s %s | %s\n", r.name.toRawUTF8(), r.bus.toRawUTF8(), l1.toRawUTF8(), l2.toRawUTF8());
        }
        CHECK (matched == 6, "%d of 6 report rows matched to buses", matched);
        CHECK (p.contains ("OUT: OUT locked") && p.contains ("OUT: nothing heard") && p.contains ("NOTHING HEARD"),
               "the silent and the locked bus do not say why");
        CHECK (ed->summaryLabel().getText().contains (rep.summary) && rep.summary.isNotEmpty(), "summary '%s'", ed->summaryLabel().getText().toRawUTF8());
        std::printf ("  summary: %s\n", ed->summaryLabel().getText().toRawUTF8());
    }

    // ---- UNDO LISTEN ALL ----------------------------------------------------------------------
    ed->undoButton().onClick();
    tick(); tick();
    ed->refreshNow();
    CHECK (! ed->undoButton().isEnabled() && ! proc.canUndo(), "UNDO still offered after it ran");
    CHECK (ed->summaryFull().contains ("undone"), "after UNDO the summary reads '%s'", ed->summaryFull().toRawUTF8());
    shoot (*ed, dir.getChildFile ("panel-undone.png"));
    CHECK (! MixMasterEditor::paintedTexts().contains ("not in this LISTEN ALL"), "after UNDO every row claims it was not in the LISTEN ALL");
    std::printf ("  UNDO: %s\n", ed->summaryFull().toRawUTF8());

    // ---- a session big enough to scroll, and a MIX file with a long report ----------------------
    {
        std::vector<std::unique_ptr<FakeBus>> more;
        for (int i = 0; i < 14; ++i)
            more.push_back (std::make_unique<FakeBus> (i % 5, "Group " + std::to_string (i + 1) + " with a long track name", 0.0f, -22.0f + (float) i, -20.0f));
        for (auto& b : more) b->tick();
        tick();
        ed->refreshNow();
        const int n = (int) proc.buses().size();
        CHECK (n == 20 && ed->rows().getHeight() == n * MmBusRows::kRowH && ed->rows().getHeight() > ed->listView().getHeight(),
               "%d buses, rows %d px in a %d px view", n, ed->rows().getHeight(), ed->listView().getHeight());
        shoot (*ed, dir.getChildFile ("panel-many.png"));
        CHECK (layoutFaults (*ed, "20 buses") == 0, "a long list breaks the layout");

        //  a MIX file in the temp folder (never the user's): save, then load through the panel
        const auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("mmshot-test.mixalot");
        juce::String saveRep;
        CHECK (proc.saveMix (f, "SHOT TEST MIX", saveRep), "saveMix: %s", saveRep.toRawUTF8());
        for (auto& b : more) b->tick();
        tick();
        CHECK (ed->doLoad (f), "LOAD MIX failed: %s", ed->summaryFull().toRawUTF8());
        for (auto& b : more) b->tick();
        tick();
        ed->refreshNow();
        shoot (*ed, dir.getChildFile ("panel-mixfile.png"));
        CHECK (layoutFaults (*ed, "after LOAD MIX") == 0, "the panel after LOAD MIX is broken");
        const auto p = MixMasterEditor::paintedTexts();
        CHECK (proc.mixName() == "SHOT TEST MIX" && p.contains ("MIX: SHOT TEST MIX"), "the header shows no mix name (mixName '%s')",
               proc.mixName().toRawUTF8());
        const auto full = ed->summaryFull(), shown = ed->summaryLabel().getText();
        std::printf ("  LOAD MIX report (%d characters): %s\n  shown as: %s\n", full.length(), full.toRawUTF8(), shown.replace ("\n", " / ").toRawUTF8());
        const auto flat = shown.replace ("\n", " ");
        CHECK (flat == full || (flat.endsWith (" ...") && full.startsWith (flat.dropLastCharacters (4))),
               "the LOAD MIX report is cut without '...'");
        CHECK (full.length() > 150, "the LOAD MIX report is short (%d) - the test meant a long one", full.length());
        f.deleteFile();
    }
    tick(); tick();
    ed->refreshNow();

    // ---- MASTER mode: EDIT opens the real Bus Strip panel ----------------------------------------
    {
        auto* eb = ed->rows().editButtonFor (realSlot);
        CHECK (eb != nullptr, "no EDIT button for the real bus");
        if (eb != nullptr) eb->onClick();
        tick();
        ed->refreshNow();
        auto* panel = ed->editingPanel();
        CHECK (panel != nullptr && panel->isVisible() && panel->getBounds() == ed->getLocalBounds(), "the Bus Strip panel is not shown full size");
        if (panel != nullptr)
        {
            panel->refreshNow();
            CHECK (panel->status().getText().startsWith ("EDITING Drum Group"), "banner '%s'", panel->status().getText().toRawUTF8());
            CHECK (panel->listenButton().isVisible() && panel->listenButton().getButtonText() == "BACK TO THE MIX"
                   && ! panel->keepButton().isVisible(), "no BACK TO THE MIX on the shown panel");
            shoot (*ed, dir.getChildFile ("panel-edit.png"));
            CHECK (layoutFaults (*panel, "editing the real bus") == 0, "the Bus Strip panel inside the Mix Master is broken");

            //  a knob turned here reaches the real bus
            auto* thr = dynamic_cast<juce::Slider*> (panel->controlFor ("cthr"));
            thr->setValue (-33.0, juce::sendNotificationSync);
            for (int i = 0; i < 4; ++i) tick();
            std::printf ("  MASTER mode: THRESHOLD -33 on the shown panel -> the real bus has %.2f\n", real->currentParams().cthr);
            CHECK (std::abs (real->currentParams().cthr + 33.0f) < 0.05f, "the knob did not reach the bus (%.2f)", real->currentParams().cthr);

            //  BACK TO THE MIX
            panel->listenButton().onClick();
            ed->refreshNow();
            CHECK (ed->editingPanel() == nullptr && proc.editing() == nullptr, "BACK did not return to the list");
            shoot (*ed, dir.getChildFile ("panel-back.png"));
            CHECK (layoutFaults (*ed, "back from editing") == 0, "the list after BACK is broken");
        }

        //  edit again, then the bus goes away: the panel returns to the list by itself
        if (auto* eb2 = ed->rows().editButtonFor (realSlot)) eb2->onClick();
        tick();
        ed->refreshNow();
        CHECK (ed->editingPanel() != nullptr, "EDIT a second time shows nothing");
        real.reset();
        for (int i = 0; i < 3; ++i) tick();
        ed->refreshNow();
        CHECK (ed->editingPanel() == nullptr && proc.editing() == nullptr, "the panel stays on a bus that was removed");
        CHECK (ed->summaryFull().contains ("gone"), "no word that the bus is gone: '%s'", ed->summaryFull().toRawUTF8());
    }

    // ---- THE CHAIN page: every control of the chain and the limiter ------------------------------
    static const char* kSecs[4] = { "HIGH-PASS", "EQ", "GLUE", "LIMITER" };
    std::map<juce::String, double> lumOff, lumOn;
    {
        CHECK (! ed->chainShown() && ed->mixPageButton().getToggleState() && ! ed->chainPageButton().getToggleState()
               && ed->listView().isVisible(), "the panel is not on its MIX page");
        CHECK (ed->mixPageButton().getTooltip().isNotEmpty() && ed->chainPageButton().getTooltip().isNotEmpty()
               && ed->cleanButton().getTooltip().contains ("engineer"), "the page tabs or EXPORT CLEAN have no tooltip");
        ed->chainPageButton().onClick();
        ed->refreshNow();
        CHECK (ed->chainShown() && ! ed->listView().isVisible() && ed->chainPageButton().getToggleState() && ! ed->mixPageButton().getToggleState(),
               "CHAIN does not show the chain page");
        CHECK (ed->listenAllButton().isVisible() && ed->presetCombo().isVisible(), "the bar is gone on the CHAIN page");

        //  every chain parameter and the limiter's has a control, on the page, inside its section
        juce::StringArray ids;
        for (auto* id : MixMasterProcessor::chainIds()) ids.add (MixMasterProcessor::chainParamId (id));
        for (auto* id : { "lim", "ceil", "lgain", "lrel" }) ids.add (id);
        int missing = 0, homeless = 0;
        for (const auto& id : ids)
        {
            auto* c = ed->chainControl (id);
            if (c == nullptr || ! c->isVisible() || c->getParentComponent() != ed || ! ed->getLocalBounds().contains (c->getBounds()))
            { ++missing; std::printf ("  no control for '%s'\n", id.toRawUTF8()); continue; }
            bool inside = false;
            for (auto* t : kSecs) inside |= ed->chainSection (t).contains (c->getBounds());
            if (! inside) { ++homeless; std::printf ("  '%s' at %s is in no section\n", id.toRawUTF8(), c->getBounds().toString().toRawUTF8()); }
            if (auto* tc = dynamic_cast<juce::SettableTooltipClient*> (c); tc == nullptr || tc->getTooltip().isEmpty())
            { ++missing; std::printf ("  '%s' has no tooltip\n", id.toRawUTF8()); }
        }
        CHECK (ids.size() == (int) MixMasterProcessor::chainIds().size() + 4 && missing == 0 && homeless == 0, "%d chain parameters: %d without a control, %d outside the sections",
               ids.size(), missing, homeless);
        //  the sections do not overlap one another, the right column or the summary
        for (int i = 0; i < 4; ++i)
        {
            const auto r = ed->chainSection (kSecs[i]);
            CHECK (! r.isEmpty() && ed->listArea().contains (r), "section %s at %s is not in the list's place", kSecs[i], r.toString().toRawUTF8());
            for (int j = i + 1; j < 4; ++j)
                CHECK (! r.intersects (ed->chainSection (kSecs[j])), "sections %s and %s overlap", kSecs[i], kSecs[j]);
        }
        for (auto* c : { (juce::Component*) &ed->glueMeter(), (juce::Component*) &ed->limiterMeter(), (juce::Component*) &ed->truePeakReadout() })
            CHECK (c->isVisible() && (ed->chainSection ("GLUE").contains (c->getBounds()) || ed->chainSection ("LIMITER").contains (c->getBounds())),
                   "a meter at %s is outside its section", c->getBounds().toString().toRawUTF8());

        //  as it starts: everything off
        play (proc, 0.3f);
        ed->refreshNow();
        shoot (*ed, dir.getChildFile ("panel-chain.png"));
        CHECK (layoutFaults (*ed, "chain, all off") == 0, "the CHAIN page layout is broken");
        CHECK (tooltipless (*ed) == 0, "controls on the CHAIN page without a tooltip");
        {
            const auto p = MixMasterEditor::paintedTexts();
            CHECK (p.contains ("HIGH-PASS") && p.contains ("GLUE") && p.contains ("LIMITER") && p.contains ("1  LOW") && p.contains ("4  HIGH")
                   && p.contains ("SIGNAL FLOW"), "the CHAIN page's titles are not painted");
            juce::String lat;
            for (const auto& s : p) if (s.startsWith ("LATENCY ")) lat = s;
            std::printf ("  %s\n", lat.toRawUTF8());
            CHECK (lat.startsWith ("LATENCY " + juce::String (proc.limiterLatency()) + " SAMPLES") && lat.contains ("THE SAME ON OR OFF"),
                   "the latency is not stated: '%s'", lat.toRawUTF8());
            CHECK (! p.contains ("No bus in this session - put " MX_BUS_NAME " on your group buses") && ! p.contains ("AFTER LISTEN ALL"),
                   "the bus list shows through the CHAIN page");
        }
        CHECK (! ed->glueMeter().on && ! ed->limiterMeter().on && ed->glueMeter().valueText() == "off", "the meters are live with their blocks off");
        CHECK (! ed->chainControl ("m_cthr")->isEnabled() && ! ed->chainControl ("ceil")->isEnabled() && ed->chainControl ("lim")->isEnabled(),
               "a block that is off keeps its knobs live, or its switch is dead");
        {
            const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), false, 1.0f);
            for (auto* t : kSecs) lumOff[t] = luminance (img, ed->chainSection (t));
        }

        //  everything on, the limiter driven: the meters move, the true peak stays under the ceiling
        setParam (proc, "m_hpfs", 2.0f); setParam (proc, "m_hpf", 25.0f);
        setParam (proc, "m_eq", 1.0f); setParam (proc, "m_b1t", 1.0f); setParam (proc, "m_b2g", -2.0f); setParam (proc, "m_b3g", 1.5f);
        setParam (proc, "m_comp", 1.0f); setParam (proc, "m_cthr", -20.0f);
        setParam (proc, "lim", 1.0f); setParam (proc, "lgain", 12.0f); setParam (proc, "ceil", -1.0f);
        play (proc, 0.9f);
        ed->refreshNow();
        auto* b1 = dynamic_cast<juce::TextButton*> (ed->chainControl ("m_b1t"));
        auto* hs = dynamic_cast<juce::TextButton*> (ed->chainControl ("m_hpfs"));
        CHECK (b1 != nullptr && b1->getButtonText() == "BELL" && hs != nullptr && hs->getButtonText() == "24 dB", "the switches read '%s' / '%s'",
               b1 ? b1->getButtonText().toRawUTF8() : "", hs ? hs->getButtonText().toRawUTF8() : "");
        hs->onClick();
        CHECK (proc.apvts.getRawParameterValue ("m_hpfs")->load() < 0.5f && hs->getButtonText() == "OFF", "the slope does not step to OFF");
        hs->onClick(); hs->onClick();
        CHECK (juce::roundToInt (proc.apvts.getRawParameterValue ("m_hpfs")->load()) == 2, "the slope does not step back to 24 dB");
        std::printf ("  chain on: glue %s, limiter %s, %s (%s); proc GR %.2f / %.2f, TP %.2f dBTP\n", ed->glueMeter().valueText().toRawUTF8(),
                     ed->limiterMeter().valueText().toRawUTF8(), ed->truePeakReadout().value.toRawUTF8(), ed->truePeakReadout().sub.toRawUTF8(),
                     proc.glueGrDb(), proc.limiterGrDb(), proc.truePeakOutDb());
        CHECK (ed->glueMeter().on && ed->glueMeter().db < -0.5f, "the glue meter shows nothing (%.2f)", ed->glueMeter().db);
        CHECK (ed->limiterMeter().on && ed->limiterMeter().db < -0.5f, "the limiter meter shows nothing (%.2f)", ed->limiterMeter().db);
        CHECK (ed->truePeakReadout().value.endsWith (" dBTP") && proc.truePeakOutDb() <= -0.9f && ed->truePeakReadout().sub == "CEILING -1.0 dBTP",
               "the true peak reads '%s' / '%s' (%.2f)", ed->truePeakReadout().value.toRawUTF8(), ed->truePeakReadout().sub.toRawUTF8(), proc.truePeakOutDb());
        CHECK (ed->chainControl ("m_cthr")->isEnabled() && ed->chainControl ("ceil")->isEnabled(), "the knobs stay dead with their blocks on");
        {
            //  MASTER OUT reads what leaves the master: after the limiter, its peak at the ceiling
            const float outDb = 20.0f * std::log10 (juce::jmax (1.0e-6f, ed->outMeters().out));
            std::printf ("  MASTER OUT meter: peak %.2f dBFS (ceiling -1.0 dBTP, true peak %.2f), M %.1f S %.1f LUFS\n", outDb, proc.truePeakOutDb(),
                         ed->outMeters().lufsM, ed->outMeters().lufsS);
            CHECK (outDb <= -0.95f && outDb >= -2.5f, "the OUT meter reads %.2f dBFS with the limiter pushed to a -1.0 dBTP ceiling", outDb);
            CHECK (outDb <= proc.truePeakOutDb() + 0.05f, "the OUT meter's sample peak %.2f is above the true peak %.2f", outDb, proc.truePeakOutDb());
            CHECK (ed->outMeters().lufsS > -30.0f && ed->outMeters().lufsM > -30.0f, "the mix loudness reads nothing");
        }
        shoot (*ed, dir.getChildFile ("panel-chain-on.png"));
        CHECK (layoutFaults (*ed, "chain, all on") == 0, "the CHAIN page with everything on is broken");
        {
            const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), false, 1.0f);
            for (auto* t : kSecs)
            {
                lumOn[t] = luminance (img, ed->chainSection (t));
                std::printf ("  %-9s brightness on %.1f, off %.1f\n", t, lumOn[t], lumOff[t]);
                CHECK (lumOff[t] < 0.85 * lumOn[t], "%s is not dimmed when its block is off", t);
            }
        }
    }

    // ---- EXPORT CLEAN ------------------------------------------------------------------------------
    {
        CHECK (! proc.exportClean() && ! ed->cleanButton().getToggleState(), "EXPORT CLEAN is on before it was pressed");
        const double thrBefore = dynamic_cast<juce::Slider*> (ed->chainControl ("m_cthr"))->getValue();
        ed->cleanButton().setToggleState (true, juce::sendNotificationSync);       // as a click does
        tick();
        play (proc, 0.5f);
        tick();
        ed->refreshNow();
        CHECK (proc.exportClean(), "the EXPORT CLEAN button does not reach the parameter");
        CHECK (fb[0]->link.exportClean() && fb[4]->link.exportClean(), "the buses on the link are not told to be clean");
        CHECK (! ed->listenAllButton().isEnabled(), "LISTEN ALL stays live with EXPORT CLEAN on");
        const auto shown = ed->summaryLabel().getText();
        const auto lines = juce::StringArray::fromLines (shown);
        std::printf ("  EXPORT CLEAN summary:\n    %s\n    %s\n", lines[0].toRawUTF8(), lines[1].toRawUTF8());
        CHECK (lines.size() == 2 && lines[0] == MixMasterEditor::cleanBanner() && lines[1] == MixMasterEditor::cleanListenReason(),
               "the summary line does not say what EXPORT CLEAN does and why LISTEN ALL is off: '%s'", shown.toRawUTF8());
        CHECK (MixMasterEditor::cleanBanner().contains ("every bus is out but INPUT and OUT") && MixMasterEditor::cleanBanner().contains ("engineer"),
               "the banner's words");
        auto* thr = dynamic_cast<juce::Slider*> (ed->chainControl ("m_cthr"));
        int live = 0;
        for (const auto& kv : { "m_hpf", "m_hpfs", "m_eq", "m_b2g", "m_b1t", "m_comp", "m_cthr", "m_cauto", "lim", "ceil", "lgain", "lrel" })
            if (ed->chainControl (kv)->isEnabled()) { ++live; std::printf ("  live under EXPORT CLEAN: %s\n", kv); }
        CHECK (live == 0, "%d chain controls stay live under EXPORT CLEAN", live);
        CHECK (thr->getValue() == thrBefore && thr->isVisible(), "the glue threshold lost its value (%.2f, was %.2f)", thr->getValue(), thrBefore);
        CHECK (! ed->glueMeter().on && ! ed->limiterMeter().on && ed->truePeakReadout().sub.contains ("EXPORT CLEAN"),
               "the meters do not say the chain is out ('%s')", ed->truePeakReadout().sub.toRawUTF8());
        shoot (*ed, dir.getChildFile ("panel-chain-clean.png"));
        //  the switches that hold ON are drawn out - unlit grey steel
        std::vector<std::pair<juce::String, juce::TextButton*>> held;
        {
            const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), false, 1.0f);
            for (const char* id : { "m_hpfs", "m_eq", "m_comp", "m_cauto", "lim" })
                if (auto* tb = dynamic_cast<juce::TextButton*> (ed->chainControl (id)); tb != nullptr && tb->isVisible() && tb->getToggleState())
                {
                    const float s = faceSaturation (img, tb->getBounds());
                    std::printf ("  EXPORT CLEAN: switch %-7s holds ON, face saturation %.2f\n", id, s);
                    CHECK (s < 0.25f, "the %s switch is drawn lit under EXPORT CLEAN (saturation %.2f)", id, s);
                    held.push_back ({ id, tb });
                }
            CHECK (held.size() == 5, "%d of 5 chain switches hold ON", (int) held.size());
            const float cs = faceSaturation (img, ed->cleanButton().getBounds());
            CHECK (cs > 0.35f, "the EXPORT CLEAN button is not lit (saturation %.2f)", cs);
        }
        CHECK (layoutFaults (*ed, "chain, EXPORT CLEAN") == 0, "the CHAIN page under EXPORT CLEAN is broken");
        CHECK (MixMasterEditor::paintedTexts().contains ("OUT - EXPORT CLEAN") && MixMasterEditor::paintedTexts().contains ("EXPORT CLEAN"),
               "the sections do not say they are out");
        {
            const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), false, 1.0f);
            for (auto* t : kSecs)
            {
                const double l = luminance (img, ed->chainSection (t));
                std::printf ("  %-9s brightness clean %.1f (on %.1f)\n", t, l, lumOn[t]);
                CHECK (l < 0.85 * lumOn[t], "%s is not dimmed under EXPORT CLEAN", t);
            }
        }
        //  LISTEN ALL refuses
        ed->listenAllButton().onClick();
        tick();
        CHECK (proc.phase() != MixMasterProcessor::P_LISTENING, "LISTEN ALL started under EXPORT CLEAN");

        //  the MIX page under EXPORT CLEAN: the same banner, the list, no chain
        ed->mixPageButton().onClick();
        ed->refreshNow();
        CHECK (! ed->chainShown() && ed->listView().isVisible() && ! ed->chainControl ("m_cthr")->isVisible(), "MIX does not return to the list");
        CHECK (ed->summaryLabel().getText() == shown, "the MIX page does not carry the EXPORT CLEAN banner");
        shoot (*ed, dir.getChildFile ("panel-clean.png"));
        CHECK (layoutFaults (*ed, "MIX, EXPORT CLEAN") == 0, "the MIX page under EXPORT CLEAN is broken");

        //  off again
        ed->cleanButton().setToggleState (false, juce::sendNotificationSync);
        tick();
        play (proc, 0.3f);
        tick();
        ed->refreshNow();
        CHECK (! proc.exportClean() && ! fb[0]->link.exportClean() && ed->listenAllButton().isEnabled()
               && ! ed->summaryLabel().getText().startsWith ("EXPORT CLEAN"), "EXPORT CLEAN does not switch off cleanly");
        {
            //  the chain's switches light again
            ed->chainPageButton().onClick();
            ed->refreshNow();
            const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), false, 1.0f);
            for (auto& [id, tb] : held)
            {
                const float s = faceSaturation (img, tb->getBounds());
                std::printf ("  EXPORT CLEAN off: switch %-7s saturation %.2f\n", id.toRawUTF8(), s);
                CHECK (tb->getToggleState() && tb->isEnabled() && s > 0.35f, "the %s switch does not light again (saturation %.2f)", id.toRawUTF8(), s);
            }
            shoot (*ed, dir.getChildFile ("panel-chain-after-clean.png"));
            CHECK (layoutFaults (*ed, "chain, EXPORT CLEAN off again") == 0, "the CHAIN page after EXPORT CLEAN is broken");
            ed->mixPageButton().onClick();
            ed->refreshNow();
        }
        //  the chain back to its defaults (everything off) for what follows
        for (auto* id : { "m_hpfs", "m_eq", "m_comp", "lim", "lgain" }) setParam (proc, id, 0.0f);
        play (proc, 0.3f);
        ed->refreshNow();
    }

    // ---- a second Mix Master: shows the buses, cannot run LISTEN ALL ---------------------------
    {
        MixMasterProcessor q;
        prep (q);
        tick();
        q.serviceNow();
        std::unique_ptr<juce::AudioProcessorEditor> qe (q.createEditor());
        auto* qed = dynamic_cast<MixMasterEditor*> (qe.get());
        qed->refreshNow();
        CHECK (! q.isMaster(), "the second Mix Master took the role");
        CHECK (! qed->listenAllButton().isEnabled(), "LISTEN ALL enabled on a second Mix Master");
        CHECK (qed->roleLamp().label == "ANOTHER MASTER HOLDS THE ROLE", "role '%s'", qed->roleLamp().label.toRawUTF8());
        shoot (*qed, dir.getChildFile ("panel-second.png"));
        CHECK (layoutFaults (*qed, "second master") == 0, "the second master's layout is broken");
        qed->listenAllButton().onClick();
        q.serviceNow();
        CHECK (q.phase() == MixMasterProcessor::P_IDLE, "a second Mix Master started LISTEN ALL");
    }

    shoot (*ed, dir.getChildFile ("panel-2x.png"), 2.0f);
    std::printf ("\n%d checks - %s\n  wrote %s\n", checks, failures == 0 ? "ALL CLEAR" : "FAILURES",
                 dir.getFullPathName().toRawUTF8());
    return failures == 0 ? 0 : 1;
}
