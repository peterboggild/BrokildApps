#pragma once
/*  The factory sounds and lane sets, as data.  A SOUND is parameters (by id, in real units) and the lanes (the engine's
    state text; a lane it does not name is the engine's own default).  A LANE SET is the lanes only: their steps, lengths
    and seeds, with each lane's AMOUNT and WILD and the RESTART setting.                                              */
#include <vector>
namespace sy3 {
struct SoundValue { const char* id; float value; };
struct FactorySound   { const char* name; const char* group; const char* about; std::vector<SoundValue> values; const char* lanes; float trimDb; };
struct FactoryLaneSet { const char* name; const char* about; std::vector<SoundValue> values; const char* lanes; };
int numSounds();
const FactorySound& factorySound (int i);
int numLaneSets();
const FactoryLaneSet& factoryLaneSet (int i);
bool isLaneParam (const char* id);          // what a lane set carries besides the steps
enum { DEFAULT_SOUND = 0 };
static const float TRIM_LO = -12.f, TRIM_HI = 7.f;   // what a sound may be moved by behind the engine
static const double SOUND_TARGET_DB = -17.5;    // the loudest 200 ms of the standard riff, rms of both sides
}
