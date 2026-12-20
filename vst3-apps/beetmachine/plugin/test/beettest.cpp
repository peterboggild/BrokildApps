/*  beettest - Beetmachine's bench. Drives the processor with no host.

    Every claim the design makes is measured here, and each check is built so
    it CAN fail: routing is proven by energy landing on one output pair and not
    the others, chokes against the same render without the choking hit,
    alignment against each drum rendered on its own.                         */

#include <JuceHeader.h>
#include "../src/BeetProcessor.h"
#include "../../../kickstart/plugin/src/PluginProcessor.h"
#include "../../../snare-tactics/plugin/src/PluginProcessor.h"
#include "../../../hats-off/plugin/src/PluginProcessor.h"
#include "../../../atom/plugin/src/PluginProcessor.h"

static int fails = 0, checks = 0;
static void check (bool ok, const juce::String& what, const juce::String& detail = {})
{
    ++checks;
    if (! ok) ++fails;
    std::printf ("  %s  %s%s\n", ok ? "ok  " : "FAIL", what.toRawUTF8(),
                 detail.isEmpty() ? "" : ("   [" + detail + "]").toRawUTF8());
}

constexpr double SR = 48000.0;
constexpr int BS = 256;

struct Note { double t; int note; float vel; };

//  Renders `seconds` of audio. Returns all channels: 0-1 main, 2+2s .. aux s.
static juce::AudioBuffer<float> render (BeetProcessor& p, const std::vector<Note>& notes, double seconds)
{
    const int total = (int) (seconds * SR);
    const int chans = p.getTotalNumOutputChannels();
    juce::AudioBuffer<float> outAll (chans, total);
    outAll.clear();
    juce::AudioBuffer<float> block (chans, BS);
    for (int pos = 0; pos < total; pos += BS)
    {
        const int n = juce::jmin (BS, total - pos);
        juce::AudioBuffer<float> b (block.getArrayOfWritePointers(), chans, n);
        juce::MidiBuffer midi;
        for (const auto& nt : notes)
        {
            const int at = (int) (nt.t * SR);
            if (at >= pos && at < pos + n) midi.addEvent (juce::MidiMessage::noteOn (1, nt.note, nt.vel), at - pos);
        }
        p.processBlock (b, midi);
        for (int c = 0; c < chans; ++c) outAll.copyFrom (c, pos, b, c, 0, n);
    }
    return outAll;
}

static std::unique_ptr<BeetProcessor> fresh (bool aux)
{
    auto p = std::make_unique<BeetProcessor>();
    if (aux) p->enableAllBuses();
    p->setRateAndBufferSizeDetails (SR, BS);
    p->prepareToPlay (SR, BS);
    return p;
}

static double energy (const juce::AudioBuffer<float>& b, int ch, int from, int to)
{
    double e = 0;
    to = juce::jmin (to, b.getNumSamples());
    for (int c = ch; c < ch + 2; ++c)
    {
        auto* x = b.getReadPointer (c);
        for (int i = juce::jmax (0, from); i < to; ++i) e += (double) x[i] * x[i];
    }
    return e;
}
static int onset (const juce::AudioBuffer<float>& b, int ch, float thr)
{
    for (int i = 0; i < b.getNumSamples(); ++i)
        if (std::abs (b.getSample (ch, i)) > thr || std::abs (b.getSample (ch + 1, i)) > thr) return i;
    return -1;
}
//  level 0 dB and pan centre on one slot, so a check about timing measures timing
static void neutral (BeetProcessor& p, int s)
{
    p.apvts.getParameter ("s" + juce::String (s + 1) + "_level")->setValueNotifyingHost (p.apvts.getParameter ("s" + juce::String (s + 1) + "_level")->convertTo0to1 (0.0f));
    p.apvts.getParameter ("s" + juce::String (s + 1) + "_pan")->setValueNotifyingHost (0.5f);
}

//  pick a drum preset by NAME (a kit's open hat may be short; the choke checks
//  need something that is still ringing when the choke lands)
static void presetByName (BeetProcessor& p, int s, const juce::String& name)
{
    if (auto* d = p.slotProcessor (s))
        for (int i = 0; i < d->getNumPrograms(); ++i)
            if (d->getProgramName (i) == name) { p.setSlotPreset (s, i); return; }
    std::printf ("  (no preset named %s)\n", name.toRawUTF8());
}

static juce::String db (double ratio) { return juce::String (10.0 * std::log10 (juce::jmax (1e-30, ratio)), 1) + " dB"; }

int main()
{
    std::setvbuf (stdout, nullptr, _IONBF, 0);    // a crash must not eat the output
    juce::ScopedJuceInitialiser_GUI gui;
    std::printf ("\nBEETMACHINE bench\n\n");

    //  --- kits ---------------------------------------------------------------
    {
        auto p = fresh (false);
        std::printf ("kits\n");
        check (p->slotType (0) == beet::KICK && p->slotType (2) == beet::SNARE && p->slotType (4) == beet::HATS
               && p->slotType (7) == beet::HATS, "a fresh instance is a whole kit in the convention (kicks 1-2, snares 3-4, metal 5-8)");
        juce::StringArray missing;
        for (int k = 0; k < beet::numKits(); ++k) { p->loadKit (k); missing.addArray (p->missingPresets); }
        check (missing.isEmpty(), "every kit's presets exist by name in their drum (" + juce::String (beet::numKits()) + " kits)", missing.joinIntoString ("; "));
        bool allChoked = true;
        juce::StringArray unchoked;
        for (int k = 0; k < beet::numKits(); ++k)
        {
            p->loadKit (k);
            if ((p->slotChokedBy (5) & (1u << 4)) == 0) { allChoked = false; unchoked.add (beet::kit (k).name); }
        }
        check (allChoked, "in every kit the open hat (slot 6) is choked by the closed hat (slot 5)", unchoked.joinIntoString (", "));
        check (beet::numKits() == 29, "29 kits (24, since 261215.1 three with ATom toms, since 261216.1 FREDEDRUMS, since 261220 FREDEDRUMS V2)", juce::String (beet::numKits()));

        //  a kit's tweaks land on the drum, in real units, after its preset
        auto realValue = [] (juce::AudioProcessor* d, const juce::String& id) -> float {
            for (auto* prm : d->getParameters())
                if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (prm))
                    if (r->getParameterID() == id) return r->convertFrom0to1 (r->getValue());
            return -1.0e9f; };
        int bm = -1;
        for (int k = 0; k < beet::numKits(); ++k) if (juce::String (beet::kit (k).name) == "BLACK METAL") bm = k;
        check (bm >= 0, "the BLACK METAL kit exists");
        if (bm >= 0)
        {
            p->loadKit (bm);
            const float d0 = realValue (p->slotProcessor (0), "decay"), c0 = realValue (p->slotProcessor (0), "click");
            const float pt0 = realValue (p->slotProcessor (0), "pitch"), pt1 = realValue (p->slotProcessor (1), "pitch");
            check (std::abs (d0 - 150.0f) < 1.0f && std::abs (c0 - 0.9f) < 0.01f,
                   "a kit's tweaks land on the drum after its preset (BLACK METAL kick: decay 150 ms, click 0.9)",
                   juce::String (d0, 1) + " ms, " + juce::String (c0, 2));
            check (std::abs (pt0 - 62.0f) < 0.5f && std::abs (pt1 - 61.0f) < 0.5f,
                   "and its two kicks are the two feet: the same drum a hair apart in tune",
                   juce::String (pt0, 1) + " / " + juce::String (pt1, 1) + " Hz");
            p->loadKit (0);
            check (std::abs (realValue (p->slotProcessor (0), "decay") - 380.0f) < 1.0f,
                   "and the next kit starts from its own preset, not from the tweaked drum");
        }

        //  every rack a kit carries must PARSE into the rack as written: a module
        //  or parameter id the rack does not know would be dropped in silence
        const std::string emptyRack = bwfx::Rack().toJson();
        juce::StringArray rackFaults;
        int withRack = 0;
        for (int k = 0; k < beet::numKits(); ++k)
        {
            p->loadKit (k);
            const auto& kit = beet::kit (k);
            if (kit.rack == nullptr)
            {
                if (p->rack().toJson() != emptyRack) rackFaults.add (juce::String (kit.name) + ": not empty");
                continue;
            }
            ++withRack;
            auto v = juce::JSON::parse (juce::String (kit.rack));
            auto* mods = v.getProperty ("modules", {}).getDynamicObject();
            if (mods == nullptr) { rackFaults.add (juce::String (kit.name) + ": no modules"); continue; }
            for (auto& m : mods->getProperties())
            {
                int t = -1;
                for (int i = 0; i < bwfx::numModuleTypes(); ++i)
                    if (m.name.toString() == bwfx::moduleDescriptor (i).id) t = i;
                if (t < 0 || ! p->rack().getEnabled (t)) { rackFaults.add (juce::String (kit.name) + ": " + m.name.toString()); continue; }
                const auto& d = bwfx::moduleDescriptor (t);
                if (auto* ps = m.value.getProperty ("p", {}).getDynamicObject())
                    for (auto& q : ps->getProperties())
                    {
                        int pi = -1;
                        for (int i = 0; i < d.numParams; ++i) if (q.name.toString() == d.params[i].id) pi = i;
                        const float want = (float) q.value;
                        if (pi < 0 || std::abs (p->rack().getParam (t, pi) - want) > 1e-3f)
                            rackFaults.add (juce::String (kit.name) + ": " + m.name.toString() + "." + q.name.toString());
                    }
            }
        }
        check (rackFaults.isEmpty() && withRack >= 12,
               "every kit rack lands as written (" + juce::String (withRack) + " kits carry one), and a kit without one loads the empty rack",
               rackFaults.joinIntoString ("; "));
        p->loadKit (0);
    }

    //  --- YOUR KITS (DRUMS-BUGLIST 9, 261220): SAVE KIT writes the whole kit; loading it gives it back, but keeps
    //  the player's notes, note map and master level, as a factory kit does
    {
        std::printf ("\nyour kits\n");
        auto a = fresh (false);
        a->loadKit (beet::numKits() - 1);
        a->setSlotOut (4, beet::OUT_BOTH);
        a->setSlotChokedBy (6, 0b00000011u);
        if (auto* prm = a->apvts.getParameter ("s2_level")) prm->setValueNotifyingHost (0.3f);
        if (auto* d = a->slotProcessor (0)) if (auto* prm = d->getParameters()[2]) prm->setValueNotifyingHost (0.123f);
        a->rack().fromJson (R"({"modules":{"reverb":{"on":1,"p":{"mix":14}}}})");
        const auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("beettest-kit.beetkit");
        f.deleteFile();
        check (a->saveKitFile (f) && f.existsAsFile(), "SAVE KIT writes a kit file");

        auto b = fresh (false);
        b->loadKit (0);
        b->setSlotNote (3, 50);
        if (auto* prm = b->apvts.getParameter ("master")) prm->setValueNotifyingHost (0.7f);
        const float masterBefore = b->apvts.getParameter ("master")->getValue();
        check (b->loadKitFile (f), "the kit file loads");
        bool same = true; juce::String diff;
        for (int s = 0; s < beet::NUM_SLOTS; ++s)
        {
            if (a->slotType (s) != b->slotType (s)) { same = false; diff << "type" << s << " "; }
            if (a->slotOut (s) != b->slotOut (s)) { same = false; diff << "out" << s << " "; }
            if (a->slotChokedBy (s) != b->slotChokedBy (s)) { same = false; diff << "choke" << s << " "; }
            if (a->slotProcessor (s) != nullptr && b->slotProcessor (s) != nullptr)
            {
                juce::MemoryBlock ma, mb2; a->slotProcessor (s)->getStateInformation (ma); b->slotProcessor (s)->getStateInformation (mb2);
                if (! (ma == mb2)) { same = false; diff << "drum" << s << " "; }
            }
        }
        if (std::abs (a->apvts.getParameter ("s2_level")->getValue() - b->apvts.getParameter ("s2_level")->getValue()) > 1e-6f) { same = false; diff << "level "; }
        if (a->rack().toJson() != b->rack().toJson()) { same = false; diff << "rack "; }
        if (std::abs (a->kitTrimDb() - b->kitTrimDb()) > 1e-6f) { same = false; diff << "trim "; }
        check (same, "the loaded kit is the saved one: drums and their state, levels, outputs, chokes, rack, trim", diff);
        check (b->slotNote (3) == 50 && std::abs (b->apvts.getParameter ("master")->getValue() - masterBefore) < 1e-6f,
               "loading a kit keeps the player's notes and master level");
        check (b->userKitName() == "beettest-kit", "the kit is known by its name afterwards", b->userKitName());
        juce::MemoryBlock st; b->getStateInformation (st);
        auto c = fresh (false); c->setStateInformation (st.getData(), (int) st.getSize());
        check (c->userKitName() == "beettest-kit", "and a project remembers which kit of yours it is");
        f.deleteFile();
    }

    //  --- headroom (DRUMS-BUGLIST 6) -------------------------------------------
    //  Every kit, at the DEFAULT master, playing a busy groove with all eight
    //  slots at full velocity: two bars at 120 BPM, kicks on the beats and the
    //  offbeat 16ths, snares on 2 and 4 with ghosts, closed hats on the 8ths (the
    //  open hat on the last offbeat, never with the closed one), a ride on the
    //  beats and a crash on the one. The main mix must stay under full scale.
    {
        std::printf ("\nheadroom\n");
        std::vector<Note> g;
        const double q = 0.5;                                    // a beat at 120 BPM
        for (int bar = 0; bar < 2; ++bar)
            for (int b = 0; b < 4; ++b)
            {
                const double t = 0.02 + (bar * 4 + b) * q;
                g.push_back ({ t, beet::C1_ROW[0], 1.0f });                          // kick
                g.push_back ({ t + 0.75 * q, beet::C1_ROW[1], 1.0f });               // second kick
                if (b == 1 || b == 3) g.push_back ({ t, beet::C1_ROW[2], 1.0f });    // snare
                g.push_back ({ t + 0.25 * q, beet::C1_ROW[3], 1.0f });               // ghost
                g.push_back ({ t, beet::C1_ROW[4], 1.0f });                          // closed hat
                if (b == 3) g.push_back ({ t + 0.5 * q, beet::C1_ROW[5], 1.0f });    // open hat
                else        g.push_back ({ t + 0.5 * q, beet::C1_ROW[4], 1.0f });
                g.push_back ({ t, beet::C1_ROW[6], 1.0f });                          // ride
                if (b == 0) g.push_back ({ t, beet::C1_ROW[7], 1.0f });              // crash
                if (b == 2) g.push_back ({ t, beet::C1_ROW[8], 1.0f });              // slot 9, in the kits that use it
            }
        double worst = 0.0, quietest = 1.0e9; juce::String worstKit, quietKit, table;
        for (int k = 0; k < beet::numKits(); ++k)
        {
            auto p = fresh (false);
            p->loadKit (k);
            auto out = render (*p, g, 4.5);
            double pk = 0.0;
            for (int c = 0; c < 2; ++c) pk = juce::jmax (pk, (double) out.getMagnitude (c, 0, out.getNumSamples()));
            const double dbfs = 20.0 * std::log10 (juce::jmax (1.0e-9, pk));
            table << beet::kit (k).name << " " << juce::String (dbfs, 1) << "  ";
            if (pk > worst) { worst = pk; worstKit = beet::kit (k).name; }
            if (pk < quietest) { quietest = pk; quietKit = beet::kit (k).name; }
        }
        std::printf ("  %s\n", table.toRawUTF8());
        const double wDb = 20.0 * std::log10 (worst), qDb = 20.0 * std::log10 (quietest);
        check (worst < 1.0, "every kit's busiest groove stays under full scale at the default master (worst "
               + worstKit + " " + juce::String (wDb, 1) + " dBFS)");
        check (wDb < -0.7 && qDb > -1.3, "and the kits are level-matched: all peak at -1 dBFS within 0.3 dB",
               "loudest " + worstKit + " " + juce::String (wDb, 2) + ", quietest " + quietKit + " " + juce::String (qDb, 2));

        //  the trim is saved with the project, and a project from before it existed
        //  plays at 0 dB exactly as it did
        auto a = fresh (false);
        a->loadKit (0);
        juce::MemoryBlock mb;
        a->getStateInformation (mb);
        auto b = fresh (false);
        b->loadKit (5);
        b->setStateInformation (mb.getData(), (int) mb.getSize());
        auto xml = juce::AudioProcessor::getXmlFromBinary (mb.getData(), (int) mb.getSize());
        xml->removeAttribute ("kitTrimDb");
        juce::MemoryBlock old;
        juce::AudioProcessor::copyXmlToBinary (*xml, old);
        auto c = fresh (false);
        c->setStateInformation (old.getData(), (int) old.getSize());
        check (std::abs (b->kitTrimDb() - beet::kitTrimDb (0)) < 1e-6f && c->kitTrimDb() == 0.0f
               && ! b->apvts.state.hasProperty ("kitTrimDb"),
               "the trim rides with the project; one saved before it existed plays at 0 dB");
    }

    //  --- latency / alignment ------------------------------------------------
    std::printf ("\nalignment\n");
    int maxLat = 0;
    {
        auto p = fresh (true);
        maxLat = p->alignedLatency();
        std::printf ("  latency: kick %d  snare %d  hats %d  tom %d  -> reported %d samples\n",
                     p->typeLatency (beet::KICK), p->typeLatency (beet::SNARE), p->typeLatency (beet::HATS),
                     p->typeLatency (beet::TOM), maxLat);
        check (p->getLatencySamples() == maxLat, "the host is told the aligned latency");

        //  each drum type's onset inside Beetmachine must be its onset alone
        //  plus exactly what alignment adds
        for (int t = beet::KICK; t < beet::NUM_TYPES; ++t)
        {
            std::unique_ptr<juce::AudioProcessor> solo;
            if (t == beet::KICK)  solo = std::make_unique<KickstartProcessor>();
            if (t == beet::SNARE) solo = std::make_unique<SnareTacticsProcessor>();
            if (t == beet::HATS)  solo = std::make_unique<HatsOffProcessor>();
            if (t == beet::TOM)   solo = std::make_unique<ATomProcessor>();
            solo->setCurrentProgram (1);
            solo->setPlayConfigDetails (0, 2, SR, BS);
            solo->prepareToPlay (SR, BS);
            juce::AudioBuffer<float> a (2, (int) SR / 2); a.clear();
            for (int pos = 0; pos < a.getNumSamples(); pos += BS)
            {
                juce::AudioBuffer<float> v (a.getArrayOfWritePointers(), 2, pos, juce::jmin (BS, a.getNumSamples() - pos));
                juce::MidiBuffer m;
                if (pos == 0) m.addEvent (juce::MidiMessage::noteOn (1, beet::neutralNote (t, t == beet::KICK ? 2 : 1), 0.85f), 0);   // the drums default to GM KIT
                solo->processBlock (v, m);
            }
            const int alone = onset (a, 0, 1.0e-4f);

            const int slot = t == beet::KICK ? 0 : t == beet::SNARE ? 2 : t == beet::HATS ? 4 : 6;
            auto q = fresh (true);
            if (t == beet::TOM) q->setSlotType (slot, beet::TOM);   // no tom in the default kit
            for (int s = 0; s < beet::NUM_SLOTS; ++s) q->setSlotOut (s, beet::OUT_OWN);
            q->setSlotPreset (slot, 1);
            neutral (*q, slot);                // level 0 dB, centre: the check is about TIME, not level
            auto out = render (*q, { { 0.0, beet::C1_ROW[slot], 0.85f } }, 0.5);
            const int inBeet = onset (out, 2 + 2 * slot, 1.0e-4f);
            const int expect = alone + (maxLat - q->typeLatency (t));
            check (inBeet == expect, juce::String (beet::typeShort (t)) + ": onset lands where alignment puts it",
                   "alone " + juce::String (alone) + ", in Beetmachine " + juce::String (inBeet) + ", expected " + juce::String (expect));
        }
    }

    //  --- note maps and routing ----------------------------------------------
    std::printf ("\nnotes and routing\n");
    for (int map = 0; map < 2; ++map)
    {
        const int* row = map == 0 ? beet::C1_ROW : beet::GM_ROW;
        bool allRight = true; juce::String bad;
        for (int s = 0; s < beet::NUM_SLOTS; ++s)
        {
            auto p = fresh (true);
            if (p->slotType (s) == beet::EMPTY) { p->setSlotType (s, beet::HATS); p->setSlotPreset (s, 3); }   // slot 9
            p->setNoteMap (map == 0 ? BeetProcessor::MAP_C1 : BeetProcessor::MAP_GM);
            for (int i = 0; i < beet::NUM_SLOTS; ++i) p->setSlotOut (i, beet::OUT_OWN);
            auto out = render (*p, { { 0.01, row[s], 0.9f } }, 0.4);
            const double mine = energy (out, 2 + 2 * s, 0, out.getNumSamples());
            double others = energy (out, 0, 0, out.getNumSamples());
            for (int i = 0; i < beet::NUM_SLOTS; ++i) if (i != s) others += energy (out, 2 + 2 * i, 0, out.getNumSamples());
            if (! (mine > 1e-3 && others == 0.0)) { allRight = false; bad << "slot " << (s + 1) << " (note " << row[s] << ") "; }
        }
        check (allRight, juce::String (map == 0 ? "C1 row" : "GM row") + ": each note plays its slot, on that slot's own output only", bad);
    }
    {
        //  260926.8: the row moved from C3 (60) to C1 (36), where drum MIDI lives
        auto p = fresh (true);
        check (p->slotNote (0) == 36 && p->slotNote (7) == 43 && p->noteMap() == BeetProcessor::MAP_C1,
               "a fresh instance sits on C1 (MIDI 36) to G1 (43)");
        //  ...and a project saved on the OLD row must keep its notes, or every
        //  clip recorded against it would go silent or hit the wrong drum
        auto old = fresh (true);
        for (int s = 0; s < beet::NUM_SLOTS; ++s) old->setSlotNote (s, 60 + s);
        juce::MemoryBlock mb;
        old->getStateInformation (mb);
        auto back = fresh (true);
        back->setStateInformation (mb.getData(), (int) mb.getSize());
        for (int i = 0; i < beet::NUM_SLOTS; ++i) back->setSlotOut (i, beet::OUT_OWN);
        auto out = render (*back, { { 0.01, 60, 0.9f } }, 0.3);
        check (back->slotNote (0) == 60 && back->slotNote (7) == 67 && back->noteMap() == BeetProcessor::MAP_CUSTOM
               && energy (out, 2, 0, out.getNumSamples()) > 1e-3,
               "a project saved on the old C3 row keeps its notes (60-67 still play, the map reads CUSTOM)");
    }
    {
        auto p = fresh (true);
        for (int i = 0; i < beet::NUM_SLOTS; ++i) p->setSlotOut (i, beet::OUT_OWN);
        p->setSlotNote (2, beet::C1_ROW[0]);                                   // slot 3 now shares slot 1's note
        auto out = render (*p, { { 0.01, beet::C1_ROW[0], 0.9f } }, 0.3);
        check (energy (out, 2, 0, out.getNumSamples()) > 1e-3 && energy (out, 6, 0, out.getNumSamples()) > 1e-3,
               "two slots on one note layer (both sound)");
        check (p->noteMap() == BeetProcessor::MAP_CUSTOM, "an edited note makes the map read CUSTOM");
    }
    {
        //  OWN with the host having left the pair switched off falls back to the mix
        auto p = fresh (false);
        for (int i = 0; i < beet::NUM_SLOTS; ++i) p->setSlotOut (i, beet::OUT_OWN);
        auto out = render (*p, { { 0.01, beet::C1_ROW[0], 0.9f } }, 0.3);
        check (energy (out, 0, 0, out.getNumSamples()) > 1e-3, "OWN with the output pair off in the host falls back to the mix (never silent)");
    }
    {
        //  the mix is exactly the sum of what OWN sends to the pairs
        std::vector<Note> groove;
        for (int b = 0; b < 8; ++b) { groove.push_back ({ b * 0.25, beet::C1_ROW[0], 0.9f }); groove.push_back ({ b * 0.25 + 0.125, beet::C1_ROW[4], 0.6f }); }
        groove.push_back ({ 0.5, beet::C1_ROW[2], 0.9f }); groove.push_back ({ 1.5, beet::C1_ROW[2], 0.9f });
        auto a = fresh (true);
        auto mixOut = render (*a, groove, 2.2);
        auto b = fresh (true);
        for (int i = 0; i < beet::NUM_SLOTS; ++i) b->setSlotOut (i, beet::OUT_OWN);
        auto ownOut = render (*b, groove, 2.2);
        //  the mix carries the kit's output trim (after the rack); the own
        //  outputs do not - they go to their own tracks at their own levels
        const double trim = juce::Decibels::decibelsToGain ((double) a->kitTrimDb());
        double worst = 0, peak = 0;
        for (int i = 0; i < mixOut.getNumSamples(); ++i)
            for (int c = 0; c < 2; ++c)
            {
                double sum = 0;
                for (int s = 0; s < beet::NUM_SLOTS; ++s) sum += ownOut.getSample (2 + 2 * s + c, i);
                sum *= trim;
                worst = juce::jmax (worst, std::abs (sum - (double) mixOut.getSample (c, i)));
                peak = juce::jmax (peak, std::abs ((double) mixOut.getSample (c, i)));
            }
        check (peak > 0.01 && worst < 1.0e-5, "the stereo mix equals the sum of the eight own outputs",
               "peak " + juce::String (peak, 3) + ", worst difference " + juce::String (worst, 8));
    }
    {
        auto p = fresh (true);
        for (int i = 0; i < beet::NUM_SLOTS; ++i) p->setSlotOut (i, beet::OUT_BOTH);
        auto out = render (*p, { { 0.01, beet::C1_ROW[0], 0.9f } }, 0.3);
        check (energy (out, 0, 0, out.getNumSamples()) > 1e-3 && energy (out, 2, 0, out.getNumSamples()) > 1e-3, "BOTH sends to the mix and the slot's pair");
    }
    {
        auto p = fresh (true);
        p->setSlotSolo (2, true);
        auto out = render (*p, { { 0.01, beet::C1_ROW[0], 0.9f }, { 0.01, beet::C1_ROW[2], 0.9f } }, 0.3);
        auto q = fresh (true);
        auto only = render (*q, { { 0.01, beet::C1_ROW[2], 0.9f } }, 0.3);
        double d = 0; for (int i = 0; i < out.getNumSamples(); ++i) d = juce::jmax (d, (double) std::abs (out.getSample (0, i) - only.getSample (0, i)));
        check (d < 1.0e-6, "solo: with slot 3 soloed, the mix is exactly slot 3 alone", "worst " + juce::String (d, 8));
    }

    //  --- chokes -------------------------------------------------------------
    std::printf ("\nchokes\n");
    {
        //  open hat (slot 6), then the closed hat (slot 5) at 0.3 s
        const double tc = 0.3;
        auto a = fresh (true);
        for (int i = 0; i < beet::NUM_SLOTS; ++i) a->setSlotOut (i, beet::OUT_OWN);
        a->setSlotChokedBy (5, 1u << 4);
        presetByName (*a, 5, "Crash 16");
        auto with = render (*a, { { 0.0, beet::C1_ROW[5], 0.9f }, { tc, beet::C1_ROW[4], 0.9f } }, 0.8);
        auto b = fresh (true);
        for (int i = 0; i < beet::NUM_SLOTS; ++i) b->setSlotOut (i, beet::OUT_OWN);
        b->setSlotChokedBy (5, 1u << 4);
        presetByName (*b, 5, "Crash 16");
        auto without = render (*b, { { 0.0, beet::C1_ROW[5], 0.9f } }, 0.8);

        const int at = (int) (tc * SR) + maxLat;
        const int w0 = at + (int) (0.015 * SR), w1 = at + (int) (0.200 * SR);
        const double eWith = energy (with, 2 + 2 * 5, w0, w1), eWithout = energy (without, 2 + 2 * 5, w0, w1);
        check (eWithout > 1e-4 && eWith / eWithout < 1e-4, "a closed-hat hit chokes the ringing open hat (15-200 ms after)",
               "choked " + db (eWith / eWithout) + " below the unchoked tail");
        const double before = energy (with, 2 + 2 * 5, 0, at - 16), beforeRef = energy (without, 2 + 2 * 5, 0, at - 16);
        check (std::abs (before - beforeRef) <= 1e-9 * (1.0 + beforeRef), "and nothing changes before the choking hit sounds");

        //  the fade is a fade, not a click: the largest sample step in the
        //  choke window is no larger than the open hat's own
        double stepChoke = 0, stepSelf = 0;
        for (int i = at - 32; i < at + 400; ++i) stepChoke = juce::jmax (stepChoke, (double) std::abs (with.getSample (12, i) - with.getSample (12, i - 1)));
        for (int i = at - 32; i < at + 400; ++i) stepSelf  = juce::jmax (stepSelf, (double) std::abs (without.getSample (12, i) - without.getSample (12, i - 1)));
        check (stepSelf > 1.0e-4 && stepChoke <= stepSelf * 1.05 + 1e-6, "the choke fades (no step larger than the crash's own, which is ringing)",
               "largest step " + juce::String (stepChoke, 5) + " vs " + juce::String (stepSelf, 5));

        auto c = fresh (true);
        for (int i = 0; i < beet::NUM_SLOTS; ++i) c->setSlotOut (i, beet::OUT_OWN);
        c->setSlotChokedBy (5, 1u << 4);
        presetByName (*c, 5, "Crash 16");
        auto again = render (*c, { { 0.0, beet::C1_ROW[5], 0.9f }, { tc, beet::C1_ROW[4], 0.9f }, { 0.5, beet::C1_ROW[5], 0.9f } }, 0.8);
        const int a2 = (int) (0.5 * SR) + maxLat;
        check (energy (again, 12, a2, a2 + 4800) > 1e-3, "a choked slot plays again on its next hit");

        auto d = fresh (true);
        for (int i = 0; i < beet::NUM_SLOTS; ++i) d->setSlotOut (i, beet::OUT_OWN);
        d->setSlotChokedBy (5, 0);                  // the kit sets it; this check needs it OFF
        presetByName (*d, 5, "Crash 16");
        auto noChoke = render (*d, { { 0.0, beet::C1_ROW[5], 0.9f }, { tc, beet::C1_ROW[4], 0.9f } }, 0.8);
        check (energy (noChoke, 12, w0, w1) > 0.5 * eWithout, "with the choke switched off, the open hat rings on");
    }

    //  --- empty slots cost nothing -------------------------------------------
    std::printf ("\ncost\n");
    {
        std::vector<Note> busy;
        for (int b = 0; b < 32; ++b)
            for (int s = 0; s < beet::NUM_SLOTS; ++s) busy.push_back ({ b * 0.125 + s * 0.011, beet::C1_ROW[s], 0.8f });
        auto full = fresh (false);
        auto t0 = juce::Time::getMillisecondCounterHiRes();
        auto o1 = render (*full, busy, 4.0);
        const double msFull = juce::Time::getMillisecondCounterHiRes() - t0;

        auto empty = fresh (false);
        for (int s = 0; s < beet::NUM_SLOTS; ++s) empty->setSlotType (s, beet::EMPTY);
        t0 = juce::Time::getMillisecondCounterHiRes();
        auto o2 = render (*empty, busy, 4.0);
        const double msEmpty = juce::Time::getMillisecondCounterHiRes() - t0;
        std::printf ("  full kit, a hit every 16th on every slot: %.1f ms for 4 s = %.1f %% of one core\n", msFull, msFull / 40.0);
        std::printf ("  empty slots, same MIDI:                    %.2f ms for 4 s = %.3f %% of one core\n", msEmpty, msEmpty / 40.0);
        check (energy (o2, 0, 0, o2.getNumSamples()) == 0.0, "empty slots are silent");
        check (msEmpty < msFull * 0.02, "empty slots cost next to nothing (under 2 % of a full kit)");
        auto quiet = fresh (false);
        auto o3 = render (*quiet, {}, 1.0);
        check (energy (o3, 0, 0, o3.getNumSamples()) == 0.0, "a full kit with no MIDI is exactly silent");
    }

    //  --- state -------------------------------------------------------------
    std::printf ("\nstate\n");
    {
        auto a = fresh (false);
        a->loadKit (2);
        a->setSlotType (7, beet::SNARE);
        a->setSlotPreset (7, 5);
        a->setSlotNote (3, 71);
        a->setSlotOut (4, beet::OUT_BOTH);
        a->setSlotChokedBy (6, 0b00000011u);
        a->setSlotSolo (1, true);
        if (auto* prm = a->apvts.getParameter ("s2_level")) prm->setValueNotifyingHost (0.3f);
        //  a change made in a drum's OWN panel must survive too
        if (auto* d = a->slotProcessor (0)) if (auto* prm = d->getParameters()[2]) prm->setValueNotifyingHost (0.123f);

        juce::MemoryBlock mb;
        a->getStateInformation (mb);
        auto b = fresh (false);
        b->setStateInformation (mb.getData(), (int) mb.getSize());

        bool same = true; juce::String diff;
        for (int s = 0; s < beet::NUM_SLOTS; ++s)
        {
            if (a->slotType (s) != b->slotType (s)) { same = false; diff << "type" << s << " "; }
            if (a->slotNote (s) != b->slotNote (s)) { same = false; diff << "note" << s << " "; }
            if (a->slotOut (s) != b->slotOut (s))   { same = false; diff << "out" << s << " "; }
            if (a->slotChokedBy (s) != b->slotChokedBy (s)) { same = false; diff << "choke" << s << " "; }
            if (a->slotSolo (s) != b->slotSolo (s)) { same = false; diff << "solo" << s << " "; }
            if (a->slotPreset (s) != b->slotPreset (s)) { same = false; diff << "preset" << s << " "; }
            if (a->slotProcessor (s) != nullptr)
            {
                juce::MemoryBlock x, y;
                a->slotProcessor (s)->getStateInformation (x);
                b->slotProcessor (s)->getStateInformation (y);
                if (x != y) { same = false; diff << "drum" << s << " "; }
            }
        }
        check (same, "save and reload restores every slot, including each drum's own settings", diff);
        check (std::abs (a->apvts.getParameter ("s2_level")->getValue() - b->apvts.getParameter ("s2_level")->getValue()) < 1e-6f,
               "and the slot strip parameters");
    }

    //  --- the ninth slot (GODAW 859) -----------------------------------------
    std::printf ("\nslot 9\n");
    {
        //  a project as it was saved with eight slots: no ninth SLOT, no s9_ parameters
        auto eight = [] (BeetProcessor& p)
        {
            juce::MemoryBlock mb; p.getStateInformation (mb);
            auto xml = juce::AudioProcessor::getXmlFromBinary (mb.getData(), (int) mb.getSize());
            auto* sl = xml->getChildByName ("SLOTS");
            while (sl->getNumChildElements() > 8) sl->removeChildElement (sl->getChildElement (8), true);
            for (int i = xml->getNumChildElements(); --i >= 0;)
                if (xml->getChildElement (i)->getStringAttribute ("id").startsWith ("s9_")) xml->removeChildElement (xml->getChildElement (i), true);
            juce::MemoryBlock old; juce::AudioProcessor::copyXmlToBinary (*xml, old); return old;
        };
        for (int map : { (int) BeetProcessor::MAP_C1, (int) BeetProcessor::MAP_GM })
        {
            auto a = fresh (false); a->loadKit (3); a->setNoteMap (map); const auto old = eight (*a);
            auto b = fresh (false);
            b->setSlotType (8, beet::TOM); b->setSlotNote (8, 99); b->setSlotSolo (8, true); b->setSlotChokedBy (8, 1u);
            b->setStateInformation (old.getData(), (int) old.getSize());
            bool first = true; for (int s = 0; s < 8; ++s) first = first && a->slotType (s) == b->slotType (s) && a->slotNote (s) == b->slotNote (s);
            check (first && b->slotType (8) == beet::EMPTY && ! b->slotSolo (8) && b->slotChokedBy (8) == 0
                   && b->slotNote (8) == (map == BeetProcessor::MAP_GM ? beet::GM_ROW[8] : beet::C1_ROW[8]) && b->noteMap() == map,
                   juce::String ("an eight-slot project (") + (map == BeetProcessor::MAP_GM ? "GM" : "C1") + ") opens as it was, with slot 9 an empty bay on its own note");
        }
        auto p = fresh (true);
        const auto& prm = p->getParameters();
        auto idAt = [&] (int i) { auto* r = dynamic_cast<juce::RangedAudioParameter*> (prm[i]); return r != nullptr ? r->getParameterID() : juce::String(); };
        check (idAt (0) == "s1_level" && idAt (23) == "s8_mute" && idAt (24) == "master" && idAt (prm.size() - 3) == "s9_level" && idAt (prm.size() - 1) == "s9_mute",
               "slot 9's controls are last in the host's list; the others keep their places");
        p->setSlotType (8, beet::HATS); p->setSlotPreset (8, 3);
        p->setSlotChokedBy (8, 1u); p->setSlotChokedBy (0, 1u << 8);
        check (p->slotChokedBy (8) == 1u && p->slotChokedBy (0) == (1u << 8), "slot 9 can be choked and can choke");
        for (int i = 0; i < beet::NUM_SLOTS; ++i) p->setSlotOut (i, beet::OUT_OWN);
        auto o = render (*p, { { 0.01, beet::C1_ROW[8], 0.9f } }, 0.4);
        check (energy (o, 18, 0, o.getNumSamples()) > 0.0 && energy (o, 0, 0, o.getNumSamples()) == 0.0, "its note G#1 plays it, on its own output pair");
        auto k = fresh (false); k->setSlotType (8, beet::TOM); k->loadKit (0);
        check (k->slotType (8) == beet::EMPTY, "a kit that does not use slot 9 leaves it empty");
    }

    //  --- BWFX on the main mix ----------------------------------------------
    std::printf ("\nBWFX\n");
    {
        int echo = -1;
        for (int t = 0; t < bwfx::numModuleTypes(); ++t)
            if (juce::String (bwfx::moduleDescriptor (t).id) == "delay" || juce::String (bwfx::moduleDescriptor (t).name) == "ECHO") echo = t;
        check (echo >= 0, "the rack knows ECHO");

        const std::string emptyRack = bwfx::Rack().toJson();
        auto plain = fresh (true);
        check (plain->rack().toJson() == emptyRack, "a fresh instance has the EMPTY rack (nothing changes until you arm something)");

        //  slot 1 goes to its OWN output as well, so the rack's reach can be seen
        std::vector<Note> groove;
        for (int b = 0; b < 8; ++b) { groove.push_back ({ b * 0.25, beet::C1_ROW[0], 0.9f }); groove.push_back ({ b * 0.25 + 0.125, beet::C1_ROW[4], 0.6f }); }
        auto wet = fresh (true);
        for (auto* q : { plain.get(), wet.get() }) q->setSlotOut (0, beet::OUT_BOTH);
        if (echo >= 0) wet->rack().setEnabled (echo, true);
        auto a = render (*plain, groove, 2.5), b = render (*wet, groove, 2.5);
        double diffMain = 0, diffOwn = 0;
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < a.getNumSamples(); ++i)
            {
                diffMain += std::pow ((double) a.getSample (c, i) - b.getSample (c, i), 2.0);
                diffOwn  += std::pow ((double) a.getSample (2 + c, i) - b.getSample (2 + c, i), 2.0);
            }
        check (diffMain > 1e-3 * energy (a, 0, 0, a.getNumSamples()), "ECHO on changes the main mix", db (diffMain / juce::jmax (1e-30, energy (a, 0, 0, a.getNumSamples()))));
        check (diffOwn == 0.0, "and leaves a slot's OWN output bit for bit alone: the rack is on the mix bus only");

        juce::MemoryBlock mb;
        wet->getStateInformation (mb);
        auto back = fresh (false);
        back->setStateInformation (mb.getData(), (int) mb.getSize());
        check (back->rack().toJson() == wet->rack().toJson() && echo >= 0 && back->rack().getEnabled (echo),
               "the rack is saved with the project and comes back");

        //  a project saved before BWFX existed carries no rack at all
        auto xml = juce::AudioProcessor::getXmlFromBinary (mb.getData(), (int) mb.getSize());
        xml->removeAttribute ("bwfx");
        juce::MemoryBlock old;
        juce::AudioProcessor::copyXmlToBinary (*xml, old);
        auto older = fresh (false);
        if (echo >= 0) older->rack().setEnabled (echo, true);
        older->setStateInformation (old.getData(), (int) old.getSize());
        check (older->rack().toJson() == emptyRack, "a project from before BWFX loads with the empty rack");
        check (! older->apvts.state.hasProperty ("bwfx"), "and the blob never lingers in the parameter state");

        //  a kit SETS the rack, as a patch does on every Brokild synth
        const int before = wet->rack().getEnabled (echo) ? 1 : 0;
        wet->loadKit (3);
        check (before == 1 && wet->rack().toJson() == emptyRack, "loading a kit without a rack clears the rack (the fleet rule: a patch sets the rack)");
        wet->setStateInformation (mb.getData(), (int) mb.getSize());
        check (wet->rack().getEnabled (echo), "and a saved project still brings back ITS rack, whatever kit it was");
    }

    std::printf ("\n%d checks, %d failed - %s\n\n", checks, fails, fails == 0 ? "ALL CLEAR" : "FAILURES");
    return fails == 0 ? 0 : 1;
}
