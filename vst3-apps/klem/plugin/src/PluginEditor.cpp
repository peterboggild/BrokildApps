#include "PluginEditor.h"
using namespace klemlook;

namespace
{
    const juce::Colour kRed { 0xffff5f4a };
    constexpr float kLamps[] = { 1, 2, 3, 4, 5, 6, 7, 8, 10, 12, 14, 16, 18, 20, 24, 28 };
}

KlemEditor::KlemEditor (KlemProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&look);
    addKnob (input, "input", "INPUT", kHot, "How hard it goes into the compressor. The threshold stands still, so this is how much it compresses");
    addKnob (attack, "attack", "ATTACK", kHot, "How quickly it takes hold. Slow lets the hits through, quick holds them too");
    addKnob (release, "release", "RELEASE", kHot, "How quickly it lets go. Quick is louder and livelier, slow is calmer");
    addKnob (output, "output", "OUTPUT", kHot, "How loud it comes out. MATCH LEVEL sets it for you");
    addKnob (mix, "mix", "MIX", kSrc, "Less than all: the sound as it came in is heard beside the compressed one");
    addToggle (bypass, "bypass", "BYPASS", kDim, "The whole plug-in off: what comes in goes out");
    addToggle (lowCut, "lowcut", "LOW CUT", kGood, "The compressor hears less of what is under 100 Hz, so a kick does not pull everything down. The sound keeps its bass");
    addToggle (lift, "lift", "6K LIFT", kGood, "The compressor hears more of what is round 6 kHz: harshness and esses are held harder. The sound itself is not lifted");
    addToggle (british, "british", "BRITISH", kRed, "As all the buttons pressed at once on an old British-loved limiter: it comes a moment late, goes too far, and is dirtier");
    addToggle (link, "link", "LINK", kGood, "Left and right are taken down together, so the picture stands still. Off: each side for itself");
    static const char* rn[] = { "1:1", "2:1", "3:1", "4:1", "6:1", "10:1 OPTO", "20:1", "NUKE" };
    static const char* rt[] = { "No compression: only the colour", "Very soft: it begins early and bends slowly", "Soft: for voices and whole groups", "The one to start from", "Firm: drums and vocals held in place",
                                "As a lamp-driven compressor: the longer it has been compressing, the slower the last of it lets go", "Almost a limiter", "A wall, and it lets go at a steady pace: for room microphones" };
    for (int i = 0; i < 8; ++i) { addButton (ratios[i], rn[i], rt[i], [this, i] { proc.setParam ("ratio", (float) i); refresh(); }); ratios[i].setColour (juce::TextButton::buttonOnColourId, i == 7 ? kRed : kHot); }
    static const char* cn[] = { "CLEAN", "2ND", "3RD" };
    static const char* ct[] = { "Nothing added", "The second harmonic, warm and round; more of it the harder it compresses", "The third harmonic, thick and forward, rounding the hits as tape does; more of it the harder it compresses" };
    for (int i = 0; i < 3; ++i) { addButton (colours[i], cn[i], ct[i], [this, i] { proc.setParam ("colour", (float) i); refresh(); }); colours[i].setColour (juce::TextButton::buttonOnColourId, kRef); }
    addButton (presets, "PRESETS", "Settings to start from", [this]
    {
        juce::PopupMenu menu; menu.setLookAndFeel (&look); int n = 0;
        for (const auto& q : KlemProcessor::presets()) menu.addItem (++n, juce::String (q.name) + "  -  " + q.hint);
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (presets), [this] (int k) { if (k > 0) { const auto& q = KlemProcessor::presets()[(size_t) k - 1]; proc.loadPreset (q); say (juce::String (q.name) + ": turn INPUT to taste"); refresh(); } });
    });
    addButton (match, "MATCH LEVEL", "Sets OUTPUT so that it is as loud as what goes in, from the last seconds played: then you judge the sound, not the volume", [this] { say (proc.matchLevel()); });
    setSize (kW, kH);
    refresh();
    startTimerHz (30);
}

KlemEditor::~KlemEditor() { stopTimer(); setLookAndFeel (nullptr); }

void KlemEditor::addKnob (Knob& k, const char* id, const char* name, juce::Colour c, const char* tip)
{
    k.slider.setSliderStyle (juce::Slider::RotaryVerticalDrag);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 86, 18);
    k.slider.setColour (juce::Slider::rotarySliderFillColourId, c);
    k.slider.setTooltip (juce::String (tip) + ". Double-click: back to its default");
    k.att = std::make_unique<APVTS::SliderAttachment> (proc.apvts, id, k.slider);
    auto* prm = proc.apvts.getParameter (id);
    k.slider.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
    k.label.setText (name, juce::dontSendNotification);
    k.label.setFont (mono (12.5f));
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setColour (juce::Label::textColourId, kInk);
    k.label.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (k.slider); addAndMakeVisible (k.label);
}

void KlemEditor::addToggle (Toggle& t, const char* id, const char* name, juce::Colour c, const char* tip)
{
    t.button.setButtonText (name); t.button.setClickingTogglesState (true);
    t.button.setColour (juce::TextButton::buttonOnColourId, c); t.button.setTooltip (tip);
    t.att = std::make_unique<APVTS::ButtonAttachment> (proc.apvts, id, t.button);
    addAndMakeVisible (t.button);
}

void KlemEditor::addButton (juce::TextButton& b, const char* name, const char* tip, std::function<void()> f)
{
    b.setButtonText (name); b.setTooltip (tip); b.onClick = std::move (f); addAndMakeVisible (b);
}

void KlemEditor::resized()
{
    lampR = { 12, 66, kW - 24, 62 }; knobR = { 12, 136, 622, 182 }; buttonR = { 12, 326, 622, 144 }; sideR = { 642, 136, kW - 654, 334 };
    bypass.button.setBounds (kW - 112, 15, 98, 28); presets.setBounds (kW - 216, 15, 98, 28);
    int x = knobR.getX() + 72;
    for (auto* k : { &input, &attack, &release, &output })
    {
        k->label.setBounds (x - 60, knobR.getY() + 10, 120, 18); k->slider.setBounds (x - 60, knobR.getY() + 30, 120, 138); x += 128;
    }
    mix.label.setBounds (knobR.getRight() - 96, knobR.getY() + 38, 86, 18); mix.slider.setBounds (knobR.getRight() - 96, knobR.getY() + 58, 86, 92);

    const int left = buttonR.getX() + 88;
    int bx = left;
    for (int i = 0; i < 8; ++i) { const int w = i == 5 ? 92 : i == 7 ? 66 : 54; ratios[i].setBounds (bx, buttonR.getY() + 12, w, 32); bx += w + 5; }
    bx = left;
    for (auto& c : colours) { c.setBounds (bx, buttonR.getY() + 56, 80, 32); bx += 85; }
    british.button.setBounds (bx + 24, buttonR.getY() + 56, 92, 32);
    bx = left;
    for (auto* t : { &lowCut, &lift, &link }) { t->button.setBounds (bx, buttonR.getY() + 100, 80, 32); bx += 85; }

    graphR = { sideR.getX() + 14, sideR.getY() + 34, sideR.getWidth() - 28, 186 };
    match.setBounds (sideR.getX() + 12, sideR.getBottom() - 42, sideR.getWidth() - 24, 30);
}

void KlemEditor::say (const juce::String& s) { said = s; sayFor = 30 * 8; repaint(); }

void KlemEditor::refresh()
{
    const int r = juce::roundToInt (proc.value ("ratio")), c = juce::roundToInt (proc.value ("colour"));
    for (int i = 0; i < 8; ++i) ratios[i].setToggleState (i == r, juce::dontSendNotification);
    for (int i = 0; i < 3; ++i) colours[i].setToggleState (i == c, juce::dontSendNotification);
    //  what does nothing at 1:1 is drawn out of use
    for (auto* k : { &attack, &release }) { k->slider.setEnabled (r != 0); k->label.setAlpha (r != 0 ? 1.0f : 0.5f); }
    for (auto* t : { &lowCut, &lift, &link }) t->button.setEnabled (r != 0);
    british.button.setEnabled (r != 0 || c != 0);
}

void KlemEditor::timerCallback()
{
    const auto m = proc.meters();
    in = juce::jmax (m.in, in - 1.2f); out = juce::jmax (m.out, out - 1.2f);
    down = juce::jmax (m.down, down * 0.82f);
    if (down >= downMost) { downMost = down; mostFor = 45; } else if (mostFor > 0) --mostFor; else downMost = juce::jmax (down, downMost - 0.6f);
    if (sayFor > 0) --sayFor;
    refresh(); repaint();
}

void KlemEditor::text (juce::Graphics& g, const juce::String& t, juce::Rectangle<int> r, juce::Justification j, bool check)
{
    if (check && juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), t) > (float) r.getWidth() + 0.5f) misfits.addIfNotAlreadyThere (t);
    g.drawText (t, r, j, true);
}

void KlemEditor::drawLamps (juce::Graphics& g)
{
    machineart::drawPlate (g, lampR.toFloat());
    g.setFont (mono (12.0f)); g.setColour (kInk); text (g, "GAIN", { lampR.getX() + 14, lampR.getY() + 14, 84, 16 }, juce::Justification::left);
    text (g, "REDUCTION", { lampR.getX() + 14, lampR.getY() + 30, 84, 16 }, juce::Justification::left);
    const int n = (int) std::size (kLamps), x0 = lampR.getX() + 104, x1 = lampR.getRight() - 96; const float step = (float) (x1 - x0) / (float) n;
    for (int i = 0; i < n; ++i)
    {
        const auto c = kLamps[i] <= 6 ? kHot : kLamps[i] <= 14 ? juce::Colour (0xffff8a3a) : kRed;
        const bool lit = down >= kLamps[i] - 0.5f, held = ! lit && i < n && downMost >= kLamps[i] - 0.5f && (i == n - 1 || downMost < kLamps[i + 1] - 0.5f);
        const auto r = juce::Rectangle<float> ((float) x0 + step * (float) i + 3.0f, (float) lampR.getY() + 12.0f, step - 6.0f, 20.0f);
        g.setColour (kBack); g.fillRoundedRectangle (r, 4.0f);
        const auto in2 = r.reduced (2.5f);
        if (lit) { g.setColour (c.withAlpha (0.25f)); g.fillRoundedRectangle (r.expanded (2.0f), 5.0f); }
        g.setColour (lit ? c : held ? c.withAlpha (0.6f) : c.withAlpha (0.13f)); g.fillRoundedRectangle (in2, 2.5f);
        if (lit) { g.setColour (juce::Colours::white.withAlpha (0.35f)); g.fillRoundedRectangle (in2.withHeight (in2.getHeight() * 0.4f), 2.5f); }
        g.setFont (mono (10.5f)); g.setColour (kDim); text (g, juce::String ((int) kLamps[i]), { (int) (r.getX() - 3), lampR.getY() + 37, (int) step, 13 }, juce::Justification::centred);
    }
    g.setFont (mono (20.0f)); g.setColour (kInk); text (g, juce::String (downMost, 1), { x1 + 8, lampR.getY() + 12, 54, 24 }, juce::Justification::centredRight);
    g.setFont (mono (11.0f)); g.setColour (kDim); text (g, "dB", { x1 + 66, lampR.getY() + 19, 20, 14 }, juce::Justification::left);
}

void KlemEditor::drawCurve (juce::Graphics& g)
{
    machineart::drawBezel (g, graphR.toFloat().expanded (3.0f), 7.0f);
    const auto r = graphR.reduced (4); g.setColour (kBack); g.fillRect (r);
    const auto p = proc.params();
    auto X = [&] (double db) { return (float) (r.getX() + r.getWidth() * (db + 60) / 60); };
    auto Y = [&] (double db) { return (float) (r.getBottom() - r.getHeight() * (db + 60) / 60); };
    g.setFont (mono (10.0f));
    for (int d : { -48, -36, -24, -12 })
    {
        g.setColour (kFaint.withAlpha (0.8f)); g.fillRect (X (d), (float) r.getY(), 1.0f, (float) r.getHeight()); g.fillRect ((float) r.getX(), Y (d), (float) r.getWidth(), 1.0f);
        g.setColour (kDim); text (g, juce::String (d), { (int) X (d) - 14, r.getBottom() - 13, 28, 12 }, juce::Justification::centred);
    }
    g.saveState(); g.reduceClipRegion (r);
    g.setColour (kFaint.brighter (0.3f)); g.drawLine (X (-60), Y (-60), X (0), Y (0), 1.0f);
    auto of = [&] (double level, double d) { const double wet = tidespor::dsp::dbToLin (level + p.input - d + p.output), dry = tidespor::dsp::dbToLin (level); return 20 * std::log10 (dry + p.mix * (wet - dry) + 1.0e-9); };
    auto want = [&] (double level) { return tidespor::dsp::klem::down (p.ratio, p.british, level + p.input); };
    juce::Path c; for (int i = 0; i <= 120; ++i) { const double l = -60 + i * 0.5; if (i) c.lineTo (X (l), Y (of (l, want (l)))); else c.startNewSubPath (X (l), Y (of (l, want (l)))); }
    g.setColour (p.on ? kHot : kDim); g.strokePath (c, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved));
    if (in > -59 && p.on)
    {   // the loudest of the sound just now
        const float x = X (juce::jmin (0.0f, in)), y = Y (of (juce::jmin (0.0f, in), want (in)));
        g.setColour (kInk.withAlpha (0.25f)); g.fillEllipse (x - 9, y - 9, 18, 18); g.setColour (kInk); g.fillEllipse (x - 4.5f, y - 4.5f, 9, 9);
    }
    g.restoreState();
}

void KlemEditor::drawLevel (juce::Graphics& g, juce::Rectangle<int> r, float db)
{
    g.setColour (kBack); g.fillRoundedRectangle (r.toFloat(), 3.0f);
    auto lit = r.reduced (2).toFloat(); lit = lit.withWidth (lit.getWidth() * juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f));
    g.setColour (db > -0.1f ? kRed : db > -6 ? kHot : kGood); g.fillRect (lit);
    g.setColour (kFaint.brighter (0.15f)); g.drawRoundedRectangle (r.toFloat(), 3.0f, 1.0f);
}

void KlemEditor::paint (juce::Graphics& g)
{
    machineart::drawGround (g, getLocalBounds().toFloat(), "ground-beet.jpg", 0.75f, 0.55f);
    g.setColour (juce::Colours::black.withAlpha (0.55f)); g.fillRect (0, 0, kW, 58);
    g.setFont (stencil (32.0f)); g.setColour (kHot); text (g, "KLEM", { 18, 2, 130, 38 }, juce::Justification::centredLeft);
    g.setFont (mono (10.0f)); g.setColour (kDim); text (g, juce::String ("COMPRESSOR WITH CHARACTER  ") + KL_BUILD_ID, { 18, 40, 260, 12 }, juce::Justification::left);
    if (sayFor > 0)
    {
        const juce::Rectangle<int> r (290, 14, kW - 290 - 232, 30);
        machineart::drawPlate (g, r.toFloat(), 5.0f); g.setColour (kInk); g.setFont (mono (12.0f)); g.drawFittedText (said, r.reduced (12, 0), juce::Justification::centredLeft, 1, 0.7f);
    }
    drawLamps (g);
    for (auto& r : { knobR, buttonR, sideR }) machineart::drawPlate (g, r.toFloat());
    g.setFont (mono (12.5f)); g.setColour (kInk);
    const int x = buttonR.getX() + 14;
    text (g, "RATIO", { x, buttonR.getY() + 12, 70, 32 }, juce::Justification::centredLeft);
    text (g, "COLOUR", { x, buttonR.getY() + 56, 70, 32 }, juce::Justification::centredLeft);
    text (g, "HEARS", { x, buttonR.getY() + 100, 70, 32 }, juce::Justification::centredLeft);
    text (g, "CURVE", { sideR.getX() + 14, sideR.getY() + 9, 80, 16 }, juce::Justification::left);
    drawCurve (g);
    int y = graphR.getBottom() + 14;
    for (auto& row : { std::pair<const char*, float> { "IN", in }, std::pair<const char*, float> { "OUT", out } })
    {
        g.setFont (mono (11.0f)); g.setColour (kDim); text (g, row.first, { sideR.getX() + 14, y, 28, 14 }, juce::Justification::centredLeft);
        drawLevel (g, { sideR.getX() + 44, y + 1, sideR.getWidth() - 104, 12 }, row.second);
        g.setColour (kInk); text (g, row.second < -99 ? juce::String ("--") : juce::String (row.second, 1), { sideR.getRight() - 58, y, 44, 14 }, juce::Justification::centredRight);
        y += 22;
    }
}
