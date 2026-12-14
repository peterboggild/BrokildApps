#include "Editor.h"

#include <cmath>

namespace
{
    const juce::Colour bg (0xff141518), panel (0xff1c1e23), line (0xff2c2f36), ink (0xffe9e6df), dim (0xff8b8e95),
                       faint (0xff4a4d55), startC (0xffe8a33d), endC (0xff3cc3b5), playC (0xfff2f0ea);

    juce::Font font (float h, bool bold = false)
    {
        return juce::Font (juce::FontOptions ("Segoe UI", h, bold ? juce::Font::bold : juce::Font::plain));
    }

    juce::String fmtValue (const rop::ParamDesc& pd, double v)
    {
        if (pd.choices != nullptr)
        {
            juce::StringArray c; c.addTokens (pd.choices, "|", "");
            const int i = juce::jlimit (0, c.size() - 1, (int) std::lround (v - pd.lo));
            return c[i];
        }
        juce::String u (pd.unit);
        if (u == "Hz" && v >= 1000.0) return juce::String (v / 1000.0, v >= 10000.0 ? 1 : 2) + " kHz";
        const double span = pd.hi - pd.lo;
        const int dec = pd.step >= 1.0f ? 0 : (span >= 100.0 ? 0 : (span >= 10.0 ? 1 : 2));
        if (u == "d") u = juce::String::fromUTF8 ("\xc2\xb0");
        return juce::String (v, dec) + (u.isEmpty() ? "" : (u == juce::String::fromUTF8 ("\xc2\xb0") ? u : " " + u));
    }

    struct Look : juce::LookAndFeel_V4
    {
        Look()
        {
            setColour (juce::TextButton::buttonColourId, juce::Colour (0xff25282e));
            setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff3a3f48));
            setColour (juce::TextButton::textColourOffId, dim);
            setColour (juce::TextButton::textColourOnId, ink);
            setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff25282e));
            setColour (juce::ComboBox::textColourId, ink);
            setColour (juce::ComboBox::outlineColourId, line);
            setColour (juce::ComboBox::arrowColourId, dim);
            setColour (juce::PopupMenu::backgroundColourId, panel);
            setColour (juce::PopupMenu::textColourId, ink);
            setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff3a3f48));
            setColour (juce::Slider::textBoxTextColourId, ink);
            setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
            setColour (juce::Slider::rotarySliderOutlineColourId, line);
            setColour (juce::Label::textColourId, dim);
        }
        juce::Font getTextButtonFont (juce::TextButton&, int h) override { return font (juce::jmin (13.0f, h * 0.5f), true); }
        juce::Font getComboBoxFont (juce::ComboBox&) override { return font (13.0f, true); }
        juce::Font getPopupMenuFont() override { return font (14.0f); }
        juce::Font getLabelFont (juce::Label&) override { return font (12.0f, true); }
        juce::Label* createSliderTextBox (juce::Slider& s) override
        {
            auto* l = LookAndFeel_V4::createSliderTextBox (s);
            l->setFont (font (13.0f));
            l->setJustificationType (juce::Justification::centred);
            return l;
        }
    };
    Look& look() { static Look l; return l; }
}

// ---------------------------------------------------------------------------------------------------------------
Rite2Editor::Rite2Editor (Rite2Processor& p) : AudioProcessorEditor (p), proc (p), eng (p.engine)
{
    setLookAndFeel (&look());

    for (auto* b : { &followBtn, &fadeInBtn, &fadeOutBtn })
    {
        b->setClickingTogglesState (true);
        // lit when on: the colour of the ranges, dark lettering (they looked off when they were on)
        b->setColour (juce::TextButton::buttonOnColourId, startC.interpolatedWith (endC, 0.55f));
        b->setColour (juce::TextButton::textColourOnId, juce::Colours::black);
        addAndMakeVisible (*b);
    }
    followBtn.setTooltip ("Take the host's loop as the transition whenever it changes (in Tidespor: select a range and press L). Switch off to keep this transition while you loop somewhere else.");
    fadeInBtn.setTooltip ("Fade from dry to wet at the beginning of the transition");
    fadeOutBtn.setTooltip ("Fade from wet back to dry at the end of the transition");
    followBtn.onClick = [this] { eng.follow = followBtn.getToggleState(); };
    fadeInBtn.onClick = [this] { eng.fadeIn = fadeInBtn.getToggleState(); repaint(); };
    fadeOutBtn.onClick = [this] { eng.fadeOut = fadeOutBtn.getToggleState(); repaint(); };

    fadeLenBox.addItemList ({ "OVER A BEAT", "OVER A BAR", "OVER HALF", "OVER ALL OF IT" }, 1);
    fadeLenBox.setTooltip ("How long the fades take");
    fadeLenBox.onChange = [this] { eng.fadeLen = fadeLenBox.getSelectedItemIndex(); repaint(); };
    addAndMakeVisible (fadeLenBox);

    for (auto* b : { &startBtn, &endBtn })
    {
        b->setRadioGroupId (2510);
        b->setClickingTogglesState (true);
        addAndMakeVisible (*b);
    }
    startBtn.setColour (juce::TextButton::buttonOnColourId, startC.withAlpha (0.85f));
    endBtn.setColour (juce::TextButton::buttonOnColourId, endC.withAlpha (0.85f));
    startBtn.setColour (juce::TextButton::textColourOnId, juce::Colours::black);
    endBtn.setColour (juce::TextButton::textColourOnId, juce::Colours::black);
    startBtn.setTooltip ("The controls below set the effect at the START of its range");
    endBtn.setTooltip ("The controls below set the effect at the END of its range");
    startBtn.onClick = [this] { setEditingEnd (false); };
    endBtn.onClick = [this] { setEditingEnd (true); };

    copyBtn.onClick = [this]
    {
        auto& f = eng.fx[(size_t) sel];
        const auto& d = eng.desc (sel);
        for (int k = 0; k < d.numParams; ++k) { if (editEnd) f.A[k] = f.B[k]; else f.B[k] = f.A[k]; }
        refreshKnobs(); repaint();
    };
    wholeBtn.setTooltip ("This effect's range: all of the transition");
    wholeBtn.onClick = [this] { auto& f = eng.fx[(size_t) sel]; f.from = f.to = 0.0; repaint(); };
    resetBtn.setTooltip ("Both START and END back to the effect's own settings");
    resetBtn.onClick = [this] { eng.setDefaults (sel); refreshKnobs(); repaint(); };
    for (auto* b : { &copyBtn, &wholeBtn, &resetBtn }) addAndMakeVisible (*b);

    setSize (1120, 772);
    select (0);
    timerCallback();
    startTimerHz (30);
}

Rite2Editor::~Rite2Editor() { setLookAndFeel (nullptr); }

// ---- layout -------------------------------------------------------------------------------------------------------
void Rite2Editor::resized()
{
    auto r = getLocalBounds();
    header = r.removeFromTop (74);
    editor = r.removeFromBottom (232);
    timeline = r.reduced (14, 6);
    ruler = timeline.withHeight (rulerH);

    auto h = header.reduced (16, 0);
    auto right = h.removeFromRight (520);
    auto row = right.withSizeKeepingCentre (right.getWidth(), 30);
    followBtn.setBounds (row.removeFromLeft (122)); row.removeFromLeft (16);
    fadeInBtn.setBounds (row.removeFromLeft (92)); row.removeFromLeft (6);
    fadeOutBtn.setBounds (row.removeFromLeft (92)); row.removeFromLeft (6);
    fadeLenBox.setBounds (row.removeFromLeft (150));

    auto e = editor.reduced (16, 14);
    auto left = e.removeFromLeft (300);
    left.removeFromTop (58);
    auto se = left.removeFromTop (34);
    startBtn.setBounds (se.removeFromLeft (110)); se.removeFromLeft (4);
    endBtn.setBounds (se.removeFromLeft (110));
    left.removeFromTop (12);
    copyBtn.setBounds (left.removeFromTop (28).withWidth (224));
    left.removeFromTop (6);
    auto b = left.removeFromTop (28);
    wholeBtn.setBounds (b.removeFromLeft (150)); b.removeFromLeft (6);
    resetBtn.setBounds (b.removeFromLeft (68));

    // the knobs, up to seven in a row
    e.removeFromLeft (10);
    auto kr = e.withTrimmedTop (26);
    const int kw = 104;
    for (int i = 0; i < knobs.size(); ++i)
    {
        auto c = kr.removeFromLeft (kw);
        knobLabels[i]->setBounds (c.removeFromTop (20));
        knobs[i]->setBounds (c.removeFromTop (120).reduced (6, 0));
    }
}

juce::Rectangle<int> Rite2Editor::rowArea (int i) const
{
    return { timeline.getX() + nameW, timeline.getY() + rulerH + i * rowH, timeline.getWidth() - nameW, rowH };
}

juce::Rectangle<int> Rite2Editor::lampArea (int i) const
{
    return { timeline.getX(), timeline.getY() + rulerH + i * rowH, 28, rowH };
}

double Rite2Editor::xToRel (int x) const
{
    const auto iv = eng.interval();
    const auto a = rowArea (0);
    const double len = iv.valid() ? iv.end - iv.start : 16.0;
    return juce::jlimit (0.0, len, (x - a.getX()) / (double) a.getWidth() * len);
}

int Rite2Editor::relToX (double rel) const
{
    const auto iv = eng.interval();
    const auto a = rowArea (0);
    const double len = iv.valid() ? iv.end - iv.start : 16.0;
    return a.getX() + (int) std::lround (rel / len * a.getWidth());
}

double Rite2Editor::snap (double rel, bool bars) const
{
    const auto iv = eng.interval();
    if (! iv.valid()) return rel;
    const double g = bars ? iv.barLen() : iv.unit(), q = iv.start + rel;
    const double s = iv.barPhase + std::round ((q - iv.barPhase) / g) * g;
    return juce::jlimit (0.0, iv.end - iv.start, s - iv.start);
}

// ---- the selected effect's controls --------------------------------------------------------------------------------
void Rite2Editor::select (int i)
{
    sel = juce::jlimit (0, rite2::kNumFx - 1, i);
    knobs.clear(); knobLabels.clear();
    const auto& d = eng.desc (sel);
    for (int p = 0; p < d.numParams; ++p)
    {
        const auto& pd = d.params[p];
        auto* l = knobLabels.add (new juce::Label ({}, pd.name));
        l->setJustificationType (juce::Justification::centred);
        addAndMakeVisible (l);
        auto* k = knobs.add (new juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow));
        k->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 92, 22);
        k->setRange (pd.lo, pd.hi, pd.step > 0.0f ? pd.step : 0.0);
        if (pd.warp == rop::Warp::Log && pd.lo > 0.0f) k->setSkewFactorFromMidPoint (std::sqrt ((double) pd.lo * pd.hi));
        k->setDoubleClickReturnValue (true, pd.def);
        k->textFromValueFunction = [&pd] (double v) { return fmtValue (pd, v); };
        k->valueFromTextFunction = [&pd] (const juce::String& t) { return juce::jlimit ((double) pd.lo, (double) pd.hi, t.getDoubleValue()); };
        k->onValueChange = [this, p] { knobChanged (p); };
        addAndMakeVisible (k);
    }
    refreshKnobs();
    resized();
    repaint();
}

void Rite2Editor::setEditingEnd (bool end)
{
    editEnd = end;
    refreshKnobs();
    repaint();
}

void Rite2Editor::refreshKnobs()
{
    startBtn.setToggleState (! editEnd, juce::dontSendNotification);
    endBtn.setToggleState (editEnd, juce::dontSendNotification);
    copyBtn.setButtonText (editEnd ? juce::String::fromUTF8 ("COPY END \xe2\x86\x92 START") : juce::String::fromUTF8 ("COPY START \xe2\x86\x92 END"));
    copyBtn.setTooltip (editEnd ? "Make the START state the same as the END state" : "Make the END state the same as the START state");
    const auto& f = eng.fx[(size_t) sel];
    for (int p = 0; p < knobs.size(); ++p)
    {
        knobs[p]->setColour (juce::Slider::rotarySliderFillColourId, editEnd ? endC : startC);
        knobs[p]->setColour (juce::Slider::thumbColourId, editEnd ? endC : startC);
        knobs[p]->setValue (editEnd ? f.B[p] : f.A[p], juce::dontSendNotification);
        knobs[p]->updateText();
    }
}

void Rite2Editor::knobChanged (int p)
{
    auto& f = eng.fx[(size_t) sel];
    (editEnd ? f.B : f.A)[p] = (float) knobs[p]->getValue();
    repaint (editor);
}

// ---- drawing --------------------------------------------------------------------------------------------------------
void Rite2Editor::paint (juce::Graphics& g)
{
    g.fillAll (bg);
    const auto iv = eng.interval();
    const bool have = iv.valid();

    // ---- header
    g.setColour (panel); g.fillRect (header);
    g.setColour (line); g.drawHorizontalLine (header.getBottom() - 1, 0.0f, (float) getWidth());
    g.setColour (ink); g.setFont (font (21.0f, true));
    g.drawText ("RITE OF PASSAGE 2", 16, 12, 300, 26, juce::Justification::left);
    g.setColour (dim); g.setFont (font (12.0f));
    g.drawText (juce::String ("build ") + R2_BUILD_ID, 16, 40, 200, 16, juce::Justification::left);

    const int cx = 250, cw = getWidth() - 520 - 16 - cx - 10;
    if (have)
    {
        const double b0 = iv.barAt (iv.start), b1 = iv.barAt (iv.end), bars = (iv.end - iv.start) / iv.barLen();
        auto barText = [] (double b)
        {
            const double r = std::round (b);
            if (std::abs (b - r) < 1.0e-6) return juce::String ((int) r);
            return juce::String (b, 2);
        };
        g.setColour (ink); g.setFont (font (20.0f, true));
        g.drawText ("BAR " + barText (b0) + juce::String::fromUTF8 (" \xe2\x80\x93 ") + barText (b1), cx, 12, cw, 26, juce::Justification::left);
        g.setColour (dim); g.setFont (font (13.0f));
        juce::String sub = juce::String (bars, std::abs (bars - std::round (bars)) < 1.0e-6 ? 0 : 2) + (std::abs (bars - 1.0) < 1.0e-6 ? " bar" : " bars")
                         + juce::String::fromUTF8 (" \xc2\xb7 ") + juce::String (iv.num) + "/" + juce::String (iv.den)
                         + juce::String::fromUTF8 (" \xc2\xb7 ") + (eng.follow.load() ? "following the host's loop" : "kept (not following the loop)");
        g.drawText (sub, cx, 40, cw, 18, juce::Justification::left);
    }
    else
    {
        g.setColour (ink); g.setFont (font (16.0f, true));
        g.drawText ("No transition yet", cx, 12, cw, 24, juce::Justification::left);
        g.setColour (dim); g.setFont (font (13.0f));
        g.drawText ("In Tidespor: select the bars and press L. In another DAW: set the loop.", cx, 38, cw, 18, juce::Justification::left);
    }

    // ---- the ruler: bar numbers, beat ticks, and the dry/wet across the transition
    const auto a0 = rowArea (0);
    const int top = timeline.getY(), bottom = rowArea (rite2::kNumFx - 1).getBottom();
    g.setColour (panel); g.fillRect (juce::Rectangle<int> (a0.getX(), top, a0.getWidth(), bottom - top));
    if (have)
    {
        // the wet curve along the bottom of the ruler
        juce::Path wet;
        const float wy0 = (float) top + rulerH - 2, wh = 10.0f;
        wet.startNewSubPath ((float) a0.getX(), wy0);
        for (int x = a0.getX(); x <= a0.getRight(); x += 2)
        {
            const double q = iv.start + xToRel (x);
            const float w = eng.wetTarget (std::min (q, iv.end - 1.0e-9));
            wet.lineTo ((float) x, wy0 - wh * w);
        }
        wet.lineTo ((float) a0.getRight(), wy0); wet.closeSubPath();
        g.setGradientFill (juce::ColourGradient (startC.withAlpha (0.55f), (float) a0.getX(), 0, endC.withAlpha (0.55f), (float) a0.getRight(), 0, false));
        g.fillPath (wet);

        const double unit = iv.unit(), bl = iv.barLen();
        const double k0 = std::ceil ((iv.start - iv.barPhase) / unit - 1.0e-9);
        for (double k = k0;; k += 1.0)
        {
            const double q = iv.barPhase + k * unit;
            if (q > iv.end + 1.0e-9) break;
            const int x = relToX (q - iv.start);
            const double barF = (q - iv.barPhase) / bl;
            const bool isBar = std::abs (barF - std::round (barF)) < 1.0e-6;
            g.setColour (isBar ? faint.brighter (0.4f) : line);
            g.drawVerticalLine (x, (float) (top + (isBar ? 4 : 14)), (float) bottom);
            if (isBar)
            {
                g.setColour (ink); g.setFont (font (12.0f, true));
                g.drawText (juce::String ((int) std::lround (barF) + 1), x + 4, top + 2, 50, 14, juce::Justification::left);
            }
        }
        if (std::abs ((iv.start - iv.barPhase) / bl - std::round ((iv.start - iv.barPhase) / bl)) > 1.0e-6)
        {
            g.setColour (dim); g.setFont (font (11.0f));
            g.drawText (juce::String (iv.barAt (iv.start), 2), a0.getX() + 3, top + 2, 50, 14, juce::Justification::left);
        }
    }
    else
    {
        g.setColour (faint); g.setFont (font (13.0f));
        g.drawText ("the bars of the transition appear here", a0.withY (top).withHeight (rulerH), juce::Justification::centred);
    }

    // ---- the rows
    for (int i = 0; i < rite2::kNumFx; ++i)
    {
        const auto ra = rowArea (i);
        const auto& f = eng.fx[(size_t) i];
        const bool isSel = i == sel;
        const juce::Rectangle<int> whole (timeline.getX(), ra.getY(), timeline.getWidth(), rowH);
        if (isSel) { g.setColour (juce::Colour (0xff262a31)); g.fillRect (whole); }
        else if (i == hoverRow) { g.setColour (juce::Colour (0xff1f2227)); g.fillRect (whole); }
        g.setColour (line.withAlpha (0.6f)); g.drawHorizontalLine (ra.getBottom() - 1, (float) timeline.getX(), (float) timeline.getRight());

        // the lamp
        const auto la = lampArea (i).toFloat().withSizeKeepingCentre (11.0f, 11.0f);
        if (f.on) { g.setColour (startC.interpolatedWith (endC, 0.5f)); g.fillEllipse (la); }
        else      { g.setColour (faint); g.drawEllipse (la, 1.5f); }

        // the name
        g.setColour (f.on ? ink : dim); g.setFont (font (13.0f, f.on || isSel));
        g.drawText (eng.desc (i).name, timeline.getX() + 30, ra.getY(), nameW - 34, rowH, juce::Justification::left);

        if (! have) continue;
        // the range: START colour at its start, END colour at its end
        const int x0 = relToX (eng.fxFrom (i)), x1 = relToX (eng.fxTo (i));
        auto r = juce::Rectangle<int> (x0, ra.getY() + 3, std::max (4, x1 - x0), rowH - 7).toFloat();
        if (f.on)
        {
            g.setGradientFill (juce::ColourGradient (startC.withAlpha (isSel ? 0.95f : 0.7f), r.getX(), 0, endC.withAlpha (isSel ? 0.95f : 0.7f), r.getRight(), 0, false));
            g.fillRoundedRectangle (r, 4.0f);
            if (eng.active (i)) { g.setColour (playC.withAlpha (0.35f)); g.drawRoundedRectangle (r, 4.0f, 2.0f); }
        }
        else if (f.to > f.from)
        {
            g.setColour (faint); g.drawRoundedRectangle (r, 4.0f, 1.0f);
        }
        if (isSel && f.on)
        {
            g.setColour (playC); g.drawRoundedRectangle (r, 4.0f, 1.5f);
            // which end the controls are setting
            const float mx = editEnd ? r.getRight() - 6.0f : r.getX() + 6.0f;
            g.setColour (juce::Colours::black.withAlpha (0.8f)); g.fillEllipse (mx - 4.0f, r.getCentreY() - 4.0f, 8.0f, 8.0f);
            g.setColour (playC); g.drawEllipse (mx - 4.0f, r.getCentreY() - 4.0f, 8.0f, 8.0f, 1.5f);
        }
    }

    // the playhead
    if (have && eng.clock())
    {
        const double q = eng.playhead();
        if (q >= iv.start && q <= iv.end)
        {
            const int x = relToX (q - iv.start);
            g.setColour (playC); g.drawVerticalLine (x, (float) top, (float) bottom);
        }
    }
    if (! have)
    {
        g.setColour (dim); g.setFont (font (14.0f));
        g.drawText ("Select the bars in Tidespor and press L: the transition appears here.",
                    juce::Rectangle<int> (a0.getX(), a0.getY(), a0.getWidth(), rowH * 3), juce::Justification::centred);
    }

    // ---- the editor
    g.setColour (panel); g.fillRect (editor);
    g.setColour (line); g.drawHorizontalLine (editor.getY(), 0.0f, (float) getWidth());
    const auto& d = eng.desc (sel);
    const auto& f = eng.fx[(size_t) sel];
    auto e = editor.reduced (16, 14);
    g.setColour (ink); g.setFont (font (20.0f, true));
    g.drawText (d.name, e.getX(), e.getY(), 290, 26, juce::Justification::left);
    g.setColour (dim); g.setFont (font (13.0f));
    g.drawText (d.sub, e.getX(), e.getY() + 28, 290, 18, juce::Justification::left);

    juce::String note;
    bool same = true;
    for (int p = 0; p < d.numParams; ++p) same = same && f.A[p] == f.B[p];
    if (! f.on) note = "Off. Switch it on with its lamp, or draw its range on its row.";
    else if (same) note = "START and END are the same: the effect holds still across its range.";
    else
    {
        auto beats = [&] (double rel) { return juce::String (iv.barAt (iv.start + rel), 2); };
        note = have ? "Travels from START to END between bar " + beats (eng.fxFrom (sel)) + " and bar " + beats (eng.fxTo (sel)) + "."
                    : "Travels from START to END across its range.";
    }
    g.setColour (editEnd ? endC : startC); g.setFont (font (13.0f, true));
    g.drawText (editEnd ? "SETTING THE END" : "SETTING THE START", e.getX() + 310, e.getY(), 300, 18, juce::Justification::left);
    g.setColour (dim); g.setFont (font (13.0f));
    g.drawText (note, e.getX() + 470, e.getY(), e.getWidth() - 470, 18, juce::Justification::right);
}

// ---- the timeline's mouse -----------------------------------------------------------------------------------------
void Rite2Editor::mouseMove (const juce::MouseEvent& m)
{
    int row = -1;
    for (int i = 0; i < rite2::kNumFx; ++i)
        if (juce::Rectangle<int> (timeline.getX(), rowArea (i).getY(), timeline.getWidth(), rowH).contains (m.getPosition())) row = i;
    if (row != hoverRow) { hoverRow = row; repaint (timeline); }

    setMouseCursor (juce::MouseCursor::NormalCursor);
    if (row >= 0 && rowArea (row).contains (m.getPosition()) && eng.interval().valid())
    {
        const auto& f = eng.fx[(size_t) row];
        const int x0 = relToX (eng.fxFrom (row)), x1 = relToX (eng.fxTo (row));
        if (f.on || f.to > f.from)
        {
            if (std::abs (m.x - x0) <= 6 || std::abs (m.x - x1) <= 6) setMouseCursor (juce::MouseCursor::LeftRightResizeCursor);
            else if (m.x > x0 && m.x < x1) setMouseCursor (juce::MouseCursor::DraggingHandCursor);
        }
    }
}

void Rite2Editor::mouseDown (const juce::MouseEvent& m)
{
    drag = Drag::None;
    for (int i = 0; i < rite2::kNumFx; ++i)
    {
        const juce::Rectangle<int> whole (timeline.getX(), rowArea (i).getY(), timeline.getWidth(), rowH);
        if (! whole.contains (m.getPosition())) continue;
        auto& f = eng.fx[(size_t) i];
        if (i != sel) select (i);
        if (m.mods.isPopupMenu()) { showRowMenu (i); return; }
        if (lampArea (i).contains (m.getPosition())) { f.on = ! f.on; repaint(); return; }
        if (! rowArea (i).contains (m.getPosition()) || ! eng.interval().valid()) { repaint(); return; }

        const int x0 = relToX (eng.fxFrom (i)), x1 = relToX (eng.fxTo (i));
        const bool hasRange = f.on || f.to > f.from;
        dragRow = i;
        dragFrom0 = eng.fxFrom (i); dragTo0 = eng.fxTo (i);
        dragAnchor = xToRel (m.x);
        if (hasRange && std::abs (m.x - x0) <= 6)      { drag = Drag::From; setEditingEnd (false); }
        else if (hasRange && std::abs (m.x - x1) <= 6) { drag = Drag::To;   setEditingEnd (true); }
        else if (hasRange && m.x > x0 && m.x < x1)     drag = Drag::Move;
        else
        {
            drag = Drag::Draw;
            dragAnchor = snap (xToRel (m.x), m.mods.isShiftDown());
            f.from = dragAnchor; f.to = dragAnchor;
        }
        repaint();
        return;
    }
}

void Rite2Editor::mouseDrag (const juce::MouseEvent& m)
{
    if (drag == Drag::None || dragRow < 0) return;
    const auto iv = eng.interval();
    if (! iv.valid()) return;
    auto& f = eng.fx[(size_t) dragRow];
    const double len = iv.end - iv.start, minLen = iv.unit();
    const bool bars = m.mods.isShiftDown();
    const double at = snap (xToRel (m.x), bars);
    double a = dragFrom0, b = dragTo0;
    switch (drag)
    {
        case Drag::Draw: a = std::min (dragAnchor, at); b = std::max (dragAnchor, at); f.on = true; break;
        case Drag::From: a = std::min (at, dragTo0 - minLen); break;
        case Drag::To:   b = std::max (at, dragFrom0 + minLen); break;
        case Drag::Move:
        {
            const double d = snap (dragFrom0 + (xToRel (m.x) - dragAnchor), bars) - dragFrom0;
            const double w = dragTo0 - dragFrom0;
            a = juce::jlimit (0.0, len - w, dragFrom0 + d); b = a + w;
            break;
        }
        default: break;
    }
    f.from = juce::jlimit (0.0, len, a); f.to = juce::jlimit (0.0, len, b);
    repaint (timeline);
    repaint (editor);
}

void Rite2Editor::mouseUp (const juce::MouseEvent&)
{
    if (drag == Drag::Draw && dragRow >= 0)
    {
        auto& f = eng.fx[(size_t) dragRow];
        const auto iv = eng.interval();
        if (! (f.to > f.from + 1.0e-9))           // a click, not a drag: one beat from there
        {
            f.from = juce::jlimit (0.0, std::max (0.0, iv.end - iv.start - iv.unit()), f.from);
            f.to = f.from + iv.unit();
        }
        f.on = true;
    }
    drag = Drag::None; dragRow = -1;
    repaint();
}

void Rite2Editor::mouseDoubleClick (const juce::MouseEvent& m)
{
    for (int i = 0; i < rite2::kNumFx; ++i)
        if (rowArea (i).contains (m.getPosition()))
        {
            auto& f = eng.fx[(size_t) i];
            f.from = f.to = 0.0; f.on = true;     // all of the transition
            repaint();
        }
}

void Rite2Editor::showRowMenu (int i)
{
    auto& f = eng.fx[(size_t) i];
    juce::PopupMenu menu;
    menu.addItem (1, f.on ? "Switch off" : "Switch on");
    menu.addItem (2, "Range: all of the transition");
    menu.addItem (3, "START and END back to the effect's own settings");
    menu.showMenuAsync (juce::PopupMenu::Options(), [this, i] (int r)
    {
        auto& fx = eng.fx[(size_t) i];
        if (r == 1) fx.on = ! fx.on;
        if (r == 2) { fx.from = fx.to = 0.0; fx.on = true; }
        if (r == 3) { eng.setDefaults (i); if (i == sel) refreshKnobs(); }
        repaint();
    });
}

void Rite2Editor::timerCallback()
{
    followBtn.setToggleState (eng.follow.load(), juce::dontSendNotification);
    fadeInBtn.setToggleState (eng.fadeIn.load(), juce::dontSendNotification);
    fadeOutBtn.setToggleState (eng.fadeOut.load(), juce::dontSendNotification);
    if (fadeLenBox.getSelectedItemIndex() != eng.fadeLen.load()) fadeLenBox.setSelectedItemIndex (eng.fadeLen.load(), juce::dontSendNotification);
    repaint (header);
    repaint (timeline);
}
