#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class OrganDonorAudioProcessorEditor : public juce::AudioProcessorEditor,
                                        private juce::Timer
{
public:
    explicit OrganDonorAudioProcessorEditor (OrganDonorAudioProcessor&);
    ~OrganDonorAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void paintSplash (juce::Graphics&);

    OrganDonorAudioProcessor& processor;
    std::unique_ptr<juce::WebBrowserComponent> browser;

    bool uiRevealed = false;
    bool retried = false;
    bool webviewMissing = false;
    int  ticks = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OrganDonorAudioProcessorEditor)
};
