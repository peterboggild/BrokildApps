#include "Hull.h"

#if LEGION_HAS_DECALS
 #include <LegionDecals.h>
#endif

namespace hull
{
using namespace juce;

Font font (float size, bool bold)
{
    static const bool have = Font::findAllTypefaceNames().contains ("Bahnschrift");
    return Font (FontOptions (have ? "Bahnschrift" : Font::getDefaultSansSerifFontName(), size,
                              bold ? Font::bold : Font::plain));
}

Image decal (const String& name)
{
   #if LEGION_HAS_DECALS
    static std::map<String, Image> got;
    auto it = got.find (name);
    if (it != got.end()) return it->second;
    Image im;
    for (int i = 0; i < LegionDecals::namedResourceListSize; ++i)
        if (String (LegionDecals::originalFilenames[i]) == name + ".png")
        {
            int n = 0;
            if (auto* d = LegionDecals::getNamedResource (LegionDecals::namedResourceList[i], n))
                im = ImageFileFormat::loadFrom (d, (size_t) n);
        }
    return got[name] = im;
   #else
    ignoreUnused (name);
    return {};
   #endif
}

Path cutCorners (Rectangle<float> r, float c)
{
    Path p;
    p.startNewSubPath (r.getX() + c, r.getY());
    p.lineTo (r.getRight() - c, r.getY());     p.lineTo (r.getRight(), r.getY() + c);
    p.lineTo (r.getRight(), r.getBottom() - c); p.lineTo (r.getRight() - c, r.getBottom());
    p.lineTo (r.getX() + c, r.getBottom());    p.lineTo (r.getX(), r.getBottom() - c);
    p.lineTo (r.getX(), r.getY() + c);         p.closeSubPath();
    return p;
}

// ---------------------------------------------------------------------------
static void bolt (Graphics& g, float x, float y, float r)
{
    g.setColour (Colours::black.withAlpha (0.7f)); g.fillEllipse (x - r, y - r + 0.8f, 2 * r, 2 * r);
    g.setGradientFill ({ kSteel, x - r, y - r, kGun.darker (0.5f), x + r, y + r, false });
    g.fillEllipse (x - r, y - r, 2 * r, 2 * r);
    g.setColour (Colours::black.withAlpha (0.6f)); g.drawLine (x - r * 0.6f, y + r * 0.2f, x + r * 0.6f, y - r * 0.2f, 0.9f);
}

//  a round pipe or ribbed hose along a path
static void hose (Graphics& g, const Path& p, float w, bool ribbed, Colour c = kGun)
{
    const auto round = PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded);
    g.setColour (Colours::black.withAlpha (0.55f));
    g.strokePath (p, PathStrokeType (w + 3.0f, PathStrokeType::curved, PathStrokeType::rounded), AffineTransform::translation (0.8f, 1.8f));
    g.setColour (c.darker (0.75f)); g.strokePath (p, round);
    g.setColour (c);                g.strokePath (p, PathStrokeType (w * 0.66f, PathStrokeType::curved, PathStrokeType::rounded), AffineTransform::translation (-0.10f * w, -0.10f * w));
    g.setColour (c.brighter (0.35f).withAlpha (0.75f)); g.strokePath (p, PathStrokeType (w * 0.18f, PathStrokeType::curved, PathStrokeType::rounded), AffineTransform::translation (-0.20f * w, -0.22f * w));
    if (ribbed)
    {
        Path d; const float dash[] = { 1.4f, 2.6f };
        PathStrokeType (w, PathStrokeType::curved, PathStrokeType::butt).createDashedStroke (d, p, dash, 2);
        g.setColour (Colours::black.withAlpha (0.42f)); g.fillPath (d);
    }
}

Image wall (int w, int h)
{
    static Image kept;
    if (kept.isValid() && kept.getWidth() == w && kept.getHeight() == h) return kept;

    Image im (Image::RGB, w, h, true, SoftwareImageType());
    Graphics g (im);
    if (auto d = decal ("lg-ground"); d.isValid())
    {
        g.setTiledImageFill (d.rescaled (512, 512, Graphics::highResamplingQuality), 0, 0, 1.0f);
        g.fillAll();
        return kept = im;
    }

    Random r (4711);
    g.fillAll (kBlack);
    //  light down in the gaps, before the plates go on
    for (int i = 0; i < 46; ++i)
    {
        const float x = r.nextFloat() * (float) w, y = r.nextFloat() * (float) h, s = 30.0f + 70.0f * r.nextFloat();
        g.setGradientFill ({ kGreen.withAlpha (0.42f), x, y, kGreen.withAlpha (0.0f), x + s, y, true });
        g.fillEllipse (x - s, y - s, 2 * s, 2 * s);
    }
    //  three layers of plates, large and low first
    for (int layer = 0; layer < 3; ++layer)
    {
        const float size = layer == 0 ? 150.0f : layer == 1 ? 74.0f : 30.0f;
        const int n = (int) ((float) (w * h) / (size * size) * (layer == 0 ? 1.7f : layer == 1 ? 0.9f : 0.75f));
        for (int i = 0; i < n; ++i)
        {
            Rectangle<float> p (r.nextFloat() * (float) w - size * 0.5f, r.nextFloat() * (float) h - size * 0.5f,
                                size * (0.35f + r.nextFloat()), size * (0.25f + 0.7f * r.nextFloat()));
            p = { std::floor (p.getX() / 6) * 6, std::floor (p.getY() / 6) * 6, std::floor (p.getWidth() / 6) * 6 + 4, std::floor (p.getHeight() / 6) * 6 + 4 };
            const float cut = r.nextFloat() < 0.4f ? 0.18f * jmin (p.getWidth(), p.getHeight()) : 1.0f;
            const auto shape = cutCorners (p, cut);
            const auto c = kPlate.interpolatedWith (kGun, r.nextFloat() * 0.8f).darker (0.30f + 0.35f * r.nextFloat());
            g.setColour (Colours::black.withAlpha (0.6f)); g.fillPath (shape, AffineTransform::translation (1.5f, 2.5f));
            g.setGradientFill ({ c.brighter (0.07f), p.getX(), p.getY(), c.darker (0.22f), p.getX(), p.getBottom(), false });
            g.fillPath (shape);
            g.setColour (kSteel.withAlpha (0.24f)); g.drawLine (p.getX() + cut, p.getY() + 0.5f, p.getRight() - cut, p.getY() + 0.5f, 1.0f);
            if (layer == 1 && r.nextFloat() < 0.35f)          // a vent
                for (float y = p.getY() + 6; y < p.getBottom() - 5; y += 4) { g.setColour (Colours::black.withAlpha (0.55f)); g.fillRect (p.getX() + 6, y, p.getWidth() - 12, 1.6f); }
            if (layer == 2 && r.nextFloat() < 0.10f)          // a status light
            { g.setColour (kGreen.withAlpha (0.65f)); g.fillRect (p.getX() + 4, p.getY() + 4, 3.0f, 2.0f); }
        }
    }
    //  hoses and pipes, run in right angles
    for (int i = 0; i < 26; ++i)
    {
        Path p; float x = r.nextFloat() * (float) w, y = r.nextFloat() * (float) h; p.startNewSubPath (x, y);
        bool across = r.nextBool();
        for (int k = 0; k < 3; ++k) { const float d = (40.0f + 170.0f * r.nextFloat()) * (r.nextBool() ? 1.0f : -1.0f); if (across) x += d; else y += d; across = ! across; p.lineTo (x, y); }
        hose (g, p.createPathWithRoundedCorners (12.0f), 3.0f + 6.0f * r.nextFloat(), r.nextFloat() < 0.6f, kPlate);
    }
    //  grime, and an even hand over the lot so that text stays readable
    for (int i = 0; i < w * h / 90; ++i)
    { g.setColour ((r.nextBool() ? Colours::black : kSteel).withAlpha (0.10f)); g.fillRect (r.nextInt (w), r.nextInt (h), 1 + r.nextInt (3), 1); }
    g.fillAll (kBlack.withAlpha (0.30f));
    return kept = im;
}

// ---------------------------------------------------------------------------
//  a picture stretched in the middle only, so its rim keeps its width
static void nineSlice (Graphics& g, const Image& im, Rectangle<float> to, float rimFrac, float rim)
{
    const int W = im.getWidth(), H = im.getHeight(), m = (int) (rimFrac * (float) jmin (W, H));
    const int sx[] = { 0, m, W - m, W }, sy[] = { 0, m, H - m, H };
    const float dx[] = { to.getX(), to.getX() + rim, to.getRight() - rim, to.getRight() };
    const float dy[] = { to.getY(), to.getY() + rim, to.getBottom() - rim, to.getBottom() };
    for (int j = 0; j < 3; ++j) for (int i = 0; i < 3; ++i)
        g.drawImage (im, roundToInt (dx[i]), roundToInt (dy[j]), roundToInt (dx[i + 1]) - roundToInt (dx[i]), roundToInt (dy[j + 1]) - roundToInt (dy[j]),
                     sx[i], sy[j], sx[i + 1] - sx[i], sy[j + 1] - sy[j]);
}

void plate (Graphics& g, Rectangle<float> r, bool lit)
{
    if (auto d = decal ("lg-plate"); d.isValid()) { nineSlice (g, d, r, 0.10f, 18.0f); return; }
    const auto shape = cutCorners (r, 14.0f);
    g.setColour (Colours::black.withAlpha (0.75f)); g.fillPath (shape, AffineTransform::translation (0.0f, 4.0f));
    g.setGradientFill ({ kGun.brighter (0.05f), 0, r.getY(), kPlate.darker (0.45f), 0, r.getBottom(), false }); g.fillPath (shape);
    g.setColour (kSteel.withAlpha (0.55f)); g.strokePath (shape, PathStrokeType (1.2f));
    const auto in = cutCorners (r.reduced (7.0f), 10.0f);
    g.setGradientFill ({ kBlack, 0, r.getY(), Colour (0xff141a17), 0, r.getBottom(), false }); g.fillPath (in);
    g.setColour (Colours::black.withAlpha (0.9f)); g.strokePath (in, PathStrokeType (1.6f));
    g.setColour (lit ? kGreen.withAlpha (0.55f) : kSteel.withAlpha (0.22f)); g.strokePath (cutCorners (r.reduced (8.4f), 9.4f), PathStrokeType (1.0f));
    for (float x = r.getX() + 40; x < r.getRight() - 30; x += 150) { bolt (g, x, r.getY() + 3.8f, 2.1f); bolt (g, x, r.getBottom() - 3.8f, 2.1f); }
}

void alcove (Graphics& g, Rectangle<float> r, bool lit, int seed)
{
    const auto off = decal ("lg-alcove-off"), on = decal ("lg-alcove-on");
    if (off.isValid()) { g.drawImage (lit && on.isValid() ? on : off, r, RectanglePlacement::stretchToFit); return; }

    Random q (seed * 977 + 5);
    const auto shape = cutCorners (r, 22.0f);
    g.setColour (Colours::black.withAlpha (0.8f)); g.fillPath (shape, AffineTransform::translation (0.0f, 5.0f));
    g.setGradientFill ({ kGun, r.getX(), r.getY(), kBlack, r.getRight(), r.getBottom(), false }); g.fillPath (shape);
    g.setColour (kSteel.withAlpha (0.5f)); g.strokePath (shape, PathStrokeType (1.2f));

    //  the gap, with light in it
    const auto gap = r.reduced (15.0f); const auto gapShape = cutCorners (gap, 15.0f);
    if (lit)
    {
        for (int i = 6; i > 0; --i) { g.setColour (kGreen.withAlpha (0.055f)); g.strokePath (gapShape, PathStrokeType (4.0f * (float) i, PathStrokeType::curved)); }
        g.setColour (kGreen); g.fillPath (gapShape);
    }
    else { g.setColour (Colours::black); g.fillPath (gapShape); }

    const auto in = r.reduced (17.5f); const auto inShape = cutCorners (in, 13.5f);
    g.setGradientFill ({ Colour (0xff101613), 0, in.getY(), Colour (0xff080b0a), 0, in.getBottom(), false }); g.fillPath (inShape);
    {
        Graphics::ScopedSaveState keep (g); g.reduceClipRegion (inShape);
        g.setColour (kSteel.withAlpha (0.10f));
        for (float y = in.getY() + 6; y < in.getBottom(); y += 9) for (float x = in.getX() + 6; x < in.getRight(); x += 9) g.fillRect (x, y, 1.2f, 1.2f);
        if (lit)
            for (int k = 0; k < 4; ++k)
            {
                const float d = 58.0f; const bool side = k < 2;
                const auto a = side ? Point<float> (k ? in.getRight() : in.getX(), 0) : Point<float> (0, k == 3 ? in.getBottom() : in.getY());
                const auto b = side ? a.translated (k ? -d : d, 0) : a.translated (0, k == 3 ? -d : d);
                g.setGradientFill ({ kGreen.withAlpha (0.26f), a, kGreen.withAlpha (0.0f), b, false }); g.fillRect (in);
            }
    }
    //  hoses and clamps on the frame
    for (int s = 0; s < 2; ++s)
    {
        const float x = s ? r.getRight() - 8.0f : r.getX() + 8.0f;
        Path p; p.startNewSubPath (x, r.getY() + 26.0f);
        for (float y = r.getY() + 60; y < r.getBottom() - 26; y += 46) p.lineTo (x + (q.nextFloat() - 0.5f) * 3.4f, y);
        p.lineTo (x, r.getBottom() - 26.0f);
        hose (g, p, 6.5f, true);
        for (int k = 0; k < 4; ++k)
        {
            const float y = r.getY() + 44.0f + (r.getHeight() - 100.0f) * ((float) k + 0.6f * q.nextFloat()) / 3.6f;
            Rectangle<float> c (x - 7.0f, y, 14.0f, 9.0f);
            g.setGradientFill ({ kSteel.darker (0.2f), 0, c.getY(), kGun.darker (0.4f), 0, c.getBottom(), false }); g.fillRoundedRectangle (c, 1.6f);
            g.setColour (Colours::black.withAlpha (0.6f)); g.drawRoundedRectangle (c, 1.6f, 0.8f); bolt (g, c.getCentreX(), c.getCentreY(), 1.7f);
        }
    }
}

void lens (Graphics& g, Rectangle<float> r, Colour c, bool lit, bool over)
{
    const auto pic = decal (lit ? "lg-node-on" : "lg-node-off");
    if (pic.isValid() && c == kGreen) { g.drawImage (pic, r, RectanglePlacement::centred); return; }
    if (lit) { const auto h = r.expanded (r.getWidth() * 0.25f); g.setGradientFill ({ c.withAlpha (0.45f), r.getCentre(), c.withAlpha (0.0f), { h.getRight(), h.getCentreY() }, true }); g.fillEllipse (h); }
    g.setColour (Colours::black.withAlpha (0.7f)); g.fillEllipse (r.translated (0, 2));
    g.setGradientFill ({ kSteel.brighter (0.2f), r.getX(), r.getY(), kGun.darker (0.6f), r.getRight(), r.getBottom(), false }); g.fillEllipse (r);
    for (int i = 0; i < 4; ++i) { const float a = MathConstants<float>::pi * (0.25f + 0.5f * (float) i), R = r.getWidth() * 0.43f; bolt (g, r.getCentreX() + R * std::cos (a), r.getCentreY() + R * std::sin (a), r.getWidth() * 0.045f); }
    const auto in = r.reduced (r.getWidth() * 0.17f);
    g.setColour (Colours::black); g.fillEllipse (in.expanded (1.5f));
    const auto body = lit ? c : c.withMultipliedSaturation (0.7f).darker (over ? 1.6f : 2.4f);
    g.setGradientFill ({ lit ? Colours::white.interpolatedWith (c, 0.35f) : body.brighter (0.25f), in.getCentreX(), in.getCentreY() - in.getHeight() * 0.1f,
                         lit ? c.darker (0.35f) : body.darker (0.5f), in.getRight(), in.getBottom(), true });
    g.fillEllipse (in);
    g.setGradientFill ({ Colours::white.withAlpha (0.45f), 0, in.getY(), Colours::white.withAlpha (0.0f), 0, in.getCentreY(), false });
    g.fillEllipse (in.reduced (in.getWidth() * 0.18f, 0).withHeight (in.getHeight() * 0.42f).translated (0, in.getHeight() * 0.06f));
}

void led (Graphics& g, Rectangle<float> r, Colour c, bool lit)
{
    if (lit) { const auto h = r.expanded (7.0f); g.setGradientFill ({ c.withAlpha (0.6f), r.getCentre(), c.withAlpha (0.0f), { h.getRight(), h.getCentreY() }, true }); g.fillEllipse (h); }
    g.setColour (Colours::black); g.fillEllipse (r.expanded (1.5f));
    g.setColour (lit ? c : c.darker (2.6f)); g.fillEllipse (r);
}

void wordmark (Graphics& g, Rectangle<float> r)
{
    if (auto d = decal ("lg-wordmark"); d.isValid()) { g.drawImage (d, r, RectanglePlacement::xLeft | RectanglePlacement::yMid); return; }
    //  letters built from slabs with cut corners: no typeface looks like this
    static const char* const rows[6][5] = {
        { "#    ", "#    ", "#    ", "#    ", "#####" }, { "#####", "#    ", "#### ", "#    ", "#####" }, { "#####", "#    ", "#  ##", "#   #", "#####" },
        { "###", " # ", " # ", " # ", "###" }, { "#####", "#   #", "#   #", "#   #", "#####" }, { "##  #", "# # #", "# # #", "# # #", "#  ##" } };
    const float u = r.getHeight() / 5.0f, ux = u * 1.18f; float x = r.getX();
    Path all;
    for (auto& L : rows)
    {
        const int n = (int) std::strlen (L[0]);
        for (int j = 0; j < 5; ++j)
            for (int i = 0; i < n; ++i)
                if (L[j][i] == '#')
                {
                    int k = i; while (k < n && L[j][k] == '#') ++k;
                    all.addRectangle (x + (float) i * ux, r.getY() + (float) j * u, (float) (k - i) * ux, u + 0.3f); i = k;
                }
        x += ((float) n + 0.75f) * ux;
    }
    for (int i = 7; i > 0; --i) { g.setColour (kGreen.withAlpha (0.055f)); g.strokePath (all, PathStrokeType ((float) i * 2.6f, PathStrokeType::curved)); }
    g.setColour (kGreen); g.strokePath (all, PathStrokeType (3.0f));
    g.setGradientFill ({ kSteel, 0, r.getY(), kGun.darker (0.2f), 0, r.getBottom(), false }); g.fillPath (all);
    Graphics::ScopedSaveState keep (g); g.reduceClipRegion (all);
    g.setColour (Colours::white.withAlpha (0.35f)); for (int j = 0; j < 5; j += 4) g.fillRect (r.getX(), r.getY() + (float) j * u, x - r.getX(), 1.0f);
    Random q (9); for (int i = 0; i < 160; ++i) { g.setColour (Colours::black.withAlpha (0.18f)); g.fillRect (r.getX() + q.nextFloat() * (x - r.getX()), r.getY() + q.nextFloat() * r.getHeight(), 1.0f + 9.0f * q.nextFloat(), 0.8f); }
}

//  four beams out of one mouth, for the program's icon
Image icon (int size)
{
    Image im (Image::ARGB, size, size, true);
    Graphics g (im); const float s = (float) size;
    const auto r = Rectangle<float> (s, s).reduced (s * 0.03f); const auto p = cutCorners (r, s * 0.16f);
    g.setGradientFill ({ kGun.brighter (0.1f), 0, 0, kBlack, 0, s, false }); g.fillPath (p);
    g.setColour (kSteel); g.strokePath (p, PathStrokeType (s * 0.022f));
    const auto in = r.reduced (s * 0.09f); const auto q = cutCorners (in, s * 0.12f);
    g.setColour (kBlack); g.fillPath (q);
    g.setColour (kGreen); g.strokePath (q, PathStrokeType (s * 0.02f));
    Graphics::ScopedSaveState keep (g); g.reduceClipRegion (q);
    const Point<float> m (s * 0.27f, s * 0.5f);
    for (int i = 0; i < 4; ++i)
    {
        const float y = s * (0.20f + 0.20f * (float) i);
        Path b; b.startNewSubPath (m); b.quadraticTo (s * 0.48f, y, s * 0.95f, y);
        for (int k = 4; k > 0; --k) { g.setColour (kGreen.withAlpha (0.10f)); g.strokePath (b, PathStrokeType (s * 0.022f * (float) (k + 1))); }
        g.setColour (kGreen); g.strokePath (b, PathStrokeType (s * 0.045f));
    }
    g.setColour (kBlack); g.fillEllipse (Rectangle<float> (s * 0.34f, s * 0.46f).withCentre (m));
    g.setColour (Colours::white.interpolatedWith (kGreen, 0.35f)); g.drawEllipse (Rectangle<float> (s * 0.24f, s * 0.38f).withCentre (m), s * 0.065f);
    return im;
}

// ===========================================================================
Look::Look()
{
    setColour (Slider::textBoxTextColourId, kInk);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Label::textColourId, kDim);
    setColour (TextEditor::backgroundColourId, kBlack);
    setColour (TextEditor::textColourId, kGreen);
    setColour (TextEditor::highlightColourId, kDeep);
    setColour (CaretComponent::caretColourId, kGreen);
}

Label* Look::createSliderTextBox (Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (font (13.5f)); l->setColour (Label::textColourId, kInk);
    l->setColour (Label::outlineColourId, Colours::transparentBlack);
    l->setMinimumHorizontalScale (0.8f);
    return l;
}

Slider::SliderLayout Look::getSliderLayout (Slider& s)
{
    Slider::SliderLayout l; auto r = s.getLocalBounds();
    l.textBoxBounds = r.removeFromBottom (17); l.sliderBounds = r;
    return l;
}

void Look::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float, float, Slider& s)
{
    const auto area = Rectangle<int> (x, y, w, h).toFloat();
    const float R = jmin (area.getWidth(), area.getHeight()) * 0.5f - 1.0f;
    const auto c = area.getCentre();
    const bool large = R > 34.0f, dead = ! s.isEnabled() || (bool) s.getProperties()["dark"];
    const float a0 = MathConstants<float>::pi * -0.75f, sweep = MathConstants<float>::pi * 1.5f;

    //  the seat: slots over 270 degrees, lit from the control's own zero
    if (auto d = decal ("lg-knob-seat"); d.isValid()) g.drawImage (d, Rectangle<float> (2 * R, 2 * R).withCentre (c));
    else
    {
        g.setGradientFill ({ kGun, c.x - R, c.y - R, kBlack, c.x + R, c.y + R, false }); g.fillEllipse (Rectangle<float> (2 * R, 2 * R).withCentre (c));
        g.setColour (kSteel.withAlpha (0.35f)); g.drawEllipse (Rectangle<float> (2 * R - 1, 2 * R - 1).withCentre (c), 1.0f);
    }
    const double zero = s.getMinimum() < 0.0 && s.getMaximum() > 0.0 && ! (bool) s.getProperties()["fromLeft"] ? s.valueToProportionOfLength (0.0) : 0.0;
    const int n = large ? 31 : 21;
    for (int i = 0; i < n; ++i)
    {
        const float t = (float) i / (float) (n - 1), a = a0 + sweep * t;
        const float lo = jmin ((float) zero, pos) - 0.5f / (float) (n - 1), hi = jmax ((float) zero, pos) + 0.5f / (float) (n - 1);
        const bool on = t >= lo && t <= hi;
        Path p; p.addRoundedRectangle (-R * 0.030f, -R * 0.965f, R * 0.060f + 0.6f, R * 0.135f, 0.7f);
        const auto m = AffineTransform::rotation (a).translated (c);
        if (on && ! dead) { g.setColour (kGreen.withAlpha (0.22f)); g.strokePath (p, PathStrokeType (3.4f), m); }
        g.setColour (on ? (dead ? kDeep.darker (0.3f) : kGreen) : Colours::black.withAlpha (0.85f)); g.fillPath (p, m);
    }

    const float K = R * 0.76f; const auto kr = Rectangle<float> (2 * K, 2 * K).withCentre (c);
    if (auto d = decal (large ? "lg-knob-large" : "lg-knob-small"); d.isValid()) g.drawImage (d, kr);
    else
    {
        g.setColour (Colours::black.withAlpha (0.65f)); g.fillEllipse (kr.translated (0, R * 0.09f).expanded (1.0f));
        g.setGradientFill ({ kSteel.brighter (0.05f), kr.getX(), kr.getY(), kBlack, kr.getRight(), kr.getBottom(), false }); g.fillEllipse (kr);
        const int ribs = large ? 60 : 36;
        for (int i = 0; i < ribs; ++i)
        {
            const float a = MathConstants<float>::twoPi * (float) i / (float) ribs + pos * sweep;
            g.setColour (Colours::black.withAlpha (0.55f));
            g.drawLine (c.x + K * 0.87f * std::cos (a), c.y + K * 0.87f * std::sin (a), c.x + K * 0.99f * std::cos (a), c.y + K * 0.99f * std::sin (a), 1.1f);
        }
        const auto cap = kr.reduced (K * 0.16f);
        g.setColour (Colours::black); g.fillEllipse (cap.expanded (1.2f));
        g.setGradientFill ({ Colour (0xff343c39), cap.getX() + cap.getWidth() * 0.25f, cap.getY(), Colour (0xff0e1211), cap.getCentreX(), cap.getBottom(), false }); g.fillEllipse (cap);
        if (large)
            for (float f : { 0.70f, 0.42f }) { const auto e = Rectangle<float> (2 * K * f, 2 * K * f).withCentre (c); g.setColour (Colours::black.withAlpha (0.55f)); g.drawEllipse (e, 1.3f); g.setColour (kSteel.withAlpha (0.35f)); g.drawEllipse (e.expanded (1.1f), 0.7f); }
    }
    //  the pointer
    Path p; const float pw = large ? 3.4f : 2.6f; p.addRoundedRectangle (-pw * 0.5f, -K * 0.86f, pw, K * 0.44f, 1.0f);
    const auto m = AffineTransform::rotation (a0 + sweep * pos).translated (c);
    if (! dead) { g.setColour (kGreen.withAlpha (0.30f)); g.strokePath (p, PathStrokeType (4.0f), m); }
    g.setColour (dead ? kSteel : Colours::white.interpolatedWith (kGreen, 0.45f)); g.fillPath (p, m);
}

void Look::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    const auto r = b.getLocalBounds().toFloat().reduced (1.5f); const bool on = b.getToggleState() || down;
    if (auto d = decal (on ? "lg-key-down" : "lg-key-up"); d.isValid()) { g.drawImage (d, r, RectanglePlacement::stretchToFit); return; }
    const auto p = cutCorners (r, 5.0f);
    const auto ink = b.getProperties().contains ("ink") ? Colour ((uint32) (int64) b.getProperties()["ink"]) : kGreen;
    if (on) for (int i = 3; i > 0; --i) { g.setColour (ink.withAlpha (0.10f)); g.strokePath (p, PathStrokeType (2.0f * (float) i)); }
    g.setGradientFill ({ on ? Colour (0xff0c1410) : kGun.brighter (over ? 0.16f : 0.05f), 0, r.getY(), on ? kBlack.interpolatedWith (ink, 0.13f) : kBlack, 0, r.getBottom(), false }); g.fillPath (p);
    g.setColour (on ? ink : kSteel.withAlpha (over ? 0.9f : 0.55f)); g.strokePath (p, PathStrokeType (1.1f));
}

void Look::drawButtonText (Graphics& g, TextButton& b, bool, bool)
{
    g.setFont (font (13.5f, true)); g.setColour ((b.getToggleState() ? (b.getProperties().contains ("ink") ? Colour ((uint32) (int64) b.getProperties()["ink"]) : kGreen) : kInk).withAlpha (b.isEnabled() ? 1.0f : 0.35f));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (3, 0), Justification::centred, 1);
}

void Look::drawToggleButton (Graphics& g, ToggleButton& b, bool over, bool)
{
    auto r = b.getLocalBounds().toFloat(); const auto l = r.removeFromLeft (r.getHeight());
    lens (g, l.reduced (l.getWidth() * 0.17f), kGreen, b.getToggleState(), over);
    g.setColour (b.getToggleState() ? kInk : kDim); g.setFont (font (16.0f, true));
    g.drawText (b.getButtonText(), r.withTrimmedLeft (6), Justification::centredLeft);
}

static TextLayout tipText (const String& t)
{
    AttributedString a; a.setJustification (Justification::centredLeft); a.append (t, font (14.0f), kInk);
    TextLayout l; l.createLayoutWithBalancedLineLengths (a, 330.0f); return l;
}
Rectangle<int> Look::getTooltipBounds (const String& t, Point<int> at, Rectangle<int> area)
{
    const auto l = tipText (t); const int w = (int) l.getWidth() + 24, h = (int) l.getHeight() + 16;
    return Rectangle<int> (at.x > area.getCentreX() ? at.x - w - 14 : at.x + 20, at.y > area.getCentreY() ? at.y - h - 8 : at.y + 14, w, h).constrainedWithin (area);
}
void Look::drawTooltip (Graphics& g, const String& t, int w, int h)
{
    const auto r = Rectangle<int> (w, h).toFloat();
    g.fillAll (kBlack); g.setColour (kGreen.withAlpha (0.7f)); g.drawRect (r, 1.0f);
    tipText (t).draw (g, r.reduced (12, 8));
}
} // namespace hull
