/*  sylevel [folder] - levels the factory sounds: each on the standard riff, its loudest 200 ms brought to
    SOUND_TARGET_DB by a trim the plug-in applies behind the engine.  Writes Source/SoundTrims.inc (run it again after it
    has been compiled in: it then reports what is left) and, with a folder, one WAV per sound to look at and listen to. */
#include "soundrender.h"
#include <string>
using namespace sr;

int main (int argc, char** argv)
{
    std::string trims; bool all = true;
    for (int i = 0; i < numSounds(); ++i) {
        const Take t = take (i); const FactorySound& s = factorySound (i);
        const double raw = t.loudDb - s.trimDb, trim = std::min ((double) TRIM_HI, std::max ((double) TRIM_LO, SOUND_TARGET_DB - raw));
        std::printf ("%-20s %-14s now %6.2f dB (trim %+5.2f)  peak %.3f  above 5 kHz %6.1f dB, at worst %6.1f dB  mono %5.1f dB  -> trim %+5.2f\n", s.name, s.group, t.loudDb, s.trimDb, t.peak, t.hfDb, t.hfWorst, t.monoDb, trim);
        char b[32]; std::snprintf (b, sizeof b, "%s%.2ff", i ? ", " : "", trim); trims += b;
        all = all && std::fabs (t.loudDb - SOUND_TARGET_DB) <= 0.75;
        if (argc > 1) { char path[600]; std::snprintf (path, sizeof path, "%s/%02d %s.wav", argv[1], i + 1, s.name); writeWav (path, t.L, t.R, (int) SR); }
    }
    for (int i = 0; i < numLaneSets() && argc > 1; ++i) {
        const Take t = take (0, i); char path[600]; std::snprintf (path, sizeof path, "%s/set %d %s.wav", argv[1], i + 1, factoryLaneSet (i).name); writeWav (path, t.L, t.R, (int) SR);
        std::printf ("lane set %-20s on the first sound: %6.2f dB  peak %.3f  above 5 kHz %6.1f dB, at worst %6.1f dB\n", factoryLaneSet (i).name, t.loudDb, t.peak, t.hfDb, t.hfWorst);
    }
    FILE* f = std::fopen (SY_TRIMS_FILE, "w"); if (f) { std::fprintf (f, "%s\n", trims.c_str()); std::fclose (f); }
    std::printf ("%s\n%s\n", f ? "written: " SY_TRIMS_FILE : "COULD NOT WRITE " SY_TRIMS_FILE, all ? "all within 0.75 dB of the target as compiled" : "not level as compiled: build and run again");
    return 0;
}
