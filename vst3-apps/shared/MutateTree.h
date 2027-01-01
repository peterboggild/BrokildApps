#pragma once
/*  MUTATE in the Brokild synths: the family tree, 1 - 2 - 4 - 8 - 16 sounds.  Message thread; the kids are made in threads of
    their own (Breed.h), so neither the panel nor the sound ever waits for them.

    A sound of the tree has the number of its place: 1 the first parent, 2n and 2n + 1 the kids of n.  What is heard is the
    loaded sound: choosing one in the tree loads it, CANCEL loads the one that was there, KEEP leaves it loaded.
    The synth gives the five functions below; the page's half is shared/mutate.js.                                     */
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include <map>
#include <thread>
#include "Breed.h"

class MutateTree
{
public:
    std::function<juce::var()> take;                                            // the loaded sound, whole
    std::function<void (const juce::var&)> load;                                // and back; it keeps its name
    std::function<mutate::Sound (const juce::var&)> read;                       // what Breed.h works on
    std::function<juce::var (const mutate::Sound&, const juce::var& parent)> write;
    std::function<void (const juce::var& before, const juce::var& kept)> kept;  // KEEP was pressed
    std::function<void (const juce::var&)> emit;                                // to the page: "mutate"
    std::shared_ptr<mutate::Breeder> breeder;
    juce::uint32 nextSeed = 0;                                                  // a test sets it; otherwise by chance

    static constexpr int PLACES = 31;
    ~MutateTree() { for (auto& j : jobs) j->wait(); }

    bool isOpen() const { return open; }
    bool busy() const   { return ! jobs.empty(); }
    int  selected() const { return sel; }
    bool has (int i) const { return nodes.count (i) != 0; }
    juce::var sound (int i) const { const auto f = nodes.find (i); return f == nodes.end() ? juce::var() : f->second.sound; }

    //  all that the page asks for; true when the message was ours
    bool handle (const juce::String& k, const juce::DynamicObject& o)
    {
        if (k != "mutate") return false;
        const auto op = o.getProperty ("op").toString(); const int i = (int) o.getProperty ("i");
        if (op == "open")        start();
        else if (! open)         tell();
        else if (op == "hear")   { if (has (i)) hear (i); }
        else if (op == "grow")   { if (has (i)) { hear (i); if (i < 16 && ! has (2 * i) && ! waits (2 * i)) grow (i); } }
        else if (op == "again")  { if (has (i) && i < 16) { remember(); cut (i); hear (i); grow (i); } }
        else if (op == "first")  { if (has (i) && i > 1) { remember(); auto n = nodes[i]; nodes.clear(); ++token; nodes[1] = n; hear (1); grow (1); } }
        else if (op == "undo")   { if (! before.empty()) { nodes = before.back().first; const int s = before.back().second; before.pop_back(); ++token; hear (s); } }
        else if (op == "keep")   { auto was = original, mine = nodes[sel].sound; finish(); if (kept) kept (was, mine); }
        else if (op == "cancel") cancel();
        tell(); return true;
    }
    void cancel() { if (! open) return; auto was = original; const bool moved = now != was.getDynamicObject(); finish(); if (moved) load (was); tell(); }
    //  another sound was loaded, by the host or from the list: the tree has nothing to do with it any more
    void drop()   { if (open) { finish(); tell(); } }

    //  from the processor's timer: the kids that are ready
    void tick()
    {
        bool news = false;
        for (size_t n = 0; n < jobs.size();)
        {
            auto& j = *jobs[n]; if (! j.done.load()) { ++n; continue; }
            j.wait();
            if (open && j.token == token && has (j.parent))
            {
                nodes[j.parent].ear = j.ear; nodes[j.parent].heard = true;
                for (int q = 0; q < 2; ++q) { auto& k = nodes[2 * j.parent + q]; k.sound = write (j.kid[q].sound, nodes[j.parent].sound); k.ear = j.kid[q].ear; k.heard = true; }
                news = true;
            }
            jobs.erase (jobs.begin() + (long) n);
        }
        while (open && ! queue.empty() && jobs.size() < 2) { const auto q = queue.front(); queue.erase (queue.begin()); if (q.second == token && has (q.first)) run (q.first); news = true; }
        if (news) tell();
    }
    void tell()
    {
        if (! emit) return;
        auto* o = new juce::DynamicObject(); o->setProperty ("open", open); o->setProperty ("sel", sel); o->setProperty ("undo", (int) before.size());
        juce::Array<juce::var> a;
        for (const auto& kv : nodes) { auto* n = new juce::DynamicObject(); n->setProperty ("i", kv.first); juce::Array<juce::var> s; if (kv.second.heard) for (float x : kv.second.ear.shape) s.add (std::round (x * 100.f) / 100.f); n->setProperty ("shape", s); a.add (juce::var (n)); }
        o->setProperty ("nodes", a);
        juce::Array<juce::var> w; for (int i = 1; i < 16; ++i) if (waits (2 * i)) { w.add (2 * i); w.add (2 * i + 1); } o->setProperty ("waits", w);
        emit (juce::var (o));
    }

private:
    struct Node { juce::var sound; mutate::Ear ear; bool heard = false; };
    struct Job
    {
        int parent = 1; int token = 0; mutate::Sound from; mutate::Ear ear; bool heard = false; mutate::Kid kid[2]; std::atomic<bool> done { false }; std::thread t;
        void wait() { if (t.joinable()) t.join(); }
    };
    void start()
    {
        if (open) cancel();
        open = true; sel = 1; ++token; nodes.clear(); before.clear(); queue.clear(); original = take(); now = original.getDynamicObject(); nodes[1].sound = original; grow (1);
    }
    void finish() { open = false; ++token; queue.clear(); nodes.clear(); before.clear(); original = juce::var(); sel = 1; }
    void hear (int i) { sel = i; const auto v = nodes[i].sound; if (auto* o = v.getDynamicObject(); o != now) { now = o; load (v); } }       // one that is loaded already sounds on
    void cut (int i) { for (auto it = nodes.begin(); it != nodes.end();) { int p = it->first; while (p > i) p /= 2; if (p == i && it->first != i) it = nodes.erase (it); else ++it; } queue.erase (std::remove_if (queue.begin(), queue.end(), [&] (const auto& q) { int p = q.first; while (p > i) p /= 2; return p == i; }), queue.end()); for (auto& j : jobs) { int p = j->parent; while (p > i) p /= 2; if (p == i) j->token = -1; } }
    void remember() { before.emplace_back (nodes, sel); if (before.size() > 20) before.erase (before.begin()); }
    bool waits (int kid) const { for (const auto& j : jobs) if (j->token == token && j->parent == kid / 2) return true; for (const auto& q : queue) if (q.second == token && q.first == kid / 2) return true; return false; }
    void grow (int i) { if (jobs.size() < 2) run (i); else queue.emplace_back (i, token); }
    void run (int i)
    {
        jobs.push_back (std::make_unique<Job>()); auto* j = jobs.back().get(); j->parent = i; j->token = token; j->from = read (nodes[i].sound); j->ear = nodes[i].ear; j->heard = nodes[i].heard;
        const juce::uint32 seed = nextSeed ? nextSeed++ : (juce::uint32) juce::Random::getSystemRandom().nextInt(); auto b = breeder;
        j->t = std::thread ([j, b, seed]
        {
            juce::ScopedNoDenormals calm; if (! j->heard) j->ear = mutate::listen (b->render (j->from));
            std::thread other ([j, b, seed] { juce::ScopedNoDenormals quiet; j->kid[0] = mutate::breed (*b, j->from, j->ear, seed * 2654435761u + 1); });
            j->kid[1] = mutate::breed (*b, j->from, j->ear, seed * 2654435761u + 2); other.join();
            if (mutate::apart (j->kid[0].ear, j->kid[1].ear) < mutate::NEAR_DB) j->kid[1] = mutate::breed (*b, j->from, j->ear, seed * 2654435761u + 3, &j->kid[0].ear);
            j->done = true;
        });
    }
    bool open = false; int sel = 1, token = 0;
    juce::var original; juce::DynamicObject* now = nullptr;                     // the one that is loaded, to compare with only
    std::map<int, Node> nodes;
    std::vector<std::pair<std::map<int, Node>, int>> before;                    // trees that were cut, for UNDO inside the window
    std::vector<std::pair<int, int>> queue;
    std::vector<std::unique_ptr<Job>> jobs;
};
