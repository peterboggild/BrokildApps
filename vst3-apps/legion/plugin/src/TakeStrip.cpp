#include "TakeStrip.h"

using namespace hull;

TakeStrip::TakeStrip (LegionProcessor& p) : proc (p)
{
    openKey.setTooltip ("Open a recorded vocal: WAV, AIFF, FLAC, OGG or MP3. You can also drop the file on the window.");
    playKey.setTooltip ("Play the take round and round, or stop. The space bar does the same.");
    saveKey.setTooltip ("Save the whole take as it sounds now, as a 24-bit WAV that lines up with the original.");
    for (auto* b : { &openKey, &playKey, &saveKey }) { addAndMakeVisible (*b); b->setWantsKeyboardFocus (false); }
    openKey.onClick = [this] { choose(); };
    playKey.onClick = [this] { toggle(); };
    saveKey.onClick = [this] { save(); };
    say ("Open a take, or drop one here. With no take open, Legion listens to the microphone.");
    refresh();
}

TakeStrip::~TakeStrip() = default;

void TakeStrip::say (const juce::String& t, bool b) { text = t; bad = b; repaint(); }

void TakeStrip::resized()
{
    auto r = getLocalBounds().reduced (16, 14);
    openKey.setBounds (r.removeFromLeft (110)); r.removeFromLeft (6);
    playKey.setBounds (r.removeFromLeft (76));  r.removeFromLeft (12);
    saveKey.setBounds (r.removeFromRight (92)); r.removeFromRight (12);
    wave = r;
}

void TakeStrip::open (const juce::File& f)
{
    const auto err = proc.take.open (f);
    if (err.isNotEmpty()) { say (err, true); return; }
    const auto& b = proc.take.original(); const int w = 900, n = b.getNumSamples();
    shape.assign ((size_t) w, 0.0f);
    for (int i = 0; i < w; ++i)
    {
        const int a = (int) ((juce::int64) n * i / w), e = (int) ((juce::int64) n * (i + 1) / w);
        shape[(size_t) i] = b.getMagnitude (0, a, juce::jmax (1, juce::jmin (n - a, e - a)));
    }
    const float top = juce::jmax (1.0e-4f, *std::max_element (shape.begin(), shape.end()));
    for (auto& s : shape) s = std::pow (s / top, 0.7f);
    say ({}); refresh();
}

void TakeStrip::choose()
{
    chooser = std::make_unique<juce::FileChooser> ("Open a take", proc.take.where(), "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this] (const juce::FileChooser& c) { if (c.getResult().existsAsFile()) open (c.getResult()); });
}

void TakeStrip::toggle() { if (proc.take.loaded()) { proc.take.play (! proc.take.isPlaying()); refresh(); } }

void TakeStrip::save()
{
    if (saver != nullptr) { saver->signalThreadShouldExit(); return; }
    if (! proc.take.loaded()) return;
    const auto start = proc.take.where().getSiblingFile (proc.take.name() + " (Legion).wav").getNonexistentSibling();
    chooser = std::make_unique<juce::FileChooser> ("Save with Legion", start, "*.wav");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting,
        [this] (const juce::FileChooser& c)
        {
            auto f = c.getResult();
            if (f == juce::File()) return;
            f = f.withFileExtension ("wav");
            if (f == proc.take.where()) { say ("That is the take itself. Choose another name, so the original is kept.", true); return; }
            //  a second Legion with the same settings does the work, so this one can go on playing
            saver = std::make_unique<Saver>();
            saver->with = std::make_unique<LegionProcessor>();
            juce::MemoryBlock m; proc.getStateInformation (m);
            saver->with->setStateInformation (m.getData(), (int) m.getSize());
            saver->in.makeCopyOf (proc.take.original()); saver->rate = proc.take.originalRate(); saver->to = f;
            saver->startThread();
        });
}

void TakeStrip::Saver::run()
{
    error = LegionProcessor::render (*with, in, rate, to, [this] (double d) { done.store (d); return ! threadShouldExit(); });
    finished.store (true);
}

void TakeStrip::refresh()
{
    const bool has = proc.take.loaded(), going = proc.take.isPlaying();
    playKey.setEnabled (has); playKey.setToggleState (going, juce::dontSendNotification); playKey.setButtonText (going ? "STOP" : "PLAY");
    saveKey.setEnabled (has); saveKey.setButtonText (saver != nullptr ? "CANCEL" : "SAVE");
    if (saver != nullptr && saver->finished.load())
    {
        const auto e = saver->error; const auto f = saver->to;
        saver.reset();
        if (e == "stopped") say ("Not saved."); else if (e.isNotEmpty()) say (e, true); else say ("Saved: " + f.getFullPathName());
    }
    repaint();
}

void TakeStrip::mouseDown (const juce::MouseEvent& e)
{
    if (proc.take.loaded() && wave.contains (e.getMouseDownPosition())) { proc.take.seek ((double) (e.x - wave.getX()) / wave.getWidth()); repaint(); }
}

void TakeStrip::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    g.setGradientFill ({ kGun, 0, 0, kBlack, 0, r.getBottom(), false }); g.fillRect (r);
    g.setColour (kGreen.withAlpha (0.5f)); g.fillRect (0.0f, 0.0f, r.getWidth(), 1.0f);

    const auto w = wave.toFloat();
    g.setColour (juce::Colour (0xff030805)); g.fillPath (cutCorners (w, 6.0f));
    g.setColour (kSteel.withAlpha (0.45f)); g.strokePath (cutCorners (w, 6.0f), juce::PathStrokeType (1.0f));
    const double at = saver != nullptr ? saver->done.load() : proc.take.position();
    if (! shape.empty())
        for (float x = w.getX() + 4; x < w.getRight() - 4; x += 3.0f)
        {
            const double t = (x - w.getX()) / w.getWidth();
            const float h = juce::jmax (1.0f, shape[(size_t) (t * (shape.size() - 1))] * (w.getHeight() - 8.0f));
            g.setColour (t < at ? kGreen : kDeep); g.fillRect (x, w.getCentreY() - h * 0.5f, 2.0f, h);
        }
    juce::String s = text;
    if (saver != nullptr) s = "Saving, " + juce::String (juce::roundToInt (100.0 * at)) + " %";
    else if (s.isEmpty() && proc.take.loaded())
    {
        auto t = [] (double v) { const int k = (int) v; return juce::String (k / 60) + ":" + juce::String (k % 60).paddedLeft ('0', 2); };
        s = proc.take.name() + "   " + t (at * proc.take.seconds()) + " / " + t (proc.take.seconds());
    }
    if (s.isNotEmpty())
    {
        g.setFont (font (13.5f, true)); const float tw = juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), s) + 14.0f;
        const auto box = juce::Rectangle<float> (w.getX() + 6, w.getCentreY() - 9, juce::jmin (tw, w.getWidth() - 12), 18);
        g.setColour (kBlack.withAlpha (0.93f)); g.fillRoundedRectangle (box, 3.0f);
        g.setColour (bad ? kLaser.brighter (0.4f) : kInk); g.drawText (s, box.reduced (6, 0), juce::Justification::centredLeft);
    }
}
