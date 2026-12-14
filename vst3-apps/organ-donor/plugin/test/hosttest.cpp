/*  ORGAN DONOR - the host harness.

    The REAL wrapper, in a host's own terms: parameters, buses, MIDI, state. No DAW, no audio device, no window.
    The bench proves the engine; this proves the thing a DAW actually loads.
    A DAW hands back JUCE's host-side wrapper parameters, whose paramID is empty, so names are matched, as a DAW shows. */
#include <JuceHeader.h>
#include "PluginProcessor.h"

static int checks = 0, fails = 0;
static void CHECK (bool ok, const juce::String& what)
{
    ++checks;
    if (! ok) { ++fails; std::printf ("  FAIL  %s\n", what.toRawUTF8()); }
}
static void say (const char* s) { std::printf ("-- %s\n", s); }

static float rmsOf (const juce::AudioBuffer<float>& b)
{
    double s = 0.0;
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int i = 0; i < b.getNumSamples(); ++i) { const double x = b.getSample (c, i); s += x * x; }
    return (float) std::sqrt (s / juce::jmax (1, b.getNumChannels() * b.getNumSamples()));
}

static float play (OrganDonorAudioProcessor& proc, int ch, int note, int blocks, int bs)
{
    juce::AudioBuffer<float> buf (2, bs);
    juce::MidiBuffer midi;
    midi.addEvent (juce::MidiMessage::noteOn (ch, note, (juce::uint8) 100), 0);
    float loud = 0.f;
    for (int i = 0; i < blocks; ++i) { proc.processBlock (buf, midi); midi.clear(); loud = juce::jmax (loud, rmsOf (buf)); }
    midi.addEvent (juce::MidiMessage::noteOff (ch, note), 0);
    proc.processBlock (buf, midi);
    return loud;
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    const double sr = 48000.0;
    const int    bs = 256;
    std::printf ("ORGAN DONOR host harness\n\n");

    OrganDonorAudioProcessor proc;
    proc.setPlayConfigDetails (0, 2, sr, bs);
    proc.prepareToPlay (sr, bs);

    say ("it is an instrument, with MIDI in and a stereo out");
    CHECK (proc.acceptsMidi(), "the plug-in does not accept MIDI");
    CHECK (! proc.producesMidi(), "the plug-in claims to produce MIDI");
    CHECK (proc.getTotalNumOutputChannels() == 2, "the output is not stereo");
    CHECK (proc.hasEditor(), "there is no editor");

    say ("every engine parameter reaches the host, by name");
    {
        juce::StringArray names;
        for (auto* p : proc.getParameters())
        {
            const auto n = p->getName (128);
            if (n.contains ("MIDI CC") || n == "Bypass") continue;
            names.add (n);
        }
        int missing = 0; juce::String first;
        for (int i = 0; i < od::NUM_PARAMS; ++i)
            if (! names.contains (juce::String (od::paramSpecs()[i].label))) { ++missing; if (first.isEmpty()) first = od::paramSpecs()[i].label; }
        std::printf ("     %d host parameters, %d from the table (%d of them PIPES), %d missing\n",
                     names.size(), od::NUM_PARAMS, od::NUM_PARAMS - od::firstPipeParam(), missing);
        CHECK (missing == 0, "parameters missing from the host list, first: " + first);
        int macros = 0;
        for (const auto& n : names) if (n.startsWith ("BWFX MACRO")) ++macros;
        CHECK (macros == 5, "there are not exactly five BWFX macros");
        //  no two parameters may share a name: a host lists them by name
        juce::StringArray seen; juce::String dup;
        for (const auto& n : names) { if (seen.contains (n) && dup.isEmpty()) dup = n; seen.add (n); }
        CHECK (dup.isEmpty(), "two parameters share the name " + dup);
    }

    say ("a drawbar and a choice set through the host read back in their own units");
    {
        proc.setParamById ("u4", 5.0f, false);
        proc.setParamById ("vib_mode", 2.0f, false);
        const float a = proc.apvts.getRawParameterValue ("u4")->load();
        const float b = proc.apvts.getRawParameterValue ("vib_mode")->load();
        std::printf ("     UPPER 4' set 5, read %.2f   VIBRATO set V3 (2), read %.2f\n", a, b);
        CHECK (std::abs (a - 5.0f) < 0.01f, "a drawbar did not read back");
        CHECK (std::abs (b - 2.0f) < 0.01f, "a choice did not read back");
        proc.setParamById ("u4", 0.0f, false);
        proc.setParamById ("vib_mode", 5.0f, false);
    }

    say ("silence in, silence out - a fresh instance must not sound");
    {
        juce::AudioBuffer<float> buf (2, bs);
        juce::MidiBuffer midi;
        for (int i = 0; i < 8; ++i) proc.processBlock (buf, midi);
        CHECK (rmsOf (buf) < 1.0e-6f, "a fresh instance makes sound with no MIDI");
    }

    say ("each manual answers on its own channel (1 upper, 2 lower, 3 pedal)");
    {
        const float u = play (proc, 1, 60, 40, bs), l = play (proc, 2, 60, 40, bs), p = play (proc, 3, 36, 40, bs);
        std::printf ("     upper %.4f  lower %.4f  pedal %.4f\n", u, l, p);
        CHECK (u > 1e-3f && l > 1e-3f && p > 1e-3f, "a manual made no sound on its channel");
    }

    say ("every organ sounds");
    for (int o = 0; o < 4; ++o)
    {
        proc.setParamById ("organ", (float) o, false);
        juce::AudioBuffer<float> buf (2, bs); juce::MidiBuffer midi;
        proc.processBlock (buf, midi);
        const float r = play (proc, 1, 60, 60, bs);
        std::printf ("     organ %d: %.4f\n", o, r);
        CHECK (r > 1e-3f, "organ " + juce::String (o) + " made no sound");
        midi.addEvent (juce::MidiMessage::allNotesOff (1), 0);
        proc.processBlock (buf, midi);
    }
    proc.setParamById ("organ", 0.0f, false);

    say ("all notes off stops everything");
    {
        juce::AudioBuffer<float> buf (2, bs); juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100), 0);
        midi.addEvent (juce::MidiMessage::noteOn (1, 55, (juce::uint8) 100), 0);
        for (int i = 0; i < 20; ++i) { proc.processBlock (buf, midi); midi.clear(); }
        midi.addEvent (juce::MidiMessage::allNotesOff (1), 0);
        proc.processBlock (buf, midi); midi.clear();
        for (int i = 0; i < 600; ++i) proc.processBlock (buf, midi);
        std::printf ("     after all-notes-off rms %.7f\n", rmsOf (buf));
        CHECK (rmsOf (buf) < 1.0e-4f, "the plug-in kept sounding after all notes off");
    }

    say ("every factory program loads and is named");
    {
        CHECK (proc.getNumPrograms() == od::numFactory(), "the program count is not the factory bank");
        int unnamed = 0;
        for (int i = 0; i < proc.getNumPrograms(); ++i) { proc.setCurrentProgram (i); if (proc.getProgramName (i).isEmpty()) ++unnamed; }
        CHECK (unnamed == 0, "some factory programs have no name");
        proc.setCurrentProgram (0);
    }

    say ("the state round-trips");
    {
        proc.setParamById ("u5", 6.0f, false);
        proc.setParamById ("drive", 0.42f, false);
        juce::MemoryBlock mb;
        proc.getStateInformation (mb);
        proc.setParamById ("u5", 0.0f, false);
        proc.setParamById ("drive", 0.9f, false);
        proc.setStateInformation (mb.getData(), (int) mb.getSize());
        const float a = proc.apvts.getRawParameterValue ("u5")->load();
        const float b = proc.apvts.getRawParameterValue ("drive")->load();
        std::printf ("     restored UPPER 2 2/3' %.2f (6)   DRIVE %.3f (0.420)\n", a, b);
        CHECK (std::abs (a - 6.0f) < 0.01f && std::abs (b - 0.42f) < 0.01f, "the state did not survive a round trip");
    }

    std::printf ("\n%d checks, %d failed - %s\n", checks, fails, fails ? "FAILURES" : "ALL CLEAR");
    return fails ? 1 : 0;
}
