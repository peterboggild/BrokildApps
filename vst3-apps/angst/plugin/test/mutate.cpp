//  anmutate - MUTATE measured (shared/test/mutcheck.h)
#include "../Source/Breeder.h"
#include "../../../shared/test/mutcheck.h"
int main (int argc, char**) { using namespace an; Breeder b; const int n = numPresets(); const auto f = [] (int i, std::string& name) { Engine e; e.prepare (48000, 256); e.loadPreset (i); name = preset (i).name; mutate::Sound s; for (int k = 0; k < NUM_PARAMS; ++k) s.v.push_back (e.getParamValue (k)); return s; }; return argc > 1 ? muttime (n, f, b) : mutcheck (n, f, b); }
