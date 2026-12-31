#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class SyreAudioProcessorEditor : public juce::AudioProcessorEditor,
                                  private juce::Timer
{
public:
    explicit SyreAudioProcessorEditor (SyreAudioProcessor&);
    ~SyreAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    enum { W = 1400, H = 900 };         // the panel's own measure (GEO in ui.html)

private:
    void timerCallback() override;

    SyreAudioProcessor& processor;
    std::unique_ptr<juce::WebBrowserComponent> browser;
    juce::ComponentBoundsConstrainer shape;
    bool revealed = false, retried = false, webviewMissing = false, sized = false;
    int  ticks = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SyreAudioProcessorEditor)
};
