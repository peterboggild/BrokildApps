/*  aninert - which controls do nothing, and where.  Every factory sound, every control at its two ends and every choice:
    a phrase is rendered and compared with the sound as it is.  A control that changes nothing is inert there; the table
    says in how many of the sounds, and the likely reason (the other control that is off).                        */
#include "harness.h"
#include <thread>
#include <atomic>
#include <mutex>
using namespace an; using namespace h;
static std::vector<Ev> phrase () { return { on (0.00, 33, 0.9f), off (0.35, 33), on (0.45, 40, 0.5f), on (0.62, 45, 1.f), off (0.75, 40), { 0.7, WHEEL, 0, 0.6f }, { 0.8, BEND, 0, 0.5f }, off (1.0, 45) }; }
static Audio play (int preset, int p, float v, bool set)
{
    Engine e; e.prepare (48000, 256); e.loadPreset (preset); if (set) e.setParamValue (p, v);
    Transport tr; tr.on = true; tr.bpm = 126; return render (e, 48000, 1.3, phrase (), 256, tr);
}
int main ()
{
    const int NP = NUM_PARAMS, NS = numPresets (); std::vector<std::vector<int>> dead (NP, std::vector<int> (NS, 0)); std::atomic<int> job { 0 }; std::vector<std::thread> th;
    for (int t = 0; t < 14; ++t) th.emplace_back ([&] { for (;;) { const int s = job++; if (s >= NS) return; const Audio base = play (s, 0, 0, false); double eb = 1e-12; for (auto x : base.L) eb += (double) x * x;
        for (int p = 0; p < NP; ++p) { double most = 0; const int n = numChoices (p); const Spec& sp = SPECS[p]; for (int k = 0; k < std::max (2, n); ++k) { const float v = n ? (float) k : k ? sp.hi : sp.lo; const Audio a = play (s, p, v, true); double d = 0; for (size_t i = 0; i < a.L.size (); ++i) { const double x = a.L[i] - base.L[i], y = a.R[i] - base.R[i]; d += x * x + y * y; } most = std::max (most, d / eb); } dead[(size_t) p][(size_t) s] = most < 1e-7; } } });
    for (auto& t : th) t.join ();
    for (int p = 0; p < NP; ++p) { int c = 0; for (int s = 0; s < NS; ++s) c += dead[(size_t) p][(size_t) s]; if (c) std::printf ("%3d of %d  %-16s %s, %s\n", c, NS, SPECS[p].id, SPECS[p].group, SPECS[p].name); }
}
