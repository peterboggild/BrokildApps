#include "PluginEditor.h"
#include "BinaryData.h"

namespace
{
    juce::WebBrowserComponent::Resource uiResource()
    {
        juce::WebBrowserComponent::Resource r;
        r.data.resize ((size_t) BinaryData::ui_htmlSize);
        std::memcpy (r.data.data(), BinaryData::ui_html, (size_t) BinaryData::ui_htmlSize);
        r.mimeType = "text/html";
        return r;
    }

    juce::WebBrowserComponent::Resource bwfxResource()
    {
        juce::WebBrowserComponent::Resource r;
        r.data.resize ((size_t) BinaryData::bwfxrack_jsSize);
        std::memcpy (r.data.data(), BinaryData::bwfxrack_js, (size_t) BinaryData::bwfxrack_jsSize);
        r.mimeType = "application/javascript";
        return r;
    }

    juce::WebBrowserComponent::Options buildOptions (OrganDonorAudioProcessor& p)
    {
        using BO = juce::WebBrowserComponent::Options;
        auto options = BO{}
            .withNativeIntegrationEnabled()
            .withKeepPageLoadedWhenBrowserIsHidden()
            .withResourceProvider ([] (const juce::String& path) -> std::optional<juce::WebBrowserComponent::Resource>
            {
                if (path == "/" || path == "/index.html" || path == "/ui.html") return uiResource();
                if (path == "/bwfx-rack.js") return bwfxResource();
                //  the panel's decals (Source/ui/decals/*.png), looked up by their own file name
                if (path.startsWith ("/decals/"))
                {
                    const auto file = path.fromLastOccurrenceOf ("/", false, false);
                    for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
                        if (file == BinaryData::originalFilenames[i])
                        {
                            int size = 0;
                            if (const char* data = BinaryData::getNamedResource (BinaryData::namedResourceList[i], size))
                            {
                                juce::WebBrowserComponent::Resource r;
                                r.data.resize ((size_t) size);
                                std::memcpy (r.data.data(), data, (size_t) size);
                                r.mimeType = "image/png";
                                return r;
                            }
                        }
                }
                return std::nullopt;
            })
            .withEventListener ("od", [&p] (juce::var payload) { p.handleUiMessage (payload); });

       #if JUCE_WINDOWS
        //  A stale msedgewebview2 holding the shared profile is one way to get
        //  Internet Explorer's error page instead of a panel, so the standalone
        //  keeps its own.
        const bool standalone = juce::JUCEApplicationBase::isStandaloneApp();
        auto userData = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                            .getChildFile ("Brokild").getChildFile ("OrganDonor")
                            .getChildFile (standalone ? "WebView2-standalone" : "WebView2");
        userData.createDirectory();
        options = options.withBackend (BO::Backend::webview2)
                         .withWinWebView2Options (BO::WinWebView2{}
                             .withStatusBarDisabled()
                             .withBuiltInErrorPageDisabled()
                             .withBackgroundColour (juce::Colour (0xff0c1414))
                             .withUserDataFolder (userData));
       #endif
        return options;
    }
}

//==============================================================================
OrganDonorAudioProcessorEditor::OrganDonorAudioProcessorEditor (OrganDonorAudioProcessor& p)
    : juce::AudioProcessorEditor (&p), processor (p)
{
   #if JUCE_WINDOWS
    /*  Peter's work PC showed Internet Explorer's "navigation cancelled" page
        because the WebView2 runtime was not there.  Say so, with the link,
        instead of showing a page nobody can read.                          */
    webviewMissing = juce::WebBrowserComponent::areOptionsSupported (buildOptions (p)) == false;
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

    setResizable (true, true);
    //  the console needs its width: below this the drawbars and stops would clip
    setResizeLimits (1100, 720, 3600, 2400);
    setSize (1360, 860);
    startTimerHz (30);
}

OrganDonorAudioProcessorEditor::~OrganDonorAudioProcessorEditor()
{
    processor.emitToUi = nullptr;
}

/*  The wait before the page arrives.  WebView2 paints its own background only
    once its controller exists - which is after this - so the editor paints
    the wait itself: a funnel drawn in wireframe, turning.                  */
void OrganDonorAudioProcessorEditor::paintSplash (juce::Graphics& g)
{
    //  The wait before the page arrives (WebView2 paints only once its controller exists): a heart monitor,
    //  the organ donor's pulse, drawn on the theatre's green.
    auto b = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff0c1414));
    g.fillRect (b);
    const float t = (float) ticks / 30.0f;
    const float cy = b.getCentreY() + 20.0f, w = b.getWidth();
    juce::Path p;
    const float period = w * 0.34f, sweep = std::fmod (t * w * 0.42f, w);
    for (float x = 0; x <= w; x += 2.0f)
    {
        const float u = std::fmod (x, period) / period;
        float y = 0;
        if (u > 0.40f && u < 0.44f)      y = -60.0f * std::sin ((u - 0.40f) / 0.04f * 3.14159f);   // R
        else if (u > 0.44f && u < 0.47f) y = 22.0f * std::sin ((u - 0.44f) / 0.03f * 3.14159f);    // S
        else if (u > 0.55f && u < 0.66f) y = -14.0f * std::sin ((u - 0.55f) / 0.11f * 3.14159f);   // T
        else if (u > 0.30f && u < 0.36f) y = -7.0f * std::sin ((u - 0.30f) / 0.06f * 3.14159f);    // P
        if (x == 0) p.startNewSubPath (x, cy + y); else p.lineTo (x, cy + y);
    }
    g.setColour (juce::Colour (0xff2fd8a0).withAlpha (0.18f));
    g.strokePath (p, juce::PathStrokeType (1.2f));
    g.saveState();
    g.reduceClipRegion (juce::Rectangle<int> ((int) (sweep - w * 0.35f), 0, (int) (w * 0.35f), getHeight()));
    g.setColour (juce::Colour (0xff2fd8a0));
    g.strokePath (p, juce::PathStrokeType (2.0f));
    g.restoreState();

    g.setFont (juce::Font (juce::FontOptions ("Segoe UI", juce::jlimit (22.0f, 40.0f, w * 0.026f), juce::Font::bold)));
    g.setColour (juce::Colour (0xffe9f2ee));
    g.drawText ("ORGAN DONOR", getLocalBounds().withTrimmedTop ((int) (cy - 150)).withHeight (46), juce::Justification::centred, false);
    g.setFont (juce::Font (juce::FontOptions ("Segoe UI", 11.0f, juce::Font::plain)));
    g.setColour (juce::Colour (0xffb23a3a));
    g.drawText ("PREPARING THE THEATRE", getLocalBounds().withTrimmedTop ((int) (cy - 104)).withHeight (20), juce::Justification::centred, false);
   #ifdef OD_BUILD_ID
    g.setFont (juce::Font (juce::FontOptions (9.0f)));
    g.setColour (juce::Colour (0xff5c6e6a));
    g.drawText ("BROKILD  -  BUILD " + juce::String (OD_BUILD_ID),
                getLocalBounds().withTrimmedTop (getHeight() - 26).withHeight (18), juce::Justification::centred, false);
   #endif
}

void OrganDonorAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff0c1414));

    if (webviewMissing)
    {
        g.setColour (juce::Colour (0xffe8eef6));
        g.setFont (juce::Font (juce::FontOptions (20.0f, juce::Font::bold)));
        g.drawText ("ORGAN DONOR needs the Microsoft WebView2 runtime",
                    getLocalBounds().withHeight (getHeight() / 2), juce::Justification::centred, false);
        g.setFont (juce::Font (juce::FontOptions (13.0f)));
        g.setColour (juce::Colour (0xff9fb0c2));
        g.drawText ("Install it from  https://go.microsoft.com/fwlink/p/?LinkId=2124703  and reopen the plug-in.",
                    getLocalBounds().withTrimmedTop (getHeight() / 2).withHeight (30),
                    juce::Justification::centred, false);
        return;
    }
    if (! uiRevealed) paintSplash (g);
}

void OrganDonorAudioProcessorEditor::resized()
{
    //  OFF-SCREEN, never setVisible(false): emitEventIfBrowserIsVisible tests
    //  isVisible(), so hiding the browser cuts the page off from the very
    //  state it is waiting for.
    if (browser != nullptr)
        browser->setBounds (uiRevealed ? getLocalBounds()
                                       : getLocalBounds().withPosition (getWidth() + 32, 0));
}

void OrganDonorAudioProcessorEditor::timerCallback()
{
    if (webviewMissing) return;
    if (! uiRevealed)
    {
        ++ticks;
        if (! processor.uiHasState.load() && ticks == 240 && ! retried)
        {
            retried = true;
            if (browser != nullptr) browser->goToURL (juce::WebBrowserComponent::getResourceProviderRoot());
        }
        if (processor.uiHasState.load() || ticks > (retried ? 480 : 240))
        {
            uiRevealed = true;
            resized();
        }
        repaint();
    }
}
