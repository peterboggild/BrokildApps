/*  MUTATE in the plug-in itself, as the panel asks for it: real kids of real sounds, heard through processBlock; CANCEL, KEEP,
    the closing of the window, and another sound chosen meanwhile.  After hosttest.cpp's own helpers.                  */
static void mutateTest (const std::vector<int>& sounds, int note)
{
    say ("MUTATE: the kids are heard, as loud as their parent and not the same; CANCEL gives back what was there, KEEP keeps");
    const auto ask = [] (Proc& p, const char* op, int i = 0) { p.handleUiMessage (msg ({ { "k", "mutate" }, { "op", op }, { "i", i } })); };
    const auto ready = [] (Proc& p, int i) { for (int n = 0; n < 1500 && ! p.tree.has (i); ++n) { p.timerCallback(); juce::Thread::sleep (4); } return p.tree.has (i); };
    const auto heard = [&] (Proc& p) { play (p, 5376, 256); Buf b = play (p, 57600, 256, { { 0, on (note) }, { 43200, off (note) } }); allOffNow (p); play (p, 96000, 256); return b; };
    const auto ear = [] (const Buf& b) { mutate::Heard h; h.sr = SR; h.l.assign (b.getReadPointer (0), b.getReadPointer (0) + b.getNumSamples()); h.r.assign (b.getReadPointer (1), b.getReadPointer (1) + b.getNumSamples()); return mutate::listen (h); };
    for (int s : sounds)
    {
        auto p = make(), same = make(); p->loadFactory (s); same->loadFactory (s); p->bwfxRack.setMix (0.9f); same->bwfxRack.setMix (0.9f); p->setParamById ("volume", -7.f, false); same->setParamById ("volume", -7.f, false); juce::String x;
        const juce::String name = p->currentSoundName(); const auto first = ear (heard (*p)); juce::MemoryBlock before; juce::var told; p->emitToUi = [&] (const juce::String& e, const juce::var& v) { if (e == "mutate") told = v; }; p->uiHasState = true; p->tree.nextSeed = (juce::uint32) (7 + s);
        ask (*p, "open"); CHECK (p->tree.isOpen() && (bool) told.getProperty ("open", false) && told.getProperty ("waits", {}).size() == 2, name + ": the tree does not open"); CHECK (ready (*p, 3), name + ": no kids come");
        ask (*p, "grow", 2); ask (*p, "grow", 3); ready (*p, 5); ready (*p, 7); ask (*p, "grow", 5); CHECK (ready (*p, 11), name + ": no grandchildren"); CHECK (told.getProperty ("nodes", {}).size() == 9 && told.getProperty ("nodes", {})[3].getProperty ("shape", {}).size() == mutate::Ear::S, name + ": the panel is not told of them");
        float least = 99, off = 0; for (int i : { 2, 3, 5, 7, 11 }) { ask (*p, "hear", i); const auto e = ear (heard (*p)); const float d = mutate::apart (e, first); least = juce::jmin (least, d); off = juce::jmax (off, std::abs (e.loud - first.loud)); CHECK (d > 1.2f, name + ": number " + juce::String (i) + " is the same sound"); CHECK (std::abs (e.loud - first.loud) < 4.f, name + ": number " + juce::String (i) + " is " + juce::String (e.loud - first.loud, 1) + " dB louder"); }
        std::printf ("     %s: the nearest kid %.1f dB away, the loudness at most %.1f dB off\n", name.toRawUTF8(), least, off);
        CHECK (std::abs (val (*p, "volume") + 7.f) < .01f, name + ": a kid moved VOLUME"); CHECK (p->currentSoundName() == name, name + ": a kid changed the name");
        ask (*p, "cancel"); CHECK (! p->tree.isOpen() && sameSound (*p, *same, x), name + ": CANCEL leaves " + x);
        //  KEEP, and a project saved with it
        ask (*p, "open"); ready (*p, 2); ask (*p, "hear", 2); play (*p, 9600, 256); const auto all = [&] { std::vector<float> v; for (const auto& id : p->ids) v.push_back (val (*p, id.toRawUTF8())); v.push_back (p->bwfxRack.getMix()); return v; }; const auto want = all(); ask (*p, "keep"); CHECK (! p->tree.isOpen() && ! sameSound (*p, *same, x), name + ": KEEP keeps nothing");
        play (*p, 9600, 256); CHECK (all() == want, name + ": what is kept is not what was heard"); p->timerCallback(); p->getStateInformation (before); auto again = make(); again->setStateInformation (before.getData(), (int) before.getSize()); CHECK (sameSound (*p, *again, x), name + ": a project does not hold the kept one: " + x);
        //  the window is closed, another sound comes, a project is opened: the tree lets go
        p->loadFactory (s); p->bwfxRack.setMix (0.9f); ask (*p, "open"); ready (*p, 2); ask (*p, "hear", 3); p->uiClosed(); CHECK (! p->tree.isOpen() && sameSound (*p, *same, x), name + ": closing the window leaves " + x);
        ask (*p, "open"); ask (*p, "grow", 1); p->handleUiMessage (msg ({ { "k", "factory" }, { "i", (s + 1) % 40 } })); CHECK (! p->tree.isOpen(), name + ": the tree stays over another sound"); for (int n = 0; n < 400 && p->tree.busy(); ++n) { p->timerCallback(); juce::Thread::sleep (4); } auto other = make(); other->loadFactory ((s + 1) % 40); other->setParamById ("volume", -7.f, false); CHECK (sameSound (*p, *other, x), name + ": a late kid changed the other sound: " + x);
        ask (*p, "open"); p->setStateInformation (before.getData(), (int) before.getSize()); CHECK (! p->tree.isOpen() && sameSound (*p, *again, x), name + ": a project opened under the tree: " + x);
    }
    //  closed in the middle of the work, many times
    { juce::Random r (3); auto p = make(); for (int i = 0; i < 40; ++i) { ask (*p, "open"); for (int q = 0; q < 6; ++q) { ask (*p, r.nextInt (3) ? "grow" : "again", 1 + r.nextInt (15)); p->timerCallback(); juce::Thread::sleep (r.nextInt (12)); if (r.nextInt (4) == 0) ask (*p, r.nextBool() ? "undo" : "first", 2 + r.nextInt (3)); play (*p, 512, 256); } ask (*p, r.nextBool() ? "cancel" : "keep"); } CHECK (! p->tree.isOpen(), "the tree after forty hasty ones"); }
}
