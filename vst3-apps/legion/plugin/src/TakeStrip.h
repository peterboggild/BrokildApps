#pragma once

// The strip under the panel in the standalone: open a take, play it round and
// round, save the result. Not in the plug-in.

#include <JuceHeader.h>

#include "Hull.h"
#include "PluginProcessor.h"

class TakeStrip : public juce::Component
{
public:
    explicit TakeStrip (LegionProcessor&);
    ~TakeStrip() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent& e) override { mouseDown (e); }
    void refresh();
    void open (const juce::File&);
    void toggle();

private:
    struct Saver : public juce::Thread
    {
        Saver() : juce::Thread ("Legion save") {}
        ~Saver() override { stopThread (20000); }
        void run() override;
        std::unique_ptr<LegionProcessor> with;
        juce::AudioBuffer<float> in;
        double rate = 0.0;
        juce::File to;
        juce::String error;
        std::atomic<double> done { 0.0 };
        std::atomic<bool> finished { false };
    };

    void choose();
    void save();
    void say (const juce::String&, bool bad = false);

    LegionProcessor& proc;
    juce::TextButton openKey { "OPEN TAKE" }, playKey { "PLAY" }, saveKey { "SAVE" };
    std::unique_ptr<juce::FileChooser> chooser;
    std::unique_ptr<Saver> saver;
    juce::Rectangle<int> wave;
    std::vector<float> shape;
    juce::String text; bool bad = false;
};
