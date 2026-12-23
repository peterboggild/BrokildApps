#include "PluginEditor.h"
#include "../../../shared/MixalotNames.h"
#include "../../../shared/MixalotTitle.h"
#include "MachineArt.h"      // the drum family's shared machine parts

namespace
{
    const juce::Colour kBack   { 0xff0d0e10 };
    const juce::Colour kPanel2 { 0xff1f2227 };
    const juce::Colour kInk    { 0xffece8df };
    const juce::Colour kDim    { 0xff858c98 };
    const juce::Colour kFaint  { 0xff2c3037 };
    const juce::Colour kHot    { 0xffffa21f };   // the house accent: amber
    const juce::Colour kWarn   { 0xffff6a5a };
    const juce::Colour kGood   { 0xff3fd6a6 };
    const juce::Colour kIo     { 0xffcfd3da };
    //  the CHAIN page: the Bus Strip's colours for the same blocks
    const juce::Colour kBand[4] = { juce::Colour (0xffff6a2a), juce::Colour (0xffffd23a),
                                    juce::Colour (0xff3fd6a6), juce::Colour (0xff6aa8ff) };
    const juce::Colour kFilt  { 0xff36c9bd };
    const juce::Colour kComp  { 0xff4aa8ff };
    const juce::Colour kLim   { 0xffff5f4a };
    //  EXPORT CLEAN has a colour no other control on the master uses
    const juce::Colour kClean { 0xffb58cff };

    constexpr int kW = 1240, kH = 744, kCol = 70, kKnobH = 98;

    //  a bus type's colour, the same in every Mixalot panel
    juce::Colour busColour (int type)
    {
        static const juce::Colour c[6] = { juce::Colour (0xffffa21f), juce::Colour (0xffff6a2a), juce::Colour (0xff3fd6a6),
                                           juce::Colour (0xff6aa8ff), juce::Colour (0xffff7ab8), juce::Colour (0xffb9c0c8) };
        return c[juce::jlimit (0, 5, type)];
    }

    juce::Font mono (float h)    { return machineart::mono (h); }
    juce::Font stencil (float h) { return machineart::stencil (h); }

    //  painted text that does not fit its box, counted so the harness can see it
    int gMisfits = 0;
    juce::StringArray gMisfitText, gPainted;
    void text (juce::Graphics& g, const juce::String& t, juce::Rectangle<int> r, juce::Justification j)
    {
        if (juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), t) > (float) r.getWidth()) { ++gMisfits; gMisfitText.addIfNotAlreadyThere (t); }
        gPainted.addIfNotAlreadyThere (t);
        g.drawText (t, r, j, true);
    }

    //  a name the user typed can be any length: shorten it to its column, visibly
    juce::String fitName (const juce::Font& f, juce::String s, int w)
    {
        if (juce::GlyphArrangement::getStringWidth (f, s) <= (float) w) return s;
        while (s.isNotEmpty() && juce::GlyphArrangement::getStringWidth (f, s + "..") > (float) w) s = s.dropLastCharacters (1);
        return s + "..";
    }

    juce::String db1 (float v) { return (v > 0.05f ? "+" : "") + juce::String (v, 1); }
}

int  MixMasterEditor::paintedTextMisfits()      { return gMisfits; }
void MixMasterEditor::resetPaintedTextMisfits() { gMisfits = 0; gMisfitText.clear(); gPainted.clear(); }
juce::StringArray MixMasterEditor::paintedTextMisfitList() { return gMisfitText; }
juce::StringArray MixMasterEditor::paintedTexts() { return gPainted; }

//==============================================================================
MmLook::MmLook()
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
    setColour (juce::ScrollBar::thumbColourId, kDim.withAlpha (0.6f));
}

void MmLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    const auto accent = s.findColour (juce::Slider::rotarySliderFillColourId);
    const float size = (float) juce::jmin (w, h) - 4.0f;
    const auto c = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).getCentre();
    const float r = size * 0.5f;
    const float aVal = a0 + pos * (a1 - a0);
    //  OUT is bipolar: its arc starts at 0 dB
    const double zp = (s.getMinimum() < 0.0 && s.getMaximum() > 0.0) ? s.valueToProportionOfLength (0.0) : 0.0;
    const float aFrom = a0 + (float) zp * (a1 - a0);
    juce::Path track, arc;
    track.addCentredArc (c.x, c.y, r - 2.0f, r - 2.0f, 0.0f, a0, a1, true);
    g.setColour (kFaint);
    g.strokePath (track, juce::PathStrokeType (3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    arc.addCentredArc (c.x, c.y, r - 2.0f, r - 2.0f, 0.0f, juce::jmin (aFrom, aVal), juce::jmax (aFrom, aVal), true);
    g.setColour (s.isEnabled() ? accent : accent.withAlpha (0.30f));
    g.strokePath (arc, juce::PathStrokeType (3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    const float kd = (r - 5.0f) * 2.0f;
    if (machineart::drawKnob (g, juce::Rectangle<float> (kd, kd).withCentre (c), aVal, "knob.png", s.isEnabled())) return;
    g.setColour (juce::Colour (0xff2a2e34));
    g.fillEllipse (juce::Rectangle<float> (kd, kd).withCentre (c));
    g.setColour (kInk);
    g.drawLine (c.x, c.y, c.x + std::sin (aVal) * kd * 0.45f, c.y - std::cos (aVal) * kd * 0.45f, 2.2f);
}

void MmLook::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                               juce::Slider::SliderStyle, juce::Slider& s)
{
    const auto accent = s.findColour (juce::Slider::rotarySliderFillColourId).withMultipliedAlpha (s.isEnabled() ? 1.0f : 0.35f);
    const auto well = juce::Rectangle<float> ((float) x, (float) y + (float) h * 0.5f - 3.0f, (float) w, 6.0f);
    g.setColour (kBack);
    g.fillRoundedRectangle (well, 3.0f);
    g.setColour (kFaint.brighter (0.2f));
    g.drawRoundedRectangle (well, 3.0f, 1.0f);
    g.setColour (accent);
    g.fillRoundedRectangle (well.withRight (juce::jlimit (well.getX(), well.getRight(), pos)), 3.0f);
    const auto thumb = juce::Rectangle<float> (8.0f, (float) h - 4.0f).withCentre ({ pos, (float) y + (float) h * 0.5f });
    juce::ColourGradient tg (juce::Colour (0xffc9cfd4), thumb.getX(), thumb.getY(), juce::Colour (0xff4f575d), thumb.getX(), thumb.getBottom(), false);
    g.setGradientFill (tg);
    g.fillRoundedRectangle (thumb, 2.0f);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawRoundedRectangle (thumb, 2.0f, 1.0f);
}

//  a switch that is out (disabled - a block that is off, or EXPORT CLEAN) is never
//  drawn lit, whatever it holds: unlit steel, its caption dimmed
void MmLook::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    machineart::drawSteelButton (g, b.getLocalBounds().toFloat(), b.getToggleState() && b.isEnabled(),
                                 b.findColour (juce::TextButton::buttonOnColourId), over, down, b.isEnabled());
}

void MmLook::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    machineart::drawTape (g, r);
    juce::Path tri;
    const float ax = (float) w - 16.0f, ay = (float) h * 0.5f;
    tri.addTriangle (ax - 5, ay - 3, ax + 5, ay - 3, ax, ay + 4);
    g.setColour (kHot);
    g.fillPath (tri);
}

juce::Font MmLook::getComboBoxFont (juce::ComboBox&) { return mono (14.0f); }

void MmLook::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (10, 1, box.getWidth() - 32, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
    label.setJustificationType (juce::Justification::centredLeft);
}

void MmLook::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    const bool lit = b.getToggleState() && b.isEnabled();
    g.setFont (getTextButtonFont (b, b.getHeight()));
    g.setColour (b.findColour (lit ? juce::TextButton::textColourOnId : juce::TextButton::textColourOffId)
                  .withMultipliedAlpha (b.isEnabled() ? 1.0f : 0.5f));
    const int yIndent = juce::jmin (4, b.proportionOfHeight (0.3f));
    const int corner = juce::jmin (b.getHeight(), b.getWidth()) / 2;
    const int fontH = juce::roundToInt (g.getCurrentFont().getHeight() * 0.6f);
    const int left = juce::jmin (fontH, 2 + corner / (b.isConnectedOnLeft() ? 4 : 2)), right = juce::jmin (fontH, 2 + corner / (b.isConnectedOnRight() ? 4 : 2));
    const int textW = b.getWidth() - left - right;
    if (textW > 0)
        g.drawFittedText (b.getButtonText(), left, yIndent, textW, b.getHeight() - yIndent * 2,
                          juce::Justification::centred, 2);
}

juce::Font MmLook::getTextButtonFont (juce::TextButton& b, int h)
{
    //  the house size; a long caption steps down to fit, not below 9.5
    float sz = juce::jmin ((float) h * 0.55f, 12.5f);
    while (sz > 9.5f && juce::GlyphArrangement::getStringWidth (mono (sz), b.getButtonText()) > (float) b.getWidth() - 8.0f) sz -= 0.5f;
    return mono (sz);
}

juce::Font MmLook::getPopupMenuFont() { return mono (14.5f); }

juce::Font MmLook::getLabelFont (juce::Label& l)
{
    if (dynamic_cast<juce::Slider*> (l.getParentComponent()) != nullptr) return mono (12.0f);
    return juce::LookAndFeel_V4::getLabelFont (l);
}

void MmLook::drawTooltip (juce::Graphics& g, const juce::String& t, int w, int h)
{
    g.setColour (kPanel2);
    g.fillRoundedRectangle (0, 0, (float) w, (float) h, 5.0f);
    g.setColour (kHot.withAlpha (0.6f));
    g.drawRoundedRectangle (0.5f, 0.5f, (float) w - 1, (float) h - 1, 5.0f, 1.0f);
    g.setColour (kInk);
    g.setFont (mono (13.0f));
    g.drawFittedText (t, 10, 6, w - 20, h - 12, juce::Justification::centredLeft, 10);
}

juce::Rectangle<int> MmLook::getTooltipBounds (const juce::String& t, juce::Point<int> at, juce::Rectangle<int> parent)
{
    const int w = 380;
    const int lines = juce::jmax (1, (int) std::ceil (t.length() / 44.0));
    return juce::Rectangle<int> (at.x + 14, at.y + 18, w, 14 + lines * 17).constrainedWithin (parent);
}

//==============================================================================
//  THE BUS LIST
const MmBusRows::Col* MmBusRows::cols()
{
    static const Col c[kNumCols] = {
        { "TRACK",     62, 110 }, { "BUS", 176, 66 }, { "LOCKS", 246, 136 }, { "LOUDNESS (S)", 396, 140 },
        { "OUT",      540,  66 }, { "LISTEN", 610, 108 }, { "AFTER LISTEN ALL", 722, 238 },
    };
    return c;
}

juce::String MmBusRows::lockCodes (uint32_t l)
{
    if ((l & mixlink::kAllLocks) == mixlink::kAllLocks) return "ALL";
    juce::StringArray a;
    if (l & mixlink::L_INPUT) a.add ("IN");
    if (l & mixlink::L_EQ)    a.add ("EQ");
    if (l & mixlink::L_COMP)  a.add ("CP");
    if (l & mixlink::L_TRANS) a.add ("TR");
    if (l & mixlink::L_SAT)   a.add ("ST");
    if (l & mixlink::L_DS)    a.add ("DS");
    if (l & mixlink::L_OUT)   a.add ("OUT");
    return a.joinIntoString (" ");
}

MmBusRows::MmBusRows (MixMasterProcessor& p) : proc (p)
{
    for (int i = 0; i < mixlink::kBuses; ++i)
    {
        editSlot[i] = -1;
        auto& b = edit[i];
        b.setButtonText ("EDIT");
        b.setColour (juce::TextButton::buttonOnColourId, kHot);
        b.setTooltip ("EDIT: open this bus's own panel here, in the master. Every change goes to the bus;"
                      " BACK TO THE MIX returns to this list.");
        b.onClick = [this, i] { if (onEdit != nullptr && editSlot[i] >= 0) onEdit (editSlot[i]); };
        addChildComponent (b);
    }
}

juce::TextButton* MmBusRows::editButtonFor (int slot)
{
    for (int i = 0; i < mixlink::kBuses; ++i) if (edit[i].isVisible() && editSlot[i] == slot) return &edit[i];
    return nullptr;
}

void MmBusRows::refresh()
{
    const auto& bv = proc.buses();
    const int n = (int) bv.size();
    const int h = n * kRowH;
    if (getHeight() != h) setSize (getWidth(), h);
    for (int i = 0; i < mixlink::kBuses; ++i)
    {
        const bool on = i < n;
        editSlot[i] = on ? bv[(size_t) i].slot : -1;
        edit[i].setVisible (on);
        if (on)
        {
            edit[i].setBounds (8, i * kRowH + 8, 48, kRowH - 16);
            edit[i].setEnabled (proc.isMaster());       // one master edits the session
        }
    }
    repaint();
}

void MmBusRows::paint (juce::Graphics& g)
{
    const auto& bv = proc.buses();
    const auto& rep = proc.lastReport();
    const auto* c = cols();
    std::vector<bool> used (rep.bus.size(), false);
    for (int i = 0; i < (int) bv.size(); ++i)
    {
        const auto& b = bv[(size_t) i];
        const int y = i * kRowH;
        const auto row = juce::Rectangle<int> (0, y, getWidth(), kRowH);
        g.setColour (i % 2 == 0 ? juce::Colours::white.withAlpha (0.035f) : juce::Colours::transparentBlack);
        g.fillRect (row.reduced (0, 1));
        auto cell = [&] (int k) { return juce::Rectangle<int> (c[k].x, y, c[k].w, kRowH); };

        //  the track and the bus type
        const juce::String name = b.name.empty() ? juce::String ("(unnamed)") : juce::String (juce::CharPointer_UTF8 (b.name.c_str()));
        g.setFont (mono (13.0f));
        g.setColour (b.name.empty() ? kDim : kInk);
        text (g, fitName (g.getCurrentFont(), name, c[0].w), cell (0), juce::Justification::centredLeft);
        g.setFont (mono (12.0f));
        g.setColour (busColour (b.busType));
        text (g, bs::bus (b.busType).name, cell (1), juce::Justification::centredLeft);

        //  the locks
        const auto lc = cell (2);
        if ((b.locks & mixlink::kAllLocks) == 0)
        {
            g.setColour (kDim.withAlpha (0.6f));
            g.setFont (mono (11.0f));
            text (g, "-", lc, juce::Justification::centredLeft);
        }
        else
        {
            mixalot::drawPadlock (g, lc.withWidth (16).toFloat().withSizeKeepingCentre (14.0f, 17.0f), true, kHot, kDim);
            g.setColour (kHot);
            g.setFont (mono (11.0f));
            text (g, lockCodes (b.locks), lc.withTrimmedLeft (20), juce::Justification::centredLeft);
        }

        //  the live loudness: a bar from -40 to -6 LUFS, and the number
        const auto ld = cell (3);
        const bool live = b.lufsS > -69.9f;
        auto bar = juce::Rectangle<float> ((float) ld.getX(), (float) y + kRowH * 0.5f - 4.0f, 92.0f, 8.0f);
        g.setColour (kBack);
        g.fillRoundedRectangle (bar, 2.0f);
        const float frac = juce::jlimit (0.0f, 1.0f, (b.lufsS + 40.0f) / 34.0f);
        g.setColour (busColour (b.busType).withAlpha (live ? 0.9f : 0.3f));
        g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * (live ? frac : 0.0f)), 2.0f);
        g.setColour (live ? kInk : kDim);
        g.setFont (mono (12.0f));
        text (g, live ? juce::String (b.lufsS, 1) : juce::String ("-"), ld.withTrimmedLeft (98), juce::Justification::centredLeft);

        //  its OUT
        g.setColour (kInk);
        text (g, db1 (b.out) + " dB", cell (4), juce::Justification::centredLeft);

        //  its LISTEN state
        juce::String st = "-";
        juce::Colour sc = kDim;
        switch (b.listenState)
        {
            case mixlink::S_LISTENING: st = "LISTENING"; sc = kHot; break;
            case mixlink::S_ANALYSING: st = "ANALYSING"; sc = kHot; break;
            case mixlink::S_DONE:      st = "DONE"; sc = kGood; break;
            case mixlink::S_FAILED:    st = "NOTHING HEARD"; sc = kWarn; break;
            default: break;
        }
        g.setColour (sc);
        g.setFont (mono (11.0f));
        text (g, st, cell (5), juce::Justification::centredLeft);

        //  after a LISTEN ALL: what it did - matched to the report by name (an UNDO
        //  leaves a report with no buses: nothing to show per row then)
        if (rep.done && ! rep.bus.empty())
        {
            int k = -1;
            for (size_t j = 0; j < rep.bus.size() && k < 0; ++j)
                if (! used[j] && rep.bus[j].name == name) k = (int) j;
            const auto rc = cell (6);
            const auto top = rc.withHeight (kRowH / 2).withTrimmedTop (3), bot = rc.withTrimmedTop (kRowH / 2).withTrimmedBottom (3);
            g.setFont (mono (11.0f));
            if (k < 0)
            {
                g.setColour (kDim);
                text (g, "not in this LISTEN ALL", rc, juce::Justification::centredLeft);
                continue;
            }
            used[(size_t) k] = true;
            const auto& r = rep.bus[(size_t) k];
            if (r.heard)
            {
                g.setColour (kInk);
                text (g, "IN " + db1 (r.inDelta) + "   AFTER " + juce::String (r.lufsAfter, 1) + " LUFS", top, juce::Justification::centredLeft);
            }
            else
            {
                g.setColour (kWarn);
                text (g, "NOT HEARD", top, juce::Justification::centredLeft);
            }
            if (r.outMoved) { g.setColour (kHot); text (g, "OUT " + db1 (r.outDelta) + " dB", bot, juce::Justification::centredLeft); }
            else            { g.setColour (kDim); text (g, "OUT: " + r.why, bot, juce::Justification::centredLeft); }
        }
    }
}

//==============================================================================
void MmMeters::paint (juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();
    const float lufsH = 64.0f;
    auto bars = area.withTrimmedBottom (lufsH + 10.0f);
    const float w = (bars.getWidth() - 12.0f) / 2.0f;
    auto pk = [] (float lin) { return 20.0f * std::log10 (juce::jmax (1.0e-5f, lin)); };
    auto bar = [&] (int i, float lin, const char* label)
    {
        auto r = juce::Rectangle<float> (bars.getX() + i * (w + 12.0f), bars.getY(), w, bars.getHeight());
        auto well = r.withTrimmedBottom (34.0f);
        g.setColour (kBack);
        g.fillRoundedRectangle (well, 3.0f);
        const float dbv = pk (lin);
        const float hgt = juce::jlimit (0.0f, 1.0f, (dbv + 60.0f) / 66.0f) * well.getHeight();
        g.setColour (lin > 1.0f ? kWarn : (i == 0 ? kIo : kHot));
        g.fillRoundedRectangle (well.withTop (well.getBottom() - hgt), 3.0f);
        g.setColour (kDim);
        g.setFont (mono (11.0f));
        text (g, label, r.withTop (well.getBottom() + 3).withHeight (13).toNearestInt(), juce::Justification::centred);
        g.setColour (kInk);
        text (g, lin > 1.0e-4f ? juce::String (juce::roundToInt (dbv)) : juce::String ("-"),
              r.withTop (well.getBottom() + 17).withHeight (13).toNearestInt(), juce::Justification::centred);
    };
    bar (0, in, "IN");
    bar (1, out, "OUT");

    auto lr = area.withTop (area.getBottom() - lufsH);
    g.setColour (kBack);
    g.fillRoundedRectangle (lr, 4.0f);
    g.setColour (kDim);
    g.setFont (mono (10.5f));
    text (g, "MIX LOUDNESS  LUFS", lr.withHeight (18.0f).reduced (8.0f, 0.0f).translated (0.0f, 3.0f).toNearestInt(), juce::Justification::centredLeft);
    auto cells = lr.withTrimmedTop (20.0f).reduced (6.0f, 4.0f);
    const float cw = cells.getWidth() * 0.5f;
    auto cell = [&] (int i, const char* tag, float v)
    {
        auto c = juce::Rectangle<float> (cells.getX() + i * cw, cells.getY(), cw, cells.getHeight());
        g.setColour (kDim);
        g.setFont (mono (10.5f));
        text (g, tag, c.withWidth (20.0f).toNearestInt(), juce::Justification::centred);
        g.setColour (v > -69.9f ? kInk : kDim);
        g.setFont (mono (17.0f));
        text (g, v > -69.9f ? juce::String (v, 1) : juce::String ("-"), c.withTrimmedLeft (20.0f).toNearestInt(), juce::Justification::centredLeft);
    };
    cell (0, "M", lufsM);
    cell (1, "S", lufsS);
}

void MmLamp::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    const auto lamp = juce::Rectangle<float> (10.0f, 10.0f).withCentre ({ b.getX() + 7.0f, b.getCentreY() });
    const auto c = warn ? kWarn : kHot;
    if (lit)
    {
        g.setColour (c.withAlpha (0.35f));
        g.fillEllipse (lamp.expanded (3.0f));
    }
    g.setColour (lit ? c : kFaint.brighter (0.3f));
    g.fillEllipse (lamp);
    g.setColour (lit ? c : kDim);
    g.setFont (mono (12.0f));
    text (g, label, b.withTrimmedLeft (18.0f).toNearestInt(), juce::Justification::centredLeft);
}

//==============================================================================
juce::String MmGrBar::valueText() const
{
    if (! on) return "off";
    return db < -0.05f ? juce::String (db, 1) + " dB" : juce::String ("0.0 dB");
}

void MmGrBar::paint (juce::Graphics& g)
{
    const int w = getWidth();
    g.setFont (mono (11.0f));
    g.setColour (on ? kDim : kDim.withAlpha (0.55f));
    text (g, title, { 0, 0, w - 90, 14 }, juce::Justification::centredLeft);
    g.setFont (mono (13.0f));
    g.setColour (on ? kInk : kDim.withAlpha (0.7f));
    text (g, valueText(), { w - 90, 0, 90, 14 }, juce::Justification::centredRight);
    //  the well: 0 dB at the left, the reduction lit to the right
    const auto well = juce::Rectangle<float> (0.0f, 18.0f, (float) w, 14.0f);
    g.setColour (kBack);
    g.fillRoundedRectangle (well, 3.0f);
    g.setColour (kFaint.brighter (0.2f));
    g.drawRoundedRectangle (well, 3.0f, 1.0f);
    if (on)
    {
        const float frac = juce::jlimit (0.0f, 1.0f, -db / range);
        g.setColour (colour);
        g.fillRoundedRectangle (well.reduced (2.0f).withWidth ((well.getWidth() - 4.0f) * frac), 2.0f);
    }
    g.setFont (mono (10.0f));
    for (int k = 0; k <= 4; ++k)
    {
        const float x = well.getX() + well.getWidth() * (float) k / 4.0f;
        g.setColour (kFaint.brighter (0.5f));
        g.fillRect (juce::jlimit (0.0f, (float) w - 1.0f, x - 0.5f), well.getBottom() + 1.0f, 1.0f, 3.0f);
        g.setColour (kDim);
        const juce::String t = k == 0 ? juce::String ("0 dB") : "-" + juce::String ((int) (range * (float) k / 4.0f));
        const int tw = 40;
        const int tx = k == 0 ? 0 : (k == 4 ? w - tw : (int) x - tw / 2);
        text (g, t, { tx, (int) well.getBottom() + 4, tw, 12 },
              k == 0 ? juce::Justification::centredLeft : (k == 4 ? juce::Justification::centredRight : juce::Justification::centred));
    }
}

void MmReadout::paint (juce::Graphics& g)
{
    const int w = getWidth();
    g.setFont (mono (11.0f));
    g.setColour (kDim);
    text (g, title, { 0, 0, w, 14 }, juce::Justification::centredLeft);
    g.setFont (mono (22.0f));
    g.setColour (colour);
    text (g, value, { 0, 16, w, 28 }, juce::Justification::centredLeft);
    g.setFont (mono (10.5f));
    g.setColour (kDim);
    text (g, sub, { 0, 46, w, 14 }, juce::Justification::centredLeft);
}

void MmCleanButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    const auto b = getLocalBounds().toFloat();
    const bool on = getToggleState();
    machineart::drawSteelButton (g, b, on, kClean, over, down, isEnabled());
    //  its lamp, at the left: lit while every bus is clean
    const auto lamp = juce::Rectangle<float> (10.0f, 10.0f).withCentre ({ b.getX() + 15.0f, b.getCentreY() });
    if (on)
    {
        g.setColour (juce::Colours::white.withAlpha (0.45f));
        g.fillEllipse (lamp.expanded (3.0f));
    }
    g.setColour (on ? juce::Colours::white : kFaint.brighter (0.4f));
    g.fillEllipse (lamp);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawEllipse (lamp, 1.0f);
    g.setColour (on ? juce::Colours::black : kClean.interpolatedWith (kInk, 0.35f));
    g.setFont (mono (12.5f));
    ::text (g, getButtonText(), b.withTrimmedLeft (28.0f).withTrimmedRight (6.0f).toNearestInt(), juce::Justification::centredLeft);
}

//==============================================================================
MixMasterEditor::MixMasterEditor (MixMasterProcessor& p)
    : AudioProcessorEditor (&p), proc (p), busRows (p)
{
    setLookAndFeel (&look);
    setSize (kW, kH);
    tips = std::make_unique<juce::TooltipWindow> (this, 600);

    //  the MIX file and UNDO, in the header's right half
    for (auto* b : { &loadBtn, &saveBtn, &undoBtn })
    {
        b->setColour (juce::TextButton::buttonOnColourId, kHot);
        addAndMakeVisible (*b);
    }
    loadBtn.setTooltip ("LOAD MIX: put a saved mix back on this session's buses - every bus's settings, locks and preset."
                        " A bus goes to the bus with the same track name, else to one of the same bus type. The line below says"
                        " what found no bus.");
    saveBtn.setTooltip ("SAVE MIX: keep every bus's settings, locks and preset, and the master's own, in one .mixalot file"
                        " (Documents\\Brokild patches\\" MX_MASTER_FOLDER ").");
    undoBtn.setTooltip ("Puts every bus back as it was before the last LISTEN ALL - one step for the whole setup (the host's own undo"
                        " goes one parameter at a time).");
    loadBtn.onClick = [this] { showLoadMenu(); };
    saveBtn.onClick = [this] { askSave(); };
    undoBtn.onClick = [this]
    {
        const int n = proc.undoListenAll();
        showReport (proc.lastReport().summary.isNotEmpty() ? proc.lastReport().summary
                                                           : "UNDO LISTEN ALL: " + juce::String (n) + " buses back as they were", n > 0);
    };

    //  MASTER mode: EDIT on a row opens that bus's own panel
    busRows.onEdit = [this] (int slot)
    {
        if (proc.editBus (slot)) openEdit();
        else showReport ("That bus is gone - it cannot be edited.", false);
    };

    role.setTooltip ("Only one master runs a session. THE MASTER: this one sees every bus and runs LISTEN ALL."
                     " If another master holds the role, this one only shows the buses: use that one, or remove it.");
    addAndMakeVisible (role);

    //  MIX PRESET
    for (int i = 0; i < mm::numPresets(); ++i) presetBox.addItem (mm::preset (i).name, i + 1);
    presetAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "mix", presetBox);
    addAndMakeVisible (presetBox);
    note.setFont (mono (12.0f));
    note.setColour (juce::Label::textColourId, kDim);
    note.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (note);

    //  PASSAGE
    passageLabel.setText ("PASSAGE", juce::dontSendNotification);
    passageLabel.setFont (mono (11.5f));
    passageLabel.setColour (juce::Label::textColourId, kInk.withAlpha (0.8f));
    passageLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (passageLabel);
    passage.setSliderStyle (juce::Slider::LinearHorizontal);
    passage.setTextBoxStyle (juce::Slider::TextBoxRight, false, 52, 18);
    passage.setColour (juce::Slider::rotarySliderFillColourId, kHot);
    passageAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "passage", passage);
    const juce::String passTip = "PASSAGE: how long LISTEN ALL listens, 6 to 10 s. Longer hears more of the song; play the busiest part."
                                 " You can stop it early by pressing LISTEN ALL again (after 3 s).";
    passage.setTooltip (passTip);
    passageLabel.setTooltip (passTip);
    addAndMakeVisible (passage);

    //  BALANCE and LISTEN ALL
    balanceBtn.setClickingTogglesState (true);
    balanceBtn.setColour (juce::TextButton::buttonOnColourId, kHot);
    balanceBtn.setTooltip ("BALANCE on: after LISTEN ALL, each bus's OUT moves so the buses stand as the MIX PRESET says"
                           " (a bus whose OUT is locked stays, and the others arrange themselves around it)."
                           " Off: LISTEN ALL only sets each bus up, and OUT stays where it is.");
    balanceAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "balance", balanceBtn);
    addAndMakeVisible (balanceBtn);
    listenBtn.setColour (juce::TextButton::buttonOnColourId, kHot);
    listenBtn.setTooltip ("LISTEN ALL: Every bus listens to the same passage of the song at once, sets itself up (each respects"
                          " its locks), then the balance moves each bus's OUT so the buses stand as the MIX PRESET says. Play the"
                          " busiest part of the song first.");
    listenBtn.onClick = [this] { proc.listenAll(); timerCallback(); };
    addAndMakeVisible (listenBtn);

    //  the bus list
    busRows.setTooltip ("Every bus in this session: its track, its bus type, its locks (IN input, EQ, CP compressor, TR transient,"
                        " ST saturation, DS de-esser, OUT - a locked part is left alone by LISTEN ALL), its loudness now (short-term),"
                        " its OUT and its LISTEN state. After LISTEN ALL: how far INPUT moved, the bus's loudness after,"
                        " and how far the balance moved its OUT - or why it did not.");
    view.setViewedComponent (&busRows, false);
    view.setScrollBarsShown (true, false);
    view.setScrollBarThickness (10);
    addAndMakeVisible (view);

    summary.setFont (mono (12.0f));
    summary.setJustificationType (juce::Justification::topLeft);
    summary.setBorderSize ({ 1, 2, 1, 2 });
    summary.setMinimumHorizontalScale (1.0f);       // never squash: fitTwoLines wraps and ends in "..."
    addAndMakeVisible (summary);

    //  MASTER OUT and the meters
    outKnob.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    outKnob.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 66, 16);
    outKnob.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    outKnob.setColour (juce::Slider::rotarySliderFillColourId, kIo);
    outAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "out", outKnob);
    outKnob.setDoubleClickReturnValue (true, 0.0);
    outKnob.setTooltip ("OUT: the master bus's level, after everything. The buses' balance is set on the buses; this moves the whole mix.");
    addAndMakeVisible (outKnob);
    outLabel.setText ("OUT", juce::dontSendNotification);
    outLabel.setFont (mono (11.5f));
    outLabel.setJustificationType (juce::Justification::centred);
    outLabel.setColour (juce::Label::textColourId, kIo);
    addAndMakeVisible (outLabel);
    meters.setTooltip ("The master bus: IN and OUT peaks (dBFS), and the mix's loudness - momentary (M, 0.4 s) and short-term (S, 3 s).");
    addAndMakeVisible (meters);

    //  ---- the pages and EXPORT CLEAN, in the header ----------------------------------------
    for (auto* b : { &pageMix, &pageChain })
    {
        b->setColour (juce::TextButton::buttonOnColourId, kHot);
        addAndMakeVisible (*b);
    }
    pageMix.setTooltip ("MIX: every bus in the session, LISTEN ALL and the balance.");
    pageChain.setTooltip ("CHAIN: the master's own sound - a high-pass, a four-band EQ, a glue compressor and the true-peak limiter."
                          " Every block starts off.");
    pageMix.onClick = [this] { showPage (false); };
    pageChain.onClick = [this] { showPage (true); };
    cleanBtn.setClickingTogglesState (true);
    cleanBtn.setTooltip ("EXPORT CLEAN: for handing the tracks to a mix or mastering engineer. The master's chain and limiter step out,"
                         " and every bus steps out but for its INPUT and OUT, which keeps its loudness - balanced tracks with no"
                         " processing on them. Nothing moves in time. LISTEN ALL is off while it is on.");
    cleanAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "clean", cleanBtn);
    addAndMakeVisible (cleanBtn);

    //  ---- THE CHAIN page --------------------------------------------------------------------
    auto mid = [] (const char* id) { return MixMasterProcessor::chainParamId (id); };
    addChainKnob (mid ("hpf"), "FREQ", kFilt, "HIGH-PASS: everything below is removed - the sub-sonic rumble no speaker plays."
                                              " 20-30 Hz on a master; its slope is above the knob.");
    hpSlope.setTooltip ("High-pass slope: OFF, 12 or 24 dB per octave. Click to step. OFF takes the filter out.");
    hpSlope.onClick = [this, mid] { stepChoice (mid ("hpfs"), 3); };
    static const char* bandName[4] = { "LOW", "LOW MID", "HIGH MID", "HIGH" };
    const char* bandIds[4][3] = { { "b1f", "b1g", "b1q" }, { "b2f", "b2g", "b2q" }, { "b3f", "b3g", "b3q" }, { "b4f", "b4g", "b4q" } };
    for (int b = 0; b < 4; ++b)
    {
        const juce::String n (bandName[b]);
        addChainKnob (mid (bandIds[b][0]), "FREQ", kBand[b], n + " band FREQUENCY: where it acts. On a master, wide and gentle moves shape the whole mix.");
        addChainKnob (mid (bandIds[b][1]), "GAIN", kBand[b], n + " band GAIN: boost or cut. A dB or two is a lot on a whole mix.");
        addChainKnob (mid (bandIds[b][2]), "Q", kBand[b], n + " band Q: its width. Low is wide and musical; narrow only to take out one ring.");
    }
    b1Type.setTooltip ("Band 1 as a SHELF (everything below) or a BELL (around the frequency).");
    b4Type.setTooltip ("Band 4 as a SHELF (everything above) or a BELL (around the frequency).");
    b1Type.onClick = [this, mid] { stepChoice (mid ("b1t"), 2); };
    b4Type.onClick = [this, mid] { stepChoice (mid ("b4t"), 2); };
    addChainToggle (eqIn, mid ("eq"), kHot, "The master EQ in or out, to compare. The high-pass stays.");
    addChainToggle (glueOn, mid ("comp"), kComp, "GLUE on or off: a gentle compressor over the whole mix that makes the buses sit together."
                                                 " Aim for 1-2 dB of gain reduction on the loudest parts.");
    addChainToggle (glueAuto, mid ("cauto"), kComp, "AUTO RELEASE: the release follows the music - fast after single hits, slower under a dense passage.");
    addChainKnob (mid ("cthr"), "THRESH", kComp, "GLUE THRESHOLD: above this the mix is turned down. Set it so the meter shows 1-2 dB on the loudest parts.");
    addChainKnob (mid ("crat"), "RATIO", kComp, "GLUE RATIO: 1.5 to 2:1 glues a mix; more starts to squash it.");
    addChainKnob (mid ("catk"), "ATTACK", kComp, "GLUE ATTACK: slow (30 ms) lets the drums' hits through; fast flattens them.");
    addChainKnob (mid ("crel"), "RELEASE", kComp, "GLUE RELEASE: how fast it lets go. With AUTO REL it lengthens while the music keeps it working.");
    addChainKnob (mid ("cknee"), "KNEE", kComp, "GLUE KNEE: a soft knee eases into the compression around the threshold.");
    addChainKnob (mid ("cmake"), "MAKEUP", kComp, "GLUE MAKEUP: gain after the compression, to give back what it took.");
    addChainKnob (mid ("cmix"), "MIX", kComp, "GLUE MIX: blend the compressed mix with the dry one (parallel compression).");
    addChainKnob (mid ("csc"), "KEY HPF", kComp, "GLUE KEY HPF: the compressor ignores the lows below this, so the kick and the bass do not pump the whole mix."
                                                 " Fully left = OFF.");
    addChainToggle (limOn, "lim", kLim, "THE LIMITER on or off: a true-peak limiter, the last thing on the master, after OUT. It keeps every peak"
                                        " - also those between the samples - at or under CEILING.");
    addChainKnob ("ceil", "CEILING", kLim, "CEILING: the highest the output may go, in dBTP - true peak, between the samples too. -1 dBTP is the usual for streaming.");
    addChainKnob ("lgain", "GAIN", kLim, "GAIN: drives the mix into the limiter - how much louder the master gets. Every dB here is a dB more"
                                         " the limiter must take off the peaks.");
    addChainKnob ("lrel", "RELEASE", kLim, "RELEASE: how fast the limiter lets go after a peak. Short is louder and can pump; long is smoother.");
    for (auto* b : { &hpSlope, &b1Type, &b4Type })
    {
        b->setColour (juce::TextButton::buttonOnColourId, kFilt);
        addChildComponent (*b);
        chainComps.push_back (b);
    }
    chainCtl[mid ("hpfs")] = &hpSlope; chainCtl[mid ("b1t")] = &b1Type; chainCtl[mid ("b4t")] = &b4Type;

    glueBar.title = "GLUE GAIN REDUCTION";
    glueBar.colour = kComp;
    glueBar.range = 12.0f;
    glueBar.setTooltip ("How far the glue turns the mix down now. 1-2 dB on the loudest parts glues a mix; more all the time squashes it.");
    limBar.title = "LIMITER GAIN REDUCTION";
    limBar.colour = kLim;
    limBar.range = 12.0f;
    limBar.setTooltip ("How far the limiter turns the mix down now. A few dB on the loudest hits is normal; more all the time flattens the mix.");
    tpRead.title = "TRUE PEAK OUT";
    tpRead.setTooltip ("TRUE PEAK OUT: the highest the output went just now, between the samples too (dBTP)."
                       " With the limiter on it stays at or under CEILING.");
    for (juce::Component* c : { (juce::Component*) &glueBar, (juce::Component*) &limBar, (juce::Component*) &tpRead })
    {
        addChildComponent (*c);
        chainComps.push_back (c);
    }

    updatePreset();
    resized();
    showPage (false);
    timerCallback();
    startTimerHz (15);
}

MixMasterEditor::~MixMasterEditor()
{
    stopTimer();
    editPanel.reset();
    presetAttach.reset(); passageAttach.reset(); outAttach.reset(); balanceAttach.reset();
    cleanAttach.reset();
    for (auto& k : chainKnobs) k->attach.reset();
    chainBtnAttach.clear();
    setLookAndFeel (nullptr);
}

//==============================================================================
//  THE CHAIN PAGE
MixMasterEditor::ChainKnob& MixMasterEditor::addChainKnob (const juce::String& id, const char* label, juce::Colour c, const juce::String& tip)
{
    auto k = std::make_unique<ChainKnob>();
    k->id = id;
    k->slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 66, 16);
    k->slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    k->slider.setColour (juce::Slider::rotarySliderFillColourId, c);
    k->label.setText (label, juce::dontSendNotification);
    k->label.setFont (mono (11.5f));
    k->label.setJustificationType (juce::Justification::centred);
    k->label.setColour (juce::Label::textColourId, c.interpolatedWith (kInk, 0.35f));
    k->label.setInterceptsMouseClicks (false, false);
    k->attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, k->slider);
    if (auto* prm = proc.apvts.getParameter (id))
        k->slider.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
    k->slider.setTooltip (tip);
    k->label.setTooltip (tip);
    addChildComponent (k->slider);
    addChildComponent (k->label);
    chainComps.push_back (&k->slider);
    chainComps.push_back (&k->label);
    chainCtl[id] = &k->slider;
    chainKnobs.push_back (std::move (k));
    return *chainKnobs.back();
}

void MixMasterEditor::addChainToggle (juce::TextButton& b, const juce::String& id, juce::Colour c, const juce::String& tip)
{
    b.setClickingTogglesState (true);
    b.setColour (juce::TextButton::buttonOnColourId, c);
    b.setTooltip (tip);
    addChildComponent (b);
    chainBtnAttach.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, id, b));
    chainComps.push_back (&b);
    chainCtl[id] = &b;
}

MixMasterEditor::ChainKnob* MixMasterEditor::chainKnob (const juce::String& id) const
{
    for (auto& k : chainKnobs) if (k->id == id) return k.get();
    return nullptr;
}

juce::Component* MixMasterEditor::chainControl (const juce::String& id) const
{
    const auto it = chainCtl.find (id);
    return it == chainCtl.end() ? nullptr : it->second;
}

juce::Rectangle<int> MixMasterEditor::chainSection (const juce::String& title) const
{
    for (const auto& s : chainSecs) if (s.title == title) return s.r;
    return {};
}

float MixMasterEditor::pv (const juce::String& id) const
{
    if (auto* v = proc.apvts.getRawParameterValue (id)) return v->load();
    return 0.0f;
}

void MixMasterEditor::stepChoice (const juce::String& id, int count)
{
    if (auto* prm = proc.apvts.getParameter (id))
    {
        const int next = (juce::roundToInt (prm->convertFrom0to1 (prm->getValue())) + 1) % count;
        prm->beginChangeGesture();
        prm->setValueNotifyingHost (prm->convertTo0to1 ((float) next));
        prm->endChangeGesture();
    }
    updateChain();
}

bool MixMasterEditor::chainBlockOn (const juce::String& title) const
{
    if (proc.exportClean()) return false;
    if (title == "HIGH-PASS") return pv ("m_hpfs") > 0.5f;
    if (title == "EQ")        return pv ("m_eq") > 0.5f;
    if (title == "GLUE")      return pv ("m_comp") > 0.5f;
    if (title == "LIMITER")   return pv ("lim") > 0.5f;
    return true;
}

juce::String MixMasterEditor::cleanBanner()
{
    return "EXPORT CLEAN: the chain and limiter are out here, every bus is out but INPUT and OUT - for exporting tracks to an engineer";
}

juce::String MixMasterEditor::cleanListenReason()
{
    return "LISTEN ALL is off while EXPORT CLEAN is on: switch EXPORT CLEAN off to set the buses up and balance them.";
}

void MixMasterEditor::showPage (bool chain)
{
    chainPage = chain;
    pageMix.setToggleState (! chain, juce::dontSendNotification);
    pageChain.setToggleState (chain, juce::dontSendNotification);
    view.setVisible (! chain);
    for (auto* c : chainComps) c->setVisible (chain);
    updateChain();
    repaint();
}

//  the switches' captions, what is live, the meters - every tick
void MixMasterEditor::updateChain()
{
    const bool clean = proc.exportClean();
    static const char* sl[3] = { "OFF", "12 dB", "24 dB" };
    const float hpfs = pv ("m_hpfs"), eq = pv ("m_eq"), comp = pv ("m_comp"), lim = pv ("lim");
    hpSlope.setButtonText (sl[juce::jlimit (0, 2, juce::roundToInt (hpfs))]);
    hpSlope.setToggleState (hpfs > 0.5f, juce::dontSendNotification);
    b1Type.setButtonText (pv ("m_b1t") > 0.5f ? "BELL" : "SHELF");
    b4Type.setButtonText (pv ("m_b4t") > 0.5f ? "BELL" : "SHELF");

    //  a block that is off: its knobs are dead (and dimmed); EXPORT CLEAN takes
    //  every block out, switches as well - they keep their values
    auto enable = [this] (const char* id, bool on)
    {
        if (auto* k = chainKnob (id)) { k->slider.setEnabled (on); k->label.setEnabled (on); }
    };
    enable ("m_hpf", ! clean && hpfs > 0.5f);
    for (const char* id : { "m_b1f", "m_b1g", "m_b1q", "m_b2f", "m_b2g", "m_b2q", "m_b3f", "m_b3g", "m_b3q", "m_b4f", "m_b4g", "m_b4q" })
        enable (id, ! clean && eq > 0.5f);
    for (const char* id : { "m_cthr", "m_crat", "m_catk", "m_crel", "m_cknee", "m_cmake", "m_cmix", "m_csc" })
        enable (id, ! clean && comp > 0.5f);
    for (const char* id : { "ceil", "lgain", "lrel" }) enable (id, ! clean && lim > 0.5f);
    for (auto* b : { &hpSlope, &eqIn, &glueOn, &limOn }) b->setEnabled (! clean);
    b1Type.setEnabled (! clean && eq > 0.5f);
    b4Type.setEnabled (! clean && eq > 0.5f);
    glueAuto.setEnabled (! clean && comp > 0.5f);

    //  the meters: held, falling back
    glueHold = juce::jmin (proc.glueGrDb(), glueHold * 0.8f);
    limHold = juce::jmin (proc.limiterGrDb(), limHold * 0.8f);
    tpHold = juce::jmax (proc.truePeakOutDb(), tpHold - 1.5f);
    glueBar.on = ! clean && comp > 0.5f;
    glueBar.db = glueHold;
    limBar.on = ! clean && lim > 0.5f;
    limBar.db = limHold;
    const float ceil = pv ("ceil");
    tpRead.value = tpHold > -99.0f ? juce::String (tpHold, 1) + " dBTP" : juce::String ("-");
    tpRead.colour = tpHold > 0.0f ? kWarn : kInk;
    tpRead.sub = clean ? juce::String ("EXPORT CLEAN: THE LIMITER IS OUT")
                       : (lim > 0.5f ? "CEILING " + juce::String (ceil, 1) + " dBTP" : juce::String ("THE LIMITER IS OFF"));
    if (chainPage) { glueBar.repaint(); limBar.repaint(); tpRead.repaint(); }

    //  the plates and captions are painted by the editor: repaint when they change
    juce::String st;
    st << (int) clean << (int) (hpfs > 0.5f) << (int) (eq > 0.5f) << (int) (comp > 0.5f) << (int) (lim > 0.5f) << (int) chainPage;
    if (st != chainState) { chainState = st; repaint(); }
}

void MixMasterEditor::placeKnob (const juce::String& id, int x, int y)
{
    if (auto* k = chainKnob (id))
    {
        k->label.setBounds (x, y, kCol, 14);
        k->slider.setBounds (x, y + 14, kCol, kKnobH);
    }
}

//==============================================================================
//  MASTER MODE
void MixMasterEditor::openEdit()
{
    auto* px = proc.editing();
    if (px == nullptr) return;
    tips.reset();
    editPanel = std::make_unique<BusStripEditor> (*px);
    //  BACK only asks the processor to stop; the timer takes the panel away (the
    //  panel must not be deleted from inside its own button's click)
    editPanel->onBack = [this]
    {
        proc.stopEditing();
        if (editPanel != nullptr) editPanel->setVisible (false);
    };
    addAndMakeVisible (*editPanel);
    editPanel->setBounds (getLocalBounds());
    editPanel->refreshNow();
}

void MixMasterEditor::closeEdit()
{
    editPanel.reset();
    if (tips == nullptr) tips = std::make_unique<juce::TooltipWindow> (this, 600);
    busRows.refresh();
    repaint();
}

//==============================================================================
//  THE MIX FILE, UNDO: what they report goes to the summary line
void MixMasterEditor::showReport (const juce::String& t, bool ok)
{
    fileReport = t;
    fileReportColour = ok ? kHot : kWarn;
    fileReportAt = juce::Time::getMillisecondCounter();
    timerCallback();
}

juce::String MixMasterEditor::fitTwoLines (const juce::Font& f, const juce::String& s, int width)
{
    auto fits = [&] (const juce::String& x) { return juce::GlyphArrangement::getStringWidth (f, x) <= (float) width; };
    if (fits (s)) return s;
    auto words = juce::StringArray::fromTokens (s, " ", "");
    juce::String l1, l2;
    int i = 0;
    for (; i < words.size(); ++i)
    {
        const auto cand = l1.isEmpty() ? words[i] : l1 + " " + words[i];
        if (! fits (cand)) break;
        l1 = cand;
    }
    for (; i < words.size(); ++i)
    {
        const auto cand = l2.isEmpty() ? words[i] : l2 + " " + words[i];
        if (! fits (cand)) break;
        l2 = cand;
    }
    if (i < words.size())
    {
        //  more than two lines: end the second on a whole word and say so
        while (l2.isNotEmpty() && ! fits (l2 + " ..."))
            l2 = l2.containsChar (' ') ? l2.upToLastOccurrenceOf (" ", false, false) : juce::String();
        l2 = l2.isEmpty() ? juce::String ("...") : l2 + " ...";
    }
    return l2.isEmpty() ? l1 : l1 + "\n" + l2;
}

bool MixMasterEditor::doSave (const juce::String& nameIn, bool overwriteConfirmed)
{
    const auto name = nameIn.trim();
    if (name.isEmpty()) { showReport ("A mix needs a name - nothing was saved.", false); return false; }
    const auto f = proc.mixFolder().getChildFile (juce::File::createLegalFileName (name) + ".mixalot");
    if (f.existsAsFile() && ! overwriteConfirmed)
    {
        showReport ("A mix called " + name + " is already saved - confirm to replace it.", false);
        return false;
    }
    juce::String rep;
    const bool ok = proc.saveMix (f, name, rep);
    showReport (rep.isNotEmpty() ? rep : (ok ? "Saved " + name : "Could not save " + f.getFullPathName()), ok);
    return ok;
}

bool MixMasterEditor::doLoad (const juce::File& f)
{
    juce::String rep;
    const bool ok = proc.loadMix (f, rep);
    showReport (rep.isNotEmpty() ? rep : (ok ? "Loaded " + f.getFileNameWithoutExtension() : "Could not load " + f.getFullPathName()), ok);
    busRows.refresh();
    repaint();
    return ok;
}

void MixMasterEditor::askSave()
{
    auto* w = new juce::AlertWindow ("SAVE MIX", "A name for this mix. It is saved in " + proc.mixFolder().getFullPathName() + ".",
                                     juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor ("name", proc.mixName(), "NAME");
    w->addButton ("SAVE", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("CANCEL", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<MixMasterEditor> safe (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int r)
    {
        if (safe == nullptr || r != 1) return;
        const auto name = w->getTextEditorContents ("name").trim();
        if (safe->doSave (name, false) || name.isEmpty()) return;
        //  it exists: ask before replacing it
        const auto f = safe->proc.mixFolder().getChildFile (juce::File::createLegalFileName (name) + ".mixalot");
        if (! f.existsAsFile()) return;
        juce::AlertWindow::showOkCancelBox (juce::MessageBoxIconType::QuestionIcon, "SAVE MIX",
            "A mix called " + name + " is already saved. Replace it?", "REPLACE", "CANCEL", safe.getComponent(),
            juce::ModalCallbackFunction::create ([safe, name] (int ok) { if (safe != nullptr && ok != 0) safe->doSave (name, true); }));
    }), true);
}

void MixMasterEditor::showLoadMenu()
{
    const auto files = proc.mixFiles();
    juce::PopupMenu m;
    m.addSectionHeader ("YOUR MIXES");
    if (files.isEmpty()) m.addItem (999, "(none saved yet - use SAVE MIX)", false);
    for (int i = 0; i < files.size(); ++i) m.addItem (1 + i, files[i].getFileNameWithoutExtension());
    m.addSeparator();
    m.addItem (1000, "Other file...");
    juce::Component::SafePointer<MixMasterEditor> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&loadBtn), [safe, files] (int r)
    {
        if (safe == nullptr) return;
        if (r >= 1 && r <= files.size()) { safe->doLoad (files[r - 1]); return; }
        if (r != 1000) return;
        safe->chooser = std::make_unique<juce::FileChooser> ("Load a mix", safe->proc.mixFolder(), "*.mixalot");
        safe->chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [safe] (const juce::FileChooser& fc)
            {
                if (safe == nullptr) return;
                const auto f = fc.getResult();
                if (f != juce::File()) safe->doLoad (f);
            });
    });
}

void MixMasterEditor::updatePreset()
{
    const int i = proc.presetIndex();
    const auto& pr = mm::preset (i);
    note.setText (pr.note, juce::dontSendNotification);
    juce::String t = "MIX PRESET: how loud each bus type stands against the others after LISTEN ALL, in LU - " + juce::String (pr.name) + ":";
    for (int b = 0; b < mm::kBusTypes; ++b)
        t << (b ? ", " : " ") << bs::bus (b).name << " " << (pr.offset[b] > 0.05f ? "+" : "") << juce::String (pr.offset[b], 1);
    t << ". These are starting points - tune by ear.";
    presetBox.setTooltip (t);
    note.setTooltip (t);
    shownPreset = i;
}

void MixMasterEditor::timerCallback()
{
    //  MASTER mode: show the panel while a bus is being edited; back to the list
    //  when the edit ends - by BACK, or because the bus was removed
    if (editPanel != nullptr && proc.editing() == nullptr)
    {
        const bool byBack = ! editPanel->isVisible();
        closeEdit();
        if (! byBack) fileReport = "The bus being edited is gone - back to the mix.", fileReportColour = kWarn;
    }
    else if (editPanel == nullptr && proc.editing() != nullptr) openEdit();
    if (proc.presetIndex() != shownPreset) updatePreset();
    undoBtn.setEnabled (proc.isMaster() && proc.canUndo());
    if (proc.phase() == MixMasterProcessor::P_LISTENING) fileReport.clear();     // a new LISTEN ALL: its own report

    //  the role
    const bool m = proc.isMaster();
    role.lit = true;
    role.warn = ! m;
    role.label = m ? "THE MASTER" : "ANOTHER MASTER HOLDS THE ROLE";
    role.repaint();

    //  LISTEN ALL: off while EXPORT CLEAN is on (a running one can still be stopped)
    const bool clean = proc.exportClean();
    if (clean && ! wasClean) cleanOnAt = juce::Time::getMillisecondCounter();
    wasClean = clean;
    listenBtn.setEnabled (m && (! clean || proc.phase() == MixMasterProcessor::P_LISTENING));
    juce::String t;
    juce::Colour c = kDim;
    const auto& rep = proc.lastReport();
    switch (proc.phase())
    {
        case MixMasterProcessor::P_LISTENING:
            listenBtn.setButtonText ("LISTENING " + juce::String (proc.listenSeconds(), 1) + " / " + juce::String (proc.passageSeconds(), 1) + " s");
            listenBtn.setToggleState (true, juce::dontSendNotification);
            t = "LISTENING - every bus hears the same passage. Press LISTEN ALL again to stop early (after "
                + juce::String ((int) MixMasterProcessor::kMinS) + " s).";
            c = kHot;
            break;
        case MixMasterProcessor::P_ANALYSING:
            listenBtn.setButtonText ("ANALYSING");
            listenBtn.setToggleState (true, juce::dontSendNotification);
            t = "ANALYSING - each bus works out its own settings from what it heard.";
            c = kHot;
            break;
        case MixMasterProcessor::P_BALANCING:
            listenBtn.setButtonText ("BALANCING");
            listenBtn.setToggleState (true, juce::dontSendNotification);
            t = "BALANCING - each bus is sent its new OUT.";
            c = kHot;
            break;
        case MixMasterProcessor::P_IDLE: case MixMasterProcessor::P_DONE: default:
            listenBtn.setButtonText ("LISTEN ALL");
            listenBtn.setToggleState (false, juce::dontSendNotification);
            if (rep.done) { t = rep.presetName.isNotEmpty() ? "LISTEN ALL (" + rep.presetName + "): " + rep.summary : rep.summary; c = kHot; }
            else t = "Play the busiest part of the song, then press LISTEN ALL: every bus sets itself up, then the buses are balanced.";
            break;
    }
    if (! m)
    {
        t = "Another master in this session holds the role - only one can run LISTEN ALL. Use that one, or remove it.";
        c = kWarn;
    }
    else if (fileReport.isNotEmpty() && proc.phase() != MixMasterProcessor::P_ANALYSING && proc.phase() != MixMasterProcessor::P_BALANCING)
    {
        t = fileReport;
        c = fileReportColour;
    }
    juce::String shown;
    if (m && clean && proc.phase() != MixMasterProcessor::P_LISTENING)
    {
        //  EXPORT CLEAN: what it does, then why LISTEN ALL is off (or the last
        //  SAVE / LOAD report) - one line each
        //  a SAVE / LOAD report made just now takes the second line for a while
        const bool fresh = fileReport.isNotEmpty() && fileReportAt > cleanOnAt && juce::Time::getMillisecondCounter() - fileReportAt < 8000u;
        const auto second = fresh ? fileReport : cleanListenReason();
        t = cleanBanner() + " " + second;
        c = kClean;
        const int w = summary.getWidth() - 6;
        shown = fitTwoLines (summary.getFont(), cleanBanner(), w).upToFirstOccurrenceOf ("\n", false, false) + "\n"
              + fitTwoLines (summary.getFont(), second, w).upToFirstOccurrenceOf ("\n", false, false);
    }
    else shown = fitTwoLines (summary.getFont(), t, summary.getWidth() - 6);
    summaryText = t;
    if (summary.getText() != shown) { summary.setText (shown, juce::dontSendNotification); repaint (summary.getBounds().expanded (6)); }
    summary.setColour (juce::Label::textColourId, c);
    updateChain();

    //  the meters and the list
    auto& e = proc.getEngine();
    meters.in = juce::jmax (e.meterIn(), meters.in * 0.86f);
    auto& oe = proc.outputMeter();              // after the limiter: what leaves
    meters.out = juce::jmax (oe.meterOut(), meters.out * 0.86f);
    meters.lufsM = oe.meterLufsM();
    meters.lufsS = oe.meterLufsS();
    meters.repaint();
    busRows.refresh();
    repaint (listR);
}

//==============================================================================
void MixMasterEditor::paint (juce::Graphics& g)
{
    machineart::drawGround (g, getLocalBounds().toFloat(), "ground-beet.jpg", 0.75f, 0.55f);

    //  the header
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillRect (0, 0, kW, 58);
   #if MIXALOT_BRAND
    {
        //  MIXALOT: MIX MASTER - measured into the space up to the role lamp
        const juce::Rectangle<int> tb (18, 2, kTitleW, 38);
        const auto lay = mixalot::drawTitle (g, tb, MX_TITLE_PREFIX, MX_MASTER_TITLE_WORD, kHot, kDim);
        gPainted.addIfNotAlreadyThere (MX_TITLE_PREFIX);
        gPainted.addIfNotAlreadyThere (MX_MASTER_TITLE_WORD);
        if (lay.total() > (float) kTitleW) { ++gMisfits; gMisfitText.addIfNotAlreadyThere (MX_MASTER_TITLE); }
    }
   #else
    g.setFont (stencil (32.0f));
    g.setColour (kHot);
    text (g, MX_MASTER_TITLE, { 18, 2, 270, 38 }, juce::Justification::left);
   #endif
    g.setFont (mono (10.0f));
    g.setColour (kDim);
    text (g, juce::String (MX_MASTER_SUBTITLE) + MM_BUILD_ID, { 18, 40, 200, 12 }, juce::Justification::left);
    if (proc.mixName().isNotEmpty())
    {
        //  the mix last saved or loaded
        g.setFont (mono (11.0f));
        g.setColour (kInk.withAlpha (0.85f));
        text (g, fitName (g.getCurrentFont(), "MIX: " + proc.mixName(), 220), { 300, 39, 220, 14 }, juce::Justification::left);
    }

    //  the bar
    g.setFont (mono (12.0f));
    g.setColour (kDim);
    text (g, "MIX PRESET", { 18, 64, 86, 28 }, juce::Justification::left);

    //  EXPORT CLEAN: a lit strip behind the summary line, which says what it does
    if (proc.exportClean())
    {
        const auto r = summary.getBounds().toFloat().expanded (4.0f, 1.0f);
        g.setColour (kClean.withAlpha (0.14f));
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (kClean.withAlpha (0.55f));
        g.drawRoundedRectangle (r, 4.0f, 1.0f);
    }

    //  the right: MASTER OUT
    machineart::drawPlate (g, rightR.toFloat());
    g.setFont (mono (12.5f));
    g.setColour (kIo);
    text (g, "MASTER OUT", { rightR.getX() + 12, rightR.getY() + 6, 120, 16 }, juce::Justification::left);

    if (chainPage) { paintChain (g); return; }

    //  the bus list: a plate, its column titles, and a line when it is empty
    machineart::drawPlate (g, listR.toFloat());
    g.setFont (mono (10.5f));
    g.setColour (kDim);
    const auto* c = MmBusRows::cols();
    for (int k = 0; k < MmBusRows::kNumCols; ++k)
        text (g, c[k].title, { view.getX() + c[k].x, listR.getY() + 8, c[k].w, 16 }, juce::Justification::centredLeft);
    g.setColour (kFaint.brighter (0.3f));
    g.fillRect (view.getX() + 6, listR.getY() + 27, view.getWidth() - 12, 1);
    if (proc.buses().empty())
    {
        g.setFont (mono (14.0f));
        g.setColour (kInk.withAlpha (0.8f));
        text (g, "No bus in this session - put " MX_BUS_NAME " on your group buses",
              view.getBounds().withHeight (80).translated (0, 40), juce::Justification::centred);
        g.setFont (mono (12.0f));
        g.setColour (kDim);
        text (g, "DRUMS, BASS, GUITAR, SYNTH, VOCAL: each bus appears here by itself, with its track's name.",
              view.getBounds().withHeight (40).translated (0, 110), juce::Justification::centred);
    }
}

void MixMasterEditor::paintChain (juce::Graphics& g)
{
    const bool clean = proc.exportClean();
    for (const auto& s : chainSecs)
    {
        const bool on = chainBlockOn (s.title);
        machineart::drawPlate (g, s.r.toFloat());
        if (! on)
        {
            g.setColour (juce::Colours::black.withAlpha (0.42f));
            g.fillRoundedRectangle (s.r.toFloat(), 8.0f);
        }
        g.setColour (on ? s.colour : s.colour.withAlpha (0.45f));
        g.setFont (mono (12.5f));
        const int tw = s.title == "HIGH-PASS" ? 82 : (s.title == "LIMITER" ? 62 : (s.title == "EQ" ? 28 : 40));
        text (g, s.title, { s.r.getX() + 12, s.r.getY() + 6, tw, 16 }, juce::Justification::left);
        if (clean && s.title != "HIGH-PASS")
        {
            //  out, and why - at the right of the title row
            g.setColour (kClean);
            g.setFont (mono (11.0f));
            text (g, "OUT - EXPORT CLEAN", { s.r.getRight() - 162, s.r.getY() + 7, 150, 14 }, juce::Justification::right);
        }
    }

    //  the band names over their three knobs
    static const char* bandName[4] = { "LOW", "LOW MID", "HIGH MID", "HIGH" };
    static const char* fids[4] = { "m_b1f", "m_b2f", "m_b3f", "m_b4f" };
    const bool eqOn = chainBlockOn ("EQ");
    for (int b = 0; b < 4; ++b)
        if (auto* k = chainKnob (fids[b]))
        {
            const int x0 = k->slider.getX() - 2, y0 = k->label.getY() - 21;
            const bool typed = (b == 0 || b == 3);
            const auto c = eqOn ? kBand[b] : kBand[b].withAlpha (0.45f);
            g.setColour (c);
            g.setFont (mono (12.5f));
            text (g, juce::String (b + 1) + "  " + bandName[b], { x0 + 4, y0, typed ? 3 * kCol - 66 : 3 * kCol - 10, 16 }, juce::Justification::left);
            g.setColour (c.withAlpha (eqOn ? 0.35f : 0.18f));
            g.fillRect (x0 + 4, y0 + 17, 3 * kCol - 10, 1);
        }

    //  a rule between the knobs and the meters
    for (const char* t : { "GLUE", "LIMITER" })
    {
        const auto r = chainSection (t);
        const int x = (juce::String (t) == "GLUE" ? glueBar.getX() : limBar.getX()) - 16;
        g.setColour (kFaint.brighter (0.4f));
        g.fillRect (x, r.getY() + 30, 1, r.getHeight() - 40);
    }

    //  the glue's rule of thumb, under its meter
    {
        g.setColour (kDim);
        g.setFont (mono (11.0f));
        text (g, "ON A MASTER: 1-2 dB ON THE LOUDEST PARTS", { glueBar.getX(), glueBar.getBottom() + 10, glueBar.getWidth(), 14 },
              juce::Justification::centredLeft);
    }

    //  the limiter's latency: the same on or off
    {
        const double fs = proc.getSampleRate();
        const int lat = proc.limiterLatency();
        juce::String t = "LATENCY " + juce::String (lat) + " SAMPLES";
        if (fs > 0.0) t << " (" << juce::String (1000.0 * lat / fs, 1) << " ms)";
        t << " - THE SAME ON OR OFF: NOTHING MOVES IN TIME";
        g.setColour (kDim);
        g.setFont (mono (11.0f));
        text (g, t, { limBar.getX(), limBar.getBottom() + 10, chainSection ("LIMITER").getRight() - 20 - limBar.getX(), 14 },
              juce::Justification::centredLeft);
    }

    //  the signal flow: what runs, in order
    machineart::drawPlate (g, flowR.toFloat());
    g.setColour (kIo);
    g.setFont (mono (12.5f));
    text (g, "SIGNAL FLOW", { flowR.getX() + 12, flowR.getY() + 6, 110, 16 }, juce::Justification::left);
    struct Chip { const char* name; juce::Colour c; bool on; };
    const Chip chips[] = { { "IN", kIo, true }, { "HIGH-PASS", kFilt, chainBlockOn ("HIGH-PASS") }, { "EQ", kHot, chainBlockOn ("EQ") },
                           { "GLUE", kComp, chainBlockOn ("GLUE") }, { "OUT", kIo, true }, { "LIMITER", kLim, chainBlockOn ("LIMITER") },
                           { "TO THE HOST", kIo, true } };
    const int n = (int) (sizeof (chips) / sizeof (chips[0]));
    const int cw = 104, gap = 34, cy = flowR.getY() + 30, ch = 24;
    int x = flowR.getX() + (flowR.getWidth() - (n * cw + (n - 1) * gap)) / 2;
    for (int i = 0; i < n; ++i)
    {
        const auto r = juce::Rectangle<int> (x, cy, cw, ch).toFloat();
        g.setColour (chips[i].on ? chips[i].c.withAlpha (0.22f) : kBack.withAlpha (0.6f));
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (chips[i].on ? chips[i].c : kFaint.brighter (0.4f));
        g.drawRoundedRectangle (r, 4.0f, 1.0f);
        g.setFont (mono (11.0f));
        g.setColour (chips[i].on ? kInk : kDim.withAlpha (0.8f));
        text (g, chips[i].name, r.toNearestInt().reduced (4, 0), juce::Justification::centred);
        if (i + 1 < n)
        {
            const float ax = r.getRight() + 5.0f, ay = r.getCentreY();
            g.setColour (kDim);
            g.drawLine (ax, ay, ax + gap - 16.0f, ay, 1.2f);
            juce::Path tri;
            tri.addTriangle (ax + gap - 17.0f, ay - 4.0f, ax + gap - 17.0f, ay + 4.0f, ax + gap - 10.0f, ay);
            g.fillPath (tri);
        }
        x += cw + gap;
    }
    g.setFont (mono (11.0f));
    g.setColour (clean ? kClean : kDim);
    text (g, clean ? juce::String ("EXPORT CLEAN: only OUT is left on the master - and on every bus, INPUT and OUT")
                   : juce::String ("Every block starts off: then the master passes the mix untouched but for OUT."),
          { flowR.getX() + 12, cy + ch + 12, flowR.getWidth() - 24, 14 }, juce::Justification::centred);
}

void MixMasterEditor::resized()
{
    role.setBounds (300, 16, 220, 18);
    cleanBtn.setBounds (528, 18, 172, 28);
    pageMix.setBounds (708, 18, 46, 28);
    pageChain.setBounds (756, 18, 48, 28);
    loadBtn.setBounds (808, 18, 96, 28);
    saveBtn.setBounds (908, 18, 96, 28);
    undoBtn.setBounds (1014, 18, 210, 28);

    presetBox.setBounds (106, 64, 184, 28);
    note.setBounds (296, 64, 404, 28);
    passageLabel.setBounds (704, 64, 64, 28);
    passage.setBounds (770, 69, 152, 18);
    balanceBtn.setBounds (928, 64, 78, 28);
    listenBtn.setBounds (1014, 64, 210, 28);

    listR = { 16, 100, 990, 594 };
    view.setBounds (listR.getX() + 6, listR.getY() + 30, listR.getWidth() - 12, 14 * MmBusRows::kRowH);
    busRows.setSize (view.getWidth() - view.getScrollBarThickness(), busRows.getHeight());
    summary.setBounds (16, 698, kW - 32, 36);       // two lines: a long MIX report wraps, then ends in "..."
    if (editPanel != nullptr) editPanel->setBounds (getLocalBounds());

    rightR = { 1014, 100, 210, 594 };
    outLabel.setBounds (rightR.getX() + 70, rightR.getY() + 34, 70, 14);
    outKnob.setBounds (rightR.getX() + 70, rightR.getY() + 48, 70, 98);
    meters.setBounds (rightR.getX() + 14, rightR.getY() + 164, rightR.getWidth() - 28, rightR.getHeight() - 178);

    //  ---- the CHAIN page: in the bus list's place --------------------------------------------
    chainSecs.clear();
    const int X = listR.getX(), W = listR.getWidth();
    //  row 1: HIGH-PASS | EQ (a row taller: the band names sit over the EQ knobs)
    const int yA = listR.getY(), hA = 30 + 14 + 14 + kKnobH + 8, kyA = yA + 44;
    const juce::Rectangle<int> rH (X, yA, 106, hA), rE (X + 114, yA, W - 114, hA);
    chainSecs.push_back ({ "HIGH-PASS", kFilt, rH });
    chainSecs.push_back ({ "EQ", kHot, rE });
    placeKnob ("m_hpf", rH.getX() + (rH.getWidth() - kCol) / 2, kyA);
    hpSlope.setBounds (rH.getX() + (rH.getWidth() - 56) / 2, yA + 25, 56, 17);
    eqIn.setBounds (rE.getX() + 40, yA + 5, 40, 20);
    const int groupGap = (rE.getWidth() - 20 - 12 * kCol) / 3;
    static const char* bandIds[4][3] = { { "m_b1f", "m_b1g", "m_b1q" }, { "m_b2f", "m_b2g", "m_b2q" },
                                         { "m_b3f", "m_b3g", "m_b3q" }, { "m_b4f", "m_b4g", "m_b4q" } };
    for (int b = 0; b < 4; ++b)
        for (int k = 0; k < 3; ++k)
            placeKnob (bandIds[b][k], rE.getX() + 10 + b * (3 * kCol + groupGap) + k * kCol, kyA);
    const int g1 = rE.getX() + 10, g4 = rE.getX() + 10 + 3 * (3 * kCol + groupGap);
    b1Type.setBounds (g1 + 3 * kCol - 58, yA + 25, 52, 17);
    b4Type.setBounds (g4 + 3 * kCol - 58, yA + 25, 52, 17);

    //  row 2: GLUE - its knobs, then its meter
    const int hB = 30 + 14 + kKnobH + 8;
    const int yB = yA + hA + 12, kyB = yB + 30;
    const juce::Rectangle<int> rG (X, yB, W, hB);
    chainSecs.push_back ({ "GLUE", kComp, rG });
    glueOn.setBounds (rG.getX() + 66, yB + 5, 40, 20);
    glueAuto.setBounds (rG.getX() + 112, yB + 5, 78, 20);
    const char* gl[8] = { "m_cthr", "m_crat", "m_catk", "m_crel", "m_cknee", "m_cmake", "m_cmix", "m_csc" };
    for (int i = 0; i < 8; ++i) placeKnob (gl[i], rG.getX() + 10 + i * kCol, kyB);
    glueBar.setBounds (rG.getX() + 10 + 8 * kCol + 32, yB + 40, rG.getRight() - 24 - (rG.getX() + 10 + 8 * kCol + 32), 50);

    //  row 3: THE LIMITER - its knobs, its meter, the true peak
    const int yC = yB + hB + 12, kyC = yC + 30;
    const juce::Rectangle<int> rL (X, yC, W, hB);
    chainSecs.push_back ({ "LIMITER", kLim, rL });
    limOn.setBounds (rL.getX() + 82, yC + 5, 40, 20);
    placeKnob ("ceil", rL.getX() + 10, kyC);
    placeKnob ("lgain", rL.getX() + 10 + kCol, kyC);
    placeKnob ("lrel", rL.getX() + 10 + 2 * kCol, kyC);
    limBar.setBounds (rL.getX() + 10 + 3 * kCol + 32, yC + 40, 380, 50);
    tpRead.setBounds (limBar.getRight() + 36, yC + 32, rL.getRight() - 24 - (limBar.getRight() + 36), 62);

    //  under them: the signal flow
    flowR = { X, yC + hB + 8, W, listR.getBottom() - (yC + hB + 8) };
}
