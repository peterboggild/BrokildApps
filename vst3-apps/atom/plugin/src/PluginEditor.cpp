#include "PluginEditor.h"
#include "MachineArt.h"      // the drum family's shared machine parts

namespace
{
    //  Kickstart's panel, and its colours, so the family sits together; the
    //  tom adds lacquered wood for the resonant head and the shell
    const juce::Colour kBack   { 0xff0e0f11 };
    const juce::Colour kPanel  { 0xff17191d };
    const juce::Colour kPanel2 { 0xff1f2227 };
    const juce::Colour kInk    { 0xffece8df };
    const juce::Colour kDim    { 0xff858c98 };
    const juce::Colour kFaint  { 0xff2c3037 };
    const juce::Colour kHot    { 0xffff5a1f };   // the heads
    const juce::Colour kSteel  { 0xff6fd0ff };   // the stick, the shell, the room
    const juce::Colour kAmber  { 0xffffb020 };   // the head's pitch

    const juce::Colour kHead   { 0xffff5a1f };
    const juce::Colour kReso   { 0xffd2784a };   // the resonant head, the shell
    const juce::Colour kKit    { 0xffe3c25a };
    const juce::Colour kHitC   { 0xffffb020 };
    const juce::Colour kEra    { 0xff36c9bd };
    const juce::Colour kEcho   { 0xff8ee06a };
    const juce::Colour kTrans  { 0xffa184ff };
    const juce::Colour kDrive  { 0xffff3d4a };
    const juce::Colour kComp   { 0xff4a7dff };
    const juce::Colour kOut    { 0xffcfd3da };

    constexpr int kW = 1400, kH = 724;

    int specIndex (const char* id)
    {
        for (int i = 0; i < at::kNumParams; ++i)
            if (std::strcmp (at::specs()[i].id, id) == 0) return i;
        return -1;
    }

    //  the family's two faces (machine-art), as Beetmachine wears them: the
    //  typewriter mono for everything read, the stencil for titles and the pad.
    //  "sans" survives as a name so the layout code reads as it did.
    juce::Font mono (float h, bool = false)    { return machineart::mono (h); }
    juce::Font sans (float h, bool = false)    { return machineart::mono (h); }
    juce::Font stencil (float h)               { return machineart::stencil (h); }

    juce::String msText (double s)
    {
        return s >= 1.0 ? juce::String (s, 2) + " s" : juce::String (juce::roundToInt (s * 1000.0)) + " ms";
    }
}

//==============================================================================
AtLook::AtLook()
{
    setColour (juce::Slider::textBoxTextColourId, kInk);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, kInk);
    setColour (juce::ComboBox::backgroundColourId, kPanel2);
    setColour (juce::ComboBox::textColourId, kInk);
    setColour (juce::ComboBox::outlineColourId, kFaint);
    setColour (juce::ComboBox::arrowColourId, kHot);
    setColour (juce::PopupMenu::backgroundColourId, kPanel2);
    setColour (juce::PopupMenu::textColourId, kInk);
    setColour (juce::PopupMenu::headerTextColourId, kHot);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, kHot.withAlpha (0.85f));
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::black);
    setColour (juce::TextButton::textColourOffId, kInk);
    setColour (juce::TextButton::textColourOnId, juce::Colours::black);
    setColour (juce::TooltipWindow::backgroundColourId, kPanel2);
    setColour (juce::TooltipWindow::textColourId, kInk);
}

void AtLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                               float a0, float a1, juce::Slider& s)
{
    const auto accent = s.findColour (juce::Slider::rotarySliderFillColourId);
    const float size = (float) juce::jmin (w, h) - 6.0f;
    const auto c = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).getCentre();
    const float r = size * 0.5f;

    const bool bip = (bool) s.getProperties()["bipolar"];
    const float aVal = a0 + pos * (a1 - a0);
    const float aFrom = bip ? (a0 + a1) * 0.5f : a0;
    juce::Path track, arc;
    track.addCentredArc (c.x, c.y, r - 2.0f, r - 2.0f, 0.0f, a0, a1, true);
    g.setColour (kFaint);
    g.strokePath (track, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    arc.addCentredArc (c.x, c.y, r - 2.0f, r - 2.0f, 0.0f, juce::jmin (aFrom, aVal), juce::jmax (aFrom, aVal), true);
    g.setColour (accent);
    g.strokePath (arc, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    {
        //  the cap: the bakelite knob decal, turned to the value; the drawn cap
        //  below is the fallback if the art is missing
        const juce::String file = s.getProperties().getWithDefault ("knob", "knob.png").toString();
        const float kd = (r - 5.0f) * 2.0f;
        if (machineart::drawKnob (g, juce::Rectangle<float> (kd, kd).withCentre (c), aVal, file.toRawUTF8(), s.isEnabled()))
            return;
    }
    const float cr = r - 8.0f;
    juce::ColourGradient cap (juce::Colour (0xff3a3f47), c.x - cr * 0.5f, c.y - cr * 0.7f,
                              juce::Colour (0xff121417), c.x + cr * 0.4f, c.y + cr * 0.8f, false);
    g.setGradientFill (cap);
    g.fillEllipse (c.x - cr, c.y - cr, cr * 2.0f, cr * 2.0f);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawEllipse (c.x - cr, c.y - cr, cr * 2.0f, cr * 2.0f, 1.0f);

    const float px = c.x + std::sin (aVal) * (cr - 3.0f), py = c.y - std::cos (aVal) * (cr - 3.0f);
    const float qx = c.x + std::sin (aVal) * (cr * 0.35f), qy = c.y - std::cos (aVal) * (cr * 0.35f);
    g.setColour (s.isEnabled() ? kInk : kDim);
    g.drawLine (qx, qy, px, py, 2.4f);
}

void AtLook::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    //  a steel-bezel push button, lit in its section colour when on
    machineart::drawSteelButton (g, b.getLocalBounds().toFloat(), b.getToggleState(),
                                 b.findColour (juce::TextButton::buttonOnColourId), over, down, b.isEnabled());
}

void AtLook::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    machineart::drawTape (g, r);                  // embossed label tape
    juce::Path tri;
    const float ax = (float) w - 14.0f, ay = (float) h * 0.5f;
    tri.addTriangle (ax - 5, ay - 3, ax + 5, ay - 3, ax, ay + 4);
    g.setColour (kHot);
    g.fillPath (tri);
}

juce::Font AtLook::getComboBoxFont (juce::ComboBox& b) { return mono (b.getHeight() > 30 ? 15.0f : 13.0f); }

void AtLook::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (8, 1, box.getWidth() - 28, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
    label.setJustificationType (juce::Justification::centredLeft);
}

juce::Font AtLook::getTextButtonFont (juce::TextButton&, int h) { return mono (juce::jmin ((float) h * 0.55f, 13.0f)); }
juce::Font AtLook::getPopupMenuFont()                          { return mono (15.0f); }

//  a knob's value box is a Label inside its Slider: the typewriter too
juce::Font AtLook::getLabelFont (juce::Label& l)
{
    if (dynamic_cast<juce::Slider*> (l.getParentComponent()) != nullptr) return mono (13.0f);
    return juce::LookAndFeel_V4::getLabelFont (l);
}

void AtLook::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool down)
{
    const float box = juce::jmin (15.0f, (float) b.getHeight() * 0.75f);
    drawTickBox (g, b, 4.0f, ((float) b.getHeight() - box) * 0.5f, box, box, b.getToggleState(), b.isEnabled(), over, down);
    g.setColour (b.findColour (juce::ToggleButton::textColourId).withMultipliedAlpha (b.isEnabled() ? 1.0f : 0.5f));
    g.setFont (mono (juce::jmin (13.0f, (float) b.getHeight() * 0.6f)));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().withTrimmedLeft (juce::roundToInt (box) + 10).withTrimmedRight (2),
                      juce::Justification::centredLeft, 1);
}

void AtLook::drawTooltip (juce::Graphics& g, const juce::String& text, int w, int h)
{
    g.setColour (kPanel2);
    g.fillRoundedRectangle (0, 0, (float) w, (float) h, 5.0f);
    g.setColour (kSteel.withAlpha (0.6f));
    g.drawRoundedRectangle (0.5f, 0.5f, (float) w - 1, (float) h - 1, 5.0f, 1.0f);
    g.setColour (kInk);
    g.setFont (sans (13.5f));
    g.drawFittedText (text, 10, 6, w - 20, h - 12, juce::Justification::centredLeft, 5);
}

juce::Rectangle<int> AtLook::getTooltipBounds (const juce::String& text, juce::Point<int> at, juce::Rectangle<int> parent)
{
    const int w = 320;
    const int lines = juce::jmax (1, (int) std::ceil (text.length() / 42.0));
    const int h = 14 + lines * 18;
    auto r = juce::Rectangle<int> (at.x + 14, at.y + 18, w, h);
    return r.constrainedWithin (parent);
}

//==============================================================================
void HitDisplay::setHit (std::vector<float> f, std::vector<float> h, double s, const at::Params& p, double b, int d)
{
    full = std::move (f); head = std::move (h); secs = s; params = p; bpm = b; drum = d;
    repaint();
}

void HitDisplay::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (kBack);
    g.fillRoundedRectangle (b, 8.0f);
    machineart::drawBezel (g, b, 8.0f);

    auto area = b.reduced (14.0f, 12.0f).withTrimmedTop (30.0f).withTrimmedBottom (18.0f);
    const float mid = area.getCentreY();

    const double steps[] = { 0.01, 0.025, 0.05, 0.1, 0.25, 0.5, 1.0 };
    double step = 1.0;
    for (double s : steps) if (secs / s <= 10.0) { step = s; break; }
    g.setFont (mono (11.0f));
    for (double t = 0.0; t <= secs + 1e-9; t += step)
    {
        const float x = area.getX() + (float) (t / secs) * area.getWidth();
        g.setColour (kFaint.withAlpha (0.8f));
        g.drawVerticalLine ((int) x, area.getY(), area.getBottom());
        g.setColour (kDim);
        const juce::String lab = step < 0.1 ? juce::String (juce::roundToInt (t * 1000.0)) + " ms"
                                            : juce::String (t, step < 1.0 ? 2 : 1) + " s";
        if (x + 64.0f < b.getRight())
            g.drawText (lab, (int) x + 3, (int) area.getBottom() + 2, 70, 14, juce::Justification::left);
    }
    g.setColour (kFaint);
    g.drawHorizontalLine ((int) mid, area.getX(), area.getRight());

    //  min/max per column, for one layer
    auto layer = [&] (const std::vector<float>& w, juce::Colour c0, float a0, float a1)
    {
        if (w.empty()) return;
        const int cols = (int) area.getWidth();
        const double per = (double) w.size() / cols;
        std::vector<float> hi ((size_t) cols), lo ((size_t) cols);
        for (int c = 0; c < cols; ++c)
        {
            const int a = (int) (c * per), z = juce::jmax (a + 1, (int) ((c + 1) * per));
            float mn = 0, mx = 0;
            for (int i = a; i < z && i < (int) w.size(); ++i) { mn = juce::jmin (mn, w[(size_t) i]); mx = juce::jmax (mx, w[(size_t) i]); }
            hi[(size_t) c] = mid - mx * area.getHeight() * 0.5f;
            lo[(size_t) c] = mid - mn * area.getHeight() * 0.5f;
        }
        juce::Path fill;
        fill.startNewSubPath (area.getX(), hi[0]);
        for (int c = 1; c < cols; ++c) fill.lineTo (area.getX() + (float) c, hi[(size_t) c]);
        for (int c = cols - 1; c >= 0; --c) fill.lineTo (area.getX() + (float) c, lo[(size_t) c]);
        fill.closeSubPath();
        juce::ColourGradient gr (c0.withAlpha (a0), area.getX(), mid, c0.withAlpha (a1), area.getRight(), mid, false);
        g.setGradientFill (gr);
        g.fillPath (fill);
    };
    //  the whole tom in steel, the heads alone in warm over it: what is not
    //  orange is the stick, the shell, the noise and the room
    layer (full, kSteel, 0.85f, 0.35f);
    layer (head, kHot, 0.95f, 0.45f);

    //  the drum's pitch, on a log axis 30 Hz .. 1 kHz, from the engine's law
    auto yOf = [&] (double hz)
    {
        const double u = (std::log2 (juce::jlimit (30.0, 1000.0, hz)) - std::log2 (30.0)) / (std::log2 (1000.0) - std::log2 (30.0));
        return area.getBottom() - (float) u * area.getHeight();
    };
    g.setFont (mono (10.5f));
    for (double hz : { 50.0, 100.0, 200.0, 500.0 })
    {
        const float y = yOf (hz);
        g.setColour (kAmber.withAlpha (0.13f));
        g.drawHorizontalLine ((int) y, area.getX(), area.getRight());
        g.setColour (kAmber.withAlpha (0.55f));
        g.drawText (hz >= 1000.0 ? "1k" : juce::String ((int) hz), (int) area.getRight() - 30, (int) y - 12, 28, 12, juce::Justification::right);
    }
    juce::Path pc;
    const int N = 400;
    const double hz0 = at::Engine::drumHz (params, drum);
    const double D = juce::jmax (0.01, params.decay * at::Engine::drumDecayMul (drum) / 1000.0), bend = juce::jmax (0.0005, params.bend / 1000.0);
    for (int i = 0; i <= N; ++i)
    {
        const double t = secs * i / N;
        if (t > D * 1.2) break;
        const double ae = std::exp (-6.9078 * t / D);
        const double semis = params.drop * std::exp (-t / bend) + params.skin * 1.5 * ae;
        const double hz = hz0 * std::pow (2.0, semis / 12.0);
        const float x = area.getX() + (float) (t / secs) * area.getWidth();
        if (i == 0) pc.startNewSubPath (x, yOf (hz)); else pc.lineTo (x, yOf (hz));
    }
    g.setColour (kAmber);
    g.strokePath (pc, juce::PathStrokeType (2.0f));

    //  the readout
    char nb[32];
    const double start = hz0 * std::pow (2.0, (params.drop + params.skin * 1.5) / 12.0);
    juce::String info = juce::String (at::kDrumName[juce::jlimit (0, at::kNumDrums - 1, drum)]) + "  "
                      + juce::String (juce::roundToInt (hz0)) + " Hz " + at::noteName ((float) hz0, nb, 32)
                      + "    STARTS " + juce::String (juce::roundToInt (start)) + " Hz"
                      + "    RINGS " + msText (D)
                      + "    RESO " + (params.reso > 0.0f ? "+" : "") + juce::String (params.reso, 1) + " st";
    if (params.echo > 0.0f)
    {
        const int ti = juce::jlimit (0, at::kNumTimes - 1, juce::roundToInt (params.time));
        info += "    ECHO " + msText (at::kTimeBeats[ti] * 60.0 / bpm);
    }
    g.setColour (kInk);
    g.setFont (mono (13.0f, true));
    g.drawText (info, (int) b.getX() + 14, (int) b.getY() + 9, (int) b.getWidth() - 250, 18, juce::Justification::left);
    g.setFont (mono (11.0f));
    g.setColour (kHot);
    g.drawText ("HEADS", (int) b.getRight() - 244, (int) b.getY() + 10, 54, 16, juce::Justification::right);
    g.setColour (kSteel);
    g.drawText ("STICK", (int) b.getRight() - 184, (int) b.getY() + 10, 52, 16, juce::Justification::right);
    g.setColour (kAmber);
    g.drawText ("PITCH (Hz)", (int) b.getRight() - 124, (int) b.getY() + 10, 110, 16, juce::Justification::right);
}

//==============================================================================
namespace
{
    juce::Rectangle<float> padArea (juce::Rectangle<float> b) { return b.withTrimmedRight (70.0f); }
    float padRadius (juce::Rectangle<float> a) { return juce::jmin (a.getWidth(), a.getHeight()) * 0.40f; }
    juce::Point<float> padCentre (juce::Rectangle<float> a) { return a.getCentre().translated (0.0f, -8.0f); }
    constexpr float kRimFrom = 0.78f;       // the hoop, out to the shell's edge at 0.94
}

void HitPad::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    machineart::drawPlate (g, b);

    auto m = b.removeFromRight (70.0f).reduced (12.0f, 16.0f);
    auto bar = [&] (juce::Rectangle<float> r, float frac, juce::Colour c, const char* label, const juce::String& val)
    {
        auto well = r.withTrimmedBottom (30.0f);
        g.setColour (kBack);
        g.fillRoundedRectangle (well, 3.0f);
        const float hgt = juce::jlimit (0.0f, 1.0f, frac) * well.getHeight();
        g.setColour (c);
        g.fillRoundedRectangle (well.withTop (well.getBottom() - hgt), 3.0f);
        g.setColour (kDim);
        g.setFont (mono (9.5f, true));
        g.drawText (label, r.withTop (well.getBottom() + 2).withHeight (12).toNearestInt(), juce::Justification::centred);
        g.setColour (kInk);
        g.drawText (val, r.withTop (well.getBottom() + 14).withHeight (12).toNearestInt(), juce::Justification::centred);
    };
    const float pkDb = 20.0f * std::log10 (juce::jmax (1.0e-5f, meterPeak));
    auto left = m.removeFromLeft (m.getWidth() * 0.5f - 2.0f);
    m.removeFromLeft (4.0f);
    bar (left, (pkDb + 48.0f) / 48.0f, kHot, "OUT", meterPeak > 1.0e-4f ? juce::String (pkDb, 0) : juce::String ("-"));
    bar (m, -meterGr / 24.0f, kComp, "GR", juce::String (meterGr, 0));

    //  the drum from above: the lacquered shell's edge, a chrome hoop (the rim
    //  shot) around the head, drawn by the family's shared pad; the hoop spans
    //  exactly kRimFrom out to the shell
    const auto a = padArea (getLocalBounds().toFloat());
    const float r = padRadius (a);
    const auto c = padCentre (a);
    machineart::drawPad (g, c, r, machineart::Pad::Tom, glow, kHot, kRimFrom, "HIT", stencil (19.0f));
    g.setColour (kDim);
    g.setFont (sans (11.5f));
    g.drawText ("head: tom   hoop: rim shot", juce::Rectangle<float> (a.getX(), c.y + r + 4, a.getWidth(), 16).toNearestInt(),
                juce::Justification::centred);
}

void HitPad::mouseDown (const juce::MouseEvent& e)
{
    //  the centre of the head is the hardest hit; the hoop is a rim shot
    const auto a = padArea (getLocalBounds().toFloat());
    const float r = padRadius (a);
    const float d = e.position.getDistanceFrom (padCentre (a)) / r;
    if (d > 1.05f) return;
    if (d >= kRimFrom) { if (onHit) onHit (1.0f, at::ART_RIM); }
    else if (onHit) onHit (juce::jlimit (0.3f, 1.0f, 1.0f - 0.7f * d / kRimFrom), at::ART_TOM);
    flash();
}

//==============================================================================
ATomEditor::Knob* ATomEditor::knobFor (const char* id)
{
    for (auto& k : knobs) if (std::strcmp (at::specs()[k->spec].id, id) == 0) return k.get();
    return nullptr;
}

ATomEditor::ATomEditor (ATomProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&look);
    setWantsKeyboardFocus (true);

    auto colourFor = [] (const char* section, const char* id)
    {
        const juce::String s (section), i (id);
        if (s == "HEAD")  return kHead;
        if (s == "RESO")  return kReso;
        if (s == "KIT")   return kKit;
        if (s == "HIT")   return kHitC;
        if (s == "ERA")   return kEra;
        if (s == "ECHO")  return kEcho;
        if (i == "attack" || i == "sustain") return kTrans;
        if (i == "drive" || i == "colour")   return kDrive;
        if (i == "comp" || i == "speed")     return kComp;
        return kOut;
    };

    for (int i = 0; i < at::kNumParams; ++i)
    {
        const auto& s = at::specs()[i];
        if (s.kind != at::K_FLOAT) continue;
        auto k = std::make_unique<Knob>();
        k->spec = i;
        k->slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 76, 18);
        k->slider.setColour (juce::Slider::rotarySliderFillColourId, colourFor (s.section, s.id));
        k->slider.setTooltip (s.hint);
        if (juce::String (s.unit) == "bi" || juce::String (s.unit) == "sst" || juce::String (s.unit) == "sct") k->slider.getProperties().set ("bipolar", true);
        if (juce::String (s.id) == "drive") k->slider.getProperties().set ("knob", "knob-red.png");
        k->slider.setDoubleClickReturnValue (true, s.def);
        k->label.setText (s.label, juce::dontSendNotification);
        k->label.setJustificationType (juce::Justification::centred);
        k->label.setFont (sans (12.5f, true));
        k->label.setColour (juce::Label::textColourId, kDim);
        addAndMakeVisible (k->slider);
        addAndMakeVisible (k->label);
        k->attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, s.id, k->slider);
        knobs.push_back (std::move (k));
    }

    // ---- ENGINE ---------------------------------------------------------------
    const int engIdx = specIndex ("engine");
    auto* engParam = proc.apvts.getParameter ("engine");
    engineAttach = std::make_unique<juce::ParameterAttachment> (*engParam, [this] (float v)
    {
        const int sel = juce::roundToInt (v);
        for (int e = 0; e < at::NUM_DRIVE_ENGINES; ++e) engineBtn[e].setToggleState (e == sel, juce::dontSendNotification);
    });
    const char* shortName[at::NUM_DRIVE_ENGINES] = { "IDLE BURN", "HYPERDRIVE", "RAZOR WING", "SUPERNOVA" };
    for (int e = 0; e < at::NUM_DRIVE_ENGINES; ++e)
    {
        auto& b = engineBtn[e];
        b.setButtonText (shortName[e]);
        b.setColour (juce::TextButton::buttonOnColourId, kDrive);
        b.setTooltip (at::specs()[engIdx].hint);
        b.onClick = [this, e] { engineAttach->setValueAsCompleteGesture ((float) e); };
        addAndMakeVisible (b);
    }
    engineAttach->sendInitialUpdate();
    auto smallLabel = [this] (juce::Label& l, const char* text)
    {
        l.setText (text, juce::dontSendNotification);
        l.setFont (sans (12.5f, true));
        l.setColour (juce::Label::textColourId, kDim);
        l.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (l);
    };
    smallLabel (engineLabel, "ENGINE");

    // ---- TIME and KEYS ------------------------------------------------------
    auto choiceBox = [this] (juce::ComboBox& box, const char* id)
    {
        const auto& s = at::specs()[specIndex (id)];
        const auto items = juce::StringArray::fromTokens (s.choices, "|", "");
        for (int i = 0; i < items.size(); ++i) box.addItem (items[i], i + 1);
        box.setTooltip (s.hint);
        addAndMakeVisible (box);
    };
    choiceBox (timeBox, "time");
    choiceBox (keysBox, "keys");
    timeAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "time", timeBox);
    keysAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "keys", keysBox);
    smallLabel (timeLabel, "TIME");
    smallLabel (keysLabel, "KEYS");
    bpmLabel.setFont (mono (11.5f));
    bpmLabel.setColour (juce::Label::textColourId, kDim);
    bpmLabel.setJustificationType (juce::Justification::centred);
    bpmLabel.setTooltip ("The tempo the echo follows: the host's, or 120 on its own.");
    shownBpm = proc.hostBpm();
    bpmLabel.setText (juce::String (juce::roundToInt (shownBpm)) + " BPM", juce::dontSendNotification);
    addAndMakeVisible (bpmLabel);

    // ---- presets -----------------------------------------------------------
    refreshPresetBox();
    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id > 0) { proc.setCurrentProgram (id - 1); dirty = true; }
    };
    addAndMakeVisible (presetBox);
    prevBtn.onClick = [this] { stepPreset (-1); };
    nextBtn.onClick = [this] { stepPreset (+1); };
    for (auto* b : { &prevBtn, &nextBtn, &saveBtn, &loadBtn })
    {
        b->setColour (juce::TextButton::buttonOnColourId, kHot);
        addAndMakeVisible (*b);
    }
    saveBtn.setTooltip ("Save these toms as a patch in Documents\\Brokild patches\\ATom.");
    loadBtn.setTooltip ("Load a patch.");
    saveBtn.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Save toms", proc.patchFolder().getChildFile (proc.currentName() + ".json"), "*.json");
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                                  | juce::FileBrowserComponent::warnAboutOverwriting,
                              [this] (const juce::FileChooser& fc)
                              {
                                  auto f = fc.getResult();
                                  if (f == juce::File()) return;
                                  if (! f.hasFileExtension ("json")) f = f.withFileExtension ("json");
                                  proc.saveUserPatch (f, f.getFileNameWithoutExtension());
                                  refreshPresetBox();
                              });
    };
    loadBtn.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Load toms", proc.patchFolder(), "*.json");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& fc)
                              {
                                  const auto f = fc.getResult();
                                  if (f.existsAsFile() && proc.loadUserPatch (f)) { refreshPresetBox(); dirty = true; }
                              });
    };

    // ---- the view: SIMPLE or ADVANCED -------------------------------------------------
    for (auto* b : { &simpleBtn, &advBtn })
    {
        b->setClickingTogglesState (false);
        b->setColour (juce::TextButton::buttonOnColourId, kHot);
        addAndMakeVisible (*b);
    }
    simpleBtn.setTooltip ("The controls a basic tom needs. The others keep their settings: switching the view never changes the sound.");
    advBtn.setTooltip ("Every control.");
    simpleBtn.onClick = [this] { proc.setAdvancedView (false); applyView(); };
    advBtn.onClick    = [this] { proc.setAdvancedView (true);  applyView(); };
    editsBtn.setColour (juce::TextButton::buttonOnColourId, kHot);
    editsBtn.onClick = [this]
    {
        if (proc.hiddenEdits() > 0) proc.resetHidden();
        else if (proc.canUndoReset()) proc.undoReset();
        refreshEdits();
    };
    addChildComponent (editsBtn);

    // ---- the tom: the display, the pad, the six drums ---------------------------
    addAndMakeVisible (display);
    pad.onHit = [this] (float v, int artic) { proc.triggerFromUI (v, artic); };
    addAndMakeVisible (pad);
    auto* tomParam = proc.apvts.getParameter ("tom");
    tomAttach = std::make_unique<juce::ParameterAttachment> (*tomParam, [this] (float v)
    {
        const int sel = juce::roundToInt (v);
        for (int d = 0; d < at::kNumDrums; ++d) drumBtn[d].setToggleState (d == sel, juce::dontSendNotification);
        dirty = true;
    });
    const char* sizes[at::kNumDrums] = { "10\"", "12\"", "13\"", "14\"", "16\"", "18\"" };
    for (int d = 0; d < at::kNumDrums; ++d)
    {
        auto& b = drumBtn[d];
        b.setButtonText (sizes[d]);
        b.setColour (juce::TextButton::buttonOnColourId, kKit);
        b.setTooltip (juce::String (at::kDrumName[d]) + (d >= 4 ? " tom" : " rack tom")
                      + ": select it and play it (key " + juce::String (d + 1) + ", GM note " + juce::String (at::kDrumGm[d]) + ").");
        b.onClick = [this, d] { tomAttach->setValueAsCompleteGesture ((float) d); proc.triggerFromUI (1.0f, at::ART_TOM, d); pad.flash(); };
        addAndMakeVisible (b);
    }
    tomAttach->sendInitialUpdate();
    smallLabel (drumsLabel, "RACK TOMS          FLOOR TOMS");

    for (int i = 0; i < at::kNumParams; ++i)
        proc.apvts.addParameterListener (at::specs()[i].id, this);

    setSize (kW, kH);
    applyView();
    rebuildDisplay();
    lastHits = proc.hitCount();
    startTimerHz (30);
}

ATomEditor::~ATomEditor()
{
    stopTimer();
    for (int i = 0; i < at::kNumParams; ++i)
        proc.apvts.removeParameterListener (at::specs()[i].id, this);
    setLookAndFeel (nullptr);
}

void ATomEditor::refreshPresetBox()
{
    presetBox.clear (juce::dontSendNotification);
    juce::String bank;
    for (int i = 0; i < at::numPresets(); ++i)
    {
        const auto& pr = at::preset (i);
        if (bank != pr.bank) { bank = pr.bank; if (bank != "INIT") presetBox.addSectionHeading (bank); }
        presetBox.addItem (pr.name, i + 1);
    }
    const int cur = proc.getCurrentProgram();
    shownProgram = cur; shownName = proc.currentName();
    if (proc.currentName() == at::preset (cur).name) presetBox.setSelectedId (cur + 1, juce::dontSendNotification);
    else presetBox.setText (proc.currentName(), juce::dontSendNotification);
}

void ATomEditor::stepPreset (int delta)
{
    const int n = at::numPresets();
    proc.setCurrentProgram ((proc.getCurrentProgram() + delta + n) % n);
    refreshPresetBox();
    dirty = true;
}

void ATomEditor::parameterChanged (const juce::String&, float) { dirty = true; }

void ATomEditor::applyView()
{
    const bool adv = proc.advancedView();
    simpleBtn.setToggleState (! adv, juce::dontSendNotification);
    advBtn.setToggleState (adv, juce::dontSendNotification);
    editsBtn.setVisible (! adv);
    shownEdits = -1;
    refreshEdits();
    resized();
    repaint();
}

void ATomEditor::refreshEdits()
{
    const int n = proc.hiddenEdits();
    const bool undo = n == 0 && proc.canUndoReset();
    if (n == shownEdits && undo == shownUndo) return;
    shownEdits = n; shownUndo = undo;
    if (n > 0)
    {
        editsBtn.setButtonText (juce::String (n) + (n == 1 ? " HIDDEN EDIT" : " HIDDEN EDITS"));
        editsBtn.setTooltip (juce::String (n) + " control" + (n == 1 ? "" : "s") + " hidden in this view "
                             + (n == 1 ? "differs" : "differ") + " from the sound as it was loaded, and still "
                             + (n == 1 ? "shapes" : "shape") + " it. Click to put them back as loaded (it can be undone), or open ADVANCED to see them.");
    }
    else if (undo)
    {
        editsBtn.setButtonText ("UNDO RESET");
        editsBtn.setTooltip ("Bring back the hidden controls as they were before the reset.");
    }
    else
    {
        editsBtn.setButtonText ("NO HIDDEN EDITS");
        editsBtn.setTooltip ("Every control hidden in this view is as the sound was loaded.");
    }
    editsBtn.setToggleState (n > 0, juce::dontSendNotification);
    editsBtn.setEnabled (n > 0 || undo);
}

void ATomEditor::rebuildDisplay()
{
    dirty = false;
    const auto p = proc.currentParams();
    const double bpm = proc.hostBpm();
    const double sr = 24000.0;
    const int ti = juce::jlimit (0, at::kNumTimes - 1, juce::roundToInt (p.time));
    const int drum = juce::jlimit (0, at::kNumDrums - 1, juce::roundToInt (p.tom));
    double len = p.decay * at::Engine::drumDecayMul (drum) / 1000.0;
    //  most of a tom's -60 dB tail is invisible at this scale: show two
    //  thirds of it, and a little of the room
    len = len * 0.66 + p.room * 0.8;
    if (p.gate > 0.0f) len = juce::jmin (len, p.gate / 1000.0 + 0.05);
    if (p.echo > 0.0f) len = juce::jmax (len, at::kTimeBeats[ti] * 60.0 / bpm * 2.3);
    const double secs = juce::jlimit (0.15, 3.5, len);
    //  the preview engine's own latency is taken off so t = 0 is the hit
    const int lat = at::Engine::kDecimatorLatency + (int) std::lround (0.0015 * sr);
    const int n = (int) (secs * sr) + lat;
    std::vector<float> full, head;
    at::Engine::renderHit (p, sr, drum, at::ART_TOM, 1.0f, full, n);
    at::Params hp = p;
    hp.stick = 0.0f; hp.shell = 0.0f; hp.noise = 0.0f; hp.buzz = 0.0f; hp.room = 0.0f; hp.echo = 0.0f;
    hp.strike = juce::jmin (hp.strike, 0.69f);        // the head, not the hoop
    at::Engine::renderHit (hp, sr, drum, at::ART_TOM, 1.0f, head, n);
    full.erase (full.begin(), full.begin() + lat);
    head.erase (head.begin(), head.begin() + lat);
    display.setHit (std::move (full), std::move (head), secs, p, bpm, drum);
}

void ATomEditor::timerCallback()
{
    const double bpm = proc.hostBpm();
    if (std::abs (bpm - shownBpm) > 0.05)
    {
        shownBpm = bpm;
        bpmLabel.setText (juce::String (bpm, bpm == std::round (bpm) ? 0 : 1) + " BPM", juce::dontSendNotification);
        dirty = true;
    }
    if (dirty && ++ticks >= 2) { ticks = 0; rebuildDisplay(); }
    //  a drum hit from MIDI lights its button for a moment
    if (const int ld = proc.lastDrum(); ld != shownDrum && ld >= 0) shownDrum = ld;
    if (proc.getCurrentProgram() != shownProgram || proc.currentName() != shownName) refreshPresetBox();
    if (! proc.advancedView() && (ticks == 0 || dirty)) refreshEdits();
    const int h = proc.hitCount();
    if (h != lastHits) { lastHits = h; pad.flash(); }
    pad.decay();
    pad.meterPeak = juce::jmax (proc.meterPeak(), pad.meterPeak * 0.85f);
    pad.meterGr = proc.meterGrDb();
    pad.repaint();
}

bool ATomEditor::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress::spaceKey) { proc.triggerFromUI (1.0f, at::ART_TOM); return true; }
    const auto c = juce::CharacterFunctions::toLowerCase (k.getTextCharacter());
    if (c == 'r') { proc.triggerFromUI (1.0f, at::ART_RIM); return true; }
    if (c >= '1' && c <= '6') { proc.triggerFromUI (1.0f, at::ART_TOM, (int) (c - '1')); pad.flash(); return true; }
    return false;
}

//==============================================================================
void ATomEditor::paint (juce::Graphics& g)
{
    //  the machine: the family's cast-iron ground, darker
    machineart::drawGround (g, getLocalBounds().toFloat(), "ground-kick.jpg", 0.75f, 0.40f);

    auto head = getLocalBounds().removeFromTop (64);
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRect (head);
    g.setColour (kSteel);
    g.fillRect (0, 62, getWidth(), 2);
    //  the enamel nameplate: the family's BLANK plate, lettered here in worn
    //  cream capitals, as Beetmachine's
    auto plate = juce::Rectangle<float> (12.0f, 6.0f, 200.0f, 50.0f);
    const auto plateImg = machineart::image ("plate-blank.png");
    if (plateImg.isValid())
        machineart::drawNineSlice (g, plateImg, plate, 52, 13.0f);
    else
    {
        g.setColour (juce::Colour (0xff0c0d0e));
        g.fillRoundedRectangle (plate.reduced (0, 6), 4.0f);
    }
    {
        auto words = plate.reduced (24.0f, 9.0f);
        g.setFont (stencil (27.0f));
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.drawText ("ATOM", words.translated (1.0f, 1.2f), juce::Justification::centred, false);
        g.setColour (juce::Colour (0xffe8e0cf));
        g.drawText ("ATOM", words, juce::Justification::centred, false);
        juce::Random chips (23);                          // wear, seeded so it never moves
        g.setColour (juce::Colour (0xff15171a).withAlpha (0.75f));
        for (int i = 0; i < 40; ++i)
            g.fillEllipse (words.getX() + chips.nextFloat() * words.getWidth(), words.getY() + chips.nextFloat() * words.getHeight(),
                           0.8f + chips.nextFloat() * 1.6f, 0.8f + chips.nextFloat() * 1.2f);
    }
    g.setColour (kInk.withAlpha (0.7f));
    g.setFont (mono (11.0f));
    g.drawText (juce::String ("BROKILD  ") + AT_BUILD_ID, (int) plate.getRight() + 10, 38, 150, 14, juce::Justification::left);
    g.setColour (kDim);
    g.drawText ("TOMS, 10 TO 18 INCHES", (int) plate.getRight() + 10, 20, 200, 14, juce::Justification::left);

    for (const auto& s : sections)
    {
        machineart::drawPlate (g, s.r.toFloat());
        g.setColour (s.colour);
        g.fillRoundedRectangle (s.r.toFloat().removeFromTop (3.0f).reduced (8.0f, 0.0f), 1.5f);
        g.setFont (stencil (14.5f));
        g.drawText (s.title, s.r.getX() + 12, s.r.getY() + 8, s.r.getWidth() - 24, 16, juce::Justification::left);
    }
}

void ATomEditor::layoutKnobs (juce::Rectangle<int> area, std::initializer_list<const char*> ids)
{
    const int n = (int) ids.size();
    const int w = area.getWidth() / juce::jmax (1, n);
    for (const char* id : ids)
    {
        auto cell = area.removeFromLeft (w);
        if (auto* k = knobFor (id))
        {
            k->label.setBounds (cell.removeFromTop (16));
            k->slider.setBounds (cell.reduced (2, 0));
        }
    }
}

void ATomEditor::resized()
{
    sections.clear();

    presetBox.setBounds (470, 14, 360, 36);
    prevBtn.setBounds (430, 14, 34, 36);
    nextBtn.setBounds (836, 14, 34, 36);
    saveBtn.setBounds (kW - 180, 16, 76, 32);
    simpleBtn.setBounds (884, 16, 84, 32);
    advBtn.setBounds (972, 16, 102, 32);
    editsBtn.setBounds (1078, 16, 136, 32);

    //  the view: every knob the layout below does not place is hidden
    const bool adv = proc.advancedView();
    for (auto& k : knobs)
    {
        const bool show = adv || at::inSimpleView (at::specs()[k->spec].id);
        k->slider.setVisible (show); k->label.setVisible (show);
    }
    loadBtn.setBounds (kW - 96, 16, 76, 32);

    // the tom: the display, the pad, and the six drums under it
    display.setBounds (16, 76, 980, 256);
    const int px = 1008, pw = kW - 16 - px;
    pad.setBounds (px, 76, pw, 196);
    drumsLabel.setBounds (px, 274, pw, 16);
    {
        auto row = juce::Rectangle<int> (px, 294, pw, 38);
        const int gap = 6, bw = (row.getWidth() - gap * (at::kNumDrums - 1)) / at::kNumDrums;
        for (int d = 0; d < at::kNumDrums; ++d)
        {
            drumBtn[d].setBounds (row.removeFromLeft (bw));
            row.removeFromLeft (gap);
        }
    }

    auto sec = [&] (const char* title, juce::Colour c, juce::Rectangle<int> r)
    {
        sections.push_back ({ title, c, r });
        return r.reduced (8, 0).withTrimmedTop (30).withTrimmedBottom (10);
    };

    const int y1 = 344, h1 = 172;
    if (! adv)
    {
        // SIMPLE, row 1: the drum | the hit;  row 2: ROOM | ECHO | ATTACK | DRIVE | COMP | OUT
        layoutKnobs (sec ("DRUM", kHead, { 16, y1, 966, h1 }), { "tune", "spread", "decay", "ring", "reso" });
        layoutKnobs (sec ("HIT", kHitC, { 994, y1, kW - 16 - 994, h1 }), { "strike", "stick" });
        const int y2 = y1 + h1 + 12, h2 = kH - 16 - y2;
        layoutKnobs (sec ("ROOM", kEra, { 16, y2, 150, h2 }), { "room" });
        auto echoS = sec ("ECHO", kEcho, { 178, y2, 197, h2 });
        {
            auto col = echoS.removeFromRight (100);
            layoutKnobs (echoS, { "echo" });
            timeLabel.setBounds (col.removeFromTop (16));
            col.removeFromTop (8);
            timeBox.setBounds (col.removeFromTop (30).reduced (4, 0));
            col.removeFromTop (8);
            bpmLabel.setBounds (col.removeFromTop (18));
        }
        layoutKnobs (sec ("ATTACK", kTrans, { 387, y2, 150, h2 }), { "attack" });
        auto driveS = sec ("DRIVE", kDrive, { 549, y2, 262, h2 });
        {
            auto engineCol = driveS.removeFromLeft (124);
            engineLabel.setBounds (engineCol.removeFromTop (16));
            engineCol.removeFromTop (2);
            const int bh = juce::jmin (26, (engineCol.getHeight() - 6) / at::NUM_DRIVE_ENGINES);
            for (auto& b : engineBtn) b.setBounds (engineCol.removeFromTop (bh).reduced (4, 2));
            layoutKnobs (driveS, { "drive" });
        }
        layoutKnobs (sec ("COMP", kComp, { 823, y2, 150, h2 }), { "comp" });
        auto outS = sec ("OUT", kOut, { 985, y2, kW - 16 - 985, h2 });
        {
            auto keyRow = outS.removeFromBottom (28);
            keysLabel.setBounds (keyRow.removeFromLeft (52));
            keysBox.setBounds (keyRow.reduced (2, 0));
            outS.removeFromBottom (4);
            layoutKnobs (outS, { "level", "velo" });
        }
        return;
    }

    // row 1: HEAD | RESO | KIT and HIT
    layoutKnobs (sec ("HEAD",  kHead,  { 16,   y1, 576, h1 }), { "tune", "drop", "bend", "tension", "otbend", "decay", "wave", "skin", "ring", "body" });
    layoutKnobs (sec ("RESO",  kReso,  { 604,  y1, 428, h1 }), { "reso", "bloom", "overtone", "split", "ottune", "shell", "buzz" });
    layoutKnobs (sec ("KIT  -  HIT", kHitC, { 1044, y1, kW - 16 - 1044, h1 }), { "spread", "strike", "stick", "contact", "highs", "noise" });

    // row 2: ERA | ECHO | TRANSIENT | DRIVE | COMP | OUT
    const int y2 = y1 + h1 + 12, h2 = kH - 16 - y2;
    layoutKnobs (sec ("ERA", kEra, { 16, y2, 259, h2 }), { "grit", "room", "gate" });

    auto echo = sec ("ECHO", kEcho, { 287, y2, 197, h2 });
    {
        auto col = echo.removeFromRight (100);
        layoutKnobs (echo, { "echo" });
        timeLabel.setBounds (col.removeFromTop (16));
        col.removeFromTop (8);
        timeBox.setBounds (col.removeFromTop (30).reduced (4, 0));
        col.removeFromTop (8);
        bpmLabel.setBounds (col.removeFromTop (18));
    }

    layoutKnobs (sec ("TRANSIENT", kTrans, { 496, y2, 178, h2 }), { "attack", "sustain" });

    auto drive = sec ("DRIVE", kDrive, { 686, y2, 302, h2 });
    {
        auto engineCol = drive.removeFromLeft (124);
        engineLabel.setBounds (engineCol.removeFromTop (16));
        engineCol.removeFromTop (2);
        const int bh = juce::jmin (26, (engineCol.getHeight() - 6) / at::NUM_DRIVE_ENGINES);
        for (auto& b : engineBtn) b.setBounds (engineCol.removeFromTop (bh).reduced (4, 2));
        layoutKnobs (drive, { "drive", "colour" });
    }
    layoutKnobs (sec ("COMP", kComp, { 1000, y2, 178, h2 }), { "comp", "speed" });

    auto out = sec ("OUT", kOut, { 1190, y2, kW - 16 - 1190, h2 });
    {
        auto keyRow = out.removeFromBottom (28);
        keysLabel.setBounds (keyRow.removeFromLeft (52));
        keysBox.setBounds (keyRow.reduced (2, 0));
        out.removeFromBottom (4);
        layoutKnobs (out, { "level", "velo" });
    }
}
