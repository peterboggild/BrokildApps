#include "PluginEditor.h"
#include "../../../shared/MixalotNames.h"
#include "../../../shared/MixalotTitle.h"
#include "MachineArt.h"      // the drum family's shared machine parts

#include <cstring>

namespace
{
    const juce::Colour kBack   { 0xff0d0e10 };
    const juce::Colour kPanel2 { 0xff1f2227 };
    const juce::Colour kInk    { 0xffece8df };
    const juce::Colour kDim    { 0xff858c98 };
    const juce::Colour kFaint  { 0xff2c3037 };
    const juce::Colour kHot    { 0xffffa21f };   // the house accent: amber
    const juce::Colour kWarn   { 0xffff6a5a };

    const juce::Colour kBand[4] = { juce::Colour (0xffff6a2a), juce::Colour (0xffffd23a),
                                    juce::Colour (0xff3fd6a6), juce::Colour (0xff6aa8ff) };
    const juce::Colour kFilt  { 0xff36c9bd };
    const juce::Colour kComp  { 0xff4aa8ff };
    const juce::Colour kTrans { 0xffb58cff };
    const juce::Colour kSat   { 0xffff5f4a };
    const juce::Colour kDs    { 0xffff7ab8 };   // the de-esser
    const juce::Colour kIo    { 0xffcfd3da };
    const juce::Colour kClean { 0xffb58cff };   // EXPORT CLEAN: the master's colour for it

    constexpr int kW = 1240, kH = 744, kCol = 70, kKnobH = 98;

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

    juce::String hzText (double v)
    {
        return v >= 1000.0 ? juce::String (v / 1000.0, v >= 10000.0 ? 1 : 2) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz";
    }

    //  what a band IS on the bus it is named for
    juce::String bandTip (const juce::String& label, int bus)
    {
        const bool drums = bus == bs::B_DRUMS, synth = bus == bs::B_SYNTH, vocal = bus == bs::B_VOCAL;
        if (bus == bs::B_NEUTRAL)
        {
            if (label == "LOW")      return "LOW - the bottom: weight and rumble. A shelf moves it all, a bell picks one spot.";
            if (label == "LOW MID")  return "LOW MID - warmth, and mud when there is too much of it (200-600 Hz).";
            if (label == "HIGH MID") return "HIGH MID - what makes a sound come forward (up) or stand back (down).";
            if (label == "HIGH")     return "HIGH - brightness and hiss. A gentle shelf.";
        }
        if (label == "LOW")      return drums ? "LOW - the weight of the bus: the kick's body and the floor tom. A shelf lifts it all, a bell picks one note."
                                              : "LOW - the bottom of the synths. Pads and leads rarely need it: cut it to leave room for the bass.";
        if (label == "WEIGHT")   return "WEIGHT - the bass's fundamental, around 100 Hz: how heavy it feels. A wide bell.";
        if (label == "BODY")     return "BODY - the guitars' lower body and thump. Usually left alone or trimmed.";
        if (label == "BOX")      return drums ? "BOX - where the kit's cardboard, boxy ring collects. A small cut here opens the bus up."
                                              : "BOX - the hollow, boxy mids of a voice in a small room. A small cut.";
        if (label == "MUD")      return vocal ? "MUD - the low mids that make a voice thick and muffled. Cut a little."
                                              : "MUD - the low mids (200-500 Hz) that blur the mix when every part has them. Cut, do not boost.";
        if (label == "PUNCH")    return "PUNCH - the stick and the beater: what lets the drums cut through guitars and keys.";
        if (label == "GROWL")    return "GROWL - the bass's grind and its note definition, around 1 kHz: what makes it audible on small speakers.";
        if (label == "BITE")     return "BITE - the guitars' attack and edge. It is also where the vocal lives, so a small dip makes room for it.";
        if (label == "PRESENCE") return vocal ? "PRESENCE - what brings the voice to the front of the mix."
                                              : "PRESENCE - what brings the synths forward. A little out of here makes room for the vocal.";
        if (label == "STRING")   return "STRING - finger and pick noise, the top of the bass. Shelve it down for a rounder bass.";
        if (label == "FIZZ")     return "FIZZ - the harsh top of distorted guitars. Shelve it down gently.";
        if (label == "AIR")      return drums ? "AIR - the very top: cymbal shimmer and room. A gentle shelf."
                                              : (synth ? "AIR - the very top: sparkle. A gentle shelf; a low-pass below it tames hiss."
                                                       : "AIR - the very top: breath and sparkle. A gentle shelf.");
        return label;
    }
}

int  BusStripEditor::paintedTextMisfits()      { return gMisfits; }
void BusStripEditor::resetPaintedTextMisfits() { gMisfits = 0; gMisfitText.clear(); gPainted.clear(); }
juce::StringArray BusStripEditor::paintedTextMisfitList() { return gMisfitText; }
juce::StringArray BusStripEditor::paintedTexts() { return gPainted; }

//==============================================================================
BsLook::BsLook()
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

void BsLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                               float a0, float a1, juce::Slider& s)
{
    const auto accent = s.findColour (juce::Slider::rotarySliderFillColourId);
    const float size = (float) juce::jmin (w, h) - 4.0f;
    const auto c = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).getCentre();
    const float r = size * 0.5f;

    const bool bip = (bool) s.getProperties()["bipolar"];
    const float aVal = a0 + pos * (a1 - a0);
    //  a bipolar knob's arc starts at ZERO, wherever zero is on its range
    const double zp = (s.getMinimum() < 0.0 && s.getMaximum() > 0.0) ? s.valueToProportionOfLength (0.0) : 0.5;
    const float aFrom = bip ? a0 + (float) zp * (a1 - a0) : a0;
    juce::Path track, arc;
    track.addCentredArc (c.x, c.y, r - 2.0f, r - 2.0f, 0.0f, a0, a1, true);
    g.setColour (kFaint);
    g.strokePath (track, juce::PathStrokeType (3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    arc.addCentredArc (c.x, c.y, r - 2.0f, r - 2.0f, 0.0f, juce::jmin (aFrom, aVal), juce::jmax (aFrom, aVal), true);
    g.setColour (s.isEnabled() ? accent : accent.withAlpha (0.30f));
    g.strokePath (arc, juce::PathStrokeType (3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float kd = (r - 5.0f) * 2.0f;
    if (machineart::drawKnob (g, juce::Rectangle<float> (kd, kd).withCentre (c), aVal, "knob.png", s.isEnabled()))
        return;
    const float cr = r - 7.0f;
    juce::ColourGradient cap (juce::Colour (0xff3a3f47), c.x - cr * 0.5f, c.y - cr * 0.7f,
                              juce::Colour (0xff121417), c.x + cr * 0.4f, c.y + cr * 0.8f, false);
    g.setGradientFill (cap);
    g.fillEllipse (c.x - cr, c.y - cr, cr * 2.0f, cr * 2.0f);
    const float px = c.x + std::sin (aVal) * (cr - 3.0f), py = c.y - std::cos (aVal) * (cr - 3.0f);
    g.setColour (kInk);
    g.drawLine (c.x + std::sin (aVal) * cr * 0.35f, c.y - std::cos (aVal) * cr * 0.35f, px, py, 2.2f);
}

//  a slim horizontal control (EQ AMOUNT): a recessed well, the value lit from
//  the left, a tick where the control is neutral (its double-click value), a steel thumb
void BsLook::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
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
    if (s.isDoubleClickReturnEnabled())
    {
        const float nx = (float) x + (float) s.valueToProportionOfLength (s.getDoubleClickReturnValue()) * (float) w;
        g.setColour (kInk.withAlpha (0.7f));
        g.fillRect (nx - 0.5f, well.getY() - 3.0f, 1.0f, well.getHeight() + 6.0f);
    }
    const auto thumb = juce::Rectangle<float> (8.0f, (float) h - 4.0f).withCentre ({ pos, (float) y + (float) h * 0.5f });
    juce::ColourGradient tg (juce::Colour (0xffc9cfd4), thumb.getX(), thumb.getY(), juce::Colour (0xff4f575d), thumb.getX(), thumb.getBottom(), false);
    g.setGradientFill (tg);
    g.fillRoundedRectangle (thumb, 2.0f);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawRoundedRectangle (thumb, 2.0f, 1.0f);
}

//  a switch that is out (disabled - a block that is off, or EXPORT CLEAN) is never
//  drawn lit, whatever it holds: unlit steel, its caption dimmed
void BsLook::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    machineart::drawSteelButton (g, b.getLocalBounds().toFloat(), b.getToggleState() && b.isEnabled(),
                                 b.findColour (juce::TextButton::buttonOnColourId), over, down, b.isEnabled());
}

void BsLook::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    machineart::drawTape (g, r);
    juce::Path tri;
    const float ax = (float) w - 16.0f, ay = (float) h * 0.5f;
    tri.addTriangle (ax - 5, ay - 3, ax + 5, ay - 3, ax, ay + 4);
    g.setColour (kHot);
    g.fillPath (tri);
}

juce::Font BsLook::getComboBoxFont (juce::ComboBox&) { return mono (14.0f); }

void BsLook::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (10, 1, box.getWidth() - 32, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
    label.setJustificationType (juce::Justification::centredLeft);
}

void BsLook::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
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

juce::Font BsLook::getTextButtonFont (juce::TextButton& b, int h)
{
    //  the house size; a long caption (LISTENING FOR THE MASTER 3.2 s) steps down to fit, not below 9.5
    float sz = juce::jmin ((float) h * 0.55f, 12.5f);
    while (sz > 9.5f && juce::GlyphArrangement::getStringWidth (mono (sz), b.getButtonText()) > (float) b.getWidth() - 8.0f) sz -= 0.5f;
    return mono (sz);
}
juce::Font BsLook::getPopupMenuFont()                          { return mono (14.5f); }

juce::Font BsLook::getLabelFont (juce::Label& l)
{
    if (dynamic_cast<juce::Slider*> (l.getParentComponent()) != nullptr) return mono (12.0f);
    return juce::LookAndFeel_V4::getLabelFont (l);
}

void BsLook::drawTooltip (juce::Graphics& g, const juce::String& t, int w, int h)
{
    g.setColour (kPanel2);
    g.fillRoundedRectangle (0, 0, (float) w, (float) h, 5.0f);
    g.setColour (kHot.withAlpha (0.6f));
    g.drawRoundedRectangle (0.5f, 0.5f, (float) w - 1, (float) h - 1, 5.0f, 1.0f);
    g.setColour (kInk);
    g.setFont (mono (13.0f));
    g.drawFittedText (t, 10, 6, w - 20, h - 12, juce::Justification::centredLeft, 8);
}

juce::Rectangle<int> BsLook::getTooltipBounds (const juce::String& t, juce::Point<int> at, juce::Rectangle<int> parent)
{
    const int w = 360;
    const int lines = juce::jmax (1, (int) std::ceil (t.length() / 42.0));
    const int h = 14 + lines * 17;
    return juce::Rectangle<int> (at.x + 14, at.y + 18, w, h).constrainedWithin (parent);
}

//==============================================================================
//  THE EQ DISPLAY
namespace
{
    constexpr double kButterA = 0.54119610014619698;
    constexpr double kButterB = 1.30656296487637652;
    constexpr double kRoot2   = 0.70710678118654752;

    //  the response the engine runs, from the same designs it runs (bs_engine.cpp
    //  updateCoefs and the filter section of process), at its rate
    struct Curve
    {
        double fs;
        const bs::Params& p;
        double band (int b, double f) const
        {
            const float fr[4] = { p.b1f, p.b2f, p.b3f, p.b4f }, gn[4] = { p.b1g, p.b2g, p.b3g, p.b4g }, q[4] = { p.b1q, p.b2q, p.b3q, p.b4q };
            de::FType t = de::F_PEAK;
            if (b == 0 && p.b1t < 0.5f) t = de::F_LSHELF;
            if (b == 3 && p.b4t < 0.5f) t = de::F_HSHELF;
            //  EQ AMOUNT: the engine designs every band with gain * amount
            const auto c = de::design (t, fr[b], fs, gn[b] * std::max (0.0f, p.eqamt), q[b]);
            return c.identity() ? 0.0 : de::magDb (c, f, fs);
        }
        double filters (double f) const
        {
            double d = 0;
            if (p.hpfs > 1.5f)      d += de::magDb (de::design (de::F_HP, p.hpf, fs, 0, kButterA), f, fs) + de::magDb (de::design (de::F_HP, p.hpf, fs, 0, kButterB), f, fs);
            else if (p.hpfs > 0.5f) d += de::magDb (de::design (de::F_HP, p.hpf, fs, 0, kRoot2), f, fs);
            if (p.lpfs > 1.5f)      d += de::magDb (de::design (de::F_LP, p.lpf, fs, 0, kButterA), f, fs) + de::magDb (de::design (de::F_LP, p.lpf, fs, 0, kButterB), f, fs);
            else if (p.lpfs > 0.5f) d += de::magDb (de::design (de::F_LP, p.lpf, fs, 0, kRoot2), f, fs);
            return d;
        }
        double total (double f) const
        {
            double d = filters (f);
            if (p.eq > 0.5f) for (int b = 0; b < 4; ++b) d += band (b, f);
            return d;
        }
    };

    void fftInPlace (std::vector<double>& re, std::vector<double>& im)
    {
        const int n = (int) re.size();
        for (int i = 1, j = 0; i < n; ++i)
        {
            int bit = n >> 1;
            for (; j & bit; bit >>= 1) j ^= bit;
            j ^= bit;
            if (i < j) { std::swap (re[(size_t) i], re[(size_t) j]); std::swap (im[(size_t) i], im[(size_t) j]); }
        }
        for (int len = 2; len <= n; len <<= 1)
        {
            const double ang = -2.0 * juce::MathConstants<double>::pi / len;
            const double wr = std::cos (ang), wi = std::sin (ang);
            for (int i = 0; i < n; i += len)
            {
                double cr = 1.0, ci = 0.0;
                for (int k = 0; k < len / 2; ++k)
                {
                    const size_t a = (size_t) (i + k), b = (size_t) (i + k + len / 2);
                    const double tr = re[b] * cr - im[b] * ci, ti = re[b] * ci + im[b] * cr;
                    re[b] = re[a] - tr; im[b] = im[a] - ti;
                    re[a] += tr; im[a] += ti;
                    const double nr = cr * wr - ci * wi;
                    ci = cr * wi + ci * wr; cr = nr;
                }
            }
        }
    }

    //  the last `size` samples of a ring, Hann-windowed, in dBFS (a full-scale sine reads 0)
    void spectrumDb (const float* ring, int ringSize, int writePos, int size, std::vector<float>& out)
    {
        std::vector<double> re ((size_t) size), im ((size_t) size, 0.0);
        double wsum = 0.0;
        for (int i = 0; i < size; ++i)
        {
            const int k = (writePos - size + i + ringSize * 4) % ringSize;
            const double w = 0.5 - 0.5 * std::cos (2.0 * juce::MathConstants<double>::pi * i / (size - 1));
            re[(size_t) i] = ring[k] * w;
            wsum += w;
        }
        fftInPlace (re, im);
        out.resize ((size_t) size / 2);
        const double norm = 2.0 / wsum;
        for (int b = 0; b < size / 2; ++b)
            out[(size_t) b] = (float) (20.0 * std::log10 (std::max (1e-12, std::hypot (re[(size_t) b], im[(size_t) b]) * norm)));
    }
}

juce::Rectangle<float> BsEqDisplay::plot() const
{
    return getLocalBounds().toFloat().reduced (14.0f, 10.0f).withTrimmedTop (24.0f).withTrimmedBottom (16.0f).withTrimmedRight (26.0f);
}

float BsEqDisplay::xOf (double hz) const
{
    const auto p = plot();
    return p.getX() + (float) (std::log (hz / 20.0) / std::log (1000.0)) * p.getWidth();
}

double BsEqDisplay::hzOf (float x) const
{
    const auto p = plot();
    return 20.0 * std::pow (1000.0, juce::jlimit (0.0, 1.0, (double) ((x - p.getX()) / p.getWidth())));
}

float BsEqDisplay::yOf (double db) const
{
    const auto p = plot();
    return p.getCentreY() - (float) (db / 20.0) * p.getHeight() * 0.5f;
}

double BsEqDisplay::dbOf (float y) const
{
    const auto p = plot();
    return -(double) (y - p.getCentreY()) / (p.getHeight() * 0.5) * 20.0;
}

juce::Point<float> BsEqDisplay::nodePos (int i, const bs::Params& p) const
{
    const double fs = juce::jmax (8000.0, proc.getEngine().sampleRate());
    const Curve cv { fs, p };
    const float fr[4] = { p.b1f, p.b2f, p.b3f, p.b4f }, gn[4] = { p.b1g, p.b2g, p.b3g, p.b4g };
    const auto pl = plot();
    if (i < 4) return { juce::jlimit (pl.getX(), pl.getRight(), xOf (fr[i])), yOf (gn[i]) };
    const double f = i == 4 ? p.hpf : p.lpf;
    return { juce::jlimit (pl.getX(), pl.getRight(), xOf (f)), yOf (juce::jlimit (-19.0, 19.0, cv.total (f))) };
}

int BsEqDisplay::hit (juce::Point<float> at) const
{
    const auto p = proc.currentParams();
    int best = -1; float bd = 15.0f;
    for (int i = 0; i < 6; ++i)
    {
        if (i == 4 && p.hpfs < 0.5f) continue;
        if (i == 5 && p.lpfs < 0.5f) continue;
        const float d = nodePos (i, p).getDistanceFrom (at);
        if (d < bd) { bd = d; best = i; }
    }
    return best;
}

void BsEqDisplay::setParam (const char* id, float v)
{
    if (auto* prm = proc.apvts.getParameter (id))
        prm->setValueNotifyingHost (prm->convertTo0to1 (v));
}

void BsEqDisplay::updateSpectra()
{
    auto& e = proc.getEngine();
    std::vector<float> a, b;
    const int pos = e.ringPos();
    spectrumDb (e.ringPre(), bs::Engine::kRing, pos, 4096, a);
    spectrumDb (e.ringPost(), bs::Engine::kRing, pos, 4096, b);
    auto fall = [] (std::vector<float>& held, const std::vector<float>& now)
    {
        if (held.size() != now.size()) { held = now; return; }
        for (size_t i = 0; i < now.size(); ++i) held[i] = std::max (now[i], held[i] - 1.2f);
    };
    fall (preDb, a);
    fall (postDb, b);
    repaint();
}

void BsEqDisplay::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (kBack);
    g.fillRoundedRectangle (b, 8.0f);
    machineart::drawBezel (g, b, 8.0f);
    const auto pl = plot();
    const auto p = proc.currentParams();
    const auto& bd = bs::bus (proc.currentBus());
    const double fs = juce::jmax (8000.0, proc.getEngine().sampleRate());
    const Curve cv { fs, p };

    //  ---- the grid --------------------------------------------------------
    g.setFont (mono (11.0f));
    for (double f : { 20.0, 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0, 20000.0 })
    {
        const float x = xOf (f);
        g.setColour (kFaint.withAlpha (0.9f));
        g.drawVerticalLine ((int) x, pl.getY(), pl.getBottom());
        g.setColour (kDim);
        const juce::String t = f >= 1000.0 ? juce::String ((int) (f / 1000.0)) + "k" : juce::String ((int) f);
        text (g, t, { (int) x - 20, (int) pl.getBottom() + 2, 40, 13 }, juce::Justification::centred);
    }
    for (int db = -18; db <= 18; db += 6)
    {
        const float y = yOf (db);
        g.setColour (db == 0 ? kDim.withAlpha (0.55f) : kFaint.withAlpha (0.7f));
        g.drawHorizontalLine ((int) y, pl.getX(), pl.getRight());
        g.setColour (kDim);
        text (g, (db > 0 ? "+" : "") + juce::String (db), { (int) pl.getRight() + 2, (int) y - 7, 26, 14 }, juce::Justification::left);
    }

    //  ---- the sound: before (grey line), after (lit) ---------------------------
    auto spec = [&] (const std::vector<float>& d, bool filled, juce::Colour c)
    {
        if (d.empty()) return;
        const int bins = (int) d.size();
        juce::Path path;
        bool any = false;
        for (float x = pl.getX(); x <= pl.getRight(); x += 2.0f)
        {
            const double f0 = hzOf (x), f1 = hzOf (x + 2.0f);
            int i0 = (int) (f0 / (fs * 0.5) * bins);
            int i1 = juce::jmax (i0 + 1, (int) (f1 / (fs * 0.5) * bins));
            i0 = juce::jlimit (1, bins - 1, i0); i1 = juce::jlimit (i0 + 1, bins, i1);
            float m = -200.0f;
            for (int i = i0; i < i1; ++i) m = juce::jmax (m, d[(size_t) i]);
            //  the spectrum on its own scale: -84 dBFS at the floor, 0 at the top
            const float y = pl.getBottom() - juce::jlimit (0.0f, 1.0f, (m + 84.0f) / 84.0f) * pl.getHeight();
            if (! any) { path.startNewSubPath (x, filled ? pl.getBottom() : y); if (filled) path.lineTo (x, y); any = true; }
            else path.lineTo (x, y);
        }
        if (! any) return;
        if (filled)
        {
            path.lineTo (pl.getRight(), pl.getBottom());
            path.closeSubPath();
            g.setColour (c.withAlpha (0.22f));
            g.fillPath (path);
        }
        else
        {
            g.setColour (c);
            g.strokePath (path, juce::PathStrokeType (1.2f));
        }
    };
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (pl.toNearestInt());
        spec (preDb, false, kDim.withAlpha (0.55f));
        spec (postDb, true, kHot);
    }
    if (note.isNotEmpty())
    {
        g.setFont (mono (12.0f));
        g.setColour (kDim);
        text (g, note, pl.toNearestInt().withTrimmedTop (14).withHeight (16), juce::Justification::centred);
    }

    //  ---- each band's own shape, then the whole curve ------------------------------
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (pl.toNearestInt());
        const float y0 = yOf (0.0);
        for (int bnd = 0; bnd < 4; ++bnd)
        {
            juce::Path fill;
            fill.startNewSubPath (pl.getX(), y0);
            for (float x = pl.getX(); x <= pl.getRight(); x += 3.0f)
                fill.lineTo (x, yOf (juce::jlimit (-22.0, 22.0, cv.band (bnd, hzOf (x)))));
            fill.lineTo (pl.getRight(), y0);
            fill.closeSubPath();
            g.setColour (kBand[bnd].withAlpha (p.eq > 0.5f ? 0.16f : 0.05f));
            g.fillPath (fill);
        }
        juce::Path tot;
        int pts = 0;
        lastCurveDb.clear();
        for (float x = pl.getX(); x <= pl.getRight(); x += 1.5f)
        {
            const double db = cv.total (hzOf (x));
            lastCurveDb.push_back (db);
            const float y = yOf (juce::jlimit (-22.0, 22.0, db));
            if (pts++ == 0) tot.startNewSubPath (x, y); else tot.lineTo (x, y);
        }
        lastCurvePixels = pts;
        g.setColour (kInk.withAlpha (0.25f));
        g.strokePath (tot, juce::PathStrokeType (5.0f));
        g.setColour (kInk);
        g.strokePath (tot, juce::PathStrokeType (2.0f));
    }

    //  ---- the nodes ------------------------------------------------------------------
    for (int i = 5; i >= 0; --i)
    {
        if (i == 4 && p.hpfs < 0.5f) continue;
        if (i == 5 && p.lpfs < 0.5f) continue;
        const auto np = nodePos (i, p);
        const bool on = (i == drag || i == hover);
        if (i < 4)
        {
            const auto c = kBand[i].withMultipliedAlpha (p.eq > 0.5f ? 1.0f : 0.45f);
            if (on)
            {
                //  where this band can go on THIS bus
                g.setColour (c.withAlpha (0.10f));
                g.fillRect (juce::Rectangle<float>::leftTopRightBottom (xOf (bd.band[i].lo), pl.getY(), xOf (bd.band[i].hi), pl.getBottom()));
            }
            g.setColour (c);
            g.fillEllipse (juce::Rectangle<float> (on ? 20.0f : 17.0f, on ? 20.0f : 17.0f).withCentre (np));
            g.setColour (juce::Colours::black);
            g.setFont (mono (12.0f));
            text (g, juce::String (i + 1), juce::Rectangle<float> (20, 20).withCentre (np).toNearestInt(), juce::Justification::centred);
            g.setColour (c);
            g.setFont (mono (11.0f));
            const float ty = np.y < pl.getY() + 26 ? np.y + 12 : np.y - 25;
            text (g, bd.band[i].label, juce::Rectangle<float> (np.x - 50, ty, 100, 13).toNearestInt(), juce::Justification::centred);
        }
        else
        {
            g.setColour (kFilt);
            g.fillRect (juce::Rectangle<float> (on ? 14.0f : 11.0f, on ? 14.0f : 11.0f).withCentre (np));
            g.setFont (mono (11.0f));
            const float ty = np.y < pl.getY() + 26 ? np.y + 10 : np.y - 22;
            text (g, i == 4 ? "HPF" : "LPF", juce::Rectangle<float> (np.x - 30, ty, 60, 13).toNearestInt(), juce::Justification::centred);
        }
    }

    //  ---- the readout --------------------------------------------------------------------
    g.setFont (mono (13.0f));
    g.setColour (kInk);
    text (g, juce::String (bd.name) + " BUS   " + proc.currentName(), { (int) b.getX() + 16, (int) b.getY() + 8, 470, 18 }, juce::Justification::left);
    g.setFont (mono (11.0f));
    if (hover >= 0)
    {
        juce::String info;
        if (hover < 4)
        {
            const float fr[4] = { p.b1f, p.b2f, p.b3f, p.b4f }, gn[4] = { p.b1g, p.b2g, p.b3g, p.b4g }, q[4] = { p.b1q, p.b2q, p.b3q, p.b4q };
            info = juce::String (bd.band[hover].label) + "  " + hzText (fr[hover]) + "  " + (gn[hover] > 0 ? "+" : "") + juce::String (gn[hover], 1)
                 + " dB  Q " + juce::String (q[hover], 2) + "   (drag, wheel = width, double-click = flat)";
        }
        else
        {
            const float f = hover == 4 ? p.hpf : p.lpf;
            const float s = hover == 4 ? p.hpfs : p.lpfs;
            info = juce::String (hover == 4 ? "HIGH-PASS  " : "LOW-PASS  ") + hzText (f) + "  " + (s > 1.5f ? "24" : "12") + " dB/oct   (drag)";
        }
        g.setColour (kDim);
        text (g, info, { (int) b.getRight() - 500, (int) b.getY() + 9, 484, 16 }, juce::Justification::right);
    }
    else if (! out)
    {
        //  the legend: BEFORE (grey line) and AFTER (lit fill)
        const int right = (int) b.getRight() - 20, ty = (int) b.getY() + 9;
        const int wA = (int) std::ceil (juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), "AFTER")) + 2;
        const int wB = (int) std::ceil (juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), "BEFORE")) + 2;
        g.setColour (kDim);
        text (g, "AFTER", { right - wA, ty, wA, 16 }, juce::Justification::left);
        g.setColour (kHot.withAlpha (0.6f));
        g.fillRect ((float) (right - wA - 18), (float) ty + 4.0f, 12.0f, 7.0f);
        g.setColour (kDim);
        const int xB = right - wA - 34 - wB;
        text (g, "BEFORE", { xB, ty, wB, 16 }, juce::Justification::left);
        g.setColour (kDim.withAlpha (0.7f));
        g.fillRect ((float) (xB - 18), (float) ty + 7.0f, 12.0f, 2.0f);
    }

    //  EXPORT CLEAN: the EQ and the filters are out - the curve stays, dimmed
    if (out)
    {
        g.setColour (juce::Colours::black.withAlpha (0.42f));
        g.fillRoundedRectangle (pl.expanded (4.0f), 6.0f);
        g.setFont (mono (12.0f));
        g.setColour (kClean);
        text (g, "EQ AND FILTERS OUT - EXPORT CLEAN", { (int) b.getRight() - 320, (int) b.getY() + 9, 300, 16 }, juce::Justification::right);
    }
}

void BsEqDisplay::mouseMove (const juce::MouseEvent& e)
{
    const int h = out ? -1 : hit (e.position);
    if (h != hover) { hover = h; repaint(); }
    setMouseCursor (h >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
}

void BsEqDisplay::mouseExit (const juce::MouseEvent&)
{
    if (hover >= 0 && drag < 0) { hover = -1; repaint(); }
}

void BsEqDisplay::mouseDown (const juce::MouseEvent& e)
{
    drag = out ? -1 : hit (e.position);
    if (drag < 0) return;
    static const char* f[4] = { "b1f", "b2f", "b3f", "b4f" }, *gn[4] = { "b1g", "b2g", "b3g", "b4g" };
    dragId[0] = drag < 4 ? f[drag] : (drag == 4 ? "hpf" : "lpf");
    dragId[1] = drag < 4 ? gn[drag] : "";
    for (auto& id : dragId)
        if (id.isNotEmpty()) if (auto* prm = proc.apvts.getParameter (id)) prm->beginChangeGesture();
}

void BsEqDisplay::mouseDrag (const juce::MouseEvent& e)
{
    if (drag < 0) return;
    const auto& bd = bs::bus (proc.currentBus());
    double f = hzOf (e.position.x);
    if (drag < 4)
    {
        f = juce::jlimit ((double) bd.band[drag].lo, (double) bd.band[drag].hi, f);
        setParam (dragId[0].toRawUTF8(), (float) f);
        setParam (dragId[1].toRawUTF8(), (float) juce::jlimit (-18.0, 18.0, dbOf (e.position.y)));
    }
    else setParam (dragId[0].toRawUTF8(), (float) f);
    repaint();
}

void BsEqDisplay::mouseUp (const juce::MouseEvent&)
{
    for (auto& id : dragId)
        if (id.isNotEmpty()) if (auto* prm = proc.apvts.getParameter (id)) prm->endChangeGesture();
    dragId[0] = dragId[1] = {};
    drag = -1;
    repaint();
}

void BsEqDisplay::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int h = out ? -1 : hit (e.position);
    if (h < 0 || h >= 4) return;
    static const char* gn[4] = { "b1g", "b2g", "b3g", "b4g" };
    if (auto* prm = proc.apvts.getParameter (gn[h]))
    {
        prm->beginChangeGesture();
        prm->setValueNotifyingHost (prm->convertTo0to1 (0.0f));
        prm->endChangeGesture();
    }
    repaint();
}

void BsEqDisplay::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const int h = out ? -1 : hit (e.position);
    if (h < 0 || h >= 4) return;
    static const char* q[4] = { "b1q", "b2q", "b3q", "b4q" };
    const auto p = proc.currentParams();
    const float cur[4] = { p.b1q, p.b2q, p.b3q, p.b4q };
    setParam (q[h], juce::jlimit (0.3f, 8.0f, cur[h] * std::pow (2.0f, w.deltaY * 1.5f)));
    repaint();
}

//==============================================================================
void BsMeters::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    machineart::drawPlate (g, b);
    auto area = b.reduced (14.0f, 14.0f);
    const float lufsH = 64.0f;
    auto bars = area.withTrimmedBottom (lufsH + 8.0f);
    const float w = (bars.getWidth() - 3 * 8.0f) / 4.0f;
    auto bar = [&] (int i, float frac, juce::Colour c, int mode, const char* label, juce::String val)
    {
        //  the stand-in has no audio: every meter says so, honestly
        if (noSignal) { frac = 0.0f; val = "-"; }
        //  mode: 0 up from the floor, 1 down from the top, 2 both ways from the middle
        auto r = juce::Rectangle<float> (bars.getX() + i * (w + 8.0f), bars.getY(), w, bars.getHeight());
        auto well = r.withTrimmedBottom (34.0f);
        g.setColour (kBack);
        g.fillRoundedRectangle (well, 3.0f);
        g.setColour (c);
        if (mode == 2)
        {
            const float mid = well.getCentreY(), hh = juce::jlimit (-1.0f, 1.0f, frac) * well.getHeight() * 0.5f;
            g.setColour (kFaint);
            g.fillRect (well.getX(), mid - 0.5f, well.getWidth(), 1.0f);
            g.setColour (c);
            if (hh > 0) g.fillRect (well.getX() + 2, mid - hh, well.getWidth() - 4, hh);
            else        g.fillRect (well.getX() + 2, mid, well.getWidth() - 4, -hh);
        }
        else
        {
            const float hgt = juce::jlimit (0.0f, 1.0f, frac) * well.getHeight();
            if (mode == 1) g.fillRoundedRectangle (well.withHeight (hgt), 3.0f);
            else           g.fillRoundedRectangle (well.withTop (well.getBottom() - hgt), 3.0f);
        }
        g.setColour (kDim);
        g.setFont (mono (11.0f));
        text (g, label, r.withTop (well.getBottom() + 3).withHeight (13).toNearestInt(), juce::Justification::centred);
        g.setColour (kInk);
        text (g, val, r.withTop (well.getBottom() + 17).withHeight (13).toNearestInt(), juce::Justification::centred);
    };
    auto pk = [] (float lin) { return 20.0f * std::log10 (juce::jmax (1.0e-5f, lin)); };
    const float inDb = pk (in), outDb = pk (out);
    bar (0, (inDb + 60.0f) / 66.0f, kIo, 0, "IN", in > 1.0e-4f ? juce::String (juce::roundToInt (inDb)) : juce::String ("-"));
    bar (1, -gr / 24.0f, compOn ? kComp : kComp.withAlpha (0.3f), 1, "GR",
         ! compOn ? juce::String ("off") : (gr < -0.05f ? juce::String (gr, 1) : juce::String ("0")));
    if (dsMode)     //  a bus with a de-esser has no shaper: its cut takes the bar
        bar (2, -ds / 18.0f, dsOn ? kDs : kDs.withAlpha (0.3f), 1, "DS",
             ! dsOn ? juce::String ("off") : (ds < -0.05f ? juce::String (ds, 1) : juce::String ("0")));
    else
        bar (2, trans / 12.0f, transOn ? kTrans : kTrans.withAlpha (0.3f), 2, "TRANS",
             ! transOn ? juce::String ("off") : (std::abs (trans) >= 0.05f ? (trans > 0 ? "+" : "") + juce::String (trans, 1) : juce::String ("0")));
    bar (3, (outDb + 60.0f) / 66.0f, out > 1.0f ? kWarn : kHot, 0, "OUT",
         out > 1.0e-4f ? juce::String (juce::roundToInt (outDb)) : juce::String ("-"));

    //  the output's loudness
    auto lr = area.withTop (area.getBottom() - lufsH);
    g.setColour (kBack);
    g.fillRoundedRectangle (lr, 4.0f);
    g.setColour (kDim);
    g.setFont (mono (10.5f));
    text (g, "OUT LOUDNESS  LUFS", lr.withHeight (18.0f).reduced (8.0f, 0.0f).translated (0.0f, 3.0f).toNearestInt(), juce::Justification::centredLeft);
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
    cell (0, "M", noSignal ? -70.0f : lufsM);
    cell (1, "S", noSignal ? -70.0f : lufsS);
}

//==============================================================================
void BsPadlock::paintButton (juce::Graphics& g, bool over, bool down)
{
    auto b = getLocalBounds().toFloat();
    const bool locked = getToggleState();
    if (over || down)
    {
        g.setColour (kInk.withAlpha (down ? 0.16f : 0.08f));
        g.fillRoundedRectangle (b, 3.0f);
    }
    const float ih = juce::jmin (b.getHeight() - 2.0f, 20.0f);
    auto icon = caption.isEmpty() ? b : b.removeFromLeft (ih * 0.8f + 8.0f);
    mixalot::drawPadlock (g, icon.reduced (1.0f), locked, kHot, kDim.withAlpha (isEnabled() ? 0.9f : 0.4f));
    if (caption.isNotEmpty())
    {
        g.setColour (locked ? kHot : kInk.withAlpha (0.8f));
        g.setFont (mono (11.5f));
        ::text (g, caption, b.toNearestInt(), juce::Justification::centredLeft);     // (juce::Button has its own 'text')
    }
}

void BsLamp::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    const auto lamp = juce::Rectangle<float> (8.0f, 8.0f).withCentre ({ b.getX() + 5.0f, b.getCentreY() });
    if (lit)
    {
        g.setColour (litColour.withAlpha (0.35f));
        g.fillEllipse (lamp.expanded (3.0f));
    }
    g.setColour (lit ? litColour : kFaint.brighter (0.3f));
    g.fillEllipse (lamp);
    g.setColour (lit ? litColour : kDim.withAlpha (0.7f));
    g.setFont (mono (10.0f));
    text (g, label, b.withTrimmedLeft (14.0f).toNearestInt(), juce::Justification::centredLeft);
}

const char* BusStripEditor::lockTitle (int i)
{
    static const char* t[kNumLocks] = { "IN", "EQ", "COMPRESSOR", "TRANSIENT", "SATURATION", "DE-ESSER", "OUT" };
    return t[juce::jlimit (0, kNumLocks - 1, i)];
}

uint32_t BusStripEditor::lockBit (int i)
{
    static const uint32_t b[kNumLocks] = { mixlink::L_INPUT, mixlink::L_EQ, mixlink::L_COMP, mixlink::L_TRANS,
                                           mixlink::L_SAT, mixlink::L_DS, mixlink::L_OUT };
    return b[juce::jlimit (0, kNumLocks - 1, i)];
}

juce::String BusStripEditor::cleanText (int level, float trimDb)
{
    juce::String t = "EXPORT CLEAN: every block out but INPUT and OUT; ";
    if (level == BusStripProcessor::CL_MATCHED)
        t << "level kept (" << (trimDb > 0.05f ? "+" : "") << juce::String (trimDb, 1) << " dB)";
    else if (level == BusStripProcessor::CL_EARLIER)
        t << "level from earlier settings - LISTEN again to re-measure";
    else
        t << "level not matched - run LISTEN first";
    return t;
}

void BusStripEditor::syncLocks()
{
    const uint32_t l = proc.locks();
    for (int i = 0; i < kNumLocks; ++i)
    {
        lockBtn[i].setToggleState ((l & lockBit (i)) != 0, juce::dontSendNotification);
        lockBtn[i].setVisible (blockShown (lockTitle (i)));
    }
    lockAll.setToggleState ((l & mixlink::kAllLocks) == mixlink::kAllLocks, juce::dontSendNotification);
    if (l != shownLocks) { shownLocks = l; repaint(); }
}

//==============================================================================
BusStripEditor::BusStripEditor (BusStripProcessor& p)
    : AudioProcessorEditor (&p), proc (p), eq (p)
{
    setLookAndFeel (&look);
    setSize (kW, kH);

    //  ---- the BUS row and QUALITY ------------------------------------------------
    for (int b = 0; b < bs::kNumBuses; ++b)
    {
        auto& btn = busBtn[b];
        const auto& bd = bs::bus (b);
        btn.setButtonText (bd.name);
        btn.setColour (juce::TextButton::buttonOnColourId, kHot);
        btn.setTooltip (bd.ready
            ? juce::String ("The ") + bd.name + " bus: its band names and ranges, its blocks and its presets. Picking another bus loads that bus's STANDARD."
            : juce::String (bd.name) + " - not built yet. It arrives in a later version of the Mixalot Suite.");
        btn.setEnabled (bd.ready);
        btn.onClick = [this, b] { if (proc.selectBus (b)) syncBus(); };
        addAndMakeVisible (btn);
    }
    ctl["bus"] = &busBtn[0];

    for (auto* q : { &qNormal, &qHigh })
    {
        q->setColour (juce::TextButton::buttonOnColourId, kSat);
        q->setTooltip ("QUALITY of the SATURATION: NORMAL runs it at 8x oversampling, HIGH at 16x - a little cleaner at heavy"
                       " drive, for twice the saturation's CPU. It only matters while SATURATION is on.");
        addAndMakeVisible (*q);
    }
    qNormal.onClick = [this] { setChoice ("quality", 0); };
    qHigh.onClick   = [this] { setChoice ("quality", 1); };
    ctl["quality"] = &qNormal;

    //  ---- presets, LISTEN -------------------------------------------------------------
    presetBox.setTooltip ("This bus's presets: the factory ones, then your own. A preset is a sound, not a level: the INPUT that"
                          " LISTEN found stays, and after a LISTEN the compressor finds its threshold again for the new preset.");
    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id <= 0) return;
        if (id < 1000) proc.loadFactoryPreset (id - 1);
        else
        {
            const auto files = proc.userPresets();
            if (id - 1001 < files.size() && ! proc.loadUserPreset (files[id - 1001]))
                setStatus ("That preset belongs to another bus", kWarn);
        }
        shownPreset.clear();
    };
    addAndMakeVisible (presetBox);
    for (auto* b : { &prevBtn, &nextBtn, &savePresetBtn })
    {
        b->setColour (juce::TextButton::buttonOnColourId, kHot);
        addAndMakeVisible (*b);
    }
    prevBtn.setTooltip ("The previous preset for this bus.");
    nextBtn.setTooltip ("The next preset for this bus.");
    prevBtn.onClick = [this] { stepPreset (-1); };
    nextBtn.onClick = [this] { stepPreset (1); };
    savePresetBtn.setTooltip ("Save these settings as a preset of your own, in Documents\\Brokild patches\\" MX_BUS_FOLDER "\\<bus>.");
    savePresetBtn.onClick = [this] { savePreset(); };

    listenBtn.setColour (juce::TextButton::buttonOnColourId, kHot);
    listenBtn.onClick = [this]
    {
        if (proc.isProxy()) { if (onBack) onBack(); return; }           // the stand-in: this button is BACK TO THE MIX
        if (proc.analysing() || proc.listeningForMaster()) return;     // the master's LISTEN ALL ends itself
        if (proc.listening()) proc.stopListen();
        else proc.startListen();
        updateListen();
    };
    addAndMakeVisible (listenBtn);
    keepBtn.setClickingTogglesState (true);
    keepBtn.setColour (juce::TextButton::buttonOnColourId, kBand[0]);
    keepBtn.setTooltip ("KEEP BUS LEVEL: when LISTEN moves the INPUT, OUT gives the same amount back, so the bus's place in the"
                        " mix does not move. Off: every bus comes out at the level LISTEN aims at.");
    keepBtn.onClick = [this] { proc.setKeepLevel (keepBtn.getToggleState()); };
    keepBtn.setToggleState (proc.keepLevel(), juce::dontSendNotification);
    addAndMakeVisible (keepBtn);

    //  ---- the padlocks and the MIX MASTER lamp ----------------------------------------
    const juce::String lockTip = "LOCK: LISTEN - this bus's own and the master's LISTEN ALL - leaves this part exactly as it is.";
    for (int i = 0; i < kNumLocks; ++i)
    {
        auto& lk = lockBtn[i];
        const juce::String t (lockTitle (i));
        juce::String tipText = lockTip;
        if (t == "IN")         tipText << " The compressor is then set at the level the bus really has.";
        if (t == "COMPRESSOR") tipText << " It does not lock INPUT: INPUT still brings the bus to its working level, so the compressor keeps working as you set it.";
        if (t == "OUT")        tipText << " The master's balance will not move it either.";
        tipText << " A locked part still works and can be turned by hand.";
        lk.setTooltip (tipText);
        const uint32_t bit = lockBit (i);
        lk.onClick = [this, bit] { proc.setLocked (bit, ! proc.locked (bit)); syncLocks(); };
        addAndMakeVisible (lk);
    }
    lockAll.caption = "LOCK ALL";
    lockAll.setTooltip ("LOCK ALL: lock (or, when all are locked, unlock) every part LISTEN can touch - INPUT, EQ, the compressor,"
                        " the bus's own blocks and OUT. LISTEN, this bus's own and the master's LISTEN ALL, then leaves the bus"
                        " exactly as it is. Every part still works and can be turned by hand.");
    lockAll.onClick = [this]
    {
        const bool all = (proc.locks() & mixlink::kAllLocks) == mixlink::kAllLocks;
        proc.setLocks (all ? 0u : mixlink::kAllLocks);
        syncLocks();
    };
    addAndMakeVisible (lockAll);
    mmLamp.label = "MASTER";
    mmLamp.setTooltip ("Lit when " MX_MASTER_NAME " is in the session. Its LISTEN ALL sets this bus up together with all the others"
                       " (locks respected), and its balance moves this bus's OUT unless OUT is locked.");
    addAndMakeVisible (mmLamp);
    cleanLamp.label = "CLEAN";
    cleanLamp.litColour = kClean;
    cleanLamp.setTooltip ("EXPORT CLEAN: lit when the master has it on. Then every block of this bus steps out but INPUT and OUT,"
                          " and OUT keeps the bus's loudness - for exporting the tracks to an engineer. The master switches it.");
    addAndMakeVisible (cleanLamp);

    //  THE MIX MASTER'S STAND-IN: no audio and no link here, so no LISTEN, no KEEP
    //  BUS LEVEL, no lamp; the meters and the spectrum say there is no signal. The
    //  LISTEN button becomes BACK TO THE MIX once the master sets onBack.
    if (proc.isProxy())
    {
        keepBtn.setVisible (false);
        mmLamp.setVisible (false);
        cleanLamp.setVisible (false);
        listenBtn.setVisible (false);
        listenBtn.setTooltip ("BACK TO THE MIX: return to the master's bus list. Every change made here is already on the bus.");
        meters.noSignal = true;
        eq.note = "no sound here - this is the master's copy of the bus; the curve is the bus's EQ";
    }

    aimLabel.setFont (mono (12.5f));
    aimLabel.setColour (juce::Label::textColourId, kDim);
    aimLabel.setJustificationType (juce::Justification::centredRight);
    aimLabel.setTooltip ("What LISTEN aims at: the bus's loudness, how hard the compressor works on the hits (TARGET GR) and,"
                         " on the VOCAL bus, how far the de-esser turns a typical s down (its TARGET).");
    addAndMakeVisible (aimLabel);

    //  ---- the display and the meters ------------------------------------------------
    addAndMakeVisible (eq);
    eq.setTooltip ("The EQ: the curve the bus runs, the sound before it (grey) and after (lit). Drag a numbered node to move"
                   " a band (it stays in its own range), use the wheel over it for its width, double-click it to flatten it.");
    addAndMakeVisible (meters);
    meters.setTooltip ("IN and OUT peaks (dBFS), the compressor's gain reduction (GR), the transient shaper's gain now (TRANS),"
                       " and the output's loudness: momentary (M, 0.4 s) and short-term (S, 3 s).");
    statusLabel.setFont (mono (12.5f));
    statusLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (statusLabel);

    //  ---- the knobs -------------------------------------------------------------------
    addKnob ("in", "TRIM", kIo, true);
    addKnob ("hpf", "HPF", kFilt);
    addKnob ("lpf", "LPF", kFilt);
    const char* bandIds[4][3] = { { "b1f", "b1g", "b1q" }, { "b2f", "b2g", "b2q" }, { "b3f", "b3g", "b3q" }, { "b4f", "b4g", "b4q" } };
    for (int b = 0; b < 4; ++b)
    {
        addKnob (bandIds[b][0], "FREQ", kBand[b]);
        addKnob (bandIds[b][1], "GAIN", kBand[b], true);
        addKnob (bandIds[b][2], "Q", kBand[b]);
    }
    addKnob ("cthr", "THRESH", kComp);
    addKnob ("crat", "RATIO", kComp);
    addKnob ("catk", "ATTACK", kComp);
    addKnob ("crel", "RELEASE", kComp);
    addKnob ("cknee", "KNEE", kComp);
    addKnob ("cmake", "MAKEUP", kComp, true);
    addKnob ("cmix", "MIX", kComp);
    addKnob ("csc", "KEY HPF", kComp);
    addKnob ("cgr", "TARGET GR", kHot);
    addKnob ("tatk", "ATTACK", kTrans, true);
    addKnob ("tsus", "SUSTAIN", kTrans, true);
    addKnob ("sdrive", "DRIVE", kSat);
    addKnob ("schar", "CHARACTER", kSat);
    addKnob ("dsf", "FREQ", kDs);
    addKnob ("dsthr", "THRESH", kDs);
    addKnob ("dsrng", "RANGE", kDs);
    addKnob ("dsgr", "TARGET", kHot);
    addKnob ("out", "TRIM", kIo, true);
    addKnob ("eqamt", "AMOUNT", kHot, false, true);

    tip ("in",    "INPUT trim, before everything. LISTEN sets it so the bus arrives at the level the presets are written for.");
    tip ("hpf",   "HIGH-PASS: everything below is removed - rumble, and lows that belong to another part. Its slope is beside the name.");
    tip ("lpf",   "LOW-PASS: everything above is removed - harsh top, hiss, fizz. Its slope is beside the name.");
    tip ("cthr",  "Compressor THRESHOLD: above this the bus is turned down. LISTEN sets it so the hits get TARGET GR.");
    tip ("crat",  "Compressor RATIO: 2-4:1 glues a drum bus; 8:1 and up crushes it (try it with MIX for parallel smash).");
    tip ("catk",  "Compressor ATTACK: SLOW (20-30 ms) lets the hits through for punch; FAST flattens them.");
    tip ("crel",  "Compressor RELEASE: how fast it lets go. With AUTO REL it lengthens while the bus keeps it working.");
    tip ("cknee", "Compressor KNEE: a soft knee eases into compression around the threshold.");
    tip ("cmake", "Compressor MAKEUP: gain after compression, on the compressed path. LISTEN sets it so the bus keeps its loudness.");
    tip ("cmix",  "Compressor MIX: parallel ('New York') compression - blend the squashed bus under the dry one.");
    tip ("csc",   "Compressor KEY HPF: the compressor ignores the lows below this, so a kick or a low note does not pump the whole bus. Fully left = OFF (the BASS bus's own setting: there the lows are what it should hear).");
    tip ("cgr",   "TARGET GR: what LISTEN aims for - how many dB the compressor turns the hits down. LISTEN sets THRESHOLD and MAKEUP to get it.");
    tip ("tatk",  "Transient ATTACK: more (+) or less (-) of the start of every hit. On steady sound it does nothing.");
    tip ("tsus",  "Transient SUSTAIN: more (+) or less (-) of what rings after the hit - room and tails.");
    tip ("sdrive","Saturation DRIVE: how hard the bus hits the saturator. The level is matched, so you hear the colour, not loudness.");
    tip ("schar", "Saturation CHARACTER: 0 % is odd harmonics (tape-like, firm), 100 % adds even harmonics (valve-like, warm).");
    tip ("out",   "OUTPUT trim, after everything. With KEEP BUS LEVEL, LISTEN gives back here what it moved at INPUT.");
    tip ("eqamt", "AMOUNT: every band's boost or cut times this. 100 % = as set, 0 % = flat, up to 150 %. Frequencies, Q and the filters stay.");
    tip ("dsf",   "De-esser FREQ: the esses above this are turned down; LISTEN puts it under this voice's esses.");
    tip ("dsthr", "De-esser THRESH: how much of the sound must be sibilance before it acts - it compares the band above FREQ with the whole"
                  " voice, so it works the same on a whisper and a shout.");
    tip ("dsrng", "De-esser RANGE: the most it turns the esses down: the full depth of a high shelf.");
    tip ("dsgr",  "TARGET: what LISTEN aims for on a typical s - how many dB the de-esser turns it down. LISTEN sets FREQ and THRESH to get it.");

    addToggle (eqBtn, "eq", kHot, "EQ in or out, to compare. The filters stay.");
    addToggle (dsBtn, "ds", kDs, "The DE-ESSER on or off: a dynamic high shelf that only ever cuts, turning the esses down when they"
                                 " stick out. No latency; it sits after the compressor.");
    addToggle (compBtn, "comp", kComp, "The compressor on or off.");
    addToggle (autoBtn, "cauto", kComp, "AUTO RELEASE: the release follows the bus - fast after single hits, slower under a fill.");
    addToggle (transBtn, "trans", kTrans, "The transient shaper on or off.");
    addToggle (satBtn, "sat", kSat, "The saturation on or off.");

    for (auto* b : { &hpSlope, &lpSlope, &b1Type, &b4Type })
    {
        b->setColour (juce::TextButton::buttonOnColourId, kFilt);
        addAndMakeVisible (*b);
    }
    hpSlope.setTooltip ("High-pass slope: OFF, 12 or 24 dB per octave. Click to step.");
    lpSlope.setTooltip ("Low-pass slope: OFF, 12 or 24 dB per octave. Click to step.");
    b1Type.setTooltip ("Band 1 as a SHELF (everything below) or a BELL (around the frequency).");
    b4Type.setTooltip ("Band 4 as a SHELF (everything above) or a BELL (around the frequency).");
    hpSlope.onClick = [this] { cycleSlope ("hpfs"); };
    lpSlope.onClick = [this] { cycleSlope ("lpfs"); };
    b1Type.onClick = [this] { toggleType ("b1t"); };
    b4Type.onClick = [this] { toggleType ("b4t"); };
    ctl["hpfs"] = &hpSlope; ctl["lpfs"] = &lpSlope; ctl["b1t"] = &b1Type; ctl["b4t"] = &b4Type;

    for (int i = 0; i < bs::kNumParams; ++i) proc.apvts.addParameterListener (bs::specs()[i].id, this);

    syncBus();
    refreshPresetBox();
    updateSwitches();
    updateListen();
    resized();
    startTimerHz (30);
}

BusStripEditor::~BusStripEditor()
{
    stopTimer();
    for (int i = 0; i < bs::kNumParams; ++i) proc.apvts.removeParameterListener (bs::specs()[i].id, this);
    for (auto& k : knobs) { k->attach.reset(); k->rangeAttach.reset(); }
    btnAttach.clear();
    setLookAndFeel (nullptr);
}

juce::Component* BusStripEditor::controlFor (const juce::String& id) const
{
    const auto it = ctl.find (id);
    return it == ctl.end() ? nullptr : it->second;
}

juce::Rectangle<int> BusStripEditor::sectionRect (const juce::String& title) const
{
    for (const auto& s : sections) if (s.title == title) return s.r;
    return {};
}

void BusStripEditor::tip (const char* id, const juce::String& t)
{
    if (auto* k = knobFor (id)) { k->slider.setTooltip (t); k->label.setTooltip (t); }
}

BusStripEditor::Knob& BusStripEditor::addKnob (const char* id, const char* label, juce::Colour c, bool bipolar, bool slim)
{
    auto k = std::make_unique<Knob>();
    k->id = id;
    //  slim: a horizontal control with its value at the right (a header row has no room for a knob)
    k->slider.setSliderStyle (slim ? juce::Slider::LinearHorizontal : juce::Slider::RotaryHorizontalVerticalDrag);
    if (slim) k->slider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 54, 18);
    else      k->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 66, 16);
    k->slider.setColour (juce::Slider::rotarySliderFillColourId, c);
    k->slider.getProperties().set ("bipolar", bipolar);
    k->slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    k->label.setText (label, juce::dontSendNotification);
    k->label.setFont (mono (11.5f));
    k->label.setJustificationType (juce::Justification::centred);
    k->label.setColour (juce::Label::textColourId, c.interpolatedWith (kInk, 0.35f));
    k->label.setInterceptsMouseClicks (false, false);

    const juce::String sid (id);
    const int si = bs::indexOf (id);
    if (sid.length() == 3 && sid[0] == 'b' && sid[2] == 'f')
    {
        //  a band frequency: its knob covers only this bus's range for it
        //  (syncBus sets it), so it is bound by hand rather than by the host
        //  parameter's full 20 Hz - 20 kHz. Stored values are always real Hz.
        auto* kp = k.get();
        k->slider.textFromValueFunction = [si] (double v) { return BusStripProcessor::valueText (si, (float) v); };
        k->slider.onValueChange = [kp] { if (kp->rangeAttach) kp->rangeAttach->setValueAsPartOfGesture ((float) kp->slider.getValue()); };
        k->slider.onDragStart = [kp] { if (kp->rangeAttach) kp->rangeAttach->beginGesture(); };
        k->slider.onDragEnd = [kp] { if (kp->rangeAttach) kp->rangeAttach->endGesture(); };
        k->slider.setNormalisableRange (juce::NormalisableRange<double> (20.0, 20000.0,
            [] (double s, double e, double n) { return s * std::pow (e / s, n); },
            [] (double s, double e, double v) { return std::log (v / s) / std::log (e / s); }));
        k->slider.setDoubleClickReturnValue (false, 0.0);
        k->rangeAttach = std::make_unique<juce::ParameterAttachment> (*proc.apvts.getParameter (sid),
            [kp] (float val) { kp->slider.setValue (val, juce::dontSendNotification); }, nullptr);
        k->rangeAttach->sendInitialUpdate();
    }
    else
    {
        k->attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, sid, k->slider);
        if (si >= 0) k->slider.setDoubleClickReturnValue (true, bs::specs()[si].def);
    }
    addAndMakeVisible (k->slider);
    addAndMakeVisible (k->label);
    ctl[sid] = &k->slider;
    knobs.push_back (std::move (k));
    return *knobs.back();
}

BusStripEditor::Knob* BusStripEditor::knobFor (const juce::String& id) const
{
    for (auto& k : knobs) if (k->id == id) return k.get();
    return nullptr;
}

juce::TextButton& BusStripEditor::addToggle (juce::TextButton& b, const char* id, juce::Colour c, const juce::String& t)
{
    b.setClickingTogglesState (true);
    b.setColour (juce::TextButton::buttonOnColourId, c);
    b.setTooltip (t);
    addAndMakeVisible (b);
    btnAttach.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, id, b));
    ctl[id] = &b;
    return b;
}

//==============================================================================
void BusStripEditor::syncBus()
{
    const int b = proc.currentBus();
    const auto& bd = bs::bus (b);
    for (int i = 0; i < bs::kNumBuses; ++i) busBtn[i].setToggleState (i == b, juce::dontSendNotification);
    static const char* ids[4] = { "b1f", "b2f", "b3f", "b4f" }, *gids[4] = { "b1g", "b2g", "b3g", "b4g" }, *qids[4] = { "b1q", "b2q", "b3q", "b4q" };
    for (int i = 0; i < 4; ++i)
    {
        if (auto* k = knobFor (ids[i]))
        {
            const double lo = bd.band[i].lo, hi = bd.band[i].hi;
            k->slider.setNormalisableRange (juce::NormalisableRange<double> (lo, hi,
                [] (double a, double e, double n) { return a * std::pow (e / a, n); },
                [] (double a, double e, double v) { return std::log (v / a) / std::log (e / a); }));
            if (k->rangeAttach) k->rangeAttach->sendInitialUpdate();
            const juce::String t = bandTip (bd.band[i].label, b) + "  (" + hzText (lo) + " - " + hzText (hi) + " on the " + bd.name + " bus)";
            k->slider.setTooltip (t);
            k->label.setTooltip (t);
        }
        if (auto* k = knobFor (gids[i])) { k->slider.setTooltip (bandTip (bd.band[i].label, b) + "  GAIN: boost or cut, +/-18 dB."); k->label.setTooltip (k->slider.getTooltip()); }
        if (auto* k = knobFor (qids[i])) { k->slider.setTooltip ("Q: the band's width. Higher is narrower - narrow to cut a ring, wide to shape."); k->label.setTooltip (k->slider.getTooltip()); }
    }
    listenBtn.setTooltip ("LISTEN: play the busiest part of the song and press. It listens up to "
                          + juce::String ((int) BusStripProcessor::kListenMaxS) + " s (press again to stop sooner, at least "
                          + juce::String (BusStripProcessor::kListenMinS, 1) + " s), then sets INPUT so the bus sits at "
                          + juce::String (juce::roundToInt (bd.listenLufs)) + " LUFS, and THRESHOLD and MAKEUP so the compressor"
                          " does TARGET GR on the hits. Nothing else moves.");

    //  the blocks this bus has; on BASS the saturation works above a split
    const juce::String notHere = juce::String (" - not on the ") + bd.name + " bus.";
    const juce::String bassSplit = b == bs::B_BASS
        ? " On the BASS bus it acts above 200 Hz only (a Linkwitz-Riley split): the low end stays clean." : "";
    satBtn.setTooltip (bd.hasSaturation ? "The saturation on or off." + bassSplit : "SATURATION" + notHere);
    tip ("sdrive", bd.hasSaturation ? "Saturation DRIVE: how hard the bus hits the saturator. The level is matched, so you hear the colour, not loudness." + bassSplit
                                    : "Saturation DRIVE" + notHere);
    tip ("schar", bd.hasSaturation ? "Saturation CHARACTER: 0 % is odd harmonics (tape-like, firm), 100 % adds even harmonics (valve-like, warm)." + bassSplit
                                   : "Saturation CHARACTER" + notHere);
    transBtn.setTooltip (bd.hasTransient ? juce::String ("The transient shaper on or off.") : "TRANSIENT" + notHere);
    tip ("tatk", bd.hasTransient ? juce::String ("Transient ATTACK: more (+) or less (-) of the start of every hit. On steady sound it does nothing.")
                                 : "Transient ATTACK" + notHere);
    tip ("tsus", bd.hasTransient ? juce::String ("Transient SUSTAIN: more (+) or less (-) of what rings after the hit - room and tails.")
                                 : "Transient SUSTAIN" + notHere);

    //  a bus change loads that bus's STANDARD: the last LISTEN report no longer
    //  describes what is on the panel
    if (shownBus >= 0 && b != shownBus) reportBus = -2;
    shownBus = b;
    refreshPresetBox();
    updateSwitches();
    eq.repaint();
    repaint();
}

void BusStripEditor::refreshPresetBox()
{
    const int b = proc.currentBus();
    presetBox.clear (juce::dontSendNotification);
    presetBox.addSectionHeading (juce::String ("FACTORY - ") + bs::bus (b).name);
    for (int i = 0; i < bs::numPresets (b); ++i) presetBox.addItem (bs::preset (b, i).name, i + 1);
    const auto files = proc.userPresets();
    if (! files.isEmpty())
    {
        presetBox.addSeparator();
        presetBox.addSectionHeading ("YOURS");
        for (int i = 0; i < files.size(); ++i) presetBox.addItem (files[i].getFileNameWithoutExtension(), 1001 + i);
    }
    presetBox.setText (proc.currentName(), juce::dontSendNotification);
    shownPreset = proc.currentName();
}

void BusStripEditor::stepPreset (int delta)
{
    const int b = proc.currentBus();
    const int nf = bs::numPresets (b);
    const auto files = proc.userPresets();
    const int total = nf + files.size();
    if (total <= 0) return;
    int cur = -1;
    for (int i = 0; i < nf; ++i) if (proc.currentName() == bs::preset (b, i).name) cur = i;
    for (int i = 0; i < files.size(); ++i) if (proc.currentName() == files[i].getFileNameWithoutExtension()) cur = nf + i;
    const int next = ((cur < 0 ? (delta > 0 ? -1 : 0) : cur) + delta + total) % total;
    if (next < nf) proc.loadFactoryPreset (next);
    else if (! proc.loadUserPreset (files[next - nf])) setStatus ("That preset belongs to another bus", kWarn);
    refreshPresetBox();
}

void BusStripEditor::savePreset()
{
    const auto dir = proc.presetFolder();
    const juce::String busName (bs::bus (proc.currentBus()).name);
    chooser = std::make_unique<juce::FileChooser> ("Save a " + busName + " bus preset",
                                                   dir.getChildFile ("My " + busName.toLowerCase() + ".json"), "*.json");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
        [this] (const juce::FileChooser& fc)
        {
            auto f = fc.getResult();
            if (f == juce::File()) return;
            if (! f.hasFileExtension ("json")) f = f.withFileExtension ("json");
            if (proc.saveUserPreset (f, f.getFileNameWithoutExtension()))
                setStatus ("Saved preset " + f.getFileNameWithoutExtension(), kHot);
            else
                setStatus ("Could not write " + f.getFullPathName(), kWarn);
            refreshPresetBox();
        });
}

void BusStripEditor::setStatus (const juce::String& s, juce::Colour c)
{
    tempStatus = s;
    tempColour = c;
    statusUntil = juce::Time::getMillisecondCounter() + 9000;
    updateListen();
}

void BusStripEditor::setChoice (const char* id, int v)
{
    if (auto* prm = proc.apvts.getParameter (id))
    {
        prm->beginChangeGesture();
        prm->setValueNotifyingHost (prm->convertTo0to1 ((float) v));
        prm->endChangeGesture();
    }
    updateSwitches();
}

void BusStripEditor::cycleSlope (const char* id)
{
    if (auto* prm = proc.apvts.getParameter (id))
        setChoice (id, (juce::roundToInt (prm->convertFrom0to1 (prm->getValue())) + 1) % 3);
}

void BusStripEditor::toggleType (const char* id)
{
    if (auto* prm = proc.apvts.getParameter (id))
        setChoice (id, 1 - juce::roundToInt (prm->convertFrom0to1 (prm->getValue())));
}

bool BusStripEditor::blockOn (const juce::String& title) const
{
    //  EXPORT CLEAN: every block steps out but INPUT and OUT
    if (proc.exportClean() && title != "IN" && title != "OUT") return false;
    const auto p = proc.currentParams();
    if (title == "EQ")         return p.eq > 0.5f;
    if (title == "FILTERS")    return p.hpfs > 0.5f || p.lpfs > 0.5f;
    if (title == "COMPRESSOR") return p.comp > 0.5f;
    if (title == "TRANSIENT")  return p.trans > 0.5f && blockAvailable (title);
    if (title == "SATURATION") return p.sat > 0.5f && blockAvailable (title);
    if (title == "DE-ESSER")   return p.ds > 0.5f && blockAvailable (title);
    return true;
}

bool BusStripEditor::blockAvailable (const juce::String& title) const
{
    //  the engine ignores a block's switch on a bus that does not have it
    const auto& bd = bs::bus (proc.currentBus());
    if (title == "TRANSIENT")  return bd.hasTransient;
    if (title == "SATURATION") return bd.hasSaturation;
    if (title == "DE-ESSER")   return bd.hasDeesser;
    return true;
}

bool BusStripEditor::blockShown (const juce::String& title) const
{
    //  a bus with a de-esser (VOCAL) has neither shaper nor saturation: the
    //  DE-ESSER takes their place on the panel; on every other bus it is not there
    const bool ds = bs::bus (proc.currentBus()).hasDeesser;
    if (title == "DE-ESSER") return ds;
    if (title == "TRANSIENT" || title == "SATURATION") return ! ds;
    return true;
}

void BusStripEditor::updateSwitches()
{
    const auto p = proc.currentParams();
    const auto& bd = bs::bus (proc.currentBus());
    static const char* sl[3] = { "OFF", "12 dB", "24 dB" };
    hpSlope.setButtonText (sl[juce::jlimit (0, 2, juce::roundToInt (p.hpfs))]);
    lpSlope.setButtonText (sl[juce::jlimit (0, 2, juce::roundToInt (p.lpfs))]);
    hpSlope.setToggleState (p.hpfs > 0.5f, juce::dontSendNotification);
    lpSlope.setToggleState (p.lpfs > 0.5f, juce::dontSendNotification);
    b1Type.setButtonText (p.b1t > 0.5f ? "BELL" : "SHELF");
    b4Type.setButtonText (p.b4t > 0.5f ? "BELL" : "SHELF");
    qNormal.setToggleState (p.quality < 0.5f, juce::dontSendNotification);
    qHigh.setToggleState (p.quality > 0.5f, juce::dontSendNotification);

    //  EXPORT CLEAN: everything but INPUT and OUT is out - dead, and dimmed, keeping its value
    const bool cl = proc.exportClean();
    auto enable = [this, cl] (const char* id, bool on)
    {
        if (auto* k = knobFor (id)) { k->slider.setEnabled (on && ! cl); k->label.setEnabled (on && ! cl); }
    };
    enable ("eqamt", true);
    eq.out = cl;
    enable ("hpf", p.hpfs > 0.5f);
    enable ("lpf", p.lpfs > 0.5f);
    for (const char* id : { "b1f", "b1g", "b1q", "b2f", "b2g", "b2q", "b3f", "b3g", "b3q", "b4f", "b4g", "b4q" }) enable (id, p.eq > 0.5f);
    b1Type.setEnabled (p.eq > 0.5f && ! cl);
    b4Type.setEnabled (p.eq > 0.5f && ! cl);
    for (auto* b : { &hpSlope, &lpSlope, &eqBtn, &compBtn, &qNormal, &qHigh }) b->setEnabled (! cl);
    for (const char* id : { "cthr", "crat", "catk", "crel", "cknee", "cmake", "cmix", "csc", "cgr" }) enable (id, p.comp > 0.5f);
    autoBtn.setEnabled (p.comp > 0.5f && ! cl);
    //  a block this bus does not have: its switch and knobs are dead, and the
    //  knob names give way to the caption saying so (painted in their row)
    const bool hasT = bd.hasTransient, hasS = bd.hasSaturation, hasD = bd.hasDeesser;
    const bool showTS = blockShown ("TRANSIENT"), showD = blockShown ("DE-ESSER");
    auto show = [this] (const char* id, bool vis, bool labelVis)
    {
        if (auto* k = knobFor (id)) { k->slider.setVisible (vis); k->label.setVisible (vis && labelVis); }
    };
    for (const char* id : { "tatk", "tsus" })    { enable (id, hasT && p.trans > 0.5f); show (id, showTS, hasT); }
    for (const char* id : { "sdrive", "schar" }) { enable (id, hasS && p.sat > 0.5f);   show (id, showTS, hasS); }
    transBtn.setEnabled (hasT && ! cl);
    satBtn.setEnabled (hasS && ! cl);
    transBtn.setVisible (showTS);
    satBtn.setVisible (showTS);
    for (const char* id : { "dsf", "dsthr", "dsrng", "dsgr" }) { enable (id, hasD && p.ds > 0.5f); show (id, showD, true); }
    dsBtn.setEnabled (hasD && ! cl);
    dsBtn.setVisible (showD);

    bool changed = false;
    for (auto& s : sections)
    {
        const bool on = blockOn (s.title), av = blockAvailable (s.title), sh = blockShown (s.title);
        if (on != s.on || av != s.avail || sh != s.shown) { s.on = on; s.avail = av; s.shown = sh; changed = true; }
    }
    meters.compOn = p.comp > 0.5f && ! cl;
    meters.transOn = hasT && p.trans > 0.5f && ! cl;
    meters.dsMode = hasD;
    meters.dsOn = hasD && p.ds > 0.5f && ! cl;

    juce::String aim = "LISTEN AIMS AT " + juce::String (juce::roundToInt (bd.listenLufs)) + " LUFS";
    if (p.comp > 0.5f) aim << ", GR " << juce::String (p.cgr, 1) << " dB";
    if (hasD && p.ds > 0.5f) aim << ", ESSES " << juce::String (p.dsgr, 1) << " dB";
    aimLabel.setText (aim, juce::dontSendNotification);
    syncLocks();                    // a padlock shows with its section
    if (changed) repaint();
}

void BusStripEditor::updateListen()
{
    juce::String t;
    juce::Colour c = kDim;
    if (proc.isProxy())
    {
        //  the banner: whose bus this is, and why there is no LISTEN here
        listenBtn.setVisible (onBack != nullptr);
        listenBtn.setToggleState (false, juce::dontSendNotification);
        listenBtn.setButtonText ("BACK TO THE MIX");
        t = "EDITING " + proc.proxyTarget + " FROM THE MASTER - no LISTEN here: press LISTEN on the bus itself, or LISTEN ALL";
        c = kHot;
    }
    else if (proc.analysing())
    {
        listenBtn.setToggleState (true, juce::dontSendNotification);
        listenBtn.setButtonText ("ANALYSING");
        t = "ANALYSING what it heard - the INPUT and the compressor are set in a moment";
        c = kHot;
    }
    else if (proc.listening())
    {
        listenBtn.setToggleState (true, juce::dontSendNotification);
        if (proc.listeningForMaster())
        {
            listenBtn.setButtonText ("LISTENING FOR THE MASTER " + juce::String (proc.listenSeconds(), 1) + " s");
            t = "LISTENING FOR THE MASTER - its LISTEN ALL: every bus hears the same passage. It stops when the master says.";
        }
        else
        {
            listenBtn.setButtonText ("LISTENING " + juce::String (proc.listenSeconds(), 1) + " s");
            t = "LISTENING - play the busiest part of the song. Press LISTEN again to stop (at least "
                + juce::String (BusStripProcessor::kListenMinS, 1) + " s); it stops itself at "
                + juce::String ((int) BusStripProcessor::kListenMaxS) + " s";
        }
        c = kHot;
    }
    else
    {
        listenBtn.setToggleState (false, juce::dontSendNotification);
        listenBtn.setButtonText ("LISTEN");
        const auto r = proc.lastListen();
        if (r.done && r.text() != reportSeen) { reportSeen = r.text(); reportBus = proc.currentBus(); }
        if (r.done && reportBus == proc.currentBus()) { t = r.text(); c = r.ok ? kHot : kWarn; }
        else t = "Play the busiest part of the song and press LISTEN: it sets the INPUT and the compressor for this bus.";
        if (proc.exportClean()) { t = cleanText ((int) proc.cleanLevel(), proc.cleanTrimDb()); c = kClean; }
    }
    if (statusUntil != 0) { t = tempStatus; c = tempColour; }
    if (statusLabel.getText() != t) statusLabel.setText (t, juce::dontSendNotification);
    statusLabel.setColour (juce::Label::textColourId, c);
}

//==============================================================================
void BusStripEditor::parameterChanged (const juce::String&, float) { paramsMoved = true; }

void BusStripEditor::timerCallback()
{
    auto& e = proc.getEngine();
    meters.in = juce::jmax (e.meterIn(), meters.in * 0.86f);
    meters.out = juce::jmax (e.meterOut(), meters.out * 0.86f);
    meters.gr = juce::jmin (e.meterGrDb(), meters.gr * 0.8f);
    meters.trans = e.meterTransDb();
    meters.ds = juce::jmin (e.meterDsDb(), meters.ds * 0.8f);
    meters.lufsM = e.meterLufsM();
    meters.lufsS = e.meterLufsS();
    meters.repaint();
    //  the stand-in was never prepared: it has no audio, and no rings to read
    if (! proc.isProxy()) eq.updateSpectra();
    else eq.repaint();
    if (! proc.isProxy() && mmLamp.lit != proc.masterPresent()) { mmLamp.lit = proc.masterPresent(); mmLamp.repaint(); }
    if (proc.locks() != shownLocks) syncLocks();
    //  EXPORT CLEAN comes from the master, not from a parameter: watch it here
    const int cs = proc.exportClean() ? 1 + (int) proc.cleanLevel() : 0;
    if (cs != shownClean)
    {
        shownClean = cs;
        cleanLamp.lit = cs > 0;
        cleanLamp.repaint();
        updateSwitches();
        eq.repaint();
        repaint();
    }

    if (proc.currentBus() != shownBus) syncBus();
    if (proc.currentName() != shownPreset) refreshPresetBox();
    if (paramsMoved.exchange (false))
    {
        updateSwitches();
        eq.repaint();
    }
    if (keepBtn.getToggleState() != proc.keepLevel()) keepBtn.setToggleState (proc.keepLevel(), juce::dontSendNotification);
    if (statusUntil != 0 && juce::Time::getMillisecondCounter() > statusUntil) statusUntil = 0;
    updateListen();
}

//==============================================================================
void BusStripEditor::paint (juce::Graphics& g)
{
    machineart::drawGround (g, getLocalBounds().toFloat(), "ground-beet.jpg", 0.75f, 0.55f);

    //  the header: the name, the build, the bus row
    {
        auto head = juce::Rectangle<float> (0, 0, (float) kW, 58.0f);
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillRect (head);
       #if MIXALOT_BRAND
        {
            //  MIXALOT: BUS - measured into the space up to the BUS row's label
            const juce::Rectangle<int> tb (18, 2, kTitleW, 38);
            const auto lay = mixalot::drawTitle (g, tb, MX_TITLE_PREFIX, MX_BUS_TITLE_WORD, kHot, kDim);
            gPainted.addIfNotAlreadyThere (MX_TITLE_PREFIX);
            gPainted.addIfNotAlreadyThere (MX_BUS_TITLE_WORD);
            if (lay.total() > (float) kTitleW) { ++gMisfits; gMisfitText.addIfNotAlreadyThere (MX_BUS_TITLE); }
        }
       #else
        g.setFont (stencil (32.0f));
        g.setColour (kHot);
        text (g, MX_BUS_TITLE, { 18, 2, 250, 38 }, juce::Justification::left);
       #endif
        g.setFont (mono (10.0f));
        g.setColour (kDim);
        text (g, juce::String (MX_BUS_SUBTITLE) + BS_BUILD_ID, { 18, 40, 146, 12 }, juce::Justification::left);
        g.setFont (mono (12.0f));
        text (g, "BUS", { busBtn[0].getX() - 40, 18, 34, 28 }, juce::Justification::right);
        text (g, "QUALITY", { qNormal.getX() - 72, 18, 66, 28 }, juce::Justification::right);
    }

    //  the bar
    g.setFont (mono (12.0f));
    g.setColour (kDim);
    text (g, "PRESET", { 18, 66, 58, 26 }, juce::Justification::left);

    //  the stand-in's banner, and EXPORT CLEAN's: a lit strip behind the status line
    if (proc.isProxy() || proc.exportClean())
    {
        const auto bc = proc.isProxy() ? kHot : kClean;
        const auto r = statusLabel.getBounds().toFloat().expanded (4.0f, 1.0f);
        g.setColour (bc.withAlpha (0.14f));
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (bc.withAlpha (0.55f));
        g.drawRoundedRectangle (r, 4.0f, 1.0f);
    }

    //  the sections; a block that is off is dimmed
    for (const auto& s : sections)
    {
        if (! s.shown) continue;
        machineart::drawPlate (g, s.r.toFloat());
        if (! s.on)
        {
            g.setColour (juce::Colours::black.withAlpha (0.42f));
            g.fillRoundedRectangle (s.r.toFloat(), 8.0f);
        }
        g.setColour (s.on ? s.colour : s.colour.withAlpha (0.45f));
        g.setFont (mono (12.5f));
        const int tw = s.title == "COMPRESSOR" || s.title == "SATURATION" ? 96 : (s.title == "TRANSIENT" || s.title == "FILTERS" || s.title == "DE-ESSER" ? 84 : 28);
        text (g, s.title, { s.r.getX() + 12, s.r.getY() + 6, tw, 16 }, juce::Justification::left);
        if (! s.avail)
        {
            //  in the knob-name row, which the caption takes over: this bus has
            //  no such block ("NO SATURATION / ON THE GUITAR BUS" - two lines, so
            //  it stays readable in a two-knob section)
            g.setColour (kInk.withAlpha (0.75f));
            g.setFont (mono (11.0f));
            text (g, "NO " + s.title, { s.r.getX() + 10, s.r.getY() + 27, s.r.getWidth() - 20, 13 }, juce::Justification::centred);
            text (g, juce::String ("ON THE ") + bs::bus (proc.currentBus()).name + " BUS",
                  { s.r.getX() + 10, s.r.getY() + 40, s.r.getWidth() - 20, 13 }, juce::Justification::centred);
        }
    }

    //  the band names over their three knobs, in the bus's own words
    const auto& bd = bs::bus (proc.currentBus());
    const bool eqOn = blockOn ("EQ");
    static const char* fids[4] = { "b1f", "b2f", "b3f", "b4f" };
    for (int b = 0; b < 4; ++b)
        if (auto* k = knobFor (fids[b]))
        {
            const int x0 = k->slider.getX() - 2, y0 = k->label.getY() - 21;
            const bool typed = (b == 0 || b == 3);
            const auto c = eqOn ? kBand[b] : kBand[b].withAlpha (0.45f);
            g.setColour (c);
            g.setFont (mono (12.5f));
            text (g, juce::String (b + 1) + "  " + bd.band[b].label, { x0 + 4, y0, typed ? 3 * kCol - 66 : 3 * kCol - 10, 16 }, juce::Justification::left);
            g.setColour (c.withAlpha (eqOn ? 0.35f : 0.18f));
            g.fillRect (x0 + 4, y0 + 17, 3 * kCol - 10, 1);
        }

    //  TARGET GR and the de-esser's TARGET belong to LISTEN: a rule sets each
    //  apart from its block's own knobs
    for (const char* id : { "cgr", "dsgr" })
        if (auto* k = knobFor (id); k != nullptr && k->slider.isVisible())
        {
            const int x = k->slider.getX() - 6;
            g.setColour (kFaint.brighter (0.4f));
            g.fillRect (x, k->label.getY() + 2, 1, kKnobH + 10);
        }
}

void BusStripEditor::resized()
{
    sections.clear();

    //  ---- the header -----------------------------------------------------------------
    for (int b = 0; b < bs::kNumBuses; ++b) busBtn[b].setBounds (312 + b * 78, 18, 74, 28);
    qHigh.setBounds (kW - 16 - 86, 18, 86, 28);
    qNormal.setBounds (qHigh.getX() - 4 - 86, 18, 86, 28);
    lockAll.setBounds (782, 18, 108, 28);
    mmLamp.setBounds (168, 38, 52, 16);
    cleanLamp.setBounds (222, 38, 46, 16);

    //  ---- the bar ------------------------------------------------------------------------
    presetBox.setBounds (78, 64, 230, 28);
    prevBtn.setBounds (312, 64, 28, 28);
    nextBtn.setBounds (342, 64, 28, 28);
    savePresetBtn.setBounds (374, 64, 64, 28);
    aimLabel.setBounds (446, 64, 404, 28);
    keepBtn.setBounds (856, 64, 150, 28);
    listenBtn.setBounds (1014, 64, 210, 28);

    //  ---- the display, the meters, the status line ------------------------------------
    eq.setBounds (16, 100, 990, 280);
    meters.setBounds (1014, 100, 210, 280);
    statusLabel.setBounds (16, 383, kW - 32, 18);

    //  ---- the knobs ------------------------------------------------------------------------
    auto place = [&] (const char* id, int x, int y)
    {
        if (auto* k = knobFor (id))
        {
            k->label.setBounds (x, y, kCol, 14);
            k->slider.setBounds (x, y + 14, kCol, kKnobH);
        }
    };
    struct Def { const char* title; juce::Colour c; int cols; };
    //  one row: the sections share the panel's width, the slack spread evenly
    auto row = [&] (int y, int h, std::initializer_list<Def> defs)
    {
        const int avail = kW - 32, gap = 8, n = (int) defs.size();
        int sum = 0;
        for (const auto& d : defs) sum += d.cols * kCol + 20;
        const int slack = (avail - sum - gap * (n - 1)) / n;
        int x = 16;
        std::vector<juce::Rectangle<int>> out;
        for (const auto& d : defs)
        {
            const int w = d.cols * kCol + 20 + slack;
            const juce::Rectangle<int> r (x, y, w, h);
            sections.push_back ({ d.title, d.c, r, blockOn (d.title), blockAvailable (d.title), blockShown (d.title) });
            out.push_back (r);
            x += w + gap;
        }
        //  the last one takes what rounding left over
        sections.back().r.setRight (kW - 16);
        out.back().setRight (kW - 16);
        return out;
    };
    auto inset = [] (const juce::Rectangle<int>& r, int cols) { return r.getX() + (r.getWidth() - cols * kCol) / 2; };

    //  row 1: IN | FILTERS | EQ   (a row taller: the band names sit over the EQ knobs)
    {
        const int y = 407, ky = y + 44;
        const auto r = row (y, 30 + 14 + 14 + kKnobH + 8, { { "IN", kIo, 1 }, { "FILTERS", kFilt, 2 }, { "EQ", kHot, 12 } });
        place ("in", inset (r[0], 1), ky);

        const int fx = inset (r[1], 2);
        place ("hpf", fx, ky);
        place ("lpf", fx + kCol, ky);
        //  the slope buttons ride the knobs' label row, right of the name
        if (auto* k = knobFor ("hpf")) { k->label.setBounds (fx, ky, 30, 14); hpSlope.setBounds (fx + 32, ky - 2, 36, 16); }
        if (auto* k = knobFor ("lpf")) { k->label.setBounds (fx + kCol, ky, 30, 14); lpSlope.setBounds (fx + kCol + 32, ky - 2, 36, 16); }

        const auto& rE = r[2];
        eqBtn.setBounds (rE.getX() + 40, y + 5, 40, 20);
        //  EQ AMOUNT: a slim control beside IN, its value at the right
        if (auto* k = knobFor ("eqamt"))
        {
            k->label.setBounds (rE.getX() + 92, y + 5, 54, 18);
            k->label.setJustificationType (juce::Justification::centredLeft);
            k->slider.setBounds (rE.getX() + 148, y + 4, 176, 18);
        }
        const int groupGap = (rE.getWidth() - 20 - 12 * kCol) / 3;
        const char* bandIds[4][3] = { { "b1f", "b1g", "b1q" }, { "b2f", "b2g", "b2q" }, { "b3f", "b3g", "b3q" }, { "b4f", "b4g", "b4q" } };
        for (int b = 0; b < 4; ++b)
            for (int k = 0; k < 3; ++k)
                place (bandIds[b][k], rE.getX() + 10 + b * (3 * kCol + groupGap) + k * kCol, ky);
        //  the two shapeable bands carry their SHELF/BELL switch on the band-name row
        const int g1 = rE.getX() + 10, g4 = rE.getX() + 10 + 3 * (3 * kCol + groupGap);
        b1Type.setBounds (g1 + 3 * kCol - 58, y + 25, 52, 17);
        b4Type.setBounds (g4 + 3 * kCol - 58, y + 25, 52, 17);
    }

    //  row 2: COMPRESSOR | TRANSIENT | SATURATION | OUT
    {
        const int y = 579, ky = y + 30;
        const auto r = row (y, 30 + 14 + kKnobH + 8, { { "COMPRESSOR", kComp, 9 }, { "TRANSIENT", kTrans, 2 },
                                                       { "SATURATION", kSat, 2 }, { "OUT", kIo, 1 } });
        const auto& rC = r[0];
        compBtn.setBounds (rC.getX() + 112, y + 5, 40, 20);
        autoBtn.setBounds (rC.getX() + 158, y + 5, 78, 20);
        const char* c[8] = { "cthr", "crat", "catk", "crel", "cknee", "cmake", "cmix", "csc" };
        for (int i = 0; i < 8; ++i) place (c[i], rC.getX() + 10 + i * kCol, ky);
        place ("cgr", rC.getRight() - 10 - kCol, ky);

        transBtn.setBounds (r[1].getX() + 100, y + 5, 40, 20);
        const int tx = inset (r[1], 2);
        place ("tatk", tx, ky);
        place ("tsus", tx + kCol, ky);

        satBtn.setBounds (r[2].getX() + 112, y + 5, 40, 20);
        const int sx = inset (r[2], 2);
        place ("sdrive", sx, ky);
        place ("schar", sx + kCol, ky);

        //  DE-ESSER: on a bus with one (VOCAL) it takes the place of TRANSIENT and
        //  SATURATION, which such a bus does not have; the three share one rectangle
        //  so nothing else on the panel moves
        const juce::Rectangle<int> rD (r[1].getX(), y, r[2].getRight() - r[1].getX(), r[1].getHeight());
        sections.push_back ({ "DE-ESSER", kDs, rD, blockOn ("DE-ESSER"), blockAvailable ("DE-ESSER"), blockShown ("DE-ESSER") });
        dsBtn.setBounds (rD.getX() + 100, y + 5, 40, 20);
        place ("dsf", rD.getX() + 10, ky);
        place ("dsthr", rD.getX() + 10 + kCol, ky);
        place ("dsrng", rD.getX() + 10 + 2 * kCol, ky);
        place ("dsgr", rD.getRight() - 10 - kCol, ky);

        place ("out", inset (r[3], 1), ky);
    }

    //  ---- the padlocks: at the right end of each section's title row ------------------
    for (int i = 0; i < kNumLocks; ++i)
    {
        const auto r = sectionRect (lockTitle (i));
        lockBtn[i].setBounds (r.getRight() - 32, r.getY() + 4, 20, 20);    // clear of the EQ's band-name row below
    }
    syncLocks();
}
