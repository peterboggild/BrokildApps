#include "PluginEditor.h"
#include "BinaryData.h"

namespace
{
    using Resource = juce::WebBrowserComponent::Resource;
    const juce::Colour PLATE (0xff1d120d), BONE (0xffe9dfca), SOFT (0xffa8957c);

    Resource resource (const char* data, int size, const char* mime)
    {
        Resource r;
        r.data.resize ((size_t) size);
        std::memcpy (r.data.data(), data, (size_t) size);
        r.mimeType = mime;
        return r;
    }

    juce::WebBrowserComponent::Options buildOptions (SyreAudioProcessor& p)
    {
        using BO = juce::WebBrowserComponent::Options;
        auto options = BO{}
            .withNativeIntegrationEnabled()
            .withKeepPageLoadedWhenBrowserIsHidden()
            .withResourceProvider ([] (const juce::String& path) -> std::optional<Resource>
            {
                if (path == "/" || path == "/index.html" || path == "/ui.html")
                    return resource (BinaryData::ui_html, BinaryData::ui_htmlSize, "text/html");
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
            .withEventListener ("sy", [&p] (juce::var payload) { p.handleUiMessage (payload); });

       #if JUCE_WINDOWS
        const auto test = juce::SystemStats::getEnvironmentVariable ("SYRE_USER_DIR", {});
        const auto base = test.isNotEmpty() ? juce::File (test)
                        : juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Brokild").getChildFile ("Syre");
        const auto userData = base.getChildFile (juce::JUCEApplicationBase::isStandaloneApp() ? "WebView2-standalone" : "WebView2");
        userData.createDirectory();
        options = options.withBackend (BO::Backend::webview2)
                         .withWinWebView2Options (BO::WinWebView2{}
                             .withStatusBarDisabled()
                             .withBuiltInErrorPageDisabled()
                             .withBackgroundColour (PLATE)
                             .withUserDataFolder (userData));
       #endif
        return options;
    }
}

//==============================================================================
SyreAudioProcessorEditor::SyreAudioProcessorEditor (SyreAudioProcessor& p)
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

SyreAudioProcessorEditor::~SyreAudioProcessorEditor()
{
    processor.emitToUi = nullptr;
    processor.onUiWidth = nullptr;
    processor.uiClosed();
    processor.settings().setValue ("width", getWidth());
    processor.settings().saveIfNeeded();
}

//  while the page is on its way: the bare plate and the name
void SyreAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (PLATE);
    const auto b = getLocalBounds().toFloat();
    const float s = b.getWidth() / (float) W;
    if (webviewMissing)
    {
        g.setColour (BONE);
        g.setFont (juce::Font (juce::FontOptions ("Bahnschrift", 20.0f, juce::Font::plain)));
        g.drawText ("Syre needs the Microsoft WebView2 runtime", b.withHeight (b.getHeight() * 0.5f), juce::Justification::centredBottom, false);
        g.setFont (juce::Font (juce::FontOptions ("Bahnschrift", 14.0f, juce::Font::plain)));
        g.setColour (SOFT);
        g.drawText ("Install it from https://go.microsoft.com/fwlink/p/?LinkId=2124703 and open the plug-in again.",
                    b.withTrimmedTop (b.getHeight() * 0.5f + 12.0f).withHeight (24.0f), juce::Justification::centred, false);
        return;
    }
    if (revealed) return;
    const float in = juce::jlimit (0.0f, 1.0f, (float) ticks / 20.0f), y = b.getCentreY();
    g.setColour (BONE.withAlpha (0.9f * in));
    g.setFont (juce::Font (juce::FontOptions ("Palatino Linotype", 64.0f * s, juce::Font::plain)).withExtraKerningFactor (0.32f));
    g.drawText ("SYRE", b.withHeight (90.0f * s).withCentre ({ b.getCentreX() + 10.0f * s, y - 40.0f * s }), juce::Justification::centred, false);
    g.setColour (SOFT.withAlpha (0.55f * in));
    g.fillRect (juce::Rectangle<float> (b.getCentreX() - 150.0f * s * in, y + 14.0f * s, 300.0f * s * in, juce::jmax (1.0f, 1.2f * s)));
}

void SyreAudioProcessorEditor::resized()
{
    //  off-screen rather than hidden while it loads: a hidden browser is not sent the state it is waiting for
    if (browser != nullptr)
        browser->setBounds (revealed ? getLocalBounds() : getLocalBounds().withPosition (getWidth() + 32, 0));
    if (sized) processor.settings().setValue ("width", getWidth());
}

void SyreAudioProcessorEditor::timerCallback()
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
