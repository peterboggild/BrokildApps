#include "PluginEditor.h"
#include "BinaryData.h"

namespace
{
    using Resource = juce::WebBrowserComponent::Resource;

    Resource resource (const char* data, int size, const char* mime)
    {
        Resource r;
        r.data.resize ((size_t) size);
        std::memcpy (r.data.data(), data, (size_t) size);
        r.mimeType = mime;
        return r;
    }

    juce::WebBrowserComponent::Options buildOptions (PocketAudioProcessor& p)
    {
        using BO = juce::WebBrowserComponent::Options;
        auto options = BO{}
            .withNativeIntegrationEnabled()
            .withKeepPageLoadedWhenBrowserIsHidden()
            .withResourceProvider ([] (const juce::String& path) -> std::optional<Resource>
            {
                if (path == "/" || path == "/index.html" || path == "/ui.html")
                    return resource (BinaryData::ui_html, BinaryData::ui_htmlSize, "text/html");
                if (path == "/skins.js")
                    return resource (BinaryData::skins_js, BinaryData::skins_jsSize, "application/javascript");
                if (path == "/fractal.js")
                    return resource (BinaryData::fractal_js, BinaryData::fractal_jsSize, "application/javascript");
                if (path == "/dance.js")
                    return resource (BinaryData::dance_js, BinaryData::dance_jsSize, "application/javascript");
                if (path == "/light.js")
                    return resource (BinaryData::light_js, BinaryData::light_jsSize, "application/javascript");
                if (path == "/mutate.js")
                    return resource (BinaryData::mutate_js, BinaryData::mutate_jsSize, "application/javascript");
                if (path == "/lang.js")
                    return resource (BinaryData::panellang_js, BinaryData::panellang_jsSize, "application/javascript");
                if (path == "/da.js")
                    return resource (BinaryData::da_js, BinaryData::da_jsSize, "application/javascript");
                if (path == "/bwfx-rack.js")
                    return resource (BinaryData::bwfxrack_js, BinaryData::bwfxrack_jsSize, "application/javascript");
                if (path.startsWith ("/decals/") || path.startsWith ("/books/"))     // a picture in place of a drawn part, or a sheet of a book, by its file name
                {
                    const auto file = path.fromLastOccurrenceOf ("/", false, false);
                    for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
                        if (file == BinaryData::originalFilenames[i])
                        {
                            int size = 0;
                            if (const char* d = BinaryData::getNamedResource (BinaryData::namedResourceList[i], size))
                                return resource (d, size, file.endsWith (".webp") ? "image/webp" : "image/png");
                        }
                }
                return std::nullopt;
            })
            .withEventListener ("pd", [&p] (juce::var payload) { p.handleUiMessage (payload); });

       #if JUCE_WINDOWS
        const auto test = juce::SystemStats::getEnvironmentVariable ("POCKET_USER_DIR", {});
        const auto base = test.isNotEmpty() ? juce::File (test)
                        : juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Brokild").getChildFile ("Pocket Dimension");
        const auto userData = base.getChildFile (juce::JUCEApplicationBase::isStandaloneApp() ? "WebView2-standalone" : "WebView2");
        userData.createDirectory();
        options = options.withBackend (BO::Backend::webview2)
                         .withWinWebView2Options (BO::WinWebView2{}
                             .withStatusBarDisabled()
                             .withBuiltInErrorPageDisabled()
                             .withBackgroundColour (juce::Colour (0xff15131c))
                             .withUserDataFolder (userData));
       #endif
        return options;
    }
}

//==============================================================================
PocketAudioProcessorEditor::PocketAudioProcessorEditor (PocketAudioProcessor& p)
    : juce::AudioProcessorEditor (&p), processor (p)
{
   #if JUCE_WINDOWS
    webviewMissing = ! juce::WebBrowserComponent::areOptionsSupported (buildOptions (p));
   #endif
    if (! webviewMissing)
    {
        browser = std::make_unique<juce::WebBrowserComponent> (buildOptions (p));
        addAndMakeVisible (*browser);
        browser->goToURL (juce::WebBrowserComponent::getResourceProviderRoot());
    }
    processor.uiHasState = false;
    processor.emitToUi = [this] (const juce::String& name, const juce::var& payload)
    {
        if (browser != nullptr) browser->emitEventIfBrowserIsVisible (name, payload);
    };

    processor.onUiWidth = [this] (int w)
    {
        if (w <= 0) return;
        w = juce::jlimit ((int) (W * 0.6), W * 2, w);
        setSize (w, juce::roundToInt (w * (double) H / W));
    };

    //  in proportion, from 0.6 to 2 times the drawn size, and as large as it was left
    shape.setFixedAspectRatio ((double) W / H);
    shape.setSizeLimits ((int) (W * 0.6), (int) (H * 0.6), W * 2, H * 2);
    setConstrainer (&shape);
    setResizable (true, true);
    processor.settings().reload();
    int w = processor.settings().getIntValue ("width", 0);
    if (w <= 0)
    {
        w = W;
        if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
            w = juce::jmin ((int) W, (int) ((d->userBounds.getHeight() - 130) * (double) W / H));
    }
    w = juce::jlimit ((int) (W * 0.6), W * 2, w);
    setSize (w, juce::roundToInt (w * (double) H / W));
    startTimerHz (30);
}

PocketAudioProcessorEditor::~PocketAudioProcessorEditor()
{
    processor.emitToUi = nullptr;
    processor.onUiWidth = nullptr;
    processor.uiClosed();
    processor.keepSetting ("width", getWidth());
}

//  while the page is on its way: dark cloth and the name
void PocketAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff15131c));
    const auto b = getLocalBounds().toFloat();
    const float s = b.getWidth() / (float) W;
    if (webviewMissing)
    {
        g.setColour (juce::Colour (0xfff2b8a0));
        g.setFont (juce::Font (juce::FontOptions ("Segoe UI", 20.0f, juce::Font::plain)));
        g.drawText ("Pocket Dimension needs the Microsoft WebView2 runtime", b.withHeight (b.getHeight() * 0.5f), juce::Justification::centredBottom, false);
        g.setFont (juce::Font (juce::FontOptions ("Segoe UI", 14.0f, juce::Font::plain)));
        g.setColour (juce::Colour (0xffa79fb5));
        g.drawText ("Install it from https://go.microsoft.com/fwlink/p/?LinkId=2124703 and open the plug-in again.",
                    b.withTrimmedTop (b.getHeight() * 0.5f + 12.0f).withHeight (24.0f), juce::Justification::centred, false);
        return;
    }
    if (revealed) return;
    //  the name, and one row of stitches that is sewn while the page is on its way
    const float in = juce::jlimit (0.0f, 1.0f, (float) ticks / 20.0f), y = b.getCentreY() + 26.0f * s, step = 10.5f * s;
    const int all = 46, n = juce::jmin (all, ticks);
    for (int i = 0; i < n; ++i)
    {
        const auto r = juce::Rectangle<float> (7.4f * s, juce::jmax (1.2f, 2.0f * s)).withPosition (b.getCentreX() + ((float) i - all * 0.5f) * step, y);
        g.setColour (juce::Colour (0xff040309)); g.fillRoundedRectangle (r.translated (0.0f, 1.3f * s), s);
        g.setColour (juce::Colour (0xffcea490)); g.fillRoundedRectangle (r, s);
    }
    const auto name = juce::ImageCache::getFromMemory (BinaryData::name_png, BinaryData::name_pngSize);
    g.setOpacity (in);
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImage (name, juce::Rectangle<float> (480.0f * s, 64.0f * s).withCentre ({ b.getCentreX(), y - 40.0f * s }), juce::RectanglePlacement::centred);
}

void PocketAudioProcessorEditor::resized()
{
    //  off-screen rather than hidden while it loads: a hidden browser is not sent the state it is waiting for
    if (browser != nullptr)
        browser->setBounds (revealed ? getLocalBounds() : getLocalBounds().withPosition (getWidth() + 32, 0));
}

void PocketAudioProcessorEditor::timerCallback()
{
    if (webviewMissing || revealed) return;
    ++ticks;
    if (! processor.uiHasState.load() && ticks == 240 && ! retried)
    {
        retried = true;
        browser->goToURL (juce::WebBrowserComponent::getResourceProviderRoot());
    }
    if (processor.uiHasState.load() || ticks > 480) { revealed = true; resized(); stopTimer(); }
    repaint();
}
