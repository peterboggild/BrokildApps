#include "KlemLook.h"
using namespace klemlook;

KlemLook::KlemLook()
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

void KlemLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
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

void KlemLook::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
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
void KlemLook::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    machineart::drawSteelButton (g, b.getLocalBounds().toFloat(), b.getToggleState() && b.isEnabled(),
                                 b.findColour (juce::TextButton::buttonOnColourId), over, down, b.isEnabled());
}

void KlemLook::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    machineart::drawTape (g, r);
    juce::Path tri;
    const float ax = (float) w - 16.0f, ay = (float) h * 0.5f;
    tri.addTriangle (ax - 5, ay - 3, ax + 5, ay - 3, ax, ay + 4);
    g.setColour (kHot);
    g.fillPath (tri);
}

juce::Font KlemLook::getComboBoxFont (juce::ComboBox&) { return mono (14.0f); }

void KlemLook::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (10, 1, box.getWidth() - 32, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
    label.setJustificationType (juce::Justification::centredLeft);
}

void KlemLook::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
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

juce::Font KlemLook::getTextButtonFont (juce::TextButton& b, int h)
{
    //  the house size; a long caption steps down to fit, not below 9.5
    float sz = juce::jmin ((float) h * 0.55f, 12.5f);
    while (sz > 9.5f && juce::GlyphArrangement::getStringWidth (mono (sz), b.getButtonText()) > (float) b.getWidth() - 8.0f) sz -= 0.5f;
    return mono (sz);
}

juce::Font KlemLook::getPopupMenuFont() { return mono (14.5f); }

juce::Font KlemLook::getLabelFont (juce::Label& l)
{
    if (dynamic_cast<juce::Slider*> (l.getParentComponent()) != nullptr) return mono (12.0f);
    return juce::LookAndFeel_V4::getLabelFont (l);
}

void KlemLook::drawTooltip (juce::Graphics& g, const juce::String& t, int w, int h)
{
    g.setColour (kPanel2);
    g.fillRoundedRectangle (0, 0, (float) w, (float) h, 5.0f);
    g.setColour (kHot.withAlpha (0.6f));
    g.drawRoundedRectangle (0.5f, 0.5f, (float) w - 1, (float) h - 1, 5.0f, 1.0f);
    g.setColour (kInk);
    g.setFont (mono (13.0f));
    g.drawFittedText (t, 10, 6, w - 20, h - 12, juce::Justification::centredLeft, 10);
}

juce::Rectangle<int> KlemLook::getTooltipBounds (const juce::String& t, juce::Point<int> at, juce::Rectangle<int> parent)
{
    const int w = 380;
    const int lines = juce::jmax (1, (int) std::ceil (t.length() / 44.0));
    return juce::Rectangle<int> (at.x + 14, at.y + 18, w, 14 + lines * 17).constrainedWithin (parent);
}
