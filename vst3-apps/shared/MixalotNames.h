#pragma once

// MIXALOT - the names (MIXALOT-DESIGN.md section 12a). One source builds two
// products for each of the drum, bus and master plug-ins: the first names
// (DrumEQ, Bus Strip, Mix Master - kept installed, projects use them) and the
// Mixalot names. MIXALOT_BRAND is set per CMake target.
//
// Only NAMES live here: what the host shows, the title on the panel, the patch
// folder. Sentences on the panels say "the master", "every bus", so they fit
// both. Patch folder names stay written out in the processors as well (an #if
// per call), because tools/check-names.js reads them there.

//  The master is "Mixalot: Mix Master" since 2026-12-23 (Peter): it commands the
//  buses' mix, while "Mixalot: Master" is Tidespor's and Tidemix's mastering chain.
//  The plug-in's code (MxMa) is unchanged, so projects keep it.

#ifndef MIXALOT_BRAND
 #define MIXALOT_BRAND 0
#endif

#ifndef DE_FAMILY
 #define DE_FAMILY 0
#endif

//  Mixalot: Guitar (DE_FAMILY 1) is built from DrumEQ's source: the drum
//  plug-in's names, its own words
#if DE_FAMILY == 1
 #define MX_DRUM_NAME     "Mixalot: Guitar"
 #define MX_DRUM_FOLDER   "Mixalot Guitar"
 #define MX_BUS_NAME      "Mixalot: Bus"
 #define MX_BUS_FOLDER    "Mixalot Bus"
 #define MX_MASTER_NAME   "Mixalot: Mix Master"
 #define MX_MASTER_FOLDER "Mixalot Mix Master"
#elif MIXALOT_BRAND
 #define MX_DRUM_NAME     "Mixalot: Drum"
 #define MX_DRUM_FOLDER   "Mixalot Drum"
 #define MX_BUS_NAME      "Mixalot: Bus"
 #define MX_BUS_FOLDER    "Mixalot Bus"
 #define MX_MASTER_NAME   "Mixalot: Mix Master"
 #define MX_MASTER_FOLDER "Mixalot Mix Master"
#else
 #define MX_DRUM_NAME     "DrumEQ"
 #define MX_DRUM_FOLDER   "DrumEQ"
 #define MX_BUS_NAME      "Bus Strip"
 #define MX_BUS_FOLDER    "Bus Strip"
 #define MX_MASTER_NAME   "Mix Master"
 #define MX_MASTER_FOLDER "Mix Master"
#endif

//  THE PANEL TITLE, top left. The whole title (MX_*_TITLE) is what it reads; on
//  the Mixalot builds it is drawn as the quiet prefix MX_TITLE_PREFIX ("MIXALOT:")
//  followed by the big word (MX_*_TITLE_WORD), sized to fit its space
//  (MixalotTitle.h). The first-name builds draw MX_*_TITLE as before, unchanged.
//  The line under the title (MX_*_SUBTITLE, then the build id) says what the
//  plug-in is for, and never repeats MIXALOT.
#if MIXALOT_BRAND
 #define MX_TITLE_PREFIX        "MIXALOT:"
#if DE_FAMILY == 1
 #define MX_DRUM_TITLE          "MIXALOT: GUITAR"
 #define MX_DRUM_TITLE_WORD     "GUITAR"
#else
 #define MX_DRUM_TITLE          "MIXALOT: DRUM"
 #define MX_DRUM_TITLE_WORD     "DRUM"
#endif
 #define MX_BUS_TITLE           "MIXALOT: BUS"
 #define MX_BUS_TITLE_WORD      "BUS"
 #define MX_MASTER_TITLE        "MIXALOT: MIX MASTER"
 #define MX_MASTER_TITLE_WORD   "MIX MASTER"
#if DE_FAMILY == 1
 #define MX_DRUM_SUBTITLE       "GUITAR & BASS  "
#else
 #define MX_DRUM_SUBTITLE       "ACOUSTIC DRUMS  "
#endif
 #define MX_BUS_SUBTITLE        "BUS CHANNEL  "
 #define MX_MASTER_SUBTITLE     "MASTER BUS  "
#else
 #define MX_TITLE_PREFIX        ""
 #define MX_DRUM_TITLE          "DRUMEQ"
 #define MX_DRUM_TITLE_WORD     "DRUMEQ"
 #define MX_BUS_TITLE           "BUS STRIP"
 #define MX_BUS_TITLE_WORD      "BUS STRIP"
 #define MX_MASTER_TITLE        "MIX MASTER"
 #define MX_MASTER_TITLE_WORD   "MIX MASTER"
 #define MX_DRUM_SUBTITLE       "ACOUSTIC DRUMS  "
 #define MX_BUS_SUBTITLE        "MIXALOT SUITE  "
 #define MX_MASTER_SUBTITLE     "MIXALOT SUITE  "
#endif
