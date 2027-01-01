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

    juce::WebBrowserComponent::Options buildOptions (AngstAudioProcessor& p)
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
                if (path == "/mutate.js")
                    return resource (BinaryData::mutate_js, BinaryData::mutate_jsSize, "application/javascript");
                if (path == "/lang.js")
                    return resource (BinaryData::panellang_js, BinaryData::panellang_jsSize, "application/javascript");
                if (path == "/da.js")
                    return resource (BinaryData::da_js, BinaryData::da_jsSize, "application/javascript");
                if (path == "/bwfx-rack.js")
                    return resource (BinaryData::bwfxrack_js, BinaryData::bwfxrack_jsSize, "application/javascript");
                if (path.startsWith ("/decals/"))           // a picture in place of a drawn part, by its file name
                {
                    const auto file = path.fromLastOccurrenceOf ("/", false, false);
                    for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
                        if (file == BinaryData::originalFilenames[i])
                        {
                            int size = 0;
                            if (const char* d = BinaryData::getNamedResource (BinaryData::namedResourceList[i], size))
                                return resource (d, size, "image/png");
                        }
                }
                return std::nullopt;
            })
            .withEventListener ("an", [&p] (juce::var payload) { p.handleUiMessage (payload); });

       #if JUCE_WINDOWS
        const auto test = juce::SystemStats::getEnvironmentVariable ("ANGST_USER_DIR", {});
        const auto base = test.isNotEmpty() ? juce::File (test)
                        : juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Brokild").getChildFile ("Angst");
        const auto userData = base.getChildFile (juce::JUCEApplicationBase::isStandaloneApp() ? "WebView2-standalone" : "WebView2");
        userData.createDirectory();
        options = options.withBackend (BO::Backend::webview2)
                         .withWinWebView2Options (BO::WinWebView2{}
                             .withStatusBarDisabled()
                             .withBuiltInErrorPageDisabled()
                             .withBackgroundColour (juce::Colour (0xff070808))
                             .withUserDataFolder (userData));
       #endif
        return options;
    }
}

//==============================================================================
AngstAudioProcessorEditor::AngstAudioProcessorEditor (AngstAudioProcessor& p)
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
    int w = processor.settings().getIntValue ("width", 0);
    if (w <= 0)
    {
        w = W;
        if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
            w = juce::jmin ((int) W, (int) ((d->userBounds.getHeight() - 130) * (double) W / H));
    }
    w = juce::jlimit ((int) (W * 0.6), W * 2, w);
    setSize (w, juce::roundToInt (w * (double) H / W));
    sized = true;
    startTimerHz (30);
}

AngstAudioProcessorEditor::~AngstAudioProcessorEditor()
{
    processor.emitToUi = nullptr;
    processor.onUiWidth = nullptr;
    processor.uiClosed();
    processor.settings().setValue ("width", getWidth());
    processor.settings().saveIfNeeded();
}

//  while the page is on its way: black glass and one calm line
void AngstAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff070808));
    const auto b = getLocalBounds().toFloat();
    const float s = b.getWidth() / (float) W;
    if (webviewMissing)
    {
        g.setColour (juce::Colour (0xffd9d5c8));
        g.setFont (juce::Font (juce::FontOptions ("Bahnschrift", 20.0f, juce::Font::plain)));
        g.drawText ("Angst needs the Microsoft WebView2 runtime", b.withHeight (b.getHeight() * 0.5f), juce::Justification::centredBottom, false);
        g.setFont (juce::Font (juce::FontOptions ("Bahnschrift", 14.0f, juce::Font::plain)));
        g.setColour (juce::Colour (0xff8d948e));
        g.drawText ("Install it from https://go.microsoft.com/fwlink/p/?LinkId=2124703 and open the plug-in again.",
                    b.withTrimmedTop (b.getHeight() * 0.5f + 12.0f).withHeight (24.0f), juce::Justification::centred, false);
        return;
    }
    if (revealed) return;
    const float in = juce::jlimit (0.0f, 1.0f, (float) ticks / 20.0f), y = b.getCentreY();
    g.setColour (juce::Colour (0xffd9d5c8).withAlpha (0.55f * in));
    g.fillRect (juce::Rectangle<float> (b.getCentreX() - 328.0f * s * in, y, 656.0f * s * in, juce::jmax (1.0f, 1.4f * s)));
    const auto name = juce::ImageCache::getFromMemory (BinaryData::name_png, BinaryData::name_pngSize);
    g.setOpacity (0.92f * in);
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImage (name, juce::Rectangle<float> (335.0f * s, 77.0f * s).withCentre ({ b.getCentreX(), y - 62.0f * s }), juce::RectanglePlacement::centred);
}

void AngstAudioProcessorEditor::resized()
{
    //  off-screen rather than hidden while it loads: a hidden browser is not sent the state it is waiting for
    if (browser != nullptr)
        browser->setBounds (revealed ? getLocalBounds() : getLocalBounds().withPosition (getWidth() + 32, 0));
    if (sized) processor.settings().setValue ("width", getWidth());
}

void AngstAudioProcessorEditor::timerCallback()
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
