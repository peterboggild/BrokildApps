# Pocket Dimension: parts of the panel

Written by `node tools/make-parts.js` from `Source/ui/ui.html`; change the tables there (`GEO`, `PIC`), not here.

The panel measures **1400 x 960 units**. The window keeps that shape from 0.6 to 2 times, so deliver pictures at **3 times** the size below (PNG, transparent where the part is not).

All 49 colours are in `Source/ui/skins.js`, with the numbers of the materials (weave, stitch, tooth). A second skin is a second table with the same names.

## 1. Pictures

Each part is drawn by the panel unless `Source/ui/decals/<name>.png` exists; then the picture is stretched to the size given. Any number of them may be replaced, in any order. After adding one: run `cmake -S . -B <build folder>` again, then build.

Drawn by the panel and not part of any picture: all text, the stitches round the knobs (they are the scale), the mouth of the pocket with its tape, teeth and depth, what sounds in it, the graph of the ways, the keys and their pins, the name (`tools/make-marks.js` makes it, the icon and the opening picture from the same drawing).

| part | w | h | what it is |
|---|---:|---:|---|
| `ground` | 1400 | 960 | The whole panel behind everything: dark cloth, the collar with its seam along the top, and the pocket sewn on with two rows. No text. The mouth of the pocket, its tape and its teeth are drawn over it, because they move with the zip. |
| `snap-large-body` | 64 | 64 | Body of the six large knobs. Does not turn, so the light on it stays put. Round, transparent outside, its own shadow included. |
| `snap-large-pointer` | 64 | 64 | The mark that turns, drawn pointing straight up, same canvas and same centre as the body, all else transparent. |
| `snap-mid-body` | 46 | 46 | As above, for the medium knobs. |
| `snap-mid-pointer` | 46 | 46 | Its mark. |
| `snap-small-body` | 32 | 32 | As above, for the small knobs. |
| `snap-small-pointer` | 32 | 32 | Its mark. |
| `patch` | 72 | 30 | A small patch of cloth, not chosen. Stretched to every button and list window (30 to 190 wide), so keep the ends plain. No text. |
| `patch-on` | 72 | 30 | The same patch chosen. Must register exactly with patch; dark text is printed on it. |
| `zip-slider` | 54 | 104 | The slider of the zip with its pull. The line of the zip runs through it 21 below its top, in the middle. |
| `zip-stop` | 16 | 26 | The stop at each end of the zip. |
| `wheel-well` | 26 | 96 | Slot of the two wheels. |
| `wheel-cap` | 20 | 30 | The part of the wheel that moves in it. |

## 2. Places

x and y are the upper left corner. A knob's box holds its stitches; its body fills 0.68 of it (large), 0.70 (medium) or 0.69 (small), shadow included, centred; name and value stand below it. The zip travels from x = 640 (shut) to 1318 (open) along the upper edge of the pocket.

### Always in sight

| part | prints | x | y | w | h |
|---|---|---:|---:|---:|---:|
| `ground` |  | 0 | 0 | 1400 | 960 |
| `wordmark` |  | 34 | 17 | 272 | 32 |
| `back` |  | 304 | 18 | 30 | 30 |
| `forward` |  | 338 | 18 | 30 | 30 |
| `new` |  | 372 | 18 | 62 | 30 |
| `sound` |  | 444 | 9 | 528 | 48 |
| `save` |  | 982 | 18 | 58 | 30 |
| `gear` |  | 1046 | 18 | 30 | 30 |
| `bwfx` |  | 1082 | 18 | 70 | 30 |
| `all-off` |  | 1158 | 18 | 72 | 30 |
| `volume` | VOLUME | 1238 | 9 | 46 | 46 |
| `meter` |  | 1290 | 43 | 74 | 9 |
| `pocket` |  | 34 | 78 | 1332 | 352 |
| `tabs` |  | 44 | 440 | 700 | 26 |
| `note` |  | 560 | 441 | 400 | 16 |
| `undo` |  | 1040 | 436 | 62 | 26 |
| `redo` |  | 1108 | 436 | 62 | 26 |
| `build` |  | 1256 | 444 | 100 | 12 |
| `pitch-wheel` |  | 44 | 836 | 26 | 96 |
| `mod-wheel` |  | 82 | 836 | 26 | 96 |
| `pins` |  | 124 | 830 | 1104 | 18 |
| `keyboard` |  | 124 | 850 | 1104 | 98 |
| `new-blood` |  | 1244 | 850 | 112 | 30 |
| `oct-down` |  | 1244 | 890 | 53 | 26 |
| `oct-up` |  | 1303 | 890 | 53 | 26 |
| `chart` |  | 34 | 464 | 1332 | 362 |
| `settings` |  | 886 | 60 | 420 | 330 |

### PLAY

| part | prints | x | y | w | h |
|---|---|---:|---:|---:|---:|
| `ways` |  | 44 | 474 | 520 | 24 |
| `graph` |  | 44 | 500 | 646 | 228 |
| `shapes` |  | 44 | 736 | 646 | 64 |
| `way-amt` |  | 712 | 480 | 70 | 70 |
| `way-bend` |  | 712 | 592 | 70 | 70 |
| `loose` | LOOSE | 712 | 704 | 70 | 70 |
| `len` | LENGTH | 838 | 480 | 100 | 100 |
| `travel` | TRAVEL | 974 | 480 | 100 | 100 |
| `strange` | STRANGE | 1110 | 480 | 100 | 100 |
| `density` | DENSITY | 1246 | 480 | 100 | 100 |
| `throwall` | THROW | 838 | 650 | 100 | 100 |
| `kinship` | KINSHIP | 974 | 650 | 100 | 100 |
| `land` | LAND | 1110 | 648 | 246 | 72 |
| `hold` | HOLD | 1110 | 732 | 246 | 44 |
| `lensync` | LENGTH SYNC | 1110 | 786 | 246 | 26 |

### ENGINE

| part | prints | x | y | w | h |
|---|---|---:|---:|---:|---:|
| `shape1` | SHAPE 1 | 66 | 492 | 46 | 46 |
| `spread1` | SPREAD 1 | 156 | 492 | 46 | 46 |
| `copies1` | COPIES 1 | 246 | 492 | 46 | 46 |
| `det1` | DETUNE 1 | 336 | 492 | 46 | 46 |
| `lev1` | LEVEL 1 | 426 | 492 | 46 | 46 |
| `shape2` | SHAPE 2 | 542 | 492 | 46 | 46 |
| `spread2` | SPREAD 2 | 632 | 492 | 46 | 46 |
| `copies2` | COPIES 2 | 722 | 492 | 46 | 46 |
| `det2` | DETUNE 2 | 812 | 492 | 46 | 46 |
| `lev2` | LEVEL 2 | 902 | 492 | 46 | 46 |
| `ratio2` | INTERVAL 2 | 992 | 492 | 46 | 46 |
| `follow2` | TRAVEL 2 | 1082 | 492 | 46 | 46 |
| `life` | INNER LIFE | 1198 | 492 | 46 | 46 |
| `lrate` | LIFE RATE | 1288 | 492 | 46 | 46 |
| `pm12` | 1 BENDS 2 | 67 | 579 | 46 | 46 |
| `pm21` | 2 BENDS 1 | 159 | 579 | 46 | 46 |
| `selfm` | SELF | 251 | 579 | 46 | 46 |
| `ring` | RING | 343 | 579 | 46 | 46 |
| `sync` | SYNC | 435 | 579 | 46 | 46 |
| `fold` | FOLD | 527 | 579 | 46 | 46 |
| `gdens` | GRAIN DENSITY | 645 | 579 | 46 | 46 |
| `gcol` | GRAIN COLOUR | 737 | 579 | 46 | 46 |
| `gfocus` | GRAIN FOCUS | 829 | 579 | 46 | 46 |
| `gwand` | GRAIN SPREAD | 921 | 579 | 46 | 46 |
| `glev` | GRAIN LEVEL | 1013 | 579 | 46 | 46 |
| `gbody` | GRAIN TO BODY | 1105 | 579 | 46 | 46 |
| `gosc` | GRAIN BENDS | 1197 | 579 | 46 | 46 |
| `bmix` | BODY | 63.6 | 666 | 46 | 46 |
| `bsize` | BODY PITCH | 148.8 | 666 | 46 | 46 |
| `bkey` | BODY FOLLOWS | 233.9 | 666 | 46 | 46 |
| `bmat` | MATERIAL | 319.1 | 666 | 46 | 46 |
| `bloss` | LOSS | 404.3 | 666 | 46 | 46 |
| `bmodes` | RESONANCES | 489.4 | 666 | 46 | 46 |
| `bcomb` | BODY COMB | 574.6 | 666 | 46 | 46 |
| `fmode` | FILTER | 672.2 | 674 | 104 | 46 |
| `fcut` | FREQUENCY | 809.8 | 666 | 46 | 46 |
| `fres` | RESONANCE | 894.9 | 666 | 46 | 46 |
| `fkey` | FILTER FOLLOWS | 980.1 | 666 | 46 | 46 |
| `fsep` | NOTCH DISTANCE | 1065.3 | 666 | 46 | 46 |
| `heat` | HEAT | 1150.4 | 666 | 46 | 46 |
| `hpos` | HEAT PLACE | 1222 | 674 | 120 | 46 |
| `rrate` | RIPPLE RATE | 60.1 | 753 | 46 | 46 |
| `rsync` | RIPPLE SYNC | 128.1 | 761 | 68 | 46 |
| `rshape` | RIPPLE SHAPE | 216.1 | 761 | 84 | 46 |
| `rrush` | RUSH | 330.2 | 753 | 46 | 46 |
| `rirr` | IRREGULAR | 408.4 | 753 | 46 | 46 |
| `rgrow` | RIPPLE GROW | 486.5 | 753 | 46 | 46 |
| `rpit` | RIPPLE PITCH | 564.6 | 753 | 46 | 46 |
| `rcol` | RIPPLE COLOUR | 642.8 | 753 | 46 | 46 |
| `rfil` | RIPPLE FILTER | 720.9 | 753 | 46 | 46 |
| `rlev` | RIPPLE LEVEL | 799.1 | 753 | 46 | 46 |
| `cshape` | COLOUR > SHAPE | 903.2 | 753 | 46 | 46 |
| `cspread` | COLOUR > SPREAD | 981.4 | 753 | 46 | 46 |
| `cbetw` | COLOUR > BETWEEN | 1059.5 | 753 | 46 | 46 |
| `cfold` | COLOUR > FOLD | 1137.6 | 753 | 46 | 46 |
| `cgrain` | COLOUR > GRAIN | 1215.8 | 753 | 46 | 46 |
| `cbody` | COLOUR > BODY | 1293.9 | 753 | 46 | 46 |

### ECHO & SPACE

| part | prints | x | y | w | h |
|---|---|---:|---:|---:|---:|
| `pan` | PLACE | 93.6 | 497 | 64 | 64 |
| `faraway` | AWAY | 256.7 | 497 | 64 | 64 |
| `width` | WIDTH | 419.9 | 497 | 64 | 64 |
| `cling` | CLING | 583 | 497 | 64 | 64 |
| `techo` | THROW ECHO | 786.1 | 497 | 64 | 64 |
| `tspace` | THROW SPACE | 949.3 | 497 | 64 | 64 |
| `twhen` | THROW WHEN | 1068.9 | 514 | 110 | 46 |
| `rift` | RIFT | 1242.4 | 497 | 64 | 64 |
| `etime` | ECHO TIME | 50 | 631 | 90 | 46 |
| `efb` | ECHO REPEATS | 208.8 | 614 | 64 | 64 |
| `estep` | ECHO STEP | 333.7 | 631 | 140 | 46 |
| `elow` | ECHO LOW CUT | 542.5 | 614 | 64 | 64 |
| `ehigh` | ECHO HIGH CUT | 716.2 | 614 | 64 | 64 |
| `ecross` | ECHO CROSSING | 889.8 | 614 | 64 | 64 |
| `elev` | ECHO LEVEL | 1063.5 | 614 | 64 | 64 |
| `espace` | ECHO TO SPACE | 1237.2 | 614 | 64 | 64 |
| `ssize` | SPACE SIZE | 68.5 | 731 | 64 | 64 |
| `sdecay` | SPACE DECAY | 181.6 | 731 | 64 | 64 |
| `stone` | SPACE TONE | 294.7 | 731 | 64 | 64 |
| `spre` | SPACE DELAY | 407.8 | 731 | 64 | 64 |
| `sshim` | SPACE OCTAVE | 520.9 | 731 | 64 | 64 |
| `slev` | SPACE LEVEL | 634 | 731 | 64 | 64 |
| `lowcut` | LOW CUT | 781.1 | 731 | 64 | 64 |
| `ddry` | DUCK DRY | 894.2 | 731 | 64 | 64 |
| `dtail` | DUCK TAILS | 1007.3 | 731 | 64 | 64 |
| `dlen` | DUCK LENGTH | 1120.4 | 731 | 64 | 64 |
| `trim` | SOUND LEVEL | 1267.5 | 731 | 64 | 64 |

### KEYS

| part | prints | x | y | w | h |
|---|---|---:|---:|---:|---:|
| `keys` | KEYS | 50 | 530 | 160 | 46 |
| `root` | ROOT | 230 | 530 | 70 | 46 |
| `scale` | SCALE | 320 | 530 | 190 | 46 |
| `tune` | TUNE | 603.2 | 513 | 64 | 64 |
| `voices` | VOICES | 785.6 | 513 | 64 | 64 |
| `vary` | VARY | 928 | 513 | 64 | 64 |
| `vlev` | VELOCITY LEVEL | 1110.4 | 513 | 64 | 64 |
| `vcol` | VELOCITY COLOUR | 1252.8 | 513 | 64 | 64 |
| `stretch` | STRETCH | 89 | 675 | 64 | 64 |
| `staya` | STAY FROM | 243 | 675 | 64 | 64 |
| `stayb` | STAY TO | 397 | 675 | 64 | 64 |
| `front` | FRONT | 591 | 675 | 64 | 64 |
| `contour` | CONTOUR | 745 | 675 | 64 | 64 |
| `end` | END | 899 | 675 | 64 | 64 |
| `edge` | EDGE | 1093 | 675 | 64 | 64 |
| `edgelen` | EDGE LENGTH | 1247 | 675 | 64 | 64 |
