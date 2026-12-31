# Syre: the panel's parts

Written by `node tools/make-parts.js` from the tables in `Source/ui/ui.html`. Do not edit by hand.

The plate is 1400 x 900 and is shown at 0.6 to 2 times that size, in proportion. Everything is placed from ONE table
(`GEO`), every colour is a named token in ONE table (`SKINS`), and every picture the page draws has a name.

## Pictures that a file can replace

Put `<name>.png` in `Source/ui/decals/`, run cmake again and build: the page then uses the file instead of its own drawing.
Draw at twice the size given (the plate is shown at up to 2x). Transparent where the plate should show through.

| name | size at 100 % | what it is |
|---|---|---|
| `plate` | 1400 x 900 | the whole plate: copper, its grain, the engraved frames, the screws |
| `crest` | 230 x 310 | the etched crest on its plaque, clean (the corrosion is laid over it, live) |
| `mark` | 46 x 56 | the small crest beside the name |
| `cap-L` | 62 x 62 | the cap of a large knob, without its pointer |
| `cap-M` | 40 x 40 | a medium knob's cap |
| `cap-S` | 25 x 25 | a small knob's cap |
| `cap-T` | 19 x 19 | the cap of a lane's small knob |
| `key-white` | 40 x 90 | a white key |
| `key-black` | 26 x 56 | a black key |
| `marker-key` | 100 x 38 | a marker key, without its lettering |

These are the fixed plate. What follows is LIVE: it turns, moves or lights up with the sound or the hand, and stays drawn by the page:

- acid: the corrosion on the crest (as far as lanes and extras are up)
- patina: the corrosion on the keys (GRUDGE)
- the lit step of each lane
- value arcs, pointers, levers, lamps, the level
- the lane editor and the floor plan

The corrosion is never decoration. The crest is eaten as far as lanes and extras are turned up (PLAIN shows the clean
plate); GRUDGE corrodes the keys that are leant on; BATTERY DRAIN dims every lamp and lets readouts falter on a note.
Nothing moves in silence: the page has no animation loop and draws only when a message or a pointer arrives.

## Where everything is (`GEO`)

x, y, width, height on the 1400 x 900 plate. Rows of knobs give the first centre, the y of the centres and the pitch;
the lanes give x and y of the first strip and the width; windows that open over the plate are placed the same way.

| part | x | y | w | h |
|---|---|---|---|---|
| `plate` | 0 | 0 | 1400 | 900 |
| `mark` | 26 | 9 | 46 | 56 |
| `word` | 84 | 20 |  |  |
| `snd` | 420 | 12 | 470 | 50 |
| `demo` | 912 | 21 | 118 | 32 |
| `undo` | 1046 | 21 | 62 | 32 |
| `redo` | 1114 | 21 | 62 | 32 |
| `hints` | 1192 | 21 | 68 | 32 |
| `gear` | 1266 | 21 | 104 | 32 |
| `frame-plain` | 20 | 78 | 1360 | 174 |
| `frame-lanes` | 20 | 262 | 1112 | 318 |
| `frame-crest` | 1142 | 262 | 238 | 318 |
| `frame-extras` | 20 | 590 | 548 | 174 |
| `frame-more` | 578 | 590 | 802 | 174 |
| `frame-keys` | 20 | 774 | 1360 | 114 |
| `dials-plain` | 116 | 152 | 150 |  |
| `tune` | 1010 | 158 |  |  |
| `plain` | 1112 | 104 | 250 | 130 |
| `lanes` | 28 | 289 | 1096 |  |
| `crest` | 1146 | 266 | 230 | 310 |
| `dials-extras` | 76 | 664 | 106 |  |
| `reply-more` | 318 | 634 | 24 | 24 |
| `sub` | 628 | 664 |  |  |
| `beyond` | 716 | 664 |  |  |
| `drive` | 804 | 664 |  |  |
| `engine` | 864 | 632 | 170 | 46 |
| `filter` | 864 | 696 | 170 | 46 |
| `notelen` | 1050 | 632 | 132 | 46 |
| `more` | 1050 | 710 | 132 | 32 |
| `volume` | 1232 | 664 |  |  |
| `meter` | 1280 | 626 | 10 | 98 |
| `alloff` | 1306 | 626 | 64 | 30 |
| `bwfx` | 1306 | 664 | 64 | 30 |
| `keyhelp` | 1306 | 702 | 64 | 30 |
| `markers` | 30 | 794 | 102 | 38 |
| `keys` | 466 | 786 | 40.5 | 90 |
| `editor` | 20 | 258 | 1360 | 510 |
| `plan` | 22 | 58 | 430 | 430 |
| `chart` | 80 | 70 | 1240 | 700 |
| `drawer` | 578 | 258 | 802 | 510 |
| `rpop` | 150 | 424 | 420 | 160 |
| `setpop` | 1020 | 62 | 356 | 236 |
| `help` | 330 | 290 | 740 | 460 |

## Colours and materials (`SKINS.copper`)

Drawings ask `ink(name, opacity)`, the style sheet `rgb(var(--k-name) / opacity)`. A second skin is a second table.

| token | colour | used for |
|---|---|---|
| `page` | #120b08 | behind the plate |
| `dark` | #000000 | shadows (with an opacity) |
| `plate` | #2c1b13 | the copper plate |
| `plateHi` | #42291c | its lighter top, raised edges, buttons |
| `plateLo` | #1d110c | its darker foot, the frames' ground |
| `shade` | #0d0806 | outlines and shadows |
| `well` | #100a08 | sunk windows: lanes, readouts, lists |
| `etch` | #d68a5c | the lit edge of an engraved line |
| `etchLo` | #080504 | its groove |
| `brass` | #d6be8a | titles, value arcs, the ends of lanes |
| `bone` | #ece3d0 | lettering, pointers |
| `soft` | #b2a28a | secondary lettering |
| `hover` | #fff6e2 | lettering under the pointer |
| `value` | #9ed8c2 | values (pale verdigris) |
| `verd` | #4fa58c | verdigris: corrosion, steps that WILD has taken |
| `verdHi` | #96d4bc | its pale powder |
| `verdLo` | #265c50 | its dark start |
| `bare` | #e8a070 | bare metal where acid has been |
| `cap` | #be7448 | knob caps: bare copper |
| `capHi` | #f8be92 | their highlight |
| `capLo` | #764228 | their shade |
| `capEdge` | #462618 | their rim |
| `lit` | #ffd08a | what is lit: the step now playing, lamps |
| `step` | #d6be8a | a step that is set |
| `warn` | #ec8268 | ALL OFF, the level at the ceiling |
| `key` | #cebea0 | the white keys: bone |
| `keyHi` | #e8dcc4 | their light |
| `keyLo` | #a09076 | their shade |
| `keyText` | #463022 | the lettering on them |

Type: Bahnschrift (condensed) for names and values, Palatino Linotype for the name, the titles and the crest; never under 12 px at 100 %.
