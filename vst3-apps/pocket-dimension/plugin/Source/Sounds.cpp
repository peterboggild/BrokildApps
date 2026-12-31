#include "Engine.h"
/*  The sounds: only what differs from the defaults, in real units. Choices by
    name with _ for a space. trim is written by tools/level.py.               */
namespace pd {
const std::vector<Sound>& sounds()
{
    static const std::vector<Sound> s = {
// ---- SHORT
{ "NEAR MISS", "SHORT", "A tight dense strike whose partials start apart and miss each other on the way in.", 57,
  "len=0.22 vary=35 contour=55 end=0.09 edge=70 edgelen=0.02 pshp=FALL pamt=17 pbend=-45 cshp=FALL camt=85 cbend=-20 fshp=OUT_AND_BACK famt=26 "
  "lamt=55 loose=70 shape1=58 spread1=18 copies1=3 det1=22 lev1=70 shape2=72 spread2=-34 copies2=2 lev2=75 ratio2=8.4 follow2=45 pm12=42 "
  "pm21=22 fold=24 gdens=900 gcol=3200 glev=16 gbody=45 bmix=52 bsize=7.50 bkey=50 bmat=62 bloss=0.16 bmodes=20 bcomb=25 cbody=-14 "
  "fmode=LOW fcut=2468.29 fres=34 heat=34 cshape=30 cspread=35 cbetw=35 life=60 lrate=5 techo=34 tspace=30 twhen=ALL etime=3/16 efb=42 "
  "ssize=42 sdecay=1.6 tune=-3 trim=-0.2" },
{ "INWARD", "SHORT", "A brief pull towards the listener that closes before it is understood.", 60,
  "len=0.42 vary=35 contour=-62 front=0.02 end=0.018 edge=15 pshp=RISE pamt=11 pbend=30 cshp=RISE camt=90 cbend=30 fshp=FALL famt=40 "
  "lamt=60 faraway=0 faramt=-75 loose=70 shape1=70 spread1=30 copies1=3 det1=30 shape2=56 spread2=-20 copies2=3 lev2=70 ratio2=3.7 follow2=170 "
  "pm12=36 pm21=18 fold=15 rrate=46 rrush=2.4 rirr=75 rcol=30 rlev=30 gdens=2600 gcol=3800 glev=22 gosc=26 cgrain=40 bmix=22 "
  "bmat=90 bloss=0.12 fmode=COMB fcut=420 fres=74 heat=40 cshape=30 cspread=45 cbetw=40 life=70 lrate=5 techo=8 tspace=18 twhen=END "
  "ssize=46 sdecay=1.8 tune=0 trim=-1.4" },
{ "CLOSED EARLY", "SHORT", "It turns once on itself and is shut before it has finished. Low keys give weight, short notes leave room.", 1580,
  "kinship=55 len=0.15 vary=30 tune=-15 front=0.0076 contour=5.2 end=0.21 edge=29.3 edgelen=0.0297 pshp=OUT_AND_BACK pamt=9 pbend=-10.4 "
  "cshp=SCATTER camt=75.2 cbend=-2.55 fshp=RISE famt=39.6 fbend=-30.1 lshp=FALL lamt=67.8 loose=79.8 width=69.7 rrate=33.1 rshape=STEPS "
  "rrush=2.69 rirr=78.7 rcol=38.6 rfil=18.1 rlev=19.8 shape1=22.1 copies1=1 lev1=38.3 shape2=27.1 copies2=2 det2=10.6 lev2=80 ratio2=8.9 "
  "follow2=-70 pm12=43.3 pm21=13.2 gdens=109 gcol=1832 glev=7.66 gosc=6.35 fmode=LOW fcut=972 fres=32.3 heat=39.2 cshape=28.6 cbetw=12.6 "
  "cgrain=76.4 life=99.5 lrate=7.59 techo=38.6 tspace=38.2 twhen=END etime=1/4 efb=44.7 ssize=65.8 sdecay=5.94 trim=-2.4" },
{ "THIN EDGE", "SHORT", "A tenth of a second of bright pressure that thickens and is cut. Play it off the beat, in pairs.", 1697,
  "kinship=60 len=0.0949 vary=30 tune=9 front=0.0011 contour=-30.7 end=0.0437 edge=64.9 edgelen=0.0137 pshp=FALL pamt=10 pbend=-9.82 "
  "cshp=FALL camt=83.1 cbend=16.3 fshp=RISE famt=7.33 fbend=19.1 lshp=FALL lamt=51.6 loose=46.2 faraway=0 width=61.6 rrate=39.2 "
  "rshape=TRIANGLE rirr=76.9 rcol=29.8 rfil=19.5 shape1=84.3 copies1=3 det1=8.3 shape2=77 lev2=61.9 ratio2=9.9 follow2=190 pm12=17.8 "
  "gdens=2069 gcol=445 glev=18.5 gosc=0.92 fmode=COMB fcut=251 fres=82.3 heat=18.7 cshape=36.6 cbetw=46.4 cgrain=5.17 life=58 lrate=8.54 "
  "techo=2.48 tspace=33.2 ssize=43.8 sdecay=1.55 trim=-0.6" },
{ "UNSAID", "SHORT", "A muffled gathering that stops where the statement should be; the room carries on. One note a bar is enough.", 2229,
  "kinship=45 len=0.21 vary=30 tune=-10 front=0.0044 contour=-50.9 end=0.0178 edge=69.9 edgelen=0.0155 pshp=SCATTER pamt=6.61 pbend=39.8 "
  "cshp=SCATTER camt=-97.9 cbend=17.1 fshp=STEPS famt=28.3 fbend=8.53 lshp=OUT_AND_BACK lamt=93.2 loose=72.9 width=98.2 rrate=28.3 "
  "rshape=TRIANGLE rrush=-2.34 rirr=97.7 rcol=8.44 rfil=4.55 rlev=46.5 shape1=30 lev1=50.4 shape2=59.5 lev2=85 ratio2=22.8 follow2=40 "
  "pm12=0.0639 selfm=14.7 sync=69.1 gdens=16 gcol=2327 glev=13.1 gosc=2.68 fmode=LOW fcut=841 fres=15.1 heat=36.2 cshape=30.7 cbetw=12.7 "
  "cgrain=45.1 life=54.6 lrate=7.99 techo=30.9 tspace=46.6 twhen=END etime=1/4 efb=42.6 ssize=63.5 sdecay=3.53 trim=6.5" },
{ "TWICE REMOVED", "SHORT", "Two uneven moments with a hole between them, each in another part of the spectrum. Let it ring out.", 1230,
  "kinship=60 len=0.45 vary=30 tune=-12 front=0.0022 contour=6.75 end=0.28 edge=25.2 edgelen=0.0505 pshp=SCATTER pamt=5.45 pbend=-33 "
  "cshp=SCATTER camt=-99.7 cbend=4.03 fshp=SCATTER famt=-47.7 fbend=-15 lshp=SCATTER lamt=94.6 loose=87.2 faraway=0 width=55.5 rrate=11 "
  "rshape=STEPS rirr=89.6 rcol=31.6 rfil=4.25 shape1=9.78 spread1=-26.8 copies1=1 det1=13 shape2=1.81 lev2=66.8 ratio2=16.7 follow2=150 "
  "pm12=8.01 fold=9.68 gdens=436 gcol=928 glev=14.6 gosc=9.5 bmix=41.2 bsize=14.6 bmat=58 bloss=0.18 fmode=BAND fcut=5776 fres=1.12 "
  "heat=32.2 cshape=27.2 cbetw=48.8 cgrain=-41 cbody=27.9 life=61.3 lrate=7.7 techo=24.3 tspace=31.4 twhen=END etime=3/8 efb=40.1 "
  "ssize=74.8 sdecay=5.5 trim=-2.3" },
{ "AFTERWARD", "SHORT", "Brief in itself, but its first moment swells back into the next line. Play it early in the bar.", 770,
  "kinship=50 len=0.1 vary=30 tune=9 front=0.0082 contour=-0.94 end=0.25 edge=83.3 edgelen=0.0348 pshp=STEPS pamt=15.3 pbend=9.12 "
  "cshp=OUT_AND_BACK camt=85.1 cbend=-5.37 fshp=STEPS famt=-18.5 fbend=-9.77 lshp=SCATTER lamt=61 loose=77.8 faraway=20 width=82.5 "
  "rrate=14.9 rshape=STEPS rirr=70.6 rcol=39.5 rfil=12 shape1=41.2 spread1=-7.58 shape2=14.8 copies2=2 lev2=80 ratio2=6.6 follow2=45 "
  "pm12=6.53 pm21=2.72 ring=71.7 gdens=558 gcol=2635 gosc=9.04 bmix=29.1 bsize=4.86 bmat=77 bloss=0.16 bmodes=20 bcomb=45 fmode=NOTCH_PAIR "
  "fcut=1629 fres=12.1 fsep=12.8 heat=31.5 cling=21.2 cshape=26.8 cbetw=22.6 cgrain=68.1 cbody=-13.6 life=63.9 lrate=5.68 techo=0 "
  "tspace=6.92 rift=63.4 ssize=38.9 sdecay=0.76 trim=-6.1" },
{ "SMALL REMAIN", "SHORT", "A dry knot of short resonances with no centre. Runs of close keys make a figure of relatives.", 1155,
  "kinship=65 len=0.0728 vary=40 tune=-15 front=0.0105 contour=2.67 end=0.21 edge=58 edgelen=0.0247 pshp=OUT_AND_BACK pamt=7.03 pbend=21.2 "
  "cshp=SCATTER camt=-92.4 cbend=13.3 fshp=SCATTER famt=37.6 fbend=-9.57 lshp=WANDER lamt=43.6 loose=73.7 faraway=0 width=61.3 rrate=12.9 "
  "rshape=TRIANGLE rirr=87.1 rcol=33.3 rfil=4.75 shape1=67.4 lev1=16.9 shape2=41.5 lev2=17.3 ratio2=18.6 follow2=-70 gdens=1670 gcol=3114 "
  "gwand=87.5 glev=6.54 gbody=77.8 gosc=2.03 bmix=77.1 bsize=10.2 bkey=100 bmat=71.2 bloss=0.26 bmodes=24 bcomb=10 fmode=BAND fcut=1516 "
  "fres=27.5 heat=16.3 cshape=38.8 cbetw=39.5 cgrain=-46.1 cbody=-14.1 life=53.3 lrate=3.91 techo=14.9 tspace=25.7 ssize=32.5 sdecay=1.68 "
  "trim=0.4" },
{ "INTO CLOSE", "SHORT", "It comes nearer in three uneven steps and stands there for an instant. Works as a pickup.", 3677,
  "kinship=50 len=0.23 vary=25 tune=2 front=0.0009 contour=-45.8 end=0.0304 edge=71 edgelen=0.0188 pshp=STEPS pamt=15.6 pbend=-18.9 "
  "cshp=RISE camt=77.3 cbend=-1.87 fshp=SCATTER famt=-33.9 fbend=4.37 lshp=OUT_AND_BACK lamt=-89.4 loose=78.9 faraway=20 width=98.6 "
  "rrate=36.6 rshape=TRIANGLE rrush=-0.97 rirr=79 rcol=7.49 rfil=17.8 rlev=47.5 shape1=33.2 spread1=58.6 copies1=1 det1=8.16 shape2=67.3 "
  "spread2=24.3 copies2=2 lev2=53.5 ratio2=9.7 follow2=-100 pm12=5.83 pm21=8.48 gdens=785 gcol=609 gosc=9.72 fmode=BAND fcut=1977 fres=20.1 "
  "heat=41.8 cshape=33.3 cbetw=25.9 cgrain=-45.8 life=88.3 lrate=3.74 techo=9.22 tspace=58.1 ssize=79.7 sdecay=5.35 stone=45.5 spre=70 "
  "trim=1.3" },
{ "COMPACT", "SHORT", "The densest and driest of the short ones: everything within eighty milliseconds. For fast patterns.", 21,
  "kinship=70 len=0.0814 vary=15 tune=2 front=0.0127 contour=-42.4 end=0.0466 edge=72.9 edgelen=0.079 pshp=OUT_AND_BACK pamt=4.91 pbend=-27 "
  "cshp=STEPS camt=77.5 cbend=26.9 fshp=SCATTER famt=42.7 fbend=-8.61 lshp=FALL lamt=-61 loose=65.5 faraway=5 width=84.4 rrate=43.6 "
  "rshape=STEPS rirr=73.7 rcol=19.6 rfil=8.6 rlev=46.6 shape1=51.8 spread1=-53.8 copies1=3 det1=16.9 shape2=50.9 spread2=-51.6 copies2=3 "
  "lev2=67.8 ratio2=16.4 follow2=-70 pm12=8.1 pm21=11.2 gdens=17.2 gcol=719 gosc=13.7 bmix=23.8 bsize=3.7 bkey=50 bmat=21.5 bloss=0.82 "
  "bmodes=12 bcomb=0 fmode=BAND fcut=886 fres=48.2 heat=39.8 cshape=23.2 cbetw=31.3 cgrain=32.3 cbody=28.8 life=62.9 lrate=7.39 techo=0 "
  "tspace=4.96 ssize=25.6 sdecay=0.98 trim=4.7" },
// ---- FALLING
{ "LONG SLANT", "FALLING", "A wide mass leans over for a bar: its partials sink together while the notes under them drift apart.", 50,
  "lensync=1_BAR vary=20 contour=12 front=0.012 end=0.3 edge=30 edgelen=0.06 pshp=FALL pamt=11 pbend=-10 cshp=FALL camt=100 fshp=WANDER famt=30 "
  "fbend=15 lamt=75 loose=100 width=85 shape1=46 spread1=-46 copies1=3 det1=24 lev1=80 shape2=36 spread2=-20 copies2=2 det2=22 lev2=78 "
  "ratio2=9.3 follow2=-70 pm12=16 pm21=9 fold=8 rrate=3.1 rshape=STEPS rirr=90 rcol=16 rfil=12 rlev=34 gdens=300 gcol=2600 gfocus=50 "
  "gwand=80 glev=5 gosc=5 cgrain=60 bmix=36 bsize=-7 bmat=84 bloss=0.7 bmodes=20 bcomb=10 cbody=31 fmode=NOTCH_PAIR fcut=1093.17 fres=10 "
  "fsep=22 heat=24 cshape=26 cspread=100 cbetw=16 life=85 lrate=2.6 techo=22 tspace=45 etime=1/4 efb=48 estep=DRIFT ssize=70 sdecay=4.5 "
  "tune=-10 trim=-4.2" },
{ "LOSS OF SCALE", "FALLING", "What starts as many small things ends as one very large one.", 40,
  "len=1.9 vary=25 contour=-6 front=0.002 end=0.7 edge=30 edgelen=0.02 pshp=BOUNCE pamt=9 cshp=FALL camt=100 cbend=-35 fshp=STEPS famt=46 "
  "fbend=-20 lamt=75 loose=60 faramt=45 width=90 shape1=30 spread1=-56 copies1=2 det1=14 lev1=80 shape2=70 spread2=-34 copies2=2 det2=20 "
  "lev2=66 ratio2=8.2 follow2=-90 pm12=12 pm21=6 sync=30 rrate=9 rrush=-1.5 rirr=100 rshape=STEPS rcol=30 rfil=16 rlev=48 gdens=26 "
  "gcol=500 gfocus=65 gwand=80 glev=14 gosc=2 cgrain=100 gbody=60 bmix=58 bsize=-26 bmat=62 bloss=1.1 bmodes=20 bcomb=8 cbody=48 "
  "fmode=LOW fcut=494.975 fres=46 heat=32 cshape=44 cspread=100 cbetw=18 life=80 lrate=2 techo=14 tspace=50 ssize=85 sdecay=6 stone=38 "
  "lowcut=60 tune=-20 trim=-8.1" },
{ "GIVING WAY", "FALLING", "A tied, knotted tone slips half a bar downwards and loses its grip as it goes.", 3098,
  "kinship=40 lensync=1/2 vary=30 tune=9 front=0.0594 contour=-14.6 end=0.24 edge=25.2 edgelen=0.0101 pshp=FALL pamt=8.98 pbend=44.2 "
  "cshp=RISE camt=96.1 cbend=-9.34 fshp=STEPS famt=44.9 fbend=-33.7 lshp=OUT_AND_BACK lamt=73.6 loose=95.4 faraway=5 width=87.6 rrate=11.7 "
  "rshape=TRIANGLE rrush=-1 rirr=62.2 rcol=37.1 rfil=10.5 rlev=27.8 shape1=23.7 lev1=45.6 shape2=72 lev2=85 ratio2=10.5 follow2=0 pm12=31.1 "
  "selfm=17.9 sync=87.2 gdens=1885 gcol=1561 glev=8.53 gosc=11.5 bmix=37.4 bsize=-20.6 bkey=50 bmat=66 bloss=0.64 bmodes=20 fmode=LOW "
  "fcut=436 fres=37.7 heat=26 cshape=38 cbetw=16.4 cgrain=11.5 cbody=-11 life=65.5 lrate=2.02 techo=16.7 tspace=28.8 ssize=45.7 sdecay=2.45 "
  "trim=-5.5" },
{ "LOWER AGAIN", "FALLING", "Two bars down through three separate densities; the gaps between them are part of the fall.", 3856,
  "lensync=2_BARS vary=40 tune=2 front=0.0076 contour=17.3 end=0.53 edge=37.1 edgelen=0.0175 pshp=STEPS pamt=7.93 pbend=-8.24 cshp=FALL "
  "camt=86.3 cbend=7.24 fshp=SCATTER famt=-47.9 fbend=13.4 lshp=SCATTER lamt=72.4 loose=61.7 faraway=20 width=63.5 rrate=3.89 rshape=STEPS "
  "rrush=-1.37 rirr=75.6 rcol=0.0441 rfil=13.2 shape1=16.8 copies1=1 shape2=34.7 lev2=80 ratio2=6.6 follow2=160 pm12=31.3 pm21=3.82 "
  "ring=86.2 gdens=657 gcol=404 gosc=3.55 bmix=24 bsize=1.2 bkey=50 bmat=39.8 bloss=0.0909 bcomb=75 fmode=LOW fcut=455 fres=42.2 heat=13.2 "
  "cshape=34.1 cbetw=49.6 cgrain=-34 cbody=-0.75 life=81.3 lrate=1.57 techo=15 tspace=38.4 ssize=68.4 sdecay=2.98 trim=-3.8" },
{ "SETTLED BELOW", "FALLING", "A bright spread closes in on one low place and rests there. Good on the first beat after a break.", 1699,
  "kinship=40 len=0.72 vary=40 front=0.0326 contour=-12.1 end=1.14 edge=31.3 edgelen=0.015 pshp=FALL pamt=14.4 pbend=-5.04 cshp=FALL "
  "camt=97.4 cbend=-30 fshp=RISE famt=-35.2 fbend=33.4 lshp=FALL lamt=74.9 loose=90.9 faraway=20 width=59.9 rrate=19.5 rshape=STEPS "
  "rrush=2.45 rirr=75.1 rcol=20.1 rfil=18 shape1=48.5 spread1=-2.83 lev1=42.5 shape2=43 lev2=41.3 ratio2=20.8 follow2=160 gdens=6365 "
  "gcol=3321 gfocus=50.4 gwand=63.1 glev=36.6 gosc=22.6 bmix=40.9 bsize=-2.72 bkey=100 bmat=65.1 bloss=1.06 bmodes=12 bcomb=75 fmode=LOW "
  "fcut=392 fres=54.3 heat=22.6 cshape=44.4 cbetw=16.2 cgrain=-50.4 cbody=-22.4 life=55.7 lrate=5.33 techo=26.4 tspace=39.8 twhen=ALL "
  "etime=3/8 efb=31 ssize=82.9 sdecay=3 trim=-1.8" },
{ "ONE REMAINS", "FALLING", "Most of it falls away under a tone that will not move. Try it against a held bass.", 2338,
  "len=0.78 vary=40 tune=9 front=0.0271 contour=32.6 end=0.11 edge=4 edgelen=0.0569 pshp=FALL pamt=13.7 pbend=22.2 cshp=OUT_AND_BACK "
  "camt=75.2 cbend=30.3 fshp=WANDER famt=46.5 fbend=34.1 lshp=OUT_AND_BACK lamt=62.9 loose=58.2 width=59 rrate=2.13 rshape=STEPS rirr=92.4 "
  "rcol=8.97 rfil=9.85 shape1=41.1 shape2=57.7 copies2=2 lev2=58.7 ratio2=11.6 pm21=5.82 selfm=30.2 gdens=8936 gcol=508 glev=2.02 gosc=18 "
  "fmode=LOW fcut=667 fres=8.21 heat=13.8 cshape=31.3 cbetw=44.3 cgrain=19.4 life=77.5 lrate=1.2 techo=32.6 tspace=32.1 twhen=START "
  "etime=1/4 efb=44.3 ssize=71.7 sdecay=3.38 trim=-3.6" },
{ "THINNED OUT", "FALLING", "A bar of fine matter sinking through the whole range and dissolving low down.", 173,
  "kinship=45 lensync=1_BAR vary=20 tune=5 front=0.0141 contour=23 end=0.14 edge=0 pshp=FALL pamt=21 pbend=-25 cshp=FALL camt=91.1 "
  "cbend=7.88 fshp=STEPS famt=41.1 fbend=-32.2 lshp=FALL lamt=70.4 loose=74.7 faraway=0 width=82.8 rrate=11.7 rshape=STEPS rirr=93.7 "
  "rcol=32.2 rfil=8.85 lev1=0 lev2=0 gdens=1352 gcol=874 gfocus=74.3 gwand=86.3 glev=74.4 gbody=96 bmix=53.5 bsize=-9.34 bmat=76.5 "
  "bloss=0.59 bcomb=75 fmode=BAND fcut=375 fres=39.4 heat=10.8 cgrain=60.8 cbody=-23.3 life=50 lrate=2.18 techo=23.6 tspace=48 twhen=ALL "
  "etime=1/4 efb=34.8 ssize=76.6 sdecay=4.19 trim=-6.8" },
{ "LET DOWN", "FALLING", "Sinks by steps, hesitates, then finds the ground all at once. Leave the next beat empty.", 3598,
  "kinship=40 len=0.95 vary=15 tune=-3 front=0.0373 contour=17.7 end=0.91 edge=43.8 edgelen=0.0486 pshp=STEPS pamt=15.7 pbend=2.34 "
  "cshp=OUT_AND_BACK camt=81.6 cbend=-8.61 fshp=FALL famt=42.5 fbend=-3.08 lshp=FALL lamt=-98.2 loose=65.9 width=64.9 rrate=2.11 "
  "rshape=STEPS rirr=93.4 rcol=25.6 rfil=19.7 rlev=38 shape1=55.3 spread1=-15.1 lev1=51.2 shape2=32.4 lev2=14.2 ratio2=17.7 follow2=160 "
  "gdens=798 gcol=2466 gfocus=48.1 gwand=80.9 glev=45.6 gosc=37.6 bmix=37.8 bsize=1.18 bmat=62.3 bloss=0.29 bmodes=12 fmode=LOW fcut=943 "
  "fres=36.2 heat=48.9 cshape=25.6 cbetw=29.8 cgrain=-45.8 cbody=11.6 life=87.3 lrate=1.51 techo=0.0734 tspace=21.5 ssize=27.8 sdecay=1.59 "
  "trim=-7.4" },
{ "UNEVEN DESCENT", "FALLING", "Down, back up a little, down again, with repeats that sink by fifths after it.", 2260,
  "lensync=1/2 vary=20 front=0.0051 contour=-13.7 end=0.67 edge=33.9 edgelen=0.0153 pshp=BOUNCE pamt=9 pbend=-8.05 cshp=WANDER camt=84.5 "
  "cbend=2.6 fshp=WANDER famt=23.3 fbend=23.5 lshp=OUT_AND_BACK lamt=-51.5 loose=87.6 width=92 rrate=3.61 rshape=TRIANGLE rirr=95.8 "
  "rcol=40.1 rfil=7.24 shape1=9.3 copies1=1 lev1=28.5 shape2=28.2 copies2=2 det2=6.38 lev2=80 ratio2=5.2 follow2=160 pm12=45.3 pm21=32.1 "
  "gdens=113 gcol=1362 gosc=11.1 fmode=BAND fcut=389 fres=44.6 heat=30.1 cshape=18.9 cbetw=25.5 cgrain=66.1 life=85.7 lrate=2.07 techo=53.5 "
  "tspace=20.9 etime=1/8T efb=45.6 estep=FIFTH_DOWN ecross=90.1 ssize=43.2 sdecay=2.05 trim=-5.2" },
{ "LESSER RETURN", "FALLING", "Each rebound is lower and hollower than the last, over one bar. Change key on every second one.", 55,
  "kinship=45 lensync=1_BAR vary=25 tune=-3 front=0.0157 contour=12.4 end=0.25 edge=26.6 edgelen=0.0193 pshp=BOUNCE pamt=14.2 pbend=5.37 "
  "cshp=SCATTER camt=91.6 cbend=-6.64 fshp=WANDER famt=23.2 fbend=-14.3 lshp=SCATTER lamt=70.4 loose=74.3 faraway=20 width=84 rrate=1.76 "
  "rshape=STEPS rirr=97.3 rcol=44.8 rfil=2.52 shape1=65.9 copies1=3 det1=23.7 shape2=43.8 lev2=58.1 ratio2=6.66 follow2=45 pm12=7.12 "
  "gdens=1372 gcol=4180 glev=16.4 gosc=17 bmix=30.1 bsize=-11.2 bmat=89.3 bloss=0.61 fmode=COMB fcut=227 fres=87.5 heat=48.6 cshape=28.6 "
  "cbetw=40.8 cgrain=-3.34 cbody=24.7 life=57.5 lrate=2.96 techo=23.4 tspace=46.1 twhen=END etime=3/8 efb=34.7 ssize=60.1 sdecay=5.2 "
  "trim=-8.0" },
// ---- RISING
{ "UNDRAWN", "RISING", "Thin dust gathers into one tone over two bars and stops on the line.", 57,
  "lensync=2_BARS land=2_BARS vary=15 contour=-55 front=0.4 end=0.05 edge=0 pshp=RISE pamt=22 pbend=45 cshp=FALL camt=95 cbend=15 fshp=RISE "
  "famt=44 fbend=20 lamt=60 loose=100 shape1=52 spread1=0 copies1=4 det1=18 lev1=80 shape2=62 spread2=0 copies2=3 lev2=70 ratio2=7.02 "
  "follow2=135 pm12=12 pm21=8 rrate=2.4 rrush=3.2 rirr=65 rshape=STEPS rlev=45 rcol=28 rfil=10 rgrow=40 gdens=900 gcol=4200 gfocus=45 "
  "gwand=70 glev=34 gosc=30 cgrain=-85 bmix=34 bsize=4.00 bkey=100 bmat=30 bloss=0.8 cbody=17 fmode=LOW fcut=8544.08 fres=42 heat=30 "
  "cshape=35 cspread=80 cbetw=45 life=70 lrate=2 techo=20 tspace=40 twhen=END ssize=66 sdecay=3.8 sshim=20 tune=-3 trim=-5.0" },
{ "FROM UNDER", "RISING", "Pressure rises out of the lowest register and comes back once more on the bar.", 1706,
  "len=1.38 vary=20 tune=-19 front=0.62 contour=-61.1 end=0.0184 edge=0 pshp=RISE pamt=17 pbend=-38.5 cshp=RISE camt=88.5 cbend=25.7 "
  "fshp=RISE famt=43.9 fbend=-4.82 lshp=SCATTER lamt=74 loose=99.7 faraway=5 width=99.8 rrate=27.7 rshape=STEPS rrush=1.25 rirr=73.4 "
  "rgrow=29.2 rcol=38.2 rfil=17.3 rlev=27.6 shape1=54.8 spread1=-61.9 copies1=3 det1=35 shape2=61.8 spread2=-48.8 copies2=3 lev2=62.4 "
  "ratio2=8.4 follow2=45 pm12=14.4 pm21=12.7 gdens=57 gcol=1606 gosc=9.45 fmode=NOTCH_PAIR fcut=2634 fres=6.9 fsep=31.3 heat=40.5 cshape=32 "
  "cbetw=29.8 cgrain=47.5 life=58.3 lrate=0.97 techo=18.1 tspace=41.9 twhen=END rift=65.8 ssize=59.6 sdecay=2.66 trim=0.6" },
{ "BRIEF ASCENT", "RISING", "A second-long climb by uneven treads that opens at the top and stays open in the room.", 137,
  "kinship=45 len=1.09 vary=30 tune=5 front=0.58 contour=-39.7 end=0.0077 edge=0 pshp=STEPS pamt=6.32 pbend=-29.6 cshp=STEPS camt=89.8 "
  "cbend=-17 fshp=WANDER famt=42.8 fbend=-28.1 lshp=FALL lamt=65.2 loose=63.7 faraway=5 width=87.2 rrate=0.84 rshape=STEPS rrush=0.84 "
  "rirr=91.6 rgrow=41.9 rcol=37.1 rfil=1.24 rlev=24.2 shape1=33.6 shape2=25.1 lev2=80 ratio2=22.3 pm12=30.2 pm21=2.36 ring=81 gdens=312 "
  "gcol=4013 glev=4.97 gosc=6.04 fmode=BAND fcut=1345 fres=16.6 heat=29.9 cshape=24.5 cbetw=17.9 cgrain=68.7 life=96.5 lrate=0.75 "
  "techo=5.58 tspace=42.4 twhen=END ssize=50 sdecay=3.87 trim=-6.1" },
{ "NARROWED", "RISING", "Many resonances drawn together and upward until the line. Press it anywhere in the two bars before.", 3047,
  "kinship=30 lensync=1_BAR land=2_BARS vary=20 tune=-5 front=0.22 contour=-61.4 end=0.0214 edge=0 pshp=RISE pamt=13.9 pbend=8.28 "
  "cshp=STEPS camt=76.8 cbend=-14.7 fshp=RISE famt=46.1 fbend=-20.3 lshp=FALL lamt=-44.1 loose=79.1 width=56.8 rrate=1.33 rshape=TRIANGLE "
  "rrush=3.03 rirr=94.5 rgrow=45.5 rcol=8.2 rfil=3.97 rlev=26 shape1=51.5 lev1=10.1 shape2=55.5 lev2=15.2 ratio2=16.3 gdens=1041 gcol=3607 "
  "gwand=78.6 glev=11.3 gbody=82.1 gosc=3.49 bmix=90.7 bsize=-2.93 bkey=100 bmat=74.1 bloss=0.39 bcomb=0 fmode=LOW fcut=1230 fres=8.92 "
  "heat=15.3 cshape=37.6 cbetw=34.5 cgrain=16.7 cbody=13 life=94.6 lrate=1.54 techo=0 tspace=10.7 twhen=END ssize=35.5 sdecay=0.65 trim=10.3" },
{ "ALL THE WAY", "RISING", "Two bars of slow thickening with a hollow core; the whole room leans into the line.", 627,
  "kinship=25 lensync=2_BARS land=2_BARS vary=15 tune=-3 front=0.33 contour=-41.3 end=0.0158 edge=0 pshp=RISE pamt=7.9 pbend=15.2 "
  "cshp=SCATTER camt=73.4 cbend=-12.4 fshp=RISE famt=22.8 fbend=4.64 lshp=WANDER lamt=-43.8 loose=65.3 faraway=0 width=56.7 rrate=2.55 "
  "rshape=STEPS rrush=2.89 rirr=64.5 rgrow=18.4 rcol=6.87 rfil=4.68 rlev=50 shape1=60 copies1=3 det1=26.7 shape2=77.1 lev2=73.5 ratio2=11.5 "
  "follow2=45 pm12=15.4 gdens=584 gcol=4545 glev=25.8 gosc=33.9 bmix=31.9 bsize=13.2 bkey=50 bmat=63.6 bloss=0.63 bmodes=20 bcomb=75 "
  "fmode=COMB fcut=296 fres=79.3 heat=10.4 cshape=41.8 cbetw=47.5 cgrain=-32.7 cbody=-22.1 life=53.1 lrate=4.93 techo=9.99 tspace=31 "
  "twhen=END rift=63.3 ssize=46.7 sdecay=1.98 trim=-7.5" },
{ "OPEN END", "RISING", "Rough lines climb past each other for up to four bars and end without closing.", 3691,
  "kinship=30 lensync=4_BARS land=BAR vary=30 tune=-7 front=0.0778 contour=-27.8 end=0.0219 edge=0 pshp=RISE pamt=24.5 pbend=-27.9 "
  "cshp=WANDER camt=86.6 cbend=33.4 fshp=WANDER famt=19.6 fbend=8.97 lshp=WANDER lamt=-50.3 loose=55.5 faraway=5 width=55.9 rrate=18.1 "
  "rshape=TRIANGLE rrush=2.69 rirr=85.8 rgrow=22.6 rcol=21.5 rfil=19.1 shape1=12.8 spread1=27.7 copies1=3 det1=12.3 shape2=11.8 lev2=63 "
  "ratio2=16.7 follow2=150 pm12=4.07 fold=11.9 gdens=559 gcol=1389 gosc=12.6 bmix=54.7 bsize=-0.86 bkey=50 bmat=39.8 bloss=0.39 bmodes=24 "
  "bcomb=75 fmode=NOTCH_PAIR fcut=1088 fres=46.2 fsep=32.9 heat=11 cshape=40.4 cbetw=11.8 cgrain=38.5 cbody=-23.7 life=57.3 lrate=3.99 "
  "techo=0 tspace=3.77 twhen=END rift=47.2 ssize=14.2 sdecay=1.01 trim=-4.2" },
{ "WIDER THAN BEFORE", "RISING", "It spreads as it rises, turning hollow at the edges. Ends on the bar.", 3637,
  "kinship=30 lensync=1/2 land=BAR vary=20 tune=-10 front=0.41 contour=-67.2 end=0.0061 edge=0 pshp=RISE pamt=22 pbend=16.6 cshp=WANDER "
  "camt=87.1 cbend=-32.8 fshp=RISE famt=25.9 fbend=-19 lshp=STEPS lamt=87.1 loose=80.4 width=65.7 rrate=6.3 rshape=TRIANGLE rrush=1.59 "
  "rirr=62.5 rgrow=4.08 rcol=30.5 rfil=4.04 shape1=50.8 spread1=30.7 det1=12.2 shape2=62.2 spread2=38.5 copies2=2 lev2=56.3 ratio2=21.5 "
  "follow2=160 pm12=18.1 pm21=8.11 gdens=10.2 gcol=661 gosc=8.06 fmode=LOW fcut=2748 fres=36.1 heat=14 cling=94.5 cshape=37.9 cbetw=14.1 "
  "cgrain=-59.1 life=75 lrate=1.73 techo=32 tspace=31.5 twhen=END etime=3/16 efb=50.7 ssize=72.9 sdecay=3.36 trim=-0.8" },
{ "SECOND ATTEMPT", "RISING", "It rises, breaks off, and rises again further. Three seconds, free of the beat.", 1424,
  "kinship=40 len=3.13 vary=15 tune=9 front=0.6 contour=-53.5 end=0.0296 edge=0 pshp=RISE pamt=13.6 pbend=32.8 cshp=SCATTER camt=93.1 "
  "cbend=-5 fshp=RISE famt=42.8 fbend=12.5 lshp=SCATTER lamt=94 loose=65 faraway=0 width=84.5 rrate=11.2 rshape=TRIANGLE rrush=1.44 "
  "rirr=66.7 rgrow=26.4 rcol=28.4 rfil=11 rlev=56.3 shape1=71.7 shape2=61.2 lev2=44.8 ratio2=19.7 pm21=18.7 selfm=30.2 gdens=2043 gcol=323 "
  "glev=5.74 gosc=38 bmix=28.1 bsize=-13.1 bmat=26.8 bloss=1.08 bmodes=24 bcomb=45 fmode=LOW fcut=3349 fres=6.22 heat=22.6 cshape=44.5 "
  "cbetw=31.6 cgrain=54.9 cbody=4.35 life=99.8 lrate=1.89 techo=36 tspace=37.3 twhen=END rift=53.1 etime=3/8 efb=48.6 ssize=80.6 "
  "sdecay=3.26 trim=-1.2" },
{ "ALMOST NOTHING", "RISING", "Separate dry moments that suddenly add up on the line. Quiet until its last instant.", 2318,
  "kinship=50 lensync=1/2 land=BAR vary=30 tune=9 front=0.18 contour=-49.7 end=0.0179 edge=0 pshp=STEPS pamt=23.7 pbend=-24.5 cshp=FALL "
  "camt=94.9 cbend=-4.54 fshp=WANDER famt=23 fbend=25.9 lshp=STEPS lamt=97.1 loose=55.1 faraway=5 width=71.8 rrate=8.4 rshape=STEPS "
  "rrush=3.21 rirr=63.3 rgrow=49.5 rcol=15.3 rfil=18.1 lev1=0 lev2=0 gdens=159 gcol=2176 gfocus=46.9 gwand=81.1 glev=69.2 gbody=84.8 "
  "bmix=42.8 bsize=-24.3 bkey=100 bmat=99.2 bloss=0.33 bcomb=45 fmode=LOW fcut=720 fres=16.8 heat=46.4 cling=78 cgrain=38.4 cbody=14.6 "
  "life=72.8 lrate=5.3 techo=7.65 tspace=31.6 twhen=END ssize=50.8 sdecay=3.82 trim=5.2" },
{ "GATHERED", "RISING", "Loose strands wander, cross and are pulled into one bright mass by the line.", 3526,
  "lensync=1_BAR land=2_BARS vary=30 tune=2 front=0.65 contour=-65.1 end=0.0316 edge=0 pshp=SCATTER pamt=12.9 pbend=-43.5 cshp=FALL "
  "camt=-97.4 cbend=-28.8 fshp=RISE famt=46.5 fbend=-32.6 lshp=WANDER lamt=68.3 loose=94.7 faraway=20 width=68.7 rrate=1.6 rshape=STEPS "
  "rrush=0.028 rirr=65.4 rgrow=31.2 rcol=21.1 rfil=9.17 rlev=44.9 shape1=50.6 spread1=10.9 lev1=24.1 shape2=38.2 lev2=16.8 ratio2=15.8 "
  "follow2=-100 gdens=2551 gcol=4858 gfocus=59 gwand=63.8 glev=50 gosc=33.7 fmode=LOW fcut=4784 fres=39.9 heat=50.9 cling=67.5 cshape=28.2 "
  "cbetw=10.5 cgrain=-7.18 life=86.1 lrate=0.73 techo=0 tspace=4.78 twhen=END ssize=25.1 sdecay=0.44 trim=0.4" },
// ---- TURNING
{ "OBLIQUE", "TURNING", "It leaves, turns over and comes back changed, never at an even pace.", 53,
  "len=1.35 vary=25 contour=6 front=0.006 end=0.16 edge=35 edgelen=0.02 pshp=OUT_AND_BACK pamt=9 pbend=-20 cshp=OUT_AND_BACK camt=100 fshp=OUT_AND_BACK famt=44 "
  "fbend=30 lamt=90 loose=65 width=75 shape1=16 spread1=0 copies1=1 lev1=70 shape2=24 spread2=16 copies2=2 det2=9 lev2=70 ratio2=16.7 "
  "follow2=-85 pm12=34 pm21=8 selfm=4 ring=26 rrate=13 rrush=-1.4 rirr=95 rshape=STEPS rcol=62 rfil=18 rpit=1.2 rlev=30 glev=0 "
  "gosc=3 gdens=60 bmix=36 bsize=15 bmat=60 bloss=0.10 bmodes=16 bcomb=48 cbody=-29 fmode=NOTCH_PAIR fcut=531.461 fres=0 fsep=30 heat=26 "
  "cshape=34 cspread=75 cbetw=42 life=65 lrate=3.4 techo=30 tspace=30 etime=3/16 efb=50 estep=FIFTH_DOWN ssize=55 sdecay=2.4 tune=-7 trim=-2.7" },
{ "BY STEPS", "TURNING", "Uneven treads down through one spectrum after another, cut by the song's sixteenths.", 48,
  "lensync=1_BAR vary=25 contour=15 end=0.05 edge=40 edgelen=0.02 pshp=STEPS pamt=16 cshp=STEPS camt=90 cbend=-30 fshp=SCATTER famt=26 lamt=80 "
  "loose=55 shape1=60 copies1=2 det1=10 shape2=54 copies2=2 det2=12 lev2=70 ratio2=17 follow2=-50 pm12=28 selfm=18 ring=32 sync=70 "
  "fold=20 rsync=1/16 rshape=STEPS rirr=15 rlev=88 rcol=55 rfil=22 gdens=1800 gcol=2800 glev=12 bmix=30 bsize=4 bmat=50 bloss=0.14 "
  "cbody=-16 bcomb=40 fmode=BAND fcut=1218.38 fres=26 heat=50 cshape=36 cspread=30 cbetw=36 cfold=30 life=50 lrate=4 techo=32 tspace=20 "
  "etime=3/16 efb=44 ssize=44 sdecay=1.5 tune=-12 trim=-5.0" },
{ "OUTSIDE IN", "TURNING", "Leaves the range upward, returns changed, leaves again; the middle is somewhere else each time.", 3330,
  "kinship=45 len=1.74 vary=30 tune=2 front=0.0419 contour=3.11 end=0.18 edge=2.13 edgelen=0.0125 pshp=OUT_AND_BACK pamt=-12.4 pbend=-18.8 "
  "cshp=OUT_AND_BACK camt=-77.3 cbend=-27.1 fshp=SCATTER famt=44.9 fbend=0.77 lshp=SCATTER lamt=-88.2 loose=98 faraway=0 width=88.9 "
  "rrate=6.85 rshape=STEPS rirr=76.6 rcol=7.86 rfil=18.3 rlev=11.3 shape1=65.5 lev1=13.1 shape2=57.4 lev2=16.9 ratio2=13.9 follow2=-70 "
  "gdens=65.2 gcol=1932 gwand=56 glev=18.7 gbody=80.1 gosc=8.18 bmix=88.8 bsize=-22.7 bkey=50 bmat=88.1 bloss=0.19 bmodes=24 bcomb=80 "
  "fmode=BAND fcut=3613 fres=48.1 heat=25.6 cshape=44.2 cspread=-25.2 cbetw=17.7 cgrain=-24.1 cbody=6.56 life=92.3 lrate=3.83 techo=0 "
  "tspace=11.4 ssize=12.4 sdecay=0.48 trim=-0.4" },
{ "CHANGED SIDES", "TURNING", "A dark body turns over slowly while repeats an octave up answer from the other side.", 3661,
  "kinship=40 len=1.49 vary=20 tune=-15 front=0.0813 contour=15.9 end=0.12 edge=20.7 edgelen=0.0554 pshp=OUT_AND_BACK pamt=3.39 pbend=35.7 "
  "cshp=OUT_AND_BACK camt=98.5 cbend=-9.79 fshp=SCATTER famt=29.1 fbend=6.11 lshp=STEPS lamt=51.7 loose=54.4 faraway=0 width=81.1 "
  "rrate=15.3 rshape=TRIANGLE rirr=96.9 rcol=17.3 rfil=11.4 rlev=41.3 shape1=47.3 spread1=-54.4 copies1=3 det1=21.9 shape2=55 spread2=-47.2 "
  "copies2=2 lev2=80.6 ratio2=13.7 follow2=-70 pm12=21.4 pm21=5.52 gdens=362 gcol=555 glev=8.26 gosc=3.41 bmix=51 bsize=16.7 bkey=50 "
  "bmat=45.9 bloss=1.39 bmodes=24 bcomb=45 fmode=LOW fcut=409 fres=12.8 heat=9.48 cshape=34.5 cspread=13.2 cbetw=20 cgrain=89.5 cbody=12.4 "
  "life=97.3 lrate=4.28 techo=43.8 tspace=24.9 etime=1/16 efb=51.9 estep=OCTAVE_UP ecross=90.1 ssize=53.5 sdecay=1.99 trim=1.8" },
{ "THE LONG WAY", "TURNING", "Down and back through fine bright matter in two and a half seconds. Very dry: place it in front.", 619,
  "kinship=45 len=2.33 vary=25 tune=-15 front=0.0372 contour=18.9 end=0.31 edge=3.63 edgelen=0.0338 pshp=OUT_AND_BACK pamt=-10.4 "
  "pbend=-28.7 cshp=OUT_AND_BACK camt=70.8 cbend=-12.4 fshp=SCATTER famt=22.6 fbend=-28.4 lshp=WANDER lamt=66.1 loose=72.1 faraway=0 "
  "width=61.8 rrate=1.28 rshape=TRIANGLE rrush=-1.44 rirr=90.8 rcol=26.1 rfil=9.52 shape1=55.4 spread1=-39.6 lev1=46.1 shape2=66.4 "
  "lev2=32.8 ratio2=6.09 follow2=190 gdens=666 gcol=4576 gfocus=38.1 gwand=81.1 glev=55.8 gosc=5.75 bmix=37.4 bsize=5.97 bkey=100 bmat=60.4 "
  "bloss=0.18 bmodes=12 bcomb=75 fmode=BAND fcut=5360 fres=42.4 heat=24.3 cshape=37.9 cspread=3.43 cbetw=10.8 cgrain=78.8 cbody=22.9 "
  "life=75.2 lrate=1.22 techo=0 tspace=4.14 ssize=23.4 sdecay=0.48 trim=-2.8" },
{ "REVERSED VIEW", "TURNING", "Rough, then almost gone, then rough in another way. Both halves fit half a bar.", 3544,
  "kinship=50 len=1.13 vary=25 tune=-19 front=0.0972 contour=19.1 end=0.29 edge=11.8 edgelen=0.0489 pshp=WANDER pamt=-4.36 pbend=14.9 "
  "cshp=WANDER camt=73 cbend=24.3 fshp=OUT_AND_BACK famt=-37.7 fbend=3.09 lshp=FALL lamt=-69.1 loose=52.9 faraway=5 width=78.7 rrate=8.71 "
  "rshape=STEPS rirr=83.7 rcol=0.13 rfil=19.2 rlev=35.8 shape1=44.8 shape2=89.3 copies2=2 lev2=42.6 ratio2=3.33 pm21=22 selfm=49.5 "
  "gdens=2586 gcol=1338 glev=0.0996 gosc=64.8 bmix=32.8 bsize=-1.01 bmat=49.3 bloss=0.54 bmodes=24 bcomb=0 fmode=BAND fcut=1005 fres=12.4 "
  "heat=11.5 cshape=44 cspread=78.9 cbetw=32.9 cgrain=49.3 cbody=-0.34 life=73.6 lrate=2.19 techo=0 tspace=8.87 ssize=23.4 sdecay=1.16 "
  "trim=-2.2" },
{ "INNER TURN", "TURNING", "A chordal body keeps its place while its colour walks around it. Follows the keys as pitch.", 208,
  "kinship=20 keys=PITCH len=2.72 vary=30 tune=-7 front=0.005 contour=-1.98 end=0.17 edge=1.7 edgelen=0.0353 pshp=WANDER pamt=4.49 "
  "pbend=-27.3 cshp=SCATTER camt=-99.2 cbend=33.1 fshp=WANDER famt=-40.1 fbend=-32.1 lshp=SCATTER lamt=-83.6 loose=94.7 faraway=5 "
  "width=78.2 rrate=5.69 rshape=STEPS rirr=81.7 rcol=19.5 rfil=14.3 shape1=42.8 copies1=4 det1=29.9 shape2=47.9 copies2=4 det2=25.7 "
  "lev2=65.9 ratio2=7.02 follow2=45 pm12=6.3 pm21=6.86 gdens=69.1 gcol=1712 gosc=5.02 bmix=36.2 bsize=-5.43 bkey=50 bmat=33.5 bloss=0.21 "
  "bmodes=12 bcomb=75 fmode=BAND fcut=1136 fres=28 heat=25.7 cshape=23.6 cspread=27.2 cbetw=29.8 cgrain=50.3 cbody=-8.62 life=68.9 "
  "lrate=0.78 techo=0 tspace=3.31 ssize=20.2 sdecay=1.12 trim=-7.1" },
{ "CROSSED LINES", "TURNING", "Clean strands bend away from each other and meet again lower. The clearest of the turning ones.", 3906,
  "kinship=30 len=2.54 vary=40 tune=-15 front=0.0162 contour=24.8 end=0.16 edge=40 edgelen=0.0105 pshp=OUT_AND_BACK pamt=13 pbend=4.91 "
  "cshp=WANDER camt=85.9 cbend=31.9 fshp=OUT_AND_BACK famt=22.6 fbend=-10.5 lshp=WANDER lamt=61.6 loose=81.2 faraway=20 width=85.3 "
  "rrate=0.95 rshape=TRIANGLE rirr=87.8 rcol=25.6 rfil=13.4 rlev=29.4 shape1=13.8 spread1=26.5 copies1=1 shape2=7.23 lev2=80 ratio2=15.7 "
  "follow2=160 pm12=0.39 pm21=13.5 ring=83.7 gdens=13.3 gcol=3089 gosc=2.29 bmix=17 bsize=17.2 bkey=100 bmat=67.7 bloss=0.1 bmodes=20 "
  "bcomb=45 fmode=LOW fcut=847 fres=9.88 heat=48.2 cshape=34.1 cspread=73.8 cbetw=22.3 cgrain=59.4 cbody=3.67 life=87.1 lrate=1 techo=0 "
  "tspace=6.18 ssize=11.4 sdecay=0.82 trim=-3.8" },
{ "THERE AND BACK", "TURNING", "Half a second there and back through a hollow. Repeat it with neighbouring keys.", 2956,
  "kinship=55 len=0.62 vary=25 tune=5 front=0.0463 contour=-2.27 end=0.18 edge=21.5 edgelen=0.0187 pshp=OUT_AND_BACK pamt=-6.96 pbend=19.3 "
  "cshp=OUT_AND_BACK camt=-94.3 cbend=21.7 fshp=WANDER famt=22.5 fbend=17.7 lshp=FALL lamt=61.8 loose=61 width=91.6 rrate=11 rshape=STEPS "
  "rrush=1.87 rirr=78.7 rcol=38.7 rfil=6.29 shape1=45 det1=28.2 shape2=59.8 lev2=65.6 ratio2=6.64 follow2=45 pm12=10.1 gdens=1038 gcol=1808 "
  "glev=27.6 gosc=0.51 bmix=42.6 bsize=12.6 bmat=28.5 bloss=0.19 bmodes=24 fmode=COMB fcut=181 fres=87.9 heat=29.4 cling=40.8 cshape=35.2 "
  "cspread=-77.9 cbetw=25.8 cgrain=-22.2 cbody=-4.43 life=60.6 lrate=1.16 techo=0 tspace=6.47 ssize=12.9 sdecay=0.5 trim=-5.2" },
{ "AS IF UNDECIDED", "TURNING", "It begins, withdraws, and only then becomes itself. Leave a beat before it.", 3368,
  "kinship=45 len=1.11 vary=15 tune=2 front=0.14 contour=-13.1 end=0.75 edge=25.2 edgelen=0.0238 pshp=WANDER pamt=13.6 pbend=31.8 "
  "cshp=OUT_AND_BACK camt=81.2 cbend=-2.33 fshp=OUT_AND_BACK famt=-38.6 fbend=-16.8 lshp=STEPS lamt=89.2 loose=72.2 faraway=5 width=60.8 "
  "rrate=2.87 rshape=STEPS rirr=86.8 rcol=9.35 rfil=13.1 shape1=89 shape2=61.8 copies2=2 lev2=54.9 ratio2=5.15 follow2=160 pm21=7.48 "
  "selfm=30.1 gdens=1040 gcol=308 glev=5.43 gosc=58.8 bmix=47.8 bsize=-10.9 bmat=42.1 bloss=0.68 bcomb=75 fmode=LOW fcut=5658 fres=39.5 "
  "heat=49.5 cshape=28.6 cspread=-62.4 cbetw=30.6 cgrain=2.12 cbody=11.5 life=65.5 lrate=2.64 techo=10.7 tspace=28.8 ssize=41.2 sdecay=1.57 "
  "trim=-6.8" },
// ---- DENSE
{ "PRESSED", "DENSE", "Close, hot and crowded: a mass under pressure that keeps changing its grip while its pitch hardly moves.", 45,
  "len=0.95 vary=30 contour=8 front=0.002 end=0.05 edge=60 edgelen=0.03 pshp=STEPS pamt=-5 cshp=SCATTER camt=100 fshp=SCATTER famt=34 lamt=45 "
  "loose=30 shape1=74 spread1=-62 copies1=3 det1=44 lev1=85 shape2=88 spread2=-40 copies2=3 det2=38 lev2=80 ratio2=6.3 follow2=-100 pm12=22 "
  "pm21=16 selfm=10 fold=30 rrate=23 rrush=1.6 rshape=STEPS rirr=85 rcol=35 rfil=16 rlev=70 gdens=600 gcol=900 glev=8 gosc=10 "
  "bmix=45 bsize=-16 bmat=66 bloss=0.09 bmodes=16 bcomb=75 cbody=26 fmode=LOW fcut=1156.66 fres=62 heat=64 cshape=25 cspread=35 cbetw=30 "
  "cfold=45 life=80 lrate=5 techo=12 tspace=20 ssize=28 sdecay=0.8 tune=-15 trim=-6.6" },
{ "OVERFULL", "DENSE", "Hot, wide noise with a descending order inside it. Short notes on the offbeat, low in the mix.", 2121,
  "kinship=50 len=1.17 vary=30 tune=9 front=0.0056 contour=28.3 end=0.26 edge=16.8 edgelen=0.0132 pshp=STEPS pamt=7.94 pbend=32.8 "
  "cshp=STEPS camt=83 cbend=13.4 fshp=RISE famt=-37.3 fbend=7.43 lshp=OUT_AND_BACK lamt=74.4 loose=70.9 faraway=20 width=99.9 rrate=12.5 "
  "rshape=STEPS rirr=75.9 rcol=28.1 rfil=10.2 rlev=40 shape1=67.1 copies1=1 shape2=55.1 lev2=45.2 ratio2=15.5 follow2=-100 pm21=11 "
  "selfm=49.8 fold=31.4 gdens=4886 gcol=2391 glev=11 gosc=17.5 bmix=29.1 bsize=17 bkey=100 bmat=66 bloss=0.6 bmodes=12 bcomb=0 fmode=BAND "
  "fcut=3184 fres=28.3 heat=40.6 cshape=32.4 cbetw=32.1 cfold=30.2 cgrain=31.1 cbody=-9.71 life=52.3 lrate=1.24 techo=0 tspace=4.62 "
  "ssize=37 sdecay=0.82 trim=-0.8" },
{ "TOO MANY", "DENSE", "Hundreds of small resonances stepping down together until they stop being separate.", 332,
  "kinship=50 len=1.81 vary=30 tune=-5 front=0.0064 contour=17.8 end=0.22 edge=0 pshp=STEPS pamt=2.95 pbend=10.4 cshp=FALL camt=96.2 "
  "cbend=-0.55 fshp=RISE famt=-40.4 fbend=20.6 lshp=SCATTER lamt=72.1 loose=60.8 faraway=20 width=95.6 rrate=11.7 rshape=STEPS rirr=88.5 "
  "rcol=49.7 rfil=17.9 rlev=33.3 lev1=0 lev2=0 fold=42.3 gdens=150 gcol=2937 gfocus=42 gwand=67.8 glev=68.8 gbody=69.6 bmix=70.9 "
  "bsize=-3.12 bmat=69.4 bloss=0.48 bmodes=20 bcomb=0 fmode=BAND fcut=950 fres=39.7 heat=39.5 cfold=43.7 cgrain=79.2 cbody=2.13 life=92.4 "
  "lrate=2.44 techo=21.9 tspace=39.8 ssize=54.5 sdecay=2.39 trim=-2.2" },
{ "UNDER LOAD", "DENSE", "A stretched body squeezed through a narrow opening that keeps moving.", 815,
  "kinship=45 len=0.81 vary=30 tune=-7 front=0.0108 contour=1.84 end=0.0814 edge=10.5 edgelen=0.0327 pshp=FALL pamt=5.18 pbend=-1.58 "
  "cshp=STEPS camt=-82.1 cbend=25.3 fshp=WANDER famt=34.1 fbend=-9.66 lshp=STEPS lamt=-49.8 loose=60.2 faraway=0 width=90.8 rrate=33.4 "
  "rshape=TRIANGLE rirr=85.3 rcol=34.8 rfil=13.9 rlev=29.4 shape1=28.8 spread1=33.2 det1=4.36 shape2=60 spread2=18.2 copies2=2 lev2=64.4 "
  "ratio2=5.6 follow2=45 pm12=17.4 pm21=7.91 fold=26.4 gdens=1480 gcol=5100 gosc=17.2 fmode=BAND fcut=1489 fres=6.47 heat=39.6 cshape=43 "
  "cbetw=38.3 cfold=19.8 cgrain=-45 life=89.3 lrate=2.21 techo=9.99 tspace=38.8 ssize=55.4 sdecay=2.05 trim=-6.5" },
{ "FIXED CENTRE", "DENSE", "One unmoving core and a crowd changing around it, thrown on by dotted repeats.", 3622,
  "kinship=30 len=1.93 vary=15 tune=5 front=0.0021 contour=0.54 end=0.0863 edge=33.1 edgelen=0.0107 pshp=SCATTER pamt=-1.07 pbend=28.9 "
  "cshp=STEPS camt=-85.3 cbend=2.95 fshp=WANDER famt=21.8 fbend=-4.69 lshp=WANDER lamt=-42.5 loose=68.1 faraway=20 width=67.6 rrate=9.95 "
  "rshape=STEPS rirr=76.7 rcol=26.5 rfil=17.4 rlev=68.2 shape1=50.7 lev1=42.8 shape2=74.3 copies2=2 lev2=85 ratio2=30 follow2=40 pm12=35 "
  "selfm=11.9 sync=69.4 fold=23.7 gdens=1517 gcol=3591 glev=11.6 gosc=8.03 fmode=NOTCH_PAIR fcut=2183 fres=23.8 fsep=28.2 heat=49.1 "
  "cling=68.4 cshape=24.9 cbetw=15.9 cfold=41.3 cgrain=46.1 life=97.7 lrate=0.76 techo=54.7 tspace=24 etime=1/8T efb=57.5 estep=NONE "
  "ecross=81.4 ssize=64.2 sdecay=1.84 trim=-4.5" },
{ "SLOW CROWD", "DENSE", "Two seconds of close partials pushing each other; opens in the middle and closes again.", 1242,
  "kinship=40 len=2.13 vary=40 front=0.019 contour=17 end=0.0421 edge=42.5 edgelen=0.0126 pshp=WANDER pamt=1.35 pbend=-22.3 cshp=WANDER "
  "camt=-73.4 cbend=2.28 fshp=OUT_AND_BACK famt=45.8 fbend=8.26 lshp=STEPS lamt=56 loose=47.4 width=75.1 rrate=40.3 rshape=STEPS rirr=67.5 "
  "rcol=42.9 rfil=1.35 rlev=60.5 shape1=40.4 spread1=-34.9 det1=13.7 shape2=60.5 spread2=-41.2 copies2=2 lev2=76 ratio2=6.3 follow2=-70 "
  "pm12=14.5 pm21=9 fold=43 gdens=27.1 gcol=1646 gosc=32.1 bmix=52.3 bsize=-3.42 bmat=65.8 bloss=0.47 bmodes=24 bcomb=75 fmode=LOW "
  "fcut=1050 fres=13.4 heat=41.9 cshape=41.5 cbetw=39.9 cfold=46.4 cgrain=-50 cbody=10.4 life=69 lrate=2.26 techo=0 tspace=8.98 ssize=13.9 "
  "sdecay=0.46 trim=-4.6" },
{ "PACKED", "DENSE", "Low, short and full to the edges. It takes the place of a drum fill without being one.", 2070,
  "kinship=60 len=0.55 vary=15 tune=-19 front=0.005 contour=18.9 end=0.0302 edge=35.8 edgelen=0.0397 pshp=SCATTER pamt=3.71 pbend=-35 "
  "cshp=SCATTER camt=-88.1 cbend=-20.6 fshp=STEPS famt=45 fbend=-27.1 lshp=WANDER lamt=-95.8 loose=71 faraway=0 width=68.8 rrate=28.5 "
  "rshape=STEPS rrush=-2.08 rirr=94.1 rcol=2.27 rfil=7.08 rlev=42.5 shape1=24.6 spread1=-2.7 lev1=43.7 shape2=32.3 lev2=11.1 ratio2=10.7 "
  "follow2=-100 fold=28.7 gdens=2442 gcol=3411 gfocus=48.7 gwand=64 glev=54.4 gosc=32.5 fmode=LOW fcut=1152 fres=39.5 heat=41.9 cshape=30.3 "
  "cbetw=15.5 cfold=45.2 cgrain=-77.2 life=86.7 lrate=1.21 techo=0 tspace=3.3 ssize=37.5 sdecay=0.73 trim=-1.0" },
{ "SURROUNDED", "DENSE", "Bright hollow matter with a thin line held through it, answered in fifths.", 1878,
  "kinship=40 len=2.1 vary=15 tune=9 front=0.0039 contour=14.3 end=0.0343 edge=33.6 edgelen=0.0647 pshp=STEPS pamt=1.44 pbend=-20 "
  "cshp=SCATTER camt=-86.4 cbend=26.7 fshp=WANDER famt=15.5 fbend=30.9 lshp=FALL lamt=55.6 loose=50.8 width=90 rrate=14.2 rshape=STEPS "
  "rrush=-0.0152 rirr=66.4 rcol=18.3 rfil=19.7 rlev=22.7 shape1=46.4 copies1=1 det1=24.2 shape2=44.3 lev2=50.3 ratio2=16.1 follow2=-70 "
  "pm12=12.7 fold=16.2 gdens=703 gcol=435 glev=3.93 gosc=27.1 fmode=COMB fcut=834 fres=92.8 heat=37.1 cshape=24.9 cbetw=47 cfold=38.9 "
  "cgrain=47.9 life=69.1 lrate=0.8 techo=48.6 tspace=24.8 etime=1/8 efb=58.8 estep=FIFTH_UP ecross=65.9 ssize=38.2 sdecay=2.3 trim=-8.3" },
{ "HELD DOWN", "DENSE", "A thick chordal mass that is pushed under twice and comes up hotter.", 1818,
  "len=1.19 vary=40 tune=-19 front=0.0022 contour=-14.6 end=0.0323 edge=26.2 edgelen=0.0654 pshp=SCATTER pamt=-1.72 pbend=27.6 cshp=SCATTER "
  "camt=-98 cbend=-28.2 fshp=FALL famt=24.9 fbend=22.9 lshp=WANDER lamt=79.9 loose=62.7 faraway=20 width=95.5 rrate=41.2 rshape=STEPS "
  "rrush=2.93 rirr=77.7 rcol=43.3 rfil=4.62 rlev=63.3 shape1=62.8 copies1=5 det1=27.5 shape2=47.7 copies2=3 det2=21.2 lev2=74.7 ratio2=3.16 "
  "follow2=160 pm12=12.5 pm21=6.24 fold=28.7 gdens=422 gcol=547 gosc=34.1 fmode=BAND fcut=1549 fres=28.2 heat=52.9 cshape=32.2 cspread=80 "
  "cbetw=43.6 cfold=48.4 cgrain=32.4 life=75.1 lrate=4.42 techo=0 tspace=11.4 ssize=21.1 sdecay=0.7 trim=-4.7" },
{ "BLUNT MATTER", "DENSE", "Heavy resonances driven hard, with one collapse halfway. The low keys are the best ones.", 3232,
  "kinship=50 len=1.06 vary=20 tune=-15 front=0.0182 contour=25.1 end=0.26 edge=24.4 edgelen=0.0358 pshp=STEPS pamt=3.35 pbend=-37.4 "
  "cshp=WANDER camt=-90.3 cbend=0.62 fshp=WANDER famt=45.1 fbend=22.1 lshp=SCATTER lamt=75.8 loose=49 faraway=20 width=86.8 rrate=24.2 "
  "rshape=TRIANGLE rirr=91.2 rcol=20 rfil=17.9 rlev=64.9 shape1=55.5 lev1=17.7 shape2=28.9 lev2=8.24 ratio2=14.1 follow2=160 fold=19.6 "
  "gdens=1730 gcol=3295 gwand=80 glev=19.1 gbody=84.4 gosc=30.3 bmix=94.6 bsize=-13.4 bkey=50 bmat=80.3 bloss=0.83 bmodes=24 bcomb=50 "
  "fmode=LOW fcut=2640 fres=50.6 heat=36.2 cshape=27.3 cbetw=26.1 cfold=39.4 cgrain=-36.3 cbody=-16 life=90.4 lrate=1.1 techo=0 tspace=8.25 "
  "ssize=21.2 sdecay=0.56 trim=-2.0" },
// ---- SPARSE
{ "REMAINDER", "SPARSE", "Single specks, each somewhere else in the spectrum; the gaps are part of it.", 62,
  "len=2.8 vary=70 contour=6 end=0.6 edge=0 pshp=SCATTER pamt=5 cshp=STEPS camt=100 fshp=SCATTER famt=40 fbend=-20 lamt=100 loose=60 "
  "width=100 lev1=0 lev2=0 rrate=5 rshape=STEPS rirr=100 rcol=70 rlev=60 rfil=20 gdens=10 gcol=900 gfocus=20 gwand=100 glev=62 "
  "gbody=70 cgrain=50 bmix=54 bsize=4.80 bkey=40 bmat=100 bloss=0.055 bmodes=24 bcomb=0 cbody=14 fmode=BAND fcut=931.738 fres=12 heat=44 "
  "life=100 lrate=3 techo=48 tspace=42 etime=1/8T efb=55 estep=FIFTH_DOWN ssize=74 sdecay=4 stone=62 tune=2 trim=-0.3" },
{ "LONG PAUSE", "SPARSE", "Two faint signs, a wait, and then the thing itself. It wants an empty bar around it.", 115,
  "kinship=60 len=1.66 vary=40 tune=-19 front=0.002 contour=8.03 end=0.12 edge=36.2 edgelen=0.0282 pshp=WANDER pamt=8.76 pbend=14 "
  "cshp=SCATTER camt=97.7 cbend=-25.4 fshp=RISE famt=-29.2 fbend=-14.5 lshp=STEPS lamt=86.2 loose=47.9 faraway=5 width=75.4 rrate=1.69 "
  "rshape=STEPS rirr=87.6 rcol=77.4 rfil=24.7 rlev=96.9 shape1=24.1 copies1=1 lev1=25.6 shape2=8.29 copies2=2 det2=13.2 lev2=80 ratio2=31.4 "
  "follow2=-100 pm12=62.1 pm21=22.6 gdens=14 gcol=2915 glev=10.4 gosc=1.06 bmix=26.3 bsize=14.5 bkey=100 bmat=20.5 bloss=0.15 bcomb=45 "
  "fmode=BAND fcut=3346 fres=21.2 heat=22.2 cshape=38 cbetw=10.3 cgrain=16 cbody=-18.4 life=73.3 lrate=1.97 techo=0 tspace=11.2 ssize=36.6 "
  "sdecay=1.02 trim=-1.3" },
{ "SEPARATE EVENTS", "SPARSE", "Four or five dark incidents that share nothing but the tone; repeats an octave up fill the gaps.", 1754,
  "kinship=65 len=2.29 vary=15 tune=-19 front=0.002 contour=35.4 end=0.13 edge=8.54 edgelen=0.0711 pshp=STEPS pamt=3.96 pbend=4.72 "
  "cshp=SCATTER camt=96.6 cbend=-32.3 fshp=SCATTER famt=46.3 fbend=1.26 lshp=OUT_AND_BACK lamt=81 loose=62.9 faraway=0 width=79.9 "
  "rrate=8.26 rshape=STEPS rrush=-1.78 rirr=83.9 rcol=33.4 rfil=14.1 rlev=96.2 shape1=29.6 spread1=-38.4 lev1=40.2 shape2=22.7 lev2=26.7 "
  "ratio2=25.7 follow2=45 gdens=4.4 gcol=2936 gfocus=55.3 gwand=95.7 glev=60 gosc=15.1 bmix=24.9 bsize=-1.13 bkey=100 bmat=50.9 bloss=0.33 "
  "bmodes=12 bcomb=0 fmode=LOW fcut=355 fres=14 heat=53 cshape=21 cbetw=33.8 cgrain=6.41 cbody=-8.32 life=76.9 lrate=1.82 techo=54.2 "
  "tspace=12.2 etime=1/8 efb=60.9 estep=OCTAVE_UP ecross=83 ssize=56.4 sdecay=1.43 trim=6.2" },
{ "LEFT OVER", "SPARSE", "Dry fragments getting smaller. Any key is another handful.", 1293,
  "kinship=70 len=1.7 vary=25 tune=9 front=0.002 contour=39.7 end=0.99 edge=0 pshp=STEPS pamt=7.27 pbend=-3.79 cshp=STEPS camt=94.6 "
  "cbend=-24.2 fshp=STEPS famt=40.6 fbend=-29 lshp=OUT_AND_BACK lamt=92.3 loose=65.9 faraway=0 width=81.8 rrate=4.28 rshape=SQUARE "
  "rrush=0.0305 rirr=93.7 rcol=30.5 rfil=15.8 rlev=95.1 lev1=0 lev2=0 gdens=7.28 gcol=852 gfocus=72.8 gwand=78.2 glev=75.6 gbody=95.1 "
  "bmix=55.5 bsize=-25.9 bkey=50 bmat=79.4 bloss=0.22 fmode=NOTCH_PAIR fcut=3335 fres=20.2 fsep=15.8 heat=45.2 cgrain=77.9 cbody=13.3 "
  "life=56.8 lrate=2.04 techo=12.3 tspace=26.5 ssize=25.4 sdecay=1.74 trim=-3.5" },
{ "INTERRUPTED", "SPARSE", "Low presence, silence, and the same presence broken in two.", 3111,
  "kinship=50 len=1.63 vary=30 tune=-19 front=0.002 contour=-3.28 end=1 edge=39.8 edgelen=0.0457 pshp=WANDER pamt=2.75 pbend=-32.7 "
  "cshp=SCATTER camt=83.2 cbend=-30.6 fshp=OUT_AND_BACK famt=-42.5 fbend=-13.4 lshp=FALL lamt=99.1 loose=52.4 width=99.5 rrate=2 "
  "rshape=SQUARE rrush=0.59 rirr=91 rcol=47.7 rfil=12.8 rlev=94.3 shape1=23.3 copies1=1 lev1=14.5 shape2=5.61 det2=5.45 lev2=80 ratio2=31.4 "
  "follow2=190 pm12=56 pm21=10.4 gdens=34.1 gcol=2141 gosc=10.9 fmode=LOW fcut=505 fres=18.3 heat=45.3 cling=35.1 cshape=42.3 cbetw=30.5 "
  "cgrain=-23.8 life=99.4 lrate=3.57 techo=10.3 tspace=26.1 ssize=40.1 sdecay=1.13 trim=0.0" },
{ "AT INTERVALS", "SPARSE", "A dark mass let through in uneven pieces for three seconds, each at another height.", 649,
  "kinship=50 len=3.18 vary=15 tune=-19 front=0.002 contour=33.5 end=0.3 edge=21.4 edgelen=0.011 pshp=SCATTER pamt=12.2 pbend=-13.5 "
  "cshp=SCATTER camt=94.3 cbend=27.6 fshp=RISE famt=36.7 fbend=19 lshp=SCATTER lamt=98.7 loose=79.3 faraway=5 width=76.9 rrate=2.45 "
  "rshape=SQUARE rrush=-0.0332 rirr=89.6 rcol=53.7 rfil=29.4 rlev=88.6 shape1=71.7 spread1=-33.4 det1=11.1 shape2=64.9 spread2=-50.5 "
  "copies2=3 lev2=68.9 ratio2=-4.6 follow2=-100 pm12=10.4 pm21=16.4 gdens=18.9 gcol=947 gosc=13.2 bmix=32.6 bsize=1.06 bkey=50 bmat=26.6 "
  "bloss=0.34 bmodes=20 bcomb=45 fmode=LOW fcut=468 fres=41.3 heat=29.4 cshape=20.3 cbetw=46.2 cgrain=89 cbody=6.18 life=57.2 lrate=0.78 "
  "techo=43.6 tspace=19.2 etime=1/8T efb=65.5 estep=OCTAVE_UP ecross=79.9 ssize=32.2 sdecay=1.22 trim=2.8" },
{ "LESS AND LESS", "SPARSE", "Clear resonances that thin out over four seconds until one line is left.", 3587,
  "kinship=45 len=4.06 vary=20 tune=-3 front=0.002 contour=37 end=0.93 edge=43.7 edgelen=0.0412 pshp=STEPS pamt=2.67 pbend=34.2 cshp=STEPS "
  "camt=98.4 cbend=-33.4 fshp=SCATTER famt=20 fbend=27.8 lshp=OUT_AND_BACK lamt=81.1 loose=60.4 faraway=20 width=75.8 rrate=2.61 "
  "rshape=STEPS rrush=-1.45 rirr=88.5 rcol=49.1 rfil=19 rlev=94.6 shape1=36 lev1=16.4 shape2=29.6 lev2=12.3 ratio2=16 follow2=160 "
  "gdens=59.3 gcol=4567 gwand=78.2 glev=17.6 gbody=93 gosc=9.19 bmix=75.2 bsize=-20.8 bkey=50 bmat=64.7 bloss=0.17 bmodes=20 bcomb=80 "
  "fmode=LOW fcut=3488 fres=8.48 heat=37.4 cling=26.4 cshape=16.5 cbetw=32.6 cgrain=-31.6 cbody=-7.34 life=74.7 lrate=1.61 techo=36.7 "
  "tspace=36.6 twhen=START etime=1/4 efb=32.7 ssize=54.6 sdecay=2.83 trim=0.0" },
{ "NOT MANY", "SPARSE", "A few hard points and a very large room. One note every four bars.", 3253,
  "kinship=65 len=2.2 vary=40 tune=-3 front=0.002 contour=1.19 end=0.96 edge=0 pshp=STEPS pamt=8.05 pbend=-39.7 cshp=STEPS camt=81 "
  "cbend=26.3 fshp=RISE famt=21.8 fbend=-1.08 lshp=WANDER lamt=81.1 loose=96.7 faraway=20 width=76.8 rrate=5.92 rshape=STEPS rirr=90.8 "
  "rcol=46 rfil=18.3 rlev=97 lev1=0 lev2=0 gdens=11.4 gcol=610 gfocus=70.7 gwand=71.6 glev=81 gbody=97.3 bmix=51.5 bsize=-5.56 bmat=60.7 "
  "bloss=0.0842 bmodes=24 bcomb=45 fmode=NOTCH_PAIR fcut=2655 fres=30.4 fsep=29.8 heat=46.4 cgrain=-6.15 cbody=14.3 life=80 lrate=1.33 "
  "techo=12.2 tspace=69 ssize=86.4 sdecay=6.13 stone=69.7 spre=70 sshim=30 trim=5.2" },
{ "HERE AND THERE", "SPARSE", "Short dense patches at irregular distances, climbing by fifths in the repeats.", 176,
  "kinship=60 len=1.68 vary=15 tune=-19 front=0.002 contour=7.79 end=0.1 edge=15.8 edgelen=0.0257 pshp=SCATTER pamt=9.59 pbend=11.6 "
  "cshp=SCATTER camt=73.9 cbend=-16 fshp=WANDER famt=-34.7 fbend=-2.29 lshp=OUT_AND_BACK lamt=98.7 loose=53.4 faraway=5 width=90.3 "
  "rrate=2.41 rshape=SQUARE rirr=91.5 rcol=36.3 rfil=18 rlev=91.9 shape1=1.47 spread1=5.88 det1=13 shape2=13.4 copies2=2 lev2=63.7 "
  "ratio2=-8.7 follow2=150 pm12=5.74 fold=29.1 gdens=12.5 gcol=720 glev=14.5 gosc=6.12 fmode=BAND fcut=1397 fres=18 heat=50.2 cshape=39.2 "
  "cbetw=25.3 cgrain=-27.4 life=61.6 lrate=1.2 techo=59.1 tspace=17.6 etime=3/16 efb=60.9 estep=FIFTH_UP ecross=61 ssize=64 sdecay=1.19 "
  "trim=0.4" },
{ "LOOSE ENDS", "SPARSE", "Starts close together, comes apart, and ends with one bent strand by itself.", 3634,
  "kinship=45 len=3.99 vary=20 tune=-12 front=0.002 contour=40 end=0.84 edge=28.6 edgelen=0.0115 pshp=WANDER pamt=5.72 pbend=39.4 "
  "cshp=SCATTER camt=88.9 cbend=24.8 fshp=OUT_AND_BACK famt=31.6 fbend=-21.6 lshp=SCATTER lamt=99.8 loose=83.9 faraway=0 width=70.3 "
  "rrate=9.98 rshape=STEPS rrush=-1.24 rirr=83.1 rcol=70.8 rfil=29 rlev=63.9 shape1=47.3 copies1=1 shape2=62.2 copies2=2 lev2=45.1 "
  "ratio2=18 follow2=190 pm21=28.4 selfm=47.5 gdens=587 gcol=624 glev=4.74 gosc=26 bmix=36.4 bsize=9.08 bkey=50 bmat=48.5 bloss=1 bmodes=20 "
  "bcomb=75 fmode=NOTCH_PAIR fcut=710 fres=17.3 fsep=14.1 heat=52.4 cshape=34.3 cbetw=49.2 cgrain=25.9 cbody=-9.43 life=84.2 lrate=1.94 "
  "techo=22.3 tspace=45.5 twhen=START etime=1/4 efb=45 ssize=74.9 sdecay=2.77 trim=-3.3" },
// ---- LANDING
{ "MEETING POINT", "LANDING", "Scattered layers wander separately through the bar and are one chordal body exactly on the line.", 50,
  "lensync=1_BAR land=BAR vary=20 contour=-38 front=0.02 end=0.45 edge=20 edgelen=0.02 pshp=SCATTER pamt=26 pbend=25 cshp=SCATTER camt=100 fshp=RISE "
  "famt=20 lamt=100 loose=100 shape1=58 copies1=5 det1=16 shape2=62 copies2=4 det2=14 lev2=80 ratio2=7.02 follow2=-100 pm12=16 pm21=10 "
  "rrate=6.3 rirr=80 rcol=22 gdens=1400 gcol=2600 glev=8 gosc=14 bmix=28 bsize=-10.00 bkey=100 bmat=20 bloss=1.2 cbody=21 fmode=LOW "
  "fcut=4372.66 fres=24 heat=34 cshape=30 cspread=70 cbetw=50 life=55 lrate=2.4 techo=30 tspace=55 twhen=END etime=3/16 efb=46 ssize=72 "
  "sdecay=4.2 tune=-10 trim=-7.2" },
{ "ON ARRIVAL", "LANDING", "Three warnings, then a clear body exactly on the bar with a long room behind it.", 624,
  "lensync=1_BAR land=BAR vary=25 tune=-12 front=0.0062 contour=-55.8 end=0.21 edge=0 pshp=WANDER pamt=9.14 pbend=32 cshp=STEPS camt=87.4 "
  "cbend=26.3 fshp=SCATTER famt=39.1 fbend=13.2 lshp=FALL lamt=-40.4 loose=61.5 faraway=20 width=80.4 rrate=22.3 rshape=STEPS rrush=0.88 "
  "rirr=93 rcol=30.7 rfil=16.9 rlev=29.7 lev1=0 lev2=0 gdens=1181 gcol=4056 gfocus=61.8 gwand=91.8 glev=75.6 gbody=76.3 bmix=59.4 "
  "bsize=7.81 bmat=38.7 bloss=0.097 bcomb=75 fmode=BAND fcut=398 fres=23 heat=9.7 cling=34.3 cgrain=-19.6 cbody=15.8 life=89.8 lrate=2.01 "
  "techo=5.43 tspace=53.5 twhen=END rift=38 ssize=78.5 sdecay=6.88 stone=21.7 spre=0 sshim=15 trim=1.2" },
{ "DRAWN TIGHT", "LANDING", "A hollow swell that shuts exactly on the line. The strongest pull in the bank.", 360,
  "kinship=25 lensync=4_BARS land=BAR vary=40 tune=2 front=0.061 contour=-61.3 end=0.0279 edge=12.8 edgelen=0.0082 pshp=STEPS pamt=14 "
  "pbend=24.4 cshp=SCATTER camt=-72.9 cbend=21.8 fshp=RISE famt=-1.99 fbend=-27.6 lshp=STEPS lamt=93.5 loose=87.1 width=86.6 rrate=1.09 "
  "rshape=STEPS rrush=1.25 rirr=98 rcol=38.9 rfil=8.29 shape1=63.6 det1=25.2 shape2=61.3 lev2=50.9 ratio2=19.4 pm12=22.7 gdens=3055 "
  "gcol=404 glev=20.7 gosc=10 bmix=35.7 bsize=16.9 bkey=100 bmat=93.2 bloss=1.41 bmodes=12 bcomb=45 fmode=COMB fcut=667 fres=83.6 heat=17.7 "
  "cshape=37.9 cbetw=26.2 cgrain=11.4 cbody=19.1 life=57.8 lrate=1.12 techo=12.9 tspace=56 twhen=END rift=98.4 ssize=77.7 sdecay=8.23 "
  "stone=22.6 spre=20 sshim=15 trim=-10.9" },
{ "FALLING INTO PLACE", "LANDING", "Loose strands sink past each other and lock low on the bar. Repeats go up from there.", 1856,
  "kinship=30 lensync=1_BAR land=BAR vary=20 tune=-15 front=0.0153 contour=-70.4 end=0.057 edge=40.7 edgelen=0.0202 pshp=WANDER pamt=24.8 "
  "pbend=21 cshp=WANDER camt=-80 cbend=4.48 fshp=FALL famt=-40.7 fbend=-8.06 lshp=WANDER lamt=80.2 loose=63.2 faraway=0 width=84.1 "
  "rrate=8.03 rshape=STEPS rrush=1.6 rirr=62 rcol=31.3 rfil=19.4 shape1=49 spread1=10.7 lev1=20.5 shape2=15 lev2=14.1 ratio2=27.9 "
  "gdens=2099 gcol=5686 gfocus=38.6 gwand=90.4 glev=36.2 gosc=14.9 bmix=28.7 bsize=-15.3 bmat=75.6 bloss=0.84 bmodes=12 bcomb=0 "
  "fmode=NOTCH_PAIR fcut=498 fres=37.5 fsep=10.2 heat=49.6 cshape=28.1 cbetw=42.6 cgrain=73.3 cbody=-17.3 life=87.2 lrate=1.13 techo=41.8 "
  "tspace=12.3 twhen=END etime=3/16 efb=47.7 estep=FIFTH_UP ecross=55.8 ssize=30.1 sdecay=1.99 trim=2.4" },
{ "THREE APPROACHES", "LANDING", "It comes, fails, comes again, and the third time it stays.", 939,
  "kinship=40 lensync=1/2 land=BAR vary=15 tune=-19 front=0.47 contour=-33.3 end=0.0544 edge=9.54 edgelen=0.0228 pshp=BOUNCE pamt=12.7 "
  "pbend=49.5 cshp=STEPS camt=96.4 cbend=24.6 fshp=SCATTER famt=-36.1 fbend=4.69 lshp=WANDER lamt=78 loose=56.6 faraway=0 width=72.6 "
  "rrate=27.1 rshape=STEPS rrush=0.34 rirr=87.4 rcol=16.5 rfil=13.4 shape1=48 shape2=51.3 lev2=45.7 ratio2=4.87 follow2=-100 pm21=7.35 "
  "selfm=39.4 gdens=2958 gcol=404 glev=2.93 gosc=44.2 fmode=LOW fcut=520 fres=23.7 heat=8.35 cshape=36.1 cbetw=42.9 cgrain=87.1 life=62.4 "
  "lrate=5.73 techo=12.2 tspace=28.8 twhen=ALL ssize=34.8 sdecay=1.8 trim=0.8" },
{ "FINAL FORM", "LANDING", "Half formed when it starts, complete on the line. Good under a change of chord.", 1885,
  "kinship=30 lensync=1/2 land=BAR vary=25 tune=-15 front=0.32 contour=10 end=0.0124 edge=8.87 edgelen=0.0253 pshp=STEPS pamt=9.4 "
  "pbend=6.35 cshp=FALL camt=-90 cbend=33.4 fshp=STEPS famt=14.1 fbend=-28.7 lshp=STEPS lamt=51.6 loose=91.6 faraway=5 width=92.9 "
  "rrate=2.43 rshape=TRIANGLE rrush=-1.6 rirr=77.2 rcol=32.4 rfil=14.2 rlev=31.8 shape1=36.6 lev1=37.2 shape2=47.6 copies2=2 lev2=85 "
  "ratio2=20 follow2=0 pm12=33.2 selfm=3.01 sync=87.4 gdens=15 gcol=2574 glev=8.88 gosc=2.48 bmix=38.8 bsize=-22.2 bmat=46 bloss=0.0757 "
  "bcomb=0 fmode=BAND fcut=1433 fres=10.7 heat=48.3 cshape=33.8 cbetw=49.5 cgrain=61 cbody=19.7 life=66.9 lrate=4.2 techo=9.08 tspace=32.8 "
  "twhen=ALL rift=63.7 ssize=67.9 sdecay=3.94 trim=-7.2" },
{ "NEXT TO LAST", "LANDING", "Uneven dry hits that crowd towards the bar and stop just at it.", 226,
  "kinship=55 lensync=1/2 land=BAR vary=20 tune=2 front=0.33 contour=-60.2 end=0.0471 edge=0 pshp=FALL pamt=6.67 pbend=41.7 cshp=STEPS "
  "camt=-84.9 cbend=-14.5 fshp=OUT_AND_BACK famt=43.6 fbend=25.3 lshp=SCATTER lamt=84.1 loose=65.1 width=80.7 rrate=1.65 rshape=STEPS "
  "rirr=79 rcol=1.06 rfil=15.1 rlev=11.4 lev1=0 lev2=0 gdens=50 gcol=739 gfocus=33 gwand=65 glev=69.2 gbody=74.9 bmix=51 bsize=2.03 bmat=98 "
  "bloss=0.17 bcomb=75 fmode=LOW fcut=352 fres=48.6 heat=41.5 cgrain=26.7 cbody=21.5 life=80.3 lrate=1.66 techo=0 tspace=5.95 twhen=ALL "
  "rift=37.4 ssize=26.7 sdecay=0.87 trim=0.0" },
{ "CLOSING IN", "LANDING", "A wide chordal mass narrows into the bar and is gone. Follows the keys as pitch.", 1119,
  "kinship=20 keys=PITCH lensync=1_BAR land=BAR vary=30 tune=-10 front=0.0369 contour=-44.8 end=0.0711 edge=4.41 edgelen=0.065 pshp=WANDER "
  "pamt=7.42 pbend=27.5 cshp=RISE camt=-88.8 cbend=13.2 fshp=FALL famt=-25.6 fbend=-3.49 lshp=SCATTER lamt=82.7 loose=59.3 width=65 "
  "rrate=2.05 rshape=STEPS rirr=83.1 rcol=3.15 rfil=9.88 shape1=40.9 copies1=5 det1=14.5 shape2=62 copies2=4 det2=12.9 lev2=70.9 "
  "ratio2=4.98 pm12=16.2 pm21=3.46 gdens=566 gcol=529 gosc=7.71 bmix=41.3 bsize=4.16 bkey=100 bmat=41.4 bloss=0.18 bmodes=20 bcomb=0 "
  "fmode=NOTCH_PAIR fcut=712 fres=33.9 fsep=16.1 heat=39.2 cling=30.3 cshape=20.4 cbetw=35.7 cgrain=-15.8 cbody=25.1 life=58.2 lrate=2.9 "
  "techo=22.3 tspace=26.3 twhen=END rift=73.7 ssize=45.5 sdecay=2.34 trim=-7.4" },
{ "EVENTUALLY", "LANDING", "Slow resonances find each other during the bar and remain as one body.", 1011,
  "kinship=30 lensync=1_BAR land=2_BARS vary=25 tune=-7 front=0.0081 contour=-65.1 end=0.0171 edge=21.7 edgelen=0.0082 pshp=BOUNCE "
  "pamt=10.2 pbend=6.62 cshp=FALL camt=-99.7 cbend=14.5 fshp=FALL famt=46.4 fbend=27 lshp=OUT_AND_BACK lamt=61.4 loose=97 width=90.4 "
  "rrate=3.81 rshape=STEPS rrush=-2.21 rirr=89.2 rcol=32.7 rfil=16.7 shape1=45.4 lev1=15.2 shape2=57 lev2=24.8 ratio2=17.7 follow2=-70 "
  "gdens=25.6 gcol=3293 gwand=98.4 glev=16.5 gbody=91.8 gosc=12.3 bmix=78.6 bsize=6.14 bkey=50 bmat=35 bloss=2.04 bmodes=24 bcomb=0 "
  "fmode=LOW fcut=5608 heat=11.1 cshape=37.1 cbetw=42 cgrain=14.9 cbody=-9.71 life=79.4 lrate=5.72 techo=10.7 tspace=44.7 twhen=ALL "
  "ssize=72.4 sdecay=3.71 trim=4.7" },
{ "RESOLVED", "LANDING", "Unrelated pieces for most of the bar, one low chord at the end of it.", 943,
  "lensync=1_BAR land=BAR vary=40 tune=-15 front=0.0069 contour=-33.9 end=0.0145 edge=6.54 edgelen=0.0208 pshp=STEPS pamt=20.2 pbend=0.6 "
  "cshp=OUT_AND_BACK camt=81.2 cbend=-24.8 fshp=SCATTER famt=-26.1 fbend=-1.55 lshp=OUT_AND_BACK lamt=40.1 loose=61.2 faraway=20 width=79.7 "
  "rrate=16 rshape=STEPS rirr=66.8 rcol=25.5 rfil=2.64 shape1=17.5 copies1=1 shape2=9.42 copies2=2 lev2=80 ratio2=-11.3 follow2=-100 "
  "pm12=32.5 pm21=5.02 ring=69.1 gdens=22.6 gcol=841 gosc=1.18 fmode=NOTCH_PAIR fcut=1196 fsep=16.3 heat=41.1 cshape=38.9 cbetw=15 "
  "cgrain=43.8 life=74.1 lrate=3.35 techo=13.6 tspace=29.1 twhen=END ssize=29.3 sdecay=1.65 trim=-0.4" },
// ---- SUSPENDED
{ "HELD APART", "SUSPENDED", "A still-looking plane of partials that never settle; it stays for as long as the key is down.", 50,
  "len=6 hold=STAY staya=20 stayb=85 vary=20 contour=0 front=0.9 end=2.2 edge=0 pshp=WANDER pamt=1.8 cshp=WANDER camt=100 fshp=WANDER "
  "famt=26 lamt=70 loose=100 faraway=25 faramt=40 width=100 shape1=70 spread1=34 copies1=2 det1=7 lev1=70 shape2=82 spread2=52 copies2=2 "
  "det2=9 lev2=75 ratio2=9.7 follow2=-80 pm12=10 pm21=5 rrate=0.7 rirr=90 rcol=20 rlev=25 gdens=14 gcol=5200 gfocus=75 gwand=90 "
  "glev=14 gbody=70 gosc=3 bmix=46 bsize=9.00 bkey=100 bmat=62 bloss=3 bmodes=24 bcomb=0 cbody=5 fmode=NOTCH_PAIR fcut=1261.34 fres=0 "
  "fsep=26 heat=8 cshape=30 cspread=25 cbetw=20 life=100 lrate=0.6 techo=10 tspace=60 ssize=88 sdecay=8 stone=55 sshim=22 lowcut=260 "
  "tune=-10 trim=-4.1" },
{ "PARALLEL", "SUSPENDED", "Glides inside a tone that itself stands still. Hold two keys a fifth apart. Follows the keys as pitch.", 708,
  "kinship=15 keys=PITCH len=5.57 hold=STAY staya=17.8 stayb=89.8 vary=20 tune=9 stretch=11.8 front=0.16 contour=0 end=2.24 edge=0 "
  "pshp=SCATTER pamt=2.49 pbend=12.9 cshp=OUT_AND_BACK camt=78.1 cbend=-12 fshp=WANDER famt=30 fbend=1.74 lshp=STEPS lamt=49.4 loose=54.6 "
  "faraway=0 width=71 rrate=1.82 rshape=TRIANGLE rirr=89.4 rcol=49.9 rfil=4.37 rlev=19.8 shape1=64.3 copies1=5 det1=20.9 shape2=52.9 "
  "copies2=5 det2=21.8 lev2=82.3 ratio2=19 follow2=160 pm12=17.9 pm21=2.65 gdens=964 gcol=997 gosc=5.88 bmix=25 bsize=-7.33 bkey=100 "
  "bmat=87.5 bloss=1.48 bmodes=24 fmode=LOW fcut=373 fres=49.2 heat=44.4 cshape=17.4 cspread=80 cbetw=25.7 cgrain=78.1 cbody=27.4 life=75 "
  "lrate=0.61 techo=23.2 tspace=34.6 ssize=45.8 sdecay=2.02 lowcut=260 trim=-8.4" },
{ "BETWEEN PLACES", "SUSPENDED", "It is here, withdraws beyond hearing, and is here again somewhere else.", 3795,
  "len=6.29 hold=STAY staya=6.34 stayb=69.9 vary=40 tune=9 front=0.5 contour=0 end=2.41 edge=0 pshp=SCATTER pamt=3.28 pbend=-25 "
  "cshp=SCATTER camt=77.8 cbend=-20.9 fshp=WANDER famt=-45.4 fbend=27.1 lshp=OUT_AND_BACK lamt=-80.8 loose=59.1 faraway=5 width=99.9 "
  "rrate=2.24 rshape=STEPS rrush=-0.71 rirr=61.4 rcol=27 rfil=19.3 shape1=36.7 spread1=33.8 det1=11.4 shape2=36.6 spread2=13.7 copies2=2 "
  "lev2=74.5 ratio2=5.6 follow2=160 pm12=12.1 pm21=1.72 gdens=307 gcol=426 gosc=10.3 bmix=36 bsize=-1.63 bmat=37.6 bloss=1.47 fmode=BAND "
  "fcut=2661 fres=45.8 heat=15.4 cshape=19.3 cbetw=31.3 cgrain=-35.3 cbody=8.71 life=96.3 lrate=0.26 techo=23.2 tspace=44.3 ssize=50.5 "
  "sdecay=2.24 lowcut=90 trim=-11.5" },
{ "BARELY MOVING", "SUSPENDED", "A warm low plane with a slow unrest in it. Lies well under everything else.", 371,
  "kinship=25 len=5.53 hold=STAY staya=8.89 stayb=75.2 vary=25 tune=-15 front=0.16 contour=0 end=2.73 edge=0 pshp=SCATTER pamt=3.28 "
  "pbend=-19.1 cshp=OUT_AND_BACK camt=81.7 cbend=-9.82 fshp=OUT_AND_BACK famt=-27.3 fbend=5.54 lshp=OUT_AND_BACK lamt=77.6 loose=86.2 "
  "width=76.6 rrate=1.32 rshape=STEPS rirr=88.9 rcol=5.62 rfil=2.62 rlev=44.8 shape1=13.9 spread1=8.45 det1=10.7 shape2=15.8 copies2=2 "
  "lev2=46.9 ratio2=10.6 follow2=60 pm12=19 fold=40.3 gdens=24.6 gcol=3073 gosc=10.5 fmode=LOW fcut=2465 fres=8.95 heat=53.6 cshape=37.4 "
  "cbetw=29.3 cgrain=-9.84 life=54.6 lrate=1.49 techo=19.1 tspace=36.3 ssize=59.8 sdecay=2.38 lowcut=260 trim=-2.2" },
{ "NEVER THE SAME", "SUSPENDED", "Dense, rough, always changing at the top and never at the bottom.", 414,
  "kinship=30 len=6.94 hold=STAY staya=29.2 stayb=63.3 vary=25 tune=-19 front=1.18 contour=0 end=1.17 edge=0 pshp=OUT_AND_BACK pamt=3.54 "
  "pbend=-11.5 cshp=OUT_AND_BACK camt=99 cbend=-13.5 fshp=SCATTER famt=37.6 fbend=1.67 lshp=SCATTER lamt=80.1 loose=48.9 faraway=5 "
  "width=69.8 rrate=1.94 rshape=TRIANGLE rrush=1.38 rirr=89.6 rcol=1.26 rfil=15.1 shape1=74.6 copies1=1 shape2=59.7 lev2=63 ratio2=16.7 "
  "follow2=-70 pm21=13.1 selfm=50.2 gdens=4143 gcol=1565 glev=21.6 gosc=34.6 bmix=40.2 bsize=-12.2 bkey=50 bmat=75.3 bloss=1.15 bmodes=24 "
  "bcomb=45 fmode=NOTCH_PAIR fcut=866 fres=17.1 fsep=8.37 heat=29 cshape=15.7 cbetw=34.7 cgrain=89.9 cbody=-18.6 life=51.3 lrate=0.41 "
  "techo=10.9 tspace=40.8 ssize=62.7 sdecay=2.56 lowcut=260 trim=-7.2" },
{ "DEPTH", "SUSPENDED", "A deep hollow whose size keeps shifting. Repeats sink by octaves; one key is enough.", 118,
  "kinship=25 len=4.62 hold=STAY staya=21.5 stayb=91.3 vary=40 tune=-19 stretch=9.37 front=0.42 contour=0 end=1.76 edge=0 pshp=WANDER "
  "pamt=3.76 pbend=-4.55 cshp=WANDER camt=-92.4 cbend=-23 fshp=OUT_AND_BACK famt=-3.39 fbend=-11.2 lshp=FALL lamt=51.1 loose=63.6 faraway=5 "
  "width=79.7 rrate=0.82 rshape=TRIANGLE rirr=60.5 rcol=43.1 rfil=5.95 rlev=30.5 shape1=77.3 det1=14.1 shape2=36.4 lev2=76.1 ratio2=17.1 "
  "follow2=-70 pm12=11.9 gdens=350 gcol=655 glev=17.1 gosc=26.7 bmix=23.7 bsize=-14 bkey=50 bmat=81.5 bloss=1.12 bcomb=0 fmode=COMB "
  "fcut=621 fres=80.8 heat=32 cshape=33.7 cbetw=33.6 cgrain=50.3 cbody=2.87 life=72.3 lrate=0.69 techo=40.9 tspace=8.15 etime=1/8T efb=40.2 "
  "estep=OCTAVE_DOWN ecross=88.9 ssize=32.6 sdecay=2 lowcut=260 trim=-10.3" },
{ "ANOTHER ABOVE", "SUSPENDED", "A dark plane with a bright one that appears above it and fades. Hold it for four bars or more.", 948,
  "kinship=30 len=7.97 hold=STAY staya=7.89 stayb=73 vary=30 tune=-10 front=0.48 contour=0 end=2.7 edge=0 pshp=WANDER pamt=1.66 pbend=35.3 "
  "cshp=OUT_AND_BACK camt=81.5 cbend=20.3 fshp=SCATTER famt=16.5 fbend=-0.42 lshp=OUT_AND_BACK lamt=-77.8 loose=83.1 faraway=5 width=81.6 "
  "rrate=4.01 rshape=STEPS rrush=1.5 rirr=96.2 rcol=31 rfil=10.7 shape1=44.5 copies1=1 shape2=11.5 lev2=80 ratio2=10.4 pm12=10.4 pm21=10.9 "
  "ring=59.8 gdens=451 gcol=769 gosc=6.04 bmix=31.1 bsize=-14.8 bkey=100 bmat=67 bloss=2.81 bcomb=75 fmode=NOTCH_PAIR fcut=2199 fres=8.77 "
  "fsep=10.6 heat=41.2 cshape=42.5 cbetw=16.5 cgrain=37.1 cbody=7.02 life=93.5 lrate=0.3 techo=16.2 tspace=30.7 ssize=68.2 sdecay=3.79 "
  "trim=-7.5" },
{ "IN PORTIONS", "SUSPENDED", "A close mass let through in long uneven openings.", 960,
  "len=6.65 hold=STAY staya=10.4 stayb=73.6 vary=30 tune=-12 front=0.43 contour=0 end=1.02 edge=0 pshp=WANDER pamt=2.1 pbend=-42.3 "
  "cshp=SCATTER camt=89.1 cbend=-10.5 fshp=FALL famt=29.3 fbend=19.2 lshp=STEPS lamt=-94.5 loose=53.9 width=89.5 rrate=3.39 rshape=STEPS "
  "rirr=90.3 rcol=8.85 rfil=5.64 rlev=44 shape1=39.8 spread1=-34.6 copies1=3 det1=13.5 shape2=65.1 spread2=-15.4 copies2=2 lev2=56.5 "
  "ratio2=8.4 follow2=45 pm12=22.8 pm21=7.23 gdens=350 gcol=865 glev=7.81 gosc=10.7 bmix=29 bsize=-0.17 bmat=58.2 bloss=0.9 bmodes=20 "
  "bcomb=0 fmode=LOW fcut=1473 fres=54.7 heat=9.63 cshape=32.8 cbetw=12.2 cgrain=42.5 cbody=-3.83 life=61.4 lrate=0.39 techo=0.35 "
  "tspace=33.9 ssize=23.9 sdecay=0.8 lowcut=260 trim=-5.7" },
{ "SHARED", "SUSPENDED", "A web of resonances that keep changing partners. Long low notes; it needs time.", 3681,
  "kinship=40 len=5.44 hold=STAY staya=15.6 stayb=64.7 vary=20 tune=-15 front=0.49 contour=0 end=0.52 edge=0 pshp=SCATTER pamt=2.87 "
  "pbend=-29 cshp=SCATTER camt=91.2 cbend=-11.1 fshp=WANDER famt=30.9 fbend=-12.7 lshp=STEPS lamt=76.7 loose=76.7 faraway=5 width=61.3 "
  "rrate=0.31 rshape=STEPS rrush=1.42 rirr=92.9 rcol=27.4 rfil=18.1 rlev=59.2 shape1=68.8 lev1=38.7 shape2=47.5 lev2=9.56 ratio2=10.6 "
  "follow2=160 gdens=22.2 gcol=1771 gwand=55.2 glev=18.5 gbody=88.1 gosc=10.6 bmix=91.7 bsize=15.3 bkey=50 bmat=40.9 bloss=2.27 bmodes=20 "
  "bcomb=80 fmode=NOTCH_PAIR fcut=1014 fres=40.9 fsep=18.6 heat=35.8 cshape=44.7 cbetw=24.6 cgrain=84.9 cbody=-1.78 life=88.6 lrate=1.43 "
  "techo=3.67 tspace=23 ssize=22.2 sdecay=1.16 lowcut=260 trim=0.5" },
{ "STILL OPEN", "SUSPENDED", "One tone, wide and high, with others passing through it. Follows the keys as pitch.", 2557,
  "kinship=15 keys=PITCH len=6.96 hold=STAY staya=23.5 stayb=80.3 vary=15 tune=9 front=0.92 contour=0 end=1.99 edge=0 pshp=WANDER pamt=1.45 "
  "pbend=2.36 cshp=OUT_AND_BACK camt=-78.6 cbend=30.8 fshp=FALL famt=37.7 fbend=10.2 lshp=STEPS lamt=-75.5 loose=51.8 faraway=0 width=61.7 "
  "rrate=0.63 rshape=STEPS rirr=63.6 rcol=36.8 rfil=19.1 shape1=45.4 spread1=49.7 copies1=1 det1=8.74 shape2=59.7 spread2=10.8 copies2=2 "
  "lev2=64.7 ratio2=21.5 follow2=45 pm12=14.2 pm21=2.1 gdens=532 gcol=713 gosc=2.25 bmix=41.9 bsize=15 bmat=48.9 bloss=1.67 fmode=LOW "
  "fcut=2112 fres=29.4 heat=18.1 cshape=18.5 cbetw=32.9 cgrain=-36.6 cbody=29 life=83 lrate=0.28 techo=1.98 tspace=60 ssize=76.3 "
  "sdecay=7.49 stone=60.4 spre=20 sshim=15 lowcut=260 trim=-13.1" },
// ---- SLOW
{ "SLOW DEGREES", "SLOW", "Eight seconds of dark weight turning over, with roughness rising out of it and sinking back.", 36,
  "len=8 vary=20 contour=5 front=1.2 end=2.5 edge=0 pshp=WANDER pamt=7 cshp=OUT_AND_BACK camt=100 cbend=25 fshp=OUT_AND_BACK famt=30 fbend=40 "
  "lamt=65 loose=100 faraway=15 width=85 shape1=42 spread1=-34 copies1=2 det1=12 shape2=66 spread2=-60 copies2=2 det2=16 lev2=80 ratio2=16.4 "
  "follow2=190 pm12=16 pm21=12 selfm=4 cfold=30 rrate=1.7 rrush=2.4 rirr=90 rshape=STEPS rcol=26 rfil=15 rlev=38 rgrow=30 gdens=30 "
  "gcol=420 gfocus=60 gwand=90 glev=12 gosc=5 cgrain=70 gbody=70 bmix=50 bsize=-15 bmat=56 bloss=2.2 bmodes=20 bcomb=20 cbody=-9 "
  "fmode=LOW fcut=283.694 fres=48 heat=40 cshape=34 cspread=34 cbetw=40 life=90 lrate=0.5 techo=12 tspace=45 ssize=95 sdecay=9 stone=30 "
  "lowcut=45 tune=-24 trim=-8.7" },
{ "DISTANT PRESSURE", "SLOW", "Something large and far that turns its face twice in seven seconds.", 3131,
  "len=5.46 vary=20 tune=-24 front=0.62 contour=-6.05 end=2.15 edge=0 pshp=WANDER pamt=7.22 pbend=-11.2 cshp=SCATTER camt=94.2 cbend=-8.65 "
  "fshp=RISE famt=-44 fbend=-18.2 lshp=SCATTER lamt=-81.1 loose=87.7 faraway=20 width=71.6 rrate=1.83 rshape=STEPS rirr=72.9 rcol=2.23 "
  "rfil=7.64 rlev=38.7 shape1=72 shape2=61.5 copies2=2 lev2=76 ratio2=12.2 follow2=-100 pm21=23.8 selfm=58.4 gdens=1905 gcol=3154 glev=8.19 "
  "gosc=35.5 bmix=25.5 bsize=-16.8 bkey=100 bmat=92.7 bloss=1.28 bmodes=12 bcomb=45 fmode=BAND fcut=1307 fres=47.9 heat=16.5 cling=88.7 "
  "cshape=25.5 cbetw=20.1 cgrain=18.7 cbody=18.6 life=62.9 lrate=0.88 techo=22.3 tspace=32.8 ssize=64.5 sdecay=2.34 lowcut=60 trim=-5.7" },
{ "UNMEASURED", "SLOW", "Dry matter in slow groups, now low, now high, never counted.", 1232,
  "kinship=55 len=5.4 vary=15 tune=-12 stretch=1.31 front=1.5 contour=-4.63 end=1.4 edge=0 pshp=WANDER pamt=3.75 pbend=-41.8 "
  "cshp=OUT_AND_BACK camt=95.6 cbend=4.3 fshp=SCATTER famt=34.6 fbend=14.8 lshp=OUT_AND_BACK lamt=69.6 loose=53.6 faraway=5 width=87.5 "
  "rrate=3.84 rshape=TRIANGLE rrush=-2.24 rirr=75.6 rcol=6.5 rfil=2.42 lev1=0 lev2=0 gdens=32.1 gcol=757 gfocus=51 gwand=78.2 glev=62.5 "
  "gbody=72 bmix=70.5 bsize=-24.3 bkey=100 bmat=74.5 bloss=0.81 bmodes=20 bcomb=75 fmode=BAND fcut=1384 fres=39.5 heat=34.3 cgrain=-52.4 "
  "cbody=-17.5 life=63.5 lrate=0.43 techo=5 tspace=20.8 ssize=36.2 sdecay=1.04 trim=-2.3" },
{ "GRADUAL", "SLOW", "Ten seconds from almost nothing to a wide dark tone with fine lines over it.", 1440,
  "kinship=30 len=6.94 vary=40 tune=-24 stretch=1.28 front=1.12 contour=-19.9 end=3.12 edge=0 pshp=SCATTER pamt=5.88 pbend=3.06 cshp=STEPS "
  "camt=87.9 cbend=-2.59 fshp=FALL famt=44.1 fbend=2.41 lshp=FALL lamt=-66.9 loose=63.2 width=98.5 rrate=0.34 rshape=TRIANGLE rirr=84.2 "
  "rcol=31.5 rfil=16.5 rlev=57.9 shape1=68.6 spread1=-55.9 copies1=3 det1=35.6 shape2=46.6 spread2=-40.8 copies2=2 lev2=75.3 ratio2=3.4 "
  "follow2=45 pm12=7.25 pm21=9.75 gdens=566 gcol=503 gosc=11.3 bmix=15.8 bsize=15.5 bkey=50 bmat=21.4 bloss=0.74 bmodes=24 bcomb=0 "
  "fmode=BAND fcut=2479 fres=14.7 heat=14.3 cshape=16 cbetw=40.5 cgrain=-36.4 cbody=-20.1 life=88 lrate=1.09 techo=0 tspace=1.04 ssize=31 "
  "sdecay=1.2 lowcut=60 trim=12.0" },
{ "OTHER ORDER", "SLOW", "Tones change places one at a time until a new chord is standing there.", 816,
  "kinship=25 len=6.49 vary=25 tune=-5 stretch=1.3 front=0.58 contour=-11.3 end=2.79 edge=0 pshp=SCATTER pamt=10.7 pbend=-34.3 cshp=FALL "
  "camt=-73.1 cbend=31.5 fshp=SCATTER famt=-35.3 fbend=7.62 lshp=OUT_AND_BACK lamt=-72.7 loose=97.4 faraway=20 width=80.7 rrate=0.31 "
  "rshape=TRIANGLE rirr=84.2 rcol=20.5 rfil=2.43 shape1=56.8 spread1=39.3 copies1=1 det1=14.4 shape2=23.2 spread2=22 lev2=79.7 ratio2=5.6 "
  "follow2=-100 pm12=7.33 pm21=9.14 gdens=266 gcol=2989 gosc=6.92 bmix=35.2 bsize=13.3 bkey=50 bmat=46.4 bloss=2.17 bmodes=24 bcomb=75 "
  "fmode=LOW fcut=4112 fres=17.2 heat=18 cling=22.6 cshape=41.3 cbetw=17.6 cgrain=-40.1 cbody=14 life=99.6 lrate=0.63 techo=0 tspace=6.71 "
  "ssize=10.1 sdecay=1.18 lowcut=90 trim=-8.2" },
{ "LIFTED IN PARTS", "SLOW", "A dark body with parts of it brought up into the light, more each time.", 1890,
  "len=7.36 vary=30 tune=-24 stretch=1.36 front=1.27 contour=-17.5 end=1.88 edge=0 pshp=WANDER pamt=10.4 pbend=-15.8 cshp=RISE camt=95.6 "
  "cbend=-1.6 fshp=WANDER famt=-44.3 fbend=0.0198 lshp=STEPS lamt=-67.5 loose=94.3 width=96.8 rrate=2.36 rshape=TRIANGLE rrush=-0.76 "
  "rirr=98.8 rcol=10.5 rfil=18 rlev=26.9 shape1=45.3 lev1=30.5 shape2=24.6 lev2=20.3 ratio2=18.2 gdens=254 gcol=1500 gwand=51.3 glev=12.2 "
  "gbody=80.5 gosc=7.99 bmix=87.7 bsize=1.79 bkey=100 bmat=52.4 bloss=0.8 bmodes=20 bcomb=80 fmode=LOW fcut=921 fres=46.5 heat=32.6 "
  "cshape=16.2 cbetw=32.3 cgrain=-2.3 cbody=2.7 life=81.6 lrate=0.28 techo=39.4 tspace=39.1 twhen=START etime=3/8 efb=38 ssize=83.4 "
  "sdecay=5.17 lowcut=90 trim=-3.4" },
{ "WHAT PASSES", "SLOW", "A wide even surface with a dark shape moving through it from below.", 303,
  "kinship=40 len=5.51 vary=25 tune=-5 stretch=1.24 front=0.62 contour=4.93 end=2.91 edge=0 pshp=SCATTER pamt=4.69 pbend=41.5 cshp=SCATTER "
  "camt=95.1 cbend=33.3 fshp=RISE famt=36.4 fbend=18.8 lshp=FALL lamt=81 loose=67.4 faraway=5 width=98.6 rrate=1.55 rshape=TRIANGLE "
  "rirr=66.5 rcol=12.4 rfil=4.16 shape1=59 spread1=33.7 lev1=49.5 shape2=22 lev2=27.5 ratio2=25.8 follow2=-100 gdens=2208 gcol=464 "
  "gfocus=63.2 gwand=80 glev=39.2 gosc=23.1 fmode=NOTCH_PAIR fcut=741 fres=30.4 fsep=10.8 heat=13.5 cling=89 cshape=17.4 cbetw=17.5 "
  "cgrain=5.41 life=70.7 lrate=0.73 techo=11.9 tspace=24 ssize=39.4 sdecay=0.82 trim=-4.6" },
{ "THREE PHASES", "SLOW", "Bright, then gone, then bright again and lower. Nine seconds; start it a phrase ahead.", 1143,
  "len=7.1 vary=30 tune=-15 front=0.46 contour=-4.29 end=2.35 edge=0 pshp=SCATTER pamt=11.7 pbend=-21.5 cshp=FALL camt=91.1 cbend=13.9 "
  "fshp=SCATTER famt=32 fbend=0.46 lshp=WANDER lamt=58.1 loose=57.3 width=81.4 rrate=0.57 rshape=STEPS rirr=76.9 rcol=23.5 rfil=12.9 "
  "rlev=54.8 shape1=42.2 lev1=49.4 shape2=73.6 copies2=2 lev2=85 ratio2=29.7 follow2=170 pm12=17.1 selfm=15.1 sync=89.1 gdens=271 gcol=717 "
  "gosc=7.75 fmode=LOW fcut=1276 fres=31.5 heat=13.4 cling=65.7 cshape=42.1 cbetw=35.6 cgrain=23.3 life=68.5 lrate=0.46 techo=4.43 "
  "tspace=32.7 ssize=26.2 sdecay=1.54 lowcut=90 trim=-7.2" },
{ "SUNKEN", "SLOW", "Low lines sink through each other, and their repeats sink further.", 2804,
  "kinship=30 len=6.17 vary=40 tune=-5 stretch=1.46 front=1.2 contour=-18.5 end=3.15 edge=0 pshp=WANDER pamt=13.9 pbend=27 cshp=SCATTER "
  "camt=92.4 cbend=-8.02 fshp=RISE famt=-24.3 fbend=-17 lshp=FALL lamt=87 loose=80.3 faraway=20 width=68.6 rrate=3.76 rshape=STEPS "
  "rrush=0.45 rirr=61.4 rcol=18.2 rfil=1.78 shape1=29 spread1=-14 copies1=1 shape2=32.1 lev2=80 ratio2=-11.3 pm12=8.67 pm21=3.14 ring=87.4 "
  "gdens=408 gcol=3536 glev=7.25 gosc=4.84 bmix=19.5 bsize=3.28 bmat=34.3 bloss=1.01 bmodes=12 bcomb=45 fmode=LOW fcut=484 fres=28.7 "
  "heat=17.9 cshape=25.3 cbetw=25.9 cgrain=-0.69 cbody=-11.7 life=50.6 lrate=0.82 techo=40 tspace=13.7 etime=3/8 efb=53.7 estep=FIFTH_DOWN "
  "ecross=57.7 ssize=39 sdecay=1.07 lowcut=45 trim=-3.8" },
{ "RETURN OF THE SAME", "SLOW", "A chordal arc over six seconds that ends where it began. Follows the keys as pitch.", 1227,
  "kinship=20 keys=PITCH len=6.03 vary=15 tune=-7 front=1.36 contour=1.37 end=1.3 edge=0 pshp=OUT_AND_BACK pamt=13.2 pbend=-17.1 "
  "cshp=SCATTER camt=97.3 cbend=32.9 fshp=RISE famt=16.1 fbend=20.4 lshp=SCATTER lamt=66.4 loose=74.6 faraway=20 width=55.7 rrate=1.2 "
  "rshape=STEPS rirr=97.2 rcol=36.8 rfil=7.92 rlev=34.1 shape1=54.8 copies1=5 det1=15.1 shape2=62.3 copies2=5 det2=11.7 lev2=75.1 "
  "ratio2=3.16 follow2=190 pm12=6.6 pm21=6.2 gdens=150 gcol=1674 gosc=12.1 bmix=19.7 bsize=-25.2 bkey=50 bmat=34.7 bloss=3.72 bmodes=12 "
  "bcomb=0 fmode=NOTCH_PAIR fcut=1348 fres=49.9 fsep=16.8 heat=14.3 cshape=35.7 cspread=80 cbetw=21.9 cgrain=58.8 cbody=29.9 life=88.4 "
  "lrate=0.63 techo=0 tspace=3.72 ssize=24.8 sdecay=0.85 lowcut=45 trim=-6.8" },
// ---- PULSED
{ "INCREASING", "PULSED", "Triplets that grow from a trace to full size in one bar.", 3205,
  "kinship=40 lensync=1_BAR vary=15 tune=-3 front=0.0214 contour=-33 end=0.0594 edge=41.9 edgelen=0.0452 pshp=RISE pamt=9 pbend=-0.9 "
  "cshp=FALL camt=75.2 cbend=4.91 fshp=RISE famt=37.4 fbend=19.5 lshp=SCATTER lamt=-42.2 loose=53.5 faraway=5 width=75.2 rsync=1/8T "
  "rshape=SQUARE rirr=23 rcol=52.1 rfil=21.6 rlev=66.7 shape1=55.1 lev1=16 shape2=41.1 lev2=32.4 ratio2=18.6 gdens=126 gcol=3542 gwand=92.2 "
  "glev=19.3 gbody=95.1 gosc=9.47 bmix=79 bsize=11.1 bkey=100 bmat=84.9 bloss=0.72 bmodes=24 bcomb=50 fmode=LOW fcut=565 fres=19.3 "
  "heat=49.9 cling=15.6 cshape=24.6 cbetw=12.2 cgrain=-20.9 cbody=28.4 life=71.4 lrate=1.31 techo=21 tspace=32.9 twhen=START etime=1/4 "
  "efb=32.5 ssize=82.3 sdecay=5.75 trim=5.9" },
{ "CUT AND KEPT", "PULSED", "Two rough pieces in fast triplets, the second larger, with rising repeats.", 2063,
  "kinship=50 lensync=1/2 vary=30 tune=-19 front=0.0321 contour=-25.7 end=0.0458 edge=34.6 edgelen=0.0146 pshp=STEPS pamt=14.8 pbend=-19.4 "
  "cshp=WANDER camt=88.9 cbend=1.43 fshp=SCATTER famt=-46.1 fbend=18.4 lshp=OUT_AND_BACK lamt=-56.6 loose=57.4 faraway=5 width=78.7 "
  "rsync=1/16T rshape=STEPS rrush=-1 rirr=18.4 rcol=58.6 rfil=22.8 rlev=84.8 shape1=61.5 copies1=1 shape2=86.8 copies2=2 lev2=52.2 "
  "ratio2=8.17 pm21=15.3 selfm=42.7 gdens=2236 gcol=988 glev=19.3 gosc=48.7 bmix=40.5 bsize=-23.1 bkey=50 bmat=80.1 bloss=0.25 bmodes=12 "
  "bcomb=45 fmode=LOW fcut=582 fres=25.8 heat=44.9 cshape=20.9 cbetw=36.8 cgrain=21.1 cbody=-3.94 life=76.9 lrate=2.21 techo=43.6 "
  "tspace=11.4 etime=1/8 efb=58.7 estep=FIFTH_UP ecross=61.3 ssize=53.6 sdecay=1.69 trim=-4.9" },
{ "HALF PRESENT", "PULSED", "Dry resonances let through on uneven eighths; fits between kick and bass.", 1584,
  "kinship=55 lensync=1/2 land=BAR vary=15 tune=-10 front=0.0259 contour=31.2 end=0.0737 edge=0 pshp=SCATTER pamt=2.98 pbend=-10.4 "
  "cshp=FALL camt=-75.8 cbend=4.13 fshp=WANDER famt=-46.8 fbend=-31 lshp=SCATTER lamt=61.8 loose=79.9 width=69.2 rsync=1/8 rshape=STEPS "
  "rirr=7.91 rcol=34.1 rfil=21.1 rlev=52.7 lev1=0 lev2=0 gdens=107 gcol=1312 gfocus=56.2 gwand=68.1 glev=68.3 gbody=80.6 bmix=76.8 "
  "bsize=-8.18 bkey=100 bmat=62.9 bloss=0.31 bcomb=75 fmode=LOW fcut=1220 fres=54.2 heat=16.1 cling=26.8 cgrain=-45.3 cbody=-0.94 life=83.4 "
  "lrate=3.61 techo=9.57 tspace=19.3 ssize=33.2 sdecay=0.92 trim=-2.2" },
{ "COUNTED APART", "PULSED", "Two bars of fine matter divided by triplets that open late, with a very large room.", 2551,
  "kinship=45 lensync=2_BARS vary=40 tune=9 front=0.0252 contour=-28 end=0.0883 edge=31.6 edgelen=0.0545 pshp=FALL pamt=9.7 pbend=23.1 "
  "cshp=RISE camt=72.2 cbend=16.7 fshp=SCATTER famt=47.2 fbend=-18.2 lshp=FALL lamt=90.6 loose=47.6 faraway=0 width=85.5 rsync=1/8T "
  "rshape=STEPS rirr=27 rcol=53.3 rfil=28.7 rlev=82 shape1=32.7 spread1=-30.6 lev1=22.5 shape2=30.3 lev2=21.3 ratio2=26.9 follow2=-100 "
  "gdens=2140 gcol=1349 gfocus=77.4 gwand=77.4 glev=38.9 gosc=17 bmix=46.9 bsize=-8.09 bmat=77.5 bloss=0.18 bmodes=24 fmode=BAND fcut=1195 "
  "fres=8.7 heat=35.2 cshape=23.6 cbetw=29.9 cgrain=-41.7 cbody=-22.5 life=55.5 lrate=1.16 techo=11.4 tspace=61.5 ssize=89.8 sdecay=8.2 "
  "stone=61.8 spre=70 trim=-3.4" },
{ "ADDING UP", "PULSED", "Sixteenths that each add something to the last, for half a bar.", 2007,
  "kinship=45 lensync=1/2 vary=20 tune=9 front=0.0055 contour=-44.2 end=0.16 edge=35.1 edgelen=0.0135 pshp=STEPS pamt=4.13 pbend=30.1 "
  "cshp=RISE camt=73 cbend=12.4 fshp=SCATTER famt=40.8 fbend=-27.2 lshp=SCATTER lamt=-89.2 loose=98.2 faraway=0 width=90.8 rsync=1/16 "
  "rshape=SQUARE rirr=25.1 rcol=60.8 rfil=32.7 rlev=45.2 shape1=45 copies1=1 shape2=7.74 lev2=80 ratio2=6.6 pm12=20.6 pm21=6.9 ring=65.7 "
  "gdens=2136 gcol=943 glev=9.53 gosc=7.65 bmix=45.7 bsize=0.51 bkey=50 bmat=36.5 bloss=0.12 bcomb=45 fmode=LOW fcut=1869 fres=22.4 "
  "heat=23.4 cling=41.9 cshape=44.7 cbetw=12.6 cgrain=81.3 cbody=-23.6 life=68.5 lrate=1.61 techo=16.9 tspace=35.7 ssize=52.4 sdecay=2.34 "
  "trim=-1.6" },
{ "UNDER DIVISION", "PULSED", "A dark mass cut by thirty-seconds until it breaks open on the half bar.", 3364,
  "kinship=45 lensync=1/2 vary=25 front=0.0013 contour=-33.4 end=0.11 edge=35.9 edgelen=0.0249 pshp=SCATTER pamt=10.9 pbend=-12.2 "
  "cshp=WANDER camt=-78.7 cbend=31.8 fshp=OUT_AND_BACK famt=-37.5 fbend=-1.52 lshp=STEPS lamt=93.3 loose=53.2 width=65.7 rsync=1/32 "
  "rshape=STEPS rirr=15.7 rcol=54.4 rfil=27.2 rlev=56.8 shape1=54.8 spread1=-57.8 copies1=3 det1=10.7 shape2=38.2 spread2=-44 copies2=3 "
  "lev2=75.2 ratio2=13.7 follow2=190 pm12=24.3 pm21=15.3 gdens=446 gcol=2199 gosc=11.1 bmix=46 bsize=12.4 bkey=100 bmat=75.7 bloss=0.13 "
  "bmodes=20 fmode=LOW fcut=1270 fres=9.67 heat=39.3 cshape=38.6 cbetw=47.8 cgrain=61.9 cbody=13.5 life=72 lrate=3.01 techo=30.6 "
  "tspace=49.5 twhen=START etime=3/16 efb=38.2 ssize=60.3 sdecay=5 trim=-3.6" },
{ "REGULAR DOUBT", "PULSED", "Even triplets that grow towards the bar while their inside keeps turning hollow.", 2490,
  "kinship=30 lensync=2_BARS land=BAR vary=30 tune=2 contour=-30.8 end=0.0294 edge=41.5 edgelen=0.0406 pshp=FALL pamt=2.43 pbend=-34.6 "
  "cshp=SCATTER camt=85.9 cbend=-13.4 fshp=RISE famt=45.6 fbend=34.9 lshp=WANDER lamt=77.8 loose=61.3 faraway=5 width=63.2 rsync=1/16T "
  "rshape=SQUARE rirr=6.39 rcol=52 rfil=29.7 rlev=73.2 shape1=65.4 copies1=4 det1=27.8 shape2=47.6 copies2=4 det2=17 lev2=73 ratio2=12 "
  "pm12=17.9 pm21=8.1 gdens=800 gcol=427 glev=10.9 gosc=8.2 bmix=20.2 bsize=16.6 bmat=88 bloss=0.0984 bmodes=24 fmode=LOW fcut=1370 fres=30 "
  "heat=26.1 cling=88.4 cshape=18.2 cspread=80 cbetw=14.9 cgrain=-52.6 cbody=23.5 life=51.8 lrate=1.54 techo=9.07 tspace=40 ssize=72 "
  "sdecay=2.17 trim=-3.7" },
{ "DIVIDED FALL", "PULSED", "Half a bar of steady triplets gliding down as one.", 3296,
  "kinship=40 lensync=1/2 vary=40 tune=-5 front=0.0267 contour=20.4 end=0.18 edge=41.2 edgelen=0.0126 pshp=FALL pamt=11.4 pbend=-14.6 "
  "cshp=OUT_AND_BACK camt=72.4 cbend=2.82 fshp=FALL famt=46.7 fbend=-9.38 lshp=FALL lamt=57.3 loose=96 faraway=20 width=84.3 rsync=1/16T "
  "rshape=TRIANGLE rrush=1 rirr=5 rcol=29.2 rfil=26.8 rlev=50.7 shape1=25.5 lev1=32.2 shape2=37.2 lev2=85 ratio2=29.6 follow2=-90 pm12=5.25 "
  "selfm=14.3 sync=91.1 gdens=579 gcol=1581 glev=8.15 gosc=13.4 fmode=NOTCH_PAIR fcut=2828 fres=49.1 fsep=23 heat=29.6 cshape=17.6 "
  "cbetw=12.1 cgrain=-31.6 life=64.8 lrate=2.31 techo=14.1 tspace=34.6 ssize=72.9 sdecay=3.62 trim=-3.0" },
{ "TWO THIRDS", "PULSED", "Hard small points on the sixteenths, most of them missing, and a long room after them.", 3371,
  "kinship=55 lensync=1_BAR vary=40 tune=-12 front=0.0349 contour=-1.77 end=0.0584 edge=0 pshp=FALL pamt=4.11 pbend=-19.4 cshp=FALL "
  "camt=-91.7 cbend=-34.2 fshp=STEPS famt=-34.6 fbend=10.8 lshp=SCATTER lamt=-70 loose=52.4 width=63.7 rsync=1/16 rshape=STEPS rirr=22.2 "
  "rgrow=-4.92 rcol=78.7 rfil=17.8 rlev=94.6 lev1=0 lev2=0 gdens=134 gcol=1862 gfocus=76.2 gwand=87.6 glev=62.1 gbody=79 bmix=69.6 "
  "bsize=5.1 bkey=50 bmat=51.9 bloss=0.11 bcomb=45 fmode=BAND fcut=1879 fres=51.8 heat=45 cgrain=45.8 cbody=1.29 life=62.1 lrate=4.1 "
  "techo=4.38 tspace=61.8 ssize=76.7 sdecay=7.85 stone=51.7 spre=20 sshim=15 trim=-1.4" },
{ "BY HALVES", "PULSED", "A full statement, a long silence, and the rest of it on the last eighth.", 3059,
  "kinship=50 lensync=1_BAR vary=40 front=0.0078 contour=0.26 end=0.0371 edge=1.19 edgelen=0.0088 pshp=SCATTER pamt=11.6 pbend=3.57 "
  "cshp=SCATTER camt=-75.1 cbend=8.02 fshp=SCATTER famt=22.1 fbend=29.3 lshp=WANDER lamt=71.3 loose=73.6 faraway=5 width=95.6 rsync=1/8 "
  "rshape=STEPS rirr=18.2 rcol=83.1 rfil=31.9 rlev=65.1 shape1=44.2 spread1=-32.2 lev1=32.6 shape2=11.4 lev2=12.2 ratio2=24.9 follow2=-70 "
  "gdens=1994 gcol=1696 gfocus=87.6 gwand=66.7 glev=56.8 gosc=12.9 bmix=35 bsize=-10.6 bkey=100 bmat=71.5 bloss=0.26 bmodes=20 bcomb=75 "
  "fmode=LOW fcut=512 fres=43.3 heat=14 cshape=20.4 cbetw=12.1 cgrain=-71.7 cbody=-0.0798 life=87.6 lrate=1.78 techo=0 tspace=2.1 "
  "ssize=24.6 sdecay=0.75 trim=-2.8" },
    };
    return s;
}
} // namespace pd
