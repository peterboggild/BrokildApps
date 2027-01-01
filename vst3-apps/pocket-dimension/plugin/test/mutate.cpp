//  pdmutate - MUTATE measured (shared/test/mutcheck.h)
#include "../Source/Breeder.h"
#include "../../../shared/test/mutcheck.h"
int main (int argc, char**) { using namespace pd; Breeder b; const int n = (int) sounds().size(); const auto f = [] (int i, std::string& name) { auto e = std::make_unique<Engine>(); e->prepare (48000, 256); e->loadSound (i); name = sounds()[(size_t) i].name; return Breeder::sound (*e); }; return argc > 1 ? muttime (n, f, b) : mutcheck (n, f, b); }
