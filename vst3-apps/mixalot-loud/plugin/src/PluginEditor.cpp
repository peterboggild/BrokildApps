#include "PluginEditor.h"
#include "../../../shared/MixalotNames.h"
#include "../../../shared/MixalotTitle.h"
using namespace loud;

namespace
{
    constexpr float kFrom = 20.0f, kTo = 20480.0f;
    float hz (int i) { return 20.0f * std::pow (2.0f, (float) i / 24.0f); }
    juce::String oneDb (float v) { return v < -99.0f ? juce::String ("--") : juce::String (v, 1); }
}

LoudEditor::LoudEditor (LoudProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&look);
    addToggle (eqOn, "eqon", "ON", kRef, "Match EQ on or off: the colour of a reference");
    addToggle (linear, "linear", "LINEAR PHASE", kRef, "Moves no part of the sound in time against the rest, but the plug-in is 85 ms later. Off: no extra delay");
    addToggle (maxOn, "maxon", "ON", kHot, "The maximiser on or off: louder, and nothing over the ceiling");
    addToggle (bypass, "bypass", "BYPASS", kDim, "The whole plug-in off: what comes in goes out, exactly as late as when it is on");
    addKnob (amount, "amount", "AMOUNT", kRef, "How much of the way to the reference's colour");
    addKnob (smooth, "smooth", "SMOOTHING", kRef, "How broad the EQ curve is: wide follows the song's balance, narrow its details too");
    addKnob (boost, "boost", "MAX BOOST", kRef, "No part is raised by more than this");
    addKnob (cut, "cut", "MAX CUT", kRef, "No part is lowered by more than this");
    addKnob (gain, "gain", "GAIN", kHot, "How much louder it goes into the maximiser");
    addKnob (ceiling, "ceil", "CEILING", kHot, "No true peak comes over this (the peaks between the samples count too)");
    addKnob (speed, "speed", "SPEED", kHot, "How quickly it lets go again: slow is calm, quick is louder");

    addButton (learnSide, "LEARN SIDECHAIN", "Send a reference song to this plug-in's sidechain input, press, and play it. Press again to stop",
               [this] { if (proc.learning (LoudProcessor::REF)) say (proc.stopLearning (LoudProcessor::REF)); else { proc.startLearning (LoudProcessor::REF); say ("Learning the reference: play it into the sidechain"); } refresh(); });
    addButton (openFile, "OPEN FILE...", "The reference from an audio file (WAV, AIFF, FLAC, MP3, OGG). A file can also be dropped on the panel", [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("A finished song to match", juce::File(), "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& c) { if (c.getResult().existsAsFile()) { proc.learnFile (c.getResult()); refresh(); } });
    });
    addButton (clearRef, "CLEAR", "Forget the reference", [this] { proc.setLearned (LoudProcessor::REF, {}); refresh(); });
    addButton (learnSrc, "LEARN", "Press and play your song: what comes into this plug-in is learned. Press again to stop",
               [this] { if (proc.learning (LoudProcessor::SRC)) say (proc.stopLearning (LoudProcessor::SRC)); else { proc.startLearning (LoudProcessor::SRC); say ("Learning the source: play your song"); } refresh(); });
    addButton (clearSrc, "CLEAR", "Forget the source", [this] { proc.setLearned (LoudProcessor::SRC, {}); refresh(); });
    addButton (asLoud, "AS LOUD AS THE REFERENCE", "Sets GAIN from what was learned: how much louder the reference is than the source", [this] { say (proc.asLoudAsReference()); });
    addButton (again, "RESET", "Measure the whole song's loudness from here", [this] { proc.restartLoudness(); });
    addButton (presets, "PRESETS", "Settings for the maximiser to start from (Match EQ stays as it is)", [this]
    {
        juce::PopupMenu menu; menu.setLookAndFeel (&look); int n = 0;
        for (const auto& p : LoudProcessor::presets()) menu.addItem (++n, juce::String (p.name) + "  -  " + p.hint);
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (presets), [this] (int k) { if (k > 0) { const auto& p = LoudProcessor::presets()[(size_t) k - 1]; proc.loadPreset (p); say (juce::String (p.name) + ": " + p.hint); refresh(); } });
    });
    for (int i = 0; i < 3; ++i)
    {
        static const char* names[] = { "CLEAN", "PUNCH", "LOUD" };
        static const char* tip[] = { "Rides the level, touches the hits the least", "The hits keep their snap", "Quick, and rounds the tips: the loudest" };
        addButton (chars[i], names[i], tip[i], [this, i] { proc.setParam ("char", (float) i); refresh(); });
        chars[i].setColour (juce::TextButton::buttonOnColourId, kHot);
    }
    learnSide.setColour (juce::TextButton::buttonOnColourId, kRef);
    learnSrc.setColour (juce::TextButton::buttonOnColourId, kSrc);
    setSize (kW, kH);
    refresh();
    startTimerHz (25);
}

LoudEditor::~LoudEditor() { stopTimer(); setLookAndFeel (nullptr); }

void LoudEditor::addKnob (Knob& k, const char* id, const char* name, juce::Colour c, const char* tip)
{
    k.slider.setSliderStyle (juce::Slider::RotaryVerticalDrag);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 86, 18);
    k.slider.setColour (juce::Slider::rotarySliderFillColourId, c);
    k.slider.setTooltip (juce::String (tip) + ". Double-click: back to its default");
    k.att = std::make_unique<APVTS::SliderAttachment> (proc.apvts, id, k.slider);
    auto* prm = proc.apvts.getParameter (id);
    k.slider.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
    k.label.setText (name, juce::dontSendNotification);
    k.label.setFont (mono (11.0f));
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setColour (juce::Label::textColourId, kInk);
    k.label.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (k.slider); addAndMakeVisible (k.label);
}

void LoudEditor::addToggle (Toggle& t, const char* id, const char* name, juce::Colour c, const char* tip)
{
    t.button.setButtonText (name);
    t.button.setClickingTogglesState (true);
    t.button.setColour (juce::TextButton::buttonOnColourId, c);
    t.button.setTooltip (tip);
    t.att = std::make_unique<APVTS::ButtonAttachment> (proc.apvts, id, t.button);
    addAndMakeVisible (t.button);
}

void LoudEditor::addButton (juce::TextButton& b, const char* name, const char* tip, std::function<void()> f)
{
    b.setButtonText (name); b.setTooltip (tip); b.onClick = std::move (f);
    addAndMakeVisible (b);
}

void LoudEditor::resized()
{
    eqR = { 12, 66, 602, 482 }; maxR = { 624, 66, 236, 482 }; outR = { 870, 66, 158, 482 };
    bypass.button.setBounds (kW - 112, 15, 98, 28); presets.setBounds (kW - 216, 15, 98, 28);

    eqOn.button.setBounds (eqR.getX() + 106, eqR.getY() + 8, 48, 24);
    linear.button.setBounds (eqR.getRight() - 132, eqR.getY() + 8, 120, 24);
    graphR = { eqR.getX() + 12, eqR.getY() + 42, eqR.getWidth() - 24, 204 };
    refR = { graphR.getX(), graphR.getBottom() + 10, graphR.getWidth(), 34 };
    srcR = refR.translated (0, 40);
    clearRef.setBounds (refR.getRight() - 64, refR.getY() + 4, 58, 26);
    openFile.setBounds (clearRef.getX() - 104, refR.getY() + 4, 98, 26);
    learnSide.setBounds (openFile.getX() - 138, refR.getY() + 4, 132, 26);
    clearSrc.setBounds (srcR.getRight() - 64, srcR.getY() + 4, 58, 26);
    learnSrc.setBounds (learnSide.getX(), srcR.getY() + 4, 132, 26);

    auto place = [] (Knob& k, int cx, int y, int size) { k.label.setBounds (cx - 50, y, 100, 16); k.slider.setBounds (cx - 46, y + 16, 92, size + 18); };
    int i = 0;
    for (auto* k : { &amount, &smooth, &boost, &cut }) place (*k, eqR.getX() + 76 + 150 * i++, srcR.getBottom() + 12, 80);

    maxOn.button.setBounds (maxR.getRight() - 60, maxR.getY() + 8, 48, 24);
    gain.label.setBounds (maxR.getCentreX() - 60, maxR.getY() + 44, 120, 16);
    gain.slider.setBounds (maxR.getCentreX() - 70, maxR.getY() + 60, 140, 144);
    for (int c = 0; c < 3; ++c) chars[c].setBounds (maxR.getX() + 12 + c * 72, maxR.getY() + 218, 68, 28);
    place (ceiling, maxR.getX() + 66, maxR.getY() + 262, 76);
    place (speed, maxR.getRight() - 66, maxR.getY() + 262, 76);
    asLoud.setBounds (maxR.getX() + 12, maxR.getBottom() - 86, maxR.getWidth() - 24, 28);

    again.setBounds (outR.getX() + 12, outR.getBottom() - 38, outR.getWidth() - 24, 26);
}

//==============================================================================
bool LoudEditor::readable (const juce::String& path) { return juce::File (path).hasFileExtension ("wav;aif;aiff;flac;mp3;ogg"); }
bool LoudEditor::isInterestedInFileDrag (const juce::StringArray& f) { return f.size() == 1 && readable (f[0]); }
void LoudEditor::filesDropped (const juce::StringArray& f, int, int) { dropping = false; if (f.size() == 1 && readable (f[0])) proc.learnFile (juce::File (f[0])); refresh(); }

void LoudEditor::say (const juce::String& s) { said = s; sayFor = 25 * 8; repaint(); }

void LoudEditor::refresh()
{
    using P = LoudProcessor;
    const bool eq = proc.value ("eqon") > 0.5f, mx = proc.value ("maxon") > 0.5f, lr = proc.learning (P::REF), ls = proc.learning (P::SRC), rf = proc.readingFile();
    for (auto* k : { &amount, &smooth, &boost, &cut }) { k->slider.setEnabled (eq); k->label.setAlpha (eq ? 1.0f : 0.5f); }
    linear.button.setEnabled (eq);
    for (auto* k : { &gain, &ceiling, &speed }) { k->slider.setEnabled (mx); k->label.setAlpha (mx ? 1.0f : 0.5f); }
    for (int i = 0; i < 3; ++i) { chars[i].setEnabled (mx); chars[i].setToggleState (juce::roundToInt (proc.value ("char")) == i, juce::dontSendNotification); }
    learnSide.setToggleState (lr, juce::dontSendNotification); learnSide.setButtonText (lr ? "STOP" : "LEARN SIDECHAIN");
    learnSrc.setToggleState (ls, juce::dontSendNotification); learnSrc.setButtonText (ls ? "STOP" : "LEARN");
    learnSide.setEnabled (! rf); openFile.setEnabled (! rf);
    clearRef.setEnabled (! rf && ! lr && proc.learned (P::REF).valid()); clearSrc.setEnabled (! ls && proc.learned (P::SRC).valid());
    double d = 0; asLoud.setEnabled (mx && proc.referenceLouder (d));
}

void LoudEditor::timerCallback()
{
    using P = LoudProcessor;
    m = proc.meters();
    const float gr = proc.value ("maxon") > 0.5f && proc.value ("bypass") < 0.5f ? juce::jmax (0.0f, -m.gr) : 0.0f;
    grHeld = juce::jmax (gr, grHeld * 0.93f);
    inHeld = juce::jmax (m.in, inHeld - 0.8f); outHeld = juce::jmax (m.out, outHeld - 0.8f);
    if (++frames % 5 == 0) curve = proc.curve();
    const double sm = proc.value ("smooth");
    if (proc.revision() != seenRev || std::abs (sm - seenSmooth) > 1.0e-4)
    {
        seenRev = proc.revision(); seenSmooth = sm;
        auto drawn = [&] (P::Which w) { const auto s = proc.learned (w); tidespor::dsp::MatchSpectrum x; x.db = s.db; x.seconds = s.seconds; return s.valid() ? tidespor::dsp::smoothSpectrum (x, sm) : std::vector<float>(); };
        refDraw = drawn (P::REF); srcDraw = drawn (P::SRC);
    }
    if (wasReading && ! proc.readingFile()) say (proc.fileReport());
    wasReading = proc.readingFile();
    if (sayFor > 0) --sayFor;
    refresh();
    repaint();
}

//==============================================================================
void LoudEditor::text (juce::Graphics& g, const juce::String& t, juce::Rectangle<int> r, juce::Justification j, bool check)
{
    if (check && juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), t) > (float) r.getWidth() + 0.5f) misfits.addIfNotAlreadyThere (t);
    g.drawText (t, r, j, true);
}

void LoudEditor::drawMeter (juce::Graphics& g, juce::Rectangle<int> r, float db, juce::Colour c)
{
    //  -48 .. 0 dB
    g.setColour (kBack); g.fillRoundedRectangle (r.toFloat(), 3.0f);
    const float f = juce::jlimit (0.0f, 1.0f, (db + 48.0f) / 48.0f);
    auto lit = r.reduced (2).toFloat(); lit = lit.removeFromBottom (lit.getHeight() * f);
    juce::ColourGradient grad (kHot, 0, (float) r.getY(), c, 0, (float) r.getY() + (float) r.getHeight() * 0.22f, false);
    g.setGradientFill (grad); g.fillRect (lit);
    g.setColour (kFaint.brighter (0.15f)); g.drawRoundedRectangle (r.toFloat(), 3.0f, 1.0f);
}

void LoudEditor::drawGraph (juce::Graphics& g)
{
    machineart::drawBezel (g, graphR.toFloat().expanded (3.0f), 7.0f);
    const auto r = graphR.reduced (4);
    g.setColour (kBack); g.fillRect (r);
    const bool on = proc.value ("eqon") > 0.5f;
    auto X = [&] (float f) { return (float) r.getX() + (float) r.getWidth() * std::log (f / kFrom) / std::log (kTo / kFrom); };
    g.setFont (mono (10.0f));
    for (float f : { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f })
    {
        g.setColour (kFaint.withAlpha (0.7f)); g.fillRect (X (f), (float) r.getY(), 1.0f, (float) r.getHeight() - 14.0f);
        g.setColour (kDim);
        text (g, f < 1000 ? juce::String ((int) f) : juce::String ((int) (f / 1000)) + "k", { (int) X (f) - 16, r.getBottom() - 14, 33, 12 }, juce::Justification::centred);
    }
    //  the EQ curve, +-12 dB (or as far as it may go)
    const float span = juce::jmax (6.0f, juce::jmax (proc.value ("boost"), proc.value ("cut"))) * 1.15f;
    const auto area = r.withTrimmedBottom (16);
    auto Y = [&] (float db) { return (float) area.getCentreY() - db / span * (float) area.getHeight() * 0.5f; };
    const float step = span > 14 ? 12.0f : span > 7.5f ? 6.0f : 3.0f;
    for (float d = -step * 2; d <= step * 2; d += step)
    {
        if (std::abs (d) > span) continue;
        g.setColour (std::abs (d) < 0.1f ? kFaint.brighter (0.35f) : kFaint.withAlpha (0.7f)); g.fillRect ((float) r.getX(), Y (d), (float) r.getWidth(), 1.0f);
        g.setColour (kDim); text (g, (d > 0 ? "+" : "") + juce::String ((int) d), { r.getX() + 3, (int) Y (d) - 12, 30, 12 }, juce::Justification::left);
    }
    g.saveState(); g.reduceClipRegion (area);
    //  the two spectra: 60 dB over the height, each with its own middle, so their shapes can be compared
    auto spectrum = [&] (const std::vector<float>& v, juce::Colour c)
    {
        if (v.size() != (size_t) tidespor::dsp::kMatchPoints) return;
        double mean = 0; int n = 0; for (int i = 24 * 2; i < 24 * 8; ++i) { mean += v[(size_t) i]; ++n; } mean /= n;
        juce::Path p; for (int i = 0; i < (int) v.size(); ++i) { const float y = (float) area.getCentreY() - (v[(size_t) i] - (float) mean) / 60.0f * (float) area.getHeight(); if (i) p.lineTo (X (hz (i)), y); else p.startNewSubPath (X (hz (i)), y); }
        g.setColour (c.withAlpha (on ? 0.75f : 0.3f)); g.strokePath (p, juce::PathStrokeType (1.4f));
    };
    spectrum (srcDraw, kSrc); spectrum (refDraw, kRef);
    if (curve.size() == (size_t) tidespor::dsp::kMatchPoints)
    {
        juce::Path p; for (int i = 0; i < (int) curve.size(); ++i) { if (i) p.lineTo (X (hz (i)), Y (curve[(size_t) i])); else p.startNewSubPath (X (hz (i)), Y (curve[(size_t) i])); }
        juce::Path fill (p); fill.lineTo (X (hz ((int) curve.size() - 1)), Y (0)); fill.lineTo (X (hz (0)), Y (0)); fill.closeSubPath();
        g.setColour (kInk.withAlpha (on ? 0.12f : 0.04f)); g.fillPath (fill);
        g.setColour (kInk.withAlpha (on ? 1.0f : 0.35f)); g.strokePath (p, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved));
    }
    g.restoreState();
    //  which line is which
    auto key = [&] (int x, juce::Colour c, const char* t) { g.setColour (c); g.fillRect (x, r.getY() + 9, 14, 3); g.setColour (kInk); text (g, t, { x + 19, r.getY() + 4, 80, 13 }, juce::Justification::left); };
    if (! curve.empty()) key (r.getRight() - 262, kInk, "EQ CURVE");
    if (! refDraw.empty()) key (r.getRight() - 172, kRef, "REFERENCE");
    if (! srcDraw.empty()) key (r.getRight() - 74, kSrc, "SOURCE");
    if (refDraw.empty() || srcDraw.empty())
    {
        g.setColour (juce::Colours::black.withAlpha (0.55f)); const auto b = area.withSizeKeepingCentre (430, 58); g.fillRoundedRectangle (b.toFloat(), 6.0f);
        g.setColour (kInk); g.setFont (mono (12.5f));
        text (g, refDraw.empty() ? "1. LEARN A REFERENCE: A SONG YOU WANT TO SOUND LIKE" : "2. NOW THE SOURCE: PRESS LEARN AND PLAY YOUR SONG", b.withTrimmedBottom (28), juce::Justification::centred);
        g.setColour (kDim); g.setFont (mono (11.0f));
        text (g, refDraw.empty() ? "FROM A FILE (OPEN, OR DROP IT HERE) OR THE SIDECHAIN" : "THE EQ CURVE COMES WHEN BOTH ARE LEARNED", b.withTrimmedTop (28), juce::Justification::centred);
    }
}

void LoudEditor::paint (juce::Graphics& g)
{
    using P = LoudProcessor;
    machineart::drawGround (g, getLocalBounds().toFloat(), "ground-beet.jpg", 0.75f, 0.55f);
    g.setColour (juce::Colours::black.withAlpha (0.55f)); g.fillRect (0, 0, kW, 58);
    const auto lay = mixalot::drawTitle (g, { 18, 2, 250, 38 }, MX_TITLE_PREFIX, MX_LOUD_TITLE_WORD, kHot, kDim);
    if (lay.total() > 250.0f) misfits.addIfNotAlreadyThere ("title");
    g.setFont (mono (10.0f)); g.setColour (kDim);
    text (g, juce::String (MX_LOUD_SUBTITLE) + ML_BUILD_ID, { 18, 40, 220, 12 }, juce::Justification::left);

    //  what it says: learning, a file being read, or the last thing it has to tell
    juce::String line; juce::Colour lc = kInk;
    if (proc.readingFile()) { line = "READING THE FILE  " + juce::String (juce::roundToInt (proc.fileProgress() * 100)) + " %"; lc = kRef; }
    else if (proc.learning (P::REF) || proc.learning (P::SRC))
    {
        const bool ref = proc.learning (P::REF);
        line = juce::String (ref ? "LEARNING THE REFERENCE  " : "LEARNING THE SOURCE  ") + juce::String (proc.heardSeconds(), 1) + " S";
        if (ref && ! proc.sidechainConnected()) line = "NO SIDECHAIN: CHOOSE ONE IN YOUR DAW, OR OPEN A FILE"; else if (ref && ! proc.sidechainHeard()) line += "  (NOTHING ON THE SIDECHAIN)";
        lc = ref ? kRef : kSrc;
    }
    else if (sayFor > 0) line = said.toUpperCase();
    if (line.isNotEmpty())
    {
        const juce::Rectangle<int> r (292, 14, kW - 292 - 232, 30);
        machineart::drawPlate (g, r.toFloat(), 5.0f); g.setColour (lc); g.setFont (mono (12.0f));
        text (g, line, r.reduced (12, 0), juce::Justification::centredLeft, false);
    }

    for (auto& r : { eqR, maxR, outR }) machineart::drawPlate (g, r.toFloat());
    const bool eq = proc.value ("eqon") > 0.5f, mx = proc.value ("maxon") > 0.5f;
    g.setFont (mono (13.0f));
    g.setColour (kRef.withAlpha (eq ? 1.0f : 0.5f)); text (g, "MATCH EQ", { eqR.getX() + 14, eqR.getY() + 11, 88, 18 }, juce::Justification::left);
    g.setColour (kHot.withAlpha (mx ? 1.0f : 0.5f)); text (g, "MAXIMISER", { maxR.getX() + 14, maxR.getY() + 11, 100, 18 }, juce::Justification::left);
    g.setColour (kInk); text (g, "LEVELS", { outR.getX() + 14, outR.getY() + 11, 80, 18 }, juce::Justification::left);
    drawGraph (g);

    //  what was learned
    for (auto w : { P::REF, P::SRC })
    {
        const auto r = w == P::REF ? refR : srcR; const auto s = proc.learned (w); const auto c = w == P::REF ? kRef : kSrc;
        g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRoundedRectangle (r.toFloat(), 5.0f);
        g.setColour (c); g.fillEllipse ((float) r.getX() + 9.0f, (float) r.getCentreY() - 4.0f, 8.0f, 8.0f);
        g.setFont (mono (12.0f)); text (g, w == P::REF ? "REFERENCE" : "SOURCE", { r.getX() + 24, r.getY(), 72, r.getHeight() }, juce::Justification::centredLeft);
        g.setFont (mono (11.0f)); g.setColour (s.valid() ? kInk : kDim);
        const int end = learnSide.getX() - 8;
        if (! s.valid()) text (g, "NOT LEARNED YET", { r.getX() + 102, r.getY(), end - r.getX() - 102, r.getHeight() }, juce::Justification::centredLeft);
        else
        {
            text (g, w == P::SRC ? juce::String ("LEARNED") : s.from, { r.getX() + 102, r.getY() + 3, end - r.getX() - 102, 14 }, juce::Justification::centredLeft, false);
            g.setColour (kDim); text (g, juce::String (juce::roundToInt (s.seconds)) + " S, " + juce::String (s.loudness, 1) + " LUFS", { r.getX() + 102, r.getY() + 17, end - r.getX() - 102, 14 }, juce::Justification::centredLeft);
        }
    }

    //  how much it takes down now
    {
        const juce::Rectangle<int> r (maxR.getX() + 12, maxR.getBottom() - 46, maxR.getWidth() - 24, 34);
        g.setFont (mono (11.0f)); g.setColour (kDim); text (g, "GAIN REDUCTION", r.withHeight (14), juce::Justification::left);
        g.setColour (kInk); text (g, juce::String (grHeld, 1) + " dB", r.withHeight (14), juce::Justification::right);
        const auto b = r.withTrimmedTop (18).toFloat(); g.setColour (kBack); g.fillRoundedRectangle (b, 3.0f);
        auto lit = b.reduced (2.0f); g.setColour (kHot); g.fillRect (lit.removeFromRight (lit.getWidth() * juce::jlimit (0.0f, 1.0f, grHeld / 12.0f)));
        g.setColour (kFaint.brighter (0.15f)); g.drawRoundedRectangle (b, 3.0f, 1.0f);
    }

    //  in and out, and how loud
    {
        const int x = outR.getX() + 14, top = outR.getY() + 58, h = 230;
        g.setFont (mono (11.0f)); g.setColour (kDim);
        text (g, "IN", { x + 4, top - 18, 36, 14 }, juce::Justification::centred); text (g, "OUT", { x + 88, top - 18, 36, 14 }, juce::Justification::centred);
        drawMeter (g, { x + 12, top, 20, h }, inHeld, kGood); drawMeter (g, { x + 96, top, 20, h }, outHeld, kGood);
        g.setFont (mono (10.0f));
        for (int d : { 0, -6, -12, -24, -36, -48 }) { const int y = top + 2 + (int) ((float) (h - 4) * (float) -d / 48.0f); g.setColour (kDim); text (g, juce::String (d), { x + 48, y - 6, 32, 12 }, juce::Justification::centred); }
        g.setFont (mono (11.0f)); g.setColour (kInk);
        text (g, oneDb (inHeld), { x, top + h + 4, 44, 14 }, juce::Justification::centred); text (g, oneDb (outHeld), { x + 84, top + h + 4, 44, 14 }, juce::Justification::centred);
        int y = top + h + 30;
        for (auto& row : { std::pair<const char*, float> { "LAST 3 S", m.lufs }, std::pair<const char*, float> { "THE SONG", m.lufsAll } })
        {
            g.setColour (kDim); g.setFont (mono (10.0f)); text (g, row.first, { x, y, 130, 13 }, juce::Justification::left);
            g.setColour (kInk); g.setFont (mono (17.0f)); text (g, (row.second < -70 ? juce::String ("--") : juce::String (row.second, 1)) + " LUFS", { x, y + 12, 130, 22 }, juce::Justification::left);
            y += 41;
        }
    }
}

void LoudEditor::paintOverChildren (juce::Graphics& g)
{
    if (! dropping) return;
    g.fillAll (juce::Colours::black.withAlpha (0.6f));
    g.setColour (kRef); g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (8.0f), 10.0f, 3.0f);
    g.setFont (stencil (26.0f)); g.drawText ("DROP THE REFERENCE SONG", getLocalBounds(), juce::Justification::centred);
}
