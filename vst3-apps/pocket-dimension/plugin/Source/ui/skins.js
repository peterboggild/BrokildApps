/*  POCKET DIMENSION - every colour and every number that makes a material.  The drawings and the style sheet take them from
    here and nowhere else: ink(name, opacity) in a drawing, the variable of that name in the style sheet.  A second skin is a
    second table with the same names.                                                                                 */
const SKINS = {
  violet: {
    page: [16, 14, 21], shade: [4, 3, 9], light: [255, 238, 228],
    // cloth: the colour, its raised threads, the holes between them
    cloth: [38, 34, 47], clothUp: [58, 52, 70], clothLow: [21, 18, 28], fold: [12, 10, 17],
    // sewing thread
    thread: [206, 164, 144], threadUp: [246, 208, 188], threadLow: [104, 74, 68], threadOff: [70, 62, 82],
    // what the pocket opens onto
    deep: [29, 27, 74], deepest: [8, 7, 22], haze: [96, 84, 196], lining: [146, 134, 224], lamp: [242, 184, 160], far: [124, 108, 232], near: [255, 236, 222],
    // zip, snaps, wheels: one dark nickel
    metalTop: [196, 186, 190], metalUp: [132, 124, 132], metalMid: [74, 69, 78], metalLow: [34, 31, 38], metalEdge: [236, 226, 224],
    // recesses and small parts sewn on
    well: [13, 11, 20], wellUp: [23, 20, 34], patchTop: [54, 48, 66], patchLow: [40, 36, 50], patchOn: [242, 184, 160], patchOnLow: [220, 152, 130], onText: [30, 20, 28],
    text: [240, 230, 226], text2: [198, 186, 194], text3: [170, 158, 172], value: [246, 194, 172], grid: [150, 140, 200], other: [128, 116, 206], over: [255, 120, 104],
    key0: [236, 226, 220], key1: [212, 200, 196], key2: [160, 148, 150], keyOn0: [250, 206, 186], keyOn1: [236, 170, 146], keyInk: [58, 46, 56],
    blk0: [54, 48, 60], blk1: [24, 21, 30], blkOn0: [206, 146, 126], blkOn1: [150, 98, 86], overlay: [30, 27, 38],
    rack: [64, 224, 208]                                // the shared effects rack keeps its own colour
  }
};
//  numbers of the materials: size of the weave in panel units, how uneven it is, how strongly the light catches it
const MATERIAL = { weave: 3, uneven: .34, relief: .62, stitch: 7.4, gap: 3.1, tooth: 8.4 };
/*  The name each group of sounds wears on the panel, first the dimension, then the group's own word under it.  Shown only:
    what is saved, and what the engine knows, is the group.  A name is changed here and nowhere else.                   */
const DIMENSIONS = {
  SHORT: ["PULLMAN", "Short"], FALLING: ["LIU", "Falling"], RISING: ["ABBOTT", "Rising"], TURNING: ["HEINLEIN", "Turning"], DENSE: ["ASIMOV", "Dense"],
  SPARSE: ["PRATCHETT", "Sparse"], LANDING: ["CARROLL", "Landing"], SUSPENDED: ["DICK", "Suspended"], SLOW: ["LEWIS", "Slow"], PULSED: ["WELLS", "Pulsed"]
};
/*  The light of each group: core of a strand, its edge, the haze of the depth behind it, the one light far down.  Muted, and all
    of them kin to the violet of the depth and the thread.  "" is the present look, for a sound without a group.        */
const LIGHTS = {
  "":        { core: [255, 226, 206], edge: [214, 142, 128], haze: [96, 84, 196],  lamp: [242, 184, 160] },
  SHORT:     { core: [234, 240, 246], edge: [120, 138, 160], haze: [78, 94, 116], lamp: [186, 200, 216], deep: [22, 28, 38] },
  FALLING:   { core: [186, 210, 250], edge: [52, 88, 188], haze: [28, 62, 148], lamp: [128, 162, 230], deep: [12, 22, 58] },
  RISING:    { core: [255, 224, 160], edge: [196, 124, 44], haze: [128, 80, 30], lamp: [240, 186, 104], deep: [40, 26, 16] },
  TURNING:   { core: [244, 212, 232], edge: [156, 70, 128], haze: [98, 40, 80], lamp: [220, 156, 192], deep: [36, 16, 36] },
  DENSE:     { core: [255, 188, 156], edge: [178, 52, 40], haze: [118, 40, 34], lamp: [230, 118, 92], deep: [44, 14, 18] },
  SPARSE:    { core: [228, 218, 255], edge: [116, 88, 206], haze: [64, 46, 138], lamp: [170, 150, 230], deep: [22, 16, 48] },
  LANDING:   { core: [255, 244, 226], edge: [164, 142, 118], haze: [104, 88, 76], lamp: [232, 214, 190], deep: [32, 27, 28] },
  SUSPENDED: { core: [196, 240, 240], edge: [30, 134, 144], haze: [18, 92, 104], lamp: [126, 206, 212], deep: [8, 30, 40] },
  SLOW:      { core: [208, 238, 204], edge: [66, 134, 84], haze: [38, 92, 58], lamp: [150, 206, 156], deep: [12, 32, 26] },
  PULSED:    { core: [240, 236, 160], edge: [148, 144, 50], haze: [94, 96, 34], lamp: [214, 210, 122], deep: [28, 30, 18] }
};
/*  The forms: life = seconds until the light is gone, strands and points along each, reach across, thin = thickness in panel
    units, bright = light per strand, sink = how far what is past goes into the depth.                                   */
const FORMS = {
  "":        [["ribbon", { life: .9, strands: 3, along: 48, thin: 1.1, bright: .8 }]],
  SHORT:     [["cross", { life: 1, strands: 46, along: 18, reach: 118, reach2: 74, turn: .5, thin: .42, bright: 1.0 }], ["glint", { life: .45, strands: 5, along: 40, reach: 9, thin: .45, bright: .6 }]],
  FALLING:   [["curtain", { life: 2.9, strands: 300, along: 14, reach: 215, reach2: 16, thin: .7, bright: 1.0 }], ["ribbon", { life: 2.2, strands: 2, along: 60, thin: .45, bright: .4 }]],
  RISING:    [["gather", { life: 1, strands: 40, along: 60, reach: 290, reach2: 34, thin: .5, bright: .72 }]],
  TURNING:   [["fold", { life: 1, strands: 72, along: 70, reach: 165, reach2: 46, turn: .55, thin: .5, bright: .30 }]],
  DENSE:     [["bundle", { life: 1, strands: 58, along: 60, reach: 118, reach2: 25, turn: 1.3, thin: .42, bright: .36 }]],
  SPARSE:    [["dots", { life: 3.8, strands: 14, turn: .27, thin: 1.3, bright: 1.5, sink: .85 }]],
  LANDING:   [["meet", { life: 1, strands: 26, along: 60, reach: 230, reach2: 74, thin: .5, bright: .42 }]],
  SUSPENDED: [["veil", { life: 1, strands: 280, along: 14, reach: 200, reach2: 66, thin: 1.5, bright: .11 }]],
  SLOW:      [["body", { life: 1, strands: 46, along: 34, reach: 62, reach2: .62, turn: .20, thin: 19, bright: .015 }]],
  PULSED:    [["arcs", { life: 2.3, strands: 40, along: 18, reach: 92, reach2: .16, turn: .0595, thin: .42, bright: 1.3 }], ["ribbon", { life: 1.6, strands: 1, along: 50, thin: .4, bright: .22 }]]
};
const MIST = { life: 2.2, strands: 30, thin: 1, bright: .026 }, HEAD = { life: 1, strands: 2, thin: 1, bright: 1.1 };
const FAINT = { SUSPENDED: .30, SLOW: 0, SPARSE: .6, DENSE: .35, PULSED: .6, TURNING: 0, RISING: .5, LANDING: .8 };   // how much of the light's own point is seen
