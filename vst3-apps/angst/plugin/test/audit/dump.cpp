//  au_dump <folder>: every factory sound (two notes, then ATTACK pushed and let go) as raw floats; built once from the product's engine and once from the proposal's copy.
#include "au.h"
int main (int c, char** v)
{
    h::flushDenormals (); const std::string dir = v[1];
    for (int k = 0; k < numPresets (); ++k) {
        auto e = std::make_unique<Engine> (); e->loadPreset (k); e->prepare (48000, 256);
        std::vector<h::Ev> ev = { h::on (.1, 33, .9f), h::off (1.1, 33), h::on (1.2, 40, .7f), h::par (1.7, p_attack, 1), h::par (3.2, p_attack, 0), h::off (3.7, 40) };
        auto x = h::render (*e, 48000, 4.5, ev, 256, { true, 120 }); char f[300]; std::snprintf (f, 300, "%s/%02d.raw", dir.c_str (), k); FILE* o = std::fopen (f, "wb"); std::fwrite (x.L.data (), 4, x.L.size (), o); std::fwrite (x.R.data (), 4, x.R.size (), o); std::fclose (o);
    }
}
