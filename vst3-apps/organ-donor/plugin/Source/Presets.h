#pragma once
/*  ORGAN DONOR - the factory patches. Each is the engine's defaults plus a few changes, written as "id=value ..."
    in the parameters' own units, so a patch reads like a registration card and the bench can check every id.       */
#include "Engine.h"
#include <string>

namespace od {

int numFactory();
const char* factoryName (int i);
const char* factoryGroup (int i);       // TONEWHEEL / FARFISA / VOX / PIPES
const char* factorySettings (int i);    // the "id=value" list
std::string factoryRack (int i);        // the patch's BWFX rack as JSON; "" = an empty rack
/** fills v[NUM_PARAMS] with the defaults and the patch's changes; returns the number of ids it did not know */
int applyFactory (int i, float* v);
int paramIndex (const char* id);        // -1 if no such parameter

} // namespace od
