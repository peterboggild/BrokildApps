#pragma once

// DRUMEQ - THE FAMILY. One source builds the drum plug-ins (DrumEQ, Mixalot:
// Drum) and the guitar one (Mixalot: Guitar, 261121.4): the same engine, panel,
// presets machinery, shared block and tests. What differs is WHAT is on the
// track (the SOURCE list, its bands, presets and factory sets - de_sources.cpp
// or de_sources_guitar.cpp) and the words. DE_FAMILY is set per CMake target:
// 0 = drums (the default), 1 = guitars and basses.

#ifndef DE_FAMILY
 #define DE_FAMILY 0
#endif

//  a word or a sentence that differs: DE_PICK (drums, guitars)
#if DE_FAMILY == 1
 #define DE_PICK(d, g) g
#else
 #define DE_PICK(d, g) d
#endif

#if DE_FAMILY == 1
 //  what is on one track, and the set of them
 #define DE_ITEM          "guitar"
 #define DE_ITEM_CAP      "GUITAR"
 #define DE_SOURCES_WORD  "sources"
 #define DE_GROUP         "rig"
 #define DE_GROUP_CAP     "RIG"
 #define DE_GROUP_EXT     "guitarrig"
 #define DE_GROUP_DIR     "Rigs"
 //  sharing: off by default - the usual place is ONE instance on a group bus
 #define DE_LINK_CAP      "SHARE"
 #define DE_LINK_DEFAULT  false
 #define DE_APP_TAG       "mixalot-guitar"
 #define DE_NUM_SOURCES   8
 #define DE_SOURCE_CHOICES "CLEAN|CRUNCH|GAIN|FUZZ|ACOUSTIC|BASS CLEAN|BASS DRIVE|BASS DISTORTION"
 #define DE_BLOCK_NAME    L"Local\\BrokildMixalotGuitar1"
#else
 #define DE_ITEM          "drum"
 #define DE_ITEM_CAP      "DRUM"
 #define DE_SOURCES_WORD  "drums"
 #define DE_GROUP         "kit"
 #define DE_GROUP_CAP     "KIT"
 #define DE_GROUP_EXT     "drumkit"
 #define DE_GROUP_DIR     "Kits"
 #define DE_LINK_CAP      "LINK"
 #define DE_LINK_DEFAULT  true
 #define DE_APP_TAG       "drumeq"
 #define DE_NUM_SOURCES   11
 #define DE_SOURCE_CHOICES "KICK IN|KICK OUT|SNARE TOP|SNARE BOTTOM|TOM 1|TOM 2|TOM 3|HI-HAT|RIDE|ROOM|OVERHEADS"
 #define DE_BLOCK_NAME    L"Local\\BrokildDrumEQKit3"
#endif
