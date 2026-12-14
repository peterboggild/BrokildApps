// RITE OF PASSAGE 2 — the processor and the panel, with no DAW. Renders the real editor to PNGs and checks:
//   - a host's loop (with time signature and last bar start) becomes the transition, bars numbered as the host's
//   - the saved state comes back the same
//   - drawing on a row with the mouse sets that effect's range, snapped to beats, and switches it on
//   - the panel's controls stay inside the window
//
//   rite2shot <out-dir>

#include <JuceHeader.h>

#include "../src/Processor.h"
#include "../src/Editor.h"

static int failures = 0, checks = 0;
#define CHECK(cond, ...) do { ++checks; if (!(cond)) { ++failures; \
    std::printf ("FAIL @%d: ", __LINE__); std::printf (__VA_ARGS__); std::printf ("\n"); } } while (0)

namespace
{
    struct Head : juce::AudioPlayHead
    {
        double ppq = 0.0, loopA = 16.0, loopB = 32.0, lastBar = 0.0; int num = 4, den = 4; bool loop = true, playing = true;
        juce::Optional<PositionInfo> getPosition() const override
        {
            PositionInfo p;
            p.setBpm (120.0); p.setPpqPosition (ppq); p.setIsPlaying (playing);
            p.setTimeSignature (TimeSignature { num, den });
            p.setPpqPositionOfLastBarStart (lastBar);
            if (loop) { p.setLoopPoints (LoopPoints { loopA, loopB }); p.setIsLooping (true); }
            return p;
        }
    };

    void shoot (juce::Component& c, const juce::File& out)
    {
        const auto img = c.createComponentSnapshot (c.getLocalBounds(), false, 1.0f);
        out.deleteFile();
        juce::FileOutputStream os (out);
        juce::PNGImageFormat png;
        png.writeImageToStream (img, os);
        std::printf ("  wrote %s (%d x %d)\n", out.getFileName().toRawUTF8(), img.getWidth(), img.getHeight());
    }

    void block (Rite2Processor& p, Head& h, int n = 512)
    {
        juce::AudioBuffer<float> b (2, n); b.clear();
        for (int i = 0; i < n; ++i) b.setSample (0, i, 0.3f * std::sin (0.05f * i)), b.setSample (1, i, 0.3f * std::sin (0.05f * i));
        juce::MidiBuffer m;
        p.processBlock (b, m);
        h.ppq += n * 120.0 / 60.0 / 48000.0;
    }

    juce::MouseEvent ev (juce::Component& c, juce::Point<int> pos, juce::Point<int> down, int clicks = 1, bool dragged = false)
    {
        return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), pos.toFloat(),
                                 juce::ModifierKeys (juce::ModifierKeys::leftButtonModifier), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                 &c, &c, juce::Time::getCurrentTime(), down.toFloat(), juce::Time::getCurrentTime(), clicks, dragged);
    }
    int row (const char* id) { for (int i = 0; i < rite2::kNumFx; ++i) if (! std::strcmp (rite2::kFxIds[i], id)) return i; return -1; }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::File out (argc > 1 ? juce::String (argv[1]) : juce::File::getCurrentWorkingDirectory().getFullPathName());
    out.createDirectory();

    // ---- the empty panel: no loop seen yet
    {
        Rite2Processor p;
        p.prepareToPlay (48000.0, 512);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        shoot (*ed, out.getChildFile ("rite2-empty.png"));
    }

    // ---- a loop from the host: bars 5-9 in 4/4
    Rite2Processor p;
    p.prepareToPlay (48000.0, 512);
    Head h; h.ppq = 20.0; h.lastBar = 20.0;
    p.setPlayHead (&h);
    block (p, h);
    auto iv = p.engine.interval();
    CHECK (iv.start == 16.0 && iv.end == 32.0, "the host's loop is the transition (%.2f-%.2f)", iv.start, iv.end);
    CHECK (std::abs (iv.barAt (iv.start) - 5.0) < 1e-9 && std::abs (iv.barAt (iv.end) - 9.0) < 1e-9, "bars 5 to 9");
    // a loop in 6/8 whose bar lines are not at zero
    {
        Rite2Processor q; q.prepareToPlay (48000.0, 512);
        Head h2; h2.num = 6; h2.den = 8; h2.loopA = 4.0; h2.loopB = 10.0; h2.ppq = 5.0; h2.lastBar = 4.0;
        q.setPlayHead (&h2); block (q, h2);
        const auto i2 = q.engine.interval();
        CHECK (i2.num == 6 && i2.den == 8 && std::abs (i2.unit() - 0.5) < 1e-12 && std::abs (i2.barAt (4.0) - 2.0) < 1e-9 && std::abs (i2.barAt (10.0) - 4.0) < 1e-9,
               "6/8: an eighth a beat, three quarters a bar, the host's bar line at 4.0 is bar 2 (bar at 4.0 = %.4f)", i2.barAt (4.0));
    }

    // ---- the panel, with three effects on
    std::unique_ptr<juce::AudioProcessorEditor> base (p.createEditor());
    auto* ed = dynamic_cast<Rite2Editor*> (base.get());
    CHECK (ed != nullptr, "the editor");
    auto& e = p.engine;
    const int climb = row ("climb"), tape = row ("tape"), gap = row ("gap");
    e.fx[(size_t) climb].on = true; e.fx[(size_t) climb].A[1] = 18000.0f; e.fx[(size_t) climb].B[1] = 300.0f;
    e.fx[(size_t) tape].on = true; e.fx[(size_t) tape].from = 8.0; e.fx[(size_t) tape].to = 16.0;
    e.fx[(size_t) gap].on = true; e.fx[(size_t) gap].from = 15.0; e.fx[(size_t) gap].to = 16.0;
    ed->select (climb); ed->setEditingEnd (true);
    h.ppq = 23.0; block (p, h);
    shoot (*ed, out.getChildFile ("rite2-transition.png"));

    // every control inside the window
    for (auto* c : ed->getChildren())
        CHECK (ed->getLocalBounds().contains (c->getBounds()), "a control outside the window: %s", c->getName().toRawUTF8());

    // ---- drawing on a row with the mouse: SWIRL from beat 2 to beat 9 of the transition (snapped)
    {
        const int sw = row ("swirl");
        const auto ra = ed->rowArea (sw);
        const int xa = ed->relToX (2.1), xb = ed->relToX (8.9), y = ra.getCentreY();
        ed->mouseDown (ev (*ed, { xa, y }, { xa, y }));
        ed->mouseDrag (ev (*ed, { (xa + xb) / 2, y }, { xa, y }, 1, true));
        ed->mouseDrag (ev (*ed, { xb, y }, { xa, y }, 1, true));
        ed->mouseUp (ev (*ed, { xb, y }, { xa, y }, 1, true));
        const auto& f = e.fx[(size_t) sw];
        CHECK (f.on && f.from == 2.0 && f.to == 9.0, "drawn: on, beats 2 to 9 (%d, %.3f-%.3f)", (int) f.on, f.from, f.to);
        CHECK (ed->selected() == sw, "and selected");
        // its right edge dragged to beat 12
        const int x9 = ed->relToX (9.0), x12 = ed->relToX (12.0);
        ed->mouseDown (ev (*ed, { x9, y }, { x9, y }));
        ed->mouseDrag (ev (*ed, { x12, y }, { x9, y }, 1, true));
        ed->mouseUp (ev (*ed, { x12, y }, { x9, y }, 1, true));
        CHECK (f.from == 2.0 && f.to == 12.0, "its end dragged to beat 12 (%.3f-%.3f)", f.from, f.to);
        // moved by its middle, 3 beats later
        const int xm = ed->relToX (6.0), xm2 = ed->relToX (9.0);
        ed->mouseDown (ev (*ed, { xm, y }, { xm, y }));
        ed->mouseDrag (ev (*ed, { xm2, y }, { xm, y }, 1, true));
        ed->mouseUp (ev (*ed, { xm2, y }, { xm, y }, 1, true));
        CHECK (f.from == 5.0 && f.to == 15.0, "moved 3 beats later (%.3f-%.3f)", f.from, f.to);
        // its lamp switches it off and on
        const auto lc = ed->lampArea (sw).getCentre();
        ed->mouseDown (ev (*ed, lc, lc)); ed->mouseUp (ev (*ed, lc, lc));
        CHECK (! f.on, "the lamp switches it off");
        ed->mouseDown (ev (*ed, lc, lc)); ed->mouseUp (ev (*ed, lc, lc));
        CHECK (f.on, "and on");
    }
    shoot (*ed, out.getChildFile ("rite2-drawn.png"));

    // ---- the state comes back the same
    {
        const auto saved = p.stateXml();
        juce::MemoryBlock mb; p.getStateInformation (mb);
        Rite2Processor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
        CHECK (q.stateXml() == saved, "the state round-trips");
        CHECK (q.engine.fx[(size_t) climb].B[1] == 300.0f && q.engine.interval().end == 32.0, "with the effects' states and the transition");
    }

    std::printf ("%d checks, %d failed\n", checks, failures);
    std::printf (failures ? "FAILURES\n" : "ALL CLEAR\n");
    return failures ? 1 : 0;
}
