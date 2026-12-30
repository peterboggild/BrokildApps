#include "PluginEditor.h"

using namespace hull;

namespace
{
    constexpr int kW = 1240, kH = 842;
    constexpr int kEdge = 16;
    constexpr int kVisorTop = 72,  kVisorH = 132;
    constexpr int kBayTop   = 214, kBayH   = 400;
    constexpr int kFootTop  = 624, kFootH  = 202;
    constexpr int kTakeH    = 62;                        // the standalone's strip, below the panel
    constexpr float kMeterDb = 18.0f;                    // the meter spans +/- this
    constexpr float kVisorLo = 55.0f, kVisorHi = 1760.0f;

    const char* kVoiceTips[kNumVoiceSpecs] = {
        "How far this voice sings from the lead, in semitones. 7 is a fifth, 12 an octave.",
        "Fine tuning in cents, a hundredth of a semitone.",
        "The size of the body that sings, apart from the pitch. Down is a bigger body, up a smaller one.",
        "How much the body follows the pitch. 0 is the same singer at another note, 100 is a tape running faster or slower. 10 to 20 reads as another person.",
        "How loud this voice is.",
        "Left to right.",
        "How late this voice comes in.",
    };

    juce::String noteName (float hz)
    {
        if (hz < 20.0f) return {};
        static const char* n[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        const int m = juce::roundToInt (69.0 + 12.0 * std::log2 (hz / 440.0));
        return juce::String (n[((m % 12) + 12) % 12]) + juce::String (m / 12 - 1);
    }
}

// ---------------------------------------------------------------------------
LegionEditor::Keys::Keys (juce::RangedAudioParameter& p, const juce::StringArray& tipTexts)
{
    const auto names = p.getAllValueStrings();
    for (int i = 0; i < names.size(); ++i)
    {
        auto b = std::make_unique<juce::TextButton> (names[i]);
        b->setTooltip (tipTexts[i]);
        b->onClick = [this, i] { attach->setValueAsCompleteGesture ((float) i); };
        addAndMakeVisible (*b);
        keys.push_back (std::move (b));
    }
    attach = std::make_unique<juce::ParameterAttachment> (p, [this] (float v)
    {
        for (size_t i = 0; i < keys.size(); ++i)
            keys[i]->setToggleState ((int) i == juce::roundToInt (v), juce::dontSendNotification);
    });
    attach->sendInitialUpdate();
}

void LegionEditor::Keys::resized()
{
    auto r = getLocalBounds();
    const int w = getWidth() / (int) keys.size();
    for (auto& k : keys) k->setBounds (r.removeFromLeft (w));
}

// ---------------------------------------------------------------------------
float LegionEditor::voiceHz (LegionProcessor& p, int v, float hz)
{
    auto val = [&] (const char* s) { return p.apvts.getRawParameterValue (legion_ids::voice (v, s))->load(); };
    return hz * std::pow (2.0f, (val ("pitch") + 0.01f * val ("fine")) / 12.0f);
}

void LegionEditor::Visor::push()
{
    f0[at] = proc.detectedF0();
    at = (at + 1) % kPoints;
}

void LegionEditor::Visor::paint (juce::Graphics& g)
{
    const auto all = getLocalBounds().toFloat();
    const auto r = all.reduced (16.0f, 13.0f);
    g.setGradientFill ({ juce::Colour (0xff04100a), 0, r.getY(), juce::Colour (0xff020604), 0, r.getBottom(), false });
    g.fillPath (cutCorners (r, 10.0f));
    {
        juce::Graphics::ScopedSaveState keep (g);
        g.reduceClipRegion (cutCorners (r, 10.0f));
        const float left = r.getX() + 42.0f, right = r.getRight() - 128.0f;
        auto y = [&] (float hz) { return r.getBottom() - 8.0f - (r.getHeight() - 16.0f) * std::log (hz / kVisorLo) / std::log (kVisorHi / kVisorLo); };

        g.setFont (font (11.0f));
        for (float a = 55.0f; a < 1800.0f; a *= 2.0f)
        {
            g.setColour (kGreen.withAlpha (0.13f)); g.drawHorizontalLine ((int) y (a), left, right);
            g.setColour (kGreen.withAlpha (0.60f)); g.drawText (noteName (a), juce::Rectangle<float> (r.getX() + 8, y (a) - 7, 30, 14), juce::Justification::centredRight);
        }
        for (int i = 0; i <= 8; ++i) { g.setColour (kGreen.withAlpha (0.07f)); g.drawVerticalLine ((int) (left + (right - left) * (float) i / 8.0f), r.getY(), r.getBottom()); }

        //  the lowest note this DETAIL can hold on to
        const float low = proc.lowestNote();
        if (low > kVisorLo)
        {
            g.setColour (kLaser.withAlpha (proc.singerTooLow() ? 0.20f : 0.07f));
            g.fillRect (juce::Rectangle<float>::leftTopRightBottom (left, y (low), right, r.getBottom()));
            g.setColour (kLaser.withAlpha (0.75f)); if (r.getBottom() - y (low) > 14.0f) g.drawText ("too low", juce::Rectangle<float> (left + 6, y (low) + 1, 80, 13), juce::Justification::centredLeft);
        }

        auto trace = [&] (int v, juce::Colour c, float w)
        {
            juce::Path p; bool pen = false; float last = 0.0f;
            for (int i = 0; i < kPoints; ++i)
            {
                const float lead = f0[(at + i) % kPoints], hz = v < 0 ? lead : voiceHz (proc, v, lead);
                if (lead < 40.0f || hz < kVisorLo || hz > kVisorHi) { pen = false; continue; }
                const float px = left + (right - left) * (float) i / (float) (kPoints - 1), py = y (hz);
                if (! pen || std::abs (py - last) > 26.0f) p.startNewSubPath (px, py); else p.lineTo (px, py);
                pen = true; last = py;
            }
            g.setColour (c.withMultipliedAlpha (0.18f)); g.strokePath (p, juce::PathStrokeType (w * 3.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour (c);                              g.strokePath (p, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        };
        for (int v = 0; v < legion::kVoices; ++v)
            if (proc.audible (v))
                trace (v, kGreen.withAlpha (0.55f), 1.5f);
        trace (-1, juce::Colours::white.interpolatedWith (kGreen, 0.22f), 2.4f);

        const float now = f0[(at + kPoints - 1) % kPoints];
        const auto side = r.withLeft (right + 10.0f).withTrimmedRight (12.0f);
        g.setColour (kGreen.withAlpha (0.25f)); g.drawVerticalLine ((int) right + 4, r.getY() + 10, r.getBottom() - 10);
        g.setColour (kDim); g.setFont (font (12.5f, true)); g.drawText ("THE SINGER", side.withHeight (32.0f), juce::Justification::centred);
        g.setColour (now > 40.0f ? kGreen : kDeep); g.setFont (font (36.0f, true));
        g.drawText (now > 40.0f ? noteName (now) : "- -", side.withTrimmedTop (24.0f).withHeight (44.0f), juce::Justification::centred);
        g.setColour (kDim); g.setFont (font (13.0f));
        g.drawText (now > 40.0f ? juce::String (juce::roundToInt (now)) + " Hz" : "silent", side.withTrimmedTop (68.0f).withHeight (18.0f), juce::Justification::centred);

        g.setColour (juce::Colours::black.withAlpha (0.16f));
        for (float s = r.getY(); s < r.getBottom(); s += 3.0f) g.fillRect (r.getX(), s, r.getWidth(), 1.0f);
    }
    if (auto d = decal ("lg-glass"); d.isValid()) g.drawImage (d, r, juce::RectanglePlacement::stretchToFit);
    if (auto d = decal ("lg-visor"); d.isValid()) g.drawImage (d, all, juce::RectanglePlacement::stretchToFit);
}

// ---------------------------------------------------------------------------
LegionEditor::Knob& LegionEditor::addKnob (const juce::String& id, const juce::String& text, const juce::String& tip,
                                           std::vector<std::unique_ptr<Knob>>& into)
{
    auto k = std::make_unique<Knob>();
    k->slider.setLookAndFeel (&look);      // before the value box is made, or it is made the default way
    k->slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 78, 17);
    k->slider.setTooltip (tip);
    k->label.setText (text, juce::dontSendNotification);
    k->label.setJustificationType (juce::Justification::centred);
    k->label.setFont (font (12.5f, true));
    k->label.setBorderSize ({});
    k->label.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (k->slider);
    addAndMakeVisible (k->label);
    k->attach = std::make_unique<SliderAttach> (proc.apvts, id, k->slider);
    if (auto* p = proc.apvts.getParameter (id))
        k->slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
    into.push_back (std::move (k));
    return *into.back();
}

LegionEditor::LegionEditor (LegionProcessor& p) : AudioProcessorEditor (&p), proc (p), visor (p)
{
    setLookAndFeel (&look);
    setOpaque (true);

    buildLabel.setText (LEGION_BUILD_ID, juce::dontSendNotification);
    buildLabel.setFont (font (12.0f));
    addAndMakeVisible (buildLabel);

    latencyLabel.setFont (font (12.5f));
    latencyLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (latencyLabel);

    detail = std::make_unique<Keys> (*proc.apvts.getParameter (legion_ids::detail), juce::StringArray {
        "The shortest delay, about 21 ms, for trying things out while singing. Only for high voices.",
        "About 43 ms of delay. Good for clean singing from about A2 up.",
        "About 85 ms of delay. The cleanest, and the one for low and rough voices. For takes that are already recorded." });
    rackPos = std::make_unique<Keys> (*proc.apvts.getParameter (legion_ids::rackPos), juce::StringArray {
        "The BWFX rack works on the added voices only.", "The BWFX rack works on everything, the lead too." });
    addAndMakeVisible (*detail);
    addAndMakeVisible (*rackPos);
    addAndMakeVisible (visor);

    // ---- the four voices --------------------------------------------------
    for (int v = 0; v < legion::kVoices; ++v)
    {
        auto& vo = voices[v];
        vo.on.setButtonText ("VOICE " + juce::String (v + 1));
        vo.on.setTooltip ("Voice " + juce::String (v + 1) + " on or off.");
        addAndMakeVisible (vo.on);
        vo.onAttach = std::make_unique<ButtonAttach> (proc.apvts, legion_ids::voice (v, "on"), vo.on);
        vo.mute.setTooltip ("Mute: this voice is not heard. It goes on singing, so it is back at once.");
        vo.solo.setTooltip ("Solo: only this voice is heard, without the lead. Several can be soloed together.");
        vo.mute.getProperties().set ("ink", (juce::int64) kLaser.brighter (0.25f).getARGB());
        vo.solo.getProperties().set ("ink", (juce::int64) 0xffffd24a);
        for (auto* b : { &vo.mute, &vo.solo }) { b->setClickingTogglesState (true); addAndMakeVisible (*b); }
        vo.muteAttach = std::make_unique<ButtonAttach> (proc.apvts, legion_ids::voice (v, "mute"), vo.mute);
        vo.soloAttach = std::make_unique<ButtonAttach> (proc.apvts, legion_ids::voice (v, "solo"), vo.solo);
        for (int s = 0; s < kNumVoiceSpecs; ++s)
        {
            auto& k = addKnob (legion_ids::voice (v, kVoiceSpecs[s].id), kVoiceSpecs[s].name, kVoiceTips[s], vo.knobs);
            if (juce::String (kVoiceSpecs[s].id) == "level") k.slider.getProperties().set ("fromLeft", true);
        }
    }

    // ---- shared -----------------------------------------------------------
    addKnob (legion_ids::mix,       "MIX",         "0 is the lead alone, 100 the added voices alone.", sharedKnobs);
    addKnob (legion_ids::singers,   "SINGERS",     "How different the four are. Each gets its own tuning, body size and lateness, the same every time. 0 is one singer four times.", sharedKnobs);
    addKnob (legion_ids::humanize,  "HUMANISE",    "How much each voice wanders by itself in pitch, level and timing.", sharedKnobs);
    addKnob (legion_ids::sibilants, "SIBILANTS",   "How much of the s, t, k and f the added voices sing. Lower keeps a stack of voices from hissing.", sharedKnobs);
    addKnob (legion_ids::noise,     "NOISE STAYS", "For screams and breath. 0 moves the noise along with the note, 100 leaves it where the singer put it.", sharedKnobs);
    addKnob (legion_ids::output,    "OUTPUT",      "The level out of Legion.", sharedKnobs).slider.getProperties().set ("fromLeft", false);

    // ---- the LEVELLER ------------------------------------------------------
    levOn.setTooltip ("Evens out the vocal: loud parts come down, quiet parts come up. The lead and the added voices alike.");
    addAndMakeVisible (levOn);
    levOnAttach = std::make_unique<ButtonAttach> (proc.apvts, legion_ids::levOn, levOn);
    addKnob (legion_ids::levTop,   "TOP",   "Above this the vocal is turned down.", levKnobs).slider.getProperties().set ("fromLeft", true);
    addKnob (legion_ids::levRatio, "RATIO", "How firmly it is turned down above TOP.", levKnobs);
    addKnob (legion_ids::levLift,  "LIFT",  "How far quiet parts may be brought up.", levKnobs);
    addKnob (legion_ids::levFloor, "FLOOR", "Below this nothing is brought up: room and breath stay down.", levKnobs);
    addKnob (legion_ids::levSpeed, "SPEED", "How fast it lets go again.", levKnobs);

    // ---- BWFX -------------------------------------------------------------
    rackButton.setClickingTogglesState (true);
    rackButton.setTooltip ("Brokild World FX: a rack of effects inside Legion.");
    rackButton.onClick = [this]
    {
        /*  Built on first open, so an editor nobody opens the rack on costs
            nothing -- and refreshed from the rack on every later open, because
            a patch load or a macro can have moved the chain underneath it. */
        if (overlay == nullptr)
        {
            overlay = std::make_unique<BwfxPanel> (proc.rack(), proc.apvts);
            overlay->setLookAndFeel (&juce::LookAndFeel::getDefaultLookAndFeel());
            overlay->onClose = [this] { rackButton.setToggleState (false, juce::sendNotificationSync); };
            addAndMakeVisible (*overlay);
            overlay->setBounds (getLocalBounds());
        }
        else overlay->refreshFromRack();

        overlay->setVisible (rackButton.getToggleState());
        if (rackButton.getToggleState()) overlay->toFront (true);
    };
    addAndMakeVisible (rackButton);

    if (proc.alone)
    {
        strip = std::make_unique<TakeStrip> (proc);
        addAndMakeVisible (*strip);
        setWantsKeyboardFocus (true);
    }
    setSize (kW, kH + (strip != nullptr ? kTakeH : 0));
    refresh();
    startTimerHz (30);
}

LegionEditor::~LegionEditor()
{
    stopTimer();
    if (overlay != nullptr) overlay->setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

// ---------------------------------------------------------------------------
void LegionEditor::layKnob (Knob& k, juce::Rectangle<int> r)
{
    k.label.setBounds (r.removeFromTop (15));
    k.slider.setBounds (r);
}

void LegionEditor::resized()
{
    back = {};
    if (strip != nullptr) strip->setBounds (0, kH, kW, kTakeH);
    if (overlay != nullptr) overlay->setBounds (getLocalBounds());
    //  header
    buildLabel.setBounds (274, 35, 80, 18);
    rackButton.setBounds (kW - kEdge - 92, 18, 92, 34);
    rackPos->setBounds (kW - kEdge - 92 - 196, 18, 188, 34);
    lowLamp = { kW - kEdge - 92 - 196 - 96, 29, 12, 12 };
    detail->setBounds (lowLamp.getX() - 16 - 252, 18, 252, 34);
    latencyLabel.setBounds (detail->getX() - 176, 18, 110, 34);
    visor.setBounds (kEdge, kVisorTop, kW - 2 * kEdge, kVisorH);

    //  the alcoves
    const int gap = 10, w = (kW - 2 * kEdge - 3 * gap) / 4;
    for (int v = 0; v < legion::kVoices; ++v)
    {
        auto& vo = voices[v];
        vo.frame = { kEdge + v * (w + gap), kBayTop, w, kBayH };
        auto r = vo.frame.reduced (26, 24);
        {
            auto head = r.removeFromTop (36);
            vo.solo.setBounds (head.removeFromRight (34).reduced (1, 4));
            vo.mute.setBounds (head.removeFromRight (34).reduced (1, 4));
            vo.on.setBounds (head.withTrimmedRight (4));
        }
        r.removeFromTop (4);
        auto knob = [&] (const char* id) -> Knob& { for (int s = 0; s < kNumVoiceSpecs; ++s) if (juce::String (kVoiceSpecs[s].id) == id) return *vo.knobs[(size_t) s]; jassertfalse; return *vo.knobs[0]; };
        auto top = r.removeFromTop (136);
        layKnob (knob ("pitch"), top.removeFromLeft (top.getWidth() / 2).reduced (3, 0));
        layKnob (knob ("form"),  top.reduced (3, 0));
        r.removeFromTop (6);
        const int c = r.getWidth() / 3;
        auto mid = r.removeFromTop (82);
        layKnob (knob ("fine"), mid.removeFromLeft (c)); layKnob (knob ("follow"), mid.removeFromLeft (c)); layKnob (knob ("delay"), mid);
        r.removeFromTop (6);
        auto low = r.removeFromTop (82);
        layKnob (knob ("level"), low.removeFromLeft (c)); layKnob (knob ("pan"), low.removeFromLeft (c));
        vo.sings = low.reduced (6, 8);
    }

    //  the foot
    sharedPlate = { kEdge, kFootTop, 700, kFootH };
    levPlate    = { kEdge + 710, kFootTop, kW - 2 * kEdge - 710, kFootH };
    {
        auto r = sharedPlate.reduced (20, 18); r.removeFromTop (30);
        const int c = r.getWidth() / (int) sharedKnobs.size();
        for (auto& k : sharedKnobs) layKnob (*k, r.removeFromLeft (c).reduced (2, 0));
    }
    {
        auto r = levPlate.reduced (20, 18);
        levMeter = r.removeFromRight (26).withTrimmedBottom (16);
        r.removeFromRight (12);
        levOn.setBounds (r.removeFromTop (30).withWidth (170));
        const int c = r.getWidth() / (int) levKnobs.size();
        for (auto& k : levKnobs) layKnob (*k, r.removeFromLeft (c).withSizeKeepingCentre (c, 112));
    }
}

// ---------------------------------------------------------------------------
void LegionEditor::paint (juce::Graphics& g)
{
    const float scale = juce::jlimit (1.0f, 3.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    const int bw = juce::roundToInt ((float) kW * scale), bh = juce::roundToInt ((float) kH * scale);
    if (! back.isValid() || back.getWidth() != bw || back.getHeight() != bh)
    {
        back = juce::Image (juce::Image::RGB, bw, bh, false);
        juce::Graphics b (back);
        b.addTransform (juce::AffineTransform::scale ((float) bw / (float) kW, (float) bh / (float) kH));
        b.drawImageAt (wall (kW, kH), 0, 0);

        //  header band
        if (auto d = decal ("lg-header"); d.isValid()) b.drawImage (d, juce::Rectangle<float> (0, 0, (float) kW, 68.0f), juce::RectanglePlacement::fillDestination);
        else
        {
            b.setGradientFill ({ kGun, 0, 0, kBlack, 0, 68, false }); b.fillRect (0, 0, kW, 66);
            b.setColour (kSteel.withAlpha (0.45f)); b.fillRect (0, 0, kW, 1);
            b.setColour (juce::Colours::black); b.fillRect (0, 64, kW, 3);
            b.setColour (kGreen.withAlpha (0.50f)); b.fillRect (0, 66, kW, 1);
        }
        wordmark (b, { 22.0f, 17.0f, 230.0f, 32.0f });

        //  the visor's frame
        const auto vf = visor.getBounds().toFloat();
        if (! decal ("lg-visor").isValid())
        {
            const auto s = cutCorners (vf, 16.0f);
            b.setColour (juce::Colours::black.withAlpha (0.8f)); b.fillPath (s, juce::AffineTransform::translation (0, 4));
            b.setGradientFill ({ kGun.brighter (0.08f), 0, vf.getY(), kBlack, 0, vf.getBottom(), false }); b.fillPath (s);
            b.setColour (kSteel.withAlpha (0.6f)); b.strokePath (s, juce::PathStrokeType (1.2f));
            b.setColour (kGreen.withAlpha (0.35f)); b.strokePath (cutCorners (vf.reduced (14.5f, 11.5f), 11.0f), juce::PathStrokeType (1.6f));
            led (b, { vf.getRight() - 25, vf.getY() + 3.5f, 5, 5 }, kLaser, true);
        }

        const auto drones = decal ("lg-drones");
        for (int v = 0; v < legion::kVoices; ++v)
        {
            alcove (b, voices[v].frame.toFloat(), voices[v].heard, v);
            if (drones.isValid())
            {
                const int cw = drones.getWidth() / 4; const auto to = voices[v].sings.expanded (10);
                b.setOpacity (voices[v].heard ? 0.85f : 0.22f);
                b.drawImage (drones, to.getX(), to.getY(), to.getWidth(), to.getHeight(), v * cw, 0, cw, drones.getHeight());
                b.setOpacity (1.0f);
            }
        }
        plate (b, sharedPlate.toFloat(), true);
        plate (b, levPlate.toFloat(), levLit);
        b.setFont (font (16.0f, true)); b.setColour (kInk);
        b.drawText ("THE FOUR TOGETHER", sharedPlate.reduced (24, 16).removeFromTop (26), juce::Justification::centredLeft);
        b.setFont (font (12.5f, true)); b.setColour (kDim);
        b.drawText ("DETAIL", detail->getX() - 58, 18, 50, 34, juce::Justification::centredRight);
        b.drawText ("BWFX ON", rackPos->getX(), 4, rackPos->getWidth(), 14, juce::Justification::centred);
    }
    g.drawImage (back, juce::Rectangle<float> (0, 0, (float) kW, (float) kH));

    led (g, lowLamp.toFloat(), kLaser, lowShown);
    g.setColour (lowShown ? kLaser.brighter (0.4f) : kDim); g.setFont (font (12.5f, true));
    g.drawText ("TOO LOW", lowLamp.getRight() + 7, lowLamp.getY() - 2, 62, 16, juce::Justification::centredLeft);

    for (auto& vo : voices)
    {
        auto r = vo.sings.toFloat();
        g.setColour (kDim); g.setFont (font (12.5f, true)); g.drawText ("SINGS", r.removeFromTop (15), juce::Justification::centred);
        g.setColour (vo.heard && vo.note.isNotEmpty() ? kGreen : kDeep); g.setFont (font (26.0f, true));
        g.drawText (vo.note.isEmpty() ? "- -" : vo.note, r.withHeight (38), juce::Justification::centred);
    }

    //  the LEVELLER's meter: 0 dB is the centre line, down runs down, lift up
    {
        const auto m = levMeter.toFloat();
        g.setColour (juce::Colours::black); g.fillRoundedRectangle (m, 3.0f);
        g.setColour (kSteel.withAlpha (0.5f)); g.drawRoundedRectangle (m, 3.0f, 1.0f);
        const float mid = m.getCentreY(), half = m.getHeight() * 0.5f - 4.0f;
        const int n = 13; const float cell = half / (float) n;
        for (int s = -1; s <= 1; s += 2)
            for (int i = 0; i < n; ++i)
            {
                const bool on = levLit && (float) s * levShown > ((float) i + 0.35f) / (float) n * kMeterDb;
                const float yy = s > 0 ? mid - 1.5f - (float) (i + 1) * cell : mid + 1.5f + (float) i * cell;
                g.setColour (on ? kGreen : kDeep.withAlpha (0.30f)); g.fillRect (m.getX() + 4, yy + 0.6f, m.getWidth() - 8, cell - 1.5f);
            }
        g.setColour (kInk.withAlpha (0.8f)); g.fillRect (m.getX() + 2, mid - 0.5f, m.getWidth() - 4, 1.0f);
        g.setColour (levLit ? kInk : kDim); g.setFont (font (12.0f));
        g.drawText (levLit ? (levShown > 0.05f ? "+" : "") + juce::String (levShown, 1) : juce::String ("off"),
                    levMeter.withY (levMeter.getBottom() + 2).withHeight (14).expanded (10, 0), juce::Justification::centred);
    }
}

// ---------------------------------------------------------------------------
void LegionEditor::refresh()
{
    visor.push();
    if (strip != nullptr) strip->refresh();
    if (overlay != nullptr && overlay->isVisible()) return;    // nothing underneath is seen

    const double fs = proc.getSampleRate() > 0 ? proc.getSampleRate() : 48000.0;
    latencyLabel.setText (juce::String (juce::roundToInt (1000.0 * proc.getLatencySamples() / fs)) + " ms delay", juce::dontSendNotification);

    bool relight = false;
    const float now = proc.detectedF0();
    for (int v = 0; v < legion::kVoices; ++v)
    {
        auto& vo = voices[v];
        const bool on = value (legion_ids::voice (v, "on")) > 0.5f, heard = proc.audible (v);
        if (heard != vo.heard) { vo.heard = heard; relight = true; }
        if (on != vo.lit || ! back.isValid())
        {
            vo.lit = on; relight = true;
            for (auto& k : vo.knobs) { k->slider.getProperties().set ("dark", ! on); k->label.setAlpha (on ? 1.0f : 0.55f); k->slider.setAlpha (on ? 1.0f : 0.72f); }
        }
        const auto n = heard && now > 40.0f ? noteName (voiceHz (proc, v, now)) : juce::String();
        if (n != vo.note) { vo.note = n; repaint (vo.sings); }
    }
    const bool lev = value (legion_ids::levOn) > 0.5f;
    if (lev != levLit || ! back.isValid())
    {
        levLit = lev; relight = true;
        for (auto& k : levKnobs) { k->slider.getProperties().set ("dark", ! lev); k->label.setAlpha (lev ? 1.0f : 0.55f); k->slider.setAlpha (lev ? 1.0f : 0.72f); }
    }
    if (relight) { back = {}; repaint(); }

    if (const bool low = proc.singerTooLow(); low != lowShown) { lowShown = low; repaint (lowLamp.expanded (12).withWidth (110)); }

    const float gdb = proc.levellerGainDb();                   // a little ballistic, so it reads
    if (std::abs (gdb - levShown) > 0.02f) { levShown += 0.3f * (gdb - levShown); repaint (levMeter.expanded (12, 18)); }
    visor.repaint();
}

bool LegionEditor::keyPressed (const juce::KeyPress& k)
{
    if (strip == nullptr || k != juce::KeyPress::spaceKey) return false;
    strip->toggle();
    return true;
}
