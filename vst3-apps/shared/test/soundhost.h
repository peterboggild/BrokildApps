//  SOUND, the host's own choice of the sound, for Angst and Syre: included by their host tests after the helpers.
//  SH_N sounds; shName (k); shHeard (proc, i) = the value its engine has; SH_P parameters; shId (i).
//  Faults for `break`: 40 the sound before is cut off, 41 the values are not written back.
static void shHost (Proc& q, int v) { auto* p = q.apvts.getParameter ("sound"); static_cast<juce::AudioProcessorParameter*> (p)->setValueNotifyingHost (p->convertTo0to1 ((float) v)); }
static float shApart (const Buf& a, const Buf& b) { float d = 0; for (int c = 0; c < 2; ++c) for (int i = 0; i < a.getNumSamples(); ++i) d = juce::jmax (d, std::abs (a.getSample (c, i) - b.getSample (c, i))); return d; }
static Buf shRun (Proc& q, int total, int bs, double ppq0, std::vector<Ev> ev, std::function<void (int)> each = {})
{
    Buf out (2, total), b (2, bs); Head h; h.bpm = 144; q.setPlayHead (&h);
    for (int at = 0; at < total; at += bs)
    {
        if (each) each (at); h.ppq = ppq0 + at / SR * 144 / 60; juce::MidiBuffer mb; for (auto& e : ev) if (e.at >= at && e.at < at + bs) mb.addEvent (e.m, e.at - at);
        q.processBlock (b, mb); for (int c = 0; c < 2; ++c) out.copyFrom (c, at, b, c, 0, bs);
    }
    q.setPlayHead (nullptr); return out;
}
static void soundHostTest()
{
    say ("SOUND, the host's own choice of the sound: changed in the block it is moved, the same every time, and the old one rings out");
    const int bs = 256, at = 120 * bs, len = 420 * bs; const double ppqAt = 64 + at / SR * 144 / 60;
    {
        float worst = 0, twice = 0, loud = 0; juce::String who; int n = 0;
        for (int j = 0; j < SH_N; ++j)
        {
            const int i = (j * 31 + 5) % SH_N; if (i == j) continue; ++n;
            const std::vector<Ev> first { { 0, on (40) }, { at - 2000, off (40) } }, second { { 100, on (43) }, { 20000, off (43) }, { 26000, on (47) }, { 40000, off (47) } };
            auto both = first; for (auto e : second) { e.at += at; both.push_back (e); }
            Buf got[2]; for (int way = 0; way < 2; ++way)
            {
                auto p = make (bs); p->setNonRealtime (true); p->loadFactory (i); p->prepareToPlay (SR, bs);
                got[way] = shRun (*p, len, bs, 64, both, [&] (int t) { if (t == at) shHost (*p, j + 1); if (way == 1 && t % (5 * bs) == 0) p->timerCallback(); });
                p->timerCallback(); auto want = make (bs); want->loadFactory (j); juce::String w; if (fault == 41) p->setParamById (shId (3), val (*p, shId (3)) > 0.5f ? 0.f : 1.f, false);
                CHECK (sameSound (*p, *want, w) && p->currentSoundName() == shName (j), "SOUND: values and name follow: " + juce::String (shName (j)) + " " + w);
            }
            twice = juce::jmax (twice, shApart (got[0], got[1]));
            //  the same by two instruments: one that never changes, and one that begins with the new sound there
            auto o = make (bs); o->setNonRealtime (true); o->loadFactory (i); o->prepareToPlay (SR, bs); auto sum = shRun (*o, len, bs, 64, first);
            if (fault == 40) sum.clear (at, len - at);
            auto f = make (bs); f->setNonRealtime (true); f->loadFactory (j); f->prepareToPlay (SR, bs); const auto fresh = shRun (*f, len - at, bs, ppqAt, second);
            for (int c = 0; c < 2; ++c) sum.addFrom (c, at, fresh, c, 0, len - at);
            const float d = shApart (got[0], sum); if (d > worst) { worst = d; who = juce::String (shName (i)) + " -> " + shName (j); } loud = juce::jmax (loud, got[0].getMagnitude (at, len - at));
            if (d > 3e-4f) { int k = at; while (k < len - 1 && std::abs (got[0].getSample (0, k) - sum.getSample (0, k)) < 1e-4f) ++k; std::printf ("       %s -> %s: %.1e apart, first %.3f s after the change\n", shName (i).toRawUTF8(), shName (j).toRawUTF8(), d, (k - at) / SR); }
        }
        std::printf ("     %d changes: two instruments against one that changes %.2e apart at the most (%s); twice the same: %.2e; loudest %.2f\n", n, worst, who.toRawUTF8(), twice, loud);
        CHECK (worst < 3e-4f, "SOUND: new notes are the new sound's own, and the old one rings out as if nothing had happened: " + who);
        CHECK (twice < 1e-6f, "SOUND: the same with and without the message thread");
    }
    {
        struct Ear : juce::AudioProcessorListener { int touches = 0, all = 0; void audioProcessorParameterChanged (juce::AudioProcessor* q, int i, float) override { if (q->getParameters()[i]->getName (20) != "SOUND") ++touches; } void audioProcessorChanged (juce::AudioProcessor*, const ChangeDetails&) override { ++all; } } ear;
        auto p = make(); play (*p, 4800, 256); p->addListener (&ear); int tells = 0; p->emitToUi = [&] (const juce::String& k, const juce::var&) { if (k == "sound") ++tells; };
        shHost (*p, 31); play (*p, 512, 256); p->timerCallback();
        CHECK (ear.touches == 0 && ear.all >= 1, "SOUND: the other parameters are not reported as touched, the host is told to read them again"); CHECK (tells == 1, "SOUND: the panel is told");
        const char* kn = "cutoff"; const float lo = p->apvts.getParameter (kn)->convertFrom0to1 (0.23f), hi = p->apvts.getParameter (kn)->convertFrom0to1 (0.71f); int ki = 0; while (juce::String (shId (ki)) != kn) ++ki;
        const auto near2 = [] (float a, float b) { return std::abs (a - b) < 1e-3f * juce::jmax (1.f, std::abs (b)); };
        p->setParamById (kn, lo, false); play (*p, 512, 256); CHECK (near2 (shHeard (*p, ki), lo), "SOUND: a control moved afterwards counts");
        juce::MemoryBlock mb; p->getStateInformation (mb); auto q = make(); q->setStateInformation (mb.getData(), (int) mb.getSize()); play (*q, 4800, 256); q->timerCallback();
        juce::String w; CHECK (sameSound (*p, *q, w) && q->currentSoundName() == p->currentSoundName() && (int) val (*q, "sound") == 31, "SOUND: a project with a changed sound comes back changed, nothing is loaded over it: " + w);
        shHost (*p, 32); play (*p, 512, 256); p->getStateInformation (mb); auto q2 = make(); q2->setStateInformation (mb.getData(), (int) mb.getSize());
        CHECK (q2->currentSoundName() == shName (31), "SOUND: saved before the panel has heard of it, the project has the new sound");
        p->handleUiMessage (msg ({ { "k", "factory" }, { "i", 5 } })); play (*p, 4800, 256); p->timerCallback();
        CHECK ((int) val (*p, "sound") == 6 && p->currentSoundName() == shName (5), "SOUND follows the panel, and loads nothing twice");
        p->setParamById (kn, hi, false); play (*p, 4800, 256); p->timerCallback(); CHECK (near2 (val (*p, kn), hi), "SOUND: and leaves the player's changes alone");
        p->setMorphToFactory (3); p->setParamById ("morph", 0.5f, false); play (*p, 9600, 256); p->clearMorphTo(); play (*p, 4800, 256); p->timerCallback(); CHECK (near2 (val (*p, kn), hi) && (int) val (*p, "sound") == 6, "SOUND: another sound to morph to loads nothing");
        p->saveUserSound ("SH MINE"); play (*p, 4800, 256); p->timerCallback(); CHECK ((int) val (*p, "sound") == 0 && near2 (val (*p, kn), hi), "SOUND says YOUR OWN for a sound of one's own");
        p->setParamById ("morph", 0.f, false); shHost (*p, 6); play (*p, 4800, 256); p->timerCallback(); CHECK (p->currentSoundName() == shName (5) && ! near2 (val (*p, kn), hi), "SOUND: from one's own to a factory sound");
        //  a step back in the panel
        p->handleUiMessage (msg ({ { "k", "keep" }, { "to", "a" } })); shHost (*p, 9); play (*p, 4800, 256); p->timerCallback(); p->handleUiMessage (msg ({ { "k", "restore" }, { "from", "a" }, { "to", "b" } })); play (*p, 4800, 256); p->timerCallback();
        CHECK ((int) val (*p, "sound") == 6 && p->currentSoundName() == shName (5), "SOUND: undo in the panel takes it along");
        //  MORPH half way, and the host changes the sound it comes from
        p->setMorphToFactory (11); p->setParamById ("morph", 0.5f, false); play (*p, 24000, 256); shHost (*p, 21); play (*p, 256, 256); int off1 = 0; auto before = std::vector<float>(); for (int i = 0; i < SH_P; ++i) before.push_back (shHeard (*p, i));
        p->timerCallback(); play (*p, 256, 256); const auto hv = p->heardValues(); for (int i = 0; i < SH_P; ++i) if (! near2 (before[(size_t) i], hv[(size_t) i]) || ! near2 (shHeard (*p, i), hv[(size_t) i])) { ++off1; w << shId (i) << " "; }
        CHECK (off1 == 0, "SOUND: with MORPH half way: " + w); p->removeListener (&ear); p->emitToUi = nullptr;
    }
    {   //  a project from before SOUND existed
        auto p = make(); p->loadFactory (17); juce::MemoryBlock mb; p->getStateInformation (mb); auto xml = juce::AudioProcessor::getXmlFromBinary (mb.getData(), (int) mb.getSize());
        xml->removeChildElement (xml->getChildByAttribute ("id", "sound"), true); mb.reset(); juce::AudioProcessor::copyXmlToBinary (*xml, mb);
        auto q = make(); q->setStateInformation (mb.getData(), (int) mb.getSize()); play (*q, 9600, 256); q->timerCallback(); juce::String w; CHECK (sameSound (*p, *q, w) && (int) val (*q, "sound") == 18 && q->currentSoundName() == shName (17), "SOUND: an older project opens as it was: " + w);
    }
    {   //  faster than anything rings out, with the panel changing sounds from its own thread meanwhile
        auto p = make (128); auto* pr = p->apvts.getParameter ("sound"); float pk = 0; double dear = 0, usual = 0; std::vector<double> ts;
        for (int i = 0; i < 1500; ++i)
        {
            if (i % 9 == 0) static_cast<juce::AudioProcessorParameter*> (pr)->setValue (pr->convertTo0to1 ((float) (1 + (i * 13) % SH_N)));
            const auto t0 = juce::Time::getMillisecondCounterHiRes(); auto b = play (*p, 128, 128, i % 9 == 0 ? std::vector<Ev> { { 0, on (30 + i % 24) }, { 100, off (30 + i % 24) } } : std::vector<Ev>()); const auto t = juce::Time::getMillisecondCounterHiRes() - t0;
            if (i % 9 == 0) ts.push_back (t); else usual += t; pk = juce::jmax (pk, b.getMagnitude (0, 128)); if (i % 11 == 0) p->timerCallback();
        }
        std::sort (ts.begin(), ts.end()); dear = ts[ts.size() / 2];
        std::printf ("     a change every 24 ms: peak %.2f; the block of a change %.2f ms in the middle, %.2f at the most, the others %.2f on average (2.67 is all there is)\n", pk, dear, ts.back(), usual / (1500 - (double) ts.size()));
        CHECK (std::isfinite (pk) && pk < 4.f, "SOUND: many changes stay finite");
        std::atomic<bool> go { true }; std::thread th ([&] { int i = 0; while (go) { static_cast<juce::AudioProcessorParameter*> (pr)->setValue (pr->convertTo0to1 ((float) (1 + (++i * 7) % SH_N))); auto b = play (*p, 128, 128, { { 0, on (50) }, { 90, off (50) } }); if (! std::isfinite (b.getMagnitude (0, 128))) { go = false; return; } std::this_thread::sleep_for (std::chrono::milliseconds (1)); } });
        for (int i = 0; i < 150; ++i) { p->loadFactory ((i * 31) % SH_N); p->timerCallback(); juce::MemoryBlock mb; p->getStateInformation (mb); if (i % 5 == 0) p->setStateInformation (mb.getData(), (int) mb.getSize()); }
        CHECK (go.load(), "SOUND: the panel and the host change sounds at the same time, and nothing breaks"); go = false; th.join();
        p->loadFactory (9); play (*p, 4800, 128); p->timerCallback(); auto w = make(); w->loadFactory (9); juce::String x; CHECK (sameSound (*p, *w, x), "SOUND: and afterwards it is right: " + x);
        play (*p, (int) SR * 9, 128); CHECK (play (*p, 4800, 128).getMagnitude (0, 4800) < 1e-4f, "SOUND: and it falls silent");
    }
}
