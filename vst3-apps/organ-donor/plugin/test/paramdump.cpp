// prints the initialState the processor would send (the parameter table and the factory list) as JSON, for the
// panel probe (test/uiprobe.js), so the page is checked against the real table and not a hand-written copy
#include "../Source/Presets.h"
#include <cstdio>
using namespace od;
int main()
{
    std::printf ("{\"build\":\"probe\",\"patch\":\"%s\",\"patchSlot\":-1,\"params\":[", factoryName (0));
    std::vector<float> v (NUM_PARAMS); applyFactory (0, v.data());
    for (int i = 0; i < NUM_PARAMS; ++i)
    {
        const ParamSpec& s = paramSpecs()[i];
        std::printf ("%s{\"id\":\"%s\",\"name\":\"%s\",\"def\":%g,\"lo\":%g,\"hi\":%g,\"kind\":%d,%s%s%s\"v\":%g}", i ? "," : "",
                     s.id, s.label, s.def, s.lo, s.hi, s.kind, s.choices ? "\"choices\":\"" : "", s.choices ? s.choices : "", s.choices ? "\"," : "", v[i]);
    }
    std::printf ("],\"factory\":[");
    for (int i = 0; i < numFactory(); ++i) std::printf ("%s{\"i\":%d,\"name\":\"%s\",\"group\":\"%s\"}", i ? "," : "", i, factoryName (i), factoryGroup (i));
    std::printf ("]}\n");
}
