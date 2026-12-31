#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class PocketAudioProcessorEditor : public juce::AudioProcessorEditor,
                                  private juce::Timer
{
public:
    explicit PocketAudioProcessorEditor (PocketAudioProcessor&);
    ~PocketAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    enum { W = 1400, H = 960 };         // the panel's own measure (GEO in ui.html)

private:
    void timerCallback() override;

    PocketAudioProcessor& processor;
    std::unique_ptr<juce::WebBrowserComponent> browser;
    juce::ComponentBoundsConstrainer shape;
    bool revealed = false, retried = false, webviewMissing = false;
    int  ticks = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PocketAudioProcessorEditor)
};
