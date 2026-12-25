#pragma once

// MIXALOT - the names of the plug-ins (MIXALOT-DESIGN.md section 12a):
// Mixalot: Drum, Mixalot: Guitar, Mixalot: Bus, Mixalot: Mix Master and Mixalot: Loud.
//
// Only NAMES live here: what the host shows, the title on the panel, the patch
// folder. Patch folder names stay written out in the processors as well,
// because tools/check-names.js reads them there.
//
// "Mixalot: Mix Master" commands the buses' mix; "Mixalot: Master" is Spor's
// and Sigt's mastering chain, a different thing.

#ifndef DE_FAMILY
 #define DE_FAMILY 0
#endif

#define MX_BUS_NAME            "Mixalot: Bus"
#define MX_BUS_FOLDER          "Mixalot Bus"
#define MX_MASTER_NAME         "Mixalot: Mix Master"
#define MX_MASTER_FOLDER       "Mixalot Mix Master"

//  THE PANEL TITLE, top left: the quiet prefix MX_TITLE_PREFIX, then the big
//  word (MX_*_TITLE_WORD), sized to fit its space (MixalotTitle.h). MX_*_TITLE
//  is what it reads. The line under it (MX_*_SUBTITLE, then the build id) says
//  what the plug-in is for, and never repeats MIXALOT.
#define MX_TITLE_PREFIX        "MIXALOT:"
#define MX_BUS_TITLE           "MIXALOT: BUS"
#define MX_BUS_TITLE_WORD      "BUS"
#define MX_BUS_SUBTITLE        "BUS CHANNEL  "
#define MX_MASTER_TITLE        "MIXALOT: MIX MASTER"
#define MX_MASTER_TITLE_WORD   "MIX MASTER"
#define MX_MASTER_SUBTITLE     "MASTER BUS  "
#define MX_LOUD_NAME           "Mixalot: Loud"
#define MX_LOUD_FOLDER         "Mixalot Loud"
#define MX_LOUD_TITLE_WORD     "LOUD"
#define MX_LOUD_SUBTITLE       "LAST ON THE MASTER  "

//  the track plug-in is built twice from one source: for drums and for guitars
//  and basses (engine/de_family.h)
#if DE_FAMILY == 1
 #define MX_DRUM_NAME          "Mixalot: Guitar"
 #define MX_DRUM_FOLDER        "Mixalot Guitar"
 #define MX_DRUM_TITLE         "MIXALOT: GUITAR"
 #define MX_DRUM_TITLE_WORD    "GUITAR"
 #define MX_DRUM_SUBTITLE      "GUITAR & BASS  "
#else
 #define MX_DRUM_NAME          "Mixalot: Drum"
 #define MX_DRUM_FOLDER        "Mixalot Drum"
 #define MX_DRUM_TITLE         "MIXALOT: DRUM"
 #define MX_DRUM_TITLE_WORD    "DRUM"
 #define MX_DRUM_SUBTITLE      "ACOUSTIC DRUMS  "
#endif
