//  MUTATE measured over every factory sound: kids of kids, four generations down one branch.  How different, how loud, how many
//  tries, how long it takes; and that the same seed gives the same kid.
#include <atomic>
#include <chrono>
#include <cstdio>
#include <mutex>
#include <thread>
#include <immintrin.h>
//  one pair at a time, as the plug-in makes them: both kids at once, each in a thread of its own
template <class B, class Get> int muttime (int sounds, Get&& get, const B& b)
{
    using namespace mutate; double all = 0, slow = 0, one = 0; int n = 0; std::string who;
    for (int s = 0; s < sounds; s += std::max (1, sounds / 12)) { std::string name; const Sound p = get (s, name); auto t0 = std::chrono::steady_clock::now(); const auto took = [&] { return std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count(); }; const Ear pe = listen (b.render (p)); one += took(); t0 = std::chrono::steady_clock::now();
        std::thread q[2]; for (int k = 0; k < 2; ++k) q[k] = std::thread ([&, k] { _mm_setcsr (_mm_getcsr() | 0x8040); breed (b, p, pe, (std::uint32_t) (s * 10 + k)); }); for (auto& t : q) t.join(); const double d = took(); all += d; ++n; if (d > slow) { slow = d; who = name; } }
    std::printf ("one sound listened to: %.0f ms; a pair of kids: %.0f ms, slowest %.0f ms (%s)\n", 1000 * one / n, 1000 * all / n, 1000 * slow, who.c_str()); return 0;
}
template <class B, class Get> int mutcheck (int sounds, Get&& get, const B& b)
{
    using namespace mutate; std::atomic<int> job { 0 }; std::mutex m; std::vector<std::thread> th; int kids = 0, good = 0, tries = 0, silent = 0, loudOff = 0, still = 0, wild = 0, twins = 0; double worstLoud = 0, secs = 0, slow = 0, from = 0, far = 0; std::vector<std::string> bad;
    for (int t = 0; t < 8; ++t) th.emplace_back ([&] { _mm_setcsr (_mm_getcsr() | 0x8040); for (;;) { const int s = job++; if (s >= sounds) return; std::string name; Sound p = get (s, name); Ear pe = listen (b.render (p)); const Ear first = pe;
        for (int gen = 0; gen < 4; ++gen) { const auto t0 = std::chrono::steady_clock::now(); const Kid a = breed (b, p, pe, (std::uint32_t) (s * 100 + gen * 2 + 1)), c = breed (b, p, pe, (std::uint32_t) (s * 100 + gen * 2 + 2), &a.ear); const double dt = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
            { std::lock_guard<std::mutex> l (m); secs += dt; slow = std::max (slow, dt); for (const Kid* k : { &a, &c }) { ++kids; good += k->good; tries += k->tries; from += k->from; const double off = std::fabs (k->ear.loud - pe.loud); worstLoud = std::max (worstLoud, off); silent += k->ear.loud < -60; loudOff += off > 1.5; still += k->from < 1.5; wild += k->from > 14; char q[200]; if (! k->good) { std::snprintf (q, sizeof q, "%s gen %d: %.1f dB from its parent, loud %+.1f, %d tries", name.c_str(), gen + 1, k->from, k->ear.loud - pe.loud, k->tries); bad.push_back (q); } } twins += apart (a.ear, c.ear) < 1.5; }
            p = (s + gen) & 1 ? c.sound : a.sound; pe = (s + gen) & 1 ? c.ear : a.ear; }
        std::lock_guard<std::mutex> l (m); far += apart (first, pe); } });
    for (auto& t : th) t.join();
    std::printf ("%d kids of %d sounds: %d as wanted, %.1f tries each, %.0f ms a pair (slowest %.0f ms, eight at a time)\n  mean difference from the parent %.1f dB, from the first sound after four generations %.1f dB\n  silent %d, louder or softer by more than 1.5 dB %d (worst %.1f), hardly different %d, wild %d, twins %d\n", kids, sounds, good, (double) tries / kids, 1000 * secs / (kids / 2), 1000 * slow, from / kids, far / sounds, silent, loudOff, worstLoud, still, wild, twins);
    for (size_t i = 0; i < bad.size() && i < 14; ++i) std::printf ("    %s\n", bad[i].c_str());
    std::string n; const Sound p = get (0, n); const Heard h1 = b.render (p); { std::string o; for (int i = 1; i < 6; ++i) b.render (get (i * 7 % sounds, o)); } const Heard h2 = b.render (p); float dif = 0; for (size_t i = 0; i < h1.l.size(); ++i) dif = std::max (dif, std::fabs (h1.l[i] - h2.l[i])); std::printf ("  the same sound again after five others: %.2g apart\n", dif);
    const Ear e = listen (h1); const Kid x = breed (b, p, e, 7), y = breed (b, p, e, 7); const bool same = x.sound.v == y.sound.v && x.sound.more == y.sound.more; std::printf ("  the same seed gives %s\n", same ? "the same kid" : "ANOTHER KID");
    const bool ok = ! silent && loudOff * 100 <= kids && still * 50 <= kids && wild * 50 <= kids && twins * 50 <= kids && good * 10 >= kids * 9 && same && dif < 1e-5f; std::printf ("%s\n", ok ? "ALL CLEAR" : "FAILURES"); return ok ? 0 : 1;
}
